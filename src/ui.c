/* RDQ3 -- terminal output and input.  Every byte the door sends goes
 * through say()/say_raw() here, which:
 *   - turn |NN pipe codes into ANSI color (or drop them for callers
 *     without ANSI),
 *   - turn a bare "\n" into "\r\n" (OpenDoors sends bytes untouched, and a
 *     real telnet terminal would otherwise "staircase"),
 *   - and use classic 1;3x bright colors, which every BBS terminal knows.
 */
#include "../include/rdq3.h"
#include "../include/embedded_art.h"
#include "OpenDoor.h"
#include "term.h"
#include "caps.h"
#include "snd.h"
#include "scene.h"

static char g_last = 0;

void sleep_ms(int ms)
{
    /* OpenDoors' own sleep keeps its kernel running, so output queued
     * before the pause actually reaches the caller (a plain nanosleep()
     * here left the text after the pause stuck in OpenDoors' buffer) */
    snd_poll();
    od_sleep((tODMilliSec)ms);
}

void ui_init(void)
{
    /* color unless the sysop turned it off, or the drop file says the
     * caller has no ANSI (a local session always has it) */
    g_door.ansi = cfg_int("ansi_enabled", 1) && (g_door.local || od_control.user_ansi);
    od_control.od_no_ra_codes = TRUE;
}

/* A caller's terminal is asked what it can do (caps.c): one short question,
 * and nothing more to a terminal that doesn't answer. */
static int g_started = 0;
void ui_start(void)
{
    if (!g_door.ansi || g_door.local) return;
    caps_detect();
    caps_start();
    snd_start();
    caps_set_color(COLOR_AUTO);
    g_started = 1;
}

void ui_settings(void)
{
    g_snd.sound = !(g_me.options & OPT_NO_SOUND);
    g_snd.music = !(g_me.options & OPT_NO_MUSIC);
    if (!g_started) return;
    if (g_me.display >= NCOLOR_PREFS) g_me.display = COLOR_AUTO;
    caps_set_color((int)g_me.display);
    snd_apply();
}

void ui_stop(void)
{
    if (!g_started) return;
    g_started = 0;
    scene_end();
    snd_stop();
    caps_stop();
}

/* All output goes through od_disp_emu(): the caller gets the bytes exactly
 * as written (od_no_ra_codes, set in ui_init), and OpenDoors interprets the
 * ANSI for the sysop's local window too -- od_disp_str() showed the escape
 * codes there as raw text. */
static void out(const char *s)
{
#ifdef _WIN32
    /* not od_disp_emu() for a caller: it also draws all of it in the window on
     * the BBS computer, letter by letter, and the caller waits for that */
    if (od_control.baud) od_disp(s, (INT)strlen(s), FALSE);
    else
#endif
    od_disp_emu(s, TRUE);
}

/* sends s with \n -> \r\n, in as few writes as possible */
static void emit(const char *s, size_t n)
{
    char buf[2048];
    size_t bi = 0, i;
    for (i = 0; i < n; i++) {
        char c = s[i];
        if (bi + 3 >= sizeof buf) { buf[bi] = 0; out(buf); bi = 0; }
        if (c == '\n' && g_last != '\r') buf[bi++] = '\r';
        buf[bi++] = c;
        g_last = c;
    }
    if (bi) { buf[bi] = 0; out(buf); }
}

void say_raw(const char *s)
{
    if (s && !scene_on()) emit(s, strlen(s));
}

static const char FG[8] = { '0', '4', '2', '6', '1', '5', '3', '7' };   /* pipe order -> ANSI digit */

/* expands pipe codes in s */
static void render(const char *s)
{
    char out[4096];
    size_t o = 0, i, n = strlen(s);
    for (i = 0; i < n; ) {
        if (s[i] == '|' && i + 2 < n + 1 && isdigit((unsigned char)s[i + 1]) && isdigit((unsigned char)s[i + 2])) {
            int code = (s[i + 1] - '0') * 10 + (s[i + 2] - '0');
            i += 3;
            if (!g_door.ansi || code > 23) continue;
            if (o + 12 >= sizeof out) { emit(out, o); o = 0; }
            if (code < 8) o += (size_t)snprintf(out + o, sizeof out - o, "\x1b[0;3%cm", FG[code]);
            else if (code < 16) o += (size_t)snprintf(out + o, sizeof out - o, "\x1b[1;3%cm", FG[code - 8]);
            else o += (size_t)snprintf(out + o, sizeof out - o, "\x1b[4%cm", FG[code - 16]);
            continue;
        }
        if (o + 2 >= sizeof out) { emit(out, o); o = 0; }
        out[o++] = s[i++];
    }
    if (o) emit(out, o);
}

void say(const char *fmt, ...)
{
    char buf[4096];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    if (scene_on()) scene_say(buf);                   /* a battle has its own place for words */
    else render(buf);
}

void strip_pipes(const char *in, char *out, size_t outsz)
{
    size_t o = 0, i, n;
    if (!out || !outsz) return;
    out[0] = 0;
    if (!in) return;
    n = strlen(in);
    for (i = 0; i < n && o + 1 < outsz; ) {
        if (in[i] == '|' && i + 2 < n + 1 && isdigit((unsigned char)in[i + 1]) && isdigit((unsigned char)in[i + 2])) { i += 3; continue; }
        out[o++] = in[i++];
    }
    out[o] = 0;
}

