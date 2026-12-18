#ifndef GUARD_ASCENSION_MOVES_H
#define GUARD_ASCENSION_MOVES_H

#include "global.h"
#include "config/ascension.h"

// Pokémon Ascension F014: the battle move list (MAX_BATTLE_MOVES). Slots 0-3 are the saved moves;
// with ASCENSION_MOVE_LIST on, slots 4+ are filled when the Pokémon enters battle (until F015's
// move library: the species' most recent level-up moves it doesn't already know).
#if TESTING
extern bool8 gAscensionMoveListTestOverride;
extern bool8 gAscensionTalentGatesTestOverride;   // F027 gates in tests (off unless a test turns them on)
#define ASCENSION_TALENT_GATES (gAscensionTalentGatesTestOverride)
extern bool8 gAscensionCombatTestOverride;   // ASCENSION_COMBAT in tests (battle_lab.c)
#else
#define ASCENSION_TALENT_GATES TRUE
#endif
// Talent trees (F015, D027): generated ROM tables, see tools/ascension/talent_trees.py.
#define TALENT_MAX_CHOICES 4
struct TalentNode { u8 level; u8 count; u16 moves[TALENT_MAX_CHOICES]; };
struct TalentBranch { u8 nodeCount; const struct TalentNode *nodes; u8 role; };   // role: enum AscRole (F027)
// F066 (D116): `from` is the ability a node grows from (a growth line in the editor); ABILITY_NONE:
// it grows from the species' first ability. An unlocked node replaces the Pokémon's current ability
// only when it grows from it, so a hatched Pokémon keeps an inherited ability past other nodes.
struct TalentAbilityNode { u16 ability; u8 level; u8 role; u16 from; };   // F027 (D039-2)
// F065 (D115-3): an Egg only node's level: no level reaches it, only hatching with its move.
#define TALENT_LEVEL_EGG 255
// F065: egg moves the talent editor changed for a species (NULL: its upstream list). Ends with
// MOVE_UNAVAILABLE like gSpeciesInfo[].eggMoveLearnset. GetSpeciesEggMoves reads it first.
extern const u16 *const gAscEggMoves[];
const u16 *Ascension_EggMoves(u32 species);
// F048 (D097): node rules written by the talent editor (tools/ascension/talent_editor). A rule
// applies to the whole node (option TALENT_RULE_ALL_OPTIONS) or only while the branch's saved choice
// is `option`. TALENT_RULE_POINTS: `points` of `role` affinity replace the node's level tier and
// mastery pips. prereqs: moves the Pokémon must have unlocked (all, or any with TALENT_RULE_ANY); a
// move counts once its node was reached on the chosen option, even after it was upgraded.
// TALENT_RULE_FOLLOWS: the node continues the branch's fork (no new choice; the saved one picks).
#define TALENT_RULE_ANY         1
#define TALENT_RULE_POINTS      2
#define TALENT_RULE_FOLLOWS     4
#define TALENT_RULE_MAX_PREREQS 4
#define TALENT_RULE_ALL_OPTIONS 0xFF
struct TalentNodeRule { u8 branch; u8 node; u8 option; u8 flags; u8 role; u8 points; u16 prereqs[TALENT_RULE_MAX_PREREQS]; };
struct TalentTree { u8 branchCount; const struct TalentBranch *branches; u8 abilityCount; const struct TalentAbilityNode *abilities; u8 ruleCount; const struct TalentNodeRule *rules; };
bool32 Ascension_NodeFollowsFork(u32 species, u32 branch, u32 node);
extern const struct TalentTree gTalentTrees[];
// F049: a species' tree. Tests can swap up to two species' trees for test data.
// F058 (D109): while a loaded save is remapped, one species reads its older tree instead.
extern const struct TalentTree *gTalentTreeOld;
extern u16 gTalentTreeOldSpecies;
#if TESTING
#define ASC_TREE_TEST_OVERRIDES 2
extern const struct TalentTree *gTalentTreeTestOverride[ASC_TREE_TEST_OVERRIDES];
extern u16 gTalentTreeTestSpecies[ASC_TREE_TEST_OVERRIDES];
// F062b: tests of tree mechanics (forks, rules, upgrade chains) read every species' tree as it was
// in this tree version (from talent_history.h), since the current trees have none of those.
extern u8 gTalentTreeTestVersion;
#endif
const struct TalentTree *Ascension_OldTalentTree(u32 species, u32 version);   // NULL: unchanged since then
static inline const struct TalentTree *Ascension_Tree(u32 species)
{
    if (gTalentTreeOld != NULL && gTalentTreeOldSpecies == species)
        return gTalentTreeOld;
#if TESTING
    for (u32 i = 0; i < ASC_TREE_TEST_OVERRIDES; i++)
        if (gTalentTreeTestOverride[i] != NULL && gTalentTreeTestSpecies[i] == species)
            return gTalentTreeTestOverride[i];
    if (gTalentTreeTestVersion != 0)
    {
        const struct TalentTree *old = Ascension_OldTalentTree(species, gTalentTreeTestVersion);
        if (old != NULL)
            return old;
    }
#endif
    return &gTalentTrees[species];
}
#define ASC_TREE(species) Ascension_Tree(species)
struct Pokemon;
// F058 (D109): a species' tree as it was in earlier tree versions (generated talent_history.h).
struct TalentTreeHistory { u16 species; u16 firstVersion; u16 lastVersion; const struct TalentTree *tree; };
u32 Ascension_TalentTreeVersion(void);   // the version saves made with this ROM's trees are stamped with
void Ascension_RemapTalents(struct Pokemon *mon, const struct TalentTree *oldTree);
struct TalentGlobalMove { u16 move; u8 level; };   // level: the move's typical (median) learn level
extern const struct TalentGlobalMove *const gTalentGlobalChains[];
// F042 (D085-1): a node with its own gate (JSON "affinity"): it needs this role affinity instead of
// its level's tier, and no mastery pips. Mightyena's and Omniyena's Counter.
struct TalentGateOverride { u16 species; u8 branch; u8 node; u8 affinity; };
extern const struct TalentGateOverride gTalentGateOverrides[];
extern const u8 gTalentGateOverrideCount;
u32 Ascension_NodeNeedAffinity(u32 species, u32 branch, u32 node);   // the affinity a tree node needs
u32 Ascension_NodeNeedPips(u32 species, u32 branch, u32 node);       // the branch pips it needs

