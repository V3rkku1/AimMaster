#!/usr/bin/env python3
"""Makes gun_*.ogg and fx.ogg + src/fx.h. Usage: make.py <folder of "Prepared SFX Library"> [preview folder for wav copies]   |   make.py nades | fx  (only those)
Gun sounds are cut from The Free Firearm Sound Library (CC0), everything in fx.ogg is synthesized here.
A gun file is 4 equal slots: three takes from close by, then one from far away. Needs numpy, scipy, soundfile."""
import os, sys
import numpy as np
import soundfile as sf
from scipy.signal import butter, sosfilt, resample_poly

SR, OUT = 44100, os.path.dirname(os.path.abspath(__file__))
rng = np.random.default_rng(7)
T = lambda s: np.arange(round(s * SR)) / SR
def flt(x, kind, f, order=2): return sosfilt(butter(order, np.array(f) / (SR / 2), kind, output='sos'), x, axis=0)
def noise(s): return rng.standard_normal(round(s * SR))
def fit(x, n): return np.concatenate([x, np.zeros((max(0, n - len(x)),) + x.shape[1:])])[:n]
def fade(x, a=.001, b=.05):
    n, k = len(x), min(int(b * SR), len(x)); e = np.ones(n); e[:max(1, int(a * SR))] = np.linspace(0, 1, max(1, int(a * SR))); e[n - k:] *= np.cos(np.linspace(0, np.pi / 2, k)) ** 2
    return x * (e[:, None] if x.ndim > 1 else e)
def mix(*layers):  # (sound, start in s, gain)
    n = max(int(t * SR) + len(x) for x, t, g in layers); o = np.zeros(n)
    for x, t, g in layers: i = int(t * SR); o[i:i + len(x)] += x * g
    return o
def modal(s, parts, hit=.0):  # struck metal: (frequency, decay in 1/s, level)
    t = T(s); o = sum(a * np.sin(2 * np.pi * f * t + rng.uniform(0, 6)) * np.exp(-d * t) for f, d, a in parts)
    return fade(o + hit * noise(s) * np.exp(-t * 900), .0005, .02)
def pitch(x, k): n = int(len(x) / k); p = np.arange(n) * k; return np.stack([np.interp(p, np.arange(len(x)), x[:, c]) for c in range(2)], 1)

# ---------- guns ----------
def cut(name, at, s, k=1.0):  # one shot: from 4 ms before the bang (found within 0.2 s of `at`)
    d, r = sf.read(os.path.join(sys.argv[1], name + '.wav'), start=max(0, int((at - .2) * 96000)), frames=int((s * k + .6) * 96000), always_2d=True)
    x = resample_poly(d, 147, 320, axis=0); m = np.abs(x).max(1)
    i = int(np.argmax(m[:int(.45 * SR)] > .3 * m[:int(.45 * SR)].max()))
    x = x[max(0, i - 60):]
    return fit(pitch(x, k) if k != 1 else x, int(s * SR))
def body(s, f0, f1, d): t = T(s); return np.sin(2 * np.pi * np.cumsum(f1 + (f0 - f1) * np.exp(-t * 28)) / SR) * np.exp(-t * d)  # the thump small microphones miss
def shot(x, sub, f0, drive, crack, tail):
    """x: recording. sub: thump level, f0: its start pitch, drive: density, crack: first milliseconds louder, tail: how fast it dies (1/s)"""
    n = len(x); t = np.arange(n) / SR; x = flt(x / np.abs(x).max(), 'highpass', 45)
    e = np.sqrt(flt(np.abs(x).max(1) ** 2, 'lowpass', 60, 1).clip(1e-9)); x = x * ((e / e.max() + .02) ** -.45)[:, None]  # compressed: the quiet body after the blast comes up
    x = x + .25 * flt(x, 'bandpass', [90, 300]) + .5 * flt(x, 'highpass', 3000)
    x *= ((1 + crack * np.exp(-t / .006)) * np.exp(-np.maximum(t - .05, 0) * tail))[:, None]
    gas = np.stack([flt(noise(n / SR), 'bandpass', [220, 3800], 1) for _ in range(2)], 1); gas *= (np.exp(-t * (14 + 2.5 * tail)) * (1 - np.exp(-t * 500)))[:, None] / 3  # fills the hole the open field leaves between blast and echo
    b = body(n / SR, f0, 50, 24) * (1 - np.exp(-t * 400)); x = x / np.abs(x).max() + .42 * np.roll(gas, 60, 0) + .15 * sub * np.roll(b, 60)[:, None]
    x = np.tanh(x * drive) / np.tanh(drive)
    return fade(x, .0005, .12)
