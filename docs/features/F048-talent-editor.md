# F048 — Talent tree editor
Status: BUILT, awaiting owner review and playtest (PR open)
Dependencies: F015, F027, F028, F046, F047 (planning), F011 (Battle Lab scenarios)
Owner decision IDs: D097 (provisional choices, below), D095-3 (the redesign it serves)
Branch / commit: `claude/nice-pascal-w0z549`

## Objective and scope
A local, non-commercial web app for authoring talent trees by hand (D095-3): shared move branches
linked move to move, mapped per Pokémon, with requirements, ability nodes, drafts, auto-populate,
saving to the existing pipeline and a one-click playtest ROM in mGBA.

- **Launch:** `./scripts/talent_editor.sh` (opens http://127.0.0.1:8765/; `--port N`, `--no-browser`).
  Python 3 only (standard library); no install, no network.
- **Authoring file:** `data/ascension/talent_editor.json`, format `ascension-talent-editor` v1:
  shared branches `{id: {name, role, nodes: {id: {move, parent, level, slot}}}}` (stable ids, one
  role, one root, ≤ 4 children per node, `slot` = stable option order) and per-species mappings
  `{branches: [{branch, root, skip, eligible, nodes: {id: {level, role, points, prereqs, match}}}],
  decisions: {move: {kind: teach|exclude, reason}}, abilities}`. Sorted, indented, deterministic.
- **Compile:** editor file → `data/ascension/talent_trees.json` → `tools/ascension/talent_trees.py
  check` → `src/data/ascension/talent_trees.h`. Deterministic; a family is compiled only when every
  member that has its own learnset is saved (cosmetic forms follow their base); until then the game
  keeps the family's previous trees and the editor says which members are missing.
- **Runtime extension (game):** per-species node rules (`struct TalentNodeRule`): moves that must
  have been unlocked first (all / any; an upgraded move still counts), role points that replace
  the tier and pips at that node, option-specific rules, and fork continuations (`follows`: after a
  fork, each option grows along its own chain). Evolution keeps a node the Pokémon already learned
  even when the new species reaches it later (Charmander's Slash at 20 survives Charmeleon's 24).
  Trees without rules compile to exactly the same header as before.
- **Dashboard:** moves mapped / unmapped, Pokémon complete / remaining, search, status filter,
  Hide completed (on by default), Next Pokémon in a stable order (national dex of the family,
  then evolution depth, then form). Complete = every learnable move is on the tree, teach-only
  (where teachable) or excluded with a reason; no errors.
- **Pokémon editor:** relatives and forms (regional, Megas) as chips; Assault / Defense / Tactics
  columns on a bottom-to-top level grid (scroll, zoom); a left panel of the moves the Pokémon learns
  today (Learns naturally by level-up and evolution, Compatible TMs, Compatible HMs, Move tutors), with a
  filter, a Hide mapped toggle and Egg moves; click a move to inspect it (teach-only / exclude there);
  the right panel is an Inspector (move details, original learnset, requirements); conflicts show as a
  status badge top right (checking spinner, green check, or warning triangle with a count and a list);
  click empty space or press Esc to deselect;
  the page fits the window under a slim top navigation bar;
  drag to the grid (new branch) or onto a tile (child), drag tiles to change level or role column
  (a branch's first move moves the whole shared branch; a later move splits off with the moves after it);
  each tile has a top handle (drag up to a move: it becomes the next move) and a bottom star (drag down
  to a move: this move requires it);
  level labels stay pinned when scrolling sideways; lines use right angles only; a fork shows one
  junction, "Choose 1 of N" and option letters; branches in a role share columns when their levels do not
  overlap, and tiles narrow (to a minimum) to fit the visible width; tiles show
  type, category, sources; the inspector shows power, accuracy, PP, priority, energy cost (as in
  battle) and side effects with their chance; faded ineligible tiles with a "+" override; Requirements inspector
  (minimum level, role points, moves learned with Match All/Any, "previously unlocked moves count",
  Apply to draft); ability diamonds; conflicts on the graph and in a list that jumps to the node.
- **Drafts:** kept per Pokémon in the browser, across switches and restarts; Undo / Redo / Discard;
  Reset Pokémon with a preview; Auto-populate builds a reviewable draft with an explanation per
  move and keeps saved decisions; Save validates (incl. every other Pokémon using a changed shared
  branch, listed first in a preview), runs the game's tree check and writes the three files
  atomically (no Git commit); a changed file on disk (Git checkout, second editor) is detected.
- **Playtest in mGBA:** from the saved mapping or a valid draft. Builds a separate ROM in
  `build/talent-playtest/` (objects copied from `build/emerald`, only `ascension_moves.c`
  recompiled against a draft header, a few seconds after the first normal build), injects a Battle
  Lab scenario `TREE-1` (species / form, level, ability, item, role points, mastery pips, branch
  choices, repeatable opponent) and launches mGBA (path set in the dialog; `/Applications/mGBA.app`
  or `mgba-qt` on PATH found automatically). The repository files and `build/pokemon-ascension.gba`
  and its save are never touched; failures show the log and the ROM path.

### Starting from the game's trees (owner request, D097-7)
`python3 tools/ascension/talent_editor/import_game.py [--check]` imports every family the editor has
not mapped from `data/ascension/talent_trees.json`; compiling the result gives the game's trees
exactly. Shapes: start forks (several roots), `join` nodes (after a fork, whichever option; several
joins = a new choice), `follows` continuations as per-option chains, `keep_order` mappings, node
affinity and `evolves_from` passed through. The grid draws start forks ("Start: choose 1 of N"),
converging lines with a circle junction into joins, and the Inspector toggles a node between
"Follow every option (join)" and "Follow one option only". Save and playtest compile only the
families touched by the change (about 0.6 s per save instead of about 50 s).

## Full-roster mapping and acquisition
The [move acquisition design](../design/talent-trees/move-acquisition.md) defines the current-system roster build, direct-grant branch locking, and the separate gear, field item and tutor feasibility spike.

**Recording tree changes (F058, D109):** before committing trees saved from the editor, run `python3 tools/ascension/talent_trees.py snapshot "label"`. Saves made with the previous trees are then remapped on load. `test_talent_trees.py` fails until the change is recorded.

## Explicit exclusions
- No Git operations, no hosting, no multi-user editing (one local editor; a second one is detected
  on save).
- Nested forks (a fork after a fork in one branch) are reported, not compiled: the game keeps one
  2-bit choice per branch. Split the branch instead.
- No new art: icons, sprites and type badges are the game's own graphics, recoloured with their
  palettes.
- Mapping all 1,234 Pokémon is the owner's authoring work; only the two acceptance families are
  mapped here (below).

## Acceptance criteria
- [x] Defense Curl → Protect or Endure defined once and applied to the Charmander and Pikachu
  families; the inspector shows Protect: Lv 17, 40 Defense points, needs Defense Curl.
- [x] Electro Ball → Discharge, Thunderbolt or Volt Switch; Thunder Punch needs Discharge; Volt
  Tackle needs Volt Switch; Alolan Raichu keeps Electric Terrain after Discharge grows into Rising
  Voltage.
- [x] Charizard still unlocks Dragon Claw (needs Slash) after Slash upgrades to Air Slash; Mega
  Charizard X extends Dragon Claw to Outrage.
- [x] Auto-populate, Undo, Redo, Discard, Reset with preview, Save and reload, dashboard counts and
  the scoped shared-branch preview work in the browser.
- [x] The ROM builds from the saved editor data; a playtest ROM builds from an unsaved draft and the
  committed mapping is unchanged.
- [ ] Owner: playtest the two families in mGBA (below) and accept the editor and D097.

## Technical approach and risks
- Editor: `tools/ascension/talent_editor/` (`gamedata.py` reads moves, learnsets, TM/HM/tutor/egg
  lists, forms and graphics from the game sources; `model.py` resolves, validates and compiles;
  `autopop.py`; `playtest.py`; `server.py`; `static/`).
- Game: `include/ascension_moves.h`, `src/ascension_moves.c` (rules, follows, evolution keeps
  learned nodes), `src/ascension_talent_screen.c` (a continuation shows only the taken option),
  `tools/ascension/talent_trees.py` (rules / follows in JSON and header), `Makefile`
  (`ASC_TALENT_HEADER` for playtest builds only), Battle Lab `LAB_SLOT_TALENT_SETUP`
  (`include/battle_lab.h`, `src/battle_lab.c`, `tools/ascension/lab_scenario.py` `"talent"`).
- Risks: a fork's options are gated together in game (the fork opens when every option's
  requirements are met; warned in the editor); a choice is an option index, so options keep a
  stable slot and a pre-evolution's options must come first in the same order (an error otherwise).
- A fresh checkout has no generated `src/data/pokemon/teachable_learnsets.h`; the launcher makes it
  (one `make` target) before starting the editor.

## Automated tests and regression
- `test/ascension/talent_editor_rules.c` (7 tests): Protect gate (Lv 17, 40 Defense) on both
  families; Thunder Punch / Volt Tackle prerequisites; Alolan Raichu Rising Voltage + Electric
  Terrain; Charizard Dragon Claw after Air Slash, Mega X Outrage; Slash kept on evolving; a Lab
  talent-setup slot builds the playtest Pokémon; the talent page reads a fork continuation as the option taken.
- `test/ascension/test_talent_editor.py` (10 tests): families compile and match the game data,
  stable dump, shared branch once, Match Any met by an ancestor, conflicts (fork > 4, cycle, decreasing level, duplicate,
  capacity), eligibility override, fork order across evolution, family gating, auto-populate keeps
  decisions, save (409 on a changed file, 422 writes nothing, 200 writes).
- Updated for the new Pikachu-family trees (same mechanics, new moves): `gorochu.c` (tree tests),
  `tm_step_aside.c` (Gorochu's 8th line; the all-species check now compares with a twin without
  TM moves, since node rules decide which move a branch shows), `move_list.c` (Pikachu's line).
- `test/ascension/test_lab_scenario.py`: talent packing. `test/ascension/test_talent_trees.py`:
  Charizard's Dragon Claw node now comes from the editor.
- Full suite: `./scripts/test.sh` (results in Evidence).

## Manual playtest
1. `./scripts/talent_editor.sh`. Dashboard: 12 Pokémon complete (the two families).
2. Open Pikachu (search "pika"). Click Protect: the inspector shows Lv 17, Defense 40, Defense Curl.
3. Click **Playtest in mGBA**, choose level 40 (role points follow the level's tier: 100 each),
   the Electro Ball choice Discharge, **Build and launch** (the first time: set the mGBA path,
   e.g. `/Applications/mGBA.app`).
   The Lab opens on TREE-1 against Chansey: Pikachu has Discharge, Thunder Punch and Protect.
4. Repeat with Volt Switch: Volt Tackle at Lv 42, no Thunder Punch. Alolan Raichu at 50 with
   Discharge: Rising Voltage and Electric Terrain. Charizard Lv 40: Air Slash and Dragon Claw;
   Mega Charizard X Lv 50: Outrage.
5. Feedback: are the editor's flows clear; are D097's provisional rules right (below)?

## Resource budgets and save compatibility
- ROM 81.49% (+0.06 pt), EWRAM 83.08%, IWRAM 86.56% (rules context is EWRAM).
- Save format unchanged (choices, affinity, mastery, jumps as before). **Gameplay change for saves:**
  the Charmander and Pikachu families' trees are new (editor acceptance mappings). A saved Pokémon
  of those families keeps its level, role points and pips; its branch choices are read against the
  new branches (a choice may now point at a different option). Other species are unchanged.

## Rollback
Revert the PR. To keep the editor but restore the old trees for the two families: Reset each of
the 12 Pokémon in the editor and restore `data/ascension/talent_trees.json` and
`src/data/ascension/talent_trees.h` from `main`.

## Evidence and acceptance
See PROJECT_STATUS.md (F048 entry) for commands, results and the build hash.
