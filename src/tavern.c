/* RDQ3 -- the Rusty Flagon Tavern: gossip, the Dragon Casino, arm
 * wrestling, and the barkeep, who can be bribed to unlock a sleeping
 * hero's room. */
#include "../include/rdq3.h"
#include "snd.h"

void pvp_attack(Player *target, int break_in);       /* pvp.c */

static void arm_wrestle(void)
{
    Player *p = &g_me;
    uint32_t stake = 50 * p->level * p->level;
    int you = 0, him = 0, round;
    uint32_t brute = 10 + p->level * (p->level + 7) / 2 + (uint32_t)(rand() % (int)(p->level * 3 + 1));
    if (p->wrestled) { say("\n|07Bram the smith rubs his elbow. \"Once a day, friend. Tomorrow.\"\n"); pausekey(); return; }
    say("\n|07Bram the smith slams his forearm on the table. \"|15%s|07 gold says you can't beat me.\"\n", fmtnum(stake));
    if (p->gold < stake) { say("|12You can't cover the bet.|07\n"); pausekey(); return; }
    if (!yesno("|07Take the bet?")) return;
    p->wrestled = 1;
    p->gold -= stake;
    for (round = 1; round <= 3 && you < 2 && him < 2; round++) {
        uint32_t a = p->str / 2 + (uint32_t)(rand() % (int)(p->str + 1)), b = brute / 2 + (uint32_t)(rand() % (int)(brute + 1));
        say("|08Round %d...|07 press a key to heave!", round);
        anykey();
        say("\n");
        snd_sfx(a >= b ? SFX_CRIT : SFX_HURT);
        if (a >= b) { you++; say("|10You slam his knuckles to the wood!|07\n"); }
        else { him++; say("|12He forces your arm down.|07\n"); }
    }
    if (you > him) {
        p->gold += stake * 2;
        snd_sfx(SFX_GOLD);
        p->gold_won += stake;
        quest_progress(Q_GOLD, stake);
        say("\n|14The tavern roars! You win |15%s|14 gold.|07\n", fmtnum(stake));
        news("%s|07 beat Bram the smith at arm wrestling.", p->name);
    } else {
        say("\n|07Bram pockets your gold with a grin. \"Better luck tomorrow.\"\n");
    }
    db_save(p);
    pausekey();
}

static void bribe_barkeep(void)
{
    Player *all = NULL, *me = &g_me;
    int n = db_load_all(&all), i, shown = 0;
    uint32_t bribe = 4 * (25 * me->level * me->level) + 100;
    long pick;
    int idx[64];
    say("\n|07The barkeep polishes a mug. \"Rooms are private. But for |15%s|07 gold, I might lose a key...\"\n", fmtnum(bribe));
    if (!require_alive_turn(0)) { free(all); return; }
    if (!me->pvp_left) { say("|12You've done enough fighting with other heroes today.|07\n"); pausekey(); free(all); return; }
    for (i = 0; i < n && shown < 64; i++) {
        Player *t = &all[i];
        if (!(t->flags & PF_RESTING) || (t->flags & PF_DEAD) || !strcmp(t->name, me->name) || db_is_online(t)) continue;
        if (t->level + 3 < me->level) continue;           /* the same rule as on the road: no bullying */
        if (shown && shown % 14 == 0) pausekey();
        idx[shown] = i;
        say("  |14%2d|08) |07", shown + 1);
        name_padded(t->name, 28);
        say(" |08level |15%u|07\n", t->level);
        shown++;
    }
    if (!shown) { say("|07\"Nobody's sleeping here tonight.\"\n"); pausekey(); free(all); return; }
    pick = ask_num("  |15Whose room? |08(ENTER to forget it)|07 ", 1, shown);
    if (pick < 1) { free(all); return; }
    if (me->gold < bribe) { say("|12You don't have the bribe.|07\n"); pausekey(); free(all); return; }
    me->gold -= bribe;
    db_save(me);
    say("|07The barkeep slides a key across the bar and looks the other way.\n");
    pvp_attack(&all[idx[pick - 1]], 1);
    free(all);
}

void tavern(void)
{
    place_intro("tavern", "The Rusty Flagon Tavern");
    for (;;) {
        char k;
        snd_music(MUS_TAVERN);
        cls();
        status_bar();
        header("The Rusty Flagon");
        say("  |07Smoke, song and spilled ale. A dice game rattles in the corner, and a stair\n"
            "  leads down to the |14Dragon Casino|07.\n\n");
        opt('G', "Gossip -- hear today's news");
        opt('C', "The Dragon Casino");
        opt('W', "Arm-wrestle Bram the smith |08(once a day)|07");
        opt('B', "Bribe the barkeep |08(break into a sleeping hero's room)|07");
        opt('R', "Return to town");
        say("\n |15Your choice|08:|07 ");
        k = getkey("GCWBR");
        say("%c\n", k);
        switch (k) {
        case 'R': return;
        case 'G': show_news(0); break;
        case 'C': casino(); break;
        case 'W': arm_wrestle(); break;
        case 'B': bribe_barkeep(); break;
        }
        if (g_me.flags & PF_DEAD) return;
    }
}
