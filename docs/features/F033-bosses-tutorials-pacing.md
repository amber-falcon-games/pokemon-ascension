# F033 — Boss battles, tutorials and progression pacing
Status: F033a (tips) and F033b (bosses) merged; F033c readout built; the gate tuning waits on the owner's play numbers
Dependencies: F032 (campaign AI and balance), F028b (TALENTS), F036
Owner decision IDs: D049
Branch / commit: `feature/F033-tips` (stacked on `feature/F032-campaign-ai`, for the OPTION row)

## Objective and scope
Teach the new systems inside the story, make the big fights feel like events, and pace growth so each gym tests what the player has learned. Proposal, in increments:

1. **F033a: tutorials** (in the story, short, skippable). Each new mechanic is introduced where it first matters:
   - **First battle with the starter (Route 101):** energy, the timeline, and the ATTACK / GUARD menu. A short message on the first turn.
   - **Rival battle (Route 103):** COUNTER and switching (GUARD IN / COUNTER IN).
   - **First TALENTS growth:** a message points to TALENTS ("Your Pokémon grew! See TALENTS in the party menu").
   - **Petalburg Woods:** TRAP and SUPPORT, introduced through a scripted Team Aqua/Magma grunt who uses a trap.
   - **First Wet:** the Wet element (Route 104 rain).
   - Each tip shows once. A flag per tip and a "Tips: ON/OFF" option let the player turn them off.
2. **F033b: boss battles.** Gym leaders, the Elite Four, Champion and team leaders get "boss" rules:
   - **A signature tactic per leader** that shows their role (D046-4, D047):
     - Roxanne guards often.
     - Brawly counters.
     - Wattson lays traps and uses Wet + Electric.
     - Flannery uses sun to dry Wet.
     - Norman balances.
     - Winona uses Tactics support.
     - Tate & Liza use yin-yang combos.
     - Juan uses rain to soak.
   - **A mid-battle moment:** the leader's ace changes when it drops low. One line of dialogue, and a stat surge or energy refill once.
   - Smart AI flags, held items, and full role growth for every boss.
3. **F033c: pacing.**
   - The expected player level at each gym, the talent nodes reachable by then, and the experience curve are checked against the new growth (affinity tiers at 40 / 100 / 180, mastery pips).
   - Experience or trainer levels are adjusted so a player who battles normally reaches each gym with that tier's nodes open.
   - Delivered as a table in this spec plus data changes. Headless runs at each checkpoint confirm it.

## Explicit exclusions
- New story, maps or characters (F035).
- The economy and the full regression (F034).

## Owner questions (answered D049: (a) for all three)
1. **Tutorials:**
   - (a) short in-story tips, once each, with a Tips option; recommended;
   - (b) an optional tutorial NPC per town;
   - (c) none (players learn in the Battle Lab).
2. **Boss moments:**
   - (a) the ace's comeback (a line, plus a stat surge or energy refill once); recommended;
   - (b) signature tactics only;
   - (c) both, with harder Elite Four and Champion variants on Hard.
3. **Pacing target:**
   - (a) a player who doesn't grind reaches each gym with that tier's nodes open in their main role; recommended;
   - (b) some grinding expected (vanilla feel).

## Acceptance criteria
Set once D048 is answered.

## Rollback
Each increment on its own branch, reverted on its own.

## Evidence: F033a tips (2026-11-30)
- **`src/ascension_tips.c`:** five tips (energy, COUNTER, TALENTS, TRAP / SUPPORT, Wet), each shown once (flags 0x23–0x27), never in the Lab or link battles.
  - **At battle start** (a new first-turn step): the energy tip in the first energy battle, then the COUNTER tip in the first trainer battle, then the TRAP / SUPPORT tip when a Tactics move is to hand. At most one per battle.
  - **TALENTS tip:** after the first talent or ability growth message.
  - **Wet tip:** at the end of the round in which something first gets Wet.
- **OPTION:** a TIPS row (ON / OFF, flag 0x22). The rows are now 12 px so nine rows fit. A choice made before NEW GAME is kept.
- **The Rustboro grunt tutorial** in the original proposal is folded into the TRAP / SUPPORT tip. No new scripted battle.
- **Tests:** `TESTS="Tips (F033a)"` 3/3:
  - every tip line fits the battle box (208 px);
  - the first energy battle sets the energy tip and not COUNTER (wild);
  - Tips OFF shows nothing.
  - Tips stay out of every other battle test (`gAscensionTipsTestOverride`).
