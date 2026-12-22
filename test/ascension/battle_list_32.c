#include "global.h"
#include "test/battle.h"
#include "ascension_moves.h"
#include "ascension_progression.h"
#include "pokemon.h"
#include "constants/moves.h"
#include "constants/species.h"

// Pokémon Ascension F049 (D096-1): the battle list holds up to 32 moves, one per talent branch.
// No game tree has more than 8 branches yet, so these tests give Wobbuffet a 12-branch test tree.

#define TEST_SPECIES SPECIES_WOBBUFFET
#define TEST_BRANCHES 12

static const struct TalentNode sNodes[TEST_BRANCHES][2] =
{
    {{1, 1, {MOVE_GROWL}}},
    {{1, 1, {MOVE_LEER}}},
    {{1, 1, {MOVE_TAIL_WHIP}}},
    {{1, 1, {MOVE_SPLASH}}},
    {{1, 1, {MOVE_CELEBRATE}}},
    {{1, 1, {MOVE_HARDEN}}},
    {{1, 1, {MOVE_WITHDRAW}}},
    {{1, 1, {MOVE_DEFENSE_CURL}}},
    {{1, 1, {MOVE_SAND_ATTACK}}},
    {{1, 1, {MOVE_SMOKESCREEN}}},
    {{1, 2, {MOVE_CONFUSION, MOVE_PSYBEAM}}, {60, 2, {MOVE_PSYCHIC, MOVE_PSYSHOCK}}},   // branch 11: a fork, then Lv 60
    {{1, 1, {MOVE_HYPER_BEAM}}},                                                        // branch 12
};

static const struct TalentBranch sBranches[TEST_BRANCHES] =
{
    {1, sNodes[0], ASC_ROLE_TACTICS}, {1, sNodes[1], ASC_ROLE_TACTICS}, {1, sNodes[2], ASC_ROLE_TACTICS},
    {1, sNodes[3], ASC_ROLE_TACTICS}, {1, sNodes[4], ASC_ROLE_TACTICS}, {1, sNodes[5], ASC_ROLE_DEFENCE},
    {1, sNodes[6], ASC_ROLE_DEFENCE}, {1, sNodes[7], ASC_ROLE_DEFENCE}, {1, sNodes[8], ASC_ROLE_TACTICS},
    {1, sNodes[9], ASC_ROLE_TACTICS}, {2, sNodes[10], ASC_ROLE_ASSAULT}, {1, sNodes[11], ASC_ROLE_ASSAULT},
};

static const struct TalentTree sTree = {TEST_BRANCHES, sBranches, 0, NULL, 0, NULL};

static void UseTestTree(void)
{
    gTalentTreeTestOverride[0] = &sTree;
    gTalentTreeTestSpecies[0] = TEST_SPECIES;
    gAscensionMoveListTestOverride = TRUE;
}

static void StopTestTree(void)
{
    gTalentTreeTestOverride[0] = NULL;
    gTalentTreeTestSpecies[0] = SPECIES_NONE;
    gAscensionMoveListTestOverride = FALSE;
}

static bool32 ListHas(struct Pokemon *mon, u16 move)
{
    u16 list[MAX_BATTLE_MOVES];
    u32 i, n = Ascension_BuildTalentList(mon, list, NULL);
    for (i = 0; i < n; i++)
        if (list[i] == move)
            return TRUE;
    return FALSE;
}

TEST("Battle list 32 (F049): a tree with more than 8 branches carries every branch's move")
{
    struct Pokemon mon;
    u16 list[MAX_BATTLE_MOVES];
    u8 sources[MAX_BATTLE_MOVES];
    u32 i, n;

    UseTestTree();
    CreateMon(&mon, TEST_SPECIES, 50, 0, OTID_STRUCT_PRESET(0));
    n = Ascension_BuildTalentList(&mon, list, sources);
    EXPECT_EQ(n, TEST_BRANCHES);
    for (i = 0; i < n; i++)
    {
        EXPECT_EQ(sources[i], i);
        EXPECT_EQ(list[i], sNodes[i][0].moves[0]);
    }
    for (; i < MAX_BATTLE_MOVES; i++)
        EXPECT_EQ(list[i], MOVE_NONE);
    StopTestTree();
}

