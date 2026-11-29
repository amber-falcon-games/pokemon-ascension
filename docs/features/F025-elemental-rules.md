# F025 — Elemental rule engine and the Wet slice (dry/wet Onix)
Status: BUILT (energy battles, dev builds); awaiting owner playtest
Dependencies: F024
Owner decision IDs: D006, D033 (2026-11-28)
Branch / commit: `feature/F025-elements` (stacked on `feature/F024-switching`)

## Objective and scope
"Dry Ground-type Onix immune to Electric; water applies a temporary wet condition; wet changes electrical interaction; expiry/removal restores immunity… Avoid one bespoke engine path per move pairing" (BATTLE_SYSTEM.md).

1. **The rule table (D033-4).** `src/data/ascension_elements.h` lists elemental conditions as data. Each condition has:
   - how it is applied: a move type that hits, specific moves, or weather
   - what it changes: a damage multiplier for an attacking type, and an immunity it removes
   - how long it lasts, in beats
   - what clears it: a move type that hits, weather, or switching out
   The engine reads the table; adding a rule later means adding a row. Only **Wet** ships now.
2. **Wet (D033-1).** A Pokémon becomes Wet when:
   - a damaging Water move hits it
   - it is on the field while it rains (Wet for as long as the rain lasts)
   - Soak hits it, or it uses Aqua Ring or Water Sport (proposed list: every upstream move that is about water, not damage)
3. **Its effect (D033-2):**
   - A Wet Ground-type takes Electric moves at ×1 instead of being immune. Its other type still counts: Onix (Rock/Ground) takes ×1.
   - Any other Wet Pokémon takes Electric moves at ×1.5.
4. **Duration (D033-3).** 2 beats (2,000 clock units) from the last soaking. It is dried early by a Fire move hitting it, by sun starting, or by switching out.
5. **Readable:**
   - **An animated drip (D033-5):** two blue droplets keep falling past a Wet Pokémon, out of step. They follow the sprite and hide when it does.
   - "Onix is soaked!" when it gets Wet, and "Onix dried off." when it ends. Rain soaks quietly.
   - The battle log records it.
   - The battle Pokédex panel doesn't show Wet yet: proposed for after the playtest.
6. **AI parity:** the Wet multiplier lives in the damage calculation, so the AI's damage estimates see it too. It may then choose Electric against a Wet Ground-type.
7. **Where:** energy battles (Lab Stamina/Dual, and the campaign with `ASCENSION_COMBAT`), like the rest of reactive combat. Classic battles keep the standard type chart.

## Explicit exclusions
- Other elements (Scorched, Frozen, Muddy…): future rows in the table, each with owner sign-off.
- Terrain interactions.
- A blue tint. The owner preferred the drip.

## Acceptance criteria
- [ ] Onix is immune to Thunderbolt. After a Water hit (or in rain, or after Soak), Thunderbolt hits it at ×1.
- [ ] Other Wet Pokémon take Electric at ×1.5.
- [ ] Wet ends after 2 beats, or at once on a Fire hit, sun, or switching out (while it rains, it stays). Each change has a message.
- [ ] The AI's damage estimate reflects Wet. Classic and release battles are unchanged. The full suite is green.

## Technical approach and risks
- Per-battler condition state in `battle_lab.c`: a condition mask plus an expiry clock time. It is applied in the move-end or damage path when a Water move lands; at Soak, Aqua Ring and Water Sport; and each round while it rains.
- Multiplier: `BattleLab_ElementAdjust` runs once after the type chart in `CalcTypeEffectivenessMultiplier`, only while `gAscElementMask` is set. It covers both the real damage and the AI's estimate, and the "doesn't affect" result.
- Expiry: checked when each round is planned (the clock), at switch-out, on a Fire hit, and when sun starts.
- **Risks:**
  - Immunity is checked in several places (Ground vs Electric "doesn't affect" messages, move-failure checks). The hook must reach the effectiveness used for "It doesn't affect…".
  - Abilities such as Volt Absorb and Lightning Rod keep their own behaviour.

## Automated tests and regression
- C: the table lookup (×1 for a Wet Ground-type, ×1.5 for another Wet Pokémon, ×0 when dry), expiry after 2 beats, and drying.
- Battle tests in energy mode: Thunderbolt on a dry Onix doesn't affect it; after Water Gun it hits.
- Headless LAB-002 "Dry/wet Onix".

## Manual playtest
`./scripts/play.sh --scenario LAB-002`:
1. Thunderbolt Onix: nothing happens.
2. Use Soak (support page): Onix drips.
3. Thunderbolt again: it hits.
4. Flamethrower dries it.

## Resource budgets and save compatibility
About 12 bytes EWRAM and a small const table. No save change.

## Rollback
Revert the branch.

## Evidence and acceptance (2026-11-28)
- **Tests:** `test/ascension/elements.c` 2/2 pass. They cover the table rules: ×1 for a Wet Ground-type against Electric, immune when dry, ×1.5 for others, no change for other types.
- **Full suite:** `make -j check` exit 0, 5,500 passed, 19 known-failing (upstream). The release build passes.
- **AI time:** the first version pushed upstream's "AI thinking time doesn't explode (doubles, smart)" to 31 frames against a limit of 30. It sat at the limit already.
  - Fix: the Wet adjustment runs once, after the type chart, only while some battler has a condition (`gAscElementMask`).
  - The combat-mode check is now an inline read of an IWRAM byte (`gAscActiveCombat`), so the overhaul's damage, accuracy and speed hooks cost almost nothing in Classic battles and in the AI's estimates.
  - All six AI thinking-time tests pass.
- **Headless:**
  - LAB-002: Surf soaked Onix ("LAB element: Onix is Wet"). In the real scenario Surf (×4) knocks Onix out, so to show the Electric hit, use Soak (support page) and then Thunderbolt.
  - Throwaway with Steelix (Steel/Ground, Lv 60):
    - Dry: Thunderbolt did nothing (HP 178 → 178).
    - In rain: both Pokémon were Wet and Thunderbolt hit (178 → 153 → 126).
  - Screenshots show the droplets falling past both Pokémon.
- **Not yet seen headless:** drying by a Fire hit or sun, the 2-beat expiry message, and Wet ending on switch-out.
- **Review fixes:**
  - Soak soaks only when it lands.
  - Spread moves only soak or dry the targets they hit.
  - Rain Dance and Sunny Day count from the next action.
  - Wet expires at its 2-beat time, not one round later.

### Open for the owner (playtest)
- **Soak stacks:** upstream's Soak already turns the target into a pure Water type. A soaked Onix then takes Electric at ×2 from its new type, and ×1.5 again for Wet: ×3 in total. Is that too strong? Wet could skip the ×1.5 when the target is already weak.

## Playtest changes (D036, 2026-11-29)
- The drip no longer stays on screen after the Wet Pokémon faints or leaves.
