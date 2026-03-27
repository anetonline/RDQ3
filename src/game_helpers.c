#include "../include/rdq3.h"

void rdq3_run_dungeon_event(Door32 *door, Player *p) {
    rdq3_dungeon_event(door, p);
}

void rdq3_search_treasure_room(Door32 *door, Player *p) {
    rdq3_treasure_room(door, p);
}

void rdq3_open_locked_chest(Door32 *door, Player *p) {
    rdq3_locked_chest(door, p);
}

void rdq3_show_travel_report(Door32 *door, Player *p) {
    (void)p;
    rdq3_section_title(door, "Travel Report");
    {
        FILE *fp = fopen(DATA_DIR "/travel_report.txt", "r");
        char line[256];
        if (!fp) {
            rdq3_warn(door, "No travel report yet.");
            pause_enter();
            return;
        }
        while (fgets(line, sizeof(line), fp)) dout(door, line);
        fclose(fp);
    }
    pause_enter();
}

void rdq3_show_trade_ledger(Door32 *door, Player *p) {
    (void)p;
    rdq3_section_title(door, "Trade Ledger");
    {
        FILE *fp = fopen(DATA_DIR "/trade_ledger.txt", "r");
        char line[256];
        if (!fp) {
            rdq3_warn(door, "No trade ledger yet.");
            pause_enter();
            return;
        }
        while (fgets(line, sizeof(line), fp)) dout(door, line);
        fclose(fp);
    }
    pause_enter();
}

void rdq3_show_progress_summary(Door32 *door, Player *p) {
    char line[128];
    rdq3_section_title(door, "Progress Summary");
    snprintf(line, sizeof(line), "%u", p->level);
    rdq3_info_line(door, "Level: ", line);
    snprintf(line, sizeof(line), "%u / %u", p->hp, p->max_hp);
    rdq3_info_line(door, "HP: ", line);
    snprintf(line, sizeof(line), "%u", p->gold + p->bank_gold);
    rdq3_info_line(door, "Wealth: ", line);
    snprintf(line, sizeof(line), "%u", p->wins);
    rdq3_info_line(door, "Wins: ", line);
    snprintf(line, sizeof(line), "%u", p->dungeon_depth);
    rdq3_info_line(door, "Dungeon Depth: ", line);
    snprintf(line, sizeof(line), "%s", rdq3_branch_name(p));
    rdq3_info_line(door, "Branch: ", line);
    pause_enter();
}

void rdq3_send_local_mail_ui(Door32 *door, Player *p) {
    char to[64];
    char msg[160];
    FILE *fp;
    ask_string("To: ", to, sizeof(to));
    ask_string("Message: ", msg, sizeof(msg));
    if (!to[0] || !msg[0]) {
        rdq3_warn(door, "Mail cancelled.");
        pause_enter();
        return;
    }
    fp = fopen(DATA_DIR "/local_mail.txt", "a");
    if (!fp) {
        rdq3_warn(door, "Could not write local mail.");
        pause_enter();
        return;
    }
    fprintf(fp, "TO:%s FROM:%s@%s MSG:%s\n", to, p->name, p->bbs_name, msg);
    fclose(fp);
    rdq3_notice(door, "Local mail sent.");
    pause_enter();
}

static const char *local_pvp_challenge_path(void) {
    return DATA_DIR "/pvp/local_challenges.txt";
}

static const char *interbbs_pvp_challenge_path(void) {
    return DATA_DIR "/pvp/challenges.txt";
}

static int pvp_target_matches(const char *target_player, const char *current_player) {
    if (!target_player || !*target_player) return 1;
    if (!current_player || !*current_player) return 0;
    return strcasecmp(target_player, current_player) == 0;
}

