# F036 — Energy items and battle timing polish
Status: BUILT (Leppa Berry); the timing change awaits an owner decision
Dependencies: F019 (energy), F018 (timeline beats), F025 (Wet, D042)
Owner decision IDs: none yet (timing proposal pending)
Branch / commit: `feature/F036-battle-timing` (from `main` f3f54c56ef)

## Objective and scope
1. **Leppa Berry in energy battles:**
   - Energy replaces PP and PP never runs down, so a held Leppa Berry never fired before.
   - Now, once its holder is Exhausted (25% energy or less), it restores 25% of max energy (an Ether's worth). Ripen doubles it.
   - It is checked where upstream checks Leppa: on switch-in and after the holder's move.
   - New message: "X regained energy using its Leppa Berry!" Classic battles are unchanged.
2. **Timed effects** (finding, no change yet):
   - End-of-turn effects (weather, Taunt, Leech Seed, Reflect, sleep and so on) already count down per clock "beat" since F018. A beat is about one plain action at Speed 100, not every action.
   - A slow Pokémon can still see an effect end before it has acted much. That's the same problem the owner hit with Wet, which D042 fixed by counting the holder's own actions.
   - Proposal for the owner: count effects on a Pokémon (Taunt, Encore, sleep, Leech Seed, confusion) by that Pokémon's own actions; field effects (weather, screens) keep the beat.

## Acceptance criteria
- [x] An Exhausted holder's Leppa Berry restores energy with its message and is used up. A holder with energy to spare keeps it.
- [x] Classic battles are unchanged. The full suite is green.
- [ ] Timing: per the owner's decision.

## Technical approach
- `ItemRestorePp` (`battle_hold_effects.c`), in energy (Dual) battles, calls `BattleLab_GainEnergyPercent` and `BattleScript_AscBerryEnergyHeal`. The script is upstream's PP-berry script with the energy message.
- Tests: the PP-item battle tests now set fatigue on `PLAYER_PARTY`, the runner's staged party. Before, the Max Elixir test set it on the live party, which the runner overwrites, so it started at full energy.

## Tests
`make check TESTS="Energy items"`: 4/4 pass (two new, plus the corrected Max Elixir test).

## Save compatibility and rollback
No save change. Revert the branch to roll back.
