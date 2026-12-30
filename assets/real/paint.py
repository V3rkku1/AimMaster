# Paints the surfaces of the Valorant style at the top quality level (own drawings, no photo behind them): p*_c.jpg colour, p*_n.jpg relief + roughness.
# python3 paint.py. Every picture tiles; colours are near white, the map's palette tints them
import os
import numpy as np
from PIL import Image, ImageFilter
OUT, N = os.path.dirname(os.path.abspath(__file__)) + '/', 1024
Y, X = np.mgrid[0:N, 0:N] / N

def fbm(seed, lo, fall=1.6):  # soft blotches 0..1, lo: how many across the picture
    f = np.fft.fftfreq(N) * N
    r = np.hypot(f[:, None], f[None])
    a = np.where(r < lo * .6, 0, (np.maximum(r, 1) / lo) ** -(fall + 1))
    n = np.fft.ifft2(np.fft.fft2(np.random.default_rng(seed).standard_normal((N, N))) * a).real
    return np.clip(.5 + n / n.std() * .2, 0, 1)
def ss(a, b, x): x = np.clip((x - a) / (b - a), 0, 1); return x * x * (3 - 2 * x)
def daub(seed, lo, steps=4):  # the same in flat strokes with half-soft edges, as laid on with a broad brush
    n = fbm(seed, lo) * steps
    return (np.floor(n) + ss(.35, .65, n % 1)) / steps
def stones(seed, rows, wmin, wmax, gap, rnd, wob=.004):  # courses of stones: distance inside each stone (0 at its edge), a tone per stone, place inside it -1..1 (x, y)
    g = np.random.default_rng(seed)
    wx, wy = (fbm(seed + 1, 9) - .5) * wob * 5, (fbm(seed + 2, 9) - .5) * wob * 5
    x, y = (X + wx) % 1, (Y + wy) % 1
    d, tone, px, py = -np.ones((N, N)), np.zeros((N, N)), np.zeros((N, N)), np.zeros((N, N))
    h = 1 / rows
    for r in range(rows):
        w = []
        while sum(w) < 1: w.append(g.uniform(wmin, wmax))
        w, o = np.array(w) / sum(w), g.uniform()
        e = np.cumsum(np.r_[0, w])
        m = (y >= r * h) & (y < (r + 1) * h)
        u = (x[m] + o) % 1
        i = np.clip(np.searchsorted(e, u, 'right') - 1, 0, len(w) - 1)
        cx, cy = (e[i] + e[i + 1]) / 2, (r + .5) * h
        qx, qy = np.abs(u - cx) - w[i] / 2 + gap / 2 + rnd, np.abs(y[m] - cy) - h / 2 + gap / 2 + rnd
        d[m] = rnd - np.hypot(np.maximum(qx, 0), np.maximum(qy, 0)) - np.minimum(np.maximum(qx, qy), 0)
        tone[m], px[m], py[m] = g.uniform(size=len(w))[i], (u - cx) / w[i] * 2, (y[m] - cy) / h * 2
    return d, tone, px, py
