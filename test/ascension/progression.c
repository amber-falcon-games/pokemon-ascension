#include "global.h"
#include "test/test.h"
#include "constants/opponents.h"
#include "ascension_moves.h"
#include "pokemon.h"
#include "event_data.h"
#include "ascension_moves.h"
#include "ascension_progression.h"

// Pokémon Ascension F027 (D039): role affinity, its caps, and the EVs derived from it.
#define PACK(a, d, t) ((a) | ((d) << 8) | ((t) << 16))

TEST("Progression (F027): affinity rises per role, capped at 255 per role and 510 in total")
{
    u32 p = 0;
    p = Ascension_AffinityAdd(p, ASC_ROLE_ASSAULT, 10);
    p = Ascension_AffinityAdd(p, ASC_ROLE_TACTICS, 3);
    EXPECT_EQ(Ascension_AffinityOf(p, ASC_ROLE_ASSAULT), 10);
    EXPECT_EQ(Ascension_AffinityOf(p, ASC_ROLE_DEFENCE), 0);
    EXPECT_EQ(Ascension_AffinityOf(p, ASC_ROLE_TACTICS), 3);
    EXPECT_EQ(Ascension_AffinityOf(Ascension_AffinityAdd(PACK(250, 0, 0), ASC_ROLE_ASSAULT, 20), ASC_ROLE_ASSAULT), 255);
    p = Ascension_AffinityAdd(PACK(255, 250, 0), ASC_ROLE_TACTICS, 20);   // total full at 510
    EXPECT_EQ(Ascension_AffinityOf(p, ASC_ROLE_TACTICS), 5);
    EXPECT_EQ(Ascension_AffinityTotal(p), 510);
}

TEST("Progression (F027): the leading role is the highest affinity; none when all are 0")
{
    EXPECT_EQ(Ascension_LeadingRole(0), ASC_ROLE_COUNT);
    EXPECT_EQ(Ascension_LeadingRole(PACK(5, 9, 2)), ASC_ROLE_DEFENCE);
    EXPECT_EQ(Ascension_LeadingRole(PACK(4, 4, 4)), ASC_ROLE_ASSAULT);   // ties: the earlier role
}

TEST("Progression (F027): EVs are derived from the role mix")
{
    // Machamp: Attack 130 > Sp. Atk 65. Assault feeds Attack and Speed.
    EXPECT_EQ(Ascension_DerivedEv(SPECIES_MACHAMP, PACK(255, 0, 0), STAT_ATK), 170);
    EXPECT_EQ(Ascension_DerivedEv(SPECIES_MACHAMP, PACK(255, 0, 0), STAT_SPATK), 0);
    EXPECT_EQ(Ascension_DerivedEv(SPECIES_MACHAMP, PACK(255, 0, 0), STAT_SPEED), 85);
    // Alakazam: Sp. Atk is the higher attacking stat.
    EXPECT_EQ(Ascension_DerivedEv(SPECIES_ALAKAZAM, PACK(255, 0, 0), STAT_SPATK), 170);
    EXPECT_EQ(Ascension_DerivedEv(SPECIES_ALAKAZAM, PACK(255, 0, 0), STAT_ATK), 0);
    // Defence: a third each to HP, Defense and Sp. Def. Tactics: Speed, plus HP and Sp. Def.
    EXPECT_EQ(Ascension_DerivedEv(SPECIES_MACHAMP, PACK(0, 255, 0), STAT_DEF), 85);
    EXPECT_EQ(Ascension_DerivedEv(SPECIES_MACHAMP, PACK(0, 255, 0), STAT_HP), 85);
    EXPECT_EQ(Ascension_DerivedEv(SPECIES_MACHAMP, PACK(0, 0, 200), STAT_SPEED), 100);
    EXPECT_EQ(Ascension_DerivedEv(SPECIES_MACHAMP, PACK(0, 0, 200), STAT_SPDEF), 50);
    EXPECT_EQ(Ascension_DerivedEv(SPECIES_MACHAMP, PACK(0, 120, 200), STAT_SPDEF), 90);
}

