"""Rebuild the station in its deployed pose using only Python's standard library."""
from math import cos, sin, tau, hypot
from pathlib import Path

OUT = Path(__file__).resolve().parents[1] / 'assets'
# Diffuse RGB, specular exponent, emission coefficient.
paints = {
    'porcelain': ('ecedef', 32, 0), 'alloy': ('a6b2c0', 50, 0),
    'titanium': ('626e80', 36, 0), 'graphite': ('242e41', 28, 0),
    'insulation': ('d99542', 18, 0), 'copper': ('f06524', 25, 0),
    'window': ('102a42', 80, .15), 'led': ('67f2ff', 60, .95),
    'red': ('ff3d24', 32, .85), 'silicon': ('194d9e', 55, .13),
    'busbar': ('e6b763', 30, 0), 'teal': ('07768b', 18, 0)
}
vertices = {}
records = []
current = None


def add(a, b):
    return tuple(x + y for x, y in zip(a, b))


def scale(a, k):
    return tuple(x * k for x in a)


def unit(a):
    return scale(a, 1 / hypot(*a))


def cross(a, b):
    x, y, z = a
    i, j, k = b
    return y*k-z*j, z*i-x*k, x*j-y*i


def group(name):
    records.append('o ' + name)


def face(color, points):
    global current
    if color != current:
        records.append('usemtl ' + color)
        current = color
    ids = []
    for pt in points:
        key = tuple(round(v, 5) for v in pt)
        ids.append(vertices.setdefault(key, len(vertices) + 1))
    records.append('f ' + ' '.join(map(str, ids)))


def box(color, center, size):
    corners = [add(center, tuple(s * (.5 if i & (1 << j) else -.5)
                                 for j, s in enumerate(size))) for i in range(8)]
    for ids in [(0, 2, 3, 1), (4, 5, 7, 6), (0, 4, 6, 2),
                (1, 3, 7, 5), (0, 1, 5, 4), (2, 6, 7, 3)]:
        face(color, [corners[i] for i in ids])


def tube(color, a, b, radius, end=None, n=12):
    axis = unit(add(b, scale(a, -1)))
    u = unit(cross(axis, (0, 1, 0) if abs(axis[1]) < .9 else (1, 0, 0)))
    v = cross(axis, u)
    angles = [i * tau / n for i in range(n)]
    radial = [add(scale(u, cos(t)), scale(v, sin(t))) for t in angles]
    lower = [add(a, scale(d, radius)) for d in radial]
    upper = [add(b, scale(d, radius if end is None else end)) for d in radial]
    for i in range(n):
        face(color, (lower[i-1], lower[i], upper[i], upper[i-1]))
    face(color, lower[::-1])
    face(color, upper)


def module(name, origin, axis, length, radius, stripe):
    group(name)
    tangent = cross(axis, (0, 1, 0))

    def point(d, offset=0, angle=0):
        radial = add(scale(tangent, cos(angle)), (0, sin(angle), 0))
        return add(origin, add(scale(axis, d), scale(radial, offset)))

    def ring(color, start, stop, r1, r2=None):
        tube(color, point(start), point(stop), r1 * radius,
             (r1 if r2 is None else r2) * radius, 48)

    ring('porcelain', .16, length-.23, 1)
    ring('alloy', 0, .16, .73, 1)
    ring('alloy', length-.23, length, 1, .68)
    ring('graphite', -.08, .02, .74)
    ring('graphite', length, length+.09, .69)
    ring('titanium', length+.09, length+.15, .58)
    ring('graphite', length+.15, length+.16, .45)
    ring('insulation', .18, .29, 1.012)
    ring(stripe, length-.53, length-.38, 1.012)
    for d in [.16, .305, length*.5, length-.56, length-.25]:
        ring('titanium', d, d+.028, 1.016)
    for i in range(12):
        angle = (i+.5)*tau/12
        tube('alloy', point(.31, radius, angle), point(length-.57, radius, angle), .014, n=6)
    for i in [0, 2, 4, 6]:
        angle = i*tau/12
        for d in [.44, .68]:
            tube('graphite', point(d, radius*.91, angle), point(d, radius+.026, angle), .097, n=16)
            tube('window', point(d, radius+.026, angle), point(d, radius+.035, angle), .076, n=16)
    for i in range(8):
        angle = i*tau/8
        tube('led' if i % 2 else 'alloy', point(length+.14, radius*.51, angle),
             point(length+.17, radius*.51, angle), .021, n=8)


