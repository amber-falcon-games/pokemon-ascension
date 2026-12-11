# F046 — A TM move steps aside when an evolution fills the battle list
Status: BUILT, awaiting owner playtest
Dependencies: F014 (8-move battle list), F015 (talent trees, TM joins), F029 (mid-battle evolution), F045 (Gorochu)
Owner decision IDs: D095
Branch / commit: `claude/f046-tm-steps-aside`

## Objective and scope
A Pokémon carries at most 8 moves in battle (`MAX_BATTLE_MOVES`): one per talent branch, plus up to two TM moves that are not in its tree ("joins", D027). A TM move taught while the list had room takes a free place after the branches. An evolution can add branches and fill those places. Before this feature the TM move then silently covered the new branch (Gorochu's Fire Punch, PR #86 review), or a second TM move silently fell off the list.

Measured on the generated trees (2026-12-11): 117 evolutions gain branches up to 8, and 171 up to 7 or more, so the problem is game-wide, not only Gorochu (F045) and Solarush (F044).

Rule (owner choice, D095, "TM steps aside"):
1. On evolving, a TM move that was in a free place keeps it only while the evolved list still has a free place. The TM taught first keeps the place.
2. Otherwise it steps aside: its join is cleared. If the TM is one that is used up (`I_REUSABLE_TMS` FALSE: all TMs; HMs are kept), that TM goes back to the Bag. The evolution says so: "GOROCHU set RAIN DANCE aside to make room." / "Its TM went back to the Bag." This happens in the evolution scene, the trade evolution scene, and the mid-battle evolution (F029).
3. A TM move the player put over a branch (full list, D027 picker) keeps covering that branch.
4. The player can teach the TM again. The list is full, so the existing picker asks which move it replaces.
5. Gorochu returns to its first design of 8 branches: Raichu's 7 (Normal Status kept: Tail Whip, Play Nice, Growl, Double Team) plus an 8th, Fire Punch (reverts the F045 workaround in commit 6d7f125f24).

## Explicit exclusions
- No player choice at evolution time (the "pick at evolution" option was not chosen).
- No change to the 8-move limit, the save layout or the tree generator.
- Solarush (F044) is not changed: the rule fixes its 7 → 8 collision without trimming.
- The wider talent-tree redesign the owner raised on 2026-12-11 (move-to-move branching, more than one status move) is separate (D095-3), not part of this feature.

## Acceptance criteria
- [x] A Raichu with a TM move in its spare place evolves into Gorochu with Fire Punch in its list; the TM move is gone and its TM is back in the Bag.
- [x] An HM move steps aside the same way with no second HM.
- [x] A TM move over a branch (player's pick) still covers it after evolving.
- [x] With room left (Pikachu → Raichu, 7 → 7) the TM move stays and nothing is said.
- [x] With room for one of two TM moves (Rufflet 6 → Braviary 7), the earlier one stays.
- [x] Shedinja's copy (Nincada) neither hands back a TM nor queues a message.
- [x] For every species whose pre-evolution has a tree, no branch move is hidden after evolving with two TM moves in free places.
- [ ] Owner playtest: the messages read well in the evolution scene and mid-battle.

## Technical approach and risks
- `Ascension_OnEvolveEx(mon, old, giveBack)` (`src/ascension_moves.c`) calls `SetAsideJoins` after carrying jumps and choices over. A join is "in a free place" when its stored slot is at least the old branch count (joins taught with room store slot 7). Free places after evolving: `8 − new branch count`. `Ascension_OnEvolve` is the `giveBack` TRUE form; the Shedinja copy uses FALSE.
- Messages: `Ascension_NextSetAsideText` hands out one message per move set aside. The evolution and trade scenes print them in their "try to learn a move" state (no new states). Mid-battle: `BS_AscEvolveSetAside` loops in `BattleScript_AscEvolveInBattle` with the new `STRINGID_ASCSETASIDE` (text built at run time in `gStringVar4`).
- The TM handed back is the TM the join was last taught (its chain position). A join that grew along its global chain gives back the TM it started from, not the grown move.
- Risk: a move taught by a tutor (no item) steps aside with no item back (message without the TM line).
- If the Bag already holds 999 of that TM, it goes to the PC instead ("Its TM was sent to the PC."; PR #87 review). The TM pocket itself cannot be full of other TMs: 58 TM/HM items, 64 slots.
- Spark Kindler's hatch move (F044, D090-5) never steps aside: it is the ability's own move, not a TM. If the evolved tree has the move (Ember on Solarush), the join is cleared silently; otherwise it keeps a free place or, with none (Ponyta → Rapidash, 6 → 8), covers the last branch as before (found by the full suite: `solarush.c` failed without this).

## Automated tests and regression
- `test/ascension/tm_step_aside.c` (8 tests), `test/ascension/gorochu.c` (updated: Surf steps aside).
- Full suite, talent-tree check, Lab check, docs check (see Evidence).
- Mid-battle evolution (F029) has no automated test: the battle test runner gives no experience in trainer battles, and a wild battle ends at the knockout (see `test/ascension/battle_evolution.c`). It shares `Ascension_OnEvolve` and the message text with the scenes; its script step is checked by the build only.
- No Battle Lab scenario: Lab scenarios cannot hold TM joins (the scenario record has no field for them, F015). The reproducible route is the campaign one below; LAB-025's expected lists are updated for Gorochu's 8 branches.

## Manual playtest
`./scripts/play.sh` with the dev ROM. New game or throwaway save → R+START → Checkpoints… → Poké Balls, then R+START → Give X… → Gorochu kit (Raichu Lv 30 and 60, Fire Stones, TM Rain Dance).
1. Teach Raichu the TM from the Bag. It says it started a new talent path; its list shows the TM move in the 8th place.
2. Use a Fire Stone on Raichu. After "Congratulations!" it says "RAICHU set RAIN DANCE aside to make room." then "Its TM went back to the Bag."
3. Check the Bag: the TM is back. Check the summary or TALENTS: Fire Punch is listed, the TM move is not.
4. Teach the TM again: "moves are full", pick the move it replaces.
Mid-battle (F029): Raichu only evolves by stone, so use a level evolution that gains a branch, e.g. a Rufflet at Lv 53 (evolves at 54) taught two TMs. Win a battle with it: it evolves on the spot, then says it set the second TM move aside and that its TM went back to the Bag.

## Resource budgets and save compatibility
No save layout change: joins already live in the repurposed contest bytes (F015). Old saves load unchanged. Only saves made on an F045 build (main since PR #86, unreleased) are affected: a Gorochu saved there has its slot 2 back as Normal Status, and Fire Punch moves to slot 8. If that Gorochu had a TM move in its spare 8th place, the TM move covers Fire Punch until it is taught again over another move (no migration, since 0.11.0 is unreleased). ROM +~0.4 KB, EWRAM +5 B.

## Rollback
Revert the branch's commits. Saved data needs no migration either way.

## Evidence and acceptance
Commit: see the PR. Run 2026-12-11 (UTC) on this branch:
- `./scripts/test.sh "TM step aside"`: 7 passed; 8 passed after the PC fallback was added (PR #87 review). The first run failed two tests, both test mistakes: the Rufflet test checked Toxic at Lv 40, where its joined chain had already grown past Toxic (moved to Lv 30); the game-wide test counted a TM move in the Pokémon's own tree (Naganadel: Toxic is in its tree, so the branch jumped) as hidden (those species are now skipped).
- First full `./scripts/test.sh`: 3 failed. `solarush.c:174` (the hatch move stepped aside; fixed above) and two Badge boost tests, which passed alone (5/5) and failed only because the new tests left `gAscensionMoveListTestOverride` on (now reset at the end of each).
- Full `./scripts/test.sh` after the fixes: 5,669 passed, 0 failed, 19 known-failing, 9 expect-failing, 419 to-do (6,116 total).
- `./scripts/build.sh`: ok, SHA-1 d57a251eca58560a59eb14e1ade4caa59df9f263, ROM 81.43%, EWRAM 83.08%, IWRAM 86.56%, no warnings. `./scripts/build.sh --release`: ok, c760111af50588c8f5102241dee6394517394c7c, ROM 81.69%.
- `python3 tools/ascension/talent_trees.py check`: ok (1337 species). `python3 -m unittest test/ascension/test_talent_trees.py`: OK. `python3 tools/ascension/lab_scenario.py check lab/scenarios/*.json`: ok (20). `.github/docs_validate/inclusive_summary.py`: ok.
- Headless campaign (gbashot, dev ROM d57a2…, screenshots not committed): checkpoint Poké Balls → Give X… → Gorochu kit; Bag → TMs → Rain Dance → Raichu Lv 30: "Raichu started a new talent path with Rain Dance!", TM pocket empty. Fire Stone on that Raichu: "Congratulations! Your Raichu evolved into Gorochu!", then "Gorochu set Rain Dance aside to make room." and "Its TM went back to the Bag."; the TM pocket shows Rain Dance ×1 again. A Lv 60 Raichu with no TM evolved with no extra message.
- Not checked: the mid-battle and trade evolution messages on screen; Gorochu's list in the summary after evolving (covered by tests).
