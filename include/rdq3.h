/* RDQ3 -- Red Dragon Quest III.  Version 2: a rebuilt, LORD-style door.
 *
 * Layout of the source:
 *   door32.c      OpenDoors session start-up (drop files, local mode)
 *   ui.c          all terminal output/input (pipe colors, keys, prompts)
 *   scene.c       battles on screen (HD pictures or half blocks)
 *   art.c         the HD art: unpacking, scaling, sending
 *   term.c caps.c the terminal: cell buffer, keys, what it can do
 *   snd.c         sound effects and music (SyncTERM)
 *   db.c          the player file, with locking for multi-node BBSes
 *   world.c       daily world event, news, mail, Hall of Fame, win state
 *   tables.c      monsters, masters, weapons, armor, bosses (balance data)
 *   combat.c      the one fight engine every battle uses
 *   town.c        Town Square and the daily reset
 *   forest.c training.c shops.c bank.c inn.c tavern.c casino.c joust.c
 *   dungeon.c lair.c guild.c pvp.c quests.c social.c rankings.c
 *   chargen.c cemetery.c admin.c        the locations
 *   scorehub.c    InterBBS score sharing through the A-Net Score Hub
 */
#ifndef RDQ3_H
#define RDQ3_H

#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE 1
#endif

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include <stdarg.h>
#include <stddef.h>
#include <sys/types.h>
#include <sys/stat.h>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <windows.h>
#include <io.h>
#include <direct.h>
#define mkdir_p(p) _mkdir(p)
#define strcasecmp _stricmp
#define strncasecmp _strnicmp
#else
#include <unistd.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/types.h>
#define mkdir_p(p) mkdir((p), 0777)
#endif

#define RDQ3_VERSION_STR "2.1.0"
#define RDQ3_WIDE2(s)     L##s
#define RDQ3_WIDE(s)      RDQ3_WIDE2(s)
#define DATA_DIR         "data"

#define NAME_LEN   32      /* character name, may contain |NN color codes */
#define USER_LEN   48      /* BBS user name from the drop file */
#define MAX_LEVEL  12
#define MAX_FLOOR  20
/* what a hero can carry into a fight */
#define MAX_POTIONS 6
#define MAX_ELIXIRS 1
#define MAX_BOMBS   5
#define MAX_KEYS    10
#define NUM_QUESTS 3

enum { CLS_WARRIOR, CLS_ROGUE, CLS_MAGE, CLS_COUNT };

/* flags */
#define PF_DEAD      0x01
#define PF_RESTING   0x02
#define PF_DELETED   0x04
#define PF_FEMALE    0x08
#define PF_CHAMPION  0x10   /* holds the Champion of the Lists title */
#define PF_PRAYED    0x20   /* used the free prayer since this death */

/* One player.  Fixed size and padded, so new fields can be added later
 * without converting the file again. */
typedef struct {
    char     name[NAME_LEN];
    char     user[USER_LEN];
    uint32_t flags;
    uint32_t cls;
    uint32_t level, exp, gold, bank, gems;
    uint32_t hp, max_hp, str, def, agi;
    uint32_t weapon, armor;                 /* tier 0-12 */
    uint32_t potions, elixirs, bombs, keys;

    uint32_t day;                           /* day of the last daily reset */
    uint32_t fights_left, pvp_left, jousts_left, skill_left;
    uint32_t master_tried, wrestled, revives_today, champ_tried;
    uint32_t death_day;

    uint32_t floor, deepest, bosses;        /* dungeon; bosses = bitmask of named bosses slain */
    uint32_t companion, companion_day;      /* hired companion and the day the contract runs out */
    uint32_t guild_id;

    uint32_t kills, pvp_wins, pvp_losses, joust_wins, deaths, dragon_kills, wild_dragons, masters_beaten;
    uint32_t achievements;

    uint32_t quest_day;
    uint32_t quest_type[NUM_QUESTS], quest_target[NUM_QUESTS], quest_prog[NUM_QUESTS], quest_done[NUM_QUESTS];

    uint32_t exp_total;                     /* lifetime experience (never drops) */
    uint32_t exp_today, exp_today_day;      /* for the Best Day board */
    uint32_t created, last_on, online_until, online_node;
    uint32_t incoming_bank;                 /* gold other players sent while you were on */
    uint32_t hub_story_sent, hub_daily_sent;
    uint32_t quests_completed, gold_won;     /* gold_won: today's casino/arm-wrestling winnings, for quests */
    uint32_t dragon_tried;                   /* faced the Red Dragon today */
    uint32_t display;                        /* COLOR_* (caps.h) */
    uint32_t options;                        /* OPT_*: things switched off */
    uint32_t reserved[35];
} Player;

