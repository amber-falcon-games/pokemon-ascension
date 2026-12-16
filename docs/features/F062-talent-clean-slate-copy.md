# F062 — Talent trees: clean slate and "Copy tree from" another form
Status: F062a MERGED; F062b BUILT (PR), waiting on owner acceptance
Dependencies: F048 (editor), F050 (roster), F058 (tree migration)
Owner decision IDs: D114
Branch / commit: `claude/f062-talent-clean-slate` (F062a), `claude/f062b-clean-slate` (F062b)

## Objective and scope
The owner (D114, 2026-12-16): start the talent trees from a clean slate with no rules: every Pokémon
learns each move at the level it learns it today, without chains, apart from the trees the owner has
already set up. The owner then adds branches and requirements over time. For evolution lines the owner
starts at the lowest form, then copies its tree to the next form (or resets a form, such as a Mega,
to another form's tree), adapting levels where the other form learns a move at a different level.

- **F062a (editor):** a "Copy tree from…" menu on each Pokémon, listing the other members of its
  family (evolutions and forms). Copying gives this Pokémon the other form's branches (the same shared
  branches, so later structure edits reach the whole line, D114-6: stages differ only in levels and
  extra moves), with the other form's levels, rules and choices. A dialog lists every move whose
  level differs from this Pokémon's own learnset, ticked to take its own level (the owner's example:
  Ivysaur learns Leech Seed at 30, not Bulbasaur's 20), moves it cannot learn, and its level-up moves
  the copy leaves out (left in the pool to place). Undo restores the previous tree.
- **F062b (data):** the clean slate. D114-7: reset every tree, the owner's own included. D114-8 (B):
  moves past the 32 battle slots stay in the editor's pool for the owner to place.
  `tools/ascension/talent_editor/clean_slate.py --write` gives every Pokémon one branch per move:
  each level-up move at its own learnset level (evolution moves at the evolution level), plus any
  move its old tree taught that its learnset lacks, at the level it unlocked. Branches are shared
  per family (`br_<family>_<move>`) so an evolution starts with its pre-evolution's slots, in order
  (an empty slot where it does not learn that move); Solarush keeps its two-parent
  `evolves_from` map. Kept: ability nodes, decisions citing an owner decision (Dnnn), and node
  role-point gates (Counter's Defense 60, D085-1). Gone: every upgrade chain, fork and rule.

## Explicit exclusions
- Roster-wide move rules (a link drawn once applying to every Pokémon): dropped for now by the
  owner in favour of the clean slate and copying along a line.

## Acceptance criteria
- [x] F062a: the menu lists the family; copying replaces the tree, flags level differences with a
  tick per move, and the ticked ones use the Pokémon's own learnset level; ⌘Z undoes.
- [x] F062b: every Pokémon learns each level-up move on its own branch at its own level; moves past
  32 branches are reported and left in the pool.

## Technical approach and risks
`POST /api/copy-preview {species, from, changes}` (server.py `copy_preview`) builds the mapping from
the source's resolved tree (each included node's level as an override) and the lists; the browser
applies it as one draft edit, dropping the override for ticked moves (so the default, its own
learnset level, applies). The copied mapping has no `keep_order`, so an evolution's slots follow its
pre-evolution's (compile_family). Risk: a structure edit after copying reaches every form sharing
the branch; the save dialog lists every Pokémon a change affects.

## Automated tests and regression
F062a: editor change only; headless browser check, below.
F062b: the trees changed under many tests written for the hand-built trees (forks, rules, upgrade
chains), which no repository tree now has. Tests of those mechanics read tree version 2 instead:
C tests set `gTalentTreeTestVersion = 2` (TESTING only: `Ascension_Tree` returns the species' tree
from talent_history.h); editor tests lay `test/ascension/fixtures/talent_editor_v2_families.json`
(Charmander, Pichu, Bulbasaur, Galarian Articuno as they were) over the current data. Omniyena's
tests that are about Counter's current gate read the current tree (Counter is now its own branch,
so Iron Tail no longer counts as an upgrade of it).

