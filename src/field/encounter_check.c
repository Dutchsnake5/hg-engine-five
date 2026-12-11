#include "../../include/config.h"
#include "../../include/constants/file.h"
#include "../../include/constants/maps.h"
#include "../../include/debug.h"
#include "../../include/map_events_internal.h"
#include "../../include/save.h"
#include "../../include/types.h"
#include "../../include/pokemon.h"
#include "../../include/script.h"
#include "../../include/wild_encounters.h"
#include "../../include/constants/ability.h"
#include "../../include/constants/battle_constants.h"
#include "../../include/constants/species.h"

static u16 LCRandRange(const u16 maximum)
{
    GF_ASSERT(maximum != 0);
    if (maximum <= 1) {
        return 0;
    } else {
        u16 result = gf_rand() % maximum;
        return result;
    }
}

u8 LONG_CALL EncounterSlot_WildMonSlotRoll_Land(void)
{
    u8 rnd = LCRandRange(100);

    if (rnd < 20) {
        return 0;
    } else if (rnd >= 20 && rnd < 40) {
        return 1;
    } else if (rnd >= 40 && rnd < 50) {
        return 2;
    } else if (rnd >= 50 && rnd < 60) {
        return 3;
    } else if (rnd >= 60 && rnd < 70) {
        return 4;
    } else if (rnd >= 70 && rnd < 80) {
        return 5;
    } else if (rnd >= 80 && rnd < 85) {
        return 6;
    } else if (rnd >= 85 && rnd < 90) {
        return 7;
    } else if (rnd >= 90 && rnd < 94) {
        return 8;
    } else if (rnd >= 94 && rnd < 98) {
        return 9;
    } else if (rnd == 98) {
        return 10;
    } else {
        return 11;
    }
}

u8 LONG_CALL EncounterSlot_WildMonSlotRoll_Surfing(void)
{
    u8 rnd = LCRandRange(100);

    if (rnd < 60) {
        return 0;
    } else if (rnd >= 60 && rnd < 90) {
        return 1;
    } else if (rnd >= 90 && rnd < 95) {
        return 2;
    } else if (rnd >= 95 && rnd < 99) {
        return 3;
    } else {
        return 4;
    }
}

u8 LONG_CALL EncounterSlot_WildMonSlotRoll_Fishing(int rodType UNUSED)
{
    u8 rnd = LCRandRange(100);

    if (rnd < 40) {
        return 0;
    } else if (rnd < 70) {
        return 1;
    } else if (rnd < 85) {
        return 2;
    } else if (rnd < 95) {
        return 3;
    } else {
        return 4;
    }
}

u8 LONG_CALL EncounterSlot_WildMonSlotRoll_RockSmash(void)
{
    u8 rnd = LCRandRange(100);

    return rnd >= 80 ? 1 : 0;
}

#ifdef WILD_ENCOUNTER_LISTS
static u8 sHeadbuttOrdinaryTree;
#endif

// replaces the game's EncounterGenState_Init (ov02 0x02248618, pret src/field/encounter_check.c), which fills in the
// lead Pokémon's details for every wild encounter check. The game keeps the lead's ability in one byte, so hg-engine's
// abilities above 255 were read as old ones (Pastel Veil 257 as Stench, Zero to Hero 278 as Intimidate, Vessel of Ruin
// 284 as Synchronize, Tera Shift 307 as Keen Eye...) by the encounter rate, Keen Eye/Intimidate, Synchronize, Cute
// Charm, Compound Eyes and fishing checks. Those abilities are now stored as 0 (none of them affects encounters).
// Byte offsets as in pret's EncounterGenState; everything else is the original.
#define ov02_SINJOH_EVENT_MAP 491   // MAP_RUINS_OF_ALPH_HALL_ENTRANCE_SINJOH_EVENT
void LONG_CALL EncounterGenState_Init_Override(void *fieldSystem, struct PartyPokemon *lead, const void *encData UNUSED, u8 *gen)
{
    void *saveData = *(void **)((u8 *)fieldSystem + 0x0C);
    if (!GetMonData(lead, MON_DATA_IS_EGG, NULL)) {
        u32 ability = GetMonData(lead, MON_DATA_ABILITY, NULL);
        gen[13] = FALSE;                        // isEgg
        gen[14] = ability <= 0xFF ? ability : 0;
    } else {
        gen[13] = TRUE;
        gen[14] = 123;                          // the game's value for an Egg (its NUM_ABILITIES)
    }
    gen[12] = 0;                                // level
    *(u32 *)(gen + 4) = FALSE;                  // isRepel
    *(u32 *)(gen + 8) = FALSE;                  // isSweetScent
    gen[15] = 0;
    gen[16] = 0;
    void *varsFlags = ((void *(*)(void *))(0x020503D0 | 1))(saveData);      // Save_VarsFlags_Get
    u32 mapId = **(u32 **)((u8 *)fieldSystem + 0x20);                       // fieldSystem->location->mapId
    gen[17] = mapId == ov02_SINJOH_EVENT_MAP;                               // isSinjohMap
    for (int i = 0; i < 4; i++) {
        gen[18 + i] = ((u8 (*)(void *, int))(0x02066724 | 1))(varsFlags, i);  // Save_VarsFlags_CheckAlphPuzzleFlag
    }
    *(void **)(gen + 24) = ((void *(*)(void *))(0x0202A634 | 1))(saveData);  // Save_Pokedex_Get
    *(u32 *)gen = PlayerProfile_GetTrainerID(((void *(*)(void *))(0x02028E9C | 1))(saveData));   // Save_PlayerData_GetProfile
}

