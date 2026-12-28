#include "renderer.hpp"
#include "path_util.hpp"

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <algorithm>
#include <cstddef>
#include <fstream>
#include <sstream>
#include <vector>

namespace fs = std::filesystem;

namespace gm {
namespace {

bool read_file_bytes(const fs::path &p, std::vector<unsigned char> &out, std::string &err) {
    std::ifstream in(p, std::ios::binary | std::ios::ate);
    if (!in) {
        err = "Cannot open file: " + path_to_utf8(p);
        return false;
    }
    std::streamsize sz = in.tellg();
    if (sz < 0) {
        err = "Cannot measure file size: " + path_to_utf8(p);
        return false;
    }
    in.seekg(0, std::ios::beg);
    out.resize(static_cast<std::size_t>(sz));
    if (sz > 0 && !in.read(reinterpret_cast<char *>(out.data()), sz)) {
        err = "Failed reading file: " + path_to_utf8(p);
        return false;
    }
    return true;
}

bool read_file_text(const fs::path &p, std::string &out, std::string &err) {
    std::vector<unsigned char> bytes;
    if (!read_file_bytes(p, bytes, err)) return false;
    out.assign(reinterpret_cast<const char *>(bytes.data()), bytes.size());
    return true;
}

GLuint compile_shader(GLenum stage, const fs::path &path, std::string &err) {
    std::string src;
    if (!read_file_text(path, src, err)) return 0;
    GLuint sh = glCreateShader(stage);
    const GLchar *ptr = src.c_str();
    glShaderSource(sh, 1, &ptr, nullptr);
    glCompileShader(sh);

    GLint ok = 0;
    glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048] = {};
        glGetShaderInfoLog(sh, static_cast<GLsizei>(sizeof(log)), nullptr, log);
        err = "Shader compile failed (" + path_to_utf8(path) + "):\n" + log;
        glDeleteShader(sh);
        return 0;
    }
    return sh;
}

GLuint build_program(const fs::path &vert_path, const fs::path &frag_path, std::string &err) {
    GLuint vs = compile_shader(GL_VERTEX_SHADER, vert_path, err);
    if (!vs) return 0;
    GLuint fs = compile_shader(GL_FRAGMENT_SHADER, frag_path, err);
    if (!fs) {
        glDeleteShader(vs);
        return 0;
    }
    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    glDeleteShader(vs);
    glDeleteShader(fs);

    GLint ok = 0;
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048] = {};
        glGetProgramInfoLog(prog, static_cast<GLsizei>(sizeof(log)), nullptr, log);
        err = "Shader link failed:\n" + std::string(log);
        glDeleteProgram(prog);
        return 0;
    }
    return prog;
}

GLuint create_solid_texture(unsigned char r, unsigned char g, unsigned char b, unsigned char a) {
    unsigned char px[4] = {r, g, b, a};
    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glBindTexture(GL_TEXTURE_2D, 0);
    return tex;
}

}  // namespace

bool find_resource_root(const char *argv0, fs::path &out_root) {
    std::vector<fs::path> candidates;
    std::error_code ec;
    fs::path cwd = fs::current_path(ec);
    if (!ec) {
        candidates.push_back(cwd);
        candidates.push_back(cwd.parent_path());
    }
    if (argv0 && argv0[0] != '\0') {
        fs::path exe = path_from_utf8_or_native(argv0);
        if (exe.is_relative() && !ec) exe = cwd / exe;
        fs::path exe_dir = exe.parent_path();
        if (!exe_dir.empty()) {
            candidates.push_back(exe_dir);
            candidates.push_back(exe_dir.parent_path());
        }
    }
    for (const auto &dir : candidates) {
        if (dir.empty()) continue;
        if (fs::is_regular_file(dir / "shaders/model.vert", ec) &&
            fs::is_regular_file(dir / "shaders/model.frag", ec)) {
            out_root = dir;
            return true;
        }
    }
    return false;
}

Renderer::~Renderer() {
    shutdown();
}

