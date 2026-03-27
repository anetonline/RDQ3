#include "../include/rdq3.h"

static int simple_battle_menu(Door32 *door,
                              const char *title,
                              const char *enemy,
                              uint32_t php,
                              uint32_t pmax,
                              int ehp,
                              int emax,
                              uint32_t gold) {
    char buf[32];
    doutf(door,
        "\n============= %s =============\n"
        "Enemy   : %s\n"
        "Enemy HP: %d/%d\n"
        "Your HP : %u/%u\n"
        "Gold    : %u\n"
        "--------------------------------------\n"
        "1) Attack\n"
        "2) Special\n"
        "3) Heal\n"
        "4) Defensive Stance\n"
        "5) Run Away\n> ",
        title, enemy, ehp, emax, php, pmax, gold);
    dinput(door, buf, sizeof(buf));
    return atoi(buf);
}

static uint32_t do_special_generic(Door32 *door, Player *p, const char *enemy, const char *label) {
    uint32_t cost = 35 + p->level * 2;
    if (p->gold < cost) {
        dout(door, "Not enough gold for a special technique.\n");
        return 0;
    }
    p->gold -= cost;
    uint32_t dmg = (uint32_t)(roll(6, 14) + p->level + p->str + (p->intel / 2));
    doutf(door, "%s! You devastate %s for %u damage.\n", label, enemy, dmg);
    save_player(p);
    return dmg;
}

static int try_escape_generic(Door32 *door, Player *p, const char *enemy, int bonus) {
    int odds = 30 + (int)p->agi * 2 + bonus;
    if (odds > 90) odds = 90;
    if (roll(1, 100) <= odds) {
        doutf(door, "You escape from %s!\n", enemy);
        return 1;
    }
    doutf(door, "You fail to escape from %s!\n", enemy);
    return 0;
}

static void quick_heal_generic(Door32 *door, Player *p, int scale) {
    uint32_t cost = (uint32_t)(25 + scale * 5);
    uint32_t heal = (uint32_t)(roll(8, 16) + p->intel / 2 + scale * 2);
    if (p->gold < cost) {
        dout(door, "Not enough gold to heal.\n");
        return;
    }
    p->gold -= cost;
    p->hp += heal;
    if (p->hp > p->max_hp) p->hp = p->max_hp;
    doutf(door, "You recover %u HP.\n", heal);
    save_player(p);
}

void do_joust(Door32 *door, Player *p) {
    rdq3_show_screen("joust");
    char buf[32];

    for (;;) {
        doutf(door,
            "\n--- Jousting Arena ---\n"
            "1) Enter a standard joust\n"
            "2) Enter a champion joust\n"
            "3) Back\n> ");
        dinput(door, buf, sizeof(buf));
        int ch = atoi(buf);
        if (ch == 3) return;
        if (ch != 1 && ch != 2) continue;

        if (!rdq3_use_turn(p)) {
            dout(door, "You are out of turns for today.\n");
            pause_enter();
            continue;
        }

        const char *enemy = (ch == 1) ? "Arena Knight" : "Champion Lancer";
        int enemy_hp = (ch == 1) ? (22 + (int)p->level * 3) : (34 + (int)p->level * 5);
        int enemy_max = enemy_hp;
        int defend = 0;

        while (enemy_hp > 0 && p->hp > 0) {
            int act = simple_battle_menu(door, "JOUST", enemy, p->hp, p->max_hp, enemy_hp, enemy_max, p->gold);
            uint32_t dmg = 0;
            if (act == 1) {
                dmg = (uint32_t)(roll(4, 10) + p->agi + p->level);
                doutf(door, "You slam forward for %u damage.\n", dmg);
            } else if (act == 2) {
                dmg = do_special_generic(door, p, enemy, "Mounted power charge");
                if (!dmg) continue;
            } else if (act == 3) {
                quick_heal_generic(door, p, ch);
            } else if (act == 4) {
                defend = 1;
                dout(door, "You brace for impact.\n");
            } else if (act == 5) {
                if (try_escape_generic(door, p, enemy, 10)) {
                    pause_enter();
                    return;
                }
            } else {
                continue;
            }

            enemy_hp -= (int)dmg;
            if (enemy_hp <= 0) break;

            uint32_t edmg = (uint32_t)(roll(3, 9) + p->level + (ch == 2 ? 4 : 1));
            if (defend) edmg /= 2;
            p->hp = p->hp > edmg ? p->hp - edmg : 0;
            defend = 0;
            doutf(door, "%s crashes into you for %u damage.\n", enemy, edmg);
        }

        p->jousts++;
        if (p->hp > 0 && enemy_hp <= 0) {
            uint32_t prize = (uint32_t)((ch == 1 ? 80 : 160) + p->level * (ch == 1 ? 10 : 18));
            uint32_t exp = (uint32_t)((ch == 1 ? 45 : 90) + p->level * (ch == 1 ? 6 : 12));
            rdq3_apply_victory(door, p, prize, exp);
            if (roll(1,100) <= 25) rdq3_rare_drop(door, p);
            doutf(door, "You win the joust! Prize: %u gold\n", prize);
        } else if (p->hp == 0) {
            rdq3_apply_defeat(door, p);
        }
        pause_enter();
    }
}

