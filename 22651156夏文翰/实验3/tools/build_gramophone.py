"""Generate original high-poly Vintage Brass-Horn Gramophone (OBJ/MTL + PBR textures).

Deterministic procedural generator (seed=2026). Requires Python 3, numpy, Pillow.
Run from anywhere: python tools/build_gramophone.py
"""

from __future__ import annotations

import math
from pathlib import Path
from typing import Callable, List, Sequence, Tuple

import numpy as np
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
ASSETS = ROOT / "assets"
TEX_DIR = ASSETS / "textures"

TAU = 2.0 * math.pi


# ---------------------------------------------------------------------------
# Procedural Texture Synthesis (deterministic, vectorized numpy + Pillow)
# ---------------------------------------------------------------------------

def _value_noise_2d(h: int, w: int, gy: int, gx: int, rng: np.random.Generator) -> np.ndarray:
    """Tileable 2D smooth value noise on a (gy, gx) lattice sampled to (h, w)."""
    grid = rng.random((gy, gx), dtype=np.float32)
    ys = np.linspace(0.0, gy, h, endpoint=False, dtype=np.float32)
    xs = np.linspace(0.0, gx, w, endpoint=False, dtype=np.float32)
    y0 = np.floor(ys).astype(np.int32) % gy
    x0 = np.floor(xs).astype(np.int32) % gx
    y1 = (y0 + 1) % gy
    x1 = (x0 + 1) % gx
    fy = ys - np.floor(ys)
    fx = xs - np.floor(xs)
    sy = fy * fy * (3.0 - 2.0 * fy)
    sx = fx * fx * (3.0 - 2.0 * fx)

    v00 = grid[np.ix_(y0, x0)]
    v10 = grid[np.ix_(y0, x1)]
    v01 = grid[np.ix_(y1, x0)]
    v11 = grid[np.ix_(y1, x1)]
    top = v00 * (1.0 - sx[None, :]) + v10 * sx[None, :]
    bot = v01 * (1.0 - sx[None, :]) + v11 * sx[None, :]
    return top * (1.0 - sy[:, None]) + bot * sy[:, None]


def _fbm_2d(h: int, w: int, base_y: int, base_x: int, octaves: int,
            rng: np.random.Generator, persistence: float = 0.5) -> np.ndarray:
    acc = np.zeros((h, w), dtype=np.float32)
    amp = 1.0
    norm = 0.0
    for i in range(octaves):
        fy = min(h, base_y * (1 << i))
        fx = min(w, base_x * (1 << i))
        acc += amp * _value_noise_2d(h, w, fy, fx, rng)
        norm += amp
        amp *= persistence
    return acc / max(norm, 1e-6)


def _height_to_normal(height: np.ndarray, strength: float, tileable: bool = True) -> np.ndarray:
    """Convert scalar height map [0..1] to OpenGL tangent-space RGB normal map."""
    if tileable:
        dx = (np.roll(height, -1, axis=1) - np.roll(height, 1, axis=1)) * 0.5
        dy = (np.roll(height, -1, axis=0) - np.roll(height, 1, axis=0)) * 0.5
    else:
        dx = np.gradient(height, axis=1)
        dy = np.gradient(height, axis=0)
    # Image row 0 is top (+V in flipped GL load), so dH/dV = -dy.
    nx = -dx * strength
    ny = dy * strength
    nz = np.ones_like(height, dtype=np.float32)
    inv_len = 1.0 / np.sqrt(nx * nx + ny * ny + nz * nz + 1e-12)
    nx *= inv_len
    ny *= inv_len
    nz *= inv_len
    rgb = np.stack([nx * 0.5 + 0.5, ny * 0.5 + 0.5, nz * 0.5 + 0.5], axis=-1)
    return np.clip(rgb * 255.0 + 0.5, 0, 255).astype(np.uint8)


def _load_font(size: int, bold: bool = False, italic: bool = False) -> ImageFont.FreeTypeFont:
    candidates = []
    if bold and italic:
        candidates = ["georgiaz.ttf", "timesbi.ttf", "constanz.ttf", "arialbi.ttf"]
    elif bold:
        candidates = ["georgiab.ttf", "timesbd.ttf", "constanb.ttf", "arialbd.ttf"]
    elif italic:
        candidates = ["georgiai.ttf", "timesi.ttf", "constani.ttf", "ariali.ttf"]
    else:
        candidates = ["georgia.ttf", "times.ttf", "constan.ttf", "arial.ttf"]
    font_dirs = [Path("C:/Windows/Fonts"), Path("/usr/share/fonts/truetype/dejavu")]
    for d in font_dirs:
        for name in candidates:
            p = d / name
            if p.is_file():
                return ImageFont.truetype(str(p), size=size)
    return ImageFont.load_default()


