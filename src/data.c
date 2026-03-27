#include "../include/rdq3.h"

static const char *players_path(void) { return DATA_DIR "/players.dat"; }
static const char *guilds_path(void) { return DATA_DIR "/guilds.dat"; }
static const char *dragons_path(void) { return DATA_DIR "/dragons.dat"; }

static int ensure_file_header(const char *path) {
    FILE *fp = fopen(path, "rb");
    if (fp) {
        fclose(fp);
        return 1;
    }
    fp = fopen(path, "wb");
    if (!fp) return 0;
    DatHeader h = { RDQ3_VERSION, 0 };
    fwrite(&h, sizeof(h), 1, fp);
    fclose(fp);
    return 1;
}

static int read_header(FILE *fp, DatHeader *h) {
    rewind(fp);
    return fread(h, sizeof(*h), 1, fp) == 1;
}

static int write_header(FILE *fp, const DatHeader *h) {
    rewind(fp);
    return fwrite(h, sizeof(*h), 1, fp) == 1;
}

void init_new_player(Player *p, const char *name, const char *bbs_name, uint32_t node) {
    memset(p, 0, sizeof(*p));
    snprintf(p->name, sizeof(p->name), "%s", name);
    snprintf(p->bbs_name, sizeof(p->bbs_name), "%s", bbs_name);
    snprintf(p->class_name, sizeof(p->class_name), "Adventurer");
    p->level = 1;
    p->exp = 0;
    p->gold = 250;
    p->bank_gold = 0;
    p->hp = 30;
    p->max_hp = 30;
    p->str = 5;
    p->agi = 5;
    p->intel = 5;
    p->wins = 0;
    p->losses = 0;
    p->jousts = 0;
    p->guild_id = 0;
    p->dragon_id = 0;
    p->dungeon_depth = 0;
    p->achievements = 0;
    p->last_day = current_day_number();
    p->node_num = node;
}

int find_player(const char *name, Player *out, uint32_t *index_out) {
    if (!ensure_file_header(players_path())) return 0;
    FILE *fp = fopen(players_path(), "rb");
    if (!fp) return 0;
    DatHeader h;
    if (!read_header(fp, &h)) { fclose(fp); return 0; }
    Player p;
    for (uint32_t i = 0; i < h.count; ++i) {
        if (fread(&p, sizeof(p), 1, fp) != 1) break;
        if (!p.deleted && strcasecmp(p.name, name) == 0) {
            if (out) *out = p;
            if (index_out) *index_out = i;
            fclose(fp);
            return 1;
        }
    }
    fclose(fp);
    return 0;
}

int save_player(const Player *p) {
    if (!ensure_file_header(players_path())) return 0;
    FILE *fp = fopen(players_path(), "r+b");
    if (!fp) return 0;
    DatHeader h;
    if (!read_header(fp, &h)) { fclose(fp); return 0; }
    Player cur;
    for (uint32_t i = 0; i < h.count; ++i) {
        if (fread(&cur, sizeof(cur), 1, fp) != 1) break;
        if (!cur.deleted && strcasecmp(cur.name, p->name) == 0) {
            fseek(fp, sizeof(DatHeader) + (long)i * (long)sizeof(Player), SEEK_SET);
            fwrite(p, sizeof(*p), 1, fp);
            fclose(fp);
            return 1;
        }
    }
    fseek(fp, 0, SEEK_END);
    fwrite(p, sizeof(*p), 1, fp);
    h.count++;
    write_header(fp, &h);
    fclose(fp);
    return 1;
}

int load_or_create_player(Player *p, const char *name, const char *bbs_name, uint32_t node) {
    if (find_player(name, p, NULL)) return 1;
    init_new_player(p, name, bbs_name, node);
    return save_player(p);
}

int list_players(Player *buf, int max) {
    if (!ensure_file_header(players_path())) return 0;
    FILE *fp = fopen(players_path(), "rb");
    if (!fp) return 0;
    DatHeader h;
    if (!read_header(fp, &h)) { fclose(fp); return 0; }
    int n = 0;
    Player p;
    for (uint32_t i = 0; i < h.count && n < max; ++i) {
        if (fread(&p, sizeof(p), 1, fp) != 1) break;
        if (!p.deleted) buf[n++] = p;
    }
    fclose(fp);
    return n;
}

