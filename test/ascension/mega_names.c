#include "global.h"
#include "test/battle.h"
#include "pokemon.h"
#include "ascension_progression.h"
#include "string_util.h"
#include "text.h"

// Owner request (Mega names): an un-nicknamed Mega goes by its form name in full, "Mega Charizard
// X", wherever it is named; a nicknamed Mega keeps its nickname. A stored name holds 12 letters,
// so this is a rule of display, not a rename.

static void MakeMega(struct Pokemon *mon, u32 baseSpecies, u32 megaSpecies)
{
    CreateMon(mon, baseSpecies, 50, 0, OTID_STRUCT_PRESET(0));   // named after its base, as caught
    SetMonData(mon, MON_DATA_SPECIES, &megaSpecies);
}

TEST("Mega names: an un-nicknamed Mega is named in full, with its letter")
{
    struct Pokemon mon;
    u8 name[ASC_DISPLAY_NAME_SIZE];

    MakeMega(&mon, SPECIES_CHARIZARD, SPECIES_CHARIZARD_MEGA_X);
    Ascension_MonDisplayName(name, &mon);
    EXPECT_EQ(StringCompare(name, COMPOUND_STRING("Mega Charizard X")), 0);

    MakeMega(&mon, SPECIES_RAPIDASH, SPECIES_RAPIDASH_MEGA);
    Ascension_MonDisplayName(name, &mon);
    EXPECT_EQ(StringCompare(name, COMPOUND_STRING("Mega Rapidash")), 0);

    CreateMon(&mon, SPECIES_CHARIZARD, 50, 0, OTID_STRUCT_PRESET(0));   // not a Mega
    Ascension_MonDisplayName(name, &mon);
    EXPECT_EQ(StringCompare(name, COMPOUND_STRING("Charizard")), 0);
}

TEST("Mega names: a nicknamed Mega keeps its nickname")
{
    struct Pokemon mon;
    u8 name[ASC_DISPLAY_NAME_SIZE];

    MakeMega(&mon, SPECIES_CHARIZARD, SPECIES_CHARIZARD_MEGA_Y);
    SetMonData(&mon, MON_DATA_NICKNAME, COMPOUND_STRING("Blaze"));
    EXPECT_EQ(Ascension_IsUnnamedMega(&mon), FALSE);
    Ascension_MonDisplayName(name, &mon);
    EXPECT_EQ(StringCompare(name, COMPOUND_STRING("Blaze")), 0);
}

// The HP bar has 55 pixels for the name and gender, the party menu 50: a name too wide even in
// the narrowest small font is shortened to "M.Charizard X".
TEST("Mega names: a name too wide for the space is shortened to M.")
{
    struct Pokemon mon;
    u8 name[ASC_DISPLAY_NAME_SIZE];

    MakeMega(&mon, SPECIES_CHARIZARD, SPECIES_CHARIZARD_MEGA_X);
    Ascension_MonDisplayNameToFit(name, &mon, NULL, FONT_SMALL, 50);
    EXPECT_EQ(StringCompare(name, COMPOUND_STRING("M.Charizard X")), 0);
    Ascension_MonDisplayNameToFit(name, &mon, NULL, FONT_SMALL, 200);
    EXPECT_EQ(StringCompare(name, COMPOUND_STRING("Mega Charizard X")), 0);

    MakeMega(&mon, SPECIES_RAPIDASH, SPECIES_RAPIDASH_MEGA);
    Ascension_MonDisplayNameToFit(name, &mon, NULL, FONT_SMALL, 55);
    EXPECT_EQ(StringCompare(name, COMPOUND_STRING("Mega Rapidash")), 0);
}

SINGLE_BATTLE_TEST("Mega names: Mega Evolution names the form in full, then the Mega goes by it")
{
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) { Item(ITEM_CHARIZARDITE_X); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_MEGA); }
    } SCENE {
        MESSAGE("Charizard's Charizardite X is reacting to 1's Mega Bracelet!");
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_MEGA_EVOLUTION, player);
        MESSAGE("Charizard has Mega Evolved into Mega Charizard X!");
        MESSAGE("Mega Charizard X used Celebrate!");
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CHARIZARD_MEGA_X);
    }
}

SINGLE_BATTLE_TEST("Mega names: an opposing Mega is named in full too")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_CHARIZARD) { Item(ITEM_CHARIZARDITE_Y); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_CELEBRATE, gimmick: GIMMICK_MEGA); }
    } SCENE {
        MESSAGE("The opposing Charizard has Mega Evolved into Mega Charizard Y!");
        MESSAGE("The opposing Mega Charizard Y used Celebrate!");
    }
}

// Owner playtest: the PC box panel showed a Mega Rapidash as "Rapidash". The panel uses the
// species' form name, shortened to "M." in its 72-pixel window when needed.
TEST("Mega names: the PC panel's form name, full when it fits and M. when not")
{
    u8 name[ASC_DISPLAY_NAME_SIZE];

    Ascension_EvolvedFormNameToFit(name, SPECIES_RAPIDASH_MEGA, FONT_NORMAL, 200);
    EXPECT_EQ(StringCompare(name, COMPOUND_STRING("Mega Rapidash")), 0);
    Ascension_EvolvedFormNameToFit(name, SPECIES_CHARIZARD_MEGA_X, FONT_NORMAL, 20);
    EXPECT_EQ(StringCompare(name, COMPOUND_STRING("M.Charizard X")), 0);
    Ascension_EvolvedFormNameToFit(name, SPECIES_RAPIDASH, FONT_NORMAL, 20);   // not a Mega: unchanged
    EXPECT_EQ(StringCompare(name, COMPOUND_STRING("Rapidash")), 0);
    // the panel's own widths (9 tiles, less the margins): a Mega Charizard X does not fit in full
    Ascension_EvolvedFormNameToFit(name, SPECIES_CHARIZARD_MEGA_X, FONT_SHORT, 9 * 8 - 12 - GetStringWidth(FONT_SHORT, COMPOUND_STRING("/"), 0));
    EXPECT_EQ(StringCompare(name, COMPOUND_STRING("M.Charizard X")), 0);
}
