#include "../include/rdq3.h"

#define RELIC_FILE DATA_DIR "/relic_state.dat"
#define BOSS_DEPTH_FILE DATA_DIR "/named_bosses.dat"
#define RELIC_LOG_FILE DATA_DIR "/relic_log.txt"
#define BOSS_LOG_FILE DATA_DIR "/boss_log.txt"

typedef struct {
    char player[PLAYER_NAME_LEN];
    uint32_t shards;
    uint32_t relic_complete;
} RelicState;

typedef struct {
    char player[PLAYER_NAME_LEN];
    uint32_t defeated_mask;
} BossState;

static const char *boss_names[] = {
    "The Bone Warden",
    "Morgath the Deep",
    "The Ash Serpent",
    "Vorak Doomhand"
};

static void append_line_local(const char *path, const char *line) {
    FILE *fp = fopen(path, "a");
    if (!fp) return;
    fprintf(fp, "%s\n", line);
    fclose(fp);
}

static int load_relics(RelicState *buf, int max) {
    FILE *fp = fopen(RELIC_FILE, "rb");
    int n = 0;
    if (!fp) return 0;
    while (n < max && fread(&buf[n], sizeof(RelicState), 1, fp) == 1) n++;
    fclose(fp);
    return n;
}

static void save_relics(RelicState *buf, int n) {
    FILE *fp = fopen(RELIC_FILE, "wb");
    if (!fp) return;
    fwrite(buf, sizeof(RelicState), (size_t)n, fp);
    fclose(fp);
}

static RelicState get_relic_state(Player *p) {
    RelicState rows[256];
    RelicState s;
    int n = load_relics(rows, 256);
    int i;
    memset(&s, 0, sizeof(s));
    snprintf(s.player, sizeof(s.player), "%s", p->name);
    for (i = 0; i < n; ++i)
        if (strcasecmp(rows[i].player, p->name) == 0)
            return rows[i];
    return s;
}

static void put_relic_state(const RelicState *s) {
    RelicState rows[256];
    int n = load_relics(rows, 256);
    int i;
    for (i = 0; i < n; ++i) {
        if (strcasecmp(rows[i].player, s->player) == 0) {
            rows[i] = *s;
            save_relics(rows, n);
            return;
        }
    }
    if (n < 256) {
        rows[n++] = *s;
        save_relics(rows, n);
    }
}

static int load_bosses(BossState *buf, int max) {
    FILE *fp = fopen(BOSS_DEPTH_FILE, "rb");
    int n = 0;
    if (!fp) return 0;
    while (n < max && fread(&buf[n], sizeof(BossState), 1, fp) == 1) n++;
    fclose(fp);
    return n;
}

static void save_bosses(BossState *buf, int n) {
    FILE *fp = fopen(BOSS_DEPTH_FILE, "wb");
    if (!fp) return;
    fwrite(buf, sizeof(BossState), (size_t)n, fp);
    fclose(fp);
}

static BossState get_boss_state(Player *p) {
    BossState rows[256];
    BossState s;
    int n = load_bosses(rows, 256);
    int i;
    memset(&s, 0, sizeof(s));
    snprintf(s.player, sizeof(s.player), "%s", p->name);
    for (i = 0; i < n; ++i)
        if (strcasecmp(rows[i].player, p->name) == 0)
            return rows[i];
    return s;
}

static void put_boss_state(const BossState *s) {
    BossState rows[256];
    int n = load_bosses(rows, 256);
    int i;
    for (i = 0; i < n; ++i) {
        if (strcasecmp(rows[i].player, s->player) == 0) {
            rows[i] = *s;
            save_bosses(rows, n);
            return;
        }
    }
    if (n < 256) {
        rows[n++] = *s;
        save_bosses(rows, n);
    }
}

