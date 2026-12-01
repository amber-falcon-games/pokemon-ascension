# Project status

Last updated: 2026-12-01 13:30 UTC (Claude session: F034 complete. #56 D052 Protect, #57 and #58 AI never prefers moves that can't work, #59 League soft lock fixed (stale AI move limitations after the timeline plans a round). Full suite at #59: 5,558 passed, 19 known-failing; `make release UNUSED_ERROR=1` rc 0. 0.8.0 ready for the owner to release).
Current phase: Combat track (after the 0.2.0 Battle Lab foundation). D003 gate passed: the Lab is accepted.
Current feature: 0.8.0 release (F034 milestone complete). Next: F038 a gripping opening (D053), spec and owner questions first.
Done: F000–F013, F007b, F017 (spike), F018–F029, F031 (0.6.0), F028b, F028c, F032, F033a/b/c readout, F034 (a–d and League fixes, #46–#59), F036, F037. Releases: v0.1.0 (c204b79399), v0.2.0 (3faa92d298), v0.6.0 and v0.7.0 (built and published by the owner).
Next eligible step: the owner releases 0.8.0 from the commit on the dashboard; F038 spec (a gripping opening) with owner questions; F035 after it (D053).
Last known-good playable build: v0.7.0 (45267dd11a), owner published.
Current engine version: pokeemerald-expansion `expansion/1.17.2` (commit 79dd4369) on `main`.
Automated tests: full suite at the #59 build (562ee2f2c3): 5,558 passed, 19 known-failing (upstream), exit 0. `make release UNUSED_ERROR=1` rc 0. League regression on Easy and Hard: every fight reached ran to a result; one AI safety-net swap logged (Flygon, Earthquake to Astonish).
Local Mac environment: verified by the owner (setup, play, 16 tests passed).
Pending owner decisions: none blocking. D052 answered (Protect lasts until its user's next action). Difficulty numbers remain proposals to tune.
Owner actions: release 0.8.0 (dashboard); optional check of the six F034c fixes (a031); battle length in real play; start thinking about lore and discovery (F035).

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
