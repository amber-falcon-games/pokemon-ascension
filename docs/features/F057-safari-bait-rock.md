# F057 — Safari Zone: Bait and Rock instead of Pokéblocks
Status: BUILT (owner playtest pending)
Dependencies: F056 (contests closed; Pokéblocks unobtainable), D011 (Pokéblocks cut)
Owner decision IDs: D108
Branch / commit: `claude/f057-safari-bait-rock`

## Objective and scope
Owner, 2026-12-16 (D108, option B, "for now"): remove the Pokéblock concept from the Safari Zone but keep it properly playable; the mechanics may get a full overhaul later.
- The Safari battle menu is **Ball / Bait / Rock / Run** (Emerald's was Ball / {POKEBLOCK} / Go Near / Run).
- **Bait** (from the expansion's FRLG port): catch rate halved (minimum 3 of 20), the Pokémon eats for 2–6 turns ("… is eating!"). While it eats, its flee chance is divided by `ASCENSION_SAFARI_BAIT_FLEE_DIVISOR` (4): 15% → 3%.
- **Rock** (FRLG port): catch rate doubled (maximum 20 of 20), the Pokémon is angry for 2–6 turns ("… is angry!"); when that ends the catch rate goes back to the species' base. While angry, its flee chance is multiplied by `ASCENSION_SAFARI_ROCK_FLEE_MULTIPLIER` (2): 15% → 30%. Bait and Rock cancel each other.
- The flee change is Ascension's own: the expansion's FRLG port leaves the flee chance at 15% whatever is thrown, which makes Bait pointless. `IS_FRLG` builds keep the port as it is.
- The flee roll happens on the Pokémon's turn, after the player's throw, so a Bait or Rock counts on the turn it is thrown (Codex review on PR #109). The battle AI decides before the player acts, so in this mode it always picks "watch" and `HandleAction_WatchesCarefully` rolls the flee (`Ascension_SafariMonFlees`); a flee ends the battle like any wild Pokémon fleeing ("The wild Oddish fled!").
- No Pokéblock Case is needed or opened. The Pokéblock feeders in the Safari Zone do nothing when examined.
- Switch: `ASCENSION_SAFARI_BAIT_ROCK` in `include/config/ascension.h` (FALSE restores Emerald's behaviour).

## Explicit exclusions
- No new Safari mechanics, items or areas (the owner may overhaul them later).
- The feeders stay on the map as scenery; the Pokéblock Case item, Berry Blenders (inside the locked Contest Hall), the PokéNav condition screens and the Pokéblock save data are untouched.

## Acceptance criteria
- [x] The Safari battle menu reads Ball / Bait / Rock / Run (headless).
- [x] Bait: "MAY threw some BAIT at the Oddish!", then "Oddish is eating!" (headless).
- [x] Rock: "MAY threw a ROCK at the Oddish!" (headless).
- [x] No Pokéblock Case needed or opened.
- [x] Feeders do nothing when examined (headless).
- [ ] Owner playtest: catching feels fair; Bait and Rock are worth using.

## Technical approach and risks
- `include/config/ascension.h`: `ASCENSION_SAFARI_BAIT_ROCK`, `ASCENSION_SAFARI_FRLG_STYLE` (= `IS_FRLG || ASCENSION_SAFARI_BAIT_ROCK`), the two flee factors.
- `src/battle_util.c`: the three Safari action handlers (watch, Pokéblock/Bait, Go Near/Rock) take the FRLG path when `ASCENSION_SAFARI_FRLG_STYLE`.
- `src/battle_main.c`: the Bait action does not open the Pokéblock Case.
- `src/battle_controller_safari.c`, `src/battle_message.c`: the menu text "Ball / Bait / Rock / Run".
- `src/battle_ai_main.c` `AI_Safari`: in this mode always "watch"; `src/battle_util.c` `Ascension_SafariMonFlees` rolls the flee in `HandleAction_WatchesCarefully`, after the player's action.
- `src/field_control_avatar.c`: the feeder metatile no longer runs the feeder script.
- Risk: low; the FRLG code paths are upstream's. The anger/eating reaction animation (FRLG-only in the battle script) is not played; the messages are.

## Automated tests and regression
The test runner cannot start Safari battles (no test uses them), so the checks are headless. `./scripts/build.sh` ok.

## Manual playtest
On a save with ¥500 or more: Route 121 Safari Zone entrance, pay, walk in the grass. In a battle: try Bait (the Pokémon eats, rarely runs), Rock (it gets angry, easier to catch but runs more), and Ball. Examine a feeder (the grey box in the grass): nothing happens.

## Resource budgets and save compatibility
No save change. Safari state lives in the battle struct, as before.

## Rollback
Set `ASCENSION_SAFARI_BAIT_ROCK` to FALSE, or revert the PR.

## Evidence and acceptance
- `./scripts/build.sh`: ok.
- Headless (gbashot) on a scratch ROM whose checkpoint starts a Safari game in Safari Zone South grass (not committed): wild Oddish; the menu "Ball Bait / Rock Run"; Bait twice ("MAY threw some BAIT at the Oddish!", "Oddish is eating!"); Rock ("MAY threw a ROCK at the Oddish!", then "Odd…" angry message). Safari Balls stayed at 30 (no ball used).
- Headless: facing the feeder in Safari Zone South and pressing A does nothing.
- Headless after the timing fix: Rock three times; on the third turn "BRENDAN threw a ROCK at the Oddish!" then "The wild Oddish fled!" and back to the map.
- Not checked headless: the exact flee rates (random), catching after Rock.
