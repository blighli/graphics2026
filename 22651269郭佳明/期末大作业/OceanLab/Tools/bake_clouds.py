"""Bake the sculpted cumulus and the seamless rain cloud deck using NumPy."""
from pathlib import Path

import numpy as np

TOWER_SIZE = (224, 96, 192)
TOWER_MIN = (-4600, 290, 2050)
TOWER_MAX = (5200, 2810, 8250)
RAIN_SIZE = (112, 48, 112)

# A long, relatively flat base supports a tower bending to the right.
# Axes are x, y, z. Each lobe stores its center followed by its radii.
TOWER = [
    (-300, 602, 5050, 780, 152, 540),
    (400, 650, 4670, 1050, 230, 735),
    (1240, 710, 4600, 1260, 305, 740),
    (2280, 700, 4960, 930, 265, 710),
    (3040, 630, 5280, 685, 178, 555),
    (380, 865, 4510, 650, 329, 475),
    (880, 1040, 4380, 630, 449, 465),
    (1330, 1280, 4510, 724, 544, 579),
    (1600, 1580, 4640, 627, 552, 493),
    (1800, 1900, 4760, 490, 449, 418),
    (2040, 2190, 4800, 362, 393, 345),
    (2170, 2440, 4930, 250, 258, 250),
    (1470, 1700, 4380, 365, 410, 286),
    (1180, 1410, 4240, 356, 364, 297),
    (1920, 1300, 4230, 379, 411, 323),
    (2260, 1110, 4340, 434, 380, 351),
    (2710, 974, 4640, 490, 380, 364),
    (2890, 1200, 4800, 318, 355, 292),
    (2870, 1480, 4920, 212, 267, 226),
    (3190, 815, 4940, 420, 262, 300),
    (1210, 1110, 4020, 274, 327, 233),
    (1540, 1370, 4100, 259, 324, 216),
    (1850, 1695, 4230, 237, 317, 217),
    (2130, 1840, 4470, 241, 271, 217),
    (1990, 2100, 4540, 190, 221, 194),
    (2250, 2310, 4770, 165, 188, 170),
    (2320, 851, 4210, 282, 242, 215),
    (2690, 1050, 4330, 277, 263, 210),
    (477, 824, 4310, 293, 223, 247),
    (-575, 520, 6240, 615, 117, 345),
    (34, 600, 6470, 385, 164, 340),
    (-2170, 475, 7050, 720, 96, 395),
    (-1610, 526, 7150, 420, 143, 352),
    (-850, 377, 7580, 1230, 66, 485),
    (2780, 410, 7320, 1010, 92, 515),
]


def smoothstep(low, high, value):
    t = np.clip((value-low)/(high-low), 0, 1)
    return t*t*(3-2*t)


def value_noise(coords, seed, periods):
    cells = [np.floor(axis).astype(np.int32) for axis in coords]
    weights = [smoothstep(0, 1, axis-base).astype(np.float32) for axis, base in zip(coords, cells)]
    values = np.random.default_rng(seed).random(periods, dtype=np.float32)
    shape = np.broadcast_shapes(*(axis.shape for axis in coords))
    result = np.zeros(shape, dtype=np.float32)
    for a, b, c in np.ndindex(2, 2, 2):
        corner = a, b, c
        index = tuple((base+step) % length for base, length, step in zip(cells, periods, corner))
        blend = [weight if step else 1-weight for weight, step in zip(weights, corner)]
        result += values[index]*blend[0]*blend[1]*blend[2]
    return result


def grid(size, lower, upper):
    axes = [low+(np.arange(count, dtype=np.float32)+.5)*(high-low)/count
            for count, low, high in zip(size, lower, upper)]
    x, y, z = axes
    return x[None, None, :], y[None, :, None], z[:, None, None]


def tower_volume():
    x, y, z = grid(TOWER_SIZE, TOWER_MIN, TOWER_MAX)
    field = np.full((TOWER_SIZE[2], TOWER_SIZE[1], TOWER_SIZE[0]), -2, dtype=np.float32)
    rng = np.random.default_rng(58)
    lobes = TOWER.copy()
    for cx, cy, cz, rx, ry, rz in TOWER[:20]:
        for _ in range(6):
            direction = rng.normal(size=3)
            direction /= np.linalg.norm(direction)
            direction[1] = abs(direction[1])*.91
            direction[2] -= .19
            scale = rng.uniform(.19,.43)*min(rx, ry, rz)
            lobes.append((cx+.89*rx*direction[0], cy+.81*ry*direction[1], cz+.84*rz*direction[2],
                          scale*rng.uniform(.9,1.42), scale*rng.uniform(.88,1.32), scale))
    for cx, cy, cz, rx, ry, rz in lobes:
        intervals = [np.flatnonzero(np.abs(axis.ravel()-center)<1.42*radius)
                     for axis, center, radius in ((z,cz,rz), (y,cy,ry), (x,cx,rx))]
        if any(len(indices)==0 for indices in intervals):
            continue
        zs, ys, xs = [slice(ids[0],ids[-1]+1) for ids in intervals]
        signed = 1-np.sqrt(((x[:,:,xs]-cx)/rx)**2+((y[:,ys,:]-cy)/ry)**2+((z[zs,:,:]-cz)/rz)**2)
        local = field[zs,ys,xs]
        merge = np.maximum(.13-np.abs(local-signed),0)/.13
        field[zs,ys,xs] = np.maximum(local,signed)+merge*merge*.0325
    large = value_noise((z/300,y/265,x/300),73,(64,64,64))
    small = value_noise((z/112,y/107,x/112),410,(96,64,128))
    shape = field+.52*(large-.53)+.36*(small-.55)
    base = smoothstep(350,555,y+64*(large-.5))
    return smoothstep(-.065,.17,shape)*base


def rain_volume():
    x, y, z = grid(RAIN_SIZE, (0,0,0), (1,1,1))
    swell = value_noise((z*4,y*4,x*4),677,(4,8,4))
    billows = value_noise((z*11,y*4,x*11),888,(11,8,11))
    fine = value_noise((z*24,y*8,x*24),2027,(24,12,24))
    base = .045+.35*swell+.20*billows+.075*(fine-.5)
    bottom = smoothstep(base,base+.20,y)
    top = 1-smoothstep(.78,.99,y)
    # Nonzero thickness at every horizontal coordinate.
    return bottom*top*(.42+.31*swell+.18*billows+.09*fine)


def main():
    out = Path(__file__).resolve().parents[1]/"Assets"/"Resources"/"CloudVolumes"
    out.mkdir(parents=True,exist_ok=True)
    for name,bake in (("TowerCumulus",tower_volume),("RainCloud",rain_volume)):
        density = bake()
        voxels = np.round(np.clip(density,0,1)*255).astype(np.uint8)
        (out/f"{name}.bytes").write_bytes(voxels.tobytes())
        print(name, voxels.nbytes, f"{np.mean(voxels>3):.1%} occupied")


if __name__ == "__main__":
    main()
