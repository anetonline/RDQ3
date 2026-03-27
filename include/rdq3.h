#ifndef RDQ3_H
#define RDQ3_H

#define _DEFAULT_SOURCE 1

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include <stdarg.h>

#ifdef _WIN32
#include <io.h>
#include <direct.h>
#include <windows.h>
#define mkdir_p(p) _mkdir(p)
#define strcasecmp _stricmp
#else
#include <unistd.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/types.h>
#define mkdir_p(p) mkdir((p), 0777)
#endif

#define RDQ3_VERSION 1
#define PLAYER_NAME_LEN 32
#define CLASS_NAME_LEN 16
#define GUILD_NAME_LEN 32
#define DRAGON_NAME_LEN 32
#define BBS_NAME_LEN 64
#define MAX_MONSTERS 8
#define MAX_LINES 256
#define MAX_PACKET_TEXT 128
#define DATA_DIR "data"
#define IBBS_DIR "interbbs"
#define ANSI_DIR "ansi"

typedef struct {
    char name[PLAYER_NAME_LEN];
    char class_name[CLASS_NAME_LEN];
    uint32_t level;
    uint32_t exp;
    uint32_t gold;
    uint32_t bank_gold;
    uint32_t hp;
    uint32_t max_hp;
    uint32_t str;
    uint32_t agi;
    uint32_t intel;
    uint32_t wins;
    uint32_t losses;
    uint32_t jousts;
    uint32_t guild_id;
    uint32_t dragon_id;
    uint32_t dungeon_depth;
    uint32_t achievements;
    uint32_t last_day;
    uint32_t node_num;
    char bbs_name[BBS_NAME_LEN];
    uint8_t deleted;
} Player;

typedef struct {
    uint32_t id;
    char name[GUILD_NAME_LEN];
    char leader[PLAYER_NAME_LEN];
    uint32_t treasury;
    uint32_t wins;
    uint32_t losses;
    uint32_t ally_id;
    uint32_t enemy_id;
    uint8_t deleted;
} Guild;

typedef struct {
    uint32_t id;
    char owner[PLAYER_NAME_LEN];
    char name[DRAGON_NAME_LEN];
    uint32_t level;
    uint32_t hunger;
    uint32_t power;
    uint32_t mood;
    uint8_t deleted;
} Dragon;

typedef struct {
    uint32_t version;
    uint32_t count;
} DatHeader;

typedef struct {
    char from_bbs[BBS_NAME_LEN];
    char from_player[PLAYER_NAME_LEN];
    char type[16];
    char arg1[MAX_PACKET_TEXT];
    char arg2[MAX_PACKET_TEXT];
    uint32_t value1;
    uint32_t value2;
} Packet;

typedef struct {
    FILE *in;
    FILE *out;
    int local;
    int node;
    char user_name[PLAYER_NAME_LEN];
    char bbs_name[BBS_NAME_LEN];
    int cols;
    int rows;
    int sec_level;
} Door32;

void rng_seed(void);
int roll(int min, int max);
void strlower(char *s);
void trim_newline(char *s);
void pause_enter(void);
int ask_int(const char *prompt, int min, int max);
void ask_string(const char *prompt, char *out, size_t outsz);
void ensure_dirs(void);
void clear_screen(void);
void color(int code);
void reset_color(void);
void show_ansi_file(const char *path, int delay_ms);
uint32_t current_day_number(void);
void rdq3_show_splash(void);
void rdq3_show_screen(const char *topic);

int door32_init(Door32 *d, const char *drop_path);
void door32_close(Door32 *d);
void dout(Door32 *d, const char *s);
void doutf(Door32 *d, const char *fmt, ...);
void dinput(Door32 *d, char *buf, size_t bufsz);
int dyesno(Door32 *d, const char *prompt);

int load_or_create_player(Player *p, const char *name, const char *bbs_name, uint32_t node);
int save_player(const Player *p);
int find_player(const char *name, Player *out, uint32_t *index_out);
int list_players(Player *buf, int max);
void init_new_player(Player *p, const char *name, const char *bbs_name, uint32_t node);

int create_guild(const char *guild_name, const char *leader_name, uint32_t *guild_id_out);
int get_guild_by_id(uint32_t id, Guild *g, uint32_t *index_out);
int save_guild(const Guild *g, uint32_t index);
int list_guilds(Guild *buf, int max);

int create_dragon(const char *owner, const char *dragon_name, uint32_t *dragon_id_out);
int get_dragon_by_id(uint32_t id, Dragon *d, uint32_t *index_out);
int save_dragon(const Dragon *d, uint32_t index);

