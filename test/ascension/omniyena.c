#include "global.h"
#include "test/battle.h"
#include "ascension_moves.h"
#include "ascension_progression.h"
#include "pokemon.h"
#include "constants/abilities.h"
#include "constants/moves.h"
#include "constants/pokedex.h"
#include "constants/species.h"
#include "wide_tree.h"

// Pokémon Ascension F042 (D084): Omniyena, Mightyena's evolution at Lv 36+ knowing Counter or an
// upgrade in Counter's talent line. F062b (D114-7): the clean slate gives Counter a branch of its
// own (Lv 33, Defense 60); tests of the older Defense Path (Protect/Endure 17 -> Counter 33 ->
// Iron Tail 48) read tree version 2.

#define PACK(a, d, t) ((a) | ((d) << 8) | ((t) << 16))
#define PIPS(branch, n) ((n) << (3 * (branch)))
#define DEFENSE_PATH 5   // tree version 2

static u32 CounterSlot(void)   // the current tree: Counter's own branch
{
    const struct TalentTree *tree = Ascension_Tree(SPECIES_MIGHTYENA);
    u32 i;
    for (i = 0; i < tree->branchCount; i++)
        if (tree->branches[i].nodeCount != 0 && tree->branches[i].nodes[0].moves[0] == MOVE_COUNTER)
            return i;
    return 0xFF;
}

static u32 EvoTarget(struct Pokemon *mon)
{
    bool32 canStop = TRUE;
    return GetEvolutionTargetSpecies(mon, EVO_MODE_NORMAL, ITEM_NONE, NULL, &canStop, CHECK_EVO);
}

static bool32 ListHas(struct Pokemon *mon, u16 move)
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

static void Evolve(struct Pokemon *mon)
{
    u32 species = SPECIES_OMNIYENA;
    SetMonData(mon, MON_DATA_SPECIES, &species);
    Ascension_OnEvolve(mon, SPECIES_MIGHTYENA);
    CalculateMonStats(mon);
}

TEST("Omniyena (F042): species data, Pokédex number and ability slots")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    EXPECT_EQ(SPECIES_OMNIYENA, SPECIES_GLIMMORA_MEGA + 1);   // after every upstream id
    EXPECT_EQ(GetSpeciesType(SPECIES_OMNIYENA, 0), TYPE_DARK);
    EXPECT_EQ(GetSpeciesType(SPECIES_OMNIYENA, 1), TYPE_FIGHTING);
    EXPECT_EQ(GetSpeciesBaseStat(SPECIES_OMNIYENA, STAT_HP), 85);
    EXPECT_EQ(GetSpeciesBaseStat(SPECIES_OMNIYENA, STAT_ATK), 120);
    EXPECT_EQ(GetSpeciesBaseStat(SPECIES_OMNIYENA, STAT_DEF), 100);
    EXPECT_EQ(GetSpeciesBaseStat(SPECIES_OMNIYENA, STAT_SPATK), 60);
    EXPECT_EQ(GetSpeciesBaseStat(SPECIES_OMNIYENA, STAT_SPDEF), 65);
    EXPECT_EQ(GetSpeciesBaseStat(SPECIES_OMNIYENA, STAT_SPEED), 75);   // owner, D088: 70 + 5
    EXPECT_EQ(SpeciesToNationalPokedexNum(SPECIES_OMNIYENA), NATIONAL_DEX_OMNIYENA);
    EXPECT_EQ(NATIONAL_DEX_OMNIYENA, NATIONAL_DEX_PECHARUNT + 1);
    EXPECT_EQ(GetAbilityBySpecies(SPECIES_OMNIYENA, 0), ABILITY_INTIMIDATE);
    EXPECT_EQ(GetAbilityBySpecies(SPECIES_OMNIYENA, 1), ABILITY_STRONG_JAW);
    EXPECT_EQ(GetAbilityBySpecies(SPECIES_OMNIYENA, 2), ABILITY_MOXIE);
}

