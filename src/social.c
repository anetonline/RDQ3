/* RDQ3 -- Mail & News. */
#include "../include/rdq3.h"

static void send_mail(void)
{
    char to[NAME_LEN], text[160];
    Player t;
    ask_text("  |07Write to whom? |08(character name)|07 ", to, sizeof to);
    if (!to[0]) return;
    if (!db_find(to, &t)) { say("|12No hero by that name walks the realm.|07\n"); pausekey(); return; }
    say("  |07Your message |08(one line)|07:\n  ");
    ask_text("", text, sizeof text);
    if (!text[0]) return;
    {
        char clean[160];                       /* no colour codes in letters */
        strip_pipes(text, clean, sizeof clean);
        mail_send(t.name, g_me.name, "%s", clean);
    }
    say("|10A courier takes your letter.|07\n");
    pausekey();
}

void mail_and_news(void)
{
    for (;;) {
        char k;
        int m = mail_count(g_me.name);
        char t[48];
        cls();
        status_bar();
        header("Mail & News");
        snprintf(t, sizeof t, "Read your mail |08(%d waiting)|07", m);
        opt('R', t);
        opt('S', "Send a letter");
        opt('T', "Today's news");
        opt('Y', "Yesterday's news");
        opt('H', "Hall of Fame");
        opt('Q', "Return to town");
        say("\n |15Your choice|08:|07 ");
        k = getkey("RSTYHQ");
        say("%c\n", k);
        switch (k) {
        case 'Q': return;
        case 'R': mail_read(g_me.name); break;
        case 'S': send_mail(); break;
        case 'T': show_news(0); break;
        case 'Y': show_news(1); break;
        case 'H': hof_show(); break;
        }
    }
}
