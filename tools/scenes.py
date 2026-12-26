"""RDQ3 -- the pictures shown when a hero walks in somewhere: 640 x 352.
Backgrounds are painted, people and things sculpted (sculpt.py).  cozmo's
title, Town Square and armory are not here: those stay ANSI (art-src/)."""
import numpy as np, math, random, hashlib, pickle, pathlib
from PIL import Image, ImageDraw, ImageFilter
import places as P
from places import C, polys, trunk, F
from foes import HEROES, FOES
from bodies import *
from sculpt import render, fbm, noise, cells
W, H = 640, 352
KEEP = pathlib.Path(__file__).resolve().parent.parent / 'build-art'
Y, X = np.mgrid[0:H, 0:W].astype(F)

def big(f):
    """run a painter with places.py's canvas set to our size"""
    def g(*a, **k):
        old = P.H; P.H = H
        try: return f(*a, **k)
        finally: P.H = old
    return g
N, cel, vgrad, glow, mask = map(big, (P.N, P.cel, P.vgrad, P.glow, P.mask))
over = P.over
def poly(*pp, blur=0): return mask(polys([p for p in pp]), blur)
def rect(x0, y0, x1, y1, blur=0): return mask(lambda d, s: d.rectangle([x0 * s, y0 * s, x1 * s, y1 * s], fill=255), blur)
def oval(x0, y0, x1, y1, blur=0): return mask(lambda d, s: d.ellipse([x0 * s, y0 * s, x1 * s, y1 * s], fill=255), blur)
def paint(im, m, tex): return im * (1 - m[..., None]) + tex * m[..., None]

# ---- things ----
def seat(m, man, dx, dy):
    """a rider: man's upper body joins the horse"""
    for (k, a, c, s, mat), (lo, hi) in zip(man.p, man.pts):
        if hi[1] < 1.02 and lo[1] < .6: continue
        d = V(dx, dy, 0); n = {'bone': 2, 'tri': 3}.get(k, 1); a = tuple(v + d if i < n else v for i, v in enumerate(a)); m.p.append((k, a, c, s, mat)); m.pts.append((lo + d, hi + d))
def rider(armor, plume, coat, cloth, helm='full', lift=.16, horse=(150, 96, 58), mane=(60, 38, 28), shieldc=(160, 28, 32)):
    m = quad(atk=0, col=horse, hooves=True, leg=1.38, neck=.62, nup=1.05, head=1.12, snout=1.45, mane=mane, ears=.7, fangs=False, eye=(30, 20, 16), mat='skin', tail='none'); m.path([(-.5, 1., 0), (-.68, 1.04, .02), (-.8, .8, .04), (-.82, .5, .05)], .075, .03, mane, .05, 'fur')
    m.ball((-.02, .95, 0), (.42, .25, .27), cloth, .02, 'cloth'); m.ball((.3, .93, 0), (.2, .27, .25), coat, .02, 'cloth')
    man = humanoid(atk=0, skin=(222, 176, 142), armor=armor, helm=helm, plume=plume, wep=None, cape=coat); seat(m, man, -.05, .18)
    for z in (-1, 1): m.path([(-.02, 1.13, .16 * z), (.2, .92, .28 * z), (.12, .58, .28 * z)], .09, .06, armor, .03, 'metal'); m.ball((.18, .53, .28 * z), (.1, .045, .05), armor, .02, 'metal')
    h = V(.24, 1.42, .3); d = norm(V(1, lift, -.06)); a, b = tuple(h - d * .5), tuple(h + d * 1.75)
    m.bone(a, b, .035, .014, (226, 214, 190), 0, 'bone'); m.ball(tuple(h + d * .14), (.05, .11, .11), GOLD, 0, 'metal'); m.path([(0, 1.6, .24), (.05, 1.42, .33), tuple(h)], .07, .055, armor, .03, 'metal')
    for i in range(1, 5): p = h + d * (.3 + .3 * i); m.ball(tuple(p), (.028, .036, .036), coat, 0, 'cloth')
    shield(m, (.34, 1.42, -.16), .24, shieldc, f=(1, 0, .5)); return m
def table():
    m = Model(); m.box((0, .74, 0), (.62, .035, .36), WOOD, 0, 'bark'); [m.box((sx * .5, .36, sz * .26), (.04, .36, .04), dark(WOOD, .2), 0, 'bark') for sx in (-1, 1) for sz in (-1, 1)]
    for x, z in ((-.3, .1), (.05, -.12), (.36, .12)): m.bone((x, .8, z), (x, .94, z), .062, .062, (150, 110, 60), 0, 'bark'); m.ball((x, .97, z), (.062, .03, .062), (250, 240, 214), .01, 'cloth'); m.path([(x + .06, .92, z), (x + .12, .88, z), (x + .06, .82, z)], .014, .014, IRON, 0, 'metal')
    m.bone((-.1, .78, .2), (-.1, .9, .2), .02, .02, (240, 230, 200), 0, 'bone'); m.ball((-.1, .94, .2), (.018, .035, .018), (255, 200, 90), 0, 'glow'); return m
def barrel(top=False):
    m = Model(); m.path([(0, .06, 0), (0, .3, 0), (0, .55, 0), (0, .8, 0)], .3, .3, WOOD, .1, 'bark')
    m.ball((0, .43, 0), (.35, .4, .35), WOOD, .06, 'bark'); [m.ball((0, y, 0), (r, .025, r), IRON, 0, 'metal') for y, r in ((.18, .325), (.43, .362), (.68, .325))]; return m
def chest(open_=True):
    m = Model(); m.box((0, .24, 0), (.5, .24, .3), (120, 70, 36), 0, 'bark'); [m.box((x, .24, 0), (.035, .25, .31), GOLD, 0, 'metal') for x in (-.42, 0, .42)]; m.ball((0, .5, 0), (.44, .16, .25), GOLD, .03, 'warts')
    m.box((0, .72, -.38), (.5, .22, .05), (108, 62, 32), 0, 'bark', rot(x=-20)); rnd = random.Random(2)
    for i in range(16): m.ball((rnd.uniform(-.38, .38), .6 + rnd.uniform(0, .05), rnd.uniform(-.15, .22)), (.05, .012, .05), GOLD, 0, 'metal', rot(x=rnd.uniform(-60, 60), z=rnd.uniform(-40, 40)))
    for x, c in ((-.2, (240, 40, 70)), (.12, (60, 190, 255)), (.28, (90, 240, 130))): m.ball((x, .66, .1), .045, c, 0, 'gem')
    return m
def coins():
    m = Model(); rnd = random.Random(5); m.ball((0, 0, 0), (.62, .32, .42), GOLD, .02, 'warts')
    for i in range(60): a = rnd.uniform(0, 6.28); r = rnd.uniform(0, .85); m.ball((math.cos(a) * .62 * r, .32 * math.sqrt(1 - min(1, r * r)) + .01, math.sin(a) * .42 * r), (.05, .011, .05), GOLD, 0, 'metal', rot(x=rnd.uniform(-50, 50), z=rnd.uniform(-40, 40)))
    return m
def bottles(seed=1):
    m = Model(); rnd = random.Random(seed); cc = [(230, 50, 60), (70, 200, 110), (80, 130, 250), (240, 180, 50), (190, 80, 230), (70, 220, 220)]
    for i in range(6):
        x = -.75 + i * .3; c = rnd.choice(cc); h = rnd.uniform(.12, .24); r = rnd.uniform(.075, .11); m.ball((x, r, 0), (r, r * 1.05, r), c, .02, 'gem'); m.bone((x, r, 0), (x, r + h, 0), .035, .03, lite(c, .4), .04, 'gem'); m.ball((x, r + h + .02, 0), (.032, .03, .032), WOOD, 0, 'bark')
    return m
