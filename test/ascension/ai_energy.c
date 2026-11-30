#include "global.h"
#include "test/test.h"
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
