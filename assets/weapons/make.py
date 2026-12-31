# Builds the weapon models: python3.13 with "pip install bpy numpy pillow", then  python make.py <name|all> [out dir] [texture size]
# Side view in cm: f = forward (muzzle, blade tip), u = up, s = right. The game frame is y up, -z forward, 0.0115 units per cm:
# guns: bore at u 2.6, right hand on a grip that starts at f -10.4, u -3.9 (pistol f -2.6, u -1.7); knives: guard at f 0, edge down.
# Baked to one colour JPEG and one mask JPEG (R finish paint x its shading, G roughness, B metal), written as a small GLB. No exporter add-on, no texture downloads.
import bpy, bmesh, io, json, math, os, struct, sys
import numpy as np
from mathutils import Vector
from PIL import Image

K = 0.0115
HERE = os.path.dirname(os.path.abspath(__file__))
parts = []
# name: colour, metal, roughness, edge wear colour, wear amount, grain, takes paint
MAT = {
    'black':   ((.032, .033, .0355), 1, .38, (.42, .43, .45), .75, 'fine', 1),    # blued / coated steel
    'dark':    ((.024, .0245, .026), 1, .46, (.30, .31, .33), .55, 'fine', 0),    # barrel, small parts
    'steel':   ((.42, .43, .45), 1, .27, (.75, .76, .78), .5, 'brush', 0),
    'blade':   ((.27, .28, .30), 1, .27, (.62, .63, .66), .4, 'brush', 1),
    'edge':    ((.92, .93, .95), 1, .12, (.95, .95, .97), .3, 'brush', 0),       # polished grind
    'polymer': ((.040, .041, .044), 0, .55, (.12, .12, .125), .5, 'speck', 1),
    'grip':    ((.026, .026, .028), 0, .78, (.07, .07, .072), .4, 'stipple', 0),
    'rubber':  ((.020, .020, .021), 0, .88, (.05, .05, .05), .3, 'speck', 0),
    'green':   ((.105, .130, .062), 0, .58, (.21, .23, .15), .5, 'speck', 1),    # AWP stock
    'olive':   ((.085, .090, .060), 0, .70, (.17, .17, .13), .4, 'speck', 0),
    'wood':    ((.20, .066, .021), 0, .34, (.42, .20, .09), .4, 'wood', 1),
    'walnut':  ((.125, .052, .022), 0, .36, (.28, .14, .07), .4, 'wood', 0),
    'g10':     ((.040, .042, .046), 0, .62, (.13, .13, .14), .5, 'weave', 0),
    'brass':   ((.80, .54, .20), 1, .26, (.98, .80, .45), .6, 'brush', 0),
    'glass':   ((.020, .035, .075), 0, .04, (.02, .035, .075), 0, 'none', 0),
    'red':     ((.75, .03, .02), 0, .40, (.8, .1, .1), 0, 'none', 0),
    'nickel':  ((.235, .235, .245), 1, .33, (.66, .66, .68), .55, 'brush', 1),    # satin, the Desert Eagle
    'gun':     ((.070, .069, .067), 1, .47, (.36, .35, .34), .6, 'fine', 1),      # matte gunmetal
    'orange':  ((.85, .20, .025), 0, .42, (.9, .35, .1), .3, 'none', 0),
    'white':   ((.80, .82, .78), 0, .45, (.8, .8, .8), 0, 'none', 0),
    'cast':    ((.046, .044, .031), 0, .60, (.16, .16, .13), .5, 'cast', 0),      # grenades: the HE's rough body
    'yellow':  ((.78, .66, .10), 0, .55, (.42, .40, .24), .6, 'chip', 0),
    'fuze':    ((.150, .130, .068), 0, .50, (.40, .38, .30), .7, 'fine', 0),
    'fuzeg':   ((.066, .076, .064), 0, .50, (.30, .31, .29), .6, 'fine', 0),
    'tan':     ((.300, .160, .100), 0, .66, (.46, .30, .21), .5, 'speck', 0),     # the flashbang
    'teal':    ((.085, .260, .225), 0, .60, (.30, .20, .14), .6, 'chip', 0),
    'ball':    ((.66, .42, .015), 0, .38, (.7, .5, .1), 0, 'none', 0),
    'can':     ((.105, .105, .110), 1, .40, (.42, .42, .43), .5, 'brush', 0),     # the smoke: dark brushed steel
    'canop':   ((.86, .27, .03), 0, .50, (.55, .52, .48), .4, 'fine', 0),
    'ink':     ((.030, .022, .020), 0, .70, (.03, .02, .02), 0, 'none', 0),
    'redcan':  ((.560, .075, .080), 0, .48, (.60, .62, .64), .7, 'chip', 0),      # the incendiary
    'silver':  ((.420, .420, .410), 1, .42, (.72, .72, .72), .5, 'fine', 0),
    'bottle':  ((.030, .038, .012), 0, .07, (.05, .06, .03), 0, 'none', 0),
    'paper':   ((.560, .470, .330), 0, .80, (.36, .28, .18), .5, 'chip', 0),
    'rag':     ((.210, .070, .042), 0, .95, (.30, .13, .09), .3, 'weave', 0),
}


def V(f, u, s): return Vector((s * K, f * K, u * K))


def material(name):
    if name in bpy.data.materials: return bpy.data.materials[name]
    col, metal, rough, wcol, wamt, grain, paint = MAT[name]
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    t = m.node_tree
    t.nodes.clear()
    N = lambda k, **kw: node(t, k, **kw)
    link = t.links.new
    geo = N('ShaderNodeNewGeometry')
    # edges: where the bevelled normal differs from the face normal, broken up by noise
    bev = N('ShaderNodeBevel', samples=8)
    bev.inputs['Radius'].default_value = 0.10 * K
    dot = N('ShaderNodeVectorMath', operation='DOT_PRODUCT')
    link(bev.outputs[0], dot.inputs[0]), link(geo.outputs['True Normal'], dot.inputs[1])
    edge = ramp(t, dot.outputs['Value'], .985, .90)
    n1 = noise(t, geo, (1, 1, 1), 2.2 / K / 4, 6, .65)
    wear = math_(t, 'MULTIPLY', edge, ramp(t, n1, .38, .62))
    wear = math_(t, 'MULTIPLY', wear, wamt)
    # surface grain
    if grain == 'wood':
        warp = noise(t, geo, (6, .5, 6), 1 / K / 7, 3, .5)
        w = noise(t, geo, (7, .22, 7), 1 / K / 1.6, 8, .7)
        g = math_(t, 'ADD', math_(t, 'MULTIPLY', ramp(t, w, .3, .7), 1.0), math_(t, 'MULTIPLY', ramp(t, warp, .3, .7), .5))
        g = math_(t, 'MULTIPLY_ADD', g, .62, .42)
        ro = math_(t, 'MULTIPLY_ADD', w, .25, rough - .1)
    elif grain == 'brush':
        w = noise(t, geo, (.4, .4, 9), 1 / K / .5, 4, .6)
        g = math_(t, 'MULTIPLY_ADD', w, .22, .89)
        sm = noise(t, geo, (1, 1, 1), 1 / K / 3, 5, .6)
        ro = math_(t, 'ADD', math_(t, 'MULTIPLY_ADD', w, .16, rough - .1), math_(t, 'MULTIPLY', ramp(t, sm, .5, .75), .10))
    elif grain == 'none':
        g = value(t, 1); ro = value(t, rough)
    else:
        sc = {'fine': .10, 'speck': .06, 'stipple': .09, 'weave': .16, 'cast': .22, 'chip': .10}[grain]
        w = noise(t, geo, (1, 1, 1), 1 / K / sc, 2, .5)
        big = noise(t, geo, (1, 1, 1), 1 / K / 2.5, 6, .6)
        k = {'fine': .15, 'speck': .30, 'stipple': .9, 'weave': .5, 'cast': 1.5, 'chip': .15}[grain]
        if grain == 'chip': wear = math_(t, 'MAXIMUM', wear, ramp(t, noise(t, geo, (1, 1, 1), 1 / K / 1.7, 4, .55), .665, .675))  # paint gone in flakes
        g = math_(t, 'ADD', math_(t, 'MULTIPLY_ADD', w, k, 1 - k * .55), math_(t, 'MULTIPLY_ADD', big, .5, -.22))
        ro = math_(t, 'MULTIPLY_ADD', big, .35, rough - .17)
    ao = N('ShaderNodeAmbientOcclusion', samples=12)
    ao.inputs['Distance'].default_value = 1.6 * K
    aov = math_(t, 'POWER', ao.outputs['AO'], 1.15)
    aov = math_(t, 'MULTIPLY_ADD', aov, .85, .15)
    base = N('ShaderNodeMix', data_type='RGBA')
    base.inputs[6].default_value = (*col, 1)
    base.inputs[7].default_value = (*wcol, 1)
    link(wear, base.inputs[0])
    shade = N('ShaderNodeVectorMath', operation='SCALE')
    link(base.outputs[2], shade.inputs[0])
    link(math_(t, 'MULTIPLY', g, aov), shade.inputs['Scale'])
    e1 = N('ShaderNodeEmission', name='COL')
    link(shade.outputs[0], e1.inputs[0])
    comb = N('ShaderNodeCombineColor')
    # painted parts lose their paint where they are worn; corners are dull
    coat = math_(t, 'MULTIPLY', math_(t, 'SUBTRACT', 1, math_(t, 'MULTIPLY', wear, 1.3), clamp=True), math_(t, 'MULTIPLY', math_(t, 'MULTIPLY', g, aov), .8 * paint))
    link(coat, comb.inputs[0])
    link(math_(t, 'ADD', math_(t, 'SUBTRACT', ro, math_(t, 'MULTIPLY', wear, .12)), math_(t, 'MULTIPLY', math_(t, 'SUBTRACT', 1, ao.outputs['AO']), .4), clamp=True), comb.inputs[1])
    comb.inputs[2].default_value = metal
    e2 = N('ShaderNodeEmission', name='ORM')
    link(comb.outputs[0], e2.inputs[0])
    N('ShaderNodeOutputMaterial', name='OUT')
    N('ShaderNodeTexImage', name='BAKE')
    return m


def node(t, k, **kw):
    n = t.nodes.new(k)
    for a, b in kw.items(): setattr(n, a, b)
    return n


def value(t, v):
    n = node(t, 'ShaderNodeValue')
    n.outputs[0].default_value = v
    return n.outputs[0]


def math_(t, op, *a, clamp=False):
    n = node(t, 'ShaderNodeMath', operation=op, use_clamp=clamp)
    for i, x in enumerate(a):
        if isinstance(x, (int, float)): n.inputs[i].default_value = x
        else: t.links.new(x, n.inputs[i])
    return n.outputs[0]


def ramp(t, x, lo, hi):
    n = node(t, 'ShaderNodeMapRange', clamp=True)
    t.links.new(x, n.inputs[0])
    n.inputs[1].default_value, n.inputs[2].default_value = lo, hi
    return n.outputs[0]


def noise(t, geo, scale, freq, detail, rough):
    m = node(t, 'ShaderNodeVectorMath', operation='MULTIPLY')
    t.links.new(geo.outputs['Position'], m.inputs[0])
    m.inputs[1].default_value = scale
    n = node(t, 'ShaderNodeTexNoise')
    t.links.new(m.outputs[0], n.inputs['Vector'])
    n.inputs['Scale'].default_value, n.inputs['Detail'].default_value, n.inputs['Roughness'].default_value = freq, detail, rough
    return n.outputs[0]


# ---------- shapes ----------
def add(bm, mat, part, bevel=0, seg=2, name='p'):
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me), bm.free()
    o = bpy.data.objects.new(name, me)
    bpy.context.collection.objects.link(o)
    for m in (mat if isinstance(mat, tuple) else (mat,)): me.materials.append(material(m))
    o['part'], o['bevel'], o['seg'] = part, bevel, seg
    parts.append(o)
    return o


def solid(pts, w, mat, bevel=.08, s=0, part=0, seg=2):  # side profile [(f, u)], w wide about s
    bm = bmesh.new()
    a = [bm.verts.new(V(f, u, s - w / 2)) for f, u in pts]
    b = [bm.verts.new(V(f, u, s + w / 2)) for f, u in pts]
    bm.faces.new(a), bm.faces.new(b)
    for i in range(len(pts)): bm.faces.new((a[i], a[i - 1], b[i - 1], b[i]))
    return add(bm, mat, part, bevel, seg)


def xsec(pts, f0, f1, mat, bevel=.08, part=0, seg=2):  # front profile [(s, u)] from f0 to f1
    bm = bmesh.new()
    a = [bm.verts.new(V(f0, u, s)) for s, u in pts]
    b = [bm.verts.new(V(f1, u, s)) for s, u in pts]
    bm.faces.new(a), bm.faces.new(b)
    for i in range(len(pts)): bm.faces.new((a[i], a[i - 1], b[i - 1], b[i]))
    return add(bm, mat, part, bevel, seg)


def box(f0, f1, u0, u1, w, mat, bevel=.05, s=0, part=0, seg=2): return solid([(f0, u0), (f1, u0), (f1, u1), (f0, u1)], w, mat, bevel, s, part, seg)


def lathe(prof, u, mat, s=0, n=36, bevel=.05, part=0, flat=1, up=0, turn=0):  # [(f, radius)] turned about the f axis; flat: squash in s; up: about the u axis instead, u is then its f
    bm = bmesh.new()
    V = (lambda f, y, s: globals()['V'](y, f, s)) if up else globals()['V']
    rings = []
    for f, r in prof:
        if r <= 0: rings.append([bm.verts.new(V(f, u, s))]); continue
        rings.append([bm.verts.new(V(f, u + r * math.cos(turn + i * 2 * math.pi / n), s + flat * r * math.sin(turn + i * 2 * math.pi / n))) for i in range(n)])
    for a, b in zip(rings, rings[1:]):
        for i in range(n):
            q = [a[i % len(a)], a[(i + 1) % n % len(a)], b[(i + 1) % n % len(b)], b[i % len(b)]]
            q = list(dict.fromkeys(q))
            if len(q) > 2: bm.faces.new(q)
    for r in (rings[0], rings[-1]):
        if len(r) > 1: bm.faces.new(r)
    return add(bm, mat, part, bevel)


def pin(f, u, r, w, mat, s=0, n=24, bevel=.04, part=0):  # cylinder across the gun
    return solid([(f + r * math.cos(i * 2 * math.pi / n), u + r * math.sin(i * 2 * math.pi / n)) for i in range(n)], w, mat, bevel, s, part)


def post(f, s, u0, u1, r, mat, n=24, bevel=.05, part=0):  # upright cylinder
    bm = bmesh.new()
    a = [bm.verts.new(V(f + r * math.cos(i * 2 * math.pi / n), u0, s + r * math.sin(i * 2 * math.pi / n))) for i in range(n)]
    b = [bm.verts.new(V(f + r * math.cos(i * 2 * math.pi / n), u1, s + r * math.sin(i * 2 * math.pi / n))) for i in range(n)]
    bm.faces.new(a), bm.faces.new(b)
    for i in range(n): bm.faces.new((a[i], a[i - 1], b[i - 1], b[i]))
    return add(bm, mat, part, bevel)


def rod(a, b, r, mat, n=16, bevel=.03, part=0):  # (f, u, s) to (f, u, s)
    p, q = V(*a), V(*b)
    d = (q - p).normalized()
    x = d.orthogonal().normalized()
    y = d.cross(x)
    bm = bmesh.new()
    ra = [bm.verts.new(p + (x * math.cos(i * 2 * math.pi / n) + y * math.sin(i * 2 * math.pi / n)) * r * K) for i in range(n)]
    rb = [bm.verts.new(q + (x * math.cos(i * 2 * math.pi / n) + y * math.sin(i * 2 * math.pi / n)) * r * K) for i in range(n)]
    bm.faces.new(ra), bm.faces.new(rb)
    for i in range(n): bm.faces.new((ra[i], ra[i - 1], rb[i - 1], rb[i]))
    return add(bm, mat, part, bevel)


def loft(rows, mat, n=32, e=2.5, part=0, bevel=0):  # handle along f: rows (f, u centre, half height, half width), superellipse sections
    bm = bmesh.new()
    rings = []
    for f, u, hu, hs in rows:
        r = []
        for i in range(n):
            a = i * 2 * math.pi / n
            c, d = math.cos(a), math.sin(a)
            r.append(bm.verts.new(V(f, u + hu * math.copysign(abs(c) ** (2 / e), c), hs * math.copysign(abs(d) ** (2 / e), d))))
        rings.append(r)
    for a, b in zip(rings, rings[1:]):
        for i in range(n): bm.faces.new((a[i], a[i - 1], b[i - 1], b[i]))
    bm.faces.new(rings[0]), bm.faces.new(rings[-1])
    return add(bm, mat, part, bevel)


def blade(rows, t, part=0, mats=('blade', 'edge'), spine=.75):  # rows: (spine f, u, edge f, u, share of the width that stays flat); t thick. Last row is the tip
    bm = bmesh.new()
    R = []
    for i, (sf, su, ef, eu, g) in enumerate(rows):
        k = i / (len(rows) - 1)
        tt = t * (1 - .55 * k ** 3)
        S_, E = Vector((sf, su)), Vector((ef, eu))
        G, C = S_.lerp(E, g), S_.lerp(E, .06)
        if i == len(rows) - 1: R.append([bm.verts.new(V(sf, su, 0))]); continue
        R.append([bm.verts.new(V(*p, s)) for p, s in ((S_, tt / 2 * spine), (C, tt / 2), (G, tt / 2), (E, .012), (E, -.012), (G, -tt / 2), (C, -tt / 2), (S_, -tt / 2 * spine))])
    for a, b in zip(R, R[1:]):
        for i in range(8):
            q = list(dict.fromkeys([a[i], a[(i + 1) % 8], b[(i + 1) % 8 % len(b)], b[i % len(b)]]))
            f = bm.faces.new(q)
            f.material_index = 1 if i in (2, 4, 3) else 0
        if len(b) > 1:
            for i in range(8): bm.edges.get((a[i], b[i])).smooth = False
        else:
            for i in range(8): bm.edges.get((a[i], b[0])).smooth = False
    bm.faces.new(R[0])
    return add(bm, mats, part, 0)


def curve(pts, n):  # smooth Catmull-Rom line through points
    P = [Vector(p) for p in pts]
    P = [P[0] * 2 - P[1]] + P + [P[-1] * 2 - P[-2]]
    out = []
    for i in range(n):
        x = i / (n - 1) * (len(P) - 3)
        k = min(int(x), len(P) - 4)
        t = x - k
        a, b, c, d = P[k:k + 4]
        out.append(tuple(.5 * ((2 * b) + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3)))
    return out


def cap(f0, f1, u, r, n=10):  # stadium outline: slots, fullers
    return [(f1 + r * math.cos(a), u + r * math.sin(a)) for a in [-math.pi / 2 + math.pi * i / n for i in range(n + 1)]] + [(f0 + r * math.cos(a), u + r * math.sin(a)) for a in [math.pi / 2 + math.pi * i / n for i in range(n + 1)]]


def apply(o):
    dg = bpy.context.evaluated_depsgraph_get()
    me = bpy.data.meshes.new_from_object(o.evaluated_get(dg))
    o.modifiers.clear()
    o.data = me


def cut(o, *tools):  # subtract; each tool is a part just made
    for t in tools:
        m = o.modifiers.new('b', 'BOOLEAN')
        m.operation, m.object, m.solver = 'DIFFERENCE', t, 'EXACT'
        apply(o)
        parts.remove(t), bpy.data.objects.remove(t)
    return o


# ---------- weapons ----------
def rail(f0, f1, u, w=2.1, mat='black'):  # picatinny
    box(f0, f1, u - .25, u + .28, w * .72, mat, .04)
    xs = [(-w / 2, u + .28), (-w / 2 + .3, u + .58), (w / 2 - .3, u + .58), (w / 2, u + .28), (w / 2 - .22, u + .05), (-w / 2 + .22, u + .05)]
    f = f0
    while f < f1 - .4: xsec(xs, f, f + .55, mat, 0); f += 1.0