def generate_textures() -> None:
    TEX_DIR.mkdir(parents=True, exist_ok=True)
    rng = np.random.default_rng(2026)

    # 1. Walnut wood (1024x1024): warm dark antique walnut with warped growth rings & pores
    n = 1024
    yy, xx = np.mgrid[0:n, 0:n].astype(np.float32) / n
    warp = _fbm_2d(n, n, 4, 8, 5, rng, 0.55)
    fine = _fbm_2d(n, n, 12, 96, 4, rng, 0.52)
    pores = _value_noise_2d(n, n, 64, 512, rng)
    pore_mask = np.clip((pores - 0.72) / 0.28, 0.0, 1.0) ** 1.8

    ring_phase = (xx * 9.0 + warp * 3.1 + 0.35 * np.sin(yy * TAU * 2.0 + warp * 4.0)) * TAU
    rings = 0.5 + 0.5 * np.sin(ring_phase)
    rings = rings ** 0.72
    medullary = 0.5 + 0.5 * np.sin((yy * 18.0 + fine * 2.0) * TAU)

    # Rich antique French-polished walnut palette (sRGB)
    dark = np.array([0.145, 0.072, 0.036], dtype=np.float32)
    mid = np.array([0.315, 0.168, 0.082], dtype=np.float32)
    light = np.array([0.455, 0.258, 0.130], dtype=np.float32)

    t_col = np.clip(rings * 0.72 + fine * 0.28, 0.0, 1.0)
    w_rgb = np.where(
        t_col[..., None] < 0.55,
        dark + (mid - dark) * (t_col[..., None] / 0.55),
        mid + (light - mid) * ((t_col[..., None] - 0.55) / 0.45),
    )
    w_rgb *= (0.93 + 0.07 * medullary[..., None])
    w_rgb *= (1.0 - 0.42 * pore_mask[..., None])
    Image.fromarray(np.clip(w_rgb * 255.0 + 0.5, 0, 255).astype(np.uint8), "RGB").save(
        TEX_DIR / "walnut_albedo.jpg", quality=92, subsampling=0
    )

    w_height = np.clip(0.55 * rings + 0.25 * fine - 0.65 * pore_mask, 0.0, 1.0)
    Image.fromarray(_height_to_normal(w_height, strength=1.65, tileable=True), "RGB").save(
        TEX_DIR / "walnut_normal.png", optimize=True
    )

    w_rough = np.clip(0.32 + 0.14 * (1.0 - rings) + 0.22 * pore_mask + 0.06 * fine, 0.26, 0.74)
    Image.fromarray(np.clip(w_rough * 255.0 + 0.5, 0, 255).astype(np.uint8), "L").save(
        TEX_DIR / "walnut_roughness.jpg", quality=92
    )

    # 2. Spun / Brushed Antique Brass (1024x1024) — fine silky radial lathe brushing
    brushed = _fbm_2d(n, n, 384, 16, 4, rng, 0.50)
    micro_brush = _value_noise_2d(n, n, 512, 32, rng)
    patina = _fbm_2d(n, n, 6, 6, 5, rng, 0.55)
    patina_spots = np.clip((patina - 0.56) / 0.44, 0.0, 1.0) ** 1.6

    bright_brass = np.array([0.88, 0.72, 0.36], dtype=np.float32)
    warm_brass = np.array([0.72, 0.55, 0.24], dtype=np.float32)
    aged_brass = np.array([0.45, 0.33, 0.15], dtype=np.float32)

    b_rgb = warm_brass + (bright_brass - warm_brass) * (0.50 + 0.34 * brushed + 0.16 * micro_brush)[..., None]
    b_rgb = b_rgb * (1.0 - 0.34 * patina_spots[..., None]) + aged_brass * (0.34 * patina_spots[..., None])
    Image.fromarray(np.clip(b_rgb * 255.0 + 0.5, 0, 255).astype(np.uint8), "RGB").save(
        TEX_DIR / "brass_albedo.jpg", quality=92, subsampling=0
    )

    b_height = np.clip(0.45 * brushed + 0.35 * micro_brush + 0.20 * patina, 0.0, 1.0)
    Image.fromarray(_height_to_normal(b_height, strength=0.78, tileable=True), "RGB").save(
        TEX_DIR / "brass_normal.png", optimize=True
    )

    b_rough = np.clip(0.22 + 0.10 * (1.0 - brushed) + 0.22 * patina_spots + 0.05 * micro_brush, 0.17, 0.56)
    Image.fromarray(np.clip(b_rough * 255.0 + 0.5, 0, 255).astype(np.uint8), "L").save(
        TEX_DIR / "brass_roughness.jpg", quality=92
    )

    # 3. Vinyl 78 RPM Record + Vintage Printed Center Label (albedo 2048 PNG, normal 1024 PNG, rough 1024 JPG)
    va = 2048
    cy, cx = np.mgrid[0:va, 0:va].astype(np.float32)
    ux = (cx + 0.5) / va - 0.5
    uy = (cy + 0.5) / va - 0.5
    rad = np.sqrt(ux * ux + uy * uy) * 2.0  # 0 at center, 1.0 at record edge
    ang = np.arctan2(uy, ux)

    # Grooves between r = 0.39 and r = 0.96, plus lead-out spiral & rim sheen
    groove_zone = ((rad >= 0.385) & (rad <= 0.965)).astype(np.float32)
    groove_wave = 0.5 + 0.5 * np.sin(rad * 680.0 + 0.45 * np.sin(ang * 3.0 + rad * 40.0))
    band_mod = 0.84 + 0.16 * np.sin(rad * 42.0) * np.cos(rad * 17.0)
    aniso_sheen = 0.035 * (np.cos(2.0 * (ang - 0.65)) ** 4) * groove_zone

    v_rgb = np.zeros((va, va, 3), dtype=np.float32)
    base_vinyl = (0.042 + 0.022 * groove_wave * band_mod * groove_zone + aniso_sheen)
    v_rgb[..., 0] = base_vinyl * 0.98
    v_rgb[..., 1] = base_vinyl * 0.99
    v_rgb[..., 2] = base_vinyl * 1.06

    # Glossy dead-wax run-out ring (0.335 .. 0.385)
    dead_wax = (rad >= 0.332) & (rad < 0.385)
    v_rgb[dead_wax] = np.array([0.030, 0.031, 0.036], dtype=np.float32)

    # Center crimson & antique-gold paper label (r <= 0.332)
    paper_noise = _fbm_2d(va, va, 16, 16, 4, rng, 0.55)
    label_mask = rad <= 0.332
    label_crimson = np.array([0.49, 0.095, 0.085], dtype=np.float32)
    label_edge = np.array([0.33, 0.055, 0.052], dtype=np.float32)
    lr = np.clip(rad / 0.332, 0.0, 1.0)
    lcol = label_crimson * (1.0 - 0.38 * (lr ** 2.2))[..., None] + label_edge * (0.38 * (lr ** 2.2))[..., None]
    lcol *= (0.93 + 0.14 * paper_noise[..., None])
    v_rgb[label_mask] = lcol[label_mask]

    # Spindle hole dark border (r < 0.038)
    v_rgb[rad < 0.038] = np.array([0.08, 0.07, 0.06], dtype=np.float32)

    vinyl_img = Image.fromarray(np.clip(v_rgb * 255.0 + 0.5, 0, 255).astype(np.uint8), "RGB")
    draw = ImageDraw.Draw(vinyl_img)
    gold = (224, 186, 102)
    gold_soft = (196, 156, 82)
    cream = (242, 224, 178)
    c = va // 2
    # Concentric vintage label rings
    for r_frac, w_px, col in [
        (0.326, 6, gold),
        (0.312, 3, gold_soft),
        (0.285, 2, gold_soft),
        (0.115, 3, gold),
        (0.052, 3, gold_soft),
    ]:
        rr = int(r_frac * c)
        draw.ellipse((c - rr, c - rr, c + rr, c + rr), outline=col, width=w_px)

    # Radial decorative ticks around inner gold border
    for k in range(36):
        th = k * TAU / 36.0
        r0, r1 = int(0.288 * c), int(0.308 * c)
        draw.line(
            (c + r0 * math.cos(th), c + r0 * math.sin(th),
             c + r1 * math.cos(th), c + r1 * math.sin(th)),
            fill=gold_soft, width=2
        )

    # Crisp serif typography on the vintage center label
    f_title = _load_font(44, bold=True)
    f_sub = _load_font(28, italic=True)
    f_small = _load_font(24, bold=True)
    f_tiny = _load_font(20, bold=False)

    def draw_centered(y_off: int, text: str, font: ImageFont.FreeTypeFont, fill: Tuple[int, int, int]) -> None:
        bbox = draw.textbbox((0, 0), text, font=font)
        tw = bbox[2] - bbox[0]
        th = bbox[3] - bbox[1]
        draw.text((c - tw * 0.5, c + y_off - th * 0.5), text, font=font, fill=fill)

    draw_centered(-215, "VICTORIAN", f_title, cream)
    draw_centered(-162, "GRAMOPHONE CO.", f_small, gold)
    draw_centered(-124, "Acoustic Master Series", f_sub, cream)
    draw_centered(146, "NOCTURNE IN E-FLAT", f_small, cream)
    draw_centered(186, "78 RPM  ·  NO. 1906", f_small, gold)
    draw_centered(222, "ZJU STUDIO PRESSING", f_tiny, gold_soft)
    # Left & right side marks
    draw.text((c - 220, c - 14), "SIDE A", font=f_tiny, fill=gold)
    draw.text((c + 148, c - 14), "HI-FI", font=f_tiny, fill=gold)

    vinyl_img.save(TEX_DIR / "vinyl_albedo.png", optimize=True)

    # Vinyl normal map (1024x1024 lossless PNG) + roughness map (1024x1024 Q92 JPG)
    vn = 1024
    vy, vx = np.mgrid[0:vn, 0:vn].astype(np.float32)
    vux = (vx + 0.5) / vn - 0.5
    vuy = (vy + 0.5) / vn - 0.5
    vrad = np.sqrt(vux * vux + vuy * vuy) * 2.0
    v_gz = np.clip((vrad - 0.382) / 0.015, 0.0, 1.0) * np.clip((0.972 - vrad) / 0.015, 0.0, 1.0)
    # High-density concentric grooves creating unmistakable radial specular reflections
    grooves_h = 0.5 + 0.5 * np.sin(vrad * 480.0) * (0.72 + 0.28 * np.sin(vrad * 53.0))
    v_height = 0.5 + (grooves_h - 0.5) * v_gz
    Image.fromarray(_height_to_normal(v_height, strength=5.0, tileable=False), "RGB").save(
        TEX_DIR / "vinyl_normal.png", optimize=True
    )

    v_paper_n = _fbm_2d(vn, vn, 16, 16, 3, rng, 0.5)
    v_rough = np.full((vn, vn), 0.14, dtype=np.float32)
    v_rough = np.where((vrad >= 0.385) & (vrad <= 0.965), 0.18 + 0.09 * (1.0 - grooves_h), v_rough)
    v_rough = np.where(vrad <= 0.332, 0.78 + 0.10 * v_paper_n, v_rough)
    Image.fromarray(np.clip(v_rough * 255.0 + 0.5, 0, 255).astype(np.uint8), "L").save(
        TEX_DIR / "vinyl_roughness.jpg", quality=92
    )

    # 4. Deep Forest Green Velvet Mat (512x512)
    vn5 = 512
    vel_macro = _fbm_2d(vn5, vn5, 8, 8, 4, rng, 0.55)
    vel_micro = _value_noise_2d(vn5, vn5, 256, 256, rng)
    vel_base = np.array([0.055, 0.215, 0.132], dtype=np.float32)
    vel_hi = np.array([0.095, 0.315, 0.195], dtype=np.float32)
    vel_rgb = vel_base + (vel_hi - vel_base) * np.clip(0.55 * vel_macro + 0.45 * vel_micro, 0.0, 1.0)[..., None]
    Image.fromarray(np.clip(vel_rgb * 255.0 + 0.5, 0, 255).astype(np.uint8), "RGB").save(
        TEX_DIR / "velvet_albedo.jpg", quality=92, subsampling=0
    )
    vel_h = 0.35 * vel_macro + 0.65 * vel_micro
    Image.fromarray(_height_to_normal(vel_h, strength=3.4, tileable=True), "RGB").save(
        TEX_DIR / "velvet_normal.png", optimize=True
    )

    # 5. Engraved Brass Front Nameplate (1024x512 lossless PNG)
    pw, ph = 1024, 512
    p_brush = _fbm_2d(ph, pw, 128, 8, 4, rng, 0.55)
    p_patina = _fbm_2d(ph, pw, 6, 12, 4, rng, 0.55)
    # Dark etched antique bronze background with bright brass border & engraved letters
    p_bg = np.zeros((ph, pw, 3), dtype=np.float32)
    p_bg[..., 0] = 0.14 + 0.06 * p_brush + 0.04 * p_patina
    p_bg[..., 1] = 0.105 + 0.045 * p_brush + 0.03 * p_patina
    p_bg[..., 2] = 0.055 + 0.025 * p_brush
    plaque = Image.fromarray(np.clip(p_bg * 255.0 + 0.5, 0, 255).astype(np.uint8), "RGB")
    pd = ImageDraw.Draw(plaque)

    brass_hi = (228, 190, 108)
    brass_mid = (190, 150, 78)
    # Outer brass frame & ornate double border
    pd.rectangle((0, 0, pw - 1, ph - 1), outline=brass_hi, width=22)
    pd.rectangle((34, 34, pw - 35, ph - 35), outline=brass_hi, width=6)
    pd.rectangle((50, 50, pw - 51, ph - 51), outline=brass_mid, width=3)
    # Corner rosettes
    for rx in (84, pw - 84):
        for ry in (84, ph - 84):
            pd.ellipse((rx - 18, ry - 18, rx + 18, ry + 18), outline=brass_hi, width=4)
            pd.ellipse((rx - 7, ry - 7, rx + 7, ry + 7), fill=brass_hi)

    pf_big = _load_font(68, bold=True)
    pf_mid = _load_font(40, italic=True)
    pf_sm = _load_font(32, bold=True)

    def p_center(y_pos: int, txt: str, fnt: ImageFont.FreeTypeFont, col: Tuple[int, int, int]) -> None:
        bb = pd.textbbox((0, 0), txt, font=fnt)
        pd.text(((pw - (bb[2] - bb[0])) * 0.5, y_pos - (bb[3] - bb[1]) * 0.5), txt, font=fnt, fill=col)

    p_center(148, "VICTORIAN", pf_big, brass_hi)
    pd.line((185, 214, pw - 185, 214), fill=brass_mid, width=3)
    p_center(264, "Acoustic Gramophone", pf_mid, (240, 214, 148))
    p_center(342, "MODEL NO. 1906  ·  BRASS HORN", pf_sm, brass_hi)
    p_center(404, "PRECISION SOUND REPRODUCER", _load_font(24, bold=False), brass_mid)

    plaque.save(TEX_DIR / "plaque_albedo.png", optimize=True)


