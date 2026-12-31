#pragma once
#include <cstddef>
#include <stdexcept>
#include <string>
#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#define GLFW_INCLUDE_GLCOREARB
#endif
#include <GLFW/glfw3.h>

// Windows 自带的 gl.h 只声明到 1.1。其余入口从当前 GLFW 上下文取得。
#ifndef APIENTRY
#define APIENTRY
#endif
#ifndef GL_ARRAY_BUFFER
#define GL_ARRAY_BUFFER 0x8892
#define GL_STATIC_DRAW 0x88E4
#endif
#ifndef GL_VERTEX_SHADER
#define GL_VERTEX_SHADER 0x8B31
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_COMPILE_STATUS 0x8B81
#define GL_LINK_STATUS 0x8B82
#endif
#ifndef GL_FRAMEBUFFER
#define GL_FRAMEBUFFER 0x8D40
#define GL_DEPTH_ATTACHMENT 0x8D00
#define GL_FRAMEBUFFER_COMPLETE 0x8CD5
#endif
#ifndef GL_DEPTH_COMPONENT24
#define GL_DEPTH_COMPONENT24 0x81A6
#endif
#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif
#ifndef GL_TEXTURE0
#define GL_TEXTURE0 0x84C0
#endif
#ifndef GL_MULTISAMPLE
#define GL_MULTISAMPLE 0x809D
#endif

namespace gl {
template<class T> T get(const char* name) {
    auto f = glfwGetProcAddress(name);
    if (!f) throw std::runtime_error(std::string("OpenGL entry missing: ")+name);
    return reinterpret_cast<T>(f);
}
#define ENTRY(ret, name, ...) inline ret (APIENTRY *name)(__VA_ARGS__) = nullptr
ENTRY(void, GenVertexArrays, GLsizei, GLuint*);
ENTRY(void, DeleteVertexArrays, GLsizei, const GLuint*);
ENTRY(void, BindVertexArray, GLuint);
ENTRY(void, GenBuffers, GLsizei, GLuint*);
ENTRY(void, DeleteBuffers, GLsizei, const GLuint*);
ENTRY(void, BindBuffer, GLenum, GLuint);
ENTRY(void, BufferData, GLenum, std::ptrdiff_t, const void*, GLenum);
ENTRY(void, EnableVertexAttribArray, GLuint);
ENTRY(void, VertexAttribPointer, GLuint, GLint, GLenum, GLboolean, GLsizei, const void*);
ENTRY(GLuint, CreateShader, GLenum);
ENTRY(void, ShaderSource, GLuint, GLsizei, const char* const*, const GLint*);
ENTRY(void, CompileShader, GLuint);
ENTRY(void, GetShaderiv, GLuint, GLenum, GLint*);
ENTRY(void, GetShaderInfoLog, GLuint, GLsizei, GLsizei*, char*);
ENTRY(void, DeleteShader, GLuint);
ENTRY(GLuint, CreateProgram, void);
ENTRY(void, AttachShader, GLuint, GLuint);
ENTRY(void, LinkProgram, GLuint);
ENTRY(void, GetProgramiv, GLuint, GLenum, GLint*);
ENTRY(void, GetProgramInfoLog, GLuint, GLsizei, GLsizei*, char*);
ENTRY(void, DeleteProgram, GLuint);
ENTRY(void, UseProgram, GLuint);
ENTRY(GLint, GetUniformLocation, GLuint, const char*);
ENTRY(void, UniformMatrix4fv, GLint, GLsizei, GLboolean, const GLfloat*);
ENTRY(void, Uniform1i, GLint, GLint);
ENTRY(void, Uniform1f, GLint, GLfloat);
ENTRY(void, Uniform2f, GLint, GLfloat, GLfloat);
ENTRY(void, Uniform3f, GLint, GLfloat, GLfloat, GLfloat);
ENTRY(void, Uniform4f, GLint, GLfloat, GLfloat, GLfloat, GLfloat);
ENTRY(void, ActiveTexture, GLenum);
ENTRY(void, GenFramebuffers, GLsizei, GLuint*);
ENTRY(void, BindFramebuffer, GLenum, GLuint);
ENTRY(void, DeleteFramebuffers, GLsizei, const GLuint*);
ENTRY(void, FramebufferTexture2D, GLenum, GLenum, GLenum, GLuint, GLint);
ENTRY(GLenum, CheckFramebufferStatus, GLenum);
#undef ENTRY

inline void load() {
#define LOAD(f) f = get<decltype(f)>("gl" #f)
    LOAD(GenVertexArrays); LOAD(DeleteVertexArrays); LOAD(BindVertexArray);
    LOAD(GenBuffers); LOAD(DeleteBuffers); LOAD(BindBuffer); LOAD(BufferData);
    LOAD(EnableVertexAttribArray); LOAD(VertexAttribPointer);
    LOAD(CreateShader); LOAD(ShaderSource); LOAD(CompileShader); LOAD(GetShaderiv);
    LOAD(GetShaderInfoLog); LOAD(DeleteShader); LOAD(CreateProgram); LOAD(AttachShader);
    LOAD(LinkProgram); LOAD(GetProgramiv); LOAD(GetProgramInfoLog); LOAD(DeleteProgram);
    LOAD(UseProgram); LOAD(GetUniformLocation); LOAD(UniformMatrix4fv);
    LOAD(Uniform1i); LOAD(Uniform1f); LOAD(Uniform2f); LOAD(Uniform3f); LOAD(Uniform4f);
    LOAD(ActiveTexture); LOAD(GenFramebuffers); LOAD(BindFramebuffer);
    LOAD(DeleteFramebuffers); LOAD(FramebufferTexture2D); LOAD(CheckFramebufferStatus);
#undef LOAD
}
} // namespace gl
