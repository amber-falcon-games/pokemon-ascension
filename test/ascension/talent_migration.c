#include "global.h"
#include "test/test.h"
#include "ascension_moves.h"
#include "ascension_gear_spike.h"
#include "ascension_progression.h"
#include "event_data.h"
#include "pokemon.h"
#include "constants/moves.h"
#include "constants/species.h"

// Pokémon Ascension F058 (D109): when a species' talent tree changes between versions, a loaded save's
// Pokémon are remapped automatically, without asking: the same move first, then the closest match,
// and only as a last resort a branch "pulled back" to what its gates reach today.
// Each test gives Charmander a "new" tree (the test override) and remaps from an "old" one.

static bool32 ListHas(struct Pokemon *mon, u16 move)
{
    u16 list[MAX_BATTLE_MOVES];
    u32 i, count = Ascension_BuildTalentList(mon, list, NULL);
    for (i = 0; i < count; i++)
        if (list[i] == move)
            return TRUE;
    return FALSE;
}

static void UseTree(const struct TalentTree *tree)
{
    gTalentTreeTestOverride[0] = tree;
    gTalentTreeTestSpecies[0] = SPECIES_CHARMANDER;
}

static void Setup(struct Pokemon *mon, const struct TalentTree *oldTree, u32 level, bool32 gates)
{
    gAscensionMoveListTestOverride = TRUE;
    gAscensionTalentGatesTestOverride = gates;
    UseTree(oldTree);
    CreateMon(mon, SPECIES_CHARMANDER, level, 0, OTID_STRUCT_PRESET(0));
}

static void SetLevel(struct Pokemon *mon, u32 level)
{
    u32 exp = gExperienceTables[gSpeciesInfo[GetMonData(mon, MON_DATA_SPECIES)].growthRate][level];
    SetMonData(mon, MON_DATA_EXP, &exp);
    CalculateMonStats(mon);
}

static void Done(void)
{
    gTalentTreeTestOverride[0] = gTalentTreeTestOverride[1] = NULL;
    gAscensionMoveListTestOverride = FALSE;
    gAscensionTalentGatesTestOverride = FALSE;
}

// 1. The same move, on another branch and later in it: kept (a jump holds the node).
static const struct TalentNode sA_OldEmber[] = {{4, 1, {MOVE_EMBER}}, {20, 1, {MOVE_FLAMETHROWER}}};
static const struct TalentNode sA_OldScratch[] = {{1, 1, {MOVE_SCRATCH}}};
static const struct TalentBranch sA_OldBranches[] =
{
    {ARRAY_COUNT(sA_OldEmber), sA_OldEmber, ASC_ROLE_ASSAULT},
    {ARRAY_COUNT(sA_OldScratch), sA_OldScratch, ASC_ROLE_ASSAULT},
};
static const struct TalentTree sA_Old = {ARRAY_COUNT(sA_OldBranches), sA_OldBranches, 0, NULL, 0, NULL};
static const struct TalentNode sA_NewEmber[] = {{4, 1, {MOVE_EMBER}}, {17, 1, {MOVE_FIRE_FANG}}, {30, 1, {MOVE_FLAMETHROWER}}};
static const struct TalentBranch sA_NewBranches[] =
{
    {ARRAY_COUNT(sA_OldScratch), sA_OldScratch, ASC_ROLE_ASSAULT},
    {ARRAY_COUNT(sA_NewEmber), sA_NewEmber, ASC_ROLE_ASSAULT},
};
static const struct TalentTree sA_New = {ARRAY_COUNT(sA_NewBranches), sA_NewBranches, 0, NULL, 0, NULL};

TEST("Talent migration (F058): a move still on the tree is kept, even on another branch and further along it")
{
    struct Pokemon mon;
    Setup(&mon, &sA_Old, 25, FALSE);
    EXPECT(ListHas(&mon, MOVE_FLAMETHROWER));
    UseTree(&sA_New);
    Ascension_RemapTalents(&mon, &sA_Old);
    EXPECT(ListHas(&mon, MOVE_FLAMETHROWER));   // Lv 30 on the new tree: held where it was
    EXPECT(ListHas(&mon, MOVE_SCRATCH));
    EXPECT(!ListHas(&mon, MOVE_FIRE_FANG));
    EXPECT(!ListHas(&mon, MOVE_EMBER));
    EXPECT_EQ(Ascension_BranchCurrentNode(&mon, 1), 2);
    EXPECT_EQ(Ascension_BranchCurrentNode(&mon, 0), 0);
    Done();
}

