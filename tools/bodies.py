"""RDQ3 -- the bodies every hero and foe is made of (see sculpt.py).
Each takes atk=0 (standing) or 1 (striking) and returns a Model."""
from sculpt import *
import math, random

def mixc(a, b, t): return tuple(a[i] + (b[i] - a[i]) * t for i in range(3))
def dark(c, t=.5): return mixc(c, (0, 0, 0), t)
def lite(c, t=.4): return mixc(c, (255, 255, 255), t)
def add(a, b, t=1): return tuple(a[i] + b[i] * t for i in range(3))
STEEL, IRON, GOLD, WOOD, LEATHER, BONE = (158, 168, 188), (96, 100, 112), (232, 182, 70), (112, 74, 42), (104, 66, 40), (222, 212, 186)

def eyes(m, c, dz, r, col, f=(1, 0, 0)):
    for s in (-1, 1):
        m.ball((c[0], c[1], c[2] + s * dz), r, col, 0, 'glow'); m.ball((c[0] + r * .62, c[1], c[2] + s * dz * 1.02), r * .5, (10, 8, 10), 0, 'gem')

def weapon(m, kind, hand, d, L=1., col=None):
    """in the hand, pointing along d"""
    d = norm(d); h = V(*hand); at = lambda t: tuple(h + d * t)
    if kind in ('sword', 'dagger', 'great'):
        n = {'sword': .78, 'dagger': .42, 'great': 1.12}[kind] * L; w = {'sword': .048, 'dagger': .035, 'great': .075}[kind] * L
        m.bone(at(-.13 * L), at(.08 * L), .022, .022, LEATHER, 0, 'leather'); m.ball(at(-.15 * L), .034 * L, GOLD, 0, 'metal')
        g = norm(np.cross(d, V(0, 0, 1))); m.bone(tuple(h + d * .09 * L - g * .1 * L), tuple(h + d * .09 * L + g * .1 * L), .02, .02, GOLD, 0, 'metal')
        m.blade(at(.09 * L), at(.09 * L + n), w, .016 * L, col or STEEL)
    elif kind == 'axe':
        m.bone(at(-.25 * L), at(.62 * L), .024 * L, .024 * L, WOOD, 0, 'bark'); g = norm(np.cross(d, V(0, 0, 1)))
        for s in (1, -1): m.ball(tuple(h + d * .52 * L + g * s * .13 * L), (.14 * L, .17 * L, .02 * L), col or STEEL, 0, 'metal', aim(d, (0, 0, 1)))
    elif kind in ('club', 'mace'):
        c = WOOD if kind == 'club' else IRON; m.bone(at(-.15 * L), at(.35 * L), .026 * L, .035 * L, WOOD, .03, 'bark'); m.bone(at(.3 * L), at(.62 * L), .06 * L, .1 * L, col or c, .04, 'bark' if kind == 'club' else 'metal')
        for i in range(9):
            a = i * 2.4; g1 = norm(np.cross(d, V(.1, .2, 1))); g2 = np.cross(d, g1); r = (g1 * math.cos(a) + g2 * math.sin(a)); b = h + d * (.36 + .03 * i) * L
            m.bone(tuple(b + r * .06 * L), tuple(b + r * .15 * L), .02 * L, .003, STEEL, 0, 'metal')
    elif kind == 'spear':
        m.bone(at(-.6 * L), at(.75 * L), .02 * L, .02 * L, WOOD, 0, 'bark'); m.blade(at(.72 * L), at(1.02 * L), .055 * L, .018 * L, col or STEEL)
    elif kind == 'staff':
        m.bone(at(-.75 * L), at(.62 * L), .022 * L, .028 * L, WOOD, 0, 'bark'); c = col or (110, 200, 255)
        for a in (0, 2.1, 4.2):
            g1 = norm(np.cross(d, V(0, 0, 1))); g2 = np.cross(d, g1); r = g1 * math.cos(a) + g2 * math.sin(a)
            m.path([at(.6 * L), tuple(h + d * .68 * L + r * .08 * L), tuple(h + d * .8 * L + r * .05 * L)], .02 * L, .008 * L, WOOD, .02, 'bark')
        m.ball(at(.72 * L), .062 * L, c, 0, 'glow')
    elif kind == 'bow':
        g = norm(np.cross(d, V(0, 0, 1))); a = [tuple(h + g * s * .55 * L * k + d * (-.16 * k * k) * L) for s in (1,) for k in (-1, -.6, 0, .6, 1)]
        m.path(a, .012, .012, WOOD, .01, 'bark'); m.bone(a[0], a[-1], .004, .004, (230, 230, 220), 0, 'bone')
    elif kind == 'scythe':
        m.bone(at(-.8 * L), at(.8 * L), .02 * L, .02 * L, WOOD, 0, 'bark'); g = norm(np.cross(V(0, 0, 1), d)); 
        for i in range(5): m.blade(tuple(h + d * (.8 - .03 * i * i * .5) * L + g * -.1 * i * L), tuple(h + d * (.8 - .03 * (i + 1.6) ** 2 * .5) * L + g * -.1 * (i + 1.6) * L), .05 * L * (1 - i * .13), .012, col or STEEL)

def shield(m, c, r, col, trim=GOLD, kite=True, f=(1, 0, .35)):
    R = aim((0, 1, 0), f); f = norm(f); c = V(*c)
    if kite: m.ball(tuple(c), (r * .78, r * 1.15, .045), col, 0, 'metal', aim((0, 1, 0), f) @ rot(y=0)); m.ball(tuple(c + f * .04), (r * .2, r * .2, .05), trim, .01, 'metal', R)
    else: m.ball(tuple(c), (r, r, .05), col, 0, 'bark', R); m.ball(tuple(c + f * .04), r * .28, trim, .01, 'metal')

def bat_wings(m, root, span, col, up=1., fold=0., k=.03, back=.35, mat='wing'):
    for s in (-1, 1):
        a = V(root[0], root[1], root[2] * s); e = a + V(-back * .5, .55 * up, .5 * s) * span * (1 - fold * .3); t = e + V(-back, .28 * up, .75 * s) * span * (1 - fold * .5)
        tips = [t, e + V(-.55, -.25, .72 * s) * span * (1 - fold * .5), e + V(-.72, -.62, .5 * s) * span * (1 - fold * .4), a + V(-.6, -.35, .15 * s) * span]
        m.bone(tuple(a), tuple(e), .05 * span, .032 * span, dark(col, .25), .03, 'skin')
        for q in tips[:3]: m.bone(tuple(e), tuple(q), .028 * span, .006 * span, dark(col, .25), .02, 'skin')
        m.fan([tuple(e)] + [tuple(q) for q in tips] + [tuple(a)], .007, col, .015, mat)

