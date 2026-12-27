/* RDQ3 -- battles on screen.  See scene.h. */
#include "../include/rdq3.h"
#include "scene.h"
#include "art.h"
#include "term.h"
#include "caps.h"
#include "snd.h"

#define GROUND 206
#define HERO_X 165
#define FOE_X  455
#define TILT_L (-80)                     /* where the riders wait */
#define TILT_R 90
#define LOG_ROW 17
#define LOG_N 5
#define LOG_W 78

typedef struct { int dx, dy, pose, show, sink; } Actor;
typedef struct { int id, frame, x, y, flip; } Fx;
static int   s_on, s_tilt, s_hd, s_place, s_flip, s_foe_art, s_hero_art, s_big;
static Actor s_hero, s_foe;
static Fx    s_fx[4];
static int   s_nfx;
static char  s_name[2][24];
static unsigned s_hp[4], s_shown[4];
static uint64_t s_breath_at;
static int   s_breath;

typedef struct { unsigned char ch, col; } LogCell;
static LogCell s_log[LOG_N][LOG_W + 1], s_line[LOG_W + 1];
static int s_len, s_col, s_wide[LOG_N];

int scene_on(void) { return s_on; }

/* ------------------------------------------------------------------ */
/*  The picture                                                        */
/* ------------------------------------------------------------------ */
static void draw(void)
{
    int i, fw = g_art[s_foe_art].f[0].w, shade = fw < 130 ? 0 : fw < 210 ? 1 : 2;
    if (s_hd) art_begin(); else art_small_begin(s_place);
#define DRAW(id, fr, x, y, fl, cut) do { if (s_hd) art_draw(id, fr, x, y, fl, cut); else art_small_draw(id, fr, x, y, fl, cut); } while (0)
    if (s_foe.show && !s_foe.sink) DRAW(FX_SHADE, shade, FOE_X + s_foe.dx, GROUND + 3, 0, 0);
    if (s_hero.show && !s_hero.sink) DRAW(FX_SHADE, 0, HERO_X + s_hero.dx, GROUND + 3, 0, 0);
    if (s_foe.show) DRAW(s_foe_art, s_foe.pose, FOE_X + s_foe.dx, GROUND + s_foe.dy, s_flip, s_foe.sink);
    if (s_hero.show) DRAW(s_hero_art, s_hero.pose, HERO_X + s_hero.dx, GROUND + s_hero.dy, 0, s_hero.sink);
    for (i = 0; i < s_nfx; i++) DRAW(s_fx[i].id, s_fx[i].frame, s_fx[i].x, s_fx[i].y, s_fx[i].flip, 0);
#undef DRAW
    if (s_hd) art_end();
    else { art_small_end(1); scr_flush(); }
}

static void fx(int id, int frame, int x, int y, int flip)
{
    if (s_nfx < 4 && frame < g_art[id].frames) { Fx *f = &s_fx[s_nfx++]; f->id = id; f->frame = frame; f->x = x; f->y = y; f->flip = flip; }
}

static void show(int ms)
{
    draw();
    s_nfx = 0;
    snd_poll();
    term_sleep(ms);
}

static void rest(void)
{
    s_hero.dx = s_hero.dy = s_hero.pose = s_foe.dx = s_foe.dy = s_foe.pose = 0;
    s_nfx = 0;
}

/* ------------------------------------------------------------------ */
/*  Names, bars, words                                                 */
/* ------------------------------------------------------------------ */
static Color mix(Color a, Color b, int t, int n)
{
    int x[3], y[3];
    term_rgb_of(a, x); term_rgb_of(b, y);
    if (n < 1) n = 1;
    return TC(x[0] + (y[0] - x[0]) * t / n, x[1] + (y[1] - x[1]) * t / n, x[2] + (y[2] - x[2]) * t / n);
}

