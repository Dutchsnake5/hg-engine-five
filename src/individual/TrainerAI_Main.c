#include "../../include/types.h"
#include "../../include/battle.h"
#include "../../include/config.h"
#include "../../include/constants/ability.h"
#include "../../include/constants/battle_constants.h"
#include "../../include/constants/hold_item_effects.h"
#include "../../include/constants/item.h"
#include "../../include/constants/move_effects.h"
#include "../../include/constants/moves.h"

/**
 *  TRAINER_AI_NEW_MECHANICS: the trainer AI's turn (pret's TrainerAI_Main), run from this overlay so the game's own AI
 *  script also understands the mechanics added after Gen 4. Loaded at 0x021FE000 (right after ServerBeforeAct, a place
 *  no overlay loaded in a normal battle uses) only while an AI battler picks its move: see TrainerAI_Main_Hook in
 *  src/battle/ai.c. 16 KB fit there (linker/TrainerAI_Main.ld).
 *
 *  What it adds to the vanilla AI (pret pokeheartgold src/battle/trainer_ai.c, the script in overlay 10):
 *  1. the script sees newer move effects as the Gen 4 effect it already has a routine for (sAIEffectAlias), e.g.
 *     Quiver Dance as Calm Mind, Shell Smash as Dragon Dance, Snowscape as Hail, Strength Sap as Recover;
 *  2. LoadCurrentWeather knows snow (as hail) and the primal weathers, IfSideCondition knows Tailwind (hg-engine keeps
 *     it in sp->tailwindCount), IfStatus counts frostbite as a burn-like status (FROSTBITE reuses the freeze bit);
 *  3. after each move's script has run, AIExt_ScoreMove adds rules for what the script can't know: immunities from
 *     newer abilities and types (the move effectiveness display's logic), terrains, primal weather, field effects that
 *     are already up, and newer moves that fail or are wasted in the situation.
 *
 *  Tools\difficulty\runner\trainer_ai.js (the difficulty suite's copy of the AI) mirrors all of this: keep them in step.
 *
 *  AIExt_Entry must stay the overlay's first instruction (section .init, first in the linker file): the hooks call it there.
 */

#ifdef TRAINER_AI_NEW_MECHANICS

typedef void (*AICmdFunc)(struct BattleSystem *bsys, struct BattleStruct *sp);

// overlay 10 / 12 (pret names)
#define OV10_TrainerAI_Init           ((void (*)(struct BattleSystem *, struct BattleStruct *, u8, u8))(0x0221BE20 | 1))
#define OV10_TrainerAI_MainSingles    ((u8(*)(struct BattleSystem *, struct BattleStruct *))(0x0221BF44 | 1))
#define OV10_TrainerAI_MainDoubles    ((u8(*)(struct BattleSystem *, struct BattleStruct *))(0x0221C038 | 1))
#define OV10_sAICommandTable          ((const AICmdFunc *)0x0222B0B4)
#define OV12_GetRandomOpposingBattler ((u8(*)(struct BattleSystem *, struct BattleStruct *, int))(0x02253DA0 | 1))

#define AI_EVAL_STEP_INIT 0
#define AI_EVAL_STEP_EVAL 1
#define AI_EVAL_STEP_END  2

#define AI_STATUS_FLAG_DONE     (1 << 0)
#define AI_STATUS_FLAG_ESCAPE   (1 << 1)
#define AI_STATUS_FLAG_SAFARI   (1 << 2)
#define AI_STATUS_FLAG_BREAK    (1 << 3)
#define AI_STATUS_FLAG_CONTINUE (1 << 4)

#define AI_BATTLER_DEFENDER          0
#define AI_BATTLER_ATTACKER          1
#define AI_BATTLER_DEFENDER_PARTNER  2
#define AI_BATTLER_ATTACKER_PARTNER  3

#define AI_WEATHER_CLEAR     0
#define AI_WEATHER_SUNNY     1
#define AI_WEATHER_RAINING   2
#define AI_WEATHER_SANDSTORM 3
#define AI_WEATHER_HAILING   4
#define AI_WEATHER_DEEP_FOG  5

// AI flag bits (the script run for each)
#define AI_FLAG_BIT_BASIC  0
#define AI_FLAG_BIT_EXPERT 2

// opcodes of the commands replaced here (pret's AICmd enum)
#define AICMD_IF_STATUS                      0x09
#define AICMD_IF_NOT_STATUS                  0x0A
#define AICMD_IF_SIDE_CONDITION              0x0F
#define AICMD_IF_NOT_SIDE_CONDITION          0x10
#define AICMD_LOAD_CURRENT_MOVE_EFFECT       0x28
#define AICMD_LOAD_CURRENT_WEATHER           0x2E
#define AICMD_IF_CURRENT_MOVE_EFFECT_EQUAL   0x2F
#define AICMD_IF_CURRENT_MOVE_EFFECT_NOT_EQ  0x30
#define AICMD_IF_MOVE_EFFECT_KNOWN           0x39
#define AICMD_IF_MOVE_EFFECT_NOT_KNOWN       0x3A
#define AICMD_LOAD_EFFECT_OF_LOADED_MOVE     0x49

