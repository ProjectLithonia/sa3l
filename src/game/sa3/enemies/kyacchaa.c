#include "global.h"
#include "sprite.h"
#include "task.h"
#include "malloc_vram.h"
#include "constants/zones.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/badnik_common.h"
#include "game/shared/stage/player.h"
#include "game/sa3/stage/stage.h"

typedef struct {
    /* 0x00 */ EntityPlacement *mapEntry;
    /* 0x04 */ u8 id;
    /* 0x05 */ u8 savedEntryX;
    /* 0x06 */ u8 reserved06;
    /* 0x07 */ s8 direction;
    /* 0x08 */ u16 region[2];
    /* 0x0C */ s16 holdCounter;
    /* 0x10 */ PointS32 qTargetPos;
    /* 0x18 */ PointS32 qAnchorPos;
    /* 0x20 */ PointS32 qPos;
    /* 0x28 */ u32 pad28;
    /* 0x2C */ s32 qTopLimit;
    /* 0x30 */ s32 qBottomLimit;
    /* 0x38 */ SpriteInstance sprThread;
    /* 0x60 */ SpriteInstance sprBody;
    /* 0x88 */ HitboxSlot reserved;
} KyacchaaBadnik; /* size: 0x8C */

extern const TileLoadEntryAnimFirst kKyacchaaSprites[];

void Kyacchaa_TaskPatrol(void);
void Kyacchaa_OnDestroy(struct TaskNode *t);
void Kyacchaa_InitSprites(KyacchaaBadnik *enemy);
bool32 Kyacchaa_MoveToTarget(KyacchaaBadnik *enemy);
AnimStepResult Kyacchaa_UpdateSprites(KyacchaaBadnik *enemy);
bool32 Kyacchaa_CheckDefeatOrDespawn(KyacchaaBadnik *enemy);
void Kyacchaa_TaskHoldAtTarget(void);
void Kyacchaa_TaskClimbBack(void);
void Kyacchaa_Patrol(KyacchaaBadnik *enemy);
bool32 Kyacchaa_ClimbToAnchor(KyacchaaBadnik *enemy);

void Kyacchaa_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(Kyacchaa_TaskPatrol, sizeof(KyacchaaBadnik), 0x2100, 0, Kyacchaa_OnDestroy);

    KyacchaaBadnik *enemy = TASK_PAYLOAD(t);
    s32 qX, qY;

    enemy->mapEntry = me;
    enemy->savedEntryX = me->x;
    enemy->id = id;

    enemy->holdCounter = 0;
    enemy->region[0] = regionX;
    enemy->region[1] = regionY;

    qX = Q(me->x * TILE_WIDTH);
    enemy->qPos.x = qX;
    qY = Q(me->y * TILE_WIDTH);
    enemy->qPos.y = qY;

    enemy->qAnchorPos.x = qX;
    enemy->qAnchorPos.y = qY;

    enemy->qTargetPos.x = 0;
    enemy->qTargetPos.y = 0;

    enemy->qBottomLimit = qX + Q(me->params.signedParams[0] * TILE_WIDTH);
    enemy->qTopLimit = enemy->qBottomLimit + Q(me->params.rawParams[2] * TILE_WIDTH);

    enemy->reserved06 = 0;

    if (me->params.rawParams[4] & 0x8) {
        enemy->direction = -1;
    } else {
        enemy->direction = +1;
    }

    CpuFill16(0, &enemy->sprBody.hitboxSlots[1].bounds.xMin, sizeof(enemy->sprBody.hitboxSlots[1].bounds));

    Kyacchaa_InitSprites(enemy);

    MARK_PLACEMENT_SPAWNED(me);
}

void Kyacchaa_InitSprites(KyacchaaBadnik *enemy)
{
    void *tiles = VramHeap_Acquire(0x15);
    SpriteInstance *s;
    void *secondaryTiles;

    // Initialize the second sprite (s2)
    s = &enemy->sprBody;
    s->tiles = tiles;

    secondaryTiles = tiles + (kKyacchaaSprites[0].tileCount << 5);

    s->animId = kKyacchaaSprites[0].animId;
    s->variant = kKyacchaaSprites[0].variant;
    s->lastVariantId = -1;

    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;

    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(18);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);

    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;

    SpriteAnim_Step(s);

    // Initialize the first sprite (s)
    s = &enemy->sprThread;
    s->tiles = secondaryTiles;

    s->animId = kKyacchaaSprites[3].animId;
    s->variant = kKyacchaaSprites[3].variant;
    s->lastVariantId = -1;

    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;

    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(19);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);

    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;

    SpriteAnim_Step(s);
}

