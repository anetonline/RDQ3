"""RDQ3 -- the places heroes fight in: 640 x 224 pictures, painted with numpy."""
import numpy as np, math
from PIL import Image, ImageDraw, ImageFilter
from sculpt import fbm, noise, cells, F
W, H = 640, 224
def grid(sx, sy, z=0.): y, x = np.mgrid[0:H, 0:W]; return np.stack([x.ravel() / sx, y.ravel() / sy, np.full(W * H, z)], 1).astype(F)
def N(sx, sy, z=0.): return fbm(grid(sx, sy, z)).reshape(H, W)
def cel(sx, sy, z=0.): return cells(grid(sx, sy, z)).reshape(H, W)
def C(*c): return np.array(c, F) / 255
def vgrad(stops):
    y = np.arange(H); out = np.zeros((H, W, 3), F)
    for k in range(3): out[..., k] = np.interp(y, [s[0] for s in stops], [s[1][k] / 255 for s in stops])[:, None]
    return out
def over(img, col, a): return img * (1 - a[..., None]) + np.asarray(col, F) * a[..., None]
def glow(img, x, y, r, col, k=1.): yy, xx = np.mgrid[0:H, 0:W]; d = np.sqrt((xx - x) ** 2 + (yy - y) ** 2) / r; return img + (np.exp(-d * d * 2.2) * k)[..., None] * C(*col)
def mask(draw, blur=0, ss=3):
    m = Image.new('L', (W * ss, H * ss), 0); draw(ImageDraw.Draw(m), ss); m = m.resize((W, H), Image.LANCZOS)
    if blur: m = m.filter(ImageFilter.GaussianBlur(blur))
    return np.asarray(m, F) / 255
def trunk(rnd, x, w, y1, lean=0.):
    """a bare tree: trunk and branches as polygons"""
    P = []
    def br(x0, y0, a, l, w0, d):
        x1, y1b = x0 + math.cos(a) * l, y0 + math.sin(a) * l; nx, ny = -math.sin(a), math.cos(a)
        P.append([(x0 - nx * w0, y0 - ny * w0), (x0 + nx * w0, y0 + ny * w0), (x1 + nx * w0 * .62, y1b + ny * w0 * .62), (x1 - nx * w0 * .62, y1b - ny * w0 * .62)])
        if d:
            for _ in range(2 if d > 1 else 3): br(x1, y1b, a + rnd.uniform(-.65, .65), l * rnd.uniform(.55, .8), w0 * .55, d - 1)
    P.append([(x - w * 1.9, y1), (x - w * .8, y1 - 26), (x + w * .8, y1 - 26), (x + w * 1.9, y1)])
    br(x, y1 - 4, -math.pi / 2 + lean, y1 * .48, w, 4); return P
def polys(PP): return lambda d, s: [d.polygon([(a * s, b * s) for a, b in p], fill=255) for p in PP]
def lit(img, seed=0): g = np.random.RandomState(seed).rand(H, W); return img + (g[..., None] - .5) * .012

