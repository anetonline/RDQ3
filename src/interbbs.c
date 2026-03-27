#include "../include/rdq3.h"

static void safe_copy(char *dst, size_t dstsz, const char *src) {
    size_t n;
    if (!dst || dstsz == 0) return;
    if (!src) {
        dst[0] = 0;
        return;
    }
    n = strlen(src);
    if (n >= dstsz) n = dstsz - 1;
    memcpy(dst, src, n);
    dst[n] = 0;
}

static void interbbs_queue_listing(Door32 *door) {
    Packet list[256];
    int n = packet_list(list, 256);
    rdq3_section_title(door, "Queued InterBBS Packets");
    if (n <= 0) {
        rdq3_warn(door, "No packets currently queued.");
        pause_enter();
        return;
    }
    for (int i = 0; i < n && i < 50; ++i) {
        doutf(door, "%2d. %-10s %-16s @ %-16s\n",
              i + 1, list[i].type, list[i].from_player, list[i].from_bbs);
    }
    pause_enter();
}

void do_interbbs(Door32 *door, Player *p) {
    char buf[64];
    char remote[64];
    char msg[160];
	char unreadpath[256];
	int unread_count = 0;
	FILE *ufp;

	mkdir_p(DATA_DIR "/mail");
	snprintf(unreadpath, sizeof(unreadpath), DATA_DIR "/mail/%s.unread",
         	p ? p->name : "ALL");

	ufp = fopen(unreadpath, "r");
	if (ufp) {
    	fscanf(ufp, "%d", &unread_count);
    	fclose(ufp);
	}

    rdq3_show_screen("interbbs");

    for (;;) {
        rdq3_maybe_show_menu_art("interbbs");
        if (!rdq3_menu_art_available("interbbs"))
            rdq3_section_title(door, "InterBBS Network");

        rdq3_menu_item(door, 1, "Process inbox");
        rdq3_menu_item(door, 2, "Send gold gift (target BBS)");
        rdq3_menu_item(door, 3, "Post dragon challenge");
        rdq3_menu_item(door, 4, "Send world report");
        rdq3_menu_item(door, 5, "Send rank report");
        rdq3_menu_item(door, 6, "Send beta report / message");
        rdq3_menu_item(door, 7, "Queue listing");
        if (unread_count > 0) {
    		char mail_label[64];
    		snprintf(mail_label, sizeof(mail_label), "View network mail [%d NEW]", unread_count);
    		rdq3_menu_item(door, 8, mail_label);
		} else {
    		rdq3_menu_item(door, 8, "View network mail");
		}
        rdq3_menu_item(door, 9, "Reply to last network mail");
        rdq3_menu_item(door, 10, "Clear network mail");
        rdq3_menu_item(door, 11, "Back");
        rdq3_menu_prompt(door);
        dinput(door, buf, sizeof(buf));

        switch (atoi(buf)) {
            case 1:
                rdq3_ibbs_run_inbound_import();
                interbbs_process_local(p, door);

                unread_count = 0;
                ufp = fopen(unreadpath, "r");
                if (ufp) {
                    fscanf(ufp, "%d", &unread_count);
                    fclose(ufp);
                }

                pause_enter();
                break;

            case 2: {
                Packet k;
                ask_string("Target node/BBS: ", remote, sizeof(remote));
                ask_string("Gold amount: ", buf, sizeof(buf));
                if (!remote[0]) {
                    rdq3_warn(door, "Target required.");
                    pause_enter();
                    break;
                }
                memset(&k, 0, sizeof(k));
                safe_copy(k.from_bbs, sizeof(k.from_bbs), p->bbs_name);
                safe_copy(k.from_player, sizeof(k.from_player), p->name);
                safe_copy(k.type, sizeof(k.type), "GOLDGIFT");
                safe_copy(k.arg1, sizeof(k.arg1), p->name);
                safe_copy(k.arg2, sizeof(k.arg2), remote);
                k.value1 = (uint32_t)atoi(buf);
                rdq3_packet_meta_append(&k, remote);
                if (packet_enqueue(&k)) rdq3_notice(door, "Gold gift packet queued.");
                else rdq3_warn(door, "Could not queue packet.");
                pause_enter();
                break;
            }

            case 3: {
                Packet k;
                ask_string("Target node/BBS: ", remote, sizeof(remote));
                ask_string("Dragon challenge text: ", msg, sizeof(msg));
                memset(&k, 0, sizeof(k));
                safe_copy(k.from_bbs, sizeof(k.from_bbs), p->bbs_name);
                safe_copy(k.from_player, sizeof(k.from_player), p->name);
                safe_copy(k.type, sizeof(k.type), "DRAGONCHAL");
                safe_copy(k.arg1, sizeof(k.arg1), msg);
                rdq3_packet_meta_append(&k, remote[0] ? remote : "BROADCAST");
                packet_enqueue(&k);
                rdq3_notice(door, "Dragon challenge queued.");
                pause_enter();
                break;
            }

            case 4: {
                Packet k;
                ask_string("World report text: ", msg, sizeof(msg));
                memset(&k, 0, sizeof(k));
                safe_copy(k.from_bbs, sizeof(k.from_bbs), p->bbs_name);
                safe_copy(k.from_player, sizeof(k.from_player), p->name);
                safe_copy(k.type, sizeof(k.type), "WORLDREP");
                safe_copy(k.arg1, sizeof(k.arg1), msg);
                rdq3_packet_meta_append(&k, "HUB01");
                packet_enqueue(&k);
                rdq3_notice(door, "World report queued.");
                pause_enter();
                break;
            }

            case 5: {
                Packet k;
                snprintf(msg, sizeof(msg), "%s level=%u wins=%u gold=%u",
                         p->name, p->level, p->wins, p->gold + p->bank_gold);
                memset(&k, 0, sizeof(k));
                safe_copy(k.from_bbs, sizeof(k.from_bbs), p->bbs_name);
                safe_copy(k.from_player, sizeof(k.from_player), p->name);
                safe_copy(k.type, sizeof(k.type), "RANKREP");
                safe_copy(k.arg1, sizeof(k.arg1), msg);
                rdq3_packet_meta_append(&k, "HUB01");
                packet_enqueue(&k);
                rdq3_notice(door, "Rank report queued.");
                pause_enter();
                break;
            }

            case 6: {
                Packet k;
                ask_string("Message text: ", msg, sizeof(msg));
                memset(&k, 0, sizeof(k));
                safe_copy(k.from_bbs, sizeof(k.from_bbs), p->bbs_name);
                safe_copy(k.from_player, sizeof(k.from_player), p->name);
                safe_copy(k.type, sizeof(k.type), "MSG");
                safe_copy(k.arg1, sizeof(k.arg1), msg);
                rdq3_packet_meta_append(&k, "HUB01");
                packet_enqueue(&k);
                rdq3_notice(door, "Beta/message report queued.");
                pause_enter();
                break;
            }

            case 7:
                interbbs_queue_listing(door);
                break;

            case 8: {
                char mailpath[256];
                FILE *fp;
                char line[512];

                mkdir_p(DATA_DIR "/mail");
                snprintf(mailpath, sizeof(mailpath), DATA_DIR "/mail/%s.txt",
                         p ? p->name : "ALL");

                fp = fopen(mailpath, "r");

                dout(door, "== Network Mailbox ==\n");

                if (!fp) {
                    dout(door, "No network mail yet.\n");
                } else {
                    while (fgets(line, sizeof(line), fp)) {
                        char copy[512];
                        char *to, *from, *bbs, *mtext;

                        snprintf(copy, sizeof(copy), "%s", line);
                        trim_newline(copy);

                        to    = strtok(copy, "|");
                        from  = strtok(NULL, "|");
                        bbs   = strtok(NULL, "|");
                        mtext = strtok(NULL, "");

                        doutf(door, "To: %s\n",   to    ? to    : "ALL");
                        doutf(door, "From: %s\n", from  ? from  : "Unknown");
                        doutf(door, "BBS: %s\n",  bbs   ? bbs   : "Unknown");
                        doutf(door, "Msg: %s\n",  mtext ? mtext : "");
                        dout(door, "----------------------------------------\n");
                    }
                    fclose(fp);
                }

                fp = fopen(unreadpath, "w");
                if (fp) fclose(fp);
                remove(unreadpath);
                unread_count = 0;

                pause_enter();
                break;
            }

            case 9: {
                char lastpath[256];
                char line[256];
                char *to_player, *to_bbs;
                FILE *fp;
                char replymsg[160];
                Packet k;

                mkdir_p(DATA_DIR "/mail");
                snprintf(lastpath, sizeof(lastpath), DATA_DIR "/mail/%s.last",
                         p ? p->name : "ALL");

                fp = fopen(lastpath, "r");
                if (!fp || !fgets(line, sizeof(line), fp)) {
                    if (fp) fclose(fp);
                    dout(door, "No previous network sender to reply to.\n");
                    pause_enter();
                    break;
                }
                fclose(fp);

                trim_newline(line);
                to_player = strtok(line, "|");
                to_bbs    = strtok(NULL, "|");

                if (!to_player || !*to_player || !to_bbs || !*to_bbs) {
                    dout(door, "Reply target is invalid.\n");
                    pause_enter();
                    break;
                }

                doutf(door, "Reply to %s @ %s\n", to_player, to_bbs);
                dout(door, "Message: ");
                dinput(door, replymsg, sizeof(replymsg));
                if (!replymsg[0]) {
                    dout(door, "Cancelled.\n");
                    pause_enter();
                    break;
                }

                memset(&k, 0, sizeof(k));
                safe_copy(k.from_bbs, sizeof(k.from_bbs), p->bbs_name);
                safe_copy(k.from_player, sizeof(k.from_player), p->name);
                safe_copy(k.type, sizeof(k.type), "MSG");
                safe_copy(k.arg1, sizeof(k.arg1), replymsg);
                safe_copy(k.arg2, sizeof(k.arg2), to_player);
                packet_enqueue(&k);
                rdq3_packet_meta_append(&k, "HUB01");

                dout(door, "Reply queued.\n");
                pause_enter();
                break;
            }

            case 10: {
                char mailpath[256];
                FILE *fp;

                mkdir_p(DATA_DIR "/mail");
                snprintf(mailpath, sizeof(mailpath), DATA_DIR "/mail/%s.txt",
                         p ? p->name : "ALL");

                fp = fopen(mailpath, "w");
                if (fp) fclose(fp);

                fp = fopen(unreadpath, "w");
                if (fp) fclose(fp);
                remove(unreadpath);
                unread_count = 0;

                dout(door, "Network mail cleared.\n");
                pause_enter();
                break;
            }

            case 11:
                return;
        }
    }
}
