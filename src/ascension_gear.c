// Pokémon Ascension F054 (GAME_DESIGN "Battle gear", D099-1, D101): gear worn by party Pokémon.
// See include/ascension_gear.h and docs/features/F054-battle-gear.md.
#include "global.h"
#include "ascension_gear.h"
#include "battle.h"
#include "battle_controllers.h"
#include "event_data.h"
#include "item.h"
#include "money.h"
#include "string_util.h"
#include "pokemon.h"
#include "pokemon_storage_system.h"
#include "test_runner.h"
#include "constants/items.h"
#include "constants/pokemon.h"

#define EGG(g) (1u << (g))

// Names and species lists are the owner-approval proposal in the F054 spec (D101-1).
const struct AscGearInfo gAscGearInfo[ASC_GEAR_COUNT] =
{
    [ASC_GEAR_NONE]         = { .item = ITEM_NONE,         .slots = 0 },
    [ASC_GEAR_STRAP]        = { .item = ITEM_GEAR_STRAP,   .slots = 1 },
    [ASC_GEAR_SADDLE]       = { .item = ITEM_SADDLE,       .slots = 2, .eggGroups = EGG(EGG_GROUP_FIELD) },
    [ASC_GEAR_HARNESS]      = { .item = ITEM_HARNESS,      .slots = 2, .eggGroups = EGG(EGG_GROUP_FLYING) },
    [ASC_GEAR_FIN_BAND]     = { .item = ITEM_FIN_BAND,     .slots = 2, .eggGroups = EGG(EGG_GROUP_WATER_1) | EGG(EGG_GROUP_WATER_2) | EGG(EGG_GROUP_WATER_3) },
    [ASC_GEAR_SHELL_CLASP]  = { .item = ITEM_SHELL_CLASP,  .slots = 2, .eggGroups = EGG(EGG_GROUP_BUG) },
    [ASC_GEAR_BELT]         = { .item = ITEM_BELT,         .slots = 2, .eggGroups = EGG(EGG_GROUP_HUMAN_LIKE) },
    [ASC_GEAR_SCALE_COLLAR] = { .item = ITEM_SCALE_COLLAR, .slots = 2, .eggGroups = EGG(EGG_GROUP_MONSTER) | EGG(EGG_GROUP_DRAGON) },
    [ASC_GEAR_GARLAND]      = { .item = ITEM_GARLAND,      .slots = 2, .eggGroups = EGG(EGG_GROUP_GRASS) | EGG(EGG_GROUP_FAIRY) },
    [ASC_GEAR_CHARM_CORD]   = { .item = ITEM_CHARM_CORD,   .slots = 2, .eggGroups = EGG(EGG_GROUP_MINERAL) | EGG(EGG_GROUP_AMORPHOUS) | EGG(EGG_GROUP_DITTO) },
    [ASC_GEAR_CROWN]        = { .item = ITEM_CROWN,        .slots = 2, .isLegendary = TRUE },
};

const u8 gText_AscGearReturned[] = _("This Pokémon's gear has been\nreturned to the Bag.");

#define CHECK_BYTE(p) ((u8)(((p) & 0xFF) ^ 0xA5))

enum AscGear AscGear_FromItem(u16 item)
{
    u32 i;
    if (item == ITEM_NONE)
        return ASC_GEAR_NONE;
    for (i = 1; i < ASC_GEAR_COUNT; i++)
    {
        if (gAscGearInfo[i].item == item)
            return i;
    }
    return ASC_GEAR_NONE;
}

bool32 AscGear_IsGearItem(u16 item)
{
    return AscGear_FromItem(item) != ASC_GEAR_NONE;
}

u32 AscGear_Slots(enum AscGear gear)
{
    if (gear >= ASC_GEAR_COUNT)
        return 0;
    return gAscGearInfo[gear].slots;
}

static bool32 IsLegendarySpecies(u16 species)
{
    const struct SpeciesInfo *info = &gSpeciesInfo[SanitizeSpeciesId(species)];
    return info->isRestrictedLegendary || info->isSubLegendary || info->isMythical || info->isUltraBeast;
}

