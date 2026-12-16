# F056 — Contests closed and the contest-field save guard
Status: BUILT, awaiting owner playtest
Dependencies: F015, F019, F027 (they reuse the contest fields), F053, F055
Owner decision IDs: D011 (contests cut); owner request 2026-12-16 ("make the data changes")
Branch / commit: `claude/f056-contests-closed` (from main c520ebeb)

## Objective and scope
Contests were cut in D011, and their per-Pokémon fields now hold Ascension data:
- talent joins in Smart, Tough, Sheen and the Cool/Beauty/Cute ribbon tiers (F015);
- energy (fatigue) in the Smart and Tough ribbon tiers and the Artist ribbon (F019).

Pokéblocks already change nothing (F015), and trades skip the fields. But the Lilycove Contest Hall still took entries, and a win wrote a ribbon over that data. This feature:
1. **Closes the Contest Hall.** Both receptionists (normal and link) say: "Welcome to the POKéMON CONTEST HALL. I'm sorry, but there are no contests at the moment. Please come again another time!" Wording provisional.
2. **Guards the data.** `GiveMonContestRibbon` and `GiveMonArtistRibbon` do nothing while the fields are reused (`ASCENSION_CONTEST_FIELDS_REUSED`).
3. **Completes the old-save migration.** The F027 one-time migration (`FLAG_ASCENSION_SAVE_MIGRATED`) cleared the contest fields of party and PC Pokémon. It now also clears the Day Care's two Pokémon and any still waiting in the retired 10th box (before F055 takes those bytes).

The "old-save contest-field migration before release" follow-up in PROJECT_STATUS is closed by this: the migration itself was built in F027, and F056 fills the two gaps above.

## Explicit exclusions
- Lilycove's Contest Hall building, the Pokéblock Case, Berry Blenders and Pokéblock feeders stay as they are (harmless: nothing they do reaches the reused fields). What replaces the Contest Hall is an open question for the owner.
- Freeing the contest save blocks (winners, Pokéblocks, link results) is not needed yet (F005c).

## Acceptance criteria
- [x] Talking to either Contest Hall receptionist gives the closed message, and no contest starts.
- [x] A contest win or the Artist ribbon cannot change talent or energy data (test).
- [x] The migration clears contest data in the Day Care (test).
- [ ] Owner playtest of the message.

## Technical approach and risks
- `data/maps/LilycoveCity_ContestLobby/scripts.inc`: both receptionist scripts `goto` the closed message first.
- `src/contest_util.c`: early returns in the two ribbon specials.
- `src/ascension_progression.c`: `Ascension_MigrateSaveIfNeeded` also covers `daycare.mons` and, while `FLAG_ASCENSION_F055_CORES` is unset, `ascRetiredBox`.
- Risk: none for current saves (the migration flag is already set; the new loops only run for saves from before 0.6.0).

## Automated tests and regression
- `./scripts/test.sh test/ascension/contests_closed.c`: 2/2.
- `./scripts/test.sh test/ascension/progression.c`: 15/15.

## Manual playtest
Any save that reaches Lilycove: enter Lilycove City's Contest Hall and talk to the receptionists at the counter. Expect the closed message and nothing else.

## Resource budgets and save compatibility
No layout change. Only pre-0.6.0 saves are touched (once, on load).

## Rollback
Revert the PR.

## Evidence and acceptance
- Build ok. Tests above.
- Headless: a scratch ROM whose checkpoint warps in front of the receptionist (not committed) shows "Welcome to the POKéMON CONTEST HALL." then "I'm sorry, but there are no contests at the moment."
