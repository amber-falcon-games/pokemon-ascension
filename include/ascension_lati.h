#ifndef GUARD_ASCENSION_LATI_H
#define GUARD_ASCENSION_LATI_H

// Pokémon Ascension F039b (D073, D075): Steven's gifts and the two Lati.

struct ScriptContext;

bool32 Ascension_IslandLatiIsLatias(u32 answers);           // D075-2, from Birch's questions
u32 Ascension_StarterLineMegaStone(u32 species, u32 which);  // ITEM_NONE past the last one
void Ascension_SetIslandLati(struct ScriptContext *ctx);     // VAR_ROAMER_POKEMON: 0 Latios, 1 Latias
void Ascension_GetStarterMegaStone(struct ScriptContext *ctx);
void Ascension_GetOtherStarterMegaStone(struct ScriptContext *ctx);
void Ascension_AddItemToPC(struct ScriptContext *ctx);
void Ascension_AddStarterMegaStones(struct ScriptContext *ctx);
void Ascension_GetOtherLatiStone(struct ScriptContext *ctx);
void Ascension_StartOtherLatiRoaming(struct ScriptContext *ctx);
void Ascension_StartRoamerEncounter(void);                   // F039c: replaces BattleSetup_StartRoamerBattle
void Ascension_BeginRoamerBattle(struct ScriptContext *ctx);

#endif // GUARD_ASCENSION_LATI_H
