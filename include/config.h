#ifndef CONFIG_H
#define CONFIG_H

#define GEN_CHAMPIONS 99

#define GEN_LATEST GEN_CHAMPIONS

// APPLY_ANTIPIRACY will apply the typical anti-piracy code changes to your ROM automatically so that the game runs well on hardware (TWLmenu and R4 are both tested)
// comment out the lines if you do not want anti-piracy to be applied to your ROM
#define APPLY_ANTIPIRACY

// FAIRY_TYPE_IMPLEMENTED should be used if you want to implement the fairy type and overwrite type 9 in this project
// set FAIRY_TYPE_IMPLEMENTED to 0 if you do not want this to happen
#define FAIRY_TYPE_IMPLEMENTED 1

// TYPE_EFFECTIVENESS_GEN defines the type chart interactions you would like to use.
// Defining this as "5" or lower will revert Steel to resisting Ghost- and Dark-type moves.
// Type chart changes prior to Gen 4 (e.g. Gen 1) are not included.
#define TYPE_EFFECTIVENESS_GEN GEN_LATEST

// ALLOW_SAVE_CHANGES will allow save file field expansions for full feature implementation, but will break compatibility with PKHeX
// commenting out this define will disable kyurem's forme change method and keep saves compatible with pkhex
#define ALLOW_SAVE_CHANGES

// CRY_PSEUDOBANK_START defines the first pseudobank to be used as cries in the sdat.  cries are loaded differently to save on RAM space
#define CRY_PSEUDOBANK_START 778

// EXPERIENCE_FORMULA_GEN defines the experience formula you would like to use.  Gens 5, 7, and 8 consider the difference between the attacker's level and the fainted's level to scale the experience gained.
// i.e. defining this as "5", "7", or "8" would use a scaled formula, whereas "6" and others would use the default formula.  There is a multiplier of 255 / 390 to not artificially inflate the experience given as well with higher base experience.
#define EXPERIENCE_FORMULA_GEN GEN_LATEST

// HIDDEN_ABILITIES defines whether or not Pokémon with their hidden ability bit set will receive their hidden abilities when being generated/changing form in battle.
// commenting this line out essentially disables hidden abilities to maintain default behavior, while leaving this as-is will introduce hidden abilities and all of their handling.
// just need to set the HIDDEN_ABILITIES_FLAG from the save and then every mon should be generated with its hidden ability until the flag is cleared from another script
#define HIDDEN_ABILITIES
#define HIDDEN_ABILITIES_FLAG          2600
#define HIDDEN_ABILITIES_STARTERS_FLAG 2601

// MEGA_EVOLUTIONS defines whether or not Pokémon that are able to mega evolve will be able to do so.
// commenting this line out essentially disables mega evolutions and maintains default behavior with respect to them.  leaving this as-is will introduce mega evolutions when applied to the game.
#define MEGA_EVOLUTIONS

// PRIMAL_REVERSION defines whether or not Kyogre and Groudon, when holding their orbs, will be able to change form when sent out in battle.
// commenting this line out essentially disables primal reversion.  leaving this as-is will introduce primal reversions when applied to the game.
#define PRIMAL_REVERSION

// ITEM_POCKET_EXPANSION defines whether or not item pockets will be given extra slots in the save in order to provide space for new items that are implemented
// commenting this line out will prevent the item pockets from being expanded for the new items
#define ITEM_POCKET_EXPANSION

// IMPLEMENT_BDHCAM_ROUTINE defines whether or not the BDHCam routine (by Mikelan) will be built into the ROM.  this is necessary to get it shiftable because DSPRE writes it to a fixed location
// uncommenting this line will include it in your ROM
#define IMPLEMENT_BDHCAM_ROUTINE

// IMPLEMENT_TRANSPARENT_TEXTBOXES should be used if you want to implement transparent textboxes
// uncommenting this line out will enable transparent textboxes
// #define IMPLEMENT_TRANSPARENT_TEXTBOXES

// IMPLEMENT_WILD_DOUBLE_BATTLES defines whether or not grass tiles will have a 10% chance of starting a wild double battle
// commenting this line out disables wild double battles entirely
// NOTE:  wild double battles are currently unstable and broken.  i would not use them at this time.  see this issue for updates on this problem: https://github.com/BluRosie/hg-engine/issues/86
// #define IMPLEMENT_WILD_DOUBLE_BATTLES

// IMPLEMENT_CAPTURE_EXPERIENCE defines whether or not capturing wild pokemon will net experience
// commenting this line out disables capture experience
#define IMPLEMENT_CAPTURE_EXPERIENCE

