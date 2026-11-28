#include "global.h"
#include "test/test.h"
#include "battle_lab.h"

// Pokémon Ascension F024 (D032): the outgoing Pokémon's retreat cost.
TEST("Switching (F024): a chosen switch costs the outgoing Pokémon 10% of its max energy")
{
    EXPECT_EQ(BattleLab_RetreatCost(200), 20);
    EXPECT_EQ(BattleLab_RetreatCost(145), 14);
    EXPECT_EQ(BattleLab_RetreatCost(5), 1);   // never free while it has energy to spend
    EXPECT_EQ(BattleLab_RetreatCost(0), 0);
}
