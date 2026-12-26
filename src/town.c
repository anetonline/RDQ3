/* RDQ3 -- the Town Square, the daily reset and achievements. */
#include "../include/rdq3.h"
#include "snd.h"
#include "OpenDoor.h"

const char *ACHIEVEMENTS[] = {
    "First Blood -- win your first fight",
    "Monster Hunter -- 100 monsters slain",
    "Slayer of Thousands -- 1,000 monsters slain",
    "Promoted -- defeat your first master",
    "Seasoned -- reach level 6",
    "Legend -- reach level 12",
    "Deep Delver -- reach dungeon floor 10",
    "Abyss Walker -- reach dungeon floor 20",
    "Relic Hunter -- claim all four relics",
    "Jouster -- win 10 jousts",
    "Champion of the Lists -- unhorse the arena champion",
    "Duelist -- win 10 fights against other players",
    "Wyrm Hunter -- slay a wild dragon",
    "Dragonslayer -- slay the Red Dragon",
    "Wealthy -- keep 1,000,000 gold in the bank",
    "Questor -- complete 25 quests",
};
const int ACHIEVEMENT_COUNT = (int)(sizeof ACHIEVEMENTS / sizeof ACHIEVEMENTS[0]);

void check_achievements(Player *p)
{
    int got[16], i;
    got[0] = p->kills >= 1;
    got[1] = p->kills >= 100;
    got[2] = p->kills >= 1000;
    got[3] = p->masters_beaten >= 1;
    got[4] = p->level >= 6;
    got[5] = p->level >= 12;
    got[6] = p->deepest >= 10;
    got[7] = p->deepest >= 20;
    got[8] = (p->bosses & 15) == 15;
    got[9] = p->joust_wins >= 10;
    got[10] = (p->flags & PF_CHAMPION) != 0;
    got[11] = p->pvp_wins >= 10;
    got[12] = p->wild_dragons >= 1;
    got[13] = p->dragon_kills >= 1;
    got[14] = p->bank >= 1000000;
    got[15] = p->quests_completed >= 25;
    for (i = 0; i < ACHIEVEMENT_COUNT && i < 16; i++) {
        if (got[i] && !(p->achievements & (1u << i))) {
            char title[64];
            const char *dash;
            p->achievements |= 1u << i;
            dash = strstr(ACHIEVEMENTS[i], " --");
            snprintf(title, sizeof title, "%.*s", dash ? (int)(dash - ACHIEVEMENTS[i]) : 40, ACHIEVEMENTS[i]);
            snd_sfx(SFX_GEM);
            say("\n|13*** Achievement unlocked: |15%s|13 ***|07\n", title);
            news("%s|07 earned the achievement |13%s|07.", p->name, title);
        }
    }
}

void daily_reset(Player *p)
{
    uint32_t d = today();
    if (p->day == d) return;
    p->day = d;
    p->fights_left = (uint32_t)cfg_int("daily_turns", 20);
    if (p->fights_left < 1 || p->fights_left > 200) p->fights_left = 20;
    p->pvp_left = 3;
    p->jousts_left = 3;
    p->skill_left = 1 + p->level / 2 + ((p->bosses & 8) ? 1 : 0);
    p->master_tried = p->wrestled = p->revives_today = p->champ_tried = p->dragon_tried = 0;
    p->gold_won = 0;
    p->flags &= ~PF_RESTING;
    if (p->flags & PF_DEAD) {                      /* a new day raises the dead */
        p->flags &= ~(PF_DEAD | PF_PRAYED);
        say("\n|10Dawn breaks over the cemetery, and you rise again.|07\n");
    }
    p->hp = p->max_hp;
    if (p->bank) {                                 /* 1% interest, capped by level */
        uint32_t cap = 5000u * p->level * p->level, i = p->bank / 100;
        if (i > cap) i = cap;
        if (i) {
            p->bank += i;
            say("|10The Royal Bank pays you |15%s|10 gold in interest.|07\n", fmtnum(i));
        }
    }
    if (p->exp_today_day != d) { p->exp_today_day = d; p->exp_today = 0; }
}

void status_bar(void)
{
    /* worst case 77 and 79 columns: never wraps on an 80-column screen */
    Player *p = &g_me;
    char hp[24];
    snprintf(hp, sizeof hp, "%u/%u", p->hp, p->max_hp);
    say("|09\xDA\xC4\xC4|07 ");
    name_padded(p->name, 20);
    say(" |08Lv|15%-2u |11%-13.13s |08HP |%02d%-11s |08Gold |14%s\n",
        p->level, rank_title(p), p->hp < p->max_hp / 4 ? 12 : 15, hp, fmtnum(p->gold));
    say("|09\xC0\xC4\xC4|07 |08Bank |14%-13s |08Gems |13%-5u |08Fights |15%-3u |08Skill |15%-2u |08Floor |15%u|08/|07%u",
        fmtnum(p->bank), p->gems, p->fights_left, p->skill_left, p->floor, p->deepest);
    if (p->companion && p->companion_day >= today()) say(" |11+%s", companion_name(p->companion));
    say("|07\n");
}

