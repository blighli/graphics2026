#!/usr/bin/env python3
"""
Generate high-detail procedural 3D demonstration models for the OpenGL ModelViewer:
  1. models/classic_teapot.obj (+ .mtl + procedural PNG diffuse/specular maps)
     Multi-material porcelain & brass teapot resting on a turned marble pedestal (~25k tris).
  2. models/trefoil_sculpture.stl (Binary STL)
     Sculptural fluted (3, 5) torus knot in a twisted cradle ring (~28k tris, no UVs).
  3. models/clockwork_orrery.3ds (Autodesk 3DS with hierarchical node transforms)
     Multi-part celestial armillary sphere / clockwork orrery with tilted zodiacal rings,
     orbiting planets, and brass stand (generated via glTF + assimp export to 3DS).
  4. models/planetary_gear_ascii.stl (ASCII STL)
     Precision mechanical planetary spur gear assembly (~14k tris).
"""

import json
import math
import os
import struct
import subprocess
import tempfile
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

ROOT_DIR = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MODELS_DIR = os.path.join(ROOT_DIR, "models")
TEX_DIR = os.path.join(MODELS_DIR, "textures")
os.makedirs(TEX_DIR, exist_ok=True)


# ---------------------------------------------------------------------------
# Procedural Texture Generators (512x512 crisp diffuse & specular PNG maps)
# ---------------------------------------------------------------------------
def generate_textures():
    size = 512
    y_grid, x_grid = np.mgrid[0:size, 0:size].astype(np.float32)
    u = x_grid / size
    v = y_grid / size

    # 1. Qinghua-inspired Blue & White Porcelain (diffuse + specular)
    # Base warm ivory porcelain
    base_r = np.full((size, size), 242.0, dtype=np.float32)
    base_g = np.full((size, size), 244.0, dtype=np.float32)
    base_b = np.full((size, size), 248.0, dtype=np.float32)

    # Subtle glaze speckle
    rng = np.random.default_rng(42)
    noise = rng.normal(0.0, 1.8, (size, size)).astype(np.float32)

    # Ornamental horizontal cobalt bands + floral wave patterns
    cobalt = np.zeros((size, size), dtype=np.float32)
    # Decorative bands at several latitudes
    for v_center, width in [(0.16, 0.014), (0.21, 0.008), (0.76, 0.012), (0.81, 0.008)]:
        band = np.exp(-((v - v_center) / width) ** 2)
        cobalt = np.maximum(cobalt, band * 0.92)

    # Sinusoidal lotus scroll band around belly (v in [0.30, 0.68])
    scroll_env = np.exp(-((v - 0.49) / 0.16) ** 2)
    wave1 = np.sin(2.0 * math.pi * (8.0 * u) + 1.6 * np.sin(2.0 * math.pi * 4.0 * v))
    wave2 = np.cos(2.0 * math.pi * (16.0 * u) - 2.0 * math.pi * 3.0 * v)
    petal = np.clip((wave1 * 0.55 + wave2 * 0.45 - 0.15) * 2.2, 0.0, 1.0) * scroll_env
    # Medallion rings
    for k in range(8):
        cu = (k + 0.5) / 8.0
        du = np.minimum(np.abs(u - cu), 1.0 - np.abs(u - cu)) * 8.0
        dv = (v - 0.49) * 5.2
        dist = np.sqrt(du * du + dv * dv)
        ring = np.exp(-((dist - 0.36) / 0.055) ** 2) + 0.85 * np.exp(-((dist - 0.12) / 0.07) ** 2)
        petal = np.maximum(petal, np.clip(ring, 0.0, 1.0))

    # Lattice collar near top (v in [0.68, 0.76])
    collar_env = np.exp(-((v - 0.71) / 0.04) ** 2)
    lattice = (np.sin(2.0 * math.pi * 24.0 * u + 2.0 * math.pi * 12.0 * v) > 0.35).astype(np.float32)
    lattice = np.maximum(lattice, (np.sin(2.0 * math.pi * 24.0 * u - 2.0 * math.pi * 12.0 * v) > 0.35).astype(np.float32))
    cobalt = np.clip(np.maximum(cobalt, np.maximum(petal * 0.88, lattice * collar_env * 0.75)), 0.0, 1.0)

    # Blend ivory with deep Ming cobalt blue (26, 66, 152)
    r = np.clip(base_r * (1.0 - cobalt) + 28.0 * cobalt + noise, 0, 255).astype(np.uint8)
    g = np.clip(base_g * (1.0 - cobalt) + 70.0 * cobalt + noise, 0, 255).astype(np.uint8)
    b = np.clip(base_b * (1.0 - cobalt) + 158.0 * cobalt + noise, 0, 255).astype(np.uint8)
    Image.fromarray(np.stack([r, g, b], axis=-1), mode="RGB").filter(
        ImageFilter.GaussianBlur(radius=0.5)
    ).save(os.path.join(TEX_DIR, "porcelain_diffuse.png"))

    # Glossy porcelain specular map (slightly higher spec on glaze, subtle modulation on pigment)
    spec = np.clip(215.0 - 45.0 * cobalt + noise * 2.0, 120, 245).astype(np.uint8)
    Image.fromarray(np.stack([spec, spec, spec], axis=-1), mode="RGB").save(
        os.path.join(TEX_DIR, "porcelain_specular.png")
    )

    # 2. Carrara Marble (diffuse + specular) for pedestal
    # Multi-octave periodic domain-warped sine veins
    turb = np.zeros((size, size), dtype=np.float32)
    for freq, amp in [(2.0, 0.50), (4.0, 0.25), (8.0, 0.14), (16.0, 0.07), (32.0, 0.04)]:
        phase = rng.uniform(0, 2 * math.pi)
        turb += amp * np.sin(2 * math.pi * freq * (u * 0.7 + v * 0.9) + phase) * np.cos(
            2 * math.pi * freq * (u * 0.8 - v * 0.6) + phase * 1.3
        )
    vein = np.abs(np.sin(2.0 * math.pi * (2.0 * u + 1.5 * v) + 4.5 * turb))
    vein = np.power(vein, 0.28)  # sharp dark veins on creamy marble
    mr = np.clip(115.0 + 125.0 * vein + noise, 0, 255).astype(np.uint8)
    mg = np.clip(118.0 + 122.0 * vein + noise, 0, 255).astype(np.uint8)
    mb = np.clip(126.0 + 116.0 * vein + noise, 0, 255).astype(np.uint8)
    Image.fromarray(np.stack([mr, mg, mb], axis=-1), mode="RGB").save(
        os.path.join(TEX_DIR, "marble_diffuse.png")
    )
    mspec = np.clip(125.0 + 85.0 * vein, 90, 225).astype(np.uint8)
    Image.fromarray(np.stack([mspec, mspec, mspec], axis=-1), mode="RGB").save(
        os.path.join(TEX_DIR, "marble_specular.png")
    )

    # 3. Brushed Antique Brass (diffuse + specular)
    # Fine horizontal brushed streaks
    row_streaks = rng.normal(0.0, 1.0, (size, 1)).astype(np.float32)
    fine = rng.normal(0.0, 0.4, (size, size)).astype(np.float32)
    streak = 0.65 * row_streaks + 0.35 * np.sin(2.0 * math.pi * 40.0 * v) * 0.3 + fine * 0.25
    br = np.clip(212.0 + 18.0 * streak, 160, 245).astype(np.uint8)
    bg = np.clip(168.0 + 15.0 * streak, 120, 210).astype(np.uint8)
    bb = np.clip(78.0 + 10.0 * streak, 45, 115).astype(np.uint8)
    Image.fromarray(np.stack([br, bg, bb], axis=-1), mode="RGB").save(
        os.path.join(TEX_DIR, "brass_diffuse.png")
    )
    bsr = np.clip(240.0 + 14.0 * streak, 190, 255).astype(np.uint8)
    bsg = np.clip(210.0 + 14.0 * streak, 160, 245).astype(np.uint8)
    bsb = np.clip(135.0 + 12.0 * streak, 95, 180).astype(np.uint8)
    Image.fromarray(np.stack([bsr, bsg, bsb], axis=-1), mode="RGB").save(
        os.path.join(TEX_DIR, "brass_specular.png")
    )


