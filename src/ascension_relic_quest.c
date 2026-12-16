// Pokémon Ascension F035b–g (D076, D077): Echoes of the Forgotten (see the header).
//
// Shrine encounters (F035c): FLAG_ASC_SHRINE_BATTLE turns on, for that battle only:
//   - every Iron Valiant hit takes ASC_SHRINE_HIT_PERCENT of the target's max HP (so pacing does
//     not depend on the player's levels);
//   - Iron Valiant's HP never drops below 1 (whatever the source: OHKO, fixed damage, recoil...);
//   - the battle ends, lost, as soon as one of the player's Pokémon faints or before the player's
//     fourth action, whichever comes first, with a short scripted message and no money lost;
//   - no Bag (nothing is consumed), no catching, no running (FLAG_ASC_IV_BATTLE).
// The party is copied before the battle and copied back after it (no experience, effort, role
// growth, item use, form change or evolution survives), then fully healed. Even an outcome the
// rules should prevent (Iron Valiant fainting) ends in the same recovery: the script treats every
// outcome as the defeat.
//
// The boss (F035g): FLAG_ASC_IV_BOSS_BATTLE gives Iron Valiant F040's HP layers and the boss-tier
// AI. No forced outcome; catching and running are blocked (FLAG_ASC_IV_BATTLE).
#include "global.h"
#include "ascension_relic_quest.h"
#include "ascension_progression.h"
#include "battle.h"
#include "battle_lab.h"
#include "battle_setup.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "field_player_avatar.h"
#include "item.h"
#include "money.h"
#include "palette.h"
#include "constants/rgb.h"
#include "pokemon.h"
#include "pokemon_storage_system.h"
#include "random.h"
#include "script_pokemon_util.h"
#include "constants/battle.h"
#include "constants/battle_ai.h"
#include "constants/difficulty.h"
#include "constants/items.h"
#include "constants/species.h"
#include "gba/isagbprint.h"
#include "string_util.h"

static EWRAM_DATA struct Pokemon sPartyBackup[PARTY_SIZE] = {0};
static EWRAM_DATA u32 sMoneyBackup = 0;
static EWRAM_DATA u8 sPartyBackupCount = 0;
static EWRAM_DATA u8 sPlayerActions = 0;
static EWRAM_DATA u16 sActionKey = 0;
static EWRAM_DATA u8 sLabMode = 0;
EWRAM_DATA u8 gAscensionRQMode = 0;

static const u16 sShrineMoves[] = {MOVE_MOONBLAST, MOVE_CLOSE_COMBAT, MOVE_PSYCHO_CUT, MOVE_NIGHT_SLASH};
// The boss: Assault (Dazzling Gleam, Psycho Cut, Low Sweep, Night Slash), Defence (Detect) and
// Tactics (Swords Dance, Thunder Wave, Electric Terrain, which powers its Quark Drive).
static const u16 sBossMoves[] = {MOVE_DAZZLING_GLEAM, MOVE_PSYCHO_CUT, MOVE_LOW_SWEEP, MOVE_NIGHT_SLASH,
                                 MOVE_DETECT, MOVE_SWORDS_DANCE, MOVE_THUNDER_WAVE, MOVE_ELECTRIC_TERRAIN};

bool32 Ascension_RQ_ShrineBattle(void)
{
    return FlagGet(FLAG_ASC_SHRINE_BATTLE) || (sLabMode == 1 && BattleLab_IsLabBattle());
}

bool32 Ascension_RQ_BossBattle(void)
{
    return FlagGet(FLAG_ASC_IV_BOSS_BATTLE) || (sLabMode == 2 && BattleLab_IsLabBattle());
}

bool32 Ascension_RQ_IronValiantBattle(void)
{
    return Ascension_RQ_ShrineBattle() || Ascension_RQ_BossBattle();
}

static void BlockGimmicks(struct Pokemon *mon)
{
    u32 noDynamax = BLOCK_AI_DYNAMAX, noTera = TYPE_MYSTERY;
    // A thinking wild Pokémon may otherwise Dynamax or Terastallize (battle_gimmick.c).
    SetMonData(mon, MON_DATA_DYNAMAX_LEVEL, &noDynamax);
    SetMonData(mon, MON_DATA_TERA_TYPE, &noTera);
}

void Ascension_RQ_SetLabMode(u32 mode)
{
    sLabMode = mode;
    gAscensionRQMode = mode;
    sPlayerActions = 0;
    sActionKey = 0;
    if (mode != 0)
        BlockGimmicks(&gParties[B_TRAINER_OPPONENT_A][0]);
}

