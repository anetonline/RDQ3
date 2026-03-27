#include "../include/rdq3.h"

#define LEGACY_STATE_FILE    DATA_DIR "/legacy_state.dat"
#define LEGACY_LOG_FILE      DATA_DIR "/legacy_log.txt"
#define TERRITORY_STATE_FILE DATA_DIR "/territory_state.dat"
#define TERRITORY_LOG_FILE   DATA_DIR "/territory_log.txt"
#define NETWORK_SEASON_FILE  DATA_DIR "/network_seasons.txt"

typedef struct {
    char player[PLAYER_NAME_LEN];
    char heir[32];
    uint32_t children;
    uint32_t legacy_points;
    uint32_t inheritance_fund;
    uint32_t family_rank;
} LegacyState;

typedef struct {
    uint32_t crown_land;
    uint32_t guild_land;
    uint32_t underworld_land;
    uint32_t wild_land;
    uint32_t season_id;
} TerritoryState;

static const char *heir_names[] = {
    "Alden", "Serah", "Corin", "Lyra", "Mira", "Darian"
};

static const char *season_titles[] = {
    "Season of Banners",
    "Season of Ash",
    "Season of Wolves",
    "Season of Crowns"
};

static void append_line_local(const char *path, const char *line) {
    FILE *fp = fopen(path, "a");
    if (!fp) return;
    fprintf(fp, "%s\n", line);
    fclose(fp);
}

static int load_legacy(LegacyState *buf, int max) {
    FILE *fp = fopen(LEGACY_STATE_FILE, "rb");
    int n = 0;
    if (!fp) return 0;
    while (n < max && fread(&buf[n], sizeof(LegacyState), 1, fp) == 1) n++;
    fclose(fp);
    return n;
}

static void save_legacy(LegacyState *buf, int n) {
    FILE *fp = fopen(LEGACY_STATE_FILE, "wb");
    if (!fp) return;
    fwrite(buf, sizeof(LegacyState), (size_t)n, fp);
    fclose(fp);
}

static LegacyState get_legacy_state(Player *p) {
    LegacyState rows[256], s;
    int n = load_legacy(rows, 256), i;
    memset(&s, 0, sizeof(s));
    snprintf(s.player, sizeof(s.player), "%s", p->name);
    for (i = 0; i < n; ++i)
        if (strcasecmp(rows[i].player, p->name) == 0)
            return rows[i];
    return s;
}

static void put_legacy_state(const LegacyState *s) {
    LegacyState rows[256];
    int n = load_legacy(rows, 256), i;
    for (i = 0; i < n; ++i) {
        if (strcasecmp(rows[i].player, s->player) == 0) {
            rows[i] = *s;
            save_legacy(rows, n);
            return;
        }
    }
    if (n < 256) {
        rows[n++] = *s;
        save_legacy(rows, n);
    }
}

static TerritoryState get_territory_state(void) {
    TerritoryState s;
    FILE *fp = fopen(TERRITORY_STATE_FILE, "rb");
    memset(&s, 0, sizeof(s));
    s.crown_land = 25;
    s.guild_land = 25;
    s.underworld_land = 25;
    s.wild_land = 25;
    if (!fp) return s;
    fread(&s, sizeof(s), 1, fp);
    fclose(fp);
    return s;
}

static void put_territory_state(const TerritoryState *s) {
    FILE *fp = fopen(TERRITORY_STATE_FILE, "wb");
    if (!fp) return;
    fwrite(s, sizeof(*s), 1, fp);
    fclose(fp);
}

