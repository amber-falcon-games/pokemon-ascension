#include "global.h"
#include "test/test.h"
#include "ascension_cores.h"
#include "ascension_gear.h"
#include "ascension_gear_spike.h"
#include "string_util.h"
#include "ascension_moves.h"
#include "ascension_progression.h"
#include "event_data.h"
#include "item.h"
#include "load_save.h"
#include "pokemon.h"
#include "pokemon_storage_system.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/species.h"

// Pokémon Ascension F055 (D102, D103): Move Cores. Real trees: Charmander's Ember branch is
// Ember 4 -> Fire Fang 17 -> Flamethrower 24 -> [Flare Blitz | Inferno] 40. Dig and Toxic are off it.

static bool32 ListHas(struct Pokemon *mon, u16 move)
{
    u16 list[MAX_BATTLE_MOVES];
    u32 i, count = Ascension_BuildTalentList(mon, list, NULL);
    for (i = 0; i < count; i++)
        if (list[i] == move)
            return TRUE;
    return FALSE;
}

static u32 ListCount(struct Pokemon *mon)
{
    u16 list[MAX_BATTLE_MOVES];
    return Ascension_BuildTalentList(mon, list, NULL);
}

static void Wear(struct Pokemon *mon, u16 item)
{
    SetMonData(mon, MON_DATA_HELD_ITEM, &item);
}

static struct Pokemon *Setup(u32 species, u32 level)
{
    gAscensionMoveListTestOverride = TRUE;
    gAscensionTalentGatesTestOverride = FALSE;
    ZeroPlayerPartyMons();
    memset(gSaveBlock1Ptr->ascGear, 0, sizeof(gSaveBlock1Ptr->ascGear));
    FlagClear(FLAG_ASCENSION_F055_CORES);
    memset(gPokemonStoragePtr->ascCores, 0, sizeof(gPokemonStoragePtr->ascCores));
    CreateMon(&gParties[B_TRAINER_PLAYER][0], species, level, 0x12345678, OTID_STRUCT_PRESET(0));
    gPartiesCount[B_TRAINER_PLAYER] = 1;
    return &gParties[B_TRAINER_PLAYER][0];
}

static void Use(u16 move, u32 times)
{
    while (times--)
        Ascension_CountMoveUse(0, move);
}

static void Done(void)
{
    gAscensionMoveListTestOverride = FALSE;
}

TEST("F055: Cores are the old TM items, named after their moves")
{
    u8 name[ITEM_NAME_LENGTH + 10];
    EXPECT_EQ(AscCore_FromItem(ITEM_TM_FLAMETHROWER), GetItemTMHMIndex(ITEM_TM_FLAMETHROWER));
    EXPECT_EQ(AscCore_Move(AscCore_FromItem(ITEM_TM_FLAMETHROWER)), MOVE_FLAMETHROWER);
    EXPECT_EQ(AscCore_Item(AscCore_FromItem(ITEM_TM_DIG)), ITEM_TM_DIG);
    EXPECT_EQ(AscCore_FromItem(ITEM_LEFTOVERS), 0);
    CopyItemName(ITEM_TM_FLAMETHROWER, name);
    EXPECT_EQ(StringCompare(name, COMPOUND_STRING("Flamethrower Core")), 0);
}

TEST("F055: a worn Core lends its move only while worn and compatible, changing no branch")
{
    struct Pokemon *mon = Setup(SPECIES_CHARMANDER, 10);
    u32 before = ListCount(mon);
    u8 talent[ASC_MAX_BRANCHES];
    memcpy(talent, mon->box.ascTalent, sizeof(talent));
    Wear(mon, ITEM_TM_FLAMETHROWER);
    EXPECT(ListHas(mon, MOVE_FLAMETHROWER));
    EXPECT(ListHas(mon, MOVE_EMBER));
    EXPECT_EQ(ListCount(mon), before + 1);
    EXPECT_EQ(memcmp(talent, mon->box.ascTalent, sizeof(talent)), 0);
    Wear(mon, ITEM_NONE);
    EXPECT(!ListHas(mon, MOVE_FLAMETHROWER));
    EXPECT_EQ(ListCount(mon), before);
    mon = Setup(SPECIES_MAGIKARP, 20);
    Wear(mon, ITEM_TM_FLAMETHROWER);
    EXPECT(!ListHas(mon, MOVE_FLAMETHROWER));
    Done();
}

