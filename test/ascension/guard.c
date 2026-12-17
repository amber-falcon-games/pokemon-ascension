#include "global.h"
#include "test/test.h"
#include "ascension_moves.h"
#include "battle_lab.h"

// Pokémon Ascension F022 (D030): the guard's damage cut, and when the AI guards and counters.
TEST("Guard (F022): the cut follows power and type, capped at 100%")
{
    EXPECT_EQ(BattleLab_GuardReduction(80, 10, 80, FALSE), 75);    // equal power, neutral: 75%
    EXPECT_EQ(BattleLab_GuardReduction(100, 20, 75, FALSE), 100);  // Iron Tail (Steel) vs Rock Slide: full block
    EXPECT_EQ(BattleLab_GuardReduction(100, 10, 100, FALSE), 75);  // Iron Tail vs Earthquake (Steel vs Ground: x1)
    EXPECT_EQ(BattleLab_GuardReduction(40, 5, 120, FALSE), 12);    // weak and resisted: only a little
    EXPECT_EQ(BattleLab_GuardReduction(100, 0, 80, FALSE), 0);     // no effect against that type at all
}

TEST("Guard (F022): a critical hit halves the cut; variable-power moves count as 60")
{
    EXPECT_EQ(BattleLab_GuardReduction(100, 20, 75, TRUE), 50);
    EXPECT_EQ(BattleLab_GuardReduction(1, 10, 60, FALSE), 75);
    EXPECT_EQ(BattleLab_GuardReduction(60, 10, 0, FALSE), 75);
}

TEST("Guard (F022): the AI guards against a first, heavy, matching hit it can't pre-empt")
{
    struct AscAiGuardCheck c = {.damaging = TRUE, .categoryMatches = TRUE, .targetActsFirst = TRUE,
                                .knocksOut = FALSE, .threatDamage = 60, .hp = 100};
    EXPECT(BattleLab_AiGuardChoice(&c));
    c.threatDamage = 40;                                   // under half its health: just attack
    EXPECT(!BattleLab_AiGuardChoice(&c));
    c.threatDamage = 60; c.targetActsFirst = FALSE;        // it acts first anyway
    EXPECT(!BattleLab_AiGuardChoice(&c));
    c.targetActsFirst = TRUE; c.knocksOut = TRUE;          // its own move wins outright
    EXPECT(!BattleLab_AiGuardChoice(&c));
    c.knocksOut = FALSE; c.categoryMatches = FALSE;        // physical can't meet special
    EXPECT(!BattleLab_AiGuardChoice(&c));
    c.categoryMatches = TRUE; c.damaging = FALSE;          // status moves can't guard
    EXPECT(!BattleLab_AiGuardChoice(&c));
}

TEST("Guard (F022): the AI counters only with a quarter of its energy to spare")
{
    EXPECT(BattleLab_AiCounterChoice(50, 200));
    EXPECT(!BattleLab_AiCounterChoice(49, 200));
}

// Pokémon Ascension F038c-2 (D054-4a): Route 102 Youngster Allen's Machop (Lv 5) teaches COUNTER.
TEST("Early tactics trainer (F038c-2): a Lv 5 Machop has Revenge, which it can use as a COUNTER")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    u16 list[MAX_BATTLE_MOVES];
    u32 count, i;
    bool32 found = FALSE;
    gAscensionMoveListTestOverride = TRUE;
    CreateMon(&mon, SPECIES_MACHOP, 5, 0, OTID_STRUCT_PRESET(0));
    Ascension_SeasonMon(&mon, FALSE);
    count = Ascension_BuildTalentList(&mon, list, NULL);
    for (i = 0; i < count; i++)
        if (list[i] == MOVE_REVENGE)
            found = TRUE;
    gAscensionMoveListTestOverride = FALSE;
    EXPECT(found);
    EXPECT(BattleLab_MoveFitsAction(MOVE_REVENGE, ASC_ACTION_COUNTER));
    EXPECT(BattleLab_ActionIsStance(MOVE_REVENGE, ASC_ACTION_COUNTER));
}
