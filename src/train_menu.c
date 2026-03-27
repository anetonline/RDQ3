#include "../include/rdq3.h"

void do_train(Door32 *door, Player *p) {
    char buf[32];
    uint32_t cost = 30 + p->level * 10;
    rdq3_maybe_show_menu_art("train");

    for (;;) {
        char line[96];
        if (!rdq3_menu_art_available("train"))
            rdq3_section_title(door, "Training Hall");
        snprintf(line, sizeof(line), "%u gold", cost);
        rdq3_info_line(door, "Training cost: ", line);
        rdq3_menu_item(door, 1, "Train strength");
        rdq3_menu_item(door, 2, "Train agility");
        rdq3_menu_item(door, 3, "Train intellect");
        rdq3_menu_item(door, 4, "Back");
        rdq3_menu_prompt(door);
        dinput(door, buf, sizeof(buf));

        if (atoi(buf) == 4) return;
        if (p->gold < cost) {
            rdq3_warn(door, "You do not have enough gold.");
            pause_enter();
            continue;
        }
        p->gold -= cost;
        switch (atoi(buf)) {
            case 1: p->str += 1; rdq3_notice(door, "Your strength improves."); break;
            case 2: p->agi += 1; rdq3_notice(door, "Your agility improves."); break;
            case 3: p->intel += 1; rdq3_notice(door, "Your intellect improves."); break;
            default:
                p->gold += cost;
                rdq3_warn(door, "Invalid selection.");
                pause_enter();
                continue;
        }
        p->achievements |= 0x4;
        save_player(p);
        pause_enter();
    }
}