def hushed(x, k, clack):  # a silencer: the crack is gone, gas and the action stay
    n = len(x); t = np.arange(n) / SR; x = x / np.abs(x).max()
    y = flt(x, 'lowpass', 950, 3) * np.exp(-t * 16)[:, None] * 1.5
    p = flt(noise(n / SR), 'bandpass', [700, 5200]) * np.exp(-t * 34) * (1 - np.exp(-t * 700)); y += np.stack([p, np.roll(p, 9)], 1) * .75
    c = fit(mix((modal(.07, [(1850 * k, 90, .5), (3120 * k, 120, .4), (5400 * k, 160, .3)], .5), .028, clack), (modal(.07, [(1500 * k, 80, .5), (2700 * k, 110, .4)], .4), .058, clack * .8)), n)
    y += c[:, None] + .32 * body(n / SR, 120, 60, 34)[:, None]
    y = np.tanh(y * 1.5)
    return fade(y / np.abs(y).max(), .0005, .1)
BANDS = np.array([20, 120, 300, 1000, 4000, 20000])
def balance(x, want):  # moves the weight of the first 0.2 s to these shares (%) of the five bands: what headphones and small speakers play is what you feel
    n = len(x); m = int(.2 * SR); q = np.fft.rfftfreq(m, 1 / SR); mid = np.log(np.sqrt(BANDS[:-1] * BANDS[1:])); lf = np.log(np.maximum(np.fft.rfftfreq(n, 1 / SR), 10))
    for _ in range(6):
        p = (np.abs(np.fft.rfft(x[:m], axis=0)) ** 2).sum(1); have = np.array([p[(q >= a) & (q < b)].sum() for a, b in zip(BANDS, BANDS[1:])]) / p.sum() * 100
        g = np.clip(np.sqrt(np.array(want) / np.maximum(have, .1)), .4, 2.5)
        x = np.fft.irfft(np.fft.rfft(x, axis=0) * np.exp(np.interp(lf, mid, np.log(g)))[:, None], n, axis=0)
    return x
def punch(x, want, f, thock, crack, mech, drive, tail):
    """x: the shot so far. f: pitch of the knock you feel, thock and crack: how much of it and of the snap in front, mech: pitch of the bolt (0: none), tail: how soon it is quiet again (1/s)"""
    n = len(x); t = T(n / SR)[:n]; x = x / np.abs(x).max() * np.exp(-np.maximum(t - .03, 0) * tail)[:, None]
    k = np.sin(2 * np.pi * np.cumsum(f * (1 + 1.3 * np.exp(-t * 70))) / SR); k = np.tanh(2.2 * (k + .35 * k ** 2)) * np.exp(-t * 27) * (1 - np.exp(-t * 900))
    c = np.stack([flt(noise(n / SR)[:n], 'bandpass', [1500, 9500], 1) for _ in range(2)], 1); c *= (np.exp(-t * 210) + .22 * np.exp(-t * 48))[:, None]
    y = x + thock * .5 * k[:, None] + crack * c / np.abs(c).max()
    if mech: y += fit(mix((modal(.09, [(mech, 60, .5), (mech * 1.73, 85, .4), (mech * 2.9, 130, .25)], .4), .036, .16), (modal(.08, [(mech * 1.31, 70, .5), (mech * 2.2, 100, .3)], .3), .068, .11)), n)[:, None]
    y = balance(np.tanh(y / np.abs(y).max() * drive), want)
    y = np.tanh(1.6 * y / np.abs(y).max())
    return fade(y / np.abs(y).max(), .0003, .12)
def far(x, lp): x = x / np.abs(x).max(); x = flt(x, 'highpass', 60); x = flt(x, 'lowpass', lp, 1) + .4 * flt(x, 'lowpass', 300); x = np.tanh(x / np.abs(x).max() * 1.8); return fade(x, .002, .3)
def level(x, db):  # driven into a soft limit until the first 150 ms are this loud, so every gun sits where it should
    x = x / np.abs(x).max(); lo, hi = .02, 30
    for _ in range(18): g = (lo * hi) ** .5; y = np.tanh(x * g); lo, hi = (lo, g) if 20 * np.log10(np.sqrt((flt(y, 'highpass', 150)[:int(.15 * SR)] ** 2).mean())) > db else (g, hi)
    return y * .9
