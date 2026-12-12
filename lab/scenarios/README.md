# Battle Lab scenario files

One JSON file per scenario (F011, decision D022). `./scripts/play.sh --lab` loads all of them into
a separate Lab ROM (`build/pokemon-ascension-lab.gba`, with its own save file) and opens the
Battle Lab; `./scripts/play.sh --scenario LAB-009` does the same and opens with that scenario.
In the Lab, **Scenario** lists the built-in LAB-001 and every file here. Nothing is stored in a
save. Check files with `python3 tools/ascension/lab_scenario.py check lab/scenarios/*.json`.
Up to 29 files fit (the block was 4 KB and 14 files until F042).

```json
{
  "id": "LAB-009",                       // up to 7 characters, unique
  "name": "Six-member trainer",          // up to 23 characters, shown in the Lab
  "rules": {
    "format": "trainer_single",          // trainer_single | trainer_double | wild_single
    "weather": "none",                   // none | rain | sun | sand | hail | snow
    "terrain": "none",                   // none | electric | grassy | misty | psychic
    "ai": "scenario",                    // scenario (basic trainer) | smart | random
    "seed": null,                        // null = random, or 0-65535 for a repeatable run
    "moves": "set",                      // set (the moves below) | tree (talent-tree battle list, F015)
    "growth": "fresh",                   // fresh | level (both teams grown as if played to their levels, D042)
    "quest": "none"                      // none | shrine | boss: Iron Valiant encounter rules (F035, D077; LAB-018, LAB-019)
  },
  "player":   [ { ... up to 6 Pokémon ... } ],
  "opponent": [ { ... up to 6 Pokémon ... } ]
}
```

Each Pokémon (only `species` is required):

| Field | Default | Example |
|---|---|---|
| `species` | — | `"SWAMPERT"` (constant name without `SPECIES_`; forms as in the game, e.g. `"ROTOM_WASH"`) |
| `level` | 50 | 1–100 |
| `moves` | level-up moves | up to 4, e.g. `["WATERFALL", "ICE_BEAM"]`. Ignored with `"moves": "tree"` in the rules, where each Pokémon uses its talent tree at its level (default branch choices) |
| `talent` | none | F048 (talent editor playtests): `{"choices": [0-3 per branch], "affinity": {"Assault": 0-255, "Defense": 0-255, "Tactics": 0-255}, "mastery": [0-7 per branch]}`. The Pokémon's battle list then comes from its tree with these branch choices, role points and pips. Not with `moves` |
| `item` | none | `"LEFTOVERS"` |
| `ability` | 1 | `1`, `2`, `"hidden"`, or `"spark_kindler"` (F044: the inherited Rapidash × Zebstrika bit; Ponyta, Rapidash, Blitzle and Zebstrika only) |
| `nature` | Hardy | `"ADAMANT"` |
| `ivs` | 31 | 0–31 (all six stats) |
| `hp` | 100 | starting HP %, 1–100 |
| `status` | none | none, poison, toxic, burn, paralysis, sleep, freeze |
| `battle` | true | false = listed but not sent into battle |

JSON has no comments: the `//` notes above are for this page only.
