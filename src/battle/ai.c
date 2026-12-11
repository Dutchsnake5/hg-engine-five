#include "config.h"
#include "debug.h"
#include "types.h"

#include "constants/ability.h"
#include "constants/battle_script_constants.h"
#include "constants/file.h"
#include "constants/hold_item_effects.h"
#include "constants/item.h"
#include "constants/move_effects.h"
#include "constants/moves.h"
#include "constants/species.h"

#include "battle.h"
#include "pokemon.h"

// function declarations
void AITypeCalc(struct BattleStruct *sp, u32 move, u32 type, int atkAbility, int defAbility, int held_effect, int type1, int type2, u32 *flag);

/**
 *  @brief set up type calc flags for AI to respect and make decisions based on
 *
 *  @param sp global battle structure
 *  @param move index of the move being used
 *  @param atkAbility ability of the attacker
 *  @param defAbility ability of the defender
 *  @param held_effect held item effect of the attacker
 *  @param type1 primary type of defender
 *  @param type2 secondary type of defender
 *  @param flag flags to modify so that the AI knows what decision to make
 */
void AITypeCalc(struct BattleStruct *sp, u32 move, u32 type, int atkAbility, int defAbility, int held_effect, int type1, int type2, u32 *flag)
{
    int i;
    u8 typeLocal;

    if (move == MOVE_STRUGGLE) {
        return;
    }

    typeLocal = GetAdjustedMoveTypeBasics(sp, move, atkAbility, type); // not just normalize, now others

    if ((atkAbility != ABILITY_MOLD_BREAKER)
        && (defAbility == ABILITY_LEVITATE || defAbility == ABILITY_EELEVATE || defAbility == ABILITY_DESERT_SPIRIT)
        && (typeLocal == TYPE_GROUND)
        && ((sp->field_condition & FIELD_CONDITION_GRAVITY) == 0)
        && (held_effect != HOLD_EFFECT_SPEED_DOWN_GROUNDED)
        && !(sp->moveConditionsFlags[sp->defence_client].grounded)) {
        flag[0] |= MOVE_STATUS_NO_EFFECT; // not "not very effective", ineffective
    } else if ((typeLocal == TYPE_GROUND)
        && ((sp->field_condition & FIELD_CONDITION_GRAVITY) == 0)
        && !(sp->moveConditionsFlags[sp->defence_client].grounded)
        && (held_effect == HOLD_EFFECT_UNGROUND_DESTROYED_ON_HIT)) {
        flag[0] |= MOVE_STATUS_NO_EFFECT; // not "not very effective", ineffective
    } else {
        i = 0;
        while (TypeEffectivenessTable[i][0] != TYPE_ENDTABLE) {
            if (TypeEffectivenessTable[i][0] == TYPE_RING_TARGET) {
                if (held_effect == HOLD_EFFECT_LOSE_TYPE_IMMUNITIES) {
                    break;
                } else {
                    i++;
                    continue;
                }
            } else if (TypeEffectivenessTable[i][0] == TYPE_FORESIGHT) {
                if (atkAbility == ABILITY_SCRAPPY || atkAbility == ABILITY_MINDS_EYE) {
                    break;
                } else {
                    i++;
                    continue;
                }
            }
            // Soul Grasp: Ghost-type moves hit Normal types
            if (atkAbility == ABILITY_SOUL_GRASP && TypeEffectivenessTable[i][0] == TYPE_GHOST && TypeEffectivenessTable[i][1] == TYPE_NORMAL) {
                i++;
                continue;
            }
            // TODO: Handle Primal Weathers so that the AI knows about them
            if (TypeEffectivenessTable[i][0] == typeLocal) {
                if (TypeEffectivenessTable[i][1] == type1) {
                    if (AI_ShouldUseNormalTypeEffCalc(sp, held_effect, i) == TRUE) {
                        u8 typeEffectiveness = UpdateTypeEffectiveness(move, type1, TypeEffectivenessTable[i][2]);
                        AI_TypeCheckCalc(typeEffectiveness, flag);
                    }
                } else if (TypeEffectivenessTable[i][1] == type2) {
                    if (AI_ShouldUseNormalTypeEffCalc(sp, held_effect, i) == TRUE) {
                        u8 typeEffectiveness = UpdateTypeEffectiveness(move, type2, TypeEffectivenessTable[i][2]);
                        AI_TypeCheckCalc(typeEffectiveness, flag);
                    }
                }
                /*else if ((TypeEffectivenessTable[i][1] == type3))
                {
                    if (AI_ShouldUseNormalTypeEffCalc(sp, held_effect, i) == TRUE)
                    {
                        u8 typeEffectiveness = UpdateTypeEffectiveness(move, type3, TypeEffectivenessTable[i][2]);
                        AI_TypeCheckCalc(typeEffectiveness, flag);
                    }
                } */
            }
            i++;
        }
    }

    if ((atkAbility != ABILITY_MOLD_BREAKER)
        && (defAbility == ABILITY_WONDER_GUARD)
        && (ShouldDelayTurnEffectivenessChecking(sp, move))
        && (((flag[0] & MOVE_STATUS_SUPER_EFFECTIVE) == 0) || ((flag[0] & (MOVE_STATUS_SUPER_EFFECTIVE | MOVE_STATUS_NOT_VERY_EFFECTIVE)) == (MOVE_STATUS_SUPER_EFFECTIVE | MOVE_STATUS_NOT_VERY_EFFECTIVE)))) {
        flag[0] |= MOVE_STATUS_NO_EFFECT; // not "not very effective", ineffective
    }

    return;
}

