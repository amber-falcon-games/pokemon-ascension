// Pokémon Ascension: progression helpers (save migration, wild levels, difficulty, economy items).
// F071 (D121): roles, role affinity and the EVs derived from it are gone.
#include "global.h"
#include "ascension_relic_quest.h"
#include "pokemon.h"
#include "ascension_progression.h"
#include "constants/pokemon.h"
#include "constants/flags.h"
#include "event_data.h"
#include "money.h"
#include "pokemon_storage_system.h"
#include "ascension_moves.h"
#include "party_menu.h"
#include "string_util.h"
#include "text.h"
#include "constants/items.h"
#include "constants/difficulty.h"
#include "constants/trainers.h"
#include "constants/battle_ai.h"
#include "data.h"
#include "battle_lab.h"
#include "battle.h"
#include "battle_setup.h"

void Ascension_MigrateBoxMon(struct BoxPokemon *boxMon)
{
    static const u32 sCleared[] = {MON_DATA_COOL, MON_DATA_BEAUTY, MON_DATA_CUTE, MON_DATA_SMART, MON_DATA_TOUGH,
                                   MON_DATA_SHEEN, MON_DATA_COOL_RIBBON, MON_DATA_BEAUTY_RIBBON, MON_DATA_CUTE_RIBBON,
                                   MON_DATA_SMART_RIBBON, MON_DATA_TOUGH_RIBBON, MON_DATA_ARTIST_RIBBON,
                                   MON_DATA_TALENT_CHOICES};
    u32 zero = 0, i;
    if (GetBoxMonData(boxMon, MON_DATA_SPECIES) == SPECIES_NONE)
        return;
    // The six EV bytes are cleared (F071, D121: no role affinity, no EVs with the move library on).
    SetBoxMonData(boxMon, MON_DATA_ASC_AFFINITY, &zero);
    SetBoxMonData(boxMon, MON_DATA_ASC_MASTERY, &zero);
    SetBoxMonData(boxMon, MON_DATA_ASC_OLD_EVS, &zero);
    for (i = 0; i < ARRAY_COUNT(sCleared); i++)
        SetBoxMonData(boxMon, sCleared[i], &zero);
}

void Ascension_MarkSaveMigrated(void)
{
    FlagSet(FLAG_ASCENSION_SAVE_MIGRATED);
}

void Ascension_MigrateSaveIfNeeded(void)
{
    u32 i, box;
    if (!ASCENSION_MOVE_LIST)
        return;
    // F071 (D121; Codex review on PR #132): a party Pokémon's stats are saved with it, and saves made
    // before F071 hold stats raised by affinity-derived EVs. Recalculate on every load: the stats are
    // derived values, so this changes nothing once they match (boxed Pokémon recalculate on withdrawal).
    for (i = 0; i < PARTY_SIZE; i++)
        if (GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_SPECIES) != SPECIES_NONE)
            CalculateMonStats(&gParties[B_TRAINER_PLAYER][i]);
    if (FlagGet(FLAG_ASCENSION_SAVE_MIGRATED))
        return;
    for (i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][i];
        if (GetMonData(mon, MON_DATA_SPECIES) == SPECIES_NONE)
            continue;
        Ascension_MigrateBoxMon(&mon->box);
        CalculateMonStats(mon);
        Ascension_RefreshMoveCache(mon);
    }
    for (box = 0; box < TOTAL_BOXES_COUNT; box++)
        for (i = 0; i < IN_BOX_COUNT; i++)
            Ascension_MigrateBoxMon(GetBoxedMonPtr(box, i));
    // F056: the Day Care's Pokémon, and any still waiting in the retired 10th box (F053: a full PC),
    // carry the same old data. The 10th box's bytes hold the Move Core table once F055 has set it up.
    for (i = 0; i < DAYCARE_MON_COUNT; i++)
        Ascension_MigrateBoxMon(&gSaveBlock1Ptr->daycare.mons[i].mon);
    if (!FlagGet(FLAG_ASCENSION_F055_CORES))
        for (i = 0; i < ARRAY_COUNT(gPokemonStoragePtr->ascRetiredBox); i++)
            Ascension_MigrateBoxMon(&gPokemonStoragePtr->ascRetiredBox[i]);
    FlagSet(FLAG_ASCENSION_SAVE_MIGRATED);
}

