# F044 — Mega Rapidash and Solarush
Status: IN PROGRESS (spec written before implementation, 2026-12-11)
Dependencies: F039 (temporary Mega, attunement, stabilisation, D059), F015/F027 (talent trees, abilities), F029 (mid-battle evolution), F037 (dev give tools), F011 (Lab scenario files), F042 (custom species pattern, `evolves_from`)
Owner decision IDs: D089 (design), D059 (Megas), D090 (implementation choices and provisional tuning, this spec)
Branch / commit: `claude/busy-fermat-3myo2e` (from `main` 32139500)

## Objective and scope
Two additions to the Rapidash family (D089).

### 1. Mega Rapidash and Rapidashite
- **Species:** `SPECIES_RAPIDASH_MEGA` = 1574 (custom slot after Omniyena), a form of Kantonian Rapidash (`isMegaEvolution`), Fire/Flying. Galarian Rapidash has no Mega.
- **Stone:** `ITEM_RAPIDASHITE` = 878 (appended after the last item), a Mega Stone (`HOLD_EFFECT_MEGA_STONE`). Form change: `FORM_CHANGE_BATTLE_MEGA_EVOLUTION_ITEM` Rapidash → Mega Rapidash with Rapidashite; Mega Rapidash reverts on faint and at the end of battle.
- **Flow:** entirely F039's, which is species-generic (`MegaFormForStone` reads the form-change table): temporary Mega in battle with the Mega Bracelet, attunement on a real Mega Evolution (never in the Lab, never by equipping), permanent stabilisation at the next level-up holding the stone, Lv 100 stabilisation at the end of the battle it Mega Evolved in. Equipping the stone alone never evolves (tested).
- **Provisional (owner review):** base stats 65 HP / 130 Atk / 80 Def / 100 SpA / 90 SpD / 135 Spe (600; Rapidash 500 + 100). Ability **Aerilate** (Normal moves become Flying, ×1.2: Rapidash's Normal line, Stomp/Take Down/Quick Attack, becomes Pegasus attacks). Learnsets: Rapidash's (as every Mega); talent tree: Rapidash's, with the Poison Physical slot (Poison Jab) replaced by a Flying Physical line (Aerial Ace 1 → Brave Bird 50, D090).
- **Rapidashite placement:** not placed in the campaign; dev give-kit only (F037 Mega kit lists it automatically). Proposal for the owner in D090 (Ponyta/Rapidash are not obtainable in Hoenn yet, see Open questions).

### 2. Solarush and Spark Kindler
- **Species:** `SPECIES_SOLARUSH` = 1575, Fire/Electric, National Pokédex No. 1027 (after Omniyena). Not in the Hoenn Pokédex (as F042).
- **Provisional (owner review):** base stats 75 HP / 110 Atk / 75 Def / 100 SpA / 75 SpD / 115 Spe (550). All three ability slots Spark Kindler. Field egg group, 50% female, Medium Fast. Category "Sunbolt", 1.9 m, 105.0 kg.
- **Evolution:** Kantonian Rapidash and Zebstrika each get `EVO_LEVEL 50` → Solarush with a new condition `IF_ASC_SPARK_KINDLER` (the Pokémon carries inherited Spark Kindler). Runs through upstream's level-up check: every level-up at 50+, Rare Candy, B cancels and retries on the next level-up, mid-battle (F029).
  - If the same Rapidash also holds an attuned Rapidashite, the Mega check runs first (F039 code order): the stone wins. Remove the stone to evolve into Solarush.
- **Hybrid eligibility** is one saved bit per Pokémon, `MON_DATA_ASC_SPARK_KINDLER` (the spare header bit `unused_1E`, now `ascSparkKindler`). Only the Day Care cross sets it. Nothing else writes it: ability items (Ability Capsule/Patch) change the slot number only and refuse to work on a Spark Kindler Pokémon; battle ability changes (Skill Swap, Role Play, Trace, Entrainment, Gastro Acid…) change the battle copy only. Spark Kindler cannot be copied, swapped or traced, so no other Pokémon gets it in battle either.
- **Ability resolution:** `GetMonAbility` returns `ABILITY_SPARK_KINDLER` for a Pokémon with the bit whose species is Ponyta, Rapidash, Blitzle, Zebstrika or Solarush, ahead of talent ability nodes and slots. A temporary Mega Rapidash uses the Mega's ability in battle (upstream sets it on Mega Evolution) and is Spark Kindler again after reverting. The summary screen shows it.
- **Day Care:** a Kantonian Rapidash and a Zebstrika of opposite genders are already compatible (both Field). When the egg becomes pending (`TriggerPendingDaycareEgg`, also the debug "Daycare Egg" path) and the pair is Rapidash × Zebstrika in either order, the game rolls 25% once and stores the result in `daycare.offspringPersonality` (unused by upstream since the egg personality moved to egg creation; the Nidoran/Illumise bit 0x8000 is never set by it). Collecting the egg copies the result to the egg and clears it; reloading a save before collecting gives the same result. Offspring species is upstream's rule (the mother's line; Ditto is never in this pair). A Galarian Rapidash, Solarush, or a Spark Kindler parent paired with anything else never passes it on.
- **Egg and hatching:** an eligible Ponyta egg gets **Spark**, an eligible Blitzle egg **Ember**, at egg creation, in both move systems: talent trees (`Ascension_TeachMove`: the move joins its global chain, Electric Physical or Fire Special) and the four classic slots (as an egg move; the oldest move is pushed out when full). The bit and the move are on the egg itself, so they survive collection, PC storage, save/load and hatching (hatching edits the Pokémon in place).
- **Evolution through the lines:** Ponyta → Rapidash at 40 and Blitzle → Zebstrika at 27 are unchanged; the bit is in the Pokémon's data, so it carries through every evolution; a joined chain carries by move (`Ascension_OnEvolve`).
- **Solarush's talent tree** keeps slots from two different pre-evolutions. The checker gains a per-pre-evolution form of `evolves_from` (`{"SPECIES_ZEBSTRIKA": "Normal Physical"}`). Slots (provisional, D090): 0 Fire Special (Ember → Fire Spin 35 → Inferno 45 → Fire Blast 50), 1 Fire Physical (Flame Charge 15 → Flame Wheel 25 → Flare Blitz 55), 2 Electric Special (Shock Wave 11 → Discharge 29 → Thunderbolt 52), 3 Electric Physical (Spark 22 → Wild Charge 35 → Supercell Slam 58), 4 Electric Status (Charge / Thunder Wave), 5 Defense Path (Protect / Endure 17 → Light Screen 34), 6 Normal Physical (Quick Attack → Stomp 25 → Take Down 40), 7 Psychic Status (Agility 20). No ability nodes.
- **Classic learnset (provisional):** evolution move Wild Charge; Lv 1 Ember, Spark, Quick Attack, Tail Whip, Charge, Flame Charge; 52 Thunderbolt, 55 Flare Blitz, 58 Supercell Slam, 62 Fire Blast, 66 Thunder. Teachables: the union of Rapidash's and Zebstrika's.
- **Spark Kindler (`ABILITY_SPARK_KINDLER` = 320):**
  - State per battler: the type that is primed (none, Fire or Electric), in a new EWRAM byte per battler, cleared at battle start and whenever the battler leaves the field (`ClearSetDataOnLeave`: switching, Baton Pass, U-turn, fainting).
  - At move end (`MoveEndClearBits`), once per move use: if the user has Spark Kindler, the move is damaging (not status) and it damaged at least one target (substitutes count; a miss, an immunity or a failure does not), the move's effective type then (`GetBattleMoveType`: weather, -ate abilities, Hidden Power, Tera…) decides: Fire primes Electric, Electric primes Fire. Any other type leaves the state as it is.
  - Damage: a damaging move whose effective type is the primed type deals ×1.3 (a final modifier in `GetOtherModifiers`, on every hit of a multi-hit move: one boost per move use, and the hit that lands then re-primes the reverse type at move end). A missed boosted move keeps the prime.
  - Energy: the cost comes from the move's own power, so the bonus costs nothing (tested).
  - The AI's damage estimates use the same calculation, so it sees the bonus.

