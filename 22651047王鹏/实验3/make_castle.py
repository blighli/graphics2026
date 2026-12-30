"""移动城堡模型。只用 Python 标准库生成，运行程序时直接加载成品 OBJ。"""

from math import sin, cos, pi, sqrt
from pathlib import Path
from random import Random

R = Random(314)
out = Path(__file__).resolve().parent / "assets"
palette = dict(
    ink="252e3e",
    iron="415065",
    slate="586176",
    steel="89949c",
    ice="bad8cf",
    brass="e6ac58",
    gold="ffd687",
    copper="b66842",
    rust="853f33",
    timber="54333a",
    cedar="884538",
    oak="ad6543",
    plank="d38a57",
    plaster="ffe3ac",
    ivory="fff1c5",
    roof="c84432",
    tile="ec6040",
    wine="822d34",
    ridge="ff9a55",
    teal="23787c",
    jade="50aa9a",
    deep="205261",
    glass="244766",
    sky="78b9bf",
    lamp="ffbd4e",
    red="d82c34",
    cream="fff3d2",
    leaf="63943f",
    lime="abd155",
    blue="297498",
)
vertices = {}
faces = []
last = ""


def group(name):
    faces.append("o " + name)


def face(points, m):
    global last
    if m != last:
        faces.append("usemtl " + m)
        last = m
    ids = []
    for p in points:
        k = tuple(round(a, 5) for a in p)
        i = vertices.setdefault(k, len(vertices) + 1)
        if i not in ids:
            ids.append(i)
    if len(ids) >= 3:
        faces.append("f " + " ".join(map(str, ids)))


def add(a, b):
    return tuple(x + y for x, y in zip(a, b))


def sub(a, b):
    return tuple(x - y for x, y in zip(a, b))


def mul(a, k):
    return tuple(v * k for v in a)


def cross(a, b):
    x, y, z = a
    i, j, k = b
    return (y * k - z * j, z * i - x * k, x * j - y * i)


def unit(v):
    return mul(v, 1 / sqrt(sum(x * x for x in v)))


X = (1, 0, 0)
Y = (0, 1, 0)
Z = (0, 0, 1)


def box(c, d, m, u=X, v=Y, w=Z):
    p = [
        add(c, add(mul(u, i * d[0] / 2), add(mul(v, j * d[1] / 2), mul(w, k * d[2] / 2))))
        for k in (-1, 1)
        for j in (-1, 1)
        for i in (-1, 1)
    ]
    for f in [(0, 2, 3, 1), (4, 5, 7, 6), (0, 4, 6, 2), (1, 3, 7, 5), (2, 6, 7, 3), (0, 1, 5, 4)]:
        face([p[i] for i in f], m)


def beam(a, b, width, m, depth=None):
    u = unit(sub(b, a))
    w = unit(cross(u, Y if abs(u[1]) < 0.99 else Z))
    v = cross(w, u)
    box(mul(add(a, b), 0.5), (sqrt(sum(x * x for x in sub(b, a))), width, depth or width), m, u, v, w)


def tube(a, b, r, m, n=12, r2=None):
    w = unit(sub(b, a))
    u = unit(cross(Y if abs(w[1]) < 0.99 else Z, w))
    v = cross(w, u)

    def ring(p, r):
        return [
            add(p, add(mul(u, r * cos(2 * pi * i / n)), mul(v, r * sin(2 * pi * i / n))))
            for i in range(n)
        ]

    t = ring(a, r)
    q = ring(b, r if r2 is None else r2)
    for i in range(n):
        face([t[i - 1], t[i], q[i], q[i - 1]], m)
    face(t[::-1], m)
    face(q, m)


def cyl(x, y, z, r, h, m, n=16, r2=None):
    tube((x, y, z), (x, y + h, z), r, m, n, r2)


def disk(x, y, z, r, d, m, n=24):
    tube((x, y, z), (x, y, z + d), r, m, n)


def ball(c, r, m, n=12, l=7):
    def p(i, j):
        a = 2 * pi * i / n
        b = pi * (j / l - 0.5)
        return add(c, (r[0] * cos(a) * cos(b), r[1] * sin(b), -r[2] * sin(a) * cos(b)))

    for i in range(n):
        for j in range(l):
            face([p(i, j), p(i + 1, j), p(i + 1, j + 1), p(i, j + 1)], m)


