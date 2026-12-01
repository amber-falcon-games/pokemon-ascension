# Adventure design — player-facing lore and exploration
2026-12-01. Approved direction, proposed concrete content. World truth is in [WORLD_BIBLE](WORLD_BIBLE.md). Author quests as complete, revisitable local stories with optional connections; progression milestones below are planning targets not blanket badge gates.

## Opening sequence (owner-approved)
1. New Game: Birch's ordinary introduction, player configuration, name and existing three starter questions (storm→role, map→stat style, sound→region group). Preserve the quiet scoring, Grass/Fire/Water selection and slight role leaning. No new quiz.
2. Brief cinematic montage after preferences/questions and before truck. Non-interactive except skip/advance if approved; quick fade in/out, minimal dialogue, short battle preview(s). No playable borrowed party. Do not reveal cosmic cosmology, identity of ultimate force, or the word Ascension as a lecture.
3. Return to moving van interior for a short familiar transition. Keep fast step-off/automatic clock/optional rival-house and existing acceleration. Restore truck feeling, not the tedious mandatory setup.
4. Birch rescue and starter, new tactical mechanics remain; optional discoveries woven through Littleroot/Route 101/Oldale/Routes 102–103. No additional mandatory lengthy tutorial.

### Montage storyboard (proposed, owner to approve before final art/text)
Target 45–90 seconds total, skippable proposal. Each scene should have a recoverable anchor and eventual explanation. Avoid actual later-game spoilers unless clearly encoded as echoes. Use native GBA text, palette effects, reusable maps, sound and camera; no imported video. Battle preview = scripted non-interactive excerpt, not a second gameplay loop.
| ID | Time/continuity | Visual beat (short) | Clue + eventual payoff |
|---|---|---|---|
| M01 | Historical Hisui | At a ruined summit, Volo faces a challenger; Giratina appears, brief powerful attack, sudden blackout. No need to name all actors. | Hisui report/inscription later explains Volo's bid for Arceus, Giratina and incomplete knowledge; no established Convergence membership. If bespoke Volo sprite blocks build, propose silhouette/recognisable staging with owner review. |
| M02 | Pre-Emerald Kanto | Mewtwo in a lab; a researcher watches a reading spike; lights extinguish. | Lab/research archive or Mew quest reconstructs creation and later observers' interest. Treat staging as original dramatization, not a recreation of a specific canon cutscene. |
| M03 | Present, unknown location | Two observers communicate: “Any word from Hoenn?” / “Both expeditions are progressing.” A small unfamiliar emblem. | First symbol reappears between Gyms 1–2; intercepted records eventually explain their operation. Dialogue original; do not claim Kanto operation failed unless confirmed. |
| M04 | Present Hoenn | Magma or Aqua investigators uncover stone markings and an unusual reading; “Get the boss.” Brief glow beyond sealed doorway. | Existing team investigation and hideout records; eventual link to super-ancient beings. Avoid naming Groudon/Kyogre or showing Primal transformations before vanilla reveal. |
| M05 | Optional temporal echo | Brief visual anomaly (distorted record or silhouette of an impossible species). Clearly different fade/effect. | Early woodland and later timeline fracture research explain the leak. Decide exact scene after chronology/asset audit; not required if pacing works without it. |
Closing: black, vehicle sound, fade into truck. No omniscient narration. Exact final script, transitions and durations require a feature spec and playtest.

## Early playable vertical slice — Littleroot → Oldale → Routes 101/102/103
Owner approved A–I of early discovery with timing adjustments. Proposed implementation below uses ordinary map scripts, reusable assets and a small side area; adjust layout after inspecting current maps. Side content must not block Birch's rescue, Pokédex/Poké Balls, rival or onward routes. Optional before Gym 1, return anytime. A player ignoring it should still reach Rustboro quickly.

