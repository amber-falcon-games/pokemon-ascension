// Pokémon Ascension F040 (D068, D072): HP layers for gym leaders and bosses (see the header).
#include "global.h"
#include "ascension_hp_layers.h"
#include "ascension_progression.h"
#include "battle.h"
#include "battle_interface.h"
#include "battle_lab.h"
#include "palette.h"
#include "constants/rgb.h"
#include "sprite.h"

// Fill (light, dark) per layer, bottom layer 1 to top layer 6 (D072-3: Kingdom Hearts stacks
// green, yellow, orange, pink, purple; a sixth is white). Layer 1 is drawn as the normal bar.
static const u16 sLayerColours[ASC_MAX_HP_LAYERS + 1][2] =
{
    [1] = {RGB(14, 31, 21), RGB(11, 26, 16)},   // green (the bar's own)
    [2] = {RGB(31, 28, 7),  RGB(25, 21, 1)},    // yellow
    [3] = {RGB(31, 20, 6),  RGB(27, 14, 3)},    // orange
    [4] = {RGB(31, 17, 25), RGB(26, 11, 20)},   // pink
    [5] = {RGB(22, 14, 31), RGB(16, 8, 26)},    // purple
    [6] = {RGB(31, 31, 31), RGB(23, 23, 25)},   // white
};

// Palette indices in the HP bar tiles: the fill's light and dark rows (the green bar's), and two
// indices the bar never uses, which a layered bar's private palette takes for the track colour.
#define BAR_FILL_LIGHT 0xB
#define BAR_FILL_DARK  0xA
#define BAR_TRACK_LIGHT 0x5
#define BAR_TRACK_DARK  0x6
#define LAYER_TRACK_LIGHT 0x7
#define LAYER_TRACK_DARK  0x8
#define TAG_LAYERED_HEALTHBAR_PAL 0xD7B0   // + battler

u32 Ascension_BattlerHpLayers(u32 battler)
{
    u32 side;
    if (battler >= MAX_BATTLERS_COUNT || GetBattlerSide(battler) != B_SIDE_OPPONENT)
        return 1;
    side = ((gBattleTypeFlags & BATTLE_TYPE_TWO_OPPONENTS) && GetBattlerPosition(battler) == B_POSITION_OPPONENT_RIGHT) ? 1 : 0;
    return Ascension_OpponentHpLayers(side);
}

u32 Ascension_HpLayerOf(s32 hp, s32 maxHp, u32 layers, s32 *within, s32 *layerHp)
{
    s32 per, layer;
    if (layers < 1)
        layers = 1;
    per = (maxHp + layers - 1) / layers;
    if (per < 1)
        per = 1;
    layer = hp <= 0 ? 1 : (hp - 1) / per + 1;
    if (layer > (s32)layers)
        layer = layers;
    *within = hp - (layer - 1) * per;
    *layerHp = per;
    return layer;
}

s32 Ascension_CapLayerHeal(u32 battler, s32 hpUpdate)
{
    u32 layers = Ascension_BattlerHpLayers(battler);
    s32 within, per, room;
    if (layers <= 1 || hpUpdate >= 0 || gBattleMons[battler].hp == 0)
        return hpUpdate;
    Ascension_HpLayerOf(gBattleMons[battler].hp, gBattleMons[battler].maxHP, layers, &within, &per);
    room = per - within;   // up to the top of the current layer
    if (-hpUpdate > room)
        hpUpdate = -room;
    return hpUpdate;
}

