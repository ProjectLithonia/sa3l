#include "global.h"
#include "task.h"
#include "malloc_vram.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/terrain_collision.h"
#include "game/badnik_common.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"

typedef struct {
    /* 0x00 */ EntityPlacement *mapEntry;
    /* 0x04 */ u8 id;
    /* 0x05 */ u8 savedEntryX;
    /* 0x06 */ u8 hasFired;
    /* 0x07 */ s8 direction;
    /* 0x08 */ PointU16 region;
    /* 0x0C */ PointS32 qSpawnPos;
    /* 0x14 */ PointS32 qPos;
    /* 0x1C */ s32 qLeft;
    /* 0x20 */ s32 qRight;
    /* 0x24 */ SpriteInstance s;
    /* 0x4C */ u8 pad4C[0x4];
    /* 0x50 */ u16 reserved50[2]; // TODO: type
} TakkonBadnik; /* size: 0x54 */

typedef struct {
    /* 0x00 */ PointU16 region;
    /* 0x04 */ PointS32 qPos;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ HitboxSlot reserved;
} TakkonShot; /* size: 0x3C */

void Takkon_TaskPatrol(void);
void Takkon_InitSprite(TakkonBadnik *enemy);
void Takkon_TaskShoot(void);
bool32 TakkonProjectile_CheckPlayerCollision(TakkonShot *proj);
void Takkon_StepPatrol(TakkonBadnik *enemy);
AnimStepResult Takkon_UpdateSprite(TakkonBadnik *enemy);
bool32 Takkon_CheckPlayerAhead(TakkonBadnik *enemy);
bool32 Takkon_HandleDefeatOrDespawn(TakkonBadnik *enemy);
void TakkonProjectile_TaskExplode(void);
static void TakkonProjectile_UpdatePosition(TakkonShot *proj);
AnimStepResult TakkonProjectile_UpdateSprite(TakkonShot *proj);
void Takkon_OnDestroy(struct TaskNode *t);
void TakkonProjectile_Create(s32 param0, s32 param1, u16 param2, u16 param3);
void TakkonProjectile_OnDestroy(struct TaskNode *t);

extern const TileLoadEntryAnimFirst kTakkonSprites[4]; // TakkonBadnik
extern const TileLoadEntryAnimFirst kTakkonProjectileSprites[4]; // proj

void Takkon_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(Takkon_TaskPatrol, sizeof(TakkonBadnik), 0x2100, 0, Takkon_OnDestroy);
    TakkonBadnik *enemy = TASK_PAYLOAD(t);
    s32 qX, qY;

    enemy->mapEntry = me;
    enemy->savedEntryX = me->x;
    enemy->id = id;
    enemy->region.x = regionX;
    enemy->region.y = regionY;

    qX = Q(me->x * TILE_WIDTH);
    enemy->qPos.x = qX;
    qY = Q(me->y * TILE_WIDTH);
    enemy->qPos.y = qY;

    enemy->qSpawnPos.x = qX;
    enemy->qSpawnPos.y = qY;
    enemy->qLeft = qX + Q(me->params.signedParams[0] * TILE_WIDTH);
    enemy->qRight = enemy->qLeft + Q(me->params.rawParams[2] * TILE_WIDTH);

    if (me->params.rawParams[4] & 0x8) {
        enemy->direction = -1;
    } else {
        enemy->direction = +1;
    }

    CpuFill16(0, &enemy->reserved50, sizeof(enemy->reserved50));

    Takkon_InitSprite(enemy);

    MARK_PLACEMENT_SPAWNED(me);
}

void Takkon_InitSprite(TakkonBadnik *enemy)
{
    void *tiles = ANIM_VRAM_RESERVE(ANIMATION_TAKKON);
    SpriteInstance *s = &enemy->s;
    s->tiles = tiles;

    s->animId = kTakkonSprites[0].animId;
    s->variant = kTakkonSprites[0].variant;
    s->lastVariantId = -1;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region.x) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region.y) - gCameraState.y;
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

