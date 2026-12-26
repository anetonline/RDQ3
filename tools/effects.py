"""RDQ3 -- blows, spells and fire: small pictures with a soft edge.
name -> list of frames, each (H, W, 4) floats, drawn going right."""
import numpy as np, math
from sculpt import fbm, F
def g(w, h): y, x = np.mgrid[0:h, 0:w]; return (x - w / 2 + .5).astype(F), (y - h / 2 + .5).astype(F)
def nz(w, h, s, z=0.): y, x = np.mgrid[0:h, 0:w]; return fbm(np.stack([x.ravel() / s, y.ravel() / s, np.full(w * h, z)], 1).astype(F)).reshape(h, w)
def ramp(v, stops):
    out = np.zeros(v.shape + (3,), F)
    for k in range(3): out[..., k] = np.interp(v, [s[0] for s in stops], [s[1][k] / 255 for s in stops])
    return out
FIRE = [(0, (90, 10, 8)), (.3, (210, 50, 14)), (.55, (255, 140, 30)), (.8, (255, 226, 110)), (1, (255, 255, 230))]
ARC = [(0, (50, 14, 120)), (.35, (130, 60, 240)), (.65, (190, 150, 255)), (1, (255, 250, 255))]
ICE = [(0, (30, 60, 130)), (.4, (90, 170, 240)), (.7, (190, 236, 255)), (1, (255, 255, 255))]
HEAL = [(0, (10, 90, 40)), (.4, (70, 220, 90)), (.7, (200, 255, 150)), (1, (255, 255, 235))]
RED = [(0, (90, 0, 6)), (.5, (230, 26, 24)), (1, (255, 190, 160))]
WHITE = [(0, (120, 150, 210)), (.5, (220, 236, 255)), (1, (255, 255, 255))]
def pack(v, cut, st): v = np.clip(v, 0, 1); return np.dstack([ramp(v, st), np.clip((v - cut) * 5, 0, 1)])
def slash(i, st=WHITE, w=170, h=180):
    x, y = g(w, h); r = np.sqrt((x + 48) ** 2 + (y * .86) ** 2); a = np.arctan2(y * .86, x + 48); hd = -.25 + .62 * i; t = np.clip(1 - (hd - a) / 1.25, 0, 1) * np.clip((hd + .12 - a) * 7, 0, 1); wd = 2 + 15 * t
    return pack(np.clip(1 - np.abs(r - 82 + 5 * t) / wd, 0, 1) * t * 1.45 * np.clip((86 - np.abs(y)) / 12, 0, 1), .1, st)
def claws(i, st=RED, w=130, h=130):
    x, y = g(w, h); v = np.zeros((h, w), F); L = [.5, 1., 1.][i]; fade = [1, 1, .7][i]
    for k in (-1, 0, 1): u = (x * .55 + y * .83); p = (x * .83 - y * .55) - k * 24 + 7 * np.sin(u / 34); t = np.clip((u + 58) / 116, 0, 1); v = np.maximum(v, np.clip(1 - np.abs(p) / (8.5 * np.sin(np.pi * np.clip(t, 0, 1)) + .3), 0, 1) * (t < L))
    return pack(v * fade * 1.3, .15, st)
def boom(i, st=FIRE, s=170):
    x, y = g(s, s); d = np.sqrt(x * x + y * y) / (s / 2); n = nz(s, s, 17, i * .7); a = np.arctan2(y, x); R = [.42, .72, .92, .98][i]; v = np.clip((R - d) / R * 1.5 + (n - .5) * 1.7 + .08 * np.sin(a * 9 + i), 0, 1) - [0, .02, .2, .45][i]
    return pack(np.where(d > R * 1.02, 0, v) * 1.15, .1, st)
def ball(i, st=FIRE, w=96, h=60):
    x, y = g(w, h); x = x - 20; d = np.sqrt((np.where(x > 0, x, x * .33)) ** 2 + y * y) / 24; n = nz(w, h, 9, i * 1.3); return pack((1.15 - d) + (n - .5) * .9, .12, st)
