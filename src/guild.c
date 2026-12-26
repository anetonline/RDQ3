/* RDQ3 -- the Guild Hall.  Players band together; every 50,000 gold in a
 * guild's treasury gives each member +1% gold from monsters (up to +20%).
 * Guilds live in data/guilds.txt:  id \t name \t leader \t treasury */
#include "../include/rdq3.h"

#define GUILD_FILE DATA_DIR "/guilds.txt"
#define MAX_GUILDS 200
#define GNAME_LEN  25

typedef struct { uint32_t id; char name[GNAME_LEN]; char leader[NAME_LEN]; uint32_t treasury; } Guild;

static int load_guilds(Guild *g, int max)
{
    FILE *f = fopen(GUILD_FILE, "r");
    char line[256];
    int n = 0;
    if (!f) return 0;
    while (n < max && fgets(line, sizeof line, f)) {
        char *a = strtok(line, "\t"), *b = strtok(NULL, "\t"), *c = strtok(NULL, "\t"), *d = strtok(NULL, "\r\n");
        if (!a || !b || !c || !d) continue;
        g[n].id = (uint32_t)strtoul(a, NULL, 10);
        snprintf(g[n].name, sizeof g[n].name, "%s", b);
        snprintf(g[n].leader, sizeof g[n].leader, "%s", c);
        g[n].treasury = (uint32_t)strtoul(d, NULL, 10);
        if (g[n].id) n++;
    }
    fclose(f);
    return n;
}

static int save_guilds(const Guild *g, int n)
{
    FILE *f = fopen(GUILD_FILE ".tmp", "w");
    int i;
    if (!f) return 0;
    for (i = 0; i < n; i++) fprintf(f, "%u\t%s\t%s\t%u\n", g[i].id, g[i].name, g[i].leader, g[i].treasury);
    if (fclose(f)) return 0;
    remove(GUILD_FILE);
    return rename(GUILD_FILE ".tmp", GUILD_FILE) == 0;
}

static int find_guild(const Guild *g, int n, uint32_t id)
{
    int i;
    for (i = 0; i < n; i++) if (g[i].id == id) return i;
    return -1;
}

uint32_t guild_bonus_pct(const Player *p)
{
    static uint32_t cached_id = 0, cached_pct = 0;
    static time_t cached_at = 0;
    Guild g[MAX_GUILDS];
    int n, i;
    if (!p->guild_id) return 0;
    if (p->guild_id == cached_id && time(NULL) - cached_at < 60) return cached_pct;
    n = load_guilds(g, MAX_GUILDS);
    i = find_guild(g, n, p->guild_id);
    cached_id = p->guild_id;
    cached_at = time(NULL);
    cached_pct = i < 0 ? 0 : (g[i].treasury / 50000 > 20 ? 20 : g[i].treasury / 50000);
    return cached_pct;
}

static int members(uint32_t id, Player *all, int n)
{
    int i, c = 0;
    for (i = 0; i < n; i++) if (all[i].guild_id == id) c++;
    return c;
}

static void create_guild(void)
{
    Player *p = &g_me;
    Guild g[MAX_GUILDS];
    char name[GNAME_LEN], vis[GNAME_LEN];
    int n, i;
    uint32_t cost = 25000;
    if (p->guild_id) { say("|07You'll have to leave your guild first.\n"); pausekey(); return; }
    if (p->gold < cost) { say("|12A guild charter costs %s gold.|07\n", fmtnum(cost)); pausekey(); return; }
    ask_text("  |07Name your guild |08(3-24 characters)|07: ", name, sizeof name);
    strip_pipes(name, vis, sizeof vis);
    if (strlen(vis) < 3 || strchr(name, '\t')) { say("|12That won't fit on a banner.|07\n"); pausekey(); return; }
    if (!db_lock()) return;
    n = load_guilds(g, MAX_GUILDS);
    for (i = 0; i < n; i++) {
        char other[GNAME_LEN];
        strip_pipes(g[i].name, other, sizeof other);
        if (!strcasecmp(other, vis)) { db_unlock(); say("|12There's already a guild by that name.|07\n"); pausekey(); return; }
    }
    if (n >= MAX_GUILDS) { db_unlock(); say("|12The Guild Hall has no room for another banner.|07\n"); pausekey(); return; }
    {
        uint32_t id = 1;
        for (i = 0; i < n; i++) if (g[i].id >= id) id = g[i].id + 1;
        g[n].id = id;
        snprintf(g[n].name, sizeof g[n].name, "%s", name);
        snprintf(g[n].leader, sizeof g[n].leader, "%.31s", p->name);
        g[n].treasury = 0;
        if (save_guilds(g, n + 1)) {
            p->guild_id = id;
            p->gold -= cost;
        }
    }
    db_unlock();
    if (p->guild_id) {
        say("|10The %s|10 banner is raised in the Guild Hall. You are its leader.|07\n", name);
        news("%s|07 founded the guild |15%s|07.", p->name, name);
        db_save(p);
    }
    pausekey();
}