static void bars(void)
{
    int side, i;
    for (side = 0; side < 2; side++) {
        unsigned cur = s_shown[side * 2], max = s_hp[side * 2 + 1];
        int x = side ? 43 : 2, w = 24, fill = max ? (int)((uint64_t)cur * (unsigned)w * 2 / max) : 0;
        int low = max && cur < max / 4;
        Color a = side ? TC(120, 16, 16) : low ? TC(150, 60, 10) : TC(16, 104, 40), b = side ? TC(255, 96, 60) : low ? TC(255, 200, 60) : TC(120, 240, 110);
        char num[32];
        if (cur && !fill) fill = 1;
        scr_fill(x, 15, 37, 1, ' ', 7);
        scr_put(x, 15, s_name[side], side ? ATTR(LRED, BLACK) : ATTR(WHITE, BLACK));
        for (i = 0; i < w; i++) {
            Color on = mix(a, b, i, w - 1), off = TC(34, 30, 38);
            if (fill >= i * 2 + 2) scr_putc2(x + i, 16, 0xDB, on, BLACK);
            else if (fill == i * 2 + 1) scr_putc2(x + i, 16, 0xDD, on, off);
            else scr_putc2(x + i, 16, ' ', on, off);
        }
        if (s_tilt) snprintf(num, sizeof num, " %u point%s", cur, cur == 1 ? "" : "s");
        else snprintf(num, sizeof num, " %u/%u", cur, max);
        scr_fill(x + w, 16, 13, 1, ' ', 7);
        scr_put(x + w, 16, num, ATTR(WHITE, BLACK));
    }
}

static void words(void)
{
    int r, i;
    for (r = 0; r < LOG_N; r++) {
        const LogCell *l = s_log[r];
        for (i = 0; i < LOG_W; i++) scr_putc(2 + i, LOG_ROW + r, i < s_wide[r] ? l[i].ch : ' ', i < s_wide[r] ? l[i].col : 7);
    }
}

static void commit(int n)
{
    memmove(s_log[0], s_log[1], sizeof s_log[0] * (LOG_N - 1));
    memmove(&s_wide[0], &s_wide[1], sizeof s_wide[0] * (LOG_N - 1));
    memcpy(s_log[LOG_N - 1], s_line, sizeof s_line);
    s_wide[LOG_N - 1] = n;
}

void scene_say(const char *s)
{
    if (!s_on) return;
    for (; *s; s++) {
        if (s[0] == '|' && isdigit((unsigned char)s[1]) && isdigit((unsigned char)s[2])) {
            int c = (s[1] - '0') * 10 + (s[2] - '0');
            if (c < 16) s_col = c;
            s += 2;
            continue;
        }
        if (*s == '\r') continue;
        if (*s == '\n') {
            if (s_len) commit(s_len);                       /* blank lines are for text screens */
            s_len = 0;
            continue;
        }
        if (s_len == LOG_W) {                               /* wrap at the last space */
            int cut = s_len, i;
            while (cut > 0 && s_line[cut - 1].ch != ' ') cut--;
            if (cut < LOG_W / 2) cut = s_len;
            commit(cut);
            for (i = cut; i < s_len; i++) s_line[i - cut] = s_line[i];
            s_len -= cut;
            if (*s == ' ' && !s_len) continue;
        }
        s_line[s_len].ch = (unsigned char)*s;
        s_line[s_len].col = (unsigned char)(s_col ? s_col : 8);
        s_len++;
    }
    words();
    scr_flush();
}

void scene_choices(const char *s)
{
    int x = 2, col = 7;
    if (!s_on) return;
    scr_fill(1, 22, 80, 1, ' ', 7);
    for (; *s; s++) {
        if (s[0] == '|' && isdigit((unsigned char)s[1]) && isdigit((unsigned char)s[2])) { col = (s[1] - '0') * 10 + (s[2] - '0'); s += 2; continue; }
        if (x < 80) scr_putc(x++, 22, (unsigned char)*s, (uint8_t)(col & 15));
    }
    scr_flush();
}

void scene_hp(unsigned you, unsigned you_max, unsigned foe, unsigned foe_max)
{
    int step, moved = 0;
    unsigned from[2] = { s_shown[0], s_shown[2] }, to[2] = { you, foe };
    if (!s_on) return;
    s_hp[0] = you; s_hp[1] = you_max; s_hp[2] = foe; s_hp[3] = foe_max;
    if (from[0] != you || from[1] != foe) moved = 1;
    for (step = moved ? 1 : 5; step <= 5; step++) {         /* the bars run down, not jump */
        int i;
        for (i = 0; i < 2; i++) s_shown[i * 2] = (unsigned)((int64_t)from[i] + ((int64_t)to[i] - (int64_t)from[i]) * step / 5);
        bars();
        scr_flush();
        if (step < 5) term_sleep(35);
    }
}