def path(points, r, m):
    for a, b in zip(points, points[1:]):
        tube(a, b, r, m)
    for p in points[1:-1]:
        ball(p, (r, r, r), m, 10, 5)


def ladder(x, y, z, h):
    for dx in [-0.23, 0.23]:
        tube((x + dx, y, z), (x + dx, y + h, z), 0.033, "brass", 8)
    for j in range(int(h / 0.24)):
        tube((x - 0.23, y + j * 0.24, z), (x + 0.23, y + j * 0.24, z), 0.029, "brass", 8)


def window(x, y, z, w, h, side=0, lit=True, rear=False):
    def panel(a, b, c, d, e, f, m):
        if side:
            box((x + side * c, y + b, z - side * a), (f, e, d), m)
        else:
            box((x + a, y + b, z - c if rear else z + c), (d, e, f), m)

    panel(0, 0, 0.03, w + 0.16, h + 0.17, 0.13, "timber")
    panel(0, 0, 0.107, w, h, 0.035, "lamp" if lit else "glass")
    panel(0, 0, 0.15, 0.055, h, 0.07, "cedar")
    panel(0, 0.08 * h, 0.15, w, 0.053, 0.07, "cedar")
    panel(0, -h * 0.5 - 0.08, 0.12, w + 0.29, 0.087, 0.28, "oak")
    panel(0, h * 0.5 + 0.09, 0.09, w + 0.21, 0.075, 0.24, "oak")


def gable(x, y, z, w, d, h, m="roof"):
    # 从屋脊向两边分层铺瓦，压低屋檐，端部露出木梁。
    for s in [-1, 1]:
        face(
            [(x - w / 2, y, z + s * d / 2), (x + w / 2, y, z + s * d / 2), (x, y + h, z + s * d / 2)],
            "plaster",
        )
        beam((x, y, z + s * d / 2), (x, y + h, z + s * d / 2), 0.13, "timber")
        for sign in [-1, 1]:
            beam((x + sign * w / 2, y, z + s * d / 2), (x, y + h, z + s * d / 2), 0.13, "cedar")
    for s in [-1, 1]:
        steps = max(4, int(h / 0.225))

        def roofpt(t):
            return (x + s * (w * 0.5 + 0.32) * t, y + h + 0.1 - (h + 0.19) * t + 0.13 * t * t, z)

        for i in range(steps):
            a = roofpt(i / steps)
            b = roofpt((i + 1.12) / steps)
            beam(a, b, 0.115, m if i % 3 else ("tile" if m == "roof" else "jade"), d + 0.65)
            for j in [-1, 1]:
                beam(
                    add(a, (0, 0, j * (d / 2 + 0.325))),
                    add(b, (0, 0, j * (d / 2 + 0.325))),
                    0.135,
                    "wine" if m == "roof" else "deep",
                )
        q = roofpt(1)
        box(q, (0.15, 0.17, d + 0.9), "cedar")
    tube(
        (x, y + h + 0.16, z - d / 2 - 0.49),
        (x, y + h + 0.16, z + d / 2 + 0.49),
        0.113,
        "ridge" if m == "roof" else "brass",
    )


def house(x, y, z, w, d, h, rh, roof="roof"):
    box((x, y + h / 2, z), (w, h, d), "plaster")
    for dy in [0, h]:
        box((x, y + dy, z), (w + 0.22, 0.17, d + 0.22), "timber")
    for s in [-1, 1]:
        for t in [-1, 1]:
            box((x + s * w / 2, y + h / 2, z + t * d / 2), (0.19, h, 0.19), "cedar")
        for j in range(int(d / 1.24)):
            window(
                x + s * w / 2,
                y + h * 0.55,
                z - d / 2 + (j + 0.5) * d / int(d / 1.24),
                0.48,
                0.78,
                s,
                j % 2 == 0,
            )
    for j in range(int(w / 1.14)):
        window(
            x - w / 2 + (j + 0.5) * w / int(w / 1.14),
            y + h * 0.54,
            z + d / 2,
            0.56,
            0.82,
            lit=j % 3 != 0,
        )
    gable(x, y + h, z, w, d, rh, roof)


