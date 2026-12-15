#include "global.h"
#include "test/test.h"
#include "ascension_gear.h"
#include "event_data.h"
#include "item.h"
#include "money.h"
#include "pokemon.h"
#include "daycare.h"
#include "script_pokemon_util.h"
#include "pokemon_storage_system.h"
#include "constants/items.h"
#include "constants/species.h"

// Pokémon Ascension F054a (D101): gear items, who can wear what, the party gear table and the
// rules that return gear to the Bag.

static void Setup(void)
{
    ZeroPlayerPartyMons();
    memset(gSaveBlock1Ptr->ascGear, 0, sizeof(gSaveBlock1Ptr->ascGear));
    ClearBag();
    CreateMon(&gParties[B_TRAINER_PLAYER][0], SPECIES_ZIGZAGOON, 10, 0x11111111, OTID_STRUCT_PRESET(0));
    CreateMon(&gParties[B_TRAINER_PLAYER][1], SPECIES_WINGULL, 10, 0x22222222, OTID_STRUCT_PRESET(0));
    CalculatePlayerPartyCount();
}

TEST("F054: gear items map to gear and slot counts")
{
    EXPECT_EQ(AscGear_FromItem(ITEM_GEAR_STRAP), ASC_GEAR_STRAP);
    EXPECT_EQ(AscGear_FromItem(ITEM_CROWN), ASC_GEAR_CROWN);
    EXPECT_EQ(AscGear_FromItem(ITEM_LEFTOVERS), ASC_GEAR_NONE);
    EXPECT(AscGear_IsGearItem(ITEM_SADDLE));
    EXPECT(!AscGear_IsGearItem(ITEM_NONE));
    EXPECT_EQ(AscGear_Slots(ASC_GEAR_STRAP), 1);
    EXPECT_EQ(AscGear_Slots(ASC_GEAR_FIN_BAND), 2);
    EXPECT_EQ(AscGear_Slots(ASC_GEAR_NONE), 0);
}

TEST("F054: every species can wear a Gear Strap; themed gear follows egg groups")
{
    EXPECT(AscGear_CanWear(SPECIES_MAGIKARP, ASC_GEAR_STRAP));
    EXPECT(AscGear_CanWear(SPECIES_ZIGZAGOON, ASC_GEAR_SADDLE));     // Field
    EXPECT(!AscGear_CanWear(SPECIES_ZIGZAGOON, ASC_GEAR_FIN_BAND));
    EXPECT(AscGear_CanWear(SPECIES_WINGULL, ASC_GEAR_FIN_BAND));     // Water 1 / Flying
    EXPECT(AscGear_CanWear(SPECIES_WINGULL, ASC_GEAR_HARNESS));
    EXPECT(AscGear_CanWear(SPECIES_MACHOP, ASC_GEAR_BELT));          // Human-Like
    EXPECT(!AscGear_CanWear(SPECIES_EGG, ASC_GEAR_STRAP));
}

TEST("F054: babies use their first evolution's egg groups")
{
    EXPECT(AscGear_CanWear(SPECIES_PICHU, ASC_GEAR_SADDLE));         // Pikachu: Field / Fairy
    EXPECT(AscGear_CanWear(SPECIES_PICHU, ASC_GEAR_GARLAND));
    EXPECT(!AscGear_CanWear(SPECIES_PICHU, ASC_GEAR_FIN_BAND));
}

TEST("F054: the Crown is for legendaries only, and they wear no themed gear")
{
    enum AscGear themed[ASC_GEAR_MAX_SLOTS];
    EXPECT(AscGear_CanWear(SPECIES_RAYQUAZA, ASC_GEAR_CROWN));
    EXPECT(AscGear_CanWear(SPECIES_LATIAS, ASC_GEAR_CROWN));
    EXPECT(!AscGear_CanWear(SPECIES_ZIGZAGOON, ASC_GEAR_CROWN));
    EXPECT(!AscGear_CanWear(SPECIES_RAYQUAZA, ASC_GEAR_SCALE_COLLAR));
    EXPECT_EQ(AscGear_ThemedGearFor(SPECIES_RAYQUAZA, themed), 0);
    EXPECT_EQ(AscGear_ThemedGearFor(SPECIES_WINGULL, themed), 2);
}

