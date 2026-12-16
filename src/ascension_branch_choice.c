// Pokémon Ascension F061 (D113-12b, owner playtest D112-12b): the branch choice screen. At a talent
// branch point (a node with more than one option) the player picks from one menu instead of a
// "Grow into X?" yes/no per option. Left: the options, the play-style suggestion marked. Right: the
// highlighted option against the move it replaces (type, kind, power, accuracy, energy cost), better
// numbers in green and worse in red. Below: the move's description. A chooses; there is no cancel
// (a branch point always grows). Opened from battle level-ups, Rare Candy and evolution.
#include "global.h"
#include "ascension_branch_choice.h"
#include "ascension_moves.h"
#include "battle_lab.h"
#include "battle_main.h"
#include "bg.h"
#include "gpu_regs.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "move.h"
#include "palette.h"
#include "pokemon.h"
#include "pokemon_icon.h"
#include "party_menu.h"
#include "scanline_effect.h"
#include "sound.h"
#include "sprite.h"
#include "string_util.h"
#include "strings.h"
#include "task.h"
#include "text.h"
#include "text_window.h"
#include "window.h"
#include "constants/characters.h"
#include "constants/rgb.h"
#include "constants/songs.h"

enum { WIN_HEAD, WIN_LIST, WIN_COMPARE, WIN_DESC, WIN_COUNT };
#define FRAME_TILE 0x3C0
#define FRAME_PAL  14
#define TEXT_PAL   15
#define LIST_ROW_H 16
#define CMP_ROW_H  10
#define CMP_LABEL_X 0
#define CMP_NOW_X  37
#define CMP_NEW_X_BOTH 79   // with a NOW column; alone, NEW takes the NOW column

struct BranchChoice
{
    MainCallback exit;
    struct Pokemon *mon;
    struct TalentGrowth growth;
    u8 cursor;
    u8 suggested;
    u8 iconSprite;
};

static EWRAM_DATA struct BranchChoice *sChoice = NULL;
EWRAM_DATA u8 gAscBranchChoiceResult = 0;

static const struct BgTemplate sBgTemplates[] =
{
    {.bg = 0, .charBaseIndex = 0, .mapBaseIndex = 31, .screenSize = 0, .paletteMode = 0, .priority = 0, .baseTile = 0},
};

// Frames take a tile round each window: head rows 1-2, list and comparison rows 5-12, the
// description rows 15-18.
static const struct WindowTemplate sWindowTemplates[] =
{
    [WIN_HEAD]    = {.bg = 0, .tilemapLeft = 1,  .tilemapTop = 1,  .width = 28, .height = 2, .paletteNum = TEXT_PAL, .baseBlock = 1},
    [WIN_LIST]    = {.bg = 0, .tilemapLeft = 1,  .tilemapTop = 5,  .width = 11, .height = 8, .paletteNum = TEXT_PAL, .baseBlock = 57},
    [WIN_COMPARE] = {.bg = 0, .tilemapLeft = 14, .tilemapTop = 5,  .width = 15, .height = 8, .paletteNum = TEXT_PAL, .baseBlock = 145},
    [WIN_DESC]    = {.bg = 0, .tilemapLeft = 1,  .tilemapTop = 15, .width = 28, .height = 4, .paletteNum = TEXT_PAL, .baseBlock = 265},
    DUMMY_WIN_TEMPLATE,
};

static const u16 sBackdrop = RGB(3, 5, 9);
// Standard menu palette: 1 white, 2 dark grey, 3 light grey, 4 red, 6 green, 8 blue. A transparent
// background: the small font's close rows never cut into each other.
static const u8 sColorNormal[3] = {TEXT_COLOR_TRANSPARENT, TEXT_COLOR_DARK_GRAY, TEXT_COLOR_LIGHT_GRAY};
static const u8 sColorLabel[3]  = {TEXT_COLOR_TRANSPARENT, TEXT_COLOR_BLUE, TEXT_COLOR_LIGHT_BLUE};
static const u8 sColorBetter[3] = {TEXT_COLOR_TRANSPARENT, TEXT_COLOR_GREEN, TEXT_COLOR_LIGHT_GREEN};
static const u8 sColorWorse[3]  = {TEXT_COLOR_TRANSPARENT, TEXT_COLOR_RED, TEXT_COLOR_LIGHT_RED};

static const u8 *const sKindNames[] =
{
    [DAMAGE_CATEGORY_PHYSICAL] = COMPOUND_STRING("Phys."),
    [DAMAGE_CATEGORY_SPECIAL]  = COMPOUND_STRING("Spec."),
    [DAMAGE_CATEGORY_STATUS]   = COMPOUND_STRING("Status"),
};

