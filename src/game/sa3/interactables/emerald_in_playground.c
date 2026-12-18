#include "malloc_vram.h"
#include "sprite.h"
#include "task.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/save.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ s16 worldX;
    /* 0x36 */ s16 worldY;
} EmeraldInPlaygroundEntity;

void EmeraldInPlayground_RenderOrDespawn(void);
void EmeraldInPlayground_TaskDisplay(void);
void EmeraldInPlayground_OnDestroy(struct TaskNode *t);
void EmeraldInPlayground_InitSprite(EmeraldInPlaygroundEntity *emerald);

void EmeraldInPlayground_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    bool32 wasCollected = BIT_EXTRACT(ACTIVE_SAVE_PTR->emeraldMask, gStageData.zone);

    if (wasCollected) {
        struct TaskNode *t = Tasks_Spawn(EmeraldInPlayground_TaskDisplay, sizeof(EmeraldInPlaygroundEntity), 0x2100, 0, EmeraldInPlayground_OnDestroy);
        EmeraldInPlaygroundEntity *emerald = TASK_PAYLOAD(t);
        SpriteInstance *s;

        emerald->base.regionX = regionX;
        emerald->base.regionY = regionY;
        emerald->base.placement = me;
        emerald->base.savedPlacementX = me->x;
        emerald->base.id = id;
        emerald->worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
        emerald->worldY = WORLD_FROM_REGION_TILE(me->y, regionY);

        s = &emerald->s;
        s->x = emerald->worldX - gCameraState.x;
        s->y = emerald->worldY - gCameraState.y;

        MARK_PLACEMENT_SPAWNED(me);
        EmeraldInPlayground_InitSprite(emerald);
    }
}

void EmeraldInPlayground_RenderOrDespawn(void)
{
    EmeraldInPlaygroundEntity *emerald = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &emerald->s;
    EntityPlacement *me = emerald->base.placement;
    s32 worldX, worldY;

    worldX = emerald->worldX;
    worldY = emerald->worldY;
    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        me->x = emerald->base.savedPlacementX;
        Tasks_Kill(gRunningTask);
        return;
    } else {
        s->x = worldX - gCameraState.x;
        s->y = worldY - gCameraState.y;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void EmeraldInPlayground_OnDestroy(struct TaskNode *t)
{
    EmeraldInPlaygroundEntity *emerald = TASK_PAYLOAD(t);
    VramHeap_Release(emerald->s.tiles);
}

void EmeraldInPlayground_TaskDisplay(void) { EmeraldInPlayground_RenderOrDespawn(); }

void EmeraldInPlayground_InitSprite(EmeraldInPlaygroundEntity *emerald)
{
    SpriteInstance *s = &emerald->s;
    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_CHAOMAP_EMERALD);
    s->animId = ANIMATION_CHAOMAP_EMERALD;
    s->variant = gStageData.zone;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
    SpriteAnim_Step(s);
}