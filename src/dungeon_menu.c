#include "../include/rdq3.h"

void do_dungeon(Door32 *door, Player *p) {
    char buf[32];
    rdq3_maybe_show_menu_art("dungeon");

    for (;;) {
        char line[96];
        if (!rdq3_menu_art_available("dungeon"))
            rdq3_section_title(door, "Dungeon Depths");
        snprintf(line, sizeof(line), "Turns Left: %u  Current Depth: %u", rdq3_turns_left(p), p->dungeon_depth);
        rdq3_info_line(door, "Status: ", line);
        rdq3_menu_item(door, 1, "Descend and fight");
        rdq3_menu_item(door, 2, "Trigger dungeon event");
        rdq3_menu_item(door, 3, "Search treasure room");
        rdq3_menu_item(door, 4, "Open locked chest");
        rdq3_menu_item(door, 5, "Treasure log");
        rdq3_menu_item(door, 6, "Boss board");
        rdq3_menu_item(door, 7, "Relic board");
        rdq3_menu_item(door, 8, "Hunt named boss");
        rdq3_menu_item(door, 9, "Back");
        rdq3_menu_prompt(door);
        dinput(door, buf, sizeof(buf));

        switch (atoi(buf)) {
            case 1:
                if (rdq3_turns_left(p) == 0) {
                    rdq3_warn(door, "You are out of turns for today.");
                    pause_enter();
                    break;
                }
                p->dungeon_depth++;
                save_player(p);
                rdq3_combat_encounter(door, p, "Dungeon Horror", 35 + p->dungeon_depth * 5, 5 + p->dungeon_depth, 80, 75, 0x08);
                break;
            case 2:
                rdq3_dungeon_relic_event(door, p);
                break;
            case 3:
                rdq3_search_treasure_room(door, p);
                break;
            case 4:
                rdq3_open_locked_chest(door, p);
                break;
            case 5:
                rdq3_show_treasure_log(door);
                break;
            case 6:
                rdq3_show_boss_board(door, p);
                break;
            case 7:
                rdq3_show_relic_board(door, p);
                break;
            case 8:
                rdq3_try_named_boss_encounter(door, p);
                break;
            case 9:
                return;
            default:
                rdq3_warn(door, "Invalid selection.");
                pause_enter();
                break;
        }
    }
}
