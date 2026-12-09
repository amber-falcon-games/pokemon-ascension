#include "global.h"
#include "test/test.h"
#include "ascension_moves.h"
#include "party_menu.h"
#include "pokemon.h"
#include "constants/moves.h"
#include "constants/species.h"

// Pokémon Ascension D080: an HM a Pokémon knows anywhere (its 8-move list, or learned once) can be
// used in the field; it is not limited to the 4 saved move slots.

TEST("HM (D080): an HM in battle-list slots 5-8 counts for the field")
{
    struct Pokemon mon;
    u16 list[MAX_BATTLE_MOVES];
    u32 i, n;
    gAscensionMoveListTestOverride = TRUE;
    CreateMon(&mon, SPECIES_PIKACHU, 14, 0, OTID_STRUCT_PRESET(0));   // below Cut's chain neighbours (Lv 15)
    EXPECT(!Ascension_MonKnowsFieldMove(&mon, MOVE_CUT));
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_CUT, 0), TALENT_TEACH_JOINED);
    Ascension_RefreshMoveCache(&mon);
    n = Ascension_BuildTalentList(&mon, list, NULL);
    for (i = 0; i < MAX_MON_MOVES; i++)
        EXPECT_NE(list[i], MOVE_CUT);   // not in the 4 cached slots...
    EXPECT(!MonKnowsMove(&mon, MOVE_CUT));
    EXPECT(Ascension_MonKnowsFieldMove(&mon, MOVE_CUT));   // ...but usable all the same
    EXPECT_GT(n, MAX_MON_MOVES);
    gAscensionMoveListTestOverride = FALSE;
}

TEST("HM (D080): an HM stays usable after its chain grows past it")
{
    struct Pokemon mon;
    u32 level = 100;
    gAscensionMoveListTestOverride = TRUE;
    CreateMon(&mon, SPECIES_PIKACHU, 14, 0, OTID_STRUCT_PRESET(0));
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_CUT, 0), TALENT_TEACH_JOINED);
    Ascension_RefreshMoveCache(&mon);    // Cut is in the list: its bit is set
    SetMonData(&mon, MON_DATA_LEVEL, &level);
    Ascension_RefreshMoveCache(&mon);
    EXPECT(!MonKnowsMove(&mon, MOVE_CUT));
    EXPECT(Ascension_MonKnowsFieldMove(&mon, MOVE_CUT));
    EXPECT(!Ascension_MonKnowsFieldMove(&mon, MOVE_SURF));
    gAscensionMoveListTestOverride = FALSE;
}

TEST("HM (D080): the learned-HM bits are per move and saved in the box data")
{
    struct Pokemon mon;
    u32 bits;
    gAscensionMoveListTestOverride = TRUE;
    CreateMon(&mon, SPECIES_PIKACHU, 50, 0, OTID_STRUCT_PRESET(0));
    EXPECT_EQ(GetMonData(&mon, MON_DATA_ASC_HM_KNOWN), 0);
    Ascension_MarkHmKnown(&mon, MOVE_DIVE);       // the last HM: the spare header bit
    Ascension_MarkHmKnown(&mon, MOVE_FLY);
    Ascension_MarkHmKnown(&mon, MOVE_TACKLE);     // not an HM: ignored
    bits = GetMonData(&mon, MON_DATA_ASC_HM_KNOWN);
    EXPECT_EQ(bits, (1u << 7) | (1u << 1));
    EXPECT_EQ(GetBoxMonData(&mon.box, MON_DATA_ASC_HM_KNOWN), bits);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_RIBBON_COUNT), 0);   // not shown as ribbons
    EXPECT(Ascension_MonKnowsFieldMove(&mon, MOVE_DIVE));
    EXPECT(!Ascension_MonKnowsFieldMove(&mon, MOVE_WATERFALL));
    gAscensionMoveListTestOverride = FALSE;
}

TEST("HM (D080): with the move library off, only the 4 saved moves count")
{
    struct Pokemon mon;
    u32 bits = 0xFF;
    CreateMon(&mon, SPECIES_PIKACHU, 50, 0, OTID_STRUCT_PRESET(0));
    SetMonData(&mon, MON_DATA_ASC_HM_KNOWN, &bits);
    EXPECT(!Ascension_UsesTalentTree(&mon));
    EXPECT(!Ascension_MonKnowsFieldMove(&mon, MOVE_CUT));
}