// F058 (D109): on load, every stored Pokémon of a species whose talent tree changed since the save's
// tree version is remapped (Ascension_RemapTalents), then the save is stamped with today's version.
// A save from a newer build than this ROM is left as it is. Saves from before F058 (version 0) were
// made with trees no snapshot holds: they are stamped without changes.
static void RemapBoxMonTalents(struct BoxPokemon *boxMon, u32 version)
{
    struct Pokemon mon;
    const struct TalentTree *old;
    u32 species = GetBoxMonData(boxMon, MON_DATA_SPECIES);
    if (species == SPECIES_NONE || (old = Ascension_OldTalentTree(species, version)) == NULL)
        return;
    BoxMonToMon(boxMon, &mon);
    Ascension_RemapTalents(&mon, old);
    *boxMon = mon.box;
}

static void RemapMonTalents(struct Pokemon *mon, u32 version)
{
    const struct TalentTree *old;
    u32 species = GetMonData(mon, MON_DATA_SPECIES);
    if (species != SPECIES_NONE && (old = Ascension_OldTalentTree(species, version)) != NULL)
        Ascension_RemapTalents(mon, old);
}

void Ascension_MigrateTalentTrees(void)
{
    u32 version = VarGet(VAR_ASCENSION_TALENT_VERSION), now = Ascension_TalentTreeVersion(), i, box;
    if (!ASCENSION_MOVE_LIST || version == now || now == 0 || version > now)
        return;
    if (version != 0)
    {
        for (i = 0; i < PARTY_SIZE; i++)
            RemapMonTalents(&gParties[B_TRAINER_PLAYER][i], version);
        for (box = 0; box < TOTAL_BOXES_COUNT; box++)
            for (i = 0; i < IN_BOX_COUNT; i++)
                RemapBoxMonTalents(GetBoxedMonPtr(box, i), version);
        for (i = 0; i < DAYCARE_MON_COUNT; i++)
            RemapBoxMonTalents(&gSaveBlock1Ptr->daycare.mons[i].mon, version);
        if (!FlagGet(FLAG_ASCENSION_F055_CORES))
            for (i = 0; i < ARRAY_COUNT(gPokemonStoragePtr->ascRetiredBox); i++)
                RemapBoxMonTalents(&gPokemonStoragePtr->ascRetiredBox[i], version);
        for (i = 0; i < MAX_FUSION_STORAGE; i++)
            RemapMonTalents(&gPokemonStoragePtr->fusions[i], version);
    }
    VarSet(VAR_ASCENSION_TALENT_VERSION, now);
}

// F059: what a loaded save holds, for the release save check (tools/ascension/save_compat): the
// headless check reads this from memory after Continue on the old build and on the new one and
// compares them. Never shown in game. Layout is fixed (the check reads it by offset):
//   0 magic 'ASC1' | 4 talent version (u16) | 6 party count | 7 bad eggs | 8 money | 12 PC count (u16)
//   16 PC hash | 20 per party Pokémon: species | level << 16, experience, personality (12 bytes each)
struct AscSaveCheck
{
    u32 magic;
    u16 talentVersion;
    u8 partyCount;
    u8 badEggs;
    u32 money;
    u16 pcCount;
    u16 unused;
    u32 pcHash;
    u32 party[PARTY_SIZE][3];
};
EWRAM_DATA struct AscSaveCheck gAscSaveCheck = {0};

static void SaveCheckBoxMon(struct BoxPokemon *boxMon)
{
    u32 species = GetBoxMonData(boxMon, MON_DATA_SPECIES);
    if (GetBoxMonData(boxMon, MON_DATA_SANITY_IS_BAD_EGG))
        gAscSaveCheck.badEggs++;
    if (species == SPECIES_NONE)
        return;
    gAscSaveCheck.pcCount++;
    gAscSaveCheck.pcHash = gAscSaveCheck.pcHash * 31 + GetBoxMonData(boxMon, MON_DATA_PERSONALITY) + species;
}