void Kyacchaa_TaskDropToTarget(void)
{
    KyacchaaBadnik *enemy = TASK_PAYLOAD(gRunningTask);
    bool32 checkResult = FALSE;

    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        checkResult = Kyacchaa_MoveToTarget(enemy);
    }

    Kyacchaa_UpdateSprites(enemy);

    if (Kyacchaa_CheckDefeatOrDespawn(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }

    if (checkResult == TRUE) {
        SpriteInstance *s2 = &enemy->sprBody;

        s2->animId = kKyacchaaSprites[1].animId;
        s2->variant = kKyacchaaSprites[1].variant;
        s2->lastVariantId = -1;

        SpriteAnim_Step(s2);

        gRunningTask->entryFn = Kyacchaa_TaskHoldAtTarget;
    }
}

void Kyacchaa_TaskHoldAtTarget(void)
{
    KyacchaaBadnik *enemy = TASK_PAYLOAD(gRunningTask);
    AnimStepResult acmdRes = Kyacchaa_UpdateSprites(enemy);

    if (Kyacchaa_CheckDefeatOrDespawn(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }

    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        if (acmdRes == ANIM_STEP_FINISHED) {
            enemy->holdCounter++;

            if (enemy->holdCounter > 60) {
                SpriteInstance *s = &enemy->sprBody;

                s->animId = kKyacchaaSprites[2].animId;
                s->variant = kKyacchaaSprites[2].variant;
                s->lastVariantId = -1;

                SpriteAnim_Step(s);
                enemy->holdCounter = 0;

                gRunningTask->entryFn = Kyacchaa_TaskClimbBack;
            }
        }
    }
}

bool32 Kyacchaa_FindPlayerBelow(KyacchaaBadnik *enemy)
{
    s32 worldX, worldY;
    u8 i;
    PlayerActor *p;

    worldX = I(enemy->qPos.x);
    worldY = I(enemy->qPos.y);
    worldX = WORLD_FROM_REGION_PX(worldX, enemy->region[0]);
    worldY = WORLD_FROM_REGION_PX(worldY, enemy->region[1]);

    for (i = 0; i < 2; i++) {
        p = Badnik_GetPlayer(i);
        if (!p) {
            break;
        }

        if (((p->qWorldX - Q(worldX) < Q(40) && p->qWorldX >= Q(worldX)) && (p->qWorldY - Q(worldY) < Q(80) && p->qWorldY >= Q(worldY)))
            || (Q(worldX) - p->qWorldX < Q(40) && Q(worldX) >= p->qWorldX && p->qWorldY - Q(worldY) < Q(80) && p->qWorldY >= Q(worldY))) {
            enemy->qTargetPos.x = p->qWorldX - (enemy->region[0] << 16);
            enemy->qTargetPos.y = p->qWorldY - (enemy->region[1] << 16);
            return TRUE;
        }
    }

    return FALSE;
}

bool32 Kyacchaa_MoveToTarget(KyacchaaBadnik *enemy)
{
    s32 qSpeed = Q(2);

    if (enemy->qPos.x <= enemy->qTargetPos.x) {
        if (enemy->qPos.x != enemy->qTargetPos.x) {
            FRAME_BIT_RAISE(&enemy->sprBody, X_FLIP);
            FRAME_BIT_RAISE(&enemy->sprThread, X_FLIP);

            enemy->qPos.x += qSpeed;
        }

        if (enemy->qPos.x > enemy->qTargetPos.x) {
            enemy->qPos.x = enemy->qTargetPos.x;
        } else if (enemy->qPos.x > enemy->qTopLimit) {
            enemy->qPos.x = enemy->qTopLimit;
        }
    } else {
        FRAME_BIT_LOWER(&enemy->sprBody, X_FLIP);
        FRAME_BIT_LOWER(&enemy->sprThread, X_FLIP);

        enemy->qPos.x -= qSpeed;

        if (enemy->qPos.x < enemy->qTargetPos.x) {
            enemy->qPos.x = enemy->qTargetPos.x;
        } else if (enemy->qPos.x < enemy->qBottomLimit) {
            enemy->qPos.x = enemy->qBottomLimit;
        }
    }

    if (enemy->qPos.x == enemy->qTargetPos.x || enemy->qPos.x == enemy->qTopLimit || enemy->qPos.x == enemy->qBottomLimit) {

        if (enemy->qPos.y <= enemy->qTargetPos.y) {
            enemy->qPos.y += qSpeed;

            if (enemy->qPos.y > enemy->qTargetPos.y) {
                enemy->qPos.y = enemy->qTargetPos.y;
                return TRUE;
            }
        }
    }

    return FALSE;
}

