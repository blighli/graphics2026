#!/usr/bin/env bash
# ============================================================
# 把同一份 WaltHead.obj 导出为 3DS 与 STL，使 assets/models 下的
# 三种格式来自完全相同的网格数据（8146 顶点 / 16160 三角形）。
#
# 原始 OBJ + MTL 来源（three.js 示例模型）：
#   https://github.com/mrdoob/three.js/tree/dev/examples/models/obj/walt
#
# 依赖：Assimp 命令行工具（Ubuntu: sudo apt install assimp-utils）
# 本实验生成资源时使用的是 Assimp 6.0.4。
# 注意：3DS 在运行时导入后会做 Z-up -> Y-up 转换，STL 会重建平滑法线，
#       详见 src/model/ModelLoader.cpp 与 src/model/ModelProcessor.cpp。
# ============================================================
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
MODEL_DIR="${SCRIPT_DIR}/../assets/models"

if ! command -v assimp >/dev/null 2>&1; then
    echo "未找到 assimp 命令，请先安装 assimp-utils" >&2
    exit 1
fi

cd "${MODEL_DIR}"
assimp export WaltHead.obj WaltHead.3ds
assimp export WaltHead.obj WaltHead.stl
ls -lh WaltHead.obj WaltHead.mtl WaltHead.3ds WaltHead.stl
