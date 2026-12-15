// Pokémon Ascension F053 (owner request): remote PC access.
// After the player's first Pokémon Storage visit, a Storage System aide walks in
// from the map's entrance and gives the {PKMN} Box Link. Owning it adds STORAGE
// to the Start menu (see start_menu.c). The aide is spawned at runtime, so no
// map needs a new object; it finds its way with a breadth-first search over the
// map's collision and the objects standing in it.
#include "global.h"
#include "ascension_pc_link.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "field_player_avatar.h"
#include "fieldmap.h"
#include "item.h"
#include "script_movement.h"
#include "constants/event_object_movement.h"
#include "constants/event_objects.h"
#include "constants/flags.h"
#include "constants/items.h"

#define GRID_MAX (ASC_PC_LINK_GRID_MAX * ASC_PC_LINK_GRID_MAX)

static EWRAM_DATA u8 sPrev[GRID_MAX] = {0};
static EWRAM_DATA u16 sQueue[GRID_MAX] = {0};
static EWRAM_DATA u8 sBlocked[GRID_MAX] = {0};
static EWRAM_DATA u8 sPathDirs[ASC_PC_LINK_MAX_PATH] = {0};
static EWRAM_DATA u8 sPathLen = 0;
static EWRAM_DATA u8 sApproach[ASC_PC_LINK_MAX_PATH + 2] = {0};
static EWRAM_DATA u8 sLeave[ASC_PC_LINK_MAX_PATH + 1] = {0};
static EWRAM_DATA u8 sPlayerFace[2] = {0};

#define NOT_SEEN 0xFF

static const s8 sDirDX[4] = { 0, 0, -1, 1 };
static const s8 sDirDY[4] = { 1, -1, 0, 0 };

// Breadth-first search on a w*h grid. blocked[y*w+x] != 0 is a wall. Writes the
// directions (ASC_DIR_*) from start to goal into outDirs and returns the step
// count, or -1 when there is no path of at most maxLen steps.
s32 AscPcLink_FindPath(const u8 *blocked, u32 w, u32 h, u32 sx, u32 sy, u32 gx, u32 gy, u8 *outDirs, u32 maxLen)
{
    u32 head = 0, tail = 0, i, cur, len;

    if (w == 0 || h == 0 || w * h > GRID_MAX || sx >= w || sy >= h || gx >= w || gy >= h)
        return -1;
    if (blocked[gy * w + gx])
        return -1;
    for (i = 0; i < w * h; i++)
        sPrev[i] = NOT_SEEN;

    sPrev[sy * w + sx] = 4; // the start
    sQueue[tail++] = sy * w + sx;
    while (head < tail)
    {
        cur = sQueue[head++];
        if (cur == gy * w + gx)
            break;
        for (i = 0; i < 4; i++)
        {
            s32 nx = (s32)(cur % w) + sDirDX[i];
            s32 ny = (s32)(cur / w) + sDirDY[i];
            u32 next;
            if (nx < 0 || ny < 0 || nx >= (s32)w || ny >= (s32)h)
                continue;
            next = ny * w + nx;
            if (sPrev[next] != NOT_SEEN || blocked[next])
                continue;
            sPrev[next] = i;
            sQueue[tail++] = next;
        }
    }
    if (sPrev[gy * w + gx] == NOT_SEEN)
        return -1;

    // Walk back from the goal to count, then fill the directions in order.
    len = 0;
    for (cur = gy * w + gx; sPrev[cur] != 4; len++)
    {
        u8 d = sPrev[cur];
        cur = (cur / w - sDirDY[d]) * w + (cur % w - sDirDX[d]);
    }
    if (len > maxLen)
        return -1;
    i = len;
    for (cur = gy * w + gx; sPrev[cur] != 4;)
    {
        u8 d = sPrev[cur];
        outDirs[--i] = d;
        cur = (cur / w - sDirDY[d]) * w + (cur % w - sDirDX[d]);
    }
    return len;
}

static u8 Opposite(u8 dir)
{
    return dir ^ 1; // DOWN<->UP, LEFT<->RIGHT
}

