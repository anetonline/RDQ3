#include "../include/rdq3.h"

#define ECON_STATE_FILE      DATA_DIR "/economy_state.dat"
#define CRAFT_LOG_FILE       DATA_DIR "/crafting_log.txt"
#define MARKET_LOG_FILE      DATA_DIR "/black_market.txt"
#define ENDGAME_LOG_FILE     DATA_DIR "/endgame_log.txt"

typedef struct {
    char player[PLAYER_NAME_LEN];
    uint32_t iron;
    uint32_t wood;
    uint32_t crystal;
    uint32_t shadow;
    uint32_t gear_score;
    uint32_t crafted;
    uint32_t ascended;
    uint32_t throne_claims;
} EconomyState;

static void append_line_local(const char *path, const char *line) {
    FILE *fp = fopen(path, "a");
    if (!fp) return;
    fprintf(fp, "%s\n", line);
    fclose(fp);
}

static int load_econ(EconomyState *buf, int max) {
    FILE *fp = fopen(ECON_STATE_FILE, "rb");
    int n = 0;
    if (!fp) return 0;
    while (n < max && fread(&buf[n], sizeof(EconomyState), 1, fp) == 1) n++;
    fclose(fp);
    return n;
}

static void save_econ(EconomyState *buf, int n) {
    FILE *fp = fopen(ECON_STATE_FILE, "wb");
    if (!fp) return;
    fwrite(buf, sizeof(EconomyState), (size_t)n, fp);
    fclose(fp);
}

static EconomyState get_econ(Player *p) {
    EconomyState rows[256], s;
    int n = load_econ(rows, 256), i;
    memset(&s, 0, sizeof(s));
    snprintf(s.player, sizeof(s.player), "%s", p->name);
    for (i = 0; i < n; ++i)
        if (strcasecmp(rows[i].player, p->name) == 0)
            return rows[i];
    return s;
}

static void put_econ(const EconomyState *s) {
    EconomyState rows[256];
    int n = load_econ(rows, 256), i;
    for (i = 0; i < n; ++i) {
        if (strcasecmp(rows[i].player, s->player) == 0) {
            rows[i] = *s;
            save_econ(rows, n);
            return;
        }
    }
    if (n < 256) {
        rows[n++] = *s;
        save_econ(rows, n);
    }
}

static void show_file_or_msg(Door32 *door, const char *title, const char *path, const char *msg, const char *art) {
    FILE *fp = fopen(path, "r");
    char line[256];
    rdq3_maybe_show_menu_art(art);
    if (!rdq3_menu_art_available(art))
        rdq3_section_title(door, title);
    if (!fp) {
        rdq3_warn(door, msg);
        pause_enter();
        return;
    }
    while (fgets(line, sizeof(line), fp)) dout(door, line);
    fclose(fp);
    pause_enter();
}

void rdq3_show_equipment_board(Door32 *door, Player *p) {
    EconomyState s = get_econ(p);
    char line[64];
    rdq3_maybe_show_menu_art("bank");
    if (!rdq3_menu_art_available("bank"))
        rdq3_section_title(door, "Equipment Economy");
    snprintf(line, sizeof(line), "%u", s.gear_score); rdq3_info_line(door, "Gear Score: ", line);
    snprintf(line, sizeof(line), "%u", s.iron); rdq3_info_line(door, "Iron: ", line);
    snprintf(line, sizeof(line), "%u", s.wood); rdq3_info_line(door, "Wood: ", line);
    snprintf(line, sizeof(line), "%u", s.crystal); rdq3_info_line(door, "Crystal: ", line);
    snprintf(line, sizeof(line), "%u", s.shadow); rdq3_info_line(door, "Shadow: ", line);
    snprintf(line, sizeof(line), "%u", s.crafted); rdq3_info_line(door, "Items Crafted: ", line);
    pause_enter();
}

