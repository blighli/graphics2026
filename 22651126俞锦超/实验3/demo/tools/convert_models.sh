#!/usr/bin/env bash
# ============================================================
# 从 Stanford Dragon 原始 PLY 生成 assets/models 下的三种格式：
#   StanfordDragon.obj (+ .mtl)
#   StanfordDragon.3ds
#   StanfordDragon.stl（二进制 STL）
#
# 原始资源：Stanford 3D Scanning Repository
#   curl -O https://graphics.stanford.edu/pub/3Dscanrep/dragon/dragon_recon.tar.gz
#   tar -xzf dragon_recon.tar.gz
# 使用其中降采样版本 dragon_recon/dragon_vrip_res3.ply
# （约 4.8 万三角形；全分辨率 dragon_vrip.ply 为 87 万三角形，顶点数超过 3DS 的
#  16 位索引上限，不适合导出 3DS）。
#
# 依赖：Assimp 命令行工具（Ubuntu: sudo apt install assimp-utils）与 python3。
# 本实验生成资源时使用 Assimp 6.0.4。
# 注意：3DS 在运行时导入后会做 Z-up -> Y-up 转换，三份文件导入时都会生成平滑法线，
#       详见 src/model/ModelLoader.cpp 与 src/model/ModelProcessor.cpp。
# ============================================================
set -euo pipefail

if [ $# -lt 1 ]; then
    echo "用法: $0 /path/to/dragon_vrip_res3.ply" >&2
    exit 1
fi

SOURCE_PLY="$(cd "$(dirname "$1")" && pwd)/$(basename "$1")"
if [ ! -f "${SOURCE_PLY}" ]; then
    echo "找不到 PLY 文件: ${SOURCE_PLY}" >&2
    exit 1
fi
if ! command -v assimp >/dev/null 2>&1; then
    echo "未找到 assimp 命令，请先安装 assimp-utils" >&2
    exit 1
fi

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
MODEL_DIR="${SCRIPT_DIR}/../assets/models"
TMP_STL="$(mktemp --suffix=.stl)"
trap 'rm -f "${TMP_STL}"' EXIT

mkdir -p "${MODEL_DIR}"
cd "${MODEL_DIR}"

# 1) Assimp 导出 OBJ / 3DS / ASCII STL
assimp export "${SOURCE_PLY}" StanfordDragon.obj
assimp export "${SOURCE_PLY}" StanfordDragon.3ds
assimp export "${SOURCE_PLY}" "${TMP_STL}"

# 2) 把 ASCII STL 转成二进制 STL（约 11MB -> 2.3MB），Assimp 可直接读取
python3 - "${TMP_STL}" "StanfordDragon.stl" <<'PY'
import struct
import sys

src, dst = sys.argv[1], sys.argv[2]
vertices = []
with open(src, "r", encoding="ascii") as handle:
    for line in handle:
        parts = line.strip().split()
        if parts and parts[0] == "vertex":
            vertices.append(tuple(float(v) for v in parts[1:4]))

if len(vertices) % 3 != 0:
    raise SystemExit("ASCII STL 顶点数不是 3 的倍数")

triangle_count = len(vertices) // 3
with open(dst, "wb") as handle:
    handle.write(b"Stanford Dragon (dragon_vrip_res3) - binary STL".ljust(80, b"\0"))
    handle.write(struct.pack("<I", triangle_count))
    for i in range(triangle_count):
        a, b, c = vertices[3 * i : 3 * i + 3]
        ux, uy, uz = b[0] - a[0], b[1] - a[1], b[2] - a[2]
        vx, vy, vz = c[0] - a[0], c[1] - a[1], c[2] - a[2]
        nx, ny, nz = uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx
        length = (nx * nx + ny * ny + nz * nz) ** 0.5
        if length > 0.0:
            nx, ny, nz = nx / length, ny / length, nz / length
        handle.write(struct.pack("<12fH", nx, ny, nz, *a, *b, *c, 0))

print("binary STL triangles:", triangle_count)
PY

ls -lh StanfordDragon.obj StanfordDragon.mtl StanfordDragon.3ds StanfordDragon.stl
