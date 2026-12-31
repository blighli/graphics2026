"""Rebuild the original Qinglan 24 locomotive. Python 3.9+, standard library only.
Right-handed coordinates: front = -X, up = +Y, driver's side = +Z.
Lengths here are model-space units. No modelling software or downloaded meshes.
"""
from math import cos, sin, pi, sqrt
from pathlib import Path

ASSETS = Path(__file__).resolve().parents[1] / 'assets'
X, Y, Z = (1, 0, 0), (0, 1, 0), (0, 0, 1)
O = (0, 0, 0)
TAU = 2 * pi


def add(a, b):
    return tuple(x + y for x, y in zip(a, b))


def sub(a, b):
    return tuple(x - y for x, y in zip(a, b))


def mul(v, k):
    return tuple(x * k for x in v)


def dot(a, b):
    return sum(x * y for x, y in zip(a, b))


def cross(a, b):
    x, y, z = a
    u, v, w = b
    return y*w-z*v, z*u-x*w, x*v-y*u


def length(a):
    return sqrt(dot(a, a))


def unit(v):
    return mul(v, 1 / length(v))


def frame(n):
    u = unit(cross(Y if abs(n[1]) < .95 else Z, n))
    return u, cross(n, u)


def polar(u, v, angle):
    return add(mul(u, cos(angle)), mul(v, sin(angle)))


# Kd is specified in linear RGB, Ks tints the specular reflections.
# name                 diffuse                  specular            gloss    emission
PALETTE = {
    'Jade':       ((.012, .204, .16),     (.19, .29, .26),     84),
    'DeepJade':   ((.008, .084, .073),    (.13, .19, .18),     70),
    'Pine':       ((.009, .042, .039),    (.075, .11, .1),     52),
    'Vermilion':  ((.58, .035, .016),     (.25, .14, .1),      72),
    'Oxide':      ((.23, .012, .009),     (.095, .05, .04),    48),
    'Brass':      ((.80, .406, .083),     (.94, .61, .24),    134),
    'PaleGold':   ((.96, .68, .25),       (.97, .81, .53),    112),
    'Copper':     ((.54, .156, .055),     (.61, .32, .15),    105),
    'Nickel':     ((.45, .50, .51),       (.72, .79, .82),    118),
    'Steel':      ((.126, .16, .18),      (.43, .49, .52),     60),
    'Gunmetal':   ((.033, .046, .055),    (.21, .23, .25),     72),
    'Iron':       ((.016, .022, .029),    (.095, .12, .14),    48),
    'Black':      ((.005, .007, .01),     (.025, .029, .035),  24),
    'Timber':     ((.154, .063, .031),    (.07, .054, .036),   24),
    'Timber2':    ((.10, .042, .024),     (.056, .046, .034),  21),
    'Oak':        ((.37, .13, .045),      (.12, .076, .045),   30),
    'Ivory':      ((.96, .837, .604),     (.12, .13, .1),      55),
    'Enamel':     ((.01, .028, .038),     (.094, .1, .11),     95),
    'Glass':      ((.56, .29, .04),       (.8, .61, .36),     135, (2.8, 1.35, .37)),
    'Ruby':       ((.45, .012, .005),     (.8, .32, .12),     110, (1., .032, .012)),
    'Fire':       ((.8, .135, .007),      (.2, .1, .05),       22, (2.8, .35, .01)),
}
positions, normals, parts = {}, {}, {}
group = 'Frame'


def part(name):
    global group
    group = name


def index(table, vec):
    key = tuple(round(x, 5) if abs(x) > .000005 else 0 for x in vec)
    return table.setdefault(key, len(table) + 1)


def face(mat, points, outward=None, shading=None):
    """Omit normals on flat faces so the loader also exercises the fallback path."""
    assert mat in PALETTE
    ids = [index(positions, p) for p in points]
    assert len(set(ids)) == len(ids)
    if shading:
        ids = [f'{i}//{index(normals, n)}' for i, n in zip(ids, shading)]
    if outward and dot(cross(sub(points[1], points[0]), sub(points[2], points[0])), outward) < 0:
        ids.reverse()
    parts.setdefault(group, {}).setdefault(mat, []).append(ids)


def box(mat, o, size, axes=(X, Y, Z), bevel=0):
    """Chamfer the twelve edges and eight corners of a solid block."""
    a = [mul(axis, w * .5) for axis, w in zip(axes, size)]
    b = [mul(axis, w * .5 - bevel) for axis, w in zip(axes, size)]
    for i in range(3):
        j, k = (i + 1) % 3, (i + 2) % 3
        for s in (-1, 1):
            center = add(o, mul(a[i], s))
            face(mat, [add(center, add(mul(b[j], p), mul(b[k], q)))
                       for p, q in ((1, 1), (-1, 1), (-1, -1), (1, -1))], mul(a[i], s))
            if bevel:
                for t in (-1, 1):
                    r = add(center, mul(b[j], t))
                    h = add(add(o, mul(b[i], s)), mul(a[j], t))
                    face(mat, [add(r, b[k]), sub(r, b[k]), sub(h, b[k]), add(h, b[k])],
                         add(mul(a[i], s), mul(a[j], t)))
    if bevel:
        assert 0 < bevel < min(size) * .5
        for s in (-1, 1):
            for t in (-1, 1):
                for u in (-1, 1):
                    c = add(add(add(o, mul(b[0], s)), mul(b[1], t)), mul(b[2], u))
                    face(mat, [add(c, mul(w, d * bevel)) for d, w in zip((s, t, u), axes)], sub(c, o))


