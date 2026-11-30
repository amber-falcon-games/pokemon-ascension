#include "global.h"
#include "test/test.h"
#include "pokemon.h"
#include "ascension_moves.h"
#include "ascension_progression.h"
#include "ascension_talent_screen.h"
#include "text.h"

// Pokémon Ascension F028b (D044): the TALENTS model. Each branch is a row (a move line) in its role's
// section, its nodes in columns along it; role sections start with a row for the role's name.
static void Build(struct Pokemon *mon, u32 species, u32 level, u32 affinity, u32 mastery,
                  struct TalentNodeView *nodes, u8 *count, u8 *rows, u8 *roleRow)
{
    CreateMon(mon, species, level, 0, OTID_STRUCT_PRESET(0));
    SetMonData(mon, MON_DATA_ASC_AFFINITY, &affinity);
    SetMonData(mon, MON_DATA_ASC_MASTERY, &mastery);
    AscensionTalents_BuildModel(mon, nodes, count, rows, roleRow);
}

// Mudkip Lv 15, no affinity or mastery: Water Gun is reached in Assault; the Lv 12 branch point
// (Protect or Supersonic) needs a pip, so both options show locked on rows of their own.
TEST("Talent screen (F028b): lines go in their role's section, nodes in columns along them")
{
    struct Pokemon mon;
    struct TalentNodeView nodes[MAX_TALENT_NODES];
    u8 count, rows, roleRow[ASC_ROLE_COUNT];
    u32 i, j;
    bool32 waterGun = FALSE, lockedFork = FALSE;
    gAscensionMoveListTestOverride = TRUE;
    gAscensionTalentGatesTestOverride = TRUE;
    Build(&mon, SPECIES_MUDKIP, 15, 0, 0, nodes, &count, &rows, roleRow);
    EXPECT_GT(count, 0);
    EXPECT_EQ(roleRow[ASC_ROLE_ASSAULT], 0);
    EXPECT_LT(roleRow[ASC_ROLE_ASSAULT], roleRow[ASC_ROLE_DEFENCE]);
    EXPECT_LT(roleRow[ASC_ROLE_DEFENCE], roleRow[ASC_ROLE_TACTICS]);
    for (i = 0; i < count; i++)
    {
        EXPECT_LT(nodes[i].row, rows);
        // A node sits below its role's name, and above the next role's.
        EXPECT_GT(nodes[i].row, roleRow[nodes[i].role]);
        if (nodes[i].role + 1 < ASC_ROLE_COUNT)
            EXPECT_LT(nodes[i].row, roleRow[nodes[i].role + 1]);
        if (!nodes[i].isAbility)
            EXPECT_EQ(nodes[i].col, nodes[i].node);   // a move's column is its step along the line
        if (!nodes[i].isAbility && nodes[i].id == MOVE_WATER_GUN)
            waterGun = nodes[i].state == TALENT_NODE_REACHED && nodes[i].role == ASC_ROLE_ASSAULT;
        if (!nodes[i].isAbility && nodes[i].level == 12 && nodes[i].role == ASC_ROLE_TACTICS)
            lockedFork |= nodes[i].state == TALENT_NODE_LOCKED;
        for (j = 0; j < count; j++)   // no two nodes share a place
            if (i != j)
                EXPECT(nodes[i].row != nodes[j].row || nodes[i].col != nodes[j].col);
    }
    EXPECT(waterGun);
    EXPECT(lockedFork);
    gAscensionTalentGatesTestOverride = FALSE;
    gAscensionMoveListTestOverride = FALSE;
}

// A settled fork: the option taken continues the line's row; the others get rows of their own,
// struck through (not taken), branching from the node before the fork. Each line shows at most
// one "next" node.
TEST("Talent screen (F028b): a settled fork shows the option taken and the others not taken")
{
    struct Pokemon mon;
    struct TalentNodeView nodes[MAX_TALENT_NODES];
    u8 count, rows, roleRow[ASC_ROLE_COUNT];
    u32 i, j, taken = 0, notTaken = 0;
    gAscensionMoveListTestOverride = TRUE;
    gAscensionTalentGatesTestOverride = TRUE;
    Build(&mon, SPECIES_MUDKIP, 15, 36 | (30 << 8) | (24 << 16), 0xFFFFFF, nodes, &count, &rows, roleRow);
    for (i = 0; i < count; i++)
    {
        if (nodes[i].isAbility || nodes[i].level != 12 || nodes[i].role != ASC_ROLE_TACTICS)
            continue;
        if (nodes[i].state == TALENT_NODE_REACHED)
        {
            taken++;
            EXPECT_EQ(nodes[i].forkFrom, 0xFF);
        }
        else
        {
            notTaken++;
            EXPECT(nodes[i].state == TALENT_NODE_NOT_TAKEN);
            EXPECT_EQ(nodes[i].forkFrom, nodes[i].col - 1);
        }
    }
    EXPECT_EQ(taken, 1);
    EXPECT_GE(notTaken, 1);
    for (i = 0; i < count; i++)
    {
        u32 next = 0;
        if (nodes[i].isAbility)
            continue;
        for (j = 0; j < count; j++)
            if (!nodes[j].isAbility && nodes[j].branch == nodes[i].branch && nodes[j].state == TALENT_NODE_NEXT)
                next++;
        EXPECT_LE(next, 1);
    }
    gAscensionTalentGatesTestOverride = FALSE;
    gAscensionMoveListTestOverride = FALSE;
}

