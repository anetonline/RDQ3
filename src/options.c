/* RDQ3 -- the Options screen: what your terminal can show and play, and
 * which of it you want. */
#include "../include/rdq3.h"
#include "caps.h"
#include "snd.h"

static int can_show(int pref)
{
    switch (pref) {
    case COLOR_256:   return caps_can_256();
    case COLOR_24BIT: return caps_can_24bit();
    case COLOR_HD:    return caps_can_hd();
    }
    return 1;
}

void options_menu(void)
{
    for (;;) {
        Player *p = &g_me;
        const char *why = caps_hd_why_not();
        char k, t[160];
        int pictures = caps_can_256() && p->display != COLOR_16;
        cls();
        status_bar();
        header("Options");
        say("  |07Your terminal: |15%s|07\n\n", g_door.local ? "this computer's own window" : caps_describe());
        snprintf(t, sizeof t, "Display   |15%s|07", caps_color_name((int)p->display)); opt('D', t);
        snprintf(t, sizeof t, "Pictures  |15%s|07", !pictures ? "ANSI, and battles as text |08(the rest need 256 colors)" : (p->options & OPT_PLAIN) ? "off" : "on"); opt('P', t);
        snprintf(t, sizeof t, "Sound     |15%s|07", !snd_kind() ? "|08SyncTERM only" : (p->options & OPT_NO_SOUND) ? "off" : "on"); opt('S', t);
        snprintf(t, sizeof t, "Music     |15%s|07", !snd_music_ok() ? "|08needs SyncTERM 2.0 or RGTerm" : (p->options & OPT_NO_MUSIC) ? "off" : "on"); opt('M', t);
        opt('R', "Return to town");
        if (why) say("\n  |14%s|07\n", why);
        say("\n |15Your choice|08:|07 ");
        k = getkey("DPSMR\r");
        if (k == 'R' || k == '\r') return;
        say("%c\n", k);
        switch (k) {
        case 'D':
            do p->display = (p->display + 1) % NCOLOR_PREFS; while (!can_show((int)p->display));
            break;
        case 'P': p->options ^= OPT_PLAIN; break;
        case 'S': p->options ^= OPT_NO_SOUND; break;
        case 'M': p->options ^= OPT_NO_MUSIC; break;
        }
        ui_settings();
        if (k == 'S') snd_sfx(SFX_GEM);
        if (k == 'M') snd_music(MUS_TOWN);
        db_save(p);
    }
}
