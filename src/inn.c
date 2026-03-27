#include "../include/rdq3.h"

void do_inn(Door32 *door, Player *p) {
    char buf[32];
    rdq3_maybe_show_menu_art("inn");
    for (;;) {
        if (!rdq3_menu_art_available("inn"))
            rdq3_section_title(door, "Traveler's Inn");
        rdq3_menu_item(door, 1, "Rest for the night");
        rdq3_menu_item(door, 2, "View lodging & prestige");
        rdq3_menu_item(door, 3, "Upgrade room");
        rdq3_menu_item(door, 4, "Prestige action");
        rdq3_menu_item(door, 5, "Prestige log");
        rdq3_menu_item(door, 6, "Lodging log");
        rdq3_menu_item(door, 7, "Lineage & legacy board");
        rdq3_menu_item(door, 8, "Family event");
        rdq3_menu_item(door, 9, "Inheritance action");
        rdq3_menu_item(door, 10, "Legacy log");
        rdq3_menu_item(door, 11, "Courtship / marriage");
        rdq3_menu_item(door, 12, "Recruit companion");
        rdq3_menu_item(door, 13, "Companion adventure");
        rdq3_menu_item(door, 14, "Social standing board");
        rdq3_menu_item(door, 15, "Companion log");
        rdq3_menu_item(door, 16, "Back");
        rdq3_menu_prompt(door);
        dinput(door, buf, sizeof(buf));
        switch (atoi(buf)) {
            case 1:
                p->hp = p->max_hp;
                save_player(p);
                rdq3_notice(door, "You awaken rested and ready.");
                pause_enter();
                break;
            case 2: rdq3_show_housing_status(door, p); break;
            case 3: rdq3_run_lodging_upgrade(door, p); break;
            case 4: rdq3_run_prestige_action(door, p); break;
            case 5: rdq3_show_prestige_log(door); break;
            case 6: rdq3_show_lodging_log(door); break;
            case 7: rdq3_show_legacy_board(door, p); break;
            case 8: rdq3_run_family_event(door, p); break;
            case 9: rdq3_run_inheritance_action(door, p); break;
            case 10: rdq3_show_legacy_log(door); break;
            case 11: rdq3_run_courtship(door, p); break;
            case 12: rdq3_recruit_companion(door, p); break;
            case 13: rdq3_companion_adventure(door, p); break;
            case 14: rdq3_show_social_board(door, p); break;
            case 15: rdq3_show_companion_log(door); break;
            case 16: return;
            default:
                rdq3_warn(door, "Invalid selection.");
                pause_enter();
                break;
        }
    }
}