def m4():
    up = xsec([(-1.35, 1.0), (1.35, 1.0), (1.5, 1.6), (1.5, 3.7), (1.0, 4.7), (-1.0, 4.7), (-1.5, 3.7), (-1.5, 1.6)], -13, 8, 'black', .10)
    cut(up, box(-4.2, 2.6, 1.9, 3.5, 1.2, 'black', 0, 1.6))
    lathe([(-4.0, .78), (2.5, .78)], 2.6, 'steel', s=.55, n=20)
    solid([(-5.6, 2.0), (-4.4, 2.0), (-4.4, 3.6), (-5.2, 3.4)], .9, 'black', .10, 1.7)              # brass deflector
    rod((-8.6, 3.0, 1.2), (-10.4, 2.7, 2.5), .62, 'dark')                                          # forward assist
    solid([(-13.4, 1.0), (8, 1.0), (8, .3), (6.0, -.3), (5.8, -4.8), (-2.0, -4.4), (-2.4, -1.5), (-7.4, -1.6), (-8.0, -2.6), (-12.9, -2.6), (-14.4, -.6), (-14.4, .6)], 2.5, 'black', .12)
    xsec([(-1.55, -4.9), (1.55, -4.9), (1.45, -1.4), (-1.45, -1.4)], -2.0, 5.9, 'black', .12)
    solid([(-1.8, -3.6), (-1.8, -4.1), (-8.2, -4.5), (-8.9, -3.9), (-8.6, -2.4), (-8.0, -2.4), (-8.0, -3.8), (-7.6, -4.0), (-2.6, -3.6)], 1.1, 'black', .10)
    solid(curve([(-4.9, -1.4), (-5.1, -2.3), (-4.6, -3.3)], 7) + curve([(-5.2, -3.4), (-5.9, -2.3), (-5.8, -1.4)], 7), .75, 'steel', .08)
    solid([(-7.7, -2.2), (-12.7, -2.2), (-13.4, -3.6), (-13.2, -4.6), (-16.0, -12.4), (-15.4, -13.2), (-11.8, -13.6), (-11.2, -13.0), (-10.2, -8.6), (-9.9, -7.0), (-9.0, -5.0)], 2.2, 'grip', .5, seg=3)
    lathe([(-13, 1.55), (-14.2, 1.55), (-14.2, 1.85), (-15.2, 1.85), (-15.2, 1.45), (-29.5, 1.45)], 2.5, 'dark')
    st = solid([(-17.5, 4.1), (-31, 4.4), (-32, 3.9), (-32, -7.2), (-31, -8.4), (-29.4, -8.2), (-26.6, -2.4), (-24.4, -.6), (-18.2, .2), (-17.5, 1.0)], 3.2, 'polymer', .45, seg=3)
    cut(st, solid([(-25.8, -.4), (-29.8, -.6), (-30.4, -1.2), (-30.4, -5.8), (-29.8, -6.0), (-27.6, -2.0)], 6, 'polymer', 0))
    for s in (-1, 1): box(-29.5, -19.5, 1.7, 3.3, .3, 'polymer', .10, s * 1.7)
    box(-33.0, -31.7, -8.0, 4.0, 3.1, 'rubber', .30, seg=3)
    for i in range(8): box(-33.12, -32.9, -7.0 + i * 1.35, -6.5 + i * 1.35, 2.7, 'rubber', .03)
    hg = xsec([(-1.15, .15), (1.15, .15), (2.15, 1.35), (2.15, 3.7), (1.05, 4.75), (-1.05, 4.75), (-2.15, 3.7), (-2.15, 1.35)], 8, 30.5, 'polymer', .14)
    cut(hg, *[solid(cap(f, f + 2.4, 2.5, .38), 8, 'dark', 0) for f in (10.6, 15.0, 19.4, 23.8)])
    cut(hg, xsec([(-1.5, 1.2), (1.5, 1.2), (1.5, 3.6), (-1.5, 3.6)], 7, 31, 'dark', 0))
    lathe([(8.2, 1.05), (31, 1.05)], 2.6, 'dark')                                                   # barrel under the handguard
    rail(-12.6, 30.2, 4.95)
    lathe([(30, 1.0), (33.4, 1.0), (33.4, 1.5), (36, 1.5), (36, .92), (45.5, .92)], 2.6, 'dark')     # gas block, barrel
    br = lathe([(45.2, 1.15), (45.9, 1.25), (51.4, 1.25), (51.9, 1.1)], 2.6, 'black')
    cut(br, *[box(f, f + .5, 2.0, 5, 5, 'dark', 0) for f in (47.0, 48.3, 49.6)])
    lathe([(51.8, .55), (52.0, .55)], 2.6, 'rubber')
    # red dot
    box(-6.6, .6, 5.45, 6.3, 2.4, 'black', .10)
    ho = xsec([(-1.7, 6.2), (1.7, 6.2), (1.95, 7.0), (1.95, 9.5), (1.4, 10.0), (-1.4, 10.0), (-1.95, 9.5), (-1.95, 7.0)], -6.0, .4, 'black', .16)
    cut(ho, xsec([(-1.45, 6.7), (1.45, 6.7), (1.45, 9.4), (1.1, 9.65), (-1.1, 9.65), (-1.45, 9.4)], -9, 3, 'dark', 0))
    post(-3.4, 0, 9.9, 10.45, .62, 'dark'), pin(-1.4, 6.9, .55, .5, 'dark', 2.0)
    for f in (-12.3, 27.3):                                                                          # back-up sights, folded
        solid([(f, 5.4), (f + 2.6, 5.4), (f + 2.6, 5.9), (f + 2.0, 6.35), (f + .4, 6.35), (f, 5.9)], 1.5, 'black', .08)
    solid([(-13.8, 4.1), (-12.6, 4.1), (-12.6, 4.7), (-13.8, 4.7)], 3.8, 'dark', .10)                # charging handle
    for f, u in ((6.9, .35), (-12.6, .1), (-6.6, -.2), (-3.9, -.2)): pin(f, u, .28, 2.75, 'dark')
    pin(-10.2, .3, .42, 2.9, 'dark'), solid([(-10.4, .1), (-8.2, .5), (-8.2, .85), (-10.4, .7)], .5, 'dark', .06, -1.45)  # selector
    # magazine
    c = curve([(1.9, -1.2), (2.2, -6.5), (3.3, -12.0), (5.2, -17.4)], 14)
    fr, bk = [], []
    for i, p in enumerate(c):
        d = Vector(c[min(i + 1, 13)]) - Vector(c[max(i - 1, 0)])
        n = Vector((-d.y, d.x)).normalized()
        fr.append((p[0] + n.x * 3.05, p[1] + n.y * 3.05)), bk.append((p[0] - n.x * 3.05, p[1] - n.y * 3.05))
    solid(fr + bk[::-1], 2.1, 'polymer', .16, part=1)
    for k in (4, 6, 8, 10):
        a, b = Vector(fr[k]), Vector(bk[k])
        d = (b - a) * .08
        n = Vector((-(b - a).y, (b - a).x)).normalized() * .28
        solid([tuple(a + d + n), tuple(b - d + n), tuple(b - d - n), tuple(a + d - n)], 2.45, 'polymer', .10, part=1)
    a, b = Vector(fr[-1]), Vector(bk[-1])
    d, n = (a - b).normalized() * .35, Vector((-(b - a).y, (b - a).x)).normalized()
    n = n if n.y < 0 else -n
    solid([tuple(a + d), tuple(b - d), tuple(b - d + n * .8), tuple(a + d + n * .8)], 2.6, 'grip', .14, part=1)


def vandal():  # after Valorant's Vandal. Points are pixels of a side view, muzzle left, .089 cm each
    p = lambda *q: [(51.0 - .089 * x, 8.1 - .089 * y) for x, y in q]
    side = lambda q, w, mat, bevel=.08, s=0, **k: solid(p(*q), w, mat, bevel, s, **k)
    F, B = lambda x: 51.0 - .089 * x, 2.6
    # muzzle, barrel, front sight on the gas tube
    lathe([(F(140), .82), (F(262), .82)], B, 'dark'), lathe([(F(192), .92), (F(147), .92)], B, 'dark')
    br = lathe([(F(140), 1.0), (F(136), 1.14), (F(66), 1.14), (F(62), .95), (F(33), .95), (F(31), .75), (F(20), .62)], B, 'black', n=40)
    cut(br, box(F(43), F(35), B - .55, B + .55, 6, 'dark', 0), lathe([(F(30), .42), (F(0), .42)], B, 'dark'))
    for x in (78, 91, 104): lathe([(F(x), 1.2), (F(x - 8), 1.2)], B, 'dark', n=40, bevel=.08)
    side([(146, 54), (163, 37), (184, 6), (202, 5), (202, 20), (194, 24), (194, 38), (186, 42), (190, 54)], 1.25, 'gun', .12)
    for s in (-1, 1): side([(182, 9), (201, 4), (202, -3), (196, -3), (184, 3)], .28, 'gun', .06, s * .62)
    post(F(193), 0, 7.4, 8.15, .14, 'steel', 12, 0)
    lathe([(F(194), .70), (F(275), .70)], 5.45, 'dark'), lathe([(F(207), .85), (F(195), .85)], 5.45, 'black')
    # top cover: one long bevelled shell from the handguard to the stock
    up = xsec([(-1.62, 3.35), (1.62, 3.35), (1.72, 4.7), (1.02, 6.43), (-1.02, 6.43), (-1.72, 4.7)], F(735), F(215), 'gun', .12)
    cut(up, side([(666, 19), (703, 40.5), (760, 40.5), (760, -40), (666, -40)], 9, 'gun', 0), side([(180, 80), (232, 56), (266, 18), (266, -40), (180, -40)], 9, 'gun', 0))
    cut(up, *[side([(270 + 32 * i, 30.5), (277 + 32 * i, 23), (293 + 32 * i, 23), (298 + 32 * i, 30.5)], 1.2, 'dark', 0, s * 1.55) for i in range(4) for s in (-1, 1)])
    cut(up, side([(462, 34.5), (584, 34.5), (584, 42), (462, 42)], .5, 'dark', 0, 1.72), side([(462, 34.5), (584, 34.5), (584, 42), (462, 42)], .5, 'dark', 0, -1.72))
    for s in (-1, 1): side([(464, 36), (582, 36), (582, 40.5), (464, 40.5)], .3, 'steel', .05, s * 1.55)
    rod((F(467), 4.7, 1.0), (F(467), 4.9, 3.0), .36, 'steel', part=2), lathe([(F(471), .42), (F(463), .42)], 4.9, 'dark', s=3.1, n=20, part=2)  # charging handle, moves
    side([(440, 49), (735, 49), (735, 76), (440, 76)], 2.9, 'dark', .06)                            # shadow gap below it
    # lower handguard
    hg = xsec([(-1.75, 3.55), (1.75, 3.55), (1.95, 2.3), (1.95, 1.3), (1.45, .2), (-1.45, .2), (-1.95, 1.3), (-1.95, 2.3)], F(462), F(224), 'grip', .16, seg=3)
    cut(hg, side([(200, 20), (240, 50), (224, 74), (232, 100), (200, 100)], 9, 'grip', 0))
    cut(hg, *[side([(x, 66), (x + 3.5, 66), (x + 15.5, 87), (x + 12, 87)], .5, 'dark', 0, s * 1.9) for x in range(256, 400, 15) for s in (-1, 1)])
    side([(222, 76), (232, 60), (246, 60), (244, 88), (240, 95), (230, 94)], 2.5, 'grip', .35, seg=3)
    side([(420, 62), (449, 56), (466, 56), (488, 102), (432, 89)], 3.75, 'gun', .15)
    # lower receiver and trigger guard, one piece
    lo = side([(456, 73), (735, 73), (724, 82), (708, 92), (697, 100), (689, 128), (661, 142), (640, 141), (616, 145), (598, 139), (571, 130), (560, 116), (480, 101)], 3.05, 'gun', .14)
    cut(lo, solid(p(*curve([(592, 122), (593, 109), (602, 103), (622, 102), (643, 103), (652, 113), (651, 128), (640, 137), (617, 139), (598, 132), (592, 122)], 40)[:-1]), 9, 'dark', 0))
    for s in (-1, 1): cut(lo, side([(586, 104), (600, 99), (690, 99), (672, 150), (560, 150), (566, 122)], 1.2, 'dark', 0, s * 1.75))
    side([(562, 116), (584, 132), (579, 138), (573, 156), (570, 156), (566, 134)], 1.0, 'dark', .10)                         # magazine catch
    solid(p(*curve([(624, 100), (631, 118), (623, 135)], 8), *curve([(627, 134), (637, 118), (640, 100)], 8)), .8, 'dark', .10)
    for s in (-1, 1):
        pin(F(630), -.42, .27, .3, 'steel', s * 1.55), pin(F(694), 3.3, .3, .5, 'steel', s * 1.62)
        pin(F(650), .45, .62, .22, 'orange', s * 1.52), pin(F(650), .45, .50, .34, 'dark', s * 1.54), side([(644, 83), (662, 85), (662, 89), (645, 89)], .3, 'black', .05, s * 1.68)
        side([(463, 72), (735, 72), (735, 75), (463, 75)], .15, 'gun', .03, s * 1.5)
    # grip
    side([(661, 128), (690, 92), (709, 88), (708, 112), (717, 130), (736, 156), (749, 184), (752, 200), (748, 205), (701, 231), (695, 228), (694, 223), (701, 214), (696, 188), (688, 174), (680, 168), (671, 168), (668, 164), (673, 159), (671, 150)], 2.5, 'grip', .5, seg=4)
    side([(709, 122), (729, 151), (744, 186), (747, 199), (738, 204), (731, 184), (716, 152), (704, 130)], 2.72, 'polymer', .2)
    side([(714, 219), (741, 204), (743.5, 208.5), (717, 223.5)], 2.62, 'orange', .05)
    # stock: bar on top, triangle below
    side([(728, 40.5), (996, 40.5), (1000, 44), (1000, 62), (978, 66), (960, 61), (828, 61), (810, 56), (728, 56)], 2.5, 'polymer', .35, seg=3)
    st = side([(728, 54), (1000, 54), (1000, 186), (914, 186), (906, 182), (880, 143), (868, 124), (852, 112), (730, 84)], 2.1, 'polymer', .3, seg=3)
    for s in (-1, 1):
        cut(st, side([(776, 60), (965, 60), (985, 74), (806, 74)], .7, 'dark', 0, s * 1.1))
        cut(st, side([(888, 96), (893, 92), (948, 92), (956, 98), (956, 172), (950, 172)], .5, 'dark', 0, s * 1.1))
        side([(900, 101), (906, 99), (952, 150), (949, 156)], .3, 'gun', .06, s * .9), side([(944, 101), (951, 94), (958, 101), (951, 110)], .4, 'dark', .06, s * .95)
        side([(971, 90), (976, 90), (976, 172), (971, 172)], .2, 'orange', .04, s * 1.02)
        pin(F(920), 1.7, .95, .3, 'dark', s * .85), pin(F(920), 1.7, .62, .5, 'steel', s * .95, bevel=.12)
    side([(990, 42), (1002, 44), (1006, 56), (1004, 120), (1000, 186), (988, 186)], 2.7, 'rubber', .3, seg=3)
    # rear sight, short rail
    side([(408, 3), (413, 4), (424, 12), (450, 11), (454, 5), (460, 2), (466, 5), (473, 14), (473, 20), (408, 20)], .95, 'gun', .08)
    for s in (-1, 1): side([(450, 14), (454, 5), (460, 1), (466, 5), (473, 16)], .35, 'gun', .06, s * .62)
    side([(478, 14), (562, 14), (562, 21), (478, 21)], 1.6, 'black', .06), side([(484, 11), (555, 8), (555, 13), (484, 14)], 1.95, 'gun', .08)
    # magazine
    fr, bk = p(*curve([(486, 96), (478, 132), (457, 169), (428, 203), (396, 231)], 14)), p(*curve([(561, 110), (553, 150), (533, 190), (497, 240), (441, 291)], 14))
    solid(fr + bk[::-1], 2.15, 'gun', .22, part=1)
    for i in range(1, 13):                                                                           # ribbed front edge
        a, b = Vector(fr[i]), Vector(bk[i])
        n, d = (Vector(fr[i + 1]) - Vector(fr[i - 1])).normalized() * .32, (b - a).normalized()
        solid([tuple(a - d * .10 - n), tuple(a + d * 1.5 - n), tuple(a + d * 1.5 + n), tuple(a - d * .10 + n)], 2.4, 'dark', .10, part=1)
    side([(391, 231), (398, 226), (447, 291), (440, 299)], 2.5, 'polymer', .14, part=1)
    c = [(396 + 9 * math.cos(a), 250 + 11 * math.sin(a)) for a in [i * math.pi / 8 for i in range(17)]]
    for a, b in zip(p(*c), p(*c[1:])): rod((*a, 0), (*b, 0), .2, 'orange', 10, 0, part=1)


def awp():
    B = 2.6
    lathe([(-14.5, 1.75), (-13.8, 1.9), (9.5, 1.9), (10.2, 1.6)], B, 'black', n=40)
    lathe([(10, 1.55), (18, 1.5), (30, 1.28), (57, 1.12)], B, 'black', n=40)
    for i in range(8):                                                                               # flutes read as dark lines
        a = i * math.pi / 4 + .2
        rod((21, B + 1.30 * math.cos(a), 1.30 * math.sin(a)), (54, B + 1.05 * math.cos(a), 1.05 * math.sin(a)), .20, 'dark', 8, 0)
    br = lathe([(56.5, 1.3), (57.2, 1.75), (64.0, 1.75), (64.5, 1.5)], B, 'black', n=40)
    cut(br, *[box(f, f + .9, B - .9, B + .9, 6, 'dark', 0) for f in (58.4, 60.2, 62.0)])
    lathe([(64.4, .6), (64.6, .6)], B, 'rubber')
    st = solid([(33, 2.0), (33.6, .8), (33, -.2), (30, -.7), (12, -1.5), (8.6, -2.6), (-1.6, -2.9), (-3.4, -2.2), (-7.2, -2.4), (-8.4, -3.4), (-9.6, -7.4), (-11.0, -13.4), (-11.8, -14.0), (-15.6, -13.6), (-16.4, -12.6), (-15.6, -9.2),
                (-17.8, -8.2), (-22, -6.4), (-26, -6.0), (-33.6, -9.2), (-35.4, -9.0), (-36, -8.0), (-36, 3.0), (-35.2, 3.8), (-22.5, 3.9), (-20.0, 3.4), (-17.0, 1.5), (-14.6, 1.3), (-14, 2.0)], 4.3, 'green', .75, seg=4)
    cut(st, solid([(-13.0, -1.2), (-15.0, -.4), (-18.6, -.3), (-20.8, -1.4), (-21.6, -3.2), (-20.6, -4.6), (-17.6, -6.2), (-15.2, -6.9), (-14.4, -5.0)], 9, 'dark', 0))
    cut(st, *[solid(cap(f, f + 3.0, .4, .35), 1.2, 'dark', 0, s * 2.35) for f in (15, 20.5, 26) for s in (-1, 1)])
    for s in (-1, 1): solid([(9, 1.2), (-12.5, 1.2), (-12.5, .2), (8.4, .2)], .3, 'dark', .08, s * 2.1)
    solid([(-22.6, 3.6), (-23.4, 4.9), (-33.8, 4.9), (-34.6, 3.6)], 3.3, 'green', .6, seg=3)          # cheek piece
    for f in (-25.5, -31.5): pin(f, 1.5, .55, 4.5, 'dark')
    box(-38.0, -35.8, -8.6, 3.4, 3.9, 'rubber', .45, seg=3)
    solid([(-3.2, -2.4), (-3.3, -4.6), (-4.4, -5.6), (-8.0, -5.8), (-8.9, -5.0), (-8.9, -4.4), (-8.3, -4.4), (-7.8, -5.1), (-4.8, -4.9), (-4.0, -4.2), (-3.9, -2.4)], 1.4, 'dark', .10)
    solid(curve([(-5.4, -2.0), (-5.7, -3.2), (-5.1, -4.5)], 7) + curve([(-5.7, -4.6), (-6.6, -3.2), (-6.4, -2.0)], 7), .8, 'steel', .08)
    # bolt: shroud, handle, knob
    lathe([(-19.0, 0), (-18.8, .9), (-17.2, 1.35), (-14.4, 1.45)], B, 'steel', part=2), lathe([(-14.5, 1.0), (-3.0, 1.0)], B, 'steel', part=2)   # turns and slides
    rod((-12.4, 2.4, 1.6), (-13.0, .7, 3.9), .42, 'steel', part=2), lathe([(-14.2, .0), (-14.05, .7), (-13.4, 1.02), (-12.6, 1.02), (-12.0, .7), (-11.85, 0)], .2, 'dark', s=4.4, n=24, bevel=0, part=2)
    box(-3.8, 4.6, 2.3, 4.0, 1.0, 'steel', .10, 1.55)
    # scope on its mount
    S = 7.9
    box(-9.6, 9.0, 4.3, 5.1, 2.2, 'black', .10)
    for f in (-7.6, 5.4):
        box(f, f + 2.4, 4.9, S - .3, 2.2, 'black', .12), lathe([(f, 1.85), (f + 2.4, 1.85)], S, 'black', bevel=.10)
        for s in (-1, 1): rod((f + 1.2, S - .1, s * 1.7), (f + 1.2, S - .1, s * 2.25), .32, 'steel', 12)
    lathe([(-19.4, 1.95), (-19.2, 2.1), (-14.2, 2.1), (-13.4, 1.9), (-11.4, 1.5), (11.8, 1.5), (16.2, 2.75), (17.0, 2.9), (25.6, 2.9), (25.8, 2.7)], S, 'black', n=44, bevel=.06)
    for f in (-18.6, -17.8, -17.0, -16.2): lathe([(f, 2.18), (f + .4, 2.18)], S, 'rubber', n=44, bevel=.03)
    lathe([(-2.9, 2.0), (2.1, 2.0)], S, 'black', n=40, bevel=.20)
    post(-.4, 0, S + 1.6, S + 2.6, 1.05, 'black'), post(-.4, 0, S + 2.6, S + 3.7, 1.25, 'dark', bevel=.10)
    rod((-.4, S, 1.8), (-.4, S, 3.6), 1.15, 'dark', 24, .10), rod((-.4, S, -1.8), (-.4, S, -3.2), 1.0, 'dark', 24, .10)
    lathe([(25.4, 2.45), (25.75, 2.45)], S, 'glass', n=40), lathe([(-19.45, 1.75), (-19.0, 1.75)], S, 'glass', n=40)
    # folded bipod
    box(27.5, 30.5, -2.3, -.5, 2.6, 'dark', .15)
    for s in (-1, 1): rod((29, -1.6, s * 1.7), (47, -.9, s * 1.95), .52, 'dark'), rod((41, -1.15, s * 1.87), (48.5, -.85, s * 1.97), .68, 'black'), rod((48.5, -.85, s * 1.97), (50.2, -.8, s * 1.99), .8, 'rubber')
    # magazine
    solid([(-1.2, -1.6), (7.0, -1.4), (7.2, -7.6), (-1.0, -8.0)], 2.5, 'black', .16, part=1)
    solid([(-1.4, -7.8), (7.5, -7.4), (7.5, -8.2), (-1.4, -8.6)], 2.8, 'dark', .12, part=1)
    for u in (-4.0, -5.4): box(-.2, 6.3, u - .2, u + .2, 2.65, 'dark', .06, part=1)


