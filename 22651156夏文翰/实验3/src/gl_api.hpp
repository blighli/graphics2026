#pragma once

#include <GLFW/glfw3.h>
#include <cstddef>
#include <string>

#ifndef APIENTRY
#define APIENTRY
#endif

using GLchar = char;
using GLsizeiptr = std::ptrdiff_t;

#ifndef GL_ARRAY_BUFFER
#define GL_ARRAY_BUFFER 0x8892
#endif
#ifndef GL_ELEMENT_ARRAY_BUFFER
#define GL_ELEMENT_ARRAY_BUFFER 0x8893
#endif
#ifndef GL_STATIC_DRAW
#define GL_STATIC_DRAW 0x88E4
#endif
#ifndef GL_VERTEX_SHADER
#define GL_VERTEX_SHADER 0x8B31
#endif
#ifndef GL_FRAGMENT_SHADER
#define GL_FRAGMENT_SHADER 0x8B30
#endif
#ifndef GL_COMPILE_STATUS
#define GL_COMPILE_STATUS 0x8B81
#endif
#ifndef GL_LINK_STATUS
#define GL_LINK_STATUS 0x8B82
#endif
#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif
#ifndef GL_CLAMP_TO_BORDER
#define GL_CLAMP_TO_BORDER 0x812D
#endif
#ifndef GL_TEXTURE0
#define GL_TEXTURE0 0x84C0
#endif
#ifndef GL_MULTISAMPLE
#define GL_MULTISAMPLE 0x809D
#endif
#ifndef GL_FRAMEBUFFER
#define GL_FRAMEBUFFER 0x8D40
#endif
#ifndef GL_DEPTH_ATTACHMENT
#define GL_DEPTH_ATTACHMENT 0x8D00
#endif
#ifndef GL_FRAMEBUFFER_COMPLETE
#define GL_FRAMEBUFFER_COMPLETE 0x8CD5
#endif
#ifndef GL_DEPTH_COMPONENT24
#define GL_DEPTH_COMPONENT24 0x81A6
#endif
#ifndef GL_RGBA8
#define GL_RGBA8 0x8058
#endif
#ifndef GL_R8
#define GL_R8 0x8229
#endif
#ifndef GL_RED
#define GL_RED 0x1903
#endif
#ifndef GL_TEXTURE_BORDER_COLOR
#define GL_TEXTURE_BORDER_COLOR 0x1004
#endif

using PFN_glGenVertexArrays = void(APIENTRY *)(GLsizei, GLuint *);
using PFN_glBindVertexArray = void(APIENTRY *)(GLuint);
using PFN_glDeleteVertexArrays = void(APIENTRY *)(GLsizei, const GLuint *);
using PFN_glGenBuffers = void(APIENTRY *)(GLsizei, GLuint *);
using PFN_glBindBuffer = void(APIENTRY *)(GLenum, GLuint);
using PFN_glBufferData = void(APIENTRY *)(GLenum, GLsizeiptr, const void *, GLenum);
using PFN_glDeleteBuffers = void(APIENTRY *)(GLsizei, const GLuint *);
using PFN_glEnableVertexAttribArray = void(APIENTRY *)(GLuint);
using PFN_glVertexAttribPointer = void(APIENTRY *)(GLuint, GLint, GLenum, GLboolean, GLsizei, const void *);
using PFN_glCreateShader = GLuint(APIENTRY *)(GLenum);
using PFN_glShaderSource = void(APIENTRY *)(GLuint, GLsizei, const GLchar *const *, const GLint *);
using PFN_glCompileShader = void(APIENTRY *)(GLuint);
using PFN_glGetShaderiv = void(APIENTRY *)(GLuint, GLenum, GLint *);
using PFN_glGetShaderInfoLog = void(APIENTRY *)(GLuint, GLsizei, GLsizei *, GLchar *);
using PFN_glDeleteShader = void(APIENTRY *)(GLuint);
using PFN_glCreateProgram = GLuint(APIENTRY *)(void);
using PFN_glAttachShader = void(APIENTRY *)(GLuint, GLuint);
using PFN_glLinkProgram = void(APIENTRY *)(GLuint);
using PFN_glGetProgramiv = void(APIENTRY *)(GLuint, GLenum, GLint *);
using PFN_glGetProgramInfoLog = void(APIENTRY *)(GLuint, GLsizei, GLsizei *, GLchar *);
using PFN_glUseProgram = void(APIENTRY *)(GLuint);
using PFN_glDeleteProgram = void(APIENTRY *)(GLuint);
using PFN_glGetUniformLocation = GLint(APIENTRY *)(GLuint, const GLchar *);
using PFN_glUniform1i = void(APIENTRY *)(GLint, GLint);
using PFN_glUniform1f = void(APIENTRY *)(GLint, GLfloat);
using PFN_glUniform2f = void(APIENTRY *)(GLint, GLfloat, GLfloat);
using PFN_glUniform3f = void(APIENTRY *)(GLint, GLfloat, GLfloat, GLfloat);
using PFN_glUniform3fv = void(APIENTRY *)(GLint, GLsizei, const GLfloat *);
using PFN_glUniform4fv = void(APIENTRY *)(GLint, GLsizei, const GLfloat *);
using PFN_glUniformMatrix3fv = void(APIENTRY *)(GLint, GLsizei, GLboolean, const GLfloat *);
using PFN_glUniformMatrix4fv = void(APIENTRY *)(GLint, GLsizei, GLboolean, const GLfloat *);
using PFN_glActiveTexture = void(APIENTRY *)(GLenum);
using PFN_glGenerateMipmap = void(APIENTRY *)(GLenum);
using PFN_glGenFramebuffers = void(APIENTRY *)(GLsizei, GLuint *);
using PFN_glBindFramebuffer = void(APIENTRY *)(GLenum, GLuint);
using PFN_glDeleteFramebuffers = void(APIENTRY *)(GLsizei, const GLuint *);
using PFN_glFramebufferTexture2D = void(APIENTRY *)(GLenum, GLenum, GLenum, GLuint, GLint);
using PFN_glCheckFramebufferStatus = GLenum(APIENTRY *)(GLenum);

