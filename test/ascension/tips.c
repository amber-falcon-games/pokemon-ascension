#include "global.h"
#include "test/battle.h"
#include "ascension_tips.h"
#include "battle_lab.h"
#include "event_data.h"
#include "text.h"
#include "constants/flags.h"

// Pokémon Ascension F033a (D049): every line of every tip fits the battle message box.
TEST("Tips (F033a): every tip line fits the battle message window")
{
    u32 tip;
    u8 line[128];
    for (tip = 0; tip < ASC_TIP_COUNT; tip++)
    {
        const u8 *s = gAscTipTexts[tip];
        while (*s != EOS)
        {
            u32 n = 0;
            while (*s != EOS && *s != CHAR_NEWLINE && *s != CHAR_PROMPT_CLEAR && n < sizeof(line) - 1)
                line[n++] = *s++;
            line[n] = EOS;
            EXPECT_LE(GetStringWidth(FONT_NORMAL, line, 0), 208);
            if (*s != EOS)
                s++;
        }
    }
}

static void ResetTips(void)
{
    FlagClear(FLAG_ASCENSION_TIPS_OFF);
    FlagClear(FLAG_ASCENSION_TIP_ENERGY);
    FlagClear(FLAG_ASCENSION_TIP_COUNTER);
    FlagClear(FLAG_ASCENSION_TIP_TALENTS);
    FlagClear(FLAG_ASCENSION_TIP_TRAP);
    FlagClear(FLAG_ASCENSION_TIP_WET);
}

// The first energy battle opens with the energy tip, once. (The runner plays a battle twice and the
// shown flags carry over, so the second run shows the next tip: once each, as intended. The flags
// are checked rather than the text.)
WILD_BATTLE_TEST("Tips (F033a): the first energy battle opens with the energy tip")
{
    GIVEN {
        ResetTips();
        gAscensionCombatTestOverride = TRUE;
        gAscensionTipsTestOverride = TRUE;
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_CELEBRATE); }
    } THEN {
        EXPECT(FlagGet(FLAG_ASCENSION_TIP_ENERGY));
        EXPECT(!FlagGet(FLAG_ASCENSION_TIP_COUNTER));   // a wild battle: no COUNTER tip
        ResetTips();
    }
}

// With Tips OFF in OPTION, nothing shows.
WILD_BATTLE_TEST("Tips (F033a): no tips when Tips are OFF")
{
    GIVEN {
        ResetTips();
        Ascension_SetTipsOn(FALSE);
        gAscensionCombatTestOverride = TRUE;
        gAscensionTipsTestOverride = TRUE;
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        NOT MESSAGE("TIP: Every move costs energy (EN).\nThe timeline shows who acts next.\pFIGHT sorts moves into ATTACK,\nGUARD, COUNTER, TRAP and SUPPORT.\pPress L on a move for its details.\nTips can be turned off in OPTION.\p");
    } THEN {
        EXPECT(!FlagGet(FLAG_ASCENSION_TIP_ENERGY));
        ResetTips();
    }
}

// F033b (D049): a boss's ace makes a comeback once: +1 to its better attacking stat (and full
// energy). Outside a boss battle nothing happens.
SINGLE_BATTLE_TEST("Bosses (F033b): the ace's comeback raises its better attacking stat, only in boss battles")
{
    GIVEN {
        gAscensionCombatTestOverride = TRUE;
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_MACHOP);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_CELEBRATE); }
    } THEN {
        BattleLab_BossComeback(1);   // not a boss battle
        EXPECT_EQ(gBattleMons[1].statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        BattleLab_SetBossBattle(TRUE);
        BattleLab_BossComeback(1);
        EXPECT_EQ(gBattleMons[1].statStages[STAT_ATK], DEFAULT_STAT_STAGE + 1);   // Machop: Attack over Sp. Atk
        EXPECT_EQ(gBattleMons[1].statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
        BattleLab_SetBossBattle(FALSE);
    }
}
