#include "debug.h"
#include "types.h"

#include "overlay.h"
#include "field_extension_entries.h"

#include "constants/file.h"

#include "save.h"

struct LinkedOverlayList gLinkedOverlayList[] = {
    { OVERLAY_BATTLE, OVERLAY_BATTLE_EXTENSION },
    { OVERLAY_FIELD, OVERLAY_FIELD_EXTENSION },
    { OVERLAY_HALL_OF_FAME, OVERLAY_FIELD_EXTENSION },
    { OVERLAY_HALL_OF_FAME_PC, OVERLAY_FIELD_EXTENSION },
    { OVERLAY_POKEATHLON, OVERLAY_FIELD_EXTENSION },
    { OVERLAY_POKEWALKER, OVERLAY_FIELD_EXTENSION },
    { OVERLAY_POKEDEX, OVERLAY_POKEDEX_EXTENSION },
};

// entirely clean up overlays if the first one is being unloaded
u8 gCleanupOverlayList[][4] = {
    { OVERLAY_BATTLE_EXTENSION, OVERLAY_BATTLECONTROLLER_BEFOREMOVE, OVERLAY_SERVERBEFOREACT, OVERLAY_BATTLECONTROLLER_MOVEEND },
};

// if the first one is being loaded, attempt to unload the remaining ones first.  the first one takes priority over the others.
u8 gOverlayPriorityList[][2] = {
    { OVERLAY_POKEDEX, OVERLAY_BATTLECONTROLLER_BEFOREMOVE },
};

/*
 *  hg-engine's own table of the overlays loaded in main RAM, with room for MAX_ACTIVE_OVERLAYS (16) where the game's
 *  holds 8. (The other two regions, ITCM and DTCM, keep using the game's table: no hg-engine overlay goes there.)
 *
 *  A battle keeps 7 overlays loaded (6, 7 or 10, 12, 18, 129, 130, 132), so with the game's 8 every overlay hg-engine
 *  loads for one call had to push something out first: BeforeMove, ServerBeforeAct and ServerDoPostMoveEffects unloaded
 *  the Pokédex overlay (18, 91 KB) and reloaded it afterwards, and BattleFormChangeCheck, ServerFieldConditionCheck and
 *  BattleSystem_BufferMessage did the same with overlay 6. Reading those back from the card cost about 60 frames a turn.
 *
 *  The game's own table is only used by its overlay functions, which hg-engine replaces (HandleLoadOverlay and
 *  UnloadOverlayByID are hooked; GetLoadedOverlaysInRegion and CanOverlayBeLoaded are only called from the game's
 *  HandleLoadOverlay). The one overlay loaded through the game's code is the ARM9 extension (129, at boot, see
 *  armips/asm/syntheticoverlay.s), so the game's entries are copied over the first time this table is used.
 */
#define OVERLAY_REGION_MAIN 0

static PMiLoadedOverlay sOverlayTable[MAX_ACTIVE_OVERLAYS] = { 0 };
static u8 sOverlayTableReady = FALSE;

/*
 *  Overlays kept in memory after their caller unloads them (a bit per main-RAM table entry, instead of being freed), so
 *  the next call to the same overlay doesn't read it from the card again: during a battle hg-engine loads them for every
 *  call, e.g. SwitchInAbilityCheck and BattleFormChangeCheck a dozen times in a row when a turn starts. A kept overlay is
 *  freed as soon as another overlay needs its memory or its slot, and all of them when the battle ends. A kept overlay
 *  counts as not loaded for IsOverlayLoaded. Only overlays without data that changes are listed, so a kept one runs
 *  exactly as a freshly loaded copy would.
 */
static u16 sOverlayKept = 0;
_Static_assert(MAX_ACTIVE_OVERLAYS <= 16, "sOverlayKept has a bit per table entry");

static const u8 sKeepableOverlays[] = {
    OVERLAY_MOVEHITDEFENDERABILITYCHECK_SPECIFIC,
    OVERLAY_SWITCHINABILITYCHECK_SPECIFIC,
    OVERLAY_BTL_SCR_CMD_33_STATBUFFCHANGE,
    OVERLAY_CALCBASEDAMAGE,
    OVERLAY_BATTLEFORMCHANGECHECK,
    OVERLAY_CHECKDEFENDERITEMEFFECTONHIT,
    OVERLAY_SERVERFIELDCONDITIONCHECK,
    OVERLAY_BATTLESYSTEM_BUFFERMESSAGE,
    OVERLAY_BATTLECONTROLLER_MOVEEND,
    OVERLAY_SERVERHPCALC,
    OVERLAY_CALCULATEBALLSHAKES,
    OVERLAY_BTL_SCR_CMD_12D_TRYNEWMOVEEFFECT,
    OVERLAY_BATTLE_SELECTIONSCREENINPUT,
    OVERLAY_BATTLE_ABILITY_POPUP,
    OVERLAY_BATTLECONTROLLER_BEFOREMOVE,
    OVERLAY_SERVERBEFOREACT,
    OVERLAY_SERVERDOPOSTMOVEEFFECTS,
#ifdef TRAINER_AI_NEW_MECHANICS
    OVERLAY_TRAINER_AI,
#endif
};

