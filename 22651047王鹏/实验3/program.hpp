#pragma once
#include "gl_api.hpp"
#include "math.hpp"
#include <filesystem>
#include <fstream>
#include <vector>
#include <iterator>
namespace fs = std::filesystem;
using namespace math;

inline std::string readText(const fs::path &path) {
    std::ifstream in(path);
    if (!in)
        throw std::runtime_error("Cannot read: " + path.string());
    return {std::istreambuf_iterator<char>(in), {}};
}
struct Program {
    GLuint id = 0;
    Program(const fs::path &vertex, const fs::path &fragment) {
        auto compile = [](const fs::path &path, GLenum type) {
            auto source = readText(path);
            const char *data = source.c_str();
            GLuint shader = glapi::CreateShader(type);
            glapi::ShaderSource(shader, 1, &data, nullptr);
            glapi::CompileShader(shader);
            GLint ok;
            glapi::GetShaderiv(shader, GL_COMPILE_STATUS, &ok);
            if (!ok) {
                char log[4096]{};
                glapi::GetShaderInfoLog(shader, sizeof(log), nullptr, log);
                glapi::DeleteShader(shader);
                throw std::runtime_error(path.string() + ": " + log);
            }
            return shader;
        };
        GLuint v = compile(vertex, GL_VERTEX_SHADER), f = 0;
        try {
            f = compile(fragment, GL_FRAGMENT_SHADER);
        } catch (...) {
            glapi::DeleteShader(v);
            throw;
        }
        id = glapi::CreateProgram();
        glapi::AttachShader(id, v);
        glapi::AttachShader(id, f);
        glapi::LinkProgram(id);
        glapi::DeleteShader(v);
        glapi::DeleteShader(f);
        GLint ok;
        glapi::GetProgramiv(id, GL_LINK_STATUS, &ok);
        if (!ok) {
            char log[4096]{};
            glapi::GetProgramInfoLog(id, sizeof(log), nullptr, log);
            glapi::DeleteProgram(id);
            id = 0;
            throw std::runtime_error(std::string("Shader link: ") + log);
        }
    }
    ~Program() {
        if (id)
            glapi::DeleteProgram(id);
    }
    Program(const Program &) = delete;
    Program &operator=(const Program &) = delete;
    void use() const { glapi::UseProgram(id); }
    GLint location(const char *n) const { return glapi::GetUniformLocation(id, n); }
    void set(const char *n, int v) const { glapi::Uniform1i(location(n), v); }
    void set(const char *n, float v) const { glapi::Uniform1f(location(n), v); }
    void set(const char *n, Vec3 v) const { glapi::Uniform3f(location(n), v.x, v.y, v.z); }
    void set(const char *n, const Mat4 &v) const {
        glapi::UniformMatrix4fv(location(n), 1, GL_FALSE, v.v.data());
    }
    void pair(const char *n, float a, float b) const { glapi::Uniform2f(location(n), a, b); }
};
