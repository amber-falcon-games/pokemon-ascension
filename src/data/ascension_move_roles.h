// Pokémon Ascension (D036-3): which moves can be used for the Guard, Trap and Counter actions in
// the battle command menu. Hand-crafted, not rule-based: this is a starter list to go through move
// by move with the owner. Attack lists every damaging move; Support lists every status move that
// has no role here. A move may have several roles (Iron Tail: Attack and Guard).
//
// What each role does when chosen (battle_lab.c):
// - Guard: a damaging move braces as a guard (F022: cuts the next matching hit, a full block offers a
//   counter); a status move (Protect, Iron Defense...) is simply used.
// - Trap: a field hazard or delayed move (Spikes, Stealth Rock, Future Sight...) is simply used;
//   any other move is laid as a secret trap (F023), its trigger chosen with LEFT/RIGHT.
// - Counter: a move that returns damage (Counter, Mirror Coat, Metal Burst, Comeuppance) is simply
//   used; any other move waits ready to strike back after the next opposing hit (F024's
//   counter-ready, on the field).

static const u16 sAscGuardMoves[] =
{
    // Defensive strikes: used as a guard stance.
    MOVE_IRON_TAIL, MOVE_BRICK_BREAK, MOVE_RAPID_SPIN,
    // Protection and defence: used as they are.
    MOVE_PROTECT, MOVE_DETECT, MOVE_KINGS_SHIELD, MOVE_SPIKY_SHIELD, MOVE_BANEFUL_BUNKER,
    MOVE_SILK_TRAP, MOVE_BURNING_BULWARK, MOVE_OBSTRUCT, MOVE_WIDE_GUARD, MOVE_QUICK_GUARD,
    MOVE_MAT_BLOCK, MOVE_ENDURE, MOVE_IRON_DEFENSE, MOVE_HARDEN, MOVE_WITHDRAW, MOVE_DEFENSE_CURL,
    MOVE_ACID_ARMOR, MOVE_BARRIER, MOVE_COTTON_GUARD, MOVE_SHELTER, MOVE_AMNESIA,
    MOVE_REFLECT, MOVE_LIGHT_SCREEN,
    MOVE_NONE
};

static const u16 sAscTrapMoves[] =
{
    // Hazards and delayed attacks: used as they are.
    MOVE_SPIKES, MOVE_TOXIC_SPIKES, MOVE_STEALTH_ROCK, MOVE_STICKY_WEB, MOVE_FUTURE_SIGHT, MOVE_DOOM_DESIRE,
    // Laid as a secret trap that springs on its trigger.
    MOVE_BIND, MOVE_WRAP, MOVE_SNAP_TRAP, MOVE_SUCKER_PUNCH, MOVE_PURSUIT, MOVE_LEECH_SEED,
    MOVE_THUNDER_WAVE, MOVE_WILL_O_WISP, MOVE_TOXIC, MOVE_STUN_SPORE, MOVE_SPORE,
    MOVE_NONE
};

static const u16 sAscCounterMoves[] =
{
    // Return the damage taken: used as they are.
    MOVE_COUNTER, MOVE_MIRROR_COAT, MOVE_METAL_BURST, MOVE_COMEUPPANCE,
    // Wait, then strike back after the next opposing hit.
    MOVE_REVENGE, MOVE_AVALANCHE, MOVE_PAYBACK, MOVE_FOCUS_PUNCH, MOVE_SHELL_TRAP,
    MOVE_NONE
};
