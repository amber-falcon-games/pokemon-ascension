# F059 — Release save check: a save from the last release loads on the new build
Status: BUILT (engineering; no owner decision needed)
Dependencies: F058 (talent tree versions), F010 release script, headless shot harness (`tools/ascension/shots/`)
Owner decision IDs: none (owner request 2026-12-16: "do those 2 updates now")
Branch / commit: `claude/f059-save-check-and-docs` from main 149d576e50

## Objective and scope
Before a release is tagged, prove automatically that a game saved on the previous release still loads on the new build, with the same party, money and PC.
- `scripts/save_check.sh [--from REF]` builds the old release (default: latest `v*` tag) in a git worktree under `build/save-check/`, plays a scripted new game on it headlessly (debug new game, the "Relic: Jirachi, all full" checkpoint: a full party and every PC box full, then save), then continues that save on the old ROM and on the new ROM.
- On load the game fills a 92-byte summary in EWRAM (`gAscSaveCheck`, magic "ASC1"): talent version, party count, Bad Eggs, money, PC count and a PC hash, and per party slot species, level, EXP and personality. The harness reads it by symbol from the ELF.
- Pass: the new build reaches the overworld, has a non-empty party and PC, no Bad Eggs, and (if the old build has the summary) the same party, money and PC as the old build. Talent version may go up (F058 migration).
- `scripts/release.sh` runs it as step 4b; a failure stops the release before anything is tagged. If the harness cannot be built locally (no libmgba), it warns and points to the GitHub workflow.
- `.github/workflows/save-compat.yml` runs it on every `v*` tag (against the previous tag) and on demand (`from` input).

## Explicit exclusions
- No gameplay change, no save-structure change (the summary lives only in EWRAM, filled on load).
- Does not exercise every system in a save (gear, fusion storage, Day Care, quests); it checks the save loads and the core state is intact. F058's unit tests cover talent remapping.
- Releases older than 0.11.0 are skipped (exit 3): 0.11.0 asks players to start a new game (D096-2), so the first real check is 0.11.0 → the next release. Until 0.11.0 is tagged, the default (latest tag v0.10.0) reports SKIPPED; use `--from <commit>` to check against main.

## Acceptance criteria
- [x] Same build (`--from HEAD`) passes.
- [x] A build with a deliberately broken save layout fails (exit 1) with a clear reason.
- [x] A pre-F059 build (no summary) still checks the new side.
- [x] A changed talent tree passes, with the talent version going up.
- [x] `release.sh` stops on failure before tagging.
- [x] Python unit tests for the summary parser and version rules.

## Technical approach and risks
- `gbashot` gained `--save FILE` (load a .sav before reset) and `peek NAME ADDR LEN` (print memory as hex).
- Input scripts: `tools/ascension/save_compat/make_save.shots`, `continue.shots.in` (addresses filled from the ELF).
- Risk: a menu or title-screen change can break the scripted inputs. Then the check fails with "did not load into the field" on both sides; adjust the scripts. The old side runs the old ROM with its own timing, so only the current scripts matter.
- Cost: about 3 minutes including one old build (cached by commit afterwards).

## Automated tests and regression
- `python3 -m unittest test/ascension/test_save_check.py` (in `./scripts/test.sh`).
- `./scripts/save_check.sh --from HEAD`.

## Manual playtest
None needed (engineering only). The owner can run `./scripts/save_check.sh` on the Mac after `brew install mgba` (libmgba); without it the script reports SKIPPED and the GitHub workflow covers it.

## Resource budgets and save compatibility
EWRAM +92 bytes (`gAscSaveCheck`). No save change.

## Rollback
Revert the PR; nothing is saved.

## Evidence and acceptance
Local runs (2026-12-16, Linux container, libmgba 0.10):
- After review (Codex: the first test save had an empty PC, so lost boxes would pass): `python3 -I tools/ascension/save_compat/save_check.py --from HEAD`: PASS, party 6 (Lv 27–29), PC 270, money 14000, same on both sides. A save with an empty PC now fails the check.
- Earlier runs, with the single-Mudkip save:
- `./scripts/save_check.sh --from HEAD`: PASS (Mudkip species 258 Lv 7, money 3000), 2m52s including the old build.
- Broken layout (u32 inserted at the start of `struct SaveBlock1`, scratch ROM, reverted): FAIL "did not load into the field", exit 1.
- `--from c9ad620e82` (main before F059): PASS, new side only.
- Changed Mudkip tree (scratch ROM, JSON restored): PASS, talent version 1 → 2.
- Full `./scripts/test.sh` on 0655e7275b: 5,767 passed, 0 failed, 19 known-failing, 9 expect-failing, 419 to-do (677 s), Python tool tests included.