s32 Ascension_RQ_ModifyDamageSlow(u32 battlerAtk, u32 battlerDef, s32 dmg)
{
    if (dmg <= 0 || !Ascension_RQ_ShrineBattle() || battlerAtk >= MAX_BATTLERS_COUNT || battlerDef >= MAX_BATTLERS_COUNT)
        return dmg;
    if (!IsOnPlayerSide(battlerAtk) && IsOnPlayerSide(battlerDef))
    {
        s32 hit = gBattleMons[battlerDef].maxHP * ASC_SHRINE_HIT_PERCENT / 100;
        return hit > 0 ? hit : 1;
    }
    return dmg;
}

// Cmd_datahpupdate, after the HP change: Iron Valiant keeps at least 1 HP in a shrine battle.
void Ascension_RQ_ClampHpSlow(u32 battler)
{
    if (battler < MAX_BATTLERS_COUNT && !IsOnPlayerSide(battler) && Ascension_RQ_ShrineBattle() && gBattleMons[battler].hp == 0)
        gBattleMons[battler].hp = 1;
}

// Cmd_checkteamslost and the action loop: has the shrine battle run its course?
bool32 Ascension_RQ_ShrineBattleOverSlow(void)
{
    u32 i;
    if (!Ascension_RQ_ShrineBattle())
        return FALSE;
    if (sPlayerActions > ASC_SHRINE_MAX_PLAYER_ACTIONS)
        return TRUE;
    for (i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][i];
        if (GetMonData(mon, MON_DATA_SPECIES) != SPECIES_NONE && !GetMonData(mon, MON_DATA_IS_EGG)
         && GetMonData(mon, MON_DATA_HP) == 0 && (i >= sPartyBackupCount || GetMonData(&sPartyBackup[i], MON_DATA_HP) != 0))
            return TRUE;   // one of the player's Pokémon fainted in this battle
    }
    for (i = 0; i < gBattlersCount; i++)
        if (IsOnPlayerSide(i) && gBattleMons[i].hp == 0 && gBattleMons[i].species != SPECIES_NONE)
            return TRUE;
    return FALSE;
}

// RunTurnActionsFunctions, before each action: count the player's actions. The fourth one never
// happens: the battle ends instead.
void Ascension_RQ_ActionBoundarySlow(u32 battler, u32 actionNumber, u32 action)
{
    u16 key = ((gBattleTurnCounter << 3) | actionNumber) + 1;
    if (!Ascension_RQ_ShrineBattle() || battler >= MAX_BATTLERS_COUNT || !IsOnPlayerSide(battler) || key == sActionKey)
        return;
    sActionKey = key;
    if (action == B_ACTION_USE_MOVE || action == B_ACTION_USE_ITEM || action == B_ACTION_SWITCH)
        sPlayerActions++;
    if (sPlayerActions > ASC_SHRINE_MAX_PLAYER_ACTIONS)
        gBattleOutcome |= B_OUTCOME_LOST;
}

// Ascension_FillExtraBattleMoves: Iron Valiant's own move list in its quest battles.
bool32 Ascension_RQ_OpponentMoves(struct Pokemon *mon, enum Move *moves, u8 *pp, u32 *count)
{
    const u16 *list;
    u32 n, i;
    if (mon != &gParties[B_TRAINER_OPPONENT_A][0] || GetMonData(mon, MON_DATA_SPECIES) != SPECIES_IRON_VALIANT)
        return FALSE;
    if (Ascension_RQ_ShrineBattle())
        list = sShrineMoves, n = ARRAY_COUNT(sShrineMoves);
    else if (Ascension_RQ_BossBattle())
        list = sBossMoves, n = ARRAY_COUNT(sBossMoves);
    else
        return FALSE;
    for (i = 0; i < MAX_BATTLE_MOVES; i++)
    {
        moves[i] = i < n ? list[i] : MOVE_NONE;
        pp[i] = i < n ? GetMovePP(list[i]) : 0;
    }
    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        u32 move = moves[i], movePp = pp[i];
        SetMonData(mon, MON_DATA_MOVE1 + i, &move);
        SetMonData(mon, MON_DATA_PP1 + i, &movePp);
    }
    *count = n;
    return TRUE;
}

u64 Ascension_RQ_WildAiFlags(void)
{
    if (Ascension_RQ_BossBattle())
        return Ascension_TierAiFlags(ASC_TIER_BOSS, Ascension_GetDifficulty());
    if (Ascension_RQ_ShrineBattle())
        return AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY;
    return 0;
}

u32 Ascension_RQ_ScriptedHpLayers(void)
{
    return Ascension_RQ_BossBattle() ? ASC_BOSS_IV_LAYERS : 1;
}

// ---- Specials.

