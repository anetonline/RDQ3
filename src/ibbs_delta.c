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
            out = atoi(line + klen + 1) ? 1 : 0;
            break;
        }
    }
    fclose(fp);
    return out;
}

static void safe_copy(char *dst, size_t dstsz, const char *src) {
    if (!dst || dstsz == 0) return;
    if (!src) src = "";
    snprintf(dst, dstsz, "%s", src);
}

static void queue_delta_packet(Player *p, const char *ptype, const char *a1, const char *a2, uint32_t v1, uint32_t v2) {
    Packet k;
    memset(&k, 0, sizeof(k));
    safe_copy(k.from_bbs, sizeof(k.from_bbs), p ? p->bbs_name : "");
    safe_copy(k.from_player, sizeof(k.from_player), p ? p->name : "");
    safe_copy(k.type, sizeof(k.type), ptype);
    safe_copy(k.arg1, sizeof(k.arg1), a1);
    safe_copy(k.arg2, sizeof(k.arg2), a2);
    k.value1 = v1;
    k.value2 = v2;
    rdq3_packet_meta_append(&k, "HUB01");
    (void)packet_enqueue(&k);
}

void rdq3_ibbs_queue_login_heartbeat(Player *p) {
    if (!p) return;
    if (!cfg_get_bool_local("ibbs_enabled", 0)) return;
    if (!cfg_get_bool_local("ibbs_queue_login_heartbeat", 1)) return;
    queue_delta_packet(p, "LOGIN", p->class_name, "heartbeat", p->level, 0);
}

void rdq3_ibbs_queue_player_delta(Player *p) {
    char a1[128], a2[128];
    if (!p) return;
    if (!cfg_get_bool_local("ibbs_enabled", 0)) return;
    if (!cfg_get_bool_local("ibbs_queue_player_delta_on_save", 1)) return;
    snprintf(a1, sizeof(a1), "L%u HP%u/%u G%u BG%u", p->level, p->hp, p->max_hp, p->gold, p->bank_gold);
    snprintf(a2, sizeof(a2), "W%u L%u D%u", p->wins, p->losses, p->dungeon_depth);
    queue_delta_packet(p, "PLAYERDELTA", a1, a2, p->exp, p->guild_id);
}

void rdq3_ibbs_queue_world_delta(Player *p) {
    char a1[128], a2[128];
    if (!p) return;
    if (!cfg_get_bool_local("ibbs_enabled", 0)) return;
    if (!cfg_get_bool_local("ibbs_queue_world_delta_on_save", 1)) return;
    snprintf(a1, sizeof(a1), "CLASS=%s", p->class_name);
    snprintf(a2, sizeof(a2), "BBS=%s", p->bbs_name);
    queue_delta_packet(p, "WORLDDELTA", a1, a2, p->dragon_id, p->guild_id);
}