void Ascension_FillSaveCheck(void)
{
    u32 i, box;
    memset(&gAscSaveCheck, 0, sizeof(gAscSaveCheck));
    gAscSaveCheck.talentVersion = VarGet(VAR_ASCENSION_TALENT_VERSION);
    gAscSaveCheck.money = GetMoney(&gSaveBlock1Ptr->money);
    for (i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][i];
        u32 species = GetMonData(mon, MON_DATA_SPECIES);
        if (GetMonData(mon, MON_DATA_SANITY_IS_BAD_EGG))
            gAscSaveCheck.badEggs++;
        if (species == SPECIES_NONE)
            continue;
        gAscSaveCheck.partyCount++;
        gAscSaveCheck.party[i][0] = species | (GetMonData(mon, MON_DATA_LEVEL) << 16);
        gAscSaveCheck.party[i][1] = GetMonData(mon, MON_DATA_EXP);
        gAscSaveCheck.party[i][2] = GetMonData(mon, MON_DATA_PERSONALITY);
    }
    for (box = 0; box < TOTAL_BOXES_COUNT; box++)
        for (i = 0; i < IN_BOX_COUNT; i++)
            SaveCheckBoxMon(GetBoxedMonPtr(box, i));
    gAscSaveCheck.magic = 0x31435341;   // "ASC1"
}

void Ascension_StampTalentTreeVersion(void)
{
    VarSet(VAR_ASCENSION_TALENT_VERSION, Ascension_TalentTreeVersion());
}

// F032c (D046-2): "scale a little so they are relative to the player's progression. Not so extreme
// that the player can't do a new team, but not so weak that areas become annoying to go back
// through." Once the party's median level passes the route's level, wild Pokémon rise by half the
// gap, up to ASC_WILD_SCALE_MAX levels; they never drop below the route's level.
u32 Ascension_ScaledWildLevel(u32 level, u32 partyMedian)
{
    u32 bump;
    if (!ASCENSION_WILD_SCALING || partyMedian <= level)
        return level;
    bump = min((partyMedian - level) / 2, ASC_WILD_SCALE_MAX);
    return min(level + bump, MAX_LEVEL);
}

// The party's median level (the lower middle for an even count), eggs left out; 0 for none.
u32 Ascension_PartyMedianLevel(void)
{
    u8 levels[PARTY_SIZE];
    u32 n = 0, i, j;
    for (i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][i];
        u32 level;
        if (GetMonData(mon, MON_DATA_SPECIES) == SPECIES_NONE || GetMonData(mon, MON_DATA_IS_EGG))
            continue;
        level = GetMonData(mon, MON_DATA_LEVEL);
        for (j = n; j > 0 && levels[j - 1] > level; j--)
            levels[j] = levels[j - 1];
        levels[j] = level;
        n++;
    }
    return n ? levels[(n - 1) / 2] : 0;
}

// F032e (D046-1): the player's difficulty, from the Options menu. Stored as 0 Normal, 1 Easy,
// 2 Hard, so saves from before it (0) play as today's game.
enum DifficultyLevel Ascension_GetDifficulty(void)
{
    switch (VarGet(VAR_ASCENSION_DIFFICULTY))
    {
    case 1:  return DIFFICULTY_EASY;
    case 2:  return DIFFICULTY_HARD;
    default: return DIFFICULTY_NORMAL;
    }
}

void Ascension_SetDifficulty(enum DifficultyLevel difficulty)
{
    VarSet(VAR_ASCENSION_DIFFICULTY, difficulty == DIFFICULTY_EASY ? 1 : (difficulty == DIFFICULTY_HARD ? 2 : 0));
}

// What a difficulty does to trainers' Pokémon: role growth three-quarters on Easy, a quarter more on
// Hard (D046); levels below (F040).
// F040 (D068-1, D072-1): trainers' Pokémon are higher level: Easy as listed, Normal +10%, Hard +20%
// (rounded, at least 1 level). Replaces D046's Easy -2 / Hard +2.
s32 Ascension_DifficultyLevelShift(enum DifficultyLevel difficulty, u32 level)
{
    u32 percent = difficulty == DIFFICULTY_EASY ? 0 : (difficulty == DIFFICULTY_HARD ? 20 : 10);
    s32 shift = (level * percent + 50) / 100;
    if (percent != 0 && shift < 1)
        shift = 1;
    return shift;
}

// ---- F040 (D061, D063): battle length tiers.
enum AscBattleTier Ascension_TrainerTier(u16 trainerId)
{
    // Not a listed trainer (a test runner's or a special battle's id): an ordinary trainer.
    if (trainerId >= TRAINERS_COUNT)
        return ASC_TIER_TRAINER;
    return Ascension_TrainerClassTier(GetTrainerClassFromId(trainerId));
}

