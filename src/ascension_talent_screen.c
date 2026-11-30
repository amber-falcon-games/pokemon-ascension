// Pokémon Ascension F028 (D037, D039, D040) and F028b (D044, the owner's mockup B): the TALENTS
// screen, opened from TALENTS next to SUMMARY in the party menu and the PC. Header: name, level,
// leaning and the three role bars. Grid: a navy panel with a section per role (Assault, Defence,
// Tactics); each branch of the tree is a row of nodes joined by arrows (a move line, e.g. Ember ->
// Flamethrower), a fork splits a line into a row per option, and abilities are a row of diamonds at
// the end of their role's section. Nodes are reached (role colour), next (yellow, named), locked
// ("???") or not taken (struck through). A "▶" cursor sits left of the selected node; the D-pad
// moves it, the panel scrolls one column or row at a time to follow, and bouncing arrows show where
// there is more. A details box explains the node. L/R change Pokémon, B leaves.
#include "global.h"
#include "ascension_moves.h"
#include "ascension_progression.h"
#include "ascension_talent_screen.h"
#include "bg.h"
#include "gpu_regs.h"
#include "main.h"
#include "list_menu.h"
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
#include "debug.h"
#include "script.h"
#include "constants/abilities.h"
#include "constants/characters.h"
#include "constants/rgb.h"
#include "constants/songs.h"

enum { WIN_HEAD, WIN_GRID, WIN_INFO, WIN_COUNT };
#define FRAME_TILE 0x3C0
#define FRAME_PAL  14
#define TEXT_PAL   15
#define GRID_PAL   13
#define COLUMN_W 74          // the header's role bars
#define GRID_W 224           // the grid window, in pixels
#define GRID_H 80
#define ROW_H 13             // a row: an 11-pixel box and a 2-pixel gap
#define BOX_H 11
#define TEXT_DY (-2)        // the small font's glyphs start 3 pixels down their cell: this centres them in a box
#define VISIBLE_ROWS 6
#define FIRST_X 10           // room for the cursor left of the first column
#define COL_GAP 13           // between columns: the arrow, and the next node's cursor
#define RIGHT_LIMIT (GRID_W - 10)   // columns end before the up/down arrows
#define ARROW_TAG_H 0x5AC1
#define ARROW_TAG_V 0x5AC2
#define MAX_COLS 16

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
    u8 cols;
    u16 firstCol;               // scroll position, read by the bouncing arrows
    u16 firstRow;
    u16 maxFirstCol;
    u16 maxFirstRow;
    u8 arrowsH;                 // the arrow pairs' tasks (0xFF: none)
    u8 arrowsV;
    u8 roleRow[ASC_ROLE_COUNT];
    u8 colW[MAX_COLS];
    u16 colX[MAX_COLS];
    u8 nodeW[MAX_TALENT_NODES];
    struct TalentNodeView nodes[MAX_TALENT_NODES];
};

static EWRAM_DATA struct TalentScreen *sTalents = NULL;

static const struct BgTemplate sTalentBgTemplates[] =
{
    {.bg = 0, .charBaseIndex = 0, .mapBaseIndex = 31, .screenSize = 0, .paletteMode = 0, .priority = 0, .baseTile = 0},
};

static const struct WindowTemplate sTalentWindowTemplates[] =
{
    // Rows 1-3 (frame 0, 4), the grid 5-14 (its own navy panel, no frame), 16-18 (frame 15, 19).
    [WIN_HEAD] = {.bg = 0, .tilemapLeft = 1, .tilemapTop = 1,  .width = 28, .height = 3,  .paletteNum = TEXT_PAL, .baseBlock = 1},
    [WIN_GRID] = {.bg = 0, .tilemapLeft = 1, .tilemapTop = 5,  .width = 28, .height = 10, .paletteNum = GRID_PAL, .baseBlock = 85},
    [WIN_INFO] = {.bg = 0, .tilemapLeft = 1, .tilemapTop = 16, .width = 28, .height = 3,  .paletteNum = TEXT_PAL, .baseBlock = 365},
    DUMMY_WIN_TEMPLATE,
};

