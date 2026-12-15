#include "global.h"
#include "ascension_relic_quest.h"
#include "battle.h"
#include "event_data.h"
#include "item.h"
#include "money.h"
#include "pokemon_storage_system.h"
#include "script.h"
#include "string_util.h"
#include "test/test.h"
#include "constants/items.h"
#include "constants/hold_effects.h"
#include "constants/party_menu.h"

// Pokémon Ascension F035b–g (D076, D077): Echoes of the Forgotten. The quest's state, its relics, the
// Jirachi gift's storage rules, and the shrine encounter's isolation (src/ascension_relic_quest.c).
// The battles themselves are covered by Battle Lab LAB-018/LAB-019 and the headless checks.

extern const u8 Ascension_CPState_Gym4[];
extern const u8 Ascension_CPState_RQ_ResonanceStone[];
extern const u8 Ascension_CPState_RQ_Boss[];
extern const u8 Ascension_CPState_RQ_Jirachi[];
extern const u8 Ascension_CPState_RQ_JirachiFullParty[];
extern const u8 Ascension_CPState_RQ_Complete[];

static void ApplyCheckpoint(const u8 *state)
{
    ZeroPlayerPartyMons();
    ClearBag();
    InitEventData();
    SetMoney(&gSaveBlock1Ptr->money, 3000);
    RunScriptImmediately(state);
    CalculatePlayerPartyCount();
}

static const u16 sRelics[] = {ITEM_RIFT_SHARD, ITEM_ECHO_STONE, ITEM_TWIN_RELIC, ITEM_BLANK_SEAL};

TEST("Relic quest: the four relics are inert key items")
{
    u32 i;
    for (i = 0; i < ARRAY_COUNT(sRelics); i++)
    {
        EXPECT_EQ(GetItemPocket(sRelics[i]), POCKET_KEY_ITEMS);
        EXPECT_EQ(GetItemPrice(sRelics[i]), 0);
        EXPECT_EQ(GetItemImportance(sRelics[i]), 1);
        EXPECT_EQ(GetItemHoldEffect(sRelics[i]), HOLD_EFFECT_NONE);
        EXPECT_EQ(GetItemBattleUsage(sRelics[i]), 0);
    }
}

TEST("Relic quest: the Resonance Stone counts the relics in the Bag")
{
    u32 i;
    ClearBag();
    Ascension_RQ_CountRelics();
    EXPECT_EQ(gSpecialVar_Result, 0);
    for (i = 0; i < ARRAY_COUNT(sRelics); i++)
    {
        AddBagItem(sRelics[i], 1);
        Ascension_RQ_CountRelics();
        EXPECT_EQ(gSpecialVar_Result, i + 1);
    }
    Ascension_RQ_CountRelics();   // counting uses nothing up
    EXPECT_EQ(gSpecialVar_Result, 4);
}

TEST("Relic quest checkpoint: shrine checkpoints leave the quest untouched")
{
    ApplyCheckpoint(Ascension_CPState_Gym4);
    EXPECT(!FlagGet(FLAG_ASC_HOLLOW_SOLVED));
    EXPECT(!FlagGet(FLAG_ASC_FORGOTTEN_SOLVED));
    EXPECT(!FlagGet(FLAG_ASC_VAULT_OPEN));
    Ascension_RQ_CountRelics();
    EXPECT_EQ(gSpecialVar_Result, 0);
}

TEST("Relic quest checkpoint: Resonance Stone, Boss and Jirachi states build on each other")
{
    ApplyCheckpoint(Ascension_CPState_RQ_ResonanceStone);
    Ascension_RQ_CountRelics();
    EXPECT_EQ(gSpecialVar_Result, 4);
    EXPECT(FlagGet(FLAG_ASC_TWIN_RESOLVED));
    EXPECT(!FlagGet(FLAG_ASC_VAULT_OPEN));

    ApplyCheckpoint(Ascension_CPState_RQ_Boss);
    EXPECT(FlagGet(FLAG_ASC_VAULT_OPEN));
    EXPECT(!FlagGet(FLAG_ASC_IV_BOSS_WON));

    ApplyCheckpoint(Ascension_CPState_RQ_Jirachi);
    EXPECT(FlagGet(FLAG_ASC_IV_BOSS_WON));
    EXPECT_EQ(gPartiesCount[B_TRAINER_PLAYER], 5);
    EXPECT(!FlagGet(FLAG_ASC_JIRACHI_RECEIVED));
}

