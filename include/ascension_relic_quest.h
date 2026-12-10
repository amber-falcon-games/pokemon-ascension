#ifndef GUARD_ASCENSION_RELIC_QUEST_H
#define GUARD_ASCENSION_RELIC_QUEST_H

// Pokémon Ascension F035b–g (D076, D077): Echoes of the Forgotten. Scoped battle rules for the
// Iron Valiant encounters, the relic count, and the Jirachi gift. Nothing here changes a battle
// unless one of the quest's battle flags is set (or the Battle Lab runs the matching scenario).

#include "constants/moves.h"

// Shrine encounters (FLAG_ASC_SHRINE_BATTLE): short and unwinnable.
#define ASC_SHRINE_IV_LEVEL          70
#define ASC_SHRINE_MAX_PLAYER_ACTIONS 3    // the battle ends before the player's fourth action
#define ASC_SHRINE_HIT_PERCENT       100   // each Iron Valiant hit takes this share of the target's max HP (owner playtest a049: one hit, as a Lv 70 should)

// The true boss (FLAG_ASC_IV_BOSS_BATTLE): winnable, with F040 HP layers and boss-tier AI.
#define ASC_BOSS_IV_LEVEL   30
#define ASC_BOSS_IV_LAYERS  3

#define ASC_JIRACHI_LEVEL   25

// Fast path for the battle hooks (they run inside the AI's damage estimates): non-zero only while a
// quest battle is set up (1 shrine, 2 boss); the flags stay the source of truth.
extern u8 gAscensionRQMode;

bool32 Ascension_RQ_ShrineBattle(void);
bool32 Ascension_RQ_IronValiantBattle(void);
bool32 Ascension_RQ_BossBattle(void);
// Battle hooks (no effect outside the quest's battles).
s32 Ascension_RQ_ModifyDamageSlow(u32 battlerAtk, u32 battlerDef, s32 dmg);
static inline s32 Ascension_RQ_ModifyDamage(u32 battlerAtk, u32 battlerDef, s32 dmg)
{
    return gAscensionRQMode ? Ascension_RQ_ModifyDamageSlow(battlerAtk, battlerDef, dmg) : dmg;
}
void Ascension_RQ_ClampHpSlow(u32 battler);
static inline void Ascension_RQ_ClampHp(u32 battler)
{
    if (gAscensionRQMode)
        Ascension_RQ_ClampHpSlow(battler);
}
bool32 Ascension_RQ_ShrineBattleOverSlow(void);
static inline bool32 Ascension_RQ_ShrineBattleOver(void)
{
    return gAscensionRQMode ? Ascension_RQ_ShrineBattleOverSlow() : FALSE;
}
void Ascension_RQ_ActionBoundarySlow(u32 battler, u32 actionNumber, u32 action);
static inline void Ascension_RQ_ActionBoundary(u32 battler, u32 actionNumber, u32 action)
{
    if (gAscensionRQMode)
        Ascension_RQ_ActionBoundarySlow(battler, actionNumber, action);
}
bool32 Ascension_RQ_OpponentMoves(struct Pokemon *mon, enum Move *moves, u8 *pp, u32 *count);
u64 Ascension_RQ_WildAiFlags(void);
u32 Ascension_RQ_ScriptedHpLayers(void);
// Battle Lab (LAB-018/LAB-019): run a scenario with the shrine or boss rules.
void Ascension_RQ_SetLabMode(u32 mode);   // 0 off, 1 shrine, 2 boss

// Specials (data/scripts/ascension_relic_quest.inc).
void Ascension_RQ_PrepareShrineBattle(void);
void Ascension_RQ_PrepareBossBattle(void);
void Ascension_RQ_StartBattle(void);
void Ascension_RQ_EndShrineBattle(void);
void Ascension_RQ_KeepObjectsBlack(void);
void Ascension_RQ_EndBossBattle(void);
void Ascension_RQ_CountRelics(void);
void Ascension_RQ_JirachiPreflight(void);
void Ascension_RQ_BoxChosenPartyMon(void);
void Ascension_RQ_DebugFillStorage(void);   // dev checkpoint RQ9

void Ascension_RQ_FaceEachOther(void);
void Ascension_RQ_PortalOpen(void);    // src/ascension_rift.c
void Ascension_RQ_PortalClose(void);
void Ascension_RQ_WhitenObject(void);

#endif // GUARD_ASCENSION_RELIC_QUEST_H
