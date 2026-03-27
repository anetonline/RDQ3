#include "../include/rdq3.h"

#define ROUTE_STATE_FILE DATA_DIR "/route_state.dat"
#define WORLD_NOTICE_FILE DATA_DIR "/world_notices.txt"
#define TRADE_LOG_FILE DATA_DIR "/trade_routes.txt"
#define DRAMA_LOG_FILE DATA_DIR "/daily_drama.txt"

typedef struct {
    char player[PLAYER_NAME_LEN];
    uint32_t north_runs;
    uint32_t east_runs;
    uint32_t south_runs;
    uint32_t west_runs;
    uint32_t contraband_runs;
} RouteState;

static const char *route_names[] = {
    "North Road",
    "East Road",
    "South Road",
    "West Road",
    "Smuggler Run"
};

static void append_line_local(const char *path, const char *line) {
    FILE *fp = fopen(path, "a");
    if (!fp) return;
    fprintf(fp, "%s\n", line);
    fclose(fp);
}

static int load_routes(RouteState *buf, int max) {
    FILE *fp = fopen(ROUTE_STATE_FILE, "rb");
    int n = 0;
    if (!fp) return 0;
    while (n < max && fread(&buf[n], sizeof(RouteState), 1, fp) == 1) n++;
    fclose(fp);
    return n;
}

static void save_routes(RouteState *buf, int n) {
    FILE *fp = fopen(ROUTE_STATE_FILE, "wb");
    if (!fp) return;
    fwrite(buf, sizeof(RouteState), (size_t)n, fp);
    fclose(fp);
}

static RouteState get_route_state(Player *p) {
    RouteState rows[256];
    RouteState s;
    int n = load_routes(rows, 256);
    int i;
    memset(&s, 0, sizeof(s));
    snprintf(s.player, sizeof(s.player), "%s", p->name);
    for (i = 0; i < n; ++i)
        if (strcasecmp(rows[i].player, p->name) == 0)
            return rows[i];
    return s;
}

static void put_route_state(const RouteState *s) {
    RouteState rows[256];
    int n = load_routes(rows, 256);
    int i;
    for (i = 0; i < n; ++i) {
        if (strcasecmp(rows[i].player, s->player) == 0) {
            rows[i] = *s;
            save_routes(rows, n);
            return;
        }
    }
    if (n < 256) {
        rows[n++] = *s;
        save_routes(rows, n);
    }
}

static void route_note(Player *p, const char *text) {
    char line[256];
    snprintf(line, sizeof(line), "%s: %s", p->name, text);
    append_line_local(TRADE_LOG_FILE, line);
}

static void drama_note(const char *text) {
    append_line_local(DRAMA_LOG_FILE, text);
}

static void world_notice(const char *text) {
    append_line_local(WORLD_NOTICE_FILE, text);
}