static const u16 sTalentBackdrop = RGB(3, 5, 9);
// Standard menu palette: 1 white, 2 dark grey, 3 light grey, 4 red, 6 green, 8 blue.
// Transparent text background: close lines never cut into each other.
static const u8 sColorNormal[3] = {TEXT_COLOR_TRANSPARENT, 2, 3};
static const u8 sRoleColors[ASC_ROLE_COUNT][3] = {{TEXT_COLOR_TRANSPARENT, 4, 5}, {TEXT_COLOR_TRANSPARENT, 8, 9}, {TEXT_COLOR_TRANSPARENT, 6, 7}};
static const u8 sRoleBarColor[ASC_ROLE_COUNT] = {4, 8, 6};

// The grid's own palette (mockup B): a navy panel, a fill and a light shade per role, yellow for
// the next node, greys for locked and not-taken nodes.
enum
{
    GC_PANEL = 1, GC_RULE, GC_CREAM, GC_DARK,
    GC_RED, GC_RED_LIGHT, GC_BLUE, GC_BLUE_LIGHT, GC_GREEN, GC_GREEN_LIGHT,
    GC_YELLOW, GC_YELLOW_EDGE, GC_GREY, GC_GREY_EDGE, GC_GREY_TEXT,
};
static const u16 sGridPalette[16] =
{
    RGB(3, 5, 9), RGB(6, 9, 14), RGB(10, 13, 18), RGB(30, 29, 27), RGB(3, 4, 7),
    RGB(17, 5, 7), RGB(29, 16, 17), RGB(5, 11, 19), RGB(17, 24, 30), RGB(5, 13, 9), RGB(17, 27, 20),
    RGB(31, 29, 20), RGB(29, 22, 6), RGB(8, 10, 14), RGB(14, 16, 20), RGB(21, 22, 24),
};
static const u8 sRoleFill[ASC_ROLE_COUNT] = {GC_RED, GC_BLUE, GC_GREEN};
static const u8 sRoleLight[ASC_ROLE_COUNT] = {GC_RED_LIGHT, GC_BLUE_LIGHT, GC_GREEN_LIGHT};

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

// ---- the model: every node of the tree on its row (a move line) and column (its step along it).
static u32 AddNode(struct TalentNodeView *nodes, u32 n, const struct TalentNodeView *v)
{
    if (n < MAX_TALENT_NODES)
        nodes[n++] = *v;
    return n;
}

