/* RDQ3 -- the Dragon Lair.  Wild dragons from level 8; the Red Dragon at
 * level 12.  The Red Dragon is meant to need preparation: a full belt of
 * potions and elixirs, a companion, and ideally a day it sleeps. */
#include "../include/rdq3.h"
#include "art_ids.h"
#include "snd.h"

static void wild_dragon(void)
{
    Player *p = &g_me;
    static const char *NAMES[] = { "a Green Dragon", "a Bronze Dragon", "a Blue Dragon", "a Black Dragon", "a Silver Dragon" };
    Monster m;
    const Monster *base = forest_monster(p->level < MAX_LEVEL ? p->level + 1 : MAX_LEVEL);
    Foe f;
    int r;
    if (p->level < 8) { say("\n|07The older hunters laugh. \"Come back when you're level 8, whelp.\"\n"); pausekey(); return; }
    if (!require_alive_turn(2)) return;
    p->fights_left -= 2;
    m = *base;
    m.name = NAMES[rand() % 5];
    m.hp = base->hp * 3 / 2;
    m.atk = base->atk * 115 / 100;
    m.gold = base->gold * 5;
    m.exp = base->exp * 4;
    m.verb = "rakes its claws across";
    m.style = HIT_CLAW;
    foe_from_monster(&f, &m, 1.0);
    f.place = PLACE_ROAD;
    snprintf(f.how, sizeof f.how, "was devoured by %s", f.name);
    say("\n|12Wings like storm clouds unfold above you -- %s dives!|07\n", m.name);
    r = fight(&f);
    if (r == FIGHT_DIED) { kill_player(p, f.how); return; }
    if (r == FIGHT_WON) {
        say("|14You take |15%s|14 gold from its hoard and gain |15%s|14 experience.|07\n", fmtnum(f.gold), fmtnum(f.exp));
        p->gold = p->gold + f.gold < p->gold ? 4000000000u : p->gold + f.gold;
        gain_exp(p, f.exp);
        p->wild_dragons++;
        p->kills++;
        quest_progress(Q_FOREST, 1);
        if (rand() % 2) { say("|13Dragon scales and two gems glitter in the hoard!|07\n"); p->gems += 2; quest_progress(Q_GEMS, 2); }
        news("%s|07 slew %s in the mountains!", p->name, m.name);
        check_achievements(p);
    }
    db_save(p);
    pausekey();
}

static void win_game(Player *p)
{
    p->dragon_kills++;
    snd_music(MUS_TITLE);
    check_achievements(p);
    hof_add(p);
    news("|14%s|14 HAS SLAIN THE RED DRAGON!|07 The realm rejoices!", p->name);
    hub_report(p);
    snd_sfx(SFX_CHEER);
    place_page("victory", "The Red Dragon is dead");
    cls();
    say("\n\n|14   The Red Dragon crashes to the earth, and does not rise.|07\n\n");
    say("   |07Silence -- then, far below, the bells of every town begin to ring.\n");
    say("   |07Your name will be sung for a hundred years.\n\n");
    say("   |15You have won Red Dragon Quest III.|07\n");
    if (!strcasecmp(cfg_str("win_mode", "lock"), "reborn")) {
        uint32_t kills = p->dragon_kills, ach = p->achievements, gems = p->gems, etot = p->exp_total;
        Player fresh = *p;
        say("\n   |07Legends never truly end. You wake in a peasant's cot, with only a scar\n"
            "   |07and a feeling of destiny... |15(your hero starts again, a little stronger)|07\n");
        fresh.quest_day = 0;                          /* new quests, for a level 1 hero */
        fresh.level = 1; fresh.exp = 0; fresh.gold = 500; fresh.bank = 0;
        fresh.max_hp = 24 + 10 * kills; fresh.hp = fresh.max_hp;
        fresh.str = 10 + 2 * kills; fresh.def = 2 + kills; fresh.agi = 10;
        fresh.weapon = fresh.armor = 0; fresh.floor = fresh.deepest = 0; fresh.bosses = 0;
        fresh.dragon_kills = kills; fresh.achievements = ach; fresh.gems = gems; fresh.exp_total = etot;
        *p = fresh;
    } else {
        game_set_won(p);
        say("\n   |07The game is over for everyone until your sysop starts a new one.\n");
    }
    db_save(p);
    pausekey();
}

