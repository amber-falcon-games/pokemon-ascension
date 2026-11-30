// Pokémon Ascension F028 (D037, D039, D040): the TALENTS screen. Opened from TALENTS, next to
// SUMMARY in the party menu. Header: name, level, leaning and the three role bars. Grid: one
// column per role (Assault, Defence, Tactics), rows by tier (Lv 15 / 30 / 45 / 46+), every move
// and ability node in place; future nodes are "???" (D037-3). A details box explains the
// highlighted node: what it is and what it still needs (ability nodes read "Ab."). D-pad moves,
// L/R change Pokémon, B leaves.
#include "global.h"
#include "ascension_moves.h"
#include "ascension_progression.h"
#include "ascension_talent_screen.h"
#include "bg.h"
#include "gpu_regs.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "move.h"
#include "palette.h"
#include "party_menu.h"
#include "pokemon.h"
#include "pokemon_summary_screen.h"
#include "scanline_effect.h"
#include "sound.h"
#include "sprite.h"
#include "string_util.h"
#include "strings.h"
#include "task.h"
#include "text.h"
#include "text_window.h"
#include "window.h"
#include "constants/abilities.h"
#include "constants/characters.h"
#include "constants/rgb.h"
#include "constants/songs.h"

enum { WIN_HEAD, WIN_GRID, WIN_INFO, WIN_COUNT };
#define FRAME_TILE 0x3C0
#define FRAME_PAL  14
#define TEXT_PAL   15
#define MAX_GRID_ROWS (MAX_TALENT_NODES + TALENT_TIERS)
#define GRID_LINE_H 10
#define GRID_RULE_Y 11   // the line under the role names, with a pixel of space above it (0.6.0 playtest)
#define GRID_TOP 14      // the first row below it
#define GRID_VISIBLE_LINES 5   // 56 px: a header line + 4 rows
#define COLUMN_W 74

struct TalentScreen
{
    MainCallback exit;
    struct Pokemon *party;      // the party, or NULL with boxMons (the PC)
    struct BoxPokemon *boxMons;
    struct Pokemon temp;        // a boxed Pokémon, copied for display
    u8 index;
    u8 maxIndex;
    u8 count;
    u8 rows;
    u8 cursor;
    u8 scroll;
    struct TalentNodeView nodes[MAX_TALENT_NODES];
    u8 tierRow[TALENT_TIERS];   // the row of each tier's label; 0xFF for an empty tier
};

static EWRAM_DATA struct TalentScreen *sTalents = NULL;

static const struct BgTemplate sTalentBgTemplates[] =
{
    {.bg = 0, .charBaseIndex = 0, .mapBaseIndex = 31, .screenSize = 0, .paletteMode = 0, .priority = 0, .baseTile = 0},
};

static const struct WindowTemplate sTalentWindowTemplates[] =
{
    // Rows 1-3 (frame 0, 4), 6-12 (frame 5, 13), 15-18 (frame 14, 19).
    [WIN_HEAD] = {.bg = 0, .tilemapLeft = 1, .tilemapTop = 1,  .width = 28, .height = 3, .paletteNum = TEXT_PAL, .baseBlock = 1},
    [WIN_GRID] = {.bg = 0, .tilemapLeft = 1, .tilemapTop = 6,  .width = 28, .height = 7, .paletteNum = TEXT_PAL, .baseBlock = 85},
    [WIN_INFO] = {.bg = 0, .tilemapLeft = 1, .tilemapTop = 15, .width = 28, .height = 4, .paletteNum = TEXT_PAL, .baseBlock = 281},
    DUMMY_WIN_TEMPLATE,
};

