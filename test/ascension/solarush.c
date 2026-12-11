// Pokémon Ascension F044 (D089, D090): Mega Rapidash, Solarush and Spark Kindler.
#include "global.h"
#include "test/test.h"
#include "test/overworld_script.h"
#include "ascension_moves.h"
#include "ascension_solarush.h"
#include "battle_lab.h"
#include "config/ascension.h"
#include "daycare.h"
#include "egg_hatch.h"
#include "event_data.h"
#include "party_menu.h"
#include "pokemon_storage_system.h"
#include "item.h"
#include "move.h"
#include "constants/form_change_types.h"

enum Species GetFormChangeTargetSpecies(struct Pokemon *mon, enum FormChanges method);   // pokemon.c


static void Make(struct Pokemon *mon, u32 species, u32 level, bool32 kindler)
{
    CreateMon(mon, species, level, 0, OTID_STRUCT_PRESET(0));
    SetMonData(mon, MON_DATA_ASC_SPARK_KINDLER, &kindler);
}

static u32 EvolvesInto(struct Pokemon *mon)
{
    bool32 canStop = TRUE;
    return GetEvolutionTargetSpecies(mon, EVO_MODE_NORMAL, ITEM_NONE, NULL, &canStop, CHECK_EVO);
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

// --- Data -----------------------------------------------------------------------------------

TEST("Solarush (F044): species data, stable ids and evolutions")
{
    EXPECT_EQ(SPECIES_RAPIDASH_MEGA, 1574);
    EXPECT_EQ(SPECIES_SOLARUSH, 1575);
    EXPECT_EQ(ITEM_RAPIDASHITE, 878);
    EXPECT_EQ(ABILITY_SPARK_KINDLER, 320);
    EXPECT_EQ(SPECIES_OMNIYENA, 1573);   // earlier custom ids unchanged
    EXPECT_EQ(GetSpeciesType(SPECIES_SOLARUSH, 0), TYPE_FIRE);
    EXPECT_EQ(GetSpeciesType(SPECIES_SOLARUSH, 1), TYPE_ELECTRIC);
    EXPECT_EQ(GetSpeciesAbility(SPECIES_SOLARUSH, 0), ABILITY_SPARK_KINDLER);
    EXPECT_EQ(GetSpeciesAbility(SPECIES_SOLARUSH, 2), ABILITY_SPARK_KINDLER);
    EXPECT_EQ(SpeciesToNationalPokedexNum(SPECIES_SOLARUSH), NATIONAL_DEX_OMNIYENA + 1);
    EXPECT_EQ(GetSpeciesType(SPECIES_RAPIDASH_MEGA, 0), TYPE_FIRE);
    EXPECT_EQ(GetSpeciesType(SPECIES_RAPIDASH_MEGA, 1), TYPE_FLYING);
    EXPECT_EQ(GetSpeciesAbility(SPECIES_RAPIDASH_MEGA, 0), ABILITY_AERILATE);
    EXPECT(gSpeciesInfo[SPECIES_RAPIDASH_MEGA].isMegaEvolution);
    EXPECT_EQ(GetItemHoldEffect(ITEM_RAPIDASHITE), HOLD_EFFECT_MEGA_STONE);
    EXPECT(gAbilitiesInfo[ABILITY_SPARK_KINDLER].cantBeCopied);
    EXPECT(gAbilitiesInfo[ABILITY_SPARK_KINDLER].cantBeSwapped);
    EXPECT(gAbilitiesInfo[ABILITY_SPARK_KINDLER].cantBeTraced);
}

TEST("Solarush (F044): the eligibility bit is saved with the Pokémon and leaves its neighbours alone")
{
    struct Pokemon mon, copy;
    struct BoxPokemon box;
    u32 v, hp, shiny;
    Make(&mon, SPECIES_PONYTA, 5, FALSE);
    shiny = GetMonData(&mon, MON_DATA_IS_SHINY);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_ASC_SPARK_KINDLER), 0);
    hp = GetMonData(&mon, MON_DATA_HP);
    v = TRUE; SetMonData(&mon, MON_DATA_ASC_SPARK_KINDLER, &v);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_ASC_SPARK_KINDLER), 1);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_HP), hp);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_IS_SHINY), shiny);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_SANITY_IS_BAD_EGG), FALSE);
    // Stored (the box struct is what the save holds) and taken back.
    box = mon.box;
    BoxMonToMon(&box, &copy);
    EXPECT_EQ(GetMonData(&copy, MON_DATA_ASC_SPARK_KINDLER), 1);
    v = FALSE; SetMonData(&mon, MON_DATA_ASC_SPARK_KINDLER, &v);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_ASC_SPARK_KINDLER), 0);
}