### 3. Graphics (placeholders until the owner's sheets)
- Mega Rapidash: front, back and palettes are Rapidash's recoloured (ivory, blue flame tips); icon Rapidash's. **PLACEHOLDER.**
- Solarush: front, back, palettes recoloured from Zebstrika (ivory, charcoal stripes, gold), icon and overworld Zebstrika's, footprint Zebstrika's. **PLACEHOLDER.**
- Rapidashite: Charizardite X's icon with a recoloured palette. **PLACEHOLDER.**
- Prompts for the owner's ChatGPT sheets are in PROJECT_STATUS (asset request a054).

### 4. Testing aids
- Lab scenario field `"ability": "spark_kindler"` sets the bit (only on the five eligible species).
- Dev give menu: **Solarush kit…** (R+START → Give X…): Rapidash ♀ + Zebstrika ♂ Lv 50; Zebstrika ♀ + Rapidash ♂ Lv 50; Spark Kindler Rapidash Lv 49 + Spark Kindler Zebstrika Lv 49 with Rare Candies; Mega Bracelet + Rapidashite + Rapidash Lv 99.

## Explicit exclusions
- Campaign placement of Rapidashite, Ponyta/Rapidash and Blitzle/Zebstrika encounters (open question for the owner).
- New cries (Mega Rapidash: Rapidash's; Solarush: Zebstrika's).
- AI strategy that plans around the prime (the AI only sees the damage).
- Wild or trainer Solarush.