static const u16 sTalentBackdrop = RGB(3, 5, 9);
// Standard menu palette: 1 white, 2 dark grey, 3 light grey, 4 red, 6 green, 8 blue.
// Transparent text background: close lines never cut into each other.
static const u8 sColorNormal[3] = {TEXT_COLOR_TRANSPARENT, 2, 3};
static const u8 sColorLocked[3] = {TEXT_COLOR_TRANSPARENT, 3, 1};
static const u8 sRoleColors[ASC_ROLE_COUNT][3] = {{TEXT_COLOR_TRANSPARENT, 4, 5}, {TEXT_COLOR_TRANSPARENT, 8, 9}, {TEXT_COLOR_TRANSPARENT, 6, 7}};
static const u8 sRoleBarColor[ASC_ROLE_COUNT] = {4, 8, 6};
static const u8 *const sTierNames[TALENT_TIERS] =
{
    COMPOUND_STRING("Up to Lv 15"), COMPOUND_STRING("Lv 16-30"),
    COMPOUND_STRING("Lv 31-45"), COMPOUND_STRING("Lv 46+"),
};

static u32 TierOf(u32 level)
{
    return level <= 15 ? 0 : level <= 30 ? 1 : level <= 45 ? 2 : 3;
}

static struct Pokemon *MonAt(u32 index)
{
    if (sTalents->boxMons == NULL)
        return &sTalents->party[index];
    BoxMonToMon(&sTalents->boxMons[index], &sTalents->temp);
    return &sTalents->temp;
}

static struct Pokemon *CurrentMon(void)
{
    return MonAt(sTalents->index);
}

// ---- the model: every node of the tree, placed in its role column and tier row.
void AscensionTalents_BuildModel(struct Pokemon *mon, struct TalentNodeView *nodes, u8 *count, u8 *rows, u8 *tierRow)
{
    u32 species = GetMonData(mon, MON_DATA_SPECIES), level = GetMonData(mon, MON_DATA_LEVEL);
    u32 affinity = GetMonData(mon, MON_DATA_ASC_AFFINITY);
    const struct TalentTree *tree = &gTalentTrees[species];
    u32 b, i, n = 0, tier, role, row = 0;
    u16 ability = Ascension_TalentAbility(mon);
    u8 perCell[TALENT_TIERS][ASC_ROLE_COUNT] = {0};

    for (b = 0; b < tree->branchCount && n < MAX_TALENT_NODES; b++)
    {
        const struct TalentBranch *br = &tree->branches[b];
        s32 cur = Ascension_BranchCurrentNode(mon, b);
        for (i = 0; i < br->nodeCount && n < MAX_TALENT_NODES; i++)
        {
            const struct TalentNode *nd = &br->nodes[i];
            nodes[n].isAbility = FALSE;
            nodes[n].reached = (s32)i <= cur;
            nodes[n].role = br->role;
            nodes[n].tier = TierOf(nd->level);
            nodes[n].level = nd->level;
            nodes[n].branch = b;
            nodes[n].node = i;
            nodes[n].id = nd->moves[Ascension_GetTalentChoice(mon, b) % nd->count];
            n++;
        }
    }
    for (i = 0; i < tree->abilityCount && n < MAX_TALENT_NODES; i++)
    {
        const struct TalentAbilityNode *an = &tree->abilities[i];
        nodes[n].isAbility = TRUE;
        nodes[n].reached = an->level <= level
                        && Ascension_AffinityOf(affinity, an->role) >= Ascension_AffinityForLevel(an->level);
        nodes[n].role = an->role;
        nodes[n].tier = TierOf(an->level);
        nodes[n].level = an->level;
        nodes[n].branch = 0xFF;
        nodes[n].node = 0;
        nodes[n].id = an->ability;
        n++;
    }
    (void)ability;
    // Level order (0.6.0 playtest): a stable insertion sort, so equal levels keep tree order.
    for (i = 1; i < n; i++)
    {
        struct TalentNodeView v = nodes[i];
        u32 j = i;
        for (; j > 0 && nodes[j - 1].level > v.level; j--)
            nodes[j] = nodes[j - 1];
        nodes[j] = v;
    }
    // Rows: per tier, a label row, then as many rows as its fullest role column. Within a cell,
    // nodes go in level order.
    for (tier = 0; tier < TALENT_TIERS; tier++)
    {
        u32 most = 0;
        for (i = 0; i < n; i++)
            if (nodes[i].tier == tier)
                perCell[tier][nodes[i].role]++;
        for (role = 0; role < ASC_ROLE_COUNT; role++)
            most = max(most, perCell[tier][role]);
        if (most == 0)
        {
            tierRow[tier] = 0xFF;
            continue;
        }
        tierRow[tier] = row++;
        for (role = 0; role < ASC_ROLE_COUNT; role++)
        {
            u32 k = 0;
            for (i = 0; i < n; i++)
                if (nodes[i].tier == tier && nodes[i].role == role)
                    nodes[i].row = row + k++;
        }
        row += most;
    }
    *count = n;
    *rows = row;
}

