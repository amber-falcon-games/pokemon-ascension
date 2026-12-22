# Save compatibility

No engine or save schema yet. F001/F006 establish upstream layout, capacity and baseline. Before any persistent change record old/new version, affected data, compatibility, migration/rollback and tests. Never silently overwrite incompatible saves. Preserve backups and distinguish emulator save states from game saves. Use isolated debug/Lab saves; Lab battles must not mutate campaign. Version scenario schemas separately. If compatibility cannot be retained, request approval and clearly document restart requirements before merging. No save binaries committed.


## Measured upstream headroom (expansion/1.17.2, F001 audit)
SaveBlock2 84 B free of 3,968; SaveBlock1 304 B free of 15,872; PokemonStorage 1,568 B free of 35,712; SaveBlock3 ≈1,620 B free of 1,624 (default config). All 32 flash sectors are allocated (two 14-sector slots, Hall of Fame, Trainer Hill, Recorded Battle). Consequence: persistent per-Pokémon additions (e.g. extra stored moves) are effectively impossible for boxed Pokémon; prefer data-derived state. Lab scenario storage must reuse a debug-only sector or live outside the save; to be designed in F011.

## Layout history
| Version | Change | SaveBlock1 | SaveBlock2 | PokemonStorage | Migration |
|---|---|---|---|---|---|
| upstream 1.17.2 | baseline | 15,568 | 3,884 | 34,144 | — |
| F005b (pre-0.1.0) | link/e-Reader data freed, extra Pokédex flags freed, 14 → 10 PC boxes | 14,160 | 2,544 | 24,504 | none: no released saves; dev saves must start a new game |
| F015 (dev builds, behind `ASCENSION_MOVE_LIST`) | per-Pokémon talent data in existing fields, sizes unchanged: branch choices in 16 upstream spare bits (`talentChoicesA–D`); TM jumps in Cool/Beauty/Cute; two joined global chains in Smart/Tough and Sheen plus the Cool/Beauty/Cute ribbon tiers (contests are cut, D011/D027; contest and Pokéblock writes are off while the flag is on) | 14,160 | 2,544 | 24,504 | see note below |
| F019 (dev builds, behind `ASCENSION_COMBAT`) | energy kept between battles as fatigue (0–100% of max spent, 7 bits): Smart and Tough ribbon tiers + Artist ribbon (contests cut). With the overhaul on, the reused contest ribbon fields don't count as ribbons (summary, PokéNav) | 14,160 | 2,544 | 24,504 | as F015 |

**F015 note.** A 0.1.0/0.2.0 save stays loadable, but a Pokémon fed Pokéblocks or holding contest ribbons would have those values read as talent data once the move library is on. Release builds keep it off, so this matters only for dev builds today. The one-time migration that clears those fields in old saves is F027's (`FLAG_ASCENSION_SAVE_MIGRATED`); F056 added the Day Care and the retired 10th box to it and stopped contest ribbons from being written. F056b (a door trigger and new NPC and crate objects in Lilycove and the Contest Lobby, no flags) changes nothing in the save.

