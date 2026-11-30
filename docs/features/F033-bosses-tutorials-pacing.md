# F033 — Boss battles, tutorials and progression pacing
Status: SPEC (proposal; owner questions in dashboard a026)
Dependencies: F032 (campaign AI and balance), F028b (TALENTS), F036
Owner decision IDs: D048 (pending)
Branch / commit: not started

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

## Owner questions (D048, dashboard a026)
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
