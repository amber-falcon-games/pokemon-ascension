# Project status

Last updated: 2026-12-01 20:54 UTC (Claude lore-review session: lore docs merged and reconciled as D056–D060; F038d montage and truck merged to main (#65, 2cca0eee). The opening v1 (F038a–d) is on main for the owner's playtest, before the 0.9.0 release build).
Current phase: Combat track (after the 0.2.0 Battle Lab foundation). D003 gate passed: the Lab is accepted.
Current feature: F038 opening v1 (a–d) complete on main; awaiting the owner's playtest (a037). F038c-2 (early tactics trainer) follows.
Done: F000–F013, F007b, F017 (spike), F018–F029, F031 (0.6.0), F028b, F028c, F032, F033a/b/c readout, F034, F036, F037, F038a/b/c/d. Releases: v0.1.0 (c204b79399), v0.2.0 (3faa92d298), v0.6.0 and v0.7.0 (built and published by the owner); 0.8.0 from bed16386b1 (owner).
Next eligible step: the owner playtests NEW GAME → Rustboro on main (a037) and gives feedback before building the release; then F038c-2 early tactics trainer; F035a–c early lore slice; F039 Megas (D059).
Last known-good playable build: v0.7.0 (45267dd11a), owner published.
Current engine version: pokeemerald-expansion `expansion/1.17.2` (commit 79dd4369) on `main`.
Automated tests: full suite at b98bfe38 (#65): 5,564 passed, 19 known-failing (upstream), rc 0. `make release UNUSED_ERROR=1` rc 0. CI green on #65. Headless opening.shots NEW GAME → first battle passes; Gym 1 regression ran to a result.
Pending owner decisions: a036 first-battle damage (recommend 50% easing to 25% by the first gym); E03 footprints option a/b/c (D058, for F035a); Key Stone placement (D059-7, for F039).
Owner actions: playtest NEW GAME → Rustboro on main (a037) and send feedback before building the release; decide a036 (first-battle damage); Volo sprite (asset A02, prompt in the F038 spec); release 0.8.0 (a034) if not done.

## Session handoff
- Branches (D021): each feature is on its own `feature/F0xx-*` branch and they stack. `feature/F007b-dev-checkpoints` also carries the session-branch commits: gbashot, D021 and the Done-button convention.
- Checkpoints: `data/scripts/ascension_checkpoints.inc`: menu entry `Ascension_Checkpoint_<CP>` = `Ascension_CPState_<CP>` (story steps `Ascension_Story_GymNToGymN+1` in order + `Ascension_CPTeam_<CP>`) + warp. Menu rows in `src/debug.c` (`sDebugMenu_Actions_Checkpoints`); tests in `test/ascension/checkpoints.c`. Dev builds only (`#if !defined(RELEASE)` in `data/event_scripts.s`).
- Screenshots: `tools/ascension/shots/` (gbashot, built with libmgba-dev). Screenshots go only to the dashboard, never into the repo.
- Owner dashboard: https://claude.ai/artifact/TBcNe5AUVsVQBbduRuj2Wv (ArtifactData collections data/ascension/{features,actions,activity,state,shots}). Run `date -u` before writing timestamps. Check whether the owner pressed Done (`status: done`, `done_by: owner`). Set state to idle at the end of a turn.
- F017 tooling: battle log lines "LAB clock", "LAB energy", "LAB ai" (timer 3, 4389 ticks = 1 frame). Headless comparison ROMs/scripts were scratch only.
- Known F017 findings: end-of-turn effects tick per action (re-time in F018); AI never boosts; recharge passes while sitting out; LAB-011 balance (Slaking one-shots Ninjask).
- Exact next action: act on the owner's opening playtest feedback (montage text and pacing are drafts; Volo uses the MAN_5 stand-in until asset A02 arrives). Montage: `data/maps/AscensionMontage_*`, `data/scripts/ascension_montage.inc`, `src/ascension_montage.c`; headless check `tools/ascension/shots/opening.shots` (skips it with START). Headless tooling in a fresh container needs `apt-get install gcc-arm-none-eabi libnewlib-arm-none-eabi binutils-arm-none-eabi libmgba-dev`.
- Follow-ups: Leppa Berry is not an energy item; doubles HUD art; old-save contest-field migration before release; AI energy-aware move scoring if opponents exhaust themselves in the playtest.
- F015 checks: tests 18 in test/ascension/move_list.c plus test/ascension/talent_growth_battle.c. Headless flows used a local build that adds Rare Candy to a checkpoint (never commit it). Battle tests that turn the move library on set gAscensionMoveListTestOverride; the battle test runner resets it after each test.
- F015 tools: `python3 tools/ascension/talent_trees.py generate|check`; tests in test/ascension/test_talent_trees.py.
