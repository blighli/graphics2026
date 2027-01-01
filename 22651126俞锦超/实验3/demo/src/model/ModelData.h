#pragma once

#include <glm/glm.hpp>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// CPU 端的顶点布局：与 GPU 顶点属性一一对应
//   location 0: position (vec3)
//   location 1: normal   (vec3)
//   location 2: texCoord (vec2)
struct ModelVertex {
    glm::vec3 position{0.0f};
    glm::vec3 normal{0.0f, 1.0f, 0.0f};
    glm::vec2 texCoord{0.0f};
};

// 表面材质参数。模型与地面共用同一套参数，由 G-buffer 写入、光照着色器读取。
struct ModelMaterial {
    glm::vec3 baseColor{0.72f, 0.58f, 0.45f};  // 线性空间反照率
    float roughness = 0.42f;                   // 粗糙度 [0.04, 1]
    float metallic = 0.0f;                     // 金属度 [0, 1]
    float specular = 0.75f;                    // 高光强度 [0, 1.5]
};

// 模型统计信息：既用于启动日志，也显示在 ImGui 的“模型信息”区域。
struct ModelStats {
    std::string formatName;      // 由扩展名得到的大写格式名：OBJ / 3DS / STL ...
    std::string sourcePath;      // 实际加载的文件路径
    std::size_t rawVertices = 0; // 导入后、归一化前的顶点数
    std::size_t rawTriangles = 0;
    std::size_t vertices = 0;    // 最终送入 GPU 的顶点数
    std::size_t triangles = 0;
    float loadMs = 0.0f;         // 导入 + 处理耗时（毫秒）
};

// 一个已导入并归一化的模型：纯 CPU 数据，不包含任何 OpenGL 状态。
// scene/Mesh 负责把它上传到 GPU；raytrace/RayTraceScene 负责用三角形构建 BVH。
struct ModelData {
    std::vector<ModelVertex> vertices;
    std::vector<std::uint32_t> indices;  // 三角形索引，每 3 个构成一个三角形
    ModelMaterial material;              // 从文件读取的材质（场景会覆盖为默认材质）
    ModelStats stats;
    glm::vec3 boundsMin{0.0f};           // 归一化后的轴对齐包围盒
    glm::vec3 boundsMax{0.0f};

    bool empty() const { return vertices.empty() || indices.size() < 3; }

    glm::vec3 boundsCenter() const { return (boundsMin + boundsMax) * 0.5f; }
    glm::vec3 boundsSize() const { return boundsMax - boundsMin; }

    // 包围球半径（用于确定相机初始距离）。
    float boundingRadius() const { return glm::length(boundsMax - boundsMin) * 0.5f; }
};
