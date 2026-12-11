# F042 — Omniyena, Mightyena's evolution
Status: BUILT, awaiting the owner's playtest (art from the owner's sprite sheet, 2026-12-10)
Dependencies: F015/F027 (talent trees and gates), F029 (mid-battle evolution), F011 (Lab scenario files)
Owner decision IDs: D084 (design), D085 (implementation choices, this spec)
Branch / commit: `claude/blissful-brown-ofyosp` (from `main` 8b4ce43c, with PR #80's design commits)

## Objective and scope
A new species, **Omniyena** (Dark/Fighting, physical counterattacker), evolves from Mightyena.
- **Species:** `SPECIES_OMNIYENA` = 1573, the first custom species slot (after every upstream id, so no saved species changes). National Pokédex No. 1026 (after Pecharunt). Not added to the Hoenn Pokédex (adding it would change the Hoenn count that the Pokédex rating and diploma use).
- **Base stats:** 85 HP, 120 Atk, 100 Def, 60 SpA, 65 SpD, 75 Spe (505; Speed was 70 until D088).
- **Ability slots:** Intimidate / Strong Jaw / Moxie (hidden; Strong Jaw replaced Inner Focus, D088). Mightyena's slot 2 (Quick Feet) becomes Strong Jaw; Intimidate and Moxie carry through.
  - Classic (move library off): the saved ability number keeps its slot.
  - Talent trees (D039-2): Omniyena's ability nodes sit at the same levels and roles as Mightyena's (Strong Jaw Lv 25 Tactics, Moxie Lv 40 Assault), so a Mightyena that had Quick Feet has Strong Jaw after evolving, one with Moxie keeps Moxie, and one with neither keeps Intimidate.
- **Mightyena gets Counter at Lv 33:**
  - Level-up learnset: `LEVEL_UP_MOVE(33, MOVE_COUNTER)` (Gen 9 learnsets are the ones the game uses, `P_LVL_UP_LEARNSETS GEN_LATEST`).
  - Talent tree: Counter is a new node in Mightyena's Defense Path (Counter is on the Counter list, so it is a Defense move): Protect/Endure (17) → **Counter (33)** → Iron Tail (48). The Defense Path is **Counter's Talent line**; Iron Tail is its upgrade on Mightyena.
  - Mightyena already uses all 8 talent lines, so Counter has to join an existing line; the Defense Path is the only one whose role matches.
- **Evolution:** `EVO_LEVEL 36` with a new condition `IF_KNOWS_MOVE_LINE, MOVE_COUNTER`:
  - Talent tree: true when a line the Pokémon is using holds Counter and the line's current node is Counter's or later (Counter, or an upgrade such as Iron Tail; a TM jump past Counter in that line counts). A joined global chain counts the same way when the chain passed Counter. A line replaced by a joined chain does not count.
  - Classic: true when one of its four moves is Counter.
  - Upstream's level-up evolution check runs it, so it applies on every level-up at 36+, after a cancelled evolution (B), and mid-battle (F029). A Mightyena already above 33 or 36 gets Counter from its level (gates permitting) and evolves on its next level-up.
- **Omniyena's talent tree** (same 8 slots as Mightyena's, as evolving keeps slots):