// ---- drawing
static void DrawHeader(void)
{
    struct Pokemon *mon = CurrentMon();
    u32 affinity = GetMonData(mon, MON_DATA_ASC_AFFINITY), lead = Ascension_LeadingRole(affinity), role;
    u8 *s = gStringVar4;
    FillWindowPixelBuffer(WIN_HEAD, PIXEL_FILL(1));
    GetMonNickname(mon, gStringVar1);
    s = StringCopy(s, gStringVar1);
    s = StringAppend(s, COMPOUND_STRING("  Lv. "));
    s = ConvertIntToDecimalStringN(s, GetMonData(mon, MON_DATA_LEVEL), STR_CONV_MODE_LEFT_ALIGN, 3);
    s = StringAppend(s, COMPOUND_STRING("   Leaning: "));
    StringAppend(s, lead == ASC_ROLE_COUNT ? COMPOUND_STRING("Balanced") : gAscRoleNames[lead]);
    AddTextPrinterParameterized3(WIN_HEAD, FONT_SMALL, 2, 0, sColorNormal, TEXT_SKIP_DRAW, gStringVar4);
    for (role = 0; role < ASC_ROLE_COUNT; role++)
    {
        u32 x = 2 + role * COLUMN_W, value = Ascension_AffinityOf(affinity, role), fill = value * (COLUMN_W - 30) / ASC_AFFINITY_ROLE_MAX;
        AddTextPrinterParameterized3(WIN_HEAD, FONT_SMALL_NARROW, x, 8, sRoleColors[role], TEXT_SKIP_DRAW, gAscRoleNames[role]);
        ConvertIntToDecimalStringN(gStringVar2, value, STR_CONV_MODE_RIGHT_ALIGN, 3);
        AddTextPrinterParameterized3(WIN_HEAD, FONT_SMALL_NARROW, x + COLUMN_W - 22, 8, sColorNormal, TEXT_SKIP_DRAW, gStringVar2);
        FillWindowPixelRect(WIN_HEAD, PIXEL_FILL(3), x, 22, COLUMN_W - 30, 2);
        if (fill > 0)
            FillWindowPixelRect(WIN_HEAD, PIXEL_FILL(sRoleBarColor[role]), x, 22, fill, 2);
    }
    PutWindowTilemap(WIN_HEAD);
    CopyWindowToVram(WIN_HEAD, COPYWIN_FULL);
}

static void NodeName(const struct TalentNodeView *node, u8 *dest)
{
    if (!node->reached)
        StringCopy(dest, COMPOUND_STRING("???"));
    else if (node->isAbility)
    {
        dest = StringCopy(dest, COMPOUND_STRING("Ab. "));
        StringCopy(dest, gAbilitiesInfo[node->id].name);
    }
    else
        StringCopy(dest, GetMoveName(node->id));
}

