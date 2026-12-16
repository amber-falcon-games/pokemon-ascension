#include "global.h"
#include "test/test.h"
#include "battle_util.h"
#include "fpmath.h"
#include "ascension_moves.h"
#include "ascension_progression.h"
#include "move_relearner.h"
#include "party_menu.h"
#include "pokemon.h"
#include "constants/abilities.h"
#include "constants/items.h"
#include "constants/move_relearner.h"
#include "constants/moves.h"
#include "constants/pokedex.h"
#include "constants/species.h"
#include "wide_tree.h"

// Pokémon Ascension F045 (D092): Gorochu, Kantonian Raichu's Fire/Electric evolution by Fire Stone
// from the Bag, at any level. Talent slots (Raichu -> Gorochu): 0 Electric Special -> Special Path
// (Thunderbolt 5, Flamethrower 44); 1 Electric Physical -> Thunder Punch only; 2 Normal Status, kept;
// 3 Dark Status (Nasty Plot) -> Status Path (Thunder Wave, Will-O-Wisp 32); 4 Defense Path;
// 5 Normal Physical -> Rush Path (Quick Attack, Spark 16, Wild Charge 40, Volt Tackle 54);
// 6 Steel Physical (Iron Tail) -> Fire Physical (Fire Fang 12, Flame Charge 24, Flare Blitz 48);
// 7 Fire Punch, new. A TM move Raichu had in its spare 8th place steps aside for it (F046, D095).
// F048 (D097-6): the slots above were replaced by the talent editor's mapping; see the tree tests below.

#define GATE(a, d, t) ((a) | ((d) << 8) | ((t) << 16))
#define PIPS(branch, n) ((n) << (3 * (branch)))
#define ALL_PIPS 0xFFFFFF   // 7 pips on every branch
#define SLOT_ELEC_PHYS 1
#define SLOT_RUSH 5
#define SLOT_FIRE_PHYS 6

static u32 StoneTarget(struct Pokemon *mon, u16 item)
{
    return GetEvolutionTargetSpecies(mon, EVO_MODE_ITEM_CHECK, item, NULL, NULL, CHECK_EVO);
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

// What the evolution scene does once the stone's evolution goes ahead.
static void Evolve(struct Pokemon *mon)
{
    u32 species = SPECIES_GOROCHU;
    SetMonData(mon, MON_DATA_SPECIES, &species);
    Ascension_OnEvolve(mon, SPECIES_RAICHU);
    CalculateMonStats(mon);
}

TEST("Gorochu (F045): species data, stable ids, Pokédex number and ability slots")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    u32 i, total = 0;
    EXPECT_EQ(SPECIES_GOROCHU, SPECIES_SOLARUSH + 1);   // appended after the live custom ids
    EXPECT_EQ(NATIONAL_DEX_GOROCHU, NATIONAL_DEX_SOLARUSH + 1);
    EXPECT_EQ(NATIONAL_DEX_COUNT, NATIONAL_DEX_GOROCHU);
    EXPECT_EQ(SpeciesToNationalPokedexNum(SPECIES_GOROCHU), NATIONAL_DEX_GOROCHU);
    EXPECT_EQ(GetSpeciesType(SPECIES_GOROCHU, 0), TYPE_FIRE);
    EXPECT_EQ(GetSpeciesType(SPECIES_GOROCHU, 1), TYPE_ELECTRIC);
    EXPECT_EQ(GetSpeciesBaseStat(SPECIES_GOROCHU, STAT_HP), 75);
    EXPECT_EQ(GetSpeciesBaseStat(SPECIES_GOROCHU, STAT_ATK), 130);
    EXPECT_EQ(GetSpeciesBaseStat(SPECIES_GOROCHU, STAT_DEF), 80);
    EXPECT_EQ(GetSpeciesBaseStat(SPECIES_GOROCHU, STAT_SPATK), 90);
    EXPECT_EQ(GetSpeciesBaseStat(SPECIES_GOROCHU, STAT_SPDEF), 75);
    EXPECT_EQ(GetSpeciesBaseStat(SPECIES_GOROCHU, STAT_SPEED), 90);
    for (i = 0; i < NUM_STATS; i++)
        total += GetSpeciesBaseStat(SPECIES_GOROCHU, i);
    EXPECT_EQ(total, 540);
    EXPECT_EQ(GetAbilityBySpecies(SPECIES_GOROCHU, 0), ABILITY_STATIC);
    EXPECT_EQ(GetAbilityBySpecies(SPECIES_GOROCHU, 1), ABILITY_FLASH_FIRE);
    EXPECT_EQ(GetAbilityBySpecies(SPECIES_GOROCHU, 2), ABILITY_RECKLESS);
    EXPECT_EQ(GetSpeciesPreEvolution(SPECIES_GOROCHU), SPECIES_RAICHU);
}

