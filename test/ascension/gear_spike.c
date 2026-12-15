#include "global.h"
#include "test/test.h"
#include "ascension_gear_spike.h"
#include "ascension_moves.h"
#include "ascension_progression.h"
#include "load_save.h"
#include "pokemon.h"
#include "pokemon_storage_system.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/species.h"

// Pokémon Ascension F051 spike (feasibility only): move-granting gear with mastery, and an
// Ember-gated Flamethrower tutor. Real trees: Charmander's Ember branch is
// Ember 4 -> Fire Fang 17 -> Flamethrower 24 -> [Flare Blitz | Inferno] 40.

static bool32 ListHas(struct Pokemon *mon, u16 move)
{
    u16 list[MAX_BATTLE_MOVES];
    u32 i, count = Ascension_BuildTalentList(mon, list, NULL);
    for (i = 0; i < count; i++)
        if (list[i] == move)
            return TRUE;
    return FALSE;
}

static u32 ListCount(struct Pokemon *mon)
{
    u16 list[MAX_BATTLE_MOVES];
    return Ascension_BuildTalentList(mon, list, NULL);
}

static void Equip(struct Pokemon *mon, u16 item)
{
    SetMonData(mon, MON_DATA_HELD_ITEM, &item);
}

static struct Pokemon *Setup(u32 species, u32 level)
{
    gAscensionMoveListTestOverride = TRUE;
    gAscensionTalentGatesTestOverride = FALSE;
    gAscensionGearSpikeTestOverride = TRUE;
    ZeroPlayerPartyMons();
    CreateMon(&gParties[B_TRAINER_PLAYER][0], species, level, 0, OTID_STRUCT_PRESET(0));
    gPartiesCount[B_TRAINER_PLAYER] = 1;
    return &gParties[B_TRAINER_PLAYER][0];
}

static void Use(u16 move, u32 times)
{
    while (times--)
        Ascension_CountMoveUse(0, move);
}

static void Done(void)
{
    gAscensionGearSpikeTestOverride = FALSE;
    gAscensionMoveListTestOverride = FALSE;
}

TEST("Gear spike (F051): a TM worn as gear lends its move only while equipped, changing no branch")
{
    struct Pokemon *mon = Setup(SPECIES_CHARMANDER, 10);
    u32 before = ListCount(mon);
    u8 talent[ASC_MAX_BRANCHES];
    memcpy(talent, mon->box.ascTalent, sizeof(talent));
    EXPECT(!ListHas(mon, MOVE_FLAMETHROWER));
    Equip(mon, ITEM_TM_FLAMETHROWER);
    EXPECT(ListHas(mon, MOVE_FLAMETHROWER));
    EXPECT(ListHas(mon, MOVE_EMBER));              // the branch still shows Ember: borrowing is separate
    EXPECT_EQ(ListCount(mon), before + 1);         // one battle-list place, after the branches
    EXPECT_EQ(memcmp(talent, mon->box.ascTalent, sizeof(talent)), 0);
    Equip(mon, ITEM_NONE);
    EXPECT(!ListHas(mon, MOVE_FLAMETHROWER));
    EXPECT_EQ(ListCount(mon), before);
    Done();
}

TEST("Gear spike (F051): an incompatible Pokémon gets nothing from the gear")
{
    struct Pokemon *mon = Setup(SPECIES_MAGIKARP, 20);
    u32 before = ListCount(mon);
    Equip(mon, ITEM_TM_FLAMETHROWER);
    EXPECT(!ListHas(mon, MOVE_FLAMETHROWER));
    EXPECT_EQ(ListCount(mon), before);
    Done();
}

