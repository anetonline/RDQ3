#include "../include/rdq3.h"

static const char *combat_log_path(void) {
    return DATA_DIR "/combat_log.txt";
}

static void append_combat_log(const char *line) {
    FILE *fp = fopen(combat_log_path(), "a");
    if (!fp) return;
    fprintf(fp, "%s\n", line);
    fclose(fp);
}

static int battle_menu(Door32 *door, Player *p, const char *enemy, int enemy_hp, int enemy_max) {
    char buf[32];
    rdq3_section_title(door, "Combat");
    rdq3_info_line(door, "Enemy: ", enemy);
    rdq3_color(door, "1;34");
    doutf(door, "Enemy HP: ");
    rdq3_color(door, "1;37");
    doutf(door, "%d/%d\n", enemy_hp, enemy_max);
    rdq3_color(door, "1;34");
    doutf(door, "Your HP : ");
    rdq3_color(door, "1;37");
    doutf(door, "%u/%u\n", p->hp, p->max_hp);
    rdq3_color(door, "1;34");
    doutf(door, "Gold    : ");
    rdq3_color(door, "1;37");
    doutf(door, "%u\n", p->gold);
    rdq3_reset(door);
    rdq3_menu_item(door, 1, "Attack");
    rdq3_menu_item(door, 2, "Special");
    rdq3_menu_item(door, 3, "Heal");
    rdq3_menu_item(door, 4, "Item");
    rdq3_menu_item(door, 5, "Run Away");
    rdq3_menu_prompt(door);
    dinput(door, buf, sizeof(buf));
    return atoi(buf);
}

static uint32_t do_special_attack(Door32 *door, Player *p, const char *enemy) {
    char buf[32];

    rdq3_section_title(door, "Special Actions");
    rdq3_info_line(door, "Class: ", p->class_name);
    rdq3_menu_item(door, 1, "Class Skill");
    {
        char line[64];
        snprintf(line, sizeof(line), "Branch Ability (%u gold)", rdq3_branch_active_cost(p));
        rdq3_menu_item(door, 2, line);
    }
    rdq3_menu_item(door, 3, "Precision Strike (40 gold)");
    rdq3_menu_item(door, 4, "Back");
    rdq3_menu_prompt(door);
    dinput(door, buf, sizeof(buf));

    switch (atoi(buf)) {
        case 1:
            return rdq3_class_special_damage(door, p, enemy);
        case 2:
            return rdq3_branch_active_damage(door, p, enemy);
        case 3:
            if (p->gold < 40) {
                rdq3_warn(door, "Not enough gold for Precision Strike.");
                return 0;
            }
            p->gold -= 40;
            save_player(p);
            {
                uint32_t dmg = (uint32_t)(roll(5, 12) + p->level + rdq3_weapon_bonus(p));
                rdq3_notice(door, "Precision Strike lands!");
                doutf(door, "You carve into %s for %u damage!\n", enemy, dmg);
                return dmg;
            }
        default:
            return 0;
    }
}

static int do_heal_action(Door32 *door, Player *p) {
    uint32_t cost = 30;
    uint32_t amt = (uint32_t)(roll(8, 18) + p->intel / 2 + rdq3_class_heal_bonus(p) + rdq3_branch_heal_bonus(p));
    if (p->gold < cost) {
        rdq3_warn(door, "Not enough gold to buy a quick heal.");
        return 0;
    }
    p->gold -= cost;
    p->hp += amt;
    if (p->hp > p->max_hp) p->hp = p->max_hp;
    doutf(door, "You patch yourself up for %u HP.\n", amt);
    save_player(p);
    return 1;
}

static int try_run_away(Door32 *door, Player *p, const char *enemy) {
    int odds = 35 + (int)p->agi * 2;
    if (odds > 85) odds = 85;
    if (roll(1, 100) <= odds) {
        doutf(door, "You escape from %s!\n", enemy);
        return 1;
    }
    doutf(door, "You fail to escape from %s!\n", enemy);
    return 0;
}

