#include "global.h"
#include "test/battle.h"
#include "battle_lab.h"

// Pokémon Ascension F019: a campaign battle with the overhaul on keeps the energy spent.
SINGLE_BATTLE_TEST("Energy: a campaign battle saves the energy your Pokémon spent")
{
    GIVEN {
        gAscensionCombatTestOverride = TRUE;
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_TACKLE); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        MESSAGE("Wobbuffet used Tackle!");
    } THEN {
        EXPECT_GT(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_ASC_FATIGUE), 0);
        EXPECT_LT(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_ASC_FATIGUE), 30);
    }
}

SINGLE_BATTLE_TEST("Energy items (F019): a Max Elixir in a campaign battle restores energy, not PP")
{
    u32 fatigue = 60;   // the battle starts at 40% energy
    GIVEN {
        gAscensionCombatTestOverride = TRUE;
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
        SetMonData(&PLAYER_PARTY[0], MON_DATA_ASC_FATIGUE, &fatigue);
    } WHEN {
        TURN { USE_ITEM(player, ITEM_MAX_ELIXIR, partyIndex: 0); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        MESSAGE("Wobbuffet's energy was restored!");
    } THEN {
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_ASC_FATIGUE), 0);
    }
}

// F036: in an energy battle a Leppa Berry restores a quarter of the holder's energy once it is
// Exhausted (25% or less), in place of PP (which doesn't run down there).
SINGLE_BATTLE_TEST("Energy items (F036): a held Leppa Berry restores energy when its holder is Exhausted")
{
    u32 fatigue = 80;   // the battle starts at 20% energy: Exhausted
    GIVEN {
        gAscensionCombatTestOverride = TRUE;
        PLAYER(SPECIES_WOBBUFFET) { Item(ITEM_LEPPA_BERRY); }
        OPPONENT(SPECIES_WOBBUFFET);
        SetMonData(&PLAYER_PARTY[0], MON_DATA_ASC_FATIGUE, &fatigue);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        MESSAGE("Wobbuffet regained energy\nusing its Leppa Berry!");
    } THEN {
        EXPECT_LT(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_ASC_FATIGUE), 80);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_HELD_ITEM), ITEM_NONE);
    }
}

SINGLE_BATTLE_TEST("Energy items (F036): a Leppa Berry waits while its holder has energy to spare")
{
    GIVEN {
        gAscensionCombatTestOverride = TRUE;
        PLAYER(SPECIES_WOBBUFFET) { Item(ITEM_LEPPA_BERRY); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        NOT MESSAGE("Wobbuffet regained energy\nusing its Leppa Berry!");
    } THEN {
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_HELD_ITEM), ITEM_LEPPA_BERRY);
    }
}
