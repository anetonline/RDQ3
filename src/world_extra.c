#include "../include/rdq3.h"

static const char *world_bulletin_path(void) {
    return DATA_DIR "/world_bulletins.txt";
}

static void append_line_ex(const char *path, const char *line) {
    FILE *fp = fopen(path, "a");
    if (!fp) return;
    fprintf(fp, "%s\n", line);
    fclose(fp);
}

static void show_file_ex(Door32 *door, const char *path, const char *empty_msg) {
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

static void caravan_crisis(Door32 *door, Player *p) {
    char line[256];
    if (roll(1, 100) <= 60) {
        uint32_t gold = (uint32_t)roll(80, 220);
        p->gold += gold;
        snprintf(line, sizeof(line), "%s rescued a caravan and earned %u gold", p->name, gold);
        doutf(door, "You rescue a caravan under attack. Reward: %u gold\n", gold);
    } else {
        uint32_t dmg = (uint32_t)roll(5, 14);
        p->hp = p->hp > dmg ? p->hp - dmg : 1;
        snprintf(line, sizeof(line), "%s was hurt defending a caravan and lost %u hp", p->name, dmg);
        doutf(door, "The caravan battle turns ugly. You lose %u hp\n", dmg);
    }
    append_line_ex(world_bulletin_path(), line);
    save_player(p);
    pause_enter();
}

static void dragon_omen(Door32 *door, Player *p) {
    char line[256];
    if (p->dragon_id) {
        uint32_t gold = (uint32_t)roll(50, 160);
        p->gold += gold;
        snprintf(line, sizeof(line), "%s followed a dragon omen and found %u gold", p->name, gold);
        doutf(door, "Your dragon senses an omen. You uncover %u gold\n", gold);
    } else {
        p->intel += 1;
        snprintf(line, sizeof(line), "%s studied a dragon omen and gained +1 intellect", p->name);
        dout(door, "Ancient draconic signs sharpen your mind. +1 INT\n");
    }
    append_line_ex(world_bulletin_path(), line);
    save_player(p);
    pause_enter();
}

static void guild_tax(Door32 *door, Player *p) {
    char line[256];
    if (p->guild_id) {
        uint32_t due = (uint32_t)roll(25, 75);
        if (p->gold >= due) {
            p->gold -= due;
            snprintf(line, sizeof(line), "%s paid a guild levy of %u gold", p->name, due);
            doutf(door, "Your guild calls for a levy. You pay %u gold\n", due);
        } else {
            p->losses += 1;
            snprintf(line, sizeof(line), "%s could not meet a guild levy and lost face", p->name);
            dout(door, "You cannot meet the levy. Your reputation suffers.\n");
        }
    } else {
        uint32_t gold = (uint32_t)roll(30, 90);
        p->gold += gold;
        snprintf(line, sizeof(line), "%s avoided the city levy and pocketed %u gold on odd work", p->name, gold);
        doutf(door, "Freed from guild taxes, you earn %u gold in odd jobs\n", gold);
    }
    append_line_ex(world_bulletin_path(), line);
    save_player(p);
    pause_enter();
}

void do_world_bulletins(Door32 *door, Player *p) {
    char buf[32];
    rdq3_show_screen("world");

    for (;;) {
        dout(door,
            "\n--- Deeper World Events ---\n"
            "1) Caravan crisis\n"
            "2) Dragon omen\n"
            "3) Guild levy / city tax\n"
            "4) Read world bulletins\n"
            "5) Back\n> ");
        dinput(door, buf, sizeof(buf));
        switch (atoi(buf)) {
            case 1:
                caravan_crisis(door, p);
                break;
            case 2:
                dragon_omen(door, p);
                break;
            case 3:
                guild_tax(door, p);
                break;
            case 4:
                show_file_ex(door, world_bulletin_path(), "No bulletins yet.\n");
                pause_enter();
                break;
            case 5:
                return;
        }
    }
}
