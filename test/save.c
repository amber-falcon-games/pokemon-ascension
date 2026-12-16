#include "global.h"
#include "pokemon_storage_system.h"
#include "test/test.h"

// If you would like to ensure save compatibility, update the values below with those for your hack. You can find these through the debug menu.
// Please note that this simple check is not 100% foolproof, but should be able to catch most unintended shifts.
// Pokémon Ascension baseline (F005b, decision D011): link/e-Reader data freed and the PC reduced to 10 boxes.
// Update together with docs/SAVE_COMPATIBILITY.md whenever the save layout changes on purpose.
#define T_SAVEBLOCK1_SIZE (14416 + 64)   // F049 (D096-2): party and daycare Pokémon +32 bytes each; F054: gear table 8 x 8
#define T_SAVEBLOCK2_SIZE 2544
#define T_SAVEBLOCK3_SIZE 4
#define T_POKEMONSTORAGE_SIZE (34232 + 1088)   // F049 (D096-2): 300 boxed Pokémon +32 bytes each, plus alignment; F055: Move Core table (4,448 B) shares the 10th box (3,360 B)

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
