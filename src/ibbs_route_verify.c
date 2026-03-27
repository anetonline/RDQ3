#include "../include/rdq3.h"

typedef struct {
    char target[32];
    char route[32];
    char outdir[256];
    int hub;
} RouteRow;

static void ensure_dir_cmd(const char *path) {
    char cmd[512];
    if (!path || !*path) return;
    snprintf(cmd, sizeof(cmd), "mkdir -p \"%s\"", path);
    (void)system(cmd);
}

static int load_route_rows(RouteRow *rows, int max, const char *path) {
    FILE *fp;
    char line[1024];
    int n = 0;

    fp = fopen(path, "r");
    if (!fp) return 0;

    while (fgets(line, sizeof(line), fp) && n < max) {
        char *p1, *p2, *p3, *p4;
        trim_newline(line);
        if (!line[0] || line[0] == '#') continue;

        p1 = strtok(line, "|");
        p2 = strtok(NULL, "|");
        p3 = strtok(NULL, "|");
        p4 = strtok(NULL, "|");

        if (!p1 || !p2 || !p3) continue;

        snprintf(rows[n].target, sizeof(rows[n].target), "%s", p1);
        snprintf(rows[n].route, sizeof(rows[n].route), "%s", p2);
        snprintf(rows[n].outdir, sizeof(rows[n].outdir), "%s", p3);
        rows[n].hub = p4 ? atoi(p4) : 0;
        ++n;
    }

    fclose(fp);
    return n;
}

int rdq3_ibbs_route_lookup(const char *routing_file, const char *target_node, char *route_node, size_t route_node_sz, char *outdir, size_t outdir_sz) {
    RouteRow rows[256];
    int i, n;

    if (!routing_file || !target_node) return 0;
    n = load_route_rows(rows, 256, routing_file);

    for (i = 0; i < n; ++i) {
        if (strcasecmp(rows[i].target, target_node) == 0) {
            if (route_node && route_node_sz) snprintf(route_node, route_node_sz, "%s", rows[i].route);
            if (outdir && outdir_sz) snprintf(outdir, outdir_sz, "%s", rows[i].outdir);
            return 1;
        }
    }
    return 0;
}

void rdq3_ibbs_verify_routing_file(const char *routing_file) {
    RouteRow rows[256];
    int i, n;

    if (!routing_file || !*routing_file) return;
    n = load_route_rows(rows, 256, routing_file);

    for (i = 0; i < n; ++i)
        ensure_dir_cmd(rows[i].outdir);
}
