#include "global.h"
#include "test/battle.h"
#include "pokemon.h"
#include "ascension_moves.h"
#include "ascension_progression.h"
#include "constants/form_change_types.h"

enum Species GetFormChangeTargetSpecies(struct Pokemon *mon, enum FormChanges method);   // pokemon.c

#define PACK(a, d, t) ((a) | ((d) << 8) | ((t) << 16))

static void Make(struct Pokemon *mon, u32 species, u32 level, u32 affinity)
{
    CreateMon(mon, species, level, 0, OTID_STRUCT_PRESET(0));
    SetMonData(mon, MON_DATA_ASC_AFFINITY, &affinity);
}

// Pokémon Ascension F039 (D059-4): the stone picks the form, X or Y, whatever the role lean.
TEST("Megas (F039): the stone picks the Mega form")
{
    struct Pokemon mon;
    gAscensionMoveListTestOverride = TRUE;
    Make(&mon, SPECIES_CHARIZARD, 50, PACK(0, 60, 10));   // Defence lean
    EXPECT_EQ(Ascension_MegaTargetForStone(&mon, ITEM_CHARIZARDITE_Y), SPECIES_CHARIZARD_MEGA_Y);
    Make(&mon, SPECIES_CHARIZARD, 50, PACK(60, 10, 0));   // Assault lean
    EXPECT_EQ(Ascension_MegaTargetForStone(&mon, ITEM_CHARIZARDITE_X), SPECIES_CHARIZARD_MEGA_X);
    Make(&mon, SPECIES_VENUSAUR, 32, 0);
    EXPECT_EQ(Ascension_MegaTargetForStone(&mon, ITEM_VENUSAURITE), SPECIES_VENUSAUR_MEGA);
    Make(&mon, SPECIES_PIKACHU, 60, 0);
    EXPECT_EQ(Ascension_MegaTargetForStone(&mon, ITEM_CHARIZARDITE_X), SPECIES_NONE);
    gAscensionMoveListTestOverride = FALSE;
}

TEST("Megas (F039): the attunement bits keep each form apart")
{
    struct Pokemon mon;
    u32 v;
    Make(&mon, SPECIES_CHARIZARD, 50, 0);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_ASC_MEGA_ATTUNED), 0);
    v = 2; SetMonData(&mon, MON_DATA_ASC_MEGA_ATTUNED, &v);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_ASC_MEGA_ATTUNED), 2);
    v = 3; SetMonData(&mon, MON_DATA_ASC_MEGA_ATTUNED, &v);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_ASC_MEGA_ATTUNED), 3);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_ASC_ENERGY_UPS), 0);   // neighbours untouched
}

// D059-3: only an attuned Pokémon Mega Evolves for good at a level-up, holding that form's stone,
// which the evolution uses up.
TEST("Megas (F039): a level-up holding the stone Mega Evolves only when attuned to that form")
{
    struct Pokemon mon;
    bool32 canStop = TRUE;
    u32 item = ITEM_VENUSAURITE, attuned;
    gAscensionMoveListTestOverride = TRUE;
    Make(&mon, SPECIES_VENUSAUR, 33, 0);
    SetMonData(&mon, MON_DATA_HELD_ITEM, &item);
    EXPECT_EQ(GetEvolutionTargetSpecies(&mon, EVO_MODE_NORMAL, ITEM_NONE, NULL, &canStop, CHECK_EVO), SPECIES_NONE);   // never Mega Evolved
    attuned = 1; SetMonData(&mon, MON_DATA_ASC_MEGA_ATTUNED, &attuned);
    EXPECT_EQ(GetEvolutionTargetSpecies(&mon, EVO_MODE_NORMAL, ITEM_NONE, NULL, &canStop, CHECK_EVO), SPECIES_VENUSAUR_MEGA);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_HELD_ITEM), ITEM_VENUSAURITE);   // checking keeps it
    EXPECT_EQ(GetEvolutionTargetSpecies(&mon, EVO_MODE_NORMAL, ITEM_NONE, NULL, &canStop, DO_EVO), SPECIES_VENUSAUR_MEGA);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_HELD_ITEM), ITEM_NONE);          // evolving uses it up
    // Charizard attuned to X only: Charizardite Y does nothing.
    Make(&mon, SPECIES_CHARIZARD, 50, 0);
    item = ITEM_CHARIZARDITE_Y; SetMonData(&mon, MON_DATA_HELD_ITEM, &item);
    attuned = 1; SetMonData(&mon, MON_DATA_ASC_MEGA_ATTUNED, &attuned);
    EXPECT_EQ(GetEvolutionTargetSpecies(&mon, EVO_MODE_NORMAL, ITEM_NONE, NULL, &canStop, CHECK_EVO), SPECIES_NONE);
    item = ITEM_CHARIZARDITE_X; SetMonData(&mon, MON_DATA_HELD_ITEM, &item);
    EXPECT_EQ(GetEvolutionTargetSpecies(&mon, EVO_MODE_NORMAL, ITEM_NONE, NULL, &canStop, CHECK_EVO), SPECIES_CHARIZARD_MEGA_X);
    // Ivysaur holding Venusaurite still evolves into Venusaur.
    Make(&mon, SPECIES_IVYSAUR, 33, 0);
    item = ITEM_VENUSAURITE; SetMonData(&mon, MON_DATA_HELD_ITEM, &item);
    EXPECT_EQ(GetEvolutionTargetSpecies(&mon, EVO_MODE_NORMAL, ITEM_NONE, NULL, &canStop, CHECK_EVO), SPECIES_VENUSAUR);
    gAscensionMoveListTestOverride = FALSE;
}

