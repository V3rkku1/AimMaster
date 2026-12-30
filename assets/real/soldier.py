# Builds ../models/soldier.glb, the players of the Realistic quality level: python3 (bpy numpy pillow scipy)  soldier.py DIR
# DIR/mpfb/data: MakeHuman base mesh hm08, targets, rig (CC0). DIR/as: unpacked MakeHuman asset packs (names and licences: ../weapons/CREDITS.txt)
# The body gets its clothes the MakeHuman way (.mhclo), then moves bone by bone onto the skeleton of ../models/bot.glb, so every clip of the bots fits.
import bpy, gzip, io, json, os, struct, sys, glob
import numpy as np
from PIL import Image, ImageFilter
from scipy.spatial import cKDTree

SRC, HERE = sys.argv[1] + '/', os.path.dirname(os.path.abspath(__file__)) + '/'
MH = SRC + 'mpfb/data/'
nz = lambda a: a / np.maximum(np.linalg.norm(a, axis=-1, keepdims=True), 1e-12)


def read_obj(p):  # positions, uvs, faces as (vertex list, uv list), group of every face
    v, t, f, g, cur = [], [], [], [], ''
    for l in open(p, errors='replace'):
        s = l.split()
        if not s: continue
        if s[0] == 'v': v.append([float(x) for x in s[1:4]])
        elif s[0] == 'vt': t.append([float(x) for x in s[1:3]])
        elif s[0] == 'g': cur = s[1] if len(s) > 1 else ''
        elif s[0] == 'f':
            q = [x.split('/') for x in s[1:]]
            f.append(([int(x[0]) - 1 for x in q], [int(x[1]) - 1 if len(x) > 1 and x[1] else 0 for x in q])), g.append(cur)
    return np.array(v), np.array(t) if t else np.zeros((1, 2)), f, g


# ---------- the man ----------
B, BT, BF, BG = read_obj(MH + '3dobjs/base.obj')
for name, k in (('caucasian-male-young', 1), ('universal-male-young-averagemuscle-averageweight', .6), ('universal-male-young-maxmuscle-averageweight', .4)):
    p = glob.glob(MH + 'targets/macrodetails/**/' + name + '.target.gz', recursive=True)[0]
    for l in gzip.open(p, 'rt'):
        s = l.split()
        if len(s) == 4 and s[0][0] != '#': B[int(s[0])] += k * np.array([float(x) for x in s[1:]])
cube = {}
for (q, _), g in zip(BF, BG):
    if g.startswith('joint-'): cube.setdefault(g, set()).update(q)
cube = {g: B[list(q)].mean(0) for g, q in cube.items()}
rig = json.load(open(MH + 'rigs/standard/rig.game_engine.json'))
W0 = json.load(open(MH + 'rigs/standard/weights.game_engine.json'))['weights']

# ---------- the bots' skeleton ----------
b = open(HERE + '../models/bot.glb', 'rb').read()
n = struct.unpack('<I', b[12:16])[0]
BOT, BBIN = json.loads(b[20:20 + n]), b[20 + n + 8:]
NODE, JOINT = BOT['nodes'], BOT['skins'][0]['joints']
par = {c: i for i, x in enumerate(NODE) for c in x.get('children', [])}


def glo(i):
    x, m = NODE[i], np.eye(4)
    a, c, d, w = x.get('rotation', [0, 0, 0, 1])
    m[:3, :3] = np.array([[1 - 2 * (c * c + d * d), 2 * (a * c - d * w), 2 * (a * d + c * w)], [2 * (a * c + d * w), 1 - 2 * (a * a + d * d), 2 * (c * d - a * w)], [2 * (a * d - c * w), 2 * (c * d + a * w), 1 - 2 * (a * a + c * c)]]) * np.array(x.get('scale', [1, 1, 1]))
    m[:3, 3] = x.get('translation', [0, 0, 0])
    return glo(par[i]) @ m if i in par else m


