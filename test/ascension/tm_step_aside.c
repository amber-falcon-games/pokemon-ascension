#include "global.h"
#include "test/test.h"
#include "ascension_moves.h"
#include "item.h"
#include "pokemon.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/species.h"
#include "wide_tree.h"

// Pokémon Ascension F046 (D095): a TM move that took a free place in the battle list steps aside when
// an evolution's new branches fill those places. A used-up TM goes back to the Bag, and the
// evolution says so. A TM move the player put over a branch keeps covering it.
// F049 (D096-1): with 32 places no game tree fills the list yet, so the evolved species gets a wide
// test tree (its real branches padded to 32, wide_tree.h); Gorochu's real 8th branch is still there.

// F048: Gorochu's 8th branch is the Fire Punch line (Fire Punch, Fire Fang 12, Flame Charge 24): at
// Lv 30 it shows Flame Charge. Raichu's slot 1 is the Nasty Plot line (Agility from Lv 1 on Raichu).
#define GOROCHU_8TH_AT_30 MOVE_FLAME_CHARGE

static bool32 ListHas(struct Pokemon *mon, u16 move)
{
    u16 list[MAX_BATTLE_MOVES];
    u32 i, count = Ascension_BuildTalentList(mon, list, NULL);
    for (i = 0; i < count; i++)
        if (list[i] == move)
            return TRUE;
    return FALSE;
}

static void Evolve(struct Pokemon *mon, u32 from, u32 to)
{
    SetMonData(mon, MON_DATA_SPECIES, &to);
    Ascension_OnEvolve(mon, from);
}

static void Setup(struct Pokemon *mon, u32 species, u32 level)
{
    u8 text[128];
    gAscensionMoveListTestOverride = TRUE;
    gAscensionTalentGatesTestOverride = FALSE;
    StopWideTrees();
    ClearBag();
    CreateMon(mon, species, level, 0, OTID_STRUCT_PRESET(0));
    while (Ascension_NextSetAsideText(mon, text)) {}   // nothing left from an earlier test
}

TEST("TM step aside (F046): Gorochu's 8th branch, the Fire Punch line, takes the place of Raichu's TM move; the TM is back")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    u8 text[128];
    Setup(&mon, SPECIES_RAICHU, 30);
    EXPECT_EQ(Ascension_TalentBranchCount(SPECIES_RAICHU), 7);
    EXPECT_EQ(Ascension_TalentBranchCount(SPECIES_GOROCHU), 8);
    UseWideTree(0, SPECIES_GOROCHU, MAX_BATTLE_MOVES);
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_RAIN_DANCE, TALENT_SLOT_ASK), TALENT_TEACH_JOINED);
    EXPECT(ListHas(&mon, MOVE_RAIN_DANCE));
    Evolve(&mon, SPECIES_RAICHU, SPECIES_GOROCHU);
    EXPECT(ListHas(&mon, GOROCHU_8TH_AT_30));
    EXPECT(ListHas(&mon, MOVE_TAIL_WHIP) || ListHas(&mon, MOVE_PLAY_NICE) || ListHas(&mon, MOVE_GROWL) || ListHas(&mon, MOVE_DOUBLE_TEAM));
    EXPECT(!ListHas(&mon, MOVE_RAIN_DANCE));
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_TM_RAIN_DANCE), 1);
    EXPECT(Ascension_NextSetAsideText(&mon, text));
    EXPECT(!Ascension_NextSetAsideText(&mon, text));   // one message per move
    // The TM can be taught again; with a full list the player picks what it replaces.
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_RAIN_DANCE, TALENT_SLOT_ASK), TALENT_TEACH_NEEDS_SLOT);
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_RAIN_DANCE, 2), TALENT_TEACH_JOINED);
    EXPECT(ListHas(&mon, MOVE_RAIN_DANCE));
    EXPECT(ListHas(&mon, GOROCHU_8TH_AT_30));
    StopWideTrees();
    gAscensionMoveListTestOverride = FALSE;
}