# ---------------------------------------------------------------------------
# Geometry Mesh Primitives (verified outward CCW winding)
# ---------------------------------------------------------------------------
class MeshBuilder:
    def __init__(self, name, material):
        self.name = name
        self.material = material
        self.positions = []
        self.normals = []
        self.uvs = []
        self.triangles = []

    def add_lathe(self, profile_ry, radial_segs=72, v_scale=1.0, u_scale=1.0):
        """
        Revolve a 2D profile [(r0, y0), (r1, y1), ...] around the Y axis.
        Profile should go from bottom -> top so outward normals point away from Y axis.
        """
        prof = np.array(profile_ry, dtype=np.float64)
        n_p = len(prof)

        # Cumulative arc length for smooth V coordinates
        diffs = np.diff(prof, axis=0)
        seg_lens = np.sqrt(diffs[:, 0] ** 2 + diffs[:, 1] ** 2)
        cum_len = np.concatenate([[0.0], np.cumsum(seg_lens)])
        total_len = max(cum_len[-1], 1e-8)
        v_coords = (cum_len / total_len) * v_scale

        # 2D outward profile normals: tangent (dr, dy) -> outward normal (dy, -dr)
        tangents = np.zeros_like(prof)
        tangents[0] = prof[1] - prof[0]
        tangents[-1] = prof[-1] - prof[-2]
        for j in range(1, n_p - 1):
            t_prev = prof[j] - prof[j - 1]
            t_next = prof[j + 1] - prof[j]
            n1 = np.linalg.norm(t_prev)
            n2 = np.linalg.norm(t_next)
            if n1 > 1e-8:
                t_prev = t_prev / n1
            if n2 > 1e-8:
                t_next = t_next / n2
            tangents[j] = t_prev + t_next
        prof_normals = np.stack([tangents[:, 1], -tangents[:, 0]], axis=-1)
        norms = np.linalg.norm(prof_normals, axis=-1, keepdims=True)
        prof_normals = np.divide(prof_normals, np.maximum(norms, 1e-8))

        base_idx = len(self.positions)
        for i in range(radial_segs + 1):
            u = (i / radial_segs) * u_scale
            phi = (i / radial_segs) * 2.0 * math.pi
            cp = math.cos(phi)
            sp = math.sin(phi)
            for j in range(n_p):
                r, y = prof[j]
                nr, ny = prof_normals[j]
                x = r * cp
                z = -r * sp
                if r < 1e-6:
                    nx, n_y, nz = 0.0, (1.0 if ny >= 0 else -1.0), 0.0
                else:
                    nx, n_y, nz = nr * cp, ny, -nr * sp
                    nl = math.sqrt(nx * nx + n_y * n_y + nz * nz)
                    if nl > 1e-8:
                        nx, n_y, nz = nx / nl, n_y / nl, nz / nl
                self.positions.append((x, y, z))
                self.normals.append((nx, n_y, nz))
                self.uvs.append((u, v_coords[j]))

        for i in range(radial_segs):
            for j in range(n_p - 1):
                v00 = base_idx + i * n_p + j
                v10 = base_idx + (i + 1) * n_p + j
                v01 = base_idx + i * n_p + (j + 1)
                v11 = base_idx + (i + 1) * n_p + (j + 1)
                r0 = prof[j, 0]
                r1 = prof[j + 1, 0]
                if r0 > 1e-6 or r1 > 1e-6:
                    if r0 > 1e-6:
                        self.triangles.append((v00, v10, v11))
                    if r1 > 1e-6:
                        self.triangles.append((v00, v11, v01))

    def add_swept_tube(
        self,
        centers,
        radii_n,
        radii_b=None,
        radial_segs=32,
        closed_loop=False,
        cap_start=False,
        cap_end=False,
        flute_amp=0.0,
        flute_freq=0,
        flute_twist=0.0,
    ):
        """
        Sweep an elliptical/fluted cross-section along a 3D curve using Bishop parallel transport.
        Verified outward CCW winding.
        """
        pts = np.array(centers, dtype=np.float64)
        n_pts = len(pts)
        rn = np.array(radii_n, dtype=np.float64)
        rb = rn if radii_b is None else np.array(radii_b, dtype=np.float64)

        # Compute tangents
        tangents = np.zeros_like(pts)
        if closed_loop:
            for k in range(n_pts):
                t = pts[(k + 1) % n_pts] - pts[(k - 1) % n_pts]
                tangents[k] = t / max(np.linalg.norm(t), 1e-9)
        else:
            tangents[0] = pts[1] - pts[0]
            tangents[-1] = pts[-1] - pts[-2]
            for k in range(1, n_pts - 1):
                tangents[k] = pts[k + 1] - pts[k - 1]
            for k in range(n_pts):
                tangents[k] /= max(np.linalg.norm(tangents[k]), 1e-9)

        # Initial frame (T0, N0, B0)
        t0 = tangents[0]
        ref = np.array([0.0, 0.0, 1.0]) if abs(t0[2]) < 0.85 else np.array([1.0, 0.0, 0.0])
        n0 = np.cross(ref, t0)
        n0 /= np.linalg.norm(n0)
        b0 = np.cross(t0, n0)

        normals_f = np.zeros_like(pts)
        binormals_f = np.zeros_like(pts)
        normals_f[0] = n0
        binormals_f[0] = b0

        # Parallel transport along curve
        for k in range(1, n_pts):
            t_prev = tangents[k - 1]
            t_curr = tangents[k]
            axis = np.cross(t_prev, t_curr)
            sin_a = np.linalg.norm(axis)
            cos_a = np.clip(np.dot(t_prev, t_curr), -1.0, 1.0)
            if sin_a > 1e-8:
                axis /= sin_a
                angle = math.atan2(sin_a, cos_a)
                # Rodrigues rotation of previous N
                n_prev = normals_f[k - 1]
                n_curr = (
                    n_prev * math.cos(angle)
                    + np.cross(axis, n_prev) * math.sin(angle)
                    + axis * np.dot(axis, n_prev) * (1.0 - math.cos(angle))
                )
            else:
                n_curr = normals_f[k - 1]
            n_curr = n_curr - np.dot(n_curr, t_curr) * t_curr
            n_curr /= max(np.linalg.norm(n_curr), 1e-9)
            normals_f[k] = n_curr
            binormals_f[k] = np.cross(t_curr, n_curr)

        # If closed loop, distribute closing twist evenly so seam matches seamlessly
        if closed_loop:
            t_end = tangents[-1]
            t_start = tangents[0]
            axis = np.cross(t_end, t_start)
            sin_a = np.linalg.norm(axis)
            cos_a = np.clip(np.dot(t_end, t_start), -1.0, 1.0)
            n_last = normals_f[-1]
            if sin_a > 1e-8:
                axis /= sin_a
                angle = math.atan2(sin_a, cos_a)
                n_last = (
                    n_last * math.cos(angle)
                    + np.cross(axis, n_last) * math.sin(angle)
                    + axis * np.dot(axis, n_last) * (1.0 - math.cos(angle))
                )
            twist_err = math.atan2(np.dot(n_last, binormals_f[0]), np.dot(n_last, normals_f[0]))
            for k in range(n_pts):
                a = -twist_err * (k / n_pts)
                ca, sa = math.cos(a), math.sin(a)
                nk = normals_f[k] * ca + binormals_f[k] * sa
                bk = -normals_f[k] * sa + binormals_f[k] * ca
                normals_f[k] = nk
                binormals_f[k] = bk

        n_rings = n_pts + (1 if closed_loop else 0)
        base_idx = len(self.positions)

        # Precompute ring vertices
        grid_pos = np.zeros((n_rings, radial_segs + 1, 3), dtype=np.float64)
        for k in range(n_rings):
            idx = k % n_pts
            u_param = k / (n_rings - 1) if n_rings > 1 else 0.0
            c = pts[idx]
            nf = normals_f[idx]
            bf = binormals_f[idx]
            r_n = rn[idx]
            r_b = rb[idx]
            for j in range(radial_segs + 1):
                theta = (j / radial_segs) * 2.0 * math.pi
                flute = 1.0
                if flute_amp != 0.0 and flute_freq > 0:
                    flute = 1.0 + flute_amp * math.sin(
                        flute_freq * theta + flute_twist * 2.0 * math.pi * u_param
                    )
                local_n = r_n * flute * math.cos(theta)
                local_b = r_b * flute * math.sin(theta)
                grid_pos[k, j] = c + local_n * nf + local_b * bf

        # Compute smooth vertex normals from finite differences of grid_pos
        for k in range(n_rings):
            u_param = k / max(n_rings - 1, 1)
            k_prev = (k - 1) % n_pts if closed_loop else max(k - 1, 0)
            k_next = (k + 1) % n_pts if closed_loop else min(k + 1, n_rings - 1)
            for j in range(radial_segs + 1):
                v_param = j / radial_segs
                j_prev = (j - 1) % radial_segs
                j_next = (j + 1) % radial_segs
                dp_du = grid_pos[k_next, j] - grid_pos[k_prev, j]
                dp_dv = grid_pos[k, j_next] - grid_pos[k, j_prev]
                # Outward normal = dP/dtheta x dP/dt
                nrm = np.cross(dp_dv, dp_du)
                nl = np.linalg.norm(nrm)
                if nl > 1e-9:
                    nrm /= nl
                else:
                    nrm = grid_pos[k, j] - pts[k % n_pts]
                    nrm /= max(np.linalg.norm(nrm), 1e-9)
                self.positions.append(tuple(grid_pos[k, j]))
                self.normals.append(tuple(nrm))
                self.uvs.append((u_param * 2.0, v_param))

        stride = radial_segs + 1
        for k in range(n_rings - 1):
            for j in range(radial_segs):
                v00 = base_idx + k * stride + j
                v10 = base_idx + (k + 1) * stride + j
                v01 = base_idx + k * stride + (j + 1)
                v11 = base_idx + (k + 1) * stride + (j + 1)
                # Verified outward CCW: (v00, v01, v11) and (v00, v11, v10)
                self.triangles.append((v00, v01, v11))
                self.triangles.append((v00, v11, v10))

        # Optional end caps
        if cap_start and not closed_loop:
            c_idx = len(self.positions)
            n_cap = tuple(-tangents[0])
            self.positions.append(tuple(pts[0]))
            self.normals.append(n_cap)
            self.uvs.append((0.5, 0.5))
            ring_start = len(self.positions)
            for j in range(radial_segs + 1):
                self.positions.append(tuple(grid_pos[0, j]))
                self.normals.append(n_cap)
                self.uvs.append((0.5, 0.5))
            for j in range(radial_segs):
                self.triangles.append((c_idx, ring_start + j + 1, ring_start + j))

        if cap_end and not closed_loop:
            c_idx = len(self.positions)
            n_cap = tuple(tangents[-1])
            self.positions.append(tuple(pts[-1]))
            self.normals.append(n_cap)
            self.uvs.append((0.5, 0.5))
            ring_end = len(self.positions)
            for j in range(radial_segs + 1):
                self.positions.append(tuple(grid_pos[-1, j]))
                self.normals.append(n_cap)
                self.uvs.append((0.5, 0.5))
            for j in range(radial_segs):
                self.triangles.append((c_idx, ring_end + j, ring_end + j + 1))

    def add_sphere(self, center, radius, stacks=24, slices=36):
        cx, cy, cz = center
        prof = []
        for i in range(stacks + 1):
            theta = -0.5 * math.pi + math.pi * (i / stacks)
            prof.append((radius * math.cos(theta), cy + radius * math.sin(theta)))
        start_v = len(self.positions)
        self.add_lathe(prof, radial_segs=slices)
        if cx != 0.0 or cz != 0.0:
            for k in range(start_v, len(self.positions)):
                x, y, z = self.positions[k]
                self.positions[k] = (x + cx, y, z + cz)


