#include "global.h"
#include "test/battle.h"
#include "ascension_gear.h"

// Pokémon Ascension F054b (D101-3, D101-6): both gear slots work in battle, items come back after battle.

SINGLE_BATTLE_TEST("F054b: Leftovers in both slots heals twice at the end of the turn")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { MaxHP(160); HP(1); Item(ITEM_LEFTOVERS); AscItem2(ITEM_LEFTOVERS); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {}
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_HELD_ITEM_EFFECT, player);
        HP_BAR(player, damage: -10);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_HELD_ITEM_EFFECT, player);
        HP_BAR(player, damage: -10);
    }
}

SINGLE_BATTLE_TEST("F054b: a second-slot Sitrus Berry works while the first slot holds Leftovers")
{
    GIVEN {
        ASSUME(GetItemHoldEffect(ITEM_SITRUS_BERRY) == HOLD_EFFECT_RESTORE_PCT_HP);
        PLAYER(SPECIES_WOBBUFFET) { MaxHP(100); HP(60); Item(ITEM_LEFTOVERS); AscItem2(ITEM_SITRUS_BERRY); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SCRATCH, WITH_RNG(RNG_DAMAGE_MODIFIER, 0)); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, opponent);
        HP_BAR(player);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_HELD_ITEM_BERRY, player);
    }
}

SINGLE_BATTLE_TEST("F054b: with only a second-slot item, Leftovers still heals")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { MaxHP(160); HP(1); AscItem2(ITEM_LEFTOVERS); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {}
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_HELD_ITEM_EFFECT, player);
        HP_BAR(player, damage: -10);
    }
}

SINGLE_BATTLE_TEST("F054b: Knock Off takes the first slot's item; the second slot's item moves up")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Item(ITEM_POKE_DOLL); AscItem2(ITEM_LEFTOVERS); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_KNOCK_OFF, WITH_RNG(RNG_DAMAGE_MODIFIER, 0)); }
        TURN {}
    } SCENE {
        MESSAGE("The opposing Wobbuffet knocked off Wobbuffet's Poké Doll!");
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_HELD_ITEM_EFFECT, player);   // Leftovers, moved up
        HP_BAR(player);
    } THEN {
        // After battle both come back (Gen 9: knocked-off items are restored).
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_HELD_ITEM), ITEM_POKE_DOLL);
        EXPECT_EQ(AscGear_GetItem(&gParties[B_TRAINER_PLAYER][0], 1), ITEM_LEFTOVERS);
    }
}

SINGLE_BATTLE_TEST("F054b: after battle both slots have their items back, except an eaten berry")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { MaxHP(100); HP(60); Item(ITEM_LEFTOVERS); AscItem2(ITEM_SITRUS_BERRY); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_SCRATCH, WITH_RNG(RNG_DAMAGE_MODIFIER, 0)); MOVE(player, MOVE_SCRATCH); }
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_HELD_ITEM_BERRY, player);
    } THEN {
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_HELD_ITEM), ITEM_LEFTOVERS);
        EXPECT_EQ(AscGear_GetItem(&gParties[B_TRAINER_PLAYER][0], 1), ITEM_NONE);
    }
}

SINGLE_BATTLE_TEST("F054b: an opponent's Pokémon has no second slot")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { Item(ITEM_LEFTOVERS); }
    } WHEN {
        TURN {}
    } THEN {
        EXPECT(!AscGear_BattleHasSecond(1));
    }
}

