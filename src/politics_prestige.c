#include "../include/rdq3.h"

#define FACTION_FILE       DATA_DIR "/faction_state.dat"
#define HOUSING_FILE       DATA_DIR "/housing_state.dat"
#define GUILD_POLITICS_LOG DATA_DIR "/guild_politics.txt"
#define PRESTIGE_LOG       DATA_DIR "/prestige_log.txt"
#define LODGING_LOG        DATA_DIR "/lodging_log.txt"

typedef struct {
    char player[PLAYER_NAME_LEN];
    int32_t crown_rep;
    int32_t guild_rep;
    int32_t underworld_rep;
    uint32_t intrigue_wins;
} FactionState;

typedef struct {
    char player[PLAYER_NAME_LEN];
    uint32_t room_tier;
    uint32_t prestige;
} HousingState;

static void append_line_local(const char *path, const char *line) {
    FILE *fp = fopen(path, "a");
    if (!fp) return;
    fprintf(fp, "%s\n", line);
    fclose(fp);
}

static int load_factions(FactionState *buf, int max) {
    FILE *fp = fopen(FACTION_FILE, "rb");
    int n = 0;
    if (!fp) return 0;
    while (n < max && fread(&buf[n], sizeof(FactionState), 1, fp) == 1) n++;
    fclose(fp);
    return n;
}

static void save_factions(FactionState *buf, int n) {
    FILE *fp = fopen(FACTION_FILE, "wb");
    if (!fp) return;
    fwrite(buf, sizeof(FactionState), (size_t)n, fp);
    fclose(fp);
}

static FactionState get_faction_state(Player *p) {
    FactionState rows[256], s;
    int n = load_factions(rows, 256), i;
    memset(&s, 0, sizeof(s));
    snprintf(s.player, sizeof(s.player), "%s", p->name);
    for (i = 0; i < n; ++i)
        if (strcasecmp(rows[i].player, p->name) == 0)
            return rows[i];
    return s;
}

static void put_faction_state(const FactionState *s) {
    FactionState rows[256];
    int n = load_factions(rows, 256), i;
    for (i = 0; i < n; ++i) {
        if (strcasecmp(rows[i].player, s->player) == 0) {
            rows[i] = *s;
            save_factions(rows, n);
            return;
        }
    }
    if (n < 256) {
        rows[n++] = *s;
        save_factions(rows, n);
    }
}

static int load_housing(HousingState *buf, int max) {
    FILE *fp = fopen(HOUSING_FILE, "rb");
    int n = 0;
    if (!fp) return 0;
    while (n < max && fread(&buf[n], sizeof(HousingState), 1, fp) == 1) n++;
    fclose(fp);
    return n;
}

static void save_housing(HousingState *buf, int n) {
    FILE *fp = fopen(HOUSING_FILE, "wb");
    if (!fp) return;
    fwrite(buf, sizeof(HousingState), (size_t)n, fp);
    fclose(fp);
}

static HousingState get_housing_state(Player *p) {
    HousingState rows[256], s;
    int n = load_housing(rows, 256), i;
    memset(&s, 0, sizeof(s));
    snprintf(s.player, sizeof(s.player), "%s", p->name);
    for (i = 0; i < n; ++i)
        if (strcasecmp(rows[i].player, p->name) == 0)
            return rows[i];
    return s;
}

static void put_housing_state(const HousingState *s) {
    HousingState rows[256];
    int n = load_housing(rows, 256), i;
    for (i = 0; i < n; ++i) {
        if (strcasecmp(rows[i].player, s->player) == 0) {
            rows[i] = *s;
            save_housing(rows, n);
            return;
        }
    }
    if (n < 256) {
        rows[n++] = *s;
        save_housing(rows, n);
    }
}