// IMPLEMENT_CRITICAL_CAPTURE defines whether or not throwing a poké ball has a certain percent chance of a guaranteed capture called a critical throw
// commenting this line out disables critical captures
#define IMPLEMENT_CRITICAL_CAPTURE

// if critical capture generation is 9 or above, then the critical capture animation will be triggered if the mon is going to be caught and has already been caught.
// this will also make the critical capture species only count the regional dex species.
#define CRITICAL_CAPTURE_GENERATION GEN_LATEST

// IV_EV_CUSTOMIZE: IVs and EVs without grinding.
//  - Every new Pokémon is made with IV_DEFAULT_VALUE in all six IVs (wild, gifts, eggs before they inherit from their
//    parents, in-game trades; src/pokemon.c CreateBoxMonData). Pokémon stored before the switch keep theirs.
//  - Trainers' Pokémon always have IV_DEFAULT_VALUE IVs, whatever Trainers.c says; their EVs follow Trainers.c.
//  - The party menu's CUSTOMIZE > IVs (needs PARTY_MENU_CUSTOMIZE) sets each IV to anything from 0 to 31, and picks
//    Hidden Power's type (changing as few IVs as it can, each by 1).
//  - EVs can't go up until flag EV_TRAINING_FLAG is set (set it from a script, mid-game): no EVs from battles, and the
//    vitamins say "It won't have any effect." EV-lowering berries still work. Once it's set, EVs work as usual and
//    CUSTOMIZE > EVs edits them (up to 252 per stat, 510 in all).
// Left out of battle test builds (they need the room in the always-loaded code); tests make their Pokémon with IVs 31.
#ifndef DEBUG_BATTLE_SCENARIOS
#define IV_EV_CUSTOMIZE
#endif
#define IV_DEFAULT_VALUE 31
#define EV_TRAINING_FLAG 2607

// IMPLEMENT_NEW_EV_IV_VIEWER defines whether or not pressing L, R, or Select in the pokémon summaries will display EV's, IV's, or the raw stat
// commenting this line out disables the building of the new EV/IV viewing system
#define IMPLEMENT_NEW_EV_IV_VIEWER

// IMPLEMENT_LEVEL_CAP defines whether or not a configurable hard level cap system is built into the rom based on the value in LEVEL_CAP_VARIABLE
// if the level is greater than or equal to LEVEL_CAP_VARIABLE, the pokémon will no longer gain experience
// uncommenting IMPLEMENT_LEVEL_CAP enables the level cap system.  make sure to also uncomment LEVEL_CAP_VARIABLE in the process
// uncommenting UNCAP_CANDIES_FROM_LEVEL_CAP will allow for rare candies to not be capped by the level cap even with the level cap in place, like run & bun
// uncommenting ALLOW_LEVEL_CAP_EVOLVE will allow for rare candies to evolve pokemon already at the level cap that can evolve at that level already
// #define IMPLEMENT_LEVEL_CAP
// #define LEVEL_CAP_VARIABLE 0x416F
// #define UNCAP_CANDIES_FROM_LEVEL_CAP
// #define ALLOW_LEVEL_CAP_EVOLVE

// System flags that need to be enabled for the player to use the gimmick. If you want to change them, remember to change them in flags.s as well for consistency
#define FLAG_MEGA_EVOLUTION_ENABLED  2518
#define FLAG_Z_MOVE_ENABLED          2519
#define FLAG_DYNAMAX_ENABLED         2520
#define FLAG_TERASTALIZATION_ENABLED 2521

// UPDATE_OVERWORLD_POISON will remove overworld poison if enabled
// comment the line out below to retain overworld poison
#define UPDATE_OVERWORLD_POISON

// DISABLE_END_OF_TURN_WEATHER_MESSAGE removes the weather messages at the end of the turn.  instead the bottom screen icon can be used
// uncomment the line out to get this functionality
// #define DISABLE_END_OF_TURN_WEATHER_MESSAGE

// IMPLEMENT_SEASONS currently implements season mechanics. Used for changing forms of Deerling and Sawsbuck.
// Comment the line out to disable this functionality (Gen 6+)
#define IMPLEMENT_SEASONS

// SEASONAL_MAPS (needs IMPLEMENT_SEASONS; proof of concept, 2026-10-31) gives some outdoor map texture sets spring,
// autumn and winter versions, swapped in by the current season (src/seasons.c; the textures are made by
// scripts/build_seasons.py). Not yet carried into DSPRE: its Save ROM repacks the map textures from its own folder.
#define SEASONAL_MAPS

