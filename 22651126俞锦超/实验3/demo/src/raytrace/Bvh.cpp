#include "raytrace/Bvh.h"

#include <algorithm>
#include <limits>
#include <numeric>
#include <utility>

void Bvh::build(std::vector<TraceTriangle> triangles) {
    mNodes.clear();
    mTriangles.clear();
    mOrdered.clear();
    mSource = std::move(triangles);
    mOrder.clear();
    mCentroids.clear();

    const std::size_t count = mSource.size();
    if (count == 0) {
        mSource.clear();
        return;
    }

    mCentroids.resize(count);
    for (std::size_t i = 0; i < count; ++i) {
        const TraceTriangle& tri = mSource[i];
        mCentroids[i] = glm::vec3(tri.v0) +
                        (glm::vec3(tri.edge1) + glm::vec3(tri.edge2)) / 3.0f;
    }

    mOrder.resize(count);
    std::iota(mOrder.begin(), mOrder.end(), 0u);

    // 满二叉树节点数最多 2N-1；预先保留避免递归中反复扩容。
    mNodes.reserve(count * 2);
    mOrdered.reserve(count);

    mNodes.emplace_back();
    buildNode(0, 0u, static_cast<std::uint32_t>(count));

    // 叶子按遍历顺序把三角形拷贝到 mOrdered，得到连续的三角形数组。
    mTriangles = std::move(mOrdered);

    // 释放构建期临时内存。
    mSource.clear();
    mSource.shrink_to_fit();
    mCentroids.clear();
    mCentroids.shrink_to_fit();
    mOrder.clear();
    mOrder.shrink_to_fit();
    mOrdered.clear();
}

void Bvh::buildNode(int nodeIndex, std::uint32_t begin, std::uint32_t end) {
    const std::uint32_t count = end - begin;

    glm::vec3 boundsMin(std::numeric_limits<float>::max());
    glm::vec3 boundsMax(std::numeric_limits<float>::lowest());
    glm::vec3 centroidMin(std::numeric_limits<float>::max());
    glm::vec3 centroidMax(std::numeric_limits<float>::lowest());

    for (std::uint32_t i = begin; i < end; ++i) {
        const std::uint32_t triIndex = mOrder[i];
        const TraceTriangle& tri = mSource[triIndex];
        const glm::vec3 p0 = glm::vec3(tri.v0);
        const glm::vec3 p1 = p0 + glm::vec3(tri.edge1);
        const glm::vec3 p2 = p0 + glm::vec3(tri.edge2);
        boundsMin = glm::min(boundsMin, glm::min(p0, glm::min(p1, p2)));
        boundsMax = glm::max(boundsMax, glm::max(p0, glm::max(p1, p2)));
        centroidMin = glm::min(centroidMin, mCentroids[triIndex]);
        centroidMax = glm::max(centroidMax, mCentroids[triIndex]);
    }

    // 叶节点，或所有三角形质心重合（无法继续划分）：直接存放三角形。
    const glm::vec3 centroidExtent = centroidMax - centroidMin;
    const float extentX = centroidExtent.x;
    const float extentY = centroidExtent.y;
    const float extentZ = centroidExtent.z;
    const float maxExtent = std::max(extentX, std::max(extentY, extentZ));

    if (count <= kLeafSize || maxExtent <= 1e-9f) {
        const auto first = static_cast<std::uint32_t>(mOrdered.size());
        for (std::uint32_t i = begin; i < end; ++i) {
            mOrdered.push_back(mSource[mOrder[i]]);
        }
        // 叶子编码：bmin.w = 首三角形下标，bmax.w = -三角形数量（负数区分内部节点）。
        mNodes[nodeIndex].bmin = glm::vec4(boundsMin, static_cast<float>(first));
        mNodes[nodeIndex].bmax = glm::vec4(boundsMax, -static_cast<float>(count));
        return;
    }

    // 选择质心分布最分散的轴，沿中位数划分，保证树高平衡。
    int axis = 0;
    if (extentY > extentX && extentY >= extentZ) {
        axis = 1;
    } else if (extentZ > extentX && extentZ > extentY) {
        axis = 2;
    }

    const std::uint32_t mid = begin + count / 2;
    std::nth_element(mOrder.begin() + begin, mOrder.begin() + mid, mOrder.begin() + end,
                     [this, axis](std::uint32_t lhs, std::uint32_t rhs) {
                         return mCentroids[lhs][axis] < mCentroids[rhs][axis];
                     });

    // 先一次性分配左右孩子节点，再递归（vector 扩容后下标仍然有效）。
    const int leftIndex = static_cast<int>(mNodes.size());
    mNodes.emplace_back();
    const int rightIndex = static_cast<int>(mNodes.size());
    mNodes.emplace_back();

    mNodes[nodeIndex].bmin = glm::vec4(boundsMin, static_cast<float>(leftIndex));
    mNodes[nodeIndex].bmax = glm::vec4(boundsMax, static_cast<float>(rightIndex));

    buildNode(leftIndex, begin, mid);
    buildNode(rightIndex, mid, end);
}
