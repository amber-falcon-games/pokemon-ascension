#include "global.h"
#include "test/test.h"
#include "ascension_field_items.h"
#include "ascension_moves.h"
#include "event_data.h"
#include "field_player_avatar.h"
#include "item.h"
#include "overworld.h"
#include "party_menu.h"
#include "pokemon.h"
#include "constants/field_move.h"
#include "constants/flags.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/species.h"

// Pokémon Ascension F052 (D100): HM field actions are reusable key items. No party Pokémon needs
// to know the move; the badge gates are unchanged. Replaces D080's per-Pokémon "HM known" bits.

static void PartyOfOne(enum Species species)
{
    ZeroPlayerPartyMons();
    CreateMon(&gParties[B_TRAINER_PLAYER][0], species, 20, 0, OTID_STRUCT_PRESET(0));
    CalculatePlayerPartyCount();
}

TEST("HM key items (F052): each HM action has its key item; other field moves have none")
{
    EXPECT_EQ(Ascension_FieldItemForMove(FIELD_MOVE_CUT), ITEM_SHEARS);
    EXPECT_EQ(Ascension_FieldItemForMove(FIELD_MOVE_FLASH), ITEM_LANTERN);
    EXPECT_EQ(Ascension_FieldItemForMove(FIELD_MOVE_ROCK_SMASH), ITEM_PICKAXE);
    EXPECT_EQ(Ascension_FieldItemForMove(FIELD_MOVE_STRENGTH), ITEM_HAND_TRUCK);
    EXPECT_EQ(Ascension_FieldItemForMove(FIELD_MOVE_SURF), ITEM_SURFBOARD);
    EXPECT_EQ(Ascension_FieldItemForMove(FIELD_MOVE_FLY), ITEM_TELEPORTER);
    EXPECT_EQ(Ascension_FieldItemForMove(FIELD_MOVE_DIVE), ITEM_SCUBA_GEAR);
    EXPECT_EQ(Ascension_FieldItemForMove(FIELD_MOVE_WATERFALL), ITEM_JETPACK);
    EXPECT_EQ(Ascension_FieldItemForMove(FIELD_MOVE_TELEPORT), ITEM_NONE);
    EXPECT_EQ(Ascension_FieldItemForMove(FIELD_MOVE_DIG), ITEM_NONE);
    EXPECT_EQ(Ascension_FieldItemForMove(FIELD_MOVE_SWEET_SCENT), ITEM_NONE);
    EXPECT_EQ(GetItemPocket(ITEM_SHEARS), POCKET_KEY_ITEMS);
    EXPECT_EQ(GetItemImportance(ITEM_JETPACK), 1);
    EXPECT_EQ(GetItemSecondaryId(ITEM_TELEPORTER), FIELD_MOVE_FLY);
}

TEST("HM key items (F052): Surf needs the Surfboard, not a Pokémon that knows Surf")
{
    ClearBag();
    PartyOfOne(SPECIES_MAGIKARP);
    EXPECT(!PartyHasMonWithSurf());
    AddBagItem(ITEM_SURFBOARD, 1);
    EXPECT(PartyHasMonWithSurf());   // a lone Magikarp, Splash only
    ClearBag();
}

TEST("HM key items (F052): the item user is the first Pokémon that is not an egg")
{
    u32 isEgg = TRUE;
    ZeroPlayerPartyMons();
    CreateMon(&gParties[B_TRAINER_PLAYER][0], SPECIES_PICHU, 1, 0, OTID_STRUCT_PRESET(0));
    SetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_IS_EGG, &isEgg);
    CreateMon(&gParties[B_TRAINER_PLAYER][1], SPECIES_MAGIKARP, 20, 0, OTID_STRUCT_PRESET(0));
    CalculatePlayerPartyCount();
    EXPECT_EQ(Ascension_FieldItemUser(), 1);
    Ascension_PrepareFieldItemUse();
    EXPECT_EQ(gPartyMenu.slotId, 1);
    EXPECT(gSkipShowMonAnim);
    gSkipShowMonAnim = FALSE;
}

TEST("HM key items (F052): a loaded save gets the key item of every HM it received, once")
{
    ClearBag();
    FlagSet(FLAG_ASCENSION_F052_BAG);
    FlagSet(FLAG_RECEIVED_HM_CUT);
    FlagSet(FLAG_RECEIVED_HM_SURF);
    FlagClear(FLAG_RECEIVED_HM_FLY);
    Ascension_FieldItemsOnLoad();
    Ascension_FieldItemsOnLoad();
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_SHEARS), 1);
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_SURFBOARD), 1);
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_TELEPORTER), 0);
    FlagClear(FLAG_RECEIVED_HM_CUT);
    FlagClear(FLAG_RECEIVED_HM_SURF);
    ClearBag();
}

