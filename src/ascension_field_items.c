#include "global.h"
#include "ascension_field_items.h"
#include "event_data.h"
#include "item.h"
#include "overworld.h"
#include "party_menu.h"
#include "pokemon.h"
#include "constants/flags.h"

// Pokémon Ascension F052 (D100): HM field actions as reusable key items, named after Pokémon
// Infinite Fusion's. The badge gates in gFieldMoveInfo are unchanged; no party Pokémon is needed.

struct AscFieldItem
{
    u8 fieldMove;
    u16 item;
    u16 receivedFlag;
};

static const struct AscFieldItem sFieldItems[] =
{
    { FIELD_MOVE_CUT,        ITEM_SHEARS,      FLAG_RECEIVED_HM_CUT },
    { FIELD_MOVE_FLASH,      ITEM_LANTERN,     FLAG_RECEIVED_HM_FLASH },
    { FIELD_MOVE_ROCK_SMASH, ITEM_PICKAXE,     FLAG_RECEIVED_HM_ROCK_SMASH },
    { FIELD_MOVE_STRENGTH,   ITEM_HAND_TRUCK,  FLAG_RECEIVED_HM_STRENGTH },
    { FIELD_MOVE_SURF,       ITEM_SURFBOARD,   FLAG_RECEIVED_HM_SURF },
    { FIELD_MOVE_FLY,        ITEM_TELEPORTER,  FLAG_RECEIVED_HM_FLY },
    { FIELD_MOVE_DIVE,       ITEM_SCUBA_GEAR,  FLAG_RECEIVED_HM_DIVE },
    { FIELD_MOVE_WATERFALL,  ITEM_JETPACK,     FLAG_RECEIVED_HM_WATERFALL },
};

EWRAM_DATA bool8 gAscFlyMapFromItem = FALSE;

enum Item Ascension_FieldItemForMove(enum FieldMove fieldMove)
{
    u32 i;
    for (i = 0; i < ARRAY_COUNT(sFieldItems); i++)
    {
        if (sFieldItems[i].fieldMove == fieldMove)
            return sFieldItems[i].item;
    }
    return ITEM_NONE;
}

bool32 Ascension_HasFieldItem(enum FieldMove fieldMove)
{
    enum Item item = Ascension_FieldItemForMove(fieldMove);
    return item != ITEM_NONE && CheckBagHasItem(item, 1);
}

u32 Ascension_FieldItemUser(void)
{
    u32 i;
    for (i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][i];
        if (GetMonData(mon, MON_DATA_SPECIES) == SPECIES_NONE)
            break;
        if (!GetMonData(mon, MON_DATA_IS_EGG))
            return i;
    }
    return 0;
}

void Ascension_PrepareFieldItemUse(void)
{
    gPartyMenu.slotId = Ascension_FieldItemUser();
    gSkipShowMonAnim = TRUE;
}

// Pocket sizes before F052: Key Items 30, Poké Balls 16, TMs & HMs 64. The three pockets are
// contiguous in struct Bag and their total (110 slots) is unchanged, so an old save's slots are
// re-cut in place: key items keep theirs (8 new empty slots), Poké Balls move up 8, and the TM
// pocket keeps its TMs in order. HM discs are dropped: their key items come from the flags.
#define OLD_KEYITEMS 30
#define OLD_TMHM     64
STATIC_ASSERT(OLD_KEYITEMS + BAG_POKEBALLS_COUNT + OLD_TMHM
              == BAG_KEYITEMS_COUNT + BAG_POKEBALLS_COUNT + BAG_TMHM_COUNT, AscF052BagSameTotal);

static void ResliceOldBag(void)
{
    struct ItemSlot old[OLD_KEYITEMS + BAG_POKEBALLS_COUNT + OLD_TMHM];
    struct Bag *bag = &gSaveBlock1Ptr->bag;
    struct ItemSlot empty = { ITEM_NONE, (u16)(0 ^ gSaveBlock2Ptr->encryptionKey) };
    u32 i, n;

    for (i = 0; i < OLD_KEYITEMS; i++)
        old[i] = bag->keyItems[i];
    for (i = OLD_KEYITEMS; i < BAG_KEYITEMS_COUNT; i++)
        old[i] = bag->keyItems[i];
    for (i = 0; i < BAG_POKEBALLS_COUNT; i++)
        old[BAG_KEYITEMS_COUNT + i] = bag->pokeBalls[i];
    for (i = 0; i < BAG_TMHM_COUNT; i++)
        old[BAG_KEYITEMS_COUNT + BAG_POKEBALLS_COUNT + i] = bag->TMsHMs[i];

    for (i = OLD_KEYITEMS; i < BAG_KEYITEMS_COUNT; i++)
        bag->keyItems[i] = empty;
    for (i = 0; i < BAG_POKEBALLS_COUNT; i++)
        bag->pokeBalls[i] = old[OLD_KEYITEMS + i];
    n = 0;
    for (i = 0; i < OLD_TMHM; i++)
    {
        struct ItemSlot slot = old[OLD_KEYITEMS + BAG_POKEBALLS_COUNT + i];
        if (slot.itemId == ITEM_NONE || GetItemPocket(slot.itemId) != POCKET_TM_HM || (slot.itemId >= ITEM_HM01 && slot.itemId <= ITEM_HM08))
            continue;
        if (n < BAG_TMHM_COUNT)
            bag->TMsHMs[n++] = slot;
    }
    while (n < BAG_TMHM_COUNT)
        bag->TMsHMs[n++] = empty;
}

void Ascension_FieldItemsOnLoad(void)
{
    u32 i;
    if (!FlagGet(FLAG_ASCENSION_F052_BAG))
    {
        ResliceOldBag();
        FlagSet(FLAG_ASCENSION_F052_BAG);
    }
    for (i = 0; i < ARRAY_COUNT(sFieldItems); i++)
    {
        if (FlagGet(sFieldItems[i].receivedFlag) && !CheckBagHasItem(sFieldItems[i].item, 1))
            AddBagItem(sFieldItems[i].item, 1);
    }
}

void Ascension_FieldItemsNewGame(void)
{
    FlagSet(FLAG_ASCENSION_F052_BAG);
}