void rdq3_black_market_menu(Door32 *door, Player *p) {
    EconomyState s = get_econ(p);
    char buf[32], line[256];
    for (;;) {
        rdq3_maybe_show_menu_art("bank");
        if (!rdq3_menu_art_available("bank"))
            rdq3_section_title(door, "Black Market");
        rdq3_menu_item(door, 1, "Buy shadow ore (40 gold)");
        rdq3_menu_item(door, 2, "Buy crystal shard (35 gold)");
        rdq3_menu_item(door, 3, "Fence relic scrap for 60 gold");
        rdq3_menu_item(door, 4, "Read black market log");
        rdq3_menu_item(door, 5, "Back");
        rdq3_menu_prompt(door);
        dinput(door, buf, sizeof(buf));
        switch (atoi(buf)) {
            case 1:
                if (p->gold < 40) { rdq3_warn(door, "Not enough gold."); pause_enter(); break; }
                p->gold -= 40; s.shadow += 1; save_player(p); put_econ(&s);
                snprintf(line, sizeof(line), "%s bought shadow ore on the black market", p->name);
                append_line_local(MARKET_LOG_FILE, line);
                rdq3_notice(door, "A quiet deal is made in the shadows."); pause_enter(); break;
            case 2:
                if (p->gold < 35) { rdq3_warn(door, "Not enough gold."); pause_enter(); break; }
                p->gold -= 35; s.crystal += 1; save_player(p); put_econ(&s);
                snprintf(line, sizeof(line), "%s bought a crystal shard from the black market", p->name);
                append_line_local(MARKET_LOG_FILE, line);
                rdq3_notice(door, "The broker smiles and vanishes into smoke."); pause_enter(); break;
            case 3:
                p->gold += 60; save_player(p);
                snprintf(line, sizeof(line), "%s fenced forbidden relic scrap for quick coin", p->name);
                append_line_local(MARKET_LOG_FILE, line);
                rdq3_notice(door, "The scrap is gone before the watch can ask questions."); pause_enter(); break;
            case 4:
                show_file_or_msg(door, "Black Market", MARKET_LOG_FILE, "No black market deals recorded yet.", "bank");
                break;
            case 5:
                return;
            default:
                rdq3_warn(door, "Invalid selection."); pause_enter(); break;
        }
    }
}

void rdq3_crafting_menu(Door32 *door, Player *p) {
    EconomyState s = get_econ(p);
    char buf[32], line[256];
    for (;;) {
        rdq3_maybe_show_menu_art("bank");
        if (!rdq3_menu_art_available("bank"))
            rdq3_section_title(door, "Crafting Hall");
        rdq3_menu_item(door, 1, "Break down loot for iron/wood");
        rdq3_menu_item(door, 2, "Forge field gear");
        rdq3_menu_item(door, 3, "Forge crystal weapon");
        rdq3_menu_item(door, 4, "Forge shadow relic");
        rdq3_menu_item(door, 5, "Read crafting log");
        rdq3_menu_item(door, 6, "Back");
        rdq3_menu_prompt(door);
        dinput(door, buf, sizeof(buf));
        switch (atoi(buf)) {
            case 1:
                s.iron += 2; s.wood += 2; put_econ(&s);
                snprintf(line, sizeof(line), "%s broke down loot into salvage", p->name);
                append_line_local(CRAFT_LOG_FILE, line);
                rdq3_notice(door, "The salvage pile grows."); pause_enter(); break;
            case 2:
                if (s.iron < 2 || s.wood < 2) { rdq3_warn(door, "Not enough materials."); pause_enter(); break; }
                s.iron -= 2; s.wood -= 2; s.gear_score += 3; s.crafted += 1; p->str += 1; save_player(p); put_econ(&s);
                snprintf(line, sizeof(line), "%s forged sturdy field gear", p->name);
                append_line_local(CRAFT_LOG_FILE, line);
                rdq3_notice(door, "Your equipment grows sturdier."); pause_enter(); break;
            case 3:
                if (s.iron < 2 || s.crystal < 1) { rdq3_warn(door, "Not enough materials."); pause_enter(); break; }
                s.iron -= 2; s.crystal -= 1; s.gear_score += 5; s.crafted += 1; p->agi += 1; save_player(p); put_econ(&s);
                snprintf(line, sizeof(line), "%s forged a crystal weapon", p->name);
                append_line_local(CRAFT_LOG_FILE, line);
                rdq3_notice(door, "A fine edge catches the light."); pause_enter(); break;
            case 4:
                if (s.shadow < 1 || s.crystal < 1) { rdq3_warn(door, "Not enough rare materials."); pause_enter(); break; }
                s.shadow -= 1; s.crystal -= 1; s.gear_score += 8; s.crafted += 1; p->intel += 1; save_player(p); put_econ(&s);
                snprintf(line, sizeof(line), "%s forged a shadow relic", p->name);
                append_line_local(CRAFT_LOG_FILE, line);
                rdq3_notice(door, "The relic hums with forbidden power."); pause_enter(); break;
            case 5:
                show_file_or_msg(door, "Crafting Log", CRAFT_LOG_FILE, "No crafting history recorded yet.", "bank");
                break;
            case 6:
                return;
            default:
                rdq3_warn(door, "Invalid selection."); pause_enter(); break;
        }
    }
}