bool Renderer::init(const fs::path &resource_root, std::string &err) {
    shutdown();

    prog_depth_ = build_program(resource_root / "shaders/depth.vert",
                                resource_root / "shaders/depth.frag", err);
    if (!prog_depth_) return false;
    prog_backdrop_ = build_program(resource_root / "shaders/backdrop.vert",
                                   resource_root / "shaders/backdrop.frag", err);
    if (!prog_backdrop_) { shutdown(); return false; }
    prog_stage_ = build_program(resource_root / "shaders/stage.vert",
                                resource_root / "shaders/stage.frag", err);
    if (!prog_stage_) { shutdown(); return false; }
    prog_model_ = build_program(resource_root / "shaders/model.vert",
                                resource_root / "shaders/model.frag", err);
    if (!prog_model_) { shutdown(); return false; }

    // 2048x2048 shadow depth map + FBO
    glGenFramebuffers(1, &shadow_fbo_);
    glGenTextures(1, &shadow_tex_);
    glBindTexture(GL_TEXTURE_2D, shadow_tex_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, kShadowSize, kShadowSize,
                 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    const float border_col[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border_col);

    glBindFramebuffer(GL_FRAMEBUFFER, shadow_fbo_);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, shadow_tex_, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    GLenum fbo_status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, 0);
    if (fbo_status != GL_FRAMEBUFFER_COMPLETE) {
        err = "Shadow map framebuffer incomplete.";
        shutdown();
        return false;
    }

    // Empty VAO for full-screen backdrop triangle
    glGenVertexArrays(1, &dummy_vao_);

    // Stage ground tabletop quad at y = 0
    const float s = 7.2f;
    const float stage_verts[18] = {
        -s, 0.0f, -s,
        -s, 0.0f,  s,
         s, 0.0f,  s,
        -s, 0.0f, -s,
         s, 0.0f,  s,
         s, 0.0f, -s
    };
    glGenVertexArrays(1, &stage_vao_);
    glGenBuffers(1, &stage_vbo_);
    glBindVertexArray(stage_vao_);
    glBindBuffer(GL_ARRAY_BUFFER, stage_vbo_);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(sizeof(stage_verts)), stage_verts, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, static_cast<GLsizei>(3 * sizeof(float)), nullptr);
    glBindVertexArray(0);

    default_white_tex_ = create_solid_texture(255, 255, 255, 255);
    default_normal_tex_ = create_solid_texture(128, 128, 255, 255);

    // Static texture unit assignments
    glUseProgram(prog_stage_);
    glUniform1i(glGetUniformLocation(prog_stage_, "uShadowMap"), 0);

    glUseProgram(prog_model_);
    glUniform1i(glGetUniformLocation(prog_model_, "uAlbedoMap"), 0);
    glUniform1i(glGetUniformLocation(prog_model_, "uNormalMap"), 1);
    glUniform1i(glGetUniformLocation(prog_model_, "uRoughnessMap"), 2);
    glUniform1i(glGetUniformLocation(prog_model_, "uMetallicMap"), 3);
    glUniform1i(glGetUniformLocation(prog_model_, "uShadowMap"), 4);
    glUseProgram(0);

    initialized_ = true;
    return true;
}

void Renderer::destroy_model_gpu(std::vector<GpuBatch> &batches, std::vector<GLuint> &owned_textures) {
    for (auto &b : batches) {
        if (b.vbo) glDeleteBuffers(1, &b.vbo);
        if (b.vao) glDeleteVertexArrays(1, &b.vao);
    }
    batches.clear();
    if (!owned_textures.empty()) {
        glDeleteTextures(static_cast<GLsizei>(owned_textures.size()), owned_textures.data());
        owned_textures.clear();
    }
}

