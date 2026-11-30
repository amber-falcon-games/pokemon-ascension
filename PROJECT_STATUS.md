# Project status

Last updated: 2026-11-30 08:00 UTC (Claude session: 0.6.0 merged to main via PR #34 (68697fefda) after owner acceptance (D043); full suite at dac8731b1b: 5,525 passed, 19 known-failing, exit 0; PR CI green).
Current phase: Combat track (after the 0.2.0 Battle Lab foundation). D003 gate passed: the Lab is accepted.
Current feature: none in progress. 0.6.0 (F027–F029, F031; F030 retired by D043) is on main. The owner builds the 0.6.0 release from main.
Done: F000–F013, F007b, F017 (spike), F018–F029, F031 (0.6.0). Releases: v0.1.0 (c204b79399), v0.2.0 (3faa92d298); 0.6.0 to be built by the owner from main.
Next eligible step: after the owner's 0.6.0 release, F032 (campaign trainer/gym AI and wild balance), spec first. The TALENTS redesign follows the owner's mockup.
Last known-good playable build: v0.2.0 (3faa92d298), owner smoke-tested and published.
Current engine version: pokeemerald-expansion `expansion/1.17.2` (commit 79dd4369) on `main`.
Automated tests: full suite at dac8731b1b (the merged PR head): 5,525 passed, 19 known-failing (upstream), exit 0; PR #34 CI green.
Local Mac environment: verified by the owner (setup, play, 16 tests passed).
Pending owner decisions: none blocking. The TALENTS redesign waits on the owner's mockup (docs/design/TALENTS_MOCKUP_PROMPT.md).
Owner actions: build the 0.6.0 release from main; make the TALENTS mockup when convenient.

## Session handoff
- Branches (D021): each feature is on its own `feature/F0xx-*` branch and they stack. `feature/F007b-dev-checkpoints` also carries the session-branch commits: gbashot, D021 and the Done-button convention.
- Checkpoints: `data/scripts/ascension_checkpoints.inc`: menu entry `Ascension_Checkpoint_<CP>` = `Ascension_CPState_<CP>` (story steps `Ascension_Story_GymNToGymN+1` in order + `Ascension_CPTeam_<CP>`) + warp. Menu rows in `src/debug.c` (`sDebugMenu_Actions_Checkpoints`); tests in `test/ascension/checkpoints.c`. Dev builds only (`#if !defined(RELEASE)` in `data/event_scripts.s`).
- Screenshots: `tools/ascension/shots/` (gbashot, built with libmgba-dev). Screenshots go only to the dashboard, never into the repo.
- Owner dashboard: https://claude.ai/artifact/TBcNe5AUVsVQBbduRuj2Wv (ArtifactData collections data/ascension/{features,actions,activity,state,shots}). Run `date -u` before writing timestamps. Check whether the owner pressed Done (`status: done`, `done_by: owner`). Set state to idle at the end of a turn.
- F017 tooling: battle log lines "LAB clock", "LAB energy", "LAB ai" (timer 3, 4389 ticks = 1 frame). Headless comparison ROMs/scripts were scratch only.
- Known F017 findings: end-of-turn effects tick per action (re-time in F018); AI never boosts; recharge passes while sitting out; LAB-011 balance (Slaking one-shots Ninjask).
- Exact next action: the owner builds the 0.6.0 release from main. Then write the F032 spec (campaign trainer/gym AI and wild balance, including energy-aware AI move scoring).
- Follow-ups: the summary shows only the first 4 of up to 8 talent moves; Leppa Berry is not an energy item; doubles HUD art; old-save contest-field migration before release; AI energy-aware move scoring if opponents exhaust themselves in the playtest.
- F015 checks: tests 18 in test/ascension/move_list.c plus test/ascension/talent_growth_battle.c. Headless flows used a local build that adds Rare Candy to a checkpoint (never commit it). Battle tests that turn the move library on set gAscensionMoveListTestOverride; the battle test runner resets it after each test.
- F015 tools: `python3 tools/ascension/talent_trees.py generate|check`; tests in test/ascension/test_talent_trees.py.
