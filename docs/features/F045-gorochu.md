# F045 — Gorochu
Status: TODO. Proposed combat tuning captured for implementation and owner playtest.
Dependencies: F011 (Battle Lab), F015/F027 (Talents and progression), F037 (dev tools), F042 (custom species registration).
Owner direction: Develop Gorochu for Ascension, with Fire/Electric typing and a Fire Stone evolution from Raichu.
Branch: `docs/gorochu-design`.

## Objective and scope

Add Gorochu as a permanent species evolution from Kantonian Raichu using an ordinary Fire Stone through the Bag, at any level. Retain the Pikachu → Raichu Thunder Stone route. Alolan Raichu and Mega forms are ineligible. Check normal rejection, cancel and item consumption behavior and use the existing evolution pipeline. Preserve any Raichu Mega routes supported by the branch. The comparison below does not imply importing either Mega form.

## Combat design

Use existing abilities and move data. Slots are Static, Flash Fire and hidden Reckless. Confirm the existing ability-slot behavior through evolution. Recoil moves use existing Energy, initiative and recoil rules. Gorochu's slower Speed and 4× Ground weakness offset its high physical Attack and improved physical bulk.

| Pokémon | HP | Attack | Defence | Sp. Atk | Sp. Def | Speed | Total |
|---|---:|---:|---:|---:|---:|---:|---:|
| Pikachu (modern) | 35 | 55 | 40 | 50 | 50 | 90 | 320 |
| Kantonian Raichu (modern) | 60 | 90 | 55 | 90 | 80 | 110 | 485 |
| Alolan Raichu | 60 | 85 | 50 | 95 | 85 | 110 | 485 |
| Mega Raichu X | 60 | 135 | 95 | 90 | 95 | 110 | 585 |
| Mega Raichu Y | 60 | 100 | 55 | 160 | 80 | 130 | 585 |
| Gorochu (Ascension proposal) | 75 | 130 | 80 | 90 | 75 | 90 | 540 |

Reference: [Raichu and Mega base stats](https://bulbapedia.bulbagarden.net/wiki/Raichu#Base_stats), [Pikachu base stats](https://bulbapedia.bulbagarden.net/wiki/Pikachu#Base_stats).

| Level | Moves |
|---|---|
| Evolution | Fire Punch |
| 1 / reminder | Thunder Punch, Thunder Wave, Quick Attack, Tail Whip |
| 12 | Fire Fang |
| 16 | Spark |
| 20 | Bite |
| 24 | Flame Charge |
| 28 | Discharge |
| 32 | Will-O-Wisp |
| 36 | Crunch |
| 40 | Wild Charge |
| 44 | Flamethrower |
| 48 | Flare Blitz |
| 54 | Volt Tackle |

These levels describe the learnset. Specify the corresponding Talent paths for the current Ascension rules and verify that Fire Punch and the immediate Thunder Punch reminder remain usable in regular play. Inherit compatible Raichu lines using the repository's existing evolution mapping. Preserve learned moves and eligible investment when the species changes. Check late evolution and prior-level move eligibility so evolving late cannot lock the player out of the intended kit. Record any move replacement or access difference required by the Talent system.

## Sprite deliverables

Source: the Gorochu sprite-sheet draft generated in the design chat. Top row: front battle, rear battle, party icon. Middle: idle down, left, right, up. Bottom: two walk frames for each direction in the same order. Obtain the source PNG from the owner or the chat asset handoff. Use the existing repo conversion workflow, with F042 and F044 as precedents. The draft's battle ears reach the top boundary, so inspect and repair cropping as needed. Extract clean silhouettes and check native canvases, indexed palettes, anchors, walking alignment and in-game readability. Confirm whether the engine needs two party frames, a separate follower set, or a shiny palette. Record any temporary assets as such.

## Remaining design choices

- Talent slots, branches, defensive coverage, thresholds and pre-evolution mappings. Propose a first pass using the current Raichu data. Keep any provisional data documented for playtest.
- Whether the existing Hoenn Pikachu and Fire Stone placements provide the intended first opportunity. Audit existing availability and report the earliest point. Any new placements, hints or NPCs are a separate design decision.
- TM, tutor and egg move policy, plus Pokédex copy, category, height, weight, cry and any required metadata. Use repo precedents and record provisional defaults. Allocate species and Pokédex IDs from the actual implementation branch, including checks for concurrent additions.
- Final sprite assets and any required alternate variants. Use temporary assets only if clearly marked and separately listed for art follow-up.
- Playtest balance for Reckless combined with 130 Attack and both late recoil attacks. Compare Gorochu with other physical attackers under the current Energy and timeline rules.

## Acceptance criteria

- [ ] The normal Bag flow previews and evolves an eligible Raichu, consuming one Fire Stone only on successful evolution. Cancellation and ineligible species preserve the stone.
- [ ] Evolution preserves relevant Pokémon data and Talent progress, offers Fire Punch and enables Thunder Punch through the available reminder flow.
- [ ] Stats, typing, slots and learnset match this spec. Assets render in battle, party and supported overworld views. Existing Pikachu and Raichu routes still work.
- [ ] A reproducible Battle Lab scenario tests offensive and defensive matchups, including Ground and the ability slots. The normal Bag path is verified separately in a disposable campaign save.
- [ ] Report build, targeted tests, baseline regression, budget checks, exact playtest commands and any skips.

## Save compatibility and rollback

Append IDs under existing custom-species conventions without renumbering live IDs. Check old saves, evolved Gorochu in party and PC, and save/reload. Verify dex bounds and asset tables. Avoid adding saved state for item evolution. Keep the feature on its branch pending acceptance. Assess saves containing Gorochu before rolling back to a build that lacks the species.

## Evidence and acceptance

Design only. No implementation, build or playtest evidence yet.
