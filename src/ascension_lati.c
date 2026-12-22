// Pokémon Ascension F039b (D073, D075): Steven's gifts and the two Lati.
// - Route 120: Steven gives the starter line's Mega Stone(s) (both, for a line with X and Y).
// - Southern Island: Latios or Latias, picked from Birch's questions, joins holding its stone; the
//   other one starts roaming. Mom gives the other one's stone after the Hall of Fame (as ORAS).
#include "global.h"
#include "ascension_lati.h"
#include "config/ascension.h"
#include "ascension_progression.h"
#include "ascension_starters.h"
#include "battle_setup.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "field_player_avatar.h"
#include "item.h"
#include "pokemon.h"
#include "roamer.h"
#include "script.h"
#include "constants/form_change_types.h"
#include "constants/items.h"
#include "constants/event_object_movement.h"
#include "constants/event_objects.h"
#include "constants/species.h"

#define LINE_MAX 8

// Latias (the defensive one) if the storm answer was bulk (formerly Defense) or the map answer was "keep it safe".
bool32 Ascension_IslandLatiIsLatias(u32 answers)
{
    if (!(answers & ASC_STARTER_ANSWERED))
        return FALSE;
    return (answers & 3) == ASC_STARTER_STYLE_BULK || ((answers >> 2) & 3) == ASC_STARTER_BULK;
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

// callnative: VAR_0x800B picks which; VAR_RESULT is a Mega Stone of the two starters Birch offered
// that the player did not choose (the Route 114 Stone Salesman, D075-4), or ITEM_NONE.
void Ascension_GetOtherStarterMegaStone(struct ScriptContext *ctx)
{
    u32 answers = VarGet(VAR_ASCENSION_STARTER_ANSWERS), chosen = VarGet(VAR_STARTER_MON);
    u32 slot, which, n = 0, stone;
    for (slot = 0; slot < 3; slot++)
    {
        if (slot == chosen)
            continue;
        for (which = 0; (stone = Ascension_StarterLineMegaStone(Ascension_StarterForSlot(slot, answers), which)) != ITEM_NONE; which++)
        {
            if (n++ == gSpecialVar_0x800B)
            {
                gSpecialVar_Result = stone;
                return;
            }
        }
    }
    gSpecialVar_Result = ITEM_NONE;
}

// callnative: puts VAR_0x800A in the PC's item storage (the BAG was full); VAR_RESULT: TRUE if it fit.
void Ascension_AddItemToPC(struct ScriptContext *ctx)
{
    gSpecialVar_Result = AddPCItem(gSpecialVar_0x800A, 1);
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

// F039c (D075-3): the roaming Lati is met like Gold and Silver's legendary beasts (a random
// encounter on the route it is on), but its overworld sprite swoops in first.
#define LOCALID_ASC_ROAMER  235   // just below the Berry Blender ids (236-240), unused by maps
#define ROAMER_APPEAR_DIST  3

extern const u8 Ascension_EventScript_RoamerAppears[];

static const u8 sFaceTowards[] =
{
    [DIR_SOUTH] = MOVEMENT_TYPE_FACE_UP,
    [DIR_NORTH] = MOVEMENT_TYPE_FACE_DOWN,
    [DIR_WEST]  = MOVEMENT_TYPE_FACE_RIGHT,
    [DIR_EAST]  = MOVEMENT_TYPE_FACE_LEFT,
};

// Replaces BattleSetup_StartRoamerBattle for encounters found by walking or surfing: for a Lati,
// spawns its sprite ahead of the player and runs the script that brings it in, then the battle.
void Ascension_StartRoamerEncounter(void)
{
    struct ObjectEvent *player = &gObjectEvents[gPlayerAvatar.objectEventId];
    u32 species = gSaveBlock1Ptr->roamer[gEncounteredRoamerIndex].species;
    enum Direction dir = GetPlayerFacingDirection();
    s16 x = player->currentCoords.x, y = player->currentCoords.y;
    u32 gfx;

    if (!ASCENSION_ROAMER_APPEARS || (species != SPECIES_LATIOS && species != SPECIES_LATIAS)
     || dir < DIR_SOUTH || dir > DIR_EAST)
    {
        BattleSetup_StartRoamerBattle();
        return;
    }
    gfx = species == SPECIES_LATIOS ? OBJ_EVENT_GFX_LATIOS : OBJ_EVENT_GFX_LATIAS;
    MoveCoords(dir, &x, &y);
    MoveCoords(dir, &x, &y);
    MoveCoords(dir, &x, &y);
    if (SpawnSpecialObjectEventParameterized(gfx, sFaceTowards[dir], LOCALID_ASC_ROAMER, x, y,
                                             player->currentElevation) >= OBJECT_EVENTS_COUNT)
    {
        BattleSetup_StartRoamerBattle();
        return;
    }
    gSpecialVar_0x8004 = species;
    gSpecialVar_0x8005 = dir;
    ScriptContext_SetupScript(Ascension_EventScript_RoamerAppears);
}

// callnative, the end of that script: the battle (the script then waits, as the OWE script does).
void Ascension_BeginRoamerBattle(struct ScriptContext *ctx)
{
    RemoveObjectEventByLocalIdAndMap(LOCALID_ASC_ROAMER, gSaveBlock1Ptr->location.mapNum, gSaveBlock1Ptr->location.mapGroup);
    BattleSetup_StartRoamerBattle();
}
