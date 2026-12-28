#pragma once

#include "model/ModelData.h"
#include "model/ModelLoader.h"
#include "scene/Mesh.h"
#include "texture/Texture.h"

#include <glm/glm.hpp>

#include <cstdint>
#include <string>

// 场景：持有模型网格、地面网格、地面贴图以及材质参数。
// 它只描述“场景里有什么”，不处理输入事件，也不直接绘制；
// Renderer 读取这些数据完成渲染，RayTraceScene 读取 modelData() 构建 BVH。
class Scene {
public:
    // 地面为 24 x 24 的正方形（半边长 12），网格贴图平铺 12 次 => 2 米一大格。
    static constexpr float kGroundHalfSize = 12.0f;
    static constexpr float kGroundUvTiles = 12.0f;

    Scene();

    // 创建地面并加载默认模型（格式索引 0：OBJ）。
    bool init(const std::string& assetDir, std::string& error);

    // 切换模型格式并重新加载。失败时保留原有模型与网格不变。
    bool loadModel(const std::string& assetDir, int formatIndex, std::string& error);

    const Mesh& modelMesh() const { return mModelMesh; }
    const Mesh& groundMesh() const { return mGroundMesh; }
    const Texture& gridTexture() const { return mGridTexture; }

    // 模型矩阵固定为单位阵：归一化时已经把模型放到了世界坐标原点附近。
    const glm::mat4& modelMatrix() const { return mModelMatrix; }

    ModelMaterial& modelMaterial() { return mModelMaterial; }
    const ModelMaterial& modelMaterial() const { return mModelMaterial; }
    const ModelMaterial& groundMaterial() const { return mGroundMaterial; }

    const ModelStats& modelStats() const { return mModelStats; }
    const ModelData& modelData() const { return mModelData; }

    // 归一化后的包围球（相机围绕模型旋转的中心与初始距离依据）。
    const glm::vec3& modelCenter() const { return mModelCenter; }
    float modelRadius() const { return mModelRadius; }

    // 每次成功加载模型递增，Renderer 据此判断是否需要重建 BVH。
    std::uint64_t revision() const { return mRevision; }
    int currentFormat() const { return mCurrentFormat; }
    bool hasModel() const { return mModelMesh.valid(); }

private:
    ModelLoader mLoader;
    Mesh mModelMesh;
    Mesh mGroundMesh;
    Texture mGridTexture;
    ModelData mModelData;
    ModelMaterial mModelMaterial;
    ModelMaterial mGroundMaterial;
    ModelStats mModelStats;
    glm::mat4 mModelMatrix{1.0f};
    glm::vec3 mModelCenter{0.0f, 1.0f, 0.0f};
    float mModelRadius = 1.0f;
    int mCurrentFormat = -1;
    std::uint64_t mRevision = 0;
};