TEST("F054: gear and the second slot are kept per party Pokémon")
{
    struct Pokemon *a = &gParties[B_TRAINER_PLAYER][0], *b = &gParties[B_TRAINER_PLAYER][1];
    Setup();
    EXPECT_EQ(AscGear_GetGear(a), ASC_GEAR_NONE);
    EXPECT_EQ(AscGear_FreeSlots(a), 0);
    EXPECT(!AscGear_GiveItem(a, ITEM_LEFTOVERS));

    EXPECT(AscGear_SetGear(a, ASC_GEAR_SADDLE));
    EXPECT(AscGear_SetGear(b, ASC_GEAR_STRAP));
    EXPECT_EQ(AscGear_GetGear(a), ASC_GEAR_SADDLE);
    EXPECT_EQ(AscGear_GetGear(b), ASC_GEAR_STRAP);
    EXPECT_EQ(AscGear_FreeSlots(a), 2);

    EXPECT(AscGear_GiveItem(a, ITEM_LEFTOVERS));
    EXPECT(AscGear_GiveItem(a, ITEM_LEFTOVERS));   // duplicates allowed (D101-3)
    EXPECT(!AscGear_GiveItem(a, ITEM_CHARCOAL));
    EXPECT_EQ(AscGear_GetItem(a, 0), ITEM_LEFTOVERS);
    EXPECT_EQ(AscGear_GetItem(a, 1), ITEM_LEFTOVERS);
    EXPECT_EQ(GetMonData(a, MON_DATA_HELD_ITEM), ITEM_LEFTOVERS);
    EXPECT_EQ(AscGear_GetItem(b, 1), ITEM_NONE);

    // The entry follows the Pokémon, not its party slot.
    {
        struct Pokemon tmp = *a;
        *a = *b;
        *b = tmp;
    }
    EXPECT_EQ(AscGear_GetGear(b), ASC_GEAR_SADDLE);
    EXPECT_EQ(AscGear_GetItem(b, 1), ITEM_LEFTOVERS);
    EXPECT_EQ(AscGear_GetGear(a), ASC_GEAR_STRAP);
}

TEST("F054: stripping returns the gear and both items to the Bag")
{
    struct Pokemon *a = &gParties[B_TRAINER_PLAYER][0];
    Setup();
    AscGear_SetGear(a, ASC_GEAR_SADDLE);
    AscGear_GiveItem(a, ITEM_LEFTOVERS);
    AscGear_GiveItem(a, ITEM_CHARCOAL);
    EXPECT(AscGear_StripToBag(a));
    EXPECT_EQ(AscGear_GetGear(a), ASC_GEAR_NONE);
    EXPECT_EQ(GetMonData(a, MON_DATA_HELD_ITEM), ITEM_NONE);
    EXPECT_EQ(AscGear_GetItem(a, 1), ITEM_NONE);
    EXPECT(CheckBagHasItem(ITEM_SADDLE, 1));
    EXPECT(CheckBagHasItem(ITEM_LEFTOVERS, 1));
    EXPECT(CheckBagHasItem(ITEM_CHARCOAL, 1));
    EXPECT(!AscGear_StripToBag(a));
}

