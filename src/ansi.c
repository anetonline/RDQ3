#include "../include/rdq3.h"

void rdq3_color(Door32 *door, const char *code) {
    if (!door || !code) return;
    doutf(door, "\x1b[%sm", code);
}

void rdq3_reset(Door32 *door) {
    rdq3_color(door, "0");
}

void rdq3_menu_header(Door32 *door, const char *title) {
    rdq3_color(door, "1;36");
    doutf(door, "\n== %s ==\n", title ? title : "Menu");
    rdq3_reset(door);
}

void rdq3_menu_item(Door32 *door, int num, const char *text) {
    rdq3_color(door, "1;33");
    doutf(door, "%2d) ", num);
    rdq3_color(door, "1;37");
    doutf(door, "%s\n", text ? text : "");
    rdq3_reset(door);
}