static void show_file_or_msg(Door32 *door, const char *title, const char *path, const char *msg) {
    FILE *fp = fopen(path, "r");
    char line[256];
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

void rdq3_show_faction_board(Door32 *door, Player *p) {
    FactionState s = get_faction_state(p);
    char line[64];
    rdq3_maybe_show_menu_art("guilds");
    if (!rdq3_menu_art_available("guilds"))
        rdq3_section_title(door, "Faction Pressure");
    snprintf(line, sizeof(line), "%d", s.crown_rep); rdq3_info_line(door, "Crown: ", line);
    snprintf(line, sizeof(line), "%d", s.guild_rep); rdq3_info_line(door, "Guild Bloc: ", line);
    snprintf(line, sizeof(line), "%d", s.underworld_rep); rdq3_info_line(door, "Underworld: ", line);
    snprintf(line, sizeof(line), "%u", s.intrigue_wins); rdq3_info_line(door, "Intrigue wins: ", line);
    pause_enter();
}

void rdq3_run_guild_politics(Door32 *door, Player *p) {
    FactionState s = get_faction_state(p);
    char buf[32], line[256];
    rdq3_maybe_show_menu_art("guilds");
    if (!rdq3_menu_art_available("guilds"))
        rdq3_section_title(door, "Guild Politics");
    rdq3_menu_item(door, 1, "Back the Crown");
    rdq3_menu_item(door, 2, "Back the Guild Bloc");
    rdq3_menu_item(door, 3, "Deal with the Underworld");
    rdq3_menu_item(door, 4, "Run intrigue play");
    rdq3_menu_item(door, 5, "Read politics log");
    rdq3_menu_item(door, 6, "Back");
    rdq3_menu_prompt(door);
    dinput(door, buf, sizeof(buf));
    switch (atoi(buf)) {
        case 1:
            s.crown_rep += 12; s.guild_rep -= 4;
            rdq3_notice(door, "You publicly align with royal order and stability.");
            snprintf(line, sizeof(line), "%s declared for the Crown in guild politics", p->name);
            append_line_local(GUILD_POLITICS_LOG, line);
            break;
        case 2:
            s.guild_rep += 12; s.crown_rep -= 3;
            rdq3_notice(door, "You throw your weight behind the guild bloc.");
            snprintf(line, sizeof(line), "%s shifted support toward the guild bloc", p->name);
            append_line_local(GUILD_POLITICS_LOG, line);
            break;
        case 3:
            s.underworld_rep += 12; s.crown_rep -= 5;
            rdq3_warn(door, "You make a quiet arrangement in the shadows.");
            snprintf(line, sizeof(line), "%s dealt with the underworld behind closed doors", p->name);
            append_line_local(GUILD_POLITICS_LOG, line);
            break;
        case 4:
            if (roll(1,100) <= 55) {
                s.intrigue_wins += 1;
                s.guild_rep += 6; s.crown_rep += 3;
                rdq3_notice(door, "Your intrigue play works. Alliances shift in your favor.");
                snprintf(line, sizeof(line), "%s won an intrigue play and bent factions to advantage", p->name);
            } else {
                s.underworld_rep += 4; s.crown_rep -= 2;
                rdq3_warn(door, "Your intrigue leaks, and now everyone suspects you.");
                snprintf(line, sizeof(line), "%s botched an intrigue play and drew suspicion", p->name);
            }
            append_line_local(GUILD_POLITICS_LOG, line);
            break;
        case 5:
            show_file_or_msg(door, "Guild Politics", GUILD_POLITICS_LOG, "No guild political moves logged yet.");
            return;
        case 6:
            return;
        default:
            rdq3_warn(door, "Invalid selection.");
            pause_enter();
            return;
    }
    put_faction_state(&s);
    pause_enter();
}

void rdq3_show_housing_status(Door32 *door, Player *p) {
    HousingState s = get_housing_state(p);
    char line[64];
    const char *tiers[] = {"No Room", "Cheap Room", "Private Room", "Suite", "Townhouse"};
    rdq3_maybe_show_menu_art("inn");
    if (!rdq3_menu_art_available("inn"))
        rdq3_section_title(door, "Lodging & Prestige");
    rdq3_info_line(door, "Lodging: ", tiers[s.room_tier <= 4 ? s.room_tier : 4]);
    snprintf(line, sizeof(line), "%u", s.prestige);
    rdq3_info_line(door, "Prestige: ", line);
    pause_enter();
}

void rdq3_run_lodging_upgrade(Door32 *door, Player *p) {
    HousingState s = get_housing_state(p);
    uint32_t cost;
    char line[256];
    if (s.room_tier >= 4) {
        rdq3_warn(door, "You already hold the best lodging in town.");
        pause_enter();
        return;
    }
    cost = 100 + (s.room_tier * 150);
    if (p->gold < cost) {
        rdq3_warn(door, "You cannot afford the upgrade.");
        pause_enter();
        return;
    }
    p->gold -= cost;
    s.room_tier += 1;
    s.prestige += 10 + s.room_tier * 5;
    put_housing_state(&s);
    save_player(p);
    snprintf(line, sizeof(line), "%s upgraded lodging to tier %u", p->name, s.room_tier);
    append_line_local(LODGING_LOG, line);
    rdq3_notice(door, "Your place in town has improved.");
    pause_enter();
}

void rdq3_run_prestige_action(Door32 *door, Player *p) {
    HousingState s = get_housing_state(p);
    char line[256];
    int e = roll(1,4);
    switch (e) {
        case 1:
            s.prestige += 8;
            rdq3_notice(door, "You host a polished supper and the town notices.");
            snprintf(line, sizeof(line), "%s hosted a fashionable supper and gained prestige", p->name);
            break;
        case 2:
            s.prestige += 5;
            p->gold = p->gold > 20 ? p->gold - 20 : 0;
            rdq3_notice(door, "You commission a banner and sign over your room.");
            snprintf(line, sizeof(line), "%s commissioned heraldic decor for lodging prestige", p->name);
            break;
        case 3:
            s.prestige += 12;
            rdq3_notice(door, "A celebrated bard performs in your room and spreads your fame.");
            snprintf(line, sizeof(line), "%s hired a bard and gained social prestige", p->name);
            break;
        default:
            s.prestige += 4;
            rdq3_notice(door, "Travelers now ask for your room by reputation alone.");
            snprintf(line, sizeof(line), "%s became a known name in local lodging circles", p->name);
            break;
    }
    put_housing_state(&s);
    save_player(p);
    append_line_local(PRESTIGE_LOG, line);
    pause_enter();
}

void rdq3_show_prestige_log(Door32 *door) {
    show_file_or_msg(door, "Prestige Log", PRESTIGE_LOG, "No prestige events have been recorded yet.");
}

void rdq3_show_lodging_log(Door32 *door) {
    show_file_or_msg(door, "Lodging Log", LODGING_LOG, "No lodging upgrades have been recorded yet.");
}
