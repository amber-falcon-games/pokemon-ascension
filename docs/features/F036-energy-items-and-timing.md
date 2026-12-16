# F036 — Energy items and battle timing polish
Status: BUILT (Leppa Berry; per-holder effect timing, D048)
Dependencies: F019 (energy), F018 (timeline beats), F025 (Wet, D042)
Owner decision IDs: D048
Branch / commit: `feature/F036-battle-timing` (from `main` f3f54c56ef)

## Objective and scope
1. **Leppa Berry in energy battles:**
   - Energy replaces PP and PP never runs down, so a held Leppa Berry never fired before.
   - Now, once its holder is Exhausted (25% energy or less), it restores 25% of max energy (an Ether's worth). Ripen doubles it.
   - It is checked where upstream checks Leppa: on switch-in and after the holder's move.
   - New message: "X regained energy!" (the item pop-up names the berry; a longer message overflowed the box). Classic battles are unchanged.
2. **Timed effects** (D048, built):
   - End-of-turn effects (weather, Taunt, Leech Seed, Reflect, sleep and so on) already count down per clock "beat" since F018. A beat is about one plain action at Speed 100, not every action.
   - A slow Pokémon can still see an effect end before it has acted much. That's the same problem the owner hit with Wet, which D042 fixed by counting the holder's own actions.
   - Proposal for the owner: count effects on a Pokémon (Taunt, Encore, sleep, Leech Seed, confusion) by that Pokémon's own actions; field effects (weather, screens) keep the beat.

## Acceptance criteria
- [x] An Exhausted holder's Leppa Berry restores energy with its message and is used up. A holder with energy to spare keeps it.
- [x] Classic battles are unchanged. The full suite is green.
- [x] Timing (D048):
  - Taunt, Torment, Encore, Disable, Heal Block, Embargo, Magnet Rise, Telekinesis, Yawn and Leech Seed tick only at the end of a round in which their holder acted (`BattleLab_EndTurnSkipsBattler`, called from the end-turn loop).
  - Test: a Speed 10 Wobbuffet taunted by a Speed 200 one stays taunted through the fast one's 9 actions. The test fails with the old clock rule, which was checked.

## Technical approach
- `ItemRestorePp` (`battle_hold_effects.c`), in energy (Dual) battles, calls `BattleLab_GainEnergyPercent` and `BattleScript_AscBerryEnergyHeal`. The script is upstream's PP-berry script with the energy message.
- Tests: the PP-item battle tests now set fatigue on `PLAYER_PARTY`, the runner's staged party. Before, the Max Elixir test set it on the live party, which the runner overwrites, so it started at full energy.

## Tests
- `make check TESTS="Energy items"`: 4/4 pass (two new, plus the corrected Max Elixir test).
- `TESTS="Effect timing (F036)"`: 1/1.
- The new Leppa message was shortened after the string-width test flagged it.

## Save compatibility and rollback
No save change. Revert the branch to roll back.

## F036b: Leppa Berry from the Bag (owner 2026-12-16, "update leppa berry")
Branch `claude/f036b-leppa-energy`.
- A Leppa Berry used from the Bag (outside battle, or from the Bag in battle) now restores 25% of max energy, like an Ether, up to the health cap. Before, it opened the old pick-a-move PP screen and did nothing useful.
- The held effect is unchanged: an Exhausted holder regains 25% (Ripen 50%).
- Descriptions now speak of energy, not PP: Leppa Berry ("Restores 25% of max energy. Held: used when tired."), Ether (25%), Max Ether (50%), Elixir (50%), Max Elixir (full). Their effects already used energy since F019; only the text was out of date.
- Code: `BattleLab_EnergyItemPercent` lists the Leppa Berry; the party menu and `BS_ItemRestorePP` already handle every item in that table.
- Tests: `test/ascension/energy.c` 4/4 (new Leppa test), `test/ascension/energy_battle.c` 8/8, `test/text.c` 39/39 (descriptions fit).
- Not checked headless: using the berry from the Bag in the game (it shares the Ether's path).