TEST("F054: evolving into a species that cannot wear the gear returns it")
{
    struct Pokemon *a = &gParties[B_TRAINER_PLAYER][0];
    u16 species = SPECIES_LINOONE;
    Setup();
    AscGear_SetGear(a, ASC_GEAR_SADDLE);
    SetMonData(a, MON_DATA_SPECIES, &species);
    AscGear_OnSpeciesChanged(a);          // Linoone is still Field: kept
    EXPECT_EQ(AscGear_GetGear(a), ASC_GEAR_SADDLE);
    species = SPECIES_MAGIKARP;
    SetMonData(a, MON_DATA_SPECIES, &species);
    AscGear_OnSpeciesChanged(a);
    EXPECT_EQ(AscGear_GetGear(a), ASC_GEAR_NONE);
    EXPECT(CheckBagHasItem(ITEM_SADDLE, 1));
}

TEST("F054: a Pokémon holding an item comes with a Gear Strap; others with nothing")
{
    struct Pokemon *a = &gParties[B_TRAINER_PLAYER][0], *b = &gParties[B_TRAINER_PLAYER][1];
    u16 item = ITEM_ORAN_BERRY;
    Setup();
    SetMonData(a, MON_DATA_HELD_ITEM, &item);
    AscGear_OnCaughtIntoParty(a);
    AscGear_OnCaughtIntoParty(b);
    EXPECT_EQ(AscGear_GetGear(a), ASC_GEAR_STRAP);
    EXPECT_EQ(AscGear_GetGear(b), ASC_GEAR_NONE);
}

TEST("F054: entries of Pokémon that left the party are pruned, bad entries cleared on load")
{
    struct Pokemon *a = &gParties[B_TRAINER_PLAYER][0];
    Setup();
    AscGear_SetGear(a, ASC_GEAR_SADDLE);
    ZeroMonData(&gParties[B_TRAINER_PLAYER][0]);
    AscGear_Prune();
    EXPECT_EQ(gSaveBlock1Ptr->ascGear[0].gear, ASC_GEAR_NONE);
    EXPECT_EQ(gSaveBlock1Ptr->ascGear[0].personality, 0);

    gSaveBlock1Ptr->ascGear[3].personality = 0x22222222;
    gSaveBlock1Ptr->ascGear[3].gear = ASC_GEAR_SADDLE;
    gSaveBlock1Ptr->ascGear[3].checkByte = 0;   // does not check out
    FlagSet(FLAG_ASCENSION_F054_GEAR);
    AscGear_OnLoad();
    EXPECT_EQ(gSaveBlock1Ptr->ascGear[3].gear, ASC_GEAR_NONE);
    EXPECT_EQ(AscGear_GetGear(&gParties[B_TRAINER_PLAYER][1]), ASC_GEAR_NONE);
}

TEST("F054: the one-time migration straps holding party Pokémon and empties boxed hands")
{
    struct Pokemon *a = &gParties[B_TRAINER_PLAYER][0];
    struct BoxPokemon *boxed = GetBoxedMonPtr(0, 0);
    u16 item = ITEM_ORAN_BERRY, boxItem = ITEM_LEFTOVERS;
    Setup();
    SetMonData(a, MON_DATA_HELD_ITEM, &item);
    CreateBoxMon(boxed, SPECIES_ZIGZAGOON, 5, 0x33333333, OTID_STRUCT_PRESET(0));
    SetBoxMonData(boxed, MON_DATA_HELD_ITEM, &boxItem);
    FlagClear(FLAG_ASCENSION_F054_GEAR);
    AscGear_OnLoad();
    EXPECT(FlagGet(FLAG_ASCENSION_F054_GEAR));
    EXPECT_EQ(AscGear_GetGear(a), ASC_GEAR_STRAP);
    EXPECT_EQ(GetMonData(a, MON_DATA_HELD_ITEM), ITEM_ORAN_BERRY);
    EXPECT_EQ(GetBoxMonData(boxed, MON_DATA_HELD_ITEM), ITEM_NONE);
    EXPECT(CheckBagHasItem(ITEM_LEFTOVERS, 1));
    ZeroBoxMonData(boxed);
}