def beam(mat, p, q, width, depth, side=Z, bevel=0):
    """Rectangular bar p -> q, 'side' indicates the depth direction."""
    t = unit(sub(q, p))
    a = unit(cross(side, t))
    box(mat, mul(add(p, q), .5), (length(sub(q, p)), width, depth), (t, a, cross(t, a)), bevel)


def turn(mat, o, axis, profile, steps=32):
    """Revolve a (distance along axis, radius) profile. Consecutive rings share vertices."""
    u, v = frame(axis)
    rays = [polar(u, v, TAU * j / steps) for j in range(steps)]
    rings = [[add(add(o, mul(axis, t)), mul(d, r)) for d in rays] for t, r in profile]
    for a, b, (t, r), (t1, r1) in zip(rings, rings[1:], profile, profile[1:]):
        if r == 0 or r1 == 0:
            assert t == t1
            face(mat, b if not r else a, mul(axis, -1 if not r else 1))
        else:
            ns = [unit(sub(mul(d, t1-t), mul(axis, r1-r))) for d in rays]
            for i in range(steps):
                k = (i + 1) % steps
                face(mat, [a[i], a[k], b[k], b[i]], shading=[ns[i], ns[k], ns[k], ns[i]] if t != t1 else None)


def cyl(mat, o, axis, radius, extent, steps=32, bevel=0):
    h = extent / 2
    b = min(bevel, h * .9, radius * .9)
    profile = [(-h, 0), (-h, radius-b)]
    if b:
        profile += [(-h+b, radius), (h-b, radius)]
    profile += [(h, radius-b), (h, 0)]
    turn(mat, o, axis, profile, steps)


def rod(mat, a, b, r, n=12):
    cyl(mat, mul(add(a, b), .5), unit(sub(b, a)), r, length(sub(b, a)), n)


def rim(mat, o, axis, r, w, d, steps=48, bevel=0):
    h, b = d / 2, min(bevel, w * .45, d * .45)
    if b:
        path = [(-h, r-w+b), (-h, r-b), (-h+b, r), (h-b, r), (h, r-b),
                (h, r-w+b), (h-b, r-w), (-h+b, r-w)]
    else:
        path = [(-h, r-w), (-h, r), (h, r), (h, r-w)]
    turn(mat, o, axis, path + [path[0]], steps)


def hoop(mat, o, axis, r, tube, steps=36, sides=8):
    turn(mat, o, axis, [(tube * sin(TAU*i/sides), r + tube * cos(TAU*i/sides))
                        for i in range(sides+1)], steps)


def pipe(mat, path, r, bend=.09, sides=10):
    """Sweep a tube along a polyline with rounded elbows."""
    pts = [path[0]]
    for a, p, b in zip(path, path[1:], path[2:]):
        da, db = sub(a, p), sub(b, p)
        d = min(bend, .46*length(da), .46*length(db))
        u, v = mul(unit(da), d), mul(unit(db), d)
        for s in (0, .25, .5, .75, 1):
            pts.append(add(p, add(mul(u, (1-s)**2), mul(v, s**2))))
    pts.append(path[-1])
    n = unit(sub(pts[1], pts[0]))
    u = frame(n)[0]
    for i, p in enumerate(pts):
        n = unit(sub(pts[min(i+1, len(pts)-1)], pts[max(i-1, 0)]))
        v = unit(cross(n, u))
        u = cross(v, n)
        rays = [polar(u, v, TAU*j/sides) for j in range(sides)]
        ring = [add(p, mul(w, r)) for w in rays]
        if i:
            for j in range(sides):
                k = (j+1) % sides
                face(mat, [prev[j], prev[k], ring[k], ring[j]], shading=[last[j], last[k], rays[k], rays[j]])
        prev, last = ring, rays


def bolts(mat, o, axis, radius, count, r, h=.025, offset=0):
    u, v = frame(axis)
    for i in range(count):
        cyl(mat, add(o, mul(polar(u, v, TAU*i/count + offset), radius)), axis, r, h, 6)


def valve(o, axis, r, mat='Vermilion', spokes=5):
    u, v = frame(axis)
    hoop(mat, o, axis, r, r*.09, 32)
    for i in range(spokes):
        rod(mat, o, add(o, mul(polar(u, v, TAU*i/spokes), r)), r*.052, 7)
    cyl('Brass', o, axis, r*.225, r*.35, 14)
    cyl('Nickel', add(o, mul(axis, r*.18)), axis, r*.115, r*.08, 6)


def number(o, normal, h, mat='PaleGold'):
    """Raised Art Deco numerals in the plane perpendicular to 'normal'."""
    u = cross(Y, normal)

    def point(xy):
        return add(o, mul(add(mul(u, xy[0]), mul(Y, xy[1])), h))

    two = [(-.662, .235), (-.61, .368), (-.50, .445), (-.31, .445),
           (-.185, .37), (-.148, .21), (-.192, .10), (-.63, -.36), (-.63, -.445), (-.114, -.445)]
    four = [(.504, -.445), (.504, .445), (.414, .445), (.086, -.128), (.086, -.176), (.677, -.176)]
    for pts in [two, four]:
        for a, b in zip(pts, pts[1:]):
            beam(mat, point(a), point(b), h*.126, .012, normal)
        for p in pts:
            cyl(mat, point(p), normal, h*.062, .012, 10)


