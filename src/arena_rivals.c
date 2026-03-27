#include "../include/rdq3.h"

#define RIVAL_STATE_FILE DATA_DIR "/named_rivals.dat"
#define ARENA_STREAK_FILE DATA_DIR "/arena_streaks.dat"
#define ARENA_BOARD_FILE DATA_DIR "/arena_board.txt"

#define MAX_RIVALS 4

typedef struct {
    char player[PLAYER_NAME_LEN];
    char rival[32];
    uint32_t grudge;
    uint32_t wins;
    uint32_t losses;
} RivalState;

typedef struct {
    char player[PLAYER_NAME_LEN];
    int32_t streak;
} ArenaStreak;

static const char *rival_names[MAX_RIVALS] = {
    "Blackthorne",
    "Vex Mallory",
    "Sir Dread",
    "Mara Vane"
};

static void append_line_local(const char *path, const char *line) {
    FILE *fp = fopen(path, "a");
    if (!fp) return;
    fprintf(fp, "%s\n", line);
    fclose(fp);
}

static int load_rivals(RivalState *buf, int max) {
    FILE *fp = fopen(RIVAL_STATE_FILE, "rb");
    int n = 0;
    if (!fp) return 0;
    while (n < max && fread(&buf[n], sizeof(RivalState), 1, fp) == 1) n++;
    fclose(fp);
    return n;
}

static void save_rivals(RivalState *buf, int n) {
    FILE *fp = fopen(RIVAL_STATE_FILE, "wb");
    if (!fp) return;
    fwrite(buf, sizeof(RivalState), (size_t)n, fp);
    fclose(fp);
}

static RivalState get_rival_state(Player *p) {
    RivalState rows[256];
    RivalState s;
    int n = load_rivals(rows, 256);
    int i;
    memset(&s, 0, sizeof(s));
    snprintf(s.player, sizeof(s.player), "%s", p->name);
    snprintf(s.rival, sizeof(s.rival), "%s", rival_names[roll(0, MAX_RIVALS - 1)]);
    for (i = 0; i < n; ++i) {
        if (strcasecmp(rows[i].player, p->name) == 0)
            return rows[i];
    }
    return s;
}

static void put_rival_state(const RivalState *s) {
    RivalState rows[256];
    int n = load_rivals(rows, 256);
    int i;
    for (i = 0; i < n; ++i) {
        if (strcasecmp(rows[i].player, s->player) == 0) {
            rows[i] = *s;
            save_rivals(rows, n);
            return;
        }
    }
    if (n < 256) {
        rows[n++] = *s;
        save_rivals(rows, n);
    }
}

static int load_streaks(ArenaStreak *buf, int max) {
    FILE *fp = fopen(ARENA_STREAK_FILE, "rb");
    int n = 0;
    if (!fp) return 0;
    while (n < max && fread(&buf[n], sizeof(ArenaStreak), 1, fp) == 1) n++;
    fclose(fp);
    return n;
}

static void save_streaks(ArenaStreak *buf, int n) {
    FILE *fp = fopen(ARENA_STREAK_FILE, "wb");
    if (!fp) return;
    fwrite(buf, sizeof(ArenaStreak), (size_t)n, fp);
    fclose(fp);
}

static int get_streak(Player *p) {
    ArenaStreak rows[256];
    int n = load_streaks(rows, 256);
    int i;
    for (i = 0; i < n; ++i) {
        if (strcasecmp(rows[i].player, p->name) == 0)
            return rows[i].streak;
    }
    return 0;
}

static void set_streak(Player *p, int value) {
    ArenaStreak rows[256];
    int n = load_streaks(rows, 256);
    int i;
    for (i = 0; i < n; ++i) {
        if (strcasecmp(rows[i].player, p->name) == 0) {
            rows[i].streak = value;
            save_streaks(rows, n);
            return;
        }
    }
    if (n < 256) {
        memset(&rows[n], 0, sizeof(rows[n]));
        snprintf(rows[n].player, sizeof(rows[n].player), "%s", p->name);
        rows[n].streak = value;
        ++n;
        save_streaks(rows, n);
    }
}

static void write_arena_board(Player *p, const char *result_text) {
    char line[256];
    snprintf(line, sizeof(line), "%s", result_text);
    append_line_local(ARENA_BOARD_FILE, line);
    (void)p;
}

