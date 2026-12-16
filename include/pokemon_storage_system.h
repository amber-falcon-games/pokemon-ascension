#ifndef GUARD_POKEMON_STORAGE_SYSTEM_H
#define GUARD_POKEMON_STORAGE_SYSTEM_H

// Pokémon Ascension: reduced from 14 (decision D011), then to 9 boxes' worth (270 places) shown as one
// scrolling list (F053, D099-3 / D100-5). The save keeps D011's 10-box layout: the 10th box's bytes are
// ascRetiredBox (emptied into free places on load), then F055's Move Core table in the same bytes.
#define TOTAL_BOXES_COUNT       9
#define ASC_SAVED_BOXES_COUNT   10
#define IN_BOX_ROWS             5 // Number of rows, 6 Pokémon per row
#define IN_BOX_COLUMNS          6 // Number of columns, 5 Pokémon per column
#define IN_BOX_COUNT            (IN_BOX_ROWS * IN_BOX_COLUMNS)
#define BOX_NAME_LENGTH         8
#define MAX_FUSION_STORAGE      4

// F053: the PC is one list of TOTAL_BOXES_COUNT * IN_BOX_COUNT places, IN_BOX_COLUMNS wide. The screen
// shows IN_BOX_ROWS rows starting at a "view" row; currentBox in the save holds that row.
#define ASC_PC_TOTAL_ROWS       (TOTAL_BOXES_COUNT * IN_BOX_ROWS)
#define ASC_PC_VIEW_COUNT       (ASC_PC_TOTAL_ROWS - IN_BOX_ROWS + 1)

/*
            COLUMNS
ROWS        0   1   2   3   4   5
            6   7   8   9   10  11
            12  13  14  15  16  17
            18  19  20  21  22  23
            24  25  26  27  28  29
*/

// Pokémon Ascension F055: Move Core progress, one entry per Pokémon that trained a Core (keyed by
// personality). The first entries share the old 10th box's bytes once that box is empty; the rest
// are appended at the end, so every field saved before F055 keeps its offset (see ascension_cores.c).
#define ASC_CORE_ENTRIES        (TOTAL_BOXES_COUNT * IN_BOX_COUNT + 6 + 2)   // the PC, the party, the Day Care
#define ASC_CORE_ENTRIES_HEAD   ((ASC_SAVED_BOXES_COUNT - TOTAL_BOXES_COUNT) * IN_BOX_COUNT * sizeof(struct BoxPokemon) / 16)
struct AscCoreEntry
{
    u32 personality;
    u32 bits[3];   // check 6 | mastered 50 | records 4 x (Core 6, uses 4)
};

struct PokemonStorage
{
    /*0x0000*/ u8 currentBox; // F053: the first row on screen (0 to ASC_PC_VIEW_COUNT - 1)
    /*0x0001*/ struct BoxPokemon boxes[TOTAL_BOXES_COUNT][IN_BOX_COUNT];
               union {
                   struct BoxPokemon ascRetiredBox[(ASC_SAVED_BOXES_COUNT - TOTAL_BOXES_COUNT) * IN_BOX_COUNT];
                   struct AscCoreEntry ascCores[ASC_CORE_ENTRIES_HEAD];   // F055, once FLAG_ASCENSION_F055_CORES is set
               };
    /*0x8344*/ u8 boxNames[ASC_SAVED_BOXES_COUNT][BOX_NAME_LENGTH + 1];
    /*0x83C2*/ u8 boxWallpapers[ASC_SAVED_BOXES_COUNT];
    /*0x8432*/ struct Pokemon fusions[MAX_FUSION_STORAGE];
               struct AscCoreEntry ascCoresTail[ASC_CORE_ENTRIES - ASC_CORE_ENTRIES_HEAD];   // F055: the rest of the table
};

extern struct PokemonStorage *gPokemonStoragePtr;

void DrawTextWindowAndBufferTiles(const u8 *string, void *dst, u8 zero1, u8 zero2, s32 bytesToBuffer);
u8 CountMonsInBox(u8 boxId);
s16 GetFirstFreeBoxSpot(u8 boxId);
u8 CountPartyAliveNonEggMonsExcept(u8 slotToIgnore);
u16 CountPartyAliveNonEggMons_IgnoreVar0x8004Slot(void);
u8 CountPartyMons(void);
u8 *StringCopyAndFillWithSpaces(u8 *dst, const u8 *src, u16 n);
void ShowPokemonStorageSystemPC(void);
void ResetPokemonStorageSystem(void);
s16 CompactPartySlots(void);
u8 StorageGetCurrentBox(void);
void StorageGetViewMonLocation(u8 viewPosition, u16 *boxId, u16 *boxPosition);
void StorageGetMonLocation(const struct BoxPokemon *mon, u16 *boxId, u16 *boxPosition);
u32 Ascension_PcRehomeRetiredBox(void);
u32 GetBoxMonDataAt(u8 boxId, u8 boxPosition, s32 request);
void SetBoxMonDataAt(u8 boxId, u8 boxPosition, s32 request, const void *value);
u32 GetCurrentBoxMonData(u8 boxPosition, s32 request);
void SetCurrentBoxMonData(u8 boxPosition, s32 request, const void *value);
u32 GetAndCopyBoxMonDataAt(u8 boxId, u8 boxPosition, s32 request, void *dst);
void SetBoxMonAt(u8 boxId, u8 boxPosition, struct BoxPokemon *src);
void ZeroBoxMonAt(u8 boxId, u8 boxPosition);
void BoxMonAtToMon(u8 boxId, u8 boxPosition, struct Pokemon *dst);
struct BoxPokemon *GetBoxedMonPtr(u8 boxId, u8 boxPosition);
u8 *GetBoxNamePtr(u8 boxId);
s16 AdvanceStorageMonIndex(struct BoxPokemon *boxMons, u8 currIndex, u8 maxIndex, u8 mode);
bool8 CheckFreePokemonStorageSpace(void);
bool32 CheckBoxMonSanityAt(u32 boxId, u32 boxPosition);
u32 CountStorageNonEggMons(void);
bool32 AnyStorageMonWithMove(enum Move move);

void ResetWaldaWallpaper(void);
void SetWaldaWallpaperLockedOrUnlocked(bool32 unlocked);
bool32 IsWaldaWallpaperUnlocked(void);
u32 GetWaldaWallpaperPatternId(void);
void SetWaldaWallpaperPatternId(u8 id);
u32 GetWaldaWallpaperIconId(void);
void SetWaldaWallpaperIconId(u8 id);
u16 *GetWaldaWallpaperColorsPtr(void);
void SetWaldaWallpaperColors(u16 color1, u16 color2);
u8 *GetWaldaPhrasePtr(void);
void SetWaldaPhrase(const u8 *src);
bool32 IsWaldaPhraseEmpty(void);

void ChooseMonFromStorage();
u32 CountPartyNonEggMons(void);
void RemoveSelectedPcMon(struct Pokemon *mon);

#endif // GUARD_POKEMON_STORAGE_SYSTEM_H
