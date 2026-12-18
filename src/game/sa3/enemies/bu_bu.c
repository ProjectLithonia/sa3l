#include "global.h"
#include "sprite.h"
#include "task.h"
#include "malloc_vram.h"
#include "constants/zones.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/badnik_common.h"
#include "game/shared/rings_manager.h"
#include "game/ring_burst.h"
#include "game/shared/stage/player.h"
#include "game/sa3/stage/stage.h"

typedef struct {
    /* 0x00 */ EntityPlacement *mapEntry;
    /* 0x04 */ u8 id;
    /* 0x05 */ u8 savedEntryX;
    /* 0x06 */ u8 riseStage;
    /* 0x07 */ u8 pad07;
    /* 0x08 */ u8 floorDist;
    /* 0x09 */ s8 direction;
    /* 0x0A */ u16 region[2];
    /* 0x0E */ u16 hoverTimer;
    /* 0x10 */ u16 riseStepTimer;
    /* 0x12 */ u16 pad12;
    /* 0x14 */ PointS32 qHomePos;
    /* 0x1C */ PointS32 qPos;
    /* 0x24 */ s32 qLeft;
    /* 0x24 */ s32 qRight;
    /* 0x2C */ SpriteInstanceHb2 s;
} BuBuBadnik /* size: 0x5C */;

void BuBu_TaskWalk(void);
void BuBu_OnDestroy(struct TaskNode *t);
void BuBu_InitSprite(BuBuBadnik *enemy);
void BuBu_TaskTurn(void);
bool32 BuBu_AttractRings(BuBuBadnik *enemy);
void BuBu_TaskAttractRings(void);
void BuBu_TaskEndAttract(void);
void BuBu_WalkInBounds(BuBuBadnik *enemy);
bool32 BuBu_AreRingsScattered(BuBuBadnik *enemy);
bool32 BuBu_DescendAndCheckLanded(BuBuBadnik *enemy);
bool32 BuBu_CheckDefeatOrDespawn(BuBuBadnik *enemy);
AnimStepResult BuBu_UpdateSprite(BuBuBadnik *enemy);

extern const TileLoadEntryAnimFirst kBuBuSprites[4];
extern const u8 kBuBuRiseSpeeds[3];
extern const TileLoadEntryAnimFirst kGuardSprites[2];

void BuBu_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(BuBu_TaskWalk, sizeof(BuBuBadnik), 0x2100, 0, BuBu_OnDestroy);

    BuBuBadnik *enemy = TASK_PAYLOAD(t);
    s32 qX, qY, offsetX, offsetRight;

    enemy->hoverTimer = 0;
    enemy->riseStepTimer = 0;
    enemy->riseStage = 0;
    enemy->mapEntry = me;
    enemy->savedEntryX = me->x;
    enemy->id = id;
    enemy->region[0] = regionX;
    enemy->region[1] = regionY;

    qX = Q(me->x * TILE_WIDTH);
    enemy->qPos.x = qX;
    qY = Q(me->y * TILE_WIDTH);
    enemy->qPos.y = qY;

    enemy->qHomePos.x = qX;
    enemy->qHomePos.y = qY;

    enemy->hoverTimer = 0x5A;

    enemy->qLeft = qX + Q(me->params.signedParams[0] * TILE_WIDTH);
    enemy->qRight = enemy->qLeft + Q(me->params.rawParams[2] * TILE_WIDTH);

    enemy->floorDist = 0;

    if (me->params.rawParams[4] & 0x8) {
        enemy->direction = -1;
    } else {
        enemy->direction = +1;
    }

    CpuFill16(0, &enemy->s.hitboxSlots[1].bounds.xMin, sizeof(enemy->s.hitboxSlots[1].bounds));

    BuBu_InitSprite(enemy);

    MARK_PLACEMENT_SPAWNED(me);
}

void BuBu_InitSprite(BuBuBadnik *enemy)
{
    u8 *vram = VramHeap_Acquire(0xCU);
    SpriteInstanceHb2 *s = &enemy->s;

    s->tiles = vram;
    s->animId = kBuBuSprites[0].animId;
    s->variant = kBuBuSprites[0].variant;
    s->lastVariantId = -1;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;
    s->oamOrderBits = 0x480;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0x1000;

    if (enemy->direction < 0) {
        s->frameFlags |= 0x400;
    }

    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    SpriteAnim_Step((SpriteInstance *)s);
}

void BuBu_TaskWalk()
{
    BuBuBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    Badnik_SnapToFloor(&enemy->qPos, NULL, enemy->region, (s8 *)&enemy->floorDist);
    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        BuBu_WalkInBounds(enemy);
    }
    if (BuBu_CheckDefeatOrDespawn(enemy) == 1) {
        Tasks_Kill(gRunningTask);
        return;
    }
    BuBu_UpdateSprite(enemy);

    if ((enemy->qPos.x <= enemy->qLeft) || (enemy->qPos.x >= enemy->qRight)) {
        SpriteInstanceHb2 *s = &enemy->s;
        s->animId = kBuBuSprites[1].animId;
        s->variant = kBuBuSprites[1].variant;
        gRunningTask->entryFn = BuBu_TaskTurn;
    } else if (BuBu_AreRingsScattered(enemy) == TRUE) {
        SpriteInstanceHb2 *s = &enemy->s;
        s->animId = kBuBuSprites[2].animId;
        s->variant = kBuBuSprites[2].variant;
        gRunningTask->entryFn = BuBu_TaskAttractRings;
    }
}

