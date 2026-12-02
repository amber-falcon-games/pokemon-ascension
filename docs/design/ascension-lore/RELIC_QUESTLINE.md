# Echoes of the Forgotten — four-relic legendary trail
2026-12-02. Owner-approved complete quest arc (D076 supersedes conflicting parts of D075 and D070). Implement the entire trail for end-to-end owner playtest, not merely Hollow Grove. Core scenes, species and acquisition are settled. Exact map coordinates, enemy levels/moves/layers, event effects and dialogue wording are implementation proposals to tune and verify. Internal working title, not a player-facing quest label.

## Narrative and progression
The four sites preserve fragments of an older system of seals, attuned to the sleeping Jirachi. Completing each puzzle emits energy and briefly reveals an echo of Jirachi, then draws the same physically displaced Iron Valiant into the clearing. Iron Valiant is not a guardian, does not know the relics or their purpose, and is not meant to be in this reality. It is seeking a way home; the player initially interprets its aggression as protective. Jirachi remains asleep until the finale; it neither deliberately protects Iron Valiant nor causes its displacement. When awakened it grants Iron Valiant's wish to return home. How the displacement originated and who built the shrines remain open. This is local evidence, not an explanation of Ascension or the wider timeline fracture. No early naming of Arceus, Giratina, Titans or Convergence. E06 is now the recurring Iron Valiant encounter integrated into the four shrines, not an additional independent battle.

| Discovery | Target access, not badge gate | Relic | Extra reward | Glimpse |
|---|---|---|---|---|
| Hollow Grove (E04–05) | Route 101 west, south of Oldale, first 15 min | Rift Shard | Poké Ball x1 | Fleeting dark shape beyond slab |
| Whispering Grove | Dewford/Granite Cave vicinity, Gyms 1–2 | Echo Stone | Potion x1 | A strange reflection |
| Twin Shrine | Slateport/Mauville vicinity, Gyms 2–3 | Twin Relic | Repel x1 | Brief outline with a recognisable feature |
| Forgotten Shrine | Route 111 vicinity, Gyms 3–4 | Blank Seal | Antidote x1 | A motionless shape against stone |
| Resonance Stone / Sleeping Vault | Route 112/foothills, around Gyms 3–4 | All four required | Optional dungeon access | Full reveal at core |

Locations after Hollow Grove are proposals, subject to route/access audit; use the owner's end-to-end implementation authority to select workable sites, documenting deviations. Use actual normal access gates (e.g. ferry/Rock Smash where relevant), not a new badge check. All shrines can be solved in any physically accessible order; none requires another relic. Their individual rewards and clues are permanent, revisitable and useful even if future content has not shipped. Later glimpses can be more explicit by location, but no sequence-dependent dialogue. No mandatory quest start, quest markers, outside lore, extra dialogue on main routes, or missable prerequisites. Within the optional quest, each solved puzzle triggers a mandatory scripted defeat; final boss and awakening are required to complete the arc. Put a short environmental warning before each puzzle trigger; no forced encounter on the main route. No new sprite sheets; reuse Emerald maps, tiles, objects, sound, palette effects and audited existing Pokémon assets. One 24x24 16-colour item icon per relic (verify transparency and engine format). No fan-art scraping.

## Shared shrine encounter contract (F035c; used by all four)
On puzzle solved, play chime and Jirachi echo, then Iron Valiant appears using existing overworld sprite and initiates a real battle through the current Ascension energy/initiative engine. No separate encounter trigger or pre-battle relic pickup. Iron Valiant is unbeatable and uncatchable in these four encounters only. Use a scoped scripted battle outcome (not a global stat/damage change); ensure overlevelled teams, OHKO/percentage/recoil/status/escape and unusual ability interactions cannot bypass the intended defeat. Use a short bounded encounter with a deterministic loss/blackout fallback if normal defeat does not occur, preserving meaningful player inputs until scripted conclusion. No need to simulate long full-party sweeps; target quick pacing, approximately 2–4 actions per side as a proposal, tune on emulator. Block capture and fleeing or route any escape-like outcome into the same scripted resolution; clearly indicate unusual battle rules with concise text if needed. No XP/EV, money, permanent item consumption or party loss; use existing safe battle isolation/restore where possible, preserve held items and inventory, restore all HP/status and normal out-of-battle PP/energy state. Do not use default whiteout warp or loss penalty. Blackout/fade, wake at a safe position in the solved shrine, Iron Valiant absent, relic item ball visible on ground. Return control; ordinary reward independently retrievable. One encounter per shrine, regardless of order or save/reload. Completion is not contingent on defeating Iron Valiant. Keep clues readable and pickup retryable. No battle after already resolved. Use state and map init scripts to recover interrupted transitions without repeating rewards or trapping player.

