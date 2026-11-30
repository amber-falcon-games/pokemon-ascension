# Project status

Last updated: 2026-11-30 15:00 UTC (Claude session: F033a/b built on feature/F033-tips (stacked on F032); full suite at eac068e2ae: 5,540 passed, 19 known-failing, exit 0; PRs #38 (F032), #39 (F036), F033 PR open, all awaiting the owner's playtest).
Current phase: Combat track (after the 0.2.0 Battle Lab foundation). D003 gate passed: the Lab is accepted.
Current feature: F033 (tips, bosses; D049) on feature/F033-tips, stacked on F032 (PR #38). F036 on PR #39. F033c pacing waits on playtest data.
Done: F000–F013, F007b, F017 (spike), F018–F029, F031 (0.6.0). Releases: v0.1.0 (c204b79399), v0.2.0 (3faa92d298); 0.6.0 to be built by the owner from main.
Next eligible step: the owner playtests F032, F036 and F033; merge in order (F032, then F033, then F036). Then F033c pacing with numbers from play, and F034.
Last known-good playable build: v0.2.0 (3faa92d298), owner smoke-tested and published.
Current engine version: pokeemerald-expansion `expansion/1.17.2` (commit 79dd4369) on `main`.
Automated tests: full suite at the F028b code commit: 5,527 passed, 19 known-failing (upstream), exit 0. `make release UNUSED_ERROR=1` rc 0 (the nightly's strict setting; fixed on this branch).
Local Mac environment: verified by the owner (setup, play, 16 tests passed).
Pending owner decisions: none blocking. Difficulty numbers (Easy -2 levels / 75% growth, Hard +2 / 125%) are proposals to tune.
Owner actions: publish the release from main @ f3f54c56ef (a021); playtest F028b on main (a022); playtest F032 (a024), F036 and F033 (a027).

## Session handoff
- Branches (D021): each feature is on its own `feature/F0xx-*` branch and they stack. `feature/F007b-dev-checkpoints` also carries the session-branch commits: gbashot, D021 and the Done-button convention.
- Checkpoints: `data/scripts/ascension_checkpoints.inc`: menu entry `Ascension_Checkpoint_<CP>` = `Ascension_CPState_<CP>` (story steps `Ascension_Story_GymNToGymN+1` in order + `Ascension_CPTeam_<CP>`) + warp. Menu rows in `src/debug.c` (`sDebugMenu_Actions_Checkpoints`); tests in `test/ascension/checkpoints.c`. Dev builds only (`#if !defined(RELEASE)` in `data/event_scripts.s`).
- Screenshots: `tools/ascension/shots/` (gbashot, built with libmgba-dev). Screenshots go only to the dashboard, never into the repo.
- Owner dashboard: https://claude.ai/artifact/TBcNe5AUVsVQBbduRuj2Wv (ArtifactData collections data/ascension/{features,actions,activity,state,shots}). Run `date -u` before writing timestamps. Check whether the owner pressed Done (`status: done`, `done_by: owner`). Set state to idle at the end of a turn.
- F017 tooling: battle log lines "LAB clock", "LAB energy", "LAB ai" (timer 3, 4389 ticks = 1 frame). Headless comparison ROMs/scripts were scratch only.
- Known F017 findings: end-of-turn effects tick per action (re-time in F018); AI never boosts; recharge passes while sitting out; LAB-011 balance (Slaking one-shots Ninjask).
- Exact next action: wait for the owner's F032 playtest on its PR; tweaks on `feature/F032-campaign-ai`; merge after acceptance. Then the F033 spec.
- Follow-ups: Leppa Berry is not an energy item; doubles HUD art; old-save contest-field migration before release; AI energy-aware move scoring if opponents exhaust themselves in the playtest.
- F015 checks: tests 18 in test/ascension/move_list.c plus test/ascension/talent_growth_battle.c. Headless flows used a local build that adds Rare Candy to a checkpoint (never commit it). Battle tests that turn the move library on set gAscensionMoveListTestOverride; the battle test runner resets it after each test.
- F015 tools: `python3 tools/ascension/talent_trees.py generate|check`; tests in test/ascension/test_talent_trees.py.
