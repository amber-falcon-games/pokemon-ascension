#include "global.h"
#include "pokemon.h"
#include "pokemon_storage_system.h"
#include "test/test.h"

// Pokémon Ascension F053 (D099-3, D100-5): the PC is one scrolling list of 9 boxes' worth (270 places).
// The save keeps the old 10-box layout; the 10th box's Pokémon move into free places on load.

static void PutMon(struct BoxPokemon *dst, enum Species species)
{
    CreateBoxMon(dst, species, 5, 0, OTID_STRUCT_PLAYER_ID);
}

TEST("F053: the list holds 270 places and the save layout keeps the 10th box's bytes")
{
    EXPECT_EQ(TOTAL_BOXES_COUNT * IN_BOX_COUNT, 270);
    EXPECT_EQ(ASC_PC_TOTAL_ROWS, 45);
    EXPECT_EQ(ASC_PC_VIEW_COUNT, 41);   // first row on screen runs 0..40 (5 rows shown)
    EXPECT_EQ(sizeof(gPokemonStoragePtr->ascRetiredBox), sizeof(struct BoxPokemon) * IN_BOX_COUNT);
}

TEST("F053: a screen place maps to the list place n = row * 6 + place")
{
    u16 box, pos;
    gPokemonStoragePtr->currentBox = 7;             // rows 7..11 on screen
    StorageGetViewMonLocation(0, &box, &pos);       // list place 42
    EXPECT_EQ(box, 1);
    EXPECT_EQ(pos, 12);
    StorageGetViewMonLocation(29, &box, &pos);      // list place 71
    EXPECT_EQ(box, 2);
    EXPECT_EQ(pos, 11);
    EXPECT_EQ(StorageGetCurrentBox(), 1);           // new Pokémon go to the box the view starts in
    gPokemonStoragePtr->currentBox = 40;            // the last screen: places 240..269
    StorageGetViewMonLocation(29, &box, &pos);
    EXPECT_EQ(box, 8);
    EXPECT_EQ(pos, 29);
    gPokemonStoragePtr->currentBox = 200;           // out of range (bad save): clamps to the last screen
    EXPECT_EQ(StorageGetCurrentBox(), 8);
    gPokemonStoragePtr->currentBox = 0;
}

TEST("F053: Pokémon left in the 10th box move to the first free places on load")
{
    ResetPokemonStorageSystem();
    PutMon(&gPokemonStoragePtr->boxes[0][0], SPECIES_PIKACHU);
    PutMon(&gPokemonStoragePtr->ascRetiredBox[0], SPECIES_BULBASAUR);
    PutMon(&gPokemonStoragePtr->ascRetiredBox[29], SPECIES_CHARMANDER);

    EXPECT_EQ(Ascension_PcRehomeRetiredBox(), 0);
    EXPECT_EQ(GetBoxMonData(&gPokemonStoragePtr->boxes[0][0], MON_DATA_SPECIES), SPECIES_PIKACHU);
    EXPECT_EQ(GetBoxMonData(&gPokemonStoragePtr->boxes[0][1], MON_DATA_SPECIES), SPECIES_BULBASAUR);
    EXPECT_EQ(GetBoxMonData(&gPokemonStoragePtr->boxes[0][2], MON_DATA_SPECIES), SPECIES_CHARMANDER);
    EXPECT_EQ(GetBoxMonData(&gPokemonStoragePtr->ascRetiredBox[0], MON_DATA_SPECIES), SPECIES_NONE);
    EXPECT_EQ(GetBoxMonData(&gPokemonStoragePtr->ascRetiredBox[29], MON_DATA_SPECIES), SPECIES_NONE);
    EXPECT_EQ(Ascension_PcRehomeRetiredBox(), 0);   // running again changes nothing
    EXPECT_EQ(GetBoxMonData(&gPokemonStoragePtr->boxes[0][3], MON_DATA_SPECIES), SPECIES_NONE);
}

TEST("F053: with the list full, the 10th box's Pokémon wait there and are counted")
{
    u32 box, pos;
    ResetPokemonStorageSystem();
    for (box = 0; box < TOTAL_BOXES_COUNT; box++)
        for (pos = 0; pos < IN_BOX_COUNT; pos++)
            PutMon(&gPokemonStoragePtr->boxes[box][pos], SPECIES_RATTATA);
    ZeroBoxMonData(&gPokemonStoragePtr->boxes[4][17]);
    PutMon(&gPokemonStoragePtr->ascRetiredBox[3], SPECIES_BULBASAUR);
    PutMon(&gPokemonStoragePtr->ascRetiredBox[4], SPECIES_CHARMANDER);

    EXPECT_EQ(Ascension_PcRehomeRetiredBox(), 1);
    EXPECT_EQ(GetBoxMonData(&gPokemonStoragePtr->boxes[4][17], MON_DATA_SPECIES), SPECIES_BULBASAUR);
    EXPECT_EQ(GetBoxMonData(&gPokemonStoragePtr->ascRetiredBox[4], MON_DATA_SPECIES), SPECIES_CHARMANDER);
    ResetPokemonStorageSystem();
    EXPECT_EQ(GetBoxMonData(&gPokemonStoragePtr->ascRetiredBox[4], MON_DATA_SPECIES), SPECIES_NONE);
}

TEST("F053: a Pokémon's box and place come from its address, whatever screen it was opened from")
{
    u16 box, pos;
    StorageGetMonLocation(&gPokemonStoragePtr->boxes[1][12], &box, &pos);
    EXPECT_EQ(box, 1);
    EXPECT_EQ(pos, 12);
    StorageGetMonLocation(&gPokemonStoragePtr->boxes[0][0] + 269, &box, &pos);
    EXPECT_EQ(box, 8);
    EXPECT_EQ(pos, 29);
}