void Takkon_TaskPatrol(void)
{
    TakkonBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    if (Takkon_HandleDefeatOrDespawn(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }

    Takkon_UpdateSprite(enemy);

    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        Takkon_StepPatrol(enemy);

        if ((Takkon_CheckPlayerAhead(enemy) == TRUE) && (enemy->hasFired == 0)) {
            SpriteInstance *s = &enemy->s;
            s->animId = kTakkonSprites[1].animId;
            s->variant = kTakkonSprites[1].variant;
            gRunningTask->entryFn = Takkon_TaskShoot;
            return;
        }
    }

    if ((enemy->qPos.x <= enemy->qLeft) || (enemy->qPos.x >= enemy->qRight)) {
        SpriteInstance *s = &enemy->s;

        if (s->frameFlags & FRAME_BIT_MASK_X_FLIP) {
            s->frameFlags &= ~FRAME_BIT_MASK_X_FLIP;
        } else {
            s->frameFlags |= FRAME_BIT_MASK_X_FLIP;
        }

        enemy->hasFired = 0;
    }
}

void Takkon_TaskShoot(void)
{
    TakkonBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    AnimStepResult acmdRes = Takkon_UpdateSprite(enemy);

    if (Takkon_HandleDefeatOrDespawn(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }

    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN) && acmdRes == ANIM_STEP_FINISHED) {
        SpriteInstance *s = &enemy->s;
        s->animId = kTakkonSprites[0].animId;
        s->variant = kTakkonSprites[0].variant;

        enemy->hasFired = 1;

        TakkonProjectile_Create(enemy->qPos.x, enemy->qPos.y + Q(5), enemy->region.x, enemy->region.y);

        gRunningTask->entryFn = Takkon_TaskPatrol;
    }
}

void TakkonProjectile_InitSprite(TakkonShot *proj)
{
    void *tiles = VramHeap_Acquire(ANIM_TILE_BUDGET_VARIANT(ANIMATION_TAKKON_PROJ, 0) + ANIM_TILE_BUDGET_VARIANT(ANIMATION_TAKKON_PROJ, 4));
    SpriteInstance *s = &proj->s;
    s->tiles = tiles;

    s->animId = kTakkonProjectileSprites[0].animId;
    s->variant = kTakkonProjectileSprites[0].variant;
    s->lastVariantId = -1;
    s->x = I(proj->qPos.x) - gCameraState.x;
    s->y = I(proj->qPos.y) - gCameraState.y;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(19);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 2);

    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;

    SpriteAnim_Step(s);
}

void TakkonProjectile_TaskFall(void)
{
    TakkonShot *proj = TASK_PAYLOAD(gRunningTask);
    bool32 shouldExplode = FALSE;
    s32 worldX, worldY;
    s32 res;

    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        TakkonProjectile_UpdatePosition(proj);
    }

    TakkonProjectile_UpdateSprite(proj);

    if (TakkonProjectile_CheckPlayerCollision(proj) == TRUE) {
        shouldExplode = TRUE;
    }

    worldX = I(proj->qPos.x);
    worldY = I(proj->qPos.y);

    worldX = WORLD_FROM_REGION_PX(worldX, proj->region.x);
    worldY = WORLD_FROM_REGION_PX(worldY, proj->region.y);

    res = Terrain_MeasureTileDistanceAngle(worldY, worldX, 1, +8, 0, Terrain_ProbeTileAngleAlongY);

    if (res < 0) {
        shouldExplode = TRUE;
    }

    if (shouldExplode == TRUE) {
        SpriteInstance *s = &proj->s;

        s->animId = kTakkonProjectileSprites[1].animId;
        s->variant = kTakkonProjectileSprites[1].variant;
        s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 0);

        gRunningTask->entryFn = TakkonProjectile_TaskExplode;
    }
}

bool32 TakkonProjectile_CheckPlayerCollision(TakkonShot *proj)
{
    SpriteInstance *s;
    s32 worldX, worldY;
    u8 i;

    PlayerActor *p = NULL;

    worldX = I(proj->qPos.x);
    worldY = I(proj->qPos.y);

    worldX = WORLD_FROM_REGION_PX(worldX, proj->region.x);
    worldY = WORLD_FROM_REGION_PX(worldY, proj->region.y);

    s = &proj->s;

    s->hitboxSlots[1].bounds.xMin = -3;
    s->hitboxSlots[1].bounds.yMin = -4;
    s->hitboxSlots[1].bounds.xMax = +3;
    s->hitboxSlots[1].bounds.yMax = +4;
    s->hitboxSlots[1].index = HITBOX_SLOT_EMPTY - 2;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = PLAYER_FROM_SLOT_A(i);

        if ((!EntitiesManager_IsPlayerOutOfLocalPlay(p)) && Player_HitboxOverlapsSprite(s, worldX, worldY, 1, p, 0)) {
            if (p->starPowerFrames == 0) {
                Player_HurtOnSpriteHitbox(s, worldX, worldY, 1, p);
            }

            return TRUE;
        }
    }

    return FALSE;
}

