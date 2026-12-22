#ifndef GUARD_ASCENSION_PROGRESSION_H
#define GUARD_ASCENSION_PROGRESSION_H

// Pokémon Ascension F027 (D039): role progression. With the move library on (ASCENSION_MOVE_LIST),
// a Pokémon's six EV bytes hold its role affinity (Assault, Defence, Tactics: 8 bits each) and
// move-mastery pips (8 moves x 3 bits). EVs are derived from the affinity for the stat formula.

enum AscRole
{
    ASC_ROLE_ASSAULT,   // ATTACK actions
    ASC_ROLE_DEFENCE,   // GUARD, COUNTER, GUARD IN / COUNTER IN
    ASC_ROLE_TACTICS,   // TRAP, SUPPORT
    ASC_ROLE_COUNT
};

#define ASC_AFFINITY_ROLE_MAX   255
#define ASC_AFFINITY_TOTAL_MAX  510

// Packed affinity: Assault | Defence << 8 | Tactics << 16.
static inline u32 Ascension_AffinityOf(u32 packed, u32 role) { return (packed >> (8 * role)) & 0xFF; }
u32 Ascension_AffinityTotal(u32 packed);
u32 Ascension_AffinityAdd(u32 packed, u32 role, u32 amount);   // respects the role and total caps
u8 *Ascension_EvolvedFormName(u8 *dest, u32 species);    // "Mega Swampert" for a Mega form
u8 *Ascension_EvolvedFormNameToFit(u8 *dest, u32 species, u32 fontId, u32 widthPx);   // or "M.Swampert"
// The name a Pokémon goes by on screen: its nickname, or for an un-nicknamed Mega its form name
// in full ("Mega Charizard X"). dest holds ASC_DISPLAY_NAME_SIZE.
#define ASC_DISPLAY_NAME_SIZE 24
bool32 Ascension_IsUnnamedMega(struct Pokemon *mon);
u8 *Ascension_MonDisplayName(u8 *dest, struct Pokemon *mon);
// As above, but where the full Mega name and suffix (may be NULL) are wider than widthPx even in
// fontId's narrowest variant, the short form "M.Charizard X". Returns the end, before the suffix.
u8 *Ascension_MonDisplayNameToFit(u8 *dest, struct Pokemon *mon, const u8 *suffix, u32 fontId, u32 widthPx);
u32 Ascension_LeadingRole(u32 packed);                         // ASC_ROLE_COUNT when all are 0
u32 Ascension_DerivedEv(u32 species, u32 packed, u32 stat);    // EV for the stat formula

void Ascension_GainAffinity(struct Pokemon *mon, u32 role, u32 amount);

// F027 spec item 8: an opponent's affinity from its level (6 a level, up to 510), split by its
// base stats: Assault leans on its best attacking stat and Speed, Defence on HP and defences.
u32 Ascension_OpponentAffinity(u32 species, u32 level);
// F027 spec item 9: old EVs (6 raw bytes, HP Atk Def Spe SpA SpD) as affinity, once, for old saves.
u32 Ascension_AffinityFromOldEvs(const u8 *evs);

// F027 spec item 9 (D038): once per save, with the move library on, every Pokémon's old EVs become
// role affinity and the contest fields the talent data now uses are cleared. New games start migrated.
void Ascension_MigrateBoxMon(struct BoxPokemon *boxMon);
void Ascension_MigrateSaveIfNeeded(void);
void Ascension_MigrateTalentTrees(void);       // F058: on load, remap Pokémon of changed talent trees, stamp the save
void Ascension_StampTalentTreeVersion(void);   // F058: a new game is made with today's trees
void Ascension_FillSaveCheck(void);            // F059: a summary of the loaded save for the release save check
void Ascension_MarkSaveMigrated(void);

