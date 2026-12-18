#include "global.h"
#include "task.h"
#include "malloc_vram.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/badnik_common.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"

typedef struct {
    /* 0x00 */ EntityPlacement *mapEntry;
    /* 0x04 */ u8 id;
    /* 0x05 */ u8 savedEntryX;
    /* 0x06 */ u8 riseStage;
    /* 0x07 */ s8 pad07;
    /* 0x08 */ u8 floorDist;
    /* 0x09 */ s8 direction;
    /* 0x0A */ u16 region[2];
    /* 0x0E */ u16 hoverTimer;
    /* 0x10 */ u16 riseStepTimer;
    /* 0x14 */ PointS32 qHomePos;
    /* 0x1C */ PointS32 qPos;
    /* 0x24 */ s32 qLeft;
    /* 0x28 */ s32 qRight;
    /* 0x2C */ SpriteInstance s;
    /* 0x44 */ u8 hitbox1Index[0x4];
    /* 0x50 */ u16 hitbox1Rect[2]; // TODO: type
} AotentoBadnik; /* size: 0x54 */

void Aotento_TaskWalk(void);
void Aotento_InitSprite(AotentoBadnik *);
void Aotento_TaskRise(void);
void Takkon_StepPatrol(AotentoBadnik *);
void Aotento_TaskDescend(void);
void Aotento_WalkInBounds(AotentoBadnik *);
void Aotento_TaskTurn(void);
bool32 Aotento_IsPlayerAhead(AotentoBadnik *);
bool32 Aotento_RiseAndHover(AotentoBadnik *);
bool32 Aotento_DescendAndCheckLanded(AotentoBadnik *);
bool32 Aotento_CheckDefeatOrDespawn(AotentoBadnik *);
AnimStepResult Aotento_UpdateSprite(AotentoBadnik *);
bool32 Takkon_CheckPlayerAhead(AotentoBadnik *);
void Aotento_OnDestroy(struct TaskNode *t);

extern const TileLoadEntryAnimFirst kAotentoSprites[4];
extern const u8 kAotentoRiseSpeeds[3];

void Aotento_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(Aotento_TaskWalk, sizeof(AotentoBadnik), 0x2100, 0, Aotento_OnDestroy);
    AotentoBadnik *enemy = TASK_PAYLOAD(t);
    s32 qX, qY;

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
    enemy->hoverTimer = 90;
    enemy->qLeft = qX + Q(me->params.signedParams[0] * TILE_WIDTH);
    enemy->qRight = enemy->qLeft + Q(me->params.rawParams[2] * TILE_WIDTH);
    enemy->floorDist = 0;

    if (me->params.rawParams[4] & 0x8) {
        enemy->direction = -1;
    } else {
        enemy->direction = +1;
    }

    CpuFill16(0, &enemy->hitbox1Rect, sizeof(enemy->hitbox1Rect));

    Aotento_InitSprite(enemy);

    MARK_PLACEMENT_SPAWNED(me);
}

void Aotento_InitSprite(AotentoBadnik *enemy)
{
    void *tiles = ANIM_VRAM_RESERVE(ANIMATION_AOTENTO);
    SpriteInstance *s = &enemy->s;
    s->tiles = tiles;

    s->animId = kAotentoSprites[0].animId;
    s->variant = kAotentoSprites[0].variant;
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

    if (enemy->direction < 0) {
        s->frameFlags |= FRAME_BIT_MASK_X_FLIP;
    }

    SpriteAnim_Step(s);
}

void Aotento_TaskWalk(void)
{
    AotentoBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    Badnik_SnapToFloor(&enemy->qPos, &enemy->qHomePos, enemy->region, (s8 *)&enemy->floorDist);

    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        Aotento_WalkInBounds(enemy);
    }

    if ((Aotento_CheckDefeatOrDespawn(enemy) == TRUE)) {
        Tasks_Kill(gRunningTask);
        return;
    }

    Aotento_UpdateSprite(enemy);

    if ((enemy->qPos.x <= enemy->qLeft) || (enemy->qPos.x >= enemy->qRight)) {
        SpriteInstance *s = &enemy->s;

        s->animId = kAotentoSprites[1].animId;
        s->variant = kAotentoSprites[1].variant;

        gRunningTask->entryFn = Aotento_TaskTurn;
    } else if ((Aotento_IsPlayerAhead(enemy) == TRUE) && (enemy->riseStage == 0)) {
        SpriteInstance *s = &enemy->s;

        s->animId = kAotentoSprites[2].animId;
        s->variant = kAotentoSprites[2].variant;

        enemy->hoverTimer = 90;

        gRunningTask->entryFn = Aotento_TaskRise;
    }
}

