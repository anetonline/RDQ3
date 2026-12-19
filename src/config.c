/* RDQ3 -- cfg/rdq3.cfg, read once per session.  key=value lines, # comments. */
#include "../include/rdq3.h"

#define CFG_MAX 64
typedef struct { char key[48], val[160]; } Kv;
static Kv g_kv[CFG_MAX];
static int g_n = -1;

static void trim(char *s)
{
    size_t n = strlen(s), a = 0;
    while (n && (s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\r' || s[n - 1] == '\n')) s[--n] = 0;
    while (s[a] == ' ' || s[a] == '\t') a++;
    if (a) memmove(s, s + a, strlen(s + a) + 1);
}

static void load(void)
{
    FILE *f;
    char line[256];
    if (g_n >= 0) return;
    g_n = 0;
    f = fopen("cfg/rdq3.cfg", "r");
    if (!f) return;
    while (g_n < CFG_MAX && fgets(line, sizeof line, f)) {
        char *eq;
        trim(line);
        if (!line[0] || line[0] == '#' || !(eq = strchr(line, '='))) continue;
        *eq = 0;
        trim(line);
        trim(eq + 1);
        snprintf(g_kv[g_n].key, sizeof g_kv[g_n].key, "%.47s", line);
        snprintf(g_kv[g_n].val, sizeof g_kv[g_n].val, "%s", eq + 1);
        g_n++;
    }
    fclose(f);
}

const char *cfg_str(const char *key, const char *def)
{
    int i;
    load();
    for (i = 0; i < g_n; i++)
        if (!strcasecmp(g_kv[i].key, key) && g_kv[i].val[0]) return g_kv[i].val;
    return def;
}

int cfg_int(const char *key, int def)
{
    const char *v = cfg_str(key, NULL);
    return v ? atoi(v) : def;
}

int cfg_has_value(const char *key, const char *value)
{
    int i;
    load();
    for (i = 0; i < g_n; i++)
        if (!strcasecmp(g_kv[i].key, key) && !strcasecmp(g_kv[i].val, value)) return 1;
    return 0;
}

const char *rdq3_cfg_bbs_name(void)
{
    return cfg_str("bbs_name", "Local BBS");
}
