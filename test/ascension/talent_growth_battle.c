#include "global.h"
#include "test/battle.h"
#include "ascension_moves.h"

// Pokémon Ascension F015 (spec item 6): level-up growth along a talent branch, shown in battle.
WILD_BATTLE_TEST("Talent growth: levelling up past a node shows 'grew into' and updates the saved moves")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    GIVEN {
        // One Exp. Point short of Lv 12, so any knockout levels it (a weak foe: since F027d,
        // campaign opponents grow with their level and a Lv 30 one would knock Pikachu out first).
        u32 exp = gExperienceTables[gSpeciesInfo[SPECIES_PIKACHU].growthRate][12] - 1;
        gAscensionMoveListTestOverride = TRUE;
        PLAYER(SPECIES_PIKACHU) { Level(11); }
        SetMonData(&PLAYER_PARTY[0], MON_DATA_EXP, &exp);
        OPPONENT(SPECIES_CATERPIE) { Level(2); HP(1); }
    } WHEN {
        TURN { MOVE(player, MOVE_THUNDER_SHOCK); }
    } SCENE {
        MESSAGE("Pikachu used Thunder Shock!");
        MESSAGE("The wild Caterpie fainted!");
        MESSAGE("Pikachu's Thunder Shock grew into Electro Ball!{WAIT_SE}");
    } THEN {
        u32 i;
        bool32 found = FALSE;
        for (i = 0; i < MAX_MON_MOVES; i++)
            found |= (GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_MOVE1 + i) == MOVE_ELECTRO_BALL);
        EXPECT(found);
    }
}

// D087 (owner playtest: "Poochyena's Lv13 move is a branch, both with the same requirements"): at
// a branch point the player picks, in battle too; the prompt starts on the move that suits the
// Pokémon's play style (F027). F061: the choice is a screen; tests keep the suggested option.
WILD_BATTLE_TEST("Talent growth (D087): a branch point in battle asks the player which move to grow into")
{
    gTalentTreeTestVersion = 2;   // F062b: the hand-built trees these mechanics were written for
    GIVEN {
        u32 exp = gExperienceTables[gSpeciesInfo[SPECIES_POOCHYENA].growthRate][13] - 1;
        u32 mastery = 0xFFFFFF;
        gAscensionMoveListTestOverride = TRUE;
        PLAYER(SPECIES_POOCHYENA) { Level(12); }
        SetMonData(&PLAYER_PARTY[0], MON_DATA_EXP, &exp);
        SetMonData(&PLAYER_PARTY[0], MON_DATA_ASC_MASTERY, &mastery);
        OPPONENT(SPECIES_CATERPIE) { Level(2); HP(1); }
    } WHEN {
        TURN { MOVE(player, MOVE_TACKLE); }
    } SCENE {
        MESSAGE("The wild Caterpie fainted!");
        MESSAGE("Poochyena's talent can grow in more than one way!\p");
        MESSAGE("Poochyena's Howl grew into Leer!{WAIT_SE}");
    } THEN {
        u32 i;
        bool32 found = FALSE;
        for (i = 0; i < MAX_MON_MOVES; i++)
            found |= (GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_MOVE1 + i) == MOVE_LEER);
        EXPECT(found);
    }
}