enum AscBattleTier Ascension_TrainerClassTier(enum TrainerClassID trainerClass)
{
    switch (trainerClass)
    {
    case TRAINER_CLASS_LEADER:
    case TRAINER_CLASS_MAGMA_ADMIN:
    case TRAINER_CLASS_AQUA_ADMIN:
        return ASC_TIER_GYM;
    case TRAINER_CLASS_MAGMA_LEADER:
    case TRAINER_CLASS_AQUA_LEADER:
    case TRAINER_CLASS_ELITE_FOUR:
    case TRAINER_CLASS_CHAMPION:
    case TRAINER_CLASS_RIVAL:
        return ASC_TIER_BOSS;
    default:
        return ASC_TIER_TRAINER;
    }
}

// F040 (D068, D072-2): HP layers. Gym leaders, Team admins and bosses get layers by the player's
// badges (bosses up to Gym 1 have one); the Champion has six. Wild Pokémon and other trainers: one.
u32 Ascension_TierHpLayers(enum AscBattleTier tier, u32 badges, bool32 champion)
{
    if (tier != ASC_TIER_GYM && tier != ASC_TIER_BOSS)
        return 1;
    if (champion)
        return 6;
    if (badges >= 7) return 5;
    if (badges >= 5) return 4;
    if (badges >= 3) return 3;
    if (badges >= 1) return 2;
    return 1;
}

static u32 CountBadges(void)
{
    u32 i, n = 0;
    for (i = FLAG_BADGE01_GET; i <= FLAG_BADGE08_GET; i++)
        if (FlagGet(i))
            n++;
    return n;
}

// AI by tier (D063-4, "scale throughout the game"): added to a trainer's own flags. Easy takes each
// tier one step down, Hard one step up (bosses are already the strongest until super bosses).
static const u64 sTierAiFlags[ASC_TIER_COUNT] =
{
    [ASC_TIER_WILD]    = 0,
    [ASC_TIER_TRAINER] = AI_FLAG_BASIC_TRAINER,
    [ASC_TIER_GYM]     = AI_FLAG_BASIC_TRAINER | AI_FLAG_HP_AWARE | AI_FLAG_SMART_SWITCHING | AI_FLAG_SMART_MON_CHOICES,
    [ASC_TIER_BOSS]    = AI_FLAG_SMART_TRAINER | AI_FLAG_HP_AWARE | AI_FLAG_PREDICTION,
};

u64 Ascension_TierAiFlags(enum AscBattleTier tier, enum DifficultyLevel difficulty)
{
    s32 step = tier;
    if (tier == ASC_TIER_WILD || tier >= ASC_TIER_COUNT)
        return 0;
    if (difficulty == DIFFICULTY_EASY)
        step--;
    else if (difficulty == DIFFICULTY_HARD && step < ASC_TIER_BOSS)
        step++;
    return sTierAiFlags[step];
}

u64 Ascension_TrainerTierAiFlags(u16 trainerId)
{
    if (!ASCENSION_BATTLE_TIERS || !BattleLab_CampaignBattle() || !(gBattleTypeFlags & BATTLE_TYPE_TRAINER))
        return 0;
    return Ascension_TierAiFlags(Ascension_TrainerTier(trainerId), Ascension_GetDifficulty());
}

static EWRAM_DATA u8 sOpponentHpLayers[2] = {0};   // opponent sides A and B; 0 = not a layered battle

static u32 TrainerLayers(u16 trainerId)
{
    return Ascension_TierHpLayers(Ascension_TrainerTier(trainerId), CountBadges(),
                                  trainerId < TRAINERS_COUNT && GetTrainerClassFromId(trainerId) == TRAINER_CLASS_CHAMPION);
}

