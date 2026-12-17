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
    AscCore_ResetTable();
    FlagClear(FLAG_ASCENSION_F055_CORES);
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

TEST("F055: the use that fills a Core masters it at once and leaves the message to show")
{
    struct Pokemon *mon = Setup(SPECIES_CHARMANDER, 10);
    u32 core = AscCore_FromItem(ITEM_TM_DIG);
    Wear(mon, ITEM_TM_DIG);
    Use(MOVE_DIG, ASC_CORE_MASTERY_USES - 1);
    EXPECT(!AscCore_IsMastered(&mon->box, core));
    EXPECT_EQ(Ascension_TakeCoreMastered(0), MOVE_NONE);
    Use(MOVE_DIG, 1);
    EXPECT(AscCore_IsMastered(&mon->box, core));          // no battle end needed
    EXPECT_EQ(Ascension_TakeCoreMastered(0), MOVE_DIG);   // shown once
    EXPECT_EQ(Ascension_TakeCoreMastered(0), MOVE_NONE);
    Done();
}

TEST("F055: a Core cannot lend a move its tree has grown past")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    // Charmander's Ember branch: Ember 4 -> Fire Fang 17 -> Flamethrower 24 -> [Flare Blitz | Inferno] 40.
    struct Pokemon *mon = Setup(SPECIES_CHARMANDER, 45);
    EXPECT(Ascension_TreeHasPassed(mon, MOVE_FLAMETHROWER));
    Wear(mon, ITEM_TM_FLAMETHROWER);
    EXPECT_EQ(AscCore_WornMove(mon, 0), MOVE_NONE);
    EXPECT(!ListHas(mon, MOVE_FLAMETHROWER));
    Use(MOVE_FLAMETHROWER, ASC_CORE_MASTERY_USES);
    EXPECT_EQ(AscCore_Uses(&mon->box, AscCore_FromItem(ITEM_TM_FLAMETHROWER)), 0);
    // Ahead on the tree it still lends (and a Core can jump the branch there).
    mon = Setup(SPECIES_CHARMANDER, 10);
    EXPECT(!Ascension_TreeHasPassed(mon, MOVE_FLAMETHROWER));
    Wear(mon, ITEM_TM_FLAMETHROWER);
    EXPECT(ListHas(mon, MOVE_FLAMETHROWER));
    // Off the tree it is never "passed".
    EXPECT(!Ascension_TreeHasPassed(mon, MOVE_DIG));
    Done();
}

TEST("F055: at 10 uses an on-tree Core is mastered by the F050 rules")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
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