/**
 *  @brief see if bind should restrain switching for AI
 *
 *  @param bw battle work structure
 *  @param sp global battle structure
 *  @param battler battler whose bind counter to check
 *  @return TRUE if the switch should not be able to happen, FALSE otherwise
 */
BOOL SeeIfBindShouldRestrainSwitch(struct BattleSystem *bw UNUSED, struct BattleStruct *sp, u32 battler)
{
    // debug_printf("Battler %d can%s switch out.\n", battler, (sp->binding_turns[battler] != 0) ? "'t" : "");
    return sp->binding_turns[battler] != 0 || sp->moveConditionsFlags[battler].octolockFlags.isActive;
}

#ifdef TRAINER_AI_NEW_MECHANICS

#include "overlay.h"

// overlay 155 (src/individual/TrainerAI_Main.c) loads here: right after ServerBeforeAct (overlay 146), in a part of RAM
// only the Wi-Fi, field, bag, Pokéathlon and Pokéwalker overlays use, none of which is loaded in a normal battle
#define TRAINER_AI_OVERLAY_ADDRESS 0x021FE000
// overlay 155's first function, AIExt_Entry
#define TRAINER_AI_OVERLAY_ENTRY ((u32(*)(int which, struct BattleSystem *bsys, void *arg))(TRAINER_AI_OVERLAY_ADDRESS | 1))

// the overlays that share overlay 155's place: unloaded for the call and put back afterwards, should one be loaded
static const u8 sTrainerAIOverlayConflicts[] = { OVERLAY_WIFI, OVERLAY_FIELD, 15, 16, 17, OVERLAY_POKEATHLON, OVERLAY_POKEWALKER };

extern u8 gCalcBaseDamageHeld; // src/battle/battle_calc_damage.c


/**
 *  @brief replaces overlay 10's TrainerAI_Main (hooked at 0x0221BEF4): runs the AI's turn from overlay 155, loaded
 *         just for this call
 *
 *  The damage calculation overlay (CalcBaseDamage, 8.6 KB) stays loaded for the whole call too: the AI estimates the
 *  damage of every move many times per decision (about 60 with three AI flags and four moves), and loading it from the
 *  card for each estimate made one decision take ~22 frames.
 *
 *  hg-engine's overlay table has room for 16 overlays (src/overlay.c), so overlay 155 and CalcBaseDamage fit next to
 *  the 7 a battle already has loaded. Should the load still fail, the trainer uses its first move rather than run code
 *  that isn't there.
 *
 *  @param bsys battle work structure
 *  @param battler the AI battler picking its move
 *  @return the move slot (or 4 = escape, 5 = Safari action), as TrainerAI_Main
 */
u8 LONG_CALL TrainerAI_Main_Hook(struct BattleSystem *bsys, int battler)
{
    u32 restore = 0;
    u8 ret = 0;

    for (u32 i = 0; i < NELEMS(sTrainerAIOverlayConflicts); i++) {
        if (IsOverlayLoaded(sTrainerAIOverlayConflicts[i])) {
            restore |= 1 << i;
            UnloadOverlayByID(sTrainerAIOverlayConflicts[i]);
        }
    }
    HandleLoadOverlay(OVERLAY_TRAINER_AI, 2);
    if (HandleLoadOverlay(OVERLAY_CALCBASEDAMAGE, 2)) { // if it can't be loaded now, each estimate loads it as before
        gCalcBaseDamageHeld = TRUE;
    }

    if (IsOverlayLoaded(OVERLAY_TRAINER_AI)) {
        ret = (u8)TRAINER_AI_OVERLAY_ENTRY(0, bsys, (void *)battler);
    }

    if (gCalcBaseDamageHeld) {
        gCalcBaseDamageHeld = FALSE;
        UnloadOverlayByID(OVERLAY_CALCBASEDAMAGE);
    }
    UnloadOverlayByID(OVERLAY_TRAINER_AI);
    for (u32 i = 0; i < NELEMS(sTrainerAIOverlayConflicts); i++) {
        if (restore & (1 << i)) {
            HandleLoadOverlay(sTrainerAIOverlayConflicts[i], 2);
        }
    }
    return ret;
}

/**
 *  @brief replaces overlay 10's TrainerAI_EvaluateMoves (hooked at 0x0221C278); only ever called from inside
 *         TrainerAI_Main_Hook's call, so overlay 155 is loaded
 */
void LONG_CALL TrainerAI_EvaluateMoves_Hook(struct BattleSystem *bsys, struct BattleStruct *sp)
{
    TRAINER_AI_OVERLAY_ENTRY(1, bsys, sp);
}

#endif // TRAINER_AI_NEW_MECHANICS
