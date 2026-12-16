# F054 — Battle gear with item slots (owner step 4)
Status: BUILT (F054a–d merged), awaiting owner playtest (0.11.0, a056); provisional names and numbers listed below
Dependencies: F051 (spike, storage), F053 (PC list; gear does not go into the PC)
Owner decision IDs: GAME_DESIGN "Battle gear" (approved design), D099-1 (1–2 slots, PC strips gear), D101-1..7, order 3 → 4 → 5
Branch / commit: `claude/f054-battle-gear` (from main d06cd624)

## Objective and scope
GAME_DESIGN "Battle gear": gear replaces the single held-item slot. Each gear type says which species can wear
it and how many item slots it has (1 or 2 for now, D099-1). A Pokémon keeps its gear on evolution if the new
species can wear it. Upgrading the gear adds a slot. The player chooses the slot order; Knock Off, Thief and
Pickpocket act on the first occupied slot with an eligible item; at battle end dislodged or stolen items
return and consumed items stay consumed; gear stays on during disarming effects. D099-1: depositing a
Pokémon in the PC (or the Day Care) returns its gear and items to the Bag with "This Pokémon's gear has been
returned to the Bag."

## What is already settled (no question)
- Storage: party only. A 36-byte table in SaveBlock1 (6 party places × gear id 2 B + 2 slot items 2 B each),
  1,456 B free. The Pokémon's held-item field holds its gear id. Moving party order moves the table rows.
- Strip on deposit and Day Care, with the message above.
- Evolution: gear stays if the new species can wear it.
- Disarm order and battle-end restore as in GAME_DESIGN.

## Decisions needed from the owner
**G1. Which gear exists, and who wears it?** Only the saddle example is defined (Ponyta, Rapidash, Blitzle,
Zebstrika, Mudsdale). Options: (a) a small set of body-shape gear (saddle, harness, collar, wrap, band…)
assigned by the Pokédex body shape, about 8–10 types, every species can wear at least one; (b) one universal
basic gear every species can wear (1 slot) plus themed gear for some species that upgrades to 2 slots;
(c) a hand-written list per species. **Recommendation: (b)** — nothing loses the ability to hold an item, and
themed gear is a reward; I'd propose names and species lists for you to approve.

**G2. How are gear and upgrades obtained?** Options: shop (Poké Mart / Slateport market), story gifts, an
upgrade item ("Gear Kit") used on gear from the Bag, or upgrade at a gear-smith NPC for money.
**Recommendation:** basic gear from the Mart; themed gear as gifts/finds; upgrade with a Gear Kit item.

**G3. Do both slots work at once?** The saddle example (Sitrus Berry and Rapidashite) says yes. Then any two
held items combine (Life Orb + Leftovers, Choice Band + Focus Sash). **Recommendation:** yes, both work, but no
two copies of the same item and at most one Choice item. Note the cost: the battle engine reads one item per
Pokémon in about 107 places across 19 files; two working items means changing those (see Risks).

**G4. What happens to Pokémon that have no gear?** By the design they hold nothing. **Recommendation:** yes,
no gear = no items (with G1(b) every Pokémon can get basic gear early).

**G5. Opponents and wild Pokémon.** **Recommendation:** trainers' and wild Pokémon keep one held item as today
(no gear on screen); items the player steals from them go to the Bag after the battle; their items stolen by
the player's Thief follow the empty-slot rule.

**G6. Trick, Switcheroo, Bestow, Fling, Recycle, Symbiosis, Pickup, Harvest.** **Recommendation:** treat them
like Knock Off: they act on the first occupied eligible slot; swapped or given items go back at battle end;
Fling and Natural Gift consume; Pickup and Harvest fill an empty slot.

Also open for step 5 (F055), asked now because it changes this design: **does a TM sit in a gear slot**
(competing with Leftovers), or is a TM a gear piece of its own? F051 prototyped "TM worn as the item".