def eval_cubic_bezier(p0, p1, p2, p3, n_samples):
    ts = np.linspace(0.0, 1.0, n_samples)
    p0, p1, p2, p3 = map(lambda p: np.array(p, dtype=np.float64), (p0, p1, p2, p3))
    pts = []
    for t in ts:
        mt = 1.0 - t
        p = (mt ** 3) * p0 + 3 * (mt ** 2) * t * p1 + 3 * mt * (t ** 2) * p2 + (t ** 3) * p3
        pts.append(p)
    return np.array(pts)


# ---------------------------------------------------------------------------
# Model 1: Porcelain & Brass Teapot on Marble Pedestal (OBJ + MTL + PNG)
# ---------------------------------------------------------------------------
def generate_teapot_obj():
    pedestal_y = 0.42  # top surface of marble pedestal

    # 1. Marble Pedestal (stepped circular plinth)
    pedestal = MeshBuilder("MarblePedestal", "CarraraMarble")
    ped_prof = [
        (0.0, 0.0),
        (1.32, 0.0),
        (1.32, 0.11),
        (1.24, 0.14),
        (1.18, 0.17),
        (1.16, 0.28),
        (1.22, 0.34),
        (1.18, 0.40),
        (1.12, pedestal_y),
        (0.0, pedestal_y),
    ]
    pedestal.add_lathe(ped_prof, radial_segs=72, v_scale=1.0, u_scale=2.0)

    # 2. Brass Trim Rings on Pedestal & Teapot Collar/Finial
    brass = MeshBuilder("BrassAccents", "BrushedBrass")
    # Pedestal collar ring
    ring_prof = []
    for k in range(17):
        a = -0.5 * math.pi + math.pi * (k / 16.0)
        ring_prof.append((1.22 + 0.035 * math.cos(a), 0.35 + 0.035 * math.sin(a)))
    brass.add_lathe(ring_prof, radial_segs=72)
    # Teapot neck brass collar
    neck_ring = []
    for k in range(17):
        a = -0.5 * math.pi + math.pi * (k / 16.0)
        neck_ring.append((0.54 + 0.032 * math.cos(a), pedestal_y + 1.18 + 0.032 * math.sin(a)))
    brass.add_lathe(neck_ring, radial_segs=72)
    # Lid brass finial knob
    finial_prof = [
        (0.0, pedestal_y + 1.46),
        (0.11, pedestal_y + 1.47),
        (0.08, pedestal_y + 1.53),
        (0.15, pedestal_y + 1.60),
        (0.16, pedestal_y + 1.66),
        (0.12, pedestal_y + 1.72),
        (0.05, pedestal_y + 1.755),
        (0.0, pedestal_y + 1.765),
    ]
    brass.add_lathe(finial_prof, radial_segs=48)

    # 3. Porcelain Teapot Body (smooth cubic Bézier silhouette)
    body = MeshBuilder("PorcelainBody", "QinghuaPorcelain")
    seg1 = eval_cubic_bezier((0.0, 0.0), (0.58, 0.0), (0.64, 0.02), (0.66, 0.12), 14)
    seg2 = eval_cubic_bezier((0.66, 0.12), (0.98, 0.25), (1.06, 0.68), (0.92, 0.96), 28)
    seg3 = eval_cubic_bezier((0.92, 0.96), (0.82, 1.12), (0.60, 1.15), (0.54, 1.18), 16)
    seg4 = eval_cubic_bezier((0.54, 1.18), (0.51, 1.24), (0.57, 1.27), (0.55, 1.29), 8)
    seg5 = eval_cubic_bezier((0.55, 1.29), (0.49, 1.29), (0.48, 1.22), (0.48, 1.12), 8)
    body_pts = np.vstack([seg1, seg2[1:], seg3[1:], seg4[1:], seg5[1:]])
    body_prof = [(max(0.0, float(p[0])), pedestal_y + float(p[1])) for p in body_pts]
    body.add_lathe(body_prof, radial_segs=84, v_scale=1.0, u_scale=1.0)

    # 4. Porcelain Domed Lid
    lid = MeshBuilder("PorcelainLid", "QinghuaPorcelain")
    lid_curve = eval_cubic_bezier((0.52, 1.22), (0.50, 1.38), (0.28, 1.46), (0.0, 1.48), 22)
    lid_prof = [(max(0.0, float(p[0])), pedestal_y + float(p[1])) for p in lid_curve]
    lid.add_lathe(lid_prof, radial_segs=72, v_scale=0.35, u_scale=1.0)

    # 5. Sculpted S-curve Spout (Porcelain + Brass lip tip)
    spout = MeshBuilder("PorcelainSpout", "QinghuaPorcelain")
    spout_curve = eval_cubic_bezier(
        (0.76, pedestal_y + 0.36, 0.0),
        (1.26, pedestal_y + 0.42, 0.0),
        (1.18, pedestal_y + 1.05, 0.0),
        (1.56, pedestal_y + 1.24, 0.0),
        36,
    )
    t_s = np.linspace(0.0, 1.0, len(spout_curve))
    spout_rn = 0.24 * (1.0 - 0.62 * t_s) + 0.018 * np.sin(math.pi * t_s)
    spout_rb = 0.21 * (1.0 - 0.60 * t_s) + 0.015 * np.sin(math.pi * t_s)
    spout.add_swept_tube(spout_curve, spout_rn, spout_rb, radial_segs=36, cap_end=False)

    # Brass pouring tip ring
    tip_dir = spout_curve[-1] - spout_curve[-2]
    tip_dir /= np.linalg.norm(tip_dir)
    tip_pts = np.array([spout_curve[-1] - 0.02 * tip_dir, spout_curve[-1] + 0.045 * tip_dir])
    brass.add_swept_tube(tip_pts, [spout_rn[-1] * 1.08, spout_rn[-1] * 1.15],
                         [spout_rb[-1] * 1.08, spout_rb[-1] * 1.15], radial_segs=36, cap_end=True)

    # 6. Swept Ear Handle (Porcelain with subtle brass ferrule rings)
    handle = MeshBuilder("PorcelainHandle", "QinghuaPorcelain")
    h1 = eval_cubic_bezier(
        (-0.68, pedestal_y + 1.02, 0.0),
        (-1.46, pedestal_y + 1.18, 0.0),
        (-1.54, pedestal_y + 0.62, 0.0),
        (-1.26, pedestal_y + 0.40, 0.0),
        28,
    )
    h2 = eval_cubic_bezier(
        (-1.26, pedestal_y + 0.40, 0.0),
        (-1.08, pedestal_y + 0.28, 0.0),
        (-0.96, pedestal_y + 0.30, 0.0),
        (-0.74, pedestal_y + 0.32, 0.0),
        16,
    )
    handle_curve = np.vstack([h1, h2[1:]])
    t_h = np.linspace(0.0, 1.0, len(handle_curve))
    h_rn = 0.088 + 0.024 * np.sin(math.pi * t_h)
    h_rb = 0.062 + 0.016 * np.sin(math.pi * t_h)
    handle.add_swept_tube(handle_curve, h_rn, h_rb, radial_segs=32)

    meshes = [pedestal, brass, body, lid, spout, handle]

    # Write MTL file
    mtl_path = os.path.join(MODELS_DIR, "classic_teapot.mtl")
    with open(mtl_path, "w", encoding="utf-8") as f:
        f.write("# Multi-material definition for Classic Porcelain & Brass Teapot\n\n")
        f.write("newmtl QinghuaPorcelain\n")
        f.write("Ka 0.12 0.12 0.14\n")
        f.write("Kd 0.96 0.96 0.98\n")
        f.write("Ks 0.85 0.85 0.90\n")
        f.write("Ns 96.0\n")
        f.write("d 1.0\n")
        f.write("illum 2\n")
        f.write("map_Kd textures/porcelain_diffuse.png\n")
        f.write("map_Ks textures/porcelain_specular.png\n\n")

        f.write("newmtl BrushedBrass\n")
        f.write("Ka 0.18 0.14 0.06\n")
        f.write("Kd 0.92 0.76 0.36\n")
        f.write("Ks 0.95 0.84 0.52\n")
        f.write("Ns 128.0\n")
        f.write("d 1.0\n")
        f.write("illum 2\n")
        f.write("map_Kd textures/brass_diffuse.png\n")
        f.write("map_Ks textures/brass_specular.png\n\n")

        f.write("newmtl CarraraMarble\n")
        f.write("Ka 0.15 0.15 0.16\n")
        f.write("Kd 0.90 0.90 0.92\n")
        f.write("Ks 0.55 0.55 0.60\n")
        f.write("Ns 48.0\n")
        f.write("d 1.0\n")
        f.write("illum 2\n")
        f.write("map_Kd textures/marble_diffuse.png\n")
        f.write("map_Ks textures/marble_specular.png\n")

    # Write OBJ file
    obj_path = os.path.join(MODELS_DIR, "classic_teapot.obj")
    total_tris = 0
    with open(obj_path, "w", encoding="utf-8") as f:
        f.write("# Classic Porcelain & Brass Teapot on Carrara Marble Pedestal\n")
        f.write("mtllib classic_teapot.mtl\n\n")
        v_offset = 1
        for m in meshes:
            f.write(f"o {m.name}\n")
            f.write(f"g {m.name}\n")
            f.write(f"usemtl {m.material}\n")
            for x, y, z in m.positions:
                f.write(f"v {x:.6f} {y:.6f} {z:.6f}\n")
            for u, v in m.uvs:
                f.write(f"vt {u:.6f} {v:.6f}\n")
            for nx, ny, nz in m.normals:
                f.write(f"vn {nx:.6f} {ny:.6f} {nz:.6f}\n")
            for a, b, c in m.triangles:
                ia, ib, ic = a + v_offset, b + v_offset, c + v_offset
                f.write(f"f {ia}/{ia}/{ia} {ib}/{ib}/{ib} {ic}/{ic}/{ic}\n")
            v_offset += len(m.positions)
            total_tris += len(m.triangles)
            f.write("\n")
    print(f"[OBJ] Generated {obj_path} ({total_tris} triangles, {len(meshes)} sub-meshes)")