TEST("Megas (F039): a permanent Mega stays; a temporary one reverts")
{
    struct Pokemon mon;
    CreateMon(&mon, SPECIES_CHARIZARD_MEGA_X, 50, 0, OTID_STRUCT_PRESET(0));
    gAscensionMoveListTestOverride = TRUE;
    EXPECT_EQ(GetFormChangeTargetSpecies(&mon, FORM_CHANGE_END_BATTLE), SPECIES_CHARIZARD_MEGA_X);
    EXPECT_EQ(GetFormChangeTargetSpecies(&mon, FORM_CHANGE_FAINT), SPECIES_CHARIZARD_MEGA_X);
    // A Mega with a saved pre-battle species (it Mega Evolved in this battle) reverts to it.
    EXPECT(Ascension_TemporaryMegaRevert(FORM_CHANGE_END_BATTLE, SPECIES_CHARIZARD_MEGA_X, SPECIES_CHARIZARD));
    EXPECT(Ascension_TemporaryMegaRevert(FORM_CHANGE_FAINT, SPECIES_CHARIZARD_MEGA_X, SPECIES_CHARIZARD));
    EXPECT(!Ascension_TemporaryMegaRevert(FORM_CHANGE_END_BATTLE, SPECIES_CHARIZARD_MEGA_X, SPECIES_NONE));
    EXPECT(!Ascension_TemporaryMegaRevert(FORM_CHANGE_END_BATTLE, SPECIES_CHARIZARD, SPECIES_CHARMELEON));
    gAscensionMoveListTestOverride = FALSE;
    EXPECT_EQ(GetFormChangeTargetSpecies(&mon, FORM_CHANGE_END_BATTLE), SPECIES_CHARIZARD);    // classic: reverts
}

// D059-1, D059-2: your Pokémon Mega Evolves in battle, which attunes it; after the battle it reverts.
SINGLE_BATTLE_TEST("Megas (F039): a Mega Evolution in battle attunes the Pokémon, which reverts afterwards")
{
    GIVEN {
        gAscensionMoveListTestOverride = TRUE;
        PLAYER(SPECIES_VENUSAUR) { Item(ITEM_VENUSAURITE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_MEGA); }
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_MEGA_EVOLUTION, player);
    } THEN {
        // The battle is over: it Mega Evolved (the animation above), reverted, and stays attuned.
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_VENUSAUR);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_ASC_MEGA_ATTUNED), 1);
    }
}

// Owner playtest (a049): Mega Evolution with Ascension's combat (timeline, energy, command menu) on.
SINGLE_BATTLE_TEST("Megas (F039): Mega Evolution works in a campaign battle")
{
    GIVEN {
        gAscensionMoveListTestOverride = TRUE;
        gAscensionCombatTestOverride = TRUE;
        PLAYER(SPECIES_VENUSAUR) { Item(ITEM_VENUSAURITE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_MEGA); }
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_MEGA_EVOLUTION, player);
    } THEN {
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_ASC_MEGA_ATTUNED), 1);
    }
}
