# Fits the hands to the weapons (python3.13 with bpy numpy scipy pillow): grips.py fit <name> <cache dir> [preview.png], then grips.py write <cache dir> <out.h> once every weapon is in the cache
# Each grip starts from a rough wrist placement; a least-squares solve then moves wrist and all finger joints until pads and palm touch the weapon and nothing goes through it.
# Weapon frame: cm in make.py's (f, u, s) here, game units (x = s, y = u, z = -f, times K) in the header. A left hand is solved as a right hand on the mirrored weapon.
import bpy, json, os, struct, sys
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree
from scipy import ndimage as nd
from scipy.optimize import least_squares
from scipy.spatial.transform import Rotation as Ro

K, SC, H = .0115, 1.10, .0016                                                                         # units per cm, hand size (units per metre), grid step
HERE = os.path.dirname(os.path.abspath(__file__))
nz = lambda a: np.asarray(a, float) / np.linalg.norm(a)


def glb(path):  # meshes as (positions, triangles, joints, weights)
    b = open(path, 'rb').read()
    n = struct.unpack('<I', b[12:16])[0]
    g, d = json.loads(b[20:20 + n]), b[28 + n:]

    def acc(i):
        a = g['accessors'][i]
        v = g['bufferViews'][a['bufferView']]
        t, c = {5126: 'f4', 5125: 'u4', 5123: 'u2', 5121: 'u1'}[a['componentType']], {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4, 'MAT4': 16}[a['type']]
        return np.frombuffer(d, '<' + t, a['count'] * c, v['byteOffset']).reshape(-1, c)
    r = []
    for m in g['meshes']:
        p = m['primitives'][0]
        q = p['attributes']
        r.append((acc(q['POSITION']).astype(float), acc(p['indices']).reshape(-1, 3).astype(int), acc(q['NORMAL']).astype(float)) + ((acc(q['JOINTS_0']).astype(int), acc(q['WEIGHTS_0']).astype(float)) if 'JOINTS_0' in q else ()))
    return r


# ---------- the hand ----------
src = np.load(HERE + '/hand_src.npz')
JP, TIP = src['j'].astype(float), src['t'].astype(float)
END = np.array([JP[1], JP[8]] + [(JP[2 + 3 * a + b + 1] if b < 2 else TIP[a]) for a in range(5) for b in range(3)])


def frame(k):  # along the bone, its hinge, its back
    d = nz(END[k] - JP[k])
    up = np.array([-.62, .55, .56]) if 2 <= k <= 4 else np.array([0, 1., 0])
    b = nz(up - d * (up @ d))
    return d, np.cross(d, b), b


FR = [frame(k) for k in range(17)]
HV, HF, HN, HJ, HW = glb(HERE + '/../models/hands.glb')[1]


def fk(a):  # a: 20 angles in degrees, per finger: three curls and a spread (thumb first). Bone rotations and origins in the hand frame
    R, T = [np.eye(3)] * 17, [JP[k] for k in range(17)]
    for f in range(5):
        for b in range(3):
            k = 2 + 3 * f + b
            q = Ro.from_rotvec(-FR[k][1] * np.radians(a[4 * f + b])).as_matrix()
            if b == 0: q = Ro.from_rotvec(FR[k][2] * np.radians(a[4 * f + 3])).as_matrix() @ q
            p = k - 1 if b else 1
            T[k] = T[p] + R[p] @ (JP[k] - JP[p])
            R[k] = R[p] @ q
    return np.array(R), np.array(T)


def skin(v, j, w, a):
    R, T = fk(a)
    return sum((np.einsum('nij,nj->ni', R[j[:, i]], v - JP[j[:, i]]) + T[j[:, i]]) * w[:, i:i + 1] for i in range(4))


rng = np.random.default_rng(1)
near = HV[:, 2] < .012
pick = rng.permutation(np.nonzero(near)[0])
keep, cell = [], set()
for i in pick:  # one vertex per 7 mm cell
    c = tuple(np.floor(HV[i] / .007).astype(int)) + (int(HN[i][1] > 0),)
    if c not in cell: cell.add(c), keep.append(i)
