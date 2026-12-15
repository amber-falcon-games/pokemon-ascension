# F053 — PC storage as one scrolling list (270 places)
Status: BUILT, awaiting owner playtest
Dependencies: F051 (storage measurements), D011 (10 boxes)
Owner decision IDs: D099-3 (9 boxes' worth of storage), D100-5 (one scrolling list, Pokédex-like), D100 branches (one per feature)
Branch / commit: `claude/f053-pc-scroll-list` (from main 1b786a40)

## Objective and scope
Owner, 2026-12-15: "Go recommended option 1 - 9 boxes. Does it make a difference to remove the concept of a pc
box and just have all Pokemon in the pc? ... Instead there's a fixed limit in the pc." Then: "Is one scrolling
page a problem? Use left and right to jump a conceptual page, but up and down to just scroll throughout. No
visual page numbers. Similar to the Pokédex."

1. The PC holds 270 Pokémon (9 boxes' worth, D099-3) and shows them as one list, 6 wide and 45 rows long,
   5 rows on screen.
2. No boxes for the player: no box names, no page numbers, no box choice when depositing, no Jump, Wallpaper
   or Name menu. Owner, 2026-12-15 (after the first build): "The STORAGE header with left and right arrows can
   be removed. Up/down arrows should be displayed on the screen when scrolling is available. Rename the CLOSE
   BOX button to simply CLOSE." So there is no title bar; the list sits 16 px higher, with a bouncing ▲ above
   it and ▼ below it, each shown only while the list can scroll that way; the button reads CLOSE.
3. Controls (in "Move Pokémon", "Withdraw", "Move Items" and the script chooser):
   - Up/Down move the cursor; past the top or bottom row they scroll the list one row.
   - Left/Right move the cursor; past the left or right column they jump a screen (5 rows) back or forward.
   - L/R (except in the "L=A" button mode) jump a screen.
   - At the very top, Up goes to the Party Pokémon / Close buttons above the list; at the very bottom, Down
     goes to them too (as before); Down or START from the buttons goes back into the list; START in the list
     goes to Party Pokémon. At either end, Left/Right at the edge wrap within the row as before.
   - Every scroll redraws the list in place (no sideways slide: there are no boxes to slide between).
4. Depositing puts the Pokémon in the first free place of the list.
5. Messages say "the PC" instead of a box: "The PC is full.", "Continue PC operations?", a caught or gift
   Pokémon "was transferred to SOMEONE'S PC." (no box named, no "BOX was full" message).
6. The PC remembers where the list was scrolled to.
7. Old saves: the 10th box of D011's layout is no longer shown. On load its Pokémon move to the first free
   places of the list; if the list is full they wait there and move once room is made.

## Explicit exclusions
Gear (F054), mastery storage in the freed 10th box's bytes (F055), a "jump to top/bottom" shortcut, sorting.

## Acceptance criteria
- [x] 270 places, one list; the screen shows any 5 consecutive rows.
- [x] Up/Down past the edge scroll a row; Left/Right past the edge and L/R jump a screen; no wrap at the ends.
- [x] A Pokémon picked up on one screen can be placed or shifted on another (data lands at the right place).
- [x] Deposit goes to the first free place without asking for a box.
- [x] No box names, numbers, box menu or title bar are shown; ▲/▼ show only when the list can scroll that way;
      the button reads CLOSE.
- [x] An old save's 10th-box Pokémon move into free places on load and nothing is lost.
- [ ] Owner playtest: the controls feel right.

## Technical approach and risks
- `TOTAL_BOXES_COUNT` 10 → 9. `struct PokemonStorage` keeps D011's byte layout: the 10th box becomes
  `ascRetiredBox[30]`, names and wallpapers stay 10 long (`ASC_SAVED_BOXES_COUNT`). Size unchanged (34,232).
- The list is contiguous in memory (`boxes[9][30]` is 270 `BoxPokemon` in a row), so list place n is
  `boxes[n / 30][n % 30]`. `currentBox` in the save now holds the first row on screen (0–40);
  `StorageGetCurrentBox()` returns the box that row falls in (new Pokémon are still sent there first).
- `src/pokemon_storage_system.c`: the screen's 30 places are a "view" starting at that row. Sprites and
  cursor use screen places; data goes through `ViewMonPtr` / `ViewToBox` (real box and place). Changed:
  icon loading, the scroll (a one-row scroll redraws the icons in place; a screen jump uses the old slide),
  move/place/shift, release, deposit, the summary screen's list, multi-move, Move Items, and the chooser
  used by scripts (`gSpecialVar_MonBoxId/Pos` are real box and place).
- Header: the title and side-arrow sprites are created invisible (other code still updates them); the
  wallpaper's header rows (0–2) are left blank; the wallpaper, icons, cursor, item icons and the multi-move
  layer all move up 16 px. ▲/▼ are the standard list-menu scroll arrows (`AddScrollIndicatorArrowPairParameterized`,
  tag 0x6A53) on the first row on screen, 0 to 40. "CLOSE" is redrawn in `graphics/pokemon_storage/menu.png`
  (both the normal and the flashing button tiles). `pokemon_summary_screen.c` does the same
  for rename and relearn from the PC.
- `Ascension_PcRehomeRetiredBox()` runs on every load (`overworld.c`, before the F027 migration so moved
  Pokémon are migrated too); it is a no-op once the 10th box is empty.
- Risk: the storage screen is 10,000 lines of upstream code; a missed call site would show or move the
  wrong Pokémon. Mitigation: every `StorageGetCurrentBox()` in the screen was reviewed (the remaining ones are
  real-box uses or in the removed Jump/Wallpaper/Name menus), headless checks below, tests on the mapping.
- Not changed: PokéNav condition/ribbon lists still name a Pokémon's box ("BOX 3"); Ascension does not use them.

## Automated tests and regression
`test/ascension/pc_list.c` (4): sizes and layout; screen place → list place mapping (incl. last screen and
an out-of-range saved row); 10th-box Pokémon move to the first free places and a second run changes nothing;
with the list full they wait and are counted. `test/save.c` layout guards unchanged. Full suite.

## Manual playtest
`./scripts/play.sh`, any save with Pokémon in the PC (or debug menu R+START → PC/Bag… → Fill… → Fill PC Boxes
Fast, then PC/Bag… → Access PC).
1. Someone's PC → Move Pokémon. No title bar, box name or number; ▼ below the list; button says CLOSE.
2. Hold Down: the cursor reaches the bottom row, then the list scrolls a row at a time to the end
   (row 45), then Down goes to Party Pokémon / Close Box. Hold Up back to the top.
3. Press R (or Right past the right-hand column) to jump 5 rows; L (or Left past the left-hand column) to jump
   back. At the ends it stops, and ▲ or ▼ disappears.
4. Pick up a Pokémon, scroll a few rows, Shift with another, scroll back and Place in the empty spot: both are
   where you put them (also after leaving and re-entering the PC).
5. Deposit Pokémon: choose a party Pokémon → Store: it goes straight in, no box question.
6. With all 270 places full, depositing says "The PC is full."
Feedback wanted: do Left/Right at the edge jumping a screen feel right, or should they wrap within the row
and leave screen jumps to L/R only?

## Resource budgets and save compatibility
No size change (`PokemonStorage` 34,232 B, SaveBlock1/2 unchanged). `currentBox` changes meaning (box →
first row): an old save opens the PC at row 0–9 instead of that box, harmless. The 10th box's Pokémon move
into the list on load; if the list is full they stay in the 10th box's bytes until there is room. Box names
and wallpapers stay in the save but are not shown (the first box's wallpaper is used).
Rollback: a save made after F053 loads in an older build as 10 boxes again (the moved Pokémon simply sit in
boxes 1–9; box 10 is empty).

## Rollback
Revert the F053 merge commit. No data is lost either way.

## Evidence and acceptance
- `./scripts/build.sh`: ok (SHA-1 b3f9ade2f0 before the docs).
- `./scripts/test.sh test/ascension/pc_list.c`: 4/4 passed.
- Full `./scripts/test.sh` on 38f85cb7 (first build): 5,704 passed, 0 failed, 19 known-failing, 9 expect-failing,
  419 to-do (6,151 total, 617 s). The later commits change only PC screen layout, the summary screen's
  location lookup and the full-PC deposit path; `pc_list.c` re-run: 5/5.
- Review fixes (Codex on 38f85cb): rename/relearn from a summary reopened after a rename took the wrong place
  (the summary's list then starts at a box, not the view): the location now comes from the Pokémon's address
  (`StorageGetMonLocation`, tested). "The PC is full." then went back to the removed box chooser (crash on input):
  it now returns to the PC screen (headless: message, then A opens the Pokémon's menu normally).
- CI on 38f85cb failed on `AddBoxOptionsMenu` unused (`-Werror`); marked `UNUSED` in 797ccebe.
- After the owner's header change: build ok (SHA-1 ba6df769b0); `pc_list.c` 4/4 again; headless: no header,
  CLOSE button, only ▼ at the top of the list, ▲ and ▼ in the middle, only ▲ at the end (after R ×10); Up at the
  top row goes to Party Pokémon; move/shift across a scroll and deposit re-checked with the list 16 px higher
  (icons and hand line up).
- Headless (first build, gbashot, Gym 7 checkpoint, PC filled by the debug menu): STORAGE title; 4 Downs then 3 more scroll
  one row each (Pikachu #25 at row 4, Nidoqueen #31 then Oddish #43 at the bottom row); R jumps 5 rows
  (Tentacruel #73); Left at column 1 jumps back (Oddish); Right past column 6 jumps forward (Rapidash #78).
  Bulbasaur moved and shifted with Nidoqueen across a one-row scroll, Nidoqueen placed in Bulbasaur's old
  place: both shown where expected. Empty PC: Deposit stores Swellow with no box question, then Move Pokémon
  shows it in the first place. "Continue PC operations?" and the new menu descriptions shown.
- Not checked headless: Move Items across a scroll, multi-select (SELECT then hold A) across a scroll (its
  layer moved up 16 px with the list, not seen on screen), the
  script chooser (`chooseboxmon`), a real pre-F053 save with Pokémon in box 10 (covered by the unit test).
- Owner approval: pending.
