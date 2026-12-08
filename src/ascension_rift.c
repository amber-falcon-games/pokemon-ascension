// Pokémon Ascension F035g (owner playtest a049): the rift Iron Valiant returns through. Replaces the
// red orb: a small vortex grows to the size of a Pokémon and turns; Iron Valiant walks into it and
// turns white; a white flash; both gone.
//   special Ascension_RQ_PortalOpen       VAR_0x8005/0x8006: map coordinates; grows over ~32 frames
//   special Ascension_RQ_WhitenObject     VAR_0x8007: local id; its palette goes white over ~24 frames
//   special Ascension_RQ_PortalClose      removes the vortex
#include "global.h"
#include "ascension_relic_quest.h"
#include "decompress.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "fieldmap.h"
#include "util.h"
#include "palette.h"
#include "sprite.h"
#include "task.h"
#include "trig.h"
#include "constants/rgb.h"

#define TAG_RIFT_VORTEX 0xD7C0

static const u32 sVortexGfx[] = INCGFX_U32("graphics/ascension/rift_vortex.png", ".4bpp");
static const u16 sVortexPal[] = INCGFX_U16("graphics/ascension/rift_vortex.png", ".gbapal");

static const struct OamData sOam_Vortex =
{
    .affineMode = ST_OAM_AFFINE_DOUBLE,
    .shape = SPRITE_SHAPE(32x32),
    .size = SPRITE_SIZE(32x32),
    .priority = 2,
};

static void SpriteCB_Vortex(struct Sprite *sprite);

static const struct SpriteTemplate sVortexTemplate =
{
    .tileTag = TAG_RIFT_VORTEX,
    .paletteTag = TAG_RIFT_VORTEX,
    .oam = &sOam_Vortex,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCB_Vortex,
};

static EWRAM_DATA u8 sVortexSpritePlus1 = 0;   // sprite id + 1; 0: none

#define sGrow  data[0]   // 0..32: the scale grows to full size
#define sAngle data[1]

static void SpriteCB_Vortex(struct Sprite *sprite)
{
    s32 scale, s, c;
    if (sprite->sGrow < 32)
        sprite->sGrow++;
    sprite->sAngle = (sprite->sAngle + 6) & 0xFF;
    // Affine matrices take the inverse scale (0x100 = full size). Small at first: a large inverse.
    scale = 0x100 * 32 / max(sprite->sGrow, 1);
    s = Sin2(sprite->sAngle * 360 / 256);
    c = Cos2(sprite->sAngle * 360 / 256);
    SetOamMatrix(sprite->oam.matrixNum, (c * scale) >> 12, (-s * scale) >> 12, (s * scale) >> 12, (c * scale) >> 12);
}

void Ascension_RQ_PortalOpen(void)
{
    struct SpriteSheet sheet = {sVortexGfx, sizeof(sVortexGfx), TAG_RIFT_VORTEX};
    struct SpritePalette pal = {sVortexPal, TAG_RIFT_VORTEX};
    s16 x = gSpecialVar_0x8005 + MAP_OFFSET, y = gSpecialVar_0x8006 + MAP_OFFSET;
    u8 spriteId;

    Ascension_RQ_PortalClose();
    LoadSpriteSheet(&sheet);
    LoadSpritePalette(&pal);
    SetSpritePosToOffsetMapCoords(&x, &y, 8, 0);   // centred on the tile, over a Pokémon's body
    spriteId = CreateSprite(&sVortexTemplate, x, y, 0xFE);   // behind the Pokémon that walks into it
    if (spriteId == MAX_SPRITES)
        return;
    gSprites[spriteId].coordOffsetEnabled = TRUE;
    gSprites[spriteId].affineAnimPaused = TRUE;   // the callback sets the matrix itself
    gSprites[spriteId].sGrow = 0;
    gSprites[spriteId].sAngle = 0;
    SpriteCB_Vortex(&gSprites[spriteId]);
    sVortexSpritePlus1 = spriteId + 1;
}

void Ascension_RQ_PortalClose(void)
{
    u32 id = sVortexSpritePlus1 - 1;
    if (sVortexSpritePlus1 != 0 && gSprites[id].inUse && gSprites[id].template == &sVortexTemplate)
    {
        FreeOamMatrix(gSprites[id].oam.matrixNum);
        DestroySprite(&gSprites[id]);
    }
    sVortexSpritePlus1 = 0;
    FreeSpriteTilesByTag(TAG_RIFT_VORTEX);
    FreeSpritePaletteByTag(TAG_RIFT_VORTEX);
}

#define tPalette data[0]
#define tStep    data[1]

static void Task_WhitenPalette(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    tStep++;
    BlendPalette(OBJ_PLTT_ID(tPalette), 16, min(tStep * 16 / 24, 16), RGB_WHITE);
    if (tStep >= 24)
        DestroyTask(taskId);
}

void Ascension_RQ_WhitenObject(void)
{
    u8 objectEventId = GetObjectEventIdByLocalId(gSpecialVar_0x8007);
    u8 taskId;
    if (objectEventId >= OBJECT_EVENTS_COUNT)
        return;
    taskId = CreateTask(Task_WhitenPalette, 80);
    gTasks[taskId].tPalette = gSprites[gObjectEvents[objectEventId].spriteId].oam.paletteNum;
    gTasks[taskId].tStep = 0;
}
