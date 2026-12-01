# Project status

Last updated: 2026-12-01 17:05 UTC (Claude session handoff: F038a merged (#61); F038b starter questions (#62), playtest UI fixes (#63) and F038c road to Roxanne (this branch) merged when CI is green. Next session: lore review (owner has a separate session scanning the ChatGPT lore docs)).
Current phase: Combat track (after the 0.2.0 Battle Lab foundation). D003 gate passed: the Lab is accepted.
Current feature: F038 a gripping opening (D053/D054/D055). a, b and c built; c-2 (early tactics trainer) and d (prologue placeholder) remain.
Done: F000–F013, F007b, F017 (spike), F018–F029, F031 (0.6.0), F028b, F028c, F032, F033a/b/c readout, F034, F036, F037, F038a/b/c. Releases: v0.1.0 (c204b79399), v0.2.0 (3faa92d298), v0.6.0 and v0.7.0 (built and published by the owner); 0.8.0 from bed16386b1 (owner).
Next eligible step: F038c-2 early tactics trainer (needs a fixed-moveset override, because opponent moves come from talent trees); F038d prologue placeholder (or the owner's lore text, after the lore review); then F035 lore and discovery.
Last known-good playable build: v0.7.0 (45267dd11a), owner published.
Current engine version: pokeemerald-expansion `expansion/1.17.2` (commit 79dd4369) on `main`.
Automated tests: full suite on the F038c branch (before main merge): 5,562 passed, 19 known-failing (upstream), exit 0. Gym regression 1–8 ran to results (Gym 1 and 6 lost on the headless Easy team, as before). CI on each PR.
Pending owner decisions: a036 first-battle damage (recommend 50% easing to 25% by the first gym). Difficulty numbers remain proposals.
Owner actions: release 0.8.0 (a034) if not done; playtest NEW GAME → Rustboro (Birch's questions, the Oldale rival battle is not yet checked on screen, Wally's short tutorial); decide a036; lore review.
Owner actions: release 0.8.0 (dashboard); optional check of the six F034c fixes (a031); battle length in real play; start thinking about lore and discovery (F035).

## Session handoff
- Branches (D021): each feature is on its own `feature/F0xx-*` branch and they stack. `feature/F007b-dev-checkpoints` also carries the session-branch commits: gbashot, D021 and the Done-button convention.
- Checkpoints: `data/scripts/ascension_checkpoints.inc`: menu entry `Ascension_Checkpoint_<CP>` = `Ascension_CPState_<CP>` (story steps `Ascension_Story_GymNToGymN+1` in order + `Ascension_CPTeam_<CP>`) + warp. Menu rows in `src/debug.c` (`sDebugMenu_Actions_Checkpoints`); tests in `test/ascension/checkpoints.c`. Dev builds only (`#if !defined(RELEASE)` in `data/event_scripts.s`).
- Screenshots: `tools/ascension/shots/` (gbashot, built with libmgba-dev). Screenshots go only to the dashboard, never into the repo.
- Owner dashboard: https://claude.ai/artifact/TBcNe5AUVsVQBbduRuj2Wv (ArtifactData collections data/ascension/{features,actions,activity,state,shots}). Run `date -u` before writing timestamps. Check whether the owner pressed Done (`status: done`, `done_by: owner`). Set state to idle at the end of a turn.
- F017 tooling: battle log lines "LAB clock", "LAB energy", "LAB ai" (timer 3, 4389 ticks = 1 frame). Headless comparison ROMs/scripts were scratch only.
- Known F017 findings: end-of-turn effects tick per action (re-time in F018); AI never boosts; recharge passes while sitting out; LAB-011 balance (Slaking one-shots Ninjask).
- Exact next action: lore review session (owner). Then F038c-2 (spec section in docs/features/F038-gripping-opening.md) and F038d. Opening headless check: `tools/ascension/shots/opening.shots`; the Oldale rival battle (`Ascension_Opening_OldaleRivalBattle` in data/scripts/ascension_opening.inc) still needs an on-screen check.
- Follow-ups: Leppa Berry is not an energy item; doubles HUD art; old-save contest-field migration before release; AI energy-aware move scoring if opponents exhaust themselves in the playtest.
- F015 checks: tests 18 in test/ascension/move_list.c plus test/ascension/talent_growth_battle.c. Headless flows used a local build that adds Rare Candy to a checkpoint (never commit it). Battle tests that turn the move library on set gAscensionMoveListTestOverride; the battle test runner resets it after each test.
- F015 tools: `python3 tools/ascension/talent_trees.py generate|check`; tests in test/ascension/test_talent_trees.py.
