#include "global.h"
#include "test/test.h"
#include "battle_lab.h"

// Pokémon Ascension F023 (D031): which moves are used as well as laid, and when the AI lays a trap.
TEST("Trap (F023): light moves (power 60 or less, damaging) are used now as well as laid")
{
    EXPECT(BattleLab_TrapIsLight(40, TRUE));     // Ice Shard
    EXPECT(BattleLab_TrapIsLight(60, TRUE));
    EXPECT(!BattleLab_TrapIsLight(61, TRUE));
    EXPECT(!BattleLab_TrapIsLight(0, FALSE));    // status moves are only laid
    EXPECT(!BattleLab_TrapIsLight(1, TRUE));     // variable power (Low Kick...): only laid
}

TEST("Trap (F023): the AI lays one alongside a light move, one per side, keeping half its energy")
{
    EXPECT(BattleLab_AiTrapChoice(TRUE, FALSE, 200, 20, 200));    // 200 >= 30 + 100
    EXPECT(!BattleLab_AiTrapChoice(TRUE, TRUE, 200, 20, 200));    // its side already has one
    EXPECT(!BattleLab_AiTrapChoice(FALSE, FALSE, 200, 20, 200));  // not a light move
    EXPECT(!BattleLab_AiTrapChoice(TRUE, FALSE, 129, 20, 200));   // too little energy left
}
