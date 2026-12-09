#include "global.h"
#include "test/battle.h"
#include "ascension_moves.h"
#include "ascension_progression.h"
#include "ascension_relic_quest.h"
#include "event_data.h"
#include "constants/flags.h"

// Owner playtest (2026-12-09): battles last longer since F040, so experience is raised. With the
// combat overhaul on, a wild Pokémon gives 2x and a trainer's Pokémon 3x (2x times Gen 3's 1.5x
// trainer bonus). ASCENSION_EXP_WILD_PERCENT and ASCENSION_EXP_TRAINER_PERCENT.

WILD_BATTLE_TEST("Experience: a wild Pokémon gives 2x in Ascension battles", s32 exp)
{
    u32 combat;
    PARAMETRIZE { combat = FALSE; }
    PARAMETRIZE { combat = TRUE; }
    GIVEN {
        gAscensionCombatTestOverride = combat;
        PLAYER(SPECIES_WOBBUFFET) { Level(20); }
        OPPONENT(SPECIES_CATERPIE) { Level(10); HP(1); }
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH); }
    } SCENE {
        MESSAGE("The wild Caterpie fainted!");
        EXPERIENCE_BAR(player, captureGainedExp: &results[i].exp);
    } FINALLY {
        EXPECT_EQ(ASCENSION_EXP_WILD_PERCENT, 200);
        EXPECT_MUL_EQ(results[0].exp, Q_4_12(2.0), results[1].exp);
    }
}

// On Easy, trainers' levels are not raised (D072-1), so the two battles differ only in experience.
SINGLE_BATTLE_TEST("Experience: a trainer's Pokémon gives 3x in Ascension battles", s32 exp)
{
    u32 combat;
    PARAMETRIZE { combat = FALSE; }
    PARAMETRIZE { combat = TRUE; }
    GIVEN {
        gAscensionCombatTestOverride = combat;
        Ascension_SetDifficulty(DIFFICULTY_EASY);
        PLAYER(SPECIES_WOBBUFFET) { Level(20); }
        OPPONENT(SPECIES_CATERPIE) { Level(10); HP(1); }
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH); }
    } THEN {
        results[i].exp = GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_EXP)
                       - gExperienceTables[gSpeciesInfo[SPECIES_WOBBUFFET].growthRate][20];
        Ascension_SetDifficulty(DIFFICULTY_NORMAL);
    } FINALLY {
        EXPECT_EQ(ASCENSION_EXP_TRAINER_PERCENT, 300);
        EXPECT_MUL_EQ(results[0].exp, Q_4_12(3.0), results[1].exp);
    }
}

// D081 (owner, 2026-12-09): gym leaders and bosses scale with their HP layers too. Checked on the
// scripted Iron Valiant boss, the one layered wild battle (gym and boss layers need a campaign
// trainer battle, which the test runner does not start).
WILD_BATTLE_TEST("Experience: a layered boss gives its layers times as much", s32 exp)
{
    u32 boss;
    PARAMETRIZE { boss = FALSE; }
    PARAMETRIZE { boss = TRUE; }
    GIVEN {
        gAscensionCombatTestOverride = TRUE;
        if (boss)
            FlagSet(FLAG_ASC_IV_BOSS_BATTLE);
        else
            FlagClear(FLAG_ASC_IV_BOSS_BATTLE);
        // Layers multiply max HP at battle start, so the boss is knocked out by one big hit instead.
        PLAYER(SPECIES_MEWTWO) { Level(50); Moves(MOVE_PSYCHIC); }
        OPPONENT(SPECIES_CATERPIE) { Level(10); }
    } WHEN {
        TURN { MOVE(player, MOVE_PSYCHIC); }
    } THEN {
        results[i].exp = GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_EXP)
                       - gExperienceTables[gSpeciesInfo[SPECIES_MEWTWO].growthRate][50];
        FlagClear(FLAG_ASC_IV_BOSS_BATTLE);
    } FINALLY {
        EXPECT_GT(ASC_BOSS_IV_LAYERS, 1);
        EXPECT_GT(results[0].exp, 0);
        EXPECT_EQ(results[0].exp * ASC_BOSS_IV_LAYERS, results[1].exp);
    }
}
