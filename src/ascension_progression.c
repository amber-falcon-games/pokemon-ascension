// Pokémon Ascension F027 (D039): role affinity and the EVs derived from it.
#include "global.h"
#include "pokemon.h"
#include "ascension_progression.h"
#include "constants/pokemon.h"

const u8 *const gAscRoleNames[ASC_ROLE_COUNT] =
{
    [ASC_ROLE_ASSAULT] = COMPOUND_STRING("Assault"),
    [ASC_ROLE_DEFENCE] = COMPOUND_STRING("Defence"),
    [ASC_ROLE_TACTICS] = COMPOUND_STRING("Tactics"),
};

u32 Ascension_AffinityTotal(u32 packed)
{
    return Ascension_AffinityOf(packed, ASC_ROLE_ASSAULT) + Ascension_AffinityOf(packed, ASC_ROLE_DEFENCE)
         + Ascension_AffinityOf(packed, ASC_ROLE_TACTICS);
}

u32 Ascension_AffinityAdd(u32 packed, u32 role, u32 amount)
{
    u32 value, room;
    if (role >= ASC_ROLE_COUNT)
        return packed;
    value = Ascension_AffinityOf(packed, role);
    room = min(ASC_AFFINITY_ROLE_MAX - value, ASC_AFFINITY_TOTAL_MAX - min(Ascension_AffinityTotal(packed), ASC_AFFINITY_TOTAL_MAX));
    value += min(amount, room);
    return (packed & ~(0xFFu << (8 * role))) | (value << (8 * role));
}

u32 Ascension_LeadingRole(u32 packed)
{
    u32 role, best = ASC_ROLE_COUNT, bestValue = 0;
    for (role = 0; role < ASC_ROLE_COUNT; role++)
    {
        if (Ascension_AffinityOf(packed, role) > bestValue)   // ties go to the earlier role
        {
            best = role;
            bestValue = Ascension_AffinityOf(packed, role);
        }
    }
    return best;
}

// Stats are tilted by the role mix (D039-2); proposal, tuned at the 0.6.0 playtest:
// Assault: 2/3 to the higher attacking stat (split if equal), 1/3 to Speed.
// Defence: 1/3 each to HP, Defense and Sp. Def.
// Tactics: 1/2 to Speed, 1/4 each to HP and Sp. Def.
u32 Ascension_DerivedEv(u32 species, u32 packed, u32 stat)
{
    u32 a = Ascension_AffinityOf(packed, ASC_ROLE_ASSAULT);
    u32 d = Ascension_AffinityOf(packed, ASC_ROLE_DEFENCE);
    u32 t = Ascension_AffinityOf(packed, ASC_ROLE_TACTICS);
    u32 baseAtk = GetSpeciesBaseStat(species, STAT_ATK), baseSpAtk = GetSpeciesBaseStat(species, STAT_SPATK);
    u32 ev = 0;
    switch (stat)
    {
    case STAT_HP:
        ev = d / 3 + t / 4;
        break;
    case STAT_ATK:
        ev = baseAtk > baseSpAtk ? a * 2 / 3 : baseAtk == baseSpAtk ? a / 3 : 0;
        break;
    case STAT_SPATK:
        ev = baseSpAtk > baseAtk ? a * 2 / 3 : baseAtk == baseSpAtk ? a / 3 : 0;
        break;
    case STAT_DEF:
        ev = d / 3;
        break;
    case STAT_SPDEF:
        ev = d / 3 + t / 4;
        break;
    case STAT_SPEED:
        ev = a / 3 + t / 2;
        break;
    }
    return min(ev, MAX_PER_STAT_EVS);
}

// Tiers by node level: up to 15 free; 16-30 needs 40; 31-45 needs 100; 46+ needs 180. A specialist
// (255 in one role) reaches every tier of its role; a three-way blend (170 each) reaches tier 3 in all.
u32 Ascension_AffinityForLevel(u32 nodeLevel)
{
    if (nodeLevel <= 15)
        return 0;
    if (nodeLevel <= 30)
        return 40;
    if (nodeLevel <= 45)
        return 100;
    return 180;
}

// Cumulative pips on the branch: 1st upgrade 1 pip (5 uses), 2nd 3, 3rd 5, later ones 7.
u32 Ascension_PipsForNode(u32 nodeIndex)
{
    static const u8 sPips[] = {0, 1, 3, 5};
    return nodeIndex < ARRAY_COUNT(sPips) ? sPips[nodeIndex] : ASC_MAX_PIPS;
}

u32 Ascension_OpponentAffinity(u32 species, u32 level)
{
    u32 hp = GetSpeciesBaseStat(species, STAT_HP), atk = GetSpeciesBaseStat(species, STAT_ATK);
    u32 def = GetSpeciesBaseStat(species, STAT_DEF), spe = GetSpeciesBaseStat(species, STAT_SPEED);
    u32 spa = GetSpeciesBaseStat(species, STAT_SPATK), spd = GetSpeciesBaseStat(species, STAT_SPDEF);
    u32 w[ASC_ROLE_COUNT], sum, total = min(level * 6, ASC_AFFINITY_TOTAL_MAX), packed = 0, role;
    w[ASC_ROLE_ASSAULT] = max(atk, spa) + spe / 2;
    w[ASC_ROLE_DEFENCE] = hp / 2 + (def + spd) / 2;
    w[ASC_ROLE_TACTICS] = spe / 2 + 40;
    sum = w[0] + w[1] + w[2];
    for (role = 0; role < ASC_ROLE_COUNT; role++)
        packed = Ascension_AffinityAdd(packed, role, total * w[role] / sum);
    return packed;
}

u32 Ascension_AffinityFromOldEvs(const u8 *evs)
{
    u32 packed = 0;
    packed = Ascension_AffinityAdd(packed, ASC_ROLE_ASSAULT, (evs[1] + evs[3] + evs[4]) / 2);
    packed = Ascension_AffinityAdd(packed, ASC_ROLE_DEFENCE, (evs[0] + evs[2] + evs[5]) / 2);
    return packed;
}

void Ascension_GainAffinity(struct Pokemon *mon, u32 role, u32 amount)
{
    u32 packed = GetMonData(mon, MON_DATA_ASC_AFFINITY);
    u32 updated = Ascension_AffinityAdd(packed, role, amount);
    if (updated != packed)
        SetMonData(mon, MON_DATA_ASC_AFFINITY, &updated);
}
