// Pokémon Ascension F037 (D051-5): debug give tools, from the R+START menu's "Give X…".
// - Find item: type part of a name (the naming screen), pick from the matches, get a stack of it
//   (a key item or Mega Stone: one).
// - Mega kit: a list of Mega Stones; picking one gives the Pokémon that uses it (or the first
//   stage of its line), Lv 50 and grown as if played (its talents and moves), holding the stone,
//   plus a spare stone in the bag.
// - Solarush kit (F044): the Day Care parents for the Rapidash x Zebstrika cross, or an eligible
//   (Spark Kindler) Rapidash and Zebstrika at Lv 49 with Rare Candies.
// - Gorochu kit (F045): Raichu at Lv 30 and 60, Alolan Raichu, Mega Raichu X, Pikachu, Fire Stones.
// - Talent grant kit (F050): Charmanders with and without Ember, an Egg that inherited Flare Blitz,
//   Flamethrower TMs and Rare Candies, to playtest direct grants.
#include "global.h"
#include "ascension_debug_give.h"
#include "ascension_moves.h"
#include "ascension_progression.h"
#include "ascension_solarush.h"
#include "daycare.h"
#include "debug.h"
#include "event_data.h"
#include "item.h"
#include "malloc.h"
#include "move.h"
#include "pokemon_storage_system.h"
#include "naming_screen.h"
#include "overworld.h"
#include "party_menu.h"
#include "pokedex.h"
#include "pokemon.h"
#include "random.h"
#include "script.h"
#include "script_menu.h"
#include "string_util.h"
#include "constants/characters.h"
#include "constants/form_change_types.h"
#include "constants/hold_effects.h"
#include "constants/items.h"
#include "constants/species.h"

#define FIND_MAX_MATCHES 60
#define MEGA_KIT_LEVEL   50
// List ids carry bit 15, so none can equal MULTI_B_PRESSED (127: Pinsir, Dire Hit; PR #49 review).
#define LIST_ID(value)   ((value) | 0x8000)
#define LIST_VALUE(id)   ((id) & 0x7FFF)

static EWRAM_DATA u8 sFindText[BOX_NAME_LENGTH + 1] = {0};
static EWRAM_DATA struct Pokemon sKitMon = {0};

// The list frees each entry's name when it closes (dynmultipush gives it heap copies), so push copies.
static void PushEntry(const u8 *name, s32 id)
{
    u8 *copy = Alloc(StringLength(name) + 1);
    if (copy == NULL)
        return;
    StringCopy(copy, name);
    MultichoiceDynamic_PushElement((struct ListMenuItem){.name = copy, .id = id});
}

static u32 FoldCase(u32 c)
{
    if (c >= CHAR_a && c <= CHAR_a + 25)
        return c - CHAR_a + CHAR_A;
    return c;
}

// TRUE if `text` contains `part`, ignoring case.
bool32 Ascension_DebugTextContains(const u8 *text, const u8 *part)
{
    u32 i, j;
    if (part[0] == EOS)
        return TRUE;
    for (i = 0; text[i] != EOS; i++)
    {
        for (j = 0; part[j] != EOS && text[i + j] != EOS && FoldCase(text[i + j]) == FoldCase(part[j]); j++)
            ;
        if (part[j] == EOS)
            return TRUE;
    }
    return FALSE;
}

// callnative, then waitstate: type the search text.
void Ascension_DebugFindItemAsk(struct ScriptContext *ctx)
{
    sFindText[0] = EOS;
    DoNamingScreen(NAMING_SCREEN_ASC_FIND, sFindText, 0, 0, 0, CB2_ReturnToFieldContinueScript);
}

// Push every item whose name contains the text onto the dynamic list; VAR_RESULT: how many.
void Ascension_DebugFindItemList(struct ScriptContext *ctx)
{
    u32 item, found = 0;
    for (item = 1; item < ITEMS_COUNT && found < FIND_MAX_MATCHES; item++)
    {
        const u8 *name = GetItemName(item);
        if (name == NULL || name[0] == EOS || !Ascension_DebugTextContains(name, sFindText))
            continue;
        PushEntry(name, LIST_ID(item));
        found++;
    }
    gSpecialVar_Result = found;
}