| F027 (behind `ASCENSION_MOVE_LIST`) | role affinity (3 x 8 bits) and mastery pips (8 x 3 bits) in the six EV bytes; EVs are derived from affinity | 14,160 | 2,544 | 24,504 | once per save on continue (`FLAG_ASCENSION_SAVE_MIGRATED`, was unused flag 0x20): old EVs become affinity (Assault = (Atk + Spe + SpA) / 2, Defence = (HP + Def + SpD) / 2), mastery is cleared, and the contest stats, contest ribbons and talent choices are cleared (the F015 note). New games are marked migrated. Dev saves that already used the overhaul lose their TM jumps and choices once |
| F044 (Mega Rapidash, Solarush) | `unused_1E` in each Pokémon's header becomes `ascSparkKindler` (inherited Spark Kindler, D089); `daycare.offspringPersonality` (written by nothing upstream) holds the cross's stored roll as `0xF044xxxx`; new ids appended (species 1574/1575, item 878, ability 320, National Pokédex 1027 within the existing flag arrays) | 14,160 | 2,544 | 24,504 | none: old Pokémon read as not eligible; an old pending egg reads as not rolled and rolls when collected. Rollback: a saved Solarush, Mega Rapidash or Rapidashite becomes invalid |
| F045 (Gorochu) | new species id appended (1576, National Pokédex 1028 within the existing flag arrays); no saved state for the Fire Stone evolution | 14,160 | 2,544 | 24,504 | none: old saves load unchanged; a Raichu in one can now evolve. Rolling back to a build without Gorochu reads a stored Gorochu (party or PC) as an invalid species |
| F046 (TM move steps aside) | no layout change: an evolution clears a TM join (contest bytes, F015) that no longer fits, and may add a TM to the Bag | 14,160 | 2,544 | 24,504 | none. Gorochu's slot 2 is Normal Status again (Fire Punch moves to slot 8): a Gorochu saved on an F045 build (unreleased) that had a TM move in its spare 8th place keeps it there, over Fire Punch, until the TM move is taught again over another move |
| F049 (battle list capacity 32, D096) | each Pokémon (`struct BoxPokemon`) gains `ascTalent[32]`, one byte per talent branch (choice 2 bits, TM jump 3 bits, mastery pips 3 bits): 80 → 112 bytes (`struct Pokemon` 100 → 132). Branch choices, TM jumps and pips no longer live in `talentChoicesA–D`, Cool/Beauty/Cute or the Speed/Sp. Atk/Sp. Def EV bytes; two bits of `talentChoicesA` hold the TM joins' slot high bits. Recorded Battle's per-battler record shrinks (cut feature, D011); the link block buffer grows to 0x120 bytes (two Pokémon per block) | 14,416 | 2,544 | 34,232 | none (D096-2, owner restarts): a save from an earlier build does not load correctly (every boxed and party Pokémon moved). Start a new game. Rollback: an F049 save does not load in older builds |
| F050 (full roster, direct grants, D098) | no size change: `talentChoicesB/C/D` (10 spare bits since F049) hold "skipped by a grant" per tracked requirement move (`MON_DATA_ASC_SKIPPED`). New trees: 1,567 new branches; 81 evolutions' later branches move back one place (a branch added to the pre-evolution comes first) | 14,416 | 2,544 | 34,232 | none (D096-2): an F049 save loads, but its Pokémon of the changed species may show progress on the wrong branch. Start a new game. Rollback: an F050 save loads in F049 builds (spare bits ignored) |
| F058 (talent tree versions, D109) | no size change: `VAR_ASCENSION_TALENT_VERSION` (0x408B, was unused) holds the talent-tree version the save was made with; new games are stamped | 14,416 | 2,544 | 34,232 | on every load where the save's version is older than the ROM's: Pokémon of species whose tree changed (party, PC, Day Care, retired box, fusion storage) are remapped automatically (same move, closest match, pulled back as a last resort), then the save is stamped. Version 0 (before F058) is stamped unchanged; a newer build's save is left alone. Rollback: loads in older builds (var ignored) |
| F052 (HM key items, D100) | Bag pockets re-cut within the same 110 slots: Key Items 30 → 38, TMs & HMs 64 → 56 (HM discs no longer given); 8 new item ids 879–886; D080's HM-known bits no longer read or written | 14,416 | 2,544 | 34,232 | once per save on load (`FLAG_ASCENSION_F052_BAG`, was `FLAG_UNUSED_0x1AA`): key items keep their slots, Poké Balls move up 8, TMs compact, HM discs dropped; every load adds the key item of each HM whose `FLAG_RECEIVED_HM_*` is set. A save loaded by F052 is not readable by older builds (pockets shifted) |
| F053 (PC one list, D099-3, D100-5) | no size change: `TOTAL_BOXES_COUNT` 10 → 9, the 10th box's bytes kept as `ascRetiredBox` (reserved for F055), names and wallpapers stay 10 long; `currentBox` now holds the first row on screen (0–40) | 14,416 | 2,544 | 34,232 | automatic on every load: 10th-box Pokémon move to the first free places (stay put while the PC is full). Remote access: flag 0x1DE `FLAG_ASCENSION_BOX_LINK_GIVEN` (was unused); old saves meet the aide at their next PC use unless they already hold the Box Link. Rollback: loads in older builds as 10 boxes, box 10 empty; the flag is ignored |
| F054a (battle gear, D101) | `ascGear[8]` (party 6 + Day Care 2) appended to the end of SaveBlock1 (personality 4 B, gear 1 B, check byte 1 B, slot-2 item 2 B = 64 B); 10 new item ids 887–896; flag 0x1DF `FLAG_ASCENSION_F054_GEAR` (was unused) | 14,480 | 2,544 | 34,232 | once per save on load: party Pokémon holding an item get a Gear Strap, boxed Pokémon's items go to the Bag (PC item storage if full). Every load clears table entries that do not check out or whose Pokémon is neither in the party nor in the Day Care. Rollback: older builds ignore the table and flag (gear items become invalid items; second-slot items are lost) |
| F054b/F054c (gear in battle, shops, smithy) | none (battle-only memory; Mart lists, smithy script, item balls changed) | 14,480 | 2,544 | 34,232 | none. A save that already took one of the 12 changed item balls keeps the old item |
| F054d (gear screens) | none (party menu and summary only) | 14,480 | 2,544 | 34,232 | none |
| F055 (Move Cores, D102, D103) | Core progress table `ascCores[278]` (PC 270 + party 6 + Day Care 2; personality 4 B + 12 B: check 6 bits, mastered 50 bits, 4 × (Core 6 bits, uses 4 bits)) in two parts: 210 entries in a union with `ascRetiredBox` (its 3,360 B exactly), the other 68 appended after `fusions` (1,088 B), so every field saved before F055 (box names, wallpapers, fusions) keeps its offset (static asserts in `ascension_cores.c`; Codex PR #103 caught a first layout that shifted them). Flag 0x1E0 `FLAG_ASCENSION_F055_CORES` (was unused) marks the bytes as the table. Item ids unchanged (TMs are Cores). The F051 spike's `ascTraining` fields left `struct Pokemon` (never saved) | 14,480 | 2,544 | 35,320 | on load, once the old 10th box is empty (F053 empties it into the list; while the PC is full it waits), the bytes are cleared and the flag set. Every load clears entries whose Pokémon is no longer in the party, Day Care or PC. Held TMs become worn Cores; moves taught by TM before F055 stay. Rollback: older builds read the table bytes as the 10th box and would move what looks like Pokémon from it into the PC (likely Bad Eggs); keep a save from before F055 to roll back to. Held Cores read as TMs again |
| F039e (later Mega Stones) | none: 46 item balls use former unused flags 0x264–0x291 (`FLAG_ITEM_ASC_<STONE>`) | 14,480 | 2,544 | 35,320 | none. An older save sees the balls as not yet taken; they are all in post-League areas |
| F062b (talent trees clean slate, D114) | none: talent tree version 2 → 3 (every tree changed) | 14,480 | 2,544 | 35,320 | on load, a save made with tree version 2 or older is remapped by F058: each Pokémon keeps the moves it has, on the new branch that teaches the same move; a choice or TM jump on a removed upgrade chain falls back to the closest match. Rollback: an older build ignores the newer version stamp |
| F064 (playtest round, D115) | none: checkpoints set existing flags (tips 0x23–0x27, `FLAG_ASCENSION_BOX_LINK_GIVEN`) and give the existing Box Link; map and text changes only | 14,480 | 2,544 | 35,320 | none |
| F065 + F066 (egg moves in trees, ability lines; D115-3, D116) | none: egg lists and ability lines are ROM tables; the ability slot (`abilityNum`) and met level were already saved | 14,480 | 2,544 | 35,320 | a hatched talent-tree Pokémon whose saved slot is not its first now shows that inherited ability (before: its first ability or its ability nodes'). Trees with new lines bump the talent-tree version (F058 remaps). Rollback: older builds ignore the slot again |
| F068 (restored moves, D119) | none: talent tree version 3 → 4 (625 species changed) | 14,480 | 2,544 | 35,320 | on load, a save made with tree version 3 or older is remapped by F058: each Pokémon keeps the moves it has, on the branch that teaches the same move. Rollback: an older build ignores the newer version stamp |

`test/save.c` holds the current sizes and fails on any unintended change; update it together with this table.

## Options for more save space (reference for F015; none decided)
The 128 KB flash chip is the largest standard GBA save type and is already fully allocated, so space can only be reclaimed, not added. Work RAM (EWRAM 256 KB, IWRAM 32 KB) is fixed hardware; ROM (32 MB, ≈6.8 MB free) is cheap, so anything derivable from game data should live in ROM, not the save.
- S1 — Upstream `include/config/save.h` toggles: remove unused link/e-Reader/Mystery Gift/record-mixing data. Up to 2,516 B in SaveBlock1 and 1,274 B in SaveBlock2. Low risk, mostly features this project does not need.
- S2 — Repurpose the Trainer Hill and/or Recorded Battle flash sectors (3,968 B each) if those features are dropped; also a candidate for Battle Lab scenarios (F011).
- S3 — Fewer PC boxes: each box of 30 Pokémon costs 2,400 B (80 B per stored Pokémon; 14 boxes now). Gameplay decision.
- S4 — Spare bits already inside each stored Pokémon: roughly 10–11 unused bits (e.g. `unused_04:5`, `unused_06:3`, `unused_13:1` in `include/pokemon.h`; `unused_1E` became F044's Spark Kindler bit). Too few for a library, enough for small flags.
- S5 — Drop the second (backup) save slot: frees ≈55 KB but removes protection against corrupted saves. Not recommended.

Move storage today is already index-based: each of the four moves is an 11-bit index into the global move table (`include/pokemon.h`, `struct PokemonSubstruct1`). Storing more global indices costs 11 bits per move per Pokémon (a 20-move library ≈ 27 B × 420 boxed Pokémon ≈ 11.5 KB). Cheaper encodings: a bitmask over the species' own learnable-move list (1 bit per learnable move, roughly 8–16 B per Pokémon), or deriving level-up moves from level with zero storage and storing only TM/tutor extras. These choices belong to F015.

## Measured footprint of optional features (expansion/1.17.2, from DWARF debug info, 2026-11-26)
Save blocks are mirrored in EWRAM, so every byte saved also frees work RAM. A 14-sector save slot holds 55,552 B in total; block boundaries can be rebalanced across sectors, so freed bytes in any block form a common pool.
| Feature | Save bytes | Where |
|---|---|---|
| Secret Bases (+ decoration inventory ≈170 B) | 3,200 | SaveBlock1 |
| Battle Frontier (all facilities, records) | 2,272 | SaveBlock2 |
| Mystery Gift / Mystery Event script / e-Reader / external events | 876 + 1,004 + 52 + 57 | SaveBlock1 |
| Record mixing: Hall records, trainer name records, gift | 1,032 + 240 + 16 | SaveBlock2/1 |
| TV shows, PokéNews, Gabby & Ty | 900 + 64 + 12 | SaveBlock1 |
| Contests: winners, Pokéblocks, link results | 416 + 320 + 40 | SaveBlock1/2 |
| Mail | 576 | SaveBlock1 |
| Fusion storage (DNA Splicers etc.) | 400 | PokemonStorage |
| Frontier Apprentice | 316 | SaveBlock2 |
| Daycare | 288 | SaveBlock1 |
| Union Room chat phrases | 212 | SaveBlock1 |
| Match Call / trainer rematches | 102 | SaveBlock1 |
| Link battle records | 88 | SaveBlock1 |
| Mauville Old Man, Lilycove Lady, Dewford Trends, Walda phrase | 64 + 64 + 48 + 24 | SaveBlock1 |
| Roaming legendary | 28 | SaveBlock1 |
| Link minigames (Berry Crush, Pokémon Jump, Berry Picking) | 48 | SaveBlock2 |
| Unused Pokédex seen flags (no feature lost) | 52 + 108 | SaveBlock1/2 |
| Hall of Fame | 7,936 (2 sectors) | Flash sectors 28–29 |
| Trainer Hill | 3,968 (1 sector) + 28 | Flash sector 30 |
| Recorded Battle | 3,968 (1 sector) | Flash sector 31 |
| One PC box (30 Pokémon) | 2,400 | PokemonStorage |

Per-Pokémon bits (multiply by 426 stored Pokémon; reusing them needs no change to save size):
- 22 bits currently unused (`unused_02:6`, `unused_04:3`, `unused_0A:2`, `unused_04:5`, `unused_06:3`, `unused_0B:1`, `unused_13:1`, `unused_1E:1`; no code references outside `include/pokemon.h`).
- Contest condition stats (cool, beauty, cute, smart, tough, sheen): 48 bits, freed if contests are cut.
- Contest rank ribbons 15 bits; other ribbons 12 bits (several never obtainable); `isShadow` 1 bit.

## F032 (0.7.0)
- **Flag 0x21** (was unused) is the VS Seeker's charge (`FLAG_ASCENSION_VS_SEEKER`).
- **Var 0x404E** (was unused) is the difficulty (`VAR_ASCENSION_DIFFICULTY`). 0 means Normal, so older saves read as Normal.
- No layout change, and no migration needed.

## F033a (0.7.0)
- **Flags 0x22–0x27** (were unused): Tips OFF, and the five tips already shown. Older saves read as Tips ON with no tips shown yet.
- **Pokémon data, 2 spare bits** (`unused_06`, beside move 4; F034b): PP Ups used, 0–3, each +5% maximum energy (`MON_DATA_ASC_ENERGY_UPS`). They were always 0, so older Pokémon read as no PP Ups.
- **Flag 0x28** (was unused): `FLAG_ASCENSION_AUTO_BATTLE` (F034a), set only from the debug menu for one auto battle and cleared when it ends. Older saves read it as clear.
- No layout change.

## F035b–g Echoes of the Forgotten (branch, D077)
- **Flags 0x4C0–0x4E1** (were unused): each shrine's solved, resolved, relic and reward flags; the Twin Shrine's three platforms; Vault open, boss won, Jirachi received, sanctum sealed; three scoped battle flags (set only during an Iron Valiant battle and cleared after it); five Vault item flags; Birch's line; two sanctum flags. Older saves read them all as clear: every shrine unsolved.
- **Items 874–877** (new, after the last item): Rift Shard, Echo Stone, Twin Relic, Blank Seal (Key Items). No existing item id moves.
- **Maps:** six maps appended to the end of map group 0 (Whispering Grove, Twin Shrine, Forgotten Shrine, Sleeping Vault, Stillwater Hollow; the woodland map was already there on its branch). No existing map number moves. Dewford Town, Route 117 and Route 112 gain a connection; Route 112 gains a warp and an object; Route 112's layout opens a gap south of the path.
- **Battle Lab scenario record:** 2 of the 5 spare rule bits hold the quest rule (LAB-018/019). Old records read as none.
- No save-structure change; no migration.

## F042 Omniyena (branch, D084/D085)
- **Species 1573** (`SPECIES_OMNIYENA`, new, after every upstream species): no existing species id moves. National Pokédex No. 1026: the seen/caught flag arrays still hold it (129 bytes each, room for 1032); sizes unchanged (`test/save.c`).
- **Mightyena's Defense Path** gains Counter as node 1 (Protect/Endure 17 → Counter 33 → Iron Tail 48). Per-branch saved data is by node index: an unevolved Mightyena with a TM jump on that line (only Iron Tail could be jumped to) now points at Counter, which still leads to evolution; Iron Tail returns at 48 once it has 3 mastery pips. Branch choices (Protect/Endure) are unchanged. No migration.
- **Battle Lab:** the dev Lab ROM's scenario block grows from 4 KB to 8 KB (release builds have none); scenario files are re-injected by `play.sh`, nothing saved refers to the block size.
- No save-structure change; no migration. A rollback after an Omniyena has been obtained in a save would leave it as an invalid species.

## Playtest fixes (2026-12-09, D079)
- **Flag 0x4E2** (was unused): `FLAG_ASC_FOOTPRINTS_TOLD`, the footprints man has told the player in Oldale (Route 101's west gap open). Older saves read it as clear: the man stands in the gap until the player next enters Oldale from the south, unless Hollow Grove is already resolved (then he stays in Oldale and the gap stays open).
- **Flag 0x4E3** (was unused): `FLAG_ASC_FOOTPRINTS_MET`, the player has met the footprints man on Route 101 (talked to him or tried to pass him); the Oldale chase needs it. Older saves read it as clear.
- **Learned HMs (D080, behind `ASCENSION_MOVE_LIST`):** 8 bits per Pokémon, `MON_DATA_ASC_HM_KNOWN`, in the seven event ribbons (Marine, Land, Sky, Country, National, Earth, World: only ever given by distribution events, which Ascension never runs; gift-ribbon writes are off while the flag is on and they are not counted as ribbons) plus the spare header bit `unused_13` (now `ascHmKnownDive`). Bit order: Cut, Fly, Surf, Strength, Flash, Rock Smash, Waterfall, Dive. Sizes unchanged. An old save's Pokémon start with no bits set; an HM still in its move list sets its bit the next time the list is refreshed. A Pokémon carrying a real event ribbon from an imported save would read as knowing that HM; no migration needed for saves made in Ascension.
- No save-structure size change; no migration.

## Release save check (F059)
- Every release is checked with `scripts/save_check.sh` (step 4b of `scripts/release.sh`, and the "Save compatibility" GitHub workflow on each `v*` tag): a game saved on the previous release must load on the new build with the same party, money and PC (talent version may go up).
- `gAscSaveCheck` (92 bytes) is EWRAM only, filled on load for the harness. No save change.
- If a save layout change is ever intended, the check fails; that release needs a migration first, and the failure must not be waved through.

## Hollow Grove map section (F063, D115)
- No save layout change. `MAPSEC_HOLLOW_GROVE` is appended after `MAPSEC_TRAINER_HILL` (value 0xD5), so every existing map section keeps its value; `MAPSEC_NONE` moves from 0xD5 to 0xD6.
- A Pokémon caught in the grove from this build on records met location 0xD5 (Hollow Grove); ones caught before keep Route 101. A Pokémon whose met location was stored as `MAPSEC_NONE` would now read as met in Hollow Grove; nothing in this game stores that value.

## Battle heap (F069)
- No save layout change. `HEAP_SIZE` grows 8 KB (EWRAM only, not saved).

## Roles removed (F071, D121)
- No save layout change and no tree version change: `tree_semantics` ignores roles in both the current trees and the history snapshots, so the version stays 3 and no remap runs.
- The six EV bytes (role affinity since F027) are ignored with the move library on (EV getters return 0) and cleared when an older save migrates. The mastery pip bits in the talent block are unused.
- Talent nodes open by level and prerequisites only, so a Pokémon in an existing save can gain moves on its next refresh (moves a role gate held back). Nothing is lost.
- Lab scenario files: `talent.affinity` and `talent.mastery` are rejected by `lab_scenario.py`; the packed record keeps their bytes as zero.
- Talent editor data: role keys are stripped on load, so older files and browser drafts still open.

## Taught move chains (F072)
- No save change. A joined chain's current move is worked out from the level, now skipping moves the Pokémon cannot learn; a Pokémon whose chain had grown into one shows the furthest learnable move instead.

## PC box Mega names (F073)
- No save change: the PC data panel works the Mega name out from the species when it draws.