TEST("Gorochu (F045): a Fire Stone evolves Kantonian Raichu at any level")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    u32 level;
    PARAMETRIZE { level = 1; }
    PARAMETRIZE { level = 26; }
    PARAMETRIZE { level = 60; }
    PARAMETRIZE { level = 100; }
    CreateMon(&mon, SPECIES_RAICHU, level, 0, OTID_STRUCT_PRESET(0));
    EXPECT_EQ(StoneTarget(&mon, ITEM_FIRE_STONE), SPECIES_GOROCHU);
    // No other stone does, and levelling never does.
    EXPECT_EQ(StoneTarget(&mon, ITEM_THUNDER_STONE), SPECIES_NONE);
    EXPECT_EQ(StoneTarget(&mon, ITEM_WATER_STONE), SPECIES_NONE);
    EXPECT_EQ(GetEvolutionTargetSpecies(&mon, EVO_MODE_NORMAL, ITEM_NONE, NULL, NULL, CHECK_EVO), SPECIES_NONE);
}

TEST("Gorochu (F045): Alolan Raichu, the Mega forms, Pikachu and Gorochu reject the Fire Stone (it is kept)")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    u32 species;
    PARAMETRIZE { species = SPECIES_RAICHU_ALOLA; }
    PARAMETRIZE { species = SPECIES_RAICHU_MEGA_X; }
    PARAMETRIZE { species = SPECIES_RAICHU_MEGA_Y; }
    PARAMETRIZE { species = SPECIES_PIKACHU; }
    PARAMETRIZE { species = SPECIES_GOROCHU; }
    CreateMon(&mon, species, 50, 0, OTID_STRUCT_PRESET(0));
    EXPECT_EQ(StoneTarget(&mon, ITEM_FIRE_STONE), SPECIES_NONE);
    // The Bag's item use reports "no effect" (TRUE): party_menu.c removes the stone only on FALSE.
    EXPECT(ExecuteTableBasedItemEffect(&mon, ITEM_FIRE_STONE, 0, 0));
    EXPECT_EQ(GetMonData(&mon, MON_DATA_SPECIES), species);
}

TEST("Gorochu (F045): Pikachu's Thunder Stone route and Raichu's Mega paths are unchanged")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    CreateMon(&mon, SPECIES_PIKACHU, 20, 0, OTID_STRUCT_PRESET(0));
    EXPECT_EQ(StoneTarget(&mon, ITEM_THUNDER_STONE), SPECIES_RAICHU);
    CreateMon(&mon, SPECIES_RAICHU, 50, 0, OTID_STRUCT_PRESET(0));
    EXPECT_EQ(Ascension_MegaTargetForStone(&mon, ITEM_RAICHUNITE_X), SPECIES_RAICHU_MEGA_X);
    EXPECT_EQ(Ascension_MegaTargetForStone(&mon, ITEM_RAICHUNITE_Y), SPECIES_RAICHU_MEGA_Y);
    CreateMon(&mon, SPECIES_GOROCHU, 50, 0, OTID_STRUCT_PRESET(0));
    EXPECT_EQ(Ascension_MegaTargetForStone(&mon, ITEM_NONE), SPECIES_NONE);   // no Mega of its own
}

TEST("Gorochu (F045): 4x weak to Ground, resists Fire, Steel and Flying-type moves are neutral or resisted")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    EXPECT_EQ(uq4_12_multiply(GetTypeModifier(TYPE_GROUND, TYPE_FIRE), GetTypeModifier(TYPE_GROUND, TYPE_ELECTRIC)), UQ_4_12(4.0));
    EXPECT_EQ(uq4_12_multiply(GetTypeModifier(TYPE_WATER, TYPE_FIRE), GetTypeModifier(TYPE_WATER, TYPE_ELECTRIC)), UQ_4_12(2.0));
    EXPECT_EQ(uq4_12_multiply(GetTypeModifier(TYPE_STEEL, TYPE_FIRE), GetTypeModifier(TYPE_STEEL, TYPE_ELECTRIC)), UQ_4_12(0.25));
    EXPECT_EQ(uq4_12_multiply(GetTypeModifier(TYPE_FLYING, TYPE_FIRE), GetTypeModifier(TYPE_FLYING, TYPE_ELECTRIC)), UQ_4_12(0.5));
}

