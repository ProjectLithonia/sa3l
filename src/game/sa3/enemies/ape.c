#include "global.h"
#include "trig.h"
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
    /* 0x06 */ u8 hasThrown;
    /* 0x07 */ s8 direction;
    /* 0x08 */ u16 swingAngle;
    /* 0x0A */ u16 region[2];
    /* 0x0E */ u16 throwDelay;
    /* 0x10 */ s32 lastThrowTime;
    /* 0x14 */ PointS32 qPivotPos;
    /* 0x1C */ PointS32 qPos;
    /* 0x24 */ SpriteInstance sprTether;
    /* 0x4C */ SpriteInstance sprBody;
    /* 0x54 */ HitboxSlot reserved;
} ApeBadnik; /* size: 0x7C */

typedef struct {
    /* 0x00 */ u8 bounceCount;
    /* 0x01 */ s8 direction;
    /* 0x02 */ s8 launchDirY;
    /* 0x03 */ u8 pad03;
    /* 0x04 */ u16 region[2];
    /* 0x08 */ u16 framesSinceLanding;
    /* 0x0A */ u16 reserved0A;
    /* 0x0C */ u16 qFallSpeed;
    /* 0x0E */ u16 pad0E;
    /* 0x10 */ PointS32 qPos;
    /* 0x18 */ SpriteInstance s;
    /* 0x40 */ HitboxSlot reserved;
} ApeShot; /* size: 0x48 */

void Ape_TaskSwing(void);
void Ape_InitSprites(ApeBadnik *);
void Ape_TaskThrow(void);
void Ape_StepSwing(ApeBadnik *);
bool32 Ape_CheckPlayerInFront(ApeBadnik *);
AnimStepResult Ape_UpdateSprites(ApeBadnik *);
bool32 ApeProjectile_CheckPlayerCollision(ApeShot *);
bool32 Ape_HandleDefeatOrDespawn(ApeBadnik *);
void ApeProjectile_TaskExplode(void);
void ApeProjectile_UpdatePosition(ApeShot *);
AnimStepResult ApeProjectile_UpdateSprite(ApeShot *);
static void ApeProjectile_InitSprite(ApeShot *proj);
void Ape_OnDestroy(struct TaskNode *t);
void ApeProjectile_Create(s32 qPosX, s32 qPosY, u16 regionX, u16 regionY, s8 direction);
void ApeProjectile_OnDestroy(struct TaskNode *t);

extern const TileLoadEntryAnimFirst kApeSprites[6]; // Buzzer
extern const TileLoadEntryAnimFirst kApeProjectileSprites[2]; // proj

#define IN_HALF_OPEN_RANGE(v, min, onePastMax) (((v) >= (min)) && ((v) < onePastMax))

void Ape_CreateSwingRight(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(Ape_TaskSwing, sizeof(ApeBadnik), 0x2100, 0, Ape_OnDestroy);
    ApeBadnik *enemy = TASK_PAYLOAD(t);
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

    enemy->qPivotPos.x = qX;
    enemy->qPivotPos.y = qY;
    enemy->swingAngle = 0xC0;
    enemy->throwDelay = 22;
    enemy->hasThrown = 0;

    CpuFill16(0, &enemy->reserved.bounds, sizeof(enemy->reserved.bounds));
    CpuFill16(0, &enemy->sprBody.hitboxSlots[0].bounds, sizeof(enemy->sprBody.hitboxSlots[0].bounds));
    CpuFill16(0, &enemy->sprTether.hitboxSlots[0].bounds, sizeof(enemy->sprTether.hitboxSlots[0].bounds));

    Ape_InitSprites(enemy);

    MARK_PLACEMENT_SPAWNED(me);
}

void Ape_CreateSwingLeft(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(Ape_TaskSwing, sizeof(ApeBadnik), 0x2100, 0, Ape_OnDestroy);
    ApeBadnik *enemy = TASK_PAYLOAD(t);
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

    enemy->qPivotPos.x = qX;
    enemy->qPivotPos.y = qY;
    enemy->swingAngle = 0x40;
    enemy->throwDelay = 22;
    enemy->hasThrown = 0;

    CpuFill16(0, &enemy->reserved.bounds, sizeof(enemy->reserved.bounds));
    CpuFill16(0, &enemy->sprBody.hitboxSlots[0].bounds, sizeof(enemy->sprBody.hitboxSlots[0].bounds));
    CpuFill16(0, &enemy->sprTether.hitboxSlots[0].bounds, sizeof(enemy->sprTether.hitboxSlots[0].bounds));

    Ape_InitSprites(enemy);

    MARK_PLACEMENT_SPAWNED(me);
}

