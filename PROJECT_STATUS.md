# Project status

Last updated: 2026-11-30 19:58 UTC (Claude session: F034a gym regression on feature/F034a-gym-regression: every gym checkpoint's auto battle completes; it found and fixed a sprite-tile leak in long energy battles; full suite 5,545 passed, 19 known-failing, exit 0; release build OK).
Current phase: Combat track (after the 0.2.0 Battle Lab foundation). D003 gate passed: the Lab is accepted.
Current feature: F034 (regression, economy, polish). F034a built (PR open); F034b waits on D050 (vitamins, EV berries, PP Up / PP Max); F034c from the owner's 0.7.0 playtests.
Done: F000–F013, F007b, F017 (spike), F018–F029, F031 (0.6.0), F028b, F032, F033a/b/c readout, F036 (merged on the owner's "keep merging"; owner playtests still apply). Releases: v0.1.0 (c204b79399), v0.2.0 (3faa92d298); the owner builds later releases locally.
Next eligible step: merge F034a; the owner releases 0.6.0 (dbffaa42b9, a028) and 0.7.0 (227599b824, a021) with `release.sh --commit` and playtests; D050 answers for F034b; gate tuning from pacing readouts.
Last known-good playable build: v0.2.0 (3faa92d298), owner smoke-tested and published.
Current engine version: pokeemerald-expansion `expansion/1.17.2` (commit 79dd4369) on `main`.
Automated tests: full suite at 9f3d3c9dbe (F036 with main merged, i.e. main 8afbfe3344): 5,543 passed, 19 known-failing (upstream), exit 0. `make release UNUSED_ERROR=1` rc 0.
Local Mac environment: verified by the owner (setup, play, 16 tests passed).
Pending owner decisions: D050 (F034b economy items, proposals in the F034 spec). Difficulty numbers (Easy -2 levels / 75% growth, Hard +2 / 125%) are proposals to tune.
Owner actions: build and publish 0.7.0 from main (`./scripts/release.sh 0.7.0`: the script would otherwise suggest 0.3.0, since the last tag is v0.2.0); playtest 0.7.0 (a022 F028b, a024 F032, a027 F033 + F036 + pacing readouts).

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