def forest(blood=False):
    import random; rnd = random.Random(12)
    top, mid, low = ((14, 18, 40), (30, 62, 74), (62, 104, 96)) if not blood else ((30, 6, 14), (96, 22, 26), (150, 60, 40))
    im = vgrad([(0, top), (110, mid), (165, low), (224, low)]); moon = (214, 236, 226) if not blood else (255, 90, 60)
    im = glow(im, 330, 50, 150, moon, .34); m = mask(lambda d, s: d.ellipse([306 * s, 26 * s, 354 * s, 74 * s], fill=255)); crat = N(14, 14, 3) * .35 + .74; im = over(im, 0, m * 0) ; im = im * (1 - m[..., None]) + m[..., None] * C(*moon) * crat[..., None]
    fog = C(120, 160, 150) if not blood else C(170, 84, 62)
    for layer, (n, w, y1, dk) in enumerate(((15, 4, 158, .62), (10, 7, 168, .4), (6, 12, 182, .2))):
        PP = []
        for i in range(n):
            x = (i + rnd.random()) * W / n
            if layer == 2 and 150 < x < 500: x = rnd.choice([rnd.uniform(0, 110), rnd.uniform(530, 640)])
            PP += trunk(rnd, x, w * rnd.uniform(.75, 1.25), y1, rnd.uniform(-.1, .1))
        m = mask(polys(PP)); base = (fog * dk * .75 + C(10, 14, 16)) * (.72 + .5 * N(5, 30, layer)[..., None]); im = im * (1 - m[..., None]) + base * m[..., None]
        leaf = np.clip((N(26, 20, 20 + layer) - .5 + np.clip((66 - np.mgrid[0:H, 0:W][0]) / 110, -.6, .5)) * 9, 0, 1); im = over(im, fog * dk * .62 + (C(6, 20, 12) if not blood else C(26, 6, 6)), leaf * .92)
        f = np.clip(N(120, 26, 40 + layer) * 1.5 - .45, 0, 1) * np.clip(1 - np.abs(np.mgrid[0:H, 0:W][0] - 158) / 46, 0, 1) * (.55 - layer * .12); im = over(im, fog, f)
    y, x = np.mgrid[0:H, 0:W]; g = np.clip((y - 164 - 7 * (N(60, 500, 9) - .5)) / 4, 0, 1); p = np.clip(1 - np.abs(x - 330 - 26 * np.sin(y / 17)) / (60 + (y - 164) * 3.4), 0, 1) ** .6
    gr = (C(34, 62, 34) if not blood else C(66, 34, 26)) * (.5 + N(6, 3, 1)[..., None] * 1.0); dirt = (C(92, 78, 56) if not blood else C(104, 56, 40)) * (.55 + N(12, 4, 2)[..., None] * .85)
    ground = gr * (1 - p[..., None]) + dirt * p[..., None]; ground *= (1.12 - .42 * np.clip((y - 164) / 60, 0, 1))[..., None]; im = im * (1 - g[..., None]) + ground * g[..., None]
    tuft = [];
    for i in range(420):
        a, b = rnd.uniform(0, W), rnd.uniform(168, 226); h = 4 + (b - 164) * .13
        if abs(a - 330) < 40 + (b - 164) * 2.6 and rnd.random() < .85: continue
        for k in range(4): dx = rnd.uniform(-3, 3); tuft.append([(a + dx - .8, b), (a + dx + .8, b), (a + dx * 2.2, b - h * rnd.uniform(.6, 1.2))])
    im = over(im, (C(70, 116, 56) if not blood else C(120, 58, 38)), mask(polys(tuft)) * .75); return im

