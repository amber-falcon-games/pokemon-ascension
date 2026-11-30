# F032 — Campaign trainer and gym AI, wild balance, rematches
Status: BUILT (F032a–e), awaiting the owner's playtest
Dependencies: F031 (0.6.0 on main), F028b (0.7.0 screens), F021 (AI Boost), F022–F024 (guard, trap, counter AI)
Owner decision IDs: D046 (difficulty choice, wild scaling, VS Seeker, gym roles)
Branch / commit: `feature/F032-campaign-ai` (from `main` f3f54c56ef)

## Objective and scope
Make the campaign play well under the new combat. Trainers and gym leaders should:
- use energy sensibly;
- show the role system (Assault / Defence / Tactics opponents that feel different);
- stay challenging but fair as the player's Pokémon grow.

Wild Pokémon should keep pace with the progression curve. Delivered in increments:

1. **F032a: energy-aware AI scoring** (engineering, no owner decision needed). Observed on main (LAB-017, smart AI): a Lv 30 Poochyena opened with Taunt, Scary Face, Taunt, Scary Face, then Assurance. It spends actions on status moves that it repeats.
   - **Exhaustion:** the AI scores down a move that would leave it Exhausted (≤ 25% energy: Speed ×0.25, no heavy moves), unless the move knocks the target out.
   - **Low energy:** below half energy, of two moves with a similar score, it prefers the cheaper one.
   - **No repeats:** a status move whose effect is already in place (the target already Taunted; a stat already lowered twice by the same move) is scored down.
   - Applies only to energy battles, on the opposing side. Classic battles are unchanged.
2. **F032b: trainer and gym identity** (needs D046):
   - Each gym leader's team gets a role identity: an affinity spread that favours their style (e.g. Roxanne Defence, Brawly Assault, Wattson Tactics), with matching held items.
   - Gym leaders and rivals use the smart AI with guard, counter and trap.
   - Level curve: per D046 (vanilla levels, or a modest bump to match the new growth).
3. **F032c: wild balance** (needs D046):
   - Wild levels per route are checked against the player's expected level at each badge. The opponents' growth by level (F027) is already in.
   - Optionally, a gentle catch-up: wild levels track the party's median level within a range.
4. **F032d: rematches** (needs D046): the VS Seeker (upstream has it) for trainer rematches, at levels that scale with badges.

## Explicit exclusions
- Boss scenarios and tutorials (F033).
- Economy and the full campaign regression (F034).
- New trainers or story (F035).

## Acceptance criteria
- [ ] F032a, in LAB-017 and LAB-016 (smart AI):
  - the AI never drops itself into Exhaustion except for a knockout;
  - it repeats an in-place status move at most once;
  - it still uses Boost, guards, counters and traps as before.
- [ ] F032b–d per D046, verified by headless gym battles at the checkpoints.
- [ ] Classic battles and the release build work. The full suite is green.

