#ifndef GUARD_ASCENSION_DEBUG_GIVE_H
#define GUARD_ASCENSION_DEBUG_GIVE_H

// Pokémon Ascension F037 (D051-5): debug give tools (Find item, Mega kit).
bool32 Ascension_DebugTextContains(const u8 *text, const u8 *part);   // ignoring case

// F063: Find egg and Role points (script natives; ctx unused, the list choice in VAR_RESULT).
struct ScriptContext;
void Ascension_DebugEggPickSpecies(struct ScriptContext *ctx);
void Ascension_DebugEggPickAbility(struct ScriptContext *ctx);
void Ascension_DebugEggPickMove(struct ScriptContext *ctx);
void Ascension_DebugEggGive(struct ScriptContext *ctx);
void Ascension_DebugEggSpeciesList(struct ScriptContext *ctx);
void Ascension_DebugEggAbilityList(struct ScriptContext *ctx);
void Ascension_DebugSetFindText(const u8 *text);   // tests: the text typed in the search
void Ascension_DebugRoleStep(struct ScriptContext *ctx);

#endif // GUARD_ASCENSION_DEBUG_GIVE_H