// the type a lead's ability draws wild Pokémon toward half the time, or 0xFF: Magnet Pull and Static as in the original
// game, plus Gen 8's Lightning Rod, Flash Fire, Harvest and Storm Drain with MODERN_FIELD_ABILITIES
static u8 FieldAbilityType(u32 ability)
{
    switch (ability) {
    case ABILITY_MAGNET_PULL:
        return TYPE_STEEL;
    case ABILITY_STATIC:
        return TYPE_ELECTRIC;
#ifdef MODERN_FIELD_ABILITIES
    case ABILITY_LIGHTNING_ROD:
        return TYPE_ELECTRIC;
    case ABILITY_FLASH_FIRE:
        return TYPE_FIRE;
    case ABILITY_HARVEST:
        return TYPE_GRASS;
    case ABILITY_STORM_DRAIN:
        return TYPE_WATER;
#endif
    default:
        return 0xFF;
    }
}

#ifdef MODERN_FIELD_ABILITIES
BOOL LONG_CALL SetFixedWildEncounter(const void *slots, const u8 count, const u8 type, u8 *outSlot);   // src/pokemon.c

// replaces the game's EncounterSlot_AbilityInfluenceOnSlotChoiceCheck (ov02 0x02248150), which the original slot rolls
// (the Safari Zone, and the 12-slot fallback) call twice: first for Magnet Pull/Steel, then for Static/Electric. The
// first call now handles whichever type the lead's ability draws (one half-the-time roll, as before); the second does
// nothing. Picks among that type's slots with equal odds, as the original.
BOOL LONG_CALL EncounterSlot_AbilityTypeSlot_Override(void *leadMon UNUSED, u8 *gen, const void *slots, u8 count, u8 type UNUSED, u8 ability, u8 *outSlot)
{
    if (gen[13] || ability != ABILITY_MAGNET_PULL) {   // isEgg / the second call
        return FALSE;
    }
    u8 t = FieldAbilityType(gen[14]);
    if (t == 0xFF || LCRandRange(2) != 0) {
        return FALSE;
    }
    return SetFixedWildEncounter(slots, count, t, outSlot);
}

// replaces the game's ApplyAbilityEffectToEncounterRate (ov02 0x02248190): the original rules plus Infiltrator (Gen 8)
// and Sand Veil in a sandstorm (Gen 4-7), both halving the rate
u8 LONG_CALL EncounterRate_ApplyAbility_Override(BOOL isFishing, u32 rate, u8 *gen, u16 weather)
{
    if (gen[13]) {   // the lead is an Egg
        return rate;
    }
    u8 ability = gen[14];
    if (isFishing) {
        if (ability == ABILITY_STICKY_HOLD || ability == ABILITY_SUCTION_CUPS) {
            rate *= 2;
        }
    } else if (ability == ABILITY_ARENA_TRAP || ability == ABILITY_NO_GUARD || ability == ABILITY_ILLUMINATE) {
        rate *= 2;
    } else if (ability == ABILITY_SNOW_CLOAK) {
        if (weather == 5) {   // WEATHER_SNOW
            rate /= 2;
        }
    } else if (ability == ABILITY_SAND_VEIL) {
        if (weather == 7) {   // WEATHER_SANDSTORM
            rate /= 2;
        }
    } else if (ability == ABILITY_WHITE_SMOKE || ability == ABILITY_QUICK_FEET || ability == ABILITY_STENCH || ability == ABILITY_INFILTRATOR) {
        rate /= 2;
    }
    return rate > 100 ? 100 : rate;
}
#endif

