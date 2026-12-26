"""RDQ3 -- a small sculpting renderer: creatures are built from spheres,
bones, plates and blades that melt into each other (signed distance fields),
then lit and drawn.  Needs numpy.  Used by tools/make_art.py.

Model space: x forward, y up, z to the creature's right (toward the viewer).
Everything is drawn facing right; foes are mirrored."""
import numpy as np

F = np.float32
def V(*a): return np.array(a, F)
def norm(v): v = np.asarray(v, F); return v / max(1e-6, float(np.sqrt((v * v).sum())))

def rot(x=0, y=0, z=0):
    x, y, z = np.radians([x, y, z])
    X = np.array([[1, 0, 0], [0, np.cos(x), -np.sin(x)], [0, np.sin(x), np.cos(x)]])
    Y = np.array([[np.cos(y), 0, np.sin(y)], [0, 1, 0], [-np.sin(y), 0, np.cos(y)]])
    Z = np.array([[np.cos(z), -np.sin(z), 0], [np.sin(z), np.cos(z), 0], [0, 0, 1]])
    return (Z @ Y @ X).astype(F)

def aim(d, up=(0, 1, 0)):
    """a rotation whose local y axis points along d"""
    y = norm(d); u = np.asarray(up, F)
    if abs(float(y @ norm(u))) > .95: u = V(1, 0, 0)
    x = norm(np.cross(u, y)); z = np.cross(x, y)
    return np.stack([x, y, z], 1).astype(F)

class Model:
    def __init__(s): s.p = []; s.pts = []
    def _add(s, kind, a, col, k, mat, ext): s.p.append((kind, a, np.array(col, F) / 255, F(k), mat)); s.pts.append(ext)
    def bone(s, a, b, r1, r2, col, k=.06, mat='skin'):
        a, b = V(*a), V(*b); s._add('bone', (a, b, F(r1), F(r2)), col, k, mat, (np.minimum(a - r1, b - r2), np.maximum(a + r1, b + r2)))
    def path(s, pts, r1, r2, col, k=.06, mat='skin'):
        n = len(pts) - 1
        for i in range(n): s.bone(pts[i], pts[i + 1], r1 + (r2 - r1) * i / n, r1 + (r2 - r1) * (i + 1) / n, col, k, mat)
    def ball(s, c, r, col, k=.06, mat='skin', R=None):
        c = V(*c); r = V(*(r if np.ndim(r) else (r, r, r))); m = float(r.max())
        s._add('ball', (c, r, R), col, k, mat, (c - m, c + m))
    def box(s, c, h, col, k=0, mat='metal', R=None, r=.02):
        c = V(*c); h = V(*h); m = float(np.sqrt((h * h).sum())) + r
        s._add('box', (c, h, R, F(r)), col, k, mat, (c - m, c + m))
    def blade(s, base, tip, w, t, col, mat='metal', side=None, k=0):
        """a flat, pointed blade from base to tip, w wide, t thick"""
        base, tip = V(*base), V(*tip); L = float(np.sqrt(((tip - base) ** 2).sum()))
        R = aim(tip - base, (0, 0, 1) if side is None else side)
        s._add('blade', (base, R, F(L), F(w), F(t)), col, k, mat, (np.minimum(base, tip) - w, np.maximum(base, tip) + w))
    def fan(s, pts, t, col, k=.02, mat='wing'):
        """a thin sheet: triangles sharing pts[0]"""
        P = [V(*p) for p in pts]
        for i in range(1, len(P) - 1):
            a, b, c = P[0], P[i], P[i + 1]
            s._add('tri', (a, b, c, F(t)), col, k, mat, (np.minimum(np.minimum(a, b), c) - t, np.maximum(np.maximum(a, b), c) + t))

def L2(v): return np.sqrt(np.einsum('ij,ij->i', v, v))