def cup(col=GOLD, k=1.):
    m = Model(); m.box((0, .06, 0), (.17, .06, .17), (60, 44, 40), 0, 'stone'); m.bone((0, .12, 0), (0, .32, 0), .07, .035, col, .03, 'metal'); m.bone((0, .4, 0), (0, .62, 0), .1, .17, col, .05, 'metal'); m.ball((0, .68, 0), (.17, .05, .17), dark(col, .4), 0, 'metal')
    for s in (-1, 1): m.path([(0 + s * .15, .62, 0), (s * .28, .58, 0), (s * .25, .44, 0), (s * .1, .38, 0)], .018, .018, col, .01, 'metal')
    m.ball((0, .52, .15), .045, (230, 40, 60), 0, 'gem'); return m
def wheel():
    m = Model(); m.ball((0, .1, 0), (1., .13, 1.), WOOD, 0, 'bark'); m.ball((0, .19, 0), (.86, .07, .86), GOLD, 0, 'metal'); n = 18
    for i in range(n): a = 2 * math.pi * i / n; m.box((math.cos(a) * .6, .235, math.sin(a) * .6), (.17, .03, .085), (40, 170, 70) if i == 0 else (200, 26, 30) if i % 2 else (26, 24, 30), 0, 'gem', rot(y=-math.degrees(a)), .01)
    m.ball((0, .24, 0), (.4, .08, .4), (134, 84, 44), 0, 'bark'); m.bone((0, .25, 0), (0, .52, 0), .06, .03, GOLD, .02, 'metal'); m.ball((0, .55, 0), .06, GOLD, 0, 'metal'); [m.bone((0, .42, 0), (.28 * math.cos(a), .42, .28 * math.sin(a)), .02, .02, GOLD, 0, 'metal') for a in (0.4, 1.97, 3.54, 5.1)]; m.ball((.5, .3, .42), .045, (250, 250, 250), 0, 'gem'); return m
def dice():
    m = Model()
    for x, z, a, vals in ((0, 0, 24, (5, 3)), (.55, .22, -18, (2, 6))):
        R = rot(y=a); m.box((x, .2, z), (.17, .17, .17), (240, 60, 50), 0, 'gem', R, .035)
        S = {2: [(-1, -1), (1, 1)], 3: [(-1, -1), (0, 0), (1, 1)], 5: [(-1, -1), (1, -1), (0, 0), (-1, 1), (1, 1)], 6: [(-1, -1), (-1, 0), (-1, 1), (1, -1), (1, 0), (1, 1)]}
        for u, v in S[vals[0]]: m.ball(tuple(V(x, .2, z) + R @ V(u * .09, .2, v * .09)), .034, (250, 246, 236), 0, 'gem')
        for u, v in S[vals[1]]: m.ball(tuple(V(x, .2, z) + R @ V(u * .09, v * .09, .2)), .034, (250, 246, 236), 0, 'gem')
    return m
def slot():
    m = Model(); r = (170, 26, 30); m.box((0, .72, 0), (.36, .7, .28), r, 0, 'gem', None, .04); m.ball((0, 1.45, 0), (.38, .2, .29), GOLD, .02, 'metal'); m.box((0, .92, .3), (.29, .16, .02), (240, 236, 220), 0, 'bone'); m.box((0, .92, .305), (.32, .19, .012), GOLD, 0, 'metal')
    for x, c in ((-.19, (220, 30, 30)), (0, (60, 170, 255)), (.19, (240, 190, 50))): m.box((x, .92, .325), (.08, .14, .01), (250, 248, 240), 0, 'bone'); m.ball((x, .92, .34), (.055, .07, .02), c, 0, 'gem')
    m.box((0, .38, .3), (.24, .09, .03), (40, 30, 30), 0, 'metal'); m.ball((0, .36, .34), (.17, .06, .06), GOLD, 0, 'warts'); m.bone((.4, .8, 0), (.5, 1.25, .05), .03, .025, STEEL, 0, 'metal'); m.ball((.5, 1.3, .05), .07, (230, 40, 40), 0, 'gem'); return m
def vault():
    m = Model(); m.ball((0, 1., 0), (1., 1., .14), (118, 124, 138), 0, 'metal'); m.ball((0, 1., .1), (.8, .8, .1), (150, 156, 172), 0, 'metal'); m.ball((0, 1., .18), (.3, .3, .08), GOLD, 0, 'metal')
    for i in range(12): a = i * math.pi / 6; m.ball((.89 * math.cos(a), 1 + .89 * math.sin(a), .12), .05, GOLD, 0, 'metal')
    for i in range(6): a = i * math.pi / 3 + .2; m.bone((0, 1, .28), (.42 * math.cos(a), 1 + .42 * math.sin(a), .28), .028, .028, STEEL, 0, 'metal'); m.ball((.44 * math.cos(a), 1 + .44 * math.sin(a), .28), .055, GOLD, 0, 'metal')
    return m
def tomb(k=0):
    m = Model(); s = (124, 128, 134); m.box((0, .06, 0), (.4, .07, .2), dark(s, .2), 0, 'stone')
    if k == 1: m.box((0, .62, 0), (.09, .56, .07), s, 0, 'stone'); m.box((0, .78, 0), (.3, .09, .07), s, 0, 'stone')
    else: m.box((0, .4, 0), (.28, .36, .08), s, .02, 'stone'); m.ball((0, .76, 0), (.29, .27, .09), s, .02, 'stone'); m.box((0, .66, .09), (.03, .13, .015), dark(s, .55), 0, 'stone'); m.box((0, .7, .09), (.1, .03, .015), dark(s, .55), 0, 'stone')
    return m
def podium(h=.6): m = Model(); m.box((0, h / 2, 0), (.42, h / 2, .34), (150, 144, 150), 0, 'stone'); m.box((0, h - .03, 0), (.47, .045, .39), (190, 182, 180), 0, 'stone'); m.box((0, h * .5, .35), (.2, .09, .02), GOLD, 0, 'metal'); return m
def bed():
    m = Model(); m.box((0, .3, 0), (.95, .1, .45), WOOD, 0, 'bark'); m.box((0, .45, 0), (.9, .09, .41), (236, 228, 212), 0, 'cloth', None, .05); m.ball((.2, .5, 0), (.72, .13, .45), (150, 40, 46), .03, 'cloth'); m.ball((-.68, .58, 0), (.18, .1, .3), (246, 242, 234), .02, 'cloth')
    m.box((-.97, .55, 0), (.05, .55, .47), dark(WOOD, .1), 0, 'bark'); m.box((.97, .38, 0), (.05, .38, .47), dark(WOOD, .1), 0, 'bark'); return m
def cauldron():
    m = Model(); m.ball((0, .42, 0), (.42, .38, .42), (54, 56, 64), 0, 'metal'); m.ball((0, .7, 0), (.36, .07, .36), (60, 64, 74), 0, 'metal'); m.ball((0, .74, 0), (.3, .05, .3), (110, 250, 120), 0, 'glow')
    for a in (.5, 2.6, 4.7): m.bone((.25 * math.cos(a), .15, .25 * math.sin(a)), (.34 * math.cos(a), 0, .34 * math.sin(a)), .05, .04, (54, 56, 64), 0, 'metal')
    for x, y, r in ((-.1, .8, .07), (.1, .82, .05), (.02, .95, .04), (-.06, 1.08, .025)): m.ball((x, y, 0), r, (150, 255, 150), 0, 'glow')
    return m
def fighter(name, atk=0, **kw):
    b, k, _ = (HEROES.get(name) or FOES[name]); return lambda: b(atk=atk, **dict(k, **kw))
