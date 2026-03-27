#include "../include/rdq3.h"

void do_achievements(Door32 *door, Player *p) {
    rdq3_maybe_show_menu_art("achievements");
    if (!rdq3_menu_art_available("achievements"))
        rdq3_section_title(door, "Hall of Heroes");

    rdq3_info_line(door, "Level Up: ",       (p->achievements & 0x1)   ? "YES" : "NO");
    rdq3_info_line(door, "First Blood: ",    (p->achievements & 0x2)   ? "YES" : "NO");
    rdq3_info_line(door, "Trained: ",        (p->achievements & 0x4)   ? "YES" : "NO");
    rdq3_info_line(door, "Dungeon Delver: ", (p->achievements & 0x8)   ? "YES" : "NO");
    rdq3_info_line(door, "Guild Victor: ",   (p->achievements & 0x10)  ? "YES" : "NO");
    rdq3_info_line(door, "Dragon Breeder: ", (p->achievements & 0x20)  ? "YES" : "NO");
    rdq3_info_line(door, "Traveler: ",       (p->achievements & 0x40)  ? "YES" : "NO");
    rdq3_info_line(door, "Boss Slayer: ",    (p->achievements & 0x80)  ? "YES" : "NO");
    rdq3_info_line(door, "Level 5: ",        (p->achievements & 0x100) ? "YES" : "NO");
    rdq3_info_line(door, "Level 10: ",       (p->achievements & 0x200) ? "YES" : "NO");
    rdq3_info_line(door, "Level 20: ",       (p->achievements & 0x400) ? "YES" : "NO");

    pause_enter();
}
