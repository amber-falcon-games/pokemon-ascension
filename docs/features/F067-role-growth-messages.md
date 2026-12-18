# F067 — Role growth outside level-ups is announced
Status: Merged (PR #125, owner OK in chat); waits on owner playtest
Dependencies: F027 (growth from affinity in battle), F034b (vitamins change role affinity), F063 (debug Role points)
Owner decision IDs: none new (owner playtest report, 2026-12-18: "bumping up the role points auto learns the moves in the background without actually saying anything")
Branch / commit: `claude/f067-growth-messages`

## Objective and scope
A move tree branch can open when role affinity rises without a level-up. In battle this is announced (F027, `Ascension_GrowthPending`). Outside battle it was silent: the move simply appeared in the list. Two paths raise affinity outside battle:
1. Role items used from the Bag (vitamins, feathers: `Ascension_UseEconomyItem` via `TryAscensionEconomyItem` in `src/party_menu.c`).
2. The debug menu's Role points option (`Ascension_DebugRoleStep`, `data/scripts/debug.inc`).

Both now show each growth with the level-up wording and fanfare: "X learned Y!" or "X's A grew into B!". A branch point opens the branch choice screen from the Bag (as a Rare Candy does, F061). In the debug menu it takes the play-style choice and says so. A new ability from an ability line is announced too: "X's ability became Y!".

## Explicit exclusions
- Lowering affinity (EV-reducing berries, debug Role points wrapping a role back to 0) announces nothing. Moves whose gate closes leave the list as before.
- Battle growth (already announced), Battle Lab set-up, the debug egg giver and save migration are unchanged.
- No change to gates, trees or the move list itself.

## Acceptance criteria
- [ ] Using a vitamin that opens a move's gate shows "X learned Y!" with the level-up fanfare, then returns to the party menu as before.
- [ ] A vitamin that opens a branch point opens the branch choice screen; the chosen move is announced.
- [ ] Debug Role points: each step that opens moves shows one message per move before the role list returns.
- [ ] Nothing is shown when no move or ability opens, or when affinity falls.
- [ ] Unit test: the growth walk from a "before" gate at the same level finds exactly the newly opened moves after an affinity rise, and none after a fall.

## Technical approach and risks
- New `Ascension_NextAffinityGrowth(mon, before, iter, out)` in `src/ascension_moves.c`: walks `Ascension_NextTalentGrowthFrom` at the Pokémon's level from the gate saved before the change, only when every role's affinity is the same or higher (no false "grew into" from a fall).
- Party menu: `TryAscensionEconomyItem` saves the gate first; after a rise it runs the existing Rare Candy growth task (`Task_AscTalentGrowthNext`) in a same-level mode with that gate, then finishes as the item use would have.
- Debug: `Ascension_DebugRoleStep` saves the gate; a new `Ascension_DebugRoleGrowth` callnative fills `gStringVar4` with the next growth (picking forks by play style) and the script shows it with the fanfare, looping.
- Risk: the party-menu task chain after a branch choice re-opens the party menu; the same-level flag must be cleared on every exit. Covered by manual playtest.

## Automated tests and regression
- `test/ascension/` unit test for `Ascension_NextAffinityGrowth` (rise finds moves, fall finds none, same gate finds none).
- `./scripts/build.sh`, `./scripts/test.sh` full suite (known failures unchanged).

## Manual playtest
`./scripts/play.sh`. Debug menu (R + Start) → Party → Role points… on a Pokémon below a gate (for example a Lv 33 Mightyena with Defense under 60): step Defense. Expected: "Mightyena learned Counter!" with the fanfare, then the role list. Then use a Zinc/Iron/etc. from the Bag on a Pokémon a few points under a gate: expected the same message and fanfare after the item text.

## Resource budgets and save compatibility
No save data change. A few hundred bytes of code and text.

## Rollback
Revert the PR; growth goes back to being silent outside battle.

## Evidence and acceptance
- `./scripts/build.sh`: built, SHA-1 6546177ec5e84a134091a7584819dfbe01a64224 (EWRAM 92.52%, IWRAM 86.57%, ROM 83.69%).
- `./scripts/test.sh test/ascension/progression.c`: 16/16 pass, including "Progression (F067): growth from an affinity rise at the same level, none from a fall".
- `./scripts/test.sh` (full): exit 0; 5783 passed, 19 known failing (unchanged), 9 expect-failing, 419 to-do, 6230 total.
- Not run in the emulator here (no interactive emulator in this environment): owner playtest item on the Mission Control checklist.
