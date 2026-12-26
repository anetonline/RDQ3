/* RDQ3 -- the Jousting Arena.  Three passes; each pass you pick where to
 * aim your lance and where to hold your shield (high, middle, low).
 * A lance that meets a shield is turned aside; one that doesn't scores --
 * 2 points high, 1 point middle or low, and a low hit can unhorse.
 * Knights have habits: each favors one guard, and the champion never
 * holds the same guard three passes running. */
#include "../include/rdq3.h"
#include "snd.h"
#include "scene.h"

static const char *ZONE[3] = { "high", "middle", "low" };
static const char *KNIGHTS[] = {
    "Sir Hollis of the Ford", "Dame Brisa Redcloak", "Sir Ottar Grimshield", "The Black Rider of Wend",
    "Sir Calden the Bold", "Dame Iselda Swiftlance", "Sir Mordrake", "The Knight of Thorns",
};

static int pick_zone(const char *what)
{
    char k, t[96];
    snprintf(t, sizeof t, "%s|07%s: |08(|14H|08)igh (|14M|08)iddle (|14L|08)ow|07 ", scene_on() ? "" : "  ", what);
    if (scene_on()) scene_choices(t); else say("%s", t);
    k = getkey("HML");
    if (!scene_on()) say("%s\n", k == 'H' ? "high" : k == 'M' ? "middle" : "low");
    return k == 'H' ? 0 : k == 'M' ? 1 : 2;
}

/* returns 1 if you win */
static int run_joust(const char *knight, int habit, int champion, uint32_t power_edge)
{
    int you = 0, them = 0, pass, last_guard = -1, same = 0, pictures = scene_tilt(knight);
    for (pass = 1; pass <= 3; pass++) {
        int aim, guard, k_aim, k_guard, they_fall, you_fall;
        if (pictures) scene_hp((unsigned)you, 6, (unsigned)them, 6);
        say("\n|15Pass %d|07 -- you %d, %s %d\n", pass, you, knight, them);
        aim = pick_zone("Aim your lance");
        guard = pick_zone("Hold your shield");
        /* the knight's choices */
        k_guard = rand() % 100 < 50 ? habit : rand() % 3;
        if (champion) {
            if (k_guard == last_guard && same >= 1) k_guard = (k_guard + 1 + rand() % 2) % 3;
            same = k_guard == last_guard ? same + 1 : 0;
            last_guard = k_guard;
        }
        k_aim = rand() % 3;
        if (pictures) scene_choices("");
        say("|08You thunder down the lists...|07\n");
        /* who falls is settled before the lances meet, so the picture can show it */
        they_fall = aim != k_guard && aim == 2 && rand() % 100 < 12 + (int)power_edge;
        you_fall = !they_fall && k_aim != guard && k_aim == 2 && rand() % 100 < (champion ? 18 : 10);
        if (pictures) scene_tilt_pass(aim == k_guard ? -1 : aim, k_aim == guard ? -1 : k_aim, you_fall, they_fall);
        else {
            int g;
            for (g = 0; g < 5; g++) { snd_sfx(SFX_HOOF); sleep_ms(230); }
            snd_sfx(aim != k_guard || k_aim != guard ? SFX_LANCE : SFX_BLOCK);
            if (they_fall) snd_sfx(SFX_CHEER);
        }
        if (aim == k_guard) say("|07Your lance glances off %s's shield (%s).\n", knight, ZONE[k_guard]);
        else {
            you += aim == 0 ? 2 : 1;
            say("|10Your lance strikes %s %s!|07\n", knight, aim == 0 ? "full on the helm" : aim == 1 ? "square in the chest" : "low on the hip");
            if (they_fall) { say("|14%s is thrown from the saddle! The crowd goes wild!|07\n", knight); return 1; }
        }
        if (k_aim == guard) say("|07You catch %s's lance on your shield (%s).\n", knight, ZONE[guard]);
        else {
            them += k_aim == 0 ? 2 : 1;
            say("|12%s's lance strikes you %s!|07\n", knight, ZONE[k_aim]);
            if (you_fall) { say("|12You're knocked flat on your back in the dirt.|07\n"); return 0; }
        }
    }
    if (pictures) scene_hp((unsigned)you, 6, (unsigned)them, 6);
    say("\n|07Final score: you |15%d|07, %s |15%d|07.\n", you, knight, them);
    return you > them;
}