// Egg groups that decide themed gear. Babies (no eggs discovered, not legendary) use their first
// evolution's groups.
static u32 GearEggGroups(u16 species)
{
    u32 depth, mask;
    species = SanitizeSpeciesId(species);
    for (depth = 0; depth < 3; depth++)
    {
        const struct SpeciesInfo *info = &gSpeciesInfo[species];
        const struct Evolution *evos;
        mask = 0;
        if (info->eggGroups[0] != EGG_GROUP_NO_EGGS_DISCOVERED && info->eggGroups[0] != EGG_GROUP_NONE)
            mask |= EGG(info->eggGroups[0]);
        if (info->eggGroups[1] != EGG_GROUP_NO_EGGS_DISCOVERED && info->eggGroups[1] != EGG_GROUP_NONE)
            mask |= EGG(info->eggGroups[1]);
        if (mask != 0 || IsLegendarySpecies(species))
            return mask;
        evos = GetSpeciesEvolutions(species);
        if (evos == NULL || evos[0].method == EVOLUTIONS_END)
            return 0;
        species = SanitizeSpeciesId(evos[0].targetSpecies);
    }
    return 0;
}

bool32 AscGear_CanWear(u16 species, enum AscGear gear)
{
    if (gear == ASC_GEAR_NONE || gear >= ASC_GEAR_COUNT || species == SPECIES_NONE || species == SPECIES_EGG)
        return FALSE;
    if (gear == ASC_GEAR_STRAP)
        return TRUE;
    if (gAscGearInfo[gear].isLegendary)
        return IsLegendarySpecies(species);
    return (GearEggGroups(species) & gAscGearInfo[gear].eggGroups) != 0;
}

u32 AscGear_ThemedGearFor(u16 species, enum AscGear out[ASC_GEAR_MAX_SLOTS])
{
    u32 i, n = 0;
    for (i = ASC_GEAR_STRAP + 1; i < ASC_GEAR_COUNT && n < ASC_GEAR_MAX_SLOTS; i++)
    {
        if (!gAscGearInfo[i].isLegendary && AscGear_CanWear(species, i))
            out[n++] = i;
    }
    return n;
}

//------------------------------------------------------------------------------
// The party table
//------------------------------------------------------------------------------

static bool32 IsPlayerPartyMon(struct Pokemon *mon)
{
    return mon >= &gParties[B_TRAINER_PLAYER][0] && mon < &gParties[B_TRAINER_PLAYER][PARTY_SIZE];
}

static bool32 EntryInUse(const struct AscGearEntry *e)
{
    return e->checkByte == CHECK_BYTE(e->personality) && (e->gear != ASC_GEAR_NONE || e->item2 != ITEM_NONE);
}

static struct AscGearEntry *FindEntry(struct Pokemon *mon)
{
    u32 i, personality;
    if (!IsPlayerPartyMon(mon) || !GetMonData(mon, MON_DATA_SANITY_HAS_SPECIES))
        return NULL;
    personality = GetMonData(mon, MON_DATA_PERSONALITY);
    for (i = 0; i < ASC_GEAR_ENTRIES; i++)
    {
        struct AscGearEntry *e = &gSaveBlock1Ptr->ascGear[i];
        if (EntryInUse(e) && e->personality == personality)
            return e;
    }
    return NULL;
}

void AscGear_Prune(void)
{
    u32 i, j;
    for (i = 0; i < ASC_GEAR_ENTRIES; i++)
    {
        struct AscGearEntry *e = &gSaveBlock1Ptr->ascGear[i];
        bool32 found = FALSE;
        if (!EntryInUse(e))
        {
            memset(e, 0, sizeof(*e));
            continue;
        }
        for (j = 0; j < PARTY_SIZE; j++)
        {
            struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][j];
            if (GetMonData(mon, MON_DATA_SANITY_HAS_SPECIES)
             && GetMonData(mon, MON_DATA_PERSONALITY) == e->personality)
            {
                found = TRUE;
                break;
            }
        }
        // The Day Care keeps its Pokémon's gear (breeding items such as an Everstone stay held).
        for (j = 0; j < DAYCARE_MON_COUNT && !found; j++)
        {
            struct BoxPokemon *boxMon = &gSaveBlock1Ptr->daycare.mons[j].mon;
            if (GetBoxMonData(boxMon, MON_DATA_SANITY_HAS_SPECIES)
             && GetBoxMonData(boxMon, MON_DATA_PERSONALITY) == e->personality)
                found = TRUE;
        }
        if (!found)
            memset(e, 0, sizeof(*e));
    }
}