TEST("Gear spike (F051): training survives unequipping, the PC and saving; mastery teaches it by the F050 rules")
{
    struct Pokemon *mon = Setup(SPECIES_CHARMANDER, 10);
    struct BoxPokemon boxed;
    u32 pipsBefore = Ascension_GetBranchPips(mon, 0);
    Equip(mon, ITEM_TM_FLAMETHROWER);
    Use(MOVE_FLAMETHROWER, 4);
    EXPECT_EQ(AscGear_TrainingMove(mon), MOVE_FLAMETHROWER);
    EXPECT_EQ(AscGear_TrainingUses(mon), 4);
    Equip(mon, ITEM_NONE);                          // disarmed / taken off before mastery
    EXPECT(!ListHas(mon, MOVE_FLAMETHROWER));
    EXPECT_EQ(AscGear_TrainingUses(mon), 4);
    // Through the PC (box storage) and the save block's party copy.
    boxed = mon->box;
    ZeroMonData(mon);
    BoxMonToMon(&boxed, mon);
    SavePlayerParty();
    ZeroPlayerPartyMons();
    LoadPlayerParty();
    mon = &gParties[B_TRAINER_PLAYER][0];
    EXPECT_EQ(AscGear_TrainingMove(mon), MOVE_FLAMETHROWER);
    EXPECT_EQ(AscGear_TrainingUses(mon), 4);
    // Back on, finish training; mastery happens at the end of the battle.
    Equip(mon, ITEM_TM_FLAMETHROWER);
    Use(MOVE_FLAMETHROWER, ASC_GEAR_MASTERY_USES - 4);
    EXPECT_EQ(AscGear_TrainingUses(mon), ASC_GEAR_MASTERY_USES);
    Ascension_ProgressionBattleEnd();
    EXPECT_EQ(AscGear_TrainingMove(mon), MOVE_NONE);   // record cleared
    Equip(mon, ITEM_NONE);
    EXPECT(ListHas(mon, MOVE_FLAMETHROWER));         // kept without the gear
    EXPECT(!ListHas(mon, MOVE_EMBER));               // F050: it replaced Ember on the Ember branch
    EXPECT_EQ(Ascension_MoveLearnState(mon, MOVE_EMBER), ASC_LEARN_LEARNED);   // Ember was learned before
    EXPECT_EQ(Ascension_GetBranchPips(mon, 0), pipsBefore);   // native mastery untouched
    Done();
}

TEST("Gear spike (F051): another gear's move starts the one training record over")
{
    struct Pokemon *mon = Setup(SPECIES_CHARMANDER, 10);
    Equip(mon, ITEM_TM_FLAMETHROWER);
    Use(MOVE_FLAMETHROWER, 5);
    Equip(mon, ITEM_TM_DIG);
    EXPECT(ListHas(mon, MOVE_DIG));
    Use(MOVE_DIG, 1);
    EXPECT_EQ(AscGear_TrainingMove(mon), MOVE_DIG);
    EXPECT_EQ(AscGear_TrainingUses(mon), 1);
    Done();
}

TEST("Gear spike (F051): an off-tree gear move masters into a TM join; with no join left the gear keeps lending it")
{
    struct Pokemon *mon = Setup(SPECIES_CHARMANDER, 10);
    bool32 mastered;
    Equip(mon, ITEM_TM_DIG);
    Use(MOVE_DIG, ASC_GEAR_MASTERY_USES);
    EXPECT_EQ(AscGear_TryMaster(mon, &mastered), TALENT_TEACH_JOINED);
    EXPECT(mastered);
    Equip(mon, ITEM_NONE);
    EXPECT(ListHas(mon, MOVE_DIG));
    // The second join fills the D027-2 limit of two; a third off-tree mastery is refused.
    EXPECT_EQ(Ascension_TeachMove(mon, MOVE_BRICK_BREAK, TALENT_SLOT_ASK), TALENT_TEACH_JOINED);
    Equip(mon, ITEM_TM_TOXIC);
    Use(MOVE_TOXIC, ASC_GEAR_MASTERY_USES);
    EXPECT_NE(AscGear_TryMaster(mon, &mastered), TALENT_TEACH_JOINED);
    EXPECT(!mastered);
    EXPECT_EQ(AscGear_TrainingUses(mon), ASC_GEAR_MASTERY_USES);   // kept, full
    EXPECT(ListHas(mon, MOVE_TOXIC));                               // still borrowed
    Equip(mon, ITEM_NONE);
    EXPECT(!ListHas(mon, MOVE_TOXIC));
    Done();
}