# ---------------------------------------------------------------------------
# STL Writers (Binary & ASCII)
# ---------------------------------------------------------------------------
def write_binary_stl(path, meshes, header_text="Generated by ModelViewer"):
    all_tris = []
    for m in meshes:
        pos = m.positions
        for a, b, c in m.triangles:
            p0 = np.array(pos[a], dtype=np.float32)
            p1 = np.array(pos[b], dtype=np.float32)
            p2 = np.array(pos[c], dtype=np.float32)
            n = np.cross(p1 - p0, p2 - p0)
            nl = np.linalg.norm(n)
            if nl > 1e-10:
                n /= nl
            else:
                n = np.array([0.0, 1.0, 0.0], dtype=np.float32)
            all_tris.append((n, p0, p1, p2))

    header = header_text.encode("ascii", errors="ignore")[:80].ljust(80, b"\x00")
    with open(path, "wb") as f:
        f.write(header)
        f.write(struct.pack("<I", len(all_tris)))
        for n, p0, p1, p2 in all_tris:
            f.write(
                struct.pack(
                    "<12fH",
                    float(n[0]), float(n[1]), float(n[2]),
                    float(p0[0]), float(p0[1]), float(p0[2]),
                    float(p1[0]), float(p1[1]), float(p1[2]),
                    float(p2[0]), float(p2[1]), float(p2[2]),
                    0,
                )
            )
    print(f"[STL-Binary] Generated {path} ({len(all_tris)} triangles)")


