/* RDQ3 -- death and the Cemetery.  Dying costs half the gold you carry and
 * a tenth of your experience toward the next level.  The dead can pay the
 * gravedigger (three times a day), pray once for a free return, or wait:
 * every dead hero rises at dawn. */
#include "../include/rdq3.h"
#include "snd.h"

uint32_t mark_dead(Player *p, const char *how)
{
    uint32_t lost = p->gold / 2;
    p->gold -= lost;
    p->exp -= p->exp / 10;
    p->hp = 0;
    p->flags |= PF_DEAD;
    p->flags &= ~PF_PRAYED;
    p->death_day = today();
    p->deaths++;
    p->floor = 0;
    p->companion = 0;
    db_save(p);
    news("%s|07 %s.", p->name, how);
    return lost;
}

void kill_player(Player *p, const char *how)
{
    uint32_t lost = mark_dead(p, how);
    say("\n|12*** You have died. ***|07\n");
    if (lost) say("|07Scavengers pick |15%s|07 gold from your corpse before the gravediggers arrive.\n", fmtnum(lost));
    pausekey();
}

static uint32_t revive_cost(const Player *p)
{
    return 150 * p->level * p->level * p->level + 100;
}

static void revive(Player *p, uint32_t hp_pct)
{
    p->flags &= ~PF_DEAD;
    p->hp = p->max_hp * hp_pct / 100;
    snd_sfx(SFX_HEAL);
    if (!p->hp) p->hp = 1;
    db_save(p);
}

int cemetery(void)
{
    if (g_me.flags & PF_DEAD) { snd_music(MUS_DUNGEON); snd_sfx(SFX_TOLL); place_page("cemetery", "The Cemetery"); }
    for (;;) {
        Player *p = &g_me;
        uint32_t cost = revive_cost(p);
        char k, t[96];
        if (!(p->flags & PF_DEAD)) return 1;
        snd_music(MUS_DUNGEON);
        cls();
        header("The Cemetery");
        say("\n  |07You drift among the headstones, a pale shade. The living can't see you.\n\n");
        snprintf(t, sizeof t, "Pay the gravedigger to dig you out |08(%s gold, %u left today)|07", fmtnum(cost), p->revives_today < 3 ? 3 - p->revives_today : 0);
        opt('P', t);
        opt('Y', (p->flags & PF_PRAYED) ? "Pray to the gods |08(they've heard you already)|07" : "Pray to the gods for mercy |08(a 1 in 4 chance)|07");
        opt('W', "Wait for dawn |08(rise tomorrow, at full health)|07");
        say("\n |15Your choice|08:|07 ");
        k = getkey("PYW");
        say("%c\n", k);
        if (k == 'W') {
            say("\n|07You settle into your grave to wait for the sun.\n");
            pausekey();
            return 0;
        }
        if (k == 'Y') {
            if (p->flags & PF_PRAYED) { say("|07The gods are silent.\n"); pausekey(); continue; }
            p->flags |= PF_PRAYED;
            if (rand() % 4 == 0) {
                say("|14A shaft of light pierces the clouds. You gasp -- and breathe again!|07\n");
                revive(p, 25);
                news("%s|07 was returned to life by the gods' mercy.", p->name);
            } else {
                say("|07The wind sighs through the yews. Nothing more.\n");
                db_save(p);
            }
            pausekey();
            continue;
        }
        if (p->revives_today >= 3) { say("|07The gravedigger has gone home. \"Three's my limit, friend.\"\n"); pausekey(); continue; }
        if ((uint64_t)p->gold + p->bank < cost) { say("|12You can't pay the gravedigger, even from the bank.|07\n"); pausekey(); continue; }
        if (p->gold >= cost) p->gold -= cost;
        else { p->bank -= cost - p->gold; p->gold = 0; }
        p->revives_today++;
        say("|10The gravedigger hauls you, spluttering, out of the earth.|07\n");
        revive(p, 50);
        pausekey();
    }
}