TEST("TM step aside (F046): with 999 of that TM in the Bag, the TM goes to the PC")
{
    struct Pokemon mon;
    u8 text[128];
    Setup(&mon, SPECIES_RAICHU, 30);
    UseWideTree(0, SPECIES_GOROCHU, MAX_BATTLE_MOVES);
    memset(gSaveBlock1Ptr->pcItems, 0, sizeof(gSaveBlock1Ptr->pcItems));
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_RAIN_DANCE, TALENT_SLOT_ASK), TALENT_TEACH_JOINED);
    AddBagItem(ITEM_TM_RAIN_DANCE, MAX_BAG_ITEM_CAPACITY);
    Evolve(&mon, SPECIES_RAICHU, SPECIES_GOROCHU);
    EXPECT(!ListHas(&mon, MOVE_RAIN_DANCE));
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_TM_RAIN_DANCE), MAX_BAG_ITEM_CAPACITY);
    EXPECT(CheckPCHasItem(ITEM_TM_RAIN_DANCE, 1));
    EXPECT(Ascension_NextSetAsideText(&mon, text));
    StopWideTrees();
    gAscensionMoveListTestOverride = FALSE;
}

TEST("TM step aside (F046): an HM move steps aside without a second HM")
{
    struct Pokemon mon;
    Setup(&mon, SPECIES_RAICHU, 30);
    UseWideTree(0, SPECIES_GOROCHU, MAX_BATTLE_MOVES);
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_SURF, TALENT_SLOT_ASK), TALENT_TEACH_JOINED);
    Evolve(&mon, SPECIES_RAICHU, SPECIES_GOROCHU);
    EXPECT(ListHas(&mon, GOROCHU_8TH_AT_30));
    EXPECT(!ListHas(&mon, MOVE_SURF));
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_HM_SURF), 0);
    StopWideTrees();
    gAscensionMoveListTestOverride = FALSE;
}

TEST("TM step aside (F046): a TM move the player put over a branch still covers it after evolving")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    Setup(&mon, SPECIES_RAICHU, 30);
    UseWideTree(0, SPECIES_GOROCHU, MAX_BATTLE_MOVES);
    UseWideTree(1, SPECIES_RAICHU, MAX_BATTLE_MOVES - 1);   // room for one TM move
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_RAIN_DANCE, TALENT_SLOT_ASK), TALENT_TEACH_JOINED);   // free place
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_TOXIC, TALENT_SLOT_ASK), TALENT_TEACH_NEEDS_SLOT);
    EXPECT(ListHas(&mon, MOVE_AGILITY));
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_TOXIC, 1), TALENT_TEACH_JOINED);                     // over the Nasty Plot line
    EXPECT(!ListHas(&mon, MOVE_AGILITY));
    Evolve(&mon, SPECIES_RAICHU, SPECIES_GOROCHU);
    EXPECT(ListHas(&mon, MOVE_TOXIC));
    EXPECT(!ListHas(&mon, MOVE_AGILITY));   // Gorochu's slot 1 stays covered
    EXPECT(ListHas(&mon, GOROCHU_8TH_AT_30));
    EXPECT(!ListHas(&mon, MOVE_RAIN_DANCE));
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_TM_RAIN_DANCE), 1);
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_TM_TOXIC), 0);
    StopWideTrees();
    gAscensionMoveListTestOverride = FALSE;
}

TEST("TM step aside (F046): with room left, an evolution keeps the TM move (Pikachu to Raichu)")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    u8 text[128];
    Setup(&mon, SPECIES_PIKACHU, 30);
    EXPECT_EQ(Ascension_TalentBranchCount(SPECIES_PIKACHU), 7);
    EXPECT_EQ(Ascension_TalentBranchCount(SPECIES_RAICHU), 7);
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_RAIN_DANCE, TALENT_SLOT_ASK), TALENT_TEACH_JOINED);
    Evolve(&mon, SPECIES_PIKACHU, SPECIES_RAICHU);
    EXPECT(ListHas(&mon, MOVE_RAIN_DANCE));
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_TM_RAIN_DANCE), 0);
    EXPECT(!Ascension_NextSetAsideText(&mon, text));
    StopWideTrees();
    gAscensionMoveListTestOverride = FALSE;
}