// DEBUG_SEASON_SELECT (needs SEASONAL_MAPS) lets you pick the season in game: hold SELECT + R while the overworld
// loads (walking through a door, after a battle, closing the bag or party menu) to step it on: clock -> spring ->
// summer -> autumn -> winter -> clock. Each step plays a beep, a chime when it goes back to following the clock.
// The choice is kept in save variable SEASON_DEBUG_VAR (0 = follow the clock, 1-4 = spring...winter), so it survives
// saving; the HG Save Editor can set it too. Debug builds only (DEBUG_BUILD, below).
#ifdef DEBUG_BUILD
#define DEBUG_SEASON_SELECT
#endif
#define SEASON_DEBUG_VAR 0x4034 // used by no script or event file

// IMPLEMENT_DYNAMIC_WILD_SPECIES_FORMS allows wild species to appear with different forms if it has multiple forms.
// Normally you will use monwithform, encounterwithform, headbuttencounterwithform to specify different forms (similar to Gen 5+)
// Uncomment this line to enable this functionality
// #define IMPLEMENT_DYNAMIC_WILD_SPECIES_FORMS

// Some forms only exist in their debut games, with accompying mechanics. IMPLEMENT_DEXIT_FORMS_MECHANICS lets these forms' mechanics coexist with the latest mechanics. Examples include Noble Pokémon
#define IMPLEMENT_DEXIT_FORMS_MECHANICS

// EXPAND_PC_BOXES will expand the amount of pc boxes if enabled to 30
// comment out the line below to keep the max at 18
#define EXPAND_PC_BOXES

// SHINY_ODDS are the odds that a pokémon will be shiny.  actual odds are SHINY_ODDS over 65,536, by default 8 / 65536 or 1 / 8192
// note that changing this still has no chance of spawning shiny mons in for trainers like the tutorial's method does
// this will change existing mons too!  if you want to change the odds of wild mons only, you will have to add a certain amount of pid rerolls to the AddWildPartyPokemon routine
#define SHINY_ODDS 8

// FRIENDSHIP_EVOLUTION_THRESHOLD defines the amount of friendship needed to evolve mons with friendship-related evolutions
// modern generations have this value at 160, older ones at 220.  still max out at 255
#define FRIENDSHIP_EVOLUTION_THRESHOLD 160

// Friendship grants additional bonuses.
// Comment out the line below to revert back to Gen 5- behaviour
#define FRIENDSHIP_EFFECTS

// RESTORE_ITEMS_AT_BATTLE_END will restore held items that are single-use at the end of battle (Gen 9)
// comment out the line below to revert back to Gen 8- behavior
#define RESTORE_ITEMS_AT_BATTLE_END

// AI_CAN_GRAB_ITEMS allows to use Trick, Switcheroo, (Thief still todo) on the Player and actually grab items. This can result in lost items.
#define AI_CAN_GRAB_ITEMS

// PROTEAN_GENERATION defines the behavior that Protean should exhibit, where it either changes type every move (<=8) or changes type once per appearance in battle (>=9)
#define PROTEAN_GENERATION GEN_LATEST

// BATTLE_BOND_GENERATION defines the behavior that Battle Bond should exhibit, where it either changes Greninja's Form to Ash-Greninja (<=8) or it raises Atk, Spatk, Speed once per battle (>=9)
#define BATTLE_BOND_GENERATION GEN_LATEST

// CORROSIVE_GAS_IMPLIED_BEHAVIOUR defines the behavior that Corrosive Gas should exhibit, where it either does it does not affect a Kyogre, a Groudon, or species holding their respective Mega Stones to not lose their Blue Orb, Red Orb, and Mega Stones respectively (TRUE), or affects species in the above cases (FALSE).
#define CORROSIVE_GAS_IMPLIED_BEHAVIOUR TRUE

// SNOW_WARNING_GENERATION controls whether to summon Snow or Hail when the ability is activated.
// 9 or above: Snow
// Otherwise: Hail
#define SNOW_WARNING_GENERATION GEN_LATEST

// IMPLEMENT_REUSABLE_REPELS defines whether or not a prompt to use another repel automatically appears upon the previous repel being used up
#define IMPLEMENT_REUSABLE_REPELS

// UPDATE_VITAMIN_EV_CAPS changes the cap on the vitamins from 100 to 252 per recent generations
#define UPDATE_VITAMIN_EV_CAPS

// DISABLE_ITEMS_IN_TRAINER_BATTLE will disable the usage of items in trainer battles. This is also true for the AI.
// #define DISABLE_ITEMS_IN_TRAINER_BATTLE

