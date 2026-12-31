#include "renderer.hpp"
#include "motion.hpp"
#include <cstdint>
#include <fstream>
#include <stdexcept>

namespace {
using namespace gl;
GLuint compile(GLenum type, const fs::path& file) {
    auto source = readText(file);
    const char* text = source.c_str();
    GLuint id = CreateShader(type);
    ShaderSource(id, 1, &text, nullptr);
    CompileShader(id);
    GLint ok = 0;
    GetShaderiv(id, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char msg[4096]{};
        GetShaderInfoLog(id, sizeof(msg), nullptr, msg);
        DeleteShader(id);
        throw std::runtime_error(file.u8string() + "\n" + msg);
    }
    return id;
}

GLuint program(const fs::path& folder, const char* frag) {
    GLuint vs = compile(GL_VERTEX_SHADER, folder/"scene.vert");
    GLuint fs = compile(GL_FRAGMENT_SHADER, folder/frag);
    GLuint id = CreateProgram();
    AttachShader(id, vs);
    AttachShader(id, fs);
    LinkProgram(id);
    DeleteShader(vs);
    DeleteShader(fs);
    GLint ok = 0;
    GetProgramiv(id, GL_LINK_STATUS, &ok);
    if (!ok) {
        char msg[4096]{};
        GetProgramInfoLog(id, sizeof(msg), nullptr, msg);
        DeleteProgram(id);
        throw std::runtime_error(std::string("Link: ") + msg);
    }
    return id;
}

void matrix(GLint loc, const Mat4& m) { UniformMatrix4fv(loc, 1, GL_FALSE, m.m); }
void vector3(GLint loc, Vec3 v) { Uniform3f(loc, v.x, v.y, v.z); }
} // namespace
using namespace gl;

void Renderer::DepthMap::resize(int width, int height) {
    if (width == w && height == h) return;
    w = width; h = height;
    if (!texture) glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, w,h,0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);
    if (!fbo) GenFramebuffers(1, &fbo);
    BindFramebuffer(GL_FRAMEBUFFER, fbo);
    FramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, texture, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    if (CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        throw std::runtime_error("Cannot create depth buffer");
    BindFramebuffer(GL_FRAMEBUFFER, 0);
}
void Renderer::DepthMap::bind() const {
    BindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, w, h);
    glClear(GL_DEPTH_BUFFER_BIT);
}
Renderer::DepthMap::~DepthMap() {
    glDeleteTextures(1, &texture);
    DeleteFramebuffers(1, &fbo);
}

Renderer::Renderer(const fs::path& shaderDir) {
    surface = program(shaderDir, "scene.frag");
    depth = program(shaderDir, "depth.frag");
    GenVertexArrays(1, &vao);
    GenBuffers(1, &vbo);
    BindVertexArray(vao);
    BindBuffer(GL_ARRAY_BUFFER, vbo);
    EnableVertexAttribArray(0);
    VertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), nullptr);
    EnableVertexAttribArray(1);
    VertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                        reinterpret_cast<void*>(offsetof(Vertex, normal)));
    shadow.resize(3072, 3072);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);
}

Renderer::~Renderer() {
    DeleteBuffers(1, &vbo);
    DeleteVertexArrays(1, &vao);
    DeleteProgram(surface);
    DeleteProgram(depth);
}

void Renderer::upload(const Model& model) {
    BindBuffer(GL_ARRAY_BUFFER, vbo);
    BufferData(GL_ARRAY_BUFFER, std::ptrdiff_t(model.vertices.size()*sizeof(Vertex)),
               model.vertices.data(), GL_STATIC_DRAW);
}

