"""Generate the self-authored observatory OBJ/MTL example. No network assets."""
from math import cos, sin, pi
from pathlib import Path

root = Path(__file__).parent / "assets"
root.mkdir(exist_ok=True)
vertices = []
faces = []
materials = {
    "stone": (.56, .65, .72),
    "dark_stone": (.19, .29, .38),
    "copper": (.88, .53, .22),
    "glass": (.28, .77, .89),
    "gold": (.96, .78, .37),
    "grass": (.16, .36, .32),
    "light": (.95, .96, .75),
}


def vertex(p):
    vertices.append(p)
    return len(vertices)


def tri(a, b, c, material):
    faces.append((material, (vertex(a), vertex(b), vertex(c))))


def quad(a, b, c, d, material):
    tri(a, b, c, material)
    tri(a, c, d, material)


def box(x, y, z, sx, sy, sz, material):
    x0, x1 = x - sx / 2, x + sx / 2
    y0, y1 = y - sy / 2, y + sy / 2
    z0, z1 = z - sz / 2, z + sz / 2
    p = [(x0,y0,z0),(x1,y0,z0),(x1,y1,z0),(x0,y1,z0),
         (x0,y0,z1),(x1,y0,z1),(x1,y1,z1),(x0,y1,z1)]
    for ids in [(0,3,2,1),(4,5,6,7),(0,4,7,3),(1,2,6,5),(3,7,6,2),(0,1,5,4)]:
        quad(*(p[i] for i in ids), material)


def cylinder(x, y0, z, radius, height, material, sides=32, top_radius=None):
    top_radius = radius if top_radius is None else top_radius
    for i in range(sides):
        a, b = 2*pi*i/sides, 2*pi*(i+1)/sides
        p0=(x+radius*cos(a),y0,z+radius*sin(a))
        p1=(x+radius*cos(b),y0,z+radius*sin(b))
        q0=(x+top_radius*cos(a),y0+height,z+top_radius*sin(a))
        q1=(x+top_radius*cos(b),y0+height,z+top_radius*sin(b))
        quad(p0,p1,q1,q0,material)
        tri((x,y0,z),p1,p0,material)
        tri((x,y0+height,z),q0,q1,material)


def dome(x, y, z, radius, material, rings=12, sides=48):
    for j in range(rings):
        t0=(pi/2)*j/rings
        t1=(pi/2)*(j+1)/rings
        for i in range(sides):
            a,b=2*pi*i/sides,2*pi*(i+1)/sides
            def p(t, angle):
                return (x+radius*cos(t)*cos(angle),y+radius*sin(t),z+radius*cos(t)*sin(angle))
            quad(p(t0,a),p(t0,b),p(t1,b),p(t1,a),material)


# Ground plaza, three-tier observatory, copper dome and slit.
box(0,-.25,0,15,.5,15,"grass")
cylinder(0,0,0,5.8,.4,"dark_stone",64)
cylinder(0,.4,0,5.3,.35,"stone",64)
cylinder(0,.75,0,4.45,3.4,"stone",64)
cylinder(0,4.15,0,4.7,.34,"dark_stone",64)
cylinder(0,4.49,0,4.25,.25,"copper",64)
dome(0,4.74,0,4.15,"copper")
cylinder(0,8.85,0,.25,1.35,"gold",24)
dome(0,10.2,0,.42,"gold",6,24)

# Glass window bays, pilasters and roof lanterns.
for i in range(16):
    a=2*pi*i/16
    x,z=4.48*cos(a),4.48*sin(a)
    cylinder(x,.75,z,.19,3.4,"dark_stone",12)
    mid=a+pi/16
    wx,wz=4.47*cos(mid),4.47*sin(mid)
    cylinder(wx,1.45,wz,.33,1.75,"glass",12)
    cylinder(wx,3.25,wz,.37,.14,"copper",12)
for i in range(8):
    a=2*pi*i/8
    x,z=5.1*cos(a),5.1*sin(a)
    cylinder(x,.75,z,.12,3.1,"gold",12)
    dome(x,3.85,z,.21,"light",5,12)

# Entrance staircase and portal, plus four satellite towers.
for i in range(5):
    box(0,.07+i*.17,5.8-i*.42,3.4-i*.35,.14,1.05,"stone")
box(-1.15,1.7,4.55,.25,2.35,.35,"dark_stone")
box(1.15,1.7,4.55,.25,2.35,.35,"dark_stone")
box(0,2.92,4.55,2.55,.25,.35,"dark_stone")
box(0,1.63,4.56,2.0,2.25,.1,"glass")
for x in (-5.7,5.7):
    for z in (-5.7,5.7):
        cylinder(x,0,z,.6,2.2,"stone",24)
        cylinder(x,2.2,z,.75,.25,"copper",24)
        dome(x,2.45,z,.65,"copper",8,24)
        dome(x,3.1,z,.22,"light",5,16)

mtl = root / "observatory.mtl"
with mtl.open("w") as out:
    for name, rgb in materials.items():
        out.write(f"newmtl {name}\nKd {rgb[0]} {rgb[1]} {rgb[2]}\nKa 0.1 0.1 0.1\nKs 0.4 0.4 0.4\nNs 32\n")

obj = root / "observatory.obj"
with obj.open("w") as out:
    out.write("# Original procedural observatory model\nmtllib observatory.mtl\n")
    for p in vertices:
        out.write("v {:.5f} {:.5f} {:.5f}\n".format(*p))
    active = None
    for material, indices in faces:
        if material != active:
            out.write(f"usemtl {material}\n")
            active = material
        out.write("f {} {} {}\n".format(*indices))
print(f"Wrote {obj}: {len(faces)} triangles")
