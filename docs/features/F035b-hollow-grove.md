# F035b — Hollow Grove and Rift Shard
Status: BUILT with the whole quest on `claude/funny-mccarthy-r6rcqw`; awaiting the owner's end-to-end playtest (D077). As built: see the [full quest spec](F035c-g-relic-questline.md#as-built-2026-12-02-branch-claudefunny-mccarthy-r6rcqw).
Dependencies: F035a, F038, existing woodland map branch.
Owner decision IDs: D056, D058, D069 (hold superseded for F035b by D076), D076, D077.
Branch: feature/F035b-woodland (reconcile with current main; preserve prior work).
Canonical design: [Four-relic trail](../design/ascension-lore/RELIC_QUESTLINE.md), Shrine 1. First shrine and shared encounter integration; [full quest spec](F035c-g-relic-questline.md) governs remaining slices.

## Objective and scope
Finish existing woodland, restore subtle Route 101 access after starter rescue, build seven-stone ring with missing eighth tile, 3 local clue interactions, chime/visual echo, shared F035c Iron Valiant battle and recovery before relic reveal, permanent slab inscription/lead and unique Rift Shard Key Item (24x24, <=16 colours) plus independent Poké Ball x1. No required NPC interaction, no HM/item/badge. Reuse native tiles, existing event scripts, item infrastructure and effects. Keep route traversal, encounter balance and normal Emerald story unchanged.
## Explicit exclusions
No separate standalone E06, no new lore exposition, power/evolution mechanic or new save format. F035c is integrated with F035b; other shrines and finale follow under the full quest spec. Do not expose incomplete warps.
## Acceptance criteria
- [ ] Reach grove via Route 101 west gap before first gym, without HM/badge/item, after starter; can leave safely and re-enter.
- [ ] Seven stones visibly occupy seven of eight ring positions; three clues readable; missing position not compulsory path. Solve by stepping there even without reading clues.
- [ ] Wrong tiles/clue order do not punish or reset; can retry any time. Once solved, reward and inscription stay reachable.
- [ ] One chime and brief anonymous Jirachi echo, then real unbeatable/uncatchable Iron Valiant battle; blackout, local wakeup, full party heal and no penalty. Relic appears only after recovery; control restored, no repeated battle.
- [ ] Text and item icon meet the design's size limits (verify actual pixel width/font too). Rift Shard unique, unsellable, unholdable, nondiscardable, nonconsumable and inert; Poké Ball x1 independent. Failed pickup (full pocket) can be retried; no duplicated items or reward loss.
- [ ] Stable flag/item state after exit/re-enter, save/load, already-progressed saves; no forced cutscene on the main route or blocked vanilla route, no map ID renumbering.
- [ ] Re-readable inscription and lead remain after obtaining relic, even if future trail not released.
- [ ] Owner end-to-end quest playtest accepted before merge; every incremental commit playable according to project gates.
## Technical approach and risks
Review map scripts/layouts and existing branch diff; use established map editor/generation conventions, collision and warp validation, event flag/var and item ID audits. Prefer native object reveal/hide instead of new tiles. Reserve unique IDs per conventions, not arbitrary numbers. Separate solve/encounter-resolved flags and individual pickup flags; set pickup flag only after successful give. If Key Items full, preserve pickup and allow exit. No save struct modifications. Verify palette restoration and object cleanup on leaving/loading. Anonymous Jirachi echo uses native fade/shadow; existing Iron Valiant sprite and scoped battle/recovery per full spec. If missing icon tooling/assets, follow ASSET_REGISTER and owner workflow; use existing stone placeholder only with approval, validate final palette and transparency. Reuse existing debug/checkpoint framework, not a second overworld harness.
## Automated tests and regression
Run exact repository build/test commands and relevant existing suites; add targeted tests where supported (flag/item uniqueness, no double reward, full-pocket retry, save/re-entry, gate and route integrity). Use existing headless overworld shot/checkpoint tooling where suitable, including coordinate-event and reward-state assertions. Report test limitations, known failures vs new failures; no invented results. Add reproducible scripted shrine battle Lab coverage and overworld checkpoint/coordinate-event tests under CLAUDE.md; full battle acceptance in shared F035c–g spec.
## Manual playtest
On Mac run ./scripts/play.sh (or approved existing checkpoint tooling for rapid Route 101 access; provide exact menu/controls and scenario ID if applicable). Fresh start rescue Birch, walk north, find west gap, explore/read clues, step other tiles then missing tile, undergo scripted battle and recovery, inspect slab, collect both rewards, check Bag descriptions, exit and re-enter, save/reload, verify no repeat, walk to Oldale and continue ordinary story. Repeat on an existing save and with full relevant pocket using dev setup. Verify mGBA screenshots, chime, text width, tile collisions, no visual leak; do not commit screenshots/ROMs/saves. Supply owner dashboard playtest steps.
## Resource budgets and save compatibility
Check ROM/map/item/flag allocations, palette and save compatibility using project's current tools; existing save layout unchanged. Keep existing map IDs stable and use approved migration if truly unavoidable.
## Rollback
Keep feature on branch; revert feature commits or disable safely under project conventions before merge if blocked; do not strand existing saves. Main remains untouched until accepted.
## Evidence and acceptance
Not run: documentation only. Claude records commands, hashes, results, skips, owner approval, roadmap/status/changelog/save notes and dashboard handoff after implementation.
