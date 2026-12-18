#include "global.h"
#include "sprite.h"
#include "task.h"
#include "trig.h"
#include "malloc_vram.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/badnik_common.h"
#include "game/shared/stage/player.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"

typedef struct {
    /* 0x00 */ EntityPlacement *mapEntry;
    /* 0x04 */ u8 id;
    /* 0x05 */ u8 savedEntryX;
    /* 0x06 */ u8 hasAttacked;
    /* 0x07 */ s8 restTimer;
    /* 0x08 */ u8 lastFloorDist;
    /* 0x09 */ s8 direction;
    /* 0x0A */ u8 reserved0A;
    /* 0x0C */ u16 region[2];
    /* 0x10 */ u8 reserved10;
    /* 0x12 */ s16 reserved12;
    /* 0x14 */ PointS32 qSpawnPos;
    /* 0x1C */ PointS32 qPos;
    /* 0x24 */ s32 qLeft;
    /* 0x28 */ s32 qRight;
    /* 0x2C */ SpriteInstance s;
    /* 0x54 */ u8 reserved54[4];
    /* 0x58 */ u16 reserved58[2]; // TODO: type
} GekoGekoBadnik; /* size: 0x5C */

static void GekoGeko_TaskRestAndHop(void);
static void GekoGeko_TaskAttackAnim(void);
static bool32 GekoGeko_IsPlayerInFront(GekoGekoBadnik *enemy);
static void GekoGeko_TaskTurnAround(void);
static void GekoGeko_UpdatePosition(GekoGekoBadnik *enemy);
static AnimStepResult GekoGeko_UpdateSprite(GekoGekoBadnik *enemy);
static bool32 GekoGeko_CheckDefeatOrOffscreen(GekoGekoBadnik *enemy);
static void GekoGeko_InitSprite(GekoGekoBadnik *enemy);
static void GekoGeko_OnDestroy(struct TaskNode *);

// const TileLoadEntryAnimFirst kGekoGekoTileLoads[3] = {
// {ANIMATION_FROG, 0, ANIM_TILE_BUDGET_VARIANT(ANIMATION_FROG, 0)},
// {ANIMATION_FROG, 2, ANIM_TILE_BUDGET_VARIANT(ANIMATION_FROG, 2)},
// {ANIMATION_FROG, 1, ANIM_TILE_BUDGET_VARIANT(ANIMATION_FROG, 1)},
// };
extern const TileLoadEntryAnimFirst kGekoGekoTileLoads[3];

void GekoGeko_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(GekoGeko_TaskRestAndHop, sizeof(GekoGekoBadnik), 0x2100, 0, GekoGeko_OnDestroy);
    GekoGekoBadnik *enemy = TASK_PAYLOAD(t);
    s32 qX, qY;

    enemy->mapEntry = me;
    enemy->hasAttacked = 0;
    enemy->id = id;
    enemy->savedEntryX = me->x;
    enemy->region[0] = regionX;
    enemy->region[1] = regionY;

    qX = Q(me->x * TILE_WIDTH);
    enemy->qPos.x = qX;
    qY = Q(me->y * TILE_WIDTH);
    enemy->qPos.y = qY;

    enemy->qSpawnPos.x = qX;
    enemy->qSpawnPos.y = qY;

    enemy->reserved0A = 1;
    enemy->reserved10 = 0xFF;
    enemy->reserved12 = 0;
    enemy->restTimer = 0;

    enemy->qLeft = qX + Q(me->params.signedParams[0] * TILE_WIDTH);
    enemy->qRight = enemy->qLeft + Q(me->params.rawParams[2] * TILE_WIDTH);

    enemy->lastFloorDist = 0;

    if (me->params.rawParams[4] & 0x8) {
        enemy->direction = -1;
    } else {
        enemy->direction = +1;
    }

    CpuFill16(0, &enemy->reserved58, sizeof(enemy->reserved58));

    GekoGeko_InitSprite(enemy);

    MARK_PLACEMENT_SPAWNED(me);
}

