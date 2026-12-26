/* RDQ3 -- the Traveler's Inn.  Renting a room ends your day and keeps you
 * safe from other players (unless someone bribes the barkeep -- see
 * tavern.c).  Companions are hired here, for the rest of the day. */
#include "../include/rdq3.h"
#include "snd.h"

static const char *COMPANION[5] = { "nobody", "a Squire", "a Ranger", "a Cleric", "a Shieldbearer" };
static const char *COMPANION_DESC[5] = { "",
    "polishes your blade between blows: |15+15% damage|07",
    "looses arrows from cover: |15an extra arrow 35% of rounds|07",
    "prays over your wounds: |15heals 4% every round|07",
    "throws a tower shield in the way: |15blocks 20% of every hit|07" };

const char *companion_name(uint32_t c) { return c < 5 ? COMPANION[c] : COMPANION[0]; }

uint32_t inn_room_cost(const Player *p)
{
    return world_event() == EV_FESTIVAL ? 0 : 25 * p->level * p->level;
}

static uint32_t companion_cost(const Player *p) { return 60 * p->level * p->level * p->level + 100; }

void companion_menu(void)
{
    Player *p = &g_me;
    uint32_t cost = companion_cost(p);
    int i;
    char k;
    cls();
    status_bar();
    header("Companions for Hire");
    say("  |07Sellswords and wanderers nurse their ale by the fire. Any one of them will\n"
        "  follow you until midnight for |15%s|07 gold.\n\n", fmtnum(cost));
    for (i = 1; i <= 4; i++) {
        char t[160];
        snprintf(t, sizeof t, "%-15s %s", COMPANION[i] + (COMPANION[i][1] == ' ' ? 2 : 3), COMPANION_DESC[i]);
        opt((char)('0' + i), t);
    }
    opt('Q', "Never mind");
    if (p->companion && p->companion_day >= today()) say("\n  |11%s is already at your side today.|07\n", companion_name(p->companion));
    say("\n |15Hire who?|07 ");
    k = getkey("1234Q");
    say("%c\n", k);
    if (k == 'Q') return;
    if (p->gold < cost) { say("|12You can't pay their wage.|07\n"); pausekey(); return; }
    p->gold -= cost;
    p->companion = (uint32_t)(k - '0');
    p->companion_day = today();
    say("|10%c%s joins you until midnight.|07\n", toupper((unsigned char)companion_name(p->companion)[0]), companion_name(p->companion) + 1);
    db_save(p);
    pausekey();
}

static const char *BARD[] = {
    "\"The masters of the Training Hall never kill a student. Fail, and you'll only lose a day.\"",
    "\"Gold in your purse is gold for any thief. The Royal Bank keeps it -- and pays you for it.\"",
    "\"Every fifth floor of the dungeon has a guardian, and every guardian guards a relic.\"",
    "\"They say the Red Dragon sleeps on some days. A hero with sense picks such a day.\"",
    "\"Gems buy tonics at the apothecary. Tonics last forever. Think on that.\"",
    "\"A Rogue's fingers find more gold. A Mage's healing comes cheaper. A Warrior simply lasts.\"",
    "\"Sleep at the Inn and no blade can reach you... unless the barkeep is bought.\"",
    "\"The Quest Board pays in gems as well as gold, if you finish what you start.\"",
    "\"The arena champion has never lost three passes in a row. Aim where the shield isn't.\"",
};

int inn(void)
{
    place_intro("inn", "The Traveler's Inn");
    for (;;) {
        Player *p = &g_me;
        uint32_t room = inn_room_cost(p);
        char k, t[80];
        snd_music(MUS_TAVERN);
        cls();
        status_bar();
        header("The Traveler's Inn");
        say("  |07A fire crackles in the hearth, and the smell of stew hangs in the air.\n");
        if (world_event() == EV_FESTIVAL) say("  |13Festival banners hang from the beams -- rooms are free tonight!|07\n");
        say("\n");
        snprintf(t, sizeof t, "Rent a room for the night |08(%s%s -- ends your day)|07", room ? fmtnum(room) : "free", room ? " gold" : "");
        opt('R', t);
        opt('C', "Hire a companion");
        opt('L', "Listen to the bard");
        opt('Q', "Return to town");
        say("\n |15Your choice|08:|07 ");
        k = getkey("RCLQ");
        say("%c\n", k);
        switch (k) {
        case 'Q': return 0;
        case 'C': companion_menu(); break;
        case 'L':
            say("\n|11The bard strums a chord and leans close:|07\n  %s\n", BARD[rand() % (int)(sizeof BARD / sizeof BARD[0])]);
            pausekey();
            break;
        case 'R':
            if (p->gold < room) { say("|12The innkeeper wants %s gold, and you haven't got it.|07\n", fmtnum(room)); pausekey(); break; }
            if (!yesno("|07Rent the room? You'll be done for today.")) break;
            p->gold -= room;
            p->flags |= PF_RESTING;
            db_save(p);
            say("\n|10You bar the door, kick off your boots and sleep like the dead. No one can reach you here.|07\n");
            news("%s|07 took a room at the Inn for the night.", p->name);
            pausekey();
            return 1;
        }
    }
}