static u32 GiveCount(u32 item)
{
    if (GetItemImportance(item) || GetItemHoldEffect(item) == HOLD_EFFECT_MEGA_STONE)
        return 1;
    return 99;
}

// After the list: VAR_RESULT is the item chosen (or MULTI_B_PRESSED). Buffers its name and count
// into STR_VAR_1/2 for the message.
void Ascension_DebugFindItemGive(struct ScriptContext *ctx)
{
    u32 item = LIST_VALUE(gSpecialVar_Result), count;
    if (gSpecialVar_Result == MULTI_B_PRESSED || item == 0 || item >= ITEMS_COUNT)
    {
        gSpecialVar_Result = FALSE;
        return;
    }
    count = GiveCount(item);
    gSpecialVar_Result = AddBagItem(item, count);
    StringCopy(gStringVar1, GetItemName(item));
    ConvertIntToDecimalStringN(gStringVar2, count, STR_CONV_MODE_LEFT_ALIGN, 2);
}

// The Mega Stone a species uses, and the Mega form it becomes; returns the stone (ITEM_NONE if it
// has none). `which` picks among several (Charizard X and Y).
static u32 MegaStoneOf(u32 species, u32 which)
{
    const struct FormChange *changes = GetSpeciesFormChanges(species);
    u32 i, n = 0;
    if (changes == NULL)
        return ITEM_NONE;
    for (i = 0; changes[i].method != FORM_CHANGE_TERMINATOR; i++)
        if (changes[i].method == FORM_CHANGE_BATTLE_MEGA_EVOLUTION_ITEM && n++ == which)
            return changes[i].param1;
    return ITEM_NONE;
}

// Push one entry per Mega Stone (named by the stone, e.g. "Charizardite X"); the id packs the
// species and which stone. VAR_RESULT: how many.
void Ascension_DebugMegaList(struct ScriptContext *ctx)
{
    u32 species, which, found = 0;
    for (species = 1; species < NUM_SPECIES; species++)
    {
        // Battle-only forms share their base form's form changes: list each stone once, for the
        // Pokémon that holds it (PR #49 review).
        if (!IsSpeciesEnabled(species) || gSpeciesInfo[species].isMegaEvolution || gSpeciesInfo[species].isGigantamax
         || gSpeciesInfo[species].isPrimalReversion || gSpeciesInfo[species].isUltraBurst || gSpeciesInfo[species].isTeraForm)
            continue;
        for (which = 0; which < 4; which++)
        {
            u32 stone = MegaStoneOf(species, which);
            if (stone == ITEM_NONE)
                break;
            PushEntry(GetItemName(stone), LIST_ID(species | (which << 12)));
            found++;
        }
    }
    DebugPrintf("MEGA KIT: %d stones", found);
    gSpecialVar_Result = found;
}

static u32 FirstStage(u32 species)
{
    u32 guard;
    for (guard = 0; guard < 4; guard++)
    {
        u32 pre = GetSpeciesPreEvolution(species);
        if (pre == SPECIES_NONE)
            break;
        species = pre;
    }
    return species;
}

