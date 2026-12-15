# F051 — Spike: move-granting gear, mastery storage, tutor requirements
Status: SPIKE DONE, report for owner review (feasibility only; nothing here replaces a live acquisition route)
Dependencies: F050 (direct grants, learned vs skipped), F049 (talent block), GAME_DESIGN "Battle gear"
Owner decision IDs: D096 owner clarification (2026-12-13); owner order of 2026-12-15 (steps 2, 4, 5 wait for this report)
Branch / commit: `claude/nice-pascal-w0z549`

## Objective and scope
Owner, 2026-12-15: "Spike out the concept of gear with slots (replacing held items), and the concept of
move mastery through equipped items (in gear slots) like Final Fantasy 9, and move tutor requirements",
per [move acquisition](../design/talent-trees/move-acquisition.md) ("Gear and save-data feasibility").
Report back before building gear (owner step 4) or replacing TMs (step 5).

1. Measure the persistent storage the checked-out build has per Pokémon and in total; verify how the
   talent block stores branch choices, teaching jumps and mastery; compare storage options.
2. Prototype one move-granting item end to end, behind a flag that is off in every shipped build:
   battle access while equipped, removal before mastery, partial progress through unequip and
   save/reload, permanent retention after mastery by the normal F050 grant rules.
3. Prototype a tutor requirement: an Ember-gated Flamethrower tutor that names what is missing, and
   tells a learned Ember from a skipped one.

## Explicit exclusions
HM field items (owner step 3), building gear with slots (step 4), replacing TMs (step 5), new item
graphics, shops or placement, AI use of gear.

## Acceptance criteria
- [ ] Measured storage report with bytes per Pokémon, total cost, limits, save compatibility and
      equipment movement for each option.
- [ ] Prototype item: the move is in the battle list only while equipped and compatible; progress
      survives unequip and save/reload; mastery keeps it through the F050 rules; native mastery pips
      unchanged.
- [ ] Ember-gated tutor: refuses with the missing move named; a skipped Ember does not count.
- [ ] Spike off: the shipped build behaves exactly as F050 (full test suite).
- [ ] Recommendation on viability.

## Technical approach (prototype)
Code: `src/ascension_gear_spike.c`, `include/ascension_gear_spike.h`, hooks in `src/ascension_moves.c`
(battle list, move-use counting, battle end, tracked moves, `Ascension_MoveLearnState`). Flag
`ASCENSION_GEAR_SPIKE` (`include/config/ascension.h`): `FALSE` in every ROM, on only where a test sets
`gAscensionGearSpikeTestOverride`. The training record (`ascTraining`, 4 bytes) exists only in the test
build (`ASCENSION_GEAR_SPIKE_STORAGE`), so the shipped save layout is unchanged.
- **Gear:** a TM item in the held-item field (today's single slot, as a stand-in for a gear slot) lends
  its move while the Pokémon is compatible (the TM table). The move takes the next battle-list place
  after the branches and TM joins; branch nodes, the fork choice and mastery pips are untouched, so
  taking the gear off restores the list exactly. If the move is already on the list, it lends nothing.
- **Training and mastery:** each battle use of the borrowed move adds one use to the Pokémon's record
  (move 11 bits, uses 5 bits). Another gear's move starts the record over. At 10 uses (provisional) the
  move is mastered at the end of the battle and taught by the F050 rules: on its tree the branch jumps to
  it, closing earlier nodes and committing the fork; off its tree it joins a global chain. If the rules
  refuse (grown past, the other path, no join left) the record stays full and the gear keeps lending it.
- **Tutor requirement:** a table (Flamethrower needs Ember). `Ascension_MoveLearnState` says learned,
  never had or skipped. Required moves on a species' tree are added to its tracked moves (the F050
  skipped bits), so a jump past Ember marks it skipped even on trees without rules.

## Measured storage (checked-out build, `arm-none-eabi-gcc` `sizeof`, TESTING=0 vs the spike build)
| Block | Capacity | Used now | Free | With +4 B per Pokémon |
|---|---|---|---|---|
| PokemonStorage (sectors 5–13): 10 boxes × 30 `BoxPokemon` + 4 fusion `Pokemon` | 35,712 | 34,232 | 1,480 | 35,448 (264 free) |
| SaveBlock1 (sectors 1–4): party 6 `Pokemon`, Day Care 2 `BoxPokemon` | 15,872 | 14,416 | 1,456 | 14,448 (1,424 free) |
| SaveBlock2 (sector 0): no Pokémon | 3,968 | 2,544 | 1,424 | unchanged |
| SaveBlock3 (116 B tails of 14 sectors): no Pokémon | 1,624 | 4 | 1,620 | unchanged |
| Recorded Battle sector (cut feature, D011): 24 `Pokemon` | counter offset | full | ~0 | battler record 196 → 172 B |

