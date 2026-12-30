#pragma once
#include "program.hpp"

// 太阳视角只存深度。相机视角同时存颜色和深度，用于最后的轮廓线。
struct Target {
    GLuint fbo = 0, depth = 0, color = 0;
    int width = 0, height = 0;
    bool shadow;
    explicit Target(bool shadow) : shadow(shadow) {
        glapi::GenFramebuffers(1, &fbo);
        glGenTextures(1, &depth);
        if (!shadow)
            glGenTextures(1, &color);
    }
    Target(const Target &) = delete;
    ~Target() {
        glapi::DeleteFramebuffers(1, &fbo);
        glDeleteTextures(1, &depth);
        glDeleteTextures(1, &color);
    }
    void attach(GLuint id, bool isDepth) {
        glBindTexture(GL_TEXTURE_2D, id);
        glTexImage2D(GL_TEXTURE_2D, 0, isDepth ? GL_DEPTH_COMPONENT24 : GL_RGBA8, width, height, 0,
                     isDepth ? GL_DEPTH_COMPONENT : GL_RGBA, GL_UNSIGNED_INT, nullptr);
        int filter = (isDepth && !shadow) ? GL_NEAREST : GL_LINEAR;
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        if (shadow)
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
        glapi::FramebufferTexture2D(GL_FRAMEBUFFER, isDepth ? GL_DEPTH_ATTACHMENT : GL_COLOR_ATTACHMENT0,
                                    GL_TEXTURE_2D, id, 0);
    }
    void begin(int w, int h) {
        glapi::BindFramebuffer(GL_FRAMEBUFFER, fbo);
        glViewport(0, 0, w, h);
        if (width != w || height != h) {
            width = w;
            height = h;
            attach(depth, true);
            if (shadow) {
                glDrawBuffer(GL_NONE);
                glReadBuffer(GL_NONE);
            } else
                attach(color, false);
            if (glapi::CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
                throw std::runtime_error("Framebuffer creation failed");
        }
        glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
    }
};