// REUSABLE_TMS will make TMs infinite and hide the quantity number.
#define REUSABLE_TMS

// TRS_ARE_TMS turns the TRs into TMs: reusable like the other TMs, shown and sorted after TM229 in the bag, and drawn
// with the TM disc in their move's type colour. Only the 27 TR moves that no TM teaches are kept (2026-10-11): they are
// ITEM_TR00-ITEM_TR26 (sMachineMoves in data/MachineMoves.c), shown as TM195-TM221 since the TM renumbering (the shown
// numbers are worked out by GetTMDisplayNumber, src/item.c). ITEM_TR27 is TM222 Headbutt; ITEM_TR28-ITEM_TR99 taught a
// move a TM already teaches and are blank, unused items. A script gives TM195 with ITEM_TR00, ... TM221 with ITEM_TR26.
#define TRS_ARE_TMS
#define TRS_AS_TMS_COUNT 51 // ITEM_TR00 .. ITEM_TR00 + 50 are TMs (TR27 = TM222 Headbutt, TR28 = TM223 Jack Frost, TR29 = TM224 Hoarfrost, TR30-TR50 = TM225-TM245 strong moves added 2026-10-23)
#ifdef TRS_ARE_TMS
#define TRS_ARE_TMS_VALUE 1 // for IS_ITEM_TM / IS_ITEM_TR in include/constants/item.h
#else
#define TRS_ARE_TMS_VALUE 0
#endif

// DELETABLE_HMS allows HMs to be forgotten, this also makes their quantity reduce, but the infinite TMs change prevents this.
#define DELETABLE_HMS

// HM_MOVES_FROM_BAG lets the player use an HM's field move without teaching it, as long as the HM is in the bag
// (badges are still required). The move is used by a party Pokémon that could learn it, or the first one if none can.
// Covers the obstacles (Cut, Rock Smash, Strength, Whirlpool, Rock Climb, Waterfall), Surf at the shore and Fly from
// the party menu.
#define HM_MOVES_FROM_BAG

// HEADBUTT_FROM_BAG does the same for Headbutt: with HEADBUTT_TM_ITEM (TM222 Headbutt) in the bag, every Headbutt tree
// offers to headbutt it, used by a party Pokémon that could learn the TM (or the first one if none can), without anyone
// knowing the move. It isn't added to the party menu. Needs HM_MOVES_FROM_BAG (its check of the party, script command 141).
#define HEADBUTT_FROM_BAG
#define HEADBUTT_TM_ITEM ITEM_TR27

// PARTY_MENU_CUSTOMIZE adds a CUSTOMIZE option to the field party menu. It changes a Pokémon's nature (any of the 25),
// sets its ability to any ability its species and form can have (including the hidden ability), or, under MOVES, opens
// the move relearner (RE-LEARN: level-up moves) or the same screen with the moves of the TMs/HMs in the bag that the
// Pokémon can learn (TMs/HMs; move tutor wording, nothing used up). It also fixes the move relearner's list of moves to
// read hg-engine's level-up learnsets.
// left out of battle test builds, which need the room in the always-loaded code
#ifndef DEBUG_BATTLE_SCENARIOS
#define PARTY_MENU_CUSTOMIZE
#endif

// START_MENU_REMOTE_PC adds a PC icon to the empty slot of the touch screen start menu. It opens the Pokémon Storage
// System's menu (Deposit / Withdraw / Move Pokémon / Move Items) from anywhere. The icon appears once
// START_MENU_REMOTE_PC_FLAG is set (setflag FLAG_SYS_REMOTE_PC in a script), like the game's other menu icons.
// Its art is rawdata/touch_menu/pc_icon.png and its label is the last line of data/text/196.txt.
#ifndef DEBUG_BATTLE_SCENARIOS
#define START_MENU_REMOTE_PC
#endif
#define START_MENU_REMOTE_PC_FLAG 2602

// REGIONAL_CHARM makes the Regional Charm key item (ITEM_REGIONAL_CHARM) work. Using it from the bag, or from Y once
// registered, turns REGIONAL_CHARM_FLAG on or off (commonscript entry 75). While the flag is set, every random wild
// Pokémon that has a regional form (Alolan, Galarian, Hisuian, Paldean; see src/regional_forms.c) appears in it,
// picking one at random when there are several. Scripted encounters, roamers and Pal Park are left alone. A Pokémon in
// its ordinary form that evolves while the flag is set becomes the regional form of its evolution, if it has one
// (Pikachu → Alolan Raichu, Cubone → Alolan Marowak, Koffing → Galarian Weezing).
// Its icon is data/graphics/item/regional_charm.png.
#define REGIONAL_CHARM
#define REGIONAL_CHARM_FLAG 2603

