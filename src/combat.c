/* RDQ3 -- the fight engine.  Forest, dungeon, masters, dragons, jousting
 * champions' squires and other players all fight through fight().
 *
 *   your hit    = (STR + weapon)/2 + random up to (STR + weapon)/2, 5% critical x2
 *   their hit   = ATK/2 + random up to ATK/2, less half your (DEF + armour)
 *   dodge       = 5% + AGI/10 %, at most 25%
 *   class skill = Warrior War Cry x2.2 | Rogue Backstab x1.8, never misses |
 *                 Mage Arcane Nova x2.0 and heals 10%; uses refill daily
 *   companions  = Squire +15% damage | Ranger extra arrow 35% of rounds |
 *                 Cleric heals 4% a round | Shieldbearer blocks 20% of hits
 *   fire breath = (the Red Dragon) 18-32% of your max hit points, through
 *                 armour and dodging; a Shieldbearer still blocks 20%
 */
#include "../include/rdq3.h"

uint32_t player_attack_power(const Player *p) { return p->str + WEAPONS[p->weapon > MAX_LEVEL ? MAX_LEVEL : p->weapon].value; }
uint32_t player_defense(const Player *p) { return p->def + ARMOR[p->armor > MAX_LEVEL ? MAX_LEVEL : p->armor].value; }

void foe_from_monster(Foe *f, const Monster *m, double scale)
{
    memset(f, 0, sizeof *f);
    snprintf(f->name, sizeof f->name, "%s", m->name);
    f->hp = (uint32_t)(m->hp * scale);
    f->atk = (uint32_t)(m->atk * scale);
    f->gold = m->gold;
    f->exp = m->exp;
    f->verb = m->verb;
    if (!f->hp) f->hp = 1;
}

/* a player as an opponent: their full strength (they rest overnight) */
static uint32_t g_foe_def;
void foe_from_player(Foe *f, const Player *p)
{
    memset(f, 0, sizeof *f);
    snprintf(f->name, sizeof f->name, "%s", p->name);
    f->hp = p->max_hp;
    f->atk = player_attack_power(p);
    f->verb = "strikes";
    f->is_player = 1;
    g_foe_def = player_defense(p);
}

static void bar(uint32_t cur, uint32_t max, int colour)
{
    char b[24];
    int fill = max ? (int)((uint64_t)cur * 20 / max) : 0, i;
    if (cur && !fill) fill = 1;
    for (i = 0; i < 20; i++) b[i] = (char)(i < fill ? 0xDB : 0xB0);
    b[20] = 0;
    say("|%02d%s|07", colour, b);
}

void gain_exp(Player *p, uint32_t exp)
{
    uint32_t d = today();
    uint32_t before = p->exp;
    p->exp = p->exp + exp < p->exp ? 4000000000u : p->exp + exp;
    p->exp_total = p->exp_total + exp < p->exp_total ? 4000000000u : p->exp_total + exp;
    if (p->exp_today_day != d) { p->exp_today_day = d; p->exp_today = 0; }
    p->exp_today += exp;
    if (p->level < MAX_LEVEL && before < exp_needed(p->level) && p->exp >= exp_needed(p->level))
        say("|14You feel ready to face your master at the Training Hall!|07\n");
}

static uint32_t hit_roll(uint32_t power)
{
    uint32_t half = power / 2;
    return half + (uint32_t)(rand() % (int)(half + 1));
}

