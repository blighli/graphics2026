#include "Stage.hpp"
#define GL_SILENCE_DEPRECATION
#include <OpenGL/OpenGL.h>
#include <OpenGL/gl3.h>
#include <threepp/core/Raycaster.hpp>
#include <threepp/cameras/OrthographicCamera.hpp>
#include <threepp/geometries/BoxGeometry.hpp>
#include <threepp/geometries/PlaneGeometry.hpp>
#include <threepp/geometries/IcosahedronGeometry.hpp>
#include <threepp/geometries/CylinderGeometry.hpp>
#include <threepp/geometries/TorusGeometry.hpp>
#include <threepp/materials/MeshLambertMaterial.hpp>
#include <threepp/objects/Mesh.hpp>
#include <threepp/math/Frustum.hpp>
#include <algorithm>
#include <cstring>
#include <fstream>
#include <iostream>
#include <numbers>
#include <map>
#include <unordered_map>
#include <sstream>

namespace town {
namespace {
using namespace threepp;
using Geometry = std::shared_ptr<BufferGeometry>;
using F = Stage::Floats;
using std::runtime_error;
using std::vector;

void require(bool valid, const char* reason) {
    if (!valid)
        throw runtime_error(reason);
}
Vector3 vec(const float* a) {
    return Vector3(a[0], a[1], a[2]);
}
Matrix4 matrix(const float* ptr) {
    Matrix4 r;
    std::copy_n(ptr, 16, r.elements.begin());
    return r;
}
float srgb(float x) {
    return x <= .0031308f ? 12.92f * x : 1.055f * std::pow(x, 1.f / 2.4f) - .055f;
}
Geometry geometry(vector<float> v, vector<unsigned> index, vector<float> colors = {},
                  vector<float> uv = {}) {
    require(!v.empty() && v.size() % 3 == 0 && (colors.empty() || colors.size() == v.size()) &&
                (uv.empty() || uv.size() == 2 * (v.size() / 3)),
            "Malformed mesh");
    for (unsigned i : index)
        require(i < v.size() / 3, "Mesh index out of bounds");
    auto g = BufferGeometry::create();
    g->setAttribute("position", FloatBufferAttribute::create(std::move(v), 3));
    if (!index.empty())
        g->setIndex(std::move(index));
    if (!colors.empty())
        g->setAttribute("color", FloatBufferAttribute::create(std::move(colors), 3));
    if (!uv.empty())
        g->setAttribute("uv", FloatBufferAttribute::create(std::move(uv), 2));
    g->computeVertexNormals();
    return g;
}
// Elliptical rings define the face, clothes, hair tufts and trees.
Geometry loft(F p) {
    require(p.size() >= 12 && (p.size() - 2) % 5 == 0, "Invalid cross-sections");
    int n = int(p[0]);
    require(n >= 3 && n <= 4096, "Invalid loft resolution");
    vector<float> vertices;
    vector<unsigned> triangles;
    for (size_t row = 2; row < p.size(); row += 5)
        for (int j = 0; j < n; j++) {
            double theta = j * 2 * std::numbers::pi / n + p[1];
            vertices.insert(vertices.end(), {float(p[row + 3] + p[row + 1] * std::sin(theta)), p[row],
                                             float(p[row + 4] + p[row + 2] * std::cos(theta))});
        }
    unsigned last = unsigned(vertices.size() / 3 - n);
    for (unsigned j = 0; j < unsigned(n); ++j) {
        unsigned k = (j + 1) % n;
        for (unsigned h = 0; h < last; h += n)
            triangles.insert(triangles.end(), {h + j, h + k, h + j + n, h + k, h + k + n, h + j + n});
        if (j && k)
            triangles.insert(triangles.end(), {0, k, j, last, last + j, last + k});
    }
    return geometry(std::move(vertices), std::move(triangles));
}
struct Resource {
    Geometry geo;
    std::shared_ptr<Mesh> mesh;
    GLuint vao{}, buffers[6]{};
    // Each weather mesh owns the original season's deterministic random seeds.
    vector<float> particles;
    float fallRate = 0;
    void makeWeather(int weather, int season) {
        const bool rain = weather == 2, snow = weather == 3;
        fallRate = rain ? 10.f : snow ? 1.7f : season == 1 ? .13f : .74f;
        unsigned count = rain ? 410 : snow ? 280 : season == 1 ? 38 : 92;
        uint32_t seed = 8101u + season;
        for (unsigned i = 0; i < count; ++i)
            for (float span : {32.f, 12.f, 29.f, 6.f}) {
                seed = seed * 1664525u + 1013904223u;
                particles.push_back(float(double(seed) / 4294967296. * span));
            }
    }
    GLsizei count{};
    bool indexed{};
    explicit Resource(Geometry g) : geo(std::move(g)) {
        geo->computeBoundingSphere();
        geo->computeBoundingBox();
        auto m = MeshLambertMaterial::create();
        m->side = Side::Double;
        mesh = Mesh::create(geo, m);
        mesh->matrixAutoUpdate = false;
    }
    ~Resource() {
        if (vao) {
            glDeleteBuffers(6, buffers);
            glDeleteVertexArrays(1, &vao);
        }
    }
    void upload() {
        if (vao)
            return;
        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);
        glGenBuffers(6, buffers);
        const char* attrs[] = {"position", "color", "uv", "normal"};
        for (int i = 0; i < 4; i++) {
            auto v = geo->getAttribute<float>(attrs[i]);
            if (!v)
                continue;
            glBindBuffer(GL_ARRAY_BUFFER, buffers[i]);
            glBufferData(GL_ARRAY_BUFFER, v->array().size() * sizeof(float), v->array().data(),
                         GL_STATIC_DRAW);
            glVertexAttribPointer(i, i == 2 ? 2 : 3, GL_FLOAT, GL_FALSE, 0, nullptr);
            glEnableVertexAttribArray(i);
        }
        if (!particles.empty()) {
            glBindBuffer(GL_ARRAY_BUFFER, buffers[5]);
            glBufferData(GL_ARRAY_BUFFER, particles.size() * sizeof(float), particles.data(),
                         GL_STATIC_DRAW);
            glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, 0, nullptr);
            glEnableVertexAttribArray(4);
            glVertexAttribDivisor(4, 1);
        }
        if (auto idx = geo->getIndex()) {
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, buffers[4]);
            glBufferData(GL_ELEMENT_ARRAY_BUFFER, idx->array().size() * sizeof(unsigned),
                         idx->array().data(), GL_STATIC_DRAW);
            indexed = true;
            count = GLsizei(idx->array().size());
        } else
            count = GLsizei(geo->getAttribute<float>("position")->array().size() / 3);
    }
    void draw() {
        upload();
        glBindVertexArray(vao);
        if (!particles.empty()) {
            GLsizei n = GLsizei(particles.size() / 4);
            if (indexed)
                glDrawElementsInstanced(GL_TRIANGLES, count, GL_UNSIGNED_INT, nullptr, n);
            else
                glDrawArraysInstanced(GL_TRIANGLES, 0, count, n);
        } else if (indexed)
            glDrawElements(GL_TRIANGLES, count, GL_UNSIGNED_INT, nullptr);
        else
            glDrawArrays(GL_TRIANGLES, 0, count);
    }
};
struct Program {
    GLuint id{};
    std::map<std::string, GLint, std::less<>> uniforms;
    GLint operator[](const char* name) {
        auto hit = uniforms.find(name);
        if (hit != uniforms.end())
            return hit->second;
        return uniforms[name] = glGetUniformLocation(id, name);
    }
    void load(const std::filesystem::path& root, const std::string& name) {
        id = glCreateProgram();
        for (auto stage : {GL_VERTEX_SHADER, GL_FRAGMENT_SHADER}) {
            std::ifstream fs(root / (name + (stage == GL_VERTEX_SHADER ? ".vert" : ".frag")));
            require(bool(fs), "Missing shader file");
            std::string src((std::istreambuf_iterator<char>(fs)), {});
            auto raw = src.c_str();
            GLuint shader = glCreateShader(stage);
            glShaderSource(shader, 1, &raw, nullptr);
            glCompileShader(shader);
            GLint good;
            glGetShaderiv(shader, GL_COMPILE_STATUS, &good);
            if (!good) {
                char log[4096] = {};
                glGetShaderInfoLog(shader, sizeof log, nullptr, log);
                throw runtime_error(name + " " + log);
            }
            glAttachShader(id, shader);
            glDeleteShader(shader);
        }
        glLinkProgram(id);
        GLint ok;
        glGetProgramiv(id, GL_LINK_STATUS, &ok);
        if (!ok) {
            char log[4096] = {};
            glGetProgramInfoLog(id, sizeof log, nullptr, log);
            throw runtime_error(log);
        }
    }
    void mat(const char* name, const Matrix4& m) {
        glUniformMatrix4fv((*this)[name], 1, GL_FALSE, m.elements.data());
    }
};
struct Surface {
    GLuint fb{}, color{}, depth{}, resolve{}, rgba{};
    int width = 0, height = 0;
    void reset() {
        if (!fb)
            return;
        GLuint ids[] = {color, depth, rgba}, frames[] = {fb, resolve};
        glDeleteRenderbuffers(3, ids);
        glDeleteFramebuffers(2, frames);
        *this = {};
    }
    void prepare(int w, int h, int samples) {
        if (w == width && h == height)
            return;
        reset();
        width = w;
        height = h;
        auto attachment = [&](GLuint& name, GLenum at, GLenum type, int n) {
            glGenRenderbuffers(1, &name);
            glBindRenderbuffer(GL_RENDERBUFFER, name);
            if (n > 1)
                glRenderbufferStorageMultisample(GL_RENDERBUFFER, n, type, w, h);
            else
                glRenderbufferStorage(GL_RENDERBUFFER, type, w, h);
            glFramebufferRenderbuffer(GL_FRAMEBUFFER, at, GL_RENDERBUFFER, name);
        };
        glGenFramebuffers(1, &fb);
        glBindFramebuffer(GL_FRAMEBUFFER, fb);
        attachment(color, GL_COLOR_ATTACHMENT0, GL_RGBA8, samples);
        attachment(depth, GL_DEPTH_ATTACHMENT, GL_DEPTH_COMPONENT24, samples);
        require(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE,
                "Incomplete scene framebuffer");
        glGenFramebuffers(1, &resolve);
        glBindFramebuffer(GL_FRAMEBUFFER, resolve);
        attachment(rgba, GL_COLOR_ATTACHMENT0, GL_RGBA8, 1);
        require(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE,
                "Missing resolve target");
    }
    void read(std::span<uint8_t> pixels) {
        glBindFramebuffer(GL_READ_FRAMEBUFFER, fb);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, resolve);
        glBlitFramebuffer(0, 0, width, height, 0, height, width, 0, GL_COLOR_BUFFER_BIT, GL_NEAREST);
        glBindFramebuffer(GL_READ_FRAMEBUFFER, resolve);
        glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    }
};
struct Item {
    Resource* res;
    Matrix4 model;
    const float* data;
    int flags;
    float z;
};
} // namespace