/* what it sounds like: by its name, else a person's shout */
static int voice(void)
{
    static const struct { const char *in; int sfx; } V[] = {
        { "Dragon", SFX_ROAR }, { "Wyrm", SFX_ROAR }, { "Wyvern", SFX_ROAR }, { "Hydra", SFX_ROAR }, { "Drake", SFX_ROAR }, { "Chimera", SFX_ROAR }, { "Manticore", SFX_ROAR },
        { "Bone", SFX_BONES }, { "Skelet", SFX_BONES }, { "Lich", SFX_GHOST }, { "Wraith", SFX_GHOST }, { "Shade", SFX_GHOST }, { "Ghast", SFX_GHOST }, { "Necromancer", SFX_GHOST }, { "Spect", SFX_GHOST }, { "Walker", SFX_GHOST }, { "Wisp", SFX_GHOST },
        { "Golem", SFX_STONE }, { "Treant", SFX_STONE }, { "Gargoyle", SFX_STONE }, { "Titan", SFX_STONE },
        { "Ooze", SFX_SLIME }, { "Slime", SFX_SLIME }, { "Jelly", SFX_SLIME }, { "Toad", SFX_SLIME }, { "Eater", SFX_SLIME },
        { "Crow", SFX_CAW }, { "Harpy", SFX_CAW }, { "Gryphon", SFX_CAW }, { "Bat", SFX_CAW },
        { "Spider", SFX_HISS }, { "Crawler", SFX_HISS }, { "Lizard", SFX_HISS }, { "Serpent", SFX_HISS }, { "Snake", SFX_HISS }, { "Rat", SFX_HISS }, { "Kobold", SFX_HISS }, { "Basilisk", SFX_HISS }, { "Vampire", SFX_HISS },
        { "Ogre", SFX_OGRE }, { "Troll", SFX_OGRE }, { "Giant", SFX_OGRE }, { "Minotaur", SFX_OGRE }, { "Demon", SFX_OGRE }, { "Orc", SFX_OGRE }, { "Goblin", SFX_OGRE }, { "goblin", SFX_OGRE }, { "Ghoul", SFX_OGRE }, { "Fiend", SFX_OGRE },
        { "Wolf", SFX_GROWL }, { "Boar", SFX_GROWL }, { "Bear", SFX_GROWL }, { "Goat", SFX_GROWL }, { "Hound", SFX_GROWL }, { "Stalker", SFX_GROWL }, { "stalker", SFX_GROWL }, { "Nightmare", SFX_GROWL }, { "Cat", SFX_GROWL }, { "Beast", SFX_GROWL },
    };
    size_t i;
    if (!s_flip) for (i = 0; i < sizeof V / sizeof V[0]; i++) if (strstr(g_art[s_foe_art].name, V[i].in)) return V[i].sfx;
    return s_big ? SFX_ROAR : SFX_SHOUT;
}

