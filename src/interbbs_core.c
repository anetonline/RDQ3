#include "../include/rdq3.h"

#define PKT_FILE  IBBS_DIR "/queue.dat"
#define META_FILE IBBS_DIR "/queue_meta.txt"

typedef struct {
    int id;
    char target_bbs[BBS_NAME_LEN];
    char type[32];
    char from_bbs[BBS_NAME_LEN];
    char from_player[PLAYER_NAME_LEN];
} MetaLine;

static void trim_ibbs(char *s) {
    size_t n;
    if (!s) return;
    n = strlen(s);
    while (n && (s[n-1] == '\n' || s[n-1] == '\r')) {
        s[n-1] = 0;
        --n;
    }
}

static int load_meta(MetaLine *buf, int max) {
    FILE *fp = fopen(META_FILE, "r");
    char line[512];
    int n = 0;

    if (!fp) return 0;

    while (n < max && fgets(line, sizeof(line), fp)) {
        char *p1, *p2, *p3, *p4;
        trim_ibbs(line);

        p1 = strchr(line, '|');
        if (!p1) continue;
        *p1++ = 0;

        p2 = strchr(p1, '|');
        if (!p2) continue;
        *p2++ = 0;

        p3 = strchr(p2, '|');
        if (!p3) continue;
        *p3++ = 0;

        p4 = strchr(p3, '|');
        if (!p4) continue;
        *p4++ = 0;

        memset(&buf[n], 0, sizeof(buf[n]));
        buf[n].id = atoi(line);
        snprintf(buf[n].target_bbs, sizeof(buf[n].target_bbs), "%s", p1);
        snprintf(buf[n].type, sizeof(buf[n].type), "%s", p2);
        snprintf(buf[n].from_bbs, sizeof(buf[n].from_bbs), "%s", p3);
        snprintf(buf[n].from_player, sizeof(buf[n].from_player), "%s", p4);
        n++;
    }

    fclose(fp);
    return n;
}

static int target_matches(Player *p, const char *target) {
    char node_id[64] = {0};
    FILE *fp;
    char line[256];

    if (!target || !*target) return 1;
    if (strcasecmp(target, "BROADCAST") == 0) return 1;
    if (p && strcasecmp(target, p->bbs_name) == 0) return 1;

    fp = fopen("cfg/rdq3-ibbs.cfg", "r");
    if (fp) {
        while (fgets(line, sizeof(line), fp)) {
            if (strncmp(line, "node_id=", 8) == 0) {
                char *v = line + 8;
                trim_newline(v);
                snprintf(node_id, sizeof(node_id), "%s", v);
                break;
            }
        }
        fclose(fp);
    }

    if (node_id[0] && strcasecmp(target, node_id) == 0) return 1;
    return 0;
}

int packet_enqueue(const Packet *pkt) {
    FILE *fp;

    if (!pkt) return 0;

    fp = fopen(PKT_FILE, "ab");
    if (!fp) return 0;

    if (fwrite(pkt, sizeof(*pkt), 1, fp) != 1) {
        fclose(fp);
        return 0;
    }

    fclose(fp);
    return 1;
}

int packet_list(Packet *buf, int max) {
    FILE *fp = fopen(PKT_FILE, "rb");
    int n = 0;

    if (!fp) return 0;

    while (n < max && fread(&buf[n], sizeof(Packet), 1, fp) == 1)
        n++;

    fclose(fp);
    return n;
}

