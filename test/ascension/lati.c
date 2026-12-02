#include "global.h"
#include "test/test.h"
#include "ascension_lati.h"
#include "ascension_progression.h"
#include "ascension_starters.h"
#include "constants/items.h"

// Pokémon Ascension F039b (D075-2): which Lati joins on Southern Island.
TEST("Lati (F039b): Latias for a Defense or keep-it-safe answer, else Latios")
{
    EXPECT_EQ(Ascension_IslandLatiIsLatias(0), FALSE);   // never asked
    EXPECT_EQ(Ascension_IslandLatiIsLatias(Ascension_PackStarterAnswers(ASC_ROLE_DEFENCE, ASC_STARTER_SPEED, 0)), TRUE);
    EXPECT_EQ(Ascension_IslandLatiIsLatias(Ascension_PackStarterAnswers(ASC_ROLE_ASSAULT, ASC_STARTER_BULK, 0)), TRUE);
    EXPECT_EQ(Ascension_IslandLatiIsLatias(Ascension_PackStarterAnswers(ASC_ROLE_ASSAULT, ASC_STARTER_SPATK, 0)), FALSE);
    EXPECT_EQ(Ascension_IslandLatiIsLatias(Ascension_PackStarterAnswers(ASC_ROLE_TACTICS, ASC_STARTER_SPEED, 3)), FALSE);
}

// D073-1: Steven gives the starter line's Mega Stone(s), found from the first stage.
TEST("Lati (F039b): the starter line's Mega Stones")
{
    EXPECT_EQ(Ascension_StarterLineMegaStone(SPECIES_TREECKO, 0), ITEM_SCEPTILITE);
    EXPECT_EQ(Ascension_StarterLineMegaStone(SPECIES_TREECKO, 1), ITEM_NONE);
    EXPECT_EQ(Ascension_StarterLineMegaStone(SPECIES_TORCHIC, 0), ITEM_BLAZIKENITE);
    EXPECT_EQ(Ascension_StarterLineMegaStone(SPECIES_MUDKIP, 0), ITEM_SWAMPERTITE);
    EXPECT_EQ(Ascension_StarterLineMegaStone(SPECIES_CHARMANDER, 0), ITEM_CHARIZARDITE_X);
    EXPECT_EQ(Ascension_StarterLineMegaStone(SPECIES_CHARMANDER, 1), ITEM_CHARIZARDITE_Y);
    EXPECT_EQ(Ascension_StarterLineMegaStone(SPECIES_CHARMANDER, 2), ITEM_NONE);
    EXPECT_EQ(Ascension_StarterLineMegaStone(SPECIES_ZIGZAGOON, 0), ITEM_NONE);
}