void Renderer::shutdown() {
    if (!initialized_ && !prog_depth_ && !shadow_fbo_) return;
    destroy_model_gpu(batches_, model_textures_);
    materials_.clear();

    if (default_white_tex_) { glDeleteTextures(1, &default_white_tex_); default_white_tex_ = 0; }
    if (default_normal_tex_) { glDeleteTextures(1, &default_normal_tex_); default_normal_tex_ = 0; }
    if (stage_vbo_) { glDeleteBuffers(1, &stage_vbo_); stage_vbo_ = 0; }
    if (stage_vao_) { glDeleteVertexArrays(1, &stage_vao_); stage_vao_ = 0; }
    if (dummy_vao_) { glDeleteVertexArrays(1, &dummy_vao_); dummy_vao_ = 0; }
    if (shadow_tex_) { glDeleteTextures(1, &shadow_tex_); shadow_tex_ = 0; }
    if (shadow_fbo_) { glDeleteFramebuffers(1, &shadow_fbo_); shadow_fbo_ = 0; }
    if (prog_depth_) { glDeleteProgram(prog_depth_); prog_depth_ = 0; }
    if (prog_backdrop_) { glDeleteProgram(prog_backdrop_); prog_backdrop_ = 0; }
    if (prog_stage_) { glDeleteProgram(prog_stage_); prog_stage_ = 0; }
    if (prog_model_) { glDeleteProgram(prog_model_); prog_model_ = 0; }
    initialized_ = false;
}

GLuint Renderer::load_texture_cached(const fs::path &path, bool single_channel, std::string &err) {
    std::vector<unsigned char> file_bytes;
    if (!read_file_bytes(path, file_bytes, err)) {
        return 0;
    }
    stbi_set_flip_vertically_on_load(1);
    int w = 0, h = 0, ch = 0;
    int req = single_channel ? 1 : 4;
    unsigned char *pixels = stbi_load_from_memory(
        file_bytes.data(), static_cast<int>(file_bytes.size()), &w, &h, &ch, req);
    if (!pixels || w <= 0 || h <= 0) {
        err = "Failed decoding texture (" + path_to_utf8(path) + "): " +
              (stbi_failure_reason() ? stbi_failure_reason() : "unknown error");
        if (pixels) stbi_image_free(pixels);
        return 0;
    }

    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    if (single_channel) {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, w, h, 0, GL_RED, GL_UNSIGNED_BYTE, pixels);
    } else {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    }
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, 0);
    stbi_image_free(pixels);
    return tex;
}

bool Renderer::upload_model(const ModelData &model, std::string &err) {
    if (!initialized_) {
        err = "Renderer not initialized.";
        return false;
    }

    std::vector<GpuMaterial> new_mats;
    std::vector<GpuBatch> new_batches;
    std::vector<GLuint> new_textures;
    std::map<std::pair<std::string, bool>, GLuint> tex_cache;

    auto resolve_tex = [&](const fs::path &p, bool single_channel, bool &has_flag, GLuint fallback) -> GLuint {
        has_flag = false;
        if (p.empty()) return fallback;
        std::error_code ec;
        if (!fs::is_regular_file(p, ec)) {
            return fallback;
        }
        auto key = std::make_pair(path_to_utf8(p), single_channel);
        auto it = tex_cache.find(key);
        if (it != tex_cache.end()) {
            has_flag = true;
            return it->second;
        }
        std::string tex_err;
        GLuint id = load_texture_cached(p, single_channel, tex_err);
        if (!id) {
            return fallback;
        }
        tex_cache[key] = id;
        new_textures.push_back(id);
        has_flag = true;
        return id;
    };

    new_mats.reserve(model.materials.size());
    for (const auto &m : model.materials) {
        GpuMaterial gm_mat;
        gm_mat.albedo = m.albedo;
        gm_mat.emissive = m.emissive;
        gm_mat.roughness = m.roughness;
        gm_mat.metallic = m.metallic;
        bool dummy_albedo = false;
        gm_mat.albedo_tex = resolve_tex(m.albedo_map, false, dummy_albedo, default_white_tex_);
        gm_mat.normal_tex = resolve_tex(m.normal_map, false, gm_mat.has_normal_map, default_normal_tex_);
        gm_mat.roughness_tex = resolve_tex(m.roughness_map, true, gm_mat.has_roughness_map, default_white_tex_);
        gm_mat.metallic_tex = resolve_tex(m.metallic_map, true, gm_mat.has_metallic_map, default_white_tex_);
        new_mats.push_back(gm_mat);
    }

    new_batches.reserve(model.batches.size());
    for (const auto &b : model.batches) {
        if (b.vertices.empty()) continue;
        GpuBatch gb;
        gb.material_index = std::clamp(b.material_index, 0, static_cast<int>(new_mats.size()) - 1);
        gb.is_turntable = b.is_turntable;
        gb.vertex_count = static_cast<GLsizei>(b.vertices.size());

        glGenVertexArrays(1, &gb.vao);
        glGenBuffers(1, &gb.vbo);
        glBindVertexArray(gb.vao);
        glBindBuffer(GL_ARRAY_BUFFER, gb.vbo);
        glBufferData(GL_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(b.vertices.size() * sizeof(Vertex)),
                     b.vertices.data(), GL_STATIC_DRAW);

        const GLsizei stride = static_cast<GLsizei>(sizeof(Vertex));
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride,
                              reinterpret_cast<const void *>(offsetof(Vertex, pos)));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride,
                              reinterpret_cast<const void *>(offsetof(Vertex, normal)));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride,
                              reinterpret_cast<const void *>(offsetof(Vertex, uv)));
        glEnableVertexAttribArray(3);
        glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, stride,
                              reinterpret_cast<const void *>(offsetof(Vertex, tangent)));
        glBindVertexArray(0);
        new_batches.push_back(gb);
    }

    if (new_batches.empty()) {
        destroy_model_gpu(new_batches, new_textures);
        err = "Model produced no GPU batches.";
        return false;
    }

    destroy_model_gpu(batches_, model_textures_);
    materials_ = std::move(new_mats);
    batches_ = std::move(new_batches);
    model_textures_ = std::move(new_textures);
    turntable_pivot_ = model.turntable_pivot;
    has_turntable_ = model.has_turntable;
    return true;
}

