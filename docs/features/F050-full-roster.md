# F050 — Full talent roster and direct-grant rules
Status: BUILT, awaiting owner playtest
Dependencies: F015/F027 (talent trees, gates), F046 (TM steps aside), F048 (talent editor), F049 (32-branch talent block)
Owner decision IDs: D096 owner clarification (2026-12-13), D098 (engineering choices made here)
Branch / commit: `claude/nice-pascal-w0z549`

## Objective and scope
Owner, 2026-12-13: "Prebuild the moves into the talent trees first, so at least all moves are
accessible as base Emerald (i.e. via TMs, etc)", per [move acquisition](../design/talent-trees/move-acquisition.md)
("Confirmed rules for the current acquisition system" and "Full-roster build").

Two parts, both on the current acquisition routes (TMs, HMs, tutors, eggs as they are today):

**A. Runtime: direct grants** (a TM, HM, tutor or inherited egg move that lands on a later node).
1. The branch jumps to the granted node: it becomes the branch's active move, replacing the earlier
   active move if there was one; earlier nodes on that branch are closed from then on.
2. The grant commits the fork on its path: the branch's choice becomes the granted option (the
   runtime keeps one choice per branch, so there is only ever one fork on a path).
3. **Learned vs skipped:** a move reached before the grant still counts as learned for requirements;
   a node the grant jumped over does not. Unrelated branches are unchanged.
4. **Refusals, with the reason and nothing used up:** already the active move ("already knows"),
   behind the active node ("has already grown past"), or on a fork option the branch did not take
   (new: "took the other path at <fork move>"). Before this, a TM for the untaken option's later node
   reopened the closed path.
5. A move with no place on the Pokémon's tree still uses the existing off-tree route (D027-2: join the
   global chain, at most 2). Every TM/HM/tutor/egg move of every species is on some global chain
   (checked: 0 missing).
6. **Tutors** use the talent rules (found: in talent mode the tutor wrote the move into the old 4-slot
   cache, which the next battle overwrote, so tutor moves were lost).
7. **Egg moves:** when an egg actually inherits an egg move (unchanged eligibility and inheritance),
   the hatchling starts with it by the same grant: on its tree it starts at that node (skipping and
   committing as above); otherwise it joins the global chain like a TM. Found: inherited egg moves were
   written into the 4-slot cache and lost the same way.
