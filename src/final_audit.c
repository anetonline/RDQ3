#include "../include/rdq3.h"

static void show_sorted_scoreboard(Door32 *door) {
    Player ps[128], tmp;
    int n = list_players(ps, 128);
    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            uint32_t wi = ps[i].wins;
            uint32_t wj = ps[j].wins;
            uint32_t li = ps[i].level;
            uint32_t lj = ps[j].level;
            uint32_t gi = ps[i].gold + ps[i].bank_gold;
            uint32_t gj = ps[j].gold + ps[j].bank_gold;
            if (wj > wi || (wj == wi && (lj > li || (lj == li && gj > gi)))) {
                tmp = ps[i];
                ps[i] = ps[j];
                ps[j] = tmp;
            }
        }
    }

    rdq3_section_title(door, "Scoreboard");
    for (int i = 0; i < n; ++i) {
        doutf(door, "%2d. %-20s L%-3u W%-4u G%-8u D%-3u\n",
              i + 1,
              ps[i].name,
              ps[i].level,
              ps[i].wins,
              ps[i].gold + ps[i].bank_gold,
              ps[i].dungeon_depth);
    }
    pause_enter();
}

void rdq3_show_world_news(Door32 *door) {
    FILE *fp = fopen(DATA_DIR "/hub_world_news.txt", "r");
    char line[256];
    rdq3_section_title(door, "World News");
    if (!fp) {
        rdq3_warn(door, "No world news has arrived from the hub yet.");
        pause_enter();
        return;
    }
    while (fgets(line, sizeof(line), fp)) dout(door, line);
    fclose(fp);
    pause_enter();
}

void rdq3_show_network_standings(Door32 *door) {
    FILE *fp = fopen(DATA_DIR "/ibbs_scores_sorted.txt", "r");
    char line[256];
    rdq3_section_title(door, "Network Standings");
    if (!fp) {
        rdq3_warn(door, "No network standings available yet.");
        pause_enter();
        return;
    }
    while (fgets(line, sizeof(line), fp)) dout(door, line);
    fclose(fp);
    pause_enter();
}

void rdq3_show_local_mail(Door32 *door, Player *p) {
    FILE *fp = fopen(DATA_DIR "/local_mail.txt", "r");
    char line[512];
    char key[96];
    int shown = 0;
    snprintf(key, sizeof(key), "TO:%s ", p->name);
    rdq3_section_title(door, "Local Mail");
    if (!fp) {
        rdq3_warn(door, "No local mail file yet.");
        pause_enter();
        return;
    }
    while (fgets(line, sizeof(line), fp)) {
        if (strncmp(line, key, strlen(key)) == 0) {
            dout(door, line);
            shown = 1;
        }
    }
    fclose(fp);
    if (!shown) rdq3_warn(door, "No local mail waiting for you.");
    pause_enter();
}

