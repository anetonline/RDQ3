/* RDQ3 -- the sysop's Admin Center.  Admin access comes from the BBS:
 * the caller's BBS user name listed as admin_name= in cfg/rdq3.cfg, or a
 * security level at or above admin_min_security=.  It never depends on a
 * character name, which any player can choose. */
#include "../include/rdq3.h"

typedef struct { char action; uint32_t value; int done; } AdminEdit;

/* applied to the hero's current record under the database lock -- never a
 * stale copy -- and only while they're away */
static void admin_apply(Player *t, void *ctx)
{
    AdminEdit *e = ctx;
    if (db_is_online(t)) return;
    switch (e->action) {
    case 'R': t->flags &= ~PF_DEAD; t->hp = t->max_hp; break;
    case 'F': t->fights_left = e->value; break;
    case 'G': t->gold = e->value; break;
    case 'D': t->flags |= PF_DELETED; t->user[0] = 0; break;
    }
    e->done = 1;
}

static void edit_player(void)
{
    char name[NAME_LEN];
    Player t;
    char k;
    ask_text("  |07Which hero? ", name, sizeof name);
    if (!name[0]) return;
    if (!db_find(name, &t)) { say("|12No such hero.|07\n"); pausekey(); return; }
    for (;;) {
        AdminEdit e;
        int self;
        if (!db_find(t.name, &t)) return;
        self = !strcmp(t.name, g_me.name);
        cls();
        header("Edit Hero");
        say("  %s|07  user |15%s|07  level |15%u|07  gold |14%s|07  bank |14%s|07  %s%s\n\n", t.name, t.user, t.level, fmtnum(t.gold), fmtnum(t.bank),
            (t.flags & PF_DEAD) ? "|12dead " : "", db_is_online(&t) && !self ? "|10playing now" : "");
        opt('R', "Raise from the dead");
        opt('F', "Refill today's fights");
        opt('G', "Set gold on hand");
        if (!self) opt('D', "Delete this hero");
        opt('Q', "Done");
        say("\n |15Choice:|07 ");
        k = getkey(self ? "RFGQ" : "RFGDQ");
        say("%c\n", k);
        if (k == 'Q') return;
        memset(&e, 0, sizeof e);
        e.action = k;
        if (k == 'F') e.value = (uint32_t)cfg_int("daily_turns", 20);
        if (k == 'G') { long v = ask_num("  |07Gold: ", 0, 2000000000L); if (v < 0) continue; e.value = (uint32_t)v; }
        if (k == 'D' && !yesno("|12Delete this hero for good?|07")) continue;
        if (self) {                                  /* your own hero: this session owns it */
            uint32_t until = g_me.online_until;
            g_me.online_until = 0;
            admin_apply(&g_me, &e);
            g_me.online_until = until;
            db_save(&g_me);
            continue;
        }
        if (!db_update(t.name, admin_apply, &e) || !e.done) {
            say("|12%s|12 is playing right now; try again when they've left.|07\n", t.name);
            pausekey();
            continue;
        }
        if (k == 'D') { news("%s|07 has left the realm for good.", t.name); say("|07Deleted.\n"); pausekey(); return; }
    }
}

static void reset_game(void)
{
    say("\n|12This deletes every hero, guild, letter and the news, and clears the winner.\n"
        "|07(The Hall of Fame is kept.)\n");
    if (!yesno("|12Start a brand new game?|07")) return;
    if (!yesno("|12Really? This can't be undone.|07")) return;
    if (!db_lock()) return;
    remove(DATA_DIR "/players.dat");
    remove(DATA_DIR "/guilds.txt");
    remove(DATA_DIR "/news.txt");
    remove(DATA_DIR "/world.dat");
    mail_clear_all();
    db_unlock();
    game_reset_won();
    db_init();
    news("|14A new age begins.|07 The sysop has started a new game.");
    say("|10A new game has begun. Your own hero is gone too -- log in again to create one.|07\n");
    pausekey();
    g_have_me = 0;
}

void admin_center(void)
{
    if (!g_door.is_admin) return;
    for (;;) {
        char k;
        char winner[64];
        cls();
        header("Admin Center");
        say("  |07Game: %s|07\n", game_won(winner, sizeof winner) ? "|12won and locked" : "|10running");
        if (game_won(winner, sizeof winner)) say("  |07Winner: %s|07\n", winner);
        say("  |07Score hub: %s|07\n\n", hub_enabled() ? "|10enrolled" : "|08not set up (rdq3 -hub enroll \"BBS Name\")");
        opt('E', "Edit a hero");
        if (game_won(winner, sizeof winner)) opt('U', "Unlock the game (keep every hero)");
        opt('N', "Start a new game (wipes everything)");
        if (hub_enabled()) opt('S', "Sync with the score hub now");
        opt('Q', "Back");
        say("\n |15Choice:|07 ");
        k = getkey("EUNSQ");
        say("%c\n", k);
        switch (k) {
        case 'Q': return;
        case 'E': edit_player(); break;
        case 'U': game_reset_won(); news("The sysop has reopened the realm."); break;
        case 'N': reset_game(); if (!g_have_me) return; break;
        case 'S': hub_report(&g_me); hub_spawn_sync(); say("|07A sync is running in the background.\n"); pausekey(); break;
        }
    }
}