// EXP_SHARE_KEY_ITEM turns the Exp. Share (ITEM_EXP_SHARE) into a key item like in Gen 6 and later. Using it from the
// bag, or from Y once registered, turns EXP_SHARE_FLAG on or off (commonscript entry 76). While the flag is set, every
// Pokémon in the party that didn't battle gets EXP_SHARE_BENCH_PERCENT percent of the EXP for each Pokémon defeated,
// worked out at its own level (so 100 = as much as if it had battled alone, 50 = half). The Pokémon that battled get
// what they always get. Off, nothing changes. The logic is in Task_DistributeExp_Extend (src/battle/battle_script_commands.c).
#define EXP_SHARE_KEY_ITEM
#define EXP_SHARE_FLAG 2604
#define EXP_SHARE_BENCH_PERCENT 25

// EGG_MOVE_TUTOR adds the Egg Move Tutor (commonscript entry 77, so a person with script 2077 is one; free). It opens the
// game's move relearner with the chosen Pokémon's egg moves (those of its line's first stage) instead of its level-up
// moves: the entry sets EGG_MOVE_TUTOR_FLAG around the relearner, and MoveRelearner_GetEligibleLevelUpMoves
// (src/party_customize.c) reads the egg moves while it is set. Needs PARTY_MENU_CUSTOMIZE.
#define EGG_MOVE_TUTOR
#define EGG_MOVE_TUTOR_FLAG 2605

// ODD_EGG_SHINY_FLAG: a script sets it just before GivePokemonEgg to make that Egg shiny (the Day-Care Man's Odd Egg on
// Route 34, DSPRE script 0265, sets it on a 14% roll as in Crystal). ScrCmd_GiveEgg (src/field/script_commands.c) makes
// CreateBoxMonData pick a shiny personality value for the player's Trainer ID, then clears the flag.
#define ODD_EGG_SHINY_FLAG 2606

// GIFT_EGG_HATCH_CYCLES: Eggs that scripts give out (GivePokemonEgg: Primo's eggs, the Odd Egg, ...; and Elm's Togepi
// Egg) start with this many egg cycles left instead of their species' usual 5-40. A cycle passes every 256 steps and
// an Egg at 0 hatches when the next one passes, so 0 = it hatches within about 256 steps. Bred Day-Care Eggs keep their
// species' cycles. Comment the line out to keep the normal hatch times for gifts too.
#define GIFT_EGG_HATCH_CYCLES 0

// HEADBUTT_IGNORE_TRAINER_ID makes Headbutt trees the same for every player. In the original game the last digit of the
// Trainer ID decides, tree by tree, whether an ordinary tree uses the common list, the rare list or gives nothing
// (Headbutt_GetTreeType_Regular, ov01 0x02205074; pret src/field/headbutt.c). With this on, every ordinary tree gives an
// encounter, from the rare list HEADBUTT_RARE_PERCENT percent of the time and the common list otherwise, rolled at each
// headbutt. Special trees are unchanged (always their own list).
#define HEADBUTT_IGNORE_TRAINER_ID
#define HEADBUTT_RARE_PERCENT 30

// WILD_ENCOUNTER_LISTS: wild Pokémon lists of 1-32 slots with a rate per slot (percent in 0.1 steps, each list adds up
// to 100) and a level range per slot, for walking (morning/day/night or one list all day), surfing, each rod, Rock
// Smash and Headbutt (one list for ordinary trees, one for special trees). Source: data/WildEncounters.json (the HG
// Pokemon Editor edits it), built into a/0/3/7 and a/2/5/2 by scripts/build_wild_encounters.py; picked in
// src/field/encounter_check.c (WildExt_SetEncountData). Swarms, Hoenn/Sinnoh Sound and night fishing keep the share
// of encounters they have in the original game. Needs HEADBUTT_IGNORE_TRAINER_ID. Toggling needs a full make clean.
#define WILD_ENCOUNTER_LISTS

