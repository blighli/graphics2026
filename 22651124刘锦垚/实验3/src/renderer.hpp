#pragma once
#include "gl_api.hpp"
#include "camera.hpp"

struct Display {
    bool lights[4] = {true, true, true, true};
    bool wire = false, occlusion = true, playing = false;
    float phase = .32f;
};

class Renderer {
public:
    explicit Renderer(const fs::path& shaderDir);
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;
    void upload(const Model& model);
    void draw(const Model& model, const Camera& cam, const Display& state,
              bool train, int width, int height);
private:
    struct DepthMap {
        GLuint fbo = 0, texture = 0;
        int w = 0, h = 0;
        void resize(int width, int height);
        void bind() const;
        ~DepthMap();
    } shadow, screen;

    GLuint vao = 0, vbo = 0, surface = 0, depth = 0;
};

void captureBMP(const fs::path& path, int width, int height);
