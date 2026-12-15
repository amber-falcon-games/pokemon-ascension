#include "global.h"
#include "test/battle.h"
#include "ascension_moves.h"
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


SINGLE_BATTLE_TEST("F054b: a Choice Band in the second slot boosts physical damage")
{
    s16 damage[2];
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Item(ITEM_POKE_DOLL); }
        PLAYER(SPECIES_WOBBUFFET) { Nature(NATURE_DOCILE); Item(ITEM_POKE_DOLL); AscItem2(ITEM_CHOICE_BAND); }   // another personality
        OPPONENT(SPECIES_WOBBUFFET) { MaxHP(999); HP(999); }
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH, WITH_RNG(RNG_DAMAGE_MODIFIER, 0)); }
        TURN { SWITCH(player, 1); }
        TURN { MOVE(player, MOVE_SCRATCH, WITH_RNG(RNG_DAMAGE_MODIFIER, 0)); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, player);
        HP_BAR(opponent, captureDamage: &damage[0]);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, player);
        HP_BAR(opponent, captureDamage: &damage[1]);
    } THEN {
        EXPECT_MUL_EQ(damage[0], Q_4_12(1.5), damage[1]);
    }
}

SINGLE_BATTLE_TEST("F054b: Life Orb in both slots stacks (duplicates allowed)")
{
    s16 damage[2];
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Item(ITEM_LIFE_ORB); }
        PLAYER(SPECIES_WOBBUFFET) { Nature(NATURE_DOCILE); Item(ITEM_LIFE_ORB); AscItem2(ITEM_LIFE_ORB); }   // another personality
        OPPONENT(SPECIES_WOBBUFFET) { MaxHP(999); HP(999); }
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH, WITH_RNG(RNG_DAMAGE_MODIFIER, 0)); }
        TURN { SWITCH(player, 1); }
        TURN { MOVE(player, MOVE_SCRATCH, WITH_RNG(RNG_DAMAGE_MODIFIER, 0)); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, player);
        HP_BAR(opponent, captureDamage: &damage[0]);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, player);
        HP_BAR(opponent, captureDamage: &damage[1]);
    } THEN {
        EXPECT_MUL_EQ(damage[0], Q_4_12(1.3), damage[1]);
    }
}

SINGLE_BATTLE_TEST("F054b: a Choice Scarf in the second slot makes the Pokémon move first")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Speed(100); Item(ITEM_POKE_DOLL); AscItem2(ITEM_CHOICE_SCARF); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(120); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, player);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, opponent);
    }
}

SINGLE_BATTLE_TEST("F054b: a Focus Sash in the second slot holds on at full HP")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { MaxHP(10); HP(10); Item(ITEM_POKE_DOLL); AscItem2(ITEM_FOCUS_SASH); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SCRATCH); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, opponent);
        HP_BAR(player, hp: 1);
        MESSAGE("Wobbuffet hung on using its Focus Sash!");
    }
}

SINGLE_BATTLE_TEST("F054b: a Mega Stone in the second slot lets the Pokémon Mega Evolve")
{
    GIVEN {
        gAscensionMoveListTestOverride = TRUE;
        PLAYER(SPECIES_CHARIZARD) { Item(ITEM_SITRUS_BERRY); AscItem2(ITEM_CHARIZARDITE_X); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_MEGA); }
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_MEGA_EVOLUTION, player);
    } THEN {
        EXPECT_EQ(gBattleMons[0].species, SPECIES_CHARIZARD_MEGA_X);
    }
}

// --- Review fixes (Codex on PR #99/#100) ---------------------------------------------------

SINGLE_BATTLE_TEST("F054b: a second-slot Quick Claw uses its own activation chance")
{
    PASSES_RANDOMLY(2, 10, RNG_QUICK_CLAW);
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Speed(1); Item(ITEM_LEFTOVERS); AscItem2(ITEM_QUICK_CLAW); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(100); }
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH); }
    } SCENE {
        MESSAGE("Wobbuffet used Scratch!");
        MESSAGE("The opposing Wobbuffet used Celebrate!");
    }
}

SINGLE_BATTLE_TEST("F054b: two resist berries halve one hit once and only one is eaten")
{
    s16 damage[2];
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Nature(NATURE_DOCILE); Speed(1); }
        PLAYER(SPECIES_WOBBUFFET) { Speed(1); Item(ITEM_CHILAN_BERRY); AscItem2(ITEM_CHILAN_BERRY); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); Speed(100); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_SCRATCH, WITH_RNG(RNG_DAMAGE_MODIFIER, 0)); }
        TURN { SWITCH(player, 1); MOVE(opponent, MOVE_SCRATCH, WITH_RNG(RNG_DAMAGE_MODIFIER, 0)); }
        TURN { MOVE(player, MOVE_SCRATCH); }
    } SCENE {
        HP_BAR(player, captureDamage: &damage[0]);
        HP_BAR(player, captureDamage: &damage[1]);
    } THEN {
        EXPECT_MUL_EQ(damage[0], Q_4_12(0.5), damage[1]);
        // One berry eaten; the other moved up to the first slot after battle.
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][1], MON_DATA_HELD_ITEM), ITEM_CHILAN_BERRY);
        EXPECT_EQ(AscGear_GetItem(&gParties[B_TRAINER_PLAYER][1], 1), ITEM_NONE);
    }
}
