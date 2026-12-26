#!/usr/bin/env python3
"""RDQ3 sound effects: writes src/sound_data.c and src/sound_ids.h.
Every sound is built here from noise, ringing modes and throat-like
resonances -- no recordings.  Needs numpy, and ffmpeg to pack them.

  python3 tools/make_sounds.py [--wav DIR]     (--wav: also save them, to listen)

They are 32 kHz mono IMA ADPCM .wav files, which every libsndfile reads.
SyncTERM keeps them in its cache, so each is sent once per BBS."""
import sys, subprocess, hashlib, pathlib, tempfile
import numpy as np
SR = 32000; ROOT = pathlib.Path(__file__).resolve().parent.parent
rng = np.random.RandomState(1)
def T(d): return np.arange(int(d * SR)) / SR
def noise(d): return rng.randn(int(d * SR))
def curve(d, *pts):
    """straight lines through (second, value)"""
    return np.interp(T(d), [p[0] for p in pts], [p[1] for p in pts])
def decay(d, t, a=.002): x = T(d); return np.minimum(1, x / a) * np.exp(-x / t)
def shape(x, gain):
    """filter that changes with time: gain(freqs, seconds) -> amplitude"""
    n, h = 1024, 256; w = np.hanning(n + 1)[:n]; p = np.concatenate([np.zeros(n), x, np.zeros(2 * n)]); out = np.zeros(len(p)); f = np.fft.rfftfreq(n, 1 / SR)
    for i in range(0, len(p) - n, h): out[i:i + n] += np.fft.irfft(np.fft.rfft(p[i:i + n] * w) * gain(f, max(0, (i - n / 2) / SR)), n) * w
    return out[n:n + len(x)] / 1.5
def band(x, c, octs=.6):
    """keep around c Hz (a number, or (second, Hz) points)"""
    c = [(0, c), (9, c)] if np.isscalar(c) else c; a, b = [p[0] for p in c], np.log2([p[1] for p in c]); return shape(x, lambda f, t: np.exp(-((np.log2(np.maximum(f, 10)) - np.interp(t, a, b)) / octs) ** 2))
def low(x, c): return shape(x, lambda f, t: 1 / (1 + (f / c) ** 4))
def high(x, c): return shape(x, lambda f, t: 1 - 1 / (1 + (f / c) ** 4))
def ring(d, modes, a=.0008):
    """struck metal, wood, glass: (Hz, seconds to die, loudness)"""
    x = T(d); return sum(g * np.sin(2 * np.pi * f * x + i) * np.exp(-x / t) for i, (f, t, g) in enumerate(modes)) * np.minimum(1, x / a)
def thump(d, f0, f1, t): x = T(d); f = f1 + (f0 - f1) * np.exp(-x / .025); return np.sin(2 * np.pi * np.cumsum(f) / SR) * decay(d, t)
def mix(d, *parts):
    """(second, loudness, sound)"""
    o = np.zeros(int(d * SR))
    for at, g, s in parts: i = int(at * SR); n = min(len(s), len(o) - i); o[i:i + n] += s[:n] * g
    return o
def n1(x): return x / (np.abs(x).max() + 1e-9)
def drive(x, k): return np.tanh(n1(x) * k) / np.tanh(k)
def room(x, t=.25, wet=.2, bright=4000):
    n = int(t * 3 * SR); ir = low(noise(t * 3) * np.exp(-np.arange(n) / SR / t), bright); ir[:int(.008 * SR)] = 0; ir /= np.sqrt((ir ** 2).sum()); m = len(x) + n; f = np.fft.rfft(x, 2 ** int(np.ceil(np.log2(m)))) * np.fft.rfft(ir, 2 ** int(np.ceil(np.log2(m)))); return x + np.fft.irfft(f)[:len(x)] * wet
