#include "../include/rdq3.h"

static void show_player_panel(Door32 *door, Player *p) {
    rdq3_color(door, "1;34");
    dout(door, "\n----------------------------------------------------------\n");

    rdq3_color(door, "1;37");
    doutf(door, " %-18s ", p->name);

    rdq3_color(door, "1;36");
    dout(door, "Class:");
    rdq3_color(door, "1;37");
    doutf(door, "%-10s ", p->class_name);

    rdq3_color(door, "1;36");
    dout(door, "L:");
    rdq3_color(door, "1;37");
    doutf(door, "%-3u ", p->level);

    rdq3_color(door, "1;36");
    dout(door, "HP:");
    rdq3_color(door, "1;33");
    doutf(door, "%-3u/%-3u\n", p->hp, p->max_hp);

    rdq3_color(door, "1;36");
    dout(door, " Gold:");
    rdq3_color(door, "1;37");
    doutf(door, "%-8u ", p->gold);

    rdq3_color(door, "1;36");
    dout(door, "Bank:");
    rdq3_color(door, "1;37");
    doutf(door, "%-8u ", p->bank_gold);

    rdq3_color(door, "1;36");
    dout(door, "Turns:");
    rdq3_color(door, "1;37");
    doutf(door, "%-3u ", rdq3_turns_left(p));

    rdq3_color(door, "1;36");
    dout(door, "Guild:");
    rdq3_color(door, "1;37");
    doutf(door, "%-3u\n", p->guild_id);

    rdq3_color(door, "1;36");
    dout(door, " STR:");
    rdq3_color(door, "1;37");
    doutf(door, "%-3u ", p->str);

    rdq3_color(door, "1;36");
    dout(door, "AGI:");
    rdq3_color(door, "1;37");
    doutf(door, "%-3u ", p->agi);

    rdq3_color(door, "1;36");
    dout(door, "INT:");
    rdq3_color(door, "1;37");
    doutf(door, "%-3u ", p->intel);

    rdq3_color(door, "1;36");
    dout(door, "Wins:");
    rdq3_color(door, "1;37");
    doutf(door, "%-4u ", p->wins);

    rdq3_color(door, "1;36");
    dout(door, "Loss:");
    rdq3_color(door, "1;37");
    doutf(door, "%-4u\n", p->losses);

    rdq3_color(door, "1;34");
    dout(door, "----------------------------------------------------------\n");
    rdq3_reset(door);
}

static void show_town_menu_text(Door32 *door, Player *p) {
    int is_admin = rdq3_is_admin_user(door, p);

    rdq3_menu_header(door, "Town Square");
    rdq3_menu_item(door, 1,  "Hunting Grounds");
    rdq3_menu_item(door, 2,  "Training Hall");
    rdq3_menu_item(door, 3,  "Royal Bank");
    rdq3_menu_item(door, 4,  "Traveler's Inn");
    rdq3_menu_item(door, 5,  "Rusty Flagon Tavern");
    rdq3_menu_item(door, 6,  "Jousting Arena");
    rdq3_menu_item(door, 7,  "Guild Hall");
    rdq3_menu_item(door, 8,  "Dragon Lair");
    rdq3_menu_item(door, 9,  "Journey & Trade");
    rdq3_menu_item(door, 10, "Dungeon Depths");
    rdq3_menu_item(door, 11, "Achievements");
    rdq3_menu_item(door, 12, "InterBBS");
    rdq3_menu_item(door, 13, "World / Rankings");
    rdq3_menu_item(door, 14, "Progress / Reports");
    rdq3_menu_item(door, 15, "BBS Features");
    rdq3_menu_item(door, 16, "PvP Center");
    rdq3_menu_item(door, 17, "Final Beta Tools");
    rdq3_menu_item(door, 18, "Scoreboard");
    rdq3_menu_item(door, 19, "Save and Quit");
    if (is_admin) rdq3_menu_item(door, 20, "Admin Center");
    rdq3_menu_prompt(door);
}

static void show_town_menu_art(Door32 *door, Player *p) {
    int is_admin = rdq3_is_admin_user(door, p);

    rdq3_show_screen("main");

    if (is_admin) {
        rdq3_color(door, "1;33");
        dout(door, "\n20) Admin Center\n");
        rdq3_reset(door);
    }

    dout(door, "\n");
}

void rdq3_main_menu(Door32 *door, Player *p) {
    char buf[64];
    int art_available;

    daily_reset(p);

    for (;;) {
        clear_screen();
        show_player_panel(door, p);

        art_available = rdq3_menu_art_available("main");
        if (art_available) {
            show_town_menu_art(door, p);
        } else {
            show_town_menu_text(door, p);
        }

        dinput(door, buf, sizeof(buf));

        switch (atoi(buf)) {
            case 1:  do_hunt(door, p); break;
            case 2:  do_train(door, p); break;
            case 3:  do_bank(door, p); break;
            case 4:  do_inn(door, p); break;
            case 5:  do_tavern(door, p); break;
            case 6:  do_joust(door, p); break;
            case 7:  do_guilds(door, p); break;
            case 8:  do_dragons(door, p); break;
            case 9:  do_journey(door, p); break;
            case 10: do_dungeon(door, p); break;
            case 11: do_achievements(door, p); break;
            case 12: do_interbbs(door, p); break;
            case 13: do_world_and_rankings(door, p); break;
            case 14: do_progress_center(door, p); break;
            case 15: do_bbs_features(door, p); break;
            case 16: do_pvp_center(door, p); break;
            case 17: do_final_parity_center(door, p); break;
            case 18: rdq3_show_player_scoreboard(door); break;
            case 19: save_player(p); return;
            case 20:
                if (rdq3_is_admin_user(door, p)) do_admin_center(door, p);
                else { rdq3_warn(door, "Invalid selection."); pause_enter(); }
                break;
            default:
                rdq3_warn(door, "Invalid selection.");
                pause_enter();
                break;
        }
    }
}