// Pokémon Ascension F044 (D089, D090): Spark Kindler and Mega Rapidash in battle.
#include "global.h"
#include "test/battle.h"
#include "ascension_moves.h"
#include "ascension_solarush.h"

#define SPARK_KINDLER() do { u32 sk_ = TRUE; SetMonData(gBattleTestRunnerState->data.currentMon, MON_DATA_ASC_SPARK_KINDLER, &sk_); } while (0)

// --- Spark Kindler in battle ----------------------------------------------------------------

SINGLE_BATTLE_TEST("Spark Kindler (F044): a Fire hit makes the next Electric move do 30% more", s16 damage)
{
    u32 first;
    PARAMETRIZE { first = MOVE_CELEBRATE; }   // a status move primes nothing
    PARAMETRIZE { first = MOVE_EMBER; }
    GIVEN {
        PLAYER(SPECIES_SOLARUSH) { Moves(MOVE_EMBER, MOVE_SPARK, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, first); }
        TURN { MOVE(player, MOVE_SPARK); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SPARK, player);
        HP_BAR(opponent, captureDamage: &results[i].damage);
    } FINALLY {
        EXPECT_MUL_EQ(results[0].damage, Q_4_12(1.3), results[1].damage);
    }
}

SINGLE_BATTLE_TEST("Spark Kindler (F044): an Electric hit makes the next Fire move do 30% more", s16 damage)
{
    u32 first;
    PARAMETRIZE { first = MOVE_CELEBRATE; }
    PARAMETRIZE { first = MOVE_SPARK; }
    GIVEN {
        PLAYER(SPECIES_SOLARUSH) { Moves(MOVE_EMBER, MOVE_SPARK, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, first); }
        TURN { MOVE(player, MOVE_EMBER); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_EMBER, player);
        HP_BAR(opponent, captureDamage: &results[i].damage);
    } FINALLY {
        EXPECT_MUL_EQ(results[0].damage, Q_4_12(1.3), results[1].damage);
    }
}

SINGLE_BATTLE_TEST("Spark Kindler (F044): the boosted move primes the reverse type; other types keep the prime", s16 damage)
{
    u32 a, b;
    PARAMETRIZE { a = MOVE_CELEBRATE; b = MOVE_CELEBRATE; }
    PARAMETRIZE { a = MOVE_EMBER;     b = MOVE_SPARK; }      // Fire, then boosted Electric primes Fire
    PARAMETRIZE { a = MOVE_SPARK;     b = MOVE_TACKLE; }     // Electric, then Normal: Fire stays primed
    GIVEN {
        PLAYER(SPECIES_SOLARUSH) { Moves(MOVE_EMBER, MOVE_SPARK, MOVE_TACKLE, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, a); }
        TURN { MOVE(player, b); }
        TURN { MOVE(player, MOVE_EMBER); }
    } SCENE {
        if (a == MOVE_EMBER)
            ANIMATION(ANIM_TYPE_MOVE, MOVE_EMBER, player);   // turn 1
        ANIMATION(ANIM_TYPE_MOVE, MOVE_EMBER, player);       // turn 3
        HP_BAR(opponent, captureDamage: &results[i].damage);
    } FINALLY {
        EXPECT_MUL_EQ(results[0].damage, Q_4_12(1.3), results[1].damage);
        EXPECT_MUL_EQ(results[0].damage, Q_4_12(1.3), results[2].damage);
    }
}

SINGLE_BATTLE_TEST("Spark Kindler (F044): a miss primes nothing", s16 damage)
{
    bool32 hit;
    PARAMETRIZE { hit = FALSE; }
    PARAMETRIZE { hit = TRUE; }
    GIVEN {
        ASSUME(GetMoveAccuracy(MOVE_FIRE_BLAST) < 100);   // a 100%-accurate move cannot be forced to miss
        PLAYER(SPECIES_SOLARUSH) { Moves(MOVE_FIRE_BLAST, MOVE_SPARK); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_FIRE_BLAST, hit: hit); }
        TURN { MOVE(player, MOVE_SPARK); }
    } SCENE {
        if (!hit)
            MESSAGE("The opposing Wobbuffet avoided the attack!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SPARK, player);
        HP_BAR(opponent, captureDamage: &results[i].damage);
    } FINALLY {
        EXPECT_MUL_EQ(results[0].damage, Q_4_12(1.3), results[1].damage);
    }
}

