#include "global.h"
#include "trig.h"
#include "malloc_vram.h"
#include "game/sa3/stage/stage.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/badnik_common.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"

typedef struct {
    /* 0x00 */ EntityPlacement *mapEntry;
    /* 0x04 */ u8 id;
    /* 0x05 */ u8 savedEntryX;
    /* 0x06 */ u8 hasFired;
    /* 0x07 */ s8 direction;
    /* 0x08 */ u8 aimTimer;
    /* 0x09 */ u8 pad09;
    /* 0x0A */ u16 region[2];
    /* 0x0E */ u16 aimAngle;
    /* 0x10 */ PointS32 qSpawnPos;
    /* 0x18 */ PointS32 qPos;
    /* 0x20 */ s32 qLeft;
    /* 0x24 */ s32 qRight;
    /* 0x28 */ SpriteInstance s;
    /* 0x50 */ HitboxSlot reserved;
} BuzzerBadnik; /* size: 0x58 */

typedef struct {
    /* 0x00 */ u16 region[2];
    /* 0x04 */ u16 theta;
    u8 pad06[0x2];
    /* 0x08 */ PointS32 reserved08;
    /* 0x10 */ PointS32 qPos;
    /* 0x18 */ SpriteInstance s;
    /* 0x40 */ HitboxSlot reserved;
} BuzzerShot; /* size: 0x48 */

void Buzzer_TaskPatrol(void);
void Buzzer_InitSprite(BuzzerBadnik *enemy);
void Buzzer_TaskTurnAround(void);
void Buzzer_TaskShoot(void);
void Buzzer_OnDestroy(struct TaskNode *t);
void BuzzerProjectile_TaskFly(void);
void BuzzerProjectile_InitSprite(BuzzerShot *proj);
bool32 Buzzer_FindShotTarget(BuzzerBadnik *enemy);
void Buzzer_StepPatrol(BuzzerBadnik *enemy);
AnimStepResult Buzzer_UpdateSprite(BuzzerBadnik *enemy);
bool32 Buzzer_HandleDefeatOrDespawn(BuzzerBadnik *enemy);
AnimStepResult Condor_UpdateSprite(BuzzerBadnik *enemy);
bool32 Condor_CheckPlayerHit(BuzzerBadnik *enemy, BadnikHitContext *ctx);
void BuzzerProjectile_Create(s32 qPosX, s32 qPosY, u16 regionX, u16 regionY, u16 aimAngle);
void UpdateProjectilePos(BuzzerShot *proj);
bool32 BuzzerProjectile_CheckPlayerCollision(BuzzerShot *proj);
void BuzzerProjectile_UpdatePosition(BuzzerShot *proj);
bool32 BuzzerProjectile_CheckOffScreen(BuzzerShot *proj);
AnimStepResult BuzzerProjectile_UpdateSprite(BuzzerShot *proj);
void BuzzerProjectile_OnDestroy(struct TaskNode *t);

extern const TileLoadEntryAnimFirst kBuzzerSprites[6]; // BuzzerBadnik
extern const TileLoadEntryAnimFirst kBuzzerProjectileSprites[2]; // proj

#define IN_HALF_OPEN_RANGE(v, min, onePastMax) (((v) >= (min)) && ((v) < onePastMax))

void Buzzer_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(Buzzer_TaskPatrol, sizeof(BuzzerBadnik), 0x2100, 0, Buzzer_OnDestroy);
    BuzzerBadnik *enemy = TASK_PAYLOAD(t);
    s32 qX, qY;

    enemy->mapEntry = me;
    enemy->savedEntryX = me->x;
    enemy->id = id;
    enemy->region[0] = regionX;
    enemy->region[1] = regionY;
    enemy->aimTimer = 0;

    qX = Q(me->x * TILE_WIDTH);
    enemy->qPos.x = qX;
    qY = Q(me->y * TILE_WIDTH);
    enemy->qPos.y = qY;

    enemy->qSpawnPos.x = qX;
    enemy->qSpawnPos.y = qY;
    enemy->qLeft = qX + Q(me->params.signedParams[0] * TILE_WIDTH);
    enemy->qRight = enemy->qLeft + Q(me->params.rawParams[2] * TILE_WIDTH);
    enemy->aimAngle = 0;

    if (me->params.rawParams[4] & 0x8) {
        enemy->direction = -1;
    } else {
        enemy->direction = +1;
    }

    CpuFill16(0, &enemy->reserved.bounds, sizeof(enemy->reserved.bounds));

    Buzzer_InitSprite(enemy);

    MARK_PLACEMENT_SPAWNED(me);
}

