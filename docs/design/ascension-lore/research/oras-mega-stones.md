# Mapping all 47 ORAS Mega Stones onto Emerald

> **Update after D073 (2026-12-02), applied by the coordinator:** the Latios/Latias scene is back. On Route 120 Steven gives the Devon Scope, the starter's Mega Stone and the Eon Ticket. The Lilycove boat then takes the player to Southern Island, where Latios or Latias joins holding its stone and Steven gives the Mega Bracelet. The paragraphs below that say D071 drops Southern Island or "orphans" the Lati stones are superseded: Lati stone A comes with the Lati that joins on Southern Island, and stone B (the other Lati's) is open question 1. Bulbapedia and Serebii are now reachable from this session (owner-approved environment `pokemon-ascension`), so the verification pass in open question 9 can be done while building F039.


ORAS hides its Mega Stones in four tiers. The first tier is about 25 field items and NPC gifts spread through ordinary Hoenn towns, routes and caves, plus three stones gated by side activities or events (Garchompite, Lucarionite, Diancite). The second is the story stones: the chosen starter's stone from Steven on Route 120, and Latiosite (OR) / Latiasite (AS) from Southern Island. The third is about eight stones that ORAS only lets you collect after the Cave of Origin. These include the two non-chosen starter stones, sold by a Route 114 stone seller. The fourth is about nine stones tied to the Delta Episode, the post-game Battle Resort or a Champion rematch. The three research notes together cover all 47 stones (Rayquaza needs Dragon Ascent, not a stone). Almost every ORAS location has an exact Emerald map in this repository. Six stones need a stand-in map: Beedrillite (Sea Mauville → Abandoned Ship), Lopunnite (Mauville Hills → a Mauville house), Audinite and Gengarite (Battle Resort → Battle Frontier), Garchompite (Secret Base Guild) and Blastoisinite (the S.S. Tidal has no deck map). Two more have Battle Resort routes in one version. No researched source places a Mega Stone at a Mirage spot. Under the owner's rule (ORAS locations, Emerald maps, no story gates), the ORAS "after Cave of Origin" and "after Delta" flags disappear, and field moves plus a few post-game-only maps (the S.S. Tidal, the Battle Frontier) become the only real locks. **The limitation that matters most:** the researchers could not open Bulbapedia or Serebii, because the session's network settings blocked those hosts. Every ORAS location below comes from search-result snippets of guides and forums. Exact tiles, prices and several gift triggers still need checking before any stone is placed.

## Search snippets, not wiki pages, back every location

All three researchers hit the same wall. Direct fetches of bulbapedia.bulbagarden.net and serebii.net failed because the session's network settings did not allow those hosts. Smogon, PokéBase, Prima Games and oraswiki.com also failed DNS resolution for one researcher. Every ORAS fact here was reconstructed from search-engine summaries of those pages and of secondary guides: GameZone, guidestrats, Neoseeker, Nintendo Insider, lakevalor, arrpeegeez, GameFAQs and others. Those summaries sometimes paraphrase, and in one case one reversed the Latios/Latias version pairing. **Four stones rest on a single source:** Gardevoirite (Wanda), Alakazite (Slateport bazaar), Gyaradosite ("taken from a Poochyena") and Heracronite (Route 127). The sources also never say whether each stone is a visible sparkle or a hidden item, so the "method" column below says "field item" rather than inventing a distinction. The Emerald map folder names are a different matter. They come straight from this repository's `data/maps/map_groups.json`, and I checked each folder named in the placement table against `data/maps/` on disk. Allowing bulbapedia.bulbagarden.net and serebii.net, then re-checking each row against Bulbapedia's per-stone "Acquisition" sections, is the fix.

