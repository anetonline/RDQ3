/* RDQ3 -- unpacking, scaling and showing the HD art.  See art.h. */
#include "art.h"
#include "term.h"
#include "caps.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SCENE_W 640
#define SCENE_H 224

int art_find(const char *name)
{
    int i;
    for (i = ART_FOE; i < ART_FX; i++) if (!strcmp(g_art[i].name, name)) return i;
    return -1;
}

int art_picture(const char *name)
{
    int i;
    for (i = ART_PICTURE; i < ART_COUNT; i++) if (!strcmp(g_art[i].name, name)) return i;
    return -1;
}

/* ------------------------------------------------------------------ */
/*  Inflate (RFC 1951): our own data, but never trusted past the ends  */
/* ------------------------------------------------------------------ */
typedef struct { const unsigned char *in; size_t n, at; unsigned bits; int nbits, bad; } In;
typedef struct { unsigned short count[16], sym[288]; } Huff;

static int bits(In *s, int need)
{
    unsigned v;
    while (s->nbits < need) {
        if (s->at >= s->n) { s->bad = 1; return 0; }
        s->bits |= (unsigned)s->in[s->at++] << s->nbits;
        s->nbits += 8;
    }
    v = s->bits & ((1u << need) - 1);
    s->bits >>= need;
    s->nbits -= need;
    return (int)v;
}
static int decode(In *s, const Huff *h)
{
    int len, code = 0, first = 0, index = 0;
    for (len = 1; len <= 15; len++) {
        int count = h->count[len];
        code |= bits(s, 1);
        if (s->bad) return -1;
        if (code - count < first) return h->sym[index + (code - first)];
        index += count;
        first = (first + count) << 1;
        code <<= 1;
    }
    s->bad = 1;
    return -1;
}
static void build(Huff *h, const unsigned char *len, int n)
{
    int i, offs[16];
    memset(h->count, 0, sizeof h->count);
    for (i = 0; i < n; i++) h->count[len[i]]++;
    h->count[0] = 0;
    offs[1] = 0;
    for (i = 1; i < 15; i++) offs[i + 1] = offs[i] + h->count[i];
    for (i = 0; i < n; i++) if (len[i]) h->sym[offs[len[i]]++] = (unsigned short)i;
}
static int inflate(const unsigned char *in, size_t n, unsigned char *out, size_t outn)
{
    static const unsigned short LB[29] = { 3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258 };
    static const unsigned char  LX[29] = { 0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0 };
    static const unsigned short DB[30] = { 1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577 };
    static const unsigned char  DX[30] = { 0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13 };
    static const unsigned char  ORD[19] = { 16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15 };
    In s;
    size_t o = 0;
    int last = 0;
    memset(&s, 0, sizeof s);
    s.in = in; s.n = n;
    while (!last && !s.bad) {
        int type;
        Huff lc, dc;
        unsigned char len[320];
        last = bits(&s, 1);
        type = bits(&s, 2);
        if (type == 0) {
            unsigned k;
            s.bits = 0; s.nbits = 0;
            if (s.at + 4 > n) return 0;
            k = in[s.at] | (unsigned)in[s.at + 1] << 8;
            s.at += 4;
            if (s.at + k > n || o + k > outn) return 0;
            memcpy(out + o, in + s.at, k);
            o += k; s.at += k;
            continue;
        }
        if (type == 3) return 0;
        memset(len, 0, sizeof len);
        if (type == 1) {
            int i;
            for (i = 0; i < 288; i++) len[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
            build(&lc, len, 288);
            memset(len, 5, 30);
            build(&dc, len, 30);
        } else {
            int nl = bits(&s, 5) + 257, nd = bits(&s, 5) + 1, nc = bits(&s, 4) + 4, i;
            unsigned char cl[19];
            memset(cl, 0, sizeof cl);
            for (i = 0; i < nc; i++) cl[ORD[i]] = (unsigned char)bits(&s, 3);
            build(&lc, cl, 19);
            for (i = 0; i < nl + nd && !s.bad; ) {
                int y = decode(&s, &lc), prev = 0, rep;
                if (y < 0) return 0;
                if (y < 16) { len[i++] = (unsigned char)y; continue; }
                if (y == 16) { if (!i) return 0; prev = len[i - 1]; rep = 3 + bits(&s, 2); }
                else rep = y == 17 ? 3 + bits(&s, 3) : 11 + bits(&s, 7);
                if (i + rep > nl + nd || i + rep > (int)sizeof len) return 0;
                while (rep--) len[i++] = (unsigned char)prev;
            }
            if (nl > 286 || nd > 30) return 0;
            build(&lc, len, nl);
            build(&dc, len + nl, nd);
        }
        for (;;) {
            int y = decode(&s, &lc), l, d;
            if (y < 0) return 0;
            if (y < 256) { if (o >= outn) return 0; out[o++] = (unsigned char)y; continue; }
            if (y == 256) break;
            y -= 257;
            if (y >= 29) return 0;
            l = LB[y] + bits(&s, LX[y]);
            y = decode(&s, &dc);
            if (y < 0 || y >= 30) return 0;
            d = DB[y] + bits(&s, DX[y]);
            if ((size_t)d > o || o + (size_t)l > outn) return 0;
            while (l--) { out[o] = out[o - (size_t)d]; o++; }
        }
    }
    return !s.bad && o == outn;
}

/* ------------------------------------------------------------------ */
/*  Scaling                                                            */
/* ------------------------------------------------------------------ */
/* one frame at dw x dh, 4 bytes a pixel: red, green, blue, how much is there.
 * Each pixel is the average of the area of the original it covers. */
static unsigned char *frame_at(const Art *a, int fi, int dw, int dh)
{
    const ArtFrame *f = &a->f[fi];
    size_t n = (size_t)f->w * (size_t)f->h;
    unsigned char *ix = malloc(n), *out = malloc((size_t)dw * (size_t)dh * 4);
    int x, y;
    if (!ix || !out || !inflate(f->z, f->size, ix, n)) { free(ix); free(out); return NULL; }
    for (y = 0; y < dh; y++) {
        int y0 = y * f->h * 16 / dh, y1 = (y + 1) * f->h * 16 / dh;         /* in sixteenths */
        for (x = 0; x < dw; x++) {
            int x0 = x * f->w * 16 / dw, x1 = (x + 1) * f->w * 16 / dw, i, j;
            unsigned long r = 0, g = 0, b = 0, on = 0, all = 0;
            unsigned char *o = out + ((size_t)y * (size_t)dw + (size_t)x) * 4;
            for (j = y0 / 16; j * 16 < y1 && j < f->h; j++) {
                int wy = (y1 < j * 16 + 16 ? y1 : j * 16 + 16) - (y0 > j * 16 ? y0 : j * 16);
                for (i = x0 / 16; i * 16 < x1 && i < f->w; i++) {
                    int wx = (x1 < i * 16 + 16 ? x1 : i * 16 + 16) - (x0 > i * 16 ? x0 : i * 16);
                    unsigned long w = (unsigned long)wx * (unsigned long)wy;
                    int c = ix[(size_t)j * (size_t)f->w + (size_t)i];
                    all += w;
                    if (!c) continue;
                    on += w;
                    r += w * a->pal[c * 3]; g += w * a->pal[c * 3 + 1]; b += w * a->pal[c * 3 + 2];
                }
            }
            if (on) { o[0] = (unsigned char)(r / on); o[1] = (unsigned char)(g / on); o[2] = (unsigned char)(b / on); }
            else o[0] = o[1] = o[2] = 0;
            o[3] = (unsigned char)(all ? on * 255 / all : 0);
        }
    }
    free(ix);
    return out;
}

/* ------------------------------------------------------------------ */
/*  HD                                                                 */
/* ------------------------------------------------------------------ */
/* SyncTERM reads PPM samples as BT.709: sRGB value -> the sample that
 * shows as it (BT.709's curve over sRGB's, in 17 steps, straight between) */
static unsigned char bt709(int v)
{
    static const unsigned char AT[18] = { 0, 5, 15, 29, 44, 60, 75, 91, 107, 123, 139, 155, 172, 188, 205, 221, 238, 255 };
    int k = v / 15, r = v % 15;
    return k >= 17 ? 255 : (unsigned char)(AT[k] + (AT[k + 1] - AT[k]) * r / 15);
}

static int px(int v) { return v >= 0 ? v * g_caps.cell_w / 8 : -(-v * g_caps.cell_w / 8); }
static int py(int v) { return v >= 0 ? v * g_caps.cell_h / 16 : -(-v * g_caps.cell_h / 16); }
static int fw(const ArtFrame *f) { int w = (f->w * g_caps.cell_w + 7) / 8; return w < 1 ? 1 : w; }
static int fh(const ArtFrame *f) { int h = (f->h * g_caps.cell_h + 15) / 16; return h < 1 ? 1 : h; }
static void file_name(int id, const char *ext, char *out, size_t n)
{
    snprintf(out, n, "rdq3-%s-%dx%d.%s", g_art[id].tag, g_caps.cell_w, g_caps.cell_h, ext);
}

/* the frames side by side in one PPM, with a PBM to cut them out */
static int make_and_store(int id)
{
    const Art *a = &g_art[id];
    char pname[64], mname[64];
    unsigned char *ppm, *pbm;
    int W = 0, H = 0, i, x, y, x0 = 0, ok, hp, hm, mask = id < PLACE_FOREST;
    size_t row, np, nm;
    for (i = 0; i < a->frames; i++) { W += fw(&a->f[i]); if (fh(&a->f[i]) > H) H = fh(&a->f[i]); }
    row = ((size_t)W + 7) / 8;
    np = 32 + (size_t)W * (size_t)H * 3; nm = 32 + row * (size_t)H;
    ppm = calloc(1, np); pbm = calloc(1, nm);
    if (!ppm || !pbm) { free(ppm); free(pbm); return 0; }
    hp = sprintf((char *)ppm, "P6\n%d %d\n255\n", W, H);
    hm = sprintf((char *)pbm, "P4\n%d %d\n", W, H);
    ok = 1;
    for (i = 0; i < a->frames && ok; i++) {
        int w = fw(&a->f[i]), h = fh(&a->f[i]);
        unsigned char *p = frame_at(a, i, w, h);
        if (!p) { ok = 0; break; }
        for (y = 0; y < h; y++)
            for (x = 0; x < w; x++) {
                const unsigned char *s = p + ((size_t)y * (size_t)w + (size_t)x) * 4;
                unsigned char *d = ppm + hp + ((size_t)y * (size_t)W + (size_t)(x0 + x)) * 3;
                if (s[3] < 128) continue;
                d[0] = bt709(s[0]); d[1] = bt709(s[1]); d[2] = bt709(s[2]);
                pbm[(size_t)hm + (size_t)y * row + (size_t)(x0 + x) / 8] |= (unsigned char)(0x80 >> ((x0 + x) & 7));
            }
        free(p);
        x0 += w;
    }
    file_name(id, "ppm", pname, sizeof pname);
    file_name(id, "pbm", mname, sizeof mname);
    if (ok) ok = caps_store(pname, ppm, (unsigned)((size_t)hp + (size_t)W * (size_t)H * 3)) && (!mask || caps_store(mname, pbm, (unsigned)((size_t)hm + row * (size_t)H)));
    free(ppm); free(pbm);
    return ok;
}

int art_send(int id)
{
    static unsigned char have[ART_COUNT];
    char a[64], b[64];
    if (id < 0 || id >= ART_COUNT) return 0;
    if (have[id]) return 1;
    file_name(id, "ppm", a, sizeof a);
    file_name(id, "pbm", b, sizeof b);
    have[id] = (caps_cached(a) == 1 && (id >= PLACE_FOREST || caps_cached(b) == 1)) || make_and_store(id);
    return have[id];
}

static char   g_apc[8192];
static size_t g_napc;
static void apc(const char *s)
{
    size_t n = strlen(s);
    if (g_napc + n + 1 > sizeof g_apc) { term_ctl(g_apc); g_napc = 0; }
    memcpy(g_apc + g_napc, s, n + 1);
    g_napc += n;
}

void art_background(int id)
{
    char f[64], b[128];
    file_name(id, "ppm", f, sizeof f);
    snprintf(b, sizeof b, "\x1b_SyncTERM:C;LoadPPM;B=0;%s\x1b\\", f);
    term_ctl(b);
}

void art_begin(void)
{
    g_napc = 0;
    apc("\x1b[?2026h\x1b_SyncTERM:P;Paste;SX=0;SY=0;DX=0;DY=0;B=0\x1b\\");
}

void art_draw(int id, int frame, int x, int y, int flip, int cut)
{
    const Art *a = &g_art[id];
    char f[64], m[64], b[320];
    int i, sx = 0, sy = 0, w, h, dx, dy, floor_y = py(SCENE_H), right = px(SCENE_W), skip = 0;
    if (id < 0 || id >= ART_COUNT || frame < 0 || frame >= a->frames) return;
    for (i = 0; i < frame; i++) sx += fw(&a->f[i]);
    w = fw(&a->f[frame]);
    h = fh(&a->f[frame]) - py(cut);
    dx = px(x) - px(flip ? a->f[frame].w - a->f[frame].ax : a->f[frame].ax);
    dy = py(y) - py(a->f[frame].ay) + py(cut);
    if (dy < 0) { sy = -dy; h += dy; dy = 0; }                          /* cut to the scene ourselves */
    if (dy + h > floor_y) h = floor_y - dy;
    if (dx < 0) { skip = -dx; w -= skip; dx = 0; }
    if (dx + w > right) { int over = dx + w - right; w -= over; if (flip) sx += over; }
    if (!flip) sx += skip;
    if (w <= 0 || h <= 0) return;
    file_name(id, "ppm", f, sizeof f);
    file_name(id, "pbm", m, sizeof m);
    snprintf(b, sizeof b, "\x1b_SyncTERM:C;DrawPPM;SX=%d;SY=%d;SW=%d;SH=%d;DX=%d;DY=%d%s;MX=%d;MY=%d;MFILE=%s;%s\x1b\\",
             sx, sy, w, h, dx, dy, flip ? ";FX" : "", sx, sy, m, f);
    apc(b);
}

void art_end(void)
{
    apc("\x1b[?2026l");
    term_ctl(g_apc);
    g_napc = 0;
}

/* ------------------------------------------------------------------ */
/*  Half blocks                                                        */
/* ------------------------------------------------------------------ */
#define SW 80
#define SH 28
static unsigned char g_small[SH][SW][3], g_place_px[SH][SW][3];

/* small frames, kept for the session: the same few are drawn over and over */
static const unsigned char *small(int id, int frame)
{
    static unsigned char *kept[ART_COUNT][4];
    const ArtFrame *f = &g_art[id].f[frame];
    if (!kept[id][frame]) kept[id][frame] = frame_at(&g_art[id], frame, (f->w + 7) / 8, (f->h + 7) / 8);
    return kept[id][frame];
}

void art_small_begin(int place)
{
    static int cur = -1;
    if (place != cur) {
        const unsigned char *p = small(place, 0);
        int x, y;
        for (y = 0; y < SH; y++) for (x = 0; x < SW; x++) {
            if (p) memcpy(g_place_px[y][x], p + (y * SW + x) * 4, 3);
            else memset(g_place_px[y][x], 0, 3);
        }
        cur = place;
    }
    memcpy(g_small, g_place_px, sizeof g_small);
}

void art_small_draw(int id, int frame, int x, int y, int flip, int cut)
{
    const Art *a = &g_art[id];
    const unsigned char *p;
    int w, h, i, j, dx, dy, k;
    if (id < 0 || id >= ART_COUNT || frame < 0 || frame >= a->frames || !(p = small(id, frame))) return;
    w = (a->f[frame].w + 7) / 8; h = (a->f[frame].h + 7) / 8 - cut / 8;
    dx = (x - (flip ? a->f[frame].w - a->f[frame].ax : a->f[frame].ax) + 804) / 8 - 100;
    dy = (y - a->f[frame].ay + cut + 804) / 8 - 100;
    for (j = 0; j < h; j++) for (i = 0; i < w; i++) {
        const unsigned char *s = p + (j * w + (flip ? w - 1 - i : i)) * 4;
        int X = dx + i, Y = dy + j;
        if (X < 0 || Y < 0 || X >= SW || Y >= SH || s[3] < 24) continue;
        for (k = 0; k < 3; k++) g_small[Y][X][k] = (unsigned char)((s[k] * s[3] + g_small[Y][X][k] * (255 - s[3])) / 255);
    }
}

static void to_cells(const unsigned char *px3, int rows, int row)
{
    /* 256 colors have few dark ones: a slight checker of light and dark
     * mixes the shades between, and stronger hues keep it from going gray */
    static const signed char MIX[2][2] = { { -9, 4 }, { 8, -4 } };
    int x, y, k, i, dither = !term_24bit();
    for (y = 0; y + 1 < rows; y += 2) for (x = 0; x < SW; x++) {
        Color c[2];
        for (k = 0; k < 2; k++) {
            const unsigned char *p = px3 + ((y + k) * SW + x) * 3;
            int v[3], lum = (p[0] * 3 + p[1] * 6 + p[2]) / 10;
            for (i = 0; i < 3; i++) {
                v[i] = p[i];
                if (dither) v[i] = lum + (v[i] - lum) * 8 / 5 + v[i] / 6 + 4 + MIX[k][x & 1];
                v[i] = v[i] < 0 ? 0 : v[i] > 255 ? 255 : v[i];
            }
            c[k] = TC(v[0], v[1], v[2]);
        }
        scr_putc2(x + 1, row + y / 2, 0xDF, c[0], c[1]);
    }
}

void art_small_end(int row) { to_cells(&g_small[0][0][0], SH, row); }

void art_small_picture(int id)
{
    unsigned char *p, *q;
    int h, i;
    if (id < ART_PICTURE || id >= ART_COUNT) return;
    h = g_art[id].f[0].h / 8;
    if (h < 2 || h > 50) return;
    p = frame_at(&g_art[id], 0, SW, h);
    q = malloc((size_t)h * SW * 3);
    if (p && q) {
        for (i = 0; i < SW * h; i++) memcpy(q + i * 3, p + i * 4, 3);
        to_cells(q, h, 1);
    }
    free(p); free(q);
}