def throat(d, pitch, formants, rough=.3, breath=.3, growl=28, k=2.5):
    """a voice: a buzzing source, wobbling, through moving resonances"""
    x = T(d); p = curve(d, *pitch); w = np.interp(x, np.arange(0, d + .02, .012), 1 + rough * .35 * rng.randn(len(np.arange(0, d + .02, .012)))); ph = np.cumsum(p * w) / SR; s = 2 * (ph % 1) - 1 + .6 * (2 * ((ph * .5) % 1) - 1); s = s * (1 - rough * .5 + rough * .5 * np.sin(2 * np.pi * np.cumsum(growl * w) / SR)) + noise(d) * breath
    def g(f, t):
        o = .04 / (1 + (f / 500) ** 2)
        for pts, bw, a in formants: c = np.interp(t, [q[0] for q in pts], [q[1] for q in pts]); o = o + a / (1 + ((f - c) / bw) ** 2)
        return o
    return drive(shape(s, g), k)
F = lambda c: [(0, c), (9, c)]

# ---- the sounds ----
def swing(v): d = .3; e = curve(d, (0, 0), (.09 + v * .02, 1), (.15 + v * .02, .5), (.3, 0)) ** 1.6; return band(noise(d), [(0, 500), (.11, 1900 + 500 * v), (.3, 420)], .5) * e + .25 * band(noise(d), [(0, 2500), (.11, 6500), (.3, 2500)], .4) * e
def steel(d, f, t): return ring(d, [(f * r, t * q, g) for r, q, g in ((1, 1, .6), (1.483, .8, .9), (2.09, .75, .8), (2.756, .6, .9), (3.41, .5, .6), (4.27, .42, .6), (5.404, .3, .5), (6.61, .25, .35), (7.9, .18, .3))])
def hit(v): d = .42; return room(mix(d, (0, .9, thump(d, 210 - v * 30, 70, .06)), (0, .8, n1(band(noise(d), 900 + 350 * v, 1.) * decay(d, .035))), (.004, .45, n1(low(noise(d), 500) * decay(d, .07))), (0, .3, n1(steel(d, 1050 + 190 * v, .07))), (.03, .25, n1(band(noise(d), 2600, .5) * decay(d, .03)))), .12, .25)
def crit(): d = .85; return room(mix(d, (0, 1., thump(d, 260, 48, .16)), (0, .9, n1(band(noise(d), 1300, 1.2) * decay(d, .06))), (.0, .6, n1(steel(d, 760, .3))), (.05, .5, n1(band(noise(d), 700, .7) * decay(d, .1))), (.012, .5, n1(steel(d, 1220, .22)))), .3, .4)
def hurt(v): d = .42; return mix(d, (0, .8, thump(d, 170, 62, .07)), (0, .5, n1(low(noise(d), 900) * decay(d, .04))), (.045, .62, throat(.32, [(0, 150 + 25 * v), (.08, 165 + 20 * v), (.32, 88)], [(F(640), 110, 1), (F(1150), 140, .6), (F(2500), 200, .2)], .25, .35, 40, 2) * curve(.32, (0, 0), (.02, 1), (.12, .7), (.32, 0))))
def block(v): d = .75; f = 640 + 170 * v; return room(mix(d, (0, .9, n1(steel(d, f, .26))), (.002, .5, n1(steel(d, f * 1.33, .16))), (0, .5, n1(band(noise(d), 4200, .8) * decay(d, .012))), (0, .5, thump(d, 240, 95, .05))), .22, .3, 7000)
def dodge(): d = .3; return band(noise(d), [(0, 380), (.13, 1100), (.3, 300)], .6) * curve(d, (0, 0), (.1, 1), (.3, 0)) ** 1.5 + .12 * n1(low(noise(d), 260)) * decay(d, .05)
def bomb(): d = 1.7; r = low(noise(d), 160) * decay(d, .55); return drive(room(mix(d, (0, 1.2, thump(d, 130, 30, .4)), (0, .9, n1(low(noise(d), 1500) * decay(d, .09))), (.02, 1., n1(r)), (0, .5, n1(band(noise(d), 3000, .9) * decay(d, .03))), *[(rng.uniform(.25, 1.1), rng.uniform(.08, .2), n1(band(noise(.09), rng.uniform(900, 3000), .4) * decay(.09, .015))) for _ in range(16)]), .5, .5, 1800), 1.6)
def magic(): d = .95; x = T(d); f = 330 * 2 ** (x * 2.4); s = sum(np.sin(2 * np.pi * np.cumsum(f * r * (1 + .006 * np.sin(2 * np.pi * (5 + i) * x))) / SR) / (i + 1) for i, r in enumerate((1, 1.5, 2.01, 3.02))); return room(mix(d, (0, .55, n1(s) * curve(d, (0, 0), (.25, 1), (.95, 0))), (0, .4, n1(band(noise(d), [(0, 900), (.5, 6000), (.95, 9000)], .35) * curve(d, (0, 0), (.35, 1), (.95, 0)))), *[(.12 + i * .06, .16, ring(.5, [(1568 * 2 ** (k / 12), .12, 1), (1568 * 2 ** (k / 12) * 2.76, .05, .4)])) for i, k in enumerate((0, 7, 3, 10, 12, 7, 15, 19, 12))]), .35, .5, 8000)
def zap(): d = .5; x = T(d); return room(mix(d, (0, .8, drive(np.sin(2 * np.pi * np.cumsum(120 + 1500 * np.exp(-x / .06)) / SR + 3 * np.sin(2 * np.pi * 90 * x)), 2) * decay(d, .12)), (0, .6, n1(band(noise(d), [(0, 6000), (.3, 900)], .7) * decay(d, .1)))), .25, .35)
def heal(): d = 1.3; return room(mix(d, *[(i * .085, .5, ring(1., [(f, .45, 1), (f * 2, .3, .35), (f * 3.01, .16, .18), (f * 1.003, .45, .6)], .006)) for i, f in enumerate((523.3, 659.3, 784, 1046.5, 1318.5))], (0, .1, n1(band(noise(d), 7000, .4) * curve(d, (0, 0), (.4, 1), (1.3, 0))))), .45, .5, 7000)
def fire(): d = 1.5; e = curve(d, (0, 0), (.09, 1), (.95, .85), (1.5, 0)); fl = 1 + .45 * n1(low(noise(d), 24)); return drive(mix(d, (0, 1., n1(low(noise(d), 420) * e * fl)), (0, .75, n1(band(noise(d), [(0, 500), (.2, 1500), (1.5, 500)], .9) * e * fl)), (0, .3, n1(high(noise(d), 4000) * e * fl)), *[(rng.uniform(.1, 1.3), rng.uniform(.1, .3), n1(high(noise(.03), 1500) * decay(.03, .005))) for _ in range(26)]), 1.7)
def roar(): d = 1.9; e = curve(d, (0, 0), (.13, 1), (.9, .95), (1.9, 0)); a = throat(d, [(0, 62), (.25, 104), (.9, 88), (1.9, 44)], [([(0, 280), (.3, 620), (1.9, 300)], 130, 1), ([(0, 800), (.3, 1300), (1.9, 750)], 190, .75), (F(2600), 420, .35)], .6, .55, 31, 3.5); b = throat(d, [(0, 40), (.3, 57), (1.9, 30)], [(F(170), 70, 1), (F(420), 120, .5)], .5, .25, 23, 3); return room((a * .75 + b * .6) * e, .6, .5, 2200)
def growl(v): d = .8; e = curve(d, (0, 0), (.08, 1), (.4, .8), (.8, 0)); q = (1, .82)[v]; return throat(d, [(0, 95 * q), (.15, 135 * q), (.8, 78 * q)], [([(0, 420 * q), (.2, 800 * q), (.8, 400 * q)], 120, 1), ([(0, 1300 * q), (.2, 1900 * q), (.8, 1200 * q)], 180, .6), (F(3100), 400, .3)], .55, .4, 36, 3) * e
def ogre(): d = .95; e = curve(d, (0, 0), (.06, 1), (.5, .85), (.95, 0)); return room(throat(d, [(0, 70), (.15, 92), (.95, 52)], [([(0, 350), (.2, 560), (.95, 330)], 90, 1), ([(0, 850), (.2, 980), (.95, 700)], 110, .7), (F(2300), 260, .2)], .4, .25, 26, 3) * e, .3, .3, 2500)
def shout(): d = .5; return room(throat(d, [(0, 150), (.1, 205), (.5, 120)], [([(0, 500), (.1, 730), (.5, 560)], 90, 1), (F(1180), 110, .7), (F(2550), 180, .35)], .22, .22, 45, 2) * curve(d, (0, 0), (.03, 1), (.28, .8), (.5, 0)), .25, .3)
def bones(): d = .7; return mix(d, *[(t, g, ring(.12, [(f, .012, 1), (f * 2.3, .008, .7), (f * 3.9, .005, .4)])) for t, g, f in zip(np.sort(rng.uniform(0, .52, 17)), rng.uniform(.4, 1, 17), rng.uniform(620, 1700, 17))])
def ghost(): d = 1.5; x = T(d); v = 1 + .025 * np.sin(2 * np.pi * 5.2 * x); f = curve(d, (0, 330), (.5, 520), (1.5, 260)) * v; s = sum(g * np.sin(2 * np.pi * np.cumsum(f * r) / SR) for r, g in ((1, 1), (1.012, .7), (2.0, .25), (2.98, .1))); return room(mix(d, (0, .8, n1(s)), (0, .6, n1(band(noise(d), [(0, 700), (.5, 1500), (1.5, 600)], .3)))) * curve(d, (0, 0), (.35, 1), (.9, .8), (1.5, 0)), .7, .7, 3500)
def slime(): d = .75; return mix(d, *[(t, g, np.sin(2 * np.pi * np.cumsum(curve(.12, (0, a), (.05, a * 2.1), (.12, a * 2.6))) / SR) * decay(.12, .03, .006)) for t, g, a in zip(np.sort(rng.uniform(0, .58, 11)), rng.uniform(.4, 1, 11), rng.uniform(110, 420, 11))], (0, .5, n1(band(noise(d), [(0, 400), (.3, 900), (.75, 300)], .5) * curve(d, (0, 0), (.1, 1), (.75, 0)))))
def hiss(): d = .8; return band(noise(d), [(0, 3500), (.2, 5600), (.8, 4200)], .5) * curve(d, (0, 0), (.06, 1), (.45, .7), (.8, 0)) * (1 + .4 * np.sin(2 * np.pi * 34 * T(d))) + .35 * throat(d, F(70), [(F(500), 150, 1), (F(1700), 250, .8)], .6, .8) * curve(d, (0, 0), (.1, 1), (.8, 0))
def stone(): d = 1.1; return drive(mix(d, (0, 1., n1(low(noise(d), 260) * curve(d, (0, 0), (.15, 1), (.7, .7), (1.1, 0)) * (1 + .6 * n1(low(noise(d), 18))))), (0, .5, n1(band(noise(d), 800, .5) * curve(d, (0, 0), (.2, 1), (1.1, 0)) * np.maximum(0, n1(low(noise(d), 40))))), (.72, .9, thump(.38, 120, 42, .12))), 1.4)
def caw(): d = .85; return mix(d, *[(t, g, throat(.24, [(0, 520), (.06, 640), (.24, 430)], [(F(1300), 200, 1), (F(2400), 300, .8), (F(3800), 400, .4)], .45, .4, 70, 2.5) * curve(.24, (0, 0), (.02, 1), (.15, .7), (.24, 0))) for t, g in ((0, 1), (.28, .8), (.55, .9))])
def fall(): d = .8; return room(mix(d, (0, .5, n1(band(noise(d), 700, .8) * decay(d, .05))), (.1, 1., thump(.6, 150, 44, .15)), (.1, .7, n1(low(noise(.6), 500) * decay(.6, .1))), (.27, .5, thump(.4, 120, 50, .08)), (.13, .3, n1(steel(.5, 890, .09))), (.3, .2, n1(steel(.4, 1190, .07)))), .2, .3, 2500)
def coin(f, d=.35): return ring(d, [(f, .09, 1), (f * 1.52, .07, .7), (f * 2.44, .05, .7), (f * 3.17, .03, .5), (f * 1.01, .09, .5)])
def gold(v): d = .85; n = (9, 13)[v]; return room(mix(d, *[(t, g, coin(f)) for t, g, f in zip(np.sort(rng.uniform(0, .48, n)), rng.uniform(.35, 1, n), rng.uniform(2700, 4600, n))], (0, .16, n1(high(noise(d), 5000) * curve(d, (0, 1), (.5, .4), (.85, 0))))), .15, .2, 9000)
def gem(): d = 1.2; return room(mix(d, *[(i * .07, .5, ring(.9, [(f, .3, 1), (f * 2.76, .1, .35), (f * 5.4, .04, .15)])) for i, f in enumerate((1318.5, 1760, 2217.5, 2637))]), .4, .45, 9000)
def bow(): d = .4; x = T(d); return mix(d, (0, .8, n1(np.sin(2 * np.pi * 172 * x + 2.5 * np.sin(2 * np.pi * 344 * x) * np.exp(-x / .04)) * decay(d, .06))), (0, .5, n1(band(noise(d), 2200, .8) * decay(d, .012))), (.03, .6, n1(band(noise(.35), [(0, 3800), (.35, 1300)], .35) * curve(.35, (0, 0), (.04, 1), (.35, 0)))))
def arrow(): d = .4; return mix(d, (0, 1., thump(d, 320, 110, .04)), (0, .7, n1(band(noise(d), 1500, .8) * decay(d, .014))), (.01, .4, ring(.39, [(205, .09, 1), (412, .06, .6), (640, .04, .3)]) * (1 + .5 * np.sin(2 * np.pi * 27 * T(.39)))))
def door():
    d = 1.15; t = np.cumsum(curve(d, (0, 38), (.35, 85), (.6, 55), (.9, 120), (1.15, 60)) * (1 + .12 * n1(low(noise(d), 12)))) / SR; p = np.diff(np.floor(t), prepend=0); return room(mix(d, (0, .8, n1(shape(p, lambda f, s: sum(g / (1 + ((f - c) / b) ** 2) for c, b, g in ((520, 40, .8), (890, 50, 1), (1430, 70, .7), (2300, 110, .5))))) * curve(d, (0, 0), (.08, 1), (.8, .8), (.95, 0), (1.15, 0))), (.9, .9, thump(.25, 140, 60, .07)), (.9, .5, n1(low(noise(.25), 700) * decay(.25, .05)))), .4, .4, 2500)
