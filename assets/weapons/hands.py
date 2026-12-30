# Builds the first-person hands: python3.13 (bpy numpy pillow scipy)  python hands.py [out.glb] [texture size]
# hand_src.npz: right hand and forearm cut from MakeHuman's base mesh hm08 (CC0) as an average young man, with its rig weights.
# Hand frame, metres: wrist at 0, -z along the fingers, +y back of the hand, +x little finger side. 18 bones: forearm, hand, thumb 1-3 .. little finger 1-3, upper arm (from the same elbow as the forearm, moves only the sleeve).
# Meshes: 0 sleeve, 1 glove, 2 bare hand. Textures are computed from the rest position of every texel: colour, normal map, mask (R tint, G roughness, B metal) like the guns.
import bpy, io, json, math, os, struct, sys
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
D = np.load(HERE + '/hand_src.npz')
JP, TIP = D['j'].astype(float), D['t'].astype(float)
PARENT = [-1, 0] + [1 if b == 0 else 2 + 3 * a + b - 1 for a in range(5) for b in range(3)]
JP[0] = JP[0] * .96
END = np.array([JP[1], JP[8]] + [(JP[2 + 3 * a + b + 1] if b < 2 else TIP[a]) for a in range(5) for b in range(3)])      # far end of every bone
nz = lambda a: a / np.linalg.norm(a, axis=-1, keepdims=True)
sst = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(np.clip((x - a) / (b - a), 0, 1))


def frame(k):  # finger bone: along it, across it (the joint's hinge), its back
    d = nz(END[k] - JP[k])
    up = np.array([-.62, .55, .56]) if 2 <= k <= 4 else np.array([0, 1., 0])                          # the thumb nail looks sideways
    b = nz(up - d * (up @ d))
    return d, np.cross(d, b), b


FR = [frame(k) for k in range(17)]


# ---------- meshes ----------
def obj(v, f, w=None):
    me = bpy.data.meshes.new('m')
    me.from_pydata([tuple(p) for p in np.asarray(v, float).tolist()], [], [list(dict.fromkeys(q)) for q in np.asarray(f).tolist()])
    o = bpy.data.objects.new('m', me)
    bpy.context.collection.objects.link(o)
    if w is not None:
        for b in range(17):
            g = o.vertex_groups.new(name=str(b))
            for i in np.nonzero(w[:, b] > .002)[0]: g.add([int(i)], float(w[i, b]), 'REPLACE')
    return o


def baked(o):  # modifiers applied: positions, polygons, weights
    me = bpy.data.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get()))
    v = np.empty(len(me.vertices) * 3, 'f4')
    me.vertices.foreach_get('co', v)
    w = np.zeros((len(me.vertices), 17))
    for x in me.vertices:
        for g in x.groups: w[x.index, g.group] = g.weight
    return v.reshape(-1, 3).astype(float), [list(p.vertices) for p in me.polygons], w


def normals(v, f):
    n = np.zeros_like(v)
    for q in f:
        c = np.cross(v[q[1]] - v[q[0]], v[q[2]] - v[q[0]])
        for i in q: n[i] += c
    return nz(n + 1e-12)


def smooth(v, f, m, k):  # relax the vertices by m (0..1), k times
    e = {tuple(sorted((q[i], q[i - 1]))) for q in f for i in range(len(q))}
    e = np.array(sorted(e))
    for _ in range(k):
        s, c = np.zeros_like(v), np.zeros(len(v))
        for a, b in ((0, 1), (1, 0)): np.add.at(s, e[:, a], v[e[:, b]]), np.add.at(c, e[:, a], 1)
        v = v + (s / c[:, None] - v) * m[:, None] * .5
    return v


def subdiv(v, f, w, n=1):
    o = obj(v, f, w)
    m = o.modifiers.new('s', 'SUBSURF')
    m.levels = m.render_levels = n
    r = baked(o)
    bpy.data.objects.remove(o)
    return r


P0, F0, W0 = D['v'].astype(float), [list(dict.fromkeys(q)) for q in D['f'].tolist()], D['w'].astype(float)
bones = lambda p: (np.argmin([np.linalg.norm(p - (JP[k] + np.clip(((p - JP[k]) @ (END[k] - JP[k])) / ((END[k] - JP[k]) @ (END[k] - JP[k])), 0, 1)[:, None] * (END[k] - JP[k])), axis=1) + (.004 if k < 2 else 0) for k in range(17)], 0))


def crop(v, f, w, keep):
    f = [q for q in f if all(keep[i] for i in q)]
    u = sorted({i for q in f for i in q})
    ix = {a: b for b, a in enumerate(u)}
    return v[u], [[ix[i] for i in q] for q in f], w[u]