void joust(void)
{
    place_intro("joust", "The Jousting Arena");
    for (;;) {
        Player *p = &g_me;
        char k;
        cls();
        status_bar();
        header("The Jousting Arena");
        if (world_event() == EV_STORM) {
            say("\n  |11Rain lashes the empty stands. The lists are a sea of mud -- no jousting today.|07\n");
            pausekey();
            return;
        }
        say("  |07Pennants snap in the wind. Squires lead warhorses along the rail.\n\n");
        say("  |07Jousts left today: |15%u|07    Joust wins: |15%u|07%s\n\n", p->jousts_left, p->joust_wins,
            (p->flags & PF_CHAMPION) ? "    |14Champion of the Lists|07" : "");
        opt('J', "Ride against a knight");
        opt('C', p->joust_wins >= 10 ? "Challenge the arena champion" : "Challenge the arena champion |08(after 10 wins)|07");
        opt('H', "How jousting works");
        opt('R', "Return to town");
        say("\n |15Your choice|08:|07 ");
        k = getkey("JCHR");
        say("%c\n", k);
        if (k == 'R') return;
        if (k == 'H') {
            say("\n|07Each joust is three passes. For each pass choose where to |15aim|07 your lance and\n"
                "where to hold your |15shield|07. If your lance meets their shield it's turned aside;\n"
                "otherwise you score: |152|07 for a high hit, |151|07 for middle or low -- and a low hit\n"
                "may unhorse them and win outright. Most points after three passes wins.\n"
                "Watch your opponent: every knight favors one guard.\n");
            pausekey();
            continue;
        }
        if (!require_alive_turn(0)) return;
        if (k == 'J') {
            const char *kn = KNIGHTS[rand() % 8];
            if (!p->jousts_left) { say("\n|07Your horse is spent. Come back tomorrow.\n"); pausekey(); continue; }
            p->jousts_left--;
            say("\n|07Your opponent: |15%s|07.\n", kn);
            if (run_joust(kn, rand() % 3, 0, p->level)) {
                uint32_t g = 60 * p->level * p->level * p->level + 100, e = 25 * p->level * p->level + 10;
                say("|14Victory! The marshal awards you |15%s|14 gold and |15%s|14 experience.|07\n", fmtnum(g), fmtnum(e));
                p->gold += g;
                gain_exp(p, e);
                p->joust_wins++;
                quest_progress(Q_JOUST, 1);
            } else say("|07The marshal raises the other banner. Better luck next pass.\n");
        } else {
            if (p->joust_wins < 10) { say("\n|07\"The champion rides against proven jousters only. Win ten, then come back.\"\n"); pausekey(); continue; }
            if (p->champ_tried) { say("\n|07The champion has already ridden against you today.\n"); pausekey(); continue; }
            p->champ_tried = 1;
            say("\n|07The trumpets sound. |14Lady Ysmay of the Silver Lance|07, undefeated champion, lowers her visor.\n");
            if (g_door.ansi) pausekey();
            if (run_joust("Lady Ysmay", rand() % 3, 1, p->level / 2)) {
                uint32_t g = 500 * p->level * p->level * p->level, e = 200 * p->level * p->level;
                say("\n|14YOU HAVE UNHORSED THE CHAMPION!|07\n|07The king himself presents |15%s|07 gold and |15%s|07 experience.\n", fmtnum(g), fmtnum(e));
                p->gold += g;
                gain_exp(p, e);
                if (!(p->flags & PF_CHAMPION)) news("%s|07 defeated Lady Ysmay and is now |14Champion of the Lists|07!", p->name);
                p->flags |= PF_CHAMPION;
                check_achievements(p);
            } else say("|07Lady Ysmay salutes you with her lance. \"Tomorrow, perhaps.\"\n");
        }
        db_save(p);
        pausekey();
    }
}
