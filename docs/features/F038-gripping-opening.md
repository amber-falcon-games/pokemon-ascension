# F038 — A gripping opening
Status: ACTIVE (D054 answered: a for all; D057 replaces the prologue with a montage and brings back the truck). F038a (#61), F038b (#62), F038c (#64) and F038d (#65) merged: the opening v1 (D060), awaiting the owner's playtest. F038c-2 remains.
Dependencies: F034 (0.8.0)
Owner decision IDs: D053 (order: after 0.8.0, before F035), D054 (questions below), D055 (starter questions), D057 (montage and truck), D060 (v1 scope)
Branch / commit: `feature/F038-opening` (from `main` after 0.8.0 prep)

## Objective and scope
The owner wants the start of the game to grip sooner (D053). Today Ascension keeps Emerald's opening almost unchanged. In order:
1. Truck ride, then Mom and the house. Setting the wall clock is required.
2. A visit next door to the rival's house.
3. Route 101: Birch is chased by a Zigzagoon, you pick a starter from his bag, and the first battle starts. The energy tip appears here (F033a).
4. Back to the lab, then the rival battle on Route 103.
5. Oldale, Petalburg (Dad, and catching a Pokémon with Wally), then Route 104 and Petalburg Woods to Rustboro. Roxanne is the first gym.

Before the first battle the player sits through several minutes of walking and talking. Nothing in that stretch shows what makes Ascension different: the energy timeline, roles, talent growth, Megas. And the first gym is a long way off.

The aim is for the player to feel Ascension's identity within the first few minutes, with a reason to keep going. This feature only changes the opening stretch (New Game → Rustboro). Deep lore and the wider world are F035. The opening can plant a hook that F035 pays off later.

## Owner questions (D054)
Each has a recommendation; answer with letters, e.g. "1a 2b 3a 4a".

1. **The first minute:**
   - (a) A short prologue before the truck (recommended): a 1–2 minute playable moment, such as a mysterious battle or event. It shows the energy timeline at full power with a strong borrowed Pokémon, ends on a hook, and is never explained. F035 later reveals what it was.
   - (b) No prologue. Start in the truck as now, but trim it hard (see 2).
   - (c) Start straight on Route 101 at the Birch rescue. The truck, house and rival intro become a short text or slideshow.
2. **Trim the vanilla opening:**
   - (a) Recommended: skip the clock setting (set it automatically) and the upstairs trip. Mom gives one line, the rival visit becomes optional, and you reach Birch in under a minute of walking.
   - (b) Keep it as it is.
3. **Starter choice:**
   - (a) Recommended: keep Birch's bag (Treecko, Torchic, Mudkip). Each ball says what kind of fighter it is (its leading role), so the choice previews the role system.
   - (b) A short scene where how you answer Birch picks the starter's role leaning (Assault, Defense or Tactics), and you still choose the species.
   - (c) Keep it as now.
4. **The road to the first gym:**
   - (a) Recommended: cut backtracking. You meet Dad at Petalburg on the way through, Wally's catching tutorial is shortened, and the rival battle moves onto the road ahead instead of back on Route 103. Also add one early "Ascension moment": a scripted trainer who uses GUARD, COUNTER or a TRAP so the new tactics click.
   - (b) Keep the route and only add the Ascension moment.
   - (c) Keep it as now.
5. **Prologue content** (only if 1a): it should tie into the lore you're developing for F035. Options:
   - (a) I write a placeholder prologue now, with neutral wording and an unnamed legendary silhouette. You rewrite or replace it when the lore is ready.
   - (b) Wait for your lore notes before writing any prologue text. The mechanics and trims (2–4) are built first.

## Decisions (D054, owner: "a for all")
1a prologue, 2a trims, 3a role hints on the starter balls, 4a less backtracking plus an early tactics trainer, 5a neutral placeholder prologue text. Lore (owner): discoverable from the start and throughout the journey, not all post-game.

Build order (each a small PR; each keeps NEW GAME → Rustboro playable):
- **F038a** opening trims (2a)
- **F038b** starter questions (owner correction to 3a; proposal D055 below)
- **F038c** road to Roxanne (4a)
- **F038d** ~~prologue (1a, 5a)~~ montage and brief truck ride (D057, which replaces 1a and 5a)

## Explicit exclusions
- New maps beyond small edits to existing opening maps. The prologue reuses an existing map or the Battle Lab arena.
- The lore itself, legendaries' story and quests (F035).
- Changes to gyms, the League, or balance after Rustboro.

## Acceptance criteria (to finalise after D054)
- [ ] From NEW GAME, the player is in a battle that shows energy, the timeline and the FIGHT categories within a target time (proposed: 2 minutes of normal play).
- [ ] No softlock or skipped story flag: every later script that checks an opening flag still works (Birch, Mom, the rival, Dad, Wally, the Pokédex, the running shoes).
- [ ] The existing checkpoints (R+START → Checkpoints) still produce the same states.
- [ ] Tips still appear once each, at their new points.
- [ ] The owner plays NEW GAME → Rustboro and finds it gripping (owner acceptance).

## Technical approach and risks
- **Scripts:** the opening lives in event scripts under `data/maps/{InsideOfTruck,LittlerootTown*,Route101,Route103,OldaleTown*,PetalburgCity*}` and `data/scripts/`.
  - Trims set the same flags and vars that the skipped scenes would have set, so later scripts don't notice. The existing story-step scripts (`Ascension_Story_*` in `data/scripts/ascension_checkpoints.inc`) already list which flags each step sets, and are reused.
- **Clock:** the RTC setup is skipped by setting a default time. Berry growth and time-based events keep working.
- **Prologue (if 1a):** a scripted battle with a fixed party, using the same campaign energy rules. It runs from the existing intro hook before the truck, and is skipped on Continue.
- **Risks:**
  - Missed flags causing softlocks later. Mitigation: the headless flow test plays NEW GAME → Rustboro, and the checkpoint tests compare flags.
  - Text space and pacing are subjective. Mitigation: an owner playtest before merge.

## Automated tests and regression
- **Flag-parity test:** after the new opening, the set of story flags at Rustboro arrival matches the Gym 1 checkpoint's expected set.
- **Headless gbashot script** (`tools/ascension/shots/opening.shots`): NEW GAME to the first battle, with frame counts recorded as evidence of the time to first battle.
- **The full suite** and the gym regression for Gym 1.

## Manual playtest
After build: `./scripts/play.sh`, then NEW GAME. Play to Rustboro. Note when you're first in a battle and whether you'd keep going. Feedback: what dragged, and what hooked you.

## Resource budgets and save compatibility
- New flags come from the spare Ascension flag range. No save layout change.
- Existing saves past the opening are unaffected. The opening only runs on NEW GAME.

## Rollback
F038d sits behind `ASCENSION_OPENING_MONTAGE` and `ASCENSION_OPENING_TRUCK` in `include/config/ascension.h`: both FALSE gives the F038a start (stepping off the truck). The earlier parts are reverted by reverting their PRs.

## Evidence and acceptance
Pending D054.

## F038b proposal: starter questions (D055, owner correction to 3a)
The owner wants a few questions in the intro that quietly decide which starters Birch's bag holds. It can be one generation's trio or a mix. The questions must not ask outright what the player wants.

**Where:** Birch's intro, after the player's name and before "Your very own adventure…".

**Dialogue (draft):**
- **BIRCH:** "Before you go, humour an old researcher. I ask everyone the same three things."
- **Q1:** "A storm rolls in over the hills. Where are you?"
  - "Up on the ridge, watching it." → **Assault**
  - "Making sure everyone's inside." → **Defense**
  - "Counting the seconds after each flash." → **Tactics**
- **Q2:** "Someone hands you a map with one spot circled, and no explanation. You…"
  - "Go. Right now." → fast (Speed)
  - "Find out who drew it." → clever (Sp. Atk)
  - "Keep it safe until you're ready." → sturdy (HP and defenses)
- **Q3:** "What would you most like to fall asleep to?"
  - "Waves on the shore." → Kanto, Hoenn, Alola
  - "Wind through the trees." → Johto, Kalos
  - "Rain on a city roof." → Unova, Galar
  - "A campfire, far from anywhere." → Sinnoh, Paldea
- **BIRCH:** "Hm! Interesting. Very interesting." (He says no more.)

**How the trio is chosen:**
1. For each of Grass, Fire and Water, every first-stage starter from Gens 1–9 is scored:
   - **+3** if its home region matches Q3;
   - **+2** if its final form's leading role (from base stats, as for opponents) matches Q1;
   - **+1** if its final form's best stat matches Q2.
2. The best of each type goes in the bag, with ties broken by the earliest generation.
3. A matching set of answers gives one generation's trio; mixed answers give a mix.

**Option:** the chosen starter also begins leaning towards the Q1 role, for example a few points of role affinity.

The answers are stored in one spare var, and the trio is recomputed from it, so the save layout doesn't change.

### D055 (owner, 2026-12-01): accepted with these rules
- Birch always offers one Grass, one Fire and one Water starter.
- The chosen starter leans only slightly to the storm answer's role: +10 role affinity. Because talent forks follow the leading role, this also gives slight move variation.
- Normal play reshapes it, as for any Pokémon.

**Trios the answers give**, as computed by `Ascension_StarterForSlot` and checked in `test/ascension/starters.c`:

| Sound | Storm (role) | Map: go now (Speed) | Map: who drew it (Sp. Atk) | Map: keep it safe (bulk) |
|---|---|---|---|---|
| Waves | Assault | Treecko, Torchic, Mudkip | Rowlet, Torchic, Popplio | Treecko, Litten, Mudkip |
| Waves | Defense | Treecko, Torchic, Squirtle | Rowlet, Torchic, Squirtle | Treecko, Litten, Squirtle |
| Waves | Tactics | Treecko, Torchic, Mudkip | Rowlet, Torchic, Popplio | Treecko, Litten, Mudkip |
| Trees | any | Chikorita, Cyndaquil, Froakie | Chikorita, Cyndaquil, Totodile | Chikorita, Cyndaquil, Totodile |
| City rain | Assault | Grookey, Scorbunny, Oshawott | Grookey, Tepig, Oshawott | Grookey, Tepig, Oshawott |
| City rain | Defense | Snivy, Scorbunny, Oshawott | Snivy, Tepig, Oshawott | Snivy, Tepig, Oshawott |
| City rain | Tactics | Snivy, Scorbunny, Oshawott | Snivy, Tepig, Oshawott | Grookey, Tepig, Oshawott |
| Campfire | Assault | Sprigatito, Chimchar, Quaxly | Sprigatito, Fuecoco, Piplup | Sprigatito, Chimchar, Piplup |
| Campfire | Defense | Turtwig, Chimchar, Quaxly | Turtwig, Fuecoco, Piplup | Turtwig, Chimchar, Piplup |
| Campfire | Tactics | Sprigatito, Chimchar, Quaxly | Turtwig, Fuecoco, Piplup | Turtwig, Chimchar, Piplup |

**Notes:**
- Within a region set, the home region wins ties. As a result, Kanto, Kalos's Chespin and Fennekin, and Galar's Sobble never come up today. The weights are easy to retune.
- **Follow-up (F038c):** the rival's own starter is still the Hoenn one (a fixed trainer party). It will follow the offered trio when the rival battles are moved onto the road ahead.

## F038c: the road to Roxanne (built)
- **Rival trio:** a Rival-class trainer's Hoenn starter, at any stage, becomes the matching element's starter from the trio you were offered, at the same stage and with its own moves (`Ascension_RivalStarterSpecies`). Saves that were never asked keep the listed party.
- **No backtracking after the rescue:**
  - Birch hands over the Pokédex, five Poké Balls and the Running Shoes (from Mom) in the lab, then sends you after the rival (`Ascension_Opening_LabSendOff`).
  - The Route 103 rival, the second lab visit and Mom's doorstep scene are skipped; their vars and flags are set.
- **The first rival battle** is the rival's existing Oldale meeting, on the way north from Route 101. It uses the Route 103 trainers, then the usual exit (`Ascension_Opening_OldaleRivalBattle`). 0.10.0 playtest (D084): the rival waits in the square at (10,13), in view as the player comes up from Route 101, spots them on row 16 and walks over (`Ascension_Oldale_EventScript_RivalSpots`), then leaves west along row 11; she used to appear on the border row as the player crossed it.
- **Wally's tutorial is shorter:** Dad lends Wally a Zigzagoon and a Poké Ball, Wally sets off alone, and Dad sends you on to Rustboro (`Ascension_Opening_ShortWally`).
- **Dad:** you still meet him in Petalburg Gym, which is on the way (the west road stays blocked until then), so there's no backtracking.
- **F038c-2 (built): an early trainer who uses COUNTER.**
  - Route 102 Youngster Allen (no rematches) now has Zigzagoon Lv 4 and **Machop Lv 5**, in place of Taillow Lv 3.
  - Machop's own talent tree has Revenge from Lv 1. Revenge is on the COUNTER list, so no moveset override is needed.
  - Machop is slow, so the player usually acts first: that's when the AI waits and strikes back.
  - His intro adds: "My MACHOP lets you hit first… then hits back twice as hard!"
  - Headless battle on a temporary warp beside him (not committed): `LAB ai: Machop boosts COUNTER`.
  - Test: `test/ascension/guard.c` "Early tactics trainer (F038c-2)".
- **Open question (dashboard a036):** the first battles are slow at 25% damage. The rescue battle took 23 actions.

## F038d: montage and truck (D057), the opening v1 (D060)
Branch `feature/F038d-montage-truck`. Replaces the playable prologue (D054-1a, 5a) and brings back a short truck ride.

**Order of a NEW GAME:**
1. Birch's introduction and three questions (F038b).
2. The montage (about 70 seconds; START skips it).
3. A brief truck ride (about 8 seconds, vanilla's is about 14), then walk out.
4. The F038a step-off and Mom's one line.

**Montage scenes** (Adventure Design M01–M04, draft text for owner review). Each is its own map that reuses an existing layout and has no other events, so nothing in the montage changes the story, the party, the Pokédex or any flag outside its own temporary ones:

| Scene | Map (layout) | Beat |
|---|---|---|
| M01 | `AscensionMontage_Summit` (Sky Pillar top) | "Long ago, at a ruined summit far to the north…". A coated figure (Volo stand-in) and his Garchomp battle a challenger's Hisuian Typhlosion: lunges, hits, sound effects. "Not enough…". The ground shakes; Giratina appears in a white flash. "Lend me your power, and together we'll take what the god keeps hidden!" A blast, then black. |
| M02 | `AscensionMontage_Lab` (Devon Corp 2F) | "Kanto." Beeping monitors. SCIENTIST: "Its readings keep climbing… That's impossible. It's asleep!" Mewtwo turns; cry; the lights go out. |
| M03 | `AscensionMontage_Observers` (Abandoned Ship office, shaded) | Two figures. "Any word from Hoenn?" "Both expeditions are progressing." |
| M04a | `AscensionMontage_Excavation` (own layout `AscensionMagmaDig`, from Fiery Path; D082) | "Hoenn." Team Magma's dig, loose rock about, an ancient altar (Omega, mountain carvings, two empty recesses): "Like the carving at the last site… but with two empty sockets." It glows. "It's reacting! It's the next piece! Get the boss. Now!" |
| M04b | `AscensionMontage_SeaCave` (own layout `AscensionAquaSeaCave`, from Shoal Cave at high tide; D082) | Team Aqua, a half-flooded sea cave, the twin altar (Alpha, wave carvings, the same recesses): "Same mark as the old sea charts… and two empty hollows." It glows. "It's reacting… It's the next piece! Tell the boss!" Black; the truck. |

M05 (the temporal echo) is left out of v1, as the Adventure Design allows.

**Code:**
- `src/ascension_montage.c`: scene table and warps, `Task_MontageSkip` (START, ignored during fades and scene changes), the hand-over to the truck.
- `data/scripts/ascension_montage.inc` and `data/maps/AscensionMontage_*`.
- `new_game.c` `StartOffTheTruck` sets a dynamic warp for the truck's door to the step-off spot.
- `field_special_scene.c`: shorter truck timings.
- The player is an invisible camera on the montage maps. The maps are indoor, so warping to the truck fades through black, not white.

**Acceptance:**
- [x] NEW GAME → montage → truck → Littleroot → Route 101 → Birch's bag → first battle, headless (`tools/ascension/shots/opening.shots`, which skips the montage with START).
- [x] START skips from any scene to the truck; walking right leaves the truck, and the F038a step-off and Mom's line follow.
- [x] The montage changes no story flags: its maps have no events but their own scenes, and its only state is `VAR_TEMP_0` and `FLAG_TEMP_1`.
- [ ] The owner plays NEW GAME → Rustboro and accepts the montage, the truck and the pacing.

**Timing** (headless, 60 fps, text speed as set): the montage takes about 4,600 frames (about 77 s) before the final trims, roughly 70 s after; the truck takes about 8 s.

**Save compatibility:** no save layout change. Five maps are appended to the end of `gMapGroup_SpecialArea`, so no existing map changes number. The montage runs only on NEW GAME; saving isn't possible during it. The truck can be saved in, as in vanilla.

**Assets:** everything reuses existing graphics: species overworld sprites for Garchomp, Hisuian Typhlosion, Giratina and Mewtwo; NPC sprites; existing layouts and music. Volo uses his own sprite (`OBJ_EVENT_GFX_VOLO`, asset A02, received from the owner). The challenger is the Emerald Camper: the FRLG Cooltrainer used before isn't compiled into Emerald builds and never showed.

**Owner review:** scene text and pacing, whether M01's captions help, and the Volo sprite.

### Asset request A02: Volo overworld sprite (for M01)
- **Use:** M01, standing, facing right and walking. Replaces the stand-in in `data/maps/AscensionMontage_Summit/map.json` (`LOCALID_MONTAGE_VOLO`).
- **Engine format** (from `gObjectEventGraphicsInfo_Man5` and `sAnimTable_Standard`):
  - One PNG, **144×32**, indexed colour, **16 colours**; index 0 is the transparent background.
  - One row of **9 frames, 16×32 each**, no gaps:
    1. face down
    2. face up
    3. face left
    4. walk down, step 1
    5. walk down, step 2
    6. walk up, step 1
    7. walk up, step 2
    8. walk left, step 1
    9. walk left, step 2
  - Right-facing frames are mirrored from the left ones by the game.
  - Feet on the bottom pixel row; head in roughly the top 14 px.
  - Gets its own palette, so it doesn't share NPC colours.
- **Delivery:** generators rarely produce exact pixel grids. Ask for the 8× enlargement (1152×256, each game pixel an 8×8 block) on a flat magenta background. Claude scales it down with nearest-neighbour, quantises it to 15 colours plus transparency, slices and checks it, and shows the result before using it.
- **Prompt for ChatGPT image generation:**

> A pixel-art sprite sheet for a Game Boy Advance game, in exactly the style of Pokémon Ruby/Sapphire/Emerald overworld NPC sprites (top-down three-quarter view, bold dark outline, flat colours with one shade level, no anti-aliasing, no dithering). The character is a slim, friendly-looking young man with chin-length wavy blond hair, a long dark charcoal coat with a high collar over a cream undershirt, a pale scarf-like collar, dark trousers and short boots, and a small satchel strap across his chest: a travelling historian from a bygone era (in the spirit of Volo from Pokémon Legends: Arceus). Draw ONE horizontal row of 9 frames, each frame exactly 16 pixels wide and 32 pixels tall in game pixels, with no gaps, borders, labels or shadows. Frame order: 1 facing down standing, 2 facing up standing, 3 facing left standing, 4 walking down (left foot forward), 5 walking down (right foot forward), 6 walking up (left foot forward), 7 walking up (right foot forward), 8 walking left (stride 1), 9 walking left (stride 2). Use at most 15 colours plus a solid flat magenta (#FF00FF) background. Render the whole sheet scaled up 8 times with hard square pixels, so the image is exactly 1152 × 256 pixels and every game pixel is an 8 × 8 block.

### Asset requests A17, A18: the two Convergence observers (D079-4)
- **Use:** M03 (`AscensionMontage_Observers`, `LOCALID_MONTAGE_OBSERVER_1` and `_2`, now `OBJ_EVENT_GFX_GENTLEMAN` and `OBJ_EVENT_GFX_WOMAN_5`). A18 also replaces WOMAN_5 as the "???" observer in the F035g Stillwater Hollow epilogue, so the player can recognise her from the montage.
  - **A17, the senior observer:** "Any word from Hoenn?"
  - **A18, the field agent:** "Both expeditions are progressing." Later, the epilogue's observer with the rift device.
- **Engine format:** the same as A02, but 16 px wide like the sprites they replace (`gObjectEventGraphicsInfo_Gentleman`, `_Woman5`: 16×32). One PNG per character, **144×32**, 16 colours, index 0 transparent, one row of 9 frames (down, up, left, walk down ×2, walk up ×2, walk left ×2). Each gets its own palette.
- **Shared look (owner to confirm):** both wear the same dark navy coat with silver trim and a small pale-cyan round pin on the chest. The pin stands in for a faction emblem (A05: no final logo until approved).
- **Delivery:** as A02. Ask for the 8× enlargement (1152×256) on flat magenta. Make both in the same ChatGPT conversation so they share a style. Claude converts, checks and shows them before use.
- **Prompt A17:**

> A pixel-art sprite sheet for a Game Boy Advance game, in exactly the style of Pokémon Ruby/Sapphire/Emerald overworld NPC sprites (top-down three-quarter view, bold dark outline, flat colours with one shade level, no anti-aliasing, no dithering). The character is a tall, composed older man with swept-back silver-grey hair and a short neat grey beard. He wears a long dark navy coat that reaches his knees, with a high collar and thin silver trim down the front and on the cuffs, a small glowing pale-cyan round pin on the left of his chest, dark grey gloves, dark trousers and polished black shoes. He stands upright with his hands behind his back: calm, secretive, in charge. Draw ONE horizontal row of 9 frames, each frame exactly 16 pixels wide and 32 pixels tall in game pixels, with no gaps, borders, labels or shadows. Frame order: 1 facing down standing, 2 facing up standing, 3 facing left standing, 4 walking down (left foot forward), 5 walking down (right foot forward), 6 walking up (left foot forward), 7 walking up (right foot forward), 8 walking left (stride 1), 9 walking left (stride 2). Use at most 15 colours plus a solid flat magenta (#FF00FF) background. Render the whole sheet scaled up 8 times with hard square pixels, so the image is exactly 1152 × 256 pixels and every game pixel is an 8 × 8 block.

- **Prompt A18:**

> A pixel-art sprite sheet for a Game Boy Advance game, in exactly the same style as the previous sheet (Pokémon Ruby/Sapphire/Emerald overworld NPC sprites: top-down three-quarter view, bold dark outline, flat colours with one shade level, no anti-aliasing, no dithering). The character is a young woman, a field agent of the same secret organisation: dark hair tied back in a tight low ponytail, a single pale-cyan lens over her right eye, a fitted dark navy field jacket ending at the hip with the same thin silver trim and the same small glowing pale-cyan round pin on the left of her chest, dark fitted trousers, knee-high dark boots, and a compact grey handheld device with a cyan light clipped to her belt. Alert, purposeful, a little cold. Draw ONE horizontal row of 9 frames, each frame exactly 16 pixels wide and 32 pixels tall in game pixels, with no gaps, borders, labels or shadows. Frame order: 1 facing down standing, 2 facing up standing, 3 facing left standing, 4 walking down (left foot forward), 5 walking down (right foot forward), 6 walking up (left foot forward), 7 walking up (right foot forward), 8 walking left (stride 1), 9 walking left (stride 2). Use at most 15 colours plus a solid flat magenta (#FF00FF) background. Render the whole sheet scaled up 8 times with hard square pixels, so the image is exactly 1152 × 256 pixels and every game pixel is an 8 × 8 block.

### M04 revision: the twin altars (D082, 2026-12-09)
- **Direction** (owner, from a ChatGPT lore study): each Team finds one of two altars left by the same ancient civilisation. Magma, at an inland dig: Omega, mountain carvings. Aqua, in a half-flooded sea cave: Alpha, wave carvings. Both have two empty round recesses (two sacred artefacts, unnamed). The player can see they match; neither Team knows of the other's. To each Team it is the next piece of a trail that leads, later and off screen, to Mt. Pyre and the Orbs. Groudon and Kyogre are never shown or named, their resting places are not shown, and the awakening is not explained.
- **Sites:** own layouts, so they can become explorable dungeons later: `LAYOUT_ASCENSION_MAGMA_DIG` (a copy of Fiery Path: red volcanic rock, inland) and `LAYOUT_ASCENSION_AQUA_SEA_CAVE` (a copy of Shoal Cave's high-tide entrance room: sand, rock and sea water). Not Seafloor Cavern, Marine Cave or Terra Cave, where the two sleep. The Magma dig has breakable rocks as loose rubble. Owner (2026-12-09): each altar stands at the back of its cave, never on a ledge's edge, mid-tunnel or in front of another entrance: Magma's in the recess at the back of Fiery Path's dead-end top-left chamber (8,2); Aqua's against the back wall of the top-left sand cove (6,3), whose cave mouth is walled up in our copy. Built by `tools/ascension/maps/montage_sites.py`.
- **Altar** (asset A20): one 32×32 object design in two colourings, drawn by `tools/ascension/assets/altar_sprites.py`; frame 1 (facing up) is lit. `OBJ_EVENT_GFX_ASCENSION_ALTAR_MAGMA`/`_AQUA`. An object rather than map tiles, so it can sit on any map without tileset edits; a dungeon version may want a second blocked tile under its right half.
- **Acceptance (owner):** both scenes read as the same kind of find; text is short and cryptic; the glow is visible.
- **Rollback:** revert the D082 commit (maps go back to Scorched Slab and Seafloor Cavern room 8).
- **Save compatibility:** none (montage maps only, no flags).

