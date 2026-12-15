// Pokémon Ascension F051 spike (feasibility only, docs/features/F051-acquisition-spike.md).
// Inert unless ASCENSION_GEAR_SPIKE is on, which only tests do.
//
// Move-granting gear: a TM item worn as the Pokémon's gear (today: its held item) lends the TM's move
// in battle while the Pokémon is compatible with it. The borrowed move takes the next free place in
// the battle list after the branches and TM joins: it changes no branch, no fork and no pips, so
// taking the gear off restores the list exactly. Using it in battle trains it (one record per
// Pokémon: the move and its uses). Training survives taking the gear off, boxing and saving; using
// another gear's move starts the record over for that move. At ASC_GEAR_MASTERY_USES uses the move is
// mastered at the end of the battle: it is taught by the normal rules (F050: on the tree it jumps the
// branch, closes earlier nodes and commits the fork; off the tree it joins a global chain), and the
// Pokémon keeps it without the gear. If the rules refuse (grown past, another path, no join room) the
// record stays full and the gear keeps lending the move.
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

#define TRAIN_MOVE(r)       ((r) & 0x7FF)
#define TRAIN_USES(r)       ((r) >> 11)
#define TRAIN_PACK(m, u)    (((m) & 0x7FF) | ((u) << 11))

// The prototype's one tutor requirement: Flamethrower's tutor wants Ember learned.
static const u16 sTutorRequirements[][2] =
{
    {MOVE_FLAMETHROWER, MOVE_EMBER},
};

static u16 GetRecord(struct Pokemon *mon)
{
#if ASCENSION_GEAR_SPIKE_STORAGE
    return mon->box.ascTraining;
#else
    return 0;
#endif
}

static void SetRecord(struct Pokemon *mon, u16 record)
{
#if ASCENSION_GEAR_SPIKE_STORAGE
    mon->box.ascTraining = record;
#endif
}

u16 AscGear_BorrowedMove(struct Pokemon *mon)
{
    u16 item, move;
    if (!ASCENSION_GEAR_SPIKE || !Ascension_UsesTalentTree(mon))
        return MOVE_NONE;
    item = GetMonData(mon, MON_DATA_HELD_ITEM);
    if (GetItemPocket(item) != POCKET_TM_HM)
        return MOVE_NONE;
    move = GetItemTMHMMoveId(item);
    if (move == MOVE_NONE || !CanLearnTeachableMove(GetMonData(mon, MON_DATA_SPECIES), move))
        return MOVE_NONE;
    return move;
}

u32 AscGear_TrainingMove(struct Pokemon *mon)
{
    return TRAIN_MOVE(GetRecord(mon));
}

u32 AscGear_TrainingUses(struct Pokemon *mon)
{
    return TRAIN_USES(GetRecord(mon));
}

void AscGear_CountUse(struct Pokemon *mon, u16 move)
{
    u16 r = GetRecord(mon);
    u32 uses;
    if (!ASCENSION_GEAR_SPIKE || move == MOVE_NONE)
        return;
    uses = (TRAIN_MOVE(r) == move) ? TRAIN_USES(r) : 0;   // another gear's move: start over
    if (uses < ASC_GEAR_MASTERY_USES)
        uses++;
    SetRecord(mon, TRAIN_PACK(move, uses));
}

enum TalentTeachResult AscGear_TryMaster(struct Pokemon *mon, bool32 *mastered)
{
    u16 r = GetRecord(mon);
    enum TalentTeachResult result;
    *mastered = FALSE;
    if (!ASCENSION_GEAR_SPIKE || TRAIN_MOVE(r) == MOVE_NONE || TRAIN_USES(r) < ASC_GEAR_MASTERY_USES)
        return TALENT_TEACH_CANNOT;
    result = Ascension_TeachMove(mon, TRAIN_MOVE(r), TALENT_SLOT_ASK);
    if (result == TALENT_TEACH_JUMPED || result == TALENT_TEACH_JOINED || result == TALENT_TEACH_ALREADY_KNOWN)
    {
        Ascension_MarkHmKnown(mon, TRAIN_MOVE(r));
        SetRecord(mon, 0);
        Ascension_RefreshMoveCache(mon);
        *mastered = TRUE;
    }
    return result;
}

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