void do_boss_fight_menu(Door32 *door, Player *p) {
    rdq3_show_screen("boss");
    if (!rdq3_use_turn(p)) {
        dout(door, "You are out of turns for today.\n");
        pause_enter();
        return;
    }

    const char *enemy = "Dungeon Boss";
    int enemy_hp = 50 + (int)p->level * 8;
    int enemy_max = enemy_hp;
    int defend = 0;

    while (enemy_hp > 0 && p->hp > 0) {
        int act = simple_battle_menu(door, "BOSS BATTLE", enemy, p->hp, p->max_hp, enemy_hp, enemy_max, p->gold);
        uint32_t dmg = 0;
        if (act == 1) {
            dmg = rdq3_player_attack(p) + (uint32_t)roll(0, 4);
            doutf(door, "You strike the boss for %u damage.\n", dmg);
        } else if (act == 2) {
            dmg = do_special_generic(door, p, enemy, "Ultimate technique");
            if (!dmg) continue;
        } else if (act == 3) {
            quick_heal_generic(door, p, 3);
        } else if (act == 4) {
            defend = 1;
            dout(door, "You take a defensive stance.\n");
        } else if (act == 5) {
            if (try_escape_generic(door, p, enemy, -20)) {
                pause_enter();
                return;
            }
        } else {
            continue;
        }

        enemy_hp -= (int)dmg;
        if (enemy_hp <= 0) break;

        uint32_t edmg = (uint32_t)(roll(5, 14) + p->level * 2);
        if (defend) edmg /= 2;
        p->hp = p->hp > edmg ? p->hp - edmg : 0;
        defend = 0;
        doutf(door, "The boss smashes you for %u damage.\n", edmg);
    }

    if (p->hp > 0 && enemy_hp <= 0) {
        uint32_t gold = 250 + p->level * 25;
        uint32_t exp = 180 + p->level * 35;
        p->achievements |= 0x80;
        rdq3_apply_victory(door, p, gold, exp);
        rdq3_rare_drop(door, p);
        doutf(door, "Boss defeated! +%u gold +%u exp\n", gold, exp);
    } else if (p->hp == 0) {
        rdq3_apply_defeat(door, p);
    }
    pause_enter();
}

