// Pokémon Ascension F051 spike (feasibility only, docs/features/F051-acquisition-spike.md).
// Inert unless ASCENSION_GEAR_SPIKE is on, which only tests do.
//
// (The spike's move-granting gear became F055 Move Cores: src/ascension_cores.c.)
//
// Tutor requirements: a tutor may require a move the Pokémon learned. A move a direct grant jumped
// over (F050 "skipped") does not count, and the tutor says which.
#include "global.h"
#include "ascension_gear_spike.h"
#include "ascension_moves.h"
#include "event_data.h"
#include "item.h"
#include "party_menu.h"
#include "pokemon.h"
#include "script.h"
#include "string_util.h"
#include "constants/moves.h"

EWRAM_DATA bool8 gAscensionGearSpikeTestOverride = FALSE;

// The prototype's one tutor requirement: Flamethrower's tutor wants Ember learned.
static const u16 sTutorRequirements[][2] =
{
    {MOVE_FLAMETHROWER, MOVE_EMBER},
};

// Moves a tutor requires that are on this species' tree, after the ones its rules already track.
u32 AscGear_ExtraTrackedMoves(u32 species, u16 *out, u32 n, u32 max)
{
    u32 i, b, k, c, j;
    for (i = 0; i < ARRAY_COUNT(sTutorRequirements) && n < max; i++)
    {
        u16 m = sTutorRequirements[i][1];
        bool32 onTree = FALSE;
        for (b = 0; b < Ascension_TalentBranchCount(species) && !onTree; b++)
        {
            const struct TalentBranch *br = &(*ASC_TREE(species)).branches[b];
            for (k = 0; k < br->nodeCount && !onTree; k++)
                for (c = 0; c < br->nodes[k].count; c++)
                    onTree |= (br->nodes[k].moves[c] == m);
        }
        for (j = 0; j < n && out[j] != m; j++)
            ;
        if (onTree && j == n)
            out[n++] = m;
    }
    return n;
}

u16 AscTutor_RequiredMove(u16 move)
{
    u32 i;
    for (i = 0; i < ARRAY_COUNT(sTutorRequirements); i++)
        if (sTutorRequirements[i][0] == move)
            return sTutorRequirements[i][1];
    return MOVE_NONE;
}

enum AscTutorCheck AscTutor_Check(struct Pokemon *mon, u16 move, u16 *required)
{
    u16 need = AscTutor_RequiredMove(move);
    *required = need;
    if (!CanLearnTeachableMove(GetMonData(mon, MON_DATA_SPECIES), move))
        return ASC_TUTOR_CANT_LEARN;
    if (need == MOVE_NONE || !ASCENSION_GEAR_SPIKE)
        return ASC_TUTOR_OK;
    switch (Ascension_MoveLearnState(mon, need))
    {
    case ASC_LEARN_LEARNED:
        return ASC_TUTOR_OK;
    case ASC_LEARN_SKIPPED:
        return ASC_TUTOR_SKIPPED;
    default:
        return ASC_TUTOR_MISSING;
    }
}
