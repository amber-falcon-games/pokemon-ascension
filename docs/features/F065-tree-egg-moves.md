# F065 — Egg moves defined in the talent tree
Status: TODO (spec; owner answered D115-3 on 2026-12-17)
Dependencies: F050 (egg hatch grants), F062 (talent editor, clean slate), F064 (D115)
Owner decision IDs: D115-3, D116 (open: egg abilities)
Branch / commit: not started

## Objective and scope
The owner marks egg moves in the Talent Editor instead of relying on the hidden upstream egg-move lists.
A move node gets one of two flags:
- **Egg** — the node is learned at its level as usual, and the move is also an egg move.
- **Egg only** — the node is never reached by levelling; it is reached only when the Pokémon hatches
  knowing the move (inherited by the existing egg rules), which grants it like a TM does today (F050).

The flagged moves of a family become that family's egg-move list (the list belongs to the species
that hatches from the Egg, so flags anywhere in the family add to the base form's list). The existing
breeding rules stay: which moves pass from the parents, the four-move limit and the hatch grant.

On first load, the editor pre-flags the current upstream egg moves: a move that is already a node
gets **Egg**; a move that is not on the tree is added as an **Egg only** node at level 1 on its own
branch (the clean-slate shape, F062b). Nothing changes in game until the owner edits a flag.

## Explicit exclusions
- Egg abilities (D116, open).
- New breeding rules (chance, Mirror Herb, parent rules) — unchanged.
- Trainer Pokémon movesets.

## Acceptance criteria
- [ ] The editor shows an Egg / Egg only toggle on a move node, and marks flagged nodes on the grid.
- [ ] Compile writes each family's egg-move list from the flags; with the pre-flagged defaults the
      list equals today's upstream list (no gameplay change until edited).
- [ ] An Egg only node is never reached by level-up, Rare Candy or evolution; the talent screen
      shows it as "Egg move" rather than a level.
- [ ] A hatchling that inherited an Egg only move starts at that node (F050 grant), keeps it on
      evolving, and can relearn it like any learned move.
- [ ] Removing a flag removes the move from the egg list; the debug Find egg… picker follows the list.
- [ ] Old saves: Pokémon that already hold an egg-only move keep it.

## Technical approach and risks
- Editor data: `"egg": "also" | "only"` on a node in `talent_editor.json`; `talent_trees.json` and
  `talent_trees.h` gain a node flag bit and a per-family egg list (replacing `gSpeciesInfo[].eggMoveLearnset`
  lookups through `GetSpeciesEggMoves` when `ASCENSION_MOVE_LIST` is on).
- Runtime: level-up/candy/evolution walks skip Egg only nodes; `Ascension_GrantInheritedEggMoves`
  already grants inherited moves to their node.
- Risk: a talent-tree version bump (compile snapshots it); tests pinned to old versions are unaffected.

## Automated tests and regression
New `test/ascension/tree_egg_moves.c`: egg list from flags; Egg only node skipped on level-up and
Rare Candy; inherited Egg only move granted at hatch; unflag removes it from the list. Editor python
tests for the toggle, default pre-flagging and compile. Full suite and `talent_trees.py check`.

## Manual playtest
Talent Editor: open Ponyta, flag a move Egg only, compile, build. Debug Give X… → Find egg… Ponyta,
pick that move; hatch; its talent screen shows the move learned at its Egg only node.

## Resource budgets and save compatibility
One flag bit per node and one list per family in ROM; no save change (node progress already stored).

## Rollback
Revert the PR; the egg lists fall back to upstream `egg_moves.h`.

## Evidence and acceptance
Not started.
