# F068 — Moves the tools could not read go back on the trees
Status: MERGED (#128, 2026-12-23, owner: "Get it merged and I'll test it all in main"); owner playtest on main pending
Dependencies: F048 (talent editor), F058 (saves carry over tree changes), F062b (clean slate)
Owner decision IDs: D119 (answer A, 2026-12-18)
Branch / commit: `claude/d119-missing-moves`

## Objective and scope
The tools' move reader (`parse_moves` in `tools/ascension/talent_trees.py`, `parse_moves_full` in `tools/ascension/talent_editor/gamedata.py`) skipped 13 of the 935 moves in `src/data/moves_info.h`:
- a type or category written as a config choice (`B_UPDATED_MOVE_TYPES >= GEN_6 ? TYPE_FAIRY : TYPE_NORMAL`): Bite, Charm, Curse, Gust, Sand Attack, Growth, Sweet Kiss, Moonlight, Karate Chop, Snap Trap, Struggle, Water Shuriken;
- Stone Axe, because the entry before it (Power Shift) closes at the wrong indent and the reader ran on into it.

Moves the reader skips are not in the editor's pool, so the F062b clean slate left them off every tree: 573 species never learned them (a Poochyena never learned Bite, a Pidgey never learned Gust). The game itself reads these moves correctly.

1. The reader evaluates a config choice against this build's config (`include/config/general.h`, `battle.h`: `B_UPDATED_MOVE_TYPES` is `GEN_LATEST` = Gen 9, so Growth and Snap Trap, gated on `GEN_CHAMPIONS` = Gen 9 + 1, keep Normal and Grass; Codex review) and ends an entry at a `},` with any indent up to four spaces. All 935 moves are read; no other move's data changes.
2. `tools/ascension/talent_editor/restore_moves.py` (D119 A) rebuilds every family whose trees are exactly what the clean slate makes from them with the old reader, so each missing move becomes its own branch at its learnset level, as the clean slate did. Families edited by hand since the clean slate are kept as they are; their missing moves show as undecided in the editor.
3. In the repository every family matched (540 rebuilt, 0 kept): the clean slate reset all trees (D114-7) and none was edited after it.
4. Brought up to date with main on 2026-12-22, after F070 (every Pokémon its own tree) and F071 (roles removed). Those changed the editor data only by two deterministic conversions, `independent.privatize` and the role strip in `load_data`; applying them to main's old base reproduces main's editor data byte for byte. So the restored data from step 3 was put through the same two conversions instead of rerunning the restore (whose "untouched since the clean slate" test sees F070's renamed branches as hand edits): the compiled trees are identical before and after the conversion (540 families, 0 blocked, 0 species differ, egg moves equal), and tree version 4 is the same as before apart from the role keys F071 removed. `restore_moves.py` is a one-time migration for data from before F070; it is not meant to be rerun.

## Explicit exclusions
- No change to the game's move data or battle code.
- Egg moves: the restored moves are now in each family's egg move pool but no egg move list is changed (unedited families already follow the game's egg moves).
- Moves pushed past 32 branches are not placed (D114-8): they stay in the editor for the owner.

## Acceptance criteria
- [x] Both readers parse 935/935 moves; the 922 already read are unchanged.
- [x] Poochyena learns Sand Attack at 7 and Bite at 10; Pidgey Sand Attack at 5 and Gust at 9; Clefairy Sweet Kiss and Charm at 1, Moonlight at 24; Kleavor Stone Axe; Greninja Water Shuriken at 36.
- [x] Counter keeps Lv 33 on Mightyena (its Defense 60 gate went with F071).
- [x] `talent_trees.py check`: 1337 species, 0 errors; editor validation 0 errors; tree version 4 recorded.
- [x] Overflow listed (below).
- [ ] Owner playtest: a Poochyena reaching Lv 10 learns Bite.

### Moves now past 32 branches (left in the editor to place)
The restored moves take earlier slots, so these species have more moves than 32 branches:
- Gorochu: Flamethrower, Wild Charge, Flare Blitz (it inherits all of Pichu's, Pikachu's and Raichu's slots).
- Gallade and Mega Gallade: Quick Guard (Close Combat and Wide Guard were already off).
- Calyrex Ice Rider: Thrash (Torment was already off).
- Calyrex Shadow Rider: Take Down (Thrash was already off).

## Technical approach and risks
- Untouched-family test: run `CleanSlate` on the current data with game data that lacks the 13 moves (the old reader's view) and compare each family's mappings and branches with the current data. Equal means not edited by hand since the clean slate. Then the families are taken from `CleanSlate` with the fixed reader.
- Risk: slot order changes in 625 species (new branches by level). Saves are remapped by F058 (tree version 3 → 4).

## Automated tests and regression
- `python3 test/ascension/test_talent_editor.py`: roster coverage lists the new overflow and checks five restored moves; the F050 roster no-op test uses Charmander and Poochyena (the Pichu line now has overflow).
- `./scripts/build.sh`, `./scripts/test.sh`.

## Manual playtest
`./scripts/play.sh`. Debug menu → Give X → Pokémon: Poochyena Lv 9. Win one battle to reach Lv 10: "Poochyena learned Bite!". Optional: a Pidgey at Lv 8 learns Gust at 9. With a save from before this change: talents carry over, nothing asks for a choice on load.

## Resource budgets and save compatibility
No save layout change. Talent tree version 3 → 4 (`data/ascension/talent_history/0004.json`); a save made with version 3 is remapped on load by F058 (same move on its new branch).

## Rollback
Revert the PR: the trees return to version 3; a save made with version 4 is read by the older build as a newer version stamp and ignored (as for F062b).

## Evidence and acceptance
See the PR for commands and results.