void BuBu_TaskTurn(void)
{
    BuBuBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    if (BuBu_CheckDefeatOrDespawn(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }

    if (BuBu_UpdateSprite(enemy) == ANIM_STEP_FINISHED) {
        SpriteInstanceHb2 *s = &enemy->s;

        if (FRAME_BIT_GET(s, X_FLIP)) {
            FRAME_BIT_LOWER(s, X_FLIP);
        } else {
            FRAME_BIT_RAISE(s, X_FLIP);
        }

        s->animId = kBuBuSprites[0].animId;
        s->variant = kBuBuSprites[0].variant;

        enemy->riseStage = 0;

        gRunningTask->entryFn = BuBu_TaskWalk;
    } else if (BuBu_AreRingsScattered(enemy) == TRUE) {
        SpriteInstanceHb2 *s = &enemy->s;

        s->animId = kBuBuSprites[2].animId;
        s->variant = kBuBuSprites[2].variant;

        gRunningTask->entryFn = BuBu_TaskAttractRings;
    }
}

bool32 BuBu_AttractRings(BuBuBadnik *enemy)
{
    s32 anyRingAlive;
    s32 nearX;
    s32 nearY;
    RingBurstContext *burst;
    s32 worldY;
    s32 worldX;
    u8 i;

    anyRingAlive = 0;
    nearX = 0;
    nearY = 0;
    worldX = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]);
    worldY = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]);
    if (gRingBurstTask != NULL) {
        if ((gStageData.stageState == STAGE_STATE_INTRO) || (gStageData.stageState == STAGE_STATE_WAIT_START) || (gStageData.stageState == STAGE_STATE_FROZEN)) {
#ifndef APPLY_ORIGINAL_BUGFIXES
            return;
#else
            // TODO: Understand whether this is the correct return value fix!
            return FALSE;
#endif
        }

        burst = TASK_PAYLOAD(gRingBurstTask);
        for (i = 0; i < 32; i++) {
            if (burst->particles[i].framesLeft != 0) {
                anyRingAlive = 1;
                if (worldX - 8 >= I(burst->particles[i].qWorldX)) {
                    burst->particles[i].qVelX += Q(0.25);
                    if (burst->particles[i].qVelX > +Q(3)) {
                        burst->particles[i].qVelX = +Q(3);
                    }
                } else if (worldX + 8 <= I(burst->particles[i].qWorldX)) {
                    burst->particles[i].qVelX -= Q(0.25);
                    if (burst->particles[i].qVelX < -Q(3)) {
                        burst->particles[i].qVelX = -Q(3);
                    }
                } else {
                    nearX = 1;
                }

                if (worldY - 8 >= I(burst->particles[i].qWorldY)) {
                    burst->particles[i].qVelY += Q(0.25);
                    if (burst->particles[i].qVelY > +Q(3)) {
                        burst->particles[i].qVelY = +Q(3);
                    }
                } else if (worldY + 8 <= I(burst->particles[i].qWorldY)) {
                    burst->particles[i].qVelY -= Q(0.25);
                    if (burst->particles[i].qVelY < -Q(3)) {
                        burst->particles[i].qVelY = -Q(3);
                    }
                } else {
                    nearY = 1;
                }

                if ((nearX == 1) && (nearY == 1)) {
                    // // NOTE: this *should* take s16 parameters, see comment inside Rings_SpawnCollectFx for more details!
                    Rings_SpawnCollectFx(I(burst->particles[i].qWorldX), I(burst->particles[i].qWorldY));
                }
            }
        }

        if (anyRingAlive == 0) {
            return TRUE;
        } else {
            return FALSE;
        }
    } else {
        return FALSE;
    }
}

UNUSED bool32 BuBu_RiseAndHover(BuBuBadnik *enemy)
{
    s32 qJumpHeight = Q(64);

    enemy->qPos.y -= Q(kBuBuRiseSpeeds[enemy->riseStage]);

    if (enemy->qPos.y < enemy->qHomePos.y - qJumpHeight) {
        enemy->qPos.y = enemy->qHomePos.y - qJumpHeight;
    }

    if (enemy->qPos.y == enemy->qHomePos.y - qJumpHeight) {
        if (enemy->hoverTimer == 0) {
            enemy->hoverTimer = 90;
            return TRUE;
        }

        enemy->hoverTimer--;
    }

    if (enemy->riseStepTimer < 6) {
        enemy->riseStepTimer++;
    } else {
        if (++enemy->riseStage >= ARRAY_COUNT(kBuBuRiseSpeeds)) {
            enemy->riseStage = ARRAY_COUNT(kBuBuRiseSpeeds) - 1;
        }

        enemy->riseStepTimer = 0;
    }

    return FALSE;
}

