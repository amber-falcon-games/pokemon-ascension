#ifndef GUARD_ASCENSION_TALENT_SCREEN_H
#define GUARD_ASCENSION_TALENT_SCREEN_H

#include "main.h"

// Pokémon Ascension F028: the TALENTS screen (party menu, next to SUMMARY).
void Ascension_ShowTalentScreen(struct Pokemon *party, u8 index, u8 maxIndex, MainCallback exitCallback);
void Ascension_ShowTalentScreenBox(struct BoxPokemon *boxMons, u8 index, u8 maxIndex, MainCallback exitCallback);   // the PC
bool32 Ascension_BoxMonHasTalents(struct BoxPokemon *boxMon);

// The screen's model (tested on its own), F028b (D044): every node on its row (a move line; a fork
// adds a row per option) and column (its step along the line). Role sections start with a row for
// the role's name (roleRow); abilities are one row at the end of their role's section.
enum { TALENT_NODE_REACHED, TALENT_NODE_NEXT, TALENT_NODE_LOCKED, TALENT_NODE_NOT_TAKEN };
struct TalentNodeView
{
    u16 id;          // a move or an ability
    u8 isAbility:1;
    u8 reached:1;
    u8 role:2;
    u8 state:2;      // TALENT_NODE_*
    u8 level;
    u8 branch;       // move nodes: the branch and node index (0xFF for abilities)
    u8 node;
    u8 row;
    u8 col;
    u8 forkFrom;     // a fork option's first node: the column it branches from (else 0xFF)
};
#define MAX_TALENT_NODES 64
void AscensionTalents_BuildModel(struct Pokemon *mon, struct TalentNodeView *nodes, u8 *count, u8 *rows, u8 *roleRow);

#endif // GUARD_ASCENSION_TALENT_SCREEN_H
