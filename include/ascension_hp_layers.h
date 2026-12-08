#ifndef GUARD_ASCENSION_HP_LAYERS_H
#define GUARD_ASCENSION_HP_LAYERS_H

// Pokémon Ascension F040 (D068, D072): HP layers for gym leaders and bosses, Kingdom Hearts style.
// A layered Pokémon's max HP is its own HP times its layers; the health bar shows one layer at a
// time, the layer below showing through as the empty part's colour, and the top layer comes down
// first. A broken layer stays broken: healing only refills the current layer.

#define ASC_MAX_HP_LAYERS 6

// The battler's layer count (1 = an ordinary bar).
u32 Ascension_BattlerHpLayers(u32 battler);
// The layer that hp is in (1 = the bottom) and that layer's fill, in bar pixels (0..pixels).
u32 Ascension_HpLayerOf(s32 hp, s32 maxHp, u32 layers, s32 *within, s32 *layerHp);
// Healing on a layered battler: the HP gain capped at the top of its current layer (as a
// negative passiveHpUpdate). Returns the capped update.
s32 Ascension_CapLayerHeal(u32 battler, s32 hpUpdate);
// The health bar (battle_interface.c): for a layered battler, the layer its shown HP is in (0 for
// an ordinary bar), the fill per bar tile in fill[6], the HP within the layer and a layer's HP;
// it also sets that bar's colours. Tiles of a layer above the bottom are copied with
// Ascension_CopyLayerTile (the empty part shows the layer below).
u32 Ascension_LayeredBarFill(u32 battler, u32 healthbarSpriteId, s32 currValue, s32 maxValue, u8 fill[6], s32 *within, s32 *layerHp);
void Ascension_CopyLayerTile(const u8 *src, void *dest);

struct Sprite;
bool32 Ascension_KeepLayerPalette(struct Sprite *healthbar, u32 battler);

#endif // GUARD_ASCENSION_HP_LAYERS_H
