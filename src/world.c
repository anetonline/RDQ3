/* RDQ3 -- the shared world: today's event, the news, mail, the Hall of
 * Fame and whether someone has won the game.
 *
 * World events replace 1.x's "trigger an event" buttons: once a day the
 * first player in rolls one, it's announced in the news, and it really
 * changes that day's play (see world_event_text()). */
#include "../include/rdq3.h"
#include <dirent.h>

#define WORLD_FILE  DATA_DIR "/world.dat"
#define NEWS_FILE   DATA_DIR "/news.txt"
#define HOF_FILE    DATA_DIR "/halloffame.txt"
#define WIN_FILE    DATA_DIR "/winner.txt"
#define MAIL_DIR    DATA_DIR "/mail"
#define MAIL_PATH   160

/* days since 1970-01-01 in the BBS's local calendar */
uint32_t today(void)
{
    time_t t = time(NULL);
    struct tm *lt = localtime(&t);
    int y, m, d, era;
    unsigned yoe, doy, doe;
    if (!lt) return (uint32_t)(t / 86400);
    y = lt->tm_year + 1900; m = lt->tm_mon + 1; d = lt->tm_mday;
    y -= m <= 2;
    era = (y >= 0 ? y : y - 399) / 400;
    yoe = (unsigned)(y - era * 400);
    doy = (unsigned)((153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1);
    doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return (uint32_t)(era * 146097 + (int)doe - 719468);
}

static const char *EV_TEXT[EV_COUNT] = {
    "A quiet day in the realm.",
    "A |12blood moon|07 rises: monsters are fiercer but give |1550% more experience|07.",
    "A |14merchant caravan|07 is in town: gear and potions cost |1520% less|07.",
    "A |10plague|07 sweeps the streets: the healer charges |15double|07.",
    "It's the |13Harvest Festival|07: rooms at the Inn are |15free|07 tonight.",
    "|14Gold rush!|07 Monsters carry |1550% more gold|07 today.",
    "The |12Red Dragon|07 slumbers: it fights at |15three-quarters strength|07 today.",
    "A |11storm|07 batters the coast: no jousting today, the lists are flooded.",
};

const char *world_event_text(int ev)
{
    return ev >= 0 && ev < EV_COUNT ? EV_TEXT[ev] : EV_TEXT[0];
}

int world_event(void)
{
    static uint32_t cached_day = 0;
    static int cached_ev = 0;
    uint32_t day = today(), fday = 0;
    int ev = 0;
    FILE *f;
    if (cached_day == day) return cached_ev;
    if (!db_lock()) return 0;
    f = fopen(WORLD_FILE, "r");
    if (f) { if (fscanf(f, "%u %d", &fday, &ev) != 2) fday = 0; fclose(f); }
    if (fday != day) {
        ev = rand() % 4 == 0 ? EV_NONE : 1 + rand() % (EV_COUNT - 1);
        f = fopen(WORLD_FILE, "w");
        if (f) { fprintf(f, "%u %d\n", day, ev); fclose(f); }
        db_unlock();
        news("|11A new day dawns.|07 %s", world_event_text(ev));
        if (!db_lock()) return ev;
    }
    db_unlock();
    cached_day = day;
    cached_ev = (ev >= 0 && ev < EV_COUNT) ? ev : 0;
    return cached_ev;
}

/* ---- news ---- */
void news(const char *fmt, ...)
{
    char text[400];
    FILE *f;
    va_list ap;
    size_t i;
    va_start(ap, fmt);
    vsnprintf(text, sizeof text, fmt, ap);
    va_end(ap);
    for (i = 0; text[i]; i++) if (text[i] == '\n' || text[i] == '\r' || text[i] == '\t') text[i] = ' ';
    f = fopen(NEWS_FILE, "a");
    if (!f) return;
    fprintf(f, "%u\t%s\n", today(), text);
    fclose(f);
}

/* keeps the news file from growing forever: only the last 7 days survive */
static void prune_news(void)
{
    FILE *f = fopen(NEWS_FILE, "r"), *o;
    char line[512], tmp[64];
    uint32_t cut = today() - 7;
    long size;
    if (!f) return;
    fseek(f, 0, SEEK_END);
    size = ftell(f);
    if (size < 64 * 1024) { fclose(f); return; }
    rewind(f);
    snprintf(tmp, sizeof tmp, "%s.tmp", NEWS_FILE);
    o = fopen(tmp, "w");
    if (!o) { fclose(f); return; }
    while (fgets(line, sizeof line, f)) if ((uint32_t)strtoul(line, NULL, 10) >= cut) fputs(line, o);
    fclose(f);
    fclose(o);
    remove(NEWS_FILE);
    rename(tmp, NEWS_FILE);
}

void show_news(int days_back)
{
    FILE *f;
    char line[512];
    uint32_t want = today() - (uint32_t)days_back;
    int shown = 0, rows = 0;
    if (db_lock()) { prune_news(); db_unlock(); }
    cls();
    header(days_back == 0 ? "Today's News" : "Yesterday's News");
    f = fopen(NEWS_FILE, "r");
    if (f) {
        while (fgets(line, sizeof line, f)) {
            char *tab = strchr(line, '\t');
            if (!tab || (uint32_t)strtoul(line, NULL, 10) != want) continue;
            tab[strcspn(tab, "\r\n")] = 0;
            say("  |08\xFA|07 %s|07\n", tab + 1);
            shown++;
            if (++rows >= 19) { pausekey(); rows = 0; }
        }
        fclose(f);
    }
    if (!shown) say("  |08Nothing happened worth telling.|07\n");
    pausekey();
}

/* ---- mail ---- */
/* one file a hero: letters and digits as they are, a space as _, anything
 * else as =hex, so "Al-X" and "Al.X" don't share a mailbox */
static void mail_path(const char *name, char *out, size_t n)
{
    char vis[NAME_LEN + 1], safe[NAME_LEN * 3 + 1];
    size_t i, o = 0;
    strip_pipes(name, vis, sizeof vis);
    for (i = 0; vis[i]; i++) {
        unsigned char c = (unsigned char)vis[i];
        if (isalnum(c) || c == ' ') safe[o++] = c == ' ' ? '_' : (char)tolower(c);
        else o += (size_t)sprintf(safe + o, "=%02x", c);
    }
    safe[o] = 0;
    snprintf(out, n, "%s/%s.txt", MAIL_DIR, o ? safe : "_");
}

/* 2.0 wrote every such character as _: collect letters left under that name,
 * unless it's another hero's */
static void mail_adopt(const char *name)
{
    char vis[NAME_LEN + 1], old[MAIL_PATH], cur[MAIL_PATH];
    size_t i;
    strip_pipes(name, vis, sizeof vis);
    for (i = 0; vis[i]; i++) if (!isalnum((unsigned char)vis[i])) vis[i] = ' ';
    mail_path(vis, old, sizeof old);
    mail_path(name, cur, sizeof cur);
    if (strcmp(old, cur) && access(old, 0) == 0 && access(cur, 0) != 0 && !db_find(vis, NULL)) rename(old, cur);
}

void mail_send(const char *to, const char *from, const char *fmt, ...)
{
    char path[MAIL_PATH], text[600];
    FILE *f;
    va_list ap;
    size_t i;
    va_start(ap, fmt);
    vsnprintf(text, sizeof text, fmt, ap);
    va_end(ap);
    for (i = 0; text[i]; i++) if (text[i] == '\n' || text[i] == '\r' || text[i] == '\t') text[i] = ' ';
    mkdir_p(MAIL_DIR);
    mail_path(to, path, sizeof path);
    if (!db_lock()) return;
    f = fopen(path, "a");
    if (f) {
        fprintf(f, "%s\t%s\n", from, text);
        fclose(f);
    }
    db_unlock();
}

int mail_count(const char *name)
{
    char path[MAIL_PATH], line[800];
    FILE *f;
    int n = 0;
    mail_adopt(name);
    mail_path(name, path, sizeof path);
    f = fopen(path, "r");
    if (!f) return 0;
    while (fgets(line, sizeof line, f)) n++;
    fclose(f);
    return n;
}

/* every hero's letters (Admin Center: start a new game) */
void mail_clear_all(void)
{
    DIR *d = opendir(MAIL_DIR);
    struct dirent *e;
    if (!d) return;
    while ((e = readdir(d)) != NULL) {
        char path[512];
        if (e->d_name[0] == '.') continue;
        snprintf(path, sizeof path, "%s/%s", MAIL_DIR, e->d_name);
        remove(path);
    }
    closedir(d);
}

/* The letters stay in the file until you've seen them all, so hanging up
 * halfway loses none; then only the ones you saw go, so one that arrived
 * while you were reading stays too. */
void mail_read(const char *name)
{
    char path[MAIL_PATH], tmp[MAIL_PATH + 8], line[800];
    FILE *f, *o;
    int n = 0, lines = 0, i;
    char (*box)[800] = NULL;
    mail_path(name, path, sizeof path);
    cls();
    header("Your Mail");
    if (db_lock()) {                                    /* a copy to read from */
        f = fopen(path, "r");
        if (f) {
            while (lines < 500 && fgets(line, sizeof line, f)) {
                char (*more)[800] = realloc(box, (size_t)(lines + 1) * sizeof *box);
                if (!more) break;
                box = more;
                memcpy(box[lines++], line, sizeof line);
            }
            fclose(f);
        }
        db_unlock();
    }
    for (i = 0; i < lines; i++) {
        char *tab = strchr(box[i], '\t');
        if (!tab) continue;
        *tab = 0;
        tab[1 + strcspn(tab + 1, "\r\n")] = 0;
        if (n && n % 5 == 0) pausekey();
        say("\n  |08From:|07 %s|07\n  %s|07\n", box[i], tab + 1);
        n++;
    }
    free(box);
    if (!n) say("  |08No letters today.|07\n");
    pausekey();
    if (!lines || !db_lock()) return;
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    f = fopen(path, "r");
    o = f ? fopen(tmp, "w") : NULL;
    if (o) {
        int left = 0;
        for (i = 0; fgets(line, sizeof line, f); i++) if (i >= lines) { fputs(line, o); left++; }
        fclose(f);
        fclose(o);
        remove(path);
        if (left) rename(tmp, path); else remove(tmp);
    } else if (f) fclose(f);
    db_unlock();
}

/* ---- Hall of Fame and the win state ---- */
void hof_add(const Player *p)
{
    FILE *f = fopen(HOF_FILE, "a");
    time_t t = time(NULL);
    struct tm *lt = localtime(&t);
    char vis[NAME_LEN + 1];
    if (!f) return;
    strip_pipes(p->name, vis, sizeof vis);
    fprintf(f, "%04d-%02d-%02d\t%s\t%s\t%u\n", lt ? lt->tm_year + 1900 : 2026, lt ? lt->tm_mon + 1 : 1, lt ? lt->tm_mday : 1,
            p->name, CLASS_NAME[p->cls % CLS_COUNT], p->dragon_kills);
    fclose(f);
    (void)vis;
}

void hof_show(void)
{
    FILE *f = fopen(HOF_FILE, "r");
    char line[256];
    int n = 0;
    cls();
    header("Hall of Fame -- Slayers of the Red Dragon");
    if (f) {
        while (fgets(line, sizeof line, f)) {
            char *d = strtok(line, "\t"), *nm = strtok(NULL, "\t"), *c = strtok(NULL, "\t"), *k = strtok(NULL, "\r\n");
            if (!d || !nm || !c) continue;
            say("  |14%s|07  ", d);
            name_padded(nm, 32);
            say(" |11%-8s|07 |08kill #%s|07\n", c, k ? k : "1");
            n++;
        }
        fclose(f);
    }
    if (!n) say("\n  |08No hero has slain the Red Dragon. Yet.|07\n");
    pausekey();
}

int game_won(char *winner, size_t n)
{
    FILE *f = fopen(WIN_FILE, "r");
    char line[128];
    if (!f) return 0;
    if (!fgets(line, sizeof line, f)) line[0] = 0;
    fclose(f);
    line[strcspn(line, "\r\n")] = 0;
    if (winner) snprintf(winner, n, "%s", line[0] ? line : "a hero");
    return 1;
}

void game_set_won(const Player *p)
{
    FILE *f = fopen(WIN_FILE, "w");
    if (!f) return;
    fprintf(f, "%s\n", p->name);
    fclose(f);
}

void game_reset_won(void)
{
    remove(WIN_FILE);
}