static void relic_gain(Door32 *door, Player *p, uint32_t amount) {
    RelicState s = get_relic_state(p);
    char line[256];
    s.shards += amount;
    if (!s.relic_complete && s.shards >= 5) {
        s.relic_complete = 1;
        p->str += 1;
        p->agi += 1;
        p->intel += 1;
        p->gold += 250;
        save_player(p);
        rdq3_notice(door, "You assemble an ancient relic. Power floods through you.");
        snprintf(line, sizeof(line), "%s completed an ancient relic and grew stronger", p->name);
        append_line_local(RELIC_LOG_FILE, line);
    } else {
        rdq3_notice(door, "You recover a relic shard from the deep.");
        snprintf(line, sizeof(line), "%s recovered a relic shard (%u total)", p->name, s.shards);
        append_line_local(RELIC_LOG_FILE, line);
    }
    put_relic_state(&s);
}

void rdq3_show_relic_board(Door32 *door, Player *p) {
    RelicState s = get_relic_state(p);
    char line[128];
    rdq3_maybe_show_menu_art("dungeon");
    if (!rdq3_menu_art_available("dungeon"))
        rdq3_section_title(door, "Relic Board");
    snprintf(line, sizeof(line), "%u", s.shards);
    rdq3_info_line(door, "Relic shards: ", line);
    rdq3_info_line(door, "Ancient relic: ", s.relic_complete ? "COMPLETE" : "INCOMPLETE");
    pause_enter();
}

void rdq3_show_boss_board(Door32 *door, Player *p) {
    BossState s = get_boss_state(p);
    int i;
    rdq3_maybe_show_menu_art("boss");
    if (!rdq3_menu_art_available("boss"))
        rdq3_section_title(door, "Named Bosses");
    for (i = 0; i < 4; ++i)
        rdq3_info_line(door, boss_names[i], (s.defeated_mask & (1u << i)) ? "DEFEATED" : "ALIVE");
    pause_enter();
}

static int boss_for_depth(uint32_t depth) {
    if (depth >= 20) return 3;
    if (depth >= 15) return 2;
    if (depth >= 10) return 1;
    if (depth >= 5) return 0;
    return -1;
}

void rdq3_try_named_boss_encounter(Door32 *door, Player *p) {
    BossState s = get_boss_state(p);
    int idx = boss_for_depth(p->dungeon_depth);
    char line[256];
    if (idx < 0) {
        rdq3_warn(door, "You are not yet deep enough to attract a named boss.");
        pause_enter();
        return;
    }
    if (s.defeated_mask & (1u << idx)) {
        rdq3_warn(door, "That depth's named boss has already fallen.");
        pause_enter();
        return;
    }
    snprintf(line, sizeof(line), "%s rises before you in the dark.", boss_names[idx]);
    rdq3_notice(door, line);
    if (rdq3_combat_encounter(door, p, boss_names[idx], 85 + idx * 35 + p->level * 5, 10 + idx * 4 + p->level, 200 + idx * 100, 150 + idx * 80, 0) > 0) {
        s.defeated_mask |= (1u << idx);
        put_boss_state(&s);
        relic_gain(door, p, 2);
        snprintf(line, sizeof(line), "%s defeated %s at depth %u", p->name, boss_names[idx], p->dungeon_depth);
        append_line_local(BOSS_LOG_FILE, line);
        rdq3_record_dungeon_boss(p, boss_names[idx]);
    }
    pause_enter();
}

void rdq3_dungeon_relic_event(Door32 *door, Player *p) {
    int e = roll(1, 5);
    switch (e) {
        case 1:
            relic_gain(door, p, 1);
            pause_enter();
            break;
        case 2:
            rdq3_notice(door, "A cursed coffer bursts open. You take the gold, but not without pain.");
            p->gold += 90;
            p->hp = p->hp > 12 ? p->hp - 12 : 1;
            save_player(p);
            pause_enter();
            break;
        case 3:
            rdq3_notice(door, "You find a hidden sanctum etched with forgotten runes.");
            p->exp += 60;
            save_player(p);
            pause_enter();
            break;
        case 4:
            rdq3_try_named_boss_encounter(door, p);
            break;
        default:
            rdq3_notice(door, "A rival treasure hunter was here before you, but dropped a relic shard while fleeing.");
            relic_gain(door, p, 1);
            pause_enter();
            break;
    }
}
