# F038 — A gripping opening
Status: ACTIVE (D054 answered: a for all; D057 replaces the prologue with a montage and brings back the truck). F038a (#61), F038b (#62) and F038c (#64) merged; F038d (montage and truck, the opening v1, D060) then F038c-2 remain.
Dependencies: F034 (0.8.0)
Owner decision IDs: D053 (order: after 0.8.0, before F035), D054 (questions below), D055 (starter questions), D057 (montage and truck), D060 (v1 scope)
Branch / commit: `feature/F038-opening` (from `main` after 0.8.0 prep)

## Objective and scope
The owner wants the start of the game to grip sooner (D053). Today Ascension keeps Emerald's opening almost unchanged. In order:
1. Truck ride, then Mom and the house. Setting the wall clock is required.
2. A visit next door to the rival's house.
3. Route 101: Birch is chased by a Zigzagoon, you pick a starter from his bag, and the first battle starts. The energy tip appears here (F033a).
4. Back to the lab, then the rival battle on Route 103.
5. Oldale, Petalburg (Dad, and catching a Pokémon with Wally), then Route 104 and Petalburg Woods to Rustboro. Roxanne is the first gym.

Before the first battle the player sits through several minutes of walking and talking. Nothing in that stretch shows what makes Ascension different: the energy timeline, roles, talent growth, Megas. And the first gym is a long way off.

The aim is for the player to feel Ascension's identity within the first few minutes, with a reason to keep going. This feature only changes the opening stretch (New Game → Rustboro). Deep lore and the wider world are F035. The opening can plant a hook that F035 pays off later.

## Owner questions (D054)
Each has a recommendation; answer with letters, e.g. "1a 2b 3a 4a".

1. **The first minute:**
   - (a) A short prologue before the truck (recommended): a 1–2 minute playable moment, such as a mysterious battle or event. It shows the energy timeline at full power with a strong borrowed Pokémon, ends on a hook, and is never explained. F035 later reveals what it was.
   - (b) No prologue. Start in the truck as now, but trim it hard (see 2).
   - (c) Start straight on Route 101 at the Birch rescue. The truck, house and rival intro become a short text or slideshow.
2. **Trim the vanilla opening:**
   - (a) Recommended: skip the clock setting (set it automatically) and the upstairs trip. Mom gives one line, the rival visit becomes optional, and you reach Birch in under a minute of walking.
   - (b) Keep it as it is.
3. **Starter choice:**
   - (a) Recommended: keep Birch's bag (Treecko, Torchic, Mudkip). Each ball says what kind of fighter it is (its leading role), so the choice previews the role system.
   - (b) A short scene where how you answer Birch picks the starter's role leaning (Assault, Defense or Tactics), and you still choose the species.
   - (c) Keep it as now.
4. **The road to the first gym:**
   - (a) Recommended: cut backtracking. You meet Dad at Petalburg on the way through, Wally's catching tutorial is shortened, and the rival battle moves onto the road ahead instead of back on Route 103. Also add one early "Ascension moment": a scripted trainer who uses GUARD, COUNTER or a TRAP so the new tactics click.
   - (b) Keep the route and only add the Ascension moment.
   - (c) Keep it as now.
5. **Prologue content** (only if 1a): it should tie into the lore you're developing for F035. Options:
   - (a) I write a placeholder prologue now, with neutral wording and an unnamed legendary silhouette. You rewrite or replace it when the lore is ready.
   - (b) Wait for your lore notes before writing any prologue text. The mechanics and trims (2–4) are built first.

## Decisions (D054, owner: "a for all")
1a prologue, 2a trims, 3a role hints on the starter balls, 4a less backtracking plus an early tactics trainer, 5a neutral placeholder prologue text. Lore (owner): discoverable from the start and throughout the journey, not all post-game.

Build order (each a small PR; each keeps NEW GAME → Rustboro playable):
- **F038a** opening trims (2a)
- **F038b** starter questions (owner correction to 3a; proposal D055 below)
- **F038c** road to Roxanne (4a)
- **F038d** ~~prologue (1a, 5a)~~ montage and brief truck ride (D057, which replaces 1a and 5a)

## Explicit exclusions
- New maps beyond small edits to existing opening maps. The prologue reuses an existing map or the Battle Lab arena.
- The lore itself, legendaries' story and quests (F035).
- Changes to gyms, the League, or balance after Rustboro.

## Acceptance criteria (to finalise after D054)
- [ ] From NEW GAME, the player is in a battle that shows energy, the timeline and the FIGHT categories within a target time (proposed: 2 minutes of normal play).
- [ ] No softlock or skipped story flag: every later script that checks an opening flag still works (Birch, Mom, the rival, Dad, Wally, the Pokédex, the running shoes).
- [ ] The existing checkpoints (R+START → Checkpoints) still produce the same states.
- [ ] Tips still appear once each, at their new points.
- [ ] The owner plays NEW GAME → Rustboro and finds it gripping (owner acceptance).

## Technical approach and risks
- **Scripts:** the opening lives in event scripts under `data/maps/{InsideOfTruck,LittlerootTown*,Route101,Route103,OldaleTown*,PetalburgCity*}` and `data/scripts/`.
  - Trims set the same flags and vars that the skipped scenes would have set, so later scripts don't notice. The existing story-step scripts (`Ascension_Story_*` in `data/scripts/ascension_checkpoints.inc`) already list which flags each step sets, and are reused.
- **Clock:** the RTC setup is skipped by setting a default time. Berry growth and time-based events keep working.
- **Prologue (if 1a):** a scripted battle with a fixed party, using the same campaign energy rules. It runs from the existing intro hook before the truck, and is skipped on Continue.
- **Risks:**
  - Missed flags causing softlocks later. Mitigation: the headless flow test plays NEW GAME → Rustboro, and the checkpoint tests compare flags.
  - Text space and pacing are subjective. Mitigation: an owner playtest before merge.

## Automated tests and regression
- **Flag-parity test:** after the new opening, the set of story flags at Rustboro arrival matches the Gym 1 checkpoint's expected set.
- **Headless gbashot script** (`tools/ascension/shots/opening.shots`): NEW GAME to the first battle, with frame counts recorded as evidence of the time to first battle.
- **The full suite** and the gym regression for Gym 1.

## Manual playtest
After build: `./scripts/play.sh`, then NEW GAME. Play to Rustboro. Note when you're first in a battle and whether you'd keep going. Feedback: what dragged, and what hooked you.

## Resource budgets and save compatibility
- New flags come from the spare Ascension flag range. No save layout change.
- Existing saves past the opening are unaffected. The opening only runs on NEW GAME.

## Rollback
The opening changes sit behind `ASCENSION_FAST_OPENING` (config, on by default once accepted). Turning it off restores the vanilla opening. Revert the PR to remove it.

## Evidence and acceptance
Pending D054.

## F038b proposal: starter questions (D055, owner correction to 3a)
The owner wants a few questions in the intro that quietly decide which starters Birch's bag holds. It can be one generation's trio or a mix. The questions must not ask outright what the player wants.

**Where:** Birch's intro, after the player's name and before "Your very own adventure…".

**Dialogue (draft):**
- **BIRCH:** "Before you go, humour an old researcher. I ask everyone the same three things."
- **Q1:** "A storm rolls in over the hills. Where are you?"
  - "Up on the ridge, watching it." → **Assault**
  - "Making sure everyone's inside." → **Defense**
  - "Counting the seconds after each flash." → **Tactics**
- **Q2:** "Someone hands you a map with one spot circled, and no explanation. You…"
  - "Go. Right now." → fast (Speed)
  - "Find out who drew it." → clever (Sp. Atk)
  - "Keep it safe until you're ready." → sturdy (HP and defenses)
- **Q3:** "What would you most like to fall asleep to?"
  - "Waves on the shore." → Kanto, Hoenn, Alola
  - "Wind through the trees." → Johto, Kalos
  - "Rain on a city roof." → Unova, Galar
  - "A campfire, far from anywhere." → Sinnoh, Paldea
- **BIRCH:** "Hm! Interesting. Very interesting." (He says no more.)

**How the trio is chosen:**
1. For each of Grass, Fire and Water, every first-stage starter from Gens 1–9 is scored:
   - **+3** if its home region matches Q3;
   - **+2** if its final form's leading role (from base stats, as for opponents) matches Q1;
   - **+1** if its final form's best stat matches Q2.
2. The best of each type goes in the bag, with ties broken by the earliest generation.
3. A matching set of answers gives one generation's trio; mixed answers give a mix.

**Option:** the chosen starter also begins leaning towards the Q1 role, for example a few points of role affinity.

The answers are stored in one spare var, and the trio is recomputed from it, so the save layout doesn't change.

### D055 (owner, 2026-12-01): accepted with these rules
- Birch always offers one Grass, one Fire and one Water starter.
- The chosen starter leans only slightly to the storm answer's role: +10 role affinity. Because talent forks follow the leading role, this also gives slight move variation.
- Normal play reshapes it, as for any Pokémon.

**Trios the answers give**, as computed by `Ascension_StarterForSlot` and checked in `test/ascension/starters.c`:

| Sound | Storm (role) | Map: go now (Speed) | Map: who drew it (Sp. Atk) | Map: keep it safe (bulk) |
|---|---|---|---|---|
| Waves | Assault | Treecko, Torchic, Mudkip | Rowlet, Torchic, Popplio | Treecko, Litten, Mudkip |
| Waves | Defense | Treecko, Torchic, Squirtle | Rowlet, Torchic, Squirtle | Treecko, Litten, Squirtle |
| Waves | Tactics | Treecko, Torchic, Mudkip | Rowlet, Torchic, Popplio | Treecko, Litten, Mudkip |
| Trees | any | Chikorita, Cyndaquil, Froakie | Chikorita, Cyndaquil, Totodile | Chikorita, Cyndaquil, Totodile |
| City rain | Assault | Grookey, Scorbunny, Oshawott | Grookey, Tepig, Oshawott | Grookey, Tepig, Oshawott |
| City rain | Defense | Snivy, Scorbunny, Oshawott | Snivy, Tepig, Oshawott | Snivy, Tepig, Oshawott |
| City rain | Tactics | Snivy, Scorbunny, Oshawott | Snivy, Tepig, Oshawott | Grookey, Tepig, Oshawott |
| Campfire | Assault | Sprigatito, Chimchar, Quaxly | Sprigatito, Fuecoco, Piplup | Sprigatito, Chimchar, Piplup |
| Campfire | Defense | Turtwig, Chimchar, Quaxly | Turtwig, Fuecoco, Piplup | Turtwig, Chimchar, Piplup |
| Campfire | Tactics | Sprigatito, Chimchar, Quaxly | Turtwig, Fuecoco, Piplup | Turtwig, Chimchar, Piplup |

**Notes:**
- Within a region set, the home region wins ties. As a result, Kanto, Kalos's Chespin and Fennekin, and Galar's Sobble never come up today. The weights are easy to retune.
- **Follow-up (F038c):** the rival's own starter is still the Hoenn one (a fixed trainer party). It will follow the offered trio when the rival battles are moved onto the road ahead.

## F038c: the road to Roxanne (built)
- **Rival trio:** a Rival-class trainer's Hoenn starter, at any stage, becomes the matching element's starter from the trio you were offered, at the same stage and with its own moves (`Ascension_RivalStarterSpecies`). Saves that were never asked keep the listed party.
- **No backtracking after the rescue:**
  - Birch hands over the Pokédex, five Poké Balls and the Running Shoes (from Mom) in the lab, then sends you after the rival (`Ascension_Opening_LabSendOff`).
  - The Route 103 rival, the second lab visit and Mom's doorstep scene are skipped; their vars and flags are set.
- **The first rival battle** is the rival's existing Oldale meeting, on the way north from Route 101. It uses the Route 103 trainers, then the usual exit (`Ascension_Opening_OldaleRivalBattle`).
- **Wally's tutorial is shorter:** Dad lends Wally a Zigzagoon and a Poké Ball, Wally sets off alone, and Dad sends you on to Rustboro (`Ascension_Opening_ShortWally`).
- **Dad:** you still meet him in Petalburg Gym, which is on the way (the west road stays blocked until then), so there's no backtracking.
- **Follow-up (F038c-2):** an early trainer who uses GUARD, COUNTER or TRAP. At Lv 4–5, opponents' talent-tree moves rarely include those roles, so this needs a species and level chosen with care.
- **Open question (dashboard a036):** the first battles are slow at 25% damage. The rescue battle took 23 actions.