def write_ascii_stl(path, meshes, solid_name="PlanetaryGearAssembly"):
    tri_count = 0
    with open(path, "w", encoding="ascii") as f:
        f.write(f"solid {solid_name}\n")
        for m in meshes:
            pos = m.positions
            for a, b, c in m.triangles:
                p0 = np.array(pos[a], dtype=np.float64)
                p1 = np.array(pos[b], dtype=np.float64)
                p2 = np.array(pos[c], dtype=np.float64)
                n = np.cross(p1 - p0, p2 - p0)
                nl = np.linalg.norm(n)
                if nl > 1e-10:
                    n /= nl
                else:
                    n = np.array([0.0, 1.0, 0.0])
                f.write(f"  facet normal {n[0]:.6e} {n[1]:.6e} {n[2]:.6e}\n")
                f.write("    outer loop\n")
                f.write(f"      vertex {p0[0]:.6e} {p0[1]:.6e} {p0[2]:.6e}\n")
                f.write(f"      vertex {p1[0]:.6e} {p1[1]:.6e} {p1[2]:.6e}\n")
                f.write(f"      vertex {p2[0]:.6e} {p2[1]:.6e} {p2[2]:.6e}\n")
                f.write("    endloop\n")
                f.write("  endfacet\n")
                tri_count += 1
        f.write(f"endsolid {solid_name}\n")
    print(f"[STL-ASCII] Generated {path} ({tri_count} triangles)")


# ---------------------------------------------------------------------------
# Model 2: Sculptural Fluted Torus Knot (Binary STL)
# ---------------------------------------------------------------------------
def generate_trefoil_stl():
    # (p=3, q=5) Torus knot with helical sculpted fluting
    n_samples = 360
    p, q = 3, 5
    R_maj = 1.05
    r_min = 0.42
    pts = []
    for k in range(n_samples):
        t = (k / n_samples) * 2.0 * math.pi
        rad = R_maj + r_min * math.cos(q * t)
        x = rad * math.cos(p * t)
        z = rad * math.sin(p * t)
        y = r_min * math.sin(q * t) + 1.15
        pts.append((x, y, z))

    knot = MeshBuilder("FlutedTorusKnot", "Default")
    radii = np.full(n_samples, 0.165, dtype=np.float64)
    knot.add_swept_tube(
        pts,
        radii,
        radial_segs=36,
        closed_loop=True,
        flute_amp=0.14,
        flute_freq=8,
        flute_twist=5.0,
    )

    # Sculpted display base ring
    base = MeshBuilder("SculptureBase", "Default")
    base_prof = [
        (0.0, 0.0),
        (1.05, 0.0),
        (1.05, 0.09),
        (0.95, 0.16),
        (0.42, 0.22),
        (0.32, 0.56),
        (0.24, 0.72),
        (0.0, 0.74),
    ]
    base.add_lathe(base_prof, radial_segs=64)

    stl_path = os.path.join(MODELS_DIR, "trefoil_sculpture.stl")
    write_binary_stl(stl_path, [knot, base], "Fluted (3,5) Torus Knot Sculpture - Binary STL")


