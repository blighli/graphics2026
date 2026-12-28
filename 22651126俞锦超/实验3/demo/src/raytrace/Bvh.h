#pragma once

#include <glm/glm.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

// 供 GPU 光线追踪遍历的三角形（世界空间，已预计算边向量与单位法线）。
// 内存布局与 ray_tracing.frag 中的读取方式一一对应：每个三角形占 4 个 vec4。
struct TraceTriangle {
    glm::vec4 v0{0.0f};      // xyz = 顶点 A
    glm::vec4 edge1{0.0f};   // xyz = B - A
    glm::vec4 edge2{0.0f};   // xyz = C - A
    glm::vec4 normal{0.0f};  // xyz = 单位面法线
};

// 扁平化 BVH 节点（每个节点占 2 个 vec4）。
//   bmin.w：内部节点 = 左孩子下标；叶子 = 首个三角形下标
//   bmax.w：内部节点 = 右孩子下标（>= 0）；叶子 = -三角形数量（< 0）
// 用浮点数打包下标是为了直接复用 RGBA32F 纹理缓冲；万级三角形的下标可被 float 精确表示。
struct BvhNode {
    glm::vec4 bmin{0.0f};
    glm::vec4 bmax{0.0f};
};

// CPU 端 BVH 构建器（中位数划分、叶子最多 4 个三角形）。
// 不依赖 OpenGL：构建完成后由 raytrace/RayTraceScene 上传为纹理缓冲。
class Bvh {
public:
    void build(std::vector<TraceTriangle> triangles);

    bool empty() const { return mNodes.empty(); }
    std::size_t nodeCount() const { return mNodes.size(); }
    std::size_t triangleCount() const { return mTriangles.size(); }
    const std::vector<BvhNode>& nodes() const { return mNodes; }
    const std::vector<TraceTriangle>& triangles() const { return mTriangles; }

private:
    static constexpr std::uint32_t kLeafSize = 4;

    // 递归构建；order[begin, end) 是当前节点包含的三角形在 mSource 中的下标。
    void buildNode(int nodeIndex, std::uint32_t begin, std::uint32_t end);

    std::vector<BvhNode> mNodes;
    std::vector<TraceTriangle> mTriangles;

    // 构建期间的临时数据，build() 结束后释放。
    std::vector<TraceTriangle> mSource;
    std::vector<glm::vec3> mCentroids;
    std::vector<std::uint32_t> mOrder;
    std::vector<TraceTriangle> mOrdered;
};