`BoxPokemon` is 112 bytes (`Pokemon` 132). The F049 talent block is verified as 32 bytes, one per
branch: choice bits 0–1, teaching jump bits 2–4 (node index + 1; nodes ≤ 6, so the value 7 is unused),
mastery pips bits 5–7 (`ASC_TALENT_*`, `include/ascension_progression.h`). Every bit is in use; the only
spare value is jump 7 per branch, which can flag "borrowed" but holds no progress. The 10 F050 skipped
bits used the last spare choice bits.

## Options compared
| Option | Bytes per Pokémon | Total save cost | Limits | Save compatibility | Gear moving between Pokémon |
|---|---|---|---|---|---|
| A. Reuse existing bits | 0 | 0 | **Correction:** the 7 never-distributed ribbons and the spare header bit already hold D080's HM-known bits; they free up only once HMs become key items (owner step 3). Then 8 bits: a 4-bit gear index (≤ 16 moves) + 4-bit uses | none | progress stays with the Pokémon |
| A2. Reuse the talent block (pips or jump 7) | 0 | 0 | breaks native mastery (pips) or holds no progress (jump 7) | none | — |
| **B. Training record (prototyped)**: move 11 + uses 5 bits, plus a spare half-word | 4 | 1,216 storage + 32 SaveBlock1 + Recorded Battle record shrink | one training at a time (two with the spare half-word); leaves 264 B in storage for any later per-Pokémon growth | new game (D096-2) | progress stays with the Pokémon (tested); the next wearer starts at 0 |
| C. Per-move progress for all 58 TMs/HMs (4 bits each) | 29 | ~8.8 KB storage | does not fit (1,480 free) | — | — |
| D. Progress kept on the gear (table in SaveBlock1: item, owner, uses) | 0 | ~7 B per owned gear (64 gear ≈ 450 B) | not FF9: progress follows the item, not the Pokémon | new game | progress moves with the gear |
| E. SaveBlock3 side table by PC position | 0 in the Pokémon | ≤ 5 B per position (1,620 B) | every deposit, withdraw, move, release, sort and trade must move it too: fragile | new game | per Pokémon, if every path is covered |