def nova(i, st=ARC, s=200):
    x, y = g(s, s); d = np.sqrt(x * x + (y * 1.12) ** 2) / (s / 2); a = np.arctan2(y, x); R = [.25, .5, .74, .9][i]; ring = np.clip(1 - np.abs(d - R) / (.13 - .02 * i), 0, 1); ray = np.clip(np.sin(a * 8 + i * .5) * 3 - 2.1, 0, 1) * np.clip(1 - np.abs(d - R * .6) / (R * .5), 0, 1); core = np.clip(1 - d / (.34 - .07 * i), 0, 1)
    return pack(np.maximum(np.maximum(ring, ray * .8), core) * [1.2, 1.15, 1., .7][i], .12, st)
def breath(i, st=FIRE, w=300, h=150):
    x, y = g(w, h); t = (x + w / 2) / w; reach = [.5, .85, 1.][i]; wd = 9 + 58 * t ** .8; n = nz(w, h, 19, i * 1.9) ; n2 = nz(w, h, 7, i * 2.7); v = 1.15 - (np.abs(y + 8 * np.sin(t * 9 + i * 2)) / wd) ** 1.6 - np.clip((t - reach * .72) / .3, 0, 2) + (n - .5) * 1.5 + (n2 - .5) * .5
    return pack(np.where(t > reach, 0, v) * np.clip(t * 30, 0, 1) * np.clip((reach - t) * 9 + (n - .5) * 2, 0, 1), .14, st)
def heal(i, w=110, h=190):
    x, y = g(w, h); v = np.zeros((h, w), F); rnd = np.random.RandomState(3)
    for k in range(16):
        px, py = rnd.uniform(-46, 46), (rnd.uniform(-80, 90) - i * 34 + 95) % 185 - 92; r = rnd.uniform(5, 11); d = np.maximum(np.clip(1 - (np.abs(x - px) / 1.8 + np.abs(y - py) / r), 0, 1), np.clip(1 - (np.abs(y - py) / 1.8 + np.abs(x - px) / r), 0, 1)); v = np.maximum(v, d * 1.6)
    ring = np.clip(1 - np.abs(np.sqrt((x / 50) ** 2 + ((y - 70 + 45 * i) / 13) ** 2) - 1) * 4, 0, 1); return pack(np.maximum(v, ring * .75), .16, HEAL)
def spark(i, st=WHITE, s=110):
    x, y = g(s, s); d = np.sqrt(x * x + y * y) / (s / 2); a = np.arctan2(y, x); k = np.abs(np.cos(a * 4 + .4)) ** 14 + .55 * np.abs(np.cos(a * 5 + 1.7)) ** 22; v = k * np.clip(1.1 - d / [.7, 1.][i], 0, 1) * 1.6 + np.clip(1 - d * [4, 6][i], 0, 1) * 1.4; return pack(v, .14, [(0, (200, 60, 10)), (.4, (255, 180, 50)), (1, (255, 255, 235))])
def arrow(i, w=84, h=18):
    x, y = g(w, h); im = np.zeros((h, w, 4), F)
    sh = (np.abs(y) < 1.4) & (x > -36) & (x < 28); im[sh] = (.62, .44, .26, 1); hd = (x >= 26) & (np.abs(y) < (41 - x) * .42); im[hd] = (.86, .9, .96, 1); f = (x < -22) & (x > -40) & (np.abs(y) < 7) & (np.abs(np.abs(y) - (-x - 22) * .4) < 2.4); im[f] = (.9, .3, .25, 1); return im
def shade(i):
    w, h = [(100, 16), (160, 20), (250, 26)][i]; x, y = g(w, h); d = np.sqrt((x / w * 2) ** 2 + (y / h * 2) ** 2); return np.dstack([np.full((h, w, 3), .02, F), np.clip(1.05 - d, 0, 1) * .85])
FX = {'SLASH': [slash(i) for i in range(3)], 'CLAW': [claws(i) for i in range(3)], 'BOOM': [boom(i) for i in range(4)], 'FIRE': [ball(i) for i in range(2)], 'NOVA': [nova(i) for i in range(4)], 'BOLT': [ball(i, ARC) for i in range(2)],
      'BREATH': [breath(i) for i in range(3)], 'HEAL': [heal(i) for i in range(3)], 'SPARK': [spark(i) for i in range(2)], 'ARROW': [arrow(0)], 'FROST': [breath(i, ICE) for i in range(3)], 'SHADOW': [slash(i, ARC) for i in range(3)], 'SHADE': [shade(i) for i in range(3)]}