// After the list: VAR_0x8004 TRUE gives the first stage of the line instead. Gives the Pokémon
// (party, else the PC), grown to its level as if played, holding its stone, and a spare stone.
// STR_VAR_1: the Pokémon, STR_VAR_2: the stone.
void Ascension_DebugMegaGive(struct ScriptContext *ctx)
{
    u32 choice = LIST_VALUE(gSpecialVar_Result), species, stone, give;
    struct Pokemon *mon;
    if (gSpecialVar_Result == MULTI_B_PRESSED)
    {
        gSpecialVar_Result = FALSE;
        return;
    }
    species = choice & 0xFFF;
    stone = MegaStoneOf(species, choice >> 12);
    if (species >= NUM_SPECIES || stone == ITEM_NONE)
    {
        gSpecialVar_Result = FALSE;
        return;
    }
    give = gSpecialVar_0x8004 ? FirstStage(species) : species;
    mon = &sKitMon;
    ZeroMonData(mon);
    CreateMon(mon, give, MEGA_KIT_LEVEL, Random32(), OTID_STRUCT_PLAYER_ID);
    if (ASCENSION_MOVE_LIST)
        Ascension_SeasonMon(mon, FALSE);   // its talents and moves, as if played to this level
    SetMonData(mon, MON_DATA_HELD_ITEM, &stone);
    GiveCapturedMonToPlayer(mon);
    GetSetPokedexFlag(SpeciesToNationalPokedexNum(give), FLAG_SET_SEEN);
    GetSetPokedexFlag(SpeciesToNationalPokedexNum(give), FLAG_SET_CAUGHT);
    AddBagItem(stone, 1);
    if (!CheckBagHasItem(ITEM_MEGA_RING, 1))
        AddBagItem(ITEM_MEGA_RING, 1);   // F039: the Key Stone, to Mega Evolve it in battle (D059)
    StringCopy(gStringVar1, GetSpeciesName(give));
    StringCopy(gStringVar2, GetItemName(stone));
    gSpecialVar_Result = TRUE;
}

// Pokémon Ascension F044: the Solarush kit. VAR_0x8004 FALSE: a female and a male Rapidash and
// Zebstrika at Lv 50 (deposit female Rapidash + male Zebstrika for Ponyta eggs, female Zebstrika +
// male Rapidash for Blitzle eggs). TRUE: a Spark Kindler Rapidash and Zebstrika at Lv 49, plus Rare
// Candies, to see the Lv 50 evolution into Solarush.
static bool32 GiveKitMon(u32 species, u32 level, u32 gender, bool32 kindler)
{
    struct Pokemon *mon = &sKitMon;
    u32 personality, guard;
    for (guard = 0; guard < 1000; guard++)
    {
        personality = Random32();
        if (GetGenderFromSpeciesAndPersonality(species, personality) == gender)
            break;
    }
    ZeroMonData(mon);
    CreateMon(mon, species, level, personality, OTID_STRUCT_PLAYER_ID);
    if (ASCENSION_MOVE_LIST)
        Ascension_SeasonMon(mon, FALSE);
    if (kindler)
        Ascension_GiveSparkKindler(mon);
    if (GiveCapturedMonToPlayer(mon) == MON_CANT_GIVE)
        return FALSE;
    GetSetPokedexFlag(SpeciesToNationalPokedexNum(species), FLAG_SET_SEEN);
    GetSetPokedexFlag(SpeciesToNationalPokedexNum(species), FLAG_SET_CAUGHT);
    return TRUE;
}

// gSpecialVar_Result: FALSE if the party and PC were full (some or all not given).
void Ascension_DebugSolarushKit(struct ScriptContext *ctx)
{
    bool32 ok = TRUE;
    if (gSpecialVar_0x8004)
    {
        ok &= GiveKitMon(SPECIES_RAPIDASH, 49, MON_FEMALE, TRUE);
        ok &= GiveKitMon(SPECIES_ZEBSTRIKA, 49, MON_MALE, TRUE);
        AddBagItem(ITEM_RARE_CANDY, 5);
    }
    else
    {
        ok &= GiveKitMon(SPECIES_RAPIDASH, 50, MON_FEMALE, FALSE);
        ok &= GiveKitMon(SPECIES_ZEBSTRIKA, 50, MON_MALE, FALSE);
        ok &= GiveKitMon(SPECIES_RAPIDASH, 50, MON_MALE, FALSE);
        ok &= GiveKitMon(SPECIES_ZEBSTRIKA, 50, MON_FEMALE, FALSE);
    }
    gSpecialVar_Result = ok;
}

