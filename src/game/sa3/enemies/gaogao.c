#include "global.h"
#include "malloc_vram.h"
#include "sprite.h"
#include "task.h"
#include "game/shared/stage/camera.h"
#include "game/badnik_common.h"
#include "game/sa3/stage/stage.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"

extern TileLoadEntryAnimFirst kGaoGaoSprites[2];

typedef struct {
    /* 0x00 */ EntityPlacement *mapEntry;
    /* 0x04 */ u8 id;
    /* 0x05 */ u8 savedEntryX;
    /* 0x06 */ s8 lastFloorDist;
    /* 0x07 */ s8 direction;
    /* 0x08 */ u16 region[2];
    /* 0x0C */ s32 qSpawnX;
    /* 0x10 */ s32 qSpawnY;
    /* 0x14 */ PointS32 qPos;
    /* 0x1C */ s32 qLeft;
    /* 0x20 */ s32 qRight;
    /* 0x24 */ SpriteInstance s;
    /* 0x4C */ u8 reserved4C[0x4];
    /* 0x50 */ u16 reserved50[2]; // TODO: type
} GaoGaoBadnik; /* size: 0x54 */

void GaoGao_TaskPatrol(void);
void GaoGao_OnDestroy(struct TaskNode *t);

void GaoGao_InitSprite(GaoGaoBadnik *);
void GaoGao_TaskTurnAround(void);
void GaoGao_StepPatrol(GaoGaoBadnik *);
AnimStepResult GaoGao_UpdateSprite(GaoGaoBadnik *);
bool32 GaoGao_CheckDefeatOrOffscreen(GaoGaoBadnik *);

void GaoGao_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(GaoGao_TaskPatrol, sizeof(GaoGaoBadnik), 0x2100, 0, GaoGao_OnDestroy);
    GaoGaoBadnik *enemy = TASK_PAYLOAD(t);
    s32 qX, qY;

    enemy->mapEntry = me;
    enemy->savedEntryX = me->x;
    enemy->id = id;
    enemy->region[0] = regionX;
    enemy->region[1] = regionY;

    qX = Q(me->x * TILE_WIDTH);
    enemy->qPos.x = qX;
    qY = Q(me->y * TILE_WIDTH);
    enemy->qPos.y = qY;

    enemy->qSpawnX = qX;
    enemy->qSpawnY = qY;
    enemy->qLeft = qX + Q(me->params.signedParams[0] * TILE_WIDTH);
    enemy->qRight = enemy->qLeft + Q(me->params.rawParams[2] * TILE_WIDTH);

    if (me->params.rawParams[4] & 0x8) {
        enemy->direction = -1;
    } else {
        enemy->direction = +1;
    }
    enemy->lastFloorDist = 0;

    CpuFill16(0, &enemy->reserved50, sizeof(enemy->reserved50));

    GaoGao_InitSprite(enemy);

    MARK_PLACEMENT_SPAWNED(me);
}

void GaoGao_InitSprite(GaoGaoBadnik *enemy)
{
    void *tiles = ANIM_VRAM_RESERVE(ANIMATION_GAOGAO);
    SpriteInstance *s = &enemy->s;
    s->tiles = tiles;

    s->animId = kGaoGaoSprites[0].animId;
    s->variant = kGaoGaoSprites[0].variant;
    s->lastVariantId = -1;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(18);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);

    if (enemy->direction < 0) {
        s->frameFlags |= FRAME_BIT_MASK_X_FLIP;
    }

    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;

    SpriteAnim_Step(s);
}

void GaoGao_TaskPatrol(void)
{
    GaoGaoBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    Badnik_SnapToFloor(&enemy->qPos, NULL, enemy->region, &enemy->lastFloorDist);

    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        GaoGao_StepPatrol(enemy);
    }

    if (GaoGao_CheckDefeatOrOffscreen(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }

    GaoGao_UpdateSprite(enemy);

    if ((enemy->qPos.x <= enemy->qLeft) || (enemy->qPos.x >= enemy->qRight)) {
        SpriteInstance *s = &enemy->s;
        s->animId = kGaoGaoSprites[1].animId;
        s->variant = kGaoGaoSprites[1].variant;
        gRunningTask->entryFn = GaoGao_TaskTurnAround;
    }
}

void GaoGao_TaskTurnAround(void)
{
    GaoGaoBadnik *enemy = TASK_PAYLOAD(gRunningTask);
    AnimStepResult acmdRes = GaoGao_UpdateSprite(enemy);

    if (GaoGao_CheckDefeatOrOffscreen(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }

    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN) && (acmdRes == ANIM_STEP_FINISHED)) {
        SpriteInstance *s = &enemy->s;

        if (s->frameFlags & FRAME_BIT_MASK_X_FLIP) {
            s->frameFlags &= ~FRAME_BIT_MASK_X_FLIP;
            enemy->direction = +1;
        } else {
            s->frameFlags |= FRAME_BIT_MASK_X_FLIP;
            enemy->direction = -1;
        }

        s->animId = kGaoGaoSprites[0].animId;
        s->variant = kGaoGaoSprites[0].variant;

        gRunningTask->entryFn = GaoGao_TaskPatrol;
    }
}

void GaoGao_StepPatrol(GaoGaoBadnik *enemy)
{
    if (enemy->s.frameFlags & FRAME_BIT_MASK_X_FLIP) {
        if (enemy->qPos.x <= enemy->qRight) {
            enemy->qPos.x += Q(0.25);

            if (enemy->qPos.x > enemy->qRight) {
                enemy->qPos.x = enemy->qRight;
            }
        }
    } else {
        if (enemy->qPos.x >= enemy->qLeft) {
            enemy->qPos.x -= Q(0.25);

            if (enemy->qPos.x < enemy->qLeft) {
                enemy->qPos.x = enemy->qLeft;
            }
        }
    }
}

AnimStepResult GaoGao_UpdateSprite(GaoGaoBadnik *enemy)
{
    AnimStepResult acmdRes;

    SpriteInstance *s = &enemy->s;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;

    acmdRes = SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    return acmdRes;
}

bool32 GaoGao_CheckPlayerHit(GaoGaoBadnik *enemy, BadnikHitContext *ctx)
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

    return Badnik_HandleShieldedPlayerContact(ctx, enemy->direction);
}

bool32 GaoGao_CheckDefeatOrOffscreen(GaoGaoBadnik *enemy)
{
    BadnikHitContext ctx;

    ctx.defeated = GaoGao_CheckPlayerHit(enemy, &ctx);
    ctx.spr = &enemy->s;
    ctx.posX = enemy->qSpawnX;
    ctx.posY = enemy->qSpawnY;
    ctx.regionX = enemy->region[0];
    ctx.regionY = enemy->region[1];
    ctx.mapEntity = enemy->mapEntry;
    ctx.mapEntityX = enemy->savedEntryX;

    return Badnik_CheckDefeatOrDespawn(&ctx);
}

void GaoGao_OnDestroy(struct TaskNode *t)
{
    GaoGaoBadnik *enemy = TASK_PAYLOAD(t);
    VramHeap_Release(enemy->s.tiles);
}