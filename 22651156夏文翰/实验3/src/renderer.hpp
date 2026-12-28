#pragma once

#include "camera.hpp"
#include "gl_api.hpp"
#include "math3d.hpp"
#include "model.hpp"

#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace gm {

struct RenderOptions {
    bool light_on[3] = {true, true, true};
    bool shadow_on = true;
    bool wireframe = false;
    float turntable_angle_rad = 0.0f;
};

bool find_resource_root(const char *argv0, std::filesystem::path &out_root);

class Renderer {
public:
    Renderer() = default;
    ~Renderer();

    Renderer(const Renderer &) = delete;
    Renderer &operator=(const Renderer &) = delete;

    bool init(const std::filesystem::path &resource_root, std::string &err);
    void shutdown();

    // Strong guarantee: creates new GPU resources first, only destroys previous on success.
    bool upload_model(const ModelData &model, std::string &err);

    void render(const Camera &cam, int fb_w, int fb_h, const RenderOptions &opts);
    bool save_ppm(const std::filesystem::path &out_path, int fb_w, int fb_h, std::string &err) const;

private:
    struct GpuMaterial {
        Vec3 albedo{0.76f, 0.74f, 0.70f};
        Vec3 emissive{0.0f, 0.0f, 0.0f};
        float roughness = 0.55f;
        float metallic = 0.0f;
        GLuint albedo_tex = 0;
        GLuint normal_tex = 0;
        GLuint roughness_tex = 0;
        GLuint metallic_tex = 0;
        bool has_normal_map = false;
        bool has_roughness_map = false;
        bool has_metallic_map = false;
    };

    struct GpuBatch {
        GLuint vao = 0;
        GLuint vbo = 0;
        GLsizei vertex_count = 0;
        int material_index = 0;
        bool is_turntable = false;
    };

    GLuint load_texture_cached(const std::filesystem::path &path, bool single_channel, std::string &err);
    void destroy_model_gpu(std::vector<GpuBatch> &batches, std::vector<GLuint> &owned_textures);
    Mat4 compute_light_vp() const;

    static constexpr int kShadowSize = 2048;

    GLuint prog_depth_ = 0;
    GLuint prog_backdrop_ = 0;
    GLuint prog_stage_ = 0;
    GLuint prog_model_ = 0;

    GLuint shadow_fbo_ = 0;
    GLuint shadow_tex_ = 0;

    GLuint dummy_vao_ = 0;
    GLuint stage_vao_ = 0;
    GLuint stage_vbo_ = 0;

    GLuint default_white_tex_ = 0;
    GLuint default_normal_tex_ = 0;

    std::vector<GpuMaterial> materials_;
    std::vector<GpuBatch> batches_;
    std::vector<GLuint> model_textures_;
    Vec3 turntable_pivot_{0.0f, 0.0f, 0.0f};
    bool has_turntable_ = false;
    bool initialized_ = false;
};

}  // namespace gm
