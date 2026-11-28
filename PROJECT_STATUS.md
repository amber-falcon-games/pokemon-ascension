# Project status

Last updated: 2026-11-28 12:22 UTC (Claude session: F021 merged up the stack; #19 (F014–F021 into main) in review/CI per D029; F022 guard and counter built).
Current phase: Combat track (after the 0.2.0 Battle Lab foundation). D003 gate passed: the Lab is accepted.
Current feature: F022 guard and counter built (`feature/F022-guard`, on top of the F014–F021 stack): R cycles on to Guard; a guard cuts the next matching hit by power and type and costs energy only when it fires; a full block offers a prompted counter; the AI guards and counters (D030). The F014–F021 overhaul is merged up its stack into PR #19 (`feature/F014-move-menu` → `main`), which merges once CI and review pass (D029: owner authorised merging before the playtest). Review fixes on #19: saved-Pokémon move data kept to four slots (learn-move cancel, Elixirs, PP Ups, Battle TV).
Done: F000–F013, F007b and F017 (spike). Releases: v0.1.0 (c204b79399) and v0.2.0 (3faa92d298, Battle Lab foundation; player build unchanged from 0.1.0).
Next eligible step: merge #19 when green; open F022's PR against `main`; then F023 (delayed actions and traps). The owner's combined playtest (D026) of F014–F022 can happen any time; its feedback becomes fixes on `main`, then 0.4.0. F005c only when space is needed (D027-3).
Last known-good playable build: v0.2.0 (3faa92d298), owner smoke-tested and published.
Current engine version: pokeemerald-expansion `expansion/1.17.2` (commit 79dd4369) on `main`.
Automated tests: CI runs on each PR. `make check TESTS=test/ascension/checkpoints.c`: 10/10 PASS locally; every checkpoint was screenshot-checked with gbashot; release build has no checkpoint or Lab symbols.
Local Mac environment: verified by the owner (setup, play, 16 tests passed).
Pending owner decisions: none blocking. Open for the playtest: does a fully blocked attack keep its side effects (F022 spec)? Guard numbers.
Owner actions: the combined overhaul playtest (D026), whenever convenient (owner: "I'll play later").

## Session handoff
- Branches (D021): each feature is on its own `feature/F0xx-*` branch and they stack. `feature/F007b-dev-checkpoints` also carries the session-branch commits: gbashot, D021 and the Done-button convention.
- Checkpoints: `data/scripts/ascension_checkpoints.inc`: menu entry `Ascension_Checkpoint_<CP>` = `Ascension_CPState_<CP>` (story steps `Ascension_Story_GymNToGymN+1` in order + `Ascension_CPTeam_<CP>`) + warp. Menu rows in `src/debug.c` (`sDebugMenu_Actions_Checkpoints`); tests in `test/ascension/checkpoints.c`. Dev builds only (`#if !defined(RELEASE)` in `data/event_scripts.s`).
- Screenshots: `tools/ascension/shots/` (gbashot, built with libmgba-dev). Screenshots go only to the dashboard, never into the repo.
- Owner dashboard: https://claude.ai/artifact/TBcNe5AUVsVQBbduRuj2Wv (ArtifactData collections data/ascension/{features,actions,activity,state,shots}). Run `date -u` before writing timestamps. Check whether the owner pressed Done (`status: done`, `done_by: owner`). Set state to idle at the end of a turn.
- F017 tooling: battle log lines "LAB clock", "LAB energy", "LAB ai" (timer 3, 4389 ticks = 1 frame). Headless comparison ROMs/scripts were scratch only.
- Known F017 findings: end-of-turn effects tick per action (re-time in F018); AI never boosts; recharge passes while sitting out; LAB-011 balance (Slaking one-shots Ninjask).
- Exact next action: watch #19 CI and Codex review (fixes in d52ee23b77); merge it (D029). Then open the F022 PR to `main`, and spec F023. F022 evidence in docs/features/F022-guard-and-counter.md. F021 evidence: `make -j check` exit 0, 5490 passed, 19 known-failing (upstream).
- Follow-ups: the summary shows only the first 4 of up to 8 talent moves; Leppa Berry is not an energy item; doubles HUD art; old-save contest-field migration before release; AI energy-aware move scoring if opponents exhaust themselves in the playtest.
- F015 checks: tests 18 in test/ascension/move_list.c plus test/ascension/talent_growth_battle.c. Headless flows used a local build that adds Rare Candy to a checkpoint (never commit it). Battle tests that turn the move library on set gAscensionMoveListTestOverride; the battle test runner resets it after each test.
- F015 tools: `python3 tools/ascension/talent_trees.py generate|check`; tests in test/ascension/test_talent_trees.py.