TEST("Solarush (F044): Spark Kindler is the ability only with the bit, on the five species")
{
    struct Pokemon mon;
    u32 move = 0;
    PARAMETRIZE { move = FALSE; }
    PARAMETRIZE { move = TRUE; }
    gAscensionMoveListTestOverride = move;   // classic slots and talent trees alike
    Make(&mon, SPECIES_RAPIDASH, 50, FALSE);
    EXPECT_NE(GetMonAbility(&mon), ABILITY_SPARK_KINDLER);
    Make(&mon, SPECIES_RAPIDASH, 50, TRUE);
    EXPECT_EQ(GetMonAbility(&mon), ABILITY_SPARK_KINDLER);
    Make(&mon, SPECIES_PONYTA, 5, TRUE);
    EXPECT_EQ(GetMonAbility(&mon), ABILITY_SPARK_KINDLER);
    Make(&mon, SPECIES_BLITZLE, 5, TRUE);
    EXPECT_EQ(GetMonAbility(&mon), ABILITY_SPARK_KINDLER);
    Make(&mon, SPECIES_ZEBSTRIKA, 50, TRUE);
    EXPECT_EQ(GetMonAbility(&mon), ABILITY_SPARK_KINDLER);
    Make(&mon, SPECIES_RAPIDASH_GALAR, 50, TRUE);   // not a Spark Kindler species
    EXPECT_NE(GetMonAbility(&mon), ABILITY_SPARK_KINDLER);
    Make(&mon, SPECIES_RAPIDASH_MEGA, 50, TRUE);    // a Mega keeps its own ability
    EXPECT_EQ(GetMonAbility(&mon), ABILITY_AERILATE);
    // An ability slot change (Ability Capsule/Patch) changes nothing for eligibility.
    Make(&mon, SPECIES_RAPIDASH, 50, FALSE);
    move = 2; SetMonData(&mon, MON_DATA_ABILITY_NUM, &move);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_ASC_SPARK_KINDLER), 0);
    EXPECT_NE(GetMonAbility(&mon), ABILITY_SPARK_KINDLER);
    gAscensionMoveListTestOverride = FALSE;
}

// --- Evolution ------------------------------------------------------------------------------

TEST("Solarush (F044): an eligible Rapidash or Zebstrika evolves at Lv 50, not 49; ineligible ones never")
{
    struct Pokemon mon;
    u32 species = 0;
    PARAMETRIZE { species = SPECIES_RAPIDASH; }
    PARAMETRIZE { species = SPECIES_ZEBSTRIKA; }
    Make(&mon, species, 49, TRUE);
    EXPECT_EQ(EvolvesInto(&mon), SPECIES_NONE);
    Make(&mon, species, 50, TRUE);
    EXPECT_EQ(EvolvesInto(&mon), SPECIES_SOLARUSH);
    Make(&mon, species, 100, TRUE);
    EXPECT_EQ(EvolvesInto(&mon), SPECIES_SOLARUSH);
    Make(&mon, species, 50, FALSE);
    EXPECT_EQ(EvolvesInto(&mon), SPECIES_NONE);
    Make(&mon, species, 100, FALSE);
    EXPECT_EQ(EvolvesInto(&mon), SPECIES_NONE);
}