static PMiLoadedOverlay *OverlayTable(u32 region)
{
    if (region != OVERLAY_REGION_MAIN) {
        return GetLoadedOverlaysInRegion(region);
    }
    if (!sOverlayTableReady) {
        PMiLoadedOverlay *vanilla = GetLoadedOverlaysInRegion(OVERLAY_REGION_MAIN);
        for (u32 i = 0; i < VANILLA_MAX_ACTIVE_OVERLAYS; i++) {
            sOverlayTable[i] = vanilla[i];
        }
        sOverlayTableReady = TRUE;
    }
    return sOverlayTable;
}

static u32 OverlayTableSize(u32 region)
{
    return region == OVERLAY_REGION_MAIN ? MAX_ACTIVE_OVERLAYS : VANILLA_MAX_ACTIVE_OVERLAYS;
}

static BOOL OverlayKept(u32 region, u32 i)
{
    return region == OVERLAY_REGION_MAIN && (sOverlayKept & (1 << i));
}

static void OverlayKept_Set(u32 region, u32 i, BOOL kept)
{
    if (region == OVERLAY_REGION_MAIN) {
        sOverlayKept = kept ? (sOverlayKept | (1 << i)) : (sOverlayKept & ~(1 << i));
    }
}

static BOOL OverlayIsKeepable(u32 ovyId)
{
    for (u32 i = 0; i < NELEMS(sKeepableOverlays); i++) {
        if (sKeepableOverlays[i] == ovyId) {
            return TRUE;
        }
    }
    return FALSE;
}

// RAM bounds of each overlay in the main-RAM table, remembered so overlap checks don't look them up (an overlay table
// read) every time
static void *sOverlayBounds[MAX_ACTIVE_OVERLAYS][2] = { 0 };

static BOOL EntryOverlaps(u32 region, u32 i, void *start, void *end)
{
    void *theirStart, *theirEnd;

    if (region != OVERLAY_REGION_MAIN || sOverlayBounds[i][1] == NULL) {
        if (!GetOverlayRamBounds(OverlayTable(region)[i].id, &theirStart, &theirEnd)) {
            return TRUE;
        }
        if (region == OVERLAY_REGION_MAIN) {
            sOverlayBounds[i][0] = theirStart;
            sOverlayBounds[i][1] = theirEnd;
        }
    } else {
        theirStart = sOverlayBounds[i][0];
        theirEnd = sOverlayBounds[i][1];
    }
    return start < theirEnd && theirStart < end;
}

/**
 *  @brief the game's CanOverlayBeLoaded for this table: FALSE if a loaded overlay uses any of [start, end)
 */
static BOOL OverlayCanBeLoaded(u32 region, void *start, void *end)
{
    PMiLoadedOverlay *table = OverlayTable(region);
    for (u32 i = 0; i < OverlayTableSize(region); i++) {
        if (table[i].active == TRUE && EntryOverlaps(region, i, start, end)) {
            return FALSE;
        }
    }
    return TRUE;
}

/**
 *  @brief frees the kept overlays in the way of an overlay at [start, end): every one using its memory, and one more if
 *         no slot is free
 */
static void OverlayKept_MakeRoom(u32 region, void *start, void *end)
{
    PMiLoadedOverlay *table = OverlayTable(region);
    BOOL slotFree = FALSE;
    u32 i;

    for (i = 0; i < OverlayTableSize(region); i++) {
        if (table[i].active == TRUE && OverlayKept(region, i) && EntryOverlaps(region, i, start, end)) {
            FreeOverlayAllocation(&table[i]);
            OverlayKept_Set(region, i, FALSE);
        }
        if (table[i].active != TRUE) {
            slotFree = TRUE;
        }
    }
    for (i = 0; i < OverlayTableSize(region) && !slotFree; i++) {
        if (table[i].active == TRUE && OverlayKept(region, i)) {
            FreeOverlayAllocation(&table[i]);
            OverlayKept_Set(region, i, FALSE);
            slotFree = TRUE;
        }
    }
}

/**
 *  @brief frees every kept overlay (when the battle ends)
 */
static void OverlayKept_FreeAll(void)
{
    PMiLoadedOverlay *table = OverlayTable(OVERLAY_REGION_MAIN);
    for (u32 i = 0; i < MAX_ACTIVE_OVERLAYS; i++) {
        if (table[i].active == TRUE && OverlayKept(OVERLAY_REGION_MAIN, i)) {
            FreeOverlayAllocation(&table[i]);
        }
    }
    sOverlayKept = 0;
}