struct Stage::Impl {
    CGLContextObj ctx = nullptr;
    Program scene, shadow;
    std::unordered_map<int, std::unique_ptr<Resource>> meshes;
    std::unordered_map<int, GLuint> images;
    Surface view, sticker;
    GLuint shadowFbo{}, shade{};
    int samples = 4, resolution = 1536;
    OrthographicCamera camera, light;
    Frustum eyeFrustum, lightFrustum;
    vector<Item> opaque, alpha, casters;
    size_t frames = 0, drawCalls = 0, triangles = 0;
    std::string hardware;
    void current() {
        if (CGLGetCurrentContext() != ctx)
            CGLSetCurrentContext(ctx);
    }
    void setup(const std::filesystem::path& root, int quality) {
        for (bool gpu : {true, false}) {
            CGLPixelFormatAttribute attrs[] = {
                kCGLPFAOpenGLProfile, CGLPixelFormatAttribute(kCGLOGLPVersion_3_2_Core),
                gpu ? kCGLPFAAccelerated : kCGLPFAAllowOfflineRenderers, CGLPixelFormatAttribute(0)};
            CGLPixelFormatObj f = nullptr;
            GLint n = 0;
            if (CGLChoosePixelFormat(attrs, &f, &n) == kCGLNoError && f) {
                auto error = CGLCreateContext(f, nullptr, &ctx);
                CGLDestroyPixelFormat(f);
                if (!error)
                    break;
            }
        }
        require(ctx, "No desktop OpenGL context");
        current();
        hardware = reinterpret_cast<const char*>(glGetString(GL_RENDERER));
        std::cerr << "[Town16] " << hardware << ", OpenGL " << glGetString(GL_VERSION) << "\n";
        GLint maxSamples = 0;
        glGetIntegerv(GL_MAX_SAMPLES, &maxSamples);
        samples = std::min(quality ? 4 : 1, std::max(1, maxSamples));
        resolution = quality ? 1536 : 768;
        scene.load(root, "scene");
        shadow.load(root, "shadow");
        glGenTextures(1, &shade);
        glBindTexture(GL_TEXTURE_2D, shade);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, resolution, resolution, 0, GL_DEPTH_COMPONENT,
                     GL_UNSIGNED_INT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
        glGenFramebuffers(1, &shadowFbo);
        glBindFramebuffer(GL_FRAMEBUFFER, shadowFbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, shade, 0);
        glReadBuffer(GL_NONE);
        glDrawBuffer(GL_NONE);
        require(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE, "No shadow target");
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LEQUAL);
        glEnable(GL_MULTISAMPLE);
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    }
    ~Impl() {
        if (!ctx)
            return;
        current();
        meshes.clear();
        view.reset();
        sticker.reset();
        for (auto& [i, tex] : images)
            glDeleteTextures(1, &tex);
        glDeleteTextures(1, &shade);
        glDeleteFramebuffers(1, &shadowFbo);
        glDeleteProgram(scene.id);
        glDeleteProgram(shadow.id);
        CGLSetCurrentContext(nullptr);
        CGLDestroyContext(ctx);
    }
    Resource& mesh(int id) {
        auto it = meshes.find(id);
        if (it == meshes.end())
            throw runtime_error("Unknown mesh " + std::to_string(id));
        return *it->second;
    }
    // Bake pieces relative to their common parent. Parts around different joints
    // stay separate, so arms, eyes, hair accessories and legs can still animate.
    Geometry combine(F recipe) {
        require(!recipe.empty() && recipe.size() % 20 == 0, "Invalid merge packet");
        vector<float> xyz, colors;
        vector<unsigned> indices;
        for (size_t i = 0; i < recipe.size(); i += 20) {
            const float* part = recipe.data() + i;
            auto& g = *mesh(int(part[0])).geo;
            Matrix4 model = matrix(part + 4);
            auto& pos = g.getAttribute<float>("position")->array();
            auto rgb = g.getAttribute<float>("color");
            unsigned base = unsigned(xyz.size() / 3);
            for (size_t v = 0; v < pos.size(); v += 3) {
                Vector3 local = vec(pos.data() + v);
                local.applyMatrix4(model);
                xyz.insert(xyz.end(), {local.x, local.y, local.z});
                auto c = rgb ? rgb->array().data() + v : part + 1;
                colors.insert(colors.end(), c, c + 3);
            }
            if (auto ids = g.getIndex())
                for (unsigned j : ids->array())
                    indices.push_back(base + j);
            else
                for (unsigned j = 0; j < pos.size() / 3; j++)
                    indices.push_back(base + j);
        }
        return geometry(std::move(xyz), std::move(indices), std::move(colors));
    }
    void render(F packet, int w, int h, std::span<uint8_t> out);
};