// 2. A fork whose options were reordered: the same option stays chosen.
static const struct TalentNode sB_Old[] = {{4, 1, {MOVE_EMBER}}, {40, 2, {MOVE_FLARE_BLITZ, MOVE_INFERNO}}};
static const struct TalentBranch sB_OldBranches[] = {{ARRAY_COUNT(sB_Old), sB_Old, ASC_ROLE_ASSAULT}};
static const struct TalentTree sB_OldTree = {1, sB_OldBranches, 0, NULL, 0, NULL};
static const struct TalentNode sB_New[] = {{4, 1, {MOVE_EMBER}}, {40, 3, {MOVE_INFERNO, MOVE_OVERHEAT, MOVE_FLARE_BLITZ}}};
static const struct TalentBranch sB_NewBranches[] = {{ARRAY_COUNT(sB_New), sB_New, ASC_ROLE_ASSAULT}};
static const struct TalentTree sB_NewTree = {1, sB_NewBranches, 0, NULL, 0, NULL};

TEST("Talent migration (F058): a fork keeps the option the Pokémon took when the options are reordered")
{
    struct Pokemon mon;
    Setup(&mon, &sB_OldTree, 45, FALSE);
    Ascension_SetTalentChoice(&mon, 0, 1);   // Inferno
    EXPECT(ListHas(&mon, MOVE_INFERNO));
    UseTree(&sB_NewTree);
    Ascension_RemapTalents(&mon, &sB_OldTree);
    EXPECT_EQ(Ascension_GetTalentChoice(&mon, 0), 0);
    EXPECT(ListHas(&mon, MOVE_INFERNO));
    EXPECT(!ListHas(&mon, MOVE_FLARE_BLITZ));
    EXPECT(!ListHas(&mon, MOVE_OVERHEAT));
    Done();
}

// 3. The current move was removed: the closest match is the furthest move it had that is still there.
static const struct TalentNode sC_New[] = {{4, 1, {MOVE_EMBER}}, {30, 1, {MOVE_HEAT_WAVE}}};
static const struct TalentBranch sC_NewBranches[] =
{
    {ARRAY_COUNT(sA_OldScratch), sA_OldScratch, ASC_ROLE_ASSAULT},
    {ARRAY_COUNT(sC_New), sC_New, ASC_ROLE_ASSAULT},
};
static const struct TalentTree sC_NewTree = {ARRAY_COUNT(sC_NewBranches), sC_NewBranches, 0, NULL, 0, NULL};

TEST("Talent migration (F058): a removed move falls back to the closest earlier move; the next level carries on")
{
    struct Pokemon mon;
    Setup(&mon, &sA_Old, 25, FALSE);
    UseTree(&sC_NewTree);
    Ascension_RemapTalents(&mon, &sA_Old);
    EXPECT(!ListHas(&mon, MOVE_FLAMETHROWER));
    EXPECT(ListHas(&mon, MOVE_EMBER));
    EXPECT(!ListHas(&mon, MOVE_HEAT_WAVE));
    EXPECT(ListHas(&mon, MOVE_SCRATCH));
    SetLevel(&mon, 30);
    EXPECT(ListHas(&mon, MOVE_HEAT_WAVE));
    Done();
}

// 4. With gates: mastery pips follow the matched branch; a new branch nothing matches is pulled back.
static const struct TalentNode sD_Fire[] = {{5, 1, {MOVE_EMBER}}, {10, 1, {MOVE_FLAME_CHARGE}}, {14, 1, {MOVE_FLAMETHROWER}}};
static const struct TalentBranch sD_OldBranches[] = {{ARRAY_COUNT(sD_Fire), sD_Fire, ASC_ROLE_ASSAULT}};
static const struct TalentTree sD_OldTree = {1, sD_OldBranches, 0, NULL, 0, NULL};
static const struct TalentNode sD_Growl[] = {{1, 1, {MOVE_GROWL}}, {5, 1, {MOVE_LEER}}, {10, 1, {MOVE_SCARY_FACE}}};
static const struct TalentBranch sD_NewBranches[] =
{
    {ARRAY_COUNT(sD_Growl), sD_Growl, ASC_ROLE_TACTICS},
    {ARRAY_COUNT(sD_Fire), sD_Fire, ASC_ROLE_ASSAULT},
};
static const struct TalentTree sD_NewTree = {ARRAY_COUNT(sD_NewBranches), sD_NewBranches, 0, NULL, 0, NULL};

