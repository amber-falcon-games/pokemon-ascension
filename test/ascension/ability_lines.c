#include "global.h"
#include "test/test.h"
#include "ascension_moves.h"
#include "ascension_progression.h"
#include "pokemon.h"
#include "constants/abilities.h"
#include "constants/moves.h"
#include "constants/species.h"

// Pokémon Ascension F066 (D116): a hatched Pokémon keeps its inherited ability unless a tree ability
// node grows from it; F065 (D115-3): Egg only nodes and the egg-move lists.
// Machamp's own abilities: Guts, No Guard, Steadfast (hidden).

#define PACK(a, d, t) ((a) | ((d) << 8) | ((t) << 16))
#define ALL_GATES PACK(255, 0, 255)

static const struct TalentNode sNodes[] = {{1, 1, {MOVE_KARATE_CHOP}}};
static const struct TalentNode sEggNodes[] = {{TALENT_LEVEL_EGG, 1, {MOVE_CLOSE_COMBAT}}};
static const struct TalentBranch sBranches[] = {{1, sNodes, ASC_ROLE_ASSAULT}, {1, sEggNodes, ASC_ROLE_ASSAULT}};
// No lines: today's trees (No Guard at Lv 25, Steadfast at Lv 40, both from the first ability's line).
static const struct TalentAbilityNode sPlain[] = {{ABILITY_NO_GUARD, 25, ASC_ROLE_TACTICS, ABILITY_NONE}, {ABILITY_STEADFAST, 40, ASC_ROLE_ASSAULT, ABILITY_NONE}};
// Lines: Guts -> No Guard (Lv 25); No Guard -> Steadfast (Lv 40).
static const struct TalentAbilityNode sLines[] = {{ABILITY_NO_GUARD, 25, ASC_ROLE_TACTICS, ABILITY_GUTS}, {ABILITY_STEADFAST, 40, ASC_ROLE_ASSAULT, ABILITY_NO_GUARD}};
static const struct TalentTree sPlainTree = {2, sBranches, 2, sPlain, 0, NULL};
static const struct TalentTree sLineTree = {2, sBranches, 2, sLines, 0, NULL};

static void UseTree(const struct TalentTree *tree)
{
    gTalentTreeTestOverride[0] = tree;
    gTalentTreeTestSpecies[0] = SPECIES_MACHAMP;
    gAscensionMoveListTestOverride = TRUE;
    gAscensionTalentGatesTestOverride = TRUE;
}

static void StopTree(void)
{
    gTalentTreeTestOverride[0] = NULL;
    gTalentTreeTestSpecies[0] = SPECIES_NONE;
    gAscensionMoveListTestOverride = FALSE;
    gAscensionTalentGatesTestOverride = FALSE;
}

static void MakeMachamp(struct Pokemon *mon, bool32 hatched, u32 abilityNum, u32 affinity)
{
    u32 metLevel = 0;
    CreateMon(mon, SPECIES_MACHAMP, 50, 0, OTID_STRUCT_PRESET(0));
    if (hatched)
        SetMonData(mon, MON_DATA_MET_LEVEL, &metLevel);
    SetMonData(mon, MON_DATA_ABILITY_NUM, &abilityNum);
    SetMonData(mon, MON_DATA_ASC_AFFINITY, &affinity);
}

TEST("Ability lines (F066): a Pokémon that did not hatch starts Guts and takes every unlinked node, as before")
{
    struct Pokemon mon;
    UseTree(&sPlainTree);
    MakeMachamp(&mon, FALSE, 2, 0);
    EXPECT_EQ(GetMonAbility(&mon), ABILITY_GUTS);
    MakeMachamp(&mon, FALSE, 2, PACK(0, 0, 40));
    EXPECT_EQ(GetMonAbility(&mon), ABILITY_NO_GUARD);
    MakeMachamp(&mon, FALSE, 2, ALL_GATES);
    EXPECT_EQ(GetMonAbility(&mon), ABILITY_STEADFAST);
    StopTree();
}

