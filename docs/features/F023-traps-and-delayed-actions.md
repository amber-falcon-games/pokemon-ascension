# F023 — Traps and delayed actions
Status: BUILT (energy battles, dev builds); awaiting owner playtest
Dependencies: F022
Owner decision IDs: D006, D031 (2026-11-28), D030
Branch / commit: `feature/F023-traps` (stacked on `feature/F022-guard`)

## Objective and scope
"Conditional reactions/traps are configured by player and triggered by relevant events" (BATTLE_SYSTEM.md). Traps reward reading the opponent: you predict what they will do next and lay something that punishes it.

1. **Laying a trap (D031-1).**
   - In the move menu, R cycles Cost → Spd+ → Pow+ → All+ → Grd → **TrIn → TrHit → TrSt → TrTm**: one state per trigger (switch-in, attack, status, timed), then A on a move.
   - The trap states are skipped while your side already has a trap down.
   - Built this way instead of a trigger prompt after A, to keep the menu to one button. This can change after the playtest.
   - The trap is laid **secretly**:
     - The foe's screen shows only "Aggron is up to something…" (proposed).
     - The opposing AI is not told the trigger.
   - **Alongside another move** (D031-6): a trap laid with a light move (power ≤ 60) also uses that move now, at +50% cost. Heavier moves can only be laid as a trap.
2. **Triggers (D031-2).** The trap fires the move it was laid with, at the trigger's target. It does so as the next action, first on the timeline, of a Pokémon on its side that knows the move (the layer's position first). If none on the field knows it, the trap keeps waiting.
   - **Switch-in:** the next opposing Pokémon to come in is hit as it arrives.
   - **Attack:** the next opposing damaging move hits back, after the attack lands. This is unlike Guard, which blocks.
   - **Status:** the next opposing status or healing move is answered straight after it (built after, not before, it takes effect: the engine can't interrupt a move).
   - **Timed:** fires on its own after a set time: 2 beats on the timeline, proposed. This is the "delayed action", aimed at whoever is in the opposing slot then.
3. **Cost (D031-3).** The move's energy is paid when laid. Firing costs nothing more.
4. **Limits (D031-4).** One active trap per side. It survives switching and time until it fires. A side can't lay a second while one is down: Trap is greyed out in the menu.
5. **Messages:** "Weavile is up to something…" when laid (shown to both sides; it never names the move or trigger). "Weavile springs a trap: Ice Shard!" when it fires.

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

## Evidence and acceptance (2026-11-28)
- **Tests:** `test/ascension/trap.c` 2/2 pass (light moves; the AI's laying rule).
- **Headless LAB-005, battle log:**
  - **TrSt:** Ice Shard is used now and laid, costing 12 (8 × 1.5). Alakazam only used Shadow Ball, so the status trap correctly stayed armed.
  - **TrHit:** after Alakazam's Shadow Ball, "Weavile springs a trap: Ice Shard!" fires without the menu and pays nothing (no energy line for it in the log after the review fix). The menu then returns.
  - **TrTm:** laid at clock 0, it sprang when the clock passed 2,000 (two beats).
- **Throwaway check** (Forretress with Rapid Spin vs the AI's Weavile):
  - The AI laid attack traps alongside Ice Shard and Quick Attack.
  - Rapid Spin disarmed them ("cleared away a hidden trap!") before they could spring.
  - The AI re-lays a trap whenever it can, which may be too eager: tune at the playtest.
- **Full suite:** `make -j check` exit 0; 5,497 passed, 19 known-failing (upstream). The release build passes.
- **Not yet seen headless:** the switch-in trigger (the AI rarely switched), the sensing abilities, and a guard softening a sprung trap. These are for the playtest, or a scripted run later.

## Playtest changes (D036, 2026-11-29)
- Traps are no longer R on any move: FIGHT → TRAP lists hand-picked trap moves; LEFT/RIGHT on a row picks its trigger (shown on the row). Hazards and delayed attacks (Spikes, Stealth Rock, Future Sight...) are simply used.
- The AI now lays traps, from the trap list only (headless: Alakazam laid Thunder Wave and it sprang).