keep = np.array(keep)
main = HJ[np.arange(len(HV)), HW.argmax(1)]
pads = {}
for f in range(5):
    for b in range(3):
        k = 2 + 3 * f + b
        d, x, up = FR[k]
        L = np.linalg.norm(END[k] - JP[k])
        q = HV - JP[k]
        t, s = q @ d / L, q @ x
        m = np.nonzero((main == k) & (HN @ up < -.75) & (t > .3) & (t < .85) & (abs(s) < .006))[0]
        pads[k] = m[np.argsort(abs(t[m] - .6))][:6]
pm = np.nonzero((main == 1) & (HN[:, 1] < -.6) & (HV[:, 2] < -.02))[0]
palm = pm[rng.permutation(len(pm))[:60]]


# ---------- the weapon as a distance field ----------
class Field:
    def __init__(s, meshes, lo, hi):
        s.lo = np.asarray(lo, float)
        n = np.ceil((np.asarray(hi) - s.lo) / H).astype(int) + 1
        occ = np.zeros(n, 'i1')
        for v, f in meshes:
            tree = BVHTree.FromPolygons([tuple(p) for p in v.tolist()], f.tolist())
            vote = np.zeros(n, 'i1')
            for ax in range(3):  # signed crossings along every column, three ways; two of three win, so small holes do not matter
                a, b = [i for i in range(3) if i != ax]
                d = np.zeros(3)
                d[ax] = 1
                dv, start = Vector(d), v[:, ax].min() - .01
                for i in range(n[a]):
                    for j in range(n[b]):
                        o = np.zeros(3)
                        o[a], o[b], o[ax] = s.lo[a] + i * H + 1.3e-5, s.lo[b] + j * H + 1.7e-5, start
                        dep, t0, sp = 0, 0, []
                        for _ in range(40):
                            h = tree.ray_cast(Vector(o), dv)
                            if h[0] is None: break
                            z = h[0][ax]
                            if dep > 0: sp.append((t0, z))
                            dep += 1 if h[1][ax] < 0 else -1
                            dep, t0 = max(dep, 0), z
                            o[ax] = z + 1e-5
                        for z0, z1 in sp:
                            k0, k1 = int(np.ceil((z0 - s.lo[ax]) / H)), int(np.floor((z1 - s.lo[ax]) / H)) + 1
                            if k1 > max(k0, 0):
                                ix = [0, 0, 0]
                                ix[a], ix[b], ix[ax] = i, j, slice(max(k0, 0), k1)
                                vote[tuple(ix)] += 1
            occ |= (vote >= 2).astype('i1')
        occ = nd.binary_closing(occ, iterations=1) if occ.any() else occ
        s.d = (nd.distance_transform_edt(occ == 0) - nd.distance_transform_edt(occ)).astype('f4') * H

    def __call__(s, p):
        return nd.map_coordinates(s.d, ((p - s.lo) / H).T, order=1, mode='nearest')


P = lambda f, u, s: np.array([s, u, -f]) * K                                                          # cm on the weapon to units


# ---------- one grip ----------
REST = np.array([10, 10, 10, 0] + [35, 45, 25, 0] * 4, float)
LO, HI = np.array([-35, -10, -15, -30] + [-15, 0, 0, -14] * 4, float), np.array([50, 60, 75, 40] + [88, 108, 78, 14] * 4, float)