// Talent gates (F027 spec items 3-4; proposals, tuned at the 0.6.0 playtest).
#define ASC_USES_PER_PIP   5    // uses of a branch's moves for one mastery pip
#define ASC_MAX_PIPS       7    // 3 bits per branch
// F049: a branch's byte in the Pokémon's talent block (struct BoxPokemon ascTalent).
#define ASC_TALENT_CHOICE(t)            ((t) & 3)
#define ASC_TALENT_JUMP(t)              (((t) >> 2) & 7)   // node index + 1; 0: no TM jump
#define ASC_TALENT_PIPS(t)              (((t) >> 5) & 7)
#define ASC_TALENT_WITH_CHOICE(t, c)    (((t) & ~3) | ((c) & 3))
#define ASC_TALENT_WITH_JUMP(t, j)      (((t) & ~(7 << 2)) | (((j) & 7) << 2))
#define ASC_TALENT_WITH_PIPS(t, p)      (((t) & ~(7 << 5)) | (((p) & 7) << 5))
u32 Ascension_AffinityForLevel(u32 nodeLevel);   // the role affinity a node at this level needs
u32 Ascension_PipsForNode(u32 nodeIndex);        // the branch pips an upgrade needs (node 0: none)
extern const u8 *const gAscRoleNames[ASC_ROLE_COUNT];

// F032c (D046-2): wild levels relative to the party's progression.
#define ASC_WILD_SCALE_MAX 10

// F034b (D050): economy items. Vitamins add role affinity, EV berries take it away, feathers add
// a little; PP Up and PP Max raise maximum energy (+5% a use, up to three).
#define ASC_ITEM_AFFINITY      10
#define ASC_ENERGY_UP_PERCENT  5
#define ASC_ENERGY_UPS_MAX     3
enum { ASC_ITEM_NOT_OURS, ASC_ITEM_NO_EFFECT, ASC_ITEM_USED };
u32 Ascension_UseEconomyItem(struct Pokemon *mon, u32 item);
u32 Ascension_MonMaxEnergy(struct Pokemon *mon);   // max HP, raised 5% per PP Up (as in battle)   // ASC_ITEM_*; on USED, gStringVar4 says what happened
u32 Ascension_ScaledWildLevel(u32 level, u32 partyMedian);
u32 Ascension_RoleAffinity(u32 level, u32 role);   // F032b: a trainer's role identity (role ASC_ROLE_COUNT: balanced)
u32 Ascension_PartyMedianLevel(void);

// F032e (D046-1): the player's difficulty (Options menu), and what it does to trainers.
#include "constants/difficulty.h"
enum DifficultyLevel Ascension_GetDifficulty(void);
void Ascension_SetDifficulty(enum DifficultyLevel difficulty);
s32 Ascension_DifficultyLevelShift(enum DifficultyLevel difficulty, u32 level);
u32 Ascension_DifficultyAffinity(u32 packed, enum DifficultyLevel difficulty);

// F040 (D061, D063, D068, D072): battle tiers. Wild Pokémon are TIER_WILD; trainers by class (gym
// leaders and Team admins: gym; Team leaders, the Elite Four, the Champion and rivals: boss). Tiers
// set the AI; gym and boss tiers also get HP layers by the player's badges.
enum AscBattleTier
{
    ASC_TIER_WILD,
    ASC_TIER_TRAINER,
    ASC_TIER_GYM,
    ASC_TIER_BOSS,
    ASC_TIER_COUNT,
};
enum AscBattleTier Ascension_TrainerTier(u16 trainerId);
enum AscBattleTier Ascension_TrainerClassTier(enum TrainerClassID trainerClass);
u32 Ascension_TierHpLayers(enum AscBattleTier tier, u32 badges, bool32 champion);
u32 Ascension_OpponentHpLayers(u32 side);   // opponent side A (0) or B (1); 1 when not layered
u64 Ascension_TierAiFlags(enum AscBattleTier tier, enum DifficultyLevel difficulty);
u64 Ascension_TrainerTierAiFlags(u16 trainerId);   // campaign trainer battles only, else 0
void Ascension_SetOpponentHpTiers(void);    // battle start: from the opponents' trainers
void Ascension_ClearOpponentHpTiers(void);  // battle end
s32 Ascension_OpponentMaxHp(struct Pokemon *mon, s32 maxHp);   // CalculateMonStats: an opponent's tier

#endif // GUARD_ASCENSION_PROGRESSION_H
