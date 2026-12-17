// Pokémon Ascension F055 (D102, D103): Move Cores. See include/ascension_cores.h and
// docs/features/F055-move-cores.md.
#include "global.h"
#include "ascension_cores.h"
#include "ascension_gear.h"
#include "ascension_moves.h"
#include "event_data.h"
#include "item.h"
#include "pokemon.h"
#include "pokemon_storage_system.h"
#include "constants/items.h"
#include "constants/moves.h"

#define CORE_ITEM(_tm) CAT(ITEM_TM_, _tm),
#define CORE_MOVE(_tm) CAT(MOVE_, _tm),
static const u16 sCoreItems[NUM_TECHNICAL_MACHINES + 1] = {ITEM_NONE, FOREACH_TM(CORE_ITEM)};
static const u16 sCoreMoves[NUM_TECHNICAL_MACHINES + 1] = {MOVE_NONE, FOREACH_TM(CORE_MOVE)};
#undef CORE_ITEM
#undef CORE_MOVE

STATIC_ASSERT(NUM_TECHNICAL_MACHINES <= 63 && ASC_CORE_MASTERY_USES <= 15, AscCoreBitsFit);
STATIC_ASSERT(6 + NUM_TECHNICAL_MACHINES + ASC_CORE_RECORDS * 10 <= 96, AscCoreEntryFits);

// Bit layout of an entry's 96 bits.
#define BITS_CHECK      0
#define BITS_MASTERED   6
#define BITS_RECORDS    (BITS_MASTERED + NUM_TECHNICAL_MACHINES)
#define RECORD_BITS     10

u32 AscCore_FromItem(u16 item)
{
    u32 index = GetItemTMHMIndex(item);
    return (index >= 1 && index <= NUM_TECHNICAL_MACHINES) ? index : 0;
}

u16 AscCore_Item(u32 core)
{
    return (core >= 1 && core <= NUM_TECHNICAL_MACHINES) ? sCoreItems[core] : ITEM_NONE;
}

u16 AscCore_Move(u32 core)
{
    return (core >= 1 && core <= NUM_TECHNICAL_MACHINES) ? sCoreMoves[core] : MOVE_NONE;
}

// The table is in two parts (see pokemon_storage_system.h): the old 10th box's bytes, then the end
// of PokemonStorage. Fields saved before F055 keep their offsets.
STATIC_ASSERT(sizeof(struct AscCoreEntry) == 16, AscCoreEntrySize);
STATIC_ASSERT(sizeof(((struct PokemonStorage *)0)->ascCores) <= sizeof(((struct PokemonStorage *)0)->ascRetiredBox), AscCoresFitRetiredBox);
STATIC_ASSERT(offsetof(struct PokemonStorage, boxNames)
              == offsetof(struct PokemonStorage, ascRetiredBox) + sizeof(((struct PokemonStorage *)0)->ascRetiredBox),
              AscBoxNamesOffsetKept);
STATIC_ASSERT(offsetof(struct PokemonStorage, boxNames) == 0x8344, AscBoxNamesAtF053Offset);

static struct AscCoreEntry *EntryAt(u32 i)
{
    if (i < ARRAY_COUNT(gPokemonStoragePtr->ascCores))
        return &gPokemonStoragePtr->ascCores[i];
    return &gPokemonStoragePtr->ascCoresTail[i - ARRAY_COUNT(gPokemonStoragePtr->ascCores)];
}

static u32 GetBits(const struct AscCoreEntry *e, u32 off, u32 len)
{
    u32 v = 0, i;
    for (i = 0; i < len; i++)
        v |= ((e->bits[(off + i) / 32] >> ((off + i) % 32)) & 1) << i;
    return v;
}

static void SetBits(struct AscCoreEntry *e, u32 off, u32 len, u32 v)
{
    u32 i;
    for (i = 0; i < len; i++)
    {
        u32 w = (off + i) / 32, b = (off + i) % 32;
        e->bits[w] = (e->bits[w] & ~(1u << b)) | (((v >> i) & 1) << b);
    }
}

static u32 CheckOf(u32 personality, u32 otId)
{
    return ((otId ^ (otId >> 16) ^ (personality >> 26)) & 0x3F) | 1;   // never 0: 0 marks a free entry
}

static bool32 EntryUsed(const struct AscCoreEntry *e)
{
    return GetBits(e, BITS_CHECK, 6) != 0;
}

// ---------------------------------------------------------------------------------------------
// The table shares the old 10th box's bytes (F053). Until that box is empty (it is emptied into free
// PC places on every load) the bytes are Pokémon, so the table waits.
// ---------------------------------------------------------------------------------------------

