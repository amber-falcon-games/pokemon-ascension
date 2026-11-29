#ifndef GUARD_ASCENSION_TALENT_SCREEN_H
#define GUARD_ASCENSION_TALENT_SCREEN_H

#include "main.h"

// Pokémon Ascension F028: the TALENTS screen (party menu, next to SUMMARY).
void Ascension_ShowTalentScreen(struct Pokemon *party, u8 index, u8 maxIndex, MainCallback exitCallback);
void Ascension_ShowTalentScreenBox(struct BoxPokemon *boxMons, u8 index, u8 maxIndex, MainCallback exitCallback);   // the PC
bool32 Ascension_BoxMonHasTalents(struct BoxPokemon *boxMon);

// The screen's model (tested on its own): every node, its role column, tier and grid row.
struct TalentNodeView
{
    u16 id;          // a move or an ability
    u8 isAbility:1;
    u8 reached:1;
    u8 role:2;
    u8 tier:2;
    u8 level;
    u8 branch;       // move nodes: the branch and node index
    u8 node;
    u8 row;          // grid row (0-based, tier labels included)
};
#define TALENT_TIERS 4
#define MAX_TALENT_NODES (8 * 6 + 2)
void AscensionTalents_BuildModel(struct Pokemon *mon, struct TalentNodeView *nodes, u8 *count, u8 *rows, u8 *tierRow);

#endif // GUARD_ASCENSION_TALENT_SCREEN_H
