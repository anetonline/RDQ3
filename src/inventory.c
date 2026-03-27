#include "../include/rdq3.h"

#define INV_FILE DATA_DIR "/inventory.dat"

typedef struct {
    char player_name[PLAYER_NAME_LEN];
    uint32_t potions;
    uint32_t elixirs;
    uint32_t bombs;
    uint32_t keys;
} InventoryRecord;

static int load_inv(InventoryRecord *buf, int max) {
    FILE *fp = fopen(INV_FILE, "rb");
    if (!fp) return 0;
    int n = 0;
    while (n < max && fread(&buf[n], sizeof(InventoryRecord), 1, fp) == 1) n++;
    fclose(fp);
    return n;
}

static void save_inv(InventoryRecord *buf, int n) {
    FILE *fp = fopen(INV_FILE, "wb");
    if (!fp) return;
    fwrite(buf, sizeof(InventoryRecord), (size_t)n, fp);
    fclose(fp);
}

static InventoryRecord get_or_create_inv(Player *p) {
    InventoryRecord recs[512];
    int n = load_inv(recs, 512);
    for (int i = 0; i < n; ++i) {
        if (strcasecmp(recs[i].player_name, p->name) == 0) return recs[i];
    }
    InventoryRecord r;
    memset(&r, 0, sizeof(r));
    snprintf(r.player_name, sizeof(r.player_name), "%s", p->name);
    return r;
}

static void put_inv(Player *p, const InventoryRecord *r) {
    InventoryRecord recs[512];
    int n = load_inv(recs, 512);
    for (int i = 0; i < n; ++i) {
        if (strcasecmp(recs[i].player_name, p->name) == 0) {
            recs[i] = *r;
            save_inv(recs, n);
            return;
        }
    }
    if (n < 512) {
        recs[n] = *r;
        n++;
        save_inv(recs, n);
    }
}

uint32_t rdq3_potion_count(Player *p) {
    return get_or_create_inv(p).potions;
}

uint32_t rdq3_elixir_count(Player *p) {
    return get_or_create_inv(p).elixirs;
}

uint32_t rdq3_bomb_count(Player *p) {
    return get_or_create_inv(p).bombs;
}

uint32_t rdq3_key_count(Player *p) {
    return get_or_create_inv(p).keys;
}

int rdq3_use_potion(Door32 *door, Player *p) {
    InventoryRecord r = get_or_create_inv(p);
    if (r.potions == 0) {
        dout(door, "You have no potions.\n");
        return 0;
    }
    r.potions--;
    p->hp += (uint32_t)(roll(18, 35) + rdq3_class_heal_bonus(p));
    if (p->hp > p->max_hp) p->hp = p->max_hp;
    put_inv(p, &r);
    save_player(p);
    dout(door, "You drink a potion and recover health.\n");
    return 1;
}

int rdq3_use_elixir(Door32 *door, Player *p) {
    InventoryRecord r = get_or_create_inv(p);
    if (r.elixirs == 0) {
        dout(door, "You have no elixirs.\n");
        return 0;
    }
    r.elixirs--;
    p->hp = p->max_hp;
    put_inv(p, &r);
    save_player(p);
    dout(door, "You drink an elixir and fully recover.\n");
    return 1;
}

int rdq3_use_bomb(Door32 *door, Player *p, uint32_t *damage_out) {
    InventoryRecord r = get_or_create_inv(p);
    if (r.bombs == 0) {
        dout(door, "You have no bombs.\n");
        return 0;
    }
    r.bombs--;
    put_inv(p, &r);
    *damage_out = (uint32_t)(roll(14, 28) + p->level);
    doutf(door, "You throw a bomb for %u damage!\n", *damage_out);
    return 1;
}

int rdq3_use_key(Door32 *door, Player *p) {
    InventoryRecord r = get_or_create_inv(p);
    if (r.keys == 0) {
        dout(door, "You have no keys.\n");
        return 0;
    }
    r.keys--;
    put_inv(p, &r);
    dout(door, "You use a key.\n");
    return 1;
}

void rdq3_award_random_loot(Door32 *door, Player *p, int quality) {
    InventoryRecord r = get_or_create_inv(p);
    int rollv = roll(1, 100) + quality * 10;

    if (rollv <= 45) {
        r.potions++;
        dout(door, "Loot found: Potion\n");
    } else if (rollv <= 75) {
        r.bombs++;
        dout(door, "Loot found: Bomb\n");
    } else if (rollv <= 92) {
        r.keys++;
        dout(door, "Loot found: Rusted Key\n");
    } else {
        r.elixirs++;
        dout(door, "Loot found: Elixir\n");
    }

    put_inv(p, &r);
}

void rdq3_inventory_menu(Door32 *door, Player *p) {
    char buf[32];
    for (;;) {
        InventoryRecord r = get_or_create_inv(p);
        rdq3_box_title(door, "Inventory");
        doutf(door,
            "Potions : %u\n"
            "Elixirs : %u\n"
            "Bombs   : %u\n"
            "Keys    : %u\n"
            "1) Use Potion\n"
            "2) Use Elixir\n"
            "3) Back\n",
            r.potions, r.elixirs, r.bombs, r.keys);
        rdq3_menu_prompt(door);
        dinput(door, buf, sizeof(buf));
        switch (atoi(buf)) {
            case 1:
                rdq3_use_potion(door, p);
                pause_enter();
                break;
            case 2:
                rdq3_use_elixir(door, p);
                pause_enter();
                break;
            case 3:
                return;
        }
    }
}

void rdq3_item_shop(Door32 *door, Player *p) {
    char buf[32];
    for (;;) {
        InventoryRecord r = get_or_create_inv(p);
        rdq3_box_title(door, "Item Shop");
        doutf(door,
            "Gold:%u\n"
            "Current -> Potions:%u  Elixirs:%u  Bombs:%u  Keys:%u\n"
            "1) Potion (60g)\n"
            "2) Elixir (150g)\n"
            "3) Bomb (90g)\n"
            "4) Key (120g)\n"
            "5) Back\n",
            p->gold, r.potions, r.elixirs, r.bombs, r.keys);
        rdq3_menu_prompt(door);
        dinput(door, buf, sizeof(buf));
        switch (atoi(buf)) {
            case 1:
                if (p->gold >= 60) { p->gold -= 60; r.potions++; put_inv(p, &r); save_player(p); dout(door, "Potion purchased.\n"); }
                else dout(door, "Not enough gold.\n");
                pause_enter();
                break;
            case 2:
                if (p->gold >= 150) { p->gold -= 150; r.elixirs++; put_inv(p, &r); save_player(p); dout(door, "Elixir purchased.\n"); }
                else dout(door, "Not enough gold.\n");
                pause_enter();
                break;
            case 3:
                if (p->gold >= 90) { p->gold -= 90; r.bombs++; put_inv(p, &r); save_player(p); dout(door, "Bomb purchased.\n"); }
                else dout(door, "Not enough gold.\n");
                pause_enter();
                break;
            case 4:
                if (p->gold >= 120) { p->gold -= 120; r.keys++; put_inv(p, &r); save_player(p); dout(door, "Key purchased.\n"); }
                else dout(door, "Not enough gold.\n");
                pause_enter();
                break;
            case 5:
                return;
        }
    }
}
