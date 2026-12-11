// Pokémon Ascension F044 (D089, D090): Solarush and Spark Kindler.
#include "global.h"
#include "ascension_solarush.h"
#include "ascension_moves.h"
#include "battle.h"
#include "battle_util.h"
#include "config/ascension.h"
#include "daycare.h"
#include "pokemon.h"
#include "party_menu.h"
#include "random.h"
#include "constants/abilities.h"
#include "constants/moves.h"
#include "constants/species.h"

// The type a Spark Kindler battler's next damaging move is boosted for (TYPE_NONE when unprimed).
static EWRAM_DATA u8 sSparkKindlerPrimed[MAX_BATTLERS_COUNT] = {0};

bool32 Ascension_IsSparkKindlerSpecies(u32 species)
{
    switch (species)
    {
    case SPECIES_PONYTA:
    case SPECIES_RAPIDASH:
    case SPECIES_BLITZLE:
    case SPECIES_ZEBSTRIKA:
    case SPECIES_SOLARUSH:
        return TRUE;
    default:
        return FALSE;
    }
}

bool32 Ascension_BoxMonHasSparkKindler(struct BoxPokemon *boxMon)
{
    // The bit is in the unencrypted header: read it directly, so the common case (no bit) costs no
    // substruct decryption (GetMonAbility runs for every AI estimate: ai_thinking_time.c).
    return boxMon->ascSparkKindler
        && Ascension_IsSparkKindlerSpecies(GetBoxMonData(boxMon, MON_DATA_SPECIES));
}

bool32 Ascension_MonHasSparkKindler(struct Pokemon *mon)
{
    return Ascension_BoxMonHasSparkKindler(&mon->box);
}

// --- Day Care -------------------------------------------------------------------------------

bool32 Ascension_IsSolarushCross(struct DayCare *daycare)
{
    u32 a = GetBoxMonData(&daycare->mons[0].mon, MON_DATA_SPECIES);
    u32 b = GetBoxMonData(&daycare->mons[1].mon, MON_DATA_SPECIES);
    return (a == SPECIES_RAPIDASH && b == SPECIES_ZEBSTRIKA) || (a == SPECIES_ZEBSTRIKA && b == SPECIES_RAPIDASH);
}

static bool32 HasRoll(struct DayCare *daycare)
{
    return (daycare->offspringPersonality & ASC_SK_ROLL_MASK) == ASC_SK_ROLL_MARKER;
}

static void Roll(struct DayCare *daycare)
{
    daycare->offspringPersonality = ASC_SK_ROLL_MARKER
                                  | ((Random() % 100) < ASC_SPARK_KINDLER_PERCENT ? ASC_SK_ROLL_YES : 0);
}

void Ascension_DaycareClearRoll(struct DayCare *daycare)
{
    if (HasRoll(daycare))
        daycare->offspringPersonality = 0;
}

void Ascension_DaycareOnEggPending(struct DayCare *daycare)
{
    // Once per egg: a pending egg keeps its roll, whatever is saved and reloaded before collecting.
    if (Ascension_IsSolarushCross(daycare) && !HasRoll(daycare))
        Roll(daycare);
}

static void GiveHatchMove(struct Pokemon *mon)
{
    u32 species = GetMonData(mon, MON_DATA_SPECIES);
    enum Move move = MOVE_NONE;
    if (species == SPECIES_PONYTA)
        move = MOVE_SPARK;
    else if (species == SPECIES_BLITZLE)
        move = MOVE_EMBER;
    if (move == MOVE_NONE)
        return;
    // Classic moves: like an egg move (the oldest is pushed out when it already has four).
    if (!MonKnowsMove(mon, move) && GiveMoveToMon(mon, move) == MON_HAS_MAX_MOVES)
        DeleteFirstMoveAndGiveMoveToMon(mon, move);
    // Talent trees: the move joins its global chain (Electric Physical or Fire Special).
    if (ASCENSION_MOVE_LIST)
        Ascension_TeachMove(mon, move, TALENT_SLOT_ASK);
}

void Ascension_GiveSparkKindler(struct Pokemon *mon)
{
    u32 yes = TRUE;
    SetMonData(mon, MON_DATA_ASC_SPARK_KINDLER, &yes);
    GiveHatchMove(mon);
}

void Ascension_DaycareApplyToEgg(struct DayCare *daycare, struct Pokemon *egg)
{
    if (Ascension_IsSolarushCross(daycare))
    {
        u32 species = GetMonData(egg, MON_DATA_SPECIES);
        if (!HasRoll(daycare))   // an egg pending from an older save, or the pair changed meanwhile
            Roll(daycare);
        if ((daycare->offspringPersonality & ASC_SK_ROLL_YES)
         && (species == SPECIES_PONYTA || species == SPECIES_BLITZLE))
            Ascension_GiveSparkKindler(egg);
    }
    Ascension_DaycareClearRoll(daycare);
}

// --- Battle ---------------------------------------------------------------------------------

void Ascension_SparkKindlerReset(void)
{
    u32 i;
    for (i = 0; i < MAX_BATTLERS_COUNT; i++)
        sSparkKindlerPrimed[i] = TYPE_NONE;
}

void Ascension_SparkKindlerOnLeave(u32 battler)
{
    if (battler < MAX_BATTLERS_COUNT)
        sSparkKindlerPrimed[battler] = TYPE_NONE;
}

u32 Ascension_SparkKindlerPrimed(u32 battler)
{
    return battler < MAX_BATTLERS_COUNT ? sSparkKindlerPrimed[battler] : TYPE_NONE;
}

// Once per move use, at move end: a damaging Fire or Electric move that hit (damaged a target or
// its substitute) primes the other type. Status moves, misses and immunities change nothing.
void Ascension_SparkKindlerMoveEnd(u32 battler, u32 move)
{
    enum Type type;
    if (battler >= MAX_BATTLERS_COUNT || GetBattlerAbility(battler) != ABILITY_SPARK_KINDLER)
        return;
    if (move == MOVE_NONE || IsBattleMoveStatus(move) || !IsAnyTargetTurnDamaged(battler, INCLUDING_SUBSTITUTES))
        return;
    type = GetBattleMoveType(move);
    if (type == TYPE_FIRE)
        sSparkKindlerPrimed[battler] = TYPE_ELECTRIC;
    else if (type == TYPE_ELECTRIC)
        sSparkKindlerPrimed[battler] = TYPE_FIRE;
}

// A damage modifier: every hit of the move use whose effective type is the primed type.
uq4_12_t Ascension_SparkKindlerModifier(u32 battlerAtk, u32 moveType, u32 ability)
{
    if (ability == ABILITY_SPARK_KINDLER && battlerAtk < MAX_BATTLERS_COUNT
     && sSparkKindlerPrimed[battlerAtk] != TYPE_NONE && sSparkKindlerPrimed[battlerAtk] == moveType)
        return UQ_4_12(ASC_SPARK_KINDLER_BOOST_PERCENT / 100.0);
    return UQ_4_12(1.0);
}