TEST("Omniyena (F042): Mightyena learns Counter at Lv 33 on its own branch (F062b)")
{
    struct Pokemon mon;
    gAscensionMoveListTestOverride = TRUE;
    CreateMon(&mon, SPECIES_MIGHTYENA, 32, 0, OTID_STRUCT_PRESET(0));
    EXPECT(!ListHas(&mon, MOVE_COUNTER));
    EXPECT_EQ(Ascension_TalentBranchMove(SPECIES_MIGHTYENA, CounterSlot(), 33, 0), MOVE_COUNTER);
    CreateMon(&mon, SPECIES_MIGHTYENA, 33, 0, OTID_STRUCT_PRESET(0));
    EXPECT(ListHas(&mon, MOVE_COUNTER));
    EXPECT_EQ(Ascension_TalentBranchMove(SPECIES_MIGHTYENA, CounterSlot(), 60, 0), MOVE_COUNTER);
    gAscensionMoveListTestOverride = FALSE;
}

TEST("Omniyena (F042): Counter's own gate is Lv 33 and Defense 60, with no mastery pips (D085-1)")
{
    struct Pokemon mon;
    gAscensionMoveListTestOverride = TRUE;
    gAscensionTalentGatesTestOverride = TRUE;
    u32 slot = CounterSlot();
    EXPECT_LT(slot, MAX_BATTLE_MOVES);
    EXPECT_EQ(Ascension_NodeNeedAffinity(SPECIES_MIGHTYENA, slot, 0), 60);
    EXPECT_EQ(Ascension_NodeNeedPips(SPECIES_MIGHTYENA, slot, 0), 0);
    EXPECT_EQ(Ascension_NodeNeedAffinity(SPECIES_OMNIYENA, slot, 0), 60);
    // Both conditions: Lv 32 with plenty of Defense has no Counter; Lv 33 with 59 has none; 60 has it.
    CreateMon(&mon, SPECIES_MIGHTYENA, 32, 0, OTID_STRUCT_PRESET(0));
    SetGate(&mon, PACK(0, 200, 0), 0);
    EXPECT(!ListHas(&mon, MOVE_COUNTER));
    CreateMon(&mon, SPECIES_MIGHTYENA, 33, 0, OTID_STRUCT_PRESET(0));
    SetGate(&mon, PACK(150, 59, 0), 0);
    EXPECT(!ListHas(&mon, MOVE_COUNTER));
    SetGate(&mon, PACK(150, 60, 0), 0);
    EXPECT(ListHas(&mon, MOVE_COUNTER));
    // An ordinary Mightyena (affinity by base stats, as trainers' are seasoned) has it at Lv 33.
    CreateMon(&mon, SPECIES_MIGHTYENA, 33, 0, OTID_STRUCT_PRESET(0));
    Ascension_SeasonMon(&mon, FALSE);
    EXPECT(ListHas(&mon, MOVE_COUNTER));
    gAscensionTalentGatesTestOverride = FALSE;
    gAscensionMoveListTestOverride = FALSE;
}

TEST("Omniyena (F042): the Lv 35 / 36 boundary with Counter")
{
    struct Pokemon mon;
    gAscensionMoveListTestOverride = TRUE;
    CreateMon(&mon, SPECIES_MIGHTYENA, 35, 0, OTID_STRUCT_PRESET(0));
    EXPECT(Ascension_KnowsMoveOrLineUpgrade(&mon, MOVE_COUNTER));
    EXPECT_EQ(EvoTarget(&mon), SPECIES_NONE);
    CreateMon(&mon, SPECIES_MIGHTYENA, 36, 0, OTID_STRUCT_PRESET(0));
    EXPECT_EQ(EvoTarget(&mon), SPECIES_OMNIYENA);
    gAscensionMoveListTestOverride = FALSE;
}

TEST("Omniyena (F042): an upgrade in Counter's line (Iron Tail, Lv 48) still qualifies")
{
    gTalentTreeTestVersion = 2;   // F062b: Counter's line as it was in tree version 2
    struct Pokemon mon;
    gAscensionMoveListTestOverride = TRUE;
    CreateMon(&mon, SPECIES_MIGHTYENA, 49, 0, OTID_STRUCT_PRESET(0));
    EXPECT(ListHas(&mon, MOVE_IRON_TAIL));
    EXPECT(!ListHas(&mon, MOVE_COUNTER));
    EXPECT(Ascension_KnowsMoveOrLineUpgrade(&mon, MOVE_COUNTER));
    gAscensionMoveListTestOverride = FALSE;
}

