#include "../include/rdq3.h"

void do_journey(Door32 *door, Player *p) {
    char buf[32];
    rdq3_maybe_show_menu_art("journey");

    for (;;) {
        if (!rdq3_menu_art_available("journey"))
            rdq3_section_title(door, "Journey & Trade");
        rdq3_menu_item(door, 1, "Travel the roads");
        rdq3_menu_item(door, 2, "Trade caravan run");
        rdq3_menu_item(door, 3, "Travel report");
        rdq3_menu_item(door, 4, "Trade ledger");
        rdq3_menu_item(door, 5, "Town rumors");
        rdq3_menu_item(door, 6, "Rivals & grudges");
        rdq3_menu_item(door, 7, "Trade routes");
        rdq3_menu_item(door, 8, "World notices");
        rdq3_menu_item(door, 9, "Daily world drama");
        rdq3_menu_item(door, 10, "Back");
        rdq3_menu_prompt(door);
        dinput(door, buf, sizeof(buf));

        switch (atoi(buf)) {
            case 1:
                rdq3_lord_style_travel_event(door, p);
                break;
            case 2:
                p->gold += 60 + roll(10, 90);
                save_player(p);
                rdq3_notice(door, "Your caravan run earns a tidy profit.");
                pause_enter();
                break;
            case 3:
                rdq3_show_travel_report(door, p);
                break;
            case 4:
                rdq3_show_trade_ledger(door, p);
                break;
            case 5:
                rdq3_show_rumors(door);
                break;
            case 6:
                rdq3_show_rivals(door);
                break;
            case 7:
                rdq3_trade_route_menu(door, p);
                break;
            case 8:
                rdq3_show_world_notices(door);
                break;
            case 9:
                rdq3_daily_world_drama(door, p);
                break;
            case 10:
                return;
            default:
                rdq3_warn(door, "Invalid selection.");
                pause_enter();
                break;
        }
    }
}