def pistol():
    sl = xsec([(-1.3, 1.45), (1.3, 1.45), (1.3, 3.7), (.95, 4.35), (-.95, 4.35), (-1.3, 3.7)], -6.8, 15.4, 'black', .10, part=3)                       # the slide moves: part 3
    cut(sl, *[solid([(f, 1.2), (f + .32, 1.2), (f + .72, 4.9), (f + .40, 4.9)], .5, 'dark', 0, s * 1.42) for f in (-6.0, -5.3, -4.6, -3.9, -3.2, 11.4, 12.1, 12.8, 13.5) for s in (-1, 1)])
    cut(sl, solid([(1.0, 3.0), (6.6, 3.0), (6.6, 5), (1.0, 5)], 2.0, 'dark', 0, .75))
    cut(sl, lathe([(14, .82), (17, .82)], B := 2.75, 'dark'))
    xsec([(-.85, 2.0), (1.12, 2.0), (1.12, 3.6), (.8, 4.15), (-.6, 4.15), (-.85, 3.6)], .9, 6.7, 'steel', .06)  # barrel hood in the port
    ba = lathe([(6, .72), (15.7, .72)], B, 'steel')
    cut(ba, lathe([(14.6, .48), (17, .48)], B, 'dark')), lathe([(14.5, .47), (14.7, .47)], B, 'rubber')
    solid([(13.6, 4.3), (14.7, 4.3), (14.5, 4.95), (13.8, 4.95)], .45, 'dark', .04, part=3), pin(13.72, 4.66, .13, .1, 'white', n=12, bevel=0, part=3)
    rs = solid([(-6.4, 4.3), (-4.9, 4.3), (-5.2, 5.05), (-6.4, 5.05)], 2.0, 'dark', .06, part=3)
    cut(rs, box(-8, -3, 4.62, 6, .5, 'dark', 0))
    for s in (-.62, .62): rod((-6.45, 4.72, s), (-6.38, 4.72, s), .14, 'white', 12, 0, part=3)
    fr = solid([(14.6, 1.45), (14.6, .35), (14.2, -.05), (7.6, -.35), (7.0, -.9), (6.9, -3.4), (6.0, -4.4), (1.6, -4.6), (.3, -4.2), (-.4, -4.6), (-2.6, -11.6), (-3.0, -12.2), (-7.4, -11.8), (-7.6, -11.1), (-6.1, -5.0), (-5.6, -2.6), (-6.3, -.6), (-8.2, .6), (-8.3, 1.1), (-7.0, 1.45)], 2.35, 'polymer', .35, seg=3)
    cut(fr, solid([(6.1, -1.0), (5.9, -3.2), (5.4, -3.7), (1.8, -3.9), (.6, -3.3), (.3, -1.6), (1.0, -.8)], 6, 'dark', 0))
    cut(fr, *[box(f, f + .55, -1.2, .35, 6, 'dark', 0) for f in (9.0, 11.2)])
    for s in (-1, 1):
        solid([(-.9, -4.4), (-3.2, -11.2), (-6.9, -10.8), (-5.3, -4.6), (-4.6, -2.8), (-2.0, -2.9)], .3, 'grip', .12, s * 1.16)
        solid([(-6.6, 1.0), (8.6, 1.0), (8.6, 1.45), (-6.6, 1.45)], .22, 'polymer', .05, s * 1.24)
    solid(curve([(3.7, -.6), (3.3, -1.9), (3.9, -3.2)], 8) + curve([(3.2, -3.3), (2.2, -1.9), (2.4, -.6)], 8), .85, 'black', .10)
    solid([(1.0, .15), (4.6, .3), (4.6, .75), (1.0, .7)], .35, 'dark', .06, -1.4), pin(6.3, .55, .22, 2.8, 'dark'), pin(-3.2, -.2, .2, 2.8, 'dark'), pin(.2, -2.3, .42, 2.95, 'dark')
    lathe([(8, .38), (15.2, .38)], 1.75, 'steel', n=20)
    si = lathe([(15.5, .95), (15.7, 1.35), (16.1, 1.5), (28.6, 1.5), (29.0, 1.3)], B, 'black', n=40, part=2)       # silencer
    cut(si, lathe([(28, .55), (30, .55)], B, 'dark'), *[pin(f, B + 1.5, .22, 4, 'dark', n=12) for f in (17.4, 18.4)]), lathe([(28.2, .5), (28.4, .5)], B, 'rubber', part=2)
    # magazine: slides out along the grip
    solid([(-.9, -1.2), (-4.4, -1.0), (-6.8, -11.4), (-3.4, -11.8)], 1.9, 'steel', .10, part=1)
    solid([(-2.6, -11.7), (-7.4, -11.3), (-7.7, -12.2), (-7.3, -12.6), (-3.0, -13.0), (-2.5, -12.6)], 2.7, 'polymer', .20, part=1, seg=3)


def ak():  # "High poly AK-47" (CC0, OpenGameArt): its shape, our surfaces
    bpy.ops.object.select_all(action='DESELECT')
    b = open(HERE + '/ak47_src.glb', 'rb').read()
    n = struct.unpack('<I', b[12:16])[0]
    g, data = json.loads(b[20:20 + n]), b[28 + n:]

    def acc(i):
        a = g['accessors'][i]; v = g['bufferViews'][a['bufferView']]
        t = {5126: 'f4', 5125: 'u4', 5123: 'u2'}[a['componentType']]; c = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3}[a['type']]
        return np.frombuffer(data, '<' + t, a['count'] * c, v.get('byteOffset', 0) + a.get('byteOffset', 0)).reshape(-1, c)
    for nd in g['nodes']:
        p = g['meshes'][nd['mesh']]['primitives'][0]
        x, idx = acc(p['attributes']['POSITION']), acc(p['indices']).reshape(-1, 3)
        x = x + np.array([0, .03, .07])
        bm = bmesh.new()
        vs = [bm.verts.new((q[0], -q[2], q[1])) for q in x.tolist()]
        for t in idx.tolist():
            try: bm.faces.new([vs[i] for i in t])
            except ValueError: pass
        bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5)
        if nd['name'] == 'metal':                                                                    # the bolt carrier with its handle moves: part 2
            seed = min(bm.verts, key=lambda v: (v.co - Vector((4.2 * K, 0, 0))).length if v.co.x > 3.5 * K else 9)
            c, todo = {seed}, [seed]
            while todo:
                for e in todo.pop().link_edges:
                    for v in e.verts:
                        if v not in c: c.add(v), todo.append(v)
            b2 = bmesh.new()
            m = {v: b2.verts.new(v.co) for v in c}
            for q in {q for v in c for q in v.link_faces}: b2.faces.new([m[v] for v in q.verts])
            bmesh.ops.delete(bm, geom=list(c), context='VERTS')
            add(b2, 'steel', 2)['angle'] = 32
        o = add(bm, {'wood': 'wood', 'metal': 'black', 'mag': 'dark'}[nd['name']], int(nd['name'] == 'mag'))
        o['angle'] = 32


def karambit():  # finger ring at the origin, handle back along -f, the claw curls up
    ring = lambda r, n=40: [(r * math.cos(i * 2 * math.pi / n), r * math.sin(i * 2 * math.pi / n)) for i in range(n)]
    A = 9.2
    mid = lambda a: .016 * (a - 5.0) ** 2 - .4
    top = [(-a, mid(a) + 1.22 + .16 * math.cos((a - 2.6) * 2 * math.pi / 2.75)) for a in [2.0 + .3 * i for i in range(25)]]   # finger side, scalloped
    bot = [(-a, mid(a) - 1.30) for a in [2.0 + .4 * i for i in range(19)]]
    solid(top + bot[::-1], .42, 'blade', .06)
    r = solid(ring(2.0), .62, 'blade', .14)
    cut(r, solid(ring(1.28), 3, 'dark', 0))
    solid([(-1.7, .7), (-3.0, 1.0), (-3.0, -1.2), (-1.7, -.9)], .5, 'blade', .06)
    k = lambda P, d: [(f, u + d) for f, u in P]
    sc = [p for p in k(top, -.14) if -A + .4 < p[0] < -2.7] + [p for p in k(bot, .14) if -A + .4 < p[0] < -2.7][::-1]
    for s in (-1, 1):
        o = solid(sc, .56, 'g10', .20, s * .46, seg=3)
        cut(o, *[solid([(f, u0 - .9), (f + .16, u0 - .9), (f + .86, u0 + .9), (f + .70, u0 + .9)], .2, 'dark', 0, s * .74) for f, u0 in [(-A + 1 + i * .95, mid(A - 1.4 - i * .95)) for i in range(6)]])
        for a in (3.6, A - 1.4): pin(-a, mid(a), .30, .14, 'brass', s * .74, 20, .03), pin(-a, mid(a), .13, .17, 'dark', s * .74, 6, 0)
    solid([(-A + .5, mid(A) + 1.40), (-A - .5, mid(A) + 1.55), (-A - .5, mid(A) - 1.45), (-A + .5, mid(A) - 1.45)], 1.1, 'steel', .12)
    rows, C, R0 = [], (-A, mid(A) + 7.2), 7.2                                                         # claw: an arc from the handle round to the tip
    for i in range(29):
        k_ = i / 28
        a = math.radians(-2 + 84 * k_)
        hw = 1.62 * (1 - k_ ** 2.4) * (1 + .10 * math.sin(k_ * math.pi))
        d = (-math.sin(a), -math.cos(a))
        rr = R0 - .35 * k_
        so, ed = rr + hw * .95, rr - hw * 1.05
        rows.append((C[0] + d[0] * so, C[1] + d[1] * so, C[0] + d[0] * ed, C[1] + d[1] * ed, .50))
    b = blade(rows, .42)
    cut(b, *[pin(C[0] - math.sin(math.radians(a)) * (R0 + .55), C[1] - math.cos(math.radians(a)) * (R0 + .55), .24, 2, 'dark') for a in (10, 18, 26)])


def butterfly():  # part 0: a handle on its pin at the origin, channel open upward; part 1: blade; part 2: latch
    out = curve([(.55, .42), (-1.5, .52), (-5.5, .50), (-9.5, .55), (-11.6, .66)], 14) + curve([(-11.9, .40), (-11.9, -.45)], 3) + curve([(-11.6, -.70), (-9.5, -.55), (-5.5, -.50), (-1.5, -.52), (.55, -.42)], 14) + [(.75, 0)]
    h = solid(out, 1.12, 'blade', .10)
    cut(h, box(-11.0, 2, -.22, 3, .46, 'dark', 0))
    cut(h, *[solid(cap(f - .75, f + .55, .02, .27), 4, 'dark', 0) for f in (-2.4, -4.6, -6.8, -9.0)])
    pin(0, 0, .30, 1.24, 'steel'), pin(0, 0, .13, 1.27, 'dark', n=6, bevel=0), pin(-11.3, 0, .26, 1.22, 'brass')
    # blade, pins at u +.55 and -.55
    solid([(-.75, .9), (-.95, .5), (-.95, -.5), (-.75, -.9), (.6, -1.05), (1.4, -1.0), (1.4, 1.0), (.6, 1.05)], .40, 'steel', .06, part=1)
    top, bot = curve([(1.2, 1.02), (5, 1.05), (8.2, 1.0), (10.2, .62), (12.4, -.15)], 26), curve([(1.2, -1.02), (5, -1.08), (8.6, -1.05), (10.8, -.80), (12.4, -.15)], 26)
    b = blade([(*t, *e, .46) for t, e in zip(top, bot)], .38, 1)
    cut(b, *[solid(cap(2.6, 7.4, .42, .14), .2, 'dark', 0, s * .22) for s in (-1, 1)])
    for u in (.55, -.55): pin(0, u, .22, .5, 'dark', part=1)
    solid([(.3, .16), (-1.7, .13), (-1.95, .30), (-2.15, .1), (-2.0, -.16), (.3, -.16)], .34, 'steel', .05, part=2)


def bayonet():
    top = curve([(.6, 1.45), (7, 1.48), (11.8, 1.40), (13.4, .92), (15.4, .42), (17.8, -.22)], 34)
    bot = curve([(.6, -1.45), (7, -1.5), (12.2, -1.46), (14.8, -1.25), (16.6, -.85), (17.8, -.22)], 34)
    b = blade([(*t, *e, .55) for t, e in zip(top, bot)], .52)
    cut(b, *[solid(cap(2.0, 10.6, .55, .30), .3, 'dark', 0, s * .33) for s in (-1, 1)])
    cut(b, *[solid([(f, 1.9), (f + .34, 1.05), (f + .5, 1.9)], 2, 'dark', 0) for f in [2.2 + .62 * i for i in range(11)]])
    cut(b, solid(cap(13.0, 13.9, -.25, .30), 2, 'dark', 0))
    solid([(-.1, -2.3), (.35, -2.6), (.75, -2.2), (.75, 2.2), (.75, 4.3), (-.1, 4.3)], 2.0, 'black', .14)
    r = lathe([(-.1, 1.5), (.75, 1.5)], 3.9, 'black')
    cut(r, lathe([(-2, 1.05), (2, 1.05)], 3.9, 'dark'))
    rows = []
    for i in range(61):
        k = i / 60
        f = -.1 - 10.4 * k
        g = .10 * (1 if (i % 4) in (0, 1) else 0) if 4 < i < 56 else .08
        w = 1.38 + .16 * math.sin(k * math.pi) - .10 * math.sin(k * 2 * math.pi)
        rows.append((f, 0, w + g, w * .82 + g))
    loft(rows, 'olive', e=2.6)
    lathe([(-10.3, 1.52), (-10.6, 1.62), (-11.6, 1.62), (-11.9, 1.45)], 0, 'black', flat=.85), box(-12.2, -11.7, -.9, .9, 1.4, 'dark', .12), pin(-11.1, .7, .28, 2.9, 'steel')


def dagger():  # double edged
    n = 30
    bm = bmesh.new()
    R = []
    for i in range(n):
        k = i / (n - 1)
        f = .5 + 17.6 * k
        w = (1.22 - .22 * math.sin(k * math.pi) + .10 * k) * (1 - max(0, (k - .55) / .45) ** 1.9)
        t = .34 * (1 - .75 * k)
        if i == n - 1: R.append([bm.verts.new(V(f, 0, 0))]); continue
        R.append([bm.verts.new(V(f, u, s)) for u, s in ((w, 0), (w * .45, t * .80), (0, t), (-w * .45, t * .80), (-w, 0), (-w * .45, -t * .80), (0, -t), (w * .45, -t * .80))])
    for a, b in zip(R, R[1:]):
        for i in range(8):
            fc = bm.faces.new(list(dict.fromkeys([a[i], a[(i + 1) % 8], b[(i + 1) % 8 % len(b)], b[i % len(b)]])))
            fc.material_index = int(i in (0, 3, 4, 7))
        for i in range(8): bm.edges.get((a[i], b[i % len(b)])).smooth = False
    bm.faces.new(R[0])
    b = add(bm, ('blade', 'edge'), 0)
    cut(b, *[solid(cap(1.0, 7.0, 0, .16), .3, 'dark', 0, s * .42) for s in (-1, 1)])
    # guard with quillons bent toward the blade
    q = curve([(-.35, 0), (-.30, 1.8), (.25, 3.3), (1.15, 4.1)], 10)
    o = [(f + .85 - .35 * abs(u) / 4.1, u) for f, u in q]
    solid([(f, -u) for f, u in q[::-1]] + q[1:] + o[::-1] + [(f, -u) for f, u in o[1:]], 1.15, 'brass', .16, seg=3)
    for s in (-1, 1): lathe([(.35, 0), (.45, .34), (.9, .50), (1.4, .50), (1.85, .34), (1.95, 0)], s * 4.15, 'brass', n=20, bevel=0)
    rows = []
    for i in range(97):                                                                              # wire wrap
        k = i / 96
        rows.append((-.35 - 9.3 * k, 0, 1.02 + .24 * math.sin(k * math.pi) - .10 * k + .055 * math.sin(i * math.pi / 2), 0))
    loft([(f, u, h, h * .84) for f, u, h, _ in rows], 'g10', e=2.1)
    for f in (-.5, -5.0, -9.6): lathe([(f - .28, 1.22), (f, 1.36), (f + .28, 1.22)], 0, 'brass', n=32, flat=.88, bevel=.03)
    lathe([(-9.7, .9), (-10.0, 1.1), (-10.7, 1.5), (-11.4, 1.5), (-12.1, 1.05), (-12.3, .5), (-12.6, .42), (-12.8, 0)], 0, 'brass', n=10, bevel=.06)


def kukri():
    top = curve([(.4, 1.05), (3.2, 1.35), (6.6, 1.15), (10.2, .15), (14.2, -1.35), (18.0, -3.1), (21.4, -5.3)], 40)
    bot = curve([(.4, -1.0), (2.4, -1.15), (5.6, -1.35), (9.2, -2.75), (13.0, -4.9), (17.0, -6.4), (21.4, -5.3)], 40)
    b = blade([(*t, *e, .58) for t, e in zip(top, bot)], .62)
    P = curve([(2.0, .72), (6.4, .62), (10.0, -.35), (13.6, -1.65)], 14)
    ou = [(f + .05, u - .30) for f, u in P]
    cut(b, *[solid(P + ou[::-1], .24, 'dark', 0, s * .36) for s in (-1, 1)])
    cut(b, solid([(1.7, -1.6), (2.1, -.72), (2.5, -1.6)], 2, 'dark', 0))                               # cho notch
    lathe([(-.7, 1.35), (-.5, 1.5), (.35, 1.42), (.6, 1.2)], 0, 'brass', flat=.72)
    rows = [(-.6, 0, 1.36, 1.0), (-2, -.02, 1.30, 1.0), (-3.4, -.05, 1.42, 1.12), (-5.0, -.1, 1.52, 1.2), (-6.6, -.1, 1.40, 1.12), (-8.4, 0, 1.36, 1.08), (-10.0, .02, 1.7, 1.2), (-11.2, .0, 2.05, 1.32), (-11.7, 0, 1.95, 1.2)]
    pr = curve([(a, b_, c) for a, b_, c, d in rows], 40)
    ws = curve([(a, d) for a, b_, c, d in rows], 40)
    loft([(a, b_, c, d) for (a, b_, c), (_, d) in zip(pr, ws)], 'walnut', e=2.4)
    for f, hu, hs in ((-3.4, 1.48, 1.18), (-6.7, 1.46, 1.17)): loft([(f - .16, -.07, hu, hs), (f + .16, -.07, hu, hs)], 'steel', e=2.4, bevel=.04)
    lathe([(-11.65, 1.7), (-11.9, 1.55), (-11.95, 0)], 0, 'brass', flat=.66, bevel=0), pin(-9.6, 0, .24, 2.5, 'brass')


