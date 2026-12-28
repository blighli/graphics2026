#include "gl_api.hpp"

#include <cstring>

PFN_glGenVertexArrays fp_glGenVertexArrays = nullptr;
PFN_glBindVertexArray fp_glBindVertexArray = nullptr;
PFN_glDeleteVertexArrays fp_glDeleteVertexArrays = nullptr;
PFN_glGenBuffers fp_glGenBuffers = nullptr;
PFN_glBindBuffer fp_glBindBuffer = nullptr;
PFN_glBufferData fp_glBufferData = nullptr;
PFN_glDeleteBuffers fp_glDeleteBuffers = nullptr;
PFN_glEnableVertexAttribArray fp_glEnableVertexAttribArray = nullptr;
PFN_glVertexAttribPointer fp_glVertexAttribPointer = nullptr;
PFN_glCreateShader fp_glCreateShader = nullptr;
PFN_glShaderSource fp_glShaderSource = nullptr;
PFN_glCompileShader fp_glCompileShader = nullptr;
PFN_glGetShaderiv fp_glGetShaderiv = nullptr;
PFN_glGetShaderInfoLog fp_glGetShaderInfoLog = nullptr;
PFN_glDeleteShader fp_glDeleteShader = nullptr;
PFN_glCreateProgram fp_glCreateProgram = nullptr;
PFN_glAttachShader fp_glAttachShader = nullptr;
PFN_glLinkProgram fp_glLinkProgram = nullptr;
PFN_glGetProgramiv fp_glGetProgramiv = nullptr;
PFN_glGetProgramInfoLog fp_glGetProgramInfoLog = nullptr;
PFN_glUseProgram fp_glUseProgram = nullptr;
PFN_glDeleteProgram fp_glDeleteProgram = nullptr;
PFN_glGetUniformLocation fp_glGetUniformLocation = nullptr;
PFN_glUniform1i fp_glUniform1i = nullptr;
PFN_glUniform1f fp_glUniform1f = nullptr;
PFN_glUniform2f fp_glUniform2f = nullptr;
PFN_glUniform3f fp_glUniform3f = nullptr;
PFN_glUniform3fv fp_glUniform3fv = nullptr;
PFN_glUniform4fv fp_glUniform4fv = nullptr;
PFN_glUniformMatrix3fv fp_glUniformMatrix3fv = nullptr;
PFN_glUniformMatrix4fv fp_glUniformMatrix4fv = nullptr;
PFN_glActiveTexture fp_glActiveTexture = nullptr;
PFN_glGenerateMipmap fp_glGenerateMipmap = nullptr;
PFN_glGenFramebuffers fp_glGenFramebuffers = nullptr;
PFN_glBindFramebuffer fp_glBindFramebuffer = nullptr;
PFN_glDeleteFramebuffers fp_glDeleteFramebuffers = nullptr;
PFN_glFramebufferTexture2D fp_glFramebufferTexture2D = nullptr;
PFN_glCheckFramebufferStatus fp_glCheckFramebufferStatus = nullptr;

namespace {

template <typename Fn>
bool load_sym(const char *name, Fn &dst, std::string &err) {
    GLFWglproc proc = glfwGetProcAddress(name);
    if (!proc) {
        err = std::string("Failed to load OpenGL 3.3 function: ") + name;
        return false;
    }
    static_assert(sizeof(dst) == sizeof(proc), "Function pointer size mismatch");
    std::memcpy(&dst, &proc, sizeof(proc));
    return true;
}

}  // namespace

bool gl_api_load(std::string &err) {
#define LOAD(fn) if (!load_sym(#fn, fp_##fn, err)) return false
    LOAD(glGenVertexArrays);
    LOAD(glBindVertexArray);
    LOAD(glDeleteVertexArrays);
    LOAD(glGenBuffers);
    LOAD(glBindBuffer);
    LOAD(glBufferData);
    LOAD(glDeleteBuffers);
    LOAD(glEnableVertexAttribArray);
    LOAD(glVertexAttribPointer);
    LOAD(glCreateShader);
    LOAD(glShaderSource);
    LOAD(glCompileShader);
    LOAD(glGetShaderiv);
    LOAD(glGetShaderInfoLog);
    LOAD(glDeleteShader);
    LOAD(glCreateProgram);
    LOAD(glAttachShader);
    LOAD(glLinkProgram);
    LOAD(glGetProgramiv);
    LOAD(glGetProgramInfoLog);
    LOAD(glUseProgram);
    LOAD(glDeleteProgram);
    LOAD(glGetUniformLocation);
    LOAD(glUniform1i);
    LOAD(glUniform1f);
    LOAD(glUniform2f);
    LOAD(glUniform3f);
    LOAD(glUniform3fv);
    LOAD(glUniform4fv);
    LOAD(glUniformMatrix3fv);
    LOAD(glUniformMatrix4fv);
    LOAD(glActiveTexture);
    LOAD(glGenerateMipmap);
    LOAD(glGenFramebuffers);
    LOAD(glBindFramebuffer);
    LOAD(glDeleteFramebuffers);
    LOAD(glFramebufferTexture2D);
    LOAD(glCheckFramebufferStatus);
#undef LOAD
    return true;
}
