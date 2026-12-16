#include "global.h"
#include "test/test.h"
#include "ascension_moves.h"
#include "pokemon.h"
#include "constants/moves.h"
#include "constants/species.h"

// Pokémon Ascension F061 (D113-12b): after evolving, a branch past a fork it never chose at is
// offered on the branch choice screen (Ascension_NextEvolutionFork); a fork the old branch's moves
// already settle is not.

static void Evolve(struct Pokemon *mon, u32 from, u32 to)
{
    SetMonData(mon, MON_DATA_SPECIES, &to);
    Ascension_OnEvolve(mon, from);
}

TEST("Branch choice (F061): evolving past a new branch's fork offers its options")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    struct TalentGrowth growth;
    bool32 found = FALSE;
    CreateMon(&mon, SPECIES_TREECKO, 16, 0, OTID_STRUCT_PRESET(0));
    Evolve(&mon, SPECIES_TREECKO, SPECIES_GROVYLE);
    while (Ascension_NextEvolutionFork(&mon, &growth))
    {
        if (growth.options[0] == MOVE_FURY_CUTTER)
        {
            found = TRUE;
            EXPECT_EQ(growth.count, 2);
            EXPECT_EQ(growth.options[1], MOVE_X_SCISSOR);
            EXPECT_EQ(growth.from, MOVE_NONE);   // a branch Treecko didn't have
            EXPECT_LT(Ascension_GetTalentChoice(&mon, growth.source), 2);
        }
    }
    EXPECT(found);
    EXPECT(!Ascension_NextEvolutionFork(&mon, &growth));   // each is offered once
}

TEST("Branch choice (F061): a fork the old branch's moves settle is not offered")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    struct TalentGrowth growth;
    CreateMon(&mon, SPECIES_TORCHIC, 16, 0, OTID_STRUCT_PRESET(0));
    Evolve(&mon, SPECIES_TORCHIC, SPECIES_COMBUSKEN);
    // Combusken's branch 0 (Scratch / Quick Attack) and branch 2 (Ember / Flamethrower) follow
    // the moves Torchic already had on those branches.
    while (Ascension_NextEvolutionFork(&mon, &growth))
    {
        EXPECT_NE(growth.source, 0);
        EXPECT_NE(growth.source, 2);
    }
}

TEST("Branch choice (F061): an evolution with no new fork offers nothing")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    struct TalentGrowth growth;
    CreateMon(&mon, SPECIES_POOCHYENA, 18, 0, OTID_STRUCT_PRESET(0));
    Evolve(&mon, SPECIES_POOCHYENA, SPECIES_POOCHYENA);   // same species: nothing changes
    EXPECT(!Ascension_NextEvolutionFork(&mon, &growth));
}
