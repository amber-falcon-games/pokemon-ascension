# F040 — Battle length tiers
Status: ACTIVE (D063, then D068 and D072: levels and HP layers replace the HP multipliers)
Dependencies: F026 (pacing dial), F032 (campaign AI, difficulty), F033 (boss tactics, ace comeback)
Owner decision IDs: D061 (direction), D063 (answers to Q1–Q4), D068 (levels and boss HP layers), D072 (the numbers)
Branch / commit: `feature/F040-battle-length`

## Objective and scope
D061: "battles at the start of the game should be max about 4–5 moves per side to conclude (that's assuming just slogging away with a move like tackle). Trainers should be harder, able to take more damage, gyms even more, and boss battles much stronger AI and HP levels that battles take real skill and perseverance." No damage modifiers except one setting for the whole game.

Today every campaign battle uses one damage dial at **25%** (D034, D036-4), with a 1-damage minimum. At low levels nearly every early hit rounds down to 1, so the Route 101 rescue took 14 Tackles (23 actions in all).

## Measurements (estimates)
Hits to knock out, from the damage formula with each species' base stats: IV 15, average roll, STAB and type effectiveness included, without role tilt or Boost. The 25% column matches the measured rescue fight (13 estimated against 14 measured).

| Matchup | 25% | 33% | 50% | 67% | 75% | 100% |
|---|---|---|---|---|---|---|
| Early wild: Lv5 Treecko Pound vs Lv2 Zigzagoon | 13 | 7 | 5 | 4 | 4 | 3 |
| Early wild: Lv5 Torchic Scratch vs Lv3 Poochyena | 15 | 8 | 5 | 4 | 4 | 3 |
| Early wild: Lv6 Mudkip Tackle vs Lv4 Zigzagoon | 9 | 6 | 5 | 3 | 3 | 2 |
| Early wild (enemy): Lv3 Zigzagoon Tackle vs Lv5 Treecko | 19 | 19 | 10 | 10 | 7 | 5 |
| Route trainer: Lv8 Torchic Ember vs Lv7 Zigzagoon | 12 | 8 | 5 | 4 | 3 | 3 |
| Gym 1: Lv14 Treecko Absorb vs Lv15 Nosepass (×2) | 9 | 8 | 5 | 4 | 3 | 3 |
| Gym 1: Lv14 Mudkip Water Gun vs Lv14 Geodude (×4) | 4 | 3 | 2 | 2 | 1 | 1 |
| Mid trainer: Lv30 Combusken Double Kick vs Lv29 Linoone (×2) | 6 | 5 | 3 | 2 | 2 | 2 |
| Late: Lv50 Sceptile Leaf Blade vs Lv48 Walrein (neutral) | 13 | 10 | 7 | 5 | 5 | 4 |
| Late: Lv50 Swampert Surf vs Lv48 Camerupt (×4) | 3 | 2 | 2 | 1 | 1 | 1 |

## Proposal
1. **The one damage setting for the whole game: 25% → 67%** (Q1). Early wild battles end in about 4 hits each way at most. The dial becomes a percentage rather than an index into 100/50/33/25.
2. **HP tiers for opponents' Pokémon** (Q2, Q3). Max HP and current HP are multiplied at the start of battle; the HP bar shows the multiplied total. Wild Pokémon stay ×1, so they keep the 4–5 hit target.

   | Tier | Who | HP | Example at 67% (Leaf Blade vs Walrein, neutral) |
   |---|---|---|---|
   | Wild | wild Pokémon | ×1 | 5 hits |
   | Trainer | every other trainer | ×1.5 | 8 hits |
   | Gym | gym leaders, Team admins, rival battles | ×2.5 | 13 hits |
   | Boss | Maxie, Archie, the Elite Four, the Champion | ×3.5 | 18 hits |

   A ×4 super-effective hit then needs about 2 hits on a trainer and 3–4 on a gym leader, instead of 1.
3. **Boss AI** (Q4):
   - Bosses get the strongest campaign AI: smart switching, setup and status play, and predicting the player's guard and counter.
   - They keep F033's signature tactic and ace comeback.
   - Gym leaders keep today's AI plus F033.
4. **Difficulty** (D046) scales the tiers:
   - Easy: trainer ×1.25, gym ×2, boss ×2.5.
   - Normal: as above.
   - Hard: trainer ×1.75, gym ×3, boss ×4.5.