## Technical approach and risks
- **F032a:** a pure scoring adjustment, `BattleLab_AiEnergyScore(...)`, applied where the AI finalises move scores (`battle_ai_main.c`, after upstream scoring).
  - It gets the move's cost, the battler's energy and max energy, whether the move knocks the target out (the AI's own damage estimate), and whether the move's status effect is already in place.
  - It is unit-tested as a function, plus one battle test.
  - Risk: upstream scoring is complex. The adjustment only subtracts from scores, so it can't make the AI pick an illegal move.
- **F032b:** trainer party data in `src/data/trainers.party`. Affinity is applied by `GiveOpponentsAffinity` (F027d); per-trainer role spreads would replace its level formula for gym leaders.
- **F032d:** upstream config `I_VS_SEEKER_CHARGING` and the rematch tables.

## Automated tests and regression
- C:
  - The energy score: Exhaustion, the knockout exception, low-energy preference, the repeat penalty.
  - A battle test: the AI doesn't repeat Scary Face once the stat is at −2 from it.
- Headless:
  - LAB-016 and LAB-017 to the end with the battle log: no AI Exhaustion and no status-move repeats.
  - Gym battles at the checkpoints (F032b).
- The full suite.

## Manual playtest
F032a: `./scripts/play.sh --scenario LAB-017`. Watch the opponents: fewer wasted status moves, no running themselves dry. F032b–d: the gym checkpoints.

## Resource budgets and save compatibility
- F032a: no RAM, a little ROM.
- F032b–d: data only.
- No save change, except rematch flags (upstream, already in the save).

## Rollback
Revert the branch. Classic battles never reach the energy scoring.

## Evidence: F032a (2026-11-30)
- **Code:**
  - `BattleLab_AiEnergyPenalty` (pure): an Exhaustion mark-down of 8 unless the move knocks out, and a low-energy cost of cost×16/max below half energy.
  - `BattleLab_AiAdjustEnergyScores`: applies the penalty and the stat-drop repeat mark-down (6, when every stat the move lowers is already at −2). It is called in `ChooseMoveOrAction_Singles` after upstream scoring.
  - Scores are only lowered, never below 1.
- **Tests:**
  - `make check TESTS="AI energy"`: 2/2 pass.
  - `make check TESTS="AI"`: 435 passed, 5 known-failing (upstream).
  - Full suite at 965e0d60a3: 5,530 passed, 19 known-failing (upstream), exit 0.
- **Headless LAB-017** (smart AI, same inputs), the opponent's first moves:
  - main: Taunt, Scary Face, Scary Face, Taunt, Scary Face, Taunt, Assurance…
  - F032a: Taunt, Scary Face, Assurance, Taunt, Assurance, Taunt, Assurance…
  - Scary Face is no longer repeated. Taunt recurs because it wears off: end-of-turn effects tick per action in energy battles, a known F017 finding to re-time.
- **Doubles:** `ChooseMoveOrAction_Doubles` applies the same adjustment per opposing target (never against an ally).

## Evidence: F032b–e (2026-11-30, D046)
- **F032c, wild levels** (`Ascension_ScaledWildLevel`, `Ascension_PartyMedianLevel`, `ASCENSION_WILD_SCALING`):
  - Once the party's median level (eggs left out) passes a route's level, wild Pokémon rise by half the gap, up to +10.
  - They never drop below the route's level, so a fresh team meets vanilla levels.
  - Applied in `ChooseWildMonLevel`, which covers grass, water, fishing and Feebas.
- **F032b, gym leader roles** (`Ascension_TrainerRole`, `Ascension_RoleAffinity`):
  - Roxanne is Defence. Brawly and Flannery are Assault. Wattson, Winona and Juan are Tactics. Norman is balanced. Rematch versions match their leader.
  - Tate & Liza are a yin and yang (D047): their Pokémon lean Assault and Defence in turn (`Ascension_YinYangRole`), so each pair sent out has one of each.
  - A leader's Pokémon get the same role growth an opponent of that level would, split 60% to the role and 20% to each other role (a third each when balanced).
- **F032d, VS Seeker:**
  - `I_VS_SEEKER_CHARGING` is set to the freed flag 0x21 (`FLAG_ASCENSION_VS_SEEKER`).
  - Norman gives the VS Seeker with TM Facade after the fifth badge, which is when upstream lets it work. Checkpoints from Gym 6 include it.
  - Upstream rematch tiers scale with badges.
  - **Trade-off (upstream):** with the VS Seeker on, Match Call rematches stop. That includes gym leader rematches by phone, since the VS Seeker skips gym leaders and the Elite Four.
- **F032e, difficulty:**
  - OPTION has a DIFFICULTY row: EASY / NORMAL / HARD. The rows are now 14 px so it fits.
  - It is stored in `VAR_ASCENSION_DIFFICULTY` (0x404E, was unused) as 0 Normal, 1 Easy, 2 Hard.
  - Trainers' Pokémon on Easy: 2 levels lower and 75% role growth. On Hard: 2 levels higher and 125% (proposal, to tune).
  - A choice made in OPTION before NEW GAME is kept.
- **Tests:**
  - `TESTS="Progression"`: 18/18, including wild scaling, the party median, gym roles and the difficulty store.
  - `TESTS="Progression (F032e)"`: Normal 20, Hard 22, Easy 18 in a trainer battle.
- **Screenshots** (kept out of the repo): the OPTION menu with DIFFICULTY at NORMAL, then HARD, then EASY.
