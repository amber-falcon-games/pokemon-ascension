# Decision log

Confirmed design directions (D001–D009 recorded by the owner at bootstrap, 2026-11-25; options and rationale were not captured at the time):
- D001: Pokémon Ascension; Emerald-style ROM hack; Emerald Expansion proposed, version unselected.
- D002: Always runnable after baseline; incremental features and owner acceptance.
- D003: Battle Lab mandatory after scaffolding/baseline and before combat changes; configurable real battles.
- D004: Initiative/time/action-resource dynamic combat, manual commands, no autobattler or grid positioning.
- D005: All learned moves via layered menus; optional move info and known-species Pokédex.
- D006: Defensive use of moves, conditional reactions, traps, tactical switching and elemental interactions.
- D007: Permanent Mega progression; automatic mid-battle level evolution; explore contextual triggers.
- D008: Authentic Emerald pixel art, mobile-friendly minimal clutter; trainer/boss pacing longer than wild; discourage routine OHKO/sweeps.
- D009: Branching move mastery/evolution is a direction to prototype, not a fixed design.

Decided:
- D010 (raised 2026-11-25, F001) — upstream baseline and Git integration method. Options A–D in docs/features/F001-upstream-integration.md. Recommendation: A — pin `expansion/1.17.2` and merge upstream history with `--allow-unrelated-histories`, keeping our docs. Owner response 2026-11-26: **approved A**. Implication: future upstream updates are deliberate `git merge` of a release tag on a feature branch.

- D011 (2026-11-26) — optional Emerald features. Owner direction; implementation scheduled per item, each change behind its own spec and save-compatibility note (nothing removed yet).
  - Cut: Recorded Battle, Secret Bases and decorations, Mystery Gift / Mystery Event / e-Reader, record mixing, TV shows / PokéNews / Gabby & Ty, Contests (incl. Pokéblocks, contest stats and ribbons), Mail, Union Room, link battle records, Match Call (rematches move to an in-world mechanism such as the upstream VS Seeker), redundant Pokédex seen-flag copies.
  - Also cut (owner, later on 2026-11-26): Trainer Hill, Mauville Old Man / Lilycove Lady / Dewford Trends / Walda phrase, link-cable minigames (Berry Crush, Pokémon Jump, Dodrio Berry Picking).
  - Keep: Hall of Fame, Battle Frontier (for now), fusion storage (official fusions; curated custom fusions are a future idea), Daycare/breeding, roaming legendaries (to be expanded with quests).
  - PC boxes: reduce from 14 to 10 (300 slots); can grow again later if space allows.
  - Replacement concept: in-game "mystery gift" style events (hidden eggs, gift NPCs, special battles); design later.
- D012 (2026-11-26) — CI direction for F004: run build and tests on pull requests only, not on pushes to `main`; add build/test status badges to README; cut CI time (caching, drop unneeded jobs). Owner refinement: nightly status run on `main` only if `main` changed that day, run asynchronously; badges in README; selective builds/tests so unchanged work is not redone. Caching and CI speed come before further feature work (see D014).
- D013 (2026-11-26) — repository becomes public. Rationale: noncommercial fan hack, free unlimited Actions minutes and faster public runners. Constraints unchanged: no ROMs, saves or secrets committed; releases are `.bps` patches only. Owner changes the visibility in GitHub settings.
- D014 (2026-11-26) — roadmap order: CI speed-up and badges (F004a) are pulled ahead of F002, since they need no Mac. `scripts/test.sh` (F004b) stays after F003.
- D015 (2026-11-26) — move system direction (supersedes the technique-slot suggestion, which owner rejected because it removes role choice): multi-layer talent tree per evolution line; Final Fantasy-style categorised move list showing more than four moves, with tree upgrades replacing earlier moves. Cost analysis recorded in GAME_DESIGN.md; formulas, trees and PP/energy handling remain open for F014–F015 and F027–F028.
- D016 (2026-11-26) — PP is replaced by energy. Battle order is determined by energy, recovery time (where a move has one) and Speed. Exact costs, regeneration, recovery durations, Speed scaling and anti-stall rules remain open (F017 spike, F018–F019) and need owner approval.
- D018 (2026-11-26) — owner approved the execution order in ROADMAP.md and continuous work within it. Routine engineering merges when gates pass; gameplay changes wait for owner playtest.
- D017 (raised 2026-11-26; owner accepted the overall approach 2026-11-26) — release process. Recommendation: deliberate releases. Owner runs `scripts/release.sh X.Y.Z` (or a manual GitHub trigger), which builds `make release`, produces a `.bps` patch against the owner's own Emerald dump, tags `vX.Y.Z` and publishes a GitHub Release with patch and changelog. Not on every merge. The base ROM never leaves the owner's machine, so patch generation runs locally, not in public CI. Semantic versions tied to milestones (0.1.0 at F006).
- D019 (2026-11-26) — owner: dev checkpoints (F007b) as data files, loaded from the debug menu. Initial set: start of game before choosing a starter (intro done); after the starter and receiving Poké Balls; before each of the 8 gyms with a team ready for that gym (composition, moves, levels, items, money). Owner toggles gyms as beaten with the existing debug Flags menu. Scheduled right after F007.
- D020 (2026-11-26) — CI: script-only and project Python changes take the quick check path (syntax and unit tests); cancelled, superseded runs no longer report a failure.
- D021 (2026-11-26) — owner allows Claude to create and push branches named `feature/F0xx-short-name`. Tooling and dev-only features keep merging to `main` once CI passes. Gameplay features that need owner sign-off are stacked: each branches from the previous feature's branch while awaiting review; on approval they are merged to `main` in order with merge commits; requested changes are fixed on the earliest affected branch and merged forward.
- D022 (2026-11-26) — Battle Lab scenarios stay out of save memory entirely (owner rejected using the Recorded Battle sector, option A, and the export-code-only option B). Scenarios are text files in the repository (`lab/scenarios/*.json`); `scripts/play.sh --lab` / `--scenario ID` writes them into a reserved, dev-only data block of a separate Lab ROM copy (`build/pokemon-ascension-lab.gba`, with its own `.sav`), and the Lab reads that block at start. Release builds contain no block. Saving a Lab-made setup back to a file is a later, separate step.
- D023 (2026-11-26) — Combat model D, the "stamina timeline" (owner design; refines D016):
  - **One energy bar** replaces HP and PP. Max energy comes from species, level and evolution, like max HP today; damage drains it, and 0 energy means fainted.
  - **Moves cost energy**: light moves are cheap, powerhouse moves expensive, and recovery and Protect-type moves are free. A Pokémon's own moves never take it below 1 energy.
  - **Exhausted** is a new status at low energy (about 25% or less, whatever the cause). The Pokémon is slower, weaker, less accurate and easier to hit, and its heaviest moves are locked.
  - **Protect-type moves** keep upstream's consecutive-use failure (success 1/3, 1/9, …), and energy does not regenerate while protecting.
  - **Timeline turn order**: faster Pokémon act more often.
  - **Boost**: press R on a move to choose Speed, Power or Both for extra energy, with the cost previewed on the bar.
  - **Recovery**: energy regenerates slowly in battle. Between battles it returns while walking, through items, and fully at Pokémon Centers. A fainted Pokémon recovers more slowly and wakes still Exhausted.
  - **AI**: trainer AI is smarter than wild AI (upstream already works this way).
  - **Pace**: about 4–6 actions per Pokémon in normal battles; bosses run longer, and "tire them out, then strike" is a real tactic.
  - Exact numbers are tuned in the Battle Lab. The F017 spike prototypes the model Lab-only before F018–F019.
