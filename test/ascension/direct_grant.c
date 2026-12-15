#include "global.h"
#include "test/test.h"
#include "ascension_moves.h"
#include "ascension_progression.h"
#include "pokemon.h"
#include "constants/moves.h"
#include "constants/species.h"

// Pokémon Ascension F050 (D096 owner clarification 2026-12-13, D098): a TM, tutor or inherited egg
// move that lands on a later talent node jumps the branch there. Earlier nodes close; the fork on its
// path is committed; a move the Pokémon reached before the jump still counts as learned for a
// requirement, a node the jump skipped does not. Refused, with nothing changed: the active move, a node
// behind it, an option the branch did not take.
//
// Test tree (Charmander-like, given to Charmander and Charmeleon):
//  0 Ember Lv 4 -> Fire Fang 17 -> Flamethrower 24 -> [Flare Blitz | Inferno] 40 -> [Blast Burn | Overheat] 50
//  1 Scratch Lv 1
//  2 Heat Wave Lv 1, needs Ember
//  3 Will-O-Wisp Lv 1, needs Fire Fang
//  4 Cut Lv 1 -> Night Slash 30

static const struct TalentNode sEmberNodes[] =
{
    {4, 1, {MOVE_EMBER}},
    {17, 1, {MOVE_FIRE_FANG}},
    {24, 1, {MOVE_FLAMETHROWER}},
    {40, 2, {MOVE_FLARE_BLITZ, MOVE_INFERNO}},
    {50, 2, {MOVE_BLAST_BURN, MOVE_OVERHEAT}},
};
static const struct TalentNode sScratchNodes[] = {{1, 1, {MOVE_SCRATCH}}};
static const struct TalentNode sHeatWaveNodes[] = {{1, 1, {MOVE_HEAT_WAVE}}};
static const struct TalentNode sWispNodes[] = {{1, 1, {MOVE_WILL_O_WISP}}};
static const struct TalentNode sCutNodes[] = {{1, 1, {MOVE_CUT}}, {30, 1, {MOVE_NIGHT_SLASH}}};
static const struct TalentBranch sBranches[] =
{
    {ARRAY_COUNT(sEmberNodes), sEmberNodes, ASC_ROLE_ASSAULT},
    {ARRAY_COUNT(sScratchNodes), sScratchNodes, ASC_ROLE_ASSAULT},
    {ARRAY_COUNT(sHeatWaveNodes), sHeatWaveNodes, ASC_ROLE_ASSAULT},
    {ARRAY_COUNT(sWispNodes), sWispNodes, ASC_ROLE_TACTICS},
    {ARRAY_COUNT(sCutNodes), sCutNodes, ASC_ROLE_ASSAULT},
};
static const struct TalentNodeRule sRules[] =
{
    {2, 0, TALENT_RULE_ALL_OPTIONS, 0, 0, 0, {MOVE_EMBER}},
    {3, 0, TALENT_RULE_ALL_OPTIONS, 0, 0, 0, {MOVE_FIRE_FANG}},
};
static const struct TalentTree sTree = {ARRAY_COUNT(sBranches), sBranches, 0, NULL, ARRAY_COUNT(sRules), sRules};

static bool32 ListHas(struct Pokemon *mon, u16 move)
{
    u16 list[MAX_BATTLE_MOVES];
    u32 i, count = Ascension_BuildTalentList(mon, list, NULL);
    for (i = 0; i < count; i++)
        if (list[i] == move)
            return TRUE;
    return FALSE;
}

static void Setup(struct Pokemon *mon, u32 level)
{
    gAscensionMoveListTestOverride = TRUE;
    gAscensionTalentGatesTestOverride = FALSE;
    gTalentTreeTestOverride[0] = &sTree;
    gTalentTreeTestSpecies[0] = SPECIES_CHARMANDER;
    gTalentTreeTestOverride[1] = &sTree;
    gTalentTreeTestSpecies[1] = SPECIES_CHARMELEON;
    CreateMon(mon, SPECIES_CHARMANDER, level, 0, OTID_STRUCT_PRESET(0));
}

static void SetLevel(struct Pokemon *mon, u32 level)
{
    u32 exp = gExperienceTables[gSpeciesInfo[GetMonData(mon, MON_DATA_SPECIES)].growthRate][level];
    SetMonData(mon, MON_DATA_EXP, &exp);
    CalculateMonStats(mon);
}

