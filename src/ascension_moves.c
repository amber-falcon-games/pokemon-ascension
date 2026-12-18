#include "global.h"
#include "item.h"
#include "ascension_relic_quest.h"
#include "ascension_solarush.h"
#include "ascension_moves.h"
#include "ascension_gear_spike.h"
#include "ascension_cores.h"
#include "battle.h"
#include "battle_setup.h"
#include "ascension_progression.h"
#include "battle_lab.h"
#include "move.h"
#include "party_menu.h"
#include "pokemon.h"
#include "string_util.h"
#include "constants/characters.h"
#include "constants/moves.h"
#include "constants/species.h"
#include "constants/tms_hms.h"
#ifdef ASC_TALENT_HEADER   // F048: the talent editor's playtest ROMs compile a draft tree (never the repo's file)
# include ASC_TALENT_HEADER   /* the space keeps scaninc from reading the macro as a path */
#else
#include "data/ascension/talent_trees.h"
#endif
#ifdef ASC_TALENT_HEADER   // F058: a draft tree's playtest ROM keeps no tree history
#define ASC_TALENT_TREE_VERSION 0
static const struct TalentTreeHistory gTalentTreeHistory[] = {{SPECIES_NONE, 0, 0, NULL}};
static const u16 gTalentTreeHistoryCount = 0;
#else
#include "data/ascension/talent_history.h"
#endif

EWRAM_DATA const struct TalentTree *gTalentTreeOld = NULL;
EWRAM_DATA u16 gTalentTreeOldSpecies = SPECIES_NONE;

#if TESTING
EWRAM_DATA bool8 gAscensionMoveListTestOverride = FALSE;
EWRAM_DATA bool8 gAscensionTalentGatesTestOverride = FALSE;
EWRAM_DATA const struct TalentTree *gTalentTreeTestOverride[ASC_TREE_TEST_OVERRIDES] = {NULL};
EWRAM_DATA u16 gTalentTreeTestSpecies[ASC_TREE_TEST_OVERRIDES] = {SPECIES_NONE};
EWRAM_DATA u8 gTalentTreeTestVersion = 0;
#endif

// F049 (D096): a branch's choice, TM jump and mastery pips live in its byte of the talent block.
u32 Ascension_GetTalentChoice(struct Pokemon *mon, u32 branch)
{
    return branch < ASC_MAX_BRANCHES ? ASC_TALENT_CHOICE(mon->box.ascTalent[branch]) : 0;
}

void Ascension_SetTalentChoice(struct Pokemon *mon, u32 branch, u32 choice)
{
    if (branch < ASC_MAX_BRANCHES)
        mon->box.ascTalent[branch] = ASC_TALENT_WITH_CHOICE(mon->box.ascTalent[branch], choice);
}

u32 Ascension_GetBranchPips(struct Pokemon *mon, u32 branch)
{
    return branch < ASC_MAX_BRANCHES ? ASC_TALENT_PIPS(mon->box.ascTalent[branch]) : 0;
}

void Ascension_SetBranchPips(struct Pokemon *mon, u32 branch, u32 pips)
{
    if (branch < ASC_MAX_BRANCHES)
        mon->box.ascTalent[branch] = ASC_TALENT_WITH_PIPS(mon->box.ascTalent[branch], min(pips, ASC_MAX_PIPS));
}

u32 Ascension_TalentBranchCount(u32 species)
{
    return species < NUM_SPECIES ? (*ASC_TREE(species)).branchCount : 0;
}

// F027 (D039): a node unlocks once the level reaches it, the branch role's affinity reaches the
// node's tier, and (for an upgrade, node 1+) the branch has enough mastery pips. Affinity and pips
// only ever grow (no respec), so a node, once reached, stays reached.
static const struct TalentGateOverride *TalentGateOverride(u32 species, u32 branch, u32 node)
{
    u32 i;
    for (i = 0; i < gTalentGateOverrideCount; i++)
        if (gTalentGateOverrides[i].species == species && gTalentGateOverrides[i].branch == branch
         && gTalentGateOverrides[i].node == node)
            return &gTalentGateOverrides[i];
    return NULL;
}

// F042 (D085-1): a node's own gate, else its level's tier and its index's pips.
static const struct TalentNodeRule *TalentPointsRule(u32 species, u32 branch, u32 node)
{
    u32 i;
    if (species >= NUM_SPECIES)
        return NULL;
    for (i = 0; i < (*ASC_TREE(species)).ruleCount; i++)
    {
        const struct TalentNodeRule *r = &(*ASC_TREE(species)).rules[i];
        if (r->branch == branch && r->node == node && (r->flags & TALENT_RULE_POINTS) && r->option == TALENT_RULE_ALL_OPTIONS)
            return r;
    }
    return NULL;
}

u32 Ascension_NodeNeedAffinity(u32 species, u32 branch, u32 node)
{
    const struct TalentGateOverride *o = TalentGateOverride(species, branch, node);
    const struct TalentNodeRule *r = TalentPointsRule(species, branch, node);
    if (r != NULL)
        return r->points;
    if (o != NULL)
        return o->affinity;
    if (species >= NUM_SPECIES || branch >= (*ASC_TREE(species)).branchCount || node >= (*ASC_TREE(species)).branches[branch].nodeCount)
        return 0;
    return Ascension_AffinityForLevel((*ASC_TREE(species)).branches[branch].nodes[node].level);
}

u32 Ascension_NodeNeedPips(u32 species, u32 branch, u32 node)
{
    if (TalentGateOverride(species, branch, node) != NULL || TalentPointsRule(species, branch, node) != NULL)
        return 0;
    return Ascension_PipsForNode(node);
}

// F049: the TM jump of every branch (node index + 1; 0 none), as read from the talent block.
struct AscJumps { u8 node[ASC_MAX_BRANCHES]; };
#define JUMP_NODE(jumps, branch) ((s32)(jumps)->node[branch] - 1)

// F048 (D097): editor node rules need the Pokémon's saved choices and TM jumps (prerequisites look
// at its other branches). Set by every caller that has a Pokémon before it asks for a branch node.
struct TalentRuleCtx { u8 talent[ASC_MAX_BRANCHES]; u16 skipped; u8 depth; bool8 valid; };
static EWRAM_DATA struct TalentRuleCtx sRuleCtx = {0};
static s32 TalentBranchNodeG(u32 species, u32 branch, const struct AscGate *gate, s32 minNode);

static void SetRuleCtx(struct Pokemon *mon)
{
    memcpy(sRuleCtx.talent, mon->box.ascTalent, sizeof(sRuleCtx.talent));
    sRuleCtx.skipped = GetMonData(mon, MON_DATA_ASC_SKIPPED);
    sRuleCtx.valid = TRUE;
}

static u32 CtxChoice(u32 branch)
{
    return ASC_TALENT_CHOICE(sRuleCtx.talent[branch]);
}

bool32 Ascension_NodeFollowsFork(u32 species, u32 branch, u32 node)
{
    u32 i;
    if (species >= NUM_SPECIES)
        return FALSE;
    for (i = 0; i < (*ASC_TREE(species)).ruleCount; i++)
    {
        const struct TalentNodeRule *r = &(*ASC_TREE(species)).rules[i];
        if (r->branch == branch && r->node == node && (r->flags & TALENT_RULE_FOLLOWS))
            return TRUE;
    }
    return FALSE;
}

// F050 (D098): the moves a species' requirements name, in the order they first appear in its rules
// (at most ASC_MAX_TRACKED). A direct grant that jumps over one of them marks it skipped
// (MON_DATA_ASC_SKIPPED, one bit per tracked move): a skipped move does not count as learned.
static u32 TrackedMoves(u32 species, u16 out[ASC_MAX_TRACKED])
{
    const struct TalentTree *tree;
    u32 i, k, j, n = 0;
    if (species >= NUM_SPECIES)
        return 0;
    tree = &(*ASC_TREE(species));
    for (i = 0; i < tree->ruleCount && n < ASC_MAX_TRACKED; i++)
    {
        for (k = 0; k < TALENT_RULE_MAX_PREREQS && tree->rules[i].prereqs[k] != MOVE_NONE && n < ASC_MAX_TRACKED; k++)
        {
            u16 m = tree->rules[i].prereqs[k];
            for (j = 0; j < n && out[j] != m; j++)
                ;
            if (j == n)
                out[n++] = m;
        }
    }
    if (ASCENSION_GEAR_SPIKE)   // F051 spike: moves a tutor requires are tracked too (after the rules' moves)
        n = AscGear_ExtraTrackedMoves(species, out, n, ASC_MAX_TRACKED);
    return n;
}

s32 Ascension_TrackedMoveIndex(u32 species, u16 move)
{
    u16 tracked[ASC_MAX_TRACKED];
    u32 n, i;
    if (move == MOVE_NONE)
        return -1;
    n = TrackedMoves(species, tracked);
    for (i = 0; i < n; i++)
        if (tracked[i] == move)
            return i;
    return -1;
}

// F050: the option a node shows on a path that took `choice` at the branch's fork.
static u16 NodeMoveOnPath(const struct TalentNode *nd, u32 choice)
{
    return nd->moves[choice % nd->count];
}

// F050: the first node of a branch with options (its fork), or -1.
static s32 BranchForkNode(const struct TalentBranch *br)
{
    s32 i;
    for (i = 0; i < br->nodeCount; i++)
        if (br->nodes[i].count > 1)
            return i;
    return -1;
}

// F048: a move "unlocked": a node holding it on the option the branch took has been reached (later
// upgrades of that branch keep it unlocked). F050: not a node a direct grant jumped over.
static bool32 TalentMoveUnlocked(u32 species, u16 move, const struct AscGate *gate)
{
    const struct TalentTree *tree = &(*ASC_TREE(species));
    u32 b, c;
    s32 k;
    bool32 found = FALSE;
    if (sRuleCtx.depth >= 4)   // the editor rejects cycles; this only bounds the search
        return FALSE;
    sRuleCtx.depth++;
    for (b = 0; b < tree->branchCount && !found; b++)
    {
        const struct TalentBranch *br = &tree->branches[b];
        s32 cur = -2;
        for (k = 0; k < br->nodeCount && !found; k++)
        {
            for (c = 0; c < br->nodes[k].count && !found; c++)
            {
                if (br->nodes[k].moves[c] != move)
                    continue;
                if (br->nodes[k].count > 1 && CtxChoice(b) % br->nodes[k].count != c)
                    continue;
                if (cur == -2)
                    cur = TalentBranchNodeG(species, b, gate, (s32)ASC_TALENT_JUMP(sRuleCtx.talent[b]) - 1);
                if (cur >= k && k < (s32)ASC_TALENT_JUMP(sRuleCtx.talent[b]) - 1)
                {
                    s32 t = Ascension_TrackedMoveIndex(species, move);
                    if (t >= 0 && (sRuleCtx.skipped & (1u << t)))
                        continue;   // jumped over, never learned
                }
                found = (cur >= k);
            }
        }
    }
    sRuleCtx.depth--;
    return found;
}