static struct AscGearEntry *FindOrMakeEntry(struct Pokemon *mon)
{
    u32 i, pass;
    struct AscGearEntry *e = FindEntry(mon);
    if (e != NULL || !IsPlayerPartyMon(mon) || !GetMonData(mon, MON_DATA_SANITY_HAS_SPECIES))
        return e;
    for (pass = 0; pass < 2; pass++)
    {
        for (i = 0; i < ASC_GEAR_ENTRIES; i++)
        {
            e = &gSaveBlock1Ptr->ascGear[i];
            if (!EntryInUse(e))
            {
                memset(e, 0, sizeof(*e));
                e->personality = GetMonData(mon, MON_DATA_PERSONALITY);
                e->checkByte = CHECK_BYTE(e->personality);
                return e;
            }
        }
        AscGear_Prune();
    }
    return NULL;
}

static void ReleaseIfEmpty(struct AscGearEntry *e)
{
    if (e != NULL && e->gear == ASC_GEAR_NONE && e->item2 == ITEM_NONE)
        memset(e, 0, sizeof(*e));
}

enum AscGear AscGear_GetGear(struct Pokemon *mon)
{
    struct AscGearEntry *e;
    if (!IsPlayerPartyMon(mon))
        return GetMonData(mon, MON_DATA_HELD_ITEM) != ITEM_NONE ? ASC_GEAR_STRAP : ASC_GEAR_NONE;
    e = FindEntry(mon);
    if (e == NULL || e->gear >= ASC_GEAR_COUNT)
        return ASC_GEAR_NONE;
    return e->gear;
}

u16 AscGear_GetItem(struct Pokemon *mon, u32 slot)
{
    struct AscGearEntry *e;
    if (slot == 0)
        return GetMonData(mon, MON_DATA_HELD_ITEM);
    if (slot != 1 || !IsPlayerPartyMon(mon))
        return ITEM_NONE;
    e = FindEntry(mon);
    return e != NULL ? e->item2 : ITEM_NONE;
}

bool32 AscGear_SetGear(struct Pokemon *mon, enum AscGear gear)
{
    struct AscGearEntry *e;
    if (gear >= ASC_GEAR_COUNT)
        return FALSE;
    if (gear == ASC_GEAR_NONE)
    {
        e = FindEntry(mon);
        if (e != NULL)
        {
            e->gear = ASC_GEAR_NONE;
            ReleaseIfEmpty(e);
        }
        return TRUE;
    }
    e = FindOrMakeEntry(mon);
    if (e == NULL)
        return FALSE;
    e->gear = gear;
    return TRUE;
}

bool32 AscGear_SetItem(struct Pokemon *mon, u32 slot, u16 item)
{
    struct AscGearEntry *e;
    if (slot == 0)
    {
        SetMonData(mon, MON_DATA_HELD_ITEM, &item);
        return TRUE;
    }
    if (slot != 1)
        return FALSE;
    if (item == ITEM_NONE)
    {
        e = FindEntry(mon);
        if (e != NULL)
        {
            e->item2 = ITEM_NONE;
            ReleaseIfEmpty(e);
        }
        return TRUE;
    }
    e = FindOrMakeEntry(mon);
    if (e == NULL)
        return FALSE;
    e->item2 = item;
    return TRUE;
}

u32 AscGear_FreeSlots(struct Pokemon *mon)
{
    u32 slots = AscGear_Slots(AscGear_GetGear(mon)), i, used = 0;
    for (i = 0; i < slots; i++)
    {
        if (AscGear_GetItem(mon, i) != ITEM_NONE)
            used++;
    }
    return slots - used;
}

bool32 AscGear_GiveItem(struct Pokemon *mon, u16 item)
{
    u32 slots = AscGear_Slots(AscGear_GetGear(mon)), i;
    for (i = 0; i < slots; i++)
    {
        if (AscGear_GetItem(mon, i) == ITEM_NONE)
            return AscGear_SetItem(mon, i, item);
    }
    return FALSE;
}

void AscGear_ClearMon(struct Pokemon *mon)
{
    struct AscGearEntry *e = FindEntry(mon);
    if (e != NULL)
        memset(e, 0, sizeof(*e));
}

bool32 AscGear_SetEntry(u32 personality, enum AscGear gear, u16 item2)
{
    u32 i;
    for (i = 0; i < ASC_GEAR_ENTRIES; i++)
    {
        struct AscGearEntry *e = &gSaveBlock1Ptr->ascGear[i];
        if (!EntryInUse(e) || e->personality == personality)
        {
            e->personality = personality;
            e->checkByte = CHECK_BYTE(personality);
            e->gear = gear;
            e->item2 = item2;
            return TRUE;
        }
    }
    return FALSE;
}

