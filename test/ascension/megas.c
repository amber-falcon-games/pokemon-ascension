#include "global.h"
#include "test/test.h"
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

// Pokémon Ascension F031 (D041-4, D042): any level; where a species has two Megas, its leading
// role picks the one that suits it.
TEST("Megas (F031): a stone makes the Mega at any level, and the role picks between two")
{
    struct Pokemon mon;
    gAscensionMoveListTestOverride = TRUE;
    Make(&mon, SPECIES_CHARIZARD, 36, 0);
    EXPECT_EQ(Ascension_MegaTargetForStone(&mon, ITEM_CHARIZARDITE_Y), SPECIES_CHARIZARD_MEGA_Y);   // no lean: the stone's own
    Make(&mon, SPECIES_CHARIZARD, 50, PACK(0, 60, 10));
    EXPECT_EQ(Ascension_MegaTargetForStone(&mon, ITEM_CHARIZARDITE_Y), SPECIES_CHARIZARD_MEGA_X);   // Defence: the bulkier X
    Make(&mon, SPECIES_CHARIZARD, 50, PACK(60, 10, 0));
    EXPECT_EQ(Ascension_MegaTargetForStone(&mon, ITEM_CHARIZARDITE_X), SPECIES_CHARIZARD_MEGA_Y);   // Assault: Y's Sp. Atk
    Make(&mon, SPECIES_VENUSAUR, 32, PACK(60, 0, 0));
    EXPECT_EQ(Ascension_MegaTargetForStone(&mon, ITEM_VENUSAURITE), SPECIES_VENUSAUR_MEGA);
    Make(&mon, SPECIES_PIKACHU, 60, 0);
    EXPECT_EQ(Ascension_MegaTargetForStone(&mon, ITEM_CHARIZARDITE_X), SPECIES_NONE);
    gAscensionMoveListTestOverride = FALSE;
}

// D042: holding the stone at a level-up Mega Evolves it, and the evolution uses up the stone.
TEST("Megas (F031): holding the stone at a level-up Mega Evolves, using up the stone")
{
    struct Pokemon mon;
    bool32 canStop = TRUE;
    u32 item = ITEM_VENUSAURITE;
    gAscensionMoveListTestOverride = TRUE;
    Make(&mon, SPECIES_VENUSAUR, 33, 0);
    EXPECT_EQ(GetEvolutionTargetSpecies(&mon, EVO_MODE_NORMAL, ITEM_NONE, NULL, &canStop, CHECK_EVO), SPECIES_NONE);   // no stone held
    SetMonData(&mon, MON_DATA_HELD_ITEM, &item);
    EXPECT_EQ(GetEvolutionTargetSpecies(&mon, EVO_MODE_NORMAL, ITEM_NONE, NULL, &canStop, CHECK_EVO), SPECIES_VENUSAUR_MEGA);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_HELD_ITEM), ITEM_VENUSAURITE);   // checking keeps it
    EXPECT_EQ(GetEvolutionTargetSpecies(&mon, EVO_MODE_NORMAL, ITEM_NONE, NULL, &canStop, DO_EVO), SPECIES_VENUSAUR_MEGA);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_HELD_ITEM), ITEM_NONE);          // evolving uses it up
    Make(&mon, SPECIES_IVYSAUR, 33, 0);
    SetMonData(&mon, MON_DATA_HELD_ITEM, &item);
    EXPECT_EQ(GetEvolutionTargetSpecies(&mon, EVO_MODE_NORMAL, ITEM_NONE, NULL, &canStop, CHECK_EVO), SPECIES_VENUSAUR);   // not its stone yet
    gAscensionMoveListTestOverride = FALSE;
    item = ITEM_VENUSAURITE;
    Make(&mon, SPECIES_VENUSAUR, 33, 0);
    SetMonData(&mon, MON_DATA_HELD_ITEM, &item);
    EXPECT_EQ(GetEvolutionTargetSpecies(&mon, EVO_MODE_NORMAL, ITEM_NONE, NULL, &canStop, CHECK_EVO), SPECIES_NONE);   // classic: battle-only
}

TEST("Megas (F031): a Mega does not revert after battle or on fainting")
{
    struct Pokemon mon;
    CreateMon(&mon, SPECIES_CHARIZARD_MEGA_X, 50, 0, OTID_STRUCT_PRESET(0));
    gAscensionMoveListTestOverride = TRUE;
    EXPECT_EQ(GetFormChangeTargetSpecies(&mon, FORM_CHANGE_END_BATTLE), SPECIES_CHARIZARD_MEGA_X);
    EXPECT_EQ(GetFormChangeTargetSpecies(&mon, FORM_CHANGE_FAINT), SPECIES_CHARIZARD_MEGA_X);
    gAscensionMoveListTestOverride = FALSE;
    EXPECT_EQ(GetFormChangeTargetSpecies(&mon, FORM_CHANGE_END_BATTLE), SPECIES_CHARIZARD);    // classic: reverts
}