def humanoid(atk=0, skin=(200, 150, 120), mat='skin', cloth=(90, 70, 60), legs=None, build=1., tall=1., hunch=0., head=1., belly=0., arms=1., armor=None, robe=None, hood=None,
             eye=(255, 220, 90), wep=None, wcol=None, wlen=1., off=None, offcol=(120, 40, 40), horns=0, ears=0, snout=0, tusks=0, hair=None, beard=None, tail=0, wings=None, claws=False,
             skull=False, ribs=False, heads=1, hat=None, helm=None, tent=0, female=False, float_=False, ghost=False, crown=False, mane=None, hooves=False, plume=None, cape=None, spikes=0, belt=True,
             mouth=False, wingmat='wing', wspan=.9, beak=None, glowchest=None, pads=None):
    m = Model(); b = build; T = tall; lean = .12 * atk
    legs = legs or dark(cloth or skin, .3); hip = .92 * T; sh = 1.46 * T - hunch * .16; fx = hunch * .3 + lean
    lr = .085 * b; ar = .066 * b * (.8 if skull or ribs else 1); shw = .235 * b * (.92 if female else 1)
    body = armor or cloth; bmat = 'metal' if armor else 'cloth'
    # legs or a robe down to the ground
    if robe:
        n = 9; hem = .36 * (.8 + .2 * b)
        for i in range(n):
            a = 2 * math.pi * i / n; low = .04 + (.22 * (i % 3) / 2 + .1 if float_ else 0)
            m.bone((fx * .4 + .1 * math.cos(a), hip + .1, .1 * math.sin(a)), (math.cos(a) * hem - (.22 if float_ else .02), low, math.sin(a) * hem * .85), .13 * b, .075 if not float_ else .02, robe, .1, 'cloth')
        m.bone((fx * .4, hip + .05, 0), (0, .35, 0), .2 * b, .28, robe, .1, 'cloth')
    else:
        st = .17 + .15 * atk
        for s in (-1, 1):
            kx = (.1 if s > 0 else -.02) + s * st * .55; foot = (s * st, .07, s * .15 * b)
            knee = (kx + .07, .5 * T, s * .15 * b)
            lc, lm = (legs, 'cloth') if not (skull or mat in ('fur', 'stone', 'bark', 'scale')) else (skin, mat)
            if armor and not skull: lc, lm = armor, 'metal'
            rr = lr * (.5 if skull else 1)
            m.bone((fx * .3, hip, s * .105 * b), knee, rr * 1.18, rr * .85, lc, .04, lm); m.bone(knee, (foot[0] - .03, .1, foot[2]), rr * .85, rr * .62, lc, .03, lm)
            fc = (52, 40, 34) if not (claws or hooves or mat in ('stone', 'bark')) else dark(skin, .25)
            m.ball((foot[0] + .05, .055, foot[2]), (.135 * (.8 + .2 * b), .06, .07 * b), fc, .03, 'leather' if not claws else mat)
            if skull: m.ball(knee, .055, skin, .02, 'bone')
            if claws:
                for j in (-1, 0, 1): m.bone((foot[0] + .15, .05, foot[2] + j * .035), (foot[0] + .23, .02, foot[2] + j * .045), .018, .003, (235, 225, 200), 0, 'bone')
    # trunk
    c0, c1 = (fx * .35, hip + .02, 0), (fx * .9, sh - .12, 0)
    if skull or ribs:
        m.path([c0, (fx * .5 - .04, (hip + sh) / 2, 0), c1, (fx, sh + .1, 0)], .045, .04, skin, .02, 'bone'); m.ball(c0, (.09, .08, .15 * b), skin, .03, 'bone')
        for i in range(5):
            y = sh - .06 - i * .085; w = (.19 - abs(i - 1.5) * .018) * b; cx = fx * (.95 - i * .1)
            for s in (-1, 1): m.path([(cx - .06, y + .03, 0), (cx - .02, y + .02, s * w), (cx + .1, y - .02, s * w * .85), (cx + .15, y - .03, s * .02)], .021, .016, skin, .01, 'bone')
        if cloth and robe is None: m.bone((fx * .35, hip + .03, -.12), (fx * .35, hip + .03, .12), .09, .09, cloth, .03, 'cloth'); m.box((.1, hip - .2, 0), (.012, .2, .1), cloth, .03, 'cloth')
    else:
        tc, tm = (body, bmat) if (armor or cloth) else (skin, mat)
        m.ball((fx * .35, hip + .06, 0), (.15 * b, .15, .185 * b * (1.08 if female else 1)), tc, .08, tm)
        m.ball((fx * .75, sh - .2 * T, 0), (.165 * b, .24 * T, .225 * b * (.88 if female else 1)), tc, .12, tm)
        if belly: m.ball((fx * .5 + .1 * b, hip + .17, 0), (.2 * b * belly, .22 * belly, .22 * b * belly), tc if not mat in ('fur', 'warts') else skin, .1, tm if cloth or armor else mat)
        if female: 
            for s in (-1, 1): m.ball((fx * .85 + .12 * b, sh - .16, s * .075), .078, tc, .05, tm)
        if armor: m.ball((fx * .8 + .05, sh - .19 * T, 0), (.16 * b, .2 * T, .2 * b), lite(armor, .12), .03, 'metal'); 
        if belt: m.path([(fx * .35 + .16 * b * math.cos(a), hip + .1, .195 * b * math.sin(a)) for a in np.linspace(0, 6.283, 13)], .028, .028, (74, 46, 28), .02, 'leather'); m.ball((fx * .35 + .175 * b, hip + .1, 0), .035, GOLD, 0, 'metal')
    if glowchest: m.ball((fx * .8 + .15 * b, sh - .2, 0), .07 * b, glowchest, .03, 'glow')
    m.bone((fx * .95, sh - .06, 0), (fx * 1.1 + .03, sh + .12, 0), .06 * b, .055 * b, skin, .05, mat)
    # shoulders and arms.  s=+1 is the near, weapon arm
    H = {}
    for s in (-1, 1):
        S = (fx * .95 - .02 * s, sh - .02, s * shw)
        if s > 0:
            if atk: E, Hd = (fx + .26, sh + .05, s * (shw + .05)), (fx + .55 * arms, sh - .04, s * (shw - .06))
            else: E, Hd = (fx + .02, sh - .3 * arms, s * (shw + .1)), (fx + .36, sh - .36 * arms, s * (shw + .02))
        else:
            E, Hd = (fx + .12, sh - .27 * arms, s * (shw + .08)), (fx + (.36 if not atk else .1), sh - (.2 if not atk else .42) * arms, s * (shw + (0 if not atk else .12)))
        sc, sm = (cloth, 'cloth') if cloth and not armor and mat not in ('fur', 'stone', 'bark') else (armor, 'metal') if armor else (skin, mat)
        if robe: sc, sm = robe, 'cloth'
        if skull and not robe: sc, sm = skin, 'bone'
        if arms > 1.12 and not armor and not robe: sc, sm = skin, mat
        m.bone(S, E, ar * 1.22, ar * .92, sc, .05, sm); m.bone(E, Hd, ar * (.95 if not robe else 1.25), ar * (.72 if not robe else 1.5), skin if not (armor or robe) else sc, .03, mat if not (armor or robe) else sm)
        m.ball(Hd, .062 * (.6 + .4 * b), skin, .02, mat); H[s] = Hd
        if skull: m.ball(E, .045, skin, .02, 'bone')
        if pads or armor: m.ball((S[0], S[1] + .035, S[2] + s * .02), (.12 * b, .085 * b, .12 * b), pads or armor, .02, 'metal')
        if spikes: 
            for j in range(spikes): m.bone((S[0] - .05 + .06 * j, S[1] + .07, S[2]), (S[0] - .08 + .08 * j, S[1] + .24, S[2] + s * .1), .03, .003, BONE, .01, 'bone')
        if claws:
            for j in (-1, 0, 1): m.bone((Hd[0] + .03, Hd[1] - .01, Hd[2] + j * .035), (Hd[0] + .15, Hd[1] - .05 + .05 * atk, Hd[2] + j * .06), .017, .003, (236, 228, 205), 0, 'bone')
    if wep:
        d = ((.85, -.12, -.1) if atk else (.66, .72, -.28)) if wep not in ('staff', 'spear', 'scythe', 'bow') else ((.96, .1, -.1) if atk and wep == 'spear' else (.6, .8, -.1) if atk else (.1, 1, -.1)) if wep != 'bow' else (1, 0, 0)
        if atk and wep in ('sword', 'axe', 'club', 'mace', 'great', 'dagger'): d = (.92, .25, -.15)
        weapon(m, wep, H[1], d, wlen, wcol)
    if off == 'shield': shield(m, (H[-1][0] + .1, H[-1][1] + .02, H[-1][2] + .05), .26 * (.7 + .3 * b), offcol)
    elif off == 'round': shield(m, (H[-1][0] + .1, H[-1][1] + .02, H[-1][2] + .05), .24, offcol, IRON, False)
    elif off == 'dagger': weapon(m, 'dagger', H[-1], (.75, .55, .1), 1., wcol)
    elif off == 'orb': m.ball((H[-1][0] + .06, H[-1][1] + .16, H[-1][2]), .085 + .035 * atk, offcol, 0, 'glow')
    if cape:
        for i in range(7):
            z = (i - 3) / 3; m.bone((fx * .9 - .12, sh + .02, z * shw), (-.42 - .06 * (i % 2) - .15 * atk, .16 + .05 * (i % 2), z * .34 * b), .045, .035, cape, .09, 'cloth')
    if wings: bat_wings(m, (fx * .7 - .1, sh - .08, .1), wspan, wings, 1.15 if atk else .9, .1, mat=wingmat)
    if tail: m.path([(-.1, hip, 0), (-.4, hip - .25, 0), (-.72 * tail, .35, .05), (-1.05 * tail, .3 + .2 * atk, .15)], .1 * b, .02, skin, .05, mat)
    # head(s)
    for hi in range(heads):
        z0 = 0 if heads == 1 else (hi - .5) * .36 * b; hx, hy = fx * 1.15 + .05, sh + .27 * head * (.9 + .1 * T); r = .135 * head; c = (hx, hy, z0)
        if heads > 1: m.bone((fx, sh, z0 * .5), c, .08, .07, skin, .05, mat)
        if skull:
            m.ball((hx - .01, hy + .02, z0), (r * 1.02, r * .98, r * .88), skin, .03, 'bone'); m.ball((hx + r * .55, hy - r * .62, z0), (r * .5, r * .34, r * .5), skin, .05, 'bone')
            for s in (-1, 1): m.ball((hx + r * .82, hy + r * .02, z0 + s * r * .4), r * .27, (14, 10, 14), .008, 'cloth'); m.ball((hx + r * .92, hy + r * .02, z0 + s * r * .4), r * .13, eye, 0, 'glow')
            m.ball((hx + r * 1.0, hy - r * .3, z0), r * .12, (14, 10, 14), 0, 'cloth')
            for i in range(5): m.box((hx + r * 1.03, hy - r * .66, z0 + (i - 2) * r * .16), (.006, r * .13, r * .05), (240, 232, 210), 0, 'bone', r=.004)
        elif not (helm == 'full'):
            m.ball(c, (r, r * 1.12, r * .9), skin, .04, mat); m.ball((hx + r * .35, hy - r * .55, z0), (r * .62, r * .5, r * .62), skin, .06, mat)
            if snout: m.bone((hx + r * .5, hy - r * .15, z0), (hx + r * (.8 + snout), hy - r * .35, z0), r * .52, r * .34, lite(skin, .1), .05, mat); m.ball((hx + r * (.98 + snout), hy - r * .22, z0), r * .2, dark(skin, .75), .02, 'skin')
            elif beak: m.bone((hx + r * .7, hy - r * .05, z0), (hx + r * 1.7, hy - r * .45, z0), r * .38, r * .04, beak, .03, 'bone')
            elif not tent: m.ball((hx + r * 1.02, hy - r * .12, z0), (r * .24, r * .26, r * .17), skin, .04, mat)
            for s in (-1, 1): m.ball((hx + r * .72, hy + r * .42, z0 + s * r * .38), (r * .28, r * .12, r * .3), dark(skin, .18), .03, mat)    # brow
            eyes(m, (hx + r * .84, hy + r * .16, z0), r * .38, r * .165, eye)
            if mouth or tusks:
                mx = hx + r * (.92 + (snout * .8 if snout else 0)); m.ball((mx, hy - r * .62, z0), (r * .2, r * (.12 + .12 * atk), r * .42), (52, 12, 16), .01, 'skin')
                for s in (-1, 1): m.bone((mx + r * .1, hy - r * .68, z0 + s * r * .32), (mx + r * .22, hy - r * (.35 - .25 * (tusks or 0)) , z0 + s * r * .38), r * .1, r * .015, (240, 230, 205), 0, 'bone')
        if ears:
            for s in (-1, 1): m.bone((hx - .02, hy + r * .1, z0 + s * r * .8), (hx - .1, hy + r * (.5 + .4 * ears), z0 + s * r * (1.1 + ears)), r * .3, r * .04, skin, .03, mat)
        if horns:
            for s in (-1, 1): m.path([(hx, hy + r * .75, z0 + s * r * .5), (hx + .02, hy + r * 1.1, z0 + s * r * (1.1 + .2 * horns)), (hx + .1, hy + r * (1.35 + .55 * horns), z0 + s * r * (1.1 + .2 * horns))], r * .27, r * .03, (206, 190, 156), .02, 'bone')
        if hair:
            m.ball((hx - r * .22, hy + r * .3, z0), (r * 1.02, r * .98, r * 1.02), hair, .02, 'fur')
            if female or hair and head and robe: m.bone((hx - r * .6, hy, z0), (hx - r * 1.1, sh - .22, z0), r * .85, r * .4, hair, .05, 'fur')
        if beard: m.bone((hx + r * .5, hy - r * .75, z0), (hx + r * .8, hy - r * 2.3, z0), r * .55, r * .08, beard, .04, 'fur')
        if mane: m.path([(hx - r * .4, hy + r * .8, z0), (hx - r, hy, z0), (hx - r * 1.3, sh, z0)], r * .9, r * .95, mane, .06, 'fur')
        if tent:
            for i in range(6): a = (i - 2.5) * .3; m.path([(hx + r * .7, hy - r * .4, z0 + a * r), (hx + r * 1.4, hy - r * 1.2, z0 + a * r * 1.6), (hx + r * (1.1 + .8 * atk), hy - r * (2.2 - .5 * atk), z0 + a * r * 2.2), (hx + r * (1.6 + .8 * atk), hy - r * (2.7 - .8 * atk), z0 + a * r * 2.4)], r * .24, r * .05, skin, .03, 'slime')
        if hood: m.ball((hx - r * .3, hy + r * .12, z0), (r * 1.22, r * 1.3, r * 1.16), hood, .03, 'cloth'); m.bone((hx - r * .5, hy + r * .9, z0), (hx - r * 1.3, hy + r * .9, z0), r * .5, r * .1, hood, .06, 'cloth'); m.bone((fx * .9, sh, z0), (hx - r * .3, hy - r * .4, z0), .15 * b, r * 1.0, hood, .05, 'cloth')
        if hat: m.ball((hx, hy + r * .72, z0), (r * 2.0, r * .2, r * 1.9), hat, .02, 'cloth'); m.path([(hx, hy + r * .7, z0), (hx - r * .25, hy + r * 1.9, z0), (hx - r * 1.0, hy + r * 2.9, z0)], r * .98, r * .1, hat, .04, 'cloth'); m.path([(hx + r * math.cos(a), hy + r * .92, z0 + r * .98 * math.sin(a)) for a in np.linspace(0, 6.283, 11)], r * .1, r * .1, GOLD, 0, 'metal')
        if helm:
            hc = armor or STEEL
            if helm == 'full': m.ball((hx - .01, hy + r * .22, z0), (r * 1.14, r * 1.12, r * 1.06), hc, .01, 'metal')
            else: m.ball((hx - r * .16, hy + r * .5, z0), (r * 1.12, r * .92, r * 1.1), hc, .01, 'metal'); m.path([(hx - r * .16 + r * 1.12 * math.cos(a), hy + r * .42, z0 + r * 1.1 * math.sin(a)) for a in np.linspace(0, 6.283, 13)], r * .1, r * .1, dark(hc, .25), .01, 'metal')
            if helm == 'full':
                m.bone((hx, hy - r * .1, z0), (hx + r * .15, hy - r * .8, z0), r * 1.0, r * .78, hc, .04, 'metal'); m.box((hx + r * 1.0, hy + r * .12, z0), (r * .2, r * .1, r * .72), (8, 6, 10), 0, 'cloth')
                eyes(m, (hx + r * 1.08, hy + r * .13, z0), r * .34, r * .1, eye); m.box((hx + r * 1.12, hy - r * .4, z0), (.012, r * .42, .012), lite(hc, .3), 0, 'metal')
            else: m.box((hx + r * 1.0, hy + r * .16, z0), (.014, r * .3, r * .08), hc, .01, 'metal')
        if plume: m.path([(hx + r * .3, hy + r * 1.25, z0), (hx - r * .5, hy + r * 1.75, z0), (hx - r * 1.6, hy + r * 1.1, z0), (hx - r * 2.0, hy, z0)], r * .3, r * .14, plume, .05, 'feather')
        if crown:
            for i in range(9): a = i * 6.283 / 9; q = (hx + r * .95 * math.cos(a), hy + r * .85, z0 + r * .9 * math.sin(a)); m.bone(q, (q[0], q[1] + r * .6, q[2]), r * .17, r * .05, GOLD, .015, 'metal')
            m.path([(hx + r * math.cos(a), hy + r * .8, z0 + r * .95 * math.sin(a)) for a in np.linspace(0, 6.283, 11)], r * .15, r * .15, GOLD, .01, 'metal'); m.ball((hx + r * 1.1, hy + r * .85, z0), r * .16, (255, 50, 60), 0, 'gem')
    return m