static void SetLayerColours(u32 battler, u32 healthbarSpriteId, u32 layer)
{
    u32 tag = TAG_LAYERED_HEALTHBAR_PAL + battler, palIndex = IndexOfSpritePaletteTag(tag), base;
    if (palIndex == 0xFF)
    {
        // A private copy of the shared HP bar palette for this bar (made again if the battle
        // screen was rebuilt). Without a free slot the bar keeps the shared colours.
        u16 copy[16];
        struct SpritePalette pal = {copy, tag};
        u32 shared = IndexOfSpritePaletteTag(TAG_HEALTHBAR_PAL);
        if (shared == 0xFF)
            return;
        CpuCopy16(&gPlttBufferUnfaded[OBJ_PLTT_ID(shared)], copy, sizeof(copy));
        palIndex = LoadSpritePalette(&pal);
        if (palIndex == 0xFF)
            return;
    }
    gSprites[healthbarSpriteId].oam.paletteNum = palIndex;
    base = OBJ_PLTT_ID(palIndex);
    if (layer <= 1)
    {
        // The bottom layer: the bar's own colours (copied back from the shared palette).
        u32 shared = IndexOfSpritePaletteTag(TAG_HEALTHBAR_PAL);
        if (shared != 0xFF)
            LoadPalette(&gPlttBufferUnfaded[OBJ_PLTT_ID(shared)], base, PLTT_SIZE_4BPP);
        return;
    }
    LoadPalette(&sLayerColours[layer][0], base + BAR_FILL_LIGHT, PLTT_SIZEOF(1));
    LoadPalette(&sLayerColours[layer][1], base + BAR_FILL_DARK, PLTT_SIZEOF(1));
    LoadPalette(&sLayerColours[layer - 1][0], base + LAYER_TRACK_LIGHT, PLTT_SIZEOF(1));
    LoadPalette(&sLayerColours[layer - 1][1], base + LAYER_TRACK_DARK, PLTT_SIZEOF(1));
}

// One bar tile: a green fill tile with its track pixels moved to the private track indices.
void Ascension_CopyLayerTile(const u8 *src, void *dest)
{
    u32 tileWords[TILE_SIZE_4BPP / 4];
    u8 *tile = (u8 *)tileWords;
    u32 i;
    for (i = 0; i < TILE_SIZE_4BPP; i++)
    {
        u8 lo = src[i] & 0xF, hi = src[i] >> 4;
        u32 row = i / 4;
        if (row == 3 || row == 4)   // the bar's two fill rows; the outline rows keep their colours
        {
            if (lo == BAR_TRACK_LIGHT) lo = LAYER_TRACK_LIGHT; else if (lo == BAR_TRACK_DARK) lo = LAYER_TRACK_DARK;
            if (hi == BAR_TRACK_LIGHT) hi = LAYER_TRACK_LIGHT; else if (hi == BAR_TRACK_DARK) hi = LAYER_TRACK_DARK;
        }
        tile[i] = lo | (hi << 4);
    }
    CpuCopy32(tileWords, dest, TILE_SIZE_4BPP);
}

u32 Ascension_LayeredBarFill(u32 battler, u32 healthbarSpriteId, s32 currValue, s32 maxValue, u8 fill[6], s32 *within, s32 *layerHp)
{
    u32 layers = Ascension_BattlerHpLayers(battler), layer, i;
    s32 pixels;
    if (layers <= 1)
        return 0;
    layer = Ascension_HpLayerOf(currValue, maxValue, layers, within, layerHp);
    pixels = *within * 48 / *layerHp;   // 48: the bar's pixels (B_HEALTHBAR_PIXELS in battle_interface.c)
    if (*within > 0 && pixels == 0)
        pixels = 1;
    for (i = 0; i < 6; i++)
    {
        s32 p = pixels - 8 * (s32)i;
        fill[i] = p < 0 ? 0 : (p > 8 ? 8 : p);
    }
    SetLayerColours(battler, healthbarSpriteId, layer);
    return layer;
}

// SpriteCB_HealthBar, every frame: a layered bar shows its own palette (the layer's colours).
// TRUE: the bar has never been drawn with its layers (it was drawn before they were set), so the
// caller redraws it once (owner playtest a049: the boss's bar started green).
bool32 Ascension_KeepLayerPalette(struct Sprite *healthbar, u32 battler)
{
    u32 index;
    if (Ascension_BattlerHpLayers(battler) <= 1)
        return FALSE;
    index = IndexOfSpritePaletteTag(TAG_LAYERED_HEALTHBAR_PAL + battler);
    if (index == 0xFF)
        return TRUE;
    if (healthbar->oam.paletteNum != index)
        healthbar->oam.paletteNum = index;
    return FALSE;
}
