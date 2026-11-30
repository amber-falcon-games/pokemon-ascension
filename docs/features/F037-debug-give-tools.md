# F037 — Debug give tools: item search and Mega kit
Status: BUILT
Dependencies: debug menu (upstream), F029–F031 (Mega Evolution in Ascension), F028 (talent seasoning)
Owner decision IDs: D051-5
Branch / commit: `feature/F037-debug-give` (from `main`)

## Objective and scope
The owner asked for easier ways to give test items and Pokémon (D051-5). Two tools, in R+START → Give X…:

1. **Find item…**
   - Type part of an item's name on the keyboard screen (up to 8 letters, any case), e.g. "candy" or "zard".
   - A scrolling list shows every item whose name contains it. Pick one to get 99 of it; a key item or a Mega Stone gives 1.
2. **Mega kit…**
   - A list of every Mega Stone, named by the stone, e.g. "Charizardite X".
   - Picking one gives the Pokémon that uses it at Lv 50, grown as if played to that level (its talents and moves, as the checkpoints do), holding the stone, plus a spare stone in the bag.
   - It goes to the party, or the PC when the party is full. It's marked seen and caught.
3. **Mega kit, unevolved…** is the same, but gives the first stage of the line (e.g. Charmander) at Lv 50, holding the stone, to test growing into a Mega.

## Explicit exclusions
- A free-text keyboard beyond the 8-letter naming screen. Part of a name is enough to search.
- Choosing the level. It's Lv 50; Rare Candy (through Find item) levels up from there.

## Acceptance criteria
- [x] Find item: the search ignores case and matches part of a name. Choosing an item puts it in the bag.
- [x] Mega kit: the list shows every Mega Stone. Choosing one gives the Pokémon grown at Lv 50 with the stone held and a spare.
- [x] Debug-only: the tools are in the debug menu, which release builds don't have.

## Technical approach and risks
- `src/ascension_debug_give.c`: natives for the scripts in `data/scripts/debug.inc`.
- The list uses upstream's dynamic multichoice stack (`MultichoiceDynamic_PushElement`, then `dynmultistack`).
- The list frees each entry's name when it closes, so entries are pushed as heap copies. Pushing ROM names crashed it (an assert in `malloc.c`), which was found headless and fixed.
- The Mega Stone comes from the species' `FORM_CHANGE_BATTLE_MEGA_EVOLUTION_ITEM` form changes. The list id packs the species and which stone (X or Y).

## Automated tests and regression
- `TESTS="Debug give"`: the search matches part of a name, ignoring case, and rejects longer text.
- Headless:
  - Give X shows the three new entries.
  - The Mega kit list shows Venusaurite, Charizardite X and Y, Blastoisinite, and so on.
  - Choosing Blastoisinite gives "Blastoise (Lv 50)", and the pacing log shows Blastoise Lv 50 with all 14 nodes reached.

## Manual playtest
1. R+START → Give X… → Mega kit… → pick a stone.
2. Check the party: the Pokémon holds the stone, and the bag has a spare.
3. Find item… → type "candy" → Rare Candy gives 99.

## Resource budgets and save compatibility
- No save change.
- Some ROM for the natives and scripts.

## Rollback
Revert the branch.