// F051 spike: whether a Pokémon learned a move, never had it, or a direct grant jumped over it.
enum AscLearnState Ascension_MoveLearnState(struct Pokemon *mon, u16 move)
{
    u32 species = GetMonData(mon, MON_DATA_SPECIES), i, n;
    u16 list[MAX_BATTLE_MOVES];
    u8 sources[MAX_BATTLE_MOVES];
    struct AscGate gate;
    bool32 learned, skipped;
    s32 t;
    if (!Ascension_UsesTalentTree(mon))
        return MonKnowsMove(mon, move) ? ASC_LEARN_LEARNED : ASC_LEARN_NEVER;
    Ascension_MonGate(mon, &gate);
    SetRuleCtx(mon);
    sRuleCtx.depth = 0;
    learned = TalentMoveUnlocked(species, move, &gate);
    t = Ascension_TrackedMoveIndex(species, move);
    skipped = (t >= 0 && (sRuleCtx.skipped & (1u << t)));
    if (learned)
        return ASC_LEARN_LEARNED;
    if (skipped)
        return ASC_LEARN_SKIPPED;
    n = Ascension_BuildTalentList(mon, list, sources);
    for (i = 0; i < n; i++)
        if (list[i] == move && sources[i] != ASC_CORE_SOURCE_WORN && sources[i] != ASC_CORE_SOURCE_WORN + 1)   // a worn Core's move is not learned
            return ASC_LEARN_LEARNED;
    return ASC_LEARN_NEVER;
}

// F048: the node's rules under a gate. *points: TRUE when a rule's role points replace the tier.
static bool32 TalentRulesMet(u32 species, u32 branch, s32 node, const struct AscGate *gate, bool32 *points)
{
    const struct TalentTree *tree = &(*ASC_TREE(species));
    u32 i, k;
    *points = FALSE;
    for (i = 0; i < tree->ruleCount; i++)
    {
        const struct TalentNodeRule *r = &tree->rules[i];
        if (r->branch != branch || r->node != node)
            continue;
        if (r->option != TALENT_RULE_ALL_OPTIONS && (!sRuleCtx.valid || CtxChoice(branch) != r->option))
            continue;
        if (r->flags & TALENT_RULE_POINTS)
        {
            *points = TRUE;
            if (ASCENSION_TALENT_GATES && Ascension_AffinityOf(gate->affinity, r->role) < r->points)
                return FALSE;
        }
        if (r->prereqs[0] != MOVE_NONE && sRuleCtx.valid)
        {
            bool32 any = FALSE, all = TRUE;
            for (k = 0; k < TALENT_RULE_MAX_PREREQS && r->prereqs[k] != MOVE_NONE; k++)
            {
                if (TalentMoveUnlocked(species, r->prereqs[k], gate))
                    any = TRUE;
                else
                    all = FALSE;
            }
            if ((r->flags & TALENT_RULE_ANY) ? !any : !all)
                return FALSE;
        }
    }
    return TRUE;
}

static bool32 TalentNodeOpen(u32 species, const struct TalentBranch *b, u32 branch, s32 node, const struct AscGate *gate)
{
    bool32 points;
    if (b->nodes[node].level > gate->level)
        return FALSE;
    if ((*ASC_TREE(species)).ruleCount != 0)
    {
        if (!TalentRulesMet(species, branch, node, gate, &points))
            return FALSE;
        if (points)
            return TRUE;
    }
    if (!ASCENSION_TALENT_GATES)
        return TRUE;
    return Ascension_AffinityOf(gate->affinity, b->role) >= Ascension_NodeNeedAffinity(species, branch, node)
        && gate->pips[branch] >= Ascension_NodeNeedPips(species, branch, node);
}

// The node a branch is on under a gate, never before minNode (a TM jump); -1 before its first node.
static s32 TalentBranchNodeG(u32 species, u32 branch, const struct AscGate *gate, s32 minNode)
{
    const struct TalentBranch *b = &(*ASC_TREE(species)).branches[branch];
    s32 i;
    for (i = 0; i < b->nodeCount && TalentNodeOpen(species, b, branch, i, gate); i++)
        ;
    i--;
    if (minNode > i)
        i = min(minNode, b->nodeCount - 1);
    return i;
}

// Level only (no affinity or mastery gates): for species-level questions.
static s32 TalentBranchNode(u32 species, u32 branch, u32 level, s32 minNode)
{
    const struct TalentBranch *b = &(*ASC_TREE(species)).branches[branch];
    s32 i;
    for (i = b->nodeCount - 1; i >= 0; i--)
        if (b->nodes[i].level <= level)
            break;
    if (minNode > i)
        i = min(minNode, b->nodeCount - 1);
    return i;
}

void Ascension_MonGate(struct Pokemon *mon, struct AscGate *gate)
{
    gate->level = GetMonData(mon, MON_DATA_LEVEL);
    gate->affinity = GetMonData(mon, MON_DATA_ASC_AFFINITY);
    for (u32 b = 0; b < ASC_MAX_BRANCHES; b++)
        gate->pips[b] = ASC_TALENT_PIPS(mon->box.ascTalent[b]);
}

bool32 Ascension_GatesEqual(const struct AscGate *a, const struct AscGate *b)
{
    return a->affinity == b->affinity && memcmp(a->pips, b->pips, sizeof(a->pips)) == 0;
}

static s32 MonBranchNode(struct Pokemon *mon, u32 species, u32 branch, const struct AscJumps *jumps)
{
    struct AscGate gate;
    Ascension_MonGate(mon, &gate);
    SetRuleCtx(mon);
    return TalentBranchNodeG(species, branch, &gate, JUMP_NODE(jumps, branch));
}

u16 Ascension_TalentBranchMove(u32 species, u32 branch, u32 level, u32 choice)
{
    s32 node;
    if (branch >= Ascension_TalentBranchCount(species))
        return MOVE_NONE;
    node = TalentBranchNode(species, branch, level, -1);
    if (node < 0)
        return MOVE_NONE;
    return (*ASC_TREE(species)).branches[branch].nodes[node].moves[choice % (*ASC_TREE(species)).branches[branch].nodes[node].count];
}

// Saved TM progress. F049: each branch's TM jump is in its talent-block byte (ASC_TALENT_JUMP).
// The two joined global chains stay in the contest data (contests are cut, D011/D027):
//  join 0 (chain + 1:6, position:7, slot:3)      -> Smart, Tough
//  join 1                                        -> Sheen, Cool/Beauty/Cute ribbon tiers (3+3+2 bits)
// and each slot's top 2 bits (32 branches) in spare bits (MON_DATA_ASC_JOIN_HI).
static struct AscJumps GetJumps(struct Pokemon *mon)
{
    struct AscJumps jumps;
    for (u32 b = 0; b < ASC_MAX_BRANCHES; b++)
        jumps.node[b] = ASC_TALENT_JUMP(mon->box.ascTalent[b]);
    return jumps;
}

static void SetJumps(struct Pokemon *mon, const struct AscJumps *jumps)
{
    for (u32 b = 0; b < ASC_MAX_BRANCHES; b++)
        mon->box.ascTalent[b] = ASC_TALENT_WITH_JUMP(mon->box.ascTalent[b], jumps->node[b]);
}

static u32 GetJoin(struct Pokemon *mon, u32 k)
{
    u32 hi = (GetMonData(mon, MON_DATA_ASC_JOIN_HI) >> (2 * k)) & 3;
    if (k == 0)
        return GetMonData(mon, MON_DATA_SMART) | (GetMonData(mon, MON_DATA_TOUGH) << 8) | (hi << 16);
    return GetMonData(mon, MON_DATA_SHEEN) | ((GetMonData(mon, MON_DATA_COOL_RIBBON) & 7) << 8)
         | ((GetMonData(mon, MON_DATA_BEAUTY_RIBBON) & 7) << 11) | ((GetMonData(mon, MON_DATA_CUTE_RIBBON) & 3) << 14) | (hi << 16);
}

static void SetJoin(struct Pokemon *mon, u32 k, u32 join)
{
    u32 a = join & 0xFF, b = (join >> 8) & 0xFF, r0 = (join >> 8) & 7, r1 = (join >> 11) & 7, r2 = (join >> 14) & 3;
    u32 hi = GetMonData(mon, MON_DATA_ASC_JOIN_HI);
    hi = (hi & ~(3u << (2 * k))) | (((join >> 16) & 3) << (2 * k));
    SetMonData(mon, MON_DATA_ASC_JOIN_HI, &hi);
    if (k == 0)
    {
        SetMonData(mon, MON_DATA_SMART, &a);
        SetMonData(mon, MON_DATA_TOUGH, &b);
        return;
    }
    SetMonData(mon, MON_DATA_SHEEN, &a);
    SetMonData(mon, MON_DATA_COOL_RIBBON, &r0);
    SetMonData(mon, MON_DATA_BEAUTY_RIBBON, &r1);
    SetMonData(mon, MON_DATA_CUTE_RIBBON, &r2);
}

#define JOIN_CHAIN(j) ((s32)((j) & 0x3F) - 1)   // -1: none
#define JOIN_POS(j)   (((j) >> 6) & 0x7F)
#define JOIN_SLOT(j)  (((j) >> 13) & 0x1F)   // 3 bits + 2 (F049)
#define MAKE_JOIN(chain, pos, slot) (((chain) + 1) | ((pos) << 6) | ((slot) << 13))

// On a joined global chain: the furthest move whose typical level it has reached, never before pos.
static u16 GlobalChainMove(u32 chain, u32 pos, u32 level)
{
    const struct TalentGlobalMove *c = gTalentGlobalChains[chain];
    u32 i = pos;
    while (c[i + 1].move != MOVE_NONE && c[i + 1].level <= level)
        i++;
    return c[i].move;
}

u32 Ascension_BuildTalentList(struct Pokemon *mon, u16 moves[MAX_BATTLE_MOVES], u8 *sources)
{
    u32 species = GetMonData(mon, MON_DATA_SPECIES), level = GetMonData(mon, MON_DATA_LEVEL);
    struct AscJumps jumps = GetJumps(mon);
    u32 n = Ascension_TalentBranchCount(species), i, k, count = 0;
    u16 list[MAX_BATTLE_MOVES + TALENT_MAX_JOINS + ASC_CORE_LIST_EXTRA] = {0};   // F055: worn and mastered Cores
    for (i = 0; i < n && i < MAX_BATTLE_MOVES; i++)
    {
        s32 node = MonBranchNode(mon, species, i, &jumps);
        if (node >= 0)
        {
            const struct TalentNode *nd = &(*ASC_TREE(species)).branches[i].nodes[node];
            list[i] = nd->moves[Ascension_GetTalentChoice(mon, i) % nd->count];
        }
    }
    for (k = 0; k < TALENT_MAX_JOINS; k++)
    {
        u32 join = GetJoin(mon, k);
        if (JOIN_CHAIN(join) < 0)
            continue;
        if (JOIN_SLOT(join) < n)
            list[JOIN_SLOT(join)] = GlobalChainMove(JOIN_CHAIN(join), JOIN_POS(join), level);
        else
            list[MAX_BATTLE_MOVES + k] = GlobalChainMove(JOIN_CHAIN(join), JOIN_POS(join), level);
    }
    // F055: Cores mastered off the tree, then the worn Cores (last, so a move the Pokémon already has
    // keeps its own place).
    AscCore_MasteredOffTree(mon, &list[ASC_CORE_SOURCE_MASTERED]);
    for (k = 0; k < 2; k++)
        list[ASC_CORE_SOURCE_WORN + k] = AscCore_WornMove(mon, k);
    for (i = 0; i < ARRAY_COUNT(list) && count < MAX_BATTLE_MOVES; i++)
    {
        u32 j;
        bool32 dup = (list[i] == MOVE_NONE);
        for (j = 0; j < count && !dup; j++)
            dup = (moves[j] == list[i]);
        if (!dup)
        {
            if (sources != NULL)
                sources[count] = i;
            moves[count++] = list[i];
        }
    }
    for (i = count; i < MAX_BATTLE_MOVES; i++)
    {
        if (sources != NULL)
            sources[i] = TALENT_SLOT_ASK;
        moves[i] = MOVE_NONE;
    }
    return count;
}

