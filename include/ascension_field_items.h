#ifndef GUARD_ASCENSION_FIELD_ITEMS_H
#define GUARD_ASCENSION_FIELD_ITEMS_H

#include "constants/field_move.h"
#include "constants/items.h"

// Pokémon Ascension F052 (D100): HM field actions are done with reusable key items.

// The key item that does this field action, or ITEM_NONE (not an HM action).
enum Item Ascension_FieldItemForMove(enum FieldMove fieldMove);
// The player has the field action's key item.
bool32 Ascension_HasFieldItem(enum FieldMove fieldMove);
// The party slot field effects use for an item action: the first Pokémon that is not an egg.
u32 Ascension_FieldItemUser(void);
// Before a field effect runs from an item: no "Pokémon used X" pop-out (D100-4).
void Ascension_PrepareFieldItemUse(void);
// On load and on new game: old bag layout moved to the F052 pocket sizes (once), then any key item
// whose HM was received (FLAG_RECEIVED_HM_*) and is missing is added (every load; idempotent).
void Ascension_FieldItemsOnLoad(void);
void Ascension_FieldItemsNewGame(void);

// Set while the fly map was opened by the Teleporter: cancelling returns to the field.
extern bool8 gAscFlyMapFromItem;

#endif // GUARD_ASCENSION_FIELD_ITEMS_H
