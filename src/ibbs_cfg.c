#include "../include/rdq3.h"
#include "../include/rdq3_ibbs_cfg.h"

static void trim_ws(char *s) {
    size_t n;
    if (!s) return;
    while (*s == ' ' || *s == '\t') memmove(s, s + 1, strlen(s));
    n = strlen(s);
    while (n && (s[n-1] == '\n' || s[n-1] == '\r' || s[n-1] == ' ' || s[n-1] == '\t')) {
        s[n-1] = 0;
        --n;
    }
}

void rdq3_ibbs_default_cfg(RDQ3IBBSCfg *cfg) {
    memset(cfg, 0, sizeof(*cfg));
    snprintf(cfg->bbs_name, sizeof(cfg->bbs_name), "Unnamed BBS");
    snprintf(cfg->sysop_name, sizeof(cfg->sysop_name), "SysOp");
    snprintf(cfg->node_id, sizeof(cfg->node_id), "NODE1");
    cfg->is_hub = 0;
    snprintf(cfg->in_dir, sizeof(cfg->in_dir), "./ibbs_in");
    snprintf(cfg->out_dir, sizeof(cfg->out_dir), "./ibbs_out");
    snprintf(cfg->archive_dir, sizeof(cfg->archive_dir), "./ibbs_archive");
    snprintf(cfg->bad_dir, sizeof(cfg->bad_dir), "./ibbs_bad");
    snprintf(cfg->routing_file, sizeof(cfg->routing_file), "./routing.txt");
    snprintf(cfg->scores_file, sizeof(cfg->scores_file), "./data/ibbs_scores.txt");
}

int rdq3_ibbs_load_cfg(const char *path, RDQ3IBBSCfg *cfg) {
    FILE *fp;
    char line[512];
    rdq3_ibbs_default_cfg(cfg);
    fp = fopen(path ? path : "cfg/rdq3-ibbs.cfg", "r");
    if (!fp) return 0;
    while (fgets(line, sizeof(line), fp)) {
        char *eq;
        trim_ws(line);
        if (!line[0] || line[0] == '#') continue;
        eq = strchr(line, '=');
        if (!eq) continue;
        *eq++ = 0;
        trim_ws(line);
        trim_ws(eq);
        if (strcasecmp(line, "bbs_name") == 0) snprintf(cfg->bbs_name, sizeof(cfg->bbs_name), "%s", eq);
        else if (strcasecmp(line, "sysop_name") == 0) snprintf(cfg->sysop_name, sizeof(cfg->sysop_name), "%s", eq);
        else if (strcasecmp(line, "node_id") == 0) snprintf(cfg->node_id, sizeof(cfg->node_id), "%s", eq);
        else if (strcasecmp(line, "is_hub") == 0) cfg->is_hub = atoi(eq) ? 1 : 0;
        else if (strcasecmp(line, "in_dir") == 0) snprintf(cfg->in_dir, sizeof(cfg->in_dir), "%s", eq);
        else if (strcasecmp(line, "out_dir") == 0) snprintf(cfg->out_dir, sizeof(cfg->out_dir), "%s", eq);
        else if (strcasecmp(line, "archive_dir") == 0) snprintf(cfg->archive_dir, sizeof(cfg->archive_dir), "%s", eq);
        else if (strcasecmp(line, "bad_dir") == 0) snprintf(cfg->bad_dir, sizeof(cfg->bad_dir), "%s", eq);
        else if (strcasecmp(line, "routing_file") == 0) snprintf(cfg->routing_file, sizeof(cfg->routing_file), "%s", eq);
        else if (strcasecmp(line, "scores_file") == 0) snprintf(cfg->scores_file, sizeof(cfg->scores_file), "%s", eq);
    }
    fclose(fp);
    return 1;
}

int rdq3_ibbs_save_cfg(const char *path, const RDQ3IBBSCfg *cfg) {
    FILE *fp = fopen(path ? path : "cfg/rdq3-ibbs.cfg", "w");
    if (!fp) return 0;
    fprintf(fp, "bbs_name=%s\n", cfg->bbs_name);
    fprintf(fp, "sysop_name=%s\n", cfg->sysop_name);
    fprintf(fp, "node_id=%s\n", cfg->node_id);
    fprintf(fp, "is_hub=%d\n", cfg->is_hub);
    fprintf(fp, "in_dir=%s\n", cfg->in_dir);
    fprintf(fp, "out_dir=%s\n", cfg->out_dir);
    fprintf(fp, "archive_dir=%s\n", cfg->archive_dir);
    fprintf(fp, "bad_dir=%s\n", cfg->bad_dir);
    fprintf(fp, "routing_file=%s\n", cfg->routing_file);
    fprintf(fp, "scores_file=%s\n", cfg->scores_file);
    fclose(fp);
    return 1;
}
