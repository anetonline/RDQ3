#include "../include/rdq3.h"

#define QUEST_FILE DATA_DIR "/quests.dat"

typedef struct {
    char player_name[PLAYER_NAME_LEN];
    uint32_t stage;
    uint32_t progress;
    uint32_t branch;
} QuestRecord;

static int load_quests(QuestRecord *buf, int max) {
    FILE *fp = fopen(QUEST_FILE, "rb");
    int n = 0;
    if (!fp) return 0;
    while (n < max && fread(&buf[n], sizeof(QuestRecord), 1, fp) == 1) n++;
    fclose(fp);
    return n;
}

static void save_quests(QuestRecord *buf, int n) {
    FILE *fp = fopen(QUEST_FILE, "wb");
    if (!fp) return;
    fwrite(buf, sizeof(QuestRecord), (size_t)n, fp);
    fclose(fp);
}

static QuestRecord get_quest(Player *p) {
    QuestRecord recs[512];
    int n = load_quests(recs, 512);
    QuestRecord q;
    int i;
    for (i = 0; i < n; ++i) {
        if (strcasecmp(recs[i].player_name, p->name) == 0)
            return recs[i];
    }
    memset(&q, 0, sizeof(q));
    snprintf(q.player_name, sizeof(q.player_name), "%s", p->name);
    q.stage = 1;
    q.progress = 0;
    q.branch = 0;
    return q;
}

static void put_quest(Player *p, const QuestRecord *q) {
    QuestRecord recs[512];
    int n = load_quests(recs, 512);
    int i;
    for (i = 0; i < n; ++i) {
        if (strcasecmp(recs[i].player_name, p->name) == 0) {
            recs[i] = *q;
            save_quests(recs, n);
            return;
        }
    }
    if (n < 512) {
        recs[n] = *q;
        n++;
        save_quests(recs, n);
    }
}

static const char *branch_name(uint32_t b) {
    switch (b) {
        case 1: return "War Path";
        case 2: return "Shadow Path";
        case 3: return "Arcane Path";
        default: return "Unchosen";
    }
}

void rdq3_choose_class_branch(Door32 *door, Player *p) {
    QuestRecord q = get_quest(p);
    char buf[32];
    if (q.branch) {
        doutf(door, "You already chose: %s\n", branch_name(q.branch));
        pause_enter();
        return;
    }
    rdq3_box_title(door, "Class Branch");
    doutf(door,
        "Class: %s\n"
        "1) War Path\n"
        "2) Shadow Path\n"
        "3) Arcane Path\n",
        p->class_name);
    rdq3_menu_prompt(door);
    dinput(door, buf, sizeof(buf));
    switch (atoi(buf)) {
        case 1: q.branch = 1; p->str += 2; p->max_hp += 5; break;
        case 2: q.branch = 2; p->agi += 2; break;
        case 3: q.branch = 3; p->intel += 2; break;
        default: return;
    }
    p->hp = p->max_hp;
    put_quest(p, &q);
    save_player(p);
    doutf(door, "You embrace the %s.\n", branch_name(q.branch));
    pause_enter();
}

static void quest_stage_one(Door32 *door, Player *p, QuestRecord *q) {
    if (!rdq3_use_turn(p)) {
        dout(door, "You are out of turns for today.\n");
        pause_enter();
        return;
    }
    q->progress++;
    if (q->progress >= 3) {
        q->stage = 2;
        q->progress = 0;
        p->gold += 150;
        p->exp += 100;
        if (p->guild_id) p->bank_gold += 25;
        rdq3_check_level_up(door, p);
        dout(door, "Quest complete: The Missing Caravan. Reward: 150 gold, 100 exp\n");
    } else {
        doutf(door, "You investigate caravan clues. Progress: %u/3\n", q->progress);
    }
    save_player(p);
}

static void quest_stage_two(Door32 *door, Player *p, QuestRecord *q) {
    if (!rdq3_use_turn(p)) {
        dout(door, "You are out of turns for today.\n");
        pause_enter();
        return;
    }
    q->progress++;
    if (q->progress >= 2) {
        q->stage = 3;
        q->progress = 0;
        p->gold += 250;
        p->exp += 180;
        rdq3_award_random_loot(door, p, 4);
        if (p->dragon_id) p->gold += 50;
        rdq3_check_level_up(door, p);
        dout(door, "Quest complete: Shrine of Ash. Reward: 250 gold, 180 exp\n");
    } else {
        doutf(door, "You cleanse the shrine. Progress: %u/2\n", q->progress);
    }
    save_player(p);
}

static void quest_stage_three(Door32 *door, Player *p, QuestRecord *q) {
    if (!rdq3_use_turn(p)) {
        dout(door, "You are out of turns for today.\n");
        pause_enter();
        return;
    }
    q->progress++;
    if (q->progress >= 4) {
        q->stage = 4;
        q->progress = 0;
        p->gold += 400;
        p->exp += 300;
        rdq3_rare_drop(door, p);
        if (p->guild_id) p->bank_gold += 75;
        if (p->dragon_id) p->gold += 100;
        rdq3_check_level_up(door, p);
        dout(door, "Quest complete: Siege of the Black Gate. Reward granted.\n");
    } else {
        doutf(door, "You fight the siege battle. Progress: %u/4\n", q->progress);
    }
    save_player(p);
}

void do_quest_board(Door32 *door, Player *p) {
    QuestRecord q = get_quest(p);
    char buf[32];
    for (;;) {
        rdq3_show_screen("world");
        rdq3_box_title(door, "Quest Board");
        doutf(door,
            "Quest Stage : %u\n"
            "Progress    : %u\n"
            "Branch      : %s\n"
            "1) Take next quest step\n"
            "2) Choose class branch\n"
            "3) Show branch status\n"
            "4) Back\n",
            q.stage, q.progress, branch_name(q.branch));
        rdq3_menu_prompt(door);
        dinput(door, buf, sizeof(buf));
        switch (atoi(buf)) {
            case 1:
                if (q.stage == 1) quest_stage_one(door, p, &q);
                else if (q.stage == 2) quest_stage_two(door, p, &q);
                else if (q.stage == 3) quest_stage_three(door, p, &q);
                else dout(door, "No further quest stages yet.\n");
                put_quest(p, &q);
                pause_enter();
                break;
            case 2:
                rdq3_choose_class_branch(door, p);
                q = get_quest(p);
                break;
            case 3:
                rdq3_show_branch_status(door, p);
                break;
            case 4:
                return;
        }
    }
}