void Buzzer_InitSprite(BuzzerBadnik *enemy)
{
    void *tiles = ANIM_VRAM_RESERVE(ANIMATION_BUZZER);
    SpriteInstance *s = &enemy->s;
    s->tiles = tiles;

    s->animId = kBuzzerSprites[0].animId;
    s->variant = kBuzzerSprites[0].variant;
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

void Buzzer_TaskPatrol(void)
{
    BuzzerBadnik *enemy = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &enemy->s;

    if (Buzzer_HandleDefeatOrDespawn(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }

    Buzzer_UpdateSprite(enemy);

    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        Buzzer_StepPatrol(enemy);

        if ((Buzzer_FindShotTarget(enemy) == TRUE) && enemy->hasFired == 0) {
            s->animId = kBuzzerSprites[2].animId;
            s->variant = kBuzzerSprites[2].variant;

            gRunningTask->entryFn = Buzzer_TaskShoot;
            return;
        }
    }

    if (((enemy->qPos.x <= enemy->qLeft) && !(s->frameFlags & FRAME_BIT_FIELD(X_FLIP, 1)))
        || (enemy->qPos.x >= enemy->qRight && (s->frameFlags & FRAME_BIT_FIELD(X_FLIP, 1)))) {
        s->animId = kBuzzerSprites[1].animId;
        s->variant = kBuzzerSprites[1].variant;
        s->lastVariantId = -1;

        gRunningTask->entryFn = Buzzer_TaskTurnAround;
    }
}

void Buzzer_TaskTurnAround(void)
{
    BuzzerBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    AnimStepResult acmdRes = Buzzer_UpdateSprite(enemy);

    if (Buzzer_HandleDefeatOrDespawn(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }

    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN) && (acmdRes == ANIM_STEP_FINISHED)) {
        SpriteInstance *s = &enemy->s;
        s->animId = kBuzzerSprites[0].animId;
        s->variant = kBuzzerSprites[0].variant;
        s->lastVariantId = -1;

        if (s->frameFlags & FRAME_BIT_MASK_X_FLIP) {
            s->frameFlags &= ~FRAME_BIT_MASK_X_FLIP;
        } else {
            s->frameFlags |= FRAME_BIT_MASK_X_FLIP;
        }

        enemy->hasFired = 0;

        gRunningTask->entryFn = Buzzer_TaskPatrol;
    }
}

void Buzzer_TaskShoot(void)
{
    BuzzerBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    Buzzer_UpdateSprite(enemy);

    if (Buzzer_HandleDefeatOrDespawn(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }

    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        if (++enemy->aimTimer > 33) {
            SpriteInstance *s = &enemy->s;
            s8 dx;
            s->animId = kBuzzerSprites[0].animId;
            s->variant = kBuzzerSprites[0].variant;
            enemy->hasFired = 1;

            if (s->frameFlags & FRAME_BIT_MASK_X_FLIP) {
                dx = +10;
            } else {
                dx = -10;
            }

            BuzzerProjectile_Create(enemy->qPos.x + Q_8_8(dx), enemy->qPos.y + Q(14), enemy->region[0], enemy->region[1], enemy->aimAngle);

            enemy->aimTimer = 0;
            gRunningTask->entryFn = Buzzer_TaskPatrol;
        }
    }
}

bool32 Buzzer_FindShotTarget(BuzzerBadnik *enemy)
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

        if ((((u16)(dir - 1) <= 254) && (s->frameFlags & FRAME_BIT_MASK_X_FLIP))
            || ((((u16)(dir + (-Q(1) - 1)) <= 254)) && !(s->frameFlags & FRAME_BIT_MASK_X_FLIP))) {
            if ((ABS(worldX - I(p->qWorldX)) < 100) && (ABS(worldY - I(p->qWorldY)) < 100)) {
                enemy->aimAngle = dir;
                return TRUE;
            }
        }
    }

    return FALSE;
}

void BuzzerProjectile_InitSprite(BuzzerShot *enemy)
{
    void *tiles = ANIM_VRAM_RESERVE(ANIMATION_BUZZER_PROJ);
    SpriteInstance *s = &enemy->s;
    s->tiles = tiles;

    s->animId = kBuzzerProjectileSprites[0].animId;
    s->variant = kBuzzerProjectileSprites[0].variant;
    s->lastVariantId = -1;
    s->x = I(enemy->qPos.x) - gCameraState.x;
    s->y = I(enemy->qPos.y) - gCameraState.y;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(19);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;

    SpriteAnim_Step(s);
}

