#include "../include/rdq3.h"

static const char *encounter_log_path(void) {
    return DATA_DIR "/encounters.txt";
}

static void append_depth_log(const char *line) {
    FILE *fp = fopen(encounter_log_path(), "a");
    if (!fp) return;
    fprintf(fp, "%s\n", line);
    fclose(fp);
}

static void show_depth_log(Door32 *door) {
    FILE *fp = fopen(encounter_log_path(), "r");
    if (!fp) {
        dout(door, "No encounter log yet.\n");
        pause_enter();
        return;
    }
    char line[256];
    while (fgets(line, sizeof(line), fp)) dout(door, line);
    fclose(fp);
    pause_enter();
}

void rdq3_journey_encounter(Door32 *door, Player *p) {
    static const char *events[] = {
        "merchant caravan",
        "roadside shrine",
        "bandit ambush",
        "lost scholar",
        "ruined tower",
        "moonlit crossing"
    };
    const char *ev = events[roll(0, 5)];
    char line[256];

    rdq3_box_title(door, "Roadside Encounter");
    doutf(door, "You come upon a %s.\n", ev);

    if (strcmp(ev, "merchant caravan") == 0) {
        uint32_t gold = (uint32_t)roll(25, 90);
        p->gold += gold;
        doutf(door, "You help guard the caravan and earn %u gold.\n", gold);
        snprintf(line, sizeof(line), "%s earned %u gold helping a caravan", p->name, gold);
    } else if (strcmp(ev, "roadside shrine") == 0) {
        uint32_t heal = (uint32_t)roll(10, 25);
        p->hp += heal;
        if (p->hp > p->max_hp) p->hp = p->max_hp;
        doutf(door, "A blessing restores %u HP.\n", heal);
        snprintf(line, sizeof(line), "%s received a roadside blessing for %u HP", p->name, heal);
    } else if (strcmp(ev, "bandit ambush") == 0) {
        uint32_t dmg = (uint32_t)roll(4, 12);
        p->hp = p->hp > dmg ? p->hp - dmg : 1;
        doutf(door, "Bandits strike from cover! You lose %u HP.\n", dmg);
        snprintf(line, sizeof(line), "%s was ambushed and lost %u HP", p->name, dmg);
    } else if (strcmp(ev, "lost scholar") == 0) {
        p->intel += 1;
        dout(door, "You guide a lost scholar and learn forgotten lore. +1 INT\n");
        snprintf(line, sizeof(line), "%s helped a scholar and gained +1 INT", p->name);
    } else if (strcmp(ev, "ruined tower") == 0) {
        uint32_t exp = (uint32_t)roll(20, 60);
        p->exp += exp;
        rdq3_check_level_up(door, p);
        doutf(door, "You explore the tower and gain %u exp.\n", exp);
        snprintf(line, sizeof(line), "%s explored a ruined tower and gained %u exp", p->name, exp);
    } else {
        p->agi += 1;
        dout(door, "The moonlit crossing sharpens your instincts. +1 AGI\n");
        snprintf(line, sizeof(line), "%s crossed a moonlit ford and gained +1 AGI", p->name);
    }

    save_player(p);
    append_depth_log(line);
    pause_enter();
}