void Ascension_SetOpponentHpTiers(void)
{
    u32 side, i;
    Ascension_ClearOpponentHpTiers();
    if (Ascension_RQ_ScriptedHpLayers() > 1)
    {
        // F035g (D077): a scripted encounter's boss (the Iron Valiant boss) has its own layers.
        sOpponentHpLayers[0] = sOpponentHpLayers[1] = Ascension_RQ_ScriptedHpLayers();
    }
    else if (!ASCENSION_BATTLE_TIERS || !BattleLab_CampaignBattle() || !(gBattleTypeFlags & BATTLE_TYPE_TRAINER))
    {
        return;
    }
    else
    {
        sOpponentHpLayers[0] = TrainerLayers(TRAINER_BATTLE_PARAM.opponentA);
        if (gBattleTypeFlags & BATTLE_TYPE_TWO_OPPONENTS)
            sOpponentHpLayers[1] = TrainerLayers(TRAINER_BATTLE_PARAM.opponentB);
        else
            sOpponentHpLayers[1] = sOpponentHpLayers[0];   // one trainer's party spans both slots
    }
    if (sOpponentHpLayers[0] <= 1 && sOpponentHpLayers[1] <= 1)
        return;
    // Recalculate so the layers are in each Pokémon's max HP (and its HP, full at the start).
    for (side = 0; side < 2; side++)
        for (i = 0; i < PARTY_SIZE; i++)
        {
            struct Pokemon *mon = &gParties[side == 0 ? B_TRAINER_OPPONENT_A : B_TRAINER_OPPONENT_B][i];
            if (GetMonData(mon, MON_DATA_SPECIES) != SPECIES_NONE && !GetMonData(mon, MON_DATA_IS_EGG))
                CalculateMonStats(mon);
        }
}

void Ascension_ClearOpponentHpTiers(void)
{
    sOpponentHpLayers[0] = sOpponentHpLayers[1] = 0;
}

u32 Ascension_OpponentHpLayers(u32 side)
{
    return (side < 2 && sOpponentHpLayers[side] > 1) ? sOpponentHpLayers[side] : 1;
}

s32 Ascension_OpponentMaxHp(struct Pokemon *mon, s32 maxHp)
{
    u32 side;
    for (side = 0; side < 2; side++)
    {
        // The parties are player, opponent A, partner, opponent B (BattleTrainer): never the partner's.
        struct Pokemon *party = gParties[side == 0 ? B_TRAINER_OPPONENT_A : B_TRAINER_OPPONENT_B];
        if (mon >= &party[0] && mon < &party[PARTY_SIZE] && sOpponentHpLayers[side] > 1)
            return maxHp * sOpponentHpLayers[side];
    }
    return maxHp;
}

// ---- F034b (D050): economy items. F071 (D121): vitamins, feathers and EV berries changed role
// affinity; with roles gone they have no effect on a Pokémon (they stay as items).
struct AscEconomyItem { u16 item; };
static const struct AscEconomyItem sAscEconomyItems[] =
{
    {ITEM_PROTEIN}, {ITEM_CALCIUM}, {ITEM_HP_UP}, {ITEM_IRON}, {ITEM_ZINC}, {ITEM_CARBOS},
    {ITEM_MUSCLE_FEATHER}, {ITEM_GENIUS_FEATHER}, {ITEM_HEALTH_FEATHER}, {ITEM_RESIST_FEATHER},
    {ITEM_CLEVER_FEATHER}, {ITEM_SWIFT_FEATHER},
    {ITEM_KELPSY_BERRY}, {ITEM_HONDEW_BERRY}, {ITEM_POMEG_BERRY}, {ITEM_QUALOT_BERRY},
    {ITEM_GREPA_BERRY}, {ITEM_TAMATO_BERRY},
};

u32 Ascension_UseEconomyItem(struct Pokemon *mon, u32 item)
{
    u32 i, ups;
    u8 *s;
    if (item == ITEM_PP_UP || item == ITEM_PP_MAX)
    {
        if (!ASCENSION_COMBAT)
            return ASC_ITEM_NOT_OURS;
        ups = GetMonData(mon, MON_DATA_ASC_ENERGY_UPS);
        if (ups >= ASC_ENERGY_UPS_MAX)
            return ASC_ITEM_NO_EFFECT;
        ups = (item == ITEM_PP_MAX) ? ASC_ENERGY_UPS_MAX : ups + 1;
        SetMonData(mon, MON_DATA_ASC_ENERGY_UPS, &ups);
        s = GetMonNickname(mon, gStringVar4);
        s = StringAppend(s, COMPOUND_STRING("'s energy rose!\nMax energy +"));
        s = ConvertIntToDecimalStringN(s, ups * ASC_ENERGY_UP_PERCENT, STR_CONV_MODE_LEFT_ALIGN, 2);
        StringAppend(s, COMPOUND_STRING("%."));
        return ASC_ITEM_USED;
    }
    if (!ASCENSION_MOVE_LIST)
        return ASC_ITEM_NOT_OURS;
    for (i = 0; i < ARRAY_COUNT(sAscEconomyItems); i++)
    {
        const struct AscEconomyItem *e = &sAscEconomyItems[i];
        if (e->item != item)
            continue;
        return ASC_ITEM_NO_EFFECT;
    }
    return ASC_ITEM_NOT_OURS;
}