SK = (224, 178, 142)
barkeep = lambda: humanoid(skin=SK, cloth=(226, 218, 200), legs=(70, 52, 40), build=1.35, belly=.9, beard=(130, 74, 36), eye=(90, 60, 40), pads=None)
clerk = lambda: humanoid(skin=SK, robe=(30, 60, 50), hair=(226, 226, 230), beard=(226, 226, 230), eye=(90, 120, 160), build=.92, hunch=.2)
healer = lambda: humanoid(skin=SK, robe=(232, 232, 224), hood=(214, 220, 210), female=True, hair=(176, 82, 38), off='orb', offcol=(120, 255, 150), eye=(90, 200, 120), build=.92)
patron = lambda c, h: (lambda: humanoid(skin=SK, cloth=c, hair=h, beard=h, build=1.1, eye=(80, 60, 50)))
croupier = lambda: humanoid(skin=SK, cloth=(150, 24, 40), female=True, hair=(40, 26, 30), build=.92, eye=(90, 170, 110))
squire = lambda: humanoid(skin=SK, armor=(150, 156, 170), hair=(214, 170, 80), wep='sword', build=.95)
ranger = lambda: humanoid(skin=SK, cloth=(66, 96, 56), hood=(56, 84, 48), cape=(48, 74, 42), wep='bow', build=.95)
cleric = lambda: humanoid(skin=SK, robe=(236, 230, 214), hair=(110, 70, 40), wep='mace', wcol=GOLD, build=1.)
bearer = lambda: humanoid(skin=SK, armor=(126, 116, 100), helm='open', beard=(100, 56, 30), off='shield', offcol=(40, 80, 150), build=1.3)
shadeb = lambda: humanoid(skin=(150, 180, 220), robe=(130, 160, 210), hood=(120, 150, 200), float_=True, ghost=True, eye=(220, 250, 255))

SPR = {}
def sprite(key, make, px, yaw=36, pitch=7):
    """rendered once, kept in build-art/"""
    full = '%s-%g-%g-%g' % (key, px, yaw, pitch)
    if full not in SPR:
        M = make(); sig = hashlib.sha256(repr([(k, [np.asarray(v).round(4).tolist() for v in a if v is not None], c.round(4).tolist(), float(s), t) for k, a, c, s, t in M.p]).encode() + full.encode()).hexdigest()[:20]; f = KEEP / ('s' + sig)
        if f.exists(): SPR[full] = pickle.loads(f.read_bytes())
        else: SPR[full] = render(M, px, yaw=yaw, pitch=pitch); KEEP.mkdir(exist_ok=True); f.write_bytes(pickle.dumps(SPR[full]))
    return SPR[full]
def put(im, spr, x, y, flip=False, turn=0, tint=None, shadow=.45, a=1., rim=None):
    s, ax, ay = spr
    if turn:                              # degrees, about the feet
        h, w = s.shape[:2]; big_ = Image.fromarray((np.clip(np.pad(s, ((w, w), (w, w), (0, 0))), 0, 1) * 255).astype('uint8')); s = np.asarray(big_.rotate(turn, Image.BICUBIC, center=(ax + w, ay + w)), F) / 255; ax += w; ay += w
    if flip: s = s[:, ::-1]; ax = s.shape[1] - ax
    if shadow: w = s.shape[1] * .36; im = im * (1 - shadow * np.exp(-(((X - x) / w) ** 2 + ((Y - y) / (w * .17 + 3)) ** 2) * 1.6))[..., None]
    x0, y0 = int(round(x - ax)), int(round(y - ay)); L = np.zeros((H, W, 4), F); u0, v0 = max(0, -x0), max(0, -y0); u1, v1 = min(s.shape[1], W - x0), min(s.shape[0], H - y0)
    if u1 <= u0 or v1 <= v0: return im
    L[y0 + v0:y0 + v1, x0 + u0:x0 + u1] = s[v0:v1, u0:u1]; c = L[..., :3] * (V(*tint) if tint else 1.); m = L[..., 3:] * a; return im * (1 - m) + c * m
def light(im, amb, lamps):
    """amb: how dark the room is; lamps: x, y, reach, color, strength"""
    L = np.zeros_like(im) + V(*amb)
    for x, y, r, c, k in lamps: L += (np.exp(-(((X - x) / r) ** 2 + ((Y - y) / (r * .85)) ** 2)) * k)[..., None] * C(*c)
    im = im * L
    for x, y, r, c, k in lamps: im = im + (np.exp(-(((X - x) / r) ** 2 + ((Y - y) / (r * .85)) ** 2)) * k * .05)[..., None] * C(*c)
    return im
def vig(im, k=.4): return im * (1 - k * np.clip(((X - 320) / 380) ** 2 + ((Y - 176) / 250) ** 2 - .25, 0, 1))[..., None]
def flame(im, x, y, s=1., c=(255, 150, 50)):
    im = glow(im, x, y - 6 * s, 22 * s, c, .55); m = poly([(x + a * s, y + b * s) for a, b in ((-5, 4), (-6, -4), (-2, -11), (0, -22), (3, -12), (6, -4), (5, 4))], blur=.7); im = over(im, C(*c) * 1.05, m); return over(im, C(255, 240, 180), poly([(x + a * s, y + b * s) for a, b in ((-2.6, 3), (-3, -3), (0, -11), (3, -3), (2.6, 3))], blur=.6))
def planks(col, w=44): b = X % w; i = X // w; return C(*col) * ((.55 + .75 * N(5, 70, 2)) * np.clip(np.minimum(b, w - b) / 2., .3, 1) * (.8 + .3 * ((i * 37) % 11) / 11))[..., None]
def stones(col, bw=62, bh=28):
    row = Y // bh; off = (row % 2) * bw / 2 + (row * 7) % 5; bx, by = (X + off) % bw, Y % bh; i = (row * 131 + ((X + off) // bw).astype(int) * 57) % 97 / 97; e = np.minimum(np.minimum(bx, bw - bx), np.minimum(by, bh - by)) + (N(6, 6, 4) - .5) * 4; b = np.clip(e / 3.2, 0, 1)
    return C(*col) * (.52 + .32 * i + (N(9, 9, 6) - .5) * .75)[..., None] * (.28 + .72 * b[..., None]) + (np.clip(1 - by / 5, 0, 1) * b * .12)[..., None]