A = 'AK-47/C_'; S = .9
LOUD, QUIET, HEAVY = (12, 29, 21, 27, 11), (7, 25, 30, 27, 11), (20, 31, 18, 22, 9)
FEEL = {  # what punch() makes of it: shares of the bands, knock, crack, bolt, drive, tail
    'ak': (LOUD, 165, 1.0, .7, 1150, 1.8, 7), 'm4': (LOUD, 190, .8, .8, 1700, 1.7, 9), 'vandal': (LOUD, 150, 1.2, .8, 980, 2.0, 9), 'stag': (LOUD, 160, 1.1, .9, 1300, 1.9, 7), 'pistol': (LOUD, 230, .7, .8, 2100, 1.6, 11),
    'sheriff': (HEAVY, 150, 1.2, 1.0, 0, 2.0, 7), 'deagle': (HEAVY, 155, 1.2, .9, 1500, 2.0, 7), 'awp': (HEAVY, 120, 1.4, 1.0, 0, 2.2, 3.2), 'heron': (HEAVY, 112, 1.5, 1.0, 0, 2.3, 3.4), 'kestrel': (HEAVY, 150, 1.1, 1.0, 0, 1.9, 5),
    'breaker': (HEAVY, 130, 1.3, .7, 0, 2.1, 6), 'pump': (HEAVY, 135, 1.2, .7, 0, 2.0, 6), 'smg': (QUIET, 230, .7, .35, 1900, 1.6, 9), 'hush': (QUIET, 185, 1.0, .4, 1550, 1.8, 9), 'moth': (QUIET, 260, .7, .35, 2300, 1.6, 10),
    'finch': (LOUD, 245, .7, .8, 2300, 1.6, 12), 'hornet': (LOUD, 270, .6, .8, 2600, 1.6, 14), 'rook': (LOUD, 185, 1.0, .8, 1500, 1.8, 9), 'stub': (HEAVY, 160, 1.1, .8, 0, 1.9, 9), 'gnat': (LOUD, 250, .6, .8, 2200, 1.7, 13),
    'mastiff': (LOUD, 175, 1.0, .8, 1400, 1.9, 9), 'bastion': (LOUD, 140, 1.2, .9, 1100, 1.9, 7), 'ram': (LOUD, 155, 1.0, .7, 900, 1.9, 9), 'tusk': (HEAVY, 135, 1.1, .8, 760, 2.0, 9), 'gavel': (HEAVY, 145, 1.2, .7, 1000, 2.0, 8), 'lynx': (HEAVY, 135, 1.2, 1.0, 0, 2.0, 4.5),
}
GUNS = {  # near takes (file, second, pitch), far take, then sub, f0, drive, crack, tail, loudness
    'ak':      ([(A + '28P', .61, 1), (A + '28P', 3.25, .99), (A + '28P', 6.02, 1.01)], (A + '34P', 5.25, 1), (.75, 120, 1.7, .5, 5.5), -13),
    'm4':      ([('AR-15/D_32P', .70, 1), ('AR-15/D_32P', 5.64, 1.0), ('AR-15/D_32P', .70, 1.035)], ('AR-15/D_24P', 4.02, 1), (.5, 140, 1.6, .7, 6.5), -14),
    'vandal':  ([('SKS/U_14P', 3.57, .94), ('SKS/U_14P', 6.75, .95), ('SKS/U_14P', 10.21, .93)], ('SKS/U_14P', 13.29, .9), (.95, 130, 2.0, .5, 7), -12.5),
    'stag':    ([('Marlin 336/I_22P', .74, 1), ('Marlin 336/I_22P', 7.0, 1.02), ('Marlin 336/I_22P', .74, .97)], ('Marlin 336/I_17P', 6.84, 1), (.9, 110, 1.8, .6, 5), -12),
    'pistol':  ([('Walther PPQ/X_39P', 1.40, 1), ('Walther PPQ/X_39P', 6.44, 1), ('Walther PPQ/X_39P', 10.66, 1)], ('Walther PPQ/X_31P', 5.24, 1), (.45, 160, 1.6, .6, 9), -15),
    'sheriff': ([('Smith & Wesson 642/V_27P', .80, .84), ('Smith & Wesson 642/V_27P', 6.21, .85), ('Smith & Wesson 642/V_27P', .80, .87)], ('Smith & Wesson 642/V_22P', 5.5, .85), (.75, 110, 2.1, .8, 5.5), -11.5),
    'deagle':  ([('Model 1894/L_23P', .57, .95), ('Model 1894/L_23P', 4.12, .95), ('Model 1894/L_23P', .57, .98)], ('Model 1894/L_17P', 4.36, .92), (1.0, 115, 2.1, .9, 6), -11.5),
    'awp':     ([('Tikka/W_29P', .57, .9), ('Tikka/W_29P', 5.66, .9), ('Tikka/W_29P', .57, .93)], ('Tikka/W_24P', 5.37, .9), (1.2, 95, 2.2, .8, 2.6), -10.5),
    'heron':   ([('1917/B_24P', 1.30, .86), ('1917/B_24P', 6.73, .86), ('1917/B_24P', 1.30, .89)], ('1917/B_16P', 5.97, .86), (1.3, 90, 2.3, .8, 2.8), -10.5),
    'kestrel': ([('Mosin Nagant/M_21P', 1.03, 1), ('Mosin Nagant/M_21P', 5.01, 1), ('Mosin Nagant/M_21P', 9.15, 1)], ('Mosin Nagant/M_26P', 6.10, 1), (.8, 115, 1.9, .8, 4), -12),
    'breaker': ([('Nova/O_21P', .43, .92), ('Nova/O_21P', 3.46, .92), ('Nova/O_21P', .43, .95)], ('Nova/O_17P', 3.70, .9), (1.2, 95, 2.2, .4, 4.5), -11),
    'pump':    ([('Mossberg/N_30P', 1.69, 1), ('Mossberg/N_30P', 4.96, 1), ('Mossberg/N_30P', 1.69, .96)], ('Mossberg/N_26P', 4.57, 1), (1.1, 100, 2.1, .4, 4.5), -11),
    'smg':     ([('Carl Gustav M45/G_31P', .31, 1), ('Carl Gustav M45/G_31P', 3.50, 1), ('Carl Gustav M45/G_31P', 6.72, 1)], ('Carl Gustav M45/G_20P', 5.26, 1), None, -18),
    'hush':    ([('AR-15/D_32P', .70, .9), ('AR-15/D_32P', 5.64, .9), ('AR-15/D_32P', .70, .93)], ('AR-15/D_24P', .54, .85), None, -17),
    'moth':    ([('Ruger Mark III/R_35P', .48, .85), ('Ruger Mark III/R_35P', 4.48, .85), ('Ruger Mark III/R_35P', .48, .89)], ('Ruger Mark III/R_30P', 3.87, .8), None, -19),
    'finch':   ([('Bersa/F_47P', .33, 1.04), ('Bersa/F_47P', 4.40, 1.04), ('Bersa/F_47P', .33, 1.07)], ('Bersa/F_41P', 4.8, 1), (.4, 170, 1.6, .6, 9), -15.5),
    'hornet':  ([('Ruger Single Six/S_14P', .66, .9), ('Ruger Single Six/S_14P', 5.45, .9), ('Ruger Single Six/S_14P', .66, .93)], ('Ruger Single Six/S_11P', 4.91, .9), (.4, 180, 1.7, .6, 10), -15.5),
    'rook':    ([('1911/A_42P', .94, 1), ('1911/A_42P', 5.0, 1), ('1911/A_42P', .94, 1.03)], ('1911/A_34P', 6.65, 1), (.7, 130, 1.8, .7, 7), -13),
    'stub':    ([('Model 12/K_22P', .84, 1.12), ('Model 12/K_22P', 7.44, 1.12), ('Model 12/K_22P', .84, 1.16)], ('Model 12/K_17P', 7.05, 1.1), (.9, 110, 2, .5, 7), -12),
    'gnat':    ([('PPSh/P_30P', .96, 1.1), ('PPSh/P_30P', 4.38, 1.1), ('PPSh/P_30P', 8.24, 1.1)], ('PPSh/P_32P', 4.44, 1.1), (.4, 170, 1.6, .6, 10), -15.5),
    'mastiff': ([('AR-15/D_32P', .70, .9), ('AR-15/D_32P', 5.64, .9), ('AR-15/D_32P', .70, .93)], ('AR-15/D_24P', 4.02, .9), (.6, 130, 1.8, .7, 7), -13.5),
    'bastion': ([('Savage 10 .300 Blackout/T_27P', .95, .95), ('Savage 10 .300 Blackout/T_27P', 4.96, .95), ('Savage 10 .300 Blackout/T_27P', .95, .98)], ('Savage 10 .300 Blackout/T_17P', 4.25, .95), (.9, 115, 1.9, .7, 6), -12),
    'ram':     ([('SKS/U_14P', 3.57, 1.04), ('SKS/U_14P', 6.75, 1.05), ('SKS/U_14P', 10.21, 1.03)], ('SKS/U_19P', 8.01, 1), (.7, 125, 1.9, .5, 8), -13),
    'tusk':    ([('1917/B_24P', 1.30, 1.08), ('1917/B_24P', 6.73, 1.08), ('1917/B_24P', 1.30, 1.11)], ('1917/B_16P', 5.97, 1.05), (.9, 110, 2, .5, 8), -12.5),
    'gavel':   ([('CD/H_21P', .46, 1), ('CD/H_21P', 3.07, 1), ('CD/H_21P', .46, 1.03)], ('CD/H_16P', 4.11, 1), (1, 105, 2, .4, 6), -11.5),
    'lynx':    ([('Arisaka/E_25P', .52, .95), ('Arisaka/E_25P', 4.03, .95), ('Arisaka/E_25P', .52, .98)], ('Arisaka/E_18P', 4.48, .95), (1, 105, 2, .8, 4), -11.5),
}
def guns():
    out = {}
    for g, (near, fr, p, db) in GUNS.items():
        s = 1.4 if g in ('awp', 'heron') else 1.1 if g == 'lynx' else S
        k = {'hush': 1, 'moth': 1.25, 'smg': 1.12}.get(g)
        x = [level(punch(shot(cut(n, a, s, q), *p) if p else hushed(cut(n, a, s, q), k, .5), *FEEL[g]), db) for n, a, q in near]
        f = level(far(cut(fr[0], fr[1], s, fr[2]), 900 if k else 2600), -17 - (9 if k else 0))
        out[g] = np.concatenate(x + [f])
    return out

