#include "../../include/config.h"
#include "../../include/types.h"
#include "../../include/pokemon.h"
#include "../../include/constants/ability.h"

// replaces the game's GetEggCyclesToSubtract (arm9 0x0206CB34, pret src/get_egg.c; only called by the Day-Care step
// code in overlay 1, so the field area is loaded): how many egg cycles each Egg loses per cycle. 2 while a Pokémon with
// Flame Body, Magma Armor or (MODERN_FIELD_ABILITIES, Gen 8) Steam Engine is in the party, else 1. The game kept the ability in one byte, so
// hg-engine's Armor Tail (296) counted as Magma Armor and Toxic Chain (305) as Flame Body.
u8 LONG_CALL EggCycles_GetStep_Override(struct Party *party)
{
    for (int i = 0; i < party->count; i++) {
        struct PartyPokemon *mon = Party_GetMonByIndex(party, i);
        if (GetMonData(mon, MON_DATA_IS_EGG, NULL)) {
            continue;
        }
        u32 ability = GetMonData(mon, MON_DATA_ABILITY, NULL);
        if (ability == ABILITY_MAGMA_ARMOR || ability == ABILITY_FLAME_BODY) {
            return 2;
        }
#ifdef MODERN_FIELD_ABILITIES
        if (ability == ABILITY_STEAM_ENGINE) {
            return 2;
        }
#endif
    }
    return 1;
}