NAME = [NODE[i]['name'] for i in JOINT]
HEAD = {NODE[i]['name']: glo(i)[:3, 3] for i in JOINT}
PAIR = {'pelvis': 'DEF-hips', 'spine_01': 'DEF-spine.001', 'spine_02': 'DEF-spine.002', 'spine_03': 'DEF-spine.003', 'neck_01': 'DEF-neck', 'head': 'DEF-head'}
for s, S in (('l', 'L'), ('r', 'R')):
    PAIR.update({'clavicle_' + s: 'DEF-shoulder.' + S, 'upperarm_' + s: 'DEF-upper_arm.' + S, 'lowerarm_' + s: 'DEF-forearm.' + S, 'hand_' + s: 'DEF-hand.' + S, 'thigh_' + s: 'DEF-thigh.' + S, 'calf_' + s: 'DEF-shin.' + S, 'foot_' + s: 'DEF-foot.' + S, 'ball_' + s: 'DEF-toe.' + S})
    for f in ('index', 'middle', 'ring', 'pinky', 'thumb'):
        for k in '123': PAIR['%s_0%s_%s' % (f, k, s)] = 'DEF-%s.0%s.%s' % (f if f == 'thumb' else 'f_' + f, k, S)
MB = list(PAIR)
W = np.zeros((len(B), len(MB)))
for i, k in enumerate(MB):
    for v, w in W0.get(k, []): W[v, i] = w
W /= np.maximum(W.sum(1, keepdims=True), 1e-9)
# what follows a bone, and so gives its direction
NEXT = {'pelvis': 'spine_01', 'spine_01': 'spine_02', 'spine_02': 'spine_03', 'spine_03': 'neck_01', 'neck_01': 'head'}
for s in 'lr':
    NEXT.update({'clavicle_' + s: 'upperarm_' + s, 'upperarm_' + s: 'lowerarm_' + s, 'lowerarm_' + s: 'hand_' + s, 'hand_' + s: 'middle_01_' + s, 'thigh_' + s: 'calf_' + s, 'calf_' + s: 'foot_' + s, 'foot_' + s: 'ball_' + s})
    for f in ('index', 'middle', 'ring', 'pinky', 'thumb'): NEXT.update({'%s_01_%s' % (f, s): '%s_02_%s' % (f, s), '%s_02_%s' % (f, s): '%s_03_%s' % (f, s)})
mh = {k: cube[rig[k]['head']['cube_name']] for k in MB}
G = HEAD['DEF-head'][1] / (mh['head'][1] - B[:, 1][np.unique(sum((q for (q, _), g in zip(BF, BG) if g == 'body'), []))].min())  # decimetres to metres, same eye height


def turn(a, b):  # shortest rotation from a to b
    v, c = np.cross(a, b), a @ b
    K = np.array([[0, -v[2], v[1]], [v[2], 0, -v[0]], [-v[1], v[0], 0]])
    return np.eye(3) + K + K @ K / (1 + c)


TORSO = (HEAD['DEF-neck'] - HEAD['DEF-hips'])[1] / (mh['neck_01'] - mh['pelvis'])[1]
M, T = np.zeros((len(MB), 3, 3)), np.zeros((len(MB), 3))
for i, k in enumerate(MB):
    R, L = np.eye(3) * G, NEXT.get(k)
    if L and not k.startswith(('pelvis', 'spine', 'neck', 'clavicle')):
        a, c = mh[L] - mh[k], HEAD[PAIR[L]] - HEAD[PAIR[k]]
        la, lc = np.linalg.norm(a), np.linalg.norm(c)
        if k.startswith('foot'): a, c = a * [1, 1, 1], np.array([a[0] * .3, a[1], a[2]]) * lc / la  # soles stay flat
        R = turn(a / la, c / np.linalg.norm(c)) @ (np.eye(3) * G + np.outer(a, a) / la ** 2 * (np.linalg.norm(c) / la - G))
    elif L:  # torso: upright, only as long as theirs
        R = np.diag([G * 1.02, G if k.startswith('clavicle') else TORSO, G])
    elif '_03_' in k: R = M[MB.index(k.replace('_03_', '_02_'))]
    elif k.startswith('ball'): R = np.eye(3) * G
    M[i], T[i] = R, HEAD[PAIR[k]]
    if k.startswith('spine'): T[i][1] = HEAD['DEF-hips'][1] + (mh[k] - mh['pelvis'])[1] * TORSO  # their back bends elsewhere