const char *a_an(const char *name)
{
    if (!strncasecmp(name, "a ", 2) || !strncasecmp(name, "an ", 3) || !strncasecmp(name, "the ", 4)) return "";
    return strchr("AEIOUaeiou", name[0]) && name[0] ? "an " : "a ";
}

void name_padded(const char *name, int width)
{
    char vis[NAME_LEN + 1];
    int pad;
    strip_pipes(name, vis, sizeof vis);
    say("%s|07", name);
    pad = width - (int)strlen(vis);
    if (pad > 0) say("%*s", pad, "");
}

const char *fmtnum(uint32_t v)
{
    static char bufs[6][16];
    static int k = 0;
    char tmp[16], *out = bufs[k = (k + 1) % 6];
    int len, i, o = 0;
    snprintf(tmp, sizeof tmp, "%u", v);
    len = (int)strlen(tmp);
    for (i = 0; i < len; i++) {
        out[o++] = tmp[i];
        if ((len - i - 1) % 3 == 0 && i < len - 1) out[o++] = ',';
    }
    out[o] = 0;
    return out;
}

void cls(void)
{
    scene_end();
    if (g_door.ansi) out("\x1b[0m\x1b[2J\x1b[H");
    else say_raw("\n\n");
    g_last = '\n';
}

/* All input comes through term_key(): it reads the terminal's own reports
 * (what it can do, "that tune has ended") out of the stream, so they never
 * arrive as keys.  Meanwhile the music goes on. */
static int next_key(int typed)
{
    for (;;) {
        int k = typed ? term_key_typed(150) : term_key(scene_on() ? 90 : 150);
        if (k != KEY_NONE) return k;
        snd_poll();
        scene_idle();
    }
}

char getkey(const char *valid)
{
    for (;;) {
        int k = next_key(0);
        const char *v;
        if (k == KEY_ENTER) k = '\r';
        if (k > 126) continue;
        for (v = valid; *v; v++) if (toupper((unsigned char)*v) == k) return (char)k;
    }
}

void anykey(void)
{
    next_key(0);
}

void pausekey(void)
{
    if (scene_on()) {
        int i;
        for (i = 0; i < 64 && term_key(0) != KEY_NONE; i++) ;   /* keys left over from the fight */
        scene_choices("|08[|07press a key|08]|07");
        next_key(0);
        scene_end();
        return;
    }
    say("\n|08[|07press a key|08]|07");
    next_key(0);
    say("\r                \r");
}

/* a line of typing: letters as typed, Backspace, Enter */
static void line_in(char *buf, size_t max)
{
    size_t n = 0;
    buf[0] = 0;
    for (;;) {
        int k = next_key(1);
        char e[2] = { 0, 0 };
        if (k == KEY_ENTER) return;
        if (k == KEY_BKSP) { if (n) { buf[--n] = 0; out("\b \b"); } continue; }
        if (k < 32 || k > 126 || n >= max) continue;
        buf[n++] = e[0] = (char)k;
        buf[n] = 0;
        out(e);
        g_last = e[0];
    }
}

int yesno(const char *prompt)
{
    char c;
    say("%s |08(|15Y|08/|15N|08)|07 ", prompt);
    c = getkey("YN\r");
    say("%s\n", c == 'Y' ? "|15Yes|07" : "|15No|07");
    return c == 'Y';
}

long ask_num(const char *prompt, long min, long max)
{
    char buf[16];
    long v;
    char *end;
    say("%s", prompt);
    line_in(buf, sizeof buf - 1);
    say("\n");
    if (!buf[0]) return -1;
    v = strtol(buf, &end, 10);
    if (end == buf || v < min || v > max) {
        say("|12That's not a number between %ld and %ld.|07\n", min, max);
        return -1;
    }
    return v;
}

void ask_text(const char *prompt, char *out, size_t outsz)
{
    say("%s", prompt);
    out[0] = 0;
    line_in(out, outsz - 1);
    say("\n");
    {
        size_t n = strlen(out);                       /* trim */
        while (n && out[n - 1] == ' ') out[--n] = 0;
        n = 0;
        while (out[n] == ' ') n++;
        if (n) memmove(out, out + n, strlen(out + n) + 1);
    }
}

/* any color, on a terminal with 256 or more */
static void ink(int r, int g, int b)
{
    char s[40];
    if (term_24bit()) snprintf(s, sizeof s, "\x1b[0;38;2;%d;%d;%dm", r, g, b);
    else snprintf(s, sizeof s, "\x1b[0;38;5;%dm", term_x256_of(TC(r, g, b)));
    emit(s, strlen(s));
}

static void rule(int n, int fading, int of)
{
    int i;
    for (i = 0; i < n; i++) {
        int t = (fading ? of - 1 - i : i) * 100 / (of > 1 ? of - 1 : 1);
        if (i % 2 == 0) ink(70 + 185 * t / 100, 8 + 130 * t / 100, 10 + 22 * t / 100);
        emit("\xC4", 1);
    }
}