# ---------- everything else ----------
def ring(f, d, s=.5): return modal(s, [(f, d, .6), (f * 2.76, d * 1.7, .28), (f * 5.4, d * 2.6, .12)])
def chord(fs, s, a, d, bright=5):  # a soft brass-like swell: a few detuned saws through a closing filter
    t = T(s); o = sum(np.sin(2 * np.pi * f * k * t * (1 + dt)) / k * np.exp(-t * k / bright) for f in fs for k in range(1, 9) for dt in (-.0022, .0019))
    return fade(o / len(fs) * (1 - np.exp(-t / a)) * np.exp(-t * d), .002, .25)
def bounce(k):  # brass on concrete: three or four hits, closer and quieter each time
    hs, t, g = [], 0, 1
    for i in range(4): hs.append((modal(.16, [(f * k * rng.uniform(.985, 1.015), rng.uniform(26, 48), a) for f, a in ((3150, .5), (4870, .4), (7230, .3), (9900, .18))], .5), t, g)); t += .11 * g ** .5; g *= rng.uniform(.4, .6)
    return mix(*hs)
def whiz(lo, hi):  # a bullet close to your ear: a snap, then air falling in pitch
    s = .34; t = T(s); f = lo + (hi - lo) / (1 + np.exp((t - .05) * 60)); n = noise(s); y = np.zeros(len(t)); b0 = b1 = 0.
    for i in range(len(t)):  # swept resonator
        w = 2 * np.sin(np.pi * f[i] / SR); h = n[i] - b0 - .35 * b1; b1 += w * h; b0 += w * b1; y[i] = b1
    y /= np.abs(y).max(); return fade(y * (1 - np.exp(-t * 300)) * np.exp(-t * 15) + .7 * noise(s) * np.exp(-t * 700), .0003, .1)