void interbbs_process_local(Player *p, Door32 *door) {
    Packet pkts[512], keep_pkts[512];
    MetaLine metas[512], keep_metas[512];
    int n, m, keep_n = 0, shown = 0;

    n = packet_list(pkts, 512);
    m = load_meta(metas, 512);

    for (int i = 0; i < n; ++i) {
        const char *target = (i < m) ? metas[i].target_bbs : "BROADCAST";
        int for_here = target_matches(p, target);

        if (!for_here) {
            keep_pkts[keep_n] = pkts[i];
            if (i < m) keep_metas[keep_n] = metas[i];
            else memset(&keep_metas[keep_n], 0, sizeof(keep_metas[keep_n]));
            keep_n++;
            continue;
        }

        shown = 1;

        if (strcasecmp(pkts[i].type, "GOLDGIFT") == 0) {
            if (p && strcasecmp(pkts[i].arg1, p->name) == 0) {
                p->gold += pkts[i].value1;
                save_player(p);
                doutf(door, "Gold gift received: %u from %s@%s\n",
                      pkts[i].value1, pkts[i].from_player, pkts[i].from_bbs);
            }

        } else if (strcasecmp(pkts[i].type, "SYSBCAST") == 0) {
            doutf(door, "[Broadcast] %s@%s: %s\n",
                  pkts[i].from_player, pkts[i].from_bbs, pkts[i].arg1);

        } else if (strcasecmp(pkts[i].type, "RANKSYNC") == 0) {
            doutf(door, "[Rank Sync] %s@%s requested a ranking refresh.\n",
                  pkts[i].from_player, pkts[i].from_bbs);

        } else if (strcasecmp(pkts[i].type, "DRAGONCHAL") == 0) {
            doutf(door, "[Dragon Challenge] %s@%s: %s\n",
                  pkts[i].from_player, pkts[i].from_bbs, pkts[i].arg1);

        } else if (strcasecmp(pkts[i].type, "WORLDREP") == 0) {
            doutf(door, "[World Report] %s@%s: %s\n",
                  pkts[i].from_player, pkts[i].from_bbs, pkts[i].arg1);

        } else if (strcasecmp(pkts[i].type, "RANKREP") == 0) {
            doutf(door, "[Rank Report] %s@%s: %s\n",
                  pkts[i].from_player, pkts[i].from_bbs, pkts[i].arg1);

        } else if (strcasecmp(pkts[i].type, "MSG") == 0) {
            char mailpath[256];
            FILE *fp;

            mkdir_p(DATA_DIR "/mail");
            snprintf(mailpath, sizeof(mailpath), DATA_DIR "/mail/%s.txt",
                     p ? p->name : "ALL");

            fp = fopen(mailpath, "a");
            if (fp) {
                fprintf(fp, "%s|%s|%s|%s\n",
                        p ? p->name : "ALL",
                        pkts[i].from_player,
                        pkts[i].from_bbs,
                        pkts[i].arg1);
                fclose(fp);
            }

            {
                char replypath[256];
                FILE *rfp;

                mkdir_p(DATA_DIR "/mail");
                snprintf(replypath, sizeof(replypath), DATA_DIR "/mail/%s.last",
                         p ? p->name : "ALL");

                rfp = fopen(replypath, "w");
                if (rfp) {
                    fprintf(rfp, "%s|%s\n",
                            pkts[i].from_player,
                            pkts[i].from_bbs);
                    fclose(rfp);
                }
            }

            {
                char unreadpath[256];
                FILE *ufp;
                int unread_count = 0;

                mkdir_p(DATA_DIR "/mail");
                snprintf(unreadpath, sizeof(unreadpath), DATA_DIR "/mail/%s.unread",
                         p ? p->name : "ALL");

                ufp = fopen(unreadpath, "r");
                if (ufp) {
                    fscanf(ufp, "%d", &unread_count);
                    fclose(ufp);
                }

                unread_count++;

                ufp = fopen(unreadpath, "w");
                if (ufp) {
                    fprintf(ufp, "%d\n", unread_count);
                    fclose(ufp);
                }
            }

            doutf(door, "[Network Mail] %s@%s: %s\n",
                  pkts[i].from_player, pkts[i].from_bbs, pkts[i].arg1);

        } else if (strcasecmp(pkts[i].type, "PVPCHAL") == 0) {
            FILE *fp;
            mkdir_p(DATA_DIR "/pvp");
            fp = fopen(DATA_DIR "/pvp/challenges.txt", "a");
            if (fp) {
                fprintf(fp, "%s|%s|%s|%s\n",
                        pkts[i].from_player,
                        pkts[i].from_bbs,
                        pkts[i].arg1,
                        pkts[i].arg2);
                fclose(fp);
            }

            doutf(door, "[PvP Challenge] %s@%s\n",
                  pkts[i].from_player,
                  pkts[i].from_bbs);
                  
        } else if (strcasecmp(pkts[i].type, "PVPRESULT") == 0) {
            FILE *fp;
            mkdir_p(DATA_DIR "/pvp");
            fp = fopen(DATA_DIR "/pvp/results.txt", "a");
            if (fp) {
                fprintf(fp, "%s|%s|%s|%s\n",
                        pkts[i].from_player,
                        pkts[i].from_bbs,
                        pkts[i].arg1,
                        pkts[i].arg2);
                fclose(fp);
            }

            doutf(door, "[PvP Result] %s@%s: %s\n",
                  pkts[i].from_player,
                  pkts[i].from_bbs,
                  pkts[i].arg1);

        } else if (strcasecmp(pkts[i].type, "STANDREP") == 0) {
            FILE *fp = fopen(DATA_DIR "/ibbs_scores_sorted.txt", "w");
            if (fp) {
                fprintf(fp, "%s", pkts[i].arg1);
                fclose(fp);
            }
            doutf(door, "[Standings] updated from %s@%s\n",
                  pkts[i].from_player, pkts[i].from_bbs);

        } else if (strcasecmp(pkts[i].type, "WORLDNEWS") == 0) {
            FILE *fp = fopen(DATA_DIR "/hub_world_news.txt", "w");
            if (fp) {
                fprintf(fp, "%s", pkts[i].arg1);
                fclose(fp);
            }
            doutf(door, "[World News] updated from %s@%s\n",
                  pkts[i].from_player, pkts[i].from_bbs);

        } else {
            doutf(door, "[Packet %s] %s@%s\n",
                  pkts[i].type, pkts[i].from_player, pkts[i].from_bbs);
        }
    }

    if (!shown)
        rdq3_warn(door, "No local InterBBS packets to process.");

    {
        FILE *fp = fopen(PKT_FILE, "wb");
        if (fp) {
            if (keep_n > 0)
                fwrite(keep_pkts, sizeof(Packet), (size_t)keep_n, fp);
            fclose(fp);
        }
    }

    {
        FILE *fp = fopen(META_FILE, "w");
        if (fp) {
            for (int i = 0; i < keep_n; ++i) {
                fprintf(fp, "%d|%s|%s|%s|%s\n",
                        keep_metas[i].id,
                        keep_metas[i].target_bbs[0] ? keep_metas[i].target_bbs : "BROADCAST",
                        keep_metas[i].type[0] ? keep_metas[i].type : keep_pkts[i].type,
                        keep_metas[i].from_bbs[0] ? keep_metas[i].from_bbs : keep_pkts[i].from_bbs,
                        keep_metas[i].from_player[0] ? keep_metas[i].from_player : keep_pkts[i].from_player);
            }
            fclose(fp);
        }
    }
}
