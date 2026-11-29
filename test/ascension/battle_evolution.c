#include "global.h"
#include "test/battle.h"
#include "battle_lab.h"
#include "ascension_moves.h"

// Pokémon Ascension F029 (D041-1): a level-up evolution happens on the spot, mid-battle.
WILD_BATTLE_TEST("Battle evolution (F029): Mudkip levels up to 16 and evolves into Marshtomp on the spot")
{
    GIVEN {
        u32 exp = gExperienceTables[gSpeciesInfo[SPECIES_MUDKIP].growthRate][16] - 1;
        gAscensionMoveListTestOverride = TRUE;
        PLAYER(SPECIES_MUDKIP) { Level(15); }
        SetMonData(&PLAYER_PARTY[0], MON_DATA_EXP, &exp);
        OPPONENT(SPECIES_CATERPIE) { Level(10); HP(1); }
    } WHEN {
        TURN { MOVE(player, MOVE_TACKLE); }
    } SCENE {
        MESSAGE("The wild Caterpie fainted!");
        MESSAGE("What? Mudkip is evolving!\n(B: stop)");
        MESSAGE("Mudkip evolved into\nMarshtomp!{WAIT_SE}\p");
    } THEN {
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_MARSHTOMP);
        EXPECT_EQ(gBattleMons[0].species, SPECIES_MARSHTOMP);
    }
}
