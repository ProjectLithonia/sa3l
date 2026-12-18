#include "sprite.h"
#include "task.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ u8 pad0C[0x4];
} BlankMarker; /* size: 0x10 */

extern bool32 sub_802C198(s32, s32);
static void BlankMarker_OnDestroy(struct TaskNode *t);
static void BlankMarker_TaskWatchDespawn(void);

void BlankMarker_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(BlankMarker_TaskWatchDespawn, sizeof(BlankMarker), 0x2100, 0, BlankMarker_OnDestroy);
    BlankMarker *ia = TASK_PAYLOAD(t);

    ia->base.regionX = regionX;
    ia->base.regionY = regionY;
    ia->base.placement = me;

    ia->base.savedPlacementX = me->x;
    ia->base.id = id;
    MARK_PLACEMENT_SPAWNED(me);
}

void BlankMarker_OnDestroy(struct TaskNode *t) { }

void BlankMarker_TaskWatchDespawn(void)
{
    BlankMarker *ia = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = ia->base.placement;

    s16 worldX = WORLD_FROM_REGION_TILE(ia->base.savedPlacementX, ia->base.regionX);
    s16 worldY = WORLD_FROM_REGION_TILE(me->y, ia->base.regionY);

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        me->x = ia->base.savedPlacementX;
        Tasks_Kill(gRunningTask);
    }
}