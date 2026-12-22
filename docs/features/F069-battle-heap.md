# F069 — Battle heap: no out-of-memory on terrain and big move animations
Status: BUILT (PR pending)
Dependencies: F049 (32-move battle lists), F044 (Solarush, Spark Kindler)
Owner decision IDs: none (engineering fix of a playtest crash)
Branch / commit: `claude/battle-heap-oom` from main 158b2d48

## Objective and scope
Owner playtest: "Game completely crashes with 'out of memory' – started with Mega Raichu X in a battle, choose to switch out for Solarush and BOOM" (`src/decompress.c:990: OUT OF MEMORY TRYING TO ALLOCATE 10904 BYTES`).

Cause, found headless (gbashot, heap dumps of `gHeap`): Solarush's Spark Kindler sets Electric Terrain on switch-in, and the terrain's move background was smol-compressed. Smol decompression borrows a scratch buffer from the heap (10,904 B for Electric Terrain, 13,024 B for Grassy, 12,152 B for Psychic). Since F049 (32-move lists, AI tables, and the Ascension move list, Battle Dex and timeline windows, ~12 KB of windows) a wild battle has only ~9–11.6 KB of heap free, largest block ~7.5 KB. Any terrain, and move animations with large sprite sheets (8–10 KB), could crash. The Mega was incidental.

Fix:
1. Move background images (`graphics/battle_anims/backgrounds/*`, 57 images) are LZ77 instead of smol. LZ77 decompresses straight to VRAM and uses no heap.
2. `HEAP_SIZE` 0x1E500 → 0x20500 (+8 KB) so big animation sprite sheets fit with margin. Wild battle after the fix: 19.8 KB free, largest block 15.8 KB (was 11.6 KB / 7.5 KB).

## Explicit exclusions
No change to battle behaviour, animations' look, or windows. Shrinking the Ascension battle windows is not attempted.

## Acceptance criteria
- [x] Mega Raichu X → switch to Solarush no longer crashes (LAB-027, headless).
- [x] Every move background image decompresses without the heap (test).
- [x] Release and test builds link (EWRAM).

## Technical approach and risks
ROM grows slightly (LZ77 is larger than smol). EWRAM: release `.ewram.sbss` 0x3d360 of 0x40000 (11.4 KB spare, was 19.6 KB). Risk: less EWRAM for future features.

## Automated tests and regression
`test/ascension/battle_heap.c`: every `gBattleAnimBackgroundTable` image starts with the LZ77 header. Full suite.

## Manual playtest
`./scripts/play.sh --scenario LAB-027` (Raichu X to Solarush): FIGHT, START to arm Mega, Celebrate; after the turn, POKéMON → Solarush → SHIFT. Expected: Solarush comes in, Electric Terrain starts, no crash. Also use Grassy/Psychic/Misty Terrain moves and big animations (Stone Edge, Gunk Shot, Avalanche) in any battle.

## Resource budgets and save compatibility
Heap +8 KB in EWRAM; no save layout change.

## Rollback
Revert the PR (graphics.c suffixes and HEAP_SIZE).

## Evidence and acceptance
- Reproduced on main 158b2d48: LAB scenario (Raichu Lv50 with Raichunite X, Solarush Lv51 vs wild Mightyena), Mega then switch: crash screen identical to the owner's; heap at the switch: used 115,112, free 9,000, largest 7,576.
- After the fix: switch completes, back at "What will Solarush do?"; heap free 19,784, largest 15,768.
- `./scripts/test.sh test/ascension/battle_heap.c` 1/1. Full suite: see PR.

## Test-order note
Adding `test/ascension/battle_heap.c` shifted which runner runs which test file. The F049 AI timing test (8 moves) then ran as its runner's first battle after the Battle Lab tests and measured 37 frames (32 when run alone, and on main). Removing only the new test file brings it back to 32 with the same build, so the cost comes from the order, not from the heap change. 16 and 32 moves measure 75 and 178 either way. The 8-move ceiling goes from 34 to 40, with a comment; the 16 and 32 ceilings are unchanged.

## Evidence
- Reproduced on main with LAB-027 in the headless emulator: the crash screen at the switch to Solarush; heap free 9,000 B, largest block 7,576 B, a 10,904 B request (smol scratch for the Electric Terrain background, Spark Kindler).
- With the fix: the switch works; free 19,784 B, largest block 15,768 B. EWRAM spare 11.4 KB.
- `./scripts/test.sh`: 5786 passed, 0 failed, 6233 total (842 s). New test "Battle heap (F069)" passes.
