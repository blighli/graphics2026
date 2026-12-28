#include "gl_api.h"

#include <stdio.h>
#include <string.h>

PFN_glGenVertexArrays fp_glGenVertexArrays = NULL;
PFN_glBindVertexArray fp_glBindVertexArray = NULL;
PFN_glDeleteVertexArrays fp_glDeleteVertexArrays = NULL;
PFN_glGenBuffers fp_glGenBuffers = NULL;
PFN_glBindBuffer fp_glBindBuffer = NULL;
PFN_glBufferData fp_glBufferData = NULL;
PFN_glDeleteBuffers fp_glDeleteBuffers = NULL;
PFN_glEnableVertexAttribArray fp_glEnableVertexAttribArray = NULL;
PFN_glVertexAttribPointer fp_glVertexAttribPointer = NULL;
PFN_glCreateShader fp_glCreateShader = NULL;
PFN_glShaderSource fp_glShaderSource = NULL;
PFN_glCompileShader fp_glCompileShader = NULL;
PFN_glGetShaderiv fp_glGetShaderiv = NULL;
PFN_glGetShaderInfoLog fp_glGetShaderInfoLog = NULL;
PFN_glDeleteShader fp_glDeleteShader = NULL;
PFN_glCreateProgram fp_glCreateProgram = NULL;
PFN_glAttachShader fp_glAttachShader = NULL;
PFN_glLinkProgram fp_glLinkProgram = NULL;
PFN_glGetProgramiv fp_glGetProgramiv = NULL;
PFN_glGetProgramInfoLog fp_glGetProgramInfoLog = NULL;
PFN_glUseProgram fp_glUseProgram = NULL;
PFN_glDeleteProgram fp_glDeleteProgram = NULL;
PFN_glGetUniformLocation fp_glGetUniformLocation = NULL;
PFN_glUniform1i fp_glUniform1i = NULL;
PFN_glUniform1f fp_glUniform1f = NULL;
PFN_glUniform2f fp_glUniform2f = NULL;
PFN_glUniform3fv fp_glUniform3fv = NULL;
PFN_glUniform4fv fp_glUniform4fv = NULL;
PFN_glUniformMatrix3fv fp_glUniformMatrix3fv = NULL;
PFN_glUniformMatrix4fv fp_glUniformMatrix4fv = NULL;
PFN_glActiveTexture fp_glActiveTexture = NULL;
PFN_glGenerateMipmap fp_glGenerateMipmap = NULL;

#define LOAD_FN(sym)                                                 \
    do {                                                             \
        GLFWglproc p__ = glfwGetProcAddress(#sym);                   \
        if (!p__) {                                                  \
            fprintf(stderr, "Failed to load GL symbol: %s\n", #sym); \
            return false;                                            \
        }                                                            \
        memcpy(&fp_##sym, &p__, sizeof(p__));                        \
    } while (0)

bool gl_api_load(void) {
    LOAD_FN(glGenVertexArrays);
    LOAD_FN(glBindVertexArray);
    LOAD_FN(glDeleteVertexArrays);
    LOAD_FN(glGenBuffers);
    LOAD_FN(glBindBuffer);
    LOAD_FN(glBufferData);
    LOAD_FN(glDeleteBuffers);
    LOAD_FN(glEnableVertexAttribArray);
    LOAD_FN(glVertexAttribPointer);
    LOAD_FN(glCreateShader);
    LOAD_FN(glShaderSource);
    LOAD_FN(glCompileShader);
    LOAD_FN(glGetShaderiv);
    LOAD_FN(glGetShaderInfoLog);
    LOAD_FN(glDeleteShader);
    LOAD_FN(glCreateProgram);
    LOAD_FN(glAttachShader);
    LOAD_FN(glLinkProgram);
    LOAD_FN(glGetProgramiv);
    LOAD_FN(glGetProgramInfoLog);
    LOAD_FN(glUseProgram);
    LOAD_FN(glDeleteProgram);
    LOAD_FN(glGetUniformLocation);
    LOAD_FN(glUniform1i);
    LOAD_FN(glUniform1f);
    LOAD_FN(glUniform2f);
    LOAD_FN(glUniform3fv);
    LOAD_FN(glUniform4fv);
    LOAD_FN(glUniformMatrix3fv);
    LOAD_FN(glUniformMatrix4fv);
    LOAD_FN(glActiveTexture);
    LOAD_FN(glGenerateMipmap);
    return true;
}
