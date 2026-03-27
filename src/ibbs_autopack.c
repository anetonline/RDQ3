#include "../include/rdq3.h"

static int cfg_get_bool_local(const char *key, int defval) {
    FILE *fp = fopen("cfg/rdq3.cfg", "r");
    char line[512];
    size_t klen = strlen(key);
    int out = defval;
    if (!fp) return defval;
    while (fgets(line, sizeof(line), fp)) {
        trim_newline(line);
        if (strncmp(line, key, klen) == 0 && line[klen] == '=') {
            char *v = line + klen + 1;
            out = atoi(v) ? 1 : 0;
            break;
        }
    }
    fclose(fp);
    return out;
}

static int cfg_get_str_local(const char *key, char *out, size_t outsz, const char *defval) {
    FILE *fp = fopen("cfg/rdq3.cfg", "r");
    char line[512];
    size_t klen = strlen(key);
    if (!out || outsz == 0) return 0;
    out[0] = 0;
    if (!fp) {
        if (defval) snprintf(out, outsz, "%s", defval);
        return defval && *defval;
    }
    while (fgets(line, sizeof(line), fp)) {
        char *v;
        trim_newline(line);
        if (!(strncmp(line, key, klen) == 0 && line[klen] == '=')) continue;
        v = line + klen + 1;
        while (*v == ' ' || *v == '\t') ++v;
        snprintf(out, outsz, "%s", v);
        fclose(fp);
        return *out != 0;
    }
    fclose(fp);
    if (defval) snprintf(out, outsz, "%s", defval);
    return defval && *defval;
}

static int file_exists_local(const char *path) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return 0;
    fclose(fp);
    return 1;
}

static void ibbs_append_log_local(const char *msg) {
    FILE *fp = fopen(DATA_DIR "/ibbs_autopack.log", "a");
    if (!fp) return;
    fprintf(fp, "%s\n", msg);
    fclose(fp);
}

static int run_ibbs_cmd_local(const char *verb) {
    char ibbs_bin[256];
    char cmd[512];
    if (!cfg_get_bool_local("ibbs_enabled", 0)) return 0;
    cfg_get_str_local("ibbs_tool", ibbs_bin, sizeof(ibbs_bin), "build/rdq3-ibbs");
    if (!file_exists_local(ibbs_bin)) {
        ibbs_append_log_local("IBBS enabled but rdq3-ibbs binary was not found.");
        return -1;
    }
    snprintf(cmd, sizeof(cmd), "%s %s > /dev/null 2>&1", ibbs_bin, verb);
    return system(cmd);
}

void rdq3_ibbs_autopack_login(Door32 *door, Player *p) {
    char line[256];
    if (!cfg_get_bool_local("ibbs_enabled", 0)) return;
    snprintf(line, sizeof(line), "LOGIN autopack start for %s@%s", p ? p->name : "unknown", p ? p->bbs_name : "unknown");
    ibbs_append_log_local(line);
    (void)run_ibbs_cmd_local("in");
    (void)run_ibbs_cmd_local("out");
    if (door) rdq3_notice(door, "InterBBS packet sync completed.");
}

void rdq3_ibbs_autopack_logout(Player *p) {
    char line[256];
    if (!cfg_get_bool_local("ibbs_enabled", 0)) return;
    snprintf(line, sizeof(line), "LOGOUT autopack start for %s@%s", p ? p->name : "unknown", p ? p->bbs_name : "unknown");
    ibbs_append_log_local(line);
    (void)run_ibbs_cmd_local("out");
}