The owner's existing decisions shape the mapping. D071 already settles the story stone. In Emerald's Route 120 scene after the Feather Badge (Gym 6), after the Kecleon and the Devon Scope, Steven gives the **Key Stone** and the starter's Mega Stone. There is no Eon Ticket, Southern Island or Latios/Latias step (repo `docs/DECISIONS.md`, D071). D059 keeps ORAS-style temporary in-battle Mega Evolution, and D072 records that none of the engine's Mega Stones is in the campaign yet. A stone found before Route 120 is therefore a keepsake until Gym 6. The ORAS bracelet timing matches: ORAS gives the bracelet on Southern Island after Norman, under the Feather Badge chapter ([gamerguides Route 118](https://www.gamerguides.com/pokemon-omega-ruby-alpha-sapphire/guide/walkthrough/feather-badge/route-118); [Serebii Mega Bracelet](https://serebii.net/itemdex/megabracelet.shtml)).

## Twenty-five stones sit in places Emerald already has

Most ORAS stones are at locations that exist in both games. The early cluster around Verdanturf and Rustboro is the densest:

- **Mawilite** is a field item in the Verdanturf area. The exact spot is disputed: Verdanturf, the flower field east of it, or a narrow path in south-west Route 117 ([lakevalor](https://lakevalor.net/threads/oras-mega-stone-locations.9724/); [arrpeegeez](https://www.arrpeegeez.com/2014/12/pokemon-omega-ruby-and-alpha-sapphire_3.html)).
- **Gardevoirite** is a gift from Wanda in Verdanturf ([PokéBase](https://pokemondb.net/pokebase/221773/what-is-the-location-of-all-mega-stones-in-oras), single source).
- **Pidgeotite** starts as an "Intriguing Stone". A Verdanturf girl gives it after you find her Shroomish behind the Pokémon Center sign, and Mr. Stone at Devon Corp. identifies it ([Neoseeker](https://www.neoseeker.com/forums/73502/t2076219-hunting-mega-stones-heres-guide/); [Nintendo Insider](https://www.nintendo-insider.com/all-mega-stone-locations-in-pokemon-omega-ruby-and-alpha-sapphire/)).
- **Aggronite** is a reward in Rusturf Tunnel once the rocks are smashed ([lakevalor](https://lakevalor.net/threads/oras-mega-stone-locations.9724/)).

Further on, **Alakazite** is reportedly bought at the Slateport bazaar. **Houndoominite** lies on the hot sand left of Lavaridge's Pokémon Center. **Manectite** is on Route 110 near Cycling Road. **Ampharosite** is inside New Mauville ([oraswiki list](https://oraswiki.com/items/mega-stones/); [Neoseeker](https://www.neoseeker.com/forums/73502/t2076219-hunting-mega-stones-heres-guide/)).

The mid-to-late stones follow the story's field-move order:

- **Mt. Pyre** holds two. **Medichamite** is on the interior top floor near the graves, and **Banettite** is among the summit ruins on the east side ([oraswiki list](https://oraswiki.com/items/mega-stones/); [arrpeegeez](https://www.arrpeegeez.com/2014/12/pokemon-omega-ruby-and-alpha-sapphire_3.html)).
- **Altarianite** comes from a fan of Lisia in Lilycove when you show him an Altaria.
- **Absolite** is on the west side of the Safari Zone behind Acro Bike stepping stones ([Prima Games](https://primagames.com/tips/mega-stone-location-guide-pokemon-omega-ruby-and-alpha-sapphire)).
- **Route 123** holds two. **Abomasite** is near the Berry Master's garden. **Gyaradosite** is reportedly in a fisherman's hut ([lakevalor](https://lakevalor.net/threads/oras-mega-stone-locations.9724/)).
- **Shoal Cave** holds two. **Slowbronite** comes from the old man there in exchange for Shoal Salt (low tide) and Shoal Shells (high tide). **Glalitite** is a field item in the low-tide basement ([Smogon tips](https://www.smogon.com/forums/threads/oras-in-game-tips-and-tricks.3536355/)).
- The water stones come next. **Aerodactylite** sits beside the Meteor Falls 1F water steps and needs Waterfall. **Charizardite Y** is in the bottom-left corner of Scorched Slab's lowest floor. **Kangaskhanite** is behind Pacifidlog's Pokémon Center sign. **Pinsirite** is underwater on Route 124, south-west of the Treasure Hunter's house, and needs Dive. **Heracronite** is reportedly on a Route 127 island. **Sablenite** is on Sootopolis's central platform south of the Cave of Origin ([oraswiki list](https://oraswiki.com/items/mega-stones/); [PokéBase](https://pokemondb.net/pokebase/221773/what-is-the-location-of-all-mega-stones-in-oras); [lakevalor](https://lakevalor.net/threads/oras-mega-stone-locations.9724/)).

A third group appears only after the Groudon/Kyogre climax, though still before the Hall of Fame:

- **Venusaurite** is outside the Route 119 Weather Institute.
- **Charizardite X** is down a side path in Fiery Path and needs Strength.
- **Tyranitarite** is reached by going down the right-hand ledges of Jagged Pass.
- **Scizorite** is in north-east Petalburg Woods and needs Cut.
- **Mewtwonite X** is left of Birch's lab in Littleroot ([oraswiki Tyranitarite](https://oraswiki.com/items/mega-stones/tyranitarite/); [Smogon guide thread](https://www.smogon.com/forums/threads/oras-mega-stone-location-guide.3522562/post-5880742)).
- One 2014 guide puts **Mewtwonite Y** in Ever Grande City at the same tier ([arrpeegeez](https://www.arrpeegeez.com/2014/12/pokemon-omega-ruby-and-alpha-sapphire_3.html?m=0)).
- Prima and Nintendo Insider add Houndoominite and Kangaskhanite to this tier ([Prima Games](https://primagames.com/tips/mega-stone-location-guide-pokemon-omega-ruby-and-alpha-sapphire); [Nintendo Insider](https://www.nintendo-insider.com/all-mega-stone-locations-in-pokemon-omega-ruby-and-alpha-sapphire/)). The main-story researcher's sources gave those two no condition.

**Steelixite** on Granite Cave B2F needs the Mach Bike to climb the muddy slopes ([Bulbapedia Granite Cave](https://bulbapedia.bulbagarden.net/wiki/Granite_Cave)). A forum claims it is post-game ([GameFAQs board](https://gamefaqs.gamespot.com/boards/792673-pokemon-omega-ruby/70643465)).

Three stones are gated by side activities, not by story. **Garchompite** comes from Aarune at the Fortree Secret Base Guild once you reach Platinum Rank. **Lucarionite** comes from Lisia after you win Master Rank in all five contest categories and then beat her ([PokéBase](https://pokemondb.net/pokebase/221888/what-are-all-the-mega-stones-which-found-before-post-game-oras); [Nintendo Insider](https://www.nintendo-insider.com/all-mega-stone-locations-in-pokemon-omega-ruby-and-alpha-sapphire/)). **Diancite** only comes with an event Diancie, from any Pokémon Center ([IBTimes India](https://www.ibtimes.co.in/pokemon-omega-ruby-alpha-sapphire-how-catch-legendary-pokemon-mega-stone-locations-dexnav-615061)).

Most of these map one-to-one. Three local details change the choice of Emerald map:

- **Slateport:** the repo has no Slateport market interior map, so the bazaar purchase belongs to an NPC on the outdoor `SlateportCity` map.
- **Shoal Cave:** Emerald's Shoal Cave old man (the Shell Bell trade) already scripts Shoal Salt and Shells in `ShoalCave_LowTideEntranceRoom`, so Slowbronite can reuse that NPC.
- **Lucarionite:** Emerald holds contests only in Lilycove, so it goes to `LilycoveCity_ContestLobby`.

## The starter stones, the Lati stones and the Route 114 seller

ORAS splits the starter stones in two:

- **Your own starter's stone** is a gift from Steven on Route 120, after the Kecleon battle on the north bridge: Treecko → Sceptilite, Torchic → Blazikenite, Mudkip → Swampertite ([GameZone](https://gamezone.com/originals/pokemon-omega-ruby-and-alpha-sapphire-cheats-how-to-get-mega-sceptile-mega-blaziken-and-mega-swampert-jrf8); [Bulbapedia walkthrough Sec. 12](https://bulbapedia.bulbagarden.net:443/wiki/Appendix:Omega_Ruby_and_Alpha_Sapphire_walkthrough/Section_12)).
- **The other two** are sold on Route 114 by a stone seller. He lists them under flavour names: "Withered Tree" (Sceptilite), "Fading Fire" (Blazikenite) and "Ebb Tide" (Swampertite). The rest of his stock is Hard Stones. He sells them only after the "super-ancient Pokémon" has been subdued at the Cave of Origin ([guidestrats](https://guidestrats.com/pokemon-oras-blaziken-sceptile-swampert-mega-stones/); [PocketGamer](https://www.pocketgamer.com/articles/062697/how-to-get-every-mega-evolution-in-pokemon-omega-ruby-and-alpha-sapphire/)).

**The seller's price and his exact spot on the route were not found.** One source muddles the location as "Route 120 or 114".

D071 already reproduces Steven's gift in `Route120`. The seller has no Emerald equivalent and needs a new NPC mart on `Route114`. Dropping the Cave of Origin gate means the player can buy the other two starter stones from roughly the Fallarbor stage onward, though they stay unusable until Route 120.

The Eon stones are the most version- and story-tangled:

- **During the story,** the Latios (OR) or Latias (AS) that joins you on Southern Island holds its own stone: OR gets Latiosite, AS gets Latiasite. This comes after a Multi Battle against a Magma/Aqua admin and grunt that starts on Route 118 ([Bulbapedia Southern Island](https://bulbapedia.bulbagarden.net/wiki/Southern_Island); [oraswiki Latiasite/Latiosite](https://oraswiki.com/items/mega-stones/latiasite-latiosite/)).
- **After the Delta Episode,** Mom in Littleroot gives the *other* Lati's stone, "found in the yard this morning": Latiasite in OR, Latiosite in AS ([Bulbapedia walkthrough Part 24](https://bulbapedia.bulbagarden.net/wiki/Walkthrough:Pok%C3%A9mon_Omega_Ruby_and_Alpha_Sapphire/Part_24); [Dittobase Latiosite](https://www.dittobase.com/omega-ruby-alpha-sapphire/items/latiosite)).
- **Conflicts:** one snippet reversed the pairing, and Attack of the Fanboy puts OR Latiosite at the Battle Resort. Bulbapedia and Dittobase agree with each other, so the reversed snippet and Attack of the Fanboy are treated as outliers.

D071 removes Southern Island and the Lati from the Key Stone scene. In vanilla Emerald, Southern Island is reachable only by ferry with an event ticket ([Bulbapedia Southern Island](https://bulbapedia.bulbagarden.net/wiki/Southern_Island)). Placing both stones there would therefore make them effectively unobtainable. The cleanest mapping that respects "no story gates" is for Mom to give both stones at home (`LittlerootTown_BrendansHouse_1F` / `LittlerootTown_MaysHouse_1F`). Putting both in `SouthernIsland_Interior` only makes sense if the hack opens a route there. That choice is for the owner.

## Delta Episode stones and ORAS-only maps need stand-ins

The Delta-tier stones are mostly NPC gifts:

- **Cameruptite and Sharpedonite** are version-mirrored. In OR, Tabitha gives Cameruptite in Maxie's room in the Magma Hideout during the Delta Episode, and Archie gives Sharpedonite at the Battle Resort. AS swaps them: Sheila gives Sharpedonite in Archie's room, and Maxie gives Cameruptite at the Battle Resort ([oraswiki All Mega Stones](https://oraswiki.com/items/mega-stones/); [GameFAQs KeyBlade999 p.29](https://gamefaqs.gamespot.com/3ds/792673-pokemon-omega-ruby/faqs/70715?page=29)). One main-story source disagrees about who gives which stone in which version ([Nintendo Insider](https://www.nintendo-insider.com/all-mega-stone-locations-in-pokemon-omega-ruby-and-alpha-sapphire/)).
- **Galladite** comes from Professor Cozmo in Fallarbor ([oraswiki post-game checklist](https://oraswiki.com/extras-side-quests/post-game-checklist/)). One Portuguese guide names the player's mother instead ([ovicio](https://ovicio.com.br/guia-com-localizacoes-das-mega-stones-em-pokemon-oras/amp/)).
- **Salamencite** comes from Zinnia's grandmother in Meteor Falls 1F, past the bridge left of the entrance ([oraswiki](https://oraswiki.com/items/mega-stones/)).
- **Metagrossite** comes from Steven after you beat him in the Champion rematch ([Guidestrats](https://guidestrats.com/pokemon-oras-metagrossite/)).
- **Audinite** comes from Looker on the Battle Resort beach ([Segmentnext](https://segmentnext.com/pokemon-omega-ruby-alpha-sapphire-mega-stones-locations-guide)).

Only two Delta-tier stones are sparkling floor items. **Blastoisinite** is at a sparkle on the S.S. Tidal deck. **Gengarite** is somewhere on the Battle Resort; Prima says "on the ground", while oraswiki and Ovicio say the north side of the custodian's cottage ([oraswiki Gengarite](https://oraswiki.com/items/mega-stones/gengarite/); [Prima Games](https://primagames.com/tips/mega-stone-location-guide-pokemon-omega-ruby-and-alpha-sapphire)). Bulbapedia's walkthrough frames these as the "Litleonid shower" leaving "new Mega Stones all over Hoenn", visible as new sparkles ([Bulbapedia Part 24](https://bulbapedia.bulbagarden.net/wiki/Walkthrough:Pok%C3%A9mon_Omega_Ruby_and_Alpha_Sapphire/Part_24)). That makes them flag-gated objects rather than hidden items.

The ORAS-only maps resolve as follows:

- **Sea Mauville** replaces Emerald's Abandoned Ship on Route 108 ([Bulbapedia Abandoned Ship](https://bulbapedia.bulbagarden.net/wiki/Abandoned%20Ship)). ORAS puts Beedrillite in its Storage Key room, reached via Surf and Dive ([Guidestrats Beedrillite](https://guidestrats.com/pokemon-oras-beedrillite/)). Emerald's own Storage Key room already holds the Scanner in `AbandonedShip_HiddenFloorRooms` (repo `map.json`), so it is a near-perfect analogue.
- **The Battle Resort** sits where Emerald's Battle Frontier is, south of Route 130 ([Bulbapedia Battle Resort](https://bulbapedia.bulbagarden.net/wiki/Battle_Resort)). Its stones map to `BattleFrontier_OutsideWest`/`OutsideEast` or a lounge NPC. No source lists Mega Stones in the Battle Maison BP shop ([oraswiki Battle Maison](https://oraswiki.com/extras-side-quests/battle-maison/)).
- **Mauville Hills** is the ORAS indoor mall and apartments ([Bulbapedia Mauville City](https://bulbapedia.bulbagarden.net/wiki/Mauville_City)). It has no Emerald map, so Lopunnite's businessman moves to `MauvilleCity_House1`/`House2`.
- **The Mirage spots** (soaring-only) yielded **no Mega Stone in any source**, so nothing needs relocating from them ([Bulbapedia Mirage spot](https://bulbapedia.bulbagarden.net/wiki/Mirage_spot)).
- **The S.S. Tidal** does exist in Emerald, but the repo has only `SSTidalCorridor`, `SSTidalLowerDeck` and `SSTidalRooms`, with no outdoor deck. Blastoisinite needs one of those maps.
- **Garchompite's Secret Base Guild** has no Emerald counterpart. Its giver becomes a `FortreeCity_House*` NPC, and the owner chooses the condition that replaces Platinum Rank.

## Removing story gates leaves field moves as the only real locks

Three kinds of ORAS lock behave differently once the owner's rule applies:

- **Story flags.** The "after Cave of Origin" and "after Delta" flags become plain placements. Venusaurite, Tyranitarite, Charizardite X, Scizorite, Mewtwonite X/Y, Abomasite, Houndoominite, Kangaskhanite, the Route 114 starter stones, Galladite and Salamencite all become collectable whenever the player reaches the map.
- **Field moves.** These stay, because they come from the map itself: Rock Smash (Aggronite), Strength (Charizardite X), Cut (Scizorite), the Acro Bike (Absolite), the Mach Bike (Steelixite), Surf (Ampharosite, Kangaskhanite, Charizardite Y, Heracronite), Dive (Pinsirite, Beedrillite, Sablenite), Waterfall (Aerodactylite) and the tides (Slowbronite, Glalitite).
- **Map access.** Two Emerald locations are post-game by nature rather than by a flag. The S.S. Tidal and the Battle Frontier are reached only after the Elite Four ([Bulbapedia Battle Frontier (Gen III)](https://bulbapedia.bulbagarden.net/wiki/Battle_Frontier_(Generation_III))). So Blastoisinite, Audinite and Gengarite stay late unless the owner moves them. The owner should also confirm that the Magma and Aqua Hideouts stay enterable after their story beats. Otherwise Cameruptite and Sharpedonite gifts there would be missable.

Several placements need the Emerald gate checked in the repo's scripts and layouts before building. The notes did not verify these:

- Meteor Falls' Waterfall areas.
- Cut trees in Petalburg Woods.
- Acro Bike rails in the Safari Zone.
- The Mach Bike slopes on Granite Cave B2F.

Two conflicts also change the design rather than just the tile:

- **Metagrossite.** ORAS ties it to a Champion rematch. Emerald's post-game Steven lives in `MeteorFalls_StevensCave`, and Steven's Mossdeep house already gives the player a Beldum. A Metagrossite placed in `MossdeepCity_StevensHouse` would be gate-free and thematically tidy. That is a design proposal, not an ORAS fact.
- **Medichamite.** The researchers disagree on whether it is inside Mt. Pyre or outside. The sources say the interior top floor, which is `MtPyre_6F` in Emerald. The mapping note suggested `MtPyre_Exterior`.

## Placement table

Confidence reflects source agreement and map fit. **High** means two or more agreeing sources and an identical Emerald map. **Medium** means agreeing sources, but the exact spot or the Emerald gate is unverified. **Low** means a single source, a disputed location, or a stand-in map. Every row still needs Bulbapedia or Serebii confirmation.

| Stone | Emerald map | Method | Access requirement (ORAS gate dropped) | Confidence |
|---|---|---|---|---|
| Chosen starter's stone | `Route120` | Gift, Steven (D071 scene, with the Key Stone) | After Gym 6, Kecleon/Devon Scope | High |
| Other two starter stones | `Route114` | New NPC seller ("Withered Tree / Fading Fire / Ebb Tide") | Reach Route 114; ORAS post-Cave of Origin gate dropped; price TBD | Medium |
| Latiosite + Latiasite | `LittlerootTown_BrendansHouse_1F` / `MaysHouse_1F` (alt. `SouthernIsland_Interior`) | Gift, Mom | None proposed; ORAS: story Lati and post-Delta Mom | Low (design choice) |
| Mawilite | `VerdanturfTown` (or `Route117`) | Field item | None | Medium |
| Gardevoirite | `VerdanturfTown_WandasHouse` | Gift, Wanda | Trigger unknown | Low |
| Pidgeotite | `VerdanturfTown` → `RustboroCity_DevonCorp_3F` | Girl's "Intriguing Stone", identified by Mr. Stone | Find the Shroomish | Medium |
| Aggronite | `RusturfTunnel` | NPC reward | Rock Smash | Medium |
| Alakazite | `SlateportCity` (outdoor market NPC) | Purchase | Price unknown | Low |
| Houndoominite | `LavaridgeTown` | Field item | None (ORAS: possibly post-Cave of Origin) | Medium |
| Manectite | `Route110` | Field item | None | Medium |
| Ampharosite | `NewMauville_Inside` | Field item | Surf, New Mauville access | Medium |
| Lopunnite | `MauvilleCity_House1`/`House2` | Gift (talk twice) | None (ORAS: possibly post-Cave of Origin; Mauville Hills stand-in) | Low |
| Medichamite | `MtPyre_6F` | Field item | None | Medium |
| Banettite | `MtPyre_Summit` | Field item | None | Medium |
| Altarianite | `LilycoveCity_House1..4` | Gift for showing Altaria | Own an Altaria | Medium |
| Absolite | `SafariZone_Northwest`/`Southwest` | Field item | Acro Bike (verify Emerald layout) | Medium |
| Abomasite | `Route123` | Field item | None | Medium |
| Gyaradosite | `Route123` or `Route123_BerryMastersHouse` | Field item / NPC | None; no Emerald fisherman's hut | Low |
| Slowbronite | `ShoalCave_LowTideEntranceRoom` | Trade with the Shell Bell old man | Shoal Salt + Shells, tides | Medium |
| Glalitite | `ShoalCave_LowTideIceRoom` (or `LowTideLowerRoom`) | Field item | Low tide | Medium |
| Aerodactylite | `MeteorFalls_1F_1R` | Field item | Waterfall | Medium |
| Charizardite Y | `ScorchedSlab` | Field item | Surf | Medium |
| Kangaskhanite | `PacifidlogTown` | Field item | Surf | Medium |
| Pinsirite | `Underwater_Route124` | Field item | Dive | Medium |
| Beedrillite | `AbandonedShip_HiddenFloorRooms` | Field item | Surf, Dive, Storage Key (Sea Mauville stand-in) | Medium |
| Heracronite | `Route127` | Field item | Surf | Low |
| Sablenite | `SootopolisCity` | Field item | Dive (to reach the city) | Medium |
| Venusaurite | `Route119` (by the Weather Institute) | Field item | None (ORAS: post-Cave of Origin) | Medium |
| Charizardite X | `FieryPath` | Field item | Strength (ORAS: post-Cave of Origin) | Medium |
| Tyranitarite | `JaggedPass` | Field item | None (ORAS: post-Cave of Origin) | Medium |
| Scizorite | `PetalburgWoods` | Field item | Cut (ORAS: post-Cave of Origin) | Medium |
| Steelixite | `GraniteCave_B2F` | Field item | Mach Bike | Medium |
| Mewtwonite X | `LittlerootTown` | Field item | None (ORAS: post-Cave of Origin or post-E4, disputed) | Low |
| Mewtwonite Y | `EverGrandeCity` | Field item | None (single source) | Low |
| Garchompite | `FortreeCity_House*` | Gift | Owner to choose a substitute for Platinum Rank | Low |
| Lucarionite | `LilycoveCity_ContestLobby` | Gift, Lisia | Master Rank in all contest categories | Medium |
| Diancite | None proposed | ORAS: event Diancie only | Event | n/a |
| Cameruptite | `MagmaHideout_4F` | Gift, Tabitha (OR route) | Hideout must stay enterable | Medium |
| Sharpedonite | `AquaHideout_B1F`/`B2F` | Gift, Sheila (AS route) | Hideout must stay enterable | Medium |
| Blastoisinite | `SSTidalLowerDeck` (no deck map) | Field item | S.S. Tidal access (post-Elite Four in Emerald) | Medium |
| Galladite | `FallarborTown_CozmosHouse` | Gift, Cozmo | None (ORAS: post-Delta) | Medium |
| Salamencite | `MeteorFalls_1F_1R` (alt. `MeteorFalls_StevensCave`) | Gift, Zinnia's grandmother stand-in | None (ORAS: post-Delta) | Medium |
| Metagrossite | `MossdeepCity_StevensHouse` (alt. `MeteorFalls_StevensCave`) | Gift / item | ORAS: Champion rematch; owner to decide | Low |
| Audinite | `BattleFrontier_OutsideEast` or a lounge | Gift, Looker stand-in | Battle Frontier access (post-Elite Four) | Medium |
| Gengarite | `BattleFrontier_OutsideWest` | Field item | Battle Frontier access (post-Elite Four) | Low |

## Open questions for the owner

1. **Lati stones.** D071 drops Southern Island. Should Mom give both Latiosite and Latiasite in Littleroot, should Southern Island get a non-event route, or should the stones wait for the D072 follow-up Lati scene?
2. **Route 114 seller.** Should he sell both non-chosen starter stones, or all three? At what price? The ORAS price was not found.
3. **Post-game-only maps.** Blastoisinite (S.S. Tidal), Audinite and Gengarite (Battle Frontier) are reachable only after the Elite Four in Emerald. Is that acceptable as an access gate, or should they move earlier?
4. **Version splits.** Cameruptite/Sharpedonite and Latiosite/Latiasite need one rule for Emerald's single version. Should both team stones be in their hideouts? And should the Mewtwonite X/Y split be checked before choosing between one place and two?
5. **Metagrossite.** Should it stay behind a Steven battle, as in ORAS, or become a gift beside the Beldum in Steven's Mossdeep house?
6. **Side-activity gates.** What replaces Garchompite's Secret Base Platinum Rank? Is Lucarionite's all-categories Master Rank condition kept as is?
7. **Diancite.** ORAS has it only by event. Should Ascension place it at all?
8. **Existing items.** Where a target map already has a vanilla item ball, should the stone replace that ball (keeping object counts) or be added alongside it?
9. **Network access.** Should bulbapedia.bulbagarden.net and serebii.net be allowed for a verification pass before the F039 spec fixes exact tiles?

## Conclusion

The research turns the F039 placement problem into an almost mechanical one. About 38 of the 47 stones land on an existing Emerald map with the same role. The design work concentrates on six stand-in maps, the Lati stones that D071 orphaned, and a handful of NPC conditions with no Emerald system behind them. Once story gates are removed, pacing comes from field moves and the Emerald geography itself. Three stones still end up post-game, but only because the S.S. Tidal and the Battle Frontier open late, not because of any flag. That residue is worth a conscious owner decision rather than a silent default.

The single-source and disputed rows cluster in exactly the places a playtester would notice: Gardevoirite, Gyaradosite, Heracronite, Alakazite, Mewtwonite and Lopunnite. A verification pass against Bulbapedia's per-stone acquisition sections should come before any tile coordinates are written into map scripts.
