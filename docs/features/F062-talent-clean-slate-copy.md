# F062 — Talent trees: clean slate and "Copy tree from" another form
Status: F062a BUILT (PR); F062b waiting on owner answers (D114)
Dependencies: F048 (editor), F050 (roster), F058 (tree migration)
Owner decision IDs: D114
Branch / commit: `claude/f062-talent-clean-slate`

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
- **F062b (data):** the clean slate, once the owner answers the open points (which trees count as
  already set up; Pokémon with more level-up moves than the 32 battle slots).

## Explicit exclusions
- Roster-wide move rules (a link drawn once applying to every Pokémon): dropped for now by the
  owner in favour of the clean slate and copying along a line.

## Acceptance criteria
- [x] F062a: the menu lists the family; copying replaces the tree, flags level differences with a
  tick per move, and the ticked ones use the Pokémon's own learnset level; ⌘Z undoes.
- [ ] F062b: every Pokémon not kept learns each level-up move on its own branch at its own level.

## Technical approach and risks
`POST /api/copy-preview {species, from, changes}` (server.py `copy_preview`) builds the mapping from
the source's resolved tree (each included node's level as an override) and the lists; the browser
applies it as one draft edit, dropping the override for ticked moves (so the default, its own
learnset level, applies). The copied mapping has no `keep_order`, so an evolution's slots follow its
pre-evolution's (compile_family). Risk: a structure edit after copying reaches every form sharing
the branch; the save dialog lists every Pokémon a change affects.

## Automated tests and regression
Editor change only (no ROM change in F062a). Headless browser check, below.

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