// score changes, the vanilla script's own amounts
#define SCORE_USELESS     (-10)
#define SCORE_FAILS       (-12)

#ifdef MOVE_EFFECTIVENESS_DISPLAY
BOOL LONG_CALL EffDisplay_MoveIsImmune(struct BattleSystem *bsys, int attacker, int defender, u32 move);
#endif
BOOL LONG_CALL IsClientGrounded(struct BattleStruct *sp, u32 client_no);

static u8 AIExt_Main(struct BattleSystem *bsys, int battler);
static void AIExt_EvaluateMoves(struct BattleSystem *bsys, struct BattleStruct *sp);

/**
 *  @brief the overlay's entry point (its first instruction): 0 = TrainerAI_Main(bsys, battler), 1 = the move
 *         evaluation loop overlay 10's TrainerAI_MainSingles/Doubles call (bsys, sp)
 */
__attribute__((section(".init"))) u32 AIExt_Entry(int which, struct BattleSystem *bsys, void *arg)
{
    if (which == 0) {
        return AIExt_Main(bsys, (int)arg);
    }
    AIExt_EvaluateMoves(bsys, (struct BattleStruct *)arg);
    return 0;
}

// ---- newer move effects as the Gen 4 effect the script has a routine for ------------------------------------------

static const u16 sAIEffectAlias[][2] = {
    { MOVE_EFFECT_ATK_ACC_UP, MOVE_EFFECT_ATK_UP }, // Hone Claws
    { MOVE_EFFECT_AUTOTOMIZE, MOVE_EFFECT_SPEED_UP_2 },
    { MOVE_EFFECT_SP_ATK_SP_DEF_SPEED_UP, MOVE_EFFECT_SP_ATK_SP_DEF_UP }, // Quiver Dance as Calm Mind
    { MOVE_EFFECT_ATK_DEF_ACC_UP, MOVE_EFFECT_ATK_DEF_UP }, // Coil as Bulk Up
    { MOVE_EFFECT_SPEED_UP_2_ATK_UP, MOVE_EFFECT_ATK_SPEED_UP }, // Shift Gear as Dragon Dance
    { MOVE_EFFECT_ATK_SP_ATK_SPEED_UP_2_DEF_SP_DEF_DOWN, MOVE_EFFECT_ATK_SPEED_UP }, // Shell Smash
    { MOVE_EFFECT_USER_DEF_SP_DEF_SPEED_DOWN_HIT, MOVE_EFFECT_USER_DEF_SP_DEF_DOWN_HIT }, // V-create as Close Combat
    { MOVE_EFFECT_ATK_SP_ATK_UP, MOVE_EFFECT_ATK_UP }, // Work Up
    { MOVE_EFFECT_WEATHER_SNOW, MOVE_EFFECT_WEATHER_HAIL }, // Snowscape
    { MOVE_EFFECT_DEF_UP_3, MOVE_EFFECT_DEF_UP_2 }, // Cotton Guard
    { MOVE_EFFECT_SP_ATK_UP_3, MOVE_EFFECT_SP_ATK_UP_2 }, // Tail Glow
    { MOVE_EFFECT_ATK_DEF_SPEED_UP, MOVE_EFFECT_ATK_SPEED_UP }, // Victory Dance
    { MOVE_EFFECT_RAISE_ALL_STATS_LOSE_THIRD_MAX_HP, MOVE_EFFECT_ATK_SPEED_UP }, // Clangorous Soul
    { MOVE_EFFECT_RECOVER_THREE_QUARTERS_DAMAGE_DEALT, MOVE_EFFECT_RECOVER_HALF_DAMAGE_DEALT }, // Draining Kiss
    { MOVE_EFFECT_RECOVER_HALF_DAMAGE_DEALT_BURN_HIT, MOVE_EFFECT_RECOVER_HALF_DAMAGE_DEALT }, // Matcha Gotcha
    { MOVE_EFFECT_ATK_SP_ATK_DOWN, MOVE_EFFECT_ATK_DOWN }, // Noble Roar, Tearful Look
    { MOVE_EFFECT_QUARTER_HP, MOVE_EFFECT_HALVE_HP }, // Guardian of Alola as Super Fang
    { MOVE_EFFECT_TAKE_HEART, MOVE_EFFECT_SP_ATK_SP_DEF_UP },
    { MOVE_EFFECT_TIDY_UP, MOVE_EFFECT_ATK_SPEED_UP },
    { MOVE_EFFECT_FIRST_TURN_ONLY, MOVE_EFFECT_ALWAYS_FLINCH_FIRST_TURN_ONLY }, // First Impression as Fake Out
    { MOVE_EFFECT_STRENGTH_SAP, MOVE_EFFECT_RESTORE_HALF_HP },
    { MOVE_EFFECT_LIFE_DEW, MOVE_EFFECT_RESTORE_HALF_HP },
    { MOVE_EFFECT_HEAL_QUARTER_AND_CURE_TEAM, MOVE_EFFECT_RESTORE_HALF_HP }, // Jungle Healing, Lunar Blessing
    { MOVE_EFFECT_HOWL, MOVE_EFFECT_ATK_UP },
    { MOVE_EFFECT_LASER_FOCUS, MOVE_EFFECT_CRIT_UP_2 }, // as Focus Energy
    { MOVE_EFFECT_RECOIL_HALF_MAX_HP, MOVE_EFFECT_RECOIL_HALF }, // Chloroblast
    { MOVE_EFFECT_NO_RETREAT, MOVE_EFFECT_ATK_SPEED_UP },
    { MOVE_EFFECT_CHILLY_RECEPTION, MOVE_EFFECT_WEATHER_HAIL },
};

