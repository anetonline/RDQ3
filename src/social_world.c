#include "../include/rdq3.h"

#define SOCIAL_STATE_FILE   DATA_DIR "/social_state.dat"
#define SOCIAL_LOG_FILE     DATA_DIR "/social_drama.txt"
#define COMPANION_LOG_FILE  DATA_DIR "/companions.txt"
#define WAR_LOG_FILE        DATA_DIR "/kingdom_war.txt"
#define SEASON_LOG_FILE     DATA_DIR "/seasonal_events.txt"
#define CRISIS_LOG_FILE     DATA_DIR "/network_crises.txt"

typedef struct {
    char player[PLAYER_NAME_LEN];
    char spouse[32];
    char companion[32];
    uint32_t social_rank;
    uint32_t marriage_state;
    uint32_t companion_rank;
    uint32_t war_favor;
} SocialState;

static const char *spouse_names[] = {
    "Elira", "Maren", "Selene", "Corwin", "Talia", "Rowan"
};

static const char *companion_names[] = {
    "Bram the Bold", "Nyx of the Lantern", "Sister Vale", "Kestrel", "Old Garron", "Vexa"
};

static const char *season_names[] = {
    "Harvest Week", "Wolf Moon", "Ashfall", "Stormtide"
};

static void append_line_local(const char *path, const char *line) {
    FILE *fp = fopen(path, "a");
    if (!fp) return;
    fprintf(fp, "%s\n", line);
    fclose(fp);
}

static int load_social(SocialState *buf, int max) {
    FILE *fp = fopen(SOCIAL_STATE_FILE, "rb");
    int n = 0;
    if (!fp) return 0;
    while (n < max && fread(&buf[n], sizeof(SocialState), 1, fp) == 1) n++;
    fclose(fp);
    return n;
}

static void save_social(SocialState *buf, int n) {
    FILE *fp = fopen(SOCIAL_STATE_FILE, "wb");
    if (!fp) return;
    fwrite(buf, sizeof(SocialState), (size_t)n, fp);
    fclose(fp);
}

static SocialState get_social_state(Player *p) {
    SocialState rows[256], s;
    int n = load_social(rows, 256), i;
    memset(&s, 0, sizeof(s));
    snprintf(s.player, sizeof(s.player), "%s", p->name);
    for (i = 0; i < n; ++i)
        if (strcasecmp(rows[i].player, p->name) == 0)
            return rows[i];
    return s;
}