5. Experience, money and catching are unchanged (HP tiers only apply to trainers' Pokémon).

## Owner questions
- **Q1 Damage setting:** (a) 67% (recommended: 4 hits early); (b) 60%; (c) 50% (5 hits early, the top of your range).
- **Q2 HP tiers:** (a) ×1.5 trainer / ×2.5 gym / ×3.5 boss (recommended); (b) give me other numbers.
- **Q3 Who is a boss:** (a) Maxie, Archie, Elite Four, Champion; Team admins and rival battles in the gym tier (recommended); (b) rival battles count as bosses too; (c) another list.
- **Q4 Boss AI:** (a) the strongest campaign AI for bosses only (recommended); (b) for gym leaders too.

## Explicit exclusions
- Per-level or per-stage damage changes (D061).
- Changes to the player's Pokémon's HP.

## Acceptance criteria
- [ ] Headless: the Route 101 rescue ends in at most 5 player actions with Tackle/Pound/Scratch.
- [ ] Gym 1–8 and League regression on Easy, Normal and Hard: every fight runs to a result; turns per fight recorded per tier and compared with today's.
- [ ] No ordinary trainer's Pokémon is routinely knocked out by one neutral hit at matching level (regression log).
- [ ] Owner playtest: early battles quick; trainers, gyms and bosses longer in that order; bosses need skill.

## Technical approach and risks
- `ASCENSION_DAMAGE_SCALE` becomes a percent, applied in `BattleLab_ScaleDamage`. The Battle Lab's own Damage rule keeps its 100/50/33/25 choices.
- HP tiers: on campaign battle start (where `BattleLab_ScaleStartingEnergy` runs), multiply the opponent's battlers' `maxHP` and `hp`, and the party copies sent in later. The tier comes from the trainer's class and the boss list. Values stay well under 65,535.
- Risks: HP-percentage effects (Super Fang, Pain Split, Endeavor, recoil), F033's ace comeback threshold, AI HP checks, and the battle-tests' expectations at 25%. Each is covered by tests in the implementation.

## Automated tests and regression
- New tests: each tier's multiplier, wild ×1, the dial percent, and percentage moves.
- The full suite, `gym_regression.py` on all three difficulties, and `opening.shots` with the rescue's action count.

## Manual playtest
After build: NEW GAME → Rustboro (early wild battles and route trainers), then the Gym 4 and Elite Four checkpoints.

## Resource budgets and save compatibility
No save change: the tiers are computed at battle start.

## Rollback
Restore `ASCENSION_DAMAGE_SCALE` and set all tiers to ×1 (config), or revert the PR.

## Decisions (D063)
- **Q1 (a):** damage 67% for the whole game.
- **Q2 (a):** HP ×1.5 trainer, ×2.5 gym tier, ×3.5 boss.
- **Q3 (a) and (b):**
  - Gym tier: gym leaders and Team admins.
  - Boss: Maxie, Archie, the Elite Four, the Champion and every rival battle.
  - Optional super bosses (legendaries included) are a later tier.
- **Q4 (a), scaled through the game "like Final Fantasy":**
  - The AI steps up with each tier: trainer, then gym, then boss.
  - The Elite Four get strong AI and strong teams.
  - Super bosses will be the strongest.
  - Experience (D081): a layered Pokémon gives its layer count times the trainer experience; super bosses must give the most of any battle.

**Build order:**
- **F040a:** the damage dial as a percent, at 67%.
- **F040b:** HP tiers.
- **F040c:** AI tiers.
- **F040d:** Elite Four team review (proposal for owner approval).
- Then the full regression on Easy, Normal and Hard.

## F040d: Elite Four and Champion teams (D064, answered by D111)
**Built** on `claude/f040d-elite-four-teams` (owner: "fully evolve them all (i.e. Mightyena -> Omniyena), and give them some Mega forms"; "Happy to go with the proposed approach"). Base levels stay in the original range; the difficulty setting raises them (Normal +10%, D072-1), and boss AI and HP layers apply as for every boss (D068, D072). The proposal's "×3.5 HP" came from D063 and was replaced by HP layers (D068); it does not apply.
| Trainer | Team (base level, item); the ace Mega Evolves |
|---|---|
| Sidney (Dark) | Omniyena 46 Black Glasses, Shiftry 47 Life Orb, Cacturne 46 Leftovers, Crawdaunt 48 Life Orb, Kingambit 48 Leftovers, **Absol 49 Absolite** |
| Phoebe (Ghost) | Sableye 48 Leftovers, Mismagius 49 Spell Tag, Chandelure 49 Life Orb, Gengar 50 Life Orb, Dusknoir 50 Leftovers, **Banette 51 Banettite** |
| Glacia (Ice) | Froslass 50 Never-Melt Ice, Weavile 51 Life Orb, Mamoswine 52 Life Orb, Abomasnow 52 Leftovers, Walrein 53 Leftovers, **Glalie 53 Glalitite** |
| Drake (Dragon) | Altaria 52 Leftovers, Kingdra 53 Mystic Water, Flygon 53 Life Orb, Haxorus 54 Dragon Fang, Garchomp 54 Life Orb, **Salamence 55 Salamencite** |
| Wallace (Champion) | Wailord 56 Leftovers, Tentacruel 55 Black Sludge, Ludicolo 56 Life Orb, Whiscash 56 Leftovers, Milotic 57 Mystic Water, **Gyarados 58 Gyaradosite** |
- One Mega per trainer per battle (the game's rule), so the Mega Stone is on the ace only. Moves come from each Pokémon's talent tree (opponents are seasoned by level), so the party file lists none.
- Opponents' items sit in basic one-slot gear (D101 G5). Two-slot boss gear and all-Mega late teams are noted to revisit (D111-3, D111-4).
- Tests: `test/ascension/test_elite_four_teams.py` (6 each, fully evolved, an item each, the Mega Stone only on the ace, Omniyena leads Sidney's team).
- Headless (2026-12-16): `gym_regression.py --gyms 9` on the F040d ROM: Sidney's battle runs to a result (the scripted team lost, 72 turns) and the game log shows "LAB mega: Absol Mega Evolves" (the AI Mega Evolves its ace in a campaign battle). The scripted AI team did not get past Sidney in the longer run, so Phoebe to Wallace were checked by data (test above), not played.
- Manual playtest: debug menu (R+START) → Checkpoints → League; walk into the Elite Four, or use Gym leader (auto) to watch AI against AI (one League battle per use). Expected: each ace Mega Evolves when it comes in; every Pokémon is fully evolved and holds an item.

## Evidence and acceptance
**F040a–c built** on `feature/F040-battle-length`:
- Tests: `test/ascension/battle_tiers.c` 4/4.
- Route 101 rescue (headless): Cyndaquil's Tackle knocks out the Zigzagoon in **4 hits** (14 before).

**Regression** (`gym_regression.py`, the headless team presses A every turn). W/L and turns per fight, before (main at b98bfe38) and with F040:

| Battle | Before, Easy | F040, Easy | Before, Normal | F040, Normal |
|---|---|---|---|---|
| Gym 1 | W 46 | L 25 | L 37 | L 19 |
| Gym 2 | W 50 | W 25 | W 48 | L 23 |
| Gym 3 | L 107 | W 43 | W 98 | L 69 |
| Gym 4 | W 67 | W 42 | W 69 | L 39 |
| Gym 5 | W 91 | L 82 | W 142 | L 144 |
| Gym 6 | W 116 | L 71 | L 182 | L 85 |
| Gym 7 | W 74 | L 64 | W 91 | L 33 |
| Gym 8 | W 198 | W 97 | W 152 | L 112 |
| League 1 | W 131 | W 46 | W 64 | L 81 |
| League 2 | W 255 | W 58 | W 84 | – |
| League 3 | W 111 | L 76 | W 153 | – |
| League 4 | W 100 | – | W 85 | – |
| League 5 | L 244 | – | L 129 | – |

Hard, before → with F040 (W/L, turns):
- **Gyms 1–8:** L34→L21, L35→L17, W84→L60, L85→L29, W143→L165, L117→L85, W62→L28, W129→L54.
- **League 1:** W85→L93. Before F040 it also won League 2–4.

**Finding (D068 question, dashboard a044):** with 67% damage the player's Pokémon also take about 2.7× the damage they did at 25%, and only opponents get extra HP. Fights against trainers, gyms and bosses become harder but **shorter**, the opposite of D061. Proposal (a): in tier battles the player's Pokémon get extra battle HP too, smaller than the opponent's (×1.25 / ×1.75 / ×2.25 against ×1.5 / ×2.5 / ×3.5), restored to the same percentage afterwards. Not merged until the owner decides.

## Rework after D068 and D072 (2026-12-02)
The HP multipliers (×1.5 / ×2.5 / ×3.5) are gone. What F040 does now:
1. **Damage:** 67% for the whole game (unchanged, D063-1).
2. **Trainer levels:** every trainer's Pokémon is Easy +0%, Normal +10%, Hard +20% (rounded, at least 1 level). `Ascension_DifficultyLevelShift(difficulty, level)` replaces D046's ±2.
3. **HP layers** for gym leaders, Team admins and bosses (Maxie, Archie, the Elite Four, the Champion, rival battles). Layers by the player's badges:

   | Badges | 0 | 1–2 | 3–4 | 5–6 | 7–8 | Champion |
   |---|---|---|---|---|---|---|
   | Layers | 1 | 2 | 3 | 4 | 5 | 6 |

   - Each layer is the Pokémon's own full HP, so its max HP is that times the layers.
   - The bar (`src/ascension_hp_layers.c`, hooked into `MoveBattleBarGraphically`) shows the top layer's fill in its colour, with the layer below showing through the empty part. The bottom layer is the normal green/yellow/red bar.
   - Layer colours from the bottom: green, yellow, orange, pink, purple, white (Kingdom Hearts order, D072-3).
   - Each layered bar gets a private copy of the HP bar palette (tag `0xD7B0` + battler). If no palette slot is free, it keeps the shared colours.
4. **A broken layer stays broken (Claude's call, for owner review):** healing on a layered Pokémon only refills its current layer (`Ascension_CapLayerHeal` in `healthbarupdate` and `datahpupdate`). Without this, a boss's Full Restore, Sitrus Berry, Leftovers or Recover would heal several layers at once.
5. **AI by tier** (D063-4): unchanged.

**Evidence so far:**
- Tests: `battle_tiers.c` 5/5 (tiers, layers by badges, which layer is shown); `progression.c` 15/15 (level boost).
- Headless Gym 2 (Brawly, 1 badge): his Machop shows a yellow top layer draining over the green one (screenshots, not committed).
- **Regression** (scripted team, presses A every turn; W/L and turns; no crashes or asserts):

| Battle | Before, Easy | Layers, Easy | Before, Normal | Layers, Normal | Before, Hard | Layers, Hard |
|---|---|---|---|---|---|---|
| Gym 1 | W 46 | L 24 | L 37 | L 17 | L 34 | L 17 |
| Gym 2 | W 50 | L 23 | W 48 | L 17 | L 35 | L 17 |
| Gym 3 | L 107 | W 52 | W 98 | L 46 | W 84 | L 93 |
| Gym 4 | W 67 | L 36 | W 69 | L 50 | L 85 | L 37 |
| Gym 5 | W 91 | W 136 | W 142 | L 165 | W 143 | L 169 |
| Gym 6 | W 116 | L 100 | L 182 | L 87 | L 117 | L 67 |
| Gym 7 | W 74 | W 44 | W 91 | L 32 | W 62 | L 25 |
| Gym 8 | W 198 | L 114 | W 152 | L 61 | W 129 | L 43 |
| League 1 | W 131 | L 113 | W 64 | L 136 | W 85 | L 255 |
| League 2 | W 255 | – | W 84 | – | W 119 | – |
| League 3 | W 111 | – | W 153 | – | W 83 | – |
| League 4 | W 100 | – | W 85 | – | W 98 | – |
| League 5 | L 244 | – | L 129 | – | L 255 | – |

  - The scripted team loses nearly every gym on Normal and Hard, Roxanne included (1 layer; 17 turns, was 37).
  - The main cause is the 67% damage on the player's Pokémon together with the +10% / +20% levels; the layers lengthen the boss fights on top.
  - The scripted team uses no items, switching or type choice, so a real player will do better. This is a balance call for the owner's playtest before merge (`docs/DEVELOPMENT_WORKFLOW.md`: subjective gameplay needs owner acceptance).