Stage::Stage(const std::filesystem::path& root, int quality) : p(std::make_unique<Impl>()) {
    p->setup(root, quality);
}
Stage::~Stage() = default;
void Stage::shape(int id, int kind, F a) {
    Geometry g;
    switch (kind) {
    case 1:
        g = BoxGeometry::create();
        break;
    case 2:
        require(a.size() == 1 && a[0] >= 0 && a[0] <= 12, "Bad sphere");
        g = IcosahedronGeometry::create(1, a[0]);
        break;
    case 3:
        require(a.size() == 3 && a[2] >= 3 && a[2] <= 1024, "Bad tube");
        g = CylinderGeometry::create(a[0], a[1], 1, unsigned(a[2]));
        break;
    case 4:
        require(a.size() == 2 && a[1] >= 3 && a[1] <= 1024, "Bad torus");
        g = TorusGeometry::create(1, a[0], 5, unsigned(a[1]));
        break;
    case 5:
        g = loft(a);
        break;
    case 6:
        g = p->combine(a);
        break;
    case 7:
        g = PlaneGeometry::create();
        break;
    case 8: {
        require(a.size() == 2 && a[0] >= 0 && a[0] <= 3 && a[1] >= 0 && a[1] <= 3, "Invalid weather");
        if (a[0] == 2)
            g = CylinderGeometry::create(.011f, .019f, .47f, 4);
        else
            g = IcosahedronGeometry::create(a[0] == 3 ? .056f : a[1] == 1 ? .037f : .082f, 0);
        break;
    }
    default:
        throw runtime_error("Unknown primitive");
    }
    p->meshes[id] = std::make_unique<Resource>(std::move(g));
    if (kind == 8)
        p->meshes[id]->makeWeather(int(a[0]), int(a[1]));
}
void Stage::custom(int id, F xyz, F rgb, F uv, std::span<const uint32_t> idx) {
    auto g = geometry({xyz.begin(), xyz.end()}, {idx.begin(), idx.end()}, {rgb.begin(), rgb.end()},
                      {uv.begin(), uv.end()});
    p->meshes[id] = std::make_unique<Resource>(std::move(g));
}
void Stage::release(int id, bool image) {
    p->current();
    if (image) {
        if (auto it = p->images.find(id); it != p->images.end()) {
            glDeleteTextures(1, &it->second);
            p->images.erase(it);
        }
    } else
        p->meshes.erase(id);
}
float Stage::intersect(int id, F q) {
    require(q.size() == 22, "Bad picking ray");
    auto& res = p->mesh(id);
    *res.mesh->matrixWorld = matrix(q.data());
    Raycaster ray(vec(q.data() + 16), vec(q.data() + 19));
    std::vector<Intersection> hits;
    res.mesh->raycast(ray, hits);
    float nearest = std::numeric_limits<float>::infinity();
    for (auto& h : hits)
        nearest = std::min(nearest, h.distance);
    return nearest;
}
void Stage::bounds(int id, F m, std::span<float> values) {
    require(m.size() == 16 && values.size() == 6, "Bad bounds");
    auto& pos = p->mesh(id).geo->getAttribute<float>("position")->array();
    Matrix4 model = matrix(m.data());
    Box3 box;
    for (size_t i = 0; i < pos.size(); i += 3)
        box.expandByPoint(vec(pos.data() + i).applyMatrix4(model));
    auto a = box.min(), b = box.max();
    values[0] = a.x;
    values[1] = a.y;
    values[2] = a.z;
    values[3] = b.x;
    values[4] = b.y;
    values[5] = b.z;
}
void Stage::texture(int id, int w, int h, std::span<const uint8_t> pix, bool srgbMap) {
    require(w > 0 && h > 0 && w <= 8192 && h <= 8192 && pix.size() == size_t(w) * h * 4, "Invalid texture");
    p->current();
    GLuint& tex = p->images[id];
    if (!tex)
        glGenTextures(1, &tex);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, srgbMap ? GL_SRGB8_ALPHA8 : GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE,
                 pix.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glGenerateMipmap(GL_TEXTURE_2D);
}

