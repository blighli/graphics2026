#include "shader/Shader.h"

#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <utility>
#include <vector>

namespace {

// 读取整个文件；文件不存在返回 false。
bool readFile(const std::string& path, std::string& out) {
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }
    std::ostringstream stream;
    stream << file.rdbuf();
    out = stream.str();
    return true;
}

std::string trimLeft(const std::string& text) {
    std::size_t i = 0;
    while (i < text.size() && std::isspace(static_cast<unsigned char>(text[i]))) {
        ++i;
    }
    return text.substr(i);
}

// 把形如 `#include "../common/lighting.glsl"` 的行替换为被包含文件的展开结果。
// baseDir 是当前文件所在目录；includeStack 用于检测循环引用。
bool expandIncludes(const std::string& source,
                    const std::string& baseDir,
                    std::string& out,
                    std::string& error,
                    int depth,
                    std::vector<std::string>& includeStack) {
    if (depth > 16) {
        error = "着色器 #include 嵌套过深";
        return false;
    }

    std::istringstream input(source);
    std::string line;
    while (std::getline(input, line)) {
        const std::string trimmed = trimLeft(line);
        const std::string directive = "#include";
        if (trimmed.rfind(directive, 0) == 0 &&
            (trimmed.size() == directive.size() ||
             std::isspace(static_cast<unsigned char>(trimmed[directive.size()])) ||
             trimmed[directive.size()] == '"')) {
            const std::size_t firstQuote = trimmed.find('"');
            const std::size_t lastQuote =
                firstQuote == std::string::npos ? std::string::npos : trimmed.find('"', firstQuote + 1);
            if (firstQuote == std::string::npos || lastQuote == std::string::npos) {
                error = "无法解析的 #include 指令: " + trimmed;
                return false;
            }
            const std::string includeName = trimmed.substr(firstQuote + 1, lastQuote - firstQuote - 1);
            const std::filesystem::path includePath =
                (std::filesystem::path(baseDir) / includeName).lexically_normal();
            const std::string key = includePath.string();

            if (std::find(includeStack.begin(), includeStack.end(), key) != includeStack.end()) {
                error = "着色器 #include 出现循环引用: " + key;
                return false;
            }
            std::string includeSource;
            if (!readFile(key, includeSource)) {
                error = "无法打开着色器 include 文件: " + key;
                return false;
            }
            includeStack.push_back(key);
            std::string expanded;
            if (!expandIncludes(includeSource, includePath.parent_path().string(),
                                expanded, error, depth + 1, includeStack)) {
                return false;
            }
            includeStack.pop_back();

            out += "// ---- begin include: " + key + " ----\n";
            out += expanded;
            out += "// ---- end include: " + key + " ----\n";
        } else {
            out += line;
            out += '\n';
        }
    }
    return true;
}

bool loadExpanded(const std::string& path, std::string& out, std::string& error) {
    std::string source;
    if (!readFile(path, source)) {
        error = "无法打开着色器文件: " + path;
        return false;
    }
    std::vector<std::string> includeStack;
    const std::filesystem::path fsPath(path);
    if (!expandIncludes(source, fsPath.parent_path().string(), out, error, 0, includeStack)) {
        error = "预处理着色器失败 (" + path + "): " + error;
        return false;
    }
    return true;
}

GLuint compileStage(GLenum type, const std::string& source, const std::string& path,
                    std::string& error) {
    GLuint shader = glCreateShader(type);
    const char* src = source.c_str();
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);

    GLint ok = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        GLint length = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
        std::vector<char> log(static_cast<std::size_t>(length > 0 ? length : 1));
        glGetShaderInfoLog(shader, length, nullptr, log.data());
        error = "着色器编译失败: " + path + "\n" + std::string(log.data());
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

GLuint linkProgram(GLuint vertexShader, GLuint fragmentShader, std::string& error) {
    GLuint program = glCreateProgram();
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    GLint ok = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        GLint length = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
        std::vector<char> log(static_cast<std::size_t>(length > 0 ? length : 1));
        glGetProgramInfoLog(program, length, nullptr, log.data());
        error = "着色器链接失败:\n" + std::string(log.data());
        glDeleteProgram(program);
        return 0;
    }
    return program;
}

}  // namespace