# ---------------------------------------------------------------------------
# Procedural Mesh Builder (analytic UVs, smooth/hard normals, quad-first OBJ)
# ---------------------------------------------------------------------------

class MeshBuilder:
    def __init__(self) -> None:
        self.positions: List[Tuple[float, float, float]] = []
        self.uvs: List[Tuple[float, float]] = []
        self.normals: List[Tuple[float, float, float]] = []
        # Records are tuples: ("o", name) | ("usemtl", name) | ("f", [(vi,ti,ni), ...])
        self.records: List[Tuple] = []
        self._cur_group: str = ""
        self._cur_mtl: str = ""

    def set_group(self, name: str) -> None:
        if name != self._cur_group:
            self._cur_group = name
            self.records.append(("o", name))

    def set_mtl(self, name: str) -> None:
        if name != self._cur_mtl:
            self._cur_mtl = name
            self.records.append(("usemtl", name))

    def add_v(self, x: float, y: float, z: float) -> int:
        self.positions.append((x, y, z))
        return len(self.positions)

    def add_vt(self, u: float, v: float) -> int:
        self.uvs.append((u, v))
        return len(self.uvs)

    def add_vn(self, nx: float, ny: float, nz: float) -> int:
        ln = math.sqrt(nx * nx + ny * ny + nz * nz)
        if ln > 1e-10:
            nx, ny, nz = nx / ln, ny / ln, nz / ln
        else:
            nx, ny, nz = 0.0, 1.0, 0.0
        self.normals.append((nx, ny, nz))
        return len(self.normals)

    def add_face(self, corners: Sequence[Tuple[int, int, int]]) -> None:
        self.records.append(("f", list(corners)))

    def add_quad_flat(
        self,
        p0: Tuple[float, float, float],
        p1: Tuple[float, float, float],
        p2: Tuple[float, float, float],
        p3: Tuple[float, float, float],
        uv0: Tuple[float, float] = (0.0, 0.0),
        uv1: Tuple[float, float] = (1.0, 0.0),
        uv2: Tuple[float, float] = (1.0, 1.0),
        uv3: Tuple[float, float] = (0.0, 1.0),
    ) -> None:
        e1 = (p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2])
        e2 = (p2[0] - p0[0], p2[1] - p0[1], p2[2] - p0[2])
        n = (
            e1[1] * e2[2] - e1[2] * e2[1],
            e1[2] * e2[0] - e1[0] * e2[2],
            e1[0] * e2[1] - e1[1] * e2[0],
        )
        ni = self.add_vn(*n)
        v0, v1, v2, v3 = self.add_v(*p0), self.add_v(*p1), self.add_v(*p2), self.add_v(*p3)
        t0, t1, t2, t3 = self.add_vt(*uv0), self.add_vt(*uv1), self.add_vt(*uv2), self.add_vt(*uv3)
        self.add_face([(v0, t0, ni), (v1, t1, ni), (v2, t2, ni), (v3, t3, ni)])

    def add_box(
        self,
        cx: float, cy: float, cz: float,
        sx: float, sy: float, sz: float,
        uv_scale: float = 0.05,
        bevel: float = 0.0,
    ) -> None:
        """Axis-aligned box (with optional simple beveled corners via subdivided faces)."""
        hx, hy, hz = sx * 0.5, sy * 0.5, sz * 0.5
        if bevel <= 1e-5:
            x0, x1 = cx - hx, cx + hx
            y0, y1 = cy - hy, cy + hy
            z0, z1 = cz - hz, cz + hz
            su, sv, sw = sx * uv_scale, sy * uv_scale, sz * uv_scale
            # +Z front
            self.add_quad_flat((x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1),
                               (0, 0), (su, 0), (su, sv), (0, sv))
            # -Z back
            self.add_quad_flat((x1, y0, z0), (x0, y0, z0), (x0, y1, z0), (x1, y1, z0),
                               (0, 0), (su, 0), (su, sv), (0, sv))
            # +X right
            self.add_quad_flat((x1, y0, z1), (x1, y0, z0), (x1, y1, z0), (x1, y1, z1),
                               (0, 0), (sw, 0), (sw, sv), (0, sv))
            # -X left
            self.add_quad_flat((x0, y0, z0), (x0, y0, z1), (x0, y1, z1), (x0, y1, z0),
                               (0, 0), (sw, 0), (sw, sv), (0, sv))
            # +Y top
            self.add_quad_flat((x0, y1, z1), (x1, y1, z1), (x1, y1, z0), (x0, y1, z0),
                               (0, 0), (su, 0), (su, sw), (0, sw))
            # -Y bottom
            self.add_quad_flat((x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1),
                               (0, 0), (su, 0), (su, sw), (0, sw))
            return

        # Beveled box as a 4-station mitered square sweep
        b = min(bevel, hx * 0.35, hy * 0.35, hz * 0.35)
        profile = [
            (cy - hy, hx - b, hz - b),
            (cy - hy + b, hx, hz),
            (cy + hy - b, hx, hz),
            (cy + hy, hx - b, hz - b),
        ]
        self.add_mitered_molding(cx, cz, profile, uv_scale=uv_scale, cap_bottom=True, cap_top=True)

    def add_mitered_molding(
        self,
        cx: float,
        cz: float,
        profile: Sequence[Tuple[float, float, float]],
        uv_scale: float = 0.05,
        cap_bottom: bool = True,
        cap_top: bool = True,
        corner_segs: int = 1,
    ) -> None:
        """Sweep a rectangular (optionally rounded-corner) molding profile along Y.

        profile: list of (y, half_x, half_z).
        """
        n_prof = len(profile)
        if n_prof < 2:
            return

        # Compute cumulative arc length along profile for V coordinate
        v_coords = [0.0]
        for i in range(1, n_prof):
            dy = profile[i][0] - profile[i - 1][0]
            dx = profile[i][1] - profile[i - 1][1]
            v_coords.append(v_coords[-1] + math.hypot(dy, dx) * uv_scale)

        if corner_segs <= 1:
            # Crisp 4-sided architectural mitered molding (separate face normals per side)
            sides = [
                # (sign_x0, sign_z0, sign_x1, sign_z1, side_u_axis)
                (-1, 1, 1, 1, 0),    # +Z front
                (1, 1, 1, -1, 1),    # +X right
                (1, -1, -1, -1, 0),  # -Z back
                (-1, -1, -1, 1, 1),  # -X left
            ]
            for sx0, sz0, sx1, sz1, u_axis in sides:
                for i in range(n_prof - 1):
                    y0, hx0, hz0 = profile[i]
                    y1, hx1, hz1 = profile[i + 1]
                    p0 = (cx + sx0 * hx0, y0, cz + sz0 * hz0)
                    p1 = (cx + sx1 * hx0, y0, cz + sz1 * hz0)
                    p2 = (cx + sx1 * hx1, y1, cz + sz1 * hz1)
                    p3 = (cx + sx0 * hx1, y1, cz + sz0 * hz1)
                    u_len = (2.0 * hx0 if u_axis == 0 else 2.0 * hz0) * uv_scale
                    self.add_quad_flat(
                        p0, p1, p2, p3,
                        (0.0, v_coords[i]), (u_len, v_coords[i]),
                        (u_len, v_coords[i + 1]), (0.0, v_coords[i + 1]),
                    )
        else:
            # Rounded-corner molding via loft
            rings_pts = []
            for y, hx, hz in profile:
                r = min(hx, hz) * 0.08
                pts = []
                corners = [
                    (cx + hx - r, cz + hz - r, 0.0),
                    (cx + hx - r, cz - hz + r, -0.5 * math.pi),
                    (cx - hx + r, cz - hz + r, -math.pi),
                    (cx - hx + r, cz + hz - r, -1.5 * math.pi),
                ]
                for ccx, ccz, a0 in corners:
                    for k in range(corner_segs + 1):
                        a = a0 - (k / corner_segs) * (0.5 * math.pi)
                        pts.append((ccx + r * math.cos(a), y, ccz + r * math.sin(a)))
                rings_pts.append(pts)
            self.add_loft(rings_pts, closed_u=True, u_scale=2.0, v_scale=1.0)

        if cap_bottom:
            y0, hx0, hz0 = profile[0]
            su, sw = 2.0 * hx0 * uv_scale, 2.0 * hz0 * uv_scale
            self.add_quad_flat(
                (cx - hx0, y0, cz - hz0), (cx + hx0, y0, cz - hz0),
                (cx + hx0, y0, cz + hz0), (cx - hx0, y0, cz + hz0),
                (0, 0), (su, 0), (su, sw), (0, sw),
            )
        if cap_top:
            y1, hx1, hz1 = profile[-1]
            su, sw = 2.0 * hx1 * uv_scale, 2.0 * hz1 * uv_scale
            self.add_quad_flat(
                (cx - hx1, y1, cz + hz1), (cx + hx1, y1, cz + hz1),
                (cx + hx1, y1, cz - hz1), (cx - hx1, y1, cz - hz1),
                (0, 0), (su, 0), (su, sw), (0, sw),
            )

    def add_loft(
        self,
        rings: Sequence[Sequence[Tuple[float, float, float]]],
        closed_u: bool = True,
        u_scale: float = 1.0,
        v_scale: float = 1.0,
        flip_normals: bool = False,
        uv_func: Callable[[int, int, Tuple[float, float, float]], Tuple[float, float]] | None = None,
    ) -> None:
        """Loft a smooth quad surface through M rings of N points each (CCW outward)."""
        m = len(rings)
        n = len(rings[0])
        if m < 2 or n < 3:
            return

        # Compute smooth vertex normals via central differences on the parametric grid
        pts = np.asarray(rings, dtype=np.float64)  # (m, n, 3)
        # Tangent along ring (u)
        if closed_u:
            du = np.roll(pts, -1, axis=1) - np.roll(pts, 1, axis=1)
        else:
            du = np.empty_like(pts)
            du[:, 1:-1] = pts[:, 2:] - pts[:, :-2]
            du[:, 0] = pts[:, 1] - pts[:, 0]
            du[:, -1] = pts[:, -1] - pts[:, -2]

        # Tangent along loft (v)
        dv = np.empty_like(pts)
        if m == 2:
            dv[0] = pts[1] - pts[0]
            dv[1] = pts[1] - pts[0]
        else:
            dv[1:-1] = pts[2:] - pts[:-2]
            dv[0] = pts[1] - pts[0]
            dv[-1] = pts[-1] - pts[-2]

        # Normal = du x dv (matches CCW quad p(j,i), p(j,i+1), p(j+1,i+1), p(j+1,i))
        nrm = np.cross(du, dv)
        if flip_normals:
            nrm = -nrm
        lens = np.linalg.norm(nrm, axis=-1, keepdims=True)
        safe = np.where(lens > 1e-10, lens, 1.0)
        nrm = nrm / safe

        # Cumulative V parameterization
        v_vals = np.linspace(0.0, v_scale, m)

        # Emit vertices, normals, and UVs (duplicate seam column when closed_u so UV wraps cleanly)
        cols = n + 1 if closed_u else n
        v_ids = [[0] * cols for _ in range(m)]
        n_ids = [[0] * cols for _ in range(m)]
        t_ids = [[0] * cols for _ in range(m)]

        for j in range(m):
            for i in range(n):
                p = (float(pts[j, i, 0]), float(pts[j, i, 1]), float(pts[j, i, 2]))
                nv = (float(nrm[j, i, 0]), float(nrm[j, i, 1]), float(nrm[j, i, 2]))
                v_ids[j][i] = self.add_v(*p)
                n_ids[j][i] = self.add_vn(*nv)
                if uv_func is not None:
                    uv = uv_func(j, i, p)
                else:
                    uv = ((i / n) * u_scale, float(v_vals[j]))
                t_ids[j][i] = self.add_vt(*uv)
            if closed_u:
                v_ids[j][n] = v_ids[j][0]
                n_ids[j][n] = n_ids[j][0]
                p0 = (float(pts[j, 0, 0]), float(pts[j, 0, 1]), float(pts[j, 0, 2]))
                if uv_func is not None:
                    uv = uv_func(j, n, p0)
                else:
                    uv = (u_scale, float(v_vals[j]))
                t_ids[j][n] = self.add_vt(*uv)

        u_quads = n if closed_u else (n - 1)
        for j in range(m - 1):
            for i in range(u_quads):
                c0 = (v_ids[j][i], t_ids[j][i], n_ids[j][i])
                c1 = (v_ids[j][i + 1], t_ids[j][i + 1], n_ids[j][i + 1])
                c2 = (v_ids[j + 1][i + 1], t_ids[j + 1][i + 1], n_ids[j + 1][i + 1])
                c3 = (v_ids[j + 1][i], t_ids[j + 1][i], n_ids[j + 1][i])
                if flip_normals:
                    self.add_face([c0, c3, c2, c1])
                else:
                    self.add_face([c0, c1, c2, c3])

    def add_lathe(
        self,
        cx: float, cy: float, cz: float,
        profile: Sequence[Tuple[float, float]],
        segs: int = 48,
        axis: str = "y",
        u_scale: float = 1.0,
        v_scale: float = 1.0,
        knurl_teeth: int = 0,
        knurl_amp: float = 0.0,
        cap_bottom: bool = False,
        cap_top: bool = False,
        planar_top_uv_radius: float = 0.0,
    ) -> None:
        """Revolve (radius, axial_offset) profile around local axis ('y', 'x', or 'z')."""
        rings = []
        for r, h in profile:
            ring = []
            for i in range(segs):
                # Going from +Z toward +X (clockwise from top -> outward normal when h increases!)
                # Wait: check (du x dv): if theta decreases around +Y:
                # p(theta) = (r*sin(theta), h, r*cos(theta))
                # dp/dtheta = (r*cos, 0, -r*sin), dp/dh = (0, 1, 0)
                # du x dv = (r*sin, 0, r*cos) = OUTWARD! Perfect!
                th = i * TAU / segs
                rr = r + (knurl_amp * math.cos(knurl_teeth * th) if knurl_teeth > 0 and r > 1e-4 else 0.0)
                s, c = math.sin(th), math.cos(th)
                if axis == "y":
                    ring.append((cx + rr * s, cy + h, cz + rr * c))
                elif axis == "x":
                    # Rotate around +X: axial=+X, radial in (Y,Z):
                    # p = (cx + h, cy + rr*c, cz + rr*s); du=(0,-s,c), dv=(1,0,0), du x dv=(0, c, s) = OUTWARD!
                    ring.append((cx + h, cy + rr * c, cz + rr * s))
                else:  # axis == "z"
                    # Rotate around +Z: axial=+Z, radial in (X,Y):
                    # p = (cx + rr*c, cy + rr*s, cz + h); du=(-s,c,0), dv=(0,0,1), du x dv=(c, s, 0) = OUTWARD!
                    ring.append((cx + rr * c, cy + rr * s, cz + h))
            rings.append(ring)

        self.add_loft(rings, closed_u=True, u_scale=u_scale, v_scale=v_scale)

        if cap_bottom and profile[0][0] > 1e-5:
            self._add_disc_cap(cx, cy, cz, profile[0][0], profile[0][1], segs, axis, outward_pos=False, planar_r=0.0)
        if cap_top and profile[-1][0] > 1e-5:
            self._add_disc_cap(cx, cy, cz, profile[-1][0], profile[-1][1], segs, axis, outward_pos=True,
                               planar_r=planar_top_uv_radius)

    def _add_disc_cap(
        self,
        cx: float, cy: float, cz: float,
        radius: float, h: float, segs: int, axis: str,
        outward_pos: bool, planar_r: float,
    ) -> None:
        if axis == "y":
            nrm = (0.0, 1.0 if outward_pos else -1.0, 0.0)
            center = (cx, cy + h, cz)
        elif axis == "x":
            nrm = (1.0 if outward_pos else -1.0, 0.0, 0.0)
            center = (cx + h, cy, cz)
        else:
            nrm = (0.0, 0.0, 1.0 if outward_pos else -1.0)
            center = (cx, cy, cz + h)

        ni = self.add_vn(*nrm)
        vc = self.add_v(*center)
        tc = self.add_vt(0.5, 0.5)

        ring_v = []
        ring_t = []
        for i in range(segs):
            th = i * TAU / segs
            s, c = math.sin(th), math.cos(th)
            if axis == "y":
                p = (cx + radius * s, cy + h, cz + radius * c)
                if planar_r > 0.0:
                    # +X -> +U, -Z -> +V so text reads upright from +Z front view
                    u = 0.5 + 0.495 * (radius * s / planar_r)
                    v = 0.5 - 0.495 * (radius * c / planar_r)
                else:
                    u = 0.5 + 0.48 * s
                    v = 0.5 - 0.48 * c
            elif axis == "x":
                p = (cx + h, cy + radius * c, cz + radius * s)
                u = 0.5 + 0.48 * c
                v = 0.5 + 0.48 * s
            else:
                p = (cx + radius * c, cy + radius * s, cz + h)
                u = 0.5 + 0.48 * c
                v = 0.5 + 0.48 * s
            ring_v.append(self.add_v(*p))
            ring_t.append(self.add_vt(u, v))

        for i in range(segs):
            j = (i + 1) % segs
            # Check orientation: for axis=='y', p(i) goes from +Z toward +X (CCW viewed from +Y!)
            # So (vc, ring[i], ring[j]) has normal (s_i*c_j - c_i*s_j) = -sin(dth) -> Wait:
            # v1 = (sin(th), 0, cos(th)), v2 = (sin(th+d), 0, cos(th+d))
            # v1 x v2 = (0, cos(th)*sin(th+d) - sin(th)*cos(th+d), 0) = (0, +sin(d), 0) = +Y!
            if outward_pos:
                self.add_face([(vc, tc, ni), (ring_v[i], ring_t[i], ni), (ring_v[j], ring_t[j], ni)])
            else:
                self.add_face([(vc, tc, ni), (ring_v[j], ring_t[j], ni), (ring_v[i], ring_t[i], ni)])

    def add_tube(
        self,
        centers: Sequence[Tuple[float, float, float]],
        radii: Sequence[float],
        segs: int = 28,
        u_scale: float = 1.0,
        v_scale: float = 2.0,
        cap_start: bool = False,
        cap_end: bool = False,
        radius_mod: Callable[[float, float], float] | None = None,
    ) -> List[List[Tuple[float, float, float]]]:
        """Sweep circular/modulated tube along 3D curve using rotation-minimizing frames."""
        pts = np.asarray(centers, dtype=np.float64)
        m = len(pts)
        # Tangents along curve
        tans = np.empty_like(pts)
        tans[0] = pts[1] - pts[0]
        tans[-1] = pts[-1] - pts[-2]
        if m > 2:
            tans[1:-1] = pts[2:] - pts[:-2]
        tans /= np.maximum(np.linalg.norm(tans, axis=-1, keepdims=True), 1e-10)

        # Initial frame normal
        ref = np.array([1.0, 0.0, 0.0]) if abs(tans[0, 0]) < 0.85 else np.array([0.0, 1.0, 0.0])
        u_vec = np.cross(ref, tans[0])
        u_vec /= max(np.linalg.norm(u_vec), 1e-10)
        v_vec = np.cross(tans[0], u_vec)

        rings: List[List[Tuple[float, float, float]]] = []
        for j in range(m):
            if j > 0:
                # Parallel transport frame (rotation minimizing)
                t_prev = tans[j - 1]
                t_curr = tans[j]
                axis = np.cross(t_prev, t_curr)
                sin_a = np.linalg.norm(axis)
                cos_a = float(np.clip(np.dot(t_prev, t_curr), -1.0, 1.0))
                if sin_a > 1e-8:
                    k = axis / sin_a
                    angle = math.atan2(sin_a, cos_a)
                    ca, sa = math.cos(angle), math.sin(angle)
                    u_vec = u_vec * ca + np.cross(k, u_vec) * sa + k * np.dot(k, u_vec) * (1.0 - ca)
                    u_vec -= t_curr * np.dot(u_vec, t_curr)
                    u_vec /= max(np.linalg.norm(u_vec), 1e-10)
                v_vec = np.cross(t_curr, u_vec)

            t_param = j / max(1, m - 1)
            r0 = radii[j]
            ring = []
            for i in range(segs):
                th = i * TAU / segs
                rr = radius_mod(t_param, th) if radius_mod is not None else r0
                # Check outward normal: dp/dth = (-sin*u + cos*v), dp/dt = +tan
                # (-sin*u + cos*v) x tan = -sin*(u x t) + cos*(v x t)
                # Since v = t x u => u x t = -v, v x t = u => +sin*v + cos*u = OUTWARD!
                p = pts[j] + rr * (math.cos(th) * u_vec + math.sin(th) * v_vec)
                ring.append((float(p[0]), float(p[1]), float(p[2])))
            rings.append(ring)

        self.add_loft(rings, closed_u=True, u_scale=u_scale, v_scale=v_scale)

        if cap_start:
            self._cap_ring(rings[0], tuple(pts[0]), tuple(-tans[0]), reverse=True)
        if cap_end:
            self._cap_ring(rings[-1], tuple(pts[-1]), tuple(tans[-1]), reverse=False)
        return rings

    def _cap_ring(
        self,
        ring: Sequence[Tuple[float, float, float]],
        center: Tuple[float, float, float],
        normal: Tuple[float, float, float],
        reverse: bool,
    ) -> None:
        ni = self.add_vn(*normal)
        vc = self.add_v(*center)
        tc = self.add_vt(0.5, 0.5)
        n = len(ring)
        rv = [self.add_v(*p) for p in ring]
        rt = [self.add_vt(0.5 + 0.45 * math.cos(i * TAU / n), 0.5 + 0.45 * math.sin(i * TAU / n))
              for i in range(n)]
        for i in range(n):
            j = (i + 1) % n
            if reverse:
                self.add_face([(vc, tc, ni), (rv[j], rt[j], ni), (rv[i], rt[i], ni)])
            else:
                self.add_face([(vc, tc, ni), (rv[i], rt[i], ni), (rv[j], rt[j], ni)])

    def add_rivet(self, cx: float, cy: float, cz: float, radius: float, axis: str = "z", sign: float = 1.0) -> None:
        """Small domed brass rivet head."""
        prof = []
        steps = 5
        for k in range(steps + 1):
            a = (k / steps) * (0.48 * math.pi)
            r = radius * math.cos(a)
            h = sign * radius * 0.52 * math.sin(a)
            prof.append((max(r, 0.002), h))
        if sign < 0:
            prof.reverse()
        self.add_lathe(cx, cy, cz, prof, segs=14, axis=axis, u_scale=0.3, v_scale=0.3)

    def write_obj(self, path: Path, mtl_filename: str) -> None:
        with path.open("w", encoding="utf-8", newline="\n") as f:
            f.write("# Vintage Brass-Horn Gramophone (Procedural Original Model)\n")
            f.write(f"mtllib {mtl_filename}\n")
            for x, y, z in self.positions:
                f.write(f"v {x:.4f} {y:.4f} {z:.4f}\n")
            for u, v in self.uvs:
                f.write(f"vt {u:.4f} {v:.4f}\n")
            for nx, ny, nz in self.normals:
                f.write(f"vn {nx:.4f} {ny:.4f} {nz:.4f}\n")
            for rec in self.records:
                kind = rec[0]
                if kind == "o":
                    f.write(f"o {rec[1]}\n")
                elif kind == "usemtl":
                    f.write(f"usemtl {rec[1]}\n")
                elif kind == "f":
                    toks = " ".join(f"{v}/{t}/{n}" for v, t, n in rec[1])
                    f.write(f"f {toks}\n")