#ifdef HEADBUTT_IGNORE_TRAINER_ID
// replaces the game's Headbutt_GetTreeType_Regular (see HEADBUTT_IGNORE_TRAINER_ID in config.h): which list an ordinary
// tree uses, no longer from the Trainer ID. 0 = common list, 1 = rare list (-1, no encounter, is never returned).
s8 LONG_CALL Headbutt_GetTreeType_Regular_Override(u8 whichTree UNUSED, u8 numTrees UNUSED, u32 trainerId UNUSED)
{
#ifdef WILD_ENCOUNTER_LISTS
    sHeadbuttOrdinaryTree = TRUE;   // WildExt_SetEncountData uses the ordinary trees' list
#endif
    return LCRandRange(100) < HEADBUTT_RARE_PERCENT ? 1 : 0;
}
#endif

u8 LONG_CALL EncounterSlot_WildMonSlotRoll_Headbutt(void)
{
    u8 rnd = LCRandRange(100);

    if (rnd < 50) {
        return 0;
    } else if (rnd < 65) {
        return 1;
    } else if (rnd < 80) {
        return 2;
    } else if (rnd < 90) {
        return 3;
    } else if (rnd < 95) {
        return 4;
    } else {
        return 5;
    }
}

#ifdef WILD_ENCOUNTER_LISTS

#ifndef HEADBUTT_IGNORE_TRAINER_ID
#error "WILD_ENCOUNTER_LISTS needs HEADBUTT_IGNORE_TRAINER_ID (one list for all ordinary Headbutt trees)"
#endif

// WILD_ENCOUNTER_LISTS (config.h): wild Pokémon come from lists of up to 32 slots with a rate per slot and a level
// range per slot (data/WildEncounters.json, scripts/build_wild_encounters.py). This replaces the game's
// FieldSystem_GenerateRegularEncounter (ov02 0x02247B64, pret src/field/encounter_check.c), which every regular wild
// encounter goes through: walking (incl. Sweet Scent and wild doubles), surfing, the three rods, Rock Smash and
// Headbutt. Safari Zone, Bug Contest, roamers and scripted battles have their own code and are unchanged.
// Swarms, Hoenn/Sinnoh Sound and night fishing take the share of encounters they take in the original game (the slots
// they replace there); the rest of the list shrinks in proportion.

#define ENC_TYPE_LAND 0
#define ENC_TYPE_SURF 1
#define ENC_TYPE_FISH 2
#define ENC_TYPE_ROCK_SMASH 3
#define ENC_TYPE_HEADBUTT 4

#define ARC_WILD_ENCOUNTERS 37      // a/0/3/7
#define ARC_HEADBUTT 254            // a/2/5/2
#define HEAP_ID_FIELD2 11

#define MAX_CANDIDATES (WILD_EXT_MAX_SLOTS + 6)

typedef struct EncounterSlot {
    u32 species;
    u16 maxLevel;
    u16 minLevel;
} EncounterSlot;

typedef struct EncounterGenState {
    u32 playerId;
    BOOL isRepel;
    BOOL isSweetScent;
    u8 level;
    u8 isEgg;
    u8 ability;
} EncounterGenState;

typedef struct WildCandidate {
    u16 species;
    u8 minLevel;
    u8 maxLevel;
    u32 weight;
} WildCandidate;