TEST("HM key items (F052): an old save's bag is re-cut to the new pocket sizes, HM discs dropped")
{
    // Pre-F052 layout over the same 110 slots: Key Items 30, Poké Balls 16, TMs & HMs 64.
    struct ItemSlot *flat = gSaveBlock1Ptr->bag.keyItems;
    u16 key = gSaveBlock2Ptr->encryptionKey;
    u32 i;
    ClearBag();
    flat[0] = (struct ItemSlot) { ITEM_MACH_BIKE, 1 ^ key };
    flat[29] = (struct ItemSlot) { ITEM_WAILMER_PAIL, 1 ^ key };            // last old key slot
    flat[30] = (struct ItemSlot) { ITEM_POKE_BALL, 12 ^ key };              // old Poké Balls[0]
    flat[45] = (struct ItemSlot) { ITEM_ULTRA_BALL, 3 ^ key };              // old Poké Balls[15]
    flat[46] = (struct ItemSlot) { ITEM_TM_FOCUS_PUNCH, 1 ^ key };          // old TMs[0]
    flat[47] = (struct ItemSlot) { ITEM_HM_CUT, 1 ^ key };                  // an HM disc: dropped
    flat[109] = (struct ItemSlot) { ITEM_TM_OVERHEAT, 2 ^ key };            // old TMs[63]
    FlagClear(FLAG_ASCENSION_F052_BAG);
    FlagSet(FLAG_RECEIVED_HM_CUT);
    Ascension_FieldItemsOnLoad();
    EXPECT(FlagGet(FLAG_ASCENSION_F052_BAG));
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_MACH_BIKE), 1);
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_WAILMER_PAIL), 1);
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_POKE_BALL), 12);
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_ULTRA_BALL), 3);
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_TM_FOCUS_PUNCH), 1);
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_TM_OVERHEAT), 2);
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_HM_CUT), 0);
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_SHEARS), 1);             // from the flag
    EXPECT_EQ(gSaveBlock1Ptr->bag.pokeBalls[0].itemId, ITEM_POKE_BALL);
    EXPECT_EQ(gSaveBlock1Ptr->bag.TMsHMs[0].itemId, ITEM_TM_FOCUS_PUNCH);
    EXPECT_EQ(gSaveBlock1Ptr->bag.TMsHMs[1].itemId, ITEM_TM_OVERHEAT);  // compacted
    for (i = 2; i < BAG_TMHM_COUNT; i++)
        EXPECT_EQ(gSaveBlock1Ptr->bag.TMsHMs[i].itemId, ITEM_NONE);
    // Running it again changes nothing.
    Ascension_FieldItemsOnLoad();
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_POKE_BALL), 12);
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_SHEARS), 1);
    FlagClear(FLAG_RECEIVED_HM_CUT);
    ClearBag();
}

TEST("HM key items (F052): a new game starts with the new bag layout")
{
    FlagClear(FLAG_ASCENSION_F052_BAG);
    Ascension_FieldItemsNewGame();
    EXPECT(FlagGet(FLAG_ASCENSION_F052_BAG));
}

TEST("HM key items (F052): any field move in a Pokémon's list counts for its own field use")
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
    EXPECT(Ascension_MonKnowsFieldMove(&mon, MOVE_CUT));   // ...but in the list
    EXPECT_GT(n, MAX_MON_MOVES);
    gAscensionMoveListTestOverride = FALSE;
}

TEST("HM key items (F052): learning an HM move no longer writes D080's per-Pokémon bits")
{
    struct Pokemon mon;
    gAscensionMoveListTestOverride = TRUE;
    CreateMon(&mon, SPECIES_PIKACHU, 14, 0, OTID_STRUCT_PRESET(0));
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_CUT, 0), TALENT_TEACH_JOINED);
    Ascension_RefreshMoveCache(&mon);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_ASC_HM_KNOWN), 0);
    gAscensionMoveListTestOverride = FALSE;
}

TEST("HM key items (F052): HM moves can be forgotten like any move")
{
    EXPECT(!CannotForgetMove(MOVE_CUT));
    EXPECT(!CannotForgetMove(MOVE_SURF));
}
