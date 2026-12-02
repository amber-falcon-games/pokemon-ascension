# Echoes of the Forgotten — four-relic legendary trail
2026-12-02. Writer/design reference. Owner direction: four independent shrines, four persistent relics, recurring glimpses of the same legendary, all four relics resonate with a stone to reveal a cave of strong Pokémon and a slumbering legendary at its core. Hollow Grove is approved for first implementation (D072). Other shrine details, exact geography, species, cave difficulty and capture rules are working proposals; do not mistake them for approved implementation decisions. Internal working quest title; never a player-facing quest label.

## Narrative and progression
The four sites preserve fragments of an older system of seals. Each completion briefly reveals an incomplete image of the same sleeping Pokémon. Writer-only working interpretation: the relics retain a sympathetic link to the sealed chamber; the glimpses are echoes, not four creatures, teleporting encounters, or battles. The origin of that connection remains open. Do not imply that the relics are pieces of the Pokémon, that they confer power, or that this is the cause of the altered timeline. Avoid explaining cosmology, naming Arceus, Giratina, Titans, factions or Ascension in early dialogue. The separate E06 impossible encounter is not this apparition; it remains independently undecided (D070).

| Discovery | Target access, not badge gate | Relic | Extra reward | Glimpse |
|---|---|---|---|---|
| Hollow Grove (E04–05) | Route 101 west, south of Oldale, first 15 min | Rift Shard | Poké Ball x1 | Fleeting dark shape beyond slab |
| Whispering Grove | Dewford/Granite Cave vicinity, Gyms 1–2 | Echo Stone | Potion x1 | A strange reflection |
| Twin Shrine | Slateport/Mauville vicinity, Gyms 2–3 | Twin Relic | Repel x1 | Brief outline with a recognisable feature |
| Forgotten Shrine | Route 111 vicinity, Gyms 3–4 | Blank Seal | Antidote x1 | A motionless shape against stone |
| Resonance Stone / Sleeping Vault | Route 112/foothills, around Gyms 3–4 | All four required | Optional dungeon access | Full reveal at core |

Locations after Hollow Grove are proposals, subject to route/access audit and approval. Use actual normal access gates (e.g. ferry/Rock Smash where relevant), not a new badge check. All shrines can be solved in any physically accessible order; none requires another relic. Their individual rewards and clues are permanent, revisitable and useful even if future content has not shipped. Later glimpses can be more explicit by location, but no sequence-dependent dialogue. No mandatory quest start, quest markers, outside lore, forced combat, extra dialogue on main routes, or missable prerequisites. No new sprite sheets; reuse Emerald maps, tiles, objects, sound, palette effects and audited existing Pokémon assets. One 24x24 16-colour item icon per relic (verify transparency and engine format). No fan-art scraping.

## Shrine 1 — Hollow Grove (F035b; build now)
Reuse the existing woodland work on feature/F035b-woodland. A subtle traversable gap in trees west of Route 101, below Oldale; no HM, badge, item or NPC requirement after normal starter rescue. Return to the same safe route location; never bypass story gates. Preserve existing woodland layout where practicable. Quiet clearing, weathered slab, seven small stones around eight possible positions (3×3 ring), missing south-middle position (adjust only if necessary for existing map). Provide walkable space around perimeter to inspect stones; entry path must not force the player across the solution tile. The centre is blocked by slab, not by a new permanent rock puzzle asset.

Three inspectable stones, independent and in any order:
- "Eight stood around the heart."
- "One passed beyond our sight."
- "Its place was never filled."

Solution: step on the missing eighth position. No required reading flags; discovery by accident is valid. Wrong positions do nothing. One coordinate event, short chime and native field effect. Move/reveal the slab/alcove or reveal an item ball next to the slab using existing tile/object state; do not require custom door art. Keep inscription readable after completion. Explicitly show success and return control promptly.

Inscription (2 lines):
```
What leaves this world
need not leave a trace.
```
Relic: Rift Shard. Dark angular stone chip, thin pale cyan seam, flat 2-tone shadow/highlight, no active glow. Icon 24×24, max 16 palette entries including transparency if applicable. Description:
```
A piece of stone
with a pale seam.
Cold to the touch.
```
One Poké Ball in a separate item ball or reward interaction; if pocket full it remains retrievable. The underside/revealed slab has a permanent clue:
```
Others fell where the
earth grew warm.
```
One-time echo on solving: a very brief dark shape beyond the central slab (native darkening/fade or an existing indistinct shadow effect); then gone. No identifiable species, cry, Pokédex registration, battle, capture, party mutation or text naming it. Since exact legendary identity is undecided, use a deliberately anonymous field effect, not a random legendary sprite. If no suitable native effect, use fade and "Something moved." rather than commission new art or pick species. Later when species is approved, the effect can be refined. It must not be confused with E06. Persistent follow-up at slab: "For a moment, something was here." No repeat cutscene needed; missed visual does not prevent progress. Key item can be obtained after solve, including after save/load. No battle effect, held effect, sale, discard, exchange, use or consumption.

