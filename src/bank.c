#include "../include/rdq3.h"

void do_bank(Door32 *door, Player *p) {
    char buf[32];
    rdq3_maybe_show_menu_art("bank");
    for (;;) {
        if (!rdq3_menu_art_available("bank"))
            rdq3_section_title(door, "Royal Bank");
        rdq3_menu_item(door, 1, "Deposit gold");
        rdq3_menu_item(door, 2, "Withdraw gold");
        rdq3_menu_item(door, 3, "Equipment economy board");
        rdq3_menu_item(door, 4, "Black market");
        rdq3_menu_item(door, 5, "Crafting hall");
        rdq3_menu_item(door, 6, "Back");
        rdq3_menu_prompt(door);
        dinput(door, buf, sizeof(buf));
        switch (atoi(buf)) {
            case 1:
                if (p->gold > 0) {
                    p->bank_gold += p->gold;
                    p->gold = 0;
                    save_player(p);
                    rdq3_notice(door, "Your gold is safely deposited.");
                } else rdq3_warn(door, "You have no gold to deposit.");
                pause_enter();
                break;
            case 2:
                if (p->bank_gold > 0) {
                    p->gold += p->bank_gold;
                    p->bank_gold = 0;
                    save_player(p);
                    rdq3_notice(door, "You withdraw your funds.");
                } else rdq3_warn(door, "You have no gold in the bank.");
                pause_enter();
                break;
            case 3: rdq3_show_equipment_board(door, p); break;
            case 4: rdq3_black_market_menu(door, p); break;
            case 5: rdq3_crafting_menu(door, p); break;
            case 6: return;
            default: rdq3_warn(door, "Invalid selection."); pause_enter(); break;
        }
    }
}