Shader::~Shader() {
    release();
}

Shader::Shader(Shader&& other) noexcept
    : mProgram(other.mProgram), mUniformCache(std::move(other.mUniformCache)) {
    other.mProgram = 0;
}

Shader& Shader::operator=(Shader&& other) noexcept {
    if (this != &other) {
        release();
        mProgram = other.mProgram;
        mUniformCache = std::move(other.mUniformCache);
        other.mProgram = 0;
    }
    return *this;
}

void Shader::release() {
    if (mProgram != 0) {
        glDeleteProgram(mProgram);
        mProgram = 0;
    }
    mUniformCache.clear();
}

bool Shader::loadFromFiles(const std::string& vertexPath,
                           const std::string& fragmentPath,
                           std::string& error) {
    std::string vertexSource;
    std::string fragmentSource;
    if (!loadExpanded(vertexPath, vertexSource, error)) {
        return false;
    }
    if (!loadExpanded(fragmentPath, fragmentSource, error)) {
        return false;
    }

    GLuint vertexShader = compileStage(GL_VERTEX_SHADER, vertexSource, vertexPath, error);
    if (vertexShader == 0) {
        return false;
    }
    GLuint fragmentShader = compileStage(GL_FRAGMENT_SHADER, fragmentSource, fragmentPath, error);
    if (fragmentShader == 0) {
        glDeleteShader(vertexShader);
        return false;
    }

    GLuint program = linkProgram(vertexShader, fragmentShader, error);
    if (program == 0) {
        return false;
    }

    release();
    mProgram = program;
    return true;
}

bool Shader::loadFromSource(const std::string& vertexSource,
                            const std::string& fragmentSource,
                            std::string& error) {
    GLuint vertexShader = compileStage(GL_VERTEX_SHADER, vertexSource, "<inline vertex>", error);
    if (vertexShader == 0) {
        return false;
    }
    GLuint fragmentShader = compileStage(GL_FRAGMENT_SHADER, fragmentSource, "<inline fragment>", error);
    if (fragmentShader == 0) {
        glDeleteShader(vertexShader);
        return false;
    }

    GLuint program = linkProgram(vertexShader, fragmentShader, error);
    if (program == 0) {
        return false;
    }

    release();
    mProgram = program;
    return true;
}

void Shader::use() const {
    glUseProgram(mProgram);
}

GLint Shader::uniform(const char* name) const {
    auto it = mUniformCache.find(name);
    if (it != mUniformCache.end()) {
        return it->second;
    }
    GLint location = glGetUniformLocation(mProgram, name);
    mUniformCache.emplace(name, location);
    return location;
}

void Shader::setBool(const char* name, bool value) const {
    glUniform1i(uniform(name), value ? 1 : 0);
}

void Shader::setInt(const char* name, int value) const {
    glUniform1i(uniform(name), value);
}

void Shader::setFloat(const char* name, float value) const {
    glUniform1f(uniform(name), value);
}

void Shader::setVec2(const char* name, const glm::vec2& value) const {
    glUniform2fv(uniform(name), 1, glm::value_ptr(value));
}

void Shader::setVec3(const char* name, const glm::vec3& value) const {
    glUniform3fv(uniform(name), 1, glm::value_ptr(value));
}

void Shader::setVec4(const char* name, const glm::vec4& value) const {
    glUniform4fv(uniform(name), 1, glm::value_ptr(value));
}

void Shader::setMat3(const char* name, const glm::mat3& value) const {
    glUniformMatrix3fv(uniform(name), 1, GL_FALSE, glm::value_ptr(value));
}

void Shader::setMat4(const char* name, const glm::mat4& value) const {
    glUniformMatrix4fv(uniform(name), 1, GL_FALSE, glm::value_ptr(value));
}
