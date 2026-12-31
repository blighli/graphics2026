#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "ResourcePath.h"

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>

class Shader {
public:
    Shader() = default;

    ~Shader() {
        release();
    }

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    Shader(Shader&& other) noexcept
        : m_program(other.m_program), m_uniformCache(std::move(other.m_uniformCache)) {
        other.m_program = 0;
    }

    Shader& operator=(Shader&& other) noexcept {
        if (this != &other) {
            release();
            m_program = other.m_program;
            m_uniformCache = std::move(other.m_uniformCache);
            other.m_program = 0;
        }
        return *this;
    }

    bool loadFromFiles(const std::string& vertexPath, const std::string& fragmentPath) {
        release();
        const auto resolvedVert = ResourcePath::resolveAssetPath(vertexPath);
        const auto resolvedFrag = ResourcePath::resolveAssetPath(fragmentPath);

        std::string vertCode;
        std::string fragCode;
        if (!readTextFile(resolvedVert.string(), vertCode)) {
            std::cerr << "[Shader] Failed to read vertex shader: " << resolvedVert << "\n";
            return false;
        }
        if (!readTextFile(resolvedFrag.string(), fragCode)) {
            std::cerr << "[Shader] Failed to read fragment shader: " << resolvedFrag << "\n";
            return false;
        }

        GLuint vs = compileStage(GL_VERTEX_SHADER, vertCode, resolvedVert.string());
        if (vs == 0) return false;

        GLuint fs = compileStage(GL_FRAGMENT_SHADER, fragCode, resolvedFrag.string());
        if (fs == 0) {
            glDeleteShader(vs);
            return false;
        }

        GLuint prog = glCreateProgram();
        glAttachShader(prog, vs);
        glAttachShader(prog, fs);
        glLinkProgram(prog);

        GLint linked = GL_FALSE;
        glGetProgramiv(prog, GL_LINK_STATUS, &linked);
        if (linked != GL_TRUE) {
            GLint logLen = 0;
            glGetProgramiv(prog, GL_INFO_LOG_LENGTH, &logLen);
            std::string log(static_cast<size_t>(std::max(logLen, 1)), '\0');
            glGetProgramInfoLog(prog, logLen, nullptr, log.data());
            std::cerr << "[Shader] Link error (" << vertexPath << " + " << fragmentPath << "):\n"
                      << log << "\n";
            glDeleteShader(vs);
            glDeleteShader(fs);
            glDeleteProgram(prog);
            return false;
        }

        glDetachShader(prog, vs);
        glDetachShader(prog, fs);
        glDeleteShader(vs);
        glDeleteShader(fs);

        m_program = prog;
        m_uniformCache.clear();
        return true;
    }

    void use() const {
        glUseProgram(m_program);
    }

    bool isValid() const {
        return m_program != 0;
    }

    GLuint id() const {
        return m_program;
    }

    void setBool(const std::string& name, bool value) const {
        GLint loc = getUniformLocation(name);
        if (loc != -1) glUniform1i(loc, value ? 1 : 0);
    }

    void setInt(const std::string& name, int value) const {
        GLint loc = getUniformLocation(name);
        if (loc != -1) glUniform1i(loc, value);
    }

    void setFloat(const std::string& name, float value) const {
        GLint loc = getUniformLocation(name);
        if (loc != -1) glUniform1f(loc, value);
    }

    void setVec2(const std::string& name, const glm::vec2& v) const {
        GLint loc = getUniformLocation(name);
        if (loc != -1) glUniform2fv(loc, 1, glm::value_ptr(v));
    }

    void setVec3(const std::string& name, const glm::vec3& v) const {
        GLint loc = getUniformLocation(name);
        if (loc != -1) glUniform3fv(loc, 1, glm::value_ptr(v));
    }

    void setVec4(const std::string& name, const glm::vec4& v) const {
        GLint loc = getUniformLocation(name);
        if (loc != -1) glUniform4fv(loc, 1, glm::value_ptr(v));
    }

    void setMat3(const std::string& name, const glm::mat3& m) const {
        GLint loc = getUniformLocation(name);
        if (loc != -1) glUniformMatrix3fv(loc, 1, GL_FALSE, glm::value_ptr(m));
    }

    void setMat4(const std::string& name, const glm::mat4& m) const {
        GLint loc = getUniformLocation(name);
        if (loc != -1) glUniformMatrix4fv(loc, 1, GL_FALSE, glm::value_ptr(m));
    }

private:
    GLuint m_program = 0;
    mutable std::unordered_map<std::string, GLint> m_uniformCache;

    void release() {
        if (m_program != 0) {
            glDeleteProgram(m_program);
            m_program = 0;
        }
        m_uniformCache.clear();
    }

    GLint getUniformLocation(const std::string& name) const {
        auto it = m_uniformCache.find(name);
        if (it != m_uniformCache.end()) {
            return it->second;
        }
        GLint loc = glGetUniformLocation(m_program, name.c_str());
        m_uniformCache.emplace(name, loc);
        return loc;
    }

    static bool readTextFile(const std::string& path, std::string& out) {
        std::ifstream file(path, std::ios::in | std::ios::binary);
        if (!file.is_open()) return false;
        std::ostringstream ss;
        ss << file.rdbuf();
        out = ss.str();
        return true;
    }

    static GLuint compileStage(GLenum type, const std::string& source, const std::string& label) {
        GLuint shader = glCreateShader(type);
        const char* srcPtr = source.c_str();
        glShaderSource(shader, 1, &srcPtr, nullptr);
        glCompileShader(shader);

        GLint ok = GL_FALSE;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
        if (ok != GL_TRUE) {
            GLint logLen = 0;
            glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLen);
            std::string log(static_cast<size_t>(std::max(logLen, 1)), '\0');
            glGetShaderInfoLog(shader, logLen, nullptr, log.data());
            std::cerr << "[Shader] Compile error in " << label << ":\n" << log << "\n";
            glDeleteShader(shader);
            return 0;
        }
        return shader;
    }
};
