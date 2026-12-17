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
#include "battle_main.h"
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
#include "pokemon_icon.h"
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
#define GRID_H 72            // 9 tiles: the details box below has 4 (PR #47 review)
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
    u8 iconSprite;              // F028c: the animated party icon (MAX_SPRITES: none)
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
    // Rows 1-3 (frame 0, 4), the grid 5-13 (its own navy panel, no frame), 15-18 (frame 14, 19).
    [WIN_HEAD] = {.bg = 0, .tilemapLeft = 1, .tilemapTop = 1,  .width = 28, .height = 3,  .paletteNum = TEXT_PAL, .baseBlock = 1},
    [WIN_GRID] = {.bg = 0, .tilemapLeft = 1, .tilemapTop = 5,  .width = 28, .height = 9,  .paletteNum = GRID_PAL, .baseBlock = 85},
    [WIN_INFO] = {.bg = 0, .tilemapLeft = 1, .tilemapTop = 15, .width = 28, .height = 4,  .paletteNum = TEXT_PAL, .baseBlock = 365},
    DUMMY_WIN_TEMPLATE,
};

static const u16 sTalentBackdrop = RGB(3, 5, 9);
// Standard menu palette: 1 white, 2 dark grey, 3 light grey, 4 red, 6 green, 8 blue.
// Transparent text background: close lines never cut into each other.
static const u8 sColorNormal[3] = {TEXT_COLOR_TRANSPARENT, 2, 3};
static const u8 sRoleColors[ASC_ROLE_COUNT][3] = {{TEXT_COLOR_TRANSPARENT, 4, 5}, {TEXT_COLOR_TRANSPARENT, 8, 9}, {TEXT_COLOR_TRANSPARENT, 6, 7}};
static const u8 sRoleBarColor[ASC_ROLE_COUNT] = {4, 8, 6};

// The grid's own palette (mockup B, F028c D051): a navy panel, text shades, greys for locked and
// not-taken nodes, the tick's green, and eight hues for move types (related types share one). The
// role headings use the red, blue and green hues.
enum
{
    GC_PANEL = 1, GC_RULE, GC_CREAM, GC_DARK, GC_GREY, GC_GREY_EDGE, GC_GREY_TEXT, GC_TICK, GC_YELLOW,
    GC_HUE_RED, GC_HUE_BLUE, GC_HUE_GREEN, GC_HUE_BROWN, GC_HUE_PURPLE, GC_HUE_PINK,
};
static const u16 sGridPalette[16] =
{
    RGB(3, 5, 9), RGB(3, 5, 9), RGB(10, 13, 18), RGB(30, 29, 26), RGB(3, 4, 7),
    RGB(8, 10, 14), RGB(14, 16, 20), RGB(21, 22, 24), RGB(8, 31, 10), RGB(30, 27, 8),
    RGB(29, 13, 11), RGB(13, 19, 31), RGB(14, 27, 12), RGB(23, 18, 10), RGB(21, 14, 27), RGB(30, 18, 25),
};
static const u8 sRoleLight[ASC_ROLE_COUNT] = {GC_HUE_RED, GC_HUE_BLUE, GC_HUE_GREEN};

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

// F028c (D051): a node's column comes from its level, about 10 levels a column.
static u32 LevelColumn(u32 level)
{
    if (level == TALENT_LEVEL_EGG)
        return 0;   // F065: an Egg only line starts in the first column
    return min(level / 10, MAX_COLS - 1);
}

// The next column along a line: its level's column, but always right of the one before.
static u32 LineColumn(u32 level, s32 prev)
{
    return min(max((s32)LevelColumn(level), prev + 1), MAX_COLS - 1);
}

static u32 AddGhost(struct TalentNodeView *nodes, u32 n, u32 role, u32 row, u32 level, u32 branch)
{
    struct TalentNodeView v = {0};
    v.isGhost = TRUE;
    v.role = role;
    v.level = level;
    v.branch = branch;
    v.node = 0xFF;
    v.row = v.lineRow = row;
    v.col = 0;
    v.state = TALENT_NODE_LOCKED;
    return AddNode(nodes, n, &v);
}