// the game's own helpers (ov02 / ARM9 addresses; pret names)
#define ov02_DoesAbilitySuppressEncounter ((BOOL (*)(EncounterGenState *, void *, u8))(0x022481EC | 1))
#define ov02_DoesRepelSuppressEncounter ((BOOL (*)(u8, EncounterGenState *))(0x02248290 | 1))
#define ov02_CanGenerateUnownEncounter ((BOOL (*)(EncounterGenState *))(0x022482A4 | 1))
#define ov02_GenerateWildNonShinyAndAddToParty ((void (*)(u16, u8, int, BOOL, EncounterGenState *, void *, void *))(0x02247A18 | 1))
#define ov02_GetRadioMusicPlayingSeq ((int (*)(void))(0x022522B4 | 1))
#define arm9_Save_Roamers_Get ((void *(*)(void *))(0x0202D9C4 | 1))
#define arm9_RoamerSave_OutbreakActive ((u8 (*)(void *))(0x0202D9E0 | 1))
#define arm9_Roamers_GetRand ((u32 (*)(void *, int))(0x0202D9A8 | 1))
#define arm9_MapHeader_GetWildEncounterBank ((u32 (*)(u32))(0x0203B344 | 1))
#define arm9_GF_RTC_GetTimeOfDay ((int (*)(void))(0x0201481C | 1))

#define RADIO_HOENN_SOUNDS 3
#define RADIO_SINNOH_SOUNDS 4

BOOL LONG_CALL sub_02097F6C(u32 rand, u16 mapno, u16 swarmValue);

static void AddCandidate(WildCandidate *c, u8 *n, u16 species, u8 minLevel, u8 maxLevel, u32 weight)
{
    if (species == 0 || weight == 0 || *n >= MAX_CANDIDATES) {
        return;
    }
    c[*n].species = species;
    c[*n].minLevel = minLevel <= maxLevel ? minLevel : maxLevel;
    c[*n].maxLevel = minLevel <= maxLevel ? maxLevel : minLevel;
    c[*n].weight = weight;
    (*n)++;
}

static u32 Rand32(void)
{
    return ((u32)gf_rand() << 16) | gf_rand();
}

static BOOL SwarmActive(FieldSystem *fsys, u16 kind)
{
    void *roamers = arm9_Save_Roamers_Get(fsys->savedata);
    return arm9_RoamerSave_OutbreakActive(roamers) && sub_02097F6C(arm9_Roamers_GetRand(roamers, 2), fsys->location->mapId, kind);
}

static BOOL HasType(u16 species, u8 type)
{
    u16 base = species & 0x7FF, form = species >> 11;
    return PokeFormNoPersonalParaGet(base, form, PERSONAL_TYPE_1) == type || PokeFormNoPersonalParaGet(base, form, PERSONAL_TYPE_1 + 1) == type;
}

// Magnet Pull (Steel) / Static (Electric) and the others in FieldAbilityType: half the time a Pokémon of that type, chosen by its rate, if the list has
// some but not only such Pokémon (as in the original game)
static int AbilityPick(WildCandidate *c, u8 n, u8 type)
{
    u32 total = 0;
    u8 matches = 0;
    if (LCRandRange(2) != 0) {
        return -1;
    }
    for (u8 i = 0; i < n; i++) {
        if (HasType(c[i].species, type)) {
            total += c[i].weight;
            matches++;
        }
    }
    if (matches == 0 || matches == n || total == 0) {
        return -1;
    }
    u32 r = Rand32() % total;
    for (u8 i = 0; i < n; i++) {
        if (HasType(c[i].species, type)) {
            if (r < c[i].weight) {
                return i;
            }
            r -= c[i].weight;
        }
    }
    return -1;
}

// the list the game would have used, with its own odds: only when the full lists are missing
static u8 VanillaCandidates(WildCandidate *c, EncounterSlot *slots, u8 encType)
{
    static const u8 land[] = {20, 20, 10, 10, 10, 10, 5, 5, 4, 4, 1, 1};
    static const u8 surf[] = {60, 30, 5, 4, 1};
    static const u8 fish[] = {40, 30, 15, 10, 5};
    static const u8 rock[] = {80, 20};
    static const u8 head[] = {50, 15, 15, 10, 5, 5};
    const u8 *odds;
    u8 count, n = 0;
    switch (encType) {
    case ENC_TYPE_LAND: odds = land; count = NELEMS(land); break;
    case ENC_TYPE_SURF: odds = surf; count = NELEMS(surf); break;
    case ENC_TYPE_FISH: odds = fish; count = NELEMS(fish); break;
    case ENC_TYPE_ROCK_SMASH: odds = rock; count = NELEMS(rock); break;
    default: odds = head; count = NELEMS(head); break;
    }
    for (u8 i = 0; i < count; i++) {
        // walking uses the slot's one level (its maxLevel), the others a range
        AddCandidate(c, &n, slots[i].species, encType == ENC_TYPE_LAND ? slots[i].maxLevel : slots[i].minLevel, slots[i].maxLevel, odds[i]);
    }
    return n;
}

