#include "global.h"
#include "test/test.h"
#include "ascension_debug_give.h"

// F037 (D051-5): Find item matches part of a name, ignoring case.
TEST("Debug give (F037): item search matches part of a name, ignoring case")
{
    EXPECT(Ascension_DebugTextContains(COMPOUND_STRING("Rare Candy"), COMPOUND_STRING("candy")));
    EXPECT(Ascension_DebugTextContains(COMPOUND_STRING("Rare Candy"), COMPOUND_STRING("RARE")));
    EXPECT(Ascension_DebugTextContains(COMPOUND_STRING("Charizardite X"), COMPOUND_STRING("zard")));
    EXPECT(Ascension_DebugTextContains(COMPOUND_STRING("Potion"), COMPOUND_STRING("")));
    EXPECT(!Ascension_DebugTextContains(COMPOUND_STRING("Potion"), COMPOUND_STRING("candy")));
    EXPECT(!Ascension_DebugTextContains(COMPOUND_STRING("Ice"), COMPOUND_STRING("Ice Heal")));
}

#include "ascension_progression.h"
#include "event_data.h"
#include "pokemon.h"
#include "constants/moves.h"
#include "constants/species.h"

#define LIST_CHOICE(value) ((value) | 0x8000)   // as ascension_debug_give.c tags list entries

// F063 (owner request): Find egg gives an Egg of the chosen Pokémon carrying the chosen egg moves.
TEST("Debug give (F063): Find egg gives an Egg with the chosen egg moves")
{
    u32 i;
    bool32 hasCharm = FALSE, hasCurse = FALSE;
    ZeroPlayerPartyMons();
    gSpecialVar_Result = LIST_CHOICE(SPECIES_BULBASAUR);
    Ascension_DebugEggPickSpecies(NULL);
    EXPECT(gSpecialVar_Result == TRUE);
    gSpecialVar_Result = LIST_CHOICE(MOVE_CHARM);
    Ascension_DebugEggPickMove(NULL);
    EXPECT(gSpecialVar_Result == TRUE);
    gSpecialVar_Result = LIST_CHOICE(MOVE_CURSE);
    Ascension_DebugEggPickMove(NULL);
    EXPECT(gSpecialVar_Result == TRUE);
    gSpecialVar_Result = LIST_CHOICE(0x7FFF);   // Done
    Ascension_DebugEggPickMove(NULL);
    EXPECT(gSpecialVar_Result == FALSE);
    Ascension_DebugEggGive(NULL);
    EXPECT(gSpecialVar_Result == TRUE);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_BULBASAUR);
    EXPECT(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_IS_EGG));
    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        u32 move = GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_MOVE1 + i);
        hasCharm |= (move == MOVE_CHARM);
        hasCurse |= (move == MOVE_CURSE);
    }
    EXPECT(hasCharm);
    EXPECT(hasCurse);
}

// F063 (owner question): Role points steps a role to the next talent gate, then back to 0.
TEST("Debug give (F063): Role points steps a role through the gates")
{
    static const u32 sExpected[] = {40, 100, 180, 255, 0};
    u32 i, zero = 0;
    ZeroPlayerPartyMons();
    CreateMon(&gParties[B_TRAINER_PLAYER][0], SPECIES_RIOLU, 20, 0, OTID_STRUCT_PLAYER_ID);
    SetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_ASC_AFFINITY, &zero);
    gSpecialVar_0x8004 = 0;
    for (i = 0; i < ARRAY_COUNT(sExpected); i++)
    {
        gSpecialVar_Result = LIST_CHOICE(ASC_ROLE_DEFENCE);
        Ascension_DebugRoleStep(NULL);
        EXPECT(gSpecialVar_Result == TRUE);
        EXPECT_EQ(Ascension_AffinityOf(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_ASC_AFFINITY), ASC_ROLE_DEFENCE), sExpected[i]);
        EXPECT_EQ(Ascension_AffinityOf(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_ASC_AFFINITY), ASC_ROLE_ASSAULT), 0);
    }
    gSpecialVar_Result = LIST_CHOICE(0x7FFF);   // Done
    Ascension_DebugRoleStep(NULL);
    EXPECT(gSpecialVar_Result == FALSE);
}
