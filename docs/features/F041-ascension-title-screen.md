# F041 — Ascension title screen
Status: BUILT, awaiting owner playtest
Dependencies: none (title screen only)
Owner decision IDs: D083; asset A19
Branch / commit: `claude/gifted-gauss-5q4lla`

## Objective and scope
Replace Emerald's title background and version banner with Ascension's, as approved by the owner on 2026-12-10 from mock-ups:
- **Scene (BG0):** the owner's rift-over-the-sea image (A19), reduced to 240×160.
- **Clouds (sprites):** the owner's cloud strip, recoloured to the scene's blues, drifting sideways **behind** the dragon (owner: clouds in front did not work).
- **Dragon (BG1):** a silhouette of Mega Rayquaza made from the game's own Mega Rayquaza front sprite (flipped, three dark body tones, Scale3x to ~3×, rim-lit from the rift, two-step halo). It is centred and runs off the top and bottom of the screen.
- **Animation:** the scene and clouds appear when the logo has settled; the dragon fades in out of the rift's light over about 48 frames, then bobs gently (±3 px, ~4 s period) while its rim and halo pulse. The scanline wave on the clouds and the 6/15 blend are gone.
- **Banner:** "EMERALD VERSION" becomes "ASCENSION" in the same lettering style: upright, heavy, rounded capitals on an arch, each letter tilted to follow it, white faces with grey edge pixels and a one-pixel black outline (owner, 2026-12-10: two ChatGPT attempts did not match, so it is drawn in code).

The POKéMON logo, its shine, PRESS START, the copyright line and every button combination are unchanged.

## Explicit exclusions
- No change to the copyright line (owner left it as is).
- No change to the FRLG title (`title_screen_frlg.c`) or the intro.
- Hand clean-up of the silhouette is optional (owner).

## Acceptance criteria
- [x] Title shows the scene, clouds behind the dragon and the dragon behind the logo, as in the approved mock-up.
- [x] "ASCENSION" replaces "EMERALD VERSION" and slides in as before.
- [x] Dragon fades in, bobs and pulses; clouds scroll and wrap without a seam.
- [x] START/A still reach the main menu; SELECT (quickstart) and L+SELECT (Lab) unchanged.
- [ ] Owner playtest on mGBA.

## Technical approach and risks
- `tools/ascension/assets/title_screen.py` builds everything from `graphics/title_screen/source/` (`scene.png`, `clouds.png`, imported from the owner's images with `--import-scene` / `--import-clouds`) and the mega sprite:
  - one shared 4bpp tile sheet for BG0 and BG1 (`ascension_bg.png`, 831 tiles, 26.6 KB at char base 1, with flip de-duplication);
  - tilemaps `ascension_scene.bin` (screen 28) and `ascension_dragon.bin` (screen 29), with the dragon's rows above the screen wrapped to the bottom of the map so the bob shows the body continuing off the top;
  - `ascension_bg.pal` (rows 10–15): the scene is quantised per tile into five 15-colour palettes (rows 10–13, 15), the dragon uses row 14;
  - `ascension_clouds.png`: 256×96, 12 frames of 64×32, own palette.
- To free palette rows, the POKéMON logo's 8bpp indices were compacted (153 used indices → 0–152, same colours, pixel-identical), so it uses rows 0–9. The logo map moved from screen 9 to screen 31 (it overlapped the new tiles).
- Clouds: 15 sprites (5 columns × 3 rows) at OBJ priority 3, so in front of BG0 (priority 3) and behind BG1 (priority 2); each column shows the right sheet column for the scroll.
- `tools/ascension/assets/title_banner.py` draws the banner into the existing `emerald_version.png` (same name, size and 16-grey palette), from Inter Black (SIL Open Font License), corners rounded, edges anti-aliased into the palette's greys.
- Risks: VRAM (BG tiles end at 0xA7E0, maps at 0xE000+; OBJ 12 KB more); palette rows (logo must stay ≤160 colours: the tool asserts).

## Automated tests and regression
Title screen code is not covered by the test suite; not re-run for this change (no battle, save or script code touched).

## Manual playtest
`./scripts/play.sh` (or open the ROM in mGBA). Let the intro run or press START once.
1. The logo shines on black, "ASCENSION" slides down under it.
2. The rift scene and clouds appear; the dragon fades in over about a second.
3. Watch for ~10 s: the dragon bobs and its outline pulses; clouds drift left behind it and wrap.
4. START → main menu. Also try SELECT (new game quickstart, dev builds).
Feedback: banner size and position, dragon brightness, cloud colour and speed, fade length.

## Resource budgets and save compatibility
ROM: about +40 KB compressed graphics. No save change.

## Rollback
Revert the F041 commit; `emerald_version.png`, `pokemon_logo.png/.pal` and `title_screen.c` return to Emerald's.

## Evidence and acceptance
- `./scripts/build.sh`: ok, SHA-1 ae2b483b4b (2026-12-10); arched banner ok, SHA-1 566e6ad2b7, headless title shot checked; owner follow-up (larger, sharper corners, gaps between letters filled with outline) ok, SHA-1 69ae63f92d, headless shot checked; letters sized to match the reference E (face about 11-12 px wide, 14-15 px tall) ok, SHA-1 34e4c1aaaf, headless shot checked; banner sprites moved 13 px left (VERSION_BANNER_LEFT_X 85, RIGHT_X 149) so the word is centred under the logo (logo yellow centre x 116, banner x 118, as Emerald's), SHA-1 b4963cf271, headless shot measured.
- Headless (gbashot, scratch scripts): title from the intro, 140 frames every 3 frames through the reveal: logo and shine unchanged, banner slides in, scene and clouds appear, dragon fades in over ~48 frames, bob and pulse visible, clouds scroll; START reaches the main menu.
- Owner approval: pending playtest.