// Pokémon Ascension F045 (D092): the Gorochu kit, for a disposable campaign-save playtest of the
// Bag's Fire Stone evolution. Eligible: a Kantonian Raichu at Lv 30 and one at Lv 60 (grown as if
// played, so their talent lines are where a played Raichu's would be). Ineligible: an Alolan Raichu,
// a Mega Raichu X (as a stabilised Mega would be, D059) and a Pikachu. Bag: 3 Fire Stones, a Thunder
// Stone (Pikachu's route) and Raichunite X (the Raichu Mega path). A full party sends the rest to the PC.
void Ascension_DebugGorochuKit(struct ScriptContext *ctx)
{
    static const u16 sKit[][2] = {
        {SPECIES_RAICHU, 30}, {SPECIES_RAICHU, 60}, {SPECIES_RAICHU_ALOLA, 30},
        {SPECIES_RAICHU_MEGA_X, 50}, {SPECIES_PIKACHU, 25},
    };
    u32 i;
    for (i = 0; i < ARRAY_COUNT(sKit); i++)
        GiveKitMon(sKit[i][0], sKit[i][1], Random() & 1 ? MON_MALE : MON_FEMALE, FALSE);
    AddBagItem(ITEM_FIRE_STONE, 3);
    AddBagItem(ITEM_THUNDER_STONE, 1);
    AddBagItem(ITEM_RAICHUNITE_X, 1);
    AddBagItem(ITEM_TM_RAIN_DANCE, 1);   // F046: teach Raichu, then evolve: the TM move steps aside
}

// Pokémon Ascension F050 (D098): the talent grant kit. Charmander Lv 10 (it learned Ember at Lv 4)
// and Lv 2 (no Ember yet), to teach Flamethrower with and without Ember; a Charmander Egg that
// inherited Flare Blitz (a Lv 40 fork option: it hatches on that path, Ember and Flamethrower
// skipped, the fork committed); 3 Flamethrower TMs and 30 Rare Candies (to evolve after a grant).
void Ascension_DebugTalentGrantKit(struct ScriptContext *ctx)
{
    u16 move = MOVE_FLARE_BLITZ;
    struct Pokemon *mon = &sKitMon;
    bool32 ok = GiveKitMon(SPECIES_CHARMANDER, 10, Random() & 1 ? MON_MALE : MON_FEMALE, FALSE);
    ok &= GiveKitMon(SPECIES_CHARMANDER, 2, Random() & 1 ? MON_MALE : MON_FEMALE, FALSE);
    ZeroMonData(mon);
    CreateEgg(mon, SPECIES_CHARMANDER, FALSE);
    SetMonData(mon, MON_DATA_MOVE2, &move);   // what the Day Care leaves for an inherited egg move
    Ascension_GrantInheritedEggMoves(mon);
    ok &= GiveCapturedMonToPlayer(mon) != MON_CANT_GIVE;
    AddBagItem(ITEM_TM_FLAMETHROWER, 3);
    AddBagItem(ITEM_RARE_CANDY, 30);
    gSpecialVar_Result = ok;
}

// Pokémon Ascension F063 (owner request): "Find egg…", the Find item search for Eggs. Type part of
// a name, pick the Pokémon (only those that hatch from an Egg: no pre-evolution, no battle-only
// form), then its ability (hidden ability marked "(H)") and up to four of its egg moves, one at a
// time. The Egg gets the moves as the Day Care would leave inherited ones, so it hatches on the
// talent path those moves sit on.
#define EGG_DONE_ID LIST_ID(0x7FFF)
#define EGG_SPARK_KINDLER NUM_ABILITY_SLOTS   // ability choice past the slots
static EWRAM_DATA u16 sEggSpecies = 0;
static EWRAM_DATA u8 sEggAbilityNum = 0;   // EGG_SPARK_KINDLER: the inherited Spark Kindler (F044)
static EWRAM_DATA u8 sEggMoveCount = 0;
static EWRAM_DATA u16 sEggMoves[MAX_MON_MOVES] = {0};

// One pass over every evolution marks the species something evolves into (GetSpeciesPreEvolution
// scans all species for each call: too slow for a whole list, the owner saw the game freeze).
static void MarkEvolutionTargets(u8 *isTarget)
{
    u32 i, j;
    memset(isTarget, 0, (NUM_SPECIES + 7) / 8);
    for (i = SPECIES_BULBASAUR; i < NUM_SPECIES; i++)
    {
        const struct Evolution *evolutions;
        if (!IsSpeciesEnabled(i) || (evolutions = GetSpeciesEvolutions(i)) == NULL)
            continue;
        for (j = 0; evolutions[j].method != EVOLUTIONS_END; j++)
        {
            u32 target = SanitizeSpeciesId(evolutions[j].targetSpecies);
            if (IsSpeciesEnabled(target))
                isTarget[target / 8] |= 1 << (target % 8);
        }
    }
}

