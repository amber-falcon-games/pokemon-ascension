# F025 — Elemental rule engine and the Wet slice (dry/wet Onix)
Status: SPEC (owner answers D033); ready to build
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
5. **Readable:** "Onix is soaked!" when it gets Wet, and "Onix dried off." when it ends. The battle Pokédex panel (F016) shows "Wet" (proposed). The battle log records it.
6. **AI parity:** the Wet multiplier lives in the damage calculation, so the AI's damage estimates see it too. It may then choose Electric against a Wet Ground-type.
7. **Where:** energy battles (Lab Stamina/Dual, and the campaign with `ASCENSION_COMBAT`), like the rest of reactive combat. Classic battles keep the standard type chart.

## Explicit exclusions
- Other elements (Scorched, Frozen, Muddy…): future rows in the table, each with owner sign-off.
- Terrain interactions.
- Visual effects on the Pokémon sprite: a message and panel only (proposed). A sprite tint like the Exhausted one could come later.

## Acceptance criteria
- [ ] Onix is immune to Thunderbolt. After a Water hit (or in rain, or after Soak), Thunderbolt hits it at ×1.
- [ ] Other Wet Pokémon take Electric at ×1.5.
- [ ] Wet ends after 2 beats, or at once on a Fire hit, sun, or switching out (while it rains, it stays). Each change has a message.
- [ ] The AI's damage estimate reflects Wet. Classic and release battles are unchanged. The full suite is green.

## Technical approach and risks
- Per-battler condition state in `battle_lab.c`: a condition mask plus an expiry clock time. It is applied in the move-end or damage path when a Water move lands; at Soak, Aqua Ring and Water Sport; and each round while it rains.
- Multiplier: in the type-effectiveness modifier (the battle_util damage calculation), through one `BattleLab_ElementTypeModifier(atkType, battlerDef, mod)` hook that reads the table. That one hook covers both the real damage and the AI's estimate.
- Expiry: checked when each round is planned (the clock), at switch-out, on a Fire hit, and when sun starts.
- **Risks:**
  - Immunity is checked in several places (Ground vs Electric "doesn't affect" messages, move-failure checks). The hook must reach the effectiveness used for "It doesn't affect…".
  - Abilities such as Volt Absorb and Lightning Rod keep their own behaviour.

## Automated tests and regression
- C: the table lookup (×1 for a Wet Ground-type, ×1.5 for another Wet Pokémon, ×0 when dry), expiry after 2 beats, and drying.
- Battle tests in energy mode: Thunderbolt on a dry Onix doesn't affect it; after Water Gun it hits.
- Headless LAB-002 "Dry/wet Onix".

## Manual playtest
`./scripts/play.sh --scenario LAB-002` (to be built): Thunderbolt Onix (nothing), then Surf and Thunderbolt (it hits).

## Resource budgets and save compatibility
About 12 bytes EWRAM and a small const table. No save change.

## Rollback
Revert the branch.

## Evidence and acceptance
Pending.