void rdq3_show_rival_board(Door32 *door, Player *p) {
    RivalState s = get_rival_state(p);
    char line[128];
    rdq3_maybe_show_menu_art("pvp");
    if (!rdq3_menu_art_available("pvp"))
        rdq3_section_title(door, "Named Rival");
    rdq3_info_line(door, "Rival: ", s.rival[0] ? s.rival : "Unknown");
    snprintf(line, sizeof(line), "%u", s.grudge);
    rdq3_info_line(door, "Grudge: ", line);
    snprintf(line, sizeof(line), "%u / %u", s.wins, s.losses);
    rdq3_info_line(door, "Record: ", line);
    snprintf(line, sizeof(line), "%d", get_streak(p));
    rdq3_info_line(door, "Arena Streak: ", line);
    pause_enter();
}

void rdq3_show_arena_board(Door32 *door) {
    FILE *fp = fopen(ARENA_BOARD_FILE, "r");
    char line[256];
    rdq3_maybe_show_menu_art("pvp");
    if (!rdq3_menu_art_available("pvp"))
        rdq3_section_title(door, "Arena Board");
    if (!fp) {
        rdq3_warn(door, "No arena notices yet.");
        pause_enter();
        return;
    }
    while (fgets(line, sizeof(line), fp))
        dout(door, line);
    fclose(fp);
    pause_enter();
}

static uint32_t wager_bonus_gold(int tier) {
    switch (tier) {
        case 1: return 50;
        case 2: return 125;
        default: return 250;
    }
}

static uint32_t wager_entry_cost(int tier) {
    switch (tier) {
        case 1: return 25;
        case 2: return 75;
        default: return 150;
    }
}

static void streak_flavor(Door32 *door, int streak) {
    if (streak >= 5) rdq3_notice(door, "The whole tavern chants your name. You're on fire.");
    else if (streak >= 3) rdq3_notice(door, "You are building a feared streak in the arena.");
    else if (streak <= -3) rdq3_warn(door, "The crowd senses blood in the water. Your slump is showing.");
}

void rdq3_run_arena_wager_tier(Door32 *door, Player *p, int tier) {
    RivalState s = get_rival_state(p);
    char line[256];
    uint32_t cost = wager_entry_cost(tier);
    uint32_t reward = wager_bonus_gold(tier);
    int streak;
    uint32_t hp = 40 + p->level * 5 + (uint32_t)(tier * 15);
    uint32_t atk = 5 + p->level + (uint32_t)(tier * 2);

    if (p->gold < cost) {
        rdq3_warn(door, "You cannot cover the wager.");
        pause_enter();
        return;
    }

    p->gold -= cost;
    save_player(p);

    snprintf(line, sizeof(line), "%s steps into the sand against %s.", p->name, s.rival);
    rdq3_notice(door, line);

    if (rdq3_combat_encounter(door, p, s.rival, hp, atk, reward, 70 + tier * 30, 0) > 0) {
        s.wins += 1;
        if (s.grudge < 1000) s.grudge += 15 + tier * 5;
        put_rival_state(&s);
        streak = get_streak(p);
        streak = streak >= 0 ? streak + 1 : 1;
        set_streak(p, streak);
        snprintf(line, sizeof(line), "%s defeated %s in a tier %d wager fight.", p->name, s.rival, tier);
        write_arena_board(p, line);
        streak_flavor(door, streak);
    } else {
        s.losses += 1;
        if (s.grudge < 1000) s.grudge += 25 + tier * 5;
        put_rival_state(&s);
        streak = get_streak(p);
        streak = streak <= 0 ? streak - 1 : -1;
        set_streak(p, streak);
        snprintf(line, sizeof(line), "%s was beaten by %s in a tier %d wager fight.", p->name, s.rival, tier);
        write_arena_board(p, line);
        streak_flavor(door, streak);
    }
    pause_enter();
}

void rdq3_named_rival_encounter(Door32 *door, Player *p) {
    RivalState s = get_rival_state(p);
    char line[256];
    int event = roll(1, 4);
    rdq3_maybe_show_menu_art("pvp");
    if (!rdq3_menu_art_available("pvp"))
        rdq3_section_title(door, "Named Rival Encounter");
    switch (event) {
        case 1:
            snprintf(line, sizeof(line), "%s publicly mocks your last battle and promises worse to come.", s.rival);
            rdq3_warn(door, line);
            break;
        case 2:
            snprintf(line, sizeof(line), "%s sends a sealed challenge card to your table.", s.rival);
            rdq3_notice(door, line);
            break;
        case 3:
            snprintf(line, sizeof(line), "%s has paid to spread ugly rumors about you around town.", s.rival);
            rdq3_warn(door, line);
            break;
        default:
            snprintf(line, sizeof(line), "%s watches from the shadows, measuring your weakness.", s.rival);
            rdq3_notice(door, line);
            break;
    }
    if (s.grudge < 1000) s.grudge += 10;
    put_rival_state(&s);
    pause_enter();
}