def quad(atk=0, col=(110, 104, 100), mat='fur', belly=None, L=1., leg=1., girth=1., neck=.32, nup=.5, head=1., snout=.9, ears=1, horns=0, tusks=0, tail='bushy', mane=None, eye=(255, 210, 60), hump=0.,
         fangs=True, wings=None, wmat='wing', hooves=False, spikes=0, flame=None, beard=None, manehead=False, stinger=False, snake=False, goat=False, legs=4, trunk=False, sheen=None):
    m = Model(); g = girth; by = .62 * leg + .1 * g; belly = belly or dark(col, .2); up = .12 * atk
    m.bone((-.42 * L, by, 0), (.36 * L, by + .04 + up, 0), .2 * g, .245 * g, col, .1, mat); m.bone((-.2 * L, by - .08 * g, 0), (.25 * L, by - .08 * g + up, 0), .16 * g, .19 * g, belly, .1, mat)
    if hump: m.ball((.24 * L, by + .2 * g + up, 0), (.28 * g, .2 * g * hump, .2 * g), col, .12, mat)
    for sx in (1, -1):
        for s in (-1, 1):
            x = sx * .36 * L; st = (.1 * s) * sx; lift = atk and sx > 0
            hip = (x, by - .02 + (up if sx > 0 else 0), s * .15 * g); R = .1 * g
            if lift: knee, foot = (x + .22, by - .12 + .1 * s, s * .17 * g), (x + .42, by - .3 + .22 * (s > 0), s * .17 * g)
            else: knee, foot = (x + st - .05 * sx - (.05 if sx < 0 else 0), by * .5, s * .165 * g), (x + st + .02, .05, s * .165 * g)
            m.bone(hip, knee, R * 1.35, R * .72, col, .07, mat); m.bone(knee, foot, R * .7, R * .5, dark(col, .12), .04, mat)
            if hooves: m.bone((foot[0] + .01, foot[1] + .01, foot[2]), (foot[0] + .04, foot[1] - .035, foot[2]), .055 * g, .065 * g, (40, 34, 32), .01, 'bone')
            else:
                m.ball((foot[0] + .045, foot[1] - .005, foot[2]), (.085 * g, .045, .06 * g), dark(col, .2), .03, mat)
                for j in (-1, 0, 1): m.bone((foot[0] + .1 * g, foot[1], foot[2] + j * .03 * g), (foot[0] + .165 * g, foot[1] - .035, foot[2] + j * .035 * g), .013, .003, (232, 224, 204), 0, 'bone')
    n0 = (.4 * L, by + .06 + up, 0); hd = (.44 * L + neck * (1.05 - .5 * nup) + .08 * atk, by + .1 + neck * nup * 1.25 + up * 1.2, 0); r = .15 * head
    m.bone(n0, hd, .19 * g, r * .95, col, .1, mat)
    if mane and not manehead: m.path([(-.05 * L, by + .22 * g, 0), (.25 * L, by + .27 * g + up, 0), (hd[0] - r * .8, hd[1] + r * .7, 0), (hd[0] - r * .1, hd[1] + r * 1.1, 0)], .07 * g, .07, mane, .05, 'fur' if not flame else 'glow')
    if manehead:
        for i in range(10): a = i * 6.283 / 10; m.ball((hd[0] - r * .7, hd[1] + math.sin(a) * r * 1.35, math.cos(a) * r * 1.35), (r * .8, r * .72, r * .72), mane, .06, 'fur')
    # head
    def beast(hd, r, col, horns, goat=False):
        m.ball(hd, (r * 1.1, r, r * .92), col, .05, mat); tip = (hd[0] + r * (1. + snout), hd[1] - r * .42, hd[2]); jaw = r * (.15 + .5 * atk)
        m.bone((hd[0] + r * .4, hd[1] - r * .12, hd[2]), tip, r * .62, r * .36, lite(col, .06), .06, mat)
        m.bone((hd[0] + r * .3, hd[1] - r * .55, hd[2]), (tip[0] - r * .2, tip[1] - r * .25 - jaw, hd[2]), r * .4, r * .22, dark(col, .15), .04, mat)
        m.bone((hd[0] + r * .6, hd[1] - r * .5, hd[2]), (tip[0] - r * .15, tip[1] - r * .1 - jaw * .5, hd[2]), r * .2, r * .2, (90, 16, 22), .01, 'skin')
        m.ball((tip[0] + r * .26, tip[1] + r * .12, tip[2]), r * .19, (24, 18, 20), .02, 'slime')
        if fangs:
            for s in (-1, 1):
                for j in range(3): x = tip[0] - r * (.02 + .32 * j); m.bone((x, tip[1] - r * .18, tip[2] + s * r * .24), (x + r * .02, tip[1] - r * (.52 if j == 0 else .36), tip[2] + s * r * .24), r * .085, r * .01, (245, 238, 215), 0, 'bone')
        for s in (-1, 1): m.ball((hd[0] + r * .62, hd[1] + r * .5, hd[2] + s * r * .42), (r * .36, r * .13, r * .26), dark(col, .2), .03, mat)
        eyes(m, (hd[0] + r * .74, hd[1] + r * .28, hd[2]), r * .5, r * .16, eye)
        if ears:
            for s in (-1, 1): m.bone((hd[0] - r * .25, hd[1] + r * .6, hd[2] + s * r * .6), (hd[0] - r * .5, hd[1] + r * (.9 + .75 * ears), hd[2] + s * r * (.75 if ears >= 1 else .95)), r * .3, r * .05, col, .03, mat)
        if horns:
            for s in (-1, 1): m.path([(hd[0], hd[1] + r * .8, hd[2] + s * r * .42), (hd[0] - r * .5, hd[1] + r * (1.2 + .5 * horns), hd[2] + s * r * .8), (hd[0] - r * 1.4 * horns, hd[1] + r * (1.1 + .5 * horns), hd[2] + s * r * 1.3), (hd[0] - r * 1.6 * horns, hd[1] + r * .5, hd[2] + s * r * 1.6)], r * .27, r * .05, (196, 180, 148), .02, 'bone')
        if tusks:
            for s in (-1, 1): m.path([(tip[0] - r * .3, tip[1] - r * .3, s * r * .32), (tip[0] + r * .15, tip[1] - r * .2, s * r * .58), (tip[0] + r * .25, tip[1] + r * .55 * tusks, s * r * .62)], r * .13, r * .02, (240, 230, 200), .01, 'bone')
        if beard or goat: m.bone((tip[0] - r * .4, tip[1] - r * .5 - jaw, 0), (tip[0] - r * .5, tip[1] - r * 1.5 - jaw, 0), r * .22, r * .03, beard or (225, 220, 205), .03, 'fur')
    beast(hd, r, col, horns, goat)
    if tail == 'bushy': m.path([(-.5 * L, by + .06, 0), (-.72 * L, by + .02, .03), (-.95 * L, by - .16, .06)], .085 * g, .03, col, .06, mat)
    elif tail == 'thin': m.path([(-.55 * L, by + .05, 0), (-.8 * L, by - .02, .04), (-1.0 * L, by + .1, .1), (-1.2 * L, by + .05, .14)], .045 * g, .012, mixc(col, (190, 130, 120), .5), .03, 'skin')
    elif tail == 'stub': m.ball((-.58 * L, by + .1, 0), .07 * g, col, .05, mat)
    elif tail == 'long': m.path([(-.52 * L, by, 0), (-.85 * L, by - .15, .03), (-1.2 * L, by - .3, .08), (-1.5 * L, by - .2, .16)], .15 * g, .02, col, .06, mat)
    elif tail == 'flame': m.path([(-.52 * L, by + .1, 0), (-.75 * L, by + .22, 0), (-.9 * L, by + .05, 0)], .09, .02, flame, .06, 'glow')
    if stinger: m.path([(-.5 * L, by + .1, 0), (-.8 * L, by + .3, 0), (-.78 * L, by + .75, 0), (-.45 * L, by + .95, 0), (-.25 * L, by + .85, 0)], .085, .055, (150, 40, 34), .03, 'scale'); m.bone((-.27 * L, by + .87, 0), (-.05 * L, by + .7, 0), .06, .004, (30, 20, 24), .02, 'gem')
    if snake: m.path([(-.5 * L, by + .1, 0), (-.8 * L, by + .25, 0), (-.72 * L, by + .6, .05), (-.5 * L, by + .75, .1)], .07, .05, (70, 130, 60), .03, 'scale'); m.ball((-.44 * L, by + .75, .11), (.1, .06, .07), (80, 145, 66), .04, 'scale'); eyes(m, (-.38 * L, by + .78, .11), .045, .016, (255, 230, 60))
    if wings: bat_wings(m, (.08 * L, by + .2 * g + up, .1), .85, wings, 1.1 + .25 * atk, mat=wmat)
    for i in range(spikes): x = -.4 * L + i * (.75 * L / max(1, spikes - 1)); m.bone((x, by + .18 * g + up * (x > 0), 0), (x - .06, by + .36 * g + up * (x > 0), 0), .05 * g, .004, BONE, .015, 'bone')
    return m