void BuBu_TaskAttractRings(void)
{
    BuBuBadnik *enemy = TASK_PAYLOAD(gRunningTask);
    SpriteInstanceHb2 *s;

    Badnik_SnapToFloor(&enemy->qPos, NULL, enemy->region, (s8 *)&enemy->floorDist);
    BuBu_UpdateSprite(enemy);

    if (BuBu_CheckDefeatOrDespawn(enemy) == 1) {
        Tasks_Kill(gRunningTask);
        return;
    }

    if (BuBu_AttractRings(enemy) == 1) {
        s = &enemy->s;
        s->animId = kBuBuSprites[3].animId;
        s->variant = kBuBuSprites[3].variant;
        gRunningTask->entryFn = BuBu_TaskEndAttract;
    }
}

void BuBu_TaskEndAttract(void)
{
    BuBuBadnik *enemy = TASK_PAYLOAD(gRunningTask);
    SpriteInstanceHb2 *s;
    AnimStepResult acmdRes;

    acmdRes = BuBu_UpdateSprite(enemy);

    if (BuBu_CheckDefeatOrDespawn(enemy) == 1) {
        Tasks_Kill(gRunningTask);
        return;
    }

    if (acmdRes == ANIM_STEP_FINISHED) {
        s = &enemy->s;
        s->animId = kBuBuSprites->animId;
        s->variant = kBuBuSprites->variant;
        gRunningTask->entryFn = BuBu_TaskWalk;
    }
}

void BuBu_WalkInBounds(BuBuBadnik *enemy)
{
    if (enemy->s.frameFlags & 0x400) {
        if (enemy->qPos.x <= enemy->qRight) {
            enemy->qPos.x += Q(1);

            if (enemy->qPos.x > enemy->qRight) {
                enemy->qPos.x = enemy->qRight;
            }
        }
    } else {
        if (enemy->qPos.x >= enemy->qLeft) {
            enemy->qPos.x -= Q(1);

            if (enemy->qPos.x < enemy->qLeft) {
                enemy->qPos.x = enemy->qLeft;
            }
        }
    }
}

bool32 BuBu_AreRingsScattered(BuBuBadnik *enemy)
{
    u8 i;

    if (gRingBurstTask != NULL) {
        RingBurstContext *burst = TASK_PAYLOAD(gRingBurstTask);

        for (i = 0; i < 32; i++) {
            if (burst->particles[i].framesLeft != 0) {
                return TRUE;
            }
        }
#ifndef APPLY_ORIGINAL_BUGFIXES
        return;
#else
        // TODO: Understand whether this is the correct return value fix!
        return FALSE;
#endif
    }
    return FALSE;
}

bool32 BuBu_DescendAndCheckLanded(BuBuBadnik *enemy)
{
    enemy->qPos.y += Q(1);

    if (enemy->qPos.y < enemy->qHomePos.y) {
        return FALSE;
    } else {
        enemy->qPos.y = enemy->qHomePos.y;
        return TRUE;
    }
}

bool32 BuBu_CheckPlayerHit(BuBuBadnik *enemy, BadnikHitContext *ctx)
{
    ctx->mapEntity = NULL;
    ctx->mapEntityX = 0;
    ctx->defeated = 0;
    ctx->spr = (SpriteInstance *)&enemy->s;
    ctx->posX = enemy->qPos.x;
    ctx->posY = enemy->qPos.y;
    ctx->regionX = enemy->region[0];
    ctx->regionY = enemy->region[1];
    return Badnik_HandlePlayerContact(ctx);
}

bool32 BuBu_CheckDefeatOrDespawn(BuBuBadnik *enemy)
{
    SpriteInstance *s;
    BadnikHitContext ctx;

    ctx.defeated = BuBu_CheckPlayerHit(enemy, &ctx);
    ctx.spr = (SpriteInstance *)&enemy->s;
    ctx.posX = enemy->qHomePos.x;
    ctx.posY = enemy->qHomePos.y;
    ctx.regionX = enemy->region[0];
    ctx.regionY = enemy->region[1];
    ctx.mapEntity = enemy->mapEntry;
    ctx.mapEntityX = enemy->savedEntryX;

    return Badnik_CheckDefeatOrDespawn(&ctx);
}

AnimStepResult BuBu_UpdateSprite(BuBuBadnik *enemy)
{
    SpriteInstanceHb2 *s;
    AnimStepResult acmdRes;

    s = &enemy->s;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;
    acmdRes = SpriteAnim_Step((SpriteInstance *)s);
    SpriteDraw_Emit((SpriteInstance *)s);
    return acmdRes;
}

void BuBu_OnDestroy(struct TaskNode *t)
{
    BuBuBadnik *enemy = TASK_PAYLOAD(t);
    VramHeap_Release(enemy->s.tiles);
}
