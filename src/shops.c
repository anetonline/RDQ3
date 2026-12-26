/* RDQ3 -- Weapons & Armor, and the Healer & Apothecary. */
#include "../include/rdq3.h"
#include "snd.h"

static uint32_t discount(uint32_t price)
{
    return world_event() == EV_CARAVAN ? price / 5 * 4 : price;
}

static void gear_shop(int armor)
{
    const Gear *g = armor ? ARMOR : WEAPONS;
    for (;;) {
        Player *p = &g_me;
        uint32_t cur = armor ? p->armor : p->weapon, trade = discount(g[cur].price) / 2;
        long pick;
        int i;
        cls();
        status_bar();
        header(armor ? "The Armorer" : "The Weaponsmith");
        say("  |08##  %-18s %8s %14s|07\n", armor ? "Armor" : "Weapon", armor ? "Defense" : "Attack", "Price");
        for (i = 1; i <= MAX_LEVEL; i++) {
            uint32_t price = discount(g[i].price);
            int own = (uint32_t)i == cur, afford = p->gold + trade >= price;
            say("  |%02d%2d  %-18s %8u %14s %s|07\n", own ? 14 : afford ? 15 : 8, i, g[i].name, g[i].value, fmtnum(price),
                own ? "|14<- yours" : "");
        }
        say("\n  |07You carry %s |08(%s %u)|07; the smith will take it in trade for |15%s|07 gold.\n",
            g[cur].name, armor ? "defense" : "attack", g[cur].value, fmtnum(trade));
        pick = ask_num("  |15Buy which? |08(ENTER to leave)|07 ", 1, MAX_LEVEL);
        if (pick < 0) return;
        if ((uint32_t)pick == cur) { say("|07You already own that.\n"); pausekey(); continue; }
        {
            uint32_t price = discount(g[pick].price);
            if (p->gold + trade < price) { say("|12You can't afford it, even with your trade-in.|07\n"); pausekey(); continue; }
            if ((uint32_t)pick < cur && !yesno("|07That's a step down from what you have. Buy it anyway?")) continue;
            p->gold = p->gold + trade - price;
            snd_sfx(SFX_ANVIL);
            if (armor) p->armor = (uint32_t)pick; else p->weapon = (uint32_t)pick;
            say("|10The smith hands over a fine %s.|07\n", g[pick].name);
            db_save(p);
            pausekey();
        }
    }
}

void weapons_armor(void)
{
    place_intro("equipment", NULL);
    for (;;) {
        char k;
        cls();
        status_bar();
        header("Weapons & Armor");
        say("  |07Hammers ring on anvils. %s\n\n", world_event() == EV_CARAVAN ? "|14The caravan's wares are on sale today!|07" : "");
        say("  |07Weapon: |15%s|07 |08(+%u attack)|07   Armor: |15%s|07 |08(+%u defense)|07\n\n",
            WEAPONS[g_me.weapon].name, WEAPONS[g_me.weapon].value, ARMOR[g_me.armor].name, ARMOR[g_me.armor].value);
        opt('W', "Browse weapons");
        opt('A', "Browse armor");
        opt('R', "Return to town");
        say("\n |15Your choice|08:|07 ");
        k = getkey("WAR");
        say("%c\n", k);
        if (k == 'R') return;
        gear_shop(k == 'A');
    }
}

/* ---- Healer & Apothecary ---- */
static uint32_t heal_cost_per_hp(const Player *p)
{
    uint32_t c = p->level * p->level;
    if (world_event() == EV_PLAGUE) c *= 2;
    if (p->cls == CLS_MAGE) c = (c + 1) / 2;
    return c ? c : 1;
}

static uint32_t potion_price(const Player *p) { return discount(30 + 8 * p->level * p->level * p->level); }

static void buy_item(const char *what, uint32_t price, uint32_t *count, uint32_t cap)
{
    long n;
    uint32_t most = g_me.gold / (price ? price : 1);
    char prompt[96];
    if (*count >= cap) { say("|07You can't carry any more %s (you have %u).\n", what, *count); pausekey(); return; }
    if (most > cap - *count) most = cap - *count;
    if (!most) { say("|12You can't afford any.|07\n"); pausekey(); return; }
    snprintf(prompt, sizeof prompt, "  |07How many %s? |08(up to %u)|07 ", what, most);
    n = ask_num(prompt, 1, (long)most);
    if (n <= 0) return;
    g_me.gold -= (uint32_t)n * price;
    *count += (uint32_t)n;
    snd_sfx(SFX_GOLD);
    say("|10Bought %ld %s.|07\n", n, what);
    db_save(&g_me);
    pausekey();
}

