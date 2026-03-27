#include "../include/rdq3.h"
#include "../include/rdq3_ibbs.h"
#include "../include/rdq3_ibbs_cfg.h"

#define IBBS_NET_SCORES DATA_DIR "/ibbs_scores.txt"
#define IBBS_NET_ROUTES "cfg/rdq3-routes.cfg"
#define PLAYER_FILE DATA_DIR "/players.dat"

typedef struct {
    char node_id[32];
    char hub_id[32];
    int direct;
} RDQ3Route;

static void copy_trunc_net(char *dst, size_t dstsz, const char *src) {
    size_t n;
    if (!dst || dstsz == 0) return;
    if (!src) { dst[0] = 0; return; }
    n = strlen(src);
    if (n >= dstsz) n = dstsz - 1;
    memcpy(dst, src, n);
    dst[n] = 0;
}

static void trim_ws_net(char *s) {
    size_t n;
    if (!s) return;
    while (*s == ' ' || *s == '\t') memmove(s, s + 1, strlen(s));
    n = strlen(s);
    while (n && (s[n-1] == '\n' || s[n-1] == '\r' || s[n-1] == ' ' || s[n-1] == '\t')) {
        s[n-1] = 0;
        --n;
    }
}

static void truncate_file_net(const char *path) {
    FILE *fp = fopen(path, "wb");
    if (fp) fclose(fp);
}

static int load_routes(RDQ3Route *buf, int max) {
    FILE *fp = fopen(IBBS_NET_ROUTES, "r");
    char line[256];
    int n = 0;
    if (!fp) return 0;
    while (n < max && fgets(line, sizeof(line), fp)) {
        char *eq, *comma;
        trim_ws_net(line);
        if (!line[0] || line[0] == '#') continue;
        eq = strchr(line, '=');
        if (!eq) continue;
        *eq++ = 0;
        comma = strchr(eq, ',');
        memset(&buf[n], 0, sizeof(buf[n]));
        copy_trunc_net(buf[n].node_id, sizeof(buf[n].node_id), line);
        if (comma) {
            *comma++ = 0;
            copy_trunc_net(buf[n].hub_id, sizeof(buf[n].hub_id), eq);
            buf[n].direct = atoi(comma) ? 1 : 0;
        } else {
            copy_trunc_net(buf[n].hub_id, sizeof(buf[n].hub_id), eq);
            buf[n].direct = 0;
        }
        n++;
    }
    fclose(fp);
    return n;
}

static int find_route_for_target(const char *target, RDQ3Route *out) {
    RDQ3Route routes[256];
    int n = load_routes(routes, 256);
    for (int i = 0; i < n; ++i) {
        if (strcasecmp(routes[i].node_id, target) == 0) {
            if (out) *out = routes[i];
            return 1;
        }
    }
    return 0;
}

static int cfg_node_info(RDQ3IBBSCfg *cfg) {
    return rdq3_ibbs_load_cfg("cfg/rdq3-ibbs.cfg", cfg);
}

static void append_score_line(const char *node_id, const char *player, const char *bbs, uint32_t level, uint32_t wins, uint32_t wealth) {
    FILE *fp = fopen(IBBS_NET_SCORES, "a");
    if (!fp) return;
    fprintf(fp, "%s|%s|%s|%u|%u|%u\n", node_id, player, bbs, level, wins, wealth);
    fclose(fp);
}

void rdq3_ibbs_export_score_snapshot(void) {
    RDQ3IBBSCfg cfg;
    FILE *fp;
    Player p;

    if (!cfg_node_info(&cfg)) rdq3_ibbs_default_cfg(&cfg);
    truncate_file_net(IBBS_NET_SCORES);

    fp = fopen(PLAYER_FILE, "rb");
    if (!fp) return;

    while (fread(&p, sizeof(Player), 1, fp) == 1) {
        if (p.deleted) continue;
        append_score_line(cfg.node_id, p.name, cfg.bbs_name, p.level, p.wins, p.gold + p.bank_gold);
    }
    fclose(fp);
}

int rdq3_ibbs_route_target_node(const char *target_node, char *route_node, size_t route_node_sz) {
    RDQ3IBBSCfg cfg;
    RDQ3Route rt;
    if (!cfg_node_info(&cfg)) rdq3_ibbs_default_cfg(&cfg);
    if (cfg.is_hub) {
        copy_trunc_net(route_node, route_node_sz, target_node);
        return 1;
    }
    if (find_route_for_target(target_node, &rt)) {
        if (rt.direct || !rt.hub_id[0]) copy_trunc_net(route_node, route_node_sz, target_node);
        else copy_trunc_net(route_node, route_node_sz, rt.hub_id);
        return 1;
    }
    copy_trunc_net(route_node, route_node_sz, target_node);
    return 1;
}

int rdq3_ibbs_should_forward(const char *target_node) {
    RDQ3IBBSCfg cfg;
    if (!cfg_node_info(&cfg)) rdq3_ibbs_default_cfg(&cfg);
    if (cfg.is_hub) {
        if (strcasecmp(target_node, cfg.node_id) != 0) return 1;
    }
    return 0;
}
