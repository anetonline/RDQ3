#include "../include/rdq3.h"

void do_hunt(Door32 *door, Player *p) {
    rdq3_maybe_show_menu_art("hunt");
    rdq3_combat_encounter(door,
                          p,
                          "Forest Beast",
                          28 + p->level * 4,
                          4 + p->level,
                          45 + p->level * 6,
                          35 + p->level * 5,
                          0x2);
}
