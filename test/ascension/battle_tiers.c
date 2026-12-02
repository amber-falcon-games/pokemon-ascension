#include "global.h"
#include "test/test.h"
#include "ascension_progression.h"
#include "ascension_hp_layers.h"
#include "constants/battle_ai.h"
#include "constants/trainers.h"

// Pokémon Ascension F040 (D061, D063): battle length tiers.

TEST("Battle tiers (F040): trainers fall into tiers by class (D063-3)")
{
    EXPECT_EQ(Ascension_TrainerClassTier(TRAINER_CLASS_YOUNGSTER), ASC_TIER_TRAINER);
    EXPECT_EQ(Ascension_TrainerClassTier(TRAINER_CLASS_TEAM_MAGMA), ASC_TIER_TRAINER);
    EXPECT_EQ(Ascension_TrainerClassTier(TRAINER_CLASS_LEADER), ASC_TIER_GYM);
    EXPECT_EQ(Ascension_TrainerClassTier(TRAINER_CLASS_MAGMA_ADMIN), ASC_TIER_GYM);
    EXPECT_EQ(Ascension_TrainerClassTier(TRAINER_CLASS_AQUA_ADMIN), ASC_TIER_GYM);
    EXPECT_EQ(Ascension_TrainerClassTier(TRAINER_CLASS_MAGMA_LEADER), ASC_TIER_BOSS);
    EXPECT_EQ(Ascension_TrainerClassTier(TRAINER_CLASS_AQUA_LEADER), ASC_TIER_BOSS);
    EXPECT_EQ(Ascension_TrainerClassTier(TRAINER_CLASS_ELITE_FOUR), ASC_TIER_BOSS);
    EXPECT_EQ(Ascension_TrainerClassTier(TRAINER_CLASS_CHAMPION), ASC_TIER_BOSS);
    EXPECT_EQ(Ascension_TrainerClassTier(TRAINER_CLASS_RIVAL), ASC_TIER_BOSS);
}

TEST("Battle tiers (F040): HP layers rise with the badges for gym leaders and bosses (D072-2)")
{
    EXPECT_EQ(Ascension_TierHpLayers(ASC_TIER_WILD, 8, FALSE), 1);
    EXPECT_EQ(Ascension_TierHpLayers(ASC_TIER_TRAINER, 8, FALSE), 1);
    EXPECT_EQ(Ascension_TierHpLayers(ASC_TIER_GYM, 0, FALSE), 1);   // Roxanne
    EXPECT_EQ(Ascension_TierHpLayers(ASC_TIER_GYM, 1, FALSE), 2);
    EXPECT_EQ(Ascension_TierHpLayers(ASC_TIER_GYM, 3, FALSE), 3);
    EXPECT_EQ(Ascension_TierHpLayers(ASC_TIER_BOSS, 5, FALSE), 4);
    EXPECT_EQ(Ascension_TierHpLayers(ASC_TIER_BOSS, 8, FALSE), 5);   // the Elite Four
    EXPECT_EQ(Ascension_TierHpLayers(ASC_TIER_BOSS, 8, TRUE), 6);    // the Champion
}

TEST("Battle tiers (F040): a layered bar shows the top layer first")
{
    s32 within, per;
    EXPECT_EQ(Ascension_HpLayerOf(300, 300, 3, &within, &per), 3);
    EXPECT_EQ(within, 100);
    EXPECT_EQ(per, 100);
    EXPECT_EQ(Ascension_HpLayerOf(201, 300, 3, &within, &per), 3);
    EXPECT_EQ(within, 1);
    EXPECT_EQ(Ascension_HpLayerOf(200, 300, 3, &within, &per), 2);
    EXPECT_EQ(within, 100);
    EXPECT_EQ(Ascension_HpLayerOf(1, 300, 3, &within, &per), 1);
    EXPECT_EQ(Ascension_HpLayerOf(0, 300, 3, &within, &per), 1);
    EXPECT_EQ(within, 0);
}

TEST("Battle tiers (F040): the AI steps up by tier; Easy one step down, Hard one up (D063-4)")
{
    EXPECT_EQ(Ascension_TierAiFlags(ASC_TIER_WILD, DIFFICULTY_NORMAL), 0);
    EXPECT_EQ(Ascension_TierAiFlags(ASC_TIER_TRAINER, DIFFICULTY_NORMAL), AI_FLAG_BASIC_TRAINER);
    EXPECT(Ascension_TierAiFlags(ASC_TIER_GYM, DIFFICULTY_NORMAL) & AI_FLAG_SMART_SWITCHING);
    EXPECT(Ascension_TierAiFlags(ASC_TIER_BOSS, DIFFICULTY_NORMAL) & AI_FLAG_PREDICT_MOVE);
    EXPECT_EQ(Ascension_TierAiFlags(ASC_TIER_BOSS, DIFFICULTY_EASY), Ascension_TierAiFlags(ASC_TIER_GYM, DIFFICULTY_NORMAL));
    EXPECT_EQ(Ascension_TierAiFlags(ASC_TIER_TRAINER, DIFFICULTY_EASY), 0);
    EXPECT_EQ(Ascension_TierAiFlags(ASC_TIER_TRAINER, DIFFICULTY_HARD), Ascension_TierAiFlags(ASC_TIER_GYM, DIFFICULTY_NORMAL));
    EXPECT_EQ(Ascension_TierAiFlags(ASC_TIER_BOSS, DIFFICULTY_HARD), Ascension_TierAiFlags(ASC_TIER_BOSS, DIFFICULTY_NORMAL));
}

TEST("Battle tiers (F040): outside a campaign trainer battle no Pokémon's HP is scaled")
{
    struct Pokemon mon;
    Ascension_ClearOpponentHpTiers();
    CreateMon(&mon, SPECIES_ZIGZAGOON, 10, 0, OTID_STRUCT_PRESET(0));
    EXPECT_EQ(Ascension_OpponentMaxHp(&mon, 30), 30);
    EXPECT_EQ(Ascension_OpponentMaxHp(&gParties[B_TRAINER_OPPONENT_A][0], 30), 30);
}

TEST("Battle tiers (F040): opponent B's party is the one after the partner's (PR #71)")
{
    // BattleTrainer: player, opponent A, partner, opponent B. Layers must never land on the partner.
    EXPECT_EQ(B_TRAINER_OPPONENT_A, 1);
    EXPECT_EQ(B_TRAINER_PARTNER, 2);
    EXPECT_EQ(B_TRAINER_OPPONENT_B, 3);
    Ascension_ClearOpponentHpTiers();
    EXPECT_EQ(Ascension_OpponentMaxHp(&gParties[B_TRAINER_PARTNER][0], 30), 30);
}