def spider(atk=0, col=(58, 46, 44), mark=(180, 40, 30), eye=(255, 60, 40)):
    m = Model(); up = .1 * atk
    m.ball((-.42, .62, 0), (.42, .34, .36), col, .06, 'fur'); m.ball((-.5, .86, 0), (.16, .1, .12), mark, .04, 'fur'); m.ball((.1, .5 + up, 0), (.24, .17, .22), col, .05, 'fur'); m.ball((.32, .5 + up, 0), (.14, .13, .15), dark(col, .2), .05, 'fur')
    for i in range(4):
        for s in (-1, 1):
            a = [-.55, -.15, .25, .62][i]; r = (atk and i == 3); x = .1 + a * .35
            k = (x + a * .75, 1.02 + (.25 if r else 0) - .06 * (i % 2), s * (.52 + .06 * (i in (1, 2)))); f = (x + a * 1.5 + (.15 if r else 0), .03 if not r else .7, s * .85)
            m.path([(x, .5 + up, s * .12), k, ((k[0] + f[0]) / 2 + .05, (k[1] + f[1]) / 2 + .04, (k[2] + f[2]) / 2 + s * .05), f], .062, .016, col, .03, 'fur'); m.ball(k, .056, mixc(col, mark, .5), .02, 'fur')
    for z, y, r in ((.05, .56, .036), (.12, .55, .028), (.035, .48, .022), (.095, .475, .02)):
        for s in (-1, 1): m.ball((.45, y + up, s * z), r, eye, 0, 'glow')
    for s in (-1, 1): m.path([(.42, .42 + up, s * .06), (.52, .36 + up, s * .08), (.5 + .06 * atk, .22 + up, s * .04)], .045, .006, (30, 20, 22), .01, 'gem')
    return m