TEST("F054: a Pokémon leaving the party for the PC or Day Care gives back gear and items")
{
    struct Pokemon *a = &gParties[B_TRAINER_PLAYER][0];
    struct Pokemon copy;
    Setup();
    AscGear_SetGear(a, ASC_GEAR_SADDLE);
    AscGear_GiveItem(a, ITEM_LEFTOVERS);
    AscGear_GiveItem(a, ITEM_CHARCOAL);
    copy = *a;                       // the storage screen carries a copy outside gParties
    ZeroMonData(a);
    gAscGearReturnedPending = FALSE;
    EXPECT(AscGear_StripLeavingMon(&copy.box));
    EXPECT(gAscGearReturnedPending);
    EXPECT_EQ(GetBoxMonData(&copy.box, MON_DATA_HELD_ITEM), ITEM_NONE);
    EXPECT(CheckBagHasItem(ITEM_SADDLE, 1));
    EXPECT(CheckBagHasItem(ITEM_LEFTOVERS, 1));
    EXPECT(CheckBagHasItem(ITEM_CHARCOAL, 1));
    EXPECT(!AscGear_StripLeavingMon(&copy.box));
}

TEST("F054: CopyMonToPC leaves the boxed Pokémon empty-handed")
{
    struct Pokemon mon;
    u16 item = ITEM_ORAN_BERRY;
    Setup();
    CreateMon(&mon, SPECIES_ZIGZAGOON, 5, 0x44444444, OTID_STRUCT_PRESET(0));
    SetMonData(&mon, MON_DATA_HELD_ITEM, &item);
    gPokemonStoragePtr->currentBox = 0;   // earlier tests in the same run can leave the boxes full
    ZeroBoxMonAt(0, 0);
    EXPECT_EQ(CopyMonToPC(&mon), MON_GIVEN_TO_PC);
    EXPECT_EQ(GetBoxMonData(GetBoxedMonPtr(gSpecialVar_MonBoxId, gSpecialVar_MonBoxPos), MON_DATA_HELD_ITEM), ITEM_NONE);
    EXPECT(CheckBagHasItem(ITEM_ORAN_BERRY, 1));
    ZeroBoxMonData(GetBoxedMonPtr(gSpecialVar_MonBoxId, gSpecialVar_MonBoxPos));
}

TEST("F054: the Day Care keeps a Pokémon's item and gear until it comes back")
{
    struct Pokemon *a = &gParties[B_TRAINER_PLAYER][0];
    u16 everstone = ITEM_EVERSTONE;
    Setup();
    memset(&gSaveBlock1Ptr->daycare, 0, sizeof(gSaveBlock1Ptr->daycare));
    AscGear_SetGear(a, ASC_GEAR_SADDLE);
    SetMonData(a, MON_DATA_HELD_ITEM, &everstone);
    AscGear_SetItem(a, 1, ITEM_LEFTOVERS);
    StorePokemonInDaycare(a, &gSaveBlock1Ptr->daycare.mons[0]);
    EXPECT_EQ(GetBoxMonData(&gSaveBlock1Ptr->daycare.mons[0].mon, MON_DATA_HELD_ITEM), ITEM_EVERSTONE);
    AscGear_Prune();
    EXPECT_EQ(gSaveBlock1Ptr->ascGear[0].gear, ASC_GEAR_SADDLE);
    EXPECT_EQ(gSaveBlock1Ptr->ascGear[0].item2, ITEM_LEFTOVERS);
    memset(&gSaveBlock1Ptr->daycare, 0, sizeof(gSaveBlock1Ptr->daycare));
}

// --- F054c: the smithy and Crown gifts ------------------------------------------------------

