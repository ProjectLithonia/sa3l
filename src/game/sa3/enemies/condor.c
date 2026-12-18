#include "global.h"
#include "task.h"
#include "malloc_vram.h"
#include "game/sa3/stage/stage.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/terrain_collision.h"
#include "game/badnik_common.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"

typedef struct {
    /* 0x00 */ EntityPlacement *mapEntry;
    /* 0x04 */ u8 id;
    /* 0x05 */ u8 savedEntryX;
    /* 0x06 */ u8 hasDived;
    /* 0x07 */ u8 pad07;
    /* 0x08 */ u16 diveProgress;
    /* 0x0A */ u16 region[2];
    /* 0x0E */ s8 direction;
    /* 0x0F */ u8 pad0F;
    /* 0x18 */ s32 qDiveTargetX;
    /* 0x1C */ s32 qDiveTargetY;
    /* 0x18 */ s32 qDiveStartX;
    /* 0x1C */ s32 qDiveStartY;
    /* 0x20 */ PointS32 qSpawnPos;
    /* 0x28 */ PointS32 qPos;
    /* 0x30 */ s32 qLeft;
    /* 0x34 */ s32 qRight;
    /* 0x38 */ SpriteInstance s;
    /* 0x60 */ HitboxSlot reserved;
} CondorBadnik; /* size: 0x68 */

typedef struct {
    /* 0x00 */ u16 region[2];
    /* 0x04 */ PointS32 qPos;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ HitboxSlot reserved;
} CondorShot; /* size: 0x3C */

void Condor_TaskPatrol(void);
void CondorProjectile_TaskFall(void);
void Condor_OnDestroy(struct TaskNode *t);
static void CondorProjectile_InitSprite(CondorShot *proj);
void Aotento_TaskDescend(void);
void Condor_TaskDive(void);
void Condor_TaskTurnAround(void);
void Condor_TaskDropOrResume(void);
void Condor_InitSprite(CondorBadnik *enemy);
void Condor_TaskRise(void);
bool32 Condor_StepDive(CondorBadnik *enemy);
bool32 Condor_StepRise(CondorBadnik *enemy);
bool32 Condor_FindDiveTarget(CondorBadnik *enemy);
bool32 CondorProjectile_CheckPlayerCollision(CondorShot *proj);
void Condor_StepPatrol(CondorBadnik *enemy);
AnimStepResult Condor_UpdateSprite(CondorBadnik *enemy);
bool32 Condor_CheckPlayerHit(CondorBadnik *enemy, BadnikHitContext *ctx);
bool32 Condor_HandleDefeatOrDespawn(CondorBadnik *enemy);
bool32 Aotento_RiseAndHover(CondorBadnik *enemy);
void CondorProjectile_Create(s32 qPosX, s32 qPosY, u16 regionX, u16 regionY);
void CondorProjectile_TaskExplode(void);
void CondorProjectile_UpdatePosition(CondorShot *proj);
AnimStepResult CondorProjectile_UpdateSprite(CondorShot *proj);
void CondorProjectile_OnDestroy(struct TaskNode *t);

extern const TileLoadEntryAnimFirst kCondorSprites[6]; // CondorBadnik
// extern const TileLoadEntryAnimFirst kCondorProjectileSprites[2] = {{ANIMATION_CONDOR_PROJ, 0, 16}, {ANIMATION_CONDOR_PROJ_EXPLOSION, 0, 16}}; // proj
extern const TileLoadEntryAnimFirst kCondorProjectileSprites[2]; // proj

#define IN_HALF_OPEN_RANGE(v, min, onePastMax) (((v) >= (min)) && ((v) < onePastMax))

void Condor_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(Condor_TaskPatrol, sizeof(CondorBadnik), 0x2100, 0, Condor_OnDestroy);
    CondorBadnik *enemy = TASK_PAYLOAD(t);
    s32 qX, qY;

    enemy->mapEntry = me;
    enemy->savedEntryX = me->x;
    enemy->hasDived = 0;
    enemy->id = id;
    enemy->region[0] = regionX;
    enemy->region[1] = regionY;

    qX = Q(me->x * TILE_WIDTH);
    enemy->qPos.x = qX;
    qY = Q(me->y * TILE_WIDTH);
    enemy->qPos.y = qY;

    enemy->qSpawnPos.x = qX;
    enemy->qSpawnPos.y = qY;
    enemy->qLeft = qX + Q(me->params.signedParams[0] * TILE_WIDTH);
    enemy->qRight = enemy->qLeft + Q(me->params.rawParams[2] * TILE_WIDTH);
    enemy->diveProgress = 0;

    if (me->params.rawParams[4] & 0x8) {
        enemy->direction = -1;
    } else {
        enemy->direction = +1;
    }

    CpuFill16(0, &enemy->reserved.bounds, sizeof(enemy->reserved.bounds));

    Condor_InitSprite(enemy);

    MARK_PLACEMENT_SPAWNED(me);
}

