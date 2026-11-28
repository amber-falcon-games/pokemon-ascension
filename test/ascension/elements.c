#include "global.h"
#include "test/test.h"
#include "battle_lab.h"
#include "constants/battle.h"

// Pokémon Ascension F025 (D033): the Wet rule as data. Element 0 is Wet.
TEST("Elements (F025): Wet lifts Ground's Electric immunity to x1; dry Ground stays immune")
{
    EXPECT_EQ(BattleLab_ElementRuleTypeMod(0, TRUE, TYPE_ELECTRIC, TYPE_GROUND, UQ_4_12(0.0)), UQ_4_12(1.0));
    EXPECT_EQ(BattleLab_ElementRuleTypeMod(0, FALSE, TYPE_ELECTRIC, TYPE_GROUND, UQ_4_12(0.0)), UQ_4_12(0.0));
    EXPECT_EQ(BattleLab_ElementRuleTypeMod(0, TRUE, TYPE_WATER, TYPE_GROUND, UQ_4_12(2.0)), UQ_4_12(2.0));   // other types untouched
    EXPECT_EQ(BattleLab_ElementRuleTypeMod(0, TRUE, TYPE_ELECTRIC, TYPE_ROCK, UQ_4_12(1.0)), UQ_4_12(1.0));
}

TEST("Elements (F025): other Wet Pokémon take Electric x1.5; Wet Ground-types don't")
{
    EXPECT_EQ(BattleLab_ElementRuleExtraMod(0, TRUE, FALSE, TYPE_ELECTRIC, UQ_4_12(1.0)), UQ_4_12(1.5));
    EXPECT_EQ(BattleLab_ElementRuleExtraMod(0, TRUE, FALSE, TYPE_ELECTRIC, UQ_4_12(2.0)), UQ_4_12(3.0));
    EXPECT_EQ(BattleLab_ElementRuleExtraMod(0, TRUE, TRUE, TYPE_ELECTRIC, UQ_4_12(1.0)), UQ_4_12(1.0));
    EXPECT_EQ(BattleLab_ElementRuleExtraMod(0, FALSE, FALSE, TYPE_ELECTRIC, UQ_4_12(1.0)), UQ_4_12(1.0));
    EXPECT_EQ(BattleLab_ElementRuleExtraMod(0, TRUE, FALSE, TYPE_FIRE, UQ_4_12(1.0)), UQ_4_12(1.0));
}
