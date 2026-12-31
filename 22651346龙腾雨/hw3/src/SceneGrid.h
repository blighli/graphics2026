#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>

#include "Shader.h"

#include <vector>

// Renders a distance-faded ground reference grid (y = 0) and XYZ world coordinate axes.
class SceneGrid {
public:
    SceneGrid() = default;

    ~SceneGrid() {
        release();
    }

    SceneGrid(const SceneGrid&) = delete;
    SceneGrid& operator=(const SceneGrid&) = delete;

    void init(int halfExtent = 12, float spacing = 0.5f) {
        release();

        struct GridVertex {
            glm::vec3 pos;
            glm::vec3 color;
        };

        std::vector<GridVertex> verts;
        const float maxCoord = static_cast<float>(halfExtent) * spacing;
        const glm::vec3 minorColor(0.24f, 0.27f, 0.33f);
        const glm::vec3 majorColor(0.36f, 0.41f, 0.50f);

        for (int i = -halfExtent; i <= halfExtent; ++i) {
            const float coord = static_cast<float>(i) * spacing;
            const bool isMajor = (i % 4 == 0);
            const glm::vec3 c = isMajor ? majorColor : minorColor;

            // Skip center lines where world axes are drawn
            if (i != 0) {
                // Parallel to Z
                verts.push_back({{coord, 0.0f, -maxCoord}, c});
                verts.push_back({{coord, 0.0f, maxCoord}, c});
                // Parallel to X
                verts.push_back({{-maxCoord, 0.0f, coord}, c});
                verts.push_back({{maxCoord, 0.0f, coord}, c});
            } else {
                // Negative X & Z half-lines in neutral major gray
                verts.push_back({{-maxCoord, 0.0f, 0.0f}, majorColor});
                verts.push_back({{0.0f, 0.0f, 0.0f}, majorColor});
                verts.push_back({{0.0f, 0.0f, -maxCoord}, majorColor});
                verts.push_back({{0.0f, 0.0f, 0.0f}, majorColor});
            }
        }
        m_gridVertexCount = static_cast<GLsizei>(verts.size());

        // Positive RGB world axes lifted slightly to avoid z-fighting with ground
        const float axisLen = 2.6f;
        const float epsY = 0.002f;
        // +X Red
        verts.push_back({{0.0f, epsY, 0.0f}, {0.92f, 0.26f, 0.28f}});
        verts.push_back({{axisLen, epsY, 0.0f}, {0.92f, 0.26f, 0.28f}});
        // +Y Green
        verts.push_back({{0.0f, epsY, 0.0f}, {0.26f, 0.85f, 0.44f}});
        verts.push_back({{0.0f, axisLen, 0.0f}, {0.26f, 0.85f, 0.44f}});
        // +Z Blue
        verts.push_back({{0.0f, epsY, 0.0f}, {0.28f, 0.56f, 0.96f}});
        verts.push_back({{0.0f, epsY, axisLen}, {0.28f, 0.56f, 0.96f}});
        m_axisVertexCount = 6;

        glGenVertexArrays(1, &m_vao);
        glGenBuffers(1, &m_vbo);

        glBindVertexArray(m_vao);
        glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
        glBufferData(GL_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(verts.size() * sizeof(GridVertex)),
                     verts.data(),
                     GL_STATIC_DRAW);

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(GridVertex),
                              reinterpret_cast<void*>(offsetof(GridVertex, pos)));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(GridVertex),
                              reinterpret_cast<void*>(offsetof(GridVertex, color)));

        glBindVertexArray(0);
    }

    void draw(const Shader& shader,
              const glm::mat4& view,
              const glm::mat4& projection,
              const glm::vec3& cameraPos,
              float fadeRadius = 7.5f) const {
        if (m_vao == 0) return;

        shader.use();
        shader.setMat4("uView", view);
        shader.setMat4("uProjection", projection);
        shader.setVec3("uCameraPos", cameraPos);
        shader.setFloat("uFadeRadius", fadeRadius);

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glBindVertexArray(m_vao);

        shader.setFloat("uAlphaScale", 0.55f);
        glDrawArrays(GL_LINES, 0, m_gridVertexCount);

        shader.setFloat("uAlphaScale", 0.95f);
        glDrawArrays(GL_LINES, m_gridVertexCount, m_axisVertexCount);

        glBindVertexArray(0);
        glDisable(GL_BLEND);
    }

private:
    GLuint m_vao = 0;
    GLuint m_vbo = 0;
    GLsizei m_gridVertexCount = 0;
    GLsizei m_axisVertexCount = 0;

    void release() {
        if (m_vbo != 0) {
            glDeleteBuffers(1, &m_vbo);
            m_vbo = 0;
        }
        if (m_vao != 0) {
            glDeleteVertexArrays(1, &m_vao);
            m_vao = 0;
        }
    }
};
