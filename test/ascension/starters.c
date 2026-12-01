#include "global.h"
#include "test/test.h"
#include "ascension_progression.h"
#include "ascension_starters.h"
#include "event_data.h"
#include "starter_choose.h"
#include "constants/trainers.h"

// Pokémon Ascension F038b (D055): Birch's answers pick one Grass, one Fire and one Water starter.
static bool32 IsOneOf(u32 species, const u16 *list, u32 count)
{
    u32 i;
    for (i = 0; i < count; i++)
        if (list[i] == species)
            return TRUE;
    return FALSE;
}

static const u16 sGrass[] = {SPECIES_BULBASAUR, SPECIES_CHIKORITA, SPECIES_TREECKO, SPECIES_TURTWIG, SPECIES_SNIVY, SPECIES_CHESPIN, SPECIES_ROWLET, SPECIES_GROOKEY, SPECIES_SPRIGATITO};
static const u16 sFire[] = {SPECIES_CHARMANDER, SPECIES_CYNDAQUIL, SPECIES_TORCHIC, SPECIES_CHIMCHAR, SPECIES_TEPIG, SPECIES_FENNEKIN, SPECIES_LITTEN, SPECIES_SCORBUNNY, SPECIES_FUECOCO};
static const u16 sWater[] = {SPECIES_SQUIRTLE, SPECIES_TOTODILE, SPECIES_MUDKIP, SPECIES_PIPLUP, SPECIES_OSHAWOTT, SPECIES_FROAKIE, SPECIES_POPPLIO, SPECIES_SOBBLE, SPECIES_QUAXLY};

TEST("Starters (F038b): every set of answers gives one Grass, one Fire and one Water starter")
{
    u32 role, stat, region;
    for (role = 0; role < 3; role++)
    for (stat = 0; stat < ASC_STARTER_STAT_COUNT; stat++)
    for (region = 0; region < ASC_REGION_COUNT; region++)
    {
        u32 answers = Ascension_PackStarterAnswers(role, stat, region);
        EXPECT(IsOneOf(Ascension_StarterForSlot(0, answers), sGrass, ARRAY_COUNT(sGrass)));
        EXPECT(IsOneOf(Ascension_StarterForSlot(1, answers), sFire, ARRAY_COUNT(sFire)));
        EXPECT(IsOneOf(Ascension_StarterForSlot(2, answers), sWater, ARRAY_COUNT(sWater)));
    }
}

TEST("Starters (F038b): no answers gives the Hoenn trio and no lean")
{
    EXPECT_EQ(Ascension_StarterForSlot(0, 0), SPECIES_TREECKO);
    EXPECT_EQ(Ascension_StarterForSlot(1, 0), SPECIES_TORCHIC);
    EXPECT_EQ(Ascension_StarterForSlot(2, 0), SPECIES_MUDKIP);
    EXPECT_EQ(Ascension_StarterLeanRole(0), ASC_ROLE_COUNT);
}

TEST("Starters (F038b): the sound picks the region; the storm answer is the lean")
{
    u32 r, slot, campfire = 0;
    // "A campfire, far from anywhere" (Sinnoh, Paldea): each starter comes from Gen 4 or 9.
    for (r = 0; r < 3; r++)
        for (slot = 0; slot < 3; slot++)
        {
            u32 species = Ascension_StarterForSlot(slot, Ascension_PackStarterAnswers(r, ASC_STARTER_BULK, ASC_REGION_CAMPFIRE));
            if (species == SPECIES_TURTWIG || species == SPECIES_CHIMCHAR || species == SPECIES_PIPLUP
             || species == SPECIES_SPRIGATITO || species == SPECIES_FUECOCO || species == SPECIES_QUAXLY)
                campfire++;
        }
    EXPECT_EQ(campfire, 9);
    EXPECT_EQ(Ascension_StarterLeanRole(Ascension_PackStarterAnswers(ASC_ROLE_TACTICS, 0, 0)), ASC_ROLE_TACTICS);
}

TEST("Starters (F038b): Birch's bag reads the answers from the save")
{
    u32 answers = Ascension_PackStarterAnswers(ASC_ROLE_ASSAULT, ASC_STARTER_SPEED, ASC_REGION_SHORE);
    VarSet(VAR_ASCENSION_STARTER_ANSWERS, answers);
    EXPECT_EQ(GetStarterPokemon(0), Ascension_StarterForSlot(0, answers));
    EXPECT_EQ(GetStarterPokemon(1), Ascension_StarterForSlot(1, answers));
    EXPECT_EQ(GetStarterPokemon(2), Ascension_StarterForSlot(2, answers));
    VarSet(VAR_ASCENSION_STARTER_ANSWERS, 0);
    EXPECT_EQ(GetStarterPokemon(0), SPECIES_TREECKO);
}


// F038c: the rival's Hoenn starter becomes the matching starter from the offered trio, same stage.
TEST("Starters (F038c): the rival's starter follows the offered trio")
{
    u32 trees = Ascension_PackStarterAnswers(ASC_ROLE_TACTICS, ASC_STARTER_SPEED, ASC_REGION_TREES);   // Chikorita, Cyndaquil, Froakie
    EXPECT_EQ(Ascension_RivalStarterSpecies(TRAINER_CLASS_RIVAL, SPECIES_TORCHIC, trees), SPECIES_CYNDAQUIL);
    EXPECT_EQ(Ascension_RivalStarterSpecies(TRAINER_CLASS_RIVAL, SPECIES_COMBUSKEN, trees), SPECIES_QUILAVA);
    EXPECT_EQ(Ascension_RivalStarterSpecies(TRAINER_CLASS_RIVAL, SPECIES_SWAMPERT, trees), SPECIES_GRENINJA);
    EXPECT_EQ(Ascension_RivalStarterSpecies(TRAINER_CLASS_RIVAL, SPECIES_SCEPTILE, trees), SPECIES_MEGANIUM);
    EXPECT_EQ(Ascension_RivalStarterSpecies(TRAINER_CLASS_RIVAL, SPECIES_WINGULL, trees), SPECIES_NONE);   // not a starter
    EXPECT_EQ(Ascension_RivalStarterSpecies(TRAINER_CLASS_YOUNGSTER, SPECIES_TORCHIC, trees), SPECIES_NONE);   // not the rival
    EXPECT_EQ(Ascension_RivalStarterSpecies(TRAINER_CLASS_RIVAL, SPECIES_TORCHIC, 0), SPECIES_NONE);   // not asked: as listed
}
