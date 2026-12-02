# F039 — Mega Evolution, the two Lati and the Mega Stones
Status: Built on `feature/F039-megas`; owner playtest pending
Dependencies: F015 talents and role affinity, F034 checkpoints, F038b Birch's questions
Owner decision IDs: D059, D071, D073, D074, D075
Branch / commit: `feature/F039-megas` (F039a 99594ca8, F039b 3f03f6c5, F039c b0843def, F039d cdef17a9 + 43b9698f)

## Objective and scope
Mega Evolution as in the original games (D059-4), with Ascension's permanent form for a Pokémon that has earned it, and the ORAS story and stone locations, keeping Emerald's or ORAS's own gates (D075).

- **F039a — Megas in battle.** With the Mega Bracelet (`ITEM_MEGA_RING`) a Pokémon holding its stone Mega Evolves for the battle and reverts afterwards. The stone picks the form (X or Y). A Mega Evolution attunes the Pokémon (a saved bit per form). An attuned Pokémon holding its stone can evolve permanently into its Mega form at level 100 (D059), but never in the battle it Mega Evolved in.
- **F039b — The story.** Route 120: after the Devon Scope, Steven gives the starter line's Mega Stone(s) (both, for a line with X and Y) and the Eon Ticket. The Lilycove ferry sails to Southern Island before the League with that ticket. On Southern Island, Latios or Latias joins (Lv 35) holding its stone, and Steven gives the Mega Bracelet. **Latias** if Birch's storm answer was Defense or the map answer was "keep it safe", otherwise **Latios** (D075-2). After the Hall of Fame, Mom gives the other Lati's stone instead of the TV colour question (D075-4).
- **F039c — The other Lati roams** from Southern Island on, like Gold and Silver's beasts: a random encounter on the route it is on. Its overworld sprite swoops in before the battle (D075-3). Config `ASCENSION_ROAMER_APPEARS`.
- **F039d — Stones where ORAS has them** (list: Serebii's ORAS Mega Evolutions page, read in full; mapping: `docs/design/ascension-lore/research/oras-mega-stones.md`). All are new items; none replaces an existing item ball (D075-8).

### Ground stones (item balls)
| Stone | Map (x,y) | Gate |
|---|---|---|
| Beedrillite | `AbandonedShip_Rooms_B1F` (7,7) | From the start (the map's own Emerald gate) |
| Steelixite | `GraniteCave_B2F` (3,4) | From the start (the map's own Emerald gate) |
| Sablenite | `SootopolisCity` (35,6) | From the start (the map's own Emerald gate) |
| Glalitite | `ShoalCave_LowTideIceRoom` (13,8) | From the start (the map's own Emerald gate) |
| Mawilite | `VerdanturfTown` (9,10) | From the start (the map's own Emerald gate) |
| Aggronite | `RusturfTunnel` (19,4) | From the start (the map's own Emerald gate) |
| Medichamite | `MtPyre_Exterior` (28,15) | From the start (the map's own Emerald gate) |
| Banettite | `MtPyre_Summit` (37,6) | From the start (the map's own Emerald gate) |
| Manectite | `Route110` (31,69) | From the start (the map's own Emerald gate) |
| Absolite | `SafariZone_North` (8,6) | From the start (the map's own Emerald gate) |
| Pinsirite | `Route124` (58,39) | From the start (the map's own Emerald gate) |
| Gyaradosite | `Route123` (75,10) | From the start (the map's own Emerald gate) |
| Heracronite | `Route127` (52,22) | From the start (the map's own Emerald gate) |
| Alakazite | `SlateportCity` (3,33) | From the start (the map's own Emerald gate) |
| Garchompite | `MeteorFalls_B1F_2R` (6,3) | From the start (the map's own Emerald gate) |
| Lucarionite | `MtPyre_2F` (7,4) | From the start (the map's own Emerald gate) |
| Venusaurite | `Route119` (4,97) | After Wallace's HM (ORAS: after the Primal story) |
| Charizardite X | `FieryPath` (8,32) | After Wallace's HM (ORAS: after the Primal story) |
| Charizardite Y | `ScorchedSlab` (8,5) | After Wallace's HM (ORAS: after the Primal story) |
| Kangaskhanite | `PacifidlogTown_House3` (9,2) | After Wallace's HM (ORAS: after the Primal story) |
| Aerodactylite | `MeteorFalls_1F_1R` (3,14) | After Wallace's HM (ORAS: after the Primal story) |
| Mewtwonite X | `LittlerootTown` (9,12) | After Wallace's HM (ORAS: after the Primal story) |
| Mewtwonite Y | `EverGrandeCity_PokemonLeague_1F` (18,6) | After Wallace's HM (ORAS: after the Primal story) |
| Ampharosite | `NewMauville_Inside` (33,25) | After Wallace's HM (ORAS: after the Primal story) |
| Scizorite | `PetalburgWoods` (45,6) | After Wallace's HM (ORAS: after the Primal story) |
| Houndoominite | `LavaridgeTown` (9,13) | After Wallace's HM (ORAS: after the Primal story) |
| Tyranitarite | `JaggedPass` (17,32) | After Wallace's HM (ORAS: after the Primal story) |
| Abomasite | `Route123` (30,8) | After Wallace's HM (ORAS: after the Primal story) |
| Blastoisinite | `SSTidalRooms` (33,11) | After the League (Emerald map access) |
| Gengarite | `BattleFrontier_OutsideEast` (65,6) | After the League (Emerald map access) |
| Salamencite | `MeteorFalls_StevensCave` (25,8) | After the first Hall of Fame (ORAS: Zinnia's grandmother, Delta Episode) |
| Audinite | `BattleFrontier_OutsideWest` (38,17) | After the League (ORAS: Looker at the Battle Resort) |
| Diancite | `ArtisanCave_B1F` (9,15) | After the League (D075-5: no Diancie in Hoenn; a gem cave) |

### Gifts
| Stone | Giver | Gate |
|---|---|---|
| Starter line's stone(s) | Steven, Route 120 | After the Devon Scope |
| The other two starters' stones | Route 114 Stone Salesman (new NPC, (31,20)) | After Wallace's HM |
| Latiosite / Latiasite | On the Lati; the other from Mom | Southern Island; after the Hall of Fame |
| Pidgeotite | Mr. Stone, Devon 3F | After the Exp. Share |
| Slowbronite | Shoal Cave Shell Bell man | With the first Shell Bell |
| Altarianite | Lilycove House 4 collector | Show him an Altaria |
| Gardevoirite | Wanda, Verdanturf | After Wallace's HM |
| Lopunnite | Rock Smash man, Mauville | After Wallace's HM |
| Cameruptite | Tabitha, Magma Hideout | When beaten (D075-6) |
| Sharpedonite | Shelly, Seafloor Cavern | When beaten (D075-6) |
| Galladite | Prof. Cozmo, Fallarbor | After the League |
| Metagrossite | Steven, Meteor Falls rematch | After the rematch (D075-7) |

## Explicit exclusions
- The 45 later-generation stones (Legends: Z-A and its DLC: Clefablite, Meganiumite, Raichunite X/Y, Garchompite Z…) are not placed yet. D074-3 puts them later in the game or after the League; their spots are an open item (F039e). Starter lines among them are already covered by Steven and the Stone Salesman.
- Mirage spots, soaring and the Delta Episode story are not built.

## Acceptance criteria
- [x] A held stone plus the Mega Bracelet Mega Evolves in battle; the form reverts after it (test).
- [x] Attunement and the level-100 permanent form (tests).
- [x] Steven's gifts, the ferry, the Southern Island scene, the roaming Lati's appearance (headless runs).
- [x] All 30 ground stones exist and can be picked up (headless: warped beside each, picked up).
- [x] Late stones hidden until Wallace's HM (checkpoint tests).
- [ ] Owner playtest.

## Technical approach and risks
- `src/ascension_moves.c` (attunement, stabilisation, temporary revert), `src/ascension_lati.c` (gifts, Lati choice, roaming appearance), `data/scripts/ascension_mega_stones.inc` (gates, Stone Salesman), `data/scripts/ascension_lati.inc`.
- Stone spots were chosen with `tools/ascension/maps/find_item_spot.py` (flood fill over the layouts) and then checked in the game.
- Risk: a spot can sit behind a gate the helper doesn't model (a ledge, a puzzle). Each was checked visually; the owner playtest should confirm a few.
- Risk: the Lati level (35) and the roamer level (40) are balance guesses.

## Automated tests and regression
`make -j8 check TESTS="test/ascension/<file>.c" UNUSED_ERROR=1 DEPRECATED_ERROR=1` for every file in `test/ascension/`: all pass (megas.c 5, battle_evolution.c 6, lati.c 3, checkpoints.c 10, and the rest unchanged).

## Manual playtest
Dev build, `scripts/play.sh`. R+START → Checkpoints:
1. **Gym 6** (Fortree): you already hold your starter's stone and the Eon Ticket. Fly to Lilycove, talk to the ferry attendant, sail to Southern Island, walk up to the stone and press A. Expect: the Lati joins holding its stone; Steven gives the Mega Bracelet.
2. Battle with that Lati or your starter holding its stone: the MEGA option appears; after the battle it is back to normal.
3. Walk in grass on routes afterwards: the other Lati sometimes swoops in, then flees in battle.
4. **Gym 8**: Route 114's Stone Salesman (east of the Fossil Maniac's) gives the other two starters' stones. Granite Cave B2F and Route 124's island have stones.
Feedback wanted: the Lati level, how often the roamer appears, and any stone that feels misplaced.

## Resource budgets and save compatibility
- Two spare bits in the Pokémon substructs (`ascMegaAttunedA/B`) and 43 spare event flags (0x29–0x4F, 0x54, 0x55, 0x68, 0xE9). No save layout change; an older save sees the new item balls and gifts as not yet collected.
- New objects: 33 item balls, a Steven on Southern Island, the Route 114 salesman (no map exceeds its object limit).

## Rollback
Revert the F039 commits on the branch. `ASCENSION_ROAMER_APPEARS FALSE` restores Emerald's plain roamer encounter.

## Evidence and acceptance
Build: `make -j8` clean. Tests: whole `test/ascension/` suite passes. Headless screenshots go to the owner dashboard only.
