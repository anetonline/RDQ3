/* RDQ3 -- the fight engine.  Forest, dungeon, masters, dragons, jousting
 * champions' squires and other players all fight through fight().
 *
 *   your hit    = (STR + weapon)/2 + random up to (STR + weapon)/2, 5% critical x2
 *   their hit   = ATK/2 + random up to ATK/2, less half your (DEF + armor)
 *   dodge       = 5% + AGI/10 %, at most 25%
 *   class skill = Warrior War Cry x2.2 | Rogue Backstab x1.8, never misses |
 *                 Mage Arcane Nova x2.0 and heals 10%; uses refill daily
 *   companions  = Squire +15% damage | Ranger extra arrow 35% of rounds |
 *                 Cleric heals 4% a round | Shieldbearer blocks 20% of hits
 *   fire breath = (the Red Dragon) 18-32% of your max hit points, through
 *                 armor and dodging; a Shieldbearer still blocks 20%
 */
#include "../include/rdq3.h"
#include "scene.h"
#include "art.h"
#include "snd.h"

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
    f->style = m->style;
    f->art = art_find(m->name);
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
    f->verb = p->cls == CLS_MAGE ? "hurls violet fire at" : "strikes at";
    f->style = p->cls == CLS_MAGE ? HIT_MAGIC : HIT_BLADE;
    f->art = ART_HERO + (int)(p->cls % CLS_COUNT) * 2 + ((p->flags & PF_FEMALE) ? 1 : 0);
    f->is_player = 1;
    g_foe_def = player_defense(p);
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

/* ------------------------------------------------------------------ */
/*  The fight                                                          */
/* ------------------------------------------------------------------ */
static Foe *g_foe = NULL;                     /* the fight going on */
void (*g_fight_dropped)(int died) = NULL;

static int companion_now(void) { return (g_me.companion && g_me.companion_day >= today()) ? (int)g_me.companion : 0; }

static uint32_t foe_blow(const Foe *f, int breath)
{
    uint32_t hit, soak = player_defense(&g_me) / 2;
    if (breath) hit = g_me.max_hp * (uint32_t)(18 + rand() % 15) / 100;
    else { hit = hit_roll(f->atk); hit = hit > soak ? hit - soak : 0; }
    return companion_now() == 4 ? hit * 4 / 5 : hit;
}

/* Hanging up is no escape: the foe gets the blow a failed retreat would have
 * given it.  Runs from the exit hook, so it says nothing. */
void fight_hangup(void)
{
    Foe *f = g_foe;
    Player *p = &g_me;
    uint32_t hit;
    int died = 0;
    if (!f) return;
    g_foe = NULL;
    hit = foe_blow(f, 0);
    if (hit >= p->hp) {
        if (f->how[0]) { mark_dead(p, f->how); died = 1; }
        else p->hp = 1;
    } else p->hp -= hit;
    if (g_fight_dropped) g_fight_dropped(died);
}

static uint32_t mend(Player *p, uint32_t h)
{
    uint32_t was = p->hp;
    p->hp = h > p->max_hp - p->hp ? p->max_hp : p->hp + h;
    return p->hp - was;
}

static int done(int result)
{
    g_foe = NULL;
    return result;
}

