#pragma once

#include <GL/glew.h>

#include <glm/glm.hpp>

#include <string>
#include <unordered_map>

// 着色器程序封装：读取 GLSL 文件、展开 #include、编译链接并缓存 uniform 位置。
//
// 约定：
//   * 所有着色器都位于 src/shader/ 下；
//   * 片段着色器可以用 `#include "相对路径.glsl"` 复用 common/lighting.glsl，
//     Shader 在编译前把 include 内联展开（GLSL 3.30 本身没有 #include 指令）。
class Shader {
public:
    Shader() = default;
    ~Shader();

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;
    Shader(Shader&& other) noexcept;
    Shader& operator=(Shader&& other) noexcept;

    // 从顶点/片段两个 GLSL 文件创建程序；失败时通过 error 返回带文件名的日志。
    bool loadFromFiles(const std::string& vertexPath,
                       const std::string& fragmentPath,
                       std::string& error);

    // 从内存中的 GLSL 字符串创建程序。
    bool loadFromSource(const std::string& vertexSource,
                        const std::string& fragmentSource,
                        std::string& error);

    void use() const;

    GLint uniform(const char* name) const;

    void setBool(const char* name, bool value) const;
    void setInt(const char* name, int value) const;
    void setFloat(const char* name, float value) const;
    void setVec2(const char* name, const glm::vec2& value) const;
    void setVec3(const char* name, const glm::vec3& value) const;
    void setVec4(const char* name, const glm::vec4& value) const;
    void setMat3(const char* name, const glm::mat3& value) const;
    void setMat4(const char* name, const glm::mat4& value) const;

    bool valid() const { return mProgram != 0; }

private:
    void release();

    GLuint mProgram = 0;
    mutable std::unordered_map<std::string, GLint> mUniformCache;
};
