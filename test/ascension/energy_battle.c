#include "global.h"
#include "test/battle.h"
#include "battle_lab.h"

// Pokémon Ascension F019: a campaign battle with the overhaul on keeps the energy spent.
SINGLE_BATTLE_TEST("Energy: a campaign battle saves the energy your Pokémon spent")
{
    GIVEN {
        gAscensionCombatTestOverride = TRUE;
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_TACKLE); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        MESSAGE("Wobbuffet used Tackle!");
    } THEN {
        EXPECT_GT(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_ASC_FATIGUE), 0);
        EXPECT_LT(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_ASC_FATIGUE), 30);
    }
}

SINGLE_BATTLE_TEST("Energy items (F019): a Max Elixir in a campaign battle restores energy, not PP")
{
    u32 fatigue = 60;   // the battle starts at 40% energy
    GIVEN {
        gAscensionCombatTestOverride = TRUE;
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
        SetMonData(&PLAYER_PARTY[0], MON_DATA_ASC_FATIGUE, &fatigue);
    } WHEN {
        TURN { USE_ITEM(player, ITEM_MAX_ELIXIR, partyIndex: 0); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        MESSAGE("Wobbuffet's energy was restored!");
    } THEN {
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_ASC_FATIGUE), 0);
    }
}

// F036: in an energy battle a Leppa Berry restores a quarter of the holder's energy once it is
// Exhausted (25% or less), in place of PP (which doesn't run down there).
SINGLE_BATTLE_TEST("Energy items (F036): a held Leppa Berry restores energy when its holder is Exhausted")
{
    u32 fatigue = 80;   // the battle starts at 20% energy: Exhausted
    GIVEN {
        gAscensionCombatTestOverride = TRUE;
        PLAYER(SPECIES_WOBBUFFET) { Item(ITEM_LEPPA_BERRY); }
        OPPONENT(SPECIES_WOBBUFFET);
        SetMonData(&PLAYER_PARTY[0], MON_DATA_ASC_FATIGUE, &fatigue);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        MESSAGE("Wobbuffet\nregained energy!");
    } THEN {
        EXPECT_LT(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_ASC_FATIGUE), 80);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_HELD_ITEM), ITEM_NONE);
    }
}

SINGLE_BATTLE_TEST("Energy items (F036): a Leppa Berry waits while its holder has energy to spare")
{
    GIVEN {
        gAscensionCombatTestOverride = TRUE;
        PLAYER(SPECIES_WOBBUFFET) { Item(ITEM_LEPPA_BERRY); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        NOT MESSAGE("Wobbuffet\nregained energy!");
    } THEN {
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_HELD_ITEM), ITEM_LEPPA_BERRY);
    }
}

// F036 (D048): an effect on a Pokémon (here Taunt) counts that Pokémon's own actions, so a slow
// Pokémon stays taunted for its next actions even while a fast foe acts many times.
SINGLE_BATTLE_TEST("Effect timing (F036): Taunt on a slow Pokemon lasts through its own next action")
{
    GIVEN {
        gAscensionCombatTestOverride = TRUE;
        PLAYER(SPECIES_WOBBUFFET) { Speed(10); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(200); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_TAUNT); MOVE(player, MOVE_CELEBRATE); }
        TURN { MOVE(opponent, MOVE_CELEBRATE); }
        TURN { MOVE(opponent, MOVE_CELEBRATE); }
        TURN { MOVE(opponent, MOVE_CELEBRATE); }
        TURN { MOVE(opponent, MOVE_CELEBRATE); }
        TURN { MOVE(opponent, MOVE_CELEBRATE); }
        TURN { MOVE(opponent, MOVE_CELEBRATE); }
        TURN { MOVE(opponent, MOVE_CELEBRATE); }
        TURN { MOVE(opponent, MOVE_CELEBRATE); }   // 9 fast actions: 4+ clock beats, past Taunt's length
        TURN { MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        MESSAGE("The opposing Wobbuffet used Taunt!");
        NOT MESSAGE("Wobbuffet's Taunt wore off!");   // the slow Wobbuffet hasn't acted again yet
    }
}

// F034d (D052): on the timeline Protect lasts until its user's next action. A fast Pokémon that
// protects alone in its round still blocks the slow foe's next attack.
SINGLE_BATTLE_TEST("Protect (F034d): a Protect used alone in its round blocks the foe's next attack")
{
    GIVEN {
        gAscensionCombatTestOverride = TRUE;
        PLAYER(SPECIES_WOBBUFFET) { Speed(150); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(100); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_CELEBRATE); }   // opening round: both
        TURN { MOVE(player, MOVE_PROTECT); MOVE(opponent, MOVE_EXPLOSION); }     // round 2: player alone
        TURN { }                                                                 // round 3: foe alone
    } SCENE {
        MESSAGE("Wobbuffet used Protect!");
        MESSAGE("The opposing Wobbuffet used Explosion!");
        MESSAGE("Wobbuffet protected itself!");
        NOT HP_BAR(player);
    }
}

// F034c (owner playtest): a Water move soaks a Pokémon, but never a Water type. (Two tests, not
// PARAMETRIZE: the runner checks for live tasks between parameters, before the Lab's teardown.)
SINGLE_BATTLE_TEST("Elements (F034c): a Water move makes a non-Water Pokémon Wet")
{
    GIVEN {
        gAscensionCombatTestOverride = TRUE;
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_WATER_GUN); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_WATER_GUN, player);
    } THEN {
        EXPECT(BattleLab_IsWet(B_POSITION_OPPONENT_LEFT));
    }
}

SINGLE_BATTLE_TEST("Elements (F034c): Water moves don't make a Water-type Wet")
{
    GIVEN {
        gAscensionCombatTestOverride = TRUE;
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_SQUIRTLE);
    } WHEN {
        TURN { MOVE(player, MOVE_WATER_GUN); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_WATER_GUN, player);
    } THEN {
        EXPECT(!BattleLab_IsWet(B_POSITION_OPPONENT_LEFT));
    }
}
