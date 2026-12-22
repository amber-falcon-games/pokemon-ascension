# F072 — Taught move chains grow only into learnable moves
Status: BUILT (PR pending)
Dependencies: F046 (TM step-aside and global chains), F071 (no roles)
Owner decision IDs: none new (owner playtest, 2026-12-22: Ponyta and Rapidash get odd moves at Lv 48–50)
Branch / commit: `claude/chain-learnable` from `claude/remove-roles`

## Objective and scope
A move taught off the Pokémon's own tree (a TM, tutor or Core) joins the global chain of its type and category and grows by level (F046). The chain is shared by every Pokémon, so it grew into moves the Pokémon cannot learn: a Ponyta or Rapidash taught a Normal physical TM got Thrash and Explosion at Lv 48, Double-Edge at 49 and Egg Bomb at 50.

Now a joined chain grows only into moves the Pokémon can learn: its level-up learnset, TMs and tutors (`ChainMoveLearnable`). The summary's "Next: ??? at Lv. N" names the level of the next move it can learn, or "Fully grown." when there is none. Growth messages, the battle list, "knows the move or a line upgrade" and Core checks all use the same rule. After an evolution the new species' learnset decides.

## Explicit exclusions
Egg moves do not count as learnable for chain growth (they come only from breeding). The chains themselves are unchanged.

## Acceptance criteria
- [x] Ponyta Lv 48 taught Facade has Body Slam, not Thrash or Explosion (test).
- [x] Rapidash Lv 50 taught Facade has Double-Edge, not Egg Bomb or Explosion (test).
- [ ] Owner playtest.

## Technical approach and risks
`GlobalChainIndex(species, chain, pos, level)` replaces the walk to the furthest reached move and skips unlearnable moves; `GlobalChainMove` and `GlobalChainNext` use it. Cost: a learnset and teachable-list scan per chain step up to the Pokémon's level, only for Pokémon with a joined chain. Risk: a Pokémon in a save whose chain had grown into an unlearnable move now shows the furthest learnable one instead (it is not stored; nothing to migrate).

## Automated tests and regression
`test/ascension/chain_learnable.c`; the full suite.

## Manual playtest
1. Give a Ponyta or Rapidash (debug Give) at Lv 47, teach it a Normal physical TM it can learn (Facade).
2. Rare Candy to 48, 49, 50: the taught move grows only into Body Slam and Double-Edge, never Thrash, Explosion or Egg Bomb.
3. Summary → the move: "Next: ??? at" shows the next level where it grows, or "Fully grown.".

## Resource budgets and save compatibility
No save change: the join stores the chain and the taught move's place, and the current move is worked out from the level.

## Rollback
Revert the PR.

## Evidence and acceptance
See the PR.
