/* RDQ3 -- attacking other players.  Three attacks a day.  You can only
 * attack heroes who are not in the realm right now, are alive, and aren't
 * asleep at the Inn (unless you bribed the barkeep), and not anyone more
 * than three levels below you.  The loser dies; the winner takes half the
 * gold the loser was carrying. */
#include "../include/rdq3.h"

typedef struct { uint32_t gold_taken; char by[NAME_LEN]; int won; uint32_t gold_gain; int void_fight; } PvpResult;

/* runs under the database lock on the victim's current record */
static void apply_victim(Player *t, void *ctx)
{
    PvpResult *r = ctx;
    if (db_is_online(t)) { r->void_fight = 1; return; }   /* they walked in mid-fight: their session owns the record now */
    t->flags &= ~PF_RESTING;
    if (r->won) {                                       /* the attacker won: the victim dies */
        r->gold_taken = t->gold / 2;
        t->gold -= r->gold_taken;
        t->flags |= PF_DEAD;
        t->death_day = today();
        t->deaths++;
        t->pvp_losses++;
    } else {
        t->pvp_wins++;
        t->gold = t->gold + r->gold_gain < t->gold ? 4000000000u : t->gold + r->gold_gain;
    }
}

void pvp_attack(Player *snap, int break_in)
{
    Player *p = &g_me, t;
    Foe f;
    int r;
    PvpResult res;
    if (!db_find(snap->name, &t) || (t.flags & PF_DEAD) || db_is_online(&t) || (!break_in && (t.flags & PF_RESTING))) {
        say("|07%s|07 is no longer there to attack.\n", snap->name);
        pausekey();
        return;
    }
    if (t.level + 3 < p->level) {
        say("|07%s|07 is far beneath you. There's no glory in it.\n", t.name);
        pausekey();
        return;
    }
    p->pvp_left--;
    db_save(p);
    if (break_in) say("\n|07You ease the door open. %s|07 wakes with a start and grabs a weapon!\n", t.name);
    else say("\n|07You track down %s|07 on the road outside town.\n", t.name);
    foe_from_player(&f, &t);
    r = fight(&f);
    memset(&res, 0, sizeof res);
    snprintf(res.by, sizeof res.by, "%.31s", p->name);
    if (r == FIGHT_WON) {
        uint32_t e = exp_needed(t.level ? t.level : 1) / 8 + 40 * t.level * t.level;
        res.won = 1;
        if (!db_update(t.name, apply_victim, &res) || res.void_fight) {
            say("|07Before you can strike the final blow, %s|07 is pulled away by the town watch. The fight is called off.\n", t.name);
            db_save(p);
            pausekey();
            return;
        }
        say("|14You have slain %s|14! You take |15%s|14 gold and gain |15%s|14 experience.|07\n", t.name, fmtnum(res.gold_taken), fmtnum(e));
        p->gold = p->gold + res.gold_taken < p->gold ? 4000000000u : p->gold + res.gold_taken;
        gain_exp(p, e);
        p->pvp_wins++;
        quest_progress(Q_PVP, 1);
        mail_send(t.name, p->name, "%s %s and killed you, taking %s gold. Revenge is a dish best served cold.",
                  p->name, break_in ? "bribed the barkeep, broke into your room at the Inn" : "ambushed you on the road", fmtnum(res.gold_taken));
        news("%s|07 %s %s|07 and killed them!", p->name, break_in ? "broke into the room of" : "ambushed", t.name);
        check_achievements(p);
    } else if (r == FIGHT_FLED) {
        say("|07You live to fight another day. %s|07 will hear of this.\n", t.name);
        mail_send(t.name, p->name, "%s attacked you, then turned tail and ran.", p->name);
        res.won = 0;
        res.gold_gain = 0;
        db_update(t.name, apply_victim, &res);       /* wakes them; counts as their win */
    } else {
        char how[96];
        res.won = 0;
        res.gold_gain = p->gold / 2;
        if (db_update(t.name, apply_victim, &res) && !res.void_fight) {
            p->gold -= res.gold_gain;
            mail_send(t.name, p->name, "%s attacked you and died for it. You took %s gold from the body.", p->name, fmtnum(res.gold_gain));
        }
        snprintf(how, sizeof how, "was killed attacking %s", t.name);
        kill_player(p, how);
        return;
    }
    db_save(p);
    pausekey();
}

void pvp_menu(void)
{
    place_intro("pvp");
    for (;;) {
        Player *all = NULL, *p = &g_me;
        int n = db_load_all(&all), i, c = 0, idx[200];
        long pick;
        cls();
        status_bar();
        header("Attack a Player");
        say("  |07Attacks left today: |15%u|07.  The loser dies; the winner takes half the gold\n"
            "  |07the loser was carrying. Heroes asleep at the Inn can't be reached from here.\n\n", p->pvp_left);
        for (i = 0; i < n && c < 200; i++) {
            Player *t = &all[i];
            const char *why = NULL;
            if (!strcmp(t->name, p->name)) continue;
            if (t->flags & PF_DEAD) why = "dead";
            else if (db_is_online(t)) why = "in the realm now";
            else if (t->flags & PF_RESTING) why = "asleep at the Inn";
            else if (t->level + 3 < p->level) why = "beneath you";
            if (c < 18) {
                say("  %s%2d|08) |07", why ? "|08" : "|14", c + 1);
                name_padded(t->name, 26);
                say(" |08lvl |15%2u |11%-8s|07 %s\n", t->level, CLASS_NAME[t->cls % CLS_COUNT], why ? why : "");
            }
            idx[c++] = why ? -1 : i;
        }
        if (!c) { say("  |08No other heroes walk the realm yet.|07\n"); pausekey(); free(all); return; }
        if (!require_alive_turn(0)) { free(all); return; }
        if (!p->pvp_left) { say("\n  |07You've shed enough heroes' blood for one day.\n"); pausekey(); free(all); return; }
        pick = ask_num("\n  |15Attack who? |08(ENTER to go back)|07 ", 1, c);
        if (pick < 1) { free(all); return; }
        if (idx[pick - 1] < 0) { say("|07You can't attack them right now.\n"); pausekey(); free(all); continue; }
        pvp_attack(&all[idx[pick - 1]], 0);
        free(all);
        if (p->flags & PF_DEAD) return;
    }
}
