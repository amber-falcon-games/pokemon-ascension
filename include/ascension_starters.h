#ifndef GUARD_ASCENSION_STARTERS_H
#define GUARD_ASCENSION_STARTERS_H

// Pokémon Ascension F038b (D055): Birch's three questions decide which Grass, Fire and Water
// starters are in his bag (Gens 1-9), and the starter you pick leans slightly to your answer's role.
// Answers are packed: bits 0-1 the storm (role), 2-3 the map (stat), 4-5 the sound (region), bit 7 set
// once answered. 0 = never asked (a quickstart or an older save): the Hoenn trio, no lean.

enum AscStarterStat { ASC_STARTER_SPEED, ASC_STARTER_SPATK, ASC_STARTER_BULK, ASC_STARTER_STAT_COUNT };
enum AscStarterRegion { ASC_REGION_SHORE, ASC_REGION_TREES, ASC_REGION_CITY, ASC_REGION_CAMPFIRE, ASC_REGION_COUNT };

#define ASC_STARTER_ANSWERED 0x80
#define ASC_STARTER_LEAN     10   // role affinity the chosen starter starts with (D055: only slightly)

extern u8 gAscStarterAnswers;   // set by Birch's questions (main_menu.c), copied to the var on NEW GAME

u32 Ascension_PackStarterAnswers(u32 role, u32 stat, u32 region);
u32 Ascension_StarterForSlot(u32 slot, u32 answers);   // slot 0 Grass, 1 Fire, 2 Water
u32 Ascension_StarterLeanRole(u32 answers);            // ASC_ROLE_COUNT when not answered
void Ascension_ApplyStarterLean(struct Pokemon *mon);
u32 Ascension_RivalStarterSpecies(u32 trainerClass, u32 species, u32 answers);   // F038c: SPECIES_NONE = keep

#endif // GUARD_ASCENSION_STARTERS_H
