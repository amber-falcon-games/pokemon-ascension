# F031 — Permanent Megas and alternate evolution branches
Status: BUILT (dev builds, behind `ASCENSION_MOVE_LIST`); owner playtest at 0.6.0

> **Superseded in part by D059 (2026-12-01):** the player's temporary in-battle Mega returns, a successful Mega attunes that Pokémon, and only an attuned Pokémon Mega Evolves permanently on a level-up holding its stone; the stone picks X or Y. To be built in F039. Existing permanent Megas stay.
Dependencies: F029, F030
Owner decision IDs: D041-4, D041-5, D042-2
Branch / commit: `feature/F027-role-progression` (0.6.0)

## Objective and scope
1. **Megas** (D042-2, replacing D041-4's bag use and Lv 50): "requiring the pokemon to be holding the stone when levelling up, that triggers the evo and consumes the stone."
   - A Pokémon holding its Mega Stone Mega Evolves when it levels up, at any level. This works after battle, by Rare Candy, and mid-battle (the F029 sequence).
   - The stone is used up, and isn't handed back after battle. A Mega Stone is an ordinary held item again; it can't be used from the bag.
   - **Two Megas (Charizard, Mewtwo):** the leading role picks the form that suits it, whichever of the pair's stones is used:
     - Defence: the bulkier form (HP + Def + Sp. Def).
     - Assault: the stronger best attack + Speed.
     - Tactics: the higher Speed + Sp. Def.
     - No lean yet: the stone's own form.
     - Charizard: Defence picks X; Assault and Tactics pick Y.
   - **Permanent:** a Mega never reverts, after battle or on fainting. The player's temporary in-battle Mega Evolution is turned off; opponents keep theirs. A Mega has no further evolutions, so it closes the other branches.
2. **Alternate evolutions** (D041-5): upstream's methods stay as they are for now. "These should match anime lore, but new evos may have different approaches." Role-driven variants come with new species or forms later.

## Technical approach
- `GetEvolutionTargetSpecies` (level-up modes, move library on): a held Mega Stone gives `Ascension_MegaTargetForStone`'s form, and `DO_EVO` clears the held item. The evolution scene carries talents over (`Ascension_OnEvolve`).
- Mid-battle, `BS_AscEvolveApply` clears the stone from the party and the battler, and from the after-battle item restore (`GetLostItemState`).
- `GetFormChangeTargetSpecies_Internal`: no FAINT or END_BATTLE revert for Mega species. `CanMegaEvolve`: FALSE for the player's side.

## Tests
`test/ascension/megas.c`:
- Any level.
- Holding the stone at a level-up: the Mega, with the stone used up only by `DO_EVO`. Without the stone, nothing; Ivysaur holding Venusaurite still evolves into Venusaur. Classic mode: no change.
- `battle_evolution.c`: Venusaur holding Venusaurite levels up mid-battle, Mega Evolves, and has no item after the battle.
- Charizard's role pick, both ways, plus the no-lean default.
- Venusaur.
- A wrong stone.
- No revert, and classic mode still reverting.

## Rollback
Revert. Classic mode is unchanged.