# ---------------------------------------------------------------------------
# Model 3: Celestial Armillary / Clockwork Orrery (3DS via glTF + assimp export)
# ---------------------------------------------------------------------------
def build_torus_mesh(name, material, R, r, major_segs=64, minor_segs=24):
    m = MeshBuilder(name, material)
    pts = []
    for k in range(major_segs):
        t = (k / major_segs) * 2.0 * math.pi
        pts.append((R * math.cos(t), 0.0, R * math.sin(t)))
    m.add_swept_tube(pts, np.full(major_segs, r), radial_segs=minor_segs, closed_loop=True)
    return m


def build_cylinder_mesh(name, material, radius, height, segs=24):
    m = MeshBuilder(name, material)
    prof = [
        (0.0, -height * 0.5),
        (radius, -height * 0.5),
        (radius, height * 0.5),
        (0.0, height * 0.5),
    ]
    m.add_lathe(prof, radial_segs=segs)
    return m


def mat4_translate(tx, ty, tz):
    m = np.eye(4, dtype=np.float64)
    m[0, 3], m[1, 3], m[2, 3] = tx, ty, tz
    return m


def mat4_rotate_xyz(rx_deg, ry_deg, rz_deg):
    rx, ry, rz = map(math.radians, (rx_deg, ry_deg, rz_deg))
    cx, sx = math.cos(rx), math.sin(rx)
    cy, sy = math.cos(ry), math.sin(ry)
    cz, sz = math.cos(rz), math.sin(rz)
    Rx = np.array([[1, 0, 0, 0], [0, cx, -sx, 0], [0, sx, cx, 0], [0, 0, 0, 1]], dtype=np.float64)
    Ry = np.array([[cy, 0, sy, 0], [0, 1, 0, 0], [-sy, 0, cy, 0], [0, 0, 0, 1]], dtype=np.float64)
    Rz = np.array([[cz, -sz, 0, 0], [sz, cz, 0, 0], [0, 0, 1, 0], [0, 0, 0, 1]], dtype=np.float64)
    return Rz @ Ry @ Rx


def mat4_to_trs(m):
    """Decompose a rigid (translation + rotation) 4x4 matrix into glTF [tx,ty,tz] and [qx,qy,qz,qw]."""
    t = [float(m[0, 3]), float(m[1, 3]), float(m[2, 3])]
    R = m[:3, :3]
    tr = R[0, 0] + R[1, 1] + R[2, 2]
    if tr > 0.0:
        s = math.sqrt(tr + 1.0) * 2.0
        w = 0.25 * s
        x = (R[2, 1] - R[1, 2]) / s
        y = (R[0, 2] - R[2, 0]) / s
        z = (R[1, 0] - R[0, 1]) / s
    elif R[0, 0] > R[1, 1] and R[0, 0] > R[2, 2]:
        s = math.sqrt(1.0 + R[0, 0] - R[1, 1] - R[2, 2]) * 2.0
        w = (R[2, 1] - R[1, 2]) / s
        x = 0.25 * s
        y = (R[0, 1] + R[1, 0]) / s
        z = (R[0, 2] + R[2, 0]) / s
    elif R[1, 1] > R[2, 2]:
        s = math.sqrt(1.0 + R[1, 1] - R[0, 0] - R[2, 2]) * 2.0
        w = (R[0, 2] - R[2, 0]) / s
        x = (R[0, 1] + R[1, 0]) / s
        y = 0.25 * s
        z = (R[1, 2] + R[2, 1]) / s
    else:
        s = math.sqrt(1.0 + R[2, 2] - R[0, 0] - R[1, 1]) * 2.0
        w = (R[1, 0] - R[0, 1]) / s
        x = (R[0, 2] + R[2, 0]) / s
        y = (R[1, 2] + R[2, 1]) / s
        z = 0.25 * s
    return t, [float(x), float(y), float(z), float(w)]