## Shrine 2 — Whispering Grove (working)
Quiet pond, three pillars, weathered slab. Inspectable pillar texts: Wind "The trees bent."; Rain "The waters rose."; Stillness "All became quiet." Sign: "The wind came before the rain. When the rain passed, all was still." Interact Wind → Rain → Stillness; correct chimes; wrong resets sequence only. Retry freely, no time limit; reveal reward. Inscription:
```
The world may forget.
The stones remember.
```
Echo Stone: round bluish grey stone with circular hole. Description:
```
A smooth grey bead
with a hollow core
It makes no sound.
```
Potion x1. At pond, glimpse the same legendary reflected where no creature stands (native fade/sprite staging; no new reflection art; text fallback). New enduring clue: "Where two rivers meet, look for matching stones." Revise to actual geography before shipping; no false trail. The later stone can react to this relic.

## Shrine 3 — Twin Shrine (working)
Two similar courtyards separated by trees, each with 3 stone platforms. West: top and bottom occupied; east initially middle occupied only. Inspect east platforms to toggle rock present/absent with Yes/No and existing object visibility. Clue: "Though divided, they must be as one." Match west (on/off/on), no penalty, allow reset. Inscription:
```
Two worlds, one reflection.
Neither knows the other.
```
Twin Relic: interlocking blue/violet stone fragments, distinct silhouettes. Description:
```
Two stone halves.
They fit together.
Their seams differ
```
Repel x1. Brief same-creature silhouette in only one courtyard; no identifiable species until approved. Permanent clue: "Not all things have a twin." Additional directional wording for the final location: "Seek the stones with no names, beyond the road north." Verify route before shipping.

## Shrine 4 — Forgotten Shrine (working)
Small cave entrance, 3 worn tablets and altar, external pond, lone tree, large rock. Tablets: "It lies by the pond."; "It lies by the tree."; "It lies not by the pond." Altar: "Two records hold the truth. One was changed." Exactly two true if hidden at tree (pond gives one true, rock gives one true). Inspect lone tree to obtain reward; guessing is allowed, other landmarks have flavour text. Inscription:
```
They took the words from us.
But not what we became.
```
Blank Seal: sandstone disc with scratched-out centre (no religious symbol). Description:
```
A worn stone seal.
Its mark was cut
away long ago.
```
Antidote x1. A longer glimpse of the same motionless creature behind stone, no full reveal. Permanent clue:
```
Four stones, one voice.
Seek the stone that sings.
```
Add precise local landmark directions to the proposed foothills site once mapped (all clues discoverable/re-readable, no external lookup).

## Final site — Resonance Stone / Sleeping Vault (working names)
A large weathered stone near a seemingly solid cliff, reached by following converging local clues: warm earth (Hollow), matching stones (Whispering), unnamed stones/northward route (Twin), stone that sings/four (Forgotten). Supply final-site sign or inscription with the local solution and four recesses, using existing metatiles; direction clues and landmarks must be verified together when mapping. Local feedback if 0 relics: "The stone is silent." With 1–3: "A faint hum comes from your bag." and a count of remaining empty recesses in plain language (do not list names/spoil shrines). All four present in Key Items: interact, four short chimes/palette pulses, cave entrance becomes visible and stays open. No placement order, no additional arbitrary badge gate, no relic consumed, no equipped item or mystery knowledge requirement. This is the final cooperative puzzle; assembling all four is the solution. Persistent gate state; no relocation of player into collision, no repeat unlock or re-sealing on reload. Missing relics never block normal routes or trap player. If future sites not yet built, do not expose unfinished entrance/warps or placeholder inaccessible maps.

New optional cave: proposal 2–3 compact interconnected chambers using existing Emerald cave/ruin tiles, a safe exit route and a core room. Strong, themed wild Pokémon (proposed levels 25–35, to tune against current F040 campaign curve; no global combat changes). A warning before entering or near strong encounters; escape/backtracking freely, normal wild-battle rules with no forced unwinnable gate. Hidden useful items and short inscriptions; not a grind or lengthy maze. At deepest point the same legendary is visibly asleep, using audited existing overworld and battle assets. Player can inspect, leave and return. Awakening/capture method, species and level are OPEN; no battle or capture implementation until owner approves those specifics. Proposal: optional explicit warning and challenge, no loss of money/items on scripted legendary defeat, retry on loss/run/KO until caught, unique catch, no farming; respect existing game save and obedience mechanics, verify early self-caught legendary balance. Do not alter normal wild battle handling globally. No forced catch or cutscene resolving ancient history. Leave broader interpretation open. Original Emerald legendaries/events preserved unless separately approved.

## State, QA, and delivery
Use existing event flags/vars, item IDs/pocket conventions, no new save struct. Unique permanent solve and reward-claimed state, separate where pickup can fail. Register distinct key items as each slice ships; never reuse IDs or create placeholder collectible items visible to players. Derive final gate from all four actual key items; state survives save/reload and map transition. Each future shrine independent, no dependency on playing previous shrine, though implementation builds on reusable conventions. Local completion is satisfying in every release. Existing save at Route 101 must remain valid; no map ID reshuffle. If future cave is not built, no dangling warp. Use named reusable local helpers only where justified, not a new quest engine.

Roadmap: F035b now; F035c independent E06 (owner decision pending); F035d Whispering, F035e Twin, F035f Forgotten, F035g Resonance/cave (may split entrance/dungeon/encounter). IDs provisional pending Claude's conflict check; execution order per ROADMAP and current active decisions. Future work requires a feature spec and owner review of open choices. No code implemented by this design change.