TEST("Omniyena (F062b): with Counter on its own branch, Iron Tail is not an upgrade of it")
{
    struct Pokemon mon;
    gAscensionMoveListTestOverride = TRUE;
    gAscensionTalentGatesTestOverride = TRUE;
    CreateMon(&mon, SPECIES_MIGHTYENA, 49, 0, OTID_STRUCT_PRESET(0));
    SetGate(&mon, PACK(200, 59, 200), 0);   // one short of Counter's Defense gate
    EXPECT(!ListHas(&mon, MOVE_COUNTER));
    EXPECT_EQ(EvoTarget(&mon), SPECIES_NONE);
    gAscensionTalentGatesTestOverride = FALSE;
    gAscensionMoveListTestOverride = FALSE;
}

TEST("Omniyena (F042): no qualifying move, no evolution")
{
    struct Pokemon mon;
    gAscensionMoveListTestOverride = TRUE;
    gAscensionTalentGatesTestOverride = TRUE;
    // Gates closed: Lv 40, but no Defense affinity, so the Defense Path never reached Counter.
    CreateMon(&mon, SPECIES_MIGHTYENA, 40, 0, OTID_STRUCT_PRESET(0));
    SetGate(&mon, PACK(150, 0, 60), 0);
    EXPECT(!ListHas(&mon, MOVE_COUNTER));
    EXPECT_EQ(EvoTarget(&mon), SPECIES_NONE);
    // Reached Protect but not Counter (Defense 59, one short of Counter's own gate).
    SetGate(&mon, PACK(0, 59, 0), 0);
    EXPECT(ListHas(&mon, MOVE_PROTECT));
    EXPECT_EQ(EvoTarget(&mon), SPECIES_NONE);
    gAscensionTalentGatesTestOverride = FALSE;
    // Counter's branch replaced by a joined global chain from a TM: that line is no longer used.
    // F049: only a full list lets a TM replace a branch, so Mightyena gets a 32-branch test tree.
    UseWideTree(0, SPECIES_MIGHTYENA, MAX_BATTLE_MOVES);
    CreateMon(&mon, SPECIES_MIGHTYENA, 40, 0, OTID_STRUCT_PRESET(0));
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_SHADOW_BALL, CounterSlot()), TALENT_TEACH_JOINED);
    EXPECT(!ListHas(&mon, MOVE_COUNTER));
    EXPECT_EQ(EvoTarget(&mon), SPECIES_NONE);
    StopWideTrees();
    gAscensionMoveListTestOverride = FALSE;
}

TEST("Omniyena (F042): classic moves (no talent tree) need Counter in the four moves")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    u16 counter = MOVE_COUNTER, crunch = MOVE_CRUNCH;
    gAscensionMoveListTestOverride = FALSE;
    CreateMon(&mon, SPECIES_MIGHTYENA, 36, 0, OTID_STRUCT_PRESET(0));
    SetMonData(&mon, MON_DATA_MOVE1, &crunch);
    SetMonData(&mon, MON_DATA_MOVE2, &crunch);
    SetMonData(&mon, MON_DATA_MOVE3, &crunch);
    SetMonData(&mon, MON_DATA_MOVE4, &crunch);
    EXPECT_EQ(EvoTarget(&mon), SPECIES_NONE);
    SetMonData(&mon, MON_DATA_MOVE3, &counter);
    EXPECT_EQ(EvoTarget(&mon), SPECIES_OMNIYENA);
    // An upgrade only counts with a talent tree: Iron Tail alone is not Counter.
    counter = MOVE_IRON_TAIL;
    SetMonData(&mon, MON_DATA_MOVE3, &counter);
    EXPECT_EQ(EvoTarget(&mon), SPECIES_NONE);
}