void AscensionTalents_BuildModel(struct Pokemon *mon, struct TalentNodeView *nodes, u8 *count, u8 *rows, u8 *roleRow)
{
    u32 species = GetMonData(mon, MON_DATA_SPECIES), level = GetMonData(mon, MON_DATA_LEVEL);
    u32 affinity = GetMonData(mon, MON_DATA_ASC_AFFINITY);
    const struct TalentTree *tree = &(*ASC_TREE(species));
    u32 n = 0, row = 0, role, i, j, k;
    u8 order[ASC_MAX_BRANCHES];
    u32 abilityTaken;
    struct AscGate gate;
    Ascension_MonGate(mon, &gate);
    Ascension_TalentAbilityWalk(mon, &gate, &abilityTaken);   // F066: the ability nodes it grew through

    for (role = 0; role < ASC_ROLE_COUNT; role++)
    {
        u32 lines = 0;
        s32 col;
        bool32 nextShown;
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
            u32 options = 1, choice;
            // The most options any node offers: the saved choice counts against each node's own
            // options, as in battle (PR #36 review).
            for (i = 0; i < br->nodeCount; i++)
                options = max(options, br->nodes[i].count);
            choice = Ascension_GetTalentChoice(mon, b) % options;
            nextShown = FALSE;
            col = -1;
            if (LevelColumn(br->nodes[0].level) > 0)   // a late line: a ghost in the first column
            {
                n = AddGhost(nodes, n, role, row, br->nodes[0].level, b);
                col = 0;
            }
            for (i = 0; i < br->nodeCount; i++)
            {
                const struct TalentNode *nd = &br->nodes[i];
                u32 taken = choice % nd->count, extra = 0, shown = nd->count;
                bool32 settled = (s32)i <= cur, isNext = !nextShown && (s32)i == cur + 1;
                // F048: a node continuing the fork shows only the taken option's move, and nothing
                // where that option does not change.
                if (nd->count > 1 && Ascension_NodeFollowsFork(species, b, i))
                {
                    const struct TalentNode *pv = &br->nodes[i - 1];
                    if (i > 0 && pv->moves[choice % pv->count] == nd->moves[taken])
                        continue;
                    shown = 1;
                }
                col = LineColumn(nd->level, col);
                // The option taken (or, before the fork, the first) on the line's row; the others
                // below it in the same column, each joining the line's next node.
                for (k = 0; k < shown; k++)
                {
                    u32 option = (k == 0) ? taken : (k <= taken ? k - 1 : k);
                    struct TalentNodeView v = {0};
                    v.id = nd->moves[option];
                    v.role = role;
                    v.level = nd->level;
                    v.branch = b;
                    v.node = i;
                    v.lineRow = row;
                    v.row = row + (k == 0 ? 0 : ++extra);
                    v.col = col;
                    v.reached = settled && k == 0;
                    if (v.reached)
                        v.state = TALENT_NODE_REACHED;
                    else if (settled)
                        v.state = TALENT_NODE_NOT_TAKEN;
                    else if (isNext)
                        v.state = TALENT_NODE_NEXT;
                    else
                        v.state = TALENT_NODE_LOCKED;
                    n = AddNode(nodes, n, &v);
                }
                if (isNext)
                    nextShown = TRUE;
            }
            row += options;
        }
        // Abilities: one row of diamonds, in level order, in columns by level.
        col = -1;
        nextShown = FALSE;
        for (k = 0; k < 100; k++)   // levels 0-99, so the row is in level order
        {
            for (i = 0; i < tree->abilityCount; i++)
            {
                const struct TalentAbilityNode *an = &tree->abilities[i];
                struct TalentNodeView v = {0};
                if (an->role != role || an->level != k)
                    continue;
                if (col < 0 && LevelColumn(an->level) > 0)
                {
                    n = AddGhost(nodes, n, role, row, an->level, 0xFF);
                    col = 0;
                }
                col = LineColumn(an->level, col);
                v.isAbility = TRUE;
                v.id = an->ability;
                v.role = role;
                v.level = an->level;
                v.branch = 0xFF;
                v.node = 0xFF;
                v.row = v.lineRow = row;
                v.col = col;
                v.reached = an->level <= level && Ascension_AffinityOf(affinity, role) >= Ascension_AffinityForLevel(an->level);
                if (v.reached && !(abilityTaken & (1u << i)))
                    v.state = TALENT_NODE_NOT_TAKEN;   // F066: it grows from an ability it doesn't have
                else if (v.reached)
                    v.state = TALENT_NODE_REACHED;
                else if (!nextShown)
                    v.state = TALENT_NODE_NEXT, nextShown = TRUE;
                else
                    v.state = TALENT_NODE_LOCKED;
                n = AddNode(nodes, n, &v);
            }
        }
        if (col >= 0)
            row++;
    }
    *count = n;
    *rows = row;
}

