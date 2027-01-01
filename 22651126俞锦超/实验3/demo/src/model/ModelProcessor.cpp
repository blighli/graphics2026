#include "model/ModelProcessor.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace ModelProcessor {

void computeBounds(ModelData& model) {
    if (model.vertices.empty()) {
        model.boundsMin = glm::vec3(0.0f);
        model.boundsMax = glm::vec3(0.0f);
        return;
    }
    glm::vec3 lo(std::numeric_limits<float>::max());
    glm::vec3 hi(std::numeric_limits<float>::lowest());
    for (const ModelVertex& vertex : model.vertices) {
        lo = glm::min(lo, vertex.position);
        hi = glm::max(hi, vertex.position);
    }
    model.boundsMin = lo;
    model.boundsMax = hi;
}

bool normalize(ModelData& model, float targetSize, const glm::vec3& targetCenter) {
    if (model.empty() || targetSize <= 0.0f) {
        return false;
    }
    computeBounds(model);
    const glm::vec3 size = model.boundsMax - model.boundsMin;
    const float maxExtent = std::max({size.x, size.y, size.z});
    if (!std::isfinite(maxExtent) || maxExtent <= 1e-8f) {
        return false;
    }

    const float scale = targetSize / maxExtent;
    const glm::vec3 center = (model.boundsMin + model.boundsMax) * 0.5f;
    for (ModelVertex& vertex : model.vertices) {
        vertex.position = (vertex.position - center) * scale + targetCenter;
        if (!std::isfinite(vertex.position.x) || !std::isfinite(vertex.position.y) ||
            !std::isfinite(vertex.position.z)) {
            return false;
        }
    }
    computeBounds(model);
    ensureValidNormals(model);
    return true;
}

void convertZUpToYUp(ModelData& model) {
    for (ModelVertex& vertex : model.vertices) {
        const glm::vec3 p = vertex.position;
        const glm::vec3 n = vertex.normal;
        vertex.position = glm::vec3(p.x, -p.z, p.y);
        vertex.normal = glm::vec3(n.x, -n.z, n.y);
    }
}

void recomputeSmoothNormals(ModelData& model) {
    for (ModelVertex& vertex : model.vertices) {
        vertex.normal = glm::vec3(0.0f);
    }
    for (std::size_t i = 0; i + 2 < model.indices.size(); i += 3) {
        const std::uint32_t ia = model.indices[i];
        const std::uint32_t ib = model.indices[i + 1];
        const std::uint32_t ic = model.indices[i + 2];
        if (ia >= model.vertices.size() || ib >= model.vertices.size() ||
            ic >= model.vertices.size()) {
            continue;
        }
        const glm::vec3& a = model.vertices[ia].position;
        const glm::vec3& b = model.vertices[ib].position;
        const glm::vec3& c = model.vertices[ic].position;
        // 未归一化的叉积长度 = 2 * 三角形面积，天然实现面积加权。
        const glm::vec3 faceNormal = glm::cross(b - a, c - a);
        model.vertices[ia].normal += faceNormal;
        model.vertices[ib].normal += faceNormal;
        model.vertices[ic].normal += faceNormal;
    }
    for (ModelVertex& vertex : model.vertices) {
        const float len = glm::length(vertex.normal);
        vertex.normal = len > 1e-8f ? vertex.normal / len : glm::vec3(0.0f, 1.0f, 0.0f);
    }
}

void ensureValidNormals(ModelData& model) {
    bool needsRebuild = false;
    for (const ModelVertex& vertex : model.vertices) {
        const float len2 = glm::dot(vertex.normal, vertex.normal);
        if (!std::isfinite(len2) || len2 < 1e-8f) {
            needsRebuild = true;
            break;
        }
    }
    if (needsRebuild) {
        recomputeSmoothNormals(model);
        return;
    }
    for (ModelVertex& vertex : model.vertices) {
        vertex.normal = glm::normalize(vertex.normal);
    }
}

}  // namespace ModelProcessor
