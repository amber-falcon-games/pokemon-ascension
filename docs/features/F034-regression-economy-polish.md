# F034 — Full campaign regression, economy and polish
Status: F034a, F034b (D050) and F034c merged; F034d (League, difficulties, D052 Protect) in review
Dependencies: F032, F033 (0.7.0 on main), F036
Owner decision IDs: D050 (economy items), D052 (Protect lasts until its user's next action)
Branch / commit: `feature/F034a-gym-regression` (from `main` 514c83f130)

## Objective and scope
Make the whole campaign safe to play end to end under the new combat, make every item worth buying, and fix what the playtests find. In increments:

1. **F034a: gym regression (engineering, no decision needed).** An automated way to play every gym battle headless:
   - R+START → **Gym leader (auto)** fights the next leader for your badge count (none: Roxanne … seven: Juan). The AI plays your side too, using the same energy sense as opponents (F032a).
   - The debug log records `CAMPAIGN start` and `CAMPAIGN end: Won/Lost … after N turn(s), K of the party standing`.
   - Run from each gym checkpoint, it plays the real leader team with the real energy battle code, so long battles, switching, comebacks and the HUD are all exercised.
2. **F034b: economy (needs D050).** Items made useless by the overhaul:
   - Vitamins (HP Up, Protein, Iron, Calcium, Zinc, Carbos) and the EV berries (Pomeg and the rest) change EVs, which Ascension replaces with role affinity (D039-5). Today they do nothing.
   - PP Up and PP Max raise PP, which energy battles don't use (F019). Today they do nothing.
   - Ethers and Elixirs already restore energy (F019), and the Leppa Berry does too (F036).
   - Prices, shop stock and prize money are checked against the new pacing once the gate tuning (F033c) settles.
3. **F034c: polish.** Fixes and tuning from the 0.7.0 playtests (a022, a024, a027), each as its own small PR.
4. **F034d: full regression.** The gym regression at every checkpoint, plus the Elite Four and Champion (a checkpoint before the League is added), on Normal, Easy and Hard.

## Explicit exclusions
- New story, maps or characters (F035).
- Talent tree data changes beyond playtest tuning.

## Owner questions (D050: answered 1a, 2a)
1. **Vitamins and EV berries:**
   - (a) each vitamin adds 10 role affinity (Protein and Calcium: Assault; HP Up, Iron and Zinc: Defence; Carbos: Tactics), within the usual caps; each EV berry takes 10 from its role, as a way to reshape a Pokémon (recommended);
   - (b) remove them from shops and item balls;
   - (c) leave them as they are (no effect).
2. **PP Up and PP Max:**
   - (a) raise the Pokémon's maximum energy: PP Up +5% (up to three times), PP Max +15% at once, stored in the now-unused PP bonus byte (recommended);
   - (b) remove them from shops and item balls;
   - (c) leave them as they are.

## Acceptance criteria
- [x] F034a: every gym checkpoint's auto battle runs to a result (won or lost) with no crash or assert.
- [x] F034b: per D050 (PR #51).
- [x] F034c: each playtest finding fixed or answered (PRs #54, #55; owner check a031).
- [ ] F034d: every checkpoint, the League, and all three difficulties.

## Technical approach and risks
- **F034a:**
  - `B_FLAG_AI_VS_AI_BATTLE` is set to the freed flag 0x28 (`FLAG_ASCENSION_AUTO_BATTLE`). Only the debug menu sets it, and the battle end clears it.
  - Upstream's AI-vs-AI mode swaps the player's side to the partner controller, which doesn't have our energy battle screens. In energy battles the player's own controller stays, and it answers with the AI's choices (`PlayerPartner_AutoChoose*`).
  - Upstream fix: the partner controller picked a replacement from the partner's party (empty in AI-vs-AI) instead of the battler's own.
  - The auto battle uses the Set battle style, so there's no "Will you switch?" prompt.
- **Risk:** the AI-vs-AI path is dev-only. A player never sets the flag, and the controller changes only act when it is set.

## Automated tests and regression
- `tools/ascension/shots/gym_regression.py`: writes a gbashot script per gym checkpoint, runs it and prints each result.
- The full suite.

## Manual playtest
None for F034a (a dev tool). Optional: R+START → Checkpoints → Gym 2, then R+START → Gym leader (auto), and watch both sides play.

## Resource budgets and save compatibility
- Flag 0x28 (was unused) is set only from the debug menu and cleared at the battle's end. Older saves read it as clear.
- No other save change.

## Rollback
Revert the branch. `B_FLAG_AI_VS_AI_BATTLE` returns to 0 and the controller hooks are never reached.

## Evidence: F034a (2026-11-30)
- **Found and fixed by the first run:**
  - **Sprite tiles ran out in long battles** (a fatal "Out of sprite slots" at Gym 6, after over 100 turns). The energy-regen "+N" popup's tiles were left allocated when a popup was cleared by anything other than its own timer: 47 copies of its tile tag were held at the crash. Now each new popup frees every range under its tag first, and finds the old popup by the tag it keeps rather than its callback. This affects players too, in long battles.
  - Upstream's AI-vs-AI replacement picked party slot 6 (an assert), and the partner controller crashed in energy battles. Both fixed as above.
- **Gym results** (AI vs AI at each checkpoint, one run each, Normal):

  | Gym | Result |
  | --- | --- |
  | 1 Roxanne | Lost, 37 turns |
  | 2 Brawly | Won, 45 turns, 2 standing; Meditite's comeback fired |
  | 3 Wattson | Won, 79 turns, 3 standing |
  | 4 Flannery | Won, 77 turns, 1 standing |
  | 5 Norman | Won, 116 turns, 4 standing; Vigoroth's comeback fired |
  | 6 Winona | Lost, 152 turns (after the sprite fix) |
  | 7 Tate & Liza | Lost, 42 turns |
  | 8 Juan | Won, 195 turns, 4 standing; Whiscash's comeback fired |

  - The AI isn't a human player, so wins and losses aren't a balance verdict. The point is that every battle completes.
  - **Battle length:** later gyms run long with two AIs (Gym 5: 116 turns, Gym 6: 152, Gym 8: 195). A human player usually finishes faster, but it's a pacing point for the playtest and F034c.

## Evidence: F034b economy items (2026-11-30, D050: 1a, 2a)
- **`Ascension_UseEconomyItem`** (`src/ascension_progression.c`), called first by the party menu's Medicine, ReduceEV and PP Up callbacks:
  - **Vitamins:** +10 to their role's affinity, within the caps. Protein and Calcium: Assault. HP Up, Iron and Zinc: Defense. Carbos: Tactics.
  - **Feathers:** +1 to the same roles.
  - **EV berries:** −10 from their role, never below 0.
  - The Pokémon's stats are recalculated, and a message names the role and its new value. At a cap, or at 0 for berries, the item "won't have any effect" and isn't used.
  - **PP Up:** +5% maximum energy, up to three uses. **PP Max:** straight to three (+15%). There's no move to pick. Stored in 2 spare bits beside move 4 (`MON_DATA_ASC_ENERGY_UPS`).
  - Maximum energy at battle start (`BattleLab_ScaleStartingEnergy`) is multiplied by (100 + 5 × uses)%.
- **Tests:** `TESTS="Economy"` 2/2.
  - Protein, Iron, Carbos, Pomeg, Qualot: each changes the right role by 10. Grepa at 0 has no effect. A Potion isn't handled.
  - PP Up, then PP Max, reach 3; a fourth has no effect; move 4 is untouched.
- **Classic mode:** unchanged, because the hook returns "not ours" unless the move library (vitamins) or energy combat (PP items) is on.

## Evidence: F034d League checkpoint and regression (2026-12-01)
- **R+START → Checkpoints → League (8 badges):**
  - The story up to Gym 8, then Juan beaten (Rain Badge, TM Water Pulse, HM Waterfall), Victory Road done, and Ever Grande visited.
  - The team: Swampert 55, Swellow 53, Machamp 53, Golem 52, Gardevoir 54 and Camerupt 53, seasoned as if played, with League-level items.
  - You arrive outside the Pokémon League. Walking up enters it (headless screenshots).
- **Gym/League (auto)** with eight badges fights the Elite Four, then the Champion: one per use, in order, each with the party healed.
- **`gym_regression.py --gyms 9`** runs the five League battles from the checkpoint.
- **Results** (one run, Normal, AI on both sides):

  | Opponent | Result |
  | --- | --- |
  | Sidney | Won, 108 turns, 4 standing |
  | Phoebe | Won, 106 turns, 1 standing |
  | Glacia | Won, 106 turns, 5 standing |
  | Drake | Won, 125 turns, 2 standing |
  | Wallace | Lost, 95 turns |

  - All five complete with no crash or assert.
  - As with the gyms, these are AI-vs-AI results, not a balance verdict.

## Evidence: F034d on Easy and Hard (2026-12-01)
- **R+START → Difficulty (cycle)** switches Normal → Hard → Easy, as OPTION does. **`gym_regression.py --difficulty easy|hard`** sets it after the checkpoint loads.
- **Press budget:** the runner's default is now 9,000 A presses per battle, because Easy League fights ran up to 255 turns. With 6,000, Drake's fight on both Easy and Hard ran out of presses before it ended. A rerun of the Easy League at 9,000 completed all five with no asserts logged.
- **Results** (one run each, AI on both sides):

  | Fight | Easy | Hard |
  | --- | --- | --- |
  | Gym 1 Roxanne | Lost, 54 turns | Lost, 193 |
  | Gym 2 Brawly | Won, 46 | Lost, 33 |
  | Gym 3 Wattson | Lost, 167 | Won, 84 |
  | Gym 4 Flannery | Won, 57 | Lost, 91 |
  | Gym 5 Norman | Won, 86 | Won, 144 |
  | Gym 6 Winona | Won, 114 | Won, 127 |
  | Gym 7 Tate & Liza | Lost, 83 | Lost, 27 |
  | Gym 8 Juan | Won, 211 | Won, 144 |
  | Sidney | Won, 255 | Won, 52 |
  | Phoebe | Won, 228 | Won, 138 |
  | Glacia | Won, 209 | Won, 175 |
  | Drake | Won, 128 | see below |
  | Wallace | Lost, 128 | see below |

  - Every fight completes. No crashes or asserts across Normal, Easy and Hard.
  - AI-vs-AI results vary from run to run, so these aren't a difficulty verdict. Hard does lose more of the early gyms (Brawly and Flannery).
- **Long battles:** AI-vs-AI fights often run past 100 turns, and on Easy up to 255. This points at how long energy battles last when both sides play it safe. It's flagged for the owner's playtest (F034c).

## Evidence: D052 Protect on the timeline (2026-12-01)
- **Found by the Hard League run:** Glalie used Protect 119 times in a row against Swampert. Upstream fails Protect when its user moves last in the turn (`IsLastMonToMove`), and on the timeline most rounds have one actor, so every one of those Protects failed. Because Protect is free, the AI kept choosing it.
- **D052 (owner, "Go with a"):** on the timeline, Protect-type moves and Endure no longer fail for moving last. They hold until their user's next action (`BattleLab_GuardHolds`; kept through `TurnValuesCleanUp` and the AI's protect-struct reset, cleared in `LabPlanRound` when the user acts again).
- **AI:** Protect is marked down (-20) only when its user would act again before any foe (`LabAiProtectIsPointless`).
- **Tests** (each fails without its change):
  - `test/ascension/energy_battle.c` "Protect (F034d): a Protect used alone in its round blocks the foe's next attack": the slow foe's Explosion is blocked.
  - `test/ascension/ai_energy.c` "AI energy (F034d): the AI marks Protect down when it acts again before any foe": 80 in the opening round, below 70 when it would act again first.