static void join_guild(Player *all, int na)
{
    Guild g[MAX_GUILDS];
    int n = load_guilds(g, MAX_GUILDS), i;
    long pick;
    if (g_me.guild_id) { say("|07You're already in a guild.\n"); pausekey(); return; }
    if (!n) { say("|07There are no guilds yet. Found one!\n"); pausekey(); return; }
    for (i = 0; i < n; i++) say("  |14%2d|08) |15%-24s|07 |08%d members, led by|07 %s|07\n", i + 1, g[i].name, members(g[i].id, all, na), g[i].leader);
    pick = ask_num("  |15Join which? |08(ENTER for none)|07 ", 1, n);
    if (pick < 1) return;
    g_me.guild_id = g[pick - 1].id;
    db_save(&g_me);
    say("|10You swear the oath of %s|10.|07\n", g[pick - 1].name);
    news("%s|07 joined the guild |15%s|07.", g_me.name, g[pick - 1].name);
    pausekey();
}

static void leave_guild(Player *all, int na)
{
    Guild g[MAX_GUILDS];
    int n, gi, i;
    if (!g_me.guild_id) return;
    if (!yesno("|07Really leave your guild?")) return;
    if (!db_lock()) return;
    n = load_guilds(g, MAX_GUILDS);
    gi = find_guild(g, n, g_me.guild_id);
    if (gi >= 0 && !strcmp(g[gi].leader, g_me.name)) {
        /* pass the banner to the highest-level member left, or disband */
        Player *heir = NULL;
        for (i = 0; i < na; i++)
            if (all[i].guild_id == g_me.guild_id && strcmp(all[i].name, g_me.name) && (!heir || all[i].level > heir->level)) heir = &all[i];
        if (heir) {
            snprintf(g[gi].leader, sizeof g[gi].leader, "%s", heir->name);
            mail_send(heir->name, g_me.name, "I've left %s. You lead the guild now.", g[gi].name);
        } else {
            news("The guild |15%s|07 has disbanded.", g[gi].name);
            g[gi] = g[n - 1];
            n--;
        }
        save_guilds(g, n);
    }
    db_unlock();
    g_me.guild_id = 0;
    db_save(&g_me);
    say("|07You hand back your guild ring.\n");
    pausekey();
}

static void donate(void)
{
    Guild g[MAX_GUILDS];
    int n, gi;
    long long amt;
    char buf[16], *end;
    if (!g_me.gold) { say("|07Your purse is empty.\n"); pausekey(); return; }
    ask_text("  |07Donate how much gold to the treasury? ", buf, sizeof buf);
    amt = strtoll(buf, &end, 10);
    if (end == buf || *end || amt <= 0 || amt > (long long)g_me.gold) { if (buf[0]) say("|12The treasurer frowns.|07\n"); pausekey(); return; }
    if (!db_lock()) return;
    n = load_guilds(g, MAX_GUILDS);
    gi = find_guild(g, n, g_me.guild_id);
    if (gi >= 0) {
        g[gi].treasury = g[gi].treasury + (uint32_t)amt < g[gi].treasury ? 4000000000u : g[gi].treasury + (uint32_t)amt;
        if (save_guilds(g, n)) g_me.gold -= (uint32_t)amt;
    }
    db_unlock();
    db_save(&g_me);
    say("|10The treasurer records your gift.|07\n");
    pausekey();
}

