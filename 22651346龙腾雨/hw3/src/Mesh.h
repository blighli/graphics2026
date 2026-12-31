#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_inverse.hpp>

#include "Shader.h"
#include "Texture.h"

#include <cstddef>
#include <string>
#include <vector>

struct Vertex {
    glm::vec3 position{0.0f};
    glm::vec3 normal{0.0f, 1.0f, 0.0f};
    glm::vec2 texCoords{0.0f};
    glm::vec3 tangent{1.0f, 0.0f, 0.0f};
};

struct MaterialData {
    std::string name = "Default";
    glm::vec3 ambient{0.14f, 0.14f, 0.15f};
    glm::vec3 diffuse{0.78f, 0.76f, 0.72f};
    glm::vec3 specular{0.52f, 0.52f, 0.52f};
    float shininess = 48.0f;

    // Non-owning GL texture handles managed by Model's TextureLibrary.
    GLuint diffuseMap = 0;
    GLuint specularMap = 0;
    GLuint normalMap = 0;
};

class Mesh {
public:
    Mesh() = default;

    Mesh(const std::vector<Vertex>& vertices,
         const std::vector<unsigned int>& indices,
         const MaterialData& material,
         const glm::mat4& nodeTransform,
         std::string name = "")
        : m_name(std::move(name)),
          m_material(material),
          m_nodeTransform(nodeTransform),
          m_vertexCount(vertices.size()),
          m_indexCount(indices.size()) {
        setupBuffers(vertices, indices);
    }

    ~Mesh() {
        release();
    }

    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;

    Mesh(Mesh&& other) noexcept
        : m_name(std::move(other.m_name)),
          m_material(std::move(other.m_material)),
          m_nodeTransform(other.m_nodeTransform),
          m_vao(other.m_vao),
          m_vbo(other.m_vbo),
          m_ebo(other.m_ebo),
          m_vertexCount(other.m_vertexCount),
          m_indexCount(other.m_indexCount) {
        other.m_vao = 0;
        other.m_vbo = 0;
        other.m_ebo = 0;
        other.m_vertexCount = 0;
        other.m_indexCount = 0;
    }

    Mesh& operator=(Mesh&& other) noexcept {
        if (this != &other) {
            release();
            m_name = std::move(other.m_name);
            m_material = std::move(other.m_material);
            m_nodeTransform = other.m_nodeTransform;
            m_vao = other.m_vao;
            m_vbo = other.m_vbo;
            m_ebo = other.m_ebo;
            m_vertexCount = other.m_vertexCount;
            m_indexCount = other.m_indexCount;
            other.m_vao = 0;
            other.m_vbo = 0;
            other.m_ebo = 0;
            other.m_vertexCount = 0;
            other.m_indexCount = 0;
        }
        return *this;
    }

    void draw(const Shader& shader,
              const glm::mat4& parentModelMatrix,
              bool enableTextures = true) const {
        if (m_vao == 0 || m_indexCount == 0) return;

        const glm::mat4 worldModel = parentModelMatrix * m_nodeTransform;
        glm::mat3 normalMatrix(1.0f);
        const float det = glm::determinant(glm::mat3(worldModel));
        if (std::abs(det) > 1e-8f) {
            normalMatrix = glm::inverseTranspose(glm::mat3(worldModel));
        }

        shader.setMat4("uModel", worldModel);
        shader.setMat3("uNormalMatrix", normalMatrix);

        // Bind material uniforms
        shader.setVec3("uMaterial.ambient", m_material.ambient);
        shader.setVec3("uMaterial.diffuse", m_material.diffuse);
        shader.setVec3("uMaterial.specular", m_material.specular);
        shader.setFloat("uMaterial.shininess", m_material.shininess);

        const bool useDiff = enableTextures && (m_material.diffuseMap != 0);
        const bool useSpec = enableTextures && (m_material.specularMap != 0);
        const bool useNorm = enableTextures && (m_material.normalMap != 0);

        shader.setBool("uMaterial.hasDiffuseMap", useDiff);
        shader.setBool("uMaterial.hasSpecularMap", useSpec);
        shader.setBool("uMaterial.hasNormalMap", useNorm);

        const GLuint fallbackTex = TextureLibrary::dummyWhiteTexture();

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, useDiff ? m_material.diffuseMap : fallbackTex);
        shader.setInt("uDiffuseMap", 0);

        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, useSpec ? m_material.specularMap : fallbackTex);
        shader.setInt("uSpecularMap", 1);

        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, useNorm ? m_material.normalMap : fallbackTex);
        shader.setInt("uNormalMap", 2);

        glBindVertexArray(m_vao);
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(m_indexCount), GL_UNSIGNED_INT, nullptr);
        glBindVertexArray(0);
    }

    size_t vertexCount() const { return m_vertexCount; }
    size_t triangleCount() const { return m_indexCount / 3; }
    const std::string& name() const { return m_name; }
    const MaterialData& material() const { return m_material; }

private:
    std::string m_name;
    MaterialData m_material;
    glm::mat4 m_nodeTransform{1.0f};
    GLuint m_vao = 0;
    GLuint m_vbo = 0;
    GLuint m_ebo = 0;
    size_t m_vertexCount = 0;
    size_t m_indexCount = 0;

    void setupBuffers(const std::vector<Vertex>& vertices,
                      const std::vector<unsigned int>& indices) {
        if (vertices.empty() || indices.empty()) return;

        glGenVertexArrays(1, &m_vao);
        glGenBuffers(1, &m_vbo);
        glGenBuffers(1, &m_ebo);

        glBindVertexArray(m_vao);

        glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
        glBufferData(GL_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)),
                     vertices.data(),
                     GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(indices.size() * sizeof(unsigned int)),
                     indices.data(),
                     GL_STATIC_DRAW);

        // layout(location = 0) position
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                              reinterpret_cast<void*>(offsetof(Vertex, position)));
        // layout(location = 1) normal
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                              reinterpret_cast<void*>(offsetof(Vertex, normal)));
        // layout(location = 2) texCoords
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                              reinterpret_cast<void*>(offsetof(Vertex, texCoords)));
        // layout(location = 3) tangent
        glEnableVertexAttribArray(3);
        glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                              reinterpret_cast<void*>(offsetof(Vertex, tangent)));

        glBindVertexArray(0);
    }

    void release() {
        if (m_ebo != 0) {
            glDeleteBuffers(1, &m_ebo);
            m_ebo = 0;
        }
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
