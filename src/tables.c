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

/* what each one does to you, and how a battle scene shows it (HIT_*) */
typedef struct { const char *name, *verb; int style; } Kind;
static const Kind FOREST[MAX_LEVEL + 1][5] = {
    { { "", "", 0 }, { "", "", 0 }, { "", "", 0 }, { "", "", 0 }, { "", "", 0 } },
    { { "Mangy Wolf", "bites", HIT_CLAW }, { "Bog Rat", "gnaws at", HIT_CLAW },
      { "Cutpurse", "stabs at", HIT_BLADE }, { "Feral Goat", "butts", HIT_CLAW },
      { "Mud Toad", "lashes its tongue at", HIT_CLAW } },
    { { "Tusked Boar", "gores", HIT_CLAW }, { "Highway Footpad", "clubs", HIT_BLADE },
      { "Thornback Lizard", "snaps at", HIT_CLAW }, { "Goblin Scout", "shoots an arrow at", HIT_BOW },
      { "Carrion Crow Swarm", "pecks at", HIT_CLAW } },
    { { "Hill Bandit", "chops at", HIT_BLADE }, { "Gray Wolf Pack", "tears at", HIT_CLAW },
      { "Goblin Raider", "slashes at", HIT_CLAW }, { "Giant Spider", "sinks its fangs into", HIT_CLAW },
      { "Swamp Leech", "latches onto", HIT_CLAW } },
    { { "Hobgoblin", "smashes", HIT_BLADE }, { "Black Bear", "mauls", HIT_CLAW },
      { "Bandit Captain", "runs his sword at", HIT_BLADE }, { "Marsh Hag", "hexes", HIT_MAGIC },
      { "Barrow Ghoul", "claws", HIT_CLAW } },
    { { "Ogre Brute", "clubs", HIT_BLADE }, { "Dire Wolf", "savages", HIT_CLAW },
      { "Lizardman Warrior", "jabs a spear at", HIT_BLADE }, { "Bone Archer", "shoots an arrow at", HIT_BOW },
      { "Wild Gryphon", "rakes its talons across", HIT_CLAW } },
    { { "Troll", "claws", HIT_CLAW }, { "Orc Warband", "hacks at", HIT_BLADE },
      { "Gloomstalker", "lunges at", HIT_CLAW }, { "Wight", "slashes at", HIT_CLAW },
      { "Harpy Matron", "swoops at", HIT_CLAW } },
    { { "Hill Giant", "batters", HIT_BLADE }, { "Basilisk", "bites", HIT_CLAW },
      { "Ironhide Minotaur", "cleaves at", HIT_BLADE }, { "Shade", "reaches into", HIT_MAGIC },
      { "Wyvern Hatchling", "snaps at", HIT_CLAW } },
    { { "Manticore", "stings", HIT_CLAW }, { "Ettin", "pounds", HIT_BLADE },
      { "Necromancer", "hurls grave-fire at", HIT_MAGIC }, { "Stone Golem", "pounds", HIT_BLADE },
      { "Ghast Lord", "rends", HIT_CLAW } },
    { { "Chimera", "breathes fire over", HIT_FIRE }, { "Frost Giant", "swings an ice axe at", HIT_BLADE },
      { "Vampire Thrall", "claws", HIT_CLAW }, { "Wyvern", "rakes its claws across", HIT_CLAW },
      { "Iron Golem", "pounds", HIT_BLADE } },
    { { "Fire Giant", "swings a burning sword at", HIT_BLADE }, { "Banshee Queen", "wails at", HIT_MAGIC },
      { "Hydra", "strikes with every head at", HIT_CLAW }, { "Drake", "spits fire at", HIT_FIRE },
      { "Death Knight", "cleaves at", HIT_BLADE } },
    { { "Elder Treant", "lashes", HIT_CLAW }, { "Storm Giant", "throws lightning at", HIT_MAGIC },
      { "Lich Acolyte", "hurls dark fire at", HIT_MAGIC }, { "Behemoth", "tramples", HIT_CLAW },
      { "Nightmare", "breathes smoke and flame over", HIT_FIRE } },
    { { "Ancient Wyvern", "rakes its claws across", HIT_CLAW }, { "Titan of the Peaks", "brings a great sword down on", HIT_BLADE },
      { "Shadow Dragon Spawn", "breathes shadow over", HIT_FIRE }, { "Demon Knight", "swings a burning sword at", HIT_BLADE },
      { "Abyss Walker", "coils its tendrils around", HIT_CLAW } },
};


