# Project status

**F035b–g Echoes of the Forgotten (2026-12-02 16:45 UTC, parallel session):** BUILT on `claude/funny-mccarthy-r6rcqw` (stacked on `feature/F035b-woodland` and `feature/F040-battle-length`), AWAITING the owner's end-to-end playtest (dashboard a047; icon placeholders a048). Not merged; PR only after the playtest. Docs merged to main in #73 (quest decisions are D076/D077). Evidence and as-built notes: [F035c–g spec](docs/features/F035c-g-relic-questline.md#as-built-2026-12-02-branch-claudefunny-mccarthy-r6rcqw). Dev checkpoints: R+START > Relic quest… (10 rows, `data/scripts/ascension_checkpoints.inc`); Lab LAB-018/019; tests `test/ascension/relic_quest.c`; map tools `tools/ascension/maps/`. Exact next action: act on the owner's playtest feedback, then open the PR (merge only when green and accepted). If F040 changes before then, merge it again into this branch (the boss uses `Ascension_SetOpponentHpTiers`).

Last updated: 2026-12-02 00:20 UTC (Claude: v1 release candidate 906c7e40 on the dashboard (a039); F038c-2 merged (#70) after it. Waiting on owner decisions D064–D068 (dashboard a040–a044) before F040, F035b, F035c and F039 can finish).
Current phase: Combat track (after the 0.2.0 Battle Lab foundation). D003 gate passed: the Lab is accepted.
Current feature: blocked on decisions. F040 built on `feature/F040-battle-length` (not merged: D068, the player's HP in tier battles). F035b woodland map built on `feature/F035b-woodland` (puzzle, shrine and relic wait for D065).
Done: F000–F013, F007b, F017 (spike), F018–F029, F031 (0.6.0), F028b, F028c, F032, F033a/b/c readout, F034, F036, F037, F038a/b/c/c-2/d, F035a (E01–E03), asset A02. Releases: v0.1.0 (c204b79399), v0.2.0 (3faa92d298), v0.6.0 and v0.7.0 (built and published by the owner); 0.8.0 from bed16386b1 (owner).
Next eligible step: on D068, finish F040 (player HP in tier battles if (a)), regression, merge; on D064, F040d Elite Four teams; on D065, F035b puzzle, shrine and relic; on D066, F035c; on D067, F039.
Last known-good playable build: v0.7.0 (45267dd11a), owner published.
Current engine version: pokeemerald-expansion `expansion/1.17.2` (commit 79dd4369) on `main`.
Automated tests: CI green on #65–#69 (full suite in 4 shards). Local full suite at b98bfe38: 5,564 passed, 19 known-failing. Merged main f3195355: build rc 0, opening.shots to the first battle with no asserts, montage skips with no asserts.
Pending owner decisions: D064 Elite Four teams (a040), D065 woodland relic and puzzle (a041), D066 impossible encounter (a042), D067 Key Stone (a043), D068 player HP in tier battles (a044).
Owner actions: build v1 from 906c7e40 (a039); playtest (a037); answer a040–a044.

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
