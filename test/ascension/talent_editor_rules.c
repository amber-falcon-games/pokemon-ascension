#include "global.h"
#include "test/test.h"
#include "ascension_moves.h"
#include "ascension_progression.h"
#include "battle_lab.h"
#include "pokemon.h"
#include "string_util.h"
#include "constants/moves.h"
#include "constants/species.h"

// Pokémon Ascension F048 (D097): node rules written by the talent tree editor, on the Charmander and
// Pikachu families as mapped for the editor's acceptance check. Rules: moves that must have been
// unlocked first (an upgrade still counts), role points in place of the tier and pips, and fork
// continuations (an option's own next move). Branch slots are found by move, not by number, so
// the tests follow the mapping rather than its slot order.

#define GATE(a, d, t) ((a) | ((d) << 8) | ((t) << 16))
#define ALL_PIPS 0xFFFFFF
#define OPEN GATE(255, 255, 255)

static bool32 ListHas(struct Pokemon *mon, u16 move)
{
    u16 list[MAX_BATTLE_MOVES];
    u32 i, count = Ascension_BuildTalentList(mon, list, NULL);
    for (i = 0; i < count; i++)
        if (list[i] == move)
            return TRUE;
    return FALSE;
}

static struct Pokemon *Make(struct Pokemon *mon, u32 species, u32 level, u32 affinity)
{
    u32 mastery = ALL_PIPS;
    CreateMon(mon, species, level, 0, OTID_STRUCT_PRESET(0));
    SetMonData(mon, MON_DATA_ASC_AFFINITY, &affinity);
    SetMonData(mon, MON_DATA_ASC_MASTERY, &mastery);
    return mon;
}

// The branch slot holding a move (at any level and choice), and the choice that gives it.
static s32 FindBranch(u32 species, u16 move, u32 *choice)
{
    u32 b, level, c;
    for (b = 0; b < Ascension_TalentBranchCount(species); b++)
        for (level = 1; level <= 100; level++)
            for (c = 0; c < 4; c++)
                if (Ascension_TalentBranchMove(species, b, level, c) == move)
                {
                    if (choice != NULL)
                        *choice = c;
                    return b;
                }
    return -1;
}

static void Choose(struct Pokemon *mon, u16 move)
{
    u32 choice = 0, species = GetMonData(mon, MON_DATA_SPECIES);
    s32 branch = FindBranch(species, move, &choice);
    EXPECT_GE(branch, 0);
    Ascension_SetTalentChoice(mon, branch, choice);
    Ascension_RefreshMoveCache(mon);
}

static void Evolve(struct Pokemon *mon, u32 to)
{
    u32 from = GetMonData(mon, MON_DATA_SPECIES);
    SetMonData(mon, MON_DATA_SPECIES, &to);
    Ascension_OnEvolve(mon, from);
    CalculateMonStats(mon);
}

static void Begin(void)
{
    gAscensionMoveListTestOverride = TRUE;
    gAscensionTalentGatesTestOverride = TRUE;
}

static void End(void)
{
    gAscensionTalentGatesTestOverride = FALSE;
    gAscensionMoveListTestOverride = FALSE;
}

// Acceptance 1: Defense Curl -> Protect or Endure, defined once and applied to both families;
// Protect at Lv 17 needs 40 Defense points (in place of the tier and pips) and Defense Curl.
TEST("Talent editor rules (F048): Protect needs Lv 17 and 40 Defense points after Defense Curl")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    u32 species, choice;
    s32 branch;
    PARAMETRIZE { species = SPECIES_CHARMANDER; }
    PARAMETRIZE { species = SPECIES_PIKACHU; }
    Begin();
    branch = FindBranch(species, MOVE_PROTECT, &choice);
    EXPECT_GE(branch, 0);
    EXPECT_EQ(FindBranch(species, MOVE_ENDURE, NULL), branch);      // a fork of the same branch
    EXPECT_EQ(FindBranch(species, MOVE_DEFENSE_CURL, NULL), branch);
    EXPECT_EQ(Ascension_NodeNeedAffinity(species, branch, 1), 40);
    EXPECT_EQ(Ascension_NodeNeedPips(species, branch, 1), 0);
    Make(&mon, species, 17, GATE(255, 40, 255));
    Choose(&mon, MOVE_PROTECT);
    EXPECT(ListHas(&mon, MOVE_PROTECT));
    EXPECT(!ListHas(&mon, MOVE_DEFENSE_CURL));   // the upgrade replaces it
    Make(&mon, species, 17, GATE(255, 39, 255));
    Choose(&mon, MOVE_PROTECT);
    EXPECT(!ListHas(&mon, MOVE_PROTECT));
    EXPECT(ListHas(&mon, MOVE_DEFENSE_CURL));
    Make(&mon, species, 16, GATE(255, 40, 255));
    Choose(&mon, MOVE_PROTECT);
    EXPECT(!ListHas(&mon, MOVE_PROTECT));
    End();
}