// MODERN_FIELD_ABILITIES: abilities outside battle as in Sword/Shield (Gen 8), on top of HeartGold's own. A lead with
// Flash Fire / Lightning Rod / Storm Drain / Harvest meets a Fire / Electric / Water / Grass Pokémon half the time (like
// Static and Magnet Pull; also in the Safari Zone); Infiltrator halves the encounter rate (like White Smoke), Sand Veil
// halves it in a sandstorm (Gen 4-7); a Synchronize lead always passes on its nature (was half the time); Super Luck
// raises wild held-item odds like Compound Eyes; Steam Engine in the party hatches Eggs twice as fast, like Flame Body
// and Magma Armor. Code: src/field/encounter_check.c, src/field/enemy_party.c, src/field/egg_cycles.c, bytereplacement.
#define MODERN_FIELD_ABILITIES

// MOVE_EFFECTIVENESS_DISPLAY shows how well each move works against the opponents while picking a move. Singles: a line
// under the name in each move button ("Super ×2", "Resisted ×0.5", "Immune", ...). Doubles: a short "×2" / "Immune" per
// opponent in each move button, then the full line under each opponent on the target screen. Damaging moves get a
// multiplier; status moves only say "Immune" when the target's typing or ability would make them fail. Abilities count
// (Mold Breaker and co. bypass them as in battle), and an opponent under Illusion is judged as the Pokémon it's
// disguised as. Logic and drawing: src/battle/move_effectiveness_display.c; text: data/text/197.txt messages 1922-1937.
#define MOVE_EFFECTIVENESS_DISPLAY

// TRAINER_AI_NEW_MECHANICS teaches the trainer AI (the game's own Gen 4 AI script) the mechanics added after Gen 4:
// newer move effects are shown to the script as the Gen 4 effect it already has a routine for (Quiver Dance as Calm
// Mind, Shell Smash as Dragon Dance, Snowscape as Hail...); it sees snow (as hail), the primal weathers, Tailwind and
// frostbite; and its Basic and Expert flags get extra rules: immunities from newer abilities and types (the
// effectiveness display's logic, so MOVE_EFFECTIVENESS_DISPLAY too), terrains, primal weather, field effects that are
// already up, and newer moves that fail right now. Runs from overlay 155 (src/individual/TrainerAI_Main.c), loaded
// only while an AI battler picks its move. Tools\difficulty\runner\trainer_ai.js mirrors it.
#define TRAINER_AI_NEW_MECHANICS

// MART_EXPANSION allows for adding and modifying items to the mart inventories
#define MART_EXPANSION

// POKEATHLON_EXPANSION allows for adding and modifying items to the Pokéathlon shop inventories
// #define POKEATHLON_SHOP_EXPANSION

// STATIC_HP_BAR updates the HP bar to increase/decrease at a fixed rate like later generations
#define STATIC_HP_BAR

// UPDATED_MACHINE_MOVE_LABELS modernizes bag label rendering for machine moves (TMs, HMs, and TRs)
// to more closely match later generations. Note that disabling this will break TMs > 99 rendering in the bag
// Comment out the line below to disable this feature
#define UPDATE_MACHINE_MOVE_LABELS

// Configs the ball capture ratio. 4 emulates the behaviour in HeartGold. However, due to the modernization of
// the capture formula, it is only an estimate. Some are left as 4 to be less disruptive. Use GEN_LATEST for vanilla behaviour
#define NEST_BALL_GENERATION   GEN_LATEST
#define NET_BALL_GENERATION    GEN_LATEST
#define REPEAT_BALL_GENERATION GEN_LATEST
#define TIMER_BALL_GENERATION  GEN_LATEST
#define DUSK_BALL_GENERATION   GEN_LATEST
#define QUICK_BALL_GENERATION  GEN_LATEST
#define SAFARI_BALL_GENERATION 4
#define LURE_BALL_GENERATION   4
#define SPORT_BALL_GENERATION  4
#define MOON_BALL_GENERATION   GEN_LATEST

// If caught, the Pokémon's friendship is set to 200 in Generations II through VII, or 150 in Generation VIII onwards.
#define FRIEND_BALL_GENERATION GEN_LATEST

// THUNDER_STORM_WEATHER_ELECTRIC_TERRAIN makes the Thunder & Storm map header weathers set permanent
// Electric Terrain (and rain) in battle
// #define THUNDER_STORM_WEATHER_ELECTRIC_TERRAIN

// FOG_SETS_MISTY_TERRAIN makes the Fog map header weather set permanent Misty Terrain in battle
// #define FOG_WEATHER_MISTY_TERRAIN

// NATURAL_GIFT_POWER_GEN defines the power of Natural Gift based on generation. Gen 6 or higher are modernized values.
#define NATURAL_GIFT_POWER_GEN GEN_LATEST

