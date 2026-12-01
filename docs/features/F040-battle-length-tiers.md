# F040 — Battle length tiers
Status: ACTIVE (D063 answered: 1a 2a 3a+b 4a)
Dependencies: F026 (pacing dial), F032 (campaign AI, difficulty), F033 (boss tactics, ace comeback)
Owner decision IDs: D061 (direction), D063 (answers to Q1–Q4)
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

**Build order:**
- **F040a:** the damage dial as a percent, at 67%.
- **F040b:** HP tiers.
- **F040c:** AI tiers.
- **F040d:** Elite Four team review (proposal for owner approval).
- Then the full regression on Easy, Normal and Hard.

## F040d proposal: Elite Four and Champion teams (owner decision D064)
Today each Elite Four member has 5 Pokémon at vanilla levels (46–55). Some are unevolved (Glacia's Sealeo, Drake's Shelgon), and only the ace holds an item. D063-4 asks for "strong AI and teams". Proposal (a):
- **Sidney (Dark):** Mightyena, Shiftry, Cacturne, Crawdaunt, Kingambit, **Absol** (ace).
- **Phoebe (Ghost):** Banette, Sableye, Mismagius, Chandelure, Gengar, **Dusknoir** (ace).
- **Glacia (Ice):** Glalie, Froslass, Weavile, Mamoswine, Abomasnow, **Walrein** (ace).
- **Drake (Dragon):** Altaria, Kingdra, Flygon, Haxorus, Garchomp, **Salamence** (ace).
- **Wallace (Champion):** his six as now (Wailord, Tentacruel, Ludicolo, Whiscash, Gyarados, **Milotic**).
- **All five:** 6 Pokémon each, levels +3 over vanilla on Normal (49–61); every Pokémon holds a fitting item (Leftovers, Life Orb, type boosters), the ace keeps its Sitrus Berry; boss AI and ×3.5 HP (D063).
- Options: (a) as above; (b) levels and items only, keeping the vanilla species; (c) your own rosters.

## Evidence and acceptance
Pending the build.