TEST("Ability lines (F066): a hatched Pokémon keeps its inherited ability past unlinked nodes")
{
    struct Pokemon mon;
    UseTree(&sPlainTree);
    MakeMachamp(&mon, TRUE, 2, ALL_GATES);   // inherited the hidden ability
    EXPECT_EQ(GetMonAbility(&mon), ABILITY_STEADFAST);
    MakeMachamp(&mon, TRUE, 1, ALL_GATES);   // inherited No Guard: Steadfast grows from Guts' line only
    EXPECT_EQ(GetMonAbility(&mon), ABILITY_NO_GUARD);
    MakeMachamp(&mon, TRUE, 0, ALL_GATES);   // inherited Guts: the default line
    EXPECT_EQ(GetMonAbility(&mon), ABILITY_STEADFAST);
    StopTree();
}

TEST("Ability lines (F066): a node replaces exactly the ability its line grows from")
{
    struct Pokemon mon;
    UseTree(&sLineTree);
    MakeMachamp(&mon, TRUE, 1, PACK(100, 0, 0));   // inherited No Guard; only Assault: Steadfast grows from it
    EXPECT_EQ(GetMonAbility(&mon), ABILITY_STEADFAST);
    MakeMachamp(&mon, TRUE, 2, ALL_GATES);         // inherited Steadfast: no line from it
    EXPECT_EQ(GetMonAbility(&mon), ABILITY_STEADFAST);
    MakeMachamp(&mon, FALSE, 0, PACK(100, 0, 0));  // Guts, no Tactics: No Guard locked, so no Steadfast
    EXPECT_EQ(GetMonAbility(&mon), ABILITY_GUTS);
    MakeMachamp(&mon, FALSE, 0, ALL_GATES);        // Guts -> No Guard -> Steadfast
    EXPECT_EQ(GetMonAbility(&mon), ABILITY_STEADFAST);
    StopTree();
}

TEST("Ability lines (F066): the nodes it grew through are reported for the talent screen")
{
    struct Pokemon mon;
    struct AscGate gate;
    u32 taken;
    UseTree(&sPlainTree);
    MakeMachamp(&mon, TRUE, 2, ALL_GATES);
    Ascension_MonGate(&mon, &gate);
    EXPECT_EQ(Ascension_TalentAbilityWalk(&mon, &gate, &taken), ABILITY_STEADFAST);
    EXPECT_EQ(taken, 0);
    MakeMachamp(&mon, FALSE, 0, ALL_GATES);
    Ascension_MonGate(&mon, &gate);
    Ascension_TalentAbilityWalk(&mon, &gate, &taken);
    EXPECT_EQ(taken, 3);
    StopTree();
}

TEST("Egg only (F065): no level reaches an Egg only node; hatching with its move does")
{
    struct Pokemon mon;
    UseTree(&sPlainTree);
    MakeMachamp(&mon, TRUE, 0, ALL_GATES);
    SetMonData(&mon, MON_DATA_LEVEL, &(u32){100});
    EXPECT_EQ(Ascension_BranchCurrentNode(&mon, 0), 0);
    EXPECT_EQ(Ascension_BranchCurrentNode(&mon, 1), -1);
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_CLOSE_COMBAT, TALENT_SLOT_ASK), TALENT_TEACH_JUMPED);
    EXPECT_EQ(Ascension_BranchCurrentNode(&mon, 1), 0);
    StopTree();
}

TEST("Egg moves (F065): a species the editor did not change keeps its upstream egg moves")
{
    gAscensionMoveListTestOverride = TRUE;
    EXPECT(GetSpeciesEggMoves(SPECIES_PONYTA) == gSpeciesInfo[SPECIES_PONYTA].eggMoveLearnset);
    EXPECT(Ascension_EggMoves(SPECIES_PONYTA) == NULL);
    gAscensionMoveListTestOverride = FALSE;
    EXPECT(Ascension_EggMoves(SPECIES_PONYTA) == NULL);
}