#define OPT_NO_SOUND  1
#define OPT_NO_MUSIC  2
#define OPT_PLAIN     4       /* no pictures: battles as text, places as ANSI */

/* the session */
typedef struct {
    int  local;
    int  node;
    char user_name[USER_LEN];
    char bbs_name[64];
    int  sec_level;
    int  ansi;
    int  is_admin;
} Door32;

extern Door32 g_door;
extern Player g_me;          /* the logged-in player */
extern int    g_have_me;

/* ---- door32.c ---- */
int  door32_init(Door32 *d, int argc, char **argv);

/* ---- ui.c ---- */
void ui_init(void);
void ui_start(void);                          /* asks the caller's terminal what it can do */
void ui_settings(void);                       /* the hero's display and sound settings */
void ui_stop(void);                           /* before leaving: put the terminal back */
void options_menu(void);
void say(const char *fmt, ...);               /* printf + |NN color codes */
void say_raw(const char *s);                  /* exact bytes, \n -> \r\n */
void cls(void);
char getkey(const char *valid);               /* waits for one of valid (upper case) */
void pausekey(void);
void anykey(void);                            /* the same without the words */
void bar(uint32_t cur, uint32_t max, int color);
int  yesno(const char *prompt);               /* single key Y/N, ENTER = no */
long ask_num(const char *prompt, long min, long max);   /* -1 = cancelled */
void ask_text(const char *prompt, char *out, size_t outsz);
void header(const char *title);
void opt(char key, const char *text);         /* one menu line */
void opt2(char k1, const char *t1, char k2, const char *t2);
void show_art(const char *topic);             /* full-screen embedded art */
int  art_available(const char *topic);
int  place_page(const char *topic, const char *caption);   /* a location's picture, and a key */
void place_intro(const char *topic, const char *caption);  /* the same, on the first visit per session */
void strip_pipes(const char *in, char *out, size_t outsz);
const char *a_an(const char *name);           /* "a " or "an " or "" (names that need none) */
void name_padded(const char *name, int width);
const char *fmtnum(uint32_t v);               /* 1,234,567 (rotating static buffers) */
void sleep_ms(int ms);

/* ---- config.c ---- */
int  cfg_int(const char *key, int def);
const char *cfg_str(const char *key, const char *def);
int  cfg_has_value(const char *key, const char *value);   /* any line key=value */
const char *rdq3_cfg_bbs_name(void);

/* ---- tables.c ---- */
enum { HIT_BLADE, HIT_CLAW, HIT_BOW, HIT_MAGIC, HIT_FIRE, HIT_FROST };   /* how a foe strikes, for the battle scene */
typedef struct { const char *name; uint32_t hp, atk, gold, exp; const char *verb; int style; } Monster;
typedef struct { const char *name; uint32_t value; uint32_t price; } Gear;
extern const Gear WEAPONS[MAX_LEVEL + 1];
extern const Gear ARMOR[MAX_LEVEL + 1];
extern const char *CLASS_NAME[CLS_COUNT];
extern const char *CLASS_SKILL[CLS_COUNT];
const Monster *forest_monster(uint32_t level);
const Monster *master_for(uint32_t level);      /* the master who promotes you from this level */
uint32_t exp_needed(uint32_t level);            /* experience needed before facing the master */
void level_gains(uint32_t new_level, uint32_t *hp, uint32_t *str, uint32_t *def);
const Monster *dungeon_monster(uint32_t floor);
const Monster *dungeon_boss(uint32_t floor);    /* NULL unless floor is a boss floor */
const char *boss_relic(int boss_index);
const char *rank_title(const Player *p);