def dungeon(deep=0):
    y, x = np.mgrid[0:H, 0:W]; pal = [((92, 88, 96), (255, 150, 60)), ((84, 92, 84), (150, 255, 130)), ((98, 76, 96), (190, 110, 255)), ((96, 62, 56), (255, 80, 40))][deep]
    bh, bw = 26, 58; row = y // bh; off = (row % 2) * bw / 2 + (row * 7) % 5; bx, by = (x + off) % bw, y % bh; idb = (row * 131 + ((x + off) // bw).astype(int) * 57) % 97 / 97
    e = np.minimum(np.minimum(bx, bw - bx), np.minimum(by, bh - by)) + (N(6, 6, 4) - .5) * 4; bev = np.clip(e / 3.2, 0, 1); hi = np.clip(1 - by / 5, 0, 1) * bev * .28
    st = C(*pal[0]) * (.52 + .32 * idb[..., None] + (N(9, 9, 6)[..., None] - .5) * .75) * (.28 + .72 * bev[..., None]) + hi[..., None] * .5; im = st * .62
    # a dark archway in the middle, pillars, the floor
    arch = mask(lambda d, s: (d.rectangle([262 * s, 76 * s, 378 * s, 172 * s], fill=255), d.ellipse([262 * s, 24 * s, 378 * s, 134 * s], fill=255)))
    rimm = np.clip(mask(lambda d, s: (d.rectangle([248 * s, 76 * s, 392 * s, 172 * s], fill=255), d.ellipse([248 * s, 10 * s, 392 * s, 146 * s], fill=255))) - arch, 0, 1)
    ang = np.arctan2(y - 79, x - 320); vous = np.clip(np.abs(np.sin(ang * 9)) * 6, .25, 1) * (y < 79) + (np.clip(np.abs(np.sin(y / 22 * math.pi)) * 6, .25, 1)) * (y >= 79); im = im * (1 - rimm[..., None]) + rimm[..., None] * C(*pal[0]) * (.62 + .5 * N(8, 8, 8)[..., None]) * vous[..., None] * .95
    im = im * (1 - arch[..., None]) + arch[..., None] * C(8, 7, 12); 
    for i in range(5): sy = 172 - i * 9; sw = 56 - i * 7; m = mask(lambda d, s: d.rectangle([(320 - sw) * s, (sy - 9) * s, (320 + sw) * s, sy * s], fill=255)); im = im * (1 - m[..., None]) + m[..., None] * C(*pal[0]) * (.42 - i * .075) * (.7 + .5 * N(10, 5, 11)[..., None])
    for px in (118, 522):
        m = mask(lambda d, s: (d.rectangle([(px - 22) * s, 0, (px + 22) * s, 172 * s], fill=255), d.rectangle([(px - 30) * s, 158 * s, (px + 30) * s, 174 * s], fill=255), d.rectangle([(px - 30) * s, 0, (px + 30) * s, 14 * s], fill=255)))
        sh = np.clip(1 - ((x - px + 6) / 27.) ** 2, .12, 1); ring = np.clip(np.abs(np.sin(y / 43 * math.pi)) * 9, .35, 1); im = im * (1 - m[..., None]) + m[..., None] * C(*pal[0]) * (sh * ring * (.5 + .75 * N(9, 9, 13)))[..., None] * 1.0
    fl = np.clip((y - 171) / 2, 0, 1); d = 1 / np.maximum(.02, (y - 150) / 74.); u = (x - 320) * d / 64; v = d * 3.2; j = np.minimum(np.abs((u % 1) - .5), np.abs((v % 1) - .5)); tile = np.clip((.5 - np.maximum(np.abs((u % 1) - .5), np.abs((v % 1) - .5))) * 22, .25, 1)
    flo = C(*pal[0]) * (tile * (.5 + .6 * N(14, 5, 15)) * (.55 + .5 * np.clip((y - 172) / 52, 0, 1)))[..., None] * .95; im = im * (1 - fl[..., None]) + flo * fl[..., None]
    for tx in (200, 440):
        im = over(im, C(40, 30, 26), mask(lambda d, s: (d.polygon([((tx - 4) * s, 84 * s), ((tx + 4) * s, 84 * s), ((tx + 2) * s, 112 * s), ((tx - 2) * s, 112 * s)], fill=255), d.rectangle([(tx - 8) * s, 92 * s, (tx + 8) * s, 95 * s], fill=255))))
        light = np.exp(-(((x - tx) / 130.) ** 2 + ((y - 76) / 105.) ** 2)); im = im * (1 + 1.5 * light[..., None] * C(*pal[1]) * 1.6) + light[..., None] * C(*pal[1]) * .10
        for r, c, k in ((26, pal[1], .55), (11, (255, 240, 190), .5)): im = glow(im, tx, 72, r, c, k)
        fm = mask(lambda d, s: d.polygon([((tx + a) * s, b * s) for a, b in ((-6, 84), (-8, 74), (-3, 66), (-1, 52), (4, 64), (8, 73), (6, 84))], fill=255), .8); im = over(im, C(*pal[1]) * .4 + C(255, 220, 140) * .75, fm)
    return im * .92 + .008