TEST("Omniyena (F042): a Mightyena that reaches Counter after Lv 36 evolves at its next check")
{
    struct Pokemon mon;
    gAscensionMoveListTestOverride = TRUE;
    gAscensionTalentGatesTestOverride = TRUE;
    CreateMon(&mon, SPECIES_MIGHTYENA, 41, 0, OTID_STRUCT_PRESET(0));
    SetGate(&mon, PACK(0, 59, 0), 0);   // one short of Counter's Defense gate
    EXPECT_EQ(EvoTarget(&mon), SPECIES_NONE);
    SetGate(&mon, PACK(0, 60, 0), 0);   // enough defensive play: the Defense Path grows into Counter
    EXPECT(ListHas(&mon, MOVE_COUNTER));
    EXPECT_EQ(EvoTarget(&mon), SPECIES_OMNIYENA);
    gAscensionTalentGatesTestOverride = FALSE;
    gAscensionMoveListTestOverride = FALSE;
}

TEST("Omniyena (F042): evolving keeps Counter and gives Brick Break at once, at 36 and later")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    u32 level;
    static const u8 sLevels[] = {36, 44, 55};
    gAscensionMoveListTestOverride = TRUE;
    gAscensionTalentGatesTestOverride = TRUE;
    for (level = 0; level < ARRAY_COUNT(sLevels); level++)
    {
        CreateMon(&mon, SPECIES_MIGHTYENA, sLevels[level], 0, OTID_STRUCT_PRESET(0));
        SetGate(&mon, PACK(0, 100, 40), PIPS(DEFENSE_PATH, 1));   // no Assault affinity at all
        EXPECT(ListHas(&mon, MOVE_COUNTER));
        EXPECT(!ListHas(&mon, MOVE_BRICK_BREAK));
        Evolve(&mon);
        EXPECT_EQ(GetMonData(&mon, MON_DATA_SPECIES), SPECIES_OMNIYENA);
        EXPECT(ListHas(&mon, MOVE_BRICK_BREAK));
        EXPECT(ListHas(&mon, MOVE_COUNTER));
    }
    gAscensionTalentGatesTestOverride = FALSE;
    gAscensionMoveListTestOverride = FALSE;
}

TEST("Omniyena (F042): level unlocks Endure 40, Taunt, Crunch 47, Jaw Lock 52, Close Combat 56, Reversal 60")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    gAscensionMoveListTestOverride = TRUE;
    CreateMon(&mon, SPECIES_OMNIYENA, 39, 0, OTID_STRUCT_PRESET(0));
    EXPECT(!ListHas(&mon, MOVE_ENDURE));
    EXPECT(ListHas(&mon, MOVE_ICE_FANG));
    CreateMon(&mon, SPECIES_OMNIYENA, 40, 0, OTID_STRUCT_PRESET(0));
    EXPECT(ListHas(&mon, MOVE_ENDURE));
    CreateMon(&mon, SPECIES_OMNIYENA, 42, 0, OTID_STRUCT_PRESET(0));
    EXPECT(ListHas(&mon, MOVE_TAUNT));
    CreateMon(&mon, SPECIES_OMNIYENA, 46, 0, OTID_STRUCT_PRESET(0));
    EXPECT(!ListHas(&mon, MOVE_CRUNCH));
    CreateMon(&mon, SPECIES_OMNIYENA, 47, 0, OTID_STRUCT_PRESET(0));
    EXPECT(ListHas(&mon, MOVE_CRUNCH));
    CreateMon(&mon, SPECIES_OMNIYENA, 52, 0, OTID_STRUCT_PRESET(0));
    EXPECT(ListHas(&mon, MOVE_JAW_LOCK));
    CreateMon(&mon, SPECIES_OMNIYENA, 55, 0, OTID_STRUCT_PRESET(0));
    EXPECT(ListHas(&mon, MOVE_BRICK_BREAK));
    CreateMon(&mon, SPECIES_OMNIYENA, 56, 0, OTID_STRUCT_PRESET(0));
    EXPECT(ListHas(&mon, MOVE_CLOSE_COMBAT));
    EXPECT(ListHas(&mon, MOVE_COUNTER));
    CreateMon(&mon, SPECIES_OMNIYENA, 60, 0, OTID_STRUCT_PRESET(0));
    EXPECT(ListHas(&mon, MOVE_REVERSAL));
    gAscensionMoveListTestOverride = FALSE;
}