def click(): d = .09; return ring(d, [(1450, .012, 1), (2310, .008, .7), (3900, .004, .5)]) + .4 * n1(high(noise(d), 1500)) * decay(d, .004)
def dice(): d = .75; return mix(d, *[(t, g, ring(.09, [(f, .009, 1), (f * 1.7, .006, .8), (f * 2.9, .003, .5)]) + .3 * n1(noise(.09)) * decay(.09, .003)) for t, g, f in ((0, .5, 1700), (.05, .6, 1500), (.1, .5, 1850), (.15, .6, 1600), (.28, 1, 1200), (.33, .9, 1350), (.41, .7, 1250), (.47, .6, 1420), (.53, .4, 1300), (.57, .3, 1400), (.6, .2, 1330))])
def hoof(): d = .42; return mix(d, *[(t, g, thump(.2, 190, 68, .035) + .55 * n1(low(noise(.2), 900) * decay(.2, .022)) + .25 * ring(.2, [(610, .02, 1), (1040, .012, .6)])) for t, g in ((0, .75), (.1, .85), (.21, 1.))])
def lance(): d = 1.1; return room(mix(d, (0, 1., thump(d, 230, 55, .12)), (0, 1., n1(band(noise(d), 1700, 1.1) * decay(d, .05))), (.005, .6, n1(steel(d, 700, .2))), *[(rng.uniform(.01, .45), rng.uniform(.15, .5), ring(.1, [(f, .012, 1), (f * 1.9, .007, .7), (f * 3.3, .004, .5)])) for f in rng.uniform(500, 1900, 22)]), .25, .35)
def cheer(): d = 2.4; o = sum(np.roll(throat(d, [(0, p * .9), (.4, p * 1.25), (d, p)], [(F(700 + 25 * i), 120, 1), (F(1250 + 40 * i), 150, .7), (F(2700), 250, .3)], .15, .5, 9 + i, 1.4), int(rng.uniform(0, .25) * SR)) for i, p in enumerate(rng.uniform(140, 330, 14))); return room((n1(o) + .7 * n1(band(noise(d), 1300, .8)) * (1 + .3 * n1(low(noise(d), 9)))) * curve(d, (0, 0), (.3, 1), (1.3, .8), (2.4, 0)), .4, .5, 4000)
def toll(): d = 2.6; f = 196; return room(ring(d, [(f * .5, 1.4, .7), (f, 1., 1), (f * 1.19, .8, .7), (f * 1.5, .6, .5), (f * 2, .6, .7), (f * 2.52, .35, .4), (f * 3.01, .3, .35), (f * 4.1, .15, .3)], .002) * curve(d, (0, 1), (2.2, 1), (2.6, 0)), .6, .35, 3000)
def anvil(): d = 1.; return room(mix(d, *[(t, g, n1(ring(.6, [(1230, .22, .8), (2870, .17, 1), (4210, .12, .8), (5930, .08, .6)])) + .5 * thump(.6, 260, 120, .03)) for t, g in ((0, 1), (.33, .7))]), .25, .3, 9000)
def drink(): d = .8; return mix(d, *[(i * .19, 1 - .12 * i, np.sin(2 * np.pi * np.cumsum(curve(.16, (0, 210), (.07, 470), (.16, 250))) / SR) * curve(.16, (0, 0), (.03, 1), (.16, 0)) + .3 * n1(low(noise(.16), 700)) * curve(.16, (0, 0), (.05, 1), (.16, 0))) for i in range(4)])
def horn(f, d, a=.02):
    """a brass note: brighter while it's louder"""
    x = T(d); e = curve(d, (0, 0), (a, 1), (a + .06, .8), (max(a + .07, d - .09), .72), (d, 0)); v = 1 + .004 * np.sin(2 * np.pi * 5.5 * x) * np.minimum(1, x / .3); p = 2 * np.pi * np.cumsum(f * v) / SR; return sum(np.sin(k * p * (1 + .0007 * (k % 3))) * e ** (1 + k * .22) / k ** 1.05 for k in range(1, 14)) * .5
