# F022 — Guard stance and counters (defensive move variants and conditional reactions)
Status: BUILT (Lab and campaign energy battles, dev builds); awaiting owner playtest
Dependencies: F021
Owner decision IDs: D006, D030 (2026-11-28), D023, D028
Branch / commit: `feature/F022-guard` (from `main` after the D029 merge)

## Objective and scope
"Moves may be used as offensive or defensive actions: e.g. Iron Tail intercepts an incoming projectile" (BATTLE_SYSTEM.md). This feature gives every damaging move a defensive use, set up by prediction, with a counter when the guard succeeds.

1. **Guard stance (D030-1).**
   - In the move menu, R cycles Cost → Spd+ → Pow+ → All+ → **Guard** (proposed: no new button). A on a move then sets a guard with that move instead of attacking.
   - The message reads "Aggron braces with Iron Tail!"
   - Setting a guard is your action: it moves you on the timeline like a status move (weight 100).
   - The guard lasts until your Pokémon's next action, or until it fires once.
2. **What it guards (D030-2, rule-based).** It fires on the first damaging move an opponent aims at the guarding Pokémon, if:
   - The categories match: a physical guard meets physical attacks, a special guard meets special attacks.
   - The guard move would be usable at that moment: enough energy, not Disabled, Taunt doesn't block it, and so on.
   - Status moves, your partner's moves and moves that never touch the target (e.g. Stealth Rock) are not guarded.