def export():
    def fmt(seq):
        return ' '.join(f'{v:.5f}'.rstrip('0').rstrip('.') for v in seq)

    with (ASSETS / 'qinglan.mtl').open('w', encoding='ascii', newline='\n') as f:
        for mat, (kd, ks, ns, *ke) in PALETTE.items():
            if f.tell():
                f.write('\n')
            f.write(f'newmtl {mat}\nKd {fmt(kd)}\nKs {fmt(ks)}\nNs {ns}\n')
            if ke:
                f.write(f'Ke {fmt(ke[0])}\n')
    nf = nt = 0
    with (ASSETS / 'qinglan.obj').open('w', encoding='ascii', newline='\n') as f:
        f.write('# Qinglan No.24 | Scale locomotive | Y up\nmtllib qinglan.mtl\n')
        for p in positions:
            f.write('v ' + fmt(p) + '\n')
        for n in normals:
            f.write('vn ' + fmt(n) + '\n')
        for group, batches in parts.items():
            f.write('\no ' + group + '\n')
            for mat, faces in batches.items():
                f.write('usemtl ' + mat + '\n')
                for ids in faces:
                    f.write('f ' + ' '.join(map(str, ids)) + '\n')
                    nf += 1
                    nt += len(ids) - 2
    print(f'{len(positions)} positions, {len(normals)} normals, {nf} faces, {nt} triangles, '
          f'{len(parts)} groups, {len(PALETTE)} materials')


# Track, I-section rails and individual fastenings. Top of rail = 0.40.
def track():
    part('Railway')
    for i in range(-9, 10):
        x = .594 * i
        box('Timber' if i % 3 else 'Timber2', (x, .092, 0), (.32, .184, 2.69), bevel=.026)
        for s in (-1, 1):
            box('Gunmetal', (x, .197, s*.82), (.26, .033, .389))
            for z in (.68, .96):
                cyl('Steel', (x, .23, z*s), Y, .042, .052, 6)
    for s in (-1, 1):
        for mat, y, w, h in [('Steel', .228, .2, .032), ('Gunmetal', .29, .062, .1),
                             ('Steel', .365, .128, .07), ('Nickel', .396, .111, .008)]:
            box(mat, (0, y, .82*s), (11.28, h, w), bevel=min(.009, h*.25))


# Axle locations and linkage lengths are shared with src/motion.hpp.
DRIVE = (-1.20, .62, 2.44)
PILOT = (-4.28, -3.26, 4.08)
PIN = .32
LINK = 3.38


def sector(mat, x, y, z, r0, r1, thickness, start, end, steps):
    """Solid arc in the wheel plane. The two curved faces are smooth."""
    for i in range(steps):
        a = start + (end-start)*i/steps
        b = start + (end-start)*(i+1)/steps
        u, v = polar(X, Y, a), polar(X, Y, b)
        front, back = [], []
        for s, ring in ((1, front), (-1, back)):
            o = (x, y, z+s*thickness*.5)
            ring.extend(add(o, mul(d, r)) for d, r in ((u, r0), (u, r1), (v, r1), (v, r0)))
            face(mat, ring, mul(Z, s))
        for j, k, sign in ((1, 2, 1), (0, 3, -1)):
            n, m = mul(u, sign), mul(v, sign)
            face(mat, [front[j], back[j], back[k], front[k]], n, [n, n, m, m])
        if i == 0:
            face(mat, [front[0], back[0], back[1], front[1]], cross(u, Z))
        if i == steps-1:
            face(mat, [front[2], back[2], back[3], front[3]], cross(Z, v))


