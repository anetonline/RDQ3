#include "../include/rdq3.h"

static const char *mail_path(void) {
    return DATA_DIR "/mail.txt";
}

static const char *trade_path(void) {
    return DATA_DIR "/trade_routes.txt";
}

static const char *progress_path(void) {
    return DATA_DIR "/progress.txt";
}

static void append_line(const char *path, const char *line) {
    FILE *fp = fopen(path, "a");
    if (!fp) return;
    fprintf(fp, "%s\n", line);
    fclose(fp);
}

static void show_file_or_empty(Door32 *door, const char *path, const char *empty_msg) {
    FILE *fp = fopen(path, "r");
    if (!fp) {
        dout(door, empty_msg);
        return;
    }
    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        dout(door, line);
    }
    fclose(fp);
}

static void write_progress_snapshot(Player *p) {
    FILE *fp = fopen(progress_path(), "w");
    if (!fp) return;

    fprintf(fp, "Player: %s\n", p->name);
    fprintf(fp, "Class: %s\n", p->class_name);
    fprintf(fp, "Level: %u\n", p->level);
    fprintf(fp, "Experience: %u\n", p->exp);
    fprintf(fp, "Gold on hand: %u\n", p->gold);
    fprintf(fp, "Gold in bank: %u\n", p->bank_gold);
    fprintf(fp, "HP: %u/%u\n", p->hp, p->max_hp);
    fprintf(fp, "Strength: %u\n", p->str);
    fprintf(fp, "Agility: %u\n", p->agi);
    fprintf(fp, "Intellect: %u\n", p->intel);
    fprintf(fp, "Wins: %u\n", p->wins);
    fprintf(fp, "Losses: %u\n", p->losses);
    fprintf(fp, "Jousts: %u\n", p->jousts);
    fprintf(fp, "Guild ID: %u\n", p->guild_id);
    fprintf(fp, "Dragon ID: %u\n", p->dragon_id);
    fprintf(fp, "Dungeon Depth: %u\n", p->dungeon_depth);
    fprintf(fp, "Achievements Mask: %u\n", p->achievements);
    fclose(fp);
}

static void send_local_mail(Door32 *door, Player *p) {
    char target[PLAYER_NAME_LEN];
    char msg[160];
    ask_string("To player: ", target, sizeof(target));
    ask_string("Message: ", msg, sizeof(msg));
    if (!target[0] || !msg[0]) {
        dout(door, "Cancelled.\n");
        pause_enter();
        return;
    }
    char line[512];
    snprintf(line, sizeof(line), "TO:%s FROM:%s@%s MSG:%s", target, p->name, p->bbs_name, msg);
    append_line(mail_path(), line);
    dout(door, "Mail posted to local mail log.\n");
    pause_enter();
}

static void post_trade_route(Door32 *door, Player *p) {
    static const char *routes[] = {
        "River Spice Run",
        "Northern Iron Road",
        "Emerald Silk Circuit",
        "Desert Salt Line",
        "Timber Coast Exchange"
    };
    const char *route = routes[roll(0, 4)];
    uint32_t stake = (uint32_t)roll(75, 200);
    char line[256];

    if (p->gold < stake) {
        doutf(door, "You need %u gold to finance this route.\n", stake);
        pause_enter();
        return;
    }

    p->gold -= stake;
    if (roll(1, 100) <= 68) {
        uint32_t profit = stake + (uint32_t)roll(40, 180);
        p->gold += profit;
        snprintf(line, sizeof(line), "%s completed %s for a return of %u gold", p->name, route, profit);
        doutf(door, "Route succeeded: %s. Return %u gold.\n", route, profit);
    } else {
        snprintf(line, sizeof(line), "%s lost cargo on %s worth %u gold", p->name, route, stake);
        doutf(door, "Route failed: %s. Cargo lost.\n", route);
    }

    append_line(trade_path(), line);
    save_player(p);
    pause_enter();
}