/* ------------------------------------------------------------------ */
/*  On and off                                                         */
/* ------------------------------------------------------------------ */
int scene_start(const char *foe, int foe_art, int place, int flip)
{
    int ids[6], n = 0, i;
    if ((g_me.options & OPT_PLAIN) || !g_door.ansi || !term_256() || foe_art < 0 || place < PLACE_FOREST) return 0;
    s_hd = caps_hd_on();
    s_hero_art = ART_HERO + (int)(g_me.cls % CLS_COUNT) * 2 + ((g_me.flags & PF_FEMALE) ? 1 : 0);
    s_foe_art = foe_art; s_place = place; s_flip = flip;
    s_big = g_art[foe_art].f[0].w > 230;
    s_on = 1;
    s_tilt = foe_art == ART_RIDER_BLUE;
    if (s_tilt) s_hero_art = ART_RIDER_RED;
    term_init();
    memset(s_wide, 0, sizeof s_wide);
    s_len = 0; s_col = 7;
    memset(&s_hero, 0, sizeof s_hero); memset(&s_foe, 0, sizeof s_foe);
    s_hero.show = s_foe.show = 1;
    s_nfx = 0;
    if (s_hd) {
        /* the pictures this battle needs; SyncTERM keeps them for next time */
        scr_center(7, "The mist parts...", ATTR(DGRAY, BLACK));
        scr_flush();
        ids[n++] = s_place; ids[n++] = s_hero_art; ids[n++] = s_foe_art; ids[n++] = FX_SHADE;
        for (i = 0; i < n; i++) if (!art_send(ids[i])) { caps_hd_fail(); s_hd = 0; break; }
        scr_fill(1, 7, 80, 1, ' ', 7);
        scr_flush();
        if (s_hd) art_background(s_place);
    }
    strip_pipes(g_me.name, s_name[0], sizeof s_name[0]);
    {
        char v[64];
        const char *n = v;
        strip_pipes(foe, v, sizeof v);
        if (!strncmp(v, "A ", 2)) n = v + 2;
        snprintf(s_name[1], sizeof s_name[1], "%.23s", n);
        if (strlen(n) >= sizeof s_name[1] && strchr(s_name[1], ',')) *strchr(s_name[1], ',') = 0;    /* "Morgaine" */
    }
    if (s_tilt) { snd_need(SFX_HOOF); snd_need(SFX_LANCE); snd_need(SFX_BLOCK); snd_need(SFX_CHEER); }
    else { snd_need(voice()); snd_need(SFX_SWING); snd_need(SFX_HIT); snd_need(SFX_HURT); snd_need(SFX_CRIT); snd_need(SFX_BLOCK); snd_need(SFX_FALL); }
    s_shown[0] = s_shown[2] = 0;
    s_breath_at = term_now();
    if (s_tilt) { s_hero.dx = TILT_L; s_foe.dx = TILT_R; show(0); return 1; }
    snd_sfx(voice());
    for (i = 4; i >= 0; i--) { s_foe.dx = i * i * 14; s_hero.dx = -i * i * 8; show(45); }   /* they walk on */
    return 1;
}

void scene_end(void)
{
    if (!s_on) return;
    s_on = 0;
    term_shutdown();
}

void scene_idle(void)
{
    if (!s_on || !s_hd || term_now() - s_breath_at < 420) return;    /* half blocks are too big a step */
    s_breath_at = term_now();
    s_breath = (s_breath + 1) % 4;
    {
        Actor h = s_hero, f = s_foe;
        /* breathing: down a pixel or two behind the feet's own row */
        if (s_hero.show && !s_hero.sink) s_hero.dy = (s_breath == 1 || s_breath == 2) ? 1 : 0;
        if (s_foe.show && !s_foe.sink) s_foe.dy = (s_breath >= 2) ? 1 + s_big : 0;
        draw();
        s_hero = h; s_foe = f;
    }
}

/* ------------------------------------------------------------------ */
/*  Blows                                                              */
/* ------------------------------------------------------------------ */
static void need(int id) { if (s_hd && !art_send(id)) { caps_hd_fail(); s_hd = 0; } }

static int middle(int art) { int h = g_art[art].f[0].ay; return GROUND - (h > 190 ? 105 : h * 55 / 100); }

static void foe_flinch(int hard)
{
    int i;
    for (i = 0; i < (hard ? 4 : 3); i++) { s_foe.dx = (i & 1) ? -4 : 10 + hard * 6; s_foe.show = i != 1; show(48); }
    s_foe.show = 1; s_foe.dx = 0;
}
static void hero_flinch(int hard)
{
    int i;
    for (i = 0; i < (hard ? 5 : 3); i++) { s_hero.dx = (i & 1) ? 5 : -10 - hard * 6; s_hero.show = i != 1; show(48); }
    s_hero.show = 1; s_hero.dx = 0;
}
static void falls(Actor *a, int art)
{
    int h = g_art[art].f[0].ay, i;
    snd_sfx(SFX_FALL);
    for (i = 1; i <= 7; i++) { a->sink = h * i / 7 + 8; a->show = i < 7; show(55); }
}