// Dev builds: one log line per party member (headless checks compare before and after).
static void LogParty(const char *when)
{
#ifndef NDEBUG
    u32 i;
    for (i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][i];
        if (GetMonData(mon, MON_DATA_SPECIES) == SPECIES_NONE)
            continue;
        DebugPrintf("RQ %s: %S lv %d exp %d hp %d/%d affinity %d item %d", when, GetSpeciesName(GetMonData(mon, MON_DATA_SPECIES)),
                    GetMonData(mon, MON_DATA_LEVEL), GetMonData(mon, MON_DATA_EXP), GetMonData(mon, MON_DATA_HP),
                    GetMonData(mon, MON_DATA_MAX_HP), GetMonData(mon, MON_DATA_ASC_AFFINITY), GetMonData(mon, MON_DATA_HELD_ITEM));
    }
    DebugPrintf("RQ %s: money %d", when, GetMoney(&gSaveBlock1Ptr->money));
#endif
}

// F064 (owner playtest): "????" until the player learns its name, which every quest battle
// comes before (the observer names it in Stillwater Hollow, after the last one).
static const u8 sUnknownName[] = _("????");

static void CreateIronValiant(u32 level)
{
    u32 ivs = 31, i;
    struct Pokemon *mon = &gParties[B_TRAINER_OPPONENT_A][0];
    CreateScriptedWildMon(SPECIES_IRON_VALIANT, level, ITEM_NONE);
    for (i = 0; i < NUM_STATS; i++)
        SetMonData(mon, MON_DATA_HP_IV + i, &ivs);
    BlockGimmicks(mon);
    // Owner direction: the player never learns its name in battle ("You encountered a wild
    // ????!"); only the observer names it, after the player has gone.
    SetMonData(mon, MON_DATA_NICKNAME, sUnknownName);
    CalculateMonStats(mon);
}

// VAR_0x8004: the shrine (0 Hollow, 1 Whispering, 2 Twin, 3 Forgotten), for future tuning.
void Ascension_RQ_PrepareShrineBattle(void)
{
    u32 i;
    for (i = 0; i < PARTY_SIZE; i++)
        CopyMon(&sPartyBackup[i], &gParties[B_TRAINER_PLAYER][i], sizeof(struct Pokemon));
    sPartyBackupCount = gPartiesCount[B_TRAINER_PLAYER];
    sMoneyBackup = GetMoney(&gSaveBlock1Ptr->money);
    LogParty("before");
    sPlayerActions = 0;
    sActionKey = 0;
    FlagSet(FLAG_ASC_IV_BATTLE);
    FlagSet(FLAG_ASC_SHRINE_BATTLE);
    gAscensionRQMode = 1;
    CreateIronValiant(ASC_SHRINE_IV_LEVEL);
}

void Ascension_RQ_PrepareBossBattle(void)
{
    FlagSet(FLAG_ASC_IV_BATTLE);
    FlagSet(FLAG_ASC_IV_BOSS_BATTLE);
    gAscensionRQMode = 2;
    CreateIronValiant(ASC_BOSS_IV_LEVEL);
}

void Ascension_RQ_StartBattle(void)
{
    BattleSetup_StartAscensionIronValiantBattle(Ascension_RQ_BossBattle());
}

// After a shrine battle, whatever its outcome: the party exactly as it was, then fully healed.
// Owner playtest (2026-12-09): the relic and the reward are added while the screen is still black
// after a shrine battle, and a new object loads its palette at full colour, so the two balls showed
// on the black screen. Blend the object palettes black again; the wake-up fade brings them in.
void Ascension_RQ_KeepObjectsBlack(void)
{
    BlendPalettes(PALETTES_OBJECTS, 16, RGB_BLACK);
}

void Ascension_RQ_EndShrineBattle(void)
{
    u32 i;
    if (FlagGet(FLAG_ASC_SHRINE_BATTLE))
    {
        for (i = 0; i < PARTY_SIZE; i++)
            CopyMon(&gParties[B_TRAINER_PLAYER][i], &sPartyBackup[i], sizeof(struct Pokemon));
        gPartiesCount[B_TRAINER_PLAYER] = sPartyBackupCount;
        SetMoney(&gSaveBlock1Ptr->money, sMoneyBackup);
    }
    FlagClear(FLAG_ASC_SHRINE_BATTLE);
    FlagClear(FLAG_ASC_IV_BATTLE);
    gAscensionRQMode = 0;
    CalculatePlayerPartyCount();
    LogParty("restored");
    HealPlayerParty();
    LogParty("healed");
}

