#include "../include/rdq3.h"

static const char *pvp_log_path(void) {
    return DATA_DIR "/pvp_log.txt";
}

static const char *pvp_challenge_path(void) {
    return DATA_DIR "/pvp/challenges.txt";
}

static void show_file_pvp(Door32 *door, const char *path, const char *empty_msg) {
    FILE *fp = fopen(path, "r");
    if (!fp) {
        dout(door, empty_msg);
        return;
    }
    char line[256];
    while (fgets(line, sizeof(line), fp)) dout(door, line);
    fclose(fp);
}

static void local_pvp_duel(Door32 *door, Player *p) {
    char target[PLAYER_NAME_LEN];
    Player foe;
    ask_string("Target player: ", target, sizeof(target));
    if (!find_player(target, &foe, NULL)) {
        dout(door, "Player not found.\n");
        pause_enter();
        return;
    }
    if (strcasecmp(foe.name, p->name) == 0) {
        dout(door, "You cannot duel yourself.\n");
        pause_enter();
        return;
    }
    do_pvp_duel_menu(door, p, &foe);
}

static void queue_interbbs_pvp(Door32 *door, Player *p) {
    Packet k;
    char remote[64];
    char target_player[PLAYER_NAME_LEN];
    FILE *logfp;

    ask_string("Target node/BBS: ", remote, sizeof(remote));
    ask_string("Target player (optional): ", target_player, sizeof(target_player));

    memset(&k, 0, sizeof(k));
    snprintf(k.from_bbs, sizeof(k.from_bbs), "%s", p->bbs_name);
    snprintf(k.from_player, sizeof(k.from_player), "%s", p->name);
    snprintf(k.type, sizeof(k.type), "PVPCHAL");
    snprintf(k.arg1, sizeof(k.arg1), "%s L%u W%u", p->name, p->level, p->wins);
    snprintf(k.arg2, sizeof(k.arg2), "%s", target_player);

    packet_enqueue(&k);
    rdq3_packet_meta_append(&k, remote[0] ? remote : "HUB01");

    logfp = fopen(pvp_log_path(), "a");
    if (logfp) {
        fprintf(logfp, "QUEUED_PVPCHAL from=%s@%s to=%s target=%s\n",
                p->name,
                p->bbs_name,
                remote[0] ? remote : "HUB01",
                target_player[0] ? target_player : "OPEN");
        fclose(logfp);
    }

    dout(door, "InterBBS PvP challenge queued.\n");
    pause_enter();
}

