#include "global.h"
#include "test/test.h"
#include "ascension_moves.h"
#include "ascension_progression.h"
#include "battle_lab.h"
#include "pokemon.h"
#include "constants/items.h"

// F034b (D050-1): vitamins add 10 to their role's affinity, EV berries take 10 away, and nothing
// changes past the caps or below zero.
TEST("Economy (F034b): vitamins and EV berries move role affinity by 10")
{
    struct Pokemon mon;
    u32 affinity = 20 | (5 << 8) | (0 << 16);
    gAscensionMoveListTestOverride = TRUE;
    CreateMon(&mon, SPECIES_MUDKIP, 20, 0, OTID_STRUCT_PRESET(0));
    SetMonData(&mon, MON_DATA_ASC_AFFINITY, &affinity);
    EXPECT_EQ(Ascension_UseEconomyItem(&mon, ITEM_PROTEIN), ASC_ITEM_USED);
    EXPECT_EQ(Ascension_AffinityOf(GetMonData(&mon, MON_DATA_ASC_AFFINITY), ASC_ROLE_ASSAULT), 30);
    EXPECT_EQ(Ascension_UseEconomyItem(&mon, ITEM_IRON), ASC_ITEM_USED);
    EXPECT_EQ(Ascension_AffinityOf(GetMonData(&mon, MON_DATA_ASC_AFFINITY), ASC_ROLE_DEFENCE), 15);
    EXPECT_EQ(Ascension_UseEconomyItem(&mon, ITEM_CARBOS), ASC_ITEM_USED);
    EXPECT_EQ(Ascension_AffinityOf(GetMonData(&mon, MON_DATA_ASC_AFFINITY), ASC_ROLE_TACTICS), 10);
    EXPECT_EQ(Ascension_UseEconomyItem(&mon, ITEM_POMEG_BERRY), ASC_ITEM_USED);   // Defense 15 -> 5
    EXPECT_EQ(Ascension_AffinityOf(GetMonData(&mon, MON_DATA_ASC_AFFINITY), ASC_ROLE_DEFENCE), 5);
    EXPECT_EQ(Ascension_UseEconomyItem(&mon, ITEM_QUALOT_BERRY), ASC_ITEM_USED);  // 5 -> 0
    EXPECT_EQ(Ascension_UseEconomyItem(&mon, ITEM_GREPA_BERRY), ASC_ITEM_NO_EFFECT);   // already 0
    EXPECT_EQ(Ascension_UseEconomyItem(&mon, ITEM_POTION), ASC_ITEM_NOT_OURS);
    gAscensionMoveListTestOverride = FALSE;
}

// F034b (D050-2): PP Up adds 5% maximum energy, up to three times; PP Max goes straight to three.
TEST("Economy (F034b): PP Up and PP Max raise maximum energy, up to three uses")
{
    struct Pokemon mon;
    u32 move4;
    gAscensionCombatTestOverride = TRUE;
    CreateMon(&mon, SPECIES_MUDKIP, 20, 0, OTID_STRUCT_PRESET(0));
    move4 = GetMonData(&mon, MON_DATA_MOVE4);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_ASC_ENERGY_UPS), 0);
    EXPECT_EQ(Ascension_UseEconomyItem(&mon, ITEM_PP_UP), ASC_ITEM_USED);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_ASC_ENERGY_UPS), 1);
    EXPECT_EQ(Ascension_UseEconomyItem(&mon, ITEM_PP_MAX), ASC_ITEM_USED);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_ASC_ENERGY_UPS), ASC_ENERGY_UPS_MAX);
    EXPECT_EQ(Ascension_UseEconomyItem(&mon, ITEM_PP_UP), ASC_ITEM_NO_EFFECT);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_MOVE4), move4);   // the spare bits beside move 4 leave it alone
    EXPECT_EQ(Ascension_MonMaxEnergy(&mon), GetMonData(&mon, MON_DATA_MAX_HP) * 115 / 100);   // the summary's costs use it (PR #51 review)
    gAscensionCombatTestOverride = FALSE;
}
