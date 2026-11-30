# F027 — Role progression: affinity, move mastery and three-role talent trees
Status: SPEC (owner answers in D039; numbers are proposals to tune at the 0.6.0 playtest)
Dependencies: F026 (0.5.0 on main), F015 (talent trees), F019 (energy), D036 (command menu actions)
Owner decision IDs: D039, D038, D037, D036, D027
Branch / commit: `feature/F027-role-progression` (from `main` a105f07b00)

## Objective and scope
Everything a Pokémon becomes grows out of how it battles (D039). There are three roles:
- **Assault** grows from ATTACK.
- **Defence** grows from GUARD, COUNTER, GUARD IN and COUNTER IN.
- **Tactics** grows from TRAP and SUPPORT.

The player steers a Pokémon by how it fights. It can master one role, or blend two or three. As it grows:
- some moves upgrade and new ones unlock;
- abilities change, and it only ever has the latest one;
- stats still grow by level, tilted by its role mix.

There is no point spending and no respec.

**The goal** (owner, D039): "2 players starting with a charmander can still end up with very different pkmn at the end. Especially when introducing new forms, evos, and megas."
- F027 builds the role state that F029–F031 will read when they gate forms, evolutions and Megas.
- The generated trees are checked for divergence: a pure Assault, Defence or Tactics line of the same species must end with mostly different moves and abilities.

1. **Role affinity** (D039-5, -6)
   - **Storage.** Three values, Assault, Defence and Tactics, 0–255 each, are stored in the bytes EVs use today. EVs are retired in Ascension mode.
   - **Gains.** Each battle action the Pokémon takes adds +1 to that action's role.
     - Actions: a move chosen from the D036 command list, a GUARD IN / COUNTER IN switch, and a sprung trap.
     - A move used outside the menu takes its role from the action list it would appear in. Damaging moves count as ATTACK.
   - **Total cap:** 510, as with EVs. Once full, new gains go nowhere, so specialising costs blend.
   - **Showing the mix:** three bars and the leading role ("Leaning: Assault"), on the F028 tree screen.
     - The summary's free box is RIBBON, whose label is drawn into the shared tile art, so it isn't reused.
     - Until F028, the Lab battle log shows each gain: "LAB role: Squirtle +1 Assault (affinity 1)".
2. **Stats tilted by role** (D039-2)
   - The stat formula is unchanged. Its EV inputs are derived from affinity through a data table (proposal):
     - Assault: two-thirds to the higher of Attack or Sp. Atk (split evenly if equal), one-third to Speed.
     - Defence: a third each to HP, Defense and Sp. Def.
     - Tactics: half to Speed, a quarter each to HP and Sp. Def.
   - A full specialist ends with about the 510 EVs a trained Pokémon has today, so stat ranges stay familiar.
3. **Move mastery** (D039-1)
   - Each of a Pokémon's battle moves (up to 8) has a mastery level, 0–7 pips. A pip is earned every 5 uses of that move in battle (proposal). Pips are stored in the rest of the old EV bytes.
4. **Three-role trees** (D039-3, -8)
   - Each species has three branches: Assault, Defence and Tactics.
   - A branch is a set of tiers. Each tier holds move nodes and ability nodes.
   - A node unlocks when all three conditions hold (proposed starting gates):
     - **Level:** the node's own level.
     - **Affinity** in its role, by tier: tier 1 needs 0, tier 2 needs 40, tier 3 needs 100, tier 4 needs 180.
     - **Mastery**, for an **upgrade** node only (e.g. Ember → Flamethrower): 2 pips on the move it upgrades from.
   - **Upgrade** nodes replace a move. **Unlock** nodes add a new move to the battle list (up to 8). With a full list, the existing F015 replace prompt applies.
   - Effect: a specialist reaches tier 4 in one role. A three-way blend (about 170 each) reaches tier 3 in all three.
5. **Play style picks the path** (D039-7)
   - When a move can upgrade along more than one role, it follows the Pokémon's leading role at that moment: "Ember grew into Flamethrower!"
   - The path taken is stored in the existing F015 branch-choice bits, so it doesn't change later as affinity shifts.