void Takkon_StepPatrol(TakkonBadnik *enemy)
{
    SpriteInstance *s = &enemy->s;

    if (s->frameFlags & FRAME_BIT_FIELD(X_FLIP, 1)) {
        if (enemy->qPos.x < enemy->qRight) {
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

AnimStepResult Takkon_UpdateSprite(TakkonBadnik *enemy)
{
    AnimStepResult acmdRes;

    SpriteInstance *s = &enemy->s;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region.x) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region.y) - gCameraState.y;

    acmdRes = SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    return acmdRes;
}

bool32 Takkon_CheckPlayerAhead(TakkonBadnik *enemy)
{
    SpriteInstance *s = &enemy->s;
    s32 worldX;
    u8 i;

    worldX = I(enemy->qPos.x);
    worldX = WORLD_FROM_REGION_PX(worldX, enemy->region.x);

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        s32 wx;

        PlayerActor *p = Badnik_GetPlayer(i);
        if (p == NULL)
            break;

        if (s->frameFlags & FRAME_BIT_FIELD(X_FLIP, 1)) {
            wx = I(p->qWorldX) - worldX;
        } else {
            wx = worldX - I(p->qWorldX);
        }

        if ((wx > 0 && wx < 100)) {
            return 1;
        }
    }

    return FALSE;
}

bool32 Takkon_CheckPlayerHit(TakkonBadnik *enemy, BadnikHitContext *ctx)
{
    SpriteInstance *s;

    ctx->mapEntity = NULL;
    ctx->mapEntityX = 0;
    ctx->defeated = 0;

    s = &enemy->s;
    ctx->spr = s;
    ctx->posX = enemy->qPos.x;
    ctx->posY = enemy->qPos.y;
    ctx->regionX = enemy->region.x;
    ctx->regionY = enemy->region.y;

    return Badnik_HandlePlayerContact(ctx);
}

bool32 Takkon_HandleDefeatOrDespawn(TakkonBadnik *enemy)
{
    BadnikHitContext ctx;

    ctx.defeated = Takkon_CheckPlayerHit(enemy, &ctx);
    ctx.spr = &enemy->s;
    ctx.posX = enemy->qSpawnPos.x;
    ctx.posY = enemy->qSpawnPos.y;
    ctx.regionX = enemy->region.x;
    ctx.regionY = enemy->region.y;
    ctx.mapEntity = enemy->mapEntry;
    ctx.mapEntityX = enemy->savedEntryX;

    return Badnik_CheckDefeatOrDespawn(&ctx);
}

void Takkon_OnDestroy(struct TaskNode *t)
{
    TakkonBadnik *enemy = TASK_PAYLOAD(t);
    VramHeap_Release(enemy->s.tiles);
}

void TakkonProjectile_Create(s32 qPosX, s32 qPosY, u16 regionX, u16 regionY)
{
    struct TaskNode *t = Tasks_Spawn(TakkonProjectile_TaskFall, sizeof(TakkonShot), 0x4040, 0, TakkonProjectile_OnDestroy);
    TakkonShot *proj = TASK_PAYLOAD(t);

    proj->qPos.x = qPosX;
    proj->qPos.y = qPosY;
    proj->region.x = regionX;
    proj->region.y = regionY;
    TakkonProjectile_InitSprite(proj);
}

void TakkonProjectile_TaskExplode(void)
{
    TakkonShot *proj = TASK_PAYLOAD(gRunningTask);
    AnimStepResult acmdRes = TakkonProjectile_UpdateSprite(proj);

    TakkonProjectile_CheckPlayerCollision(proj);

    if (acmdRes == ANIM_STEP_FINISHED) {
        Tasks_Kill(gRunningTask);
        return;
    }
}

static void TakkonProjectile_UpdatePosition(TakkonShot *proj) { proj->qPos.y += Q(3); }

AnimStepResult TakkonProjectile_UpdateSprite(TakkonShot *proj)
{
    AnimStepResult acmdRes;

    SpriteInstance *s = &proj->s;
    s->x = WORLD_FROM_REGION_PX(I(proj->qPos.x), proj->region.x) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(proj->qPos.y), proj->region.y) - gCameraState.y;

    acmdRes = SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    return acmdRes;
}

void TakkonProjectile_OnDestroy(struct TaskNode *t)
{
    TakkonShot *proj = TASK_PAYLOAD(t);
    VramHeap_Release(proj->s.tiles);
}