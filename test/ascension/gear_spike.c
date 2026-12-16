#include "global.h"
#include "test/test.h"
#include "ascension_gear_spike.h"
#include "ascension_moves.h"
#include "ascension_progression.h"
#include "load_save.h"
#include "pokemon.h"
#include "pokemon_storage_system.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/species.h"

// Pokémon Ascension F051 spike (feasibility only): an Ember-gated Flamethrower tutor. (The spike's
// move-granting gear became F055 Move Cores: test/ascension/move_cores.c.) Real trees: Charmander's Ember branch is
// Ember 4 -> Fire Fang 17 -> Flamethrower 24 -> [Flare Blitz | Inferno] 40.

static struct Pokemon *Setup(u32 species, u32 level)
{
    gAscensionMoveListTestOverride = TRUE;
    gAscensionTalentGatesTestOverride = FALSE;
    gAscensionGearSpikeTestOverride = TRUE;
    ZeroPlayerPartyMons();
    CreateMon(&gParties[B_TRAINER_PLAYER][0], species, level, 0, OTID_STRUCT_PRESET(0));
    gPartiesCount[B_TRAINER_PLAYER] = 1;
    return &gParties[B_TRAINER_PLAYER][0];
}

static void Done(void)
{
    gAscensionGearSpikeTestOverride = FALSE;
    gAscensionMoveListTestOverride = FALSE;
}

TEST("Gear spike (F051): Flamethrower's tutor wants a learned Ember and names what is missing")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon *mon = Setup(SPECIES_CHARMANDER, 10);
    u16 need;
    EXPECT_EQ(AscTutor_Check(mon, MOVE_FLAMETHROWER, &need), ASC_TUTOR_OK);   // Ember learned at Lv 4
    EXPECT_EQ(need, MOVE_EMBER);
    mon = Setup(SPECIES_CHARMANDER, 2);
    EXPECT_EQ(AscTutor_Check(mon, MOVE_FLAMETHROWER, &need), ASC_TUTOR_MISSING);
    EXPECT_EQ(need, MOVE_EMBER);
    // A direct grant past Ember (F050) skips it: the tutor does not count a skipped Ember.
    EXPECT_EQ(Ascension_TeachMove(mon, MOVE_FIRE_FANG, TALENT_SLOT_ASK), TALENT_TEACH_JUMPED);
    EXPECT_EQ(Ascension_MoveLearnState(mon, MOVE_EMBER), ASC_LEARN_SKIPPED);
    EXPECT_EQ(AscTutor_Check(mon, MOVE_FLAMETHROWER, &need), ASC_TUTOR_SKIPPED);
    // Levelling past Ember's level does not make it learned.
    {
        u32 exp = gExperienceTables[gSpeciesInfo[SPECIES_CHARMANDER].growthRate][12];
        SetMonData(mon, MON_DATA_EXP, &exp);
        CalculateMonStats(mon);
    }
    EXPECT_EQ(AscTutor_Check(mon, MOVE_FLAMETHROWER, &need), ASC_TUTOR_SKIPPED);
    // A learned Ember before a jump still counts.
    mon = Setup(SPECIES_CHARMANDER, 10);
    EXPECT_EQ(Ascension_TeachMove(mon, MOVE_FIRE_FANG, TALENT_SLOT_ASK), TALENT_TEACH_JUMPED);
    EXPECT_EQ(AscTutor_Check(mon, MOVE_FLAMETHROWER, &need), ASC_TUTOR_OK);
    // Not compatible at all.
    mon = Setup(SPECIES_MAGIKARP, 20);
    EXPECT_EQ(AscTutor_Check(mon, MOVE_FLAMETHROWER, &need), ASC_TUTOR_CANT_LEARN);
    Done();
}

TEST("Gear spike (F051): with the spike off, tutors need nothing")
{
    struct Pokemon *mon = Setup(SPECIES_CHARMANDER, 2);
    u16 need;
    gAscensionGearSpikeTestOverride = FALSE;
    EXPECT_EQ(AscTutor_Check(mon, MOVE_FLAMETHROWER, &need), ASC_TUTOR_OK);
    EXPECT_EQ(Ascension_TrackedMoveIndex(SPECIES_CHARMANDER, MOVE_EMBER), -1);
    Done();
}

