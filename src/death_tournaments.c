#include "../include/rdq3.h"

#define DEATH_STATE_FILE      DATA_DIR "/death_state.dat"
#define GRAVEYARD_FILE        DATA_DIR "/graveyard.txt"
#define REBIRTH_LOG_FILE      DATA_DIR "/rebirth_log.txt"
#define TOURNAMENT_FILE       DATA_DIR "/tournament_state.dat"
#define TOURNAMENT_LOG_FILE   DATA_DIR "/tournament_log.txt"
#define LADDER_LOG_FILE       DATA_DIR "/seasonal_ladders.txt"
#define CHAMPIONS_FILE        DATA_DIR "/championships.txt"

typedef struct {
    char player[PLAYER_NAME_LEN];
    uint32_t deaths;
    uint32_t rebirths;
    uint32_t last_loss_gold;
    uint32_t last_loss_level;
} DeathState;

typedef struct {
    char player[PLAYER_NAME_LEN];
    uint32_t points;
    uint32_t wins;
    uint32_t losses;
    uint32_t crowns;
} TournamentState;

static void append_line_local(const char *path, const char *line) {
    FILE *fp = fopen(path, "a");
    if (!fp) return;
    fprintf(fp, "%s\n", line);
    fclose(fp);
}

static int load_deaths(DeathState *buf, int max) {
    FILE *fp = fopen(DEATH_STATE_FILE, "rb");
    int n = 0;
    if (!fp) return 0;
    while (n < max && fread(&buf[n], sizeof(DeathState), 1, fp) == 1) n++;
    fclose(fp);
    return n;
}

static void save_deaths(DeathState *buf, int n) {
    FILE *fp = fopen(DEATH_STATE_FILE, "wb");
    if (!fp) return;
    fwrite(buf, sizeof(DeathState), (size_t)n, fp);
    fclose(fp);
}

static DeathState get_death_state(Player *p) {
    DeathState rows[256], s;
    int n = load_deaths(rows, 256), i;
    memset(&s, 0, sizeof(s));
    snprintf(s.player, sizeof(s.player), "%s", p->name);
    for (i = 0; i < n; ++i)
        if (strcasecmp(rows[i].player, p->name) == 0)
            return rows[i];
    return s;
}

static void put_death_state(const DeathState *s) {
    DeathState rows[256];
    int n = load_deaths(rows, 256), i;
    for (i = 0; i < n; ++i) {
        if (strcasecmp(rows[i].player, s->player) == 0) {
            rows[i] = *s;
            save_deaths(rows, n);
            return;
        }
    }
    if (n < 256) {
        rows[n++] = *s;
        save_deaths(rows, n);
    }
}

static int load_tournaments(TournamentState *buf, int max) {
    FILE *fp = fopen(TOURNAMENT_FILE, "rb");
    int n = 0;
    if (!fp) return 0;
    while (n < max && fread(&buf[n], sizeof(TournamentState), 1, fp) == 1) n++;
    fclose(fp);
    return n;
}

static void save_tournaments(TournamentState *buf, int n) {
    FILE *fp = fopen(TOURNAMENT_FILE, "wb");
    if (!fp) return;
    fwrite(buf, sizeof(TournamentState), (size_t)n, fp);
    fclose(fp);
}

static TournamentState get_tournament_state(Player *p) {
    TournamentState rows[256], s;
    int n = load_tournaments(rows, 256), i;
    memset(&s, 0, sizeof(s));
    snprintf(s.player, sizeof(s.player), "%s", p->name);
    for (i = 0; i < n; ++i)
        if (strcasecmp(rows[i].player, p->name) == 0)
            return rows[i];
    return s;
}

static void put_tournament_state(const TournamentState *s) {
    TournamentState rows[256];
    int n = load_tournaments(rows, 256), i;
    for (i = 0; i < n; ++i) {
        if (strcasecmp(rows[i].player, s->player) == 0) {
            rows[i] = *s;
            save_tournaments(rows, n);
            return;
        }
    }
    if (n < 256) {
        rows[n++] = *s;
        save_tournaments(rows, n);
    }
}

static void show_file_or_msg(Door32 *door, const char *title, const char *path, const char *msg, const char *art) {
    FILE *fp = fopen(path, "r");
    char line[256];
    rdq3_maybe_show_menu_art(art);
    if (!rdq3_menu_art_available(art))
        rdq3_section_title(door, title);
    if (!fp) {
        rdq3_warn(door, msg);
        pause_enter();
        return;
    }
    while (fgets(line, sizeof(line), fp)) dout(door, line);
    fclose(fp);
    pause_enter();
}

void rdq3_show_graveyard(Door32 *door) {
    show_file_or_msg(door, "Graveyard", GRAVEYARD_FILE, "The graveyard is still empty.", "dungeon");
}

void rdq3_show_rebirth_log(Door32 *door) {
    show_file_or_msg(door, "Rebirth Log", REBIRTH_LOG_FILE, "No rebirths have been recorded yet.", "dungeon");
}