TEST("Gorochu (F045): classic moves offer Fire Punch on evolving; Thunder Punch is at the move reminder")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    const struct LevelUpMove *ls = GetSpeciesLevelUpLearnset(SPECIES_GOROCHU);
    u32 i;
    bool32 evoFirePunch = FALSE, oneThunderPunch = FALSE;
    for (i = 0; ls[i].move != LEVEL_UP_MOVE_END; i++)
    {
        if (ls[i].level == 0 && ls[i].move == MOVE_FIRE_PUNCH)
            evoFirePunch = TRUE;
        if (ls[i].level == 1 && ls[i].move == MOVE_THUNDER_PUNCH)
            oneThunderPunch = TRUE;
    }
    EXPECT(evoFirePunch);
    EXPECT(oneThunderPunch);
    gAscensionMoveListTestOverride = FALSE;
    // A Lv 30 Gorochu knows its four latest moves, not Thunder Punch: the reminder has it.
    CreateMon(&mon, SPECIES_GOROCHU, 30, 0, OTID_STRUCT_PRESET(0));
    EXPECT(!MonKnowsMove(&mon, MOVE_THUNDER_PUNCH));
    EXPECT(HasMoveToRelearn(&mon.box, MOVE_RELEARNER_LEVEL_UP_MOVES));
}

// F048 (D097-6): the Pikachu family's trees are the talent editor's acceptance mapping. Raichu's seven
// lines carry over and Gorochu adds an 8th, the Fire Punch line (Fire Fang 12, Flame Charge 24,
// Flamethrower or Flare Blitz 48). Thunder Punch (Nuzzle line, 40) needs Discharge; Volt Tackle
// (Quick Attack line, 54) needs Volt Switch.
static void ChooseMove(struct Pokemon *mon, u16 move)
{
    u32 species = GetMonData(mon, MON_DATA_SPECIES), b, level, c;
    for (b = 0; b < Ascension_TalentBranchCount(species); b++)
        for (level = 1; level <= 100; level++)
            for (c = 0; c < 4; c++)
                if (Ascension_TalentBranchMove(species, b, level, c) == move)
                {
                    Ascension_SetTalentChoice(mon, b, c);
                    return;
                }
    EXPECT(FALSE);   // not in the tree
}

TEST("Gorochu (F045): talent trees, a low-level evolution keeps Raichu's lines and adds the Fire Punch line")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    gAscensionMoveListTestOverride = TRUE;
    gAscensionTalentGatesTestOverride = TRUE;
    CreateMon(&mon, SPECIES_RAICHU, 26, 0, OTID_STRUCT_PRESET(0));
    SetGate(&mon, GATE(40, 40, 40), ALL_PIPS);
    EXPECT_EQ(Ascension_TalentBranchCount(SPECIES_RAICHU), 7);
    EXPECT_EQ(Ascension_TalentBranchCount(SPECIES_GOROCHU), 8);
    EXPECT(ListHas(&mon, MOVE_ELECTRO_BALL));
    EXPECT(ListHas(&mon, MOVE_SPARK));
    EXPECT(!ListHas(&mon, MOVE_FLAME_CHARGE));
    Evolve(&mon);
    EXPECT(ListHas(&mon, MOVE_ELECTRO_BALL));    // Raichu's progress carries
    EXPECT(ListHas(&mon, MOVE_SPARK));           // learned at 1 on Raichu, kept though Gorochu's is at 16
    EXPECT(ListHas(&mon, MOVE_THUNDER_WAVE));
    EXPECT(ListHas(&mon, MOVE_PROTECT) || ListHas(&mon, MOVE_ENDURE));   // the shared Defense Curl line
    EXPECT(ListHas(&mon, MOVE_FLAME_CHARGE));    // the new 8th line, at its level
    EXPECT(!ListHas(&mon, MOVE_THUNDER_PUNCH));  // needs Discharge (Lv 36)
    gAscensionTalentGatesTestOverride = FALSE;
    gAscensionMoveListTestOverride = FALSE;
}

TEST("Gorochu (F045): talent trees, a late evolution reaches the top of each line")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    gAscensionMoveListTestOverride = TRUE;
    gAscensionTalentGatesTestOverride = TRUE;
    CreateMon(&mon, SPECIES_RAICHU, 60, 0, OTID_STRUCT_PRESET(0));
    SetGate(&mon, GATE(180, 100, 100), ALL_PIPS);
    ChooseMove(&mon, MOVE_DISCHARGE);
    Evolve(&mon);
    EXPECT(ListHas(&mon, MOVE_DISCHARGE));
    EXPECT(ListHas(&mon, MOVE_THUNDER_PUNCH));
    EXPECT(ListHas(&mon, MOVE_ELECTRIC_TERRAIN));
    EXPECT(ListHas(&mon, MOVE_FLAMETHROWER));    // the first option at 48
    EXPECT(!ListHas(&mon, MOVE_VOLT_TACKLE));    // needs Volt Switch
    gAscensionTalentGatesTestOverride = FALSE;
    gAscensionMoveListTestOverride = FALSE;
}