/* call before anything that costs forest fights or can get you killed */
int require_alive_turn(int fights)
{
    if (g_me.flags & PF_DEAD) {
        say("\n|12You are dead. The living have no business with you.|07\n");
        pausekey();
        return 0;
    }
    if (fights && g_me.fights_left < (uint32_t)fights) {
        say("\n|12You're too tired for that today. (%d fight%s needed, %u left)|07\n", fights, fights == 1 ? "" : "s", g_me.fights_left);
        pausekey();
        return 0;
    }
    return 1;
}

static void town_menu(void)
{
    int ev = world_event();
    int art = art_available("main");
    cls();
    status_bar();
    if (art) {
        /* main.ans fills rows 3-21 under the 2-line status bar. Its menu box
         * keeps two free rows, used for Options and the admin item (column
         * 54) and the letters notice (row 19, column 28), so the worst case
         * still fits in 23 rows: the sysop's local window shows only 23, under
         * OpenDoors' own status bar. Then back to the line after the art. */
        int m = mail_count(g_me.name);
        show_art("main");
        say_raw("\x1b[18;54H\x1b[1;30m(\x1b[1;33mO\x1b[1;30m)\x1b[0;32m Options\x1b[0m");
        if (g_door.is_admin) say_raw("\x1b[19;54H\x1b[1;30m(\x1b[1;33m!\x1b[1;30m)\x1b[0;32m Sysop Center\x1b[0m");
        if (m) {
            say_raw("\x1b[19;28H");
            say("|13%d letter%s waiting (M)|07", m, m == 1 ? "" : "s");
        }
        say_raw("\x1b[22;1H");
    } else {
        header("Town Square");
        opt2('F', "The Dark Forest", 'R', "Rusty Flagon Tavern");
        opt2('D', "Dungeon Depths", 'J', "Jousting Arena");
        opt2('L', "Dragon Lair", 'G', "Guild Hall");
        opt2('T', "Training Hall", 'A', "Attack a Player");
        opt2('W', "Weapons & Armor", 'Q', "Quest Board");
        opt2('H', "Healer & Apothecary", 'M', "Mail & News");
        opt2('B', "Royal Bank", 'V', "View Rankings");
        opt2('I', "Traveler's Inn", 'Y', "Your Stats");
        opt2('O', "Options", 'X', "Leave the realm");
    }
    if (ev != EV_NONE) say(" |08Today:|07 %s\n", world_event_text(ev));
    if (!art) {
        int m = mail_count(g_me.name);
        if (m) say(" |13You have %d letter%s waiting (M).|07\n", m, m == 1 ? "" : "s");
    }
    if (g_door.is_admin && !art) say(" |08(|14!|08) Sysop: Admin Center|07\n");
    say(" |15Your choice|08:|07 ");
}

/* Shown as the player leaves.  The title screen, the Town Square menu
 * and the armory are cozmo's ANSI. */
void show_credits(void)
{
    snd_music(MUS_TITLE);
    cls();
    header("Red Dragon Quest III");
    say("\n\n|07          Thanks for playing, |15%s|07. The realm will be here tomorrow.\n\n", g_me.name);
    say("|08          -------------------------------------------------------\n\n");
    say("|07                  Game by |15StingRay|07 of |11A-Net Online BBS\n");
    say("|08                          https://a-net.online\n\n");
    say("|07        Title screen, Town Square and armory ANSI by |15cozmo|07 of\n");
    say("|12                         Lunatics Unleashed BBS\n");
    say("|08                lunaticsunleashed.ddns.net  (telnet 2333)\n\n");
    say("|08          -------------------------------------------------------\n");
    say("|08                            version %s|07\n", RDQ3_VERSION_STR);
    pausekey();
}

void town_square(void)
{
    for (;;) {
        char k;
        char winner[64];
        if (g_me.flags & PF_DEAD) {
            if (!cemetery()) return;
            continue;
        }
        if (game_won(winner, sizeof winner) && !g_door.is_admin) {
            cls();
            say("\n|14The realm is at peace.|07\n\n%s|07 has slain the Red Dragon and won the game.\n", winner);
            say("Their name is carved in the Hall of Fame.\n\nYour sysop will start a new game soon.\n");
            pausekey();
            hof_show();
            return;
        }
        daily_reset(&g_me);                     /* a session that runs past midnight */
        check_achievements(&g_me);
        db_save(&g_me);
        snd_music(MUS_TOWN);
        town_menu();
        k = getkey(g_door.is_admin ? "FDLTWHBIRJGAQMVYXO!?" : "FDLTWHBIRJGAQMVYXO?");
        say("%c\n", k);
        switch (k) {
            case 'F': forest(); break;
            case 'D': dungeon(); break;
            case 'L': dragon_lair(); break;
            case 'T': training_hall(); break;
            case 'W': weapons_armor(); break;
            case 'H': healer(); break;
            case 'B': bank(); break;
            case 'I': if (inn()) return; break;
            case 'R': tavern(); break;
            case 'J': joust(); break;
            case 'G': guild_hall(); break;
            case 'A': pvp_menu(); break;
            case 'Q': quest_board(); break;
            case 'M': mail_and_news(); break;
            case 'V': rankings(); break;
            case 'Y': show_stats(&g_me); break;
            case '!': admin_center(); if (!g_have_me) return; break;
            case 'O': options_menu(); break;
            case '?': break;
            case 'X':
                if (yesno("\n|07Leave the realm for today?")) { show_credits(); return; }
                break;
        }
    }
}
