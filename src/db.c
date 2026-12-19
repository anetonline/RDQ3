/* RDQ3 -- the player file, data/players.dat.
 *
 * Several nodes can run the door at once, so every read-modify-write of the
 * file happens under one lock (a directory, which is atomic to create on
 * every OS).  Each save rewrites only that player's own record.
 *
 * Other players never write over a record of someone who is online: PvP
 * only targets players who are offline, and gold sent to an online player
 * goes into incoming_bank, which db_save() collects.
 *
 * Version 1 files (RDQ3 1.x) are converted on first start; the old file is
 * kept as players.dat.v1bak.
 */
#include "../include/rdq3.h"

#define DB_PATH   DATA_DIR "/players.dat"
#define LOCK_DIR  DATA_DIR "/players.lock"
#define DB_MAGIC  "RDQ3"
#define DB_VER    2

typedef struct { char magic[4]; uint32_t version, count, recsize; } DbHeader;

static int g_locked = 0;

/* a plain OS sleep: not od_sleep(), which runs the OpenDoors kernel and
 * could start the exit hook (a hang-up) from inside a lock wait */
static void lock_wait(void)
{
#ifdef _WIN32
    Sleep(25);
#else
    struct timespec ts = { 0, 25000000L };
    nanosleep(&ts, NULL);
#endif
}

int db_lock(void)
{
    int i;
    if (g_locked) { g_locked++; return 1; }
    for (i = 0; i < 300; i++) {                      /* up to ~7.5 s */
        struct stat st;
        if (mkdir_p(LOCK_DIR) == 0) { g_locked = 1; return 1; }
        /* a lock left by a crashed process is broken after 30 seconds */
        if (stat(LOCK_DIR, &st) == 0 && time(NULL) - st.st_mtime > 30) {
#ifdef _WIN32
            _rmdir(LOCK_DIR);
#else
            rmdir(LOCK_DIR);
#endif
            continue;
        }
        lock_wait();
    }
    return 0;
}

void db_unlock(void)
{
    if (!g_locked) return;
    if (--g_locked) return;
#ifdef _WIN32
    _rmdir(LOCK_DIR);
#else
    rmdir(LOCK_DIR);
#endif
}

static int read_header(FILE *f, DbHeader *h)
{
    rewind(f);
    return fread(h, sizeof *h, 1, f) == 1 && !memcmp(h->magic, DB_MAGIC, 4) && h->recsize == sizeof(Player);
}

static int write_header(FILE *f, const DbHeader *h)
{
    rewind(f);
    return fwrite(h, sizeof *h, 1, f) == 1;
}

/* ---- conversion from RDQ3 1.x ---- */
typedef struct {
    char name[32]; char class_name[16];
    uint32_t level, exp, gold, bank_gold, hp, max_hp, str, agi, intel, wins, losses, jousts,
             guild_id, dragon_id, dungeon_depth, achievements, last_day, node_num;
    char bbs_name[64]; uint8_t deleted;
} V1Prefix;   /* the part every 1.x record layout shares */

typedef struct { char user_name[32]; char char_name[32]; char sex[8]; } V1Char;

static void v1_new_stats(Player *p, uint32_t level)
{
    uint32_t l, hp, st, df;
    p->level = 1; p->max_hp = 24; p->str = 10; p->def = 2; p->agi = 10;
    for (l = 2; l <= level; l++) {
        level_gains(l, &hp, &st, &df);
        p->max_hp += hp; p->str += st; p->def += df;
    }
    p->level = level;
    p->hp = p->max_hp;
}