6. **Abilities** (D039-2)
   - Ability nodes sit in the role branches. The Pokémon's ability is its most recently unlocked ability node; at the start, it is its species ability.
   - The ability is derived from the stored state. "Mudkip's ability became Damp!" is shown when it changes.
7. **Generated trees, hand-tuned later** (D039-8)
   - `tools/ascension/talent_trees.py` is reworked to build the three branches per species from the moves the species already learns:
     - Guard and Counter role-list moves, and defensive status moves, go to Defence.
     - Trap-list moves, and other status moves (support, field and stat-down), go to Tactics.
     - Damaging moves go to Assault, ordered by power into tiers.
     - Upgrade chains come from today's type/category chains.
   - Abilities: the species' second and hidden abilities become role nodes, placed by a keyword table on the ability.
   - The output stays an editable JSON file, checked by `talent_trees.py check`.
8. **Opponents**
   - Trainer and wild Pokémon get their affinity from the trainer data's EV spread (mapped back to the three roles), or else an even blend scaled by level.
   - Their moves and abilities follow the same trees.
9. **Save migration** (D038, F015 note), before the overhaul turns on for players at the end of 0.6.0:
   - A one-time pass over the party and the PC, marked done by a save flag:
     - map old EVs to affinity;
     - clear mastery;
     - clear the reused contest and ribbon fields.

## Explicit exclusions
- The visual talent tree screen: F028 (D037). Until it exists, the summary shows the role bars, and the existing text view shows the move branches.
- Respec (D039-4). Reworking vitamins and EV items. Evolution features (F029–F031).
- Hand-tuning every species. Only the starters and the Lab scenario species are spot-checked here.

## Acceptance criteria
- [ ] Each command-menu action raises its role by 1, up to the 510 total. The Lab log shows the gain; the bars are on the F028 screen.
- [ ] Stats follow the derived EVs. A pure Assault Pokémon gains attack and Speed over a Defence one at the same level.
- [ ] A move earns a pip every 5 uses. An upgrade node fires at its level, role tier and 2 pips, along the leading role, and stays chosen.
- [ ] Unlock nodes add moves. Ability nodes replace the ability, with a message.
- [ ] The generator builds three branches for every species and the check passes.
- [ ] Old saves migrate once: EVs become affinity, and the contest and ribbon fields are cleared.
- [ ] Classic battles and release builds are unchanged until the 0.6.0 switch-on. The full suite is green.

## Technical approach and risks
- **Storage adapter** (`src/ascension_progression.c`):
  - In Ascension mode, the six EV bytes are read as affinity (3 × 8 bits) plus pips (8 × 3 bits).
  - `GetMonData(MON_DATA_*_EV)` returns the derived EVs, so the 21 existing EV readers (summary, stat calculation) keep working.
  - EV writes (vitamins, `MonGainEVs`) do nothing in Ascension mode.
- **Gains:** hooked where D036 confirms an action (`AscMenuOnChooseMove` and its AI twin) and where a move is used, writing to the party Pokémon at the end of the action.
- **Growth checks:** at level-up (the F015 hook), after each battle, and when a pip is earned.
- **Risks:**
  - The generator's role sorting will put some moves oddly. Accepted (D039-8): hand-tuning follows.
  - Per-move pips are lost when a move is replaced, which is fine.
  - Upstream code that writes EVs directly (Battle Frontier, trainer data) bypasses `SetMonData`. Audit every writer.

## Automated tests and regression
- C:
  - EV ↔ affinity mapping;
  - the 510 cap;
  - pip counting;
  - unlock gates (level, tier, pips);
  - the leading-role path;
  - ability as the latest node;
  - the migration on a synthetic old Pokémon.
- Python: generator check over all species. Every species gets three branches, and every move is placed once.
- Battle tests: an ATTACK action raises Assault, GUARD raises Defence, TRAP raises Tactics.
- The full suite. A headless Lab run: watch the bars and an upgrade message.

## Manual playtest
At the 0.6.0 playtest (D038). New scenario LAB-016 has a Mudkip near its upgrade levels and two pips short.
1. Battle with ATTACK only and watch Assault rise.
2. Use Water Gun until it grows along Assault.
3. Replay with GUARD/COUNTER only and watch it grow along Defence instead.
4. Check the summary bars.

