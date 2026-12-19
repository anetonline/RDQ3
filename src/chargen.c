/* RDQ3 -- finding or creating the caller's hero.  Heroes are tied to the
 * BBS user; names are unique (case and colour codes ignored), so a new
 * player can never take over someone else's hero. */
#include "../include/rdq3.h"

static int valid_name(const char *raw, char *why, size_t n)
{
    char vis[NAME_LEN + 1];
    size_t i, len = strlen(raw);
    strip_pipes(raw, vis, sizeof vis);
    if (!vis[0]) { snprintf(why, n, "A hero needs a name."); return 0; }
    if (strlen(vis) > 20) { snprintf(why, n, "Keep it to 20 letters or fewer (colour codes don't count)."); return 0; }
    if (len >= NAME_LEN) { snprintf(why, n, "That's too many colour codes for one name."); return 0; }
    for (i = 0; i + 2 < len + 1; i++)
        if (raw[i] == '|' && isdigit((unsigned char)raw[i + 1]) && isdigit((unsigned char)raw[i + 2])) {
            int c = (raw[i + 1] - '0') * 10 + (raw[i + 2] - '0');
            if (c == 0 || c > 15) { snprintf(why, n, "Use colours |01 to |15 only (no black, no backgrounds)."); return 0; }
        }
    for (i = 0; vis[i]; i++)
        if ((unsigned char)vis[i] < 32 || (unsigned char)vis[i] > 126) { snprintf(why, n, "Letters, numbers and punctuation only."); return 0; }
    if (vis[0] == ' ') { snprintf(why, n, "A name can't start with a space."); return 0; }
    return 1;
}

static void banner(void)
{
    cls();
    if (art_available("chargen")) show_art("chargen");
    else header("A New Hero Rises");
    say("\n");
}

int character_setup(void)
{
    Player p;
    char name[NAME_LEN], why[96];
    char k;
    int cls_pick;

    if (db_find_user(g_door.user_name, &g_me)) { g_have_me = 1; return 1; }

    for (;;) {
        banner();
        say("|07Welcome, traveller. The realm has need of heroes.\n\n");
        /* "||07" shows a literal '|' (the colour code after it keeps the next
         * digits from being read as a colour) */
        say("|07Choose the name the bards will sing. You may colour it with ||07NN codes,\n");
        say("|07e.g. ||0712Sir ||0714Galen |07shows as |12Sir |14Galen|07.\n\n");
        ask_text("|15Your hero's name: |07", name, sizeof name);
        if (!valid_name(name, why, sizeof why)) { say("|12%s|07\n", why); pausekey(); continue; }
        if (db_find(name, NULL)) { say("|12A hero by that name already walks the realm. Choose another.|07\n"); pausekey(); continue; }
        say("\n|07You will be known as %s|07.\n", name);
        if (yesno("|15Is that right?|07")) break;
    }

    memset(&p, 0, sizeof p);
    snprintf(p.name, sizeof p.name, "%s", name);
    snprintf(p.user, sizeof p.user, "%s", g_door.user_name);

    say("\n|07Are you |15(M)|07ale or |15(F)|07emale? ");
    k = getkey("MF");
    say("%s\n", k == 'F' ? "Female" : "Male");
    if (k == 'F') p.flags |= PF_FEMALE;

    for (;;) {
        say("\n|15Choose your calling:|07\n\n");
        say("  |08(|141|08) |12Warrior|07 -- tough and hard-hitting. |08Skill:|07 War Cry |08(x2.2 damage)\n"
            "               |0810%% more hit points every level.\n");
        say("  |08(|142|08) |13Rogue  |07 -- quick and sly.        |08Skill:|07 Backstab |08(x1.8 damage)\n"
            "               |08Finds 20%% more gold, and gains agility fastest.\n");
        say("  |08(|143|08) |11Mage   |07 -- arcane and clever.    |08Skill:|07 Arcane Nova |08(x2 damage, heals 10%%)\n"
            "               |08Pays half price at the healer.\n");
        say("\n|15Your calling:|07 ");
        k = getkey("123");
        cls_pick = k - '1';
        say("%s\n", CLASS_NAME[cls_pick]);
        if (yesno("|07Walk this path?")) break;
    }
    p.cls = (uint32_t)cls_pick;
    p.level = 1;
    p.max_hp = 24; p.str = 10; p.def = 2; p.agi = 10;
    if (p.cls == CLS_WARRIOR) { p.max_hp += 6; p.str += 2; }
    else if (p.cls == CLS_ROGUE) { p.agi += 8; }
    else { p.def += 1; }
    p.hp = p.max_hp;
    p.gold = 300;
    p.potions = 2;
    p.created = p.last_on = (uint32_t)time(NULL);
    if (!db_create(&p)) {
        say("|12Someone just took that name, or the realm's records couldn't be written. Try again.|07\n");
        pausekey();
        return 0;
    }
    g_me = p;
    g_have_me = 1;
    news("A new hero arrives in the realm: %s|07 the %s.", p.name, CLASS_NAME[p.cls]);
    cls();
    say("\n|14%s|14 the %s steps through the town gates for the first time.|07\n\n", p.name, CLASS_NAME[p.cls]);
    say("|07Some advice from the gatekeeper:\n");
    say("  |08\xFA|07 Fight in the |15Forest|07 for gold and experience. You get %d fights a day.\n", cfg_int("daily_turns", 20));
    say("  |08\xFA|07 When you've earned enough experience, beat your |15master|07 to rise a level.\n");
    say("  |08\xFA|07 Keep your gold in the |15Bank|07 -- death and rival heroes take what you carry.\n");
    say("  |08\xFA|07 At level %d, the |12Red Dragon|07 awaits. Slay it and win the game.\n", MAX_LEVEL);
    pausekey();
    return 1;
}
