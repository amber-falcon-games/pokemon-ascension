# F035c–g — Echoes of the Forgotten: complete quest
Status: BUILT on `claude/funny-mccarthy-r6rcqw` (with F035b), AWAITING the owner's end-to-end playtest (D077). Not merged. Dependencies: F035a, F035b existing woodland, F038, F040 layered HP for final boss only. Branch: preserve feature/F035b-woodland and reconcile current main/feature branches; work in stable stacked increments.
Canonical design: [RELIC_QUESTLINE](../design/ascension-lore/RELIC_QUESTLINE.md). F035b [local spec](F035b-hollow-grove.md). D077 supersedes older scope restrictions. IDs can be subdivided after audit.
## Objective and scope
Build the full quest, 4 independent puzzles, shared scripted Iron Valiant defeat, four relics, all-four resonance entrance, cave exploration, real Iron Valiant boss, slash passage, sleeping Jirachi, wish home, mandatory party gift, player teleport, observer-only Convergence device/cave-in epilogue, final exterior reveal. No new region, global quest UI, mandatory main-story gate, later Iron Valiant capture, global damage changes, wish mechanic or wider lore revelations.
## Delivery order
1. Reconcile docs, branch state, flags/items/maps, available assets, checkpoint and test infrastructure. F035b/c: finish woodland and reusable scoped encounter/recovery, one complete shrine playable.
2. F035d–f in geographic progression (Whispering, Twin, Forgotten), each fully playable and independent. Audit natural access, clue directions and all items.
3. F035g-a: resonance gate and cave maps, safe routing; until boss ready do not expose incomplete chamber/warps in release.
4. F035g-b: integrate verified F040 boss layers; true Iron Valiant boss, persistent slash passage.
5. F035g-c: inner sanctum, awakening and wish, mandatory gift/party swap, teleport and observer epilogue, permanent closure.
6. Full regression, natural and debug end-to-end playthrough, dashboard and owner acceptance. Do not merge gameplay before acceptance; no ROM/saves/screenshots committed.
## Acceptance criteria
- [ ] Four local solutions match design; no required NPC visits or previous relic; correct clue text fits font; accessible by proposed Gym 3–4 geographic progression; no main story bypass.
- [ ] Each solve reveals Jirachi echo then real Iron Valiant battle BEFORE relic; no relic accessible until local recovery. Cannot win/catch/escape intended resolution; scoped behavior covers overlevelled/OHKO/recoil/status/ability/forced-switch edge cases. Bounded short duration even with six Pokémon. No XP/EV/money/item loss, party healed, no Centre warp. No replay after resolution. Ordinary rewards and clues independent; pickup failure retryable.
- [ ] All four actual relics required to open stone; partial combinations fail clearly, no consumption, open persists. Outer cave has strong wilds and safe exits; no unfinished warp. Actual clue directions discoverable.
- [ ] Final Iron Valiant genuinely winnable with F040 HP layers and existing boss AI; cannot catch; loss/escape retryable and no victory flag; no forced loss logic leaks from shrine fights. Victory alone reveals passage; repeat visits skip boss. Tune and report levels/moves/layers vs realistic Gym 3–4 party.
- [ ] Victory scripted slash animation/sound/shake, persistent new passage, Iron Valiant walks into sanctum; player can follow without Surf. Sleeping Jirachi in pool, IV at edge, nonverbal interaction. No wild encounters inside.
- [ ] Interact with Jirachi, relics pulse, it awakens; light appears, Iron Valiant returns home and disappears. Jirachi then mandatorily joins active party. With 1–5 party members, direct add; with 6, player explicitly selects party member for PC, cancellation returns to selection and cannot skip acquisition. Preserve full boxed data. Full PC + full party preflight before irreversible scene, allow leave and return; no forced release, no loss, no duplicate gift. Pokedex and met data correct.
- [ ] After gift, teleport player away; spectator camera still in sanctum, no player actor/input. Convergence NPC enters, speaks, approaches exact residual rift, notes still open, activates device, light/shake/cave-in, final dialogue, fade THEN exterior player at safe external cave entrance. No earlier exterior flash, no player dialogue or theft. Restore controls/camera/music, correct party. Inner passage permanently blocked; outer cave remains accessible.
- [ ] State robust after map transitions, normal save/reload, legal interruptions, older saves and out-of-order exploration; no repeat cutscenes/rewards, impossible map destinations or release debug bypass. No required missable items in closed sanctum.
## Technical approach / risks
Use existing map/event/item and party/PC APIs, isolated scripted battle types/outcome routing, unique flags and idempotent map init. Audit resource allocations, palette/transparency, actual engine text widths, save fields and existing battle lab/checkpoint contracts. No global modifications to damage or whiteout. Preserve old save/map/item IDs. Handle storage failure atomically: preflight before awakening, commit gift exactly once, resume aftermath without duplicate. No skip/cancel leaving locked controls; respect existing engine interruption restrictions. Existing graphics/field effects first; only four 24x24 <=16-colour relic icons anticipated; supply precise asset prompts if genuinely missing, owner approves substitutions. Keep observer scene visually distinct from player experience, do not mark player as knowing it.
## Automated tests and regression
Run documented build/test commands and full relevant CI suite, record exact hashes, results, known failures, skipped tests. Add shared battle contract tests (unwinnable/capture block/restore and all outcome paths), real boss lab scenario (victory/loss/HP layers, no shared defeat leak), item/flag and map/warp tests, PC full/swap data preservation, gift idempotence and epilogue/closure checks. Use existing headless gbashot/checkpoint tooling for each local puzzle and full storyline; test camera and text manually if not automatable. Provide normal campaign regression and resource measurements. Do not claim unrun tests.
## Manual playtest
On Mac ./scripts/play.sh; provide exact current controls and checkpoint menu routes. Natural route from starter rescue → Hollow → normal campaign to later sites → resonance → cave → boss → sanctum → full epilogue → exterior. Provide dev-only checkpoints for each shrine, all-relic gate, realistic boss team, full party/available PC, full storage edge and post-completion state, plus one chained end-to-end route. Ensure checkpoints don't fake required flags when testing full sequence. Use ./scripts/play.sh --scenario <actual lab ID> for true boss. Test leaving/revisiting, wrong puzzle inputs, different order, full pockets, capture attempts, overlevelled player, final boss loss/retry, party swap and return attempts. Owner dashboard screenshots and precise steps; no screenshot/ROM/save committed.
## Resource budgets, save compatibility and rollback
Use existing save fields where possible, never renumber map/item IDs. Audit actual capacity and migration, preserve Pokémon custom fields when boxing. No global battle behavior changes. Feature branch/stack remains independently runnable; disable incomplete entrances and revert stable subfeature if necessary. Keep main untouched until owner accepts full quest. Document any actual blockers, proposed tuning deviations and remaining questions.
## Evidence and acceptance
Documentation only at authoring; no tests executed. Claude records evidence, updates PROJECT_STATUS/ROADMAP/DECISIONS/CHANGELOG/SAVE_COMPATIBILITY/ASSET_REGISTER/dashboard, reports actual commands and test outcome; owner approves integrated gameplay before merge.

