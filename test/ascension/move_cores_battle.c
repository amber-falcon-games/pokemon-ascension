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

SINGLE_BATTLE_TEST("F055: a Core mastered on the tree updates the battle's move list at once")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    // Charmander Lv10's Ember branch: Ember 4 -> Fire Fang 17 -> Flamethrower 24. Mastering a
    // Flamethrower Core jumps the branch there, so Ember leaves the list in this battle.
    GIVEN {
        gAscensionCombatTestOverride = TRUE;
        gAscensionMoveListTestOverride = TRUE;
        gAscCoreMasteryUsesTestOverride = 1;
        PLAYER(SPECIES_CHARMANDER) { Level(10); Item(ITEM_TM_FLAMETHROWER); }
        OPPONENT(SPECIES_BLISSEY) { Level(50); }
    }
    WHEN { TURN { MOVE(player, MOVE_FLAMETHROWER); } }
    SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_FLAMETHROWER, player);
        MESSAGE("Charmander has mastered\nFlamethrower!{WAIT_SE}\p");
    }
    THEN {
        u32 i;
        bool32 ember = FALSE, flamethrower = FALSE;
        for (i = 0; i < MAX_BATTLE_MOVES; i++)
        {
            ember |= (gBattleMons[B_POSITION_PLAYER_LEFT].moves[i] == MOVE_EMBER);
            flamethrower |= (gBattleMons[B_POSITION_PLAYER_LEFT].moves[i] == MOVE_FLAMETHROWER);
        }
        EXPECT(!ember);
        EXPECT(flamethrower);
        gAscCoreMasteryUsesTestOverride = 0;
    }
}

SINGLE_BATTLE_TEST("F055: the mastery message comes before a Red Card switches the attacker out")
{
    GIVEN {
        gAscensionCombatTestOverride = TRUE;
        gAscensionMoveListTestOverride = TRUE;
        gAscCoreMasteryUsesTestOverride = 1;
        PLAYER(SPECIES_CHARMANDER) { Level(10); Item(ITEM_TM_BRICK_BREAK); }
        PLAYER(SPECIES_SQUIRTLE) { Level(10); }
        OPPONENT(SPECIES_BLISSEY) { Level(50); Item(ITEM_RED_CARD); }
    }
    WHEN { TURN { MOVE(player, MOVE_BRICK_BREAK); } }
    SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_BRICK_BREAK, player);
        MESSAGE("Charmander has mastered\nBrick Break!{WAIT_SE}\p");
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_HELD_ITEM_EFFECT, opponent);
    }
    THEN {
        EXPECT(AscCore_IsMastered(&gParties[B_TRAINER_PLAYER][0].box, AscCore_FromItem(ITEM_TM_BRICK_BREAK)));
        EXPECT_EQ(Ascension_TakeCoreMastered(0), MOVE_NONE);   // nothing left pending
        gAscCoreMasteryUsesTestOverride = 0;
    }
}