def hush():  # silenced rifle, own design: a wedge body that runs straight into a square silencer
    up = solid([(-14.6, 1.0), (10.5, .6), (13.5, 1.6), (13.5, 3.9), (9.0, 5.0), (-9.0, 5.0), (-14.6, 3.6)], 3.0, 'gun', .22, seg=3)
    cut(up, solid([(-3.6, 2.0), (3.4, 2.0), (2.6, 3.6), (-4.4, 3.6)], 1.2, 'dark', 0, 1.6), *[solid([(f, 3.9), (f + .7, 3.9), (f + 1.5, 5.4), (f + .8, 5.4)], 6, 'dark', 0) for f in (-13.0, -11.6)])
    solid([(-3.3, 2.1), (3.1, 2.1), (2.4, 3.4), (-4.0, 3.4)], .3, 'steel', .05, 1.0)
    solid([(-14.8, 1.2), (8.6, .8), (7.2, -1.6), (6.6, -4.6), (-1.8, -4.2), (-2.4, -1.4), (-7.6, -1.5), (-8.6, -2.8), (-12.6, -2.8), (-15.4, -.4)], 2.6, 'polymer', .25, seg=3)
    solid([(-1.9, -3.4), (-2.0, -4.2), (-7.6, -5.0), (-9.4, -4.2), (-9.0, -3.2), (-7.4, -4.2), (-2.7, -3.4)], 1.2, 'polymer', .12)                                                    # guard, slanted
    solid(curve([(-4.9, -1.4), (-5.0, -2.5), (-4.4, -3.5)], 7) + curve([(-5.0, -3.6), (-5.9, -2.4), (-5.9, -1.4)], 7), .8, 'orange', .08)
    solid([(-7.7, -2.2), (-12.7, -2.2), (-13.6, -4.4), (-15.6, -11.8), (-15.2, -13.0), (-11.4, -13.4), (-10.6, -12.6), (-10.0, -8.6), (-9.6, -6.4), (-8.8, -4.6)], 2.3, 'grip', .55, seg=3)
    # skeleton stock: two struts and a pad
    solid([(-14.2, 3.4), (-14.2, 1.0), (-31.6, 1.8), (-31.6, 4.3), (-26, 4.4)], 2.4, 'gun', .3, seg=3)
    solid([(-14.6, .4), (-14.9, -1.4), (-29.0, -7.6), (-31.8, -7.8), (-31.8, -5.4)], 1.9, 'polymer', .3, seg=3)
    box(-33.2, -31.2, -8.4, 4.5, 3.0, 'rubber', .4, seg=3)
    solid([(-19.5, 4.3), (-20.5, 5.3), (-29.0, 5.3), (-30.0, 4.3)], 2.7, 'polymer', .35, seg=3)
    # shroud: six sided, long slanted vents
    hg = xsec([(-1.2, -.1), (1.2, -.1), (2.2, 1.6), (1.7, 4.2), (.8, 4.8), (-.8, 4.8), (-1.7, 4.2), (-2.2, 1.6)], 9.5, 33.5, 'polymer', .2)
    cut(hg, *[solid([(f, 1.4), (f + 2.0, 1.4), (f + 4.2, 3.6), (f + 2.2, 3.6)], 8, 'dark', 0) for f in (12.0, 16.6, 21.2, 25.8)])
    cut(hg, xsec([(-1.3, 1.0), (1.3, 1.0), (1.3, 4.0), (-1.3, 4.0)], 8, 35, 'dark', 0)), lathe([(9, 1.0), (34.5, 1.0)], 2.6, 'dark')
    # the silencer: square with cut corners, two bands
    si = xsec([(-1.1, .8), (1.1, .8), (1.75, 1.5), (1.75, 3.7), (1.1, 4.4), (-1.1, 4.4), (-1.75, 3.7), (-1.75, 1.5)], 33.2, 56.0, 'black', .16)
    cut(si, *[solid([(f, 2.35), (f + 5.4, 2.35), (f + 5.4, 2.85), (f, 2.85)], .5, 'dark', 0, s * 1.75) for f in (37.0, 44.0) for s in (-1, 1)], lathe([(54, .55), (58, .55)], 2.6, 'dark'))
    for f in (34.4, 53.0): xsec([(-1.15, .65), (1.15, .65), (1.9, 1.45), (1.9, 3.75), (1.15, 4.55), (-1.15, 4.55), (-1.9, 3.75), (-1.9, 1.45)], f, f + .8, 'dark', .08)
    lathe([(54.2, .5), (54.4, .5)], 2.6, 'rubber')
    # sight: slanted hood over a low base. The dot sits at f -1.7, u 8.2
    box(-7.0, 1.6, 4.9, 5.9, 2.0, 'dark', .12)
    ho = solid([(-5.4, 5.8), (1.4, 5.8), (.4, 10.0), (-3.4, 10.0)], 3.9, 'gun', .22, seg=3)
    cut(ho, box(-9, 4, 6.6, 9.55, 2.95, 'dark', 0))
    solid([(24.6, 4.7), (27.6, 4.7), (26.6, 5.9), (25.6, 5.9)], .6, 'dark', .1)
    for f, u in ((6.2, .1), (-12.4, .3), (-6.8, -.3)): pin(f, u, .3, 2.8, 'dark')
    solid([(-10.8, .1), (-8.4, .5), (-8.6, .95), (-10.8, .75)], .5, 'orange', .06, -1.5)
    # magazine: straight, leaning forward, ribs across
    solid([(5.9, -1.2), (-.9, -1.2), (2.2, -16.6), (8.6, -15.6)], 2.0, 'polymer', .2, part=1)
    for k in (.42, .56, .70): solid([(-.6 + 3.0 * k, -1.2 - 15.4 * k), (5.6 + 3.0 * k, -1.2 - 14.6 * k), (5.45 + 3.0 * k, -1.95 - 14.6 * k), (-.45 + 3.0 * k, -1.95 - 15.4 * k)], 2.35, 'polymer', .1, part=1)
    solid([(1.7, -16.2), (9.0, -15.1), (8.9, -16.4), (1.6, -17.5)], 2.5, 'orange', .18, part=1)


def moth():  # silenced pistol, own design: slide and silencer are one slab, slanted ends
    sl = solid([(-7.2, 1.45), (15.2, 1.45), (15.9, 4.1), (14.6, 4.45), (-5.6, 4.45), (-7.0, 3.6)], 2.7, 'gun', .22, part=3, seg=3)
    cut(sl, *[solid([(f, 1.9), (f + .4, 1.9), (f + 1.3, 4.9), (f + .9, 4.9)], .5, 'dark', 0, s * 1.4) for f in (-6.2, -5.2, -4.2, -3.2) for s in (-1, 1)])
    cut(sl, solid([(1.4, 3.1), (6.2, 3.1), (6.8, 5.2), (2.0, 5.2)], 2.0, 'dark', 0, .8), lathe([(13.5, .85), (18, .85)], B := 2.6, 'dark'))
    solid([(1.5, 2.4), (6.1, 2.4), (6.6, 4.2), (2.0, 4.2)], 1.8, 'steel', .1), lathe([(5, .7), (15.8, .7)], B, 'steel')
    solid([(-6.6, 4.3), (-4.9, 4.3), (-5.4, 5.0), (-6.4, 5.0)], 2.0, 'dark', .08, part=3), solid([(13.2, 4.3), (14.6, 4.3), (14.2, 5.0), (13.6, 5.0)], .5, 'orange', .05, part=3)
    fr = solid([(15.0, 1.45), (14.4, .1), (7.8, -.2), (7.6, -3.6), (6.6, -4.6), (1.2, -4.6), (-.4, -4.9), (-2.4, -11.4), (-3.0, -12.3), (-7.5, -11.8), (-7.6, -10.8), (-6.0, -5.0), (-5.7, -2.6), (-6.6, -.4), (-8.2, .7), (-8.2, 1.2), (-7.0, 1.45)], 2.4, 'polymer', .32, seg=3)
    cut(fr, solid([(6.6, -1.0), (6.5, -3.0), (5.8, -3.7), (1.6, -3.7), (.4, -1.8), (.9, -.8)], 6, 'dark', 0))
    for s in (-1, 1): solid([(-1.0, -4.2), (-3.0, -11.0), (-6.8, -10.7), (-5.3, -4.8), (-4.4, -2.6)], .3, 'grip', .12, s * 1.18), solid([(7.8, .3), (13.6, .5), (14.0, 1.1), (7.8, 1.1)], .25, 'dark', .06, s * 1.2)
    solid(curve([(3.8, -.6), (3.5, -1.9), (4.0, -3.1)], 8) + curve([(3.3, -3.2), (2.4, -1.9), (2.5, -.6)], 8), .85, 'orange', .1)
    pin(6.6, .5, .22, 2.8, 'dark'), pin(-3.4, -.1, .22, 2.8, 'dark'), lathe([(8, .38), (14.8, .38)], 1.6, 'steel', n=20)
    si = xsec([(-.95, 1.0), (.95, 1.0), (1.4, 1.5), (1.4, 3.8), (.95, 4.35), (-.95, 4.35), (-1.4, 3.8), (-1.4, 1.5)], 16.0, 29.0, 'black', .14, part=2)
    cut(si, *[solid([(f, .8), (f + .5, .8), (f + 1.4, 4.6), (f + .9, 4.6)], .4, 'dark', 0, s * 1.42) for f in (18.0, 19.4, 24.6, 26.0) for s in (-1, 1)], lathe([(27.5, .55), (30, .55)], B, 'dark')), lathe([(27.8, .5), (28.0, .5)], B, 'rubber', part=2)
    solid([(-.9, -1.2), (-4.4, -1.0), (-6.8, -11.4), (-3.4, -11.8)], 1.9, 'steel', .10, part=1)
    solid([(-2.5, -11.6), (-7.4, -11.2), (-8.0, -12.4), (-7.4, -12.9), (-2.8, -13.2), (-2.2, -12.4)], 2.7, 'orange', .22, part=1, seg=3)


def heron():  # bolt sniper, own design: a metal chassis with an open stock, a long slim shroud and a square hooded scope
    B = 2.6
    xsec([(-1.5, .9), (1.5, .9), (1.95, 1.7), (1.95, 3.6), (1.2, 4.5), (-1.2, 4.5), (-1.95, 3.6), (-1.95, 1.7)], -14.5, 11.5, 'gun', .16)
    lathe([(11, 1.4), (62, 1.02)], B, 'black', n=32)
    sh_ = xsec([(-1.2, .3), (1.2, .3), (2.0, 1.6), (2.0, 3.4), (1.2, 4.4), (-1.2, 4.4), (-2.0, 3.4), (-2.0, 1.6)], 11, 38, 'polymer', .2)
    cut(sh_, xsec([(-1.6, 1.4), (1.6, 1.4), (1.6, 3.8), (-1.6, 3.8)], 10, 39, 'dark', 0), *[solid([(f, 1.7), (f + 4.2, 1.7), (f + 5.4, 3.5), (f + 1.2, 3.5)], 8, 'dark', 0) for f in (14, 21, 28)])
    br = solid([(61, 1.4), (69, .9), (70, 1.6), (70, 3.6), (69, 4.3), (61, 3.8)], 2.6, 'black', .2)                                                                                       # brake: a wedge with slanted ports
    cut(br, *[solid([(f, 0), (f + .8, 0), (f + 2.0, 5), (f + 1.2, 5)], 1.0, 'dark', 0, s * 1.3) for f in (62.4, 64.6, 66.8) for s in (-1, 1)]), lathe([(69.8, .6), (70.1, .6)], B, 'rubber')
    # chassis and open stock
    solid([(34, .5), (32, -.9), (10, -1.6), (8.4, -3.0), (-2.4, -3.0), (-3.6, -2.2), (-9.0, -2.2), (-14.8, -1.0), (-14.8, 1.4), (34, 1.4)], 3.0, 'polymer', .35, seg=3)
    solid([(-8.0, -1.8), (-13.0, -1.8), (-14.6, -6.0), (-16.0, -12.6), (-15.4, -13.6), (-11.4, -13.8), (-10.6, -13.0), (-9.8, -8.6), (-9.0, -5.0)], 2.5, 'grip', .55, seg=3)
    solid([(-14.6, 1.0), (-14.6, -1.8), (-34.4, -1.0), (-34.4, 1.3)], 2.6, 'gun', .35, seg=3), solid([(-26.4, .8), (-27.4, 4.6), (-33.4, 4.6), (-34.4, .8)], 2.9, 'polymer', .5, seg=3)
    solid([(-28.6, -.4), (-31.0, -.4), (-34.4, -8.6), (-31.4, -8.6)], 1.8, 'polymer', .3, seg=3), box(-36.6, -34.0, -9.4, 4.4, 3.4, 'rubber', .5, seg=3)
    solid([(-3.2, -2.4), (-3.2, -4.4), (-4.2, -5.6), (-8.4, -5.8), (-9.0, -5.0), (-8.0, -4.8), (-4.8, -4.8), (-4.0, -4.0), (-3.9, -2.4)], 1.3, 'dark', .1)
    solid(curve([(-5.4, -2.0), (-5.7, -3.2), (-5.1, -4.5)], 7) + curve([(-5.7, -4.6), (-6.6, -3.2), (-6.4, -2.0)], 7), .8, 'orange', .08)
    lathe([(-19.6, 0), (-19.4, 1.0), (-17.0, 1.3), (-14.4, 1.4)], B, 'steel', part=2), lathe([(-14.5, 1.0), (-3.0, 1.0)], B, 'steel', part=2)
    rod((-12.4, 2.4, 1.6), (-13.0, .7, 3.9), .42, 'steel', part=2), lathe([(-14.4, .55), (-14.2, .8), (-11.8, .8), (-11.6, .55)], .2, 'orange', s=4.4, n=8, bevel=.1, part=2)
    box(-3.8, 4.6, 2.3, 3.9, 1.0, 'steel', .1, 1.7)
    # scope: square hood in front, round tube behind
    S = 7.9
    for f in (-7.0, 5.0): solid([(f, 4.3), (f + 3.2, 4.3), (f + 2.6, S), (f + .6, S)], 2.0, 'dark', .15), lathe([(f + .5, 1.8), (f + 2.7, 1.8)], S, 'gun', bevel=.1)
    lathe([(-18.6, 1.9), (-13.6, 2.0), (-11.4, 1.45), (13.0, 1.45)], S, 'black', n=40, bevel=.06)
    hd = xsec([(-1.9, S - 2.8), (1.9, S - 2.8), (2.8, S - 1.9), (2.8, S + 1.9), (1.9, S + 2.8), (-1.9, S + 2.8), (-2.8, S + 1.9), (-2.8, S - 1.9)], 12.6, 25.0, 'gun', .25)
    cut(hd, lathe([(22.4, 2.3), (27, 2.3)], S, 'dark')), lathe([(22.0, 2.25), (22.5, 2.25)], S, 'glass', n=40), lathe([(-18.7, 1.65), (-18.3, 1.65)], S, 'glass', n=40)
    box(-2.4, 2.0, S - 2.0, S + 2.0, 3.6, 'gun', .3, seg=3), post(-.2, 0, S + 1.8, S + 3.2, 1.1, 'dark', n=8, bevel=.1), rod((-.2, S, 1.6), (-.2, S, 3.0), 1.0, 'dark', 8, .1)
    for s in (-1, 1): solid([(30, -.6), (33, -.6), (45, -1.4), (45, -2.2), (31, -2.4)], .7, 'dark', .15, s * 1.5)                                                                          # folded legs
    solid([(-1.2, -1.6), (7.0, -1.4), (6.4, -7.6), (-.4, -8.0)], 2.4, 'black', .2, part=1), solid([(-.9, -7.6), (6.9, -7.2), (6.8, -8.3), (-.8, -8.8)], 2.8, 'orange', .15, part=1)


def breaker():  # pump shotgun, own design. Part 1: a shell at the loading port, part 2: the pump
    B, T = 2.6, -.5
    up = solid([(-13.6, .8), (-12.0, -2.4), (9.6, -2.4), (10.4, -1.4), (10.4, 3.8), (8.8, 4.6), (-9.6, 4.6), (-13.6, 3.0)], 3.3, 'gun', .3, seg=3)
    cut(up, solid([(-1.6, 1.6), (6.6, 1.6), (6.6, 3.6), (-1.0, 3.6)], 1.3, 'dark', 0, 1.8), box(-1.4, 7.4, -3.2, -1.2, 2.2, 'dark', 0), *[box(f, f + .5, 4.2, 5, 5, 'dark', 0) for f in (-8.6, -7.2, -5.8)])
    solid([(-1.4, 1.7), (6.4, 1.7), (6.4, 3.4), (-.8, 3.4)], .3, 'steel', .05, 1.1)
    lathe([(9, 1.45), (12, 1.3), (47, 1.2)], B, 'black', n=36), lathe([(46.4, 1.55), (49.4, 1.55), (49.8, 1.4)], B, 'dark'), lathe([(49.7, .95), (49.9, .95)], B, 'rubber')
    lathe([(9, 1.25), (43.0, 1.25)], T, 'black', n=32), lathe([(42.6, 1.5), (44.4, 1.5), (45.0, 1.1)], T, 'dark')
    solid([(40.0, T - 1.5), (42.0, T - 1.5), (42.0, B + 1.6), (40.0, B + 1.6)], 1.3, 'dark', .15), solid([(44.8, 3.7), (47.0, 3.7), (46.2, 5.3), (45.6, 5.3)], .5, 'orange', .06)
    pu = xsec([(-1.4, -2.7), (1.4, -2.7), (2.2, -1.7), (2.2, .5), (1.5, 1.3), (-1.5, 1.3), (-2.2, .5), (-2.2, -1.7)], 14.5, 29.5, 'polymer', .25, part=2)
    cut(pu, *[solid([(f, -3), (f + .7, -3), (f + 1.5, 1.6), (f + .8, 1.6)], .8, 'dark', 0, s * 2.2) for f in (15.6, 17.4, 19.2, 21.0, 22.8, 24.6, 26.4) for s in (-1, 1)])
    for s in (-1, 1): box(9.5, 15, -.2, .5, .25, 'steel', .05, s * 1.75, part=2)
    solid([(-1.8, -2.2), (-1.9, -4.0), (-7.8, -4.8), (-9.4, -4.0), (-9.0, -3.0), (-7.4, -4.0), (-2.6, -3.3), (-2.5, -2.2)], 1.2, 'gun', .12)
    solid(curve([(-4.9, -2.0), (-5.1, -2.8), (-4.6, -3.7)], 7) + curve([(-5.2, -3.8), (-6.0, -2.7), (-5.9, -2.0)], 7), .8, 'orange', .08)
    solid([(-8.4, -1.6), (-13.4, -1.2), (-14.8, -5.0), (-16.4, -11.6), (-15.9, -12.8), (-12.0, -13.4), (-11.2, -12.6), (-10.2, -8.2), (-9.4, -5.0)], 2.5, 'grip', .55, seg=3)
    st = solid([(-13.2, 3.0), (-13.4, .6), (-19.0, -1.0), (-30.0, -7.6), (-33.6, -8.0), (-33.6, 3.4), (-24, 3.6)], 3.2, 'polymer', .55, seg=4)
    cut(st, solid([(-21.5, .8), (-31.0, 1.2), (-31.0, -5.0), (-28.8, -4.6), (-21.8, -.4)], 6, 'dark', 0)), box(-35.8, -33.2, -8.8, 3.8, 3.2, 'rubber', .45, seg=3)
    for i in range(4): rod((-7.0 + i * 3.4, -.9, -2.6), (-7.0 + i * 3.4, 3.2, -2.6), .95, 'red', 20, .08), rod((-7.0 + i * 3.4, -1.8, -2.6), (-7.0 + i * 3.4, -.9, -2.6), 1.0, 'brass', 20, .06)  # side saddle
    box(-8.8, 4.8, .2, 1.4, .3, 'dark', .08, -1.75)
    lathe([(.4, 1.02), (1.6, 1.02), (1.7, .95), (6.6, .95), (6.9, .6)], -1.9, 'red', n=24, part=1), lathe([(.2, 1.08), (1.5, 1.08)], -1.9, 'brass', n=24, part=1)


