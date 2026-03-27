#include "../include/rdq3.h"

#define TAVERN_LOG DATA_DIR "/tavern_log.txt"
#define SHADY_JOBS DATA_DIR "/shady_jobs.txt"

static void tavern_append(const char *path, const char *line) {
    FILE *fp = fopen(path, "a");
    if (!fp) return;
    fprintf(fp, "%s\n", line);
    fclose(fp);
}

static void tavern_note(Player *p, const char *text) {
    char line[256];
    snprintf(line, sizeof(line), "%s: %s", p->name, text);
    tavern_append(TAVERN_LOG, line);
}

static void tavern_show_file(Door32 *door, const char *title, const char *path, const char *empty) {
    FILE *fp = fopen(path, "r");
    char line[256];
    rdq3_section_title(door, title);
    if (!fp) {
        rdq3_warn(door, empty);
        pause_enter();
        return;
    }
    while (fgets(line, sizeof(line), fp)) dout(door, line);
    fclose(fp);
    pause_enter();
}

void rdq3_show_tavern_log(Door32 *door) {
    tavern_show_file(door, "Tavern Gossip", TAVERN_LOG, "The tavern is strangely quiet tonight.");
}

static void tavern_rumor(Door32 *door, Player *p) {
    int r = roll(1, 7);
    rdq3_section_title(door, "Bartender's Gossip");
    switch (r) {
        case 1: rdq3_notice(door, "A caravan master says the east road is full of thieves."); tavern_note(p, "heard that the east road is crawling with thieves"); break;
        case 2: rdq3_notice(door, "A drunken knight swears a relic lies below the old crypt."); tavern_note(p, "listened to a tale about relics under the old crypt"); break;
        case 3: rdq3_notice(door, "Someone in the corner keeps asking who is brave enough to face the arena."); tavern_note(p, "heard whispers of arena wagers"); break;
        case 4: rdq3_notice(door, "A merchant claims dragons have been circling the northern cliffs."); tavern_note(p, "heard of dragons above the northern cliffs"); break;
        case 5: rdq3_notice(door, "The barkeep says the guilds are paying well for discreet work."); tavern_note(p, "heard guilds are hiring for discreet work"); break;
        case 6: rdq3_notice(door, "A scarred traveler mutters that rivals have been following successful heroes."); tavern_note(p, "heard rivals stalk successful adventurers"); break;
        default: rdq3_notice(door, "Word is the dungeon depths are growing more dangerous every week."); tavern_note(p, "heard the dungeon is becoming more dangerous"); break;
    }
    pause_enter();
}

static void tavern_gamble(Door32 *door, Player *p) {
    char buf[32];
    uint32_t wager;
    ask_string("Wager amount: ", buf, sizeof(buf));
    wager = (uint32_t)atoi(buf);
    if (wager == 0 || wager > p->gold) {
        rdq3_warn(door, "Bad wager.");
        pause_enter();
        return;
    }
    if (roll(1, 100) <= 45) {
        p->gold += wager;
        save_player(p);
        rdq3_notice(door, "The dice favor you. You double your money.");
        tavern_note(p, "won a tavern dice game");
    } else {
        p->gold -= wager;
        save_player(p);
        rdq3_warn(door, "The house wins. Your purse feels lighter.");
        tavern_note(p, "lost badly at tavern dice");
    }
    pause_enter();
}

static void tavern_shady_job(Door32 *door, Player *p) {
    int j = roll(1, 4);
    FILE *fp;
    char line[256];
    rdq3_section_title(door, "Shady Stranger");
    switch (j) {
        case 1: rdq3_notice(door, "A hooded fixer pays you to deliver a sealed pouch. No questions."); p->gold += 70; p->exp += 20; snprintf(line, sizeof(line), "%s ran a sealed-pouch errand for a hooded fixer", p->name); break;
        case 2: rdq3_notice(door, "A fence buys a relic fragment you 'found' in the ruins."); p->gold += 95; p->exp += 15; snprintf(line, sizeof(line), "%s sold questionable relic goods to a tavern fence", p->name); break;
        case 3: rdq3_warn(door, "A bad deal turns into a knife fight and you barely escape."); p->hp = p->hp > 12 ? p->hp - 12 : 1; p->gold += 25; snprintf(line, sizeof(line), "%s survived a shady back-room deal gone wrong", p->name); break;
        default: rdq3_notice(door, "A masked broker offers names of rivals for the right price."); if (p->gold >= 30) p->gold -= 30; p->exp += 25; snprintf(line, sizeof(line), "%s bought rival information from a masked broker", p->name); break;
    }
    save_player(p);
    fp = fopen(SHADY_JOBS, "a");
    if (fp) { fprintf(fp, "%s\n", line); fclose(fp); }
    tavern_note(p, line);
    pause_enter();
}

static void tavern_rival_scene(Door32 *door, Player *p) {
    int r = roll(1, 4);
    rdq3_section_title(door, "Rival Encounter");
    switch (r) {
        case 1: rdq3_warn(door, "A rival buys the room a drink and loudly mocks your latest exploits."); tavern_note(p, "was mocked publicly by a rival in the tavern"); break;
        case 2: rdq3_notice(door, "A rival slips you a challenge note promising an arena meeting."); tavern_note(p, "received a challenge note from a rival"); break;
        case 3: rdq3_warn(door, "Someone tries to start a fight, but the barkeep throws you both out."); p->hp = p->hp > 5 ? p->hp - 5 : 1; save_player(p); tavern_note(p, "was thrown out after a tavern brawl"); break;
        default: rdq3_notice(door, "A rival studies you from the shadows, then vanishes into the rain."); tavern_note(p, "felt watched by a silent rival"); break;
    }
    pause_enter();
}

void do_tavern(Door32 *door, Player *p) {
    char buf[32];
    rdq3_maybe_show_menu_art("tavern");
    for (;;) {
        if (!rdq3_menu_art_available("tavern"))
            rdq3_section_title(door, "The Rusty Flagon");
        rdq3_menu_item(door, 1, "Hear gossip");
        rdq3_menu_item(door, 2, "Gamble with dice");
        rdq3_menu_item(door, 3, "Meet shady stranger");
        rdq3_menu_item(door, 4, "Rival encounter");
        rdq3_menu_item(door, 5, "Back room / arena");
        rdq3_menu_item(door, 6, "Social drama event");
        rdq3_menu_item(door, 7, "Read tavern log");
        rdq3_menu_item(door, 8, "Back");
        rdq3_menu_prompt(door);
        dinput(door, buf, sizeof(buf));
        switch (atoi(buf)) {
            case 1: tavern_rumor(door, p); break;
            case 2: tavern_gamble(door, p); break;
            case 3: tavern_shady_job(door, p); break;
            case 4: tavern_rival_scene(door, p); break;
            case 5: rdq3_tavern_extra_menu(door, p); break;
            case 6: rdq3_social_drama_event(door, p); break;
            case 7: rdq3_show_tavern_log(door); break;
            case 8: return;
            default: rdq3_warn(door, "Invalid selection."); pause_enter(); break;
        }
    }
}
