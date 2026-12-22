#include "global.h"
#include "test/battle.h"
#include "battle_lab.h"
#include "ascension_moves.h"
#include "ascension_progression.h"

// Pokémon Ascension F027 progression in battle (F071, D121: actions no longer build role affinity).
// Machamp's Steadfast node is at Lv 40 (F071: by level alone). Levelling to 40 in battle unlocks it,
// and the new ability is announced after the experience.
WILD_BATTLE_TEST("Progression (F071): a new ability node is announced at its level")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    GIVEN {
        u32 exp = gExperienceTables[gSpeciesInfo[SPECIES_MACHAMP].growthRate][40] - 1;
        gAscensionCombatTestOverride = TRUE;
        gAscensionMoveListTestOverride = TRUE;
        PLAYER(SPECIES_MACHAMP) { Level(39); }
        SetMonData(&PLAYER_PARTY[0], MON_DATA_EXP, &exp);
        OPPONENT(SPECIES_CATERPIE) { Level(2); HP(1); }
    } WHEN {
        TURN { MOVE(player, MOVE_STRENGTH); }
    } SCENE {
        MESSAGE("The wild Caterpie fainted!");
        MESSAGE("Machamp's ability\nbecame Steadfast!{WAIT_SE}\p");
    } THEN {
        EXPECT_EQ(GetMonAbility(&gParties[B_TRAINER_PLAYER][0]), ABILITY_STEADFAST);
    }
}

// F032e, F040 (D072-1): a trainer's Pokémon battle 10% higher on Normal, 20% on Hard, as listed on Easy.
SINGLE_BATTLE_TEST("Progression (F032e): the difficulty shifts trainers' levels")
{
    u32 difficulty, level;
    PARAMETRIZE { difficulty = DIFFICULTY_NORMAL; level = 22; }
    PARAMETRIZE { difficulty = DIFFICULTY_HARD; level = 24; }
    PARAMETRIZE { difficulty = DIFFICULTY_EASY; level = 20; }
    GIVEN {
        gAscensionMoveListTestOverride = TRUE;
        Ascension_SetDifficulty(difficulty);
        PLAYER(SPECIES_WOBBUFFET) { Level(20); }
        OPPONENT(SPECIES_WOBBUFFET) { Level(20); }
    } WHEN {
        TURN { }
    } THEN {
        EXPECT_EQ(gBattleMons[1].level, level);
        Ascension_SetDifficulty(DIFFICULTY_NORMAL);
    }
}
