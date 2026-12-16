# F058 — Talent trees: carry saves over tree changes
Status: BUILT (owner review pending)
Dependencies: F049 (per-branch talent block), F050 (skipped bits), F048 (node rules)
Owner decision IDs: D109
Branch / commit: `claude/f058-talent-tree-migration`

## Objective and scope
Owner, 2026-12-16: start playing a save and keep it across updates. Talent-tree edits must not break a save or bury the player in choices. Recommendation A was accepted with the owner's change. Keep whatever still matches, and pick everything else automatically:
- "The branching should be selected based on what matches, and then what the closest match is."
- Pulling a branch backward, so the next level-up re-evaluates, is "a last resort".

What was built:
- **Tree versions.** Every tree change that reaches main is recorded as a numbered snapshot in `data/ascension/talent_history/NNNN.json`.
  - Snapshot 0001 holds every species.
  - Later snapshots hold only the species that changed, plus those removed.
  - Command: `python3 tools/ascension/talent_trees.py snapshot "label"`.
  - A test fails if the trees differ from the latest snapshot.
- **ROM tables.** `talent_trees.py compile` also writes `src/data/ascension/talent_history.h`. It holds:
  - `ASC_TALENT_TREE_VERSION`;
  - for each species, every older tree that differs from today's, with the run of versions that used it.

  Unchanged species cost nothing. Today there are 0 older trees: 0001 is the baseline.