### E01 — Birch's research (Littleroot)
After rescue, optional lab interaction: research notebook on unusual energy signatures/behaviour and distant regional collaborations. One short line per interaction; additional entries update when a clue is brought back. Example draft: “The readings vary with the Pokémon's actions. Not just its species.” Birch is independent and never identified as Convergence. No compulsory quest acceptance or explanation of permanent Mega trigger. Seed anomaly in ordinary language. Existing starter dialogue stays intact. Revisit after shrine for a second clue, not a mandatory turn-in.

### E02 — Travelling scholar
One researcher/folklorist in Littleroot or Oldale (existing NPC graphics if available). Optional one/two boxes, hints that older trails are overlooked. Identity, name and ultimate allegiance open; not the covert Convergence visitor. Later appearances in Dewford/Rustboro are proposed. If the player skips them, alternative clue from footprints or environment remains. No escort.

### E03 — Oldale's real footprints
Repurpose existing footprints NPC and original route block safely. He has genuinely seen tracks that do not match local Pokémon. Preserve the existing west-route progression condition; once normal story allows passage he moves aside, not a new gate. His sketch and an environmental track trail point towards a branch of Route 101/102 (prefer Route 101, confirm map coordinates). Initial clue before Gym 1. If player visits grove first, dialogue acknowledges discovery; no softlock. Example draft: “I've seen plenty of POOCHYENA tracks. These are wrong.” Follow-up hints change after discovery.

### E04 — Hidden woodland and first shrine
A visible-but-easy-to-overlook walkable opening, not a hidden pixel or an HM/League check. Small woodland side map (roughly one route screen + one shrine room; actual layout after map audit), connect to safe route tile; reuse forest/cave tiles, wild encounters appropriate to current progression, hidden ordinary reward. One branching path and a landmark. Simple optional environmental puzzle: three worn symbols on stones in grove, an inscription suggests an ordering by visible contextual clues. Implement as inspectable objects or switches; no external wiki, no one-shot punishment, reset/retry. Provide clue redundancy and clear success feedback. No HM required. Unlock a shrine alcove with a relic and short inscription about a path whose traces persist across time. Avoid revealing Arceus/Titans/Convergence explicitly. Example inscription (original draft): “Even when the path is lost, its echo remains.” 
**E05 — First relic:** working item “Weathered Fragment” (rename after review). Key item or persistent discovery flag; inspectable description, no inventory exploit, no immediate legendary power. Local payoff: modest ordinary item and unusual encounter/research clue, plus durable future lead. If bag full, keep reward retrievable, don't mark it obtained prematurely. No arbitrary required badge gate for first shrine. First larger optional mini-dungeon/branch may follow between Gyms 1–2.

### E06 — Impossible encounter
Proposed scene after shrine or on a deeper branch: a displaced Pokémon of an unfamiliar form briefly appears. Player may investigate/attempt battle; ideally be badly outmatched, possibly white out and recover at nearest Pokémon Center, signalling that not every creature is scaled to them. Don't force loss, remove items/money, or lock a player in a repeated unwinnable encounter. Prefer optional trigger with warning and scripted safe outcome; decide loss/win/catch rules and species before implementation. A player who defeats it or runs should not break story. If a scripted no-capture battle, communicate it diegetically; don't pretend normal balls work. Alternative: a visual encounter first, optional hard battle later. Species candidates to review: a Paradox Pokémon with clear mismatch (e.g. Scream Tail/Iron Valiant) or a subtle otherworldly creature. Avoid overpowered obtainable reward in first minutes. No new form art if existing Gen IX assets suffice. Exact species and battle strength open.