static u16 CursorMove(void)
{
    return sChoice->growth.options[sChoice->cursor];
}

static void DrawHead(void)
{
    FillWindowPixelBuffer(WIN_HEAD, PIXEL_FILL(1));
    GetMonNickname(sChoice->mon, gStringVar1);
    if (sChoice->growth.from != MOVE_NONE)
    {
        StringCopy(gStringVar2, GetMoveName(sChoice->growth.from));
        StringExpandPlaceholders(gStringVar4, COMPOUND_STRING("{STR_VAR_1}'s {STR_VAR_2} can grow into:"));
    }
    else
    {
        StringExpandPlaceholders(gStringVar4, COMPOUND_STRING("{STR_VAR_1}'s talent can grow into:"));
    }
    AddTextPrinterParameterized3(WIN_HEAD, FONT_NORMAL, 26, 0, sColorNormal, TEXT_SKIP_DRAW, gStringVar4);
    PutWindowTilemap(WIN_HEAD);
    CopyWindowToVram(WIN_HEAD, COPYWIN_FULL);
}

static void DrawList(void)
{
    u32 i;
    FillWindowPixelBuffer(WIN_LIST, PIXEL_FILL(1));
    for (i = 0; i < sChoice->growth.count; i++)
    {
        u32 y = i * LIST_ROW_H;
        if (i == sChoice->cursor)
            AddTextPrinterParameterized3(WIN_LIST, FONT_NORMAL, 0, y, sColorNormal, TEXT_SKIP_DRAW, gText_SelectorArrow2);
        AddTextPrinterParameterized3(WIN_LIST, FONT_NARROW, 8, y, sColorNormal, TEXT_SKIP_DRAW, GetMoveName(sChoice->growth.options[i]));
        if (i == sChoice->suggested)   // the play-style suggestion (F027, D087)
            AddTextPrinterParameterized3(WIN_LIST, FONT_SMALL, 78, y + 2, sColorBetter, TEXT_SKIP_DRAW, COMPOUND_STRING("{STAR}"));
    }
    // The key, below the options (a fourth option takes its place).
    if (sChoice->suggested < sChoice->growth.count && sChoice->growth.count < 4)
        AddTextPrinterParameterized3(WIN_LIST, FONT_SMALL, 2, 52, sColorBetter, TEXT_SKIP_DRAW, COMPOUND_STRING("{STAR} suits its style"));
    PutWindowTilemap(WIN_LIST);
    CopyWindowToVram(WIN_LIST, COPYWIN_FULL);
}

static void PrintNumber(u32 x, u32 y, u32 value, bool32 none, const u8 *color)
{
    u8 *s = gStringVar1;
    if (none)
        StringCopy(s, COMPOUND_STRING("-"));
    else
        ConvertIntToDecimalStringN(s, value, STR_CONV_MODE_LEFT_ALIGN, 3);
    AddTextPrinterParameterized3(WIN_COMPARE, FONT_SMALL, x, y, color, TEXT_SKIP_DRAW, gStringVar1);
}

// higherIsBetter: power, accuracy. Energy cost: lower is better.
static const u8 *CompareColor(u32 now, u32 next, bool32 higherIsBetter)
{
    if (now == next)
        return sColorNormal;
    return ((next > now) == higherIsBetter) ? sColorBetter : sColorWorse;
}

static u32 MovePowerShown(u16 move)
{
    return GetMoveCategory(move) == DAMAGE_CATEGORY_STATUS ? 0 : GetMovePower(move);
}

static u32 EnergyPercent(u16 move)
{
    return BattleLab_EnergyCost(move, 100);
}