// ---- drawing
// F028c (D051): the header. The Pokémon's animated party icon at the top left; name and level; the
// leading role's name in its colour; and one bar split by colour in proportion to the three roles.
#define HEAD_TEXT_X 34
#define LEAN_BAR_W (GRID_W - HEAD_TEXT_X - 8)

static void DestroyIcon(void)
{
    if (sTalents->iconSprite < MAX_SPRITES)
        FreeAndDestroyMonIconSprite(&gSprites[sTalents->iconSprite]);
    sTalents->iconSprite = MAX_SPRITES;
}

static void CreateIcon(struct Pokemon *mon)
{
    DestroyIcon();
    sTalents->iconSprite = CreateMonIcon(GetMonData(mon, MON_DATA_SPECIES), SpriteCB_MonIcon, 24, 20, 0,
                                         GetMonData(mon, MON_DATA_PERSONALITY));
    if (sTalents->iconSprite < MAX_SPRITES)
        gSprites[sTalents->iconSprite].oam.priority = 0;
}

static void DrawHeader(void)
{
    struct Pokemon *mon = CurrentMon();
    u32 affinity = GetMonData(mon, MON_DATA_ASC_AFFINITY), lead = Ascension_LeadingRole(affinity), role;
    u32 total = Ascension_AffinityTotal(affinity), x = HEAD_TEXT_X;
    u8 *s = gStringVar4;
    FillWindowPixelBuffer(WIN_HEAD, PIXEL_FILL(1));
    GetMonNickname(mon, gStringVar1);
    s = StringCopy(s, gStringVar1);
    s = StringAppend(s, COMPOUND_STRING("  Lv. "));
    s = ConvertIntToDecimalStringN(s, GetMonData(mon, MON_DATA_LEVEL), STR_CONV_MODE_LEFT_ALIGN, 3);
    StringAppend(s, COMPOUND_STRING("   Leaning: "));
    AddTextPrinterParameterized3(WIN_HEAD, FONT_SMALL, x, 0, sColorNormal, TEXT_SKIP_DRAW, gStringVar4);
    x += GetStringWidth(FONT_SMALL, gStringVar4, 0);
    AddTextPrinterParameterized3(WIN_HEAD, FONT_SMALL, x, 0, lead == ASC_ROLE_COUNT ? sColorNormal : sRoleColors[lead], TEXT_SKIP_DRAW,
                                 lead == ASC_ROLE_COUNT ? COMPOUND_STRING("Balanced") : gAscRoleNames[lead]);
    // The bar: each role's share of the Pokémon's affinity, in its colour.
    FillWindowPixelRect(WIN_HEAD, PIXEL_FILL(3), HEAD_TEXT_X, 15, LEAN_BAR_W, 5);
    if (total > 0)
    {
        u32 at = HEAD_TEXT_X, used = 0;
        for (role = 0; role < ASC_ROLE_COUNT; role++)
        {
            u32 value = Ascension_AffinityOf(affinity, role), w;
            used += value;
            w = (role == ASC_ROLE_COUNT - 1) ? HEAD_TEXT_X + LEAN_BAR_W - at : HEAD_TEXT_X + used * LEAN_BAR_W / total - at;
            if (w > 0 && value > 0)
                FillWindowPixelRect(WIN_HEAD, PIXEL_FILL(sRoleBarColor[role]), at, 15, w, 5);
            at += w;
        }
    }
    PutWindowTilemap(WIN_HEAD);
    CopyWindowToVram(WIN_HEAD, COPYWIN_FULL);
}

// A node's label (D044, D051): a reached node's full name; "???" for the next and later ones; a
// ghost shows its line's starting level.
static void NodeName(const struct TalentNodeView *node, u8 *dest)
{
    if (node->isGhost)
    {
        dest = StringCopy(dest, COMPOUND_STRING("Lv "));
        ConvertIntToDecimalStringN(dest, node->level, STR_CONV_MODE_LEFT_ALIGN, 3);
    }
    else if (node->state == TALENT_NODE_LOCKED || node->state == TALENT_NODE_NEXT)
        StringCopy(dest, COMPOUND_STRING("???"));
    else if (node->isAbility)
        StringCopy(dest, gAbilitiesInfo[node->id].name);
    else
        StringCopy(dest, GetMoveName(node->id));
}

#define DIAMOND_W 9   // an ability's diamond, before its name
#define TICK_W 7      // the green tick after a learned node's name

static u32 NodeWidth(const struct TalentNodeView *node)
{
    NodeName(node, gStringVar1);
    return GetStringWidth(FONT_SMALL_NARROW, gStringVar1, 0) + (node->isAbility ? DIAMOND_W + 1 : 6)
         + (node->reached ? TICK_W : 0);
}

