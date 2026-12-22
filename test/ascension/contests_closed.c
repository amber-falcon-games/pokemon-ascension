#include "global.h"
#include "test/test.h"
#include "ascension_moves.h"
#include "ascension_progression.h"
#include "contest.h"
void GiveMonContestRibbon(void);
bool8 GiveMonArtistRibbon(void);
#include "event_data.h"
#include "pokemon.h"
#include "constants/flags.h"

// Pokémon Ascension F056 (D011): contests are cut. The ribbon and condition fields they used hold
// talent-join and energy data, so the contest specials no longer write to them.
TEST("Contests closed (F056): winning a contest gives no ribbon, so talent and energy data stay")
{
    struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][0];
    u32 ribbon = 2, fatigue = 40;
    ZeroPlayerPartyMons();
    CreateMon(mon, SPECIES_MACHOP, 20, 0, OTID_STRUCT_PRESET(0));
    gAscensionMoveListTestOverride = TRUE;
    SetMonData(mon, MON_DATA_COOL_RIBBON, &ribbon);           // part of a talent join (F015)
    SetMonData(mon, MON_DATA_ASC_FATIGUE, &fatigue);          // Smart/Tough/Artist ribbons (F019)
    gContestMonPartyIndex = 0;
    gContestPlayerMonIndex = 0;
    gContestFinalStandings[0] = 0;                            // first place
    gSpecialVar_ContestCategory = CONTEST_CATEGORY_COOL;
    gSpecialVar_ContestRank = CONTEST_RANK_MASTER;
    gContestMonTotalPoints[0] = 900;
    GiveMonContestRibbon();
    EXPECT_EQ(GetMonData(mon, MON_DATA_COOL_RIBBON), 2);
    EXPECT(!GiveMonArtistRibbon());
    EXPECT_EQ(GetMonData(mon, MON_DATA_ASC_FATIGUE), 40);
    gAscensionMoveListTestOverride = FALSE;
    ZeroPlayerPartyMons();
}

TEST("Contests closed (F056): the one-time old-save migration also clears contest data in the Day Care")
{
    struct BoxPokemon *boxMon = &gSaveBlock1Ptr->daycare.mons[0].mon;
    struct Pokemon tmp;
    u32 cool = 90, ribbon = 3, zero = 0;
    CreateMon(&tmp, SPECIES_MACHAMP, 50, 0, OTID_STRUCT_PRESET(0));
    gAscensionMoveListTestOverride = FALSE;                   // an old save: classic contest data
    SetMonData(&tmp, MON_DATA_COOL, &cool);
    SetMonData(&tmp, MON_DATA_SMART_RIBBON, &ribbon);
    *boxMon = tmp.box;
    FlagClear(FLAG_ASCENSION_SAVE_MIGRATED);
    gAscensionMoveListTestOverride = TRUE;
    Ascension_MigrateSaveIfNeeded();
    EXPECT(FlagGet(FLAG_ASCENSION_SAVE_MIGRATED));
    EXPECT_EQ(GetBoxMonData(boxMon, MON_DATA_COOL), 0);
    EXPECT_EQ(GetBoxMonData(boxMon, MON_DATA_ASC_FATIGUE), 0);
    EXPECT_EQ(GetBoxMonData(boxMon, MON_DATA_SPECIES), SPECIES_MACHAMP);
    gAscensionMoveListTestOverride = FALSE;
    ZeroBoxMonData(boxMon);
    SetMonData(&tmp, MON_DATA_COOL, &zero);
}

// F071 (D121; Codex review on PR #132): party stats saved with affinity-derived EVs are recalculated
// on load, even on a save that was already migrated.
TEST("Roles removed (F071): loading a migrated save recalculates party stats without EVs")
{
    struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][0], ref;
    u32 inflated, expected;
    gAscensionMoveListTestOverride = TRUE;
    CreateMon(&ref, SPECIES_MACHAMP, 50, 0, OTID_STRUCT_PRESET(0));
    CalculateMonStats(&ref);
    expected = GetMonData(&ref, MON_DATA_ATK);
    *mon = ref;
    inflated = expected + 20;                    // as a pre-F071 save stored it
    SetMonData(mon, MON_DATA_ATK, &inflated);
    FlagSet(FLAG_ASCENSION_SAVE_MIGRATED);
    Ascension_MigrateSaveIfNeeded();
    EXPECT_EQ(GetMonData(mon, MON_DATA_ATK), expected);
    gAscensionMoveListTestOverride = FALSE;
    ZeroPlayerPartyMons();
}