TEST("Gear spike (F051): Flamethrower's tutor wants a learned Ember and names what is missing")
{
    struct Pokemon *mon = Setup(SPECIES_CHARMANDER, 10);
    u16 need;
    EXPECT_EQ(AscTutor_Check(mon, MOVE_FLAMETHROWER, &need), ASC_TUTOR_OK);   // Ember learned at Lv 4
    EXPECT_EQ(need, MOVE_EMBER);
    mon = Setup(SPECIES_CHARMANDER, 2);
    EXPECT_EQ(AscTutor_Check(mon, MOVE_FLAMETHROWER, &need), ASC_TUTOR_MISSING);
    EXPECT_EQ(need, MOVE_EMBER);
    // A direct grant past Ember (F050) skips it: the tutor does not count a skipped Ember.
    EXPECT_EQ(Ascension_TeachMove(mon, MOVE_FIRE_FANG, TALENT_SLOT_ASK), TALENT_TEACH_JUMPED);
    EXPECT_EQ(Ascension_MoveLearnState(mon, MOVE_EMBER), ASC_LEARN_SKIPPED);
    EXPECT_EQ(AscTutor_Check(mon, MOVE_FLAMETHROWER, &need), ASC_TUTOR_SKIPPED);
    // Levelling past Ember's level does not make it learned.
    {
        u32 exp = gExperienceTables[gSpeciesInfo[SPECIES_CHARMANDER].growthRate][12];
        SetMonData(mon, MON_DATA_EXP, &exp);
        CalculateMonStats(mon);
    }
    EXPECT_EQ(AscTutor_Check(mon, MOVE_FLAMETHROWER, &need), ASC_TUTOR_SKIPPED);
    // A learned Ember before a jump still counts.
    mon = Setup(SPECIES_CHARMANDER, 10);
    EXPECT_EQ(Ascension_TeachMove(mon, MOVE_FIRE_FANG, TALENT_SLOT_ASK), TALENT_TEACH_JUMPED);
    EXPECT_EQ(AscTutor_Check(mon, MOVE_FLAMETHROWER, &need), ASC_TUTOR_OK);
    // Not compatible at all.
    mon = Setup(SPECIES_MAGIKARP, 20);
    EXPECT_EQ(AscTutor_Check(mon, MOVE_FLAMETHROWER, &need), ASC_TUTOR_CANT_LEARN);
    Done();
}

TEST("Gear spike (F051): with the spike off, gear lends nothing and tutors need nothing")
{
    struct Pokemon *mon = Setup(SPECIES_CHARMANDER, 2);
    u16 need;
    gAscensionGearSpikeTestOverride = FALSE;
    Equip(mon, ITEM_TM_FLAMETHROWER);
    EXPECT(!ListHas(mon, MOVE_FLAMETHROWER));
    EXPECT_EQ(AscTutor_Check(mon, MOVE_FLAMETHROWER, &need), ASC_TUTOR_OK);
    EXPECT_EQ(Ascension_TrackedMoveIndex(SPECIES_CHARMANDER, MOVE_EMBER), -1);
    Done();
}

TEST("Gear spike (F051): progress belongs to the Pokémon, not the gear: moving the gear starts the next one at zero")
{
    struct Pokemon *a = Setup(SPECIES_CHARMANDER, 10), *b = &gParties[B_TRAINER_PLAYER][1];
    CreateMon(b, SPECIES_CHARMANDER, 10, 0, OTID_STRUCT_PRESET(0));
    gPartiesCount[B_TRAINER_PLAYER] = 2;
    Equip(a, ITEM_TM_FLAMETHROWER);
    Use(MOVE_FLAMETHROWER, 4);
    Equip(a, ITEM_NONE);
    Equip(b, ITEM_TM_FLAMETHROWER);
    Ascension_CountMoveUse(1, MOVE_FLAMETHROWER);
    EXPECT_EQ(AscGear_TrainingUses(a), 4);
    EXPECT_EQ(AscGear_TrainingUses(b), 1);
    EXPECT(!ListHas(a, MOVE_FLAMETHROWER));
    EXPECT(ListHas(b, MOVE_FLAMETHROWER));
    Done();
}