def win(): d = 2.; return room(mix(d, *[(t, g, horn(f, n)) for t, n, g, f in ((0, .13, .6, 392), (.14, .13, .6, 392), (.28, .13, .6, 392), (.42, .36, .6, 523.3), (.42, .36, .4, 329.6), (.8, .17, .6, 466.2), (.8, .17, .4, 349.2), (.98, .95, .6, 587.3 * 2 ** (2 / 12)), (.98, .95, .45, 523.3), (.98, .95, .45, 392), (.98, .95, .5, 130.8))], (.98, .5, thump(.8, 110, 65, .2)), (.42, .4, thump(.4, 110, 65, .12))), .5, .4, 5000)
def lose(): d = 2.5; return room(mix(d, *[(t, g, horn(f, n, .05)) for t, n, g, f in ((0, .45, .5, 293.7), (0, .45, .4, 174.6), (.48, .45, .5, 261.6), (.48, .45, .4, 155.6), (.96, .45, .5, 233.1), (.96, .45, .4, 146.8), (1.44, 1., .5, 196), (1.44, 1., .4, 116.5), (1.44, 1., .45, 98))], (0, .5, thump(.5, 90, 48, .22)), (1.44, .6, thump(.9, 90, 44, .3))), .7, .5, 2600)

# id: (loudness, [the versions of it])
S = {'SWING': (-23, [lambda: swing(0), lambda: swing(1)]), 'HIT': (-17, [lambda: hit(0), lambda: hit(1), lambda: hit(2)]), 'CRIT': (-14, [crit]), 'HURT': (-17, [lambda: hurt(0), lambda: hurt(1)]), 'BLOCK': (-18, [lambda: block(0), lambda: block(1)]), 'DODGE': (-24, [dodge]), 'BOMB': (-12.5, [bomb]), 'MAGIC': (-18, [magic]), 'HEAL': (-19, [heal]), 'FIRE': (-14, [fire]), 'ROAR': (-13, [roar]), 'FALL': (-17, [fall]), 'GOLD': (-22, [lambda: gold(0), lambda: gold(1)]), 'GEM': (-20, [gem]), 'BOW': (-20, [bow]), 'DOOR': (-19, [door]), 'CLICK': (-27, [click]),
     'ARROW': (-18, [arrow]), 'ZAP': (-18, [zap]), 'GROWL': (-17, [lambda: growl(0), lambda: growl(1)]), 'OGRE': (-16, [ogre]), 'SHOUT': (-18, [shout]), 'BONES': (-20, [bones]), 'GHOST': (-19, [ghost]), 'SLIME': (-19, [slime]), 'HISS': (-22, [hiss]), 'STONE': (-16, [stone]), 'CAW': (-20, [caw]), 'DICE': (-21, [dice]), 'HOOF': (-19, [hoof]), 'LANCE': (-14, [lance]), 'CHEER': (-19, [cheer]), 'TOLL': (-18, [toll]), 'ANVIL': (-21, [anvil]), 'DRINK': (-22, [drink]), 'WIN': (-17, [win]), 'LOSE': (-18, [lose])}