TEST("F055: a Core in the second gear slot lends and trains too")
{
    struct Pokemon *mon = Setup(SPECIES_CHARMANDER, 10);
    u32 core = AscCore_FromItem(ITEM_TM_DIG);
    EXPECT(AscGear_SetGear(mon, ASC_GEAR_SCALE_COLLAR));   // Charmander: Monster / Dragon
    Wear(mon, ITEM_LEFTOVERS);
    AscGear_SetItem(mon, 1, ITEM_TM_DIG);
    EXPECT(ListHas(mon, MOVE_DIG));
    Use(MOVE_DIG, 3);
    EXPECT_EQ(AscCore_Uses(&mon->box, core), 3);
    Done();
}

TEST("F055: progress belongs to the Pokémon: it survives taking the Core off, the PC and saving")
{
    struct Pokemon *mon = Setup(SPECIES_CHARMANDER, 10);
    struct BoxPokemon boxed;
    u32 core = AscCore_FromItem(ITEM_TM_FLAMETHROWER);
    Wear(mon, ITEM_TM_FLAMETHROWER);
    Use(MOVE_FLAMETHROWER, 4);
    EXPECT_EQ(AscCore_Uses(&mon->box, core), 4);
    Wear(mon, ITEM_NONE);
    EXPECT_EQ(AscCore_Uses(&mon->box, core), 4);
    boxed = mon->box;
    ZeroMonData(mon);
    BoxMonToMon(&boxed, mon);
    SavePlayerParty();
    ZeroPlayerPartyMons();
    LoadPlayerParty();
    mon = &gParties[B_TRAINER_PLAYER][0];
    EXPECT_EQ(AscCore_Uses(&mon->box, core), 4);
    Done();
}

TEST("F055: at 10 uses an on-tree Core is mastered at battle end by the F050 rules")
{
    struct Pokemon *mon = Setup(SPECIES_CHARMANDER, 10);
    u32 core = AscCore_FromItem(ITEM_TM_FLAMETHROWER);
    u32 pips = Ascension_GetBranchPips(mon, 0);
    Wear(mon, ITEM_TM_FLAMETHROWER);
    Use(MOVE_FLAMETHROWER, ASC_CORE_MASTERY_USES - 1);
    Ascension_ProgressionBattleEnd();
    EXPECT(!AscCore_IsMastered(&mon->box, core));
    Use(MOVE_FLAMETHROWER, 1);
    Ascension_ProgressionBattleEnd();
    EXPECT(AscCore_IsMastered(&mon->box, core));
    Wear(mon, ITEM_NONE);
    EXPECT(ListHas(mon, MOVE_FLAMETHROWER));   // kept without the Core
    EXPECT(!ListHas(mon, MOVE_EMBER));         // it replaced Ember on its branch
    EXPECT_EQ(Ascension_MoveLearnState(mon, MOVE_EMBER), ASC_LEARN_LEARNED);
    EXPECT_EQ(Ascension_GetBranchPips(mon, 0), pips);
    Done();
}

TEST("F055: an off-tree Core mastered stays on the list, with no limit of two")
{
    static const u16 cores[] = {ITEM_TM_DIG, ITEM_TM_TOXIC, ITEM_TM_BRICK_BREAK};
    struct Pokemon *mon = Setup(SPECIES_CHARMANDER, 10);
    u32 i;
    for (i = 0; i < ARRAY_COUNT(cores); i++)
    {
        u16 move = AscCore_Move(AscCore_FromItem(cores[i]));
        Wear(mon, cores[i]);
        Use(move, ASC_CORE_MASTERY_USES);
        Ascension_ProgressionBattleEnd();
        EXPECT(AscCore_IsMastered(&mon->box, AscCore_FromItem(cores[i])));
    }
    Wear(mon, ITEM_NONE);
    for (i = 0; i < ARRAY_COUNT(cores); i++)
        EXPECT(ListHas(mon, AscCore_Move(AscCore_FromItem(cores[i]))));
    Done();
}