def floor(im, hy, col, kind='plank', col2=None):
    d = 60. / np.maximum(4, Y - hy + 26); u = (X - 320) * d / 40; v = d * 9
    if kind == 'plank': t = np.clip((.5 - np.abs((u % 1) - .5)) * 14 / np.maximum(d, .4), .3, 1) * (.75 + .35 * (((u // 1) * 37) % 7) / 7) * (.6 + .6 * N(4, 26, 5)); c = C(*col) * t[..., None]
    elif kind == 'tile':
        q = ((u // 1) + (v // 1)) % 2; j = np.clip((.5 - np.maximum(np.abs((u % 1) - .5), np.abs((v % 1) - .5))) * 22, .4, 1); c = (C(*col) * q[..., None] + C(*(col2 or col)) * (1 - q[..., None])) * (j * (.72 + .4 * N(20, 7, 5)))[..., None]
    else: c = C(*col) * (.55 + .5 * N(20, 6, 6) + .15 * N(4, 3, 7))[..., None]
    return paint(im, np.clip((Y - hy) / 1.5, 0, 1), c * np.clip(.6 + .5 * (Y - hy) / (H - hy), 0, 1.1)[..., None])
def beam(im, y0, y1, col=(84, 54, 32)): m = rect(-5, y0, W + 5, y1); return paint(im, m, C(*col) * ((.5 + .8 * N(70, 5, 3)) * np.clip(1.25 - .7 * (Y - y0) / (y1 - y0), .4, 1.3))[..., None])
def banner(im, x, y, w, h, c, dev=0):
    m = poly([(x - w, y), (x + w, y), (x + w, y + h), (x, y + h + w * .7), (x - w, y + h)]); im = paint(im, m, C(*c) * (.75 + .3 * np.sin((X - x) / 5.) + .25 * (N(8, 30, 5) - .5))[..., None]); g = C(236, 192, 84); cy = y + h * .52; r = w * .55
    im = over(im, g, rect(x - w, y, x + w, y + 4) * .9)
    if dev == 0: e = poly([(x, cy - r * 1.4), (x + r, cy - r * .8), (x + r * .8, cy + r * .6), (x, cy + r * 1.4), (x - r * .8, cy + r * .6), (x - r, cy - r * .8)]); im = over(im, g, e); return over(im, C(*c) * .7, np.maximum(rect(x - 2, cy - r, x + 2, cy + r), rect(x - r * .6, cy - r * .5, x + r * .6, cy - r * .5 + 4)))
    if dev == 1: e = oval(x - r, cy - r, x + r, cy + r); im = over(im, g, e); return over(im, C(*c) * .8, oval(x - r * .45, cy - r * 1.05, x + r * 1.25, cy + r * .65))
    return over(im, g, poly([(x + r * (1.25 if i % 2 == 0 else .5) * math.sin(i * math.pi / 5), cy - r * (1.25 if i % 2 == 0 else .5) * math.cos(i * math.pi / 5)) for i in range(10)]))
def window(im, x, y, w, h, night=True):
    m = np.maximum(rect(x - w, y, x + w, y + h), oval(x - w, y - w, x + w, y + w)); sk = vgrad([(0, (16, 22, 60)), (int(y + h), (50, 70, 120)), (H, (50, 70, 120))] if night else [(0, (120, 176, 230)), (int(y + h), (250, 236, 204)), (H, (250, 236, 204))])
    if night: rs = np.random.RandomState(int(x)); st = rs.rand(H, W) > .994; sk[st] = .9
    fr = np.maximum(rect(x - w - 5, y, x + w + 5, y + h + 5), oval(x - w - 5, y - w - 5, x + w + 5, y + w + 5)); im = paint(im, fr, C(96, 84, 78) * (.6 + .6 * N(8, 8, 3))[..., None]); b = np.minimum(np.abs(X - x), np.abs((Y - y) % 24 - 12)) > 1.4; return paint(im, m, sk * (.2 + .8 * b)[..., None])
def fireplace(im, x, y, w=72, h=92):
    o = rect(x - w, y - h, x + w, y); im = paint(im, rect(x - w - 26, y - h - 34, x + w + 26, y), stones((140, 126, 120), 40, 20)); im = beam_at(im, x - w - 36, y - h - 40, x + w + 36, y - h - 24); a = np.maximum(rect(x - w, y - h * .6, x + w, y), oval(x - w, y - h, x + w, y - h * .2)); im = paint(im, a, C(20, 12, 12) * np.ones((H, W, 1), F)); im = glow(im, x, y - 26, w * .9, (255, 120, 40), .75 * 1)
    for lx, lr in ((-24, -4), (6, 5), (22, -2)): im = over(im, C(74, 42, 26), poly([(x + lx - 26, y - 5 + lr), (x + lx + 24, y - 13 - lr), (x + lx + 26, y - 4 - lr), (x + lx - 24, y + 3 + lr)]))
    for dx, s in ((-30, 1.5), (-14, 2.4), (4, 3.), (20, 2.2), (34, 1.4)): im = flame(im, x + dx, y - 10, s)
    return im
def beam_at(im, x0, y0, x1, y1): return paint(im, rect(x0, y0, x1, y1), C(110, 70, 42) * ((.5 + .8 * N(60, 5, 3)) * np.clip(1.3 - .6 * (Y - y0) / (y1 - y0), .4, 1.3))[..., None])
def candle(im, x, y, h=14): return flame(over(im, C(240, 230, 204), rect(x - 2, y - h, x + 2, y)), x, y - h - 2, .42)
def shelf(im, x0, x1, y): return paint(im, rect(x0, y, x1, y + 7), C(118, 76, 44) * ((.5 + .8 * N(60, 5, 3)) * np.clip(1.3 - .8 * (Y - y) / 7, .4, 1.3))[..., None])
WARM = (255, 170, 90)

# ---- places ----
def tavern():
    im = planks((120, 80, 50)); im = beam(im, 34, 50); im = beam(im, 0, 12); im = floor(im, 214, (128, 84, 52)); im = fireplace(im, 130, 214)
    for x in (400, 452, 504, 556, 608): im = put(im, sprite('barrel', barrel, 58), x, 128 if x % 104 else 128, shadow=0)
    im = shelf(im, 372, 640, 128); im = put(im, sprite('bottles1', lambda: bottles(1), 66, 0), 440, 196, shadow=0); im = put(im, sprite('bottles2', lambda: bottles(4), 66, 0), 560, 196, shadow=0); im = shelf(im, 372, 640, 196)
    im = put(im, sprite('barkeep', barkeep, 104, -20), 500, 300, shadow=0); im = put(im, sprite('patronA', patron((60, 84, 110), (60, 40, 30)), 96), 250, 262)
    im = paint(im, rect(388, 236, 640, 300), planks((104, 64, 38), 34) * 1.05); im = shelf(im, 380, 640, 230); im = put(im, sprite('table', table, 118), 200, 332); im = put(im, sprite('patronB', patron((116, 50, 44), (120, 70, 30)), 100, 30), 70, 336); im = put(im, sprite('patronC', patron((70, 96, 58), (170, 120, 60)), 100, 36), 330, 340, True)
    return vig(light(im, (.42, .36, .4), [(130, 190, 190, (255, 150, 70), 1.5), (500, 150, 170, WARM, .85), (200, 240, 90, WARM, .5)]))
def inn():
    im = paint(planks((110, 78, 54)), rect(0, 60, 640, 178), C(196, 176, 142) * (.72 + .4 * N(30, 30, 3))[..., None]); im = beam(im, 48, 62); im = beam(im, 0, 10); [None for _ in ()]
    for x in (0, 212, 428, 632): im = paint(im, rect(x - 7, 0, x + 7, 214), C(88, 56, 34) * (.55 + .7 * N(5, 60, 4))[..., None])
    im = floor(im, 214, (134, 90, 56)); im = window(im, 530, 96, 38, 64); im = window(im, 60, 96, 26, 60); im = fireplace(im, 320, 214, 66, 86)
    im = put(im, sprite('bed', bed, 118, 24), 540, 300)
    for i, (n, f, x) in enumerate((('squire', squire, 112), ('ranger', ranger, 186), ('cleric', cleric, 262), ('bearer', bearer, 382))): im = put(im, sprite(n, f, 100, 30), x, 312 + (i % 2) * 12, x > 300)
    im = candle(im, 470, 214, 16); return vig(light(im, (.44, .4, .5), [(320, 190, 210, (255, 156, 76), 1.35), (530, 120, 100, (130, 160, 255), .4), (470, 200, 90, WARM, .5)]))
def casino():
    im = stones((92, 84, 104)); im = paint(im, rect(0, 40, 640, 200), C(120, 24, 44) * (.7 + .35 * np.abs(np.sin(X / 20.)) + .2 * (N(10, 40, 3) - .5))[..., None]); im = beam(im, 30, 44, (150, 104, 40)); im = beam(im, 196, 208, (150, 104, 40)); im = floor(im, 208, (40, 120, 76), 'tile', (26, 76, 52)); im = banner(im, 320, 44, 46, 92, (30, 100, 60), 2)
    for x in (52, 154, 474, 576): im = put(im, sprite('slot', slot, 104, 0), x, 262)
    im = put(im, sprite('croupier', croupier, 108, 0), 320, 290, shadow=.2); t = oval(196, 252, 444, 372); im = paint(im, oval(188, 250, 452, 384), C(120, 74, 40) * (.6 + .6 * N(20, 6, 3))[..., None]); im = paint(im, t, C(22, 120, 66) * (.75 + .3 * N(6, 6, 9))[..., None]); im = put(im, sprite('wheel', wheel, 78, 10, 34), 320, 312); im = put(im, sprite('dice', dice, 62, 20, 24), 218, 334); im = put(im, sprite('coins', coins, 46), 408, 326)
    im = put(im, sprite('coins', coins, 46), 60, 334); im = put(im, sprite('coins2', coins, 62), 580, 338); L = []
    for x in (94, 214, 426, 546): im = over(im, C(150, 110, 50), rect(x - 1, 0, x + 1, 64)); im = over(im, C(80, 255, 150), oval(x - 13, 62, x + 13, 92, blur=.6)); im = over(im, C(150, 110, 50), np.maximum(rect(x - 14, 60, x + 14, 65), rect(x - 10, 90, x + 10, 94))); im = glow(im, x, 77, 34, (90, 255, 160), .55); L.append((x, 100, 120, (120, 255, 170), .62))
    return vig(light(im, (.5, .44, .5), L + [(320, 300, 170, (255, 226, 170), .75)]))
def bank():
    im = stones((176, 168, 166), 90, 40); im = floor(im, 220, (206, 198, 192), 'tile', (92, 70, 74)); im = put(im, sprite('vault', vault, 92, 0, 0), 320, 222, shadow=.3)
    for px in (60, 196, 444, 580): m = np.maximum(rect(px - 21, 0, px + 21, 236), np.maximum(rect(px - 29, 222, px + 29, 242), rect(px - 29, 0, px + 29, 18))); sh = np.clip(1.1 - ((X - px + 7) / 25.) ** 2, .2, 1); im = paint(im, m, C(222, 212, 206) * (sh * (.8 + .2 * np.sin((X - px) * 1.1)) * (.72 + .45 * N(9, 30, 13)))[..., None])
    im = banner(im, 128, 26, 24, 88, (30, 56, 120), 2); im = banner(im, 512, 26, 24, 88, (30, 56, 120), 2)
    im = put(im, sprite('clerk', clerk, 104, -10), 492, 308, True, shadow=0); im = paint(im, rect(396, 262, 640, 352), planks((112, 58, 40), 30)); im = shelf(im, 388, 640, 256); im = put(im, sprite('scoins', coins, 40), 430, 258, shadow=0); im = candle(im, 566, 256); im = put(im, sprite('scoins', coins, 40), 612, 258, shadow=0)
    im = put(im, sprite('chest', chest, 122, 22), 110, 328); im = put(im, sprite('coins3', coins, 84), 226, 342); im = put(im, sprite('chest2', chest, 84, -24), 306, 300); return vig(light(im, (.62, .6, .66), [(320, 130, 170, (255, 226, 170), .6), (130, 300, 140, (255, 206, 110), .5), (560, 240, 110, WARM, .5)]))
def shop():
    im = planks((104, 78, 58)); im = beam(im, 0, 14); im = floor(im, 226, (112, 82, 58))
    for y in (92, 158):
        for k, x in enumerate((90, 230, 410, 550)): im = put(im, sprite('bott%d' % ((y + k) % 5), lambda s=(y + k) % 5: bottles(s + 7), 66, 0), x, y, shadow=0)
        im = shelf(im, 20, 304, y); im = shelf(im, 336, 620, y)
    rnd = random.Random(4)
    for x in range(30, 630, 46):          # herbs
        g = [(x + rnd.uniform(-13, 13), 14 + rnd.uniform(18, 44)) for _ in range(16)]; im = over(im, C(*rnd.choice([(86, 130, 62), (126, 140, 70), (150, 100, 130), (70, 110, 80)])), poly(*[[(x - 1, 12), (x + 1, 12), (a + 3, b), (a - 3, b - 2)] for a, b in g]) * .9)
    im = put(im, sprite('healer', healer, 116, 24), 452, 328); im = put(im, sprite('cauldron', cauldron, 112), 190, 334); im = put(im, sprite('barrelb', barrel, 78), 590, 318); im = put(im, sprite('wbottles', lambda: bottles(12), 92, 0), 330, 340); im = put(im, sprite('barrelb', barrel, 78), 40, 322)
    return vig(light(im, (.5, .48, .5), [(190, 240, 170, (120, 255, 140), .95), (500, 200, 190, WARM, .85), (330, 40, 200, WARM, .35)]))
def tilt():
    """the lists, 224 rows, to joust in"""
    im = tents(sky(9), 66, ((60, 26, (190, 40, 44)), (180, 22, (40, 80, 170)), (330, 28, (60, 130, 70)), (460, 22, (190, 140, 40)), (580, 28, (130, 50, 140)))); return np.clip(vig(lists(im, 140), .1)[:224], 0, 1)
def achieve():
    im = stones((120, 104, 104)); im = floor(im, 268, (130, 40, 44), 'tile', (92, 26, 34)); 
    for i, (x, c) in enumerate(((70, (150, 30, 34)), (320, (110, 30, 110)), (570, (150, 30, 34)))): im = banner(im, x, 10, 34, 96, c, (0, 2, 0)[i])
    for x in (195, 445):
        for a in (-.6, .6): im = put(im, sprite('sword%g' % a, lambda a=a: (lambda m: (weapon(m, 'great', (0, .7, 0), (math.sin(a), -math.cos(a), 0)), m)[1])(Model()), 104, 0, 0), x + a * 42, 128, shadow=0)
        im = put(im, sprite('wshield%d' % x, lambda x=x: (lambda m: (shield(m, (0, .5, 0), .42, (40, 70, 150) if x < 300 else (30, 110, 60), f=(0, 0, 1)), m)[1])(Model()), 84, 0, 0), x, 120, shadow=0)
    for y, xs in ((190, (70, 160, 250, 390, 480, 570)), (262, (70, 160, 250, 390, 480, 570))):
        for k, x in enumerate(xs): c = [(232, 182, 70), (190, 196, 210), (190, 120, 70)][(k + y) % 3]; im = put(im, sprite('cup%d' % ((k + y) % 3), lambda c=c: cup(c), 70, 20), x, y, shadow=0)
        im = shelf(im, 24, 298, y); im = shelf(im, 342, 616, y)
    im = put(im, sprite('pod', lambda: podium(.6), 116, 0), 320, 336); im = put(im, sprite('bigcup', cup, 140, 20), 320, 268, shadow=0); im = glow(im, 320, 210, 70, (255, 220, 130), .3); return vig(light(im, (.56, .5, .56), [(320, 200, 170, (255, 224, 150), .95), (100, 160, 150, WARM, .45), (540, 160, 150, WARM, .45)]))
def guild():
    im = stones((112, 104, 112)); im = floor(im, 222, (104, 78, 60)); c = [(150, 30, 34), (34, 64, 150), (36, 110, 58), (120, 40, 130), (190, 130, 30), (30, 100, 120), (150, 30, 34)]
    for i, x in enumerate((44, 136, 228, 320, 412, 504, 596)): im = banner(im, x, 22, 33, 104, c[i], i % 3)
    im = beam(im, 6, 24, (110, 74, 44)); im = paint(im, poly([(270, 222), (370, 222), (470, 352), (170, 352)]), C(140, 26, 34) * (.7 + .3 * N(5, 5, 8))[..., None]); im = put(im, sprite('Lord', fighter('Lord Castellan Ruarc'), 112, 0), 320, 306)
    for n, x, f in (('Dame Orlaith', 208, 0), ('Captain Thane Vorr', 108, 0), ('Seris Moonwhisper', 434, 1), ('Kael the Twice-Scarred', 540, 1)): im = put(im, sprite(n, fighter(n), 104, 30), x, 326 + (x % 3) * 5, bool(f))
    L = []
    for x in (90, 274, 366, 550): im = over(im, C(50, 40, 40), rect(x - 3, 146, x + 3, 176)); im = flame(im, x, 144, 1.); L.append((x, 150, 130, WARM, .7))
    return vig(light(im, (.5, .47, .54), L + [(320, 280, 170, (255, 224, 180), .5)]))
def train():
    im = planks((122, 84, 52)); im = beam(im, 22, 36); im = beam(im, 176, 190); im = window(im, 84, 78, 34, 82, False); im = window(im, 556, 78, 34, 82, False); im = banner(im, 320, 36, 36, 92, (150, 30, 34), 0)
    for rx in (190, 250, 390, 450):
        for a in (-.32, .32): im = over(im, C(190, 196, 208), mask(lambda d, s: d.line([((rx - math.sin(a) * 40) * s, (104 - math.cos(a) * 44) * s), ((rx + math.sin(a) * 36) * s, (104 + math.cos(a) * 40) * s)], fill=255, width=int(3.4 * s))))
        im = over(im, C(110, 70, 40), oval(rx - 14, 90, rx + 14, 118)); im = over(im, C(214, 170, 80), oval(rx - 5, 99, rx + 5, 109))
    im = floor(im, 208, (214, 180, 126), 'sand'); im = put(im, sprite('barrelb', barrel, 78), 46, 268); im = put(im, sprite('tableT', table, 90), 590, 262); im = put(im, sprite('BrannocS', fighter('Sergeant Brannoc', 1), 132), 420, 330, True); im = put(im, sprite('WarriorS', fighter('WarriorF', 1), 128), 214, 330)
    im = put(im, sprite('Wenna', fighter('Old Wenna of the Staff'), 88), 540, 280, True); return vig(light(im, (.68, .64, .66), [(84, 130, 170, (255, 236, 190), .6), (556, 130, 170, (255, 236, 190), .6), (320, 280, 200, (255, 230, 190), .3)]))
def dungeon():
    im = stones((104, 92, 90)); arch = np.maximum(rect(232, 130, 408, 262), oval(232, 42, 408, 218)); rim = np.maximum(rect(208, 130, 432, 262), oval(208, 18, 432, 242)); ang = np.arctan2(Y - 130, X - 320); v = np.where(Y < 130, np.clip(np.abs(np.sin(ang * 9)) * 7, .25, 1), np.clip(np.abs(np.sin(Y / 26 * math.pi)) * 7, .25, 1))
    im = paint(im, rim, C(136, 120, 112) * ((.6 + .5 * N(8, 8, 8)) * v)[..., None]); im = paint(im, arch, C(10, 8, 16) * np.ones((H, W, 1), F)); im = floor(im, 260, (110, 98, 94), 'tile', (88, 78, 78))
    for i in range(9): yy = 352 - i * 14 * (1 - i * .035); w = 150 - i * 11; m = rect(320 - w, yy - 14, 320 + w, yy); im = paint(im, m, C(130, 116, 108) * ((1.02 - i * .1) * (.65 + .5 * N(12, 5, 11)) * np.where(Y < yy - 9, 1.25, .62))[..., None])
    for ex, ey, k in ((290, 120, 1), (304, 121, 1), (344, 158, .8), (354, 158, .8), (318, 88, .7), (326, 88, .7)): im = glow(im, ex, ey, 3.2 * k, (255, 60, 30), 1.3)
    for n, x, y, f in (('Skeleton Guard', 118, 330, 0), ('Skeleton Guard', 522, 330, 1)): im = put(im, sprite('SkG', fighter(n), 122, 34), x, y, bool(f))
    L = []
    for x in (170, 470): im = over(im, C(50, 38, 34), np.maximum(rect(x - 4, 134, x + 4, 172), rect(x - 9, 142, x + 9, 146))); im = flame(im, x, 130, 1.5); L.append((x, 130, 150, (255, 150, 66), 1.35))
    return vig(light(im, (.3, .29, .38), L), .5)
def boss():
    im = stones((92, 68, 72)); im = floor(im, 258, (92, 70, 70), 'tile', (70, 52, 56)); im = glow(im * .8, 320, 170, 220, (190, 30, 16), .5); sh = sprite('BossS', fighter('Ironhide Minotaur', 0), 150, 0); im = put(im, sh, 320, 338, shadow=.7, tint=(.16, .1, .14))
    im = put(im, sprite('WarriorB', fighter('Warrior'), 62, 90), 320, 346, tint=(.75, .62, .62)); L = [(320, 330, 120, (255, 120, 60), .9)]
    for x in (66, 574): im = over(im, C(40, 30, 30), rect(x - 5, 170, x + 5, 290)); im = flame(im, x, 166, 2.2, (255, 90, 40)); L.append((x, 160, 190, (255, 90, 46), 1.4))
    im = light(im, (.42, .34, .4), L)
    ex = 320
    for s in (-1, 1): im = glow(im, ex + s * 11, 72, 7, (255, 70, 20), 1.5); im = glow(im, ex + s * 11, 72, 2.6, (255, 240, 150), 1.4)
    return vig(im, .55)
def dragons():
    r = C(104, 58, 50) * ((N(46, 40, 1) * .7 + N(12, 12, 2) * .45)[..., None] * 1.05 + .05); op = np.sqrt(((X - 250) / 270.) ** 2 + ((Y - 130) / 140.) ** 2) + (N(30, 30, 7) - .5) * .5; sky = vgrad([(0, (24, 8, 26)), (120, (130, 34, 30)), (230, (255, 130, 48)), (352, (255, 180, 80))]) * (.72 + .5 * N(90, 24, 5))[..., None]; a = np.clip((1. - op) * 7, 0, 1); im = paint(r, a, sky); im += np.exp(-((op - 1.03) / .07) ** 2)[..., None] * C(255, 110, 40) * .4
    mt = 206 - 60 * np.abs(((X / 140.) % 2) - 1) - 34 * N(50, 900, 3); im = paint(im, np.clip((Y - mt) / 2, 0, 1) * a, C(64, 26, 32) * (.6 + .7 * N(20, 14, 9))[..., None])
    for sx, l, w in ((30, 120, 22), (90, 74, 14), (560, 90, 18), (610, 150, 26), (500, 50, 11)): im = paint(im, poly([(sx - w, 0), (sx + w, 0), (sx + 2, l)]), C(84, 48, 46) * (np.clip(1.1 - np.abs(X - sx + w * .3) / w, .25, 1) * (.5 + .7 * N(9, 20, 21)))[..., None])
    pile = 276 - 30 * np.exp(-((X - 380) / 190.) ** 2) - 8 * N(26, 900, 31); co = cel(5.6, 3.8, 1); gold = C(240, 180, 60) * (np.clip(1.15 - co * 1.25, .12, 1.2) * (.62 + .55 * N(24, 10, 33)))[..., None]; g = np.random.RandomState(4).rand(H, W); gold[(co < .16) & (g > .7)] = (1, .97, .82); im = paint(im, np.clip((Y - pile) / 2, 0, 1), gold)
    im = put(im, sprite('RedBig', fighter('The Red Dragon'), 143, 30), 356, 306, True, shadow=.6)
    im = paint(im, np.clip((Y - 312 + 10 * N(40, 900, 12) - 14 * np.exp(-((X - 520) / 90.) ** 2)) / 2, 0, 1), gold * .9); im = put(im, sprite('chest', chest, 122, 22), 548, 346); im = put(im, sprite('WarriorL', fighter('Warrior'), 66, 60), 96, 334, tint=(.8, .66, .6))
    rnd = random.Random(8)
    for i in range(34): gx, gy = rnd.uniform(0, W), rnd.uniform(306, 350); c = rnd.choice([(255, 50, 70), (60, 220, 255), (80, 255, 130), (210, 100, 255)]); im = over(im, C(*c), poly([(gx, gy - 4), (gx + 4, gy), (gx, gy + 4), (gx - 4, gy)])); im = glow(im, gx - 1, gy - 1, 2.4, (255, 255, 255), .5)
    return vig(im * .98, .3)
def woods(top, mid, low, fogc, seed=12, gap=(200, 440), leafc=(6, 20, 12), hy=262):
    rnd = random.Random(seed); im = vgrad([(0, top), (170, mid), (hy, low), (352, low)]); fog = C(*fogc)
    for layer, (n, w, y1, dk) in enumerate(((16, 5, hy - 8, .62), (11, 9, hy + 8, .4), (7, 16, hy + 26, .2))):
        PP = []
        for i in range(n):
            x = (i + rnd.random()) * W / n
            if layer == 2 and gap[0] < x < gap[1]: x = rnd.choice([rnd.uniform(0, gap[0] - 40), rnd.uniform(gap[1] + 40, 640)])
            PP += trunk(rnd, x, w * rnd.uniform(.75, 1.25), y1, rnd.uniform(-.1, .1))
        im = paint(im, mask(polys(PP)), (fog * dk * .75 + C(10, 14, 16)) * (.72 + .5 * N(5, 30, layer))[..., None])
        if leafc: im = over(im, fog * dk * .62 + C(*leafc), np.clip((N(30, 24, 20 + layer) - .5 + np.clip((100 - Y) / 170, -.6, .5)) * 9, 0, 1) * .92)
        im = over(im, fog, np.clip(N(120, 26, 40 + layer) * 1.5 - .45, 0, 1) * np.clip(1 - np.abs(Y - hy) / 60, 0, 1) * (.55 - layer * .12))
    return im, rnd
def ground(im, rnd, hy, gr, dirt, tuftc, path=True):
    g = np.clip((Y - hy - 9 * (N(60, 500, 9) - .5)) / 4, 0, 1); p = np.clip(1 - np.abs(X - 320 - 30 * np.sin(Y / 24)) / (60 + (Y - hy) * 2.6), 0, 1) ** .6 * (1 if path else 0); q = C(*gr) * (.5 + N(6, 3, 1))[..., None] * (1 - p[..., None]) + C(*dirt) * (.55 + N(12, 4, 2) * .85)[..., None] * p[..., None]; im = paint(im, g, q * (1.12 - .35 * np.clip((Y - hy) / 90, 0, 1))[..., None]); T = []
    for i in range(520):
        a, b = rnd.uniform(0, W), rnd.uniform(hy + 5, 354); h = 5 + (b - hy) * .13
        if path and abs(a - 320) < 40 + (b - hy) * 2 and rnd.random() < .88: continue
        for k in range(4): dx = rnd.uniform(-3, 3); T.append([(a + dx - .8, b), (a + dx + .8, b), (a + dx * 2.2, b - h * rnd.uniform(.6, 1.2))])
    return over(im, C(*tuftc), mask(polys(T)) * .75)
def hunt():
    im, rnd = woods((14, 18, 44), (34, 68, 82), (72, 116, 106), (124, 168, 158)); 
    m = oval(286, 40, 350, 104); im = paint(im, m * .0, im); im = glow(im, 318, 72, 200, (190, 226, 230), .4); im = ground(im, rnd, 262, (36, 66, 36), (96, 80, 58), (74, 122, 58))
    for ex, ey in ((60, 226), (72, 226), (584, 214), (595, 214), (520, 238), (529, 238)): im = glow(im, ex, ey, 3.4, (255, 210, 60), 1.4)
    im = put(im, sprite('RangerH', fighter('Rogue', 1), 124, 34), 178, 332); im = put(im, sprite('WolfH', fighter('Dire Wolf', 1), 138, 34), 438, 330, True); return vig(im, .5)
def cemetery():
    im, rnd = woods((10, 10, 34), (36, 44, 92), (84, 96, 140), (120, 136, 180), 31, (120, 520), None, 236); m = oval(430, 26, 516, 112); im = glow(im, 473, 69, 190, (170, 190, 255), .5); im = paint(im, m, C(236, 238, 250) * (N(16, 16, 3) * .35 + .74)[..., None])
    im = ground(im, rnd, 236, (44, 62, 52), (80, 74, 70), (84, 110, 84), False)
    for x, y, k, s, yw in ((90, 262, 0, 62, 10), (180, 254, 1, 58, -12), (262, 258, 0, 54, 16), (420, 256, 0, 56, -10), (560, 262, 1, 64, 12), (70, 330, 1, 104, 16), (200, 322, 0, 96, -8), (474, 318, 0, 92, 14), (590, 338, 0, 110, -14)): im = put(im, sprite('tomb%d%d' % (k, x), lambda k=k: tomb(k), s, yw), x, y, tint=(.62, .68, .86))
    im = glow(im, 330, 220, 80, (120, 170, 255), .35); im = put(im, sprite('Ghost', shadeb, 122, 20), 330, 316, shadow=0, a=.72, tint=(.9, 1., 1.15)); f = np.clip(N(110, 20, 60) * 1.7 - .55, 0, 1) * np.clip(1 - np.abs(Y - 330) / 46, 0, 1); return vig(over(im, C(140, 156, 200), f * .55), .5)
def sky(seed=3): im = vgrad([(0, (54, 96, 176)), (130, (140, 180, 224)), (210, (250, 226, 190)), (352, (250, 226, 190))]); return over(im, C(255, 250, 244), np.clip(N(110, 24, seed) * 2.6 - 1.25, 0, 1) * np.clip(1 - Y / 220., 0, 1) * .85)
def castle(im, x, y, s=1., c=(150, 142, 152)):
    pp = []
    for tx, w, h in ((-120, 24, 110), (-62, 20, 150), (0, 34, 128), (62, 20, 150), (120, 24, 110)):
        pp.append([(x + (tx - w) * s, y), (x + (tx - w) * s, y - h * s), (x + (tx + w) * s, y - h * s), (x + (tx + w) * s, y)]); n = 4
        for i in range(n): a = tx - w - 3 + i * (2 * w + 6) / (n - .45); pp.append([(x + a * s, y - (h + 14) * s), (x + (a + w * .34) * s, y - (h + 14) * s), (x + (a + w * .34) * s, y - (h - 4) * s), (x + a * s, y - (h - 4) * s)])
    pp.append([(x - 120 * s, y), (x - 120 * s, y - 78 * s), (x + 120 * s, y - 78 * s), (x + 120 * s, y)]); m = poly(*pp); row = (Y // (9 * s + 3)); im = paint(im, m, C(*c) * ((.74 + .3 * N(9, 7, 3)) * np.where(((X + (row % 2) * 9 * s) % (18 * s) < 1.3) | (Y % (9 * s + 3) < 1.2), .75, 1) * (1.12 - .35 * np.clip((X - x + 120 * s) / (240 * s), 0, 1)))[..., None])
    g = np.maximum(rect(x - 17 * s, y - 40 * s, x + 17 * s, y), oval(x - 17 * s, y - 60 * s, x + 17 * s, y - 24 * s)); im = paint(im, g, C(40, 28, 26) * (.7 + .5 * (np.abs((X - x) % (7 * s)) < 1.4))[..., None])
    for tx in (-62, 62):
        im = over(im, C(70, 50, 44), rect(x + tx * s - 1, y - 196 * s, x + tx * s + 1, y - 160 * s)); im = over(im, C(196, 36, 40), poly([(x + tx * s, y - 196 * s), (x + (tx + 34) * s, y - 186 * s), (x + tx * s, y - 176 * s)]))
        for wy in (120, 88): im = over(im, C(50, 40, 50), rect(x + (tx - 3) * s, y - (wy + 14) * s, x + (tx + 3) * s, y - wy * s))
    return im
def hills(im, *hh):
    for i, (b, h, c) in enumerate(hh): t = b - h * N(90 - i * 20, 900, 5 + i); im = paint(im, np.clip((Y - t) / 1.5, 0, 1), C(*c) * (.8 + .4 * N(14, 8, 9))[..., None])
    return im
def chargen():
    im = glow(sky(), 320, 210, 220, (255, 226, 160), .35); im = hills(im, (222, 60, (120, 140, 170)), (236, 30, (96, 130, 110))); im = castle(im, 320, 246, 1.05); im = ground(im, random.Random(3), 240, (78, 118, 52), (186, 152, 106), (120, 160, 72))
    for n, x in (('Warrior', 190), ('RogueF', 322), ('Mage', 456)): im = put(im, sprite('N' + n, fighter(n), 128, 24), x, 334, n == 'Mage')
    return vig(im, .28)
def pvp():
    im = vgrad([(0, (48, 40, 92)), (110, (176, 84, 104)), (212, (255, 178, 96)), (352, (255, 178, 96))]); im = glow(im, 320, 206, 130, (255, 226, 140), .6); im = over(im, C(255, 160, 130), np.clip(N(110, 16, 3) * 2.4 - 1.1, 0, 1) * np.clip(1 - Y / 190., 0, 1) * .6); im = hills(im, (222, 60, (112, 76, 112)), (236, 34, (78, 62, 86))); im = ground(im, random.Random(9), 238, (86, 100, 50), (172, 132, 88), (136, 146, 70))
    im = put(im, sprite('WpA', fighter('Warrior', 1), 134), 226, 334); im = put(im, sprite('RpB', fighter('RogueF', 1), 130), 412, 334, True); return vig(glow(im, 320, 196, 26, (255, 240, 200), .9), .35)
def tents(im, y, xs):
    for i, (x, w, c) in enumerate(xs): m = poly([(x - w, y), (x - w, y - w * .75), (x, y - w * 1.6), (x + w, y - w * .75), (x + w, y)]); s = ((X - x) / (w * .34) * np.where(Y < y - w * .75, np.clip(w * .85 / np.maximum(4, Y - (y - w * 1.6)), 1, 9), 1)) // 1 % 2; im = paint(im, m, (C(*c) * s[..., None] + C(236, 226, 206) * (1 - s[..., None])) * (.8 + .3 * N(8, 20, 3) - .3 * (X - x) / (2 * w))[..., None]); im = over(im, C(*c), poly([(x, y - w * 1.6 - 22), (x + 20, y - w * 1.6 - 15), (x, y - w * 1.6 - 8)])); im = over(im, C(80, 60, 50), rect(x - 1, y - w * 1.6 - 22, x + 1, y - w * 1.6))
    return im
def lists(im, hy=200):
    """the tilt yard: stands full of people, tents, sand"""
    rnd = random.Random(6); im = paint(im, rect(0, hy - 64, 640, hy), planks((120, 84, 54), 30))
    for row in range(4):
        for i in range(54): x = i * 12.2 + (row % 2) * 6 + rnd.uniform(-2, 2); y = hy - 58 + row * 13; c = rnd.choice([(180, 50, 50), (60, 90, 170), (80, 130, 70), (190, 150, 60), (130, 70, 140), (150, 110, 80)]); im = over(im, C(*c) * rnd.uniform(.7, 1), oval(x - 6, y, x + 6, y + 17)); im = over(im, C(*rnd.choice([(226, 180, 146), (180, 130, 96), (240, 200, 166)])), oval(x - 3.6, y - 6, x + 3.6, y + 2.4))
    for x in range(0, 641, 80): im = paint(im, rect(x - 3, hy - 92, x + 3, hy + 2), C(110, 74, 46) * np.ones((H, W, 1), F)); im = over(im, C(*((196, 36, 40) if x % 160 else (40, 70, 160))), poly([(x, hy - 114), (x + 26, hy - 106), (x, hy - 97)])); im = over(im, C(80, 60, 50), rect(x - 1, hy - 114, x + 1, hy - 90))
    im = paint(im, rect(0, hy - 18, 640, hy + 3), C(150, 104, 62) * (.6 + .5 * N(50, 4, 3))[..., None]); return floor(im, hy, (216, 180, 124), 'sand')
RA = lambda lift=.16: rider(lift=lift, armor=(150, 158, 178), plume=(200, 30, 36), coat=(170, 28, 34), cloth=(190, 36, 40)); RB = lambda lift=.16: rider(lift=lift, armor=(70, 74, 90), plume=(60, 80, 200), coat=(36, 58, 150), cloth=(40, 66, 160), horse=(196, 190, 184), mane=(90, 86, 92), shieldc=(36, 60, 150))
def rail(im, y, s=1.): 
    im = paint(im, rect(0, y - 34 * s, 640, y - 26 * s), C(214, 206, 192) * (.7 + .4 * N(50, 4, 6))[..., None])
    for x in range(10, 640, 72): im = paint(im, rect(x - 4, y - 38 * s, x + 4, y), C(170, 40, 44) * np.ones((H, W, 1), F))
    return im
def joust():
    im = tents(sky(9), 150, ((60, 40, (190, 40, 44)), (180, 30, (40, 80, 170)), (330, 44, (60, 130, 70)), (460, 32, (190, 140, 40)), (580, 42, (130, 50, 140)))); im = lists(im, 214); im = put(im, sprite('RiderB', RB, 122, 26), 474, 306, True); im = rail(im, 318); im = put(im, sprite('RiderA', RA, 128, 26), 160, 338); return vig(im, .25)
def world():
    im = stones((96, 86, 100)); im = floor(im, 270, (84, 74, 90), 'tile', (60, 52, 70)); im = banner(im, 60, 0, 40, 170, (60, 30, 110), 2); im = banner(im, 580, 0, 40, 170, (60, 30, 110), 2)
    for x, h, n, y in ((172, .62, 'Rogue', 0), (468, .44, 'MageF', 0), (320, .92, 'Warrior', 0)): im = put(im, sprite('pod%g' % h, lambda h=h: podium(h), 112, 0), x, 336); im = put(im, sprite('W' + n, fighter(n), 104, 18), x, 336 - h * 112 + 5, x > 400, shadow=0); im = glow(im, x, 336 - h * 112 - 70, 70, (255, 220, 140), .16)
    b = np.zeros((H, W), F)
    for x in (172, 320, 468): b = np.maximum(b, np.clip(1 - np.abs(X - x) / (14 + Y * .2), 0, 1) * np.clip(1 - Y / 340., 0, 1))
    return vig(over(light(im, (.5, .46, .58), [(320, 180, 190, (255, 224, 160), .85), (172, 230, 110, (255, 220, 170), .45), (468, 230, 110, (255, 220, 170), .45)]), C(255, 236, 190), b * .2), .5)
def victory():
    im = vgrad([(0, (60, 90, 170)), (130, (240, 160, 120)), (236, (255, 226, 150)), (352, (255, 226, 150))]); a = np.arctan2(Y - 200, X - 320); im = over(im, C(255, 246, 200), np.clip(np.sin(a * 22) * 3, 0, 1) * np.clip(1 - np.hypot(X - 320, Y - 200) / 420, 0, 1) * .3); im = glow(im, 320, 200, 120, (255, 244, 190), .7); im = hills(im, (240, 60, (150, 110, 140)), (256, 36, (96, 100, 96))); im = castle(im, 540, 250, .5); im = ground(im, random.Random(2), 262, (92, 124, 58), (180, 150, 100), (140, 166, 80), False)
    d = put(im, sprite('RedDead', lambda: dragon(atk=0, neckl=.7, **dict({k: v for k, v in FOES['The Red Dragon'][1].items() if k != 'neckl'}, eye=(50, 20, 16))), 112, 30), 440, 368, True, turn=-17, tint=(.6, .5, .52), shadow=0); cut = np.clip((324 + 5 * N(16, 900, 4) - Y) / 3, 0, 1)[..., None]; im = d * cut + im * (1 - cut); im = put(im, sprite('Vic', lambda: humanoid(**dict(HEROES['Warrior'][1], wep='great', wlen=.9)), 136, 20), 190, 338); return vig(im, .25)
SCENES = {'tavern': tavern, 'inn': inn, 'casino': casino, 'bank': bank, 'itemshop': shop, 'achievements': achieve, 'guilds': guild, 'train': train, 'dungeon': dungeon, 'boss': boss, 'dragons': dragons, 'hunt': hunt, 'cemetery': cemetery, 'chargen': chargen, 'pvp': pvp, 'joust': joust, 'world': world, 'victory': victory}
def scene(n): return np.clip(P_lit(SCENES[n]()), 0, 1)
def P_lit(im): return im + (np.random.RandomState(1).rand(H, W)[..., None] - .5) * .012

RIDERS = {'RIDER_RED': RA, 'RIDER_BLUE': RB}
def riding(n): return [sprite(n + str(k), lambda k=k: RIDERS[n](lift=k), 86, 30) for k in (.9, -.03)]   # lance up; lance down
