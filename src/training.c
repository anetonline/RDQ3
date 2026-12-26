/* RDQ3 -- the Training Hall.  You rise a level by beating your master,
 * once you've earned enough experience; one try a day.  Masters don't
 * kill: lose and you're helped off the sand with 1 hit point. */
#include "../include/rdq3.h"
#include "art_ids.h"
#include "snd.h"

static void promote(Player *p)
{
    uint32_t hp, st, df, need = exp_needed(p->level);
    p->exp = p->exp >= need ? p->exp - need : 0;
    p->level++;
    level_gains(p->level, &hp, &st, &df);
    if (p->cls == CLS_WARRIOR) hp += hp / 10;
    p->max_hp += hp;
    p->str += st;
    p->def += df;
    p->agi += p->cls == CLS_ROGUE ? 3 : 1;
    p->hp = p->max_hp;
    p->skill_left++;
    p->masters_beaten++;
    snd_jingle(1);
    say("\n|14*** You are now level %u, %s! ***|07\n", p->level, rank_title(p));
    say("|07Hit points |15+%u|07   Strength |15+%u|07   Defense |15+%u|07\n", hp, st, df);
    news("%s|07 defeated their master and rose to |15level %u|07.", p->name, p->level);
}

void training_hall(void)
{
    place_intro("train", "The Training Hall");
    for (;;) {
        Player *p = &g_me;
        const Monster *m = master_for(p->level);
        char k;
        snd_music(MUS_TOWN);
        cls();
        status_bar();
        header("Training Hall");
        if (!m) {
            say("\n  |07The masters bow as you enter. |15There is nothing left for them to teach you.|07\n");
            say("  |07Only one test remains: the |12Red Dragon|07, in its lair beyond the mountains.\n");
            pausekey();
            return;
        }
        say("\n  |07Your master is |15%s|07.\n", m->name);
        if (p->exp >= exp_needed(p->level))
            say("  |10\"You are ready. Show me what you have learned.\"|07\n\n");
        else
            say("  |07\"Come back when you have |15%s|07 more experience.\"\n\n", fmtnum(exp_needed(p->level) - p->exp));
        opt('F', p->master_tried ? "Fight your master |08(tomorrow)|07" : "Fight your master");
        opt('R', "Return to town");
        say("\n |15Your choice|08:|07 ");
        k = getkey("FR");
        say("%c\n", k);
        if (k == 'R') return;
        if (!require_alive_turn(0)) return;
        if (p->master_tried) { say("\n|07\"Once a day is enough. Rest, and return tomorrow.\"\n"); pausekey(); continue; }
        if (p->exp < exp_needed(p->level)) { say("\n|07\"Not yet. Go -- the forest has more to teach you.\"\n"); pausekey(); continue; }
        p->master_tried = 1;
        {
            Foe f;
            int r;
            foe_from_monster(&f, m, 1.0);
            f.no_flee = 0;
            f.place = PLACE_HALL;                     /* no f.how: masters don't kill */
            r = fight(&f);
            if (r == FIGHT_WON) {
                promote(p);
                check_achievements(p);
            } else if (r == FIGHT_DIED) {
                p->hp = 1;
                say("\n|12You hit the sand hard. %s helps you up: \"Again tomorrow.\"|07\n", m->name);
            } else {
                say("\n|07%s shakes their head. \"Running? Come back tomorrow.\"\n", m->name);
            }
        }
        db_save(p);
        pausekey();
    }
}
