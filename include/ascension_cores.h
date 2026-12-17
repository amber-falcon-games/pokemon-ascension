#ifndef GUARD_ASCENSION_CORES_H
#define GUARD_ASCENSION_CORES_H

// Pokémon Ascension F055 (D102, D103): Move Cores. A Core ("Flamethrower Core", the old TM item) is worn
// in a gear slot. While worn by a compatible Pokémon its move is on the battle list; each battle use
// trains it, and at ASC_CORE_MASTERY_USES the Pokémon masters it at the end of the battle: on its tree
// the branch jumps to it (F050), off its tree it stays on the list for good (D099-2). Progress belongs
// to the Pokémon (FF9-style): taking the Core off keeps it.
//
// Storage: a table keyed by personality in PokemonStorage (it shares the old 10th box's bytes, F053),
// one entry per Pokémon that has trained a Core: a mastered bit per Core and the last
// ASC_CORE_RECORDS Cores in training.

#include "ascension_moves.h"
#include "item.h"
#include "pokemon_storage_system.h"   // struct AscCoreEntry, ASC_CORE_ENTRIES

#define ASC_CORE_MASTERY_USES   10   // D103 MC1, "for now"
extern u8 gAscCoreMasteryUsesTestOverride;   // tests only: 0 = ASC_CORE_MASTERY_USES
#define ASC_CORE_RECORDS        1    // D105 (option C): the one Core a Pokémon is training; the entry has room for 4

// Battle list sources (Ascension_BuildTalentList): after the branches and the joined chains.
#define ASC_CORE_SOURCE_WORN        (MAX_BATTLE_MOVES + TALENT_MAX_JOINS)   // + gear slot (0 or 1)
#define ASC_CORE_SOURCE_MASTERED    (ASC_CORE_SOURCE_WORN + 2)              // + Core index - 1
#define ASC_CORE_LIST_EXTRA         (2 + NUM_TECHNICAL_MACHINES)

u32 AscCore_FromItem(u16 item);   // 1..NUM_TECHNICAL_MACHINES, 0 when the item is not a Core
u16 AscCore_Item(u32 core);
u16 AscCore_Move(u32 core);

bool32 AscCore_TableReady(void);
void AscCore_OnLoad(void);
void AscCore_ResetTable(void);

bool32 AscCore_IsMastered(struct BoxPokemon *boxMon, u32 core);
u32 AscCore_Uses(struct BoxPokemon *boxMon, u32 core);   // ASC_CORE_MASTERY_USES once mastered

// The move a worn Core lends (MOVE_NONE if none, not compatible, or not a talent-tree Pokémon).
u16 AscCore_WornMove(struct Pokemon *mon, u32 slot);
void AscCore_OnEvolve(struct Pokemon *mon, u32 oldSpecies);   // mastered moves the new tree has
void AscCore_MasteredOffTree(struct Pokemon *mon, u16 out[NUM_TECHNICAL_MACHINES]);   // on the list without the Core
bool32 AscCore_OnTree(u32 species, u16 move);
// F064 (owner playtest): whether a Pokémon could train this Core, for the party menu (like a TM's
// ABLE / NOT ABLE) and to refuse giving a Core it could never use.
enum AscCoreFit { ASC_CORE_FIT_ABLE, ASC_CORE_FIT_CANT, ASC_CORE_FIT_MASTERED };
enum AscCoreFit AscCore_Fit(struct Pokemon *mon, u32 core);

u32 AscCore_Training(struct BoxPokemon *boxMon, u32 *uses);   // the Core in training (0 if none), with its uses
u16 AscCore_CountUse(struct Pokemon *mon, u32 slot);   // the move, if this use mastered it
u32 AscCore_TryMasterAll(struct Pokemon *mon);   // at battle end: Cores full but not yet mastered

#endif // GUARD_ASCENSION_CORES_H