void Aotento_TaskRise(void)
{
    AotentoBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    Aotento_UpdateSprite(enemy);

    if (Aotento_CheckDefeatOrDespawn(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }

    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        PlayerActor *p = PLAYER_FROM_SLOT_A(0);

        // TODO: THE Q<->I conversion is weird here
        if (((p->qWorldX > WORLD_FROM_REGION_PX(enemy->qPos.x, Q(enemy->region[0]))) && !(enemy->s.frameFlags & FRAME_BIT_FIELD(X_FLIP, 1)))
            || ((p->qWorldX < WORLD_FROM_REGION_PX(enemy->qPos.x, Q(enemy->region[0]))) && (enemy->s.frameFlags & FRAME_BIT_FIELD(X_FLIP, 1)))) {
            SpriteInstance *s = &enemy->s;
            s->animId = kAotentoSprites[3].animId;
            s->variant = kAotentoSprites[3].variant;
            gRunningTask->entryFn = Aotento_TaskTurn;
        } else {
            if (Aotento_RiseAndHover(enemy) == TRUE) {
                enemy->riseStage = 3;

                gRunningTask->entryFn = Aotento_TaskDescend;
            }
        }
    }
}

void Aotento_TaskDescend(void)
{
    AotentoBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    Aotento_UpdateSprite(enemy);

    if (Aotento_CheckDefeatOrDespawn(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }

    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        PlayerActor *p = PLAYER_FROM_SLOT_A(0);

        // TODO: THE Q<->I conversion is weird here
        if (((p->qWorldX > WORLD_FROM_REGION_PX(enemy->qPos.x, Q(enemy->region[0]))) && !(enemy->s.frameFlags & FRAME_BIT_FIELD(X_FLIP, 1)))
            || ((p->qWorldX < WORLD_FROM_REGION_PX(enemy->qPos.x, Q(enemy->region[0]))) && (enemy->s.frameFlags & FRAME_BIT_FIELD(X_FLIP, 1)))) {
            SpriteInstance *s = &enemy->s;
            s->animId = kAotentoSprites[3].animId;
            s->variant = kAotentoSprites[3].variant;
            gRunningTask->entryFn = Aotento_TaskTurn;
        } else {
            if (Aotento_DescendAndCheckLanded(enemy) == TRUE) {
                SpriteInstance *s = &enemy->s;
                s->animId = kAotentoSprites[0].animId;
                s->variant = kAotentoSprites[0].variant;

                gRunningTask->entryFn = Aotento_TaskWalk;
            }
        }
    }
}