SINGLE_BATTLE_TEST("Spark Kindler (F044): switching out clears the prime", s16 damage)
{
    bool32 switchOut;
    PARAMETRIZE { switchOut = TRUE; }
    PARAMETRIZE { switchOut = FALSE; }
    GIVEN {
        PLAYER(SPECIES_SOLARUSH) { Moves(MOVE_EMBER, MOVE_SPARK, MOVE_CELEBRATE); }
        PLAYER(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_EMBER); }
        if (switchOut)
        {
            TURN { SWITCH(player, 1); }
            TURN { SWITCH(player, 0); }
        }
        else
        {
            TURN { MOVE(player, MOVE_CELEBRATE); }
            TURN { MOVE(player, MOVE_CELEBRATE); }
        }
        TURN { MOVE(player, MOVE_SPARK); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SPARK, player);
        HP_BAR(opponent, captureDamage: &results[i].damage);
    } FINALLY {
        EXPECT_MUL_EQ(results[0].damage, Q_4_12(1.3), results[1].damage);
    }
}

SINGLE_BATTLE_TEST("Spark Kindler (F044): the move's effective type decides (Weather Ball in sun is Fire)", s16 damage)
{
    u32 first;
    PARAMETRIZE { first = MOVE_CELEBRATE; }
    PARAMETRIZE { first = MOVE_WEATHER_BALL; }
    GIVEN {
        ASSUME(GetMoveType(MOVE_WEATHER_BALL) == TYPE_NORMAL);
        PLAYER(SPECIES_SOLARUSH) { Moves(MOVE_WEATHER_BALL, MOVE_SPARK, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_DROUGHT); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, first); }
        TURN { MOVE(player, MOVE_SPARK); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SPARK, player);
        HP_BAR(opponent, captureDamage: &results[i].damage);
    } FINALLY {
        EXPECT_MUL_EQ(results[0].damage, Q_4_12(1.3), results[1].damage);
    }
}

SINGLE_BATTLE_TEST("Spark Kindler (F044): a multi-hit move is one use; every hit gets the boost", s16 damage)
{
    u32 first;
    PARAMETRIZE { first = MOVE_CELEBRATE; }
    PARAMETRIZE { first = MOVE_EMBER; }
    GIVEN {
        ASSUME(GetMoveEffect(MOVE_ELECTRIFY) == EFFECT_ELECTRIFY);
        ASSUME(GetMoveType(MOVE_DOUBLE_HIT) == TYPE_NORMAL);
        PLAYER(SPECIES_SOLARUSH) { Speed(1); Moves(MOVE_EMBER, MOVE_DOUBLE_HIT, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(100); Moves(MOVE_ELECTRIFY, MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, first); }
        TURN { MOVE(opponent, MOVE_ELECTRIFY); MOVE(player, MOVE_DOUBLE_HIT); }   // Double Hit becomes Electric
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_DOUBLE_HIT, player);
        HP_BAR(opponent);
        HP_BAR(opponent, captureDamage: &results[i].damage);   // the second hit is boosted too
    } THEN {
        // The Electric use landed: Fire is primed now.
        EXPECT_EQ(Ascension_SparkKindlerPrimed(B_POSITION_PLAYER_LEFT), TYPE_FIRE);
    } FINALLY {
        EXPECT_MUL_EQ(results[0].damage, Q_4_12(1.3), results[1].damage);
    }
}

SINGLE_BATTLE_TEST("Spark Kindler (F044): inherited on a Rapidash, it works in battle")
{
    GIVEN {
        PLAYER(SPECIES_RAPIDASH) { SPARK_KINDLER(); Moves(MOVE_EMBER, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_EMBER); }
    } THEN {
        EXPECT_EQ(gBattleMons[B_POSITION_PLAYER_LEFT].ability, ABILITY_SPARK_KINDLER);
        EXPECT_EQ(Ascension_SparkKindlerPrimed(B_POSITION_PLAYER_LEFT), TYPE_ELECTRIC);
    }
}

SINGLE_BATTLE_TEST("Spark Kindler (F044): Skill Swap and Role Play cannot take it")
{
    u32 move;
    PARAMETRIZE { move = MOVE_SKILL_SWAP; }
    PARAMETRIZE { move = MOVE_ROLE_PLAY; }
    GIVEN {
        PLAYER(SPECIES_SOLARUSH) { Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(move); }
    } WHEN {
        TURN { MOVE(opponent, move); MOVE(player, MOVE_CELEBRATE); }
    } SCENE {
        MESSAGE("But it failed!");
    } THEN {
        EXPECT_EQ(gBattleMons[B_POSITION_PLAYER_LEFT].ability, ABILITY_SPARK_KINDLER);
        EXPECT_NE(gBattleMons[B_POSITION_OPPONENT_LEFT].ability, ABILITY_SPARK_KINDLER);
    }
}