void rdq3_show_endgame_board(Door32 *door, Player *p) {
    EconomyState s = get_econ(p);
    char line[64];
    rdq3_maybe_show_menu_art("final");
    if (!rdq3_menu_art_available("final"))
        rdq3_section_title(door, "Ascension & Throne");
    snprintf(line, sizeof(line), "%u", s.ascended); rdq3_info_line(door, "Ascensions: ", line);
    snprintf(line, sizeof(line), "%u", s.throne_claims); rdq3_info_line(door, "Throne Claims: ", line);
    snprintf(line, sizeof(line), "%u", s.gear_score); rdq3_info_line(door, "Endgame Gear: ", line);
    pause_enter();
}

void rdq3_run_ascension(Door32 *door, Player *p) {
    EconomyState s = get_econ(p);
    char line[256];
    if (p->level < 20) {
        rdq3_warn(door, "You are not yet mighty enough to ascend.");
        pause_enter();
        return;
    }
    s.ascended += 1;
    p->exp += 250;
    p->str += 2; p->agi += 2; p->intel += 2;
    save_player(p);
    put_econ(&s);
    snprintf(line, sizeof(line), "%s achieved ascension beyond mortal rank", p->name);
    append_line_local(ENDGAME_LOG_FILE, line);
    rdq3_notice(door, "You ascend in glory.");
    pause_enter();
}

void rdq3_run_throne_claim(Door32 *door, Player *p) {
    EconomyState s = get_econ(p);
    char line[256];
    if (p->level < 25 || s.gear_score < 12) {
        rdq3_warn(door, "You are not yet ready to claim a throne.");
        pause_enter();
        return;
    }
    s.throne_claims += 1;
    p->gold += 500;
    save_player(p);
    put_econ(&s);
    snprintf(line, sizeof(line), "%s made a bold claim upon a throne of the realm", p->name);
    append_line_local(ENDGAME_LOG_FILE, line);
    rdq3_notice(door, "Your claim shakes the realm.");
    pause_enter();
}

void rdq3_run_realm_event(Door32 *door, Player *p) {
    char line[256];
    int e = roll(1, 4);
    rdq3_maybe_show_menu_art("final");
    if (!rdq3_menu_art_available("final"))
        rdq3_section_title(door, "Realm-ending Event");
    switch (e) {
        case 1:
            rdq3_warn(door, "A star falls and prophets call it the beginning of the end.");
            snprintf(line, sizeof(line), "%s stood beneath a falling star and heard doomsday prophecy", p->name);
            break;
        case 2:
            rdq3_warn(door, "The dead stir in old barrows as the realm shudders.");
            snprintf(line, sizeof(line), "%s witnessed barrows break open across the realm", p->name);
            break;
        case 3:
            rdq3_notice(door, "A council gathers, fearing the last war may finally come.");
            snprintf(line, sizeof(line), "%s heard the council whisper of the final war", p->name);
            break;
        default:
            rdq3_warn(door, "An ancient gate groans open in the deep wilds.");
            snprintf(line, sizeof(line), "%s heard that an ancient gate opened in the wilds", p->name);
            break;
    }
    append_line_local(ENDGAME_LOG_FILE, line);
    pause_enter();
}

void rdq3_show_endgame_log(Door32 *door) {
    show_file_or_msg(door, "Endgame Log", ENDGAME_LOG_FILE, "No endgame events recorded yet.", "final");
}
