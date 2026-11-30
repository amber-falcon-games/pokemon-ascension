# F030 — Contextual evolution triggers
Status: RETIRED (D043): both triggers were removed at the 0.6.0 playtest; the code is gone. Kept for history.
Dependencies: F029
Owner decision IDs: D041-3, D042-1, D043-2
Branch / commit: `feature/F027-role-progression` (0.6.0)

## Objective and scope
Owner (D041-3): both role milestones and clutch triggers, built to be expandable, "such as surviving on 1HP then knocking out the opponent's pokemon, maybe with the counter mechanism".

- **The table:** `sAscEvoTriggerRules` in `battle_script_commands.c`, one entry per `enum AscEvoTrigger`. A trigger lets a Pokémon on the field evolve on the spot (the F029 sequence) if its plain level evolution is at most `levelsEarly` levels away.
  - The trigger is checked when it gains experience from a knockout. It works once per Pokémon per battle.
  - An Everstone blocks it.
- **Shipped triggers** (numbers are proposals for the playtest):

  | Trigger | When | Levels early | Message |
  | --- | --- | --- | --- |
  | Role milestone | One of its roles crossed 100 affinity during this battle | 3 | "Mudkip's fighting style awakened something!" |

- **Removed (D042-1):** the clutch knockout (on 1 HP, then a knockout, 5 levels early). Owner: "Remove the clutch evos to evolve early." A knockout on 1 HP now does nothing special.
- **Removed (D043-2):** the role milestone too ("Also remove the role 100 early evo"). No triggers remain, so the table, its messages and the battle script are removed.
- **Adding a trigger (historical):** an enum value and a row in `sAscEvoTriggerRules`, plus a condition in `AscContextualTrigger` and a line in `gAscEvoTriggerStringIds`.

## Exclusions
- Story triggers, such as protecting the trainer in a scripted moment. They can be added as table rows when the story needs them.
- Evolutions by item, trade or friendship (F031 covers Megas).

## Tests
`test/ascension/battle_evolution.c`:
- A role reaching 100 no longer evolves Mudkip early (D043).
- A knockout on 1 HP no longer evolves Mudkip early (D042).
- With no trigger, there is no early evolution.

## Rollback
Revert. Classic mode is unchanged.
