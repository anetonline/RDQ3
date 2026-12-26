/* RDQ3 -- the Dragon Casino, below the Rusty Flagon.  Slots, roulette and
 * dragon dice (craps).  Bets scale with your level; the house keeps a
 * small edge on every game (the green 0 in roulette, the slot odds). */
#include "../include/rdq3.h"
#include "snd.h"

static const char *REEL[5] = { "DRAGON", " GEM  ", "CROWN ", "SWORD ", "SHIELD" };

static uint32_t get_bet(uint32_t lo, uint32_t hi)
{
    char prompt[96];
    long long v;
    char buf[16], *end;
    if (g_me.gold < lo) { say("|12The minimum bet here is %s gold.|07\n", fmtnum(lo)); pausekey(); return 0; }
    if (hi > g_me.gold) hi = g_me.gold;
    snprintf(prompt, sizeof prompt, "  |07Your bet? |08(%s-%s, ENTER to leave)|07 ", fmtnum(lo), fmtnum(hi));
    ask_text(prompt, buf, sizeof buf);
    if (!buf[0]) return 0;
    v = strtoll(buf, &end, 10);
    if (end == buf || *end || v < (long long)lo || v > (long long)hi) { say("|12The croupier shakes her head.|07\n"); pausekey(); return 0; }
    return (uint32_t)v;
}

static void payout(uint32_t bet, uint32_t mult, const char *game)
{
    uint64_t win = (uint64_t)bet * mult;
    if (win > 4000000000u - g_me.gold) win = 4000000000u - g_me.gold;
    g_me.gold += (uint32_t)win;
    if (mult >= 5) snd_jingle(1); else snd_sfx(SFX_GOLD);
    g_me.gold_won += (uint32_t)(win - bet);
    quest_progress(Q_GOLD, (uint32_t)(win - bet));
    say("|14You win |15%s|14 gold!|07\n", fmtnum((uint32_t)(win - bet)));
    if (mult >= 10) news("%s|07 hit it big at the casino's %s table: |15%s|07 gold!", g_me.name, game, fmtnum((uint32_t)win));
}

static void slots(void)
{
    uint32_t L2 = g_me.level * g_me.level, bet = get_bet(10 * L2, 100 * L2);
    int r[3], i;
    if (!bet) return;
    g_me.gold -= bet;
    say("\n|07You pull the lever...");
    for (i = 0; i < 3; i++) { r[i] = rand() % 5; sleep_ms(300); snd_sfx(SFX_CLICK); say(" |14[%s]|07", REEL[r[i]]); }
    say("\n");
    if (r[0] == r[1] && r[1] == r[2]) payout(bet, r[0] == 0 ? 10 : 5, "slots");
    else if (r[0] == r[1] || r[1] == r[2]) payout(bet, 2, "slots");
    else say("|08Nothing. The machine swallows your gold.|07\n");
    db_save(&g_me);
    pausekey();
}

static void roulette(void)
{
    uint32_t L2 = g_me.level * g_me.level, bet;
    int num, red;
    char k;
    long pick = -1;
    say("\n");
    opt('C', "Red or black -- pays double");
    opt('E', "Even or odd  -- pays double");
    opt('N', "One number   -- pays 36 times your bet");
    opt('Q', "Back");
    say("  |15Your play?|07 ");
    k = getkey("CENQ");
    say("%c\n", k);
    if (k == 'Q') return;
    if (k == 'C') { say("  |07(|12R|07)ed or (|15B|07)lack? "); red = getkey("RB") == 'R'; say("%s\n", red ? "Red" : "Black"); pick = red; }
    else if (k == 'E') { say("  |07(E)ven or (O)dd? "); pick = getkey("EO") == 'E'; say("%s\n", pick ? "Even" : "Odd"); }
    else { pick = ask_num("  |07Which number, 0-36? ", 0, 36); if (pick < 0) return; }
    bet = get_bet(20 * L2, 200 * L2);
    if (!bet) return;
    g_me.gold -= bet;
    say("|07The wheel spins... ");
    { int i; for (i = 0; i < 9; i++) { snd_sfx(SFX_CLICK); sleep_ms(40 + i * 14); } }
    num = rand() % 37;
    red = num && ((num <= 10 || (num >= 19 && num <= 28)) ? num % 2 == 1 : num % 2 == 0);
    say("|%02d%d %s|07\n", num == 0 ? 10 : red ? 12 : 15, num, num == 0 ? "green" : red ? "red" : "black");
    if (k == 'C' && num && red == (int)pick) payout(bet, 2, "roulette");
    else if (k == 'E' && num && (num % 2 == 0) == (int)pick) payout(bet, 2, "roulette");
    else if (k == 'N' && num == (int)pick) payout(bet, 36, "roulette");
    else say("|08The croupier rakes in your gold.|07\n");
    db_save(&g_me);
    pausekey();
}

static int roll2(void)
{
    int a = 1 + rand() % 6, b = 1 + rand() % 6;
    snd_sfx(SFX_DICE);
    say("|07You roll |15%d|07 and |15%d|07: |14%d|07\n", a, b, a + b);
    return a + b;
}

static void dice(void)
{
    uint32_t L2 = g_me.level * g_me.level, bet = get_bet(20 * L2, 200 * L2);
    int t, point;
    if (!bet) return;
    g_me.gold -= bet;
    say("\n|08Dragon Dice: 7 or 11 wins, 2, 3 or 12 loses; anything else is your point --\n"
        "roll it again before a 7 to win.|07\n");
    t = roll2();
    if (t == 7 || t == 11) payout(bet, 2, "dice");
    else if (t == 2 || t == 3 || t == 12) say("|12Dragon's eyes! You lose.|07\n");
    else {
        point = t;
        say("|07Your point is |14%d|07.\n", point);
        for (;;) {
            say("|08Press a key to roll... |07");
            anykey();
            t = roll2();
            if (t == point) { payout(bet, 2, "dice"); break; }
            if (t == 7) { say("|12Seven -- the dragon takes your gold.|07\n"); break; }
        }
    }
    db_save(&g_me);
    pausekey();
}

void casino(void)
{
    place_intro("casino", "The Dragon Casino");
    for (;;) {
        char k;
        uint32_t L2 = g_me.level * g_me.level;
        char t[80];
        cls();
        status_bar();
        header("The Dragon Casino");
        say("  |07Lanterns of dragon-glass throw green light over the tables.\n\n");
        snprintf(t, sizeof t, "Slots          |08bets %s-%s|07", fmtnum(10 * L2), fmtnum(100 * L2)); opt('S', t);
        snprintf(t, sizeof t, "Roulette       |08bets %s-%s|07", fmtnum(20 * L2), fmtnum(200 * L2)); opt('R', t);
        snprintf(t, sizeof t, "Dragon Dice    |08bets %s-%s|07", fmtnum(20 * L2), fmtnum(200 * L2)); opt('D', t);
        opt('Q', "Back upstairs");
        say("\n |15Your choice|08:|07 ");
        k = getkey("SRDQ");
        say("%c\n", k);
        if (k == 'Q') return;
        if (k == 'S') slots();
        else if (k == 'R') roulette();
        else dice();
    }
}