static int convert_v1(void)
{
    FILE *f = fopen(DB_PATH, "rb"), *out;
    uint32_t ver = 0, count = 0, i;
    long size;
    size_t rec;
    V1Char chars[1024];
    int nchars = 0;
    DbHeader h;
    char tmp[64];

    if (!f) return 0;
    if (fread(&ver, 4, 1, f) != 1 || fread(&count, 4, 1, f) != 1 || ver != 1) { fclose(f); return 0; }
    fseek(f, 0, SEEK_END);
    size = ftell(f);
    rec = count ? (size_t)(size - 8) / count : 192;
    if (rec < sizeof(V1Prefix) || rec > 512) { fclose(f); return 0; }

    {
        FILE *c = fopen(DATA_DIR "/characters.dat", "rb");
        if (c) {
            while (nchars < 1024 && fread(&chars[nchars], sizeof(V1Char), 1, c) == 1) nchars++;
            fclose(c);
        }
    }

    snprintf(tmp, sizeof tmp, "%s.new", DB_PATH);
    out = fopen(tmp, "wb");
    if (!out) { fclose(f); return 0; }
    memset(&h, 0, sizeof h);
    memcpy(h.magic, DB_MAGIC, 4);
    h.version = DB_VER;
    h.recsize = sizeof(Player);
    fwrite(&h, sizeof h, 1, out);

    for (i = 0; i < count; i++) {
        unsigned char buf[512];
        V1Prefix v;
        Player p;
        uint32_t lvl;
        int k;
        fseek(f, 8 + (long)(i * rec), SEEK_SET);
        if (fread(buf, rec, 1, f) != 1) break;
        memcpy(&v, buf, sizeof v);
        v.name[31] = 0;
        if (v.deleted || !v.name[0]) continue;
        memset(&p, 0, sizeof p);
        snprintf(p.name, sizeof p.name, "%s", v.name);
        for (k = 0; k < nchars; k++)
            if (!strcmp(chars[k].char_name, v.name)) {
                snprintf(p.user, sizeof p.user, "%.31s", chars[k].user_name);
                if (!strncasecmp(chars[k].sex, "F", 1)) p.flags |= PF_FEMALE;
                break;
            }
        if (!p.user[0]) snprintf(p.user, sizeof p.user, "%s", v.name);
        p.cls = !strcasecmp(v.class_name, "Rogue") ? CLS_ROGUE : !strcasecmp(v.class_name, "Mage") ? CLS_MAGE : CLS_WARRIOR;
        /* 1.x levels ran to 30+; map them onto 1-12 and rebuild the stats */
        lvl = 1 + (v.level > 1 ? (v.level - 1) * 11 / 29 : 0);
        if (lvl > MAX_LEVEL) lvl = MAX_LEVEL;
        v1_new_stats(&p, lvl);
        p.weapon = p.armor = lvl > 1 ? lvl - 1 : 0;
        p.gold = v.gold > 2000000000u ? 2000000000u : v.gold;
        p.bank = v.bank_gold > 2000000000u ? 2000000000u : v.bank_gold;
        p.kills = v.wins;
        p.deaths = v.losses;
        p.exp_total = v.exp;
        p.created = p.last_on = (uint32_t)time(NULL);
        fwrite(&p, sizeof p, 1, out);
        h.count++;
    }
    fclose(f);
    write_header(out, &h);
    if (fclose(out)) { remove(tmp); return 0; }
    {
        char bak[64];
        snprintf(bak, sizeof bak, "%s.v1bak", DB_PATH);
        remove(bak);
        if (rename(DB_PATH, bak)) { remove(tmp); return 0; }
        if (rename(tmp, DB_PATH)) { rename(bak, DB_PATH); return 0; }
    }
    return 1;
}

int db_init(void)
{
    FILE *f;
    DbHeader h;
    int ok = 0;
    mkdir_p(DATA_DIR);
    if (!db_lock()) return 0;
    f = fopen(DB_PATH, "rb");
    if (f) {
        uint32_t first = 0;
        if (fread(&first, 4, 1, f) == 1 && first == 1) {     /* a 1.x file */
            fclose(f);
            convert_v1();
            f = fopen(DB_PATH, "rb");
        }
    }
    if (f) {
        ok = read_header(f, &h);
        fclose(f);
    } else {
        f = fopen(DB_PATH, "wb");
        if (f) {
            memset(&h, 0, sizeof h);
            memcpy(h.magic, DB_MAGIC, 4);
            h.version = DB_VER;
            h.recsize = sizeof(Player);
            ok = fwrite(&h, sizeof h, 1, f) == 1;
            if (fclose(f)) ok = 0;
        }
    }
    db_unlock();
    return ok;
}

static int same_name(const char *a, const char *b)
{
    char x[NAME_LEN + 1], y[NAME_LEN + 1];
    strip_pipes(a, x, sizeof x);
    strip_pipes(b, y, sizeof y);
    return !strcasecmp(x, y);
}