def rail(a, b):
    d = sub(b, a)
    n = max(1, round(sqrt(sum(x * x for x in d)) / 0.59))
    for k in range(n + 1):
        p = add(a, mul(d, k / n))
        beam(p, add(p, (0, 0.75, 0)), 0.057, "timber")
    for h in [0.29, 0.72]:
        beam(add(a, (0, h, 0)), add(b, (0, h, 0)), 0.065, "oak")


def turret(x, y, z, r, h, cap, color):
    cyl(x, y, z, r, h, "ivory", 16)
    for a in [0, 0.16, h - 0.15, h]:
        cyl(x, y + a, z, r + 0.09, 0.09, "cedar")
    for j in range(12):
        u = (cos(pi * j / 6), 0, sin(pi * j / 6))
        v = cross(Y, u)
        p = add((x, y + h * 0.51, z), mul(u, r * 0.99))
        box(p, (r * 0.32, h * 0.45, 0.07), "timber", v, Y, u)
        box(add(p, mul(u, 0.05)), (r * 0.21, h * 0.34, 0.08), "lamp" if j % 3 else "glass", v, Y, u)
    for k in range(7):

        def width(t):
            return 0.052 + (r * 1.28) * (1 - t) ** 1.48

        cyl(
            x,
            y + h + k * cap / 7,
            z,
            width(k / 7),
            cap / 7 + 0.025,
            color if k % 3 != 1 else ("tile" if color == "roof" else "jade"),
            20,
            width((k + 1) / 7) - 0.035,
        )
    cyl(x, y + h + cap - 0.04, z, 0.043, 0.52, "brass", 8)
    ball((x, y + h + cap + 0.47, z), (0.11, 0.13, 0.11), "gold")


# 每条腿按脚掌、小腿和大腿拆分，关节坐标与 gait.hpp 中的静止姿态一致。
for s, side in [(-1, "L"), (1, "R")]:
    for t, end in [(-1, "B"), (1, "F")]:
        leg = end + side
        a = (s * 2.7, 3.95, t * 1.65)
        b = (s * 4.47, 2.4, t * 2.52)
        c = (s * 4.04, 0.58, t * 2.85)
        group(leg + "_foot")
        x, y, z = c
        cyl(x, 0, z, 1.08, 0.255, "ink", 12, 0.98)
        cyl(x, 0.255, z, 0.98, 0.29, "rust", 12, 0.72)
        cyl(x, 0.54, z, 0.74, 0.14, "brass", 12)
        for j in [-1, 0, 1]:
            box((x + j * 0.52, 0.14, z + t * 0.81), (0.4, 0.28, 0.72), "slate")
        # 踝部转轴藏在脚掌的铜环内，两侧露出轴盖。
        for r, length, material in [(0.34, 0.60, "ink"), (0.24, 0.65, "copper"), (0.12, 0.68, "gold")]:
            disk(x, y, z - length, r, length * 2, material, 12)
        for part, A, B in [("_lower", b, c), ("_upper", a, b)]:
            group(leg + part)
            tube(A, B, 0.46, "iron", 10, 0.32)
            for k in [0.17, 0.8]:
                tube(add(A, mul(sub(B, A), k)), add(A, mul(sub(B, A), k + 0.09)), 0.49, "brass", 10)
            for d in [-0.4, 0.4]:
                D = (0, 0, d)
                tube(add(A, D), add(B, D), 0.093, "ice", 8)
                tube(add(A, D), add(add(A, D), mul(sub(B, A), 0.57)), 0.15, "copper", 8)
        # 膝盖轴套和大腿一起转动。
        x, y, z = b
        for rad, l, m in [
            (0.69, 0.55, "ink"),
            (0.56, 0.61, "copper"),
            (0.42, 0.65, "brass"),
            (0.27, 0.69, "iron"),
            (0.13, 0.72, "gold"),
        ]:
            disk(x, y, z - l, rad, l * 2, m, 12)
group("keep")
ball((0, 3.98, 0), (4.65, 1.97, 3.24), "deep", 28, 12)
for a in range(16):
    u = (cos(a * pi / 8), 0, sin(a * pi / 8))
    path(
        [
            (u[0] * f * 4.68, y, u[2] * f * 3.26)
            for f, y in [(0.52, 2.29), (0.8, 2.74), (0.97, 3.45), (1, 4.12)]
        ],
        0.065,
        "copper",
    )