## Acceptance criteria
- [ ] Mega Rapidash: holding Rapidashite with the Mega Bracelet, Rapidash Mega Evolves in battle (Fire/Flying, Aerilate) and reverts after; it is attuned; it stabilises at its next level-up holding the stone; Lv 100 stabilises at that battle's end; holding the stone without attunement never evolves; a Lab Mega never attunes; Galarian Rapidash has no Mega.
- [ ] Day Care: Rapidash × Zebstrika in both parent orders gives Ponyta or Blitzle by the mother's line; the roll is 25%, once per egg, stored when pending and kept through save/load, collection, storage and hatching; other pairs (Rapidash × Rapidash, Zebstrika × Zebstrika, Galarian Rapidash × Zebstrika, Solarush or Ditto pairs, a Spark Kindler parent with anything else) never set it.
- [ ] Eligible Ponyta hatches with Spark, eligible Blitzle with Ember (talent list and classic slots); ineligible eggs do not.
- [ ] Ponyta → Rapidash (40), Blitzle → Zebstrika (27) unchanged; the bit and the move carry through; an eligible Rapidash/Zebstrika evolves into Solarush on level-up at 50+, not at 49; an ineligible one never does; Solarush keeps Spark Kindler.
- [ ] Ability Capsule/Patch and battle ability changes never grant eligibility; Spark Kindler cannot be copied or swapped.
- [ ] Spark Kindler: Fire then Electric ×1.3; Electric then Fire ×1.3; the boosted move re-primes; status moves and misses do not prime; switching clears; effective type decides; multi-hit counts once; energy cost unchanged.
- [ ] Builds (dev, release); full test suite; talent tree and Lab scenario checks.
- [ ] Owner playtest of the Lab scenarios and the Day Care routes; owner review of the provisional numbers; owner art.

## Technical approach and risks
- Data: `include/constants/{species,pokedex,items,abilities,pokemon}.h`, `src/data/pokemon/species_info/gen_1_families.h`, form tables, `src/data/items.h`, `src/data/abilities.h`, `src/data/graphics/{pokemon,items}.h`, learnsets, `all_learnables.json`, `data/ascension/talent_trees.json`.
- Logic: `src/ascension_solarush.c` (eligibility, Day Care roll, egg move, Spark Kindler state), hooks in `daycare.c`, `pokemon.c` (`GetMonAbility`, evolution condition, MON_DATA), `battle_util.c` (damage), `battle_move_resolution.c` (move end), `battle_main.c` (leave, battle start), `party_menu.c` (ability items), `pokemon_summary_screen.c`.
- Risk: `unused_1E` sits in the unencrypted header next to `hpLost`; only bit-field access touches it (checked: no code writes the whole word).
- Risk: an evolution with two pre-evolutions (first in the project); `GetEggSpecies` walks back to the first species that evolves into it, which only matters if a Solarush is a Day Care parent (its egg is then Ponyta, from Rapidash's earlier species id; no Spark Kindler). Tested.
- Risk: `offspringPersonality` reuse; an old save may hold a stale value from vanilla code paths. Only values with the F044 marker byte are read.

## Automated tests and regression
- `test/ascension/solarush.c`: species data; the bit (get/set, boxing, hatching); `GetMonAbility`; Ability Capsule refusal; Day Care roll (both orders, persisted value, ineligible pairs); egg moves (both systems); evolution boundary 49/50 for both pre-evolutions, ineligible no-evolution, Ponyta/Blitzle levels unchanged; Spark Kindler battle tests (prime both ways, chain, status move, miss, switch reset, effective type via Weather Ball/-ate, multi-hit, Skill Swap blocked, energy unchanged).
- `test/ascension/mega_rapidash.c` (or in `megas.c`): Mega Evolution in battle and revert, attunement, stabilisation at level-up, Lv 100, stone-only refusal, Galarian Rapidash no Mega.
- `tools/ascension/talent_trees.py check`, `test/ascension/test_talent_trees.py`, `lab_scenario.py check`, `test/ascension/test_lab_scenario.py`, full `./scripts/test.sh`, dev and release builds.

## Manual playtest
Filled in with the build (LAB-022, LAB-023, Day Care routes): see PROJECT_STATUS (playtest a055) and `docs/BATTLE_LAB_SCENARIOS.md`.

## Resource budgets and save compatibility
- Species 1574, 1575 and item 878 and ability 320 are new ids after every existing one; nothing moves. National Pokédex 1026 → 1027 (flag arrays hold 1032).
- One header bit per Pokémon (`unused_1E`); `daycare.offspringPersonality` reused (was written by nothing). No save-structure size change; no migration. Old saves: every Pokémon reads as not eligible; a pending egg from an old save reads as not rolled and rolls on collection.
- Lab block unchanged in size (29 slots; 18 used after this).

## Rollback
Revert the branch. A save that holds a Solarush or Mega Rapidash, or a Rapidashite, would read them as invalid after a rollback; the eligibility bit returns to being unused.

## Evidence and acceptance
To be filled with actual commands and results.

## Open questions for the owner (D090)
1. Base stats, Mega ability, learnsets and talent trees above (all provisional).
2. Where players meet Ponyta/Rapidash and Blitzle/Zebstrika in Hoenn (none today) and where Rapidashite goes (proposal: after Wallace's HM, like the other Kanto stones; e.g. Mt. Chimney's summit or the Fiery Path's far end).
3. Art: owner's sheets for Mega Rapidash, Solarush and the Rapidashite icon.
