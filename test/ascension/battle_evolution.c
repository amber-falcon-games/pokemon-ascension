#include "global.h"
#include "test/battle.h"

// F039 (D059): only a Pokémon attuned to a Mega form (it Mega Evolved in battle before) Mega Evolves
// for good at a level-up.
#define MEGA_ATTUNED(bits) do { u32 a_ = (bits); SetMonData(gBattleTestRunnerState->data.currentMon, MON_DATA_ASC_MEGA_ATTUNED, &a_); } while (0)
#include "battle_lab.h"
#include "ascension_moves.h"

// Pokémon Ascension F029 (D041-1): a level-up evolution happens on the spot while the battle goes on
// (BattleScript_AscEvolveInBattle). Not covered here: the test runner gives no experience in trainer
// battles, and a wild single battle is over once its Pokémon faints (D087, below).

// D087 (owner playtest): when that knockout ends the battle, there is no evolution in battle; the
// Pokémon evolves afterwards, as in Gen 3 (it is marked as levelled up for that).
WILD_BATTLE_TEST("Battle evolution (D087): no evolution in battle once the battle is over")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    GIVEN {
        u32 exp = gExperienceTables[gSpeciesInfo[SPECIES_MUDKIP].growthRate][16] - 1;
        gAscensionMoveListTestOverride = TRUE;
        PLAYER(SPECIES_MUDKIP) { Level(15); }
        SetMonData(&PLAYER_PARTY[0], MON_DATA_EXP, &exp);
        OPPONENT(SPECIES_CATERPIE) { Level(10); HP(1); }
    } WHEN {
        TURN { MOVE(player, MOVE_TACKLE); }
    } SCENE {
        MESSAGE("The wild Caterpie fainted!");
        NOT MESSAGE("What? Mudkip is evolving!\n(B: stop)");
    } THEN {
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_LEVEL), 16);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_MUDKIP);
        EXPECT(gLeveledUpInBattle & 1);
    }
}

// D042: a role reaching 100 in a battle no longer evolves a Pokémon early (Mudkip evolves at 16).
WILD_BATTLE_TEST("Battle evolution (F030): a role reaching 100 no longer evolves Mudkip early")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    GIVEN {
        u32 affinity = 99;
        gAscensionCombatTestOverride = TRUE;
        gAscensionMoveListTestOverride = TRUE;
        PLAYER(SPECIES_MUDKIP) { Level(13); }
        SetMonData(&PLAYER_PARTY[0], MON_DATA_ASC_AFFINITY, &affinity);
        OPPONENT(SPECIES_CATERPIE) { Level(2); HP(1); }
    } WHEN {
        TURN { MOVE(player, MOVE_TACKLE); }
    } SCENE {
        MESSAGE("The wild Caterpie fainted!");
        NOT MESSAGE("What? Mudkip is evolving!\n(B: stop)");
    } THEN {
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_MUDKIP);
    }
}

WILD_BATTLE_TEST("Battle evolution (F030): no trigger, no early evolution")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    GIVEN {
        gAscensionCombatTestOverride = TRUE;
        gAscensionMoveListTestOverride = TRUE;
        PLAYER(SPECIES_MUDKIP) { Level(13); }
        OPPONENT(SPECIES_CATERPIE) { Level(2); HP(1); }
    } WHEN {
        TURN { MOVE(player, MOVE_TACKLE); }
    } SCENE {
        MESSAGE("The wild Caterpie fainted!");
        NOT MESSAGE("What? Mudkip is evolving!\n(B: stop)");
    } THEN {
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_MUDKIP);
    }
}

// D042 (0.6.0 playtest): the clutch knockout no longer evolves a Pokémon early.
WILD_BATTLE_TEST("Battle evolution (F030): a knockout on 1 HP no longer evolves Mudkip early")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    GIVEN {
        gAscensionCombatTestOverride = TRUE;
        gAscensionMoveListTestOverride = TRUE;
        PLAYER(SPECIES_MUDKIP) { Level(11); HP(1); }
        OPPONENT(SPECIES_CATERPIE) { Level(2); HP(1); }
    } WHEN {
        TURN { MOVE(player, MOVE_TACKLE); }
    } SCENE {
        MESSAGE("The wild Caterpie fainted!");
        NOT MESSAGE("What? Mudkip is evolving!\n(B: stop)");
    } THEN {
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_MUDKIP);
    }
}

// F031 (D042) + D087: holding its Mega Stone at a level-up Mega Evolves it on the spot while the battle
// goes on. When that knockout ends the battle it does not: the stone is kept, and the Pokémon is
// flagged for the usual after-battle evolution, which uses the stone up and names the Mega in full
// (pokemon.c EVO_MODE_NORMAL, evolution_scene.c Ascension_EvolvedFormName; F034c).
WILD_BATTLE_TEST("Battle evolution (F031/D087): a Mega level-up that ends the battle waits for after the battle")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    GIVEN {
        u32 exp = gExperienceTables[gSpeciesInfo[SPECIES_VENUSAUR].growthRate][41] - 1;
        gAscensionMoveListTestOverride = TRUE;
        PLAYER(SPECIES_VENUSAUR) { Level(40); Item(ITEM_VENUSAURITE); MEGA_ATTUNED(1); }
        SetMonData(&PLAYER_PARTY[0], MON_DATA_EXP, &exp);
        OPPONENT(SPECIES_CATERPIE) { Level(10); HP(1); }
    } WHEN {
        TURN { MOVE(player, MOVE_TACKLE); }
    } SCENE {
        MESSAGE("The wild Caterpie fainted!");
        NOT MESSAGE("What? Venusaur is evolving!\n(B: stop)");
    } THEN {
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_LEVEL), 41);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_VENUSAUR);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_HELD_ITEM), ITEM_VENUSAURITE);
        EXPECT(gLeveledUpInBattle & 1);
    }
}
