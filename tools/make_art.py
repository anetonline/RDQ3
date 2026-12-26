#!/usr/bin/env python3
"""RDQ3 HD art: writes src/art_data.c and src/art_ids.h -- every hero and foe
(standing and striking), the places they fight in, the effects, and the
pictures of the realm (scenes.py: 640 x 352).
Needs numpy and Pillow; takes a few minutes.

  python3 tools/make_art.py [--png DIR]       (--png: also save the pictures)

Pictures are drawn once, for 8x16 character cells (a scene is 640 x 224), with
up to 255 colors each, and packed with deflate.  The game scales them
for other cell sizes, and down to half blocks for 24-bit and 256 colors.
cozmo's ANSI art (title, Town Square, armory) is separate: art-src/ and
util/gen_embedded_art.py.  Callers with 16 colors get the pictures of the realm
as ANSI: --ansi also writes those to art-src/ (then run gen_embedded_art.py)."""
import os; os.environ.setdefault('OMP_NUM_THREADS', '1')
import sys, zlib, hashlib, pathlib, pickle, re
import numpy as np
from multiprocessing import Pool
from PIL import Image
from foes import HEROES, FOES
from effects import FX
from places import PLACES, paint
import scenes
ROOT = pathlib.Path(__file__).resolve().parent.parent; MAXH = 216

def deflate(b): c = zlib.compressobj(9, zlib.DEFLATED, -15, 9); return c.compress(b) + c.flush()
def quant(frames, n=255):
    """[(H, W, 4) floats] -> palette (n * 3 bytes), [(w, h, index bytes)]; index 0 is see-through"""
    a8 = [np.clip(f * 255 + .5, 0, 255).astype('uint8') for f in frames]; px = np.concatenate([a[a[..., 3] >= 128][:, :3] for a in a8])
    im = Image.fromarray(px.reshape(1, -1, 3)).quantize(n, Image.MEDIANCUT, kmeans=2, dither=0); pal = (im.getpalette() + [0] * 768)[:n * 3]; ix = np.asarray(im).ravel(); out = []; k = 0
    for a in a8: m = a[..., 3] >= 128; o = np.zeros(m.shape, 'uint8'); c = int(m.sum()); o[m] = ix[k:k + c] + 1; k += c; out.append((o.shape[1], o.shape[0], o.tobytes()))
    return bytes([0, 0, 0] + pal), out
SRC = b''.join((ROOT / 'tools' / f).read_bytes() for f in ('sculpt.py', 'bodies.py'))
def creature(job):
    # a figure takes half a minute: kept in build-art/ until its own line in foes.py, or the tools, change
    name, hero = job; key = hashlib.sha256(SRC + repr((name, (HEROES if hero else FOES)[name][0].__name__, (HEROES if hero else FOES)[name][1:])).encode()).hexdigest()[:20]; f = ROOT / 'build-art' / key
    if f.exists(): return pickle.loads(f.read_bytes())
    r = creature2(job); f.parent.mkdir(exist_ok=True); f.write_bytes(pickle.dumps(r)); return r
def creature2(job):
    from sculpt import render
    name, hero = job; body, kw, size = (HEROES if hero else FOES)[name]; fr = []; an = []
    size *= .9
    for atk in (0, 1):
        im, ax, ay = render(body(atk=atk, **kw), size, ss=2)
        if ay > MAXH: k = MAXH / ay; im, ax, ay = render(body(atk=atk, **kw), size * k, ss=2)
        im = im[:min(im.shape[0], int(ay) + 14)]
        if not hero: im = im[:, ::-1]; ax = im.shape[1] - ax
        fr.append(im); an.append((int(round(ax)), int(round(ay))))
    pal, q = quant(fr); return name, pal, [(w, h, *an[i], deflate(b)) for i, (w, h, b) in enumerate(q)]