#ifdef DEBUG_PRINT_OVERLAY_LOADS
inline static void PrintLoadedOverlays(u32 ovyId)
{
    u32 overlayRegion;
    PMiLoadedOverlay *loadedOverlays;
    overlayRegion = GetOverlayLoadDestination(ovyId);
    loadedOverlays = OverlayTable(overlayRegion);
    debug_printf("    Loaded overlays: ");
    for (u32 i = 0; i < OverlayTableSize(overlayRegion); i++) {
        if (loadedOverlays[i].active == TRUE) {
            debug_printf(i == 0 ? "%04d" : ", %04d", loadedOverlays[i].id);
        }
    }
    debug_printf("\n\0");
}
#endif

void LONG_CALL UnloadOverlayByID(u32 ovyId)
{
    u32 i, j = 0, k = 1, region;
    BOOL cleanupMode = FALSE;
    PMiLoadedOverlay *table;

unloadSecond:
    if (ovyId == OVERLAY_BATTLE_EXTENSION) { // the battle is ending: nothing kept for it may stay
        OverlayKept_FreeAll();
    }
    region = GetOverlayLoadDestination(ovyId);
    table = OverlayTable(region);
    for (i = 0; i < OverlayTableSize(region); i++) {
        if (table[i].active == TRUE && table[i].id == ovyId) {
            if (!cleanupMode && region == OVERLAY_REGION_MAIN && OverlayIsKeepable(ovyId) && IsOverlayLoaded(OVERLAY_BATTLE_EXTENSION)) {
                OverlayKept_Set(region, i, TRUE); // stays in memory until something needs its place (see sOverlayKept)
            } else {
                FreeOverlayAllocation(&table[i]);
                OverlayKept_Set(region, i, FALSE);
            }
            break;
        }
    }

#ifdef DEBUG_PRINT_OVERLAY_LOADS
    debug_printf("Freed overlay %d.\n", ovyId);
#endif // DEBUG_PRINT_OVERLAY_LOADS

    for (i = 0; i < NELEMS(gLinkedOverlayList); i++) {
        if (gLinkedOverlayList[i].first_id == ovyId) {
            ovyId = gLinkedOverlayList[i].ext_id;
            goto unloadSecond;
        }
    }

    // alright we want to clear overlays
    for (; j < NELEMS(gCleanupOverlayList); j++) {
        if (k >= NELEMS(gCleanupOverlayList[0])) {
            cleanupMode = FALSE;
            k = 1;
            continue; // increases j
        }
        if ((gCleanupOverlayList[j][0] == ovyId) || cleanupMode) {
            if (gCleanupOverlayList[j][k]) {
                ovyId = gCleanupOverlayList[j][k++];
                cleanupMode = TRUE;
#ifdef DEBUG_PRINT_OVERLAY_LOADS
                debug_printf("Cleaning up overlay %d linked to overlay %d... ", ovyId, gCleanupOverlayList[j][0]);
#endif // DEBUG_PRINT_OVERLAY_LOADS
                goto unloadSecond;
            } else {
                k = 1;
                continue; // increases j
            }
        }
    }
}