def generate_orrery_3ds():
    """
    Build a multi-part Celestial Armillary / Clockwork Orrery with genuine node transforms
    in 3DS native Z-up coordinates (Assimp's 3DS importer converts Z-up -> Y-up via root -90 deg X),
    exported to true Autodesk .3ds via Assimp.
    """
    materials_spec = [
        ("PolishedGold", [0.92, 0.72, 0.24, 1.0], 0.22),
        ("AntiqueCopper", [0.78, 0.42, 0.24, 1.0], 0.30),
        ("CelestialCobalt", [0.16, 0.42, 0.84, 1.0], 0.28),
        ("IvoryMarble", [0.80, 0.77, 0.72, 1.0], 0.35),
        ("SunAmber", [1.00, 0.62, 0.14, 1.0], 0.18),
        ("JadePlanet", [0.20, 0.76, 0.54, 1.0], 0.26),
    ]
    mat_idx = {name: i for i, (name, _, _) in enumerate(materials_spec)}

    # Build reusable parts at local origin
    stand = MeshBuilder("PedestalStand", "IvoryMarble")
    stand_prof = [
        (0.0, 0.0), (0.98, 0.0), (0.98, 0.10), (0.86, 0.18), (0.68, 0.24),
        (0.26, 0.32), (0.15, 0.48), (0.20, 0.62), (0.14, 0.76), (0.30, 0.86), (0.0, 0.88),
    ]
    stand.add_lathe(stand_prof, radial_segs=56)

    cradle_arc = build_torus_mesh("OuterMeridianRing", "PolishedGold", 1.15, 0.058, 64, 22)
    ecliptic_ring = build_torus_mesh("EclipticBand", "AntiqueCopper", 0.98, 0.050, 64, 22)
    equator_ring = build_torus_mesh("EquatorRing", "PolishedGold", 0.82, 0.042, 56, 20)
    inner_ring = build_torus_mesh("InnerOrbitRing", "CelestialCobalt", 0.64, 0.034, 48, 18)

    sun_sphere = MeshBuilder("CentralSun", "SunAmber")
    sun_sphere.add_sphere((0.0, 0.0, 0.0), 0.27, stacks=24, slices=36)

    planet_blue = MeshBuilder("BluePlanet", "CelestialCobalt")
    planet_blue.add_sphere((0.0, 0.0, 0.0), 0.125, stacks=18, slices=28)

    planet_jade = MeshBuilder("JadePlanet", "JadePlanet")
    planet_jade.add_sphere((0.0, 0.0, 0.0), 0.10, stacks=18, slices=28)

    planet_ring = build_torus_mesh("SaturnRing", "PolishedGold", 0.20, 0.018, 40, 14)
    axis_rod = build_cylinder_mesh("PolarAxisRod", "PolishedGold", 0.026, 2.58, 20)
    arm_rod = build_cylinder_mesh("PlanetArm", "AntiqueCopper", 0.020, 0.82, 16)

    mesh_list = [
        stand, cradle_arc, ecliptic_ring, equator_ring, inner_ring,
        sun_sphere, planet_blue, planet_jade, planet_ring, axis_rod, arm_rod,
    ]

    def transform_mesh_inplace(m, mat):
        R = mat[:3, :3]
        t = mat[:3, 3]
        pos = np.array(m.positions, dtype=np.float64)
        nrm = np.array(m.normals, dtype=np.float64)
        pos_t = pos @ R.T + t
        nrm_t = nrm @ R.T
        norms = np.linalg.norm(nrm_t, axis=-1, keepdims=True)
        nrm_t = np.divide(nrm_t, np.maximum(norms, 1e-9))
        m.positions = [tuple(p) for p in pos_t]
        m.normals = [tuple(n) for n in nrm_t]

    # Compose exact Y-up transforms, then pre-rotate orientations into 3DS native Z-up space
    # while preserving clean pure-translation node transforms so Assimp's 3DS exporter/importer
    # keeps every concentric ring, planet, axis, and pedestal 100% aligned!
    R_yup_to_3ds = mat4_rotate_xyz(90.0, 0.0, 0.0)
    armillary_center_yup = np.array([0.0, 2.02, 0.0], dtype=np.float64)
    R_arm = mat4_rotate_xyz(10.0, 18.0, 0.0)
    R_inner = R_arm @ mat4_rotate_xyz(52.0, -28.0, 14.0)
    R_carrier = R_arm @ mat4_rotate_xyz(16.0, 42.0, 0.0)

    blue_offset_yup = (R_inner[:3, :3] @ np.array([0.64, 0.0, 0.0])) + armillary_center_yup
    jade_offset_yup = (R_carrier[:3, :3] @ np.array([0.82, 0.0, 0.0])) + armillary_center_yup
    spoke_offset_yup = (R_carrier[:3, :3] @ np.array([0.41, 0.0, 0.0])) + armillary_center_yup

    # Apply local orientations in 3DS Z-up space; keep per-node translations in the glTF/3DS scene graph
    part_specs = [
        ("PedestalNode", 0, np.eye(4), np.array([0.0, 0.0, 0.0])),
        ("OuterMeridian", 1, R_arm @ mat4_rotate_xyz(90.0, 0.0, 0.0), armillary_center_yup),
        ("EclipticNode", 2, R_arm @ mat4_rotate_xyz(26.0, 0.0, 18.0), armillary_center_yup),
        ("EquatorNode", 3, R_arm @ mat4_rotate_xyz(-34.0, 24.0, 0.0), armillary_center_yup),
        ("InnerOrbitNode", 4, R_inner, armillary_center_yup),
        ("SunNode", 5, R_arm, armillary_center_yup),
        ("BluePlanetNode", 6, R_inner @ mat4_rotate_xyz(24.0, 0.0, 12.0), blue_offset_yup),
        ("JadePlanetNode", 7, R_carrier, jade_offset_yup),
        ("PlanetRingNode", 8, R_inner @ mat4_rotate_xyz(24.0, 0.0, 12.0), blue_offset_yup),
        ("PolarAxisNode", 9, R_arm @ mat4_rotate_xyz(0.0, 0.0, 23.5), armillary_center_yup),
        ("SpokeNode", 10, R_carrier @ mat4_rotate_xyz(0.0, 0.0, 90.0), spoke_offset_yup),
    ]

    for _, m_i, R_local, _ in part_specs:
        transform_mesh_inplace(mesh_list[m_i], R_yup_to_3ds @ R_local)

    # Pack all mesh buffers into a single binary buffer for glTF 2.0
    bin_data = bytearray()
    buffer_views = []
    accessors = []
    gltf_meshes = []

    def append_buffer(arr_bytes, target):
        while len(bin_data) % 4 != 0:
            bin_data.append(0)
        offset = len(bin_data)
        bin_data.extend(arr_bytes)
        bv_idx = len(buffer_views)
        buffer_views.append({
            "buffer": 0,
            "byteOffset": offset,
            "byteLength": len(arr_bytes),
            "target": target,
        })
        return bv_idx

    for m in mesh_list:
        pos = np.array(m.positions, dtype=np.float32)
        nrm = np.array(m.normals, dtype=np.float32)
        idx = np.array(m.triangles, dtype=np.uint32).reshape(-1)

        bv_pos = append_buffer(pos.tobytes(), 34962)
        bv_nrm = append_buffer(nrm.tobytes(), 34962)
        bv_idx = append_buffer(idx.tobytes(), 34963)

        acc_pos = len(accessors)
        accessors.append({
            "bufferView": bv_pos,
            "componentType": 5126,
            "count": len(pos),
            "type": "VEC3",
            "min": pos.min(axis=0).tolist(),
            "max": pos.max(axis=0).tolist(),
        })
        acc_nrm = len(accessors)
        accessors.append({
            "bufferView": bv_nrm,
            "componentType": 5126,
            "count": len(nrm),
            "type": "VEC3",
        })
        acc_idx = len(accessors)
        accessors.append({
            "bufferView": bv_idx,
            "componentType": 5125,
            "count": len(idx),
            "type": "SCALAR",
        })

        gltf_meshes.append({
            "name": m.name,
            "primitives": [{
                "attributes": {"POSITION": acc_pos, "NORMAL": acc_nrm},
                "indices": acc_idx,
                "material": mat_idx[m.material],
            }],
        })

    # Scene nodes with pure Z-up translations under OrreryRoot
    # (Assimp's 3DS exporter writes node translation as inverse pivot offset; negate to match import)
    nodes = [{"name": "OrreryRoot", "children": list(range(1, 1 + len(part_specs)))}]
    for name, m_i, _, t_yup in part_specs:
        t_3ds = -(R_yup_to_3ds[:3, :3] @ t_yup)
        nodes.append({
            "name": name,
            "mesh": m_i,
            "translation": [float(t_3ds[0]), float(t_3ds[1]), float(t_3ds[2])],
        })

    gltf_materials = []
    for name, rgba, rough in materials_spec:
        gltf_materials.append({
            "name": name,
            "pbrMetallicRoughness": {
                "baseColorFactor": rgba,
                "metallicFactor": 0.4,
                "roughnessFactor": rough,
            },
        })

    with tempfile.TemporaryDirectory() as tmpdir:
        bin_name = "orrery.bin"
        bin_path = os.path.join(tmpdir, bin_name)
        with open(bin_path, "wb") as f:
            f.write(bin_data)

        gltf = {
            "asset": {"version": "2.0", "generator": "ModelViewer Generator"},
            "scene": 0,
            "scenes": [{"nodes": [0]}],
            "nodes": nodes,
            "meshes": gltf_meshes,
            "materials": gltf_materials,
            "buffers": [{"uri": bin_name, "byteLength": len(bin_data)}],
            "bufferViews": buffer_views,
            "accessors": accessors,
        }
        gltf_path = os.path.join(tmpdir, "orrery.gltf")
        with open(gltf_path, "w", encoding="utf-8") as f:
            json.dump(gltf, f)

        out_3ds = os.path.join(MODELS_DIR, "clockwork_orrery.3ds")
        res = subprocess.run(
            ["assimp", "export", gltf_path, out_3ds],
            capture_output=True,
            text=True,
            check=True,
        )
        print(f"[3DS] Exported {out_3ds} via Assimp ({len(mesh_list)} meshes, {len(nodes)} hierarchy nodes)")
        if res.stderr.strip():
            print("  assimp stderr:", res.stderr.strip())


