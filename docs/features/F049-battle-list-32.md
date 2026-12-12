# F049 — Battle list capacity 32
Status: BUILT, awaiting owner playtest
Dependencies: F014 (battle move list), F015/F027 (talent trees, gates), F043 (one move list), F048 (talent editor)
Owner decision IDs: D096-1, D096-2 (built here); D096-3 is not built (see exclusions)
Branch / commit: `claude/nice-pascal-w0z549`

## Objective and scope
Owner, 2026-12-12: "Crack on with the 32-slot capacity", per D096-1: the battle list grows from 8 to 32
moves (one per talent branch), so hand-made trees (F048) can have more than 8 branches.
- `MAX_BATTLE_MOVES` 8 → 32: battlers, the move menu, the AI, the summary page and the talent screen
  handle up to 32 moves / branches.
- Talent trees may have up to 32 branches (`talent_trees.py`, the editor). D096 designs trees to about
  16 so taught moves keep room: the editor warns above 16 and refuses more than 32; auto-populate fills
  up to 16. The generator still makes at most 8 (no change to generated trees).
- Save layout: each Pokémon gets a 32-byte talent block, one byte per branch: the branch's choice
  (2 bits), TM jump (3 bits) and mastery pips (3 bits). These used to be packed for 8 branches into
  spare bits, the contest bytes and three EV bytes; the old places are no longer read for them.
- Fix found on the way: the AI gave a starting score only to slots 1–4, so it ignored slots 5+ unless
  something raised them. F014's spec says it considers all battle moves; it now does.

## Explicit exclusions
- D096-3 teaching rules (taught moves unlocking tree nodes, new branches rooted at taught moves):
  details still come from the owner's sample designs. Taught moves keep D027's behaviour (TM jump on
  the tree, else a joined global chain, at most 2).
- No save migration (D096-2): every stored Pokémon grows, so a save from an earlier build does not load
  correctly; the owner starts a new game.
- No change to generated trees, move costs or the classic (non-talent) 4-move Pokémon.
- Link battles and trades are not tested (no second GBA); the link block buffer grows so two Pokémon
  still fit in one block.

## Acceptance criteria
- [x] A Pokémon with more than 8 branches carries all of their moves into battle (up to 32) (test).
- [x] Choices, TM jumps and mastery pips are kept per branch past branch 8 and survive a box copy (test);
      they are part of the stored Pokémon, so the PC, daycare and save carry them. Saving is not
      checked on hardware.
- [ ] The move menu scrolls through all moves; the summary page and the talent screen show every branch
      (code sized by MAX_BATTLE_MOVES; not checked on screen: owner playtest).
- [x] The AI considers every move in its list (test: it picks slot 11).
- [x] The editor allows up to 32 branches (warning above 16); the game data check accepts them (test).
- [x] Existing trees (8 or fewer branches) behave as before; full test suite passes.
- [x] AI time per turn measured with long lists (D096-1): over the 60-frame limit from 16 moves (see below).
- [ ] Owner playtest.

## Technical approach and risks
- `include/constants/global.h`: `MAX_BATTLE_MOVES 32`, `ALL_MOVES_MASK` computed in 64 bits. Move-slot
  masks widened to 32 bits (`CheckMoveLimitations`, `moveLimitations`, `BattleAI_SetupAIData`, Palace
  flags → u64). Compile-time checks that the battle Pokémon and the move menu still fit the controller
  transfer buffer (244 and 152 of 256 bytes).
- `struct BoxPokemon` + `u8 ascTalent[32]` (80 → 112 bytes; `struct Pokemon` 100 → 132). PC storage
  33.6 KB of 34.9 KB; SaveBlock1 +256 bytes (party, daycare). The link block buffer becomes 0x120.
  `MON_DATA_TALENT_CHOICES` / `MON_DATA_ASC_MASTERY` stay as 8-branch packed views of the block (Battle
  Lab records, tests); new per-branch accessors cover all 32.
