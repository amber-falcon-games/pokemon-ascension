#ifndef GUARD_ASCENSION_PROGRESSION_H
#define GUARD_ASCENSION_PROGRESSION_H

// Pokémon Ascension progression. F071 (D121): roles (Assault, Defense, Tactics) and role affinity
// are gone. With the move library on (ASCENSION_MOVE_LIST) a Pokémon has no EVs; the EV bytes that
// held affinity are kept clear.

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

// F027 spec item 9 (D038): once per save, with the move library on, every Pokémon's old EVs are
// cleared (F071) and the contest fields the talent data now uses are cleared. New games start migrated.
void Ascension_MigrateBoxMon(struct BoxPokemon *boxMon);
void Ascension_MigrateSaveIfNeeded(void);
void Ascension_MigrateTalentTrees(void);       // F058: on load, remap Pokémon of changed talent trees, stamp the save
void Ascension_StampTalentTreeVersion(void);   // F058: a new game is made with today's trees
void Ascension_FillSaveCheck(void);            // F059: a summary of the loaded save for the release save check
void Ascension_MarkSaveMigrated(void);

// F049: a branch's byte in the Pokémon's talent block (struct BoxPokemon ascTalent). Bits 5-7 held
// mastery pips until F071 (D121): unused now, kept as the storage layout (save migration reads them).
#define ASC_TALENT_CHOICE(t)            ((t) & 3)
#define ASC_TALENT_JUMP(t)              (((t) >> 2) & 7)   // node index + 1; 0: no TM jump
#define ASC_TALENT_PIPS(t)              (((t) >> 5) & 7)
#define ASC_TALENT_WITH_CHOICE(t, c)    (((t) & ~3) | ((c) & 3))
#define ASC_TALENT_WITH_JUMP(t, j)      (((t) & ~(7 << 2)) | (((j) & 7) << 2))
#define ASC_TALENT_WITH_PIPS(t, p)      (((t) & ~(7 << 5)) | (((p) & 7) << 5))

// F032c (D046-2): wild levels relative to the party's progression.
#define ASC_WILD_SCALE_MAX 10

// F034b (D050): economy items. PP Up and PP Max raise maximum energy (+5% a use, up to three);
// F071: vitamins, feathers and EV berries have no effect.
#define ASC_ENERGY_UP_PERCENT  5
#define ASC_ENERGY_UPS_MAX     3
enum { ASC_ITEM_NOT_OURS, ASC_ITEM_NO_EFFECT, ASC_ITEM_USED };
u32 Ascension_UseEconomyItem(struct Pokemon *mon, u32 item);
u32 Ascension_MonMaxEnergy(struct Pokemon *mon);   // max HP, raised 5% per PP Up (as in battle)   // ASC_ITEM_*; on USED, gStringVar4 says what happened
u32 Ascension_ScaledWildLevel(u32 level, u32 partyMedian);
u32 Ascension_PartyMedianLevel(void);

// F032e (D046-1): the player's difficulty (Options menu), and what it does to trainers.
#include "constants/difficulty.h"
enum DifficultyLevel Ascension_GetDifficulty(void);
void Ascension_SetDifficulty(enum DifficultyLevel difficulty);
s32 Ascension_DifficultyLevelShift(enum DifficultyLevel difficulty, u32 level);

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