for h, w, d, m in [
    (3.81, 9.5, 6.14, "ink"),
    (4.03, 10.15, 6.65, "cedar"),
    (4.21, 10.38, 6.83, "brass"),
    (4.32, 10.32, 6.82, "oak"),
]:
    box((0, h, 0), (w, 0.19, d), m)
for i in range(-9, 10):
    box((i * 0.545, 4.435, 0), (0.525, 0.055, 6.85), "plank" if i % 3 else "oak")
for s in [-1, 1]:
    rail((-5.08, 4.46, s * 3.34), (5.08, 4.46, s * 3.34))
    rail((s * 5.08, 4.46, -3.34), (s * 5.08, 4.46, 3.34))
    for j in range(-2, 3):
        beam((s * 3.43, 3.06, j * 1.23), (s * 4.95, 4.14, j * 1.23), 0.175, "timber")
for x in [-3.6, -2.95, -2.3, -1.65, -1, 1, 1.65, 2.3, 2.95, 3.6]:
    box((x, 3.98, 3.37), (0.28, 0.2, 0.13), "gold")
# 多层住屋和错开的屋脊
house(-0.31, 4.48, -0.24, 6.4, 4.10, 2.67, 1.55)
house(-0.63, 7.32, -0.65, 3.42, 3.11, 2.36, 1.67, "teal")
house(-1.12, 4.49, 2.21, 2.96, 1.63, 2.26, 1.63)
house(2.52, 4.48, -1.11, 3.05, 3.28, 1.89, 1.26, "teal")
turret(-3.61, 4.45, 0.88, 1.2, 3.64, 2.83, "teal")
turret(-1.91, 8.6, -1.42, 0.81, 2.83, 2.24, "roof")
turret(2.52, 4.5, 1.39, 1.37, 3.91, 2.04, "roof")
turret(3.68, 4.48, -1.75, 0.83, 2.31, 1.53, "teal")
# 带黄铜钟框的山墙
for r, d, m in [
    (0.685, 0.13, "wine"),
    (0.59, 0.17, "gold"),
    (0.51, 0.21, "ink"),
    (0.444, 0.24, "ivory"),
]:
    disk(-1.12, 7.08, 3.11, r, d, m)
for j in range(12):
    a = j * pi / 6
    v = (sin(a), cos(a), 0)
    p = (-1.12, 7.08, 3.365)
    beam(add(p, mul(v, 0.32)), add(p, mul(v, 0.407)), 0.038, "cedar")
for q in [(-0.9, 7.31, 3.39), (-1.34, 7.18, 3.39)]:
    beam((-1.12, 7.08, 3.39), q, 0.047, "ink")
disk(-1.12, 7.08, 3.4, 0.053, 0.04, "brass")
# 背面的检修廊和通风口
for j, x in enumerate([-2.84, -1.52, -0.21, 0.68]):
    window(x, 5.67, -2.32, 0.55, 1.1, lit=j != 1, rear=True)
for x in [1.83, 3.19]:
    window(x, 5.46, -2.76, 0.65, 0.88, rear=True)
for x in [-1.72, -0.59, 0.49]:
    window(x, 8.61, -2.25, 0.56, 0.81, rear=True)
for x, y, z in [(-0.63, 10.16, -2.59), (-0.63, 10.16, 1.255), (2.52, 6.86, -3.14)]:
    for r, d, m in [(0.36, 0.11, "timber"), (0.285, 0.15, "brass"), (0.213, 0.197, "deep")]:
        disk(x, y, z - d * 0.5, r, d, m)
    for j in [-1, 0, 1]:
        box((x, y + j * 0.105, z), (0.39, 0.032, 0.221), "gold")
box((-0.64, 7.39, -2.79), (4.25, 0.18, 1.28), "cedar")
rail((-2.73, 7.46, -3.41), (1.43, 7.46, -3.41))
for x in [-2.54, 0.61]:
    beam((x, 6.47, -2.31), (x, 7.38, -3.28), 0.15, "oak")
    box((x, 5.78, -2.36), (0.078, 2.47, 0.08), "timber")
ladder(-2.57, 4.45, -3.54, 3.76)
for j in range(3):
    y = 2.83 + j * 0.34
    path(
        [(-3.5, y + 0.6, -2.27), (-2.47, y, -3.21), (2.28, y, -3.21), (3.49, y + 0.5, -2.27)],
        0.12,
        "copper",
    )
    for x in [-1.25, 0.25, 1.4]:
        tube((x, y, -3.21), (x + 0.14, y, -3.21), 0.15, "brass", 10)