def toad(atk=0, col=(110, 92, 58), belly=(190, 176, 126), eye=(255, 190, 40)):
    m = Model(); u = .14 * atk
    m.ball((-.1, .4 + u, 0), (.46, .34, .4), col, .1, 'warts'); m.ball((.05, .3 + u, 0), (.36, .24, .34), belly, .1, 'warts'); m.ball((.3, .52 + u, 0), (.27, .2, .3), col, .12, 'warts')
    m.ball((.42, .46 + u, 0), (.2, .025 + .09 * atk, .24), (120, 30, 40), .02, 'slime'); m.ball((.44, .38 + u - .05 * atk, 0), (.17, .06, .23), belly, .05, 'warts')
    if atk: m.path([(.5, .44 + u, 0), (.85, .5 + u, .02), (1.15, .42 + u, 0)], .04, .03, (220, 70, 90), .02, 'slime'); m.ball((1.18, .42 + u, 0), .065, (230, 80, 100), .03, 'slime')
    for s in (-1, 1):
        m.ball((.3, .72 + u, s * .18), .105, col, .04, 'warts'); m.ball((.36, .73 + u, s * .2), .07, eye, 0, 'gem'); m.ball((.41, .73 + u, s * .21), (.03, .045, .022), (10, 8, 8), 0, 'gem')
        m.path([(-.3, .35 + u, s * .3), (-.05, .2, s * .5), (-.42, .08, s * .46)], .14, .07, col, .06, 'warts'); m.path([(.2, .3 + u, s * .28), (.3, .16, s * .42), (.36, .04, s * .4)], .08, .05, col, .05, 'warts')
        for j in (-1, 0, 1): m.bone((.36, .04, s * .4 + j * .02), (.5, .025, s * .4 + j * .07), .026, .016, col, .02, 'warts'); m.bone((-.4, .06, s * .46), (-.18, .025, s * .5 + j * .09), .03, .018, col, .02, 'warts')
    return m