static void DrawCompare(void)
{
    u16 now = sChoice->growth.from, next = CursorMove();
    bool32 hasNow = (now != MOVE_NONE);
    u32 y = 0, row, newX = hasNow ? CMP_NEW_X_BOTH : CMP_NOW_X;
    FillWindowPixelBuffer(WIN_COMPARE, PIXEL_FILL(1));
    if (hasNow)
        AddTextPrinterParameterized3(WIN_COMPARE, FONT_SMALL, CMP_NOW_X, y, sColorLabel, TEXT_SKIP_DRAW, COMPOUND_STRING("NOW"));
    AddTextPrinterParameterized3(WIN_COMPARE, FONT_SMALL, newX, y, sColorLabel, TEXT_SKIP_DRAW, COMPOUND_STRING("NEW"));
    for (row = 0; row < 5; row++)
    {
        static const u8 *const labels[] =
        {
            COMPOUND_STRING("TYPE"), COMPOUND_STRING("KIND"), COMPOUND_STRING("POWER"), COMPOUND_STRING("ACC."), COMPOUND_STRING("ENERGY"),
        };
        y = (row + 1) * CMP_ROW_H + 2;
        AddTextPrinterParameterized3(WIN_COMPARE, FONT_SMALL, CMP_LABEL_X, y, sColorLabel, TEXT_SKIP_DRAW, labels[row]);
        switch (row)
        {
        case 0:
            if (hasNow)
                AddTextPrinterParameterized3(WIN_COMPARE, FONT_SMALL, CMP_NOW_X, y, sColorNormal, TEXT_SKIP_DRAW, gTypesInfo[GetMoveType(now)].name);
            AddTextPrinterParameterized3(WIN_COMPARE, FONT_SMALL, newX, y, sColorNormal, TEXT_SKIP_DRAW, gTypesInfo[GetMoveType(next)].name);
            break;
        case 1:
            if (hasNow)
                AddTextPrinterParameterized3(WIN_COMPARE, FONT_SMALL, CMP_NOW_X, y, sColorNormal, TEXT_SKIP_DRAW, sKindNames[GetMoveCategory(now)]);
            AddTextPrinterParameterized3(WIN_COMPARE, FONT_SMALL, newX, y, sColorNormal, TEXT_SKIP_DRAW, sKindNames[GetMoveCategory(next)]);
            break;
        case 2:
        {
            u32 a = hasNow ? MovePowerShown(now) : 0, b = MovePowerShown(next);
            if (hasNow)
                PrintNumber(CMP_NOW_X, y, a, a <= 1, sColorNormal);
            PrintNumber(newX, y, b, b <= 1, hasNow && a > 1 && b > 1 ? CompareColor(a, b, TRUE) : sColorNormal);
            break;
        }
        case 3:
        {
            // Accuracy 0 never misses: shown as "-" and counted as 101.
            u32 a = hasNow ? GetMoveAccuracy(now) : 0, b = GetMoveAccuracy(next);
            if (hasNow)
                PrintNumber(CMP_NOW_X, y, a, a == 0, sColorNormal);
            PrintNumber(newX, y, b, b == 0, hasNow ? CompareColor(a ? a : 101, b ? b : 101, TRUE) : sColorNormal);
            break;
        }
        case 4:
        {
            u32 a = hasNow ? EnergyPercent(now) : 0, b = EnergyPercent(next);
            u8 *s;
            if (hasNow)
            {
                s = ConvertIntToDecimalStringN(gStringVar1, a, STR_CONV_MODE_LEFT_ALIGN, 3);
                StringCopy(s, COMPOUND_STRING("%"));
                AddTextPrinterParameterized3(WIN_COMPARE, FONT_SMALL, CMP_NOW_X, y, sColorNormal, TEXT_SKIP_DRAW, gStringVar1);
            }
            s = ConvertIntToDecimalStringN(gStringVar1, b, STR_CONV_MODE_LEFT_ALIGN, 3);
            StringCopy(s, COMPOUND_STRING("%"));
            AddTextPrinterParameterized3(WIN_COMPARE, FONT_SMALL, newX, y, hasNow ? CompareColor(a, b, FALSE) : sColorNormal, TEXT_SKIP_DRAW, gStringVar1);
            break;
        }
        }
    }
    PutWindowTilemap(WIN_COMPARE);
    CopyWindowToVram(WIN_COMPARE, COPYWIN_FULL);
}

static void DrawDesc(void)
{
    const u8 *desc = GetMoveDescription(CursorMove());
    u32 lines = 1;
    const u8 *p;
    FillWindowPixelBuffer(WIN_DESC, PIXEL_FILL(1));
    for (p = desc; *p != EOS; p++)
        if (*p == CHAR_NEWLINE)
            lines++;
    // Most descriptions are two lines (the normal font fills the box); a few longer ones use the small font.
    AddTextPrinterParameterized3(WIN_DESC, lines <= 2 ? FONT_NORMAL : FONT_SMALL, 2, 0, sColorNormal, TEXT_SKIP_DRAW, desc);
    PutWindowTilemap(WIN_DESC);
    CopyWindowToVram(WIN_DESC, COPYWIN_FULL);
}

static void Redraw(void)
{
    DrawList();
    DrawCompare();
    DrawDesc();
}