MHJ = np.array([mh[k] for k in MB])
print('scale %.4f, torso' % G, {k: M[MB.index(k)][1, 1].round(3) for k in ('pelvis', 'spine_01', 'spine_02', 'spine_03', 'neck_01')})


def pose(p, w):  # the MakeHuman pose to the bots' bind pose
    return np.einsum('vb,bvi->vi', w, np.einsum('bij,vbj->bvi', M, p[:, None] - MHJ[None]) + T[:, None])


# ---------- clothes ----------
def wear(folder):
    clo = glob.glob(SRC + 'as/*/clothes/' + folder + '/' + folder + '.mhclo')[0]
    sc, rows, on, objf = np.ones(3), [], 0, ''
    for l in open(clo, errors='replace'):
        s = l.split()
        if not s: continue
        if s[0] in ('x_scale', 'y_scale', 'z_scale'):
            a = 'xyz'.index(s[0][0])
            sc[a] = abs(B[int(s[1])][a] - B[int(s[2])][a]) / float(s[3])
        elif s[0] == 'obj_file': objf = s[1]
        elif s[0] == 'verts': on = 1
        elif on and s[0][0].isdigit(): rows.append([float(x) for x in s] if len(s) == 9 else [float(s[0])] * 3 + [1, 0, 0, 0, 0, 0])
        elif on: on = 0
    r = np.array(rows)
    i, w, d = r[:, :3].astype(int), r[:, 3:6], r[:, 6:]
    v, t, f, _ = read_obj(os.path.dirname(clo) + '/' + objf)
    p = np.einsum('vk,vki->vi', w, B[i]) + d * sc
    a = np.clip(w, 0, None) + 1e-6
    q = np.einsum('vk,vkb->vb', a / a.sum(1, keepdims=True), W[i])
    return p, t, f, q / np.maximum(q.sum(1, keepdims=True), 1e-9)


def only(w, *keep):  # stiff things: weights of a few bones
    m = np.array([k.startswith(keep) for k in MB])
    w = w * m
    w[w.sum(1) < 1e-6, MB.index(keep[0])] = 1
    return w / w.sum(1, keepdims=True)


def mesh(p, t, f, w, ratio=1, smooth=0, uv=None):  # one vertex per corner uv, thinned out by Blender: positions, normals, uvs, weights, triangles
    me = bpy.data.meshes.new('m')
    me.from_pydata(p.tolist(), [], [q for q, _ in f])
    lay = me.uv_layers.new()
    lay.data.foreach_set('uv', np.concatenate([t[u] for _, u in f]).astype('f4').ravel())
    o = bpy.data.objects.new('m', me)
    bpy.context.collection.objects.link(o)
    for k in range(w.shape[1]):
        g = o.vertex_groups.new(name=str(k))
        for i in np.nonzero(w[:, k] > .01)[0]: g.add([int(i)], float(w[i, k]), 'REPLACE')
    if ratio < 1:
        d = o.modifiers.new('d', 'DECIMATE')
        d.ratio = ratio
    o.modifiers.new('t', 'TRIANGULATE')
    me = bpy.data.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get()))
    V, N = np.array([x.co for x in me.vertices]), np.array([x.normal for x in me.vertices])
    ww = np.zeros((len(V), w.shape[1]))
    for x in me.vertices:
        for g in x.groups: ww[x.index, g.group] = g.weight
    L = np.array([l.vertex_index for l in me.loops])
    U = np.empty(len(L) * 2, 'f4')
    me.uv_layers[0].data.foreach_get('uv', U)
    U = U.reshape(-1, 2)
    key = np.unique(np.c_[L, np.round(U * 4096)].astype(int), axis=0, return_index=True, return_inverse=True)
    tri = key[2].reshape(-1)[np.array([list(p.loop_indices) for p in me.polygons])]
    i = key[1]
    bpy.data.objects.remove(o)
    return V[L[i]], nz(N[L[i]]), U[i], ww[L[i]], tri


