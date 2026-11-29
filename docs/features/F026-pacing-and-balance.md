# F026 — Battle pacing and anti-sweep balance
Status: BUILT; awaiting the owner's 0.5.0 playtest
Dependencies: F025
Owner decision IDs: D034, D035 (2026-11-28)
Branch / commit: `feature/F026-pacing` (stacked on `feature/F025-elements`)

## Objective and scope
"Ordinary attacks should rarely OHKO… Prefer balance rules over arbitrary HP floors" (BATTLE_SYSTEM.md). The owner's direction (D034): no special rule. Survivability comes from health scaled up relative to attack power, plus the reactive tools: guards (F022), traps (F023), switch-ins (F024) and elements (F025).

1. **One damage dial for every battle.** In campaign energy battles, all damage is scaled by `ASCENSION_DAMAGE_SCALE` (`include/config/ascension.h`), set to index 2, which is 50%.
   - This is the same as Pokémon having twice the health against the same attacks. It replaces the earlier split (wild 75%, trainers 50%).
   - Wild, trainer and boss battles are treated alike. Wild battles are quicker naturally, through levels and a simpler AI.
2. **Not added (D034):** no per-hit damage cap or HP floor, no anti-sweep rule, no level-gap softening.
   - Over-levelled attackers and deliberate setups can still knock out in one hit.
3. **The Lab** keeps its own Damage rule per scenario, for tuning.

## Explicit exclusions
- Changing species base stats. The dial keeps saves and Pokédex numbers untouched. If the owner wants bigger health numbers on screen, base-stat scaling can come later.

## Acceptance criteria
- [ ] Wild and trainer campaign battles use the same damage scale (50%). The Lab's Damage rule is unchanged.
- [ ] Classic and release battles are unchanged. The full suite is green.
- [ ] Owner playtest: ordinary hits rarely knock out, while over-levelling and setups still can.

## Technical approach and risks
- `BattleLab_CampaignBattleInit` sets `sCampaignRules.damageScale = ASCENSION_DAMAGE_SCALE`.
- Risk: wild battles get slower than under F019 (75% → 50%). The owner expects levels to keep them quick; the dial is one line if not.

## Automated tests and regression
The full suite (campaign energy tests included).

## Manual playtest
Campaign (dev build): `./scripts/play.sh`, using the checkpoints (R+Start). Fight wild Pokémon and a trainer, and judge how many hits a battle takes.

## Resource budgets and save compatibility
No change.

## Rollback
Set `ASCENSION_DAMAGE_SCALE` back, or revert.

## Evidence and acceptance
- Full suite `make -j check`: exit 0, 5,500 passed, 19 known-failing (upstream). The release build passes.
- The change is one setting; the owner judges the feel in the 0.5.0 playtest (D035).

## Playtest changes (D036, 2026-11-29)
- Owner: moves in general hit too hard; 4x stays, setups may still one-shot. Campaign and default Lab damage is now 25% (`ASCENSION_DAMAGE_SCALE 3`); the Lab dial is 100/50/33/25. LAB-002: Surf leaves Onix at 29/110 (it was a one-shot).
- The AI stops raising a stat past +2 in energy battles (Machamp no longer loops Bulk Up).
