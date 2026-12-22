# F070 — Talent editor: every Pokémon has its own tree
Status: BUILT (PR pending)
Dependencies: F048 (editor), F062 (copy from / reset to), F062b (clean slate)
Owner decision IDs: D120 (supersedes D114-1 and D114-6: links no longer apply across Pokémon)
Branch / commit: `claude/editor-independent-trees` from main 158b2d48

## Objective and scope
Owner playtest (2026-12-22): saving Ponyta failed with "Branch br_ponyta_endure no longer exists" for Galarian Ponyta, Rapidash and Galarian Rapidash (and Protect, Reflect, Flame Wheel, Stomp, Fire Spin). Owner: "drop the auto sync to other branches and have each Pokemon's trees built independently. The only feature to retain is to allow copying from another form in the evo line, which updates levels learned based on original data. The app should also change from trying to build out move branches, to just trying to build out each Pokémon's trees." Also: "'Grows into' should appear in the Inspector too as another way to draw the line."

Cause of the error: branches were shared by every Pokémon of a line (and regional forms, Megas). Ponyta's draft deleted branches the others still used.

Built:
1. **Migration** (`tools/ascension/talent_editor/independent.py`): every branch is owned by one Pokémon. The first user (dex order) keeps the id; every other user gets its own copy (`br_<pokémon>_<move>`). Each copy holds only the moves that Pokémon has on it. 10,185 shared branches became 21,442; 0 left shared. `--check` compiles all 540 families before and after: **identical** game trees.
2. **Saving changes only the saved Pokémon** (`independent.isolate`, called by the server's save): if the saved Pokémon still references a branch another uses (an unsaved projection, an old draft), it gets its own copy; the others keep theirs, and a deletion of a branch others use is not applied. The "Shared branch changes" dialog is gone.
3. **Copy from another form** (kept): the copy is the Pokémon's own (new branch ids), with its own learnset levels ticked by default, as before.
4. **New branches** are named for the Pokémon (`br_ponyta_ember`), in the editor, auto-populate and evolution slot carrying.
5. **Evolutions** still start with their pre-evolution's branch slots in order (the game keeps progress per slot); a slot the evolution lacks is carried in as its own copy, matched by name. Deleting or merging a Ponyta branch therefore moves Rapidash's copy of it after Ponyta's slots (its moves do not change). Solarush has two pre-evolutions: its slots follow Rapidash's, and its "evolves_from" names for Zebstrika are re-paired by slot (the game pairs slots by position; only the tree check reads the names); saving either family recompiles Solarush.
6. **The app is about Pokémon trees**: the dashboard shows Trees complete / In progress / Not reviewed yet / Unsaved drafts (no "moves mapped"); the Move branches page and the "shared branch" wording are gone.
7. **Inspector "Grows into"**: lists the moves the selected move grows into (× removes a line) and a list to draw a new line, the same as dragging its growth handle.

## Explicit exclusions
Roles and role badges (removed separately, owner order: talent editor second, remove roles third). No change to the game's trees.

## Acceptance criteria
- [x] No branch is used by more than one Pokémon; compiled trees unchanged.
- [x] Saving a Pokémon never changes another Pokémon's tree.
- [x] Copy from another form gives the Pokémon its own branches.
- [x] Grows into in the Inspector.
- [ ] Owner: edit and save Ponyta (the failing case) in the editor.

## Technical approach and risks
`data/ascension/talent_editor.json` grows from 5.1 MB to 7.5 MB. Old browser drafts (localStorage) that reference old ids still save: the server isolates them. Open PR #128 (F068) rebuilds trees from the old shared data; after either merges, the other needs `independent.py --write` re-run (and its check).

## Automated tests and regression
`python3 -I test/ascension/test_talent_editor.py`: new IndependentTreesTest (no shared branch; privatize keeps compiled trees on the shared version 2 families; isolate on save; copy-from ids). `independent.py --check`.

## Manual playtest
`./scripts/talent_editor.sh`, open Ponyta, delete a move or branch, Save: it saves; Galarian Ponyta, Rapidash and Galarian Rapidash are unchanged. Open Rapidash, Copy from Ponyta: the copy's levels are Rapidash's own. Select a move: Inspector "Grows into" adds or removes a line.

## Resource budgets and save compatibility
Editor data only; the game's trees and save data do not change.

## Rollback
Revert the PR (the editor file returns to shared branches).

## Evidence and acceptance
- `independent.py --check` on the shared data (main 158b2d48): 540 families compiled before and after, 0 species differ, egg lists equal.
- After the migration, compiling every family from the editor file reproduces `data/ascension/talent_trees.json` exactly (540 compiled, 0 blocked, 0 differ).
- `python3 -I test/ascension/test_talent_editor.py`: 26 tests OK. `test_talent_trees.py` OK; `talent_trees.py check` ok (1337 species).
- Playwright against the editor (port 8799): Sam's failing case replayed as a draft (Ponyta without its Endure branch, the branch deleted), plus Grows into Ember → Flame Wheel from the Inspector: saved ("Saved and compiled"), Galarian Ponyta and Galarian Rapidash unchanged, Rapidash and Solarush only reordered (same branches), tree check passed. The test save was reverted, not committed. No script errors.