static void show_file_or_msg(Door32 *door, const char *title, const char *path, const char *msg) {
    FILE *fp = fopen(path, "r");
    char line[256];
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

void rdq3_show_world_notices(Door32 *door) {
    rdq3_maybe_show_menu_art("world");
    show_file_or_msg(door, "World Notices", WORLD_NOTICE_FILE, "No world notices have been posted yet.");
}

void rdq3_show_trade_routes(Door32 *door, Player *p) {
    RouteState s = get_route_state(p);
    char line[64];
    rdq3_maybe_show_menu_art("journey");
    if (!rdq3_menu_art_available("journey"))
        rdq3_section_title(door, "Trade Routes");
    snprintf(line, sizeof(line), "%u", s.north_runs); rdq3_info_line(door, "North Road: ", line);
    snprintf(line, sizeof(line), "%u", s.east_runs); rdq3_info_line(door, "East Road: ", line);
    snprintf(line, sizeof(line), "%u", s.south_runs); rdq3_info_line(door, "South Road: ", line);
    snprintf(line, sizeof(line), "%u", s.west_runs); rdq3_info_line(door, "West Road: ", line);
    snprintf(line, sizeof(line), "%u", s.contraband_runs); rdq3_info_line(door, "Smuggler Run: ", line);
    pause_enter();
}

static void apply_route_counter(RouteState *s, int route) {
    switch (route) {
        case 1: s->north_runs++; break;
        case 2: s->east_runs++; break;
        case 3: s->south_runs++; break;
        case 4: s->west_runs++; break;
        case 5: s->contraband_runs++; break;
    }
}

static void run_route_event(Door32 *door, Player *p, int route) {
    RouteState s = get_route_state(p);
    char line[256];
    int rollv = roll(1, 100);
    apply_route_counter(&s, route);
    put_route_state(&s);

    if (route == 1) {
        if (rollv <= 25) {
            rdq3_warn(door, "Wolves harry your caravan in the northern mist.");
            p->hp = p->hp > 8 ? p->hp - 8 : 1;
            route_note(p, "was bloodied by wolves on the North Road");
        } else {
            p->gold += 70; p->exp += 25;
            rdq3_notice(door, "Fur traders pay well for your northern escort.");
            route_note(p, "profited from fur traders on the North Road");
        }
    } else if (route == 2) {
        if (rollv <= 35) {
            p->gold = p->gold > 30 ? p->gold - 30 : 0;
            rdq3_warn(door, "East Road thieves cut your purse and vanish.");
            route_note(p, "was robbed on the East Road");
        } else {
            p->gold += 95; p->exp += 20;
            rdq3_notice(door, "Spice merchants reward your quick delivery.");
            route_note(p, "made a strong spice profit on the East Road");
        }
    } else if (route == 3) {
        if (rollv <= 30) {
            rdq3_warn(door, "Flooded lowlands ruin half your cargo.");
            p->gold = p->gold > 20 ? p->gold - 20 : 0;
            route_note(p, "lost cargo in the southern lowlands");
        } else {
            p->gold += 80; p->exp += 30;
            rdq3_notice(door, "Grain lords pay handsomely for safe passage.");
            route_note(p, "earned a grain-lord contract on the South Road");
        }
    } else if (route == 4) {
        if (rollv <= 22) {
            rdq3_notice(door, "A hidden shrine on the western ridge grants insight.");
            p->exp += 60;
            route_note(p, "found a hidden shrine on the West Road");
        } else {
            p->gold += 60; p->exp += 15;
            rdq3_notice(door, "Your mountain trade run returns modest profit.");
            route_note(p, "returned with mountain trade profit from the West Road");
        }
    } else {
        if (rollv <= 45) {
            rdq3_warn(door, "A contraband deal turns ugly, but you escape with a cut of the take.");
            p->hp = p->hp > 10 ? p->hp - 10 : 1;
            p->gold += 40;
            route_note(p, "survived a bloody Smuggler Run deal");
        } else {
            p->gold += 140; p->exp += 35;
            rdq3_notice(door, "Your smuggler contact pays double for silence and speed.");
            route_note(p, "scored a huge contraband profit on the Smuggler Run");
        }
    }

    save_player(p);
    snprintf(line, sizeof(line), "%s was seen traveling %s", p->name, route_names[route - 1]);
    world_notice(line);
    pause_enter();
}

void rdq3_trade_route_menu(Door32 *door, Player *p) {
    char buf[32];
    for (;;) {
        rdq3_maybe_show_menu_art("journey");
        if (!rdq3_menu_art_available("journey"))
            rdq3_section_title(door, "Trade Routes");
        rdq3_menu_item(door, 1, "North Road (wolves / fur trade)");
        rdq3_menu_item(door, 2, "East Road (thieves / spice trade)");
        rdq3_menu_item(door, 3, "South Road (floods / grain trade)");
        rdq3_menu_item(door, 4, "West Road (shrines / mountain trade)");
        rdq3_menu_item(door, 5, "Smuggler Run (high risk / high reward)");
        rdq3_menu_item(door, 6, "View route history");
        rdq3_menu_item(door, 7, "Back");
        rdq3_menu_prompt(door);
        dinput(door, buf, sizeof(buf));
        switch (atoi(buf)) {
            case 1: case 2: case 3: case 4: case 5:
                run_route_event(door, p, atoi(buf));
                break;
            case 6:
                rdq3_show_trade_routes(door, p);
                break;
            case 7:
                return;
            default:
                rdq3_warn(door, "Invalid selection.");
                pause_enter();
                break;
        }
    }
}

void rdq3_daily_world_drama(Door32 *door, Player *p) {
    char line[256];
    int e = roll(1, 6);
    rdq3_maybe_show_menu_art("world");
    if (!rdq3_menu_art_available("world"))
        rdq3_section_title(door, "Daily World Drama");
    switch (e) {
        case 1:
            rdq3_notice(door, "Town criers announce that guild contracts now favor bold adventurers.");
            snprintf(line, sizeof(line), "%s heard that guild contracts are paying unusually well today", p->name);
            break;
        case 2:
            rdq3_warn(door, "Rumors spread that a rival has placed eyes on your movements.");
            snprintf(line, sizeof(line), "%s was named in whispered rival gossip around town", p->name);
            break;
        case 3:
            rdq3_notice(door, "A dragon sighting over the ridge sends the market into panic buying.");
            snprintf(line, sizeof(line), "%s witnessed market panic after a dragon sighting", p->name);
            break;
        case 4:
            rdq3_warn(door, "A brawl near the square leaves the whole town edgy and suspicious.");
            snprintf(line, sizeof(line), "%s walked through a square-side riot at dusk", p->name);
            break;
        case 5:
            rdq3_notice(door, "A royal notice promises glory to those who survive the lower dungeon halls.");
            snprintf(line, sizeof(line), "%s heard a royal proclamation about the lower dungeon halls", p->name);
            break;
        default:
            rdq3_notice(door, "Travelers whisper that smuggler routes are unusually profitable tonight.");
            snprintf(line, sizeof(line), "%s heard that smugglers are paying premium rates tonight", p->name);
            break;
    }
    drama_note(line);
    world_notice(line);
    pause_enter();
}

void rdq3_show_daily_drama(Door32 *door) {
    show_file_or_msg(door, "Town Drama", DRAMA_LOG_FILE, "No town drama has been recorded yet.");
}