int create_guild(const char *guild_name, const char *leader_name, uint32_t *guild_id_out) {
    if (!ensure_file_header(guilds_path())) return 0;
    FILE *fp = fopen(guilds_path(), "r+b");
    if (!fp) return 0;
    DatHeader h;
    if (!read_header(fp, &h)) { fclose(fp); return 0; }
    Guild g;
    memset(&g, 0, sizeof(g));
    g.id = h.count + 1;
    snprintf(g.name, sizeof(g.name), "%s", guild_name);
    snprintf(g.leader, sizeof(g.leader), "%s", leader_name);
    fseek(fp, 0, SEEK_END);
    fwrite(&g, sizeof(g), 1, fp);
    h.count++;
    write_header(fp, &h);
    fclose(fp);
    if (guild_id_out) *guild_id_out = g.id;
    return 1;
}

int get_guild_by_id(uint32_t id, Guild *g, uint32_t *index_out) {
    if (!ensure_file_header(guilds_path())) return 0;
    FILE *fp = fopen(guilds_path(), "rb");
    if (!fp) return 0;
    DatHeader h;
    if (!read_header(fp, &h)) { fclose(fp); return 0; }
    Guild cur;
    for (uint32_t i = 0; i < h.count; ++i) {
        if (fread(&cur, sizeof(cur), 1, fp) != 1) break;
        if (!cur.deleted && cur.id == id) {
            if (g) *g = cur;
            if (index_out) *index_out = i;
            fclose(fp);
            return 1;
        }
    }
    fclose(fp);
    return 0;
}

int save_guild(const Guild *g, uint32_t index) {
    if (!ensure_file_header(guilds_path())) return 0;
    FILE *fp = fopen(guilds_path(), "r+b");
    if (!fp) return 0;
    fseek(fp, sizeof(DatHeader) + (long)index * (long)sizeof(Guild), SEEK_SET);
    fwrite(g, sizeof(*g), 1, fp);
    fclose(fp);
    return 1;
}

int list_guilds(Guild *buf, int max) {
    if (!ensure_file_header(guilds_path())) return 0;
    FILE *fp = fopen(guilds_path(), "rb");
    if (!fp) return 0;
    DatHeader h;
    if (!read_header(fp, &h)) { fclose(fp); return 0; }
    int n = 0;
    Guild g;
    for (uint32_t i = 0; i < h.count && n < max; ++i) {
        if (fread(&g, sizeof(g), 1, fp) != 1) break;
        if (!g.deleted) buf[n++] = g;
    }
    fclose(fp);
    return n;
}

int create_dragon(const char *owner, const char *dragon_name, uint32_t *dragon_id_out) {
    if (!ensure_file_header(dragons_path())) return 0;
    FILE *fp = fopen(dragons_path(), "r+b");
    if (!fp) return 0;
    DatHeader h;
    if (!read_header(fp, &h)) { fclose(fp); return 0; }
    Dragon d;
    memset(&d, 0, sizeof(d));
    d.id = h.count + 1;
    snprintf(d.owner, sizeof(d.owner), "%s", owner);
    snprintf(d.name, sizeof(d.name), "%s", dragon_name);
    d.level = 1;
    d.hunger = 0;
    d.power = 5;
    d.mood = 5;
    fseek(fp, 0, SEEK_END);
    fwrite(&d, sizeof(d), 1, fp);
    h.count++;
    write_header(fp, &h);
    fclose(fp);
    if (dragon_id_out) *dragon_id_out = d.id;
    return 1;
}

int get_dragon_by_id(uint32_t id, Dragon *d, uint32_t *index_out) {
    if (!ensure_file_header(dragons_path())) return 0;
    FILE *fp = fopen(dragons_path(), "rb");
    if (!fp) return 0;
    DatHeader h;
    if (!read_header(fp, &h)) { fclose(fp); return 0; }
    Dragon cur;
    for (uint32_t i = 0; i < h.count; ++i) {
        if (fread(&cur, sizeof(cur), 1, fp) != 1) break;
        if (!cur.deleted && cur.id == id) {
            if (d) *d = cur;
            if (index_out) *index_out = i;
            fclose(fp);
            return 1;
        }
    }
    fclose(fp);
    return 0;
}

int save_dragon(const Dragon *d, uint32_t index) {
    if (!ensure_file_header(dragons_path())) return 0;
    FILE *fp = fopen(dragons_path(), "r+b");
    if (!fp) return 0;
    fseek(fp, sizeof(DatHeader) + (long)index * (long)sizeof(Dragon), SEEK_SET);
    fwrite(d, sizeof(*d), 1, fp);
    fclose(fp);
    return 1;
}