# 门、雨篷、吊灯
box((-0.66, 8.21, 0.98), (0.88, 1.72, 0.20), "timber")
box((-0.66, 8.2, 1.1), (0.69, 1.57, 0.08), "teal")
window(-0.66, 8.49, 1.17, 0.43, 0.51)
box((-0.6, 7.45, 1.44), (3.96, 0.2, 1.18), "oak")
rail((-2.5, 7.55, 1.97), (1.28, 7.55, 1.97))
for x in [-2.42, 0.99]:
    beam((x, 6.85, 1.04), (x, 7.44, 1.92), 0.16, "timber")
    lamp = (x, 7.88, 2.01)
    ball(lamp, (0.16, 0.24, 0.16), "lamp")
    for o in [-0.23, 0.21]:
        cyl(x, 7.88 + o, 2.01, 0.155, 0.058, "ink", 8)
ladder(-4.84, 2.04, 3.52, 3.2)
# 锅炉、排气管和外露传动轮
for i in range(3):
    x = -4.49 + 0.39 * i
    path(
        [
            (x, 4.45, -1.6),
            (x, 6.4 + i * 0.49, -1.6),
            (x + 0.16, 6.6 + i * 0.49, -1.6),
            (-2.62, 6.6 + i * 0.49, -1.6),
        ],
        0.153,
        "copper",
    )
    for y in [4.87, 5.87]:
        cyl(x, y, -1.6, 0.184, 0.112, "brass")
for i in range(4):
    z = -1.73 + i * 0.76
    path(
        [
            (3.45, 3, z),
            (4.92, 3.46, z),
            (5.35, 3.95, z),
            (5.35, 5.15 + 0.19 * i, z),
            (4.98, 5.55 + 0.19 * i, z),
            (3.65, 5.55 + 0.19 * i, z),
        ],
        0.14,
        "copper",
    )
    for y in [4.07, 4.94]:
        cyl(5.35, y, z, 0.19, 0.105, "gold")
for i, (x, z, top, r) in enumerate(
    [(1.23, -1.43, 12.63, 0.55), (2.4, -1.78, 11.32, 0.41), (3.35, -1.55, 9.48, 0.3)]
):
    cyl(x, 6.38, z, r * 1.32, top - 6.38, "iron", 16, r * 0.88)
    for y in [top - 0.28, top - 1.27, top - 2.34, top - 3.23]:
        cyl(x, y, z, r * 1.13, 0.16, "brass" if y < top - 0.4 else "ink")
    cyl(x, top - 0.32, z, r, 0.33, "copper", 16, r * 1.23)
    cyl(x, top, z, r * 1.24, 0.125, "brass")
    cyl(x, top + 0.126, z, r * 0.96, 0.013, "ink")
    for k in [-1, 1]:
        cyl(x + r * k * 0.7, 7.7, z + r * 0.73, 0.055, top - 8.02, "copper", 8)
# 屋顶旗杆及下垂的装饰彩旗
cyl(-0.63, 11.22, 0.13, 0.049, 2.17, "timber", 8)
ball((-0.63, 13.4, 0.13), (0.098, 0.098, 0.098), "gold")
for a, b in [
    ((-3.61, 11.1, 0.88), (-5.06, 5.54, 3.3)),
    ((-0.63, 12.9, 0.13), (2.52, 10.76, 1.39)),
    ((2.52, 10.63, 1.39), (5.06, 5.59, 3.31)),
]:

    def point(t):
        return add(add(a, mul(sub(b, a), t)), (0, -0.62 * sin(t * pi), 0))

    for i in range(12):
        p = point(i / 12)
        q = point((i + 1) / 12)
        tube(p, q, 0.016, "ink", 5)
        if i % 2 == 0:
            face([p, q, add(point((i + 0.5) / 12), (0.07, -0.41, 0.13))], ["red", "gold", "jade"][i % 3])
for x in [-3.97, -3.15, 3.55, 4.36]:
    box((x, 4.77, 3.13), (0.73, 0.39, 0.37), "cedar")
    for dx in [-0.25, 0, 0.25]:
        ball((x + dx, 5.05, 3.15), (0.19, 0.18, 0.17), "leaf", 7, 4)
        ball((x + dx, 5.18, 3.24), (0.095, 0.077, 0.089), "red" if x * dx > 0 else "cream", 7, 4)