## Manual playtest
`./scripts/talent_editor.sh`, open Ivysaur (or Mega Venusaur), choose "Copy tree from… > Bulbasaur",
untick one level, press Copy: the tree matches Bulbasaur's with the ticked moves at the Pokémon's
own levels; ⌘Z brings the old tree back. Save mapping to keep it.

## Resource budgets and save compatibility
F062a writes nothing until the owner saves. A saved tree change needs `talent_trees.py snapshot`
(F058) so older saves remap on load.

## Rollback
Revert the commit; saved editor data stays valid.

## Evidence and acceptance
- `curl -X POST localhost:8799/api/copy-preview -d '{"species":"SPECIES_IVYSAUR","from":"SPECIES_BULBASAUR"}'`:
  7 branches, 7 level differences (Seed Bomb 18 → 20, Power Whip 33 → 45, Take Down 21 → 25,
  Solar Beam 36 → 50, Synthesis 27 → 35, Worry Seed 27 → 40, Sweet Scent 24 → 30).
- Headless Chromium on Mega Venusaur, copy from Bulbasaur with Seed Bomb unticked: toast "6 levels set
  to Mega Venusaur's own"; Seed Bomb stays at 18, Power Whip 51, Solar Beam 58, Synthesis 37; dialog
  also lists "Mega Venusaur also learns: Petal Blizzard, Petal Dance".

F062b (`claude/f062b-clean-slate`):
- `python3 tools/ascension/talent_editor/clean_slate.py --write`: species 1234, branches 10185
  (was 6527), blocked families 0, validation errors 0; `talent_trees.py check`: ok, 1337 species,
  0 errors. Left in the pool past 32 branches: Calyrex (Ice) Torment; Calyrex (Shadow) Thrash;
  Gallade and Mega Gallade Wide Guard, Close Combat.
- `talent_trees.py snapshot` (tree version 3, 1332 species changed) and `compile`.
- Samples: Ivysaur Seed Bomb 20, Solar Beam 50 (its own levels); Mightyena Counter 33 with Defense 60
  (header `{SPECIES_MIGHTYENA, 21, 0, 60}`); Charizard Air Slash and Dragon Claw at 36.
- `./scripts/build.sh`: OK, ROM 83.61%.
- `python3 test/ascension/test_talent_trees.py`: 11 OK. `python3 test/ascension/test_talent_editor.py`:
  18 OK.
- `./scripts/test.sh test/ascension/X.c`: talent_migration 8/8, branch_choice 3/3, battle_evolution
  5/5, omniyena 17/17, solarush 15/15, gorochu 12/12, direct_grant 8/8, talent_growth_battle 2/2,
  move_list 16/16, talent_editor_rules 7/7.
- Fixed in passing: `model.load_data` bound its default path at import, so the editor save test
  read the real file instead of its temporary copy.
- First full suite (`./scripts/build.sh && ./scripts/test.sh`) found 20 more tests built on the old
  trees (move_cores, move_cores_battle, progression, progression_battle, talent_screen,
  tm_step_aside, gear_spike, guard, battle_list_32 AI timing: the player's Zigzagoon now has more
  moves). Each now pins tree version 2; `test/ascension/wide_tree.h` pads the pinned tree too. The
  one remaining failure, "Badge boost Speed 1/18", passed alone on this branch and on main (5/5 each)
  and in the rerun: not caused by F062b.
- Full suite rerun: exit 0. 5771 passed, 0 failed, 19 known failing (as on main), 9 expected
  failing, 419 to-do, 6218 total; python tests 11 + 18 + 3 + 3 + 6 + 8 OK.
- Codex (PR #120): moves the old trees admitted with an explicit `eligible` override, such as Pikachu's
  and Raichu's Volt Switch and Volt Tackle, were left as ineligible nodes and dropped. `clean_slate.py`
  now carries that eligibility forward. Regenerated from main's editor data
  (`clean_slate.py --write --base <main's talent_editor.json>`), giving 69 more nodes in the game
  trees. The unreleased snapshot 3 was replaced (still tree version 3). `talent_trees.py check`: ok,
  0 errors. The full suite was rerun: exit 0, 5771 passed, 0 failed, 19 known failing; python tests OK.
