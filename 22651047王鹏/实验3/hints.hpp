#pragma once
#include "program.hpp"

// 图集前两格为环绕和漫游，后三组对应行走、停步、外部模型的播放与暂停状态。
struct Hints {
    Program program;
    GLuint texture = 0;
    int width = 0, height = 0;

    explicit Hints(const fs::path &shaders) : program(shaders / "sky.vert", shaders / "hints.frag") {
        std::ifstream in(shaders.parent_path() / "assets/hints.pgm", std::ios::binary);
        std::string magic;
        int maxValue;
        if (!(in >> magic >> width >> height >> maxValue) || magic != "P5" || maxValue != 255 ||
            width <= 0 || height <= 0 || width > 8192 || height > 8192 || height % 8 || in.get() != '\n')
            throw std::runtime_error("Invalid assets/hints.pgm");
        std::vector<unsigned char> pixels(width * height);
        if (!in.read(reinterpret_cast<char *>(pixels.data()), pixels.size()))
            throw std::runtime_error("Incomplete assets/hints.pgm");
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, width, height, 0, GL_RED, GL_UNSIGNED_BYTE, pixels.data());
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    }
    ~Hints() { glDeleteTextures(1, &texture); }

    void draw(GLFWwindow *window, int w, int h, bool freeView, bool paused, bool keep, bool walking) const {
        int logicalWidth;
        glfwGetWindowSize(window, &logicalWidth, nullptr);
        float scale = float(w) / std::max(1, logicalWidth);
        int margin = std::min(int(16 * scale), std::min(w, h) / 16);
        float ratio = std::min({scale, (w - 2 * margin) / (2.f * width), (h - 2 * margin) * 8.f / height});
        int columnWidth = int(width * ratio), columnHeight = int(height / 8 * ratio);
        if (columnWidth < 1 || columnHeight < 1)
            return;
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        program.use();
        glapi::ActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture);
        program.set("sheet", 0);
        auto drawColumn = [&](int x, int index) {
            glViewport(x, h - margin - columnHeight, columnWidth, columnHeight);
            program.set("block", index);
            glDrawArrays(GL_TRIANGLES, 0, 3);
        };
        drawColumn(margin, freeView ? 1 : 0);
        int controls = !keep ? 6 : walking ? 2 : 4;
        drawColumn(w - margin - columnWidth, controls + int(paused));
        glDisable(GL_BLEND);
        glViewport(0, 0, w, h);
    }
};
