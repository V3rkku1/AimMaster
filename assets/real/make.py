# Builds the pictures of the Realistic quality level and src/sky.h from Poly Haven downloads (CC0, names in ../weapons/CREDITS.txt).
# python3 make.py DIR: DIR holds <texture>_{d,n,r,a}.jpg (1k: Diffuse, nor_gl, Rough, AO) and <sky>.hdr (4k)
import sys, os
import numpy as np
from PIL import Image, ImageFilter
from concurrent.futures import ProcessPoolExecutor
SRC, OUT = sys.argv[1] + '/', os.path.dirname(os.path.abspath(__file__)) + '/'
# game material: (texture, saturation, brightness, normal strength)
MAT = {'sandblk': ('sandstone_blocks_08', .9, 1, 1.6), 'sand': ('gravelly_sand', .75, 1.15, 1), 'wood': ('raw_plank_wall', .8, .85, 1), 'concrete': ('concrete_layers_02', 1, 1, 1),
       'asphalt': ('asphalt_02', .8, 1, 1), 'brick': ('red_brick', .85, 1, 1), 'pave': ('concrete_pavement', .9, 1, 1), 'plaster': ('white_plaster_02', 1, 1.15, 1), 'cont': ('container_side', 0, 1.4, 1)}
# sky: (panorama, lowest sun height in degrees, sun strength or 0 = measured, picture brightness: what sun + sky together put on the ground)
SKY = [('kloofendal_43d_clear_puresky', 0, 0, 1), ('kloofendal_48d_partly_cloudy_puresky', 0, 0, 1), ('sunflowers_puresky', 0, 0, .95), ('kloofendal_overcast_puresky', 50, .7, .72),
       ('table_mountain_1_puresky', 27, 0, .8), ('kloppenheim_02_puresky', 38, 0, .13)]
AZ = np.arctan2(.3, .55)  # every sun stands in the direction the shadows always had

def mat(k):
    n, sat, br, ns = MAT[k]
    im = lambda m: Image.open(SRC + n + '_' + m + '.jpg').convert('RGB').resize((1024, 1024), Image.LANCZOS)
    g = lambda m: np.asarray(im(m).filter(ImageFilter.GaussianBlur(1.8)) if k == 'asphalt' else im(m), np.float32) / 255  # white chips of the asphalt flicker, its cracks stay
    c = g('d') ** 2.2 * (.35 + .65 * g('a')[..., :1]) * br
    l = c.mean(-1, keepdims=True)
    c = np.clip(l + (c - l) * sat, 0, 1) ** (1 / 2.2)
    v = g('n') * 2 - 1
    v[..., :2] *= ns
    v /= np.linalg.norm(v, axis=-1, keepdims=True)
    o = np.dstack([v[..., 0] * .5 + .5, v[..., 1] * .5 + .5, g('r')[..., 0]])
    Image.fromarray((c * 255 + .5).astype(np.uint8)).save(OUT + k + '_c.jpg', quality=84)
    Image.fromarray((np.clip(o, 0, 1) * 255 + .5).astype(np.uint8)).save(OUT + k + '_n.jpg', quality=82, subsampling=0)
    return k, (c ** 2.2).mean((0, 1)).round(3).tolist()

def rgbe(p):  # Radiance .hdr, run-length coded
    a = open(p, 'rb').read()
    i = a.index(b'\n\n') + 2
    j = a.index(b'\n', i)
    r = a[i:j].split()
    h, w, k = int(r[1]), int(r[3]), j + 1
    o = np.zeros((h, 4, w), np.uint8)
    for y in range(h):
        k += 4
        for c in range(4):
            x, row = 0, o[y, c]
            while x < w:
                n = a[k]
                k += 1
                if n > 128: row[x:x + n - 128], k, x = a[k], k + 1, x + n - 128
                else: row[x:x + n], k, x = np.frombuffer(a, np.uint8, n, k), k + n, x + n
    o = o.transpose(0, 2, 1).astype(np.float32)
    return o[..., :3] * np.exp2(o[..., 3:] - 136)