void rdq3_show_legacy_board(Door32 *door, Player *p) {
    LegacyState s = get_legacy_state(p);
    char line[64];
    rdq3_maybe_show_menu_art("inn");
    if (!rdq3_menu_art_available("inn"))
        rdq3_section_title(door, "Lineage & Legacy");
    rdq3_info_line(door, "Heir: ", s.heir[0] ? s.heir : "None");
    snprintf(line, sizeof(line), "%u", s.children); rdq3_info_line(door, "Children: ", line);
    snprintf(line, sizeof(line), "%u", s.legacy_points); rdq3_info_line(door, "Legacy: ", line);
    snprintf(line, sizeof(line), "%u", s.inheritance_fund); rdq3_info_line(door, "Inheritance Fund: ", line);
    snprintf(line, sizeof(line), "%u", s.family_rank); rdq3_info_line(door, "Family Rank: ", line);
    pause_enter();
}

void rdq3_run_family_event(Door32 *door, Player *p) {
    LegacyState s = get_legacy_state(p);
    char line[256];
    int e = roll(1, 4);
    rdq3_maybe_show_menu_art("inn");
    if (!rdq3_menu_art_available("inn"))
        rdq3_section_title(door, "Family Event");
    switch (e) {
        case 1:
            if (!s.heir[0]) snprintf(s.heir, sizeof(s.heir), "%s", heir_names[roll(0, 5)]);
            s.children += 1;
            s.legacy_points += 8;
            rdq3_notice(door, "Your house grows. A new child is welcomed with celebration.");
            snprintf(line, sizeof(line), "%s welcomed a child into the family line", p->name);
            break;
        case 2:
            s.inheritance_fund += 100;
            rdq3_notice(door, "You quietly move coin into the family inheritance chest.");
            snprintf(line, sizeof(line), "%s strengthened the inheritance fund", p->name);
            break;
        case 3:
            s.family_rank += 1;
            s.legacy_points += 5;
            rdq3_notice(door, "Your family name rises in status among the town's old houses.");
            snprintf(line, sizeof(line), "%s raised the standing of the family line", p->name);
            break;
        default:
            p->exp += 35;
            s.legacy_points += 4;
            save_player(p);
            rdq3_notice(door, "An elder passes on hard-won advice to your line.");
            snprintf(line, sizeof(line), "%s received ancestral counsel that strengthened the lineage", p->name);
            break;
    }
    put_legacy_state(&s);
    append_line_local(LEGACY_LOG_FILE, line);
    pause_enter();
}

void rdq3_run_inheritance_action(Door32 *door, Player *p) {
    LegacyState s = get_legacy_state(p);
    uint32_t deposit = p->gold >= 50 ? 50 : p->gold;
    if (deposit == 0) {
        rdq3_warn(door, "You have no gold to set aside.");
        pause_enter();
        return;
    }
    p->gold -= deposit;
    s.inheritance_fund += deposit;
    s.legacy_points += 2;
    save_player(p);
    put_legacy_state(&s);
    append_line_local(LEGACY_LOG_FILE, "A family inheritance fund was increased.");
    rdq3_notice(door, "Gold is secured for the next generation.");
    pause_enter();
}

void rdq3_show_legacy_log(Door32 *door) {
    FILE *fp = fopen(LEGACY_LOG_FILE, "r");
    char line[256];
    rdq3_maybe_show_menu_art("inn");
    if (!rdq3_menu_art_available("inn"))
        rdq3_section_title(door, "Legacy Log");
    if (!fp) {
        rdq3_warn(door, "No legacy events recorded yet.");
        pause_enter();
        return;
    }
    while (fgets(line, sizeof(line), fp)) dout(door, line);
    fclose(fp);
    pause_enter();
}

void rdq3_show_territory_board(Door32 *door) {
    TerritoryState s = get_territory_state();
    char line[64];
    rdq3_maybe_show_menu_art("world");
    if (!rdq3_menu_art_available("world"))
        rdq3_section_title(door, "Faction Territory Control");
    snprintf(line, sizeof(line), "%u%%", s.crown_land); rdq3_info_line(door, "Crown Land: ", line);
    snprintf(line, sizeof(line), "%u%%", s.guild_land); rdq3_info_line(door, "Guild Land: ", line);
    snprintf(line, sizeof(line), "%u%%", s.underworld_land); rdq3_info_line(door, "Underworld Land: ", line);
    snprintf(line, sizeof(line), "%u%%", s.wild_land); rdq3_info_line(door, "Wild Land: ", line);
    rdq3_info_line(door, "Network Season: ", season_titles[s.season_id % 4]);
    pause_enter();
}