void do_pvp_duel_menu(Door32 *door, Player *p, Player *foe) {
    rdq3_show_screen("pvp");
    int foe_hp = (int)foe->hp;
    int foe_max = foe_hp;
    int defend = 0;

    while (foe_hp > 0 && p->hp > 0) {
        int act = simple_battle_menu(door, "PVP DUEL", foe->name, p->hp, p->max_hp, foe_hp, foe_max, p->gold);
        uint32_t dmg = 0;
        if (act == 1) {
            dmg = rdq3_player_attack(p);
            doutf(door, "You hit %s for %u damage.\n", foe->name, dmg);
        } else if (act == 2) {
            dmg = do_special_generic(door, p, foe->name, "Finishing technique");
            if (!dmg) continue;
        } else if (act == 3) {
            quick_heal_generic(door, p, 2);
        } else if (act == 4) {
            defend = 1;
            dout(door, "You guard carefully.\n");
        } else if (act == 5) {
            if (try_escape_generic(door, p, foe->name, 5)) {
                pause_enter();
                return;
            }
        } else {
            continue;
        }

        foe_hp -= (int)dmg;
        if (foe_hp <= 0) break;

        uint32_t edmg = rdq3_player_attack(foe);
        if (defend) edmg /= 2;
        p->hp = p->hp > edmg ? p->hp - edmg : 0;
        defend = 0;
        doutf(door, "%s hits you for %u damage.\n", foe->name, edmg);
    }

    if (p->hp > 0 && foe_hp <= 0) {
        uint32_t prize = foe->gold > 100 ? 100 : foe->gold;
        p->gold += prize;
        if (foe->gold >= prize) foe->gold -= prize;
        p->wins++;
        foe->losses++;
        save_player(p);
        save_player(foe);
        doutf(door, "You defeat %s and take %u gold!\n", foe->name, prize);
    } else if (p->hp == 0) {
        uint32_t prize = p->gold > 100 ? 100 : p->gold;
        if (p->gold >= prize) p->gold -= prize;
        foe->gold += prize;
        p->losses++;
        foe->wins++;
        save_player(p);
        save_player(foe);
        doutf(door, "%s defeats you and takes %u gold!\n", foe->name, prize);
    }
    pause_enter();
}

void do_dragon_battle_menu(Door32 *door, Player *p, Dragon *d, uint32_t didx) {
    rdq3_show_screen("dragons");
    if (!rdq3_use_turn(p)) {
        dout(door, "You are out of turns for today.\n");
        pause_enter();
        return;
    }

    const char *enemy = "Rival Drake";
    int enemy_hp = 24 + (int)d->level * 7;
    int enemy_max = enemy_hp;
    int defend = 0;

    while (enemy_hp > 0) {
        char buf[32];
        doutf(door,
            "\n=========== DRAGON BATTLE ===========\n"
            "Your Dragon : %s\n"
            "Dragon L/P  : %u / %u\n"
            "Enemy       : %s\n"
            "Enemy HP    : %d/%d\n"
            "1) Claw Attack\n"
            "2) Flame Breath\n"
            "3) Regroup\n"
            "4) Defensive Wing Guard\n"
            "5) Retreat\n> ",
            d->name, d->level, d->power, enemy, enemy_hp, enemy_max);
        dinput(door, buf, sizeof(buf));
        int act = atoi(buf);
        uint32_t dmg = 0;

        if (act == 1) {
            dmg = (uint32_t)(roll(4, 10) + d->power + d->level);
            doutf(door, "%s slashes for %u damage!\n", d->name, dmg);
        } else if (act == 2) {
            if (p->gold < 30) {
                dout(door, "You need 30 gold worth of reagents for flame breath.\n");
                continue;
            }
            p->gold -= 30;
            dmg = (uint32_t)(roll(8, 16) + d->power + d->level);
            doutf(door, "%s breathes fire for %u damage!\n", d->name, dmg);
            save_player(p);
        } else if (act == 3) {
            if (d->mood < 20) d->mood += 1;
            dout(door, "Your dragon regroups and steadies itself.\n");
        } else if (act == 4) {
            defend = 1;
            dout(door, "Your dragon shields itself with its wings.\n");
        } else if (act == 5) {
            if (roll(1,100) <= 55) {
                dout(door, "Your dragon retreats successfully.\n");
                save_dragon(d, didx);
                pause_enter();
                return;
            }
            dout(door, "Retreat failed!\n");
        } else {
            continue;
        }

        enemy_hp -= (int)dmg;
        if (enemy_hp <= 0) break;

        uint32_t edmg = (uint32_t)(roll(3, 10) + d->level);
        if (defend) edmg /= 2;
        if (d->mood > edmg) d->mood -= edmg / 2;
        d->hunger += 1;
        defend = 0;
        doutf(door, "The rival drake counters fiercely for %u pressure!\n", edmg);
    }

    if (enemy_hp <= 0) {
        d->level += 1;
        d->power += 1;
        d->mood += 2;
        if (d->mood > 20) d->mood = 20;
        p->gold += 120 + d->level * 15;
        save_player(p);
        save_dragon(d, didx);
        dout(door, "Your dragon wins the battle and grows stronger!\n");
    }
    pause_enter();
}