TEST("Gorochu (F045): Raichu's Volt Switch pick opens Volt Tackle; the Fire Punch line's second option is Flare Blitz")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    gAscensionMoveListTestOverride = TRUE;
    gAscensionTalentGatesTestOverride = TRUE;
    CreateMon(&mon, SPECIES_RAICHU, 60, 0, OTID_STRUCT_PRESET(0));
    SetGate(&mon, GATE(180, 100, 100), ALL_PIPS);
    ChooseMove(&mon, MOVE_VOLT_SWITCH);
    Evolve(&mon);
    ChooseMove(&mon, MOVE_FLARE_BLITZ);
    Ascension_RefreshMoveCache(&mon);
    EXPECT(ListHas(&mon, MOVE_VOLT_SWITCH));
    EXPECT(ListHas(&mon, MOVE_VOLT_TACKLE));
    EXPECT(ListHas(&mon, MOVE_FLARE_BLITZ));
    EXPECT(!ListHas(&mon, MOVE_THUNDER_PUNCH));  // needs Discharge
    gAscensionTalentGatesTestOverride = FALSE;
    gAscensionMoveListTestOverride = FALSE;
}

TEST("Gorochu (F045): ability slots carry over on evolving (classic slots)")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    u32 slot;
    static const u16 sExpected[] = {ABILITY_STATIC, ABILITY_FLASH_FIRE, ABILITY_RECKLESS};
    gAscensionMoveListTestOverride = FALSE;
    for (slot = 0; slot < 3; slot++)
    {
        CreateMon(&mon, SPECIES_RAICHU, 40, 0, OTID_STRUCT_PRESET(0));
        SetMonData(&mon, MON_DATA_ABILITY_NUM, &slot);
        Evolve(&mon);
        EXPECT_EQ(GetMonAbility(&mon), sExpected[slot]);
    }
}

TEST("Gorochu (F045): ability nodes carry over (talent trees: Lightning Rod -> Flash Fire; Reckless at 45 Assault)")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    gAscensionMoveListTestOverride = TRUE;
    gAscensionTalentGatesTestOverride = TRUE;
    // No node: Static, as Raichu.
    CreateMon(&mon, SPECIES_RAICHU, 45, 0, OTID_STRUCT_PRESET(0));
    SetGate(&mon, GATE(40, 40, 40), 0);
    EXPECT_EQ(GetMonAbility(&mon), ABILITY_STATIC);
    Evolve(&mon);
    EXPECT_EQ(GetMonAbility(&mon), ABILITY_STATIC);
    // Raichu's Lv 40 Defense node (Lightning Rod) is Gorochu's Flash Fire.
    CreateMon(&mon, SPECIES_RAICHU, 45, 0, OTID_STRUCT_PRESET(0));
    SetGate(&mon, GATE(40, 100, 40), 0);
    EXPECT_EQ(GetMonAbility(&mon), ABILITY_LIGHTNING_ROD);
    Evolve(&mon);
    EXPECT_EQ(GetMonAbility(&mon), ABILITY_FLASH_FIRE);
    // An Assault-led Gorochu at 45 is Reckless.
    CreateMon(&mon, SPECIES_RAICHU, 45, 0, OTID_STRUCT_PRESET(0));
    SetGate(&mon, GATE(100, 40, 40), 0);
    Evolve(&mon);
    EXPECT_EQ(GetMonAbility(&mon), ABILITY_RECKLESS);
    gAscensionTalentGatesTestOverride = FALSE;
    gAscensionMoveListTestOverride = FALSE;
}

// PR #86 review: with an 8th branch, the TM move Raichu joined in its spare 8th place hid Fire Punch.
// F046 (D095): that TM move steps aside instead (an HM: no item back; see tm_step_aside.c).
TEST("Gorochu (F045): a TM move Raichu joined does not hide Fire Punch after evolving")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    gAscensionMoveListTestOverride = TRUE;
    gAscensionTalentGatesTestOverride = TRUE;
    CreateMon(&mon, SPECIES_RAICHU, 30, 0, OTID_STRUCT_PRESET(0));
    SetGate(&mon, GATE(40, 40, 40), 0);
    UseWideTree(0, SPECIES_GOROCHU, MAX_BATTLE_MOVES);   // F049: a full list after evolving (wide_tree.h)
    EXPECT_EQ(Ascension_TeachMove(&mon, MOVE_SURF, TALENT_SLOT_ASK), TALENT_TEACH_JOINED);
    EXPECT(ListHas(&mon, MOVE_SURF));
    Evolve(&mon);
    EXPECT(ListHas(&mon, MOVE_FIRE_PUNCH));
    EXPECT(!ListHas(&mon, MOVE_SURF));
    StopWideTrees();
    gAscensionTalentGatesTestOverride = FALSE;
    gAscensionMoveListTestOverride = FALSE;
}