void scene_hero(int act, int crit, int killed)
{
    int fy, i, gap = g_art[s_foe_art].f[0].w / 5;
    if (!s_on) return;
    rest();
    fy = middle(s_foe_art);
    if (act == ACT_HEAL) {
        need(FX_HEAL);
        snd_sfx(SFX_HEAL);
        for (i = 0; i < 6; i++) { fx(FX_HEAL, i % 3, HERO_X, GROUND - 95, 0); show(80); }
        rest(); show(0);
        return;
    }
    if (act == ACT_BOMB) {
        need(FX_FIRE); need(FX_BOOM);
        snd_sfx(SFX_SWING);
        s_hero.pose = 1; show(70);
        for (i = 0; i <= 5; i++) { fx(FX_FIRE, i & 1, HERO_X + 60 + (FOE_X - HERO_X - 70) * i / 5, 100 - 60 * i * (5 - i) / 6 + (fy - 100) * i / 5, 0); show(45); }
        snd_sfx(SFX_BOMB);
        for (i = 0; i < 4; i++) { s_foe.dx = (i & 1) ? 8 : -4; fx(FX_BOOM, i, FOE_X, fy, 0); show(75); }
    } else if (act == ACT_NOVA || (act == ACT_BLADE && g_me.cls == CLS_MAGE)) {
        int nova = act == ACT_NOVA;
        need(FX_BOLT);
        if (nova) need(FX_NOVA);
        snd_sfx(SFX_MAGIC);
        s_hero.pose = 1;
        if (nova) for (i = 0; i < 3; i++) { fx(FX_NOVA, i, HERO_X + 10, 110, 0); show(70); }
        for (i = 0; i <= 4; i++) { fx(FX_BOLT, i & 1, HERO_X + 90 + (FOE_X - HERO_X - 100) * i / 4, 100 + (fy - 100) * i / 4, 0); show(42); }
        if (nova) for (i = 0; i < 4; i++) { fx(FX_NOVA, i, FOE_X, fy, 0); show(65); }
        else { need(FX_SPARK); fx(FX_SPARK, crit ? 1 : 0, FOE_X - 20, fy, 0); show(70); }
        snd_sfx(nova || crit ? SFX_BOMB : SFX_ZAP);
    } else {
        int f = act == ACT_WARCRY ? FX_BOOM : act == ACT_STAB ? FX_SHADOW : FX_SLASH;
        need(FX_SLASH); need(FX_SPARK); need(f);
        if (act == ACT_WARCRY) { snd_sfx(SFX_SHOUT); for (i = 0; i < 4; i++) { s_hero.dx = (i & 1) ? 3 : -3; show(50); } }
        if (act == ACT_STAB) { snd_sfx(SFX_DODGE); for (i = 0; i < 4; i++) { s_hero.show = i & 1; show(45); } s_hero.show = 0; show(110); s_hero.show = 1; }
        else for (i = 1; i <= 3; i++) { s_hero.dx = (FOE_X - HERO_X - 120 - gap) * i / 3; show(38); }
        s_hero.dx = FOE_X - HERO_X - 120 - gap;
        s_hero.pose = 1;
        snd_sfx(SFX_SWING);
        for (i = 0; i < 3; i++) { fx(act == ACT_STAB ? FX_SHADOW : FX_SLASH, i, FOE_X - 34, fy, 0); show(46); }
        snd_sfx(crit || act != ACT_BLADE ? SFX_CRIT : SFX_HIT);
        for (i = 0; i < (act == ACT_WARCRY ? 3 : 1 + crit); i++) { if (act == ACT_WARCRY) fx(FX_BOOM, i, FOE_X, fy, 0); else fx(FX_SPARK, i, FOE_X - 18, fy, 0); show(65); }
    }
    if (killed) { rest(); s_foe.show = 1; falls(&s_foe, s_foe_art); snd_jingle(1); }
    else foe_flinch(crit || act != ACT_BLADE);
    rest(); show(0);
}

void scene_foe_falls(void)
{
    if (!s_on) return;
    rest();
    falls(&s_foe, s_foe_art);
    snd_jingle(1);
    rest(); show(0);
}

