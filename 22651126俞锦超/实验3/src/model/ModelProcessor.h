#pragma once

#include "model/ModelData.h"

#include <glm/glm.hpp>

// 模型后处理：包围盒计算、坐标归一化、法线修复。
// 与 Assimp、OpenGL 均无关，只操作 ModelData。
namespace ModelProcessor {

// 重新计算轴对齐包围盒并写回模型与统计信息。
void computeBounds(ModelData& model);

// 把模型等比缩放到最大边长为 targetSize，并把包围盒中心移到 targetCenter。
// 约定 targetCenter.y == targetSize / 2，使模型底部正好落在地面 y = 0 上。
// 返回 false 表示模型退化（尺寸为 0 或包含非法数值）。
bool normalize(ModelData& model,
               float targetSize = 2.0f,
               const glm::vec3& targetCenter = glm::vec3(0.0f, 1.0f, 0.0f));

// 把 3D Studio（3DS）的 Z-up 坐标系转换成场景约定的 Y-up：
// 3DS 文件的高度沿 Z 轴保存，Assimp 导入后该轴向下；绕 X 轴旋转 +90°，
// 即 (x, y, z) -> (x, -z, y)，与同一模型的 OBJ / STL 朝向及包围盒一致。
// 变换矩阵行列式为 +1（纯旋转），三角形绕序与手性保持不变。
void convertZUpToYUp(ModelData& model);

// 面积加权平滑法线：对每个三角形累加未归一化的叉积，再对顶点法线归一化。
void recomputeSmoothNormals(ModelData& model);

// 归一化所有顶点法线；若发现零长度或非法法线，则整体重算平滑法线。
void ensureValidNormals(ModelData& model);

}  // namespace ModelProcessor