AnimStepResult Kyacchaa_UpdateSprites(KyacchaaBadnik *enemy)
{
    AnimStepResult acmdRes;
    s32 yPos;

    // Setup second sprite
    SpriteInstance *s = &enemy->sprBody;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;

    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    // Setup first sprite
    s = &enemy->sprThread;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y - 19;

    // Adjust x position based on sprite's horizontal flip flag
    if (s->frameFlags & FRAME_BIT_MASK_X_FLIP) {
        s->x -= 1;
    } else {
        s->x += 1;
    }

    acmdRes = SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    // Draw additional sprites vertically above
    yPos = enemy->qPos.y + Q(7);

    while (yPos > enemy->qAnchorPos.y) {
        s = &enemy->sprThread;

        s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
        s->y = WORLD_FROM_REGION_PX(I(yPos), enemy->region[1]) - gCameraState.y - 19;

        // Same x adjustment as the main sprite
        if (s->frameFlags & FRAME_BIT_MASK_X_FLIP) {
            s->x -= 1;
        } else {
            s->x += 1;
        }

        acmdRes = SpriteAnim_Step(s);
        SpriteDraw_Emit(s);

        yPos -= Q(8);
    }

    return acmdRes;
}

void Kyacchaa_TaskPatrol(void)
{
    KyacchaaBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    Kyacchaa_UpdateSprites(enemy);

    if (Kyacchaa_FindPlayerBelow(enemy) == TRUE) {
        gRunningTask->entryFn = Kyacchaa_TaskDropToTarget;
        return;
    }

    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        Kyacchaa_Patrol(enemy);
    }

    if (Kyacchaa_CheckDefeatOrDespawn(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
    }
}

void Kyacchaa_TaskClimbBack(void)
{
    KyacchaaBadnik *enemy = TASK_PAYLOAD(gRunningTask);
    bool32 transformToKyacchaa = FALSE;

    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        transformToKyacchaa = Kyacchaa_ClimbToAnchor(enemy);
    }

    Kyacchaa_UpdateSprites(enemy);

    if (Kyacchaa_CheckDefeatOrDespawn(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
    } else if (transformToKyacchaa == TRUE) {
        gRunningTask->entryFn = Kyacchaa_TaskPatrol;
    }
}

void Kyacchaa_Patrol(KyacchaaBadnik *enemy)
{
    u16 upperBound = enemy->qTopLimit;
    u32 flags = enemy->sprBody.frameFlags;

    if (flags & FRAME_BIT_MASK_X_FLIP) {
        // Moving upward/right direction
        if (enemy->qPos.x <= upperBound) {
            enemy->qPos.x += Q(1);

            if (enemy->qPos.x > upperBound) {
                enemy->qPos.x = upperBound;

                FRAME_BIT_LOWER(&enemy->sprBody, X_FLIP);
                FRAME_BIT_LOWER(&enemy->sprThread, X_FLIP);
            }
        }
    } else {
        // Moving downward/left direction
        u16 lowerBound = enemy->qBottomLimit;

        if (enemy->qPos.x >= lowerBound) {
            enemy->qPos.x -= Q(1);

            if (enemy->qPos.x < lowerBound) {
                enemy->qPos.x = lowerBound;

                FRAME_BIT_RAISE(&enemy->sprBody, X_FLIP);
                FRAME_BIT_RAISE(&enemy->sprThread, X_FLIP);
            }
        }
    }
}

bool32 Kyacchaa_ClimbToAnchor(KyacchaaBadnik *enemy)
{
    if (enemy->qPos.y < enemy->qAnchorPos.y) {
        return FALSE;
    }

    enemy->qPos.y -= Q(0.5);

    if (enemy->qPos.y >= enemy->qAnchorPos.y) {
        return FALSE;
    }

    enemy->qPos.y = enemy->qAnchorPos.y;

    return TRUE;
}

bool32 Kyacchaa_CheckPlayerHit(KyacchaaBadnik *enemy, BadnikHitContext *ctx)
{
    SpriteInstance *s;

    ctx->mapEntity = NULL;
    ctx->mapEntityX = 0;
    ctx->defeated = 0;

    s = &enemy->sprBody;
    ctx->spr = s;
    ctx->posX = enemy->qPos.x;
    ctx->posY = enemy->qPos.y;
    ctx->regionX = enemy->region[0];
    ctx->regionY = enemy->region[1];

    return Badnik_HandlePlayerContact(ctx);
}

bool32 Kyacchaa_CheckDefeatOrDespawn(KyacchaaBadnik *enemy)
{
    BadnikHitContext ctx;

    ctx.defeated = Kyacchaa_CheckPlayerHit(enemy, &ctx);
    ctx.spr = &enemy->sprBody;
    ctx.posX = enemy->qAnchorPos.x;
    ctx.posY = enemy->qAnchorPos.y;
    ctx.regionX = enemy->region[0];
    ctx.regionY = enemy->region[1];
    ctx.mapEntity = enemy->mapEntry;
    ctx.mapEntityX = enemy->savedEntryX;

    return Badnik_CheckDefeatOrDespawn(&ctx);
}

void Kyacchaa_OnDestroy(struct TaskNode *t)
{
    KyacchaaBadnik *enemy = TASK_PAYLOAD(t);
    VramHeap_Release(enemy->sprBody.tiles);
}