## Owner answers (D101, 2026-12-15)
G1 (b) for now. G2: basic gear bought in shops and found as item drops; some rare and species-specific gear bought
or found; some gifted (legendary gear for legendaries); a **smithy, the second clerk in Poké Marts**, upgrades basic
gear into two-slot themed gear. G3: both slots work, **duplicates allowed**. G4: no gear = no items. G5: an opponent
or wild Pokémon holding an item comes with basic gear; not all have gear; never anything but basic gear. G6: as
recommended. Step 5: a taught move's item takes a gear slot and is not called a TM.

## Proposal for owner approval (G1 b: "Claude proposes names and species lists")
Provisional until the owner approves; all data-driven (`src/data/ascension_gear.h`), so renaming or re-assigning is
a table edit.
- **Gear Strap** (basic, 1 slot): every species. Poké Mart ₽1,000. Wild Pokémon holding an item wear one; catching
  such a Pokémon into the party keeps it (into the PC: gear and item go to the Bag).
- **Themed gear** (2 slots), made by the smithy from a Gear Strap worn by the Pokémon (₽3,000), by egg group (a
  Pokémon in two groups chooses): Field → **Saddle**; Flying → **Harness**; Water 1/2/3 → **Fin Band**; Bug →
  **Shell Clasp**; Human-Like → **Belt**; Monster, Dragon → **Scale Collar**; Grass, Fairy → **Garland**; Mineral,
  Amorphous, Ditto → **Charm Cord**. Babies (Undiscovered) use their first evolution's groups.
- **Crown** (2 slots): restricted/sub-legendaries, mythicals, Ultra Beasts; gifted with the legendary (Groudon,
  Kyogre, Rayquaza, the Regis, Latios/Latias, …), not sold.
- Rare/species-specific gear (later, with owner content): e.g. GAME_DESIGN's saddle example as a named variant.

## Explicit exclusions
TM gear and mastery (F055), AI choosing gear, new item graphics until assets arrive.

