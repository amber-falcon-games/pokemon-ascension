# Project status

Last updated: 2026-11-29 17:45 UTC (Claude session: 0.6.0 built on `feature/F027-role-progression`: F027–F031, TALENTS screen, mid-battle/contextual evolution, permanent Megas, release switch-on; full suite, then PR and owner playtest).
Current phase: Combat track (after the 0.2.0 Battle Lab foundation). D003 gate passed: the Lab is accepted.
Current feature: 0.6.0 complete for playtest: F027 role progression (affinity, mastery, three-role trees, abilities, opponents, save migration), F028 TALENTS screen, F029 mid-battle evolution, F030 contextual triggers, F031 permanent Megas; the overhaul is on in release builds (D038). Not merged to main until the owner accepts (subjective gameplay).
Done: F000–F013, F007b and F017 (spike). Releases: v0.1.0 (c204b79399) and v0.2.0 (3faa92d298, Battle Lab foundation; player build unchanged from 0.1.0).
Next eligible step: the owner playtests 0.6.0 from the PR branch (dashboard checklist). Tweaks follow on the branch, then merge to main and the 0.6.0 release.
Last known-good playable build: v0.2.0 (3faa92d298), owner smoke-tested and published.
Current engine version: pokeemerald-expansion `expansion/1.17.2` (commit 79dd4369) on `main`.
Automated tests: CI runs on each PR. `make check TESTS=test/ascension/checkpoints.c`: 10/10 PASS locally; every checkpoint was screenshot-checked with gbashot; release build has no checkpoint or Lab symbols.
Local Mac environment: verified by the owner (setup, play, 16 tests passed).
Pending owner decisions: none blocking. F027 numbers (gains, tiers, pips) are proposals to tune at the 0.6.0 playtest.
Owner actions: playtest 0.6.0 (`git checkout feature/F027-role-progression`, build, LAB-016 + campaign; dashboard checklist).

## Session handoff
- Branches (D021): each feature is on its own `feature/F0xx-*` branch and they stack. `feature/F007b-dev-checkpoints` also carries the session-branch commits: gbashot, D021 and the Done-button convention.
- Checkpoints: `data/scripts/ascension_checkpoints.inc`: menu entry `Ascension_Checkpoint_<CP>` = `Ascension_CPState_<CP>` (story steps `Ascension_Story_GymNToGymN+1` in order + `Ascension_CPTeam_<CP>`) + warp. Menu rows in `src/debug.c` (`sDebugMenu_Actions_Checkpoints`); tests in `test/ascension/checkpoints.c`. Dev builds only (`#if !defined(RELEASE)` in `data/event_scripts.s`).
- Screenshots: `tools/ascension/shots/` (gbashot, built with libmgba-dev). Screenshots go only to the dashboard, never into the repo.
- Owner dashboard: https://claude.ai/artifact/TBcNe5AUVsVQBbduRuj2Wv (ArtifactData collections data/ascension/{features,actions,activity,state,shots}). Run `date -u` before writing timestamps. Check whether the owner pressed Done (`status: done`, `done_by: owner`). Set state to idle at the end of a turn.
- F017 tooling: battle log lines "LAB clock", "LAB energy", "LAB ai" (timer 3, 4389 ticks = 1 frame). Headless comparison ROMs/scripts were scratch only.
- Known F017 findings: end-of-turn effects tick per action (re-time in F018); AI never boosts; recharge passes while sitting out; LAB-011 balance (Slaking one-shots Ninjask).
- Exact next action: wait for the owner's 0.6.0 playtest; fix what it finds on `feature/F027-role-progression`; then merge and release.
- Follow-ups: the summary shows only the first 4 of up to 8 talent moves; Leppa Berry is not an energy item; doubles HUD art; old-save contest-field migration before release; AI energy-aware move scoring if opponents exhaust themselves in the playtest.
- F015 checks: tests 18 in test/ascension/move_list.c plus test/ascension/talent_growth_battle.c. Headless flows used a local build that adds Rare Candy to a checkpoint (never commit it). Battle tests that turn the move library on set gAscensionMoveListTestOverride; the battle test runner resets it after each test.
- F015 tools: `python3 tools/ascension/talent_trees.py generate|check`; tests in test/ascension/test_talent_trees.py.