enum TalentTeachResult Ascension_TeachMove(struct Pokemon *mon, u16 move, u32 replaceSlot)
{
    u32 species = GetMonData(mon, MON_DATA_SPECIES), level = GetMonData(mon, MON_DATA_LEVEL);
    struct AscJumps jumps = GetJumps(mon);
    u32 n = Ascension_TalentBranchCount(species), b, k, c, choice;
    s32 node, cur, fork;

    // 1. In its own tree?
    for (b = 0; b < n; b++)
    {
        const struct TalentBranch *br = &(*ASC_TREE(species)).branches[b];
        for (node = 0; node < br->nodeCount; node++)
        {
            for (c = 0; c < br->nodes[node].count; c++)
            {
                if (br->nodes[node].moves[c] != move)
                    continue;
                cur = MonBranchNode(mon, species, b, &jumps);
                fork = BranchForkNode(br);
                choice = Ascension_GetTalentChoice(mon, b);
                // F050 (D098): past its fork, the branch keeps the option it took.
                if (fork >= 0 && cur >= fork && node >= fork && br->nodes[node].count > 1
                 && choice % br->nodes[node].count != c)
                    return TALENT_TEACH_OTHER_PATH;
                if (node > cur)
                {
                    u32 skipped = GetMonData(mon, MON_DATA_ASC_SKIPPED);
                    s32 k;
                    // The nodes between the active one and the grant are skipped, on the granted path.
                    for (k = cur + 1; k < node; k++)
                    {
                        s32 t = Ascension_TrackedMoveIndex(species, NodeMoveOnPath(&br->nodes[k], c));
                        if (t >= 0)
                            skipped |= 1u << t;
                    }
                    SetMonData(mon, MON_DATA_ASC_SKIPPED, &skipped);
                    jumps.node[b] = node + 1;
                    SetJumps(mon, &jumps);
                    Ascension_SetTalentChoice(mon, b, c);   // commits the fork on its path
                    return TALENT_TEACH_JUMPED;
                }
                if (node == cur && choice % br->nodes[node].count == c)
                    return TALENT_TEACH_ALREADY_KNOWN;
                return TALENT_TEACH_GROWN_PAST;
            }
        }
    }
    // 2. Join (or advance on) the global chain that holds it.
    for (c = 0; gTalentGlobalChains[c] != NULL; c++)
    {
        u32 pos;
        for (pos = 0; gTalentGlobalChains[c][pos].move != MOVE_NONE; pos++)
        {
            u32 freeSlot = TALENT_MAX_JOINS;
            if (gTalentGlobalChains[c][pos].move != move)
                continue;
            for (k = 0; k < TALENT_MAX_JOINS; k++)
            {
                u32 join = GetJoin(mon, k);
                if (JOIN_CHAIN(join) == (s32)c)
                {
                    u16 current = GlobalChainMove(c, JOIN_POS(join), level);
                    if (current == move)
                        return TALENT_TEACH_ALREADY_KNOWN;
                    if (pos <= JOIN_POS(join) || gTalentGlobalChains[c][pos].level <= level)
                        return TALENT_TEACH_GROWN_PAST;
                    SetJoin(mon, k, MAKE_JOIN(c, pos, JOIN_SLOT(join)));
                    return TALENT_TEACH_JUMPED;
                }
                if (JOIN_CHAIN(join) < 0 && freeSlot == TALENT_MAX_JOINS)
                    freeSlot = k;
            }
            if (freeSlot == TALENT_MAX_JOINS)
                return TALENT_TEACH_NO_ROOM;
            // A free battle-list place goes after the tree's branches.
            if (n + freeSlot < MAX_BATTLE_MOVES)
            {
                SetJoin(mon, freeSlot, MAKE_JOIN(c, pos, MAX_BATTLE_MOVES - 1));
                return TALENT_TEACH_JOINED;
            }
            // A full list: the player picks the move it replaces (a source from BuildTalentList).
            if (replaceSlot == TALENT_SLOT_ASK)
                return TALENT_TEACH_NEEDS_SLOT;
            if (replaceSlot >= MAX_BATTLE_MOVES)   // replacing a joined chain: take over that join
            {
                k = (replaceSlot - MAX_BATTLE_MOVES) % TALENT_MAX_JOINS;
                SetJoin(mon, k, MAKE_JOIN(c, pos, JOIN_SLOT(GetJoin(mon, k))));
            }
            else
            {
                SetJoin(mon, freeSlot, MAKE_JOIN(c, pos, replaceSlot));
            }
            return TALENT_TEACH_JOINED;
        }
    }
    return TALENT_TEACH_CANNOT;
}

// F055 (owner, 2026-12-16): a move on the Pokémon's own tree that its branch has already grown
// past (or whose fork it took the other way) cannot come back from a Move Core. Same test as
// Ascension_TeachMove's GROWN_PAST and OTHER_PATH, without changing anything.
bool32 Ascension_TreeHasPassed(struct Pokemon *mon, u16 move)
{
    u32 species = GetMonData(mon, MON_DATA_SPECIES);
    struct AscJumps jumps = GetJumps(mon);
    u32 n = Ascension_TalentBranchCount(species), b, c, choice;
    s32 node, cur, fork;
    for (b = 0; b < n; b++)
    {
        const struct TalentBranch *br = &(*ASC_TREE(species)).branches[b];
        for (node = 0; node < br->nodeCount; node++)
        {
            for (c = 0; c < br->nodes[node].count; c++)
            {
                if (br->nodes[node].moves[c] != move)
                    continue;
                cur = MonBranchNode(mon, species, b, &jumps);
                fork = BranchForkNode(br);
                choice = Ascension_GetTalentChoice(mon, b);
                if (fork >= 0 && cur >= fork && node >= fork && br->nodes[node].count > 1
                 && choice % br->nodes[node].count != c)
                    return TRUE;   // OTHER_PATH
                if (node > cur)
                    return FALSE;  // ahead: a Core can jump the branch to it
                return !(node == cur && choice % br->nodes[node].count == c);   // GROWN_PAST unless current
            }
        }
    }
    return FALSE;
}

bool32 Ascension_UsesTalentTree(struct Pokemon *mon)
{
    return ASCENSION_MOVE_LIST && Ascension_TalentBranchCount(GetMonData(mon, MON_DATA_SPECIES)) > 0
        && (!BattleLab_IsLabBattle() || BattleLab_TalentMoves());
}

bool32 Ascension_NextTalentGrowth(struct Pokemon *mon, u32 level, u32 *iter, struct TalentGrowth *out)
{
    struct AscGate before;
    if (level <= 1)
        return FALSE;
    Ascension_MonGate(mon, &before);
    before.level = level - 1;
    return Ascension_NextTalentGrowthFrom(mon, &before, level, iter, out);
}

bool32 Ascension_AffinityNoFall(struct Pokemon *mon, const struct AscGate *before)
{
    u32 now = GetMonData(mon, MON_DATA_ASC_AFFINITY), role;
    for (role = 0; role < ASC_ROLE_COUNT; role++)
        if (Ascension_AffinityOf(now, role) < Ascension_AffinityOf(before->affinity, role))
            return FALSE;
    return TRUE;
}

bool32 Ascension_NextAffinityGrowth(struct Pokemon *mon, const struct AscGate *before, u32 *iter, struct TalentGrowth *out)
{
    if (!Ascension_AffinityNoFall(mon, before))
        return FALSE;
    return Ascension_NextTalentGrowthFrom(mon, before, GetMonData(mon, MON_DATA_LEVEL), iter, out);
}

// One growth step: a branch (or joined chain) whose move under the Pokémon's gate at `level`
// differs from the move under `before`.
bool32 Ascension_NextTalentGrowthFrom(struct Pokemon *mon, const struct AscGate *before, u32 level, u32 *iter, struct TalentGrowth *out)
{
    u32 species = GetMonData(mon, MON_DATA_SPECIES), n = Ascension_TalentBranchCount(species);
    struct AscJumps jumps = GetJumps(mon);
    u32 hidden = 0, k, i;
    struct AscGate after;

    Ascension_MonGate(mon, &after);
    after.level = level;
    if (level <= 1 && Ascension_GatesEqual(before, &after))
        return FALSE;
    SetRuleCtx(mon);
    for (k = 0; k < TALENT_MAX_JOINS; k++)   // branches a joined chain replaced don't grow on screen
    {
        u32 join = GetJoin(mon, k);
        if (JOIN_CHAIN(join) >= 0 && JOIN_SLOT(join) < n)
            hidden |= 1u << JOIN_SLOT(join);
    }
    for (; *iter < MAX_BATTLE_MOVES + TALENT_MAX_JOINS; (*iter)++)
    {
        u32 src = *iter;
        if (src < MAX_BATTLE_MOVES)
        {
            const struct TalentBranch *br;
            s32 minNode, cur, prev;
            if (src >= n || (hidden & (1u << src)))
                continue;
            br = &(*ASC_TREE(species)).branches[src];
            minNode = JUMP_NODE(&jumps, src);
            cur = TalentBranchNodeG(species, src, &after, minNode);
            prev = TalentBranchNodeG(species, src, before, minNode);
            if (cur == prev || cur < 0)
                continue;
            out->source = src;
            out->count = br->nodes[cur].count;
            out->from = prev >= 0 ? br->nodes[prev].moves[Ascension_GetTalentChoice(mon, src) % br->nodes[prev].count] : MOVE_NONE;
            for (i = 0; i < TALENT_MAX_CHOICES; i++)
                out->options[i] = i < out->count ? br->nodes[cur].moves[i] : MOVE_NONE;
            // F048: a node continuing the fork asks nothing once the fork was reached: the saved
            // choice picks, and an option that does not change here is no growth. Jumping past the
            // fork in one step offers the fork with each option's move at this node.
            if (out->count > 1 && Ascension_NodeFollowsFork(species, src, cur))
            {
                s32 f;
                for (f = cur - 1; f >= 0 && (br->nodes[f].count == 1 || Ascension_NodeFollowsFork(species, src, f)); f--)
                    ;
                if (prev >= f && f >= 0)
                {
                    u16 to = br->nodes[cur].moves[Ascension_GetTalentChoice(mon, src) % br->nodes[cur].count];
                    if (to == out->from)
                        continue;
                    out->count = 1;
                    out->options[0] = to;
                    for (i = 1; i < TALENT_MAX_CHOICES; i++)
                        out->options[i] = MOVE_NONE;
                }
            }
        }
        else
        {
            u32 join = GetJoin(mon, src - MAX_BATTLE_MOVES);
            u16 from, to;
            if (JOIN_CHAIN(join) < 0)
                continue;
            from = GlobalChainMove(JOIN_CHAIN(join), JOIN_POS(join), before->level);
            to = GlobalChainMove(JOIN_CHAIN(join), JOIN_POS(join), level);
            if (from == to)
                continue;
            out->source = src;
            out->count = 1;
            out->from = from;
            out->options[0] = to;
            for (i = 1; i < TALENT_MAX_CHOICES; i++)
                out->options[i] = MOVE_NONE;
        }
        (*iter)++;
        return TRUE;
    }
    return FALSE;
}

static s32 NodeWithMove(const struct TalentBranch *br, u16 move)
{
    s32 i, c;
    for (i = 0; i < br->nodeCount; i++)
        for (c = 0; c < br->nodes[i].count; c++)
            if (br->nodes[i].moves[c] == move)
                return i;
    return -1;
}

