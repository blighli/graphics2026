#include "raytrace/RayTraceScene.h"

#include <cstdio>
#include <utility>
#include <vector>

namespace {

// 把一段 RGBA32F 数组上传为纹理缓冲；失败时清理本次创建的 GL 对象。
bool createBufferTexture(const void* data, std::size_t byteSize, GLuint& outBuffer,
                         GLuint& outTexture, std::string& error) {
    glGenBuffers(1, &outBuffer);
    glBindBuffer(GL_TEXTURE_BUFFER, outBuffer);
    glBufferData(GL_TEXTURE_BUFFER, static_cast<GLsizeiptr>(byteSize), data, GL_STATIC_DRAW);

    glGenTextures(1, &outTexture);
    glBindTexture(GL_TEXTURE_BUFFER, outTexture);
    glTexBuffer(GL_TEXTURE_BUFFER, GL_RGBA32F, outBuffer);
    glBindTexture(GL_TEXTURE_BUFFER, 0);
    glBindBuffer(GL_TEXTURE_BUFFER, 0);

    const GLenum glError = glGetError();
    if (glError != GL_NO_ERROR) {
        error = "创建光照追踪缓冲纹理失败（GL 错误 " + std::to_string(glError) + "）";
        glDeleteTextures(1, &outTexture);
        glDeleteBuffers(1, &outBuffer);
        outTexture = 0;
        outBuffer = 0;
        return false;
    }
    return true;
}

}  // namespace

RayTraceScene::~RayTraceScene() {
    release();
}

void RayTraceScene::release() {
    if (mNodeTexture != 0) {
        glDeleteTextures(1, &mNodeTexture);
        mNodeTexture = 0;
    }
    if (mTriangleTexture != 0) {
        glDeleteTextures(1, &mTriangleTexture);
        mTriangleTexture = 0;
    }
    if (mNodeBuffer != 0) {
        glDeleteBuffers(1, &mNodeBuffer);
        mNodeBuffer = 0;
    }
    if (mTriangleBuffer != 0) {
        glDeleteBuffers(1, &mTriangleBuffer);
        mTriangleBuffer = 0;
    }
}

bool RayTraceScene::init(const ModelData& model, const glm::mat4& modelMatrix, std::string& error) {
    // 1. 把模型三角形变换到世界空间，计算边向量与单位面法线。
    std::vector<TraceTriangle> triangles;
    triangles.reserve(model.indices.size() / 3);

    for (std::size_t i = 0; i + 2 < model.indices.size(); i += 3) {
        const std::uint32_t ia = model.indices[i];
        const std::uint32_t ib = model.indices[i + 1];
        const std::uint32_t ic = model.indices[i + 2];
        if (ia >= model.vertices.size() || ib >= model.vertices.size() ||
            ic >= model.vertices.size()) {
            continue;
        }

        const glm::vec3 p0 = glm::vec3(modelMatrix * glm::vec4(model.vertices[ia].position, 1.0f));
        const glm::vec3 p1 = glm::vec3(modelMatrix * glm::vec4(model.vertices[ib].position, 1.0f));
        const glm::vec3 p2 = glm::vec3(modelMatrix * glm::vec4(model.vertices[ic].position, 1.0f));

        const glm::vec3 edge1 = p1 - p0;
        const glm::vec3 edge2 = p2 - p0;
        glm::vec3 normal = glm::cross(edge1, edge2);
        const float length = glm::length(normal);
        if (length < 1e-12f) {
            continue;  // 退化三角形不参与求交
        }
        normal /= length;

        TraceTriangle tri;
        tri.v0 = glm::vec4(p0, 1.0f);
        tri.edge1 = glm::vec4(edge1, 0.0f);
        tri.edge2 = glm::vec4(edge2, 0.0f);
        tri.normal = glm::vec4(normal, 0.0f);
        triangles.push_back(tri);
    }

    if (triangles.empty()) {
        error = "模型没有有效三角形，无法构建光线追踪加速结构";
        return false;
    }

    // 2. 构建 CPU 端 BVH，并上传到临时的 GL 对象；成功后再替换旧资源。
    Bvh newBvh;
    newBvh.build(std::move(triangles));

    GLuint newNodeBuffer = 0;
    GLuint newTriangleBuffer = 0;
    GLuint newNodeTexture = 0;
    GLuint newTriangleTexture = 0;

    const auto& nodes = newBvh.nodes();
    const auto& tris = newBvh.triangles();
    if (!createBufferTexture(nodes.data(), nodes.size() * sizeof(BvhNode),
                             newNodeBuffer, newNodeTexture, error)) {
        return false;
    }
    if (!createBufferTexture(tris.data(), tris.size() * sizeof(TraceTriangle),
                             newTriangleBuffer, newTriangleTexture, error)) {
        glDeleteTextures(1, &newNodeTexture);
        glDeleteBuffers(1, &newNodeBuffer);
        return false;
    }

    release();
    mBvh = std::move(newBvh);
    mNodeBuffer = newNodeBuffer;
    mTriangleBuffer = newTriangleBuffer;
    mNodeTexture = newNodeTexture;
    mTriangleTexture = newTriangleTexture;

    std::printf("[raytrace] BVH 构建完成: %d 节点 / %d 三角形\n",
                nodeCount(), triangleCount());
    return true;
}

void RayTraceScene::bind() const {
    glActiveTexture(GL_TEXTURE0 + kNodeTextureUnit);
    glBindTexture(GL_TEXTURE_BUFFER, mNodeTexture);
    glActiveTexture(GL_TEXTURE0 + kTriangleTextureUnit);
    glBindTexture(GL_TEXTURE_BUFFER, mTriangleTexture);
    glActiveTexture(GL_TEXTURE0);
}