TEST("TM step aside (F046): with room for one of two TM moves, the earlier-taught one stays (Rufflet to Braviary)")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    u8 text[128];
    Setup(&mon, SPECIES_RUFFLET, 30);   // below 36, so the Toxic chain has not grown past Toxic
    EXPECT_EQ(Ascension_TalentBranchCount(SPECIES_RUFFLET), 7);   // F050: Hone Claws
    EXPECT_EQ(Ascension_TalentBranchCount(SPECIES_BRAVIARY), 8);   // F050: and Superpower
    UseWideTree(0, SPECIES_BRAVIARY, MAX_BATTLE_MOVES - 1);   // one more branch than Rufflet's padded list
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_RAIN_DANCE, TALENT_SLOT_ASK), TALENT_TEACH_JOINED);
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_TOXIC, TALENT_SLOT_ASK), TALENT_TEACH_JOINED);
    EXPECT(ListHas(&mon, MOVE_RAIN_DANCE));
    EXPECT(ListHas(&mon, MOVE_TOXIC));
    Evolve(&mon, SPECIES_RUFFLET, SPECIES_BRAVIARY);
    EXPECT(ListHas(&mon, MOVE_RAIN_DANCE));
    EXPECT(!ListHas(&mon, MOVE_TOXIC));
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_TM_TOXIC), 1);
    EXPECT(Ascension_NextSetAsideText(&mon, text));
    EXPECT(!Ascension_NextSetAsideText(&mon, text));
    StopWideTrees();
    gAscensionMoveListTestOverride = FALSE;
}

TEST("TM step aside (F046): Shedinja's copy hands back no TM and queues no message")
{
    struct Pokemon mon;
    u8 text[128];
    Setup(&mon, SPECIES_RAICHU, 30);
    UseWideTree(0, SPECIES_GOROCHU, MAX_BATTLE_MOVES);
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_RAIN_DANCE, TALENT_SLOT_ASK), TALENT_TEACH_JOINED);
    {
        u32 to = SPECIES_GOROCHU;
        SetMonData(&mon, MON_DATA_SPECIES, &to);
        Ascension_OnEvolveEx(&mon, SPECIES_RAICHU, FALSE);
    }
    EXPECT(!ListHas(&mon, MOVE_RAIN_DANCE));
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_TM_RAIN_DANCE), 0);
    EXPECT(!Ascension_NextSetAsideText(&mon, text));
    StopWideTrees();
    gAscensionMoveListTestOverride = FALSE;
}

TEST("TM step aside (F046): after evolving, no branch of any species is hidden by a TM move in a free place")
{
    // Every species with a tree whose pre-evolution has one too: the pre-evolution takes two TM moves
    // into free places where it has room, evolves, and every branch move the same Pokémon has without
    // the TM moves must still be in the list (F048: compared with a twin, since node rules such as
    // "needs Discharge" decide which move a branch shows).
    u32 species;
    gAscensionMoveListTestOverride = TRUE;
    gAscensionTalentGatesTestOverride = FALSE;
    for (species = 1; species < NUM_SPECIES; species++)
    {
        u32 pre = GetSpeciesPreEvolution(species), i, j, count, twinCount;
        struct Pokemon mon, twin;
        u16 list[MAX_BATTLE_MOVES], twinList[MAX_BATTLE_MOVES];
        if (pre == SPECIES_NONE || Ascension_TalentBranchCount(pre) == 0 || Ascension_TalentBranchCount(species) == 0)
            continue;
        CreateMon(&mon, pre, 50, 0, OTID_STRUCT_PRESET(0));
        twin = mon;
        // A move in the Pokémon's own tree moves its branch ahead instead (not a join): skip those.
        if (Ascension_TeachMove(&mon, MOVE_RAIN_DANCE, TALENT_SLOT_ASK) == TALENT_TEACH_JUMPED
         || Ascension_TeachMove(&mon, MOVE_TOXIC, TALENT_SLOT_ASK) == TALENT_TEACH_JUMPED)
            continue;
        SetMonData(&mon, MON_DATA_SPECIES, &species);
        Ascension_OnEvolveEx(&mon, pre, FALSE);
        SetMonData(&twin, MON_DATA_SPECIES, &species);
        Ascension_OnEvolveEx(&twin, pre, FALSE);
        count = Ascension_BuildTalentList(&mon, list, NULL);
        twinCount = Ascension_BuildTalentList(&twin, twinList, NULL);
        for (j = 0; j < twinCount; j++)
        {
            bool32 found = FALSE;
            for (i = 0; i < count && !found; i++)
                found = (list[i] == twinList[j]);
            if (!found)
                EXPECT_EQ(species, SPECIES_NONE);   // the failure names the species whose branch was hidden
        }
    }
    StopWideTrees();
    gAscensionMoveListTestOverride = FALSE;
}
