# Talent trees and move acquisition

## Confirmed rules for the current acquisition system

TMs, HMs, move tutors and egg moves remain supported by the first full-roster mapping. Use the game's current compatibility lists, field behaviour and egg inheritance rules. Learning a later talent changes the active move on its branch.

- When a teaching source grants a later node on a branch, jump to that node. Earlier moves on the branch are unavailable from then on. Replace the earlier active move if it was already learned. For example, a Flamethrower TM replaces a learned Ember, or skips and locks Ember if it was never learned.
- A direct grant commits every fork on the path to the granted node. Sibling choices and their descendants close. A hatchling that actually inherits an egg move starts at that node, skips the earlier moves, and commits any earlier forks traversed on that same branch. Existing egg move eligibility and the way moves are inherited stay in place.
- A skipped node does not count as a move the Pokémon previously learned, by itself. A move actually unlocked before an upgrade still counts for requirements. Locking a skipped node does not affect choices on unrelated branches.
- If a move is already active, behind the current node, or on a closed path, show the reason and leave the mapping and source intact. Do not create a duplicate branch to reopen a choice. A compatible move with no placement on the Pokémon's own tree continues to use the existing teachable or inherited move mechanism. Preserve field access independently when an HM's battle move is superseded.
- The first pass should verify these rules against the current runtime and make the smallest changes necessary where it differs. Use only supported fork shapes. The runtime currently stores one choice per branch. Report sample paths that need more than one choice instead of silently flattening them.

## Full-roster build

Use the F048 editor and its compiler. Start from the imported game trees where useful, preserve hand-authored mappings, and use repo learnsets and compatibility as the authority. Map every gameplay-relevant species and form, account for all applicable natural, TM, HM, tutor and egg moves, and leave deliberate teach-only or excluded decisions explicit. Where an eligible move is intended to coexist with the rest of a build, give it its own path or keep it source-only. Reuse a shared path when the moves are meaningful replacements or alternatives.

Build and validate the complete roster using current acquisition routes before changing how players acquire moves. Keep existing HM progression and tutor or egg access playable. Include coverage counts, an exception report for unsupported or unreachable paths, and targeted runtime tests for direct grants and hatch-time forks.

## Acquisition experiments

These are proposed directions for a feasibility spike after the current-system build. Keep the replacement systems out of the baseline until reviewed.

| Source | Direction to investigate |
|---|---|
| TMs | Replace TMs with move-granting equipment on the existing gear and slots model. While equipped, compatible gear grants use of its move in battle. Mastery lets that individual Pokémon retain the move without the gear. Investigate whether borrowing uses a temporary slot or overlays a branch, how disarming restores the prior state, and when permanent acquisition commits a fork. Prefer that borrowing is reversible and only permanent acquisition commits the shared branch, subject to the spike. |
| HMs | Replace Pokémon-dependent field access with reusable field items in the style requested by the owner. Check how items preserve the current badge, event and map gates and how the corresponding battle moves can remain available. |
| Move tutors | Keep NPCs who train a Pokémon. Allow a tutor to require an earlier move where appropriate. For example, a tutor can ask Charmander to learn Ember before teaching Flamethrower. Distinguish previously learned moves from skipped ancestors, and show the specific missing requirement. |
| Egg moves | Keep the existing inheritance and eligibility model. When a move is actually inherited into a shared branch, apply the normal direct-jump and fork-lock rules above. |

### Gear and save-data feasibility

Measure the checked-out build's actual persistent per-Pokémon storage and remaining save budget across the party, PC boxes and other persisted Pokémon, with references to the storage layout and capacity assumptions. F049 documents a 32-byte talent block with two choice bits, three teaching-jump bits and three mastery-pip bits per branch. Treat that as a starting point to verify. Check whether those bits can be reused without losing native mastery or branch history. Compare per-move tracking, a small per-Pokémon training allowance and other plausible approaches. Report bytes per Pokémon, total save cost, practical limits, behaviour when moving or removing gear, and any save compatibility implications for each option.

Prove the candidate design in isolation with one move-granting item, one field item if feasible, and an Ember-gated tutor. Check battle availability while equipped, removal and disarming before mastery, progress through save and reload, and permanent retention after mastery. If the available storage cannot support the desired behaviour safely, report the measured constraint and viable alternatives for owner review.
