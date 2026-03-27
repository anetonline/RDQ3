#include "../include/rdq3.h"

#define QUEST_FILE DATA_DIR "/quests.dat"

typedef struct {
    char player_name[PLAYER_NAME_LEN];
    uint32_t stage;
    uint32_t progress;
    uint32_t branch;
} QuestRecordLocal;

static int load_q_local(QuestRecordLocal *buf, int max) {
    FILE *fp = fopen(QUEST_FILE, "rb");
    int n = 0;
    if (!fp) return 0;
    while (n < max && fread(&buf[n], sizeof(QuestRecordLocal), 1, fp) == 1) n++;
    fclose(fp);
    return n;
}

static uint32_t player_branch(Player *p) {
    QuestRecordLocal recs[512];
    int n = load_q_local(recs, 512);
    for (int i = 0; i < n; ++i) {
        if (strcasecmp(recs[i].player_name, p->name) == 0)
            return recs[i].branch;
    }
    return 0;
}

uint32_t rdq3_branch_attack_bonus(Player *p) {
    switch (player_branch(p)) {
        case 1: return 2 + p->level / 4; /* War Path */
        case 2: return 1 + p->agi / 5;   /* Shadow Path */
        case 3: return 1 + p->intel / 5; /* Arcane Path */
        default: return 0;
    }
}

uint32_t rdq3_branch_defense_bonus(Player *p) {
    switch (player_branch(p)) {
        case 1: return 2 + p->level / 5;
        case 2: return 1 + p->agi / 6;
        case 3: return 1 + p->intel / 7;
        default: return 0;
    }
}

uint32_t rdq3_branch_heal_bonus(Player *p) {
    switch (player_branch(p)) {
        case 1: return 2;
        case 2: return 3;
        case 3: return 5;
        default: return 0;
    }
}

void rdq3_show_branch_status(Door32 *door, Player *p) {
    uint32_t b = player_branch(p);
    const char *name = "Unchosen";
    if (b == 1) name = "War Path";
    else if (b == 2) name = "Shadow Path";
    else if (b == 3) name = "Arcane Path";

    rdq3_box_title(door, "Branch Status");
    doutf(door,
        "Branch: %s\n"
        "Attack Bonus : %u\n"
        "Defense Bonus: %u\n"
        "Heal Bonus   : %u\n",
        name,
        rdq3_branch_attack_bonus(p),
        rdq3_branch_defense_bonus(p),
        rdq3_branch_heal_bonus(p));
    pause_enter();
}
