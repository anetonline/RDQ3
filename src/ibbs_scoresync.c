#include "../include/rdq3.h"
#include "../include/rdq3_ibbs_cfg.h"

#define IBBS_SCORE_RELAY   IBBS_DIR "/score_relay.txt"
#define IBBS_SCORE_MASTER  DATA_DIR "/ibbs_scores_master.txt"
#define IBBS_SCORE_SORTED  DATA_DIR "/ibbs_scores_sorted.txt"
#define PLAYER_FILE        DATA_DIR "/players.dat"

typedef struct {
    char node_id[32];
    char player[32];
    char bbs[64];
    uint32_t level;
    uint32_t wins;
    uint32_t wealth;
} ScoreRow;

static void copy_trunc_score(char *dst, size_t dstsz, const char *src) {
    size_t n;
    if (!dst || dstsz == 0) return;
    if (!src) { dst[0] = 0; return; }
    n = strlen(src);
    if (n >= dstsz) n = dstsz - 1;
    memcpy(dst, src, n);
    dst[n] = 0;
}

static void truncate_score_file(const char *path) {
    FILE *fp = fopen(path, "wb");
    if (fp) fclose(fp);
}

static int score_cmp(const void *a, const void *b) {
    const ScoreRow *x = (const ScoreRow *)a;
    const ScoreRow *y = (const ScoreRow *)b;
    if (x->level != y->level) return (y->level > x->level) - (y->level < x->level);
    if (x->wins  != y->wins)  return (y->wins  > x->wins)  - (y->wins  < x->wins);
    if (x->wealth!= y->wealth)return (y->wealth> x->wealth)- (y->wealth< x->wealth);
    return strcasecmp(x->player, y->player);
}

void rdq3_ibbs_export_scores_to_relay(void) {
    RDQ3IBBSCfg cfg;
    FILE *fp;
    Player p;
    rdq3_ibbs_load_cfg("cfg/rdq3-ibbs.cfg", &cfg);
    truncate_score_file(IBBS_SCORE_RELAY);
    fp = fopen(PLAYER_FILE, "rb");
    if (!fp) return;
    while (fread(&p, sizeof(Player), 1, fp) == 1) {
        FILE *out;
        if (p.deleted) continue;
        out = fopen(IBBS_SCORE_RELAY, "a");
        if (!out) continue;
        fprintf(out, "%s|%s|%s|%u|%u|%u\n",
                cfg.node_id, p.name, cfg.bbs_name, p.level, p.wins, p.gold + p.bank_gold);
        fclose(out);
    }
    fclose(fp);
}

void rdq3_ibbs_merge_score_relay(void) {
    FILE *fp = fopen(IBBS_SCORE_RELAY, "r");
    FILE *out;
    char line[512];
    if (!fp) return;
    out = fopen(IBBS_SCORE_MASTER, "a");
    if (!out) {
        fclose(fp);
        return;
    }
    while (fgets(line, sizeof(line), fp)) fputs(line, out);
    fclose(fp);
    fclose(out);
}

void rdq3_ibbs_sort_master_scores(void) {
    ScoreRow rows[2048];
    int n = 0;
    FILE *fp = fopen(IBBS_SCORE_MASTER, "r");
    char line[512];
    if (!fp) return;
    while (n < 2048 && fgets(line, sizeof(line), fp)) {
        char *p1, *p2, *p3, *p4, *p5;
        p1 = strchr(line, '|'); if (!p1) continue; *p1++ = 0;
        p2 = strchr(p1, '|');   if (!p2) continue; *p2++ = 0;
        p3 = strchr(p2, '|');   if (!p3) continue; *p3++ = 0;
        p4 = strchr(p3, '|');   if (!p4) continue; *p4++ = 0;
        p5 = strchr(p4, '|');   if (!p5) continue; *p5++ = 0;
        trim_newline(p5);
        memset(&rows[n], 0, sizeof(rows[n]));
        copy_trunc_score(rows[n].node_id, sizeof(rows[n].node_id), line);
        copy_trunc_score(rows[n].player, sizeof(rows[n].player), p1);
        copy_trunc_score(rows[n].bbs, sizeof(rows[n].bbs), p2);
        rows[n].level = (uint32_t)atoi(p3);
        rows[n].wins = (uint32_t)atoi(p4);
        rows[n].wealth = (uint32_t)atoi(p5);
        n++;
    }
    fclose(fp);
    qsort(rows, (size_t)n, sizeof(rows[0]), score_cmp);
    fp = fopen(IBBS_SCORE_SORTED, "w");
    if (!fp) return;
    for (int i = 0; i < n; ++i) {
        fprintf(fp, "%3d. %-20s L%-3u W%-4u G%-8u %-20s [%s]\n",
                i + 1,
                rows[i].player,
                rows[i].level,
                rows[i].wins,
                rows[i].wealth,
                rows[i].bbs,
                rows[i].node_id);
    }
    fclose(fp);
}
