#include "global.h"
#include "pokemon_storage_system.h"
#include "test/test.h"

// If you would like to ensure save compatibility, update the values below with those for your hack. You can find these through the debug menu.
// Please note that this simple check is not 100% foolproof, but should be able to catch most unintended shifts.
// Pokémon Ascension baseline (F005b, decision D011): link/e-Reader data freed and the PC reduced to 10 boxes.
// Update together with docs/SAVE_COMPATIBILITY.md whenever the save layout changes on purpose.
#define T_SAVEBLOCK1_SIZE (14416 + 48)   // F049 (D096-2): party and daycare Pokémon +32 bytes each; F054: gear table 6 x 8
#define T_SAVEBLOCK2_SIZE 2544
#define T_SAVEBLOCK3_SIZE 4
#define T_POKEMONSTORAGE_SIZE 34232   // F049 (D096-2): 300 boxed Pokémon +32 bytes each, plus alignment
// F051 spike: the test build (only) gives every Pokémon a 4-byte training record: 8 Pokémon in
// SaveBlock1 (party 6, Day Care 2) and 304 in PokemonStorage (300 boxed, 4 fusion slots). The
// ROM's layout stays at the sizes above.
#if ASCENSION_GEAR_SPIKE_STORAGE
#undef T_SAVEBLOCK1_SIZE
#undef T_POKEMONSTORAGE_SIZE
#define T_SAVEBLOCK1_SIZE (14416 + 48 + 8 * 4)
#define T_POKEMONSTORAGE_SIZE (34232 + 304 * 4)
#endif

TEST("SaveBlock1 is backwards compatible")
{
    EXPECT_EQ(sizeof(struct SaveBlock1), T_SAVEBLOCK1_SIZE);
}

TEST("SaveBlock2 is backwards compatible")
{
    EXPECT_EQ(sizeof(struct SaveBlock2), T_SAVEBLOCK2_SIZE);
}

TEST("SaveBlock3 is backwards compatible")
{
    EXPECT_EQ(sizeof(struct SaveBlock3), T_SAVEBLOCK3_SIZE);
}

TEST("PokemonStorage is backwards compatible")
{
    EXPECT_EQ(sizeof(struct PokemonStorage), T_POKEMONSTORAGE_SIZE);
}

#undef T_SAVEBLOCK1_SIZE
#undef T_SAVEBLOCK2_SIZE
#undef T_SAVEBLOCK3_SIZE
#undef T_POKEMONSTORAGE_SIZE