// special: VAR_RESULT = TRUE when the aide was spawned and is walking over.
void Ascension_BoxLinkGiverApproach(void)
{
    struct ObjectEvent *player = &gObjectEvents[gPlayerAvatar.objectEventId];
    const struct MapEvents *events = gMapHeader.events;
    s32 w = gMapHeader.mapLayout->width, h = gMapHeader.mapLayout->height;
    s32 px = player->currentCoords.x - MAP_OFFSET, py = player->currentCoords.y - MAP_OFFSET;
    s32 sx, sy, x, y, len = -1;
    u32 i, k;
    u8 goalOrder[4];
    u8 goalDir = 0;

    gSpecialVar_Result = FALSE;
    if (FlagGet(FLAG_ASCENSION_BOX_LINK_GIVEN))
        return;
    if (CheckBagHasItem(ITEM_POKEMON_BOX_LINK, 1))
    {
        FlagSet(FLAG_ASCENSION_BOX_LINK_GIVEN);
        return;
    }
    if (events == NULL || events->warpCount == 0 || w * h > GRID_MAX)
        return;
    sx = events->warps[0].x;
    sy = events->warps[0].y;
    if (sx < 0 || sy < 0 || sx >= w || sy >= h)
        return;

    for (y = 0; y < h; y++)
    {
        for (x = 0; x < w; x++)
        {
            u8 objId = GetObjectEventIdByXY(x + MAP_OFFSET, y + MAP_OFFSET);
            sBlocked[y * w + x] = (MapGridGetCollisionAt(x + MAP_OFFSET, y + MAP_OFFSET) != 0)
                               || (objId < OBJECT_EVENTS_COUNT);
        }
    }
    sBlocked[sy * w + sx] = FALSE; // the entrance itself

    // Prefer the tile behind the player, then the sides, then in front.
    goalOrder[0] = Opposite(player->facingDirection - 1);
    goalOrder[1] = ASC_DIR_LEFT;
    goalOrder[2] = ASC_DIR_RIGHT;
    goalOrder[3] = player->facingDirection - 1;
    for (k = 0; k < 4 && len < 0; k++)
    {
        s32 gx = px + sDirDX[goalOrder[k]], gy = py + sDirDY[goalOrder[k]];
        if (gx < 0 || gy < 0 || gx >= w || gy >= h)
            continue;
        if (gx == sx && gy == sy)
            continue;
        len = AscPcLink_FindPath(sBlocked, w, h, sx, sy, gx, gy, sPathDirs, ASC_PC_LINK_MAX_PATH);
        goalDir = goalOrder[k];
    }
    if (len <= 0)
        return;

    sPathLen = len;
    for (i = 0; i < sPathLen; i++)
        sApproach[i] = MOVEMENT_ACTION_WALK_NORMAL_DOWN + sPathDirs[i];
    // At the goal the aide faces the player, the opposite way from where it stands.
    sApproach[sPathLen] = MOVEMENT_ACTION_FACE_DOWN + Opposite(goalDir);
    sApproach[sPathLen + 1] = MOVEMENT_ACTION_STEP_END;
    for (i = 0; i < sPathLen; i++)
        sLeave[i] = MOVEMENT_ACTION_WALK_NORMAL_DOWN + Opposite(sPathDirs[sPathLen - 1 - i]);
    sLeave[sPathLen] = MOVEMENT_ACTION_STEP_END;
    sPlayerFace[0] = MOVEMENT_ACTION_FACE_DOWN + goalDir;
    sPlayerFace[1] = MOVEMENT_ACTION_STEP_END;

    if (SpawnSpecialObjectEventParameterized(OBJ_EVENT_GFX_SCIENTIST_1, MOVEMENT_TYPE_FACE_UP,
                                             LOCALID_ASC_BOX_LINK_GIVER, sx + MAP_OFFSET, sy + MAP_OFFSET,
                                             player->currentElevation) >= OBJECT_EVENTS_COUNT)
        return;
    ScriptMovement_StartObjectMovementScript(LOCALID_ASC_BOX_LINK_GIVER, gSaveBlock1Ptr->location.mapNum,
                                             gSaveBlock1Ptr->location.mapGroup, sApproach);
    gSpecialVar_Result = TRUE;
}

void Ascension_BoxLinkPlayerFaceGiver(void)
{
    ScriptMovement_StartObjectMovementScript(LOCALID_PLAYER, gSaveBlock1Ptr->location.mapNum,
                                             gSaveBlock1Ptr->location.mapGroup, sPlayerFace);
}

void Ascension_BoxLinkGiverLeave(void)
{
    ScriptMovement_StartObjectMovementScript(LOCALID_ASC_BOX_LINK_GIVER, gSaveBlock1Ptr->location.mapNum,
                                             gSaveBlock1Ptr->location.mapGroup, sLeave);
}

void Ascension_BoxLinkGiverRemove(void)
{
    u8 objId;

    if (TryGetObjectEventIdByLocalIdAndMap(LOCALID_ASC_BOX_LINK_GIVER, gSaveBlock1Ptr->location.mapNum,
                                           gSaveBlock1Ptr->location.mapGroup, &objId) == 0)
        RemoveObjectEvent(&gObjectEvents[objId]);
}

bool32 Ascension_StartMenuHasStorage(void)
{
    return CheckBagHasItem(ITEM_POKEMON_BOX_LINK, 1);
}
