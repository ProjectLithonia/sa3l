#include "global.h"
#include "core.h"
#include "flags.h"
#include "trig.h"
#include "malloc_vram.h"
#include "palette_filter.h"
#include "game/shared/stage/camera.h"
#include "game/enemies/hariisen.h"
#include "game/badnik_common.h"
#include "game/shared/stage/entity.h"
#include "game/sa3/stage/stage.h"

void Hariisen_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    HariisenState *enemy;
    u8 i;

    enemy = TASK_PAYLOAD(Tasks_Spawn(Hariisen_TaskIdle, sizeof(HariisenState), 0x2100U, 0U, Hariisen_OnDestroy));
    enemy->id = id;
    enemy->mapEntity = me;
    enemy->entityXKey = me->x;
    enemy->region[0] = regionX;
    enemy->region[1] = regionY;
    enemy->qPos.x = Q(me->x * TILE_WIDTH);
    enemy->qPos.y = Q(me->y * TILE_WIDTH);

    for (i = 0; i < HARIISEN_VERT_NEEDLE_COUNT; i++) {
        enemy->qVertNeedleOffsets[i].x = 0;
        enemy->qVertNeedleOffsets[i].y = 0;
        enemy->vertNeedleProgress[i] = 0;
    }

    for (i = 0; i < HARIISEN_DIAG_NEEDLE_COUNT; i++) {
        enemy->qDiagNeedleOffsets[i].x = 0;
        enemy->qDiagNeedleOffsets[i].y = 0;
        enemy->diagNeedleProgress[i] = 0;
    }

    enemy->qSpawnPos.x = enemy->qPos.x;
    enemy->qSpawnPos.y = enemy->qPos.y;
    enemy->stateTimer = 0;
    enemy->flashState[0] = 0;
    enemy->flashState[1] = 0;

    CpuFill16(0, &enemy->s.hitboxSlots[1].bounds, sizeof(enemy->s.hitboxSlots[1].bounds));
    CpuFill16(0, &enemy->sprVertNeedle.hitboxSlots[1].bounds, sizeof(enemy->sprVertNeedle.hitboxSlots[1].bounds));
    CpuFill16(0, &enemy->sprDiagNeedle.hitboxSlots[1].bounds, sizeof(enemy->sprDiagNeedle.hitboxSlots[1].bounds));

    Hariisen_InitSprites(enemy);

    MARK_PLACEMENT_SPAWNED(me);
}

void Hariisen_InitSprites(HariisenState *enemy)
{
    u8 *vram = VramHeap_Acquire(18);
    SpriteInstanceHb2 *s = &enemy->s;

    s->tiles = vram;
    vram += (kHariisenSprites[0].tileCount * TILE_SIZE_4BPP);
    s->animId = kHariisenSprites[0].animId;
    s->variant = kHariisenSprites[0].variant;
    s->lastVariantId = -1;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;
    s->oamOrderBits = 0x480;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0x1000;
    s->hitboxSlots[0].index = -1;
    SpriteAnim_Step((SpriteInstance *)s);

    s = &enemy->sprVertNeedle;
    s->tiles = vram;
    vram += (kHariisenSprites[3].tileCount * TILE_SIZE_4BPP);
    s->animId = kHariisenSprites[3].animId;
    s->variant = kHariisenSprites[3].variant;
    s->lastVariantId = -1;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;
    s->oamOrderBits = 0x4C0;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0x1000;
    s->hitboxSlots[0].index = -1;
    SpriteAnim_Step((SpriteInstance *)s);

    s = &enemy->sprDiagNeedle;
    s->tiles = vram;
    s->animId = kHariisenSprites[4].animId;
    s->variant = kHariisenSprites[4].variant;
    s->lastVariantId = -1;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;
    s->oamOrderBits = 0x4C0;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0x1000;
    s->hitboxSlots[0].index = -1;
    SpriteAnim_Step((SpriteInstance *)s);
}

void Hariisen_TaskIdle()
{
    SpriteInstanceHb2 *s;
    s32 needlesReady;
    u32 *unusedPtrA;
    u32 *unusedPtrB;

    HariisenState *enemy = TASK_PAYLOAD(gRunningTask);

    needlesReady = Hariisen_ExtendNeedles(enemy, 0U);

    Hariisen_CheckNeedleContact(enemy);
    Hariisen_UpdateBodySprite(enemy);
    Hariisen_UpdateNeedleSprites(enemy);

    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        if ((Hariisen_IsPlayerNearby(enemy) == 1) && (needlesReady == 1)) {
            s = &enemy->s;
            s->animId = kHariisenSprites[1].animId;
            s->variant = kHariisenSprites[1].variant;
            s->frameFlags |= 0x40000;
            enemy->sprVertNeedle.frameFlags |= 0x40000;
            enemy->sprDiagNeedle.frameFlags |= 0x40000;
            gRunningTask->entryFn = Hariisen_TaskInflate;
            return;
        }
    }

    if (Hariisen_CheckDefeatOrDespawn(enemy) == 1) {
        Tasks_Kill(gRunningTask);
    }
}
