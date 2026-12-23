# Dependency-ordered roadmap

Status key: TODO, ACTIVE, BLOCKED, AWAITING_ACCEPTANCE, DONE, RETIRED, PARTIAL. "DONE (released)" means it shipped in a published release (0.10.0 or earlier); AWAITING_ACCEPTANCE (in main) means merged and waiting for the owner's 0.11.0 playtest (dashboard a056). The Status column is the current state; older notes inside a deliverable's text are history. All entries TODO initially except F000 ready for review. Dependencies are minimum prerequisites; Claude may split work into stable subfeatures after source analysis, recording rationale. Do not reorder foundation without approval. Each feature must be independently runnable after F006; use disabled flags for incomplete mechanics. Do not mark DONE without evidence.

## Approved execution order (owner, 2026-11-26)
Work proceeds strictly in this order; the table below keeps dependencies and descriptions. Owner priority: reach a lean playable MVP quickly, then visible changes.
1. F004a CI speed-up · 2. F002 Mac setup/doctor · 3. F003 build script · 4. F004b test script · 5. F005 mGBA play/status scripts · 6. F005b remove cut features (D011) and reduce to 10 boxes · 7. F006 baseline release 0.1.0 + release script · 8–14. F007–F013 Battle Lab (0.2.0) · 15. F017 feasibility spike (timeline, energy, >4 moves; platform checkpoint) · 16. F014 categorised move menu · 17. F015 talent-tree move data and persistence · 18. F016 move info and Pokédex (0.3.0) · 19. F018 initiative timeline · 20. F019 energy replaces PP · 21. F020 queue/cancel/intervene · 22. F021 AI parity and regression (0.4.0) · 23–27. F022–F026 reactive combat (0.5.0) · 28–32. F027–F031 progression and evolution (0.6.0) · 33–35. F032–F034 campaign (0.8.0) · 36. F038 gripping opening (0.9.0, D053; v1 ends with F038d montage and truck, D057, D060) · 37. F035a Oldale footprints (D062) · 38. F040 battle length tiers (D061) · 39. F038c-2 early tactics trainer · 40. F035b–g complete four-relic quest on a feature branch for integrated owner playtest (D077; F040 dependency for final boss only; preserve F035a) · 41. F039 temporary and stabilised Megas (D059), before the first Key Stone or Mega Stone in the campaign · then further F035 slices in geographic order (Adventure Design). Existing parallel work should be preserved; coordinate the F040 dependency and do not block independent quest slices.