def worm(atk=0, col=(120, 60, 70), belly=None, legs=0, r=.2, eye=None, mat='slime', teeth=True, feelers=False, rear=1.):
    m = Model(); belly = belly or lite(col, .35); h = (.75 + .2 * atk) * rear
    P = [(-1.0, .1, .1), (-.75, r * .9, -.12), (-.4, r, .16), (0, r * 1.05, -.05), (.18, .45 * h, 0), (.2, .85 * h, 0), (.42 + .16 * atk, 1.05 * h, 0)]
    Q = []; 
    for i in range(len(P) - 1):
        for t in (0, .33, .66): Q.append(tuple(P[i][j] + (P[i + 1][j] - P[i][j]) * t for j in range(3)))
    Q.append(P[-1])
    for i, q in enumerate(Q):
        rr = r * min(1, .3 + i * .16); m.ball(q, rr * (1.0 if i % 2 else 1.1), col if i % 2 else dark(col, .22), .05, mat)
        if legs and 2 < i < len(Q) - 1:
            for s in (-1, 1): m.path([(q[0], q[1] - rr * .3, q[2] + s * rr * .8), (q[0] + .1, q[1] - rr * .1, q[2] + s * (rr + .16)), (q[0] + .16, max(.02, q[1] - rr - .1), q[2] + s * (rr + .2))], .035, .008, (210, 170, 90), .02, 'bone')
    hd = P[-1]; d = norm((.9, .1 - .2 * atk, 0)); h2 = V(*hd) + d * r * .9
    m.ball(hd, r * 1.2, col, .06, mat); m.ball(tuple(h2), (r * .35, r * .8, r * .8), (70, 12, 24), .02, 'slime')
    if teeth:
        for i in range(12): a = i * 6.283 / 12; q = h2 + V(0, math.sin(a), math.cos(a)) * r * .82; m.bone(tuple(q), tuple(q + d * r * .55 - V(0, math.sin(a), math.cos(a)) * r * (.35 - .3 * atk)), r * .13, r * .01, (245, 236, 210), .01, 'bone')
    for s in (-1, 1):
        if eye: m.ball((hd[0] + r * .55, hd[1] + r * .85, s * r * .6), r * .22, eye, 0, 'glow')
        if feelers: m.path([(hd[0], hd[1] + r, s * r * .5), (hd[0] + .25, hd[1] + r + .28, s * .22), (hd[0] + .55, hd[1] + r + .1, s * .32)], .025, .006, col, .02, mat)
    return m