static int pvp_take_first_match(const char *path,
                                const char *current_player,
                                char *challenger,
                                size_t challenger_sz,
                                char *from_bbs,
                                size_t from_bbs_sz,
                                char *info,
                                size_t info_sz,
                                int *is_interbbs) {
    FILE *fp, *tmp;
    char line[512];
    int found = 0;

    fp = fopen(path, "r");
    if (!fp) return 0;

    mkdir_p(DATA_DIR "/pvp");
    tmp = fopen(DATA_DIR "/pvp/.tmp_challenges.txt", "w");
    if (!tmp) {
        fclose(fp);
        return 0;
    }

    while (fgets(line, sizeof(line), fp)) {
        char copy[512];
        char *p1, *p2, *p3, *p4;

        snprintf(copy, sizeof(copy), "%s", line);
        trim_newline(copy);

        p1 = strtok(copy, "|");
        p2 = strtok(NULL, "|");
        p3 = strtok(NULL, "|");
        p4 = strtok(NULL, "");

        if (!found && p1 && p2 && p3 && pvp_target_matches(p4, current_player)) {
            snprintf(challenger, challenger_sz, "%s", p1);
            snprintf(from_bbs, from_bbs_sz, "%s", p2);
            snprintf(info, info_sz, "%s", p3);
            if (is_interbbs) *is_interbbs = 1;
            found = 1;
            continue;
        }

        fputs(line, tmp);
    }

    fclose(fp);
    fclose(tmp);

    remove(path);
    rename(DATA_DIR "/pvp/.tmp_challenges.txt", path);

    return found;
}

static int local_take_first_match(const char *current_player,
                                  char *challenger,
                                  size_t challenger_sz,
                                  char *info,
                                  size_t info_sz) {
    FILE *fp, *tmp;
    char line[512];
    int found = 0;

    fp = fopen(local_pvp_challenge_path(), "r");
    if (!fp) return 0;

    mkdir_p(DATA_DIR "/pvp");
    tmp = fopen(DATA_DIR "/pvp/.tmp_local_challenges.txt", "w");
    if (!tmp) {
        fclose(fp);
        return 0;
    }

    while (fgets(line, sizeof(line), fp)) {
        char copy[512];
        char *target_player, *rest, challenger_name[PLAYER_NAME_LEN];
        unsigned lvl = 1, wins = 0;

        snprintf(copy, sizeof(copy), "%s", line);
        trim_newline(copy);

        target_player = strtok(copy, "|");
        rest = strtok(NULL, "");

        if (!found && target_player && pvp_target_matches(target_player, current_player) && rest) {
            challenger_name[0] = 0;
            sscanf(rest, "%31s L%u W%u", challenger_name, &lvl, &wins);

            if (challenger_name[0]) {
                snprintf(challenger, challenger_sz, "%s", challenger_name);
                snprintf(info, info_sz, "%s", rest);
                found = 1;
                continue;
            }
        }

        fputs(line, tmp);
    }

    fclose(fp);
    fclose(tmp);

    remove(local_pvp_challenge_path());
    rename(DATA_DIR "/pvp/.tmp_local_challenges.txt", local_pvp_challenge_path());

    return found;
}

static void build_interbbs_ghost(Player *foe,
                                 const char *challenger,
                                 const char *bbs,
                                 const char *info) {
    unsigned lvl = 1, wins = 0;

    memset(foe, 0, sizeof(*foe));

    if (challenger) snprintf(foe->name, sizeof(foe->name), "%s", challenger);
    if (bbs) snprintf(foe->bbs_name, sizeof(foe->bbs_name), "%s", bbs);

    snprintf(foe->class_name, sizeof(foe->class_name), "Warrior");

    if (info && *info) {
        sscanf(info, "%*s L%u W%u", &lvl, &wins);
    }

    if (lvl == 0) lvl = 1;

    foe->level = lvl;
    foe->wins = wins;
    foe->losses = 0;

    foe->str = 5 + (int)lvl;
    foe->agi = 5 + (int)(lvl / 2);
    foe->max_hp = 30 + (lvl * 8);
    foe->hp = foe->max_hp;
}