TEST("F055 (D105): a Pokémon trains one Core; it keeps the progress off and on, and a different Core replaces it")
{
    struct Pokemon *mon = Setup(SPECIES_CHARMANDER, 10);
    u32 dig = AscCore_FromItem(ITEM_TM_DIG), toxic = AscCore_FromItem(ITEM_TM_TOXIC), uses = 0;
    Wear(mon, ITEM_TM_DIG);
    Use(MOVE_DIG, 6);
    Wear(mon, ITEM_NONE);                       // off ...
    EXPECT_EQ(AscCore_Training(&mon->box, &uses), dig);
    EXPECT_EQ(uses, 6);
    Wear(mon, ITEM_TM_TOXIC);                   // ... a different Core worn but not used: still Dig
    EXPECT_EQ(AscCore_Uses(&mon->box, dig), 6);
    Wear(mon, ITEM_TM_DIG);                     // ... and on again
    Use(MOVE_DIG, 1);
    EXPECT_EQ(AscCore_Uses(&mon->box, dig), 7);
    Wear(mon, ITEM_TM_TOXIC);                   // the first use of another Core replaces it
    Use(MOVE_TOXIC, 1);
    EXPECT_EQ(AscCore_Uses(&mon->box, dig), 0);
    EXPECT_EQ(AscCore_Training(&mon->box, &uses), toxic);
    EXPECT_EQ(uses, 1);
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

TEST("F055: the table leaves PC box names, wallpapers and fusions where older saves keep them")
{
    u8 name0 = 0xA1, wall = 7;
    u32 personality = 0xCAFEF00D;
    gPokemonStoragePtr->boxNames[0][0] = name0;
    gPokemonStoragePtr->boxWallpapers[3] = wall;
    SetMonData(&gPokemonStoragePtr->fusions[0], MON_DATA_PERSONALITY, &personality);
    FlagClear(FLAG_ASCENSION_F055_CORES);
    AscCore_ResetTable();
    EXPECT_EQ(gPokemonStoragePtr->boxNames[0][0], name0);
    EXPECT_EQ(gPokemonStoragePtr->boxWallpapers[3], wall);
    EXPECT_EQ(GetMonData(&gPokemonStoragePtr->fusions[0], MON_DATA_PERSONALITY), personality);
    EXPECT_EQ(offsetof(struct PokemonStorage, boxNames), 0x8344);
    EXPECT_EQ(offsetof(struct PokemonStorage, ascCoresTail),
              offsetof(struct PokemonStorage, fusions) + sizeof(gPokemonStoragePtr->fusions));   // the rest goes after
}

TEST("F055: a Core mastered off the tree is taught by the new tree when evolving puts it there")
{
    // Every evolution pair and Core where the move is off the pre-evolution's tree and on the
    // evolution's: mastered before evolving, it is still on the list after (Abra's Psychic, Kadabra).
    u32 species, core, checked = 0;
    for (species = 1; species < NUM_SPECIES && checked < 25; species++)
    {
        u32 pre = GetSpeciesPreEvolution(species);
        if (pre == SPECIES_NONE || Ascension_TalentBranchCount(pre) == 0 || Ascension_TalentBranchCount(species) == 0)
            continue;
        for (core = 1; core <= NUM_TECHNICAL_MACHINES; core++)
        {
            u16 move = AscCore_Move(core);
            struct Pokemon *mon;
            u32 to = species;
            if (!CanLearnTeachableMove(pre, move) || !CanLearnTeachableMove(species, move)
             || AscCore_OnTree(pre, move) || !AscCore_OnTree(species, move))
                continue;
            mon = Setup(pre, 20);
            Wear(mon, AscCore_Item(core));
            Use(move, ASC_CORE_MASTERY_USES);
            Ascension_ProgressionBattleEnd();
            Wear(mon, ITEM_NONE);
            if (!ListHas(mon, move))
                continue;   // a gate kept it off the list before evolving: nothing to keep
            SetMonData(mon, MON_DATA_SPECIES, &to);
            Ascension_OnEvolveEx(mon, pre, FALSE);
            {
                // F050, as for a TM: a fork taken the other way, or a branch already grown past the
                // move to its upgrade, refuses it (Pichu's Protect, Abra's Reflect).
                u32 res = Ascension_TeachMove(mon, move, TALENT_SLOT_ASK);
                if (res == TALENT_TEACH_OTHER_PATH || res == TALENT_TEACH_GROWN_PAST)
                    continue;
                EXPECT_EQ(res, TALENT_TEACH_ALREADY_KNOWN);   // AscCore_OnEvolve already taught it
            }
            EXPECT(ListHas(mon, move));
            checked++;
        }
    }
    EXPECT_GT(checked, 0);
    Done();
}

TEST("F064: a Core's fit for the party screen: able, can't learn, or learned")
{
    struct Pokemon *mon = Setup(SPECIES_CHARMANDER, 10);
    u32 dig = AscCore_FromItem(ITEM_TM_DIG);
    EXPECT_EQ(AscCore_Fit(mon, dig), ASC_CORE_FIT_ABLE);
    EXPECT_EQ(AscCore_Fit(mon, AscCore_FromItem(ITEM_TM_THUNDERBOLT)), ASC_CORE_FIT_CANT);   // not on Charmander's list
    Wear(mon, ITEM_TM_DIG);
    Use(MOVE_DIG, ASC_CORE_MASTERY_USES);
    EXPECT_EQ(AscCore_Fit(mon, dig), ASC_CORE_FIT_MASTERED);
    Done();
}