void Ape_InitSprites(ApeBadnik *enemy)
{
    void *tiles = VramHeap_Acquire(ANIM_TILE_BUDGET(ANIMATION_APE) + ANIM_TILE_BUDGET_VARIANT(ANIMATION_APE, 2));
    SpriteInstance *s = &enemy->sprTether;
    s->tiles = tiles;
    tiles += kApeSprites[2].tileCount * TILE_SIZE_4BPP;

    s->animId = kApeSprites[2].animId;
    s->variant = kApeSprites[2].variant;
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

    s = &enemy->sprBody;
    s->tiles = tiles;

    s->animId = kApeSprites[0].animId;
    s->variant = kApeSprites[0].variant;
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

void Ape_TaskSwing(void)
{
    ApeBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        Ape_StepSwing(enemy);
    }

    if (Ape_HandleDefeatOrDespawn(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }

    Ape_UpdateSprites(enemy);

    if ((Ape_CheckPlayerInFront(enemy) == TRUE) && ((gStageData.timer - enemy->lastThrowTime) >= 120)) {
        SpriteInstance *s = &enemy->sprBody;
        s->animId = kApeSprites[1].animId;
        s->variant = kApeSprites[1].variant;

        gRunningTask->entryFn = Ape_TaskThrow;
        return;
    }
}

void Ape_TaskThrow(void)
{
    ApeBadnik *enemy = TASK_PAYLOAD(gRunningTask);
    AnimStepResult acmdRes;

    acmdRes = Ape_UpdateSprites(enemy);

    if (Ape_HandleDefeatOrDespawn(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }

    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        s8 dir;

        if (enemy->throwDelay > 22 && enemy->hasThrown == 0) {
            if (enemy->sprBody.frameFlags & FRAME_BIT_FIELD(X_FLIP, 1)) {
                dir = +1;
            } else {
                dir = -1;
            }

            ApeProjectile_Create(enemy->qPos.x, enemy->qPos.y, enemy->region[0], enemy->region[1], dir);
            enemy->hasThrown = 1;
        } else {
            enemy->throwDelay--;
        }

        if (acmdRes == ANIM_STEP_FINISHED) {
            SpriteInstance *s = &enemy->sprBody;
            s->animId = kApeSprites[0].animId;
            s->variant = kApeSprites[0].variant;
            enemy->lastThrowTime = gStageData.timer;
            enemy->throwDelay = 22;
            enemy->hasThrown = 0;

            gRunningTask->entryFn = Ape_TaskSwing;
        }
    }
}

void Ape_StepSwing(ApeBadnik *enemy)
{
    u32 secondArcStart = 160;
    u32 chk;
    SpriteInstance *s2 = &enemy->sprBody;

    const u32 rangeMax[2] = { 84, 212 };

    chk = enemy->swingAngle;
    if (IN_HALF_OPEN_RANGE(chk, 45, rangeMax[0]) || IN_HALF_OPEN_RANGE(chk, 173, rangeMax[1])) {
        enemy->swingAngle += 3;
    } else {
        enemy->swingAngle++;
    }
    // _0805A8D6

    if (enemy->swingAngle > 224) {
        enemy->swingAngle = 32;
    }

    if (IN_HALF_OPEN_RANGE(enemy->swingAngle, 97, secondArcStart)) {
        enemy->swingAngle = secondArcStart;
    }

    if (((u16)(enemy->swingAngle - 1) <= 62) || ((u16)(enemy->swingAngle - 193) <= 62)) {
        FRAME_BIT_RAISE(s2, X_FLIP);
    } else {
        FRAME_BIT_LOWER(s2, X_FLIP);
    }

    enemy->qPos.x = enemy->qPivotPos.x + COS_AS_Q8((u8)enemy->swingAngle * 4) * 32;
    enemy->qPos.y = enemy->qPivotPos.y + ABS(SIN_AS_Q8((u8)enemy->swingAngle * 4) * 32) - Q(10);
}

bool32 Ape_CheckPlayerInFront(ApeBadnik *enemy)
{
    SpriteInstance *s = &enemy->sprBody;
    s32 worldX;
    s32 worldY;
    s32 dir;
    u8 i;

    worldX = I(enemy->qPos.x);
    worldY = I(enemy->qPos.y);
    worldX = (WORLD_FROM_REGION_PX(worldX, enemy->region[0]));
    worldY = (WORLD_FROM_REGION_PX(worldY, enemy->region[1]));

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = Badnik_GetPlayer(i);
        if (p == NULL)
            break;

        dir = (u16)Sprite_CalcVectorAngle(I(p->qWorldY) - worldY, I(p->qWorldX) - worldX);
        if (((((u16)(dir + ~Q(3)) < 255) || ((u16)(dir - 1) < 255)) && (s->frameFlags & FRAME_BIT_MASK_X_FLIP))
            || ((((u16)(dir + ~Q(1)) < 511)) && !(s->frameFlags & FRAME_BIT_MASK_X_FLIP))) {
            return TRUE;
        }
    }

    return FALSE;
}

