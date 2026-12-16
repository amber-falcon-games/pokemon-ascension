# F060 — 0.11.0 playtest fixes (first batch)
Status: BUILT (owner check pending)
Dependencies: F043 (move list), F053 (PC list), F054d (gear panel), F035b (Hollow Grove), F044 (Mega Rapidash art), F038a (opening)
Owner decision IDs: D112
Branch / commit: `claude/f060-playtest-fixes` from main 2807c46a

## Objective and scope
The owner's first 0.11.0 playtest notes (chat, 2026-12-16, playtest not finished), numbered as the owner gave them:

| # | Owner note | Built |
|---|---|---|
| 1 | Moves and categories in battle need padding | Move list: 7 rows of 11 px (was 8 of 10), text, headers, cursor and title moved in 4–6 px |
| 2 | Mum gives Running Shoes at the start | Mom gives them at the truck when she sends you to Birch; Birch no longer does |
| 3 | Move type icons change colour every battle (Normal grey, then green) | The list's icons and TYPE tile have their own palette tags; the TYPE tile uses one palette slot; the unused Tera indicator palette is no longer loaded. Root cause: every sprite palette slot was taken, so the icons got whatever slot was left |
| 4 | A gap overlaps GIVE/TAKE on the gear panel | The GIVE / TAKE / CANCEL window is sized to its rows (it had 2 empty rows) |
| 5 | PC: UP on PARTY POKéMON goes to the bottom, DOWN at the bottom doesn't go back to the top | Up from the buttons goes to the last row of the whole list; Down past the last row goes to the buttons with the list back at the top; Down from the buttons starts at the top |
| 6 | PC: show it is an endless list | Not built: needs the owner's choice (D112-6) |
| 7 | NPC pops in walking from the Hollow Grove's lower exit onto Route 101 | The tall-grass boy moved from (2,13) to (14,11) and Birch's later spot from (5,11) to (10,11), out of view from the woodland seam |
| 8 | The hidden area should have only its lower entrance | The north gap is trees on both maps; its trigger and text removed |
| 9 | FIGHT briefly shows the old 4-move menu | The list is drawn before anything is shown; sprites stay hidden until it scrolls in |
| 10 | Remember the last move used | FIGHT opens on the last move this Pokémon used (same action, else same move), reset each battle |
| 11 | Exhausted FIGHT says "no moves left" | "X is too exhausted to fight anymore!" when an Exhausted Pokémon has nothing it can use |
| 12a | The Exhausted Pokémon stays visible as the battle fades | The Exhausted tint no longer writes palettes during a fade, once the battle is decided, or while another screen is up |
| 12b | Branch choice as a menu with a move comparison | Not built: a new screen in three places (battle, Rare Candy, evolution); spec and owner choice first (D112-12b) |
| 13 | No sign on the party menu that a Pokémon wears gear | A small cog where the held-item icon goes, for gear with nothing in it (an item already means gear) |
| 14 | Mega prompt as a visual around the sprite, like ORAS | While Mega Evolution is armed (START in the move list) the Pokémon's sprite pulses through rainbow colours; the title text stays |
| 15 | Giving an item asks to swap though the other slot is empty and the gear has 1 slot | Not reproduced (D112-15): giving to a full SLOT 1 of one-slot gear asks to switch, as intended; exact steps needed |
| 16 | Mega Rapidash: back zoom, small front, icon faces left | Back redrawn at Rapidash's zoom (art 80 px wide, cut at left and bottom); front fills the frame; icon made from the three-quarter front poses (icon palette 3) |

## Explicit exclusions
6, 12b and 15 wait for the owner. No battle rules change.

## Acceptance criteria
- [x] Each built row above, checked headlessly where noted under Evidence
- [ ] Owner checks in the playtest

## Technical approach and risks
- Palette slots in battle are full (12 of 12 when the list is open). New sprites in the list must use tags that are already loaded or free one. `ASC_LIST_ICON_TAG` 0xD7D0/0xD7D1 are free tags (0x2722 is the money label, 0xD7C0 the Rift vortex).
- The Mega glow and the Exhausted tint both blend the battler's palette; an Exhausted Pokémon with Mega armed flickers between them (rare).
- `make_save.shots` (release save check) presses A six more times after Mom's welcome; checked on this build and on the 0.11.0 candidate c9ad620e.

## Automated tests and regression
`./scripts/test.sh` (full). No new automated test: the changes are screens, maps and art (the test runner has no campaign move list, party menu or PC screen).

## Manual playtest
`scripts/play.sh` (new game, or the debug Checkpoints).
1. New game: Mom at the truck gives the Running Shoes; B runs at once; Birch's lab hands over the Pokédex and Poké Balls only.
2. First wild battle: FIGHT goes straight to the list (no 4-move flash), rows have room; type icons keep their colours across several battles (Normal grey, Water blue, Rock brown); use Tackle, then FIGHT again: Tackle is selected.
3. Run an Exhausted Pokémon to 0 energy, FIGHT: "too exhausted to fight anymore!". Win or lose with it Exhausted: it fades with the screen.
4. Debug → Checkpoints → Gym 7. Party: Swampert and Swellow show item icons. Swellow → GEAR → SLOT 1 → TAKE: Swellow shows a cog. The GIVE / TAKE / CANCEL box has no gap under CANCEL.
5. PC (debug PC/Bag → Fill PC Boxes Fast, then Access PC): Up from PARTY POKéMON goes to the last row of the list; Down from there goes to PARTY POKéMON with the list at the top.
6. Route 101 after the Hollow Grove is open: the top-left gap is trees; leave the grove by its lower exit: nobody pops in.
7. A battle with a Mega Stone holder and the Mega Ring: START in the move list makes the sprite glow; START again stops it.
8. Mega Rapidash (debug give): back sprite as close as Rapidash's, party icon faces down-left.

## Resource budgets and save compatibility
No save layout change. Maps: Route 101 objects moved (object positions are not saved except for wanderers, which reset on map load). ROM +~1 KB.

## Rollback
Revert the branch's commits; nothing persists in saves.

## Evidence and acceptance
- `./scripts/build.sh` ok; `UNUSED_ERROR=1 DEPRECATED_ERROR=1 make` ok (CI flags).
- `./scripts/test.sh test/ascension/energy_battle.c` 8/8, `test/ascension/battle_lab.c` 22/22. Full suite: see PROJECT_STATUS.
- Headless (gbashot, scratch scripts, screenshots not committed): FIGHT frame 1 action menu then the list; padded list; icon colours (Water Gun blue, Tackle and Growl grey, Rock Smash brown); last move preselected; opening with Mom's shoes; Route 101 north gap blocked (player stops at (19,4)) and no NPC while crossing from the grove's lower exit (player positions read from memory); GIVE/TAKE window; cog on Swellow after TAKE; PC Up/Down wrap with a filled PC; Mega Rapidash sprites compared with Rapidash.
- Not checked headless: the Exhausted message and fade (needs an Exhausted Pokémon at 0 energy in a campaign battle), the Mega glow (needs a Mega-ready campaign battle).