void rdq3_guild_mission(Door32 *door, Player *p) {
    Guild g;
    uint32_t gidx;
    char line[256];

    if (!p->guild_id || !get_guild_by_id(p->guild_id, &g, &gidx)) {
        dout(door, "You are not in a guild.\n");
        pause_enter();
        return;
    }

    rdq3_box_title(door, "Guild Mission");
    if (!rdq3_use_turn(p)) {
        dout(door, "You are out of turns for today.\n");
        pause_enter();
        return;
    }

    if (roll(1, 100) <= 65) {
        uint32_t reward = (uint32_t)roll(60, 180);
        uint32_t exp = (uint32_t)roll(30, 90);
        g.treasury += reward;
        p->gold += reward / 2;
        p->exp += exp;
        rdq3_check_level_up(door, p);
        save_guild(&g, gidx);
        save_player(p);
        doutf(door, "Mission success! Guild treasury +%u, your share +%u, exp +%u\n", reward, reward / 2, exp);
        snprintf(line, sizeof(line), "%s completed a guild mission for %s", p->name, g.name);
    } else {
        uint32_t dmg = (uint32_t)roll(5, 15);
        p->hp = p->hp > dmg ? p->hp - dmg : 1;
        save_player(p);
        doutf(door, "The mission goes badly. You lose %u HP.\n", dmg);
        snprintf(line, sizeof(line), "%s failed a guild mission for %s", p->name, g.name);
    }

    append_depth_log(line);
    pause_enter();
}

void rdq3_dragon_adventure(Door32 *door, Player *p) {
    Dragon d;
    uint32_t didx;
    char line[256];

    if (!p->dragon_id || !get_dragon_by_id(p->dragon_id, &d, &didx)) {
        dout(door, "You do not have a dragon.\n");
        pause_enter();
        return;
    }

    rdq3_box_title(door, "Dragon Adventure");
    if (!rdq3_use_turn(p)) {
        dout(door, "You are out of turns for today.\n");
        pause_enter();
        return;
    }

    if (roll(1, 100) <= 60) {
        uint32_t gold = (uint32_t)roll(80, 220);
        p->gold += gold;
        d.level += 1;
        d.power += 1;
        d.mood += 2;
        if (d.mood > 20) d.mood = 20;
        save_player(p);
        save_dragon(&d, didx);
        doutf(door, "%s returns triumphant with %u gold and greater strength!\n", d.name, gold);
        snprintf(line, sizeof(line), "%s sent dragon %s on a successful adventure", p->name, d.name);
    } else {
        d.hunger += 2;
        if (d.mood > 0) d.mood -= 1;
        save_dragon(&d, didx);
        doutf(door, "%s returns tired and hungry from a harsh flight.\n", d.name);
        snprintf(line, sizeof(line), "%s sent dragon %s on a failed adventure", p->name, d.name);
    }

    append_depth_log(line);
    pause_enter();
}

void rdq3_dungeon_event(Door32 *door, Player *p) {
    char line[256];
    rdq3_box_title(door, "Dungeon Event");

    if (!rdq3_use_turn(p)) {
        dout(door, "You are out of turns for today.\n");
        pause_enter();
        return;
    }

    switch (roll(1, 4)) {
        case 1: {
            uint32_t gold = (uint32_t)roll(70, 180);
            p->gold += gold;
            doutf(door, "You uncover a trapped cache worth %u gold.\n", gold);
            snprintf(line, sizeof(line), "%s found a dungeon cache worth %u gold", p->name, gold);
            break;
        }
        case 2: {
            uint32_t exp = (uint32_t)roll(40, 100);
            p->exp += exp;
            rdq3_check_level_up(door, p);
            doutf(door, "Ancient inscriptions teach you much. +%u exp\n", exp);
            snprintf(line, sizeof(line), "%s gained %u exp from dungeon lore", p->name, exp);
            break;
        }
        case 3: {
            uint32_t dmg = (uint32_t)roll(8, 16);
            p->hp = p->hp > dmg ? p->hp - dmg : 1;
            doutf(door, "A hidden blade trap cuts deep. -%u HP\n", dmg);
            snprintf(line, sizeof(line), "%s was hit by a dungeon trap for %u HP", p->name, dmg);
            break;
        }
        default:
            p->str += 1;
            dout(door, "You overcome a stone gate and feel stronger. +1 STR\n");
            snprintf(line, sizeof(line), "%s gained +1 STR in the dungeon", p->name);
            break;
    }

    save_player(p);
    append_depth_log(line);
    pause_enter();
}

void rdq3_show_encounter_log(Door32 *door) {
    show_depth_log(door);
}
