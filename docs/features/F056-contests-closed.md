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

## F056b: closed for maintenance (D106)
Owner, 2026-12-16: keep the Hall closed, say it is closed for maintenance, add some visual signs of it, and keep the building for a later use. Lilycove has the only Contest Hall a player can reach (the R/S halls in Fallarbor, Verdanturf and Slateport are Battle Tents in Emerald; the `UnusedContestHall*` maps have no warps in).

- **Receptionists** (both): "Welcome to the POKéMON CONTEST HALL. I'm sorry, but the HALL is closed for maintenance right now. We apologize for the inconvenience."
- **Pokéblock Case fix.** F056 stopped the receptionist from giving the {POKEBLOCK} CASE, and the Safari Zone entrance refuses players without one, so a new save could not enter the Safari Zone. The receptionist now gives the case after the closed message if the player has none (`FLAG_RECEIVED_POKEBLOCK_CASE`, unchanged).
- **Doorman** (new Gentleman NPC beside the entrance, (16,10)): "Closed for maintenance. That's what they told me to say. What's being maintained? When will it reopen? No idea. Honestly, I don't even know what I'm supposed to be doing here…"
- **Crates** (Moving Box objects): in front of both hall doors in the lobby ((9,2), (21,2)) and either side of the outside door in Lilycove ((22,25), (24,25)). Reading one: "A sealed crate…" with the maintenance notice.
- **Outside sign:** the Contest Hall sign now adds "A notice is taped underneath: “CLOSED FOR MAINTENANCE.”"
- **Chatter:** the four lobby NPCs who talked about entering contests (Black Belt, Artist, Fat Man, Fisherman) and the Lilycove man who talked about the Hall now mention the closure.
- Graphics: Emerald has no worker or free-standing sign sprite (`OBJ_EVENT_GFX_WORKER_M` and `OBJ_EVENT_GFX_SIGN` exist only in FRLG builds and draw nothing here), so the doorman is a Gentleman and the notices are on crates.

## Acceptance criteria
- [x] Talking to either Contest Hall receptionist gives the closed message, and no contest starts.
- [x] A contest win or the Artist ribbon cannot change talent or energy data (test).
- [x] The migration clears contest data in the Day Care (test).
- [ ] Owner playtest of the message.
- [x] F056b: both receptionists say "closed for maintenance"; a player with no {POKEBLOCK} CASE receives one (headless).
- [x] F056b: the doorman, lobby crates, outside crates and outside sign notice are in place (headless).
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
F056b: on any save that reaches Lilycove, look at the Contest Hall from outside (crates by the door), read the sign to its right, go in, talk to the man beside the entrance, the receptionists, the lobby crates and the lobby NPCs. On a save without a {POKEBLOCK} CASE, the receptionist gives one; then the Safari Zone lets you in.

Any save that reaches Lilycove: enter Lilycove City's Contest Hall and talk to the receptionists at the counter. Expect the closed message and nothing else.

## Resource budgets and save compatibility
No layout change. Only pre-0.6.0 saves are touched (once, on load).

## Rollback
Revert the PR.

## Evidence and acceptance
- F056b: `./scripts/build.sh` ok; `./scripts/test.sh test/ascension/contests_closed.c` 2/2; `./scripts/test.sh test/text.c` 39/39. Headless on a scratch ROM whose checkpoint warps to Lilycove below the Hall (not committed): crates either side of the door, crate text, the lobby crates at both hall doors, the doorman beside the entrance and his text, the receptionist's maintenance message, then "Oh? It appears that you don't have a {POKEBLOCK} CASE yet… Please take one anyway. The SAFARI ZONE won't let you in without it!" and "BRENDAN put away the {POKEBLOCK} Case in the KEY ITEMS POCKET." Talking again gives only the maintenance message. Not checked headless: the lobby crates' text, the new NPC chatter and the Lilycove man.
- Build ok. Tests above.
- Headless: a scratch ROM whose checkpoint warps in front of the receptionist (not committed) shows "Welcome to the POKéMON CONTEST HALL." then "I'm sorry, but there are no contests at the moment."