def deagle():  # Desert Eagle, own drawing: fixed barrel with its rib, a slide that reaches under it to the muzzle, square guard, broad rubber grip
    B = 2.75
    ba = xsec([(-1.5, 1.2), (1.5, 1.2), (1.5, 3.0), (.95, 4.75), (-.95, 4.75), (-1.5, 3.0)], -.6, 17.6, 'nickel', .14, seg=3)
    cut(ba, solid([(16.8, .5), (18.2, .5), (18.2, 5.4), (17.5, 5.4)], 5, 'dark', 0), lathe([(13, .66), (19, .66)], B, 'dark'), *[solid([(2.0, 2.05), (15.6, 2.05), (15.9, 2.35), (2.0, 2.35)], .3, 'dark', 0, s * 1.56) for s in (-1, 1)])
    lathe([(4, .60), (16.2, .60)], B, 'rubber')
    rb = box(-.4, 17.0, 4.65, 5.2, 1.35, 'nickel', .08)
    cut(rb, *[box(f, f + .28, 5.02, 5.6, 3, 'dark', 0) for f in np.arange(.6, 14.8, .75)])
    solid([(14.6, 5.1), (16.7, 5.1), (16.5, 6.15), (15.9, 6.15)], .45, 'dark', .05)
    # frame: dust cover to the muzzle, square guard with a hooked front, broad grip
    fr = solid([(16.6, .35), (16.4, -.55), (10.2, -.75), (9.5, -1.3), (9.3, -3.5), (9.75, -4.75), (9.2, -5.3), (2.6, -5.35), (.5, -4.9), (-.6, -5.3), (-2.0, -11.6), (-2.3, -12.7), (-8.5, -12.2), (-8.6, -11.3), (-6.9, -5.4), (-6.6, -2.6), (-7.6, -.7), (-9.9, .55), (-10.1, 1.2), (-9.6, 1.72), (12, 1.72)], 2.7, 'gun', .34, seg=3)
    cut(fr, solid([(8.4, -1.5), (8.3, -3.6), (7.8, -4.35), (2.9, -4.4), (1.2, -3.8), (.6, -2.0), (1.3, -1.1)], 6, 'dark', 0))
    for s in (-1, 1):
        g = solid([(-.6, -3.4), (-2.2, -11.6), (-2.6, -12.2), (-8.0, -11.8), (-7.9, -11.0), (-6.2, -5.2), (-5.9, -2.8), (-4.6, -1.5), (-2.0, -1.6)], .75, 'grip', .32, s * 1.35, seg=3)
        cut(g, solid([(-2.6, -5.3), (-3.3, -8.4), (-6.0, -8.0), (-5.2, -4.9)], .5, 'dark', 0, s * 1.85)), solid([(-2.75, -5.45), (-3.4, -8.2), (-5.85, -7.85), (-5.1, -5.05)], .3, 'nickel', .08, s * 1.55)
        pin(-3.0, -10.0, .3, .2, 'steel', s * 1.72, n=16)
    solid([(-6.0, -1.4), (-7.1, -1.6), (-7.9, -6.0), (-9.0, -11.0), (-8.3, -11.5), (-6.4, -5.4)], 2.5, 'grip', .4, seg=3)
    solid(curve([(4.9, -1.0), (4.5, -2.4), (5.1, -3.8)], 8) + curve([(4.4, -3.9), (3.3, -2.4), (3.5, -1.0)], 8), .9, 'steel', .12)
    solid([(3.2, -.1), (6.4, .05), (6.4, .55), (3.2, .5)], .4, 'dark', .08, -1.5), pin(8.0, .1, .32, 3.0, 'steel'), pin(-2.6, .3, .24, 3.0, 'dark'), pin(.6, -2.6, .45, 3.1, 'dark')
    # slide: the block at the back, two arms under the barrel, the nose
    sl = solid([(-10.0, 1.65), (.3, 1.65), (.3, 4.35), (-.7, 5.05), (-8.6, 5.05), (-10.0, 3.9)], 3.2, 'nickel', .30, part=3, seg=3)
    cut(sl, *[solid([(f, 1.5), (f + .42, 1.5), (f + 1.0, 5.2), (f + .58, 5.2)], .55, 'dark', 0, s * 1.68) for f in np.arange(-9.5, -5.6, .8) for s in (-1, 1)], solid([(-4.4, 2.9), (-3.9, 2.35), (1, 2.35), (1, 6), (-4.4, 6)], 2.5, 'dark', 0, .75))
    lathe([(-4.7, 1.0), (-.3, 1.0), (-.1, .85)], B, 'steel', n=28, part=3), solid([(-3.6, 3.3), (-.6, 3.3), (-.6, 3.9), (-3.6, 3.9)], .7, 'dark', .06, .55, part=3)
    for s in (-1, 1): solid([(.1, 1.0), (16.7, 1.0), (16.7, 1.75), (.1, 2.0)], .5, 'nickel', .1, s * 1.42, part=3)
    no = xsec([(-1.62, .3), (1.62, .3), (1.62, 1.45), (-1.62, 1.45)], 13.8, 17.3, 'nickel', .18, part=3, seg=3)
    cut(no, *[box(f, f + .35, 0, 2, .5, 'dark', 0, s * 1.65) for f in (14.5, 15.3, 16.1) for s in (-1, 1)])
    for s in (-1, 1): pin(-6.4, 2.5, .62, .35, 'dark', s * 1.72, n=20, part=3), solid([(-6.5, 2.2), (-6.4, 2.9), (-4.7, 2.6), (-4.6, 2.2)], .3, 'dark', .08, s * 1.78, part=3)
    rs = solid([(-9.4, 4.9), (-7.2, 4.9), (-7.6, 5.95), (-9.2, 5.95)], 2.4, 'dark', .08, part=3)
    cut(rs, box(-10, -6, 5.4, 7, .55, 'dark', 0))
    solid([(-9.6, 1.8), (-10.4, 1.7), (-11.3, 3.4), (-11.0, 3.9), (-10.0, 3.3)], .8, 'steel', .1)  # hammer
    solid([(-1.1, -1.4), (-5.4, -1.2), (-7.4, -11.9), (-2.9, -12.3)], 2.0, 'steel', .10, part=1)
    solid([(-1.9, -12.2), (-8.6, -11.7), (-9.0, -12.7), (-8.5, -13.3), (-2.5, -13.9), (-1.8, -13.1)], 3.0, 'grip', .28, part=1, seg=3)
    lathe([(17.0, .3), (17.1, .3)], .9, 'dark', part=2, bevel=0)  # nothing: this slot is a silencer on the others


def sheriff():  # heavy revolver, own design. Part 1: a speedloader where it meets the open cylinder, part 2: the hammer, part 3: the cylinder (see part_mtx in main.c)
    B, C = 2.6, 1.3  # bore, middle of the cylinder
    ba = xsec([(-.95, -.35), (.95, -.35), (1.45, .5), (1.45, 3.4), (.9, 4.3), (-.9, 4.3), (-1.45, 3.4), (-1.45, .5)], 5.9, 20.4, 'gun', .16, seg=3)
    cut(ba, lathe([(14, .72), (22, .72)], B, 'dark'), *[solid([(f, 1.0), (f + 2.2, 1.0), (f + 2.9, 1.9), (f + .7, 1.9)], .4, 'dark', 0, s * 1.5) for f in (8.2, 11.8, 15.4) for s in (-1, 1)], solid([(19.6, -1.2), (21.2, -1.2), (21.2, 1.2)], 5, 'dark', 0))
    lathe([(6, .64), (19.4, .64)], B, 'rubber'), lathe([(5.4, .95), (6.2, .95)], B, 'steel')
    rb = box(5.8, 20.0, 4.2, 5.2, 1.0, 'gun', .1)
    cut(rb, *[solid([(f, 4.35), (f + 1.9, 4.35), (f + 2.2, 4.85), (f + .3, 4.85)], 4, 'dark', 0) for f in (7.4, 10.4, 13.4)])
    solid([(16.6, 5.1), (19.4, 5.1), (19.2, 5.5), (18.5, 6.4), (18.0, 6.4)], .5, 'dark', .06), solid([(18.55, 5.75), (18.95, 5.75), (18.6, 6.25), (18.4, 6.25)], .56, 'orange', .03)
    fr = solid([(6.4, 4.9), (6.4, -1.0), (5.6, -1.5), (.4, -1.7), (-.6, -2.2), (-2.4, -3.2), (-3.2, -5.4), (-5.6, -5.2), (-6.6, -2.4), (-7.4, .4), (-6.6, 2.4), (-5.2, 3.4), (-4.4, 4.9)], 2.5, 'gun', .26, seg=3)
    cut(fr, solid([(5.5, 3.65), (5.5, -1.05), (.1, -1.05), (.1, 3.65)], 6, 'dark', 0), solid([(-8, 2.0), (-4.9, 1.8), (-4.4, 5.6), (-8, 5.6)], .95, 'dark', 0))  # window, hammer slot
    for s in (-1, 1): solid([(-4.4, -1.0), (-.4, -1.3), (-.4, 2.6), (-1.2, 3.1), (-4.2, 3.1), (-5.4, 1.0)], .22, 'gun', .1, s * 1.28)  # side plates
    pin(-1.4, 2.0, .32, 2.95, 'steel'), pin(-3.4, -.2, .28, 2.95, 'steel'), solid([(-1.6, .9), (-3.0, .7), (-3.2, 1.7), (-1.7, 1.8)], .45, 'dark', .12, -1.45)  # latch
    rs = solid([(-4.2, 4.8), (-2.2, 4.8), (-2.5, 5.7), (-4.0, 5.7)], 2.0, 'dark', .08)
    cut(rs, box(-5, -1, 5.2, 7, .5, 'dark', 0)), box(-2.4, 6.2, 4.7, 5.15, 1.1, 'gun', .08)
    gu = solid(curve([(6.0, -1.0), (6.4, -3.0), (5.0, -5.0), (2.2, -5.5), (-.8, -4.8), (-2.8, -3.4)], 16) + curve([(-2.2, -2.7), (-.4, -4.1), (2.2, -4.75), (4.5, -4.35), (5.6, -2.9), (5.3, -1.0)], 16), 1.1, 'gun', .14)
    solid(curve([(3.2, -1.2), (2.7, -2.6), (3.3, -4.1)], 8) + curve([(2.7, -4.2), (1.6, -2.7), (1.7, -1.2)], 8), .85, 'orange', .1)
    loft_ = [(-2.2, -2.4), (-2.6, -4.6), (-3.7, -7.6), (-4.2, -10.4), (-3.6, -13.0), (-4.4, -13.8), (-6.6, -13.9), (-9.6, -13.0), (-9.9, -12.0), (-9.0, -9.6), (-7.8, -6.6), (-7.0, -4.0), (-7.5, -1.6), (-7.4, -.2), (-6.0, .0), (-4.0, -1.0)]
    solid(curve(loft_ + loft_[:1], 44)[:-1], 2.9, 'walnut', .75, seg=4)
    for s in (-1, 1): pin(-4.9, -4.6, .42, .25, 'brass', s * 1.42), pin(-6.7, -11.4, .2, .2, 'brass', s * 1.42, n=14)
    solid([(-3.7, -13.2), (-9.4, -12.6), (-9.5, -13.3), (-8.8, -13.9), (-6.6, -14.5), (-4.2, -14.3)], 2.5, 'gun', .3, seg=3)
    cy = lathe([(.35, 2.1), (.6, 2.25), (4.6, 2.25), (5.25, 1.9)], C, 'black', n=60, bevel=.05, part=3)
    a = [(math.cos(math.radians(60 * i + 30)), math.sin(math.radians(60 * i + 30))) for i in range(6)]
    cut(cy, *[rod((2.0, C + 2.52 * y, 2.52 * x), (6.0, C + 2.52 * y, 2.52 * x), .72, 'dark', 18, 0) for x, y in a], *[rod((4.6, C + 1.3 * y, 1.3 * x), (6, C + 1.3 * y, 1.3 * x), .6, 'dark', 18, 0) for x, y in [(math.cos(math.radians(60 * i + 90)), math.sin(math.radians(60 * i + 90))) for i in range(6)]])
    for i in range(6): x, y = math.cos(math.radians(60 * i + 90)) * 1.3, math.sin(math.radians(60 * i + 90)) * 1.3; rod((.22, C + y, x), (.5, C + y, x), .62, 'brass', 18, .04, part=3), rod((.18, C + y, x), (.3, C + y, x), .24, 'steel', 12, 0, part=3)
    lathe([(5.0, .42), (6.0, .42), (11.0, .3), (11.4, .36), (12.0, .36)], C, 'steel', n=18, part=3), lathe([(.1, .7), (.4, .7)], C, 'steel', n=6, part=3)
    solid([(-4.2, .6), (-5.6, .6), (-6.4, 2.4), (-6.9, 4.0), (-8.6, 5.3), (-8.2, 6.0), (-6.2, 5.2), (-5.0, 4.0), (-4.3, 2.6)], .8, 'dark', .14, part=2, seg=3)
    X, Y = -3.0, -.4  # the open cylinder's middle
    lathe([(-2.0, 1.0), (-1.8, 1.75), (-.7, 1.85), (-.5, 1.7)], Y, 'polymer', s=X, n=36, bevel=.08, part=1), lathe([(-4.4, .7), (-4.2, .85), (-3.0, .8), (-2.6, .55), (-1.9, .55)], Y, 'orange', s=X, n=20, bevel=.06, part=1)
    for i in range(6): x, y = X + math.cos(math.radians(60 * i + 90)) * 1.3, Y + math.sin(math.radians(60 * i + 90)) * 1.3; rod((-.5, y, x), (2.6, y, x), .52, 'brass', 16, .05, part=1), rod((2.6, y, x), (3.5, y, x), .42, 'red', 14, .15, part=1)


def wasp():  # silenced submachine gun, own design: a flat slab with a fat round silencer, folding wire stock, straight stick magazine in front of the grip
    B = 2.6
    up = solid([(-13.6, 1.1), (15.0, 1.1), (16.4, 2.2), (15.4, 4.6), (-10.6, 4.9), (-13.6, 3.8)], 3.0, 'polymer', .3, seg=3)
    cut(up, solid([(-2.6, 2.3), (3.6, 2.3), (4.2, 3.8), (-2.0, 3.8)], 1.0, 'dark', 0, 1.5), *[solid([(f, 1.8), (f + 1.0, 1.8), (f + 2.2, 4.0), (f + 1.2, 4.0)], .5, 'dark', 0, s * 1.5) for f in (6.6, 8.8, 11.0) for s in (-1, 1)])
    solid([(-2.4, 2.4), (3.4, 2.4), (3.9, 3.6), (-1.8, 3.6)], .3, 'steel', .05, 1.05)
    solid([(-13.2, 1.3), (14.2, 1.3), (13.0, -1.0), (7.2, -1.4), (6.4, -5.4), (-.2, -5.0), (-1.2, -1.6), (-7.6, -1.6), (-8.4, -2.8), (-12.4, -2.8), (-14.0, -.6)], 2.5, 'gun', .25, seg=3)
    solid([(-1.0, -3.6), (-1.1, -4.4), (-7.6, -5.0), (-9.4, -4.2), (-9.0, -3.2), (-7.4, -4.2), (-1.9, -3.7)], 1.2, 'gun', .12)
    solid(curve([(-4.9, -1.5), (-5.0, -2.6), (-4.4, -3.6)], 7) + curve([(-5.0, -3.7), (-5.9, -2.5), (-5.9, -1.5)], 7), .8, 'orange', .08)
    solid([(-7.7, -2.2), (-12.5, -2.2), (-13.4, -4.4), (-15.2, -11.4), (-14.8, -12.6), (-11.2, -13.0), (-10.4, -12.2), (-9.9, -8.6), (-9.6, -6.4), (-8.8, -4.6)], 2.3, 'grip', .55, seg=3)
    solid([(14.0, .9), (24.4, .6), (24.4, -.4), (22.6, -1.3), (13.4, -1.2)], 2.6, 'polymer', .3, seg=3)  # front grip under the silencer
    si = lathe([(16.0, 1.5), (17.0, 1.9), (36.0, 1.9), (36.8, 1.6)], B, 'black', n=40, bevel=.1)
    cut(si, lathe([(35, .6), (38, .6)], B, 'dark')), lathe([(35.3, .55), (35.5, .55)], B, 'rubber')
    for f in (18.6, 20.2, 32.4, 34.0): lathe([(f, 2.02), (f + .7, 2.02)], B, 'dark', n=40, bevel=.05)
    for s in (-1, 1): rod((-13.2, 3.2, s * 1.25), (-29.4, 3.0, s * 1.25), .42, 'steel'), rod((-13.4, .4, s * 1.1), (-29.6, -5.4, s * 1.1), .36, 'steel')
    box(-30.8, -28.8, -7.0, 4.4, 3.3, 'rubber', .45, seg=3), solid([(-20.0, 3.7), (-21.0, 4.7), (-27.6, 4.7), (-28.4, 3.7), (-28.0, 2.4), (-20.4, 2.4)], 2.9, 'polymer', .35, seg=3)
    rail(-9.0, 5.6, 5.0), solid([(12.2, 4.4), (15.0, 4.4), (14.2, 7.6), (13.4, 7.6)], .6, 'dark', .1), solid([(-9.6, 5.3), (-6.4, 5.3), (-6.8, 6.3), (-9.2, 6.3)], 2.2, 'dark', .12), [solid([(-9.2, 6.0), (-6.8, 6.0), (-7.3, 7.6), (-8.7, 7.6)], .42, 'dark', .1, s * .88) for s in (-1, 1)], solid([(13.5, 7.0), (14.1, 7.0), (14.0, 7.5), (13.6, 7.5)], .7, 'orange', .04)
    for f, u in ((9.4, .0), (-12.2, .4), (-6.8, -.3)): pin(f, u, .3, 2.7, 'dark')
    solid([(5.6, -1.6), (.7, -1.6), (.2, -19.0), (5.0, -19.4)], 1.9, 'dark', .18, part=1)
    for u in (-8.0, -11.0, -14.0): box(1.0, 4.9, u, u + 1.4, 2.1, 'steel', .08, part=1)
    solid([(-.3, -18.6), (5.5, -19.1), (5.4, -20.4), (-.4, -20.0)], 2.4, 'orange', .18, part=1)


def kestrel():  # light bolt sniper, own design: walnut stock with a thumb hole, thin barrel, short straight scope
    B = 2.6
    xsec([(-1.2, 1.2), (1.2, 1.2), (1.6, 1.9), (1.6, 3.4), (1.0, 4.2), (-1.0, 4.2), (-1.6, 3.4), (-1.6, 1.9)], -13.6, 10.0, 'black', .14)
    lathe([(9.5, 1.15), (14, .95), (55, .72)], B, 'black', n=32), lathe([(54.6, .95), (58.4, .95), (59.0, .8)], B, 'dark'), lathe([(58.9, .45), (59.1, .45)], B, 'rubber'), solid([(51.6, 3.2), (53.4, 3.2), (52.9, 4.9), (52.2, 4.9)], .4, 'orange', .05)
    st = solid([(32.0, 1.7), (31.0, .1), (12, -1.3), (8.4, -2.4), (-2.4, -2.6), (-7.4, -2.2), (-8.0, -3.0), (-9.6, -9.0), (-11.0, -12.0), (-14.8, -12.4), (-16.6, -10.4), (-18.0, -7.4), (-33.6, -9.2), (-34.6, -8.2), (-34.2, 2.6), (-20.0, 3.0), (-15.6, 1.6)], 3.0, 'walnut', .62, seg=4)
    cut(st, solid([(-14.6, -.6), (-18.6, -.4), (-20.0, -3.4), (-17.0, -6.0), (-14.8, -4.4)], 6, 'dark', 0))
    box(-36.0, -34.0, -9.0, 2.8, 3.0, 'rubber', .45, seg=3), solid([(-20.6, 2.6), (-21.6, 4.6), (-31.4, 4.4), (-32.4, 2.4)], 2.6, 'grip', .5, seg=3)
    for f in (24.0, 29.0): lathe([(f, 1.75), (f + .9, 1.75)], 1.6, 'steel', n=32, bevel=.08)
    solid([(-2.9, -2.2), (-3.0, -4.2), (-4.0, -5.2), (-7.6, -5.4), (-8.4, -4.8), (-7.6, -4.5), (-4.6, -4.5), (-3.8, -3.8), (-3.7, -2.2)], 1.2, 'steel', .1)
    solid(curve([(-5.0, -2.0), (-5.3, -3.1), (-4.8, -4.2)], 7) + curve([(-5.3, -4.3), (-6.2, -3.1), (-6.0, -2.0)], 7), .75, 'orange', .08)
    lathe([(-18.4, 0), (-18.2, .8), (-16.4, 1.05), (-13.4, 1.15)], B, 'steel', part=2), lathe([(-13.6, .85), (-3.0, .85)], B, 'steel', part=2)
    rod((-12.2, 2.4, 1.3), (-12.8, .7, 3.6), .36, 'steel', part=2), lathe([(-14.0, 0), (-13.8, .62), (-12.9, .85), (-12.0, .62), (-11.8, 0)], .2, 'walnut', s=4.0, n=24, bevel=0, part=2)
    box(-3.4, 4.0, 2.2, 3.6, .9, 'steel', .1, 1.35)
    S = 7.0
    for f in (-6.0, 4.0): solid([(f, 4.0), (f + 2.4, 4.0), (f + 2.0, S), (f + .4, S)], 1.6, 'dark', .15), lathe([(f + .3, 1.55), (f + 2.1, 1.55)], S, 'steel', bevel=.1)
    lathe([(-15.0, 1.5), (-10.6, 1.6), (-8.8, 1.2), (9.0, 1.2), (12.0, 1.9), (18.6, 2.0)], S, 'black', n=40, bevel=.06), lathe([(18.3, 1.75), (18.7, 1.75)], S, 'glass', n=40), lathe([(-15.1, 1.3), (-14.7, 1.3)], S, 'glass', n=40)
    box(-2.0, 1.4, S - 1.4, S + 1.4, 2.8, 'black', .25, seg=3), post(-.3, 0, S + 1.2, S + 2.3, .8, 'steel', n=16, bevel=.08), rod((-.3, S, 1.2), (-.3, S, 2.3), .75, 'steel', 16, .08)
    solid([(-1.0, -1.6), (5.6, -1.4), (5.2, -5.4), (-.4, -5.8)], 1.9, 'dark', .18, part=1), solid([(-.8, -5.3), (5.6, -4.9), (5.5, -5.9), (-.7, -6.4)], 2.2, 'orange', .12, part=1)