// F046 (D095): a TM move that took a free place in the battle list keeps it only while the list has
// room. An evolution that adds branches can fill those places; the TM move then steps aside (its
// join is cleared) and, for a TM that is used up, the TM goes back to the Bag. A TM move the player
// put over a branch (a full list) keeps covering that branch. The earlier-taught join keeps a place.
static EWRAM_DATA u16 sSetAsideMoves[TALENT_MAX_JOINS] = {0};
static EWRAM_DATA u8 sSetAsideRefunded = 0;   // bit k: sSetAsideMoves[k]'s TM went back to the Bag
static EWRAM_DATA u8 sSetAsideToPc = 0;       // bit k: ... or to the PC (the Bag had no room for it)
// F061 (D113-12b): branches whose fork the evolved Pokémon is already past without ever having
// chosen (a new branch, or one whose old branch had no choice made): the evolution scene asks.
static EWRAM_DATA u32 sEvoForks = 0;
static EWRAM_DATA u16 sEvoForkFrom[MAX_BATTLE_MOVES] = {0};   // the move the branch had before evolving
static const u8 sText_SetAside[] = _("{STR_VAR_1} set {STR_VAR_2}\naside to make room.\p");
static const u8 sText_SetAsideTmPc[] = _("{STR_VAR_1} set {STR_VAR_2}\naside to make room.\pIts Core was sent\nto the PC.\p");
static const u8 sText_SetAsideTm[] = _("{STR_VAR_1} set {STR_VAR_2}\naside to make room.\pIts Core went back\nto the Bag.\p");

static bool32 TreeHasMove(u32 species, u16 move)
{
    u32 b;
    for (b = 0; b < Ascension_TalentBranchCount(species); b++)
        if (NodeWithMove(&(*ASC_TREE(species)).branches[b], move) >= 0)
            return TRUE;
    return FALSE;
}

// Spark Kindler's hatch move (F044, D090-5) is the ability's own move, not a TM: it never steps
// aside. If the evolved tree has it, the join is no longer needed; otherwise it keeps a free place
// or, with none left, covers the last branch as before F046.
static bool32 IsHatchMoveJoin(struct Pokemon *mon, u32 join)
{
    u16 move = gTalentGlobalChains[JOIN_CHAIN(join)][JOIN_POS(join)].move;
    return (move == MOVE_SPARK || move == MOVE_EMBER) && Ascension_MonHasSparkKindler(mon);
}

static void SetAsideJoins(struct Pokemon *mon, u32 nOld, u32 nNew, bool32 giveBack)
{
    u32 k, free = nNew < MAX_BATTLE_MOVES ? MAX_BATTLE_MOVES - nNew : 0;
    u32 species = GetMonData(mon, MON_DATA_SPECIES);
    for (k = 0; k < TALENT_MAX_JOINS; k++)
    {
        u32 join = GetJoin(mon, k);
        if (JOIN_CHAIN(join) < 0 || JOIN_SLOT(join) < nOld || !IsHatchMoveJoin(mon, join))
            continue;
        if (TreeHasMove(species, gTalentGlobalChains[JOIN_CHAIN(join)][JOIN_POS(join)].move))
            SetJoin(mon, k, 0);
        else if (free > 0)
            free--;
    }
    for (k = 0; k < TALENT_MAX_JOINS; k++)
    {
        u32 join = GetJoin(mon, k);
        u16 move;
        enum Item item;
        if (JOIN_CHAIN(join) < 0 || JOIN_SLOT(join) < nOld || IsHatchMoveJoin(mon, join))
            continue;   // no join, one the player put over a branch, or a hatch move (above)
        if (free > 0)
        {
            free--;
            continue;
        }
        move = gTalentGlobalChains[JOIN_CHAIN(join)][JOIN_POS(join)].move;   // the TM it was taught
        SetJoin(mon, k, 0);
        if (!giveBack)
            continue;
        sSetAsideMoves[k] = move;
        item = GetTMHMItemIdFromMoveId(move);
        if (item == ITEM_NONE || GetItemImportance(item))
            continue;
        if (AddBagItem(item, 1))
            sSetAsideRefunded |= 1u << k;
        else if (AddPCItem(item, 1))   // PR #87 review: 999 of that TM already in the Bag
            sSetAsideToPc |= 1u << k;
    }
}

// F061: the choice at branch b for a Pokémon on node cur: the options of the last node with options
// at or before cur (later nodes with one move follow every path).
static bool32 EvoForkGrowth(u32 species, u32 b, s32 cur, struct TalentGrowth *out)
{
    const struct TalentBranch *br = &(*ASC_TREE(species)).branches[b];
    s32 k;
    u32 c;
    for (k = min(cur, (s32)br->nodeCount - 1); k >= 0 && br->nodes[k].count <= 1; k--)
        ;
    if (k < 0)
        return FALSE;
    out->source = b;
    out->count = br->nodes[k].count;
    out->from = MOVE_NONE;
    for (c = 0; c < TALENT_MAX_CHOICES; c++)
        out->options[c] = c < br->nodes[k].count ? br->nodes[k].moves[c] : MOVE_NONE;
    return TRUE;
}

// Evolving keeps branch slots (the generator puts a pre-evolution's branches first), but a slot's
// nodes can differ between stages: carry each TM jump and branch choice over by move.
void Ascension_OnEvolveEx(struct Pokemon *mon, u32 oldSpecies, bool32 giveBack)
{
    u32 newSpecies = GetMonData(mon, MON_DATA_SPECIES);
    u32 nOld = Ascension_TalentBranchCount(oldSpecies), nNew = Ascension_TalentBranchCount(newSpecies);
    struct AscJumps jumps = GetJumps(mon), newJumps = {0};
    u32 b;

    if (giveBack)
    {
        for (b = 0; b < TALENT_MAX_JOINS; b++)
            sSetAsideMoves[b] = MOVE_NONE;
        sSetAsideRefunded = 0;
        sSetAsideToPc = 0;
    }
    if (giveBack)
        sEvoForks = 0;
    if (nNew == 0 || newSpecies == oldSpecies)
        return;
    for (b = 0; b < nNew && b < MAX_BATTLE_MOVES; b++)
    {
        const struct TalentBranch *nb = &(*ASC_TREE(newSpecies)).branches[b];
        s32 jumpNode = -1, oldCur = -1, newCur, newFork = BranchForkNode(nb);
        u16 curMove = MOVE_NONE;
        u32 choice = Ascension_GetTalentChoice(mon, b);
        bool32 chosen = FALSE;   // F061: the branch's choice means something on the new branch
        if (b < nOld)
        {
            const struct TalentBranch *ob = &(*ASC_TREE(oldSpecies)).branches[b];
            s32 oldJump = JUMP_NODE(&jumps, b), oldFork = BranchForkNode(ob);
            oldCur = MonBranchNode(mon, oldSpecies, b, &jumps);
            if (oldCur >= 0)
                curMove = ob->nodes[oldCur].moves[choice % ob->nodes[oldCur].count];
            chosen = (oldFork >= 0 && oldCur >= oldFork);
            if (oldJump >= 0)
            {
                s32 i;
                jumpNode = NodeWithMove(nb, curMove);
                // Not on the new branch: the furthest node at or below the old jump's level.
                for (i = nb->nodeCount - 1; i >= 0 && jumpNode < 0; i--)
                    if (nb->nodes[i].level <= ob->nodes[oldJump].level)
                        jumpNode = i;
            }
        }
        // F048 (D097): a move the branch already has stays learned on evolving, even where the
        // evolution's tree gates it later (Charmander's early move in Charizard's tree).
        if (curMove != MOVE_NONE)
        {
            s32 keep = NodeWithMove(nb, curMove);
            if (keep > jumpNode)
                jumpNode = keep;
        }
        if (jumpNode >= 0)
            newJumps.node[b] = jumpNode + 1;
        {
            struct AscGate gate;
            Ascension_MonGate(mon, &gate);
            SetRuleCtx(mon);
            newCur = TalentBranchNodeG(newSpecies, b, &gate, jumpNode);
        }
        if (b >= nOld)
        {
            Ascension_SetTalentChoice(mon, b, 0);
        }
        else if (newCur >= 0 && curMove != MOVE_NONE)
        {
            u32 c;
            for (c = 0; c < nb->nodes[newCur].count; c++)
                if (nb->nodes[newCur].moves[c] == curMove)
                {
                    Ascension_SetTalentChoice(mon, b, c);
                    chosen = TRUE;
                }
        }
        // F061: a fork the old branch's moves already settle (Torchic's Scratch, Quick Attack line
        // against Combusken's Scratch / Quick Attack fork) takes the option it had.
        if (!chosen && b < nOld && newFork >= 0 && newCur >= newFork)
        {
            const struct TalentBranch *ob = &(*ASC_TREE(oldSpecies)).branches[b];
            s32 k, j;
            u32 c;
            for (k = newCur; k >= newFork && !chosen; k--)
                for (c = 0; nb->nodes[k].count > 1 && c < nb->nodes[k].count && !chosen; c++)
                    for (j = 0; j <= oldCur && j < ob->nodeCount && !chosen; j++)
                        if (ob->nodes[j].moves[choice % ob->nodes[j].count] == nb->nodes[k].moves[c])
                        {
                            Ascension_SetTalentChoice(mon, b, c);
                            chosen = TRUE;
                        }
        }
        // F061: past a fork it never chose at: play style picks for now, and the scene asks.
        if (giveBack && newFork >= 0 && newCur >= newFork && !chosen)
        {
            struct TalentGrowth growth;
            if (EvoForkGrowth(newSpecies, b, newCur, &growth))
                Ascension_SetTalentChoice(mon, b, Ascension_RoleGrowthOption(mon, &growth));
            sEvoForks |= 1u << b;
            sEvoForkFrom[b] = curMove;
        }
    }
    for (; b < MAX_BATTLE_MOVES; b++)
        Ascension_SetTalentChoice(mon, b, 0);
    {   // F050: skipped moves keep their meaning by move in the new species' list
        u16 tracked[ASC_MAX_TRACKED];
        u32 nt = TrackedMoves(oldSpecies, tracked), oldBits = GetMonData(mon, MON_DATA_ASC_SKIPPED), newBits = 0, t;
        for (t = 0; t < nt; t++)
        {
            s32 to = Ascension_TrackedMoveIndex(newSpecies, tracked[t]);
            if ((oldBits & (1u << t)) && to >= 0)
                newBits |= 1u << to;
        }
        SetMonData(mon, MON_DATA_ASC_SKIPPED, &newBits);
    }
    SetJumps(mon, &newJumps);
    SetAsideJoins(mon, nOld, nNew, giveBack);
    AscCore_OnEvolve(mon, oldSpecies);   // F055
    Ascension_RefreshMoveCache(mon);
}

void Ascension_OnEvolve(struct Pokemon *mon, u32 oldSpecies)
{
    Ascension_OnEvolveEx(mon, oldSpecies, TRUE);
}

bool32 Ascension_NextEvolutionFork(struct Pokemon *mon, struct TalentGrowth *out)
{
    u32 species = GetMonData(mon, MON_DATA_SPECIES), b;
    struct AscJumps jumps = GetJumps(mon);
    while (sEvoForks != 0)
    {
        b = __builtin_ctz(sEvoForks);
        sEvoForks &= ~(1u << b);
        if (b >= Ascension_TalentBranchCount(species))
            continue;
        if (EvoForkGrowth(species, b, MonBranchNode(mon, species, b, &jumps), out))
        {
            out->from = sEvoForkFrom[b];
            return TRUE;
        }
    }
    return FALSE;
}

// ---- F058 (D109): carry talent progress over when a species' tree changes between versions ----
// A save remembers the tree version it was made with. On load, each stored Pokémon whose species'
// tree changed since then is remapped automatically, without asking (the owner: no flood of choices):
//  1. the same move: an old branch whose current move is on a new branch keeps it there (choice,
//     mastery pips; a TM-style jump holds the node if the gates alone would not reach it);
//  2. the closest match: else the furthest move it had learned on that branch that the new branch
//     still has, else a new branch with a move of the same type as its current move (role breaks ties);
//  3. last resort: a new branch nothing matches starts from what the Pokémon's level, affinity and
//     mastery reach today ("pulled back"); the next level-up carries on from there.
// Each old branch is used once, best matches first. A fork's choice comes from the matched move,
// else a move the old branch had at that fork, else the Pokémon's play style (as at a level-up).
#define REMAP_EXACT 4000
#define REMAP_PATH  2000
#define REMAP_TYPE  200
#define REMAP_ROLE  100
#define REMAP_MAX_NODES 8