def lair():
    y, x = np.mgrid[0:H, 0:W]; rock = N(46, 40, 1) * .7 + N(12, 12, 2) * .45; r = C(96, 54, 48) * (rock[..., None] * 1.05 + .05); op = np.sqrt(((x - 320) / 215.) ** 2 + ((y - 118) / 100.) ** 2) + (N(30, 30, 7) - .5) * .5
    sky = vgrad([(0, (30, 8, 18)), (90, (130, 34, 26)), (150, (255, 128, 44)), (224, (255, 180, 80))]); sky = sky * (.72 + .5 * N(80, 22, 5)[..., None]); a = np.clip((1. - op) * 7, 0, 1); im = r * (1 - a[..., None]) + sky * a[..., None]; edge = np.exp(-((op - 1.03) / .07) ** 2); im += edge[..., None] * C(255, 110, 40) * .42 * np.clip(y / 130., .2, 1)[..., None]
    mt = 128 - 34 * np.abs(((x / 118.) % 2) - 1) - 26 * N(50, 900, 3); m = np.clip((y - mt) / 2, 0, 1) * a; im = im * (1 - m[..., None]) + m[..., None] * C(66, 26, 30) * (.6 + .7 * N(20, 14, 9)[..., None])
    for sx, l, w in ((60, 96, 17), (110, 58, 11), (170, 40, 9), (470, 44, 9), (528, 72, 13), (590, 108, 19), (20, 60, 14)):
        q = mask(lambda d, s: d.polygon([((sx - w) * s, 0), ((sx + w) * s, 0), ((sx + 2) * s, l * s)], fill=255)); im = im * (1 - q[..., None]) + q[..., None] * C(84, 48, 46) * (np.clip(1.1 - np.abs(x - sx + w * .3) / w, .25, 1) * (.5 + .7 * N(9, 20, 21)))[..., None]
    pile = 176 - 17 * np.exp(-((x - 470) / 150.) ** 2) - 10 * np.exp(-((x - 90) / 90.) ** 2) - 7 * N(26, 900, 31); g = np.clip((y - pile) / 2, 0, 1); co = cel(5.2, 3.4, 1); gold = C(236, 176, 58) * (np.clip(1.15 - co * 1.25, .12, 1.2) * (.62 + .55 * N(24, 10, 33)))[..., None]; spark = (co < .13) & (noise(grid(3, 3, 8)).reshape(H, W) > .66); gold[spark] = (1, .97, .8)
    gold *= (1.05 - .45 * np.clip((y - 176) / 50, 0, 1))[..., None]; im = im * (1 - g[..., None]) + gold * g[..., None]
    import random; rnd = random.Random(8)
    for i in range(26): gx, gy = rnd.uniform(0, W), rnd.uniform(188, 222); c = rnd.choice([(255, 50, 70), (60, 220, 255), (80, 255, 130), (210, 100, 255)]); im = over(im, C(*c), mask(lambda d, s: d.polygon([(gx * s, (gy - 3) * s), ((gx + 3) * s, gy * s), (gx * s, (gy + 3) * s), ((gx - 3) * s, gy * s)], fill=255))); im = glow(im, gx - 1, gy - 1, 2.2, (255, 255, 255), .5)
    return im