void scene_arrow(void)
{
    int i, fy;
    if (!s_on) return;
    fy = middle(s_foe_art);
    need(FX_ARROW);
    snd_sfx(SFX_BOW);
    for (i = 0; i < 5; i++) { fx(FX_ARROW, 0, 20 + (FOE_X - 40) * i / 4, fy - 10, 0); show(36); }
    snd_sfx(SFX_ARROW);
    foe_flinch(0);
    rest(); show(0);
}

void scene_foe(int style, int result, int breath, int killed)
{
    int i, hy = 118, w = g_art[s_foe_art].f[0].w, mouth = FOE_X - w / 3;
    if (!s_on) return;
    rest();
    if (breath) style = HIT_FIRE;
    if (style == HIT_FIRE || style == HIT_FROST) {
        int id = style == HIT_FIRE ? FX_BREATH : FX_FROST;
        need(id);
        s_foe.pose = 1;
        s_foe.dx = 10; show(90);
        snd_sfx(SFX_FIRE);
        for (i = 0; i < (breath ? 8 : 5); i++) {
            int fr = i < 2 ? i : 2;
            s_foe.dx = (i & 1) ? -3 : 0;
            if (i > 1 && result == GOT_HIT) { s_hero.dx = (i & 1) ? -8 : -2; }
            fx(id, fr, mouth - 130, s_big ? 96 : 112, 1);
            show(70);
        }
    } else if (style == HIT_BOW || style == HIT_MAGIC) {
        int id = style == HIT_BOW ? FX_ARROW : FX_BOLT;
        need(id);
        s_foe.pose = 1; show(80);
        snd_sfx(style == HIT_BOW ? SFX_BOW : SFX_MAGIC);
        for (i = 0; i <= 4; i++) { fx(id, style == HIT_BOW ? 0 : i & 1, FOE_X - 80 - (FOE_X - 80 - HERO_X) * i / 4, 92 + (hy - 92) * i / 4, 1); show(40); }
    } else {
        int id = style == HIT_CLAW ? FX_CLAW : FX_SLASH, reach = FOE_X - HERO_X - 70 - w / 3;
        if (reach < 40) reach = 40;
        need(id);
        s_foe.dx = 12; show(70);
        for (i = 1; i <= 3; i++) { s_foe.dx = -reach * i / 3; s_foe.pose = i > 1; show(38); }
        snd_sfx(SFX_SWING);
        if (result == GOT_DODGE) s_hero.dx = -40;
        for (i = 0; i < 3; i++) { fx(id, i, HERO_X + 12, hy, 1); show(48); }
        for (i = 2; i >= 0; i--) { s_foe.dx = -reach * i / 3; s_foe.pose = 0; if (i) show(32); }
    }
    if (result == GOT_DODGE) {
        snd_sfx(SFX_DODGE);
        s_foe.pose = 0; s_hero.dx = -34; show(90); s_hero.dx = -16; show(60);
    } else if (result == GOT_BLOCK) {
        need(FX_SPARK);
        snd_sfx(SFX_BLOCK);
        s_foe.pose = 0; fx(FX_SPARK, 0, HERO_X + 38, hy, 0); show(90);
    } else {
        if (style == HIT_BLADE || style == HIT_CLAW) snd_sfx(SFX_HIT);
        else if (style == HIT_BOW) snd_sfx(SFX_ARROW);
        else if (style == HIT_MAGIC) snd_sfx(SFX_ZAP);
        snd_sfx(SFX_HURT);
        s_foe.pose = 0;
        if (killed) { rest(); falls(&s_hero, s_hero_art); snd_jingle(0); }
        else hero_flinch(breath);
    }
    rest(); show(0);
}

void scene_escape(int ok)
{
    int i;
    if (!s_on) return;
    rest();
    snd_sfx(SFX_DODGE);
    if (ok) { for (i = 1; i <= 5; i++) { s_hero.dx = -i * i * 11; show(45); } s_hero.show = 0; rest(); show(0); }
    else { for (i = 1; i <= 3; i++) { s_hero.dx = -i * 14; show(45); } rest(); show(0); }
}

/* ------------------------------------------------------------------ */
/*  The lists                                                          */
/* ------------------------------------------------------------------ */
int scene_tilt(const char *knight) { return scene_start(knight, ART_RIDER_BLUE, PLACE_TILT, 1); }

