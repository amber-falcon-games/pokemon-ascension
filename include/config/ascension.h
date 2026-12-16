#ifndef GUARD_CONFIG_ASCENSION_H
#define GUARD_CONFIG_ASCENSION_H

// Pokémon Ascension project switches.

// The combat overhaul's engine (energy, timeline, guards, traps, switching, elements), which
// lives in battle_lab.c with the Battle Lab. Compiled in every build since 0.6.0 (D038), when the
// overhaul reached players.
#define ASCENSION_BATTLE_LAB    TRUE

// The Battle Lab itself (F007+): the developer sandbox opened with L + SELECT on the title screen
// (or a Lab ROM's scenario). Disabled automatically in `make release` builds, so players never see it.
#define ASCENSION_LAB_MENU      DISABLED_ON_RELEASE

// Move library (F014, F015, F027): up to MAX_BATTLE_MOVES moves from each Pokémon's talent tree,
// role progression, mid-battle evolution, permanent Megas. On for players since 0.6.0 (D038).
// Off in the upstream test build (its tests define exactly 4 moves); Ascension tests turn it on
// at run time with gAscensionMoveListTestOverride.
#if TESTING
#define ASCENSION_MOVE_LIST     (gAscensionMoveListTestOverride)
#else
#define ASCENSION_MOVE_LIST     TRUE
#endif

// F051 spike (feasibility only, owner review pending): move-granting gear (a TM held as gear lends
// its move in battle; using it trains toward mastery, which teaches it by the F050 rules) and tutor
// requirements (Flamethrower's tutor wants a learned Ember). Off in every playable build; tests turn
// it on with gAscensionGearSpikeTestOverride.
// F055: the gear half became Move Cores (always on); the spike keeps only tutor requirements.
#if TESTING
#define ASCENSION_GEAR_SPIKE            (gAscensionGearSpikeTestOverride)
#else
#define ASCENSION_GEAR_SPIKE            FALSE
#endif

// Combat overhaul in the campaign (F019): every eligible campaign battle uses Dual bars (health and
// energy) on the timeline. On for players since 0.6.0 (D038); off in the upstream test build,
// where tests turn it on at run time with gAscensionCombatTestOverride.
#if TESTING
#define ASCENSION_COMBAT        (gAscensionCombatTestOverride)
#else
#define ASCENSION_COMBAT        TRUE
#endif

// Battle pacing: one damage setting for every campaign battle (D061: no per-stage modifiers). F040
// (D063): 67%, so an early wild battle ends in about 4 hits each way (was 25% from F026/D036-4, when
// the rescue took 14 Tackles). Trainers are higher level (D072-1) and gym leaders and bosses have
// HP layers (D072-2) instead. Every hit does at least 1 damage.
#define ASCENSION_DAMAGE_PERCENT 67
// The Battle Lab's own Damage rule is separate (100/50/33/25%); campaign battles keep this index
// in their rules record for display only.
#define ASCENSION_DAMAGE_SCALE  1

// F040 (D063, D068, D072): AI by tier, and HP layers for gym leaders and bosses, in campaign trainer
// battles. FALSE: one HP bar and each trainer's own AI flags, as before F040.
#define ASCENSION_BATTLE_TIERS  TRUE

// Experience (owner playtest, 2026-12-09): battles last longer since F040, so experience is raised.
// Wild Pokémon give 2x; trainers' Pokémon give 2x times Gen 3's 1.5x trainer bonus = 3x. Percent
// of the normal amount; applied where the combat overhaul is on (not in the upstream test build).
#define ASCENSION_EXP_WILD_PERCENT    200
#define ASCENSION_EXP_TRAINER_PERCENT 300

// Retreat cost (F024, 0.5.0 playtest): a chosen switch costs the outgoing Pokémon this share of its
// max energy.
#define ASCENSION_RETREAT_COST_PERCENT 15

// Energy (owner playtest 0.10.0, D086: "too minor, it feels irrelevant"). A damaging move costs
// its power / ASCENSION_MOVE_COST_DIVISOR percent of max energy (was 6: Tackle 6%, now 10%), a
// status move ASCENSION_STATUS_COST_PERCENT (was 5); in battle, energy regenerates
// ASCENSION_REGEN_PERCENT of max per action time at Speed 100 (was 3). Lab and campaign alike.
// 0.10.0 playtest round 2 (D087: "still too low"): divisor 3 (Tackle 13%), status 10%, regen kept.
#define ASCENSION_MOVE_COST_DIVISOR    3
#define ASCENSION_STATUS_COST_PERCENT  10
#define ASCENSION_REGEN_PERCENT        2

// Boosts (D087: "All+ could be used constantly"). Spd+ or Pow+ costs this percent of the move's cost
// (was 150), All+ this percent (was 200). A heavy move cannot be All+ boosted at all.
#define ASCENSION_BOOST_ONE_PERCENT    200
#define ASCENSION_BOOST_BOTH_PERCENT   300

// The contest data the overhaul reuses (F015 talent data, F019 energy) is not shown as ribbons.
#define ASCENSION_CONTEST_FIELDS_REUSED (ASCENSION_MOVE_LIST || ASCENSION_COMBAT)

// F057 (D108): Pokéblocks are cut (D011). The Safari Zone uses the FRLG-style commands instead:
// BALL / BAIT / ROCK / RUN. Bait halves the catch rate and makes the Pokémon far less likely to flee
// while it eats; a Rock doubles the catch rate and the chance it flees while it is angry. The
// Pokéblock feeders do nothing. FALSE restores Emerald's BALL / POKéBLOCK / GO NEAR / RUN.
#define ASCENSION_SAFARI_BAIT_ROCK  TRUE
#define ASCENSION_SAFARI_FRLG_STYLE (IS_FRLG || ASCENSION_SAFARI_BAIT_ROCK)
// While the Pokémon eats bait its flee chance is divided by this; while angry, multiplied.
#define ASCENSION_SAFARI_BAIT_FLEE_DIVISOR 4
#define ASCENSION_SAFARI_ROCK_FLEE_MULTIPLIER 2

// F032c (D046-2): wild Pokémon rise with the party (half the gap to its median level, up to +10).
#define ASCENSION_WILD_SCALING  TRUE

// F038d (D057): a NEW GAME plays a short non-interactive montage after Birch's questions (START
// skips it), then a brief truck ride, then the F038a step-off in Littleroot. FALSE for either
// skips that part (both FALSE = the F038a start, stepping off the truck).
#define ASCENSION_OPENING_MONTAGE TRUE
#define ASCENSION_OPENING_TRUCK   TRUE

// F039c (D075-3): when the roaming Latios or Latias is met in the grass or on the water, its
// overworld sprite swoops in before the battle. FALSE: Emerald's plain roamer encounter.
#define ASCENSION_ROAMER_APPEARS  TRUE

#endif // GUARD_CONFIG_ASCENSION_H
