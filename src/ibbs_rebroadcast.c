#include "../include/rdq3.h"
#include "../include/rdq3_ibbs_cfg.h"

#define HUB_STANDINGS_PAYLOAD DATA_DIR "/hub_standings_payload.txt"
#define HUB_WORLD_PAYLOAD     DATA_DIR "/hub_world_payload.txt"
#define HUB_NODE_LIST         "cfg/rdq3-nodes.cfg"
#define IBBS_META_FILE        IBBS_DIR "/queue_meta.txt"
#define IBBS_QUEUE_FILE       IBBS_DIR "/queue.dat"

typedef struct {
    char node_id[32];
    char bbs_name[64];
} HubNode;

static void copy_trunc_rb(char *dst, size_t dstsz, const char *src) {
    size_t n;
    if (!dst || dstsz == 0) return;
    if (!src) { dst[0] = 0; return; }
    n = strlen(src);
    if (n >= dstsz) n = dstsz - 1;
    memcpy(dst, src, n);
    dst[n] = 0;
}

static void truncate_rb(const char *path) {
    FILE *fp = fopen(path, "wb");
    if (fp) fclose(fp);
}

static int load_nodes(HubNode *buf, int max) {
    FILE *fp = fopen(HUB_NODE_LIST, "r");
    char line[256];
    int n = 0;

    if (!fp) return 0;

    while (n < max && fgets(line, sizeof(line), fp)) {
        char *p1, *p2, *p3, *p4;
        trim_newline(line);
        if (!line[0] || line[0] == '#') continue;

        p1 = strtok(line, "|");
        p2 = strtok(NULL, "|");
        p3 = strtok(NULL, "|");
        p4 = strtok(NULL, "|");

        if (!p1 || !p2) continue;

        memset(&buf[n], 0, sizeof(buf[n]));
        copy_trunc_rb(buf[n].node_id, sizeof(buf[n].node_id), p1);
        copy_trunc_rb(buf[n].bbs_name, sizeof(buf[n].bbs_name), p2);
        n++;
    }

    fclose(fp);
    return n;
}

static void append_meta_line(const char *target, const char *type, const char *bbs_name, const char *from_player) {
    FILE *mf = fopen(IBBS_META_FILE, "a");
    if (!mf) return;
    fprintf(mf, "0|%s|%s|%s|%s\n",
            (target && *target) ? target : "HUB01",
            type ? type : "GENERIC",
            bbs_name ? bbs_name : "Hub",
            from_player ? from_player : "SysOp");
    fclose(mf);
}

static void append_queue_packet(const char *target, const char *type, const char *from_bbs, const char *from_player, const char *text) {
    Packet pkt;
    FILE *qf;
    memset(&pkt, 0, sizeof(pkt));
    snprintf(pkt.from_bbs, sizeof(pkt.from_bbs), "%s", from_bbs ? from_bbs : "Hub");
    snprintf(pkt.from_player, sizeof(pkt.from_player), "%s", from_player ? from_player : "SysOp");
    snprintf(pkt.type, sizeof(pkt.type), "%s", type ? type : "GENERIC");
    snprintf(pkt.arg1, sizeof(pkt.arg1), "%s", text ? text : "");
    qf = fopen(IBBS_QUEUE_FILE, "ab");
    if (!qf) return;
    fwrite(&pkt, sizeof(pkt), 1, qf);
    fclose(qf);
    append_meta_line(target, type, from_bbs, from_player);
}

void rdq3_ibbs_build_standings_payload(void) {
    FILE *src = fopen(DATA_DIR "/ibbs_scores_sorted.txt", "r");
    FILE *dst;
    char line[256];
    int lines = 0;
    truncate_rb(HUB_STANDINGS_PAYLOAD);
    if (!src) return;
    dst = fopen(HUB_STANDINGS_PAYLOAD, "w");
    if (!dst) {
        fclose(src);
        return;
    }
    while (lines < 25 && fgets(line, sizeof(line), src)) {
        fputs(line, dst);
        lines++;
    }
    fclose(src);
    fclose(dst);
}

void rdq3_ibbs_build_world_payload(void) {
    FILE *dst;
    truncate_rb(HUB_WORLD_PAYLOAD);
    dst = fopen(HUB_WORLD_PAYLOAD, "w");
    if (!dst) return;
    fprintf(dst, "Realm Bulletin\n");
    fprintf(dst, "Top standings were refreshed by the hub.\n");
    fprintf(dst, "Guild wars, dragons, and world reports continue across the network.\n");
    fclose(dst);
}

void rdq3_ibbs_rebroadcast_hub_data(void) {
    RDQ3IBBSCfg cfg;
    HubNode nodes[256];
    int n;
    FILE *sf;
    FILE *wf;
    char standings[2048] = {0};
    char worldtxt[1024] = {0};
    size_t r;

    rdq3_ibbs_load_cfg("cfg/rdq3-ibbs.cfg", &cfg);
    if (!cfg.is_hub) return;

    rdq3_ibbs_build_standings_payload();
    rdq3_ibbs_build_world_payload();

    sf = fopen(HUB_STANDINGS_PAYLOAD, "r");
    if (sf) {
        r = fread(standings, 1, sizeof(standings) - 1, sf);
        standings[r] = 0;
        fclose(sf);
    }
    wf = fopen(HUB_WORLD_PAYLOAD, "r");
    if (wf) {
        r = fread(worldtxt, 1, sizeof(worldtxt) - 1, wf);
        worldtxt[r] = 0;
        fclose(wf);
    }

    n = load_nodes(nodes, 256);
    for (int i = 0; i < n; ++i) {
        if (strcasecmp(nodes[i].node_id, cfg.node_id) == 0) continue;
        if (standings[0]) append_queue_packet(nodes[i].node_id, "STANDREP", cfg.bbs_name, cfg.sysop_name, standings);
        if (worldtxt[0]) append_queue_packet(nodes[i].node_id, "WORLDNEWS", cfg.bbs_name, cfg.sysop_name, worldtxt);
    }
    rdq3_ibbs_build_from_queue("cfg/rdq3-nodes.cfg", "ibbs/out");
}
