# F042 — One move list, grouped by action
Status: BUILT, awaiting owner playtest
Dependencies: D036 (battle command menu), F034c (row type icons), a049 (Mega in the list title)
Owner decision IDs: D085 (3)
Branch / commit: `claude/gifted-gauss-5q4lla`

## Objective and scope
Owner playtest of 0.10.0: "Remove the category menu, go from FIGHT straight to a scrollable list of all moves, with inline headers for the category groupings (like on the summary page)."
- FIGHT opens one list. It has a grey header per action that has a move (ATTACK, GUARD, TRAP, COUNTER, SUPPORT, in that order), with that action's moves under it. A move that fits several actions (Iron Tail: ATTACK and GUARD) is listed under each, and the row chosen decides how it is used (attack, guard stance, trap, counter), as choosing the command did before.
- Up/Down move between moves and skip headers, wrapping at the ends. The list shows 8 rows and scrolls; ▲/▼ in the title line show that there is more. A move's header is scrolled into view with it.
- Left/Right, START (Mega), L (move info), SELECT (queue) and A work as on the old move list, for the row's action.
- B goes back to the FIGHT / BAG / POKéMON / RUN menu (what B did on the command panel).
- After choosing a target and backing out, the list opens again on the same row.
- The title reads "MOVES", plus "START: Mega" / "MEGA EVOLVE" when a Mega Evolution is possible.

## Explicit exclusions
- No change to which moves fit which action (`BattleLab_MoveFitsAction`), to costs, or to the classic (non-energy) move box, link, Palace or Safari battles.

## Acceptance criteria
- [x] FIGHT goes straight to the list; there is no command panel.
- [x] Headers show only for actions with moves, and the cursor never lands on one.
- [x] A list longer than 8 rows scrolls, with ▲/▼ shown, and wraps from bottom to top.
- [x] Right on an ATTACK row cycles Spd+/Pow+/All+; a GUARD row shows its stance ("Grd").
- [x] B returns to the battle action menu; A uses the move.
- [ ] Owner playtest.

## Technical approach and risks
`src/battle_controller_player.c`: the command panel (`AscDrawCommands`, `AscHandleInputCommands`, `ASC_MENU_COMMANDS`) is removed. `AscBuildRows` builds rows of (action, slot or header); `AscSelectRow` sets the action, the move slot and the scroll; `AscDrawMoves` draws the 8 visible rows with type icons per screen row, rebuilt when the list scrolls. Risk: sprite count (at most 8 row icons, as before).

## Automated tests and regression
UI only: no battle test drives this menu. Full suite run (see Evidence).

## Manual playtest
`./scripts/play.sh --scenario LAB-014`, start the battle, choose FIGHT:
1. The list shows ATTACK and SUPPORT headers with Swampert's moves under them.
2. Down/Up skip the headers and wrap; Right on an attack shows Spd+ with double cost.
3. B returns to FIGHT / BAG / POKéMON / RUN; FIGHT, A uses the move.
For a scrolling list: a Pokémon with Iron Tail, Counter, Protect and Spikes (listed under several actions).

## Resource budgets and save compatibility
EWRAM: +2×25 bytes for the rows. No save data changes.

## Rollback
Revert the F042 commit; the command panel returns.

## Evidence and acceptance
- `./scripts/build.sh`: OK.
- Headless mGBA (scratch `gbashot`, LAB-014 and a scratch scenario with Iron Tail / Counter / Protect / Spikes): the list, headers, skip, scroll with ▲/▼, wrap, Spd+ (cost 22 → 44), guard stance tag, L info, A uses Protect, B back to the action menu, all as expected. Screenshots not committed.
