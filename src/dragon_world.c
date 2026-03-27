#include "../include/rdq3.h"

#define DRAGON_WORLD_FILE DATA_DIR "/dragon_world.txt"
#define DRAGON_HUNT_FILE  DATA_DIR "/dragon_hunts.dat"
#define DRAGON_SIGHT_FILE DATA_DIR "/dragon_sightings.txt"
#define DRAGON_RARE_FILE  DATA_DIR "/rare_dragon_log.txt"

typedef struct {
    char player[PLAYER_NAME_LEN];
    uint32_t sightings;
    uint32_t rare_kills;
    uint32_t hunt_count;
    uint32_t world_flags;
} DragonHuntState;

static const char *rare_dragons[] = {
    "Crimson Skyfang",
    "Frost Maw",
    "Nightcoil",
    "Storm Tyrant"
};

static void append_line_local(const char *path, const char *line) {
    FILE *fp = fopen(path, "a");
    if (!fp) return;
    fprintf(fp, "%s\n", line);
    fclose(fp);
}

static int load_hunts(DragonHuntState *buf, int max) {
    FILE *fp = fopen(DRAGON_HUNT_FILE, "rb");
    int n = 0;
    if (!fp) return 0;
    while (n < max && fread(&buf[n], sizeof(DragonHuntState), 1, fp) == 1) n++;
    fclose(fp);
    return n;
}

static void save_hunts(DragonHuntState *buf, int n) {
    FILE *fp = fopen(DRAGON_HUNT_FILE, "wb");
    if (!fp) return;
    fwrite(buf, sizeof(DragonHuntState), (size_t)n, fp);
    fclose(fp);
}

static DragonHuntState get_hunt_state(Player *p) {
    DragonHuntState rows[256];
    DragonHuntState s;
    int n = load_hunts(rows, 256);
    int i;
    memset(&s, 0, sizeof(s));
    snprintf(s.player, sizeof(s.player), "%s", p->name);
    for (i = 0; i < n; ++i)
        if (strcasecmp(rows[i].player, p->name) == 0)
            return rows[i];
    return s;
}

static void put_hunt_state(const DragonHuntState *s) {
    DragonHuntState rows[256];
    int n = load_hunts(rows, 256);
    int i;
    for (i = 0; i < n; ++i) {
        if (strcasecmp(rows[i].player, s->player) == 0) {
            rows[i] = *s;
            save_hunts(rows, n);
            return;
        }
    }
    if (n < 256) {
        rows[n++] = *s;
        save_hunts(rows, n);
    }
}

static void dragon_world_note(const char *text) {
    append_line_local(DRAGON_WORLD_FILE, text);
}

static void dragon_sighting_note(Player *p, const char *text) {
    char line[256];
    snprintf(line, sizeof(line), "%s: %s", p->name, text);
    append_line_local(DRAGON_SIGHT_FILE, line);
}

static void rare_dragon_note(Player *p, const char *dragon) {
    char line[256];
    snprintf(line, sizeof(line), "%s defeated %s", p->name, dragon);
    append_line_local(DRAGON_RARE_FILE, line);
}

