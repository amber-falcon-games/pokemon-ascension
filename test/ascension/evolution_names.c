#include "global.h"
#include "test/test.h"
#include "ascension_progression.h"
#include "string_util.h"

// Owner playtest: an evolution names a Mega form in full, in battle and outside it.
TEST("Evolution names (owner playtest): a Mega is named in full")
{
    u8 name[32];
    Ascension_EvolvedFormName(name, SPECIES_SWAMPERT_MEGA);
    EXPECT_EQ(StringCompare(name, COMPOUND_STRING("Mega Swampert")), 0);
    Ascension_EvolvedFormName(name, SPECIES_CHARIZARD_MEGA_X);
    EXPECT_EQ(StringCompare(name, COMPOUND_STRING("Mega Charizard X")), 0);
    Ascension_EvolvedFormName(name, SPECIES_GROVYLE);
    EXPECT_EQ(StringCompare(name, COMPOUND_STRING("Grovyle")), 0);
}
