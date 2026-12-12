# Talent-tree redesign — sample lines for ChatGPT (F047 planning, v2)

> How to use: paste everything below the line into ChatGPT. Iterate with it until you're happy, then ask it for the final answer in the OUTPUT FORMAT (the teachables catalogue, one YAML block per line, then the rules list) and paste that back to Claude Code. Claude will check it, extract the rules, and build it.

---

You are helping me (the game director) hand-design **talent trees** and **teaching rules** for a Pokémon ROM hack called *Pokémon Ascension* (built on pokeemerald-expansion, so every move and ability from Gens 1–9 exists). I'll design a sample of lines with you. Afterwards a coding agent will study these samples, extract **deterministic rules** from them, and apply those rules to all ~800 evolution lines and every TM, HM and tutor move. So consistency and stated reasoning matter as much as the trees themselves.

## How the game works (with the changes we're making)

- **No move learning by level-up and no relearner.** A Pokémon's moves come from its talent tree, plus moves taught by TM, HM or tutor.
- **Branches.** Each branch gives the Pokémon **exactly one active move at a time**: the furthest node it has reached on that branch. The battle list is simply one move per branch.
- **Capacity: up to 32 branches (so 32 moves) per Pokémon.** We are lifting the old limit of 8 (and the original 4). But **design each species' own tree to about 16 branches at most** (most species around 8–12), to leave room for taught moves and keep battles readable. Big move-pool Pokémon (Mew-like) may go higher if it's worth it; say why.
- **Nodes.** A node is a move. It unlocks when the Pokémon reaches the node's **level**, has enough **affinity** in the branch's role (deeper nodes need more), and, for an upgrade, enough **mastery** (uses) of the move before it. I'll derive the affinity and mastery gates from depth, so in the tree you only give levels.
- **Upgrades replace.** Moving along a branch replaces the earlier move (Ember → Flamethrower: Ember is gone).
- **Forks.** When a node has two or more children, the **player picks one** when it unlocks (at most 4 options). The other options are closed for good.
- **Roles.** Every branch has one role: **Assault** (damage), **Defense** (protection, recovery, walls, counters) or **Tactics** (status, setup, hazards, field, disruption). Battles grow affinity in the role the Pokémon uses (its "leaning"), which gates deeper nodes. Affinity per role runs from 0 to about 255; tiers today are 0 / 40 / 100 / 180.
- **Abilities** are nodes too: a Pokémon's ability is the last ability node it unlocked (it starts with its species ability). Each ability node has a role and a level.
- **Evolution keeps the tree.** An evolved form inherits every branch of the previous stage (including branches added by teaching), in the same order, and may extend those branches with new nodes and add new branches after them. Branches are never removed on evolution.
- **Level 0** in the data means "learned on evolving". Level 1 on an evolved form usually means "move reminder only" in the official games.
- **Megas** have **no moves of their own** in the official games (they share the base form's moves). In this game a Mega happens in battle with its stone, and later can become permanent ("attunement"), so a Mega form gets its own tree. It must keep all of its base form's branches in the same order (so progress carries both ways); it may extend them and add branches. Mega Rapidash already has a custom tree, for example.
- **Split evolutions** (Gloom → Vileplume or Bellossom; Kirlia → Gardevoir or Gallade; Eevee → 8 forms): each result keeps the shared branches; this is where the split should feel different.
- **Gorochu** is our custom Fire/Electric evolution of Raichu (Fire Stone). It's provisional; you can shape its tree freely within the rules.

## Teaching moves (TMs, HMs, tutors): the new rules

Which species can be taught which move stays as in the data ("Teachable" lists). On top of that:

1. **Teaching a move that is on the Pokémon's own tree unlocks that node**, and the Pokémon progresses along that branch from there (later nodes keep their normal gates).
2. **Some taught moves can progress into others** through the talent tree (e.g. a taught Flamethrower can later grow into Fire Blast).
3. **Teaching a move that isn't on the Pokémon's tree adds a new branch** to its tree, rooted at that move. That branch can have its own later nodes. It takes one of the 32 places, and evolutions keep it.
4. **Moves can have requirements** before they can be taught, for example:
   - a minimum level;
   - a leaning: a minimum affinity in a role (e.g. Assault 40);
   - another move already learned: the Pokémon holds it, or holds a later move on the same branch (e.g. no Flamethrower unless it has Ember, or Ember already grew into something).
   A move with no requirements is fine too. Requirements should feel fair and readable, never arbitrary.

Things for you to propose (as rules, and list anything you're unsure of under `questions`):
- What happens when the move is on the tree but the branch has **already grown past it**, or the player **took the other option at a fork** (refuse? add it as a new branch instead?).
- When rule 1 applies, whether the move's **requirements** still apply (the tree node may already imply them).
- Whether a taught move that matches the prerequisite of another branch **replaces** that move (an upgrade on its branch) or sits **beside** it (a new branch). Example: Pikachu holds Thunder Shock; you teach Thunderbolt and it isn't on its tree.
- **HMs** are needed to get around the world (Cut, Fly, Surf, Strength, Flash, Rock Smash, Waterfall, Dive). Their requirements must never block story progress for a Pokémon that can learn them. Once learned, an HM stays usable in the field even after its branch grows past it (already built).
- **Egg moves** today join the Pokémon's tree when it hatches. Say if they should follow these teaching rules too.
- Whether the **same requirements apply to every species**, or a species may override them (e.g. a Fire-type gets Flamethrower with fewer requirements).

The moves taught in this game:
- **TMs (50):** Focus Punch, Dragon Claw, Water Pulse, Calm Mind, Roar, Toxic, Hail, Bulk Up, Bullet Seed, Hidden Power, Sunny Day, Taunt, Ice Beam, Blizzard, Hyper Beam, Light Screen, Protect, Rain Dance, Giga Drain, Safeguard, Frustration, Solar Beam, Iron Tail, Thunderbolt, Thunder, Earthquake, Return, Dig, Psychic, Shadow Ball, Brick Break, Double Team, Reflect, Shock Wave, Flamethrower, Sludge Bomb, Sandstorm, Fire Blast, Rock Tomb, Aerial Ace, Torment, Facade, Secret Power, Rest, Attract, Thief, Steel Wing, Skill Swap, Snatch, Overheat.
- **HMs (8):** Cut, Fly, Surf, Strength, Flash, Rock Smash, Waterfall, Dive.
- **Tutors (Emerald, 10):** Swagger, Rollout, Fury Cutter, Mimic, Metronome, Sleep Talk, Substitute, Dynamic Punch, Double-Edge, Explosion.
- **Tutors (Battle Frontier, 20):** Soft-Boiled, Seismic Toss, Dream Eater, Mega Punch, Mega Kick, Body Slam, Rock Slide, Counter, Thunder Wave, Swords Dance, Defense Curl, Snore, Mud-Slap, Swift, Icy Wind, Endure, Psych Up, Ice Punch, Thunder Punch, Fire Punch.

## What's wrong with the current trees (why we're redesigning)

The current generator groups moves by **type + category** ("Electric Special", "Normal Status") into straight lines. Problems:

1. **Branching is shallow.** Real families of moves should branch. My illustrative example (not final) for an Electric family:
   - Nuzzle → Spark
   - Spark → Discharge **or** Wild Charge
   - Discharge → Thunder Shock **or** Electro Ball; Thunder Shock → Thunder
   - Wild Charge → Volt Tackle **or** Thunder Punch
   (So a branch is a small tree of moves, not just a line, and power doesn't have to rise strictly at every step if the choice is interesting: physical vs special, reliable vs risky, utility vs power.)
2. **All status moves of one type replace each other.** A defensive or tactical Pokémon may want several status moves side by side (e.g. Thunder Wave **and** Light Screen **and** Nasty Plot). Put moves that should coexist on **separate branches**; put moves that are alternatives or upgrades of each other on the **same branch**.
3. **Megas and split evolutions** got no deliberate design; they're just regenerated from the same move pool.
4. The old 8-move cap forced everything together. With 32 places, use the room for meaningful variety, not to include every move.

## What I want from you

1. **A teachables catalogue:** requirements and growth for every TM, HM and tutor move listed above (so it works for every species, not only these lines).
2. **Trees** for every species in the lines below (including Megas), using the data provided: types, stats, abilities, level-up moves, teachable moves and egg moves. Guidelines (break them if you have a good reason, and say so):
   - Prefer moves the species can learn in the data. You may use any other real move if it fits the design; mark its source.
   - Keep levels sensible: early stages get early nodes; strong moves come late. Respect the official level-up levels where they make sense.
   - Shape each species around its stats (physical vs special attacker, wall, fast support) and its typing.
   - Decide which teachable moves belong **in the tree** (reached by levelling, and unlocked early by teaching, rule 1) and which should stay **teach-only** (added as a new branch, rule 3). Not every teachable move should be in the tree.
   - Split evolutions and Megas should each have a clear identity.
   - Keep fork options meaningfully different (not just two moves that do the same thing).
   - Ability nodes: give each species its sensible abilities as nodes with a role and level (its first listed ability is the starting one and needs no node).
   - Use **exact official English move and ability names**.
   - If you're unsure about something that's a gameplay decision, list it under `questions` rather than deciding silently.

## OUTPUT FORMAT (strict; I'll paste this back to a program)

First, one fenced ```yaml block for the catalogue:

```yaml
teachables:
  - move: Flamethrower
    kind: TM                 # TM | HM | tutor
    requires:                # omit any you don't use; omit requires entirely for none
      min_level: 30
      affinity: {role: Assault, min: 40}
      knows_any: [Ember, Flame Wheel, Fire Fang]   # holds one of these, or a later move on that move's branch
    new_branch:              # used when the move is not on the species' tree (rule 3)
      role: Assault
      grows:                 # later nodes on the added branch (may be empty): move, level, from
        - {move: Fire Blast, level: 45, from: Flamethrower}
        - {move: Overheat, level: 45, from: Flamethrower}   # same parent = a fork
    notes: one line, optional
teach_rules:
  - One line per rule for the edge cases above (grown past, other fork taken, requirements on tree moves, replace vs beside, HMs, egg moves, species overrides).
```

Then one fenced ```yaml block per line:

```yaml
line: Pikachu            # the line's name
rationale: >
  2–6 sentences on the thinking behind this line.
species:
  - species: Pichu       # exact species name as in the data
    inherits: null       # species whose branches it keeps (null for the first stage)
    branches:            # in slot order: inherited branches first, same order, then new ones
      - id: electric     # short stable id; reused unchanged by later stages and Megas
        name: Electric   # display name for the branch
        role: Assault    # Assault | Defense | Tactics
        nodes:           # each node: move, level, from (parent move on this branch, null = root), source
          - {move: Nuzzle, level: 1, from: null, source: levelup}
          - {move: Spark, level: 16, from: Nuzzle, source: levelup}
    teach_overrides:     # optional: species-specific changes to the catalogue
      - {move: Thunderbolt, requires: {min_level: 20}, new_branch: null}   # null = use the catalogue's
    abilities:
      - {ability: Lightning Rod, role: Defense, level: 25}
    free_places: 30      # 32 minus the number of branches in its own tree
  - species: Pikachu
    inherits: Pichu
    branches:
      - id: electric     # an inherited branch: repeat ALL its nodes, then add new ones
        name: Electric
        role: Assault
        nodes:
          - {move: Nuzzle, level: 1, from: null, source: levelup}
          - {move: Spark, level: 16, from: Nuzzle, source: levelup}
          - {move: Discharge, level: 32, from: Spark, source: levelup}
          - {move: Wild Charge, level: 36, from: Spark, source: tm}    # same parent as Discharge = a fork
questions:
  - Any open gameplay question for me.
```

Rules for the format:
- `source` is one of `levelup`, `tm`, `hm`, `tutor`, `egg`, `other` (`other` = a move this species can't learn in the data).
- A branch has exactly **one root** (`from: null`). Each `from` must name a move earlier in the same branch. Two or more nodes with the same `from` form a fork (at most 4 options).
- A move appears at most once in a species' whole tree.
- A child's level is ≥ its parent's level.
- An inherited branch keeps its id, role and all earlier nodes (you may add nodes, and lower levels for the evolved form if you want; never remove nodes).
- At most 32 branches per species; aim for about 16 at most in the species' own tree.

After everything, give a final section:

```yaml
rules:
  - One line per general rule you followed, written so a program could apply it to any Pokémon (e.g. "Status moves that set up the user's own stats coexist with damage-boosting moves: separate branches").
```

## The lines and their data

Notes on the data: "Current generated talent tree" is what the game has today (8 branches at most), for comparison only; don't feel bound by it. Base stats are HP/Atk/Def/SpA/SpD/Spe. Teachables on later stages list only what's added.


### Pikachu line, with Gorochu and the Raichu Megas

**Pichu** — Electric; base stats HP/Atk/Def/SpA/SpD/Spe 20/40/15/35/35/60; abilities: Static, Lightning Rod; evolves into Pikachu with high friendship
- Level-up moves (level 0 = learned on evolving; level 1 on an evolved form = move reminder only): 1 Tail Whip, 1 Thunder Shock, 4 Play Nice, 8 Sweet Kiss, 12 Nuzzle, 16 Nasty Plot, 20 Charm
- Teachable (TM, HM, tutor): Attract, Body Slam, Brick Break, Counter, Defense Curl, Dig, Double-Edge, Double Team, Endure, Facade, Flash, Frustration, Hidden Power, Iron Tail, Light Screen, Mega Kick, Mega Punch, Mimic, Mud-Slap, Protect, Rain Dance, Reflect, Rest, Return, Rollout, Secret Power, Seismic Toss, Shock Wave, Sleep Talk, Snore, Substitute, Surf, Swagger, Swift, Thunder, Thunderbolt, Thunder Punch, Thunder Wave, Toxic
- Egg moves: Reversal, Bide, Present, Encore, Double Slap, Wish, Charge, Fake Out, Thunder Punch, Tickle, Flail, Endure, Lucky Chant, Bestow, Disarming Voice, Electric Terrain
- Current generated talent tree:
  0. Electric Special [Assault]: Lv1 Thunder Shock
  1. Electric Physical [Assault]: Lv12 Nuzzle
  2. Normal Status [Tactics]: Lv1 Tail Whip / Play Nice
  3. Dark Status [Tactics]: Lv16 Nasty Plot
  4. Defense Path [Defense]: Lv12 Defense Curl → Lv17 Protect / Endure
  ability node: Lightning Rod at Defense affinity 40

**Pikachu** — Electric; base stats HP/Atk/Def/SpA/SpD/Spe 35/55/40/50/50/90; abilities: Static, Lightning Rod; evolves into Raichu with a Thunder Stone
- Level-up moves (level 0 = learned on evolving; level 1 on an evolved form = move reminder only): 1 Nuzzle, 1 Nasty Plot, 1 Charm, 1 Sweet Kiss, 1 Play Nice, 1 Quick Attack, 1 Tail Whip, 1 Thunder Shock, 1 Growl, 4 Thunder Wave, 8 Double Team, 12 Electro Ball, 16 Feint, 20 Spark, 24 Agility, 28 Iron Tail, 32 Discharge, 36 Thunderbolt, 40 Light Screen, 44 Thunder
- Teachable (TM, HM, tutor): everything the previous stage has, plus: Calm Mind, Dynamic Punch, Focus Punch, Rock Smash, Strength, Thief
- Current generated talent tree:
  0. Electric Special [Assault]: Lv1 Thunder Shock → Lv12 Electro Ball → Lv32 Discharge → Lv36 Thunderbolt → Lv44 Thunder
  1. Electric Physical [Assault]: Lv1 Nuzzle → Lv20 Spark
  2. Normal Status [Tactics]: Lv1 Tail Whip / Play Nice / Growl → Lv8 Double Team
  3. Dark Status [Tactics]: Lv1 Nasty Plot
  4. Defense Path [Defense]: Lv12 Defense Curl → Lv17 Protect / Endure
  5. Normal Physical [Assault]: Lv1 Quick Attack → Lv16 Feint
  6. Steel Physical [Defense]: Lv28 Iron Tail
  ability node: Lightning Rod at Defense affinity 40

**Raichu** — Electric; base stats HP/Atk/Def/SpA/SpD/Spe 60/90/55/90/80/110; abilities: Static, Lightning Rod; evolves into Gorochu with a Fire Stone (custom, permanent); Mega Evolves with Raichunite X or Y
- Level-up moves (level 0 = learned on evolving; level 1 on an evolved form = move reminder only): 0 Thunder Punch, 1 Electro Ball, 1 Discharge, 1 Nasty Plot, 1 Feint, 1 Iron Tail, 1 Spark, 1 Charm, 1 Sweet Kiss, 1 Play Nice, 1 Nuzzle, 1 Quick Attack, 1 Agility, 1 Thunder, 1 Thunder Wave, 1 Thunder Shock, 1 Growl, 1 Tail Whip, 1 Double Team, 1 Light Screen, 5 Thunderbolt
- Teachable (TM, HM, tutor): everything the previous stage has, plus: Hyper Beam, Safeguard
- Current generated talent tree:
  0. Electric Special [Assault]: Lv1 Electro Ball / Thunder Shock / Discharge / Thunder → Lv5 Thunderbolt
  1. Electric Physical [Assault]: Lv1 Nuzzle / Spark / Thunder Punch
  2. Normal Status [Tactics]: Lv1 Tail Whip / Play Nice / Growl / Double Team
  3. Dark Status [Tactics]: Lv1 Nasty Plot
  4. Defense Path [Defense]: Lv12 Defense Curl → Lv17 Protect / Endure
  5. Normal Physical [Assault]: Lv1 Feint / Quick Attack
  6. Steel Physical [Defense]: Lv1 Iron Tail
  ability node: Lightning Rod at Defense affinity 40

**Gorochu** — Fire / Electric; base stats HP/Atk/Def/SpA/SpD/Spe 75/130/80/90/75/90; abilities: Static, Flash Fire, Reckless; custom Fire/Electric evolution of Raichu (design D092, provisional)
- Level-up moves (level 0 = learned on evolving; level 1 on an evolved form = move reminder only): 0 Fire Punch, 1 Fire Punch, 1 Thunder Punch, 1 Thunder Wave, 1 Quick Attack, 1 Tail Whip, 12 Fire Fang, 16 Spark, 20 Bite, 24 Flame Charge, 28 Discharge, 32 Will-O-Wisp, 36 Crunch, 40 Wild Charge, 44 Flamethrower, 48 Flare Blitz, 54 Volt Tackle
- Teachable (TM, HM, tutor): everything the previous stage has, plus: Fire Blast, Fire Punch, Flamethrower, Overheat, Sunny Day
- Current generated talent tree:
  0. Special Path [Assault] (from "Electric Special"): Lv1 Electro Ball / Thunder Shock / Discharge / Thunder → Lv5 Thunderbolt → Lv44 Flamethrower
  1. Electric Physical [Assault]: Lv1 Thunder Punch
  2. Normal Status [Tactics]: Lv1 Tail Whip / Play Nice / Growl / Double Team
  3. Status Path [Tactics] (from "Dark Status"): Lv1 Thunder Wave → Lv32 Will-O-Wisp
  4. Defense Path [Defense]: Lv12 Defense Curl → Lv17 Protect / Endure
  5. Rush Path [Assault] (from "Normal Physical"): Lv1 Feint / Quick Attack → Lv16 Spark → Lv40 Wild Charge → Lv54 Volt Tackle
  6. Fire Physical [Assault] (from "Steel Physical"): Lv12 Fire Fang → Lv24 Flame Charge → Lv48 Flare Blitz
  7. Fire Punch [Assault]: Lv1 Fire Punch
  ability node: Flash Fire at Defense affinity 40
  ability node: Reckless at Assault affinity 45

**Raichu Mega X** — Electric; base stats HP/Atk/Def/SpA/SpD/Spe 60/135/95/90/95/110; abilities: Electric Surge; Mega form (Raichunite X)
- Same level-up and teachable moves as its base form (the game gives Megas no moves of their own).
- Current generated talent tree:
  0. Electric Special [Assault]: Lv1 Electro Ball / Thunder Shock / Discharge / Thunder → Lv5 Thunderbolt
  1. Steel Physical [Defense]: Lv1 Iron Tail
  2. Electric Physical [Assault]: Lv1 Nuzzle / Spark / Thunder Punch
  3. Normal Physical [Assault]: Lv1 Feint / Quick Attack
  4. Dark Status [Tactics]: Lv1 Nasty Plot
  5. Normal Status [Tactics]: Lv1 Play Nice / Growl / Tail Whip / Double Team

**Raichu Mega Y** — Electric; base stats HP/Atk/Def/SpA/SpD/Spe 60/100/55/160/80/130; abilities: No Guard; Mega form (Raichunite Y)
- Same level-up and teachable moves as its base form (the game gives Megas no moves of their own).
- Current generated talent tree:
  0. Electric Special [Assault]: Lv1 Electro Ball / Thunder Shock / Discharge / Thunder → Lv5 Thunderbolt
  1. Steel Physical [Defense]: Lv1 Iron Tail
  2. Electric Physical [Assault]: Lv1 Nuzzle / Spark / Thunder Punch
  3. Normal Physical [Assault]: Lv1 Feint / Quick Attack
  4. Dark Status [Tactics]: Lv1 Nasty Plot
  5. Normal Status [Tactics]: Lv1 Play Nice / Growl / Tail Whip / Double Team


### Charmander line, with the Charizard Megas

**Charmander** — Fire; base stats HP/Atk/Def/SpA/SpD/Spe 39/52/43/60/50/65; abilities: Blaze, Solar Power; evolves at Lv 16
- Level-up moves (level 0 = learned on evolving; level 1 on an evolved form = move reminder only): 1 Scratch, 1 Growl, 4 Ember, 8 Smokescreen, 12 Dragon Breath, 17 Fire Fang, 20 Slash, 24 Flamethrower, 28 Scary Face, 32 Fire Spin, 36 Inferno, 40 Flare Blitz
- Teachable (TM, HM, tutor): Aerial Ace, Attract, Body Slam, Brick Break, Counter, Cut, Defense Curl, Dig, Double-Edge, Double Team, Dragon Claw, Dynamic Punch, Endure, Facade, Fire Blast, Fire Punch, Flamethrower, Focus Punch, Frustration, Fury Cutter, Hidden Power, Iron Tail, Mega Kick, Mega Punch, Mimic, Mud-Slap, Overheat, Protect, Reflect, Rest, Return, Roar, Rock Slide, Rock Smash, Rock Tomb, Secret Power, Seismic Toss, Sleep Talk, Snore, Strength, Substitute, Sunny Day, Swagger, Swift, Swords Dance, Thunder Punch, Toxic
- Egg moves: Belly Drum, Ancient Power, Bite, Outrage, Beat Up, Dragon Dance, Crunch, Dragon Rush, Metal Claw, Flare Blitz, Counter, Dragon Pulse, Focus Punch, Air Cutter
- Current generated talent tree:
  0. Fire Special [Assault]: Lv4 Ember → Lv24 Flamethrower → Lv32 Fire Spin → Lv36 Inferno
  1. Fire Physical [Assault]: Lv17 Fire Fang → Lv40 Flare Blitz
  2. Normal Physical [Assault]: Lv1 Scratch → Lv20 Slash
  3. Dragon Special [Assault]: Lv12 Dragon Breath
  4. Normal Status [Tactics]: Lv1 Growl → Lv8 Smokescreen → Lv28 Scary Face
  5. Defense Path [Defense]: Lv12 Defense Curl → Lv17 Protect / Endure
  ability node: Solar Power at Assault affinity 40

**Charmeleon** — Fire; base stats HP/Atk/Def/SpA/SpD/Spe 58/64/58/80/65/80; abilities: Blaze, Solar Power; evolves at Lv 36
- Level-up moves (level 0 = learned on evolving; level 1 on an evolved form = move reminder only): 1 Scratch, 1 Growl, 1 Ember, 1 Smokescreen, 12 Dragon Breath, 19 Fire Fang, 24 Slash, 30 Flamethrower, 37 Scary Face, 48 Inferno, 54 Flare Blitz
- Teachable (TM, HM, tutor): everything the previous stage has, plus: nothing new
- Current generated talent tree:
  0. Fire Special [Assault]: Lv1 Ember → Lv24 Flamethrower → Lv32 Fire Spin → Lv36 Inferno
  1. Fire Physical [Assault]: Lv17 Fire Fang → Lv40 Flare Blitz
  2. Normal Physical [Assault]: Lv1 Scratch → Lv20 Slash
  3. Dragon Special [Assault]: Lv12 Dragon Breath
  4. Normal Status [Tactics]: Lv1 Growl / Smokescreen → Lv28 Scary Face
  5. Defense Path [Defense]: Lv12 Defense Curl → Lv17 Protect / Endure
  ability node: Solar Power at Assault affinity 40

**Charizard** — Fire / Flying; base stats HP/Atk/Def/SpA/SpD/Spe 78/84/78/109/85/100; abilities: Blaze, Solar Power; Mega Evolves with Charizardite X or Y
- Level-up moves (level 0 = learned on evolving; level 1 on an evolved form = move reminder only): 0 Air Slash, 1 Scratch, 1 Growl, 1 Ember, 1 Smokescreen, 1 Heat Wave, 1 Dragon Claw, 12 Dragon Breath, 19 Fire Fang, 24 Slash, 30 Flamethrower, 39 Scary Face, 46 Fire Spin, 54 Inferno, 62 Flare Blitz
- Teachable (TM, HM, tutor): everything the previous stage has, plus: Earthquake, Fly, Hyper Beam, Sandstorm, Solar Beam, Steel Wing
- Current generated talent tree:
  0. Fire Special [Assault]: Lv1 Ember → Lv24 Flamethrower → Lv32 Fire Spin → Lv36 Heat Wave / Inferno
  1. Fire Physical [Assault]: Lv17 Fire Fang → Lv40 Flare Blitz
  2. Normal Physical [Assault]: Lv1 Scratch → Lv20 Slash
  3. Dragon Special [Assault]: Lv12 Dragon Breath
  4. Normal Status [Tactics]: Lv1 Growl / Smokescreen → Lv28 Scary Face
  5. Defense Path [Defense]: Lv12 Defense Curl → Lv17 Protect / Endure
  6. Dragon Physical [Assault]: Lv36 Dragon Claw
  7. Flying Special [Assault]: Lv36 Air Slash
  ability node: Solar Power at Assault affinity 40

**Charizard Mega X** — Fire / Dragon; base stats HP/Atk/Def/SpA/SpD/Spe 78/130/111/130/85/100; abilities: Tough Claws; Mega form (Charizardite X)
- Same level-up and teachable moves as its base form (the game gives Megas no moves of their own).
- Current generated talent tree:
  0. Fire Special [Assault]: Lv1 Ember / Heat Wave → Lv30 Flamethrower → Lv46 Fire Spin → Lv54 Inferno
  1. Fire Physical [Assault]: Lv19 Fire Fang → Lv62 Flare Blitz
  2. Normal Physical [Assault]: Lv1 Scratch → Lv24 Slash
  3. Dragon Physical [Assault]: Lv1 Dragon Claw
  4. Flying Special [Assault]: Lv1 Air Slash
  5. Dragon Special [Assault]: Lv12 Dragon Breath
  6. Normal Status [Tactics]: Lv1 Growl / Smokescreen → Lv39 Scary Face
  7. Defense Path [Defense]: Lv12 Defense Curl → Lv17 Protect / Endure

**Charizard Mega Y** — Fire / Flying; base stats HP/Atk/Def/SpA/SpD/Spe 78/104/78/159/115/100; abilities: Drought; Mega form (Charizardite Y)
- Same level-up and teachable moves as its base form (the game gives Megas no moves of their own).
- Current generated talent tree:
  0. Fire Special [Assault]: Lv1 Ember / Heat Wave → Lv30 Flamethrower → Lv46 Fire Spin → Lv54 Inferno
  1. Fire Physical [Assault]: Lv19 Fire Fang → Lv62 Flare Blitz
  2. Normal Physical [Assault]: Lv1 Scratch → Lv24 Slash
  3. Dragon Physical [Assault]: Lv1 Dragon Claw
  4. Flying Special [Assault]: Lv1 Air Slash
  5. Dragon Special [Assault]: Lv12 Dragon Breath
  6. Normal Status [Tactics]: Lv1 Growl / Smokescreen → Lv39 Scary Face
  7. Defense Path [Defense]: Lv12 Defense Curl → Lv17 Protect / Endure


### Mewtwo and its Megas

**Mewtwo** — Psychic; base stats HP/Atk/Def/SpA/SpD/Spe 106/110/90/154/90/130; abilities: Pressure, Unnerve; Mega Evolves with Mewtwonite X or Y
- Level-up moves (level 0 = learned on evolving; level 1 on an evolved form = move reminder only): 1 Disable, 1 Confusion, 1 Swift, 1 Life Dew, 8 Ancient Power, 16 Psycho Cut, 24 Safeguard, 32 Amnesia, 40 Aura Sphere, 48 Psychic, 56 Power Swap, 56 Guard Swap, 64 Mist, 72 Psystrike, 80 Recover, 88 Future Sight
- Teachable (TM, HM, tutor): Aerial Ace, Blizzard, Body Slam, Brick Break, Bulk Up, Calm Mind, Counter, Dive, Double-Edge, Double Team, Dream Eater, Dynamic Punch, Earthquake, Endure, Facade, Fire Blast, Fire Punch, Flamethrower, Flash, Focus Punch, Frustration, Hail, Hidden Power, Hyper Beam, Ice Beam, Ice Punch, Icy Wind, Iron Tail, Light Screen, Mega Kick, Mega Punch, Metronome, Mimic, Mud-Slap, Protect, Psychic, Psych Up, Rain Dance, Reflect, Rest, Return, Rock Slide, Rock Smash, Rock Tomb, Safeguard, Sandstorm, Secret Power, Seismic Toss, Shadow Ball, Shock Wave, Skill Swap, Sleep Talk, Snatch, Snore, Solar Beam, Strength, Substitute, Sunny Day, Swagger, Swift, Taunt, Thunder, Thunderbolt, Thunder Punch, Thunder Wave, Torment, Toxic, Water Pulse
- Current generated talent tree:
  0. Psychic Special [Assault]: Lv1 Confusion → Lv48 Psychic → Lv72 Psystrike → Lv88 Future Sight
  1. Fighting Special [Assault]: Lv40 Aura Sphere
  2. Psychic Physical [Assault]: Lv16 Psycho Cut
  3. Normal Special [Assault]: Lv1 Swift
  4. Rock Special [Assault]: Lv8 Ancient Power
  5. Normal Status [Tactics]: Lv1 Disable → Lv24 Safeguard → Lv80 Recover
  6. Psychic Status [Tactics]: Lv32 Amnesia → Lv56 Power Swap / Guard Swap
  7. Defense Path [Defense]: Lv17 Protect / Endure / Reflect
  ability node: Unnerve at Assault affinity 40

**Mewtwo Mega X** — Psychic / Fighting; base stats HP/Atk/Def/SpA/SpD/Spe 106/190/100/154/100/130; abilities: Steadfast; Mega form (Mewtwonite X)
- Same level-up and teachable moves as its base form (the game gives Megas no moves of their own).
- Current generated talent tree:
  0. Psychic Special [Assault]: Lv1 Confusion → Lv48 Psychic → Lv72 Psystrike → Lv88 Future Sight
  1. Fighting Special [Assault]: Lv40 Aura Sphere
  2. Psychic Physical [Assault]: Lv16 Psycho Cut
  3. Normal Special [Assault]: Lv1 Swift
  4. Rock Special [Assault]: Lv8 Ancient Power
  5. Normal Status [Tactics]: Lv1 Disable → Lv24 Safeguard → Lv80 Recover
  6. Psychic Status [Tactics]: Lv32 Amnesia → Lv56 Power Swap / Guard Swap
  7. Defense Path [Defense]: Lv17 Protect / Endure / Reflect

**Mewtwo Mega Y** — Psychic; base stats HP/Atk/Def/SpA/SpD/Spe 106/150/70/194/120/140; abilities: Insomnia; Mega form (Mewtwonite Y)
- Same level-up and teachable moves as its base form (the game gives Megas no moves of their own).
- Current generated talent tree:
  0. Psychic Special [Assault]: Lv1 Confusion → Lv48 Psychic → Lv72 Psystrike → Lv88 Future Sight
  1. Fighting Special [Assault]: Lv40 Aura Sphere
  2. Psychic Physical [Assault]: Lv16 Psycho Cut
  3. Normal Special [Assault]: Lv1 Swift
  4. Rock Special [Assault]: Lv8 Ancient Power
  5. Normal Status [Tactics]: Lv1 Disable → Lv24 Safeguard → Lv80 Recover
  6. Psychic Status [Tactics]: Lv32 Amnesia → Lv56 Power Swap / Guard Swap
  7. Defense Path [Defense]: Lv17 Protect / Endure / Reflect


### Oddish line (branches into Vileplume or Bellossom)

**Oddish** — Grass / Poison; base stats HP/Atk/Def/SpA/SpD/Spe 45/50/55/75/65/30; abilities: Chlorophyll, Run Away; evolves at Lv 21
- Level-up moves (level 0 = learned on evolving; level 1 on an evolved form = move reminder only): 1 Absorb, 1 Growth, 4 Acid, 8 Sweet Scent, 12 Mega Drain, 14 Poison Powder, 16 Stun Spore, 18 Sleep Powder, 20 Giga Drain, 24 Toxic, 28 Moonblast, 32 Grassy Terrain, 36 Moonlight, 40 Petal Dance
- Teachable (TM, HM, tutor): Attract, Bullet Seed, Cut, Double-Edge, Double Team, Endure, Facade, Flash, Frustration, Giga Drain, Hidden Power, Mimic, Protect, Reflect, Rest, Return, Secret Power, Sleep Talk, Sludge Bomb, Snore, Solar Beam, Substitute, Sunny Day, Swagger, Swords Dance, Toxic
- Egg moves: Razor Leaf, Flail, Synthesis, Charm, Ingrain, Tickle, Teeter Dance, Secret Power, Nature Power, After You, Strength Sap
- Current generated talent tree:
  0. Grass Special [Assault]: Lv1 Absorb → Lv12 Mega Drain → Lv20 Giga Drain → Lv40 Petal Dance
  1. Fairy Special [Assault]: Lv28 Moonblast
  2. Poison Special [Assault]: Lv4 Acid
  3. Poison Status [Tactics]: Lv14 Poison Powder → Lv24 Toxic
  4. Grass Status [Tactics]: Lv16 Stun Spore / Sleep Powder → Lv32 Grassy Terrain
  5. Defense Path [Defense]: Lv17 Protect / Endure / Reflect
  ability node: Run Away at Tactics affinity 40

**Gloom** — Grass / Poison; base stats HP/Atk/Def/SpA/SpD/Spe 60/65/70/85/75/40; abilities: Chlorophyll, Stench; evolves into Vileplume (Leaf Stone) or Bellossom (Sun Stone)
- Level-up moves (level 0 = learned on evolving; level 1 on an evolved form = move reminder only): 1 Acid, 1 Absorb, 1 Growth, 1 Sweet Scent, 12 Mega Drain, 14 Poison Powder, 16 Stun Spore, 18 Sleep Powder, 20 Giga Drain, 26 Toxic, 32 Moonblast, 38 Grassy Terrain, 44 Moonlight, 50 Petal Dance
- Teachable (TM, HM, tutor): everything the previous stage has, plus: nothing new
- Current generated talent tree:
  0. Grass Special [Assault]: Lv1 Absorb → Lv12 Mega Drain → Lv20 Giga Drain → Lv40 Petal Dance
  1. Fairy Special [Assault]: Lv28 Moonblast
  2. Poison Special [Assault]: Lv1 Acid
  3. Poison Status [Tactics]: Lv14 Poison Powder → Lv24 Toxic
  4. Grass Status [Tactics]: Lv16 Stun Spore / Sleep Powder → Lv32 Grassy Terrain
  5. Defense Path [Defense]: Lv17 Protect / Endure / Reflect
  ability node: Stench at Tactics affinity 40

**Vileplume** — Grass / Poison; base stats HP/Atk/Def/SpA/SpD/Spe 75/80/85/110/90/50; abilities: Chlorophyll, Effect Spore
- Level-up moves (level 0 = learned on evolving; level 1 on an evolved form = move reminder only): 0 Petal Blizzard, 1 Acid, 1 Absorb, 1 Mega Drain, 1 Growth, 1 Poison Powder, 1 Stun Spore, 1 Sleep Powder, 1 Petal Dance, 1 Toxic, 1 Giga Drain, 1 Sweet Scent, 1 Moonlight, 1 Grassy Terrain, 1 Moonblast
- Teachable (TM, HM, tutor): everything the previous stage has, plus: Body Slam, Hyper Beam, Safeguard
- Current generated talent tree:
  0. Grass Special [Assault]: Lv1 Absorb / Mega Drain / Giga Drain / Petal Dance
  1. Fairy Special [Assault]: Lv1 Moonblast
  2. Poison Special [Assault]: Lv1 Acid
  3. Poison Status [Tactics]: Lv1 Poison Powder / Toxic
  4. Grass Status [Tactics]: Lv1 Stun Spore / Sleep Powder / Grassy Terrain
  5. Defense Path [Defense]: Lv17 Protect / Endure / Reflect
  6. Grass Physical [Assault]: Lv1 Petal Blizzard
  ability node: Effect Spore at Tactics affinity 40

**Bellossom** — Grass; base stats HP/Atk/Def/SpA/SpD/Spe 75/80/95/90/100/50; abilities: Chlorophyll, Healer
- Level-up moves (level 0 = learned on evolving; level 1 on an evolved form = move reminder only): 0 Petal Blizzard, 1 Acid, 1 Absorb, 1 Mega Drain, 1 Growth, 1 Poison Powder, 1 Stun Spore, 1 Sleep Powder, 1 Petal Dance, 1 Toxic, 1 Giga Drain, 1 Sweet Scent, 1 Moonlight, 1 Quiver Dance, 1 Grassy Terrain, 1 Moonblast
- Teachable (TM, HM, tutor): Attract, Bullet Seed, Cut, Double-Edge, Double Team, Endure, Facade, Flash, Frustration, Giga Drain, Hidden Power, Hyper Beam, Mimic, Protect, Rest, Return, Safeguard, Secret Power, Sleep Talk, Sludge Bomb, Snore, Solar Beam, Substitute, Sunny Day, Swagger, Swords Dance, Toxic
- Current generated talent tree:
  0. Grass Special [Assault]: Lv1 Absorb / Mega Drain / Giga Drain / Petal Dance
  1. Fairy Special [Assault]: Lv1 Moonblast
  2. Poison Special [Assault]: Lv1 Acid
  3. Poison Status [Tactics]: Lv1 Poison Powder / Toxic
  4. Grass Status [Tactics]: Lv1 Stun Spore / Sleep Powder / Grassy Terrain
  5. Defense Path [Defense]: Lv17 Protect / Endure / Reflect
  6. Grass Physical [Assault]: Lv1 Petal Blizzard
  ability node: Healer at Tactics affinity 40


### Ralts line (branches into Gardevoir or Gallade)

**Ralts** — Psychic / Fairy; base stats HP/Atk/Def/SpA/SpD/Spe 28/25/25/45/35/40; abilities: Synchronize, Trace, Telepathy; evolves at Lv 20
- Level-up moves (level 0 = learned on evolving; level 1 on an evolved form = move reminder only): 1 Growl, 1 Disarming Voice, 3 Double Team, 6 Confusion, 9 Hypnosis, 12 Draining Kiss, 15 Teleport, 18 Psybeam, 21 Life Dew, 24 Charm, 27 Calm Mind, 30 Psychic, 33 Heal Pulse, 36 Dream Eater, 39 Future Sight
- Teachable (TM, HM, tutor): Attract, Body Slam, Calm Mind, Defense Curl, Double-Edge, Double Team, Dream Eater, Endure, Facade, Fire Punch, Flash, Frustration, Hidden Power, Ice Beam, Ice Punch, Icy Wind, Light Screen, Mega Kick, Mega Punch, Metronome, Mimic, Mud-Slap, Protect, Psychic, Psych Up, Rain Dance, Reflect, Rest, Return, Safeguard, Secret Power, Shadow Ball, Shock Wave, Skill Swap, Sleep Talk, Snatch, Snore, Substitute, Sunny Day, Swagger, Swift, Taunt, Thief, Thunderbolt, Thunder Punch, Thunder Wave, Torment, Toxic
- Egg moves: Disable, Mean Look, Memento, Destiny Bond, Grudge, Shadow Sneak, Confuse Ray, Encore, Synchronoise, Skill Swap, Misty Terrain, Ally Switch
- Current generated talent tree:
  0. Psychic Special [Assault]: Lv6 Confusion → Lv18 Psybeam → Lv30 Psychic → Lv36 Dream Eater / Future Sight
  1. Fairy Special [Assault]: Lv1 Disarming Voice → Lv12 Draining Kiss
  2. Psychic Status [Tactics]: Lv9 Hypnosis → Lv15 Teleport → Lv27 Calm Mind → Lv33 Heal Pulse
  3. Normal Status [Tactics]: Lv1 Growl / Double Team
  4. Defense Path [Defense]: Lv12 Defense Curl → Lv17 Protect / Endure
  ability node: Trace at Tactics affinity 25
  ability node: Telepathy at Tactics affinity 40

**Kirlia** — Psychic / Fairy; base stats HP/Atk/Def/SpA/SpD/Spe 38/35/35/65/55/50; abilities: Synchronize, Trace, Telepathy; evolves into Gardevoir at Lv 30, or Gallade with a Dawn Stone (male only)
- Level-up moves (level 0 = learned on evolving; level 1 on an evolved form = move reminder only): 1 Growl, 1 Confusion, 1 Double Team, 1 Disarming Voice, 9 Hypnosis, 12 Draining Kiss, 15 Teleport, 18 Psybeam, 23 Life Dew, 28 Charm, 33 Calm Mind, 38 Psychic, 43 Heal Pulse, 48 Dream Eater, 53 Future Sight
- Teachable (TM, HM, tutor): everything the previous stage has, plus: Hyper Beam
- Current generated talent tree:
  0. Psychic Special [Assault]: Lv1 Confusion → Lv18 Psybeam → Lv30 Psychic → Lv36 Dream Eater / Future Sight
  1. Fairy Special [Assault]: Lv1 Disarming Voice → Lv12 Draining Kiss
  2. Psychic Status [Tactics]: Lv9 Hypnosis → Lv15 Teleport → Lv27 Calm Mind → Lv33 Heal Pulse
  3. Normal Status [Tactics]: Lv1 Growl / Double Team
  4. Defense Path [Defense]: Lv12 Defense Curl → Lv17 Protect / Endure
  ability node: Trace at Tactics affinity 25
  ability node: Telepathy at Tactics affinity 40

**Gardevoir** — Psychic / Fairy; base stats HP/Atk/Def/SpA/SpD/Spe 68/65/65/125/115/80; abilities: Synchronize, Trace, Telepathy
- Level-up moves (level 0 = learned on evolving; level 1 on an evolved form = move reminder only): 0 Dazzling Gleam, 1 Growl, 1 Confusion, 1 Mystical Fire, 1 Double Team, 1 Misty Terrain, 1 Charm, 1 Disarming Voice, 1 Healing Wish, 1 Heal Pulse, 9 Hypnosis, 12 Draining Kiss, 15 Teleport, 18 Psybeam, 23 Life Dew, 28 Wish, 35 Calm Mind, 42 Psychic, 49 Moonblast, 56 Dream Eater, 63 Future Sight
- Teachable (TM, HM, tutor): everything the previous stage has, plus: nothing new
- Current generated talent tree:
  0. Psychic Special [Assault]: Lv1 Confusion → Lv18 Psybeam → Lv30 Psychic → Lv36 Dream Eater / Future Sight
  1. Fairy Special [Assault]: Lv1 Disarming Voice → Lv12 Draining Kiss → Lv30 Dazzling Gleam → Lv49 Moonblast
  2. Psychic Status [Tactics]: Lv1 Heal Pulse → Lv9 Hypnosis → Lv15 Teleport → Lv27 Calm Mind / Healing Wish
  3. Normal Status [Tactics]: Lv1 Growl / Double Team → Lv28 Wish
  4. Defense Path [Defense]: Lv12 Defense Curl → Lv17 Protect / Endure
  5. Fire Special [Assault]: Lv30 Mystical Fire
  ability node: Trace at Tactics affinity 25
  ability node: Telepathy at Tactics affinity 40

**Gallade** — Psychic / Fighting; base stats HP/Atk/Def/SpA/SpD/Spe 68/125/65/65/115/80; abilities: Steadfast, Sharpness, Justified
- Level-up moves (level 0 = learned on evolving; level 1 on an evolved form = move reminder only): 0 Slash, 1 Night Slash, 1 Imprison, 1 Life Dew, 1 Future Sight, 1 Fury Cutter, 1 Sacred Sword, 1 Charm, 1 Disarming Voice, 1 Calm Mind, 1 Leaf Blade, 1 Double Team, 1 Draining Kiss, 1 Hypnosis, 1 Psychic, 1 Confusion, 1 Psybeam, 1 Growl, 1 Leer, 1 Dream Eater, 1 Aqua Cutter, 9 Helping Hand, 12 Feint, 15 Teleport, 18 Aerial Ace, 23 False Swipe, 28 Protect, 35 Swords Dance, 42 Psycho Cut, 49 Heal Pulse, 56 Wide Guard, 56 Quick Guard, 63 Close Combat
- Teachable (TM, HM, tutor): Aerial Ace, Attract, Body Slam, Brick Break, Bulk Up, Calm Mind, Cut, Double Team, Dream Eater, Earthquake, Endure, Facade, Fire Punch, Flash, Focus Punch, Frustration, Fury Cutter, Hidden Power, Hyper Beam, Ice Beam, Ice Punch, Icy Wind, Light Screen, Mega Kick, Mega Punch, Metronome, Mimic, Mud-Slap, Protect, Psychic, Psych Up, Rain Dance, Reflect, Rest, Return, Rock Slide, Rock Smash, Rock Tomb, Safeguard, Secret Power, Shadow Ball, Shock Wave, Skill Swap, Sleep Talk, Snatch, Snore, Strength, Substitute, Sunny Day, Swagger, Swift, Swords Dance, Taunt, Thief, Thunderbolt, Thunder Punch, Thunder Wave, Torment, Toxic
- Current generated talent tree:
  0. Psychic Special [Assault]: Lv1 Confusion / Psybeam / Psychic / Dream Eater → Lv1 Future Sight
  1. Fairy Special [Assault]: Lv1 Disarming Voice / Draining Kiss
  2. Psychic Status [Tactics]: Lv1 Hypnosis / Calm Mind / Imprison → Lv15 Teleport → Lv33 Heal Pulse
  3. Normal Status [Tactics]: Lv1 Growl / Double Team / Leer → Lv9 Helping Hand → Lv35 Swords Dance
  4. Defense Path [Defense]: Lv12 Defense Curl → Lv17 Protect / Endure
  5. Normal Physical [Assault]: Lv1 Slash → Lv12 Feint → Lv23 False Swipe
  6. Fighting Physical [Assault]: Lv1 Sacred Sword → Lv63 Close Combat
  7. Grass Physical [Assault]: Lv1 Leaf Blade
  ability node: Sharpness at Assault affinity 25
  ability node: Justified at Assault affinity 40


### Eevee and all eight evolutions

**Eevee** — Normal; base stats HP/Atk/Def/SpA/SpD/Spe 55/55/50/45/65/55; abilities: Run Away, Adaptability, Anticipation; evolves into Vaporeon (Water Stone), Jolteon (Thunder Stone), Flareon (Fire Stone), Leafeon (Leaf Stone or levelling in Petalburg Woods), Glaceon (Ice Stone or levelling in Shoal Cave's ice room), Espeon (high friendship, not at night), Umbreon (high friendship, at night), Sylveon (high friendship and knows a Fairy move)
- Level-up moves (level 0 = learned on evolving; level 1 on an evolved form = move reminder only): 1 Tackle, 1 Tail Whip, 1 Growl, 1 Helping Hand, 1 Covet, 5 Sand Attack, 10 Quick Attack, 15 Baby-Doll Eyes, 20 Swift, 25 Bite, 30 Copycat, 35 Baton Pass, 40 Take Down, 45 Charm, 50 Double-Edge, 55 Last Resort
- Teachable (TM, HM, tutor): Attract, Body Slam, Calm Mind, Dig, Double-Edge, Double Team, Endure, Facade, Frustration, Hidden Power, Iron Tail, Mimic, Mud-Slap, Protect, Rain Dance, Reflect, Rest, Return, Roar, Secret Power, Shadow Ball, Sleep Talk, Snore, Substitute, Sunny Day, Swagger, Swift, Toxic
- Egg moves: Charm, Flail, Endure, Curse, Tickle, Wish, Yawn, Fake Tears, Covet, Detect, Natural Gift, Stored Power, Synchronoise, Captivate
- Current generated talent tree:
  0. Normal Physical [Assault]: Lv1 Tackle / Covet → Lv10 Quick Attack → Lv40 Take Down → Lv50 Double-Edge → Lv55 Last Resort
  1. Normal Special [Assault]: Lv20 Swift
  2. Normal Status [Tactics]: Lv1 Tail Whip / Growl / Helping Hand → Lv30 Copycat → Lv35 Baton Pass
  3. Fairy Status [Tactics]: Lv15 Baby-Doll Eyes
  4. Defense Path [Defense]: Lv17 Detect / Protect / Endure

**Vaporeon** — Water; base stats HP/Atk/Def/SpA/SpD/Spe 130/65/60/110/95/65; abilities: Water Absorb, Hydration
- Level-up moves (level 0 = learned on evolving; level 1 on an evolved form = move reminder only): 0 Water Gun, 1 Tackle, 1 Take Down, 1 Double-Edge, 1 Tail Whip, 1 Bite, 1 Growl, 1 Copycat, 1 Covet, 1 Helping Hand, 1 Swift, 1 Baton Pass, 1 Charm, 5 Sand Attack, 10 Quick Attack, 15 Baby-Doll Eyes, 20 Haze, 25 Water Pulse, 30 Aurora Beam, 35 Aqua Ring, 40 Muddy Water, 45 Acid Armor, 50 Hydro Pump, 55 Last Resort
- Teachable (TM, HM, tutor): everything the previous stage has, plus: Blizzard, Dive, Hail, Hyper Beam, Ice Beam, Icy Wind, Rock Smash, Strength, Surf, Taunt, Waterfall, Water Pulse
- Current generated talent tree:
  0. Normal Physical [Assault]: Lv1 Tackle / Covet / Take Down / Double-Edge → Lv10 Quick Attack → Lv55 Last Resort
  1. Normal Special [Assault]: Lv1 Swift
  2. Normal Status [Tactics]: Lv1 Tail Whip / Growl / Helping Hand / Copycat → Lv1 Baton Pass
  3. Fairy Status [Tactics]: Lv15 Baby-Doll Eyes
  4. Defense Path [Defense]: Lv17 Detect / Protect / Endure
  5. Water Special [Assault]: Lv1 Water Gun → Lv25 Water Pulse → Lv40 Muddy Water → Lv50 Hydro Pump
  6. Ice Special [Assault]: Lv30 Aurora Beam
  ability node: Hydration at Defense affinity 40

**Jolteon** — Electric; base stats HP/Atk/Def/SpA/SpD/Spe 65/65/60/110/95/130; abilities: Volt Absorb, Quick Feet
- Level-up moves (level 0 = learned on evolving; level 1 on an evolved form = move reminder only): 0 Thunder Shock, 1 Baton Pass, 1 Swift, 1 Helping Hand, 1 Covet, 1 Charm, 1 Bite, 1 Growl, 1 Tail Whip, 1 Double-Edge, 1 Take Down, 1 Tackle, 1 Copycat, 5 Sand Attack, 10 Quick Attack, 15 Baby-Doll Eyes, 20 Thunder Wave, 25 Double Kick, 30 Thunder Fang, 35 Pin Missile, 40 Discharge, 45 Agility, 50 Thunder, 55 Last Resort
- Teachable (TM, HM, tutor): Attract, Body Slam, Calm Mind, Dig, Double-Edge, Double Team, Endure, Facade, Flash, Frustration, Hidden Power, Hyper Beam, Iron Tail, Light Screen, Mimic, Mud-Slap, Protect, Rain Dance, Reflect, Rest, Return, Roar, Rock Smash, Secret Power, Shadow Ball, Shock Wave, Sleep Talk, Snore, Strength, Substitute, Sunny Day, Swagger, Swift, Thunder, Thunderbolt, Thunder Wave, Toxic
- Current generated talent tree:
  0. Normal Physical [Assault]: Lv1 Tackle / Covet / Take Down / Double-Edge → Lv10 Quick Attack → Lv55 Last Resort
  1. Normal Special [Assault]: Lv1 Swift
  2. Normal Status [Tactics]: Lv1 Tail Whip / Growl / Helping Hand / Copycat → Lv1 Baton Pass
  3. Fairy Status [Tactics]: Lv15 Baby-Doll Eyes
  4. Defense Path [Defense]: Lv17 Detect / Protect / Endure
  5. Electric Special [Assault]: Lv1 Thunder Shock → Lv40 Discharge → Lv50 Thunder
  6. Electric Physical [Assault]: Lv30 Thunder Fang
  7. Fighting Physical [Assault]: Lv25 Double Kick
  ability node: Quick Feet at Tactics affinity 40

**Flareon** — Fire; base stats HP/Atk/Def/SpA/SpD/Spe 65/130/60/95/110/65; abilities: Flash Fire, Guts
- Level-up moves (level 0 = learned on evolving; level 1 on an evolved form = move reminder only): 0 Ember, 1 Swift, 1 Tackle, 1 Take Down, 1 Double-Edge, 1 Tail Whip, 1 Copycat, 1 Growl, 1 Covet, 1 Helping Hand, 1 Baton Pass, 1 Charm, 5 Sand Attack, 10 Quick Attack, 15 Baby-Doll Eyes, 20 Smog, 25 Bite, 30 Fire Fang, 35 Fire Spin, 40 Lava Plume, 45 Scary Face, 50 Flare Blitz, 55 Last Resort
- Teachable (TM, HM, tutor): Attract, Body Slam, Calm Mind, Dig, Double-Edge, Double Team, Endure, Facade, Fire Blast, Flamethrower, Frustration, Hidden Power, Hyper Beam, Iron Tail, Mimic, Mud-Slap, Overheat, Protect, Rain Dance, Reflect, Rest, Return, Roar, Rock Smash, Secret Power, Shadow Ball, Sleep Talk, Snore, Strength, Substitute, Sunny Day, Swagger, Swift, Swords Dance, Taunt, Toxic
- Current generated talent tree:
  0. Normal Physical [Assault]: Lv1 Tackle / Covet / Take Down / Double-Edge → Lv10 Quick Attack → Lv55 Last Resort
  1. Normal Special [Assault]: Lv1 Swift
  2. Normal Status [Tactics]: Lv1 Tail Whip / Growl / Helping Hand / Copycat → Lv1 Baton Pass → Lv45 Scary Face
  3. Fairy Status [Tactics]: Lv15 Baby-Doll Eyes
  4. Defense Path [Defense]: Lv17 Detect / Protect / Endure
  5. Fire Special [Assault]: Lv1 Ember → Lv35 Fire Spin → Lv40 Lava Plume
  6. Fire Physical [Assault]: Lv30 Fire Fang → Lv50 Flare Blitz
  7. Poison Special [Assault]: Lv20 Smog
  ability node: Guts at Assault affinity 40

**Espeon** — Psychic; base stats HP/Atk/Def/SpA/SpD/Spe 65/65/60/130/95/110; abilities: Synchronize, Magic Bounce
- Level-up moves (level 0 = learned on evolving; level 1 on an evolved form = move reminder only): 0 Confusion, 1 Tackle, 1 Take Down, 1 Double-Edge, 1 Tail Whip, 1 Bite, 1 Growl, 1 Copycat, 1 Covet, 1 Helping Hand, 1 Charm, 1 Baton Pass, 5 Sand Attack, 10 Quick Attack, 15 Baby-Doll Eyes, 20 Swift, 25 Psybeam, 30 Morning Sun, 35 Power Swap, 40 Psychic, 45 Psych Up, 50 Future Sight, 55 Last Resort
- Teachable (TM, HM, tutor): Attract, Body Slam, Calm Mind, Cut, Dig, Double-Edge, Double Team, Dream Eater, Endure, Facade, Flash, Frustration, Hidden Power, Hyper Beam, Iron Tail, Light Screen, Mimic, Mud-Slap, Protect, Psychic, Psych Up, Rain Dance, Reflect, Rest, Return, Roar, Rock Smash, Safeguard, Secret Power, Shadow Ball, Skill Swap, Sleep Talk, Snore, Substitute, Sunny Day, Swagger, Swift, Thunder Wave, Toxic
- Current generated talent tree:
  0. Normal Physical [Assault]: Lv1 Tackle / Covet / Take Down / Double-Edge → Lv10 Quick Attack → Lv55 Last Resort
  1. Normal Special [Assault]: Lv20 Swift
  2. Normal Status [Tactics]: Lv1 Tail Whip / Growl / Helping Hand / Copycat → Lv1 Baton Pass → Lv30 Morning Sun → Lv45 Psych Up
  3. Fairy Status [Tactics]: Lv15 Baby-Doll Eyes
  4. Defense Path [Defense]: Lv17 Detect / Protect / Endure
  5. Psychic Special [Assault]: Lv1 Confusion → Lv25 Psybeam → Lv40 Psychic → Lv50 Future Sight
  ability node: Magic Bounce at Tactics affinity 40

**Umbreon** — Dark; base stats HP/Atk/Def/SpA/SpD/Spe 95/65/110/60/130/65; abilities: Synchronize, Inner Focus
- Level-up moves (level 0 = learned on evolving; level 1 on an evolved form = move reminder only): 0 Snarl, 1 Charm, 1 Tackle, 1 Take Down, 1 Double-Edge, 1 Tail Whip, 1 Bite, 1 Growl, 1 Copycat, 1 Covet, 1 Helping Hand, 1 Swift, 1 Baton Pass, 5 Sand Attack, 10 Quick Attack, 15 Baby-Doll Eyes, 20 Confuse Ray, 25 Assurance, 30 Moonlight, 35 Guard Swap, 40 Dark Pulse, 45 Screech, 50 Mean Look, 55 Last Resort
- Teachable (TM, HM, tutor): Attract, Body Slam, Calm Mind, Cut, Dig, Double-Edge, Double Team, Dream Eater, Endure, Facade, Flash, Frustration, Hidden Power, Hyper Beam, Iron Tail, Light Screen, Mimic, Mud-Slap, Protect, Psychic, Psych Up, Rain Dance, Reflect, Rest, Return, Roar, Rock Smash, Secret Power, Shadow Ball, Skill Swap, Sleep Talk, Snatch, Snore, Substitute, Sunny Day, Swagger, Swift, Taunt, Thief, Thunder Wave, Torment, Toxic
- Current generated talent tree:
  0. Normal Physical [Assault]: Lv1 Tackle / Covet / Take Down / Double-Edge → Lv10 Quick Attack → Lv55 Last Resort
  1. Normal Special [Assault]: Lv1 Swift
  2. Normal Status [Tactics]: Lv1 Tail Whip / Growl / Helping Hand / Copycat → Lv1 Baton Pass → Lv45 Screech → Lv50 Mean Look
  3. Fairy Status [Tactics]: Lv15 Baby-Doll Eyes
  4. Defense Path [Defense]: Lv17 Detect / Protect / Endure
  5. Dark Special [Assault]: Lv1 Snarl → Lv40 Dark Pulse
  6. Dark Physical [Assault]: Lv25 Assurance
  ability node: Inner Focus at Assault affinity 40

**Leafeon** — Grass; base stats HP/Atk/Def/SpA/SpD/Spe 65/110/130/60/65/95; abilities: Leaf Guard, Chlorophyll
- Level-up moves (level 0 = learned on evolving; level 1 on an evolved form = move reminder only): 0 Razor Leaf, 1 Swift, 1 Tackle, 1 Take Down, 1 Double-Edge, 1 Tail Whip, 1 Bite, 1 Growl, 1 Copycat, 1 Covet, 1 Helping Hand, 1 Charm, 1 Baton Pass, 5 Sand Attack, 10 Quick Attack, 15 Baby-Doll Eyes, 20 Leech Seed, 25 Magical Leaf, 30 Synthesis, 35 Sunny Day, 40 Giga Drain, 45 Swords Dance, 50 Leaf Blade, 55 Last Resort
- Teachable (TM, HM, tutor): Aerial Ace, Attract, Body Slam, Bullet Seed, Calm Mind, Dig, Double-Edge, Double Team, Endure, Facade, Flash, Frustration, Fury Cutter, Giga Drain, Hidden Power, Hyper Beam, Iron Tail, Mimic, Mud-Slap, Protect, Rain Dance, Rest, Return, Roar, Rock Smash, Secret Power, Shadow Ball, Sleep Talk, Snore, Solar Beam, Strength, Substitute, Sunny Day, Swagger, Swift, Swords Dance, Taunt, Toxic
- Current generated talent tree:
  0. Normal Physical [Assault]: Lv1 Tackle / Covet / Take Down / Double-Edge → Lv10 Quick Attack → Lv55 Last Resort
  1. Normal Special [Assault]: Lv1 Swift
  2. Normal Status [Tactics]: Lv1 Tail Whip / Growl / Helping Hand / Copycat → Lv1 Baton Pass → Lv45 Swords Dance
  3. Fairy Status [Tactics]: Lv15 Baby-Doll Eyes
  4. Defense Path [Defense]: Lv17 Detect / Protect / Endure
  5. Grass Physical [Assault]: Lv1 Razor Leaf → Lv50 Leaf Blade
  6. Grass Special [Assault]: Lv25 Magical Leaf → Lv40 Giga Drain
  ability node: Chlorophyll at Tactics affinity 40

**Glaceon** — Ice; base stats HP/Atk/Def/SpA/SpD/Spe 65/60/110/130/95/65; abilities: Snow Cloak, Ice Body
- Level-up moves (level 0 = learned on evolving; level 1 on an evolved form = move reminder only): 0 Icy Wind, 1 Charm, 1 Tackle, 1 Take Down, 1 Double-Edge, 1 Tail Whip, 1 Copycat, 1 Growl, 1 Covet, 1 Helping Hand, 1 Swift, 1 Baton Pass, 5 Sand Attack, 10 Quick Attack, 15 Baby-Doll Eyes, 20 Ice Shard, 25 Bite, 30 Ice Fang, 35 Snowscape, 40 Freeze-Dry, 45 Mirror Coat, 50 Blizzard, 55 Last Resort
- Teachable (TM, HM, tutor): Attract, Blizzard, Body Slam, Calm Mind, Dig, Double-Edge, Double Team, Endure, Facade, Frustration, Hail, Hidden Power, Hyper Beam, Ice Beam, Icy Wind, Iron Tail, Mimic, Mud-Slap, Protect, Rain Dance, Rest, Return, Roar, Rock Smash, Secret Power, Shadow Ball, Sleep Talk, Snore, Strength, Substitute, Sunny Day, Swagger, Swift, Taunt, Toxic, Water Pulse
- Current generated talent tree:
  0. Normal Physical [Assault]: Lv1 Tackle / Covet / Take Down / Double-Edge → Lv10 Quick Attack → Lv55 Last Resort
  1. Normal Special [Assault]: Lv1 Swift
  2. Normal Status [Tactics]: Lv1 Tail Whip / Growl / Helping Hand / Copycat → Lv1 Baton Pass
  3. Fairy Status [Tactics]: Lv15 Baby-Doll Eyes
  4. Defense Path [Defense]: Lv17 Detect / Protect / Endure
  5. Ice Special [Assault]: Lv1 Icy Wind → Lv40 Freeze-Dry → Lv50 Blizzard
  6. Ice Physical [Assault]: Lv20 Ice Shard → Lv30 Ice Fang
  7. Psychic Special [Defense]: Lv45 Mirror Coat
  ability node: Ice Body at Defense affinity 40

**Sylveon** — Fairy; base stats HP/Atk/Def/SpA/SpD/Spe 95/65/65/110/130/60; abilities: Cute Charm, Pixilate
- Level-up moves (level 0 = learned on evolving; level 1 on an evolved form = move reminder only): 0 Disarming Voice, 1 Baton Pass, 1 Tackle, 1 Take Down, 1 Double-Edge, 1 Tail Whip, 1 Bite, 1 Growl, 1 Copycat, 1 Covet, 1 Charm, 1 Helping Hand, 5 Sand Attack, 10 Quick Attack, 15 Baby-Doll Eyes, 20 Swift, 25 Light Screen, 30 Draining Kiss, 35 Misty Terrain, 40 Skill Swap, 45 Psych Up, 50 Moonblast, 55 Last Resort
- Teachable (TM, HM, tutor): Attract, Body Slam, Calm Mind, Cut, Dig, Double-Edge, Double Team, Endure, Facade, Flash, Frustration, Hidden Power, Hyper Beam, Iron Tail, Light Screen, Mimic, Mud-Slap, Protect, Psychic, Psych Up, Rain Dance, Reflect, Rest, Return, Roar, Rock Smash, Safeguard, Secret Power, Shadow Ball, Skill Swap, Sleep Talk, Snore, Substitute, Sunny Day, Swagger, Swift, Taunt, Toxic
- Current generated talent tree:
  0. Normal Physical [Assault]: Lv1 Tackle / Covet / Take Down / Double-Edge → Lv10 Quick Attack → Lv55 Last Resort
  1. Normal Special [Assault]: Lv20 Swift
  2. Normal Status [Tactics]: Lv1 Tail Whip / Growl / Helping Hand / Copycat → Lv1 Baton Pass → Lv45 Psych Up
  3. Fairy Status [Tactics]: Lv15 Baby-Doll Eyes → Lv35 Misty Terrain
  4. Defense Path [Defense]: Lv17 Detect / Protect / Endure
  5. Fairy Special [Assault]: Lv1 Disarming Voice → Lv30 Draining Kiss → Lv50 Moonblast
  ability node: Pixilate at Assault affinity 40