// F028c (D051): rows have room around each role section: a heading row is taller (space above it,
// and under the name).
#define HEAD_ROW_H 20
static u32 RowHeight(u32 row)
{
    u32 role;
    for (role = 0; role < ASC_ROLE_COUNT; role++)
        if (sTalents->roleRow[role] == row)
            return HEAD_ROW_H;
    return ROW_H;
}

static s32 RowYFrom(u32 first, u32 row)
{
    s32 y = 2;
    u32 r;
    for (r = first; r < row; r++)
        y += RowHeight(r);
    return y;
}

static s32 RowY(u32 row)
{
    return row >= sTalents->firstRow ? RowYFrom(sTalents->firstRow, row) : -100;
}

static bool32 RowFits(u32 first, u32 row)
{
    return row >= first && RowYFrom(first, row) + (s32)RowHeight(row) - 2 <= GRID_H;
}

static bool32 RowShows(u32 row)
{
    return RowFits(sTalents->firstRow, row);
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
    for (c = 0; c < MAX_COLS; c++)   // an empty column (a gap in levels) still leaves a short stretch
        if (sTalents->colW[c] == 0)
            sTalents->colW[c] = 8;
    sTalents->colX[0] = FIRST_X;
    for (c = 1; c < MAX_COLS; c++)
        sTalents->colX[c] = sTalents->colX[c - 1] + sTalents->colW[c - 1] + COL_GAP;
    // The furthest right the view needs to start for the last column to show whole.
    sTalents->maxFirstCol = 0;
    while (sTalents->maxFirstCol + 1 < sTalents->cols
        && sTalents->colX[sTalents->cols - 1] + sTalents->colW[sTalents->cols - 1]
           - (sTalents->colX[sTalents->maxFirstCol] - FIRST_X) > RIGHT_LIMIT)
        sTalents->maxFirstCol++;
    // The furthest down the view needs to start for the last row to show.
    sTalents->maxFirstRow = 0;
    while (sTalents->rows > 0 && sTalents->maxFirstRow + 1 < sTalents->rows && !RowFits(sTalents->maxFirstRow, sTalents->rows - 1))
        sTalents->maxFirstRow++;
}

static s32 ViewX(u32 col)
{
    return (s32)sTalents->colX[col] - (s32)(sTalents->colX[sTalents->firstCol] - FIRST_X);
}

static bool32 ColumnShows(u32 col)
{
    return col >= sTalents->firstCol && col < MAX_COLS && ViewX(col) + sTalents->colW[col] <= RIGHT_LIMIT;
}