static void GekoGeko_InitSprite(GekoGekoBadnik *enemy)
{
    void *tiles = ANIM_VRAM_RESERVE(ANIMATION_FROG);
    SpriteInstance *s = &enemy->s;
    s->tiles = tiles;

    s->animId = kGekoGekoTileLoads[0].animId;
    s->variant = kGekoGekoTileLoads[0].variant;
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

static void GekoGeko_TaskRestAndHop(void)
{
    GekoGekoBadnik *enemy = TASK_PAYLOAD(gRunningTask);
    AnimStepResult acmdRes;

    Badnik_SnapToFloor(&enemy->qPos, 0, enemy->region, (s8 *)&enemy->lastFloorDist);

    if (GekoGeko_CheckDefeatOrOffscreen(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }

    acmdRes = GekoGeko_UpdateSprite(enemy);

    if (gStageData.stageState != STAGE_STATE_INTRO && gStageData.stageState != STAGE_STATE_WAIT_START && gStageData.stageState != STAGE_STATE_FROZEN) {
        if (acmdRes == ANIM_STEP_FINISHED) {
            if ((unsigned)++enemy->restTimer > 60) {
                enemy->reserved12 = 0;
                enemy->hasAttacked = 0;
                enemy->restTimer = 0;
                enemy->s.lastVariantId = -1;
            }
        } else {
            GekoGeko_UpdatePosition(enemy);
        }

        if (acmdRes == ANIM_STEP_FINISHED) {
            SpriteInstance *s = &enemy->s;

            if (((enemy->qLeft >= enemy->qPos.x) && !(s->frameFlags & FRAME_BIT_MASK_X_FLIP))
                || ((enemy->qRight <= enemy->qPos.x) && (s->frameFlags & FRAME_BIT_MASK_X_FLIP))) {
                s->animId = kGekoGekoTileLoads[1].animId;
                s->variant = kGekoGekoTileLoads[1].variant;
                gRunningTask->entryFn = GekoGeko_TaskTurnAround;
            } else if ((GekoGeko_IsPlayerInFront(enemy) == TRUE) && (enemy->hasAttacked == 0)) {
                s->animId = kGekoGekoTileLoads[2].animId;
                s->variant = kGekoGekoTileLoads[2].variant;
                gRunningTask->entryFn = GekoGeko_TaskAttackAnim;
            }
        }
    }
}

static void GekoGeko_TaskAttackAnim(void)
{
    GekoGekoBadnik *enemy = TASK_PAYLOAD(gRunningTask);
    AnimStepResult acmdRes;

    if (GekoGeko_CheckDefeatOrOffscreen(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }

    acmdRes = GekoGeko_UpdateSprite(enemy);

    if (acmdRes == ANIM_STEP_FINISHED) {
        SpriteInstance *s = &enemy->s;

        s->animId = kGekoGekoTileLoads[0].animId;
        s->variant = kGekoGekoTileLoads[0].variant;

        enemy->hasAttacked = 1;
        CpuFill16(0, &enemy->reserved58, sizeof(enemy->reserved58));

        gRunningTask->entryFn = GekoGeko_TaskRestAndHop;
    }
}

bool32 GekoGeko_IsPlayerInFront(GekoGekoBadnik *enemy)
{
    SpriteInstance *s = &enemy->s;
    PlayerActor *p;
    s32 worldX, worldY;
    s32 angle;
    u8 i;

    worldX = I(enemy->qPos.x);
    worldY = I(enemy->qPos.y);
    worldX = WORLD_FROM_REGION_PX(worldX, enemy->region[0]);
    worldY = WORLD_FROM_REGION_PX(worldY, enemy->region[1]);

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = Badnik_GetPlayer(i);
        if (p == NULL)
            break;

        angle = (u16)Sprite_CalcVectorAngle(I(p->qWorldY) - worldY, I(p->qWorldX) - worldX);

        if ((((u16)(angle - 1) <= 254) || ((u16)(angle + (-Q(3) - 1)) <= 254)) && (s->frameFlags & FRAME_BIT_MASK_X_FLIP)) {
            return TRUE;
        }

        if (((u16)(angle + (-Q(1) - 1)) <= 510) && !(s->frameFlags & FRAME_BIT_MASK_X_FLIP)) {
            return TRUE;
        }
    }

    return FALSE;
}

static void GekoGeko_TaskTurnAround(void)
{
    GekoGekoBadnik *enemy = TASK_PAYLOAD(gRunningTask);
    AnimStepResult acmdRes;

    if (GekoGeko_CheckDefeatOrOffscreen(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }

    acmdRes = GekoGeko_UpdateSprite(enemy);

    if (acmdRes == ANIM_STEP_FINISHED) {
        SpriteInstance *s = &enemy->s;

        SPRITE_TOGGLE_FLIP_X(s);

        s->animId = kGekoGekoTileLoads[0].animId;
        s->variant = kGekoGekoTileLoads[0].variant;

        gRunningTask->entryFn = GekoGeko_TaskRestAndHop;
    }
}

static void GekoGeko_UpdatePosition(GekoGekoBadnik *enemy)
{
    if (enemy->s.frameFlags & FRAME_BIT_MASK_X_FLIP) {
        enemy->qPos.x += Q(1);
    } else {
        enemy->qPos.x -= Q(1);
    }
}

static AnimStepResult GekoGeko_UpdateSprite(GekoGekoBadnik *enemy)
{
    AnimStepResult acmdRes;

    SpriteInstance *s = &enemy->s;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;

    acmdRes = SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    return acmdRes;
}

static bool32 GekoGeko_CheckPlayerHit(GekoGekoBadnik *enemy, BadnikHitContext *ctx)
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

bool32 GekoGeko_ReturnFalse() { return FALSE; }

static bool32 GekoGeko_CheckDefeatOrOffscreen(GekoGekoBadnik *enemy)
{
    BadnikHitContext ctx;

    ctx.defeated = GekoGeko_CheckPlayerHit(enemy, &ctx);
    ctx.spr = &enemy->s;
    ctx.posX = enemy->qSpawnPos.x;
    ctx.posY = enemy->qSpawnPos.y;
    ctx.regionX = enemy->region[0];
    ctx.regionY = enemy->region[1];
    ctx.mapEntity = enemy->mapEntry;
    ctx.mapEntityX = enemy->savedEntryX;

    return Badnik_CheckDefeatOrDespawn(&ctx);
}

static void GekoGeko_OnDestroy(struct TaskNode *t)
{
    GekoGekoBadnik *enemy = TASK_PAYLOAD(t);
    VramHeap_Release(enemy->s.tiles);
}