// After the boss battle: VAR_RESULT is TRUE only for a real victory. A loss or anything else
// leaves the boss in place (the script recovers the player locally, healed, money kept).
void Ascension_RQ_EndBossBattle(void)
{
    gSpecialVar_Result = (gBattleOutcome == B_OUTCOME_WON);
#ifndef NDEBUG
    DebugPrintf("RQ boss: outcome %d won %d money %d", gBattleOutcome, gSpecialVar_Result, GetMoney(&gSaveBlock1Ptr->money));
#endif
    FlagClear(FLAG_ASC_IV_BOSS_BATTLE);
    FlagClear(FLAG_ASC_IV_BATTLE);
    gAscensionRQMode = 0;
    if (!gSpecialVar_Result)
        HealPlayerParty();
}

void Ascension_RQ_CountRelics(void)
{
    gSpecialVar_Result = CheckBagHasItem(ITEM_RIFT_SHARD, 1) + CheckBagHasItem(ITEM_ECHO_STONE, 1)
                       + CheckBagHasItem(ITEM_TWIN_RELIC, 1) + CheckBagHasItem(ITEM_BLANK_SEAL, 1);
}

static bool32 PcHasFreeSlot(void)
{
    u32 box;
    for (box = 0; box < TOTAL_BOXES_COUNT; box++)
        if (GetFirstFreeBoxSpot(box) >= 0)
            return TRUE;
    return FALSE;
}

// Before Jirachi wakes: 0 = a free party slot, 1 = party full but the PC has room (the player will
// choose a Pokémon to send there), 2 = party and PC both full (the player must make room first).
void Ascension_RQ_JirachiPreflight(void)
{
    CalculatePlayerPartyCount();
    if (gPartiesCount[B_TRAINER_PLAYER] < PARTY_SIZE)
        gSpecialVar_Result = 0;
    else if (PcHasFreeSlot())
        gSpecialVar_Result = 1;
    else
        gSpecialVar_Result = 2;
}

// VAR_0x8004: the party slot the player chose. Sends that Pokémon, whole (held item, moves,
// talents and every Ascension field live in its box data), to the PC. VAR_RESULT: TRUE on success.
void Ascension_RQ_BoxChosenPartyMon(void)
{
    u32 slot = gSpecialVar_0x8004;
    struct Pokemon *mon;
    gSpecialVar_Result = FALSE;
    CalculatePlayerPartyCount();
    if (slot >= gPartiesCount[B_TRAINER_PLAYER] || gPartiesCount[B_TRAINER_PLAYER] < 2)
        return;
    mon = &gParties[B_TRAINER_PLAYER][slot];
    if (GetMonData(mon, MON_DATA_SPECIES) == SPECIES_NONE || CopyMonToPC(mon) != MON_GIVEN_TO_PC)
        return;
    ZeroMonData(mon);
    CompactPartySlots();
    CalculatePlayerPartyCount();
    gSpecialVar_Result = TRUE;
}

// Dev checkpoint RQ9 only (data/scripts/ascension_checkpoints.inc): fills every PC Box slot.
void Ascension_RQ_DebugFillStorage(void)
{
    u32 box, pos;
    struct BoxPokemon boxMon;
    for (box = 0; box < TOTAL_BOXES_COUNT; box++)
    {
        for (pos = 0; pos < IN_BOX_COUNT; pos++)
        {
            if (GetBoxMonDataAt(box, pos, MON_DATA_SPECIES) != SPECIES_NONE)
                continue;
            CreateBoxMon(&boxMon, SPECIES_ZIGZAGOON, 5, Random32(), OTID_STRUCT_PLAYER_ID);
            SetBoxMonAt(box, pos, &boxMon);
        }
    }
}

// Owner playtest (a049): the player and Iron Valiant turn to face each other, wherever the player
// stood (they turned fixed ways before). VAR_0x8007: Iron Valiant's local id.
void Ascension_RQ_FaceEachOther(void)
{
    u32 id = GetObjectEventIdByLocalId(gSpecialVar_0x8007);
    struct ObjectEvent *player = &gObjectEvents[gPlayerAvatar.objectEventId], *iv;
    s32 dx, dy;
    enum Direction towardsIv;
    if (id >= OBJECT_EVENTS_COUNT)
        return;
    iv = &gObjectEvents[id];
    dx = iv->currentCoords.x - player->currentCoords.x;
    dy = iv->currentCoords.y - player->currentCoords.y;
    if (abs(dx) >= abs(dy))
        towardsIv = dx > 0 ? DIR_EAST : DIR_WEST;
    else
        towardsIv = dy > 0 ? DIR_SOUTH : DIR_NORTH;
    ObjectEventTurn(player, towardsIv);
    ObjectEventTurn(iv, GetOppositeDirection(towardsIv));
}
