# F055 — Move Cores (TMs become worn, masterable gear items)
Status: BUILT (D103), awaiting owner playtest; provisional items listed under Evidence
Dependencies: F054 (gear and slots, merged), F053 (9 boxes, reserved `ascRetiredBox`), F050 (direct grants), F051 (spike)
Owner decision IDs: D103 (MC1–MC6 answers), D099-2 (mastered moves share the 32 list), D101-7 (a taught move's item takes a gear slot, not called a TM), D102 (name: "Move Cores", e.g. Flamethrower Core)
Branch / commit: `claude/f055-move-cores` from main 6a7dffe2

## Objective and scope
Replace TMs with **Move Cores** (D102): an item named after its move ("Flamethrower Core") that a Pokémon wears
in a gear slot, like any held item (D101-7). As in the F051 spike (FF9-style):
1. **Borrow:** while a compatible Pokémon wears a Core, its move is on the battle list (its own place after the
   branches; taking the Core off restores the list exactly).
2. **Train:** each battle use of the borrowed move adds to that Pokémon's progress.
3. **Master:** at the threshold the move is the Pokémon's for good, by the F050 rules: on its tree the branch jumps
   to it (fork committed only now); off its tree it joins the list's free places (D099-2, no 2-move cap).
4. All 50 TMs become Cores: same item ids and compatibility lists, renamed, same find and shop places.
   "TM" disappears from names, Bag pocket, shop and text.

## Explicit exclusions
HMs (already key items, F052), move tutors and egg moves (unchanged), new Core icons (MC6), AI opponents wearing
Cores (G5: opponents have basic gear only), rebalancing which species can use which Core.

## Decisions needed from the owner
- **MC1 Uses to master.** Recommend **10 battle uses** (the spike's number), the same for every Core. Alternatives:
  fewer for weak moves and more for strong ones (e.g. 5 / 10 / 15 by power), or a fixed number of battles worn.
- **MC2 Instant teaching.** Recommend **no instant teaching:** Cores only lend and teach through mastery (no
  "USE" that teaches at once). Alternative: USE also teaches at once (as TMs did), so mastery is only for keeping
  the gear slot free.
- **MC3 Progress.** Recommend **progress stays with the Pokémon** for up to 2 Cores at once (one per slot); taking a
  Core off keeps its progress until a third Core is trained. Alternative: one Core in progress at a time (another
  Core starts over).
- **MC4 Reuse.** Recommend Cores are **never used up**: master one, take it off and train the next Pokémon.
- **MC5 Bag pocket.** Recommend the TMs pocket becomes **CORES** (same 56 places).
- **MC6 Icon.** Recommend for now the TM disc icons by type, renamed only. Alternative: a new Core icon (an
  ASSET request: one 24×24 icon recoloured per type).

## Owner answers (D103, 2026-12-16)
- Names only, no numbers: the Bag and shops show "Flamethrower Core", not "TM35 Flamethrower".
- MC1 10 uses; MC2 no instant teaching; MC4 never used up, one wearer per Core; MC5 pocket CORES.
- MC3 like FF9: progress belongs to the Pokémon and is never lost when the Core comes off, as far as memory
  allows. FF9 keeps every ability's progress per character forever; 50 Cores × 4 bits for every Pokémon in the
  PC does not fit (about 8 KB), so the build keeps progress for the **last 4 Cores each Pokémon trained**
  (a fifth Core replaces the oldest unfinished one) plus a mastered bit for every Core. The number is set by the
  measured free space and reported with the build.
- MC6: new icon from the owner's image tool (prompt given in chat); TM discs stand in until it arrives.

## Acceptance criteria
- [ ] Every TM item is "<Move> Core"; no "TM" in item names, the Bag, shops, item balls or NPC text that names them.
- [ ] A compatible Pokémon wearing a Core has its move in battle; an incompatible one cannot wear it (refused with
      a message) or gets nothing (per MC answers).
- [ ] Battle uses add progress; at the threshold the move is mastered at battle end by the F050 rules; the summary
      or gear panel shows progress (e.g. "Flamethrower 6/10").
- [ ] Mastered moves stay after the Core is removed, through the PC, evolution and save/reload.
- [ ] Old saves: TM items become Cores in place (same ids); no data lost.

## Technical approach and risks
- Items: rename the TM table entries, Bag pocket name, shop and item-ball text; Core give/equip goes through F054
  (a Core counts as a held item; a slot-2 Core works the same).
- Borrowing: the F051 spike's battle-list hook (`ascension_moves.c`), reading both gear slots for Cores.
- Storage (per Pokémon, so it survives the PC): mastered bits for 50 Cores (50 bits) + training records
  (MC3: 2 × (Core index 6 + uses 4–5 bits)) ≈ 72 bits → 12 bytes per `BoxPokemon`, paid from the 10th box's bytes
  F053 reserved (`ascRetiredBox`, 3,360 B; 270 × 12 = 3,240 B) or by growing `BoxPokemon`. Final layout measured
  with `sizeof` before building; a new-game or migration call goes to the owner if it does not fit.
- Risk: off-tree mastered moves past the 32-place list need F046's step-aside (exists); AI time grows with list size
  (D096-1, accepted for now).

## Automated tests and regression
New `test/ascension/move_cores.c`: borrow only while worn and compatible; progress per use; mastery at the threshold
(on-tree jump, off-tree join); progress kept through unequip, PC and evolution; slot-2 Core; mastered move kept after
removal. Port `gear_spike.c` cases. Full `./scripts/test.sh`.

## Manual playtest
Gym 7 checkpoint gives a Core worn on the lead; Battle Lab scenario to be added with the build.

## Resource budgets and save compatibility
See Technical approach; a SAVE_COMPATIBILITY row with exact sizes at build time.

## Rollback
Revert the PR; item ids are unchanged, so old builds read Cores as TMs again (mastery data ignored).

## As built
- Items: the 50 TMs keep their ids and are named "<Move> Core"; the pocket is CORES; the Bag shows names only and
  offers GIVE/CANCEL (no USE, so nothing teaches at once); shops sell one at a time; NPC text in about 20 maps says
  Core. HMs are unchanged (F052).
- Borrowing: `Ascension_BuildTalentList` adds the move of a Core in gear slot 1 or 2 when the species can learn it
  (sources `ASC_CORE_SOURCE_WORN` + slot), after the tree's own moves, so a move it already has keeps its place.
  An incompatible Pokémon can wear the Core but gets nothing; the gear panel says CAN'T USE.
- Progress (`src/ascension_cores.c`): every battle use of the lent move adds one use for that Pokémon. Table keyed by
  personality in PokemonStorage (see SAVE_COMPATIBILITY): last 4 Cores in training each (a fifth replaces the
  oldest) and a mastered bit for every Core. Progress survives taking the Core off, the PC, evolution and saving.
- Mastery at battle end (10 uses): an on-tree move is taught by the F050 rules (`Ascension_TeachMove`; JUMPED or
  ALREADY_KNOWN count); an off-tree move sets the mastered bit and stays on the list (no join limit).
- Party GEAR panel: a Core row shows "N/10 USES", "MASTERED" or "CAN'T USE" in place of the slot label, the move
  name below. Battle Lab accepts Cores as held items.
- Evolution: a Core mastered off the old tree whose move is on the new tree is taught by the F050 rules
  (`AscCore_OnEvolve`: the branch jumps to it, e.g. Abra's Psychic on Kadabra). As for a TM, a branch already
  grown past it to its upgrade (Abra's Reflect) or a fork taken the other way (Pichu's Protect) does not take it,
  and the move is then off the list; provisional, for the owner.
- Storage layout: the first 210 entries use the old 10th box's bytes, the other 68 go after `fusions`, so
  fields saved before F055 keep their offsets.
- Removed: the F051 spike's borrow/training code and `ascTraining` fields (the two tutor tests remain).

## Follow-up (D104, branch `claude/f055b-cores-followup`)
- Grown past: `Ascension_TreeHasPassed` (the GROWN_PAST / OTHER_PATH test of `Ascension_TeachMove`, read
  only) stops a worn Core lending a move the tree passed; the panel says OUTGROWN; uses do not count.
- Mastery at the filling use: `AscCore_CountUse` masters the Core when it reaches 10 (tree rules as before)
  and returns the move; `Ascension_CountMoveUse` keeps it per party slot; a new move-end step
  (`MOVEEND_ASC_CORE_MASTERED`, before `MOVEEND_CLEAR_BITS`) prints "X has mastered Y!" with the level-up
  fanfare. Battle end still retries a full Core the tree refused when it filled.
- Icon: `graphics/items/icons/move_core.png` (owner art at 24×24) and `move_core_<type>.pal` (gem by type);
  `GetItemIconPic` / `GetItemIconPalette` use them for Cores; HMs keep the disc.
- Progress (D105, option C): one Core in training per Pokémon (`ASC_CORE_RECORDS` 1, `AscCore_Training`);
  kept off and on, in the PC and through saves; replaced at the first battle use of another Core; the give
  message warns. Supersedes "last 4 Cores".
- Bag list (owner, same day): the CORES list shows only the move name (`GetItemNameFromPocket`).
- Tests: `move_cores.c` (filling use, grown past), `move_cores_battle.c` (message in battle).

## Evidence and acceptance
- Build: `./scripts/build.sh` ok.
- Tests: `test/ascension/move_cores.c` 12/12, `test/save.c` 4/4, `test/ascension/gear_spike.c` 2/2,
  `test/ascension/gear.c` 18/18; full suite 5,751 passed, 0 failed (after the Codex fixes).
- Headless (gbashot, Gym 7 checkpoint): Bag CORES pocket lists "Bulk Up Core", "Earthquake Core"… with no numbers;
  A on a Core offers GIVE/CANCEL only; the party GEAR panel shows the lead's Ice Beam Core as "0/10 USES / Ice Beam".
- Battle Lab: LAB-026 (see BATTLE_LAB_SCENARIOS.md).
- Provisional for the owner: the labels USES/MASTERED/CAN'T USE, 4 Cores in training per Pokémon, TM disc icons
  until the new icon sheet (MC6), the rewritten NPC lines, the Gym 7 checkpoint's Ice Beam Core and Earthquake Core.