Suggested visual progression by site: sudden arrival; watches before approaching; examines shrine then turns; brief hesitation. No knowledge of prior site order required. First echo obscure, later echo more recognisable (star-like reflection, faint head streamers, motionless outline). Do not identify Jirachi until inner sanctum. Use existing sprites/palette effects, text fallback only when necessary; no new sheets.

## Shrine 1 — Hollow Grove (F035b + F035c)
Reuse the existing woodland work on feature/F035b-woodland. A subtle traversable gap in trees west of Route 101, below Oldale; no HM, badge, item or NPC requirement after normal starter rescue. Return to the same safe route location; never bypass story gates. Preserve existing woodland layout where practicable. Quiet clearing, weathered slab, seven small stones around eight possible positions (3×3 ring), missing south-middle position (adjust only if necessary for existing map). Provide walkable space around perimeter to inspect stones; entry path must not force the player across the solution tile. The centre is blocked by slab, not by a new permanent rock puzzle asset.

Three inspectable stones, independent and in any order:
- "Eight stood around the heart."
- "One passed beyond our sight."
- "Its place was never filled."

Solution: step on the missing eighth position. No required reading flags; discovery by accident is valid. Wrong positions do nothing. One coordinate event, short chime and native field effect; invoke shared Iron Valiant encounter. Only after the blackout/recovery reveal an item ball next to the slab or in the alcove using existing tile/object state; do not require custom door art. Keep inscription readable after completion.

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
One-time echo on solving: a very brief indistinct shadow beyond the slab, then Iron Valiant's arrival and the shared scripted battle. After local blackout/recovery, reveal Rift Shard on the floor. Persistent follow-up at slab: "For a moment, something was here." Key item obtainable after encounter resolution, including after save/load. No battle effect, held effect, sale, discard, exchange, use or consumption.

## Shrine 2 — Whispering Grove (approved puzzle concept; site to audit)
Quiet pond, three pillars, weathered slab. Inspectable pillar texts: Wind "The trees bent."; Rain "The waters rose."; Stillness "All became quiet." Sign: "The wind came before the rain. When the rain passed, all was still." Interact Wind → Rain → Stillness; correct chimes; wrong resets sequence only. Retry freely, no time limit; trigger shared encounter on solution, reveal reward only after recovery. Inscription:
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
Potion x1. Before Iron Valiant arrives, glimpse Jirachi's indistinct star-like reflection where no creature stands (native fade/sprite staging; no new reflection art; text fallback). New enduring clue: "Where two rivers meet, look for matching stones." Revise to actual geography before shipping; no false trail. The final Resonance Stone reacts to this relic.

## Shrine 3 — Twin Shrine (approved puzzle concept; site to audit)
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
Repel x1. Brief silhouette of Jirachi (head streamers faintly visible) in only one courtyard, then shared Iron Valiant battle and recovery before reward pickup. Permanent clue: "Not all things have a twin." Additional directional wording for the final location: "Seek the stones with no names, beyond the road north." Verify route before shipping.

## Shrine 4 — Forgotten Shrine (approved puzzle concept; site to audit)
Small cave entrance, 3 worn tablets and altar, external pond, lone tree, large rock. Tablets: "It lies by the pond."; "It lies by the tree."; "It lies not by the pond." Altar: "Two records hold the truth. One was changed." Exactly two true if hidden at tree (pond gives one true, rock gives one true). Inspect lone tree to solve; guessing is allowed, other landmarks have flavour text. Trigger echo and shared Iron Valiant battle, then reveal reward. Inscription:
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
Antidote x1. A longer glimpse of the motionless sleeping Jirachi behind stone, no full reveal, before Iron Valiant arrives. Permanent clue:
```
Four stones, one voice.
Seek the stone that sings.
```
Add precise local landmark directions to the proposed foothills site once mapped (all clues discoverable/re-readable, no external lookup).

