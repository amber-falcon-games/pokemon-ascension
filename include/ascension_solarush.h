#ifndef GUARD_ASCENSION_SOLARUSH_H
#define GUARD_ASCENSION_SOLARUSH_H

// Pokémon Ascension F044 (D089): Solarush and Spark Kindler.
// Hybrid eligibility is one saved bit per Pokémon (MON_DATA_ASC_SPARK_KINDLER). Only the Day Care
// cross of a Kantonian Rapidash and a Zebstrika sets it (25% per egg).

#include "global.h"
#include "fpmath.h"

struct Pokemon;
struct BoxPokemon;
struct DayCare;

#define ASC_SPARK_KINDLER_PERCENT 25
// daycare.offspringPersonality (written by nothing else): the roll for the pending egg.
#define ASC_SK_ROLL_MARKER  0xF0440000
#define ASC_SK_ROLL_MASK    0xFFFF0000
#define ASC_SK_ROLL_YES     0x00000001

// The species that carry Spark Kindler as their ability when eligible: Ponyta, Rapidash, Blitzle,
// Zebstrika and Solarush (not Galarian forms, not Mega Rapidash).
bool32 Ascension_IsSparkKindlerSpecies(u32 species);
// Eligible (the saved bit) and a Spark Kindler species: its ability is Spark Kindler.
bool32 Ascension_MonHasSparkKindler(struct Pokemon *mon);
bool32 Ascension_BoxMonHasSparkKindler(struct BoxPokemon *boxMon);

// Day Care.
bool32 Ascension_IsSolarushCross(struct DayCare *daycare);   // Rapidash x Zebstrika, either order
void Ascension_DaycareOnEggPending(struct DayCare *daycare); // rolls once for the pending egg
// At egg creation: copies the roll to the egg (rolling now if no roll is stored) and gives Spark
// (Ponyta) or Ember (Blitzle). Clears the stored roll.
void Ascension_DaycareApplyToEgg(struct DayCare *daycare, struct Pokemon *egg);
void Ascension_DaycareClearRoll(struct DayCare *daycare);
void Ascension_GiveSparkKindler(struct Pokemon *mon);   // sets the bit and the hatch move (tests, dev tools)

// Battle: the primed type per battler (TYPE_NONE, TYPE_FIRE or TYPE_ELECTRIC).
void Ascension_SparkKindlerReset(void);                  // battle start
void Ascension_SparkKindlerOnLeave(u32 battler);         // switching out, fainting
void Ascension_SparkKindlerMoveEnd(u32 battler, u32 move);
uq4_12_t Ascension_SparkKindlerModifier(u32 battlerAtk, u32 moveType, u32 ability);
u32 Ascension_SparkKindlerPrimed(u32 battler);           // tests and the Lab log
#define ASC_SPARK_KINDLER_BOOST_PERCENT 130

#endif // GUARD_ASCENSION_SOLARUSH_H
