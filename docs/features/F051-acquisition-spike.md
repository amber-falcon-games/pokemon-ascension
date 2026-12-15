# F051 — Spike: move-granting gear, mastery storage, tutor requirements
Status: SPIKE (feasibility only; nothing here replaces a live acquisition route)
Dependencies: F050 (direct grants, learned vs skipped), F049 (talent block), GAME_DESIGN "Battle gear"
Owner decision IDs: D096 owner clarification (2026-12-13); owner order of 2026-12-15 (steps 2, 4, 5 wait for this report)
Branch / commit: `claude/nice-pascal-w0z549`

## Objective and scope
Owner, 2026-12-15: "Spike out the concept of gear with slots (replacing held items), and the concept of
move mastery through equipped items (in gear slots) like Final Fantasy 9, and move tutor requirements",
per [move acquisition](../design/talent-trees/move-acquisition.md) ("Gear and save-data feasibility").
Report back before building gear (owner step 4) or replacing TMs (step 5).

1. Measure the persistent storage the checked-out build has per Pokémon and in total; verify how the
   talent block stores branch choices, teaching jumps and mastery; compare storage options.
2. Prototype one move-granting item end to end, behind a flag that is off in every shipped build:
   battle access while equipped, removal before mastery, partial progress through unequip and
   save/reload, permanent retention after mastery by the normal F050 grant rules.
3. Prototype a tutor requirement: an Ember-gated Flamethrower tutor that names what is missing, and
   tells a learned Ember from a skipped one.

## Explicit exclusions
HM field items (owner step 3), building gear with slots (step 4), replacing TMs (step 5), new item
graphics, shops or placement, AI use of gear.

## Acceptance criteria
- [ ] Measured storage report with bytes per Pokémon, total cost, limits, save compatibility and
      equipment movement for each option.
- [ ] Prototype item: the move is in the battle list only while equipped and compatible; progress
      survives unequip and save/reload; mastery keeps it through the F050 rules; native mastery pips
      unchanged.
- [ ] Ember-gated tutor: refuses with the missing move named; a skipped Ember does not count.
- [ ] Spike off: the shipped build behaves exactly as F050 (full test suite).
- [ ] Recommendation on viability.

## Evidence and acceptance
(filled in by the spike)