TEST("Solarush (F044): Ponyta and Blitzle keep their evolution levels, eligible or not")
{
    struct Pokemon mon;
    u32 kindler = 0;
    PARAMETRIZE { kindler = FALSE; }
    PARAMETRIZE { kindler = TRUE; }
    Make(&mon, SPECIES_PONYTA, 39, kindler);
    EXPECT_EQ(EvolvesInto(&mon), SPECIES_NONE);
    Make(&mon, SPECIES_PONYTA, 40, kindler);
    EXPECT_EQ(EvolvesInto(&mon), SPECIES_RAPIDASH);
    Make(&mon, SPECIES_PONYTA, 60, kindler);   // a late Ponyta becomes Rapidash first
    EXPECT_EQ(EvolvesInto(&mon), SPECIES_RAPIDASH);
    Make(&mon, SPECIES_BLITZLE, 26, kindler);
    EXPECT_EQ(EvolvesInto(&mon), SPECIES_NONE);
    Make(&mon, SPECIES_BLITZLE, 27, kindler);
    EXPECT_EQ(EvolvesInto(&mon), SPECIES_ZEBSTRIKA);
    Make(&mon, SPECIES_RAPIDASH_GALAR, 60, TRUE);
    EXPECT_EQ(EvolvesInto(&mon), SPECIES_NONE);
}

TEST("Solarush (F044): Spark Kindler and its hatch move carry through both evolutions")
{
    struct Pokemon mon;
    u32 species = 0, move = 0, mid = 0;
    PARAMETRIZE { species = SPECIES_PONYTA;  mid = SPECIES_RAPIDASH;  move = MOVE_SPARK; }
    PARAMETRIZE { species = SPECIES_BLITZLE; mid = SPECIES_ZEBSTRIKA; move = MOVE_EMBER; }
    gAscensionMoveListTestOverride = TRUE;
    Make(&mon, species, 1, FALSE);
    Ascension_GiveSparkKindler(&mon);
    EXPECT(ListHas(&mon, move));
    EXPECT(MonKnowsMove(&mon, move));
    // Evolve as the evolution scene does: set the species, then carry the talent data over.
    SetMonData(&mon, MON_DATA_SPECIES, &mid);
    Ascension_OnEvolve(&mon, species);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_ASC_SPARK_KINDLER), 1);
    EXPECT_EQ(GetMonAbility(&mon), ABILITY_SPARK_KINDLER);
    EXPECT(ListHas(&mon, move));
    {
        u32 lvl50 = gExperienceTables[gSpeciesInfo[mid].growthRate][50];
        SetMonData(&mon, MON_DATA_EXP, &lvl50);
        CalculateMonStats(&mon);
    }
    EXPECT_EQ(EvolvesInto(&mon), SPECIES_SOLARUSH);
    species = SPECIES_SOLARUSH;
    SetMonData(&mon, MON_DATA_SPECIES, &species);
    Ascension_OnEvolve(&mon, mid);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_ASC_SPARK_KINDLER), 1);
    EXPECT_EQ(GetMonAbility(&mon), ABILITY_SPARK_KINDLER);
    gAscensionMoveListTestOverride = FALSE;
}

// --- Day Care -------------------------------------------------------------------------------

#define STORE_PAIR_IN_DAYCARE()                                                                  \
    StorePokemonInDaycare(&gParties[B_TRAINER_PLAYER][0], &gSaveBlock1Ptr->daycare.mons[0]);   \
    StorePokemonInDaycare(&gParties[B_TRAINER_PLAYER][0], &gSaveBlock1Ptr->daycare.mons[1]);

