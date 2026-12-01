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

// F034d: Protect lasts only its own round. A fast foe acting alone in a timeline round has nothing to
// block, so the AI marks Protect down there (Hard League: Glalie protected 119 times against nothing).
AI_SINGLE_BATTLE_TEST("AI energy (F034d): the AI marks Protect down in a round where no foe acts")
{
    GIVEN {
        gAscensionCombatTestOverride = TRUE;
        AI_FLAGS(AI_FLAG_SMART_TRAINER);
        PLAYER(SPECIES_WOBBUFFET) { Speed(100); Moves(MOVE_TACKLE, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(200); HP(1); Moves(MOVE_PROTECT, MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); SCORE_GT_VAL(opponent, MOVE_PROTECT, 70); }   // opening round: both act, Protect can block
        // Round 2: the fast foe acts alone. (The slow player's next choice, Tackle, is used in round 3.)
        TURN { MOVE(player, MOVE_TACKLE); SCORE_LT_VAL(opponent, MOVE_PROTECT, 70); }
        TURN { }                                 // round 3: both act; Tackle ends it
    }
}