for s in [-1, 1]:
    cyl(5.06 * s, 4.49, 3.31, 0.054, 1.23, "brass")
    ball((5.06 * s, 5.68, 3.31), (0.165, 0.26, 0.165), "lamp")
# 风车和齿轮各自以 OBJ 对象分组，绕轴心旋转。
disk(2.52, 7.65, 2.38, 0.36, 1.35, "timber")
group("windmill")
pivot = (2.52, 7.65, 3.75)
for j in range(4):
    a = pi * 0.18 + j * pi / 2
    u = (cos(a), sin(a), 0)
    v = (-sin(a), cos(a), 0)

    def sail(r, d, z=0):
        return add(pivot, add(add(mul(u, r), mul(v, d)), (0, 0, z)))

    beam(sail(0.14, 0), sail(2.86, 0), 0.108, "timber")
    for k in range(8):
        f = 0.64 + k * 0.265
        g = f + 0.247
        w = 0.20 + f * 0.194
        face(
            [sail(f, 0.048), sail(g, 0.048), sail(g, w + 0.05), sail(f, w)], "cream" if k != 6 else "red"
        )
        beam(sail(f, 0.02, 0.018), sail(f, w, 0.018), 0.038, "oak")
    beam(sail(0.62, 0.31), sail(2.78, 0.735), 0.051, "cedar")
for r, d, m in [
    (0.405, 0.14, "ink"),
    (0.322, 0.21, "brass"),
    (0.216, 0.29, "rust"),
    (0.112, 0.34, "gold"),
]:
    disk(*pivot, r, d, m)
for name, x, y, z, r, n in [
    ("flywheel", 0.21, 3.25, 3.43, 1.04, 16),
    ("pinion", 1.84, 3.41, 3.47, 0.564, 9),
]:
    group(name)
    disk(x, y, z - 0.24, r * 0.88, 0.18, "ink")
    for i in range(n):
        a = 2 * pi * i / n
        u = (cos(a), sin(a), 0)
        v = (-sin(a), cos(a), 0)
        point = lambda a, b, t: (x + r * a * cos(b), y + r * a * sin(b), z + t)
        q = a + pi * 2 / n
        for t in [0, 0.15]:
            face([point(0.68, a, t), point(0.91, a, t), point(0.91, q, t), point(0.68, q, t)], "brass")
        for f in [0.68, 0.91]:
            face([point(f, a, 0), point(f, a, 0.15), point(f, q, 0.15), point(f, q, 0)], "copper")
        box(point(0.948, a, 0.079), (0.26 * r, 0.19, 0.17), "brass", u, v, Z)
        if i % 2 == 0:
            beam(point(0.12, a, 0.056), point(0.733, a, 0.056), r * 0.118, "copper")
    for rad, d, m in [(0.32, 0.184, "copper"), (0.23, 0.235, "gold"), (0.13, 0.276, "iron")]:
        disk(x, y, z, r * rad, d, m)
group("banner")
for i in range(18):

    def flag(t, b):
        return (-0.63 + 2.12 * t, 13.27 - 0.13 * t - b * (0.59 - 0.22 * t), 0.13 + 0.06 * sin(t * 9))

    a = i / 18
    b = (i + 1) / 18
    face([flag(a, 0), flag(b, 0), flag(b, 1), flag(a, 1)], "gold" if i in [2, 15] else "red")
with (out / "keep.obj").open("w") as f:
    f.write("# 移动城堡 - Y up, metres\nmtllib keep.mtl\n")
    for p in vertices:
        f.write("v " + " ".join(f"{a:g}" for a in p) + "\n")
    f.write("\n".join(faces) + "\n")
with (out / "keep.mtl").open("w") as f:
    for name, h in palette.items():
        f.write(
            "newmtl "
            + name
            + "\nKd "
            + " ".join(f"{int(h[i:i+2],16)/255:.4f}" for i in [0, 2, 4])
            + "\n"
        )
        if name == "lamp":
            f.write("Ke 1.0 0.54 0.10\n")
print(len(vertices), "vertices,", sum(l.startswith("f ") for l in faces), "faces")