def effect(name):
    B = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) / 16 + 1 / 32; fr = []
    for f in FX[name]: h, w = f.shape[:2]; t = np.tile(B, (h // 4 + 1, w // 4 + 1))[:h, :w]; f = f.copy(); f[..., 3] = f[..., 3] > t * .8 + .1; fr.append(f)
    pal, q = quant(fr, 127); return name, pal, [(w, h, w // 2, h // 2, deflate(b)) for w, h, b in q]
def rider(name):
    fr = scenes.riding(name); pal, q = quant([f[0] for f in fr]); return name, pal, [(w, h, int(round(fr[i][1])), int(round(fr[i][2])), deflate(b)) for i, (w, h, b) in enumerate(q)]
def place(name, art=None):
    im = Image.fromarray(((paint(name) if art is None else art) * 255 + .5).astype('uint8')); q = im.quantize(255, Image.MEDIANCUT, kmeans=1); q = im.quantize(palette=q, dither=Image.FLOYDSTEINBERG)
    pal = bytes([0, 0, 0] + (q.getpalette() + [0] * 768)[:765]); return name, pal, [(640, im.height, 0, 0, deflate((np.asarray(q) + 1).astype('uint8').tobytes()))]
def picture(name):
    im = scenes.scene(name)
    if '--ansi' in sys.argv: (ROOT / 'art-src' / (name + '.ans')).write_bytes(ansi(im))
    return place(name, im)
def tilt(_): return place('tilt', scenes.tilt())
PAL = np.array([(0, 0, 0), (170, 0, 0), (0, 170, 0), (170, 85, 0), (0, 0, 170), (170, 0, 170), (0, 170, 170), (170, 170, 170), (85, 85, 85), (255, 85, 85), (85, 255, 85), (255, 255, 85), (85, 85, 255), (255, 85, 255), (85, 255, 255), (255, 255, 255)], 'f') / 255
def ansi(im):
    """16 colors, 8 behind, 22 rows of half blocks and shades: for each cell, whatever is nearest"""
    a = np.asarray(Image.fromarray((im * 255).astype('uint8')).resize((160, 88), Image.BOX), 'f') / 255; lum = a @ (.3, .59, .11); a = np.clip(lum[..., None] + (a - lum[..., None]) * 1.35, 0, 1) ** .82 * 1.08
    masks = {32: (0,) * 4, 0xB0: (.25,) * 4, 0xB1: (.5,) * 4, 0xB2: (.75,) * 4, 0xDB: (1,) * 4, 0xDF: (1, 1, 0, 0), 0xDC: (0, 0, 1, 1), 0xDD: (1, 0, 1, 0), 0xDE: (0, 1, 0, 1)}; cand = []; cols = []
    for ch, m in masks.items():
        for f in range(16):
            for b in range(8):
                if f == b and ch != 32 or ch == 32 and f != 7 or ch == 0xDB and b: continue
                m4 = np.array(m)[:, None]; cand.append((ch, f, b)); cols.append(PAL[f] * m4 + PAL[b] * (1 - m4) + (0 if ch not in (0xB0, 0xB1, 0xB2) else 0))
    cols = np.array(cols, 'f'); pen = np.array([.012 * np.abs(PAL[f] - PAL[b]).sum() if ch in (0xB0, 0xB1, 0xB2) else 0 for ch, f, b in cand]); w = np.array((.9, 1.3, .7)); out = b'\x1b[0m'; cur = (7, 0)
    for y in range(22):
        row = b''
        for x in range(80):
            q = a[y * 4:y * 4 + 4, x * 2:x * 2 + 2]; q = np.stack([q[:2, 0].mean(0), q[:2, 1].mean(0), q[2:, 0].mean(0), q[2:, 1].mean(0)]); e = (((cols - q) ** 2) * w).sum((1, 2)) + 2.5 * (((cols.mean(1) - q.mean(0)) ** 2) * w).sum(1) + pen; ch, f, b = cand[int(e.argmin())]
            if ch == 32: f = cur[0]
            if (f, b) != cur: row += (b'\x1b[%d;3%d;4%dm' % (f >> 3, f & 7, b)); cur = (f, b)
            row += bytes([ch])
        out += b'\x1b[%d;1H' % (y + 1) + row
    return out + b'\x1b[0m'
def main():
    src = '\n'.join((ROOT / 'src' / f).read_text() for f in ('tables.c', 'lair.c')); miss = [n for n in FOES if '"%s"' % n not in src]
    if miss: sys.exit('not in the game: %s' % miss)
    with Pool() as p: H = p.map(creature, [(n, True) for n in HEROES], 1); M = p.map(creature, [(n, False) for n in FOES], 1); E = p.map(effect, FX, 1); R = p.map(rider, scenes.RIDERS, 1); P = p.map(place, PLACES, 1) + p.map(tilt, [0], 1); S = p.map(picture, scenes.SCENES, 1)
    out = ['/* RDQ3 -- HD art.  Generated by tools/make_art.py: do not edit. */', '#include "art.h"', '']; tab = []; total = 0
    def esc(b): return '\n'.join('"' + ''.join('\\%o' % c if i + 1 < len(r) and not 48 <= r[i + 1] <= 55 or i + 1 == len(r) else '\\%03o' % c for i, c in enumerate(r)) + '"' for r in (b[j:j + 64] for j in range(0, len(b), 64)))
    for group in (H, M, E, R, P, S):
        for name, pal, fr in group:
            n = len(tab); out.append('static const char P%d[] =\n%s;' % (n, esc(pal))); s = []
            for i, (w, h, ax, ay, z) in enumerate(fr): out.append('static const char Z%d_%d[] =\n%s;' % (n, i, esc(z))); s.append('{ %d, %d, %d, %d, %d, (const unsigned char *)Z%d_%d }' % (w, h, ax, ay, len(z), n, i)); total += len(z)
            tag = hashlib.sha256(b'2' + pal + b''.join(f[4] + bytes(str(f[:4]), 'ascii') for f in fr)).hexdigest()[:10]; tab.append('    { "%s", "%s", (const unsigned char *)P%d, %d, { %s } },' % (name, tag, n, len(fr), ', '.join(s)))
    out += ['const Art g_art[ART_COUNT] = {'] + tab + ['};', '']; (ROOT / 'src/art_data.c').write_text('\n'.join(out))
    ids = ['/* RDQ3 -- the HD art.  Generated by tools/make_art.py: do not edit. */', '#ifndef RDQ3_ART_IDS_H', '#define RDQ3_ART_IDS_H', '', 'enum {', '    ART_HERO = 0,                 /* + class * 2 + female */', '    ART_FOE = %d,' % len(H), '    ART_FX = %d,' % (len(H) + len(M))]
    for i, e in enumerate(E): ids.append('    FX_%s = ART_FX + %d,' % (e[0], i))
    n = len(H) + len(M) + len(E)
    for i, e in enumerate(R): ids.append('    ART_%s = %d,' % (e[0], n + i))
    n += len(R)
    for i, e in enumerate(P): ids.append('    PLACE_%s = %d,' % (e[0].upper(), n + i))
    ids.append('    ART_PICTURE = %d,             /* the pictures of the realm, by name */' % (n + len(P)))
    ids += ['    ART_COUNT = %d' % len(tab), '};', '#endif', '']; (ROOT / 'src/art_ids.h').write_text('\n'.join(ids))
    if '--png' in sys.argv:
        d = pathlib.Path(sys.argv[sys.argv.index('--png') + 1]); d.mkdir(parents=True, exist_ok=True)
        for name, pal, fr in H + M + E + R + P + S:
            for i, (w, h, ax, ay, z) in enumerate(fr):
                ix = np.frombuffer(zlib.decompress(z, -15), 'uint8').reshape(h, w); c = np.frombuffer(pal, 'uint8').reshape(-1, 3)[ix]; Image.fromarray(np.dstack([c, np.where(ix > 0, 255, 0).astype('uint8')])).save(d / ('%s-%d.png' % (re.sub(r'\W+', '_', name), i)))
    print('%d pictures, %d frames, %d KB packed' % (len(tab), sum(len(g[2]) for g in H + M + E + R + P + S), total // 1024))
if __name__ == '__main__': main()
