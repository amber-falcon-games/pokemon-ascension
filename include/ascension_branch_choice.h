#ifndef GUARD_ASCENSION_BRANCH_CHOICE_H
#define GUARD_ASCENSION_BRANCH_CHOICE_H

#include "main.h"

struct TalentGrowth;

// Pokémon Ascension F061 (D113-12b): the branch choice screen. Shows growth's options with a
// comparison against growth->from, the cursor on startOption and `suggested` marked (pass
// growth->count for none). On leaving, gAscBranchChoiceResult holds the chosen option index and
// the game goes to exitCallback. The caller saves the choice.
void Ascension_ShowBranchChoice(struct Pokemon *mon, const struct TalentGrowth *growth, u32 startOption, u32 suggested, MainCallback exitCallback);
extern u8 gAscBranchChoiceResult;

#endif // GUARD_ASCENSION_BRANCH_CHOICE_H