void AscCore_ResetTable(void)
{
    memset(gPokemonStoragePtr->ascCores, 0, sizeof(gPokemonStoragePtr->ascCores));
    memset(gPokemonStoragePtr->ascCoresTail, 0, sizeof(gPokemonStoragePtr->ascCoresTail));
    FlagSet(FLAG_ASCENSION_F055_CORES);
}

bool32 AscCore_TableReady(void)
{
    u32 i;
    if (FlagGet(FLAG_ASCENSION_F055_CORES))
        return TRUE;
    for (i = 0; i < ARRAY_COUNT(gPokemonStoragePtr->ascRetiredBox); i++)
        if (GetBoxMonData(&gPokemonStoragePtr->ascRetiredBox[i], MON_DATA_SANITY_HAS_SPECIES))
            return FALSE;
    AscCore_ResetTable();
    return TRUE;
}

static bool32 MonExists(u32 personality, u32 check)
{
    u32 i, j;
    for (i = 0; i < PARTY_SIZE; i++)
    {
        struct BoxPokemon *b = &gParties[B_TRAINER_PLAYER][i].box;
        if (GetBoxMonData(b, MON_DATA_SANITY_HAS_SPECIES) && b->personality == personality && CheckOf(b->personality, b->otId) == check)
            return TRUE;
    }
    for (i = 0; i < DAYCARE_MON_COUNT; i++)
    {
        struct BoxPokemon *b = &gSaveBlock1Ptr->daycare.mons[i].mon;
        if (GetBoxMonData(b, MON_DATA_SANITY_HAS_SPECIES) && b->personality == personality && CheckOf(b->personality, b->otId) == check)
            return TRUE;
    }
    for (i = 0; i < TOTAL_BOXES_COUNT; i++)
    {
        for (j = 0; j < IN_BOX_COUNT; j++)
        {
            struct BoxPokemon *b = &gPokemonStoragePtr->boxes[i][j];
            if (b->personality == personality && GetBoxMonData(b, MON_DATA_SANITY_HAS_SPECIES) && CheckOf(b->personality, b->otId) == check)
                return TRUE;
        }
    }
    return FALSE;
}

// Entries of Pokémon that are gone (released, traded, hatched over) free up.
static u32 SweepTable(void)
{
    u32 i, freed = 0;
    for (i = 0; i < ASC_CORE_ENTRIES; i++)
    {
        struct AscCoreEntry *e = EntryAt(i);
        if (EntryUsed(e) && !MonExists(e->personality, GetBits(e, BITS_CHECK, 6)))
        {
            memset(e, 0, sizeof(*e));
            freed++;
        }
    }
    return freed;
}

void AscCore_OnLoad(void)
{
    if (AscCore_TableReady())
        SweepTable();
}

static struct AscCoreEntry *FindEntry(struct BoxPokemon *b)
{
    u32 i, check;
    if (!AscCore_TableReady())
        return NULL;
    check = CheckOf(b->personality, b->otId);
    for (i = 0; i < ASC_CORE_ENTRIES; i++)
    {
        struct AscCoreEntry *e = EntryAt(i);
        if (EntryUsed(e) && e->personality == b->personality && GetBits(e, BITS_CHECK, 6) == check)
            return e;
    }
    return NULL;
}

static struct AscCoreEntry *FindOrMakeEntry(struct BoxPokemon *b)
{
    struct AscCoreEntry *e = FindEntry(b);
    u32 pass, i;
    if (e != NULL || !AscCore_TableReady())
        return e;
    for (pass = 0; pass < 2; pass++)
    {
        for (i = 0; i < ASC_CORE_ENTRIES; i++)
        {
            e = EntryAt(i);
            if (!EntryUsed(e))
            {
                memset(e, 0, sizeof(*e));
                e->personality = b->personality;
                SetBits(e, BITS_CHECK, 6, CheckOf(b->personality, b->otId));
                return e;
            }
        }
        if (SweepTable() == 0)
            break;
    }
    return NULL;
}

static u32 RecordCore(const struct AscCoreEntry *e, u32 r)
{
    return GetBits(e, BITS_RECORDS + r * RECORD_BITS, 6);
}

static u32 RecordUses(const struct AscCoreEntry *e, u32 r)
{
    return GetBits(e, BITS_RECORDS + r * RECORD_BITS + 6, 4);
}

static void SetRecord(struct AscCoreEntry *e, u32 r, u32 core, u32 uses)
{
    SetBits(e, BITS_RECORDS + r * RECORD_BITS, 6, core);
    SetBits(e, BITS_RECORDS + r * RECORD_BITS + 6, 4, uses);
}