int fight(Foe *f)
{
    Player *p = &g_me;
    uint32_t foe_max = f->hp, foe_hp = f->hp;
    uint32_t foe_def = f->is_player ? g_foe_def : 0;
    int companion = (p->companion && p->companion_day >= today()) ? (int)p->companion : 0;
    int round = 0;

    say("\n|15%s|07 %s\n", f->name, f->is_player ? "|12stands ready to fight!|07" : "|12attacks!|07");
    for (;;) {
        char k;
        char keys[16] = "AR";
        uint32_t dmg = 0;
        int used = 0;

        say("\n  |07You  ");
        bar(p->hp, p->max_hp, 10);
        say(" |15%u|08/|07%u\n  |07Foe  ", p->hp, p->max_hp);
        bar(foe_hp, foe_max, 12);
        say(" |15%u|08/|07%u  |08(%s)|07\n", foe_hp, foe_max, f->name);
        say("  |08(|14A|08)|07ttack");
        if (p->skill_left) { say("  |08(|14S|08)|07%s |08[%u]|07", CLASS_SKILL[p->cls % CLS_COUNT], p->skill_left); strcat(keys, "S"); }
        if (p->potions) { say("  |08(|14P|08)|07otion |08[%u]|07", p->potions); strcat(keys, "P"); }
        if (p->elixirs) { say("  |08(|14E|08)|07lixir |08[%u]|07", p->elixirs); strcat(keys, "E"); }
        if (p->bombs) { say("  |08(|14B|08)|07omb |08[%u]|07", p->bombs); strcat(keys, "B"); }
        say("  |08(|14R|08)|07%s: ", f->no_flee ? "|08un|07" : "un");
        k = getkey(keys);
        say("%c\n", k);
        round++;

        if (k == 'R') {
            int odds = 40 + (int)p->agi / 2;
            if (f->no_flee) { say("|12There is no escape from this fight!|07\n"); continue; }
            if (odds > 85) odds = 85;
            if (rand() % 100 < odds) { say("|11You slip away from %s.|07\n", f->name); return FIGHT_FLED; }
            say("|12You try to flee, but %s cuts you off!|07\n", f->name);
        } else if (k == 'P') {
            uint32_t h = p->max_hp * 2 / 5;
            p->potions--;
            p->hp = p->hp + h > p->max_hp ? p->max_hp : p->hp + h;
            say("|10You gulp a healing potion. (+%u)|07\n", h);
        } else if (k == 'E') {
            p->elixirs--;
            p->hp = p->max_hp;
            say("|10The elixir burns going down -- you are fully healed!|07\n");
        } else if (k == 'B') {
            p->bombs--;
            dmg = 25 * p->level + (uint32_t)(rand() % (int)(10 * p->level + 1));
            say("|14Your fire bomb bursts over %s for |15%u|14 damage!|07\n", f->name, dmg);
            used = 1;
        } else if (k == 'S') {
            uint32_t base = hit_roll(player_attack_power(p));
            p->skill_left--;
            if (p->cls == CLS_WARRIOR) { dmg = base * 22 / 10; say("|14You roar a War Cry and bring your %s down for |15%u|14!|07\n", WEAPONS[p->weapon].name, dmg); }
            else if (p->cls == CLS_ROGUE) { dmg = base * 18 / 10; say("|14You vanish -- and Backstab %s for |15%u|14!|07\n", f->name, dmg); }
            else {
                uint32_t h = p->max_hp / 10;
                dmg = base * 2;
                p->hp = p->hp + h > p->max_hp ? p->max_hp : p->hp + h;
                say("|14Arcane Nova! Violet fire engulfs %s for |15%u|14, and you mend %u.|07\n", f->name, dmg, h);
            }
            used = 1;
        } else {
            dmg = hit_roll(player_attack_power(p));
            if (rand() % 100 < 5) { dmg *= 2; say("|14Critical hit! "); }
            used = 1;
        }

        if (used && dmg) {
            if (companion == 1) dmg = dmg * 115 / 100;
            if (foe_def) dmg = dmg > foe_def / 2 ? dmg - foe_def / 2 : 1;
            if (k == 'A') say("|07You hit %s for |15%u|07.\n", f->name, dmg);
            foe_hp = dmg >= foe_hp ? 0 : foe_hp - dmg;
            if (companion == 2 && foe_hp && rand() % 100 < 35) {
                uint32_t a = hit_roll(player_attack_power(p)) / 3 + 1;
                foe_hp = a >= foe_hp ? 0 : foe_hp - a;
                say("|11Your ranger's arrow strikes for %u.|07\n", a);
            }
        }
        if (!foe_hp) {
            say("\n|10You have defeated %s!|07\n", f->name);
            return FIGHT_WON;
        }

        /* their turn */
        if (f->breath_pct && rand() % 100 < f->breath_pct) {
            uint32_t hit = p->max_hp * (uint32_t)(18 + rand() % 15) / 100;
            if (companion == 4) hit = hit * 4 / 5;
            say("|12%s draws a vast breath -- a torrent of fire engulfs you for |15%u|12!|07\n", f->name, hit);
            p->hp = hit >= p->hp ? 0 : p->hp - hit;
        } else {
            int dodge = 5 + (int)p->agi / 10;
            if (dodge > 25) dodge = 25;
            if (rand() % 100 < dodge) {
                say("|08%s %s you, but you dodge.|07\n", f->name, f->verb);
            } else {
                uint32_t hit = hit_roll(f->atk), soak = player_defense(p) / 2;
                hit = hit > soak ? hit - soak : 0;
                if (companion == 4 && hit) hit = hit * 4 / 5;
                if (!hit) say("|08%s %s you, but your armour holds.|07\n", f->name, f->verb);
                else {
                    say("|12%s %s you for |15%u|12!|07\n", f->name, f->verb, hit);
                    p->hp = hit >= p->hp ? 0 : p->hp - hit;
                }
            }
        }
        if (!p->hp) return FIGHT_DIED;
        if (companion == 3 && p->hp < p->max_hp) {
            uint32_t h = p->max_hp * 4 / 100 + 1;
            p->hp = p->hp + h > p->max_hp ? p->max_hp : p->hp + h;
            say("|10Your cleric's prayer mends %u.|07\n", h);
        }
        if (round % 4 == 0) db_save(p);           /* a dropped line doesn't undo a long fight */
    }
}