def ooze(atk=0, col=(90, 190, 80), core=(200, 255, 140), eyesn=2, bones=True, mouthy=False, mat='slime'):
    m = Model(); rnd = random.Random(5); s = 1 + .12 * atk
    m.ball((0, .3, 0), (.62, .42 * s, .52), col, .2, mat); m.ball((.12 + .1 * atk, .62 * s, 0), (.36, .34, .34), col, .25, mat); m.ball((.3 + .3 * atk, .8 * s, .02), .17, col, .2, mat)
    for i in range(9): a = i * .7; m.ball((math.cos(a) * .62, .07, math.sin(a) * .5), (.16 + .07 * rnd.random(), .08, .14), col, .14, mat)
    for i in range(10): m.ball((rnd.uniform(-.45, .4), rnd.uniform(.25, .75), .34 + rnd.uniform(-.1, .1)), .02 + .035 * rnd.random(), lite(col, .45), .02, mat)
    if atk:
        for z in (-.2, .25): m.path([(.3, .5, z), (.7, .75, z * 1.4), (1.0, .55, z * 1.2)], .11, .06, col, .1, mat)
    if bones: m.ball((-.1, .52, .4), (.1, .11, .08), BONE, .01, 'bone'); m.bone((-.35, .3, .46), (-.1, .22, .52), .026, .026, BONE, 0, 'bone'); m.ball((-.06, .54, .475), .028, (12, 20, 10), 0, 'cloth'); m.ball((-.15, .54, .475), .028, (12, 20, 10), 0, 'cloth')
    for i in range(eyesn):
        x, y, z = (.36 + .22 * atk, .92 * s, .1 - .2 * i) if eyesn == 2 else (rnd.uniform(-.1, .5), rnd.uniform(.3, 1.0), rnd.uniform(.1, .42)); r = .055 if eyesn == 2 else rnd.uniform(.04, .085)
        m.ball((x, y, z), r * 1.25, dark(col, .4), .03, mat); m.ball((x + r * .5, y, z + r * .3), r, core, 0, 'gem' if eyesn > 2 else 'glow'); m.ball((x + r * 1.25, y, z + r * .6), r * .45, (12, 8, 10), 0, 'gem')
    if mouthy:
        for x, y, z, r in ((.38, .5, .22, .16), (-.12, .72, .3, .11), (.1, .22, .46, .13)):
            m.ball((x, y, z), (r, r * (.5 + .3 * atk), r), (80, 10, 20), .02, 'slime')
            for j in range(5):
                for u in (1, -1): m.bone((x + (j - 2) * r * .36, y + u * r * .45, z + r * .8), (x + (j - 2) * r * .36, y + u * r * .05, z + r * 1.05), r * .13, .003, (240, 230, 205), 0, 'bone')
    return m

def dragon(atk=0, col=(180, 40, 34), belly=(226, 180, 110), wing=(120, 24, 26), heads=1, wings=True, legs=4, size=1., horn=(220, 206, 170), eye=(255, 220, 60), spines=True, neckl=1., mat='bigscale', beak=False, fur=None, wspan=1.25, tailclub=False):
    m = Model(); u = .12 * atk; by = .78
    m.ball((-.12, by + u * .4, 0), (.5, .33, .3), col, .1, mat); m.ball((.24, by + .1 + u, 0), (.32, .34, .29), col, .14, mat); m.ball((.24, by - .06 + u, 0), (.3, .3, .23), belly, .08, 'scale'); m.ball((-.12, by - .1, 0), (.42, .26, .22), belly, .08, 'scale')
    m.path([(-.5, by - .02, 0), (-.85, by - .25, .08), (-1.2, .32, .28), (-1.55, .16, .3), (-1.85, .26, .1)], .2, .025, col, .07, mat)
    m.blade((-1.82, .25, .12), (-2.08, .42, -.05), .1, .02, wing, 'wing')
    for sx in ((1, -1) if legs == 4 else (-1,)):
        for s in (-1, 1):
            x = .3 if sx > 0 else -.32; lift = atk and sx > 0 and s > 0
            if lift: k, f = (x + .34, by - .05, s * .3), (x + .62, by + .06, s * .3)
            else: k, f = (x + (.16 if sx > 0 else .12), .42, s * .34), (x + (.06 if sx > 0 else -.06) + .06 * s, .08, s * .34)
            m.bone((x, by - .06 + (u if sx > 0 else 0), s * .2), k, .17, .1, col, .08, mat); m.bone(k, f, .1, .062, col, .04, mat); m.ball((f[0] + .06, f[1] - .02, f[2]), (.12, .055, .085), col, .03, mat)
            for j in (-1, 0, 1): m.bone((f[0] + .14, f[1] - .02, f[2] + j * .045), (f[0] + .27, f[1] - .055, f[2] + j * .06), .026, .004, horn, .01, 'bone')
    N = [(0, 0)] if heads == 1 else [(-.32, -.1), (0, .16), (.32, -.02)][:heads] if heads <= 3 else []
    for i, (dz, dy) in enumerate(N):
        nl = neckl * (1 if heads == 1 else .95); a0 = (.42, by + .2 + u, dz * .4); a1 = (.6, by + .5 * nl + u + dy, dz * .8); a2 = (.72 + .16 * atk, by + .82 * nl + u + dy - .1 * atk, dz); a3 = (.94 + .3 * atk, by + .94 * nl + u + dy - .2 * atk, dz)
        m.path([a0, a1, a2, a3], .19 if heads == 1 else .13, .1, fur or col, .07, mat); m.path([(a0[0] + .1, a0[1] - .06, a0[2]), (a1[0] + .09, a1[1] - .03, a1[2]), (a2[0] + .06, a2[1] - .08, a2[2])], .12 if heads == 1 else .08, .06, belly, .04, 'scale')
        r = .15 if heads == 1 else .12; h = a3; m.ball(h, (r * 1.15, r * .92, r * .95), col, .05, mat); tip = (h[0] + r * 2.3, h[1] - r * .5, dz); jw = r * (.1 + .9 * atk)
        m.bone((h[0] + r * .5, h[1] - r * .05, dz), tip, r * .62, r * .4, col, .05, mat)
        m.bone((h[0] + r * .2, h[1] - r * .55, dz), (tip[0] - r * .15 - jw * .3, tip[1] - r * .3 - jw, dz), r * .42, r * .26, dark(col, .2), .04, mat)
        m.bone((h[0] + r * .7, h[1] - r * .45, dz), (tip[0] - r * .3, tip[1] - r * .1 - jw * .5, dz), r * .26, r * .2, (150, 26, 22), .01, 'skin')
        for s in (-1, 1):
            m.ball((tip[0] + r * .15, tip[1] + r * .26, dz + s * r * .2), r * .1, (20, 10, 10), .02, 'cloth')
            for j in range(4): x = tip[0] - r * (.05 + .4 * j); m.bone((x, tip[1] - r * .1 + j * r * .06, dz + s * r * .33), (x + r * .03, tip[1] - r * (.55 if j != 1 else .4) + j * r * .06, dz + s * r * .33), r * .09, r * .01, (248, 240, 220), 0, 'bone')
            m.ball((h[0] + r * .55, h[1] + r * .5, dz + s * r * .5), (r * .5, r * .16, r * .24), dark(col, .25), .03, mat); m.path([(h[0] - r * .3, h[1] + r * .6, dz + s * r * .5), (h[0] - r * 1.5, h[1] + r * 1.2, dz + s * r * .85), (h[0] - r * 2.5, h[1] + r * 1.1, dz + s * r * .9)], r * .3, r * .03, horn, .02, 'bone')
            m.bone((h[0] - r * .3, h[1] - r * .1, dz + s * r * .8), (h[0] - r * 1.2, h[1] - r * .3, dz + s * r * 1.3), r * .2, r * .02, horn, .02, 'bone')
        eyes(m, (h[0] + r * .72, h[1] + r * .3, dz), r * .56, r * .19, eye)
        if spines:
            for j in range(5): t = j / 4; q = tuple(a1[c] + (a3[c] - a1[c]) * t for c in range(3)); m.bone((q[0] - .1, q[1] + .08, q[2]), (q[0] - .24, q[1] + .2, q[2]), .04, .004, horn, .02, 'bone')
    if spines:
        for j in range(8): x = .3 - j * .13; m.bone((x, by + .32 + (u if x > 0 else 0) - max(0, -x - .3) * .5, 0), (x - .1, by + .5 + (u if x > 0 else 0) - max(0, -x - .3) * .5, 0), .05, .004, horn, .02, 'bone')
    if wings: bat_wings(m, (.12, by + .3 + u, .14), wspan, wing, 1.15 + .15 * atk, back=.5)
    return m