// Abilities: one row of diamonds at the end of their role's section, in level order.
TEST("Talent screen (F028b): abilities are a row at the end of their role's section")
{
    struct Pokemon mon;
    struct TalentNodeView nodes[MAX_TALENT_NODES];
    u8 count, rows, roleRow[ASC_ROLE_COUNT];
    u32 i, j, abilities = 0;
    gAscensionMoveListTestOverride = TRUE;
    Build(&mon, SPECIES_MUDKIP, 15, 0, 0, nodes, &count, &rows, roleRow);
    for (i = 0; i < count; i++)
    {
        if (!nodes[i].isAbility)
            continue;
        abilities++;
        for (j = 0; j < count; j++)
        {
            if (nodes[j].role != nodes[i].role || j == i)
                continue;
            if (nodes[j].isAbility)
                EXPECT_EQ(nodes[j].row, nodes[i].row);
            else
                EXPECT_LT(nodes[j].row, nodes[i].row);
            if (nodes[j].isAbility && nodes[j].col < nodes[i].col)
                EXPECT_LE(nodes[j].level, nodes[i].level);
        }
    }
    EXPECT_GT(abilities, 0);
    gAscensionMoveListTestOverride = FALSE;
}

// D042: a dev checkpoint's party has grown as if played to its level (Taillow Lv 13 had a
// locked Lv 13 node), and was met early enough to obey.
TEST("Talent screen (F028): a checkpoint party is seasoned: nodes up to its level reached, met early")
{
    struct TalentNodeView nodes[MAX_TALENT_NODES];
    u8 count, rows, roleRow[ASC_ROLE_COUNT];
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
    AscensionTalents_BuildModel(mon, nodes, &count, &rows, roleRow);
    for (i = 0; i < count; i++)
        if (!nodes[i].isAbility && nodes[i].level <= 13 && nodes[i].state != TALENT_NODE_NOT_TAKEN)
            EXPECT(nodes[i].reached);
    ZeroPlayerPartyMons();
    gAscensionTalentGatesTestOverride = FALSE;
    gAscensionMoveListTestOverride = FALSE;
}

// F028b (D044): the summary moves page lists the whole battle move list grouped by role: a header
// row per role that has moves, in role order, then that role's moves (each move once).
TEST("Talent screen (F028b): the summary moves page groups the battle moves by role")
{
    struct Pokemon mon;
    u16 rows[ASC_SUMMARY_MAX_ROWS], list[MAX_BATTLE_MOVES];
    u32 count, moves = 0, listCount, i, role = 0, lastRole = 0;
    bool32 seenHeader = FALSE;
    gAscensionMoveListTestOverride = TRUE;
    gAscensionTalentGatesTestOverride = TRUE;
    CreateMon(&mon, SPECIES_MUDKIP, 30, 0, OTID_STRUCT_PRESET(0));
    Ascension_SeasonMon(&mon, FALSE);
    count = Ascension_SummaryMoveRows(&mon, rows);
    listCount = Ascension_BuildTalentList(&mon, list, NULL);
    EXPECT_GT(count, 0);
    EXPECT_GE(rows[0], ASC_SUMMARY_ROLE_ROW);   // it starts with a header
    for (i = 0; i < count; i++)
    {
        if (rows[i] >= ASC_SUMMARY_ROLE_ROW)
        {
            role = rows[i] & 0xFF;
            if (seenHeader)
                EXPECT_GT(role, lastRole);   // roles in order, each once
            lastRole = role;
            seenHeader = TRUE;
            EXPECT_LT(i + 1, count);         // and never empty
            EXPECT_LT(rows[i + 1], ASC_SUMMARY_ROLE_ROW);
        }
        else
        {
            moves++;
            EXPECT_EQ(Ascension_MoveRole(&mon, rows[i]), role);
        }
    }
    EXPECT_EQ(moves, listCount);
    gAscensionTalentGatesTestOverride = FALSE;
    gAscensionMoveListTestOverride = FALSE;
}