void Stage::Impl::render(F packet, int w, int h, std::span<uint8_t> out) {
    require(w > 0 && h > 0 && w <= 8192 && h <= 8192 && out.size() >= size_t(w) * h * 4,
            "Invalid render target");
    require(packet.size() >= 128 && packet[0] >= 0 && packet[0] <= float((packet.size() - 128) / 32),
            "Invalid frame data");
    current();
    const auto* d = packet.data();
    auto& output = (int(d[63]) & 2) ? sticker : view;
    output.prepare(w, h, samples);
    auto setCamera = [](OrthographicCamera& c, const float* frustum, float zoom) {
        c.left = frustum[0];
        c.right = frustum[1];
        c.top = frustum[2];
        c.bottom = frustum[3];
        c.nearPlane = frustum[4];
        c.farPlane = frustum[5];
        c.zoom = zoom;
        c.updateProjectionMatrix();
    };
    setCamera(camera, d + 1, d[7]);
    camera.matrixAutoUpdate = false;
    *camera.matrix = matrix(d + 8);
    camera.updateMatrixWorld(true);
    Matrix4 viewProj;
    viewProj.multiplyMatrices(camera.projectionMatrix, camera.matrixWorldInverse);
    eyeFrustum.setFromProjectionMatrix(viewProj);
    const bool shadows = (int(d[63]) & 1) != 0;
    Matrix4 lightVP;
    Vector3 dir = vec(d + 42).sub(vec(d + 45)).normalize();
    if (shadows) {
        setCamera(light, d + 48, 1);
        light.position = vec(d + 42);
        light.lookAt(vec(d + 45));
        light.updateMatrixWorld(true);
        lightVP.multiplyMatrices(light.projectionMatrix, light.matrixWorldInverse);
        lightFrustum.setFromProjectionMatrix(lightVP);
    }
    opaque.clear();
    alpha.clear();
    casters.clear();
    for (int i = 0; i < int(d[0]); i++) {
        auto a = d + 128 + i * 32;
        auto& r = mesh(int(a[0]));
        auto model = matrix(a + 16);
        Sphere s = *r.geo->boundingSphere;
        s.applyMatrix4(model);
        int flags = int(a[1]);
        if (!r.particles.empty())
            flags |= 8192;
        if (shadows && (flags & 2) && lightFrustum.intersectsSphere(s))
            casters.push_back({&r, model, a, flags, 0});
        if (a[9] && !eyeFrustum.intersectsSphere(s))
            continue;
        float z = s.center.applyMatrix4(camera.matrixWorldInverse).z;
        ((flags & 8) ? alpha : opaque).push_back({&r, model, a, flags, z});
    }
    std::stable_sort(alpha.begin(), alpha.end(), [](const Item& a, const Item& b) {
        return a.data[3] == b.data[3] ? a.z < b.z : a.data[3] < b.data[3];
    });
    std::stable_sort(opaque.begin(), opaque.end(), [](const Item& a, const Item& b) {
        return a.data[3] == b.data[3] ? a.z > b.z : a.data[3] < b.data[3];
    });
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    if (shadows) {
        glBindFramebuffer(GL_FRAMEBUFFER, shadowFbo);
        glViewport(0, 0, resolution, resolution);
        glClear(GL_DEPTH_BUFFER_BIT);
        glUseProgram(shadow.id);
        Matrix4 mvp;
        for (const auto& obj : casters) {
            mvp.multiplyMatrices(lightVP, obj.model);
            shadow.mat("mvp", mvp);
            obj.res->draw();
        }
    }
    glBindFramebuffer(GL_FRAMEBUFFER, output.fb);
    glViewport(0, 0, w, h);
    glClearColor(srgb(d[24]), srgb(d[25]), srgb(d[26]), d[27]);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(scene.id);
    scene.mat("projection", camera.projectionMatrix);
    scene.mat("view", camera.matrixWorldInverse);
    scene.mat("lightVP", lightVP);
    glUniform4fv(scene["fog"], 1, d + 28);
    glUniform1f(scene["fogFar"], d[32]);
    glUniform3fv(scene["sky"], 1, d + 33);
    glUniform3fv(scene["ground"], 1, d + 36);
    glUniform3fv(scene["keyColor"], 1, d + 39);
    glUniform3f(scene["keyDir"], dir.x, dir.y, dir.z);
    glUniform3fv(scene["fillColor"], 1, d + 56);
    glUniform3fv(scene["fillDir"], 1, d + 59);
    glUniform1f(scene["bias"], d[54]);
    glUniform1f(scene["normalBias"], d[55]);
    glUniform1i(scene["hasShadows"], shadows);
    const int n = std::clamp(int(d[62]), 0, 8);
    glUniform1i(scene["pointCount"], n);
    if (n) {
        glUniform4fv(scene["pointPos"], n, d + 64);
        glUniform4fv(scene["pointRGB"], n, d + 96);
    }
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, shade);
    glUniform1i(scene["shadowMap"], 1);
    glActiveTexture(GL_TEXTURE0);
    glUniform1i(scene["decal"], 0);
    GLint uPaint = scene["paint"], uFlags = scene["flags"], uModel = scene["model"], uMap = scene["hasMap"],
          uTime = scene["clockTime"], uWind = scene["wind"];
    auto renderList = [&](const vector<Item>& list) {
        int last = -1, lastMap = -1;
        for (auto& obj : list) {
            int flags = obj.flags;
            if (last != flags) {
                glUniform1i(uFlags, flags);
                glDepthMask(flags & 16 ? GL_FALSE : GL_TRUE);
                if (flags & 4096)
                    glDisable(GL_DEPTH_TEST);
                else
                    glEnable(GL_DEPTH_TEST);
                if (flags & 1024)
                    glDisable(GL_CULL_FACE);
                else {
                    glEnable(GL_CULL_FACE);
                    glCullFace(GL_BACK);
                }
                if (flags & 8)
                    glBlendFuncSeparate(GL_SRC_ALPHA, (flags & 32) ? GL_ONE : GL_ONE_MINUS_SRC_ALPHA,
                                        GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
                last = flags;
            }
            auto a = obj.data;
            int mapId = int(a[2]);
            if (lastMap != mapId) {
                glUniform1i(uMap, mapId > 0);
                if (mapId > 0)
                    glBindTexture(GL_TEXTURE_2D, images.at(mapId));
                lastMap = mapId;
            }
            glUniform4fv(uPaint, 1, a + 4);
            glUniform1f(uTime, a[8]);
            if (flags & 8192)
                glUniform4f(uWind, a[10], a[11], a[12], obj.res->fallRate);
            glUniformMatrix4fv(uModel, 1, GL_FALSE, obj.model.elements.data());
            obj.res->draw();
            triangles += obj.res->count / 3 * std::max<size_t>(1, obj.res->particles.size() / 4);
        }
    };
    renderList(opaque);
    glEnable(GL_BLEND);
    renderList(alpha);
    glDepthMask(GL_TRUE);
    output.read(out);
    frames++;
    drawCalls += alpha.size() + opaque.size();
    if (auto err = glGetError(); err != GL_NO_ERROR)
        throw runtime_error("GL error " + std::to_string(err));
}
void Stage::draw(F d, int w, int h, std::span<uint8_t> out) {
    p->render(d, w, h, out);
}
std::string Stage::stats() const {
    std::ostringstream os;
    os << p->hardware << " | " << p->frames << " frames, " << p->drawCalls << " draws, " << p->triangles
       << " triangles, " << p->meshes.size() << " meshes";
    return os.str();
}
} // namespace town
