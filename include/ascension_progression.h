#ifndef GUARD_ASCENSION_PROGRESSION_H
#define GUARD_ASCENSION_PROGRESSION_H

// Pokémon Ascension F027 (D039): role progression. With the move library on (ASCENSION_MOVE_LIST),
// a Pokémon's six EV bytes hold its role affinity (Assault, Defence, Tactics: 8 bits each) and
// move-mastery pips (8 moves x 3 bits). EVs are derived from the affinity for the stat formula.

enum AscRole
{
    ASC_ROLE_ASSAULT,   // ATTACK actions
    ASC_ROLE_DEFENCE,   // GUARD, COUNTER, GUARD IN / COUNTER IN
    ASC_ROLE_TACTICS,   // TRAP, SUPPORT
    ASC_ROLE_COUNT
};

#define ASC_AFFINITY_ROLE_MAX   255
#define ASC_AFFINITY_TOTAL_MAX  510

// Packed affinity: Assault | Defence << 8 | Tactics << 16.
static inline u32 Ascension_AffinityOf(u32 packed, u32 role) { return (packed >> (8 * role)) & 0xFF; }
u32 Ascension_AffinityTotal(u32 packed);
u32 Ascension_AffinityAdd(u32 packed, u32 role, u32 amount);   // respects the role and total caps
u32 Ascension_LeadingRole(u32 packed);                         // ASC_ROLE_COUNT when all are 0
u32 Ascension_DerivedEv(u32 species, u32 packed, u32 stat);    // EV for the stat formula

void Ascension_GainAffinity(struct Pokemon *mon, u32 role, u32 amount);
extern const u8 *const gAscRoleNames[ASC_ROLE_COUNT];

#endif // GUARD_ASCENSION_PROGRESSION_H
