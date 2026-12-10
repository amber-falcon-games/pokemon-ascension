// Pokémon Ascension F038d (D057): the opening montage and the brief truck ride.
// The montage is a run of short scripted scenes on their own maps (data/maps/AscensionMontage_*),
// which reuse existing layouts and have no other events, so nothing in them touches the story,
// the party or the Pokédex. START skips to the truck. The truck ride is the vanilla sequence,
// shortened (field_special_scene.c).
#include "global.h"
#include "gpu_regs.h"
#include "ascension_montage.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "field_effect.h"
#include "fieldmap.h"
#include "util.h"
#include "constants/field_effects.h"
#include "constants/rgb.h"
#include "field_message_box.h"
#include "field_player_avatar.h"
#include "field_screen_effect.h"
#include "field_special_scene.h"
#include "main.h"
#include "overworld.h"
#include "palette.h"
#include "script.h"
#include "task.h"
#include "text.h"
#include "constants/maps.h"

struct MontageScene
{
    u16 map;   // MAP_GROUP << 8 | MAP_NUM, as the MAP_ constants
    s8 x, y;   // where the (invisible) player stands: the camera's centre
};

static const struct MontageScene sMontageScenes[] =
{
    { MAP_ASCENSION_MONTAGE_SUMMIT,     13, 11 },   // M01 long ago: a ruined summit
    { MAP_ASCENSION_MONTAGE_LAB,        26,  9 },   // M02 Kanto: a lab, Mewtwo in a tank (owner: a real lab)
    { MAP_ASCENSION_MONTAGE_OBSERVERS,   4,  4 },   // M03 now: two observers
    { MAP_ASCENSION_MONTAGE_EXCAVATION,  8,  4 },   // M04 Hoenn: Team Magma's dig, the Omega altar (D082)
    { MAP_ASCENSION_MONTAGE_SEA_CAVE,    8,  5 },   // M04 Hoenn: Team Aqua's sea cave, the Alpha altar (D082)
};

static EWRAM_DATA bool8 sMontageWarping = FALSE;
static EWRAM_DATA bool8 sMontageSkipped = FALSE;

static void Task_MontageSkip(u8 taskId);

static void SetSceneWarp(u32 i)
{
    SetWarpDestination(sMontageScenes[i].map >> 8, sMontageScenes[i].map & 0xFF, WARP_ID_NONE,
                       sMontageScenes[i].x, sMontageScenes[i].y);
}

void Ascension_Opening_SetStartWarp(s8 littlerootX)
{
    sMontageWarping = FALSE;
    sMontageSkipped = FALSE;
    // Where the truck's door (a dynamic warp) and a game without the truck arrive.
    SetDynamicWarpWithCoords(0, MAP_GROUP(MAP_LITTLEROOT_TOWN), MAP_NUM(MAP_LITTLEROOT_TOWN), WARP_ID_NONE, littlerootX, 10);
    if (ASCENSION_OPENING_MONTAGE)
        SetSceneWarp(0);
    else if (ASCENSION_OPENING_TRUCK)
        SetWarpDestination(MAP_GROUP(MAP_INSIDE_OF_TRUCK), MAP_NUM(MAP_INSIDE_OF_TRUCK), WARP_ID_NONE, -1, -1);
    else
        SetWarpDestination(MAP_GROUP(MAP_LITTLEROOT_TOWN), MAP_NUM(MAP_LITTLEROOT_TOWN), WARP_ID_NONE, littlerootX, 10);
}

void Ascension_Opening_NewGameFieldCallback(void)
{
    if (!ASCENSION_OPENING_MONTAGE && ASCENSION_OPENING_TRUCK)
        ExecuteTruckSequence();
    else
        FieldCB_WarpExitFadeFromBlack();
}

void Ascension_Montage_HidePlayer(void)
{
    gObjectEvents[gPlayerAvatar.objectEventId].invisible = TRUE;
}

void Ascension_Montage_SceneStart(void)
{
    sMontageWarping = FALSE;
    if (!FuncIsActiveTask(Task_MontageSkip))
        CreateTask(Task_MontageSkip, 80);
}

void Ascension_Montage_ClearBlend(void);

static void EndMontage(void)
{
    u8 taskId = FindTaskIdByFunc(Task_MontageSkip);
    Ascension_Montage_ClearBlend();   // M02's glass, if skipped mid-scene
    if (taskId != TASK_NONE)
        DestroyTask(taskId);
    sMontageWarping = TRUE;
    if (ASCENSION_OPENING_TRUCK)
        SetWarpDestination(MAP_GROUP(MAP_INSIDE_OF_TRUCK), MAP_NUM(MAP_INSIDE_OF_TRUCK), WARP_ID_NONE, -1, -1);
    else
        SetWarpDestinationToDynamicWarp(0);
    DoDiveWarp();
    if (ASCENSION_OPENING_TRUCK)
        gFieldCallback = ExecuteTruckSequence;   // replaces the warp's fade-in: the truck fades in itself
    ResetInitialPlayerAvatarState();
}

