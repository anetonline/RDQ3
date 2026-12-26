/* RDQ3 -- rankings (this BBS and the A-Net Score Hub) and your stats. */
#include "../include/rdq3.h"

static int by_rank(const void *a, const void *b)
{
    const Player *x = a, *y = b;
    if (x->dragon_kills != y->dragon_kills) return x->dragon_kills < y->dragon_kills ? 1 : -1;
    if (x->level != y->level) return x->level < y->level ? 1 : -1;
    if (x->exp_total != y->exp_total) return x->exp_total < y->exp_total ? 1 : -1;
    return 0;
}

static void local_list(void)
{
    Player *all = NULL;
    int n = db_load_all(&all), i;
    cls();
    header("Heroes of the Realm");
    say("  |08 #  %-26s %3s  %-8s %-18s %s|07\n", "Name", "Lvl", "Class", "Title", "Status");
    qsort(all, (size_t)n, sizeof(Player), by_rank);
    for (i = 0; i < n && i < 18; i++) {
        const Player *p = &all[i];
        const char *st = (p->flags & PF_DEAD) ? "|12dead" : db_is_online(p) ? "|10in the realm" : (p->flags & PF_RESTING) ? "|11at the Inn" : "";
        say("  |%02d%2d  ", !strcmp(p->name, g_me.name) ? 11 : 15, i + 1);
        name_padded(p->name, 26);
        say(" |15%3u  |11%-8s |07%-18s %s|07\n", p->level, CLASS_NAME[p->cls % CLS_COUNT], rank_title(p), st);
    }
    if (!n) say("  |08Nobody yet.|07\n");
    free(all);
    pausekey();
}

static int hub_rows(const char *board, int limit, long *age)
{
    HubRow rows[20];
    long a;
    int n = hub_board(board, rows, limit, &a), i;
    char me[NAME_LEN + 1];
    strip_pipes(g_me.name, me, sizeof me);
    if (a >= 0 && (*age < 0 || a < *age)) *age = a;
    if (a < 0) { say("  |08Not synchronized yet.|07\n"); return 0; }
    if (!n) { say("  |08No scores on this board yet.|07\n"); return 0; }
    for (i = 0; i < n; i++)
        say("  |%02d%2d. |13%-22.22s |%02d%-24.24s |10%12s|07\n", i ? 15 : 14, i + 1, rows[i].bbs,
            !strcmp(rows[i].player, me) ? 11 : i ? 15 : 14, rows[i].player, fmtnum((uint32_t)rows[i].score));
    return n;
}

static void network(int view)
{
    long age = -1;
    cls();
    header(view == 1 ? "InterBBS -- Hero Points" : view == 2 ? "InterBBS -- Best Day" : "InterBBS Leaderboards");
    say("  |08Heroes on every BBS sharing scores through the A-Net Score Hub.|07\n\n");
    if (view == 0 || view == 1) {
        say(" |14HERO POINTS|08 (lifetime experience, +500,000 per Red Dragon)|07\n");
        hub_rows(HUB_CAREER, view ? 16 : 7, &age);
    }
    if (view == 0 || view == 2) {
        say("%s |14BEST DAY|08 (most experience in one day)|07\n", view ? "" : "\n");
        hub_rows(HUB_BESTDAY, view ? 16 : 7, &age);
    }
    if (age >= 0 && age < 120) say("\n  |08Updated a moment ago.|07");
    else if (age >= 0) say("\n  |08Updated %ld minutes ago.|07", age / 60 > 99999 ? 99999 : age / 60);
    else say("\n  |08Scores go out in the background; the boards fill in after a sync.|07");
    pausekey();
}

void rankings(void)
{
    place_intro("world", "The Heroes of the Realm");
    for (;;) {
        char k;
        cls();
        status_bar();
        header("Rankings");
        opt('L', "Heroes of this realm");
        if (hub_enabled()) {
            opt('N', "InterBBS leaderboards");
            opt('P', "InterBBS -- Hero Points, full board");
            opt('D', "InterBBS -- Best Day, full board");
        }
        opt('H', "Hall of Fame");
        opt('Q', "Return to town");
        say("\n |15Your choice|08:|07 ");
        k = getkey(hub_enabled() ? "LNPDHQ" : "LHQ");
        say("%c\n", k);
        switch (k) {
        case 'Q': return;
        case 'L': local_list(); break;
        case 'N': network(0); break;
        case 'P': network(1); break;
        case 'D': network(2); break;
        case 'H': hof_show(); break;
        }
    }
}

void show_stats(const Player *p)
{
    int i, have = 0;
    place_intro("achievements", "Your Deeds");
    cls();
    header("Your Hero");
    say("  ");
    name_padded(p->name, 30);
    say("|11%s %s|07, level |15%u|07 %s\n\n", (p->flags & PF_FEMALE) ? "Female" : "Male", CLASS_NAME[p->cls % CLS_COUNT], p->level, rank_title(p));
    say("  |08Hit points |15%u|08/|07%-8u |08Strength |15%-6u |08Defense |15%-6u |08Agility |15%u\n", p->hp, p->max_hp, p->str, p->def, p->agi);
    say("  |08Weapon     |07%-16s |08(+%u)   |08Armor |07%-16s |08(+%u)\n", WEAPONS[p->weapon].name, WEAPONS[p->weapon].value, ARMOR[p->armor].name, ARMOR[p->armor].value);
    say("  |08Experience |15%-12s|08", fmtnum(p->exp));
    if (p->level < MAX_LEVEL) say(" (master at %s)", fmtnum(exp_needed(p->level)));
    say("   |08Lifetime |07%s\n", fmtnum(p->exp_total));
    say("  |08Gold |14%-14s |08Bank |14%-14s |08Gems |13%u\n", fmtnum(p->gold), fmtnum(p->bank), p->gems);
    say("  |08Kills |07%-6u |08Deaths |07%-4u |08Duels won/lost |07%u/%u  |08Jousts won |07%u  |08Quests |07%u\n",
        p->kills, p->deaths, p->pvp_wins, p->pvp_losses, p->joust_wins, p->quests_completed);
    say("  |08Deepest floor |07%-3u |08Wild dragons |07%-3u |08Red Dragon slain |07%u\n\n", p->deepest, p->wild_dragons, p->dragon_kills);
    say("  |15Achievements|07\n");
    for (i = 0; i < ACHIEVEMENT_COUNT; i++) {
        int got = (p->achievements >> i) & 1;
        const char *dash = strstr(ACHIEVEMENTS[i], " --");
        char title[48];
        snprintf(title, sizeof title, "%.*s", dash ? (int)(dash - ACHIEVEMENTS[i]) : 40, ACHIEVEMENTS[i]);
        say("  %s %-22s|07%s", got ? "|10\xFB|15" : "|08\xFA|08", title, i % 3 == 2 ? "\n" : "");
        have += got;
    }
    say("%s  |08%d of %d earned.|07", i % 3 ? "\n" : "", have, ACHIEVEMENT_COUNT);
    pausekey();
}
