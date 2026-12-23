# Changelog

`scripts/release.sh` uses the first `##` section below as the release notes, so the next release's section stays at the top.

## 0.11.0 (unreleased)
**Missing moves restored (F068, D119):** 13 moves the tools could not read (Bite, Charm, Sand Attack, Gust, Growth, Curse, Sweet Kiss, Moonlight, Karate Chop, Snap Trap, Struggle, Water Shuriken, Stone Axe) were missing from 573 Pokémon's talent trees since the reset; Poochyena now learns Bite again. Each is its own branch at its usual level. Gorochu, Gallade, Mega Gallade and both Calyrex riders now have more moves than 32 branches; the extra ones wait in the Talent Editor. Saves carry over (talent tree version 4).

**Battle crash fix (F069):** switching in Solarush (whose Spark Kindler sets Electric Terrain) could crash the game with "out of memory", as could other terrains and some big move animations. Move backgrounds no longer borrow battle memory, and battles have 8 KB more room.
**Talent editor: every Pokémon has its own tree (F070, D120):** branches are no longer shared between Pokémon, so editing and saving one Pokémon never changes another (saving Ponyta no longer fails on Galarian Ponyta and Rapidash). Copy from another form gives a Pokémon its own copy, with its own learnset levels. The dashboard counts Pokémon trees (complete, in progress, not reviewed yet) and the Move branches page is gone. The Inspector has "Grows into" to draw or remove a line. Evolutions still keep their pre-evolution's branch slots in order, as the game requires.

**Roles removed (F071, D121):** Assault, Defense and Tactics are gone. A move tree node opens at its level once the moves it needs are learned; ability nodes open by level. At a fork the player always picks (no suggestion; the screen starts on the first option). Battle actions no longer build anything outside battle, and with role affinity gone there are no EVs for now: vitamins, feathers and EV berries say they won't have any effect (to be redesigned). The TALENTS screen and the summary's moves page show one list; the debug Role points option is gone. Gym leaders keep their boss styles. Birch's questions offer the same starters. Talent editor: one column of branches, no role badges (the growth handle on a tile's top is no longer hidden), no Role points; older files and drafts still open.

**Solarush party icon:** Solarush's party icon is now the owner's own two-frame art (converted by `f044_sprites.py`, shared icon palette 1).

**PC box names Megas (F073):** the PC's data panel shows a Mega Rapidash as "Mega Rapidash" (species line "/Mega Rapidash"), shortened to "M." when a name is too wide.

**Taught moves grow sensibly (F072):** a move taught by TM, tutor or Core grows with the Pokémon only into moves it can learn. Ponyta and Rapidash no longer pick up Thrash, Explosion or Egg Bomb at Lv 48–50.