def eval_cubic_bezier(p0, p1, p2, p3, t: float) -> Tuple[float, float, float]:
    u = 1.0 - t
    b0, b1, b2, b3 = u * u * u, 3 * u * u * t, 3 * u * t * t, t * t * t
    return (
        b0 * p0[0] + b1 * p1[0] + b2 * p2[0] + b3 * p3[0],
        b0 * p0[1] + b1 * p1[1] + b2 * p2[1] + b3 * p3[1],
        b0 * p0[2] + b1 * p1[2] + b2 * p2[2] + b3 * p3[2],
    )


def build_cabinet(mb: MeshBuilder) -> None:
    mb.set_group("cabinet")

    # 1. Four lathe-turned bun feet with rubber pads sitting flush at y = 0.0
    foot_coords = [(-13.1, -13.1), (13.1, -13.1), (13.1, 13.1), (-13.1, 13.1)]
    for fx, fz in foot_coords:
        mb.set_mtl("rubber_foot")
        mb.add_lathe(fx, 0.0, fz, [(1.95, 0.0), (2.15, 0.18), (2.15, 0.42)], segs=24, cap_bottom=True)
        mb.set_mtl("walnut_trim")
        mb.add_lathe(fx, 0.0, fz, [
            (2.15, 0.42), (2.55, 0.72), (2.68, 1.05), (2.42, 1.32), (2.05, 1.50)
        ], segs=28, u_scale=0.6, v_scale=0.4)

    # 2. Stepped Ogee walnut base plinth (y = 1.45 .. 4.35)
    mb.set_mtl("walnut_trim")
    base_profile = [
        (1.45, 16.4, 16.4),
        (2.05, 16.4, 16.4),
        (2.35, 16.1, 16.1),
        (2.65, 15.9, 15.9),
        (3.00, 15.3, 15.3),
        (3.35, 14.9, 14.9),
        (3.75, 14.7, 14.7),
        (4.10, 14.3, 14.3),
        (4.35, 14.05, 14.05),
    ]
    mb.add_mitered_molding(0.0, 0.0, base_profile, uv_scale=0.045, cap_bottom=True, cap_top=True)

    # 3. Core cabinet body & recessed side panels (y = 4.35 .. 13.75)
    mb.set_mtl("walnut_body")
    mb.add_box(0.0, 9.05, 0.0, 27.5, 9.4, 27.5, uv_scale=0.042)

    # Raised frame rails & stiles on all 4 sides to form recessed antique panels
    mb.set_mtl("walnut_trim")
    panel_y_lo, panel_y_hi = 4.55, 13.55
    rail_h = 1.35
    stile_w = 2.35
    for side in range(4):
        # 0:+Z, 1:-Z, 2:+X, 3:-X
        if side in (0, 1):
            sgn = 1.0 if side == 0 else -1.0
            z_rail = sgn * 13.95
            mb.add_box(0.0, panel_y_lo + rail_h * 0.5, z_rail, 26.8, rail_h, 0.55, uv_scale=0.045, bevel=0.12)
            mb.add_box(0.0, panel_y_hi - rail_h * 0.5, z_rail, 26.8, rail_h, 0.55, uv_scale=0.045, bevel=0.12)
            mb.add_box(-12.2, 9.05, z_rail, stile_w, 7.6, 0.55, uv_scale=0.045, bevel=0.12)
            mb.add_box(12.2, 9.05, z_rail, stile_w, 7.6, 0.55, uv_scale=0.045, bevel=0.12)
            # Inner decorative thin bead frame
            mb.add_box(0.0, 6.08, sgn * 13.86, 21.8, 0.34, 0.34, uv_scale=0.05)
            mb.add_box(0.0, 12.02, sgn * 13.86, 21.8, 0.34, 0.34, uv_scale=0.05)
        else:
            sgn = 1.0 if side == 2 else -1.0
            x_rail = sgn * 13.95
            mb.add_box(x_rail, panel_y_lo + rail_h * 0.5, 0.0, 0.55, rail_h, 26.8, uv_scale=0.045, bevel=0.12)
            mb.add_box(x_rail, panel_y_hi - rail_h * 0.5, 0.0, 0.55, rail_h, 26.8, uv_scale=0.045, bevel=0.12)
            mb.add_box(x_rail, 9.05, -12.2, 0.55, 7.6, stile_w, uv_scale=0.045, bevel=0.12)
            mb.add_box(x_rail, 9.05, 12.2, 0.55, 7.6, stile_w, uv_scale=0.045, bevel=0.12)
            mb.add_box(sgn * 13.86, 6.08, 0.0, 0.34, 0.34, 21.8, uv_scale=0.05)
            mb.add_box(sgn * 13.86, 12.02, 0.0, 0.34, 0.34, 21.8, uv_scale=0.05)

    # 4. Four fluted turned corner pilasters with brass capitals & plinths
    for sx in (-1.0, 1.0):
        for sz in (-1.0, 1.0):
            px, pz = sx * 13.72, sz * 13.72
            mb.set_mtl("brass_cast")
            mb.add_lathe(px, 4.35, pz, [(1.18, 0.0), (1.22, 0.30), (1.02, 0.55), (0.95, 0.72)], segs=24)
            mb.add_lathe(px, 13.02, pz, [(0.95, 0.0), (1.05, 0.22), (1.24, 0.48), (1.20, 0.72)], segs=24)
            mb.set_mtl("walnut_trim")
            mb.add_lathe(
                px, 5.05, pz,
                [(0.96, 0.0), (1.02, 1.2), (1.00, 4.0), (1.02, 6.8), (0.96, 7.98)],
                segs=36, knurl_teeth=12, knurl_amp=0.045, u_scale=0.5, v_scale=0.8,
            )

    # 5. Stepped Ogee Top Cornice & Motor Deck (y = 13.75 .. 16.25)
    mb.set_mtl("walnut_trim")
    top_profile = [
        (13.75, 14.05, 14.05),
        (14.05, 14.55, 14.55),
        (14.40, 14.90, 14.90),
        (14.78, 15.55, 15.55),
        (15.22, 15.95, 15.95),
        (15.68, 15.95, 15.95),
        (15.98, 15.65, 15.65),
        (16.25, 15.10, 15.10),
    ]
    mb.add_mitered_molding(0.0, 0.0, top_profile, uv_scale=0.045, cap_bottom=True, cap_top=True)
    # Recessed walnut motor board inset on top deck
    mb.set_mtl("walnut_body")
    mb.add_box(0.0, 16.30, 0.0, 27.6, 0.14, 27.6, uv_scale=0.045, bevel=0.05)

    # Brass corner trim guards at the 4 top cornice corners
    mb.set_mtl("brass_cast")
    for sx in (-1.0, 1.0):
        for sz in (-1.0, 1.0):
            mb.add_box(sx * 15.72, 15.45, sz * 15.72, 1.35, 0.62, 1.35, uv_scale=0.1, bevel=0.08)

    # 6. Front Engraved Brass Nameplate (centered on +Z face at y = 9.05)
    mb.set_mtl("brass_cast")
    mb.add_box(0.0, 9.05, 13.88, 9.2, 4.6, 0.32, uv_scale=0.12, bevel=0.10)
    # Front textured plate face with exact upright 0..1 UV
    mb.set_mtl("brass_plaque")
    pw, ph = 4.42, 2.18
    zp = 14.065
    mb.add_quad_flat(
        (-pw, 9.05 - ph, zp), (pw, 9.05 - ph, zp), (pw, 9.05 + ph, zp), (-pw, 9.05 + ph, zp),
        (0.0, 0.0), (1.0, 0.0), (1.0, 1.0), (0.0, 1.0),
    )
    mb.set_mtl("brass_chrome")
    for rx in (-3.95, 3.95):
        for ry in (9.05 - 1.72, 9.05 + 1.72):
            mb.add_rivet(rx, ry, zp, 0.22, axis="z", sign=1.0)

    # 7. Top Deck Controls: Speed Regulator Knob (front-right) & Brake Lever (front-left)
    mb.set_mtl("brass_cast")
    mb.add_lathe(11.6, 16.35, 11.4, [(1.35, 0.0), (1.35, 0.22), (0.95, 0.42), (0.65, 0.45)], segs=28, cap_top=True)
    mb.set_mtl("brass_chrome")
    mb.add_lathe(11.6, 16.78, 11.4, [
        (0.32, 0.0), (0.32, 0.72), (0.85, 0.80), (0.88, 1.22), (0.78, 1.32)
    ], segs=32, knurl_teeth=24, knurl_amp=0.035, cap_top=True)

    # Platter brake base & lever at front-left (-11.8, 16.35, 9.6)
    mb.set_mtl("brass_cast")
    mb.add_lathe(-11.8, 16.35, 9.6, [(1.05, 0.0), (1.05, 0.28), (0.72, 0.55)], segs=24, cap_top=True)
    mb.set_mtl("brass_chrome")
    brake_pts = [(-11.8, 16.82, 9.6), (-11.0, 16.88, 8.0), (-10.2, 16.92, 6.7)]
    mb.add_tube(brake_pts, [0.20, 0.16, 0.18], segs=16, cap_start=True, cap_end=True)
    mb.add_lathe(-12.3, 16.88, 10.6, [(0.34, 0.0), (0.42, 0.25), (0.34, 0.50)], segs=20, cap_top=True)
    mb.add_tube([(-11.8, 16.82, 9.6), (-12.3, 16.96, 10.6)], [0.16, 0.14], segs=14, cap_end=True)

    # 8. Center brass spindle collar under turntable
    mb.set_mtl("brass_cast")
    mb.add_lathe(0.0, 16.35, 0.6, [(2.6, 0.0), (2.4, 0.28), (1.6, 0.45)], segs=32, cap_top=True)

    # 9. Right-Side Winding Crank (escutcheon + S-arm + turned wooden handle)
    cy_c, cz_c = 9.05, 1.2
    mb.set_mtl("brass_cast")
    mb.add_lathe(13.85, cy_c, cz_c, [
        (2.35, 0.0), (2.35, 0.22), (1.85, 0.42), (1.25, 0.65), (1.05, 1.15)
    ], segs=32, axis="x", cap_top=True)
    for ang_r in (0.25 * math.pi, 0.75 * math.pi, 1.25 * math.pi, 1.75 * math.pi):
        mb.add_rivet(14.08, cy_c + 1.85 * math.cos(ang_r), cz_c + 1.85 * math.sin(ang_r),
                     0.18, axis="x", sign=1.0)

    mb.set_mtl("brass_chrome")
    crank_curve = []
    for k in range(28):
        t = k / 27.0
        if t < 0.35:
            u = t / 0.35
            p = (14.8 + 4.4 * u, cy_c, cz_c)
        else:
            u = (t - 0.35) / 0.65
            p = eval_cubic_bezier(
                (19.2, cy_c, cz_c),
                (20.6, cy_c, cz_c + 0.6),
                (20.8, cy_c - 3.6, cz_c + 4.2),
                (20.2, cy_c - 5.2, cz_c + 5.2),
                u,
            )
        crank_curve.append(p)
    crank_radii = [0.46 if k < 10 else 0.38 - 0.06 * ((k - 10) / 18.0) for k in range(28)]
    mb.add_tube(crank_curve, crank_radii, segs=20, cap_end=True)

    # Brass ferrule + turned rosewood handle + brass end cap extending along +X
    hx, hy, hz = 20.2, cy_c - 5.2, cz_c + 5.2
    mb.set_mtl("brass_cast")
    mb.add_lathe(hx, hy, hz, [(0.42, 0.0), (0.62, 0.25), (0.66, 0.85)], segs=24, axis="x")
    mb.set_mtl("wood_handle")
    handle_prof = []
    for k in range(20):
        t = k / 19.0
        x_off = 0.85 + 5.2 * t
        r = 0.62 + 0.42 * math.sin(math.pi * (t ** 0.82)) + 0.10 * math.sin(2.0 * math.pi * t)
        handle_prof.append((r, x_off))
    mb.add_lathe(hx, hy, hz, handle_prof, segs=28, axis="x", u_scale=0.6, v_scale=0.7)
    mb.set_mtl("brass_chrome")
    mb.add_lathe(hx, hy, hz, [(0.62, 6.05), (0.58, 6.32), (0.36, 6.52), (0.04, 6.62)],
                 segs=24, axis="x", cap_top=True)