static void normalize_territory(TerritoryState *s) {
    uint32_t total = s->crown_land + s->guild_land + s->underworld_land + s->wild_land;
    if (total == 100) return;
    if (total == 0) {
        s->crown_land = s->guild_land = s->underworld_land = s->wild_land = 25;
        return;
    }
    s->crown_land = (s->crown_land * 100) / total;
    s->guild_land = (s->guild_land * 100) / total;
    s->underworld_land = (s->underworld_land * 100) / total;
    s->wild_land = 100 - s->crown_land - s->guild_land - s->underworld_land;
}

void rdq3_run_conquest_event(Door32 *door, Player *p) {
    TerritoryState s = get_territory_state();
    char line[256];
    int e = roll(1, 4);
    rdq3_maybe_show_menu_art("world");
    if (!rdq3_menu_art_available("world"))
        rdq3_section_title(door, "Kingdom Conquest");
    switch (e) {
        case 1:
            s.crown_land += 4; if (s.wild_land > 3) s.wild_land -= 4;
            rdq3_notice(door, "Royal banners reclaim a stretch of dangerous frontier.");
            snprintf(line, sizeof(line), "%s witnessed the Crown reclaim frontier land", p->name);
            break;
        case 2:
            s.guild_land += 4; if (s.crown_land > 3) s.crown_land -= 4;
            rdq3_notice(door, "Guild companies fortify trade roads and tighten their grip.");
            snprintf(line, sizeof(line), "%s saw guild companies seize more trade territory", p->name);
            break;
        case 3:
            s.underworld_land += 4; if (s.guild_land > 3) s.guild_land -= 4;
            rdq3_warn(door, "Shadow networks take entire districts after dark.");
            snprintf(line, sizeof(line), "%s heard that the underworld expanded its district control", p->name);
            break;
        default:
            s.wild_land += 4; if (s.crown_land > 3) s.crown_land -= 4;
            rdq3_warn(door, "Monster-haunted wilderness swallows settled land again.");
            snprintf(line, sizeof(line), "%s saw the wilderness reclaim settled ground", p->name);
            break;
    }
    normalize_territory(&s);
    put_territory_state(&s);
    append_line_local(TERRITORY_LOG_FILE, line);
    pause_enter();
}

void rdq3_advance_network_season(Door32 *door) {
    TerritoryState s = get_territory_state();
    char line[256];
    s.season_id = (s.season_id + 1) % 4;
    put_territory_state(&s);
    snprintf(line, sizeof(line), "The network turns into %s.", season_titles[s.season_id]);
    append_line_local(NETWORK_SEASON_FILE, line);
    rdq3_notice(door, line);
    pause_enter();
}

void rdq3_show_territory_log(Door32 *door) {
    FILE *fp = fopen(TERRITORY_LOG_FILE, "r");
    char line[256];
    rdq3_maybe_show_menu_art("world");
    if (!rdq3_menu_art_available("world"))
        rdq3_section_title(door, "Territory Log");
    if (!fp) {
        rdq3_warn(door, "No conquest events recorded yet.");
        pause_enter();
        return;
    }
    while (fgets(line, sizeof(line), fp)) dout(door, line);
    fclose(fp);
    pause_enter();
}

void rdq3_show_network_seasons(Door32 *door) {
    FILE *fp = fopen(NETWORK_SEASON_FILE, "r");
    char line[256];
    rdq3_maybe_show_menu_art("world");
    if (!rdq3_menu_art_available("world"))
        rdq3_section_title(door, "Network Seasons");
    if (!fp) {
        rdq3_warn(door, "No network seasons have been recorded yet.");
        pause_enter();
        return;
    }
    while (fgets(line, sizeof(line), fp)) dout(door, line);
    fclose(fp);
    pause_enter();
}