extern PFN_glGenVertexArrays fp_glGenVertexArrays;
extern PFN_glBindVertexArray fp_glBindVertexArray;
extern PFN_glDeleteVertexArrays fp_glDeleteVertexArrays;
extern PFN_glGenBuffers fp_glGenBuffers;
extern PFN_glBindBuffer fp_glBindBuffer;
extern PFN_glBufferData fp_glBufferData;
extern PFN_glDeleteBuffers fp_glDeleteBuffers;
extern PFN_glEnableVertexAttribArray fp_glEnableVertexAttribArray;
extern PFN_glVertexAttribPointer fp_glVertexAttribPointer;
extern PFN_glCreateShader fp_glCreateShader;
extern PFN_glShaderSource fp_glShaderSource;
extern PFN_glCompileShader fp_glCompileShader;
extern PFN_glGetShaderiv fp_glGetShaderiv;
extern PFN_glGetShaderInfoLog fp_glGetShaderInfoLog;
extern PFN_glDeleteShader fp_glDeleteShader;
extern PFN_glCreateProgram fp_glCreateProgram;
extern PFN_glAttachShader fp_glAttachShader;
extern PFN_glLinkProgram fp_glLinkProgram;
extern PFN_glGetProgramiv fp_glGetProgramiv;
extern PFN_glGetProgramInfoLog fp_glGetProgramInfoLog;
extern PFN_glUseProgram fp_glUseProgram;
extern PFN_glDeleteProgram fp_glDeleteProgram;
extern PFN_glGetUniformLocation fp_glGetUniformLocation;
extern PFN_glUniform1i fp_glUniform1i;
extern PFN_glUniform1f fp_glUniform1f;
extern PFN_glUniform2f fp_glUniform2f;
extern PFN_glUniform3f fp_glUniform3f;
extern PFN_glUniform3fv fp_glUniform3fv;
extern PFN_glUniform4fv fp_glUniform4fv;
extern PFN_glUniformMatrix3fv fp_glUniformMatrix3fv;
extern PFN_glUniformMatrix4fv fp_glUniformMatrix4fv;
extern PFN_glActiveTexture fp_glActiveTexture;
extern PFN_glGenerateMipmap fp_glGenerateMipmap;
extern PFN_glGenFramebuffers fp_glGenFramebuffers;
extern PFN_glBindFramebuffer fp_glBindFramebuffer;
extern PFN_glDeleteFramebuffers fp_glDeleteFramebuffers;
extern PFN_glFramebufferTexture2D fp_glFramebufferTexture2D;
extern PFN_glCheckFramebufferStatus fp_glCheckFramebufferStatus;

#define glGenVertexArrays fp_glGenVertexArrays
#define glBindVertexArray fp_glBindVertexArray
#define glDeleteVertexArrays fp_glDeleteVertexArrays
#define glGenBuffers fp_glGenBuffers
#define glBindBuffer fp_glBindBuffer
#define glBufferData fp_glBufferData
#define glDeleteBuffers fp_glDeleteBuffers
#define glEnableVertexAttribArray fp_glEnableVertexAttribArray
#define glVertexAttribPointer fp_glVertexAttribPointer
#define glCreateShader fp_glCreateShader
#define glShaderSource fp_glShaderSource
#define glCompileShader fp_glCompileShader
#define glGetShaderiv fp_glGetShaderiv
#define glGetShaderInfoLog fp_glGetShaderInfoLog
#define glDeleteShader fp_glDeleteShader
#define glCreateProgram fp_glCreateProgram
#define glAttachShader fp_glAttachShader
#define glLinkProgram fp_glLinkProgram
#define glGetProgramiv fp_glGetProgramiv
#define glGetProgramInfoLog fp_glGetProgramInfoLog
#define glUseProgram fp_glUseProgram
#define glDeleteProgram fp_glDeleteProgram
#define glGetUniformLocation fp_glGetUniformLocation
#define glUniform1i fp_glUniform1i
#define glUniform1f fp_glUniform1f
#define glUniform2f fp_glUniform2f
#define glUniform3f fp_glUniform3f
#define glUniform3fv fp_glUniform3fv
#define glUniform4fv fp_glUniform4fv
#define glUniformMatrix3fv fp_glUniformMatrix3fv
#define glUniformMatrix4fv fp_glUniformMatrix4fv
#define glActiveTexture fp_glActiveTexture
#define glGenerateMipmap fp_glGenerateMipmap
#define glGenFramebuffers fp_glGenFramebuffers
#define glBindFramebuffer fp_glBindFramebuffer
#define glDeleteFramebuffers fp_glDeleteFramebuffers
#define glFramebufferTexture2D fp_glFramebufferTexture2D
#define glCheckFramebufferStatus fp_glCheckFramebufferStatus

bool gl_api_load(std::string &err);
