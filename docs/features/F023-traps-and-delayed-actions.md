# F023 — Traps and delayed actions
Status: SPEC (owner answers D031, complete); ready to build
Dependencies: F022
Owner decision IDs: D006, D031 (2026-11-28), D030
Branch / commit: `feature/F023-traps` (stacked on `feature/F022-guard`)

## Objective and scope
"Conditional reactions/traps are configured by player and triggered by relevant events" (BATTLE_SYSTEM.md). Traps reward reading the opponent: you predict what they will do next and lay something that punishes it.

1. **Laying a trap (D031-1).**
   - In the move menu, R cycles Cost → Spd+ → Pow+ → All+ → Grd → **Trap**.
   - A on a move then asks for the trigger: Switch-in / Attack / Status / Timed.
   - The trap is laid **secretly**:
     - The foe's screen shows only "Aggron is up to something…" (proposed).
     - The opposing AI is not told the trigger.
   - **Alongside another move** (D031-6): a trap laid with a light move (power ≤ 60) also uses that move now, at +50% cost. Heavier moves can only be laid as a trap.
2. **Triggers (D031-2).** The trap fires the move it was laid with, at the trigger's target:
   - **Switch-in:** the next opposing Pokémon to come in is hit as it arrives.
   - **Attack:** the next opposing damaging move hits back, after the attack lands. This is unlike Guard, which blocks.
   - **Status:** the next opposing status or healing move is answered before it takes effect.
   - **Timed:** fires on its own after a set time: 2 beats on the timeline, proposed. This is the "delayed action", aimed at whoever is in the opposing slot then.
3. **Cost (D031-3).** The move's energy is paid when laid. Firing costs nothing more.
4. **Limits (D031-4).** One active trap per side. It survives switching and time until it fires. A side can't lay a second while one is down: Trap is greyed out in the menu.
5. **Messages when it fires:** "Aggron's trap sprang! Iron Tail hit Golem as it came in!"

## Counterplay (D031-5): all four chosen
Later, some moves may break through a trap (owner idea, not in F023).
- **a. Sense:** a Pokémon with a sensing ability (Forewarn, Anticipation, Frisk, Keen Eye) is told "it senses a trap". The trigger stays hidden.
- **b. Disarm:** Rapid Spin, Defog, Court Change and Tidy Up clear the opposing side's trap, with a message. This reuses the hazard-clearing moves players already know.
- **c. Read the timeline:** a trap-layer's step is a status step, so it shows on the turn-order strip. Careful players can guess.
- **d. Guard beats Attack traps:** a guarding Pokémon (F022) takes half damage from a sprung trap.

## Explicit exclusions
- Trap stacking: future strategy (D031-4).
- Upstream entry hazards (Spikes, Stealth Rock) are unchanged.
- Tactical switch, intercept and pivot: F024.

## Acceptance criteria
- [ ] Trap with each of the 4 triggers fires once, on the right event and target.
- [ ] Energy is paid when it is laid. A trap survives switching and time.
- [ ] Only one trap per side.
- [ ] The opponent isn't shown the trap. The AI lays and springs traps by the same rules.
- [ ] The chosen counterplay works. There are no chains: a sprung trap's move can't trigger another trap or a guard counter.
- [ ] Classic and release battles are unchanged. The full suite is green.

## Technical approach and risks
- Reuse the F022 machinery: the boost cycle for the menu; the action boundary and canceler hook to lay the trap; the queue/counter path to run the sprung move as a forced action.
- Triggers:
  - Switch-in: hook the switch-in effects.
  - Attack: the move end.
  - Status: the attack-string canceler, before the move resolves.
  - Timed: `LabPlanRound` when the clock passes the trap's time.
- **Risks:**
  - Firing at switch-in mid-script.
  - The AI's guessing being unfair if it read the hidden trigger. The AI only knows its own traps.

## Automated tests and regression
- C: trigger matching, one per side, cost when laid, and the timed trap's expiry time.
- Battle tests where the test runner can lay traps through a test hook.
- Headless LAB-005 "Trap trigger".

## Manual playtest
`./scripts/play.sh --scenario LAB-005` (new, to be built).

## Resource budgets and save compatibility
About 16 bytes EWRAM. No save change.

## Rollback
Revert the branch.

## Evidence and acceptance
Pending.