def solve(fld, z, back, at, on=(0, .035, .095), curl=None, wrap=(2, 3, 4), aim={}, thru={}, hold=1., thumb=None, pal=1., free=.02):
    """z: from the knuckles to the wrist; back: out of the back of the hand; at: point (f, u, s) that sits in the closed fingers; aim: {bone: point its pad must touch}"""
    z = nz(z)
    y = nz(np.asarray(back, float) - z * (np.asarray(back, float) @ z))
    R0 = np.stack([np.cross(y, z), y, z], 1)                                                          # columns: hand axes in the weapon frame
    c = np.array([on[0], -on[1], -on[2]])
    p0 = P(*at) - R0 @ c * SC
    a0 = REST.copy() if curl is None else np.array(curl, float)
    if thumb is not None: a0[:4] = thumb
    v, j, w = HV[keep], HJ[keep], HW[keep]
    con = np.concatenate([np.zeros(0, int)] + [pads[2 + 3 * f + b] for f in wrap for b in range(3)])
    cv, cj, cw = HV[con], HJ[con], HW[con]
    av = [(HV[pads[k]], HJ[pads[k]], HW[pads[k]], P(*q)) for k, q in aim.items()]

    def put(x, s): return s @ (R0 @ Ro.from_rotvec(x[3:6]).as_matrix()).T * SC + p0 + x[:3] * .01

    def res(x):
        a = x[6:] * 10
        pen = np.maximum(-(fld(put(x, skin(v, j, w, a))) + .0012), 0) * 900
        touch = np.clip(fld(put(x, skin(cv, cj, cw, a))) - .0002, 0, .02) * 90
        plm = np.clip(fld(put(x, HV[palm])) - .0002, 0, .012) * 55 * pal
        go = [((put(x, skin(*q[:3], a)).mean(0) - q[3]) * 420) for q in av]
        if thru:
            R, T = fk(a)
            go += [(put(x, (T[k] + R[k] @ (END[k] - JP[k]) * .5)[None])[0] - P(*q)) * 600 for k, q in thru.items()]
        pri = np.concatenate([x[:3] * .30 * hold, x[3:6] * 2.2 * hold, (a - a0) * free])
        nb = [(a[4 * f + b] - a[4 * f + 4 + b]) * .012 for f in range(2, 4) for b in range(3)]
        return np.concatenate([pen, touch, plm, pri, nb] + go)
    x = np.concatenate([np.zeros(6), a0 / 10])
    lb, ub = np.r_[-6 * np.ones(3), -.7 * np.ones(3), LO / 10], np.r_[6 * np.ones(3), .7 * np.ones(3), HI / 10]
    best = None
    for st in (.35, 1.):  # from open and from half-closed fingers
        y0 = x.copy()
        y0[6:] = np.clip(a0 * st, LO + .1, HI - .1) / 10
        r = least_squares(res, y0, bounds=(lb, ub), diff_step=2e-3, max_nfev=30)
        if best is None or r.cost < best.cost: best = r
    x = best.x
    R = R0 @ Ro.from_rotvec(x[3:6]).as_matrix()
    a = x[6:] * 10
    d = fld(put(x, skin(v, j, w, a)))
    print('   cost %.1f  deepest %.1f mm  touching %d/%d  angles %s' % (best.cost, -d.min() / K * 10, (fld(put(x, skin(cv, cj, cw, a))) < .002).sum(), len(con), a.round().astype(int).tolist()), flush=True)
    return R, p0 + x[:3] * .01, a


def posed(g, left=False):  # glove mesh on the weapon
    R, p, a = g
    v = skin(HV, HJ, HW, a) @ R.T * SC + p
    return (v * [-1, 1, 1], HF[:, ::-1]) if left else (v, HF)


mir = lambda ms: [(v * [-1, 1, 1], f[:, ::-1]) for v, f in ms]
rad = np.radians
RT, UP, BK = np.array([1., 0, 0]), np.array([0, 1., 0]), np.array([0, 0, 1.])


def right(rake, yaw, tilt=0):  # hand behind a pistol grip raked back by rake; yaw: wrist out to the right; back of the hand to the right
    z = np.array([np.sin(rad(yaw)), 0, np.cos(rad(yaw))])
    y = np.array([np.cos(rad(yaw)), 0, -np.sin(rad(yaw))])
    r = Ro.from_rotvec(RT * rad(-rake + tilt)).as_matrix()
    return r @ z, r @ y


INDEX = [25, 45, 25, 0]                                                                               # trigger finger
GRIP = [15, 25, 30, 0] + INDEX + [60, 70, 40, 0] * 3