static bool32 NodeShows(u32 i)
{
    return RowShows(sTalents->nodes[i].row) && ColumnShows(sTalents->nodes[i].col);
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

// F028c: a node's predecessors along its line: the node before it (every option, after a fork), or
// the ghost marking where a late line starts. Returns how many it found (up to `max`).
static u32 Predecessors(u32 i, s32 *out, u32 max)
{
    const struct TalentNodeView *node = &sTalents->nodes[i];
    u32 j, n = 0;
    if (node->isGhost)
        return 0;
    for (j = 0; j < sTalents->count && n < max; j++)
    {
        const struct TalentNodeView *p = &sTalents->nodes[j];
        if (p->role != node->role)
            continue;
        if (node->isAbility)
        {
            // The first ability after a ghost on the same row.
            if (p->isGhost && p->row == node->row && p->branch == 0xFF)
            {
                u32 k;
                bool32 first = TRUE;
                for (k = 0; k < sTalents->count; k++)
                    if (sTalents->nodes[k].isAbility && sTalents->nodes[k].row == node->row && sTalents->nodes[k].col < node->col)
                        first = FALSE;
                if (first)
                    out[n++] = j;
            }
            continue;
        }
        if (p->branch != node->branch || p->isAbility)
            continue;
        if ((node->node == 0 && p->isGhost) || (!p->isGhost && p->node + 1 == node->node))
            out[n++] = j;
    }
    return n;
}

static void Arrowhead(s32 x, s32 y, u32 color)
{
    GridRect(x - 4, y - 2, 1, 5, color);
    GridRect(x - 3, y - 1, 1, 3, color);
    GridRect(x - 2, y, 1, 1, color);
}

static void Line(s32 x, s32 y, s32 w, u32 color, bool32 dotted)
{
    s32 k;
    if (!dotted)
    {
        GridRect(x, y, w, 1, color);
        return;
    }
    for (k = 0; k < w; k += 2)
        GridRect(x + k, y, 1, 1, color);
}

static void DrawConnectors(u32 i)
{
    const struct TalentNodeView *node = &sTalents->nodes[i];
    s32 preds[4], x = ViewX(node->col), y = RowY(node->row) + BOX_H / 2;
    u32 color = (node->state == TALENT_NODE_REACHED || node->state == TALENT_NODE_NEXT) ? sRoleLight[node->role] : GC_GREY_EDGE;
    u32 n = Predecessors(i, preds, ARRAY_COUNT(preds)), k;
    for (k = 0; k < n; k++)
    {
        const struct TalentNodeView *p = &sTalents->nodes[preds[k]];
        s32 fromX = ColumnShows(p->col) ? ViewX(p->col) + sTalents->nodeW[preds[k]] : 0;
        s32 fromY = RowY(p->row) + BOX_H / 2;
        bool32 dotted = p->isGhost;
        if (fromY == y)
        {
            Line(fromX, y, x - 2 - fromX, color, dotted);
        }
        else
        {
            s32 bendX = x - 7;   // across, then up or down into the node (a fork's option rejoining)
            Line(fromX, fromY, bendX - fromX, color, dotted);
            GridRect(bendX, min(fromY, y), 1, abs(y - fromY) + 1, color);
            GridRect(bendX, y, x - 2 - bendX, 1, color);
        }
    }
    if (n > 0)
        Arrowhead(x, y, color);
}

// F028c (D051): a visible node whose line goes on beyond the right edge draws its arrow to the edge.
static void DrawOffscreenArrow(u32 i)
{
    const struct TalentNodeView *node = &sTalents->nodes[i];
    u32 j;
    for (j = 0; j < sTalents->count; j++)
    {
        s32 preds[4], k, n;
        if (ColumnShows(sTalents->nodes[j].col) || sTalents->nodes[j].col <= node->col)
            continue;
        n = Predecessors(j, preds, ARRAY_COUNT(preds));
        for (k = 0; k < n; k++)
        {
            if (preds[k] == (s32)i)
            {
                s32 x = ViewX(node->col) + sTalents->nodeW[i], y = RowY(node->row) + BOX_H / 2;
                u32 color = node->state == TALENT_NODE_REACHED ? sRoleLight[node->role] : GC_GREY_EDGE;
                Line(x, y, RIGHT_LIMIT + 4 - x, color, node->isGhost);
                Arrowhead(RIGHT_LIMIT + 6, y, color);
                return;
            }
        }
    }
}

// F028c (D051): a move's box in its type's hue (the grid palette has 8, shared by related types).
static u32 TypeHue(u32 move)
{
    switch (GetMoveType(move))
    {
    case TYPE_FIRE: case TYPE_FIGHTING:                 return GC_HUE_RED;
    case TYPE_WATER: case TYPE_ICE: case TYPE_DRAGON:   return GC_HUE_BLUE;
    case TYPE_GRASS: case TYPE_BUG:                     return GC_HUE_GREEN;
    case TYPE_ELECTRIC:                                 return GC_YELLOW;
    case TYPE_GROUND: case TYPE_ROCK:                   return GC_HUE_BROWN;
    case TYPE_POISON: case TYPE_GHOST: case TYPE_DARK:  return GC_HUE_PURPLE;
    case TYPE_PSYCHIC: case TYPE_FAIRY:                 return GC_HUE_PINK;
    default:                                            return GC_CREAM;   // Normal, Flying, Steel
    }
}

static void DrawTick(s32 x, s32 y)
{
    static const u8 sTick[5] = {0x01, 0x02, 0x14, 0x08, 0x00};   // a 5x4 check mark, bit 0 = right
    u32 r, c;
    for (r = 0; r < 4; r++)
        for (c = 0; c < 5; c++)
            if (sTick[r] & (0x10 >> c))
            {
                GridRect(x + c, y + r + 1, 1, 1, GC_DARK);   // a shadow, so it shows on green too
                GridRect(x + c, y + r, 1, 1, GC_TICK);
            }
}

static void DrawNode(u32 i)
{
    const struct TalentNodeView *node = &sTalents->nodes[i];
    s32 x = ViewX(node->col), y = RowY(node->row), w = sTalents->nodeW[i];
    u8 color[3] = {TEXT_COLOR_TRANSPARENT, GC_DARK, GC_PANEL};
    u32 fill, edge;
    NodeName(node, gStringVar1);
    if (node->isGhost)
    {
        GridRect(x, y, w, 1, GC_GREY_EDGE);   // an outline only
        GridRect(x, y + BOX_H - 1, w, 1, GC_GREY_EDGE);
        GridRect(x, y, 1, BOX_H, GC_GREY_EDGE);
        GridRect(x + w - 1, y, 1, BOX_H, GC_GREY_EDGE);
        color[1] = GC_GREY_TEXT;
        AddTextPrinterParameterized3(WIN_GRID, FONT_SMALL_NARROW, x + 3, y + TEXT_DY, color, TEXT_SKIP_DRAW, gStringVar1);
        return;
    }
    switch (node->state)
    {
    case TALENT_NODE_REACHED:   fill = edge = TypeHue(node->id); color[1] = GC_DARK; break;
    case TALENT_NODE_NEXT:      fill = GC_GREY; edge = GC_YELLOW; color[1] = GC_CREAM; break;
    default:                    fill = GC_GREY; edge = GC_GREY_EDGE; color[1] = GC_GREY_TEXT; break;
    }
    color[2] = fill;
    if (node->isAbility)
    {
        DrawDiamond(x, y + 2, node->state == TALENT_NODE_REACHED ? sRoleLight[node->role] : (node->state == TALENT_NODE_NEXT ? GC_YELLOW : GC_GREY_EDGE));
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
    if (node->reached)
        DrawTick(x + w - TICK_W, y + 3);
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
        s32 y;
        if (!RowShows(r))
            continue;
        y = RowY(r);
        if (r > sTalents->firstRow)
            GridRect(0, y + 1, GRID_W, 1, GC_RULE);   // between role sections
        AddTextPrinterParameterized3(WIN_GRID, FONT_SMALL_NARROW, 4, y + 4 + TEXT_DY, color, TEXT_SKIP_DRAW, gAscRoleNames[role]);
        GridRect(4, y + 4 + BOX_H - 1, GetStringWidth(FONT_SMALL_NARROW, gAscRoleNames[role], 0), 1, sRoleLight[role]);
    }
    for (i = 0; i < sTalents->count; i++)
        if (NodeShows(i))
            DrawConnectors(i);
    for (i = 0; i < sTalents->count; i++)
        if (NodeShows(i))
            DrawOffscreenArrow(i);
    for (i = 0; i < sTalents->count; i++)
        if (NodeShows(i))
            DrawNode(i);
    PutWindowTilemap(WIN_GRID);
    CopyWindowToVram(WIN_GRID, COPYWIN_FULL);
}

// F028c (D051): the details box lists each requirement on its own, green when met, red when not.
static const u8 sColorMet[3] = {TEXT_COLOR_TRANSPARENT, 6, 7};
static const u8 sColorUnmet[3] = {TEXT_COLOR_TRANSPARENT, 4, 5};

// Three lines, 8 px apart, in a 32-pixel window, so the third line's descenders show (PR #47 review).
#define INFO_Y(line) ((line) * 8)

static u32 InfoPrint(u32 x, u32 y, const u8 *color, const u8 *text)
{
    AddTextPrinterParameterized3(WIN_INFO, FONT_SMALL_NARROW, x, y, color, TEXT_SKIP_DRAW, text);
    return x + GetStringWidth(FONT_SMALL_NARROW, text, 0);
}

static void DrawInfo(void)
{
    struct Pokemon *mon = CurrentMon();
    const struct TalentNodeView *node = sTalents->count ? &sTalents->nodes[sTalents->cursor] : NULL;
    u8 *s = gStringVar4;
    u32 x;
    FillWindowPixelBuffer(WIN_INFO, PIXEL_FILL(1));
    if (node == NULL || node->isGhost)
    {
        InfoPrint(2, INFO_Y(0), sColorNormal, COMPOUND_STRING("No talent tree."));
    }
    else
    {
        // Line 1: the name (or ???), and its type and role once known.
        NodeName(node, gStringVar1);
        s = StringCopy(s, gStringVar1);
        s = StringAppend(s, COMPOUND_STRING("  ("));
        if (!node->isAbility && node->state != TALENT_NODE_LOCKED && node->state != TALENT_NODE_NEXT)
        {
            s = StringAppend(s, gTypesInfo[GetMoveType(node->id)].name);
            s = StringAppend(s, COMPOUND_STRING(", "));
        }
        s = StringAppend(s, gAscRoleNames[node->role]);
        StringAppend(s, node->isAbility ? COMPOUND_STRING(" ability)") : COMPOUND_STRING(")"));
        InfoPrint(2, INFO_Y(0), sColorNormal, gStringVar4);
        if (node->state == TALENT_NODE_NOT_TAKEN)
        {
            InfoPrint(2, INFO_Y(1), sColorNormal, node->isAbility ? COMPOUND_STRING("Not taken: it grows from an ability it doesn't have.")
                                                                : COMPOUND_STRING("Not taken: its line went the other way here."));
        }
        else if (node->reached)
        {
            InfoPrint(2, INFO_Y(1), sColorMet, node->isAbility ? COMPOUND_STRING("Unlocked: its latest ability is the one it has.")
                                                        : COMPOUND_STRING("Learned."));
        }
        else
        {
            // Line 2: level and role affinity; line 3: mastery (an upgrade along a line).
            u32 level = GetMonData(mon, MON_DATA_LEVEL);
            u32 affinity = Ascension_AffinityOf(GetMonData(mon, MON_DATA_ASC_AFFINITY), node->role);
            u32 needAffinity = node->isAbility ? Ascension_AffinityForLevel(node->level)
                             : Ascension_NodeNeedAffinity(GetMonData(mon, MON_DATA_SPECIES), node->branch, node->node);
            if (node->level == TALENT_LEVEL_EGG)   // F065: only hatching with the move reaches it
            {
                StringCopy(gStringVar4, COMPOUND_STRING("Egg move"));
            }
            else
            {
                s = StringCopy(gStringVar4, COMPOUND_STRING("Level "));
                s = ConvertIntToDecimalStringN(s, node->level, STR_CONV_MODE_LEFT_ALIGN, 3);
                s = StringAppend(s, COMPOUND_STRING(" (now "));
                s = ConvertIntToDecimalStringN(s, level, STR_CONV_MODE_LEFT_ALIGN, 3);
                StringAppend(s, COMPOUND_STRING(")"));
            }
            x = InfoPrint(2, INFO_Y(1), level >= node->level ? sColorMet : sColorUnmet, gStringVar4);
            x = InfoPrint(x, INFO_Y(1), sColorNormal, COMPOUND_STRING("   "));
            s = StringCopy(gStringVar4, gAscRoleNames[node->role]);
            s = StringAppend(s, COMPOUND_STRING(" "));
            s = ConvertIntToDecimalStringN(s, needAffinity, STR_CONV_MODE_LEFT_ALIGN, 3);
            s = StringAppend(s, COMPOUND_STRING(" (has "));
            s = ConvertIntToDecimalStringN(s, affinity, STR_CONV_MODE_LEFT_ALIGN, 3);
            StringAppend(s, COMPOUND_STRING(")"));
            InfoPrint(x, INFO_Y(1), affinity >= needAffinity ? sColorMet : sColorUnmet, gStringVar4);
            if (!node->isAbility && Ascension_NodeNeedPips(GetMonData(mon, MON_DATA_SPECIES), node->branch, node->node) > 0)
            {
                u32 pips = Ascension_GetBranchPips(mon, node->branch);
                u32 needPips = Ascension_NodeNeedPips(GetMonData(mon, MON_DATA_SPECIES), node->branch, node->node);
                s = StringCopy(gStringVar4, COMPOUND_STRING("Mastery "));
                s = ConvertIntToDecimalStringN(s, pips, STR_CONV_MODE_LEFT_ALIGN, 1);
                s = StringAppend(s, COMPOUND_STRING("/"));
                s = ConvertIntToDecimalStringN(s, needPips, STR_CONV_MODE_LEFT_ALIGN, 1);
                StringAppend(s, COMPOUND_STRING(" pips (use this line's moves)"));
                InfoPrint(2, INFO_Y(2), pips >= needPips ? sColorMet : sColorUnmet, gStringVar4);
            }
        }
    }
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
    sTalents->arrowsV = AddScrollIndicatorArrowPairParameterized(SCROLL_ARROW_UP, 227, 45, 108, sTalents->maxFirstRow, ARROW_TAG_V, ARROW_TAG_V, &sTalents->firstRow);
}

static void Rebuild(void)
{
    u32 i;
    AscensionTalents_BuildModel(CurrentMon(), sTalents->nodes, &sTalents->count, &sTalents->rows, sTalents->roleRow);
    sTalents->cursor = 0;
    for (i = 0; i < sTalents->count; i++)   // the first real node (never a ghost)
        if (!sTalents->nodes[i].isGhost)
        {
            sTalents->cursor = i;
            break;
        }
    sTalents->firstCol = 0;
    sTalents->firstRow = 0;
    LayoutColumns();
    AddArrows();
    CreateIcon(CurrentMon());
    DrawHeader();
    DrawGrid();
    DrawInfo();
}

// ---- input (D044): the cursor moves left/right along a row and up/down to the nearest node in the
// next row that has one; the view scrolls a column or a row at a time to keep it in sight. Ghosts
// are never selected (F028c).
static s32 FindVertical(const struct TalentNodeView *cur, s32 dir)
{
    // F034c (owner playtest): stay in the same column if any row that way has a node there; else
    // the nearest column. Rows are a tie-break, so the cursor doesn't jump across the tree.
    s32 i, best = -1, bestScore = 0x7FFFFFFF;
    for (i = 0; i < sTalents->count; i++)
    {
        const struct TalentNodeView *n = &sTalents->nodes[i];
        s32 rowDist = ((s32)n->row - (s32)cur->row) * dir, score;
        if (n->isGhost || rowDist <= 0)
            continue;
        score = abs((s32)n->col - (s32)cur->col) * 256 + rowDist;
        if (score < bestScore)
        {
            best = i;
            bestScore = score;
        }
    }
    return best;
}

// The nearest node (in any row) in the next column that has one, that way: at the end of its row
// the cursor goes on into the rest of the tree (D044).
static s32 FindInColumn(const struct TalentNodeView *cur, s32 dir)
{
    s32 col, i, best, bestDist;
    for (col = (s32)cur->col + dir; col >= 0 && col < MAX_COLS; col += dir)
    {
        best = -1;
        bestDist = 0x7FFF;
        for (i = 0; i < sTalents->count; i++)
        {
            s32 d = abs((s32)sTalents->nodes[i].row - (s32)cur->row);
            if (sTalents->nodes[i].col == col && !sTalents->nodes[i].isGhost && d < bestDist)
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

// Along the line: left to the node before (not a ghost), right to the next on the line's row.
static s32 AlongLine(u32 cursor, s32 dir)
{
    s32 preds[4];
    u32 n, j;
    if (dir < 0)
    {
        n = Predecessors(cursor, preds, ARRAY_COUNT(preds));
        for (j = 0; j < n; j++)
            if (!sTalents->nodes[preds[j]].isGhost && sTalents->nodes[preds[j]].row == sTalents->nodes[preds[j]].lineRow)
                return preds[j];
        return -1;
    }
    for (j = 0; j < sTalents->count; j++)
    {
        n = Predecessors(j, preds, ARRAY_COUNT(preds));
        while (n-- > 0)
            if (preds[n] == (s32)cursor && sTalents->nodes[j].row == sTalents->nodes[j].lineRow)
                return j;
    }
    return -1;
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
    while (!RowShows(row) && sTalents->firstRow < sTalents->maxFirstRow)
        sTalents->firstRow++;
    if (node->col < sTalents->firstCol)
        sTalents->firstCol = node->col;
    while (!ColumnShows(node->col) && sTalents->firstCol < sTalents->maxFirstCol)
        sTalents->firstCol++;
}

static void MoveCursor(s32 next)
{
    if (next < 0 || next == sTalents->cursor || sTalents->nodes[next].isGhost)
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
    DestroyIcon();
    FreeMonIconPalettes();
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
        MoveCursor(AlongLine(sTalents->cursor, -1) >= 0 ? AlongLine(sTalents->cursor, -1) : FindInColumn(cur, -1));
    else if (JOY_NEW(DPAD_RIGHT))
        MoveCursor(AlongLine(sTalents->cursor, 1) >= 0 ? AlongLine(sTalents->cursor, 1) : FindInColumn(cur, 1));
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
        LoadMonIconPalettes();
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
    sTalents->iconSprite = MAX_SPRITES;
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
    u32 lineCounted = 0;
    u32 species = GetMonData(mon, MON_DATA_SPECIES);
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
        if (node->state == TALENT_NODE_NOT_TAKEN || node->isGhost)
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
        if (Ascension_AffinityOf(affinity, node->role) < (node->isAbility ? Ascension_AffinityForLevel(node->level)
                                                              : Ascension_NodeNeedAffinity(species, node->branch, node->node)))
        {
            pacing->heldByRole++;
            if (node->role == Ascension_LeadingRole(affinity))
                pacing->heldInMainRole++;
        }
        if (!node->isAbility && node->node > 0
         && Ascension_GetBranchPips(mon, node->branch) < Ascension_NodeNeedPips(species, node->branch, node->node))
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