### E07 — Legendary trail
Seed before Gym 1 through the relic, tracks, a scholar's observation or other clue. Do not resolve all mysteries in first area. Target substantial optional payoff near Gyms 3–4, preferably gated by environmental access/knowledge/relic rather than a raw badge requirement. Candidate themes: time-travelling Celebi, a dormant/hidden legendary/mythical, or a special egg. User likes level-1 hatch or a challenging high-level encounter; Manaphy establishes egg precedent. Exact species, encounter method and balance are unresolved. Verify obedience for self-caught Pokémon before relying on badge gating; default games often treat traded/outsider Pokémon differently. Do not assume high-level catch disobeys. If egg used, unique event, explicit hatch mechanics, no repeat farming. Local early reward stands alone even if the later payoff is not yet implemented.

## Between Gym 1 and Gym 2 (next design slice)
Roxanne/Rustboro → Dewford/Granite Cave (and revisit nearby areas where sensible). First meaningful Convergence visitor, subtle emblem echoing montage, not immediately unmasked. Evidence of unusual energy/ancient records; more substantial optional mini-dungeon or shrine extension. Scholar may reappear; first clues gain context. One additional optional puzzle and tangible reward; open species and relic function. Primal hints only (Magma/Aqua interest in energy, weather or archaeological records); let vanilla plot deliver its own reveal. Keep early trainer tactical tutorial from F038.

## Around Gyms 3–4 (later design slice)
Slateport/Mauville, Verdanturf, Fallarbor, Meteor Falls, Mt Chimney and Lavaridge as reached in game. Pay off the early legendary trail, including acquisition/awakening if approved. Clearer evidence of altered timeline. Intercepted communications and research papers link independent regional goals. No need to have all legendary forms or other regions built. Other threads remain accessible earlier if exploration allows.

## Future geography (high-level, not build-ready)
| Player-access order | Possible discoveries (proposals only) |
|---|---|
| Petalburg, Route 104, Petalburg Woods, Rustboro | optional lore fragments, Team encounter implications, scholar |
| Dewford/Granite Cave/Slateport | mural, foreign researchers, first deeper shrine/mini-dungeon |
| Mauville/Verdanturf/Fallarbor/Meteor Falls/Mt Chimney/Lavaridge | early hunt payoff, Draconid records, energy anomalies |
| Desert, Fortree, Lilycove/Mt Pyre | Titan constructs, forgotten seals, souls/rebirth |
| Mossdeep, Sootopolis, ocean, Sky Pillar | cosmic records, primal relics, ancient pantheon evidence, ramifications of weather crisis |
| Sealed Chamber, Faraway Island and other optional islands, secret dimensions | surviving Titans, Mew, otherworldly species, advanced lore and superbosses; availability depends on actual exploration gates |
| League and beyond | original conclusion preserved; remaining high challenge content, unresolved deeper cosmology |
Design by first possible access, not by badge number alone. Revisits should reward changed conditions. No entire mythology withheld until Hall of Fame. Preserve event islands and vanilla legendary access where appropriate; if new quests change them, spec migration and access explicitly.

## Discovery writing and content contracts
- Every clue has ID, author/era, reliability (truth, folklore, hypothesis, intentional lie, echo), location, trigger, prerequisite alternatives, persistence, payoff(s), eventual answer owner and fallback if skipped. Track in feature spec, not a new giant save system.
- Major revelations reinterpret previous discoveries. Example: a “guardian” sealed a danger away rather than keeping treasure from people. Avoid excessive exposition and lore unrelated to gameplay.
- Player may choose not to investigate. No missed-once vital clue; no arbitrary badges if logical access/challenge suffices. Do not promise nonexistent reachable future dungeon without local conclusion. A clue can remain a mystery across releases, but the current slice should feel complete.
- Use existing text boxes and map art; optional notebook/Pokédex lore index may be proposed later if needed; no mandatory new UI. TV and Secret Bases were cut; use direct dialogue, books, signs, lab terminals, existing Match Call/PokéNav only if actually retained, letters, environmental traces and short scenes.
- Rewards include ordinary items, rare species, meaningful new areas, key items, evolution triggers, legendary encounters and challenges. Avoid early economy/balance disruption, forced grinding or punishing exploration.
