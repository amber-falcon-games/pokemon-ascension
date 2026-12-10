# Omniyena

Decision [D084](../DECISIONS.md) records the approved design. Implementation is deferred.

## Evolution

Omniyena is a Dark/Fighting physical counterattacker. Mightyena evolves on level-up at Lv. 36 or higher while it knows Counter or an upgraded move in Counter’s Talent line. Check its current moves, including the Talent move library. An upgrade that replaces Counter still meets the requirement.

Give Mightyena Counter naturally at Lv. 33. This gives players three levels to try the move before the earliest evolution.

## Base stats

The first two forms use Ascension’s [existing species data](../../src/data/pokemon/species_info/gen_3_families.h). Omniyena’s spread keeps Mightyena’s Speed on the initiative timeline and puts most of the gain into Attack and physical bulk. Its lower Special Defense gives opponents a way to pressure it.

| Stat | Poochyena | Mightyena | Omniyena | Change from Mightyena |
| --- | ---: | ---: | ---: | ---: |
| HP | 35 | 70 | 85 | +15 |
| Attack | 55 | 90 | 120 | +30 |
| Defense | 35 | 70 | 100 | +30 |
| Sp. Atk | 30 | 60 | 60 | 0 |
| Sp. Def | 30 | 60 | 65 | +5 |
| Speed | 35 | 70 | 70 | 0 |
| **Total** | **220** | **420** | **500** | **+80** |

## Level-up moves

Poochyena and Mightyena use the [existing learnsets](../../src/data/pokemon/level_up_learnsets/gen_3.h) as their baseline. The Mightyena table marks the Counter addition.

### Poochyena

| Level | Move |
| ---: | --- |
| 1 | Tackle |
| 5 | Howl |
| 9 | Sand Attack |
| 13 | Bite |
| 17 | Odor Sleuth |
| 21 | Roar |
| 25 | Swagger |
| 29 | Scary Face |
| 33 | Take Down |
| 37 | Taunt |
| 41 | Crunch |
| 45 | Thief |

### Mightyena

| Level | Move |
| ---: | --- |
| 1 | Tackle, Howl, Sand Attack, Bite |
| 5 | Howl |
| 9 | Sand Attack |
| 13 | Bite |
| 17 | Odor Sleuth |
| 22 | Roar |
| 27 | Swagger |
| 32 | Scary Face |
| 33 | **Counter (addition)** |
| 37 | Take Down |
| 42 | Taunt |
| 47 | Crunch |
| 52 | Thief |

### Omniyena

| Level | Move | Role |
| --- | --- | --- |
| On evolution (Lv. 36+) | Brick Break | Gives immediate access to a physical Fighting move and breaks screens. |
| 40 | Endure | Survives a predicted heavy hit and sets up Reversal. |
| 42 | Taunt | Preserves Mightyena’s answer to setup and status moves. |
| 47 | Crunch | Gives Bite a natural upgrade and provides reliable Dark damage. |
| 52 | Jaw Lock | Traps both combatants. |
| 56 | Close Combat | Trades defensive stats for a strong Fighting attack. |
| 60 | Reversal | Rewards surviving at low HP and pairs with Endure. |

## Art and Pokédex

Use `Omniyena GBA Sprite Sheet.png` as the visual reference. Omniyena has heavier shoulders and forelegs, a swept-back silver mane, and red cheek markings. The sheet includes front and back battle poses and four directional overworld idle sprites. Validate the sheet before direct GBA import.

> Mightyena that learn to stand their ground against stronger foes sometimes evolve. They wait for the first blow, then strike while their opponent is off balance.