void Aotento_TaskTurn(void)
{
    AotentoBadnik *enemy = TASK_PAYLOAD(gRunningTask);
    AnimStepResult acmdRes;

    if (Aotento_CheckDefeatOrDespawn(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }

    acmdRes = Aotento_UpdateSprite(enemy);

    if (((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) && (acmdRes == ANIM_STEP_FINISHED)) {
        SpriteInstance *s = &enemy->s;

        if (s->frameFlags & FRAME_BIT_FIELD(X_FLIP, 1)) {
            FRAME_BIT_LOWER(s, X_FLIP);
        } else {
            FRAME_BIT_RAISE(s, X_FLIP);
        }

        if (enemy->qPos.y == enemy->qHomePos.y) {
            s->animId = kAotentoSprites[0].animId;
            s->variant = kAotentoSprites[0].variant;
            enemy->riseStage = 0;
            gRunningTask->entryFn = Aotento_TaskWalk;
        } else {
            s->animId = kAotentoSprites[2].animId;
            s->variant = kAotentoSprites[2].variant;
            if (enemy->riseStage == 3) {
                gRunningTask->entryFn = Aotento_TaskDescend;
            } else {
                gRunningTask->entryFn = Aotento_TaskRise;
            }
        }
    }
}

bool32 Aotento_IsPlayerAhead(AotentoBadnik *enemy)
{
    SpriteInstance *s = &enemy->s;
    PlayerActor *p;
    s32 worldX;
    s32 worldY;
    s32 qWorldX;
    s32 dir;
    u8 i;

    worldX = I(enemy->qPos.x);
    worldY = I(enemy->qPos.y);
    worldX = (WORLD_FROM_REGION_PX(worldX, enemy->region[0]));
    worldY = (WORLD_FROM_REGION_PX(worldY, enemy->region[1]));

    for (i = 0, qWorldX = Q(worldX); i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = Badnik_GetPlayer(i);
        if (p == NULL)
            break;

        dir = (u16)Sprite_CalcVectorAngle(I(p->qWorldY) - worldY, I(p->qWorldX) - worldX);

        if ((((u16)(dir - 1) <= 254) || ((u16)(dir + (-Q(3) - 1)) <= 254)) && (s->frameFlags & FRAME_BIT_MASK_X_FLIP)
            && ((p->qWorldX - qWorldX) < Q(100))) {
            return TRUE;
        }

        if (((u16)(dir + (-Q(1) - 1)) <= 510) && !(s->frameFlags & FRAME_BIT_MASK_X_FLIP) && ((qWorldX - p->qWorldX) < Q(100))) {
            return TRUE;
        }
    }

    return FALSE;
}

bool32 Aotento_RiseAndHover(AotentoBadnik *enemy)
{
    s32 qJumpHeight = Q(64);

    enemy->qPos.y -= Q(kAotentoRiseSpeeds[enemy->riseStage]);

    if (enemy->qPos.y < enemy->qHomePos.y - qJumpHeight) {
        enemy->qPos.y = enemy->qHomePos.y - qJumpHeight;
    }

    if (enemy->qPos.y == (enemy->qHomePos.y - qJumpHeight)) {
        if (enemy->hoverTimer == 0) {
            enemy->hoverTimer = 90;

            return TRUE;
        } else {
            enemy->hoverTimer--;
        }
    }

    if (enemy->riseStepTimer < 6) {
        enemy->riseStepTimer++;
    } else {
        if (++enemy->riseStage >= ARRAY_COUNT(kAotentoRiseSpeeds)) {
            enemy->riseStage = ARRAY_COUNT(kAotentoRiseSpeeds) - 1;
        }

        enemy->riseStepTimer = 0;
    }

    return FALSE;
}

void Aotento_WalkInBounds(AotentoBadnik *enemy)
{
    SpriteInstance *s = &enemy->s;

    if (s->frameFlags & FRAME_BIT_FIELD(X_FLIP, 1)) {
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

bool32 Aotento_DescendAndCheckLanded(AotentoBadnik *enemy)
{
    enemy->qPos.y += Q(1);

    if (enemy->qPos.y < enemy->qHomePos.y) {
        return FALSE;
    } else {
        enemy->qPos.y = enemy->qHomePos.y;
        return TRUE;
    }
}

bool32 Aotento_CheckPlayerHit(AotentoBadnik *enemy, BadnikHitContext *ctx)
{
    SpriteInstance *s;

    ctx->mapEntity = NULL;
    ctx->mapEntityX = 0;
    ctx->defeated = 0;

    s = &enemy->s;
    ctx->spr = s;
    ctx->posX = enemy->qPos.x;
    ctx->posY = enemy->qPos.y;
    ctx->regionX = enemy->region[0];
    ctx->regionY = enemy->region[1];

    return Badnik_HandlePlayerContact(ctx);
}

bool32 Aotento_CheckDefeatOrDespawn(AotentoBadnik *enemy)
{
    BadnikHitContext ctx;

    ctx.defeated = Aotento_CheckPlayerHit(enemy, &ctx);
    ctx.spr = &enemy->s;
    ctx.posX = enemy->qHomePos.x;
    ctx.posY = enemy->qHomePos.y;
    ctx.regionX = enemy->region[0];
    ctx.regionY = enemy->region[1];
    ctx.mapEntity = enemy->mapEntry;
    ctx.mapEntityX = enemy->savedEntryX;

    return Badnik_CheckDefeatOrDespawn(&ctx);
}

AnimStepResult Aotento_UpdateSprite(AotentoBadnik *enemy)
{
    AnimStepResult acmdRes;

    SpriteInstance *s = &enemy->s;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;

    acmdRes = SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    return acmdRes;
}

void Aotento_OnDestroy(struct TaskNode *t)
{
    AotentoBadnik *enemy = TASK_PAYLOAD(t);
    VramHeap_Release(enemy->s.tiles);
}