struct AscOldBranch { u16 path[REMAP_MAX_NODES]; u8 pathCount; u8 pips; u8 role; };
struct AscRemapState
{
    struct AscOldBranch old[ASC_MAX_BRANCHES];
    s8 from[ASC_MAX_BRANCHES];      // new branch -> old branch (-1: none)
    s8 keepNode[ASC_MAX_BRANCHES];  // new branch: the node holding the matched move (-1: none)
    u8 keepOption[ASC_MAX_BRANCHES];
    bool8 used[ASC_MAX_BRANCHES];
};
static EWRAM_DATA struct AscRemapState sRemap = {0};

u32 Ascension_TalentTreeVersion(void)
{
    return ASC_TALENT_TREE_VERSION;
}

const struct TalentTree *Ascension_OldTalentTree(u32 species, u32 version)
{
    u32 i;
    for (i = 0; i < gTalentTreeHistoryCount; i++)
        if (gTalentTreeHistory[i].species == species && gTalentTreeHistory[i].firstVersion <= version
         && version <= gTalentTreeHistory[i].lastVersion)
            return gTalentTreeHistory[i].tree;
    return NULL;
}

static bool32 BranchFindMove(const struct TalentBranch *br, u16 move, s32 *node, u32 *option)
{
    s32 k;
    u32 c;
    if (move == MOVE_NONE)
        return FALSE;
    for (k = 0; k < br->nodeCount; k++)
        for (c = 0; c < br->nodes[k].count; c++)
            if (br->nodes[k].moves[c] == move)
            {
                *node = k;
                *option = c;
                return TRUE;
            }
    return FALSE;
}

static bool32 BranchHasType(const struct TalentBranch *br, u32 type)
{
    s32 k;
    u32 c;
    for (k = 0; k < br->nodeCount; k++)
        for (c = 0; c < br->nodes[k].count; c++)
            if (GetMoveType(br->nodes[k].moves[c]) == type)
                return TRUE;
    return FALSE;
}

// How well old branch `o` matches new branch `nb` (-1: not at all), and the node it keeps.
static s32 RemapScore(const struct AscOldBranch *o, const struct TalentBranch *nb, u32 oldIndex, u32 newIndex, s32 *keepNode, u32 *keepOption)
{
    s32 j, score = -1;
    *keepNode = -1;
    *keepOption = 0;
    if (o->pathCount == 0)
        return -1;   // nothing reached on it: nothing to carry
    for (j = o->pathCount - 1; j >= 0 && score < 0; j--)
        if (BranchFindMove(nb, o->path[j], keepNode, keepOption))
            score = (j == o->pathCount - 1 ? REMAP_EXACT : REMAP_PATH) + j * 10;
    if (score < 0)
    {
        if (!BranchHasType(nb, GetMoveType(o->path[o->pathCount - 1])))
            return -1;
        score = REMAP_TYPE + (nb->role == o->role ? REMAP_ROLE : 0);
    }
    return score + (oldIndex == newIndex ? 5 : 0);
}

// The option a new branch's forks take: the matched move's, else one the old branch had, else play style.
static u32 RemapChoice(struct Pokemon *mon, u32 species, u32 b)
{
    const struct TalentBranch *nb = &(*ASC_TREE(species)).branches[b];
    s32 fork = BranchForkNode(nb), k, j;
    u32 c;
    struct TalentGrowth growth;
    if (fork < 0)
        return 0;
    if (sRemap.keepNode[b] >= 0 && nb->nodes[sRemap.keepNode[b]].count > 1)
        return sRemap.keepOption[b];
    if (sRemap.from[b] >= 0)
    {
        const struct AscOldBranch *o = &sRemap.old[sRemap.from[b]];
        for (j = o->pathCount - 1; j >= 0; j--)
            for (k = fork; k < nb->nodeCount; k++)
                for (c = 0; nb->nodes[k].count > 1 && c < nb->nodes[k].count; c++)
                    if (nb->nodes[k].moves[c] == o->path[j])
                        return c;
    }
    growth.source = b;
    growth.count = nb->nodes[fork].count;
    growth.from = MOVE_NONE;
    for (c = 0; c < TALENT_MAX_CHOICES; c++)
        growth.options[c] = c < nb->nodes[fork].count ? nb->nodes[fork].moves[c] : MOVE_NONE;
    Ascension_SetTalentChoice(mon, b, 0);   // RoleGrowthOption's last fallback reads the saved choice
    return Ascension_RoleGrowthOption(mon, &growth);
}

void Ascension_RemapTalents(struct Pokemon *mon, const struct TalentTree *oldTree)
{
    u32 species = GetMonData(mon, MON_DATA_SPECIES), nOld, nNew, b, n, t;
    u16 tracked[ASC_MAX_TRACKED];
    u16 skippedMoves[ASC_MAX_TRACKED];
    u32 nSkipped = 0, nt, bits, newBits = 0;
    struct AscJumps jumps = GetJumps(mon), newJumps = {0};
    struct AscGate gate;

    if (oldTree == NULL || species == SPECIES_NONE || species >= NUM_SPECIES || !ASCENSION_MOVE_LIST)
        return;
    nOld = min(oldTree->branchCount, ASC_MAX_BRANCHES);
    memset(&sRemap, 0, sizeof(sRemap));

    // Where the Pokémon was, read with the old tree.
    gTalentTreeOld = oldTree;
    gTalentTreeOldSpecies = species;
    nt = TrackedMoves(species, tracked);
    bits = GetMonData(mon, MON_DATA_ASC_SKIPPED);
    for (t = 0; t < nt; t++)
        if (bits & (1u << t))
            skippedMoves[nSkipped++] = tracked[t];
    for (b = 0; b < nOld; b++)
    {
        const struct TalentBranch *ob = &oldTree->branches[b];
        u32 choice = Ascension_GetTalentChoice(mon, b);
        s32 cur = MonBranchNode(mon, species, b, &jumps), k;
        struct AscOldBranch *o = &sRemap.old[b];
        for (k = 0; k <= cur && o->pathCount < REMAP_MAX_NODES; k++)
        {
            u16 move = NodeMoveOnPath(&ob->nodes[k], choice);
            if (k < JUMP_NODE(&jumps, b))   // a node a TM jump skipped was never learned (Codex, PR #110)
            {
                s32 ti = Ascension_TrackedMoveIndex(species, move);
                if (ti >= 0 && (bits & (1u << ti)))
                    continue;
            }
            o->path[o->pathCount++] = move;
        }
        o->pips = Ascension_GetBranchPips(mon, b);
        o->role = ob->role;
    }
    gTalentTreeOld = NULL;
    gTalentTreeOldSpecies = SPECIES_NONE;

    // Best matches first, each old branch and each new branch once.
    nNew = min(Ascension_TalentBranchCount(species), ASC_MAX_BRANCHES);
    for (n = 0; n < ASC_MAX_BRANCHES; n++)
    {
        sRemap.from[n] = -1;
        sRemap.keepNode[n] = -1;
    }
    for (;;)
    {
        s32 best = -1, bestOld = -1, bestNew = -1, bestNode = -1, node;
        u32 bestOption = 0, option;
        for (n = 0; n < nNew; n++)
        {
            if (sRemap.from[n] >= 0)
                continue;
            for (b = 0; b < nOld; b++)
            {
                s32 score;
                if (sRemap.used[b])
                    continue;
                score = RemapScore(&sRemap.old[b], &(*ASC_TREE(species)).branches[n], b, n, &node, &option);
                if (score > best)
                {
                    best = score;
                    bestOld = b;
                    bestNew = n;
                    bestNode = node;
                    bestOption = option;
                }
            }
        }
        if (best < 0)
            break;
        sRemap.used[bestOld] = TRUE;
        sRemap.from[bestNew] = bestOld;
        sRemap.keepNode[bestNew] = bestNode;
        sRemap.keepOption[bestNew] = bestOption;
    }

    // The new talent block: pips follow the match, choices as above, no jumps yet.
    for (b = 0; b < ASC_MAX_BRANCHES; b++)
        mon->box.ascTalent[b] = 0;
    for (b = 0; b < nNew; b++)
    {
        Ascension_SetBranchPips(mon, b, sRemap.from[b] >= 0 ? sRemap.old[sRemap.from[b]].pips : 0);
        Ascension_SetTalentChoice(mon, b, RemapChoice(mon, species, b));
    }
    // Skipped moves keep their meaning by move.
    nt = TrackedMoves(species, tracked);
    for (t = 0; t < nSkipped; t++)
    {
        s32 to = Ascension_TrackedMoveIndex(species, skippedMoves[t]);
        if (to >= 0)
            newBits |= 1u << to;
    }
    SetMonData(mon, MON_DATA_ASC_SKIPPED, &newBits);
    // A matched move the gates alone would not reach is held by a jump (never lost).
    Ascension_MonGate(mon, &gate);
    SetRuleCtx(mon);
    for (b = 0; b < nNew; b++)
        if (sRemap.keepNode[b] >= 0 && TalentBranchNodeG(species, b, &gate, -1) < sRemap.keepNode[b])
            newJumps.node[b] = sRemap.keepNode[b] + 1;
    SetJumps(mon, &newJumps);
    // A taught move that loses its free place goes back as on evolving (no message on loading).
    SetAsideJoins(mon, nOld, nNew, TRUE);
    // A taught move the player put over a branch follows that branch to its new place; if the
    // branch is gone it takes a free place (or, with none, covers the last branch as before F046).
    for (t = 0; t < TALENT_MAX_JOINS; t++)
    {
        u32 join = GetJoin(mon, t), slot;
        if (JOIN_CHAIN(join) < 0 || JOIN_SLOT(join) >= nOld)
            continue;
        slot = nNew < MAX_BATTLE_MOVES ? MAX_BATTLE_MOVES - 1 : nNew - 1;
        for (n = 0; n < nNew; n++)
            if (sRemap.from[n] == (s32)JOIN_SLOT(join))
                slot = n;
        SetJoin(mon, t, MAKE_JOIN(JOIN_CHAIN(join), JOIN_POS(join), slot));
    }
    for (t = 0; t < TALENT_MAX_JOINS; t++)
        sSetAsideMoves[t] = MOVE_NONE;
    sSetAsideRefunded = 0;
    sSetAsideToPc = 0;
    Ascension_RefreshMoveCache(mon);
}

// F050 (D098): a move the egg inherited (in its moves but not among the level-up moves it starts
// with) is granted like a TM: on its tree the hatchling starts at that node, skipping and committing
// as a TM would; otherwise it joins the move's global chain. Eligibility and inheritance are
// unchanged (daycare.c decides which moves the egg has).
void Ascension_GrantInheritedEggMoves(struct Pokemon *egg)
{
    u32 species = GetMonData(egg, MON_DATA_SPECIES), level = GetMonData(egg, MON_DATA_LEVEL), i, j;
    const struct LevelUpMove *learnset;
    if (!ASCENSION_MOVE_LIST || Ascension_TalentBranchCount(species) == 0)
        return;
    learnset = GetSpeciesLevelUpLearnset(species);
    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        u16 move = GetMonData(egg, MON_DATA_MOVE1 + i);
        bool32 starting = FALSE;
        if (move == MOVE_NONE)
            continue;
        for (j = 0; learnset[j].move != LEVEL_UP_MOVE_END && !starting; j++)
            starting = (learnset[j].move == move && learnset[j].level <= level);
        if (!starting)
            Ascension_TeachMove(egg, move, TALENT_SLOT_ASK);
    }
}

