/* RDQ3 -- balance data.  The numbers come from a simulation of the fight
 * formulas in combat.c: with gear matching your level a forest fight costs
 * roughly 15-27% of your hit points, gear costs one to two days' takings,
 * and reaching level 12 takes about four weeks of daily play. */
#include "../include/rdq3.h"

const char *CLASS_NAME[CLS_COUNT]  = { "Warrior", "Rogue", "Mage" };
const char *CLASS_SKILL[CLS_COUNT] = { "War Cry", "Backstab", "Arcane Nova" };

const Gear WEAPONS[MAX_LEVEL + 1] = {
    { "Bare Fists",        0,        0 }, { "Oak Cudgel",        3,      150 },
    { "Hunting Knife",     7,      700 }, { "Short Sword",      12,     2200 },
    { "Bronze Axe",       18,     6500 }, { "Iron Mace",        26,    15000 },
    { "Longsword",        36,    34000 }, { "War Hammer",       48,    75000 },
    { "Steel Glaive",     63,   160000 }, { "Runed Blade",      82,   330000 },
    { "Moonsteel Saber", 105,   680000 }, { "Wyrmfang",        133,  1400000 },
    { "Soulreaver",      168,  2800000 },
};

const Gear ARMOR[MAX_LEVEL + 1] = {
    { "Rags",              0,        0 }, { "Padded Tunic",      2,      150 },
    { "Leather Jerkin",    5,      700 }, { "Studded Leather",   9,     2200 },
    { "Chain Shirt",      14,     6500 }, { "Scale Mail",       20,    15000 },
    { "Splint Mail",      27,    34000 }, { "Half Plate",       35,    75000 },
    { "Full Plate",       45,   160000 }, { "Runed Plate",      57,   330000 },
    { "Moonsteel Plate",  71,   680000 }, { "Wyrmscale Armor",  88,  1400000 },
    { "Aegis of Dawn",   108,  2800000 },
};

/* base stats per level: hp, atk, gold, exp */
static const uint32_t BASE[MAX_LEVEL + 1][4] = {
    { 0, 0, 0, 0 },
    { 14, 7, 35, 6 },       { 30, 14, 90, 14 },      { 52, 22, 200, 30 },
    { 85, 33, 450, 60 },    { 130, 47, 950, 120 },   { 190, 64, 2000, 240 },
    { 270, 85, 4200, 480 }, { 370, 104, 8800, 950 }, { 500, 128, 18000, 1900 },
    { 660, 154, 37000, 3700 }, { 860, 182, 76000, 7200 }, { 1100, 212, 155000, 14000 },
};

static const char *FOREST[MAX_LEVEL + 1][5] = {
    { "", "", "", "", "" },
    { "Mangy Wolf", "Bog Rat", "Cutpurse", "Feral Goat", "Mud Toad" },
    { "Tusked Boar", "Highway Footpad", "Thornback Lizard", "Goblin Scout", "Carrion Crow Swarm" },
    { "Hill Bandit", "Grey Wolf Pack", "Goblin Raider", "Giant Spider", "Swamp Leech" },
    { "Hobgoblin", "Black Bear", "Bandit Captain", "Marsh Hag", "Barrow Ghoul" },
    { "Ogre Brute", "Dire Wolf", "Lizardman Warrior", "Bone Archer", "Wild Gryphon" },
    { "Troll", "Orc Warband", "Gloomstalker", "Wight", "Harpy Matron" },
    { "Hill Giant", "Basilisk", "Ironhide Minotaur", "Shade", "Wyvern Hatchling" },
    { "Manticore", "Ettin", "Necromancer", "Stone Golem", "Ghast Lord" },
    { "Chimera", "Frost Giant", "Vampire Thrall", "Wyvern", "Iron Golem" },
    { "Fire Giant", "Banshee Queen", "Hydra", "Drake", "Death Knight" },
    { "Elder Treant", "Storm Giant", "Lich Acolyte", "Behemoth", "Nightmare" },
    { "Ancient Wyvern", "Titan of the Peaks", "Shadow Dragon Spawn", "Demon Knight", "Abyss Walker" },
};

static const char *VERBS[] = { "bites", "slashes at", "claws", "strikes", "batters", "lunges at", "mauls" };

const Monster *forest_monster(uint32_t level)
{
    static Monster m;
    int pick = rand() % 5;
    double var = 0.85 + (rand() % 31) / 100.0;           /* 0.85 - 1.15 */
    if (level < 1) level = 1;
    if (level > MAX_LEVEL) level = MAX_LEVEL;
    m.name = FOREST[level][pick];
    m.hp   = (uint32_t)(BASE[level][0] * var);
    m.atk  = (uint32_t)(BASE[level][1] * var);
    m.gold = (uint32_t)(BASE[level][2] * (0.8 + (rand() % 41) / 100.0));
    m.exp  = (uint32_t)(BASE[level][3] * var);
    m.verb = VERBS[rand() % 7];
    return &m;
}