def build_turntable(mb: MeshBuilder) -> None:
    mb.set_group("turntable")
    tx, tz = 0.0, 0.6

    # 1. Heavy cast brass/chrome platter with stepped bevel and fine knurled rim (y = 16.65 .. 17.80)
    mb.set_mtl("brass_chrome")
    mb.add_lathe(tx, 16.65, tz, [
        (11.9, 0.0), (12.65, 0.14), (12.78, 0.32), (12.78, 0.86),
        (12.60, 1.06), (12.25, 1.15)
    ], segs=96, knurl_teeth=96, knurl_amp=0.045, u_scale=3.0, v_scale=0.3, cap_bottom=True, cap_top=True)

    # 2. Deep forest green velvet turntable mat (y = 17.80 .. 18.04)
    mb.set_mtl("velvet_pad")
    mb.add_lathe(tx, 17.80, tz, [
        (12.18, 0.0), (12.18, 0.18), (12.02, 0.24)
    ], segs=72, cap_top=True)

    # 3. 10-inch 78 RPM Vinyl Record (y = 18.04 .. 18.42, radius = 12.15 cm)
    mb.set_mtl("vinyl_disc")
    r_disc = 12.15
    mb.add_lathe(tx, 18.04, tz, [
        (r_disc - 0.16, 0.0),
        (r_disc, 0.10),
        (r_disc, 0.28),
        (r_disc - 0.12, 0.38),
    ], segs=120, cap_top=False)
    # High-detail concentric top surface of vinyl (multiple radial rings for clean shading + planar UV)
    rad_rings = [0.42, 1.2, 2.4, 3.8, 4.05, 4.65, 6.2, 8.0, 9.8, 11.4, 11.88, r_disc - 0.12]
    ring_heights = [0.41, 0.41, 0.41, 0.41, 0.39, 0.38, 0.38, 0.38, 0.38, 0.38, 0.405, 0.38]
    v_rings = []
    for r_val, h_val in zip(rad_rings, ring_heights):
        ring = []
        for i in range(120):
            th = i * TAU / 120
            ring.append((tx + r_val * math.sin(th), 18.04 + h_val, tz + r_val * math.cos(th)))
        v_rings.append(ring)

    def vinyl_uv(_j: int, _i: int, p: Tuple[float, float, float]) -> Tuple[float, float]:
        # +X -> +U, -Z -> +V so label reads upright when viewed from +Z front!
        u = 0.5 + 0.495 * ((p[0] - tx) / r_disc)
        v = 0.5 - 0.495 * ((p[2] - tz) / r_disc)
        return (u, v)

    # Going outward in radius around +Y: du=(cos,0,-sin), dv=(sin,0,cos) => du x dv = (0,-1,0), so flip_normals=True -> +Y!
    mb.add_loft(v_rings, closed_u=True, flip_normals=True, uv_func=vinyl_uv)

    # 4. Central chrome turntable spindle & locking nut (y = 18.42 .. 20.35)
    mb.set_mtl("brass_chrome")
    mb.add_lathe(tx, 18.42, tz, [
        (0.56, 0.0), (0.56, 0.25), (0.40, 0.38), (0.38, 1.48), (0.28, 1.78), (0.04, 1.93)
    ], segs=28, cap_top=True)


