// Pokémon Ascension F039b (D073, D075): Steven's gifts and the two Lati.
// - Route 120: Steven gives the starter line's Mega Stone(s) (both, for a line with X and Y).
// - Southern Island: Latios or Latias, picked from Birch's questions, joins holding its stone; the
//   other one starts roaming. Mom gives the other one's stone after the Hall of Fame (as ORAS).
#include "global.h"
#include "ascension_lati.h"
#include "ascension_progression.h"
#include "ascension_starters.h"
#include "event_data.h"
#include "item.h"
#include "pokemon.h"
#include "roamer.h"
#include "script.h"
#include "constants/form_change_types.h"
#include "constants/items.h"
#include "constants/species.h"

#define LINE_MAX 8

// Latias (the defensive one) if the storm answer was Defense or the map answer was "keep it safe".
bool32 Ascension_IslandLatiIsLatias(u32 answers)
{
    if (!(answers & ASC_STARTER_ANSWERED))
        return FALSE;
    return (answers & 3) == ASC_ROLE_DEFENCE || ((answers >> 2) & 3) == ASC_STARTER_BULK;
}

// Collects the species of `species`'s evolution line from it onwards (it first).
static u32 CollectLine(u32 species, u16 *line, u32 count)
{
    u32 start = count, i, j;
    if (count >= LINE_MAX)
        return count;
    line[count++] = species;
    for (i = start; i < count && count < LINE_MAX; i++)
    {
        const struct Evolution *evos = GetSpeciesEvolutions(line[i]);
        if (evos == NULL)
            continue;
        for (j = 0; evos[j].method != EVOLUTIONS_END && count < LINE_MAX; j++)
        {
            u32 target = evos[j].targetSpecies, k;
            bool32 seen = FALSE;
            if (target == SPECIES_NONE || gSpeciesInfo[target].isMegaEvolution)
                continue;
            for (k = 0; k < count; k++)
                seen |= (line[k] == target);
            if (!seen)
                line[count++] = target;
        }
    }
    return count;
}

// The `which`th Mega Stone used by any Pokémon in `species`'s line from it onwards.
u32 Ascension_StarterLineMegaStone(u32 species, u32 which)
{
    u16 line[LINE_MAX];
    u32 count = CollectLine(species, line, 0), i, j, n = 0;
    for (i = 0; i < count; i++)
    {
        const struct FormChange *changes = GetSpeciesFormChanges(line[i]);
        if (changes == NULL)
            continue;
        for (j = 0; changes[j].method != FORM_CHANGE_TERMINATOR; j++)
            if (changes[j].method == FORM_CHANGE_BATTLE_MEGA_EVOLUTION_ITEM && n++ == which)
                return changes[j].param1;
    }
    return ITEM_NONE;
}

// callnative: sets VAR_ROAMER_POKEMON (Emerald's meaning: 0 = Latios on the island, Latias roams).
void Ascension_SetIslandLati(struct ScriptContext *ctx)
{
    VarSet(VAR_ROAMER_POKEMON, Ascension_IslandLatiIsLatias(VarGet(VAR_ASCENSION_STARTER_ANSWERS)) ? 1 : 0);
}

// callnative: VAR_0x800B picks which (giveitem uses VAR_0x8004); VAR_RESULT is the starter line's stone, or ITEM_NONE.
void Ascension_GetStarterMegaStone(struct ScriptContext *ctx)
{
    u32 species = Ascension_StarterForSlot(VarGet(VAR_STARTER_MON), VarGet(VAR_ASCENSION_STARTER_ANSWERS));
    gSpecialVar_Result = Ascension_StarterLineMegaStone(species, gSpecialVar_0x800B);
}

// callnative, for the dev checkpoints: adds the starter line's stones, as Steven gives them.
void Ascension_AddStarterMegaStones(struct ScriptContext *ctx)
{
    u32 species = Ascension_StarterForSlot(VarGet(VAR_STARTER_MON), VarGet(VAR_ASCENSION_STARTER_ANSWERS));
    u32 which, stone;
    for (which = 0; (stone = Ascension_StarterLineMegaStone(species, which)) != ITEM_NONE; which++)
        AddBagItem(stone, 1);
}

// callnative: VAR_RESULT is the stone of the Lati that did not join.
void Ascension_GetOtherLatiStone(struct ScriptContext *ctx)
{
    gSpecialVar_Result = VarGet(VAR_ROAMER_POKEMON) == 0 ? ITEM_LATIASITE : ITEM_LATIOSITE;
}

// callnative: the Lati that did not join starts roaming (once).
void Ascension_StartOtherLatiRoaming(struct ScriptContext *ctx)
{
    if (FlagGet(FLAG_LATIOS_OR_LATIAS_ROAMING))
        return;
    TryAddRoamer(VarGet(VAR_ROAMER_POKEMON) == 0 ? SPECIES_LATIAS : SPECIES_LATIOS, 40);
    FlagSet(FLAG_LATIOS_OR_LATIAS_ROAMING);
}