TEST("F055: a Pokémon keeps progress on its last four Cores; a fifth replaces the oldest")
{
    static const u16 cores[] = {ITEM_TM_DIG, ITEM_TM_TOXIC, ITEM_TM_BRICK_BREAK, ITEM_TM_PROTECT, ITEM_TM_REST};
    struct Pokemon *mon = Setup(SPECIES_CHARMANDER, 10);
    u32 i;
    for (i = 0; i < ARRAY_COUNT(cores); i++)
    {
        Wear(mon, cores[i]);
        Use(AscCore_Move(AscCore_FromItem(cores[i])), 2);
    }
    EXPECT_EQ(AscCore_Uses(&mon->box, AscCore_FromItem(ITEM_TM_DIG)), 0);   // the oldest went
    for (i = 1; i < ARRAY_COUNT(cores); i++)
        EXPECT_EQ(AscCore_Uses(&mon->box, AscCore_FromItem(cores[i])), 2);
    Done();
}

TEST("F055: progress belongs to each Pokémon, not to the Core")
{
    struct Pokemon *a = Setup(SPECIES_CHARMANDER, 10), *b = &gParties[B_TRAINER_PLAYER][1];
    u32 core = AscCore_FromItem(ITEM_TM_FLAMETHROWER);
    CreateMon(b, SPECIES_CHARMANDER, 10, 0x87654321, OTID_STRUCT_PRESET(0));
    gPartiesCount[B_TRAINER_PLAYER] = 2;
    Wear(a, ITEM_TM_FLAMETHROWER);
    Use(MOVE_FLAMETHROWER, 4);
    Wear(a, ITEM_NONE);
    Wear(b, ITEM_TM_FLAMETHROWER);
    Ascension_CountMoveUse(1, MOVE_FLAMETHROWER);
    EXPECT_EQ(AscCore_Uses(&a->box, core), 4);
    EXPECT_EQ(AscCore_Uses(&b->box, core), 1);
    Done();
}

TEST("F055: the table waits while the old 10th box still holds Pokémon")
{
    struct Pokemon *mon = Setup(SPECIES_CHARMANDER, 10);
    {
        struct Pokemon temp;
        CreateMon(&temp, SPECIES_BULBASAUR, 5, 0, OTID_STRUCT_PRESET(0));
        gPokemonStoragePtr->ascRetiredBox[0] = temp.box;
    }
    EXPECT(!AscCore_TableReady());
    Wear(mon, ITEM_TM_FLAMETHROWER);
    EXPECT(ListHas(mon, MOVE_FLAMETHROWER));   // still lends
    Use(MOVE_FLAMETHROWER, 2);
    EXPECT_EQ(GetBoxMonData(&gPokemonStoragePtr->ascRetiredBox[0], MON_DATA_SPECIES), SPECIES_BULBASAUR);   // untouched
    ZeroBoxMonData(&gPokemonStoragePtr->ascRetiredBox[0]);
    EXPECT(AscCore_TableReady());
    EXPECT(FlagGet(FLAG_ASCENSION_F055_CORES));
    EXPECT_EQ(Ascension_PcRehomeRetiredBox(), 0);   // F053's rehoming no longer reads the table as Pokémon
    Done();
}

TEST("F055: entries of Pokémon that are gone are cleared on load")
{
    struct Pokemon *mon = Setup(SPECIES_CHARMANDER, 10);
    u32 core = AscCore_FromItem(ITEM_TM_FLAMETHROWER);
    struct BoxPokemon copy;
    Wear(mon, ITEM_TM_FLAMETHROWER);
    Use(MOVE_FLAMETHROWER, 3);
    copy = mon->box;
    ZeroPlayerPartyMons();   // released
    AscCore_OnLoad();
    EXPECT_EQ(AscCore_Uses(&copy, core), 0);
    Done();
}