TEST("Solarush (F044): Rapidash x Zebstrika in either order; the stored roll decides each egg")
{
    u32 offspring = 0, roll = 0, hatchMove = 0, motherIsRapidash = 0;
    ZeroPlayerPartyMons();
    gSaveBlock1Ptr->daycare.offspringPersonality = 0;
    PARAMETRIZE { motherIsRapidash = TRUE;  roll = ASC_SK_ROLL_YES; }
    PARAMETRIZE { motherIsRapidash = TRUE;  roll = 0; }
    PARAMETRIZE { motherIsRapidash = FALSE; roll = ASC_SK_ROLL_YES; }
    PARAMETRIZE { motherIsRapidash = FALSE; roll = 0; }
    if (motherIsRapidash)
    {
        RUN_OVERWORLD_SCRIPT(givemon SPECIES_RAPIDASH, 50, gender=MON_FEMALE; givemon SPECIES_ZEBSTRIKA, 50, gender=MON_MALE;);
        offspring = SPECIES_PONYTA; hatchMove = MOVE_SPARK;
    }
    else
    {
        RUN_OVERWORLD_SCRIPT(givemon SPECIES_RAPIDASH, 50, gender=MON_MALE; givemon SPECIES_ZEBSTRIKA, 50, gender=MON_FEMALE;);
        offspring = SPECIES_BLITZLE; hatchMove = MOVE_EMBER;
    }
    STORE_PAIR_IN_DAYCARE();
    EXPECT(Ascension_IsSolarushCross(&gSaveBlock1Ptr->daycare));
    gSaveBlock1Ptr->daycare.offspringPersonality = ASC_SK_ROLL_MARKER | roll;   // the pending egg's roll
    RUN_OVERWORLD_SCRIPT( special GiveEggFromDaycare; );
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), offspring);
    EXPECT(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_IS_EGG));
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_ASC_SPARK_KINDLER), roll ? 1 : 0);
    EXPECT_EQ(MonKnowsMove(&gParties[B_TRAINER_PLAYER][0], hatchMove), roll ? TRUE : FALSE);
    EXPECT_EQ(gSaveBlock1Ptr->daycare.offspringPersonality, 0);   // used up by collecting
    // Hatching keeps both.
    gSpecialVar_0x8004 = 0;
    ScriptHatchMon();
    EXPECT(!GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_IS_EGG));
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_ASC_SPARK_KINDLER), roll ? 1 : 0);
    EXPECT_EQ(MonKnowsMove(&gParties[B_TRAINER_PLAYER][0], hatchMove), roll ? TRUE : FALSE);
    EXPECT_EQ(GetMonAbility(&gParties[B_TRAINER_PLAYER][0]) == ABILITY_SPARK_KINDLER, roll ? TRUE : FALSE);
}

TEST("Solarush (F044): the roll is made once when the egg is pending and kept until collected")
{
    u32 first, i, yes = 0;
    ZeroPlayerPartyMons();
    RUN_OVERWORLD_SCRIPT(givemon SPECIES_RAPIDASH, 50, gender=MON_FEMALE; givemon SPECIES_ZEBSTRIKA, 50, gender=MON_MALE;);
    STORE_PAIR_IN_DAYCARE();
    gSaveBlock1Ptr->daycare.offspringPersonality = 0;
    TriggerPendingDaycareEgg();
    first = gSaveBlock1Ptr->daycare.offspringPersonality;
    EXPECT_EQ(first & ASC_SK_ROLL_MASK, ASC_SK_ROLL_MARKER);
    EXPECT_EQ(first & EGG_GENDER_MALE, 0);   // never read as Nidoran/Illumise's gender bit
    // Saved with the Day Care: triggering again (or reloading) does not roll again.
    for (i = 0; i < 20; i++)
    {
        TriggerPendingDaycareEgg();
        EXPECT_EQ(gSaveBlock1Ptr->daycare.offspringPersonality, first);
    }
    // About one egg in four.
    for (i = 0; i < 2000; i++)
    {
        gSaveBlock1Ptr->daycare.offspringPersonality = 0;
        Ascension_DaycareOnEggPending(&gSaveBlock1Ptr->daycare);
        yes += (gSaveBlock1Ptr->daycare.offspringPersonality & ASC_SK_ROLL_YES) != 0;
    }
    EXPECT_GT(yes, 400);
    EXPECT_LT(yes, 600);
    // Collecting gives the stored result to the egg and clears it.
    gSaveBlock1Ptr->daycare.offspringPersonality = first;
    RUN_OVERWORLD_SCRIPT( special GiveEggFromDaycare; );
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_ASC_SPARK_KINDLER), first & ASC_SK_ROLL_YES);
    EXPECT_EQ(gSaveBlock1Ptr->daycare.offspringPersonality, 0);
    FlagClear(FLAG_PENDING_DAYCARE_EGG);
}