- **Screenshots** (kept out of the repo): OPTION with DIFFICULTY and TIPS, TIPS switched to OFF.

## Evidence: F033b bosses (2026-11-30)
- **Signature tactics:** in a gym leader battle (`BattleLab_SetBossBattle`, set from the leader's role), each boss Pokémon's leading role tilts its AI. The tested rules are unchanged; only their inputs are scaled at the call sites.
  - **Assault:** Boosts keeping a third of its energy in reserve, not half.
  - **Defence:** guards against a hit worth a third of its health (not half), and counters with a fifth of its energy left (not a quarter).
  - **Tactics:** lays traps with more energy left to spare.
  - Flannery's sun and Juan's rain come from their own moves.
  - Tate & Liza's yin-yang Pokémon get the Assault and the Defence tilts in turn (D047).
- **The ace's comeback:** each leader (and rematches) has a "last Pokémon, low HP" trainer slide:
  - The leader slides in with a line, e.g. Roxanne: "My rock-hard will won't crack! We stand firm!"
  - Once, their ace refills its energy (up to what its health allows) and gets +1 to its better attacking stat (`BattleLab_BossComeback`).
- **Tests:** `TESTS="Bosses (F033b)"` 1/1: the comeback raises Machop's Attack only in a boss battle.
- **Not yet checked headless:** a real gym battle (needs walking the gym). It's in the playtest checklist.

## F033c pacing: plan
Needs numbers from play:
- how many battle actions a main Pokémon takes by each gym;
- its level and role affinity at the gym.

Plan:
1. Add a debug readout: per party Pokémon, actions, affinity per role and pips. Record it at each gym during the owner's playtest.
2. Compare against the node gates: tier 2 needs 40 role affinity and pips (5 uses each).
3. If a non-grinding run falls short, ease the gates (affinity per action, or uses per pip) rather than the trainer levels, and re-check.

## Evidence: F033c pacing readout (2026-11-30)
- **R+START → Pacing readout** (`Ascension_BufferPacingReadout`, a page per party Pokémon, four lines):
  - name and level; affinity in each role;
  - talents reached of the total (not-taken fork options left out), and how many lines have a next node;
  - **Due:** next nodes at or below the Pokémon's level, and how many of those are held by role affinity (in its main role, in brackets) and by mastery pips.
  - D049-3's target is no main-role holds at each gym.
  - The same numbers go to the debug log (`PACING ...`), so headless runs can record them.
- **Tests:** `TESTS="Talent screen"` 8/8, including the readout's counts (Mudkip Lv 15: the Lv 12 fork is due and held by mastery) and every line fitting the message box with three-digit numbers.
- **Checkpoints, headless** (`GBASHOT_GAME_LOG=1`, the readout at each gym checkpoint). The checkpoint teams are seasoned with the opponent formula (level × 6 affinity in total, split by base stats), not real play:

  | Gym | Main-role holds | Example |
  | --- | --- | --- |
  | 1–5 | none | Gym 4 Machop Lv 27: 2 due, both off-role |
  | 6 | 2 of 6 Pokémon | Machoke Lv 32, Assault 81 (Lv 31+ nodes need 100); Numel Lv 31 |
  | 7 | 1 of 6 | Graveler Lv 39, Assault 94: 2 held |
  | 8 | none | every main role is past 100; no Lv 46+ node is due yet |

  - Mastery never holds a due node at the checkpoints.
  - **Reading:** under the opponent formula, the main role reaches 100 around Lv 35–40, while tier 3 (100) starts at Lv 31. Real play gives +1 affinity per action in its role, so a main Pokémon that battles every trainer likely runs ahead of this formula. **No gate change** until the owner's readout at real gyms shows a shortfall.
  - If it does, the plan stands: ease the tier-3 and tier-4 gates (100 and 180) rather than trainer levels, and re-check with the readout.

## Manual check (F033c)
1. Play normally to a gym, battling the trainers on the way, without grinding.
2. Before the leader, R+START → Pacing readout. Note each page (or a photo).
3. Send the numbers: Pokémon, level, affinity, and the "Due: role (main …), mastery" line.