## As built (2026-12-02, branch `claude/funny-mccarthy-r6rcqw`)
The whole quest is on one branch, stacked on `feature/F035b-woodland` (the woodland map) and `feature/F040-battle-length` (HP layers). Decision numbers: the design's D072/D073 are **D076/D077** (main had taken D072–D075 meanwhile).

### Feature IDs
F035b Hollow Grove · F035c shared Iron Valiant shrine encounter · F035d Whispering Grove · F035e Twin Shrine · F035f Forgotten Shrine · F035g Resonance Stone, Sleeping Vault, boss, Stillwater Hollow, Jirachi, Convergence scene and closure. All share one branch because the owner playtests them together.

### Sites (chosen after a map audit; the design's sites were proposals)
| Shrine | Where | Gate in practice | Ordinary reward |
|---|---|---|---|
| Hollow Grove | West of Route 101 (both west gaps), the existing woodland map redone | Starter only | Poké Ball |
| Whispering Grove | South of Dewford Town: its beach continues south to a pond | Mr. Briney's boat (after Gym 1) | Potion |
| Twin Shrine | South of Route 117 (its south-edge gap west of the Day Care) | Reaching Mauville (after Gym 2) | Repel |
| Forgotten Shrine | South of Route 112, through a new gap in the fence and trees below the main path | Route 112 (Rock Smash on Route 111, after Gym 3) | Antidote |
| Resonance Stone / Sleeping Vault | Route 112, the rock ridge beside the path (stone at 25,49; door at 27,48) | Route 112; all four relics | Vault items: Revive, Moon Stone, Super Repel; hidden Star Piece, Full Heal |