bool32 Ascension_NextSetAsideText(struct Pokemon *mon, u8 *dest)
{
    u32 k;
    for (k = 0; k < TALENT_MAX_JOINS; k++)
    {
        if (sSetAsideMoves[k] == MOVE_NONE)
            continue;
        GetMonNickname(mon, gStringVar1);
        StringCopy(gStringVar2, GetMoveName(sSetAsideMoves[k]));
        if (sSetAsideRefunded & (1u << k))
            StringExpandPlaceholders(dest, sText_SetAsideTm);
        else if (sSetAsideToPc & (1u << k))
            StringExpandPlaceholders(dest, sText_SetAsideTmPc);
        else
            StringExpandPlaceholders(dest, sText_SetAside);
        sSetAsideMoves[k] = MOVE_NONE;
        return TRUE;
    }
    return FALSE;
}

bool32 Ascension_MonKnowsFieldMove(struct Pokemon *mon, u16 move)
{
    u16 list[MAX_BATTLE_MOVES];
    u32 i, count;
    if (MonKnowsMove(mon, move))
        return TRUE;
    if (!Ascension_UsesTalentTree(mon))
        return FALSE;
    count = Ascension_BuildTalentList(mon, list, NULL);
    for (i = 0; i < count; i++)
    {
        if (list[i] == move)
            return TRUE;
    }
    return FALSE;
}

// F042 (D084): "knows Counter or an upgraded move in Counter's line" (Mightyena -> Omniyena).
bool32 Ascension_KnowsMoveOrLineUpgrade(struct Pokemon *mon, u16 move)
{
    u32 species, level, n, b, k, hidden = 0;
    struct AscJumps jumps;

    if (move == MOVE_NONE)
        return FALSE;
    if (!Ascension_UsesTalentTree(mon))
        return MonKnowsMove(mon, move);
    species = GetMonData(mon, MON_DATA_SPECIES);
    level = GetMonData(mon, MON_DATA_LEVEL);
    jumps = GetJumps(mon);
    n = Ascension_TalentBranchCount(species);
    // A joined global chain: it counts once it has grown to the move or past it (and joined before it).
    for (k = 0; k < TALENT_MAX_JOINS; k++)
    {
        u32 join = GetJoin(mon, k), pos, at;
        const struct TalentGlobalMove *c;
        if (JOIN_CHAIN(join) < 0)
            continue;
        if (JOIN_SLOT(join) < n)
            hidden |= 1u << JOIN_SLOT(join);   // the branch it replaced is not being used
        c = gTalentGlobalChains[JOIN_CHAIN(join)];
        for (at = JOIN_POS(join); c[at + 1].move != MOVE_NONE && c[at + 1].level <= level; at++)
            ;
        for (pos = 0; c[pos].move != MOVE_NONE && c[pos].move != move; pos++)
            ;
        if (c[pos].move == move && pos >= JOIN_POS(join) && at >= pos)
            return TRUE;
    }
    // A tree branch holding the move: on its node with that option, or on a later node (an upgrade).
    for (b = 0; b < n && b < MAX_BATTLE_MOVES; b++)
    {
        const struct TalentBranch *br = &(*ASC_TREE(species)).branches[b];
        s32 node, cur;
        if (hidden & (1u << b))
            continue;
        node = NodeWithMove(br, move);
        if (node < 0)
            continue;
        cur = MonBranchNode(mon, species, b, &jumps);
        if (cur > node)
            return TRUE;
        if (cur == node && br->nodes[node].moves[Ascension_GetTalentChoice(mon, b) % br->nodes[node].count] == move)
            return TRUE;
    }
    return FALSE;
}

// Keeps the saved 4 move slots a cache of the first four tree moves (PP kept for unchanged moves).
void Ascension_RefreshMoveCache(struct Pokemon *mon)
{
    u16 list[MAX_BATTLE_MOVES];
    u32 i;
    if (!Ascension_UsesTalentTree(mon))
        return;
    Ascension_BuildTalentList(mon, list, NULL);
    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        u32 move = list[i], pp;
        if (GetMonData(mon, MON_DATA_MOVE1 + i) == move)
            continue;
        pp = move != MOVE_NONE ? GetMovePP(move) : 0;
        SetMonData(mon, MON_DATA_MOVE1 + i, &move);
        SetMonData(mon, MON_DATA_PP1 + i, &pp);
    }
}

// Builds the battle move list (and PP). With a talent tree, every branch contributes its current
// move (D027: no custom slots), and the saved 4 move slots are refreshed as a cache of the first
// four so menus and upstream code stay in step. Without one, F014's rule: slots 4+ get the most
// recent level-up moves not already known. Returns the number of moves.
u32 Ascension_FillExtraBattleMoves(struct Pokemon *mon, enum Move moves[MAX_BATTLE_MOVES], u8 pp[MAX_BATTLE_MOVES])
{
    u32 count = MAX_MON_MOVES, i, j, level, species;
    const struct LevelUpMove *learnset;
    s32 last;

    for (i = MAX_MON_MOVES; i < MAX_BATTLE_MOVES; i++)
    {
        moves[i] = MOVE_NONE;
        pp[i] = 0;
    }
    if (!ASCENSION_MOVE_LIST)
        return MAX_MON_MOVES;

    if (Ascension_RQ_OpponentMoves(mon, moves, pp, &count))   // F035 (D077): Iron Valiant's quest moves
        return count;
    species = GetMonData(mon, MON_DATA_SPECIES);
    level = GetMonData(mon, MON_DATA_LEVEL);
    // Lab battles keep the scenario's hand-set moves (plus F014 extras) so scenarios test what they
    // set, unless the Lab's Moves rule is "Tree".
    if (Ascension_UsesTalentTree(mon))
    {
        u16 list[MAX_BATTLE_MOVES];
        count = Ascension_BuildTalentList(mon, list, NULL);
        for (i = 0; i < MAX_BATTLE_MOVES; i++)
            moves[i] = list[i];
        for (i = 0; i < MAX_BATTLE_MOVES; i++)
        {
            if (i >= count)
                moves[i] = MOVE_NONE;
            pp[i] = moves[i] != MOVE_NONE ? GetMovePP(moves[i]) : 0;
        }
        for (i = 0; i < MAX_MON_MOVES; i++)   // keep the saved slots as a cache of the first four
        {
            u32 move = moves[i], movePp = pp[i];
            SetMonData(mon, MON_DATA_MOVE1 + i, &move);
            SetMonData(mon, MON_DATA_PP1 + i, &movePp);
        }
        return count;
    }

    learnset = GetSpeciesLevelUpLearnset(species);
    for (last = 0; learnset[last].move != LEVEL_UP_MOVE_END && learnset[last].level <= level; last++)
        ;
    // Most recent first: walk back from the highest level the Pokémon has reached.
    for (last = last - 1; last >= 0 && count < MAX_BATTLE_MOVES; last--)
    {
        enum Move move = learnset[last].move;
        bool32 known = (move == MOVE_NONE);
        for (j = 0; j < count && !known; j++)
            if (moves[j] == move)
                known = TRUE;
        if (known)
            continue;
        moves[count] = move;
        pp[count] = GetMovePP(move);
        count++;
    }
    return count;
}

// F016: the talent page of the in-battle move info (L, then L again).
static u8 *AppendLevel(u8 *dest, u32 level)
{
    if (level == TALENT_LEVEL_EGG)   // F065: an Egg only node
        return StringAppend(dest, COMPOUND_STRING("Egg"));
    dest = StringAppend(dest, COMPOUND_STRING("Lv. "));
    return ConvertIntToDecimalStringN(dest, level, STR_CONV_MODE_LEFT_ALIGN, 3);
}


bool32 Ascension_DescribeTalentMove(struct Pokemon *mon, u16 move, u8 *dest)
{
    u16 list[MAX_BATTLE_MOVES];
    u8 sources[MAX_BATTLE_MOVES];
    u32 species = GetMonData(mon, MON_DATA_SPECIES), level = GetMonData(mon, MON_DATA_LEVEL);
    u32 i, count;

    *dest = EOS;
    if (!Ascension_UsesTalentTree(mon))
        return FALSE;
    count = Ascension_BuildTalentList(mon, list, sources);
    for (i = 0; i < count && list[i] != move; i++)
        ;
    if (i == count)
        return FALSE;
    // A joined chain: the slot's source is the join itself, or a branch slot a join replaced.
    {
        u32 k;
        for (k = 0; k < TALENT_MAX_JOINS; k++)
        {
            u32 join = GetJoin(mon, k), pos;
            const struct TalentGlobalMove *c;
            if (JOIN_CHAIN(join) < 0 || GlobalChainMove(JOIN_CHAIN(join), JOIN_POS(join), level) != move)
                continue;
            c = gTalentGlobalChains[JOIN_CHAIN(join)];
            for (pos = JOIN_POS(join); c[pos].move != move; pos++)
                ;
            dest = StringAppend(dest, COMPOUND_STRING("Talent path from a Core.\n"));
            if (c[pos + 1].move == MOVE_NONE)
                StringAppend(dest, COMPOUND_STRING("Fully grown."));
            else
            {
                dest = StringAppend(dest, COMPOUND_STRING("Next: ??? at "));   // D036-6: future moves stay hidden
                dest = AppendLevel(dest, c[pos + 1].level);
                StringAppend(dest, COMPOUND_STRING("."));
            }
            return TRUE;
        }
    }
    if (sources[i] < Ascension_TalentBranchCount(species))
    {
        u32 b = sources[i];
        const struct TalentBranch *br = &(*ASC_TREE(species)).branches[b];
        struct AscJumps jumps = GetJumps(mon);
        s32 cur = MonBranchNode(mon, species, b, &jumps);
        dest = StringAppend(dest, COMPOUND_STRING("Talent branch "));
        dest = ConvertIntToDecimalStringN(dest, b + 1, STR_CONV_MODE_LEFT_ALIGN, 1);
        dest = StringAppend(dest, COMPOUND_STRING(".\n"));
        // F048: after a fork, a continuation shows only the option taken; one that keeps this move
        // is not a growth.
        while (cur + 1 < br->nodeCount && Ascension_NodeFollowsFork(species, b, cur + 1)
            && Ascension_TalentBranchMove(species, b, br->nodes[cur + 1].level, Ascension_GetTalentChoice(mon, b)) == move)
            cur++;
        if (cur + 1 >= br->nodeCount)
        {
            StringAppend(dest, COMPOUND_STRING("Fully grown."));
        }
        else if (br->nodes[cur + 1].count > 1 && !Ascension_NodeFollowsFork(species, b, cur + 1))
        {
            // D036-6: a branch point shows how many paths, not which (the choice is offered on growing).
            dest = ConvertIntToDecimalStringN(dest, br->nodes[cur + 1].count, STR_CONV_MODE_LEFT_ALIGN, 1);
            dest = StringAppend(dest, COMPOUND_STRING(" paths at "));
            dest = AppendLevel(dest, br->nodes[cur + 1].level);
            StringAppend(dest, COMPOUND_STRING("."));
        }
        else
        {
            dest = StringAppend(dest, COMPOUND_STRING("Next: ??? at "));
            dest = AppendLevel(dest, br->nodes[cur + 1].level);
            StringAppend(dest, COMPOUND_STRING("."));
        }
        return TRUE;
    }
    return FALSE;
}

// ---- F027 (D039): play style picks the branch-point option, and battle bookkeeping ----