void player_menu(Door32 *door, Player *p);
void do_hunt(Door32 *door, Player *p);
void do_train(Door32 *door, Player *p);
void do_bank(Door32 *door, Player *p);
void do_inn(Door32 *door, Player *p);
void do_joust(Door32 *door, Player *p);
void do_guilds(Door32 *door, Player *p);
void do_dragons(Door32 *door, Player *p);
void do_journey(Door32 *door, Player *p);
void do_dungeon(Door32 *door, Player *p);
void do_achievements(Door32 *door, Player *p);
void do_world_and_rankings(Door32 *door, Player *p);
void do_progress_center(Door32 *door, Player *p);
void do_world_bulletins(Door32 *door, Player *p);
void do_bbs_features(Door32 *door, Player *p);
void do_interbbs(Door32 *door, Player *p);
void daily_reset(Player *p);

int packet_enqueue(const Packet *pkt);
int packet_list(Packet *buf, int max);
int packet_dequeue_all(Packet *buf, int max);
void interbbs_process_local(Player *p, Door32 *door);

#endif


void rdq3_check_level_up(Door32 *door, Player *p);
uint32_t rdq3_monster_attack(uint32_t level);
uint32_t rdq3_player_attack(Player *p);
void rdq3_apply_victory(Door32 *door, Player *p, uint32_t gold, uint32_t exp);
void rdq3_apply_defeat(Door32 *door, Player *p);

uint32_t rdq3_turns_left(Player *p);
int rdq3_use_turn(Player *p);
void rdq3_show_turns(Door32 *door, Player *p);
int rdq3_acquire_runtime_lock(Door32 *door);
void rdq3_release_runtime_lock(void);
void do_pvp_center(Door32 *door, Player *p);


int rdq3_cfg_daily_turns(void);
int rdq3_cfg_intro_delay_ms(void);
const char *rdq3_cfg_art_dir(void);

void do_final_parity_center(Door32 *door, Player *p);


int rdq3_combat_encounter(Door32 *door,
                          Player *p,
                          const char *enemy,
                          uint32_t enemy_hp_start,
                          uint32_t enemy_attack_bonus,
                          uint32_t win_gold,
                          uint32_t win_exp,
                          uint32_t achievement_flag);
void do_combat_log(Door32 *door);


void do_boss_fight_menu(Door32 *door, Player *p);
void do_pvp_duel_menu(Door32 *door, Player *p, Player *foe);
void do_dragon_battle_menu(Door32 *door, Player *p, Dragon *d, uint32_t didx);

void rdq3_main_menu(Door32 *door, Player *p);

void rdq3_box_title(Door32 *door, const char *title);
void rdq3_stat_line(Door32 *door, const char *label, uint32_t a, const char *label2, uint32_t b);
void rdq3_menu_prompt(Door32 *door);


void rdq3_journey_encounter(Door32 *door, Player *p);
void rdq3_guild_mission(Door32 *door, Player *p);
void rdq3_dragon_adventure(Door32 *door, Player *p);
void rdq3_dungeon_event(Door32 *door, Player *p);
void rdq3_show_encounter_log(Door32 *door);


uint32_t rdq3_weapon_bonus(Player *p);
uint32_t rdq3_armor_bonus(Player *p);
uint32_t rdq3_charm_bonus(Player *p);
uint32_t rdq3_class_special_damage(Door32 *door, Player *p, const char *enemy);
uint32_t rdq3_class_heal_bonus(Player *p);
void rdq3_equipment_shop(Door32 *door, Player *p);


uint32_t rdq3_potion_count(Player *p);
uint32_t rdq3_elixir_count(Player *p);
uint32_t rdq3_bomb_count(Player *p);
uint32_t rdq3_key_count(Player *p);
int rdq3_use_potion(Door32 *door, Player *p);
int rdq3_use_elixir(Door32 *door, Player *p);
int rdq3_use_bomb(Door32 *door, Player *p, uint32_t *damage_out);
int rdq3_use_key(Door32 *door, Player *p);
void rdq3_award_random_loot(Door32 *door, Player *p, int quality);
void rdq3_inventory_menu(Door32 *door, Player *p);
void rdq3_item_shop(Door32 *door, Player *p);


void rdq3_show_treasure_log(Door32 *door);
void rdq3_locked_chest(Door32 *door, Player *p);
void rdq3_treasure_room(Door32 *door, Player *p);
void rdq3_rare_drop(Door32 *door, Player *p);

void do_admin_center(Door32 *door, Player *p);


void rdq3_packet_meta_append(const Packet *pkt, const char *target_bbs);
void rdq3_packet_meta_clear(void);
void rdq3_choose_class_branch(Door32 *door, Player *p);
void do_quest_board(Door32 *door, Player *p);


