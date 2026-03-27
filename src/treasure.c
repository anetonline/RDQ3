#include "../include/rdq3.h"

static const char *treasure_log_path(void) {
    return DATA_DIR "/treasure_log.txt";
}

static void append_treasure_log(const char *line) {
    FILE *fp = fopen(treasure_log_path(), "a");
    if (!fp) return;
    fprintf(fp, "%s\n", line);
    fclose(fp);
}

void rdq3_show_treasure_log(Door32 *door) {
    FILE *fp = fopen(treasure_log_path(), "r");
    if (!fp) {
        dout(door, "No treasure discoveries yet.\n");
        pause_enter();
        return;
    }
    char line[256];
    while (fgets(line, sizeof(line), fp)) dout(door, line);
    fclose(fp);
    pause_enter();
}

void rdq3_locked_chest(Door32 *door, Player *p) {
    char line[256];
    rdq3_box_title(door, "Locked Chest");

    if (!rdq3_use_key(door, p)) {
        pause_enter();
        return;
    }

    switch (roll(1, 5)) {
        case 1: {
            uint32_t gold = (uint32_t)roll(100, 240);
            p->gold += gold;
            doutf(door, "The chest bursts open with %u gold inside!\n", gold);
            snprintf(line, sizeof(line), "%s opened a chest and found %u gold", p->name, gold);
            break;
        }
        case 2:
            rdq3_award_random_loot(door, p, 3);
            snprintf(line, sizeof(line), "%s opened a chest and found useful supplies", p->name);
            break;
        case 3:
            p->str += 1;
            dout(door, "Inside is a weapon fitting that increases your strength. +1 STR\n");
            snprintf(line, sizeof(line), "%s found a strength relic in a chest", p->name);
            break;
        case 4:
            p->agi += 1;
            dout(door, "Inside is a feather-light relic. +1 AGI\n");
            snprintf(line, sizeof(line), "%s found an agility relic in a chest", p->name);
            break;
        default:
            p->intel += 1;
            dout(door, "Inside is an arcane token. +1 INT\n");
            snprintf(line, sizeof(line), "%s found an intellect relic in a chest", p->name);
            break;
    }

    save_player(p);
    append_treasure_log(line);
    pause_enter();
}

void rdq3_treasure_room(Door32 *door, Player *p) {
    char line[256];
    rdq3_box_title(door, "Treasure Room");

    if (!rdq3_use_turn(p)) {
        dout(door, "You are out of turns for today.\n");
        pause_enter();
        return;
    }

    if (roll(1,100) <= 70) {
        uint32_t gold = (uint32_t)roll(140, 320);
        p->gold += gold;
        rdq3_award_random_loot(door, p, 4);
        doutf(door, "You claim treasure worth %u gold and extra loot!\n", gold);
        snprintf(line, sizeof(line), "%s cleared a treasure room for %u gold", p->name, gold);
    } else {
        uint32_t dmg = (uint32_t)roll(10, 20);
        p->hp = p->hp > dmg ? p->hp - dmg : 1;
        doutf(door, "A mimic guardian wounds you for %u HP!\n", dmg);
        snprintf(line, sizeof(line), "%s was hurt by a treasure guardian for %u HP", p->name, dmg);
    }

    save_player(p);
    append_treasure_log(line);
    pause_enter();
}

void rdq3_rare_drop(Door32 *door, Player *p) {
    rdq3_box_title(door, "Rare Drop");
    switch (roll(1, 4)) {
        case 1:
            dout(door, "You found a gleaming relic cache.\n");
            p->gold += (uint32_t)roll(120, 220);
            break;
        case 2:
            dout(door, "You found a jeweled tonic case.\n");
            rdq3_award_random_loot(door, p, 5);
            break;
        case 3:
            dout(door, "You found a sealed bronze key ring.\n");
            rdq3_award_random_loot(door, p, 4);
            break;
        default:
            dout(door, "You found a hidden purse tucked in the ruins.\n");
            p->gold += (uint32_t)roll(80, 180);
            break;
    }
    save_player(p);
    pause_enter();
}
