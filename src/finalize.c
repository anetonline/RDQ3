#include "../include/rdq3.h"

void do_final_parity_center(Door32 *door, Player *p) {
    char buf[32];
    for (;;) {
        rdq3_maybe_show_menu_art("final");
        if (!rdq3_menu_art_available("final"))
            rdq3_section_title(door, "Ascension / Throne / Endgame");
        rdq3_menu_item(door, 1, "Ascension board");
        rdq3_menu_item(door, 2, "Attempt ascension");
        rdq3_menu_item(door, 3, "Claim a throne");
        rdq3_menu_item(door, 4, "Trigger realm-ending event");
        rdq3_menu_item(door, 5, "Read endgame log");
        rdq3_menu_item(door, 6, "Run rebirth");
        rdq3_menu_item(door, 7, "Heir succession");
        rdq3_menu_item(door, 8, "Back");
        rdq3_menu_prompt(door);
        dinput(door, buf, sizeof(buf));
        switch (atoi(buf)) {
            case 1: rdq3_show_endgame_board(door, p); break;
            case 2: rdq3_run_ascension(door, p); break;
            case 3: rdq3_run_throne_claim(door, p); break;
            case 4: rdq3_run_realm_event(door, p); break;
            case 5: rdq3_show_endgame_log(door); break;
            case 6: rdq3_run_rebirth(door, p); break;
            case 7: rdq3_run_heir_succession(door, p); break;
            case 8: return;
            default: rdq3_warn(door, "Invalid selection."); pause_enter(); break;
        }
    }
}
