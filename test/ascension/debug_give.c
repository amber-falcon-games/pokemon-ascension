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

#include "script_menu.h"
#include "string_util.h"
#include "ascension_solarush.h"
#include "constants/abilities.h"
#include "malloc.h"

static void FreeDynamicList(void)   // the menu frees each entry's name when it closes
{
    u32 i;
    for (i = 0; i < MultichoiceDynamic_StackSize(); i++)
        Free((void *)MultichoiceDynamic_PeekElementAt(i)->name);
    MultichoiceDynamic_DestroyStack();
}

// Owner playtest 2026-12-18: "Pon" was slow and listed Ogerpon four times (its masks). Ponyta and
// Galarian Ponyta are listed, each form label once.
TEST("Debug give: Find egg lists Ponyta for \"Pon\" and each form label once")
{
    u32 i, ponyta = 0, ponytaG = 0, ogerpon = 0;
    Ascension_DebugSetFindText(COMPOUND_STRING("Pon"));
    MultichoiceDynamic_InitStack(8);
    Ascension_DebugEggSpeciesList(NULL);
    EXPECT_EQ(gSpecialVar_Result, MultichoiceDynamic_StackSize());
    for (i = 0; i < MultichoiceDynamic_StackSize(); i++)
    {
        u32 species = MultichoiceDynamic_PeekElementAt(i)->id & 0x7FFF;
        ponyta += (species == SPECIES_PONYTA);
        ponytaG += (species == SPECIES_PONYTA_GALAR);
        ogerpon += (StringCompare(GetSpeciesName(species), GetSpeciesName(SPECIES_OGERPON)) == 0);
    }
    FreeDynamicList();
    EXPECT_EQ(ponyta, 1);
    EXPECT_EQ(ponytaG, 1);
    EXPECT_EQ(ogerpon, 1);
}

// Owner playtest 2026-12-18: a Ponyta Egg can be given Spark Kindler (the Solarush path, F044).
TEST("Debug give: Find egg offers Spark Kindler for Ponyta and the Egg carries it")
{
    u32 i, offered = FALSE;
    ZeroPlayerPartyMons();
    gSpecialVar_Result = LIST_CHOICE(SPECIES_PONYTA);
    Ascension_DebugEggPickSpecies(NULL);
    MultichoiceDynamic_InitStack(8);
    Ascension_DebugEggAbilityList(NULL);
    for (i = 0; i < MultichoiceDynamic_StackSize(); i++)
        offered |= (MultichoiceDynamic_PeekElementAt(i)->id == LIST_CHOICE(NUM_ABILITY_SLOTS));
    FreeDynamicList();
    EXPECT(offered);
    gSpecialVar_Result = LIST_CHOICE(NUM_ABILITY_SLOTS);
    Ascension_DebugEggPickAbility(NULL);
    EXPECT(gSpecialVar_Result == TRUE);
    gSpecialVar_Result = LIST_CHOICE(0x7FFF);   // no egg moves
    Ascension_DebugEggPickMove(NULL);
    Ascension_DebugEggGive(NULL);
    EXPECT(gSpecialVar_Result == TRUE);
    EXPECT(Ascension_MonHasSparkKindler(&gParties[B_TRAINER_PLAYER][0]));
    EXPECT_EQ(GetMonAbility(&gParties[B_TRAINER_PLAYER][0]), ABILITY_SPARK_KINDLER);
}
