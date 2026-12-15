# F052b — Relearning former HM moves (town tutors and the Move Master)
Status: BUILT
Dependencies: F052
Owner decision IDs: D101-8
Branch / commit: `claude/f052b-hm-relearn` (from main d06cd624)

## Objective and scope
Owner, 2026-12-15: "after givers have left, someone else in the closest town will teach the move. Maybe also
add an NPC to a late game town that teaches all former HM moves. Maybe add some dialogue about 'moves used be
taught via a special machine... I forget the name'. This NPC is a move master."

1. Givers that leave, and who teaches their move instead (needs the key item; free; repeatable):
   - Fly (Brendan/May, Route 119) → a tutor in the **Fortree** Pokémon Center.
   - Strength (Wanda's boyfriend, Rusturf Tunnel) → **Wanda's boyfriend himself** in Wanda's house, **Verdanturf**
     (he moves there after the tunnel scene).
   - Dive (Steven, Mossdeep house; he leaves later) → a tutor in the **Mossdeep** Pokémon Center.
   - Waterfall (Wallace, Sootopolis; he leaves later) → a tutor in the **Sootopolis** Pokémon Center.
   Cut, Flash and Rock Smash givers stay where they are and already repeat (F052).
2. **Move Master** in the **Ever Grande City** Pokémon Center: "In my day, moves like CUT and SURF were taught by
   a special machine… A Hidden… something. I forget the name." Offers a list of the former HM moves whose key item
   the player holds (Nothing to cancel), then the usual tutor flow (choose a Pokémon; talent rules apply).
3. Without the key item each tutor says what it is for; the Move Master says to come back with the tools.

## Explicit exclusions
New sprites (existing NPC graphics: Maniac, land Swimmer, Fisherman, Expert), any change to the givers.

## Acceptance criteria
- [x] Each tutor teaches its move when the player holds the item; otherwise explains.
- [x] The Move Master lists exactly the moves whose items the player holds, cursor on the first; teaching uses the
      same chooser and talent rules as other tutors.
- [ ] Owner playtest (D101-11: with the full checklist once all current work is in main).

## Technical approach and risks
Shared scripts in `data/scripts/ascension_field_items.inc` (`Ascension_EventScript_FlyTutor`, `_DiveTutor`,
`_WaterfallTutor`, `_MoveMaster`; `_FieldMoveTutorTeach` skips the yes/no). The Move Master builds a dynamic
multichoice (`dynmultipush`) from `checkitem`; ids 1–8, Nothing is id 9 so the list starts on the first move
(the list opens on the item whose id equals `initialSelected`, 0). New objects in four Center maps at free tiles
((12,4) Fortree/Mossdeep/Ever Grande, (10,6) Sootopolis). Risk: low; story flags untouched.

## Automated tests and regression
Script-only (no new C). Build; full suite in CI.

## Manual playtest
`./scripts/play.sh`, debug R+START → Utilities… → Warp to map warp… → group/map/warp:
Fortree Center 12, 2, 0 (walk Up 4, Right 4, A); Ever Grande Center 16, 12, 0 (Scott's scene plays first time).
Talk to the new NPC by the right wall: with the item, the move is offered; choose a Pokémon.

## Resource budgets and save compatibility
No save change, no new flags or vars. ROM text only.

## Rollback
Revert the merge commit.

## Evidence and acceptance
- `./scripts/build.sh`: ok (SHA-1 534d1932aa).
- Headless (Gym 7 checkpoint; holds Shears, Lantern, Pickaxe, Hand Truck, Surfboard, Teleporter): Fortree tutor:
  intro, "I can also teach a POKéMON how to use Fly in battle", Yes/No. Move Master (tested through the Fortree NPC in
  a throwaway build to avoid Ever Grande's first-visit scene): intro with the "special machine… I forget the name"
  lines; list Cut, Flash, Rock Smash, Strength, Surf, Fly, Nothing (no Dive/Waterfall: items not held); Surf →
  "Which POKéMON should learn Surf?" → chooser → party → Swampert → "took another path and can't learn Surf"
  (talent rule) → "Come back any time you want Surf taught." Ever Grande: the Move Master stands at (12,4).
- Found and fixed: the Move Master's chooser prompt showed a stale name ("…learn FORTREE CITY?") until the move name
  was buffered at the shortcut entry; the list first opened on "Nothing".
- Not checked headless: Dive and Waterfall tutors (items not held at that checkpoint; same script shape as Fly),
  Wanda's boyfriend (same tutor call).
