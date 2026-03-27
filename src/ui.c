#include "../include/rdq3.h"

void rdq3_box_title(Door32 *door, const char *title) {
    doutf(door,
        "\n╔════════════════════════════════════════════════════════════╗\n"
        "║ %-58s ║\n"
        "╚════════════════════════════════════════════════════════════╝\n",
        title ? title : "RDQ3");
}

void rdq3_stat_line(Door32 *door, const char *label, uint32_t a, const char *label2, uint32_t b) {
    doutf(door, "  %-12s %-10u   %-12s %-10u\n", label, a, label2, b);
}

void rdq3_menu_prompt(Door32 *door) {
    dout(door, "\n> ");
}