TEST("Solarush (F044): other pairs never give Spark Kindler, even with a stored roll")
{
    u32 father = 0, mother = 0, eligibleParent = 0;
    ZeroPlayerPartyMons();
    PARAMETRIZE { mother = SPECIES_RAPIDASH;       father = SPECIES_RAPIDASH;  eligibleParent = FALSE; }
    PARAMETRIZE { mother = SPECIES_ZEBSTRIKA;      father = SPECIES_ZEBSTRIKA; eligibleParent = FALSE; }
    PARAMETRIZE { mother = SPECIES_RAPIDASH_GALAR; father = SPECIES_ZEBSTRIKA; eligibleParent = FALSE; }
    PARAMETRIZE { mother = SPECIES_SOLARUSH;       father = SPECIES_ZEBSTRIKA; eligibleParent = TRUE; }
    PARAMETRIZE { mother = SPECIES_PONYTA;         father = SPECIES_ZEBSTRIKA; eligibleParent = TRUE; }
    PARAMETRIZE { mother = SPECIES_RAPIDASH;       father = SPECIES_DITTO;     eligibleParent = TRUE; }
    PARAMETRIZE { mother = SPECIES_RAPIDASH;       father = SPECIES_RAPIDASH;  eligibleParent = TRUE; }
    VarSet(VAR_0x8000, mother);
    VarSet(VAR_0x8001, father);
    RUN_OVERWORLD_SCRIPT(givemon VAR_0x8000, 50, gender=MON_FEMALE; givemon VAR_0x8001, 50, gender=MON_MALE;);
    if (eligibleParent)   // a parent that has Spark Kindler itself passes nothing on
    {
        u32 yes = TRUE;
        SetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_ASC_SPARK_KINDLER, &yes);
        SetMonData(&gParties[B_TRAINER_PLAYER][1], MON_DATA_ASC_SPARK_KINDLER, &yes);
    }
    STORE_PAIR_IN_DAYCARE();
    EXPECT(!Ascension_IsSolarushCross(&gSaveBlock1Ptr->daycare));
    gSaveBlock1Ptr->daycare.offspringPersonality = ASC_SK_ROLL_MARKER | ASC_SK_ROLL_YES;
    RUN_OVERWORLD_SCRIPT( special GiveEggFromDaycare; );
    EXPECT(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_IS_EGG));
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_ASC_SPARK_KINDLER), 0);
    EXPECT(!MonKnowsMove(&gParties[B_TRAINER_PLAYER][0], MOVE_SPARK));
}

TEST("Solarush (F044): with talent trees the egg's hatch move joins its global chain")
{
    u32 roll = 0;
    PARAMETRIZE { roll = ASC_SK_ROLL_YES; }
    PARAMETRIZE { roll = 0; }
    gAscensionMoveListTestOverride = TRUE;
    ZeroPlayerPartyMons();
    RUN_OVERWORLD_SCRIPT(givemon SPECIES_RAPIDASH, 50, gender=MON_FEMALE; givemon SPECIES_ZEBSTRIKA, 50, gender=MON_MALE;);
    STORE_PAIR_IN_DAYCARE();
    gSaveBlock1Ptr->daycare.offspringPersonality = ASC_SK_ROLL_MARKER | roll;
    RUN_OVERWORLD_SCRIPT( special GiveEggFromDaycare; );
    EXPECT_EQ(ListHas(&gParties[B_TRAINER_PLAYER][0], MOVE_SPARK), roll ? TRUE : FALSE);
    gSpecialVar_0x8004 = 0;
    ScriptHatchMon();
    EXPECT_EQ(ListHas(&gParties[B_TRAINER_PLAYER][0], MOVE_SPARK), roll ? TRUE : FALSE);
    gAscensionMoveListTestOverride = FALSE;
}