static bool32 HatchesFromEgg(u32 species, const u8 *isTarget)
{
    const struct SpeciesInfo *info = &gSpeciesInfo[species];
    if (!IsSpeciesEnabled(species) || (isTarget[species / 8] & (1 << (species % 8))))
        return FALSE;
    return !(info->isMegaEvolution || info->isGigantamax || info->isPrimalReversion || info->isUltraBurst
          || info->isTeraForm || info->isTotem);
}

// A regional form's name with its region's letter ("Vulpix A"), so the two Vulpix tell apart.
static void EggSpeciesLabel(u8 *dest, u32 species)
{
    const struct SpeciesInfo *info = &gSpeciesInfo[species];
    u8 *end = StringCopy(dest, GetSpeciesName(species));
    if (info->isAlolanForm)
        StringCopy(end, COMPOUND_STRING(" A"));
    else if (info->isGalarianForm)
        StringCopy(end, COMPOUND_STRING(" G"));
    else if (info->isHisuianForm)
        StringCopy(end, COMPOUND_STRING(" H"));
    else if (info->isPaldeanForm)
        StringCopy(end, COMPOUND_STRING(" P"));
}

void Ascension_DebugSetFindText(const u8 *text)
{
    StringCopyN(sFindText, text, BOX_NAME_LENGTH);
    sFindText[BOX_NAME_LENGTH] = EOS;
}

// callnative, then waitstate: type part of the Pokémon's name.
void Ascension_DebugFindEggAsk(struct ScriptContext *ctx)
{
    sFindText[0] = EOS;
    DoNamingScreen(NAMING_SCREEN_ASC_FIND_EGG, sFindText, 0, 0, 0, CB2_ReturnToFieldContinueScript);
}

// After the search text: push every Egg Pokémon whose name contains it. VAR_RESULT: how many.
// The game froze for seconds (owner playtest 2026-12-18): each species looked up its pre-evolution
// by scanning every species; now one pass marks them all. Forms that share a label
// (Ogerpon's masks, Vivillon's patterns) are listed once, as the first form; regional forms keep
// their letter ("Ponyta G").
void Ascension_DebugEggSpeciesList(struct ScriptContext *ctx)
{
    u32 species, k, found = 0;
    u8 label[POKEMON_NAME_LENGTH + 4];
    u8 other[POKEMON_NAME_LENGTH + 4];
    u16 listed[FIND_MAX_MATCHES];
    u8 *isTarget = Alloc((NUM_SPECIES + 7) / 8);
    if (isTarget == NULL)
    {
        gSpecialVar_Result = 0;
        return;
    }
    MarkEvolutionTargets(isTarget);
    for (species = 1; species < NUM_SPECIES && found < FIND_MAX_MATCHES; species++)
    {
        bool32 repeat = FALSE;
        if (!IsSpeciesEnabled(species) || !Ascension_DebugTextContains(GetSpeciesName(species), sFindText)
         || !HatchesFromEgg(species, isTarget))
            continue;
        EggSpeciesLabel(label, species);
        for (k = 0; k < found && !repeat; k++)
        {
            EggSpeciesLabel(other, listed[k]);
            repeat = (StringCompare(label, other) == 0);
        }
        if (repeat)
            continue;
        listed[found++] = species;
        PushEntry(label, LIST_ID(species));
    }
    Free(isTarget);
    gSpecialVar_Result = found;
}

// After the species list: VAR_RESULT FALSE if cancelled. Starts a fresh Egg choice.
void Ascension_DebugEggPickSpecies(struct ScriptContext *ctx)
{
    u32 species = LIST_VALUE(gSpecialVar_Result);
    if (gSpecialVar_Result == MULTI_B_PRESSED || species == SPECIES_NONE || species >= NUM_SPECIES)
    {
        gSpecialVar_Result = FALSE;
        return;
    }
    sEggSpecies = species;
    sEggAbilityNum = 0;
    sEggMoveCount = 0;
    EggSpeciesLabel(gStringVar1, species);
    gSpecialVar_Result = TRUE;
}

