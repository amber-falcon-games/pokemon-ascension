#ifndef GUARD_ASCENSION_TIPS_H
#define GUARD_ASCENSION_TIPS_H

// Pokémon Ascension F033a (D049): short in-story tips, shown once each where a mechanic first
// matters, unless Tips are OFF in OPTION.
enum AscTip
{
    ASC_TIP_ENERGY,     // first energy battle: energy, the timeline, the command menu
    ASC_TIP_COUNTER,    // first trainer battle: GUARD, COUNTER, GUARD IN / COUNTER IN
    ASC_TIP_TALENTS,    // first talent growth: the TALENTS screen
    ASC_TIP_TRAP,       // first battle with a TRAP or SUPPORT move: what they do
    ASC_TIP_WET,        // first Wet Pokémon: the element
    ASC_TIP_COUNT,
};

extern const u8 *const gAscTipTexts[ASC_TIP_COUNT];
#if TESTING
extern bool8 gAscensionTipsTestOverride;
#endif
bool32 Ascension_TipsOn(void);
void Ascension_SetTipsOn(bool32 on);
bool32 Ascension_TipWouldShow(enum AscTip tip);   // TRUE when the tip would show now (doesn't mark it)
void Ascension_MarkTipShown(enum AscTip tip);
bool32 Ascension_TryTip(enum AscTip tip);   // TRUE (and marks it shown) when the tip should show now
const u8 *Ascension_TipText(void);          // the tip TryTip last accepted
enum AscTip Ascension_BattleStartTip(void); // which tip (if any) a battle opens with; ASC_TIP_COUNT if none

#endif // GUARD_ASCENSION_TIPS_H
