#ifndef GUARD_ASCENSION_MONTAGE_H
#define GUARD_ASCENSION_MONTAGE_H

#include "config/ascension.h"

// Pokémon Ascension F038d (D057): the opening montage and the brief truck ride.

// NEW GAME: where the game starts (the first montage scene, the truck or Littleroot). Call after
// the Littleroot step-off flags are set; littlerootX is where the player steps off the truck.
void Ascension_Opening_SetStartWarp(s8 littlerootX);
// The field callback for the first map of a NEW GAME.
void Ascension_Opening_NewGameFieldCallback(void);

// Specials used by the montage scenes (data/maps/AscensionMontage_*).
void Ascension_Montage_HidePlayer(void);   // ON_WARP_INTO_MAP: the camera is an invisible player
void Ascension_Montage_SceneStart(void);   // first thing in each scene: START skips from here
void Ascension_Montage_Next(void);         // VAR_0x8004: the next scene's index (past the last = the truck)

void Ascension_Montage_Hit(void);
void Ascension_Montage_InTank(void);
void Ascension_Montage_ClearBlend(void);

#endif // GUARD_ASCENSION_MONTAGE_H