def click(f, d, s=.05): return modal(s, [(f, d, .6), (f * 1.52, d * 1.3, .4), (f * 2.41, d * 1.7, .25)], .6)
def boom():
    s = 2.2; t = T(s); lo = flt(noise(s), 'lowpass', 190, 2); lo /= np.abs(lo).max(); hi = flt(noise(s), 'bandpass', [300, 4500]); hi /= np.abs(hi).max()
    cr = np.zeros(len(t));  # falling bits
    for _ in range(46): i = int(rng.uniform(.18, 1.3) * SR); g = click(rng.uniform(900, 3200), rng.uniform(80, 220), .06); cr[i:i + len(g)] += g * rng.uniform(.02, .12) * np.exp(-(i / SR) * 1.6)
    x = 1.5 * lo * np.exp(-t * 3.2) + hi * np.exp(-t * 16) + 1.1 * body(s, 90, 34, 5) + .7 * noise(s) * np.exp(-t * 260) + cr
    return fade(np.tanh(x * 1.7), .0003, .5)
def pop(): s = .9; t = T(s); return fade(np.tanh(1.6 * (noise(s) * np.exp(-t * 42) + .8 * body(s, 210, 70, 22) + .25 * flt(noise(s), 'bandpass', [1500, 7000]) * np.exp(-t * 7))), .0003, .3)
def dink(): return mix((modal(.42, [(2140, 15, .5), (3370, 19, .42), (5120, 25, .3), (7480, 34, .2), (890, 40, .35)], 1.0), 0, 1), (fade(noise(.02) * np.exp(-T(.02) * 260), .0003, .005), 0, .8), (body(.12, 260, 120, 40), 0, .5))
def meaty(): s = .14; t = T(s); return fade(flt(noise(s), 'lowpass', 1100) * 2.2 * np.exp(-t * 55) + .8 * body(s, 190, 85, 38) + .3 * noise(s) * np.exp(-t * 420), .0004, .03)
N = lambda k: 440 * 2 ** (k / 12)
def glass(f, d, s, idx=3.0): t = T(s); return fade(np.sin(2 * np.pi * f * t + idx * np.exp(-t * 22) * np.sin(2 * np.pi * f * 2.01 * t)) * np.exp(-t * d) + .35 * np.sin(2 * np.pi * f * 2.005 * t) * np.exp(-t * d * 1.8), .0005, .08)  # a bright struck note: hard at the front, clean behind
def snap(lo, hi, d, s=.06): x = flt(noise(s), 'bandpass', [lo, hi]); return fade(x / np.abs(x).max() * np.exp(-T(s) * d), .0002, .01)
def air(s, lo, hi): x = flt(noise(s), 'bandpass', [lo, hi]); return fade(x / np.abs(x).max() * (T(s) / s) ** 3, .005, .006)  # sucked in, up to the hit
def hit(): return mix((snap(1400, 5200, 130), 0, 1.0), (body(.1, 230, 110, 60), 0, .45), (snap(300, 1200, 70, .09), .002, .8))  # your bullet landed
def kill(i):  # one more in the row: a note higher, a layer more
    r = [0, 3, 5, 7, 10][i]
    o = [(snap(2200, 9000, 70), 0, .8), (body(.3, 170, 52, 15), 0, .8), (glass(N(-4 + r), 9 - i, .6), .012, .6), (glass(N(3 + r), 8 - i, .8), .055, .42)]
    if i > 1: o += [(glass(N(8 + r), 7 - i, .9), .10, .3)]
    if i > 2: o += [(ring(N(20 + r), 6, .8), .10, .14), (chord([N(-28 + r), N(-21 + r)], .9, .01, 3.5, 4), .01, .35)]
    return mix(*o)