| Slot | Mightyena | Omniyena | Unlocks |
|---|---|---|---|
| 0 Dark Physical | Crunch → Thief 18 → Assurance 22 → Sucker Punch 40 | same, then **Crunch 47 → Jaw Lock 52** | Crunch 47, Jaw Lock 52 |
| 1–3 | Tackle/Take Down; Play Rough; Normal status line | unchanged | — |
| 4 Dark Status | Taunt 28 | Taunt 28 | Taunt (already there from Lv 28; see D085-3) |
| 5 Defense Path (Counter's line) | Protect/Endure 17 → Counter 33 → Iron Tail 48 | Protect/Endure 17 → Counter 33 → **Reversal 60** | Reversal 60 |
| 6 | Fire Physical: Fire Fang 18 | **Fighting Physical: Brick Break (on evolution) → Close Combat 56** | Brick Break, Close Combat 56 |
| 7 | Ice Physical: Ice Fang 18 | **Guard Path (Defense): Ice Fang 18 → Endure 40** | Endure 40 |

  - Brick Break's node is at Lv 1 (no level, affinity or mastery gate), so an Omniyena has it as soon as it evolves, at 36 or any later level.
  - The generator's check now accepts an `"evolves_from"` name on a branch, so a slot can change line on evolving (slots 6 and 7) and the check still proves slots line up.
- **Classic learnset** (move library off): Mightyena's Gen 9 list with Counter 33, plus Brick Break as the evolution move (level 0, offered on evolving at any level), Endure 40, Taunt 42, Crunch 47, Jaw Lock 52, Close Combat 56, Reversal 60.
- **Pokédex:** category "Standoff", 1.2 m, 52.0 kg, the D084 text (line breaks fitted to the Pokédex page).
- **Graphics:** front (2 frames), back, normal and shiny palettes, icon, footprint and the 32×32 overworld frames, in `graphics/pokemon/omniyena/`. Converted from the owner's art (`source/sheet.png`, the first sheet; `source/sheet2.png`: idle and attack front poses and the walk frames; `source/back.png`: the back sprite) by `tools/ascension/assets/omniyena_sprites.py` (re-run it if a sheet changes: `python3 -I tools/ascension/assets/omniyena_sprites.py graphics/pokemon/omniyena/source/sheet.png --sheet2 graphics/pokemon/omniyena/source/sheet2.png --back graphics/pokemon/omniyena/source/back.png`): front 59×50 (both poses at one scale, feet and hindquarters aligned); back over the shoulder like the game's other back sprites: the owner's `source/back.png`, drawn on a 64×64 grid, one cell to a pixel, its fur running off the bottom (without `--back`, the first sheet's rear pose is cropped instead, `BACK_CROP`); one 16-colour palette shared by battle and overworld sprites (GBA 5-bit, red markings kept as their own entries), silhouette outlined; icon in the shared icon palette 2 (greys and red only). Overworld: down, up and left with their step frames (east mirrors west; the sheet's right-facing frames are not needed). Shiny (not in the sheet): gold mane, navy body. Footprint: Mightyena's.
- **Teachable moves:** Mightyena's, plus Brick Break, Bulk Up, Close Combat, Drain Punch, Jaw Lock, Low Kick, Low Sweep, Reversal and Superpower.
- **Battle Lab:** the scenario block grows from 4 KB to 8 KB (14 → 29 scenarios; all 14 were used). Two scenarios: LAB-020 (talent trees: a late evolution with Brick Break, a Lv 35 Mightyena whose Counter gate is still closed, Poochyena → Mightyena) and LAB-021 (classic moves: the 35 → 36 boundary with and without Counter, and Omniyena's three ability slots).

## Explicit exclusions
- A new cry (Omniyena uses Mightyena's).
- Wild or trainer Omniyena placements.
- Changing `IF_KNOWS_MOVE` for other species.

## Acceptance criteria
- [x] Omniyena exists with the stats, types, abilities, Pokédex data above; no existing species id moves; save sizes unchanged.
- [x] Mightyena learns Counter at 33 (classic learnset and talent tree); Poochyena's learnset and tree are unchanged; Poochyena still evolves at 18.
- [x] Lv 35 with Counter: no evolution. Lv 36 with Counter: evolves. With Iron Tail (Counter's upgrade, reached by level or by TM jump): evolves. No qualifying move (gate closed, or the line replaced by a joined chain, or classic without Counter): no evolution. Gaining Counter later evolves on the next level-up.
- [x] After evolving, Brick Break is in the battle list at 36 and on a late evolution; Counter and the other moves are kept; the unlocks appear at 40/47/52/56/60.
- [x] All three ability slots resolve after evolution (classic and talent).
- [ ] Owner playtest: LAB-020/021 and the field evolution (cancel and retry).
- [x] Art from the owner's sheet, checked in game (battle front and back, party icon, summary).

## Technical approach and risks
- `IF_KNOWS_MOVE_LINE` (appended to upstream's evolution-condition enum after `IF_NOT_REGION`) checked in `GetEvolutionTargetSpecies` through `Ascension_KnowsMoveOrLineUpgrade` (`src/ascension_moves.c`).
- Talent JSON hand-edited for Mightyena and Omniyena; `talent_trees.py check` accepts `evolves_from`.
- Risk: inserting Counter shifts Mightyena's Defense Path node indices (see save compatibility).
- Gates (owner follow-up, D085-1): Counter's node has its own gate, Lv 33 and Defense affinity 60, no mastery pips (other Lv 31–45 upgrades need 100 and pips). An ordinary Mightyena (66 Defense at Lv 33 by its stats) learns it at 33. A Mightyena played almost only on the attack gets Counter later, once it has 60 Defense; Iron Tail keeps its usual gate (180), which seasoning (capped at 170 a role) never reaches.

## Automated tests and regression
- `test/ascension/omniyena.c`: species data; abilities (classic slots and talent nodes); evolution boundary 35/36; Counter; Iron Tail upgrade; no qualifying move (gate closed, line replaced, classic); later qualification; Brick Break on a late evolution; the unlock levels; Poochyena → Mightyena; a mid-battle evolution (F029) at 36.
- `tools/ascension/talent_trees.py check`; `test/ascension/test_talent_trees.py`; `lab_scenario.py check`; `test/ascension/test_lab_scenario.py`.
- Full suite; dev and release builds; headless shots of the evolution, summary and Pokédex.

## Manual playtest
See PROJECT_STATUS (playtest a053) and `docs/BATTLE_LAB_SCENARIOS.md` (LAB-020, LAB-021).

## Resource budgets and save compatibility
- Species id 1573 is new; `NUM_SPECIES` grows by one (ROM tables only). National Pokédex count 1025 → 1026: the Pokédex flag arrays stay 129 bytes each (`test/save.c` unchanged).
- Mightyena's Defense Path gains a node at index 1. Saved per-branch data is by node index: a Mightyena (not yet evolved) with a TM jump on that line (only Iron Tail by TM before Lv 48) now points at Counter; Iron Tail now needs 3 mastery pips instead of 1. No migration: Iron Tail returns at 48 once the pips are there, and Counter still qualifies. Branch choices (Protect/Endure) are unchanged.
- Lab ROM block 4 KB → 8 KB (dev Lab ROM only; release builds have no block).

## Rollback
Revert the branch. No save data refers to the new species unless an Omniyena was obtained; such a Pokémon would read as an invalid species after a rollback, so roll back before the owner evolves one in a campaign save.

## Evidence and acceptance
Branch `claude/blissful-brown-ofyosp`, 2026-12-10 (container, Linux).
- `./scripts/build.sh`: ok (ROM 81.36%, EWRAM 83.04%, IWRAM 86.56%; no new libpng warnings from Omniyena's PNGs).
- `./scripts/build.sh --release`: ok (SHA-1 60417961e7, ROM 81.62%, 92 s).
- `./scripts/test.sh test/ascension/omniyena.c`: 14/14 pass.
- Full `./scripts/test.sh`: 5,610 passed, 0 failed, 19 known-failing, 9 expect-failing, 419 to-do, 6,057 total (526 s); before F042: 5,596 passed.
- `python3 tools/ascension/talent_trees.py check`: ok (1,334 species, 0 errors); `python3 -m unittest test/ascension/test_talent_trees.py`: 6 OK; `python3 tools/ascension/lab_scenario.py check lab/scenarios/*.json`: ok, 16 scenarios; `python3 -m unittest test/ascension/test_lab_scenario.py`: 6 OK.
- Headless (gbashot on the Lab ROM, screenshots not committed):
  - LAB-021: Mightyena Lv35 with Counter KOs a Blissey, grows to 36, "What? Mightyena is evolving!", "Mightyena evolved into Omniyena!"; back sprite and party icon read cleanly; Intimidate shown on switch-in; its list then has Counter, Crunch, Assurance.
  - LAB-020: Mightyena Lv50 grows to 59 and evolves; Omniyena's ATTACK list: Sucker Punch, Take Down, Play Rough, Counter, **Brick Break**, Ice Fang. An earlier run with a tree Mightyena at 35 reached 39 without evolving (Counter's gate still closed).
  - A one-off Lab battle Omniyena vs Omniyena (front sprite, back sprite, names, HP box, move info): no clipping or palette errors seen on the placeholder.
- Follow-up (owner, 2026-12-10): the sheet converted; Counter's own gate. `./scripts/build.sh` ok (456717b546, no warnings); `./scripts/test.sh test/ascension/omniyena.c` 15/15 (new: Counter's gate, Lv 32 / Defense 59 / 60, a seasoned Lv 33 Mightyena); `test_talent_trees.py` 7 OK. Headless Lab Omniyena vs Omniyena: new front and back sprites on the battle platforms, party icon, summary (front sprite; the summary shows No. 000 before the National Pokédex, as for any Pokémon outside the Hoenn Pokédex). The overworld sprites are not shown anywhere in game yet (followers are off; no NPC uses them).
- Second sheet (owner, 2026-12-10): attack pose and walk frames. `./scripts/build.sh` ok (d0b0ed4ec4, no warnings). Headless: the opponent's Omniyena enters in the attack pose (mouth open, head lowered) and settles into the idle pose without shifting; back sprite unchanged.
- Not checked headless: the Pokédex page (text and layout), the summary screen, the field evolution with B (cancel) and the retry on the next level-up (upstream's flow, unchanged), Strong Jaw/Moxie triggering in battle (covered by upstream's ability tests, not for Omniyena specifically). Left for the owner's playtest (a053).

## Owner playtest 1 (2026-12-10, on main after PR #81)
- **Back sprite:** sat small and whole-bodied, unlike the other back sprites (zoomed, over the shoulder). Now cropped from the sheet's rear pose to head, mane and shoulders and enlarged (`BACK_CROP` in `omniyena_sprites.py`). Owner: the left edge was cut off. The sheet's rear pose is full-length and side-on, so no crop is both large and whole (the whole one is about 38 px tall, mostly behind the text box); the owner supplied a new back sprite drawn for the frame (`source/back.png`, `--back`). Converted at one grid cell to a pixel; the palette is re-fitted over all poses (front, icon and overworld silhouettes unchanged, only colour indices). `./scripts/build.sh` ok (60e97395af); headless Lab battle (temporary scenario with Omniyena leading) checked: head, ears and mane whole, fur off the bottom, as Mightyena's.
- **"Used Brick Break" after evolving mid-battle:** reproduced in LAB-020 (COUNTER, Blissey on 1 HP faints from its own Double-Edge recoil before Mightyena acts; Mightyena evolves on the experience; its action then ran with no foe on the field). Cause: the battle move list is rebuilt on evolving and the pending action is kept by slot, so Fire Fang's slot became Brick Break. Fix: `Ascension_FixActionAfterEvolve` (`src/battle_script_commands.c`): the pending action keeps the chosen move (found in the new list), and is dropped when no foe is left on the field or the move is gone; the Lab's queued follow-up and waiting counter (also by slot) are cleared on evolving (`LabForgetMoveSlots`). Test: `test/ascension/omniyena.c` (16 tests, 16 pass). Headless: same LAB-020 sequence, no action after "evolved into Omniyena!".
