#include "../include/rdq3.h"

static uint32_t exp_to_next(uint32_t level) {
    return 120 + level * 75 + (level * level * 10);
}

void rdq3_check_level_up(Door32 *door, Player *p) {
    while (p->exp >= exp_to_next(p->level)) {
        p->exp -= exp_to_next(p->level);
        p->level++;

        p->max_hp += 5 + roll(1,4);
        p->hp = p->max_hp;

        p->str += roll(0,1);
        p->agi += roll(0,1);
        p->intel += roll(0,1);

        doutf(door,"\n*** LEVEL UP! You are now level %u ***\n",p->level);

        if (p->level == 5) p->achievements |= 0x100;
        if (p->level == 10) p->achievements |= 0x200;
        if (p->level == 20) p->achievements |= 0x400;
    }

    save_player(p);
}

uint32_t rdq3_monster_attack(uint32_t level) {
    return roll(2, 6 + level);
}

uint32_t rdq3_player_attack(Player *p) {
    return roll(2, 6 + p->str) + p->level;
}

void rdq3_apply_victory(Door32 *door, Player *p, uint32_t gold, uint32_t exp) {
    p->gold += gold;
    p->exp += exp;
    p->wins++;

    doutf(door,"Victory! +%u gold +%u exp\n",gold,exp);

    rdq3_check_level_up(door,p);
    save_player(p);
}

void rdq3_apply_defeat(Door32 *door, Player *p) {
    p->losses++;
    p->hp = p->max_hp / 2;

    dout(door,"You are defeated and retreat to safety.\n");

    save_player(p);
}
