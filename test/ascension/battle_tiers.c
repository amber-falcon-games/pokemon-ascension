#include "global.h"
#include "test/test.h"
#include "ascension_progression.h"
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

TEST("Battle tiers (F040): opponent HP rises by tier and difficulty (D063-2)")
{
    EXPECT_EQ(Ascension_TierHpPercent(ASC_TIER_WILD, DIFFICULTY_NORMAL), 100);
    EXPECT_EQ(Ascension_TierHpPercent(ASC_TIER_TRAINER, DIFFICULTY_NORMAL), 150);
    EXPECT_EQ(Ascension_TierHpPercent(ASC_TIER_GYM, DIFFICULTY_NORMAL), 250);
    EXPECT_EQ(Ascension_TierHpPercent(ASC_TIER_BOSS, DIFFICULTY_NORMAL), 350);
    EXPECT_LT(Ascension_TierHpPercent(ASC_TIER_BOSS, DIFFICULTY_EASY), Ascension_TierHpPercent(ASC_TIER_BOSS, DIFFICULTY_NORMAL));
    EXPECT_GT(Ascension_TierHpPercent(ASC_TIER_BOSS, DIFFICULTY_HARD), Ascension_TierHpPercent(ASC_TIER_BOSS, DIFFICULTY_NORMAL));
    EXPECT_EQ(Ascension_TierHpPercent(ASC_TIER_WILD, DIFFICULTY_HARD), 100);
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
    EXPECT_EQ(Ascension_OpponentMaxHp(&gEnemyParty[0], 30), 30);
}