TEST("F054c: the smithy turns a Gear Strap and money into themed gear")
{
    Setup();
    SetMoney(&gSaveBlock1Ptr->money, 5000);
    EXPECT_EQ(AscGear_SmithyForge(2), ASC_SMITHY_NO_STRAP);   // Fin Band, no strap
    AddBagItem(ITEM_GEAR_STRAP, 1);
    SetMoney(&gSaveBlock1Ptr->money, ASC_SMITHY_PRICE - 1);
    EXPECT_EQ(AscGear_SmithyForge(2), ASC_SMITHY_NO_MONEY);
    EXPECT(CheckBagHasItem(ITEM_GEAR_STRAP, 1));
    SetMoney(&gSaveBlock1Ptr->money, 5000);
    EXPECT_EQ(AscGear_SmithyForge(2), ASC_SMITHY_DONE);
    EXPECT(CheckBagHasItem(ITEM_FIN_BAND, 1));
    EXPECT(!CheckBagHasItem(ITEM_GEAR_STRAP, 1));
    EXPECT_EQ(GetMoney(&gSaveBlock1Ptr->money), 5000 - ASC_SMITHY_PRICE);
    EXPECT_EQ(AscGear_SmithyForge(ASC_SMITHY_CHOICES), ASC_SMITHY_CANCELLED);
}

TEST("F054c: the smithy's choices are the eight themed gear, Saddle to Charm Cord")
{
    Setup();
    SetMoney(&gSaveBlock1Ptr->money, 999999);
    AddBagItem(ITEM_GEAR_STRAP, 8);
    EXPECT_EQ(AscGear_SmithyForge(0), ASC_SMITHY_DONE);
    EXPECT_EQ(AscGear_SmithyForge(7), ASC_SMITHY_DONE);
    EXPECT(CheckBagHasItem(ITEM_SADDLE, 1));
    EXPECT(CheckBagHasItem(ITEM_CHARM_CORD, 1));
    EXPECT(!CheckBagHasItem(ITEM_CROWN, 1));
}

TEST("F054c: a legendary joining the party wears a Crown; one sent to the PC leaves its Crown in the Bag")
{
    struct Pokemon *a = &gParties[B_TRAINER_PLAYER][0];
    Setup();
    CreateMon(a, SPECIES_LATIAS, 40, 0x33333333, OTID_STRUCT_PRESET(0));
    AscGear_OnCaughtIntoParty(a);
    EXPECT_EQ(AscGear_GetGear(a), ASC_GEAR_CROWN);
    AscGear_OnCaughtIntoPC(SPECIES_RAYQUAZA);
    EXPECT(CheckBagHasItem(ITEM_CROWN, 1));
    AscGear_OnCaughtIntoPC(SPECIES_ZIGZAGOON);
    EXPECT(!CheckBagHasItem(ITEM_CROWN, 2));
}

// --- Review fixes (Codex on PR #99) ------------------------------------------------------------

TEST("F054: an empty first slot takes the second slot's item")
{
    struct Pokemon *a = &gParties[B_TRAINER_PLAYER][0];
    Setup();
    AscGear_SetGear(a, ASC_GEAR_SADDLE);
    AscGear_SetItem(a, 1, ITEM_LEFTOVERS);
    AscGear_CompactMon(a);
    EXPECT_EQ(GetMonData(a, MON_DATA_HELD_ITEM), ITEM_LEFTOVERS);
    EXPECT_EQ(AscGear_GetItem(a, 1), ITEM_NONE);
}

TEST("F054: a scripted gift holding an item wears a Gear Strap; a legendary gift wears a Crown")
{
    Setup();
    ZeroPlayerPartyMons();
    CalculatePlayerPartyCount();
    EXPECT_EQ(ScriptGiveMon(SPECIES_CASTFORM, 25, ITEM_MYSTIC_WATER), MON_GIVEN_TO_PARTY);
    EXPECT_EQ(AscGear_GetGear(&gParties[B_TRAINER_PLAYER][0]), ASC_GEAR_STRAP);
    EXPECT_EQ(ScriptGiveMon(SPECIES_JIRACHI, 5, ITEM_NONE), MON_GIVEN_TO_PARTY);
    EXPECT_EQ(AscGear_GetGear(&gParties[B_TRAINER_PLAYER][1]), ASC_GEAR_CROWN);
}
