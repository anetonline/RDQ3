#include "../include/rdq3.h"

#define QUEST_FILE DATA_DIR "/quests.dat"

typedef struct {
    char player_name[PLAYER_NAME_LEN];
    uint32_t stage;
    uint32_t progress;
    uint32_t branch;
} QuestBranchRec;

static int load_branch_quests(QuestBranchRec *buf, int max) {
    FILE *fp = fopen(QUEST_FILE, "rb");
    int n = 0;
    if (!fp) return 0;
    while (n < max && fread(&buf[n], sizeof(QuestBranchRec), 1, fp) == 1) n++;
    fclose(fp);
    return n;
}

static uint32_t get_branch(Player *p) {
    QuestBranchRec recs[512];
    int n = load_branch_quests(recs, 512);
    for (int i = 0; i < n; ++i)
        if (strcasecmp(recs[i].player_name, p->name) == 0)
            return recs[i].branch;
    return 0;
}

const char *rdq3_branch_name(Player *p) {
    switch (get_branch(p)) {
        case 1: return "War Path";
        case 2: return "Shadow Path";
        case 3: return "Arcane Path";
        default: return "Unchosen";
    }
}

uint32_t rdq3_branch_active_cost(Player *p) {
    switch (get_branch(p)) {
        case 1: return 45;
        case 2: return 40;
        case 3: return 50;
        default: return 35;
    }
}

uint32_t rdq3_branch_active_damage(Door32 *door, Player *p, const char *enemy) {
    uint32_t cost = rdq3_branch_active_cost(p);
    uint32_t dmg = 0;
    uint32_t branch = get_branch(p);

    if (p->gold < cost) {
        dout(door, "Not enough gold to use your branch ability.\n");
        return 0;
    }

    p->gold -= cost;

    if (branch == 1) {
        dmg = (uint32_t)(roll(10, 22) + p->str + p->level + rdq3_weapon_bonus(p));
        doutf(door, "Siegebreaker crushes %s for %u damage!\n", enemy, dmg);
    } else if (branch == 2) {
        dmg = (uint32_t)(roll(8, 20) + p->agi + p->level + rdq3_weapon_bonus(p));
        doutf(door, "Night Veil tears through %s for %u damage!\n", enemy, dmg);
    } else if (branch == 3) {
        dmg = (uint32_t)(roll(12, 24) + p->intel + p->level + rdq3_charm_bonus(p));
        doutf(door, "Starfire engulfs %s for %u damage!\n", enemy, dmg);
    } else {
        dmg = (uint32_t)(roll(6, 14) + p->level);
        doutf(door, "You lash out at %s for %u damage!\n", enemy, dmg);
    }

    save_player(p);
    return dmg;
}

int rdq3_branch_world_unlock(Player *p) {
    return get_branch(p) != 0;
}

int rdq3_branch_dragon_unlock(Player *p) {
    return get_branch(p) == 1 || get_branch(p) == 3;
}

int rdq3_branch_guild_unlock(Player *p) {
    return get_branch(p) == 1 || get_branch(p) == 2;
}