int rdq3_combat_encounter(Door32 *door,
                          Player *p,
                          const char *enemy,
                          uint32_t enemy_hp_start,
                          uint32_t enemy_attack_bonus,
                          uint32_t win_gold,
                          uint32_t win_exp,
                          uint32_t achievement_flag) {
    int enemy_hp = (int)enemy_hp_start;
    int enemy_max = (int)enemy_hp_start;

    rdq3_show_screen("hunt");

    while (enemy_hp > 0 && p->hp > 0) {
        int action = battle_menu(door, p, enemy, enemy_hp, enemy_max);
        uint32_t pdmg = 0;

        if (action == 1) {
            pdmg = rdq3_player_attack(p) + rdq3_weapon_bonus(p) + rdq3_branch_attack_bonus(p);
            doutf(door, "You attack %s for %u damage.\n", enemy, pdmg);
        } else if (action == 2) {
            pdmg = do_special_attack(door, p, enemy);
            if (pdmg == 0) continue;
        } else if (action == 3) {
            do_heal_action(door, p);
        } else if (action == 4) {
            char ibuf[32];
            rdq3_section_title(door, "Use Item");
            {
                char line[64];
                snprintf(line, sizeof(line), "Potion (%u)", rdq3_potion_count(p));
                rdq3_menu_item(door, 1, line);
                snprintf(line, sizeof(line), "Elixir (%u)", rdq3_elixir_count(p));
                rdq3_menu_item(door, 2, line);
                snprintf(line, sizeof(line), "Bomb (%u)", rdq3_bomb_count(p));
                rdq3_menu_item(door, 3, line);
            }
            rdq3_menu_item(door, 4, "Back");
            rdq3_menu_prompt(door);
            dinput(door, ibuf, sizeof(ibuf));
            switch (atoi(ibuf)) {
                case 1:
                    rdq3_use_potion(door, p);
                    break;
                case 2:
                    rdq3_use_elixir(door, p);
                    break;
                case 3: {
                    uint32_t bdmg = 0;
                    if (rdq3_use_bomb(door, p, &bdmg))
                        enemy_hp -= (int)bdmg;
                    break;
                }
                default:
                    break;
            }
            if (enemy_hp <= 0) break;
        } else if (action == 5) {
            if (try_run_away(door, p, enemy)) {
                append_combat_log("Player fled from combat.");
                pause_enter();
                return 0;
            }
        } else {
            rdq3_warn(door, "Invalid combat option.");
            continue;
        }

        enemy_hp -= (int)pdmg;
        if (enemy_hp <= 0) break;

        {
            uint32_t edmg = rdq3_monster_attack((uint32_t)enemy_attack_bonus + p->level / 2);
            uint32_t mit = rdq3_armor_bonus(p) + rdq3_branch_defense_bonus(p);
            if (edmg > mit) edmg -= mit;
            else edmg = 1;
            p->hp = p->hp > edmg ? p->hp - edmg : 0;
            doutf(door, "%s hits you for %u damage.\n", enemy, edmg);
        }
    }

    if (p->hp > 0 && enemy_hp <= 0) {
        char line[256];
        p->achievements |= achievement_flag;
        rdq3_apply_victory(door, p, win_gold, win_exp);
        rdq3_award_random_loot(door, p, (int)(win_exp / 40));
        snprintf(line, sizeof(line), "%s defeated %s for %u gold and %u exp", p->name, enemy, win_gold, win_exp);
        append_combat_log(line);
        pause_enter();
        return 1;
    }

    if (p->hp == 0) {
        char line[256];
        rdq3_apply_defeat(door, p);
        snprintf(line, sizeof(line), "%s was defeated by %s", p->name, enemy);
        append_combat_log(line);
        pause_enter();
        return -1;
    }

    save_player(p);
    pause_enter();
    return 0;
}

void do_combat_log(Door32 *door) {
    FILE *fp = fopen(combat_log_path(), "r");
    if (!fp) {
        rdq3_warn(door, "No combat log yet.");
        pause_enter();
        return;
    }
    rdq3_section_title(door, "Combat Log");
    {
        char line[256];
        while (fgets(line, sizeof(line), fp))
            dout(door, line);
    }
    fclose(fp);
    pause_enter();
}