## Resource budgets and save compatibility
- No change to save size: it reuses the 6 EV bytes per Pokémon. A small ROM cost for the tree data (the three-branch layout replaces today's).
- The migration is versioned in `docs/SAVE_COMPATIBILITY.md`.

## Evidence (F027a, 2026-11-29)
- **Built:**
  - `src/ascension_progression.c`: affinity caps, the leading role, derived EVs.
  - `pokemon.c` storage: `MON_DATA_ASC_AFFINITY` and `MON_DATA_ASC_MASTERY`. EV reads are derived; EV writes are ignored with the move library on.
  - +1 per action (`BattleLab_ActionRole`), plus Defence for GUARD IN / COUNTER IN.
  - The party's stats are refreshed after each battle.
- **Tests:** `make check TESTS="Progression (F027)"` gives 6/6 pass: caps, leading role, derived EVs, the storage adapter in both modes, the action-to-role mapping, and a battle in which the player gains and the opponent doesn't.
- **Test-harness note:** with the move library on, `MOVE(player, X)` in battle tests can pick the wrong slot, because battle moves come from the talent tree in tree order. So the role mapping is tested as a function, and a battle test covers only the end-to-end path.

## Evidence (F027b/c, 2026-11-29)
- **Data** (`talent_trees.py generate`, `roles`, `check`; 1,333 species, 0 errors):
  - Every branch has a role: 5,679 Assault, 2,284 Tactics, 1,486 Defence.
  - Lines whose level-up moves lacked a role get a "Defence Path" or "Tactics Path", built from up to 3 of the root species' taught and egg moves, starting at Lv 12+.
  - Coverage: 1,229 of 1,333 species have all three roles. Before this, Charmander had no Defence branch; it now has Defense Curl, then Protect or Endure.
  - The second and hidden abilities became 1,595 ability nodes (Lv 25 and 40), with roles from a keyword table.
- **Runtime:**
  - A node opens with the level, its branch role's affinity tier, and the branch's mastery pips. Pips are counted per branch: 5 uses of its moves earn a pip; upgrades need 1, 3, 5 and 7 pips.
  - Branch points take the leading role's option (Mudkip Lv 12: Protect for Defence, Supersonic for Tactics), with no prompt.
  - Growth that comes from affinity or mastery shows after the experience gain, with no level-up needed. A battle with no experience (fled or lost) settles its branch points silently at the end.
  - The ability is the latest unlocked ability node, in battle too. Before any node unlocks, it is the species' first ability.
- **Tests:** `make check TESTS="Progression (F027)"` gives 11/11 pass. Python: 17 passed. Full suite at c22c41ee3b: exit 0, 5,511 passed, 19 known-failing (upstream). Older F015 tests run with the gates off (`gAscensionTalentGatesTestOverride`).
- **Known gaps (next):**
  - There is no message when an ability changes.
  - Uses toward an unfinished pip are dropped at the end of a battle.
  - Opponents have no affinity (F027d), so they only open nodes up to Lv 15 and keep their first ability.
  - The role keyword table and the generated paths need hand-tuning.

## Playtest round 1 (D042, 2026-11-30)
- `Ascension_SeasonMon(mon, fullMastery)` grows a Pokémon as if played to its level:
  - its affinity is the opponents' (by level, split by base stats);
  - its mastery is full for opponents, or else the pips its nodes up to its level need.
- It is used for:
  - campaign opponents (unchanged behaviour);
  - the dev checkpoints (`special Ascension_SeasonCheckpointParty`, which also sets met level 5 so the team obeys under Gen 8+ rules);
  - the new Lab rule, Growth: By level (rules bit `grown`, scenario JSON `"growth": "level"`, LAB-017).
- Tests: "a checkpoint party is seasoned" (Taillow Lv 13 has every node up to Lv 13, met at Lv 5).

## Rollback
Revert the branch. Behind `ASCENSION_MOVE_LIST`, classic mode keeps real EVs.

## Delivery increments
1. **F027a:** storage adapter, affinity gains, derived stats, summary bars.
2. **F027b:** three-role tree data and generator.
3. **F027c:** mastery pips, upgrade and unlock growth, ability nodes.
4. **F027d:** opponents' affinity, and the save migration.
