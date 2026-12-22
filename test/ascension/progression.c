#include "global.h"
#include "test/test.h"
#include "constants/opponents.h"
#include "ascension_moves.h"
#include "pokemon.h"
#include "event_data.h"
#include "ascension_progression.h"

// Pokémon Ascension F027 (D039) progression, as left by F071 (D121): roles, role affinity and mastery
// pips are gone. Talent nodes open by level and prerequisites; there are no EVs with the move library.

TEST("Progression (F071): with the move library on there are no EVs")
{
    struct Pokemon mon;
    u32 ev = 100;
    gAscensionMoveListTestOverride = TRUE;
    CreateMon(&mon, SPECIES_MACHAMP, 50, 0, OTID_STRUCT_PRESET(0));
    SetMonData(&mon, MON_DATA_ATK_EV, &ev);              // EV writes do nothing
    EXPECT_EQ(GetMonData(&mon, MON_DATA_ATK_EV), 0);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_HP_EV), 0);
    gAscensionMoveListTestOverride = FALSE;
    SetMonData(&mon, MON_DATA_ATK_EV, &ev);              // classic mode: real EVs again
    EXPECT_EQ(GetMonData(&mon, MON_DATA_ATK_EV), 100);
}

static bool32 TreeHasMove(struct Pokemon *mon, u16 move)
{
    u16 list[MAX_BATTLE_MOVES];
    u32 i, count = Ascension_BuildTalentList(mon, list, NULL);
    for (i = 0; i < count; i++)
        if (list[i] == move)
            return TRUE;
    return FALSE;
}

// Squirtle's branch 1: Water Gun (Lv 3) -> Water Pulse (Lv 15) -> Hydro Pump (Lv 33).
TEST("Progression (F071): an upgrade needs only its level")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    gAscensionMoveListTestOverride = TRUE;
    CreateMon(&mon, SPECIES_SQUIRTLE, 14, 0, OTID_STRUCT_PRESET(0));
    EXPECT(TreeHasMove(&mon, MOVE_WATER_GUN));
    CreateMon(&mon, SPECIES_SQUIRTLE, 15, 0, OTID_STRUCT_PRESET(0));
    EXPECT(TreeHasMove(&mon, MOVE_WATER_PULSE));
    EXPECT(!TreeHasMove(&mon, MOVE_WATER_GUN));
    CreateMon(&mon, SPECIES_SQUIRTLE, 32, 0, OTID_STRUCT_PRESET(0));
    EXPECT(TreeHasMove(&mon, MOVE_WATER_PULSE));
    CreateMon(&mon, SPECIES_SQUIRTLE, 33, 0, OTID_STRUCT_PRESET(0));
    EXPECT(TreeHasMove(&mon, MOVE_HYDRO_PUMP));
    gAscensionMoveListTestOverride = FALSE;
}

// Mudkip's branch 5: Growl, then at Lv 12 a branch point: Protect or Supersonic. The player picks;
// opponents and paths without the menu take the first option.
TEST("Progression (F071): at a branch point the default is the first option")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    struct TalentGrowth growth;
    struct AscGate before;
    u32 iter = 0;
    bool32 found = FALSE;
    gAscensionMoveListTestOverride = TRUE;
    CreateMon(&mon, SPECIES_MUDKIP, 12, 0, OTID_STRUCT_PRESET(0));
    Ascension_MonGate(&mon, &before);
    before.level = 11;
    while (!found && Ascension_NextTalentGrowthFrom(&mon, &before, 12, &iter, &growth))
        found = (growth.source == 4);
    EXPECT(found);
    EXPECT_EQ(growth.count, 2);
    EXPECT_EQ(Ascension_DefaultGrowthOption(&mon, &growth), 0);
    EXPECT_EQ(growth.options[0], MOVE_PROTECT);
    gAscensionMoveListTestOverride = FALSE;
}

TEST("Progression (F071): no growth at the same level")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    struct TalentGrowth growth;
    struct AscGate before;
    u32 iter = 0;
    gAscensionMoveListTestOverride = TRUE;
    CreateMon(&mon, SPECIES_SQUIRTLE, 20, 0, OTID_STRUCT_PRESET(0));
    Ascension_MonGate(&mon, &before);
    EXPECT(!Ascension_NextTalentGrowthFrom(&mon, &before, 20, &iter, &growth));
    before.level = 14;   // from Lv 14 to 20: Water Pulse (Lv 15) grows
    iter = 0;
    EXPECT(Ascension_NextTalentGrowthFrom(&mon, &before, 20, &iter, &growth));
    EXPECT_EQ(growth.from, MOVE_WATER_GUN);
    EXPECT_EQ(growth.options[0], MOVE_WATER_PULSE);
    gAscensionMoveListTestOverride = FALSE;
}

