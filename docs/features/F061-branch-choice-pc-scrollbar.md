# F061 — Branch choice screen and PC scroll bar
Status: BUILT (owner check pending)
Dependencies: F015/F027 (talent growth, play-style suggestion), F046/F050 (evolution remap), F053 (PC list), F060
Owner decision IDs: D113 (answers to D112-6, D112-12b, D112-15)
Branch / commit: `claude/f061-branch-menu-scrollbar` from main 5796b389

## Objective and scope
The owner's answers to the questions left open by F060 (chat, 2026-12-16):

| ID | Owner answer | Built |
|---|---|---|
| D112-6 | A: a scroll bar | A scroll bar on the PC box's right edge: a cream track (96 px, three 8x32 sprites) and an orange thumb that follows the view through the whole list (`CreatePcScrollBar`, `SpriteCB_PcBarThumb` in `src/pokemon_storage_system.c`). Drawn over the frame's edge, clear of the icons. |
| D112-12b | "Yes, let's try that, send me a screenshot when ready"; everywhere | A full-screen branch choice screen (`src/ascension_branch_choice.c`): header with the Pokémon's icon and "X's Y can grow into:"; a list of every option, the play-style suggestion marked ★ with a key; a comparison of the highlighted option with the move it replaces (TYPE, KIND, POWER, ACC., ENERGY, better numbers green and worse red); the move's description. Up/Down move (wrapping), A chooses; no cancel (a branch point always grows). Opened at battle level-ups, Rare Candy level-ups and evolution. |
| D112-15 | "I may have already added the item, so then saw the swap without realising" | No bug: closed. |

Where it appears:
- **Battle level-up:** `BattleScript_AscTalentBranchPoint` prints "can grow in more than one way!" then `BS_AscTalentChooseOption` fades out, opens the screen and comes back through `ReshowBattleScreenAfterMenu` (as the summary screen does to forget a move). Replaces the "Grow into X?" yes/no per option.
- **Rare Candy:** the party menu closes to the screen and reopens (`CB2_AscShowBranchChoice`, `CB2_AscReturnFromBranchChoice`, `Task_AscAfterBranchChoice`), then shows "X's Y grew into Z!" as before.
- **Evolution (new):** before, an evolution that put a branch past a fork it never chose at took option 0 silently. Now `Ascension_OnEvolveEx` first tries the old branch's moves (Torchic's Scratch → Quick Attack line settles Combusken's Scratch / Quick Attack fork), else takes the play-style option for now and records the branch; the evolution scene then asks (`EVOSTATE_ASC_BRANCH_CHOICE`, `Ascension_NextEvolutionFork`). Example: Treecko → Grovyle at Lv16 asks Fury Cutter or X-Scissor.

## Explicit exclusions
- Trade evolutions keep the play-style pick (no screen; trades are not in the game's flow).
- A branch point reached in a battle that showed no growth (fled, lost) still takes the play-style option at battle end (unchanged, F027).
- Tests and recorded battles skip the screen and keep the suggested option.
- The comparison shows the highlighted option against the current move, not the options against each other.

## Acceptance criteria
- [x] PC: the thumb is at the top on the first rows and at the bottom after wrapping to the last row.
- [x] Battle, Rare Candy and evolution branch points open the screen; the chosen option is saved and the game carries on where it was.
- [x] The suggestion is marked; the comparison colours better and worse numbers.
- [x] An evolution whose fork the old moves settle does not ask.
- [ ] Owner: the layout and wording work (screenshots sent).

## Technical approach and risks
- The screen is its own CB2 (BG0, four framed windows, a mon icon), like the TALENTS screen, but it does not reset tasks: the evolution scene's task carries on after it.
- Battle: the screen is opened between script commands with `CloseMainBattleScreen` and `ReshowBattleScreenAfterMenu`; it reuses `sLEARNMOVE_STATE`.
- Risk: other evolution paths calling `Ascension_OnEvolve` set the pending-fork bits but nobody asks; the next evolution clears them and the play-style option stands.
- EWRAM: +70 bytes (pending forks), ROM +~5 KB.

## Automated tests and regression
- `test/ascension/branch_choice.c` (new, 3): Treecko → Grovyle offers Fury Cutter / X-Scissor once, from no move; Torchic → Combusken does not offer branch 0 or 2; a same-species call offers nothing.
- `test/ascension/talent_growth_battle.c`: the battle branch point no longer prints "Grow into Leer?" (tests keep the suggestion); 2/2.
- Evolution-related files unchanged and passing: move_list 16, direct_grant 8, omniyena 16, solarush 15, gorochu 12, tm_step_aside 8, talent_editor_rules 7, move_cores 14.

## Manual playtest
- PC: open the PC, scroll down through the list and back; the orange thumb on the box's right edge moves with the rows; Up from PARTY POKéMON jumps to the bottom (thumb at the bottom).
- Battle: a talent-tree Pokémon reaching a branch level (Poochyena Lv13: Howl → Leer / Roar) in battle: "can grow in more than one way!", then the screen; pick with Up/Down and A; "Poochyena's Howl grew into …!".
- Rare Candy: the same Pokémon at Lv12 and a Rare Candy from the Bag.
- Evolution: Treecko Lv15 + Rare Candy; after "evolved into Grovyle!", "talent can grow in more than one way!" and the screen (Fury Cutter / X-Scissor).

## Resource budgets and save compatibility
No save change: the choice is the existing per-branch talent choice. New game not needed.

## Rollback
Revert the PR. Branch points go back to the yes/no prompt; evolution goes back to option 0 for unchosen forks.

## Evidence and acceptance
- `UNUSED_ERROR=1 DEPRECATED_ERROR=1 ./scripts/build.sh`: ok.
- `./scripts/test.sh test/ascension/branch_choice.c`: 3 passed; `talent_growth_battle.c`: 2 passed; the evolution files above all passed.
- Headless (gbashot, scratch ROMs with a temporary checkpoint team and maxed affinity, never committed): PC thumb at top and bottom; Rare Candy Poochyena Lv12 → 13 (Leer / Roar, chose Roar, "Poochyena's Howl grew into Roar!"); Tandemaus Lv10 → 11 (Pound → Super Fang / Double Hit, comparison in colour); wild battle Poochyena Lv12 → 13 (screen, back to battle, "Poochyena's Howl grew into Leer!"); Treecko Lv15 → 16 → Grovyle (screen after evolving, back to the party menu).
- Full suite: run by CI on the PR.