def wheels():
    for i, x in enumerate((*DRIVE, *PILOT)):
        large = i < 3
        r = .835 if large else .43
        y, count = .40 + r, 16 if large else 10
        part(('Driver' if large else 'Truck') + str(i % 3))
        cyl('Iron', (x, y, 0), Z, .122, 1.75, 20)
        for s in (-1, 1):
            o = (x, y, s*.827)
            n = mul(Z, s)
            rim('Steel', (x, y, .745*s), Z, r+.035, .095, .032, 56)
            rim('Nickel', o, Z, r, r*.094, .172, 64, .012)
            rim('Vermilion' if large else 'Oxide', o, Z, r*.916, r*.078, .163, 56, .012)
            rim('PaleGold', add(o, mul(n, .084)), Z, .899*r, r*.012, .009, 56)
            for j in range(count):
                d = polar(X, Y, TAU * j / count)
                beam('Vermilion', add(o, mul(d, r*.12)), add(o, mul(d, r*.875)),
                     .082 if large else .054, .103, Z, .013)
            cyl('Vermilion', o, Z, r*.242, .215, 32, .018)
            cyl('Steel', (x, y, s*.95), Z, r*.152, .075, 28, .014)
            cyl('Brass', (x, y, s*.994), Z, r*.103, .042, 24, .009)
            cyl('Iron', (x, y, s*1.018), Z, r*.067, .02, 8)
            if large:
                # Balance weight opposite the crank pin. Cranks are quartered.
                a = 0 if s > 0 else pi*.5
                d = polar(X, Y, a)
                sector('Oxide', x, y, s*.827, .501, .714, .137, a+pi-.67, a+pi+.67, 14)
                for j in (-.455, 0, .455):
                    p = sub((x, y, s*.901), mul(polar(X, Y, a+j), .617))
                    cyl('Vermilion', p, Z, .028, .024, 8)
                k = add(o, mul(d, PIN))
                beam('Vermilion', o, k, .22, .168, Z)
                cyl('Vermilion', k, Z, .129, .226, 24, .01)
                cyl('Steel', add(k, mul(n, .203)), Z, .077, .24, 18)

    for s, tag in ((1, 'A'), (-1, 'B')):
        part('Coupler' + tag)
        z, y = s*1.087, 1.235
        for a, b in zip(DRIVE, DRIVE[1:]):
            box('Nickel', ((a+b)*.5, y, z), (b-a, .122, .088), bevel=.014)
            box('Oxide', ((a+b)*.5, y, z+s*.045), (b-a-.35, .052, .005))
        for x in DRIVE:
            cyl('Steel', (x, y, z), Z, .133, .114, 24, .01)
            cyl('Brass', (x, y, z+.06*s), Z, .097, .044, 24, .009)
            cyl('Nickel', (x, y, z+.087*s), Z, .065, .043, 8)
            if x != DRIVE[1]:
                cyl('Gunmetal', (x, y, z+.111*s), Z, .032, .009, 12)

        part('Rod' + tag)
        z, cx = s*1.224, DRIVE[1] - LINK
        box('Steel', (cx+LINK*.5, y, z), (LINK, .161, .08), bevel=.017)
        for dy in (-.058, .058):
            box('Nickel', (cx+LINK*.5, y+dy, z+.036*s), (LINK, .033, .036))
        box('Gunmetal', (cx+LINK*.5, y, z+.041*s), (LINK-.39, .053, .009))
        for xx in (cx, .62):
            cyl('Nickel', (xx, y, z), Z, .146, .14, 32, .016)
            cyl('Brass', (xx, y, 1.306*s), Z, .096, .04, 28, .008)
            cyl('Gunmetal', (xx, y, 1.34*s), Z, .064, .046, 6)
            cyl('Nickel', (xx, y, 1.364*s), Z, .027, .01, 12)
        part('Slide' + tag)
        box('Gunmetal', (cx, y, s*1.078), (.328, .304, .162), bevel=.022)
        cyl('Nickel', (cx-.513, y, s*1.078), X, .058, .98, 18)
        for t in (-1, 1):
            box('Brass', (cx, y+t*.135, s*1.078), (.33, .044, .174))

        part('Chassis')
        for t in (-1, 1):
            box('Steel', (-2.65, y+t*.18, s*1.078), (1.37, .045, .145), bevel=.008)
        box('Gunmetal', (-2.068, y, s*1.068), (.102, .43, .145), bevel=.013)
        beam('Gunmetal', (-2.068, y+.19, s*1.068), (-1.814, 1.94, s*1.068), .076, .079)
        cyl('DeepJade', (-3.72, y, s*1.033), X, .337, .87, 40, .029)
        for dx in (-.43, .43):
            cyl('Gunmetal', (-3.72+dx, y, s*1.033), X, .358, .084, 40, .012)
            cyl('Brass', (-3.72+dx*.84, y, s*1.033), X, .342, .034, 40)
            bolts('Nickel', (-3.72+dx*1.11, y, s*1.033), X, .284, 12, .023, .03)
        cyl('Steel', (-4.23, y, s*1.033), X, .204, .108, 32, .012)
        cyl('Brass', (-4.28, y, s*1.033), X, .122, .036, 24, .012)
        box('Gunmetal', (-3.72, 1.638, s*1.033), (.812, .249, .443), bevel=.036)
        box('Brass', (-3.72, 1.69, s*1.033), (.834, .035, .457))


