#include "scene/Mesh.h"

#include <cstddef>

static_assert(sizeof(GLuint) == sizeof(std::uint32_t), "索引类型必须为 32 位无符号整数");

Mesh::~Mesh() {
    release();
}

Mesh::Mesh(Mesh&& other) noexcept
    : mVao(other.mVao), mVbo(other.mVbo), mEbo(other.mEbo), mIndexCount(other.mIndexCount) {
    other.mVao = 0;
    other.mVbo = 0;
    other.mEbo = 0;
    other.mIndexCount = 0;
}

Mesh& Mesh::operator=(Mesh&& other) noexcept {
    if (this != &other) {
        release();
        mVao = other.mVao;
        mVbo = other.mVbo;
        mEbo = other.mEbo;
        mIndexCount = other.mIndexCount;
        other.mVao = 0;
        other.mVbo = 0;
        other.mEbo = 0;
        other.mIndexCount = 0;
    }
    return *this;
}

void Mesh::release() {
    if (mEbo != 0) {
        glDeleteBuffers(1, &mEbo);
        mEbo = 0;
    }
    if (mVbo != 0) {
        glDeleteBuffers(1, &mVbo);
        mVbo = 0;
    }
    if (mVao != 0) {
        glDeleteVertexArrays(1, &mVao);
        mVao = 0;
    }
    mIndexCount = 0;
}

bool Mesh::uploadData(const std::vector<ModelVertex>& vertices,
                      const std::vector<std::uint32_t>& indices, std::string& error) {
    if (vertices.empty() || indices.empty()) {
        error = "网格数据为空";
        return false;
    }

    release();
    glGenVertexArrays(1, &mVao);
    glGenBuffers(1, &mVbo);
    glGenBuffers(1, &mEbo);

    glBindVertexArray(mVao);

    glBindBuffer(GL_ARRAY_BUFFER, mVbo);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(vertices.size() * sizeof(ModelVertex)),
                 vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mEbo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(indices.size() * sizeof(std::uint32_t)),
                 indices.data(), GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(ModelVertex),
                          reinterpret_cast<void*>(offsetof(ModelVertex, position)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(ModelVertex),
                          reinterpret_cast<void*>(offsetof(ModelVertex, normal)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(ModelVertex),
                          reinterpret_cast<void*>(offsetof(ModelVertex, texCoord)));

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    mIndexCount = static_cast<GLsizei>(indices.size());
    return true;
}

bool Mesh::upload(const ModelData& model, std::string& error) {
    return uploadData(model.vertices, model.indices, error);
}

bool Mesh::createGround(float halfSize, float uvTiles, std::string& error) {
    if (halfSize <= 0.0f || uvTiles <= 0.0f) {
        error = "地面参数无效";
        return false;
    }

    const float h = halfSize;
    const float t = uvTiles;
    // 逆时针绕序（从 +Y 方向看），法线朝上。
    const std::vector<ModelVertex> vertices = {
        {{-h, 0.0f, -h}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f}},
        {{-h, 0.0f,  h}, {0.0f, 1.0f, 0.0f}, {0.0f, t}},
        {{ h, 0.0f,  h}, {0.0f, 1.0f, 0.0f}, {t, t}},
        {{ h, 0.0f, -h}, {0.0f, 1.0f, 0.0f}, {t, 0.0f}},
    };
    const std::vector<std::uint32_t> indices = {0, 1, 2, 0, 2, 3};
    return uploadData(vertices, indices, error);
}

void Mesh::draw() const {
    if (mVao == 0) {
        return;
    }
    glBindVertexArray(mVao);
    glDrawElements(GL_TRIANGLES, mIndexCount, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}
