# F029 — Mid-battle level evolution
Status: BUILT (dev builds, behind `ASCENSION_MOVE_LIST`); owner playtest at 0.6.0
Dependencies: F027, F028
Owner decision IDs: D041-1, D041-2
Branch / commit: `feature/F027-role-progression` (0.6.0)

## Objective and scope
A Pokémon on the field that levels up into its evolution evolves on the spot (D041-1). Experience still comes on a knockout (D041-2).
- **The message:** after the level-up message and any move growth, "What? Mudkip is evolving! (B: stop)" shows. Pressing B within about a second stops it: "Mudkip stopped evolving." The usual after-battle evolution then asks again.
- **The evolution:**
  - The battle's form-change animation plays: "Mudkip evolved into Marshtomp!"
  - The Pokémon keeps its HP percentage, and its energy percentage in Dual-bars battles.
  - Its stats, types and ability (the talent ability, F027) update. Its talent branches carry over (`Ascension_OnEvolve`).
  - It is renamed if it had no nickname. The Pokédex marks the new species as seen and caught.
  - Its switch-in abilities trigger.
- **Not covered:**
  - Benched Pokémon (Exp. Share), which evolve after the battle as now.
  - Link and Frontier battles.
  - A Transformed or Gimmick-active battler (Mega, Dynamax).

## Acceptance criteria
- [x] Mudkip at Lv 15 knocks out a Pokémon, reaches Lv 16 and becomes Marshtomp mid-battle (battle test).
- [ ] B stops it; it evolves after the battle instead (manual).
- [ ] HP and energy percentages are kept (manual, Lab).

## Technical approach
- `getexp`: a level-up marks the Pokémon (`Ascension_NoteLevelUp`).
- When the level-up script returns, `Ascension_TryQueueBattleEvolution` checks the evolution (`GetEvolutionTargetSpecies`, `CHECK_EVO`) and calls `BattleScript_AscEvolveInBattle`:
  - `BS_AscEvolveWaitForCancel`: a 60-frame window for B.
  - `BS_AscEvolveApply`: the species, stats, HP, name, Pokédex, talents and battler.
  - The upstream `handleformchange` and `B_ANIM_FORM_CHANGE` steps.
  - `switchinabilities`.

## Tests
`test/ascension/battle_evolution.c`. The full suite.

## Rollback
Revert. Classic mode (move library off) is unchanged.
