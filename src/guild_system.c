#include "../include/rdq3.h"

#define GUILD_STATE_FILE DATA_DIR "/guild_state.dat"

typedef struct {
    char name[PLAYER_NAME_LEN];
    uint32_t rep;
    uint32_t rank;
} GuildState;

static int load_guild_states(GuildState *buf, int max) {
    FILE *fp = fopen(GUILD_STATE_FILE, "rb");
    int n = 0;
    if (!fp) return 0;
    while (n < max && fread(&buf[n], sizeof(GuildState), 1, fp) == 1) n++;
    fclose(fp);
    return n;
}

static void save_guild_states(GuildState *buf, int n) {
    FILE *fp = fopen(GUILD_STATE_FILE, "wb");
    if (!fp) return;
    fwrite(buf, sizeof(GuildState), (size_t)n, fp);
    fclose(fp);
}

static GuildState get_guild_state(Player *p) {
    GuildState rows[512];
    GuildState s;
    int n = load_guild_states(rows, 512), i;
    memset(&s, 0, sizeof(s));
    snprintf(s.name, sizeof(s.name), "%s", p->name);
    for (i = 0; i < n; ++i) {
        if (strcasecmp(rows[i].name, p->name) == 0) return rows[i];
    }
    return s;
}

static void put_guild_state(const GuildState *s) {
    GuildState rows[512];
    int n = load_guild_states(rows, 512), i;
    for (i = 0; i < n; ++i) {
        if (strcasecmp(rows[i].name, s->name) == 0) {
            rows[i] = *s;
            save_guild_states(rows, n);
            return;
        }
    }
    if (n < 512) {
        rows[n++] = *s;
        save_guild_states(rows, n);
    }
}

static uint32_t contract_reward_gold(Player *p) { return 80 + roll(10, 120) + p->level * 5; }
static uint32_t contract_reward_exp(Player *p)  { return 60 + roll(10, 80) + p->level * 4; }
static void guild_reputation_gain(GuildState *s, uint32_t amt) { s->rep += amt; if (s->rep > 1000) s->rep = 1000; }

static void show_guild_status(Door32 *door, Player *p) {
    char line[128];
    GuildState s = get_guild_state(p);
    rdq3_maybe_show_menu_art("guilds");
    if (!rdq3_menu_art_available("guilds"))
        rdq3_section_title(door, "Guild Status");
    snprintf(line, sizeof(line), "%u", p->guild_id); rdq3_info_line(door, "Guild ID: ", line);
    snprintf(line, sizeof(line), "%u", s.rep); rdq3_info_line(door, "Reputation: ", line);
    snprintf(line, sizeof(line), "%u", s.rank); rdq3_info_line(door, "Rank: ", line);
}

static void run_guild_contract(Door32 *door, Player *p) {
    GuildState s = get_guild_state(p);
    uint32_t gold = contract_reward_gold(p), exp = contract_reward_exp(p);
    p->gold += gold; p->exp += exp;
    guild_reputation_gain(&s, 25);
    if (s.rep > (s.rank + 1) * 150) s.rank++;
    put_guild_state(&s);
    save_player(p);
    rdq3_notice(door, "Guild contract complete.");
    doutf(door, "Reward: %u gold %u exp\n", gold, exp);
    pause_enter();
}

void rdq3_guild_contract_menu(Door32 *door, Player *p) {
    char buf[32];
    for (;;) {
        rdq3_maybe_show_menu_art("guilds");
        if (!rdq3_menu_art_available("guilds"))
            rdq3_section_title(door, "Guild Contracts");
        rdq3_menu_item(door, 1, "Escort caravan");
        rdq3_menu_item(door, 2, "Hunt rogue knight");
        rdq3_menu_item(door, 3, "Retrieve relic");
        rdq3_menu_item(door, 4, "Back");
        rdq3_menu_prompt(door);
        dinput(door, buf, sizeof(buf));
        switch (atoi(buf)) {
            case 1: case 2: case 3: run_guild_contract(door, p); break;
            case 4: return;
            default: rdq3_warn(door, "Invalid choice."); pause_enter(); break;
        }
    }
}

void do_guilds(Door32 *door, Player *p) {
    char buf[32];
    if (!rdq3_branch_guild_unlock(p)) {
        rdq3_maybe_show_menu_art("guilds");
        if (!rdq3_menu_art_available("guilds"))
            rdq3_section_title(door, "Guild Hall");
        rdq3_warn(door, "You must choose a fitting path before the guilds trust you.");
        pause_enter();
        return;
    }
    rdq3_maybe_show_menu_art("guilds");
    for (;;) {
        if (!rdq3_menu_art_available("guilds"))
            rdq3_section_title(door, "Guild Hall");
        rdq3_menu_item(door, 1, "View guild standing");
        rdq3_menu_item(door, 2, "Guild contracts");
        rdq3_menu_item(door, 3, "Challenge guild rival");
        rdq3_menu_item(door, 4, "Guild politics / factions");
        rdq3_menu_item(door, 5, "Faction pressure board");
        rdq3_menu_item(door, 6, "Guild war dispatch (InterBBS)");
        rdq3_menu_item(door, 7, "Back");
        rdq3_menu_prompt(door);
        dinput(door, buf, sizeof(buf));
        switch (atoi(buf)) {
            case 1:
                show_guild_status(door, p);
                pause_enter();
                break;
            case 2:
                rdq3_guild_contract_menu(door, p);
                break;
            case 3:
                if (rdq3_combat_encounter(door, p, "Guild Rival", 40 + p->level * 5, 5 + p->level, 90, 70, 0x10) > 0) {
                    p->guild_id = p->guild_id ? p->guild_id : 1;
                    save_player(p);
                }
                break;
            case 4:
                rdq3_run_guild_politics(door, p);
                break;
            case 5:
                rdq3_show_faction_board(door, p);
                break;
            case 6: {
                Packet k;
                memset(&k, 0, sizeof(k));
                snprintf(k.from_bbs, sizeof(k.from_bbs), "%s", p->bbs_name);
                snprintf(k.from_player, sizeof(k.from_player), "%s", p->name);
                snprintf(k.type, sizeof(k.type), "GUILDWAR");
                snprintf(k.arg1, sizeof(k.arg1), "%s challenges the guild networks", p->name);
 rdq3_packet_meta_append(&k, "HUB01");
                if (packet_enqueue(&k)) rdq3_notice(door, "Guild war dispatch queued.");
                else rdq3_warn(door, "Could not queue guild dispatch.");
                pause_enter();
                break;
            }
            case 7:
                return;
            default:
                rdq3_warn(door, "Invalid selection.");
                pause_enter();
                break;
        }
    }
}