void AscensionTalents_BuildModel(struct Pokemon *mon, struct TalentNodeView *nodes, u8 *count, u8 *rows, u8 *roleRow)
{
    u32 species = GetMonData(mon, MON_DATA_SPECIES), level = GetMonData(mon, MON_DATA_LEVEL);
    u32 affinity = GetMonData(mon, MON_DATA_ASC_AFFINITY);
    const struct TalentTree *tree = &gTalentTrees[species];
    u32 n = 0, row = 0, role, i, j, k;
    u8 order[16];

    for (role = 0; role < ASC_ROLE_COUNT; role++)
    {
        u32 lines = 0, col;
        bool32 nextShown = FALSE;
        roleRow[role] = row++;   // the role's name
        // Its branches, by their first node's level (a stable insertion sort).
        for (i = 0; i < tree->branchCount && lines < ARRAY_COUNT(order); i++)
        {
            if (tree->branches[i].role != role || tree->branches[i].nodeCount == 0)
                continue;
            for (j = lines; j > 0 && tree->branches[order[j - 1]].nodes[0].level > tree->branches[i].nodes[0].level; j--)
                order[j] = order[j - 1];
            order[j] = i;
            lines++;
        }
        for (j = 0; j < lines; j++)
        {
            u32 b = order[j];
            const struct TalentBranch *br = &tree->branches[b];
            s32 cur = Ascension_BranchCurrentNode(mon, b);
            u32 fork = br->nodeCount, options = 1, choice = 0;
            bool32 settled;
            // The first fork, and the most options any node from it offers: a later node can offer
            // more (Claydol: 2 at Lv 21, 3 at Lv 36), and the saved choice counts against each
            // node's own options, as in battle (PR #36 review).
            for (i = 0; i < br->nodeCount; i++)
            {
                if (br->nodes[i].count > 1 && fork == br->nodeCount)
                    fork = i;
                if (fork < br->nodeCount)
                    options = max(options, br->nodes[i].count);
            }
            choice = Ascension_GetTalentChoice(mon, b) % options;
            settled = fork < br->nodeCount && cur >= (s32)fork;
            nextShown = FALSE;
            // Row 0 holds the line up to the fork and, once settled, the option taken; each other
            // option follows on a row of its own from the first node that offers it.
            for (k = 0; k < options; k++)
            {
                u32 option = k, start = 0;
                if (settled)
                    option = (k == 0) ? choice : (k <= choice ? k - 1 : k);
                if (k > 0)
                    for (start = fork; start < br->nodeCount && br->nodes[start].count <= option; start++)
                        ;
                for (i = start; i < br->nodeCount; i++)
                {
                    const struct TalentNode *nd = &br->nodes[i];
                    bool32 onFork = i >= fork, taken = !onFork || (settled && option == choice);
                    struct TalentNodeView v = {0};
                    v.id = nd->moves[onFork ? option % nd->count : 0];
                    v.role = role;
                    v.level = nd->level;
                    v.branch = b;
                    v.node = i;
                    v.row = row + k;
                    v.col = i;
                    v.forkFrom = (k > 0 && i == start && start > 0) ? start - 1 : 0xFF;
                    v.reached = taken && (s32)i <= cur;
                    if (v.reached)
                        v.state = TALENT_NODE_REACHED;
                    else if (onFork && settled && option != choice)
                        v.state = TALENT_NODE_NOT_TAKEN;
                    else if (!nextShown && taken && (s32)i == cur + 1)
                        v.state = TALENT_NODE_NEXT, nextShown = TRUE;
                    else
                        v.state = TALENT_NODE_LOCKED;
                    n = AddNode(nodes, n, &v);
                }
            }
            row += options;
        }
        // Abilities: one row of diamonds, in level order.
        col = 0;
        nextShown = FALSE;
        for (k = 0; k < 100; k++)   // levels 0-99, so the row is in level order
        {
            for (i = 0; i < tree->abilityCount; i++)
            {
                const struct TalentAbilityNode *an = &tree->abilities[i];
                struct TalentNodeView v = {0};
                if (an->role != role || an->level != k)
                    continue;
                v.isAbility = TRUE;
                v.id = an->ability;
                v.role = role;
                v.level = an->level;
                v.branch = 0xFF;
                v.row = row;
                v.col = col++;
                v.forkFrom = 0xFF;
                v.reached = an->level <= level && Ascension_AffinityOf(affinity, role) >= Ascension_AffinityForLevel(an->level);
                if (v.reached)
                    v.state = TALENT_NODE_REACHED;
                else if (!nextShown)
                    v.state = TALENT_NODE_NEXT, nextShown = TRUE;
                else
                    v.state = TALENT_NODE_LOCKED;
                n = AddNode(nodes, n, &v);
            }
        }
        if (col > 0)
            row++;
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

// A node's label: its full name (D044), or "???" while locked.
static void NodeName(const struct TalentNodeView *node, u8 *dest)
{
    if (node->state == TALENT_NODE_LOCKED)
        StringCopy(dest, COMPOUND_STRING("???"));
    else if (node->isAbility)
        StringCopy(dest, gAbilitiesInfo[node->id].name);
    else
        StringCopy(dest, GetMoveName(node->id));
}

#define DIAMOND_W 9   // an ability's diamond, before its name

static u32 NodeWidth(const struct TalentNodeView *node)
{
    NodeName(node, gStringVar1);
    return GetStringWidth(FONT_SMALL_NARROW, gStringVar1, 0) + (node->isAbility ? DIAMOND_W + 1 : 6);
}

// Column positions: each column is as wide as its widest node.
static void LayoutColumns(void)
{
    u32 i, c;
    memset(sTalents->colW, 0, sizeof(sTalents->colW));
    sTalents->cols = 0;
    for (i = 0; i < sTalents->count; i++)
    {
        const struct TalentNodeView *node = &sTalents->nodes[i];
        c = min(node->col, MAX_COLS - 1);
        sTalents->nodeW[i] = NodeWidth(node);
        sTalents->colW[c] = max(sTalents->colW[c], sTalents->nodeW[i]);
        sTalents->cols = max(sTalents->cols, c + 1);
    }
    sTalents->colX[0] = FIRST_X;
    for (c = 1; c < MAX_COLS; c++)
        sTalents->colX[c] = sTalents->colX[c - 1] + sTalents->colW[c - 1] + COL_GAP;
    // The furthest right the view needs to start for the last column to show whole.
    sTalents->maxFirstCol = 0;
    while (sTalents->maxFirstCol + 1 < sTalents->cols
        && sTalents->colX[sTalents->cols - 1] + sTalents->colW[sTalents->cols - 1]
           - (sTalents->colX[sTalents->maxFirstCol] - FIRST_X) > RIGHT_LIMIT)
        sTalents->maxFirstCol++;
    sTalents->maxFirstRow = sTalents->rows > VISIBLE_ROWS ? sTalents->rows - VISIBLE_ROWS : 0;
}

static s32 ViewX(u32 col)
{
    return (s32)sTalents->colX[col] - (s32)(sTalents->colX[sTalents->firstCol] - FIRST_X);
}

static bool32 ColumnShows(u32 col)
{
    return col >= sTalents->firstCol && col < MAX_COLS && ViewX(col) + sTalents->colW[col] <= RIGHT_LIMIT;
}

static bool32 RowShows(u32 row)
{
    return row >= sTalents->firstRow && row < sTalents->firstRow + VISIBLE_ROWS;
}

static s32 RowY(u32 row)
{
    return 2 + ((s32)row - (s32)sTalents->firstRow) * ROW_H;   // text sits 2 pixels above its box
}

// A rectangle clipped to the grid window.
static void GridRect(s32 x, s32 y, s32 w, s32 h, u32 color)
{
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > GRID_W) w = GRID_W - x;
    if (y + h > GRID_H) h = GRID_H - y;
    if (w > 0 && h > 0)
        FillWindowPixelRect(WIN_GRID, PIXEL_FILL(color), x, y, w, h);
}

static void DrawDiamond(s32 x, s32 y, u32 color)
{
    static const u8 sHalf[7] = {0, 1, 2, 3, 2, 1, 0};
    u32 r;
    for (r = 0; r < 7; r++)
        GridRect(x + 3 - sHalf[r], y + r, 1 + 2 * sHalf[r], 1, color);
}

static s32 FindNodeAt(u32 row, u32 col)
{
    u32 i;
    for (i = 0; i < sTalents->count; i++)
        if (sTalents->nodes[i].row == row && sTalents->nodes[i].col == col)
            return i;
    return -1;
}

// The node a line comes from: the one before it on its row, or, for a fork's option, the node
// it branches from on the line's first row.
static s32 Predecessor(u32 i)
{
    const struct TalentNodeView *node = &sTalents->nodes[i];
    u32 j;
    if (node->col == 0 || node->isAbility)
        return -1;
    if (node->forkFrom != 0xFF)
    {
        for (j = 0; j < sTalents->count; j++)
            if (sTalents->nodes[j].branch == node->branch && !sTalents->nodes[j].isAbility
             && sTalents->nodes[j].col == node->forkFrom && sTalents->nodes[j].row < node->row)
                return j;
        return -1;
    }
    return FindNodeAt(node->row, node->col - 1);
}

static void DrawConnector(u32 i)
{
    const struct TalentNodeView *node = &sTalents->nodes[i];
    s32 p = Predecessor(i), x = ViewX(node->col), y = RowY(node->row) + BOX_H / 2, fromX, fromY;
    u32 color = (node->state == TALENT_NODE_REACHED || node->state == TALENT_NODE_NEXT) ? sRoleLight[node->role] : GC_GREY_EDGE;
    if (p < 0)
        return;
    fromX = ColumnShows(sTalents->nodes[p].col) ? ViewX(sTalents->nodes[p].col) + sTalents->nodeW[p] : 0;
    fromY = RowY(sTalents->nodes[p].row) + BOX_H / 2;
    if (fromY == y)
    {
        GridRect(fromX, y, x - 2 - fromX, 1, color);
    }
    else
    {
        s32 bendX = fromX + 3;   // a fork: out, down, then across
        GridRect(fromX, fromY, bendX - fromX, 1, color);
        GridRect(bendX, fromY, 1, y - fromY + 1, color);
        GridRect(bendX, y, x - 2 - bendX, 1, color);
    }
    GridRect(x - 4, y - 2, 1, 5, color);   // the arrowhead
    GridRect(x - 3, y - 1, 1, 3, color);
    GridRect(x - 2, y, 1, 1, color);
}

static void DrawNode(u32 i)
{
    const struct TalentNodeView *node = &sTalents->nodes[i];
    s32 x = ViewX(node->col), y = RowY(node->row), w = sTalents->nodeW[i];
    u8 color[3] = {TEXT_COLOR_TRANSPARENT, GC_CREAM, GC_PANEL};
    u32 fill, edge;
    switch (node->state)
    {
    case TALENT_NODE_REACHED:   fill = sRoleFill[node->role]; edge = sRoleLight[node->role]; color[1] = GC_CREAM; break;
    case TALENT_NODE_NEXT:      fill = GC_YELLOW; edge = GC_YELLOW_EDGE; color[1] = GC_DARK; break;
    default:                    fill = GC_GREY; edge = GC_GREY_EDGE; color[1] = GC_GREY_TEXT; break;
    }
    color[2] = fill;
    NodeName(node, gStringVar1);
    if (node->isAbility)
    {
        DrawDiamond(x, y + 2, node->state == TALENT_NODE_LOCKED ? GC_GREY_EDGE : (node->state == TALENT_NODE_NEXT ? GC_YELLOW_EDGE : sRoleLight[node->role]));
        color[1] = node->state == TALENT_NODE_REACHED ? sRoleLight[node->role] : (node->state == TALENT_NODE_NEXT ? GC_YELLOW : GC_GREY_TEXT);
        color[2] = GC_PANEL;
        AddTextPrinterParameterized3(WIN_GRID, FONT_SMALL_NARROW, x + DIAMOND_W + 1, y + TEXT_DY, color, TEXT_SKIP_DRAW, gStringVar1);
    }
    else
    {
        GridRect(x, y, w, BOX_H, edge);
        GridRect(x + 1, y + 1, w - 2, BOX_H - 2, fill);
        AddTextPrinterParameterized3(WIN_GRID, FONT_SMALL_NARROW, x + 3, y + TEXT_DY, color, TEXT_SKIP_DRAW, gStringVar1);
        if (node->state == TALENT_NODE_NOT_TAKEN)
            GridRect(x + 2, y + BOX_H / 2, w - 4, 1, GC_GREY_TEXT);   // struck through
    }
    if (i == sTalents->cursor)
    {
        static const u8 sCursor[3] = {TEXT_COLOR_TRANSPARENT, GC_CREAM, GC_PANEL};
        GridRect(x - 8, y, 7, BOX_H, GC_PANEL);   // over the arrow line
        AddTextPrinterParameterized3(WIN_GRID, FONT_SMALL_NARROW, x - 8, y + TEXT_DY, sCursor, TEXT_SKIP_DRAW, COMPOUND_STRING("▶"));
    }
}

static void DrawGrid(void)
{
    u32 i, role;
    FillWindowPixelBuffer(WIN_GRID, PIXEL_FILL(GC_PANEL));
    for (role = 0; role < ASC_ROLE_COUNT; role++)
    {
        u32 r = sTalents->roleRow[role];
        u8 color[3] = {TEXT_COLOR_TRANSPARENT, sRoleLight[role], GC_PANEL};
        if (!RowShows(r))
            continue;
        if (r > sTalents->firstRow)
            GridRect(0, RowY(r) - 2, GRID_W, 1, GC_RULE);   // between role sections
        AddTextPrinterParameterized3(WIN_GRID, FONT_SMALL_NARROW, 4, RowY(r) + TEXT_DY, color, TEXT_SKIP_DRAW, gAscRoleNames[role]);
        GridRect(4, RowY(r) + BOX_H - 1, GetStringWidth(FONT_SMALL_NARROW, gAscRoleNames[role], 0), 1, sRoleLight[role]);
    }
    for (i = 0; i < sTalents->count; i++)
        if (RowShows(sTalents->nodes[i].row) && ColumnShows(sTalents->nodes[i].col))
            DrawConnector(i);
    for (i = 0; i < sTalents->count; i++)
        if (RowShows(sTalents->nodes[i].row) && ColumnShows(sTalents->nodes[i].col))
            DrawNode(i);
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
        if (node->state == TALENT_NODE_NOT_TAKEN)
        {
            StringAppend(s, COMPOUND_STRING("Not taken: its line went the other way here."));
        }
        else if (node->reached)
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
    AddTextPrinterParameterized3(WIN_INFO, FONT_SMALL_NARROW, 2, 0, sColorNormal, TEXT_SKIP_DRAW, gStringVar4);
    PutWindowTilemap(WIN_INFO);
    CopyWindowToVram(WIN_INFO, COPYWIN_FULL);
}

static void RemoveArrows(void)
{
    if (sTalents->arrowsH != TASK_NONE)
        RemoveScrollIndicatorArrowPair(sTalents->arrowsH);
    if (sTalents->arrowsV != TASK_NONE)
        RemoveScrollIndicatorArrowPair(sTalents->arrowsV);
    sTalents->arrowsH = sTalents->arrowsV = TASK_NONE;
}

// The bouncing arrows (D044: "similar to how the flashing down arrow in the dialogue denotes there's
// more to come"): left/right beside the grid, up/down at its right edge. Each shows while the view
// can scroll that way.
static void AddArrows(void)
{
    RemoveArrows();
    sTalents->arrowsH = AddScrollIndicatorArrowPairParameterized(SCROLL_ARROW_LEFT, 80, 4, 236, sTalents->maxFirstCol, ARROW_TAG_H, ARROW_TAG_H, &sTalents->firstCol);
    sTalents->arrowsV = AddScrollIndicatorArrowPairParameterized(SCROLL_ARROW_UP, 227, 45, 115, sTalents->maxFirstRow, ARROW_TAG_V, ARROW_TAG_V, &sTalents->firstRow);
}

static void Rebuild(void)
{
    AscensionTalents_BuildModel(CurrentMon(), sTalents->nodes, &sTalents->count, &sTalents->rows, sTalents->roleRow);
    sTalents->cursor = 0;
    sTalents->firstCol = 0;
    sTalents->firstRow = 0;
    LayoutColumns();
    AddArrows();
    DrawHeader();
    DrawGrid();
    DrawInfo();
}

// ---- input (D044): the cursor moves left/right along a row and up/down to the nearest node in the
// next row that has one; the view scrolls a column or a row at a time to keep it in sight.
static s32 FindVertical(const struct TalentNodeView *cur, s32 dir)
{
    s32 row, i, best = -1, bestDist = 0x7FFF;
    for (row = (s32)cur->row + dir; row >= 0 && row < sTalents->rows; row += dir)
    {
        for (i = 0; i < sTalents->count; i++)
        {
            s32 d = abs((s32)sTalents->nodes[i].col - (s32)cur->col);
            if (sTalents->nodes[i].row == row && d < bestDist)
            {
                best = i;
                bestDist = d;
            }
        }
        if (best >= 0)
            return best;
    }
    return -1;
}

// At the end of its row, the cursor goes on to the nearest node in the next column (in any row), so
// the view scrolls on into the rest of the tree (D044).
static s32 FindInColumn(const struct TalentNodeView *cur, s32 col)
{
    s32 i, best = -1, bestDist = 0x7FFF;
    if (col < 0)
        return -1;
    for (i = 0; i < sTalents->count; i++)
    {
        s32 d = abs((s32)sTalents->nodes[i].row - (s32)cur->row);
        if (sTalents->nodes[i].col == col && d < bestDist)
        {
            best = i;
            bestDist = d;
        }
    }
    return best;
}

static void KeepCursorInView(void)
{
    const struct TalentNodeView *node = &sTalents->nodes[sTalents->cursor];
    u32 row = node->row;
    if (row < sTalents->firstRow + 1 || row < sTalents->firstRow)
    {
        // Show the role's name with the first line of its section where it fits.
        u32 top = (row > 0 && row - 1 == sTalents->roleRow[node->role]) ? row - 1 : row;
        if (top < sTalents->firstRow)
            sTalents->firstRow = top;
    }
    if (row >= sTalents->firstRow + VISIBLE_ROWS)
        sTalents->firstRow = row - VISIBLE_ROWS + 1;
    if (node->col < sTalents->firstCol)
        sTalents->firstCol = node->col;
    while (!ColumnShows(node->col) && sTalents->firstCol < sTalents->maxFirstCol)
        sTalents->firstCol++;
}

static void MoveCursor(s32 next)
{
    if (next < 0 || next == sTalents->cursor)
        return;
    PlaySE(SE_SELECT);
    sTalents->cursor = next;
    KeepCursorInView();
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
    RemoveArrows();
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
        MoveCursor(FindVertical(cur, -1));
    else if (JOY_NEW(DPAD_DOWN))
        MoveCursor(FindVertical(cur, 1));
    else if (JOY_NEW(DPAD_LEFT))
        MoveCursor(Predecessor(sTalents->cursor) >= 0 ? Predecessor(sTalents->cursor) : FindInColumn(cur, (s32)cur->col - 1));
    else if (JOY_NEW(DPAD_RIGHT))
        MoveCursor(FindNodeAt(cur->row, cur->col + 1) >= 0 ? FindNodeAt(cur->row, cur->col + 1) : FindInColumn(cur, cur->col + 1));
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
        LoadPalette(sGridPalette, BG_PLTT_ID(GRID_PAL), PLTT_SIZE_4BPP);
        gMain.state++;
        break;
    case 2:
    {
        u32 i;
        for (i = 0; i < WIN_COUNT; i++)
            if (i != WIN_GRID)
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
    sTalents->arrowsH = sTalents->arrowsV = TASK_NONE;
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

// F033c (D049-3): the pacing readout (debug menu, "Pacing readout"). Recorded at each gym during the
// owner's playtest, it shows whether a player who doesn't grind has that tier's nodes open, and if
// not, which gate holds them: level, role affinity or mastery pips.
void Ascension_PacingOf(struct Pokemon *mon, struct AscPacing *pacing)
{
    struct TalentNodeView *nodes = Alloc(sizeof(struct TalentNodeView) * MAX_TALENT_NODES);
    u8 count = 0, rows, roleRow[ASC_ROLE_COUNT];
    u32 i, level = GetMonData(mon, MON_DATA_LEVEL), affinity = GetMonData(mon, MON_DATA_ASC_AFFINITY);
    u32 mastery = GetMonData(mon, MON_DATA_ASC_MASTERY), lineCounted = 0;
    u8 lineReached[32] = {0};

    memset(pacing, 0, sizeof(*pacing));
    if (nodes == NULL)
        return;
    AscensionTalents_BuildModel(mon, nodes, &count, &rows, roleRow);
    // A line's next node is the one after its reached ones. Before a fork is settled every option
    // shows locked, so the line is counted once, by its first option.
    for (i = 0; i < count; i++)
        if (nodes[i].reached && !nodes[i].isAbility && nodes[i].branch < 32 && nodes[i].node + 1 > lineReached[nodes[i].branch])
            lineReached[nodes[i].branch] = nodes[i].node + 1;
    for (i = 0; i < count; i++)
    {
        const struct TalentNodeView *node = &nodes[i];
        if (node->state == TALENT_NODE_NOT_TAKEN)
            continue;
        pacing->total++;
        if (node->reached)
        {
            pacing->reached++;
            continue;
        }
        if (node->isAbility ? node->state != TALENT_NODE_NEXT
                            : (node->branch >= 32 || node->node != lineReached[node->branch] || (lineCounted & (1u << node->branch))))
            continue;
        if (!node->isAbility)
            lineCounted |= 1u << node->branch;
        pacing->next++;
        if (node->level > level)
            continue;
        pacing->due++;
        if (Ascension_AffinityOf(affinity, node->role) < Ascension_AffinityForLevel(node->level))
        {
            pacing->heldByRole++;
            if (node->role == Ascension_LeadingRole(affinity))
                pacing->heldInMainRole++;
        }
        if (!node->isAbility && node->node > 0
         && Ascension_BranchPips(mastery, node->branch) < Ascension_PipsForNode(node->node))
            pacing->heldByMastery++;
    }
    Free(nodes);
}

static u8 *AppendNumber(u8 *s, u32 n)
{
    return ConvertIntToDecimalStringN(s, n, STR_CONV_MODE_LEFT_ALIGN, 3);
}

// Four lines: name and level; role affinity; nodes reached; the due nodes and what holds them.
u8 *Ascension_PacingText(u8 *dest, struct Pokemon *mon)
{
    struct AscPacing pacing;
    u32 affinity = GetMonData(mon, MON_DATA_ASC_AFFINITY), role;
    u8 *s = dest;

    Ascension_PacingOf(mon, &pacing);
    s = GetMonNickname(mon, s);
    s = StringAppend(s, COMPOUND_STRING(" Lv "));
    s = AppendNumber(s, GetMonData(mon, MON_DATA_LEVEL));
    s = StringAppend(s, COMPOUND_STRING("\n"));
    for (role = 0; role < ASC_ROLE_COUNT; role++)
    {
        if (role > 0)
            s = StringAppend(s, COMPOUND_STRING("  "));
        s = StringAppend(s, gAscRoleNames[role]);
        s = StringAppend(s, COMPOUND_STRING(" "));
        s = AppendNumber(s, Ascension_AffinityOf(affinity, role));
    }
    s = StringAppend(s, COMPOUND_STRING("\lTalents: "));
    s = AppendNumber(s, pacing.reached);
    s = StringAppend(s, COMPOUND_STRING(" of "));
    s = AppendNumber(s, pacing.total);
    s = StringAppend(s, COMPOUND_STRING(", "));
    s = AppendNumber(s, pacing.next);
    s = StringAppend(s, COMPOUND_STRING(" next.\lDue "));
    s = AppendNumber(s, pacing.due);
    s = StringAppend(s, COMPOUND_STRING(": role "));
    s = AppendNumber(s, pacing.heldByRole);
    s = StringAppend(s, COMPOUND_STRING(" (main "));
    s = AppendNumber(s, pacing.heldInMainRole);
    s = StringAppend(s, COMPOUND_STRING("), mastery "));
    s = AppendNumber(s, pacing.heldByMastery);
    return StringAppend(s, COMPOUND_STRING("."));
}

void Ascension_BufferPacingReadout(struct ScriptContext *ctx)
{
    u32 i, shown = 0;
    u8 *s = gStringVar4;
    *s = EOS;
    for (i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][i];
        if (GetMonData(mon, MON_DATA_SPECIES) == SPECIES_NONE || GetMonData(mon, MON_DATA_IS_EGG))
            continue;
        if (shown++ > 0)
            s = StringAppend(s, COMPOUND_STRING("\p"));
        s = Ascension_PacingText(s, mon);
        {
            struct AscPacing p;
            u32 affinity = GetMonData(mon, MON_DATA_ASC_AFFINITY);
            Ascension_PacingOf(mon, &p);
            (void)affinity;   // only the debug log reads it; release builds drop DebugPrintf
            DebugPrintf("PACING %S Lv%d A%d D%d T%d reached %d/%d next %d due %d held role %d main %d mastery %d",
                GetSpeciesName(GetMonData(mon, MON_DATA_SPECIES)), GetMonData(mon, MON_DATA_LEVEL),
                Ascension_AffinityOf(affinity, 0), Ascension_AffinityOf(affinity, 1), Ascension_AffinityOf(affinity, 2),
                p.reached, p.total, p.next, p.due, p.heldByRole, p.heldInMainRole, p.heldByMastery);
        }
    }
    if (shown == 0)
        StringCopy(gStringVar4, COMPOUND_STRING("No Pokémon in the party."));
}
