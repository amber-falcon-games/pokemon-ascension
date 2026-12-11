# F045 — Gorochu
Status: BUILT with the owner's art, awaiting owner playtest (a058); provisional numbers, Talent paths and placement (D093, a059).
Dependencies: F011 (Battle Lab), F015/F027 (Talents and progression), F037 (dev tools), F042 (custom species registration).
Owner direction: Develop Gorochu for Ascension, with Fire/Electric typing and a Fire Stone evolution from Raichu.
Branch: `claude/charming-knuth-tp8mh4` (design merged from `docs/gorochu-design`).

## Objective and scope

Add Gorochu as a permanent species evolution from Kantonian Raichu using an ordinary Fire Stone through the Bag, at any level. Retain the Pikachu → Raichu Thunder Stone route. Alolan Raichu and Mega forms are ineligible. Check normal rejection, cancel and item consumption behavior and use the existing evolution pipeline. Preserve any Raichu Mega routes supported by the branch. The comparison below does not imply importing either Mega form.

## Combat design

Use existing abilities and move data. Slots are Static, Flash Fire and hidden Reckless. Confirm the existing ability-slot behavior through evolution. Recoil moves use existing Energy, initiative and recoil rules. Gorochu's slower Speed and 4× Ground weakness offset its high physical Attack and improved physical bulk.

| Pokémon | HP | Attack | Defence | Sp. Atk | Sp. Def | Speed | Total |
|---|---:|---:|---:|---:|---:|---:|---:|
| Pikachu (modern) | 35 | 55 | 40 | 50 | 50 | 90 | 320 |
| Kantonian Raichu (modern) | 60 | 90 | 55 | 90 | 80 | 110 | 485 |
| Alolan Raichu | 60 | 85 | 50 | 95 | 85 | 110 | 485 |
| Mega Raichu X | 60 | 135 | 95 | 90 | 95 | 110 | 585 |
| Mega Raichu Y | 60 | 100 | 55 | 160 | 80 | 130 | 585 |
| Gorochu (Ascension proposal) | 75 | 130 | 80 | 90 | 75 | 90 | 540 |