u32 LONG_CALL HandleLoadOverlay(u32 ovyId, u32 loadType)
{
    u32 result;
    u32 dmaBak = FS_DMA_NOT_USE;
    u32 overlayRegion;
    PMiLoadedOverlay *loadedOverlays;
    void *start, *end;
    u32 i;
#ifdef DEBUG_PRINT_OVERLAY_LOADS
    u32 countActive = 0;
#endif // DEBUG_PRINT_OVERLAY_LOADS

loadExtension:
    for (i = 0; i < NELEMS(gOverlayPriorityList); i++) {
        if (gOverlayPriorityList[i][0] == ovyId) {
            for (u32 j = 1; j < NELEMS(gOverlayPriorityList[0]); j++) {
#ifdef DEBUG_PRINT_OVERLAY_LOADS
                debug_printf("Overlay %d has priority over overlay %d--unloading the latter...\n", ovyId, gOverlayPriorityList[0][j]);
#endif // DEBUG_PRINT_OVERLAY_LOADS
                UnloadOverlayByID(gOverlayPriorityList[0][j]);
            }
        }
    }

    overlayRegion = GetOverlayLoadDestination(ovyId);
    loadedOverlays = OverlayTable(overlayRegion);

    for (i = 0; i < OverlayTableSize(overlayRegion); i++) { // kept in memory from an earlier call: use it as it is
        if (loadedOverlays[i].active == TRUE && loadedOverlays[i].id == ovyId && OverlayKept(overlayRegion, i)) {
            OverlayKept_Set(overlayRegion, i, FALSE);
            return TRUE; // (no keepable overlay has a linked extension)
        }
    }
    if (!GetOverlayRamBounds(ovyId, &start, &end)) {
        return FALSE;
    }
    OverlayKept_MakeRoom(overlayRegion, start, end);

    if (!OverlayCanBeLoaded(overlayRegion, start, end)) {
#ifdef DEBUG_PRINT_OVERLAY_LOADS
        debug_printf("ERROR: Can't load in overlay_%04d.bin.\n", ovyId);
        PrintLoadedOverlays(ovyId);
#endif // DEBUG_PRINT_OVERLAY_LOADS
        return FALSE;
    }

    for (i = 0; i < OverlayTableSize(overlayRegion); i++) {
        if (loadedOverlays[i].active == FALSE) {
            PMiLoadedOverlay *ovy = &loadedOverlays[i];
            ovy->active = TRUE;
            ovy->id = ovyId;
            OverlayKept_Set(overlayRegion, i, FALSE);
            if (overlayRegion == OVERLAY_REGION_MAIN) {
                sOverlayBounds[i][0] = start;
                sOverlayBounds[i][1] = end;
            }
            break;
        }
    }

#ifdef DEBUG_PRINT_OVERLAY_LOADS
    {
        for (u32 j = 0; j < OverlayTableSize(overlayRegion); j++) {
            countActive += loadedOverlays[j].active == TRUE;
        }
    }
#endif // DEBUG_PRINT_OVERLAY_LOADS

    if (i >= OverlayTableSize(overlayRegion)) {
#ifdef DEBUG_PRINT_OVERLAY_LOADS
        debug_printf("ERROR: Too many overlays!  Active count: %d\n", countActive);
        PrintLoadedOverlays(ovyId);
#endif // DEBUG_PRINT_OVERLAY_LOADS
        GF_ASSERT(0);
        return FALSE;
    }

    if (overlayRegion == 1 || overlayRegion == 2) {
        dmaBak = FS_SetDefaultDMA(FS_DMA_NOT_USE);
    }

    switch (loadType) {
    case 0:
        result = LoadOverlayNormal(0, ovyId);
        break;
    case 1:
        result = LoadOverlayNoInit(0, ovyId);
        break;
    case 2:
        result = LoadOverlayNoInitAsync(0, ovyId);
        break;
    default:
        GF_ASSERT(0);
        return FALSE;
    }

    if (overlayRegion == 1 || overlayRegion == 2) {
        FS_SetDefaultDMA(dmaBak);
    }

    if (result == FALSE) {
#ifdef DEBUG_PRINT_OVERLAY_LOADS
        debug_printf("Failed to load overlay_%04d.bin.\n", ovyId);
#endif // DEBUG_PRINT_OVERLAY_LOADS
        GF_ASSERT(0);
        return FALSE;
    }

    for (i = 0; i < NELEMS(gLinkedOverlayList); i++) {
        if (gLinkedOverlayList[i].first_id == ovyId) {
            ovyId = gLinkedOverlayList[i].ext_id;
            loadType = 2;
#ifdef DEBUG_PRINT_OVERLAY_LOADS
            debug_printf("Trying to load linked overlay_%04d.bin.\n", ovyId);
#endif // DEBUG_PRINT_OVERLAY_LOADS
            goto loadExtension;
        }
    }

    return TRUE;
}

/**
 *  @brief TRUE if the overlay is loaded and in use. A kept overlay (sOverlayKept) counts as unloaded: callers that put an
 *         overlay aside and load it back afterwards ("if X is loaded, unload it ... load X again") would otherwise load
 *         a kept overlay back as an active one that nobody unloads
 */
u32 LONG_CALL IsOverlayLoaded(u32 ovyId)
{
    u32 region = GetOverlayLoadDestination(ovyId);
    PMiLoadedOverlay *table = OverlayTable(region);

    for (u32 i = 0; i < OverlayTableSize(region); i++) {
        if (table[i].active == TRUE && table[i].id == ovyId && !OverlayKept(region, i)) {
            return 1;
        }
    }

    return 0;
}

/**
 *  @brief the field extension's entry table, or NULL when the field extension is not loaded
 *  @see   include/field_extension_entries.h
 */
const struct FieldExtensionEntries *FieldExtensionEntries_Get(void)
{
    const struct FieldExtensionEntries *entries = (const struct FieldExtensionEntries *)FIELD_EXTENSION_ENTRIES_ADDR;
    if (!IsOverlayLoaded(OVERLAY_FIELD_EXTENSION) || entries->magic != FIELD_EXTENSION_ENTRIES_MAGIC) {
        return NULL;
    }
    return entries;
}