void AscGear_ReturnItem(u16 item)
{
    if (item == ITEM_NONE)
        return;
    if (!AddBagItem(item, 1))
        AddPCItem(item, 1);
}

bool32 AscGear_StripToBag(struct Pokemon *mon)
{
    enum AscGear gear = AscGear_GetGear(mon);
    u16 held = GetMonData(mon, MON_DATA_HELD_ITEM);
    u16 item2 = AscGear_GetItem(mon, 1);
    u16 none = ITEM_NONE;

    if (gear == ASC_GEAR_NONE && held == ITEM_NONE && item2 == ITEM_NONE)
        return FALSE;
    AscGear_ReturnItem(held);
    AscGear_ReturnItem(item2);
    if (gear != ASC_GEAR_NONE)
        AscGear_ReturnItem(gAscGearInfo[gear].item);
    SetMonData(mon, MON_DATA_HELD_ITEM, &none);
    AscGear_ClearMon(mon);
    return TRUE;
}

bool8 gAscGearReturnedPending;

bool32 AscGear_StripLeavingMon(struct BoxPokemon *boxMon)
{
    u32 i, personality;
    u16 held, none = ITEM_NONE;
    bool32 returned = FALSE;

    if (!GetBoxMonData(boxMon, MON_DATA_SANITY_HAS_SPECIES))
        return FALSE;
    personality = GetBoxMonData(boxMon, MON_DATA_PERSONALITY);
    held = GetBoxMonData(boxMon, MON_DATA_HELD_ITEM);
    if (held != ITEM_NONE)
    {
        AscGear_ReturnItem(held);
        SetBoxMonData(boxMon, MON_DATA_HELD_ITEM, &none);
        returned = TRUE;
    }
    for (i = 0; i < ASC_GEAR_ENTRIES; i++)
    {
        struct AscGearEntry *e = &gSaveBlock1Ptr->ascGear[i];
        if (!EntryInUse(e) || e->personality != personality)
            continue;
        AscGear_ReturnItem(e->item2);
        if (e->gear != ASC_GEAR_NONE && e->gear < ASC_GEAR_COUNT)
            AscGear_ReturnItem(gAscGearInfo[e->gear].item);
        memset(e, 0, sizeof(*e));
        returned = TRUE;
    }
    if (returned)
        gAscGearReturnedPending = TRUE;
    return returned;
}

void AscGear_OnSpeciesChanged(struct Pokemon *mon)
{
    enum AscGear gear = AscGear_GetGear(mon);
    if (gear == ASC_GEAR_NONE || AscGear_CanWear(GetMonData(mon, MON_DATA_SPECIES), gear))
        return;
    AscGear_StripToBag(mon);
}

void AscGear_OnCaughtIntoParty(struct Pokemon *mon)
{
    if (AscGear_GetGear(mon) != ASC_GEAR_NONE)
        return;
    // F054c (D101-2): a legendary comes with its Crown.
    if (IsLegendarySpecies(GetMonData(mon, MON_DATA_SPECIES)))
        AscGear_SetGear(mon, ASC_GEAR_CROWN);
    else if (GetMonData(mon, MON_DATA_HELD_ITEM) != ITEM_NONE)
        AscGear_SetGear(mon, ASC_GEAR_STRAP);
}

void AscGear_OnCaughtIntoPC(u16 species)
{
    if (IsLegendarySpecies(species))
        AscGear_ReturnItem(ITEM_CROWN);   // boxed Pokémon wear nothing: the Crown waits in the Bag
}

void AscGear_OnLoad(void)
{
    u32 i, box, pos;

    // Entries that do not check out (stale bytes from an older save) are cleared.
    for (i = 0; i < ASC_GEAR_ENTRIES; i++)
    {
        struct AscGearEntry *e = &gSaveBlock1Ptr->ascGear[i];
        if (!EntryInUse(e) || e->gear >= ASC_GEAR_COUNT)
            memset(e, 0, sizeof(*e));
    }
    AscGear_Prune();

    if (FlagGet(FLAG_ASCENSION_F054_GEAR))
        return;
    FlagSet(FLAG_ASCENSION_F054_GEAR);

    // Pre-gear saves: a party Pokémon holding an item keeps it on a Gear Strap.
    for (i = 0; i < PARTY_SIZE; i++)
        AscGear_OnCaughtIntoParty(&gParties[B_TRAINER_PLAYER][i]);

    // Boxed Pokémon hold nothing (D099-1): their items go to the Bag (or the PC's item storage).
    for (box = 0; box < TOTAL_BOXES_COUNT; box++)
    {
        for (pos = 0; pos < IN_BOX_COUNT; pos++)
        {
            struct BoxPokemon *boxMon = GetBoxedMonPtr(box, pos);
            u16 item, none = ITEM_NONE;
            if (!GetBoxMonData(boxMon, MON_DATA_SANITY_HAS_SPECIES))
                continue;
            item = GetBoxMonData(boxMon, MON_DATA_HELD_ITEM);
            if (item == ITEM_NONE)
                continue;
            AscGear_ReturnItem(item);
            SetBoxMonData(boxMon, MON_DATA_HELD_ITEM, &none);
        }
    }
}