/* under the database lock: only while they're away (an online player's
 * session would overwrite the change) */
static void do_kick(Player *t, void *ctx)
{
    int *done = ctx;
    if (db_is_online(t)) return;
    t->guild_id = 0;
    *done = 1;
}

static void roster(Player *all, int na, const Guild *mine)
{
    int i, c = 0;
    long pick;
    int idx[256];
    say("\n");
    for (i = 0; i < na && c < 256; i++) {
        if (all[i].guild_id != mine->id) continue;
        idx[c++] = i;
        say("  |14%2d|08) |07", c);
        name_padded(all[i].name, 28);
        say(" |08level|15 %2u  |11%s|07%s\n", all[i].level, CLASS_NAME[all[i].cls % CLS_COUNT], !strcmp(all[i].name, mine->leader) ? "  |14(leader)|07" : "");
    }
    if (strcmp(mine->leader, g_me.name) || c < 2) { pausekey(); return; }
    pick = ask_num("  |07As leader you may expel a member. Who? |08(ENTER for no one)|07 ", 1, c);
    if (pick < 1) return;
    {
        Player *t = &all[idx[pick - 1]];
        if (!strcmp(t->name, g_me.name)) { say("|07Use Leave instead.\n"); pausekey(); return; }
        if (db_is_online(t)) { say("|12They're in the realm right now. Try again when they've gone.|07\n"); pausekey(); return; }
        if (yesno("|07Expel them?")) {
            int done = 0;
            if (db_update(t->name, do_kick, &done) && done) {
                mail_send(t->name, g_me.name, "You have been expelled from %s.", mine->name);
                say("|07Done.\n");
            } else say("|12They've just walked into the realm. Try again when they've gone.|07\n");
            pausekey();
        }
    }
}

void guild_hall(void)
{
    place_intro("guilds", "The Guild Hall");
    for (;;) {
        Player *all = NULL;
        int na = db_load_all(&all), n, gi;
        Guild g[MAX_GUILDS];
        char k;
        n = load_guilds(g, MAX_GUILDS);
        gi = find_guild(g, n, g_me.guild_id);
        if (g_me.guild_id && gi < 0) { g_me.guild_id = 0; db_save(&g_me); }   /* disbanded while away */
        cls();
        status_bar();
        header("The Guild Hall");
        say("  |07Banners of every color hang from the rafters of the great hall.\n\n");
        if (gi >= 0) {
            say("  |07You belong to |15%s|07, led by %s|07.\n", g[gi].name, g[gi].leader);
            say("  |07Treasury: |14%s|07 gold -- members earn |15+%u%%|07 gold from monsters.\n\n", fmtnum(g[gi].treasury), guild_bonus_pct(&g_me));
            opt('D', "Donate to the treasury");
            opt('M', "Members");
            opt('L', "Leave the guild");
        } else {
            say("  |07You belong to no guild. Guild members earn extra gold from every monster.\n\n");
            opt('J', "Join a guild");
            opt('C', "Found a guild |08(25,000 gold)|07");
        }
        opt('G', "Guild standings");
        opt('R', "Return to town");
        say("\n |15Your choice|08:|07 ");
        k = getkey(gi >= 0 ? "DMLGR" : "JCGR");
        say("%c\n", k);
        switch (k) {
        case 'R': free(all); return;
        case 'D': donate(); break;
        case 'M': roster(all, na, &g[gi]); break;
        case 'L': leave_guild(all, na); break;
        case 'J': join_guild(all, na); break;
        case 'C': create_guild(); break;
        case 'G': {
            int i, j;
            say("\n  |08%-24s %8s %16s|07\n", "Guild", "Members", "Treasury");
            for (i = 1; i < n; i++)                         /* richest first */
                for (j = i; j > 0 && g[j].treasury > g[j - 1].treasury; j--) { Guild t = g[j]; g[j] = g[j - 1]; g[j - 1] = t; }
            for (i = 0; i < n; i++) say("  |15%-24s|07 %8d %16s\n", g[i].name, members(g[i].id, all, na), fmtnum(g[i].treasury));
            if (!n) say("  |08No guilds yet.|07\n");
            pausekey();
            break;
        }
        }
        free(all);
    }
}