// PR #36 review: a later node can offer more options than the first fork (Claydol's branch 5:
// Imprison / Cosmic Power at Lv 21, then Guard Split / Power Split / Teleport at Lv 36). The
// saved choice counts against each node's own options, as in battle: choice 2 is Teleport.
TEST("Talent screen (F028b): a later node with more options shows the option actually taken")
{
    struct Pokemon mon;
    struct TalentNodeView nodes[MAX_TALENT_NODES];
    u8 count, rows, roleRow[ASC_ROLE_COUNT];
    u32 i, teleport = 0, guardSplitReached = 0;
    gAscensionMoveListTestOverride = TRUE;
    CreateMon(&mon, SPECIES_CLAYDOL, 40, 0, OTID_STRUCT_PRESET(0));
    Ascension_SetTalentChoice(&mon, 5, 2);
    AscensionTalents_BuildModel(&mon, nodes, &count, &rows, roleRow);
    for (i = 0; i < count; i++)
    {
        if (nodes[i].isAbility || nodes[i].branch != 5)
            continue;
        if (nodes[i].id == MOVE_TELEPORT)
            teleport++;
        if (nodes[i].id == MOVE_GUARD_SPLIT && nodes[i].reached)
            guardSplitReached++;
    }
    EXPECT_EQ(teleport, 1);
    EXPECT_EQ(guardSplitReached, 0);
    gAscensionMoveListTestOverride = FALSE;
}

// F033c (D049-3): the pacing readout. Mudkip Lv 15 with no affinity or mastery: Water Gun is
// reached, and the Lv 12 branch point (Protect or Supersonic) is due (Lv 15 >= 12) but held by mastery.
TEST("Talent screen (F033c): the pacing readout counts nodes and what holds the next ones")
{
    struct Pokemon mon;
    struct AscPacing pacing;
    u32 zero = 0;
    gAscensionMoveListTestOverride = TRUE;
    gAscensionTalentGatesTestOverride = TRUE;
    CreateMon(&mon, SPECIES_MUDKIP, 15, 0, OTID_STRUCT_PRESET(0));
    SetMonData(&mon, MON_DATA_ASC_AFFINITY, &zero);
    SetMonData(&mon, MON_DATA_ASC_MASTERY, &zero);
    Ascension_PacingOf(&mon, &pacing);
    EXPECT_GT(pacing.reached, 0);
    EXPECT_GT(pacing.total, pacing.reached);
    EXPECT_GT(pacing.next, 0);
    EXPECT_LE(pacing.next, pacing.total - pacing.reached);
    EXPECT_LE(pacing.due, pacing.next);
    EXPECT_GT(pacing.due, 0);                    // the Lv 12 branch point
    EXPECT_GT(pacing.heldByMastery, 0);
    EXPECT_LE(pacing.heldByMastery, pacing.due);
    EXPECT_LE(pacing.heldByRole, pacing.due);
    EXPECT_LE(pacing.heldInMainRole, pacing.heldByRole);
    gAscensionTalentGatesTestOverride = FALSE;
    gAscensionMoveListTestOverride = FALSE;
}

// Every readout line fits the message box (208 px), with three-digit numbers everywhere.
TEST("Talent screen (F033c): the pacing readout lines fit the message box")
{
    struct Pokemon mon;
    u8 text[200], line[64];
    u32 affinity = 180 | (180 << 8) | (180 << 16), i, j = 0;
    CreateMon(&mon, SPECIES_CRAWDAUNT, 100, 0, OTID_STRUCT_PRESET(0));
    SetMonData(&mon, MON_DATA_ASC_AFFINITY, &affinity);
    Ascension_PacingText(text, &mon);
    for (i = 0; ; i++)
    {
        if (text[i] == CHAR_NEWLINE || text[i] == CHAR_PROMPT_SCROLL || text[i] == EOS)
        {
            line[j] = EOS;
            EXPECT_LE(GetStringWidth(FONT_NORMAL, line, 0), 208);
            j = 0;
            if (text[i] == EOS)
                break;
        }
        else
        {
            line[j++] = text[i];
        }
    }
}