TEST("Progression (F027): with the move library on, the EV bytes hold affinity and EVs are derived")
{
    struct Pokemon mon;
    u32 affinity = PACK(0, 0, 0), ev = 100, mastery = 0x123456;
    gAscensionMoveListTestOverride = TRUE;
    CreateMon(&mon, SPECIES_MACHAMP, 50, 0, OTID_STRUCT_PRESET(0));
    SetMonData(&mon, MON_DATA_ATK_EV, &ev);              // EV writes do nothing
    EXPECT_EQ(GetMonData(&mon, MON_DATA_ATK_EV), 0);
    Ascension_GainAffinity(&mon, ASC_ROLE_ASSAULT, 30);
    Ascension_GainAffinity(&mon, ASC_ROLE_DEFENCE, 9);
    affinity = GetMonData(&mon, MON_DATA_ASC_AFFINITY);
    EXPECT_EQ(affinity, PACK(30, 9, 0));
    EXPECT_EQ(GetMonData(&mon, MON_DATA_ATK_EV), 20);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_HP_EV), 3);
    SetMonData(&mon, MON_DATA_ASC_MASTERY, &mastery);    // pips live in the other three bytes
    EXPECT_EQ(GetMonData(&mon, MON_DATA_ASC_MASTERY), 0x123456);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_ASC_AFFINITY), PACK(30, 9, 0));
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

static void SetGate(struct Pokemon *mon, u32 affinity, u32 mastery)
{
    SetMonData(mon, MON_DATA_ASC_AFFINITY, &affinity);
    SetMonData(mon, MON_DATA_ASC_MASTERY, &mastery);
}

// Squirtle's branch 1 (Assault): Water Gun (Lv 3) -> Water Pulse (Lv 15) -> Hydro Pump (Lv 33).
TEST("Progression (F027): an upgrade needs the level, mastery pips and, past Lv 15, role affinity")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    gAscensionMoveListTestOverride = TRUE;
    gAscensionTalentGatesTestOverride = TRUE;
    CreateMon(&mon, SPECIES_SQUIRTLE, 20, 0, OTID_STRUCT_PRESET(0));
    SetGate(&mon, 0, 0);
    EXPECT(TreeHasMove(&mon, MOVE_WATER_GUN));           // no mastery yet
    SetGate(&mon, 0, 1);                                 // 1 pip on branch 1
    EXPECT(TreeHasMove(&mon, MOVE_WATER_PULSE));
    EXPECT(!TreeHasMove(&mon, MOVE_WATER_GUN));
    CreateMon(&mon, SPECIES_SQUIRTLE, 35, 0, OTID_STRUCT_PRESET(0));
    SetGate(&mon, PACK(99, 0, 0), 3);                    // 3 pips, Assault 99: not enough for Lv 33
    EXPECT(TreeHasMove(&mon, MOVE_WATER_PULSE));
    SetGate(&mon, PACK(100, 0, 0), 3);
    EXPECT(TreeHasMove(&mon, MOVE_HYDRO_PUMP));
    SetGate(&mon, PACK(100, 0, 0), 2);                   // but 3 pips are needed for the 2nd upgrade
    EXPECT(TreeHasMove(&mon, MOVE_WATER_PULSE));
    gAscensionTalentGatesTestOverride = FALSE;
    gAscensionMoveListTestOverride = FALSE;
}