static u32 AIExt_ScriptEffect(struct BattleStruct *sp, u32 move)
{
    u32 effect = sp->moveTbl[move].effect;

    for (u32 i = 0; i < NELEMS(sAIEffectAlias); i++) {
        if (sAIEffectAlias[i][0] == effect) {
            return sAIEffectAlias[i][1];
        }
    }
    return effect;
}

// ---- the replaced script commands ----------------------------------------------------------------------------------

static int AIScript_Read(struct BattleStruct *sp)
{
    return (int)sp->ai_seq_work[sp->ai_seq_address++];
}

static u8 AIScript_Battler(struct BattleStruct *sp, int inBattler)
{
    switch (inBattler) {
    case AI_BATTLER_ATTACKER:
        return sp->aiWorkTable.ai_attack_client;
    case AI_BATTLER_ATTACKER_PARTNER:
        return sp->aiWorkTable.ai_attack_client ^ 2;
    case AI_BATTLER_DEFENDER_PARTNER:
        return sp->aiWorkTable.ai_defence_client ^ 2;
    case AI_BATTLER_DEFENDER:
    default:
        return sp->aiWorkTable.ai_defence_client;
    }
}

// FROSTBITE keeps frostbite in the freeze bit: show it to the script as a burn-like status (Refresh and Facade
// treat it like a burn; nothing in the script means "frozen solid" by it any more)
static u32 AIExt_Status(struct BattleStruct *sp, int battler)
{
    u32 status = sp->battlemon[battler].condition;
#ifdef FROSTBITE
    if (status & STATUS_FREEZE) {
        status |= STATUS_BURN;
    }
#endif
    return status;
}

// Tailwind: hg-engine counts it in sp->tailwindCount and never sets the vanilla side flag the script checks
static u32 AIExt_SideConditions(struct BattleStruct *sp, int battler)
{
    int side = battler & 1;
    u32 flags = sp->side_condition[side];

    if (sp->tailwindCount[side]) {
        flags |= SIDE_STATUS_TAILWIND;
    }
    return flags;
}

static BOOL AIExt_KnowsEffect(struct BattleStruct *sp, int inBattler, u32 effect)
{
    u8 battler = AIScript_Battler(sp, inBattler);

    for (int i = 0; i < 4; i++) {
        u32 move;
        if (inBattler == AI_BATTLER_ATTACKER) {
            move = sp->battlemon[battler].move[i];
        } else {
            move = sp->aiWorkTable.ai_defence_use_move[battler][i];
        }
        if (move && AIExt_ScriptEffect(sp, move) == effect) {
            return TRUE;
        }
    }
    return FALSE;
}

/**
 *  @brief run one script command: the replaced ones here, every other one from overlay 10's table
 */
