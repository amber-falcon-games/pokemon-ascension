#include "global.h"
#include "test/battle.h"

// F039 (D059): only a Pokémon attuned to a Mega form (it Mega Evolved in battle before) Mega Evolves
// for good at a level-up.
#define MEGA_ATTUNED(bits) do { u32 a_ = (bits); SetMonData(gBattleTestRunnerState->data.currentMon, MON_DATA_ASC_MEGA_ATTUNED, &a_); } while (0)
#include "battle_lab.h"
#include "ascension_moves.h"

// Pokémon Ascension F029 (D041-1): a level-up evolution happens on the spot, mid-battle.
WILD_BATTLE_TEST("Battle evolution (F029): Mudkip levels up to 16 and evolves into Marshtomp on the spot")
{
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
        MESSAGE("What? Mudkip is evolving!\n(B: stop)");
        MESSAGE("Mudkip evolved into\nMarshtomp!{WAIT_SE}\p");
    } THEN {
        u32 i;
        bool32 mudShot = FALSE;
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_MARSHTOMP);
        EXPECT_EQ(gBattleMons[0].species, SPECIES_MARSHTOMP);
        for (i = 0; i < MAX_BATTLE_MOVES; i++)   // Marshtomp's Mud Shot branch (Lv 16), usable at once
            mudShot |= (gBattleMons[0].moves[i] == MOVE_MUD_SHOT);
        EXPECT(mudShot);
    }
}

// D042: a role reaching 100 in a battle no longer evolves a Pokémon early (Mudkip evolves at 16).
WILD_BATTLE_TEST("Battle evolution (F030): a role reaching 100 no longer evolves Mudkip early")
{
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

// F031 (D042): holding its Mega Stone at a level-up Mega Evolves it on the spot, using up the stone.
WILD_BATTLE_TEST("Battle evolution (F031): Venusaur holding Venusaurite levels up and Mega Evolves, using it up")
{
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
        MESSAGE("What? Venusaur is evolving!\n(B: stop)");
    } THEN {
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_VENUSAUR_MEGA);
        EXPECT_EQ(gBattleMons[0].species, SPECIES_VENUSAUR_MEGA);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_HELD_ITEM), ITEM_NONE);
    }
}

// F034c (owner playtest): a Mega form's species name is its base's, so the message names it in full.
WILD_BATTLE_TEST("Battle evolution (F034c): a Mega Evolution names the Mega in full")
{
    GIVEN {
        u32 exp = gExperienceTables[gSpeciesInfo[SPECIES_VENUSAUR].growthRate][33] - 1;
        gAscensionMoveListTestOverride = TRUE;
        PLAYER(SPECIES_VENUSAUR) { Level(32); Item(ITEM_VENUSAURITE); MEGA_ATTUNED(1); }
        SetMonData(&PLAYER_PARTY[0], MON_DATA_EXP, &exp);
        OPPONENT(SPECIES_CATERPIE) { Level(10); HP(1); }
    } WHEN {
        TURN { MOVE(player, MOVE_TACKLE); }
    } SCENE {
        MESSAGE("The wild Caterpie fainted!");
        MESSAGE("What? Venusaur is evolving!\n(B: stop)");
        MESSAGE("Venusaur evolved into\nMega Venusaur!{WAIT_SE}\p");
    } THEN {
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_VENUSAUR_MEGA);
    }
}