def ace():  # all five: four notes run up, everything lands on a chord that rings out in three echoes
    o = [(kill(4), 0, .7), (air(.36, 500, 6000), .06, .5)] + [(glass(N(k), 7, .7), .06 + .09 * i, .4 + .06 * i) for i, k in enumerate((-4, 3, 8, 11))]
    h = .42
    o += [(body(1.2, 120, 34, 4), h, 1.3), (snap(1500, 9000, 9, .9), h, .3), (chord([N(-28), N(-16), N(-9), N(-1)], 2.6, .008, 1.1, 7), h, 1.1), (chord([N(3), N(8), N(11)], 2.2, .02, 1.6, 5), h + .02, .5)]
    o += [(glass(N(20), 3.2, 1.6, 1.5), h + .17 * i, .34 * .55 ** i) for i in range(4)] + [(glass(N(27), 3.5, 1.4, 1.2), h + .08 + .17 * i, .2 * .55 ** i) for i in range(4)]
    return np.tanh(mix(*o) * 1.1)
def alone(): return mix((np.tanh(3 * body(.9, 88, 44, 6)), 0, .6), (np.tanh(3 * body(.7, 80, 42, 7)), .24, .42), (chord([N(-28), N(-27)], 1.8, .15, 1.7, 2.5), .05, .45), (glass(N(-4), 2.6, 1.6, .8), .05, .12))  # nobody left but you: two heartbeats and a low, uneasy note
def lineup(): return mix((air(.4, 300, 3800), 0, .5), (body(.8, 95, 38, 6), .4, 1.1), (snap(900, 6000, 14, .5), .4, .25), (chord([N(-28), N(-21), N(-14)], 1.9, .01, 1.7, 5), .4, .8), (glass(N(-1), 4, 1.0, 1.5), .4, .22), (glass(N(6), 4, 1.0, 1.5), .55, .18))  # the teams are shown
def rounds(up):
    if up: return mix((chord([N(-21), N(-14), N(-9)], .5, .02, 3), 0, .6), (chord([N(-16), N(-9), N(-4), N(0)], 1.9, .02, 1.6), .22, .8), (ring(N(12), 2.6, 1.7), .22, .16), (ring(N(19), 3.2, 1.5), .30, .1), (body(.8, 80, 42, 6), .22, .7))
    return mix((chord([N(-19), N(-12), N(-9)], .6, .03, 2.6, 3), 0, .6), (chord([N(-24), N(-17), N(-13)], 2.0, .04, 1.5, 3), .3, .8), (body(.9, 70, 36, 5), .3, .7))
