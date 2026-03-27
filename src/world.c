#include "../include/rdq3.h"

static const char *world_events_path(void) {
    return DATA_DIR "/world_events.txt";
}

static const char *rankings_path(void) {
    return DATA_DIR "/rankings.txt";
}

static void append_line(const char *path, const char *line) {
    FILE *fp = fopen(path, "a");
    if (!fp) return;
    fprintf(fp, "%s\n", line);
    fclose(fp);
}

static void show_file_or_empty(Door32 *door, const char *path, const char *empty_msg) {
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

static void write_rankings_snapshot(void) {
    Player ps[256];
    int n = list_players(ps, 256);
    FILE *fp = fopen(rankings_path(), "w");
    if (!fp) return;

    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            uint32_t ai = ps[i].level * 100000u + (ps[i].gold + ps[i].bank_gold) + ps[i].wins * 100u + ps[i].dungeon_depth * 50u;
            uint32_t aj = ps[j].level * 100000u + (ps[j].gold + ps[j].bank_gold) + ps[j].wins * 100u + ps[j].dungeon_depth * 50u;
            if (aj > ai) {
                Player tmp = ps[i];
                ps[i] = ps[j];
                ps[j] = tmp;
            }
        }
    }

    for (int i = 0; i < n; ++i) {
        fprintf(fp, "%2d. %-20s L%-3u Gold:%-8u Wins:%-4u Dungeon:%-3u\n",
                i + 1,
                ps[i].name,
                ps[i].level,
                ps[i].gold + ps[i].bank_gold,
                ps[i].wins,
                ps[i].dungeon_depth);
    }

    fclose(fp);
}

static void do_world_event(Door32 *door, Player *p) {
    int event = roll(1, 6);
    char line[256];

    switch (event) {
        case 1: {
            uint32_t gold = (uint32_t)roll(40, 120);
            p->gold += gold;
            snprintf(line, sizeof(line), "%s discovered a forgotten cache and found %u gold", p->name, gold);
            doutf(door, "Festival crowds reveal a hidden purse. +%u gold\n", gold);
            break;
        }
        case 2: {
            uint32_t exp = (uint32_t)roll(20, 70);
            p->exp += exp;
            snprintf(line, sizeof(line), "%s learned from a wandering sage and gained %u experience", p->name, exp);
            doutf(door, "A wandering sage shares secrets. +%u exp\n", exp);
            break;
        }
        case 3: {
            uint32_t dmg = (uint32_t)roll(3, 10);
            p->hp = p->hp > dmg ? p->hp - dmg : 1;
            snprintf(line, sizeof(line), "%s was caught in a riot and lost %u hp", p->name, dmg);
            doutf(door, "Street riots break out. -%u hp\n", dmg);
            break;
        }
        case 4: {
            p->str += 1;
            snprintf(line, sizeof(line), "%s won the blacksmith's contest and gained +1 strength", p->name);
            dout(door, "The blacksmith's contest hardens your arms. +1 STR\n");
            break;
        }
        case 5: {
            p->agi += 1;
            snprintf(line, sizeof(line), "%s danced through the moon fair and gained +1 agility", p->name);
            dout(door, "Moon fair games sharpen your reflexes. +1 AGI\n");
            break;
        }
        default: {
            p->intel += 1;
            snprintf(line, sizeof(line), "%s deciphered old runes and gained +1 intellect", p->name);
            dout(door, "Ancient runes yield their meaning. +1 INT\n");
            break;
        }
    }

    append_line(world_events_path(), line);
    save_player(p);
    write_rankings_snapshot();
    pause_enter();
}

