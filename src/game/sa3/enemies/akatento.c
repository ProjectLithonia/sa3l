#include "global.h"
#include "task.h"
#include "malloc_vram.h"
#include "game/badnik_common.h"
#include "game/sa3/stage/stage.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"

typedef struct {
    /* 0x00 */ EntityPlacement *mapEntry;
    /* 0x04 */ u8 id;
    /* 0x05 */ u8 savedEntryX;
    /* 0x06 */ s8 floorDist;
    /* 0x07 */ s8 direction;
    /* 0x08 */ u16 region[2];
    /* 0x0C */ PointS32 qHomePos;
    /* 0x14 */ PointS32 qPos;
    /* 0x1C */ s32 qLeft;
    /* 0x20 */ s32 qRight;
    /* 0x24 */ SpriteInstance s;
    /* 0x4C */ u8 hitbox1Index[0x4];
    /* 0x50 */ u16 hitbox1Rect[2]; // TODO: type
} AkatentoBadnik; /* size: 0x54 */

void Akatento_TaskWalk(void);
void Akatento_TaskTurn(void);
void Akatento_OnDestroy(struct TaskNode *t);

void Akatento_InitSprite(AkatentoBadnik *);
void Akatento_WalkInBounds(AkatentoBadnik *);
bool32 Akatento_CheckDefeatOrDespawn(AkatentoBadnik *);
AnimStepResult Akatento_UpdateSprite(AkatentoBadnik *);

extern const TileLoadEntryAnimFirst kAkatentoSprites[4];

void Akatento_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(Akatento_TaskWalk, sizeof(AkatentoBadnik), 0x2100, 0, Akatento_OnDestroy);
    AkatentoBadnik *enemy = TASK_PAYLOAD(t);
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

    enemy->qHomePos.x = qX;
    enemy->qHomePos.y = qY;
    enemy->qLeft = qX + Q(me->params.signedParams[0] * TILE_WIDTH);
    enemy->qRight = enemy->qLeft + Q(me->params.rawParams[2] * TILE_WIDTH);

    enemy->floorDist = 0;

    if (me->params.rawParams[4] & 0x8) {
        enemy->direction = -1;
    } else {
        enemy->direction = +1;
    }

    CpuFill16(0, &enemy->hitbox1Rect, sizeof(enemy->hitbox1Rect));

    Akatento_InitSprite(enemy);

    MARK_PLACEMENT_SPAWNED(me);
}

void Akatento_InitSprite(AkatentoBadnik *enemy)
{
    void *tiles = ANIM_VRAM_RESERVE(ANIMATION_AKATENTO);
    SpriteInstance *s = &enemy->s;
    s->tiles = tiles;

    s->animId = kAkatentoSprites[0].animId;
    s->variant = kAkatentoSprites[0].variant;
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

void Akatento_TaskWalk(void)
{
    AkatentoBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    Badnik_SnapToFloor(&enemy->qPos, &enemy->qHomePos, enemy->region, &enemy->floorDist);

    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        Akatento_WalkInBounds(enemy);
    }

    if (Akatento_CheckDefeatOrDespawn(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }

    Akatento_UpdateSprite(enemy);

    if ((enemy->qPos.x <= enemy->qLeft) || (enemy->qPos.x >= enemy->qRight)) {
        SpriteInstance *s = &enemy->s;
        s->animId = kAkatentoSprites[1].animId;
        s->variant = kAkatentoSprites[1].variant;
        gRunningTask->entryFn = Akatento_TaskTurn;
    }
}

void Akatento_TaskTurn(void)
{
    AkatentoBadnik *enemy = TASK_PAYLOAD(gRunningTask);
    AnimStepResult acmdRes = Akatento_UpdateSprite(enemy);

    if (Akatento_CheckDefeatOrDespawn(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }

    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN) && (acmdRes == ANIM_STEP_FINISHED)) {
        SpriteInstance *s = &enemy->s;

        if (s->frameFlags & FRAME_BIT_MASK_X_FLIP) {
            s->frameFlags &= ~FRAME_BIT_MASK_X_FLIP;
        } else {
            s->frameFlags |= FRAME_BIT_MASK_X_FLIP;
        }

        s->animId = kAkatentoSprites[0].animId;
        s->variant = kAkatentoSprites[0].variant;

        gRunningTask->entryFn = Akatento_TaskWalk;
    }
}

void Akatento_WalkInBounds(AkatentoBadnik *enemy)
{
    if (enemy->s.frameFlags & FRAME_BIT_MASK_X_FLIP) {
        if (enemy->qPos.x <= enemy->qRight) {
            enemy->qPos.x += Q(1.0);

            if (enemy->qPos.x > enemy->qRight) {
                enemy->qPos.x = enemy->qRight;
            }
        }
    } else {
        if (enemy->qPos.x >= enemy->qLeft) {
            enemy->qPos.x -= Q(1.0);

            if (enemy->qPos.x < enemy->qLeft) {
                enemy->qPos.x = enemy->qLeft;
            }
        }
    }
}

AnimStepResult Akatento_UpdateSprite(AkatentoBadnik *enemy)
{
    AnimStepResult acmdRes;

    SpriteInstance *s = &enemy->s;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;

    acmdRes = SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    return acmdRes;
}

bool32 Akatento_CheckPlayerHit(AkatentoBadnik *enemy, BadnikHitContext *ctx)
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

bool32 Akatento_CheckDefeatOrDespawn(AkatentoBadnik *enemy)
{
    BadnikHitContext ctx;

    ctx.defeated = Akatento_CheckPlayerHit(enemy, &ctx);
    ctx.spr = &enemy->s;
    ctx.posX = enemy->qHomePos.x;
    ctx.posY = enemy->qHomePos.y;
    ctx.regionX = enemy->region[0];
    ctx.regionY = enemy->region[1];
    ctx.mapEntity = enemy->mapEntry;
    ctx.mapEntityX = enemy->savedEntryX;

    return Badnik_CheckDefeatOrDespawn(&ctx);
}

void Akatento_OnDestroy(struct TaskNode *t)
{
    AkatentoBadnik *enemy = TASK_PAYLOAD(t);
    VramHeap_Release(enemy->s.tiles);
}