// Mudkip's branch 5 (Tactics): Growl, then at Lv 12 a branch point: Protect or Supersonic.
TEST("Progression (F027): at a branch point, the leading role picks the option")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    struct TalentGrowth growth;
    struct AscGate before;
    u32 iter = 0, mastery = 1u << (3 * 4);   // 1 pip on branch 5
    bool32 found = FALSE;
    gAscensionMoveListTestOverride = TRUE;
    gAscensionTalentGatesTestOverride = TRUE;
    CreateMon(&mon, SPECIES_MUDKIP, 12, 0, OTID_STRUCT_PRESET(0));
    SetGate(&mon, PACK(0, 9, 3), mastery);   // Defence leads
    Ascension_MonGate(&mon, &before);
    before.level = 11;
    while (!found && Ascension_NextTalentGrowthFrom(&mon, &before, 12, &iter, &growth))
        found = (growth.source == 4);
    EXPECT(found);
    EXPECT_EQ(growth.count, 2);
    EXPECT_EQ(growth.options[Ascension_RoleGrowthOption(&mon, &growth)], MOVE_PROTECT);
    SetGate(&mon, PACK(0, 3, 9), mastery);   // Tactics leads
    EXPECT_EQ(growth.options[Ascension_RoleGrowthOption(&mon, &growth)], MOVE_SUPERSONIC);
    gAscensionTalentGatesTestOverride = FALSE;
    gAscensionMoveListTestOverride = FALSE;
}

TEST("Progression (F027): growth shows from mastery alone, at the same level")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    struct TalentGrowth growth;
    struct AscGate before;
    u32 iter = 0;
    gAscensionMoveListTestOverride = TRUE;
    gAscensionTalentGatesTestOverride = TRUE;
    CreateMon(&mon, SPECIES_SQUIRTLE, 20, 0, OTID_STRUCT_PRESET(0));
    SetGate(&mon, 0, 0);
    Ascension_MonGate(&mon, &before);   // the snapshot: no pips
    SetGate(&mon, 0, 1);                // a pip earned in battle
    EXPECT(Ascension_NextTalentGrowthFrom(&mon, &before, 20, &iter, &growth));
    EXPECT_EQ(growth.from, MOVE_WATER_GUN);
    EXPECT_EQ(growth.options[0], MOVE_WATER_PULSE);
    EXPECT(!Ascension_NextTalentGrowthFrom(&mon, &before, 20, &iter, &growth));
    gAscensionTalentGatesTestOverride = FALSE;
    gAscensionMoveListTestOverride = FALSE;
}

// Machamp's ability nodes: No Guard (Tactics, Lv 25), Steadfast (Assault, Lv 40). It starts Guts.
TEST("Progression (F027): the ability is the latest unlocked ability node")
{
    struct Pokemon mon;
    gAscensionMoveListTestOverride = TRUE;
    gAscensionTalentGatesTestOverride = TRUE;
    CreateMon(&mon, SPECIES_MACHAMP, 50, 0, OTID_STRUCT_PRESET(0));
    SetGate(&mon, 0, 0);
    EXPECT_EQ(GetMonAbility(&mon), ABILITY_GUTS);
    SetGate(&mon, PACK(0, 0, 40), 0);           // Tactics 40: No Guard (Lv 25 tier)
    EXPECT_EQ(GetMonAbility(&mon), ABILITY_NO_GUARD);
    SetGate(&mon, PACK(100, 0, 40), 0);         // Assault 100: Steadfast (Lv 40 tier), the latest
    EXPECT_EQ(GetMonAbility(&mon), ABILITY_STEADFAST);
    gAscensionTalentGatesTestOverride = FALSE;
    gAscensionMoveListTestOverride = FALSE;
}

TEST("Progression (F027d): an opponent's affinity grows with level and leans on its base stats")
{
    u32 machamp = Ascension_OpponentAffinity(SPECIES_MACHAMP, 50), snorlax = Ascension_OpponentAffinity(SPECIES_SNORLAX, 50);
    EXPECT_LE(Ascension_AffinityTotal(machamp), 300);
    EXPECT_GE(Ascension_AffinityTotal(machamp), 297);   // 6 a level (rounding)
    EXPECT_EQ(Ascension_LeadingRole(machamp), ASC_ROLE_ASSAULT);
    EXPECT_EQ(Ascension_LeadingRole(snorlax), ASC_ROLE_DEFENCE);
    EXPECT_LE(Ascension_AffinityTotal(Ascension_OpponentAffinity(SPECIES_MACHAMP, 100)), ASC_AFFINITY_TOTAL_MAX);
}