static void DrawGrid(void)
{
    u32 i, tier, role, top = sTalents->scroll;
    FillWindowPixelBuffer(WIN_GRID, PIXEL_FILL(1));
    for (role = 0; role < ASC_ROLE_COUNT; role++)
        AddTextPrinterParameterized3(WIN_GRID, FONT_SMALL_NARROW, 10 + role * COLUMN_W, 0, sRoleColors[role], TEXT_SKIP_DRAW, gAscRoleNames[role]);
    FillWindowPixelRect(WIN_GRID, PIXEL_FILL(3), 0, GRID_RULE_Y, WindowWidthPx(WIN_GRID), 1);
    for (tier = 0; tier < TALENT_TIERS; tier++)
    {
        u32 r = sTalents->tierRow[tier];
        if (r == 0xFF || r < top || r >= top + GRID_VISIBLE_LINES - 1)
            continue;
        AddTextPrinterParameterized3(WIN_GRID, FONT_SMALL_NARROW, 2, GRID_TOP + (r - top) * GRID_LINE_H, sColorLocked, TEXT_SKIP_DRAW, sTierNames[tier]);
    }
    for (i = 0; i < sTalents->count; i++)
    {
        const struct TalentNodeView *node = &sTalents->nodes[i];
        u32 y, x = 10 + node->role * COLUMN_W;
        if (node->row < top || node->row >= top + GRID_VISIBLE_LINES - 1)
            continue;
        y = GRID_TOP + (node->row - top) * GRID_LINE_H;
        NodeName(node, gStringVar1);   // a locked node is just "???": its level is in the details box
        if (i == sTalents->cursor)
            AddTextPrinterParameterized3(WIN_GRID, FONT_SMALL_NARROW, x - 8, y, sColorNormal, TEXT_SKIP_DRAW, COMPOUND_STRING("▶"));
        AddTextPrinterParameterized3(WIN_GRID, FONT_SMALL_NARROW, x, y, node->reached ? sColorNormal : sColorLocked, TEXT_SKIP_DRAW, gStringVar1);
    }
    PutWindowTilemap(WIN_GRID);
    CopyWindowToVram(WIN_GRID, COPYWIN_FULL);
}

static void DrawInfo(void)
{
    struct Pokemon *mon = CurrentMon();
    const struct TalentNodeView *node = sTalents->count ? &sTalents->nodes[sTalents->cursor] : NULL;
    u8 *s = gStringVar4;
    FillWindowPixelBuffer(WIN_INFO, PIXEL_FILL(1));
    if (node == NULL)
    {
        StringCopy(s, COMPOUND_STRING("No talent tree."));
    }
    else
    {
        NodeName(node, gStringVar1);
        s = StringCopy(s, gStringVar1);
        s = StringAppend(s, node->isAbility ? COMPOUND_STRING(" (ability, ") : COMPOUND_STRING(" ("));
        s = StringAppend(s, gAscRoleNames[node->role]);
        s = StringAppend(s, COMPOUND_STRING(")\n"));
        if (node->reached)
        {
            StringAppend(s, node->isAbility ? COMPOUND_STRING("Unlocked: its latest ability is the one it has.")
                                            : COMPOUND_STRING("Reached."));
        }
        else
        {
            u32 affinity = Ascension_AffinityOf(GetMonData(mon, MON_DATA_ASC_AFFINITY), node->role);
            s = StringAppend(s, COMPOUND_STRING("Needs Lv "));
            s = ConvertIntToDecimalStringN(s, node->level, STR_CONV_MODE_LEFT_ALIGN, 3);
            s = StringAppend(s, COMPOUND_STRING(", "));
            s = StringAppend(s, gAscRoleNames[node->role]);
            s = StringAppend(s, COMPOUND_STRING(" "));
            s = ConvertIntToDecimalStringN(s, affinity, STR_CONV_MODE_LEFT_ALIGN, 3);
            s = StringAppend(s, COMPOUND_STRING("/"));
            s = ConvertIntToDecimalStringN(s, Ascension_AffinityForLevel(node->level), STR_CONV_MODE_LEFT_ALIGN, 3);
            if (!node->isAbility && node->node > 0)
            {
                s = StringAppend(s, COMPOUND_STRING(", mastery "));
                s = ConvertIntToDecimalStringN(s, Ascension_BranchPips(GetMonData(mon, MON_DATA_ASC_MASTERY), node->branch), STR_CONV_MODE_LEFT_ALIGN, 1);
                s = StringAppend(s, COMPOUND_STRING("/"));
                s = ConvertIntToDecimalStringN(s, Ascension_PipsForNode(node->node), STR_CONV_MODE_LEFT_ALIGN, 1);
            }
            StringAppend(s, COMPOUND_STRING("."));
        }
    }
    AddTextPrinterParameterized3(WIN_INFO, FONT_SMALL_NARROW, 2, 3, sColorNormal, TEXT_SKIP_DRAW, gStringVar4);
    PutWindowTilemap(WIN_INFO);
    CopyWindowToVram(WIN_INFO, COPYWIN_FULL);
}