int fight(Foe *f)
{
    Player *p = &g_me;
    uint32_t foe_max = f->hp, foe_hp = f->hp;
    uint32_t foe_def = f->is_player ? g_foe_def : 0;
    int companion = companion_now();
    int round = 0, pictures;
    char Name[48];                            /* to start a sentence with: "A Green Dragon" */

    if (!f->is_player && !strncmp(f->name, "The ", 4)) f->name[0] = 't';     /* "You hit the Red Dragon" */
    snprintf(Name, sizeof Name, "%s", f->name);
    if (!f->is_player) Name[0] = (char)toupper((unsigned char)Name[0]);
    if (p->hp > p->max_hp) p->hp = p->max_hp;
    g_foe = f;
    snd_music(f->breath_pct ? MUS_DRAGON : MUS_BATTLE);
    pictures = scene_start(Name, f->art, f->place, f->is_player);
    say("\n|15%s|07 %s\n", Name, f->is_player ? "|12stands ready to fight!|07" : "|12attacks!|07");
    if (f->is_player) {                       /* their own colors once; then plain, or they'd tint every line */
        char v[48];
        strip_pipes(f->name, v, sizeof v);
        snprintf(f->name, sizeof f->name, "%s", v);
        snprintf(Name, sizeof Name, "%s", v);
    }
    for (;;) {
        char k, line[320];
        char keys[16] = "AR\r";
        uint32_t dmg = 0, healed = 0;
        int crit = 0, act = ACT_BLADE, o = 0;

        if (pictures) scene_hp(p->hp, p->max_hp, foe_hp, foe_max);
        else {
            say("\n  |07You  ");
            bar(p->hp, p->max_hp, 10);
            say(" |15%u|08/|07%u\n  |07Foe  ", p->hp, p->max_hp);
            bar(foe_hp, foe_max, 12);
            say(" |15%u|08/|07%u  |08(%s)|07\n  ", foe_hp, foe_max, f->name);
        }
#define ADD(...) o += snprintf(line + o, sizeof line - (size_t)o, __VA_ARGS__)
        ADD("|08(|14A|08)|07ttack");
        if (p->skill_left) { ADD("  |08(|14S|08)|07%s |08[%u]|07", CLASS_SKILL[p->cls % CLS_COUNT], p->skill_left); strcat(keys, "S"); }
        if (p->potions) { ADD("  |08(|14P|08)|07otion |08[%u]|07", p->potions); strcat(keys, "P"); }
        if (p->elixirs) { ADD("  |08(|14E|08)|07lixir |08[%u]|07", p->elixirs); strcat(keys, "E"); }
        if (p->bombs) { ADD("  |08(|14B|08)|07omb |08[%u]|07", p->bombs); strcat(keys, "B"); }
        ADD("  |08(|14R|08)|07%s", f->no_flee ? "|08un|07" : "un");
#undef ADD
        if (pictures) scene_choices(line); else say("%s: ", line);
        k = getkey(keys);
        if (k == '\r') k = 'A';
        if (pictures) scene_choices(""); else say("%c\n", k);

        if (k == 'R') {
            int odds = 40 + (int)p->agi / 2;
            if (f->no_flee) { say("|12There is no escape from this fight!|07\n"); continue; }
            if (odds > 85) odds = 85;
            if (rand() % 100 < odds) {
                scene_escape(1);
                say("|11You slip away from %s.|07\n", f->name);
                return done(FIGHT_FLED);
            }
            scene_escape(0);
            say("|12You try to flee, but %s cuts you off!|07\n", f->name);
        } else if (k == 'P' || k == 'E') {
            if (p->hp >= p->max_hp) { say("|07You aren't hurt. Better save it.\n"); continue; }
            if (k == 'P') { p->potions--; healed = mend(p, p->max_hp * 2 / 5); }
            else { p->elixirs--; healed = mend(p, p->max_hp); }
            if (pictures) scene_hero(ACT_HEAL, 0, 0); else snd_sfx(SFX_HEAL);
            if (k == 'P') say("|10You gulp a healing potion. (+%u)|07\n", healed);
            else say("|10The elixir burns going down -- you are fully healed!|07\n");
        } else {
            /* the whole blow is worked out first, so what's shown is what it did */
            if (k == 'B') {
                p->bombs--;
                act = ACT_BOMB;
                dmg = 25 * p->level + (uint32_t)(rand() % (int)(10 * p->level + 1));
            } else {
                dmg = hit_roll(player_attack_power(p));
                if (k == 'S') {
                    p->skill_left--;
                    if (p->cls == CLS_WARRIOR) { act = ACT_WARCRY; dmg = dmg * 22 / 10; }
                    else if (p->cls == CLS_ROGUE) { act = ACT_STAB; dmg = dmg * 18 / 10; }
                    else { act = ACT_NOVA; dmg *= 2; healed = mend(p, p->max_hp / 10); }
                } else if (rand() % 100 < 5) { crit = 1; dmg *= 2; }
            }
            if (companion == 1) dmg = dmg * 115 / 100;
            if (foe_def) dmg = dmg > foe_def / 2 ? dmg - foe_def / 2 : 1;
            if (!dmg) dmg = 1;
            foe_hp = dmg >= foe_hp ? 0 : foe_hp - dmg;
            if (pictures) scene_hero(act, crit, !foe_hp);
            else snd_sfx(act == ACT_BOMB ? SFX_BOMB : act == ACT_NOVA ? SFX_MAGIC : crit || act != ACT_BLADE ? SFX_CRIT : SFX_HIT);
            switch (act) {
            case ACT_BOMB:   say("|14Your fire bomb bursts over %s for |15%u|14 damage!|07\n", f->name, dmg); break;
            case ACT_WARCRY: say("|14You roar a War Cry and bring your %s down for |15%u|14!|07\n", WEAPONS[p->weapon].name, dmg); break;
            case ACT_STAB:   say("|14You vanish -- and Backstab %s for |15%u|14!|07\n", f->name, dmg); break;
            case ACT_NOVA:   say("|14Arcane Nova! Violet fire engulfs %s for |15%u|14", f->name, dmg);
                             if (healed) say(", and you mend %u", healed);
                             say(".|07\n"); break;
            default:         say("%s|07You hit %s for |15%u|07.\n", crit ? "|14Critical hit! " : "", f->name, dmg); break;
            }
            if (pictures) scene_hp(p->hp, p->max_hp, foe_hp, foe_max);
            if (companion == 2 && foe_hp && rand() % 100 < 35) {
                uint32_t a = hit_roll(player_attack_power(p)) / 3 + 1;
                foe_hp = a >= foe_hp ? 0 : foe_hp - a;
                scene_arrow();
                say("|11Your ranger's arrow strikes for %u.|07\n", a);
                if (pictures) { scene_hp(p->hp, p->max_hp, foe_hp, foe_max); if (!foe_hp) scene_foe_falls(); }
            }
        }
        round++;
        if (!foe_hp) {
            say("\n|10You have defeated %s!|07\n", f->name);
            return done(FIGHT_WON);
        }

        /* their turn */
        {
            int breath = f->breath_pct && rand() % 100 < f->breath_pct, dodge = 5 + (int)p->agi / 10, got = GOT_HIT;
            uint32_t hit = 0;
            if (dodge > 25) dodge = 25;
            if (!breath && rand() % 100 < dodge) got = GOT_DODGE;
            else { hit = foe_blow(f, breath); if (!hit) got = GOT_BLOCK; }
            p->hp = hit >= p->hp ? 0 : p->hp - hit;
            if (pictures) scene_foe(f->style, got, breath, !p->hp);
            else snd_sfx(got == GOT_DODGE ? SFX_DODGE : got == GOT_BLOCK ? SFX_BLOCK : breath ? SFX_FIRE : SFX_HURT);
            if (breath) say("|12%s draws a vast breath -- a torrent of fire engulfs you for |15%u|12!|07\n", Name, hit);
            else if (got == GOT_DODGE) say("|08%s %s you, but you dodge.|07\n", Name, f->verb);
            else if (got == GOT_BLOCK) say("|08%s %s you, but your armor holds.|07\n", Name, f->verb);
            else say("|12%s %s you for |15%u|12!|07\n", Name, f->verb, hit);
            if (pictures) scene_hp(p->hp, p->max_hp, foe_hp, foe_max);
        }
        if (!p->hp) return done(FIGHT_DIED);
        if (companion == 3 && p->hp < p->max_hp) say("|10Your cleric's prayer mends %u.|07\n", mend(p, p->max_hp * 4 / 100 + 1));
        if (round % 4 == 0) db_save(p);           /* a dropped line doesn't undo a long fight */
    }
}