def go(): s = .5; t = T(s); return mix((fade(flt(noise(s), 'bandpass', [400, 3500]) * (t / s) ** 2.5, .01, .02), 0, .35), (chord([N(-17), N(-10), N(-5)], 1.2, .008, 2.8), .48, .7), (body(.6, 95, 45, 8), .48, .8), (ring(N(19), 6, .7), .48, .12))
def beep(): t = T(.12); return fade(np.sin(2 * np.pi * 1960 * t) + .3 * np.sin(2 * np.pi * 3920 * t), .002, .04)
def clack(k, g=.5): return mix((click(1500 * k, 70), 0, 1), (click(980 * k, 60, .07), .004, .8), (fade(noise(.03) * np.exp(-T(.03) * 160), .0003, .01), 0, g))
def brass(): return mix(*[(modal(.22, [(f * rng.uniform(.93, 1.07), rng.uniform(22, 40), a) for f, a in ((2900, .5), (4500, .4), (6700, .3))], .4), rng.uniform(0, .2), rng.uniform(.3, .8)) for _ in range(6)])
FX = {  # name: (sound, peak in dB)
    'HIT': (hit, -12), 'ACE': (ace, -4), 'ALONE': (alone, -8), 'LINEUP': (lineup, -8), 'DINK': (dink, -5), 'MEAT': (meaty, -8), 'KILL1': (lambda: kill(0), -8), 'KILL2': (lambda: kill(1), -8), 'KILL3': (lambda: kill(2), -7.5), 'KILL4': (lambda: kill(3), -7), 'KILL5': (lambda: kill(4), -6.5),
    'BOOM': (boom, -1), 'POP': (pop, -3), 'SHELL1': (lambda: bounce(1), -20), 'SHELL2': (lambda: bounce(1.09), -20), 'SHELL3': (lambda: bounce(.93), -20), 'HULL': (lambda: flt(bounce(.36), 'lowpass', 2600), -20),
    'WHIZ1': (lambda: whiz(900, 5200), -8), 'WHIZ2': (lambda: whiz(700, 4300), -8), 'WHIZ3': (lambda: whiz(1100, 6300), -8),
    'HOVER': (lambda: ring(1480, 90, .05), -34), 'TICK': (lambda: mix((click(2100, 110), 0, 1), (ring(740, 60, .08), 0, .5)), -20), 'NO': (lambda: mix((ring(230, 30, .12), 0, 1), (ring(205, 26, .16), .07, 1)), -18),
    'GO': (go, -8), 'JOIN': (lambda: mix((ring(N(3), 7, .6), 0, 1), (ring(N(10), 6, .7), .1, 1)), -18), 'WIN': (lambda: rounds(1), -7), 'LOSE': (lambda: rounds(0), -8), 'BEEP': (beep, -12), 'DRY': (lambda: clack(1.6, .2), -20), 'ZOOM': (lambda: mix((clack(2.2, .1), 0, 1), (clack(1.9, .1), .045, .7)), -24),
    'RVOPEN': (lambda: mix((clack(.95), 0, 1), (modal(.3, [(1250, 24, .5), (2380, 30, .3)], .1), .02, .3), (brass(), .20, .55)), -11), 'RVLOAD': (lambda: mix((clack(.8), 0, .7), (clack(1.15), .05, 1), (clack(1.4, .2), .13, .6)), -12), 'RVSHUT': (lambda: mix((clack(.7, .8), 0, 1), (click(2600, 60, .09), .035, .5)), -9),
    'EQUIP': (lambda: mix((fade(flt(noise(.17), 'bandpass', [350, 2600]) * np.sin(np.pi * T(.17) / .17) ** 2, .005, .03), 0, .45), (clack(1.05, .3), .085, 1), (clack(1.5, .1), .15, .4)), -17),
    'LAND': (lambda: mix((fade(flt(noise(.2), 'lowpass', 420) * np.exp(-T(.2) * 30), .001, .05), 0, 2.4), (body(.18, 110, 55, 26), 0, .7), (fade(flt(noise(.12), 'bandpass', [900, 4000]) * np.exp(-T(.12) * 60), .001, .03), .012, .35)), -12),
}
# ---------- grenades: nade.ogg, equal slots: pin, bounce, burst into flame, smoke coming out ----------
def pin_out(): return mix((clack(1.9, .3), 0, .5), (modal(.5, [(4150, 16, .5), (6230, 20, .4), (8810, 26, .3)], .3), .05, .55), (fade(flt(noise(.09), 'bandpass', [2500, 9000]) * np.exp(-T(.09) * 40), .001, .03), .03, .35), (modal(.3, [(4460, 24, .4), (7010, 30, .3)], .2), .15, .3))
def clink(): return mix((modal(.3, [(1180, 38, .5), (2050, 46, .5), (3420, 60, .35), (5900, 80, .2)], .9), 0, 1), (body(.12, 240, 110, 45), 0, .7))
def ignite():
    s = 1.3; t = T(s); w = flt(noise(s), 'lowpass', 900, 2); w /= np.abs(w).max(); c = flt(noise(s), 'bandpass', [900, 5000]) * (rng.random(len(t)) > .985); c = flt(c, 'bandpass', [900, 6000])
    g = mix(*[(modal(.25, [(f * rng.uniform(.9, 1.1), rng.uniform(18, 50), a) for f, a in ((3300, .5), (5200, .4), (7900, .3))], .3), rng.uniform(0, .16), rng.uniform(.2, .8)) for _ in range(12)])
    return fade(mix((w * (1 - np.exp(-t * 30)) * np.exp(-t * 3.2), 0, 1.1), (c / np.abs(c).max() * np.exp(-t * 1.5), .1, .35), (g, 0, .5), (body(.5, 130, 45, 9), .02, .8))[:len(t)], .0005, .4)
