#include "../include/rdq3.h"

void rdq3_section_title(Door32 *door, const char *title) {
    rdq3_color(door, "1;36");
    doutf(door, "\n== %s ==\n", title ? title : "Section");
    rdq3_reset(door);
}

void rdq3_info_line(Door32 *door, const char *label, const char *value) {
    rdq3_color(door, "1;34");
    doutf(door, "%s", label ? label : "");
    rdq3_color(door, "1;37");
    doutf(door, "%s\n", value ? value : "");
    rdq3_reset(door);
}

void rdq3_notice(Door32 *door, const char *msg) {
    rdq3_color(door, "1;32");
    doutf(door, "%s\n", msg ? msg : "");
    rdq3_reset(door);
}

void rdq3_warn(Door32 *door, const char *msg) {
    rdq3_color(door, "1;31");
    doutf(door, "%s\n", msg ? msg : "");
    rdq3_reset(door);
}
