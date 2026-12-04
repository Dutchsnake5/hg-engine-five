#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

// Condescend: Intimidate for Sp. Atk. Every ability that blocks Intimidate blocks it too: Inner Focus, Oblivious, Scrappy,
// Own Tempo, Hyper Cutter and Guard Dog here, Clear Body and the other stat-drop blockers in UPDATE_STAT_STAGE.
// Rattled and the Adrenaline Orb react to it as Showdown has them react to Intimidate: Rattled raises Speed after the
// Sp. Atk drop, the Adrenaline Orb raises Speed whether or not the drop was blocked by an ability; neither happens when
// Sp. Atk is already at -6 (nothing to lower).
_000:
    AbilityPopup BATTLER_CATEGORY_MSG_BATTLER_TEMP
    WaitButtonABTime 15
    UpdateVar OPCODE_SET, BSCRIPT_VAR_BATTLER_STAT_CHANGE, 0
    UpdateVarFromVar OPCODE_SET, BSCRIPT_VAR_LAST_BATTLER_ID, BSCRIPT_VAR_BATTLER_ATTACKER
    UpdateVarFromVar OPCODE_SET, BSCRIPT_VAR_BATTLER_ATTACKER, BSCRIPT_VAR_MSG_BATTLER_TEMP

_013:
    IfSameSide BATTLER_CATEGORY_ATTACKER, BATTLER_CATEGORY_SIDE_EFFECT_MON, _038
    CheckSubstitute BATTLER_CATEGORY_SIDE_EFFECT_MON, _038
    CompareMonDataToValue OPCODE_EQU, BATTLER_CATEGORY_SIDE_EFFECT_MON, BMON_DATA_HP, 0, _038
    // Mist blocks it like Intimidate (Showdown: Infiltrator doesn't help an ability); with Infiltrator the blocking
    // abilities are checked first, as upstream's Intimidate does
    CheckAbility CHECK_OPCODE_HAVE, BATTLER_CATEGORY_ATTACKER, ABILITY_INFILTRATOR, _checkBlockers
    CheckSideCondition BATTLER_CATEGORY_SIDE_EFFECT_MON, CHECK_SIDE_COND_VAL_NOT_ZERO, SIDE_COND_MIST_TURNS, _mist

_checkBlockers:
    CheckAbility CHECK_OPCODE_HAVE, BATTLER_CATEGORY_SIDE_EFFECT_MON, ABILITY_INNER_FOCUS, _block
    CheckAbility CHECK_OPCODE_HAVE, BATTLER_CATEGORY_SIDE_EFFECT_MON, ABILITY_OBLIVIOUS, _block
    CheckAbility CHECK_OPCODE_HAVE, BATTLER_CATEGORY_SIDE_EFFECT_MON, ABILITY_SCRAPPY, _block
    CheckAbility CHECK_OPCODE_HAVE, BATTLER_CATEGORY_SIDE_EFFECT_MON, ABILITY_OWN_TEMPO, _block
    CheckAbility CHECK_OPCODE_HAVE, BATTLER_CATEGORY_SIDE_EFFECT_MON, ABILITY_HYPER_CUTTER, _block
    CheckAbility CHECK_OPCODE_HAVE, BATTLER_CATEGORY_SIDE_EFFECT_MON, ABILITY_GUARD_DOG, _block
    CheckSideCondition BATTLER_CATEGORY_SIDE_EFFECT_MON, CHECK_SIDE_COND_VAL_NOT_ZERO, SIDE_COND_MIST_TURNS, _mist
    UpdateVar OPCODE_SET, BSCRIPT_VAR_SIDE_EFFECT_PARAM, MOVE_SUBSCRIPT_PTR_SP_ATTACK_DOWN_1_STAGE
    UpdateVar OPCODE_SET, BSCRIPT_VAR_SIDE_EFFECT_TYPE, SIDE_EFFECT_TYPE_ABILITY
    // already at -6: the drop only prints "won't go any lower", and Rattled and the Adrenaline Orb stay quiet
    CompareMonDataToValue OPCODE_EQU, BATTLER_CATEGORY_SIDE_EFFECT_MON, BMON_DATA_STAT_CHANGE_SPATK, 0, _atMinimum
    Call BATTLE_SUBSCRIPT_UPDATE_STAT_STAGE
    CheckAbility CHECK_OPCODE_HAVE, BATTLER_CATEGORY_SIDE_EFFECT_MON, ABILITY_RATTLED, _rattled

_adrenalineOrb:
    Call BATTLE_SUBSCRIPT_ADRENALINE_ORB

_038:
    UpdateVar OPCODE_ADD, BSCRIPT_VAR_BATTLER_STAT_CHANGE, 1
    GoToIfValidMon BSCRIPT_VAR_BATTLER_STAT_CHANGE, _013
    UpdateVarFromVar OPCODE_SET, BSCRIPT_VAR_BATTLER_ATTACKER, BSCRIPT_VAR_LAST_BATTLER_ID
    End

_atMinimum:
    Call BATTLE_SUBSCRIPT_UPDATE_STAT_STAGE
    GoTo _038

_block:
    Wait
    WaitButtonABTime 30
    AbilityPopup BATTLER_CATEGORY_SIDE_EFFECT_MON
    // {0}’s Sp. Atk was not lowered!
    PrintMessage 1950, TAG_NICKNAME, BATTLER_CATEGORY_SIDE_EFFECT_MON
    Wait
    WaitButtonABTime 30
    GoTo _adrenalineOrb

_rattled:
    UpdateVarFromVar OPCODE_SET, BSCRIPT_VAR_MSG_BATTLER_TEMP, BSCRIPT_VAR_BATTLER_STAT_CHANGE
    UpdateVar OPCODE_SET, BSCRIPT_VAR_SIDE_EFFECT_PARAM, MOVE_SUBSCRIPT_PTR_SPEED_UP_1_STAGE
    UpdateVar OPCODE_SET, BSCRIPT_VAR_SIDE_EFFECT_TYPE, SIDE_EFFECT_TYPE_ABILITY
    Call BATTLE_SUBSCRIPT_HANDLE_ABILITY_STAT_CHANGE
    GoTo _adrenalineOrb

// Mist removes the drop: no Rattled, but the Adrenaline Orb reacts (Showdown)
_mist:
    UpdateVar OPCODE_SET, BSCRIPT_VAR_SIDE_EFFECT_PARAM, MOVE_SUBSCRIPT_PTR_SP_ATTACK_DOWN_1_STAGE
    UpdateVar OPCODE_SET, BSCRIPT_VAR_SIDE_EFFECT_TYPE, SIDE_EFFECT_TYPE_ABILITY
    Call BATTLE_SUBSCRIPT_UPDATE_STAT_STAGE
    GoTo _adrenalineOrb
