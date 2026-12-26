/* RDQ3 -- Red Dragon Quest III.  Start-up, the exit hook and score
 * reporting to the A-Net Score Hub. */
#include "../include/rdq3.h"
#include "OpenDoor.h"
#include "snd.h"
#include <signal.h>
#ifdef _WIN32
#include <process.h>
#define getpid _getpid
#else
#include <unistd.h>
#endif

Player g_me;
int    g_have_me = 0;
static int g_session_live = 0;

/* Hero points: lifetime experience, plus 500,000 for each Red Dragon.
 * Best day: experience earned today.  Only changed values are queued. */
void hub_report(Player *p)
{
    char name[NAME_LEN + 1];
    uint64_t story = (uint64_t)p->exp_total + 500000ull * p->dragon_kills;
    uint32_t day = p->exp_today_day == today() ? p->exp_today : 0;
    if (!hub_enabled()) return;
    if (story > 100000000ull) story = 100000000ull;
    strip_pipes(p->name, name, sizeof name);
    if (story && story != p->hub_story_sent) { hub_queue(name, (long)story, HUB_CAREER); p->hub_story_sent = (uint32_t)story; }
    if (day && day > p->hub_daily_sent) { hub_queue(name, (long)day, HUB_BESTDAY); p->hub_daily_sent = day; }
}

/* runs on every exit: normal quit, hang-up, inactivity timeout */
static void before_exit(void)
{
    if (g_session_live && g_have_me) {
        Player cur;
        fight_hangup();
        /* keep what's on disk if an admin deleted or reset us meanwhile */
        if (db_find(g_me.name, &cur)) {
            db_set_online(&g_me, 0);
            g_me.last_on = (uint32_t)time(NULL);
            hub_report(&g_me);
            db_save(&g_me);
        }
    }
    g_session_live = 0;
    ui_stop();
    hub_spawn_sync();
}

int main(int argc, char *argv[])
{
    {
        int rc = hub_cli(argc, argv);             /* -hub enroll|sync|test: sysop tools, no session */
        if (rc >= 0) return rc;
    }
#ifndef _WIN32
    /* a caller hanging up must read as lost carrier, not kill the door */
    signal(SIGPIPE, SIG_IGN);
#endif
    srand((unsigned)(time(NULL) ^ (getpid() << 8)));
    door32_init(&g_door, argc, argv);
    ui_init();
    od_control.od_before_exit = before_exit;
    if (!db_init()) {
        say("\n|12The realm's records (data/players.dat) can't be opened. Please tell your sysop.|07\n");
        pausekey();
        od_exit(1, FALSE);
    }
    hub_spawn_sync();
    world_event();                                /* today's world event, rolled once a day */

    ui_start();
    if (db_find_user(g_door.user_name, &g_me)) ui_settings();   /* a returning hero's choices, from the title on */
    snd_music(MUS_TITLE);
    cls();
    if (art_available("intro")) { show_art("intro"); anykey(); }   /* full screen: no prompt line */
    else {
        header("Red Dragon Quest III");
        say("\n          |07A door game of swords, sorcery and one very large dragon.\n"
            "                            |08version %s|07\n"
            "\n            |07Game by StingRay of A-Net Online. Title, town and armory\n"
            "            |07ANSI by cozmo of Lunatics Unleashed BBS.|07\n", RDQ3_VERSION_STR);
        pausekey();
    }

    if (!character_setup()) od_exit(0, FALSE);
    /* check and claim the hero in one step, so two nodes can't both get in */
    if (!db_lock()) { say("\n|12The realm's records are busy. Try again in a moment.|07\n"); pausekey(); g_have_me = 0; od_exit(0, FALSE); }
    db_find(g_me.name, &g_me);
    if (db_is_online(&g_me) && g_me.online_node != (uint32_t)g_door.node) {
        db_unlock();
        say("\n|12%s|12 is already in the realm on node %u.|07\n"
            "|07If that session was cut off, it will be released within twenty minutes.\n", g_me.name, g_me.online_node);
        pausekey();
        g_have_me = 0;
        od_exit(0, FALSE);
    }
    ui_settings();
    db_set_online(&g_me, 1);
    db_save(&g_me);
    db_unlock();
    g_session_live = 1;
    daily_reset(&g_me);
    g_me.flags &= ~PF_RESTING;
    db_save(&g_me);
    {
        int m = mail_count(g_me.name);
        if (m) {
            say("\n|14You have %d letter%s waiting.|07\n", m, m == 1 ? "" : "s");
            if (yesno("|07Read them now?")) mail_read(g_me.name);
        }
    }
    town_square();
    od_exit(0, FALSE);                            /* before_exit saves */
    return 0;
}