static void Done(void)
{
    gTalentTreeTestOverride[0] = gTalentTreeTestOverride[1] = NULL;
    gAscensionMoveListTestOverride = FALSE;
}

TEST("Direct grant (F050): Flamethrower replaces a learned Ember; Ember counts as learned, the skipped Fire Fang does not")
{
    struct Pokemon mon;
    Setup(&mon, 10);
    EXPECT(ListHas(&mon, MOVE_EMBER));
    EXPECT(ListHas(&mon, MOVE_HEAT_WAVE));       // needs Ember, which it has
    EXPECT(!ListHas(&mon, MOVE_WILL_O_WISP));    // needs Fire Fang (Lv 17)
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_FLAMETHROWER, TALENT_SLOT_ASK), TALENT_TEACH_JUMPED);
    EXPECT(ListHas(&mon, MOVE_FLAMETHROWER));
    EXPECT(!ListHas(&mon, MOVE_EMBER));
    EXPECT(!ListHas(&mon, MOVE_FIRE_FANG));
    EXPECT(ListHas(&mon, MOVE_HEAT_WAVE));       // Ember was learned before the jump
    EXPECT(!ListHas(&mon, MOVE_WILL_O_WISP));    // Fire Fang was jumped over
    EXPECT_NE(GetMonData(&mon, MON_DATA_ASC_SKIPPED), 0);
    // Levelling past Fire Fang's level does not make it learned: the branch is past it.
    SetLevel(&mon, 20);
    EXPECT(ListHas(&mon, MOVE_FLAMETHROWER));
    EXPECT(!ListHas(&mon, MOVE_WILL_O_WISP));
    Done();
}

TEST("Direct grant (F050): Flamethrower before Ember skips and locks Ember; neither counts as learned")
{
    struct Pokemon mon;
    Setup(&mon, 2);
    EXPECT(!ListHas(&mon, MOVE_EMBER));
    EXPECT(!ListHas(&mon, MOVE_HEAT_WAVE));
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_FLAMETHROWER, TALENT_SLOT_ASK), TALENT_TEACH_JUMPED);
    EXPECT(ListHas(&mon, MOVE_FLAMETHROWER));
    SetLevel(&mon, 10);   // Ember's level: it stays locked
    EXPECT(!ListHas(&mon, MOVE_EMBER));
    EXPECT(!ListHas(&mon, MOVE_HEAT_WAVE));
    EXPECT(!ListHas(&mon, MOVE_WILL_O_WISP));
    EXPECT(ListHas(&mon, MOVE_SCRATCH));          // unrelated branches unchanged
    Done();
}

TEST("Direct grant (F050): the active move, a move behind it and an untaken fork option are refused")
{
    struct Pokemon mon;
    Setup(&mon, 10);
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_EMBER, TALENT_SLOT_ASK), TALENT_TEACH_ALREADY_KNOWN);
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_FLAMETHROWER, TALENT_SLOT_ASK), TALENT_TEACH_JUMPED);
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_FLAMETHROWER, TALENT_SLOT_ASK), TALENT_TEACH_ALREADY_KNOWN);
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_EMBER, TALENT_SLOT_ASK), TALENT_TEACH_GROWN_PAST);
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_FIRE_FANG, TALENT_SLOT_ASK), TALENT_TEACH_GROWN_PAST);
    // A grant onto the fork commits its option.
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_INFERNO, TALENT_SLOT_ASK), TALENT_TEACH_JUMPED);
    EXPECT_EQ(Ascension_GetTalentChoice(&mon, 0), 1);
    EXPECT(ListHas(&mon, MOVE_INFERNO));
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_FLARE_BLITZ, TALENT_SLOT_ASK), TALENT_TEACH_OTHER_PATH);
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_BLAST_BURN, TALENT_SLOT_ASK), TALENT_TEACH_OTHER_PATH);   // Flare Blitz's continuation
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_OVERHEAT, TALENT_SLOT_ASK), TALENT_TEACH_JUMPED);           // Inferno's continuation
    EXPECT(ListHas(&mon, MOVE_OVERHEAT));
    EXPECT_EQ(Ascension_GetTalentChoice(&mon, 0), 1);
    Done();
}

