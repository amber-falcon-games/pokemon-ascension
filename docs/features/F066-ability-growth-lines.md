# F066 — Ability growth lines and inherited abilities
Status: BUILT (PR), waits on owner playtest
Dependencies: F027 (ability nodes, D039-2), F044 (Spark Kindler), F048 (talent editor), F065
Owner decision IDs: D116
Branch / commit: claude/f065-egg-moves-abilities

## Objective and scope
A hatched Pokémon keeps the ability it inherited by the existing egg rules, unless its tree offers a
better one that grows from it. In the Talent Editor the owner draws growth lines between abilities:
an ability node can grow **from** another ability (an earlier ability node, or one of the species'
own abilities, shown as start chips). Rules at runtime, in level order over unlocked ability nodes:
- the Pokémon starts with its start ability: its own ability slot if it hatched (met level 0),
  else its first ability (D039-2, unchanged; owner confirmed 2026-12-17, D116);
- an unlocked node with a line replaces the current ability only when its line leads from it;
- a node without a line carries on the default line: it replaces the ability while the Pokémon is
  still on the first ability or on abilities from other unlinked nodes (today's behaviour, so
  existing trees are unchanged for Pokémon that start with their first ability). A drawn line
  leaves the default line.
Spark Kindler (Solarush) already outranks every node, so an inheriting Ponyta/Blitzle keeps it.

## Explicit exclusions
- Changing ability inheritance chances (upstream Gen 6+ rules stay).
- Ability Capsule / Patch behaviour (they change the slot; the start ability follows the slot).

## Acceptance criteria
- [x] Editor: an ability node has a "grows from" link: drag a node onto an ability (its own abilities are dashed start chips) or pick it in the node dialog; × removes it; Cmd+Z undoes.
- [x] A hatched Pokémon with a non-first inherited ability keeps it past unlinked ability nodes.
- [x] A linked node replaces exactly the ability it grows from (Bulbasaur Overgrow → Venusaur node).
- [x] A Pokémon that did not hatch behaves as today.
- [x] Spark Kindler stays through every node.
- [x] Battle announcement of a new ability (level-up in battle) follows the same rule.

## Technical approach and risks
`struct TalentAbilityNode` gains `u16 from` (ABILITY_NONE = no line). `Ascension_TalentAbilityAt`
walks unlocked nodes by level from the start ability. `GetMonAbility` uses it. Editor: `"from"` on
species ability entries; compile/`talent_trees.py` emit it. Risk: tree version bump for trees with lines.

## Automated tests and regression
`test/ascension/ability_lines.c`: hatched hidden ability kept; linked node replaces; unlinked node
replaces only the first ability; non-hatched unchanged; Spark Kindler kept. Editor python tests for
`from` validation and compile. Full suite.

## Manual playtest
Editor (`./scripts/talent_editor.sh`): Venusaur, drag its ability node onto Overgrow; Save, build.
Breed a Bulbasaur with Chlorophyll (Day Care, or debug Give X > Find egg once PR #119's picker is on
main: its ability question still skips Pokémon with trees until then); level it past the node: it
keeps Chlorophyll. One with Overgrow grows into the node's ability. Talent screen: a node it did
not grow through shows "Not taken: it grows from an ability it doesn't have."

## Resource budgets and save compatibility
Two bytes per ability node in ROM; no save change (ability slot already saved).

## Rollback
Revert the PR; tree Pokémon return to first-ability starts.

## Evidence and acceptance
Branch `claude/f065-egg-moves-abilities` (stacked on `claude/f064-playtest-round`), 2026-12-17, run on the working tree that became the first commit:

- `./scripts/build.sh && ./scripts/test.sh` — exit 0: 5779 passed, 19 known failing, 9 expected failing, "Tests passed in 579s"; python suites (talent trees, talent editor, save check, BPS, lab scenario, E4 teams) all OK.
- Then `TalentStartAbility` was changed to treat a still-unhatched Egg like a hatched Pokémon. Rebuilt with `./scripts/build.sh` (exit 0) and re-ran `./scripts/test.sh test/ascension/ability_lines.c` (6/6 pass), `progression.c` and `solarush.c` (both pass).
- `python3 test/ascension/test_talent_editor.py` — 21 tests OK; `python3 test/ascension/test_talent_trees.py` — 12 tests OK; `python3 tools/ascension/talent_trees.py check` — ok.
- Editor checked headless with Playwright on Ponyta: the egg select, the family egg card (Ember added) and dragging Run Away → Flash Fire all worked with no script errors. Screenshots kept out of the repo.

Owner acceptance: pending playtest (Mission Control checklist).