static void AIExt_RunCommand(struct BattleSystem *bsys, struct BattleStruct *sp)
{
    struct BattleAIWorkTable *ai = &sp->aiWorkTable;
    u32 cmd = sp->ai_seq_work[sp->ai_seq_address];
    int inBattler, jump;
    u32 value;

    switch (cmd) {
    case AICMD_IF_STATUS:
    case AICMD_IF_NOT_STATUS:
        sp->ai_seq_address++;
        inBattler = AIScript_Read(sp);
        value = AIScript_Read(sp);
        jump = AIScript_Read(sp);
        if (((AIExt_Status(sp, AIScript_Battler(sp, inBattler)) & value) != 0) == (cmd == AICMD_IF_STATUS)) {
            sp->ai_seq_address += jump;
        }
        break;
    case AICMD_IF_SIDE_CONDITION:
    case AICMD_IF_NOT_SIDE_CONDITION:
        sp->ai_seq_address++;
        inBattler = AIScript_Read(sp);
        value = AIScript_Read(sp);
        jump = AIScript_Read(sp);
        if (((AIExt_SideConditions(sp, AIScript_Battler(sp, inBattler)) & value) != 0) == (cmd == AICMD_IF_SIDE_CONDITION)) {
            sp->ai_seq_address += jump;
        }
        break;
    case AICMD_LOAD_CURRENT_MOVE_EFFECT:
        sp->ai_seq_address++;
        ai->ai_calc_work = AIExt_ScriptEffect(sp, ai->ai_move_no);
        break;
    case AICMD_LOAD_CURRENT_WEATHER:
        // as pret's, with hg-engine's masks (heavy rain counts as rain, extremely harsh sunlight as sun) and snow as hail
        sp->ai_seq_address++;
        value = sp->field_condition;
        ai->ai_calc_work = AI_WEATHER_CLEAR;
        if (value & FIELD_CONDITION_RAIN_ALL) {
            ai->ai_calc_work = AI_WEATHER_RAINING;
        }
        if (value & FIELD_CONDITION_SANDSTORM_ALL) {
            ai->ai_calc_work = AI_WEATHER_SANDSTORM;
        }
        if (value & FIELD_CONDITION_SUN_ALL) {
            ai->ai_calc_work = AI_WEATHER_SUNNY;
        }
        if (value & (FIELD_CONDITION_HAIL_ALL | FIELD_CONDITION_SNOW_ALL)) {
            ai->ai_calc_work = AI_WEATHER_HAILING;
        }
        if (value & FIELD_CONDITION_FOG) {
            ai->ai_calc_work = AI_WEATHER_DEEP_FOG;
        }
        break;
    case AICMD_IF_CURRENT_MOVE_EFFECT_EQUAL:
    case AICMD_IF_CURRENT_MOVE_EFFECT_NOT_EQ:
        sp->ai_seq_address++;
        value = AIScript_Read(sp);
        jump = AIScript_Read(sp);
        if ((AIExt_ScriptEffect(sp, ai->ai_move_no) == value) == (cmd == AICMD_IF_CURRENT_MOVE_EFFECT_EQUAL)) {
            sp->ai_seq_address += jump;
        }
        break;
    case AICMD_IF_MOVE_EFFECT_KNOWN:
    case AICMD_IF_MOVE_EFFECT_NOT_KNOWN:
        sp->ai_seq_address++;
        inBattler = AIScript_Read(sp);
        value = AIScript_Read(sp);
        jump = AIScript_Read(sp);
        // as pret's: only the attacker (its own moves) and the defender (its moves seen so far) are looked at
        if (inBattler == AI_BATTLER_ATTACKER || inBattler == AI_BATTLER_DEFENDER) {
            if (AIExt_KnowsEffect(sp, inBattler, value) == (cmd == AICMD_IF_MOVE_EFFECT_KNOWN)) {
                sp->ai_seq_address += jump;
            }
        }
        break;
    case AICMD_LOAD_EFFECT_OF_LOADED_MOVE:
        sp->ai_seq_address++;
        ai->ai_calc_work = AIExt_ScriptEffect(sp, ai->ai_calc_work);
        break;
    default:
        OV10_sAICommandTable[cmd](bsys, sp);
        break;
    }
}

// ---- rules the script can't express ------------------------------------------------------------------------------

static void AIExt_AddScore(struct BattleStruct *sp, int value)
{
    // as AICmd_AddToMoveScore (s8 score, never below 0)
    s8 *score = &sp->aiWorkTable.ai_move_point[sp->aiWorkTable.ai_move_pos];
    *score += value;
    if (*score < 0) {
        *score = 0;
    }
}

static BOOL AIExt_IsDoubles(struct BattleSystem *bsys)
{
    return (BattleTypeGet(bsys) & BATTLE_TYPE_DOUBLES) != 0;
}