static void Rebuild(void)
{
    AscensionTalents_BuildModel(CurrentMon(), sTalents->nodes, &sTalents->count, &sTalents->rows, sTalents->tierRow);
    sTalents->cursor = 0;
    sTalents->scroll = 0;
    DrawHeader();
    DrawGrid();
    DrawInfo();
}

// ---- input: UP/DOWN within the role column (or the nearest node above/below), LEFT/RIGHT to the
// nearest node in the next column.
static s32 FindNode(s32 fromRow, s32 dir, s32 role, bool32 sameRoleOnly)
{
    s32 i, best = -1, bestDist = 0x7FFF;
    for (i = 0; i < sTalents->count; i++)
    {
        const struct TalentNodeView *n = &sTalents->nodes[i];
        s32 d = ((s32)n->row - fromRow) * dir;
        if (sameRoleOnly && n->role != role)
            continue;
        if (dir != 0 && d <= 0)
            continue;
        if (dir == 0)
            d = abs((s32)n->row - fromRow);
        if (d < bestDist)
        {
            best = i;
            bestDist = d;
        }
    }
    return best;
}

static void MoveCursor(s32 next)
{
    u32 row;
    if (next < 0 || next == sTalents->cursor)
        return;
    PlaySE(SE_SELECT);
    sTalents->cursor = next;
    row = sTalents->nodes[next].row;
    if (row < sTalents->scroll + 1)
        sTalents->scroll = row > 0 ? row - 1 : 0;   // keep the tier label in view where possible
    else if (row >= sTalents->scroll + GRID_VISIBLE_LINES - 1)
        sTalents->scroll = row - (GRID_VISIBLE_LINES - 2);
    DrawGrid();
    DrawInfo();
}

static bool32 CanShow(struct Pokemon *mon)
{
    return GetMonData(mon, MON_DATA_SPECIES) != SPECIES_NONE && !GetMonData(mon, MON_DATA_IS_EGG)
        && Ascension_UsesTalentTree(mon);
}

static void Task_TalentsExit(u8 taskId)
{
    if (gPaletteFade.active)
        return;
    gLastViewedMonIndex = sTalents->index;
    SetMainCallback2(sTalents->exit);
    FREE_AND_SET_NULL(sTalents);
    FreeAllWindowBuffers();
    DestroyTask(taskId);
}

static void Task_TalentsInput(u8 taskId)
{
    const struct TalentNodeView *cur;
    if (gPaletteFade.active)
        return;
    if (JOY_NEW(B_BUTTON))
    {
        PlaySE(SE_SELECT);
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
        gTasks[taskId].func = Task_TalentsExit;
        return;
    }
    if (JOY_NEW(L_BUTTON) || JOY_NEW(R_BUTTON))
    {
        u32 step = JOY_NEW(L_BUTTON) ? sTalents->maxIndex : 1, i, next = sTalents->index;
        for (i = 0; i < sTalents->maxIndex; i++)
        {
            next = (next + step) % (sTalents->maxIndex + 1);
            if (CanShow(MonAt(next)))
                break;
        }
        if (next != sTalents->index && CanShow(MonAt(next)))
        {
            PlaySE(SE_SELECT);
            sTalents->index = next;
            Rebuild();
        }
        return;
    }
    if (sTalents->count == 0)
        return;
    cur = &sTalents->nodes[sTalents->cursor];
    if (JOY_NEW(DPAD_UP))
        MoveCursor(FindNode(cur->row, -1, cur->role, TRUE) >= 0 ? FindNode(cur->row, -1, cur->role, TRUE) : FindNode(cur->row, -1, 0, FALSE));
    else if (JOY_NEW(DPAD_DOWN))
        MoveCursor(FindNode(cur->row, 1, cur->role, TRUE) >= 0 ? FindNode(cur->row, 1, cur->role, TRUE) : FindNode(cur->row, 1, 0, FALSE));
    else if (JOY_NEW(DPAD_LEFT) || JOY_NEW(DPAD_RIGHT))
    {
        s32 dir = JOY_NEW(DPAD_LEFT) ? ASC_ROLE_COUNT - 1 : 1, role = cur->role, k, next = -1;
        for (k = 0; k < ASC_ROLE_COUNT - 1 && next < 0; k++)
        {
            role = (role + dir) % ASC_ROLE_COUNT;
            next = FindNode(cur->row, 0, role, TRUE);
        }
        MoveCursor(next);
    }
}