/* index of the record matching name (or user), -1 if none; caller holds the lock */
static long find_index(FILE *f, const DbHeader *h, const char *name, const char *user, Player *out)
{
    uint32_t i;
    Player p;
    fseek(f, (long)sizeof(DbHeader), SEEK_SET);
    for (i = 0; i < h->count; i++) {
        if (fread(&p, sizeof p, 1, f) != 1) break;
        if (p.flags & PF_DELETED) continue;
        if ((name && same_name(p.name, name)) || (user && !strcasecmp(p.user, user))) {
            if (out) *out = p;
            return (long)i;
        }
    }
    return -1;
}

static int find_by(const char *name, const char *user, Player *out)
{
    FILE *f;
    DbHeader h;
    long idx = -1;
    if (!db_lock()) return 0;
    f = fopen(DB_PATH, "rb");
    if (f) {
        if (read_header(f, &h)) idx = find_index(f, &h, name, user, out);
        fclose(f);
    }
    db_unlock();
    return idx >= 0;
}

int db_find(const char *name, Player *out) { return find_by(name, NULL, out); }
int db_find_user(const char *user, Player *out) { return find_by(NULL, user, out); }

int db_create(Player *p)
{
    FILE *f;
    DbHeader h;
    int ok = 0;
    if (!db_lock()) return 0;
    f = fopen(DB_PATH, "r+b");
    if (f && read_header(f, &h) && find_index(f, &h, p->name, NULL, NULL) < 0) {
        fseek(f, (long)sizeof(DbHeader) + (long)h.count * (long)sizeof(Player), SEEK_SET);
        if (fwrite(p, sizeof *p, 1, f) == 1) {
            h.count++;
            ok = write_header(f, &h);
        }
    }
    if (f && fclose(f)) ok = 0;
    db_unlock();
    return ok;
}

int db_save(Player *p)
{
    FILE *f;
    DbHeader h;
    Player disk;
    long idx;
    int ok = 0;
    if (!db_lock()) return 0;
    f = fopen(DB_PATH, "r+b");
    if (f && read_header(f, &h) && (idx = find_index(f, &h, p->name, NULL, &disk)) >= 0) {
        /* collect gold other players sent meanwhile */
        if (disk.incoming_bank) {
            uint32_t room = 4000000000u - p->bank;
            p->bank += disk.incoming_bank < room ? disk.incoming_bank : room;
        }
        p->incoming_bank = 0;
        /* heartbeat: still here (cleared by db_set_online(p, 0) on the way out) */
        if (p == &g_me && p->online_until) p->online_until = (uint32_t)time(NULL) + 20 * 60;
        fseek(f, (long)sizeof(DbHeader) + idx * (long)sizeof(Player), SEEK_SET);
        ok = fwrite(p, sizeof *p, 1, f) == 1;
    }
    if (f && fclose(f)) ok = 0;
    db_unlock();
    return ok;
}

int db_load_all(Player **out)
{
    FILE *f;
    DbHeader h;
    Player *all = NULL;
    int n = 0;
    uint32_t i;
    *out = NULL;
    if (!db_lock()) return 0;
    f = fopen(DB_PATH, "rb");
    if (f && read_header(f, &h) && h.count) {
        all = malloc(sizeof(Player) * h.count);
        if (all) {
            for (i = 0; i < h.count; i++) {
                if (fread(&all[n], sizeof(Player), 1, f) != 1) break;
                if (!(all[n].flags & PF_DELETED)) n++;
            }
        }
    }
    if (f) fclose(f);
    db_unlock();
    *out = all;
    return n;
}

int db_update(const char *name, void (*fn)(Player *, void *), void *ctx)
{
    FILE *f;
    DbHeader h;
    Player p;
    long idx;
    int ok = 0;
    if (!db_lock()) return 0;
    f = fopen(DB_PATH, "r+b");
    if (f && read_header(f, &h) && (idx = find_index(f, &h, name, NULL, &p)) >= 0) {
        fn(&p, ctx);
        fseek(f, (long)sizeof(DbHeader) + idx * (long)sizeof(Player), SEEK_SET);
        ok = fwrite(&p, sizeof p, 1, f) == 1;
    }
    if (f && fclose(f)) ok = 0;
    db_unlock();
    return ok;
}

int db_is_online(const Player *p)
{
    return p->online_until > (uint32_t)time(NULL);
}

void db_set_online(Player *p, int online)
{
    p->online_until = online ? (uint32_t)time(NULL) + 20 * 60 : 0;
    p->online_node = online ? (uint32_t)g_door.node : 0;
}
