# F024 — Tactical switching: switch in ready, retreat cost, free pivots
Status: BUILT (energy battles, dev builds); awaiting owner playtest
Dependencies: F023 (and F022's guard)
Owner decision IDs: D006, D032 (2026-11-28), D030, D025
Branch / commit: `feature/F024-switching` (stacked on `feature/F023-traps`)

## Objective and scope
"Switching may be a reactive intercept, pivot opportunity or free in specific situations, not universally free. Provide visible counterplay and prevent endless switches" (BATTLE_SYSTEM.md). The owner's direction (D032): switching in to take a hit already exists. F024 lets the newcomer arrive ready to answer it.

1. **Switch in ready (D032-1).** In battle, Pokémon → choose who comes in. The party menu's actions are **SHIFT / GUARD IN / COUNTER IN / SUMMARY / CANCEL**.
   - **GUARD IN** or **COUNTER IN** then shows the incoming Pokémon's attacking moves: "Come in guarding with which move?". Pick one; B goes back.
   - **Guard:** it enters with a guard set with that move. The F022 rules apply to the first matching hit before its next turn: the cut by power and type, the counter offer on a full block, and energy only when it fires.
   - **Counter:** it enters "ready to counter". After the first opposing damaging hit before its next turn, the chosen move fires automatically as its next action, first on the timeline (D032-2). Energy is paid when it fires. No prompt.
   - **No announcement on switch-in** (D032-6). When it pays off: "Gyarados defended against the attack!" for a guard. A counter says "Gyarados counters with Waterfall!".
2. **Abilities (D032-3).** Switch-in abilities trigger as usual, before any hit. This is upstream behaviour (Intimidate, weather setters, etc.); no change.
3. **Retreat cost (D032-4).** A chosen switch costs the **outgoing** Pokémon 10% of its max energy, on top of the half-step time cost that already exists.
   - A Pokémon without the energy can't retreat: "X is too tired to retreat!" Fainted Pokémon don't pay.
4. **Free pivots (D032-5).** After U-turn, Volt Switch, Flip Turn (and Parting Shot, Teleport, Baton Pass, Shed Tail, Chilly Reception: every upstream switch-after effect), the incoming Pokémon joins at once with no delay and no retreat cost.
5. **The AI** uses the same rules. When it switches by choice, it pays the retreat cost and always comes in guarding with its strongest attack (it only pays if the guard fires). This is simplified from the threat check first proposed; tune at the playtest.
6. **Joining the timeline:** only a chosen switch costs the half step. A replacement for a fainted Pokémon, a pivot or a forced switch (Roar, Eject Button) joins at once.

## Explicit exclusions
- An automatic bench intercept stance (D032-1: not wanted beyond switching).
- Re-entry cooldowns (owner chose energy only for anti-spam).
- Elemental rules: F025.

## Acceptance criteria
- [ ] The Switch / Guard / Counter prompt after choosing a Pokémon to send in. Guard and Counter pick from its damaging moves.
- [ ] A guarded switch-in uses the F022 guard on the first matching hit. A counter-ready switch-in fires its move automatically after the first hit, as its next action.
- [ ] A chosen switch costs the outgoing Pokémon 10% energy; it's refused without enough. Pivots are free and immediate.
- [ ] Switch-in abilities still apply before the hit. The AI follows the same rules.
- [ ] Classic and release battles are unchanged. The full suite is green.

## Technical approach and risks
- The prompt and move picker live in the battle party-menu return path: the party menu returns the chosen slot, then a small battle window asks before the action is confirmed.
- The choice is stored per side for the incoming slot and applied when the switch-in completes:
  - a guard reuses `sLabGuard`
  - counter-ready reuses the F023 attack-trap path, as a personal one-shot
- Retreat cost: in the switch action (`HandleAction_Switch`) for chosen switches; pivots are spotted by the move effect that started the switch.
- **Risks:**
  - The party menu's controller flow (player-side UI). Fallback: Guard/Counter as R-cycle states on the Pokémon menu entry.
  - The AI's switch logic is upstream's; only the readiness choice and the cost are added.

## Automated tests and regression
- C: retreat cost (10%, refusal, fainted), pivot detection, and counter-ready firing on the first hit only.
- Battle tests in energy mode.
- Headless LAB-004 "Reactive switch".

## Manual playtest
`./scripts/play.sh --scenario LAB-004` (to be built).

## Resource budgets and save compatibility
About 12 bytes EWRAM. No save change.

## Rollback
Revert the branch.

## Evidence and acceptance (2026-11-28)
- **Tests:** `test/ascension/switching.c` 1/1 pass (retreat cost). Full suite `make -j check`: exit 0, 5,498 passed, 19 known-failing (upstream). Release build passes.
- **Headless LAB-004, screenshots and battle log:**
  - Pokémon → Gyarados shows SHIFT / GUARD IN / COUNTER IN / SUMMARY / CANCEL. COUNTER IN lists Waterfall, Crunch and Ice Fang; Dragon Dance (status) is left out.
  - Snorlax paid 23 to retreat (10% of 235).
  - Gyarados's Intimidate lowered Machamp's Attack as it came in.
  - Against a Machamp that only used Bulk Up, counter-ready waited, correctly.
- **Throwaway copy (Machamp attacks only):**
  - COUNTER IN: Cross Chop hit, then "Gyarados will counter with Waterfall", which fired as its next action.
  - GUARD IN: Cross Chop was cut by 60% ("Gyarados defended against the attack!"), paying 22 energy only then.
- **Not yet seen headless:** a free pivot (Scizor's U-turn), the "too tired to retreat" refusal, and the AI's guarded switch-in.

## Playtest changes (D036, 2026-11-29)
- GUARD IN / COUNTER IN offer only guard- or counter-list moves, and B at the move prompt goes back to the party.
- A chosen switch-in now waits for the opponents' next action (it used to act first).
- The retreat cost is 15% (`ASCENSION_RETREAT_COST_PERCENT`), at least 1, and announced: "… spent energy to retreat."
- The AI switches only when it can pay the retreat cost.