TEST("Talent migration (F058): mastery pips follow the matched branch; an unmatched new branch is pulled back")
{
    struct Pokemon mon;
    Setup(&mon, &sD_OldTree, 20, TRUE);
    Ascension_SetBranchPips(&mon, 0, 3);
    EXPECT(ListHas(&mon, MOVE_FLAMETHROWER));
    UseTree(&sD_NewTree);
    Ascension_RemapTalents(&mon, &sD_OldTree);
    EXPECT_EQ(Ascension_GetBranchPips(&mon, 1), 3);
    EXPECT_EQ(Ascension_GetBranchPips(&mon, 0), 0);
    EXPECT(ListHas(&mon, MOVE_FLAMETHROWER));
    EXPECT(ListHas(&mon, MOVE_GROWL));      // pulled back: no pips yet for Leer
    EXPECT(!ListHas(&mon, MOVE_LEER));
    EXPECT_EQ(Ascension_BranchCurrentNode(&mon, 0), 0);
    Done();
}

// 5. No move in common: a branch with a move of the same type is the closest match (pips carried).
static const struct TalentNode sE_Scratch[] = {{1, 1, {MOVE_SCRATCH}}, {12, 1, {MOVE_SLASH}}};
static const struct TalentBranch sE_OldBranches[] = {{ARRAY_COUNT(sE_Scratch), sE_Scratch, ASC_ROLE_ASSAULT}};
static const struct TalentTree sE_OldTree = {1, sE_OldBranches, 0, NULL, 0, NULL};
static const struct TalentNode sE_Ember[] = {{1, 1, {MOVE_EMBER}}};
static const struct TalentNode sE_Tackle[] = {{1, 1, {MOVE_TACKLE}}, {12, 1, {MOVE_BODY_SLAM}}};
static const struct TalentBranch sE_NewBranches[] =
{
    {ARRAY_COUNT(sE_Ember), sE_Ember, ASC_ROLE_ASSAULT},
    {ARRAY_COUNT(sE_Tackle), sE_Tackle, ASC_ROLE_ASSAULT},
};
static const struct TalentTree sE_NewTree = {ARRAY_COUNT(sE_NewBranches), sE_NewBranches, 0, NULL, 0, NULL};

TEST("Talent migration (F058): with no move in common, a branch of the same type is the closest match")
{
    struct Pokemon mon;
    Setup(&mon, &sE_OldTree, 20, TRUE);
    Ascension_SetBranchPips(&mon, 0, 1);
    EXPECT(ListHas(&mon, MOVE_SLASH));
    UseTree(&sE_NewTree);
    Ascension_RemapTalents(&mon, &sE_OldTree);
    EXPECT_EQ(Ascension_GetBranchPips(&mon, 1), 1);
    EXPECT_EQ(Ascension_GetBranchPips(&mon, 0), 0);
    EXPECT(ListHas(&mon, MOVE_BODY_SLAM));
    EXPECT(ListHas(&mon, MOVE_EMBER));
    EXPECT(!ListHas(&mon, MOVE_SLASH));
    Done();
}

// 6. A move a TM jump skipped stays skipped (by move) after the remap.
static const struct TalentNode sF_Fire[] = {{4, 1, {MOVE_EMBER}}, {17, 1, {MOVE_FIRE_FANG}}, {24, 1, {MOVE_FLAMETHROWER}}};
static const struct TalentNode sF_Wisp[] = {{1, 1, {MOVE_WILL_O_WISP}}};
static const struct TalentNodeRule sF_OldRules[] = {{1, 0, TALENT_RULE_ALL_OPTIONS, 0, 0, 0, {MOVE_FIRE_FANG}}};
static const struct TalentBranch sF_OldBranches[] =
{
    {ARRAY_COUNT(sF_Fire), sF_Fire, ASC_ROLE_ASSAULT},
    {ARRAY_COUNT(sF_Wisp), sF_Wisp, ASC_ROLE_TACTICS},
};
static const struct TalentTree sF_OldTree = {2, sF_OldBranches, 0, NULL, ARRAY_COUNT(sF_OldRules), sF_OldRules};
static const struct TalentNodeRule sF_NewRules[] = {{0, 0, TALENT_RULE_ALL_OPTIONS, 0, 0, 0, {MOVE_FIRE_FANG}}};
static const struct TalentBranch sF_NewBranches[] =
{
    {ARRAY_COUNT(sF_Wisp), sF_Wisp, ASC_ROLE_TACTICS},
    {ARRAY_COUNT(sF_Fire), sF_Fire, ASC_ROLE_ASSAULT},
};
static const struct TalentTree sF_NewTree = {2, sF_NewBranches, 0, NULL, ARRAY_COUNT(sF_NewRules), sF_NewRules};

