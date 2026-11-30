# F028 — The TALENTS screen (visual talent tree)
Status: SPEC; layout and placement decided (D037, D040)
Dependencies: F027 (role progression)
Owner decision IDs: D037, D039, D040, D042-3
Branch / commit: `feature/F027-role-progression` (0.6.0 work continues there)

## Objective and scope
A screen that shows how a Pokémon is growing, opened from **TALENTS**, a new item next to SUMMARY in the party menu and in the PC's Pokémon menu (D040).

1. **Header:**
   - The Pokémon's name, level and its leaning ("Leaning: Assault", or "Balanced" when no role leads).
   - Three role bars, Assault, Defence and Tactics, each out of 255, with the total out of 510.
2. **Grid (D037, WoW-style):**
   - Three columns, one per role: Assault, Defence, Tactics.
   - Rows are tiers by level: up to Lv 15, Lv 16–30, Lv 31–45, Lv 46+. A tier opens at role affinity 0, 40, 100 and 180; the labels show the levels only (D042).
   - Each cell lists that role's nodes in that tier, in level order (D042):
     - **Moves:** a reached node shows its move name. A branch point shows the option taken.
     - **Abilities:** marked with a star.
     - **Locked nodes:** just "???" in grey (D042: the level is in the details box, not on the node).
   - The grid scrolls vertically when a tree is taller than the screen.
3. **Cursor and details:** the D-pad moves over the nodes. A box at the bottom explains the highlighted node:
   - What it is, or "???".
   - What it still needs: level, role affinity, mastery pips (for example 1/3), or "Reached".
4. **Controls:**
   - B returns to the menu it came from.
   - L/R switch to the previous or next Pokémon in the party.

## Explicit exclusions
- Choosing nodes (play style decides, D039-7). Respec (D039-4). New art: text, bars and frames only.
- Evolution branches in the grid: F029–F031 add them later.

## Acceptance criteria
- [ ] TALENTS appears under SUMMARY for talent-tree Pokémon (move library on), in the party menu and the PC. It opens and returns cleanly.
- [ ] The bars and the leaning match the Pokémon's affinity.
- [ ] Reached, locked ("???") and ability nodes show in the right role and tier. The details give the right requirements.
- [ ] Release and classic builds are unchanged. The full suite is green.

## Technical approach and risks
- **New screen** `src/ascension_talent_screen.c`: one background with windows (header, grid, details), built from `gTalentTrees` and the F027 gate functions. It is a callback-driven task like the summary screen, and it returns through a callback.
- **Party menu:** a new action (`MENU_TALENTS`) placed after SUMMARY when `Ascension_UsesTalentTree`. **PC:** the same in the storage system's Pokémon menu.
- **Risk:** RAM for the screen state. It is heap-allocated while open and freed on exit.

## Automated tests and regression
- C: the grid model (which nodes go in which role and tier, and their reached/locked state and requirements), tested without the screen.
- Headless: open it from the party menu at a checkpoint, scroll, switch with L/R, and return.

## Manual playtest
At the 0.6.0 playtest: R+Start → Checkpoints, then START → POKéMON → a Pokémon → TALENTS.

## Resource budgets and save compatibility
No save change. A few KB of ROM; about 2 KB of heap while open.

## Playtest round 1 (D042)
- Changes:
  - Locked nodes show plain "???".
  - Tier labels show levels only.
  - Nodes are in level order.
  - There is a pixel of space between the role names and the lines under them.
- The owner found the layout hard to read as progression ("Ember growing into Flamethrower"). A redesign is pending the owner's mockup from `docs/design/TALENTS_MOCKUP_PROMPT.md`.
- Dev checkpoints now season their teams (`Ascension_SeasonCheckpointParty`), so the screen at Gym 1 shows Taillow's Lv 13 nodes reached.
- Tests: "nodes in a cell are in level order"; "a checkpoint party is seasoned".

## Rollback
Revert the commits. The menu item only shows with the move library on.