TEST("Battle list 32 (F049): choices, TM jumps and pips are kept per branch past the 8th")
{
    struct Pokemon mon, copy;
    struct BoxPokemon box;
    u32 choices;

    UseTestTree();
    CreateMon(&mon, TEST_SPECIES, 20, 0, OTID_STRUCT_PRESET(0));
    choices = GetMonData(&mon, MON_DATA_TALENT_CHOICES);

    Ascension_SetTalentChoice(&mon, 10, 1);   // branch 11's fork: Psybeam
    EXPECT(ListHas(&mon, MOVE_PSYBEAM));
    EXPECT(!ListHas(&mon, MOVE_CONFUSION));
    EXPECT_EQ(GetMonData(&mon, MON_DATA_TALENT_CHOICES), choices);   // the 8-branch view is unchanged

    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_PSYSHOCK, 0), TALENT_TEACH_JUMPED);   // Lv 20: a TM jump to Lv 60's node
    EXPECT(ListHas(&mon, MOVE_PSYSHOCK));
    EXPECT_EQ(Ascension_BranchCurrentNode(&mon, 10), 1);

    Ascension_SetBranchPips(&mon, 31, 5);
    Ascension_SetBranchPips(&mon, 11, 7);
    EXPECT_EQ(Ascension_GetBranchPips(&mon, 31), 5);
    EXPECT_EQ(Ascension_GetBranchPips(&mon, 11), 7);
    EXPECT_EQ(Ascension_GetTalentChoice(&mon, 10), 1);   // pips and choice share the byte

    // Through the PC (a box copy) and a whole-Pokémon copy.
    box = mon.box;
    BoxMonToMon(&box, &copy);
    EXPECT_EQ(Ascension_GetTalentChoice(&copy, 10), 1);
    EXPECT_EQ(Ascension_GetBranchPips(&copy, 31), 5);
    EXPECT_EQ(Ascension_BranchCurrentNode(&copy, 10), 1);
    EXPECT(ListHas(&copy, MOVE_PSYSHOCK));
    StopTestTree();
}

TEST("Battle list 32 (F049): the 8-branch views still read and write branches 1-8")
{
    struct Pokemon mon;
    u32 mastery = 0x123456, choices = 0xE4E4, b;

    CreateMon(&mon, SPECIES_PIKACHU, 30, 0, OTID_STRUCT_PRESET(0));
    SetMonData(&mon, MON_DATA_ASC_MASTERY, &mastery);
    SetMonData(&mon, MON_DATA_TALENT_CHOICES, &choices);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_ASC_MASTERY), mastery);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_TALENT_CHOICES), choices);
    for (b = 0; b < 8; b++)
    {
        EXPECT_EQ(Ascension_GetBranchPips(&mon, b), (mastery >> (3 * b)) & 7);
        EXPECT_EQ(Ascension_GetTalentChoice(&mon, b), (choices >> (2 * b)) & 3);
    }
    for (; b < ASC_MAX_BRANCHES; b++)
        EXPECT_EQ(Ascension_GetBranchPips(&mon, b), 0);
}

TEST("Battle list 32 (F049): opponents get full mastery on every branch")
{
    struct Pokemon mon;
    u32 b;

    UseTestTree();
    CreateMon(&mon, TEST_SPECIES, 50, 0, OTID_STRUCT_PRESET(0));
    Ascension_SeasonMon(&mon, TRUE);
    for (b = 0; b < ASC_MAX_BRANCHES; b++)
        EXPECT_EQ(Ascension_GetBranchPips(&mon, b), ASC_MAX_PIPS);
    StopTestTree();
}

SINGLE_BATTLE_TEST("Battle list 32 (F049): the player can use its 12th branch's move")
{
    GIVEN {
        UseTestTree();
        PLAYER(TEST_SPECIES) { Level(50); }
        OPPONENT(SPECIES_MAGIKARP) { Level(5); }
    } WHEN {
        TURN { MOVE(player, MOVE_HYPER_BEAM); }
    } SCENE {
        MESSAGE("Wobbuffet used Hyper Beam!");
    } THEN {
        StopTestTree();
    }
}

// F014 says the AI considers every battle move; before F049 it gave a starting score to slots 1-4 only.
// Both Confusion (slot 11) and Hyper Beam (slot 12) KO; Hyper Beam's recharge makes Confusion better.
AI_SINGLE_BATTLE_TEST("Battle list 32 (F049): the AI picks a move past its 8th slot")
{
    GIVEN {
        UseTestTree();
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_TRY_TO_FAINT | AI_FLAG_CHECK_VIABILITY);
        PLAYER(SPECIES_MAGIKARP) { Level(30); HP(1); }
        OPPONENT(TEST_SPECIES) { Level(50); }
    } WHEN {
        TURN { MOVE(player, MOVE_SPLASH); EXPECT_MOVE(opponent, MOVE_CONFUSION); }
    } THEN {
        StopTestTree();
    }
}