void Condor_InitSprite(CondorBadnik *enemy)
{
    void *tiles = ANIM_VRAM_RESERVE(ANIMATION_CONDOR);
    SpriteInstance *s = &enemy->s;
    s->tiles = tiles;

    s->animId = kCondorSprites[0].animId;
    s->variant = kCondorSprites[0].variant;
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

void Condor_TaskPatrol(void)
{
    CondorBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        Condor_StepPatrol(enemy);
    }

    if (Condor_HandleDefeatOrDespawn(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }

    Condor_UpdateSprite(enemy);

    if ((Condor_FindDiveTarget(enemy) == TRUE) && enemy->hasDived == 0) {
        SpriteInstance *s = &enemy->s;
        s->animId = kCondorSprites[2].animId;
        s->variant = kCondorSprites[2].variant;

        enemy->qDiveStartX = enemy->qPos.x;
        enemy->qDiveStartY = enemy->qPos.y;

        gRunningTask->entryFn = Condor_TaskDive;
    } else if ((enemy->qPos.x <= enemy->qLeft) || enemy->qPos.x >= enemy->qRight) {
        SpriteInstance *s = &enemy->s;

        s->animId = kCondorSprites[1].animId;
        s->variant = kCondorSprites[1].variant;

        gRunningTask->entryFn = Condor_TaskTurnAround;
    }
}

void Condor_TaskDive(void)
{
    CondorBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    Condor_UpdateSprite(enemy);

    if (Condor_HandleDefeatOrDespawn(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }

    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN) && (Condor_StepDive(enemy) == TRUE)) {
        SpriteInstance *s = &enemy->s;
        s->animId = kCondorSprites[3].animId;
        s->variant = kCondorSprites[3].variant;

        enemy->hasDived = 1;

        gRunningTask->entryFn = Condor_TaskDropOrResume;
    }
}