uint32_t rdq3_branch_attack_bonus(Player *p);
uint32_t rdq3_branch_defense_bonus(Player *p);
uint32_t rdq3_branch_heal_bonus(Player *p);
void rdq3_show_branch_status(Door32 *door, Player *p);

typedef struct { int id; char target_bbs[BBS_NAME_LEN]; char type[32]; char from_bbs[BBS_NAME_LEN]; char from_player[PLAYER_NAME_LEN]; } PacketMeta;
int rdq3_packet_meta_list(PacketMeta *buf, int max);


const char *rdq3_branch_name(Player *p);
uint32_t rdq3_branch_active_cost(Player *p);
uint32_t rdq3_branch_active_damage(Door32 *door, Player *p, const char *enemy);
int rdq3_branch_world_unlock(Player *p);
int rdq3_branch_dragon_unlock(Player *p);
int rdq3_branch_guild_unlock(Player *p);

int rdq3_apply_local_identity(Door32 *door, int argc, char **argv);


void rdq3_record_bundle_manifest(const char *bundle_name, const char *target_bbs, int packet_count);
void rdq3_show_toss_log(Door32 *door);
void rdq3_show_bundle_manifest(Door32 *door);

void rdq3_readline(Door32 *door, char *buf, size_t bufsz);

void rdq3_character_setup(Door32 *door, Player *p);


void rdq3_ibbs_export_score_snapshot(void);
int rdq3_ibbs_route_target_node(const char *target_node, char *route_node, size_t route_node_sz);
int rdq3_ibbs_should_forward(const char *target_node);

int rdq3_ibbs_forward_pending(void);
void rdq3_ibbs_show_forward_log(void);


void rdq3_ibbs_export_scores_to_relay(void);
void rdq3_ibbs_merge_score_relay(void);
void rdq3_ibbs_sort_master_scores(void);


void rdq3_ibbs_build_standings_payload(void);
void rdq3_ibbs_build_world_payload(void);
void rdq3_ibbs_rebroadcast_hub_data(void);

void rdq3_color(Door32 *door, const char *code);

void rdq3_reset(Door32 *door);

void rdq3_menu_header(Door32 *door, const char *title);

void rdq3_menu_item(Door32 *door, int num, const char *text);

void toss_log(const char *fmt, ...);

void rdq3_section_title(Door32 *door, const char *title);

void rdq3_info_line(Door32 *door, const char *label, const char *value);

void rdq3_notice(Door32 *door, const char *msg);

void rdq3_warn(Door32 *door, const char *msg);

void rdq3_run_dungeon_event(Door32 *door, Player *p);

void rdq3_search_treasure_room(Door32 *door, Player *p);

void rdq3_open_locked_chest(Door32 *door, Player *p);

void rdq3_show_travel_report(Door32 *door, Player *p);

void rdq3_show_trade_ledger(Door32 *door, Player *p);

void rdq3_show_progress_summary(Door32 *door, Player *p);

void rdq3_send_local_mail_ui(Door32 *door, Player *p);

void rdq3_show_pvp_queue(Door32 *door);

void rdq3_issue_pvp_challenge(Door32 *door, Player *p);

void rdq3_show_pvp_rankings(Door32 *door);

void rdq3_show_world_news(Door32 *door);

void rdq3_show_network_standings(Door32 *door);

void rdq3_show_local_mail(Door32 *door, Player *p);

void rdq3_show_player_scoreboard(Door32 *door);
void rdq3_guild_contract_menu(Door32 *door, Player *p);
void rdq3_dragon_menu_extended(Door32 *door, Player *p);

void rdq3_show_rumors(Door32 *door);

void rdq3_show_rivals(Door32 *door);

void rdq3_show_dungeon_boss_board(Door32 *door);

void rdq3_record_dungeon_boss(Player *p, const char *boss);

void rdq3_lord_style_travel_event(Door32 *door, Player *p);

void rdq3_lord_style_dungeon_event(Door32 *door, Player *p);

void do_tavern(Door32 *door, Player *p);

void rdq3_show_tavern_log(Door32 *door);

int rdq3_menu_art_available(const char *name);

void rdq3_maybe_show_menu_art(const char *name);

void rdq3_show_arena_log(Door32 *door);

void rdq3_tavern_extra_menu(Door32 *door, Player *p);
int rdq3_is_admin_user(Door32 *door, Player *p);

void rdq3_show_rival_board(Door32 *door, Player *p);

void rdq3_show_arena_board(Door32 *door);

void rdq3_run_arena_wager_tier(Door32 *door, Player *p, int tier);

void rdq3_named_rival_encounter(Door32 *door, Player *p);

void rdq3_show_relic_board(Door32 *door, Player *p);

void rdq3_show_boss_board(Door32 *door, Player *p);