/* the masters of the Training Hall: each promotes you from level i */
static const char *MASTER_NAME[MAX_LEVEL] = {
    "", "Sergeant Brannoc", "Old Wenna of the Staff", "Kael the Twice-Scarred",
    "Dame Orlaith", "Grimald the Grey", "Seris Moonwhisper", "Captain Thane Vorr",
    "Ysolde Ironheart", "The Masked Duelist", "Lord Castellan Ruarc", "Morgaine, Last of the Wyrmguard",
};
static const char *MASTER_VERB[MAX_LEVEL] = {
    "", "jabs at", "cracks her staff against", "slashes at", "lunges at", "hurls a spell at",
    "looses an arrow at", "hammers", "smashes her shield into", "feints and stabs", "cleaves at", "breathes fire at",
};

const Monster *master_for(uint32_t level)
{
    static Monster m;
    if (level < 1 || level >= MAX_LEVEL) return NULL;
    m.name = MASTER_NAME[level];
    m.hp   = BASE[level][0] * 2 + 20;
    m.atk  = BASE[level][1] * 5 / 4;
    m.gold = 0;
    m.exp  = 0;
    m.verb = MASTER_VERB[level];
    return &m;
}

uint32_t exp_needed(uint32_t level)
{
    static const uint32_t NEED[MAX_LEVEL] = { 0, 100, 250, 810, 2160, 4320, 10800, 25920, 51300, 119700, 266400, 518400 };
    return level >= 1 && level < MAX_LEVEL ? NEED[level] : 0;
}

void level_gains(uint32_t new_level, uint32_t *hp, uint32_t *str, uint32_t *def)
{
    *hp = 8 + 10 * new_level;
    *str = 3 + new_level;
    *def = 1 + new_level;
}

static const char *DEEP[4][5] = {
    { "Cave Crawler", "Skeleton Guard", "Tomb Rat Swarm", "Kobold Trapper", "Gelatinous Ooze" },
    { "Crypt Wraith", "Deep Goblin Chief", "Rust Crawler", "Ghoul Pack", "Cavern Troll" },
    { "Thought Eater", "Bone Golem", "Cave Wyrm", "Shadow Elf Assassin", "Flesh Horror" },
    { "Pit Demon", "Elder Lich Guard", "Abyssal Hound", "Void Stalker", "Doom Golem" },
};

/* dungeon floors are tougher than the forest and pay better */
const Monster *dungeon_monster(uint32_t floor)
{
    static Monster m;
    uint32_t lvl = 1 + (floor * 11 + 19) / 20;              /* floor 1 -> level 2 ... floor 20 -> level 12 */
    double var = 0.9 + (rand() % 31) / 100.0;
    if (lvl > MAX_LEVEL) lvl = MAX_LEVEL;
    m.name = DEEP[(floor - 1) / 5 > 3 ? 3 : (floor - 1) / 5][rand() % 5];
    m.hp   = (uint32_t)(BASE[lvl][0] * 1.2 * var);
    m.atk  = (uint32_t)(BASE[lvl][1] * 1.05 * var);
    m.gold = (uint32_t)(BASE[lvl][2] * 1.5 * var);
    m.exp  = (uint32_t)(BASE[lvl][3] * 1.4 * var);
    m.verb = VERBS[rand() % 7];
    return &m;
}

static const char *BOSS_NAME[4] = { "Skraag the Goblin King", "Vessarine the Lich", "The Bone Colossus", "Xal'thuun, Wyrm of the Abyss" };
static const char *RELIC[4] = {
    "Crown of the Goblin King (+10 Strength)",
    "Phylactery Shard (+60 Hit Points)",
    "Colossus Heart (+15 Defense)",
    "Abyssal Eye (+1 skill use every day)",
};

const Monster *dungeon_boss(uint32_t floor)
{
    static Monster m;
    uint32_t lvl;
    if (floor % 5 || floor < 5 || floor > MAX_FLOOR) return NULL;
    lvl = 1 + (floor * 11 + 19) / 20;
    if (lvl > MAX_LEVEL) lvl = MAX_LEVEL;
    m.name = BOSS_NAME[floor / 5 - 1];
    m.hp   = BASE[lvl][0] * 3;
    m.atk  = BASE[lvl][1] * 13 / 10;
    m.gold = BASE[lvl][2] * 8;
    m.exp  = BASE[lvl][3] * 6;
    m.verb = "tears into";
    return &m;
}

const char *boss_relic(int i)
{
    return i >= 0 && i < 4 ? RELIC[i] : "";
}

const char *rank_title(const Player *p)
{
    static const char *T[MAX_LEVEL + 1] = { "", "Peasant", "Squire", "Footman", "Man-at-Arms", "Sellsword",
        "Knight Errant", "Knight", "Banneret", "Champion", "Warlord", "High Lord", "Legend" };
    static const char *TF[MAX_LEVEL + 1] = { "", "Peasant", "Squire", "Footwoman", "Shieldmaiden", "Sellsword",
        "Knight Errant", "Dame", "Banneret", "Champion", "Warlord", "High Lady", "Legend" };
    uint32_t l = p->level > MAX_LEVEL ? MAX_LEVEL : p->level;
    if (p->dragon_kills) return "Dragonslayer";
    return (p->flags & PF_FEMALE) ? TF[l] : T[l];
}
