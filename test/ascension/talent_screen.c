#include "global.h"
#include "test/test.h"
#include "pokemon.h"
#include "ascension_moves.h"
#include "ascension_progression.h"
#include "ascension_talent_screen.h"

// Pokémon Ascension F028: the TALENTS screen's model. Mudkip Lv 15, no affinity or mastery:
// its first moves are reached, its Lv 12 branch point (Protect or Supersonic, Tactics) needs a
// mastery pip so shows as locked, and Lv 16+ nodes sit in later tiers.
TEST("Talent screen (F028): nodes go to their role column and tier, reached or locked")
{
    struct Pokemon mon;
    struct TalentNodeView nodes[MAX_TALENT_NODES];
    u8 count, rows, tierRow[TALENT_TIERS];
    u32 i, zero = 0;
    bool32 waterGun = FALSE, lockedTactics = FALSE, lateTier = FALSE;
    gAscensionMoveListTestOverride = TRUE;
    gAscensionTalentGatesTestOverride = TRUE;
    CreateMon(&mon, SPECIES_MUDKIP, 15, 0, OTID_STRUCT_PRESET(0));
    SetMonData(&mon, MON_DATA_ASC_AFFINITY, &zero);
    SetMonData(&mon, MON_DATA_ASC_MASTERY, &zero);
    AscensionTalents_BuildModel(&mon, nodes, &count, &rows, tierRow);
    EXPECT_GT(count, 0);
    EXPECT_EQ(tierRow[0], 0);   // the first tier's label is the first row
    for (i = 0; i < count; i++)
    {
        EXPECT_LT(nodes[i].row, rows);
        if (!nodes[i].isAbility && nodes[i].id == MOVE_WATER_GUN)
            waterGun = nodes[i].reached && nodes[i].role == ASC_ROLE_ASSAULT && nodes[i].tier == 0;
        if (!nodes[i].isAbility && nodes[i].level == 12 && nodes[i].role == ASC_ROLE_TACTICS)
            lockedTactics = !nodes[i].reached;
        if (nodes[i].level > 15)
            lateTier |= nodes[i].tier > 0 && !nodes[i].reached;
    }
    EXPECT(waterGun);
    EXPECT(lockedTactics);
    EXPECT(lateTier);
    gAscensionTalentGatesTestOverride = FALSE;
    gAscensionMoveListTestOverride = FALSE;
}

// 0.6.0 playtest: within a role's tier, nodes are listed in level order.
TEST("Talent screen (F028): nodes in a cell are in level order")
{
    struct Pokemon mon;
    struct TalentNodeView nodes[MAX_TALENT_NODES];
    u8 count, rows, tierRow[TALENT_TIERS];
    u32 i, j;
    gAscensionMoveListTestOverride = TRUE;
    CreateMon(&mon, SPECIES_TAILLOW, 13, 0, OTID_STRUCT_PRESET(0));
    AscensionTalents_BuildModel(&mon, nodes, &count, &rows, tierRow);
    for (i = 0; i < count; i++)
        for (j = 0; j < count; j++)
            if (nodes[i].role == nodes[j].role && nodes[i].tier == nodes[j].tier && nodes[i].row < nodes[j].row)
                EXPECT_LE(nodes[i].level, nodes[j].level);
    gAscensionMoveListTestOverride = FALSE;
}

// D042: a dev checkpoint's party has grown as if played to its level (Taillow Lv 13 had a
// locked Lv 13 node), and was met early enough to obey.
TEST("Talent screen (F028): a checkpoint party is seasoned: nodes up to its level reached, met early")
{
    struct TalentNodeView nodes[MAX_TALENT_NODES];
    u8 count, rows, tierRow[TALENT_TIERS];
    u32 i, zero = 0;
    struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][0];
    gAscensionMoveListTestOverride = TRUE;
    gAscensionTalentGatesTestOverride = TRUE;
    ZeroPlayerPartyMons();
    CreateMon(mon, SPECIES_TAILLOW, 13, 0, OTID_STRUCT_PRESET(0));
    SetMonData(mon, MON_DATA_ASC_AFFINITY, &zero);
    SetMonData(mon, MON_DATA_ASC_MASTERY, &zero);
    Ascension_SeasonCheckpointParty();
    EXPECT_EQ(GetMonData(mon, MON_DATA_MET_LEVEL), 5);
    EXPECT_GT(GetMonData(mon, MON_DATA_ASC_AFFINITY), 0);
    AscensionTalents_BuildModel(mon, nodes, &count, &rows, tierRow);
    for (i = 0; i < count; i++)
        if (!nodes[i].isAbility && nodes[i].level <= 13)
            EXPECT(nodes[i].reached);
    ZeroPlayerPartyMons();
    gAscensionTalentGatesTestOverride = FALSE;
    gAscensionMoveListTestOverride = FALSE;
}
