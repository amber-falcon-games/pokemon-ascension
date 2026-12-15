# F054 — Battle gear with item slots (owner step 4)
Status: SPEC, owner decisions open (G1–G6 below); no code yet
Dependencies: F051 (spike, storage), F053 (PC list; gear does not go into the PC)
Owner decision IDs: GAME_DESIGN "Battle gear" (approved design), D099-1 (1–2 slots, PC strips gear), order 3 → 4 → 5
Branch / commit: `claude/f054-battle-gear` (to be created from main)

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

## Explicit exclusions
TM gear and mastery (F055), AI choosing gear, new item graphics until assets arrive.

## Technical approach and risks (draft, pending G1–G6)
- Increment A: gear items, species compatibility table, party table, Bag "Equip" and party-menu Gear
  screen (choose slot order), strip on deposit/Day Care, evolution rule, migration (old held items: party
  Pokémon get basic gear with the item in slot 1; boxed Pokémon's items go to the Bag).
- Increment B (battle): a second item per battler. `GetBattlerHoldEffect` and the damage-calc hold-effect
  inputs become "has this effect in either slot"; item-triggered effects run per slot; Knock Off/Thief/
  Pickpocket pick the first eligible slot; battle-end restore. Risk: large engine change; every expansion
  item test must still pass, and new tests per interaction.
- Rollback: off behind a flag until owner acceptance.

## Acceptance criteria
To be written once G1–G6 are answered.
