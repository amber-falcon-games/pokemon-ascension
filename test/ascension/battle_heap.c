#include "global.h"
#include "test/test.h"
#include "battle_anim.h"
#include "decompress.h"
#include "constants/battle_anim.h"

// Playtest crash (switching in Solarush, whose ability sets Electric Terrain, after a Mega
// Evolution): the terrain's move background was smol-compressed, and smol needs a scratch buffer
// from the heap (10,904 B for Electric Terrain, 13,024 B for Grassy). With 32-move battles the
// battle heap has about 9 KB free, so the game ran out of memory. Move backgrounds are now LZ77,
// which decompresses straight to VRAM with no heap at all.

TEST("Battle heap: every move background image decompresses without the heap (LZ77)")
{
    u32 i;
    for (i = 0; i < BG_COUNT; i++)
    {
        const u8 *image = (const u8 *)gBattleAnimBackgroundTable[i].image;
        if (image == NULL)
            continue;
        EXPECT_EQ(image[0], 0x10);   // LZ77 header: no smol scratch buffer
    }
}