## Final site — Resonance Stone / Sleeping Vault (working names)
A large weathered stone near a seemingly solid cliff, reached by following converging local clues: warm earth (Hollow), matching stones (Whispering), unnamed stones/northward route (Twin), stone that sings/four (Forgotten). Supply final-site sign or inscription with the local solution and four recesses, using existing metatiles; direction clues and landmarks must be verified together when mapping. Local feedback if 0 relics: "The stone is silent." With 1–3: "A faint hum comes from your bag." and a count of remaining empty recesses in plain language (do not list names/spoil shrines). All four present in Key Items: interact, four short chimes/palette pulses, cave entrance becomes visible and stays open. No placement order, no additional arbitrary badge gate, no relic consumed, no equipped item or mystery knowledge requirement. This is the final cooperative puzzle; assembling all four is the solution. Persistent gate state; no relocation of player into collision, no repeat unlock or re-sealing on reload. Missing relics never block normal routes or trap player. If future sites not yet built, do not expose unfinished entrance/warps or placeholder inaccessible maps.

### Sleeping Vault (F035g)
New optional cave, 2–3 compact interconnected chambers proposed, using existing Emerald cave/ruin tiles, safe exit route and core/boss room. Strong themed wild Pokémon (initial proposal Lv 25–35; tune to actual F040 campaign progression). Warning before strong encounters, escape/backtracking freely, normal wild rules, hidden useful items and short inscriptions. No required grinding. Outer cave stays accessible after finale, inner sanctum alone permanently blocked. At deepest accessible room Iron Valiant awaits; warn before final boss and allow leaving to prepare.

### Fifth encounter — true Iron Valiant boss (F035g; depends on F040 HP layers)
Genuinely winnable and tactically interesting; use existing boss-tier AI, HP layers and energy/initiative mechanics. Starting tuning proposal Lv 30 (or near expected party level) with 3 HP layers, Assault/Defence/Tactics moves; adjust using actual campaign checkpoints and tests. No catch, no scripted invulnerability, no forced loss, no special player HP/damage modification. Loss/escape leaves boss available for retry; proposal safe local recovery without money loss, no story advancement. Victory persists and is the only way to reveal the inner passage. After victory overworld scene: Iron Valiant notices the player's four resonating relics, recognises the player's strength, turns and slashes the wall open (native slash animation, sound, shake, metatile change/warp; no bespoke sprites), then walks through. No dialogue explaining its thoughts. Player follows at own pace, can leave/re-enter with passage persistent; no repeated boss. Gate cannot be used until victory.

### Stillwater Hollow — awakening and wish (F035g)
A small quiet separate inner map with water pool, no wild encounters, peaceful music, Jirachi asleep in/on the centre of pool. Use existing species sprite and water/cave tiles; provide a reachable shore interaction with no Surf. Iron Valiant stands motionless at the edge; interaction shows only "..." (empty/nonverbal dialogue). Interact with sleeping Jirachi to begin: "It is sleeping soundly." / "Something in your Bag is moving." Four relics resonate one at a time with callbacks to shrine sounds/effects. Jirachi awakens and rises; looks towards Iron Valiant. Light/rift appears, Iron Valiant approaches, turns briefly towards player, enters and vanishes. Jirachi has helped Iron Valiant go home. No explicit spoken wish, lecture, identification of another reality or evidence that Jirachi caused original displacement. No capture or gift of Iron Valiant in this quest; possible later voluntary return/recruitment is a future idea, not an implementation requirement.