void Condor_TaskTurnAround(void)
{
    CondorBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    AnimStepResult acmdRes = Condor_UpdateSprite(enemy);

    if (Condor_HandleDefeatOrDespawn(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }

    if (acmdRes == ANIM_STEP_FINISHED) {
        SpriteInstance *s = &enemy->s;
        s->animId = kCondorSprites[0].animId;
        s->variant = kCondorSprites[0].variant;

        if (s->frameFlags & FRAME_BIT_FIELD(X_FLIP, 1)) {
            FRAME_BIT_LOWER(s, X_FLIP);
        } else {
            FRAME_BIT_RAISE(s, X_FLIP);
        }

        enemy->hasDived = 0;
        gRunningTask->entryFn = Condor_TaskPatrol;
    }
}

void Condor_TaskDropOrResume(void)
{
    CondorBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    AnimStepResult acmdRes = Condor_UpdateSprite(enemy);

    if (Condor_HandleDefeatOrDespawn(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }

    if (acmdRes == ANIM_STEP_FINISHED) {
        if (enemy->qPos.y > enemy->qSpawnPos.y) {
            SpriteInstance *s = &enemy->s;
            s->animId = kCondorSprites[4].animId;
            s->variant = kCondorSprites[4].variant;

            CondorProjectile_Create(enemy->qPos.x, enemy->qPos.y, enemy->region[0], enemy->region[1]);

            if (enemy->qPos.x < enemy->qLeft) {
                enemy->qDiveStartX = enemy->qLeft;
            } else if (enemy->qPos.x > enemy->qRight) {
                enemy->qDiveStartX = enemy->qRight;
            } else {
                enemy->qDiveStartX = enemy->qDiveTargetX - Q(enemy->region[0] << 8);
            }

            gRunningTask->entryFn = Condor_TaskRise;
        } else {
            SpriteInstance *s = &enemy->s;
            s->animId = kCondorSprites[0].animId;
            s->variant = kCondorSprites[0].variant;
            gRunningTask->entryFn = Condor_TaskPatrol;
        }
    }
}

void Condor_TaskRise(void)
{
    CondorBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    if (Condor_HandleDefeatOrDespawn(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }

    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN) && (Condor_StepRise(enemy) == TRUE)) {
        SpriteInstance *s = &enemy->s;
        s->animId = kCondorSprites[5].animId;
        s->variant = kCondorSprites[5].variant;
        Condor_UpdateSprite(enemy);
        gRunningTask->entryFn = Condor_TaskDropOrResume;
    } else {
        Condor_UpdateSprite(enemy);
    }
}

bool32 Condor_StepDive(CondorBadnik *enemy)
{
    s32 endpoints[4];
    u32 unusedA, unusedB;

    endpoints[0] = enemy->qDiveStartX;
    endpoints[1] = enemy->qDiveStartY;
    endpoints[2] = enemy->qDiveTargetX - Q(enemy->region[0] << 8);
    endpoints[3] = enemy->qDiveTargetY - Q(enemy->region[1] << 8);

    enemy->qPos.y = endpoints[1] + (((endpoints[3] - endpoints[1]) >> 6) * (enemy->diveProgress >> 6));
    enemy->qPos.x = endpoints[0] + (((endpoints[2] - endpoints[0]) >> 6) * (enemy->diveProgress >> 6));

    enemy->diveProgress += 0x80;

    if (enemy->diveProgress >> 6 >= 64) {
        return TRUE;
    } else {
        return FALSE;
    }
}

bool32 Condor_StepRise(CondorBadnik *enemy)
{
    s32 endpoints[4];
    u32 unusedA, unusedB;

    endpoints[0] = enemy->qDiveStartX;
    endpoints[1] = enemy->qDiveStartY;
    endpoints[2] = enemy->qDiveTargetX - Q(enemy->region[0] << 8);
    endpoints[3] = enemy->qDiveTargetY - Q(enemy->region[1] << 8);

    enemy->qPos.y = endpoints[1] + (((endpoints[3] - endpoints[1]) >> 6) * (enemy->diveProgress >> 6));
    enemy->qPos.x = endpoints[0] + (((endpoints[2] - endpoints[0]) >> 6) * (enemy->diveProgress >> 6));

    enemy->diveProgress -= 0x80;

    if (enemy->diveProgress >> 6 >= 64) {
        enemy->diveProgress = 0;
        return TRUE;
    } else {
        return FALSE;
    }
}

bool32 Condor_FindDiveTarget(CondorBadnik *enemy)
{
    SpriteInstance *s = &enemy->s;
    PlayerActor *p;
    s32 worldX;
    s32 worldY;
    s32 dir;
    u8 i;

    worldX = I(enemy->qPos.x);
    worldY = I(enemy->qPos.y);
    worldX = (WORLD_FROM_REGION_PX(worldX, enemy->region[0]));
    worldY = (WORLD_FROM_REGION_PX(worldY, enemy->region[1]));

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = Badnik_GetPlayer(i);
        if (p == NULL)
            break;

        dir = (u16)Sprite_CalcVectorAngle(I(p->qWorldY) - worldY, I(p->qWorldX) - worldX);

        if ((((u16)(dir - 1) <= 254) && (s->frameFlags & FRAME_BIT_MASK_X_FLIP))
            || ((((u16)(dir + (-Q(1) - 1)) <= 254)) && !(s->frameFlags & FRAME_BIT_MASK_X_FLIP))) {
            if (ABS(worldX - I(p->qWorldX)) < 100) {
                s32 wy26 = worldY + 26;
                if ((ABS(wy26 - I(p->qWorldY)) < 100) && (worldY < I(p->qWorldY) - 26)) {
                    enemy->qDiveTargetX = p->qWorldX;
                    enemy->qDiveTargetY = p->qWorldY - Q(26);
                    return TRUE;
                }
            }
        }
    }

    return FALSE;
}

static void CondorProjectile_InitSprite(CondorShot *proj)
{
    void *tiles = ANIM_VRAM_RESERVE(ANIMATION_CONDOR_PROJ_EXPLOSION);
    SpriteInstance *s = &proj->s;
    s->tiles = tiles;

    s->animId = kCondorProjectileSprites[0].animId;
    s->variant = kCondorProjectileSprites[0].variant;
    s->lastVariantId = -1;
    s->x = I(proj->qPos.x) - gCameraState.x;
    s->y = I(proj->qPos.y) - gCameraState.y;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(19);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;

    SpriteAnim_Step(s);
}

void CondorProjectile_TaskFall(void)
{
    CondorShot *proj = TASK_PAYLOAD(gRunningTask);
    bool32 shouldExplode = FALSE;
    s32 worldX, worldY;
    s32 res;

    CondorProjectile_UpdatePosition(proj);

    CondorProjectile_UpdateSprite(proj);

    if (CondorProjectile_CheckPlayerCollision(proj) == TRUE) {
        shouldExplode = TRUE;
    }

    worldX = I(proj->qPos.x);
    worldY = I(proj->qPos.y);

    worldX = WORLD_FROM_REGION_PX(worldX, proj->region[0]);
    worldY = WORLD_FROM_REGION_PX(worldY, proj->region[1]);

    res = Terrain_MeasureTileDistanceAngle(worldY, worldX, 1, +8, 0, Terrain_ProbeTileAngleAlongY);

    if (res < 0) {
        shouldExplode = TRUE;
    }

    if (shouldExplode == TRUE) {
        SpriteInstance *s = &proj->s;

        s->animId = kCondorProjectileSprites[1].animId;
        s->variant = kCondorProjectileSprites[1].variant;
        s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 0);

        gRunningTask->entryFn = CondorProjectile_TaskExplode;
    }
}