void Renderer::draw(const Model& model, const Camera& cam, const Display& state,
                    bool train, int width, int height) {
    BindVertexArray(vao);
    ActiveTexture(GL_TEXTURE0);
    screen.resize(width, height);
    Mat4 projection = cam.project(float(width)/height);
    Mat4 view = cam.view();
    Vec3 key = unit({-6.9f, 7.8f, 2.4f});
    Mat4 lightView = lookAt(key*15.f, {});
    Mat4 lightProj = ortho(7.6f, 1.f, 30.f);
    bool ground = cam.eye.y > model.bottom - .002f;
    const Mat4 base = model.transform();

    // 同一批变换用于主光深度图、相机深度图及最终着色，运动件与影子同步。
    std::vector<Mat4> transforms;
    transforms.reserve(model.batches.size());
    for (const auto& b : model.batches)
        transforms.push_back(train ? base*motion::transform(b.group, state.phase) : base);

    auto setCamera = [&](GLuint id, const Mat4& v, const Mat4& p) {
        UseProgram(id);
        matrix(GetUniformLocation(id, "uView"), v);
        matrix(GetUniformLocation(id, "uProj"), p);
        Uniform1f(GetUniformLocation(id, "uGround"), model.bottom-.004f);
    };
    auto drawMesh = [&](GLuint id, bool shading) {
        Uniform1i(GetUniformLocation(id, "uPass"), 0);
        GLint transform = GetUniformLocation(id, "uModel");
        GLint kd = GetUniformLocation(id,"uKd"), ks = GetUniformLocation(id,"uKs");
        GLint ke = GetUniformLocation(id,"uKe"), ns = GetUniformLocation(id,"uNs");
        GLint grain = GetUniformLocation(id, "uGrain");
        for (size_t i=0; i<model.batches.size(); ++i) {
            const auto& b = model.batches[i];
            matrix(transform, transforms[i]);
            if (shading) {
                const auto& m = model.materials[b.material];
                vector3(kd, m.diffuse); vector3(ks, m.specular);
                // 关掉驾驶室顶灯时同步熄灭灯罩，车头灯与炉火仍保留自发光。
                bool darkBulb = train && !state.lights[3] && b.group=="Instruments" && m.name=="Glass";
                vector3(ke, darkBulb ? Vec3{} : m.emission);
                Uniform1f(ns, m.gloss);
                bool wood = m.name=="Timber" || m.name=="Timber2" || m.name=="Oak";
                Uniform1i(grain, train && wood ? 1 : (m.gloss >= 80 ? 2 : 0));
            }
            glDrawArrays(GL_TRIANGLES, b.first, b.count);
        }
    };
    auto drawPlane = [](GLuint id, int pass) {
        Uniform1i(GetUniformLocation(id, "uPass"), pass);
        glDrawArrays(GL_TRIANGLES, 0, pass == 2 ? 3 : 6);
    };
    glDepthFunc(GL_LESS);
    if (state.lights[0]) {
        shadow.bind();
        setCamera(depth, lightView, lightProj);
        drawMesh(depth, false);
    }
    if (state.occlusion) {
        screen.bind();
        setCamera(depth, view, projection);
        drawMesh(depth, false);
        if (ground) drawPlane(depth, 1);
    }
    BindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0,0,width,height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    setCamera(surface, view, projection);
    auto loc = [&](const char* name){ return GetUniformLocation(surface, name); };
    matrix(loc("uShadowVP"), lightProj*lightView);
    vector3(loc("uKey"), key);
    vector3(loc("uEye"), cam.eye);
    vector3(loc("uCabLamp"), model.world({3.801f,3.98f,0}));
    Uniform2f(loc("uSize"), float(width), float(height));
    Uniform1i(loc("uWire"), 0);
    Uniform1i(loc("uOcclusion"), state.occlusion);
    const auto& l = state.lights;
    Uniform4f(loc("uOn"), l[0], l[1], l[2], train && l[3]);
    Uniform1i(loc("uShadow"), 0);
    Uniform1i(loc("uDepth"), 1);
    glBindTexture(GL_TEXTURE_2D, shadow.texture);
    ActiveTexture(GL_TEXTURE0+1);
    glBindTexture(GL_TEXTURE_2D, screen.texture);

    glDisable(GL_DEPTH_TEST);
    drawPlane(surface, 2);
    glEnable(GL_DEPTH_TEST);
    if (ground) drawPlane(surface, 1);
    drawMesh(surface, true);

    // 先画实面写入深度，再叠加正面的三角边。背面的线会被遮挡。
    if (state.wire) {
        Uniform1i(loc("uWire"), 1);
        glEnable(GL_POLYGON_OFFSET_LINE);
        glPolygonOffset(-1.f, -1.f);
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        drawMesh(surface, false);
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        glDisable(GL_POLYGON_OFFSET_LINE);
    }
    glBindTexture(GL_TEXTURE_2D, 0);
    ActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);
}

// 直接保存后缓冲。BMP 的正高度和 OpenGL 一样从底行开始，行尾对齐至 4 字节。
void captureBMP(const fs::path& path, int w, int h) {
    int stride = (3*w+3)&~3;
    std::vector<unsigned char> pixels(size_t(stride)*h);
    glReadBuffer(GL_BACK);
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());
    for (int y=0; y<h; ++y)
        for (int x=0; x<w; ++x)
            std::swap(pixels[y*stride+x*3], pixels[y*stride+x*3+2]);
    std::ofstream file(path, std::ios::binary);
    auto le = [&](uint32_t v, int bytes=4) {
        for (int i=0; i<bytes; ++i) file.put(char(v>>(8*i)));
    };
    file << "BM";
    le(uint32_t(pixels.size()+54)); le(0); le(54); le(40); le(w); le(h);
    le(1,2); le(24,2); le(0); le(uint32_t(pixels.size()));
    le(2835); le(2835); le(0); le(0);
    file.write(reinterpret_cast<const char*>(pixels.data()), std::streamsize(pixels.size()));
    if (!file) throw std::runtime_error("Cannot write " + path.u8string());
}
