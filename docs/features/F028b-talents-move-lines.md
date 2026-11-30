# F028b — TALENTS move lines, and the summary MOVES page by role
Status: BUILT, awaiting the owner's 0.7.0 playtest
Dependencies: F028 (TALENTS), F027 (role trees), F015 (battle move list)
Owner decision IDs: D044 (redesign from the owner's mockup B), D045 (no relearner), D042-3
Branch / commit: `feature/F028b-talents-redesign` (from `main` dbffaa42b9)

## Objective and scope
### 1. TALENTS: one row per move line (owner mockup B, D044)
- **Layout:**
  - The header stays: name, level, leaning, and the three role bars.
  - The grid is a navy panel with three role sections, Assault, Defence and Tactics. Each section starts with its role name in the role colour, and a line under it.
- **Move lines:**
  - Each branch of the tree is a row of node boxes joined by arrows, left to right in tree order: Ember → Flamethrower → Fire Spin → Inferno.
  - Lines sit in their branch's role section, ordered by their first node's level.
  - Abilities form one row at the end of their role's section, each with a diamond mark.
- **Node states:**
  - **Reached:** the role's colour.
  - **Next:** the first node not yet reached on a line, in yellow, showing its name.
  - **Locked:** grey "???".
  - **Not taken:** the other side of a settled fork, greyed and struck through.
- **Forks:** at a branch point, the line splits into one row per option, joined by a bent connector.
  - The row of the option the Pokémon took continues normally.
  - Until the fork is reached, every option shows "???".
- **Names:** full move and ability names, no abbreviations (D044).
- **Cursor:** a "▶" to the left of the selected node. The D-pad moves the cursor:
  - left and right along a row;
  - up and down to the nearest node in the rows above and below, crossing role sections.
- **Scrolling:**
  - When the cursor moves past the edge of the panel, the panel scrolls that way, one column or one row at a time. A column is never shown cut off.
  - Flashing arrows (the standard bouncing scroll arrows) show where there is more: left and right at the panel's sides, up and down at its top and bottom.
- **Details box** (unchanged rules): the selected node's name and role, then either "Reached." or what it needs: level, role affinity and mastery pips.
- **Unchanged controls:** L/R change Pokémon, B leaves. Both entry points stay (party menu and PC).

### 2. Summary MOVES page by role (D044)
With the move library on, the summary's battle moves page shows **all** battle moves (up to 8), not just 4:
- They are grouped under the 3 roles (Assault, Defence, Tactics), by each move's role. The battle-menu groups (ATTACK / GUARD / COUNTER / TRAP / SUPPORT) are a different thing (owner, D044): one move can sit under more than one of them.
- The D-pad selects a move to view its details: type, category, power, accuracy, energy cost and description.
- There is no reordering, since in Ascension mode the battle list comes from the talent tree.
- Classic mode keeps the original page.
- The START RELEARN prompt is off for talent-tree Pokémon (D045).

## Explicit exclusions
- Level markers above the columns (the mockup's Lv 15 / 30 / 45). Columns are steps along a line, not levels; the level is in the details box.
- New sprite or tile art beyond the fill, line and text drawing (and the existing scroll arrows).
- Choosing nodes (play style picks, D039-7).

## Acceptance criteria
- [ ] TALENTS draws each branch as a row in its role section, with reached, next, locked, not-taken and ability nodes as above, full names, and fork connectors.
- [ ] The cursor reaches every node by the D-pad. The panel scrolls sideways and up/down to follow it, and the flashing arrows show exactly when there is more that way.
- [ ] The summary moves page lists every battle move by role, with details, and no reordering (move library on). Classic is unchanged.
- [ ] Release and classic builds work. The full suite is green.

## Technical approach and risks
- **Model:** `AscensionTalents_BuildModel` becomes the move-line model. Each node view gets:
  - a `row` (visual row), a `col` (step along its line) and a `state`;
  - for a fork option, `forkFrom`, the column it leaves from.
  - Role header rows are recorded per role.
  - The C tests cover the model without the screen.
- **Drawing:**
  - The grid window gets its own 16-colour palette (navy panel, role fills and lights, yellow, greys).
  - Boxes, arrows and fork lines use `FillWindowPixelRect`; text uses the small narrow font.
  - Column x positions come from the widest name in each column.
  - Only whole columns are drawn. A name that wouldn't fit is never cut off; the right arrow shows instead.
- **Arrows:** `AddScrollIndicatorArrowPairParameterized` pairs (left/right and up/down) tied to the first visible column and row.
- **Summary:** in `pokemon_summary_screen.c`, with the move library on, the moves page lists the battle move list grouped by `BattleLab_ActionRole`'s role. The move-swap mode is turned off, and the details pane is reused.
- **Risks:**
  - Text width: a long name (e.g. "Dragon Breath") is about 60 px, so about 3 columns fit. Sideways scrolling covers the rest.
  - Summary screen code is large upstream code. The change stays behind `ASCENSION_MOVE_LIST`.

## Automated tests and regression
- C:
  - Model rows: role sections, line order and abilities.
  - Columns along a line.
  - States: reached, next, locked and not-taken.
  - Forks: a settled fork, and an unreached one.
  - Taillow at a checkpoint level.
  - The summary role grouping.
- Headless screenshots at 240×160: TALENTS at the Gym 1 checkpoint and in LAB-017 (Lv 30), scrolled both ways; the summary moves page.
- Full suite.

## Manual playtest
At the 0.7.0 playtest:
1. R+Start → Checkpoints → Gym 1, then START → POKéMON → Mudkip → TALENTS. Move the cursor everywhere and watch the arrows.
2. In LAB-017 (Growth: By level), check that Lv 30 lines are long enough to scroll.
3. Open SUMMARY → moves page: up to 8 moves by role, A/D-pad for details.

## Resource budgets and save compatibility
- No save change.
- About 4 KB more heap while TALENTS is open (64 node views).
- About 14 KB of BG VRAM for windows, which is unchanged in kind.

## Rollback
Revert the branch. F028's grid returns.

## Evidence (2026-11-30)
- **TALENTS** (`src/ascension_talent_screen.c`):
  - The move-line model and drawing: its own 16-colour palette, node boxes, arrows, fork connectors, struck-through not-taken options and ability diamonds.
  - Full names, and the ▶ cursor moving in four directions.
  - At the end of a row, RIGHT goes on to the nearest node in the next column, so the view scrolls into the rest of the tree.
  - The view scrolls by whole columns and rows. Bouncing scroll arrows show left/right beside the grid and up/down at its right edge.
- **Summary** (`src/pokemon_summary_screen.c`, with a talent tree):
  - The battle moves page lists `Ascension_SummaryMoveRows`: role headers, then that role's moves. A move's role is its talent branch's role (`Ascension_MoveRole`).
  - 4 rows show, 5 while picking, with bouncing up/down arrows.
  - A picks; up/down shows each move's details; there is no SWITCH.
  - Upstream reads the fifth row as CANCEL, so the picker resets that slot before closing.
- **Also fixed:** the release build with the nightly's `UNUSED_ERROR=1` (two log-only locals). The nightly release build had failed on 2026-11-29.
- **Tests:** `make check TESTS="Talent screen"` gives 5/5 pass: line model, settled fork, abilities row, summary grouping, seasoned checkpoint. `make release UNUSED_ERROR=1` gives rc 0.
- **Headless screenshots** (Gym 1 checkpoint, kept out of the repo):
  - TALENTS for Mudkip and Taillow: moving right, then down through all sections; the Protect / Supersonic fork; the Damp diamond; scrolled views with left arrows.
  - The summary list scrolled to Tactics → Protect, and closed cleanly.