def part(folder, ratio, keep=None, grow=0, cut=None, shape=None):  # cut: nothing below this height
    p, t, f, w = wear(folder)
    if keep: w = only(w, *keep)
    p = pose(p, w)
    if shape: p = shape(p)
    if cut: f = [q for q in f if p[q[0], 1].max() > cut]
    m = mesh(p, t, f, w, ratio)
    return (m[0] + m[1] * grow,) + m[1:]


def tuck(p):  # trousers: loose over the boot's rim, then into the shaft
    ax = np.array([np.sign(p[:, 0]) * .089, p[:, 1], np.full(len(p), -.012)]).T
    k = np.interp(p[:, 1], [.27, .33, .37, .43, .52], [.62, .7, 1.12, 1.1, 1])[:, None]
    return ax + (p - ax) * k


# head under a knitted hood: neck and head of the body, ears pressed flat
use = [(q, u) for (q, u), g in zip(BF, BG) if g == 'body' and (W[q][:, [MB.index('head'), MB.index('neck_01')]].sum(1) > .35).all()]
idx = np.unique(sum((q for q, _ in use), []))
re = -np.ones(len(B), int)
re[idx] = np.arange(len(idx))
hf, hp = [([int(re[i]) for i in q], u) for q, u in use], pose(B[idx], W[idx])
nb = [set() for _ in idx]
for q, _ in hf:
    for k in range(len(q)): nb[q[k]].update((q[k - 1], q[(k + 1) % len(q)]))
c = HEAD['DEF-head'] + [0, .07, .02]
side = np.abs(hp[:, 0]) > .055
for it in range(60):  # ears go, mouth and nose soften
    q = np.array([hp[list(s)].mean(0) for s in nb])
    k = np.where(side & (np.abs(hp[:, 1] - c[1]) < .09), .9, .35 if it < 6 else 0)[:, None]
    hp = hp + (q - hp) * k
HTOP, HFRONT, HSIDE = hp[:, 1].max(), hp[:, 2].max(), np.abs(hp[(hp[:, 1] > c[1])][:, 0]).max()
print('head top %.3f front %.3f side %.3f, bone %s' % (HTOP, HFRONT, HSIDE, HEAD['DEF-head']))
head = mesh(hp, BT, hf, W[idx], .6)
head = (head[0] + head[1] * .004,) + head[1:]
print({k: v.round(3).tolist() for k, v in list(HEAD.items())[4:7]})


# ---------- made here: helmet, goggles, headset. Grids on the head: rows x columns of points ----------
one = lambda n: np.eye(len(MB))[np.full(n, MB.index('head'))]


def grid(P, closed=0, uvs=(1, 1)):
    r, n = P.shape[:2]
    f, t = [], []
    for i in range(r):
        for j in range(n + closed): t.append([j / max(n + closed - 1, 1) * uvs[0], i / max(r - 1, 1) * uvs[1]])
    for i in range(r - 1):
        for j in range(n - 1 + closed):
            a, b_, k = i * n + j, i * n + (j + 1) % n, n + closed
            f.append(([a, b_, b_ + n, a + n], [i * k + j, i * k + j + 1, (i + 1) * k + j + 1, (i + 1) * k + j]))
    return P.reshape(-1, 3), np.array(t), f