// Teaching a move (TM, tutor, egg) per D027.
enum TalentTeachResult
{
    TALENT_TEACH_JUMPED,        // in its own tree, ahead: the branch jumps to it
    TALENT_TEACH_JOINED,        // not in its own tree: it joins the global chain at that move
    TALENT_TEACH_ALREADY_KNOWN, // it is the branch's current move
    TALENT_TEACH_GROWN_PAST,    // in its own tree but already grown past it: refused
    TALENT_TEACH_NO_ROOM,       // would join a chain but has no free join slot
    TALENT_TEACH_CANNOT,        // move is in no tree or chain
    TALENT_TEACH_NEEDS_SLOT,    // would join a chain but the list is full: ask which move it replaces
    TALENT_TEACH_OTHER_PATH,    // F050: on a fork option the branch did not take: refused
};
// F050 (D098): requirement moves tracked for "learned vs skipped" (MON_DATA_ASC_SKIPPED bits).
#define ASC_MAX_TRACKED 10
s32 Ascension_TrackedMoveIndex(u32 species, u16 move);   // -1 when the species does not track it
// F050: an egg's inherited moves (those beyond its starting level-up moves) are granted like a TM.
void Ascension_GrantInheritedEggMoves(struct Pokemon *egg);
#define TALENT_MAX_JOINS 2
#define TALENT_SLOT_ASK 0xFF
// replaceSlot: when joining with a full list, the source (from BuildTalentList) of the move the
// joined chain replaces; TALENT_SLOT_ASK changes nothing and returns TALENT_TEACH_NEEDS_SLOT.
enum TalentTeachResult Ascension_TeachMove(struct Pokemon *mon, u16 move, u32 replaceSlot);
u16 Ascension_TakeCoreMastered(u32 partyIndex);   // F055: the Core move to announce at move end
bool32 Ascension_TreeHasPassed(struct Pokemon *mon, u16 move);   // F055: grown past it, or the other fork
// The battle move list. sources (optional, MAX_BATTLE_MOVES): where each move comes from:
// 0-31 a tree branch (or a join replacing it), 32+k joined chain k, then F055 Cores (ASC_CORE_SOURCE_*);
// TALENT_SLOT_ASK for empty places.
u32 Ascension_BuildTalentList(struct Pokemon *mon, u16 moves[MAX_BATTLE_MOVES], u8 *sources);
void Ascension_RefreshMoveCache(struct Pokemon *mon);
// D080: an HM learned once stays usable in the field (with its badge) even after the list grows past it.
// F042: evolution condition IF_KNOWS_MOVE_LINE. With a talent tree: a line it is using holds `move`
// and is at that node or later (an upgrade), or a joined chain grew through it. Classic: one of its
// four moves is `move`.
bool32 Ascension_KnowsMoveOrLineUpgrade(struct Pokemon *mon, u16 move);
// Field use: in its 4 saved moves, its 8-move list, or an HM it has learned.
bool32 Ascension_MonKnowsFieldMove(struct Pokemon *mon, u16 move);
// TRUE when this Pokémon's moves come from its talent tree (move library on, has a tree, not a Lab battle).
bool32 Ascension_UsesTalentTree(struct Pokemon *mon);
// Call right after an evolution sets the new species: carries TM jumps and choices over by move.
void Ascension_OnEvolve(struct Pokemon *mon, u32 oldSpecies);
// F046 (D095): giveBack FALSE (Shedinja's copy) clears a TM move that no longer fits without
// handing its TM back or queueing a message.
void Ascension_OnEvolveEx(struct Pokemon *mon, u32 oldSpecies, bool32 giveBack);
// F046: the next "X set Y aside to make room." message after an evolution; FALSE when none is left.
bool32 Ascension_NextSetAsideText(struct Pokemon *mon, u8 *dest);
// F061 (D113-12b): after evolving, each branch past a fork it never chose at (play style picked for
// now). FALSE when none is left. Call after Ascension_OnEvolve; the caller saves the player's pick.
struct TalentGrowth;
bool32 Ascension_NextEvolutionFork(struct Pokemon *mon, struct TalentGrowth *out);
void Ascension_FixActionAfterEvolve(u32 battler, u32 chosenMove);   // F042: its pending action after a mid-battle evolution
// F016: "Talent branch 2.\nGrows into X at Lv. 39." (or a branch point / TM path / "Fully grown.").
// FALSE (empty text) when the move is not from this Pokémon's talent tree.
bool32 Ascension_DescribeTalentMove(struct Pokemon *mon, u16 move, u8 *dest);
// Level-up growth (spec item 6). Start with *iter = 0 and call until FALSE: each TRUE is one branch
// (0-7) or joined chain (8+k) whose move changes on reaching `level`. count > 1 is a branch point:
// the player picks one of options[] (Ascension_SetTalentChoice) and its moves follow that pick.
struct TalentGrowth { u8 source; u8 count; u16 from; u16 options[TALENT_MAX_CHOICES]; };
bool32 Ascension_NextTalentGrowth(struct Pokemon *mon, u32 level, u32 *iter, struct TalentGrowth *out);

