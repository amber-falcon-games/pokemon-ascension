# Project status

**Design handoff (2026-12-02):** D077 (drafted as D073; renumbered on merge, see DECISIONS) authorises full four-relic quest (F035b–g); resolves D065 and D066 and replaces standalone E06 with recurring Iron Valiant. Resume woodland branch, reconcile F040 layered-HP dependency and live dashboard/branch status. See [quest design](docs/design/ascension-lore/RELIC_QUESTLINE.md), [F035b](docs/features/F035b-hollow-grove.md) and [full spec](docs/features/F035c-g-relic-questline.md). Owner requests complete end-to-end playtest before gameplay merge. No implementation/tests performed in this documentation commit; historical session status below may be stale.

Last updated: 2026-12-02 16:10 UTC (Claude: F039 built on `feature/F039-megas` (a–d); PR open for the owner's playtest. F040 #71 still waits on the owner's playtest (a045)).
Current phase: Combat track (after the 0.2.0 Battle Lab foundation). D003 gate passed: the Lab is accepted.
Current feature: F039 Megas built (PR from `feature/F039-megas`, not merged: subjective gameplay, owner playtest). F040 on `feature/F040-battle-length` (#71, owner playtest a045). F035b woodland on hold (D069).
Done: F000–F013, F007b, F017 (spike), F018–F029, F031 (0.6.0), F028b, F028c, F032, F033a/b/c readout, F034, F036, F037, F038a/b/c/c-2/d, F035a (E01–E03), asset A02. Releases: v0.1.0 (c204b79399), v0.2.0 (3faa92d298), v0.6.0 and v0.7.0 (built and published by the owner); 0.8.0 from bed16386b1 (owner).
Next eligible step: on the owner's F039 and F040 playtests, tune and merge; F039e later-generation stone spots; D064 Elite Four teams (F040d); F035b/c on the owner's ChatGPT picks (a041/a042); then the Gym 1–2 and Gym 3–4 lore slices.
Last known-good playable build: v0.7.0 (45267dd11a), owner published.
Current engine version: pokeemerald-expansion `expansion/1.17.2` (commit 79dd4369) on `main`.
Automated tests: local `test/ascension/` suite passes on `feature/F039-megas` 55f921f5 (all 25 files). GitHub Actions has started no CI run since 2026-12-02 08:40 UTC (none for #71 at b82896a4 or #74): owner to check the repository's Actions settings or minutes. CI was green on #65–#70, #72.
Pending owner decisions: D064 Elite Four teams (a040), D065 woodland relic and puzzle (a041), D066 impossible encounter (a042), D067 Key Stone (a043), D068 player HP in tier battles (a044).
Owner actions: playtest F039 (#74, dashboard a046) and F040 (#71, a045); check why GitHub Actions stopped running; answer a040 (D064) and a041/a042; build v1 from 906c7e40 (a039).

## Session handoff
- Branches (D021): each feature is on its own `feature/F0xx-*` branch and they stack. `feature/F007b-dev-checkpoints` also carries the session-branch commits: gbashot, D021 and the Done-button convention.
- Checkpoints: `data/scripts/ascension_checkpoints.inc`: menu entry `Ascension_Checkpoint_<CP>` = `Ascension_CPState_<CP>` (story steps `Ascension_Story_GymNToGymN+1` in order + `Ascension_CPTeam_<CP>`) + warp. Menu rows in `src/debug.c` (`sDebugMenu_Actions_Checkpoints`); tests in `test/ascension/checkpoints.c`. Dev builds only (`#if !defined(RELEASE)` in `data/event_scripts.s`).
- Screenshots: `tools/ascension/shots/` (gbashot, built with libmgba-dev). Screenshots go only to the dashboard, never into the repo.
- Owner dashboard: https://claude.ai/artifact/TBcNe5AUVsVQBbduRuj2Wv (ArtifactData collections data/ascension/{features,actions,activity,state,shots}). Run `date -u` before writing timestamps. Check whether the owner pressed Done (`status: done`, `done_by: owner`). Set state to idle at the end of a turn.
- F017 tooling: battle log lines "LAB clock", "LAB energy", "LAB ai" (timer 3, 4389 ticks = 1 frame). Headless comparison ROMs/scripts were scratch only.
- Known F017 findings: end-of-turn effects tick per action (re-time in F018); AI never boosts; recharge passes while sitting out; LAB-011 balance (Slaking one-shots Ninjask).
- Exact next action: when CI runs again, confirm #71 and #74 go green. Act on the owner's F039/F040 playtest feedback, then merge (both are subjective gameplay: owner acceptance first). Then F039e: place the 45 Legends: Z-A stones later in the game or after the League (D074-3), using `tools/ascension/maps/find_item_spot.py` and a headless pick-up check as in F039d. Then the Gym 1–2 lore slice.
- Follow-ups: Leppa Berry is not an energy item; doubles HUD art; old-save contest-field migration before release; AI energy-aware move scoring if opponents exhaust themselves in the playtest.
- F015 checks: tests 18 in test/ascension/move_list.c plus test/ascension/talent_growth_battle.c. Headless flows used a local build that adds Rare Candy to a checkpoint (never commit it). Battle tests that turn the move library on set gAscensionMoveListTestOverride; the battle test runner resets it after each test.
- F015 tools: `python3 tools/ascension/talent_trees.py generate|check`; tests in test/ascension/test_talent_trees.py.
