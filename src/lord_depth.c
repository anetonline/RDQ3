#include "../include/rdq3.h"

#define RUMOR_FILE DATA_DIR "/rumors.txt"
#define RIVAL_FILE DATA_DIR "/rivals.txt"
#define DUNGEON_BOSS_FILE DATA_DIR "/dungeon_bosses.txt"

static void append_line(const char *path, const char *line) {
    FILE *fp = fopen(path, "a");
    if (!fp) return;
    fprintf(fp, "%s\n", line);
    fclose(fp);
}

static void add_rumor(Player *p, const char *text) {
    char line[256];
    snprintf(line, sizeof(line), "%s: %s", p->name, text);
    append_line(RUMOR_FILE, line);
}

static void add_rival_note(Player *p, const char *text) {
    char line[256];
    snprintf(line, sizeof(line), "%s: %s", p->name, text);
    append_line(RIVAL_FILE, line);
}

static void show_text_file(Door32 *door, const char *title, const char *path, const char *empty) {
    FILE *fp = fopen(path, "r");
    char line[256];
    rdq3_section_title(door, title);
    if (!fp) {
        rdq3_warn(door, empty);
        pause_enter();
        return;
    }
    while (fgets(line, sizeof(line), fp)) dout(door, line);
    fclose(fp);
    pause_enter();
}

void rdq3_show_rumors(Door32 *door) {
    show_text_file(door, "Town Rumors", RUMOR_FILE, "No rumors are whispering through town yet.");
}

void rdq3_show_rivals(Door32 *door) {
    show_text_file(door, "Rivals & Grudges", RIVAL_FILE, "No rivalries have been recorded yet.");
}

void rdq3_show_dungeon_boss_board(Door32 *door) {
    show_text_file(door, "Dungeon Boss Board", DUNGEON_BOSS_FILE, "No dungeon boss trophies yet.");
}

void rdq3_record_dungeon_boss(Player *p, const char *boss) {
    char line[256];
    snprintf(line, sizeof(line), "%s defeated %s at depth %u", p->name, boss, p->dungeon_depth);
    append_line(DUNGEON_BOSS_FILE, line);
}

void rdq3_lord_style_travel_event(Door32 *door, Player *p) {
    int e = roll(1, 6);
    switch (e) {
        case 1:
            p->gold += 40 + roll(5, 50);
            save_player(p);
            rdq3_notice(door, "A nervous merchant overpays you for safe escort.");
            add_rumor(p, "returned from the roads richer than expected");
            break;
        case 2:
            p->hp = p->hp > 8 ? p->hp - 8 : 1;
            save_player(p);
            rdq3_warn(door, "Bandits ambush your caravan and leave you bloodied.");
            add_rival_note(p, "was humiliated by roadside brigands");
            break;
        case 3:
            p->exp += 45;
            save_player(p);
            rdq3_notice(door, "You discover a hidden trail used by old traders.");
            add_rumor(p, "found a hidden trade road");
            break;
        case 4:
            p->gold += 20;
            p->exp += 20;
            save_player(p);
            rdq3_notice(door, "You win a knife game at a smoky roadside inn.");
            add_rival_note(p, "made enemies at a roadside inn");
            break;
        case 5:
            p->gold = p->gold > 25 ? p->gold - 25 : 0;
            save_player(p);
            rdq3_warn(door, "A corrupt tollmaster lightens your purse.");
            add_rumor(p, "was shaken down at the border");
            break;
        default:
            rdq3_notice(door, "The road is quiet, but the silence feels dangerous.");
            break;
    }
    pause_enter();
}

void rdq3_lord_style_dungeon_event(Door32 *door, Player *p) {
    int e = roll(1, 7);
    switch (e) {
        case 1:
            rdq3_notice(door, "You find a blood-smeared altar and claim a relic shard.");
            p->gold += 60;
            p->exp += 50;
            save_player(p);
            add_rumor(p, "returned from the dungeon with a relic shard");
            break;
        case 2:
            rdq3_warn(door, "A poison dart trap clips your shoulder.");
            p->hp = p->hp > 10 ? p->hp - 10 : 1;
            save_player(p);
            break;
        case 3:
            rdq3_notice(door, "A chained spirit whispers the route to hidden treasure.");
            rdq3_treasure_room(door, p);
            return;
        case 4:
            rdq3_warn(door, "A lurking rival raider steals part of your haul.");
            p->gold = p->gold > 35 ? p->gold - 35 : 0;
            save_player(p);
            add_rival_note(p, "was robbed in the dark below");
            break;
        case 5:
            rdq3_notice(door, "You find an old war banner and feel stronger.");
            p->str += 1;
            save_player(p);
            break;
        case 6:
            rdq3_notice(door, "A hidden cache contains salvage you can sell in town.");
            p->gold += 45;
            save_player(p);
            add_rumor(p, "found contraband salvage below the ruins");
            break;
        default:
            if (rdq3_combat_encounter(door, p, "Depth Boss", 70 + p->dungeon_depth * 8, 10 + p->level, 220, 160, 0x80) > 0) {
                rdq3_record_dungeon_boss(p, "Depth Boss");
                add_rumor(p, "killed a depth boss in the lower halls");
            }
            return;
    }
    pause_enter();
}