def save(k, c, h, rough, depth):  # c: brightness or colour, h: height in parts of the picture's width
    c = np.asarray(c)
    if c.ndim == 2: c = np.repeat(c[..., None], 3, 2)
    dx, dy = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * N / 2 * depth, (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * N / 2 * depth
    l = np.sqrt(dx * dx + dy * dy + 1)
    o = np.dstack([.5 - dx / l * .5, .5 + dy / l * .5, np.broadcast_to(rough, (N, N))])
    Image.fromarray((np.clip(c, 0, 1) * 255 + .5).astype(np.uint8)).resize((768, 768), Image.LANCZOS).save(OUT + 'p' + k + '_c.jpg', quality=84)
    Image.fromarray((np.clip(o, 0, 1) * 255 + .5).astype(np.uint8)).resize((768, 768), Image.LANCZOS).save(OUT + 'p' + k + '_n.jpg', quality=82, subsampling=0)
    print(k, (c ** 2.2).mean((0, 1)).round(2))
def hue(v, t, warm=(1.03, 1, .95), cool=(.95, .98, 1.05)):  # t 0..1: cool to warm
    return v[..., None] * (np.array(cool) + (np.array(warm) - np.array(cool)) * t[..., None])

def masonry(k, d, tone, py, joint, lo, edge, depth, seed, round_=.012):  # stones with a light upper and a dark lower edge
    inside, b = ss(0, .004, d), np.exp(-np.maximum(d, 0) / .006)
    v = lo + (1 - lo) * tone + (daub(seed, 5) - .5) * .09
    v += b * (np.where(py < 0, 1, -1.1) * ss(.55, .9, np.abs(py))) * edge
    save(k, hue(joint * (1 - inside) + v * inside, .35 + .4 * tone + .25 * daub(seed + 3, 3)), ss(0, round_, d) * .006 + inside * tone * .001, .85, depth)

def brush(a, r):  # Kuwahara filter: every spot takes the calmest of the four squares around it, which looks like brush strokes
    H, W, C = a.shape
    p = np.pad(np.dstack([a, a.mean(-1) ** 2]), ((2 * r, 2 * r), (2 * r, 2 * r), (0, 0)), 'wrap')
    p[:2 * r], p[-2 * r:] = p[2 * r], p[-2 * r - 1]
    q = np.pad(p.cumsum(0).cumsum(1), ((1, 0), (1, 0), (0, 0)))
    n = r + 1
    m = (q[n:, n:] - q[:-n, n:] - q[n:, :-n] + q[:-n, :-n]) / n / n  # means of all squares
    part = [m[r + dy:r + dy + H, r + dx:r + dx + W] for dy in (0, r) for dx in (0, r)]
    var = np.stack([k[..., -1] - k[..., :-1].mean(-1) ** 2 for k in part])
    w = 1 / (var + 1e-5) ** 4
    return sum(k[..., :-1] * (v / w.sum(0))[..., None] for k, v in zip(part, w))
def sky():  # the clouds of one of the sky photos (CC0, see make.py), brushed over. Red: how much cloud, green: how lit; the game adds the colours of each map's sky
    a = np.asarray(Image.open(OUT + 'sky1.jpg').resize((2048, 512), Image.LANCZOS), float) / 255
    b = (a[..., 2] - a[..., 0]) / a.max(-1)
    lum = a.mean(-1)
    v = np.arange(512)[:, None] / 512
    c = 1 - ss(.1, .3, b - .1 * np.exp(-v / .05))
    lo = np.asarray(Image.fromarray((lum * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(50)), float) / 255
    l = np.clip(.62 + (lum - lo) * 2.6 + (lum - .55) * .5, 0, 1)
    o = brush(brush(np.dstack([c, l]), 6), 4)
    o = np.dstack([np.asarray(Image.fromarray((np.clip(o[..., i], 0, 1) * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(1.5)), float) / 255 for i in (0, 1)])
    Image.fromarray((np.clip(np.dstack([o[..., 0], o[..., 1], 0 * v + 0 * c]), 0, 1) * 255).astype(np.uint8)).save(OUT + 'psky.jpg', quality=88)

if __name__ == '__main__':
    sky()
    d, t, _, py = stones(1, 8, .13, .27, .012, .012)
    masonry('sandblk', d, t, py, .93, .84, .09, 1.1, 10)
    d, t, _, py = stones(2, 9, .1, .17, .014, .022, .006)
    masonry('pave', d, t, py, .74, .86, .07, 1.2, 20, .02)
    # painted brick: the wall is one colour, only relief and a few worn stones show
    d, t, _, py = stones(3, 9, .2, .24, .01, .008)
    worn = ss(.55, .7, fbm(33, 3))
    v = .93 + (daub(30, 4) - .5) * .06 + np.exp(-np.maximum(d, 0) / .008) * np.where(py < 0, .05, -.07) * ss(.5, .9, np.abs(py)) - (1 - ss(0, .004, d)) * .07 - worn * (.05 + .12 * t) * ss(0, .004, d)
    save('brick', hue(v, .5 + .3 * daub(31, 3) - .2 * worn), ss(0, .01, d) * .004, .85, 1)
    # plaster: broad strokes, a corner here and there where the bricks show through
    d, t, _, py = stones(4, 22, .075, .09, .005, .004, .003)
    bare = ss(.71, .73, fbm(43, 3) + (fbm(44, 30) - .5) * .1)
    lip = np.exp(-((bare - .3) / .22) ** 2)
    v = (.94 + (daub(40, 3) - .5) * .06) * (1 - bare) + (.72 + .16 * t - (1 - ss(0, .002, d)) * .12) * bare + lip * .05
    save('plaster', hue(v, .55 + .3 * daub(41, 2) + .3 * bare), (1 - bare) * .004 + bare * ss(0, .008, d) * .002, .85, 1)
    # concrete: one cast panel per picture, chamfered seam, a rivet near each corner
    e = np.minimum(np.minimum(X, 1 - X), np.minimum(Y, 1 - Y))
    up, lf = Y < .5, np.abs(X - .5) < np.abs(Y - .5)
    rx, ry = np.minimum(X, 1 - X) - .045, np.minimum(Y, 1 - Y) - .045
    riv = 1 - ss(.006, .009, np.hypot(rx, ry))
    v = .94 + (daub(50, 2) - .5) * .07 + (daub(51, 9, 3) - .5) * .025 - (1 - ss(.002, .005, e)) * .3 + np.exp(-((e - .011) / .004) ** 2) * np.where(lf, np.where(up, .05, -.06), .015) - riv * .12
    save('concrete', hue(v, .45 + .3 * daub(52, 2)), ss(.002, .012, e) * .006 + riv * .002, .8, .8)
    # asphalt: big smooth slabs, two by two, with scuffs
    e = np.minimum(np.minimum(X * 2 % 1, 1 - X * 2 % 1), np.minimum(Y * 2 % 1, 1 - Y * 2 % 1)) / 2
    slab = np.array([[.0, .035], [.045, .015]])[(Y * 2).astype(int) % 2, (X * 2).astype(int) % 2]
    v = .93 - slab + (daub(60, 3) - .5) * .09 - (1 - ss(.0015, .004, e)) * .2 + np.exp(-((e - .007) / .003) ** 2) * .04
    save('asphalt', hue(v, .35 + .4 * daub(62, 2)), ss(.001, .008, e) * .003, .8, .8)
    # sand: drifts
    n = fbm(70, 2, 2.2)
    w = np.sin((Y * 7 + n * 3) * 2 * np.pi) * ss(.4, .7, fbm(71, 2))
    save('sand', hue(.93 + (daub(72, 2) - .5) * .06 + w * .012, .5 + .3 * daub(73, 2)), w * .0006 + n * .002, .9, 1)
    # planks: six boards with a few long strokes of grain
    b = Y * 6
    i, f = b.astype(int) % 6, b % 1
    e, tone = np.minimum(f, 1 - f) / 6, np.array([.1, .55, .3, .9, .2, .7])[i]
    g = np.random.default_rng(8)
    gr = np.stack([fbm(80 + j, 2, 2) for j in range(3)])[i % 3, np.arange(N)[:, None], np.arange(N)[None]]
    grain = ss(.75, .95, np.sin((f * 5 + gr * 5 + tone * 9) * 2 * np.pi))
    end = np.abs((X + np.array([.1, .62, .35, .83, .5, .22])[i]) % 1 - .5)
    v = .8 + .15 * tone - grain * .07 + (daub(83, 5) - .5) * .05 - (1 - ss(.002, .006, e)) * .3 + np.exp(-((e - .01) / .004) ** 2) * np.where(f < .5, .08, -.08) - (1 - ss(.001, .003, end)) * .25
    save('wood', hue(v, .5 + .3 * tone), ss(0, .012, e) * .006 * ss(0, .006, end) + grain * -.0006, .75, 1)
    # corrugated sheet, also the roof tiles: eight ribs
    r = X * 8 % 1
    h = ss(.08, .3, r) * (1 - ss(.7, .92, r))
    v = .8 + .16 * h + np.exp(-((r - .27) / .05) ** 2) * .08 - np.exp(-((r - .02) / .06) ** 2) * .16 - np.exp(-((r - .97) / .06) ** 2) * .1 + (daub(90, 3) - .5) * .05
    save('cont', v, h * .02, .55, .5)