static void AddList(WildCandidate *c, u8 *n, const WildExtSlot *slots, u8 count, u32 scale)
{
    for (u8 i = 0; i < count; i++) {
        AddCandidate(c, n, slots[i].species, slots[i].minLevel, slots[i].maxLevel, slots[i].rate * scale);
    }
}

// shares of the special Pokémon in 0.1 % (the original game's slots they replace)
#define SHARE_LAND_SWARM 400
#define SHARE_SOUND 200     // each of the two radio Pokémon
#define SHARE_SURF_SWARM 600

static const u16 sFishSwarmShare[3] = {150, 650, 1000};
static const u16 sNightFishShare[3] = {0, 100, 300};

static u8 ExtCandidates(FieldSystem *fsys, WildCandidate *c, const WildExtTable *t, u8 encType, int rodType)
{
    const WildExtSlot *list = t->slots;
    u8 which, n = 0;
    WildCandidate special[6];
    u8 ns = 0;
    u32 shares = 0;

    switch (encType) {
    case ENC_TYPE_LAND: {
        int time = arm9_GF_RTC_GetTimeOfDay();
        if (t->flags & 1) {
            which = WILD_LIST_WALK_DAY;
        } else if (time == 0) {
            which = WILD_LIST_WALK_MORNING;
        } else if (time <= 2) {
            which = WILD_LIST_WALK_DAY;
        } else {
            which = WILD_LIST_WALK_NIGHT;
        }
        if (t->landSwarm.species && SwarmActive(fsys, 0)) {
            special[ns].species = t->landSwarm.species;
            special[ns].minLevel = t->landSwarm.minLevel;
            special[ns].maxLevel = t->landSwarm.maxLevel;
            special[ns++].weight = SHARE_LAND_SWARM;
        }
        int radio = ov02_GetRadioMusicPlayingSeq();
        if (radio == RADIO_HOENN_SOUNDS || radio == RADIO_SINNOH_SOUNDS) {
            const WildExtOne *sound = radio == RADIO_HOENN_SOUNDS ? t->hoennSound : t->sinnohSound;
            for (u8 i = 0; i < 2; i++) {
                if (sound[i].species) {
                    special[ns].species = sound[i].species;
                    special[ns].minLevel = sound[i].minLevel;
                    special[ns].maxLevel = sound[i].maxLevel;
                    special[ns++].weight = SHARE_SOUND;
                }
            }
        }
        break;
    }
    case ENC_TYPE_SURF:
        which = WILD_LIST_SURF;
        if (t->surfSwarm.species && SwarmActive(fsys, 1)) {
            special[ns].species = t->surfSwarm.species;
            special[ns].minLevel = t->surfSwarm.minLevel;
            special[ns].maxLevel = t->surfSwarm.maxLevel;
            special[ns++].weight = SHARE_SURF_SWARM;
        }
        break;
    case ENC_TYPE_FISH:
        if (rodType < 0 || rodType > 2) {
            rodType = 0;
        }
        which = WILD_LIST_OLD_ROD + rodType;
        if (t->fishSwarm && SwarmActive(fsys, 2)) {
            // as in the original game a swarm replaces the night-fishing Pokémon
            special[ns].species = t->fishSwarm;
            special[ns].minLevel = t->fishSwarmLevels[rodType][0];
            special[ns].maxLevel = t->fishSwarmLevels[rodType][1];
            special[ns++].weight = sFishSwarmShare[rodType];
        } else if (t->nightFish && rodType > 0 && arm9_GF_RTC_GetTimeOfDay() >= 3) {
            special[ns].species = t->nightFish;
            special[ns].minLevel = t->nightFishLevels[rodType - 1][0];
            special[ns].maxLevel = t->nightFishLevels[rodType - 1][1];
            special[ns++].weight = sNightFishShare[rodType];
        }
        break;
    case ENC_TYPE_ROCK_SMASH:
    default:
        which = WILD_LIST_ROCK_SMASH;
        break;
    }

    for (u8 i = 0; i < which; i++) {
        list += t->count[i];
    }
    for (u8 i = 0; i < ns; i++) {
        shares += special[i].weight;
    }
    if (shares < 1000) {
        AddList(c, &n, list, t->count[which], 1000 - shares);
    }
    for (u8 i = 0; i < ns; i++) {
        AddCandidate(c, &n, special[i].species, special[i].minLevel, special[i].maxLevel, special[i].weight * 1000);
    }
    return n;
}

