/* RDQ3 -- the Dungeon Depths.  Twenty floors, tougher than the forest and
 * better paid.  Going down a floor means beating what guards the stairs;
 * every fifth floor is held by a named boss, and each boss carries a relic
 * that makes you permanently stronger.  Locked chests need iron keys. */
#include "../include/rdq3.h"
#include "art_ids.h"
#include "snd.h"

static void give(Player *p, uint64_t g)
{
    uint64_t room = 4000000000u - p->gold;
    p->gold += (uint32_t)(g < room ? g : room);
}

static void apply_relic(Player *p, int boss)
{
    p->bosses |= 1u << boss;
    switch (boss) {
    case 0: p->str += 10; break;
    case 1: p->max_hp += 60; p->hp += 60; break;
    case 2: p->def += 15; break;
    case 3: p->skill_left++; break;                /* and +1 every day: daily_reset */
    }
    say("|13You claim the %s!|07\n", boss_relic(boss));
}

static int dungeon_fight(const Monster *m, uint32_t floor, int boss)
{
    Player *p = &g_me;
    Foe f;
    int r;
    foe_from_monster(&f, m, 1.0);
    f.gold = f.gold * (100 + guild_bonus_pct(p)) / 100;
    if (world_event() == EV_GOLDRUSH) f.gold = f.gold * 3 / 2;
    f.no_flee = boss;
    f.place = floor <= 5 ? PLACE_CRYPT : floor <= 10 ? PLACE_CAVERN : floor <= 15 ? PLACE_ABYSS : PLACE_PIT;
    snprintf(f.how, sizeof f.how, "fell on floor %u of the dungeon to %s%s", floor, boss ? "" : a_an(f.name), f.name);
    r = fight(&f);
    if (r == FIGHT_DIED) {
        kill_player(p, f.how);
        return r;
    }
    if (r == FIGHT_WON) {
        say("|14You take |15%s|14 gold and |15%s|14 experience.|07\n", fmtnum(f.gold), fmtnum(f.exp));
        give(p, f.gold);
        gain_exp(p, f.exp);
        p->kills++;
        quest_progress(Q_FOREST, 1);
    }
    return r;
}

static void descend(void)
{
    Player *p = &g_me;
    uint32_t next = p->floor + 1;
    const Monster *boss = dungeon_boss(next);
    int bi = (int)next / 5 - 1, r;
    if (next > MAX_FLOOR) { say("\n|07The stairs end here, at the bottom of the world.\n"); pausekey(); return; }
    if (!require_alive_turn(1)) return;
    p->fights_left--;
    if (boss && !(p->bosses & (1u << bi))) {
        char t[80];
        snd_sfx(SFX_STONE);
        snprintf(t, sizeof t, "%s bars the stairway down!", boss->name);
        if (!place_page("boss", t)) { say("\n|15%s|12 bars the stairway down!|07\n", boss->name); pausekey(); }
        r = dungeon_fight(boss, next, 1);
        if (r == FIGHT_WON) {
            apply_relic(p, bi);
            news("%s|07 slew |15%s|07 on floor %u of the dungeon!", p->name, boss->name, next);
        }
    } else {
        say("\n|07Something waits on the stairs to floor %u...\n", next);
        r = dungeon_fight(dungeon_monster(next), next, 0);
    }
    if (r == FIGHT_WON) {
        p->floor = next;
        if (next > p->deepest) { p->deepest = next; quest_progress(Q_DUNGEON, 0); }
        say("|10You descend to floor %u.|07\n", next);
        check_achievements(p);
    }
    db_save(p);
    if (!(p->flags & PF_DEAD)) pausekey();
}

static void search(void)
{
    Player *p = &g_me;
    int e = rand() % 100;
    if (!p->floor) { say("\n|07You're standing at the dungeon gate. Go down first.\n"); pausekey(); return; }
    if (!require_alive_turn(1)) return;
    p->fights_left--;
    if (e < 60) {
        say("\n|07You prowl the corridors of floor %u...\n", p->floor);
        dungeon_fight(dungeon_monster(p->floor), p->floor, 0);
    } else if (e < 85) {
        say("\n|14You find an iron-bound chest.|07\n");
        if (!p->keys) say("|07It's locked, and you have no key. Iron keys are sold at the apothecary.\n");
        else if (yesno("|07Use one of your keys on it?")) {
            uint64_t g = (uint64_t)p->floor * p->floor * 400 + (uint64_t)p->level * p->level * 300;
            p->keys--;
            snd_sfx(SFX_DOOR);
            say("|14The lid creaks open: |15%s|14 gold!|07\n", fmtnum((uint32_t)g));
            give(p, g);
            if (rand() % 3 == 0) { say("|13...and a gem, wrapped in silk.|07\n"); p->gems++; quest_progress(Q_GEMS, 1); }
            if (rand() % 3 == 0 && p->elixirs < MAX_ELIXIRS) { say("|10...and an elixir.|07\n"); p->elixirs++; }
        }
    } else if (e < 93) {
        uint32_t n = 1 + (rand() % 3 == 0);
        say("\n|13A vein of raw gems glints in the wall. You pry out %u.|07\n", n);
        p->gems += n;
        snd_sfx(SFX_GEM);
        quest_progress(Q_GEMS, n);
    } else {
        uint32_t d = p->max_hp / 6 + 1;
        if (d >= p->hp) d = p->hp - 1;
        say("\n|12A pressure plate clicks -- darts hiss from the walls! (-%u)|07\n", d);
        p->hp -= d;
        snd_sfx(SFX_HURT);
    }
    db_save(p);
    if (!(p->flags & PF_DEAD)) pausekey();
}

void dungeon(void)
{
    place_intro("dungeon", "The Dungeon Depths");
    for (;;) {
        Player *p = &g_me;
        const Monster *b = dungeon_boss(p->floor + 1);
        char k, t[96];
        snd_music(MUS_DUNGEON);
        cls();
        status_bar();
        header("The Dungeon Depths");
        if (p->floor) say("  |07You stand on |15floor %u|07. Water drips somewhere in the dark.\n\n", p->floor);
        else say("  |07Worn steps lead down into the dark. Cold air breathes out of the earth.\n\n");
        if (b && !(p->bosses & (1u << ((p->floor + 1) / 5 - 1))))
            snprintf(t, sizeof t, "Descend to floor %u |12(%s guards it)|07", p->floor + 1, b->name);
        else if (p->floor < MAX_FLOOR)
            snprintf(t, sizeof t, "Descend to floor %u |08(1 fight)|07", p->floor + 1);
        else snprintf(t, sizeof t, "|08You are at the very bottom|07");
        opt('D', t);
        if (p->floor) opt('S', "Search this floor |08(1 fight)|07");
        if (p->floor) opt('C', "Climb up a floor");
        opt('L', "Relics claimed");
        opt('R', "Return to town |08(you'll come back to this floor)|07");
        say("\n |15Your choice|08:|07 ");
        k = getkey(p->floor ? "DSCLR" : "DLR");
        say("%c\n", k);
        switch (k) {
        case 'R': return;
        case 'D': descend(); break;
        case 'S': search(); break;
        case 'C': p->floor--; db_save(p); break;
        case 'L': {
            int i;
            say("\n");
            for (i = 0; i < 4; i++)
                say("  %s|07 %s  |08(floor %d)|07\n", (p->bosses & (1u << i)) ? "|10\xFB" : "|08-", boss_relic(i), (i + 1) * 5);
            pausekey();
            break;
        }
        }
        if (p->flags & PF_DEAD) return;
    }
}
