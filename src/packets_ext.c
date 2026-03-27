#include "../include/rdq3.h"

#define PKT_META_FILE IBBS_DIR "/queue_meta.txt"

static void trim_nl(char *s) {
    size_t n;
    if (!s) return;

    n = strlen(s);
    while (n && (s[n - 1] == '\n' || s[n - 1] == '\r')) {
        s[n - 1] = 0;
        --n;
    }
}

static int next_packet_id(void) {
    FILE *fp = fopen(PKT_META_FILE, "r");
    char line[256];
    int max_id = 0;

    if (!fp) return 1;

    while (fgets(line, sizeof(line), fp)) {
        int id = 0;
        if (sscanf(line, "%d|", &id) == 1 && id > max_id)
            max_id = id;
    }

    fclose(fp);
    return max_id + 1;
}

void rdq3_packet_meta_append(const Packet *pkt, const char *target_bbs) {
    FILE *fp = fopen(PKT_META_FILE, "a");
    int id;

    if (!fp || !pkt) {
        if (fp) fclose(fp);
        return;
    }

    id = next_packet_id();
    fprintf(fp, "%d|%s|%s|%s|%s\n",
            id,
            (target_bbs && *target_bbs) ? target_bbs : "BROADCAST",
            pkt->type,
            pkt->from_bbs,
            pkt->from_player);
    fclose(fp);
}

int rdq3_packet_meta_list(PacketMeta *buf, int max) {
    FILE *fp = fopen(PKT_META_FILE, "r");
    char line[512];
    int n = 0;

    if (!fp) return 0;

    while (n < max && fgets(line, sizeof(line), fp)) {
        char *p1, *p2, *p3, *p4;

        trim_nl(line);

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

void rdq3_packet_meta_clear(void) {
    FILE *fp = fopen(PKT_META_FILE, "wb");
    if (fp) fclose(fp);
}