// F027 (D039): talent nodes unlock with the level, the branch role's affinity and the branch's
// mastery pips. A gate is that state; growth compares a "before" gate with the Pokémon's own.
struct AscGate { u8 level; u32 affinity; u8 pips[ASC_MAX_BRANCHES]; };   // F049: pips per branch
bool32 Ascension_GatesEqual(const struct AscGate *a, const struct AscGate *b);   // affinity and pips
u32 Ascension_GetBranchPips(struct Pokemon *mon, u32 branch);   // F049: a branch's mastery pips (0-7)
void Ascension_SetBranchPips(struct Pokemon *mon, u32 branch, u32 pips);
void Ascension_MonGate(struct Pokemon *mon, struct AscGate *gate);
bool32 Ascension_NextTalentGrowthFrom(struct Pokemon *mon, const struct AscGate *before, u32 level, u32 *iter, struct TalentGrowth *out);
// F067: growth from an affinity rise outside battle and level-ups (Bag role items, debug Role
// points): each move grown since `before` at the Pokémon's level. FALSE at once if any role fell.
bool32 Ascension_NextAffinityGrowth(struct Pokemon *mon, const struct AscGate *before, u32 *iter, struct TalentGrowth *out);
bool32 Ascension_AffinityNoFall(struct Pokemon *mon, const struct AscGate *before);   // F067: no role fell since `before`
// At a branch point, play style picks (D039-7): the option of the leading role, else of the
// branch's own role, else the saved choice. Returns the option index.
u32 Ascension_RoleGrowthOption(struct Pokemon *mon, const struct TalentGrowth *growth);
// F027 (D039-2): a talent-tree Pokémon's ability is its latest unlocked ability node (by level; the
// node's role affinity must reach its tier), else its species ability. ABILITY_NONE = no override.
u16 Ascension_TalentAbility(struct Pokemon *mon);
u16 Ascension_TalentAbilityAt(struct Pokemon *mon, const struct AscGate *gate);   // as above, under a gate
u16 Ascension_TalentAbilityWalk(struct Pokemon *mon, const struct AscGate *gate, u32 *taken);   // F066: + nodes grown through
// F028: the node a branch is on (gates and TM jumps included; -1 before its first), and the
// option taken at its branch points.
s32 Ascension_BranchCurrentNode(struct Pokemon *mon, u32 branch);
// F031 (D041-4): the Mega a stone makes of this Pokémon (Lv 50+; where there are two, its leading
// role picks); SPECIES_NONE if none. ITEM_NONE: whether it has any Mega at all (ignoring the level).
u32 Ascension_MegaTargetForStone(struct Pokemon *mon, u16 item);   // the Mega form this stone gives (D059-4)
// F039 (D059): temporary Megas, attunement and stabilisation.
void Ascension_OnMegaEvolved(u32 battler, u32 baseSpecies, u32 megaSpecies);
void Ascension_ClearMegaThisBattle(void);
u32 Ascension_MegaStabiliseTarget(struct Pokemon *mon, u16 item, bool32 battleEnd);
bool32 Ascension_TemporaryMegaRevert(u32 method, u32 currentSpecies, u32 changedSpecies);
void Ascension_SeasonCheckpointParty(void);   // special: dev checkpoints (D042)
void Ascension_SeasonMon(struct Pokemon *mon, bool32 fullMastery);
u32 Ascension_TrainerRole(u32 trainerId);
u32 Ascension_YinYangRole(u32 slot);   // D047: Tate & Liza's Pokémon, Assault and Defence in turn
#define ASC_TRAINER_ROLE_YIN_YANG_ID (ASC_ROLE_COUNT + 2)   // F032b: a gym leader's role (ASC_ROLE_COUNT balanced); else ASC_ROLE_COUNT + 1   // role growth as if played to its level
// Battle bookkeeping (player's party): the gate at battle start (or last growth shown), and move use.
void Ascension_ProgressionBattleStart(void);
void Ascension_GetGrowthSnapshot(u32 partyIndex, struct AscGate *gate);
void Ascension_TakeGrowthSnapshot(u32 partyIndex);
bool32 Ascension_GrowthPending(u32 partyIndex);   // the gate moved since the snapshot (no level-up needed)
void Ascension_CountMoveUse(u32 partyIndex, u16 move);
void Ascension_ProgressionBattleEnd(void);