**Gear with slots (owner step 4) is the tight one.** Gear id fits the existing 10-bit held-item field;
each slot item needs about 10 more bits. One slot + one training record = 26 bits (fits option B's 4
bytes). Two slots + training = 36 bits → 8 bytes per Pokémon = 2,432 B in storage: **does not fit** at
10 boxes. Ways out, each an owner decision: (1) 9 PC boxes (frees ~3.4 KB); (2) only party Pokémon carry
slot items (a 6-entry table in SaveBlock1; a boxed Pokémon's slot items go to the Bag); (3) one slot per
gear.

## Tests (spike on)
`./scripts/test.sh test/ascension/gear_spike.c`: 8/8 passed.
1. A TM worn as gear lends its move only while equipped; branches, choice and list otherwise unchanged.
2. An incompatible Pokémon (Magikarp) gets nothing.
3. Training survives unequipping, a PC round trip (`BoxPokemon` copy) and the save block's party copy
   (`SavePlayerParty`/`LoadPlayerParty`); mastery at battle end replaces Ember with Flamethrower (F050
   jump), Ember still counts as learned, native pips unchanged, the record cleared, kept without gear.
4. Another gear's move restarts the record.
5. An off-tree move masters into a TM join; with both joins used, mastery is refused, the record stays
   full and the gear keeps lending it.
6. Flamethrower tutor: OK with a learned Ember; "missing Ember" at Lv 2; "skipped Ember" after a direct
   grant to Fire Fang, still skipped after levelling past Lv 4; a learned Ember before a jump counts;
   Magikarp cannot learn it.
7. Spike off: gear lends nothing, tutors require nothing, Ember not tracked.
8. Progress belongs to the Pokémon: moving the gear starts the next wearer at 0.
Not tested: a real flash save and reload (the test runner has no flash), a battle in a running ROM.

## Recommendations (for owner decision)
- **Battle slot:** a borrowed move takes its own battle-list place after the branches (as prototyped),
  not an overlay of a branch: taking the gear off then restores the list exactly, and the 32-place list
  has room (largest tree 19 branches + 2 joins).
- **Overlap with a branch:** if the gear move is a later node of a branch (Flamethrower over Ember), both
  show while equipped; mastery jumps the branch (F050) and the borrowed place goes away. If it is on the
  fork option the branch did not take, borrowing works but mastery is refused: suggest the gear says so
  ("can't master: took the other path") and training stops.
- **Fork commit:** only at mastery, never while borrowing (your preference; prototyped).
- **Storage:** option B (4 bytes) for training. It fits at 10 boxes with 264 B left.
- **Constraint to flag:** off-tree mastery uses the D027-2 TM joins, at most **2 per Pokémon**. FF9-style
  mastery of many off-tree moves needs D096-3 (a new branch rooted at the mastered move), which needs
  per-Pokémon storage for the extra branch's move (11 bits each). With option B that does not fit for
  more than one or two such branches.
- **Tutor requirements:** viable at 0 bytes; each required move uses one of the species' 10 tracked
  slots (shared with editor requirements).

**Verdict:** gear-based borrowing with per-Pokémon mastery is viable for moves on a Pokémon's own tree
and for up to 2 off-tree moves, with 4 bytes per Pokémon. Multi-slot gear needs a decision first (9 boxes,
party-only slot items, or one slot). Replacing TMs entirely (step 5) also needs a decision on the 2-join
cap.

## Owner answers (2026-12-15, D099) and what they cost
1. **1 or 2 gear slots; strip gear in the PC** with "This Pokémon's gear has been returned to the Bag."
   Boxed Pokémon then store no gear at all: the gear and its slot items exist only for the party (and the
   Day Care, which would strip too). Cost: a party table in SaveBlock1, 6 × (gear 2 + 2 slots × 2) =
   36 bytes of 1,456 free. The held-item field stays the gear id for party Pokémon. Fits.
2. **Mastered moves share the 32-move list** (no 2-move cap). Today's cap comes from storage, not the
   list: off-tree TM moves are stored as "joins" (2 × 18 bits in contest fields). Replacing that for
   gear moves with one "mastered" bit per TM/HM move (50 TMs + 8 HMs = 58 bits, indexed by TM number,
   so evolution needs no remapping; a move the new species cannot use is just hidden) lets a Pokémon
   keep every gear move it masters. They fill the list's free places after its branches (trees have at
   most 19 branches, so at least 13 places); past 32 the player picks which to show (as F046's
   step-aside). The 2 joins stay for tutor moves off the tree.
   - Storage per boxed Pokémon: 58 mastered bits + training (TM index 6 + uses 5 = 11 bits) = 69 bits;
     the 8 HM bits free up after step 3 → 61 bits → **8 bytes** (structures are 4-byte aligned) →
     2,432 bytes for the PC: **does not fit** the 1,480 free at 10 boxes.
   - **9 boxes** (270 Pokémon): about 33,000 of 35,712 bytes, fits with ~2.7 KB to spare. Or, at 10
     boxes and 4 bytes, store mastered moves as a short list (6 bits each): training 11 + 3 entries
     + the 8 freed bits → about **5 mastered off-tree moves per Pokémon** instead of all.

## Evidence and acceptance
- Spike tests: 8/8 (above). `./scripts/build.sh` with the spike in the tree: ok (SHA-1 c42cf989d2;
  `BoxPokemon` 112 B in the ROM build, 116 B in the test build, measured with `sizeof`).
- Full `./scripts/test.sh` with the spike: 5,698 passed, 2 failed, 19 known-failing, 9 expect-failing
  (515 s). The two failures were `test/save.c`'s layout guards seeing the test build's spike record
  (SaveBlock1 +32, PokemonStorage +1,216, exactly the measured cost); the guards now add the spike's
  bytes only when `ASCENSION_GEAR_SPIKE_STORAGE` is on, so they still pin the ROM's layout, and
  `./scripts/test.sh test/save.c` passes 4/4.
- Owner review pending: none of this is live.
