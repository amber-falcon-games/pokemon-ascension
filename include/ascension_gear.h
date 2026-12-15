#ifndef GUARD_ASCENSION_GEAR_H
#define GUARD_ASCENSION_GEAR_H

// Pokémon Ascension F054 (GAME_DESIGN "Battle gear", D099-1, D101): gear replaces the single held
// item. A party Pokémon wears at most one gear; the gear has 1 or 2 item slots. Slot 1 is the
// Pokémon's ordinary held item; the gear id and slot 2 live in gSaveBlock1Ptr->ascGear (party
// only: the PC and the Day Care strip gear and items to the Bag).

enum AscGear
{
    ASC_GEAR_NONE,
    ASC_GEAR_STRAP,          // basic, 1 slot, every species
    ASC_GEAR_SADDLE,         // themed, 2 slots, by egg group
    ASC_GEAR_HARNESS,
    ASC_GEAR_FIN_BAND,
    ASC_GEAR_SHELL_CLASP,
    ASC_GEAR_BELT,
    ASC_GEAR_SCALE_COLLAR,
    ASC_GEAR_GARLAND,
    ASC_GEAR_CHARM_CORD,
    ASC_GEAR_CROWN,          // legendaries, 2 slots, gifted
    ASC_GEAR_COUNT
};

#define ASC_GEAR_MAX_SLOTS 2

struct AscGearInfo
{
    u16 item;
    u8 slots;
    u8 isLegendary:1;
    u8 padding:7;
    u16 eggGroups;   // bit per EGG_GROUP_*: who can wear it (0 with isLegendary or for the strap)
};

extern const struct AscGearInfo gAscGearInfo[ASC_GEAR_COUNT];

enum AscGear AscGear_FromItem(u16 item);
bool32 AscGear_IsGearItem(u16 item);
u32 AscGear_Slots(enum AscGear gear);
bool32 AscGear_CanWear(u16 species, enum AscGear gear);
u32 AscGear_ThemedGearFor(u16 species, enum AscGear out[ASC_GEAR_MAX_SLOTS]);

// Party Pokémon (gParties[B_TRAINER_PLAYER]). Other Pokémon: an item means a Gear Strap (D101-5).
enum AscGear AscGear_GetGear(struct Pokemon *mon);
u16 AscGear_GetItem(struct Pokemon *mon, u32 slot);   // slot 0 = held item, 1 = second slot
bool32 AscGear_SetGear(struct Pokemon *mon, enum AscGear gear);
bool32 AscGear_SetItem(struct Pokemon *mon, u32 slot, u16 item);
u32 AscGear_FreeSlots(struct Pokemon *mon);
bool32 AscGear_GiveItem(struct Pokemon *mon, u16 item);   // first free slot
void AscGear_ClearMon(struct Pokemon *mon);
// Writes a table entry for a Pokémon by personality (battle tests set up parties outside gParties).
bool32 AscGear_SetEntry(u32 personality, enum AscGear gear, u16 item2);   // forget the entry (does not touch the held item)
void AscGear_Prune(void);                     // drop entries whose Pokémon left the party

// Returns gear and both items to the Bag (or the PC's item storage when the Bag is full) and
// clears them. TRUE if anything was returned.
bool32 AscGear_StripToBag(struct Pokemon *mon);
void AscGear_ReturnItem(u16 item);   // to the Bag, or the PC's item storage when the Bag is full

// A Pokémon leaving the party for the PC or the Day Care (possibly a copy no longer in
// gParties): its held item, second item and gear go to the Bag. TRUE if anything was returned.
bool32 AscGear_StripLeavingMon(struct BoxPokemon *boxMon);
// Set by AscGear_StripLeavingMon; a UI that shows gText_AscGearReturned clears it.
extern bool8 gAscGearReturnedPending;

// Evolution: keep the gear if the new species can wear it, else return it and its items.
void AscGear_OnSpeciesChanged(struct Pokemon *mon);
// Catching into the party a Pokémon that holds an item: it keeps its Gear Strap (D101-5).
// F054c: a legendary comes with a Crown (worn in the party, or put in the Bag when it goes to the PC).
void AscGear_OnCaughtIntoParty(struct Pokemon *mon);
void AscGear_OnCaughtIntoPC(u16 species);
// Load: validate entries; once per save, give party Pokémon holding an item a Gear Strap and
// return boxed Pokémon's items to the Bag.
void AscGear_OnLoad(void);

extern const u8 gText_AscGearReturned[];

void AscGear_DevEquipParty(void);   // dev checkpoint special

// F054c: the smithy turns a Gear Strap plus money into themed gear (choice 0 = Saddle … 7 = Charm Cord).
#define ASC_SMITHY_PRICE   2000
#define ASC_SMITHY_CHOICES (ASC_GEAR_CHARM_CORD - ASC_GEAR_SADDLE + 1)
enum { ASC_SMITHY_DONE, ASC_SMITHY_NO_STRAP, ASC_SMITHY_NO_MONEY, ASC_SMITHY_BAG_FULL, ASC_SMITHY_CANCELLED };
u32 AscGear_SmithyForge(u32 choice);
void AscGear_SmithyForgeSpecial(void);   // VAR_0x8004 = choice; VAR_RESULT = ASC_SMITHY_*

// F054b: the second slot in battle. Only the player's own Pokémon wear 2-slot gear (D101-5), so the battle keeps
// the second item per player party slot. Both slots work (D101-3); the engine reads one item, so when the first
// slot's item does nothing for an event the slots swap and the second is tried (the swap sticks, which is
// harmless: both work). The party Pokémon's held item follows the first slot. At battle end every slot gets its
// item back, except berries that were eaten (Gen 9 rule, as the engine does for the first slot).
void AscGear_BattleStart(void);
void AscGear_BattleEnd(void);   // before TryRestoreHeldItems
bool32 AscGear_BattleHasSecond(u32 battler);
u16 AscGear_BattleSecondItem(u32 battler);
void AscGear_BattleSwap(u32 battler);
// Swaps the two slots for a calculation only (call it again to undo): no party write.
void AscGear_BattlePeek(u32 battler);
void AscGear_BattleCompact(u32 battler);
// Outside battle: an empty first slot takes the second slot's item (after battle, before TAKE).
void AscGear_CompactMon(struct Pokemon *mon);
void AscGear_CompactParty(void);   // an empty first slot takes the second slot's item

#endif // GUARD_ASCENSION_GEAR_H
