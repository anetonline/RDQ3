#include "../include/rdq3.h"
#include "../include/rdq3_ibbs_cfg.h"

#define FORWARD_QUEUE IBBS_DIR "/forward_queue.txt"
#define FORWARD_LOG   IBBS_DIR "/forward_log.txt"

typedef struct {
    char packet_file[260];
    char source_node[32];
    char target_node[32];
    char type[16];
} ForwardItem;

static void copy_trunc_fwd(char *dst, size_t dstsz, const char *src) {
    size_t n;
    if (!dst || dstsz == 0) return;
    if (!src) { dst[0] = 0; return; }
    n = strlen(src);
    if (n >= dstsz) n = dstsz - 1;
    memcpy(dst, src, n);
    dst[n] = 0;
}

static void trim_fwd(char *s) {
    size_t n;
    if (!s) return;
    while (*s == ' ' || *s == '\t') memmove(s, s + 1, strlen(s));
    n = strlen(s);
    while (n && (s[n-1] == '\n' || s[n-1] == '\r' || s[n-1] == ' ' || s[n-1] == '\t')) {
        s[n-1] = 0;
        --n;
    }
}

static void mkpath_fwd(const char *path) {
    char tmp[512];
    char *p;
    if (!path || !*path) return;
    copy_trunc_fwd(tmp, sizeof(tmp), path);
    for (p = tmp + 1; *p; ++p) {
        if (*p == '/' || *p == '\\') {
            char c = *p;
            *p = 0;
            mkdir_p(tmp);
            *p = c;
        }
    }
    mkdir_p(tmp);
}

static int load_forward_items(ForwardItem *buf, int max) {
    FILE *fp = fopen(FORWARD_QUEUE, "r");
    char line[512];
    int n = 0;
    if (!fp) return 0;
    while (n < max && fgets(line, sizeof(line), fp)) {
        char *p1, *p2, *p3;
        trim_fwd(line);
        if (!line[0]) continue;
        p1 = strchr(line, '|');
        if (!p1) continue;
        *p1++ = 0;
        p2 = strchr(p1, '|');
        if (!p2) continue;
        *p2++ = 0;
        p3 = strchr(p2, '|');
        if (!p3) continue;
        *p3++ = 0;
        memset(&buf[n], 0, sizeof(buf[n]));
        copy_trunc_fwd(buf[n].packet_file, sizeof(buf[n].packet_file), line);
        copy_trunc_fwd(buf[n].source_node, sizeof(buf[n].source_node), p1);
        copy_trunc_fwd(buf[n].target_node, sizeof(buf[n].target_node), p2);
        copy_trunc_fwd(buf[n].type, sizeof(buf[n].type), p3);
        n++;
    }
    fclose(fp);
    return n;
}

static void clear_forward_queue(void) {
    FILE *fp = fopen(FORWARD_QUEUE, "wb");
    if (fp) fclose(fp);
}

static void log_forward(const char *fmt, ...) {
    FILE *fp = fopen(FORWARD_LOG, "a");
    va_list ap;
    if (!fp) return;
    va_start(ap, fmt);
    vfprintf(fp, fmt, ap);
    fprintf(fp, "\n");
    va_end(ap);
    fclose(fp);
}

int rdq3_ibbs_forward_pending(void) {
    RDQ3IBBSCfg cfg;
    ForwardItem items[512];
    int n, moved = 0;
    rdq3_ibbs_load_cfg("cfg/rdq3-ibbs.cfg", &cfg);
    n = load_forward_items(items, 512);
    if (n <= 0) return 0;
    mkpath_fwd(cfg.out_dir);
    for (int i = 0; i < n; ++i) {
        char route_node[32];
        char outdir[512];
        char dest[768];
        if (!rdq3_ibbs_route_target_node(items[i].target_node, route_node, sizeof(route_node)))
            copy_trunc_fwd(route_node, sizeof(route_node), items[i].target_node);
        snprintf(outdir, sizeof(outdir), "%s/%s", cfg.out_dir, route_node);
        mkpath_fwd(outdir);
        snprintf(dest, sizeof(dest), "%s/%s", outdir, items[i].packet_file);
        if (rename(items[i].packet_file, dest) == 0) {
            log_forward("FORWARDED %s src=%s target=%s route=%s type=%s",
                        items[i].packet_file,
                        items[i].source_node,
                        items[i].target_node,
                        route_node,
                        items[i].type);
            moved++;
        } else {
            log_forward("FAILED_FORWARD %s src=%s target=%s type=%s",
                        items[i].packet_file,
                        items[i].source_node,
                        items[i].target_node,
                        items[i].type);
        }
    }
    clear_forward_queue();
    return moved;
}

void rdq3_ibbs_show_forward_log(void) {
    FILE *fp = fopen(FORWARD_LOG, "r");
    char line[512];
    if (!fp) {
        puts("No forward log yet.");
        return;
    }
    while (fgets(line, sizeof(line), fp)) fputs(line, stdout);
    fclose(fp);
}
