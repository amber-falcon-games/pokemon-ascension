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

## F056b: closed for maintenance, door locked (D106, D107)
Owner, 2026-12-16: keep the Hall closed, say it is closed for maintenance, add some visual signs of it, and keep the building for a later use (D106). Then: the player must not be able to enter at all, the front door is locked, and the Safari Zone no longer needs a {POKEBLOCK} CASE (D107). Lilycove has the only Contest Hall a player can reach (the R/S halls in Fallarbor, Verdanturf and Slateport are Battle Tents in Emerald; the `UnusedContestHall*` maps have no warps in).

- **Locked door.** Stepping onto the tile in front of the door, (23,25), runs a trigger (`VAR_TEMP_1` = 0, the pattern FRLG uses for Cinnabar Gym): the player faces the door, "The door is locked. A notice on the door reads: “CLOSED FOR MAINTENANCE.”", and steps back down. The warp event is kept, so a later use only has to delete the trigger.
- **Doorman** (Gentleman, outside at (25,25)): "Closed for maintenance. That's what they told me to say. What's being maintained? When will it reopen? No idea. Honestly, I don't even know what I'm supposed to be doing here…"
- **Crates** (Moving Box objects) either side of the door, (22,25) and (24,25): "A sealed crate. A notice on it reads: “CONTEST HALL / CLOSED FOR MAINTENANCE”".
- **Outside sign:** adds "A notice is taped underneath: “CLOSED FOR MAINTENANCE.”"
- **Lilycove man:** "There's a POKéMON CONTEST HALL right in this here town. But it's been closed for maintenance for a while now. Nobody seems to know what they're fixing in there…"
- **Safari Zone:** the entrance no longer checks for the {POKEBLOCK} CASE. Since F056 the receptionist that gave it is out of reach, so without this a new save could not enter the Safari Zone. The Pokéblock feeders and the in-battle POKéBLOCK command are unchanged (they find an empty case); whether to replace them is open.
- **Lobby (now unreachable):** the D106 lobby changes stay for a later reuse: both receptionists say "closed for maintenance" (and would still give the case), crates sit in front of both hall doors, and four lobby NPCs mention the closure.
- Graphics: Emerald has no worker or free-standing sign sprite (`OBJ_EVENT_GFX_WORKER_M` and `OBJ_EVENT_GFX_SIGN` exist only in FRLG builds and draw nothing here), so the doorman is a Gentleman and the notices are on crates.

## Acceptance criteria
- [x] Talking to either Contest Hall receptionist gives the closed message, and no contest starts.
- [x] A contest win or the Artist ribbon cannot change talent or energy data (test).
- [x] The migration clears contest data in the Day Care (test).
- [ ] Owner playtest of the message.
- [x] F056b: the front door is locked; the player is turned back with the locked message (headless).
- [x] F056b: doorman, crates and their text outside (headless).
- [x] F056b: the Safari Zone takes a player with no {POKEBLOCK} CASE (headless).
- [ ] F056b: owner playtest of the wording and look.

## Technical approach and risks
- `data/maps/LilycoveCity_ContestLobby/scripts.inc`: both receptionist scripts `goto` the closed message first.
- `src/contest_util.c`: early returns in the two ribbon specials.
- `src/ascension_progression.c`: `Ascension_MigrateSaveIfNeeded` also covers `daycare.mons` and, while `FLAG_ASCENSION_F055_CORES` is unset, `ascRetiredBox`.
- Risk: none for current saves (the migration flag is already set; the new loops only run for saves from before 0.6.0).

## Automated tests and regression
- `./scripts/test.sh test/ascension/contests_closed.c`: 2/2.
- `./scripts/test.sh test/ascension/progression.c`: 15/15.

## Manual playtest
F056b: on any save that reaches Lilycove, look at the Contest Hall from outside, read the crates and the sign to the right, talk to the man beside the door and walk into the door (locked, you step back). Talk to the man south-west of the Hall. On a save without a {POKEBLOCK} CASE, pay for a Safari Game at the Route 121 Safari Zone entrance: it lets you in.

Any save that reaches Lilycove: enter Lilycove City's Contest Hall and talk to the receptionists at the counter. Expect the closed message and nothing else.

## Resource budgets and save compatibility
No layout change. Only pre-0.6.0 saves are touched (once, on load).

## Rollback
Revert the PR.

## Evidence and acceptance
- F056b: `./scripts/build.sh` ok; `./scripts/test.sh test/ascension/contests_closed.c` 2/2; `./scripts/test.sh test/text.c` 39/39. Headless on scratch ROMs whose checkpoint warps (not committed): (a) below the Hall: crates either side of the door and their text; walking up gives "The door is locked." then the notice, and the player steps back; the doorman's text. (b) Safari Zone entrance with no {POKEBLOCK} CASE: "Would you like to play a SAFARI Game?" YES → ¥500 taken, 30 SAFARI BALLS, "We'll let you know when your game is over." Earlier D106 run (lobby, now unreachable): the receptionist's maintenance message and Pokéblock Case gift. Not checked headless: the outside sign, the Lilycove man, the Safari POKéBLOCK command with no case.
- Build ok. Tests above.
- Headless: a scratch ROM whose checkpoint warps in front of the receptionist (not committed) shows "Welcome to the POKéMON CONTEST HALL." then "I'm sorry, but there are no contests at the moment."