def swarm(atk=0, kind='crow', n=7, col=(34, 34, 44), eye=(255, 60, 40)):
    m = Model(); rnd = random.Random(3 if kind == 'crow' else 9)
    for i in range(n):
        if kind == 'crow':
            x, y, z = (-.75 + (i % 4) * .5 + rnd.uniform(-.1, .1), .45 + (i // 4) * .55 + rnd.uniform(-.12, .16) , rnd.uniform(-.3, .3)); x += .18 * atk; f = (1 if (i + atk) % 2 else -1) * .26
            m.bone((x - .16, y, z), (x + .1, y + .02, z), .06, .085, col, .05, 'feather'); m.ball((x + .19, y + .07, z), .065, col, .04, 'feather'); m.bone((x + .24, y + .065, z), (x + .37, y + .04, z), .028, .004, (210, 170, 70), .01, 'bone')
            m.fan([(x - .12, y, z), (x - .4, y + .05, z - .09), (x - .42, y - .02, z + .09)], .012, col, .02, 'feather')
            for s in (-1, 1): m.fan([(x + .06, y + .03, z + s * .05), (x + .1, y + f, z + s * .36), (x - .1, y + f * 1.5, z + s * .56), (x - .14, y + f * .5, z + s * .3), (x - .12, y, z + s * .06)], .013, dark(col, .15), .02, 'feather')
            for s in (-1, 1): m.ball((x + .23, y + .1, z + s * .048), .017, eye, 0, 'glow')
        else:
            x, z = -.85 + (i % 4) * .52 + rnd.uniform(-.1, .1), (-.42 if i < 4 else .3) + rnd.uniform(-.1, .1); y = .1 + (.24 * atk if i % 3 == 1 else 0) + (.32 if kind == 'pile' and i > 5 else 0); a = rnd.uniform(-.2, .3)
            m.bone((x - .14, y + .03, z), (x + .1, y + .03 + a * .3, z), .13, .1, col, .06, 'fur'); m.bone((x + .16, y + .05 + a * .35, z), (x + .34, y + .01 + a * .45, z), .075, .025, lite(col, .1), .04, 'fur')
            m.path([(x - .26, y, z), (x - .45, y - .03, z + .06), (x - .62, .04, z - .02)], .025, .008, (190, 130, 120), .02, 'skin')
            for s in (-1, 1): m.ball((x + .12, y + .15 + a * .3, z + s * .06), (.02, .045, .035), (180, 120, 112), .01, 'skin'); m.ball((x + .24, y + .08 + a * .4, z + s * .042), .017, eye, 0, 'glow'); m.bone((x + .08, y, z + s * .08), (x + .14, .02, z + s * .09), .025, .016, (190, 130, 120), .02, 'skin')
    return m

def treant(atk=0, bark=(98, 74, 48), leaf=(66, 122, 44), eye=(255, 190, 50)):
    m = humanoid(atk, skin=bark, mat='bark', cloth=None, build=1.7, tall=1.15, arms=1.35, head=1.25, eye=eye, claws=True, belt=False, hunch=.25); rnd = random.Random(4)
    for i in range(13):
        a = rnd.uniform(0, 6.28); r = rnd.uniform(.1, .42); y = rnd.uniform(1.85, 2.35); c = (math.cos(a) * r + .05, y, math.sin(a) * r); m.bone((.08, 1.8, 0), c, .05, .02, bark, .03, 'bark'); m.ball(c, .13 + .09 * rnd.random(), mixc(leaf, (150, 170, 60), rnd.random() * .4), .04, 'fur')
    for s in (-1, 1):
        for j in range(3): m.ball((-.05 + .06 * j, 1.62 + .06 * j, s * (.42 + .05 * j)), .1, leaf, .04, 'fur')
        for j in range(4): m.path([(s * .17, .1, s * .2), (s * .17 + math.cos(j * 1.6) * .22, .04, s * .2 + math.sin(j * 1.6) * .2)], .07, .012, bark, .05, 'bark')
    return m