def rifle(w, grip, rake, trig, fore, mag, ms, extra):
    """grip, trig, fore, mag: points (f, u, s)"""
    G = ms
    box = lambda c, r: (P(*c) - r * K, P(*c) + r * K)
    out = {}
    fr = Field(G, *box((grip[0] + 4, grip[1] + 2, 0), np.array([8, 13, 15])))
    z, b = right(rake, 14)
    out['R_GRIP'] = solve(fr, z, b, grip, curl=GRIP, wrap=(0, 2, 3, 4), aim={7: trig}, **extra.get('r', {}))
    m = mir(G)
    if w in ('hush', 'heron', 'stag', 'bastion', 'ram', 'tusk'):  # their vents, filled: fingers rest on the shroud
        c = np.array([[P(f, u, s) for f in (11, 32)] for u in (.4, 4.2) for s in (-1.6, 1.6)]).reshape(-1, 3)
        q = [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)]
        m = m + [(c, np.array([t for a, b, d, e in q for t in ((a, b, d), (a, d, e))]))]
    fl = Field(m, *box(fore, np.array([12, 13, 16])))
    out['L_FORE'] = solve(fl, (.80, -.40, .46), (.42, -.90, 0), fore, on=(-.004, .038, .088), curl=[0, 5, 10, 5] + [50, 55, 30, 0] * 4, wrap=(1, 2, 3, 4), aim={4: (fore[0] + 4.5, fore[1] + 1.6, 1.9)}, **extra.get('f', {}))
    fm = Field(m, *box(mag, np.array([12, 13, 16])))
    out['L_MAG'] = solve(fm, (.42, -.42, .80), (.88, -.12, -.46), mag, curl=[15, 20, 20, 0] + [50, 55, 25, 0] * 4, wrap=(0, 1, 2, 3, 4), **extra.get('m', {}))
    return out, mir(G), box