def glove():
    v, w = P0.copy(), W0
    n = normals(v, F0)
    tipm = np.max([sst(.016, .008, np.linalg.norm(v - (TIP[a] + .004 * nz(JP[4 + 3 * a] - TIP[a])), axis=1)) for a in range(5)], 0)
    v = smooth(v, F0, .15 + .85 * tipm, 6)                                                            # no nails under the cloth
    v = v + normals(v, F0) * (.0014 + .0007 * tipm)[:, None]
    v, f, w = crop(v, F0, w, v[:, 2] < .030)
    return subdiv(v, f, w)


def skin():
    v, f, w = crop(P0, F0, W0, P0[:, 2] < .075)
    return subdiv(v, f, w)


def nearest_w(tree, faces, w, p):  # weights of the surface under a point
    r = np.empty((len(p), 17))
    for i, q in enumerate(p):
        k = tree.find_nearest(Vector(q))[2]
        r[i] = w[faces[k]].mean(0)
    return r


def patch(base, c, d, x, up, L, W, h, nu=9, nv=9, r=.35, crown=0, prof=None):  # raised pad laid on the glove: centre, along, across, out; half length / width; prof(u, v) shapes the top
    v, f, w = base
    tree = BVHTree.FromPolygons([tuple(p) for p in v], f)
    g = np.linspace(-1, 1, nu), np.linspace(-1, 1, nv)
    top, rim = np.zeros((nu, nv, 3)), np.zeros((nu, nv, 3))
    for i, a in enumerate(g[0]):
        for j, b in enumerate(g[1]):
            k = max(abs(a), abs(b)) / max(math.hypot(a, b), 1e-9) if r > .99 else 1                   # square to round
            aa, bb = a * (1 + (k - 1) * r), b * (1 + (k - 1) * r)
            q = c + d * aa * L + x * bb * W
            hit = tree.ray_cast(Vector(q + up * .03), Vector(-up))
            s = np.array(hit[0]) if hit[0] else q
            e = min(1 - abs(a), 1 - abs(b))
            y = h * (sst(-.02, .42, e) ** .6) * (1 + crown * (1 - bb * bb)) * (prof(aa, bb) if prof else 1)
            top[i, j] = s + up * (y - .0006)
    V = top.reshape(-1, 3)
    id_ = lambda i, j: i * nv + j
    F = [[id_(i, j), id_(i, j + 1), id_(i + 1, j + 1), id_(i + 1, j)] for i in range(nu - 1) for j in range(nv - 1)]
    if np.cross(V[F[len(F) // 2][1]] - V[F[len(F) // 2][0]], V[F[len(F) // 2][2]] - V[F[len(F) // 2][0]]) @ up < 0: F = [q[::-1] for q in F]
    return V, F, nearest_w(tree, f, w, V)


def tube(rings, w, n=40):  # rings: (centre, right, up, radius fn(angle))
    V, W = [], []
    for k, (c, x, y, r) in enumerate(rings):
        for i in range(n):
            a = 2 * math.pi * i / n
            q = r(a)
            V.append(c + x * q[0] * math.cos(a) + y * q[1] * math.sin(a)), W.append(w[k])
    m = len(rings)
    F = [[k * n + i, k * n + (i + 1) % n, (k + 1) * n + (i + 1) % n, (k + 1) * n + i] for k in range(m - 1) for i in range(n)]
    return np.array(V), F, np.array(W)


def sleeve():
    rng = np.random.default_rng(4)
    ph = rng.uniform(0, 6.28, (6, 3))
    I, el = np.eye(18), JP[0, 2]
    wr = lambda z: I[1] * (1 - (t := float(sst(-.02, .045, z)))) + I[0] * t if z < .1 else I[0] * (1 - (t := float(sst(el - .05, el + .05, z)))) + I[17] * t

    def r(z, k):  # jacket cloth: bunched folds that run round the arm at a slant
        base = np.interp(z, [.0, .02, .05, .10, .17, .26, .40], [.0375, .0400, .0425, .0455, .0490, .0520, .0580])
        fo = lambda a: sum(.0011 * math.sin(m * a + 2 * math.pi * z / l + ph[i, 0]) for i, (m, l) in enumerate(((1, .031), (2, .045), (3, .060), (1, -.052), (2, -.028)))) * float(sst(.012, .05, z))
        return lambda a: (base * 1.02 + fo(a) + k, base * .86 + fo(a) + k)
    ax = lambda z: np.array([np.interp(z, [0, .25], [-.001, .004]), np.interp(z, [0, .25], [-.0035, -.012]), z])
    X, Y = np.array([1., 0, 0]), np.array([0, 1., 0])
    zs = np.r_[np.linspace(.0305, .34, 78), np.linspace(.36, .56, 9)]                                    # past the elbow, the upper arm runs out of the picture
    parts = [(tube([(ax(z), X, Y, r(z, 0)) for z in zs], [wr(z) for z in zs], 48), 10)]
    hem = [(.0345, -.004), (.0295, -.0035), (.0265, -.0008), (.0262, .0012), (.0275, .0024), (.034, .0027), (.0415, .0026), (.0432, .0014), (.0436, -.001)]
    parts.append((tube([(ax(z), X, Y, r(.0305, k)) for z, k in hem], [wr(z) for z, _ in hem], 48), 11))   # rolled hem
    return parts


def cuff(base):  # neoprene cuff of the glove, a strap over it with a tab
    wr = lambda z: np.eye(17)[1] * (1 - t) + np.eye(17)[0] * t if (t := float(sst(-.02, .045, z))) is not None else 0
    v = base[0]

    def rad(z, k):  # follows the wrist
        m = np.abs(v[:, 2] - z) < .006
        q = v[m]
        cx, cy = (q[:, 0].min() + q[:, 0].max()) / 2, (q[:, 1].min() + q[:, 1].max()) / 2
        a, b = (q[:, 0].max() - q[:, 0].min()) / 2 + k, (q[:, 1].max() - q[:, 1].min()) / 2 + k
        return np.array([cx, cy, z]), (lambda t: (a, b))
    X, Y = np.array([1., 0, 0]), np.array([0, 1., 0])
    mk = lambda prof: tube([(rad(np.clip(z, -.004, .022), 0)[0] * [1, 1, 0] + [0, 0, z], X, Y, rad(np.clip(z, -.004, .022), k)[1]) for z, k in prof], [wr(z) for z, _ in prof], 48)
    out = [(mk([(-.0030, -.0010), (-.0026, .0009), (-.0010, .0017), (.012, .0019), (.030, .0022), (.040, .0024), (.0410, .0008)]), 5)]
    out.append((mk([(.0035, .0010), (.0037, .0034), (.0050, .0040), (.0190, .0040), (.0203, .0034), (.0205, .0010)]), 6))
    return out


# ---------- texture ----------
def h2(p):
    p = np.floor(p).astype(np.int64)
    k = (p[..., 0] * 374761393 + p[..., 1] * 668265263 + p[..., 2] * 2147483647) & 0xffffffff
    k = ((k ^ (k >> 13)) * 1274126177) & 0xffffffff
    return ((k ^ (k >> 16)) & 0xffff) / 65535.


def noise(p, s, o=3):  # value noise, features s metres across
    r, a, t = 0, .5, 0
    for _ in range(o):
        q = p / s + 100.3
        i = np.floor(q)
        f = q - i
        f = f * f * (3 - 2 * f)
        c = 0
        for dx in (0, 1):
            for dy in (0, 1):
                for dz in (0, 1):
                    c = c + h2(i + np.array([dx, dy, dz])) * np.where(dx, f[..., 0], 1 - f[..., 0]) * np.where(dy, f[..., 1], 1 - f[..., 1]) * np.where(dz, f[..., 2], 1 - f[..., 2])
        r, t, a, s = r + a * c, t + a, a * .5, s * .5
    return r / t


def fing(p, k):  # finger-bone coordinates: metres along the finger from its knuckle, angle round it (0 back, +-pi pad), distance out
    a = np.maximum((k - 2) // 3, 0)
    d, x, b = (np.array([FR[i][j] for i in range(17)])[k] for j in range(3))
    q = p - JP[k]
    t = (q * d).sum(-1)
    L = np.zeros(17)
    for i in range(3, 17):
        if (i - 2) % 3: L[i] = L[i - 1] + np.linalg.norm(JP[i] - JP[i - 1])
    tot = np.array([sum(np.linalg.norm(END[2 + 3 * c + j] - JP[2 + 3 * c + j]) for j in range(3)) for c in range(5)])
    return t + L[k], np.arctan2((q * x).sum(-1), (q * b).sum(-1)), tot[a], a, L


line = lambda x, w: np.exp(-(x / w) ** 2)
C = lambda *c: np.array(c, float)


def creases(p):  # palm lines: two across under the fingers, one round the thumb, faded at their ends
    x, z = p[:, 0], p[:, 2]
    f = sst(-.045, -.030, x) * sst(.042, .026, x)
    return (line(z + .088 - 9 * (x - .012) ** 2, .0009) * f + line(z + .071 - .35 * x - 6 * x * x, .0009) * f * .8
            + line(np.hypot(x + .040, z + .036) - .036, .0010) * sst(-.030, -.018, x) * sst(-.005, -.015, z)) * .8


def surf(p, n, part, k):  # height (m), colour (linear), tint, roughness, metal for texels with rest position p
    N = len(p)
    h, col, tint, ro = np.zeros(N), np.zeros((N, 3)), np.zeros(N), np.full(N, .8)
    s, phi, tot, fa, L = fing(p, k)
    isf = k >= 2
    dors = n[:, 1]
    big, fine = noise(p, .018, 4), noise(p, .0016, 2)

    def put(m, c, t, r):
        nonlocal col, tint, ro
        m = np.clip(m, 0, 1)
        col, tint, ro = col * (1 - m[:, None]) + c * m[:, None], tint * (1 - m) + t * m, ro * (1 - m) + r * m
    J1, J2 = L[np.clip(3 + 3 * fa, 0, 16)], L[np.clip(4 + 3 * fa, 0, 16)]                              # where the two finger joints sit
    if part == 1:  # glove
        weave = np.sin(p[:, 0] * 5200) * np.sin((p[:, 2] + p[:, 1] * .5) * 5200)
        put(np.ones(N), C(.040, .042, .047), .62, .82)                                                # stretch cloth on the back
        h += weave * .00005 + (big - .5) * .0005
        side = np.where(isf & (fa > 0), np.abs(phi) - 1.75, np.where(isf, np.abs(phi) - 1.9, -(dors + .12) * -1 * -1))
        palm = np.where(isf, sst(-.05, .05, side), sst(.10, -.10, dors + .10))                        # leather pads: palm and inner fingers
        put(palm, C(.022, .0225, .024), .0, .76)
        h += palm * ((noise(p, .0035, 3) - .5) * .0002 + .00035)
        sm = np.where(isf, side * .008, (dors + .10) * .012)                                          # seam between the two, with stitches
        run = np.where(isf, s, p[:, 2] + p[:, 0] * .4)
        h -= line(sm, .0006) * .0007
        st = line(sm - .0017, .00035) * sst(-.2, .4, np.sin(run * 2 * math.pi / .0032))
        h += st * .0004
        put(st * .8, C(.16, .165, .17), 0, .7)
        tip = isf * sst(tot - .0215, tot - .0205, s)                                                  # fingertip caps
        put(tip * (1 - palm), C(.020, .0205, .022), 0, .70)
        h += tip * .0004 - isf * line(s - tot + .021, .0006) * .0007
        grip = tip * palm * sst(-.1, .3, np.sin(s * 2 * math.pi / .0026))                             # ribbed pads
        h += grip * .00035
        for J in (J1, J2):                                                                            # cloth bunches over the joints
            r_ = np.exp(-((s - J) / .0065) ** 2) * isf * (fa >= 0)
            h += r_ * (1 - palm) * np.sin((s - J) * 2 * math.pi / .0034 + .8 * np.sin(phi * 2)) * .00035
        cr = (~isf) * palm * creases(p)
        h -= cr * .0007
        he = (~isf) * palm * sst(.024, .020, np.hypot((p[:, 0] - .022), (p[:, 2] + .045) * .72))       # heel pad
        put(he, C(.030, .0305, .032), 0, .5)
        h += he * .0008 + he * weave * .0001
        col *= (.82 + .36 * big)[:, None]
    elif part in (2, 3, 4):  # guards: 2 knuckle shell, 3 finger pads, 4 back plate
        put(np.ones(N), C(.030, .031, .034), 0, .42)
        h += (fine - .5) * .00005
        if part == 2:
            r_ = sst(.2, .5, np.sin(p[:, 0] * 2 * math.pi / .0225 + 1.1)) * 0
            put(r_, C(.02, .02, .02), 0, .6)
        if part == 3: h -= line(np.mod(s + .001, .0042) - .0021, .0006) * .0006
        if part == 4:
            put(sst(.0009, .0004, np.abs(p[:, 0] + .009 - (p[:, 2] + .06) * .0)) * 0 + 1, C(.036, .038, .042), .5, .7)
            h += np.sin(p[:, 0] * 5200) * np.sin(p[:, 2] * 5200) * .00005
    elif part == 5:  # cuff
        put(np.ones(N), C(.026, .027, .030), .25, .85)
        h += np.sin(np.arctan2(p[:, 1], p[:, 0]) * 96) * .00028
    elif part == 6:  # strap with a teal edge
        put(np.ones(N), C(.034, .035, .039), .35, .75)
        h += np.sin(p[:, 2] * 4200) * .00008
        put(line(p[:, 2] - .0072, .0010) + 0, C(.02, .42, .46), 0, .5)
        for z in (.0060, .0180): h += line(p[:, 2] - z, .0003) * sst(-.2, .4, np.sin(np.arctan2(p[:, 1], p[:, 0]) * 70)) * .0003
    elif part in (10, 11):  # jacket sleeve, hem
        tw = np.sin((p[:, 2] * .8 + np.arctan2(p[:, 1] + .008, p[:, 0]) * .042) * 2 * math.pi / .0022)
        put(np.ones(N), C(.055, .062, .075) if part == 10 else C(.034, .037, .044), .85 if part == 10 else .55, .88)
        h += tw * .00009 + (big - .5) * .0014 * (part == 10) + (noise(p * [1, 1, 2.2], .012, 3) - .5) * .0012 * (part == 10)
        a = np.arctan2(p[:, 1] + .008, p[:, 0])
        for sgn in (-1, 1): h -= line((a - math.pi / 2 - .9 * sgn) * .045, .0007) * .0009
        if part == 10:
            sb = sst(.0004, 0, np.abs(p[:, 2] - .118) - .012)                                          # band on the forearm
            put(sb, C(.085, .092, .105), .9, .85)
            h += sb * .0007
            put(line(p[:, 2] - .1085, .0016), C(.02, .42, .46), 0, .6)
        col *= (.80 + .4 * noise(p, .03, 4))[:, None]
    elif part == 20:  # bare skin
        put(np.ones(N), C(.62, .355, .245), 0, .62)
        pal = np.where(isf, sst(1.5, 2.2, np.abs(phi)), sst(.1, -.35, dors))
        put(pal * .8, C(.70, .385, .285), 0, .6)
        kn = np.max([line(s - J, .008) for J in (J1, J2)], 0) * isf * (1 - pal) + (~isf) * np.max([line(np.linalg.norm(p - JP[2 + 3 * i], axis=1), .014) for i in range(1, 5)], 0) * (1 - pal)
        put(kn * .45, C(.60, .27, .20), 0, .62)
        tp = isf * sst(tot - .03, tot, s)
        put(tp * .5, C(.70, .31, .235), 0, .55)
        for J in (J1, J2):
            r_ = np.exp(-((s - J) / .0062) ** 2) * isf
            h -= r_ * (1 - pal) * np.maximum(np.sin((s - J) * 2 * math.pi / .0031 + .7 * np.cos(phi * 2)), 0) ** 3 * .00055
            h -= isf * pal * (line(s - J, .0007) + line(s - J - .0022, .0005) * .5) * .0009
        cr = (~isf) * pal * creases(p)
        h -= cr * .0006
        put(cr * .25 + isf * pal * np.max([line(s - J, .001) for J in (J1, J2)], 0) * .3, C(.46, .20, .15), 0, .6)
        te = (~isf) * (1 - pal) * np.max([line(p[:, 0] - (JP[2 + 3 * i, 0] * np.clip(-p[:, 2] / .11, 0, 1)), .003) for i in range(1, 5)], 0) * sst(-.02, -.05, p[:, 2]) * sst(-.115, -.09, p[:, 2])
        h += te * .0011                                                                               # tendons
        ve = sst(.05, 0, np.abs(noise(p * [1, .3, .55], .02, 2) - .5)) * (1 - pal) * (~isf)
        h += ve * .0005
        put(ve * .16, C(.40, .30, .28), 0, .6)
        h += (noise(p, .0011, 2) - .5) * .00022
        w_ = np.where(fa == 0, .0062, np.array([.006, .0056, .0060, .0056, .0046])[fa])
        q = (p - np.array([END[4 + 3 * a] for a in range(5)])[fa])
        dx = (q * np.array([FR[4 + 3 * a][1] for a in range(5)])[fa]).sum(-1)
        nail = isf * ((k - 2) % 3 == 2) * (np.abs(phi) < 1.25) * sst(1.0, .93, np.maximum(np.abs(dx) / w_, np.abs(s - tot + .0072) / .0074 * .98 + (np.abs(dx) / w_) ** 2 * .12))
        put(nail, C(.74, .43, .35), 0, .30)
        put(nail * sst(tot - .0022, tot - .0008, s), C(.76, .54, .46), 0, .35)
        put(nail * line(np.hypot(dx * .8, s - tot + .0150), .0025) * .7, C(.82, .60, .53), 0, .3)
        h += (1 - nail) * 0
        col *= (.90 + .20 * big)[:, None]
    return h, col, tint, ro


def raster(uv, tri, size):  # triangle and barycentrics under every texel
    T = np.full((size, size), -1, 'i4')
    Bc = np.zeros((size, size, 2), 'f4')
    U = uv * size - .5
    for i, t in enumerate(tri):
        a, b, c = U[t]
        x0, y0 = np.floor(np.minimum(np.minimum(a, b), c)).astype(int) - 1
        x1, y1 = np.ceil(np.maximum(np.maximum(a, b), c)).astype(int) + 2
        x0, y0, x1, y1 = max(x0, 0), max(y0, 0), min(x1, size), min(y1, size)
        d = (b[0] - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (b[1] - a[1])
        if abs(d) < 1e-12 or x1 <= x0 or y1 <= y0: continue
        X, Y = np.meshgrid(np.arange(x0, x1), np.arange(y0, y1))
        u = ((X - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (Y - a[1])) / d
        v = ((b[0] - a[0]) * (Y - a[1]) - (X - a[0]) * (b[1] - a[1])) / d
        e = 1.2 / max(math.sqrt(abs(d)), 1)
        m = (u > -e) & (v > -e) & (u + v < 1 + e)
        ins = (u >= 0) & (v >= 0) & (u + v <= 1)
        s = T[y0:y1, x0:x1]
        m &= ins | (s < 0)
        s[m] = i
        Bc[y0:y1, x0:x1][m] = np.stack([u, v], -1)[m]
    return T, Bc


def texture(P, Nn, uv, tri, part, size):
    T, Bc = raster(uv, tri, size)
    ys, xs = np.nonzero(T >= 0)
    t, bc = tri[T[ys, xs]], np.clip(Bc[ys, xs], -.2, 1.2).astype(float)
    b0 = 1 - bc.sum(1, keepdims=True)
    mix = lambda A: A[t[:, 0]] * b0 + A[t[:, 1]] * bc[:, :1] + A[t[:, 2]] * bc[:, 1:]
    p, n = mix(P), nz(mix(Nn))
    e1, e2 = P[tri[:, 1]] - P[tri[:, 0]], P[tri[:, 2]] - P[tri[:, 0]]
    q1, q2 = uv[tri[:, 1]] - uv[tri[:, 0]], uv[tri[:, 2]] - uv[tri[:, 0]]
    det = (q1[:, 0] * q2[:, 1] - q2[:, 0] * q1[:, 1])
    det = np.where(np.abs(det) < 1e-14, 1e-14, det)[:, None]
    tg, bt = (e1 * q2[:, 1:] - e2 * q1[:, 1:]) / det, (e2 * q1[:, :1] - e1 * q2[:, :1]) / det
    I = T[ys, xs]
    tg = nz(tg[I] - n * (tg[I] * n).sum(1, keepdims=True) + 1e-12)
    bt = nz(bt[I] - n * (bt[I] * n).sum(1, keepdims=True) + 1e-12)
    col, orm, nm = np.zeros((size, size, 3)), np.zeros((size, size, 3)), np.full((size, size, 3), .5)
    nm[..., 2] = 1
    pid = part[I]
    for k in np.unique(pid):
        m = pid == k
        q, nq = p[m], n[m]
        bn = bones(q)
        h, c, ti, ro = surf(q, nq, k, bn)
        E = .00022
        hx, hy = surf(q + tg[m] * E, nq, k, bn)[0], surf(q + bt[m] * E, nq, k, bn)[0]
        g = np.stack([-(hx - h) / E, -(hy - h) / E, np.ones(len(h))], 1)
        g[:, :2] = np.clip(g[:, :2], -1.4, 1.4)
        nm[ys[m], xs[m]] = nz(g) * .5 + .5
        col[ys[m], xs[m]], orm[ys[m], xs[m]] = c, np.stack([ti, ro, 0 * ro], 1)
    return col, orm, nm, T >= 0


def ao(o, size, img):
    sc = bpy.context.scene
    sc.render.engine, sc.cycles.samples, sc.render.bake.margin = 'CYCLES', 24, 8
    m = bpy.data.materials.new('ao')
    m.use_nodes = True
    t = m.node_tree.nodes.new('ShaderNodeTexImage')
    t.image = im = bpy.data.images.new(img, size, size, float_buffer=True)
    m.node_tree.nodes.active = t
    o.data.materials.clear(), o.data.materials.append(m)
    w = sc.world or bpy.data.worlds.new('w')
    sc.world = w
    w.light_settings.distance = .02
    bpy.ops.object.select_all(action='DESELECT')
    o.select_set(True)
    bpy.context.view_layer.objects.active = o
    bpy.ops.object.bake(type='AO')
    a = np.empty(size * size * 4, 'f4')
    im.pixels.foreach_get(a)
    return a.reshape(size, size, 4)[..., 0]


def build(parts, size, img):  # [((v, f, w), id)] -> mesh arrays and three JPEGs
    V, F, Wt, ids = [], [], [], []
    o = 0
    for (v, f, w), k in parts:
        V.append(v), Wt.append(w), F.extend([[i + o for i in q] for q in f]), ids.extend([k] * len(f))
        o += len(v)
    V, Wt = np.concatenate(V), np.concatenate(Wt)
    ob = obj(V, [q + q[-1:] * (4 - len(q)) for q in F])
    me = ob.data
    me.polygons.foreach_set('use_smooth', [True] * len(me.polygons))
    me.attributes.new('part', 'INT', 'FACE')
    me.attributes['part'].data.foreach_set('value', ids)
    bpy.context.view_layer.objects.active = ob
    ob.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.mesh.quads_convert_to_tris()
    bpy.ops.uv.smart_project(angle_limit=math.radians(66), island_margin=.003)
    bpy.ops.uv.select_all(action='SELECT'), bpy.ops.uv.average_islands_scale(), bpy.ops.uv.pack_islands(margin=.004, rotate=True)
    bpy.ops.object.mode_set(mode='OBJECT')
    n = len(me.loops)
    vi, uv, no = np.empty(n, 'i4'), np.empty(n * 2, 'f4'), np.empty(n * 3, 'f4')
    me.loops.foreach_get('vertex_index', vi), me.uv_layers.active.data.foreach_get('uv', uv), me.corner_normals.foreach_get('vector', no)
    uv, no = uv.reshape(-1, 2), no.reshape(-1, 3)
    pt = np.empty(len(me.polygons), 'i4')
    me.attributes['part'].data.foreach_get('value', pt)
    shade = ao(ob, size, img)
    P, tri = V[vi], np.arange(n).reshape(-1, 3)
    col, orm, nm, on = texture(P, no.astype(float), uv.astype(float), tri, pt, size)
    sh = np.clip(shade, 0, 1)[..., None] ** 1.1 * .8 + .2
    col, orm[..., 0] = col * sh, orm[..., 0] * sh[..., 0]
    srgb = np.where(col <= .0031308, col * 12.92, 1.055 * np.clip(col, 1e-9, 1) ** (1 / 2.4) - .055)
    jp = []
    for a, q in ((srgb, 90), (nm, 92), (orm, 86)):
        if a is not nm: a[~on] = a[on].mean(0)
        b = io.BytesIO()
        Image.fromarray((np.clip(a[::-1], 0, 1) * 255 + .5).astype('u1')).save(b, 'JPEG', quality=q, subsampling=0)
        jp.append(b.getvalue())
    e1, e2, q1, q2 = P[1::3] - P[::3], P[2::3] - P[::3], uv[1::3] - uv[::3], uv[2::3] - uv[::3]          # tangents for the normal map
    det = q1[:, :1] * q2[:, 1:] - q2[:, :1] * q1[:, 1:]
    tg, bt = np.repeat((e1 * q2[:, 1:] - e2 * q1[:, 1:]) * np.sign(det), 3, 0), np.repeat((e2 * q1[:, :1] - e1 * q2[:, :1]) * np.sign(det), 3, 0)
    ix = np.unique(np.concatenate([P.round(6), no.round(3), uv.round(5)], 1), axis=0, return_inverse=True)[1].reshape(-1)
    sm = lambda a: np.stack([np.bincount(ix, a[:, i]) for i in range(3)], 1)[ix]
    tg, bt = sm(tg), sm(bt)
    tg = nz(tg - no * (tg * no).sum(1, keepdims=True) + 1e-12)
    hand = np.where((np.cross(no, tg) * bt).sum(1) < 0, -1., 1.)[:, None]
    uv = np.stack([uv[:, 0], 1 - uv[:, 1]], 1)
    W_ = Wt[vi]
    j = np.argsort(-W_, 1)[:, :4]
    w = np.take_along_axis(W_, j, 1)
    w /= w.sum(1, keepdims=True)
    row = np.concatenate([np.round(P, 6), np.round(no, 3), np.round(uv, 5), j, np.round(w, 3), np.round(tg, 2), hand], 1).astype('f4')
    u, ix = np.unique(row, axis=0, return_inverse=True)
    assert len(u) < 65536
    print('mesh', len(ix) // 3, 'tris', len(u), 'verts', [len(x) // 1024 for x in jp], 'KB', flush=True)
    bpy.data.objects.remove(ob)
    return u, ix.reshape(-1).astype('u2'), jp


def write(ms, out):
    blob, views, accs, meshes, mats, texs, imgs = b'', [], [], [], [], [], []

    def view(b):
        nonlocal blob
        views.append({'buffer': 0, 'byteOffset': len(blob), 'byteLength': len(b)})
        blob += b + b'\0' * (-len(b) % 4)
        return len(views) - 1

    def acc(a, ct, ty, **kw):
        accs.append({'bufferView': view(a.tobytes()), 'componentType': ct, 'count': len(a), 'type': ty, **kw})
        return len(accs) - 1
    for i, (u, ix, jp) in enumerate(ms):
        for b in jp: imgs.append({'bufferView': view(b), 'mimeType': 'image/jpeg'}), texs.append({'source': len(imgs) - 1})
        mats.append({'pbrMetallicRoughness': {'baseColorTexture': {'index': 3 * i}, 'metallicFactor': 0}, 'normalTexture': {'index': 3 * i + 1}, 'occlusionTexture': {'index': 3 * i + 2}})
        meshes.append({'primitives': [{'attributes': {'POSITION': acc(u[:, :3], 5126, 'VEC3', min=u[:, :3].min(0).tolist(), max=u[:, :3].max(0).tolist()), 'NORMAL': acc(u[:, 3:6], 5126, 'VEC3'), 'TEXCOORD_0': acc(u[:, 6:8], 5126, 'VEC2'),
                                                      'TANGENT': acc(u[:, 16:20], 5126, 'VEC4'), 'JOINTS_0': acc(u[:, 8:12].astype('u1'), 5121, 'VEC4'), 'WEIGHTS_0': acc(u[:, 12:16], 5126, 'VEC4')}, 'indices': acc(ix, 5123, 'SCALAR'), 'material': i}]})
    names = ['forearm', 'hand'] + [a + str(b + 1) for a in ('thumb', 'index', 'middle', 'ring', 'little') for b in range(3)]
    names, jp, par = names + ['upperarm'], np.vstack([JP, JP[:1]]), PARENT + [0]
    nodes = [{'name': names[k], 'translation': (jp[k] - (jp[par[k]] if par[k] >= 0 else 0)).tolist(), 'children': [i for i in range(18) if par[i] == k]} for k in range(18)]
    for q in nodes:
        if not q['children']: del q['children']
    nodes += [{'mesh': i, 'skin': 0} for i in range(len(ms))]
    ibm = np.tile(np.eye(4, dtype='f4'), (18, 1, 1))
    ibm[:, 3, :3] = -jp
    g = {'asset': {'version': '2.0'}, 'scene': 0, 'scenes': [{'nodes': [0] + list(range(18, len(nodes)))}], 'nodes': nodes, 'meshes': meshes, 'skins': [{'joints': list(range(18)), 'skeleton': 0, 'inverseBindMatrices': acc(ibm, 5126, 'MAT4')}],
         'materials': mats, 'textures': texs, 'images': imgs, 'accessors': accs, 'bufferViews': views, 'buffers': [{'byteLength': len(blob)}]}
    js = json.dumps(g, separators=(',', ':')).encode()
    js += b' ' * (-len(js) % 4)
    with open(out, 'wb') as f: f.write(struct.pack('<III', 0x46546C67, 2, 28 + len(js) + len(blob)) + struct.pack('<II', len(js), 0x4E4F534A) + js + struct.pack('<II', len(blob), 0x004E4942) + blob)
    print(out, os.path.getsize(out) // 1024, 'KB')


def parts():
    g = glove()
    X, Y = np.array([1., 0, 0]), np.array([0, 1., 0])
    out = [(g, 1)]
    k0, k1 = (JP[5] + JP[5]) / 2, JP[14]                                                               # knuckle shell: a bump over each knuckle
    across = nz(JP[14] - JP[5])
    along = nz(np.cross(across, Y))
    along = along if along[2] < 0 else -along
    mid = (JP[5] + JP[14]) / 2
    ks = [(JP[5 + 3 * i] - mid) @ across for i in range(4)]
    hw = (ks[3] - ks[0]) / 2 + .0085
    c = mid + across * (ks[3] + ks[0]) / 2 - along * .0035
    arch = lambda b: sum(line(b * hw + (ks[3] + ks[0]) / 2 - q, .0066) for q in ks)
    out.append((patch(g, c, along, across, Y, .0145, hw, .0034, 11, 33, .15, 0, lambda a, b: .55 + .75 * float(arch(b)) * float(np.exp(-(a * .9 - .15) ** 2 * 1.2))), 2))
    for a in range(1, 5):                                                                             # pads on the first two bones of each finger
        for b, (at, L, W) in enumerate(((.50, .0098, .0060), (.46, .0058, .0052))):
            i = 2 + 3 * a + b
            d, x, up = FR[i]
            sc = (1, 1, 1, .82)[a - 1]
            out.append((patch(g, JP[i] + (END[i] - JP[i]) * at, d, x, up, L * sc, W * sc, .0017, 9, 7, .3), 3))
    d, x, up = FR[3]
    out.append((patch(g, JP[3] + (END[3] - JP[3]) * .45, d, x, up, .0085, .0065, .0017, 9, 7, .3), 3))
    out.append((patch(g, np.array([.0005, 0, -.055]), -np.array([0, 0, 1.]), X, Y, .0165, .0200, .0013, 11, 13, .25), 4))       # panel on the back of the hand
    return out + cuff(g)


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    out, size = (sys.argv[1] if len(sys.argv) > 1 else HERE + '/../models/hands.glb'), int(sys.argv[2]) if len(sys.argv) > 2 else 1024
    write([build(sleeve(), size // 2, 'a'), build(parts(), size, 'b'), build([(skin(), 20)], size, 'c')], out)
