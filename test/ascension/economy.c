#include "global.h"
#include "test/test.h"
#include "ascension_moves.h"
#include "ascension_progression.h"
#include "battle_lab.h"
#include "pokemon.h"
#include "constants/items.h"

// F071 (D121): with roles gone, vitamins and EV berries have no effect (pending a redesign); they are
// still ours, so the Bag says so rather than using them as in upstream.
TEST("Economy (F071): vitamins and EV berries have no effect")
{
    struct Pokemon mon;
    gAscensionMoveListTestOverride = TRUE;
    CreateMon(&mon, SPECIES_MUDKIP, 20, 0, OTID_STRUCT_PRESET(0));
    EXPECT_EQ(Ascension_UseEconomyItem(&mon, ITEM_PROTEIN), ASC_ITEM_NO_EFFECT);
    EXPECT_EQ(Ascension_UseEconomyItem(&mon, ITEM_CARBOS), ASC_ITEM_NO_EFFECT);
    EXPECT_EQ(Ascension_UseEconomyItem(&mon, ITEM_POMEG_BERRY), ASC_ITEM_NO_EFFECT);
    EXPECT_EQ(Ascension_UseEconomyItem(&mon, ITEM_POTION), ASC_ITEM_NOT_OURS);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_HP_EV), 0);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_ATK_EV), 0);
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