def chassis():
    part('Chassis')
    box('Iron', (.03, 1.66, 0), (9.04, .48, 1.32), bevel=.034)
    box('Gunmetal', (.035, 1.985, 0), (9.35, .119, 1.342), bevel=.015)
    box('Black', (-3.86, 1.16, 0), (1.87, .48, 1.25), bevel=.044)
    for s in (-1, 1):
        z = s*1.214
        box('Gunmetal', (.035, 1.985, s*1.121), (9.35, .119, .186), bevel=.012)
        for a, b in [(-4.64, -1.78), (-.62, .04), (1.20, 1.86), (3.02, 4.71)]:
            box('Gunmetal', ((a+b)/2, 1.985, s*.8495), (b-a, .119, .357))
        box('Vermilion', (.035, 1.965, z), (9.36, .079, .041))
        box('PaleGold', (.035, 2.015, z), (9.36, .017, .044))
        box('Oxide', (.04, 1.705, .627*s), (9.018, .113, .1))
        for j in range(18):
            cyl('Iron', (-4.39 + j*.517, 1.965, z*1.021), Z, .022, .023, 8)
        for x in DRIVE:
            # Splashers hug the upper arc of each driving wheel.
            sector('DeepJade', x, 1.235, s*.84, .886, .963, .447, .71, pi-.71, 22)
            sector('Brass', x, 1.235, s*1.068, .911, .942, .016, .71, pi-.71, 22)
        for x in PILOT:
            box('Iron', (x, 1.192, s*.537), (.327, .823, .301), bevel=.041)
            cyl('Steel', (x, .83, s*.551), Z, .193, .287, 22, .019)
            for j in range(4):
                box('Steel' if j % 2 else 'Gunmetal', (x, 1.12+j*.067, s*.606),
                    (.535+j*.142, .055, .143), bevel=.01)
            for dx in (-.356, .356):
                box('Iron', (x+dx, 1.379, s*.593), (.079, .254, .175))
        for x in (-4.54, 4.626):
            t = -1 if x < 0 else 1
            if s == 1:
                box('Vermilion', (x, 1.79, 0), (.193, .375, 2.594), bevel=.031)
                box('Iron', (x+t*.212, 1.79, 0), (.4, .182, .229), bevel=.025)
                box('Steel', (x+t*.421, 1.79, 0), (.181, .26, .353), bevel=.032)
                for j in range(-6, 7):
                    cyl('Gunmetal', (x+.101*t, 1.701, j*.192), X, .028, .025, 8)
            cyl('Steel', (x+.225*t, 1.823, .902*s), X, .114, .3, 24)
            cyl('Iron', (x+.396*t, 1.823, .902*s), X, .208, .074, 32, .016)
            cyl('Gunmetal', (x+.428*t, 1.823, .902*s), X, .165, .033, 28, .009)
        # Low pilot with narrow slats on the front, and rear access steps.
        beam('Vermilion', (-5.304, .561, 0), (-4.983, .561, 1.242*s), .147, .101, Y, .019)
        for i in range(1, 9):
            beam('Oxide' if i < 8 else 'Vermilion', (-5.29+i*.038, .61, i*.154*s),
                 (-4.62, 1.633, i*.149*s), .062, .077, Z, .012)
        for x in (3.94, 4.63):
            box('Iron', (x, 1.46, 1.208*s), (.079, 1.058, .057))
        for j in range(3):
            box('Gunmetal', (4.285, .986+.338*j, 1.209*s), (.774, .078, .406), bevel=.009)
            box('Brass', (4.285, .987+.338*j, 1.413*s), (.771, .04, .019))
    beam('Vermilion', (-5.302, .563, 0), (-4.625, 1.633, 0), .101, .137, Z, .013)


