#pragma once

#include "model/ModelData.h"

#include <string>
#include <vector>

// 一种可切换的模型文件格式：三个条目指向 assets 下同一模型的不同格式文件。
struct ModelFormat {
    std::string id;            // 短标识：OBJ / 3DS / STL
    std::string description;   // 面板中展示的说明
    std::string relativePath;  // 相对于 assets/ 的路径
};

// 模型模块的对外入口：组合 AssimpImporter（读取）与 ModelProcessor（归一化）。
class ModelLoader {
public:
    // 实验要求的三种格式（同一模型的 OBJ / 3DS / STL 各一份）。
    static const std::vector<ModelFormat>& supportedFormats();

    // 按格式索引加载：assetDir + "/" + formats[index].relativePath。
    bool loadFormat(const std::string& assetDir, int formatIndex, ModelData& out,
                    std::string& error) const;

    // 加载任意 Assimp 支持的模型文件，并完成归一化与统计。
    bool loadFile(const std::string& path, ModelData& out, std::string& error) const;
};