### Mandatory Jirachi recruitment (F035g)
After farewell, Jirachi approaches player and automatically joins, no Yes/No, battle or Poké Ball cost. Proposed Lv 20 (adjust to actual balance). If party has free slot, add directly; otherwise present native party selection, prompt "Choose a POKéMON to send to the PC." Player must choose a member to send to an available PC slot; no silent replacement, no release/discard, no automatic boxing of Jirachi, no cancel that skips recruitment. Preserve selected individual's full data (including talents, held item, custom moves and attunement); use established storage/party APIs and migration conventions. If PC completely full and party full, detect BEFORE awakening and allow player to leave and clear space; do not begin irreversible scene or force release. Validate available storage and receiving slot, only mark gift received after success, recover from failures without duplicates. Jirachi must end in active party. Add normal Pokédex owned/seen data via gift flow, appropriate met data, verify obedience. No new wish-granting gameplay or special form. Relics remain in Key Items.

### Mandatory cinematic epilogue — Convergence (F035g)
Sequence order is essential: after Jirachi joins, player and Jirachi teleport out of inner sanctum (brief light/fade, remove player actor from scene). Do NOT yet show/control the player at exterior. Camera remains in/returns to the now-empty inner sanctum for a noninteractive audience-only scene. A Convergence member (existing NPC sprite, identity not announced) walks in from passage, indicating they witnessed events. Draft dialogue, short native text boxes:
- "So that is how it works."
- "The rift is still open."
NPC approaches exact place where Iron Valiant vanished; residual subtle light implies rift has not fully closed. NPC activates a device (existing object/animation, sound and palette effects), forcibly tears the rift wider; increasingly unstable light, screen shakes, rockfall/cave-in using existing metatiles/effects. Draft final dialogue: "Too much...!" / "We have seen enough." (tune wording; do not settle NPC fate or show them taking Jirachi/Iron Valiant). Fade to black AFTER final dialogue. Mark inner passage permanently collapsed; show player teleported to safe tile at FRONT OF EXTERNAL CAVE, near Resonance Stone, with Jirachi in party. Only then restore input/camera/music. Player never fights, meets or speaks to this observer in the scene and does not gain omniscient knowledge of their words. No NPC conversation outside replacing this cinematic; no confrontation or theft. Convergence involvement is visible to audience but not named/explained in player dialogue. NPC escape/fate deliberately unresolved. Later Birch optional dialogue after quest (writer draft): "Perhaps it wasn't lost here." / "Perhaps here was the wrong place." Birch independent; no claim he witnessed epilogue. Later Convergence research/IV return may be added separately.

### Permanent closure
Only the inner sanctum is sealed. Outer cave and shrine maps remain accessible; collapsed passage shows rubble and cannot be traversed from either direction, including map reload/save or debug checkpoints in release. No reachable warp into collapsed chamber; no stranded player or NPC blocking exit. Completion flags reconstruct correct tile/object state; no repeat teleport, reward, boss, awakening or epilogue on reload. Do not put mandatory items/collectibles in permanently missable inner room. Keep final location accessible around Gyms 3–4 using natural geographic gates; verify actual map/clues.

## State, QA, and delivery
Use existing event flags/vars and item/pocket conventions; no new save struct unless unavoidable and separately approved. State progression per shrine: unsolved → solved/encounter pending → encounter resolved/relic visible → relic obtained (ordinary reward independent). Gate derives from all four actual Key Items. Final state: gate open → boss won/passage open → awakening pending → gift committed → epilogue completed/inner collapsed → exterior. Use idempotent script/map-init recovery, safe spawn and actual persistent ownership checks; ensure any interruption after gift cannot grant twice or allow reentry. Test transitions including save/reload at legal points, battle outcomes, full PC/party, refusal/cancel, out-of-order sites, old saves and debug/release. No global battle changes except reuse of F040. Native scripts and effects first; new icon per relic only unless missing existing assets are approved. Reconcile D075 and D070 with D076, do not implement old standalone E06. Implementation slices F035b (woodland), F035c (shared encounter), F035d–f (three later shrines), F035g (gate, dungeon, boss, wish, gift and epilogue). All are approved for implementation now, in small playable dependency-ordered increments, consolidated end-to-end owner playtest. F040 layers must be integrated/verified before boss; if blocked, work on independent slices, report actual dependency. No placeholder warps in playable releases. Final encounter with Iron Valiant later in game is deferred, not part of current quest.