/* a health bar for the text fights */
void bar(uint32_t cur, uint32_t max, int color)
{
    char b[24];
    int fill = max ? (int)((uint64_t)cur * 20 / max) : 0, i;
    if (cur && !fill) fill = 1;
    if (!term_256()) {
        for (i = 0; i < 20; i++) b[i] = (char)(i < fill ? 0xDB : 0xB0);
        b[20] = 0;
        say("|%02d%s|07", color, b);
        return;
    }
    for (i = 0; i < 20; i++) {
        if (i >= fill) ink(52, 46, 56);
        else if (color == 12) ink(120 + 7 * i, 16 + 4 * i, 16 + 2 * i);
        else ink(16 + 5 * i, 104 + 7 * i, 40 + 3 * i);
        emit(i < fill ? "\xDB" : "\xB0", 1);
    }
    say("|07");
}

/* a 78-column rule with the title centered:  ----[ Title ]---- */
void header(const char *title)
{
    char vis[80], left[80], right[80];
    int len, l, r, i;
    strip_pipes(title, vis, sizeof vis);
    len = (int)strlen(vis) + 4;                       /* "[ " + title + " ]" */
    if (len > 78) len = 78;
    l = (78 - len) / 2;
    r = 78 - len - l;
    for (i = 0; i < l; i++) left[i] = (char)0xC4;
    left[l] = 0;
    for (i = 0; i < r; i++) right[i] = (char)0xC4;
    right[r] = 0;
    if (term_256() && !scene_on()) {                  /* embers, dark at the ends */
        say("\n");
        rule(l, 0, l);
        say("|08[ |15%s |08]", title);
        rule(r, 1, r);
        say("|07\n");
        return;
    }
    say("\n|09%s|08[ |15%s |08]|09%s|07\n", left, title, right);
}

void opt(char key, const char *text)
{
    say("  |08(|14%c|08) |07%s\n", key, text);
}

void opt2(char k1, const char *t1, char k2, const char *t2)
{
    char vis[80];
    int pad;
    strip_pipes(t1, vis, sizeof vis);
    pad = 34 - (int)strlen(vis);
    if (pad < 1) pad = 1;
    say("  |08(|14%c|08) |07%s%*s", k1, t1, pad, "");
    if (k2) say("|08(|14%c|08) |07%s", k2, t2);
    say("\n");
}

static const RDQ3EmbeddedArt *find_art(const char *topic)
{
    int i;
    for (i = 0; i < g_rdq3_embedded_art_count; i++)
        if (!strcmp(g_rdq3_embedded_art[i].topic, topic)) return &g_rdq3_embedded_art[i];
    return NULL;
}

int art_available(const char *topic)
{
    return g_door.ansi && find_art(topic) != NULL;
}

void show_art(const char *topic)
{
    const RDQ3EmbeddedArt *a = find_art(topic);
    if (!a || !g_door.ansi) return;
    /* auto-wrap off while drawing: rows exactly 80 wide (intro.ans has 18)
     * then can't wrap early on terminals that don't defer the wrap */
    out("\x1b[?7l");
    {
        /* send in chunks, with \n -> \r\n (some art files use bare LF) */
        size_t i = 0, len = a->len;
        char chunk[1025];
        while (len && (a->data[len - 1] == '\n' || a->data[len - 1] == '\r')) len--;   /* a full screen mustn't scroll */
        while (i < len) {
            size_t n = len - i;
            if (n > 1024) n = 1024;
            memcpy(chunk, a->data + i, n);
            chunk[n] = 0;
            {
                size_t z = strlen(chunk);              /* art never contains NUL; be safe anyway */
                emit(chunk, z);
            }
            i += n;
        }
    }
    out("\x1b[0m\x1b[?7h");
}

/* a location's picture: HD, 24-bit, 256 colors or ANSI, whatever the caller
 * can see, with a line under it (NULL: the art fills the screen).  0 if none.
 * Waits for a key. */
int place_page(const char *topic, const char *caption)
{
    if (!g_door.ansi) return 0;
    cls();
    if (!scene_picture(topic, caption)) {
        if (!art_available(topic)) return 0;
        show_art(topic);
        if (caption) {
            char t[80], b[140];
            strip_pipes(caption, t, sizeof t);
            snprintf(b, sizeof b, "\x1b[23;%dH\x1b[1;33m%s  \x1b[1;30m[press a key]\x1b[0m", (80 - (int)strlen(t) - 15) / 2 + 1, t);
            say_raw(b);
        } else say_raw("\x1b[24;67H\x1b[1;30m[press a key]\x1b[0m");
        anykey();
    }
    cls();
    return 1;
}

/* the same, the first time the caller walks in this session */
void place_intro(const char *topic, const char *caption)
{
    static char seen[32][16];
    static int nseen = 0;
    int i;
    for (i = 0; i < nseen; i++) if (!strcmp(seen[i], topic)) return;
    if (nseen < 32) snprintf(seen[nseen++], sizeof seen[0], "%s", topic);
    place_page(topic, caption);
}