def hiss(): s = 1.35; t = T(s); return fade(mix((flt(noise(s), 'bandpass', [2200, 9500], 1) * (1 - np.exp(-t * 60)) * (np.exp(-t * 2.4) + .12), 0, .3), (pop()[:int(.3 * SR)], 0, .5))[:len(t)], .001, .5)
def nades(put):
    n = int(1.4 * SR); out = []
    for f, db in ((pin_out, -12), (clink, -10), (ignite, -4), (hiss, -6)): x = f(); out.append(fit(x / np.abs(x).max() * 10 ** (db / 20), n))
    put('nade', np.concatenate(out), .5)
if __name__ == '__main__':
    pv = sys.argv[2] if len(sys.argv) > 2 else None
    def put(n, x, q): sf.write(os.path.join(OUT, n + '.ogg'), x, SR, format='OGG', subtype='VORBIS', compression_level=q); pv and sf.write(os.path.join(pv, n + '.wav'), x, SR)
    if sys.argv[1] == 'nades': nades(put); sys.exit()
    if sys.argv[1] != 'fx':
        for g, x in guns().items(): put('gun_' + g, x, .62)
    at, all_, tab = 0, [], []
    for n, (f, db) in FX.items():
        x = f(); x = x / np.abs(x).max() * 10 ** (db / 20); tab.append((n, at, len(x) + 200)); all_ += [x, np.zeros(400)]; at += len(x) + 400
    put('fx', np.concatenate(all_), .5)
    with open(os.path.join(OUT, '../../src/fx.h'), 'w') as h:
        h.write('// made by assets/sfx/make.py: where each sound sits in fx.ogg (first sample, length, at %d Hz)\n' % SR)
        h.write('enum { %s, NFX };\n' % ', '.join('FX_' + n for n, a, l in tab))
        h.write('static const int FXT[NFX][2] = {%s};\n' % ', '.join('{%d, %d}' % (a, l) for n, a, l in tab))
