# F028c — TALENTS and summary polish (owner feedback)
Status: BUILT, awaiting the owner's playtest
Dependencies: F028b (TALENTS move lines), D051
Owner decision IDs: D051 (0.7.0 feedback)
Branch / commit: `feature/F028c-talents-polish` (on `fix/defense-spelling`, from `main` 45267dd11a)

## Objective and scope
The owner's notes on the 0.7.0 TALENTS screen and summary (D051), in one pass:

1. **The next node shows "???"** like later ones. Only reached nodes show their names. The next node keeps its highlighted edge.
2. **Requirements are clear.** The details box lists each requirement on its own, green when met and red when not:
   - "Level 39 (now 16)";
   - "Assault 100 (has 36)";
   - "Mastery 2 of 3: use this line's moves" (for upgrades).
3. **Padding:** more space above each role section and under each role heading.
4. **Type colours:** a node's box is coloured by its move's type. The grid has one 16-colour palette, so related types share a hue:

   | Hue | Types |
   | --- | --- |
   | Red | Fire, Fighting |
   | Blue | Water, Ice, Dragon |
   | Green | Grass, Bug |
   | Yellow | Electric |
   | Brown | Ground, Rock |
   | Purple | Poison, Ghost, Dark |
   | Pink | Psychic, Fairy |
   | Beige | Normal, Flying, Steel |

   Abilities stay diamonds in their role's colour. Role colour stays on the section headings.
5. **A green tick** marks a learned move or unlocked ability.
6. **Rows that continue off screen are obvious:** a line whose next node is beyond the right edge draws its arrow to the panel's edge, ending in an arrowhead, alongside the bouncing scroll arrow.
7. **Columns follow level:**
   - Each column covers about 10 levels: 1–9, 10–19, 20–29, and so on.
   - A line keeps its order, so two nodes in the same band move one column right.
   - When a line's first node starts after the first column, a **ghost node** ("Lv 40", an outline box) sits in the first column with a dotted arrow to it, e.g. Taillow's Air Slash. The ability row does the same.
8. **Forks merge back:** a fork's options stack in one column, on rows of their own, and each option's arrow joins the line's next node. E.g. Mudkip: Protect or Supersonic, then Screech. The option not taken is greyed and struck through, and the line goes on from it to Screech.
9. **Header:**
   - "Leaning: Assault", with the role name in its colour.
   - One bar under it, split by colour in proportion to the three roles' affinity. It replaces the per-role names and values.
   - The Pokémon's animated party icon at the top left, by its name.
10. **Summary:** the contest moves page is removed. With contests cut (D011), it showed nothing useful.

## Explicit exclusions
- Choosing which option to take at a fork (D039-7).
- A full 18-colour type palette. That would need an 8bpp grid or sprites; the hue groups above are the compromise.

## Acceptance criteria
- [ ] Each item 1–10 is visible in headless screenshots: Mudkip (fork merge, ??? next) and Taillow (Air Slash ghost) at the Gym 1 checkpoint; the header bar and icon; the summary without the contest page.
- [ ] The cursor never lands on a ghost node, and reaches every real node.
- [ ] Release and classic builds work, and the full suite is green.

## Technical approach and risks
- **Model** (`AscensionTalents_BuildModel`):
  - Columns come from level bands, bumped so they increase along a line.
  - Each fork node puts its options on rows below the line's own row (the option taken stays on the line's row), at the same column.
  - New `isGhost` flag; a ghost carries its target's level.
  - `forkFrom` is replaced by a line's main row (`lineRow`), so connectors can find a node's predecessors (one, or every option of a fork).
- **Drawing:**
  - A row's height depends on its kind (role heading, or the first row of a section), so `RowY` sums heights. The grid shows as many rows as fit.
  - Type hue: `GetMoveType` → hue index.
- **Header:** `CreateMonIcon` with its frame callback, removed on exit and when changing Pokémon.
- **Summary:** the contest page is skipped in `pokemon_summary_screen.c`'s page list, behind `ASCENSION_MOVE_LIST`.
- **Risk:** the model's tests change (forks, columns). They are rewritten for the new layout.

## Automated tests and regression
- C model tests:
  - level bands and the bump;
  - ghost nodes (Taillow's Air Slash);
  - fork options stacked and merging (Mudkip Lv 12 into Screech);
  - every move node's column increases along its line;
  - the next node is unnamed (state NEXT, drawn "???").
- Headless screenshots as above.
- The full suite.

## Manual playtest
R+START → Checkpoints → Gym 1. Then START → POKéMON → Mudkip → TALENTS. Check items 1–9, then L/R to Taillow. SUMMARY: the contest page is gone.

## Resource budgets and save compatibility
- No save change.
- One more sprite (the icon) while TALENTS is open.

## Rollback
Revert the branch.

## Evidence (2026-11-30)
- **Model:**
  - Columns come from level (`LevelColumn`, bumped along a line by `LineColumn`).
  - Ghost nodes (`isGhost`) mark late lines and late ability rows.
  - Fork options stack in the fork's column below the line's row (`lineRow`).
  - `Predecessors` joins every option into the next node.
- **Drawing:**
  - Rows have variable height (headings 20 px, with a rule and padding).
  - Type hues, ticks, ghost outlines with dotted arrows, and arrows that run to the right edge.
  - The header: icon, coloured leaning, and one split bar.
  - The details box: requirements in green or red.
- **Summary:** upstream's `C_HIDE_CONTEST_DATA` is on, so the contest page is skipped and the battle moves page is last.
- **Tests:** `TESTS="Talent screen"` 9/9, including the new "late line ghost" test and the rewritten column and fork tests.
- **Headless screenshots** (Gym 1 checkpoint, kept out of the repo):
  - Mudkip: the Assault lines with ticks and "???", arrows to the edge, a red/green requirements box, and the Tactics fork (Protect taken, Supersonic struck, both into "???").
  - Taillow: "Lv 33" and "Lv 45" ghosts.
  - The summary's three pages.