bool32 AscCore_IsMastered(struct BoxPokemon *boxMon, u32 core)
{
    struct AscCoreEntry *e;
    if (AscCore_Move(core) == MOVE_NONE || (e = FindEntry(boxMon)) == NULL)
        return FALSE;
    return GetBits(e, BITS_MASTERED + core - 1, 1);
}

// D105 (option C): a Pokémon trains one Core at a time; progress is kept while that Core comes off
// and on again (and in the PC), and replaced only when it trains a different Core.
u32 AscCore_Training(struct BoxPokemon *boxMon, u32 *uses)
{
    struct AscCoreEntry *e = FindEntry(boxMon);
    u32 core;
    if (e == NULL || (core = RecordCore(e, 0)) == 0 || RecordUses(e, 0) == 0 || GetBits(e, BITS_MASTERED + core - 1, 1))
        return 0;
    if (uses != NULL)
        *uses = RecordUses(e, 0);
    return core;
}

u32 AscCore_Uses(struct BoxPokemon *boxMon, u32 core)
{
    struct AscCoreEntry *e;
    u32 r;
    if (AscCore_Move(core) == MOVE_NONE || (e = FindEntry(boxMon)) == NULL)
        return 0;
    if (GetBits(e, BITS_MASTERED + core - 1, 1))
        return ASC_CORE_MASTERY_USES;
    for (r = 0; r < ASC_CORE_RECORDS; r++)
        if (RecordCore(e, r) == core)
            return RecordUses(e, r);
    return 0;
}

bool32 AscCore_OnTree(u32 species, u16 move)
{
    u32 b, k, c;
    for (b = 0; b < Ascension_TalentBranchCount(species); b++)
    {
        const struct TalentBranch *br = &(*ASC_TREE(species)).branches[b];
        for (k = 0; k < br->nodeCount; k++)
            for (c = 0; c < br->nodes[k].count; c++)
                if (br->nodes[k].moves[c] == move)
                    return TRUE;
    }
    return FALSE;
}

static u16 WornItem(struct Pokemon *mon, u32 slot)
{
    if (slot == 0)
        return GetMonData(mon, MON_DATA_HELD_ITEM);
    return AscGear_GetItem(mon, 1);
}

u16 AscCore_WornMove(struct Pokemon *mon, u32 slot)
{
    u16 move = AscCore_Move(AscCore_FromItem(WornItem(mon, slot)));
    if (move == MOVE_NONE || !Ascension_UsesTalentTree(mon)
     || !CanLearnTeachableMove(GetMonData(mon, MON_DATA_SPECIES), move)
     || Ascension_TreeHasPassed(mon, move))   // owner 2026-12-16: a move its tree grew past stays gone
        return MOVE_NONE;
    return move;
}

enum AscCoreFit AscCore_Fit(struct Pokemon *mon, u32 core)
{
    u16 move = AscCore_Move(core);
    if (move == MOVE_NONE || GetMonData(mon, MON_DATA_IS_EGG) || !Ascension_UsesTalentTree(mon)
     || !CanLearnTeachableMove(GetMonData(mon, MON_DATA_SPECIES), move)
     || Ascension_TreeHasPassed(mon, move))
        return ASC_CORE_FIT_CANT;
    if (AscCore_IsMastered(&mon->box, core))
        return ASC_CORE_FIT_MASTERED;
    return ASC_CORE_FIT_ABLE;
}

// The moves of Cores this Pokémon mastered that are not on its tree (out[core - 1]); the table is
// searched once, since every move list is built through here.
void AscCore_MasteredOffTree(struct Pokemon *mon, u16 out[NUM_TECHNICAL_MACHINES])
{
    u32 species, core;
    struct AscCoreEntry *e = FindEntry(&mon->box);
    if (e == NULL)
        return;
    species = GetMonData(mon, MON_DATA_SPECIES);
    for (core = 1; core <= NUM_TECHNICAL_MACHINES; core++)
    {
        u16 move = AscCore_Move(core);
        if (move != MOVE_NONE && GetBits(e, BITS_MASTERED + core - 1, 1) && !AscCore_OnTree(species, move)
         && CanLearnTeachableMove(species, move))
            out[core - 1] = move;
    }
}

// Tests only: fewer uses to master (battle tests cannot preset a Pokémon's progress). 0 = the rule.
EWRAM_DATA u8 gAscCoreMasteryUsesTestOverride = 0;

static u32 MasteryUses(void)
{
    return gAscCoreMasteryUsesTestOverride != 0 ? gAscCoreMasteryUsesTestOverride : ASC_CORE_MASTERY_USES;
}