- **The save remembers its version** in `VAR_ASCENSION_TALENT_VERSION`, which was an unused var. A new game is stamped with today's version.
- **On load** (`Ascension_MigrateTalentTrees`, after F027's migration), the game remaps every Pokémon whose species' tree changed since that version. It then stamps the save. Pokémon are covered wherever they are stored:
  - the party;
  - the PC (all boxes);
  - the Day Care;
  - the retired 10th box, until it holds the Core table;
  - fusion storage.
- **The remap** (`Ascension_RemapTalents`) runs per Pokémon, with no prompts.
  1. It first reads where each old branch was, using the old tree. That gives the moves on its path up to the current node, its mastery pips and its role.
  2. **Same move:** if an old branch's current move is on a new branch, the new branch keeps it, with the old pips. If the gates alone would not reach that node, a TM-style jump holds it there, so a learned move is never lost.
  3. **Closest match:** otherwise the game takes the furthest move that old branch had learned and the new branch still has. Failing that, it takes a new branch with a move of the current move's type; the role breaks ties. Pips follow the match.
  4. **Last resort, pulled back:** a new branch nothing matches starts with no pips and no jump. It is wherever the Pokémon's level, affinity and mastery reach today, and later level-ups carry on from there.
  5. Each old and new branch is used once, best match first (score order).
  6. **A fork's option** comes from the matched move. Otherwise it is an option the old branch had taken at that fork. Otherwise it is the Pokémon's play style (the leading role's option, as at a level-up).
  7. **Skipped moves** (F050) keep their meaning, matched by move.
  8. A taught move that loses its free place steps aside as on evolving (F046), without a message. A taught move the player put over a branch follows that branch to its new place (Codex, PR #110). If that branch is gone, it takes a free place, or covers the last branch when the list is full.
  9. Last, the cached 4 moves are refreshed.

## Explicit exclusions
- **Saves from 0.10.0 or older.** These can't load anyway since F049 (D096-2: start a new game). 0.11.0 is the first release whose saves carry forward.
- **Saves made before F058 (version 0).** They are stamped as today's version, unchanged.
- **Unrecorded changes in dev builds.** A dev build with unrecorded tree edits stamps the next version number. If the trees change again before that number is recorded, saves from such a build are remapped from the recorded snapshot. Release builds always match a snapshot.
- **Balance changes outside the trees** (affinity tiers, pip costs, gate overrides) are not remapped. The node is worked out from them at play time anyway. An older tree is read with today's gate overrides (only Mightyena's and Omniyena's Counter use one).
- **Move Cores.** These are kept by move (F055) and are not touched. A mastered Core whose move joins the tree stays a Core move.
- **Loading on an older build.** A save from a newer build than the ROM is left as it is and keeps its stamp.
- **Release-to-release check (follow-up).** The proposed automatic check that the previous release's save loads is not part of F058.

## Acceptance criteria
- [x] The same move is kept on its new branch, even further along it (jump) — unit test, and headless on a real save.
- [x] Reordered fork options keep the option taken — unit test.
- [x] A removed move falls back to the closest earlier move; the next level carries on — unit test.
- [x] Pips follow the match; an unmatched new branch is pulled back — unit test (gates on).
- [x] A type match carries a branch with no move in common — unit test.
- [x] A move a TM jump skipped stays skipped, and is never used as the closest match (Codex, PR #110) — unit tests.
- [x] Version 0 and newer-build saves are stamped/left alone — unit test.
- [x] Snapshots record only changes; versions and older-tree runs are right — Python test.
- [x] The committed trees match the latest snapshot; the committed history header matches — Python tests.
- [ ] Owner: agrees with the rules above (D109) and the snapshot workflow.

## Technical approach and risks
- `ASC_TREE(species)` is now an inline function in every build. While one species is being remapped, it returns that species' older tree (`gTalentTreeOld`). That is one compare per lookup.
- The remap state takes about 700 B of EWRAM (`sRemap`).
- **Risk:** a tree change the scoring handles badly, for example a branch split into two. The result is always a valid talent block, because every branch is either matched or pulled back. The worst case is a move moved to a branch the scoring did not pick, so the Pokémon reaches it again by level.
- **Workflow risk:** forgetting `snapshot` after a tree edit. `test_talent_trees.py` fails ("the trees changed: run tools/ascension/talent_trees.py snapshot"), so `scripts/test.sh` and CI catch it. The talent editor saves the JSON; recording the snapshot is part of committing the edit.

## Automated tests and regression
- `test/ascension/talent_migration.c`: 8 tests.
- `test/ascension/test_talent_trees.py`, class `TreeHistory`: 3 tests.
- Full `./scripts/test.sh`.

## Manual playtest
There is nothing to see until a release after 0.11.0 changes a tree. Then:
1. Keep playing your 0.11.0 save on the new release.
2. Open each Pokémon's summary (BATTLE MOVES) and talent screen.
3. Expected:
   - moves it had are still there, where the tree still has them;
   - nothing asks you to choose;
   - a branch that's new to it shows its first move or whatever its level reaches.

Headless check, as done for this PR (scratch ROMs, not committed):
1. Make a save on this build: a Mudkip at Lv 7 with Water Gun, Tackle and Rock Smash.
2. Build a ROM where Mudkip's branches are reordered and Rock Smash moves to Lv 10.
3. Load the save on that ROM.
4. Repeat with the same ROM built without the snapshot (no remap).

## Resource budgets and save compatibility
- Save: one var (`VAR_ASCENSION_TALENT_VERSION`, 0x408B, was unused); no size change.
- ROM: about +2 KB today (no older trees yet). Each later tree change adds only the changed species' old trees.
- EWRAM: about 700 B.
- Rollback: an F058 save loads in older builds (the var is ignored).

## Rollback
Revert the PR. Saves keep loading; the var is unused again.

## Evidence and acceptance
- `./scripts/build.sh`: ok, ROM 81.76%.
- `./scripts/test.sh test/ascension/talent_migration.c`: 8/8 passed.
  - Codex fix check: with the skipped-node filter disabled, the new test failed.
  - Mutation check: with the jump step removed, 2 tests failed as expected. Restored afterwards.
- `python3 test/ascension/test_talent_trees.py`: 11 tests OK.
- `./scripts/test.sh` (full): exit 0, "Tests PASSED: 5766, TOTAL: 6213" (the rest are upstream skips). Python suites 6, 8, 11 and 18 tests OK.
- Headless, using a small mGBA runner with a save file (scratch, not committed):
  - Save made on this build: Mudkip Lv 7 shows Water Gun, Tackle, Rock Smash.
  - Loaded on the reordered-tree ROM with the remap: Rock Smash, Tackle, Water Gun. All kept, in the new order.
  - Same ROM without the snapshot (no remap): Tackle and Water Gun only; Rock Smash lost.
