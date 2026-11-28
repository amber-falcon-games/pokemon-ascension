# F019 — Energy replaces PP: costs, regeneration, recovery (the overhaul in the campaign)
Status: BUILT (campaign combat mode, energy persistence, energy items, summary cost); awaiting the combined owner playtest (D026)
Dependencies: F018 (timeline), F017 spike (Dual bars, D025)
Owner decision IDs: D016, D023, D024, D025, D026
Branch / commit: `feature/F019-energy` (stacked on `feature/F018-timeline`)

## Objective and scope
Take the Dual-bars energy model from the Battle Lab into the campaign (D025/D026), so a normal playthrough uses it.

1. **Combat mode outside the Lab.**
   - A config flag `ASCENSION_COMBAT` makes every campaign battle a Dual-bars battle on the timeline: energy, Exhausted, Boost, the HUD (F018), the turn-order strip and beats.
   - It is on in dev builds and off in release until the overhaul ships. Tests turn it on per test, like the move library.
   - Link, Battle Frontier, Safari and recorded battles stay classic.
   - In the Lab, the Rules screen still decides.
2. **Energy persists between battles.**
   - Each Pokémon keeps its energy as a share of its maximum (0–100%, 7 bits). No save layout change: it uses contest fields that the cut contests no longer use (the Smart and Tough ribbon tiers and the Artist ribbon), as F015 did for talent data.
   - A battle starts from the saved share, capped by health as in battle (D024). At the end of a battle, the share is saved back.
3. **Recovery outside battle (D023):**
   - **Walking:** the party regains 1% energy every 16 steps, up to its health cap. Fainted Pokémon don't recover by walking.
   - **Pokémon Center** (and every full heal: Nurse, bed, healing events): full energy.
   - **Items** (proposed values): PP items are useless once energy replaces PP, so they become energy items, for one Pokémon each, up to its health cap. Ether +25%, Max Ether +50%, Elixir +50%, Max Elixir +100%. No move to pick; "won't have any effect" when the Pokémon is at its cap or fainted. Leppa Berry: later.
   - **Revive and fainting:** a revived Pokémon wakes Exhausted, at 20% energy (D023: "wakes still Exhausted").
4. **PP is hidden in the campaign.** The move menu shows the energy cost instead (as in the Lab), and PP no longer limits moves. The summary screen's moves page shows "EN 12" (or "EN free") instead of PP.
5. **Default rules** (Lab defaults from F017 iteration 4): ×1 energy, 50% damage and 100% costs in trainer battles. Wild battles used 75% damage at first; F026 (D034) made it one dial for every battle (50%, `ASCENSION_DAMAGE_SCALE`). All tunable in one table.

## Explicit exclusions
- Final balance numbers: the owner's playtest (D026).
- AI use of Boost and timeline-aware planning: F021.
- Doubles HUD art (bars outside the boxes, as now).
- Migration of old saves' contest data: before the release that turns the flag on (as F015).

## Acceptance criteria
- [ ] With `ASCENSION_COMBAT` on, a campaign trainer battle and a wild battle both use Dual bars, the timeline and the HUD, and play to the end.
- [ ] Energy carries over between battles. It recovers by walking, fully at a Pokémon Center, and with PP items as energy items.
- [ ] Release builds and the full upstream suite (flag off) are unchanged.
- [ ] A save and load keeps every party member's energy.

## Technical approach and risks
- **Combat mode:** `BattleLab_StaminaMode()`/`DualMode()` gain a campaign case: `ASCENSION_COMBAT`, not a Lab battle, and not link, Frontier, Safari or recorded. The Lab's rule state is replaced by a campaign rules record.
  - Risk: hooks that assume a Lab battle, such as the Lab energy arrays and AI timing. Mitigation: audit every `sLabInBattleFlag` use.
- **Storage:** `MON_DATA_ASC_ENERGY` (7 bits across the three fields).
  - The battle start fill and end write-back happen where the Lab does them today.
  - Walking recovery hooks the step counter (as happiness/poison do).
  - The heal hooks are `HealPlayerParty` and the item effects.
- **Risk:** contest-ribbon counts in the summary and TV. Contests and TV are cut (D011), and the summary shows no ribbon count in this build. To be checked.

## Automated tests and regression
- Energy share round-trips through boxing and save.
- Battle start/end persistence (a battle test with the flag on).
- Walking recovery, Pokémon Center heal, Ether.
- The full suite with the flag off. Lab tests.

## Manual playtest
Combined overhaul playtest (D026):
1. Start a new game in a dev build, or use a checkpoint.
2. Fight wild Pokémon and trainers. Watch energy carry over, recover while walking, and refill at a Pokémon Center.

## Resource budgets and save compatibility
- No save layout change: 7 bits of reused contest fields, documented in SAVE_COMPATIBILITY.md.
- Small EWRAM and ROM.

## Rollback
Turn `ASCENSION_COMBAT` off, or revert the branch.

## Evidence and acceptance
- **Step 1** (280f12ee2e): campaign battles use Dual bars on the timeline.
  - Headless: Gym 1 checkpoint, then the debug menu's Trainers → Try Battle (Aroma Lady Rose). The battle shows the Dual-bars HUD on both sides and "The opposing Roselia's stamina was sapped by the blow!".
- **Step 2** (this commit): energy persists.
  - `MON_DATA_ASC_FATIGUE` stores it.
  - Saved every round and at battle end; fainted Pokémon are saved at 20%.
  - Walking: 1% per 16 steps, up to the health cap.
  - Full heals (`HealPokemon`) restore it.
  - The reused contest fields no longer count as ribbons. This fixes an F015 side effect too: talent data showed as ribbons.
- **Tests:** `test/ascension/energy.c` (2) and `test/ascension/energy_battle.c` (1, a real battle with the overhaul on).
  - Test battles carry the recorded flags, so campaign mode no longer excludes "recorded" battles. Recorded Battle is cut (D011), and link battles are excluded by the link flag.
  - The test teardown resets campaign state.
- **Fixes found along the way:**
  - **Energy bars after the party menu or bag.** Returning there rebuilds the battle screen and resets every sprite. The bars now rebuild with it; before, they could float in pieces after a switch.
  - **Lab battles.** They read their rules while setting up, before the Lab battle flag is set, so the active-rules check now picks campaign rules only during a campaign battle. A broken build showed every Lab Pokémon starting at 0 energy.
  - **AI time.** The combat mode is cached in one byte per battle. The mode checks run in the damage calculation, which the AI uses heavily. The doubles AI thinking-time test measured 31 frames (F018: 29) before the cache, and passes at or under its limit of 30 after it.
- **Step 3:** energy items and the summary screen.
  - Tests: `energy.c` adds the item rules (cap, fainted, non-energy items). `energy_battle.c` adds a Max Elixir in battle: "Wobbuffet's energy was restored!", saved as full.
  - Headless: the summary's moves page shows "EN 2 / EN 3 / EN free / EN 2" for the Gym 1 Mudkip.
- **Known limits:**
  - The summary still lists the first 4 moves of the up-to-8 talent list. Showing all 8 is a follow-up.
  - Leppa Berry is not an energy item yet.
  - Test battles on the timeline: two `TURN`s with unequal steps take three rounds, so tests use equal steps or one turn.