bool32 BuzzerProjectile_CheckPlayerCollision(BuzzerShot *proj)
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

        if ((!EntitiesManager_IsPlayerOutOfLocalPlay(p)) && Player_HitboxOverlapsSprite(s, worldX, worldY, 1, p, 0)) {
            if (p->starPowerFrames == 0) {
                Player_HurtOnSpriteHitbox(s, worldX, worldY, 1, p);
            }

            return TRUE;
        }
    }

    return FALSE;
}

// NOTE: Like Condor_StepPatrol, but (enemy->qPos.x < enemy->qRight) instead of <=.
void Buzzer_StepPatrol(BuzzerBadnik *enemy)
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

AnimStepResult Buzzer_UpdateSprite(BuzzerBadnik *enemy)
{
    AnimStepResult acmdRes;

    SpriteInstance *s = &enemy->s;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;

    acmdRes = SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    return acmdRes;
}

bool32 Buzzer_CheckPlayerHit(BuzzerBadnik *enemy, BadnikHitContext *ctx)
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

bool32 Buzzer_HandleDefeatOrDespawn(BuzzerBadnik *enemy)
{
    BadnikHitContext ctx;

    ctx.defeated = Buzzer_CheckPlayerHit(enemy, &ctx);
    ctx.spr = &enemy->s;
    ctx.posX = enemy->qSpawnPos.x;
    ctx.posY = enemy->qSpawnPos.y;
    ctx.regionX = enemy->region[0];
    ctx.regionY = enemy->region[1];
    ctx.mapEntity = enemy->mapEntry;
    ctx.mapEntityX = enemy->savedEntryX;

    return Badnik_CheckDefeatOrDespawn(&ctx);
}

void Buzzer_OnDestroy(struct TaskNode *t)
{
    BuzzerBadnik *enemy = TASK_PAYLOAD(t);
    VramHeap_Release(enemy->s.tiles);
}

void BuzzerProjectile_Create(s32 qPosX, s32 qPosY, u16 regionX, u16 regionY, u16 aimAngle)
{
    struct TaskNode *t = Tasks_Spawn(BuzzerProjectile_TaskFly, sizeof(BuzzerShot), 0x4040, 0, BuzzerProjectile_OnDestroy);
    BuzzerShot *proj = TASK_PAYLOAD(t);

    proj->qPos.x = qPosX;
    proj->qPos.y = qPosY;
    proj->reserved08.x = qPosX;
    proj->reserved08.y = qPosY;
    proj->region[0] = regionX;
    proj->region[1] = regionY;
    proj->theta = aimAngle;

    // CpuFill16(0, &proj->reserved.b, sizeof(proj->reserved.b));

    BuzzerProjectile_InitSprite(proj);
}

void BuzzerProjectile_TaskFly(void)
{
    BuzzerShot *proj = TASK_PAYLOAD(gRunningTask);
    BuzzerProjectile_UpdatePosition(proj);
    BuzzerProjectile_UpdateSprite(proj);
    BuzzerProjectile_CheckPlayerCollision(proj);

    if (BuzzerProjectile_CheckOffScreen(proj) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }
}

void BuzzerProjectile_UpdatePosition(BuzzerShot *proj)
{
    proj->qPos.y += SIN_AS_Q8(((proj->theta >> 2) & 0xFF) * 4) * 2;
    proj->qPos.x += COS_AS_Q8(((proj->theta >> 2) & 0xFF) * 4) * 2;
}

bool32 BuzzerProjectile_CheckOffScreen(BuzzerShot *proj)
{
    s16 screenX, screenY;
    screenX = WORLD_FROM_REGION_PX(I(proj->qPos.x), proj->region[0]) - gCameraState.x;
    screenY = WORLD_FROM_REGION_PX(I(proj->qPos.y), proj->region[1]) - gCameraState.y;

    // TODO: This condition is weird, can we check it differently?
    if (!IN_HALF_OPEN_RANGE(screenX, 0, DISPLAY_WIDTH + 1) || !IN_HALF_OPEN_RANGE(screenY, 0, DISPLAY_HEIGHT + 1)) {
        return TRUE;
    }

    return FALSE;
}

AnimStepResult BuzzerProjectile_UpdateSprite(BuzzerShot *proj)
{
    AnimStepResult acmdRes;

    SpriteInstance *s = &proj->s;
    s->x = WORLD_FROM_REGION_PX(I(proj->qPos.x), proj->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(proj->qPos.y), proj->region[1]) - gCameraState.y;

    acmdRes = SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    return acmdRes;
}

void BuzzerProjectile_OnDestroy(struct TaskNode *t)
{
    BuzzerShot *proj = TASK_PAYLOAD(t);
    VramHeap_Release(proj->s.tiles);
}
