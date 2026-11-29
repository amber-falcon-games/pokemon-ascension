#include "global.h"
#include "test/test.h"
#include "pokemon.h"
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