TEST("Spark Kindler (F044): the bonus adds no energy cost")
{
    // The cost comes from the move alone (BattleLab_EnergyCost has no battler or damage input).
    EXPECT_EQ(BattleLab_EnergyCost(MOVE_SPARK, 300), 300 * (GetMovePower(MOVE_SPARK) / ASCENSION_MOVE_COST_DIVISOR) / 100);
    EXPECT_EQ(BattleLab_EnergyCost(MOVE_EMBER, 300), 300 * (GetMovePower(MOVE_EMBER) / ASCENSION_MOVE_COST_DIVISOR) / 100);
}

// --- Mega Rapidash --------------------------------------------------------------------------

TEST("Mega Rapidash (F044): Rapidashite gives Kantonian Rapidash its Mega; equipping alone never evolves")
{
    struct Pokemon mon;
    bool32 canStop = TRUE;
    u32 item = ITEM_RAPIDASHITE, attuned;
    gAscensionMoveListTestOverride = TRUE;
    Make(&mon, SPECIES_RAPIDASH, 60, FALSE);
    EXPECT_EQ(Ascension_MegaTargetForStone(&mon, ITEM_RAPIDASHITE), SPECIES_RAPIDASH_MEGA);
    SetMonData(&mon, MON_DATA_HELD_ITEM, &item);
    EXPECT_EQ(GetEvolutionTargetSpecies(&mon, EVO_MODE_NORMAL, ITEM_NONE, NULL, &canStop, CHECK_EVO), SPECIES_NONE);
    attuned = 1; SetMonData(&mon, MON_DATA_ASC_MEGA_ATTUNED, &attuned);
    EXPECT_EQ(GetEvolutionTargetSpecies(&mon, EVO_MODE_NORMAL, ITEM_NONE, NULL, &canStop, CHECK_EVO), SPECIES_RAPIDASH_MEGA);
    EXPECT_EQ(GetEvolutionTargetSpecies(&mon, EVO_MODE_NORMAL, ITEM_NONE, NULL, &canStop, DO_EVO), SPECIES_RAPIDASH_MEGA);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_HELD_ITEM), ITEM_NONE);   // used up
    // Galarian Rapidash and Ponyta have no Mega.
    Make(&mon, SPECIES_RAPIDASH_GALAR, 60, FALSE);
    EXPECT_EQ(Ascension_MegaTargetForStone(&mon, ITEM_RAPIDASHITE), SPECIES_NONE);
    Make(&mon, SPECIES_PONYTA, 60, FALSE);
    item = ITEM_RAPIDASHITE; SetMonData(&mon, MON_DATA_HELD_ITEM, &item);
    attuned = 1; SetMonData(&mon, MON_DATA_ASC_MEGA_ATTUNED, &attuned);
    EXPECT_EQ(GetEvolutionTargetSpecies(&mon, EVO_MODE_NORMAL, ITEM_NONE, NULL, &canStop, CHECK_EVO), SPECIES_RAPIDASH);
    // A permanent Mega Rapidash stays one.
    CreateMon(&mon, SPECIES_RAPIDASH_MEGA, 60, 0, OTID_STRUCT_PRESET(0));
    EXPECT_EQ(GetFormChangeTargetSpecies(&mon, FORM_CHANGE_END_BATTLE), SPECIES_RAPIDASH_MEGA);
    gAscensionMoveListTestOverride = FALSE;
}