void rdq3_try_named_boss_encounter(Door32 *door, Player *p);

void rdq3_dungeon_relic_event(Door32 *door, Player *p);

void rdq3_show_world_notices(Door32 *door);

void rdq3_show_trade_routes(Door32 *door, Player *p);

void rdq3_trade_route_menu(Door32 *door, Player *p);

void rdq3_daily_world_drama(Door32 *door, Player *p);

void rdq3_show_daily_drama(Door32 *door);

void rdq3_show_dragon_world(Door32 *door);

void rdq3_show_dragon_sightings(Door32 *door);

void rdq3_show_rare_dragon_log(Door32 *door);

void rdq3_show_dragon_hunter_board(Door32 *door, Player *p);

void rdq3_dragon_world_event(Door32 *door, Player *p);

void rdq3_rare_dragon_hunt(Door32 *door, Player *p);

void rdq3_show_faction_board(Door32 *door, Player *p);

void rdq3_run_guild_politics(Door32 *door, Player *p);

void rdq3_show_housing_status(Door32 *door, Player *p);

void rdq3_run_lodging_upgrade(Door32 *door, Player *p);

void rdq3_run_prestige_action(Door32 *door, Player *p);

void rdq3_show_prestige_log(Door32 *door);

void rdq3_show_lodging_log(Door32 *door);

void rdq3_show_social_board(Door32 *door, Player *p);

void rdq3_run_courtship(Door32 *door, Player *p);

void rdq3_recruit_companion(Door32 *door, Player *p);

void rdq3_companion_adventure(Door32 *door, Player *p);

void rdq3_social_drama_event(Door32 *door, Player *p);

void rdq3_show_social_log(Door32 *door);

void rdq3_show_companion_log(Door32 *door);

void rdq3_run_kingdom_war_event(Door32 *door, Player *p);

void rdq3_run_seasonal_event(Door32 *door, Player *p);

void rdq3_run_network_crisis(Door32 *door, Player *p);

void rdq3_show_war_log(Door32 *door);

void rdq3_show_season_log(Door32 *door);

void rdq3_show_network_crises(Door32 *door);

void rdq3_show_legacy_board(Door32 *door, Player *p);

void rdq3_run_family_event(Door32 *door, Player *p);

void rdq3_run_inheritance_action(Door32 *door, Player *p);

void rdq3_show_legacy_log(Door32 *door);

void rdq3_show_territory_board(Door32 *door);

void rdq3_run_conquest_event(Door32 *door, Player *p);

void rdq3_show_territory_log(Door32 *door);

void rdq3_advance_network_season(Door32 *door);

void rdq3_show_network_seasons(Door32 *door);

void rdq3_show_graveyard(Door32 *door);

void rdq3_show_rebirth_log(Door32 *door);

void rdq3_record_death_and_rebirth(Door32 *door, Player *p, const char *cause);

void rdq3_run_rebirth(Door32 *door, Player *p);

void rdq3_run_heir_succession(Door32 *door, Player *p);

void rdq3_show_tournament_board(Door32 *door);

void rdq3_run_tournament_match(Door32 *door, Player *p);

void rdq3_show_tournament_log(Door32 *door);

void rdq3_advance_seasonal_ladder(Door32 *door);

void rdq3_show_ladder_log(Door32 *door);

void rdq3_crown_board_champion(Door32 *door, Player *p);

void rdq3_show_champions(Door32 *door);

void rdq3_show_equipment_board(Door32 *door, Player *p);

void rdq3_black_market_menu(Door32 *door, Player *p);

void rdq3_crafting_menu(Door32 *door, Player *p);

void rdq3_show_endgame_board(Door32 *door, Player *p);

void rdq3_run_ascension(Door32 *door, Player *p);

void rdq3_run_throne_claim(Door32 *door, Player *p);

void rdq3_run_realm_event(Door32 *door, Player *p);

void rdq3_show_endgame_log(Door32 *door);

void rdq3_ibbs_autopack_login(Door32 *door, Player *p);

void rdq3_ibbs_autopack_logout(Player *p);

void rdq3_ibbs_queue_login_heartbeat(Player *p);

void rdq3_ibbs_queue_player_delta(Player *p);

void rdq3_ibbs_queue_world_delta(Player *p);

int rdq3_ibbs_route_lookup(const char *routing_file, const char *target_node, char *route_node, size_t route_node_sz, char *outdir, size_t outdir_sz);

int rdq3_ibbs_build_from_queue(const char *routing_file, const char *out_root);

int rdq3_ibbs_run_inbound_import(void);

void rdq3_ibbs_verify_routing_file(const char *routing_file);

void rdq3_accept_pvp_challenge(Door32 *door, Player *p);
