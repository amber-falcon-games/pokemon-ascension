# F052 — HM field actions become reusable key items
Status: SPEC (awaiting owner answers Q1–Q4 before code)
Dependencies: F050 (talent roster), F051 (spike report), D080 (HMs in the move library), D099
Owner decision IDs: D099-3 (order: this step, then gear, then mastery/TM replacement); Q1–Q4 below are open
Branch / commit: not started; see "Branch" below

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
1. Add 8 new key items (Key Items pocket, reusable, can't be sold or tossed). Working names are
   below (Q2).
2. `checkfieldmove` (`ScrCmd_checkfieldmove`, the single check every obstacle script uses) succeeds
   when the player has the action's key item and its badge. It no longer looks at party moves for
   these 8 actions.
3. Obstacle prompts name the item: "This tree looks like it can be cut down. Use the Machete?"
   The "<Pokémon> used Cut!" pop-out is replaced by an item-use message. Field effects that read a
   party slot (Cut's Hyper Cutter area, follower poses) get the lead non-egg Pokémon, so nothing
   reads an empty slot.
4. Flash and Fly are used from the Bag, or with Select once registered. They run the same setup
   the party menu uses today (`SetUpFieldMove_Flash`, `CB2_OpenFlyMap`).
5. The 8 HM rows leave the party-menu field-move list. Non-HM rows (Teleport, Dig, Soft-Boiled,
   Milk Drink, Sweet Scent, Secret Power) stay.
6. Story scripts that give HMs also give the key item, and set the same `FLAG_RECEIVED_HM_*` flag.
   The dev checkpoints (`data/scripts/ascension_checkpoints.inc`) do the same.
7. Existing saves: on load, for each `FLAG_RECEIVED_HM_*` that is set, the matching key item is
   added if it is missing. This is idempotent: running it again changes nothing.
8. D080's per-Pokémon "HM known" bits (7 event ribbons + `ascHmKnownDive`) are no longer read or
   written. They stay zero-filled. Step 5 (mastery) claims them and clears them in its migration.

## Open questions for the owner (no code until answered)
- **Q1 — how the HM battle moves stay obtainable.** Recommended: (a) the HM discs stay as they
  are, reusable discs that teach the move through the talent tree (a jump/join as now). The same
  NPC gives the disc and the key item. Step 5 later converts every disc, HMs included, into gear.
  Alternatives: (b) no discs, so Cut, Surf and the rest come only from talent trees and tutors;
  (c) the discs move to a later shop.
- **Q2 — item names.** Working set: Machete (Cut), Lantern (Flash), Pickaxe (Rock Smash),
  Power Glove (Strength), Surfboard (Surf), Flight Whistle (Fly), Diving Gear (Dive),
  Climbing Gear (Waterfall). They need placeholder icons from existing graphics unless you have
  art. Rename freely.
- **Q3 — does using an item need a party Pokémon?** Recommended: no, the item works alone, which
  is what "HM field independence" in the F050 brief asks for. Alternative: the item needs a
  Pokémon of a fitting type (e.g. a Water type to Surf).
- **Q4 — Surf/Dive visuals.** Recommended: keep upstream's surf blob and dive transition, with no
  Pokémon pop-out. Alternative: show the lead Pokémon popping out, for flavour.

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
- Central change in `ScrCmd_checkfieldmove`: a table `FIELD_MOVE_X → ITEM_X`. It returns slot 0
  (lead non-egg) on success and keeps `PARTY_SIZE` on failure, so the scripts' existing branches
  still apply. `gSpecialVar_0x8004` gets a species for the follower checks.
- Prompts in `field_move_scripts.inc` and `surf.inc` swap `bufferpartymonnick` and
  `Text_MonUsedFieldMove` for item text. The "…Common" entry points already skip the mon check.
- Items: entries in `src/data/items.h` and `include/constants/items.h` (new IDs after the current
  last item, no renumbering). Use-out-of-battle functions for Flash and Fly; the others say "can't
  be used here".
- Load-time grant in the Ascension save-load hook (beside the existing version migrations).
- Risk, medium: field effects that read `GetCursorSelectionMonId()` with no party menu open (Cut
  grass, Rock Smash, Strength). Each gets a test.
- Risk, low: the Fly map called from the Bag must return to the field, not the party menu
  (upstream has the same path for its Town Map / PokéNav flag `OW_FLAG_POKE_RIDER`).
- D080 code paths (`Ascension_MarkHmKnown`, `sText_AscHmFieldOnly`) become dead for HMs. They are
  removed rather than left half-working, and the D080 tests are updated to match.

## Automated tests and regression
New `test/ascension/hm_key_items.c`:
- `checkfieldmove` succeeds with item + badge and an empty-of-HMs party, fails without either.
- Load-grant adds missing items once.
- The party-menu action list for a Pokémon that knows Cut and Fly has no HM rows.
- The HM give scripts and checkpoint states include the key item (extending `checkpoints.c`).
Full suite, build, `test/save.c` size guards, docs CI.

## Manual playtest
`scripts/play.sh` on the debug ROM, then debug menu → Checkpoints:
1. CP after Roxanne: Rustboro → Route 116 tree with a party that knows no Cut. Expect the
   "Use the Machete?" prompt and the tree falls.
2. CP after Norman: Route 118/119 water with no Surf user. Surf works.
3. CP after Winona: open Bag → Key Items → Flight Whistle → fly map; register to Select, use it.
4. Load a save from before F052 that has HM Cut: the Machete is in Key Items.

## Resource budgets and save compatibility
No struct changes. The key items take 8 Key Items pocket slots (Emerald has room; this will be
measured). The D080 bits become unused but stay set on old saves until step 5's migration clears
them. Existing saves load, and the grant on load fills in the items.

## Rollback
Revert the PR. Old saves keep their HM discs and HM-known bits, because F052 never clears them.
Key items added by the grant would show as unknown items in an older build, so roll back only
before release.

## Branch
The only branch this session may push to (`claude/nice-pascal-w0z549`) carries the unmerged spike
(draft PR #95). F052 code needs either a new branch name approved by the owner, or the spike
closed first. The spike is inert outside tests, so it could also merge as documentation plus
test-only code.

## Evidence and acceptance
Not started.