u32 Ascension_RoleGrowthOption(struct Pokemon *mon, const struct TalentGrowth *growth)
{
    u32 species = GetMonData(mon, MON_DATA_SPECIES), lead = Ascension_LeadingRole(GetMonData(mon, MON_DATA_ASC_AFFINITY));
    u32 i, branchRole = ASC_ROLE_COUNT;
    if (growth->count <= 1)
        return 0;
    if (growth->source < Ascension_TalentBranchCount(species))
        branchRole = (*ASC_TREE(species)).branches[growth->source].role;
    for (i = 0; i < growth->count; i++)
        if (lead != ASC_ROLE_COUNT && BattleLab_ActionRole(growth->options[i], 0, FALSE, FALSE) == lead)
            return i;
    for (i = 0; i < growth->count; i++)
        if (BattleLab_ActionRole(growth->options[i], 0, FALSE, FALSE) == branchRole)
            return i;
    return growth->source < MAX_BATTLE_MOVES ? Ascension_GetTalentChoice(mon, growth->source) % growth->count : 0;
}

static EWRAM_DATA struct AscGate sAscSnapshot[PARTY_SIZE] = {0};
static EWRAM_DATA u8 sAscMoveUses[PARTY_SIZE][MAX_BATTLE_MOVES] = {0};

void Ascension_TakeGrowthSnapshot(u32 partyIndex)
{
    if (partyIndex < PARTY_SIZE)
        Ascension_MonGate(&gParties[B_TRAINER_PLAYER][partyIndex], &sAscSnapshot[partyIndex]);
}

void Ascension_GetGrowthSnapshot(u32 partyIndex, struct AscGate *gate)
{
    *gate = sAscSnapshot[partyIndex < PARTY_SIZE ? partyIndex : 0];
}

bool32 Ascension_GrowthPending(u32 partyIndex)
{
    struct AscGate now;
    if (partyIndex >= PARTY_SIZE || !Ascension_UsesTalentTree(&gParties[B_TRAINER_PLAYER][partyIndex]))
        return FALSE;
    Ascension_MonGate(&gParties[B_TRAINER_PLAYER][partyIndex], &now);
    return !Ascension_GatesEqual(&now, &sAscSnapshot[partyIndex]);
}

// F027 spec item 8: opponents (campaign battles) grow along their trees by level. Lab battles keep
// what the scenario set.
// Role growth as if a Pokémon had battled its way to its level: the opponents' affinity by level
// (split by base stats). Mastery is full for opponents, which can't earn it in your battles (their
// trees open by level and role alone; PR #34 review). A checkpoint Pokémon gets the pips that the
// nodes up to its level need, so later nodes still wait for mastery (D042).
static void SeasonMonWith(struct Pokemon *mon, u32 affinity, bool32 fullMastery);

void Ascension_SeasonMon(struct Pokemon *mon, bool32 fullMastery)
{
    SeasonMonWith(mon, Ascension_OpponentAffinity(GetMonData(mon, MON_DATA_SPECIES), GetMonData(mon, MON_DATA_LEVEL)), fullMastery);
}

static void SeasonMonWith(struct Pokemon *mon, u32 affinity, bool32 fullMastery)
{
    u32 species = GetMonData(mon, MON_DATA_SPECIES), level = GetMonData(mon, MON_DATA_LEVEL);
    u32 b, i;
    u32 hp = GetMonData(mon, MON_DATA_HP), wasFull = hp >= GetMonData(mon, MON_DATA_MAX_HP);
    for (b = 0; b < ASC_MAX_BRANCHES; b++)
    {
        u32 pips = 0;
        if (fullMastery)
        {
            pips = ASC_MAX_PIPS;
        }
        else if (b < Ascension_TalentBranchCount(species))
        {
            const struct TalentBranch *br = &(*ASC_TREE(species)).branches[b];
            u32 last = 0;
            for (i = 0; i < br->nodeCount; i++)
                if (br->nodes[i].level <= level)
                    last = i;
            pips = Ascension_PipsForNode(last);
        }
        Ascension_SetBranchPips(mon, b, pips);
    }
    SetMonData(mon, MON_DATA_ASC_AFFINITY, &affinity);
    // New stats keep its HP as it was: full stays full, otherwise unchanged (a wild Pokémon met
    // hurt, a scripted HP; PR #34 CI).
    CalculateMonStats(mon);
    hp = wasFull ? GetMonData(mon, MON_DATA_MAX_HP) : min(hp, GetMonData(mon, MON_DATA_MAX_HP));
    SetMonData(mon, MON_DATA_HP, &hp);
    Ascension_RefreshMoveCache(mon);
}

// F032b (D046-4): each gym leader (and their rematches) has a role identity. ASC_ROLE_COUNT is
// balanced; other trainers (ASC_ROLE_COUNT + 1) grow by their species' base stats.
#define ASC_NO_TRAINER_ROLE (ASC_ROLE_COUNT + 1)
#define ASC_TRAINER_ROLE_YIN_YANG (ASC_ROLE_COUNT + 2)   // D047: Tate & Liza
static const u8 sGymLeaderRoles[8] =
{
    ASC_ROLE_DEFENCE,   // Roxanne
    ASC_ROLE_ASSAULT,   // Brawly
    ASC_ROLE_TACTICS,   // Wattson
    ASC_ROLE_ASSAULT,   // Flannery
    ASC_ROLE_COUNT,     // Norman: balanced
    ASC_ROLE_TACTICS,   // Winona
    ASC_TRAINER_ROLE_YIN_YANG,   // Tate & Liza (D047): a blend, Assault and Defence in turn
    ASC_ROLE_TACTICS,   // Juan
};

// F032e: a trainer's Pokémon moves up or down levels with the difficulty (2 to 100).
static void ShiftTrainerMonLevel(struct Pokemon *mon, s32 shift)
{
    u32 species = GetMonData(mon, MON_DATA_SPECIES), exp;
    s32 level = (s32)GetMonData(mon, MON_DATA_LEVEL) + shift;
    if (shift == 0)
        return;
    level = level < 2 ? 2 : (level > MAX_LEVEL ? MAX_LEVEL : level);
    exp = gExperienceTables[gSpeciesInfo[species].growthRate][level];
    SetMonData(mon, MON_DATA_EXP, &exp);
    CalculateMonStats(mon);
}

// D047: Tate & Liza are a yin and yang. Their Pokémon lean Assault and Defence in turn, so each pair
// sent out together has one of each (slots 0 and 3 Assault, Tate's Solrock among them; 1 and 2
// Defence, Liza's Lunatone among them) and the team as a whole is a blend of the two.
u32 Ascension_YinYangRole(u32 slot)
{
    return ((slot ^ (slot >> 1)) & 1) ? ASC_ROLE_DEFENCE : ASC_ROLE_ASSAULT;
}

u32 Ascension_TrainerRole(u32 trainerId)
{
    if (trainerId >= TRAINER_ROXANNE_1 && trainerId <= TRAINER_JUAN_1)
        return sGymLeaderRoles[trainerId - TRAINER_ROXANNE_1];
    if (trainerId >= TRAINER_ROXANNE_2 && trainerId <= TRAINER_JUAN_5)
        return sGymLeaderRoles[(trainerId - TRAINER_ROXANNE_2) / 4];
    return ASC_NO_TRAINER_ROLE;
}

static void GiveOpponentsAffinity(void)
{
    u32 side, i;
    if (!ASCENSION_MOVE_LIST || BattleLab_IsLabBattle())
        return;
    for (side = B_TRAINER_OPPONENT_A; side <= B_TRAINER_OPPONENT_B; side++)
    {
        u32 role = ASC_NO_TRAINER_ROLE;
        if (side == B_TRAINER_PARTNER)
            continue;   // the parties go player, opponent A, partner, opponent B: an ally isn't an opponent (PR #71)
        if (gBattleTypeFlags & BATTLE_TYPE_TRAINER)
            role = Ascension_TrainerRole(side == B_TRAINER_OPPONENT_A ? TRAINER_BATTLE_PARAM.opponentA : TRAINER_BATTLE_PARAM.opponentB);
        if (role != ASC_NO_TRAINER_ROLE)
            BattleLab_SetBossBattle(TRUE);   // F033b (D049): signature tactics and the ace's comeback
        for (i = 0; i < PARTY_SIZE; i++)
        {
            struct Pokemon *mon = &gParties[side][i];
            u32 species = GetMonData(mon, MON_DATA_SPECIES);
            if (species == SPECIES_NONE || GetMonData(mon, MON_DATA_IS_EGG) || GetMonData(mon, MON_DATA_ASC_AFFINITY) != 0)
                continue;
            if (gBattleTypeFlags & BATTLE_TYPE_TRAINER)
                ShiftTrainerMonLevel(mon, Ascension_DifficultyLevelShift(Ascension_GetDifficulty(), GetMonData(mon, MON_DATA_LEVEL)));   // F032e, F040 (D072-1)
            {
                u32 level = GetMonData(mon, MON_DATA_LEVEL);
                u32 monRole = role == ASC_TRAINER_ROLE_YIN_YANG ? Ascension_YinYangRole(i) : role;
                u32 affinity = monRole == ASC_NO_TRAINER_ROLE ? Ascension_OpponentAffinity(species, level) : Ascension_RoleAffinity(level, monRole);
                if (gBattleTypeFlags & BATTLE_TYPE_TRAINER)
                    affinity = Ascension_DifficultyAffinity(affinity, Ascension_GetDifficulty());
                SeasonMonWith(mon, affinity, TRUE);
            }
        }
    }
}

// Special for the dev checkpoints (D042): the party has grown as if played to here, and was met
// early enough to obey (Gen 8+ obedience goes by met level against the badges).
void Ascension_SeasonCheckpointParty(void)
{
    u32 i, metLevel = 5;
    for (i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][i];
        if (GetMonData(mon, MON_DATA_SPECIES) == SPECIES_NONE || GetMonData(mon, MON_DATA_IS_EGG))
            continue;
        if (GetMonData(mon, MON_DATA_MET_LEVEL) > metLevel)
            SetMonData(mon, MON_DATA_MET_LEVEL, &metLevel);
        if (ASCENSION_MOVE_LIST)
            Ascension_SeasonMon(mon, FALSE);
    }
}

void Ascension_ProgressionBattleStart(void)
{
    u32 i;
    for (i = 0; i < PARTY_SIZE; i++)
        Ascension_TakeGrowthSnapshot(i);
    memset(sAscMoveUses, 0, sizeof(sAscMoveUses));
    GiveOpponentsAffinity();
    Ascension_SetOpponentHpTiers();   // F040 (D068, D072): gym leaders' and bosses' HP layers
}

// F055: a Core mastered during this move, announced when the move ends ("X has mastered Y!").
static EWRAM_DATA u16 sAscCoreMastered[PARTY_SIZE] = {0};

u16 Ascension_TakeCoreMastered(u32 partyIndex)
{
    u16 move;
    if (partyIndex >= PARTY_SIZE)
        return MOVE_NONE;
    move = sAscCoreMastered[partyIndex];
    sAscCoreMastered[partyIndex] = MOVE_NONE;
    return move;
}

