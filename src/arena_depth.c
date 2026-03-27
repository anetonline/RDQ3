#include "../include/rdq3.h"

#define ARENA_LOG DATA_DIR "/arena_log.txt"
#define WAGER_LOG DATA_DIR "/wager_log.txt"

static void append_line_local(const char *path, const char *line) {
    FILE *fp = fopen(path, "a");
    if (!fp) return;
    fprintf(fp, "%s\n", line);
    fclose(fp);
}

static void arena_note(const char *path, Player *p, const char *text) {
    char line[256];
    snprintf(line, sizeof(line), "%s: %s", p->name, text);
    append_line_local(path, line);
}

void rdq3_show_arena_log(Door32 *door) {
    FILE *fp = fopen(ARENA_LOG, "r");
    char line[256];
    rdq3_section_title(door, "Arena Ledger");
    if (!fp) {
        rdq3_warn(door, "No arena fights have been logged yet.");
        pause_enter();
        return;
    }
    while (fgets(line, sizeof(line), fp)) dout(door, line);
    fclose(fp);
    pause_enter();
}

static void rdq3_arena_wager_fight(Door32 *door, Player *p) {
    char buf[32];
    uint32_t wager;
    ask_string("Wager amount: ", buf, sizeof(buf));
    wager = (uint32_t)atoi(buf);
    if (wager == 0 || wager > p->gold) {
        rdq3_warn(door, "Invalid wager.");
        pause_enter();
        return;
    }
    if (rdq3_combat_encounter(door, p, "Arena Challenger", 45 + p->level * 5, 6 + p->level, 0, 80, 0) > 0) {
        p->gold += wager;
        save_player(p);
        rdq3_notice(door, "You win the wager bout and take the purse.");
        arena_note(ARENA_LOG, p, "won an arena wager fight");
        arena_note(WAGER_LOG, p, "won gold in a wager fight");
    } else {
        p->gold = p->gold > wager ? p->gold - wager : 0;
        save_player(p);
        rdq3_warn(door, "You lose the wager and stagger from the arena bruised.");
        arena_note(ARENA_LOG, p, "lost an arena wager fight");
        arena_note(WAGER_LOG, p, "lost gold in a wager fight");
    }
    pause_enter();
}

static void rdq3_named_rival_scene(Door32 *door, Player *p) {
    const char *rivals[] = {
        "Blackthorne",
        "Vex Mallory",
        "Sir Dread",
        "Mara Vane"
    };
    int idx = roll(0, 3);
    char line[256];
    rdq3_section_title(door, "Named Rival");
    snprintf(line, sizeof(line), "%s appears in the torchlight and calls you out before the room.", rivals[idx]);
    rdq3_warn(door, line);
    snprintf(line, sizeof(line), "was challenged publicly by %s", rivals[idx]);
    append_line_local(DATA_DIR "/rivals.txt", line);
    pause_enter();
}

void rdq3_tavern_extra_menu(Door32 *door, Player *p) {
    char buf[32];
    for (;;) {
        rdq3_section_title(door, "Back Room");
        rdq3_menu_item(door, 1, "Arena wager fight");
        rdq3_menu_item(door, 2, "Named rival encounter");
        rdq3_menu_item(door, 3, "Arena ledger");
        rdq3_menu_item(door, 4, "Back");
        rdq3_menu_prompt(door);
        dinput(door, buf, sizeof(buf));
        switch (atoi(buf)) {
            case 1: rdq3_arena_wager_fight(door, p); break;
            case 2: rdq3_named_rival_scene(door, p); break;
            case 3: rdq3_show_arena_log(door); break;
            case 4: return;
            default:
                rdq3_warn(door, "Invalid selection.");
                pause_enter();
                break;
        }
    }
}