8. HM field use stays independent of the battle tree (D080's per-Pokémon HM bits): a grant, a later
   jump or evolving never clears it.

**B. Full roster** with the F048 editor, schema and compiler.
1. Every in-scope species and form (1,234: regional forms, split evolutions, Megas; cosmetic forms
   follow their base) keeps a mapping. Hand-authored mappings (Charmander and Pikachu families, and any
   the owner saved) are not changed.
2. Every level-up move is on the tree, or teach-only (it has a TM/HM/tutor/egg route), or excluded with
   a reason. Before: 1,790 level-up moves of 1,234 species were in no tree and had no other route.
3. Placement, on top of the imported game trees (the fallback): a damaging move joins the end of the
   species' branch of the same type and category when it comes at or after that branch's last level
   (a meaningful upgrade); otherwise, and for every status move, it gets its own branch, so a build can
   keep it alongside others. New branches go after the existing ones; evolutions carry their
   pre-evolution's branches in order (the slot rule).
4. Every TM, HM, tutor and egg move not on a species' tree is **source-only**: taught through its
   existing route (D027-2 global chain). This is the explicit default; the report lists the counts per
   species and source.
5. Exception report: trees the runtime cannot represent (a fork after a fork, more than 6 nodes, more
   than 32 branches), forks that can never open, validation errors and warnings, species over the
   16-branch design target, and ambiguous placements for owner review.

## Explicit exclusions
- D096-3's new branch rooted at a taught off-tree move, and teach-only nodes on trees: not built (the
  owner's direction keeps the existing off-tree route for the baseline).
- Gear, field items, tutor requirements: the separate spike (F051).
- No change to egg eligibility, inheritance, TM/HM compatibility, the 2-join limit or tutor locations.
- No hand review of the 1,222 imported mappings: placements are generated and listed for review.

## Acceptance criteria
- [ ] Teaching TM Flamethrower to a Charmander that knows Ember: Flamethrower replaces Ember on the Ember
      branch; Ember still counts as learned for a requirement; Fire Fang (jumped over) does not.
- [ ] Teaching it to a Charmander before Ember: Ember and Fire Fang are skipped and locked, neither counts.
- [ ] A grant behind the active node, of the active move, or on the untaken fork option is refused with
      its reason and the TM is not used up.
- [ ] An egg that inherits a move on a fork option hatches on that option with the fork committed.
- [ ] Evolving after a direct grant keeps the granted move and the skipped/learned distinction.
- [ ] HM field use: a Pokémon taught Cut can still Cut after its tree moves past Cut.
- [ ] A move tutor teaches through the talent tree and the move stays after a battle.
- [ ] Every in-scope species: every level-up move on the tree, teach-only or excluded with a reason;
      `talent_trees.py check` 0 errors; build ok; full test suite passes.
- [ ] Coverage and exception report committed.

## Technical approach and risks
- Skipped moves: per species, the compiler lists the moves its requirements name (`trackedMoves`, at
  most 10). Ten spare bits (`talentChoicesB/C/D`, unused since F049) hold "skipped" per tracked move. A
  jump sets the bit for each tracked move on a node it jumps over; a requirement ignores a skipped node.
  Evolving remaps the bits by move. Cost: 0 bytes (no save growth). Risk: more than 10 tracked moves in
  one species is a compile error (none today).
- Closed path: the branch's fork node is known from the tree; a grant to a later node on another option
  after the branch reached or passed the fork is refused.
- Roster generation is a script over the editor model (`tools/ascension/talent_editor/roster.py`),
  deterministic, idempotent, reporting to `docs/reports/F050-roster.md` and `data/ascension/roster_report.json`.
- Risk: generated status-move branches raise branch counts (worst case 19, most under 16) and the
  smart-doubles AI time (D096 note: accepted for now).

## Automated tests and regression
- `test/ascension/direct_grant.c`: the criteria above with Charmander's tree and a test tree.
- `test/ascension/test_talent_editor.py`: roster generator (idempotent, no hand mapping changed, every
  level-up move accounted, game check passes).
- Full `./scripts/test.sh`, `./scripts/build.sh`, `talent_trees.py check`.

## Manual playtest
Dev ROM (`./scripts/build.sh`, then `./scripts/play.sh`). R+START → Give X… → **Talent grant kit**:
Charmander Lv 10 (Ember learned at Lv 4), Charmander Lv 2 (no Ember), a Charmander Egg that inherited
Flare Blitz, TM Flamethrower ×3, Rare Candy ×30.
1. Bag → TM Flamethrower → the Lv 10 Charmander: "jumped ahead on its talent tree to Flamethrower";
   Summary → TALENTS: the Ember branch shows Flamethrower; the TM count drops by one.
2. Teach it again: "already knows"; the count is unchanged.
3. Teach it to the Lv 2 Charmander: its Ember branch shows Flamethrower; Ember never appears, also
   after Rare Candies past Lv 4.
4. Hatch the Egg (walk, or put it first and use the debug hatch): Summary → TALENTS: the Ember branch
   shows Flare Blitz at Lv 1; a TM Flamethrower is refused ("has already grown past"); at Lv 40 no
   fork prompt for Inferno appears (the fork is committed).
5. Rare Candy the Lv 10 Charmander to Charmeleon (Lv 16): Flamethrower is still its Ember-branch move.
6. Fight one battle with each Charmander: Flamethrower is in the move list, and still there after.
7. HM progression on a normal campaign save: Cut, Surf, Strength, Rock Smash, Flash, Waterfall, Dive
   still work with a Pokémon taught the HM, after it levels up.

## Resource budgets and save compatibility
No save growth (10 spare bits). Generated trees change branch order for some evolutions (new branches
follow the pre-evolution's): a save from before F050 may show the wrong progress on those species'
branches; D096-2 (new game) applies. ROM grows by the larger tree tables (measured in evidence).

## Rollback
Revert the F050 commits: the runtime rules are self-contained in `ascension_moves.c`/`party_menu.c`/
`daycare.c`, and the roster is data (`talent_editor.json`, `talent_trees.json`, the header).

## Evidence and acceptance
Built on `claude/nice-pascal-w0z549` (2026-12-15).
- `python3 tools/ascension/talent_editor/roster.py --write`: 1,644 moves placed (77 appended as upgrades,
  1,567 new branches), 0 blocked families; a second run places 0 (idempotent). Level-up coverage of the
  in-scope species: 18,503 moves, 18,476 on a tree, 12 teach-only, 15 excluded, 0 unaccounted. Report:
  [F050 roster](../reports/F050-roster.md).
- Exceptions: Agility for Blitzle and Zebstrika (Solarush's hand-mapped slots, D098-6). Branches per
  in-scope species: at most 19; 3 over 16. 81 evolutions' later branches move back a place (D098-6).
  New warnings: 10 "move on two branches" in evolutions that carried a pre-evolution's new branch
  (Machoke, Machamp, Mr. Mime, Galarian Mr. Mime, Mr. Rime, Togekiss); 3 over the design target.
- Hand-authored mappings: byte-for-byte unchanged (checked against the previous commit).
- `python3 tools/ascension/talent_trees.py check`: ok, 1337 species, 0 errors.
- `./scripts/build.sh`: ok, SHA-1 bdc83227e4, ROM 81.67%, EWRAM 90.70%, IWRAM 86.56%.
- `./scripts/test.sh` (full): 5,691 passed, 1 failed, 19 known-failing, 9 expect-failing, 419 to-do
  (516 s). The failure was `tm_step_aside.c` asserting Rufflet's and Braviary's old branch counts (6/7,
  now 7/8: Hone Claws and Superpower); updated, and `./scripts/test.sh test/ascension/tm_step_aside.c`
  8/8 passed. The AI thinking-time test passes with the new trees.
- `test/ascension/direct_grant.c` 8/8; Python tool tests (talent trees 8, editor 18 including 4 roster
  tests, lab scenario 8) pass.
- Not checked in a running ROM: the tutor and relearner screens, the Talent grant kit, a real hatch.
  Those are the manual playtest above.