// --- Mega Rapidash -------------------------------------------------------------------------

SINGLE_BATTLE_TEST("Mega Rapidash (F044): Mega Evolves in battle as Fire/Flying with Aerilate, attunes, then reverts")
{
    GIVEN {
        gAscensionMoveListTestOverride = TRUE;
        PLAYER(SPECIES_RAPIDASH) { Item(ITEM_RAPIDASHITE); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_MEGA); }
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_MEGA_EVOLUTION, player);
    } THEN {
        EXPECT_EQ(gBattleMons[B_POSITION_PLAYER_LEFT].species, SPECIES_RAPIDASH_MEGA);
        EXPECT_EQ(gBattleMons[B_POSITION_PLAYER_LEFT].types[1], TYPE_FLYING);
        EXPECT_EQ(gBattleMons[B_POSITION_PLAYER_LEFT].ability, ABILITY_AERILATE);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_RAPIDASH);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_ASC_MEGA_ATTUNED), 1);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_HELD_ITEM), ITEM_RAPIDASHITE);
    }
}

// D059-5: an attuned Lv 100 Pokémon stabilises at the end of the battle it Mega Evolved in; below
// Lv 100 it waits for a level-up after that battle.
SINGLE_BATTLE_TEST("Mega Rapidash (F044): Lv 100 stabilises at the end of the battle it Mega Evolved in")
{
    u32 level;
    PARAMETRIZE { level = 100; }
    PARAMETRIZE { level = 99; }
    GIVEN {
        gAscensionMoveListTestOverride = TRUE;
        PLAYER(SPECIES_RAPIDASH) { Level(level); Item(ITEM_RAPIDASHITE); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_MEGA); }
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_MEGA_EVOLUTION, player);
    } THEN {
        bool32 canStop = TRUE;
        struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][0];
        u32 end = GetEvolutionTargetSpecies(mon, EVO_MODE_BATTLE_SPECIAL, 0, NULL, &canStop, CHECK_EVO);
        u32 levelUp = GetEvolutionTargetSpecies(mon, EVO_MODE_NORMAL, ITEM_NONE, NULL, &canStop, CHECK_EVO);
        EXPECT_EQ(GetMonData(mon, MON_DATA_ASC_MEGA_ATTUNED), 1);
        EXPECT_EQ(end, level == 100 ? SPECIES_RAPIDASH_MEGA : SPECIES_NONE);
        EXPECT_EQ(levelUp, SPECIES_NONE);   // not at a level-up in the battle it Mega Evolved in
    }
}


// Codex review on PR #84: a replacement that comes in during the move (Red Card, Volt Switch) has
// not attacked, so it must not be primed by the outgoing Pokémon's hit.
SINGLE_BATTLE_TEST("Spark Kindler (F044): a Red Card replacement is not primed by the outgoing Pokémon's hit")
{
    GIVEN {
        ASSUME(GetItemHoldEffect(ITEM_RED_CARD) == HOLD_EFFECT_RED_CARD);
        PLAYER(SPECIES_SOLARUSH) { Moves(MOVE_EMBER); }
        PLAYER(SPECIES_ZEBSTRIKA) { SPARK_KINDLER(); Moves(MOVE_SPARK); }
        OPPONENT(SPECIES_WOBBUFFET) { Item(ITEM_RED_CARD); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_EMBER); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_EMBER, player);
    } THEN {
        EXPECT_EQ(gBattleMons[B_POSITION_PLAYER_LEFT].species, SPECIES_ZEBSTRIKA);
        EXPECT_EQ(Ascension_SparkKindlerPrimed(B_POSITION_PLAYER_LEFT), TYPE_NONE);
    }
}

SINGLE_BATTLE_TEST("Spark Kindler (F044): Volt Switch does not prime the Pokémon it brings in")
{
    GIVEN {
        PLAYER(SPECIES_SOLARUSH) { Moves(MOVE_VOLT_SWITCH); }
        PLAYER(SPECIES_ZEBSTRIKA) { SPARK_KINDLER(); Moves(MOVE_EMBER); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_VOLT_SWITCH); SEND_OUT(player, 1); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_VOLT_SWITCH, player);
    } THEN {
        EXPECT_EQ(gBattleMons[B_POSITION_PLAYER_LEFT].species, SPECIES_ZEBSTRIKA);
        EXPECT_EQ(Ascension_SparkKindlerPrimed(B_POSITION_PLAYER_LEFT), TYPE_NONE);
    }
}