- D024 (2026-11-27): Owner refinements to D023 after two Lab playtests, with the spike prototype still being refined (go/no-go deferred).
  - **Opening round:** everyone picks a move before anything happens; after that, the timeline. A replacement for a fainted Pokémon may act straight away.
  - **Exhausted:** Speed ×0.25, with a clear badge and a visual change to the Pokémon.
  - **Longer battles:** option c (more energy, less damage, lower costs), tuned in the Lab.
  - **Explanations:** battle messages say why something happened (a Boost was used; the Pokémon is faster and acts again; it is Exhausted).
  - **In Stamina (one bar):** healing stays free for now, and the Exhausted death spiral stays. Future ideas for healing: it reduces Speed, it is less effective, or it fails more on repeated use.
  - **Dual bars, to be tested as the likely direction:** separate health and energy bars. Damage takes health (0 = fainted); moves spend energy. Lost health caps energy capacity (a hard hit saps stamina, like a boxer's). Healing costs energy and restores health, so spamming it exhausts the Pokémon. Built as a third Lab combat mode, "Dual bars".
- D025 (2026-11-27): Health and energy are separate. Owner, after playtesting Dual bars: "Energy and Health definitely need separating." Dual bars is the model F018–F019 build on.
  - **Energy gets its own bar in the healthbox.** Reusing the EXP bar is only a prototype shortcut; the real version keeps the EXP bar for experience.
  - **Exhausted is announced** with a message.
  - **Regen is shown subtly.** The prototype's whole-HUD green flash was dropped as distracting.
  - **Benched Pokémon recover energy, but only up to their health cap,** so the cap can be felt and switching has a purpose.
- D026 (2026-11-27): F017 go/no-go is **go**, so we stay on the GBA engine. The owner prefers the Dual-bars approach with a separate energy bar for every battler, and asked to skip the last spike playtest and "implement the rest of the battle overhaul". The owner will test and propose improvements and balancing once it is all there.
  - Work continues in the approved roadmap order: F005c → F014 → F015 → F016 → F018 → F019 → F020 → F021.
  - Branches stack (D021), and subjective gameplay features wait for the owner's combined playtest before they merge.
  - Lab-only spike code merges to main as dev tooling.
- D027 (2026-11-27): F015 move library (owner answers).
  1. **Talent trees:** generated automatically from each evolution line's level-up moves, and the owner can change any line by hand afterwards (data the owner can edit, not code).
  2. **No "custom" move slots.** Taught moves (TMs, tutors, eggs) fit into the talent tree:
     - If the Pokémon would also learn the move naturally, the TM moves it straight to that point in its tree.
     - If it has already grown past that point, the TM can't be used.
     - If the move isn't in the Pokémon's own tree, teaching it puts the Pokémon onto the tree branch containing that move, and it grows along that branch from there.
  3. **F005c happens only when the save space is needed,** not before; until then it is lower value.

To be raised at F015 (not decided): how to recover save space for an expanded move library — see SAVE_COMPATIBILITY.md options S1–S5.

Open: timeline wait/active, energy/cooldown formulas, reaction ordering, move tree replacement/retention, type immunity override rules, XP timing, save migration and other GAME_DESIGN.md items. Assign numbered decision IDs as needed, recording date, options, recommendation, owner response and implications. No presumed approval.
- D028 (2026-11-28): F020 queueing (owner answers).
  1. **Queue length: up to 2.** You can line up this action and the next; each runs when your Pokémon's turn comes, without the menu.
  2. **Automatic cancel** (back to the menu) when: the target fainted or left; your Pokémon became Exhausted; it lost 25% or more of its health since you queued; or it got a status condition.
  3. **Manual intervention: B clears the queue** while actions resolve. You choose again at your Pokémon's next turn; no jump on the timeline (reacting out of turn is F022).
  4. **Cancelling is free.** Energy is paid only when an action runs.
- D029 (2026-11-28): **Merge the overhaul before the playtest.** Owner: "Merge once PR is good. I'll play later. Continue with the next step."
  - The stacked F014–F021 branches merge to `main` once review and CI pass, ahead of the combined playtest (D026). This waives, for this stack only, the rule that subjective features wait for owner acceptance.
  - It is safe for players: the overhaul runs only in dev builds and the Lab (`ASCENSION_MOVE_LIST`, `ASCENSION_COMBAT`). Release builds play as 0.2.0.
  - Playtest feedback becomes follow-up fixes on `main`. 0.4.0 is tagged only after the playtest.
- D030 (2026-11-28): F022 reactions (owner answers).
  1. **Setup: a guard stance as your action.** On your turn you pick a move to guard with instead of attacking. It fires automatically if a matching attack comes before your next turn, so you still have to predict an offensive move. An out-of-turn prompt at certain times may come later.
  2. **Which moves: rule-based.** Any damaging move can guard; how well follows simple rules, not a hand-made list.
  3. **Effect: cuts damage, and in some cases offers a counter.** The counter is offered as a prompt.
  4. **Cost: energy only if the guard fires.** Setting it uses your turn.
- D031 (2026-11-28): F023 traps and delayed actions (owner answers).
  1. **Laying a trap is your action**, chosen like Guard (R cycles on to Trap). The owner adds that traps should be **laid secretly**, maybe **alongside another move** (the foe isn't told a trap is down).
  2. **Triggers:** all four are allowed. The foe switches in; the foe attacks; the foe uses a status or healing move; or a time on the timeline (a delayed action, like Future Sight).
  3. **Cost: energy when laid**, so a trap that never fires is wasted energy.
  4. **Limits: one active trap per side for now.** It stays until it triggers; switching or time doesn't clear it. Trap stacking may be a future strategy.
  5. **Counterplay:** the owner notes "Pokémon probably should have a defense or counter to traps". The owner chose **all four** options in the F023 spec:
     - disarm moves (Rapid Spin, Defog, Court Change, Tidy Up)
     - sensing abilities
     - Guard halves a sprung trap
     - the timeline tell
     Later, some moves may also get special effects against traps, "such as breaking through an offensive trap".
  6. **Alongside another move: light moves only.** A move of power 60 or less is used now and laid as the trap, at +50% cost. Heavier moves can only be laid.
- D032 (2026-11-28): F024 tactical switching (owner answers).
  1. **Switch-in readiness, not an automatic intercept.** "The game already supports swapping out a Pokémon to take a hit. I want this to allow more than that." When you switch, you choose what the incoming Pokémon enters with:
     - just switching
     - a **guard** with one of its moves (F022 rules)
     - a **counter ready** with one of its moves
  2. **Counter ready fires automatically.** If the newcomer is hit by an opposing damaging move before its next turn, the chosen move becomes its next action, first on the timeline, with no prompt.
  3. **Switch-in abilities still trigger** (e.g. Intimidate lowers the attacker's power before the hit).
  4. **The switch costs time as now, plus energy:** the **outgoing** Pokémon pays 10% of its max energy, "like a retreat cost in the TCG". This is the anti-spam rule. A guard or counter pays its move's energy only when it fires.
  5. **Pivots are free.** After U-turn, Volt Switch or Flip Turn, the incoming Pokémon joins at once: no half-step delay and no retreat cost.
  6. **No announcement on switch-in** (owner, after reading the spec): "it should happen quickly anyway". Instead, a follow-on message when it pays off, e.g. "Aggron defended against the attack!".
- D033 (2026-11-28): F025 elemental rules, the Wet slice (owner answers).
  1. **Becoming Wet:**
     - being hit by a damaging Water move
     - rain: every Pokémon on the field is Wet while it rains
     - Water status moves (Soak, Aqua Ring, Water Sport and the like)
     Water-types are not permanently Wet.
  2. **Wet and Electric:** a Wet Ground-type loses its Electric immunity and takes neutral damage. Any other Wet Pokémon takes Electric damage ×1.5.
  3. **Duration:** 2 beats on the timeline, or until dried early: a Fire move hits it, the sun comes out, or it switches out. Rain keeps it Wet while the rain lasts.
  4. **Scope:** a data-driven rule table (condition, how it is applied, what it changes, how long, what clears it). Only Wet is shipped now; later rules are data, not code.
  5. **Showing it** (owner, after the spec): "Use a blue tint for a wet Pokémon. Or if you can show an animated drip, that would be better." Built as an animated drip: two blue droplets fall past a Wet Pokémon.
- D034 (2026-11-28): F026 battle pacing and anti-sweep (owner answers).
  1. **No one-hit-KO rule.** Survivability comes from "actual attacks and health scaling": Pokémon have higher health relative to attack power. Guards, switch-ins and counters raise it further. If testing shows it isn't enough, scale the values more.
     - Over-levelled attackers (a Lv 100 Charizard's Overheat on a Lv 1 Caterpie) and deliberate setups (moves, status, traps) can still one-shot. "It just takes more effort and greatly reduces the chance for someone to simply sweep a full team with one move."
  2. **No extra anti-sweep rule. No level-gap softening.**
  3. **No pacing scales by battle type.** Wild battles end up quicker naturally: same or lower levels, a less smart AI. A strong player can train in areas with stronger wild Pokémon and level faster.
  - Built as one damage dial for every campaign battle: `ASCENSION_DAMAGE_SCALE`, 50%. This replaces wild 75% and trainers 50%.
- D035 (2026-11-28): **0.5.0 merges to main before the playtest.** Owner: "Let me know when 0.5.0 work is done and merged to main. I'll do a play test then. We'll cover off any tweaks before I run the release."
  - The reactive-combat stack (F022–F026) merges to `main` once review and CI pass. The owner then playtests, tweaks follow on `main`, and the owner runs the release.
- D036 (2026-11-29): 0.5.0 playtest (owner feedback and answers).
  1. **Battle command menu.** BATTLE opens an FF-style action list (Attack / Guard / Trap / Counter / Support). Picking one opens a large move list over the bottom of the screen, with only the moves usable for that action and the action's name as a header. This replaces the 4-slot panel, its page arrow and the R cycle.
  2. **Boost** is set per move in the big list: LEFT/RIGHT toggles Normal / Speed+ / Power+ / Both, with the cost shown on the row.
  3. **Guard, Trap and Counter moves are hand-crafted:** an editable data table of per-move flags, not rules. It starts from a starter list; the owner will go through every move in order later. (Gen 1–9 has about 870 moves.)
  4. **Damage:** "even a 4x move still shouldn't one shot… moves in general shouldn't damage as much". Setups (e.g. +5 Bulk Up and a Power-boosted Cross Chop) may still one-shot. No cap on specific moves, and ×4 stays. To be tuned with the overall damage scale.
  5. **Side effects when blocked or dodged:** effects on the user still happen (stat drops on itself, recoil when some moves miss). Effects on the target don't (e.g. Poison Sting's poison).
  6. **Talent trees** move to the field Pokémon summary: a tree view with branches shown and future moves hidden. Bigger trees that let players shape a Pokémon's role: consider at F027/F028.
  7. **Bugs found:**
     - EN bars vanish during stat animations.
     - The GUARD IN / COUNTER IN move picker can't be cancelled.
     - After a switch-in, the menu returns before the opponent acts.
     - Machamp loops on Bulk Up and skips turns.
     - The retreat cost isn't noticeable.
     - The drip stays after fainting.
     - The support page isn't obvious.
     - The AI never laid a trap.
- D037 (2026-11-29): **A visual talent tree screen** (0.6.0 per D038) (owner, with reference shots: a game skill tree and the Classic WoW talent grid).
  1. **Timing:** after 0.5.0. The re-test and release go ahead. The summary's text view (A, then SELECT on the battle moves page) is the stopgap until then.
  2. **Layout:** a WoW-style grid. Level tiers run down the screen and branches sit side by side in columns, with arrows between nodes. Each node is a move in its type colour. The cursor shows the details, and the grid scrolls vertically when the tree is tall.
  3. **Future nodes:** locked, showing "???", the unlock level and a lock icon. The branch shape is visible but the move is not.
  - Scope: part of F028 (branching move evolution interface). Its spec comes first; the order against F027 will be proposed after 0.5.0.
- D038 (2026-11-29): **0.5.0 finishes as a dev milestone; talents and progression are 0.6.0.** Owner: "Don't do any more talent work yet. Get the rest of 0.5.0 then do the full talent tree and progression in 0.6.0."
  1. No more talent work in 0.5.0. The visual talent tree (D037) and the full talent progression (F027–F031) are 0.6.0.
  2. **The 0.5.0 release stays dev-only**, as 0.2.0 did. The combat overhaul (`ASCENSION_COMBAT`, `ASCENSION_MOVE_LIST`) stays off in release builds, so the published patch plays like 0.1.0, with notes for the dev features. Players get the overhaul in 0.6.0.
  3. The save migration (old Pokéblock and ribbon fields read as talent data, F015) is done in 0.6.0, before the overhaul is turned on for players.
  - Owner, later the same day: "Crack on and merge and I'll play test again when 0.6.0 is ready." The re-test of the D036 fixes (dashboard a017) is folded into the 0.6.0 playtest. Running the dev-only 0.5.0 release is the owner's call; it is not blocking. Work moves on to 0.6.0 (F027–F031), spec first.
- D039 (2026-11-29): **0.6.0 talent progression: everything evolves through play style** (owner answers).
  1. **Growth:** move mastery (using moves) plus levels. No talent points to spend.
  2. **Nodes:** moves and abilities. Some moves upgrade, others unlock. Abilities work the same way, but a Pokémon only ever has its latest ability. Stats still grow per level, tilted by the role archetype.
  3. **Three roles:** Assault (attack, offence), Defence, and Tactics (support). The player steers which branches a Pokémon follows through how it battles. It can master one role or blend all three: "Sort of like how the player can control EVs now, but more visible."
  4. **No respec** for now; revisit later.
  - Follow-ups (owner picked the recommended option each time):
    5. **EVs are replaced** by role affinity, stored in their place along with move-mastery pips. Vitamins and EV items get reworked later.
    6. **Affinity comes from battle actions.** ATTACK builds Assault; GUARD, COUNTER and GUARD IN / COUNTER IN build Defence; TRAP and SUPPORT build Tactics. A capped total forces specialist-or-blend.
    7. **Play style picks the path.** At an upgrade point the move follows the leading role, and the tree screen shows the lean.
    8. **Trees are generated, then hand-tuned.** The tool sorts each species' moves and abilities into the three roles.
  - **The goal** (owner): "2 players starting with a charmander can still end up with very different pkmn at the end. Especially when introducing new forms, evos, and megas." So role affinity is also the input for F029–F031: forms, evolution branches and Megas can be gated by the role mix (e.g. which Mega a Charizard takes). Trees must be deep enough per species that the three roles end up clearly different.
- D040 (2026-11-29): **Re-test of the D036 fixes** (owner feedback).
  - **Bugs, fixed on main:**
    - The EN bar didn't appear as Pokémon entered battle.
    - The command menu's rows overlapped vertically.
    - The L move info rendered wrongly.
    - Two Water moves dried the target, then soaked it again.
    - A trap didn't trigger on the hit, and later "triggered" when the player used the move.
    - Soak's drip showed before its animation finished.
  - **Timeline:** "Snorlax showing as faster than Machamp". The order matched the clock: in the reproduction, Body Slam had paralysed Machamp (half Speed), and Cross Chop is a heavy move with a longer recovery. No change; explained to the owner.
  - **Talent tree screen** (F028): "either a separate menu item next to SUMMARY in the list of items when selecting a Pokemon from the party menu or in the box, or when you go into SUMMARY displayed as a 5th page (probably the first idea)". Built as a separate TALENTS item next to SUMMARY in the party menu and the PC.
- D041 (2026-11-29): **0.6.0 evolution (F029–F031)** (owner answers, dashboard a019).
  1. **Mid-battle evolution:** right after the level-up message, the Pokémon evolves on the spot (short animation), keeping its HP and energy percentages. B cancels, as now.
  2. **Experience:** as now, on a knockout.
  3. **Contextual triggers:** both role milestones and clutch triggers. Clutch triggers must be expandable, "such as surviving on 1HP then knocking out the opponent's pokemon, maybe with the counter mechanism".
  4. **Megas:** a Mega Stone unlocks the Mega at level 50+. "Mega stones act like elemental stones": used from the bag on the Pokémon. Where there are two forms (Charizard X or Y), the role mix picks. The Mega is permanent outside battle and closes that Pokémon's other branches.
  5. **Alternate evolutions:** keep upstream's methods for now, unless a species has varieties. "These should match anime lore, but new evos may have different approaches."
- D042 (2026-11-30): **0.6.0 playtest, round 1** (owner feedback; fixed on `feature/F027-role-progression`, PR #34).
  - **Bugs fixed:**
    - The EN bar vanished when a Pokémon fainted. It now follows its healthbox until the box slides away.
    - A Pokémon was "sapped by the blow" on switch-in, or when you switched, without being hit. The message now needs a real loss of health.
    - Element messages for a Pokémon that had already left the field. They are now dropped.
    - Wet in the campaign: Water Gun showed drops, then said "dried off" without ever saying "is soaked". Elements now last for the holder's own next actions (Wet: 2) instead of clock beats, so a slow Pokémon stays wet. A wild Pokémon is now "The wild X".
    - Checkpoint Pokémon disobeyed. Gen 8+ obedience compares the *met* level to the badges, and they were met at their current level; they are now met at Lv 5.
    - Gym 1 Taillow (Lv 13) had not unlocked its Lv 13 Assault move. Checkpoint teams had no affinity or mastery; they now grow as if played to their level.
  - **Explained, no change yet:** in LAB-016, Machop's Revenge knocks out each Zigzagoon, but Revenge is a slow move and Machop is slow. Each new Zigzagoon comes in and acts straight away (several Baby-Doll Eyes) before Machop's next turn. Proposal (owner's call): a Pokémon sent in after a faint waits a short beat before it can act.
  - **Design changes (owner):**
    1. "Remove the clutch evos to evolve early." The clutch knockout trigger is removed; the role milestone stays.
    2. Megas: "Remove the lv50 requirement on mega evos, the stone is enough. Change this to requiring the pokemon to be holding the stone when levelling up, that triggers the evo and consumes the stone." This supersedes D041-4's bag use and Lv 50. It works after battle, by Rare Candy and mid-battle; the role mix still picks between two Megas.
    3. TALENTS:
       - Locked nodes show just "???"; the level stays in the details box.
       - Tier labels drop the role numbers.
       - Nodes are in level order.
       - There is padding above the dividers.
       - A redesign that shows each move's line (Ember → Flamethrower) is to be mocked up by the owner from a written prompt (`docs/design/TALENTS_MOCKUP_PROMPT.md`).
  - **Test aids:**
    - A Lab rule, Growth: Fresh / By level. "By level" grows both teams as if played to their levels; opponents get the campaign's growth.
    - LAB-017 "Grown by level" (Lv 30 teams).
    - Owner: opponent progression is otherwise checked in a full play-through.
- D043 (2026-11-30): **0.6.0 accepted for main** (owner, after D042).
  1. **No switch-in delay after a faint:** "No". A Pokémon sent in after a faint can act at once, as now (the LAB-016 Baby-Doll Eyes chain stays).
  2. **The role-milestone early evolution is removed:** "Also remove the role 100 early evo." With the clutch trigger gone (D042), F030 has no triggers left and is retired. Level evolutions (F029) and held-stone Megas (F031) stay.
  3. **Merge:** "Continue with the rest - get merging into main, then I'll build the release, once all issues resolved." PR #34 merges to main once CI is green; the owner builds the 0.6.0 release from main.
- D044 (2026-11-30): **0.7.0 starts with the TALENTS redesign and a summary moves page** (owner, with mockup B "Horizontal rows").
  1. **TALENTS:**
     - Build mockup B: one row per move line in role sections, with reached / next / locked / not-taken nodes, forks and ability diamonds.
     - The "▶" cursor sits to the left of each node and moves up, down, left and right. When it reaches a bound with more beyond, the panel scrolls that way.
     - Flashing left/right (and up/down) arrows show there is more, "similar to how the flashing down arrow in the dialogue denotes there's more to come".
     - Full move names, no abbreviations.
  2. **Summary moves page:** shows the full battle move list, selectable to view, with no reordering. It is grouped by the **3 roles** "for now". The battle-menu groups are different from roles: "A tactical move could theoretically still be an ATTACK. Similarly, an Assault move could appear under both ATTACK and COUNTER."
  3. **Order:** both come before F032, as part of 0.7.0. The owner builds the 0.6.0 release from main now.
  4. **Dashboard:** keep it current at every step (owner: "it keeps becoming outdated").
- D045 (2026-11-30): **No move relearner in the summary for talent-tree Pokémon** (owner: "Just noticed a relearn feature in the pokemon summary moves page. This isn't needed anymore"). Their moves come from the talent tree, so the summary's START RELEARN prompt and button are off for them. Classic mode is unchanged. Done in F028b (PR #36).
- D046 (2026-11-30): **F032 campaign balance** (owner answers, dashboard a023).
  1. **Difficulty:** "Whatever the game currently is. If possible to allow the player to choose difficulty." Today's game is Normal. Easy and Hard are added as a player choice: a Difficulty row in the Options menu, changeable at any time, with Normal as the default.
     - The difficulty adjusts opponents' levels, role growth and AI (numbers in the F032 spec, to tune at playtest).
     - It is stored in its own variable, `VAR_ASCENSION_DIFFICULTY`, where 0 means Normal. That way older saves play as today's game; upstream's `B_VAR_DIFFICULTY` reads 0 as Easy.
  2. **Wild levels:** "like now but scale a little so they are relative to the player's progression. Not so extreme that the player can't do a new team, but not so weak that areas become annoying to go back through."
     - Wild Pokémon stay at their route's levels until the party outgrows them.
     - Then they rise by half the gap to the party's **median** level, up to +10.
     - They never go down. A fresh low-level team keeps the vanilla levels.
  3. **Rematches:** the VS Seeker, with rematch teams scaling with badges (upstream's rematch tiers).
  4. **Gym leader roles:** as proposed.

     | Leader | Role |
     | --- | --- |
     | Roxanne | Defence |
     | Brawly | Assault |
     | Wattson | Tactics |
     | Flannery | Assault |
     | Norman | Balanced |
     | Winona | Tactics |
     | Tate & Liza | Defence |
     | Juan | Tactics |
- D047 (2026-11-30): **Tate & Liza are a yin and yang** (owner: "more of a Ying Yang - so average is balanced but they use a blend of some assault and some defence"). This replaces D046-4's Defence for the twins.
  - Their Pokémon lean Assault and Defence in turn: slots 0 and 3 lean Assault (Solrock, Tate's sun, among them), and slots 1 and 2 lean Defence (Lunatone, Liza's moon).
  - So each pair sent out in the double battle has one of each, and the team is half and half, with a little Tactics.
- D048 (2026-11-30): **Effects on a Pokémon count its own actions** (owner: "Go with recommended", dashboard a025).
  - Taunt, Torment, Encore, Disable, Heal Block, Embargo, Magnet Rise, Telekinesis, Yawn and Leech Seed tick at the end of a round only for a Pokémon that acted in it, like Wet (D042).
  - Sleep and confusion already count the Pokémon's own move attempts (upstream).
  - Field effects (weather, screens, terrain, rooms) and damage over time (poison, burn, binding) keep the clock beat (F018).
- D049 (2026-11-30): **F033 direction** (owner: "Go with recommended", dashboard a026).
  1. Short in-story tips, shown once each, with a Tips ON/OFF option.
  2. Boss battles: a signature tactic per leader, plus an ace comeback (one line, and a stat surge or energy refill once).
  3. Pacing: a player who doesn't grind reaches each gym with that tier's talent nodes open in their main role.
- D050 (2026-11-30): **Economy items** (owner: "1. a 2. a", dashboard a029). Built in F034b.
  1. Each vitamin adds 10 role affinity (Protein and Calcium: Assault; HP Up, Iron and Zinc: Defense; Carbos: Tactics), within the usual caps. Each EV berry takes 10 from its role, as a way to reshape a Pokémon.
  2. PP Up raises the Pokémon's maximum energy by 5% (up to three times); PP Max raises it by 15% at once.
- D051 (2026-11-30): **0.7.0 feedback** (owner, after playing the TALENTS and summary screens). Built in F028c and F037.
  1. **Spelling:** American "Defense" in the game and the tree data (identifiers in code stay as they are).
  2. **TALENTS:**
     - make the requirements (level, role, mastery) clear;
     - the next node shows "???", like later ones;
     - more vertical padding around each role section and under its heading;
     - nodes coloured by move type, with a green tick when learned;
     - make it obvious that a row continues off screen (the arrow into the next box is hidden today);
     - columns roughly follow level, with a ghost node marking where a late move's line starts (e.g. Taillow's Air Slash), abilities too;
     - a fork's options merge back into a shared later move (Mudkip: Protect or Supersonic, then Screech).
  3. **Header:** "Leaning" shows the leading role's name in its colour, and one bar split by colour in proportion to the three roles replaces the per-role headers and values. The Pokémon's animated icon sits by its name, as in the party menu.
  4. **Summary:** the contest moves page is removed.
  5. **Debug tools:** an easier way to give items (type to search, e.g. Rare Candy), and a "give mega" kit: a list of only the Pokémon that Mega Evolve, which builds the Pokémon (stats and moves) and gives its Mega Stone.
- D052 (2026-12-01): **Protect lasts until its user's next action** (owner: "Go with a", dashboard a032). Built in F034d.
  - Found by the Hard regression: Protect-type moves lasted only their own round, and most timeline rounds have one Pokémon acting, so outside the opening round and ties Protect blocked nothing.
  - Protect, Detect and the other protect moves, and Endure, now hold until the user acts again. They stay free, keep the consecutive-use failure chance (1/3, 1/9, …), and still stop energy regeneration in the round they're used.
  - The AI doesn't Protect when it would act again before any foe could attack.
- D053 (2026-12-01): **Order after 0.8.0** (owner). Release 0.8.0 (the F034 milestone; the release command goes on the dashboard for the owner). Then F038: changes to the start of the game so it grips the player sooner. Then F035: deep lore and discovery throughout, which the owner is starting to think about now.
- D054 (2026-12-01): **F038 a gripping opening** (owner: "a for all", dashboard a033). 1a a short playable prologue before the truck, ending on an unexplained hook; 2a trim the vanilla opening (clock set automatically, no upstairs trip, Mom in one line, rival visit optional, Birch in under a minute); 3a keep Birch's bag, each ball says its starter's leading role; 4a cut backtracking on the road to Roxanne (Dad met on the way, shorter Wally tutorial, rival on the road ahead) plus one early trainer who uses GUARD, COUNTER or TRAP; 5a a neutral placeholder prologue (an unnamed legendary silhouette) that the owner replaces when the lore is ready.
  - Lore direction (owner, same message): something discoverable straight away and throughout the journey, not all gated behind the post-game. The owner is writing the lore now; F038's prologue and early hook leave room for it.
- D055 (2026-12-01): **Starter questions** (owner correction to D054-3a). In the intro, Birch asks three questions that never ask what the player wants: a storm (role), a map (stat) and a sound (region). The answers pick which starters are in his bag, from Gens 1–9 (one region's trio or a mix), but always one Grass, one Fire and one Water. The chosen starter leans only slightly to the storm answer's role (+10 affinity, giving slight move variation through the talent forks), and normal play reshapes it.
- D056 (2026-12-01): **Ascension's mythology** (owner, written with ChatGPT; reviewed in the lore session). The reference documents are in `docs/design/ascension-lore/`: [World Bible](design/ascension-lore/WORLD_BIBLE.md) (writer-only truth), [Canon Reference](design/ascension-lore/CANON_REFERENCE.md), [Adventure Design](design/ascension-lore/ADVENTURE_DESIGN.md) and [Asset Register](design/ascension-lore/ASSET_REGISTER.md). This log, the roadmap and the feature specs are the authority; `CLAUDE_HANDOFF.md` and `IMPLEMENTATION_BRIEF.md` are kept as the original input.
  1. **Canon first.** Emerald's major events stay (Aqua and Magma, the weather crisis, Rayquaza, the League). A parallel, optional mythology starts from the beginning, with no lore grind and no post-League gate. Hoenn is an altered timeline with leakage from other worlds, dimensions and timelines. Events from later games appear only as marked echoes or alternate histories.
  2. **True Ascension:** theoretically open to any Pokémon or human. It transcends time, space, dimensions and mortality. It needs fixed pathways plus an unknown final requirement. Whether anyone achieves it in this game stays open.
  3. **Arceus** is this reality's embodiment of a portion of a greater power, and is not omniscient. Giratina tried to take its power and was banished; the knowledge was suppressed, and fragments survive. Primordial giants may include Regigigas, Groudon and Kyogre. Exact identities and order are not final.
  4. **Factions:** several overlapping factions (the Convergence, working name), independent seekers, legendary agendas, Giratina's continuing ambitions and a greater outside threat. Each Team may be affiliated, infiltrated, manipulated, defected, monitored or opposed; their canonical motives stay. **Birch is not a member.** The player can be a catalyst without causing everything.
  5. Build content in the order the player meets it, in small runnable slices. The World Bible is a reference for consistency, not a build list.
  6. Existing combat, role, economy and difficulty systems stay unless a change is specifically approved.
- D057 (2026-12-01): **The opening: montage and truck** (owner, lore review). Supersedes D054-1a and 5a (the playable prologue and its placeholder) and the "no truck ride" part of D054-2a. The other trims, D055 and F038c stay.
  1. Order: Birch's introduction and his three questions → a short **non-interactive montage** → a **brief truck ride** (the original truck interior; "a nice transition from cinematic sequences to gameplay") → stepping off in Littleroot as now.
  2. The montage is scripted on overworld maps: sprites, movement, field and palette effects, sound, minimal text. Its battle beat is an animated overworld scene, not a real battle ("an overworld scripted and animated battle might look better"), so it can't touch the party, the Pokédex or the save.
  3. A playable prologue is left for now.
  4. The montage adds time before the first battle; the owner accepts that. It is skippable (START).
  5. Every montage scene has an eventual explanation (Adventure Design M01–M05).
- D058 (2026-12-01): **Early lore slice** (owner, lore review). Birch's research, a travelling scholar, Oldale's real footprints, a Route 101/102 woodland shrine and first relic, an anomalous encounter and a legendary trail are seeded before Gym 1 (Adventure Design E01–E07). A Convergence visitor appears between Gyms 1 and 2; a significant legendary payoff comes around Gyms 3–4, not necessarily badge-gated. Proposed concrete content (species, puzzle, names) still needs owner approval in each spec.
  - **Obedience** for an early high-level legendary (Gen 8+ rules compare met level with badges): depends on the legendary; left open.
  - **Oldale footprints man (E03)**, options from the owner, to choose in the F035a spec: (a) as in the original, with its trigger; (b) he blocks the path until you speak to him, then says he's finished and moves; speak again and he tells you what he found; (c) he is never in the way, and speaking to him gives the mystery hint.
- D059 (2026-12-01): **Temporary and stabilised Megas** (owner, lore review). Replaces D042-2 for the player's Pokémon; the D042 permanent Megas players already have stay permanent.
  1. Your Pokémon can Mega Evolve **temporarily in battle**, as in the original games: holding its Mega Stone, once per battle, reverting after the battle.
  2. A successful Mega Evolution in battle **attunes** that individual Pokémon to that form (not the species). Selecting it, equipping a stone or a Battle Lab battle never attunes.
  3. Once attuned, a **level-up while holding the matching stone** Mega Evolves it permanently, as now: the stone is used up, Rare Candy counts and B cancels, like any evolution. It happens at the first level-up after the battle in which it Mega Evolved, not in that battle.
  4. **The stone picks the form** for Charizard and Mewtwo (X or Y), for the temporary and the permanent Mega; this replaces "the leading role picks" from D042. Attunement records the form actually reached.
  5. A **Lv 100** attuned Pokémon stabilises at the end of the battle in which it Mega Evolved.
  6. In older saves, a Pokémon holding a stone but never attuned no longer Mega Evolves on a level-up.
  7. **Key Stone:** in ORAS, Steven gives the Mega Bracelet on Southern Island after the Feather Badge (Gym 6), once Latios or Latias joins. Where Ascension gives it is decided in the F039 spec.
- D060 (2026-12-01): **Order after the lore review** (owner: "get the above reconciled, and the intro montage + truck done, and all the intro speed ups for a v1. The rest will then follow as iterations"). F038d montage and truck completes the opening v1 (F038a–c are merged). Then F038c-2 (early tactics trainer), F035a–c (the early lore slice, in the order the player meets it) and F039 (Megas, before the first Key Stone or Mega Stone is placed in the campaign).
- D061 (2026-12-01): **Battle length by tier** (owner, answering a036 with a different direction). "I don't want damage mods, unless it's fine tuning damage across the game as a whole."
  1. **No damage modifiers by stage or level.** The only damage dial is one setting for the whole game.
  2. **Early battles:** at the start of the game a battle should take **at most 4–5 moves per side**, even when just using a move like Tackle.
  3. **Tiers:** ordinary trainers are harder and can take more damage than wild Pokémon; gym leaders more again; boss battles have much stronger AI and much more HP, so they "take real skill and perseverance".
  - a036's options (a)–(d) are withdrawn. To be specified and measured in F040 (battle length tiers) before any change.
- D062 (2026-12-01): **Oldale footprints man: option c** (owner, D058). He is never in the way. Talking to him is optional and gives the mystery hint (Adventure Design E03). Built in F035a.
- D063 (2026-12-01): **F040 battle length tiers** (owner: "1. A 2. A 3. A and B for now… 4. A – scale throughout the game… Think: Final Fantasy").
  1. **Damage:** one setting for the whole game, **67%** (was 25%).
  2. **Opponent HP:** wild ×1, trainers ×1.5, gym tier ×2.5, bosses ×3.5 (difficulty scales the tiers).
  3. **Tiers:**
     - Gym tier: gym leaders and Team admins.
     - Bosses: Maxie, Archie, the Elite Four, the Champion, and rival battles.
     - Optional **super bosses**, legendaries included, are added later as their own tier.
  4. **AI scales through the game:** trainers, then gyms, then bosses; the Elite Four have strong AI and strong teams; optional super bosses are the strongest.
- D068 (2026-12-02): **Battle length: levels and boss HP layers, not HP multipliers** (owner, answering a044; replaces D063-2 and D063-3's HP tiers). "Base stats should remain the same as in the original game, but trainer and gym levels should be increased. I don't want to artificially adjust damage or HP of any Pokemon based on the type of battle they're in. Maybe in gym and boss battles, actually, their Pokemon should have significantly more HP – like in Kingdom Hearts where bosses have multiple layers of HP… presented as different colours, layered on one another in the health bar, with the top most layer always coming down first."
  1. Ordinary trainers: higher levels; no HP or damage change.
  2. Gym leaders and bosses: **HP layers**. Each layer is one full bar of the Pokémon's own HP. The bar shows the layers stacked in colours, and the top layer always comes down first.
  3. The damage setting for the whole game (D063-1, 67%) and the AI tiers (D063-4) stay. No HP change for the player's Pokémon (a044 option (a) is not taken).
  4. The level increase and the number of layers per tier are proposals, tuned by regression and playtest (F040 spec).
- D069 (2026-12-02): **Route 101 woodland on hold** (owner, a041: "block it off for now"). The woodland map stays on its branch, unmerged. Route 101's west gaps stay dead ends. The owner generates ideas for the relic, shrine and puzzle with ChatGPT (prompt in `docs/design/ascension-lore/IDEA_PROMPTS.md`).
- D070 (2026-12-02): **The impossible encounter: ideas first** (owner, a042). A separate ChatGPT prompt (same file); F035c waits for the owner's choice.
- D071 (2026-12-02): **Key Stone: the ORAS story segment, without Latios/Latias** (owner, a043). In ORAS, Steven gives the starter's Mega Stone on Route 120, and the Mega Bracelet on Southern Island once Latios or Latias joins. Ascension combines them in Emerald's existing Route 120 scene after the Feather Badge (Gym 6): after the Kecleon and the Devon Scope, Steven gives the **Key Stone** and, where the player's starter line can Mega Evolve, its **Mega Stone**. No Eon Ticket, Southern Island or Latios/Latias needed. Built with F039 (D059).
- D072 (2026-12-02): **F040 numbers and follow-ups** (owner).
  1. **Trainer levels by difficulty:** Easy no change, Normal +10%, Hard +20%. This replaces D046's Easy −2 / Hard +2.
  2. **HP layers scale through the game:** every boss up to and including Gym 1 has 1 layer; the count then rises periodically, and the final boss has 6. Built as layers by the player's badges for gym leaders, Team admins and bosses:
     - 0 badges: 1;
     - 1–2 badges: 2;
     - 3–4 badges: 3;
     - 5–6 badges: 4;
     - 7–8 badges (Elite Four): 5;
     - the Champion: 6.
     Wild Pokémon and ordinary trainers: 1. Each layer is the Pokémon's own full HP; the top layer comes down first.
  3. **Layer colours:** "Look at what KH does." Kingdom Hearts stacks green → yellow → orange → pink → purple from the bottom bar up. Ascension keeps the bottom layer as the normal green/yellow/red bar; the layers above it are yellow, orange, pink, purple, then white for a sixth.
  4. **Woodland puzzle (D069):** it opens only once the player has followed the optional clues, such as talking to the Oldale footprints man. To specify with the owner's chosen concept.
  5. **Open:** whether the Mega Bracelet comes in its own Southern Island scene with Latios or Latias (D071 follow-up), and how Mega Stones are placed in the world (F039 spec). None of the 95 Mega Stones in the engine can be found in the campaign today; they are only in the dev give-kit (F037).
- D073 (2026-12-02): **The Mega Bracelet scene: Southern Island, with Steven's ticket** (owner, option a with a change). Builds on D071.
  1. **Route 120, after Gym 6:** Steven reveals the Kecleon, gives the Devon Scope and the player's starter's Mega Stone (as in ORAS).
  2. Steven also gives the **Eon Ticket**, which used to come from Mystery Gift (cut in F005b), so the Lilycove boat can take the player to Southern Island.
  3. **Southern Island:** the player meets Latios or Latias; it joins holding its Mega Stone, and Steven gives the **Mega Bracelet** (the Key Stone).
  4. Which of the two joins: the recommendation was the player's choice on the island. Not answered; to confirm in the F039 spec. The other still roams after the League, as in Emerald.
- D074 (2026-12-02): **Where Mega Stones come from** (owner: recommended option, researched).
  1. Stones go where ORAS places them in Hoenn, mapped to the Emerald equivalents (research: `docs/design/ascension-lore/research/oras-mega-stones.md`).
  2. They are **not gated behind story events**: a player can find a stone before getting the Mega Bracelet; it does nothing until they have it.
  3. The starter's stone from Steven and the Latios/Latias stone as D073; the other starters' stones from a stone seller as in ORAS; stones with no ORAS location (later-generation Megas) later in the game or after the League, in the F039 spec.
- D075 (2026-12-02): **F039 Mega Stones and the two Lati** (owner). Amends D074-2: "Keep gates that are true to the original Emerald or ORAS, if possible."
  1. **Gates:**
     - A stone that ORAS gates (after the Cave of Origin, after the Delta Episode, a field move, a tide) keeps that gate. Post-Delta becomes post-Hall of Fame.
     - Where Emerald's own map access differs, Emerald's gate applies.
     - A stone with no ORAS gate is placed plainly. Like any stone, it does nothing until the player has the Mega Bracelet.
  2. **Which Lati joins on Southern Island** comes from Birch's starter questions (D055).
     - **Latias** if the storm answer was Defense or the map answer was "keep it safe".
     - **Latios** otherwise, or when the questions were never answered.
     - Claude's mapping of the owner's rule, following their stats: Latias is the defensive one, Latios the attacker.
  3. **The other Lati** can be met at random places throughout the game after the Southern Island scene. It roams like Gold and Silver's legendary beasts, and an overworld sprite shows when it appears.
  4. **As ORAS:**
     - Mom gives the other Lati's stone (after the Hall of Fame).
     - A Route 114 stone seller has the non-chosen starter stones after the Cave of Origin.
  5. **Stones tied to cut systems or events:** Garchompite and Lucarionite become ordinary items on fitting routes (Meteor Falls and Mt. Pyre). Diancite gets an appropriate location too.
  6. **Cameruptite and Sharpedonite:** both, from Tabitha and Shelly once each Team is beaten.
  7. **Metagrossite:** Steven's reward for a rematch after the League.
  8. **Placement:** stones are new items; none replaces an existing item ball.
- D076 (2026-12-02): **Hollow Grove and four-relic legendary trail** (owner, ChatGPT design discussion). Supersedes D069's hold for F035b; implement the first puzzle on the existing woodland branch with the Rift Shard and modest reward. All four shrine concepts form one optional trail; each completion gives a relic and a brief glimpse of the same legendary. Clues lead to a final stone where all four relics resonate to reveal a new cave containing strong Pokémon and a sleeping legendary. [Quest design](design/ascension-lore/RELIC_QUESTLINE.md) and [F035b spec](features/F035b-hollow-grove.md). Key items are proposed nonconsumable; independent order, no forced lore or new art beyond icons. Exact later geography, species, encounter balance and awakening/capture rules require owner review. F035c/E06 remains separate and D070 unchanged. (Drafted as D072 on `docs/f035-relic-questline`; renumbered on merge because D072 is F040's and D073–D075 were already taken on main.)
- D077 (2026-12-02): **Complete Echoes of the Forgotten quest (owner, ChatGPT design discussion).** Supersedes D070's standalone E06 and conflicting D076 scope/open choices. All four puzzles trigger the same Iron Valiant in a short unbeatable, uncatchable battle before relic pickup. Player blacks out, wakes at shrine fully healed without penalty; Iron Valiant gone, relic on floor. All four relics reveal cave with powerful wild Pokémon, then a genuinely winnable Iron Valiant boss using F040 layered HP, reasonable level. After victory it slashes a passage, walks through; player follows to sleeping Jirachi in a pool, Iron Valiant at edge, nonverbal interaction. Interact with Jirachi; relics awaken it, it sends Iron Valiant home through light/rift. Jirachi mandatorily joins active party; if full choose a Pokémon to send to PC (safe preflight if no storage). Player teleports away; audience-only scene before exterior reveal: Convergence member enters, comments on what they saw, notes rift still open, activates device to rip it open, cave-in, final dialogue, fade to player outside external cave. Inner sanctum permanently blocked, outer cave remains. No theft or immediate faction battle. Implement whole arc for one end-to-end owner playtest, with small playable increments, no separate approval required for settled core design. Proposed tuning/site details in [quest design](design/ascension-lore/RELIC_QUESTLINE.md); later Iron Valiant recruitment deferred. [Full implementation spec](features/F035c-g-relic-questline.md). (Drafted as D073 on `docs/f035-relic-questline`; renumbered on merge because D072 is F040's and D073–D075 were already taken on main.) Reconciliation note: D072-4 (on `feature/F040-battle-length`) said the woodland puzzle opens only after the optional clues; D077's spec says the grove needs no NPC visit or reading flag, so D077 governs and the grove is open after the starter rescue.
- D078 (2026-12-02): **Playtest a049 fixes** (owner playtest of the consolidated build).
  1. **Shrine encounters:** Iron Valiant (Lv 70) knocks a Pokémon out in one hit; the encounter ends there (`ASC_SHRINE_HIT_PERCENT` 100, was 40). Amends D077.
  2. **The Iron Valiant boss:** losing it whites out to the last Pokémon Center, as any battle loss does. Amends D077 (the player was recovered on the spot).
  3. **Mega Evolution** is chosen in Ascension's FIGHT list with START; the list's title says "START: Mega", then "MEGA EVOLVE". Battle text names the Mega Bracelet.
  4. Volo and Iron Valiant's overworld sprites are drawn at a person's height.
- D079 (2026-12-09): **Playtest feedback** (owner, chat).
  1. **Experience:** wild battles give 2× (`ASCENSION_EXP_WILD_PERCENT` 200). Trainer battles "follow the current scale for trainer battles, applied to the 2× base": read as Gen 3's 1.5× trainer bonus on top, 3× in all (`ASCENSION_EXP_TRAINER_PERCENT` 300). Expansion's Gen 7+ setting had removed that bonus, so trainers gave the same as wild Pokémon before. Open: whether gym leaders and bosses should also multiply by their HP layers (asked in chat).
  2. **The footprints man gates Hollow Grove** (amends D077's "no required NPC"): once the player has a starter he stands in Route 101's lower west gap sketching tracks; the tile beside him and the northern gap turn the player back. Entering Oldale from the south (row 16), he runs up behind the player, panicked, and tells them what he saw; he then stays at his usual place in Oldale and the gap is open (`FLAG_ASC_FOOTPRINTS_TOLD`). Saves that have already resolved Hollow Grove skip all of it.
  3. **Shrine wake-up:** objects added on the black screen are blended black until the wake-up fade (fixes the two Poké Balls showing).
  4. **Montage:** custom sprites for the two Convergence observers (prompts in the F038 spec, A17/A18); an object for Magma and Aqua to react to (options in chat, owner to choose).
  5. **Footprints chase only after meeting the man** (owner, chat, follow-up): the Oldale chase runs only if the player has talked to him on Route 101 or tried to pass him (`FLAG_ASC_FOOTPRINTS_MET`); until then he stays sketching in the Route 101 gap (not in Oldale), and the first time the player enters Oldale from the south after meeting him, he runs after them.
- D080 (2026-12-09): **HMs in the move library** (owner, chat). HMs are learned as normal from the item and go into the talent list like any taught move (a global chain join, or a jump in its own tree). Knowing an HM anywhere lets it be used in the field once its badge is earned: the 4 saved moves, any of the 8 list moves, or an HM learned before (kept in a per-Pokémon bit so it stays usable after the chain grows past it). When the list has no place (two chains already joined, or grown past it in its own tree) the HM is still learned for the field ("learned X for use outside battle"). Pokémon without a talent tree (move library off, Battle Lab) keep upstream's 4-slot rule. Storage: the seven event ribbons (never given out in Emerald) and the spare header bit `unused_13` (see SAVE_COMPATIBILITY). Follow-up (2026-12-10, PR #77 review): the party menu has nine rows, so a Pokémon shows as many field moves as fit after Summary, Talents, Switch, Item and Cancel; moves usable only from the menu (Fly, Flash, Teleport, Dig, Softboiled…) come first, obstacle moves (Cut, Rock Smash, Strength, Surf, Dive, Waterfall, Rock Climb) fill the rest and always work by facing the obstacle.
  Owner follow-up (2026-12-09): HMs stay "a move like anything else" (taught HMs join and grow along their chain like TMs; no pinning). Items in place of HMs (as in some fan games) were considered for memory: no saving, since the learned-HM bits use space that was already unused, so HMs stay moves.
- D081 (2026-12-09): **Experience from gym leaders and bosses scales with their HP layers** (owner, chat, answering D079-1's open question). On top of D079's 2x/3x, a Pokémon with HP layers gives its layer count times as much experience (gym leaders 1-5 by badges, bosses up to 5, the Champion 6, the Iron Valiant boss 3). Super bosses (a later F040 tier) must give the most experience of any battle: their tier will need more layers than the Champion, or a bonus, when it is built.
- D082 (2026-12-09): **The montage's Team scenes: twin ancient altars** (owner, from a ChatGPT lore study). Team Magma, at an inland dig, uncovers an altar with an Omega symbol, mountain carvings and two empty round recesses; Team Aqua, in a half-flooded sea cave, finds its counterpart with an Alpha symbol and wave carvings. One civilisation made both; the player sees the match, the Teams don't know of each other's find. For each Team it is "the next piece" of fragmentary ancient knowledge that will lead them to Mt. Pyre and the Orbs (Emerald's story unchanged). Never show or name Groudon or Kyogre, their resting places or how the awakening works. Omega and Alpha follow ORAS (Primal Groudon's and Primal Kyogre's marks). Sites get their own layouts for possible later dungeons. Details: F038 spec, "M04 revision". Supersedes the M04 "markings and a reading" text.
- D083 (2026-12-10): **The title screen is Ascension's own** (owner, approving mock-ups in chat). Background: the owner's rift-over-the-sea scene (A19); clouds drift behind the title Pokémon; the title Pokémon is a silhouette of Mega Rayquaza made from the game's own Mega sprite (the owner's ChatGPT renders were refused or unsuitable), centred, larger than the screen, fading in out of the rift's light (default: the owner did not pick between fading in and rising from below), then bobbing with a pulsing rim. "EMERALD VERSION" becomes "ASCENSION"; the POKéMON logo and copyright line stay. Details: F041.
- D084 (2026-12-10): **Omniyena evolves from Mightyena** (owner, approving the design in chat). Omniyena is a **Dark/Fighting** physical counterattacker. Mightyena evolves on level-up at **Lv. 36 or higher** if it knows **Counter** or any upgraded move in Counter’s Talent line. Give Mightyena access to Counter naturally a few levels before the minimum evolution level. Check the moves it currently knows, including its Talent move library, so replacing Counter with an upgrade in the same line still qualifies.
  - Visual direction: heavier shoulders and forelegs, a swept-back silver mane, and red cheek markings. The Omniyena GBA Sprite Sheet is the art reference for front and back battle poses and four directional overworld idle sprites. The sheet needs validation before direct GBA import.
  - Pokédex hint: “Mightyena that learn to stand their ground against stronger foes sometimes evolve. They wait for the first blow, then strike while their opponent is off balance.”
  - The [Omniyena design sheet](design/OMNIYENA.md) records Mightyena’s Lv. 33 Counter addition, the three level-up learnsets, and Omniyena’s 500 base stat total.
  - Status: implemented in F042 (2026-12-10, at the owner's request, with the ability slots Intimidate / Inner Focus / Moxie added after the sheet); choices in D085. The design sheet's learnset tables were corrected to the Gen 9 learnsets the game uses.
- D085 (2026-12-10): **Omniyena implementation choices** (Claude, F042; open to the owner's review in the playtest, a053/a054).
  1. Counter's Talent line is Mightyena's **Defense Path** (Protect/Endure 17 → Counter 33 → Iron Tail 48): Mightyena already used all 8 lines, and Counter is a Defense-role move. **Owner follow-up (2026-12-10, a054):** Counter's node has its own gate: **Lv 33 and Defense affinity 60, no mastery pips** (the usual tier would be 100 plus a pip). An ordinary Mightyena, judged by the affinity its stats give a trainer's Pokémon, has 66 Defense at Lv 33, so it learns Counter at 33; one played almost only on the attack learns it later, once it has defended enough, and evolves on its next level-up from 36. Data: a node's optional `"affinity"` in the talent JSON (`gTalentGateOverrides`); the talent screen shows the lower need. Iron Tail and every other node keep the usual gates.
  2. Evolving keeps the 8 line slots (F015). Omniyena's slots 6 and 7 change line: Fire Fang's slot becomes **Fighting Physical** (Brick Break at Lv 1, so on evolving at any level, then Close Combat 56) and Ice Fang's becomes a **Guard Path** (Ice Fang 18 → Endure 40). Omniyena loses Fire Fang from its tree. The Defense Path ends in Reversal 60 (replacing Counter, as a later node does); Omniyena keeps evolving from Counter, so this is fine for the evolution.
  3. Taunt is already in Mightyena's tree from Lv 28 (Dark Status), so the Lv 42 unlock is the classic learnset's; Crunch 47 and Jaw Lock 52 extend the Dark Physical line.
  4. Data defaults (not in the design): catch rate 45, base experience 175, EV yield 2 Attack + 1 Defense, Medium Fast, 50% female, egg group Field, category "Standoff", 1.2 m, 52.0 kg, Mightyena's cry, icon palette 2, National Pokédex No. 1026 (not in the Hoenn Pokédex), teachables Mightyena's plus Fighting moves (Brick Break, Bulk Up, Close Combat, Drain Punch, Low Kick, Low Sweep, Reversal, Superpower) and Jaw Lock.
  5. The evolution condition is a new upstream-style condition `IF_KNOWS_MOVE_LINE`; `IF_KNOWS_MOVE` is unchanged for other species.
  6. Art: the owner's two sprite sheets and back sprite (2026-12-10, `graphics/pokemon/omniyena/source/sheet.png`, `back.png` for the back sprite, `sheet2.png` for the idle and attack front poses and the overworld walk frames), converted by `tools/ascension/assets/omniyena_sprites.py`; the icon uses the shared icon palette 2. Shiny (not in the sheet): gold mane, navy body.
- D086 (2026-12-10): **0.10.0 playtest fixes** (owner, chat). (1) Volo and the two Convergence observers were too tall and thin: redrawn at the proportions of Emerald's adult NPCs (Steven, the Gentleman: 14–16 px wide, 20–21 tall); the observers from the owner's sheets (21 px tall, 1.45× wider), Volo from his current sprite (its source sheet was not kept), 21 px tall, 1.35× wider. (2) M02: Mewtwo's shadow is removed (the tank moves the sprite half a tile; the shadow stayed behind). (3) M04: Magma's and Aqua's lines are no longer near copies; each Team has its own voice (Magma: mountain carvings, the records, "the Leader"; Aqua: waves, "somethin's missin'", "the Boss", the tide). The two altars still match; only the words differ. (4) The first rival battle (F038c) moved from the Oldale border, where the rival appeared as the player crossed into town, to the square: she waits at (10,13), sees the player on row 16 and walks over; she leaves west along row 11 (towards Petalburg); the footprints man's chase on the same row follows straight after. (5) Energy was "too minor that it feels irrelevant": a damaging move costs power/4 % of max energy (was power/6), a status move 8% (was 5%), in-battle regeneration 2% (was 3%) per action time at Speed 100; settings in `include/config/ascension.h`. Proposed values; the owner tunes them in playtest. (6) Wild Pokémon kept using String Shot at -6 Speed: they still pick at random (Gen 3), but re-pick a status move that only changes stats when none can change any more (`Ascension_WildMoveChangesNoStat`, `battle_controller_opponent.c`), unless every move they know is like that.
- D087 (2026-12-10): **0.10.0 playtest fixes, round 2** (owner, chat). (1) Energy was still too low: a damaging move costs power/3 % of max energy (was power/4; Tackle 13%), a status move 10% (was 8%); regeneration stays 2%. (2) "Attacks can be All+ boosted constantly": Spd+ and Pow+ cost 2× the move (was 1.5×), All+ 3× (was 2×); `ASCENSION_BOOST_ONE_PERCENT` / `ASCENSION_BOOST_BOTH_PERCENT`. All values proposed; the owner tunes them in playtest. (3) F043: the ATTACK / GUARD / TRAP / COUNTER / SUPPORT panel is gone; FIGHT opens one scrollable move list with a header per action (as on the summary page); a move that fits several actions is listed under each, and its row decides the use. (4) A level-up evolution happens in battle only while the battle goes on (F029); when the knockout that levelled it ends the battle, the Pokémon evolves after the battle in the usual scene (a Mega level-up too, using the stone then). (5) Branch points: 1,940 of the 2,066 talent-tree forks offer moves of one role (Poochyena's Lv13 Leer / Roar, every Lv17 Protect / Endure), so F027's play-style pick (D039-7) could not tell them apart. The owner chose that the player picks: in battle the F015 prompt ("Grow into Leer?", NO moves to the next option) returns, starting on the play-style suggestion; Rare Candy already asked. Battles that show no growth (fled, lost) and recorded battles still take the suggestion.
- D088 (2026-12-11): **Omniyena tuning** (owner, chat). (1) Base Speed 70 → 75 (total 505). (2) Ability slot 2 is **Strong Jaw** (biting moves ×1.5: Crunch, Jaw Lock, Ice Fang, Fire Fang), replacing Inner Focus; the talent tree's Lv 25 Tactics ability node follows, so a Mightyena with Quick Feet becomes an Omniyena with Strong Jaw. The owner asked for "Big Jaws"; there is no such ability, and Strong Jaw is the existing one that matches (a new ability would need its own design).

- D089 (2026-12-11): **Mega Rapidash and Solarush** (owner, chat). Two distinct additions to the Rapidash family.
  1. **Mega Rapidash** is the Fire/Flying Mega form of Kantonian Rapidash. **Rapidashite** is its matching stone. Integrate with D059/F039 for temporary in-battle Mega Evolution and individual attunement followed by permanent stabilisation with the stone, including the existing Lv 100 rule. Use the Pegasus artwork as the design reference: ivory body and wings, mane and tail made of red-orange and blue flame. [Mega Rapidash concept art](https://chatgpt.com/library?file_id=libfile_724726f2de888191a4648cbf77519707&account_id=personal).
  2. **Solarush** is a Fire/Electric third-stage species shared by the Kantonian Ponyta and Blitzle lines. A compatible Kantonian Rapidash × Zebstrika pair at the Day Care gives each egg a 25% chance of **Spark Kindler**. Both parent orders work and ordinary offspring-species selection determines Ponyta or Blitzle. Roll once per egg and persist the result through collection, save/load and hatching. Only this cross grants the inherited trait. An eligible Ponyta hatches with **Spark** and an eligible Blitzle with **Ember**. Both evolve at their existing levels, retain Spark Kindler through Rapidash or Zebstrika and can evolve into Solarush on level-up at Lv 50 or above only with inherited Spark Kindler. Solarush retains the ability. Ability-changing items and temporary battle ability changes cannot grant hybrid eligibility. Preserve ordinary breeding and evolution for other Pokémon.
  3. **Spark Kindler**: after landing a damaging Fire or Electric move, the user's next damaging move of the other type deals 30% more damage. Landing that boosted attack primes the reverse type. Track the effect in battle and clear it on switching out. Resolve it at move execution, using the move's effective type, with one boost per move use including multi-hit moves. Status moves and misses do not prime the effect. Apply the damage bonus without increasing the move's Energy cost.
  4. Solarush's [concept art](https://chatgpt.com/library?file_id=libfile_d4a3f174bff0819182042703cdf08c10&account_id=personal) shows a wingless ivory zorse with charcoal stripes, a prominent golden lightning-bolt horn, a star-tipped tail, orange-gold flames with angular tips and sparse glowing blue electrical wisps.
  5. Implementation belongs on a feature branch. Reuse Mega, breeding, move learning and evolution systems, verify stable IDs and save compatibility, and cover both egg routes and Spark Kindler in Battle Lab. Base stats, Mega ability, full learnsets, Rapidashite's campaign location and GBA sprite assets are open for owner review.
- D090 (2026-12-11): **Mega Rapidash and Solarush implementation choices** (Claude, F044; provisional, open to the owner's review, a057). Spec: [F044](features/F044-mega-rapidash-solarush.md).
  1. Ids: `SPECIES_RAPIDASH_MEGA` 1574, `SPECIES_SOLARUSH` 1575 (National Pokédex No. 1027, not in the Hoenn Pokédex), `ITEM_RAPIDASHITE` 878, `ABILITY_SPARK_KINDLER` 320.
  2. **Mega Rapidash:** 65/130/80/100/90/135 (600), ability **Aerilate** (Normal moves become Flying ×1.2), Rapidash's learnsets; talent tree Rapidash's with the Poison Physical line replaced by Flying Physical (Aerial Ace 1 → Brave Bird 50). If a Rapidash holds an attuned Rapidashite and is also Spark Kindler, the Mega check runs first.
  3. **Solarush:** 75/110/75/100/75/115 (550), Spark Kindler in all three slots, Field, 50% female, Medium Fast, "Sunbolt", 1.9 m, 105.0 kg, Zebstrika's cry. Classic learnset: Wild Charge on evolving; 52 Thunderbolt, 55 Flare Blitz, 58 Supercell Slam, 62 Fire Blast, 66 Thunder; teachables Rapidash's and Zebstrika's together. Talent tree: eight lines that each follow whichever pre-evolution it came from (`evolves_from` per species).
  4. **Eligibility** is one saved bit per Pokémon (the spare header bit); the Day Care roll is stored in `daycare.offspringPersonality` when the egg becomes pending, so reloading does not reroll. Ability Capsule/Patch refuse to work on a Spark Kindler Pokémon. Spark Kindler cannot be copied by Role Play, swapped or traced (Transform/Imposter still copy it for that battle only, as for any ability; the saved bit is never set).
  5. **Spark Kindler details:** a missed boosted move keeps the prime; a damaging move of any other type leaves it unchanged; the boost applies to every hit of a multi-hit move, which counts as one use; the AI's damage estimates include it. Hatch moves join their global talent chains, so they grow with the Pokémon (as every joined chain does, D027).
  6. **Not placed in the campaign:** Ponyta, Rapidash, Blitzle and Zebstrika have no Hoenn encounters, and Rapidashite has no location (proposal: after Wallace's HM, like the other Kanto stones, e.g. Mt. Chimney's summit or the far end of Fiery Path). Owner to decide.
  7. **Art:** the owner's sheets (a056, 2026-12-11), converted by `tools/ascension/assets/f044_sprites.py`. Solarush's back is the owner's separate right-facing image; its icon is made from the side walk frames; its light cyan arcs are left out at GBA size. Shiny palettes (fire turned blue-violet) are provisional.
  8. **Mega Evolution in the Battle Lab:** Lab battles allowed no gimmicks; Mega is now allowed there (Z-Moves, Dynamax and Tera stay off) without the Mega Ring (the Lab ROM boots with its own empty bag), so LAB-023 can show a temporary Mega; opponents holding a stone in the Lab can Mega Evolve too. A Lab Mega never attunes (D059-2, unchanged).
- D091 (2026-12-11): **Mega names** (owner request and choice). An un-nicknamed Mega is named by its form in full, "Mega Charizard X", in battle text, on its HP bar, in the party menu and on the summary; the Mega Evolution message reads "Charizard has Mega Evolved into Mega Charizard X!". A stored name holds 12 letters, so this is a rule of display (`Ascension_MonDisplayName`), not a rename; a nicknamed Mega keeps its nickname. Where the full name does not fit even in the narrowest font (HP bar 55 px with the gender sign, party menu 50 px) it reads "M.Charizard X" (owner chose this over keeping the base name on the HP bar). The ability pop-up still shows the stored name.

- D092 (2026-12-11): **Gorochu** (owner design direction, chat). Explore a permanent Fire/Electric evolution using a Fire Stone on Kantonian Raichu. Stats, ability slots and learnset are proposed tuning for playtest. Campaign availability, Talent mapping and final assets remain open. See [F045](features/F045-gorochu.md).
  - Status: implemented in F045 (2026-12-11); choices in D093.
- D093 (2026-12-11): **Gorochu implementation choices** (Claude, F045; provisional, open to the owner's review, a059; playtest a058). Spec: [F045](features/F045-gorochu.md).
  1. Ids: `SPECIES_GOROCHU` 1576 (National Pokédex No. 1028, not in the Hoenn Pokédex), after Solarush; LAB-024/025. Checked against main and every open branch.
  2. Evolution: Raichu's `EVO_ITEM` Fire Stone entry, any level. Alolan Raichu and Raichu's Mega forms have no such entry, so the Bag shows "No use." and keeps the stone. Stone evolutions cannot be cancelled with B in the evolution scene (upstream); backing out of the party prompt keeps the stone.
  3. Data defaults (not in the design): catch rate 45, base experience 250, 3 Attack EVs, Medium Fast, 50% female, Field/Fairy, 10 egg cycles, "Blaze Mouse", 1.0 m, 42.0 kg, Raichu's cry, body colour red, icon palette 0. Teachables: Raichu's plus 13 Fire and Dark moves from its learnset and kit (Bite, Crunch, Fire Fang, Fire Punch, Fire Blast, Flamethrower, Flame Charge, Flare Blitz, Heat Wave, Overheat, Will-O-Wisp, Sunny Day, Temper Flare).
  4. Talent tree: Raichu's seven slots carry over (`evolves_from`) and Gorochu has no 8th branch, so a TM move in Raichu's spare 8th place survives evolving. Normal Status (Tail Whip, Play Nice, Growl, Double Team) becomes Fire Punch (Lv 1, so learned on evolving at any level); slot 1 is Thunder Punch (Lv 1). An 8th Fire Punch branch was tried first; the PR #86 review showed a joined TM move hid it. The same collision exists for Zebstrika → Solarush (F044; 7 → 8 branches), not changed here. **Superseded by D095:** the TM move now steps aside, and Gorochu has 8 branches again (Normal Status kept, Fire Punch 8th). Nasty Plot → Thunder Wave, Iron Tail's line → Fire Physical, Thunderbolt → Flamethrower at 44; Bite and Crunch are classic and teachable only. Flash Fire at Defense affinity 40 (Raichu's Lightning Rod node), Reckless at Assault 45.
  5. Art: the owner's GPT-made sheet (2026-12-11, `graphics/pokemon/gorochu/source/sheet.png`), converted by `tools/ascension/assets/gorochu_sprites.py --icon-pal 2`: each overworld frame fitted on its own (the sheet's walk frames are smaller than its idle ones); the back sprite is the rear pose's top three quarters, over the shoulder like Raichu's (owner request); icon palette 2 (keeps the browns). Shiny: dusky rose body (no shiny on the sheet; provisional). Until the sheet arrived, Raichu's sprites recoloured stood in (`--placeholder`).
  6. Not placed: Pikachu is Safari Zone only; Fire Stone in Fiery Path (Strength) and from the Route 124 Treasure Hunter. Earliest Gorochu is about the fifth badge. Placement changes are the owner's decision.
  7. Upstream test `eviolite.c` used Raichu as its fully evolved example; it now uses Gorochu (Raichu is no longer fully evolved, so Eviolite boosts it).
- D094 (2026-12-11): **AI thinking-time ceiling** (owner, chat, PR #86). The doubles smart-AI test (`test/battle/ai/ai_thinking_time.c`) sat at its ceiling of 30 frames on main; adding Gorochu made it 31 (adding the species alone does it). Ceiling raised to 32 (31 + 1 headroom). The owner accepts some tolerance: AI thinking time may grow up to **60 frames (about 1 s)**, so later ceiling raises within 60 need no new decision; beyond 60, ask.
- D095 (2026-12-11): **A TM move steps aside on evolving; talent trees to be redesigned** (owner, chat, after PR #86). Spec: [F046](features/F046-tm-steps-aside.md).
  1. **Problem:** a TM move taught while the battle list had room takes a free place after the branches. An evolution that adds branches (117 evolutions reach 8, 171 reach 7 or more) filled that place, and the TM move silently hid a branch (Gorochu's Fire Punch) or fell off the list. Trimming every such tree, or a picker at evolution time, were the other options.
  2. **Owner choice: the TM move steps aside.** On evolving, a TM move in a free place keeps it only if the evolved list still has room (the first-taught keeps it). Otherwise it is removed, a used-up TM goes back to the Bag, and the evolution says so. A TM move the player put over a branch keeps covering it. Gorochu returns to 8 branches (Normal Status kept, Fire Punch 8th; supersedes D093-4's workaround). Solarush needs no change.
  3. **Open (owner, for planning, not decided):** the talent-tree design needs revisiting. Ideas raised: one branch per family of moves whose moves link move to move (e.g. Nuzzle → Spark → Discharge or Wild Charge; Discharge → Thunder Shock or Electro Ball; Wild Charge → Volt Tackle or Thunder Punch), rather than one branch per type and category; status moves should not all replace each other, so a defensive or tactical Pokémon can keep several. Scale for hand-made trees: 935 move entries, 775 learnable by some species (721 by level-up), 1,337 species with trees in about 800 evolution lines (forms counted). Also found: the generator skips 12 moves whose type or power depends on a setting (Bite, Charm, Sweet Kiss, Gust, Karate Chop, Sand Attack, Growth, Moonlight, Curse, Snap Trap, Stone Axe, Water Shuriken), so no generated tree has them.
- D096 (2026-12-12): **Battle list capacity 32; teaching rules for the redesign** (owner, chat; F047 planning, not built).
  1. **Capacity:** the battle list grows from 8 to 32 moves (one per branch). 32 is the ceiling the battle code's 32-bit move flags allow; storage is about 1 byte per branch, about 32 bytes more per Pokémon, which fits the PC's free space (about 11.2 KB with 10 boxes). Trees are designed to about 16 branches at most (most species 8–12), leaving room for taught moves. AI time per turn must be measured before release.
  2. **No save migration:** the owner's own save is the only one and will be restarted.
  3. **Teaching rules (direction, details to come from the sample designs):** a taught move on the Pokémon's tree unlocks that node and it progresses from there; some taught moves grow into others on the tree; a taught move not on the tree adds a new branch rooted at it; moves may have requirements (minimum level, role affinity, a prerequisite move held or grown past). Replaces D027-2's "joins the global chain" and the 2-join limit once built. Edge cases (grown past, other fork taken, HMs, egg moves, species overrides) are proposed in the owner's ChatGPT samples and come back for decision.
  - **Built in F049 (2026-12-12; D096-1 and D096-2 only, D096-3 not built).** Spec: [F049](features/F049-battle-list-32.md). Engineering choices, no new gameplay rule: (a) each stored Pokémon gets a 32-byte talent block, one byte per branch (choice 2 bits, TM jump 3 bits, mastery pips 3 bits); the old 8-branch places (spare bits, Cool/Beauty/Cute, the Speed/Sp. Atk/Sp. Def EV bytes) no longer hold talent data, and `MON_DATA_TALENT_CHOICES`/`MON_DATA_ASC_MASTERY` stay as packed views of branches 1–8 for the Battle Lab and tests. (b) The battle heap grows by 8 KB (113 → 121 KB) because the AI's per-move tables are 4× larger; a trainer battle peaked at 117.7 KB in the test runner, past the old heap. (c) The AI now gives every move in its list a starting score (it scored only slots 1–4, so slots 5–8 were picked only when something raised them; F014 says it weighs all moves). (d) Recorded Battle keeps a smaller per-battler record (the feature is cut, D011) and the link block buffer grows to fit two Pokémon (link play untested). (e) Consequence of 32 places: no tree has more than 8 branches yet, so a taught move always finds a free place and F046's "steps aside" and D027's "which move does it replace" only happen once trees pass 30 branches; tests cover them with padded test trees. The editor warns above 16 branches and refuses above 32; auto-populate fills up to 16; the generator still makes at most 8.
  - **AI time (owner, 2026-12-12, chat):** measured smart doubles AI 32 / 72 / 175 frames with 8 / 16 / 32 moves per opponent, over the 60-frame limit from 16. Owner: "stick to 32 branches for now"; revisit once all move pools are mapped (trees may land well under capacity, with fewer moves to check). Advanced AI in doubles will be rare and late game; about 3 s is acceptable for now, and QoL changes may mask it. No AI optimisation and no lower design target for now.
  - **Owner clarification (2026-12-13):** teaching or hatching with a later node skips and locks prior moves and commits the earlier forks on that branch. Build the full roster with the existing sources first. The proposed gear, field item and tutor changes are a [separate feasibility spike](design/talent-trees/move-acquisition.md).
- D097 (2026-12-12): **Talent tree editor and its runtime rules** (owner request, chat; PROVISIONAL until the owner accepts F048). Spec: [F048](features/F048-talent-editor.md). Settles how D095-3's hand-made trees are authored, not the trees themselves (the owner maps them). (Numbered D096 on this branch until 2026-12-12; D096 is the battle list capacity decision from F047, `claude/f047-talent-tree-samples`.)
  1. **Format:** shared branches (stable ids, one role, one root, up to 4 children per node) mapped per Pokémon (effective root, skips, eligibility overrides, per-node level and requirements, ability nodes, teach-only / excluded decisions with reasons) in `data/ascension/talent_editor.json`; compiled deterministically into the existing `talent_trees.json` / header. Hand-editing `talent_trees.json` for a mapped family is overwritten on the next save.
  2. **One fork per branch in game** (one 2-bit choice per branch): a fork after a fork is reported, not compiled. A fork's options unlock together, at the latest option's level, and are gated together (every option's requirements); the editor warns. Options keep a stable order (a saved choice is an option index); a pre-evolution's options come first.
  3. **Requirements:** "moves learned" counts a move whose node was reached even after it upgraded (previously unlocked moves count); role points at a node replace the D039 tier and pips there.
  4. **Families compile whole:** a family's trees change only when every member with its own learnset is saved; cosmetic forms (same learnset and types; Gigantamax, totem, Pikachu caps) follow their base. Until then the game keeps the previous trees.
  5. **Evolution keeps a learned node** even when the evolved species reaches it later (Charmander's Slash at 20, Charmeleon's at 24).
  6. **Acceptance mappings** (Charmander and Pikachu families, both Megas, Alolan Raichu, Gorochu) replace those families' generated / D092 trees. Open for the owner: keep, change or reset them.
  7. **The editor starts from the game's trees** (owner request, 2026-12-12): every family not yet mapped in the editor is imported from `data/ascension/talent_trees.json` (`tools/ascension/talent_editor/import_game.py`) so that compiling the editor data gives the game's trees exactly (checked by `--check` and tests). Imported Pokémon show as "Imported" until saved. To express the game's shapes: a branch may start with a fork (up to 4 first moves); a node marked `join` comes after a fork whichever option was taken (several joins = a new choice after the options converge); imported mappings keep their branch order (`keep_order`) and pass through node affinity and `evolves_from`. A move on two branches, or twice in one branch, is a warning, not a conflict, because the game's trees already do it. The game's tree JSON is written with one key order (name, role, evolves_from, nodes), so editor saves give clean diffs.
- D098 (2026-12-15): **Full roster and direct-grant engineering choices** (Claude, F050; provisional, open to the owner's review; implements the D096 owner clarification of 2026-12-13). Spec: [F050](features/F050-full-roster.md); report: [F050 roster](reports/F050-roster.md).
  1. **Learned vs skipped:** per species the compiler lists the moves its requirements name (at most 10, checked); ten spare bits (`talentChoicesB/C/D`, unused since F049) mark each one a grant jumped over. A requirement ignores a skipped node; evolving remaps the bits by move. No save growth.
  2. **Closed path:** a grant to an option of the branch's fork that the branch did not take, once it reached or passed the fork, is refused ("took another path"), nothing used up. Before, such a TM reopened the closed path.
  3. **Tutors and the move relearner** teach through the talent rules (in talent mode they wrote into the 4-slot cache, which battle rebuilds, so the move was lost). Box Pokémon included. The relearner now says "has already grown past" for a move behind its branch's active node.
  4. **Egg moves:** after the Day Care builds the egg's moveset (unchanged), each inherited move that is not a starting level-up move is granted like a TM (jump, fork commit, skip), or joins the global chain if off-tree.
  5. **Roster placement** (`tools/ascension/talent_editor/roster.py`): on the imported trees, in evolution order; a damaging move extends a fork-free same type and category branch only this family uses, when it comes no earlier and hits no weaker than that branch's last move; otherwise, and every status move, gets its own branch after the existing ones (damaging ones named by kind, status ones by move). Placements that break any family member are backed out. Hand-authored families unchanged. TM/HM/tutor/egg moves not on a tree stay source-only (D027-2). Placed moves are listed in each mapping's `generated` for review.
  6. **Exceptions:** Agility for Blitzle and Zebstrika is excluded: Solarush maps both pre-evolutions' slots by hand (F044), so a new slot needs an owner-made `evolves_from` line. 81 evolutions' later branches move back a place (a new pre-evolution branch comes first); evolving remaps by name, so only pre-F050 saves are affected (D096-2).
- D099 (2026-12-15): **Gear slots and mastered moves** (owner, chat, answering the F051 spike report). Spec: [F051](features/F051-acquisition-spike.md).
  1. **Gear has 1 or 2 slots** for now (may grow later). If boxed Pokémon cannot store gear, depositing one returns its gear to the Bag with the message "This Pokémon's gear has been returned to the Bag."
  2. **Mastered moves share the 32-move battle list:** gear replaces TMs (and HMs become key items), so mastering is the same moves by another learning route, not an extra 2-move allowance. Engineering consequence (Claude, for the owner's storage choice): a per-Pokémon "mastered" bit per TM/HM move (58) plus the training record needs about 8 bytes per boxed Pokémon, which needs 9 PC boxes, or a cap on mastered off-tree moves at 10 boxes (see F051 "Owner answers").
  3. **Owner choice (2026-12-15): 9 boxes' worth of PC storage (270 Pokémon), mastery unlimited.** Owner asked whether the PC can drop the box concept for one store with a fixed limit, so 9 boxes does not look odd; presentation pending (see the chat answer). Order agreed: step 3 (HM key items), then 4 (gear), then 5 (mastery, replacing TMs).
- D100 (2026-12-15): **HM field actions are key items** (owner, chat, answering the F052 spec). Spec: [F052](features/F052-hm-key-items.md).
  1. **Battle moves by tutor:** whoever gives an HM's key item also teaches the move, free and as often as asked (owner: "Teach by move tutors when getting the items"). Claude's recommendation, agreed with it: no memory difference either way per Pokémon (a tutor teaches through the talent tree like a disc did), but the TM pocket loses its 8 HM discs, which pays for the 8 new Key Items slots (net 0 bytes), and step 5 has no HM discs to convert. Givers that stay talkable repeat the offer (Cutter, Granite Cave Hiker, Rock Smash Dude, Wally's father, Steven, Wallace); Brendan/May and Wanda's boyfriend offer it once, when they give the item (open: a later place to relearn Fly and Strength).
  2. **Names from Pokémon Infinite Fusion:** Shears (Cut), Lantern (Flash), Pickaxe (Rock Smash), Hand Truck (Strength; guides disagree between "Hand Truck" and "Dolly"), Surfboard (Surf), Teleporter (Fly), Scuba Gear (Dive), Jetpack (Waterfall). Icons are placeholders from existing items.
  3. **No Pokémon needed** to use an item; badge gates unchanged.
  4. **No Pokémon pop-out** when an item is used (surf blob, dive and fly transitions as upstream).
  5. **PC (for step 4):** one scrolling list of 270 Pokémon, no visible pages or page numbers; up/down scroll row by row, left/right jump a screen ("a conceptual page"), like the Pokédex. Storage stays 9 × 30 internally.
  6. **Branches:** one branch per feature; temporary code may be merged and deleted later (owner). The F051 spike merged as inert, test-only code (PR #95).
- D101 (2026-12-15): **Battle gear, mastery slots, HM relearn, PC and Box Link** (owner, chat, answering the F054 spec and open F052/F053 questions). Specs: [F054](features/F054-battle-gear.md), [F052b](features/F052b-hm-relearn.md), [F053](features/F053-pc-scroll-list.md).
  1. **G1 = (b) for now:** one basic gear every species can wear (1 slot), plus themed gear for some species with 2 slots. Names and species lists: Claude proposes, owner approves.
  2. **G2, how gear is obtained:** basic gear is sold in shops and found as item drops; some rare and species-specific gear is bought or found; some is gifted (e.g. legendary gear for legendaries). Basic gear is upgraded into two-slot themed gear by a **smithy, the second clerk in Poké Marts**.
  3. **G3:** both slots work at once; **duplicates allowed** (two Leftovers stack).
  4. **G4:** no gear means no items.
  5. **G5:** an opponent or wild Pokémon that holds an item comes with basic gear (its item in the one slot); ones without an item may have no gear; opponents never have anything but basic gear.
  6. **G6:** Trick, Switcheroo, Bestow, Fling, Recycle, Symbiosis, Pickup, Harvest as recommended (act on the first occupied eligible slot like Knock Off; swapped or given items return at battle end; Fling and Natural Gift consume; Pickup and Harvest fill an empty slot).
  7. **Step 5:** a taught move's item takes up a gear slot (competes with held items), and it is **not called a TM any more** (name to be proposed in F055).
  8. **HM relearn:** once a giver has left, someone in the closest town teaches that move; a **Move Master** in a late-game town teaches every former HM move, with dialogue about a forgotten "special machine".
  9. **PC:** Left/Right at the list's edge keep jumping a whole screen (F053 as built).
  10. **Box Link giver:** Lanette appears later (Route 114) and speaks of "my POKéMON Storage System", so the giver stays a generic scientist. (Her research notes still describe BOXES and 420 Pokémon; left for a text pass.)
  11. **Process:** the owner tests once all of this is in main; then Claude updates the dashboard with a full checklist of everything not yet tested, the owner ticks it off, then the next release. Routine merges to main proceed without per-feature owner playtest until then (owner: "I'm holding off any testing until all this work is done and in main").
- D102 (2026-12-15): **TMs become Move Cores** (owner, chat, naming F055 per D101-7): "TMs become "Move Cores". Ie Flamethrower Core". Each teachable move's item is named "<Move> Core" (e.g. Flamethrower Core) and worn in a gear slot.
- D103 (2026-12-16): **Move Cores answers** (owner, chat, on F055 MC1–MC6). Spec: [F055](features/F055-move-cores.md).
  1. Cores have **names only, no numbers** ("Flamethrower Core", not "TM35").
  2. **MC1:** 10 battle uses to master, for now.
  3. **MC2:** no instant teaching; Cores teach only through mastery.
  4. **MC3:** progress is tracked against the Pokémon "if memory allows", like FF9 (progress is never lost when the Core comes off).
  5. **MC4:** a Core is never used up; one Core is worn by one Pokémon at a time (more of the same Core can train more Pokémon at once).
  6. **MC5:** the TMs pocket becomes CORES.
  7. **MC6:** a new Core icon; Claude gives a copyable prompt for the owner's image tool.
- D104 (2026-12-16): **Move Cores follow-up** (owner, chat, after F055 merged). Spec: [F055](features/F055-move-cores.md).
  1. A Pokémon cannot borrow or master a move its talent tree has already **passed** (e.g. a Charizard whose branch went Flamethrower → Fire Blast gets nothing from a Flamethrower Core). Built: the move is not lent, uses do not count, and the gear panel shows OUTGROWN. A fork the branch took the other way counts as passed too (the F050 TM rule); provisional.
  2. A Core is **mastered by the use that fills it**, not at battle end; the battle shows "X has mastered Y!" when that move ends.
  3. The owner's Core icon (one image) is used for every Core, with the gem coloured by the move's type (19 palettes; Fire keeps the owner's orange). Gem colours provisional.
  5. The Bag's CORES list shows just the move name ("Flamethrower"); the item keeps its full name ("Flamethrower Core") everywhere else (pick-up, shops, messages, the GEAR panel shows the move).
  6. How progress is kept when a Core comes off: decided in D105.
- D105 (2026-12-16): **Core progress, option C** (owner, chat): a Pokémon trains **one Core at a time**. Its progress stays when the Core comes off, while it is in the PC (depositing never resets it) and through saving; it is replaced only when the Pokémon first uses a different Core in battle. Giving a different Core says so ("Charmander is training Dig (6/10). Using Toxic in battle replaces it."). Mastered moves are kept for every Core as before. The save layout is unchanged (the entry keeps room for 4 records; only the first is used).
- D106 (2026-12-16): **Contest Hall: closed for maintenance** (owner, chat). Contests no longer exist in this timeline, but the building stays for a later use. Lilycove has the only reachable Contest Hall, so it is "closed for maintenance": the receptionists say so, a doorman by the entrance knows nothing about it, maintenance crates sit by the hall doors and either side of the outside door, and the outside sign carries a notice. (Had there been several halls, the owner's alternative was a locked door with a sign saying all contest halls are closed until further notice.) Built in F056b.
