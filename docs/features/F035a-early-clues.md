# F035a — Early clues on existing maps
Status: AWAITING_ACCEPTANCE. E03 (#66), E01 and E02 built.
Dependencies: F038 (the opening v1), D056, D058
Owner decision IDs: D058 (early lore slice), D062 (footprints man option c)
Branch / commit: `feature/F035a-oldale-footprints` (#66), `feature/F035a-birch-scholar`

## Objective and scope
The first lore clues of the early slice ([Adventure Design](../design/ascension-lore/ADVENTURE_DESIGN.md) E01–E03), on maps that already exist, with no new maps or systems:
- **E03, Oldale's real footprints (built):**
  - The footprints man never blocks the west road. The vanilla `OldaleTown_EventScript_BlockWestEntrance` call is removed. `VAR_OLDALE_TOWN_STATE` is set on every visit, so the coord trigger `OldaleTown_EventScript_BlockedPath` never fires.
  - Talking to him is optional. He says (draft): "I've sketched every POOCHYENA and ZIGZAGOON track around OLDALE. These aren't theirs. / They come out of the trees south of town… then stop dead. As if whatever made them just vanished."
  - Revised on the owner's direction (2026-12-08): he followed the tracks, glimpsed something he'd never seen ("Tall and pale, like a knight. Arms like long, thin blades."), and saw it go west off Route 101 into the trees. That points to Hollow Grove's opening. Once Hollow Grove is resolved, he says the player must have seen it too.
  - It promises no place the player can't reach yet. F035b's Route 101 woodland pays it off, and his line can change once the woodland is found.
- **E01, Birch's field notebook (built):**
  - The open book on his desk (lab tiles 7,1 and 8,1) reads, once the adventure has started (draft): "It's PROF. BIRCH's field notebook. / "Energy readings vary with what a POKéMON does, not only its species. / Some readings fit no species at all. Must compare with colleagues abroad.""
  - Before the adventure starts it still says the vanilla "too hard to read".
  - It seeds the anomaly in ordinary language. He isn't Convergence (D056).
  - A second entry after the shrine comes in F035b.
- **E02, a travelling folklorist (built):**
  - An optional NPC in Oldale at (3,8), facing down, beside the west road but not on it (`OBJ_EVENT_GFX_EXPERT_F`).
  - She says (draft): "Everyone hurries north to the cities. Nobody walks the old trails any more. / Some paths around here are older than the towns. Older than the maps, even."
  - Her name, identity and allegiance are open, and she isn't the Convergence visitor. She may reappear in Dewford or Rustboro.

## Explicit exclusions
- New maps, the woodland and shrine (F035b), the anomaly and the legendary trail (F035c).
- Any change to story progression or required dialogue.

## Acceptance criteria
- [x] The footprints man is never in the way, on new games and on saves from before the adventure started.
- [x] Talking to him gives the hint; the text fits the box (headless screenshot).
- [x] E01 notebook and E02 folklorist show and fit (headless screenshots).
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
