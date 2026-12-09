# Asset register and production workflow
2026-12-01. Initial needs assessment only; NOT an inventory of files already present. Claude must audit repository/upstream asset availability, actual engine formats and credits before claiming a gap. Owner cannot manually draw graphics. No assets are included in this documentation branch.

## Initial register
Status: audit needed for every row. **Audit 2026-12-01 (F038d):** A01 existing (InsideOfTruck map and truck sequence, reused); A02 received and validated (owner's ChatGPT render, 2172×724; converted to 9 frames of 32×32 because the art is about 19 px wide, 14 colours, `OBJ_EVENT_GFX_VOLO`, its own palette; on screen in the M01 summit); A03, A04 existing (every species has an overworld sprite, `OW_POKEMON_OBJECT_EVENTS`: Giratina, Garchomp, Hisuian Typhlosion, Mewtwo; layouts reused); A05 deferred (no emblem in v1); A06 existing (Magma/Aqua sprites, Scorched Slab and Seafloor Cavern layouts, palette flash for the glow); A07 deferred (M05 left out of v1); A12 likely existing (Gen IX overworld sprites, e.g. Iron Valiant). Blocking means needed for *chosen* implementation; substitute reuse/placeholder only if approved and design still works.
| ID | Feature/use | Preferred asset strategy | If absent, request | Priority |
|---|---|---|---|---|
| A01 | Truck, Littleroot arrival | Existing vanilla truck map, sprites, music/sound | None expected; verify removal did not delete required assets | Blocking O |
| A02 | M01 Hisui summit | Recompose existing ruins/stone/cave tiles, palette/camera | Volo overworld sprite sheet (recognisable clothing/hair), optional challenger/summit detail | Conditional blocking O |
| A03 | M01 Giratina and battle preview | Existing Gen IV front/back sprites, effects, battle background | Only missing compatible sprite/effect, not a bespoke render of gameplay | Conditional O |
| A04 | M02 Kanto lab | Existing lab/computer/scientist tiles/sprites; existing Mewtwo sprite | Containment tank/overworld Mewtwo if required, alternatively battle sprite/silhouette | Conditional O |
| A05 | M03 Convergence | Generic existing NPC and room/terminal | Small emblem tile/object/icon; no final faction logo until approved | Minor O/L2 |
| A06 | M04 Magma/Aqua excavation | Existing team sprites, cave/ruins tiles, machinery | Inscription tile and glow effect only if unavailable | Conditional O |
| A07 | M05 temporal echo | Palette fade, distortion, existing species/tiles | Optional effect tiles; exact scene undecided | Enhancement O |
| A08 | E01/E02 lab/scholar | Existing NPC, book/terminal and tiles | Scholar overworld sheet only if recurring character needs unique silhouette | Conditional L1 |
| A09 | E03 footprints | Existing Oldale NPC and ground metatiles | Track tiles/object matching anomaly species | Conditional L1 |
| A10 | E04 woodland/shrine | Existing forest/cave/ruin tile sets, map objects | None planned; reuse existing stones, slab and native object reveal | Blocking L1b |
| A11 | E05 first relic | Existing key-item/stone icon placeholder (owner approval only) | Rift Shard 24×24 icon; no world sprite | Conditional L1b |
| A12 | E06 anomaly | Existing Iron Valiant battle/front/back/overworld assets, cries; audit actual paths | No new sheet planned; request only if genuinely missing | Conditional L1c |
| A13 | E07 future legendary | Existing Jirachi overworld/battle/icon assets; native echo/fade | No new sheet planned; audit sleeping staging | Later |
| A14 | Primal Rayquaza, new Titans, new evos | Existing forms remain; bespoke forms later | Battle front/back (all required variants), icon, palettes, overworld if needed, cries/animations where supported | Deferred |

| A15 | Later three relics (F035d–f) | Existing icon tooling; distinct 24×24 16-colour icons for Echo Stone, Twin Relic, Blank Seal | One new item icon per relic; no new sprites | Later |

| A16 | F035g cinematic and rift device | Existing NPC, machine/object, slash, palette/light, rockfall, rubble metatiles and sound; no custom sprite | Request only if no suitable reuse, owner approval | Conditional L1 |

| A17 | M03 senior Convergence observer (D079-4) | Replaces the GENTLEMAN stand-in | 16×32 overworld sheet, 9 frames; prompt in the F038 spec | Received and in game 2026-12-09: owner's ChatGPT render (2000×667), converted with `tools/ascension/assets/convert_sprite_sheet.py` to 16×32 frames, figure 24 px tall, 14 colours, own palette; `OBJ_EVENT_GFX_CONVERGENCE_ELDER` |
| A18 | M03 Convergence field agent; F035g epilogue observer (D079-4) | Replaces the WOMAN_5 stand-in in both scenes | 16×32 overworld sheet, 9 frames; prompt in the F038 spec | Received and in game 2026-12-09 (as A17); `OBJ_EVENT_GFX_CONVERGENCE_AGENT`, also the Stillwater Hollow observer |

See [four-relic quest design](RELIC_QUESTLINE.md) for art direction; all assets are still subject to audit/validation.

## Every concrete request must include
- Asset ID, feature, exact purpose, priority (blocking/enhancement/placeholder-safe), existing file paths inspected and why they cannot serve, example target style from repo.
- Exact dimensions and frame layout derived from engine source (not assumptions), directions, animation frames and order, palette count/bit depth and indices, transparent colour/index, file format and naming, sprite positioning/alignment, scale and facing, collision/metatile behavior for objects. Battle sprites need front/back, shiny palette where required, icon(s), any animation data/offsets, size and compression constraints. Verify required variants against engine. GBA 240x160 display; prefer native pixel art and no anti-aliasing. A generated image that looks pixelated is not necessarily an import-ready spritesheet.
- Provide one actionable prompt/reference sheet the owner can send to image generation for each needed asset or clearly identified batch. Include nearest-neighbour target size, limited palette, no labels/margins unless format requires, consistency and exact grid. Generated result requires conversion, cleanup, quantisation, sprite slicing, transparency and validation; Claude should implement deterministic conversion/check scripts where feasible and inspect on hardware/emulator. Do not assume generated art is perfect or claim exact palette/frame compliance without validation.
- For third-party fan assets: source URL, author, explicit license/permission covering reuse and modifications/distribution, attribution, style and format compatibility. Do not scrape random ROM hacks or copy sprites lacking permission. Public repo requires careful attribution and no ROM redistribution. Existing project asset provenance/credits policies take precedence. If no suitable allowed asset, propose generated original reinterpretation, reuse, placeholder or redesigned scene.
- Mark status audited/existing, requested, received, converted, validated or blocked, include actual paths and acceptance evidence. Keep register updated in the corresponding feature spec and this document; avoid duplicate requests. Owner approves major visual/character designs.

## Asset strategy
Reuse first, recompose second, small custom assets third, major custom assets only for meaningful new content. Intro should not be delayed by dozens of images. For Volo, use an appropriate existing licensed sheet if available; otherwise request a targeted GBA-style sheet with precise engine requirements. A silhouette/recognisable staging can support a prototype, but ask owner before final replacement of a recognisable cameo. Never substitute placeholder for a promised named legendary/form without review. For montage, native map/script effects preferred over full-screen pre-rendered scenes; measure ROM/VRAM, text readability and timing on mGBA.

**F035 audit (2026-12-02, branch):** no new sprite or tile was needed. Iron Valiant and Jirachi use their existing overworld, battle and cry assets; stones are the Rock Smash rock, slabs, pillars and tablets the Trick House statue, the Resonance Stone the Birth Island triangle, the boulder the Strength boulder, the observer the montage's WOMAN_5; caves reuse Altering Cave's and Marine Cave's layouts; field effects are sparkles, the orb light, camera shake and existing metatiles (doors, boulders). **A11/A15 delivered (2026-12-02):** the owner supplied the four relic icons (ChatGPT, from the dashboard prompt), converted to 24×24 indexed PNGs of 5–7 colours plus transparency: `graphics/items/icons/{rift_shard,echo_stone,twin_relic,blank_seal}.png` with matching palettes. They replace the recoloured placeholders.