def dist(pr, p):
    kind, a = pr[0], pr[1]
    if kind == 'bone':
        A, B, r1, r2 = a; ba = B - A; pa = p - A
        t = np.clip(pa @ ba / max(1e-9, float(ba @ ba)), 0, 1)
        return L2(pa - t[:, None] * ba) - (r1 + (r2 - r1) * t)
    if kind == 'ball':
        c, r, R = a; q = p - c
        if R is not None: q = q @ R
        if r[0] == r[1] == r[2]: return L2(q) - r[0]
        k0 = L2(q / r); k1 = L2(q / (r * r))
        return np.where(k0 < 1e-4, -r.min(), k0 * (k0 - 1) / np.maximum(k1, 1e-6))
    if kind == 'box':
        c, h, R, r = a; q = p - c
        if R is not None: q = q @ R
        q = np.abs(q) - h + r
        return L2(np.maximum(q, 0)) + np.minimum(q.max(1), 0) - r
    if kind == 'blade':
        base, R, L, w, t = a; q = (p - base) @ R
        y = q[:, 1]; taper = np.clip((L - y) / (L * .28), 0, 1)
        qx = np.abs(q[:, 0]) - w * taper
        edge = t * np.clip(1 - np.abs(q[:, 0]) / (w * np.maximum(taper, .05)), .12, 1)
        d = np.maximum(np.maximum(qx * .9, np.abs(q[:, 2]) - edge), np.maximum(-y, y - L))
        return d * .8
    if kind == 'tri':
        A, B, C, t = a; ba, cb, ac = B - A, C - B, A - C; n = np.cross(ba, ac)
        pa, pb, pc = p - A, p - B, p - C
        s = np.sign(pa @ np.cross(ba, n)) + np.sign(pb @ np.cross(cb, n)) + np.sign(pc @ np.cross(ac, n))
        def e(q, v): u = np.clip(q @ v / max(1e-9, float(v @ v)), 0, 1); w = q - u[:, None] * v; return np.einsum('ij,ij->i', w, w)
        out = np.minimum(np.minimum(e(pa, ba), e(pb, cb)), e(pc, ac))
        return np.sqrt(np.where(s < 2, out, (pa @ n) ** 2 / max(1e-9, float(n @ n)))) - t

def field(M, p, cull=None):
    d = np.full(len(p), 9., F)
    for i, pr in enumerate(M.p):
        x = dist(pr, p).astype(F); k = pr[3]
        if k > 0: h = np.maximum(k - np.abs(d - x), 0) / k; d = np.minimum(d, x) - h * h * k * F(.25)
        else: d = np.minimum(d, x)
    return d

_perm = np.random.RandomState(7).rand(4096).astype(F)
def noise(p):
    i = np.floor(p).astype(np.int64); f = p - i; f = f * f * (3 - 2 * f)
    def h(dx, dy, dz): return _perm[((i[:, 0] + dx) * 73856093 ^ (i[:, 1] + dy) * 19349663 ^ (i[:, 2] + dz) * 83492791) & 4095]
    x, y, z = f[:, 0], f[:, 1], f[:, 2]
    a = h(0, 0, 0) * (1 - x) + h(1, 0, 0) * x; b = h(0, 1, 0) * (1 - x) + h(1, 1, 0) * x
    c = h(0, 0, 1) * (1 - x) + h(1, 0, 1) * x; d = h(0, 1, 1) * (1 - x) + h(1, 1, 1) * x
    return ((a * (1 - y) + b * y) * (1 - z) + (c * (1 - y) + d * y) * z).astype(F)
def fbm(p): return noise(p) * .55 + noise(p * 2.1 + 5) * .3 + noise(p * 4.3 + 9) * .15
def cells(p):
    """distance to the nearest scattered point: scales, warts"""
    i = np.floor(p).astype(np.int64); best = np.full(len(p), 9., F)
    for dx in (-1, 0, 1):
        for dy in (-1, 0, 1):
            for dz in (-1, 0, 1):
                c = i + np.array([dx, dy, dz]); hh = (c[:, 0] * 73856093 ^ c[:, 1] * 19349663 ^ c[:, 2] * 83492791)
                o = np.stack([_perm[(hh + 11 * j) & 4095] for j in range(3)], 1) * .7 + .15
                best = np.minimum(best, L2(c + o - p))
    return best

