#include "../include/rdq3.h"

void rdq3_show_player_scoreboard(Door32 *door) {
    Player ps[128], tmp;
    int n = list_players(ps, 128), i, j;
    rdq3_maybe_show_menu_art("world");
    if (!rdq3_menu_art_available("world"))
        rdq3_section_title(door, "Scoreboard");
    for (i = 0; i < n; ++i) {
        for (j = i + 1; j < n; ++j) {
            uint32_t wi = ps[i].wins, wj = ps[j].wins;
            uint32_t li = ps[i].level, lj = ps[j].level;
            uint32_t gi = ps[i].gold + ps[i].bank_gold;
            uint32_t gj = ps[j].gold + ps[j].bank_gold;
            if (wj > wi || (wj == wi && (lj > li || (lj == li && gj > gi)))) {
                tmp = ps[i]; ps[i] = ps[j]; ps[j] = tmp;
            }
        }
    }
    for (i = 0; i < n; ++i)
        doutf(door, "%2d. %-20s L%-3u W%-4u G%-8u D%-3u\n",
              i + 1, ps[i].name, ps[i].level, ps[i].wins,
              ps[i].gold + ps[i].bank_gold, ps[i].dungeon_depth);
    pause_enter();
}

void do_world_and_rankings(Door32 *door, Player *p) {
    char buf[32];
    for (;;) {
        rdq3_maybe_show_menu_art("world");
        if (!rdq3_menu_art_available("world"))
            rdq3_section_title(door, "World / Rankings");
        rdq3_menu_item(door, 1, "Network standings");
        rdq3_menu_item(door, 2, "World notices");
        rdq3_menu_item(door, 3, "Kingdom war log");
        rdq3_menu_item(door, 4, "Seasonal events log");
        rdq3_menu_item(door, 5, "Network crises log");
        rdq3_menu_item(door, 6, "Trigger kingdom war event");
        rdq3_menu_item(door, 7, "Trigger seasonal event");
        rdq3_menu_item(door, 8, "Trigger network crisis");
        rdq3_menu_item(door, 9, "Territory control board");
        rdq3_menu_item(door, 10, "Run conquest event");
        rdq3_menu_item(door, 11, "Territory log");
        rdq3_menu_item(door, 12, "Advance network season");
        rdq3_menu_item(door, 13, "Network season log");
        rdq3_menu_item(door, 14, "Graveyard");
        rdq3_menu_item(door, 15, "Rebirth log");
        rdq3_menu_item(door, 16, "Network tournament board");
        rdq3_menu_item(door, 17, "Run tournament match");
        rdq3_menu_item(door, 18, "Tournament log");
        rdq3_menu_item(door, 19, "Advance seasonal ladder");
        rdq3_menu_item(door, 20, "Ladder log");
        rdq3_menu_item(door, 21, "Crown board-wide champion");
        rdq3_menu_item(door, 22, "Champions log");
        rdq3_menu_item(door, 23, "Back");
        rdq3_menu_prompt(door);
        dinput(door, buf, sizeof(buf));
        switch (atoi(buf)) {
            case 1: rdq3_show_network_standings(door); break;
            case 2: rdq3_show_world_notices(door); break;
            case 3: rdq3_show_war_log(door); break;
            case 4: rdq3_show_season_log(door); break;
            case 5: rdq3_show_network_crises(door); break;
            case 6: rdq3_run_kingdom_war_event(door, p); break;
            case 7: rdq3_run_seasonal_event(door, p); break;
            case 8: rdq3_run_network_crisis(door, p); break;
            case 9: rdq3_show_territory_board(door); break;
            case 10: rdq3_run_conquest_event(door, p); break;
            case 11: rdq3_show_territory_log(door); break;
            case 12: rdq3_advance_network_season(door); break;
            case 13: rdq3_show_network_seasons(door); break;
            case 14: rdq3_show_graveyard(door); break;
            case 15: rdq3_show_rebirth_log(door); break;
            case 16: rdq3_show_tournament_board(door); break;
            case 17: rdq3_run_tournament_match(door, p); break;
            case 18: rdq3_show_tournament_log(door); break;
            case 19: rdq3_advance_seasonal_ladder(door); break;
            case 20: rdq3_show_ladder_log(door); break;
            case 21: rdq3_crown_board_champion(door, p); break;
            case 22: rdq3_show_champions(door); break;
            case 23: return;
            default: rdq3_warn(door, "Invalid selection."); pause_enter(); break;
        }
    }
}