def build(w):
    G = glb(f'{GUNS}/{w}.glb')
    ms = [(v, f) for v, f, *_ in G]
    if w in ('ak47', 'm4', 'vandal', 'awp', 'hush', 'heron', 'breaker', 'wasp', 'kestrel', 'stag', 'gnat', 'mastiff', 'bastion', 'ram', 'tusk', 'gavel', 'lynx'):
        arg = {'ak47': ((-9.6, -6.6, 0), 25, (-3.5, -2.0, 0), (20.5, 1.2, 0), (8.6, -9.0, 0)), 'm4': ((-12.3, -8.0, 0), 17, (-4.5, -2.6, 0), (20, 1.6, 0), (3.5, -11.0, 0)),
               'vandal': ((-12.4, -6.8, 0), 18, (-4.8, -2.4, 0), (19, 1.2, 0), (8.4, -10.4, 0)), 'awp': ((-12.3, -8.6, 0), 24, (-5.0, -3.3, 0), (20, .2, 0), (3.0, -6.4, 0)),
               'hush': ((-11.9, -7.6, 0), 14, (-4.6, -2.6, 0), (20, 1.4, 0), (5.0, -11.0, 0)), 'heron': ((-12.0, -8.0, 0), 14, (-5.0, -3.3, 0), (20, .4, 0), (3.0, -6.4, 0)), 'breaker': ((-12.4, -7.2, 0), 14, (-4.8, -2.8, 0), (21, -.7, 0), (3.4, -2.6, 0)),
               'wasp': ((-11.6, -7.4, 0), 14, (-4.6, -2.6, 0), (18.5, .2, 0), (2.9, -12.5, 0)), 'kestrel': ((-11.4, -7.0, 0), 20, (-5.2, -3.1, 0), (20, .4, 0), (2.4, -4.6, 0)), 'stag': ((-11.9, -7.6, 0), 14, (-4.6, -2.6, 0), (21, 1.4, 0), (2.7, -6.4, 0)),
               'gnat': ((-11.9, -7.6, 0), 14, (-4.6, -2.6, 0), (14, .0, 0), (2.9, -10.5, 0)), 'mastiff': ((-11.9, -7.6, 0), 14, (-4.6, -2.6, 0), (17, .8, 0), (4.0, -10.6, 0)), 'bastion': ((-11.9, -7.6, 0), 14, (-4.6, -2.6, 0), (20, 1.4, 0), (2.9, -8.0, 0)),
               'ram': ((-11.9, -7.6, 0), 14, (-4.6, -2.6, 0), (20, 1.4, 0), (3.5, -10.0, 0)), 'tusk': ((-11.9, -7.6, 0), 14, (-4.6, -2.6, 0), (22, 1.0, 0), (3.0, -9.0, 0)), 'gavel': ((-11.9, -7.6, 0), 14, (-4.6, -2.6, 0), (21, -.9, 0), (3.2, -9.4, 0)),
               'lynx': ((-11.6, -7.0, 0), 16, (-4.6, -2.6, 0), (17, -.5, 0), (2.4, 2.2, 0))}[w]
        out, m, box = rifle(w, *arg, ms, {})
        if w == 'ak47':
            v = ms[2][0] / K
            h = v[v[:, 0] > 2.6].mean(0)
            h = (-h[2], h[1], h[0])
            print('   handle', np.round(h, 1))
            fb = Field(m, *box((h[0], h[1], 0), np.array([15, 12, 15])))
            out['L_BOLT'] = solve(fb, (.82, .02, .57), (.16, .92, -.26), (h[0], h[1], -h[2]), on=(-.012, .046, .118), curl=[-5, 5, 5, 0] + [58, 60, 35, 0] * 2 + [66, 66, 35, 0] * 2, wrap=(1, 2), aim={6: (h[0] + .55, h[1], -h[2] + .3), 9: (h[0] + .55, h[1] - .5, -h[2] + .3)}, pal=0)
        elif w in ('awp', 'heron', 'kestrel'):
            fb = Field(ms, *box((-13, .2, 4), np.array([14, 14, 15])))
            out['R_BOLT'] = solve(fb, (.30, -.80, .52), (.86, -.05, -.50), (-13.0, .2, 4.4), on=(-.022, .030, .092), curl=[10, 15, 25, 5] + [55, 60, 30, 0] * 2 + [60, 70, 35, 0] * 2, wrap=(0, 1, 2), aim={6: (-12.2, .6, 5.0)}, pal=0)
        if w == 'lynx': out['L_MAG'] = solve(Field(mir([ms[1]]), *box((4, 2.2, 0), np.array([14, 14, 14]))), (.10, -.45, .89), (.80, .55, .20), (4.4, 2.2, 0), on=(-.022, .034, .108), curl=[20, 20, 25, 10] + [48, 45, 25, 0] * 2 + [60, 60, 35, 0] * 2, wrap=(1, 2), aim={4: (4.4, 2.9, .8), 7: (4.4, 1.6, -.8)}, pal=0)  # two rounds, side by side
        if w == 'breaker':  # a shell pinched between thumb and two fingers, pushed up from below
            fb = Field(mir([ms[1]]), *box((3.4, -4, 0), np.array([14, 14, 14])))
            out['L_MAG'] = solve(fb, (.50, -.72, .48), (.62, -.10, -.78), (3.2, -2.6, 0), on=(-.022, .034, .108), curl=[20, 20, 25, 10] + [48, 45, 25, 0] * 2 + [60, 60, 35, 0] * 2, wrap=(1, 2), aim={4: (3.0, -2.0, .95), 7: (3.6, -2.4, -.95)}, pal=0)
        if w == 'vandal':  # the right hand reaches forward, two fingers hook the charging handle
            fb = Field(ms, *box((9.4, 4.8, 3), np.array([14, 14, 14])))
            out['R_BOLT'] = solve(fb, (-.70, -.48, .53), (-.05, .70, .71), (9.9, 4.9, 2.9), on=(-.022, .034, .098), curl=[5, 10, 15, 5] + [55, 70, 40, 0] * 2 + [70, 80, 40, 0] * 2, wrap=(1, 2), aim={6: (10.0, 4.9, 2.6)}, pal=0, hold=.5)
        if w in ('m4', 'vandal', 'hush', 'wasp', 'stag', 'gnat', 'mastiff', 'bastion', 'ram', 'tusk', 'gavel'):
            c = (-1.5, 1.6, 2.9) if w == 'vandal' else (-3.0, .8, 1.7)
            fb = Field(m, *box(c, np.array([14, 14, 16])))
            out['L_SLAP'] = solve(fb, (.16, -.55, .80), (1, .10, -.12), c, on=(-.004, .026, .080), curl=[0, 0, 5, 10] + [4, 8, 5, 0] * 4, wrap=(), pal=1.5, free=.08)
    elif w in PISTOLS:
        gun = [ms[0], ms[1], ms[3]]
        box = lambda c, r: (P(*c) - np.array(r) * K, P(*c) + np.array(r) * K)
        fr = Field(gun, *box((-3, -5, 0), (8, 13, 15)))
        z, b = right(16, 16)
        g = out = {}
        g['R_GRIP'] = r = solve(fr, z, b, (-3.4, -5.4, 0), curl=GRIP, wrap=(0, 2, 3, 4), aim={7: (4.0, -2.2, 0)})
        both = mir(gun + [posed(r)])
        fl = Field(both, *box((-2, -6, 0), (11, 14, 16)))
        g['L_FORE'] = solve(fl, (.60, -.40, .70), (.72, -.24, -.64), (-1.6, -7.6, 0), on=(0, .046, .088), curl=[-5, 5, 5, 5] + [62, 66, 35, 0] * 4, wrap=(1, 2, 3, 4), aim={4: (3.4, .4, 1.9)}, hold=.5)
        fm = Field(mir([ms[1]]), *box((-5, -9, 0), (12, 14, 14)))
        if w == 'stub': g['L_MAG'] = solve(Field(mir([ms[1]]), *box((4, 2.2, 0), (14, 14, 14))), (.10, -.45, .89), (.80, .55, .20), (4.4, 2.2, 0), on=(-.022, .034, .108), curl=[20, 20, 25, 10] + [48, 45, 25, 0] * 2 + [60, 60, 35, 0] * 2, wrap=(1, 2), aim={4: (4.4, 3.1, .9), 7: (4.4, 1.3, -.9)}, pal=0)
        elif w == 'sheriff':  # the speedloader by its knob, from behind
            fm = Field(mir([ms[1]]), *box((-2.5, -.4, 3), (14, 14, 14)))
            g['L_MAG'] = solve(fm, (.10, -.45, .89), (.80, .55, .20), (-3.4, -.4, 3.0), on=(-.022, .034, .108), curl=[20, 20, 25, 10] + [48, 45, 25, 0] * 2 + [60, 60, 35, 0] * 2, wrap=(1, 2), aim={4: (-3.4, .3, 3.6), 7: (-3.4, -.6, 2.3)}, pal=0)
        else: g['L_MAG'] = solve(fm, (.34, -.78, .52), (.92, .30, -.20), (-5.0, -10.6, 0), on=(-.008, .030, .088), curl=[15, 25, 20, 0] + [30, 30, 15, 0] + [62, 60, 30, 0] * 3, wrap=(0, 1, 2, 3))
    elif w in NADES:  # the palm behind it to the right, fingers round the left, the thumb across the front; the left hand has the ring by index finger and thumb, or the molotov's lighter
        box = lambda c, r: (P(*c) - np.array(r) * K, P(*c) + np.array(r) * K)
        r, u, a = {'he': (3.2, .2, 1.4), 'flash': (1.75, 1.2, 1.4), 'smoke': (2.95, 1.0, 1.7), 'incend': (2.95, 1.0, 1.7), 'molotov': (3.12, -1.6, 1.8)}[w]
        body = [m for i, m in enumerate(ms) if i != 1]
        out = {'R_GRIP': solve(Field(body, *box((0, u, 0), (14, 14, 14))), (.80, -.25, .55), (.55, .10, -.82), (0, u, 0), on=(-.004, .016 + r * K / SC, .088), curl=[20, 25, 20, 10] + [40, 50, 30, 0] * 4, wrap=(0, 1, 2, 3, 4), aim={4: (-r - .1, u + a, -.4)})}
        if w == 'molotov': out['L_MAG'] = solve(Field(mir([ms[1]]), *box((0, 0, 16), (13, 13, 13))), (.42, -.62, .66), (.62, -.20, -.76), (0, -1.4, 16), on=(0, .026, .090), curl=[10, 20, 20, 5] + [45, 55, 35, 0] * 4, wrap=(1, 2, 3, 4), aim={4: (-.7, 1.2, 15.6)})
        else:
            v = ms[1][0] / K
            v = v[v[:, 1] < v[:, 1].min() + 1.9 * (3.7 if w == 'flash' else 2.8)]                    # the ring, without its pin
            c = (v.min(0) + v.max(0)) / 2
            f, h, s, R = -c[2], c[1], -c[0], (v[:, 1].max() - v[:, 1].min()) / 2
            out['L_MAG'] = solve(Field(mir(ms), *box((f, h, s), (13, 13, 13))), (.52, -.44, .73), (.30, .82, .48), (f - .8, h - .2, s + R), on=(-.024, .034, .120), curl=[15, 20, 25, 5] + [35, 45, 25, 0] + [65, 75, 45, 0] * 3, wrap=(1,), aim={4: (f - .35, h - R * .5, s + R * .7), 7: (f - .1, h + R * .3, s + R)}, pal=0)
    else:
        box = lambda c, r: (P(*c) - np.array(r) * K, P(*c) + np.array(r) * K)
        if w == 'butterfly':
            h, (bl, blf) = ms[0], ms[1]
            pin = .0063
            ms = [(h[0] * [-1, -1, 1] - [0, pin, 0], h[1]), (h[0] + [0, pin, 0], h[1]), (bl, blf)]
        elif w != 'karambit': ms = ms[:1]
        fr = Field(ms, *box((-4, 0, 0), (12, 14, 14)))
        out = {}
        if w == 'karambit':
            out['R_GRIP'] = solve(fr, (-.10, -1, .28), (-1, .10, 0), (-4.6, .1, 0), on=(0, .030, .090), curl=[10, 30, 35, 0] + [80, 95, 50, 0] * 4, thumb=[25, 30, 30, 0], wrap=(2, 3, 4), thru={6: (0, 0, 0)}, hold=.3, pal=4)
        else:
            at = {'butterfly': -5.6, 'bayonet': -5.9, 'dagger': -5.4, 'kukri': -5.6}[w]
            out['R_GRIP'] = solve(fr, (.12, 1, .34), (1, -.12, 0), (at, 0, 0), curl=[10, 25, 30, 0] + [72, 85, 45, 0] * 4, wrap=(0, 1, 2, 3, 4))
    return ms, out