def boiler():
    part('Boiler')
    y = 2.874
    cyl('Jade', (.015, y, 0), X, .852, 5.532, 72, .033)
    cyl('Gunmetal', (-3.38, y, 0), X, .863, 1.416, 72, .037)
    box('Iron', (-3.44, 2.195, 0), (1.062, .323, 1.217), bevel=.084)
    for x in (-4.002, -2.742, -2.583, -1.413, -.048, 1.243, 2.258):
        rim('Brass' if x > -3 else 'Steel', (x, y, 0), X, .883, .042, .075, 64, .009)
        if x > -2.56:
            for dx in (-.071, .071):
                rim('PaleGold', (x+dx, y, 0), X, .856, .012, .014, 64)
    for x in (-3.904, -2.863):
        for i in range(27):
            d = polar(Z, Y, i*TAU/32 - .98)
            cyl('Iron', add((x, y, 0), mul(d, .867)), d, .029, .026, 8)
    # Front door, seal, number plate and latches.
    part('Smokebox')
    n = (-1, 0, 0)
    cyl('Iron', (-4.117, y, 0), X, .836, .125, 72, .034)
    bolts('Steel', (-4.186, y, 0), X, .782, 40, .023, .024)
    turn('Gunmetal', (-4.18, y, 0), n,
         [(0, 0), (0, .708), (.063, .702), (.105, .668), (.164, .51), (.184, .312), (.184, 0)], 72)
    hoop('Brass', (-4.247, y, 0), X, .693, .021, 64)
    for i in range(10):
        d = polar(Z, Y, TAU*(i+.5)/10)
        p = add((-4.312, y, 0), mul(d, .68))
        box('Steel', p, (.116, .18, .061), (X, d, cross(X, d)), bevel=.014)
        cyl('Brass', add(p, (-.059, 0, 0)), X, .044, .04, 6)
    for h in (-.203, .203):
        box('Iron', (-4.331, y+h, -.462), (.116, .103, .554), bevel=.019)
        cyl('Nickel', (-4.317, y+h, -.738), Y, .061, .194, 16, .008)
    cyl('Brass', (-4.385, y, 0), X, .342, .095, 56, .016)
    cyl('Vermilion', (-4.435, y, 0), X, .298, .022, 56)
    rim('PaleGold', (-4.449, y, 0), X, .277, .009, .008, 48)
    number((-4.459, y, 0), n, .273)
    # Flared chimney with a hollow mouth.
    part('Chimney')
    base = (-3.36, 3.665, 0)
    turn('Iron', base, Y, [(0, .41), (.111, .401), (.16, .292), (.233, .228), (.436, .246),
                          (.775, .358), (.852, .364), (.895, .405), (.94, .405), (.958, .373),
                          (.958, .292), (.85, .284), (.378, .17), (.378, 0)], 56)
    cyl('Black', add(base, (0, .4, 0)), Y, .17, .024, 36)
    for h, r, d in [(.151, .337, .058), (.742, .361, .052), (.88, .404, .036)]:
        rim('Brass', add(base, (0, h, 0)), Y, r, .052, d, 48, .008)
    # Headlight and lower marker lamps.
    part('Lamps')
    box('Iron', (-4.045, 3.766, 0), (.424, .375, .268), bevel=.049)
    cyl('Gunmetal', (-4.072, 3.975, 0), X, .269, .545, 40, .046)
    for x in (-4.36, -3.923):
        rim('Brass', (x, 3.975, 0), X, .283, .048, .067, 40, .012)
    cyl('Glass', (-4.375, 3.975, 0), X, .222, .043, 40, .012)
    for h in (-.09, 0, .09):
        w = sqrt(.218**2-h**2)
        rod('Brass', (-4.401, 3.975+h, -w), (-4.401, 3.975+h, w), .009, 6)
    for s in (-1, 1):
        for x, t in [(-4.36, -1), (4.806, 1)]:
            box('Gunmetal', (x, 2.165, .978*s), (.169, .256, .125))
            cyl('Brass', (x, 2.302, .978*s), X, .133, .2, 24, .012)
            cyl('Glass' if t < 0 else 'Ruby', (x+.093*t, 2.302, .978*s), X, .104, .058, 24, .016)

    part('SteamDomes')
    for x, r, h, m in [(-1.937, .336, .548, 'Jade'), (.589, .426, .694, 'Jade')]:
        o = (x, 3.635, 0)
        turn(m, o, Y, [(0, r*1.23), (.117, r*1.21), (.201, r), (h*.67, r), (h*.8, r*.972),
                       (h*.904, r*.816), (h*.978, r*.504), (h, r*.235), (h, 0)], 44)
        rim('Brass', (x, 3.771, 0), Y, r*1.207, .134, .061, 44, .01)
        rim('PaleGold', (x, 3.635+h*.654, 0), Y, r*1.017, .034, .027, 44, .008)
        cyl('Brass', (x, 3.646+h, 0), Y, .101, .058, 24, .015)
    # Whistle, safety valves and bell supported by a yoke.
    for z in (-.167, .167):
        cyl('Gunmetal', (1.601, 3.817, z), Y, .122, .285, 20, .011)
        cyl('Brass', (1.601, 4.009, z), Y, .083, .244, 18, .008)
        cyl('Copper', (1.601, 4.099, z), Y, .106, .056, 18, .007)
    for s in (-1, 1):
        rod('Iron', (-.768, 3.691, s*.23), (-.768, 4.058, s*.23), .037)
    rod('Steel', (-.768, 4.064, -.261), (-.768, 4.064, .261), .033)
    turn('Brass', (-.768, 3.789, 0), Y,
         [(0, .176), (0, .211), (.041, .209), (.072, .159), (.167, .122), (.218, .108),
          (.251, .07), (.251, 0)], 32)
    cyl('Iron', (-.768, 3.812, 0), Y, .035, .128, 10)

    part('Pipework')
    for s in (-1, 1):
        # Continuous handrail above the boiler centreline.
        for x in (-3.818, -2.867, -2.116, -1.002, .267, 1.034, 2.11):
            rod('Brass', (x, 3.165, s*.767), (x, 3.222, s*.951), .022, 10)
            cyl('Brass', (x, 3.222, s*.951), X, .054, .055, 12)
        pipe('Nickel', [(-4.043, 3.185, s*.817), (-4.043, 3.222, s*.951),
                        (2.395, 3.222, s*.951)], .025)
        # Two independent feeds to the cylinder and cab.
        pipe('Copper', [(2.471, 2.589, s*.912), (-2.249, 2.589, s*.912),
                        (-2.249, 2.252, s*.912), (-3.692, 2.252, s*.912),
                        (-3.692, 1.741, s*1.041)], .055, .138)
        pipe('Brass', [(2.483, 2.435, s*.856), (-1.874, 2.435, s*.856),
                       (-1.874, 2.225, s*.856), (-1.874, 2.225, s*.581)], .028)
        for x in (-2.083, -1.46, -.815, -.044, .708, 1.457, 2.152):
            cyl('Brass', (x, 2.589, s*.912), X, .073, .06, 10)
        pipe('Gunmetal', [(-3.67, 3.001, .744*s), (-3.67, 3.001, 1.047*s),
                          (-3.67, 1.719, 1.047*s)], .115, .208, 16)
        for h in (2.209, 2.815):
            cyl('Brass', (-3.67, h, 1.047*s), Y, .135, .067, 16)
        cyl('Gunmetal', (-2.251, 2.587, s*.954), Z, .134, .162, 24, .012)
        valve((-2.251, 2.587, s*1.089), mul(Z, s), .197)
        # Side plate and wing motif.
        box('Brass', (-.735, 2.945, s*.882), (.97, .329, .061), bevel=.024)
        box('DeepJade', (-.735, 2.945, s*.917), (.919, .284, .019), bevel=.008)
        for t in (-1, 1):
            for k in range(3):
                w = .243-k*.05
                box('PaleGold', (-.735+t*(.162+w/2), 3.005-k*.059, s*.933), (w, .028, .016))
        number((-.735, 2.945, s*.934), mul(Z, s), .171)