BOOL LONG_CALL WildExt_SetEncountData(void *leadMon, int rodType, EncounterGenState *gen, EncounterSlot *encSlots, u8 encType, int battler, void *battleSetup)
{
    WildCandidate c[MAX_CANDIDATES];
    u8 n = 0;
    BOOL ordinaryTree = sHeadbuttOrdinaryTree;
    FieldSystem *fsys = gFieldSysPtr;
    void *data = NULL;

    sHeadbuttOrdinaryTree = FALSE;

    if (encType == ENC_TYPE_HEADBUTT) {
        data = AllocAndReadWholeNarcMemberByIdPair(ARC_HEADBUTT, HEADBUTT_EXT_FIRST_MEMBER + fsys->location->mapId, HEAP_ID_FIELD2);
        const HeadbuttExtTable *t = data;
        if (t != NULL && t->magic == HEADBUTT_EXT_MAGIC) {
            if (ordinaryTree) {
                AddList(c, &n, t->slots, t->countTrees, 1);
            } else {
                AddList(c, &n, t->slots + t->countTrees, t->countSpecial, 1);
            }
        } else {
            n = VanillaCandidates(c, encSlots, encType);
        }
    } else {
        u32 bank = arm9_MapHeader_GetWildEncounterBank(fsys->location->mapId);
        data = AllocAndReadWholeNarcMemberByIdPair(ARC_WILD_ENCOUNTERS, WILD_EXT_FIRST_MEMBER + bank, HEAP_ID_FIELD2);
        const WildExtTable *t = data;
        if (t != NULL && t->magic == WILD_EXT_MAGIC) {
            n = ExtCandidates(fsys, c, t, encType, rodType);
        } else {
            n = VanillaCandidates(c, encSlots, encType);
        }
    }
    if (data != NULL) {
        sys_FreeMemoryEz(data);
    }
    if (n == 0) {
        return FALSE;
    }

    u16 ability = gen->isEgg ? 0 : GetMonData(leadMon, MON_DATA_ABILITY, NULL);
    int pick = -1;
    u8 abilityType = FieldAbilityType(ability);
    if (abilityType != 0xFF) {
        pick = AbilityPick(c, n, abilityType);
    }
    if (pick < 0) {
        u32 total = 0;
        for (u8 i = 0; i < n; i++) {
            total += c[i].weight;
        }
        u32 r = Rand32() % total;
        for (pick = 0; pick < n - 1; pick++) {
            if (r < c[pick].weight) {
                break;
            }
            r -= c[pick].weight;
        }
    }

    u16 species = c[pick].species;
    u8 level;
    if ((ability == ABILITY_HUSTLE || ability == ABILITY_VITAL_SPIRIT || ability == ABILITY_PRESSURE) && LCRandRange(2) != 0) {
        // the highest level this Pokémon can have here
        level = c[pick].maxLevel;
        for (u8 i = 0; i < n; i++) {
            if (c[i].species == species && c[i].maxLevel > level) {
                level = c[i].maxLevel;
            }
        }
    } else {
        level = c[pick].minLevel + LCRandRange(c[pick].maxLevel - c[pick].minLevel + 1);
    }

    if ((species & 0x7FF) == SPECIES_UNOWN && !ov02_CanGenerateUnownEncounter(gen)) {
        return FALSE;
    }
    if (ov02_DoesAbilitySuppressEncounter(gen, leadMon, level)) {
        return FALSE;
    }
    if (ov02_DoesRepelSuppressEncounter(level, gen) == TRUE) {
        return FALSE;
    }
    ov02_GenerateWildNonShinyAndAddToParty(species, level, battler, FALSE, gen, leadMon, battleSetup);
    return TRUE;
}

#endif // WILD_ENCOUNTER_LISTS