// D096-1: AI time per turn with a long list. A smart doubles AI with 8, 16 and 32 moves per opponent.
// Measured 2026-12-12: 32, 72 and 175 frames. The owner's hard limit is 60 frames (about 1 s) per turn
// (ai_thinking_time.c): 16+ moves are over it, an open question for the owner before trees grow past
// 8 branches. These ceilings (measured + headroom) only catch regressions.
static const struct TalentNode sFullNodes[MAX_BATTLE_MOVES][1] =
{
    {{1, 1, {MOVE_TACKLE}}}, {{1, 1, {MOVE_EMBER}}}, {{1, 1, {MOVE_WATER_GUN}}}, {{1, 1, {MOVE_VINE_WHIP}}},
    {{1, 1, {MOVE_THUNDER_SHOCK}}}, {{1, 1, {MOVE_PECK}}}, {{1, 1, {MOVE_CONFUSION}}}, {{1, 1, {MOVE_ICE_BEAM}}},
    {{1, 1, {MOVE_FLAMETHROWER}}}, {{1, 1, {MOVE_SURF}}}, {{1, 1, {MOVE_THUNDERBOLT}}}, {{1, 1, {MOVE_PSYCHIC}}},
    {{1, 1, {MOVE_EARTHQUAKE}}}, {{1, 1, {MOVE_ROCK_SLIDE}}}, {{1, 1, {MOVE_SLUDGE_BOMB}}}, {{1, 1, {MOVE_SHADOW_BALL}}},
    {{1, 1, {MOVE_DRAGON_CLAW}}}, {{1, 1, {MOVE_CRUNCH}}}, {{1, 1, {MOVE_IRON_HEAD}}}, {{1, 1, {MOVE_MOONBLAST}}},
    {{1, 1, {MOVE_AIR_SLASH}}}, {{1, 1, {MOVE_X_SCISSOR}}}, {{1, 1, {MOVE_BRICK_BREAK}}}, {{1, 1, {MOVE_BODY_SLAM}}},
    {{1, 1, {MOVE_PROTECT}}}, {{1, 1, {MOVE_SWORDS_DANCE}}}, {{1, 1, {MOVE_TOXIC}}}, {{1, 1, {MOVE_THUNDER_WAVE}}},
    {{1, 1, {MOVE_RECOVER}}}, {{1, 1, {MOVE_LIGHT_SCREEN}}}, {{1, 1, {MOVE_REFLECT}}}, {{1, 1, {MOVE_SPORE}}},
};
#define FULL_BRANCH(i) {1, sFullNodes[i], ASC_ROLE_ASSAULT}
static const struct TalentBranch sFullBranches[MAX_BATTLE_MOVES] =
{
    FULL_BRANCH(0), FULL_BRANCH(1), FULL_BRANCH(2), FULL_BRANCH(3), FULL_BRANCH(4), FULL_BRANCH(5), FULL_BRANCH(6), FULL_BRANCH(7),
    FULL_BRANCH(8), FULL_BRANCH(9), FULL_BRANCH(10), FULL_BRANCH(11), FULL_BRANCH(12), FULL_BRANCH(13), FULL_BRANCH(14), FULL_BRANCH(15),
    FULL_BRANCH(16), FULL_BRANCH(17), FULL_BRANCH(18), FULL_BRANCH(19), FULL_BRANCH(20), FULL_BRANCH(21), FULL_BRANCH(22), FULL_BRANCH(23),
    FULL_BRANCH(24), FULL_BRANCH(25), FULL_BRANCH(26), FULL_BRANCH(27), FULL_BRANCH(28), FULL_BRANCH(29), FULL_BRANCH(30), FULL_BRANCH(31),
};
static const struct TalentTree sTree8 = {8, sFullBranches, 0, NULL, 0, NULL};
static const struct TalentTree sTree16 = {16, sFullBranches, 0, NULL, 0, NULL};
static const struct TalentTree sTree32 = {MAX_BATTLE_MOVES, sFullBranches, 0, NULL, 0, NULL};

AI_DOUBLE_BATTLE_TEST("Battle list 32 (F049): AI thinking time with 8, 16 and 32 moves per opponent (smart, doubles)")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    u32 branches, ceiling;
    // 8 moves: 32 frames alone and in most runner orders, 37 when this is the runner's first battle
    // after the Battle Lab tests (measured 2026-12-22 when a new test file shifted the runners; the
    // same build gives 32 alone; 16 and 32 moves measure 75 and 178 either way, so it is a one-time
    // cost of that order). The ceiling allows it; 16 and 32 still guard growth.
    PARAMETRIZE { branches = 8; ceiling = 40; }
    PARAMETRIZE { branches = 16; ceiling = 76; }
    PARAMETRIZE { branches = MAX_BATTLE_MOVES; ceiling = 184; }
    GIVEN {
        gTalentTreeTestOverride[0] = branches == 8 ? &sTree8 : (branches == 16 ? &sTree16 : &sTree32);
        gTalentTreeTestSpecies[0] = SPECIES_WOBBUFFET;
        gAscensionMoveListTestOverride = TRUE;
        AI_FLAGS(AI_FLAG_SMART_TRAINER);
        PLAYER(SPECIES_ZIGZAGOON) { Level(50); }
        PLAYER(SPECIES_ZIGZAGOON) { Level(50); }
        OPPONENT(SPECIES_WOBBUFFET) { Level(50); }
        OPPONENT(SPECIES_WOBBUFFET) { Level(50); }
    } WHEN {
        TURN { }
    } THEN {
        DebugPrintf("F049 AI frames: %d moves per opponent -> %d frames", branches, gBattleStruct->aiDelayFrames);
        EXPECT_LE(gBattleStruct->aiDelayFrames, ceiling);
    }
}