// Each use of a move from a tree branch counts toward that branch's mastery (F027 spec item 3).
void Ascension_CountMoveUse(u32 partyIndex, u16 move)
{
    struct Pokemon *mon;
    u16 list[MAX_BATTLE_MOVES];
    u8 sources[MAX_BATTLE_MOVES];
    u32 i, count, branch, pips;
    if (partyIndex >= PARTY_SIZE || move == MOVE_NONE)
        return;
    mon = &gParties[B_TRAINER_PLAYER][partyIndex];
    if (!Ascension_UsesTalentTree(mon))
        return;
    count = Ascension_BuildTalentList(mon, list, sources);
    for (i = 0; i < count && list[i] != move; i++)
        ;
    if (i < count && (sources[i] == ASC_CORE_SOURCE_WORN || sources[i] == ASC_CORE_SOURCE_WORN + 1))
    {
        // F055: training toward mastering the Core; the use that fills it masters it at once
        u16 mastered = AscCore_CountUse(mon, sources[i] - ASC_CORE_SOURCE_WORN);
        if (mastered != MOVE_NONE)
            sAscCoreMastered[partyIndex] = mastered;
        return;
    }
    if (i == count || sources[i] >= Ascension_TalentBranchCount(GetMonData(mon, MON_DATA_SPECIES)))
        return;   // a joined chain (TM path) has no mastery
    branch = sources[i];
    if (++sAscMoveUses[partyIndex][branch] < ASC_USES_PER_PIP)
        return;
    sAscMoveUses[partyIndex][branch] = 0;
    pips = Ascension_GetBranchPips(mon, branch);
    if (pips >= ASC_MAX_PIPS)
        return;
    Ascension_SetBranchPips(mon, branch, pips + 1);
    DebugPrintf("LAB mastery: %S branch %d pip %d", GetSpeciesName(GetMonData(mon, MON_DATA_SPECIES)), branch + 1, pips + 1);
}

// A branch point reached in a battle that showed no growth (fled, lost, no experience) still
// takes the play-style option now, so later role changes don't move it.
void Ascension_ProgressionBattleEnd(void)
{
    u32 i;
    for (i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][i];
        struct TalentGrowth growth;
        u32 iter = 0;
        sAscCoreMastered[i] = MOVE_NONE;
        AscCore_TryMasterAll(mon);   // F055: a full Core its tree refused when it filled
        if (!Ascension_GrowthPending(i))
            continue;
        while (Ascension_NextTalentGrowthFrom(mon, &sAscSnapshot[i], GetMonData(mon, MON_DATA_LEVEL), &iter, &growth))
            if (growth.count > 1 && growth.source < MAX_BATTLE_MOVES)
                Ascension_SetTalentChoice(mon, growth.source, Ascension_RoleGrowthOption(mon, &growth));
        Ascension_TakeGrowthSnapshot(i);
        Ascension_RefreshMoveCache(mon);
    }
}

u16 Ascension_TalentAbility(struct Pokemon *mon)
{
    struct AscGate gate;
    Ascension_MonGate(mon, &gate);
    return Ascension_TalentAbilityAt(mon, &gate);
}

// F066 (D116): the ability a talent-tree Pokémon starts with. One that hatched keeps the slot it
// inherited by the egg rules; any other starts with its first ability (D039-2).
static u16 TalentStartAbility(struct Pokemon *mon, u32 species)
{
    if (GetMonData(mon, MON_DATA_MET_LEVEL) == 0)   // hatched, or still an Egg
        return GetAbilityBySpecies(species, GetMonData(mon, MON_DATA_ABILITY_NUM));
    return GetAbilityBySpecies(species, 0);
}

// F027 (D039-2) + F066 (D116): from the start ability, each unlocked ability node (by level)
// replaces the current ability when it grows from it ("from"). A node with no line carries on the
// default line: the first ability and the unlinked nodes after it (today's trees, unchanged).
u16 Ascension_TalentAbilityAt(struct Pokemon *mon, const struct AscGate *gate)
{
    return Ascension_TalentAbilityWalk(mon, gate, NULL);
}

// As above; *taken gets a bit per ability node the Pokémon grew through (F066).
u16 Ascension_TalentAbilityWalk(struct Pokemon *mon, const struct AscGate *gate, u32 *taken)
{
    u32 species, i, j, affinity, level, first;
    bool32 defaultLine;
    const struct TalentTree *tree;
    u16 current;
    if (taken != NULL)
        *taken = 0;
    if (!ASCENSION_MOVE_LIST || !Ascension_UsesTalentTree(mon))
        return ABILITY_NONE;
    species = GetMonData(mon, MON_DATA_SPECIES);
    tree = &(*ASC_TREE(species));
    affinity = gate->affinity;
    level = gate->level;
    first = GetAbilityBySpecies(species, 0);
    current = TalentStartAbility(mon, species);
    defaultLine = (current == first);   // nodes with no line carry on from the first ability
    for (j = 1; j <= MAX_LEVEL; j++)   // level order, whatever order the table has
    {
        for (i = 0; i < tree->abilityCount; i++)
        {
            const struct TalentAbilityNode *node = &tree->abilities[i];
            if (node->level != j || node->level > level)
                continue;
            if (node->from != ABILITY_NONE ? node->from != current : !defaultLine)
                continue;
            if (ASCENSION_TALENT_GATES && Ascension_AffinityOf(affinity, node->role) < Ascension_AffinityForLevel(node->level))
                continue;
            if (node->from != ABILITY_NONE)
                defaultLine = FALSE;   // a drawn line leaves the default one
            current = node->ability;
            if (taken != NULL && i < 32)
                *taken |= 1u << i;
        }
    }
    return current;
}

// F065 (D115-3): the egg moves the talent editor set for a species, or NULL for its upstream list.
const u16 *Ascension_EggMoves(u32 species)
{
    if (!ASCENSION_MOVE_LIST || species >= NUM_SPECIES)
        return NULL;
    return gAscEggMoves[species];
}

s32 Ascension_BranchCurrentNode(struct Pokemon *mon, u32 branch)
{
    u32 species = GetMonData(mon, MON_DATA_SPECIES);
    if (branch >= Ascension_TalentBranchCount(species))
        return -1;
    {
        struct AscJumps jumps = GetJumps(mon);
        return MonBranchNode(mon, species, branch, &jumps);
    }
}

// F039 (D059-4): the stone picks the form (X or Y), for the temporary and the permanent Mega.
// formIndex (optional): 0 for the species' first Mega form, 1 for its second.
static u32 MegaFormForStone(u32 species, u16 item, u32 *formIndex)
{
    u32 i, n = 0;
    const struct FormChange *fc = GetSpeciesFormChanges(species);
    for (i = 0; fc != NULL && fc[i].method != FORM_CHANGE_TERMINATOR; i++)
    {
        if (fc[i].method != FORM_CHANGE_BATTLE_MEGA_EVOLUTION_ITEM)
            continue;
        if (item == ITEM_NONE || fc[i].param1 == item)
        {
            if (formIndex != NULL)
                *formIndex = n;
            return fc[i].targetSpecies;
        }
        n++;
    }
    return SPECIES_NONE;
}

u32 Ascension_MegaTargetForStone(struct Pokemon *mon, u16 item)
{
    u32 species = GetMonData(mon, MON_DATA_SPECIES);
    if (species == SPECIES_NONE || GetMonData(mon, MON_DATA_IS_EGG) || gSpeciesInfo[species].isMegaEvolution)
        return SPECIES_NONE;
    return MegaFormForStone(species, item, NULL);
}

// F039 (D059): Pokémon that Mega Evolved in the current battle (player party slots), until the
// post-battle evolutions are done.
static EWRAM_DATA u8 sMegaThisBattle = 0;

static s32 PlayerPartySlot(struct Pokemon *mon)
{
    s32 i;
    for (i = 0; i < PARTY_SIZE; i++)
        if (mon == &gParties[B_TRAINER_PLAYER][i])
            return i;
    return -1;
}

void Ascension_OnMegaEvolved(u32 battler, u32 baseSpecies, u32 megaSpecies)
{
    struct Pokemon *mon = GetBattlerMon(battler);
    u32 formIndex = 0, attuned;
    s32 slot;
    if (!IsOnPlayerSide(battler) || BattleLab_IsLabBattle() || !gSpeciesInfo[megaSpecies].isMegaEvolution)
        return;
    slot = PlayerPartySlot(mon);
    if (slot >= 0)
        sMegaThisBattle |= 1u << slot;
    if (MegaFormForStone(baseSpecies, gBattleMons[battler].item, &formIndex) != megaSpecies)
        formIndex = 0;
    attuned = GetMonData(mon, MON_DATA_ASC_MEGA_ATTUNED) | (1u << (formIndex > 1 ? 1 : formIndex));
    SetMonData(mon, MON_DATA_ASC_MEGA_ATTUNED, &attuned);
    DebugPrintf("LAB mega: %S attuned to form %d", GetSpeciesName(baseSpecies), formIndex);
}

void Ascension_ClearMegaThisBattle(void)
{
    sMegaThisBattle = 0;
}

u32 Ascension_MegaStabiliseTarget(struct Pokemon *mon, u16 item, bool32 battleEnd)
{
    u32 species = GetMonData(mon, MON_DATA_SPECIES), formIndex = 0, mega;
    s32 slot = PlayerPartySlot(mon);
    bool32 thisBattle = slot >= 0 && (sMegaThisBattle & (1u << slot));
    if (species == SPECIES_NONE || GetMonData(mon, MON_DATA_IS_EGG) || gSpeciesInfo[species].isMegaEvolution)
        return SPECIES_NONE;
    mega = MegaFormForStone(species, item, &formIndex);
    if (mega == SPECIES_NONE || !(GetMonData(mon, MON_DATA_ASC_MEGA_ATTUNED) & (1u << (formIndex > 1 ? 1 : formIndex))))
        return SPECIES_NONE;
    if (battleEnd)
        return thisBattle ? mega : SPECIES_NONE;   // Lv 100: at the end of the battle it Mega Evolved in
    return thisBattle ? SPECIES_NONE : mega;       // otherwise only at a level-up after that battle
}

bool32 Ascension_TemporaryMegaRevert(u32 method, u32 currentSpecies, u32 changedSpecies)
{
    return ASCENSION_MOVE_LIST && (method == FORM_CHANGE_FAINT || method == FORM_CHANGE_END_BATTLE)
        && gSpeciesInfo[currentSpecies].isMegaEvolution
        && changedSpecies != SPECIES_NONE && !gSpeciesInfo[changedSpecies].isMegaEvolution;
}

// F028b (D044): the summary's moves page, grouped by role. A move's role is its talent branch's
// role (the battle-menu groups are another thing: one move can sit under several). The rows are
// each role in turn, a header row (ASC_SUMMARY_ROLE_ROW | role) then its moves in list order;
// roles with no moves are left out. Returns the number of rows.
u32 Ascension_MoveRole(struct Pokemon *mon, u16 move)
{
    const struct TalentTree *tree = &(*ASC_TREE(GetMonData(mon, MON_DATA_SPECIES)));
    u32 b, i, c;
    for (b = 0; b < tree->branchCount; b++)
        for (i = 0; i < tree->branches[b].nodeCount; i++)
            for (c = 0; c < tree->branches[b].nodes[i].count; c++)
                if (tree->branches[b].nodes[i].moves[c] == move)
                    return tree->branches[b].role;
    return BattleLab_ActionRole(move, 0, FALSE, FALSE) % ASC_ROLE_COUNT;
}

u32 Ascension_SummaryMoveRows(struct Pokemon *mon, u16 rows[ASC_SUMMARY_MAX_ROWS])
{
    u16 list[MAX_BATTLE_MOVES];
    u32 count = Ascension_BuildTalentList(mon, list, NULL), n = 0, role, i;
    for (role = 0; role < ASC_ROLE_COUNT; role++)
    {
        bool32 header = FALSE;
        for (i = 0; i < count && i < MAX_BATTLE_MOVES; i++)
        {
            if (list[i] == MOVE_NONE || Ascension_MoveRole(mon, list[i]) != role)
                continue;
            if (!header)
            {
                rows[n++] = ASC_SUMMARY_ROLE_ROW | role;
                header = TRUE;
            }
            rows[n++] = list[i];
        }
    }
    return n;
}