def truss():
    group('spine')
    for y in [-.18, .18]:
        for z in [-.22, .22]:
            tube('alloy', (-6.9, y, z), (6.9, y, z), .036, n=8)
    for i in range(32):
        x = (i-16)*.43
        y = .18 if i % 2 else -.18
        for z in [-.22, .22]:
            tube('porcelain', (x, y, z), (x+.43, -y, z), .024, n=6)
            tube('titanium', (x, -.18, z), (x, .18, z), .024, n=6)
        tube('alloy', (x, .18, -.22), (x+.43, .18, .22), .022, n=6)
    for side in (-1, 1):
        for x in [1.05, 2.8, 4.08, 5.95, 6.88]:
            box('titanium', (side*x, 0, 0), (.18, .49, .53))
            box('insulation', (side*x, 0, .276), (.16, .29, .032))
        for i in range(6):
            box('alloy', (side*(1.29+i*.245), 0, -.96), (.229, .11, 1.35))
        box('led' if side > 0 else 'red', (side*6.99, 0, 0), (.07, .16, .16))


def arrays():
    # Three alternating hinges on each side. All coordinates use the flat pose.
    for sign, letter in [(1, 'U'), (-1, 'D')]:
        for section in range(3):
            group(f'wing{letter}{section}')
            y = sign*(.25 + (section+.5)*1.12)
            for side in (-1, 1):
                for offset in (4.08, 5.95):
                    x = side*offset
                    tube('titanium', (x-.86, y-sign*.56, 0), (x+.86, y-sign*.56, 0), .037, n=8)
                    box('insulation', (x, y-sign*.535, 0), (.23, .09, .13))
                    box('graphite', (x, y, 0), (1.735, 1.055, .048))
                    for j in (-1, 1):
                        box('silicon', (x+.417*j, y, 0), (.785, 1.01, .056))
                        box('busbar', (x+.85*j, y, 0), (.024, 1.045, .078))
                    box('alloy', (x, y, 0), (.041, 1.055, .075))


def manipulator():
    group('upperArm')
    shoulder = (1.28, .42, 1.47)
    elbow = (1.96, 1.96, 1.47)
    tip = (.81, 2.44, 1.47)
    for start, end in [(shoulder, elbow), (elbow, tip)]:
        if start == elbow:
            group('forearm')
        tube('porcelain', start, end, .087, n=16)
        tube('graphite', add(start, (0, 0, -.105)), add(end, (0, 0, -.105)), .026, n=8)
        for r, depth, color in [(.19, .14, 'titanium'), (.15, .16, 'copper'), (.095, .18, 'graphite')]:
            tube(color, add(start, (0, 0, -depth)), add(start, (0, 0, depth)), r, n=24)
    tube('insulation', tip, add(tip, (-.22, .09, 0)), .1, .14)
    for d in (-1, 1):
        tube('alloy', add(tip, (-.22, .09, d*.08)), add(tip, (-.46, .18, d*.16)), .044)


truss()
arrays()
module('hub', (0, 0, -.85), (0, 0, 1), 2.9, .68, 'teal')
module('service', (0, 0, -.96), (0, 0, -1), 1.84, .52, 'insulation')
module('labEast', (.58, 0, 1.47), (1, 0, 0), 2.08, .47, 'teal')
module('labWest', (-.58, 0, 1.47), (-1, 0, 0), 2.08, .47, 'copper')
module('ferry', (0, 0, 2.24), (0, 0, 1), 1.48, .49, 'copper')
tube('porcelain', (0, 0, 3.81), (0, 0, 4.4), .46, .22, 40)
tube('graphite', (0, 0, 4.4), (0, 0, 4.45), .22, n=40)
for side in (-1, 1):
    box('insulation', (side*.5, 0, 3.12), (.17, .18, .23))
    box('alloy', (side*1.17, 0, 3.12), (1.26, .055, .6))
    for i in range(5):
        box('silicon', (side*(.69+i*.24), 0, 3.12), (.22, .065, .56))
group('antenna')
tube('titanium', (-1.85, .36, 1.47), (-1.85, 1.12, 1.47), .062)
tube('porcelain', (-1.85, 1.1, 1.47), (-1.99, 1.39, 1.56), .13, .53, 40)
tube('alloy', (-1.99, 1.39, 1.56), (-2.15, 1.73, 1.66), .03)
tube('insulation', (-2.15, 1.73, 1.66), (-2.18, 1.8, 1.68), .062)
for side in (-1, 1):
    tube('alloy', (-1.99+side*.43, 1.39+side*.2, 1.56), (-2.15, 1.73, 1.66), .015, n=6)
manipulator()
with (OUT/'station.obj').open('w', encoding='ascii', newline='\n') as file:
    file.write('mtllib station.mtl\n')
    for pos in vertices:
        file.write('v %g %g %g\n' % pos)
    file.write('\n'.join(records)+'\n')
with (OUT/'station.mtl').open('w', encoding='ascii', newline='\n') as file:
    for name, (rgb, gloss, glow) in paints.items():
        kd = [int(rgb[i:i+2], 16)/255 for i in (0, 2, 4)]
        if file.tell():
            file.write('\n')
        file.write(f'newmtl {name}\nKd %.4f %.4f %.4f\n' % tuple(kd))
        file.write('Ke %.4f %.4f %.4f\n' % scale(kd, glow))
        file.write(f'Ns {gloss}\n')
print(len(vertices), 'positions,', sum(len(s.split())-3 for s in records if s.startswith('f ')), 'triangles')