# height of the surface detail, per material (also darkens the color)
def detail(mat, p):
    if mat == 'fur': return fbm(p * V(9, 5, 9) + noise(p * 6)[:, None] * 2) * 1.0 + noise(p * V(38, 16, 38)) * .6
    if mat == 'scale': return -np.minimum(cells(p * 13), .8) * 1.1
    if mat == 'bigscale': return -np.minimum(cells(p * 7), .8) * 1.3
    if mat == 'stone': return fbm(p * 7) * 1.3 - (np.abs(noise(p * 3.1) - .5) < .035) * .5
    if mat == 'bark': return fbm(p * V(16, 3, 16)) * 1.7
    if mat == 'cloth': return noise(p * V(7, 1.2, 7)) * 1.3 + noise(p * 40) * .14
    if mat == 'warts': return np.maximum(0, .32 - cells(p * 9)) * 2.4 + fbm(p * 6) * .3
    if mat == 'bone': return fbm(p * 11) * .5
    if mat == 'feather': return noise(p * V(9, 22, 9)) * 1.0
    if mat == 'wing': return fbm(p * 6) * .7
    if mat == 'skin': return fbm(p * 8) * .35
    if mat == 'slime': return fbm(p * 4) * .5
    return np.zeros(len(p), F)
SPEC = dict(metal=(.95, 40), slime=(.95, 50), scale=(.42, 22), bigscale=(.4, 20), skin=(.16, 14), warts=(.35, 18), bone=(.2, 16), wing=(.18, 10), fur=(.06, 6),
            gem=(1., 60), leather=(.22, 14), cloth=(.03, 5), stone=(.07, 6), bark=(.03, 5), feather=(.08, 6))
BUMP = dict(fur=.020, scale=.030, bigscale=.05, stone=.045, bark=.05, cloth=.045, warts=.05, bone=.016, feather=.022, wing=.02, skin=.012, slime=.02)