| ID | Deliverable | Depends on | Status (2026-12-16) |
|---|---|---|---|
| F000 | Documentation scaffold review — DONE ([spec](features/F000-scaffold-review.md)) | — | DONE (released) |
| F001 | Upstream audit, pinned baseline, approved integration preserving history — DONE ([spec](features/F001-upstream-integration.md)) | F000 | DONE (released) |
| F004a | CI speed, selective runs, nightly status and badges — DONE ([spec](features/F004a-ci-speed-and-badges.md)) | F001 | DONE (released) |
| F002 | Mac setup and doctor scripts, pinned dependencies — DONE (owner verified on Mac), bundled with F003/F004b/F005 ([spec](features/F002-F005-local-scripts.md)) | F001 | DONE (released) |
| F003 | Reproducible ROM compilation, build script | F002 | DONE (released) |
| F004b | Test script (`scripts/test.sh`) on top of F004a CI | F003 | DONE (released) |
| F005 | mGBA launch, local play and status scripts | F003 | DONE (released) |
| F005b | DONE ([spec](features/F005b-lean-cuts.md)) — Lean cuts: features with upstream switches (Mystery Gift/Event, e-Reader, record-mixing records, Union Room chat, link battle records, Match Call → VS Seeker, Pokémon Jump, Trainer Hill, extra Pokédex flags) and PC reduced to 10 boxes | F005 | DONE (released) |
| F005c | Deep cuts needing map/script edits (Secret Bases, TV, Contests and ribbons, Mail, flavour NPCs, link minigames, Recorded Battle sector). Split from F005b for a faster MVP; must land before F015, which needs the space | F005b | PARTIAL: contests and ribbons cut (F015, F056); Secret Bases, TV, Mail, flavour NPCs, link minigame venues, Recorded Battle sector still TODO (not needed for space so far) |
| F006 | Baseline playable release 0.1.0, smoke test, resource measurements, release script (D017) — ACTIVE ([spec](features/F006-baseline-release.md)) | F004b,F005b | DONE (0.1.0 released) |
| F007 | Battle Lab entry and debug UI — AWAITING_ACCEPTANCE (owner playtest) ([spec](features/F007-battle-lab-entry.md)) | F006 | DONE (released) |
| F007b | Dev checkpoints: story points from the debug menu (D019) ([spec](features/F007b-dev-checkpoints.md)) | F007 | DONE (released) |
| F008 | Both team builders | F007 | DONE (released) |
| F009 | Battle conditions, moves, abilities, items and AI setup | F008 | DONE (released) |
| F010 | Play, edit, restart and exit custom battles | F009 | DONE (released) |
| F011 | Save/load named scenarios and preset registry | F010 | DONE (released) |
| F012 | State inspection, deterministic controls and flags | F011 | DONE (released) |
| F013 | Lab acceptance and stable foundation release | F012 | DONE (0.2.0 released) |
| F014 | Categorised Final Fantasy-style move menu (D015) | F017 | DONE (released) |
| F015 | Move library data/persistence and learning | F014 | DONE (released) |
| F016 | Quick move info and in-battle Pokédex | F015 | DONE (released) |
| F017 | Feasibility spike: timeline, energy (D016), >4 moves, AI time; platform checkpoint | F013 | DONE (spike, D026) |
| F018 | Initiative timeline: order from energy, recovery and Speed | F016 | DONE (released) |
| F019 | Energy replaces PP: costs, regeneration, recovery | F018 | DONE (released) |
| F020 | Queue, cancellation and manual intervention | F019 | DONE (released) |
| F021 | Scheduler-aware enemy AI and full battle regression | F020 | DONE (released) |
| F022 | Defensive move variants and conditional reactions | F021 | DONE (released) |
| F023 | Delayed actions and traps | F022 | DONE (released) |
| F024 | Tactical switch/intercept/pivot | F023 | DONE (released) |
| F025 | Elemental rule engine and conductivity slice | F024 | DONE (released) |
| F026 | Battle pacing and anti-sweep balance | F025 | DONE (released) |
| F027 | Role progression: affinity, move mastery, three-role trees (D039) | F026 | DONE (released) |
| F028 | Branching move evolution interface and data (incl. the visual talent tree screen: a TALENTS item next to SUMMARY, D037, D040) | F027 | DONE (released) |
| F028b | TALENTS move-line redesign (owner mockup B) and the summary moves page by role, 0.7.0 (D044) | F028 | DONE (released) |
| F029 | Mid-battle level evolution | F028 | DONE (released) |
| F030 | Contextual evolution triggers (incl. role-affinity gates, D039). Retired at the 0.6.0 playtest (D042, D043) | F029 | RETIRED (D043) |
| F031 | Permanent Mega and alternate evolution branches (chosen by role mix, D039) | F030 | DONE (released) |
| F032 | Campaign trainer/gym AI and wild balance, difficulty and VS Seeker, 0.7.0 (D046, D047) | F031 | DONE (released) |
| F033 | Boss scenarios, tutorials and progression: tips and bosses 0.7.0; pacing readout 0.7.0, gate tuning after playtest (D049) | F032 | DONE (released); gate tuning follows playtests |
| F034 | Full campaign regression (F034a gym regression built), economy (D050) and polish | F033 | DONE (released) |
| F038 | A gripping opening: changes to the start of the game so it hooks the player quickly, 0.9.0 (D053). a–d DONE (d: montage and truck, D057, #65); owner playtest of the opening v1; c-2 tactics trainer next | F034 | DONE (released 0.9.0, incl. c-2 tactics trainer) |
| F035 | Original quests, exploration and mythology (D056, D058; reference: [lore docs](design/ascension-lore/WORLD_BIBLE.md)). Slices in player order: F035a existing-map clues (E01–E03), F035b Hollow Grove and Rift Shard (E04–E05; D076 lifts D069 hold; [spec](features/F035b-hollow-grove.md)), F035c shared recurring Iron Valiant scripted defeat (D077, E06; replaces standalone D070) and legendary trail seed (E07); then four-relic trail slices below ([design](design/ascension-lore/RELIC_QUESTLINE.md)) | F038 | ACTIVE umbrella: F035a–g released (0.9.0); next lore slice TODO (owner design first) |
| F035d | Whispering Grove / Echo Stone (Gym 1–2; D077 approved). BUILT, awaiting playtest (branch `claude/funny-mccarthy-r6rcqw`) | F035b,F035c | DONE (released) |
| F035e | Twin Shrine / Twin Relic (Gym 2–3; D077 approved). BUILT, awaiting playtest | F035b,F035c | DONE (released) |
| F035f | Forgotten Shrine / Blank Seal (Gym 3–4; D077 approved). BUILT, awaiting playtest | F035b,F035c | DONE (released) |
| F035g | Resonance Stone, Sleeping Vault, layered-HP Iron Valiant boss, Stillwater Hollow, mandatory Jirachi gift and Convergence cave-in epilogue (Gym 3–4; D077; BUILT, awaiting playtest; [spec](features/F035c-g-relic-questline.md)) | F035b,F035c,F035d,F035e,F035f,F040 | DONE (released) |
| F040 | Battle length: one game-wide damage setting (67%) so early battles take at most 4–5 moves per side; higher trainer and gym levels; HP layers for gym leaders and bosses; AI by tier (D061, D063, D068) | F038 | DONE (released 0.9.0); F040d Elite Four teams BUILT (D064 answered by D111), awaiting playtest |
| F041 | Ascension title screen: rift scene, Mega Rayquaza silhouette, clouds, "ASCENSION" banner (D083, A19; BUILT, awaiting playtest; [spec](features/F041-ascension-title-screen.md)) | — | DONE (released 0.10.0) |
| F042 | Omniyena, Mightyena's Dark/Fighting evolution (Lv 36 knowing Counter or its line's upgrade); placeholder art until the owner's sheet (D084, D085; BUILT, awaiting playtest; [spec](features/F042-omniyena.md)) | F015, F027, F029 | AWAITING_ACCEPTANCE (in main; 0.11.0 playtest) |
| F044 | Mega Rapidash (Fire/Flying, Rapidashite) and Solarush (Fire/Electric, from Rapidash or Zebstrika bred from the Day Care cross; Spark Kindler); provisional numbers and placeholder art (Solarush party icon: the owner's art, #135) (D089, D090; BUILT, awaiting playtest; [spec](features/F044-mega-rapidash-solarush.md)) | F039, F015, F027, F029, F037, F011, F042 | AWAITING_ACCEPTANCE (in main; 0.11.0 playtest) |
| F045 | Gorochu (Fire/Electric evolution of Kantonian Raichu using a Fire Stone); the owner's art, provisional numbers (D092, D093; BUILT, awaiting playtest; [spec](features/F045-gorochu.md)) | F011, F015, F027, F037, F042 | AWAITING_ACCEPTANCE (in main; 0.11.0 playtest) |
| F046 | A TM move steps aside when an evolution fills the battle list (its TM goes back to the Bag); Gorochu back to 8 branches (D095; BUILT, awaiting playtest; [spec](features/F046-tm-steps-aside.md)) | F014, F015, F029, F045 | AWAITING_ACCEPTANCE (in main; 0.11.0 playtest) |
| F047 | Talent-tree redesign: planning (D095-3, D096): move-to-move branching, several status moves, battle list of up to 32 moves, teaching rules with requirements; owner designs sample lines in ChatGPT (`docs/design/talent-trees/chatgpt-prompt.md`), then rules are extracted and applied game-wide | F046 | DONE (planning; built as F048–F050) |
| F048 | Talent tree editor: local web app for hand-made trees (shared branches, per-Pokémon mappings, requirements, drafts, auto-populate, save to the game data, playtest ROM in mGBA); runtime node rules (prerequisite moves, role points, fork continuations); Charmander and Pikachu families mapped (D097 provisional; BUILT, awaiting owner review; [spec](features/F048-talent-editor.md)) | F015, F027, F046, F047, F011 | AWAITING_ACCEPTANCE (in main; 0.11.0 playtest) |
| F049 | Battle list capacity 32: up to 32 battle moves / talent branches per Pokémon, a 32-byte per-Pokémon talent block, AI weighs every move, battle heap +8 KB; editor limit 32 with a warning above 16 (D096-1/D096-2; BUILT, awaiting owner playtest; [spec](features/F049-battle-list-32.md)) | F014, F015, F027, F043, F048 | AWAITING_ACCEPTANCE (in main; 0.11.0 playtest) |
| F050 | Full talent roster on the current acquisition routes: every level-up move of every species and form on a tree (or teach-only/excluded with a reason); TM/HM/tutor/egg direct grants jump, lock and commit forks, learned vs skipped tracked; tutors and egg moves teach through the tree (D096 clarification, D098; BUILT, awaiting owner playtest; [spec](features/F050-full-roster.md)) | F015, F027, F046, F048, F049 | AWAITING_ACCEPTANCE (in main; 0.11.0 playtest) |
| F051 | Spike: move-granting gear with mastery, HM field items, tutor requirements (feasibility only; report for owner decision) | F050 | DONE (spike; owner answered D099) |
| F052 | HM field actions become reusable key items (Infinite Fusion style); badge gates and story points unchanged; D080 HM-known bits retired; givers tutor the moves (D100; MERGED, owner testing on main; [spec](features/F052-hm-key-items.md)) | F050, F051 | AWAITING_ACCEPTANCE (in main; 0.11.0 playtest) |
| F052b | Relearning former HM moves after their givers leave: town tutors (Fortree, Mossdeep, Sootopolis, Wanda's boyfriend in Verdanturf) and the Move Master in Ever Grande (D101-8; BUILT; [spec](features/F052b-hm-relearn.md)) | F052 | AWAITING_ACCEPTANCE (in main; 0.11.0 playtest) |
| F053 | PC storage becomes one scrolling list of 270 places (9 boxes' worth, D099-3, D100-5): no box names or numbers, Up/Down scroll a row, Left/Right past the edge and L/R jump a screen; old 10th box emptied into the list on load; after the first PC use an aide gives the Box Link and START gains STORAGE (MERGED, owner testing on main; [spec](features/F053-pc-scroll-list.md)) | F051 | AWAITING_ACCEPTANCE (in main; 0.11.0 playtest) |
| F054 | Battle gear with 1–2 item slots replaces the held item (GAME_DESIGN "Battle gear", D099-1, D101): party-only, PC strips gear to the Bag (A outside battle merged PR #99; B battle BUILT, PR #100; C economy merged PR #101; D gear screens merged PR #102; [spec](features/F054-battle-gear.md)) | F053 | AWAITING_ACCEPTANCE (in main; 0.11.0 playtest) |
| F055 | Move Cores: TMs become worn gear items ("Flamethrower Core") that lend their move and teach it through mastery (D099-2, D101-7, D102); BUILT (D103), owner playtest; [spec](features/F055-move-cores.md) | F054 | AWAITING_ACCEPTANCE (in main; 0.11.0 playtest) |
| F056 | Contests closed (D011): the Contest Hall takes no entries, contest ribbons can't overwrite talent and energy data, the old-save migration also covers the Day Care (BUILT). F056b (D106, D107): the Hall's door is locked "for maintenance", with a doorman, crates and notices; the Safari Zone no longer needs a Pokéblock Case (BUILT; [spec](features/F056-contests-closed.md)) | F015, F019, F027 | AWAITING_ACCEPTANCE (in main; 0.11.0 playtest) |
| F057 | Safari Zone without Pokéblocks (D108): Ball / Bait / Rock / Run; Bait lowers the flee chance, Rock raises it; feeders do nothing (BUILT; [spec](features/F057-safari-bait-rock.md)) | F056 | AWAITING_ACCEPTANCE (in main; 0.11.0 playtest) |
| F058 | Talent trees carry saves over tree changes (D109): tree versions, saved version, automatic remap on load (same move, closest match, pull back as a last resort; no prompts) (BUILT; [spec](features/F058-talent-tree-migration.md)) | F049, F050 | AWAITING_ACCEPTANCE (in main; 0.11.0 playtest) |
| F028c | TALENTS and summary polish (owner feedback; [spec](features/F028c-talents-polish.md)) | F028b | DONE (released) |
| F037 | Debug give tools: item search and Mega kit ([spec](features/F037-debug-give-tools.md)) | F029–F031 | DONE (released) |
| F043 | One move list grouped by action ([spec](features/F043-single-move-list.md)) | F034 | AWAITING_ACCEPTANCE (in main; 0.11.0 playtest) |
| F060 | 0.11.0 playtest fixes, first batch (D112): move list padding and colours, last move remembered, Running Shoes from Mom, Hollow Grove one entrance, gear cog and GIVE/TAKE box, PC wrap, Mega glow, Mega Rapidash sprites ([spec](features/F060-playtest-fixes-0110.md)) | F043, F053, F054d | BUILT (PR; owner check in a056) |
| F061 | Branch choice screen with move comparison (battle, Rare Candy, evolution) and PC scroll bar (D113) ([spec](features/F061-branch-choice-pc-scrollbar.md)) | F060 | MERGED (scroll bar accepted; branch screen on main for owner test) |
| F062 | Talent trees: clean slate (every move at its own level) and "Copy tree from" another form (D114) ([spec](features/F062-talent-clean-slate-copy.md)) | F048, F050, F058 | MERGED (#118, #120, 2026-12-17); waits on owner playtest on main |
| F063 | Playtest round after F061 (D115a): Hollow Grove map name, Mega names in energy-battle messages; debug Find egg… and Role points… ([spec](features/F063-playtest-round-debug-eggs.md)) | F035b, F037, F060 | MERGED (#119, 2026-12-17); waits on owner playtest on main |
| F064 | Playtest round: PC wrap, Core fit, deposit question, gear slots, Mega button, checkpoints, grove fixes (D115) ([spec](features/F064-playtest-round-2.md)) | F053, F054, F055 | MERGED (#121, 2026-12-17); waits on owner playtest on main |
| F065 | Egg moves defined in the talent tree: Egg and Egg only node flags (D115-3) ([spec](features/F065-tree-egg-moves.md)) | F050, F062, F064 | MERGED (#122, 2026-12-17); waits on owner playtest on main |
| F066 | Ability growth lines; hatched Pokémon keep inherited abilities (D116) ([spec](features/F066-ability-growth-lines.md)) | F027, F044, F048 | MERGED (#122, 2026-12-17); waits on owner playtest on main |
| F067 | Role growth outside level-ups is announced (Bag role items, debug Role points) ([spec](features/F067-role-growth-messages.md)) | F027, F034b, F063 | SUPERSEDED by F071 (D121); was MERGED (#125, 2026-12-18); waits on owner playtest on main |
| F068 | Moves the tools could not read go back on the trees (D119) ([spec](features/F068-restore-unread-moves.md)) | F048, F058, F062b | MERGED (#128, 2026-12-23); waits on owner playtest on main |
| F069 | Battle heap: no out-of-memory crash on terrain and big move animations (owner playtest crash, Mega Raichu X → Solarush) ([spec](features/F069-battle-heap.md)) | F049, F044 | DONE (PR #131) |
| F070 | Talent editor: every Pokémon has its own tree; Copy from kept; Inspector Grows into (D120) ([spec](features/F070-independent-trees.md)) | F048, F062 | DONE (PR #130) |
| F071 | Remove roles: levels plus prerequisites gate talent nodes, player always picks at forks, no EVs, editor without roles (D121) ([spec](features/F071-remove-roles.md)) | F027, F048, F061, F070 | MERGED (#132, 2026-12-22); waits on owner playtest on main |
| F072 | Taught move chains grow only into moves the Pokémon can learn (owner playtest: Ponyta Lv 48–50) ([spec](features/F072-chain-learnable.md)) | F046, F071 | MERGED (#133, 2026-12-22); waits on owner playtest on main |
| F073 | PC box data panel names a Mega in full ("/Mega Rapidash"; M. when too wide) (owner playtest) ([spec](features/F073-pc-mega-name.md)) | F034c, F044 | MERGED (#134, 2026-12-22); waits on owner playtest on main |
| F059 | Release save check: a save made on the last release must load on the new build with the same Pokémon and money; release script step and GitHub workflow ([spec](features/F059-release-save-check.md)) | F058 | AWAITING_ACCEPTANCE (in main) |
| F039 | Temporary in-battle Mega, attunement and stabilisation on level-up (D059); Steven's Route 120 gifts, Southern Island Lati and Mega Bracelet, the roaming Lati, ORAS stone locations (D071, D073–D075). Built, PR open, owner playtest pending. F039e: the 45 later-generation stones and Rapidashite placed in post-League areas (BUILT, [spec](features/F039-megas.md)) | F031, F038 | DONE (released 0.9.0); F039e later stones AWAITING_ACCEPTANCE |
| F036 | Energy items and battle timing polish (Leppa Berry restores energy; per-holder effect timing proposal), 0.7.0; F036b: Leppa from the Bag and energy wording (BUILT) | F019 | DONE (released 0.7.0); F036b Leppa AWAITING_ACCEPTANCE |

Milestone releases: F006 baseline; F013 foundation; F016 expanded commands; F021 dynamic combat; F026 reactive combat; F031 evolution/mastery; F034 integrated campaign. F035 open-ended. Assess scheduler and move-library feasibility during F001, before investing; escalate if GBA constraints undermine vision.


D077 authorises all F035b–g quest slices for end-to-end playtest. Verify IDs against live branches; split F035g into stable subfeatures if useful. Implementation dependencies are not player prerequisites. Integrate F040 HP layers before final boss; independent shrine/map work may proceed while that dependency is pending. Preserve other feature decisions and keep main playable. Do not require intermediate subjective acceptance before completing the quest on its feature branch; seek owner acceptance of the full quest before merging gameplay to main.

## After the 0.11.0 playtest (not yet specified; owner plans the next round first)
Candidates, none started. The owner is planning the next round of work (with ChatGPT) before giving build instructions here; nothing below is approved.
| Candidate | Source | Needs first |
|---|---|---|
| Late-game teams with several permanent Megas (Ascension Megas stay Mega, so a late team could be all Mega) | D111-3 | revisit after the playtest |
| Bosses with two-slot themed gear (e.g. Life Orb + Leftovers) | D111-4; changes D101 G5 (opponents: basic gear only) | owner decision, engine work (opponents have no second slot today) |
| Optional super-boss tier, the strongest AI and most XP | D063, D081 | design |
| Next F035 lore slice, in geographic order | F035, Adventure Design | owner design (ChatGPT) |
| Rest of F005c deep cuts (Secret Bases, TV, Mail, flavour NPCs, link venues, Recorded Battle) | D011 | owner priority |
| Safari Zone overhaul | D108 ("for now") | owner design |
| A new use for the Contest Hall building | D106 | owner design |
| Doubles battle HUD art | F040 follow-up | art |
| Smarter opponent energy use | F019/F021 follow-up | only if the playtest shows opponents running dry |
| Lanette's research notes still mention boxes and 420 Pokémon | D101-10 | text pass |

## Provisional items awaiting the owner's review
Built with Claude's proposals; each stays as it is until the owner confirms or changes it. Details are in the decision or spec named.
| Item | Where | Decision |
|---|---|---|
| Omniyena numbers and learnset (tuned once, D088) | F042 | D085, D088 |
| Mega Rapidash and Solarush numbers, encounters, Rapidashite location | F044 (a055, a057) | D090 |
| Gorochu numbers, talent paths, placement | F045 (a058, a059) | D093 |
| Talent editor rules; Charmander and Pikachu sample trees | F048 | D097 |
| Full roster mapping and direct-grant rules | F050 | D098 |
| Gear names, species lists, prices, smithy cost, drop places | F054 | D101 |
| Core labels (USES / MASTERED / CAN'T USE / OUTGROWN), gem colours | F055 | D103, D104-3 |
| Where the 45 Legends: Z-A Mega Stones and Rapidashite are found | F039e | D074-3 |
| Contest Hall wording, doorman and crates | F056b | D106, D107 |
| Safari numbers: Bait ÷4 and Rock ×2 flee chance | F057 | D108 |
| Save-update scoring (same move, closest match, pull back) | F058 | D109 |
| Gym and boss gate tuning | F033 | D049 |
| Mom's Running Shoes line, gear cog icon, Mega glow, Mega Rapidash back zoom and icon, Route 101 NPC spots | F060 | D112 |
| Branch choice screen layout and wording, PC scroll bar look, evolution asking only for unsettled forks | F061 | D113 |
| Elite Four and Champion species, items, levels and which Mega each ace uses | F040d | D111 |

## Outstanding owner decisions
| Decision | Question | Where |
|---|---|---|
| Playtest a056 | 46 items for 0.11.0 (then release 0.11.0, the first release whose saves carry forward) | dashboard a056 |
| Next round of work | what to build after 0.11.0 (see the candidates above) | owner, planned outside this repo first |