def preview(w, ms, out, path):

    from PIL import Image
    names = list(out)
    ims = []
    for n in names:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        sc = bpy.context.scene

        def add(v, f, col, r=.5):
            me = bpy.data.meshes.new('m')
            me.from_pydata([(a, -c, b) for a, b, c in v.tolist()], [], f.tolist())
            me.polygons.foreach_set('use_smooth', [True] * len(me.polygons))
            m = bpy.data.materials.new('m')
            m.use_nodes = True
            m.node_tree.nodes['Principled BSDF'].inputs[0].default_value, m.node_tree.nodes['Principled BSDF'].inputs['Roughness'].default_value = (*col, 1), r
            me.materials.append(m)
            o = bpy.data.objects.new('m', me)
            sc.collection.objects.link(o)
        for v, f in ([ms[1]] if (w in PISTOLS + ['breaker', 'lynx', 'molotov']) and n == 'L_MAG' else [m for i, m in enumerate(ms) if not (w in PISTOLS and i == 2)]): add(v, f, (.10, .10, .11))
        left = n[0] == 'L'
        if left and n != 'L_MAG' and 'R_GRIP' in out: add(*posed(out['R_GRIP']), (.45, .20, .12))
        add(*posed(out[n], left), (.12, .32, .55))
        wd = bpy.data.worlds.new('w')
        sc.world = wd
        wd.use_nodes = True
        wd.node_tree.nodes['Background'].inputs[0].default_value, wd.node_tree.nodes['Background'].inputs[1].default_value = (.9, .95, 1, 1), .8
        l = bpy.data.objects.new('s', bpy.data.lights.new('s', 'SUN'))
        l.data.energy, l.rotation_euler = 3, (.5, -.4, 0)
        sc.collection.objects.link(l)
        cam = bpy.data.objects.new('c', bpy.data.cameras.new('c'))
        sc.collection.objects.link(cam)
        sc.camera, cam.data.type, cam.data.ortho_scale = cam, 'ORTHO', .36
        sc.render.engine, sc.cycles.samples, sc.cycles.use_denoising, sc.view_settings.view_transform = 'CYCLES', 8, False, 'Standard'
        sc.render.threads_mode, sc.render.threads = 'FIXED', 2
        sc.render.resolution_x = sc.render.resolution_y = 380
        c = out[n][1] * [-1 if left else 1, 1, 1] + (out[n][0] @ np.array([0, -.03, -.09])) * SC * [-1 if left else 1, 1, 1]
        row = Image.new('RGB', (380 * 4, 380))
        for i, d in enumerate([(-.35, .45, .8), (-1, .05, 0), (1, .05, 0), (0, -.6, -.8)]):  # from the eyes, left, right, front below
            q, d = Vector((c[0], -c[2], c[1])), Vector((d[0], -d[2], d[1]))
            cam.location, cam.rotation_euler = q + d * 1.0, (-d).to_track_quat('-Z', 'Y').to_euler()
            sc.render.filepath = path + f'.{w}.tmp.png'
            bpy.ops.render.render(write_still=True)
            row.paste(Image.open(sc.render.filepath).convert('RGB'), (380 * i, 0))
        os.remove(sc.render.filepath)
        ims.append(row)
    s = Image.new('RGB', (380 * 4, 380 * len(ims)))
    for i, m in enumerate(ims): s.paste(m, (0, 380 * i))
    s.save(path)