TEST("Mega Rapidash (F044): with an attuned stone held, the Mega comes first; without it, Solarush")
{
    struct Pokemon mon;
    u32 item = ITEM_RAPIDASHITE, attuned = 1;
    gAscensionMoveListTestOverride = TRUE;
    Make(&mon, SPECIES_RAPIDASH, 55, TRUE);
    SetMonData(&mon, MON_DATA_HELD_ITEM, &item);
    SetMonData(&mon, MON_DATA_ASC_MEGA_ATTUNED, &attuned);
    EXPECT_EQ(EvolvesInto(&mon), SPECIES_RAPIDASH_MEGA);
    item = ITEM_NONE; SetMonData(&mon, MON_DATA_HELD_ITEM, &item);
    EXPECT_EQ(EvolvesInto(&mon), SPECIES_SOLARUSH);
    gAscensionMoveListTestOverride = FALSE;
}

TEST("Mega Rapidash (F044): a Lab battle never attunes (D059-2)")
{
    // Ascension_OnMegaEvolved returns before attuning in the Lab; the stone alone gives nothing.
    struct Pokemon mon;
    u32 item = ITEM_RAPIDASHITE;
    Make(&mon, SPECIES_RAPIDASH, 60, FALSE);
    SetMonData(&mon, MON_DATA_HELD_ITEM, &item);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_ASC_MEGA_ATTUNED), 0);
    EXPECT_EQ(Ascension_MegaStabiliseTarget(&mon, ITEM_RAPIDASHITE, FALSE), SPECIES_NONE);
}

TEST("Solarush (F044): the Battle Lab's Spark Kindler setting builds the inherited bit")
{
    ASSUME(ASCENSION_BATTLE_LAB);
    BattleLab_ResetTeams();
    // Offered after the species' own slots on the four carriers only; Solarush and others never.
    EXPECT_EQ(BattleLab_StepAbilitySlot(SPECIES_RAPIDASH, 2, +1), LAB_ABILITY_SPARK_KINDLER);
    EXPECT_EQ(BattleLab_StepAbilitySlot(SPECIES_RAPIDASH, LAB_ABILITY_SPARK_KINDLER, +1), 0);
    EXPECT_EQ(BattleLab_StepAbilitySlot(SPECIES_RAPIDASH, 0, -1), LAB_ABILITY_SPARK_KINDLER);
    EXPECT(!BattleLab_IsAbilitySlotValid(SPECIES_SOLARUSH, LAB_ABILITY_SPARK_KINDLER));
    EXPECT(!BattleLab_IsAbilitySlotValid(SPECIES_SWAMPERT, LAB_ABILITY_SPARK_KINDLER));
    EXPECT(!BattleLab_IsAbilitySlotValid(SPECIES_RAPIDASH_GALAR, LAB_ABILITY_SPARK_KINDLER));
    EXPECT_EQ(BattleLab_SlotAbility(SPECIES_ZEBSTRIKA, LAB_ABILITY_SPARK_KINDLER), ABILITY_SPARK_KINDLER);

    BattleLab_SetSlotSpecies(LAB_SIDE_PLAYER, 1, SPECIES_ZEBSTRIKA);
    BattleLab_SetSlotAbility(LAB_SIDE_PLAYER, 1, LAB_ABILITY_SPARK_KINDLER);
    BattleLab_SetSlotSpecies(LAB_SIDE_PLAYER, 2, SPECIES_ZEBSTRIKA);
    BattleLab_SetupScenarioParties();
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][1], MON_DATA_ASC_SPARK_KINDLER), 1);
    EXPECT_EQ(GetMonAbility(&gParties[B_TRAINER_PLAYER][1]), ABILITY_SPARK_KINDLER);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][2], MON_DATA_ASC_SPARK_KINDLER), 0);
    EXPECT_NE(GetMonAbility(&gParties[B_TRAINER_PLAYER][2]), ABILITY_SPARK_KINDLER);
}