Mat4 Renderer::compute_light_vp() const {
    Vec3 key_dir = normalize({-0.58f, 0.78f, 0.56f});
    Vec3 focus{0.0f, 1.55f, 0.0f};
    Vec3 light_pos = focus + key_dir * 8.5f;
    Mat4 light_view = mat4_look_at(light_pos, focus, {0.0f, 1.0f, 0.0f});
    Mat4 light_proj = mat4_ortho(-3.8f, 3.8f, -3.8f, 3.8f, 1.0f, 18.0f);
    return mat4_mul(light_proj, light_view);
}

void Renderer::render(const Camera &cam, int fb_w, int fb_h, const RenderOptions &opts) {
    if (!initialized_ || fb_w <= 0 || fb_h <= 0) return;

    Mat4 light_vp = compute_light_vp();
    Mat4 tt_model = mat4_identity();
    if (has_turntable_ && std::fabs(opts.turntable_angle_rad) > 1e-6f) {
        Mat4 to_origin = mat4_translate(-turntable_pivot_);
        Mat4 rot = mat4_rotate_y(opts.turntable_angle_rad);
        Mat4 back = mat4_translate(turntable_pivot_);
        tt_model = mat4_mul(back, mat4_mul(rot, to_origin));
    }

    // Pass 1: 2048x2048 directional key-light shadow depth map
    if (opts.shadow_on && opts.light_on[0]) {
        glViewport(0, 0, kShadowSize, kShadowSize);
        glBindFramebuffer(GL_FRAMEBUFFER, shadow_fbo_);
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        glDisable(GL_CULL_FACE);
        glClear(GL_DEPTH_BUFFER_BIT);

        glUseProgram(prog_depth_);
        GLint loc_lvp = glGetUniformLocation(prog_depth_, "uLightVP");
        GLint loc_mod = glGetUniformLocation(prog_depth_, "uModel");
        glUniformMatrix4fv(loc_lvp, 1, GL_FALSE, light_vp.m);

        for (const auto &b : batches_) {
            const Mat4 &m = b.is_turntable ? tt_model : mat4_identity();
            glUniformMatrix4fv(loc_mod, 1, GL_FALSE, m.m);
            glBindVertexArray(b.vao);
            glDrawArrays(GL_TRIANGLES, 0, b.vertex_count);
        }
        glBindVertexArray(0);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }

    // Pass 2: Main viewport
    glViewport(0, 0, fb_w, fb_h);
    glEnable(GL_MULTISAMPLE);
    glClearColor(0.03f, 0.034f, 0.046f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    float lights_vec[3] = {
        opts.light_on[0] ? 1.0f : 0.0f,
        opts.light_on[1] ? 1.0f : 0.0f,
        opts.light_on[2] ? 1.0f : 0.0f
    };

    // 2A: Studio dark vignette backdrop
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_BLEND);
    glUseProgram(prog_backdrop_);
    glUniform3fv(glGetUniformLocation(prog_backdrop_, "uLights"), 1, lights_vec);
    glBindVertexArray(dummy_vao_);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray(0);

    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);

    float aspect = static_cast<float>(fb_w) / static_cast<float>(fb_h);
    Mat4 vp = mat4_mul(cam.proj_matrix(aspect), cam.view_matrix());
    Vec3 eye = cam.position();
    float eye_arr[3] = {eye.x, eye.y, eye.z};

    // 2B: Shadow-receiving fading display tabletop
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(prog_stage_);
    glUniformMatrix4fv(glGetUniformLocation(prog_stage_, "uViewProj"), 1, GL_FALSE, vp.m);
    glUniformMatrix4fv(glGetUniformLocation(prog_stage_, "uLightVP"), 1, GL_FALSE, light_vp.m);
    glUniform3fv(glGetUniformLocation(prog_stage_, "uEye"), 1, eye_arr);
    glUniform3fv(glGetUniformLocation(prog_stage_, "uLights"), 1, lights_vec);
    glUniform1i(glGetUniformLocation(prog_stage_, "uShadowOn"), opts.shadow_on ? 1 : 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, shadow_tex_);
    glBindVertexArray(stage_vao_);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    glDisable(GL_BLEND);

    // 2C: Main PBR Model Pass
    glUseProgram(prog_model_);
    glUniformMatrix4fv(glGetUniformLocation(prog_model_, "uViewProj"), 1, GL_FALSE, vp.m);
    glUniformMatrix4fv(glGetUniformLocation(prog_model_, "uLightVP"), 1, GL_FALSE, light_vp.m);
    glUniform3fv(glGetUniformLocation(prog_model_, "uEye"), 1, eye_arr);
    glUniform3fv(glGetUniformLocation(prog_model_, "uLights"), 1, lights_vec);
    glUniform1i(glGetUniformLocation(prog_model_, "uShadowOn"), opts.shadow_on ? 1 : 0);

    GLint loc_model = glGetUniformLocation(prog_model_, "uModel");
    GLint loc_nmat = glGetUniformLocation(prog_model_, "uNormalMat");
    GLint loc_albedo = glGetUniformLocation(prog_model_, "uBaseAlbedo");
    GLint loc_emissive = glGetUniformLocation(prog_model_, "uEmissive");
    GLint loc_rough = glGetUniformLocation(prog_model_, "uRoughness");
    GLint loc_metal = glGetUniformLocation(prog_model_, "uMetallic");
    GLint loc_has_nm = glGetUniformLocation(prog_model_, "uHasNormalMap");
    GLint loc_has_rm = glGetUniformLocation(prog_model_, "uHasRoughnessMap");
    GLint loc_has_mm = glGetUniformLocation(prog_model_, "uHasMetallicMap");
    GLint loc_wire = glGetUniformLocation(prog_model_, "uWireframe");

    glActiveTexture(GL_TEXTURE0 + 4);
    glBindTexture(GL_TEXTURE_2D, shadow_tex_);

    Mat4 id_m = mat4_identity();
    Mat3 id_n = mat4_normal_matrix(id_m);
    Mat3 tt_n = mat4_normal_matrix(tt_model);

    glUniform1i(loc_wire, 0);
    for (const auto &b : batches_) {
        const GpuMaterial &mat = materials_[static_cast<std::size_t>(b.material_index)];
        const Mat4 &m = b.is_turntable ? tt_model : id_m;
        const Mat3 &nm = b.is_turntable ? tt_n : id_n;
        glUniformMatrix4fv(loc_model, 1, GL_FALSE, m.m);
        glUniformMatrix3fv(loc_nmat, 1, GL_FALSE, nm.m);

        float alb[3] = {mat.albedo.x, mat.albedo.y, mat.albedo.z};
        float emi[3] = {mat.emissive.x, mat.emissive.y, mat.emissive.z};
        glUniform3fv(loc_albedo, 1, alb);
        glUniform3fv(loc_emissive, 1, emi);
        glUniform1f(loc_rough, mat.roughness);
        glUniform1f(loc_metal, mat.metallic);
        glUniform1i(loc_has_nm, mat.has_normal_map ? 1 : 0);
        glUniform1i(loc_has_rm, mat.has_roughness_map ? 1 : 0);
        glUniform1i(loc_has_mm, mat.has_metallic_map ? 1 : 0);

        glActiveTexture(GL_TEXTURE0 + 0);
        glBindTexture(GL_TEXTURE_2D, mat.albedo_tex);
        glActiveTexture(GL_TEXTURE0 + 1);
        glBindTexture(GL_TEXTURE_2D, mat.normal_tex);
        glActiveTexture(GL_TEXTURE0 + 2);
        glBindTexture(GL_TEXTURE_2D, mat.roughness_tex);
        glActiveTexture(GL_TEXTURE0 + 3);
        glBindTexture(GL_TEXTURE_2D, mat.metallic_tex);

        glBindVertexArray(b.vao);
        glDrawArrays(GL_TRIANGLES, 0, b.vertex_count);
    }

    // 2D: Optional wireframe overlay with polygon offset to prevent z-fighting
    if (opts.wireframe) {
        glUniform1i(loc_wire, 1);
        glEnable(GL_POLYGON_OFFSET_LINE);
        glPolygonOffset(-1.0f, -1.0f);
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        for (const auto &b : batches_) {
            const Mat4 &m = b.is_turntable ? tt_model : id_m;
            glUniformMatrix4fv(loc_model, 1, GL_FALSE, m.m);
            glBindVertexArray(b.vao);
            glDrawArrays(GL_TRIANGLES, 0, b.vertex_count);
        }
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        glDisable(GL_POLYGON_OFFSET_LINE);
    }

    glBindVertexArray(0);
    glUseProgram(0);
}