PISTOLS = ['pistol', 'moth', 'sheriff', 'deagle', 'finch', 'hornet', 'rook', 'stub']
NADES = ['he', 'flash', 'smoke', 'molotov', 'incend']
ORDER = ['pistol', 'ak47', 'm4', 'awp', 'vandal', 'hush', 'moth', 'heron', 'breaker', 'sheriff', 'wasp', 'kestrel', 'stag', 'deagle', 'finch', 'hornet', 'rook', 'stub', 'gnat', 'mastiff', 'bastion', 'ram', 'tusk', 'gavel', 'lynx', 'karambit', 'butterfly', 'bayonet', 'dagger', 'kukri'] + NADES  # WP_ order in main.c
GUNS = os.environ.get('GUNS', HERE + '/../guns')
if __name__ == '__main__':  # grips.py fit <name> <cache dir> [preview] | grips.py write <cache dir> <out.h>
    if sys.argv[1] == 'fit':
        w, d = sys.argv[2:4]
        ms, out = build(w)
        np.savez(f'{d}/{w}.npz', **{n: np.concatenate([p, Ro.from_matrix(R).as_quat(), a]) for n, (R, p, a) in out.items()})
        if len(sys.argv) > 4: preview(w, ms, out, sys.argv[4])
    else:
        names = ['R_GRIP', 'R_BOLT', 'L_FORE', 'L_MAG', 'L_BOLT', 'L_SLAP']
        with open(sys.argv[3], 'w') as f:
            f.write('// Written by assets/weapons/grips.py: how the hands hold each weapon. Weapon frame; left hands are mirrored (x). Angles in degrees: thumb .. little finger, three curls and a spread.\n')
            f.write('#define HAND_SC %gf\ntypedef struct { Vector3 p; Quaternion q; float a[20]; } Grip;\nenum { %s, NGRIP };\n' % (SC, ', '.join(names)))
            f.write('static const Vector3 HINGE[15][2] = {%s}; // per finger bone: curl axis, spread axis (hand frame)\n' % ', '.join('{{%s}, {%s}}' % tuple(', '.join('%.4ff' % x for x in FR[k][i]) for i in (1, 2)) for k in range(2, 17)))
            f.write('static const Grip GRIPS[%d][NGRIP] = {\n' % len(ORDER))
            for w in ORDER:
                z = np.load(f"{sys.argv[2]}/{'moth' if w in ('finch', 'hornet', 'rook') else w}.npz")  # the same handle
                f.write('    { // %s\n' % w)
                for n in names:
                    if n in z: f.write('        [%s] = {{%s}, {%s}, {%s}},\n' % (n, ', '.join('%.5ff' % x for x in z[n][:3]), ', '.join('%.5ff' % x for x in z[n][3:7]), ', '.join('%.1ff' % x for x in z[n][7:])))
                f.write('    },\n')
            f.write('};\n')
