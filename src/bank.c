/* RDQ3 -- the Royal Bank.  Gold in the bank is safe from death and from
 * other players, and earns 1% a day (see daily_reset). */
#include "../include/rdq3.h"
#include "snd.h"

/* amount prompt: ENTER = all of max, a number = that much, else -1 */
static long long ask_amount(const char *what, uint32_t max)
{
    char buf[16], *end;
    long long v;
    say("  |07%s how much? |08(ENTER for all %s)|07 ", what, fmtnum(max));
    ask_text("", buf, sizeof buf);
    if (!buf[0]) return (long long)max;
    v = strtoll(buf, &end, 10);
    if (end == buf || *end || v < 0) { say("|12That's not an amount.|07\n"); return -1; }
    if (v > (long long)max) { say("|12You only have %s.|07\n", fmtnum(max)); return -1; }
    return v;
}

typedef struct { uint32_t amount; } Gift;
static void credit_gift(Player *t, void *ctx)
{
    uint32_t a = ((Gift *)ctx)->amount;
    t->incoming_bank = t->incoming_bank + a < t->incoming_bank ? 4000000000u : t->incoming_bank + a;
}

static void transfer(void)
{
    char name[NAME_LEN];
    Player t;
    long long amt;
    uint32_t fee;
    Gift g;
    ask_text("  |07Send gold to whom? |08(character name)|07 ", name, sizeof name);
    if (!name[0]) return;
    if (!db_find(name, &t) || !strcmp(t.name, g_me.name)) { say("|12The clerk finds no account by that name.|07\n"); pausekey(); return; }
    if (!g_me.bank) { say("|12Your account is empty.|07\n"); pausekey(); return; }
    amt = ask_amount("Send", g_me.bank);
    if (amt <= 0) { pausekey(); return; }
    fee = (uint32_t)amt / 20;
    say("|07The bank keeps a 5%% fee: |15%s|07 arrives in their account.\n", fmtnum((uint32_t)amt - fee));
    if (!yesno("|07Send it?")) return;
    g.amount = (uint32_t)amt - fee;
    if (!db_update(t.name, credit_gift, &g)) { say("|12The transfer failed. Nothing was taken.|07\n"); pausekey(); return; }
    g_me.bank -= (uint32_t)amt;
    db_save(&g_me);
    mail_send(t.name, g_me.name, "I've sent you %s gold through the Royal Bank.", fmtnum(g.amount));
    say("|10Done.|07\n");
    pausekey();
}

void bank(void)
{
    place_intro("bank", "The Royal Bank");
    for (;;) {
        char k;
        long long a;
        cls();
        status_bar();
        header("The Royal Bank");
        say("  |07A clerk peers at you over spectacles. \"Gold in our vaults is safe from thieves,\n"
            "  monsters and rival heroes -- and earns |151%%|07 a day.\"\n\n");
        say("  |07On hand: |14%s|07    In the bank: |14%s|07\n\n", fmtnum(g_me.gold), fmtnum(g_me.bank));
        opt('D', "Deposit");
        opt('W', "Withdraw");
        opt('T', "Transfer gold to another player |08(5% fee)|07");
        opt('R', "Return to town");
        say("\n |15Your choice|08:|07 ");
        k = getkey("DWTR");
        say("%c\n", k);
        if (k == 'R') return;
        if (k == 'T') { transfer(); continue; }
        if (k == 'D') {
            if (!g_me.gold) { say("|07You have nothing to deposit.\n"); pausekey(); continue; }
            a = ask_amount("Deposit", g_me.gold);
            if (a > 0) {
                if (g_me.bank + (uint32_t)a < g_me.bank) a = (long long)(4000000000u - g_me.bank);
                g_me.gold -= (uint32_t)a;
                g_me.bank += (uint32_t)a;
                snd_sfx(SFX_GOLD);
                say("|10Deposited %s.|07\n", fmtnum((uint32_t)a));
            }
        } else {
            if (!g_me.bank) { say("|07Your account is empty.\n"); pausekey(); continue; }
            a = ask_amount("Withdraw", g_me.bank);
            if (a > 0) {
                if (g_me.gold + (uint32_t)a < g_me.gold) a = (long long)(4000000000u - g_me.gold);
                g_me.bank -= (uint32_t)a;
                g_me.gold += (uint32_t)a;
                snd_sfx(SFX_GOLD);
                say("|10Withdrew %s.|07\n", fmtnum((uint32_t)a));
            }
        }
        db_save(&g_me);
        pausekey();
    }
}