// An old save's Pokémon: real EVs (HP 4, Atk 252, Spe 252) and contest data in the fields the
// talent data now uses. Migrated once: EVs become affinity, mastery and contest fields are cleared.
TEST("Progression (F027d): migrating an old save turns EVs into affinity and clears contest data")
{
    struct Pokemon mon;
    u32 hp = 4, atk = 252, spe = 252, cool = 90, ribbon = 3, v;
    CreateMon(&mon, SPECIES_MACHAMP, 50, 0, OTID_STRUCT_PRESET(0));
    gAscensionMoveListTestOverride = FALSE;   // an old save: classic EVs
    SetMonData(&mon, MON_DATA_HP_EV, &hp);
    SetMonData(&mon, MON_DATA_ATK_EV, &atk);
    SetMonData(&mon, MON_DATA_SPEED_EV, &spe);
    SetMonData(&mon, MON_DATA_COOL, &cool);
    SetMonData(&mon, MON_DATA_SMART_RIBBON, &ribbon);
    gAscensionMoveListTestOverride = TRUE;
    Ascension_MigrateBoxMon(&mon.box);
    v = GetMonData(&mon, MON_DATA_ASC_AFFINITY);
    EXPECT_EQ(Ascension_AffinityOf(v, ASC_ROLE_ASSAULT), 252);    // (252 + 252) / 2
    EXPECT_EQ(Ascension_AffinityOf(v, ASC_ROLE_DEFENCE), 2);      // 4 / 2
    EXPECT_EQ(Ascension_AffinityOf(v, ASC_ROLE_TACTICS), 0);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_ASC_MASTERY), 0);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_COOL), 0);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_ASC_FATIGUE), 0);         // full energy
    gAscensionMoveListTestOverride = FALSE;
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

// F032b (D046-4): gym leaders (and their rematches) have role identities.
TEST("Progression (F032b): gym leaders have role identities, others none")
{
    u32 a = Ascension_RoleAffinity(30, ASC_ROLE_DEFENCE), b = Ascension_RoleAffinity(30, ASC_ROLE_COUNT);
    EXPECT_EQ(Ascension_TrainerRole(TRAINER_ROXANNE_1), ASC_ROLE_DEFENCE);
    EXPECT_EQ(Ascension_TrainerRole(TRAINER_ROXANNE_5), ASC_ROLE_DEFENCE);
    EXPECT_EQ(Ascension_TrainerRole(TRAINER_BRAWLY_3), ASC_ROLE_ASSAULT);
    EXPECT_EQ(Ascension_TrainerRole(TRAINER_WATTSON_1), ASC_ROLE_TACTICS);
    EXPECT_EQ(Ascension_TrainerRole(TRAINER_NORMAN_1), ASC_ROLE_COUNT);   // balanced
    EXPECT_EQ(Ascension_TrainerRole(TRAINER_JUAN_5), ASC_ROLE_TACTICS);
    EXPECT_EQ(Ascension_TrainerRole(TRAINER_TATE_AND_LIZA_1), ASC_TRAINER_ROLE_YIN_YANG_ID);
    EXPECT_EQ(Ascension_TrainerRole(TRAINER_ROXANNE_1 - 1), ASC_ROLE_COUNT + 1);
    EXPECT_EQ(Ascension_AffinityOf(a, ASC_ROLE_DEFENCE), 108);   // 180 total: 60% / 20% / 20%
    EXPECT_EQ(Ascension_AffinityOf(a, ASC_ROLE_ASSAULT), 36);
    EXPECT_EQ(Ascension_LeadingRole(a), ASC_ROLE_DEFENCE);
    EXPECT_EQ(Ascension_AffinityOf(b, ASC_ROLE_TACTICS), 60);    // balanced: a third each
}

