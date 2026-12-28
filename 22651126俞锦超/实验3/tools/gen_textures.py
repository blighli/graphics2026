#!/usr/bin/env python3
"""生成实验 3 的地面网格贴图（纯 Python，无第三方依赖）。

输出:
    assets/grid.png   512x512 深蓝灰展台 + 发光网格线

纹理在地面上平铺 12 次（地面 24m x 24m），因此：
    * 纹理边界（x/y = 0）对应每 2m 一条的主网格线；
    * 纹理中线（x/y = 256）对应每 1m 一条的次网格线。
PNG 使用 8 位 RGB、无交错、filter=0，方便项目内的纹理加载器解析。
运行: python3 tools/gen_textures.py
"""

import os
import struct
import zlib

ASSET_DIR = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "assets")


def write_png(path, width, height, rgb_rows):
    """把逐行 RGB 字节写入 PNG 文件（filter 固定为 0）。"""
    def chunk(tag, data):
        body = tag + data
        return struct.pack(">I", len(data)) + body + struct.pack(">I", zlib.crc32(body) & 0xFFFFFFFF)

    raw = b"".join(b"\x00" + bytes(row) for row in rgb_rows)
    png = b"\x89PNG\r\n\x1a\n"
    png += chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
    png += chunk(b"IDAT", zlib.compress(raw, 9))
    png += chunk(b"IEND", b"")
    with open(path, "wb") as f:
        f.write(png)


def mix(a, b, t):
    t = max(0.0, min(1.0, t))
    return tuple(int(a[i] + (b[i] - a[i]) * t + 0.5) for i in range(3))


def make_grid(size=512):
    """深蓝灰展台 + 青色网格线：边界为主网格线，中心为次网格线。"""
    half = size // 2
    cell = 64
    # 颜色（sRGB）：底色 / 次网格线 / 主网格线 / 交点
    base_dark = (36, 44, 58)
    base_light = (42, 51, 67)
    minor_core = (72, 116, 164)
    minor_glow = (48, 80, 118)
    major_core = (138, 196, 248)
    major_glow = (70, 122, 190)
    cross_core = (188, 228, 255)

    rows = []
    for y in range(size):
        row = []
        for x in range(size):
            # 64 像素棋盘微差，给地面一点展台拼块感
            parity = ((x // cell) + (y // cell)) & 1
            color = base_light if parity else base_dark

            # 细微噪点，避免大面积纯色出现色带
            noise = (((x * 73856093) ^ (y * 19349663)) & 0xFF) / 255.0 - 0.5
            color = tuple(max(0, min(255, int(c + noise * 4))) for c in color)

            # 到主网格线（纹理边界）的距离
            d_edge = min(x, size - 1 - x, y, size - 1 - y)
            # 到次网格线（纹理中心）的距离
            d_mid = min(abs(x - half), abs(y - half))

            # 次网格线：2 像素亮芯 + 外侧柔和辉光
            if d_mid <= 1:
                color = mix(color, minor_core, 0.95)
            elif d_mid <= 7:
                color = mix(color, minor_glow, (8 - d_mid) / 14.0)

            # 主网格线：3 像素亮芯 + 外侧较宽辉光
            if d_edge <= 1:
                color = mix(color, major_core, 0.98)
            elif d_edge <= 12:
                color = mix(color, major_glow, (13 - d_edge) / 20.0)

            # 主次网格交点：高亮节点
            if d_edge <= 2 and d_mid <= 2:
                color = mix(color, cross_core, 0.85)

            row.extend(color)
        rows.append(row)
    return rows


def main():
    os.makedirs(ASSET_DIR, exist_ok=True)
    out_path = os.path.join(ASSET_DIR, "grid.png")
    write_png(out_path, 512, 512, make_grid(512))
    print("wrote", out_path)


if __name__ == "__main__":
    main()