static void gallop(int i) { s_hero.dy = (i & 1) ? -5 : 0; s_foe.dy = (i & 1) ? 0 : -5; if (i % 2 == 0) snd_sfx(SFX_HOOF); }

void scene_tilt_pass(int you_hit, int they_hit, int you_fall, int they_fall)
{
    static const int AT[3] = { 62, 104, 142 };        /* high, middle, low */
    const int meet_l = 62, meet_r = -62;              /* where the lances arrive */
    int i;
    if (!s_on) return;
    s_nfx = 0;
    s_hero.show = s_foe.show = 1;
    s_hero.sink = s_foe.sink = 0;
    for (i = 0; i <= 9; i++) {
        s_hero.pose = s_foe.pose = i > 3;
        s_hero.dx = TILT_L + (meet_l - TILT_L) * i * (i + 5) / (9 * 14);
        s_foe.dx = TILT_R + (meet_r - TILT_R) * i * (i + 5) / (9 * 14);
        gallop(i);
        show(i < 5 ? 75 : 55);
    }
    need(FX_SPARK); need(FX_BOOM);
    snd_sfx(you_hit >= 0 || they_hit >= 0 ? SFX_LANCE : SFX_BLOCK);
    if (you_hit < 0 || they_hit < 0) snd_sfx(SFX_BLOCK);
    for (i = 0; i < 3; i++) {
        fx(you_hit < 0 ? FX_SPARK : FX_BOOM, i, FOE_X + s_foe.dx - (you_hit < 0 ? 40 : 8), you_hit < 0 ? 100 : AT[you_hit], 0);
        fx(they_hit < 0 ? FX_SPARK : FX_BOOM, i, HERO_X + s_hero.dx + (they_hit < 0 ? 40 : 8), they_hit < 0 ? 100 : AT[they_hit], 0);
        show(75);
    }
    if (they_fall || you_fall) {
        Actor *a = they_fall ? &s_foe : &s_hero, *b = they_fall ? &s_hero : &s_foe;
        falls(a, they_fall ? s_foe_art : s_hero_art);
        for (i = 0; i < 6; i++) { b->pose = 0; b->dx += they_fall ? 45 : -45; gallop(i); a->dy = 0; show(60); }
        a->dy = b->dy = 0;
        if (they_fall) snd_sfx(SFX_CHEER);
        return;
    }
    for (i = 0; i < 8; i++) { s_hero.pose = s_foe.pose = 0; s_hero.dx += 50; s_foe.dx -= 50; gallop(i); show(55); }
    if (you_hit == 0) snd_sfx(SFX_CHEER);
    s_hero.dy = s_foe.dy = 0;                         /* and round again to their own ends */
    for (i = 4; i >= 0; i--) { s_hero.dx = TILT_L - i * i * 12; s_foe.dx = TILT_R + i * i * 12; show(50); }
}

/* ------------------------------------------------------------------ */
/*  Pictures of the realm                                              */
/* ------------------------------------------------------------------ */
int scene_picture(const char *name, const char *caption)
{
    int id = art_picture(name), hd = caps_hd_on(), x;
    char t[80];
    if (id < 0 || (g_me.options & OPT_PLAIN) || !g_door.ansi || !term_256()) return 0;
    strip_pipes(caption ? caption : "", t, sizeof t);
    term_init();
    if (hd) {
        scr_center(11, "Bringing in the picture...", ATTR(DGRAY, BLACK));
        scr_flush();
        if (!art_send(id)) { caps_hd_fail(); hd = 0; }
        scr_fill(1, 11, 80, 1, ' ', 7);
        scr_flush();
        if (hd) { art_background(id); art_begin(); art_end(); }
    }
    if (!hd) art_small_picture(id);
    x = (80 - (int)strlen(t) - 15) / 2;
    scr_put(x, 23, t, ATTR(YELLOW, BLACK));
    scr_put(x + (int)strlen(t) + 2, 23, "[press a key]", ATTR(DGRAY, BLACK));
    scr_flush();
    anykey();
    term_shutdown();
    return 1;
}