//------------------------------------------------------------------------------
// F054b: the second slot in battle
//------------------------------------------------------------------------------

static EWRAM_DATA bool8 sBattleActive = FALSE;
static EWRAM_DATA u16 sBattleItem2[PARTY_SIZE] = {0};
static EWRAM_DATA u16 sOrigItem1[PARTY_SIZE] = {0};
static EWRAM_DATA u16 sOrigItem2[PARTY_SIZE] = {0};

static bool32 GearBattleAllowed(void)
{
    if (gTestRunnerEnabled)
        return TRUE;   // battle tests run as recorded link battles
    return !(gBattleTypeFlags & (BATTLE_TYPE_LINK | BATTLE_TYPE_RECORDED_LINK | BATTLE_TYPE_FRONTIER
                                | BATTLE_TYPE_EREADER_TRAINER | BATTLE_TYPE_SECRET_BASE));
}

void AscGear_BattleStart(void)
{
    u32 i;
    sBattleActive = GearBattleAllowed();
    for (i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][i];
        sOrigItem1[i] = GetMonData(mon, MON_DATA_HELD_ITEM);
        sOrigItem2[i] = sBattleActive ? AscGear_GetItem(mon, 1) : ITEM_NONE;
        sBattleItem2[i] = sOrigItem2[i];
    }
}

static s32 PlayerPartySlot(u32 battler)
{
    if (!sBattleActive || battler >= MAX_BATTLERS_COUNT || GetBattlerSide(battler) != B_SIDE_PLAYER)
        return -1;
    if (GetBattlerTrainer(battler) != B_TRAINER_PLAYER)
        return -1;   // a partner's Pokémon
    if (gBattlerPartyIndexes[battler] >= PARTY_SIZE)
        return -1;
    return gBattlerPartyIndexes[battler];
}

bool32 AscGear_BattleHasSecond(u32 battler)
{
    s32 slot = PlayerPartySlot(battler);
    return slot >= 0 && sBattleItem2[slot] != ITEM_NONE;
}

u16 AscGear_BattleSecondItem(u32 battler)
{
    s32 slot = PlayerPartySlot(battler);
    return slot >= 0 ? sBattleItem2[slot] : ITEM_NONE;
}

void AscGear_BattleSwap(u32 battler)
{
    s32 slot = PlayerPartySlot(battler);
    u16 first;
    if (slot < 0)
        return;
    first = gBattleMons[battler].item;
    gBattleMons[battler].item = sBattleItem2[slot];
    sBattleItem2[slot] = first;
    SetMonData(&gParties[B_TRAINER_PLAYER][slot], MON_DATA_HELD_ITEM, &gBattleMons[battler].item);
}

void AscGear_BattlePeek(u32 battler)
{
    s32 slot = PlayerPartySlot(battler);
    u16 first;
    if (slot < 0)
        return;
    first = gBattleMons[battler].item;
    gBattleMons[battler].item = sBattleItem2[slot];
    sBattleItem2[slot] = first;
}

void AscGear_BattleCompact(u32 battler)
{
    if (gBattleMons[battler].item == ITEM_NONE && AscGear_BattleHasSecond(battler))
        AscGear_BattleSwap(battler);
}

// Gen 9 rule: an item comes back after battle unless it was a berry that was eaten.
static u16 FinalItem(u16 orig, u16 *have, u32 haveCount)
{
    u32 i;
    if (orig == ITEM_NONE)
        return ITEM_NONE;
    for (i = 0; i < haveCount; i++)
    {
        if (have[i] == orig)
        {
            have[i] = ITEM_NONE;
            return orig;
        }
    }
    return GetItemPocket(orig) == POCKET_BERRIES ? ITEM_NONE : orig;
}

