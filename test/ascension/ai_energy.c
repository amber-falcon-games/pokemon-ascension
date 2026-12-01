#include "global.h"
#include "test/battle.h"
#include "battle_lab.h"

// Pokémon Ascension F032a: the AI's energy-aware move scoring.
TEST("AI energy (F032a): a move that would leave the AI Exhausted is marked down, unless it knocks out")
{
    EXPECT_EQ(BattleLab_AiEnergyPenalty(10, 80, 80, FALSE), 0);     // 70/80 left: fine
    EXPECT_GE(BattleLab_AiEnergyPenalty(10, 30, 80, FALSE), 8);     // 20/80 left: Exhausted
    EXPECT_LT(BattleLab_AiEnergyPenalty(10, 30, 80, TRUE), 8);      // but it knocks the target out
    EXPECT_EQ(BattleLab_AiEnergyPenalty(0, 10, 80, FALSE), 0);      // free moves cost nothing
    EXPECT_EQ(BattleLab_AiEnergyPenalty(40, 30, 80, FALSE), 0);     // unaffordable: not chosen anyway
}

TEST("AI energy (F032a): below half energy, a dearer move loses more than a cheaper one")
{
    EXPECT_EQ(BattleLab_AiEnergyPenalty(4, 50, 80, FALSE), 0);      // at or above half: no low-energy cost
    EXPECT_GT(BattleLab_AiEnergyPenalty(12, 39, 80, TRUE), BattleLab_AiEnergyPenalty(3, 39, 80, TRUE));
}

// F034d (D052): Protect holds until its user's next action. A foe that would act again before the
// player does has nothing to gain from it, so the AI marks it down there (Hard League runs had
// Glalie protecting 119 times in a row).
AI_SINGLE_BATTLE_TEST("AI energy (F034d): the AI marks Protect down when it acts again before any foe")
{
    GIVEN {
        gAscensionCombatTestOverride = TRUE;
        AI_FLAGS(AI_FLAG_SMART_TRAINER);
        PLAYER(SPECIES_WOBBUFFET) { Speed(100); Moves(MOVE_TACKLE, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(250); HP(1); Moves(MOVE_PROTECT, MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); SCORE_GT_VAL(opponent, MOVE_PROTECT, 70); }   // opening round: both act
        // Round 2 (clock 400): the foe acts alone and would act again (800) before the player (1000).
        // The player's next choice, Tackle, is used in round 4.
        TURN { MOVE(player, MOVE_TACKLE); SCORE_LT_VAL(opponent, MOVE_PROTECT, 70); }
        TURN { }   // round 3 (800): the foe alone; the player acts before its next turn, so Protect is fair
        TURN { }   // round 4 (1000): the player's Tackle ends it
    }
}

// F034d: an AI Pokémon locked out of every move (Exhausted locks Hydro Pump) still acts: it
// Struggles. Hydro Pump drains Kingdra; Water Absorb keeps Vaporeon safe; the recoil ends it.
AI_SINGLE_BATTLE_TEST("AI energy (F034d): an AI that can't afford any move still acts")
{
    GIVEN {
        gAscensionCombatTestOverride = TRUE;
        AI_FLAGS(AI_FLAG_BASIC_TRAINER);
        PLAYER(SPECIES_VAPOREON) { Ability(ABILITY_WATER_ABSORB); Speed(100); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_KINGDRA) { HP(1); Speed(100); Moves(MOVE_HYDRO_PUMP); }
    } WHEN {
        for (u32 i = 0; i < 7; i++)
            TURN { MOVE(player, MOVE_CELEBRATE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_STRUGGLE, opponent);
    }
}