# ---------------------------------------------------------------------------
# Model 4: Mechanical Planetary Spur Gear Assembly (ASCII STL)
# ---------------------------------------------------------------------------
def build_spur_gear(name, n_teeth, pitch_r, thickness, bore_r, cx=0.0, cz=0.0, phase=0.0):
    """Build an extruded involute-profile spur gear centered at (cx, 0, cz) with flat faces & beveled teeth."""
    m = MeshBuilder(name, "Default")
    module = (2.0 * pitch_r) / n_teeth
    r_add = pitch_r + 0.90 * module
    r_ded = max(bore_r + 0.05, pitch_r - 1.15 * module)

    # Generate 2D outer tooth contour (CCW in XZ plane, i.e., increasing angle in (cos, -sin))
    samples_per_tooth = 12
    n_outer = n_teeth * samples_per_tooth
    outer_pts = []
    for k in range(n_outer):
        tooth_frac = (k % samples_per_tooth) / samples_per_tooth
        ang = phase + (k / n_outer) * 2.0 * math.pi
        # Trapezoidal/involute-like smooth tooth profile
        if tooth_frac < 0.20:
            r = r_ded
        elif tooth_frac < 0.35:
            t = (tooth_frac - 0.20) / 0.15
            r = r_ded + (r_add - r_ded) * (3 * t * t - 2 * t * t * t)
        elif tooth_frac < 0.65:
            r = r_add
        elif tooth_frac < 0.80:
            t = (tooth_frac - 0.65) / 0.15
            r = r_add - (r_add - r_ded) * (3 * t * t - 2 * t * t * t)
        else:
            r = r_ded
        outer_pts.append((cx + r * math.cos(ang), cz - r * math.sin(ang)))

    inner_pts = []
    for k in range(n_outer):
        ang = phase + (k / n_outer) * 2.0 * math.pi
        inner_pts.append((cx + bore_r * math.cos(ang), cz - bore_r * math.sin(ang)))

    y_bot = 0.0
    y_top = thickness

    def add_quad_outward(p0, p1, p2, p3):
        idx = len(m.positions)
        for p in (p0, p1, p2, p3):
            m.positions.append(p)
            m.normals.append((0.0, 1.0, 0.0))
            m.uvs.append((0.0, 0.0))
        m.triangles.append((idx, idx + 1, idx + 2))
        m.triangles.append((idx, idx + 2, idx + 3))

    for k in range(n_outer):
        kn = (k + 1) % n_outer
        ox0, oz0 = outer_pts[k]
        ox1, oz1 = outer_pts[kn]
        ix0, iz0 = inner_pts[k]
        ix1, iz1 = inner_pts[kn]

        # Outer vertical rim (CCW looking from outside: bot0 -> bot1 -> top1 -> top0)
        add_quad_outward((ox0, y_bot, oz0), (ox1, y_bot, oz1), (ox1, y_top, oz1), (ox0, y_top, oz0))
        # Inner bore wall (inward facing toward bore center)
        add_quad_outward((ix1, y_bot, iz1), (ix0, y_bot, iz0), (ix0, y_top, iz0), (ix1, y_top, iz1))
        # Top annular face (+Y normal: out0 -> out1 -> in1 -> in0 -> verify!)
        # At ang=0: out0=(R, 0), out1=(R, -d), in0=(r, 0). (out1-out0) x (in0-out0) = (0,0,-d) x (-(R-r),0,0) = (0, +d*(R-r), 0) = +Y!
        add_quad_outward((ox0, y_top, oz0), (ox1, y_top, oz1), (ix1, y_top, iz1), (ix0, y_top, iz0))
        # Bottom annular face (-Y normal)
        add_quad_outward((ox1, y_bot, oz1), (ox0, y_bot, oz0), (ix0, y_bot, iz0), (ix1, y_bot, iz1))

    # Central raised hub boss
    hub_r = min(r_ded * 0.78, bore_r + 0.16)
    if hub_r > bore_r + 0.03:
        hub_prof = [
            (bore_r, y_top),
            (hub_r, y_top),
            (hub_r, y_top + 0.07),
            (hub_r - 0.03, y_top + 0.10),
            (bore_r, y_top + 0.10),
        ]
        # Shift hub around (cx, cz)
        start_v = len(m.positions)
        m.add_lathe(hub_prof, radial_segs=32)
        for j in range(start_v, len(m.positions)):
            x, y, z = m.positions[j]
            m.positions[j] = (x + cx, y, z + cz)

    return m


def generate_gear_ascii_stl():
    # Sun gear (16 teeth, pitch_r=0.56) + 3 meshing Planet gears (10 teeth, pitch_r=0.35)
    # Center distance = 0.56 + 0.35 = 0.91
    sun = build_spur_gear("SunGear", n_teeth=16, pitch_r=0.56, thickness=0.28, bore_r=0.18)
    planets = []
    for i in range(3):
        ang = i * (2.0 * math.pi / 3.0)
        cx = 0.91 * math.cos(ang)
        cz = -0.91 * math.sin(ang)
        # Align tooth mesh phase
        phase = ang + math.pi / 10.0
        planets.append(
            build_spur_gear(f"PlanetGear{i+1}", n_teeth=10, pitch_r=0.35, thickness=0.26, bore_r=0.11,
                            cx=cx, cz=cz, phase=phase)
        )

    # Outer carrier ring base plate
    carrier = MeshBuilder("CarrierRing", "Default")
    carrier_prof = [
        (1.28, -0.06), (1.48, -0.06), (1.48, 0.24), (1.42, 0.28),
        (1.32, 0.28), (1.28, 0.24), (1.28, -0.06),
    ]
    carrier.add_lathe(carrier_prof, radial_segs=64)

    stl_path = os.path.join(MODELS_DIR, "planetary_gear_ascii.stl")
    write_ascii_stl(stl_path, [sun, *planets, carrier], "PlanetaryGearAssembly")


if __name__ == "__main__":
    generate_textures()
    generate_teapot_obj()
    generate_trefoil_stl()
    generate_orrery_3ds()
    generate_gear_ascii_stl()
    print("\nAll demonstration models and textures generated successfully!")
