#include "../include/rdq3.h"

void daily_reset(Player *p) {
    uint32_t day = current_day_number();
    if (p->last_day != day) {
        p->last_day = day;
        p->hp = p->max_hp;
        save_player(p);
    }
}