bool32 CondorProjectile_CheckPlayerCollision(CondorShot *proj)
{
    SpriteInstance *s;
    s32 worldX, worldY;
    u8 i;

    PlayerActor *p = NULL;

    worldX = I(proj->qPos.x);
    worldY = I(proj->qPos.y);

    worldX = WORLD_FROM_REGION_PX(worldX, proj->region[0]);
    worldY = WORLD_FROM_REGION_PX(worldY, proj->region[1]);

    s = &proj->s;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = PLAYER_FROM_SLOT_A(i);

        if ((!EntitiesManager_IsPlayerOutOfLocalPlay(p)) && (p->identityBits.inputSource == 1 || p->identityBits.inputSource == 2 || p->identityBits.inputSource == 4)
            && Player_HitboxOverlapsSprite(s, worldX, worldY, 1, p, 0)) {
            if (p->starPowerFrames == 0) {
                Player_HurtOnSpriteHitbox(s, worldX, worldY, 1, p);
            }

            return TRUE;
        }
    }

    return FALSE;
}

void Condor_StepPatrol(CondorBadnik *enemy)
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

AnimStepResult Condor_UpdateSprite(CondorBadnik *enemy)
{
    AnimStepResult acmdRes;

    SpriteInstance *s = &enemy->s;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;

    acmdRes = SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    return acmdRes;
}

bool32 Condor_CheckPlayerHit(CondorBadnik *enemy, BadnikHitContext *ctx)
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

bool32 Condor_HandleDefeatOrDespawn(CondorBadnik *enemy)
{
    BadnikHitContext ctx;

    ctx.defeated = Condor_CheckPlayerHit(enemy, &ctx);
    ctx.spr = &enemy->s;
    ctx.posX = enemy->qSpawnPos.x;
    ctx.posY = enemy->qSpawnPos.y;
    ctx.regionX = enemy->region[0];
    ctx.regionY = enemy->region[1];
    ctx.mapEntity = enemy->mapEntry;
    ctx.mapEntityX = enemy->savedEntryX;

    return Badnik_CheckDefeatOrDespawn(&ctx);
}

void Condor_OnDestroy(struct TaskNode *t)
{
    CondorBadnik *enemy = TASK_PAYLOAD(t);
    VramHeap_Release(enemy->s.tiles);
}

void CondorProjectile_Create(s32 qPosX, s32 qPosY, u16 regionX, u16 regionY)
{
    struct TaskNode *t = Tasks_Spawn(CondorProjectile_TaskFall, sizeof(CondorShot), 0x4040, 0, CondorProjectile_OnDestroy);
    CondorShot *proj = TASK_PAYLOAD(t);

    proj->qPos.x = qPosX;
    proj->qPos.y = qPosY;
    proj->region[0] = regionX;
    proj->region[1] = regionY;

    CpuFill16(0, &proj->reserved.bounds, sizeof(proj->reserved.bounds));

    CondorProjectile_InitSprite(proj);
}

void CondorProjectile_TaskExplode(void)
{
    CondorShot *proj = TASK_PAYLOAD(gRunningTask);
    AnimStepResult acmdRes = CondorProjectile_UpdateSprite(proj);

    CondorProjectile_CheckPlayerCollision(proj);

    if (acmdRes == ANIM_STEP_FINISHED) {
        Tasks_Kill(gRunningTask);
        return;
    }
}

void CondorProjectile_UpdatePosition(CondorShot *proj) { proj->qPos.y += Q(2); }

AnimStepResult CondorProjectile_UpdateSprite(CondorShot *proj)
{
    AnimStepResult acmdRes;

    SpriteInstance *s = &proj->s;
    s->x = WORLD_FROM_REGION_PX(I(proj->qPos.x), proj->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(proj->qPos.y), proj->region[1]) - gCameraState.y;

    acmdRes = SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    return acmdRes;
}

void CondorProjectile_OnDestroy(struct TaskNode *t)
{
    CondorShot *proj = TASK_PAYLOAD(t);
    VramHeap_Release(proj->s.tiles);
}