def sky(i):
    n, low, force, level = SKY[i]
    im = rgbe(SRC + n + '.hdr')
    h, w, _ = im.shape
    lum = im @ np.array([.21, .72, .07], np.float32)
    th, ph = (np.arange(h) + .5) / h * np.pi, (np.arange(w) + .5) / w * 2 * np.pi
    sa = (np.sin(th) * (np.pi / h) * (2 * np.pi / w))[:, None]
    up = lum[:h // 2]
    y, x = np.nonzero(up > np.percentile(up, 99.99))
    wt = up[y, x]
    el, az = 90 - (np.average(y, weights=wt) + .5) / h * 180, np.average(x, weights=wt) / w
    cut = min(20, 12 * np.median(up)) if up.max() > 100 else 1e9  # brighter than this is the sun itself
    sun = (np.maximum(im - im * np.minimum(1, cut / np.maximum(lum, 1e-6))[..., None], 0)[:h // 2] * sa[:h // 2, :, None]).sum((0, 1))
    im *= np.minimum(1, cut / np.maximum(lum, 1e-6))[..., None]
    im = np.roll(im, int(round(((AZ / (2 * np.pi) + .5) % 1 - az) * w)), 1)  # u = atan2(z, x) / 2pi + 0.5
    e = max(el, low) * np.pi / 180
    skyE = (im[:h // 2] * (np.cos(th[:h // 2])[:, None] * sa[:h // 2])[..., None]).sum((0, 1))
    if force: sun = skyE * force / np.sin(e)
    k = 1.9 * level / float((sun * np.sin(e) + skyE) @ np.array([.21, .72, .07]))
    im, sun, skyE = im * k, sun * k, skyE * k
    ground = (sun * np.sin(e) + skyE) / np.pi * np.array([.24, .22, .19]) * .55  # light the ground throws back, half of it in shade
    im[h // 2:] = ground
    # ambient light as nine spherical harmonics, already convolved with the cosine
    d = np.stack(np.broadcast_arrays((np.sin(th)[:, None] * np.cos(ph - np.pi)), np.cos(th)[:, None], (np.sin(th)[:, None] * np.sin(ph - np.pi))), -1)
    X, Y, Z = d[..., 0], d[..., 1], d[..., 2]
    B = [.282095 + 0 * X, .488603 * Y, .488603 * Z, .488603 * X, 1.092548 * X * Y, 1.092548 * Y * Z, .315392 * (3 * Z * Z - 1), 1.092548 * X * Z, .546274 * (X * X - Y * Y)]
    A = [np.pi] + [2 * np.pi / 3] * 3 + [np.pi / 4] * 5
    sh = [((im * (b * sa)[..., None]).sum((0, 1)) * a * c / np.pi) for b, a, c in zip(B, A, [.282095, .488603, .488603, .488603, 1.092548, 1.092548, .315392, 1.092548, .546274])]
    fog = im[int(h * .44):int(h * .49)].mean((0, 1))
    t = im[:h // 2][::-1]  # the upper half, horizon first
    t = np.asarray(t, np.float32)
    enc = (t / (1 + t)) ** (1 / 2.2)
    enc += (np.random.default_rng(1).random(enc.shape[:2])[..., None] - .5) / 255  # no bands in clear skies
    Image.fromarray((np.clip(enc, 0, 1) * 255 + .5).astype(np.uint8)).save(OUT + 'sky%d.jpg' % i, quality=86)
    v = lambda a: '{' + ', '.join('%.4ff' % q for q in a) + '}'
    print(n, 'sun height %.0f, sun %.2f sky %.2f' % (el, sun.mean(), skyE.mean()))
    return '    {%s, %s, %s, {%s}}, // %s' % (v([np.cos(e) * np.cos(AZ), np.sin(e), np.cos(e) * np.sin(AZ)]), v(sun), v(fog), ', '.join(v(s) for s in sh), n)

if __name__ == '__main__':
    with ProcessPoolExecutor(4) as ex:
        s = list(ex.map(sky, range(len(SKY))))
        for r in ex.map(mat, MAT): print(*r)
    open(OUT + '../../src/sky.h', 'w').write('// made by assets/real/make.py from the sky photos: sun direction, sun light, haze colour, ambient light (spherical harmonics)\n'
        'static const struct { float dir[3], sun[3], fog[3], sh[9][3]; } SKIES[%d] = {\n%s\n};\n' % (len(s), '\n'.join(s)))