def cab():
    part('Cab')
    # Slightly cambered double-skinned canopy with overhanging brass drip rails.
    for j in range(-10, 10):
        def at(t):
            return (3.515, 4.513-.234*(t/10)**2, 1.437*t/10)
        a, b = at(j), at(j+1)
        beam('DeepJade', a, b, .132, 2.93, X)
        for x in (2.046, 4.984):
            beam('Brass', (x, a[1], a[2]), (x, b[1], b[2]), .068, .03, X)
    for j in range(-4, 5):
        z = j * .284
        y = 4.513-.234*(z/1.437)**2
        cyl('Pine', (3.515, y+.061, z), X, .022, 2.872, 9)
    box('Pine', (3.563, 4.267, 0), (2.462, .267, 2.272))
    box('DeepJade', (3.616, 4.606, 0), (.766, .186, .919), bevel=.062)
    for j in range(6):
        box('Gunmetal', (3.381+j*.097, 4.704, 0), (.047, .031, .752))
    box('Jade', (2.458, 2.654, 0), (.166, 1.245, 2.38))
    box('Pine', (2.458, 3.679, 0), (.166, .982, 1.484))
    box('Jade', (2.458, 4.101, 0), (.166, .196, 2.38))
    box('Timber2', (3.545, 2.133, 0), (2.281, .177, 2.361))
    for j in range(-6, 7):
        box('Timber' if j % 3 else 'Oak', (3.568, 2.229, j*.171), (2.21, .036, .164))
    for s in (-1, 1):
        z = 1.154*s
        box('Brass', (3.515, 4.278, 1.428*s), (2.95, .048, .043))
        box('Jade', (3.147, 2.595, z), (1.537, 1.127, .135), bevel=.025)
        box('DeepJade', (3.568, 4.068, z), (2.378, .262, .14))
        for x in (2.461, 3.822, 4.688):
            box('Jade', (x, 3.11, z), (.166, 2.113, .151), bevel=.02)
            box('Brass', (x, 3.509, 1.237*s), (.026, 1.133, .019))
        # Side window has two lights and a central mullion. Rear opening is the door.
        box('Oak', (3.126, 3.55, z), (.073, .814, .126))
        for x in (2.552, 3.729):
            box('Brass', (x, 3.548, 1.227*s), (.048, .831, .038))
        for y in (3.151, 3.925):
            box('Brass', (3.146, y, z), (1.244, .056, .197))
        box('Oak', (3.151, 3.131, s*1.066), (1.267, .058, .15))
        for x in (3.926, 4.589):
            pipe('Brass', [(x, 2.386, s*1.146), (x, 2.386, s*1.311),
                           (x, 3.554, s*1.311), (x, 3.554, s*1.146)], .026)
        for h in (2.218, 3.041, 4.077):
            box('PaleGold', (3.137, h, s*1.234), (1.439, .026, .019))
        for x in (2.539, 3.74):
            box('PaleGold', (x, 2.63, s*1.235), (.023, .813, .018))
        for i in range(8):
            cyl('Gunmetal', (2.51+i*.181, 2.116, 1.228*s), Z, .022, .027, 8)
        for zz in (.751, 1.092):
            box('Brass', (2.369, 3.633, s*zz), (.046, .804, .053))
        for h in (3.266, 3.997):
            box('Brass', (2.369, h, s*.92), (.042, .048, .398))
        cyl('Brass', (3.137, 2.634, 1.249*s), Z, .348, .067, 48, .018)
        cyl('Enamel', (3.137, 2.634, 1.283*s), Z, .305, .018, 48)
        rim('PaleGold', (3.137, 2.634, 1.298*s), Z, .278, .009, .014, 44)
        number((3.137, 2.634, 1.302*s), mul(Z, s), .29)
        box('DeepJade', (4.675, 2.553, s*.773), (.117, .895, .78), bevel=.014)
        box('Oak', (4.675, 3.013, s*.773), (.144, .06, .817))
        for h in (2.352, 2.536, 2.72):
            box('Pine', (4.748, h, s*.775), (.066, .071, .625), bevel=.017)
        pipe('Brass', [(4.683, 3.005, s*.421), (4.683, 3.594, s*.421), (4.683, 3.594, s*1.145)], .023)
    controls()


def marking(text, o, h):
    """Small strokes for the numbers and pressure unit on the dials."""
    strokes = {
        '0': [[(-3,-5), (-3,5), (3,5), (3,-5), (-3,-5)]],
        '1': [[(-2,3), (0,5), (0,-5)], [(-3,-5), (3,-5)]],
        '2': [[(-3,5), (3,5), (3,0), (-3,0), (-3,-5), (3,-5)]],
        '4': [[(-3,5), (-3,-1), (3,-1)], [(2,5), (2,-5)]],
        '6': [[(3,5), (-3,5), (-3,-5), (3,-5), (3,0), (-3,0)]],
        '8': [[(-3,0), (-3,5), (3,5), (3,-5), (-3,-5), (-3,0), (3,0)]],
        'B': [[(-3,-5), (-3,5), (2,5), (3,3), (2,0), (3,-2), (2,-5), (-3,-5)], [(-3,0), (2,0)]],
        'A': [[(-3,-5), (0,5), (3,-5)], [(-2,-1), (2,-1)]],
        'R': [[(-3,-5), (-3,5), (3,5), (3,0), (-3,0)], [(-1,0), (3,-5)]],
    }
    for i, char in enumerate(text):
        shift = (i - (len(text)-1)*.5) * 10
        for stroke in strokes[char]:
            pts = [add(o, (0, dy*h/10, -(shift+dx)*h/10)) for dx, dy in stroke]
            for a, b in zip(pts, pts[1:]):
                beam('Enamel', a, b, h*.132, .0015, X)


