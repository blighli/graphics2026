"""Verify generated gramophone OBJ, MTL, and PBR textures against spec."""
import math
import os
import sys
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
ASSETS = ROOT / "assets"
OBJ_PATH = ASSETS / "gramophone.obj"
MTL_PATH = ASSETS / "gramophone.mtl"

EXPECTED_TEXTURES = {
    "walnut_albedo.jpg": (1024, 1024),
    "walnut_normal.png": (1024, 1024),
    "walnut_roughness.jpg": (1024, 1024),
    "brass_albedo.jpg": (1024, 1024),
    "brass_normal.png": (1024, 1024),
    "brass_roughness.jpg": (1024, 1024),
    "vinyl_albedo.png": (2048, 2048),
    "vinyl_normal.png": (1024, 1024),
    "vinyl_roughness.jpg": (1024, 1024),
    "velvet_albedo.jpg": (512, 512),
    "velvet_normal.png": (512, 512),
    "plaque_albedo.png": (1024, 512),
}


def fail(msg: str) -> None:
    print(f"FAIL: {msg}", file=sys.stderr)
    sys.exit(1)


def main() -> None:
    if not OBJ_PATH.is_file():
        fail(f"Missing {OBJ_PATH}")
    if not MTL_PATH.is_file():
        fail(f"Missing {MTL_PATH}")

    # Parse MTL
    materials = set()
    referenced_maps = set()
    with MTL_PATH.open("r", encoding="utf-8") as f:
        for line in f:
            parts = line.strip().split()
            if not parts or parts[0].startswith("#"):
                continue
            key = parts[0]
            if key == "newmtl" and len(parts) >= 2:
                materials.add(parts[1])
            elif key in ("map_Kd", "map_Bump", "bump", "map_Pr", "map_Pm"):
                rel = line.strip().split(None, 1)[1].strip()
                tex_path = ASSETS / rel
                if not tex_path.is_file():
                    fail(f"Missing referenced texture: {tex_path}")
                referenced_maps.add(tex_path.name)

    if len(materials) < 8:
        fail(f"Expected >= 8 materials in MTL, got {len(materials)}")

    for name, expected_size in EXPECTED_TEXTURES.items():
        p = ASSETS / "textures" / name
        if not p.is_file():
            fail(f"Missing expected texture: {p}")
        with Image.open(p) as im:
            if im.size != expected_size:
                fail(f"Texture {name} size {im.size} != expected {expected_size}")
        if name not in referenced_maps:
            fail(f"Texture {name} exists but is not referenced in gramophone.mtl")

    # Parse OBJ
    positions = []
    uvs = []
    normals = []
    group_tris = {}
    current_group = "default"
    used_mtls = set()
    total_tris = 0
    raw_faces = 0
    min_y = float("inf")
    tt_min_y = float("inf")
    tt_max_y = float("-inf")
    cab_max_y = float("-inf")

    with OBJ_PATH.open("r", encoding="utf-8") as f:
        for lineno, line in enumerate(f, 1):
            parts = line.strip().split()
            if not parts or parts[0].startswith("#"):
                continue
            key = parts[0]
            if key == "v":
                vals = [float(x) for x in parts[1:4]]
                if any(not math.isfinite(v) for v in vals):
                    fail(f"Non-finite vertex at line {lineno}")
                positions.append(tuple(vals))
                if vals[1] < min_y:
                    min_y = vals[1]
            elif key == "vt":
                vals = [float(x) for x in parts[1:3]]
                if any(not math.isfinite(v) for v in vals):
                    fail(f"Non-finite UV at line {lineno}")
                uvs.append(tuple(vals))
            elif key == "vn":
                vals = [float(x) for x in parts[1:4]]
                if any(not math.isfinite(v) for v in vals):
                    fail(f"Non-finite normal at line {lineno}")
                normals.append(tuple(vals))
            elif key in ("o", "g") and len(parts) >= 2:
                current_group = parts[1]
            elif key == "usemtl" and len(parts) >= 2:
                m = parts[1]
                if m not in materials:
                    fail(f"Unknown material {m} at line {lineno}")
                used_mtls.add(m)
            elif key == "f":
                verts = parts[1:]
                if len(verts) < 3:
                    fail(f"Face with <3 verts at line {lineno}")
                raw_faces += 1
                tri_n = len(verts) - 2
                total_tris += tri_n
                group_tris[current_group] = group_tris.get(current_group, 0) + tri_n
                for tok in verts:
                    segs = tok.split("/")
                    vi = int(segs[0])
                    if vi == 0 or abs(vi) > len(positions):
                        fail(f"Position index out of range at line {lineno}: {tok}")
                    p_idx = vi - 1 if vi > 0 else len(positions) + vi
                    py = positions[p_idx][1]
                    if current_group == "turntable":
                        tt_min_y = min(tt_min_y, py)
                        tt_max_y = max(tt_max_y, py)
                    elif current_group == "cabinet":
                        cab_max_y = max(cab_max_y, py)
                    if len(segs) >= 2 and segs[1]:
                        ti = int(segs[1])
                        if ti == 0 or abs(ti) > len(uvs):
                            fail(f"UV index out of range at line {lineno}: {tok}")
                    if len(segs) >= 3 and segs[2]:
                        ni = int(segs[2])
                        if ni == 0 or abs(ni) > len(normals):
                            fail(f"Normal index out of range at line {lineno}: {tok}")

    for req in ("cabinet", "turntable", "acoustic"):
        if group_tris.get(req, 0) <= 0:
            fail(f"Missing or empty required object group: {req}")

    if not (45000 <= total_tris <= 65000):
        fail(f"Total triangles {total_tris} outside target [45000, 65000]")

    if abs(min_y) > 1e-3:
        fail(f"Model min_y={min_y:.6f} does not sit flush at y=0")

    if tt_min_y < 0.5:
        fail(f"Turntable min_y={tt_min_y:.3f} unexpectedly low")

    total_bytes = sum(
        os.path.getsize(os.path.join(r, fn))
        for r, _, fs in os.walk(ASSETS)
        for fn in fs
    )
    total_mb = total_bytes / (1024.0 * 1024.0)
    if not (2.5 <= total_mb <= 12.0):
        fail(f"Total assets size {total_mb:.2f} MB outside target [2.5, 12.0] MB")

    print(
        f"PASS: gramophone assets verified | "
        f"{len(positions)} positions, {raw_faces} faces, {total_tris} triangles, "
        f"{len(used_mtls)} materials | groups={group_tris} | size={total_mb:.2f} MB"
    )


if __name__ == "__main__":
    main()
