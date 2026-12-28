#pragma once

#include "model/ModelData.h"

#include <string>

// 仅负责“用 Assimp 把文件读成 CPU 网格数据”。
// 坐标归一化、法线修复等后处理放在 ModelProcessor，保持职责单一。
namespace AssimpImporter {

// 支持 OBJ / 3DS / STL 等 Assimp 内置导入器能识别的格式。
// 节点层级变换会被烘焙进顶点位置，非三角形图元会被丢弃。
bool import(const std::string& path, ModelData& out, std::string& error);

// 由文件扩展名得到大写格式名（"OBJ" / "3DS" / "STL"）。
std::string formatName(const std::string& path);

}  // namespace AssimpImporter
