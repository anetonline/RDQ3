#include "../include/rdq3.h"

static int strieq(const char *a, const char *b) {
    if (!a || !b) return 0;
    return strcasecmp(a, b) == 0;
}

static void trim_ws_local(char *s) {
    size_t n;
    if (!s) return;
    while (*s == ' ' || *s == '\t')
        memmove(s, s + 1, strlen(s));
    n = strlen(s);
    while (n && (s[n - 1] == '\n' || s[n - 1] == '\r' || s[n - 1] == ' ' || s[n - 1] == '\t')) {
        s[n - 1] = 0;
        --n;
    }
}

static int cfg_admin_match(const char *player_name) {
    FILE *fp = fopen("cfg/rdq3.cfg", "r");
    char line[256];
    if (!fp || !player_name) {
        if (fp) fclose(fp);
        return 0;
    }
    while (fgets(line, sizeof(line), fp)) {
        trim_ws_local(line);
        if (!line[0] || line[0] == '#') continue;
        if (strncmp(line, "admin_name=", 11) == 0) {
            char *v = line + 11;
            trim_ws_local(v);
            if (strieq(v, player_name)) {
                fclose(fp);
                return 1;
            }
        }
    }
    fclose(fp);
    return 0;
}

static int rdq3_is_admin(Player *p) {
    if (!p) return 0;
    if (cfg_admin_match(p->name)) return 1;
    return strieq(p->name, "sysop") || strieq(p->name, "admin");
}

static void truncate_file_if_exists(const char *path) {
    FILE *fp = fopen(path, "wb");
    if (fp) fclose(fp);
}

static void admin_broadcast_packet(Door32 *door, Player *p) {
    Packet k;
    char msg[MAX_PACKET_TEXT];
    ask_string("Broadcast text: ", msg, sizeof(msg));
    if (!msg[0]) {
        rdq3_warn(door, "Cancelled.");
        pause_enter();
        return;
    }
    memset(&k, 0, sizeof(k));
    snprintf(k.from_bbs, sizeof(k.from_bbs), "%s", p->bbs_name);
    snprintf(k.from_player, sizeof(k.from_player), "%s", p->name);
    snprintf(k.type, sizeof(k.type), "SYSBCAST");
    snprintf(k.arg1, sizeof(k.arg1), "%s", msg);
    packet_enqueue(&k);
    rdq3_notice(door, "System broadcast packet queued.");
    pause_enter();
}

static void admin_rank_sync_packet(Door32 *door, Player *p) {
    Packet k;
    memset(&k, 0, sizeof(k));
    snprintf(k.from_bbs, sizeof(k.from_bbs), "%s", p->bbs_name);
    snprintf(k.from_player, sizeof(k.from_player), "%s", p->name);
    snprintf(k.type, sizeof(k.type), "RANKSYNC");
    snprintf(k.arg1, sizeof(k.arg1), "rankings snapshot refresh requested");
    packet_enqueue(&k);
    rdq3_notice(door, "Rank sync packet queued.");
    pause_enter();
}

static void admin_packet_stats(Door32 *door) {
    Packet list[256];
    PacketMeta metas[256];
    int n = packet_list(list, 256);
    int m = rdq3_packet_meta_list(metas, 256);
    rdq3_section_title(door, "Packet Queue Stats");
    doutf(door, "Queued packets: %d\n", n);
    for (int i = 0; i < n && i < 25; ++i) {
        const char *target = "?";
        if (i < m) target = metas[i].target_bbs;
        doutf(door, "%2d. %-10s from %-16s @ %-16s -> %-16s\n",
              i + 1, list[i].type, list[i].from_player, list[i].from_bbs, target);
    }
    pause_enter();
}

static void admin_reset_turns(Door32 *door) {
    truncate_file_if_exists(DATA_DIR "/turns.dat");
    rdq3_notice(door, "Daily turn records reset.");
    pause_enter();
}

static void admin_rebuild_rankings(Door32 *door, Player *p) {
    do_world_and_rankings(door, p);
}

static void admin_view_logs(Door32 *door) {
    char buf[32];
    for (;;) {
        rdq3_section_title(door, "Admin Logs");
        rdq3_menu_item(door, 1, "Combat log");
        rdq3_menu_item(door, 2, "Encounter log");
        rdq3_menu_item(door, 3, "Treasure log");
        rdq3_menu_item(door, 4, "Queue listing");
        rdq3_menu_item(door, 5, "Back");
        rdq3_menu_prompt(door);
        dinput(door, buf, sizeof(buf));
        switch (atoi(buf)) {
            case 1: do_combat_log(door); break;
            case 2: rdq3_show_encounter_log(door); break;
            case 3: rdq3_show_treasure_log(door); break;
            case 4: admin_packet_stats(door); break;
            case 5: return;
            default: rdq3_warn(door, "Invalid selection."); pause_enter(); break;
        }
    }
}

void do_admin_center(Door32 *door, Player *p) {
    char buf[32];
    if (!rdq3_is_admin(p)) {
        rdq3_warn(door, "Access denied.");
        pause_enter();
        return;
    }
    rdq3_show_screen("final");
    for (;;) {
        rdq3_maybe_show_menu_art("final");
        if (!rdq3_menu_art_available("final"))
            rdq3_section_title(door, "Admin / SysOp Center");
        rdq3_menu_item(door, 1, "Queue system broadcast packet");
        rdq3_menu_item(door, 2, "Queue rank sync packet");
        rdq3_menu_item(door, 3, "View packet queue stats");
        rdq3_menu_item(door, 4, "Reset all daily turns");
        rdq3_menu_item(door, 5, "Rebuild rankings");
        rdq3_menu_item(door, 6, "View logs");
        rdq3_menu_item(door, 7, "View toss log");
        rdq3_menu_item(door, 8, "View bundle manifest");
        rdq3_menu_item(door, 9, "Back");
        rdq3_menu_prompt(door);
        dinput(door, buf, sizeof(buf));
        switch (atoi(buf)) {
            case 1: admin_broadcast_packet(door, p); break;
            case 2: admin_rank_sync_packet(door, p); break;
            case 3: admin_packet_stats(door); break;
            case 4: admin_reset_turns(door); break;
            case 5: admin_rebuild_rankings(door, p); break;
            case 6: admin_view_logs(door); break;
            case 7: rdq3_show_toss_log(door); break;
            case 8: rdq3_show_bundle_manifest(door); break;
            case 9: return;
            default: rdq3_warn(door, "Invalid selection."); pause_enter(); break;
        }
    }
}

int rdq3_is_admin_user(Door32 *door, Player *p) {
    FILE *fp;
    char line[256];

    (void)door;

    if (p && strcmp(p->name, "sysop") == 0)
        return 1;
    if (p && strcmp(p->name, "admin") == 0)
        return 1;

    fp = fopen("cfg/rdq3.cfg", "r");
    if (fp) {
        while (fgets(line, sizeof(line), fp)) {
            if (p && strncmp(line, "admin_name=", 11) == 0) {
                char *v = line + 11;
                while (*v == ' ' || *v == '\t') v++;
                v[strcspn(v, "\r\n")] = 0;
                if (*v && strcmp(v, p->name) == 0) {
                    fclose(fp);
                    return 1;
                }
            }
        }
        fclose(fp);
    }

    return 0;
}
