#include "global.h"
#include "ascension_pc_link.h"
#include "constants/items.h"
#include "item.h"
#include "test/test.h"

// Pokémon Ascension F053 (owner request): the Storage aide's path finder and the
// Start menu STORAGE entry.

// The Pokémon Center 1F layout (14x9): 1 = wall or counter. The aide starts on
// the door (7,8) and must reach the tile behind a player using the PC from (10,2).
static const u8 sCenter[9][14] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {0,0,0,0,1,1,1,0,1,1,0,0,0,0},
    {0,0,0,0,1,1,1,1,1,1,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {1,0,0,0,0,0,0,0,0,0,0,1,1,0},
    {0,0,0,0,0,0,0,0,0,0,0,1,1,0},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,1},
};

static s32 Walk(const u8 *grid, u32 w, u32 sx, u32 sy, const u8 *dirs, s32 len, u32 *ex, u32 *ey)
{
    static const s8 dx[4] = { 0, 0, -1, 1 }, dy[4] = { 1, -1, 0, 0 };
    s32 i, x = sx, y = sy;
    for (i = 0; i < len; i++)
    {
        x += dx[dirs[i]];
        y += dy[dirs[i]];
        if (grid[y * w + x])
            return -1; // walked into a wall
    }
    *ex = x;
    *ey = y;
    return 0;
}

TEST("F053: the aide finds the shortest path from the Center door to behind the player")
{
    u8 dirs[ASC_PC_LINK_MAX_PATH];
    u32 ex = 0, ey = 0;
    s32 len = AscPcLink_FindPath(&sCenter[0][0], 14, 9, 7, 8, 10, 3, dirs, ASC_PC_LINK_MAX_PATH);
    EXPECT_EQ(len, 8); // 3 across + 5 up
    EXPECT_EQ(Walk(&sCenter[0][0], 14, 7, 8, dirs, len, &ex, &ey), 0);
    EXPECT_EQ(ex, 10);
    EXPECT_EQ(ey, 3);
}

TEST("F053: the aide walks around other people standing in the way")
{
    u8 grid[9][14];
    u8 dirs[ASC_PC_LINK_MAX_PATH];
    u32 ex = 0, ey = 0;
    s32 len;
    memcpy(grid, sCenter, sizeof(grid));
    grid[6][10] = 1; // NPCs as in Oldale and Rustboro
    grid[4][9] = 1;  // and Ever Grande
    grid[2][10] = 1; // the player
    len = AscPcLink_FindPath(&grid[0][0], 14, 9, 7, 8, 10, 3, dirs, ASC_PC_LINK_MAX_PATH);
    EXPECT_EQ(len, 8); // still 8: across row 5, then up column 10
    EXPECT_EQ(Walk(&grid[0][0], 14, 7, 8, dirs, len, &ex, &ey), 0);
    EXPECT_EQ(ex, 10);
    EXPECT_EQ(ey, 3);
}

TEST("F053: no path, a walled goal or a path that is too long gives -1")
{
    u8 grid[9][14];
    u8 dirs[ASC_PC_LINK_MAX_PATH];
    memcpy(grid, sCenter, sizeof(grid));
    grid[2][10] = 1; grid[4][10] = 1; grid[3][11] = 1; // (10,3) closed in: player N, counter W
    EXPECT_EQ(AscPcLink_FindPath(&grid[0][0], 14, 9, 7, 8, 10, 3, dirs, ASC_PC_LINK_MAX_PATH), -1);
    EXPECT_EQ(AscPcLink_FindPath(&sCenter[0][0], 14, 9, 7, 8, 5, 3, dirs, ASC_PC_LINK_MAX_PATH), -1);
    EXPECT_EQ(AscPcLink_FindPath(&sCenter[0][0], 14, 9, 7, 8, 10, 3, dirs, 7), -1);
    EXPECT_EQ(AscPcLink_FindPath(&sCenter[0][0], 30, 30, 7, 8, 10, 3, dirs, 40), -1); // map too large
}

TEST("F053: STORAGE appears in the Start menu only with the Box Link")
{
    RemoveBagItem(ITEM_POKEMON_BOX_LINK, 999);
    EXPECT_EQ(Ascension_StartMenuHasStorage(), FALSE);
    AddBagItem(ITEM_POKEMON_BOX_LINK, 1);
    EXPECT_EQ(Ascension_StartMenuHasStorage(), TRUE);
    RemoveBagItem(ITEM_POKEMON_BOX_LINK, 1);
}