TEST("Omniyena (F042): ability slots carry over on evolving (classic slots)")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    u32 slot;
    static const u16 sExpected[] = {ABILITY_INTIMIDATE, ABILITY_STRONG_JAW, ABILITY_MOXIE};
    gAscensionMoveListTestOverride = FALSE;
    for (slot = 0; slot < 3; slot++)
    {
        CreateMon(&mon, SPECIES_MIGHTYENA, 40, 0, OTID_STRUCT_PRESET(0));
        SetMonData(&mon, MON_DATA_ABILITY_NUM, &slot);
        Evolve(&mon);
        EXPECT_EQ(GetMonAbility(&mon), sExpected[slot]);
    }
}

TEST("Omniyena (F042): ability nodes carry over on evolving (talent trees: Quick Feet -> Strong Jaw)")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    gAscensionMoveListTestOverride = TRUE;
    gAscensionTalentGatesTestOverride = TRUE;
    // Neither node reached: Intimidate, as Mightyena.
    CreateMon(&mon, SPECIES_MIGHTYENA, 45, 0, OTID_STRUCT_PRESET(0));
    SetGate(&mon, PACK(0, 100, 0), PIPS(DEFENSE_PATH, 1));
    EXPECT_EQ(GetMonAbility(&mon), ABILITY_INTIMIDATE);
    Evolve(&mon);
    EXPECT_EQ(GetMonAbility(&mon), ABILITY_INTIMIDATE);
    // The Lv 25 Tactics node: Quick Feet becomes Strong Jaw.
    CreateMon(&mon, SPECIES_MIGHTYENA, 45, 0, OTID_STRUCT_PRESET(0));
    SetGate(&mon, PACK(0, 100, 40), PIPS(DEFENSE_PATH, 1));
    EXPECT_EQ(GetMonAbility(&mon), ABILITY_QUICK_FEET);
    Evolve(&mon);
    EXPECT_EQ(GetMonAbility(&mon), ABILITY_STRONG_JAW);
    // The Lv 40 Assault node: Moxie stays Moxie.
    CreateMon(&mon, SPECIES_MIGHTYENA, 45, 0, OTID_STRUCT_PRESET(0));
    SetGate(&mon, PACK(100, 100, 40), PIPS(DEFENSE_PATH, 1));
    EXPECT_EQ(GetMonAbility(&mon), ABILITY_MOXIE);
    Evolve(&mon);
    EXPECT_EQ(GetMonAbility(&mon), ABILITY_MOXIE);
    gAscensionTalentGatesTestOverride = FALSE;
    gAscensionMoveListTestOverride = FALSE;
}

TEST("Omniyena (F042): Poochyena still evolves into Mightyena at Lv 18")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    gAscensionMoveListTestOverride = TRUE;
    CreateMon(&mon, SPECIES_POOCHYENA, 17, 0, OTID_STRUCT_PRESET(0));
    EXPECT_EQ(EvoTarget(&mon), SPECIES_NONE);
    CreateMon(&mon, SPECIES_POOCHYENA, 18, 0, OTID_STRUCT_PRESET(0));
    EXPECT_EQ(EvoTarget(&mon), SPECIES_MIGHTYENA);
    CreateMon(&mon, SPECIES_POOCHYENA, 40, 0, OTID_STRUCT_PRESET(0));   // never straight to Omniyena
    EXPECT_EQ(EvoTarget(&mon), SPECIES_MIGHTYENA);
    gAscensionMoveListTestOverride = FALSE;
}

