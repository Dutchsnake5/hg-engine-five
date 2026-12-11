#ifndef WILD_ENCOUNTERS_H
#define WILD_ENCOUNTERS_H

// Wild encounter lists of any length with a rate per slot (WILD_ENCOUNTER_LISTS in config.h). The data is
// data/WildEncounters.json, built by scripts/build_wild_encounters.py (its docstring describes the formats).

#include "types.h"

// a/0/3/7: the game's 142 tables (ids from constants/encounter_tables.h), then the full lists of table n at this + n
#define WILD_EXT_FIRST_MEMBER 142
// a/2/5/2: one member per map header, then the full Headbutt lists of map n at this + n
#define HEADBUTT_EXT_FIRST_MEMBER 540

#define WILD_EXT_MAGIC 0x5857       // "WX"
#define HEADBUTT_EXT_MAGIC 0x4857   // "WH"
#define WILD_EXT_MAX_SLOTS 32

enum {
    WILD_LIST_WALK_MORNING,
    WILD_LIST_WALK_DAY,
    WILD_LIST_WALK_NIGHT,
    WILD_LIST_SURF,
    WILD_LIST_ROCK_SMASH,
    WILD_LIST_OLD_ROD,
    WILD_LIST_GOOD_ROD,
    WILD_LIST_SUPER_ROD,
    WILD_LIST_COUNT,
};

typedef struct PACKED WildExtSlot {
    u16 species;    // MON_WITH_FORM-style: species | form << 11
    u8 minLevel;
    u8 maxLevel;
    u16 rate;       // in 0.1 %, a list adds up to 1000
} WildExtSlot;

typedef struct PACKED WildExtOne {
    u16 species;
    u8 minLevel;
    u8 maxLevel;
} WildExtOne;

typedef struct PACKED WildExtTable {
    u16 magic;
    u8 version;
    u8 flags;                       // bit 0: one walking list all day (WILD_LIST_WALK_DAY)
    u8 count[WILD_LIST_COUNT];
    WildExtOne landSwarm;
    WildExtOne surfSwarm;
    WildExtOne hoennSound[2];
    WildExtOne sinnohSound[2];
    u16 fishSwarm;
    u8 fishSwarmLevels[3][2];       // old, good, super rod: min, max
    u16 nightFish;
    u8 nightFishLevels[2][2];       // good, super rod
    u8 padding[2];
    WildExtSlot slots[];            // every list in order
} WildExtTable;

typedef struct PACKED HeadbuttExtTable {
    u16 magic;
    u8 version;
    u8 padding;
    u8 countTrees;                  // ordinary trees
    u8 countSpecial;                // special trees
    u8 padding2[2];
    WildExtSlot slots[];
} HeadbuttExtTable;

#endif