// Machamp's ability nodes: No Guard (Lv 25), Steadfast (Lv 40). It starts Guts.
TEST("Progression (F071): the ability is the latest ability node its level reaches")
{
    struct Pokemon mon;
    gAscensionMoveListTestOverride = TRUE;
    CreateMon(&mon, SPECIES_MACHAMP, 24, 0, OTID_STRUCT_PRESET(0));
    EXPECT_EQ(GetMonAbility(&mon), ABILITY_GUTS);
    CreateMon(&mon, SPECIES_MACHAMP, 30, 0, OTID_STRUCT_PRESET(0));
    EXPECT_EQ(GetMonAbility(&mon), ABILITY_NO_GUARD);
    CreateMon(&mon, SPECIES_MACHAMP, 50, 0, OTID_STRUCT_PRESET(0));
    EXPECT_EQ(GetMonAbility(&mon), ABILITY_STEADFAST);
    gAscensionMoveListTestOverride = FALSE;
}

// An old save's Pokémon: real EVs (HP 4, Atk 252, Spe 252) and contest data in the fields the
// talent data now uses. Migrated once: the EV bytes, mastery and contest fields are cleared.
TEST("Progression (F071): migrating an old save clears EVs and contest data")
{
    struct Pokemon mon;
    u32 hp = 4, atk = 252, spe = 252, cool = 90, ribbon = 3;
    CreateMon(&mon, SPECIES_MACHAMP, 50, 0, OTID_STRUCT_PRESET(0));
    gAscensionMoveListTestOverride = FALSE;   // an old save: classic EVs
    SetMonData(&mon, MON_DATA_HP_EV, &hp);
    SetMonData(&mon, MON_DATA_ATK_EV, &atk);
    SetMonData(&mon, MON_DATA_SPEED_EV, &spe);
    SetMonData(&mon, MON_DATA_COOL, &cool);
    SetMonData(&mon, MON_DATA_SMART_RIBBON, &ribbon);
    gAscensionMoveListTestOverride = TRUE;
    Ascension_MigrateBoxMon(&mon.box);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_ASC_AFFINITY), 0);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_ASC_MASTERY), 0);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_COOL), 0);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_ASC_FATIGUE), 0);         // full energy
    gAscensionMoveListTestOverride = FALSE;
    EXPECT_EQ(GetMonData(&mon, MON_DATA_SPEED_EV), 0);
}

// F032c (D046-2): wild levels rise by half the gap to the party's median level (up to +10) once
// the party outgrows the route, and never drop.
TEST("Progression (F032c): wild levels scale gently with the party's median level")
{
    EXPECT_EQ(Ascension_ScaledWildLevel(10, 0), 10);    // no party
    EXPECT_EQ(Ascension_ScaledWildLevel(10, 8), 10);    // a fresh, lower team: the route's level
    EXPECT_EQ(Ascension_ScaledWildLevel(10, 10), 10);
    EXPECT_EQ(Ascension_ScaledWildLevel(10, 20), 15);   // half the gap
    EXPECT_EQ(Ascension_ScaledWildLevel(10, 50), 20);   // capped at +10
    EXPECT_EQ(Ascension_ScaledWildLevel(98, 100), 99);
}

TEST("Progression (F032c): the party's median level leaves out eggs")
{
    u32 egg = TRUE;
    ZeroPlayerPartyMons();
    CreateMon(&gParties[B_TRAINER_PLAYER][0], SPECIES_MUDKIP, 30, 0, OTID_STRUCT_PRESET(0));
    CreateMon(&gParties[B_TRAINER_PLAYER][1], SPECIES_TAILLOW, 10, 0, OTID_STRUCT_PRESET(0));
    CreateMon(&gParties[B_TRAINER_PLAYER][2], SPECIES_ZIGZAGOON, 20, 0, OTID_STRUCT_PRESET(0));
    EXPECT_EQ(Ascension_PartyMedianLevel(), 20);
    CreateMon(&gParties[B_TRAINER_PLAYER][3], SPECIES_WURMPLE, 5, 0, OTID_STRUCT_PRESET(0));
    EXPECT_EQ(Ascension_PartyMedianLevel(), 10);   // 5, 10, 20, 30: the lower middle
    SetMonData(&gParties[B_TRAINER_PLAYER][3], MON_DATA_IS_EGG, &egg);
    EXPECT_EQ(Ascension_PartyMedianLevel(), 20);
    ZeroPlayerPartyMons();
}