def finish(x, db):
    """trim the silence, set how loud the loudest quarter second is, and round off the peaks"""
    x = x - x.mean(); k = np.nonzero(np.abs(x) > np.abs(x).max() * .003)[0]; x = x[max(0, k[0] - 16):k[-1] + 1].copy(); n = min(len(x), 320); x[-n:] *= np.linspace(1, 0, n); w = SR // 4; p = np.convolve(high(x, 60) ** 2, np.ones(w) / w); x = x * 10 ** (db / 20) / np.sqrt(p.max()); a = np.abs(x); return np.where(a > .6, np.sign(x) * (.6 + .36 * np.tanh((a - .6) / .36)), x)
def pack(x):
    with tempfile.TemporaryDirectory() as t:
        p = subprocess.run(['ffmpeg', '-v', 'error', '-f', 's16le', '-ar', str(SR), '-ac', '1', '-i', '-', '-c:a', 'adpcm_ima_wav', '-block_size', '512', '-bitexact', '-map_metadata', '-1', '-y', t + '/a.wav'], input=(np.clip(x, -1, 1) * 32767).astype('<i2').tobytes(), check=True); return open(t + '/a.wav', 'rb').read()
def main():
    out = ['/* RDQ3 -- the sound effects.  Generated by tools/make_sounds.py: do not edit. */', '#include "sound_ids.h"', '']; tab = []; first = []; total = 0
    for name, (db, vs) in S.items():
        first.append((len(tab), len(vs)))
        for i, f in enumerate(vs):
            rng.seed(sum(name.encode()) * 7 + i); x = finish(f(), db); z = pack(x); total += len(z); ident = '%s%d' % (name.lower(), i)
            if '--wav' in sys.argv: d = pathlib.Path(sys.argv[sys.argv.index('--wav') + 1]); d.mkdir(parents=True, exist_ok=True); (d / (ident + '.wav')).write_bytes(z)
            sp = np.abs(np.fft.rfft(x)) ** 2; fr = np.fft.rfftfreq(len(x), 1 / SR); print('%-9s %.2fs peak %.2f center %5d Hz %6d bytes' % (ident, len(x) / SR, np.abs(x).max(), (sp * fr).sum() / sp.sum(), len(z)))
            out.append('static const unsigned char %s[] = {' % ident); out += [','.join(map(str, z[j:j + 32])) + ',' for j in range(0, len(z), 32)]; out.append('};'); tab.append('    { "rdq3-%s-%s.wav", %s, %d },' % (ident, hashlib.sha256(z).hexdigest()[:8], ident, len(z)))
    out += ['const SoundFile g_sound_files[SOUND_FILES] = {'] + tab + ['};', '/* first file, how many versions */', 'const unsigned char g_sound_of[SFX_COUNT][2] = { %s };' % ', '.join('{ %d, %d }' % f for f in first), '']; (ROOT / 'src/sound_data.c').write_text('\n'.join(out))
    (ROOT / 'src/sound_ids.h').write_text('\n'.join(['/* RDQ3 -- the sound effects.  Generated by tools/make_sounds.py: do not edit. */', '#ifndef RDQ3_SOUND_IDS_H', '#define RDQ3_SOUND_IDS_H', 'enum {'] + ['    SFX_%s,' % n for n in S] + ['    SFX_COUNT', '};', '#define SOUND_FILES %d' % len(tab), 'typedef struct { const char *file; const unsigned char *data; unsigned size; } SoundFile;', 'extern const SoundFile g_sound_files[SOUND_FILES];', 'extern const unsigned char g_sound_of[SFX_COUNT][2];', '#endif', '']))
    print('%d sounds, %d files, %d KB' % (len(S), len(tab), total // 1024))
if __name__ == '__main__': main()
