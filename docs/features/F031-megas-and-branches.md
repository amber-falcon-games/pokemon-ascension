# F031 — Permanent Megas and alternate evolution branches
Status: BUILT (dev builds, behind `ASCENSION_MOVE_LIST`); owner playtest at 0.6.0
Dependencies: F029, F030
Owner decision IDs: D041-4, D041-5
Branch / commit: `feature/F027-role-progression` (0.6.0)

## Objective and scope
1. **Megas** (D041-4: "mega stones act like elemental stones"):
   - A Mega Stone is used from the bag on a Pokémon, like an evolution stone, and the regular evolution scene plays.
   - It needs Lv 50+ and the matching species. Under 50 it says "It needs to reach Lv. 50 first."; otherwise it has no effect. The stone is used up.
   - **Two Megas (Charizard, Mewtwo):** the leading role picks the form that suits it, whichever of the pair's stones is used:
     - Defence: the bulkier form (HP + Def + Sp. Def).
     - Assault: the stronger best attack + Speed.
     - Tactics: the higher Speed + Sp. Def.
     - No lean yet: the stone's own form.
     - Charizard: Defence picks X; Assault and Tactics pick Y.
   - **Permanent:** a Mega never reverts, after battle or on fainting. The player's temporary in-battle Mega Evolution is turned off; opponents keep theirs. A Mega has no further evolutions, so it closes the other branches.
2. **Alternate evolutions** (D041-5): upstream's methods stay as they are for now. "These should match anime lore, but new evos may have different approaches." Role-driven variants come with new species or forms later.

## Technical approach
- `GetItemFieldFunc` returns `ItemUseOutOfBattle_AscMegaStone` for Mega Stones (move library on). `ItemUseCB_AscMegaStone` checks `Ascension_MegaTargetForStone`, uses up the stone and calls `BeginEvolutionScene`. The scene already carries talents over (`Ascension_OnEvolve`).
- `GetFormChangeTargetSpecies_Internal`: no FAINT or END_BATTLE revert for Mega species. `CanMegaEvolve`: FALSE for the player's side.

## Tests
`test/ascension/megas.c`:
- The level gate.
- Charizard's role pick, both ways, plus the no-lean default.
- Venusaur.
- A wrong stone.
- No revert, and classic mode still reverting.

## Rollback
Revert. Classic mode is unchanged.