def solid(P, thick, **k):  # a shell with a rounded rim: outside, round the edge, inside
    r = P[-1]
    o = P[0].mean(0)
    inn = P - nz(P - o) * thick
    rim = [r + (inn[-1] - r) * s + nz(r - P[-2]) * thick * .45 * np.sin(np.pi * s) for s in (.2, .5, .8)]
    return grid(np.concatenate([P, np.array(rim), inn[::-1][:4]]), 1, **k)


HC = np.array([0, HTOP - .098, (HFRONT + hp[:, 2][hp[:, 1] > c[1]].min()) / 2 - .012])  # middle of the skull
a = np.linspace(0, 2 * np.pi, 48, endpoint=False)
fr, sd = np.cos(a), np.abs(np.sin(a))
low = np.interp(np.abs((a + np.pi) % (2 * np.pi) - np.pi), np.radians([0, 40, 68, 95, 120, 145, 180]), [.018, .014, .012, .022, .004, -.04, -.052])  # rim: over the eyebrows, cut high over the ears, deep behind
P = np.array([[HC + [np.sin(x) * .112 * np.sin(u) ** .92, .002 + (np.cos(u) * .124), np.cos(x) * (.136 if np.cos(x) > 0 else .128) * np.sin(u) ** .92] for x, l in zip(a, low) for u in [s * np.arccos(np.clip((l) / .124, -.6, .6))]] for s in np.linspace(.02, 1, 14)])
helmet = solid(P, .012, uvs=(4, 1.5))


def slab(at, size, yaw=0, r=.25):  # a box with soft edges
    y, x = np.linspace(-np.pi / 2, np.pi / 2, 9), np.linspace(0, 2 * np.pi, 20, endpoint=False)
    s = lambda q: np.sign(q) * np.abs(q) ** r
    P = np.array([[[s(np.cos(i)) * s(np.sin(j)), s(np.sin(i)), s(np.cos(i)) * s(np.cos(j))] for j in x] for i in y]) * np.array(size) / 2
    P = P @ np.array([[np.cos(yaw), 0, -np.sin(yaw)], [0, 1, 0], [np.sin(yaw), 0, np.cos(yaw)]])
    return grid(P[::-1] + np.array(at), 1, uvs=(.3, .3))


def join(*g):
    P, U, F, n, m = [], [], [], 0, 0
    for p, t, f in g:
        P.append(p), U.append(t), F.extend(([i + n for i in q], [i + m for i in u]) for q, u in f)
        n, m = n + len(p), m + len(t)
    return np.concatenate(P), np.concatenate(U), F


def tube(pts, r):  # a strap or cable along points, flat towards the head
    pts = np.array(pts, float)
    d = nz(np.gradient(pts, axis=0))
    o = nz(pts - HC - np.sum((pts - HC) * d, 1, keepdims=True) * d)
    s = np.cross(d, o)
    x = np.linspace(0, 2 * np.pi, 8, endpoint=False)
    return grid(np.array([p + np.cos(x)[:, None] * si * r[0] + np.sin(x)[:, None] * oi * r[1] for p, oi, si in zip(pts, o, s)]), 1, uvs=(.2, .5))


tree = cKDTree(hp)


def on_head(x, y, off):  # the point of the face straight ahead at (x, y)
    q = hp[(np.abs(hp[:, 0] - x) < .02) & (np.abs(hp[:, 1] - y) < .02) & (hp[:, 2] > HC[2])]
    return (q[:, 2].max() if len(q) else HC[2] + .05) + off


EY = HC[1] - .008  # height of the eyes
rails = [slab(HC + [s * .113, .03, -.012], [.012, .016, .085]) for s in (-1, 1)]
shroud = slab(HC + [0, .062, .125], [.04, .045, .016])
cups = [slab(HC + [s * .098, -.035, -.012], [.042, .078, .062], r=.55) for s in (-1, 1)]
mic = tube([HC + [-.098, -.05, .01], HC + [-.095, -.085, .045], HC + [-.07, -.1, .085], HC + [-.045, -.1, .1]], (.004, .004))
straps = [tube([HC + [s * .098, .0, z], HC + [s * .09, -.05, .02], HC + [s * .062, -.1, .04], HC + [0, -.135, .062]], (.009, .0025)) for s in (-1, 1) for z in (.05, -.04)]
gear = join(*rails, shroud, *cups, mic, *straps)
xs = np.linspace(-1, 1, 25)