Reference: [Raichu and Mega base stats](https://bulbapedia.bulbagarden.net/wiki/Raichu#Base_stats), [Pikachu base stats](https://bulbapedia.bulbagarden.net/wiki/Pikachu#Base_stats).

| Level | Moves |
|---|---|
| Evolution | Fire Punch |
| 1 / reminder | Thunder Punch, Thunder Wave, Quick Attack, Tail Whip |
| 12 | Fire Fang |
| 16 | Spark |
| 20 | Bite |
| 24 | Flame Charge |
| 28 | Discharge |
| 32 | Will-O-Wisp |
| 36 | Crunch |
| 40 | Wild Charge |
| 44 | Flamethrower |
| 48 | Flare Blitz |
| 54 | Volt Tackle |

These levels describe the learnset. Specify the corresponding Talent paths for the current Ascension rules and verify that Fire Punch and the immediate Thunder Punch reminder remain usable in regular play. Inherit compatible Raichu lines using the repository's existing evolution mapping. Preserve learned moves and eligible investment when the species changes. Check late evolution and prior-level move eligibility so evolving late cannot lock the player out of the intended kit. Record any move replacement or access difference required by the Talent system.

## Sprite deliverables

Source: the Gorochu sprite-sheet draft generated in the design chat. Top row: front battle, rear battle, party icon. Middle: idle down, left, right, up. Bottom: two walk frames for each direction in the same order. Obtain the source PNG from the owner or the chat asset handoff. Use the existing repo conversion workflow, with F042 and F044 as precedents. The draft's battle ears reach the top boundary, so inspect and repair cropping as needed. Extract clean silhouettes and check native canvases, indexed palettes, anchors, walking alignment and in-game readability. Confirm whether the engine needs two party frames, a separate follower set, or a shiny palette. Record any temporary assets as such.

## Remaining design choices

- Talent slots, branches, defensive coverage, thresholds and pre-evolution mappings. Propose a first pass using the current Raichu data. Keep any provisional data documented for playtest.
- Whether the existing Hoenn Pikachu and Fire Stone placements provide the intended first opportunity. Audit existing availability and report the earliest point. Any new placements, hints or NPCs are a separate design decision.
- TM, tutor and egg move policy, plus Pokédex copy, category, height, weight, cry and any required metadata. Use repo precedents and record provisional defaults. Allocate species and Pokédex IDs from the actual implementation branch, including checks for concurrent additions.
- Final sprite assets and any required alternate variants. Use temporary assets only if clearly marked and separately listed for art follow-up.
- Playtest balance for Reckless combined with 130 Attack and both late recoil attacks. Compare Gorochu with other physical attackers under the current Energy and timeline rules.

## Acceptance criteria

- [x] The normal Bag flow previews and evolves an eligible Raichu, consuming one Fire Stone only on successful evolution. Cancellation and ineligible species preserve the stone.
- [x] Evolution preserves relevant Pokémon data and Talent progress, offers Fire Punch and enables Thunder Punch through the available reminder flow.
- [x] Stats, typing, slots and learnset match this spec. Assets render in battle, party and supported overworld views. Existing Pikachu and Raichu routes still work.
- [x] A reproducible Battle Lab scenario tests offensive and defensive matchups, including Ground and the ability slots. The normal Bag path is verified separately in a disposable campaign save.
- [x] Report build, targeted tests, baseline regression, budget checks, exact playtest commands and any skips.

## Save compatibility and rollback (design brief)

Append IDs under existing custom-species conventions without renumbering live IDs. Check old saves, evolved Gorochu in party and PC, and save/reload. Verify dex bounds and asset tables. Avoid adding saved state for item evolution. Keep the feature on its branch pending acceptance. Assess saves containing Gorochu before rolling back to a build that lacks the species.


## As built (2026-12-11)

### IDs (checked against main and every open branch before allocation)
- `SPECIES_GOROCHU = 1576`, after Solarush (1575). `NATIONAL_DEX_GOROCHU = 1028`; `NATIONAL_DEX_COUNT` now ends there (flag arrays hold 1032, so no save change). Pokédex orders: alphabetical after Gorebyss, weight 42.0 kg after Frosmoth, height 1.0 m after Munkidori.
- Battle Lab: LAB-024 and LAB-025 (20 of 29 Lab slots used). Decision D093 (implementation choices); the design decision is D092.

### Species data
| Field | Value |
|---|---|
| Base stats | 75 / 130 / 80 / 90 / 75 / 90 (540) |
| Type | Fire / Electric |
| Abilities | Static, Flash Fire, hidden Reckless |
| Catch rate, base exp, EVs | 45, 250, 3 Attack (Raichu's catch rate; exp yield above Raichu's 243 for the higher total) |
| Gender, egg | 50% female, 10 cycles, Field / Fairy (Raichu's) |
| Growth | Medium Fast (Raichu's) |
| Pokédex | "Blaze Mouse" Pokémon, 1.0 m, 42.0 kg. "A Fire Stone sets the electricity in its body ablaze. It charges headlong at foes, fists sparking and smouldering, and cares little for the burns it takes in return." |
| Cry, colour | Raichu's cry; body colour Red |
| Evolution | Raichu (Kantonian only) + Fire Stone, `EVO_ITEM`, any level. Pikachu + Thunder Stone and Raichu's Mega X/Y entries unchanged. |

All provisional; the owner may change copy, category, size or cry.

### Learnset (classic mode, the spec's table)
`src/data/pokemon/level_up_learnsets/gen_9.h`: evolution (level 0) Fire Punch; level 1 Fire Punch, Thunder Punch, Thunder Wave, Quick Attack, Tail Whip; then 12 Fire Fang, 16 Spark, 20 Bite, 24 Flame Charge, 28 Discharge, 32 Will-O-Wisp, 36 Crunch, 40 Wild Charge, 44 Flamethrower, 48 Flare Blitz, 54 Volt Tackle. Level-1 moves are reminder-only (P_EVOLUTION_LEVEL_1_LEARN), so Thunder Punch sits in the move reminder straight after evolving (tested). Raichu-only moves are not in Gorochu's reminder list (P_PRE_EVO_MOVES is FALSE, as for every species).

Teachables (`all_learnables.json`): Raichu's 118 plus Bite, Crunch, Fire Fang, Fire Punch, Fire Blast, Flamethrower, Flame Charge, Flare Blitz, Heat Wave, Overheat, Will-O-Wisp, Sunny Day and Temper Flare (131). Nothing of Raichu's removed (Surf stays, as Raichu's does). Egg moves: none (Gorochu is not a baby; eggs hatch Pichu as before).

### Talent tree (live mode, provisional)
`data/ascension/talent_trees.json`. Raichu's seven branch slots carry over by position (`evolves_from`), so a Raichu's choices, mastery pips and Talent-TM jumps keep their place. **Since F046 (D095)** Gorochu has eight branches: Raichu's seven, Normal Status kept, plus Fire Punch as the 8th. A TM move Raichu had in its spare 8th place steps aside on evolving and its TM goes back to the Bag. (Merged in PR #86 with seven branches, Fire Punch in slot 2; the table shows the current tree.)

| Slot | Gorochu branch (role) | From Raichu's | Nodes |
|---|---|---|---|
| 0 | Special Path (Assault) | Electric Special | L1 {Electro Ball, Thunder Shock, Discharge, Thunder} → L5 Thunderbolt → L44 Flamethrower |
| 1 | Electric Physical (Assault) | Electric Physical | L1 Thunder Punch |
| 2 | Normal Status (Tactics) | Normal Status | L1 {Tail Whip, Play Nice, Growl, Double Team} |
| 3 | Status Path (Tactics) | Dark Status | L1 Thunder Wave → L32 Will-O-Wisp |
| 4 | Defense Path (Defense) | Defense Path | L12 Defense Curl → L17 {Protect, Endure} |
| 5 | Rush Path (Assault) | Normal Physical | L1 {Feint, Quick Attack} → 16 Spark → 40 Wild Charge → 54 Volt Tackle |
| 6 | Fire Physical (Assault) | Steel Physical | 12 Fire Fang → 24 Flame Charge → 48 Flare Blitz |
| 7 | Fire Punch (Assault) | (new) | L1 Fire Punch (the evolution move) |

Ability nodes: Flash Fire at Defense affinity 40 (where Raichu has Lightning Rod), Reckless at Assault 45; otherwise Static (slot by ability number).

Access differences the Talent system forces (all recorded for playtest):
- Fire Punch is the 8th branch. The PR #86 review found that a TM move a Raichu had joined sat in that 8th place and hid Fire Punch after evolving; PR #86 worked around it by putting Fire Punch in Normal Status's slot. F046 fixed the cause (the TM move steps aside) and restored Normal Status.
- Raichu's Nasty Plot node becomes Thunder Wave; Iron Tail's line becomes the Fire line; Raichu's Nuzzle/Spark pick becomes Thunder Punch (choices 0–2 all map to it, tested).
- Thunderbolt stays, then upgrades to Flamethrower at 44.
- Bite and Crunch are classic-learnset and teachable only (teaching them joins the global chain); Discharge is an L1 option only; Fire Fang and Flame Charge are superseded by Flare Blitz at 48.
- Fire Punch and Thunder Punch are both Learned the moment Raichu evolves, at any level (live mode has no reminder, D045; both are on the tree instead). Checked low (Lv 26, minimum gates) and late (Lv 60, all gates) evolutions in tests, and Lv 30 / Lv 60 in the campaign.

### Graphics (the owner's sheet, 2026-12-11)
The owner's GPT-made sheet (15 poses on magenta, from the prompts in chat) is `graphics/pokemon/gorochu/source/sheet.png`; the original Gorochu design was attached as reference only (not committed). Converted with:

`python3 -I tools/ascension/assets/gorochu_sprites.py --icon-pal 2 --preview <dir>`

The script finds the 15 poses by their art (not grid cells; none touches the sheet edge, so nothing was cropped in the source), fits the front pose inside 63×60 (both frames one scale and baseline), the rear pose as an over-the-shoulder back sprite like Raichu's (scaled so the whole pose would be 84 px tall: the top 62 rows show, the left edge is whole, the lower body and the tail run off the bottom and right; owner request after the first pass, which showed the whole body small), the icon inside 31×24 (two frames, the second a pixel higher; kept below row 5 like other icons) and each overworld frame inside 31×29 on one baseline. The sheet draws the walk frames smaller than the idle ones, so each overworld frame is fitted on its own. Palette: 15 colours fitted to the front and rear poses. Species data: front 64×64 with Y offset 1, back 64×64 with Y offset 0 (one and zero empty rows under the art; the back runs off the bottom), `iconPalIndex` 2 (of the six shared icon palettes, the one that keeps red, yellow and brown; the automatic pick, 3, has no brown).

Checked in game (headless, dev build): the opposing Gorochu's front sprite against Garchomp and the player's back sprite in LAB-024 next to Raichu's at the same place (same framing, slightly larger, no left edge cut, lower body behind the text box; dev build 5b775ac605), summary picture, party icons. Not seen on screen: the overworld frames (followers are off; only the 4× preview) and the shiny palette.

Still provisional: the shiny palette (the sheet has none; the body's red turns dusky rose); the icon's face is hard to read at 32 px (the sheet's icon pose is a busy bust); the front sprite loses some face detail at 64 px.

What the engine actually needs (checked): followers are off (`OW_FOLLOWERS_ENABLED FALSE`) but `OW_POKEMON_OBJECT_EVENTS` is on, so each species needs one 6-frame overworld sheet (down, down step, up, up step, left, left step; right mirrors left) and overworld palettes; no separate follower set. The party icon has two frames (the sheet's single icon is used for both, the second a pixel higher). Every species needs a shiny palette (the sheet has none, so it stays provisional). Front sprites have two frames.

### Availability audit (no placement changes; owner decision)
- Pikachu in Hoenn: Safari Zone South and Southwest only (land, 5% each, Lv 25/27). No wild Raichu. Trainers with Pikachu/Raichu (Vanessa, Wattson rematches) cannot be caught from.
- Thunder Stone: New Mauville (needs Surf); Route 124 Treasure Hunter (Yellow Shard).
- Fire Stone: Fiery Path item ball, behind Strength boulders (Strength works from Badge 4, Heat); Route 124 Treasure Hunter (Red Shard).
- Earliest Gorochu: once the Safari Zone (Route 121) is reachable and a Thunder Stone is in hand, about the fifth badge; the Fire Stone is already available by then. Read from map and script data, not played through.

### Testing aids
- Dev menu R+START → Give X… → **Gorochu kit**: Raichu Lv 30 and 60, Alolan Raichu Lv 30, Mega Raichu X Lv 50, Pikachu Lv 25, 3 Fire Stones, a Thunder Stone, Raichunite X and (since F046) TM Rain Dance.
- LAB-024 "Gorochu: matchups": three Gorochu (Static; Flash Fire; Reckless) and a Raichu against Snorlax, Camerupt (Flamethrower, Earthquake), Garchomp (Earthquake), Skarmory.
- LAB-025 "Gorochu: talent tree": Gorochu Lv 26, 45, 60 and Raichu Lv 45 with Talent moves against 1-HP Blissey (look at each list).

## Automated tests
- `test/ascension/gorochu.c` (12): species data, IDs, abilities, 540 total; Fire Stone evolves Raichu at Lv 1, 26, 60 and 100; rejects Alolan Raichu, Mega X, Mega Y, Pikachu and Gorochu (item kept); Thunder Stone Pikachu → Raichu and Raichunite X/Y still map; type chart (Ground ×4, Water ×2, Steel ×0.25, Flying ×0.5); classic Fire Punch on evolution and Thunder Punch in the reminder; Talent lists after low and late evolution; Raichu's Electric Physical choices; a TM move Raichu joined (Surf) and Fire Punch both stay after evolving (failed with the first 8-branch tree); ability slots and nodes.
- `test/ascension/gorochu_battle.c` (3): Flash Fire absorbs Ember; Mud Shot is "extremely effective"; Reckless boosts Flare Blitz and Volt Tackle ×1.2.
- `test/battle/hold_effect/eviolite.c`: its "fully evolved" example was Raichu, which now evolves; it uses Gorochu instead (marked Pokémon Ascension F045).

## Manual playtest (a058)
PLAYTEST REQUIRED. Branch `claude/charming-knuth-tp8mh4`, PR #86. On the Mac: `./scripts/build.sh`, then `./scripts/play.sh --scenario LAB-024` (or LAB-025) for the Lab, `./scripts/play.sh` for the campaign. Art is the owner's sheet converted; judge numbers, feel and how the sprites read.

**A. Matchups (LAB-024).**
1. Gorochu (Static) vs Snorlax: Fire Punch and Thunder Punch both usable; Volt Tackle and Flare Blitz cost recoil.
2. Send the Flash Fire Gorochu in against Camerupt's Flamethrower: no damage, "The power of Gorochu's Fire-type moves rose", then its Fire Punch hits harder.
3. Camerupt's or Garchomp's Earthquake: "It's extremely effective!" (4×); expect a one-hit KO.
4. Reckless Gorochu: Flare Blitz and Volt Tackle about 20% stronger than the Static one's (compare HP bars on Skarmory).
5. Compare with the Raichu.

**B. Talent lists (LAB-025).** Open each Gorochu's moves in battle (seen headless): Lv 26 has Thunderbolt, Thunder Punch, Fire Punch, Spark, Flame Charge, Protect, Thunder Wave. Lv 45 and Lv 60 have Flamethrower (in place of Thunderbolt), Thunder Punch, Fire Punch, Wild Charge (in place of Spark), Flame Charge, Protect, Thunder Wave. The 8th place is free for a TM move. Flare Blitz, Volt Tackle and Will-O-Wisp also need mastery pips on the earlier node, which Lab Pokémon do not have; a campaign Gorochu earns them by use (the late-evolution test with every pip shows all three). Judge whether that pacing suits Gorochu.

**C. Bag evolution (disposable campaign save; do not use a real save).**
1. New game (or a throwaway save). R+START → Checkpoints… → Poké Balls (or any later one), then R+START → Give X… → Gorochu kit.
2. START → BAG → Fire Stone → USE. The party preview shows Raichu Lv 30 and Lv 60 normally and "No use." on the starter, Alolan Raichu, Mega Raichu X and Pikachu.
3. Press B at "Use on which Pokémon?": back in the Bag, still ×3. Pick Alolan Raichu: "It won't have any effect.", still ×3.
4. USE again on Raichu Lv 30: evolution scene, "Congratulations! Your Raichu evolved into Gorochu!", Fire Stone ×2. (Stone evolutions cannot be stopped with B; upstream behaviour.)
5. Repeat on Raichu Lv 60: ×1. Gorochu now shows "No use." for the Fire Stone.
6. Party → Gorochu → SUMMARY: Fire/Electric, Static. TALENTS: Fire Punch and Thunder Punch both Learned.
7. Thunder Stone on Pikachu → Raichu still works; Raichunite X still lets Raichu Mega Evolve in battle.
8. R+START → PC/Bag… → Access PC → deposit one Gorochu. SAVE. Soft reset (A+B+SELECT+START), CONTINUE: Gorochu in the party and in Box 1, unchanged.

Feedback: stats, Reckless with 130 Attack and two recoil moves, the Talent paths above, placement (see audit), art once the sheet exists. Reply in chat or on the PR.

## Resource budgets and save compatibility
- New species id 1576 and dex number 1028 after every existing one; nothing renumbered. Pokédex flag arrays already hold 1032; no save-structure change, no migration, no new saved state for the item evolution.
- Old saves load as before; a Raichu in an old save can now evolve.
- Lab block unchanged in size (20 of 29 scenario slots used).
- The summary screen shows "No. 000" for Gorochu until the National Pokédex is on, as for every species outside the Hoenn Pokédex.
- Side effect: Raichu is no longer fully evolved, so Eviolite now boosts Raichu.

## Rollback
Revert the branch. A save holding a Gorochu (party or PC) would read it as an invalid species after rolling back, so evolve none in a save you intend to keep on an older build.

## Evidence and acceptance
Baseline (branch after merging the design docs into main b2bab078, before any code): `./scripts/build.sh` ok, SHA-1 c568f93e6d (main's recorded build), ROM 81.41%.

On the branch (2026-12-11, Linux container; not yet run on the owner's Mac):
- `./scripts/build.sh`: ok, SHA-1 d497ec97a29bdfa05311441d67ef218aaacd3307, ROM 81.43% (27,322,036 B; +0.02%), EWRAM 83.07%, IWRAM 86.56% (both unchanged), no warnings.
- `./scripts/build.sh --release`: ok, SHA-1 51fff770334435c97e722d7da4713787b3cf2fcc, ROM 81.69%, EWRAM 82.77%, IWRAM 86.34%. `arm-none-eabi-nm pokeemerald-release.elf` with the nightly's Lab-only pattern: no match (the Lab is not in the release). The Gorochu kit's code is in the release image but unreachable (no debug menu), as with the earlier kits.
- `./scripts/test.sh "Gorochu"`: 15 passed, 0 failed (12 in `gorochu.c`, 3 in `gorochu_battle.c`); the TM-join test failed (line 276, Fire Punch missing) before the PR #86 review fix. `./scripts/test.sh "Eviolite"`: 4 passed.
- Full `./scripts/test.sh` before the Eviolite fix: 5,660 passed, 1 failed (`eviolite.c:35`, Raichu no longer fully evolved: 5 not in [6..8]), 19 known-failing, 9 expect-failing, 419 to-do (6,108 total, 749 s).
- Full `./scripts/test.sh` on the final tree: **5,661 passed, 0 failed**, 19 known-failing, 9 expect-failing, 419 to-do (6,108 total, 751 s).
- CI on PR #86: `ai_thinking_time.c` (doubles, smart) measured 31 frames against its ceiling of 30 (main: 30; adding the species alone gives 31). Owner decision D094: ceiling 32, hard limit 60. `./scripts/test.sh test/battle/ai/ai_thinking_time.c`: 6 passed after the change.
- `python3 tools/ascension/talent_trees.py check`: ok, 1337 species, 0 errors. `python3 -m unittest test/ascension/test_talent_trees.py`: OK (8). `python3 test/ascension/test_lab_scenario.py`: OK (7). `python3 tools/ascension/lab_scenario.py check lab/scenarios/*.json`: ok, 20 scenarios.
- Save sizes: `test/save.c` (in the full suite) passes with the same SaveBlock1/2 and storage sizes (14,160 / 2,544 / 24,504).

Headless (gbashot on the dev ROM; screenshots kept local, not committed):
- LAB-024 (`python3 -I tools/ascension/lab_scenario.py inject --rom build/pokemon-ascension.gba --out <scratch>/lab24.gba --open LAB-024 lab/scenarios/*.json`): opens with Gorochu Lv 50 against Snorlax; back sprite and HP box drawn; FIGHT lists Fire Punch, Thunder Punch, Flare Blitz, Volt Tackle; "Gorochu used Fire Punch!".
- Scratch variants (not committed): Garchomp's Earthquake against an opposing Gorochu: front sprite drawn without clipping, distinct from Raichu, "It's extremely effective!", one-hit KO. Camerupt's Flamethrower into a Flash Fire Gorochu: Flash Fire message, HP unchanged (150/150).
- LAB-025 lists for Lv 26, 45 and 60 as in playtest B (re-checked for Lv 26 and 60 after the review fix, dev build 9dc48d85cb).
- Campaign (dev ROM, new game → Checkpoints → Poké Balls → Give X → Gorochu kit): Bag preview "No use." on the starter, Alolan Raichu, Mega Raichu X and Pikachu; B at the party prompt and Alolan Raichu's "It won't have any effect." both leave Fire Stone ×3; Raichu Lv 30 evolves ("Congratulations! Your Raichu evolved into Gorochu!"), ×2; Raichu Lv 60 evolves, ×1; Gorochu then shows "No use.". Summary: Fire/Electric, Static, stats as expected; TALENTS: Fire Punch and Thunder Punch Learned. Deposited the Lv 30 Gorochu in Box 1 (debug Access PC), saved, soft reset, CONTINUE: Lv 60 Gorochu in the party and the Lv 30 one in Box 1. Thunder Stone afterwards: the preview shows "No use." on every Pokémon but Pikachu, which evolves into Raichu, and the stone is used up. The party icon, overworld frames and shiny colours were not checked on screen.
- With the owner's art: `./scripts/build.sh` ok, SHA-1 82781156f82a8a7597c68dfe0c43a89006a04c94, ROM 81.43%; `./scripts/test.sh "Gorochu"` 15/15.
- Sheet conversion: first tried on a synthetic 15-pose sheet, then on the owner's sheet (see Graphics).

Fixed during testing: battle-test PARAMETRIZE needs the battle header's `i`, so the tests are split in two files; a macro clashed with `PACK` in global.h (renamed); the Defense Path test needed a mastery pip on slot 4; the Reckless test knocked Blissey out (now 999-HP Wobbuffet); the engine says "It's extremely effective!" for 4×; the sheet tool's back sprite used F044's over-the-shoulder crop and now fits the whole rear pose.

Not done here: a run on the owner's Mac; the overworld frames and shiny palette on screen; Raichu Mega Evolving with Raichunite X in a campaign battle (covered by the test of the Mega table only); a played-through check of the availability audit.