// Push the species' abilities, each once (a slot repeating an earlier one is left out). VAR_RESULT:
// how many. Talent-tree Pokémon included: a hatched Pokémon starts with its inherited ability (F066).
void Ascension_DebugEggAbilityList(struct ScriptContext *ctx)
{
    u32 slot, k, found = 0;
    u8 label[ABILITY_NAME_LENGTH + 6];
    gSpecialVar_Result = 0;
    for (slot = 0; slot < NUM_ABILITY_SLOTS; slot++)
    {
        enum Ability ability = gSpeciesInfo[sEggSpecies].abilities[slot];
        bool32 repeat = FALSE;
        if (ability == ABILITY_NONE)
            continue;
        for (k = 0; k < slot; k++)
            repeat |= (gSpeciesInfo[sEggSpecies].abilities[k] == ability);
        if (repeat)
            continue;
        StringCopy(label, gAbilitiesInfo[ability].name);
        if (slot == NUM_ABILITY_SLOTS - 1)
            StringAppend(label, COMPOUND_STRING(" (H)"));
        PushEntry(label, LIST_ID(slot));
        found++;
    }
    // F044: Ponyta and Blitzle lines can inherit Spark Kindler from the Day Care cross (owner
    // playtest 2026-12-18: needed to test the Solarush path), as Battle Lab offers it.
    if (Ascension_IsSparkKindlerSpecies(sEggSpecies) && gSpeciesInfo[sEggSpecies].abilities[0] != ABILITY_SPARK_KINDLER)
    {
        PushEntry(gAbilitiesInfo[ABILITY_SPARK_KINDLER].name, LIST_ID(EGG_SPARK_KINDLER));
        found++;
    }
    gSpecialVar_Result = found;
}

void Ascension_DebugEggPickAbility(struct ScriptContext *ctx)
{
    if (gSpecialVar_Result == MULTI_B_PRESSED || LIST_VALUE(gSpecialVar_Result) > EGG_SPARK_KINDLER)
    {
        gSpecialVar_Result = FALSE;
        return;
    }
    sEggAbilityNum = LIST_VALUE(gSpecialVar_Result);
    gSpecialVar_Result = TRUE;
}

static bool32 EggMoveChosen(u32 move)
{
    u32 i;
    for (i = 0; i < sEggMoveCount; i++)
        if (sEggMoves[i] == move)
            return TRUE;
    return FALSE;
}

// "Done" and every egg move not yet chosen; VAR_RESULT 0 when there is nothing left to choose
// (no egg moves, or four chosen). STR_VAR_2: how many chosen so far.
void Ascension_DebugEggMoveList(struct ScriptContext *ctx)
{
    const u16 *moves = GetSpeciesEggMoves(sEggSpecies);
    u32 i, found = 0;
    ConvertIntToDecimalStringN(gStringVar2, sEggMoveCount, STR_CONV_MODE_LEFT_ALIGN, 1);
    if (sEggMoveCount >= MAX_MON_MOVES)
    {
        gSpecialVar_Result = 0;
        return;
    }
    for (i = 0; moves[i] != MOVE_UNAVAILABLE; i++)
    {
        if (EggMoveChosen(moves[i]))
            continue;
        if (found == 0)
            PushEntry(COMPOUND_STRING("Done"), EGG_DONE_ID);
        PushEntry(GetMoveName(moves[i]), LIST_ID(moves[i]));
        found++;
    }
    gSpecialVar_Result = found;
}

