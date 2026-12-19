/* RDQ3 -- the Quest Board.  Three quests a day, chosen for your level;
 * progress is tracked as you play, and rewards (gold, experience and
 * sometimes gems) are claimed at the board. */
#include "../include/rdq3.h"

static void describe(const Player *p, int i, char *out, size_t n)
{
    uint32_t t = p->quest_target[i];
    switch (p->quest_type[i]) {
    case Q_FOREST:  snprintf(out, n, "Slay %u monsters in the forest or dungeon", t); break;
    case Q_DUNGEON: snprintf(out, n, "Reach floor %u of the dungeon", t); break;
    case Q_JOUST:   snprintf(out, n, "Win %u joust%s", t, t == 1 ? "" : "s"); break;
    case Q_GOLD:    snprintf(out, n, "Win %s gold at the tavern or casino", fmtnum(t)); break;
    case Q_PVP:     snprintf(out, n, "Defeat another hero in combat"); break;
    default:        snprintf(out, n, "Find %u gem%s", t, t == 1 ? "" : "s"); break;
    }
}

static void reward(const Player *p, int i, uint32_t *gold, uint32_t *exp, uint32_t *gems)
{
    uint32_t L = p->level, hard = p->quest_type[i] == Q_PVP || p->quest_type[i] == Q_DUNGEON || p->quest_type[i] == Q_GEMS;
    *gold = (hard ? 400 : 250) * L * L * L / 2 + 200;
    *exp = (exp_needed(L < MAX_LEVEL ? L : MAX_LEVEL - 1) / (hard ? 6 : 10)) + 20;
    *gems = hard ? 1 : 0;
}

static void new_quests(Player *p)
{
    int i, used[Q_TYPES] = { 0 };
    p->quest_day = today();
    for (i = 0; i < NUM_QUESTS; i++) {
        int t, tries = 0;
        do {
            t = rand() % Q_TYPES;
            if (t == Q_DUNGEON && p->deepest >= MAX_FLOOR) t = Q_FOREST;
        } while ((used[t] || (t == Q_PVP && p->level < 2)) && ++tries < 20);
        used[t] = 1;
        p->quest_type[i] = (uint32_t)t;
        p->quest_prog[i] = 0;
        p->quest_done[i] = 0;
        switch (t) {
        case Q_FOREST:  p->quest_target[i] = 5 + (uint32_t)(rand() % 8); break;
        case Q_DUNGEON: p->quest_target[i] = p->deepest + 1; break;
        case Q_JOUST:   p->quest_target[i] = 1 + (uint32_t)(rand() % 2); break;
        case Q_GOLD:    p->quest_target[i] = 50 * p->level * p->level; break;
        case Q_PVP:     p->quest_target[i] = 1; break;
        default:        p->quest_target[i] = 1 + (uint32_t)(rand() % 2); break;
        }
    }
}

void quest_progress(int type, uint32_t amount)
{
    Player *p = &g_me;
    int i;
    if (p->quest_day != today()) return;
    for (i = 0; i < NUM_QUESTS; i++) {
        if ((int)p->quest_type[i] != type || p->quest_done[i]) continue;
        if (type == Q_DUNGEON) p->quest_prog[i] = p->deepest;
        else p->quest_prog[i] = p->quest_prog[i] + amount < p->quest_prog[i] ? 4000000000u : p->quest_prog[i] + amount;
        if (p->quest_prog[i] >= p->quest_target[i]) {
            char d[96];
            p->quest_done[i] = 1;
            describe(p, i, d, sizeof d);
            say("|13Quest complete: %s! Claim your reward at the Quest Board.|07\n", d);
        }
    }
}

void quest_board(void)
{
    Player *p = &g_me;
    if (p->quest_day != today()) { new_quests(p); db_save(p); }
    for (;;) {
        int i, claimable = 0;
        char k;
        cls();
        status_bar();
        header("The Quest Board");
        say("  |07Notices flap on a board outside the town hall. New ones go up every dawn.\n\n");
        for (i = 0; i < NUM_QUESTS; i++) {
            char d[96];
            uint32_t g, e, gm;
            describe(p, i, d, sizeof d);
            reward(p, i, &g, &e, &gm);
            say("  |14%d|08) %s%-44s|07", i + 1, p->quest_done[i] == 2 ? "|08" : "|15", d);
            if (p->quest_done[i] == 2) say(" |08claimed|07\n");
            else if (p->quest_done[i] == 1) { say(" |10DONE -- claim!|07\n"); claimable = 1; }
            else say(" |08%s/%s|07\n", fmtnum(p->quest_prog[i] > p->quest_target[i] ? p->quest_target[i] : p->quest_prog[i]), fmtnum(p->quest_target[i]));
            if (p->quest_done[i] != 2) say("     |08reward: %s gold, %s experience%s|07\n", fmtnum(g), fmtnum(e), gm ? ", a gem" : "");
        }
        say("\n");
        if (claimable) opt('C', "Claim rewards");
        opt('R', "Return to town");
        say("\n |15Your choice|08:|07 ");
        k = getkey(claimable ? "CR" : "R");
        say("%c\n", k);
        if (k == 'R') return;
        for (i = 0; i < NUM_QUESTS; i++) {
            uint32_t g, e, gm;
            if (p->quest_done[i] != 1) continue;
            reward(p, i, &g, &e, &gm);
            p->quest_done[i] = 2;
            p->gold = p->gold + g < p->gold ? 4000000000u : p->gold + g;
            gain_exp(p, e);
            p->gems += gm;
            p->quests_completed++;
            say("|14The town clerk pays out %s gold%s.|07\n", fmtnum(g), gm ? " and a gem" : "");
        }
        check_achievements(p);
        db_save(p);
        pausekey();
    }
}
