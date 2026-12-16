#include "global.h"
#include "test/battle.h"
#include "battle_lab.h"
#include "ascension_moves.h"
#include "ascension_progression.h"

// Pokémon Ascension F027 (D039-6): each battle action builds its role's affinity.
// With the move library on, moves come from the talent tree: a Lv 8 Squirtle has Tackle, Tail Whip,
// Water Gun and Withdraw (a guard-list move).
#define ROLE_TEST_PARTIES                                                                                      \
    gAscensionCombatTestOverride = TRUE;                                                                       \
    gAscensionMoveListTestOverride = TRUE;                                                                     \
    PLAYER(SPECIES_SQUIRTLE) { Level(8); }                                                                     \
    OPPONENT(SPECIES_SQUIRTLE) { Level(8); }

static u32 PlayerAffinity(u32 role)
{
    return Ascension_AffinityOf(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_ASC_AFFINITY), role);
}

SINGLE_BATTLE_TEST("Progression (F027): a battle action builds the player's affinity; an opponent's comes from its level")
{
    GIVEN { ROLE_TEST_PARTIES }
    WHEN { TURN { MOVE(player, MOVE_TACKLE); MOVE(opponent, MOVE_TAIL_WHIP); } }
    THEN {
        EXPECT_EQ(PlayerAffinity(ASC_ROLE_ASSAULT), 1);
        EXPECT_EQ(PlayerAffinity(ASC_ROLE_DEFENCE), 0);
        EXPECT_EQ(PlayerAffinity(ASC_ROLE_TACTICS), 0);
        // F027d: an opponent's affinity comes from its level and base stats, not from its actions.
        // F040 (D072-1): on Normal a trainer's Pokémon is 10% higher (Lv 8 -> 9) before its affinity is set.
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_ASC_AFFINITY), Ascension_OpponentAffinity(SPECIES_SQUIRTLE, 8 + Ascension_DifficultyLevelShift(DIFFICULTY_NORMAL, 8)));
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_ASC_MASTERY), 0xFFFFFF);   // opponents: full mastery
    }
}

TEST("Progression (F027): which role each action builds")
{
    EXPECT_EQ(BattleLab_ActionRole(MOVE_TACKLE, LAB_BOOST_NONE, FALSE, FALSE), ASC_ROLE_ASSAULT);
    EXPECT_EQ(BattleLab_ActionRole(MOVE_TACKLE, LAB_BOOST_POWER, FALSE, FALSE), ASC_ROLE_ASSAULT);
    EXPECT_EQ(BattleLab_ActionRole(MOVE_IRON_TAIL, LAB_BOOST_GUARD, FALSE, FALSE), ASC_ROLE_DEFENCE);   // GUARD stance
    EXPECT_EQ(BattleLab_ActionRole(MOVE_PROTECT, LAB_BOOST_NONE, FALSE, FALSE), ASC_ROLE_DEFENCE);      // GUARD list
    EXPECT_EQ(BattleLab_ActionRole(MOVE_PAYBACK, LAB_BOOST_COUNTER, FALSE, FALSE), ASC_ROLE_DEFENCE);   // COUNTER stance
    EXPECT_EQ(BattleLab_ActionRole(MOVE_PAYBACK, LAB_BOOST_NONE, FALSE, TRUE), ASC_ROLE_DEFENCE);       // striking back
    EXPECT_EQ(BattleLab_ActionRole(MOVE_SUCKER_PUNCH, LAB_BOOST_TRAP_ATTACK, FALSE, FALSE), ASC_ROLE_TACTICS);
    EXPECT_EQ(BattleLab_ActionRole(MOVE_SUCKER_PUNCH, LAB_BOOST_NONE, TRUE, FALSE), ASC_ROLE_TACTICS);  // sprung trap
    EXPECT_EQ(BattleLab_ActionRole(MOVE_SPIKES, LAB_BOOST_NONE, FALSE, FALSE), ASC_ROLE_TACTICS);       // TRAP list
    EXPECT_EQ(BattleLab_ActionRole(MOVE_GROWL, LAB_BOOST_NONE, FALSE, FALSE), ASC_ROLE_TACTICS);        // SUPPORT
}

// Squirtle's Water Physical branch starts with Aqua Tail at Lv 24, which needs Assault 40.
// At Assault 39, one attack crosses it: the new move shows after the experience, with no level-up.
WILD_BATTLE_TEST("Progression (F027): a move unlocked by affinity in battle shows without a level-up")
{
    GIVEN {
        u32 affinity = 39;
        gAscensionCombatTestOverride = TRUE;
        gAscensionMoveListTestOverride = TRUE;
        gAscensionTalentGatesTestOverride = TRUE;
        PLAYER(SPECIES_SQUIRTLE) { Level(30); }
        SetMonData(&PLAYER_PARTY[0], MON_DATA_ASC_AFFINITY, &affinity);
        OPPONENT(SPECIES_CATERPIE) { Level(2); HP(1); }
    } WHEN {
        TURN { MOVE(player, MOVE_WATER_GUN); }
    } SCENE {
        MESSAGE("The wild Caterpie fainted!");
        MESSAGE("Squirtle learned Aqua Tail!{WAIT_SE}\p");
    } THEN {
        EXPECT_EQ(Ascension_AffinityOf(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_ASC_AFFINITY), ASC_ROLE_ASSAULT), 40);
    }
}

// Machamp's Steadfast node (Assault, Lv 40) needs Assault 100. At 99, one attack unlocks it, and
// the new ability is announced after the experience.
WILD_BATTLE_TEST("Progression (F027): a new ability node is announced")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    GIVEN {
        u32 affinity = 99;
        gAscensionCombatTestOverride = TRUE;
        gAscensionMoveListTestOverride = TRUE;
        gAscensionTalentGatesTestOverride = TRUE;
        PLAYER(SPECIES_MACHAMP) { Level(45); }
        SetMonData(&PLAYER_PARTY[0], MON_DATA_ASC_AFFINITY, &affinity);
        OPPONENT(SPECIES_CATERPIE) { Level(2); HP(1); }
    } WHEN {
        TURN { MOVE(player, MOVE_STRENGTH); }
    } SCENE {
        MESSAGE("The wild Caterpie fainted!");
        MESSAGE("Machamp's ability\nbecame Steadfast!{WAIT_SE}\p");
    } THEN {
        EXPECT_EQ(GetMonAbility(&gParties[B_TRAINER_PLAYER][0]), ABILITY_STEADFAST);
    }
}

// F032e, F040 (D072-1): a trainer's Pokémon battle 10% higher on Normal, 20% on Hard, as listed on Easy.
SINGLE_BATTLE_TEST("Progression (F032e): the difficulty shifts trainers' levels")
{
    u32 difficulty, level;
    PARAMETRIZE { difficulty = DIFFICULTY_NORMAL; level = 22; }
    PARAMETRIZE { difficulty = DIFFICULTY_HARD; level = 24; }
    PARAMETRIZE { difficulty = DIFFICULTY_EASY; level = 20; }
    GIVEN {
        gAscensionMoveListTestOverride = TRUE;
        Ascension_SetDifficulty(difficulty);
        PLAYER(SPECIES_WOBBUFFET) { Level(20); }
        OPPONENT(SPECIES_WOBBUFFET) { Level(20); }
    } WHEN {
        TURN { }
    } THEN {
        EXPECT_EQ(gBattleMons[1].level, level);
        Ascension_SetDifficulty(DIFFICULTY_NORMAL);
    }
}