void rdq3_show_pvp_queue(Door32 *door) {
    FILE *fp;
    char line[256];
    int shown = 0;

    mkdir_p(DATA_DIR "/pvp");
    rdq3_section_title(door, "Incoming PvP Challenges");

    fp = fopen(local_pvp_challenge_path(), "r");
    if (fp) {
        dout(door, "-- Local Challenges --\n");
        while (fgets(line, sizeof(line), fp)) {
            dout(door, line);
            shown = 1;
        }
        fclose(fp);
    }

    fp = fopen(interbbs_pvp_challenge_path(), "r");
    if (fp) {
        dout(door, "-- InterBBS Challenges --\n");
        while (fgets(line, sizeof(line), fp)) {
            char copy[256];
            char *player, *bbs, *info, *target_player;

            snprintf(copy, sizeof(copy), "%s", line);
            trim_newline(copy);

            player = strtok(copy, "|");
            bbs = strtok(NULL, "|");
            info = strtok(NULL, "|");
            target_player = strtok(NULL, "");

            doutf(door, "%s @ %s\n",
                  player ? player : "?",
                  bbs ? bbs : "?");

            if (info && *info)
                doutf(door, "  %s\n", info);

            if (target_player && *target_player)
                doutf(door, "  Target: %s\n", target_player);

            dout(door, "----------------------------------\n");
            shown = 1;
        }
        fclose(fp);
    }

    if (!shown)
        rdq3_warn(door, "No challengers yet.");

    pause_enter();
}

void rdq3_issue_pvp_challenge(Door32 *door, Player *p) {
    char buf[32];
    char remote[64];
    char target_player[PLAYER_NAME_LEN];
    Packet k;
    FILE *fp;

    mkdir_p(DATA_DIR "/pvp");

    rdq3_section_title(door, "Issue PvP Challenge");
    rdq3_menu_item(door, 1, "Local live-player challenge");
    rdq3_menu_item(door, 2, "InterBBS challenge");
    rdq3_menu_item(door, 3, "Back");
    rdq3_menu_prompt(door);
    dinput(door, buf, sizeof(buf));

    switch (atoi(buf)) {
        case 1: {
            char who[64];
            ask_string("Challenge which online/local player: ", who, sizeof(who));
            if (!who[0]) {
                rdq3_warn(door, "Challenge cancelled.");
                pause_enter();
                return;
            }

            fp = fopen(local_pvp_challenge_path(), "a");
            if (fp) {
                fprintf(fp, "%s|%s L%u W%u\n", who, p->name, p->level, p->wins);
                fclose(fp);
            }

            rdq3_notice(door, "Local PvP challenge posted.");
            pause_enter();
            return;
        }

        case 2:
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

            fp = fopen(DATA_DIR "/pvp_log.txt", "a");
            if (fp) {
                fprintf(fp, "QUEUED_PVPCHAL from=%s@%s to=%s target=%s\n",
                        p->name,
                        p->bbs_name,
                        remote[0] ? remote : "HUB01",
                        target_player[0] ? target_player : "OPEN");
                fclose(fp);
            }

            rdq3_notice(door, "InterBBS PvP challenge queued.");
            pause_enter();
            return;

        default:
            return;
    }
}