// F032e (D046-1): the player's difficulty. An unset variable (saves from before it) is Normal.
TEST("Progression (F032e): difficulty is stored with Normal as the default, and shifts trainers")
{
    u32 packed = Ascension_RoleAffinity(40, ASC_ROLE_ASSAULT);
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
    EXPECT_EQ(Ascension_DifficultyAffinity(packed, DIFFICULTY_NORMAL), packed);
    EXPECT_LT(Ascension_AffinityOf(Ascension_DifficultyAffinity(packed, DIFFICULTY_EASY), ASC_ROLE_ASSAULT), Ascension_AffinityOf(packed, ASC_ROLE_ASSAULT));
    EXPECT_GT(Ascension_AffinityOf(Ascension_DifficultyAffinity(packed, DIFFICULTY_HARD), ASC_ROLE_ASSAULT), Ascension_AffinityOf(packed, ASC_ROLE_ASSAULT));
}

// D047: Tate & Liza's Pokémon lean Assault and Defence in turn: each pair sent out together has
// one of each, and the team is half and half.
TEST("Progression (F032b): Tate & Liza are a yin and yang of Assault and Defense")
{
    u32 slot, assault = 0, defence = 0;
    for (slot = 0; slot < 4; slot++)
    {
        if (Ascension_YinYangRole(slot) == ASC_ROLE_ASSAULT)
            assault++;
        else if (Ascension_YinYangRole(slot) == ASC_ROLE_DEFENCE)
            defence++;
    }
    EXPECT_EQ(assault, 2);
    EXPECT_EQ(defence, 2);
    EXPECT_NE(Ascension_YinYangRole(0), Ascension_YinYangRole(1));   // the first pair out
    EXPECT_NE(Ascension_YinYangRole(2), Ascension_YinYangRole(3));   // and the second
    EXPECT_EQ(Ascension_YinYangRole(3), ASC_ROLE_ASSAULT);          // Solrock, Tate's sun
    EXPECT_EQ(Ascension_YinYangRole(2), ASC_ROLE_DEFENCE);          // Lunatone, Liza's moon
}

// F067: an affinity rise outside battle (Bag role item, debug Role points) finds what it opened;
// a fall or no change finds nothing.
TEST("Progression (F067): growth from an affinity rise at the same level, none from a fall")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    struct TalentGrowth growth;
    struct AscGate before;
    u32 iter = 0;
    gAscensionMoveListTestOverride = TRUE;
    gAscensionTalentGatesTestOverride = TRUE;
    CreateMon(&mon, SPECIES_SQUIRTLE, 35, 0, OTID_STRUCT_PRESET(0));
    SetGate(&mon, PACK(99, 0, 0), 3);
    Ascension_MonGate(&mon, &before);
    EXPECT(!Ascension_NextAffinityGrowth(&mon, &before, &iter, &growth));   // no change
    SetGate(&mon, PACK(100, 0, 0), 3);                                       // +1 Assault: Lv 33 gate opens
    iter = 0;
    EXPECT(Ascension_NextAffinityGrowth(&mon, &before, &iter, &growth));
    EXPECT_EQ(growth.from, MOVE_WATER_PULSE);
    EXPECT_EQ(growth.options[0], MOVE_HYDRO_PUMP);
    EXPECT(!Ascension_NextAffinityGrowth(&mon, &before, &iter, &growth));
    Ascension_MonGate(&mon, &before);
    SetGate(&mon, PACK(99, 0, 0), 3);                                        // a fall: nothing announced
    iter = 0;
    EXPECT(!Ascension_NextAffinityGrowth(&mon, &before, &iter, &growth));
    EXPECT(!Ascension_AffinityNoFall(&mon, &before));                        // abilities aren't announced either
    gAscensionTalentGatesTestOverride = FALSE;
    gAscensionMoveListTestOverride = FALSE;
}
