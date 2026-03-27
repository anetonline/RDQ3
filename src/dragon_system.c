#include "../include/rdq3.h"

#define DRAGON_STATE_FILE DATA_DIR "/dragon_state.dat"

typedef struct {
    char name[PLAYER_NAME_LEN];
    uint32_t owned;
    char trait[32];
} DragonState;

static const char *traits[] = {
    "Firebound",
    "Stormborn",
    "Stonehide",
    "Shadowwing",
    "Ancient Blood"
};

static int load_dragon_states(DragonState *buf, int max) {
    FILE *fp = fopen(DRAGON_STATE_FILE, "rb");
    int n = 0;
    if (!fp) return 0;
    while (n < max && fread(&buf[n], sizeof(DragonState), 1, fp) == 1) n++;
    fclose(fp);
    return n;
}

static void save_dragon_states(DragonState *buf, int n) {
    FILE *fp = fopen(DRAGON_STATE_FILE, "wb");
    if (!fp) return;
    fwrite(buf, sizeof(DragonState), (size_t)n, fp);
    fclose(fp);
}

static DragonState get_dragon_state(Player *p) {
    DragonState rows[512];
    DragonState s;
    int n = load_dragon_states(rows, 512);
    int i;
    memset(&s, 0, sizeof(s));
    snprintf(s.name, sizeof(s.name), "%s", p->name);
    for (i = 0; i < n; ++i) {
        if (strcasecmp(rows[i].name, p->name) == 0) return rows[i];
    }
    return s;
}

static void put_dragon_state(const DragonState *s) {
    DragonState rows[512];
    int n = load_dragon_states(rows, 512);
    int i;
    for (i = 0; i < n; ++i) {
        if (strcasecmp(rows[i].name, s->name) == 0) {
            rows[i] = *s;
            save_dragon_states(rows, n);
            return;
        }
    }
    if (n < 512) {
        rows[n++] = *s;
        save_dragon_states(rows, n);
    }
}

static void hatch_dragon(Door32 *door, Player *p) {
    DragonState s = get_dragon_state(p);
    int t = roll(0, 4);
    s.owned = 1;
    snprintf(s.trait, sizeof(s.trait), "%s", traits[t]);
    p->dragon_id = (uint32_t)(t + 1);
    put_dragon_state(&s);
    save_player(p);
    rdq3_notice(door, "A dragon egg hatches!");
    doutf(door, "Trait: %s\n", s.trait);
    pause_enter();
}

static void show_dragon_status(Door32 *door, Player *p) {
    DragonState s = get_dragon_state(p);
    rdq3_maybe_show_menu_art("dragons");
    if (!rdq3_menu_art_available("dragons"))
        rdq3_section_title(door, "Dragon Bond");
    if (!s.owned) {
        rdq3_warn(door, "You do not yet command a dragon.");
        pause_enter();
        return;
    }
    doutf(door, "Dragon Trait: %s\n", s.trait[0] ? s.trait : "Unknown");
    pause_enter();
}

void rdq3_dragon_menu_extended(Door32 *door, Player *p) {
    char buf[32];
    for (;;) {
        rdq3_maybe_show_menu_art("dragons");
        if (!rdq3_menu_art_available("dragons"))
            rdq3_section_title(door, "Dragon Rites");
        rdq3_menu_item(door, 1, "Scout dragon nests");
        rdq3_menu_item(door, 2, "Hatch dragon egg");
        rdq3_menu_item(door, 3, "View dragon bond");
        rdq3_menu_item(door, 4, "Dragon world events");
        rdq3_menu_item(door, 5, "Dragon sightings");
        rdq3_menu_item(door, 6, "Rare dragon hunt");
        rdq3_menu_item(door, 7, "Rare dragon log");
        rdq3_menu_item(door, 8, "Hunter board");
        rdq3_menu_item(door, 9, "Back");
        rdq3_menu_prompt(door);
        dinput(door, buf, sizeof(buf));
        switch (atoi(buf)) {
            case 1:
                dout(door, "You search the mountains for dragon eggs.\n");
                pause_enter();
                break;
            case 2:
                hatch_dragon(door, p);
                break;
            case 3:
                show_dragon_status(door, p);
                break;
            case 4:
                rdq3_dragon_world_event(door, p);
                break;
            case 5:
                rdq3_show_dragon_sightings(door);
                break;
            case 6:
                rdq3_rare_dragon_hunt(door, p);
                break;
            case 7:
                rdq3_show_rare_dragon_log(door);
                break;
            case 8:
                rdq3_show_dragon_hunter_board(door, p);
                break;
            case 9:
                return;
            default:
                rdq3_warn(door, "Invalid selection.");
                pause_enter();
                break;
        }
    }
}

void do_dragons(Door32 *door, Player *p) {
    char buf[32];
    if (!rdq3_branch_dragon_unlock(p)) {
        rdq3_maybe_show_menu_art("dragons");
        if (!rdq3_menu_art_available("dragons"))
            rdq3_section_title(door, "Dragon Lair");
        rdq3_warn(door, "Your chosen path has not yet unlocked dragon rites.");
        pause_enter();
        return;
    }
    rdq3_maybe_show_menu_art("dragons");
    for (;;) {
        if (!rdq3_menu_art_available("dragons"))
            rdq3_section_title(door, "Dragon Lair");
        rdq3_menu_item(door, 1, "Scout dragon paths");
        rdq3_menu_item(door, 2, "Fight wild dragon");
        rdq3_menu_item(door, 3, "Dragon rites / hatchery");
        rdq3_menu_item(door, 4, "Dragon world board");
        rdq3_menu_item(door, 5, "Post dragon challenge (InterBBS)");
        rdq3_menu_item(door, 6, "Back");
        rdq3_menu_prompt(door);
        dinput(door, buf, sizeof(buf));
        switch (atoi(buf)) {
            case 1:
                doutf(door, "You scout the mountain paths and note several dragon nests.\n");
                pause_enter();
                break;
            case 2:
                rdq3_combat_encounter(door, p, "Wild Dragon", 55 + p->level * 6, 8 + p->level, 140, 110, 0x20);
                break;
            case 3:
                rdq3_dragon_menu_extended(door, p);
                break;
            case 4:
                rdq3_show_dragon_world(door);
                break;
            case 5: {
                Packet k;
                memset(&k, 0, sizeof(k));
                snprintf(k.from_bbs, sizeof(k.from_bbs), "%s", p->bbs_name);
                snprintf(k.from_player, sizeof(k.from_player), "%s", p->name);
                snprintf(k.type, sizeof(k.type), "DRAGONCHAL");
                snprintf(k.arg1, sizeof(k.arg1), "%s has issued a dragon challenge!", p->name);
 rdq3_packet_meta_append(&k, "HUB01");
                if (packet_enqueue(&k)) rdq3_notice(door, "Dragon challenge queued.");
                else rdq3_warn(door, "Could not queue dragon challenge.");
                pause_enter();
                break;
            }
            case 6:
                return;
            default:
                rdq3_warn(door, "Invalid selection.");
                pause_enter();
                break;
        }
    }
}
