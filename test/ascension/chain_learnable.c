#include "global.h"
#include "test/test.h"
#include "ascension_moves.h"
#include "pokemon.h"
#include "constants/moves.h"
#include "constants/species.h"

// F072 (owner playtest): a Ponyta or Rapidash taught a Normal physical TM joined the global Normal
// physical chain, which grew by level into Thrash and Explosion (48), Double-Edge (49) and Egg Bomb
// (50) whether or not it could learn them. The chain now grows only into moves it can learn.

static bool32 ListHas(struct Pokemon *mon, u16 move)
{
    u16 list[MAX_BATTLE_MOVES];
    u32 i, count = Ascension_BuildTalentList(mon, list, NULL);
    for (i = 0; i < count; i++)
        if (list[i] == move)
            return TRUE;
    return FALSE;
}

TEST("Global chains (F072): a taught chain grows only into moves the Pokemon can learn")
{
    struct Pokemon mon;
    gAscensionMoveListTestOverride = TRUE;

    CreateMon(&mon, SPECIES_PONYTA, 48, 0, OTID_STRUCT_PRESET(0));
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_FACADE, TALENT_SLOT_ASK), TALENT_TEACH_JOINED);
    EXPECT(ListHas(&mon, MOVE_BODY_SLAM));   // Lv 36 on the chain, a Ponyta TM
    EXPECT(!ListHas(&mon, MOVE_THRASH));
    EXPECT(!ListHas(&mon, MOVE_EXPLOSION));

    CreateMon(&mon, SPECIES_RAPIDASH, 50, 0, OTID_STRUCT_PRESET(0));
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_FACADE, TALENT_SLOT_ASK), TALENT_TEACH_JOINED);
    EXPECT(ListHas(&mon, MOVE_DOUBLE_EDGE));   // Lv 49, a Rapidash TM
    EXPECT(!ListHas(&mon, MOVE_EGG_BOMB));
    EXPECT(!ListHas(&mon, MOVE_EXPLOSION));

    gAscensionMoveListTestOverride = FALSE;
}
