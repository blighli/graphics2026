#ifndef GL_API_H
#define GL_API_H

#include <GLFW/glfw3.h>
#include <stdbool.h>
#include <stddef.h>

#ifndef APIENTRY
#define APIENTRY
#endif

typedef char GLchar;
typedef ptrdiff_t GLsizeiptr;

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
#ifndef GL_TEXTURE0
#define GL_TEXTURE0 0x84C0
#endif
#ifndef GL_MULTISAMPLE
#define GL_MULTISAMPLE 0x809D
#endif

typedef void (APIENTRY *PFN_glGenVertexArrays)(GLsizei, GLuint *);
typedef void (APIENTRY *PFN_glBindVertexArray)(GLuint);
typedef void (APIENTRY *PFN_glDeleteVertexArrays)(GLsizei, const GLuint *);
typedef void (APIENTRY *PFN_glGenBuffers)(GLsizei, GLuint *);
typedef void (APIENTRY *PFN_glBindBuffer)(GLenum, GLuint);
typedef void (APIENTRY *PFN_glBufferData)(GLenum, GLsizeiptr, const void *, GLenum);
typedef void (APIENTRY *PFN_glDeleteBuffers)(GLsizei, const GLuint *);
typedef void (APIENTRY *PFN_glEnableVertexAttribArray)(GLuint);
typedef void (APIENTRY *PFN_glVertexAttribPointer)(GLuint, GLint, GLenum, GLboolean, GLsizei, const void *);
typedef GLuint (APIENTRY *PFN_glCreateShader)(GLenum);
typedef void (APIENTRY *PFN_glShaderSource)(GLuint, GLsizei, const GLchar *const *, const GLint *);
typedef void (APIENTRY *PFN_glCompileShader)(GLuint);
typedef void (APIENTRY *PFN_glGetShaderiv)(GLuint, GLenum, GLint *);
typedef void (APIENTRY *PFN_glGetShaderInfoLog)(GLuint, GLsizei, GLsizei *, GLchar *);
typedef void (APIENTRY *PFN_glDeleteShader)(GLuint);
typedef GLuint (APIENTRY *PFN_glCreateProgram)(void);
typedef void (APIENTRY *PFN_glAttachShader)(GLuint, GLuint);
typedef void (APIENTRY *PFN_glLinkProgram)(GLuint);
typedef void (APIENTRY *PFN_glGetProgramiv)(GLuint, GLenum, GLint *);
typedef void (APIENTRY *PFN_glGetProgramInfoLog)(GLuint, GLsizei, GLsizei *, GLchar *);
typedef void (APIENTRY *PFN_glUseProgram)(GLuint);
typedef void (APIENTRY *PFN_glDeleteProgram)(GLuint);
typedef GLint (APIENTRY *PFN_glGetUniformLocation)(GLuint, const GLchar *);
typedef void (APIENTRY *PFN_glUniform1i)(GLint, GLint);
typedef void (APIENTRY *PFN_glUniform1f)(GLint, GLfloat);
typedef void (APIENTRY *PFN_glUniform2f)(GLint, GLfloat, GLfloat);
typedef void (APIENTRY *PFN_glUniform3fv)(GLint, GLsizei, const GLfloat *);
typedef void (APIENTRY *PFN_glUniform4fv)(GLint, GLsizei, const GLfloat *);
typedef void (APIENTRY *PFN_glUniformMatrix3fv)(GLint, GLsizei, GLboolean, const GLfloat *);
typedef void (APIENTRY *PFN_glUniformMatrix4fv)(GLint, GLsizei, GLboolean, const GLfloat *);
typedef void (APIENTRY *PFN_glActiveTexture)(GLenum);
typedef void (APIENTRY *PFN_glGenerateMipmap)(GLenum);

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
extern PFN_glUniform3fv fp_glUniform3fv;
extern PFN_glUniform4fv fp_glUniform4fv;
extern PFN_glUniformMatrix3fv fp_glUniformMatrix3fv;
extern PFN_glUniformMatrix4fv fp_glUniformMatrix4fv;
extern PFN_glActiveTexture fp_glActiveTexture;
extern PFN_glGenerateMipmap fp_glGenerateMipmap;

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
#define glUniform3fv fp_glUniform3fv
#define glUniform4fv fp_glUniform4fv
#define glUniformMatrix3fv fp_glUniformMatrix3fv
#define glUniformMatrix4fv fp_glUniformMatrix4fv
#define glActiveTexture fp_glActiveTexture
#define glGenerateMipmap fp_glGenerateMipmap

bool gl_api_load(void);

#endif
