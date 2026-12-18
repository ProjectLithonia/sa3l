#include "global.h"
#include "malloc_vram.h"
#include "sprite.h"
#include "task.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/badnik_common.h"

#include "constants/anim_sizes.h"
#include "constants/animations.h"

typedef struct {
    // TODO: This resembles struct EntitySpawnRef,
    //       but it is not the same (id / meX).
    //       EntitySpawnRef gets used by IA 060 with the SA1/SA2 layout,
    //       so it might be specifically for enemies?
    /* 0x00 */ EntityPlacement *mapEntry;
    /* 0x04 */ u8 id;
    /* 0x05 */ u8 savedEntryX;
    /* 0x06 */ u16 regionX;
    /* 0x08 */ u16 regionY;

    /* 0x0C */ s32 qSpawnX;
    /* 0x10 */ s32 qSpawnY;
    /* 0x14 */ s32 posX;
    /* 0x18 */ s32 posY;
    /* 0x1C */ SpriteInstance s;
    /* 0x44 */ HitboxSlot reserved;
} SpinnerBadnik; /* size: 0x4C */

void Spinner_TaskMain(void);
bool32 Spinner_CheckDefeatOrDespawn(SpinnerBadnik *);
s32 Spinner_UpdateSprite(SpinnerBadnik *);
bool32 Spinner_CheckPlayerContact(SpinnerBadnik *, BadnikHitContext *);
void Spinner_OnDestroy(struct TaskNode *);

void Spinner_InitSprite(SpinnerBadnik *spinner)
{
    SpriteInstance *s;
    void *tiles;
    s32 screenX, screenY;

    tiles = ANIM_VRAM_RESERVE(ANIMATION_SPINNER);
    s = &spinner->s;
    s->tiles = tiles;
    s->animId = ANIMATION_SPINNER;
    s->variant = 0;
    s->lastVariantId = -1;

    screenX = I(spinner->posX) + (spinner->regionX * STAGE_REGION_PX);
    s->x = screenX - gCameraState.x;

    screenY = I(spinner->posY) + (spinner->regionY * STAGE_REGION_PX);
    s->y = screenY - gCameraState.y;

    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(18);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;

    SpriteAnim_Step(s);
}

void Spinner_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(Spinner_TaskMain, sizeof(SpinnerBadnik), 0x2100, 0, Spinner_OnDestroy);
    SpinnerBadnik *spinner = TASK_PAYLOAD(t);
    u16 zero;

    spinner->id = id;
    spinner->mapEntry = me;
    spinner->savedEntryX = me->x;
    spinner->regionX = regionX;
    spinner->regionY = regionY;

    spinner->posX = (me->x * TILE_WIDTH) * STAGE_REGION_PX;
    spinner->posY = (me->y * TILE_WIDTH) * STAGE_REGION_PX;

    spinner->qSpawnX = spinner->posX;
    spinner->qSpawnY = spinner->posY;

    CpuFill16(0, &spinner->reserved.bounds, 4);

    Spinner_InitSprite(spinner);

    MARK_PLACEMENT_SPAWNED(me);
}

void Spinner_TaskMain(void)
{
    SpinnerBadnik *spinner = TASK_PAYLOAD(gRunningTask);

    if (Spinner_CheckDefeatOrDespawn(spinner) == TRUE) {
        Tasks_Kill(gRunningTask);
    } else {
        Spinner_UpdateSprite(spinner);
    }
}

s32 Spinner_UpdateSprite(SpinnerBadnik *spinner)
{
    s32 result;
    SpriteInstance *s = &spinner->s;
    s32 screenX, screenY;

    screenX = I(spinner->posX) + (spinner->regionX * STAGE_REGION_PX);
    s->x = screenX - gCameraState.x;

    screenY = I(spinner->posY) + (spinner->regionY * STAGE_REGION_PX);
    s->y = screenY - gCameraState.y;

    result = SpriteAnim_Step(s);

    SpriteDraw_Emit(s);

    return result;
}

bool32 Spinner_CheckDefeatOrDespawn(SpinnerBadnik *spinner)
{
    SpriteInstance *s;
    BadnikHitContext hitCtx;

    hitCtx.defeated = Spinner_CheckPlayerContact(spinner, &hitCtx);
    hitCtx.spr = &spinner->s;
    hitCtx.posX = spinner->qSpawnX;
    hitCtx.posY = spinner->qSpawnY;
    hitCtx.regionX = spinner->regionX;
    hitCtx.regionY = spinner->regionY;
    hitCtx.mapEntity = spinner->mapEntry;
    hitCtx.mapEntityX = spinner->savedEntryX;

    return Badnik_CheckDefeatOrDespawn(&hitCtx);
}

bool32 Spinner_CheckPlayerContact(SpinnerBadnik *spinner, BadnikHitContext *hitCtx)
{
    SpriteInstance *s;

    hitCtx->mapEntity = NULL;
    hitCtx->mapEntityX = 0;
    hitCtx->defeated = 0;

    hitCtx->spr = &spinner->s;
    hitCtx->posX = spinner->posX;
    hitCtx->posY = spinner->posY;
    hitCtx->regionX = spinner->regionX;
    hitCtx->regionY = spinner->regionY;

    return Badnik_HandlePlayerContact(hitCtx);
}

void Spinner_OnDestroy(struct TaskNode *t)
{
    SpinnerBadnik *spinner = TASK_PAYLOAD(t);
    VramHeap_Release(spinner->s.tiles);
}