void rdq3_record_death_and_rebirth(Door32 *door, Player *p, const char *cause) {
    DeathState d = get_death_state(p);
    char line[256];
    uint32_t lost_gold = p->gold / 2;
    uint32_t old_level = p->level;
    d.deaths += 1;
    d.last_loss_gold = lost_gold;
    d.last_loss_level = old_level;
    p->gold -= lost_gold;
    if (p->level > 1) p->level -= 1;
    p->hp = p->max_hp;
    save_player(p);
    put_death_state(&d);
    snprintf(line, sizeof(line), "%s fell in battle: %s", p->name, cause ? cause : "unknown cause");
    append_line_local(GRAVEYARD_FILE, line);
    rdq3_warn(door, "Death claims you... but not forever.");
    pause_enter();
}

void rdq3_run_rebirth(Door32 *door, Player *p) {
    DeathState d = get_death_state(p);
    char line[256];
    if (d.deaths == 0) {
        rdq3_warn(door, "You have not yet suffered a death worthy of rebirth.");
        pause_enter();
        return;
    }
    d.rebirths += 1;
    p->hp = p->max_hp;
    p->str += 1;
    p->agi += 1;
    p->intel += 1;
    p->exp += 100;
    save_player(p);
    put_death_state(&d);
    snprintf(line, sizeof(line), "%s underwent rebirth and returned stronger than before", p->name);
    append_line_local(REBIRTH_LOG_FILE, line);
    rdq3_notice(door, "You rise again, harder and wiser than before.");
    pause_enter();
}

void rdq3_run_heir_succession(Door32 *door, Player *p) {
    char line[256];
    snprintf(line, sizeof(line), "%s's heir was recognized as the next bearer of the family line", p->name);
    append_line_local(REBIRTH_LOG_FILE, line);
    p->exp += 50;
    save_player(p);
    rdq3_notice(door, "Your family line endures through heir succession.");
    pause_enter();
}

void rdq3_show_tournament_board(Door32 *door) {
    TournamentState rows[256], tmp;
    int n = load_tournaments(rows, 256), i, j;
    rdq3_maybe_show_menu_art("pvp");
    if (!rdq3_menu_art_available("pvp"))
        rdq3_section_title(door, "Network Tournament Board");
    if (n == 0) {
        rdq3_warn(door, "No tournament standings yet.");
        pause_enter();
        return;
    }
    for (i = 0; i < n; ++i)
        for (j = i + 1; j < n; ++j)
            if (rows[j].points > rows[i].points) {
                tmp = rows[i]; rows[i] = rows[j]; rows[j] = tmp;
            }
    for (i = 0; i < n; ++i)
        doutf(door, "%2d. %-20s Pts:%-4u W:%-3u L:%-3u Crowns:%-3u\n",
              i + 1, rows[i].player, rows[i].points, rows[i].wins, rows[i].losses, rows[i].crowns);
    pause_enter();
}

void rdq3_run_tournament_match(Door32 *door, Player *p) {
    TournamentState t = get_tournament_state(p);
    char line[256];
    rdq3_notice(door, "The seasonal tournament horn sounds across the boards.");
    if (rdq3_combat_encounter(door, p, "Tournament Champion", 60 + p->level * 5, 7 + p->level, 120, 100, 0) > 0) {
        t.points += 12;
        t.wins += 1;
        if ((t.wins % 5) == 0) t.crowns += 1;
        snprintf(line, sizeof(line), "%s won a network tournament match", p->name);
    } else {
        t.points += 3;
        t.losses += 1;
        snprintf(line, sizeof(line), "%s lost a network tournament match but stayed in the ladder", p->name);
    }
    put_tournament_state(&t);
    append_line_local(TOURNAMENT_LOG_FILE, line);
    pause_enter();
}

void rdq3_show_tournament_log(Door32 *door) {
    show_file_or_msg(door, "Tournament Log", TOURNAMENT_LOG_FILE, "No tournament matches recorded yet.", "pvp");
}

void rdq3_advance_seasonal_ladder(Door32 *door) {
    append_line_local(LADDER_LOG_FILE, "The seasonal ladder advanced and rankings tightened across the boards.");
    rdq3_notice(door, "The seasonal ladder advances.");
    pause_enter();
}

void rdq3_show_ladder_log(Door32 *door) {
    show_file_or_msg(door, "Seasonal Ladder", LADDER_LOG_FILE, "No ladder changes have been recorded yet.", "pvp");
}

void rdq3_crown_board_champion(Door32 *door, Player *p) {
    TournamentState t = get_tournament_state(p);
    char line[256];
    t.crowns += 1;
    t.points += 20;
    put_tournament_state(&t);
    snprintf(line, sizeof(line), "%s was crowned a board-wide champion", p->name);
    append_line_local(CHAMPIONS_FILE, line);
    rdq3_notice(door, "A crown is placed upon your name across the boards.");
    pause_enter();
}

void rdq3_show_champions(Door32 *door) {
    show_file_or_msg(door, "Board-wide Champions", CHAMPIONS_FILE, "No champions have been crowned yet.", "pvp");
}