void AscGear_BattleEnd(void)
{
    u32 i;
    if (!sBattleActive)
        return;
    for (i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][i];
        u16 have[2], final1, final2;
        if (sOrigItem2[i] == ITEM_NONE && sBattleItem2[i] == ITEM_NONE)
            continue;   // nothing in the second slot: the engine's own rule handles the first
        have[0] = GetMonData(mon, MON_DATA_HELD_ITEM);
        have[1] = sBattleItem2[i];
        final1 = FinalItem(sOrigItem1[i], have, 2);
        final2 = FinalItem(sOrigItem2[i], have, 2);
        SetMonData(mon, MON_DATA_HELD_ITEM, &final1);
        AscGear_SetItem(mon, 1, final2);
    }
    sBattleActive = FALSE;
}

// An empty first slot takes the second slot's item (e.g. a berry eaten in battle from slot 1).
void AscGear_CompactMon(struct Pokemon *mon)
{
    u16 item2 = AscGear_GetItem(mon, 1);
    if (item2 == ITEM_NONE || GetMonData(mon, MON_DATA_HELD_ITEM) != ITEM_NONE)
        return;
    SetMonData(mon, MON_DATA_HELD_ITEM, &item2);
    AscGear_SetItem(mon, 1, ITEM_NONE);
}

void AscGear_CompactParty(void)
{
    u32 i;
    for (i = 0; i < PARTY_SIZE; i++)
        AscGear_CompactMon(&gParties[B_TRAINER_PLAYER][i]);
}

//------------------------------------------------------------------------------
// F054c (D101-2): the smithy, the second clerk in each Poké Mart, reworks a Gear Strap into themed gear.

u32 AscGear_SmithyForge(u32 choice)
{
    u16 item;
    if (choice >= ASC_SMITHY_CHOICES)
        return ASC_SMITHY_CANCELLED;
    item = gAscGearInfo[ASC_GEAR_SADDLE + choice].item;
    CopyItemName(item, gStringVar1);
    if (!CheckBagHasItem(ITEM_GEAR_STRAP, 1))
        return ASC_SMITHY_NO_STRAP;
    if (!IsEnoughMoney(&gSaveBlock1Ptr->money, ASC_SMITHY_PRICE))
        return ASC_SMITHY_NO_MONEY;
    RemoveBagItem(ITEM_GEAR_STRAP, 1);
    if (!AddBagItem(item, 1))
    {
        AddBagItem(ITEM_GEAR_STRAP, 1);
        return ASC_SMITHY_BAG_FULL;
    }
    RemoveMoney(&gSaveBlock1Ptr->money, ASC_SMITHY_PRICE);
    return ASC_SMITHY_DONE;
}

void AscGear_SmithyForgeSpecial(void)
{
    gSpecialVar_Result = AscGear_SmithyForge(gSpecialVar_0x8004);
}

// Dev checkpoint (Gym 7): show gear on the screens without menu work. The lead wears its first themed gear with
// Leftovers and a Sitrus Berry; the second Pokémon wears a Gear Strap with a Quick Claw.
void AscGear_DevEquipParty(void)
{
    enum AscGear themed[ASC_GEAR_MAX_SLOTS];
    struct Pokemon *lead = &gParties[B_TRAINER_PLAYER][0], *second = &gParties[B_TRAINER_PLAYER][1];
    u16 item;
    if (GetMonData(lead, MON_DATA_SPECIES) != SPECIES_NONE)
    {
        AscGear_SetGear(lead, AscGear_ThemedGearFor(GetMonData(lead, MON_DATA_SPECIES), themed) ? themed[0] : ASC_GEAR_STRAP);
        item = ITEM_LEFTOVERS;
        SetMonData(lead, MON_DATA_HELD_ITEM, &item);
        AscGear_SetItem(lead, 1, ITEM_TM_ICE_BEAM);   // F055: a Move Core to train
        AddBagItem(ITEM_SITRUS_BERRY, 1);
        AddBagItem(ITEM_TM_EARTHQUAKE, 1);
    }
    if (GetMonData(second, MON_DATA_SPECIES) != SPECIES_NONE)
    {
        AscGear_SetGear(second, ASC_GEAR_STRAP);
        item = ITEM_QUICK_CLAW;
        SetMonData(second, MON_DATA_HELD_ITEM, &item);
    }
}