// the target has shown (used) a move matching the test
static BOOL AIExt_TargetShowed(struct BattleStruct *sp, int target, BOOL (*test)(struct BattleStruct *sp, u32 move))
{
    for (int i = 0; i < 4; i++) {
        u32 move = sp->aiWorkTable.ai_defence_use_move[target][i];
        if (move && test(sp, move)) {
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL AIExt_IsPriorityMove(struct BattleStruct *sp, u32 move)
{
    return sp->moveTbl[move].priority > 0;
}

static BOOL AIExt_IsSpreadMove(struct BattleStruct *sp, u32 move)
{
    return (sp->moveTbl[move].target & (RANGE_ALL_ADJACENT | RANGE_ADJACENT_OPPONENTS)) != 0;
}

static BOOL AIExt_IsStatusMove(struct BattleStruct *sp, u32 move)
{
    return sp->moveTbl[move].split == SPLIT_STATUS;
}

// the move's priority as the battle will see it (Prankster, Gale Wings)
static int AIExt_Priority(struct BattleStruct *sp, int attacker, u32 move, u32 moveType)
{
    int priority = sp->moveTbl[move].priority;
    u32 ability = GetBattlerAbility(sp, attacker);

    if (ability == ABILITY_PRANKSTER && sp->moveTbl[move].split == SPLIT_STATUS) {
        priority++;
    }
    if (ability == ABILITY_GALE_WINGS && moveType == TYPE_FLYING && (u32)sp->battlemon[attacker].hp == sp->battlemon[attacker].maxhp) {
        priority++;
    }
    return priority;
}

static int AIExt_PositiveStages(struct BattleStruct *sp, int battler)
{
    int sum = 0;

    for (int i = STAT_ATTACK; i < 8; i++) {
        if (sp->battlemon[battler].states[i] > 6) {
            sum += sp->battlemon[battler].states[i] - 6;
        }
    }
    return sum;
}

static BOOL AIExt_HasStatChanges(struct BattleStruct *sp, int battler)
{
    for (int i = STAT_ATTACK; i < 8; i++) {
        if (sp->battlemon[battler].states[i] != 6) {
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL AIExt_KnowsDamagingMoveOfType(struct BattleStruct *sp, int battler, u32 type)
{
    for (int i = 0; i < 4; i++) {
        u32 move = sp->battlemon[battler].move[i];
        if (move && sp->moveTbl[move].power && GetAdjustedMoveType(sp, battler, move) == type) {
            return TRUE;
        }
    }
    return FALSE;
}

static u32 AIExt_TerrainOfMove(u32 move)
{
    switch (move) {
    case MOVE_GRASSY_TERRAIN:
        return GRASSY_TERRAIN;
    case MOVE_MISTY_TERRAIN:
        return MISTY_TERRAIN;
    case MOVE_ELECTRIC_TERRAIN:
        return ELECTRIC_TERRAIN;
    case MOVE_PSYCHIC_TERRAIN:
        return PSYCHIC_TERRAIN;
    }
    return TERRAIN_NONE;
}

static BOOL AIExt_IsWeatherMove(u32 effect)
{
    switch (effect) {
    case MOVE_EFFECT_WEATHER_RAIN:
    case MOVE_EFFECT_WEATHER_SUN:
    case MOVE_EFFECT_WEATHER_SANDSTORM:
    case MOVE_EFFECT_WEATHER_HAIL:
    case MOVE_EFFECT_WEATHER_SNOW:
    case MOVE_EFFECT_CHILLY_RECEPTION:
        return TRUE;
    }
    return FALSE;
}

// status moves Misty Terrain stops on a grounded target (non-volatile status conditions, confusion, Yawn)
static BOOL AIExt_IsStatusConditionMove(u32 effect)
{
    switch (effect) {
    case MOVE_EFFECT_STATUS_SLEEP:
    case MOVE_EFFECT_STATUS_SLEEP_NEXT_TURN:
    case MOVE_EFFECT_STATUS_POISON:
    case MOVE_EFFECT_STATUS_BADLY_POISON:
    case MOVE_EFFECT_STATUS_PARALYZE:
    case MOVE_EFFECT_STATUS_BURN:
    case MOVE_EFFECT_STATUS_FROSTBITE:
    case MOVE_EFFECT_STATUS_CONFUSE:
    case MOVE_EFFECT_CONFUSE_ALL_ADJACENT:
    case MOVE_EFFECT_ATK_UP_2_STATUS_CONFUSION:
    case MOVE_EFFECT_SP_ATK_UP_CAUSE_CONFUSION:
        return TRUE;
    }
    return FALSE;
}

// moves that only work on an ally (or that are wasted on a single opponent)
static BOOL AIExt_IsAllyOnlyMove(u32 effect)
{
    switch (effect) {
    case MOVE_EFFECT_HEAL_TARGET:
    case MOVE_EFFECT_FLORAL_HEALING:
    case MOVE_EFFECT_COACHING:
    case MOVE_EFFECT_DECORATE:
    case MOVE_EFFECT_RAISE_TARGET_SP_DEF:
    case MOVE_EFFECT_DRAGON_CHEER:
    case MOVE_EFFECT_ALLY_SWITCH:
    case MOVE_EFFECT_AFTER_YOU:
    case MOVE_EFFECT_QUASH:
    case MOVE_EFFECT_INSTRUCT:
        return TRUE;
    }
    return FALSE;
}

/**
 *  @brief Basic (flag bit 0): moves that fail or do nothing right now
 */
static void AIExt_ScoreBasic(struct BattleSystem *bsys, struct BattleStruct *sp, int attacker, int target, u32 move)
{
    struct BattleMove *data = &sp->moveTbl[move];
    u32 effect = data->effect;
    u32 moveType = GetAdjustedMoveType(sp, attacker, move);
    BOOL targetIsFoe = (attacker & 1) != (target & 1);
    BOOL targetGrounded = IsClientGrounded(sp, target);
    u32 terrain = sp->terrainOverlay.numberOfTurnsLeft ? sp->terrainOverlay.type : TERRAIN_NONE;
    u32 field = sp->field_condition;

#ifdef MOVE_EFFECTIVENESS_DISPLAY
    // immunities: types (incl. Tera, Ring Target, Scrappy, strong winds...) and abilities, newer ones too (Sap Sipper,
    // Storm Drain, Earth Eater, Bulletproof, Good as Gold, Magic Bounce, Prankster vs Dark, Dazzling, powder...)
    if (targetIsFoe && EffDisplay_MoveIsImmune(bsys, attacker, target, move)) {
        AIExt_AddScore(sp, SCORE_FAILS);
        return;
    }
#endif

    // primal weather: the move fails
    if (data->power) {
        if ((field & FIELD_CONDITION_EXTREMELY_HARSH_SUNLIGHT) && moveType == TYPE_WATER) {
            AIExt_AddScore(sp, SCORE_FAILS);
            return;
        }
        if ((field & FIELD_CONDITION_HEAVY_RAIN) && moveType == TYPE_FIRE) {
            AIExt_AddScore(sp, SCORE_FAILS);
            return;
        }
    }
    if (AIExt_IsWeatherMove(effect) && (field & (FIELD_CONDITION_EXTREMELY_HARSH_SUNLIGHT | FIELD_CONDITION_HEAVY_RAIN | FIELD_CONDITION_STRONG_WINDS))) {
        AIExt_AddScore(sp, SCORE_USELESS);
        return;
    }

    // terrains on a grounded opponent
    if (targetIsFoe && targetGrounded) {
        if (terrain == PSYCHIC_TERRAIN && AIExt_Priority(sp, attacker, move, moveType) > 0) {
            AIExt_AddScore(sp, SCORE_FAILS);
            return;
        }
        if (data->split == SPLIT_STATUS) {
            if (terrain == ELECTRIC_TERRAIN && (effect == MOVE_EFFECT_STATUS_SLEEP || effect == MOVE_EFFECT_STATUS_SLEEP_NEXT_TURN)) {
                AIExt_AddScore(sp, SCORE_USELESS);
                return;
            }
            if (terrain == MISTY_TERRAIN && AIExt_IsStatusConditionMove(effect)) {
                AIExt_AddScore(sp, SCORE_USELESS);
                return;
            }
        }
    }

    if (!AIExt_IsDoubles(bsys) && AIExt_IsAllyOnlyMove(effect)) {
        AIExt_AddScore(sp, SCORE_USELESS);
        return;
    }

    switch (effect) {
    case MOVE_EFFECT_APPLY_TERRAINS:
        if (terrain == AIExt_TerrainOfMove(move)) {
            AIExt_AddScore(sp, SCORE_USELESS);
        }
        break;
    case MOVE_EFFECT_END_TERRAIN:
        if (move == MOVE_STEEL_ROLLER && terrain == TERRAIN_NONE) { // Steel Roller fails without a terrain
            AIExt_AddScore(sp, SCORE_USELESS);
        }
        break;
    case MOVE_EFFECT_MAGIC_ROOM:
        if (sp->magicRoomCounter) {
            AIExt_AddScore(sp, SCORE_USELESS);
        }
        break;
    case MOVE_EFFECT_WONDER_ROOM:
        if (sp->wonderRoomTurns) {
            AIExt_AddScore(sp, SCORE_USELESS);
        }
        break;
    case MOVE_EFFECT_SET_AURORA_VEIL:
        if (!(field & (FIELD_CONDITION_HAIL_ALL | FIELD_CONDITION_SNOW_ALL)) || (sp->side_condition[attacker & 1] & SIDE_STATUS_AURORA_VEIL)) {
            AIExt_AddScore(sp, SCORE_USELESS);
        }
        break;
    case MOVE_EFFECT_STICKY_WEB:
        if (sp->side_condition[target & 1] & SIDE_STATUS_STICKY_WEB) {
            AIExt_AddScore(sp, SCORE_USELESS);
        }
        break;
    case MOVE_EFFECT_PROTECT_USER_SIDE:
        // in a single battle each guard only stops something the opponent has shown it uses
        if (!AIExt_IsDoubles(bsys)) {
            BOOL useful;
            switch (move) {
            case MOVE_QUICK_GUARD:
                useful = AIExt_TargetShowed(sp, target, AIExt_IsPriorityMove);
                break;
            case MOVE_WIDE_GUARD:
                useful = AIExt_TargetShowed(sp, target, AIExt_IsSpreadMove);
                break;
            case MOVE_CRAFTY_SHIELD:
                useful = AIExt_TargetShowed(sp, target, AIExt_IsStatusMove);
                break;
            default: // Mat Block: only on the user's first turn out, like Fake Out
                useful = sp->battlemon[attacker].moveeffect.fakeOutCount >= sp->total_turn;
                break;
            }
            if (!useful) {
                AIExt_AddScore(sp, SCORE_USELESS);
            }
        }
        break;
    case MOVE_EFFECT_VENOM_DRENCH:
        if (!(sp->battlemon[target].condition & STATUS_POISON_ALL)) {
            AIExt_AddScore(sp, SCORE_USELESS);
        }
        break;
    case MOVE_EFFECT_STRENGTH_SAP:
        if (sp->battlemon[target].states[STAT_ATTACK] == 0) {
            AIExt_AddScore(sp, SCORE_USELESS);
        }
        break;
    case MOVE_EFFECT_REMOVE_USER_FIRE_TYPE_HIT:
        if (!HasType(sp, attacker, TYPE_FIRE)) { // Burn Up
            AIExt_AddScore(sp, SCORE_FAILS);
        }
        break;
    case MOVE_EFFECT_REMOVE_USER_ELECTRIC_TYPE_HIT:
        if (!HasType(sp, attacker, TYPE_ELECTRIC)) { // Double Shock
            AIExt_AddScore(sp, SCORE_FAILS);
        }
        break;
    case MOVE_EFFECT_POLTERGEIST:
    case MOVE_EFFECT_CORROSIVE_GAS:
        if (sp->battlemon[target].item == ITEM_NONE) {
            AIExt_AddScore(sp, effect == MOVE_EFFECT_POLTERGEIST ? SCORE_FAILS : SCORE_USELESS);
        }
        break;
    case MOVE_EFFECT_TAR_SHOT:
        if (sp->tarShot & (1 << target)) {
            AIExt_AddScore(sp, SCORE_USELESS);
        }
        break;
    case MOVE_EFFECT_OCTOLOCK:
        if (sp->moveConditionsFlags[target].octolockFlags.isActive) {
            AIExt_AddScore(sp, SCORE_USELESS);
        }
        break;
    case MOVE_EFFECT_NO_RETREAT:
        if (sp->noRetreat & (1 << attacker)) {
            AIExt_AddScore(sp, SCORE_USELESS);
        }
        break;
    case MOVE_EFFECT_RAISE_ALL_STATS_LOSE_THIRD_MAX_HP:
        if ((u32)sp->battlemon[attacker].hp * 3 <= sp->battlemon[attacker].maxhp) { // Clangorous Soul fails
            AIExt_AddScore(sp, SCORE_USELESS);
        }
        break;
    case MOVE_EFFECT_CHANGE_TO_WATER_TYPE:
        if (sp->battlemon[target].type1 == TYPE_WATER && sp->battlemon[target].type2 == TYPE_WATER) { // Soak
            AIExt_AddScore(sp, SCORE_USELESS);
        }
        break;
    case MOVE_EFFECT_STATUS_FROSTBITE:
        if (sp->battlemon[target].condition || (sp->side_condition[target & 1] & SIDE_STATUS_SAFEGUARD)) {
            AIExt_AddScore(sp, SCORE_USELESS);
        }
        break;
    case MOVE_EFFECT_LASER_FOCUS:
        if (sp->moveConditionsFlags[attacker].laserFocusTimer) {
            AIExt_AddScore(sp, SCORE_USELESS);
        }
        break;
    case MOVE_EFFECT_TOPSY_TURVY:
        if (!AIExt_HasStatChanges(sp, target)) {
            AIExt_AddScore(sp, SCORE_USELESS);
        }
        break;
    }
}

/**
 *  @brief Expert (flag bit 2): when newer moves are worth more than their damage
 */
static void AIExt_ScoreExpert(struct BattleSystem *bsys UNUSED, struct BattleStruct *sp, int attacker, int target, u32 move)
{
    u32 effect = sp->moveTbl[move].effect;
    u32 terrain = sp->terrainOverlay.numberOfTurnsLeft ? sp->terrainOverlay.type : TERRAIN_NONE;

    switch (effect) {
    case MOVE_EFFECT_CLEAR_SMOG: // removes the target's boosts
    case MOVE_EFFECT_FORCE_SWITCH_HIT: // Dragon Tail, Circle Throw
    case MOVE_EFFECT_TOPSY_TURVY:
    case MOVE_EFFECT_SPECTRAL_THIEF:
        if (AIExt_PositiveStages(sp, target) >= 2) {
            AIExt_AddScore(sp, 2);
        }
        break;
    case MOVE_EFFECT_SMACK_DOWN:
        if (!IsClientGrounded(sp, target)) {
            AIExt_AddScore(sp, 1);
        }
        break;
    case MOVE_EFFECT_APPLY_TERRAINS:
        if (terrain == TERRAIN_NONE) {
            switch (AIExt_TerrainOfMove(move)) {
            case GRASSY_TERRAIN:
                if (AIExt_KnowsDamagingMoveOfType(sp, attacker, TYPE_GRASS)) {
                    AIExt_AddScore(sp, 1);
                }
                break;
            case ELECTRIC_TERRAIN:
                if (AIExt_KnowsDamagingMoveOfType(sp, attacker, TYPE_ELECTRIC)) {
                    AIExt_AddScore(sp, 1);
                }
                break;
            case PSYCHIC_TERRAIN:
                if (AIExt_KnowsDamagingMoveOfType(sp, attacker, TYPE_PSYCHIC)) {
                    AIExt_AddScore(sp, 1);
                }
                break;
            case MISTY_TERRAIN:
                if (AIExt_TargetShowed(sp, target, AIExt_IsStatusMove)) {
                    AIExt_AddScore(sp, 1);
                }
                break;
            }
        }
        break;
    case MOVE_EFFECT_SET_AURORA_VEIL:
        AIExt_AddScore(sp, 1);
        break;
    case MOVE_EFFECT_STICKY_WEB:
        if (sp->total_turn == 0) {
            AIExt_AddScore(sp, 1);
        }
        break;
    }
}

static void AIExt_ScoreMove(struct BattleSystem *bsys, struct BattleStruct *sp)
{
    struct BattleAIWorkTable *ai = &sp->aiWorkTable;
    int attacker = ai->ai_attack_client;
    int target = ai->ai_defence_client;
    u32 move = ai->ai_move_no;

    // nothing for an empty slot, an escape, or a move already scored 0 (unusable, or useless per the script)
    if (move == MOVE_NONE || (ai->ai_status_flag & (AI_STATUS_FLAG_ESCAPE | AI_STATUS_FLAG_SAFARI))
        || ai->ai_move_point[ai->ai_move_pos] == 0) {
        return;
    }
    switch (ai->ai_think_no) {
    case AI_FLAG_BIT_BASIC:
        AIExt_ScoreBasic(bsys, sp, attacker, target, move);
        break;
    case AI_FLAG_BIT_EXPERT:
        AIExt_ScoreExpert(bsys, sp, attacker, target, move);
        break;
    }
}

// ---- pret's TrainerAI_Main and TrainerAI_EvaluateMoves -------------------------------------------------------------

static u8 AIExt_Main(struct BattleSystem *bsys, int battler)
{
    struct BattleStruct *sp = bsys->sp;
    struct BattleAIWorkTable *ai = &sp->aiWorkTable;

    if (!(ai->ai_status_flag & AI_STATUS_FLAG_CONTINUE)) {
        ai->ai_attack_client = battler;
        ai->ai_defence_client = OV12_GetRandomOpposingBattler(bsys, sp, battler);
        OV10_TrainerAI_Init(bsys, sp, ai->ai_attack_client, 0xF);
    }
    if (!(BattleTypeGet(bsys) & BATTLE_TYPE_DOUBLES)) {
        return OV10_TrainerAI_MainSingles(bsys, sp);
    }
    return OV10_TrainerAI_MainDoubles(bsys, sp);
}

static void AIExt_EvaluateMoves(struct BattleSystem *bsys, struct BattleStruct *sp)
{
    struct BattleAIWorkTable *ai = &sp->aiWorkTable;

    while (ai->ai_seq_no != AI_EVAL_STEP_END) {
        switch (ai->ai_seq_no) {
        case AI_EVAL_STEP_INIT:
            sp->ai_seq_address = sp->ai_seq_work[ai->ai_think_no];
            if (sp->battlemon[ai->ai_attack_client].pp[ai->ai_move_pos] == 0) {
                ai->ai_move_no = MOVE_NONE;
            } else {
                ai->ai_move_no = sp->battlemon[ai->ai_attack_client].move[ai->ai_move_pos];
            }
            ai->ai_seq_no++;
            break;
        case AI_EVAL_STEP_EVAL:
            if (ai->ai_move_no != MOVE_NONE) {
                AIExt_RunCommand(bsys, sp);
            } else {
                ai->ai_move_point[ai->ai_move_pos] = 0;
                ai->ai_status_flag |= AI_STATUS_FLAG_DONE;
            }
            if (ai->ai_status_flag & AI_STATUS_FLAG_DONE) {
                AIExt_ScoreMove(bsys, sp); // the new rules, once the script is done with this move
                ai->ai_move_pos++;
                if (ai->ai_move_pos < 4 && !(ai->ai_status_flag & AI_STATUS_FLAG_BREAK)) {
                    ai->ai_seq_no = AI_EVAL_STEP_INIT;
                } else {
                    ai->ai_seq_no++;
                }
                ai->ai_status_flag &= ~AI_STATUS_FLAG_DONE;
            }
            break;
        }
    }
}

#endif // TRAINER_AI_NEW_MECHANICS