def build_acoustic_assembly(mb: MeshBuilder) -> None:
    mb.set_group("acoustic")

    # 1. Rear Cast-Brass Support Bracket bolted to cabinet back (z = -14.05, y = 10.2)
    mb.set_mtl("brass_cast")
    mb.add_box(0.0, 10.0, -14.18, 7.4, 5.4, 0.65, uv_scale=0.10, bevel=0.18)
    for bx in (-2.7, 2.7):
        for by in (8.1, 11.9):
            mb.add_rivet(bx, by, -14.52, 0.34, axis="z", sign=-1.0)

    # Sweeping main cast arch from back plate up to gimbal ring at (0, 24.4, -12.8)
    arch_pts = []
    arch_r = []
    for k in range(32):
        t = k / 31.0
        p = eval_cubic_bezier(
            (0.0, 10.6, -14.4),
            (0.0, 14.5, -21.8),
            (0.0, 23.8, -20.2),
            (0.0, 24.4, -13.0),
            t,
        )
        arch_pts.append(p)
        arch_r.append(1.18 - 0.36 * math.sin(math.pi * t * 0.72))
    mb.add_tube(arch_pts, arch_r, segs=24, cap_start=True, cap_end=True)

    # Twin decorative cast side braces flanking the arch
    for sx in (-1.0, 1.0):
        brace_pts = []
        brace_r = []
        for k in range(24):
            t = k / 23.0
            p = eval_cubic_bezier(
                (sx * 2.3, 9.2, -14.4),
                (sx * 2.5, 13.5, -19.2),
                (sx * 1.9, 21.2, -17.6),
                (sx * 1.5, 24.2, -13.2),
                t,
            )
            brace_pts.append(p)
            brace_r.append(0.46 - 0.14 * t)
        mb.add_tube(brace_pts, brace_r, segs=16, cap_start=True, cap_end=True)

    # Machined gimbal collar ring at (0, 24.4, -12.8) holding elbow & tonearm pivot
    mb.add_lathe(0.0, 22.8, -12.8, [
        (2.45, 0.0), (2.72, 0.35), (2.78, 1.55), (2.58, 2.25), (2.22, 2.75)
    ], segs=40, knurl_teeth=40, knurl_amp=0.05, cap_bottom=True, cap_top=True)

    # 2. Tapered S-Curved Brass Tonearm (from gimbal down to soundbox hovering cleanly above vinyl)
    mb.set_mtl("brass_chrome")
    ta_pts = []
    ta_r = []
    for k in range(44):
        t = k / 43.0
        p = eval_cubic_bezier(
            (0.0, 23.1, -12.8),
            (6.8, 22.8, -10.2),
            (10.6, 22.4, -0.8),
            (6.8, 21.95, 4.9),
            t,
        )
        ta_pts.append(p)
        ta_r.append(1.22 * (1.0 - t) + 0.56 * t)
    mb.add_tube(ta_pts, ta_r, segs=28, u_scale=1.0, v_scale=2.2, cap_end=True)

    # Goose-neck final bend into soundbox
    gn_pts = [
        (6.8, 21.95, 4.9),
        (6.35, 21.82, 5.35),
        (5.95, 21.58, 5.45),
    ]
    mb.add_tube(gn_pts, [0.56, 0.52, 0.50], segs=20, cap_end=True)

    # Knurled coupling ring midway along tonearm
    mb.set_mtl("brass_cast")
    mid_p = ta_pts[14]
    mb.add_lathe(mid_p[0], mid_p[1], mid_p[2], [
        (1.06, -0.35), (1.14, 0.0), (1.06, 0.35)
    ], segs=28, axis="z", knurl_teeth=24, knurl_amp=0.03)

    # 3. Soundbox Acoustic Reproducer (centered at y = 21.55 so bottom rim y = 18.99 sits 0.57 cm clear of vinyl y = 18.42!)
    sb_x, sb_y, sb_z = 5.75, 21.55, 5.75
    mb.set_mtl("brass_chrome")
    mb.add_lathe(sb_x, sb_y, sb_z, [
        (2.15, -0.65), (2.48, -0.48), (2.56, 0.0), (2.56, 0.55),
        (2.42, 0.72), (2.05, 0.78), (1.92, 0.52)
    ], segs=44, axis="z", knurl_teeth=44, knurl_amp=0.03, cap_bottom=True)

    # Mica diaphragm membrane recessed inside reproducer face
    mb.set_mtl("mica_diaphragm")
    mb.add_lathe(sb_x, sb_y, sb_z, [
        (1.94, 0.44), (1.94, 0.56), (1.45, 0.59), (0.85, 0.57), (0.25, 0.62)
    ], segs=36, axis="z", cap_top=True)

    # 6 perimeter bezel screws on reproducer face
    mb.set_mtl("brass_cast")
    for k in range(6):
        a = k * TAU / 6.0 + 0.2
        mb.add_rivet(sb_x + 2.22 * math.cos(a), sb_y + 2.22 * math.sin(a), sb_z + 0.72,
                     0.13, axis="z", sign=1.0)

    # Stylus bar from center of mica diaphragm down to needle chuck below lower rim
    mb.set_mtl("brass_chrome")
    mb.add_tube([(sb_x, sb_y, sb_z + 0.62), (sb_x + 0.05, sb_y - 2.02, sb_z + 0.78)],
                [0.18, 0.22], segs=14, cap_start=True, cap_end=True)
    # Knurled thumbscrew needle clamp
    mb.set_mtl("brass_cast")
    mb.add_lathe(sb_x + 0.25, sb_y - 2.02, sb_z + 0.78, [
        (0.18, 0.0), (0.18, 0.42), (0.38, 0.48), (0.38, 0.78), (0.30, 0.85)
    ], segs=20, axis="x", knurl_teeth=16, knurl_amp=0.02, cap_top=True)
    # Fine steel needle angled cleanly down to vinyl groove (tip at y = 18.44, 0.02 cm above vinyl y = 18.42!)
    mb.set_mtl("brass_chrome")
    mb.add_tube([(sb_x + 0.05, sb_y - 2.02, sb_z + 0.78), (sb_x - 0.14, 18.44, sb_z + 0.54)],
                [0.10, 0.028], segs=12, cap_end=True)

    # 4. 10-Petal Fluted Morning-Glory Brass Horn (double-walled + rolled lip!)
    # Sweeps gracefully from gimbal throat (0, 25.0, -12.6) upward and forward to mouth (0, 44.5, 10.6)
    mb.set_mtl("brass_horn")

    n_long = 58
    n_circ = 110
    n_lip = 8
    n_inner = 52
    n_petals = 10

    def horn_center(t: float) -> Tuple[float, float, float]:
        # Sweeps cleanly up and forward above the turntable so vinyl label & soundbox stay visible
        return eval_cubic_bezier(
            (0.0, 24.8, -12.8),
            (0.0, 34.0, -12.6),
            (0.0, 41.2, -4.2),
            (0.0, 45.4, 5.4),
            t,
        )

    def horn_base_radius(t: float) -> float:
        # Elegant antique Victor morning-glory flare: 1.85 cm throat to 17.2 cm mouth
        return 1.85 + 1.45 * t + 13.9 * (t ** 2.70)

    def petal_factor(t: float, th: float) -> float:
        # Crisp 10-petal scalloped flutes that emerge smoothly after the throat
        ramp = (max(0.0, (t - 0.10) / 0.90)) ** 1.35
        arch = abs(math.cos(0.5 * n_petals * th)) ** 0.76
        return 1.0 + 0.082 * ramp * (arch - 0.42)

    # Precompute centerline & parallel-transport frames
    ts_outer = [j / (n_long - 1) for j in range(n_long)]
    c_pts = np.asarray([horn_center(t) for t in ts_outer], dtype=np.float64)
    tans = np.empty_like(c_pts)
    tans[0] = c_pts[1] - c_pts[0]
    tans[-1] = c_pts[-1] - c_pts[-2]
    tans[1:-1] = c_pts[2:] - c_pts[:-2]
    tans /= np.maximum(np.linalg.norm(tans, axis=-1, keepdims=True), 1e-10)

    # Horn lies in YZ plane (x=0), so local U = +X and local V = tan x (+X) stays twist-free!
    u_axis = np.array([1.0, 0.0, 0.0], dtype=np.float64)
    v_axes = np.cross(tans, u_axis)
    v_axes /= np.maximum(np.linalg.norm(v_axes, axis=-1, keepdims=True), 1e-10)

    wall_t = 0.24   # realistic spun brass thickness
    lip_r = 0.34    # smooth rolled bead radius at mouth edge
    lip_ext = 0.92  # graceful scalloped forward extension of each petal

    all_rings: List[List[Tuple[float, float, float]]] = []

    # A) Outer wall: t = 0 -> 1
    for j, t in enumerate(ts_outer):
        r_base = horn_base_radius(t)
        c = c_pts[j]
        tv = tans[j]
        vv = v_axes[j]
        ring = []
        lip_ext_amp = lip_ext * (t ** 3.0)
        for i in range(n_circ):
            th = i * TAU / n_circ
            pf = petal_factor(t, th)
            rr = r_base * pf
            arch = abs(math.cos(0.5 * n_petals * th)) ** 0.76
            fwd = lip_ext_amp * (arch - 0.35)
            p = c + tv * fwd + rr * (math.cos(th) * u_axis + math.sin(th) * vv)
            ring.append((float(p[0]), float(p[1]), float(p[2])))
        all_rings.append(ring)

    # B) Seamless rolled brass bead lip around the flared mouth edge (outer phi=0 -> inner phi=pi)
    c_end = c_pts[-1]
    t_end = tans[-1]
    v_end = v_axes[-1]
    r_end = horn_base_radius(1.0)
    for k in range(1, n_lip + 1):
        phi = (k / (n_lip + 1)) * math.pi
        # Exact continuous blend: dr=0 at phi=0 (outer wall), dr=-wall_t at phi=pi (inner wall),
        # with gentle rounded bead bulge outward/forward in between.
        dr = -0.5 * wall_t * (1.0 - math.cos(phi)) + 0.14 * math.sin(phi)
        dfwd = lip_r * math.sin(phi)
        ring = []
        for i in range(n_circ):
            th = i * TAU / n_circ
            pf = petal_factor(1.0, th)
            arch = abs(math.cos(0.5 * n_petals * th)) ** 0.76
            fwd = lip_ext * (arch - 0.35) + dfwd
            rr = r_end * pf + dr
            p = c_end + t_end * fwd + rr * (math.cos(th) * u_axis + math.sin(th) * v_end)
            ring.append((float(p[0]), float(p[1]), float(p[2])))
        all_rings.append(ring)

    # C) Inner wall: t = 1 -> 0.04 mapped cleanly across [n_long-1 .. 2] with zero clamped duplicate rings
    for j_rev in range(n_inner):
        idx = int(round(2 + (1.0 - j_rev / (n_inner - 1)) * (n_long - 3)))
        idx = max(2, min(n_long - 1, idx))
        t = ts_outer[idx]
        r_base = horn_base_radius(t)
        c = c_pts[idx]
        tv = tans[idx]
        vv = v_axes[idx]
        lip_ext_amp = lip_ext * (t ** 3.0)
        ring = []
        for i in range(n_circ):
            th = i * TAU / n_circ
            pf = petal_factor(t, th)
            arch = abs(math.cos(0.5 * n_petals * th)) ** 0.76
            fwd = lip_ext_amp * (arch - 0.35)
            rr = max(0.6, r_base * pf - wall_t)
            p = c + tv * fwd + rr * (math.cos(th) * u_axis + math.sin(th) * vv)
            ring.append((float(p[0]), float(p[1]), float(p[2])))
        all_rings.append(ring)

    # Continuous loft: outer -> rolled lip -> inner! Outward normals stay automatically consistent across the rolled edge!
    mb.add_loft(all_rings, closed_u=True, u_scale=2.0, v_scale=2.0)

    # Throat cap deep inside horn so zero light leaks through the rear
    mb._cap_ring(all_rings[-1], tuple(c_pts[2]), tuple(tans[2]), reverse=False)

    # Decorative cast-brass collar rings around the horn throat
    mb.set_mtl("brass_cast")
    for t_ring, dr_ring in [(0.05, 0.34), (0.16, 0.28), (0.30, 0.24)]:
        j_idx = int(round(t_ring * (n_long - 1)))
        c0 = c_pts[j_idx]
        tv = tans[j_idx]
        vv = v_axes[j_idx]
        rb = horn_base_radius(t_ring)
        collar_rings = []
        for s_off, r_off in [(-0.45, 0.02), (-0.28, dr_ring), (0.0, dr_ring * 1.15), (0.28, dr_ring), (0.45, 0.02)]:
            ring = []
            for i in range(48):
                th = i * TAU / 48
                rr = rb * petal_factor(t_ring, th) + r_off
                p = c0 + tv * s_off + rr * (math.cos(th) * u_axis + math.sin(th) * vv)
                ring.append((float(p[0]), float(p[1]), float(p[2])))
            collar_rings.append(ring)
        mb.add_loft(collar_rings, closed_u=True, u_scale=2.0, v_scale=0.3)