// A record with full uses is mastered: on the Pokémon's tree by the F050 rules (the branch jumps to
// it, committing its fork), otherwise it stays on the list. If the tree refuses it, the record stays
// full and is tried again later.
static bool32 TryMasterRecord(struct Pokemon *mon, struct AscCoreEntry *e, u32 r)
{
    u32 core = RecordCore(e, r), species = GetMonData(mon, MON_DATA_SPECIES);
    u16 move = AscCore_Move(core);
    bool32 mastered;
    if (move == MOVE_NONE || RecordUses(e, r) < MasteryUses() || !CanLearnTeachableMove(species, move))
        return FALSE;
    if (AscCore_OnTree(species, move))
    {
        enum TalentTeachResult result = Ascension_TeachMove(mon, move, TALENT_SLOT_ASK);
        mastered = (result == TALENT_TEACH_JUMPED || result == TALENT_TEACH_ALREADY_KNOWN);
    }
    else
    {
        mastered = TRUE;
    }
    if (mastered)
    {
        SetBits(e, BITS_MASTERED + core - 1, 1, 1);
        SetRecord(e, r, 0, 0);
    }
    return mastered;
}

// Close the gaps so the records stay most recent first.
static void CompactRecords(struct AscCoreEntry *e)
{
    u32 r, w = 0;
    for (r = 0; r < ASC_CORE_RECORDS; r++)
    {
        if (RecordCore(e, r) != 0)
        {
            u32 c = RecordCore(e, r), u = RecordUses(e, r);
            SetRecord(e, r, 0, 0);
            SetRecord(e, w++, c, u);
        }
    }
}

// One battle use of the move a worn Core lends. Records stay most recent first; a fifth Core
// replaces the oldest one in training. Owner (2026-12-16): the use that fills the Core masters it at
// once; returns the move then (the battle shows "X has mastered Y!"), else MOVE_NONE.
u16 AscCore_CountUse(struct Pokemon *mon, u32 slot)
{
    u32 core = AscCore_FromItem(WornItem(mon, slot)), r, uses = 0;
    struct AscCoreEntry *e;
    if (core == 0 || AscCore_IsMastered(&mon->box, core) || (e = FindOrMakeEntry(&mon->box)) == NULL)
        return MOVE_NONE;
    for (r = 0; r < ASC_CORE_RECORDS - 1 && RecordCore(e, r) != core; r++)
        ;
    if (RecordCore(e, r) == core)
        uses = RecordUses(e, r);
    for (; r > 0; r--)
        SetRecord(e, r, RecordCore(e, r - 1), RecordUses(e, r - 1));
    if (uses < MasteryUses())
        uses++;
    SetRecord(e, 0, core, uses);
    if (uses < MasteryUses() || !TryMasterRecord(mon, e, 0))
        return MOVE_NONE;
    CompactRecords(e);
    Ascension_RefreshMoveCache(mon);
    return AscCore_Move(core);
}

// After evolving: a Core mastered off the old tree whose move is on the new tree is taught by the
// F050 rules (the branch jumps to it), as mastering it on that tree would have; otherwise the new
// tree would hide it until the branch grew that far.
void AscCore_OnEvolve(struct Pokemon *mon, u32 oldSpecies)
{
    struct AscCoreEntry *e = FindEntry(&mon->box);
    u32 core, species = GetMonData(mon, MON_DATA_SPECIES);
    if (e == NULL || !Ascension_UsesTalentTree(mon))
        return;
    for (core = 1; core <= NUM_TECHNICAL_MACHINES; core++)
    {
        u16 move = AscCore_Move(core);
        if (move != MOVE_NONE && GetBits(e, BITS_MASTERED + core - 1, 1) && CanLearnTeachableMove(species, move)
         && AscCore_OnTree(species, move) && !AscCore_OnTree(oldSpecies, move))
            Ascension_TeachMove(mon, move, TALENT_SLOT_ASK);
    }
}

// At the end of a battle, any Core in training with full uses that could not be mastered when it
// filled (its tree refused it then) is tried again.
u32 AscCore_TryMasterAll(struct Pokemon *mon)
{
    struct AscCoreEntry *e = FindEntry(&mon->box);
    u32 r, count = 0;
    if (e == NULL || !Ascension_UsesTalentTree(mon))
        return 0;
    for (r = 0; r < ASC_CORE_RECORDS; r++)
        if (TryMasterRecord(mon, e, r))
            count++;
    if (count != 0)
    {
        CompactRecords(e);
        Ascension_RefreshMoveCache(mon);
    }
    return count;
}
