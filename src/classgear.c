#include "../include/rdq3.h"

#define GEAR_FILE DATA_DIR "/gear.dat"

typedef struct {
    char player_name[PLAYER_NAME_LEN];
    uint32_t weapon;
    uint32_t armor;
    uint32_t charm;
} GearRecord;

static int load_gear_records(GearRecord *buf, int max) {
    FILE *fp = fopen(GEAR_FILE, "rb");
    if (!fp) return 0;
    int n = 0;
    while (n < max && fread(&buf[n], sizeof(GearRecord), 1, fp) == 1) n++;
    fclose(fp);
    return n;
}

static void save_gear_records(GearRecord *buf, int n) {
    FILE *fp = fopen(GEAR_FILE, "wb");
    if (!fp) return;
    fwrite(buf, sizeof(GearRecord), (size_t)n, fp);
    fclose(fp);
}

static GearRecord get_or_create_gear(Player *p) {
    GearRecord recs[512];
    int n = load_gear_records(recs, 512);
    for (int i = 0; i < n; ++i) {
        if (strcasecmp(recs[i].player_name, p->name) == 0)
            return recs[i];
    }
    GearRecord g;
    memset(&g, 0, sizeof(g));
    snprintf(g.player_name, sizeof(g.player_name), "%s", p->name);
    return g;
}

static void put_gear(Player *p, const GearRecord *g) {
    GearRecord recs[512];
    int n = load_gear_records(recs, 512);
    for (int i = 0; i < n; ++i) {
        if (strcasecmp(recs[i].player_name, p->name) == 0) {
            recs[i] = *g;
            save_gear_records(recs, n);
            return;
        }
    }
    if (n < 512) {
        recs[n] = *g;
        n++;
        save_gear_records(recs, n);
    }
}

uint32_t rdq3_weapon_bonus(Player *p) {
    GearRecord g = get_or_create_gear(p);
    return g.weapon;
}

uint32_t rdq3_armor_bonus(Player *p) {
    GearRecord g = get_or_create_gear(p);
    return g.armor;
}

uint32_t rdq3_charm_bonus(Player *p) {
    GearRecord g = get_or_create_gear(p);
    return g.charm;
}

uint32_t rdq3_class_special_damage(Door32 *door, Player *p, const char *enemy) {
    uint32_t cost = 30 + p->level * 2;
    if (p->gold < cost) {
        dout(door, "Not enough gold to use your class skill.\n");
        return 0;
    }
    p->gold -= cost;

    if (strcasecmp(p->class_name, "Warrior") == 0) {
        uint32_t dmg = (uint32_t)(roll(8, 18) + p->str + p->level + rdq3_weapon_bonus(p) + rdq3_branch_attack_bonus(p));
        doutf(door, "WAR CRY! You crush %s for %u damage!\n", enemy, dmg);
        save_player(p);
        return dmg;
    }
    if (strcasecmp(p->class_name, "Rogue") == 0) {
        uint32_t dmg = (uint32_t)(roll(6, 16) + p->agi + p->level + rdq3_weapon_bonus(p) + rdq3_branch_attack_bonus(p));
        doutf(door, "BACKSTAB! You strike %s for %u damage!\n", enemy, dmg);
        save_player(p);
        return dmg;
    }
    if (strcasecmp(p->class_name, "Mage") == 0) {
        uint32_t dmg = (uint32_t)(roll(10, 20) + p->intel + p->level + rdq3_charm_bonus(p) + rdq3_branch_attack_bonus(p));
        doutf(door, "ARCANE NOVA! You blast %s for %u damage!\n", enemy, dmg);
        save_player(p);
        return dmg;
    }

    {
        uint32_t dmg = (uint32_t)(roll(5, 12) + p->level);
        doutf(door, "You use a rough technique on %s for %u damage.\n", enemy, dmg);
        save_player(p);
        return dmg;
    }
}

uint32_t rdq3_class_heal_bonus(Player *p) {
    if (strcasecmp(p->class_name, "Mage") == 0) return 6 + rdq3_charm_bonus(p);
    if (strcasecmp(p->class_name, "Warrior") == 0) return 3 + rdq3_armor_bonus(p);
    if (strcasecmp(p->class_name, "Rogue") == 0) return 4 + rdq3_charm_bonus(p);
    return 2;
}

void rdq3_equipment_shop(Door32 *door, Player *p) {
    GearRecord g = get_or_create_gear(p);
    char buf[32];
    rdq3_show_screen("progress");

    for (;;) {
        rdq3_box_title(door, "Equipment Shop");
        doutf(door,
            "Gold:%u\n"
            "Weapon Bonus:%u  Armor Bonus:%u  Charm Bonus:%u\n"
            "1) Sharpen weapon (+1 weapon) 150g\n"
            "2) Reinforce armor (+1 armor) 150g\n"
            "3) Empower charm (+1 charm) 150g\n"
            "4) Elite gear bundle (+1 all) 500g\n"
            "5) Back\n",
            p->gold, g.weapon, g.armor, g.charm);
        rdq3_menu_prompt(door);
        dinput(door, buf, sizeof(buf));

        switch (atoi(buf)) {
            case 1:
                if (p->gold < 150) dout(door, "Not enough gold.\n");
                else { p->gold -= 150; g.weapon++; put_gear(p, &g); save_player(p); dout(door, "Weapon improved.\n"); }
                pause_enter();
                break;
            case 2:
                if (p->gold < 150) dout(door, "Not enough gold.\n");
                else { p->gold -= 150; g.armor++; put_gear(p, &g); save_player(p); dout(door, "Armor improved.\n"); }
                pause_enter();
                break;
            case 3:
                if (p->gold < 150) dout(door, "Not enough gold.\n");
                else { p->gold -= 150; g.charm++; put_gear(p, &g); save_player(p); dout(door, "Charm improved.\n"); }
                pause_enter();
                break;
            case 4:
                if (p->gold < 500) dout(door, "Not enough gold.\n");
                else { p->gold -= 500; g.weapon++; g.armor++; g.charm++; put_gear(p, &g); save_player(p); dout(door, "Elite bundle acquired.\n"); }
                pause_enter();
                break;
            case 5:
                return;
        }
    }
}