Clues point at real places: Hollow ("Others fell where the earth grew warm" → Mt Chimney's foothills); Whispering ("Between two still waters, on the road of flowers, the stones are twinned" → Route 117's two ponds and flower beds); Twin ("Seek the stones with no names, beyond the road north" → north of Mauville, Route 112); Forgotten ("It waits by the road below the smoking mountain, against the rock" → the ridge on Route 112's path).

### Shared encounter (F035c), scoped
Flags `FLAG_ASC_SHRINE_BATTLE` and `FLAG_ASC_IV_BATTLE` are set only for the battle (src/ascension_relic_quest.c):
- Iron Valiant Lv70, 31 IVs, its own moves (Moonblast, Close Combat, Psycho Cut, Night Slash), no Dynamax or Tera.
- Each of its hits takes 40% of the target's max HP; its own HP never drops below 1 (all sources, in `Cmd_datahpupdate`).
- The battle ends, lost, at the player's first faint or before the player's fourth action. No white-out text, no money, no Bag, no catching or running (expansion's `WE_FLAG_NO_CATCHING`/`WE_FLAG_NO_RUNNING` mapped to the quest flag).
- The party is copied before and copied back after, then healed: experience, effort, role growth, items, forms and evolutions from the battle are discarded. Any outcome leads to the same recovery.
Glimpses grow clearer: a flicker beyond the slab; a reflection on the pond; an outline in one courtyard; a still shape behind the rock. Iron Valiant arrives differently each time: suddenly; watching first; looking the shrine over; hesitating.

### Boss and finale (F035g)
- Boss: Iron Valiant Lv30, 3 HP layers (F040, via a scripted-encounter hook in `Ascension_SetOpponentHpTiers`), boss-tier AI (F040 tiers), moves Dazzling Gleam, Psycho Cut, Low Sweep, Night Slash (Assault), Detect (Defence), Swords Dance, Thunder Wave, Electric Terrain (Tactics; terrain powers its Quark Drive). Uncatchable, no running. A loss: no money, recovered on the spot, retry. Only a win opens the passage.
- Jirachi Lv25 (the checkpoint party at this point is 27–29). Given with `givemon` (Pokédex and met data as a gift); with a full party the native party menu picks who goes to the PC (cancel re-asks); with party and PC full nothing starts.
- Owner direction (2026-12-08): Iron Valiant is never named to the player. In its battles its nickname is "Pokémon" ("You encountered a wild Pokémon!"), and these battles don't mark it seen in the Pokédex. The observer names it for the audience: "So that's how it works. Iron Valiant was able to pass right through the rift." Only then is it marked seen in the Pokédex (owner, 2026-12-08).
- After the gift the player is hidden, the camera stays, "???" (the montage's observer sprite, WOMAN_5) enters, speaks, uses the device, the roof falls, fade, and the player is outside the Vault door on Route 112.
- Closure: `FLAG_ASC_SANCTUM_SEALED` turns the passage to rubble on every load of the Vault; the Vault itself stays open. Relics are kept. Birch has one optional line afterwards.

### State (save compatibility)
Flags 0x4C0–0x4E1 (were unused), items 874–877, six maps appended to map group 0, no save-structure change. See SAVE_COMPATIBILITY.md.

### Evidence
- Build at 2a72bbb89a: `./scripts/build.sh` and `./scripts/build.sh --release` both succeed (dev EWRAM 83.02%, +616 B for the party copy; ROM 81.21%). Automated: `./scripts/test.sh test/ascension/relic_quest.c` 11/11 passed; full `./scripts/test.sh` 5,582 passed, 0 failed, 19 known-failing (the baseline's). A first full run failed three AI thinking-time tests by one frame each: the shrine hook ran inside every AI damage estimate; fixed with a one-byte fast path (the same three then passed). `python3 tools/ascension/lab_scenario.py check lab/scenarios/*.json`: 14 scenarios ok.
- Headless (gbashot, dev ROM, from the Relic quest checkpoints): each shrine's solution triggers its scene and battle; the shrine battle ends after Iron Valiant's second hit with "Everything went white…"; the party log shows level, experience, role affinity and money identical before and after; the relic and reward appear and are picked up; stepping on the solved tile again does nothing; the Resonance Stone opens the ridge; the boss win opens the passage (scratch ROM with a Lv3 boss); a boss loss keeps money and the boss can be fought again (scratch ROM with a one-Pokémon party); Jirachi joins with 5 and with 6 in the party (Marshtomp sent to the PC through the party menu); full storage refuses; the Convergence scene plays and ends outside the Vault; the completed state shows rubble and no Iron Valiant. Scratch ROMs were never committed.
- Relic icons: the owner's four icons (A11/A15), checked in the Bag headlessly.
- Not yet checked by a person: pacing, text fit on hardware, sound mix, overall feel. That is the owner playtest.