// Acceptance 2: Electro Ball -> Discharge, Thunderbolt or Volt Switch. Thunder Punch needs Discharge,
// Volt Tackle needs Volt Switch.
TEST("Talent editor rules (F048): Thunder Punch needs Discharge and Volt Tackle needs Volt Switch")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    u16 pick;
    PARAMETRIZE { pick = MOVE_DISCHARGE; }
    PARAMETRIZE { pick = MOVE_THUNDERBOLT; }
    PARAMETRIZE { pick = MOVE_VOLT_SWITCH; }
    Begin();
    Make(&mon, SPECIES_PIKACHU, 43, OPEN);
    Choose(&mon, pick);
    EXPECT(ListHas(&mon, pick));
    EXPECT(!ListHas(&mon, MOVE_ELECTRO_BALL));
    EXPECT_EQ(ListHas(&mon, MOVE_THUNDER_PUNCH), pick == MOVE_DISCHARGE);
    EXPECT_EQ(ListHas(&mon, MOVE_VOLT_TACKLE), pick == MOVE_VOLT_SWITCH);
    End();
}

// Acceptance 2: Alolan Raichu's Discharge grows into Rising Voltage (its own continuation of that
// option) and Electric Terrain, which needs Discharge, stays open.
TEST("Talent editor rules (F048): Alolan Raichu keeps Electric Terrain after Discharge becomes Rising Voltage")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    u16 pick;
    PARAMETRIZE { pick = MOVE_DISCHARGE; }
    PARAMETRIZE { pick = MOVE_THUNDERBOLT; }
    Begin();
    Make(&mon, SPECIES_RAICHU_ALOLA, 50, OPEN);
    Choose(&mon, pick);
    if (pick == MOVE_DISCHARGE)
    {
        EXPECT(ListHas(&mon, MOVE_RISING_VOLTAGE));
        EXPECT(!ListHas(&mon, MOVE_DISCHARGE));
        EXPECT(ListHas(&mon, MOVE_ELECTRIC_TERRAIN));
        EXPECT(ListHas(&mon, MOVE_THUNDER_PUNCH));
    }
    else
    {
        EXPECT(ListHas(&mon, MOVE_THUNDER));   // Thunderbolt's own continuation
        EXPECT(!ListHas(&mon, MOVE_RISING_VOLTAGE));
        EXPECT(!ListHas(&mon, MOVE_ELECTRIC_TERRAIN));
        EXPECT(ListHas(&mon, MOVE_THUNDER_WAVE));
    }
    End();
}

// Acceptance 3: Charizard's Slash upgrades to Air Slash and Dragon Claw (needs Slash) still opens;
// Mega Charizard X extends Dragon Claw to Outrage, Charizard does not.
TEST("Talent editor rules (F048): Dragon Claw after Slash becomes Air Slash; Mega Charizard X reaches Outrage")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    Begin();
    Make(&mon, SPECIES_CHARIZARD, 40, OPEN);
    EXPECT(ListHas(&mon, MOVE_AIR_SLASH));
    EXPECT(!ListHas(&mon, MOVE_SLASH));
    EXPECT(ListHas(&mon, MOVE_DRAGON_CLAW));
    Make(&mon, SPECIES_CHARIZARD, 60, OPEN);
    EXPECT(!ListHas(&mon, MOVE_OUTRAGE));
    EXPECT(ListHas(&mon, MOVE_DRAGON_CLAW));
    Make(&mon, SPECIES_CHARIZARD_MEGA_X, 50, OPEN);
    EXPECT(ListHas(&mon, MOVE_OUTRAGE));
    EXPECT(!ListHas(&mon, MOVE_DRAGON_CLAW));
    End();
}

