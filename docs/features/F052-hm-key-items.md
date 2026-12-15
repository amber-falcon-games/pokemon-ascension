# F052 — HM field actions become reusable key items
Status: BUILT, awaiting owner playtest
Dependencies: F050 (talent roster), F051 (spike report), D080 (HMs in the move library), D099
Owner decision IDs: D099-3 (order), D100 (answers to Q1–Q4, PC presentation, branches)
Branch / commit: `claude/f052-hm-key-items` from main 1b786a40

## Objective and scope
Field actions stop depending on a party Pokémon knowing a move. Each HM field action is done
with a reusable key item, in the spirit of Pokémon Infinite Fusion's HM items. You get the item at
the same story point where Emerald gives the HM, and it keeps the same badge gate.

In scope (Emerald values from `src/field_move.c`, unchanged):

| Field action | Badge gate | Where the HM is given today | How it is triggered today |
|---|---|---|---|
| Cut | 1 Stone | Rustboro, Cutter's House | face tree (`EventScript_CutTree`) / party menu |
| Flash | 2 Knuckle | Granite Cave 1F | party menu only |
| Rock Smash | 3 Dynamo | Mauville, House 1 | face rock (`EventScript_RockSmash`) / party menu |
| Strength | 4 Heat | Rusturf Tunnel | face boulder (`EventScript_StrengthBoulder`) / party menu |
| Surf | 5 Balance | Petalburg, Wally's House | face water (`EventScript_UseSurf`) / party menu |
| Fly | 6 Feather | Route 119 (rival) | party menu only (opens fly map) |
| Dive | 7 Mind | Mossdeep, Steven's House | dive spot (`EventScript_UseDive`, `…Underwater`) / party menu |
| Waterfall | 8 Rain | Sootopolis | face waterfall (`EventScript_UseWaterfall`) / party menu |

Rock Climb and Defog are compiled off (`OW_ROCK_CLIMB_FIELD_MOVE`, `OW_DEFOG_FIELD_MOVE` FALSE) and
stay out of scope. Teleport, Dig, Secret Power, Milk Drink, Soft-Boiled and Sweet Scent are not HMs.
They keep working from the party menu as now.