void healer(void)
{
    place_intro("itemshop", "The Healer and Apothecary");
    for (;;) {
        Player *p = &g_me;
        uint32_t per = heal_cost_per_hp(p), missing = p->max_hp - p->hp, pp = potion_price(p);
        char k;
        cls();
        status_bar();
        header("Healer & Apothecary");
        say("  |07Bundles of herbs hang from the rafters. %s\n\n", world_event() == EV_PLAGUE ? "|10The queue for the healer runs out the door.|07" : "");
        say("  |07Potions |15%u|07  Elixirs |15%u|07  Bombs |15%u|07  Keys |15%u|07  Gems |13%u|07\n\n", p->potions, p->elixirs, p->bombs, p->keys, p->gems);
        if (missing) {
            char t[80];
            snprintf(t, sizeof t, "Heal all wounds |08(%s gold)|07", fmtnum(missing * per));
            opt('H', t);
        } else opt('H', "Heal |08(you're unhurt)|07");
        {
            char t[96];
            snprintf(t, sizeof t, "Healing potion  |08%s gold -- heals 40%% in battle|07", fmtnum(pp)); opt('P', t);
            snprintf(t, sizeof t, "Elixir          |08%s gold -- heals fully|07", fmtnum(pp * 4)); opt('E', t);
            snprintf(t, sizeof t, "Fire bomb       |08%s gold -- burns a foe|07", fmtnum(pp * 3 / 2)); opt('B', t);
            snprintf(t, sizeof t, "Iron key        |08%s gold -- opens dungeon chests|07", fmtnum(discount(100 * p->level * p->level))); opt('K', t);
        }
        opt('T', "Tonics, brewed from gems");
        opt('S', "Sell gems");
        opt('R', "Return to town");
        say("\n |15Your choice|08:|07 ");
        k = getkey("HPEBKTSR");
        say("%c\n", k);
        switch (k) {
        case 'R': return;
        case 'H':
            if (!missing) { say("|07The healer looks you over. \"Nothing wrong with you.\"\n"); pausekey(); break; }
            if (p->gold >= missing * per) {
                p->gold -= missing * per;
                p->hp = p->max_hp;
                snd_sfx(SFX_HEAL);
                say("|10The healer's hands glow. Your wounds close.|07\n");
            } else {
                uint32_t hp = p->gold / per;
                if (!hp) { say("|12You can't afford even a bandage.|07\n"); pausekey(); break; }
                p->gold -= hp * per;
                p->hp += hp;
                say("|07You can only pay for |15%u|07 hit points of healing.\n", hp);
            }
            db_save(p);
            pausekey();
            break;
        case 'P': buy_item("potions", pp, &p->potions, MAX_POTIONS); break;
        case 'E': buy_item("elixirs", pp * 4, &p->elixirs, MAX_ELIXIRS); break;
        case 'B': buy_item("bombs", pp * 3 / 2, &p->bombs, MAX_BOMBS); break;
        case 'K': buy_item("keys", discount(100 * p->level * p->level), &p->keys, MAX_KEYS); break;
        case 'T': {
            char t;
            say("\n");
            opt('1', "Bull's Tonic -- +2 Strength  |08(3 gems)|07");
            opt('2', "Ironbark Tonic -- +2 Defense |08(3 gems)|07");
            opt('3', "Heartwine -- +10 max hit points |08(2 gems)|07");
            opt('Q', "Never mind");
            say("  |15Which?|07 ");
            t = getkey("123Q");
            say("%c\n", t);
            if (t == 'Q') break;
            if (p->gems < (uint32_t)(t == '3' ? 2 : 3)) { say("|12You don't have enough gems.|07\n"); pausekey(); break; }
            if (t == '1') { p->gems -= 3; p->str += 2; say("|10You feel stronger.|07\n"); }
            if (t == '2') { p->gems -= 3; p->def += 2; say("|10Your skin toughens.|07\n"); }
            if (t == '3') { p->gems -= 2; p->max_hp += 10; p->hp += 10; say("|10Warmth spreads through your chest.|07\n"); }
            db_save(p);
            pausekey();
            break;
        }
        case 'S': {
            uint32_t each = 100 * p->level * p->level;
            long n;
            char prompt[96];
            if (!p->gems) { say("|07You have no gems to sell.\n"); pausekey(); break; }
            snprintf(prompt, sizeof prompt, "  |07The apothecary pays |15%s|07 a gem. Sell how many? |08(up to %u)|07 ", fmtnum(each), p->gems);
            n = ask_num(prompt, 1, p->gems);
            if (n <= 0) break;
            p->gems -= (uint32_t)n;
            p->gold += (uint32_t)n * each;
            snd_sfx(SFX_GOLD);
            say("|10Sold.|07\n");
            db_save(p);
            pausekey();
            break;
        }
        }
    }
}
