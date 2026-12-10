#include "global.h"
#include "test/battle.h"
#include "battle_controllers.h"
#include "battle_lab.h"

// Pokémon Ascension (owner playtest 0.10.0, D084): wild Pokémon pick moves at random, but skip a
// stat move that can't change anything (Wurmple kept using String Shot at -6 Speed).
WILD_BATTLE_TEST("Wild moves (D084): String Shot is skipped once the foe's Speed can't drop further")
{
    GIVEN {
        gAscensionCombatTestOverride = TRUE;
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WURMPLE) { Moves(MOVE_STRING_SHOT, MOVE_TACKLE); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_TACKLE); }
    } THEN {
        EXPECT(!Ascension_WildMoveChangesNoStat(B_BATTLER_1, MOVE_STRING_SHOT));
        gBattleMons[B_BATTLER_0].statStages[STAT_SPEED] = MIN_STAT_STAGE;
        EXPECT(Ascension_WildMoveChangesNoStat(B_BATTLER_1, MOVE_STRING_SHOT));
        EXPECT(!Ascension_WildMoveChangesNoStat(B_BATTLER_1, MOVE_TACKLE));
        // A self-boost at +6 is skipped too; one with room is not.
        EXPECT(!Ascension_WildMoveChangesNoStat(B_BATTLER_1, MOVE_HARDEN));
        gBattleMons[B_BATTLER_1].statStages[STAT_DEF] = MAX_STAT_STAGE;
        EXPECT(Ascension_WildMoveChangesNoStat(B_BATTLER_1, MOVE_HARDEN));
    }
}

WILD_BATTLE_TEST("Wild moves (D084): with Contrary, String Shot is skipped at +6 Speed, not -6")
{
    GIVEN {
        gAscensionCombatTestOverride = TRUE;
        PLAYER(SPECIES_SPINDA) { Ability(ABILITY_CONTRARY); }
        OPPONENT(SPECIES_WURMPLE) { Moves(MOVE_STRING_SHOT, MOVE_TACKLE); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_TACKLE); }
    } THEN {
        gBattleMons[B_BATTLER_0].statStages[STAT_SPEED] = MIN_STAT_STAGE;
        EXPECT(!Ascension_WildMoveChangesNoStat(B_BATTLER_1, MOVE_STRING_SHOT));
        gBattleMons[B_BATTLER_0].statStages[STAT_SPEED] = MAX_STAT_STAGE;
        EXPECT(Ascension_WildMoveChangesNoStat(B_BATTLER_1, MOVE_STRING_SHOT));
    }
}