bool Renderer::save_ppm(const fs::path &out_path, int fb_w, int fb_h, std::string &err) const {
    if (fb_w <= 0 || fb_h <= 0) {
        err = "Invalid framebuffer dimensions for capture.";
        return false;
    }
    std::error_code ec;
    if (out_path.has_parent_path()) {
        fs::create_directories(out_path.parent_path(), ec);
    }
    std::vector<unsigned char> rgb(static_cast<std::size_t>(fb_w) * static_cast<std::size_t>(fb_h) * 3u);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, fb_w, fb_h, GL_RGB, GL_UNSIGNED_BYTE, rgb.data());

    std::ofstream out(out_path, std::ios::binary);
    if (!out) {
        err = "Cannot open capture output: " + path_to_utf8(out_path);
        return false;
    }
    std::string header = "P6\n" + std::to_string(fb_w) + " " + std::to_string(fb_h) + "\n255\n";
    out.write(header.data(), static_cast<std::streamsize>(header.size()));
    const std::size_t row_bytes = static_cast<std::size_t>(fb_w) * 3u;
    for (int y = fb_h - 1; y >= 0; --y) {
        const char *row = reinterpret_cast<const char *>(rgb.data() + static_cast<std::size_t>(y) * row_bytes);
        out.write(row, static_cast<std::streamsize>(row_bytes));
    }
    if (!out) {
        err = "Failed writing capture file: " + path_to_utf8(out_path);
        return false;
    }
    return true;
}

}  // namespace gm