/* ---- db.c ---- */
int  db_init(void);                               /* creates/converts data/players.dat */
int  db_lock(void);
void db_unlock(void);
int  db_find(const char *name, Player *out);      /* by visible name, any case */
int  db_find_user(const char *user, Player *out);
int  db_create(Player *p);                        /* 0 if the name is taken */
int  db_save(Player *p);                          /* also collects incoming gold */
int  db_load_all(Player **out);                   /* caller frees; deleted ones skipped */
int  db_update(const char *name, void (*fn)(Player *, void *), void *ctx);
int  db_is_online(const Player *p);
void db_set_online(Player *p, int online);

/* ---- world.c ---- */
enum { EV_NONE, EV_BLOODMOON, EV_CARAVAN, EV_PLAGUE, EV_FESTIVAL, EV_GOLDRUSH, EV_DRAGONSLEEP, EV_STORM, EV_COUNT };
uint32_t today(void);
int  world_event(void);                           /* today's event, running the daily roll if needed */
const char *world_event_text(int ev);
void news(const char *fmt, ...);
void show_news(int days_back);
void mail_send(const char *to, const char *from, const char *fmt, ...);
int  mail_count(const char *name);
void mail_read(const char *name);
void mail_clear_all(void);
void hof_add(const Player *p);
void hof_show(void);
int  game_won(char *winner, size_t n);            /* game locked by a winner? */
void game_set_won(const Player *p);
void game_reset_won(void);

/* ---- combat.c ---- */
typedef struct {
    char name[48];
    uint32_t hp, atk;
    uint32_t gold, exp;
    const char *verb;
    int no_flee;
    int is_player;            /* a real player: their gear and stats */
    char how[96];             /* "was slain by..." for the news; empty: this fight can't kill */
    int breath_pct;           /* chance a round of fire breath (the Red Dragon) */
    int style;                /* HIT_* */
    int art, place;           /* what a battle scene shows: art_ids.h, PLACE_* (0: none) */
} Foe;
enum { FIGHT_WON, FIGHT_FLED, FIGHT_DIED };
int  fight(Foe *f);
extern void (*g_fight_dropped)(int died);         /* a duel: what the rival gets if the caller hangs up in it */
void fight_hangup(void);                          /* exit hook: a caller who hangs up in a fight takes a parting blow */
uint32_t player_attack_power(const Player *p);
uint32_t player_defense(const Player *p);
void gain_exp(Player *p, uint32_t exp);
void foe_from_monster(Foe *f, const Monster *m, double scale);
void foe_from_player(Foe *f, const Player *p);

/* ---- town.c ---- */
void town_square(void);
void show_credits(void);
void daily_reset(Player *p);
void status_bar(void);
int  require_alive_turn(int fights);              /* checks death/fights; 1 = ok */
void check_achievements(Player *p);
extern const char *ACHIEVEMENTS[];
extern const int ACHIEVEMENT_COUNT;

/* ---- locations ---- */
void forest(void);
void training_hall(void);
void weapons_armor(void);
void healer(void);
void bank(void);
int  inn(void);                                   /* 1 = rested, session over */
void tavern(void);
void casino(void);
void joust(void);
void dungeon(void);
void dragon_lair(void);
void guild_hall(void);
void pvp_menu(void);
void quest_board(void);
void quest_progress(int type, uint32_t amount);
void mail_and_news(void);
void rankings(void);
void show_stats(const Player *p);
int  character_setup(void);                       /* 1 = g_me loaded */
int  cemetery(void);                              /* 1 = alive again, 0 = session over */
void kill_player(Player *p, const char *how);
uint32_t mark_dead(Player *p, const char *how);   /* the same without a word; the gold lost */
void admin_center(void);
void companion_menu(void);
const char *companion_name(uint32_t c);
uint32_t inn_room_cost(const Player *p);
uint32_t guild_bonus_pct(const Player *p);

/* quest types */
enum { Q_FOREST, Q_DUNGEON, Q_JOUST, Q_GOLD, Q_PVP, Q_GEMS, Q_TYPES };

/* ---- scorehub.c ---- */
#include "../src/scorehub.h"
void hub_report(Player *p);                       /* queue changed board scores */

#endif