// BLOCK_LEARNING_UNIMPLEMENTED_MOVES prevents learning moves that are not implemented
// based on the move having FLAG_UNUSABLE_UNIMPLEMENTED
#define BLOCK_LEARNING_UNIMPLEMENTED_MOVES

// VANILLA_PARADOX_BOOSTER_ENERGY_BEHAVIOUR makes the Paradox Booster item behave as it does in vanilla, where the
// DLC paradox forms can have Booster Energy tricked onto them.
// Further info: vxtwitter.com/DaWoblefet/status/1737659599480565762
// Comment out this define so all Paradox forms behave the same vis a vis Booster Energy
#define VANILLA_PARADOX_BOOSTER_ENERGY_BEHAVIOUR

// VANILLA_MYTHICALS disallows non vanilla mythical pokemon to be treated as mythical
// Vanilla behaviour adds shiiontic as a mythical more info here: https://xcancel.com/Sibuna_Switch/status/1613414136079323137
// if VANILLA_MYTHICALS is not defined, but you can change that in the EXTRA_MYTHICALS macro if you want to
// add or remove mythicals as you see fit
#define VANILLA_MYTHICALS

// DISABLE_CRITICAL_HP_WARNING should be used if you want to disable the warning whenever your pokemon is at critical health
// comment out this line if you do not want this to happen
#define DISABLE_CRITICAL_HP_WARNING

// UNSEEN_FIST_GENERATION defines the behavior that Unseen Fist should exhibit, where it either completely ignores Protect (<=8) or deals 0.25x Damage (>=9)
#define UNSEEN_FIST_GENERATION GEN_LATEST

// SHEER_FORCE_GENERATION set to GEN_CHAMPIONS lets Anger Shell, Berserk, Color Change and Pickpocket activate against Sheer Force moves. Removes the Sheer Force boost from Electro Shot
#define SHEER_FORCE_GENERATION GEN_LATEST

// PREVENT_SELECTING_BERRY_PREREQUISITE_MOVES_GENERATION actiavtes the struggle check for Belch/Stuff Cheeks in Generations before Champions
#define PREVENT_SELECTING_BERRY_PREREQUISITE_MOVES_GENERATION GEN_LATEST

// ENTIRE_PARTY_AFFECTS_ROCK_SMASH causes the abilities of all party Pokemon to influence the odds of getting an item from breaking rocks, rather than just the following Pokemon.
// #define ENTIRE_PARTY_AFFECTS_ROCK_SMASH

// SKIP_TUTORIAL_INFO will skip the tutorial when starting a new game and go straight to Professor Oak greeting you.
// uncomment the line out to get this functionality
#define SKIP_TUTORIAL_INFO

// GAME_SPEED_OPTION replaces the Options screen's TEXT SPEED row with GAME SPEED (x1 / x1.5 / x2). Text is always at the
// fast speed. The game's main loop normally waits for two screen refreshes per game step (30 steps a second); x1.5 skips
// the second wait on two of every three steps, x2 on every step (as fast as the DS can go, up to 60). The setting is kept
// in the save's text speed bits as 4 + choice, so older saves (0-2 there) start at x1. Labels: DSPRE text archive 0045.
#define GAME_SPEED_OPTION

// DEBUG_BUILD is never defined here: "Build debug ROM.bat" in the project folder builds with make DEBUG_BUILD=Y
// (Makefile: -DDEBUG_BUILD, output test_debug.nds instead of test.nds) and puts the debug code into DSPRE's ROM as
// MelonDS\test_debug.nds. A normal make leaves every debug option off (DEBUG_SEASON_SELECT above). The DSpico USB
// debug link (DSPICO_DEBUG_LINK) is parked on the dspico-debug-link branch.

// CUSTOM_TITLE_LOGO replaces the title screen's HeartGold logo with the hack's (data/graphics/title/title_logo.png,
// 256 x 120, up to 255 colours + see-through colour 0; packed into a/0/4/6 by scripts/build_title_logo.py). Make the PNG
// from the full-size artwork with the Desktop's Tools\title_logo\convert_logo.py.
#define CUSTOM_TITLE_LOGO

// CUSTOM_TITLE_SCENE (needs CUSTOM_TITLE_LOGO) replaces Ho-Oh on the title screen's bottom screen with Celebi: Ho-Oh's
// shapes are hidden in the scene model (sky and clouds stay) and data/graphics/title/celebi.nsbmd/.nsbca take the
// sparkle trail's place. Built on the Desktop with Title Scene\tools (build_celebi.py), then copied here.
#define CUSTOM_TITLE_SCENE

