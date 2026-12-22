// Pokémon Ascension F033a (D049): short in-story tips, shown once each where a mechanic first
// matters (owner: "short in-story tips, once each, with a Tips option"). Each line fits the battle
// message box (test/ascension/tips.c measures them).
#include "global.h"
#include "ascension_tips.h"
#include "ascension_moves.h"
#include "ascension_progression.h"
#include "battle.h"
#include "battle_lab.h"
#include "event_data.h"
#include "pokemon.h"
#include "constants/battle.h"
#include "constants/flags.h"

const u8 *const gAscTipTexts[ASC_TIP_COUNT] =
{
    [ASC_TIP_ENERGY]  = COMPOUND_STRING("TIP: Every move costs energy (EN).\nThe timeline shows who acts next.\p"
                                        "FIGHT sorts moves into ATTACK,\nGUARD, COUNTER, TRAP and SUPPORT.\p"
                                        "Press L on a move for its details.\nTips can be turned off in OPTION.\p"),
    [ASC_TIP_COUNTER] = COMPOUND_STRING("TIP: GUARD softens the next hit.\nCOUNTER waits, then strikes back.\p"
                                        "Switch in with GUARD IN or\nCOUNTER IN to arrive ready.\p"),
    [ASC_TIP_TALENTS] = COMPOUND_STRING("TIP: How a Pokémon battles shapes\nhow it grows.\p"
                                        "See its move lines in TALENTS,\nnext to SUMMARY in the party menu.\p"),
    [ASC_TIP_TRAP]    = COMPOUND_STRING("TIP: TRAP lays a move that springs\nwhen the foe acts.\p"
                                        "SUPPORT moves help your side\nor hinder the foe.\p"),
    [ASC_TIP_WET]     = COMPOUND_STRING("TIP: Water moves make a Pokémon\nWet: Electric hits it harder.\p"
                                        "Fire and sunshine dry it off.\p"),
};

static const u16 sTipFlags[ASC_TIP_COUNT] =
{
    [ASC_TIP_ENERGY]  = FLAG_ASCENSION_TIP_ENERGY,
    [ASC_TIP_COUNTER] = FLAG_ASCENSION_TIP_COUNTER,
    [ASC_TIP_TALENTS] = FLAG_ASCENSION_TIP_TALENTS,
    [ASC_TIP_TRAP]    = FLAG_ASCENSION_TIP_TRAP,
    [ASC_TIP_WET]     = FLAG_ASCENSION_TIP_WET,
};

#if TESTING
EWRAM_DATA bool8 gAscensionTipsTestOverride = FALSE;   // tips stay out of other battle tests
#endif
static EWRAM_DATA u8 sAscTipShown = 0;   // the last tip accepted, plus 1 (0: none)

bool32 Ascension_TipsOn(void)
{
    return !FlagGet(FLAG_ASCENSION_TIPS_OFF);
}

void Ascension_SetTipsOn(bool32 on)
{
    if (on)
        FlagClear(FLAG_ASCENSION_TIPS_OFF);
    else
        FlagSet(FLAG_ASCENSION_TIPS_OFF);
}

// TRUE when the tip would show now (not shown yet, tips on, a campaign energy battle). It doesn't
// mark it shown: Ascension_MarkTipShown does, once the tip is really on its way (PR #40 review).
bool32 Ascension_TipWouldShow(enum AscTip tip)
{
#if TESTING
    if (!gAscensionTipsTestOverride)
        return FALSE;
#endif
    return tip < ASC_TIP_COUNT && ASCENSION_COMBAT && Ascension_TipsOn() && !FlagGet(sTipFlags[tip])
        && !BattleLab_IsLabBattle() && !(gBattleTypeFlags & BATTLE_TYPE_LINK);
}

void Ascension_MarkTipShown(enum AscTip tip)
{
    if (tip >= ASC_TIP_COUNT)
        return;
    FlagSet(sTipFlags[tip]);
    sAscTipShown = tip + 1;
}

bool32 Ascension_TryTip(enum AscTip tip)
{
    if (!Ascension_TipWouldShow(tip))
        return FALSE;
    Ascension_MarkTipShown(tip);
    return TRUE;
}

const u8 *Ascension_TipText(void)
{
    return (sAscTipShown > 0 && sAscTipShown <= ASC_TIP_COUNT) ? gAscTipTexts[sAscTipShown - 1] : gAscTipTexts[ASC_TIP_ENERGY];
}

static bool32 PlayerHasTrapOrSupport(void)
{
    u32 battler, i;
    for (battler = 0; battler < gBattlersCount; battler++)
    {
        if (GetBattlerSide(battler) != B_SIDE_PLAYER)
            continue;
        for (i = 0; i < MAX_BATTLE_MOVES; i++)
        {
            u32 move = gBattleMons[battler].moves[i];
            if (move != MOVE_NONE && !BattleLab_MoveFitsAction(move, ASC_ACTION_ATTACK)
             && !BattleLab_MoveFitsAction(move, ASC_ACTION_GUARD) && !BattleLab_MoveFitsAction(move, ASC_ACTION_COUNTER))
                return TRUE;
        }
    }
    return FALSE;
}

// One tip per battle start, the first that applies and hasn't been shown: energy (any energy
// battle), then COUNTER (a trainer battle), then TRAP / SUPPORT (a Tactics move to hand).
enum AscTip Ascension_BattleStartTip(void)
{
    if (!BattleLab_StaminaMode())
        return ASC_TIP_COUNT;
    if (Ascension_TryTip(ASC_TIP_ENERGY))
        return ASC_TIP_ENERGY;
    if ((gBattleTypeFlags & BATTLE_TYPE_TRAINER) && Ascension_TryTip(ASC_TIP_COUNTER))
        return ASC_TIP_COUNTER;
    if (PlayerHasTrapOrSupport() && Ascension_TryTip(ASC_TIP_TRAP))
        return ASC_TIP_TRAP;
    return ASC_TIP_COUNT;
}