struct Pokemon;
struct BattlePokemon;
// The move a tree branch gives at a level (MOVE_NONE before its first node), with the choice made
// at branch points (index into the node's options).
u16 Ascension_TalentBranchMove(u32 species, u32 branch, u32 level, u32 choice);
u32 Ascension_TalentBranchCount(u32 species);
// The option chosen at a branch's branch points (0-3), saved with the Pokémon (MON_DATA_TALENT_CHOICES).
u32 Ascension_GetTalentChoice(struct Pokemon *mon, u32 branch);
void Ascension_SetTalentChoice(struct Pokemon *mon, u32 branch, u32 choice);
u32 Ascension_FillExtraBattleMoves(struct Pokemon *mon, enum Move moves[MAX_BATTLE_MOVES], u8 pp[MAX_BATTLE_MOVES]);
// F028b (D044): the summary moves page's rows, grouped by role (a header row, then its moves).
#define ASC_SUMMARY_ROLE_ROW 0xFF00
#define ASC_SUMMARY_MAX_ROWS (MAX_BATTLE_MOVES + 3)
u32 Ascension_MoveRole(struct Pokemon *mon, u16 move);   // its talent branch's role (enum AscRole)
u32 Ascension_SummaryMoveRows(struct Pokemon *mon, u16 rows[ASC_SUMMARY_MAX_ROWS]);

#endif // GUARD_ASCENSION_MOVES_H