// F029 + D087: the field rule applies to a battle level-up too. When that knockout ends the battle
// (as here: a wild single battle), the Pokémon evolves after the battle in the usual scene.
WILD_BATTLE_TEST("Omniyena (F042): Mightyena reaching Lv 36 in a battle it ends evolves after the battle")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    GIVEN {
        u32 exp = gExperienceTables[gSpeciesInfo[SPECIES_MIGHTYENA].growthRate][36] - 1;
        gAscensionMoveListTestOverride = TRUE;
        PLAYER(SPECIES_MIGHTYENA) { Level(35); }
        SetMonData(&PLAYER_PARTY[0], MON_DATA_EXP, &exp);
        OPPONENT(SPECIES_CATERPIE) { Level(10); HP(1); }
    } WHEN {
        TURN { MOVE(player, MOVE_TACKLE); }
    } SCENE {
        MESSAGE("The wild Caterpie fainted!");
        NOT MESSAGE("What? Mightyena is evolving!\n(B: stop)");
    } THEN {
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_LEVEL), 36);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_MIGHTYENA);
        EXPECT(gLeveledUpInBattle & 1);
        EXPECT_EQ(EvoTarget(&gParties[B_TRAINER_PLAYER][0]), SPECIES_OMNIYENA);   // the after-battle scene's target
    }
}

WILD_BATTLE_TEST("Omniyena (F042): Mightyena reaching only Lv 35 in battle does not evolve")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    GIVEN {
        u32 exp = gExperienceTables[gSpeciesInfo[SPECIES_MIGHTYENA].growthRate][35] - 1;
        gAscensionMoveListTestOverride = TRUE;
        PLAYER(SPECIES_MIGHTYENA) { Level(34); }
        SetMonData(&PLAYER_PARTY[0], MON_DATA_EXP, &exp);
        OPPONENT(SPECIES_CATERPIE) { Level(2); HP(1); }
    } WHEN {
        TURN { MOVE(player, MOVE_TACKLE); }
    } SCENE {
        MESSAGE("The wild Caterpie fainted!");
        NOT MESSAGE("What? Mightyena is evolving!\n(B: stop)");
    } THEN {
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_LEVEL), 35);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_MIGHTYENA);
    }
}

// F042 playtest: the foe fainted before the Pokémon acted (the owner's Lab battle: Blissey on 1 HP
// fainted from its own Double-Edge recoil), it evolved on the experience and its move list was
// rebuilt, so the chosen slot held another move (Fire Fang's slot became Brick Break), used on an
// empty field. Now: no foe left, no action; a foe left, the move it chose, wherever it now is.
SINGLE_BATTLE_TEST("Omniyena (F042): after a mid-turn evolution its pending action keeps its move, or is dropped with no foe left")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { }
    } THEN {
        u32 player = 0, foe = 1, foeHp = gBattleMons[1].hp;
        gCurrentTurnActionNumber = 0;
        gBattlerByTurnOrder[0] = foe;
        gBattlerByTurnOrder[1] = player;
        // A foe left: the chosen Fire Fang moved from slot 1 to slot 3.
        gActionsByTurnOrder[1] = B_ACTION_USE_MOVE;
        gBattleStruct->chosenMovePositions[player] = 1;
        gBattleMons[player].moves[1] = MOVE_BRICK_BREAK;
        gBattleMons[player].moves[3] = MOVE_FIRE_FANG;
        Ascension_FixActionAfterEvolve(player, MOVE_FIRE_FANG);
        EXPECT_EQ(gActionsByTurnOrder[1], B_ACTION_USE_MOVE);
        EXPECT_EQ(gBattleStruct->chosenMovePositions[player], 3);
        EXPECT_EQ(gChosenMoveByBattler[player], MOVE_FIRE_FANG);
        // No foe left on the field: it does not act.
        gBattleMons[foe].hp = 0;
        Ascension_FixActionAfterEvolve(player, MOVE_FIRE_FANG);
        EXPECT_EQ(gActionsByTurnOrder[1], B_ACTION_NOTHING_FAINTED);
        // The chosen move gone from the new list: it does not act either.
        gBattleMons[foe].hp = foeHp;
        gActionsByTurnOrder[1] = B_ACTION_USE_MOVE;
        Ascension_FixActionAfterEvolve(player, MOVE_EMBER);
        EXPECT_EQ(gActionsByTurnOrder[1], B_ACTION_NOTHING_FAINTED);
    }
}
