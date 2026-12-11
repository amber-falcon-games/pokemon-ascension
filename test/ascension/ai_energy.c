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

// F034d: the energy penalty never drops a working move to or below a move the AI marked as bad
// (Hard League: Glalie's Sheer Cold on a higher-level Swampert beat its real attacks thousands of times).
TEST("AI energy (F034d): the energy penalty keeps working moves above known-bad ones")
{
    EXPECT_EQ(BattleLab_AiApplyEnergyPenalty(100, 12, 90), 91);   // would be 88: stays above the bad move's 90
    EXPECT_EQ(BattleLab_AiApplyEnergyPenalty(100, 5, 90), 95);    // still above it: lowered as usual
    EXPECT_EQ(BattleLab_AiApplyEnergyPenalty(100, 12, 0), 88);    // no bad move: lowered as usual
    EXPECT_EQ(BattleLab_AiApplyEnergyPenalty(90, 12, 90), 78);    // the bad move itself can go lower
    EXPECT_EQ(BattleLab_AiApplyEnergyPenalty(5, 12, 0), 1);       // never ruled out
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
        for (u32 i = 0; i < 4; i++)   // D086: costlier moves drain Kingdra sooner (was 7 rounds)
            TURN { MOVE(player, MOVE_CELEBRATE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_STRUGGLE, opponent);
    }
}

// F034d: Endeavor fails when the foe has no more HP than the user. Upstream's AI doesn't check it,
// so the Lab marks it as bad (Hard League runs had Swampert using it thousands of times), but only in
// a round no foe acts in: in the opening round a foe's hit could still lower the user's HP first.
AI_SINGLE_BATTLE_TEST("AI energy (F034d): the AI marks a failing Endeavor as bad")
{
    GIVEN {
        gAscensionCombatTestOverride = TRUE;
        AI_FLAGS(AI_FLAG_BASIC_TRAINER);
        PLAYER(SPECIES_GLALIE) { Level(100); HP(1); Speed(100); Moves(MOVE_TACKLE, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_SWAMPERT) { Level(55); HP(1); Speed(200); Moves(MOVE_ENDEAVOR, MOVE_GROWL); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); SCORE_GT_VAL(opponent, MOVE_ENDEAVOR, AI_SCORE_DEFAULT - 10); }   // opening round: both act
        // Round 2 (clock 500): Swampert acts alone. (The player's Tackle is used in round 3.)
        TURN { MOVE(player, MOVE_TACKLE); SCORE_LT_VAL(opponent, MOVE_ENDEAVOR, AI_SCORE_DEFAULT - 9); }
        TURN { }   // round 3 (1000): both act; the Tackle ends it
    }
}

// F034d: a one-hit KO move always fails on a higher-level target (Glalie's Sheer Cold on Swampert).
AI_SINGLE_BATTLE_TEST("AI energy (F034d): the AI marks a one-hit KO move on a higher-level foe as bad")
{
    GIVEN {
        gAscensionCombatTestOverride = TRUE;
        AI_FLAGS(AI_FLAG_BASIC_TRAINER);
        PLAYER(SPECIES_SWAMPERT) { Level(55); Speed(50); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_GLALIE) { Level(52); Speed(100); Moves(MOVE_SHEER_COLD, MOVE_ICE_BEAM); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); SCORE_LT_VAL(opponent, MOVE_SHEER_COLD, AI_SCORE_DEFAULT - 9); }
    }
}
