"""仅修改提示文字时运行，需要 Pillow、PyMuPDF 和 DejaVu Sans。"""
from io import BytesIO
from pathlib import Path

import pymupdf
from PIL import Image, ImageDraw, ImageFont

# 以两倍像素密度预绘，运行时无需查找中文字体。
width, height = 296, 480
sheet = Image.new("L", (width, height * 8))
draw = ImageDraw.Draw(sheet)
cn = ImageFont.truetype(BytesIO(pymupdf.Font("china-s").buffer), 28)
latin = ImageFont.truetype("DejaVuSans-Bold.ttf", 26)


def label(x, y, text, font=cn):
    left, top, right, bottom = font.getbbox(text)
    draw.text((x - (left + right) // 2, y - (top + bottom) // 2),
              text, font=font, fill=255, stroke_width=int(font is cn), stroke_fill=130)


def column(index, items):
    # 左侧是视角操作，右侧是通用操作。每列内键帽等宽，说明文字对齐。
    left = index < 2
    cap = 136 if left else 80
    x = 8 if left else width - 8 - cap - 16 - 56
    for i, (key, action) in enumerate(items):
        y = index * height + 30 + i * 60
        font = latin if key.isascii() else cn
        size = round(cn.getlength(action))
        assert font.getlength(key) + 10 <= cap and x + cap + 16 + size <= width - 8
        draw.rounded_rectangle((x, y - 21, x + cap, y + 21),
                               radius=9, outline=228, width=2)
        label(x + cap // 2, y, key, font)
        label(x + cap + 16 + size // 2, y, action)


column(0, [("左键", "拖动旋转"), ("右键", "拖动平移"), ("滚轮", "缩放"), ("Tab", "进入漫游")])
column(1, [("左/右键", "拖动转向"), ("WASD", "移动"), ("E/Q", "升降"),
           ("左 Shift", "加速"), ("Tab", "返回环绕")])
for i, motion in enumerate(["停步", "行走", None]):
    for j, action in enumerate(["暂停", "继续"]):
        items = [("1", "日光"), ("2", "补光"), ("3", "廊灯")]
        if motion:
            items.append(("M", motion))
        items.extend([("空格", action), ("R", "重置"), ("H", "隐藏"), ("Esc", "退出")])
        column(2 + 2 * i + j, items)

sheet.resize((width // 2, height * 4), Image.Resampling.LANCZOS).save(
    Path(__file__).parent / "assets/hints.pgm"
)
