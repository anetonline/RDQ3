#include "../include/rdq3.h"

typedef struct {
    char key[64];
    char val[192];
} kv_t;

static const char *cfg_path(void) {
    return "cfg/rdq3.cfg";
}

static void trim_ws(char *s) {
    size_t n = strlen(s);

    while (n && (s[n - 1] == '\n' || s[n - 1] == '\r' || s[n - 1] == ' ' || s[n - 1] == '\t')) {
        s[n - 1] = 0;
        --n;
    }

    while (*s == ' ' || *s == '\t')
        memmove(s, s + 1, strlen(s));
}

static void copy_trunc_local(char *dst, size_t dstsz, const char *src) {
    size_t i;

    if (!dst || dstsz == 0) return;
    if (!src) {
        dst[0] = 0;
        return;
    }

    for (i = 0; i + 1 < dstsz && src[i]; ++i)
        dst[i] = src[i];

    dst[i] = 0;
}

static int read_cfg(kv_t *buf, int max) {
    FILE *fp = fopen(cfg_path(), "r");
    if (!fp) return 0;

    char line[256];
    int n = 0;

    while (n < max && fgets(line, sizeof(line), fp)) {
        trim_ws(line);
        if (!line[0] || line[0] == '#') continue;

        char *eq = strchr(line, '=');
        if (!eq) continue;

        *eq = 0;
        copy_trunc_local(buf[n].key, sizeof(buf[n].key), line);
        copy_trunc_local(buf[n].val, sizeof(buf[n].val), eq + 1);
        trim_ws(buf[n].key);
        trim_ws(buf[n].val);
        n++;
    }

    fclose(fp);
    return n;
}

static const char *cfg_get(kv_t *buf, int n, const char *key) {
    for (int i = 0; i < n; ++i) {
        if (strcasecmp(buf[i].key, key) == 0)
            return buf[i].val;
    }
    return NULL;
}

int rdq3_cfg_daily_turns(void) {
    kv_t kv[64];
    int n = read_cfg(kv, 64);
    const char *v = cfg_get(kv, n, "daily_turns");
    if (!v || !*v) return 20;
    int x = atoi(v);
    return x > 0 ? x : 20;
}

int rdq3_cfg_intro_delay_ms(void) {
    kv_t kv[64];
    int n = read_cfg(kv, 64);
    const char *v = cfg_get(kv, n, "intro_delay_ms");
    if (!v || !*v) return 1;
    int x = atoi(v);
    return x >= 0 ? x : 1;
}

const char *rdq3_cfg_art_dir(void) {
    static char out[192];
    kv_t kv[64];
    int n = read_cfg(kv, 64);
    const char *v = cfg_get(kv, n, "art_dir");
    if (!v || !*v) return NULL;
    copy_trunc_local(out, sizeof(out), v);
    return out;
}