// F033b (D049): gym leaders keep a signature boss style (until F071 their role identity, D046-4).
TEST("Progression (F071): gym leaders have boss styles, others none")
{
    EXPECT_EQ(Ascension_BossStyle(TRAINER_ROXANNE_1, 0), ASC_BOSS_STYLE_GUARD);
    EXPECT_EQ(Ascension_BossStyle(TRAINER_ROXANNE_5, 0), ASC_BOSS_STYLE_GUARD);
    EXPECT_EQ(Ascension_BossStyle(TRAINER_BRAWLY_3, 0), ASC_BOSS_STYLE_OFFENCE);
    EXPECT_EQ(Ascension_BossStyle(TRAINER_WATTSON_1, 0), ASC_BOSS_STYLE_TRAP);
    EXPECT_EQ(Ascension_BossStyle(TRAINER_NORMAN_1, 0), ASC_BOSS_STYLE_NONE);   // balanced
    EXPECT_EQ(Ascension_BossStyle(TRAINER_JUAN_5, 0), ASC_BOSS_STYLE_TRAP);
    EXPECT_EQ(Ascension_BossStyle(TRAINER_ROXANNE_1 - 1, 0), ASC_BOSS_STYLE_NONE);
}

// F032e (D046-1): the player's difficulty. An unset variable (saves from before it) is Normal.
TEST("Progression (F032e): difficulty is stored with Normal as the default, and shifts trainers")
{
    VarSet(VAR_ASCENSION_DIFFICULTY, 0);
    EXPECT_EQ(Ascension_GetDifficulty(), DIFFICULTY_NORMAL);
    Ascension_SetDifficulty(DIFFICULTY_HARD);
    EXPECT_EQ(Ascension_GetDifficulty(), DIFFICULTY_HARD);
    Ascension_SetDifficulty(DIFFICULTY_EASY);
    EXPECT_EQ(Ascension_GetDifficulty(), DIFFICULTY_EASY);
    Ascension_SetDifficulty(DIFFICULTY_NORMAL);
    EXPECT_EQ(VarGet(VAR_ASCENSION_DIFFICULTY), 0);
    // F040 (D072-1): Easy +0%, Normal +10%, Hard +20% (rounded, at least 1).
    EXPECT_EQ(Ascension_DifficultyLevelShift(DIFFICULTY_EASY, 40), 0);
    EXPECT_EQ(Ascension_DifficultyLevelShift(DIFFICULTY_NORMAL, 5), 1);
    EXPECT_EQ(Ascension_DifficultyLevelShift(DIFFICULTY_NORMAL, 40), 4);
    EXPECT_EQ(Ascension_DifficultyLevelShift(DIFFICULTY_HARD, 40), 8);
    EXPECT_EQ(Ascension_DifficultyLevelShift(DIFFICULTY_HARD, 5), 1);
}

// D047: Tate & Liza's Pokémon alternate offence and guard: each pair sent out together has one of
// each, and the team is half and half.
TEST("Progression (F032b): Tate & Liza are a yin and yang of offence and guard")
{
    u32 slot, offence = 0, guard = 0;
    for (slot = 0; slot < 4; slot++)
    {
        if (Ascension_BossStyle(TRAINER_TATE_AND_LIZA_1, slot) == ASC_BOSS_STYLE_OFFENCE)
            offence++;
        else if (Ascension_BossStyle(TRAINER_TATE_AND_LIZA_1, slot) == ASC_BOSS_STYLE_GUARD)
            guard++;
    }
    EXPECT_EQ(offence, 2);
    EXPECT_EQ(guard, 2);
    EXPECT_NE(Ascension_BossStyle(TRAINER_TATE_AND_LIZA_1, 0), Ascension_BossStyle(TRAINER_TATE_AND_LIZA_1, 1));
    EXPECT_NE(Ascension_BossStyle(TRAINER_TATE_AND_LIZA_1, 2), Ascension_BossStyle(TRAINER_TATE_AND_LIZA_1, 3));
    EXPECT_EQ(Ascension_BossStyle(TRAINER_TATE_AND_LIZA_1, 3), ASC_BOSS_STYLE_OFFENCE);   // Solrock, Tate's sun
    EXPECT_EQ(Ascension_BossStyle(TRAINER_TATE_AND_LIZA_1, 2), ASC_BOSS_STYLE_GUARD);     // Lunatone, Liza's moon
}