def visor(grow, off, h):  # goggles: a curved band over the eyes, higher in the middle, notched for the nose
    row = []
    for v in np.linspace(-1, 1, 9):
        y = EY + v * h * (1 - .25 * np.abs(xs) ** 3) + np.where(v < 0, .012 * np.exp(-(xs / .16) ** 2) * -v, 0)
        x = xs * (.078 + grow)
        z = HC[2] + np.sqrt(np.maximum(1 - (x / .099) ** 2, 0)) * .112 + off - .006 * v * v
        row.append(np.c_[x, y, z])
    return np.array(row)


def frame():
    o, i = visor(.006, .0, .034), visor(-.004, .014, .026)
    ring = lambda G: np.concatenate([G[0], G[1:, -1], G[-1][::-1][1:], G[1:-1, 0][::-1]])
    a_, b_ = ring(o), ring(i)
    c_ = b_ + [0, 0, -.006]
    return grid(np.array([a_ + [0, 0, -.012], a_, b_, c_])[::-1], 1, uvs=(2, .3))


lens = grid(visor(-.004, .010, .026)[::-1])
band = [tube([[s * .082, EY, HC[2] + .062], [s * .108, EY + .012, HC[2] + .02], [s * .116, EY + .03, HC[2] - .03], [s * .08, EY + .03, HC[2] - .12], [0, EY + .028, HC[2] - .142]], (.014, .003)) for s in (-1, 1)]
gog = join(frame(), *band)


def made(g, ratio=1): return mesh(g[0], g[1], g[2], one(len(g[0])), ratio)


PARTS = [('shirt', part('elvs_male_shirt_untucked_bd1', .75, grow=.004, cut=1.06)), ('trousers', part('mindfront_male_trousers_1', 1, cut=.28, shape=tuck)), ('vest', part('mindfront_tactical_vest_male', .33, ('spine_03', 'spine_01', 'spine_02', 'pelvis'), .012)),
         ('helmet', made(helmet)), ('gloves', part('toigo_gloves_short', 1)), ('boots', part('mindfront_shoes_biker_boots_male', .3)), ('hood', head), ('gear', made(join(gear, gog))), ('lens', made(lens))]

for nme, m in PARTS: print('%-9s %5d vertices %5d triangles  %s .. %s' % (nme, len(m[0]), len(m[4]), m[0].min(0).round(2), m[0].max(0).round(2)))

# ---------- pictures: colour, and relief (x, y) + roughness ----------
def pic(pat, size, mode='RGB'):
    return np.asarray(Image.open(glob.glob(SRC + 'as/*/clothes/' + pat)[0]).convert(mode).resize((size, size), Image.LANCZOS), np.float32) / 255


lum = lambda c: c @ np.array([.3, .59, .11], np.float32)


def grey(c, mean, contrast=1):  # cloth that takes the team colour
    l = lum(c)
    l = np.clip((l / l.mean()) ** contrast * mean, 0, 1)
    return np.repeat(l[..., None], 3, 2)


def weave(size, k, amp, seed=3):  # relief of a plain weave, k threads across
    y, x = np.mgrid[:size, :size] / size * k * 2 * np.pi
    return amp * np.cos(x), amp * np.cos(y)


def relief(nrm, rough, size, thread=0, amp=.12):
    x, y = (nrm[..., 0] * 2 - 1, nrm[..., 1] * 2 - 1) if nrm is not None else (np.zeros((size, size)), np.zeros((size, size)))
    if thread: a_, b_ = weave(size, thread, amp); x, y = x + a_, y + b_
    return np.dstack([np.clip(x, -1, 1) * .5 + .5, np.clip(y, -1, 1) * .5 + .5, np.broadcast_to(rough, (size, size))])