void Ascension_Montage_Next(void)
{
    u32 next = gSpecialVar_0x8004;
    if (next >= ARRAY_COUNT(sMontageScenes))
    {
        EndMontage();
        return;
    }
    sMontageWarping = TRUE;
    SetSceneWarp(next);
    DoDiveWarp();
    ResetInitialPlayerAvatarState();
}

// START skips the rest of the montage (not while a scene is fading or changing).
static void Task_MontageSkip(u8 taskId)
{
    if (sMontageWarping || sMontageSkipped || gPaletteFade.active)
        return;
    if (JOY_NEW(START_BUTTON))
    {
        sMontageSkipped = TRUE;
        ScriptContext_Init();   // drop the rest of the scene's script; the warp reloads the map
        // Close a line still on screen and free its text printer now: one left in use across the
        // warp is freed later against the reset heap (malloc.c assert, F038d skip mid-message).
        HideFieldMessageBox();
        DeactivateAllTextPrinters();
        EndMontage();
    }
}

// Owner playtest (a049): a livelier M01 battle. special Ascension_Montage_Hit: VAR_0x8007 the struck
// Pokémon's local id, VAR_0x8006 the effect on it (0 none, 1 sparkle: a fire hit, 2 dust: a blow).
// The Pokémon blinks, as a Pokémon hit in battle does (a palette flash is undone by the scene's
// colour processing).
#define tObject data[0]   // object event id (its sprite's visibility follows the object's)
#define tStep   data[1]

static void Task_HitFlash(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    struct ObjectEvent *obj = &gObjectEvents[tObject];
    if (++tStep > 24)
    {
        obj->invisible = FALSE;
        DestroyTask(taskId);
        return;
    }
    obj->invisible = (tStep / 4) & 1;
}

void Ascension_Montage_Hit(void)
{
    u8 objectEventId = GetObjectEventIdByLocalId(gSpecialVar_0x8007);
    struct ObjectEvent *obj;
    u8 taskId;
    if (objectEventId >= OBJECT_EVENTS_COUNT)
        return;
    obj = &gObjectEvents[objectEventId];
    taskId = CreateTask(Task_HitFlash, 80);
    gTasks[taskId].tObject = objectEventId;
    gTasks[taskId].tStep = 0;
    if (gSpecialVar_0x8006 == 0)
        return;
    gFieldEffectArguments[0] = obj->currentCoords.x;
    gFieldEffectArguments[1] = obj->currentCoords.y;
    if (gSpecialVar_0x8006 == 1)
    {
        // A fire hit: a burst of sparkle on the target (the ash puff read as grass tufts).
        gFieldEffectArguments[0] = obj->currentCoords.x - MAP_OFFSET;
        gFieldEffectArguments[1] = obj->currentCoords.y - MAP_OFFSET;
        gFieldEffectArguments[2] = 1;
        FieldEffectStart(FLDEFF_SPARKLE);
    }
    else
    {
        gFieldEffectArguments[2] = 0;
        gFieldEffectArguments[3] = 2;
        FieldEffectStart(FLDEFF_DUST);
    }
}

// Owner playtest (a049): M02's Mewtwo floats in the tank, behind its glass. special
// Ascension_Montage_InTank: VAR_0x8007 the local id. The sprite is centred on the two-tile-wide
// tank (half a tile right) and drawn semi-transparent over the background (hardware blending);
// special Ascension_Montage_ClearBlend turns the blending off again before the next scene.
void Ascension_Montage_InTank(void)
{
    u8 objectEventId = GetObjectEventIdByLocalId(gSpecialVar_0x8007);
    struct Sprite *sprite;
    if (objectEventId >= OBJECT_EVENTS_COUNT)
        return;
    sprite = &gSprites[gObjectEvents[objectEventId].spriteId];
    // Owner playtest (0.10.0): no shadow. It stayed on the tile, half a tile left of the
    // floating Mewtwo; the shadow effect ends itself on its next update.
    gObjectEvents[objectEventId].noShadow = TRUE;
    sprite->x2 = 8;
    sprite->oam.objMode = ST_OAM_OBJ_BLEND;
    SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT2_BG_ALL | BLDCNT_TGT2_BD);
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(9, 9));
}

void Ascension_Montage_ClearBlend(void)
{
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
}
