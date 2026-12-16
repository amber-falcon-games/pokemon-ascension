#include "global.h"
#include "test/battle.h"
#include "ascension_cores.h"
#include "ascension_moves.h"

// Pokémon Ascension F055 (owner, 2026-12-16): the battle use that fills a Move Core masters it at
// once, and the battle says so when the move ends. Battle tests cannot preset a Pokémon's progress,
// so the Core here fills in one use.
SINGLE_BATTLE_TEST("F055: the use that fills a worn Core masters it in battle with a message")
{
    GIVEN {
        gAscensionCombatTestOverride = TRUE;
        gAscensionMoveListTestOverride = TRUE;
        gAscCoreMasteryUsesTestOverride = 1;
        PLAYER(SPECIES_CHARMANDER) { Level(10); Item(ITEM_TM_BRICK_BREAK); }
        OPPONENT(SPECIES_BLISSEY) { Level(50); }
    }
    WHEN { TURN { MOVE(player, MOVE_BRICK_BREAK); } }
    SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_BRICK_BREAK, player);
        MESSAGE("Charmander has mastered\nBrick Break!{WAIT_SE}\p");
    }
    THEN {
        EXPECT(AscCore_IsMastered(&gParties[B_TRAINER_PLAYER][0].box, AscCore_FromItem(ITEM_TM_BRICK_BREAK)));
        gAscCoreMasteryUsesTestOverride = 0;
    }
}
