#include "model/ModelLoader.h"

#include "model/AssimpImporter.h"
#include "model/ModelProcessor.h"

#include <chrono>
#include <utility>

namespace {
// 归一化目标：最大边长 2.0，包围盒中心放在 (0, 1, 0)，
// 因此模型底部落在 y = 0 的地面上，相机与光照参数对所有格式通用。
constexpr float kNormalizedSize = 2.0f;
const glm::vec3 kNormalizedCenter(0.0f, 1.0f, 0.0f);
}  // namespace

const std::vector<ModelFormat>& ModelLoader::supportedFormats() {
    static const std::vector<ModelFormat> formats = {
        {"OBJ", "Wavefront OBJ · 文本格式，导入时生成平滑法线", "models/StanfordDragon.obj"},
        {"3DS", "3D Studio 3DS · 二进制格式，保留材质分组", "models/StanfordDragon.3ds"},
        {"STL", "Stereolithography STL · 只含三角面片，需重建平滑法线", "models/StanfordDragon.stl"},
    };
    return formats;
}

bool ModelLoader::loadFormat(const std::string& assetDir, int formatIndex, ModelData& out,
                             std::string& error) const {
    const auto& formats = supportedFormats();
    if (formatIndex < 0 || formatIndex >= static_cast<int>(formats.size())) {
        error = "未知的模型格式索引: " + std::to_string(formatIndex);
        return false;
    }
    return loadFile(assetDir + "/" + formats[formatIndex].relativePath, out, error);
}

bool ModelLoader::loadFile(const std::string& path, ModelData& out, std::string& error) const {
    const auto start = std::chrono::steady_clock::now();

    ModelData model;
    if (!AssimpImporter::import(path, model, error)) {
        return false;
    }
    // 3DS 文件按 Z 轴朝上保存，Assimp 不会自动转换；统一转到 Y 轴朝上，
    // 这样同一模型的 OBJ / 3DS / STL 在场景中朝向与包围盒完全一致。
    if (model.stats.formatName == "3DS") {
        ModelProcessor::convertZUpToYUp(model);
    }
    if (!ModelProcessor::normalize(model, kNormalizedSize, kNormalizedCenter)) {
        error = "模型尺寸退化或包含非法坐标，无法归一化: " + path;
        return false;
    }

    const auto end = std::chrono::steady_clock::now();
    model.stats.sourcePath = path;
    model.stats.formatName = AssimpImporter::formatName(path);
    model.stats.vertices = model.vertices.size();
    model.stats.triangles = model.indices.size() / 3;
    model.stats.loadMs =
        std::chrono::duration<float, std::milli>(end - start).count();

    out = std::move(model);
    return true;
}