def hall():
    y, x = np.mgrid[0:H, 0:W]; bx = x % 40; wood = C(116, 76, 46) * ((.55 + .75 * N(5, 60, 2)) * np.clip(np.minimum(bx, 40 - bx) / 2., .3, 1) * (.8 + .3 * ((x // 40 * 37) % 11) / 11))[..., None]; im = wood * .72
    for by in (18, 132): m = np.clip(1 - np.abs(y - by) / 8., 0, 1) > .05; im[m] = (C(80, 50, 30) * (.5 + .8 * N(60, 5, 3)[..., None]))[m] * (1.2 - .5 * ((y[m] - by) / 8.))[..., None]
    for wx in (100, 540):
        m = mask(lambda d, s: (d.rectangle([(wx - 26) * s, 50 * s, (wx + 26) * s, 118 * s], fill=255), d.ellipse([(wx - 26) * s, 26 * s, (wx + 26) * s, 76 * s], fill=255))); sk = vgrad([(0, (150, 196, 236)), (118, (252, 236, 200)), (224, (252, 236, 200))]); bars = (np.minimum(np.abs(x - wx), np.abs((y - 26) % 23 - 11)) > 1.3); im = im * (1 - m[..., None]) + sk * m[..., None] * (.25 + .75 * bars)[..., None]; im = glow(im, wx, 80, 90, (255, 226, 170), .22)
    for i, (bx0, c) in enumerate(((210, (150, 30, 34)), (320, (36, 62, 140)), (430, (150, 30, 34)))):
        m = mask(lambda d, s: d.polygon([((bx0 - 24) * s, 26 * s), ((bx0 + 24) * s, 26 * s), ((bx0 + 24) * s, 112 * s), (bx0 * s, 128 * s), ((bx0 - 24) * s, 112 * s)], fill=255)); im = im * (1 - m[..., None]) + m[..., None] * C(*c) * (.72 + .3 * np.sin((x - bx0) / 5.) + .25 * (N(8, 30, 5) - .5))[..., None]
        em = mask(lambda d, s: (d.polygon([(bx0 * s, 50 * s), ((bx0 + 13) * s, 60 * s), ((bx0 + 10) * s, 82 * s), (bx0 * s, 94 * s), ((bx0 - 10) * s, 82 * s), ((bx0 - 13) * s, 60 * s)], fill=255))); im = over(im, C(236, 192, 84), em * .95); im = over(im, C(*c) * .7, mask(lambda d, s: (d.rectangle([(bx0 - 1.6) * s, 56 * s, (bx0 + 1.6) * s, 88 * s], fill=255), d.rectangle([(bx0 - 7) * s, 64 * s, (bx0 + 7) * s, 67 * s], fill=255))))
    for rx in (155, 265, 375, 485):
        for a in (-.32, .32): im = over(im, C(190, 196, 208), mask(lambda d, s: d.line([((rx - math.sin(a) * 34) * s, (86 - math.cos(a) * 34) * s), ((rx + math.sin(a) * 30) * s, (86 + math.cos(a) * 30) * s)], fill=255, width=int(3 * s))))
        im = over(im, C(110, 70, 40), mask(lambda d, s: d.ellipse([(rx - 11) * s, 75 * s, (rx + 11) * s, 97 * s], fill=255))); im = over(im, C(214, 170, 80), mask(lambda d, s: d.ellipse([(rx - 4) * s, 82 * s, (rx + 4) * s, 90 * s], fill=255)))
    g = np.clip((y - 166) / 2, 0, 1); sand = C(206, 172, 118) * ((.62 + .4 * N(18, 5, 6) + .1 * N(3, 2, 7)) * (.75 + .3 * np.clip((y - 166) / 50, 0, 1)))[..., None]; im = im * (1 - g[..., None]) + sand * g[..., None]; im = over(im, C(70, 44, 28), np.clip(1 - np.abs(y - 164) / 5., 0, 1)); return im

def road():
    import random; rnd = random.Random(5); y, x = np.mgrid[0:H, 0:W]; im = vgrad([(0, (48, 40, 92)), (70, (176, 84, 104)), (128, (255, 178, 96)), (224, (255, 178, 96))]); im = glow(im, 200, 128, 120, (255, 220, 130), .5); cl = np.clip(N(110, 16, 3) * 2.4 - 1.1, 0, 1) * np.clip(1 - y / 120., 0, 1); im = over(im, C(255, 160, 130), cl * .6)
    for k, (b, h, c) in enumerate(((132, 44, (112, 76, 112)), (146, 30, (78, 62, 86)), (160, 20, (58, 64, 54)))): t = b - h * N(90 - k * 22, 900, 5 + k); m = np.clip((y - t) / 1.5, 0, 1); im = im * (1 - m[..., None]) + m[..., None] * C(*c) * (.8 + .4 * N(14, 8, 9)[..., None])
    PP = [[(446, 152), (446, 92), (440, 92), (440, 82), (447, 82), (447, 87), (454, 87), (454, 82), (461, 82), (461, 87), (468, 87), (468, 82), (475, 82), (475, 92), (469, 92), (469, 116), (520, 116), (520, 110), (527, 110), (527, 116), (534, 116), (534, 104), (530, 104), (530, 96), (537, 96), (537, 100), (544, 100), (544, 96), (551, 96), (551, 104), (547, 104), (547, 152)]]
    m = mask(polys(PP)); im = im * (1 - m[..., None]) + m[..., None] * C(92, 70, 98) * (.8 + .4 * N(6, 5, 2)[..., None])
    for wx, wy in ((458, 100), (458, 116), (541, 114), (496, 128), (510, 128)): im = glow(im, wx, wy, 5, (255, 210, 110), .8)
    g = np.clip((y - 160 + 5 * N(70, 900, 8)) / 2, 0, 1); p = np.clip((1 - np.abs(x - 330 - (y - 160) * .5) / (34 + (y - 160) * 4.6)) * 3, 0, 1); gr = C(86, 104, 50) * (.5 + .9 * N(7, 3, 12)[..., None]); dr = C(172, 132, 88) * (.55 + .7 * N(22, 4, 13)[..., None]); q = gr * (1 - p[..., None]) + dr * p[..., None]; im = im * (1 - g[..., None]) + q * g[..., None]
    t = [];
    for i in range(300):
        a, b = rnd.uniform(0, W), rnd.uniform(166, 226)
        if abs(a - 330 - (b - 160) * .5) < 30 + (b - 160) * 4.4: continue
        for k in range(4): dx = rnd.uniform(-3, 3); t.append([(a + dx - .8, b), (a + dx + .8, b), (a + dx * 2.2, b - rnd.uniform(4, 11))])
    return over(im, C(140, 150, 70), mask(polys(t)) * .7)

PLACES = {'forest': forest, 'blood': lambda: forest(True), 'crypt': lambda: dungeon(0), 'cavern': lambda: dungeon(1), 'abyss': lambda: dungeon(2), 'pit': lambda: dungeon(3), 'lair': lair, 'hall': hall, 'road': road}
def paint(n): return np.clip(lit(PLACES[n]()), 0, 1)
