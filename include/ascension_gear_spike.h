#ifndef GUARD_ASCENSION_GEAR_SPIKE_H
#define GUARD_ASCENSION_GEAR_SPIKE_H

// Pokémon Ascension F051 spike (feasibility only): move-granting gear with mastery, and tutor
// requirements. Everything here is inert unless ASCENSION_GEAR_SPIKE is on (tests only).
#include "config/ascension.h"

extern bool8 gAscensionGearSpikeTestOverride;

#define ASC_GEAR_SOURCE         (MAX_BATTLE_MOVES + TALENT_MAX_JOINS)   // battle list source of a borrowed move
#define ASC_GEAR_MASTERY_USES   10   // uses of a borrowed move to master it (provisional)

enum AscLearnState
{
    ASC_LEARN_NEVER,     // the Pokémon never had it
    ASC_LEARN_LEARNED,   // it had it (on its tree, even if since upgraded, or joined)
    ASC_LEARN_SKIPPED,   // a direct grant jumped over it (F050): it never learned it
};

enum AscTutorCheck
{
    ASC_TUTOR_OK,
    ASC_TUTOR_MISSING,    // the required move was never learned
    ASC_TUTOR_SKIPPED,    // the required move was jumped over (F050), so it does not count
    ASC_TUTOR_CANT_LEARN, // not compatible with the tutor's move
};

u16 AscGear_BorrowedMove(struct Pokemon *mon);   // MOVE_NONE when no gear lends one
u32 AscGear_TrainingMove(struct Pokemon *mon);
u32 AscGear_TrainingUses(struct Pokemon *mon);
void AscGear_CountUse(struct Pokemon *mon, u16 move);
enum TalentTeachResult AscGear_TryMaster(struct Pokemon *mon, bool32 *mastered);
u32 AscGear_ExtraTrackedMoves(u32 species, u16 *out, u32 n, u32 max);
enum AscLearnState Ascension_MoveLearnState(struct Pokemon *mon, u16 move);
u16 AscTutor_RequiredMove(u16 move);
enum AscTutorCheck AscTutor_Check(struct Pokemon *mon, u16 move, u16 *required);

#endif // GUARD_ASCENSION_GEAR_SPIKE_H