// After the move list: VAR_RESULT TRUE if a move was added (ask again), FALSE when done (Done or B).
void Ascension_DebugEggPickMove(struct ScriptContext *ctx)
{
    u32 move = LIST_VALUE(gSpecialVar_Result);
    if (gSpecialVar_Result == MULTI_B_PRESSED || gSpecialVar_Result == EGG_DONE_ID
     || move == MOVE_NONE || move >= MOVES_COUNT || sEggMoveCount >= MAX_MON_MOVES)
    {
        gSpecialVar_Result = FALSE;
        return;
    }
    sEggMoves[sEggMoveCount++] = move;
    gSpecialVar_Result = TRUE;
}

// Gives the Egg (party, else the PC). VAR_RESULT FALSE if there was no room. STR_VAR_1: the
// Pokémon, STR_VAR_2: the ability it hatches with, STR_VAR_3: how many egg moves.
void Ascension_DebugEggGive(struct ScriptContext *ctx)
{
    struct Pokemon *mon = &sKitMon;
    u32 i, abilityNum = (sEggAbilityNum == EGG_SPARK_KINDLER) ? 0 : sEggAbilityNum;
    u32 sparkKindler = (sEggAbilityNum == EGG_SPARK_KINDLER);
    ZeroMonData(mon);
    CreateEgg(mon, sEggSpecies, TRUE);
    SetMonData(mon, MON_DATA_ABILITY_NUM, &abilityNum);
    SetMonData(mon, MON_DATA_ASC_SPARK_KINDLER, &sparkKindler);
    for (i = 0; i < sEggMoveCount; i++)   // as the Day Care leaves inherited egg moves
        if (GiveMoveToMon(mon, sEggMoves[i]) == MON_HAS_MAX_MOVES)
            DeleteFirstMoveAndGiveMoveToMon(mon, sEggMoves[i]);
    Ascension_GrantInheritedEggMoves(mon);
    EggSpeciesLabel(gStringVar1, sEggSpecies);
    StringCopy(gStringVar2, gAbilitiesInfo[GetMonAbility(mon)].name);
    ConvertIntToDecimalStringN(gStringVar3, sEggMoveCount, STR_CONV_MODE_LEFT_ALIGN, 1);
    gSpecialVar_Result = GiveCapturedMonToPlayer(mon) != MON_CANT_GIVE;
}

// Pokémon Ascension F063 (owner question): "Role points…" under Party > Edit Pokemon, to reach a
// talent node's role gate without battling. The list shows each role's points; picking one steps it
// to the next gate (0, 40, 100, 180, 255, then back to 0). The three roles share at most 510 points.
// VAR_0x8004: the party slot (ChoosePartyMon).
#define ROLE_DONE_ID LIST_ID(0x7FFF)
void Ascension_DebugRoleList(struct ScriptContext *ctx)
{
    u32 role, packed;
    u8 label[24];
    gSpecialVar_Result = FALSE;
    if (gSpecialVar_0x8004 >= PARTY_SIZE || GetMonData(&gParties[B_TRAINER_PLAYER][gSpecialVar_0x8004], MON_DATA_SPECIES) == SPECIES_NONE)
        return;
    packed = GetMonData(&gParties[B_TRAINER_PLAYER][gSpecialVar_0x8004], MON_DATA_ASC_AFFINITY);
    for (role = 0; role < ASC_ROLE_COUNT; role++)
    {
        u8 *end = StringCopy(label, gAscRoleNames[role]);
        *end++ = CHAR_SPACE;
        ConvertIntToDecimalStringN(end, Ascension_AffinityOf(packed, role), STR_CONV_MODE_LEFT_ALIGN, 3);
        PushEntry(label, LIST_ID(role));
    }
    PushEntry(COMPOUND_STRING("Done"), ROLE_DONE_ID);
    GetMonNickname(&gParties[B_TRAINER_PLAYER][gSpecialVar_0x8004], gStringVar1);
    gSpecialVar_Result = TRUE;
}

static EWRAM_DATA struct AscGate sDebugRoleBefore = {0};   // F067: the gate before the last step
static EWRAM_DATA u32 sDebugRoleIter = 0;
static EWRAM_DATA bool8 sDebugRoleAbilityShown = FALSE;