AnimStepResult Ape_UpdateSprites(ApeBadnik *enemy)
{
    AnimStepResult acmdRes;
    u8 i = 0;

    SpriteInstance *s = &enemy->sprBody;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;

    acmdRes = SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    for (i = 0; i < 5; i++) {
        s32 ix16;

        s = &enemy->sprTether;
        s->x = I(enemy->qPos.x + ((enemy->qPivotPos.x - enemy->qPos.x) >> 6) * (ix16 = i * 16));
        s->x += (enemy->region[0] << 8) - gCameraState.x;
        s->y = I(enemy->qPos.y + ((enemy->qPivotPos.y - enemy->qPos.y) >> 6) * ix16);
        s->y += (enemy->region[1] << 8) - gCameraState.y;

        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }

    return acmdRes;
}

static void ApeProjectile_InitSprite(ApeShot *proj)
{
    void *tiles = VramHeap_Acquire(ANIM_TILE_BUDGET(ANIMATION_APE_PROJ) + ANIM_TILE_BUDGET(ANIMATION_CONDOR_PROJ_EXPLOSION));
    SpriteInstance *s = &proj->s;
    s->tiles = tiles;
    tiles += kApeProjectileSprites[0].tileCount * TILE_SIZE_4BPP;

    s->animId = kApeProjectileSprites[0].animId;
    s->variant = kApeProjectileSprites[0].variant;
    s->lastVariantId = -1;
    s->x = I(proj->qPos.x) - gCameraState.x;
    s->y = I(proj->qPos.y) - gCameraState.y;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(18);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 0);
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;

    SpriteAnim_Step(s);
}

void ApeProjectile_TaskBounce(void)
{
    ApeShot *proj = TASK_PAYLOAD(gRunningTask);
    bool32 unusedHitFlag = FALSE;
    s32 worldX, worldY;
    s32 res;

    if (((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) && (proj->bounceCount == 0 || proj->bounceCount == 1)) {
        ApeProjectile_UpdatePosition(proj);
    }

    ApeProjectile_UpdateSprite(proj);
    ApeProjectile_CheckPlayerCollision(proj);

    worldX = I(proj->qPos.x);
    worldY = I(proj->qPos.y);

    worldX = WORLD_FROM_REGION_PX(I(proj->qPos.x), proj->region[0]);
    worldY = WORLD_FROM_REGION_PX(I(proj->qPos.y), proj->region[1]);

    res = Terrain_MeasureTileDistanceAngle(worldY, worldX, 1, +8, 0, Terrain_ProbeTileAngleAlongY);

    if (res < 0) {
        proj->qPos.y += Q(res);
        proj->bounceCount++;
        proj->qFallSpeed = 0;
        proj->launchDirY = -1;

        if (proj->bounceCount >= 2) {
            proj->bounceCount = 2;
        }
    }

    if (proj->bounceCount != 0) {
        proj->framesSinceLanding++;
    }

    if ((proj->bounceCount == 2) && (proj->framesSinceLanding >= 60)) {
        SpriteInstance *s = &proj->s;

        s->animId = kApeProjectileSprites[1].animId;
        s->variant = kApeProjectileSprites[1].variant;
        s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 0);

        gRunningTask->entryFn = ApeProjectile_TaskExplode;
    }
}