// The campaign's maximum energy for a party Pokémon: its max HP, +5% per PP Up (F034b). Battle
// start does the same (BattleLab_ScaleStartingEnergy); the summary uses this for move costs.
u32 Ascension_MonMaxEnergy(struct Pokemon *mon)
{
    return GetMonData(mon, MON_DATA_MAX_HP) * (100 + ASC_ENERGY_UP_PERCENT * GetMonData(mon, MON_DATA_ASC_ENERGY_UPS)) / 100;
}

// F034c / owner playtest: the name an evolution announces. A Mega form's species name is its
// base's ("Swampert"), so a Mega is named in full ("Mega Swampert"), with the letter where a
// Pokémon has more than one. Returns the end of the string.
static u8 *FormName(u8 *dest, u32 species, const u8 *megaPrefix)
{
    u8 *end = dest;
    if (gSpeciesInfo[species].isMegaEvolution)
        end = StringCopy(end, megaPrefix);
    end = StringCopy(end, GetSpeciesName(species));
    if (species == SPECIES_CHARIZARD_MEGA_X || species == SPECIES_MEWTWO_MEGA_X || species == SPECIES_RAICHU_MEGA_X)
        end = StringCopy(end, COMPOUND_STRING(" X"));
    else if (species == SPECIES_CHARIZARD_MEGA_Y || species == SPECIES_MEWTWO_MEGA_Y || species == SPECIES_RAICHU_MEGA_Y)
        end = StringCopy(end, COMPOUND_STRING(" Y"));
    return end;
}

u8 *Ascension_EvolvedFormName(u8 *dest, u32 species)
{
    return FormName(dest, species, COMPOUND_STRING("Mega "));
}

// Owner request (Mega names): a Mega the player never renamed still carries its base's name
// ("Charizard"), and a stored name holds only 12 letters, so "Mega Charizard X" is a rule of
// display, not a rename. A nicknamed Mega keeps its nickname.
bool32 Ascension_IsUnnamedMega(struct Pokemon *mon)
{
    u8 nickname[POKEMON_NAME_BUFFER_SIZE];
    u32 species = GetMonData(mon, MON_DATA_SPECIES);
    if (!gSpeciesInfo[species].isMegaEvolution || GetMonData(mon, MON_DATA_IS_EGG))
        return FALSE;
    GetMonData(mon, MON_DATA_NICKNAME, nickname);
    StringGet_Nickname(nickname);
    return StringCompare(nickname, GetSpeciesName(species)) == 0;
}

u8 *Ascension_MonDisplayName(u8 *dest, struct Pokemon *mon)
{
    if (Ascension_IsUnnamedMega(mon))
        return Ascension_EvolvedFormName(dest, GetMonData(mon, MON_DATA_SPECIES));
    GetMonData(mon, MON_DATA_NICKNAME, dest);
    return StringGet_Nickname(dest);
}

static bool32 FitsInWidth(const u8 *str, u32 fontId, u32 widthPx)
{
    return GetStringWidth(GetFontIdToFit(str, fontId, 0, widthPx), str, 0) <= widthPx;
}

// A form's full name ("Mega Charizard X"), or "M.Charizard X" when that does not fit (the PC panel).
u8 *Ascension_EvolvedFormNameToFit(u8 *dest, u32 species, u32 fontId, u32 widthPx)
{
    u8 *end = Ascension_EvolvedFormName(dest, species);
    if (gSpeciesInfo[species].isMegaEvolution && !FitsInWidth(dest, fontId, widthPx))
        end = FormName(dest, species, COMPOUND_STRING("M."));
    return end;
}

u8 *Ascension_MonDisplayNameToFit(u8 *dest, struct Pokemon *mon, const u8 *suffix, u32 fontId, u32 widthPx)
{
    u8 *end = Ascension_MonDisplayName(dest, mon);
    if (suffix != NULL)
        StringCopy(end, suffix);
    if (Ascension_IsUnnamedMega(mon) && !FitsInWidth(dest, fontId, widthPx))
    {
        end = FormName(dest, GetMonData(mon, MON_DATA_SPECIES), COMPOUND_STRING("M."));
        if (suffix != NULL)
            StringCopy(end, suffix);
    }
    return end;
}
