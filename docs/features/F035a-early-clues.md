# F035a — Early clues on existing maps
Status: ACTIVE. E03 built (D062); E01 and E02 to follow.
Dependencies: F038 (the opening v1), D056, D058
Owner decision IDs: D058 (early lore slice), D062 (footprints man option c)
Branch / commit: `feature/F035a-oldale-footprints`

## Objective and scope
The first lore clues of the early slice ([Adventure Design](../design/ascension-lore/ADVENTURE_DESIGN.md) E01–E03), on maps that already exist, with no new maps or systems:
- **E03, Oldale's real footprints (built):**
  - The footprints man never blocks the west road. The vanilla `OldaleTown_EventScript_BlockWestEntrance` call is removed. `VAR_OLDALE_TOWN_STATE` is set on every visit, so the coord trigger `OldaleTown_EventScript_BlockedPath` never fires.
  - Talking to him is optional. He says (draft): "I've sketched every POOCHYENA and ZIGZAGOON track around OLDALE. These aren't theirs. / They come out of the trees south of town… then stop dead. As if whatever made them just vanished."
  - It promises no place the player can't reach yet. F035b's Route 101 woodland pays it off, and his line can change once the woodland is found.
- **E01, Birch's research notebook (next):** an optional lab interaction after the rescue.
- **E02, a travelling scholar (next):** an optional Littleroot or Oldale NPC.

## Explicit exclusions
- New maps, the woodland and shrine (F035b), the anomaly and the legendary trail (F035c).
- Any change to story progression or required dialogue.

## Acceptance criteria
- [x] The footprints man is never in the way, on new games and on saves from before the adventure started.
- [x] Talking to him gives the hint; the text fits the box (headless screenshot).
- [ ] Owner accepts the wording.

## Technical approach and risks
- Script-only changes in `data/maps/OldaleTown/scripts.inc`. Without the block, the west road (Route 102) is open as soon as you reach Oldale. Since F038c, that is always after the rescue, the Pokédex and the rival battle trigger, so nothing in the story order changes.

## Automated tests and regression
- Full build; the checkpoint tests; headless: talk to him from beside him (temporary local warp, not committed).

## Manual playtest
Walk into Oldale from Route 101 and talk to the man sketching by the path, west of the centre.

## Resource budgets and save compatibility
No new flags or vars; text only. Older saves: the man stops blocking even before the adventure flag.

## Rollback
Revert the PR.

## Evidence and acceptance
See the PR.