def stag():  # semi-automatic rifle, own design: long and slim, a tall sight rib, a one-piece stock, a short magazine
    B = 2.6
    up = solid([(-14.0, 1.0), (12.0, 1.0), (13.4, 2.0), (13.4, 3.8), (11.6, 4.7), (-9.4, 4.7), (-14.0, 3.4)], 2.9, 'gun', .22, seg=3)
    cut(up, solid([(-3.4, 2.1), (4.0, 2.1), (4.4, 3.6), (-3.0, 3.6)], 1.2, 'dark', 0, 1.6), *[box(f, f + .5, 4.3, 5.2, 4, 'dark', 0) for f in (-8.0, -6.8, 7.2, 8.4)])
    solid([(-3.2, 2.2), (3.8, 2.2), (4.1, 3.4), (-2.9, 3.4)], .3, 'steel', .05, 1.05)
    solid([(-14.4, 1.2), (12.0, 1.2), (11.0, -1.0), (6.6, -1.3), (6.0, -3.8), (-1.6, -3.6), (-2.4, -1.4), (-7.6, -1.5), (-8.6, -2.8), (-12.6, -2.8), (-15.2, -.4)], 2.5, 'polymer', .25, seg=3)
    solid([(-1.9, -3.0), (-2.0, -4.0), (-7.6, -4.8), (-9.4, -4.0), (-9.0, -3.0), (-7.4, -4.0), (-2.7, -3.2)], 1.2, 'gun', .12)
    solid(curve([(-4.9, -1.4), (-5.0, -2.5), (-4.4, -3.5)], 7) + curve([(-5.0, -3.6), (-5.9, -2.4), (-5.9, -1.4)], 7), .8, 'orange', .08)
    solid([(-7.7, -2.2), (-12.7, -2.2), (-13.6, -4.4), (-15.6, -11.8), (-15.2, -13.0), (-11.4, -13.4), (-10.6, -12.6), (-10.0, -8.6), (-9.6, -6.4), (-8.8, -4.6)], 2.3, 'grip', .55, seg=3)
    st = solid([(-13.8, 3.4), (-14.2, -.8), (-19.0, -2.0), (-31.6, -8.0), (-34.0, -8.0), (-34.0, 4.2), (-22.0, 4.4)], 2.7, 'polymer', .45, seg=4)
    cut(st, solid([(-20.0, 1.4), (-31.0, 1.6), (-31.0, -4.6), (-29.6, -4.6), (-20.4, -.4)], 6, 'dark', 0)), box(-36.0, -33.8, -8.6, 4.4, 3.0, 'rubber', .45, seg=3)
    hg = xsec([(-1.1, .1), (1.1, .1), (1.9, 1.5), (1.7, 3.9), (.8, 4.6), (-.8, 4.6), (-1.7, 3.9), (-1.9, 1.5)], 12.6, 36.0, 'polymer', .2)
    cut(hg, *[solid([(f, 1.5), (f + 3.6, 1.5), (f + 4.6, 3.4), (f + 1.0, 3.4)], 8, 'dark', 0) for f in (16.0, 22.4, 28.8)], xsec([(-1.2, 1.1), (1.2, 1.1), (1.2, 3.9), (-1.2, 3.9)], 11, 37, 'dark', 0))
    lathe([(12, .95), (58.0, .85)], B, 'black', n=32), lathe([(41.0, 1.35), (43.4, 1.35)], B, 'dark'), lathe([(30.0, .5), (42.0, .5)], 4.1, 'steel', n=20)
    br = lathe([(56.0, 1.25), (62.6, 1.25), (63.2, 1.0)], B, 'black', n=32, bevel=.08)
    cut(br, *[box(f, f + .9, B - .5, B + .5, 6, 'dark', 0) for f in (57.4, 59.2, 61.0)], lathe([(61.5, .5), (64, .5)], B, 'dark')), lathe([(61.8, .45), (62.0, .45)], B, 'rubber')
    box(-8.6, 34.0, 4.55, 5.15, 1.1, 'dark', .1), solid([(40.8, 3.7), (43.6, 3.7), (42.9, 7.4), (41.9, 7.4)], .6, 'dark', .1), solid([(42.0, 6.8), (42.8, 6.8), (42.7, 7.3), (42.1, 7.3)], .7, 'orange', .04), solid([(-8.8, 4.8), (-5.4, 4.8), (-5.8, 6.0), (-8.4, 6.0)], 2.2, 'dark', .12)
    for s in (-1, 1): solid([(-8.4, 5.7), (-5.8, 5.7), (-6.3, 7.4), (-7.9, 7.4)], .42, 'dark', .1, s * .88)
    for f, u in ((8.6, .0), (-12.4, .3), (-6.8, -.3)): pin(f, u, .3, 2.7, 'dark')
    solid([(5.4, -1.2), (-1.0, -1.2), (.0, -9.6), (6.0, -8.8)], 2.0, 'gun', .2, part=1), solid([(-.4, -9.2), (6.4, -8.3), (6.3, -9.5), (-.5, -10.4)], 2.4, 'orange', .18, part=1)


# the guns of v9.0, all own designs. Shared: the trigger, the grip and the guard of a long gun, a barrel with its hole
def trig(): solid(curve([(-4.9, -1.5), (-5.0, -2.6), (-4.4, -3.6)], 7) + curve([(-5.0, -3.7), (-5.9, -2.5), (-5.9, -1.5)], 7), .8, 'orange', .08)
def guard(): solid([(-1.0, -1.4), (-1.1, -4.2), (-7.6, -5.0), (-9.4, -4.2), (-9.0, -3.2), (-7.4, -4.2), (-1.9, -3.5), (-1.8, -1.4)], 1.2, 'gun', .12)
def hand(w=2.3): solid([(-7.7, -2.2), (-12.7, -2.2), (-13.6, -4.4), (-15.6, -11.8), (-15.2, -13.0), (-11.4, -13.4), (-10.6, -12.6), (-10.0, -8.6), (-9.6, -6.4), (-8.8, -4.6)], w, 'grip', .55, seg=3)
def barrel(f0, f1, r, mat='black', u=2.6, s=0, part=0): cut(lathe([(f0, r), (f1 - .3, r), (f1, r - .15)], u, mat, s=s, n=32, part=part), lathe([(f1 - 1.2, r * .55), (f1 + 1, r * .55)], u, 'dark', s=s)), lathe([(f1 - 1.1, r * .5), (f1 - .9, r * .5)], u, 'rubber', s=s, part=part)
def sights(f0, f1, u):  # an open rear sight and a post, both as high as each other
    solid([(f0, u), (f0 + 3.2, u), (f0 + 2.8, u + 1.2), (f0 + .4, u + 1.2)], 2.2, 'dark', .12), solid([(f1, u - .4), (f1 + 2.6, u - .4), (f1 + 1.9, u + 2.6), (f1 + .9, u + 2.6)], .6, 'dark', .1), solid([(f1 + 1.0, u + 2.0), (f1 + 1.8, u + 2.0), (f1 + 1.7, u + 2.5), (f1 + 1.1, u + 2.5)], .7, 'orange', .04)
    for s in (-1, 1): solid([(f0 + .4, u + 1.0), (f0 + 2.8, u + 1.0), (f0 + 2.3, u + 2.6), (f0 + .9, u + 2.6)], .42, 'dark', .1, s * .88)


def sidearm(slide, nose, guard_f, body, low, mag_u, trim):  # a pistol: slide outline, muzzle, front of the guard, bottom of the grip
    sl = solid(slide, 2.7, body, .2, part=3, seg=3)
    top = max(u for f, u in slide)
    cut(sl, *[solid([(f, 1.9), (f + .4, 1.9), (f + .9, top + .5), (f + .5, top + .5)], .5, 'dark', 0, s * 1.4) for f in (-6.2, -5.3, -4.4, -3.5) for s in (-1, 1)])
    cut(sl, solid([(1.4, 3.0), (6.0, 3.0), (6.4, 5.4), (1.8, 5.4)], 2.0, 'dark', 0, .8), lathe([(nose - 2, .85), (nose + 3, .85)], 2.6, 'dark'))
    solid([(1.5, 2.4), (5.9, 2.4), (6.2, top - .25), (1.9, top - .25)], 1.8, 'steel', .1), barrel(5, nose + .5, .72, 'steel', part=2)
    solid([(-6.6, top - .1), (-4.9, top - .1), (-5.4, top + .6), (-6.4, top + .6)], 2.0, 'dark', .08, part=3), solid([(nose - 2.4, top - .2), (nose - 1.0, top - .2), (nose - 1.3, top + .6), (nose - 1.9, top + .6)], .5, trim, .05, part=3)
    fr = solid([(nose - .6, 1.45), (nose - 1.2, .1), (guard_f, -.2), (guard_f - .2, -3.6), (guard_f - 1.2, -4.6), (1.2, -4.6), (-.4, -4.9), (-2.4, low + .9), (-3.0, low), (-7.5, low + .5), (-7.6, low + 1.4), (-6.0, -5.0), (-5.7, -2.6), (-6.6, -.4), (-8.2, .7), (-8.2, 1.2), (-7.0, 1.45)], 2.4, 'polymer', .32, seg=3)
    cut(fr, solid([(guard_f - 1.2, -1.0), (guard_f - 1.3, -3.0), (guard_f - 2.0, -3.7), (1.6, -3.7), (.4, -1.8), (.9, -.8)], 6, 'dark', 0))
    for s in (-1, 1): solid([(-1.0, -4.2), (-3.0, low + 1.3), (-6.8, low + 1.6), (-5.3, -4.8), (-4.4, -2.6)], .3, 'grip', .12, s * 1.18)
    solid(curve([(3.8, -.6), (3.5, -1.9), (4.0, -3.1)], 8) + curve([(3.3, -3.2), (2.4, -1.9), (2.5, -.6)], 8), .85, trim, .1), pin(6.0, .5, .22, 2.8, 'dark'), pin(-3.4, -.1, .22, 2.8, 'dark')
    solid([(-.9, -1.2), (-4.4, -1.0), (-6.8, -11.4), (-3.4, -11.8)] if mag_u > -13.5 else [(-.9, -1.2), (-4.4, -1.0), (-6.4, -10.0), (-7.6, mag_u + .6), (-4.2, mag_u)], 1.9, 'steel', .10, part=1)
    solid([(-2.5, -11.6), (-7.4, -11.2), (-8.0, -12.4), (-7.4, -12.9), (-2.8, -13.2), (-2.2, -12.4)] if mag_u > -13.5 else [(-3.8, mag_u + .5), (-8.0, mag_u + .9), (-8.3, mag_u - .3), (-4.0, mag_u - .8)], 2.6, trim, .22, part=1, seg=3)


def finch(): sidearm([(-7.0, 1.45), (12.6, 1.45), (12.9, 3.6), (12.2, 4.2), (-6.0, 4.2), (-7.0, 3.5)], 12.8, 7.0, 'black', -12.3, -13, 'white')  # the free pistol: short and plain


def hornet():  # automatic pistol: a slotted brake and a long magazine
    sidearm([(-7.4, 1.45), (13.4, 1.45), (14.0, 3.0), (12.6, 4.4), (-5.4, 4.4), (-7.4, 3.2)], 13.6, 7.4, 'gun', -12.0, -19, 'orange')
    br = xsec([(-1.1, 1.3), (1.1, 1.3), (1.3, 1.8), (1.3, 3.4), (.8, 4.1), (-.8, 4.1), (-1.3, 3.4), (-1.3, 1.8)], 14.6, 19.0, 'black', .12, part=2)
    cut(br, *[box(f, f + .6, 3.0, 5, 4, 'dark', 0) for f in (15.4, 16.6, 17.8)], lathe([(13, .6), (20, .6)], 2.6, 'dark')), solid([(8.4, .1), (12.4, .2), (12.0, -1.6), (9.0, -1.8)], 2.0, 'polymer', .2)


def rook():  # heavy eight-shot pistol: a tall slab with a rib and a weight under the barrel
    sidearm([(-7.8, 1.45), (16.0, 1.45), (17.2, 2.4), (16.6, 4.9), (-6.4, 4.9), (-7.8, 3.8)], 16.8, 8.2, 'nickel', -12.4, -13, 'orange')
    solid([(16.4, 1.3), (15.6, -1.0), (9.0, -1.4), (8.4, .2), (8.4, 1.3)], 2.3, 'gun', .22, seg=3), box(-3.2, 14.6, 4.8, 5.15, .9, 'dark', .06, part=3)


def twin(f0, f1, r, gap, part, mat='black'):  # two barrels side by side with a rib
    for s in (-1, 1): barrel(f0, f1, r, mat, 2.2, s * gap, part)
    box(f0, f1 - .6, 3.0, 3.5, .8, 'dark', .08, part=part), box(f0, f1 - 1, .9, 1.5, .7, 'dark', .05, part=part)


def stub():  # sawn-off double barrel. Part 1: two shells where they meet the open breech, part 2: the hammers, part 3: the barrels, they tip down about (3, 0) (see part_mtx in main.c)
    solid([(2.6, 3.7), (3.6, 1.0), (4.0, -.6), (2.0, -1.4), (-2.6, -1.4), (-6.8, -.8), (-8.0, 1.2), (-5.6, 3.7)], 3.6, 'gun', .3, seg=3)
    solid([(-4.4, 2.6), (-7.6, 2.4), (-9.0, -.6), (-8.4, -4.0), (-8.6, -9.0), (-7.6, -11.6), (-4.0, -11.9), (-2.6, -10.4), (-3.0, -5.0), (-1.6, -1.2)], 2.7, 'walnut', .7, seg=4)
    fr = solid([(6.4, .6), (6.6, -3.4), (5.4, -4.6), (0, -4.6), (-2.6, -3.4), (-2.6, .2)], 1.3, 'gun', .15)
    cut(fr, solid([(5.4, -.8), (5.5, -3.0), (4.8, -3.7), (.4, -3.7), (-1.6, -2.8), (-1.6, -.8)], 6, 'dark', 0))
    solid(curve([(3.4, -.8), (3.0, -1.9), (3.6, -3.1)], 8) + curve([(2.8, -3.2), (1.9, -1.9), (2.0, -.8)], 8), .8, 'orange', .1)
    for s in (-1, 1): solid([(-5.0, 3.0), (-6.2, 3.4), (-7.6, 5.2), (-6.8, 5.5), (-5.0, 4.4), (-4.0, 3.4)], .7, 'steel', .1, s * .9, part=2)
    twin(3.2, 23.0, 1.35, 1.3, 3), solid([(6.0, .8), (18.0, .8), (17.4, -1.2), (8.4, -1.4)], 3.4, 'walnut', .5, part=3, seg=4), solid([(21.2, 3.2), (22.4, 3.2), (22.0, 4.2), (21.5, 4.2)], .5, 'orange', .05, part=3)
    for s in (-1, 1): lathe([(2.0, 1.08), (3.0, 1.08)], 2.2, 'brass', s=s * 1.3, n=20, part=1), lathe([(3.0, .98), (7.6, .98), (7.9, .7)], 2.2, 'red', s=s * 1.3, n=20, part=1)


def gnat():  # small burst submachine gun: a stamped tube, a skeleton stock, the magazine in front
    up = solid([(-13.4, 1.0), (11.0, 1.0), (12.0, 2.0), (11.4, 4.4), (-13.4, 4.4)], 2.8, 'gun', .35, seg=3)
    cut(up, solid([(-2.6, 2.2), (3.0, 2.2), (3.4, 3.6), (-2.2, 3.6)], 1.0, 'dark', 0, 1.4), *[pin(f, 2.8, .55, 6, 'dark', n=16) for f in (6.4, 8.2, 10.0)])
    solid([(-2.4, 2.3), (2.9, 2.3), (3.1, 3.5), (-2.1, 3.5)], .3, 'steel', .05, 1.0), barrel(11, 22, .85), lathe([(11.0, 1.4), (13.0, 1.4), (13.4, 1.1)], 2.6, 'dark')
    solid([(-13.2, 1.2), (10.6, 1.2), (9.8, -.8), (6.2, -1.2), (5.8, -5.0), (0, -4.8), (-1.0, -1.6), (-7.6, -1.6), (-8.4, -2.8), (-12.4, -2.8), (-14.0, -.6)], 2.4, 'polymer', .25, seg=3), guard(), trig(), hand()
    solid([(10.4, .9), (18.6, .7), (18.2, -1.0), (10.0, -1.2)], 2.3, 'polymer', .3, seg=3)
    st = solid([(-13.0, 3.8), (-27.4, 3.6), (-27.4, -5.4), (-25.6, -5.4), (-13.4, .2)], 1.6, 'steel', .2)
    cut(st, solid([(-14.4, 2.6), (-25.8, 2.4), (-25.8, -3.4), (-14.8, 1.0)], 6, 'dark', 0)), box(-28.8, -27.0, -6.2, 4.2, 2.9, 'rubber', .4, seg=3), sights(-9.8, 7.6, 4.4)
    solid([(5.0, -1.4), (.9, -1.4), (.6, -15.4), (4.6, -15.8)], 1.8, 'dark', .18, part=1), solid([(.2, -15.0), (5.1, -15.5), (5.0, -16.8), (.1, -16.4)], 2.3, 'orange', .18, part=1)


def mastiff():  # bullpup burst rifle look: a deep square front, the stock runs straight back
    up = solid([(-14.0, 1.0), (24.0, 1.0), (25.4, 2.0), (24.4, 4.8), (-9.0, 4.8), (-14.0, 3.6)], 3.2, 'gun', .3, seg=3)
    cut(up, solid([(-3.4, 2.1), (3.8, 2.1), (4.2, 3.7), (-3.0, 3.7)], 1.2, 'dark', 0, 1.7), *[solid([(f, 1.7), (f + 2.0, 1.7), (f + 3.0, 4.0), (f + 1.0, 4.0)], .6, 'dark', 0, s * 1.6) for f in (9.4, 13.0, 16.6, 20.2) for s in (-1, 1)])
    solid([(-3.2, 2.2), (3.6, 2.2), (3.9, 3.5), (-2.9, 3.5)], .3, 'steel', .05, 1.15)
    solid([(-14.4, 1.2), (25.0, 1.2), (23.6, -1.6), (9.0, -1.8), (7.2, -4.8), (-1.6, -4.4), (-2.4, -1.4), (-7.6, -1.5), (-8.6, -2.8), (-12.6, -2.8), (-15.2, -.4)], 2.9, 'polymer', .4, seg=3), guard(), trig(), hand(2.4)
    st = solid([(-13.8, 3.8), (-14.2, -1.0), (-20.0, -2.4), (-29.6, -7.6), (-31.8, -7.6), (-31.8, 4.4), (-22.0, 4.4)], 3.0, 'polymer', .5, seg=4)
    cut(st, solid([(-19.6, -.2), (-28.6, -.2), (-28.6, -4.6), (-20.6, -1.4)], 6, 'dark', 0)), box(-33.6, -31.4, -8.4, 4.6, 3.1, 'rubber', .45, seg=3)
    barrel(24, 34, 1.0), lathe([(33.0, 1.4), (37.2, 1.4), (37.8, 1.1)], 2.6, 'dark', bevel=.1), lathe([(37.7, .6), (37.9, .6)], 2.6, 'rubber'), rail(-9.0, 6.0, 4.9), sights(-9.4, 19.4, 5.2)
    solid([(6.6, -1.4), (-.9, -1.4), (.6, -11.0), (2.4, -16.4), (8.8, -14.6), (7.2, -9.6)], 2.1, 'polymer', .2, part=1), solid([(2.0, -16.0), (9.2, -14.0), (9.0, -15.4), (1.9, -17.4)], 2.5, 'orange', .18, part=1)


def bastion():  # heavy marksman rifle: a long fluted barrel in a skeleton shroud
    up = solid([(-14.0, 1.0), (13.0, 1.0), (14.4, 2.2), (13.4, 5.0), (-10.0, 5.0), (-14.0, 3.6)], 3.2, 'nickel', .26, seg=3)
    cut(up, solid([(-3.4, 2.1), (4.4, 2.1), (4.8, 3.8), (-3.0, 3.8)], 1.2, 'dark', 0, 1.7), *[solid([(f, 4.2), (f + .6, 4.2), (f + 1.4, 5.6), (f + .8, 5.6)], 5, 'dark', 0) for f in (-8.6, -7.0, 8.0, 9.6)])
    solid([(-3.2, 2.2), (4.2, 2.2), (4.5, 3.6), (-2.9, 3.6)], .3, 'steel', .05, 1.15)
    solid([(-14.4, 1.2), (13.0, 1.2), (12.0, -1.2), (7.4, -1.5), (6.8, -4.6), (-1.6, -4.4), (-2.4, -1.4), (-7.6, -1.5), (-8.6, -2.8), (-12.6, -2.8), (-15.2, -.4)], 2.7, 'gun', .28, seg=3), guard(), trig(), hand(2.4)
    solid([(-13.8, 4.2), (-14.4, .8), (-32.0, .4), (-32.0, 4.2)], 2.6, 'gun', .35, seg=3), solid([(-24.0, 1.0), (-27.0, 1.0), (-32.0, -7.2), (-29.0, -7.2)], 2.0, 'polymer', .3), box(-34.2, -31.8, -8.2, 4.8, 3.2, 'rubber', .45, seg=3), solid([(-18.4, 3.8), (-19.2, 5.4), (-28.0, 5.4), (-29.0, 3.8)], 2.9, 'polymer', .4, seg=3)
    hg = xsec([(-1.3, -.4), (1.3, -.4), (2.1, 1.2), (2.1, 3.8), (1.0, 5.0), (-1.0, 5.0), (-2.1, 3.8), (-2.1, 1.2)], 13.0, 33.0, 'polymer', .2)
    cut(hg, xsec([(-1.5, .6), (1.5, .6), (1.5, 4.2), (-1.5, 4.2)], 12, 34, 'dark', 0), *[solid([(f, 1.2), (f + 4.0, 1.2), (f + 5.2, 3.8), (f + 1.2, 3.8)], 8, 'dark', 0) for f in (15.0, 21.0, 27.0)])
    barrel(13, 52, 1.05)
    for f in (47.0, 49.0): lathe([(f, 1.55), (f + 1.2, 1.55)], 2.6, 'dark', n=32, bevel=.08)
    box(-9.0, 32.0, 4.9, 5.5, 1.2, 'dark', .1), sights(-9.0, 28.6, 5.4)
    solid([(6.0, -1.4), (-1.0, -1.4), (-.2, -11.4), (6.6, -10.4)], 2.2, 'gun', .2, part=1), solid([(-.6, -11.0), (7.0, -9.9), (6.9, -11.3), (-.7, -12.4)], 2.6, 'orange', .18, part=1)


