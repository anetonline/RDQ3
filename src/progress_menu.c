#include "../include/rdq3.h"

void do_progress_center(Door32 *door, Player *p) {
    char buf[32];
    for (;;) {
        rdq3_maybe_show_menu_art("progress");
        if (!rdq3_menu_art_available("progress"))
            rdq3_section_title(door, "Progress / Reports");
        rdq3_menu_item(door, 1, "Character progress summary");
        rdq3_menu_item(door, 2, "Encounter log");
        rdq3_menu_item(door, 3, "Travel report");
        rdq3_menu_item(door, 4, "Trade ledger");
        rdq3_menu_item(door, 5, "Send local mail");
        rdq3_menu_item(door, 6, "Read local mail");
        rdq3_menu_item(door, 7, "World news");
        rdq3_menu_item(door, 8, "Network standings");
        rdq3_menu_item(door, 9, "Town drama");
        rdq3_menu_item(door, 10, "Back");
        rdq3_menu_prompt(door);
        dinput(door, buf, sizeof(buf));

        switch (atoi(buf)) {
            case 1: rdq3_show_progress_summary(door, p); break;
            case 2: rdq3_show_encounter_log(door); break;
            case 3: rdq3_show_travel_report(door, p); break;
            case 4: rdq3_show_trade_ledger(door, p); break;
            case 5: rdq3_send_local_mail_ui(door, p); break;
            case 6: rdq3_show_local_mail(door, p); break;
            case 7: rdq3_show_world_news(door); break;
            case 8: rdq3_show_network_standings(door); break;
            case 9: rdq3_show_daily_drama(door); break;
            case 10: return;
            default: rdq3_warn(door, "Invalid selection."); pause_enter(); break;
        }
    }
}