def noise(size, seed, octaves=5):
    r, o = np.random.default_rng(seed), np.zeros((size, size), np.float32)
    for k in range(octaves):
        n_ = 4 << k
        o += np.asarray(Image.fromarray(np.pad(r.random((n_, n_)).astype(np.float32), ((0, 1), (0, 1)), 'wrap')).resize((size, size), Image.BICUBIC)) * .5 ** k
    return (o - o.min()) / (o.max() - o.min())


def bump(h, k): return np.dstack([(np.roll(h, 1, 1) - np.roll(h, -1, 1)) * k * .5 + .5, (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * k * .5 + .5, h * 0 + 1])


flat = lambda s, c: np.broadcast_to(np.array(c, np.float32), (s, s, 3)) * (.8 + .4 * noise(s, 5)[..., None])
v = pic('mindfront_tactical_vest_male/Tactical_Vest.png', 1024)
y, x = np.mgrid[:512, :512] / 512
knit = np.abs(np.sin(x * np.pi * 60)) * (.7 + .3 * np.abs(np.sin(y * np.pi * 90 + np.floor(x * 60) * 1.6)))
PIC = {
    'shirt': (grey(pic('elvs_male_shirt_untucked_bd1/shirttietex1.png', 1024), .5, .8) * (.75 + .5 * noise(1024, 2)[..., None]), relief(bump(noise(1024, 9, 5) ** 1.5, 14), .86, 1024, 256, .06)),
    'trousers': (grey(pic('mindfront_male_trousers_1/M_Trousers_01.png', 1024), .5, .55), relief(pic('mindfront_male_trousers_1/M_Trousers_01_NRM.png', 1024), .86, 1024, 256, .06)),
    'vest': (np.clip(grey(v, .45, .26), 0, 1), relief(pic('mindfront_tactical_vest_male/Tactical_Vest_NRM.png', 1024), .82, 1024)),
    'helmet': (flat(512, [.5, .5, .5]), relief(bump(noise(512, 4), 3), .8, 512, 128)),
    'gloves': (flat(512, [.13, .125, .12]), relief(bump(noise(512, 8), 6), .7, 512, 100, .1)),
    'boots': (np.clip(pic('mindfront_shoes_biker_boots_male/Shoes_Biker_Boots.png', 1024) * [1.25, 1.12, 1], 0, 1), relief(pic('mindfront_shoes_biker_boots_male/Shoes_Biker_Boots_NRM.png', 1024), .55, 1024)),
    'hood': (np.repeat((.085 + .05 * knit)[..., None], 3, 2) * [1, .98, .95], relief(bump(knit, .9), .95, 512)),
    'gear': (flat(256, [.07, .07, .068]), relief(bump(noise(256, 6), 2), .55, 256)),
    'lens': (flat(64, [.03, .028, .025]), relief(None, .07, 64)),
}

# ---------- glTF: this mesh on the bots' skeleton, no clips ----------
bins, views, acc = bytearray(), [], []


def view(d):
    while len(bins) % 4: bins.append(0)
    views.append({'buffer': 0, 'byteOffset': len(bins), 'byteLength': len(d)})
    bins.extend(d)
    return len(views) - 1


def access(a, kind, ct):
    x = {'bufferView': view(a.tobytes()), 'componentType': ct, 'count': len(a), 'type': kind}
    if kind == 'VEC3': x['min'], x['max'] = a.min(0).tolist(), a.max(0).tolist()
    acc.append(x)
    return len(acc) - 1


J = np.array([NAME.index(PAIR[k]) for k in MB])
mats, imgs, prims = [], [], []
for nme, (p, nr, uv, w, tri) in PARTS:
    uv = np.c_[uv[:, 0], 1 - uv[:, 1]]
    e1, e2, d1, d2 = p[tri[:, 1]] - p[tri[:, 0]], p[tri[:, 2]] - p[tri[:, 0]], uv[tri[:, 1]] - uv[tri[:, 0]], uv[tri[:, 2]] - uv[tri[:, 0]]
    det = d1[:, 0] * d2[:, 1] - d2[:, 0] * d1[:, 1]
    det = np.where(np.abs(det) < 1e-12, 1e-12, det)[:, None]
    t_, b_ = np.zeros_like(p), np.zeros_like(p)
    for k in range(3):
        np.add.at(t_, tri[:, k], (e1 * d2[:, 1:] - e2 * d1[:, 1:]) / det * np.abs(det)), np.add.at(b_, tri[:, k], (e2 * d1[:, :1] - e1 * d2[:, :1]) / det * np.abs(det))
    t_ = nz(t_ - nr * np.sum(t_ * nr, 1, keepdims=True))
    h = np.where(np.sum(np.cross(nr, t_) * -b_, 1) < 0, -1, 1)  # pictures run downwards, relief up
    o = np.argsort(-w, 1)[:, :4]
    ww = np.take_along_axis(w, o, 1)
    ww = ww / np.maximum(ww.sum(1, keepdims=True), 1e-9)
    col, rel = PIC[nme]
    for a_ in (col, rel):
        f = io.BytesIO()
        Image.fromarray((np.clip(a_, 0, 1) * 255 + .5).astype(np.uint8)).save(f, 'JPEG', quality=85, subsampling=0 if a_ is rel else 2)
        imgs.append({'bufferView': view(f.getvalue()), 'mimeType': 'image/jpeg'})
    k = len(mats)
    mats.append({'name': nme, 'pbrMetallicRoughness': {'baseColorTexture': {'index': 2 * k}, 'metallicFactor': 0}, 'normalTexture': {'index': 2 * k + 1}})
    assert len(p) < 65536
    prims.append({'attributes': {'POSITION': access(p.astype('<f4'), 'VEC3', 5126), 'NORMAL': access(nr.astype('<f4'), 'VEC3', 5126), 'TEXCOORD_0': access(uv.astype('<f4'), 'VEC2', 5126),
                                 'TANGENT': access(np.c_[t_, h].astype('<f4'), 'VEC4', 5126), 'JOINTS_0': access(J[o].astype('u1'), 'VEC4', 5121), 'WEIGHTS_0': access(ww.astype('<f4'), 'VEC4', 5126)},
                  'indices': access(tri.ravel().astype('<u2'), 'SCALAR', 5123), 'material': k})
sk = BOT['skins'][0]
ib = BOT['accessors'][sk['inverseBindMatrices']]
q = BOT['bufferViews'][ib['bufferView']]
at = q.get('byteOffset', 0) + ib.get('byteOffset', 0)
acc.append({'bufferView': view(BBIN[at:at + 64 * ib['count']]), 'componentType': 5126, 'count': ib['count'], 'type': 'MAT4'})
sk['inverseBindMatrices'] = len(acc) - 1
g = {'asset': {'version': '2.0'}, 'scene': 0, 'scenes': BOT['scenes'], 'nodes': NODE, 'skins': [sk], 'meshes': [{'name': 'soldier', 'primitives': prims}], 'materials': mats, 'textures': [{'source': i} for i in range(len(imgs))], 'images': imgs, 'accessors': acc, 'bufferViews': views, 'buffers': [{'byteLength': len(bins)}]}
while len(bins) % 4: bins.append(0)
g['buffers'][0]['byteLength'] = len(bins)
js = json.dumps(g, separators=(',', ':')).encode()
js += b' ' * (-len(js) % 4)
open(HERE + '../models/soldier.glb', 'wb').write(struct.pack('<4sII', b'glTF', 2, 28 + len(js) + len(bins)) + struct.pack('<I4s', len(js), b'JSON') + js + struct.pack('<I4s', len(bins), b'BIN\0') + bins)
print('soldier.glb', 28 + len(js) + len(bins))