Mechanism:
1. Add 8 new key items (Key Items pocket, reusable, can't be sold or tossed). Names are
   below (D100-2).
2. `checkfieldmove` (`ScrCmd_checkfieldmove`, the single check every obstacle script uses) succeeds
   when the player has the action's key item and its badge. It no longer looks at party moves for
   these 8 actions.
3. Obstacle prompts name the item: "Would you like to use the Shears?"
   The "<Pokémon> used Cut!" pop-out is replaced by an item-use message. Field effects that read a
   party slot (Cut's Hyper Cutter area, follower poses) get the lead non-egg Pokémon, so nothing
   reads an empty slot.
4. Flash and Fly are used from the Bag, or with Select once registered. They run the same setup
   the party menu uses today (`SetUpFieldMove_Flash`, `CB2_OpenFlyMap`).
5. The 8 HM rows leave the party-menu field-move list. Non-HM rows (Teleport, Dig, Soft-Boiled,
   Milk Drink, Sweet Scent, Secret Power) stay.
6. Story scripts that gave HMs give the key item instead, and set the same `FLAG_RECEIVED_HM_*` flag.
   The dev checkpoints (`data/scripts/ascension_checkpoints.inc`) do the same.
7. Existing saves: on load, for each `FLAG_RECEIVED_HM_*` that is set, the matching key item is
   added if it is missing. This is idempotent: running it again changes nothing.
8. D080's per-Pokémon "HM known" bits (7 event ribbons + `ascHmKnownDive`) are no longer read or
   written. They stay zero-filled. Step 5 (mastery) claims them and clears them in its migration.

## Owner answers (D100)
- **Q1:** the HM discs are gone; whoever gives the key item also teaches the move (tutor, free,
  repeatable where the giver stays talkable). Memory: no per-Pokémon difference (tutors teach
  through the talent tree like the disc did); the TM pocket drops its 8 HM slots, which pays for 8
  more Key Items slots, so the save does not grow.
- **Q2:** Infinite Fusion's names: Shears, Lantern, Pickaxe, Hand Truck (guides also say "Dolly"),
  Surfboard, Teleporter, Scuba Gear, Jetpack. Placeholder icons.
- **Q3:** no Pokémon needed. **Q4:** no pop-out; upstream surf, dive and fly visuals.
- PC for step 4: one scrolling list (up/down by row, left/right by a screen, no page numbers).

## What was built
- Items 879–886 (Key Items pocket, `ItemUseOutOfBattle_AscFieldItem`, `secondaryId` = field move).
- `src/ascension_field_items.c`: item ↔ field move table, "has item", the lead non-egg Pokémon as
  the effect's slot, load hook.
- `checkfieldmove` (`src/scrcmd.c`): for the 8 HM actions, success = item (+ badge when the
  script asks); no move check. `PartyHasMonWithSurf` = has the Surfboard.
- Use from the Bag or Select runs the action's own setup (`gFieldMoveInfo[].fieldMoveFunc`), so
  facing a tree, rock, boulder, water, waterfall or a braille wall works; the Teleporter opens the
  fly map, and cancelling it returns to the field (`gAscFlyMapFromItem` in `region_map.c`).
- `gSkipShowMonAnim` (upstream, used by Fly) now also skips the pop-out in
  `FldEff_FieldMoveShowMonInit` for every item action; a Pokémon's own field move (Teleport, Dig,
  Soft-Boiled…) from the party menu clears it.
- Party menu: the 8 HM rows are gone; other field moves stay.
- Prompts: "Would you like to use the Shears?", "MAY used the Shears!", likewise for each item;
  "can't" texts name the item.
- Givers: Cutter, Granite Cave Hiker, Rock Smash Dude, Wanda's boyfriend, Wally's father,
  Brendan/May (Route 119), Steven, Wallace give the item, then offer the move
  (`Ascension_EventScript_FieldMoveTutor`); their dialogue no longer mentions HMs.
- Dev checkpoints give the key items.
- Bag: Key Items 30 → 38, TMs & HMs 64 → 56 (50 TMs). Old saves: on load, once
  (`FLAG_ASCENSION_F052_BAG`), the 110 slots are re-cut in place (Key Items keep theirs, Poké Balls
  move, TMs compact, HM discs dropped). Every load: a missing key item whose
  `FLAG_RECEIVED_HM_*` is set is added.
- D080 retired: `Ascension_MarkHmKnown` and the "learned for use outside battle" fallback are
  removed; the HM-known bits are no longer read or written (storage kept for step 5).
- HM moves are ordinary moves: `P_CAN_FORGET_HIDDEN_MOVE` TRUE, `B_CATCH_SWAP_CHECK_HMS` FALSE.

## Explicit exclusions
- Gear, mastery and TM replacement (steps 4–5).
- Any change to badge gates, story order or map layouts.
- Rock Climb and Defog.
- Freeing or reusing the D080 bits beyond "no longer read" (that is step 5).

## Acceptance criteria
- [ ] With the badge and the key item, every in-scope obstacle can be passed with a party that
      knows no HM moves (including a party of one Magikarp).
- [ ] Without the badge, the obstacle shows the upstream "can't use until new badge" text.
      Without the item, it shows the upstream "can't be cut" style text.
- [ ] Flash and Fly work from the Bag and from Select, honour the badge gates, and are refused
      where upstream refuses them (indoors and so on).
- [ ] The party menu no longer lists the 8 HM actions. The other field moves are unchanged.
- [ ] Each HM giver gives the key item; the dev checkpoints do too.
- [ ] A save made before F052 with HMs received gets the key items on load, and loading twice
      adds nothing.
- [ ] HM battle moves are obtainable as decided in Q1. Battle behaviour is unchanged.
- [ ] Save sizes unchanged (test/save.c guards pass).

## Technical approach and risks
See "What was built". Risks:
- Field effects read a party slot (`GetCursorSelectionMonId()`, `gFieldEffectArguments[0]`) even
  without a party menu: every item path sets `gPartyMenu.slotId` to the lead non-egg Pokémon.
- Select (registered) use calls the action's field callback directly on the field instead of after
  a menu fade; checked headless for the Surfboard only.
- Bag layout migration runs on every save that lacks `FLAG_ASCENSION_F052_BAG`: a save made by a
  build where that flag (was `FLAG_UNUSED_0x1AA`) was somehow set would skip it. Nothing upstream
  sets it.
- Dialogue changes are minimal edits of upstream text (owner may want rewrites).

## Automated tests and regression
`test/ascension/hm_key_items.c` (replaces D080's `hm_field_moves.c`): item table and item data;
Surf with only a Surfboard and a lone Magikarp; item user skips eggs and sets the no-pop-out
flag; grant from flags once; old bag re-cut (key items kept, Poké Balls moved, TMs compacted, HM
disc dropped, Shears granted, idempotent); new game marks the layout; a field move in the list
counts for the Pokémon's own use; learning Cut writes no D080 bits; HM moves can be forgotten.
Updated: `checkpoints.c` (key items instead of discs), `direct_grant.c` (no per-Pokémon field
record). Not unit-tested (script and UI paths): `checkfieldmove`, the party-menu rows, Bag/Select
use; covered headless below.

## Manual playtest
`./scripts/play.sh` (dev ROM), then R + START → Checkpoints:
1. **Gym 2** (Dewford, badge 1, Shears): walk 5 left, face the tree south (3,18), press A:
   "Would you like to use the Shears?" → YES → "<you> used the Shears!", the tree falls with no
   Pokémon popping out; walk through to the Whispering Grove.
2. **Gym 3** (Mauville, before the Rock Smash Dude): House 1 (south-east row): the Dude gives the
   Pickaxe, explains it, then offers to teach Rock Smash. Answer YES and pick a Pokémon from the
   party (PARTY POKéMON in the box screen). Talk again: he offers again.
3. **Gym 7** (Mossdeep, badge 6): START → Bag → Key Items → Teleporter → USE: the fly map opens;
   B returns to the field; A on Mossdeep flies with no Pokémon pop-out.
4. **Gym 8** (Sootopolis): walk 4 south to the water, press A: "Would you like to use the
   Surfboard?" → you surf. Also register the Surfboard (Bag → REGISTER) and press SELECT facing
   the water.
5. Party menu: no Cut/Surf/Fly rows for Pokémon that know them; Teleport, Dig, Soft-Boiled and
   Sweet Scent still show.
6. Not yet tried by anyone: Lantern in Granite Cave (and Registeel's wall), Pickaxe on rocks and
   Regirock's wall, Hand Truck on boulders, Scuba Gear, Jetpack, a pre-F052 save.

## Resource budgets and save compatibility
SaveBlock1, SaveBlock2 and PokemonStorage sizes unchanged (the Bag keeps 110 slots across Key
Items/Poké Balls/TMs & HMs). Old saves: the Bag is re-cut once on load; HM discs in it are dropped
and replaced by the key items from the HM flags. D080's per-Pokémon bits are left as they are (no
longer read); step 5 clears them when it reuses them. Item ids 879–886 are new; no renumbering.

## Rollback
Revert the PR before release. A save loaded by an F052 build has the new Bag layout: an older
build would read its Poké Balls and TMs shifted by 8 slots, so keep a pre-F052 copy of any save
you care about while testing.

## Evidence and acceptance
- `./scripts/build.sh` ok, SHA-1 db9456c580 (dev ROM); after the review fixes 6756c93ac7 (registered Surfboard re-checked headless; hm_key_items 9/9, checkpoints 10/10).
- `./scripts/test.sh test/ascension/hm_key_items.c`: 9/9 passed.
- Full `./scripts/test.sh`: 5,705 passed, 0 failed, 19 known-failing, 9 expect-failing (6,152 total).
- `python3 tools/ascension/talent_trees.py check`: 1337 species, 0 errors.
- Headless (gbashot on the dev ROM): Key Items pocket lists the items with descriptions; Gym 2
  checkpoint: the Shears prompt, "MAY used the Shears!", the tree falls with no pop-out, walked
  into the Grove; Gym 7: Teleporter from the Bag opens the fly map, B returns to the field, A
  flies to Mossdeep; Gym 8: Surfboard prompt at the water and surfing; the Surfboard registered
  and used with SELECT. Scratch ROM (Gym 3 checkpoint warped into Mauville House 1, never
  committed): the Rock Smash Dude gives the Pickaxe, his text names it, he offers Rock Smash and
  the box/party chooser opens.
- Not checked: picking a Pokémon in the tutor chooser headless; Lantern, Pickaxe on rocks, Hand
  Truck, Scuba Gear, Jetpack, the braille walls, a real pre-F052 save (unit test only).
- Owner acceptance: pending.