static void put_social_state(const SocialState *s) {
    SocialState rows[256];
    int n = load_social(rows, 256), i;
    for (i = 0; i < n; ++i) {
        if (strcasecmp(rows[i].player, s->player) == 0) {
            rows[i] = *s;
            save_social(rows, n);
            return;
        }
    }
    if (n < 256) {
        rows[n++] = *s;
        save_social(rows, n);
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

void rdq3_show_social_board(Door32 *door, Player *p) {
    SocialState s = get_social_state(p);
    char line[64];
    rdq3_maybe_show_menu_art("inn");
    if (!rdq3_menu_art_available("inn"))
        rdq3_section_title(door, "Social Standing");
    rdq3_info_line(door, "Spouse: ", s.marriage_state ? s.spouse : "None");
    rdq3_info_line(door, "Companion: ", s.companion_rank ? s.companion : "None");
    snprintf(line, sizeof(line), "%u", s.social_rank);
    rdq3_info_line(door, "Social Rank: ", line);
    snprintf(line, sizeof(line), "%u", s.companion_rank);
    rdq3_info_line(door, "Companion Rank: ", line);
    snprintf(line, sizeof(line), "%u", s.war_favor);
    rdq3_info_line(door, "War Favor: ", line);
    pause_enter();
}

void rdq3_run_courtship(Door32 *door, Player *p) {
    SocialState s = get_social_state(p);
    char line[256];
    if (s.marriage_state) {
        rdq3_warn(door, "You are already married.");
        pause_enter();
        return;
    }
    snprintf(s.spouse, sizeof(s.spouse), "%s", spouse_names[roll(0, 5)]);
    s.marriage_state = 1;
    s.social_rank += 10;
    p->exp += 40;
    save_player(p);
    put_social_state(&s);
    snprintf(line, sizeof(line), "%s married %s in a widely discussed town ceremony", p->name, s.spouse);
    append_line_local(SOCIAL_LOG_FILE, line);
    rdq3_notice(door, "A courtship becomes a celebrated marriage.");
    pause_enter();
}

void rdq3_recruit_companion(Door32 *door, Player *p) {
    SocialState s = get_social_state(p);
    char line[256];
    if (s.companion_rank) {
        rdq3_warn(door, "A companion already travels under your banner.");
        pause_enter();
        return;
    }
    snprintf(s.companion, sizeof(s.companion), "%s", companion_names[roll(0, 5)]);
    s.companion_rank = 1;
    p->exp += 25;
    save_player(p);
    put_social_state(&s);
    snprintf(line, sizeof(line), "%s recruited %s as a companion", p->name, s.companion);
    append_line_local(COMPANION_LOG_FILE, line);
    rdq3_notice(door, "A loyal companion joins your cause.");
    pause_enter();
}

void rdq3_companion_adventure(Door32 *door, Player *p) {
    SocialState s = get_social_state(p);
    char line[256];
    if (!s.companion_rank) {
        rdq3_warn(door, "You have no companion to send or guide.");
        pause_enter();
        return;
    }
    if (roll(1, 100) <= 65) {
        s.companion_rank += 1;
        p->gold += 60;
        p->exp += 35;
        snprintf(line, sizeof(line), "%s and %s returned from a successful side adventure", p->name, s.companion);
        rdq3_notice(door, "Your companion proves valuable in a side adventure.");
    } else {
        p->hp = p->hp > 8 ? p->hp - 8 : 1;
        snprintf(line, sizeof(line), "%s and %s barely escaped a disastrous side adventure", p->name, s.companion);
        rdq3_warn(door, "The adventure goes poorly, but you both limp home alive.");
    }
    save_player(p);
    put_social_state(&s);
    append_line_local(COMPANION_LOG_FILE, line);
    pause_enter();
}

void rdq3_social_drama_event(Door32 *door, Player *p) {
    SocialState s = get_social_state(p);
    char line[256];
    int e = roll(1, 6);
    rdq3_maybe_show_menu_art("tavern");
    if (!rdq3_menu_art_available("tavern"))
        rdq3_section_title(door, "Social Drama");
    switch (e) {
        case 1:
            rdq3_notice(door, "A public scandal names three heroes and somehow your name is among them.");
            s.social_rank += 2;
            snprintf(line, sizeof(line), "%s was dragged into a public scandal and loved the attention", p->name);
            break;
        case 2:
            rdq3_warn(door, "Your rival spreads ugly gossip at the tavern, souring the room.");
            s.social_rank = s.social_rank > 1 ? s.social_rank - 1 : 0;
            snprintf(line, sizeof(line), "%s was targeted by tavern gossip from a rival", p->name);
            break;
        case 3:
            rdq3_notice(door, "A bard turns your last exploit into a flattering song.");
            s.social_rank += 4;
            snprintf(line, sizeof(line), "%s became the subject of a popular tavern song", p->name);
            break;
        case 4:
            rdq3_warn(door, "A jealous courtier questions your rise and whispers spread fast.");
            snprintf(line, sizeof(line), "%s drew envy from the local court circle", p->name);
            break;
        case 5:
            rdq3_notice(door, "A wealthy patron sends wine to your table and asks for future favor.");
            s.social_rank += 3;
            snprintf(line, sizeof(line), "%s gained a wealthy patron in town society", p->name);
            break;
        default:
            rdq3_notice(door, "A wedding feast, duel, and broken promise fill the town with talk all night.");
            s.social_rank += 1;
            snprintf(line, sizeof(line), "%s spent the night in the middle of town gossip and intrigue", p->name);
            break;
    }
    put_social_state(&s);
    append_line_local(SOCIAL_LOG_FILE, line);
    pause_enter();
}

void rdq3_show_social_log(Door32 *door) {
    show_file_or_msg(door, "Social Drama", SOCIAL_LOG_FILE, "No social drama has been recorded yet.", "tavern");
}

void rdq3_show_companion_log(Door32 *door) {
    show_file_or_msg(door, "Companions", COMPANION_LOG_FILE, "No companion deeds have been recorded yet.", "inn");
}

void rdq3_run_kingdom_war_event(Door32 *door, Player *p) {
    SocialState s = get_social_state(p);
    char line[256];
    int e = roll(1, 5);
    rdq3_maybe_show_menu_art("world");
    if (!rdq3_menu_art_available("world"))
        rdq3_section_title(door, "Kingdom War");
    switch (e) {
        case 1:
            rdq3_notice(door, "Border skirmishes erupt and mercenary banners flood the roads.");
            s.war_favor += 5;
            snprintf(line, sizeof(line), "%s earned war favor during border skirmish chaos", p->name);
            break;
        case 2:
            rdq3_warn(door, "A levy call drains the town of guards and raises tensions everywhere.");
            s.war_favor += 2;
            snprintf(line, sizeof(line), "%s watched the town stripped by a levy call", p->name);
            break;
        case 3:
            rdq3_notice(door, "A victory courier arrives and the whole city drinks to the kingdom.");
            s.war_favor += 7;
            snprintf(line, sizeof(line), "%s celebrated a kingdom victory with the city", p->name);
            break;
        case 4:
            rdq3_warn(door, "Refugees crowd the gates with stories of fire and shattered keeps.");
            s.war_favor += 3;
            snprintf(line, sizeof(line), "%s heard grim stories from war refugees at the gates", p->name);
            break;
        default:
            rdq3_notice(door, "A noble calls for champions to restore the realm's honor in open war.");
            s.war_favor += 6;
            snprintf(line, sizeof(line), "%s was named among those fit to answer the kingdom's war call", p->name);
            break;
    }
    put_social_state(&s);
    append_line_local(WAR_LOG_FILE, line);
    pause_enter();
}

void rdq3_run_seasonal_event(Door32 *door, Player *p) {
    char line[256];
    const char *season = season_names[roll(0, 3)];
    rdq3_maybe_show_menu_art("world");
    if (!rdq3_menu_art_available("world"))
        rdq3_section_title(door, "Seasonal Event");
    if (strcmp(season, "Harvest Week") == 0) {
        p->gold += 50;
        rdq3_notice(door, "Harvest Week fills the town with contests, feasts, and easy spending.");
    } else if (strcmp(season, "Wolf Moon") == 0) {
        p->exp += 40;
        rdq3_notice(door, "Under the Wolf Moon, hunters and duelists swear the blood runs hotter.");
    } else if (strcmp(season, "Ashfall") == 0) {
        p->hp = p->hp > 5 ? p->hp - 5 : 1;
        rdq3_warn(door, "Ashfall chokes the roads and leaves everyone short-tempered.");
    } else {
        p->exp += 20;
        p->gold += 25;
        rdq3_notice(door, "Stormtide brings risk, trade, and strange omens from the sea.");
    }
    save_player(p);
    snprintf(line, sizeof(line), "%s took part in %s", p->name, season);
    append_line_local(SEASON_LOG_FILE, line);
    pause_enter();
}

void rdq3_run_network_crisis(Door32 *door, Player *p) {
    char line[256];
    int e = roll(1, 4);
    rdq3_maybe_show_menu_art("interbbs");
    if (!rdq3_menu_art_available("interbbs"))
        rdq3_section_title(door, "Network-wide Crisis");
    switch (e) {
        case 1:
            rdq3_warn(door, "Word spreads of dragonfire seen near a distant allied board's trade road.");
            snprintf(line, sizeof(line), "%s heard of dragonfire threatening a network trade road", p->name);
            break;
        case 2:
            rdq3_notice(door, "A guild split on a neighboring board sends shockwaves through the network.");
            snprintf(line, sizeof(line), "%s heard of a guild schism spreading network tension", p->name);
            break;
        case 3:
            rdq3_warn(door, "A plague rumor travels faster than truth and every board reacts differently.");
            snprintf(line, sizeof(line), "%s followed a network plague panic from board to board", p->name);
            break;
        default:
            rdq3_notice(door, "A call goes out for heroes across the network to answer a rising war threat.");
            snprintf(line, sizeof(line), "%s heard the network-wide call to stand against war", p->name);
            break;
    }
    append_line_local(CRISIS_LOG_FILE, line);
    pause_enter();
}

void rdq3_show_war_log(Door32 *door) {
    show_file_or_msg(door, "Kingdom War", WAR_LOG_FILE, "No kingdom war events have been recorded yet.", "world");
}

void rdq3_show_season_log(Door32 *door) {
    show_file_or_msg(door, "Seasonal Events", SEASON_LOG_FILE, "No seasonal events have been recorded yet.", "world");
}

void rdq3_show_network_crises(Door32 *door) {
    show_file_or_msg(door, "Network Crises", CRISIS_LOG_FILE, "No network-wide crises have been recorded yet.", "interbbs");
}