**Debug Find egg fixes (developer):** the search no longer freezes the game for seconds; Pokémon whose forms share a name (Ogerpon's masks) are listed once; Ponyta, Rapidash, Blitzle and Zebstrika Eggs can be given Spark Kindler, to test the Solarush evolution.

**Talent editor: stage picker on the name (developer):** the evolution-stage buttons in the header are now a dropdown on the Pokémon's name (draft/saved dots, forms in their own section), freeing room in the header row. The left panel is an accordion of Learnable moves, Abilities and Egg moves with exactly one open (it fills the panel; the choice is remembered). Egg moves with a generation-dependent type (Charm, Curse) show their names.

**Talent editor: conflicts and role points (developer):** clicking a conflict scrolls to and highlights its move or branch. Links to branches that no longer exist (left in drafts from before the clean slate) get a Remove button, or Remove all. Role points shows the default gate greyed out until you pick a role or press −/+, and a "To unlock" summary gives the level and the most of each role needed, counting the moves it requires ("40 Tactics via Worry Seed") and mastery pips.

**Role growth announced outside battle (F067):** raising role points with a vitamin or feather from the Bag, or with the debug Role points option, now shows each move it opens ("X learned Y!" / "X's A grew into B!") with the level-up fanfare, as battles already did. A branch point opens the branch choice screen from the Bag. A new ability from an ability line is announced too. Lowering role points announces nothing.

**Egg moves and inherited abilities (F065, F066; D115-3, D116):**
- Talent Editor: a move node can be flagged **Egg** (learned at its level and passed on by breeding) or **Egg only** (only by hatching with it; its own branch, shown as "Egg" in game). An Egg moves card lists each family's egg moves; a move can be removed from it. Unedited families keep the game's egg moves.
- A hatched Pokémon keeps the ability it inherited by the usual breeding rules. A talent-tree ability node replaces it only when the node grows from it: drag a node onto the ability it grows from in the editor. Nodes with no line work as before for Pokémon on their first ability. The talent screen marks ability nodes it did not grow through.

**Playtest round (F064, D115):**
- PC: Left and Right wrap within a row; only L and R change the page. Depositing a Pokémon that holds an item or wears gear asks first, in a larger box.
- The party menu shows each gear slot as a small box (filled when it holds an item). Changing gear asks before swapping.
- Giving a Move Core shows which Pokémon can learn its move (ABLE / NOT ABLE / LEARNED), and a Pokémon that can't is not given it.
- A round Mega Evolution button, rainbow when armed.
- The Start menu fits all nine entries.
- Checkpoints from Gym 1 on bring the Box Link and skip the tips.
- Whispering Grove: no red message box when the Echo Stone glows; the pond's bottom edge is plain water edge.
- Iron Valiant shows as "????" until discovered. Gorochu has a new party icon.

**Playtest round (F063, D115a):**
- The woodland off Route 101 is now called HOLLOW GROVE, and its name shows as you walk in.
- Energy-battle messages call a Mega by its Mega name ("Mega Rapidash spent energy to retreat.").

**Art (F063):** Mega Rapidash has a new party icon and back sprite, drawn by the owner.

**Debug menu (F063, developer):** Give X… → Find egg… searches Pokémon by name like Find item, then asks for egg moves (up to four) and its ability (talent-tree Pokémon too, since F066). Party → Edit Pokemon → Role points… steps a Pokémon's role points to the next talent gate (40, 100, 180, 255).

**Branch choice screen and PC scroll bar (F061, D113):**
- A talent branch point now opens one screen listing every option, with the play-style suggestion marked and a comparison against the current move (type, kind, power, accuracy, energy; better in green, worse in red) and the move's description. In battle, after a Rare Candy and after evolving.
- Evolving no longer picks a branch's new fork silently: the old moves settle it where they can, otherwise the evolution scene asks.
- The PC shows a scroll bar on the box's right edge.

**Playtest fixes (F060, D112):**
- The battle move list has more room around its rows; type icons keep their colours from battle to battle; FIGHT no longer flashes the old four-move box; FIGHT opens on the last move the Pokémon used.
- An Exhausted Pokémon with nothing left to use says it is too exhausted to fight, and no longer stays on screen as the battle fades out.
- Mom hands you the Running Shoes as soon as you arrive in Littleroot.
- The Hollow Grove off Route 101 has one way in, at the bottom; nobody pops into view as you walk back out.
- The party menu shows a small cog on a Pokémon wearing empty gear; the GIVE / TAKE box fits its options.
- PC: Up from PARTY POKéMON goes to the end of the list, and Down past the end comes back to the top.
- With Mega Evolution armed, your Pokémon glows.
- Mega Rapidash's back sprite matches Rapidash's size, its front fills the frame and its party icon faces the same way as the others.

**Leppa Berry (F036b):** using a Leppa Berry from the Bag restores 25% of a Pokémon's energy, like an Ether (held, it still kicks in when the Pokémon is tired). Ether, Max Ether, Elixir and Max Elixir descriptions now talk about energy, not PP.

**Talent editor (developer):** hovering a move shows a red × on each link coming into it: on the line from the move before (unlinks it, so it starts its own path) and where each dashed prerequisite line arrives (removes that requirement). One click; ⌘Z undoes it.

**Talent editor: role gates shown (D118, developer):** each move tile shows the role affinity it needs ("Def 60": set for that move; grey: the default for its level and place on the branch), and the inspector's Role points shows the move's gate and its default (with a −/+ stepper). Layout puts the tree first: one-row header, Abilities and Egg moves fold away under the move list, Fit button on the tree toolbar.

**Talent editor: Copy tree from (F062a, developer):** each Pokémon has a "Copy tree from…" menu listing its evolutions and forms. Copying gives it that form's branches and levels, and lists every move it learns at a different level (ticked to use its own), moves it can't learn and moves left to place.

**Talent trees reset (F062b, D114):** every Pokémon now learns each of its moves on its own branch, at the level it learns it in the main games (evolution moves when it evolves), with no upgrade chains, forks or requirements apart from Counter's Defense gate. The trees are a clean base for the owner to build on. Saves remap their talents on load.

**Elite Four and Champion (F040d, D111):** each now has six fully evolved Pokémon (Sidney's Mightyena is now Omniyena), every one holding an item, and their last Pokémon Mega Evolves: Mega Absol, Mega Banette, Mega Glalie, Mega Salamence and Mega Gyarados.

**Release save check (F059, developer):** each release is now checked automatically: a game saved on the previous release must load on the new one with the same team, money and PC.

**Saves keep talent progress across updates (F058, D109):** when an update changes a Pokémon's talent tree, a save from an earlier version is updated automatically when loaded. Moves it had stay where the new tree still has them; otherwise the closest match is used; a branch with nothing to match starts from what the Pokémon's level reaches. Nothing asks you to choose. Saves from this release onward carry forward.

**Safari Zone (F057, D108):** Pokéblocks are gone from the Safari Zone. In a Safari battle you choose Ball, Bait, Rock or Run: Bait makes the Pokémon much less likely to run but harder to catch, a Rock makes it easier to catch but more likely to run. The Pokéblock feeders do nothing.

**Contests are closed (F056, F056b, D011, D106):** the Lilycove Contest Hall is closed for maintenance and its door is locked. A doorman who knows nothing stands outside, maintenance crates sit by the door, and the sign has a notice. The Safari Zone no longer asks for a Pokéblock Case. Under the hood, contest ribbons can no longer overwrite the talent and energy data kept in those fields, and very old saves (before 0.6.0) also have their Day Care Pokémon cleaned up when loaded.

**More Mega Stones (F039e, D074-3):** after the League, the 45 Legends: Z-A Mega Stones (Clefablite, Meganiumite, Raichunite X and Y, Garchompite Z…) and Rapidashite can be found in the Safari Zone's new areas, the Desert Underpass, Artisan Cave and around the Battle Frontier.

**Battle gear, part 1 (F054a, D101):**
- A Pokémon needs gear to hold items. A Gear Strap (any Pokémon) holds one item; themed gear holds two and suits Pokémon by egg group: Saddle (Field), Harness (Flying), Fin Band (Water), Shell Clasp (Bug), Belt (Human-Like), Scale Collar (Monster, Dragon), Garland (Grass, Fairy), Charm Cord (Mineral, Amorphous, Ditto). Legendaries wear a Crown. Names are provisional (owner approval).
- Put gear on from the Bag (USE or GIVE). GIVE fills a free second slot without asking; TAKE takes items one at a time, then the gear.
- Pokémon going into the PC give their gear and items back to the Bag ("This Pokémon's gear has been returned to the Bag."). The PC menu no longer has MOVE ITEMS. The Day Care keeps a Pokémon's gear and items (an Everstone or Destiny Knot still works for breeding).
- Wild and gift Pokémon holding an item come with a Gear Strap. Evolving into a Pokémon that cannot wear its gear returns the gear.
- Shops and the smithy come in part 3; the Gym 7 dev checkpoint gives gear to try.

**Battle gear, part 2 (F054b, D101):**
- Both slots work in battle. Two of the same item both count (two Leftovers heal twice, two Life Orbs stack). Berries, Focus Sash, Choice items, Mega Stones and most other held items work from either slot (Eject Button, Red Card, Blunder Policy and a few others still need the first slot).
- Knock Off, Thief, Trick and similar moves take the first slot's item; the second item then moves up.
- After battle each slot gets its item back, except berries that were eaten. Opponents' Pokémon have one slot.

**Battle gear, part 3 (F054c, D101):**
- Poké Marts sell the Gear Strap; some towns also sell one themed gear.
- A smithy now works behind each Poké Mart counter: bring a Gear Strap and ₽2,000 to have it reworked into any themed gear.
- Legendaries come with a Crown (worn if they join the party, otherwise put in the Bag).
- Gear can be found: Gear Straps on Routes 102, 104, 109 and 116, and each themed gear once somewhere in Hoenn.
- Old saves: party Pokémon holding an item get a Gear Strap; items held by Pokémon in the PC go to the Bag.

**Move Cores (F055, D102, D103):**
- TMs are now Move Cores, named after their move ("Flamethrower Core", no numbers), in the Bag's CORES pocket.
- A Pokémon wearing a Core (either gear slot) can use its move in battle if it could learn it. Cores are never used up.
- After 10 battle uses the Pokémon masters the move at the end of the battle and keeps it without the Core. Progress belongs to the Pokémon and is kept when the Core comes off.
- The party GEAR panel shows each Core's progress: "6/10 USES", "MASTERED" or "CAN'T USE".
- Old saves: TMs in the Bag and held TMs become Cores; moves already taught stay.
- The 10th use masters the move straight away: "Charmander has mastered Brick Break!" (D104).
- A Core cannot lend a move the Pokémon's talent tree has already passed; the GEAR panel says OUTGROWN (D104).
- New Move Core icon (owner art), with the gem coloured by the move's type.
- The Bag's CORES list shows just the move name ("Flamethrower").
- A Pokémon trains one Core at a time: its progress stays when the Core comes off or the Pokémon goes into the PC, and is replaced only when it starts using a different Core (giving one says so) (D105).

**Battle gear, part 4: gear screens (F054d, D101):**
- Party menu: ITEM is now GEAR. It opens a panel with the gear and each slot, with item icons; pick a row to GIVE or TAKE just that one. Gear comes off once its items are taken.
- Summary: the SKILLS page shows GEAR and ITEMS (two items take turns in the box).

**PC storage is one list (F053, D099-3, D100-5):**
- The PC now holds 270 Pokémon in one list instead of boxes: no box names, numbers or title bar; ▲/▼ arrows show when the list can scroll that way, and the button says CLOSE. Up/Down scroll a row at a time past the top or bottom row; Left/Right past the edge column, or L/R, jump a screen (5 rows). Depositing puts a Pokémon in the first free place, with no box to choose. Messages say "the PC" instead of a box.
- **Storage from anywhere (owner request):** the first time you finish using a PC, a Storage System aide walks over and gives you the {PKMN} Box Link. While you have it, the Start menu has STORAGE (under BAG), which opens the PC menu wherever you are. No need to register or use the item.
- **Old saves:** Pokémon in the old 10th box move into free places when the save loads (nothing is lost; if the PC is full they wait until there is room).

**HMs become key items (F052, D100):**
- **Relearning former HM moves (F052b, D101):** once a giver has moved on, someone nearby teaches the move instead: Fly in Fortree's Pokémon Center, Dive in Mossdeep's, Waterfall in Sootopolis's, and Strength from Wanda's boyfriend in Verdanturf. Late in the game, the Move Master in Ever Grande City's Pokémon Center teaches any of them whose tool you carry.
- Cut, Flash, Rock Smash, Strength, Surf, Fly, Dive and Waterfall are done with reusable key items named after Pokémon Infinite Fusion's: Shears, Lantern, Pickaxe, Hand Truck, Surfboard, Teleporter, Scuba Gear and Jetpack. You get each where the HM used to be given, and it needs the same badge as before. No Pokémon has to know the move, and none pops out.
- Face the obstacle and press A, or use the item from the Bag or with SELECT. The Teleporter opens the fly map.
- Whoever gives an item also teaches its move for battle, free, and again whenever you talk to them (where they stay around).
- HM moves are ordinary moves now: they can be forgotten, and the party menu no longer lists them as field moves.
- Old saves: the Bag is rearranged once (more Key Items room, the TM case loses its HM slots) and the key items for HMs you already received are added.

**Full talent roster (F050, D098):**
- Every Pokémon and form now has every level-up move on its talent tree: 1,644 moves that were in no tree (and often unobtainable) were placed, most on a branch of their own so a build can keep them together; stronger moves of the same kind extend a branch as upgrades. TMs, HMs, tutors and egg moves still teach everything else, as before.
- Teaching a later move on a branch (TM Flamethrower to a Charmander) jumps straight to it: it replaces the earlier move, earlier moves on that branch close, and the fork on the way is decided. A move that was actually learned still counts for requirements; one that was jumped over does not. A TM for the path a Pokémon did not take is refused and not used up.
- Move tutors and inherited egg moves now teach through the talent tree (before, the move was lost after the next battle). A hatched Pokémon starts on the branch of the egg move it inherited.
- Debug: Give X… → Talent grant kit.

**Battle list of up to 32 moves (F049, D096-1/D096-2):**
- A Pokémon's battle list can now hold up to 32 moves, one per talent branch (was 8), so hand-made trees in the talent editor can have more than 8 branches. The editor warns above 16 branches (trees aim for about 16, leaving room for taught moves) and refuses more than 32; auto-populate fills up to 16. Today's trees still have at most 8 branches, so a taught (TM) move always finds a free place.
- The opponent's AI now weighs every move in its list; before, moves past the 4th were only picked when something else raised them.
- **Old saves:** talent progress (branch choices, TM jumps, mastery pips) is stored in a new per-Pokémon block, so a save from an earlier build does not carry it over (D096-2: start a new game).

**Talent tree editor (F048, D097 provisional; for the director):**
- **Dragging is clearer (owner request):** while you drag, the level grid scrolls when the pointer reaches its top or bottom edge, and bars there say how many moves are out of sight that way. A link drag (top handle or star) draws a faded arrow that snaps onto the move under the pointer. That move turns green (or red if it can't take the link), and after you drop, both moves pulse and the new link flashes.
- **Editor polish (owner feedback):** edge scrolling during a drag is slower and the same on any screen refresh rate (starts at about 60 px a second at the edge, about 520 past it). A drop target only turns green if the link will actually be made. Save mapping is greyed out when there is nothing to save. The edit screen shows the Pokémon's completion: Complete / In progress / Needs review, a progress bar, and how many learnset moves are left.
- **Fix (owner report):** saving new branches on a Pokémon whose family came from the game (Bulbasaur) failed the game's check, "Ivysaur: branches must start with Bulbasaur's". Its evolutions now get those branches too, at the same positions, and the save message says which were added. Megas and other forms are not changed.
- **Starts from the game's trees:** every Pokémon's current talent tree is loaded into the editor (1,264 Pokémon, shown as "Imported" until you save them), so the editor and the game agree from the start. Branches that start with a choice and moves that follow a choice whichever option was taken are drawn as such and can be toggled in the Inspector. No gameplay change: the game's trees are identical (text layout of `talent_trees.json` normalised once).
- **`./scripts/talent_editor.sh`** opens a local web app to hand-make talent trees: shared move branches linked move to move, mapped onto each Pokémon with levels and requirements (moves learned first, role points), ability nodes, drafts with undo, auto-populate, save into the game data, and "Playtest in mGBA" (a separate ROM that boots into the Battle Lab with the Pokémon set up).
- **For players:** the Charmander and Pikachu families (with Megas, Alolan Raichu and Gorochu) have new hand-made trees, e.g. Pikachu's Electro Ball grows into Discharge, Thunderbolt or Volt Switch; Thunder Punch needs Discharge and Volt Tackle needs Volt Switch; Protect needs 40 Defense points. A Pokémon keeps a move it learned before evolving even if its evolution learns it later.

**For players (Dewford and the Whispering Grove):**
- **Whispering Grove:** redrawn as a sandy clearing in Dewford's style, reached through a gap in the trees at the south-west of Dewford that you open with Cut (two trees). The trees grow back when you next come to Dewford another way, like other cut trees.
- **Dewford Town:** the Gym and its sign sit one row further north.

**For players (TM moves on evolving, D095, F046):**
- **A TM move steps aside when evolving fills the move list.** A move taught from a TM takes a free place after a Pokémon's talent branches. If evolving adds branches that need that place, the Pokémon now sets the TM move aside, says so, and the TM goes back to your Bag (HMs are never used up). Before, the TM move quietly hid the new branch (Gorochu's Fire Punch) or a second TM move fell off the list. Teach the TM again to put it over a move you choose. A TM move you already put over a move stays where it is.
- **Gorochu** has its full tree again: Raichu's Tail Whip line stays, and Fire Punch is its own 8th branch.

**For players (Gorochu, D092, F045; provisional numbers):**
- **Gorochu:** use a Fire Stone on a Raichu (not Alolan Raichu or a Mega) at any level and it evolves into Gorochu, a Fire/Electric brawler (Static, Flash Fire or hidden Reckless). It knows Fire Punch and Thunder Punch straight away. Pikachu still evolves with a Thunder Stone and Raichu can still Mega Evolve. Raichu itself is no longer fully evolved, so Eviolite now works on it.
- Under the hood: Lab LAB-024/025; dev menu Give X… → Gorochu kit; `tools/ascension/assets/gorochu_sprites.py` converts the owner's sheet when it arrives.

**For players (Mega Rapidash and Solarush, D089, F044; provisional numbers):**
- **Mega Rapidash:** Rapidash holding the new Rapidashite Mega Evolves in battle into a Fire/Flying pegasus with Aerilate (its Normal moves become Flying and hit harder). It attunes and stabilises like every other Mega (D059). Rapidashite is not placed in the world yet.
- **Solarush:** breed a Rapidash with a Zebstrika at the Day Care (either one can be the mother). Each egg has a 25% chance to carry **Spark Kindler**: its Ponyta hatches knowing Spark, its Blitzle knowing Ember. From Lv. 50 such a Rapidash or Zebstrika evolves into Solarush, a Fire/Electric zorse.
- **Spark Kindler:** landing a Fire attack makes the next Electric attack deal 30% more, and the other way round, back and forth. Switching out resets it.

- **Mega names (D091):** a Mega Evolved Pokémon you haven't nicknamed is called "Mega Charizard X" in battle ("Mega Charizard X used Flamethrower!"), on its HP bar, in the party and on its summary, and Mega Evolution names the X or Y form. Where the full name is too long for the HP bar or party menu it reads "M.Charizard X". Nicknamed Pokémon keep their nicknames.

**For players (Omniyena, D084, F042):**
- **Omniyena (D084, F042):** Mightyena can evolve. From Lv. 36, a Mightyena that knows Counter (or the move that replaces it in the same talent line, such as Iron Tail) evolves into Omniyena, a Dark/Fighting counterattacker, on its next level-up. Mightyena learns Counter at Lv. 33 once it has done enough defending (most will have). Omniyena arrives knowing Brick Break and later learns Endure, Taunt, Crunch, Jaw Lock, Close Combat and Reversal. Abilities: Intimidate, Strong Jaw (biting moves hit harder) or Moxie (Mightyena with Quick Feet gets Strong Jaw). Base stats 85/120/100/60/65/75.

- **Omniyena's back sprite:** new over-the-shoulder art, sized like the other back sprites.
- **Evolving mid-battle:** a Pokémon that evolves before its turn comes (the foe fainted first) no longer goes on to use a move on an empty field, or a different move from the one you chose.

**Under the hood:** new evolution condition `IF_KNOWS_MOVE_LINE`; the talent tree check accepts a line changing on evolution (`evolves_from`); the Battle Lab scenario block is 8 KB (29 scenarios); Lab LAB-020/021.

**For players (0.10.0 playtest, D086):**
- **Energy matters more:** moves cost more energy (a damaging move costs its power ÷ 4 as a percentage of max energy, up from ÷ 6: Tackle 10%, Flamethrower 22%; status moves 8%, up from 5%), and energy regenerates more slowly in battle (2% per action, down from 3%).
- **Wild Pokémon** no longer waste turns on a move that can't do anything: Wurmple stops using String Shot once your Speed can't fall any further (the same for any move that only raises or lowers stats already at their limit).
- **Your rival in Oldale** now waits in the town square, where you see her as you come up from Route 101, and walks over to challenge you; she used to pop up out of nowhere on the road. Afterwards she heads on west, ahead of you.
- **The opening montage:**
  - Volo and the two Convergence observers have the build of the game's other people: shorter and broader (about 14–17 × 21 pixels, like Steven), no longer tall and thin.
  - Mewtwo in its tank has no shadow (it was drawn half a tile to the left, under the glass).
  - Team Magma and Team Aqua sound like themselves: the Magma grunt talks of mountain carvings, the records and the Leader; the Aqua grunt of waves, what's missing and getting the Boss before the tide comes in.


**For players (0.10.0 playtest, round 2, D087):**
- **Energy matters even more:** a damaging move costs its power ÷ 3 as a percentage of max energy (Tackle 13%), a status move 10%.
- **Boosts are expensive:** Spd+ or Pow+ costs twice the move's energy, All+ three times (were 1.5× and 2×), so All+ is a big play, not a habit.
- **One move list:** FIGHT goes straight to a scrollable list of all your Pokémon's moves, grouped under ATTACK, GUARD, TRAP, COUNTER and SUPPORT headers like the summary page. A move that fits more than one (Iron Tail: attack or guard) is under each; pick the row for how to use it. B goes back to FIGHT / BAG / POKéMON / RUN.
- **Evolving:** a Pokémon evolves mid-battle only if the battle goes on; when its level-up ends the battle, it evolves afterwards as usual.
- **Talent branch points:** when a talent can grow in more than one way, you choose ("Grow into Leer?"), in battle too; the first offer is the one that suits how the Pokémon has been fighting.

**Dev:** `convert_sprite_sheet.py` takes `--xscale` to widen a figure.

## 0.10.0 — A title of its own
**For players:**
- **A new title screen (D083):** the rift over a night sea, with Mega Rayquaza's silhouette fading in out of its light, bobbing and glowing, clouds drifting behind it, and "ASCENSION" under the POKéMON logo.
- **The opening montage (D082, A17, A18):**
  - Team Magma and Team Aqua each uncover one of two matching ancient altars, Magma's marked Omega at the back of a dig, Aqua's marked Alpha at the back of a flooded sea cave, and each believes it has found the next piece.
  - The two Convergence observers have their own sprites; the field agent is also the observer you glimpse after Stillwater Hollow.
- **More experience (D079, D081):**
  - Twice the experience from wild Pokémon, and three times from trainers' Pokémon (twice, times the classic 1.5× trainer bonus), now that battles last longer.
  - Gym leaders and bosses give that much again for each layer of their health bar, up to 6× more from the Champion.
- **HMs (D080):** an HM goes into a Pokémon's move list like any taught move, and a Pokémon that knows it anywhere in that list (not just its first four moves) can use it outside battle once you have the badge. It stays usable even after the list grows past it, and if the list has no room it is still learned for use outside battle.
- **The footprints man (D079):** he now stands in Route 101's west gap, sketching tracks, and won't let you into the trees yet. Once you've met him, he runs after you in Oldale, panicked: he's seen what made them. After that he's back in Oldale and the way west is open.
- **Fixed:** after a shrine encounter, the two Poké Balls no longer show on the black screen before you wake up.
- **Battle menu:** the list of commands (Attack, Guard, Trap, Counter, Support) is only as tall as its five rows; the move list keeps its full height.
- **Fixed:** a Pokémon that knows more field moves than its party menu can show no longer corrupts the menu: moves you can only use from the menu (Fly, Flash, Teleport, Dig, Softboiled…) are listed first, and Cut, Rock Smash, Strength, Surf, Dive, Waterfall and Rock Climb still work by facing the obstacle.

**Dev:** the nightly build's "release excludes the Battle Lab" check looks only for the Lab's own code and the dev checkpoints (it had matched the energy-combat helpers every build needs, and failed every night since 29 November). `tools/ascension/assets/` gains `title_screen.py`, `title_banner.py` and `altar_sprites.py`, and `convert_sprite_sheet.py` takes arguments; `tools/ascension/maps/montage_sites.py` builds the montage caves and `render_map.py` renders a bare layout.

## 0.9.0
**For players:**
- **Playtest fixes:**
  - Mega Evolution: in FIGHT, press START on the move list ("START: Mega"), then pick the move.
  - Volo and Iron Valiant are drawn at a person's height.
  - Trees on the new quest maps are whole, with proper edges.
  - Iron Valiant's shrine encounters end at its first hit; losing to it in the Sleeping Vault sends you back to a Pokémon Center.
  - A boss's HP bar starts in its top layer's colour, and the first move of a battle no longer says it "acts again".
  - The man sketching footprints in Oldale now tells you what he glimpsed and which way it went (west off Route 101). Each relic has an inscription that names it as you pick it up.
  - In its battles Iron Valiant is only "a wild Pokémon", and it stays out of the Pokédex until the scene after you leave Stillwater Hollow names it.


- **A faster start (F038a, D054):** a new game begins as you step off the truck in Littleroot. Mom welcomes you in one line (she's set your clock), and you're free to head straight for Prof. Birch. No trip upstairs, no visit next door first.

- **Birch's three questions (F038b, D055):** after you give your name, Prof. Birch asks about a storm, a map and what you'd like to fall asleep to. Your answers decide which starters wait in his bag: one Grass, one Fire and one Water, from any region. The one you pick starts with a slight lean towards your kind of battling.

- **Less back and forth (F038c):**
  - Prof. Birch hands you the Pokédex, Poké Balls and your Running Shoes as soon as you've rescued him.
  - Your rival challenges you in Oldale on your way north, using a starter from the trio you were offered.
  - Wally's catching lesson is shorter.

- **Playtest fixes (#63):**
  - In FIGHT, each move's type tile sits just left of its name. The tile beside the move box now lines up, and both clear when you back out to the action list.
  - Mega Evolution now reads "Swampert evolved into Mega Swampert" (not "into Swampert"), in battle and on the evolution screen.

- **The opening montage and the truck (F038d, D057):** after Birch's questions, a short scene-by-scene montage hints at what's happening far away and long ago (press START to skip it). Then a brief ride in the moving truck, and you step out into Littleroot.

- **Mega Evolution, the ORAS way (F039, D059, D071–D075):**
  - With the Mega Bracelet, a Pokémon holding its Mega Stone can Mega Evolve for one battle. One that has Mega Evolved and reaches level 100 holding its stone can take the form for good.
  - On Route 120, Steven gives you your starter's Mega Stone and an Eon Ticket. Sail from Lilycove to Southern Island, where Latios or Latias (which one depends on your answers to Prof. Birch) joins you, and Steven gives you the Mega Bracelet.
  - The other one roams Hoenn: when you meet it, you'll see it swoop in.
  - Mega Stones are hidden where Omega Ruby and Alpha Sapphire put them, and some people around Hoenn have one to give you. Some only appear after the trouble in Sootopolis, or after the League.

- **Oldale (F035a):** the man sketching footprints never blocks your way any more, and what he found is stranger than he expected.
- **Curious notes (F035a):** after your adventure starts, Prof. Birch's field notebook lies open on his desk, and a travelling folklorist lingers by Oldale's west road.

- **Echoes of the Forgotten (F035b–g, D077; on its branch until the owner's playtest):** an optional quest from Route 101 to Mt Chimney's foothills. Four hidden shrines (west of Route 101, south of Dewford, south of Route 117, south of Route 112), each with its own puzzle, a strange steel Pokémon that can't be beaten there, and a relic. All four relics wake a stone on Route 112 and open a cave with strong wild Pokémon, a real fight, and Jirachi.

- **Fixed:** skipping the opening montage with START while a line of text was showing freed its text twice, which could corrupt memory (a malloc assert in dev builds).

- **The montage's summit:** Volo now has his own sprite, and his challenger, who wasn't showing at all, appears.

- **Route 102 (F038c-2):** Youngster Allen's new Machop waits for you to hit, then strikes back: your first taste of COUNTER.

- **Battle length (F040):**
  - Every hit lands harder (one setting for the whole game), so early wild battles end in a few moves.
  - Trainers' Pokémon are higher level on Normal and Hard.
  - Gym leaders and bosses have stacked HP bars that you break one colour at a time, more of them as you earn badges; the Champion has six. A broken bar stays broken.
  - Stronger opponents play smarter.

**Dev:** `tools/ascension/shots/opening.shots` plays NEW GAME to the Route 101 call for help headless.

## 0.8.0 — A campaign you can finish
**For players:**
- **Fixed:** a battle could hang on an empty message box when an AI-played Pokémon chose a move its energy could no longer pay for (a trap or rain changed things after it decided). Opponents now always pick a usable move.
- **Defense** is spelled the American way everywhere (D051).
- **TALENTS, clearer (F028c, D051):**
  - The next node to unlock shows "???", like later ones; only learned nodes show their names.
  - The details box lists each requirement in green (met) or red (not yet): level, role affinity, and mastery pips for upgrades.
  - Move boxes are coloured by type (related types share a colour), with a green tick when learned.
  - Columns follow level. A line that starts late has a ghost "Lv 40" box in the first column pointing to it.
  - A fork's options stack in one column and both lead on to the next move (Mudkip: Protect or Supersonic, then Screech).
  - A row that continues off screen draws its arrow to the edge.
  - More room around each role section.
  - Header: the Pokémon's animated icon, "Leaning" in its role's colour, and one bar split by role.
- **Summary:** the contest moves page is gone (contests are cut).
- **Playtest fixes (F034c):**
  - TALENTS: up/down stays in the same column.
  - Battle: the "L: move info" panel slides in from the right, clear of the move menu.
  - Battle: the move box shows the selected move's type tile.
  - Water moves don't make a Water-type Pokémon Wet.
  - A Mega Evolution names the Mega in full ("evolved into Mega Venusaur!").
- **Items that do something again (F034b, D050):**
  - Vitamins add 10 to a role's affinity: Protein and Calcium (Assault), HP Up, Iron and Zinc (Defense), Carbos (Tactics).
  - Feathers add 1. The EV berries (Pomeg and the rest) take 10 away, so you can reshape a Pokémon.
  - PP Up raises a Pokémon's maximum energy by 5% (up to three times); PP Max gives all 15% at once. No move to pick.
- **Protect lasts until its user's next action (D052).** Before, Protect (and Detect, Endure and the rest) failed whenever its user moved last in a round, which on the timeline was almost always. Now it blocks the next attack aimed at it, even from a slower foe, and stays free. Using it again in a row can still fail (1/3, 1/9, …).
- **Smarter opponents:** they don't Protect when they would act again before you could attack, and they stop using moves that can't work (Endeavor when you have no less HP, a one-hit KO move on a higher-level Pokémon) when low on energy.

**Dev:** R+START → Give X… → **Find item…** (its screen now asks "Find which item?") and **Mega kit…** (F037).

**Dev:** a **League (8 badges)** checkpoint, and **Gym/League (auto)** plays the Elite Four and Champion in turn; `gym_regression.py --gyms 9` runs them headless (F034d). **Difficulty (cycle)** switches Normal → Hard → Easy; `--difficulty easy|hard` and `--log-dir DIR` (full game logs) added.

## 0.7.0 — Clearer talents, a smarter campaign
**For players:**
- **Fixed:** very long energy battles could crash with "Out of sprite slots": the energy-regen "+N" popup leaked sprite memory (found by the F034a gym regression).
- **TALENTS redesign:**
  - Each move line is a row of named boxes joined by arrows (Ember → Flamethrower), in its role's section.
  - Forks show the path taken, with the other path struck through. Abilities are diamonds.
  - The next node to unlock is in yellow; later ones are "???".
  - Move the cursor in any direction. The view scrolls, and arrows show where there's more.
- **Summary moves page:**
  - All battle moves (up to 8), grouped by role.
  - Pick one to read its details.
  - No reordering (the list comes from the talent tree).
  - No move relearner prompt, for the same reason (D045).

- **Campaign balance (F032):**
  - Opponents use energy sensibly: no running themselves dry, and no repeated stat drops.
  - Gym leaders have role identities.
  - Wild Pokémon rise gently with your party.
  - Norman gives you the VS Seeker for rematches.
  - Pick EASY / NORMAL / HARD in OPTION.
- **Tips:** short tips the first time energy, COUNTER, TALENTS, TRAP / SUPPORT and Wet come up. Turn them off with TIPS in OPTION.
- **Gym leaders:** each plays to their role (Defence bosses guard and counter, Assault bosses Boost, Tactics bosses trap), and their ace makes a comeback on low health (a line, full energy, +1 attack).
- **Leppa Berry:** in energy battles it restores a quarter of the holder's energy once it's Exhausted.
- **Effect timing:** Taunt, Encore, Disable, Yawn, Leech Seed and similar effects on a Pokémon count its own actions, so slow Pokémon aren't freed of them early.

**Dev:**
- The strict nightly release build compiles again.
- R+START → **Pacing readout** (F033c): per party Pokémon, its role affinity, talents reached, and the nodes it is high enough level for but can't reach yet, and why (role affinity or mastery).
- R+START → **Gym leader (auto)** (F034a): the AI plays your side against the next gym leader. `tools/ascension/shots/gym_regression.py` runs it headless from every gym checkpoint.

## 0.6.0 — Ascension: role progression, talents and evolution
**For players** (the combat overhaul is on in release builds from this version, D038):
- **New combat** (since 0.5.0, now on for everyone):
  - Health and energy bars.
  - A turn-order timeline.
  - The battle command menu: ATTACK, GUARD, TRAP, COUNTER and SUPPORT.
  - Guards, counters, traps, tactical switching and the Wet element.
  - Softer damage.
- **Play style shapes every Pokémon** (D039). Its actions build three roles: Assault, Defence and Tactics.
  - Stats lean toward its role mix. EVs are replaced.
  - Moves grow with use (mastery), level and role, along three-role talent trees. At a branch point, play style picks the path.
  - Abilities unlock in the same way, and a Pokémon only has its latest.
  - Two Charmanders can end up very different.
- **TALENTS**, next to SUMMARY in the party menu and the PC:
  - The three role bars.
  - A grid of the tree by role and level tier, in level order, with future nodes hidden as "???".
  - What each node still needs.
- **Evolution:**
  - Pokémon evolve mid-battle on the spot when they level up (B stops it).
  - A Pokémon holding its Mega Stone Mega Evolves when it levels up, using up the stone. Megas are permanent, and where there are two, the role mix picks.
- **Old saves** convert once on loading: EVs become role affinity.

**Fixes since the 0.5.0 playtest** (D036, D040):
- Energy bars appear on send-out.
- Menu rows and the L move info draw cleanly.
- Wet no longer dries and re-soaks.
- Traps announce their trigger, and a sprung Sucker Punch works.
- Soak's drip waits for its animation.

**Fixes and changes from the 0.6.0 playtest** (D042):
- The EN bar stays on a fainting Pokémon until its box slides away.
- "Sapped by the blow" appears only after a real hit.
- Messages about a Pokémon that has left the field are dropped.
- Wet lasts for the soaked Pokémon's own next two actions, so slow Pokémon stay wet.
- A wild Pokémon is "The wild X".
- Early evolutions are removed: neither a clutch knockout nor a role reaching 100 triggers one (D042, D043).
- Megas need no level: you hold the stone at a level-up.
- TALENTS:
  - Plain "???" on locked nodes.
  - Tier labels without numbers.
  - Level order.
  - Padding under the headers.
- Dev:
  - Checkpoint teams have grown with their levels and obey.
  - A Lab Growth rule, Fresh or By level.
  - LAB-017 "Grown by level".

## 0.5.0 (dev milestone, D038)
**For players:** no gameplay changes (D038). The overhaul stays in dev builds only (`ASCENSION_COMBAT` and `ASCENSION_MOVE_LIST` are off in release) until 0.6.0 brings the full talent tree and progression.

**For development (dev builds):**
- **Energy and dual bars** (F017, D023–D025): separate health and energy bars, energy costs, Exhausted, Boost, timeline turn order and bench regeneration, tried in the Battle Lab.
- **Up to 8 moves in battle** (F014): a grouped move menu (attacks, then support), four moves to a page.
- **Talent trees** (F015, D027): every Pokémon's battle moves come from a generated, editable tree (`data/ascension/talent_trees.json`).
  - Level-up growth: "Mudkip's Water Gun grew into Water Pulse!"
  - Branch points ask which move to grow into.
  - TMs jump a branch ahead, are refused once a Pokémon has grown past the move, or start a new talent path on a global chain. With a full list, the player picks the move it replaces.
  - Evolving keeps every branch, choice and TM jump.
- **Move info and battle Pokédex** (F016): L twice in the move menu shows the talent page. L in the action menu opens a panel on the opponent: types and moves seen, plus weaknesses, abilities and stats once caught.
- **Initiative timeline** (F018): end-of-turn effects tick once per beat, a recharge waits for the battler's own action, and a "Next:" strip shows the next four actors. Dual-bars singles draw energy inside the healthbox like HP.
- **Energy in the campaign** (F019): with `ASCENSION_COMBAT` (dev builds), energy replaces PP in campaign battles. It is kept between battles, recovers while walking and fully at Pokémon Centers, and Ethers and Elixirs restore it.
- **Queue a follow-up** (F020, D028): SELECT in the move menu queues the next action. It cancels itself if the target leaves, your Pokémon is Exhausted, takes a big hit or gets a status; B clears it.
- **Opponents use Boost** (F021): the AI boosts for a knock-out or to act before its target, and keeps an energy reserve.
- **Guard and counter** (F022, D030): R cycles on to Guard. Your Pokémon braces with a move instead of attacking, cutting the next matching hit by its power and type. A full block offers a counter. Opponents guard and counter too.
- **Traps and delayed actions** (F023, D031): R cycles on past Guard to four secret traps. They trigger on a switch-in, an attack, a status move, or after two beats. One per side; energy is paid when laid; light moves are also used at once. Counterplay: Rapid Spin, Defog, Court Change and Tidy Up disarm; Forewarn, Anticipation, Frisk and Keen Eye sense; a guard halves a sprung trap.
- **Tactical switching** (F024, D032): switch in with GUARD IN or COUNTER IN. The newcomer takes the hit braced ("Gyarados defended against the attack!") or hits back at once. The outgoing Pokémon pays a 10% energy retreat cost; pivots (U-turn, Volt Switch, Flip Turn) are free and immediate.
- **Elemental rules: Wet** (F025, D033): Water hits, rain, Soak, Aqua Ring and Water Sport soak a Pokémon for 2 beats; it drips while Wet. A Wet Ground-type loses its Electric immunity; other Wet Pokémon take Electric x1.5. Fire, sun or switching out dries it. The rules are a data table (`src/data/ascension_elements.h`).
- **Pacing** (F026, D034): one damage dial for every campaign battle (`ASCENSION_DAMAGE_SCALE`; 50% at first, 25% after the playtest). Pokémon effectively have four times the health against the same attacks, so ordinary hits rarely knock out. Over-levelling and setups still can.
- **0.5.0 playtest fixes** (D036):
  - **Battle command menu:** FIGHT opens ATTACK / GUARD / TRAP / COUNTER / SUPPORT, then a big list of the moves for that action, with each move's Boost (LEFT/RIGHT) or trap trigger shown per row. R cycling is gone.
  - **Move roles:** Guard, Trap and Counter use hand-picked moves (`src/data/ascension_move_roles.h`, a starter list). A Counter action waits, then strikes back after the next opposing hit. The AI lays traps and uses counters.
  - **Damage:** campaign and default Lab damage is now 25% (`ASCENSION_DAMAGE_SCALE 3`); Lab dial 100/50/33/25.
  - **Talent tree in the summary:** on the battle moves page, A then SELECT shows a move's talent branch ("Next: ??? at Lv. 21", "2 paths at Lv. 32", "Fully grown"). Future moves stay hidden. The in-battle talent page is gone.
  - **Fixes:** energy bars no longer vanish during stat animations; GUARD IN / COUNTER IN can be cancelled with B; a newcomer no longer acts before the opponent after a switch; the AI stops setting up at +2; the retreat cost is 15% and announced; a fully blocked attack loses its side effects on the target; the Wet drip disappears with the Pokémon.
- **Re-test fixes** (D040):
  - Energy bars appear with the healthboxes.
  - The command menu's rows no longer clip each other, and its cursor skips actions with no moves.
  - L move info draws cleanly over the move list.
  - A second Water move keeps a Pokémon Wet instead of drying and re-soaking it.
  - Traps announce "…'s trap was triggered!" on the hit, and a sprung Sucker Punch no longer fails.
  - The Wet drip waits for the soaking move's animation to finish.
- Fix (dev): Dual-bars Pokémon at full health no longer show "stamina was sapped" without being hit.

## 0.2.0 — 2026-11-26 — Battle Lab foundation
**For players:** no gameplay changes. The 0.2.0 patch plays exactly like 0.1.0. Everything below is in dev builds only: release builds contain none of the Lab or checkpoint code, and its few small hooks into the battle engine compile to nothing (checked by the nightly CI build).

**For development (dev builds):**
- **Battle Lab** (F007–F012): a sandbox for real battles, opened by `./scripts/play.sh --lab`.
  - Both teams can be edited: up to 6 Pokémon, with species and form, level, moves, ability, item, nature, IVs, starting HP and status.
  - Rules: trainer 1v1, trainer 2v2 or wild; weather, terrain, opponent AI and RNG seed.
  - In battle, SELECT → Lab: Restart replays the same setup and Lab: Quit returns to the Lab with edits kept.
  - The last result and seed are shown, and any battle can be replayed exactly.
  - A turn-by-turn battle log appears in mGBA (Tools → View Logs).
  - Scenarios are JSON files in `lab/scenarios/` (LAB-009: 6v6 trainer battle; LAB-010: over-levelled wild Pokémon), injected into a separate Lab ROM with its own save (D022). Your campaign save is never touched.
- **Dev checkpoints** (F007b): R+Start → Checkpoints… jumps to 10 story points: start, Poké Balls, and outside each of the 8 gyms, each with a ready team, items, money and the story state of a normal run.
- Fixes in Lab battles: Pokémon always obey, a seed replays exactly regardless of input timing, and wild opponents keep the item they were given.

## 0.1.0 — 2026-11-26 — Foundation
- First release: RHH pokeemerald-expansion `expansion/1.17.2` (commit 79dd4369) with full history (D010), published as a `.bps` patch for your own Pokémon Emerald (USA/Europe) ROM.
- Game: link-cable, e-Reader and Mystery Event save data removed; redundant Pokédex flags removed; PC reduced to 10 boxes. This frees 12.4 KB of save space and working memory.
- Scripts for Apple Silicon Macs: `setup.sh`, `doctor.sh`, `build.sh`, `test.sh`, `play.sh`, `status.sh` and the guided `release.sh` (no sudo; pinned ARM toolchain in `.local/`).
- CI: pull requests only, selective (docs only, changed tests or full), tests split across 4 machines, incremental build cache, and nightly build and test badges.

## Before 0.1.0
- F000 scaffold review and F001 upstream audit; documentation bootstrap (vision, operating instructions, roadmap, battle design, Battle Lab specification, testing and workflow).
