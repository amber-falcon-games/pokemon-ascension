#ifndef GUARD_ASCENSION_PC_LINK_H
#define GUARD_ASCENSION_PC_LINK_H

// Pokémon Ascension F053: the Box Link aide and the Start menu STORAGE entry.
#define ASC_PC_LINK_GRID_MAX 24 // maps up to 24x24 metatiles (Centers are 14x9)
#define ASC_PC_LINK_MAX_PATH 40

// Directions in the order of DIR_SOUTH..DIR_EAST minus one, and of the
// MOVEMENT_ACTION_FACE_* / WALK_NORMAL_* groups.
#define ASC_DIR_DOWN  0
#define ASC_DIR_UP    1
#define ASC_DIR_LEFT  2
#define ASC_DIR_RIGHT 3

s32 AscPcLink_FindPath(const u8 *blocked, u32 w, u32 h, u32 sx, u32 sy, u32 gx, u32 gy, u8 *outDirs, u32 maxLen);
void Ascension_BoxLinkGiverApproach(void);
void Ascension_BoxLinkPlayerFaceGiver(void);
void Ascension_BoxLinkGiverLeave(void);
void Ascension_BoxLinkGiverRemove(void);
bool32 Ascension_StartMenuHasStorage(void);

#endif // GUARD_ASCENSION_PC_LINK_H
