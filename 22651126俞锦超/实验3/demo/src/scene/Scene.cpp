#include "scene/Scene.h"

#include <cstdio>
#include <utility>

Scene::Scene() {
    // 模型的默认材质：暖色陶土/象牙质感，适合观察多光源下的明暗与高光。
    mModelMaterial.baseColor = glm::vec3(0.58f, 0.45f, 0.33f);
    mModelMaterial.roughness = 0.42f;
    mModelMaterial.metallic = 0.0f;
    mModelMaterial.specular = 0.80f;

    // 地面材质：较光滑的深色展台，能在光线追踪模式下反射模型与天空。
    mGroundMaterial.baseColor = glm::vec3(0.90f, 0.95f, 1.00f);
    mGroundMaterial.roughness = 0.18f;
    mGroundMaterial.metallic = 0.0f;
    mGroundMaterial.specular = 1.80f;
}

bool Scene::init(const std::string& assetDir, std::string& error) {
    if (!mGroundMesh.createGround(kGroundHalfSize, kGroundUvTiles, error)) {
        return false;
    }
    if (!mGridTexture.loadFromFile(assetDir + "/grid.png", /*repeat=*/true, error)) {
        return false;
    }
    return loadModel(assetDir, 0, error);
}

bool Scene::loadModel(const std::string& assetDir, int formatIndex, std::string& error) {
    ModelData data;
    if (!mLoader.loadFormat(assetDir, formatIndex, data, error)) {
        return false;
    }

    // 先上传到临时 Mesh，成功后再替换旧网格，保证加载失败不会破坏当前场景。
    Mesh newMesh;
    if (!newMesh.upload(data, error)) {
        return false;
    }

    mModelStats = data.stats;
    mModelData = std::move(data);
    mModelMesh = std::move(newMesh);
    mModelCenter = mModelData.boundsCenter();
    mModelRadius = mModelData.boundingRadius();
    mCurrentFormat = formatIndex;
    ++mRevision;

    const glm::vec3 size = mModelData.boundsSize();
    std::printf("[scene] 已加载 %s: %zu 顶点 / %zu 三角形，归一化尺寸 %.2f x %.2f x %.2f，耗时 %.1f ms\n",
                mModelStats.formatName.c_str(), mModelStats.vertices, mModelStats.triangles,
                size.x, size.y, size.z, mModelStats.loadMs);
    return true;
}