static void VBlankCB_Talents(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

static void CB2_Talents(void)
{
    RunTasks();
    AnimateSprites();
    BuildOamBuffer();
    UpdatePaletteFade();
}

static void CB2_TalentsInit(void)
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
        InitBgsFromTemplates(0, sTalentBgTemplates, ARRAY_COUNT(sTalentBgTemplates));
        ChangeBgX(0, 0, BG_COORD_SET);
        ChangeBgY(0, 0, BG_COORD_SET);
        InitWindows(sTalentWindowTemplates);
        DeactivateAllTextPrinters();
        ResetPaletteFade();
        ScanlineEffect_Stop();
        ResetTasks();
        ResetSpriteData();
        FreeAllSpritePalettes();
        gMain.state++;
        break;
    case 1:
        LoadPalette(&sTalentBackdrop, BG_PLTT_ID(0), PLTT_SIZEOF(1));
        LoadUserWindowBorderGfx(WIN_HEAD, FRAME_TILE, BG_PLTT_ID(FRAME_PAL));
        LoadPalette(gStandardMenuPalette, BG_PLTT_ID(TEXT_PAL), PLTT_SIZE_4BPP);
        gMain.state++;
        break;
    case 2:
    {
        u32 i;
        for (i = 0; i < WIN_COUNT; i++)
            DrawStdFrameWithCustomTileAndPalette(i, FALSE, FRAME_TILE, FRAME_PAL);
        Rebuild();
        gMain.state++;
        break;
    }
    case 3:
        SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
        ShowBg(0);
        SetVBlankCallback(VBlankCB_Talents);
        BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
        CreateTask(Task_TalentsInput, 0);
        SetMainCallback2(CB2_Talents);
        break;
    }
}

static void ShowTalents(struct Pokemon *party, struct BoxPokemon *boxMons, u8 index, u8 maxIndex, MainCallback exitCallback)
{
    sTalents = AllocZeroed(sizeof(*sTalents));
    if (sTalents == NULL)
    {
        SetMainCallback2(exitCallback);
        return;
    }
    sTalents->party = party;
    sTalents->boxMons = boxMons;
    sTalents->index = index;
    sTalents->maxIndex = maxIndex;
    sTalents->exit = exitCallback;
    gMain.state = 0;
    SetMainCallback2(CB2_TalentsInit);
}

void Ascension_ShowTalentScreen(struct Pokemon *party, u8 index, u8 maxIndex, MainCallback exitCallback)
{
    ShowTalents(party, NULL, index, maxIndex, exitCallback);
}

void Ascension_ShowTalentScreenBox(struct BoxPokemon *boxMons, u8 index, u8 maxIndex, MainCallback exitCallback)
{
    ShowTalents(NULL, boxMons, index, maxIndex, exitCallback);
}

bool32 Ascension_BoxMonHasTalents(struct BoxPokemon *boxMon)
{
    struct Pokemon mon;
    if (GetBoxMonData(boxMon, MON_DATA_SPECIES) == SPECIES_NONE || GetBoxMonData(boxMon, MON_DATA_IS_EGG))
        return FALSE;
    BoxMonToMon(boxMon, &mon);
    return Ascension_UsesTalentTree(&mon);
}
