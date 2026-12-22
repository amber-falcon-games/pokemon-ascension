#include "global.h"
#include "test/test.h"
#include "ascension_lati.h"
#include "ascension_progression.h"
#include "ascension_starters.h"
#include "event_data.h"
#include "constants/items.h"

// Pokémon Ascension F039b (D075-2): which Lati joins on Southern Island.
TEST("Lati (F039b): Latias for a bulk (formerly Defense) or keep-it-safe answer, else Latios")
{
    EXPECT_EQ(Ascension_IslandLatiIsLatias(0), FALSE);   // never asked
    EXPECT_EQ(Ascension_IslandLatiIsLatias(Ascension_PackStarterAnswers(ASC_STARTER_STYLE_BULK, ASC_STARTER_SPEED, 0)), TRUE);
    EXPECT_EQ(Ascension_IslandLatiIsLatias(Ascension_PackStarterAnswers(ASC_STARTER_STYLE_OFFENCE, ASC_STARTER_BULK, 0)), TRUE);
    EXPECT_EQ(Ascension_IslandLatiIsLatias(Ascension_PackStarterAnswers(ASC_STARTER_STYLE_OFFENCE, ASC_STARTER_SPATK, 0)), FALSE);
    EXPECT_EQ(Ascension_IslandLatiIsLatias(Ascension_PackStarterAnswers(ASC_STARTER_STYLE_TEMPO, ASC_STARTER_SPEED, 3)), FALSE);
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

// D075-4: the Route 114 Stone Salesman gives the stones of the two starters not chosen.
TEST("Lati (F039d): the Stone Salesman's stones skip the chosen starter")
{
    VarSet(VAR_ASCENSION_STARTER_ANSWERS, 0);   // never asked: the Hoenn trio
    VarSet(VAR_STARTER_MON, 2);                 // Mudkip
    gSpecialVar_0x800B = 0;
    Ascension_GetOtherStarterMegaStone(NULL);
    EXPECT_EQ(gSpecialVar_Result, ITEM_SCEPTILITE);
    gSpecialVar_0x800B = 1;
    Ascension_GetOtherStarterMegaStone(NULL);
    EXPECT_EQ(gSpecialVar_Result, ITEM_BLAZIKENITE);
    gSpecialVar_0x800B = 2;
    Ascension_GetOtherStarterMegaStone(NULL);
    EXPECT_EQ(gSpecialVar_Result, ITEM_NONE);
}