void rdq3_accept_pvp_challenge(Door32 *door, Player *p) {
    char buf[32];
    char challenger[PLAYER_NAME_LEN];
    char from_bbs[BBS_NAME_LEN];
    char info[256];

    mkdir_p(DATA_DIR "/pvp");

    rdq3_section_title(door, "Accept PvP Challenge");
    rdq3_menu_item(door, 1, "Accept local live-player challenge");
    rdq3_menu_item(door, 2, "Accept InterBBS challenge");
    rdq3_menu_item(door, 3, "Back");
    rdq3_menu_prompt(door);
    dinput(door, buf, sizeof(buf));

    switch (atoi(buf)) {
        case 1: {
            Player foe;

            if (!local_take_first_match(p->name, challenger, sizeof(challenger), info, sizeof(info))) {
                rdq3_warn(door, "No local challenges waiting for you.");
                pause_enter();
                return;
            }

            if (!find_player(challenger, &foe, NULL)) {
                rdq3_warn(door, "Challenger record not found.");
                pause_enter();
                return;
            }

            if (strcasecmp(foe.name, p->name) == 0) {
                rdq3_warn(door, "You cannot accept a challenge from yourself.");
                pause_enter();
                return;
            }

            do_pvp_duel_menu(door, p, &foe);
            return;
        }

        case 2: {
            Player foe;
            uint32_t old_wins, old_losses;
            Packet k;

            if (!pvp_take_first_match(interbbs_pvp_challenge_path(),
                                      p->name,
                                      challenger, sizeof(challenger),
                                      from_bbs, sizeof(from_bbs),
                                      info, sizeof(info),
                                      NULL)) {
                rdq3_warn(door, "No InterBBS challenges waiting for you.");
                pause_enter();
                return;
            }

            build_interbbs_ghost(&foe, challenger, from_bbs, info);

            old_wins = p->wins;
            old_losses = p->losses;

            do_pvp_duel_menu(door, p, &foe);

            memset(&k, 0, sizeof(k));
            snprintf(k.from_bbs, sizeof(k.from_bbs), "%s", p->bbs_name);
            snprintf(k.from_player, sizeof(k.from_player), "%s", p->name);
            memset(&k, 0, sizeof(k));
            snprintf(k.from_bbs, sizeof(k.from_bbs), "%s", p->bbs_name);
            snprintf(k.from_player, sizeof(k.from_player), "%s", p->name);
            snprintf(k.type, sizeof(k.type), "PVPRESULT");

            if (p->wins > old_wins) {
                snprintf(k.arg1, sizeof(k.arg1), "%s defeated %s", p->name, challenger);
            } else if (p->losses > old_losses) {
                snprintf(k.arg1, sizeof(k.arg1), "%s was defeated by %s", p->name, challenger);
            } else {
                snprintf(k.arg1, sizeof(k.arg1), "%s fought %s", p->name, challenger);
            }

            snprintf(k.arg2, sizeof(k.arg2), "%s@%s", challenger, from_bbs);

            {
                FILE *fp = fopen(DATA_DIR "/pvp_log.txt", "a");
                if (fp) {
                    fprintf(fp, "ABOUT_TO_QUEUE_PVPRESULT from=%s@%s vs=%s@%s text=%s\n",
                            p->name,
                            p->bbs_name,
                            challenger,
                            from_bbs,
                            k.arg1);
                    fclose(fp);
                }
            }

            if (packet_enqueue(&k)) {
                rdq3_packet_meta_append(&k, "HUB01");

                {
                    FILE *fp = fopen(DATA_DIR "/pvp_log.txt", "a");
                    if (fp) {
                        fprintf(fp, "QUEUED_PVPRESULT from=%s@%s vs=%s@%s text=%s\n",
                                p->name,
                                p->bbs_name,
                                challenger,
                                from_bbs,
                                k.arg1);
                        fclose(fp);
                    }
                }
            } else {
                FILE *fp = fopen(DATA_DIR "/pvp_log.txt", "a");
                if (fp) {
                    fprintf(fp, "FAILED_QUEUE_PVPRESULT from=%s@%s vs=%s@%s text=%s\n",
                            p->name,
                            p->bbs_name,
                            challenger,
                            from_bbs,
                            k.arg1);
                    fclose(fp);
                }
            }

            {
                FILE *fp = fopen(DATA_DIR "/pvp_log.txt", "a");
                if (fp) {
                    fprintf(fp, "QUEUED_PVPRESULT from=%s@%s vs=%s@%s text=%s\n",
                            p->name,
                            p->bbs_name,
                            challenger,
                            from_bbs,
                            k.arg1);
                    fclose(fp);
                }
            }

            return;
        }

        default:
            return;
    }
}

void rdq3_show_pvp_rankings(Door32 *door) {
    rdq3_section_title(door, "PvP Rankings");
    {
        Player ps[128];
        int n = list_players(ps, 128);
        for (int i = 0; i < n; ++i) {
            doutf(door, "%2d. %-20s W%-4u L%-4u\n", i + 1, ps[i].name, ps[i].wins, ps[i].losses);
        }
    }
    pause_enter();
}