bool32 ApeProjectile_CheckPlayerCollision(ApeShot *proj)
{
    s32 worldX, worldY;
    SpriteInstance *s;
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

bool32 Ape_CheckPlayerHit(ApeBadnik *enemy, BadnikHitContext *ctx)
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

bool32 Ape_HandleDefeatOrDespawn(ApeBadnik *enemy)
{
    BadnikHitContext ctx;

    ctx.defeated = Ape_CheckPlayerHit(enemy, &ctx);
    ctx.spr = &enemy->sprBody;
    ctx.posX = enemy->qPivotPos.x;
    ctx.posY = enemy->qPivotPos.y;
    ctx.regionX = enemy->region[0];
    ctx.regionY = enemy->region[1];
    ctx.mapEntity = enemy->mapEntry;
    ctx.mapEntityX = enemy->savedEntryX;

    return Badnik_CheckDefeatOrDespawn(&ctx);
}

void Ape_OnDestroy(struct TaskNode *t)
{
    ApeBadnik *enemy = TASK_PAYLOAD(t);
    VramHeap_Release(enemy->sprTether.tiles);
}

void ApeProjectile_Create(s32 qPosX, s32 qPosY, u16 regionX, u16 regionY, s8 direction)
{
    struct TaskNode *t = Tasks_Spawn(ApeProjectile_TaskBounce, sizeof(ApeShot), 0x4040, 0, ApeProjectile_OnDestroy);
    ApeShot *proj = TASK_PAYLOAD(t);

    proj->qPos.x = qPosX + Q(direction * 5);
    proj->qPos.y = qPosY;
    proj->region[0] = regionX;
    proj->region[1] = regionY;
    proj->bounceCount = 0;
    proj->direction = direction;
    proj->launchDirY = -1;
    proj->reserved0A = 0;
    proj->qFallSpeed = 0;
    proj->framesSinceLanding = 0;

    CpuFill16(0, &proj->reserved.bounds, sizeof(proj->reserved.bounds));
    CpuFill16(0, &proj->s.hitboxSlots[0].bounds, sizeof(proj->s.hitboxSlots[0].bounds));

    ApeProjectile_InitSprite(proj);
}

void ApeProjectile_TaskExplode(void)
{
    ApeShot *proj = TASK_PAYLOAD(gRunningTask);

    AnimStepResult acmdRes = ApeProjectile_UpdateSprite(proj);

    ApeProjectile_CheckPlayerCollision(proj);

    if (acmdRes == ANIM_STEP_FINISHED) {
        Tasks_Kill(gRunningTask);
        return;
    }
}

void ApeProjectile_UpdatePosition(ApeShot *proj)
{
    s16 qVelY = proj->launchDirY;
    s32 qVelX = proj->direction;
    s32 dirX;

    proj->qFallSpeed += 0x20;
    qVelY = (Q(qVelY) * 2);
    qVelY += (s16)proj->qFallSpeed;

    proj->reserved0A++;
    dirX = qVelX;
    qVelX = FIXED_SHL_SHORT(qVelX);
    qVelX += dirX;

    proj->qPos.y += qVelY;
    proj->qPos.x += (s16)qVelX >> 1;
}

AnimStepResult ApeProjectile_UpdateSprite(ApeShot *proj)
{
    AnimStepResult acmdRes;

    SpriteInstance *s = &proj->s;
    s->x = WORLD_FROM_REGION_PX(I(proj->qPos.x), proj->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(proj->qPos.y), proj->region[1]) - gCameraState.y;

    acmdRes = SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    return acmdRes;
}

void ApeProjectile_OnDestroy(struct TaskNode *t)
{
    ApeShot *proj = TASK_PAYLOAD(t);
    VramHeap_Release(proj->s.tiles);
}