TEST("Relic quest checkpoint: quest complete")
{
    u32 i;
    bool32 jirachi = FALSE;
    ApplyCheckpoint(Ascension_CPState_RQ_Complete);
    for (i = 0; i < PARTY_SIZE; i++)
        jirachi |= GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_SPECIES) == SPECIES_JIRACHI;
    EXPECT(jirachi);
    EXPECT(FlagGet(FLAG_ASC_SANCTUM_SEALED));
    Ascension_RQ_CountRelics();
    EXPECT_EQ(gSpecialVar_Result, 4);   // the relics are kept
}

TEST("Jirachi preflight: party room, PC room, or no room at all")
{
    ApplyCheckpoint(Ascension_CPState_RQ_Jirachi);
    Ascension_RQ_JirachiPreflight();
    EXPECT_EQ(gSpecialVar_Result, 0);
    ApplyCheckpoint(Ascension_CPState_RQ_JirachiFullParty);
    ResetPokemonStorageSystem();
    Ascension_RQ_JirachiPreflight();
    EXPECT_EQ(gSpecialVar_Result, 1);
    Ascension_RQ_DebugFillStorage();
    Ascension_RQ_JirachiPreflight();
    EXPECT_EQ(gSpecialVar_Result, 2);
    ResetPokemonStorageSystem();
}

TEST("Jirachi gift: the Pokémon sent to the PC keeps everything but its item (F054: to the Bag)")
{
    struct Pokemon *mon;
    struct BoxPokemon *boxed;
    u32 personality, affinity = 0x00ABCDEF, mastery = 0x00123456, item = ITEM_ORAN_BERRY, move = MOVE_SURF;
    ApplyCheckpoint(Ascension_CPState_RQ_JirachiFullParty);
    ResetPokemonStorageSystem();
    mon = &gParties[B_TRAINER_PLAYER][2];
    SetMonData(mon, MON_DATA_HELD_ITEM, &item);
    SetMonData(mon, MON_DATA_ASC_AFFINITY, &affinity);
    SetMonData(mon, MON_DATA_ASC_MASTERY, &mastery);
    SetMonData(mon, MON_DATA_MOVE2, &move);
    personality = GetMonData(mon, MON_DATA_PERSONALITY);
    affinity = GetMonData(mon, MON_DATA_ASC_AFFINITY);   // as stored (packed fields)
    mastery = GetMonData(mon, MON_DATA_ASC_MASTERY);

    gSpecialVar_0x8004 = 2;
    Ascension_RQ_BoxChosenPartyMon();
    EXPECT(gSpecialVar_Result);
    EXPECT_EQ(gPartiesCount[B_TRAINER_PLAYER], 5);
    boxed = GetBoxedMonPtr(gSpecialVar_MonBoxId, gSpecialVar_MonBoxPos);
    EXPECT_EQ(GetBoxMonData(boxed, MON_DATA_PERSONALITY), personality);
    EXPECT_EQ(GetBoxMonData(boxed, MON_DATA_HELD_ITEM), ITEM_NONE);   // F054 (D099-1): boxed Pokémon hold nothing
    EXPECT(CheckBagHasItem(ITEM_ORAN_BERRY, 1));                        // the item went to the Bag
    EXPECT_EQ(GetBoxMonData(boxed, MON_DATA_MOVE2), MOVE_SURF);
    EXPECT_EQ(GetBoxMonData(boxed, MON_DATA_ASC_AFFINITY), affinity);
    EXPECT_EQ(GetBoxMonData(boxed, MON_DATA_ASC_MASTERY), mastery);
    // The party closed up: no gap where it was.
    EXPECT_NE(GetMonData(&gParties[B_TRAINER_PLAYER][4], MON_DATA_SPECIES), SPECIES_NONE);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][5], MON_DATA_SPECIES), SPECIES_NONE);
    ResetPokemonStorageSystem();
}

TEST("Jirachi gift: cancelling or choosing an empty slot boxes nobody")
{
    ApplyCheckpoint(Ascension_CPState_RQ_JirachiFullParty);
    ResetPokemonStorageSystem();
    gSpecialVar_0x8004 = PARTY_NOTHING_CHOSEN;
    Ascension_RQ_BoxChosenPartyMon();
    EXPECT(!gSpecialVar_Result);
    EXPECT_EQ(gPartiesCount[B_TRAINER_PLAYER], PARTY_SIZE);
}