## Technical approach and risks
**Storage (changed from the first draft):** slot 1 stays the Pokémon's ordinary held item, so every existing item
path (battle, Bag, trades) keeps working. The gear id and slot 2 live in a 6-entry table appended to the end of
SaveBlock1 (`ascGear[8]`, party 6 + Day Care 2: personality 4 B, gear 1 B, check byte 1 B, slot-2 item 2 B = 64 B), keyed by personality, so
reordering the party needs nothing; entries whose Pokémon left the party are cleared. Putting the fields in
`struct Pokemon` would shift every SaveBlock1 field after the party and break old saves; appending does not.
- **Increment A (F054a), outside battle:** gear items (Items pocket), the data table, party
  menu GEAR (equip from the Bag, remove, give/take per slot, swap slot order), summary line, "no gear = no items"
  (Give needs a free gear slot), deposit/Day Care strip with the D099 message, evolution rule, catch rule (G5),
  one-time migration (party Pokémon holding an item get a Gear Strap; boxed Pokémon's items go to the Bag/PC).
  Battle: slot 1 only (today's behaviour).
- **Increment B (F054b), battle:** slot 2 works. `ascItem2[battler]` loaded at battle start; passive checks become
  "either slot has the effect" (`BattlerHasHoldEffect`), triggered item effects run per slot, damage-calc
  modifiers apply per slot (duplicates stack, G3); Knock Off/Thief/Trick/… act on the first occupied eligible slot
  (G6); battle-end restore. Risk: large engine change (~280 sites); every expansion item test must pass, plus new
  tests per interaction.
- **Increment C (F054c), economy:** Mart stock (Gear Strap), the smithy clerk in each Poké Mart (upgrade to the
  themed gear), Crown gifts with legendaries, drops.
- Rollback: revert per increment; the table is ignored by older builds.

## Acceptance criteria
- [x] A: a party Pokémon without gear cannot be given an item; with a Gear Strap it holds one, with themed gear two.
- [x] A: depositing in the PC returns gear and items to the Bag with "This Pokémon's gear has been returned to
      the Bag."; the Pokémon arrives with nothing. The Day Care keeps gear and items (breeding items must stay
      held: the upstream breeding tests failed when the Day Care stripped them). Owner may revisit.
- [x] A: evolving keeps gear the new species can wear, otherwise returns it to the Bag (silently for now).
- [x] A: an old save loses no item (party → Gear Strap + item; boxed items → Bag).
- [x] B: both slots' effects apply in battle (Leftovers + Leftovers heals twice); G6 rules; restore at battle end.
- [x] C: Marts sell Gear Straps; the smithy upgrades; legendaries come with a Crown.
- [ ] Owner playtest with the full checklist once all current work is in main (D101-11).

## F054a as built (2026-12-15)
- Items 887–896 (Items pocket, placeholder icons from upstream held items until art is supplied): Gear Strap
  ₽1,000; Saddle, Harness, Fin Band, Shell Clasp, Belt, Scale Collar, Garland, Charm Cord ₽3,000; Crown (gift).
- `src/ascension_gear.c`, `include/ascension_gear.h`: table, rules, party table (`gSaveBlock1Ptr->ascGear`).
- Bag → gear → USE (or GIVE) → Pokémon: puts it on; the old gear goes back to the Bag, and a second item if the
  new gear has one slot. "X can't wear the Y." for the wrong species.
- GIVE: no gear → "X needs gear to hold an item."; a free second slot takes the item without a switch prompt;
  both full → the usual switch (first slot). TAKE: the first slot's item (the second moves up); with no items
  left, TAKE takes the gear itself.
- Leaving the party: the PC (storage screen and anything that sends to the PC, e.g. a catch with a full party)
  returns gear and items to the Bag (PC item storage if the Bag is full). The storage screen shows the message.
  The Day Care keeps them: Everstone, Destiny Knot and power items must stay held for breeding, so its two
  Pokémon keep their gear-table entries (the table has 8 entries). The PC menu no longer offers MOVE ITEMS (boxed Pokémon hold nothing).
- Catch/gift into the party holding an item → Gear Strap (D101-5). Evolution → `AscGear_OnSpeciesChanged`.
- Load: bad entries cleared, entries of Pokémon not in the party dropped; once per save
  (`FLAG_ASCENSION_F054_GEAR`, was unused 0x1DF) holding party Pokémon get a Gear Strap and boxed items go to the
  Bag. New games are marked done.
- Dev: the Gym 7 checkpoint adds 6 Gear Straps, one of each themed gear and 2 Leftovers.
- Not in F054a (UI pass / later increments): a summary-screen gear line and second-slot item display, a
  per-slot party menu, messages for the Day Care and evolution, slot 2 in battle (F054b), shops/smithy (F054c).

### Evidence
- `./scripts/build.sh`: ok.
- `./scripts/test.sh test/ascension/gear.c`: 13/13 passed. `./scripts/test.sh test/save.c`: 4/4 passed
  (SaveBlock1 14,416 → 14,480 B). After CI's first run: `test/daycare.c` 38/38, `test/ascension/relic_quest.c`
  12/12, `test/text.c` 39/39 (descriptions shortened).
- Headless (gbashot, Gym 7 checkpoint): Bag lists the gear with descriptions; Fin Band → Swampert "Swampert put
  on the Fin Band."; Leftovers ×2 to Swampert: the second went to slot 2 with "was given … to hold" and no switch
  prompt; Charm Cord → Swellow "Swellow can't wear the Charm Cord."; Leftovers → Swellow without gear
  "Swellow needs gear to hold an item."
- Not checked headless: the PC deposit message on screen, evolution, the load migration on a real
  old save (covered by unit tests only).

### Manual test (owner, later checklist)
1. Debug → Checkpoints → Gym 7. Bag → Items: gear is listed.
2. Fin Band → USE → Swampert: put on. Leftovers → GIVE → Swampert twice: both held, no switch prompt.
3. Leftovers to Swellow (no gear): refused. Saddle on Swampert: refused.
4. Party → Swampert → ITEM → TAKE three times: Leftovers, Leftovers, then the Fin Band.
5. Put gear and an item on a Pokémon, open a PC, move it into the list: the message shows; Bag has both back.

## F054b as built (2026-12-15)
Branch `claude/f054b-battle-gear`. The second item is copied per player party slot into battle memory at battle
start; slot 1 stays the engine's held item, so upstream code is unchanged where only slot 1 matters.
- **Triggered effects** (berries, Leftovers, Black Sludge, Shell Bell, Life Orb recoil, Rocky Helmet, Sticky
  Barb, Focus Sash/Band, resist berries, Weakness Policy, Air Balloon, White Herb, Mental Herb, Throat Spray,
  terrain seeds, … — everything upstream runs through `ItemBattleEffects`): slot 1 is tried first; if it does nothing, slot 2 is
  tried (the two items swap places for the check; they stay swapped if slot 2's item was used, so a consumed
  item leaves the first slot empty and the next move moves the other up). End of turn: slot 2's heal runs as
  its own step after slot 1's (Leftovers in both slots heals twice).
- **Passive effects** (either slot counts; the same item twice stacks where it is a multiplier, G3): Choice
  Band/Specs/Scarf (and the choice lock), Life Orb, Expert Belt, Muscle Band, Wise Glasses, type boosters and
  plates, Metronome, Assault Vest, Eviolite, Light Ball, Thick Club, Deep Sea items, Quick Claw, Iron Ball,
  Lagging Tail, Macho Brace and power items (Speed), Scope Lens / Razor Claw / Leek / Lucky Punch (crit),
  Wide Lens / Zoom Lens / BrightPowder / Lax Incense (accuracy), Light Clay, Utility Umbrella, Shed Shell,
  Safety Goggles, Terrain Extender, Covert Cloak, Smoke Ball, Big Root, Heavy-Duty Boots, Protective Pads, Air Balloon (floating).
- **Mega Stones:** a Mega Stone in slot 2 moves to slot 1 when the Pokémon Mega Evolves.
- **G6 (Knock Off, Thief, Trick, Bug Bite, Incinerate, Fling, Covet …):** they act on slot 1 as before. Before
  each move, an empty slot 1 takes slot 2's item, so the next steal or knock takes that one.
- **Opponents** have no second slot (G5: their gear is basic, one slot). Link, Frontier, e-Reader and Secret Base
  battles use slot 1 only.
- **After battle:** each slot gets its original item back (the upstream "restore held items" rule), except a
  berry that was eaten.
- Slot 1 only for now (upstream checks these outside `ItemBattleEffects`): Eject Button, Eject Pack, Red Card,
  Room Service, Blunder Policy, Adrenaline Orb, Z-Crystals, Booster Energy, Ability Shield; Pickup, Harvest
  and Recycle refill slot 1. A later pass can add any of them if the owner wants.

### Evidence (F054b)
- `./scripts/build.sh`: ok (ROM 81.72%).
- `./scripts/test.sh test/ascension/gear_battle.c`: 11/11 passed (Leftovers ×2, slot-2 Sitrus, slot-2-only
  Leftovers, Choice Scarf and Choice Band in slot 2, Life Orb ×2 stacks, Focus Sash in slot 2, Mega Stone in
  slot 2, Knock Off moves slot 2 up and both restore after battle, eaten berry not restored, opponent has no
  second slot).
- `./scripts/test.sh` (full suite): 5,738 passed, 0 failed (19 known failing, 419 to do, 9 expect failing,
  6,185 total — upstream counts). The full run first exposed a gear.c test that failed when earlier tests left
  the PC full; it now clears a box place first.
- The battle test runner gained `AscItem2(item)` for the player's Pokémon.
- Not checked headless in the ROM; the unit tests run the real battle engine.

### Manual test (owner, later checklist)
1. Debug → Checkpoints → Gym 7. Put the Fin Band on Swampert and give it two Leftovers.
2. Fight a wild Pokémon, take some damage: at the end of each turn Swampert's Leftovers heals twice.
3. Give a Pokémon with themed gear Leftovers + Sitrus Berry; drop below half HP: the Sitrus Berry is eaten.
   After the battle it holds Leftovers only.
4. Let an opponent use Knock Off (or Thief) on a Pokémon with two items: the first goes, the second moves up.
   After the battle both are back (unless one was a berry that was eaten).

## F054c as built (2026-12-15)
Branch `claude/f054c-gear-economy` (from F054b). All numbers and places below are provisional, for the owner's
checklist.
- **Shops:** every Hoenn Poké Mart clerk (Oldale, Petalburg, Rustboro, Slateport, Mauville, Verdanturf,
  Fallarbor, Lavaridge, Fortree, Mossdeep, Sootopolis; all their stock lists) sells the Gear Strap (₽1,000). Some
  also sell one themed gear (₽3,000) that suits the town: Slateport Fin Band, Mauville Belt, Verdanturf Garland,
  Fallarbor Saddle, Lavaridge Charm Cord, Fortree Harness, Mossdeep Shell Clasp, Sootopolis Scale Collar.
  The Battle Frontier Mart sells the Gear Strap too (its smithy needs one).
- **Smithy (D101-2):** a second person behind each Hoenn Mart counter (and the Battle Frontier Mart), above the clerk. "I'm the
  smithy…" → choose one of the eight themed gear → a Gear Strap and ₽2,000 become that gear. Refuses with no
  Gear Strap, too little money, or a full Bag (nothing is taken). Script `data/scripts/ascension_smithy.inc`,
  special `AscGear_SmithyForgeSpecial`.
- **Crown gifts:** a legendary (restricted, sub-legendary, mythical, Ultra Beast) caught or given into the party
  wears a Crown; one sent to the PC puts its Crown in the Bag.
- **Found gear:** twelve item balls changed (their flags kept): Gear Straps on Routes 102, 104, 109 and 116
  (were Potions); Shell Clasp in Petalburg Woods (Paralyze Heal), Saddle on Route 111 (Stardust), Charm Cord on
  Mt. Pyre 3F (Super Repel), Garland on Route 119 (Hyper Potion), Harness on Route 120 (Full Heal), Fin Band on
  Route 125 (Big Pearl), Scale Collar in Meteor Falls 1F (Full Heal), Belt in Victory Road B2F (Full Heal).
- **Opponents (G5):** wild and trainer Pokémon holding an item use one slot (F054b); caught ones holding an item
  arrive on a Gear Strap (F054a). Nothing else to build.
- Save: no format change. A save that already picked up one of the changed item balls keeps the old item.

### Evidence (F054c)
- `./scripts/build.sh`: ok.
- `./scripts/test.sh test/ascension/gear.c`: 16/16 passed (3 new: smithy rules, smithy choices, Crown).
- `./scripts/test.sh` (full): 5,741 passed, 0 failed (19 known failing, 419 to do, 9 expect failing; 6,188 total).
- Headless (gbashot; scratch ROM with the Gym 7 checkpoint warping into Mossdeep's Mart, not committed): the
  smithy's intro and gear menu show; choosing Saddle gives "There you go: one Saddle!"; Mossdeep's clerk lists
  Gear Strap ₽1,000 and Shell Clasp ₽3,000.

### Manual test (owner, later checklist)
1. Any Hoenn Mart: the clerk sells Gear Straps; the person above the clerk is the smithy.
2. Smithy with a Gear Strap and ₽2,000: pick a gear, it is in the Bag; the Strap and money are gone. Without a
   Strap or money: refused.
3. Catch or receive a legendary with room in the party: it wears a Crown (party → ITEM → its gear). With a full
   party: the Crown is in the Bag.
4. Route 102's item ball (west of Oldale) holds a Gear Strap.

### Review fixes (Codex findings on PRs #99, #100, #101; fixed in #101)
- An item left alone in the second slot (e.g. a first-slot berry eaten in battle) moves up to the first slot after
  battle and before TAKE, so TAKE never removes the gear while an item is still on it.
- Scripted gifts (`givemon`, e.g. Castform with Mystic Water, Jirachi, the Lati) get the same gear as catches:
  a Gear Strap when holding an item, a Crown for a legendary (in the Bag if it goes to the PC).
- Replacing gear returns the old gear (and a second item that no longer fits) to the Bag first, the PC only if
  the Bag is full (it used to go straight to the PC from Bag → USE and Party → GIVE).
- Quick Claw or Custap Berry in the second slot moves to the first at turn order, so its own chance, message and
  use apply (it used the first slot's item's number before).
- Two resist berries: one hit is halved once and only one berry is eaten (both used to apply).
- The Battle Frontier Mart sells Gear Straps for its smithy.
- Test runner: `AscItem2` now holds for every trial of a `PASSES_RANDOMLY` test (later trials replay the
  recorded parties without GIVEN).
- Evidence: `gear.c` 18/18, `gear_battle.c` 13/13 (new: Quick Claw in slot 2, two resist berries, compaction,
  scripted gifts); full `./scripts/test.sh` 5,745 passed, 0 failed.

## F054d as built: gear screens (2026-12-15)
Owner: "Build gear screens now. Can they be made visual in some way?" No mockup was needed: both screens reuse
the game's own window frames, fonts and item icons, and were checked from emulator screenshots.

- **Party menu:** the mon menu's ITEM is now **GEAR**. It opens a gear panel at the left: a row for the gear and
  one per slot (a Gear Strap has one, themed gear and Crowns two), each with its item's icon, a blue label (GEAR,
  SLOT 1, SLOT 2) and the name ("None" / "Empty"). Up/Down move the ▶, A opens GIVE / TAKE / CANCEL for that
  row, CANCEL goes back to the panel, B leaves it.
  - GEAR row: GIVE puts on gear from the Bag (the old gear goes back); an item that is not gear is refused.
    TAKE returns the gear to the Bag, but only once both slots are empty ("Take Swampert's items before its gear.").
  - SLOT 1: the vanilla give / switch / take; taking it moves the second slot's item up.
  - SLOT 2: GIVE fills it, or swaps with the item already there (the old one goes to the Bag); TAKE takes it.
    With slot 1 empty the item goes to slot 1.
  - Gear given to any row is put on as gear.
  - Bag → GIVE keeps the F054a rules (first free slot).
- **Summary, SKILLS page:** the ITEM and RIBBON boxes are now **GEAR** and **ITEMS** (label tiles redrawn in
  `graphics/summary_screen/tiles.png`). GEAR shows the gear's name or NONE. ITEMS shows a one-slot gear's item;
  for two-slot gear it alternates "1 Leftovers" / "2 Sitrus Berry" every 90 frames (the box has one line).
  Party Pokémon read their gear from the party table (the summary works on a copy). PC Pokémon have no gear.
- **Gym 7 dev checkpoint:** `AscGear_DevEquipParty` gives the lead its first themed gear (else a Strap) with
  Leftovers + Sitrus Berry, and party slot 2 a Strap with a Quick Claw, so both screens have something to show.

Review fixes (Codex, PR #102): giving mail from a panel row keeps the vanilla flow (the letter editor opens);
TAKE on an empty SLOT 1 says the Pokémon holds nothing and never removes the gear.

### Evidence (F054d)
- `./scripts/build.sh` ok.
- Headless (gbashot, Gym 7 checkpoint): summary GEAR "Fin Band", ITEMS "1 Leftovers" then "2 Sitrus Berry";
  party GEAR panel with Fin Band / Leftovers / Sitrus Berry icons, cursor moves, row menu GIVE/TAKE/CANCEL;
  SLOT 1 TAKE ("Received the Leftovers", Sitrus Berry moves up); GEAR TAKE refused while items are on;
  SLOT 2 GIVE from the Bag swaps ("The Sitrus Berry was taken and replaced with the Swampertite.");
  after the review fix, SLOT 1 TAKE three times leaves the Fin Band on with both slots Empty.
- Full `./scripts/test.sh` on 80b3f344: 5,745 passed, 0 failed, 19 known-failing, 9 expect-failing (740 s).

### Manual test (owner, later checklist)
1. Gym 7 checkpoint → party → Swampert → GEAR: the panel shows Fin Band, Leftovers, Sitrus Berry with icons.
2. SLOT 2 → GIVE → pick a berry: the Sitrus Berry goes to the Bag. SLOT 2 → TAKE: slot 2 shows Empty.
3. GEAR → TAKE with items on: refused. Take both items, then GEAR → TAKE: the Fin Band is in the Bag.
4. GEAR → GIVE → Gear Strap: Strap on, one slot only (a second item would go back to the Bag).
5. Summary → SKILLS: GEAR and ITEMS boxes; with two items the ITEMS box flips between them.