- Gates (`struct AscGate`) carry 32 branches of pips. Joins keep their 16-bit records; their slot (the
  branch a full list's join replaces) gains 2 bits in freed spare bits.
- Battle heap: the AI's per-move tables grow (AI logic data 1,884 → 7,260 bytes, copied while the AI
  weighs a switch). The heap grows by 8 KB to fit; measured in the test runner.
- Risks: wider masks missed somewhere (audited: shifts by move index, u8 masks, Palace), heap at battle
  start, AI time with 32 moves (4× the per-move work).

## Automated tests and regression
- New `test/ascension/battle_list_32.c`: a 12-branch test tree gives a 12-move battle list; per-branch
  choice / jump / pips past branch 8 round-trip through a box copy; the 8-branch packed views; opponents
  get full mastery on all 32 branches; the player uses its 12th move in battle; the AI picks slot 11;
  AI time with 8/16/32 moves.
- Full-list behaviour (D027 replace prompt, F046 step aside, F042 Omniyena, F045 Gorochu) now needs 32
  moves, which no game tree has: those tests use padded test trees (`test/ascension/wide_tree.h`). The
  battle test runner finds a talent move in any of the 32 slots.
- Existing talent, move list, Lab and editor tests (8-branch packed views unchanged).
- `test_talent_trees.py` / `test_talent_editor.py`: 9–32 branches accepted, 33 refused, warning above 16.
- Full `./scripts/test.sh`.

## Manual playtest
`./scripts/play.sh --lab`, then a Lab battle with a Pokémon whose tree has more than 8 branches (map one
in the editor, then Playtest in mGBA): FIGHT lists every branch's move and scrolls; the summary moves page
and the talent screen show all branches; the opponent uses moves past the 8th. Report anything cut off,
slow turns or crashes.

## Resource budgets and save compatibility
- Save (measured, `test/save.c`): PokemonStorage 24,504 → 34,232 bytes (of 35,712); SaveBlock1 14,160 →
  14,416 (of 15,872). Old saves do not load correctly (every Pokémon moved); D096-2: new game. The
  Speed/Sp. Atk/Sp. Def EV bytes that held pips are read once by the old-save migration only.
- EWRAM: heap 0x1C500 → 0x1E500 (+8 KB; a trainer battle peaked at 117,680 B against the old 115,968 B
  heap, so the old heap ran out); link buffers +64 B; menu/AI tables grow with MAX_BATTLE_MOVES.
- AI time (D096-1, measured in the test runner, smart AI, doubles, every opponent with N moves): 8 moves
  32 frames, 16 moves 72 frames, 32 moves 175 frames. The owner's limit is 60 frames per turn, so lists
  of more than about 12 moves are over it. Owner (2026-12-12): keep 32; revisit once all move pools are mapped. With 4
  real moves the upstream thinking-time tests went up 1–8 frames (doubles smart 32 → 40).

## Rollback
Revert the F049 merge. Saves made with F049 do not load cleanly in older builds (Pokémon size changes).

## Evidence and acceptance
2026-12-12, branch `claude/nice-pascal-w0z549` from main 3d213e18:
- `./scripts/test.sh`: Python tool tests OK (`test_talent_editor.py` 13 OK), then 5,684 passed, 0 failed,
  19 known-failing, 9 expect-failing (528 s). New `test/ascension/battle_list_32.c` 7/7.
- `./scripts/build.sh` ok (SHA-1 7cf7f8e580; EWRAM 90.70%, IWRAM 86.56%, ROM 81.50%; main was EWRAM
  83.08%). `./scripts/build.sh --release` ok (2c4a30e897). `talent_trees.py check`: 1337 species, 0 errors.
- First full run (before the heap change): about 100 trainer-battle tests crashed with "out of memory
  trying to allocate 7260 bytes" (the AI's saved logic data); heap +8 KB fixed all of them.
- Not checked: the in-game move menu, summary and talent screen with more than 8 moves (no tree has
  more yet; the editor's playtest ROM can make one); link trade/battle (no second GBA).
See PROJECT_STATUS.md (F049 entry).