TEST("Shrine encounter: the party and money come back exactly, then healed")
{
    struct Pokemon *mon;
    u32 exp, item = ITEM_NONE, hp = 1, affinity;
    ApplyCheckpoint(Ascension_CPState_RQ_Jirachi);
    mon = &gParties[B_TRAINER_PLAYER][0];
    exp = GetMonData(mon, MON_DATA_EXP);
    affinity = GetMonData(mon, MON_DATA_ASC_AFFINITY);
    SetMonData(mon, MON_DATA_HP, &hp);   // hurt before the battle: still healed after
    Ascension_RQ_PrepareShrineBattle();
    EXPECT(FlagGet(FLAG_ASC_SHRINE_BATTLE));
    EXPECT(FlagGet(FLAG_ASC_IV_BATTLE));
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_SPECIES), SPECIES_IRON_VALIANT);
    // What a battle might change: experience, a held item, role growth, money.
    hp = GetMonData(mon, MON_DATA_EXP) + 5000;
    SetMonData(mon, MON_DATA_EXP, &hp);
    item = ITEM_LEFTOVERS;
    SetMonData(mon, MON_DATA_HELD_ITEM, &item);
    hp = 0x00777777;
    SetMonData(mon, MON_DATA_ASC_AFFINITY, &hp);
    SetMoney(&gSaveBlock1Ptr->money, 1);
    Ascension_RQ_EndShrineBattle();
    EXPECT_EQ(GetMonData(mon, MON_DATA_EXP), exp);
    EXPECT_EQ(GetMonData(mon, MON_DATA_HELD_ITEM), ITEM_NONE);
    EXPECT_EQ(GetMonData(mon, MON_DATA_ASC_AFFINITY), affinity);
    EXPECT_EQ(GetMonData(mon, MON_DATA_HP), GetMonData(mon, MON_DATA_MAX_HP));
    EXPECT_EQ(GetMoney(&gSaveBlock1Ptr->money), 14000);
    EXPECT(!FlagGet(FLAG_ASC_SHRINE_BATTLE));
    EXPECT(!FlagGet(FLAG_ASC_IV_BATTLE));
}

TEST("Shrine encounter: Iron Valiant's hits are a fixed share; it never falls")
{
    FlagSet(FLAG_ASC_SHRINE_BATTLE);
    gAscensionRQMode = 1;
    gBattlerPositions[0] = B_POSITION_PLAYER_LEFT;
    gBattlerPositions[1] = B_POSITION_OPPONENT_LEFT;
    gBattleMons[0].maxHP = 200;
    EXPECT_EQ(Ascension_RQ_ModifyDamage(1, 0, 999), 200 * ASC_SHRINE_HIT_PERCENT / 100);
    EXPECT_EQ(Ascension_RQ_ModifyDamage(1, 0, 1), 200 * ASC_SHRINE_HIT_PERCENT / 100);
    EXPECT_EQ(Ascension_RQ_ModifyDamage(0, 1, 999), 999);   // the player's hits land (it keeps 1 HP)
    gBattleMons[1].hp = 0;
    Ascension_RQ_ClampHp(1);
    EXPECT_EQ(gBattleMons[1].hp, 1);
    gBattleMons[0].hp = 0;
    Ascension_RQ_ClampHp(0);
    EXPECT_EQ(gBattleMons[0].hp, 0);   // only Iron Valiant is held up
    FlagClear(FLAG_ASC_SHRINE_BATTLE);
    EXPECT_EQ(Ascension_RQ_ModifyDamage(1, 0, 999), 999);   // no effect outside the encounter
    gAscensionRQMode = 0;
    EXPECT_EQ(Ascension_RQ_ModifyDamage(1, 0, 999), 999);
}

TEST("Relic quest: the boss has HP layers only in its own battle")
{
    EXPECT_EQ(Ascension_RQ_ScriptedHpLayers(), 1);
    FlagSet(FLAG_ASC_IV_BOSS_BATTLE);
    EXPECT_EQ(Ascension_RQ_ScriptedHpLayers(), ASC_BOSS_IV_LAYERS);
    FlagClear(FLAG_ASC_IV_BOSS_BATTLE);
    EXPECT_EQ(Ascension_RQ_ScriptedHpLayers(), 1);
}

TEST("Relic quest: Iron Valiant is unnamed in its battles (\"a wild Pokémon\")")
{
    u8 name[POKEMON_NAME_BUFFER_SIZE];
    static const u8 sExpected[] = _("Pokémon");
    Ascension_RQ_PrepareBossBattle();
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_SPECIES), SPECIES_IRON_VALIANT);
    GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_NICKNAME, name);
    EXPECT_EQ(StringCompare(name, sExpected), 0);
    EXPECT(Ascension_RQ_IronValiantBattle());   // battle_main.c skips marking it seen
    FlagClear(FLAG_ASC_IV_BOSS_BATTLE);
    FlagClear(FLAG_ASC_IV_BATTLE);
    gAscensionRQMode = 0;
}