// CUSTOM_INTRO changes the opening movie (scripts/build_intro.py, archive a/2/6/2): the legendary flying out of the sun
// is Celebi (data/graphics/intro/celebi_flying.png) instead of Ho-Oh, and the starters scene shows Rowlet and Oshawott
// instead of Chikorita and Totodile (their battle front sprites, as the originals); Cyndaquil stays.
#define CUSTOM_INTRO

// FOREST_UI turns HeartGold's gold interface colours forest green (scripts/build_forest_ui.py): Oak's speech backgrounds
// (archive a/1/2/0 palettes 1 and 30) and the strip of the default message box frame, Type 1 (a/0/3/8 palette 26,
// colours 11-13), which Oak's speech also uses. The other frame types are unchanged.
#define FOREST_UI

// FROSTBITE replaces freeze with Legends: Arceus-style frostbite (an original design, 2026-10-20; Showdown has no frostbite,
// so this is a deliberate exception to following Showdown). It reuses the freeze status bit (saves keep working):
// - no lost turns, no thawing out by chance: it lasts until cured, like burn
// - 1/16 max HP damage at the end of each turn (Magic Guard prevents it), and the Pokémon's special moves do half damage
//   (like burn for physical moves)
// - Ice types are immune; everything that blocks or cures freeze blocks or cures it (Magma Armor, Comatose, Purifying
//   Salt, Leaf Guard in sun, Flower Veil, Misty Terrain, Safeguard, Shield Dust, Aspear/Lum Berry, Ice Heal, Natural
//   Cure, Shed Skin, Hydration, Healer, Refresh, Heal Bell...)
// - no move cures it, like burn: using Scald/Flame Wheel/Flare Blitz... doesn't, and neither does being hit by Scald or a
//   Fire move (2026-10-20)
// - Synchronize passes it on, Facade doubles while frostbitten, Psycho Shift transfers it; sun doesn't prevent it and
//   Shaymin-Sky doesn't change back; catch bonus x1.5 like burn
// - FRB icons (scripts/build_frostbite_icons.py, bytereplacement), "frostbite" text (data/text, data/Moves.c, DSPRE)
#define FROSTBITE

// Champions-specific move configurations. Set to 0 to use Scarlet/Violet values.
#define CHAMPIONS_POWER_CHANGES         1
#define CHAMPIONS_TYPE_CHANGES          1
#define CHAMPIONS_ACC_CHANGES           1
#define CHAMPIONS_PP_CHANGES            1
#define CHAMPIONS_EFFECT_CHANCE_CHANGES 1
// Champions ability changes (this hack, 2026-12-04): Stalwart's moves also ignore the target's substitute (like
// Infiltrator); Toxic Boost x2.0 instead of x1.5. (Flash Fire's boost already lasts through Mega Evolution here.)
#define CHAMPIONS_ABILITY_CHANGES       1

// EXPAND_TRAINER_PRIZE_MONEY allows for additional trainers to have prize money associated.
// Enable if you add new trainer classes or want to edit existing prize money ratios.
// Refer to src/trainermoney.c
#define EXPAND_TRAINER_PRIZE_MONEY

// EXPAND_TRAINER_GENDER_TABLE allows for adding/editing trainer genders.
// Enable if you add new trainer classes or want to edit existing trainer genders.
// Refer to src/pokemon.c
#define EXPAND_TRAINER_GENDER_TABLE

// EXPAND_MUSIC_TABLES allows for changing or expanding music tables.
// Refer to src/music_tables.c
#define EXPAND_MUSIC_TABLES

// EXPAND_ROAMERS allows for changing or expanding roamers.
// Refer to src/field_roamer.c
#define EXPAND_ROAMERS

// PLAY_MON_VICTORY_POSE enables the victory pose for Pokémon when fainting an opponent.
// Comment out this define if you want to disable this feature.
// (this hack: skipped while the Options screen's BATTLE SCENE is OFF, src/battle/battle_display.c)
#define PLAY_MON_VICTORY_POSE

// Dumps of the vanilla text (data/text), zone event data (data/eventdata/zone_event), and field scripts (data/scr_seq)
// are shipped as a reference so that a hack can be diffed against what the game originally shipped with.
// Dumped scripts are not built into the rom unless the matching define below is uncommented, so that a rom.nds edited with
// DSPRE, PokeText, or any other external tool keeps its own version of everything hg-engine does not itself change.
// hg-engine's own text archives and its common and trainer scripts are always built.
// #define BUILD_DUMPED_EVENTDATA
// #define BUILD_DUMPED_SCR_SEQ

#endif
