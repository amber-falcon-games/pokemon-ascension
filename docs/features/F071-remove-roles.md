# F071 — Remove roles (Assault, Defense, Tactics)
Status: BUILT (PR pending; subjective parts wait on owner playtest)
Dependencies: F027 (roles and affinity), F028 (talent screen), F048 (editor node rules), F061 (branch choice screen), F067 (role growth outside battle), F070 (independent trees)
Owner decision IDs: D121 (supersedes D039 role affinity and EVs, D039-6 actions build roles, D046-4 gym leader role identities as roles, D055 starter lean, D085-1 Counter's Defense gate, D118 role gates, F067)
Branch / commit: `claude/remove-roles` from main f4338aff

## Objective and scope
Owner: "remove roles (Assault/Defense/Tactics) entirely". Answers (D121): move gates are **levels plus prerequisites**; at a fork the **player always picks**; the stats question ("Is it more work to remove EVs or keep them? I may redesign this later") is answered **no EVs** (owner: "Ok keep EVs scrapped") (see below).

Removed:
1. Role affinity, role points and mastery pips as gates. A talent node opens when the level reaches it and its editor prerequisites are met. Ability nodes open by level.
2. Battle actions, vitamins, feathers and EV berries no longer build or lower role affinity. The vitamins and berries stay as items; using one says it won't have any effect (pending a redesign).
3. The role suggestion at a fork (★ "suits its style"). The branch choice screen opens on the first option; opponents and paths with no menu take the first option.
4. Growth at the same level from mastery or affinity (F027, F067): growth comes only from level-ups, evolution, Rare Candy, TMs and other direct grants.
5. Role sections, the "Leaning" bar and the role/affinity/mastery lines on the TALENTS screen; the role headers on the summary's moves page; the pacing readout's role and mastery counts.
6. The starter "lean" (D055): the chosen starter no longer starts with 10 role affinity. Birch's storm answer still picks the starters: it now compares the final form's base-stat style (offence, bulk, tempo), with the same weights and rounding as the old level-50 affinity split, so the same starters are offered. The Southern Island Lati still goes by the bulk/keep-it-safe answer.
7. The debug Role points option, the F067 Bag growth path, `BattleScript_AscRoleGrowth`.
8. Roles in `talent_trees.json`, the compiled headers, `talent_trees.py` (`strip-roles` replaces `roles`) and Lab scenarios (`affinity` and `mastery` are rejected).

Kept:
- Gym leader boss AI styles (F033b, D049): Roxanne guards, Brawly and Flannery boost, Wattson, Winona and Juan trap, Tate & Liza alternate. They came from the leader's role identity; they are now a per-leader trait (`Ascension_BossStyle`). Norman stays balanced (before, a balanced affinity split made his Pokémon count as Assault by a tie-break; now he has no style).
- Battle actions (GUARD, COUNTER, TRAP, SUPPORT) and their move lists, which are not roles.
- The storage bytes (EV bytes, pip bits) as layout; migration clears them.

## Explicit exclusions
No new stat system; a redesign of vitamins, feathers and EV berries is left to the owner.

Talent editor (after F070 merged): one column of branches (no Assault/Defense/Tactics columns, no moving a tile to another column to change its role); no role badge on the tiles (the badge that hid the top growth handle is gone with it); no Role points field or stepper in the Inspector ("To unlock" shows the level and the moves it needs); no role in the branch Rename dialog or the ability node dialog; the mGBA playtest dialog has no affinity or mastery fields. Backend: no role checks or role output, auto-populate groups by battle purpose only, and older editor data or browser drafts have their role keys dropped on load (`strip_editor_roles`). `data/ascension/talent_editor.json` lost its role keys; it still compiles to exactly the game's trees (540 families, 0 differences).

## Acceptance criteria
- [x] No role, affinity or pip gate in game code, data or headers (`talent_trees.py check`, test "no roles left").
- [x] A node opens at its level when its prerequisites are met (tests: Squirtle Water Pulse 15 / Hydro Pump 33, Counter 33, Protect 17 after Defense Curl).
- [x] The branch choice screen has no suggestion; the default option is the first.
- [x] EV getters return 0 with the move library on; migration clears the EV bytes.
- [x] Gym leader boss styles unchanged (test).
- [x] Same starters offered for every answer (same weights and rounding; starter tests).
- [x] Editor: no role badges, Role points or role checks (editor tests, 26 OK; editor data compiles to the game's trees unchanged).
- [ ] Full suite, build, CI.

## Technical approach and risks
Tree version: `tree_semantics` strips roles from both the current trees and the history snapshots, so the version stays 3 and no save remap runs. Pokémon now reach every node their level allows, so some Pokémon in existing saves gain moves on their next refresh (nothing is lost). Risk: opponents' lists grow (they were seasoned with full pips and level-based affinity, so little changes).

## Automated tests and regression
C tests rewritten for level gates: progression, talent screen, talent migration, editor rules, Omniyena, Gorochu, ability lines, economy, starters, Lati, megas, battle list 32, progression battle (ability announced at its level). Removed: role/affinity/pip/EV-derivation tests, debug Role points, "a role reaching 100 doesn't evolve early". Python: lab scenario talent packing, `test_no_roles_left`.

## Manual playtest
1. Any Pokémon: TALENTS screen shows one list of lines (no Assault/Defense/Tactics headings, no Leaning bar); a locked node's details show only its level.
2. Level a Pokémon into a fork (e.g. Mudkip to 12 with Rare Candy): the choice screen has no ★ and starts on the first option.
3. Give a Protein: "It won't have any effect."
4. Summary → moves page: one list, no role headers.
5. Battle Lab LAB-001 (or any scenario) plays as before.
6. Talent editor (`python3 tools/ascension/talent_editor/server.py`): one "Moves" column; no role badges on tiles (the growth handle on top of a tile is fully visible); the Inspector has no Role points; Rename has only a name.

## Resource budgets and save compatibility
No layout change. Existing saves: affinity bytes are ignored and cleared on migration of unmigrated saves; pip bits are unused. Tree version unchanged.

## Rollback
Revert the PR.