TEST("Talent migration (F058): a move a TM jump skipped stays skipped; the TM's move is kept")
{
    struct Pokemon mon;
    Setup(&mon, &sF_OldTree, 10, FALSE);
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_FLAMETHROWER, TALENT_SLOT_ASK), TALENT_TEACH_JUMPED);
    EXPECT(!ListHas(&mon, MOVE_WILL_O_WISP));
    UseTree(&sF_NewTree);
    Ascension_RemapTalents(&mon, &sF_OldTree);
    EXPECT(ListHas(&mon, MOVE_FLAMETHROWER));
    EXPECT_EQ(Ascension_MoveLearnState(&mon, MOVE_FIRE_FANG), ASC_LEARN_SKIPPED);
    EXPECT(!ListHas(&mon, MOVE_WILL_O_WISP));
    SetLevel(&mon, 20);   // past Fire Fang's level: still skipped, Will-O-Wisp still locked
    EXPECT(!ListHas(&mon, MOVE_WILL_O_WISP));
    EXPECT(ListHas(&mon, MOVE_FLAMETHROWER));
    Done();
}

// 7. Codex (PR #110): a move a TM jump skipped is not "learned" for the closest match.
static const struct TalentNode sG_Fire[] = {{4, 1, {MOVE_EMBER}}, {17, 1, {MOVE_FIRE_FANG}}};
static const struct TalentBranch sG_NewBranches[] =
{
    {ARRAY_COUNT(sG_Fire), sG_Fire, ASC_ROLE_ASSAULT},
    {ARRAY_COUNT(sF_Wisp), sF_Wisp, ASC_ROLE_TACTICS},
};
static const struct TalentTree sG_NewTree = {2, sG_NewBranches, 0, NULL, ARRAY_COUNT(sF_OldRules), sF_OldRules};

TEST("Talent migration (F058): a removed TM move does not fall back to a move its jump skipped")
{
    struct Pokemon mon;
    Setup(&mon, &sF_OldTree, 10, FALSE);
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_FLAMETHROWER, TALENT_SLOT_ASK), TALENT_TEACH_JUMPED);
    UseTree(&sG_NewTree);   // Flamethrower is gone
    Ascension_RemapTalents(&mon, &sF_OldTree);
    EXPECT(!ListHas(&mon, MOVE_FLAMETHROWER));
    EXPECT(ListHas(&mon, MOVE_EMBER));
    EXPECT(!ListHas(&mon, MOVE_FIRE_FANG));
    EXPECT(!ListHas(&mon, MOVE_WILL_O_WISP));   // needs Fire Fang, which it never learned
    Done();
}

TEST("Talent migration (F058): a save from before tree versions is stamped and left as it is")
{
    struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][0];
    u8 before[ASC_MAX_BRANCHES];
    gAscensionMoveListTestOverride = TRUE;
    CreateMon(mon, SPECIES_CHARMANDER, 30, 0, OTID_STRUCT_PRESET(0));
    Ascension_SetBranchPips(mon, 0, 2);
    memcpy(before, mon->box.ascTalent, sizeof(before));
    VarSet(VAR_ASCENSION_TALENT_VERSION, 0);
    Ascension_MigrateTalentTrees();
    EXPECT_EQ(VarGet(VAR_ASCENSION_TALENT_VERSION), Ascension_TalentTreeVersion());
    EXPECT_EQ(memcmp(before, mon->box.ascTalent, sizeof(before)), 0);
    VarSet(VAR_ASCENSION_TALENT_VERSION, Ascension_TalentTreeVersion() + 1);   // a newer build's save
    Ascension_MigrateTalentTrees();
    EXPECT_EQ(VarGet(VAR_ASCENSION_TALENT_VERSION), Ascension_TalentTreeVersion() + 1);
    EXPECT_EQ(memcmp(before, mon->box.ascTalent, sizeof(before)), 0);
    ZeroMonData(mon);
    Done();
}