static void show_file_or_msg(Door32 *door, const char *title, const char *path, const char *msg) {
    FILE *fp = fopen(path, "r");
    char line[256];
    rdq3_maybe_show_menu_art("dragons");
    if (!rdq3_menu_art_available("dragons"))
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

void rdq3_show_dragon_world(Door32 *door) {
    show_file_or_msg(door, "Dragon World Events", DRAGON_WORLD_FILE, "No dragon world events have been recorded yet.");
}

void rdq3_show_dragon_sightings(Door32 *door) {
    show_file_or_msg(door, "Dragon Sightings", DRAGON_SIGHT_FILE, "No dragon sightings have been posted yet.");
}

void rdq3_show_rare_dragon_log(Door32 *door) {
    show_file_or_msg(door, "Rare Dragon Hunts", DRAGON_RARE_FILE, "No rare dragons have been slain yet.");
}

void rdq3_show_dragon_hunter_board(Door32 *door, Player *p) {
    DragonHuntState s = get_hunt_state(p);
    char line[64];
    rdq3_maybe_show_menu_art("dragons");
    if (!rdq3_menu_art_available("dragons"))
        rdq3_section_title(door, "Dragon Hunter Board");
    snprintf(line, sizeof(line), "%u", s.sightings);
    rdq3_info_line(door, "Sightings: ", line);
    snprintf(line, sizeof(line), "%u", s.hunt_count);
    rdq3_info_line(door, "Hunts Attempted: ", line);
    snprintf(line, sizeof(line), "%u", s.rare_kills);
    rdq3_info_line(door, "Rare Kills: ", line);
    pause_enter();
}

void rdq3_dragon_world_event(Door32 *door, Player *p) {
    DragonHuntState s = get_hunt_state(p);
    char line[256];
    int e = roll(1, 6);
    rdq3_maybe_show_menu_art("dragons");
    if (!rdq3_menu_art_available("dragons"))
        rdq3_section_title(door, "Dragon World Event");

    switch (e) {
        case 1:
            rdq3_notice(door, "A red shadow passes over the fields and livestock vanish by dawn.");
            dragon_world_note("A red shadow was seen over the low fields.");
            dragon_sighting_note(p, "saw a red dragon shadow sweep over the farms");
            s.sightings += 1;
            break;
        case 2:
            rdq3_notice(door, "A hunter swears a white wyrm sleeps in the mountain ice caves.");
            dragon_world_note("Hunters report a white wyrm in the ice caves.");
            dragon_sighting_note(p, "heard of a white wyrm in the ice caves");
            s.sightings += 1;
            break;
        case 3:
            rdq3_warn(door, "The market erupts in panic after a dragon scream echoes over town.");
            dragon_world_note("Town markets panicked after a dragon scream at dusk.");
            dragon_sighting_note(p, "was present when dragon panic hit the market");
            s.sightings += 1;
            break;
        case 4:
            rdq3_notice(door, "A black-scaled terror was seen circling the old ruined tower.");
            dragon_world_note("A black dragon has been sighted at the ruined tower.");
            dragon_sighting_note(p, "heard of a black dragon at the ruined tower");
            s.sightings += 1;
            break;
        case 5:
            rdq3_notice(door, "A hermit offers a map to an old dragon nesting ground.");
            p->exp += 50;
            save_player(p);
            dragon_world_note("A hermit map to a dragon nesting ground changed hands.");
            dragon_sighting_note(p, "obtained a map to a nesting ground");
            s.sightings += 1;
            break;
        default:
            rdq3_warn(door, "Travelers whisper that a storm dragon hunts along the western ridge.");
            dragon_world_note("Travelers report a storm dragon on the western ridge.");
            dragon_sighting_note(p, "heard of a storm dragon on the western ridge");
            s.sightings += 1;
            break;
    }
    put_hunt_state(&s);
    pause_enter();
}

void rdq3_rare_dragon_hunt(Door32 *door, Player *p) {
    DragonHuntState s = get_hunt_state(p);
    int idx = roll(0, 3);
    const char *dragon = rare_dragons[idx];
    uint32_t hp = 110 + p->level * 6 + idx * 20;
    uint32_t atk = 12 + p->level + idx * 3;
    char line[256];

    rdq3_maybe_show_menu_art("dragons");
    if (!rdq3_menu_art_available("dragons"))
        rdq3_section_title(door, "Rare Dragon Hunt");

    s.hunt_count += 1;
    put_hunt_state(&s);

    snprintf(line, sizeof(line), "You track %s into a blasted hunting ground.", dragon);
    rdq3_notice(door, line);

    if (rdq3_combat_encounter(door, p, dragon, hp, atk, 260 + idx * 90, 180 + idx * 60, 0) > 0) {
        s = get_hunt_state(p);
        s.rare_kills += 1;
        put_hunt_state(&s);
        p->achievements |= 0x20;
        save_player(p);
        rare_dragon_note(p, dragon);
        snprintf(line, sizeof(line), "%s was slain by %s in a rare hunt.", dragon, p->name);
        dragon_world_note(line);
        rdq3_notice(door, "The realm will talk about this hunt for weeks.");
    }
    pause_enter();
}