TEST("Direct grant (F050): a fork chosen by levelling closes the other option's later moves")
{
    struct Pokemon mon;
    Setup(&mon, 45);
    Ascension_SetTalentChoice(&mon, 0, 0);   // took Flare Blitz at the Lv 40 fork
    EXPECT(ListHas(&mon, MOVE_FLARE_BLITZ));
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_OVERHEAT, TALENT_SLOT_ASK), TALENT_TEACH_OTHER_PATH);
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_INFERNO, TALENT_SLOT_ASK), TALENT_TEACH_OTHER_PATH);
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_BLAST_BURN, TALENT_SLOT_ASK), TALENT_TEACH_JUMPED);
    EXPECT(ListHas(&mon, MOVE_BLAST_BURN));
    Done();
}

TEST("Direct grant (F050): an egg that inherited a fork option hatches on it, the fork committed")
{
    struct Pokemon egg;
    u16 move = MOVE_INFERNO;
    Setup(&egg, 1);
    SetMonData(&egg, MON_DATA_MOVE2, &move);   // what BuildEggMoveset leaves for an inherited move
    Ascension_GrantInheritedEggMoves(&egg);
    EXPECT(ListHas(&egg, MOVE_INFERNO));
    EXPECT_EQ(Ascension_GetTalentChoice(&egg, 0), 1);
    EXPECT_EQ(Ascension_TeachMove(&egg, MOVE_FLARE_BLITZ, TALENT_SLOT_ASK), TALENT_TEACH_OTHER_PATH);
    SetLevel(&egg, 10);
    EXPECT(!ListHas(&egg, MOVE_EMBER));
    EXPECT(!ListHas(&egg, MOVE_HEAT_WAVE));   // Ember skipped at hatching
    EXPECT(ListHas(&egg, MOVE_SCRATCH));      // a starting level-up move is not a grant
    Done();
}

TEST("Direct grant (F050): evolving keeps the granted move and what was skipped")
{
    struct Pokemon mon;
    u32 to = SPECIES_CHARMELEON;
    Setup(&mon, 10);
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_FLAMETHROWER, TALENT_SLOT_ASK), TALENT_TEACH_JUMPED);
    SetMonData(&mon, MON_DATA_SPECIES, &to);
    Ascension_OnEvolve(&mon, SPECIES_CHARMANDER);
    EXPECT(ListHas(&mon, MOVE_FLAMETHROWER));
    EXPECT(!ListHas(&mon, MOVE_EMBER));
    EXPECT(ListHas(&mon, MOVE_HEAT_WAVE));       // Ember was learned
    EXPECT(!ListHas(&mon, MOVE_WILL_O_WISP));    // Fire Fang was skipped
    Done();
}

TEST("Direct grant (F050): an HM learned once stays usable in the field after its branch moves past it")
{
    struct Pokemon mon;
    Setup(&mon, 5);
    EXPECT(ListHas(&mon, MOVE_CUT));
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_CUT, TALENT_SLOT_ASK), TALENT_TEACH_ALREADY_KNOWN);
    Ascension_MarkHmKnown(&mon, MOVE_CUT);   // what the party menu does for an HM
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_NIGHT_SLASH, TALENT_SLOT_ASK), TALENT_TEACH_JUMPED);
    EXPECT(!ListHas(&mon, MOVE_CUT));
    EXPECT(Ascension_MonKnowsFieldMove(&mon, MOVE_CUT));
    Done();
}

TEST("Direct grant (F050): skipped moves are saved in spare bits that nothing else uses")
{
    struct Pokemon mon;
    u32 bits = 0x3FF, before[4];
    u32 i;
    Setup(&mon, 10);
    for (i = 0; i < 4; i++)
        before[i] = GetMonData(&mon, MON_DATA_MOVE1 + i);
    SetMonData(&mon, MON_DATA_ASC_SKIPPED, &bits);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_ASC_SKIPPED), 0x3FF);
    for (i = 0; i < 4; i++)
        EXPECT_EQ(GetMonData(&mon, MON_DATA_MOVE1 + i), before[i]);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_SPECIES), SPECIES_CHARMANDER);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_ASC_JOIN_HI), 0);
    Done();
}