// Charmander learns Slash at Lv 20, Charmeleon at Lv 24: a Lv 22 Charmander that evolves keeps it.
TEST("Talent editor rules (F048): an early move is kept on evolving into a Pokemon with a later gate")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    s32 branch;
    Begin();
    Make(&mon, SPECIES_CHARMANDER, 22, OPEN);
    branch = FindBranch(SPECIES_CHARMANDER, MOVE_SLASH, NULL);
    EXPECT_EQ(Ascension_TalentBranchMove(SPECIES_CHARMELEON, FindBranch(SPECIES_CHARMELEON, MOVE_SLASH, NULL), 22, 0), MOVE_SCRATCH);
    EXPECT(ListHas(&mon, MOVE_SLASH));
    Evolve(&mon, SPECIES_CHARMELEON);
    EXPECT(ListHas(&mon, MOVE_SLASH));
    EXPECT(!ListHas(&mon, MOVE_SCRATCH));
    EXPECT_GE(branch, 0);
    End();
}

// The editor's playtest slot (lab_scenario.py "talent"): choices, affinity and mastery packed into
// the four move fields; the battle list then comes from the tree (Pikachu Lv 45, Discharge picked,
// 100 Assault and 40 Defense points: Discharge, Thunder Punch and Protect are open).
TEST("Talent editor rules (F048): a Lab talent-setup slot builds the playtest Pokemon from its tree")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    struct LabSlot slot = {0};
    u32 choice = 0, affinity = GATE(100, 40, 0), mastery = ALL_PIPS, choices;
    s32 eb = FindBranch(SPECIES_PIKACHU, MOVE_DISCHARGE, &choice), dc = FindBranch(SPECIES_PIKACHU, MOVE_PROTECT, NULL);
    u32 protectChoice = 0;
    FindBranch(SPECIES_PIKACHU, MOVE_PROTECT, &protectChoice);
    choices = (choice << (2 * eb)) | (protectChoice << (2 * dc));
    gAscensionMoveListTestOverride = TRUE;
    slot.species = SPECIES_PIKACHU;
    slot.level = 45;
    slot.flags = LAB_SLOT_ACTIVE | LAB_SLOT_TALENT_SETUP;
    slot.moves[0] = choices;
    slot.moves[1] = affinity & 0xFFFF;
    slot.moves[2] = (affinity >> 16) | ((mastery & 0xFF) << 8);
    slot.moves[3] = mastery >> 8;
    slot.ivs = 31;
    slot.hpPercent = 100;
    BattleLab_BuildMonFromSlot(&mon, &slot);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_TALENT_CHOICES), choices);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_ASC_AFFINITY), affinity);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_ASC_MASTERY), mastery);
    gAscensionTalentGatesTestOverride = TRUE;
    EXPECT(ListHas(&mon, MOVE_DISCHARGE));
    EXPECT(ListHas(&mon, MOVE_THUNDER_PUNCH));
    EXPECT(ListHas(&mon, MOVE_PROTECT));
    End();
}

// The talent page: after the fork, a continuation that keeps the taken move is not a growth.
TEST("Talent editor rules (F048): the talent page reads a fork continuation as the option taken")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    struct Pokemon mon;
    u8 text[160];
    Begin();
    Make(&mon, SPECIES_PIKACHU, 40, OPEN);
    Choose(&mon, MOVE_DISCHARGE);
    EXPECT(Ascension_DescribeTalentMove(&mon, MOVE_DISCHARGE, text));
    EXPECT_EQ(StringCompare(text, COMPOUND_STRING("Talent branch 1.\nFully grown.")), 0);
    Choose(&mon, MOVE_THUNDERBOLT);
    EXPECT(Ascension_DescribeTalentMove(&mon, MOVE_THUNDERBOLT, text));
    EXPECT_EQ(StringCompare(text, COMPOUND_STRING("Talent branch 1.\nNext: ??? at Lv. 44.")), 0);
    End();
}
