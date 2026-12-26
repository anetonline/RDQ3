/* RDQ3 -- the Dark Forest: the daily grind.  Every look costs one forest
 * fight; about one look in eight turns up something other than a monster. */
#include "../include/rdq3.h"
#include "art_ids.h"
#include "snd.h"

static uint32_t gold_mult(uint32_t gold)
{
    uint64_t g = gold;
    if (world_event() == EV_GOLDRUSH) g = g * 3 / 2;
    if (g_me.cls == CLS_ROGUE) g = g * 6 / 5;                  /* Rogues pick pockets */
    g = g * (100 + guild_bonus_pct(&g_me)) / 100;
    return g > 4000000000u ? 4000000000u : (uint32_t)g;
}

static void add_gold(uint32_t g)
{
    g_me.gold = g_me.gold + g < g_me.gold ? 4000000000u : g_me.gold + g;
}

static void forest_event(void)
{
    Player *p = &g_me;
    int e = rand() % 10;
    switch (e) {
    case 0: {
        uint32_t g = gold_mult(30u * p->level * p->level + (uint32_t)(rand() % (int)(40 * p->level)));
        say("\n|14You trip over a rotted pack -- inside is a pouch of |15%s|14 gold!|07\n", fmtnum(g));
        add_gold(g);
        snd_sfx(SFX_GOLD);
        break;
    }
    case 1:
        say("\n|13Something glitters in a stream bed. You fish out a gem!|07\n");
        p->gems++;
        snd_sfx(SFX_GEM);
        quest_progress(Q_GEMS, 1);
        break;
    case 2:
        say("\n|10An old hermit beckons you to his fire, and tends your wounds. You feel whole.|07\n");
        p->hp = p->max_hp;
        snd_sfx(SFX_HEAL);
        break;
    case 3:
        say("\n|11You stumble into a fairy ring. Laughter, light -- and new strength for your %s.|07\n|15(+1 skill use today)|07\n",
            CLASS_SKILL[p->cls % CLS_COUNT]);
        p->skill_left++;
        snd_sfx(SFX_MAGIC);
        break;
    case 4: {
        uint32_t d = p->max_hp * 15 / 100 + 1;
        if (d >= p->hp) d = p->hp > 1 ? p->hp - 1 : 0;
        say("\n|12A snare trap snaps around your leg! You lose %u hit points tearing free.|07\n", d);
        p->hp -= d;
        snd_sfx(SFX_HURT);
        break;
    }
    case 5: {
        uint32_t g = p->gold / 10;
        if (g) { say("\n|12A pickpocket bumps into you on the trail. |15%s|12 gold is gone!|07\n|08(Gold in the bank is safe.)|07\n", fmtnum(g)); p->gold -= g; }
        else say("\n|08A pickpocket bumps into you, finds your purse empty, and slinks off laughing.|07\n");
        break;
    }
    case 6:
        if (rand() % 3 == 0) { say("\n|14You kneel at a moss-covered shrine. Power flows into your arms. |15(+1 Strength)|07\n"); p->str++; }
        else { say("\n|14You kneel at a moss-covered shrine. Your skin hardens like bark. |15(+1 Defense)|07\n"); p->def++; }
        break;
    case 7:
        if (p->potions < MAX_POTIONS) {
            say("\n|10You find an abandoned camp. In the ashes: a healing potion, still corked.|07\n");
            p->potions++;
        } else {
            uint32_t g = 20 * p->level * p->level;
            say("\n|10You find an abandoned camp. Someone left |15%s|10 gold under a stone.|07\n", fmtnum(g));
            add_gold(g);
        }
        break;
    case 8:
        say("\n|11Half-buried in the roots of an oak lies an iron key. Dungeon chests open to keys like this.|07\n");
        if (p->keys < MAX_KEYS) p->keys++;
        break;
    default: {
        uint32_t g = gold_mult(20u * p->level * p->level);
        say("\n|07A lost merchant begs you to guide him back to the road. You do, and he pays |15%s|07 gold.|07\n", fmtnum(g));
        add_gold(g);
        break;
    }
    }
    pausekey();
}

static void forest_fight(void)
{
    Player *p = &g_me;
    const Monster *m = forest_monster(p->level);
    Foe f;
    int ev = world_event(), r;
    foe_from_monster(&f, m, ev == EV_BLOODMOON ? 1.2 : 1.0);
    if (ev == EV_BLOODMOON) f.exp = f.exp * 3 / 2;
    f.gold = gold_mult(f.gold);
    f.place = ev == EV_BLOODMOON ? PLACE_BLOOD : PLACE_FOREST;
    snprintf(f.how, sizeof f.how, "was slain in the forest by %s%s", a_an(f.name), f.name);
    r = fight(&f);
    if (r == FIGHT_DIED) {
        kill_player(p, f.how);
        return;
    }
    if (r == FIGHT_WON) {
        say("|14You find |15%s|14 gold and gain |15%s|14 experience.|07\n", fmtnum(f.gold), fmtnum(f.exp));
        add_gold(f.gold);
        gain_exp(p, f.exp);
        p->kills++;
        quest_progress(Q_FOREST, 1);
        if (rand() % 100 < 6) { say("|13Among the remains you find a gem!|07\n"); p->gems++; quest_progress(Q_GEMS, 1); }
    }
    db_save(p);
    pausekey();
}

void forest(void)
{
    place_intro("hunt", "The Dark Forest");
    for (;;) {
        char k;
        snd_music(MUS_FOREST);
        cls();
        status_bar();
        header("The Dark Forest");
        say("  |07Twisted trees close in overhead. Something moves in the undergrowth.\n\n");
        opt('L', "Look for something to kill");
        if (g_me.potions) opt('P', "Drink a healing potion");
        if (g_me.elixirs) opt('E', "Drink an elixir");
        opt('R', "Return to town");
        say("\n |15Your choice|08:|07 ");
        k = getkey("LPER");
        say("%c\n", k);
        if (k == 'R') return;
        if (k == 'P' && g_me.potions) {
            uint32_t h = g_me.max_hp * 2 / 5, was = g_me.hp;
            if (was >= g_me.max_hp) { say("|07You aren't hurt. Better save it.\n"); pausekey(); continue; }
            g_me.potions--;
            g_me.hp = g_me.hp + h > g_me.max_hp ? g_me.max_hp : g_me.hp + h;
            snd_sfx(SFX_HEAL);
            say("|10You drink a potion. (+%u)|07\n", g_me.hp - was);
            db_save(&g_me);
            pausekey();
            continue;
        }
        if (k == 'E' && g_me.elixirs) {
            if (g_me.hp >= g_me.max_hp) { say("|07You aren't hurt. Better save it.\n"); pausekey(); continue; }
            g_me.elixirs--;
            g_me.hp = g_me.max_hp;
            snd_sfx(SFX_HEAL);
            say("|10You drink an elixir and are fully healed.|07\n");
            db_save(&g_me);
            pausekey();
            continue;
        }
        if (k != 'L') continue;
        if (!require_alive_turn(1)) return;
        if (g_me.hp < g_me.max_hp / 5 && !yesno("|12You're badly wounded. Go looking for trouble anyway?|07")) continue;
        g_me.fights_left--;
        if (rand() % 8 == 0) forest_event();
        else forest_fight();
        db_save(&g_me);
        if (g_me.flags & PF_DEAD) return;
    }
}