static void Task_BranchChoiceExit(u8 taskId)
{
    if (gPaletteFade.active)
        return;
    gAscBranchChoiceResult = sChoice->cursor;
    SetMainCallback2(sChoice->exit);
    FREE_AND_SET_NULL(sChoice);
    FreeAllWindowBuffers();
    DestroyTask(taskId);
}

static void Task_BranchChoiceInput(u8 taskId)
{
    u32 count = sChoice->growth.count;
    if (gPaletteFade.active)
        return;
    if (JOY_NEW(DPAD_UP) && count > 1)
    {
        PlaySE(SE_SELECT);
        sChoice->cursor = (sChoice->cursor + count - 1) % count;
        Redraw();
    }
    else if (JOY_NEW(DPAD_DOWN) && count > 1)
    {
        PlaySE(SE_SELECT);
        sChoice->cursor = (sChoice->cursor + 1) % count;
        Redraw();
    }
    else if (JOY_NEW(A_BUTTON))
    {
        PlaySE(SE_SELECT);
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
        gTasks[taskId].func = Task_BranchChoiceExit;
    }
}

static void VBlankCB_BranchChoice(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

static void CB2_BranchChoice(void)
{
    RunTasks();
    AnimateSprites();
    BuildOamBuffer();
    UpdatePaletteFade();
}

static void CB2_BranchChoiceInit(void)
{
    switch (gMain.state)
    {
    case 0:
        SetVBlankCallback(NULL);
        DmaClearLarge16(3, (void *)(VRAM), VRAM_SIZE, 0x1000);
        DmaClear32(3, OAM, OAM_SIZE);
        DmaClear16(3, PLTT, PLTT_SIZE);
        SetGpuReg(REG_OFFSET_DISPCNT, 0);
        ResetBgsAndClearDma3BusyFlags(0);
        InitBgsFromTemplates(0, sBgTemplates, ARRAY_COUNT(sBgTemplates));
        ChangeBgX(0, 0, BG_COORD_SET);
        ChangeBgY(0, 0, BG_COORD_SET);
        InitWindows(sWindowTemplates);
        DeactivateAllTextPrinters();
        ResetPaletteFade();
        ScanlineEffect_Stop();   // no ResetTasks: the caller's task (evolution scene) carries on afterwards
        ResetSpriteData();
        FreeAllSpritePalettes();
        gMain.state++;
        break;
    case 1:
        LoadPalette(&sBackdrop, BG_PLTT_ID(0), PLTT_SIZEOF(1));
        LoadUserWindowBorderGfx(WIN_HEAD, FRAME_TILE, BG_PLTT_ID(FRAME_PAL));
        LoadPalette(gStandardMenuPalette, BG_PLTT_ID(TEXT_PAL), PLTT_SIZE_4BPP);
        LoadMonIconPalettes();
        gMain.state++;
        break;
    case 2:
    {
        u32 i;
        for (i = 0; i < WIN_COUNT; i++)
            DrawStdFrameWithCustomTileAndPalette(i, FALSE, FRAME_TILE, FRAME_PAL);
        DrawHead();
        Redraw();
        sChoice->iconSprite = CreateMonIcon(GetMonData(sChoice->mon, MON_DATA_SPECIES), SpriteCB_MonIcon, 22, 14, 0,
                                            GetMonData(sChoice->mon, MON_DATA_PERSONALITY));
        if (sChoice->iconSprite < MAX_SPRITES)
            gSprites[sChoice->iconSprite].oam.priority = 0;   // over the window
        gMain.state++;
        break;
    }
    case 3:
        SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
        ShowBg(0);
        SetVBlankCallback(VBlankCB_BranchChoice);
        BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
        CreateTask(Task_BranchChoiceInput, 0);
        SetMainCallback2(CB2_BranchChoice);
        break;
    }
}

void Ascension_ShowBranchChoice(struct Pokemon *mon, const struct TalentGrowth *growth, u32 startOption, u32 suggested, MainCallback exitCallback)
{
    gAscBranchChoiceResult = startOption;
    sChoice = AllocZeroed(sizeof(*sChoice));
    if (sChoice == NULL || growth->count == 0)
    {
        FREE_AND_SET_NULL(sChoice);
        SetMainCallback2(exitCallback);
        return;
    }
    sChoice->exit = exitCallback;
    sChoice->mon = mon;
    sChoice->growth = *growth;
    sChoice->cursor = startOption < growth->count ? startOption : 0;
    sChoice->suggested = suggested;
    gMain.state = 0;
    SetMainCallback2(CB2_BranchChoiceInit);
}