def render(M, px, yaw=36, pitch=7, ss=2, light=(-.55, .75, .62), key=(1.0, .95, .86), rim=(.42, .55, .85), amb=(.26, .28, .36)):
    """-> (H, W, 4) floats 0..1 (color, coverage), pixel x of model x=0,z=0, pixel y of the ground"""
    R = rot(x=pitch) @ rot(y=-yaw)                       # model -> view; view z toward the viewer
    corners = []
    for lo, hi in M.pts:
        for i in range(8): corners.append(R @ V(*[(lo, hi)[i >> j & 1][j] for j in range(3)]))
    c = np.array(corners); lo, hi = c.min(0) - .04, c.max(0) + .04
    W, H = int(np.ceil((hi[0] - lo[0]) * px)), int(np.ceil((hi[1] - lo[1]) * px))
    xs = lo[0] + (np.arange(W * ss) + .5) / (px * ss); ys = hi[1] - (np.arange(H * ss) + .5) / (px * ss)
    X, Y = np.meshgrid(xs, ys); n = X.size
    o = np.stack([X.ravel(), Y.ravel(), np.full(n, hi[2] + .05)], 1).astype(F)
    # each primitive is only looked at by rays near it
    P = o @ R                                             # to model space (R is orthonormal)
    D = (V(0, 0, -1) @ R).astype(F)
    t = np.zeros(n, F); alive = np.arange(n); hit = np.zeros(n, bool); far = float(hi[2] - lo[2] + .1)
    near = np.full(n, 9., F)
    for step in range(90):
        q = P[alive] + t[alive, None] * D
        d = field(M, q); near[alive] = np.minimum(near[alive], d)
        h = d < .0022; hit[alive[h]] = True
        t[alive] += np.maximum(d, .002) * .82
        alive = alive[~h & (t[alive] < far)]
        if not len(alive): break
    idx = np.nonzero(hit)[0]; q = P[idx] + t[idx, None] * D
    # which material and color
    ds = np.stack([dist(pr, q) for pr in M.p], 1); dm = ds.min(1, keepdims=True)
    s = np.array([max(float(pr[3]) * .28, .0035) for pr in M.p], F)
    w = np.exp(-(ds - dm) / s); w /= w.sum(1, keepdims=True)
    col = w @ np.stack([pr[2] for pr in M.p]); top = ds.argmin(1)
    e = .0025; tet = [V(1, -1, -1), V(-1, -1, 1), V(-1, 1, -1), V(1, 1, 1)]
    N = sum(v * field(M, q + v * e)[:, None] for v in tet); N /= np.maximum(L2(N), 1e-6)[:, None]
    mats = np.array([pr[4] for pr in M.p])[top]; h0 = np.zeros(len(q), F); G = np.zeros_like(N); spec = np.zeros(len(q), F); gl = np.ones(len(q), F)
    for m in set(mats):
        i = np.nonzero(mats == m)[0]; spec[i], gl[i] = SPEC.get(m, (0, 1))
        if m in BUMP:
            base = detail(m, q[i]); h0[i] = base - base.mean(); ee = .006
            g = np.stack([detail(m, q[i] + ee * np.eye(3, dtype=F)[j]) - base for j in range(3)], 1) / ee
            G[i] = g * BUMP[m] * .5
    N2 = N - (G - N * np.einsum('ij,ij->i', G, N)[:, None]); N2 /= np.maximum(L2(N2), 1e-6)[:, None]
    Lk = norm(V(*light) @ R); Vw = -D; Lr = norm(V(.8, .35, -.75) @ R); Lf = norm(V(.7, .1, .5) @ R)
    # shadows and dark creases
    sh = np.ones(len(q), F); tt = np.full(len(q), .03, F)
    for _ in range(14): d = field(M, q + N * .012 + Lk * tt[:, None]); sh = np.minimum(sh, np.clip(9 * d / tt, 0, 1)); tt += np.clip(d, .02, .12)
    ao = np.zeros(len(q), F)
    for a, wg in ((.04, 1.), (.1, .7), (.2, .45)): ao += wg * np.clip(a - field(M, q + N * a), 0, a) / a
    ao = np.clip(1 - .55 * ao, .15, 1)
    dif = np.clip(N2 @ Lk, 0, 1) * (.18 + .82 * sh); fil = np.clip(N2 @ Lf, 0, 1); rm = np.clip(N2 @ Lr, 0, 1) ** 1.5 * np.clip(1 - np.abs(N2 @ Vw), 0, 1) ** 1.2
    H2 = norm(Lk + Vw); sp = spec * np.clip(N2 @ H2, 0, 1) ** gl * (.25 + .75 * sh)
    tone = np.clip(1 + h0 * .55, .45, 1.5)[:, None]; base = np.clip(col * tone, 0, 1) ** 1.6      # rough linear light
    C = base * (V(*amb) * (ao * (.75 + .35 * (N2 @ (V(0, 1, 0) @ R.T @ R))))[:, None] * 1.5 + V(*key) * dif[:, None] * 1.45 * (ao[:, None] * .5 + .5) + V(.30, .28, .36) * fil[:, None] * ao[:, None] * .6)
    met = mats == 'metal'
    if met.any():
        r = 2 * np.einsum('ij,j->i', N2[met], Vw)[:, None] * N2[met] - Vw; sky = np.clip(r[:, 1] * .5 + .5, 0, 1)
        C[met] += (base[met] ** .7) * (np.abs(np.sin(sky * 7.5)) ** 3 * .24 + sky ** 3 * .16)[:, None] * ao[met, None]
    C += V(*rim) * rm[:, None] * ao[:, None] * .85 + V(1, .97, .9) * sp[:, None]
    g = mats == 'glow'
    if g.any(): C[g] = (col[g] ** 1.3) * (1.05 + .35 * np.clip(N[g] @ Vw, 0, 1))[:, None]
    C = C / (1 + .22 * C); C = np.clip(C * 1.08, 0, 1) ** (1 / 1.5)
    img = np.zeros((n, 4), F); img[idx, :3] = C; img[idx, 3] = 1
    # a dark line around the outside, so it stands off any background
    ln = ~hit & (near < 1.25 / px); img[ln, :3] = (.03, .025, .04); img[ln, 3] = 1
    img = img.reshape(H, ss, W, ss, 4) if False else img.reshape(H * ss, W * ss, 4)
    pre = img.copy(); pre[..., :3] *= img[..., 3:]
    out = pre.reshape(H, ss, W, ss, 4).mean((1, 3)); a = out[..., 3:]
    out[..., :3] = np.where(a > 0, out[..., :3] / np.maximum(a, 1e-4), 0)
    foot = R @ V(0, 0, 0)
    return out, (foot[0] - lo[0]) * px, (hi[1] - foot[1]) * px