const Monster *forest_monster(uint32_t level)
{
    static Monster m;
    int pick = rand() % 5;
    double var = 0.85 + (rand() % 31) / 100.0;           /* 0.85 - 1.15 */
    if (level < 1) level = 1;
    if (level > MAX_LEVEL) level = MAX_LEVEL;
    m.name = FOREST[level][pick].name;
    m.verb = FOREST[level][pick].verb;
    m.style = FOREST[level][pick].style;
    m.hp   = (uint32_t)(BASE[level][0] * var);
    m.atk  = (uint32_t)(BASE[level][1] * var);
    m.gold = (uint32_t)(BASE[level][2] * (0.8 + (rand() % 41) / 100.0));
    m.exp  = (uint32_t)(BASE[level][3] * var);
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
    m.style = level == 5 ? HIT_MAGIC : level == 6 ? HIT_BOW : level == 11 ? HIT_FIRE : HIT_BLADE;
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

static const Kind DEEP[4][5] = {
    { { "Cave Crawler", "bites", HIT_CLAW }, { "Skeleton Guard", "slashes at", HIT_CLAW },
      { "Tomb Rat Swarm", "swarms over", HIT_CLAW }, { "Kobold Trapper", "jabs a spear at", HIT_BLADE },
      { "Gelatinous Ooze", "burns", HIT_CLAW } },
    { { "Crypt Wraith", "sweeps a scythe at", HIT_BLADE }, { "Deep Goblin Chief", "chops at", HIT_BLADE },
      { "Rust Crawler", "lashes its feelers at", HIT_CLAW }, { "Ghoul Pack", "claws", HIT_CLAW },
      { "Cavern Troll", "clubs", HIT_BLADE } },
    { { "Thought Eater", "tears at the mind of", HIT_MAGIC }, { "Bone Golem", "batters", HIT_BLADE },
      { "Cave Wyrm", "bites", HIT_CLAW }, { "Shadow Elf Assassin", "stabs at", HIT_BLADE },
      { "Flesh Horror", "gnashes at", HIT_CLAW } },
    { { "Pit Demon", "rends", HIT_CLAW }, { "Elder Lich Guard", "cleaves at", HIT_BLADE },
      { "Abyssal Hound", "savages", HIT_CLAW }, { "Void Stalker", "claws", HIT_CLAW },
      { "Doom Golem", "pounds", HIT_BLADE } },
};

/* dungeon floors are tougher than the forest and pay better */
const Monster *dungeon_monster(uint32_t floor)
{
    static Monster m;
    uint32_t lvl = 1 + (floor * 11 + 19) / 20;              /* floor 1 -> level 2 ... floor 20 -> level 12 */
    double var = 0.9 + (rand() % 31) / 100.0;
    const Kind *k;
    if (lvl > MAX_LEVEL) lvl = MAX_LEVEL;
    k = &DEEP[(floor - 1) / 5 > 3 ? 3 : (floor - 1) / 5][rand() % 5];
    m.name = k->name;
    m.verb = k->verb;
    m.style = k->style;
    m.hp   = (uint32_t)(BASE[lvl][0] * 1.2 * var);
    m.atk  = (uint32_t)(BASE[lvl][1] * 1.05 * var);
    m.gold = (uint32_t)(BASE[lvl][2] * 1.5 * var);
    m.exp  = (uint32_t)(BASE[lvl][3] * 1.4 * var);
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
    {
        static const char *VERB[4] = { "swings a spiked mace at", "hurls violet fire at", "brings a sword of bone down on", "breathes the cold of the deep over" };
        static const int STYLE[4] = { HIT_BLADE, HIT_MAGIC, HIT_BLADE, HIT_FROST };
        m.verb = VERB[floor / 5 - 1];
        m.style = STYLE[floor / 5 - 1];
    }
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
