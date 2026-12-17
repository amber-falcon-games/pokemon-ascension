# F065 — Egg moves defined in the talent tree
Status: BUILT (PR), waits on owner playtest (approved 2026-12-17, D117)
Dependencies: F050 (egg hatch grants), F062 (talent editor, clean slate), F064 (D115)
Owner decision IDs: D115-3, D117
Branch / commit: claude/f065-egg-moves-abilities, c9aba0ec3f

## Objective and scope
The owner marks egg moves in the Talent Editor instead of relying on the hidden upstream egg-move lists.
A move node gets one of two flags:
- **Egg** — the node is learned at its level as usual, and the move is also an egg move.
- **Egg only** — the node is never reached by levelling; it is reached only when the Pokémon hatches
  knowing the move (inherited by the existing egg rules), which grants it like a TM does today (F050).

The flagged moves of a family become that family's egg-move list (the list belongs to the species
that hatches from the Egg, so flags anywhere in the family add to the base form's list). The existing
breeding rules stay: which moves pass from the parents, the four-move limit and the hatch grant.

The list belongs to the species that hatches from the Egg (a regional form has its own: Galarian
Ponyta's list is separate from Ponyta's; a shared branch's flag reaches both; a baby hatches for its whole line: a flag on Azumarill changes Azurill's list). Defaults keep today's
game: a node whose move is in the upstream egg list counts as **Egg** until the owner turns it off; upstream egg moves that are not on the tree stay egg moves (as
today, an inherited one joins its global chain) and are listed in the editor's Egg moves panel,
where each can be removed. An **Egg only** node is its own one-node branch (no parent, no children),
so levelling can never reach it or anything after it.

## Explicit exclusions
- Egg abilities (D116, open).
- New breeding rules (chance, Mirror Herb, parent rules) — unchanged.
- Trainer Pokémon movesets.

## Acceptance criteria
- [x] The editor shows an Egg / Egg only toggle on a move node, and marks flagged nodes on the grid.
- [x] Compile writes each edited family's egg-move list (upstream list + flagged − removed); an
      unedited family keeps the upstream list (no gameplay change until edited).
- [x] An Egg only node is never reached by level-up, Rare Candy or evolution; the talent screen
      shows it as "Egg move" rather than a level.
- [x] A hatchling that inherited an Egg only move starts at that node (F050 grant), keeps it on
      evolving, and can relearn it like any learned move.
- [x] Removing a flag removes the move from the egg list (`GetSpeciesEggMoves` reads the edited list, so the Day Care, the Move Reminder and, once PR #119 merges, the debug Find egg… picker follow it).
- [x] Old saves: nothing changes until a list is edited; a Pokémon keeps the moves it has.

## Technical approach and risks
- Editor data: `"egg": "also" | "only" | "off"` on a branch node (absent: Egg when the move is in the
  upstream list); `"egg_off": [moves]` on the family's base species for upstream egg moves that are
  not on the tree. Validation: an Egg only node has no parent and no children.
- Compile: an Egg only node is written with level 255 (`TALENT_LEVEL_EGG`), which no level reaches;
  `talent_trees.h` gains `gAscEggMoves[]`, an egg list for each species of an edited family, and
  `GetSpeciesEggMoves` reads it first when `ASCENSION_MOVE_LIST` is on.
- Runtime: `Ascension_GrantInheritedEggMoves` already jumps a branch to an inherited move's node;
  the talent screen and branch text show "Egg" instead of a level for level 255.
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
Branch `claude/f065-egg-moves-abilities` (stacked on `claude/f064-playtest-round`), 2026-12-17, run on the working tree that became the first commit:

- `./scripts/build.sh && ./scripts/test.sh` — exit 0: 5779 passed, 19 known failing, 9 expected failing, "Tests passed in 579s"; python suites (talent trees, talent editor, save check, BPS, lab scenario, E4 teams) all OK.
- Then `TalentStartAbility` was changed to treat a still-unhatched Egg like a hatched Pokémon. Rebuilt with `./scripts/build.sh` (exit 0) and re-ran `./scripts/test.sh test/ascension/ability_lines.c` (6/6 pass), `progression.c` and `solarush.c` (both pass).
- `python3 test/ascension/test_talent_editor.py` — 21 tests OK; `python3 test/ascension/test_talent_trees.py` — 12 tests OK; `python3 tools/ascension/talent_trees.py check` — ok.
- Editor checked headless with Playwright on Ponyta: the egg select, the family egg card (Ember added) and dragging Run Away → Flash Fire all worked with no script errors. Screenshots kept out of the repo.

Owner acceptance: pending playtest (Mission Control checklist).
- PR #122 review fix: egg lists now belong to the earliest pre-evolution with its own list (the species breeding produces, e.g. Azurill for Azumarill, Bonsly, Mime Jr.), following only evolution links so regional forms keep their own. `python3 test/ascension/test_talent_editor.py` — 22 tests OK (new baby-line test); `test_talent_trees.py` OK; `talent_trees.py check` ok.
