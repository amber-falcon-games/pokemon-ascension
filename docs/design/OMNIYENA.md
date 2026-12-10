# Omniyena

Decision [D084](../DECISIONS.md) records the approved design. Implemented in [F042](../features/F042-omniyena.md) (choices in D085); the art is a placeholder until the sprite sheet is in the repo.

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

## Abilities

Omniyena keeps Mightyena's ability slots: Intimidate / Inner Focus / Moxie (hidden). Mightyena's second slot (Quick Feet) becomes Inner Focus, so a Pokémon keeps the slot it had when it evolves.

## Level-up moves

The game uses the Gen 9 learnsets ([gen_9.h](../../src/data/pokemon/level_up_learnsets/gen_9.h), `P_LVL_UP_LEARNSETS GEN_LATEST`); the first version of this sheet quoted the Gen 3 tables. Poochyena's is unchanged. Mightyena's adds Counter at Lv. 33. With the Talent move library on (the default), moves come from the talent tree instead; see F042 for Counter's Talent line (the Defense Path).

### Poochyena (unchanged)

| Level | Move |
| ---: | --- |
| 1 | Tackle |
| 4 | Howl |
| 7 | Sand Attack |
| 10 | Bite |
| 13 | Leer |
| 16 | Roar |
| 19 | Swagger |
| 22 | Assurance |
| 25 | Scary Face |
| 28 | Taunt |
| 31 | Crunch |
| 34 | Yawn |
| 36 | Take Down |
| 40 | Sucker Punch |
| 44 | Play Rough |

### Mightyena

| Level | Move |
| ---: | --- |
| On evolution | Snarl |
| 1 | Crunch, Fire Fang, Ice Fang, Thunder Fang, Thief, Sand Attack, Bite, Tackle |
| 13 | Howl, Leer |
| 16 | Roar |
| 20 | Swagger |
| 24 | Assurance |
| 28 | Scary Face |
| 33 | **Counter (addition)** |
| 36 | Taunt |
| 44 | Yawn |
| 48 | Take Down |
| 52 | Sucker Punch |
| 56 | Play Rough |

### Omniyena

Omniyena's classic list is Mightyena's (with Counter at 33) plus these. In the talent tree they are nodes in Mightyena's line slots (F042).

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

Use `Omniyena GBA Sprite Sheet.png` as the visual reference. Omniyena has heavier shoulders and forelegs, a swept-back silver mane, and red cheek markings. The sheet includes front and back battle poses and four directional overworld idle sprites. Validate the sheet before direct GBA import. The sheet was not available to the implementing session: the game uses a placeholder (Mightyena's art recoloured: silver mane, charcoal body, red markings) until the sheet is added to the repo (F042, ASSET REQUIRED a052).

> Mightyena that learn to stand their ground against stronger foes sometimes evolve. They wait for the first blow, then strike while their opponent is off balance.
