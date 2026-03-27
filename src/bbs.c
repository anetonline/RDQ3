#include "../include/rdq3.h"

static const char *daily_news_path(void) {
    return DATA_DIR "/daily_news.txt";
}

static void append_line_bbs(const char *path, const char *line) {
    FILE *fp = fopen(path, "a");
    if (!fp) return;
    fprintf(fp, "%s\n", line);
    fclose(fp);
}

static void show_file_bbs(Door32 *door, const char *path, const char *empty_msg) {
    FILE *fp = fopen(path, "r");
    if (!fp) {
        dout(door, empty_msg);
        return;
    }
    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        dout(door, line);
    }
    fclose(fp);
}

static void post_daily_news(Player *p, const char *msg) {
    char line[256];
    snprintf(line, sizeof(line), "%s@%s: %s", p->name, p->bbs_name, msg);
    append_line_bbs(daily_news_path(), line);
}



static void hall_of_fame(Door32 *door) {
    Player ps[256];
    int n = list_players(ps, 256);
    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            uint32_t ai = ps[i].wins * 1000u + ps[i].level * 100u + ps[i].achievements;
            uint32_t aj = ps[j].wins * 1000u + ps[j].level * 100u + ps[j].achievements;
            if (aj > ai) {
                Player t = ps[i];
                ps[i] = ps[j];
                ps[j] = t;
            }
        }
    }

    dout(door, "\n--- Hall of Fame ---\n");
    for (int i = 0; i < n && i < 20; ++i) {
        doutf(door, "%2d. %-20s L%-3u W%-4u A:%u\n",
              i + 1, ps[i].name, ps[i].level, ps[i].wins, ps[i].achievements);
    }
}

void do_bbs_features(Door32 *door, Player *p) {
    char buf[32];
    rdq3_show_screen("bbs");

    for (;;) {
        dout(door,
            "\n--- BBS Features ---\n"
            "1) Boss fight\n"
            "2) Hall of Fame\n"
            "3) Daily news\n"
            "4) Post brag line\n"
            "5) Back\n> ");
        dinput(door, buf, sizeof(buf));
        switch (atoi(buf)) {
            case 1:
                do_boss_fight_menu(door, p);
                break;
            case 2:
                hall_of_fame(door);
                pause_enter();
                break;
            case 3:
                show_file_bbs(door, daily_news_path(), "No daily news yet.\n");
                pause_enter();
                break;
            case 4: {
                char msg[120];
                ask_string("Brag line: ", msg, sizeof(msg));
                if (msg[0]) {
                    post_daily_news(p, msg);
                    dout(door, "Posted.\n");
                }
                pause_enter();
                break;
            }
            case 5:
                return;
        }
    }
}