def lmg(rear, front, nose, r):  # what both machine guns share: receiver, stock, handle on top
    B = 2.6
    up = solid([(-14.6, 1.0), (rear, 1.0), (rear + 1.2, 2.2), (rear, 5.4), (-11.0, 5.4), (-14.6, 3.8)], 3.8, 'gun', .3, seg=3)
    cut(up, solid([(-4.0, 1.9), (4.6, 1.9), (4.6, 3.6), (-4.0, 3.6)], 1.2, 'dark', 0, 2.0), box(-8.0, 5.0, 4.9, 6, 5, 'dark', 0))
    box(-7.8, 4.8, 4.6, 5.5, 3.6, 'polymer', .2, seg=3), solid([(-3.8, 2.0), (4.4, 2.0), (4.4, 3.5), (-3.8, 3.5)], .3, 'steel', .05, 1.4)
    solid([(-14.8, 1.2), (rear, 1.2), (rear - .8, -1.4), (-2.4, -1.6), (-7.6, -1.6), (-8.6, -2.8), (-12.6, -2.8), (-15.4, -.4)], 3.0, 'polymer', .3, seg=3), guard(), trig(), hand(2.5)
    st = solid([(-14.2, 3.8), (-14.8, -1.0), (-21.0, -2.0), (-30.0, -7.8), (-33.0, -7.8), (-33.0, 4.2), (-23.0, 4.4)], 3.2, 'polymer', .5, seg=4)
    cut(st, solid([(-20.0, 1.6), (-30.0, 1.8), (-30.0, -4.6), (-21.0, -.6)], 6, 'dark', 0)), box(-35.4, -32.6, -8.8, 4.6, 3.4, 'rubber', .5, seg=3)
    barrel(rear, nose, r), lathe([(nose - 5.4, r + .45), (nose - 1.2, r + .7), (nose - .8, r + .3)], B, 'dark', bevel=.1)
    for s in (-1, 1): solid([(front - 4, .2), (front - 2, .2), (front - 16, -1.6), (front - 18, -1.6)], .7, 'dark', .15, s * 1.8)


def ram():  # light machine gun: a drum under a slim body, a finned barrel
    lmg(14.0, 34.0, 50.0, 1.1)
    sh_ = xsec([(-1.4, .1), (1.4, .1), (2.1, 1.4), (2.1, 3.8), (1.2, 4.9), (-1.2, 4.9), (-2.1, 3.8), (-2.1, 1.4)], 13.6, 31.0, 'polymer', .2)
    cut(sh_, *[pin(f, 2.8, .8, 8, 'dark', n=20) for f in (17.0, 20.4, 23.8, 27.2)])
    for f in range(33, 43, 2): lathe([(f, 1.55), (f + .8, 1.55)], 2.6, 'black', n=32, bevel=.06)
    sights(-10.4, 27.0, 5.3), solid([(6.4, -1.4), (.6, -1.4), (.8, -4.4), (6.2, -4.4)], 2.4, 'gun', .15, part=1), pin(3.5, -8.6, 5.0, 4.4, 'gun', n=40, bevel=.35, part=1), pin(3.5, -8.6, 3.4, 4.7, 'dark', n=32, bevel=.1, part=1), pin(3.5, -8.6, 1.2, 5.0, 'orange', n=24, bevel=.1, part=1)


def tusk():  # heavy machine gun: a carrying handle, a belt box, a thick shroud
    lmg(17.0, 40.0, 58.0, 1.3)
    sh_ = xsec([(-1.7, -.6), (1.7, -.6), (2.6, 1.0), (2.6, 4.0), (1.5, 5.4), (-1.5, 5.4), (-2.6, 4.0), (-2.6, 1.0)], 16.4, 38.0, 'gun', .25)
    cut(sh_, xsec([(-1.8, .4), (1.8, .4), (1.8, 4.6), (-1.8, 4.6)], 15, 39, 'dark', 0), *[solid([(f, 1.3), (f + 2.6, 1.3), (f + 3.6, 3.7), (f + 1.0, 3.7)], 9, 'dark', 0) for f in (18.6, 23.4, 28.2, 33.0)])
    solid([(8.0, 5.0), (9.6, 9.0), (19.6, 9.0), (21.0, 5.0), (19.4, 5.0), (18.6, 7.8), (11.0, 7.8), (10.2, 5.0)], 1.6, 'polymer', .4, seg=3)
    sights(-10.4, 34.0, 5.6), box(-3.6, 9.6, -12.4, -2.0, 6.6, 'olive', .35, .2, part=1, seg=3), box(-4.0, 10.0, -3.2, -2.2, 7.0, 'dark', .15, .2, part=1), box(1.4, 4.6, -12.7, -12.2, 4.0, 'orange', .1, .2, part=1)
    for i in range(6): rod((1.0, 2.6 - i * .95, -2.4), (6.0, 2.6 - i * .95, -2.4), .42, 'brass', 12, .04, part=1)


def gavel():  # automatic shotgun with a drum
    B = 2.6
    up = solid([(-14.0, 1.0), (14.0, 1.0), (15.0, 2.2), (14.0, 5.0), (-10.4, 5.0), (-14.0, 3.6)], 3.5, 'gun', .3, seg=3)
    cut(up, solid([(-3.0, 1.9), (5.4, 1.9), (5.4, 3.9), (-2.6, 3.9)], 1.3, 'dark', 0, 1.9)), solid([(-2.8, 2.0), (5.2, 2.0), (5.2, 3.8), (-2.4, 3.8)], .3, 'steel', .05, 1.3)
    solid([(-14.4, 1.2), (14.0, 1.2), (13.0, -1.4), (-2.4, -1.6), (-7.6, -1.6), (-8.6, -2.8), (-12.6, -2.8), (-15.2, -.4)], 2.8, 'polymer', .3, seg=3), guard(), trig(), hand(2.5)
    fg = solid([(13.4, .8), (30.0, .6), (29.6, -1.6), (13.0, -2.0)], 3.4, 'polymer', .5, seg=4)
    cut(fg, *[box(f, f + .7, -3, -1.3, 5, 'dark', 0) for f in (15.6, 18.0, 20.4, 22.8, 25.2, 27.6)])
    barrel(13.6, 37.0, 1.45), lathe([(33.0, 1.85), (37.4, 1.85), (37.8, 1.6)], B, 'dark', n=36, bevel=.1), lathe([(37.7, 1.05), (37.9, 1.05)], B, 'rubber'), box(14, 32, 4.0, 4.6, 1.2, 'dark', .1)
    solid([(-13.8, 3.8), (-14.4, .4), (-29.0, -5.8), (-31.4, -5.8), (-31.4, 4.0)], 2.8, 'polymer', .5, seg=4), box(-33.4, -31.0, -6.8, 4.4, 3.2, 'rubber', .45, seg=3), sights(-10.0, 29.0, 4.9)
    solid([(6.4, -1.4), (0, -1.4), (.2, -4.2), (6.2, -4.2)], 2.8, 'dark', .15, part=1), pin(3.2, -8.0, 4.6, 5.4, 'polymer', n=40, bevel=.4, part=1), [pin(3.2 + 2.9 * math.cos(a), -8.0 + 2.9 * math.sin(a), .8, 5.7, 'red', n=16, bevel=.06, part=1) for a in (.3, 1.55, 2.8, 4.1, 5.35)]


def lynx():  # double-barrelled sniper. Part 1: two rounds, part 2: the barrels with the fore-end, they tip down about (3, 0)
    solid([(2.6, 4.2), (3.6, 1.0), (4.2, -.8), (2.4, -2.0), (-8.0, -2.2), (-14.0, -1.4), (-14.6, 1.8), (-12.0, 4.2)], 3.5, 'gun', .3, seg=3), guard(), trig()
    solid([(-12.4, 3.6), (-13.0, -1.6), (-14.0, -4.4), (-15.4, -10.8), (-14.4, -12.6), (-11.0, -12.8), (-9.8, -11.6), (-9.6, -6.0), (-7.4, -1.8), (-6.8, 1.6)], 2.6, 'walnut', .7, seg=4)
    solid([(-12.0, 3.4), (-13.4, -2.0), (-18.0, -3.4), (-31.6, -8.2), (-32.6, -7.4), (-32.6, 3.2)], 2.9, 'walnut', .65, seg=4), box(-34.4, -32.2, -8.8, 3.4, 3.0, 'rubber', .45, seg=3), solid([(-18.0, 2.8), (-19.0, 4.8), (-29.0, 4.6), (-30.0, 2.8)], 2.7, 'grip', .5, seg=3)
    twin(3.2, 54.0, 1.15, 1.15, 2), solid([(6.0, 1.0), (28.0, 1.2), (26.0, -.8), (8.4, -1.4)], 3.4, 'walnut', .55, part=2, seg=4), solid([(51.0, 3.3), (52.6, 3.3), (52.2, 4.8), (51.4, 4.8)], .4, 'orange', .05, part=2)
    S = 7.6
    for f in (-10.6, -3.0): solid([(f, 3.8), (f + 2.6, 3.8), (f + 2.2, S), (f + .4, S)], 1.8, 'dark', .15), lathe([(f + .4, 1.7), (f + 2.2, 1.7)], S, 'steel', bevel=.1)
    lathe([(-17.6, 1.6), (-13.0, 1.7), (-11.2, 1.3), (2.6, 1.3), (5.6, 2.1), (12.4, 2.2)], S, 'black', n=40, bevel=.06), lathe([(12.1, 1.9), (12.5, 1.9)], S, 'glass', n=40), lathe([(-17.7, 1.4), (-17.3, 1.4)], S, 'glass', n=40)
    box(-6.4, -3.8, S - 1.6, S + 1.6, 3.2, 'gun', .3, seg=3), post(-5.1, 0, S + 1.4, S + 2.6, .9, 'dark', n=16, bevel=.08)
    for s in (-1, 1): lathe([(1.6, .82), (2.0, .82), (2.2, .72), (6.8, .72), (7.4, .5), (8.6, .5)], 2.2, 'brass', s=s * 1.15, n=20, part=1), lathe([(8.6, .48), (10.4, .12)], 2.2, 'orange', s=s * 1.15, n=16, part=1)


# ---------- finish, bake, write ----------
# ---------- grenades, after CS2's. Upright, the origin in the middle of the body, looked at from behind (-f). Part 0 stays in flight, 1: pin and ring (the molotov's lighter), 2: the lever ----------
def spun(prof, mat, n=40, bevel=.05, part=0, turn=0, f=0, s=0): return lathe(prof, f, mat, s, n, bevel, part, 1, 1, turn)  # [(u, radius)] turned about the upright axis


def ring(c, r, wire, mat, part, yaw=0, tilt=0, n=40):  # a wire ring round c (f, u, s), seen face on from behind at yaw 0
    bm = bmesh.new()
    y, t = math.radians(yaw), math.radians(tilt)
    X, U = np.array([math.sin(y), 0, math.cos(y)]), np.array([math.sin(t) * math.cos(y), math.cos(t), -math.sin(t) * math.sin(y)])
    N, R = np.cross(X, U), []
    for i in range(n):
        d = X * math.cos(i * 2 * math.pi / n) + U * math.sin(i * 2 * math.pi / n)
        R.append([bm.verts.new(V(*(np.array(c) + d * (r + wire * math.cos(j * math.pi / 4)) + N * wire * math.sin(j * math.pi / 4)))) for j in range(8)])
    for i in range(n):
        for j in range(8): bm.faces.new((R[i][j], R[i - 1][j], R[i - 1][j - 1], R[i][j - 1]))
    return add(bm, mat, part)


def label(text, u, r, size, mat, turn=0, flat=0, part=0, font=None):  # letters on a round body of radius r, middle at height u; turn: degrees round from the back to the right. flat: on a flat face that far off the axis
    c = bpy.data.curves.new('t', 'FONT')
    c.body, c.size, c.align_x, c.align_y, c.space_line = text, size, 'CENTER', 'CENTER', .95
    if flat: c.resolution_u = 2
    if BOLD: c.font = bpy.data.fonts.load(BOLD, check_existing=True)
    o = bpy.data.objects.new('t', c)
    bpy.context.collection.objects.link(o)
    me = bpy.data.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get()))
    bpy.data.objects.remove(o)
    bm = bmesh.new()
    bm.from_mesh(me)
    for _ in range(3): bmesh.ops.subdivide_edges(bm, edges=[e for e in bm.edges if e.calc_length() > .35 and not flat], cuts=1), bmesh.ops.triangulate(bm, faces=bm.faces)
    a, r = math.radians(turn), r + .02
    for v in bm.verts:
        x, y = v.co.x, v.co.y
        v.co = V(-r * math.cos(a) + x * math.sin(a), u + y, r * math.sin(a) + x * math.cos(a)) if flat else V(-r * math.cos(a + x / r), u + y, r * math.sin(a + x / r))
    return outward(add(bm, mat, part))


def outward(o):  # loose sheets round the upright axis: every face looks away from it
    bm = bmesh.new()
    bm.from_mesh(o.data), bm.faces.ensure_lookup_table()
    f = [f for f in bm.faces if f.normal.xy.dot(f.calc_center_median().xy) < 0]
    bmesh.ops.reverse_faces(bm, faces=f)
    bm.to_mesh(o.data), bm.free()
    return o


BOLD = next((f for f in ('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf', '/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf') if os.path.exists(f)), None)


def fuze(u, mat, pinm, body, low, r=1.35, wire=.10, yaw=-14):  # head from height u, the lever over its top and down the right side of a body of radius body to height low
    solid([(-.85, u), (.85, u), (.95, u + 1.5), (.95, u + 2.55), (-.95, u + 2.55), (-.95, u + 1.5)], 1.7, mat, .10)
    xsec([(-1.0, u + 1.5), (.95, u + 1.5), (1.25, u + 2.2), (.9, u + 2.62), (-1.0, u + 2.62)], -.72, .72, mat, .10)
    rod((-.95, u + 2.25, -1.25), (.95, u + 2.25, -1.25), .22, mat), xsec([(-1.45, u + 2.0), (-.9, u + 1.9), (-.9, u + 2.6), (-1.3, u + 2.6)], -.5, .5, mat, .06)       # hinge
    o = body + .30
    top, k = u + 2.82, .14
    out = [(-1.25, top - .1), (-1.0, top), (.75, top), (1.55, top - .75), (o - .15, u - .4), (o, u - 1.3), (o, low + .5), (o - .35, low)]
    xsec(out + [(a - k * .8, b - k * .9) for a, b in out[::-1]], -.62, .62, mat, .04, part=2)
    xsec([(.3, top - .02), (.75, top - .02), (1.5, top - .70), (1.35, top - 1.0), (.2, top - .2)], -.80, .80, mat, .05, part=2)
    rod((-.95, u + 1.35, .75), (.95, u + 1.35, .75), .09, pinm, part=1), rod((-1.05, u + 1.35, .75), (-1.05, u + 1.35, 1.35), .09, pinm, part=1)                         # the pin and its eye
    y = math.radians(yaw)
    ring((-1.25, u + 1.35 - r * .55, 1.05 + r * .35), r, wire, pinm, 1, yaw, 12)


def he():
    R = lambda h: 3.25 * (1 - abs(h / 3.05) ** 2.25) ** (1 / 2.25)
    hs = [-3.05 * math.cos(math.pi * i / 26) for i in range(27)]
    spun([(h, R(h)) for h in hs if h < 2.80] + [(2.80, 1.0)], 'cast', 48, 0)
    spun([(-.52, R(.52) - .1), (-.52, R(.52) + .03), (-.4, R(.4) + .05), (0, 3.30), (.4, R(.4) + .05), (.52, R(.52) + .03), (.52, R(.52) - .1)], 'yellow', 48, 0)
    spun([(2.5, 1.02), (3.9, .92), (3.9, .5)], 'cast', 28, .06)
    fuze(3.75, 'fuze', 'can', 3.0, -1.9, 1.35)


