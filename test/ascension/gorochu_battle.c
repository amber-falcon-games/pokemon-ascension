#include "global.h"
#include "test/battle.h"

// Pokémon Ascension F045 (D092): Gorochu in battle (species and evolution tests: gorochu.c).

SINGLE_BATTLE_TEST("Gorochu (F045): Flash Fire absorbs a Fire-type move")
{
    GIVEN {
        PLAYER(SPECIES_GOROCHU) { Ability(ABILITY_FLASH_FIRE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_EMBER); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_FLASH_FIRE);
        MESSAGE("The power of Gorochu's Fire-type moves rose!");
        NOT HP_BAR(player);
    }
}

SINGLE_BATTLE_TEST("Gorochu (F045): a Ground-type move (Mud Shot) is extremely effective (4x)")
{
    GIVEN {
        PLAYER(SPECIES_GOROCHU) { Ability(ABILITY_STATIC); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_MUD_SHOT); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_MUD_SHOT, opponent);
        HP_BAR(player);
        MESSAGE("It's extremely effective!");   // 4x (Fire and Electric both weak)
    }
}

SINGLE_BATTLE_TEST("Gorochu (F045): Reckless boosts Flare Blitz and Volt Tackle")
{
    s16 damage[2];
    u32 move;
    PARAMETRIZE { move = MOVE_FLARE_BLITZ; }
    PARAMETRIZE { move = MOVE_VOLT_TACKLE; }
    GIVEN {
        PLAYER(SPECIES_GOROCHU) { Ability(ABILITY_STATIC); }
        PLAYER(SPECIES_GOROCHU) { Ability(ABILITY_RECKLESS); }
        OPPONENT(SPECIES_WOBBUFFET) { MaxHP(999); HP(999); }
    } WHEN {
        TURN { MOVE(player, move, WITH_RNG(RNG_DAMAGE_MODIFIER, 0), secondaryEffect: FALSE); }
        TURN { SWITCH(player, 1); }
        TURN { MOVE(player, move, WITH_RNG(RNG_DAMAGE_MODIFIER, 0), secondaryEffect: FALSE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, move, player);
        HP_BAR(opponent, captureDamage: &damage[0]);
        ANIMATION(ANIM_TYPE_MOVE, move, player);
        HP_BAR(opponent, captureDamage: &damage[1]);
    } THEN {
        EXPECT_MUL_EQ(damage[0], UQ_4_12(1.2), damage[1]);
    }
}