static void red_dragon(void)
{
    Player *p = &g_me;
    Foe f;
    Monster m;
    int r;
    if (p->level < MAX_LEVEL) {
        say("\n|07You climb until the air turns hot and sulfurous, and hear breathing like a\n"
            "|07forge bellows. Your legs refuse to go on. |15(Reach level %d first.)|07\n", MAX_LEVEL);
        pausekey();
        return;
    }
    if (p->dragon_tried) { say("\n|07The cave mouth is sealed by a fall of rock. Tomorrow you can dig through.\n"); pausekey(); return; }
    if (!require_alive_turn(3)) return;
    say("\n|12The Red Dragon has no pity and allows no retreat. Enter the lair?|07\n");
    if (!yesno("|15Are you ready?|07")) return;
    p->fights_left -= 3;
    p->dragon_tried = 1;
    m.name = "The Red Dragon";
    m.hp = 7000;
    m.atk = 300;
    m.gold = 0;
    m.exp = 0;
    m.verb = "rakes claws like scythes across";
    m.style = HIT_CLAW;
    foe_from_monster(&f, &m, world_event() == EV_DRAGONSLEEP ? 0.75 : 1.0);
    f.no_flee = 1;
    f.place = PLACE_LAIR;
    snprintf(f.how, sizeof f.how, "was burned to ash by the Red Dragon");
    f.breath_pct = world_event() == EV_DRAGONSLEEP ? 21 : 28;
    say("\n|12The cavern floor is a sea of gold. Upon it, coiled like a\nmountain, lies the Red Dragon.\n"
        "One eye opens. It is the size of a shield, and it is laughing.|07\n");
    if (world_event() == EV_DRAGONSLEEP) say("|10It is groggy from its long sleep.|07\n");
    pausekey();
    db_save(p);
    r = fight(&f);
    if (r == FIGHT_WON) { win_game(p); return; }
    if (r == FIGHT_DIED) kill_player(p, f.how);
}

void dragon_lair(void)
{
    place_intro("dragons", "The Dragon Lair");
    for (;;) {
        Player *p = &g_me;
        char k;
        snd_music(MUS_DRAGON);
        cls();
        status_bar();
        header("The Dragon Lair");
        say("  |07The mountain trail ends at a scorched plateau littered with old bones and\n"
            "  older armor. Far above, smoke curls from a cave the size of a cathedral.\n\n");
        opt('S', "Scout the mountain");
        opt('W', p->level >= 8 ? "Hunt a wild dragon |08(2 fights)|07" : "Hunt a wild dragon |08(level 8)|07");
        opt('C', p->level >= MAX_LEVEL ? "|12Challenge the Red Dragon|07 |08(3 fights)|07" : "Challenge the Red Dragon |08(level 12)|07");
        opt('H', "The Hall of Fame");
        opt('R', "Return to town");
        say("\n |15Your choice|08:|07 ");
        k = getkey("SWCHR");
        say("%c\n", k);
        switch (k) {
        case 'R': return;
        case 'H': hof_show(); break;
        case 'W': wild_dragon(); break;
        case 'C': red_dragon(); break;
        case 'S':
            say("\n|07An old dragon-hunter, missing an arm, squints at you.\n");
            if (p->level < 8) say("|07\"Wild dragons nest on the lower peaks. They'd swallow you whole. Come back at level 8.\"\n");
            else if (p->level < MAX_LEVEL) say("|07\"You'll do against the wild ones. The Red? Not till you've mastered all twelve levels.\"\n");
            else say("|07\"You've got the look. Bring every potion and elixir you can carry. Hire help.\n"
                     "And watch the news -- some days the beast sleeps, and fights at three-quarters strength.\"\n");
            pausekey();
            break;
        }
        if (p->flags & PF_DEAD) return;
    }
}
