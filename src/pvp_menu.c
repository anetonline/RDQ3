#include "../include/rdq3.h"

void do_pvp_center(Door32 *door, Player *p) {
    char buf[32];
    for (;;) {
        rdq3_maybe_show_menu_art("pvp");
        if (!rdq3_menu_art_available("pvp"))
            rdq3_section_title(door, "PvP Center");
        rdq3_menu_item(door, 1, "View challengers");
        rdq3_menu_item(door, 2, "Issue PvP challenge");
        rdq3_menu_item(door, 3, "Accept PvP challenge");
        rdq3_menu_item(door, 4, "Arena rankings");
        rdq3_menu_item(door, 5, "Named rival board");
        rdq3_menu_item(door, 6, "Arena board");
        rdq3_menu_item(door, 7, "Tier 1 wager fight");
        rdq3_menu_item(door, 8, "Tier 2 wager fight");
        rdq3_menu_item(door, 9, "Tier 3 wager fight");
        rdq3_menu_item(door, 10, "Named rival encounter");
        rdq3_menu_item(door, 11, "Back");
        rdq3_menu_prompt(door);
        dinput(door, buf, sizeof(buf));

        switch (atoi(buf)) {
            case 1:
                rdq3_show_pvp_queue(door);
                break;
            case 2:
                rdq3_issue_pvp_challenge(door, p);
                break;
            case 3:
                rdq3_accept_pvp_challenge(door, p);
                break;
            case 4:
                rdq3_show_pvp_rankings(door);
                break;
            case 5:
                rdq3_show_rival_board(door, p);
                break;
            case 6:
                rdq3_show_arena_board(door);
                break;
            case 7:
                rdq3_run_arena_wager_tier(door, p, 1);
                break;
            case 8:
                rdq3_run_arena_wager_tier(door, p, 2);
                break;
            case 9:
                rdq3_run_arena_wager_tier(door, p, 3);
                break;
            case 10:
                rdq3_named_rival_encounter(door, p);
                break;
            case 11:
                return;
            default:
                rdq3_warn(door, "Invalid selection.");
                pause_enter();
                break;
        }
    }
}