3. **Effect: cut damage (D030-3).** All numbers are proposed and will be tuned in the Lab.
   - Guard strength = guard move power × the type matchup of the guard move's type against the attack's type (as if the attack's type were the defender: ×2, ×1, ×½, ×0).
   - Reduction = guard strength ÷ attack power × 75%, at most 100%.
     - Equal power, neutral types: −75%.
     - Iron Tail (100, Steel) vs Rock Slide (75, Rock; Steel is ×2 against Rock): a full block.
   - Multi-hit attacks use the same reduction on every hit. A crit still pierces: the reduction is halved.
   - Message: "Aggron's Iron Tail blunted the blow!" or, on a full block, "Aggron's Iron Tail knocked the attack aside!"
4. **Counter (D030-3, prompt).** After a full block, you get a prompt: "Counter with Iron Tail? (Cost 22)".
   - Yes: the guard move hits the attacker straight away, before anyone else acts. It is paid like a normal action and moves you on the timeline.
   - No: nothing happens, and your next turn comes as normal.
   - The answer is shown: "Aggron gets ready to counter!" or "Aggron holds back."
   - Partial blocks offer no counter (proposed). A counter cannot itself be guarded or countered, so there are no chains: the attacker has just acted, so its own guard has ended.
5. **Cost (D030-4).** The guard move's energy is paid only when the guard fires; a counter pays again.
   - If the guard fires but energy is short at that moment, it fails: "…but Aggron is too tired to guard!"
6. **AI parity.**
   - The AI guards when its target will act before it and that target's best hit is a threat (half its health or more), using its strongest matching move.
   - It counters after a full block if a quarter of its energy is left after paying (simplified from the first proposal; tune at the playtest).
7. **Where:** battles with energy (Lab Stamina/Dual; campaign with `ASCENSION_COMBAT`), singles and doubles.

## Explicit exclusions
- Out-of-turn reaction prompts other than the counter (D030-1, maybe later).
- Traps and delayed actions: F023. Intercepting for an ally and pivot switches: F024. Elemental rules: F025.
- Per-move overrides (a data file to tweak or ban guards): add if the playtest wants them.

## Acceptance criteria
- [ ] R cycles to Guard; A sets the guard, shown in the cost box and announced.
- [ ] A matching attack before your next action is reduced by the formula above. A non-matching attack, or a status move, is not.
- [ ] A full block offers the counter prompt. Yes counters straight away and pays; No passes.
- [ ] Energy is paid only on firing. The guard ends at the battler's next action.
- [ ] The AI guards and counters by its rules. There are no chains (a counter is never guarded).
- [ ] Classic battles and release builds are unchanged. The full suite is green.

## Technical approach and risks
- **State:** `battle_lab.c` keeps one guard per battler (move, slot). It is set where the boost is read when the action is confirmed, and cleared at the battler's next action.
- **Choosing to guard:** the battler's action becomes "guard" (no move execution; a message script). It works like a status move for the timeline.
- **Firing:** in the damage path, beside `BattleLab_ScaleDamage`. A pure `BattleLab_GuardReduction(guardPower, guardType, atkPower, atkType, crit)` returns the percentage; the energy is paid when it fires.
- **Counter:**
  - The prompt is the battle yes/no box (as upstream's "switch Pokémon?" prompt) in a battle script after the attack.
  - Yes gives the guarding battler an immediate extra action on the timeline, through the F020 queue path (forced move and target), flagged as unguardable.
- **Risks:**
  - The yes/no box inside move resolution (upstream uses it only between turns). Fallback: the counter runs as the first action of the next round, which looks the same to the player.
  - Doubles targeting: spread moves.
  - Balance: guards may make battles too long (watch at the playtest).

## Automated tests and regression
- C: the reduction formula (power ratio, type matchup, cap, crit), matching rules, cost on firing, guard expiry.
- Battle tests in energy mode: a guard reduces a matching hit; a status move is not guarded; no chains.
- The counter prompt is checked headless; battle tests can't answer it.
- The full suite. Headless LAB-003.

## Manual playtest
`./scripts/play.sh --scenario LAB-003` (new: Aggron with Iron Tail vs Golem with Rock Slide and Earthquake).
1. Press R until the cost box reads Guard, then A on Iron Tail.
2. Golem's Rock Slide is knocked aside. Answer Yes to the counter.
3. Then guard against Earthquake (physical, Ground vs Steel ×1): it is only blunted, and there's no counter.

## Resource budgets and save compatibility
About 20 bytes EWRAM. No save change.

## Rollback
Revert the branch. Classic battles never reach this code.

## Evidence and acceptance (2026-11-28)
- **Tests:** `test/ascension/guard.c` 4/4 pass (the cut formula, crits, variable power, AI guard and counter rules).
- **Headless LAB-003, battle log:**
  - "Aggron braces with Iron Tail!"; the cost box reads "Grd 23".
  - Golem (AI) braced with Earthquake. It cut Iron Tail by 100% ("knocked the attack aside!"), paying 24 energy only then, and countered with Earthquake as its next action.
  - In a throwaway copy where Golem has only Rock moves: Aggron's Iron Tail knocked Rock Tomb aside, then "Counter with Iron Tail? (Cost 23)" → Yes → "Aggron gets ready to counter!" → "Aggron counters with Iron Tail!".
  - Golem's Rock Tomb guard against Iron Tail cut it by 22% ("blunted the blow").
- **Fixed along the way (F019):** the Dual-bars energy cap rounded full health below the maximum (145 → 144). That printed "stamina was sapped by the blow!" with no damage taken, in every scenario with an odd energy maximum.

### Open for the owner (playtest)
- **Side effects on a full block.** A knocked-aside attack still applies its side effects: Rock Tomb lowered Aggron's Speed. Should it lose them? The proposal is yes, they're lost.
- **The numbers:** 75% at equal power, the counter only on a full block, and the AI's guard and counter thresholds.

## Playtest changes (D036, 2026-11-29)
- Guard is no longer R on any move: FIGHT → GUARD lists hand-picked guard moves (`src/data/ascension_move_roles.h`). Damaging ones (Iron Tail, Brick Break, Rapid Spin) brace as a guard; Protect, Iron Defense and the like are simply used.
- A fully blocked attack loses its side effects on the target (owner: yes). Effects on the attacker itself still apply.
- FIGHT → COUNTER: Counter, Mirror Coat, Metal Burst and Comeuppance are used as they are; Revenge, Avalanche, Payback, Focus Punch and Shell Trap wait ready and strike back after the next opposing hit ("… is ready to strike back!"). The AI uses it when its target acts first and won't knock it out.
- The AI guards only with guard-list moves.
- A stance (guard, laid trap, counter-ready) acts at priority 0, whatever the move's own priority: readying Shell Trap, Focus Punch, Revenge or Avalanche no longer comes after the hit it waits for. Moves used as they are keep their priority.
- A Shell Trap counter re-arms Shell Trap's own trigger as it starts, so it no longer fails. Headless: a throwaway LAB-004 with Gyarados (Shell Trap) vs Machamp (Cross Chop): "ready to strike back", Cross Chop, then "Gyarados counters with Shell Trap!" with the move's animation.