// F067: after a step, VAR_RESULT TRUE with gStringVar4 = the next move (or ability) it opened, as a
// level-up says it; FALSE when there is no more. A branch point takes the play-style option.
void Ascension_DebugRoleGrowth(struct ScriptContext *ctx)
{
    struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][gSpecialVar_0x8004 < PARTY_SIZE ? gSpecialVar_0x8004 : 0];
    struct TalentGrowth growth;
    u32 option = 0;
    u16 ability;
    gSpecialVar_Result = FALSE;
    if (gSpecialVar_0x8004 >= PARTY_SIZE || !Ascension_UsesTalentTree(mon))
        return;
    GetMonNickname(mon, gStringVar1);
    if (Ascension_NextAffinityGrowth(mon, &sDebugRoleBefore, &sDebugRoleIter, &growth))
    {
        if (growth.count > 1)
        {
            option = Ascension_RoleGrowthOption(mon, &growth) % growth.count;
            if (growth.source < MAX_BATTLE_MOVES)
                Ascension_SetTalentChoice(mon, growth.source, option);
        }
        Ascension_RefreshMoveCache(mon);
        StringCopy(gStringVar2, GetMoveName(growth.options[option]));
        StringCopy(gStringVar3, GetMoveName(growth.from));
        StringExpandPlaceholders(gStringVar4, growth.from != MOVE_NONE ? COMPOUND_STRING("{STR_VAR_1}'s {STR_VAR_3}\ngrew into {STR_VAR_2}!")
                                                                     : COMPOUND_STRING("{STR_VAR_1} learned\n{STR_VAR_2}!"));
        if (growth.count > 1)
            StringAppend(gStringVar4, COMPOUND_STRING("\p(Branch point: play style picked.)"));
        gSpecialVar_Result = TRUE;
        return;
    }
    ability = Ascension_TalentAbility(mon);
    if (!sDebugRoleAbilityShown && ability != ABILITY_NONE && Ascension_AffinityNoFall(mon, &sDebugRoleBefore)
     && ability != Ascension_TalentAbilityAt(mon, &sDebugRoleBefore))
    {
        sDebugRoleAbilityShown = TRUE;
        StringCopy(gStringVar2, gAbilitiesInfo[ability].name);
        StringExpandPlaceholders(gStringVar4, COMPOUND_STRING("{STR_VAR_1}'s ability\nbecame {STR_VAR_2}!"));
        gSpecialVar_Result = TRUE;
    }
}

// After the list: VAR_RESULT TRUE if a role was stepped (show the list again), FALSE when done.
void Ascension_DebugRoleStep(struct ScriptContext *ctx)
{
    static const u8 sGates[] = {0, 40, 100, 180, ASC_AFFINITY_ROLE_MAX};
    struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][gSpecialVar_0x8004];
    u32 role = LIST_VALUE(gSpecialVar_Result), packed, value, others, next, i;
    if (gSpecialVar_Result == MULTI_B_PRESSED || gSpecialVar_Result == ROLE_DONE_ID || role >= ASC_ROLE_COUNT
     || gSpecialVar_0x8004 >= PARTY_SIZE)
    {
        gSpecialVar_Result = FALSE;
        return;
    }
    Ascension_MonGate(mon, &sDebugRoleBefore);
    sDebugRoleIter = 0;
    sDebugRoleAbilityShown = FALSE;
    packed = GetMonData(mon, MON_DATA_ASC_AFFINITY);
    value = Ascension_AffinityOf(packed, role);
    others = 0;
    for (i = 0; i < ASC_ROLE_COUNT; i++)
        if (i != role)
            others += Ascension_AffinityOf(packed, i);
    next = 0;
    for (i = 0; i < ARRAY_COUNT(sGates); i++)
    {
        if (sGates[i] > value)
        {
            next = sGates[i];
            break;
        }
    }
    if (next + others > ASC_AFFINITY_TOTAL_MAX)
        next = (value + others < ASC_AFFINITY_TOTAL_MAX) ? ASC_AFFINITY_TOTAL_MAX - others : 0;
    packed = (packed & ~(0xFFu << (8 * role))) | (next << (8 * role));
    SetMonData(mon, MON_DATA_ASC_AFFINITY, &packed);
    gSpecialVar_Result = TRUE;
}
