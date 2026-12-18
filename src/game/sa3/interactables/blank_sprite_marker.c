#include "sprite.h"
#include "task.h"

#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"

static void BlankSpriteMarker_Spawn(u32 UNUSED unused, EntityPlacement *me, u16 regionX, u16 regionY, u8 id);
static void BlankSpriteMarker_OnDestroy(struct TaskNode *);
static void BlankSpriteMarker_TaskIdle(void);

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ u16 reserved34;
    /* 0x36 */ u16 reserved36;
    /* 0x38 */ u32 reserved38;
    /* 0x3C */ u32 reserved3C;
    /* 0x40 */ u32 reserved40;
    /* 0x44 */ u32 reserved44;
} BlankSpriteMarker; /* size: 0x48 */

void BlankSpriteMarker_CreateVariantA(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    BlankSpriteMarker_Spawn(0, me, regionX, regionY, id);
}

void BlankSpriteMarker_CreateVariantB(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    BlankSpriteMarker_Spawn(1, me, regionX, regionY, id);
}

static void BlankSpriteMarker_OnDestroy(struct TaskNode *t) { }

static void BlankSpriteMarker_Spawn(u32 UNUSED unused, EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(BlankSpriteMarker_TaskIdle, sizeof(BlankSpriteMarker), 0x2100, 0, BlankSpriteMarker_OnDestroy);
    BlankSpriteMarker *ia = TASK_PAYLOAD(t);
    SpriteInstance *s;

    ia->base.regionX = regionX;
    ia->base.regionY = regionY;
    ia->base.placement = me;
    ia->base.savedPlacementX = me->x;
    ia->base.id = id;

    ia->reserved34 = 0;
    ia->reserved36 = 0;
    ia->reserved38 = 0;
    ia->reserved3C = 0;
    ia->reserved40 = 0;
    ia->reserved44 = 0;

    s = &ia->s;
    s->x = WORLD_FROM_REGION_TILE(me->x, regionX);
    s->y = WORLD_FROM_REGION_TILE(me->y, regionY);
    MARK_PLACEMENT_SPAWNED(me);
}

static void BlankSpriteMarker_TaskIdle(void) { }