def write_mtl(path: Path) -> None:
    mtl_text = """# Vintage Brass-Horn Gramophone Materials (Standard + Wavefront PBR)

newmtl walnut_body
Kd 0.88 0.84 0.80
Ks 0.22 0.20 0.18
Ns 64.0
Pm 0.00
Pr 0.34
map_Kd textures/walnut_albedo.jpg
map_Bump textures/walnut_normal.png
map_Pr textures/walnut_roughness.jpg

newmtl walnut_trim
Kd 0.74 0.68 0.63
Ks 0.28 0.24 0.20
Ns 88.0
Pm 0.00
Pr 0.28
map_Kd textures/walnut_albedo.jpg
map_Bump textures/walnut_normal.png
map_Pr textures/walnut_roughness.jpg

newmtl wood_handle
Kd 0.62 0.52 0.46
Ks 0.26 0.22 0.18
Ns 72.0
Pm 0.00
Pr 0.32
map_Kd textures/walnut_albedo.jpg
map_Bump textures/walnut_normal.png
map_Pr textures/walnut_roughness.jpg

newmtl brass_horn
Kd 1.00 0.96 0.90
Ks 0.92 0.82 0.56
Ns 140.0
Pm 0.92
Pr 0.24
map_Kd textures/brass_albedo.jpg
map_Bump textures/brass_normal.png
map_Pr textures/brass_roughness.jpg

newmtl brass_cast
Kd 0.86 0.80 0.70
Ks 0.78 0.68 0.45
Ns 96.0
Pm 0.86
Pr 0.34
map_Kd textures/brass_albedo.jpg
map_Bump textures/brass_normal.png
map_Pr textures/brass_roughness.jpg

newmtl brass_chrome
Kd 0.84 0.85 0.87
Ks 0.94 0.94 0.96
Ns 180.0
Pm 0.94
Pr 0.17
map_Bump textures/brass_normal.png

newmtl brass_plaque
Kd 1.00 1.00 1.00
Ks 0.72 0.64 0.44
Ns 90.0
Pm 0.68
Pr 0.30
map_Kd textures/plaque_albedo.png

newmtl velvet_pad
Kd 1.00 1.00 1.00
Ks 0.06 0.08 0.06
Ns 12.0
Pm 0.00
Pr 0.90
map_Kd textures/velvet_albedo.jpg
map_Bump textures/velvet_normal.png

newmtl vinyl_disc
Kd 1.00 1.00 1.00
Ks 0.45 0.45 0.48
Ns 110.0
Pm 0.00
Pr 0.20
map_Kd textures/vinyl_albedo.png
map_Bump textures/vinyl_normal.png
map_Pr textures/vinyl_roughness.jpg

newmtl mica_diaphragm
Kd 0.76 0.73 0.66
Ks 0.35 0.34 0.32
Ns 60.0
Pm 0.12
Pr 0.38

newmtl rubber_foot
Kd 0.09 0.09 0.10
Ks 0.06 0.06 0.06
Ns 10.0
Pm 0.00
Pr 0.88
"""
    path.write_text(mtl_text, encoding="utf-8", newline="\n")


def main() -> None:
    ASSETS.mkdir(parents=True, exist_ok=True)
    generate_textures()
    mb = MeshBuilder()
    build_cabinet(mb)
    build_turntable(mb)
    build_acoustic_assembly(mb)
    write_mtl(ASSETS / "gramophone.mtl")
    mb.write_obj(ASSETS / "gramophone.obj", "gramophone.mtl")

    tris = sum(len(r[1]) - 2 for r in mb.records if r[0] == "f")
    faces = sum(1 for r in mb.records if r[0] == "f")
    print(f"Generated gramophone.obj: {len(mb.positions)} positions, {faces} faces, {tris} triangles")


if __name__ == "__main__":
    main()