def flash():
    tube = spun([(-4.1, 1.72), (4.1, 1.72), (4.1, 1.40), (-4.1, 1.40)], 'tan', 48, 0)
    band = spun([(-1.12, 1.755), (1.12, 1.755), (1.12, 1.60), (-1.12, 1.60)], 'teal', 48, 0)
    rows, H = (2.42, 0, -2.42), [k * 60 for k in range(3)]
    holes = lambda u: [rod((-3 * math.cos(math.radians(a)), u, -3 * math.sin(math.radians(a))), (3 * math.cos(math.radians(a)), u, 3 * math.sin(math.radians(a))), .66, 'dark', 24, 0) for a in H]
    cut(tube, *[h for u in rows for h in holes(u)]), cut(band, *holes(0))
    spun([(-4.1, .55), (4.1, .55)], 'dark', 16, 0)
    dome = lambda u, a, b: [(u + .72 * math.sin(math.radians(q)), .72 * math.cos(math.radians(q)) if abs(q) < 90 else 0) for q in np.linspace(a, b, 7)]
    for u in rows:
        for a in range(0, 360, 60):
            f, s = -.98 * math.cos(math.radians(a)), .98 * math.sin(math.radians(a))
            if u > -2: spun(dome(u, -90, 90), 'ball', 16, 0, f=f, s=s)
            else: spun(dome(u, 0, 90), 'ball', 16, 0, f=f, s=s), spun(dome(u, -90, 0), 'red', 16, 0, f=f, s=s)
    t = math.pi / 6
    spun([(3.35, 1.75), (3.75, 2.32), (5.35, 2.32), (5.60, 2.05), (5.60, 1.0)], 'tan', 6, .07, turn=t), spun([(-3.55, 1.75), (-3.90, 2.32), (-5.45, 2.32), (-5.60, 2.15), (-5.60, 0)], 'tan', 6, .07, turn=t)
    for a in (0, 60, -60, 180): label(('P/N\n756-683', 'GIST\n08/19', 'M84', 'M84')[(a // 60) % 4], 4.55, 2.32 * math.cos(math.pi / 6), .62, 'white', a, 1)
    label('P/N\n756-683', -4.65, 2.32 * math.cos(math.pi / 6), .52, 'white', 60, 1), label('M84', -4.65, 2.32 * math.cos(math.pi / 6), .60, 'white', 0, 1)
    fuze(5.55, 'fuzeg', 'can', 2.5, -2.6, 2.0, .11)


def smoke():
    r = 2.95
    spun([(-6.5, 0), (-6.5, r - .15), (-6.35, r), (5.35, r), (5.5, r - .1), (5.5, 0)], 'can', 56, 0)
    spun([(5.20, r + .02), (5.30, r + .13), (5.72, r + .13), (5.80, r + .02), (5.72, r - .22), (5.50, r - .26)], 'canop', 56, .03)
    spun([(-6.55, r - .1), (-6.55, r + .09), (-6.05, r + .09), (-5.98, r - .02)], 'canop', 56, .03)
    spun([(1.0, r + .012), (4.0, r + .012)], 'canop', 56, 0), spun([(-1.6, r + .012), (-1.3, r + .012)], 'canop', 56, 0)
    label('SMOKE', 2.55, r + .012, 2.1, 'ink', 8), label('SMOKE', 2.55, r + .012, 2.1, 'ink', 188)
    label('GRENADE HAND  WP  M18\nLOT 5210-03', -2.6, r, .55, 'canop', 0), label('M18', -5.0, r, .8, 'canop', 60)
    spun([(5.5, 1.5), (5.95, 1.35), (6.1, 1.1), (6.1, 0)], 'black', 28, .05)
    fuze(5.95, 'black', 'can', r, -1.2, 1.75, .13)


def incend():
    r = 2.95
    spun([(-6.6, 0), (-6.6, r - .2), (-6.4, r), (4.9, r), (5.05, r + .06), (5.2, r - .02)], 'redcan', 56, .04)
    spun([(5.15, r - .02), (5.35, r - .25), (6.15, 1.35), (6.6, 1.2), (6.6, 0)], 'black', 48, .05)
    for t, u, z in (('AN-M 14', 3.0, 2.15), ('GRENADE, HAND', 1.30, 1.05), ('INCENDIARY', .15, 1.05), ('TH14-6', -1.0, 1.05), ('TAC - 1 - 33', -4.6, .95)):
        for a in (6, 186): label(t, u, r, z, 'ink', a)
    fuze(6.35, 'silver', 'can', r, -2.0, 1.75, .14)


def molotov():
    spun([(-8.2, 0), (-8.2, 2.7), (-7.95, 3.05), (-7.6, 3.12), (3.2, 3.12)] + [(3.2 + 3.6 * i / 10, 1.38 + 1.74 * (.5 + .5 * math.cos(math.pi * i / 10))) for i in range(1, 11)] + [(11.4, 1.16), (11.4, 1.38), (12.2, 1.38), (12.35, 1.25), (12.35, .8)], 'bottle', 56, 0)
    lab = lambda u0, u1, a, mat, d: spun_arc(u0, u1, 3.13 + d, -a, a, mat)
    lab(-5.6, 1.9, 62, 'paper', 0)
    spun_arc(-.55, 1.45, 3.145, -30, 30, 'rag')
    label('ANTONIO', -1.35, 3.13, 1.05, 'ink'), label('2003', -2.10, 3.13, .62, 'ink'), label('VAL CATONA\nCLASSICO', -3.15, 3.13, .72, 'ink'), label('F. BIGHASSI', -4.55, 3.13, .60, 'red')
    spun_arc(-.45, -.25, 3.15, -30, 30, 'ink'), spun([(-.15, .62), (.55, .5), (1.2, 0)], 'ink', 16, 0, f=-2.62, s=-.25)
    # the rag: stuffed into the neck, out over the lip and down the left side
    rows = [(11.6, 0, 0, .75, .7), (12.8, -.2, .1, .85, .8), (13.5, -.9, .1, .95, .75), (13.2, -1.75, 0, 1.05, .60), (12.0, -2.15, -.1, 1.15, .50), (10.2, -2.05, -.1, 1.25, .42), (8.2, -2.0, .1, 1.35, .36), (6.4, -2.35, .2, 1.25, .30), (5.2, -2.7, .3, 1.0, .16)]
    bm, R = bmesh.new(), []
    for i, (u, s, f, w, h) in enumerate(rows):
        a, b = rows[max(i - 1, 0)], rows[min(i + 1, len(rows) - 1)]
        d = nz2((b[0] - a[0], b[1] - a[1]))
        R.append([bm.verts.new(V(f + (w + .16 * math.sin(5 * q + i * 1.7)) * math.cos(q), u - d[1] * h * math.sin(q) * (1 + .3 * math.cos(3 * q + i)), s + d[0] * h * math.sin(q) * (1 + .3 * math.cos(3 * q + i)))) for q in np.linspace(0, 2 * math.pi, 20, endpoint=False)])
    for a, b in zip(R, R[1:]):
        for i in range(20): bm.faces.new((a[i], a[i - 1], b[i - 1], b[i]))
    bm.faces.new(R[0]), bm.faces.new(R[-1])
    add(bm, 'rag', 0)
    # a lighter, where the left hand holds it: see grips.py
    L = lambda pts: [(a - 16, b) for a, b in pts]
    xsec(L([(-1.9, -2.8), (1.9, -2.8), (1.9, 1.0), (-1.9, 1.0)]), -.63, .63, 'brass', .18, 1), xsec(L([(-.9, 1.0), (1.4, 1.0), (1.4, 2.6), (-.9, 2.6)]), -.48, .48, 'steel', .08, 1)
    xsec(L([(-1.95, .95), (-3.75, 1.6), (-3.0, 3.75), (-1.2, 3.1)]), -.63, .63, 'brass', .18, 1), xsec(L([(1.15 + .42 * math.cos(q * .35), 2.75 + .42 * math.sin(q * .35)) for q in range(18)]), -.25, .25, 'dark', .03, 1)


def nz2(v): return (v[0] / math.hypot(*v), v[1] / math.hypot(*v))


def spun_arc(u0, u1, r, a0, a1, mat, part=0):  # a piece of paper on a round body, from a0 to a1 degrees round from the back
    bm = bmesh.new()
    n = 24
    q = [math.radians(a0 + (a1 - a0) * i / n) for i in range(n + 1)]
    A, B = [[bm.verts.new(V(-r * math.cos(a), u, r * math.sin(a))) for a in q] for u in (u0, u1)]
    for i in range(n): bm.faces.new((A[i], A[i + 1], B[i + 1], B[i]))
    return outward(add(bm, mat, part))


# ---------- fittings: what every gun gets on its flat sides, found by looking at the finished shape ----------
MARKS = {'vandal': ('VANDAL', '7.62'), 'hush': ('HUSH', '5.56 SD'), 'moth': ('MOTH', '9x19'), 'heron': ('HERON', '.338'), 'breaker': ('BREAKER', '12 GA'), 'sheriff': ('SHERIFF', '.44'), 'deagle': ('DESERT E.', '.50 AE'),
         'wasp': ('WASP', '5.7 SD'), 'kestrel': ('KESTREL', '.308'), 'stag': ('STAG', '6.5'), 'finch': ('FINCH', '9x19'), 'hornet': ('HORNET', '9x19'), 'rook': ('ROOK', '.45'), 'stub': ('STUB', '12 GA'), 'gnat': ('GNAT', '9x19'), 'mastiff': ('MASTIFF', '6.8'),
         'bastion': ('BASTION', '7.62'), 'ram': ('RAM', '5.56'), 'tusk': ('TUSK', '7.62'), 'gavel': ('GAVEL', '12 GA'), 'lynx': ('LYNX', '.50'), 'm4': ('M4', '5.56'), 'awp': ('AWP', '.338'), 'pistol': ('P-9', '9x19'), 'ak47': ('AK', '7.62')}


def fittings(name):  # seams with cut corners, screws, a name, a number, wear marks, sling loops. Thin: hands and hits do not notice
    from mathutils.bvhtree import BVHTree
    st, body = .4, list(parts)
    tree = [BVHTree.FromPolygons([v.co for v in o.data.vertices], [p.vertices for p in o.data.polygons]) for o in body]
    lo, hi = [min(v.co[i] for o in body for v in o.data.vertices) / K for i in (1, 2)], [max(v.co[i] for o in body for v in o.data.vertices) / K for i in (1, 2)]
    nf, nu = int((hi[0] - lo[0]) / st) + 1, int((hi[1] - lo[1]) / st) + 1
    serial = sum(map(ord, name)) * 7919 % 900000 + 100000
    for sd in (1, -1):
        who, dep = np.full((nf, nu), -1), np.zeros((nf, nu))
        for i in range(nf):
            for j in range(nu):
                near = 1e9
                for k, t in enumerate(tree):
                    p, n, _, d = t.ray_cast(V(lo[0] + i * st, lo[1] + j * st, sd * 20), Vector((-sd, 0, 0)))
                    if p and d < near: near = d; who[i, j] = k if n.x * sd > .995 else -1; dep[i, j] = p.x * sd / K
        used, named, warned = who < 0, 0, 0
        for round_ in range(9):  # the biggest flat rectangle left, one piece and one depth
            best = (0,)
            for i in range(nf):
                for j in range(nu):
                    if used[i, j]: continue
                    top = nu
                    for i2 in range(i, min(nf, i + 34)):
                        j2 = j
                        while j2 < top and not used[i2, j2] and who[i2, j2] == who[i, j] and abs(dep[i2, j2] - dep[i, j]) < .012: j2 += 1
                        top = j2
                        w, h = i2 - i, top - 1 - j
                        if h < 2: break
                        if w >= 5 and w * h > best[0]: best = (w * h, i, i2, j, top - 1)
            if best[0] < 18: break
            _, i, i2, j, j2 = best
            used[max(0, i - 1):i2 + 2, max(0, j - 1):j2 + 2] = True
            f0, f1, u0, u1, o, d = lo[0] + i * st + .1, lo[0] + i2 * st - .1, lo[1] + j * st + .1, lo[1] + j2 * st - .1, body[who[i, j]], dep[i, j]
            part, mats = o['part'], o.data.materials[0].name
            if mats in ('glass', 'rubber', 'red', 'orange', 'brass'): continue
            flat = lambda pts, mat, h=.012: sheet(pts, mat, sd, d + h, part)
            w, h = f1 - f0, u1 - u0
            if mats == 'grip':  # ridges for the fingers
                for e in range(int((h - .6) / .62)): flat([(f0 + .2, u0 + .4 + e * .62), (f1 - .2, u0 + .4 + e * .62), (f1 - .2, u0 + .6 + e * .62), (f0 + .2, u0 + .6 + e * .62)], 'rubber')
                continue
            if mats in ('walnut', 'wood'):  # checkering
                if w > 2.4 and h > 1.2:
                    a, b, g = (f0 + f1) / 2, (u0 + u1) / 2, min(h * .36, 1.3)
                    for e in range(-int(min(w * .3, 3) / .42), int(min(w * .3, 3) / .42) + 1):
                        for q in (-1, 1): flat([(a + e * .42 - q * g * .5, b - g), (a + e * .42 - q * g * .5 + .07, b - g), (a + e * .42 + q * g * .5 + .07, b + g), (a + e * .42 + q * g * .5, b + g)], 'rubber', .008)
                continue
            c, t = min(.5, (u1 - u0) * .3), .07
            ring = [(f0 + c, u0), (f1, u0), (f1, u1 - c), (f1 - c, u1), (f0, u1), (f0, u0 + c)]
            inner = [(f0 + c + t * .4, u0 + t), (f1 - t, u0 + t), (f1 - t, u1 - c - t * .4), (f1 - c - t * .4, u1 - t), (f0 + t, u1 - t), (f0 + t, u0 + c + t * .4)]
            for a in range(6): b = (a + 1) % 6; flat([ring[a], ring[b], inner[b], inner[a]], 'rubber')
            for f, u in [(f0 + .42, u1 - .42), (f1 - .42, u0 + .42)] if u1 - u0 > 1 else []:  # hexagon socket screws
                pin(f, u, .25, .10, 'steel', sd * (d + .03), 12, 0, part), pin(f, u, .12, .03, 'rubber', sd * (d + .08), 6, 0, part)
            if w > 4.4 and h > .9 and named < 2 and name in MARKS:
                txt = MARKS[name][named] if named else MARKS[name][0]
                size = min(1.05, h * .5, (w - 1.6) / (.72 * len(txt)))
                label(txt, (u0 + u1) / 2 + size * .12, 0, size, 'white' if mats != 'steel' and mats != 'nickel' else 'ink', part=part, flat=1)
                q = parts[-1]
                for v in q.data.vertices: v.co = V((f0 + f1) / 2 - .2 - sd * v.co.x / K * -1, v.co.z / K, sd * (d + .015))
                fix(q, sd)
                if not named and h > 1.7:
                    label('%d' % serial, u0 + h * .5 - size * .85, 0, size * .42, 'steel', part=part, flat=1)
                    q = parts[-1]
                    for v in q.data.vertices: v.co = V((f0 + f1) / 2 - .2 + sd * v.co.x / K, v.co.z / K, sd * (d + .015))
                    fix(q, sd)
                named += 1
            elif w > 3 and h > 1 and round_ % 3 == 1:  # two long grooves
                for e in (.36, .64): flat(cap(f0 + 1.1, f1 - 1.1, u0 + h * e, .1, 4), 'rubber', .008)
            elif w > 3 and h > 1.4 and round_ > 1 and not warned:  # one warning triangle
                warned = 1
                a, b = (f0 + f1) / 2, u0 + h * .5
                flat([(a - .55, b - .4), (a + .55, b - .4), (a, b + .55)], 'orange', .008), flat([(a - .07, b - .1), (a + .07, b - .1), (a + .05, b + .25), (a - .05, b + .25)], 'ink', .014), flat([(a - .07, b - .3), (a + .07, b - .3), (a + .07, b - .18), (a - .07, b - .18)], 'ink', .014)
            elif w > 3 and h > 1:  # slanted cuts
                n = min(5, int((w - 1.6) / .7))
                for a in range(n): f = (f0 + f1) / 2 + (a - n / 2) * .7; flat([(f, u0 + h * .25), (f + .26, u0 + h * .25), (f + .26 + h * .2, u1 - h * .25), (f + h * .2, u1 - h * .25)], 'rubber', .008)
    if hi[0] - lo[0] > 45:  # the fire selector over the grip, sling loops under the stock and the fore-end
        for sd in (1, -1):
            xs = [p.x * sd / K for t in tree for p in [t.ray_cast(V(-9.6, .2, sd * 20), Vector((-sd, 0, 0)))[0]] if p]
            if not xs: continue
            d = max(xs)
            pin(-9.6, .2, .5, .3, 'dark', sd * (d + .1), 16, .04), solid([(-9.8, -.05), (-9.4, .45), (-8.0, .75), (-7.7, .5), (-8.0, .3)], .22, 'steel', .05, sd * (d + .28))
            for k, m in enumerate(('red', 'white')): pin(-7.2 - k * .5, .75 + k * .5, .11, .04, m, sd * (d + .01), 10, 0)
        for f in (lo[0] + 5, hi[0] * .55):
            us = [(p.z / K, o['part']) for o, t in zip(body, tree) for p in [t.ray_cast(V(f, -30, 0), Vector((0, 0, 1)))[0]] if p]
            if us: u, pt = min(us); solid([(f - .9, u + .3), (f + .9, u + .3), (f + .6, u - 1.2), (f - .6, u - 1.2)], .3, 'steel', .08, 0, pt), cut(parts[-1], solid([(f - .5, u - .15), (f + .5, u - .15), (f + .34, u - .9), (f - .34, u - .9)], 2, 'steel', 0))


def sheet(pts, mat, sd, s, part):  # one face, seen from its side only
    bm = bmesh.new()
    bm.faces.new([bm.verts.new(V(f, u, sd * s)) for f, u in pts])
    fix(add(bm, mat, part), sd)


def fix(o, sd):  # loose letters look out of their side
    bm = bmesh.new()
    bm.from_mesh(o.data)
    bmesh.ops.reverse_faces(bm, faces=[f for f in bm.faces if f.normal.x * sd < 0])
    bm.to_mesh(o.data), bm.free()


def look(o, path):  # both sides as pictures, no light: PREVIEW=<dir>
    sc, me = bpy.context.scene, o.data
    lo, hi = [min(v.co[i] for v in me.vertices) for i in range(3)], [max(v.co[i] for v in me.vertices) for i in range(3)]
    for m in me.materials: t = m.node_tree; t.links.new(t.nodes['COL'].outputs[0], t.nodes['OUT'].inputs[0])
    cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam'))
    bpy.context.collection.objects.link(cam)
    cam.data.type, cam.data.ortho_scale, sc.camera = 'ORTHO', (hi[1] - lo[1]) * 1.03, cam
    sc.render.resolution_x, sc.render.resolution_y, sc.cycles.samples, sc.view_settings.view_transform, sc.view_settings.exposure = 1000, 400, 4, 'Standard', 1.6
    sc.world = bpy.data.worlds.new('w'); sc.world.color = (.1, .12, .15)
    for sd in (1, -1):
        cam.location, cam.rotation_euler = (sd * 2, (lo[1] + hi[1]) / 2, (lo[2] + hi[2]) / 2), (math.pi / 2, 0, sd * math.pi / 2)
        sc.render.filepath = '%s_%d.png' % (path, sd)
        bpy.ops.render.render(write_still=True)
    sc.collection.objects.unlink(cam)


def finish(name, out, size):
    sc = bpy.context.scene
    if name in MARKS: fittings(name)
    for o in parts:
        if o['bevel'] > 0:
            m = o.modifiers.new('bev', 'BEVEL')
            m.width, m.segments, m.limit_method, m.angle_limit, m.use_clamp_overlap = o['bevel'] * K, o['seg'], 'ANGLE', math.radians(32), True
            apply(o)
        me = o.data
        if 'part' not in me.attributes: me.attributes.new('part', 'INT', 'FACE')
        me.attributes['part'].data.foreach_set('value', [o['part']] * len(me.polygons))
        me.polygons.foreach_set('use_smooth', [True] * len(me.polygons))
    bpy.ops.object.select_all(action='DESELECT')
    for o in parts: o.select_set(True)
    o = parts[0]
    bpy.context.view_layer.objects.active = o
    bpy.ops.object.join()
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.mesh.dissolve_degenerate(threshold=1e-6)
    bpy.ops.mesh.quads_convert_to_tris()
    bpy.ops.mesh.set_sharpness_by_angle(angle=math.radians(38), extend=True)
    bpy.ops.uv.smart_project(angle_limit=math.radians(60), island_margin=.0015, scale_to_bounds=False)
    bpy.ops.uv.select_all(action='SELECT')
    bpy.ops.uv.average_islands_scale()
    bpy.ops.uv.pack_islands(margin=.0015, rotate=True)
    bpy.ops.object.mode_set(mode='OBJECT')
    m = o.modifiers.new('wn', 'WEIGHTED_NORMAL')
    m.keep_sharp, m.weight = True, 80
    apply(o)
    sc.render.engine = 'CYCLES'
    sc.cycles.samples, sc.cycles.use_denoising = 4, False
    sc.render.bake.margin = 6
    if os.environ.get('PREVIEW'): return look(o, os.path.join(os.environ['PREVIEW'], name))
    imgs = {}
    for kind in ('COL', 'ORM'):
        im = bpy.data.images.new(kind, size, size, float_buffer=True)
        im.colorspace_settings.name = 'Non-Color'
        for s in o.data.materials:
            t = s.node_tree
            t.nodes['BAKE'].image = im
            t.nodes.active = t.nodes['BAKE']
            t.links.new(t.nodes[kind].outputs[0], t.nodes['OUT'].inputs[0])
        bpy.ops.object.bake(type='EMIT')
        a = np.empty(size * size * 4, 'f4')
        im.pixels.foreach_get(a)
        a = np.clip(a.reshape(size, size, 4)[::-1, :, :3], 0, 1)
        if kind == 'COL': a = np.where(a <= .0031308, a * 12.92, 1.055 * a ** (1 / 2.4) - .055)      # to sRGB
        b = io.BytesIO()
        Image.fromarray((a * 255 + .5).astype('u1')).save(b, 'JPEG', quality=90 if kind == 'COL' else 86, subsampling=0 if kind == 'ORM' else 1)
        imgs[kind] = b.getvalue()
    write(o.data, out, imgs)


def write(me, out, imgs):
    n = len(me.loops)
    vi, co, no, uv = np.empty(n, 'i4'), np.empty(len(me.vertices) * 3, 'f4'), np.empty(n * 3, 'f4'), np.empty(n * 2, 'f4')
    me.loops.foreach_get('vertex_index', vi), me.vertices.foreach_get('co', co), me.corner_normals.foreach_get('vector', no), me.uv_layers.active.data.foreach_get('uv', uv)
    part = np.empty(len(me.polygons), 'i4')
    me.attributes['part'].data.foreach_get('value', part)
    p, no, uv = co.reshape(-1, 3)[vi], no.reshape(-1, 3), uv.reshape(-1, 2)
    p, no = p[:, [0, 2, 1]] * [1, 1, -1], no[:, [0, 2, 1]] * [1, 1, -1]                               # z up to y up
    uv = np.stack([uv[:, 0], 1 - uv[:, 1]], 1)
    assert len(me.polygons) * 3 == n
    loop_part = np.repeat(part, 3)
    blob, views, accs, meshes = b'', [], [], []

    def view(b):
        nonlocal blob
        views.append({'buffer': 0, 'byteOffset': len(blob), 'byteLength': len(b)})
        blob += b + b'\0' * (-len(b) % 4)
        return len(views) - 1

    def acc(a, ct, ty, **kw):
        accs.append({'bufferView': view(a.tobytes()), 'componentType': ct, 'count': len(a), 'type': ty, **kw})
        return len(accs) - 1
    tri = []
    for k in range(part.max() + 1):
        s = loop_part == k
        row = np.concatenate([np.round(p[s], 6), np.round(no[s], 3), np.round(uv[s], 5)], 1).astype('f4')
        u, ix = np.unique(row, axis=0, return_inverse=True)
        assert len(u) < 65536, (k, len(u))
        tri.append(len(ix) // 3)
        meshes.append({'primitives': [{'attributes': {'POSITION': acc(u[:, :3], 5126, 'VEC3', min=u[:, :3].min(0).tolist(), max=u[:, :3].max(0).tolist()), 'NORMAL': acc(u[:, 3:6], 5126, 'VEC3'), 'TEXCOORD_0': acc(u[:, 6:], 5126, 'VEC2')},
                                       'indices': acc(ix.astype('u2').reshape(-1), 5123, 'SCALAR'), 'material': 0}]})
    g = {'asset': {'version': '2.0'}, 'scene': 0, 'scenes': [{'nodes': list(range(len(meshes)))}], 'nodes': [{'mesh': i, 'name': str(i)} for i in range(len(meshes))], 'meshes': meshes,
         'materials': [{'pbrMetallicRoughness': {'baseColorTexture': {'index': 0}, 'metallicFactor': 0}, 'occlusionTexture': {'index': 1}}], 'textures': [{'source': 0}, {'source': 1}],
         'images': [{'bufferView': view(imgs[k]), 'mimeType': 'image/jpeg'} for k in ('COL', 'ORM')], 'accessors': accs, 'bufferViews': views, 'buffers': [{'byteLength': len(blob)}]}
    js = json.dumps(g, separators=(',', ':')).encode()
    js += b' ' * (-len(js) % 4)
    with open(out, 'wb') as f: f.write(struct.pack('<III', 0x46546C67, 2, 28 + len(js) + len(blob)) + struct.pack('<II', len(js), 0x4E4F534A) + js + struct.pack('<II', len(blob), 0x004E4942) + blob)
    lo, hi = p.min(0), p.max(0)
    print(os.path.basename(out), 'tris', tri, 'KB', os.path.getsize(out) // 1024, 'box', lo.round(3).tolist(), hi.round(3).tolist(), flush=True)


ALL = {'ak47': ak, 'm4': m4, 'vandal': vandal, 'awp': awp, 'pistol': pistol, 'hush': hush, 'moth': moth, 'heron': heron, 'breaker': breaker, 'sheriff': sheriff, 'deagle': deagle, 'wasp': wasp, 'kestrel': kestrel, 'stag': stag, 'finch': finch, 'hornet': hornet, 'rook': rook, 'stub': stub, 'gnat': gnat, 'mastiff': mastiff, 'bastion': bastion, 'ram': ram, 'tusk': tusk, 'gavel': gavel, 'lynx': lynx, 'karambit': karambit, 'butterfly': butterfly, 'bayonet': bayonet, 'dagger': dagger, 'kukri': kukri, 'he': he, 'flash': flash, 'smoke': smoke, 'molotov': molotov, 'incend': incend}
if __name__ == '__main__':
    want = list(ALL) if sys.argv[1] == 'all' else sys.argv[1].split(',')
    for w in want:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        parts.clear()
        ALL[w]()
        finish(w, os.path.join(sys.argv[2] if len(sys.argv) > 2 else HERE + '/../guns', w + '.glb'), int(sys.argv[3]) if len(sys.argv) > 3 else 1024)
