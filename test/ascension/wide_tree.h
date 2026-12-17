#ifndef GUARD_TEST_ASCENSION_WIDE_TREE_H
#define GUARD_TEST_ASCENSION_WIDE_TREE_H

// Pokémon Ascension F049 (D096-1): the battle list holds 32 moves, and no game tree has more than
// 8 branches yet, so a list only fills up in tests. UseWideTree gives a species its real tree
// padded with one-node filler branches (Lv 1 status moves no test teaches) up to `branches`.
// Up to ASC_TREE_TEST_OVERRIDES species at a time (`which` picks the override); StopWideTrees ends it.

#include "ascension_moves.h"
#include "ascension_progression.h"
#include "constants/moves.h"

static const u16 sWideFillerMoves[MAX_BATTLE_MOVES] =
{
    MOVE_SPLASH, MOVE_CELEBRATE, MOVE_HOLD_HANDS, MOVE_HAPPY_HOUR, MOVE_TEETER_DANCE, MOVE_FORESIGHT,
    MOVE_ODOR_SLEUTH, MOVE_MIRACLE_EYE, MOVE_LOCK_ON, MOVE_MIND_READER, MOVE_SKETCH, MOVE_TRANSFORM,
    MOVE_MIMIC, MOVE_CONVERSION, MOVE_CONVERSION_2, MOVE_SPITE, MOVE_GRUDGE, MOVE_MEMENTO,
    MOVE_HEAL_BELL, MOVE_AROMATHERAPY, MOVE_REFRESH, MOVE_CAMOUFLAGE, MOVE_BESTOW, MOVE_AFTER_YOU,
    MOVE_QUASH, MOVE_ALLY_SWITCH, MOVE_ENTRAINMENT, MOVE_SIMPLE_BEAM, MOVE_WORRY_SEED, MOVE_GASTRO_ACID,
    MOVE_POWER_TRICK, MOVE_LUCKY_CHANT,
};

struct WideTree
{
    struct TalentTree tree;
    struct TalentBranch branches[MAX_BATTLE_MOVES];
    struct TalentNode nodes[MAX_BATTLE_MOVES];
};

static EWRAM_DATA struct WideTree sWideTrees[ASC_TREE_TEST_OVERRIDES] = {0};

static inline void UseWideTree(u32 which, u32 species, u32 branches)
{
    const struct TalentTree *real = &gTalentTrees[species];
    if (gTalentTreeTestVersion != 0 && Ascension_OldTalentTree(species, gTalentTreeTestVersion) != NULL)
        real = Ascension_OldTalentTree(species, gTalentTreeTestVersion);   // F062b: a pinned tree version
    struct WideTree *w = &sWideTrees[which];
    u32 b;
    w->tree = *real;
    for (b = 0; b < real->branchCount && b < branches; b++)
        w->branches[b] = real->branches[b];
    for (; b < branches; b++)
    {
        w->nodes[b] = (struct TalentNode) {1, 1, {sWideFillerMoves[b]}};
        w->branches[b] = (struct TalentBranch) {1, &w->nodes[b], ASC_ROLE_TACTICS};
    }
    w->tree.branchCount = branches;
    w->tree.branches = w->branches;
    gTalentTreeTestOverride[which] = &w->tree;
    gTalentTreeTestSpecies[which] = species;
}

static inline void StopWideTrees(void)
{
    u32 i;
    for (i = 0; i < ASC_TREE_TEST_OVERRIDES; i++)
    {
        gTalentTreeTestOverride[i] = NULL;
        gTalentTreeTestSpecies[i] = SPECIES_NONE;
    }
}

#endif // GUARD_TEST_ASCENSION_WIDE_TREE_H
