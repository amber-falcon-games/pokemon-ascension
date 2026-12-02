# ORAS Hoenn locations → Pokémon Emerald map equivalents (for item placement)

**Research conditions (read first).** Direct page fetches of bulbapedia.bulbagarden.net and serebii.net both failed: the hosts were outside the session's allowed network domains. To use them, add those hosts to the session network settings. All web findings below therefore come from **search-result excerpts**, not from reading full pages. They are less reliable than a full read, and every one is marked with its URL. The Emerald map names come straight from this repository: `/home/user/pokemon-ascension/data/maps/map_groups.json` (groups gMapGroup_TownsAndRoutes, gMapGroup_Dungeons, gMapGroup_SpecialArea and the Indoor* groups; *_Frlg groups are ignored). The existing item-ball and hidden-item counts come from each map's `data/maps/<Map>/map.json`. Facts taken from the repo are cited as "repo".

## Master mapping table (ORAS location → nearest Emerald map folder)

Status key: **SAME** = exists in both with broadly the same role. **DIFF** = exists in both but differs in layout, access or role. **ORAS-ONLY** = no Emerald counterpart, so the closest map is suggested. **EM-ONLY** = Emerald location with no ORAS counterpart.

| ORAS location | Status | Emerald map folder(s) (exact names from map_groups.json) | Notes for item placement |
|---|---|---|---|
| Routes 101–134 (overworld) | SAME (minor layout diffs not verified) | `Route101` … `Route134` | Underwater segments exist only for `Underwater_Route105`, `Underwater_Route124`, `Underwater_Route125`, `Underwater_Route126`, `Underwater_Route127`, `Underwater_Route128`, `Underwater_Route129`, `Underwater_Route134` (Dungeons group) |
| Littleroot / Oldale / Dewford / Lavaridge / Fallarbor / Verdanturf / Pacifidlog towns | SAME | `LittlerootTown`, `OldaleTown`, `DewfordTown`, `LavaridgeTown`, `FallarborTown`, `VerdanturfTown`, `PacifidlogTown` + Indoor* maps (e.g. `FallarborTown_CozmosHouse`, `VerdanturfTown_WandasHouse`) | Galladite (Cozmo, Fallarbor) → `FallarborTown_CozmosHouse`; Gardevoirite (Wanda, Verdanturf) → `VerdanturfTown_WandasHouse` |
| Rustboro City (incl. Devon Corp, Pokémon Trainers' School) | SAME (school is `RustboroCity_PokemonSchool`) | `RustboroCity`, `RustboroCity_DevonCorp_1F/2F/3F`, `RustboroCity_PokemonSchool` | Pidgeotite (Mr. Stone, Devon) → `RustboroCity_DevonCorp_3F`. No ORAS-specific school differences were found (see Gaps) |
| Mauville City (ORAS: indoor mall "Mauville Hills" + residential complex) | **DIFF (major)** | `MauvilleCity`, `MauvilleCity_Gym`, `MauvilleCity_BikeShop`, `MauvilleCity_House1/2`, `MauvilleCity_GameCorner`, `MauvilleCity_PokemonCenter_1F/2F`, `MauvilleCity_Mart` | Emerald has no mall and no apartments. Lopunnite ("Mauville Hills, apartment 12") has no direct target, so use `MauvilleCity_House1`/`House2` or the outdoor `MauvilleCity` map. ORAS closes the Game Corner, while Emerald's `MauvilleCity_GameCorner` is open |
| New Mauville | SAME | `NewMauville_Entrance`, `NewMauville_Inside` | Emerald already has 5 item balls inside (repo) |
| **Sea Mauville** (Route 108, Surf; inner part needs Dive) | **ORAS-ONLY** (replaces Abandoned Ship) | `AbandonedShip_Deck`, `AbandonedShip_Corridors_1F/B1F`, `AbandonedShip_Rooms_1F/B1F`, `AbandonedShip_Rooms2_1F/B1F`, `AbandonedShip_Room_B1F`, `AbandonedShip_CaptainsOffice`, `AbandonedShip_Underwater1/2`, `AbandonedShip_HiddenFloorCorridors`, `AbandonedShip_HiddenFloorRooms` | Beedrillite (Sea Mauville) → Abandoned Ship. A Dive-gated ORAS item maps to `AbandonedShip_Underwater1/2` or `AbandonedShip_HiddenFloorRooms` |
| Slateport / Lilycove / Mossdeep / Sootopolis / Fortree / Petalburg / Ever Grande | SAME | city maps + Indoor* (e.g. `LilycoveCity_DepartmentStore_*`, `SootopolisCity_House1..7`, `MossdeepCity_StevensHouse`) | Altarianite (Lilycove collector) → a `LilycoveCity_House1..4`; Sablenite (Sootopolis) → `SootopolisCity` / a house. The ORAS Draco Meteor tutor is in a NE Sootopolis house → `SootopolisCity_House1..7` |
| Petalburg Woods | SAME | `PetalburgWoods` | |
| Rusturf Tunnel | SAME | `RusturfTunnel` | |
| Granite Cave | DIFF (details unverified) | `GraniteCave_1F`, `GraniteCave_B1F`, `GraniteCave_B2F`, `GraniteCave_StevensRoom` | Steelixite: ORAS B2F, right of a large lone rock, Mach Bike required → `GraniteCave_B2F` (already holds 2 balls and 2 hidden Everstones, repo) |
| Meteor Falls (incl. ORAS Delta Episode back chamber with Zinnia's grandmother) | DIFF | `MeteorFalls_1F_1R`, `MeteorFalls_1F_2R`, `MeteorFalls_B1F_1R`, `MeteorFalls_B1F_2R`, `MeteorFalls_StevensCave` | Bagon is in B1F 2R (Surf + Waterfall needed). Emerald-only `MeteorFalls_StevensCave` (post-game Steven) is the nearest analogue to the ORAS "deep" Delta back room |
| Mt. Chimney / Jagged Pass / Fiery Path | SAME | `MtChimney`, `JaggedPass`, `FieryPath`, `Route112_CableCarStation`, `MtChimney_CableCarStation` | |
| **Gnarled Den** (Mirage spot, W of Mt. Chimney) | **ORAS-ONLY** | Nearest: `MtChimney` / `JaggedPass` / `FieryPath` | Kyurem event spot, needs Reshiram + Zekrom in the party |
| Desert (Route 111), Mirage Tower (Gen III) | DIFF: Mirage Tower is Emerald-only | `Route111`, `MirageTower_1F..4F`, `DesertUnderpass`, `DesertRuins` | Emerald-only: `MirageTower_*`, `DesertUnderpass` |
| Desert Ruins / Island Cave / Ancient Tomb / Sealed Chamber | SAME (ORAS changes not verified) | `DesertRuins`, `IslandCave`, `AncientTomb`, `Underwater_SealedChamber`, `SealedChamber_OuterRoom`, `SealedChamber_InnerRoom` | These maps currently hold **no** item balls in the repo |
| Scorched Slab (Route 120) | SAME | `ScorchedSlab` | ORAS encounter data has Surf on 1F and B1F. Emerald map holds 1 ball (repo) |
| **Secret Meadow** (ORAS) | **ORAS-ONLY** (no confirmed details) | Nearest: `Route120` (or `Route119`) | Search results did not confirm its location (see Gaps) |
| Route 120 (starter Mega Stone from Steven) | SAME | `Route120` | Sceptilite / Blazikenite / Swampertite → `Route120` (Steven event after Kecleon) |
| Route 114 (Stone Salesman) / Fossil Maniac / Lanette | SAME | `Route114`, `Route114_FossilManiacsHouse`, `Route114_FossilManiacsTunnel`, `Route114_LanettesHouse` | ORAS starter-stone fallback (Stone Salesman) → `Route114` |
| Route 123 Berry Master garden | SAME | `Route123`, `Route123_BerryMastersHouse` | Abomasite (ORAS, berry field, after the Groudon/Kyogre battle) → `Route123` |
| Mt. Pyre (ORAS summit has ancient ruins) | DIFF (summit cosmetics) | `MtPyre_1F..6F`, `MtPyre_Exterior`, `MtPyre_Summit` | Medichamite (Mt. Pyre) and Banettite (summit / east side near top) → `MtPyre_Exterior` and `MtPyre_Summit` |
| Aqua / Magma Hideouts | SAME (team-dependent) | `AquaHideout_1F/B1F/B2F`, `MagmaHideout_1F … 4F` | Emerald has **both** hideouts in one game |
| Shoal Cave | SAME | `ShoalCave_LowTideEntranceRoom`, `_LowTideInnerRoom`, `_LowTideStairsRoom`, `_LowTideLowerRoom`, `_LowTideIceRoom`, `_HighTideEntranceRoom`, `_HighTideInnerRoom` | Glalitite (ORAS "basement") → `ShoalCave_LowTideIceRoom` (B1F ice room, 2 balls already, repo) or `ShoalCave_LowTideLowerRoom` |
| Seafloor Cavern | SAME | `Underwater_SeafloorCavern`, `SeafloorCavern_Entrance`, `SeafloorCavern_Room1..9` | |
| Cave of Origin | SAME | `CaveOfOrigin_Entrance`, `CaveOfOrigin_1F`, `CaveOfOrigin_B1F` (ignore the `UnusedRubySapphireMap1..3` maps) | |
| Sky Pillar | **DIFF** (ORAS redesign, Mach Bike puzzle removed) | `SkyPillar_Entrance`, `SkyPillar_Outside`, `SkyPillar_1F..5F`, `SkyPillar_Top` | Emerald floors keep the Mach Bike cracked-floor gating |
| Victory Road | DIFF (ORAS adds areas) | `VictoryRoad_1F`, `VictoryRoad_B1F`, `VictoryRoad_B2F` | ORAS needs Strength, Rock Smash, Surf and Waterfall |
| Southern Island | DIFF (access) | `SouthernIsland_Exterior`, `SouthernIsland_Interior` | Emerald: ferry (Eon/event ticket). ORAS: story visit, then Eon Ticket. Soul Dew spot → `SouthernIsland_Interior` |
| **Battle Resort** (south of Route 130, post-Delta) | **ORAS-ONLY** (replaces Battle Frontier) | `BattleFrontier_OutsideWest`, `BattleFrontier_OutsideEast` + lounges (`BattleFrontier_Lounge1..9`, `BattleFrontier_ScottsHouse`, `BattleFrontier_PokemonCenter_1F`, `BattleFrontier_Mart`) | Sharpedonite (OR) and Audinite (Looker) at Battle Resort → Battle Frontier outside maps or a lounge |
| Artisan Cave (Gen III, Frontier) | EM-ONLY | `ArtisanCave_1F`, `ArtisanCave_B1F` | Useful extra post-game cave (1 ball + 4 hidden vitamins, repo) |
| **Mirage spots** (Mirage Islands / Forests / Caves / Mountains, Crescent Isle, Pathless Plain, Trackless Forest, Fabled Cave, Gnarled Den, Nameless Cavern) | **ORAS-ONLY** (soaring) | No direct equivalent. Emerald's Mirage Island is part of `Route130` (no separate map in map_groups.json). Suggested stand-ins: legendary or post-game caves (`MarineCave_*`, `TerraCave_*`, `AlteringCave`, `ArtisanCave_*`, `DesertUnderpass`) | Spot-by-route suggestions are in the next section |
| **Fabled Cave** (N of Route 133/134; Lv100 party member) | ORAS-ONLY | Nearest: `Route133`/`Route134`, `Underwater_Route134`, Sealed Chamber maps | Sources disagree on 133 vs 134 |
| **Nameless Cavern** (NE of Sootopolis; 3 max-friendship mons) | ORAS-ONLY | Nearest: `SootopolisCity`, `Underwater_SootopolisCity`, `CaveOfOrigin_*` | |
| Safari Zone | DIFF (Emerald has extra Northeast/Southeast areas) | `SafariZone_North/Northwest/Northeast/South/Southwest/Southeast`, `SafariZone_RestHouse` | |
| Trick House / Weather Institute / Winstrate house etc. | SAME | `Route110_TrickHouse*`, `Route119_WeatherInstitute_1F/2F`, `Route111_WinstrateFamilysHouse` | |
| Battle Tents (Emerald only) | EM-ONLY | `SlateportCity_BattleTent*`, `VerdanturfTown_BattleTent*`, `FallarborTown_BattleTent*` | |
| Trainer Hill (Emerald) | EM-ONLY | `TrainerHill_Entrance`, `_1F.._4F`, `_Roof`, `_Elevator` | |
| Abandoned-in-ORAS event islands: Faraway / Birth / Navel Rock | EM-ONLY (event) | `FarawayIsland_*`, `BirthIsland_*`, `NavelRock_*` | Not Hoenn mainland. Avoid for item placement |
| Project-custom maps | n/a | `AscensionMontage_Summit`, `_Lab`, `_Observers`, `_Excavation`, `_SeaCave` | Owned by this hack, not vanilla Emerald |

---

## Which ORAS Hoenn locations do not exist in Emerald, and which Emerald locations replace or differ?

### Takeaway
The main ORAS-only locations are Sea Mauville (which replaces the Abandoned Ship), the Battle Resort (which replaces the Battle Frontier at the same spot south of Route 130), all soaring-only Mirage spots (including Fabled Cave, Gnarled Den and Nameless Cavern), and the rebuilt Mauville City mall and apartments. Sky Pillar was redesigned. Emerald-only locations include the Battle Frontier and Artisan Cave, Battle Tents, Trainer Hill, Mirage Tower, Desert Underpass, both team hideouts in a single game, and Meteor Falls Steven's Cave.

### Cited Findings
- Sea Mauville is the ORAS stand-in for the sunken Abandoned Ship (S.S. Cactus) at the north end of Route 108 — [RankedBoost Route 108](https://rankedboost.com/pokemon/location/omegaruby-alphasapphire/route-108/); [Bulbapedia Abandoned Ship](https://bulbapedia.bulbagarden.net/wiki/Abandoned%20Ship)
- A reported reason for the change (avoiding associations with the MV Sewol sinking) is tagged "citation needed" on Bulbapedia, so it is unverified — [Bulbapedia Abandoned Ship](https://bulbapedia.bulbagarden.net/wiki/Abandoned%20Ship)
- The Battle Resort is south of Route 130, where Emerald's Battle Frontier was. It unlocks after the Delta Episode. The Emerald Frontier is reached only by S.S. Tidal from Lilycove or Slateport after the Elite Four — [Bulbapedia Battle Resort](https://bulbapedia.bulbagarden.net/wiki/Battle_Resort); [GameSkinny](https://www.gameskinny.com/culture/top-5-changes-from-original-pokemon-omega-ruby-alpha-sapphire/); [Bulbapedia Battle Frontier (Gen III)](https://bulbapedia.bulbagarden.net/wiki/Battle_Frontier_(Generation_III)); [Serebii Battle Frontier](https://serebii.net/pokearth/hoenn/battlefrontier.shtml)
- In ORAS, Wattson redeveloped Mauville into an indoor mall plus residential complex modelled on Lumiose City. Its population rose from 39 to 148. The Game Corner is closed in ORAS. Rydel's Cycles remains — [Bulbapedia Mauville City](https://bulbapedia.bulbagarden.net/wiki/Mauville_City); [Siliconera](https://www.siliconera.com/?p=447180)
- Mirage spots are reached only by soaring on Latios/Latias. One random Mirage Island, Forest, Cave, Mountain or Crescent Isle is available each day. Named non-category spots are Crescent Isle, Fabled Cave, Gnarled Den, Nameless Cavern, Pathless Plain and Trackless Forest — [Bulbapedia Mirage Caves](https://bulbapedia.bulbagarden.net/wiki/Mirage_Caves); [Bulbapedia Mirage spot](https://bulbapedia.bulbagarden.net/wiki/Mirage_spot)
- Fabled Cave appears north of Route 133 when a Lv100 Pokémon is in the party (Ludo says Route 134). Gnarled Den is west of Mt. Chimney (needs Reshiram + Zekrom). Nameless Cavern is NE of Sootopolis (needs 3 max-friendship Pokémon) — [Bulbapedia Nameless Cavern](https://bulbapedia.bulbagarden.net/wiki/Nameless_Cavern); [Ludo guide](https://www.ludo.guide/guide/pokemon-omega-ruby-alpha-sapphire/soaring-in-hoenn); [RankedBoost Mirage Spots](https://rankedboost.com/pokemon/location/omegaruby-alphasapphire/mirage-spots/)
- Sky Pillar was completely redesigned in ORAS and the Mach Bike cracked-floor puzzle was removed — search-result summary of [Pokeworld Fanon](https://pokeworld-fanon.fandom.com/wiki/Pokemon_Omega_Ruby_Alpha_Sapphire?oldid=5257) / [TV Tropes sandbox](https://tvtropes.org/pmwiki/pmwiki.php/Sandbox/PokemonOmegaRubyAndAlphaSapphire) (fan sources, medium confidence)
- In R/S/E, Southern Island was reached only by ferry. In ORAS it is visited in the story and can be revisited only with the Eon Ticket, where Latias (OR) or Latios (AS) and a Soul Dew are found — [Bulbapedia Southern Island](https://bulbapedia.bulbagarden.net/wiki/Southern_Island); [Bulbapedia Eon Ticket](https://bulbapedia.bulbagarden.net:443/wiki/Eon_Ticket)
- In ORAS, Meteor Falls' deep back chamber holds Zinnia's grandmother (Dragon Ascent, Delta Episode). The Draco Meteor tutor is in a NE Sootopolis house — [Serebii ORAS move tutors](https://serebii.net/omegarubyalphasapphire/movetutor.shtml); [Bulbapedia Meteor Falls](https://Bulbapedia.Bulbagarden.net/wiki/Meteor_Falls)
- Emerald map list (repo): Battle Frontier (`BattleFrontier_*`, 50+ maps), `ArtisanCave_1F/B1F`, `MirageTower_1F..4F`, `DesertUnderpass`, `MeteorFalls_StevensCave`, `TrainerHill_*`, three Battle Tents, both `AquaHideout_*` and `MagmaHideout_*`, `MarineCave_*`, `TerraCave_*`, `AlteringCave`. There are no Sea Mauville, Battle Resort, mall or Mirage-spot maps — repo `/home/user/pokemon-ascension/data/maps/map_groups.json`

### Inferences
- Sea Mauville item spots map cleanly onto the `AbandonedShip_*` set. The ship already has a Dive-only underwater part (`AbandonedShip_Underwater1/2`), which matches Sea Mauville's Dive-only inner section.
- Battle Resort items (Sharpedonite, Audinite) should go on `BattleFrontier_OutsideWest`/`OutsideEast` or in a lounge NPC. That keeps them post-game, because the Frontier opens only after the Elite Four.
- Mirage-spot items have no geographic equivalent. Use Emerald post-game or legendary caves (`MarineCave_*`, `TerraCave_*`, `ArtisanCave_*`, `DesertUnderpass`, `AlteringCave`) or the overworld route each spot borders. For example: Gnarled Den → `JaggedPass`/`FieryPath`; Nameless Cavern → `SootopolisCity` area; Fabled Cave → `Route133`/`Route134`.
- In Emerald, Mirage Island is a conditional area of `Route130` with no separate map. It cannot host a separate item map without new mapping work.
- Lopunnite's ORAS spot (Mauville Hills apt. 12) has no Emerald map. Use an NPC gift in `MauvilleCity_House1`/`House2` or on the `MauvilleCity` overworld.

### Gaps
- Bulbapedia and Serebii full pages could not be fetched (network). The Pokémon Trainers' School ORAS differences, a full list of Mirage spot items, and the exact location of Secret Meadow were not confirmed by any retrieved source.
- I found no source describing ORAS Meteor Falls layout differences beyond the Delta Episode back chamber.
- Whether Pathless Plain and Trackless Forest have fixed routes was not retrieved.

## Which routes/caves changed layout or access between Emerald and ORAS in ways that matter for item placement?

### Takeaway
Sky Pillar (redesigned, Mach Bike puzzle removed), Victory Road (new ORAS areas), Mt. Pyre summit (ancient ruins added), Mauville City (rebuilt) and Southern Island (access) are confirmed differences. Granite Cave's Steelixite sits on B2F behind Mach Bike slopes. Several Emerald puzzle and legendary maps (Desert Ruins, Island Cave, Ancient Tomb, Sealed Chamber) have no item balls today, so ORAS items in their equivalents would be new placements.

### Cited Findings
- ORAS Granite Cave: Steelixite is on B2F, right of a large lone rock, and needs the Mach Bike. The muddy slopes are climbable only on the Mach Bike — [Bulbapedia Granite Cave](https://bulbapedia.bulbagarden.net/wiki/Granite_Cave); [RankedBoost Granite Cave](https://rankedboost.com/pokemon/location/omegaruby-alphasapphire/granite-cave/)
- ORAS Victory Road adds a few areas that did not exist in Gen III, including a new spot for the Wally battle. Clearing it needs Strength, Rock Smash, Surf and Waterfall — [Pokeworld Fanon/TV Tropes summary](https://tvtropes.org/pmwiki/pmwiki.php/Sandbox/PokemonOmegaRubyAndAlphaSapphire); [RankedBoost Victory Road](https://rankedboost.com/pokemon/location/omegaruby-alphasapphire/victory-road/); [GamerGuides Victory Road](https://gamerguides.com/pokemon-oras/guide/walkthrough/the-pokemon-league/victory-road)
- In Gen VI, ruins of ancient buildings are on Mt. Pyre's summit. Medichamite is found at Mt. Pyre and Banettite at the summit (east side near the top) — [Bulbapedia Mt. Pyre](https://bulbapedia.bulbagarden.net/wiki/Mt_Pyre); [Prima Mega Stone guide](https://primagames.com/tips/mega-stone-location-guide-pokemon-omega-ruby-and-alpha-sapphire)
- ORAS Scorched Slab has surfing encounters on 1F and B1F. Scorched Slab and the Ancient Tomb are both on Route 120 — [Bulbapedia ORAS walkthrough Part 12](https://bulbapedia.bulbagarden.net/wiki/Walkthrough:Pok%C3%A9mon_Omega_Ruby_and_Alpha_Sapphire/Part_12); [Thonky Route 120](https://thonky.com/pokemon-omega-ruby-alpha-sapphire/hoenn-route-120)
- ORAS Meteor Falls: Bagon is in B1F 2R, and Surf + Waterfall are needed to cross the deeper chambers — [GamerGuides Meteor Falls](https://www.gamerguides.com/pokemon-omega-ruby-alpha-sapphire/guide/walkthrough/a-final-detour/meteor-falls-in-full); [RankedBoost Meteor Falls](https://rankedboost.com/pokemon/location/omegaruby-alphasapphire/meteor-falls/)
- Sea Mauville: Surf is needed to reach it, and its second part (holding the Scanner) needs Dive — [Bulbapedia Sea Mauville](https://bulbapedia.bulbagarden.net/wiki/Sea%20Mauville); [Altissimo Sea Mauville](https://altissimo1.github.io/Main-Series/Hoenn-Locations/sea-mauville.html)
- ORAS Shoal Cave: Glalitite is in the basement — [Prima Mega Stone guide](https://primagames.com/tips/mega-stone-location-guide-pokemon-omega-ruby-and-alpha-sapphire)
- Existing Emerald items in this repo (item balls / hidden items): `GraniteCave_B2F` 2 / 2; `MeteorFalls_1F_1R` 4 / 0; `MeteorFalls_B1F_2R` 1 / 0; `MeteorFalls_1F_2R`, `MeteorFalls_B1F_1R` and `MeteorFalls_StevensCave` 0 / 0; `MtPyre_Exterior` 2 / 2; `MtPyre_Summit` 0 / 2; `VictoryRoad_1F` 2 / 1; `VictoryRoad_B1F` 2 / 0; `VictoryRoad_B2F` 1 / 2; `ShoalCave_LowTideIceRoom` 2 / 0; `ScorchedSlab` 1 / 0; `AbandonedShip_HiddenFloorRooms` 4 balls + hidden keys; `NewMauville_Inside` 5 / 0; `ArtisanCave_B1F` 1 / 4. `SkyPillar_Outside`, `SouthernIsland_Exterior`, `SealedChamber_OuterRoom`, `IslandCave`, `AncientTomb`, `DesertRuins`, `MirageTower_4F`, `Route130` and `BattleFrontier_OutsideWest` hold none — repo `data/maps/<Map>/map.json`

### Inferences
- Mach Bike-gated ORAS items (Steelixite) map onto Emerald Granite Cave, which in vanilla Emerald also uses Mach Bike cracked floors on B1F (from general Emerald knowledge, not checked against a source here). Placing on `GraniteCave_B2F` keeps a comparable gate.
- ORAS Mt. Pyre summit items → `MtPyre_Summit` or `MtPyre_Exterior`. ORAS's cosmetic ruins have no Emerald map equivalent, but this does not matter for placement.
- Victory Road's new ORAS areas have no Emerald map. Items placed there should go on the existing `VictoryRoad_B1F`/`B2F`.

### Gaps
- No retrieved source confirmed ORAS layout changes for Desert Ruins, Island Cave, Ancient Tomb, Sealed Chamber or Seafloor Cavern, or Route 114/115 Meteor Falls access changes.
- Granite Cave ORAS vs Emerald floor-by-floor differences were not verified.

## What field moves / bikes gate access in Emerald vs ORAS for those locations?

### Takeaway
ORAS removed the Mach Bike puzzle from Sky Pillar and made all Mirage spots soaring-only, with some Rock Smash-gated items. Granite Cave B2F (Mach Bike), Meteor Falls depths (Surf + Waterfall), Victory Road (Strength, Rock Smash, Surf, Waterfall) and Sea Mauville (Surf, then Dive) keep move gates. Emerald gates for the same areas are mostly equal or stricter.

### Cited Findings
- ORAS Granite Cave Steelixite needs the Mach Bike — [Bulbapedia Granite Cave](https://bulbapedia.bulbagarden.net/wiki/Granite_Cave)
- ORAS Meteor Falls depths need Surf + Waterfall — [GamerGuides Meteor Falls](https://www.gamerguides.com/pokemon-omega-ruby-alpha-sapphire/guide/walkthrough/a-final-detour/meteor-falls-in-full)
- ORAS Victory Road needs Strength, Rock Smash, Surf and Waterfall — [RankedBoost Victory Road](https://rankedboost.com/pokemon/location/omegaruby-alphasapphire/victory-road/)
- Sea Mauville needs Surf, and its inner part needs Dive — [Bulbapedia Sea Mauville](https://bulbapedia.bulbagarden.net/wiki/Sea%20Mauville); [Fandom Sea Mauville](https://pokemon.fandom.com/wiki/Sea_Mauville)
- Mirage spots need soaring. Some Mirage Caves and Forests have Rock Smash rocks with items. The Mirage Island south of Route 134 has TM Payback behind Rock Smash. No source mentioned Strength or bikes for Mirage spots — [Bulbapedia Mirage Caves](https://bulbapedia.bulbagarden.net/wiki/Mirage_Caves); [Bulbapedia Mirage Island S of Route 134](https://bulbapedia.bulbagarden.net/wiki/Mirage_Island_(south_of_Route_134)); [Bulbapedia Mirage Forests](https://bulbapedia.bulbagarden.net/wiki/Mirage_Forests)
- Sky Pillar: ORAS removed the Mach Bike cracked-floor puzzle that the originals required — [TV Tropes sandbox summary](https://tvtropes.org/pmwiki/pmwiki.php/Sandbox/PokemonOmegaRubyAndAlphaSapphire)
- Emerald Battle Frontier: S.S. Tidal after the Elite Four. Emerald Southern Island: ferry (ticket) — [Bulbapedia Battle Frontier (Gen III)](https://bulbapedia.bulbagarden.net/wiki/Battle_Frontier_(Generation_III)); [Bulbapedia Southern Island](https://bulbapedia.bulbagarden.net/wiki/Southern_Island)

### Inferences
- For a soaring-only ORAS item, the closest Emerald gate is "post-game + Surf/Dive" (e.g. `Underwater_Route134`, `MarineCave_*`), because Emerald has no flight-to-island mechanic.
- Items on Emerald Sky Pillar floors will inherit Mach Bike gating that ORAS removed. Place them on `SkyPillar_Outside` or `SkyPillar_Entrance` if bike-free access is wanted.
- Vanilla Emerald gates not verified by a source in this session, and better checked in repo map scripts or metatiles: Meteor Falls Waterfall areas (`MeteorFalls_1F_2R`, `MeteorFalls_B1F_*`), Steven's Cave access, Shoal Cave tides and Acro Bike in `ShoalCave_LowTideIceRoom`, Acro Bike rails on Route 119, Strength in `VictoryRoad_*`, Rock Smash in `GraniteCave_*`, and Dive for `Underwater_SealedChamber`.

### Gaps
- No full-page source was retrieved for Emerald field-move gating per map. Verify it against repo map scripts (`data/maps/<Map>/scripts.inc`, map layouts) before finalizing placements.
- Acro Bike-specific ORAS gates were not found in any retrieved result.

## Check of this repository's Emerald map list (exact folder names for ORAS item spots)

### Takeaway
Every ORAS location that exists in Emerald has an exact folder name in `map_groups.json` (see the master table above). The ORAS-only locations (Sea Mauville, Battle Resort, Mauville Hills, all Mirage spots, Secret Meadow) need a substitute map. Recommended substitutes are `AbandonedShip_*`, `BattleFrontier_Outside*`/lounges, `MauvilleCity_House1/2`, and post-game caves or adjacent routes.

### Cited Findings
- Full Emerald (non-Frlg) map list read from `map_groups.json`. Note `MeteorFalls_StevensCave`, `GraniteCave_StevensRoom`, `SkyPillar_Outside`, `ShoalCave_LowTideIceRoom`, `Underwater_SealedChamber`, and the project-custom `AscensionMontage_*` maps (SpecialArea group) — repo `/home/user/pokemon-ascension/data/maps/map_groups.json`
- Known ORAS Mega Stone spots with confirmed Emerald targets: Beedrillite (Sea Mauville → `AbandonedShip_*`); Steelixite (Granite Cave → `GraniteCave_B2F`); Sharpedonite OR-only and Audinite (Battle Resort → `BattleFrontier_*`); Glalitite (Shoal Cave basement → `ShoalCave_LowTideIceRoom`/`LowTideLowerRoom`); Pidgeotite (Rustboro Devon → `RustboroCity_DevonCorp_3F`); starter stones (Route 120 → `Route120`, fallback Route 114 → `Route114`); Sablenite (Sootopolis → `SootopolisCity`); Altarianite (Lilycove → `LilycoveCity_House*`); Lopunnite (Mauville Hills → `MauvilleCity`); Abomasite (Route 123 berry field → `Route123`); Medichamite and Banettite (Mt. Pyre → `MtPyre_Exterior`/`MtPyre_Summit`); Galladite (Fallarbor Cozmo → `FallarborTown_CozmosHouse`); Gardevoirite (Verdanturf Wanda → `VerdanturfTown_WandasHouse`) — [Prima](https://primagames.com/tips/mega-stone-location-guide-pokemon-omega-ruby-and-alpha-sapphire); [Serebii ORAS Mega Evolutions](https://serebii.net/omegarubyalphasapphire/megaevolutions.shtml); [Smogon ORAS Mega Stone Location Guide](https://www.smogon.com/forums/goto/post?id=5872080); [PocketGamer](https://www.pocketgamer.com/pokemon-omega-ruby-and-alpha-sapphire/how-to-get-every-mega-evolution-in-pokemon-omega-ruby-and-alpha-sapphire/); [Nintendo HK press release](https://www.nintendo.com/hk/pressrelease/3ds_20141215oras_2.html)
- Conflicts: Lopunnite's trigger (a Mauville Hills businessman after Groudon/Kyogre vs talking to Wattson) and Galladite's giver (Cozmo post-Delta vs the player's mother) differ between sources — [Prima](https://primagames.com/tips/mega-stone-location-guide-pokemon-omega-ruby-and-alpha-sapphire); [ovicio.com.br](https://ovicio.com.br/guia-com-localizacoes-das-mega-stones-em-pokemon-oras/amp/); [Smogon](https://www.smogon.com/forums/goto/post?id=5872080)

### Inferences
- Where a target map has a "Common:FindItem" item ball already, the ORAS stone can either replace that ball or be added as a new object. Replacing avoids exceeding per-map object limits, but changes vanilla loot (a decision for the owner).
- A Gen III Emerald hack has no Mirage-spot or soaring system, so Mirage-only stones need either new maps or a stand-in location. That is a design decision for the owner, not a direct mapping.

### Gaps
- The complete ORAS Mega Stone list (all ~46) was not retrieved in full. Only the stones above were confirmed through search excerpts. The full Smogon/Bulbapedia lists need fetching once network access to those hosts is allowed.