def dial(center, radius, needle):
    x, y, z = center
    r = radius
    cyl('Iron', center, X, r, .121, 40, .015)
    cyl('Ivory', (x+.074, y, z), X, r*.894, .017, 40)
    rim('Brass', (x+.076, y, z), X, r, .131*r, .044, 44, .008)
    rim('Enamel', (x+.085, y, z), X, .817*r, .016*r, .004, 40)
    for j in range(31):
        a = (-.78+j*.052)*pi
        v = (0, cos(a), -sin(a))
        p = add((x+.089, y, z), mul(v, .79*r))
        length_tick = .196 if j % 5 == 0 else .098
        beam('Vermilion' if j > 24 else 'Enamel', p, sub(p, mul(v, length_tick*r)),
             r*(.045 if j % 5 == 0 else .023), .004, X)
        if j % 5 == 0:
            marking(str(2*j//5), add((x+.09, y, z), mul(v, .494*r)), .123*r)
    v = (0, cos(needle), -sin(needle))
    p = (x+.098, y, z)
    beam('Vermilion', add(p, mul(v, -.26*r)), add(p, mul(v, .756*r)), .066*r, .006, X)
    cyl('Enamel', (x+.103, y, z), X, r*.105, .01, 16)
    cyl('Brass', (x+.115, y, z), X, r*.052, .025, 12)
    marking('BAR', (x+.09, y-.364*r, z), .102*r)
    for a in (.25*pi,.75*pi,1.25*pi,1.75*pi):
        dy, dz = cos(a)*r*.935, sin(a)*r*.935
        cyl('Steel', (x+.099, y+dy, z+dz), X, r*.039, .008, 9)


def controls():
    part('Backhead')
    y = 2.874
    cyl('Gunmetal', (2.771, y, 0), X, .839, .304, 64, .036)
    hoop('Brass', (2.927, y, 0), X, .789, .025, 56)
    bolts('Steel', (2.945, y, 0), X, .737, 36, .029)
    box('Gunmetal', (2.829, 2.493, 0), (.281, .527, 1.487), bevel=.042)
    box('Steel', (2.998, 2.619, 0), (.136, .502, .845), bevel=.055)
    box('Iron', (3.072, 2.619, 0), (.066, .383, .729), bevel=.032)
    box('Fire', (3.109, 2.626, 0), (.027, .242, .577))
    for j in range(-4, 5):
        box('Iron', (3.137, 2.619, j*.073), (.036, .311, .034), bevel=.009)
    for s in (-1, 1):
        pipe('Copper', [(2.613, 3.948, s*.366), (2.995, 3.948, s*.366),
                        (2.995, 3.043, s*.366), (2.995, 3.043, s*.631),
                        (2.995, 2.278, s*.631)], .048, .092, 14)
        pipe('Brass', [(2.54, 3.81, s*.585), (2.855, 3.81, s*.585),
                       (2.855, 3.197, s*.585), (3.029, 3.197, s*.585)], .026)
        cyl('Steel', (3.032, 3.042, s*.565), X, .099, .23, 24)
        valve((3.186, 3.042, s*.565), X, .178, 'Vermilion', 6)
        for h in (2.49, 2.73, 3.644):
            cyl('Brass', (2.995, h, s*(.631 if h < 3 else .366)), Y, .071, .058, 10)
        box('Brass', (2.798, 2.847, s*.927), (.231, 1.17, .158), bevel=.031)
        box('Enamel', (2.928, 2.924, s*.927), (.057, .831, .119))
        for j in range(12):
            box('Ivory', (2.963, 2.585+j*.06, s*.93), (.01, .01, .065 if j % 2 else .093))
        rod('Nickel', (3.396, 2.24, s*.887), (3.396, 2.899, s*.887), .067)
        cyl('Brass', (3.396, 2.798, s*.887), Y, .118, .096, 22, .016)
        valve((3.396, 2.917, s*.887), Y, .203, 'Iron', 6)
        rod('Steel', (3.385, 2.623, s*.887), (3.547, 2.955, s*.693), .026)
        rod('Oak', (3.541, 2.943, s*.701), (3.61, 3.085, s*.616), .052)
        box('Timber', (4.334, 2.422, s*.804), (.44, .354, .483), bevel=.025)
        box('Oxide', (4.334, 2.639, s*.804), (.489, .106, .503), bevel=.046)
    part('Instruments')
    for s in (-1, 1):
        dial((3.074, 3.429, s*.414), .169, s*.831)
        pipe('Copper', [(2.929, 2.95, .119*s), (3.106, 2.95, .119*s),
                        (3.106, 3.181, .119*s), (2.985, 3.181, .119*s)], .024)
    dial((3.046, 3.561, 0), .231, .472)
    valve((3.198, 3.094, 0), X, .132, 'Brass', 5)
    cyl('Brass', (3.801, 4.106, 0), Y, .184, .077, 32, .008)
    cyl('Glass', (3.801, 4.045, 0), Y, .139, .084, 32, .023)


if __name__ == '__main__':
    track()
    chassis()
    wheels()
    boiler()
    cab()
    export()
