#include "global.h"
#include "trig.h"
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
    /* 0x06 */ u8 shotTimer;
    /* 0x07 */ s8 lastFloorDist;
    /* 0x08 */ s8 direction;
    /* 0x0A */ u16 region[2];
    /* 0x0E */ s16 pad0E;
    /* 0x10 */ PointS32 qSpawnPos;
    /* 0x18 */ PointS32 qPos;
    /* 0x20 */ s32 qLeft;
    /* 0x24 */ s32 qRight;
    /* 0x28 */ SpriteInstance s;
    /* 0x50 */ HitboxSlot reserved; // TODO: Check type!
} GinpeBadnik; /* size: 0x58 */

typedef struct {
    /* 0x00 */ u8 reserved00;
    /* 0x01 */ s8 movingRight;
    /* 0x02 */ s8 launchDirY;
    /* 0x04 */ u16 region[2];
    /* 0x08 */ u16 reserved08;
    /* 0x0A */ u16 reserved0A;
    /* 0x0C */ s16 qFallSpeed;
    /* 0x10 */ PointS32 qPos;
    /* 0x18 */ SpriteInstance s;
    /* 0x40 */ HitboxSlot reserved;
} GinpeShot; /* size: 0x48 */

extern const TileLoadEntryAnimFirst kJousunSprites[4]; // Jousun

void Ginpe_TaskPatrol(void);
void Ginpe_TaskTurnAround(void);
void Ginpe_StepPatrol(GinpeBadnik *enemy);
AnimStepResult Ginpe_UpdateSprite(GinpeBadnik *enemy);
bool32 Ginpe_CheckDefeatOrOffscreen(GinpeBadnik *enemy);
void Ginpe_InitSprite(GinpeBadnik *enemy);
void GinpeProjectile_InitSprite(GinpeShot *proj);
static bool32 CheckPlayerCollision(GinpeBadnik *enemy);
static void GinpeProjectile_UpdatePosition(GinpeShot *proj);
static AnimStepResult GinpeProjectile_Display(GinpeShot *proj);
void GinpeProjectile_TaskExplode(void);
bool32 GinpeProjectile_CheckOffscreen(GinpeShot *proj);
void Ginpe_OnDestroy(struct TaskNode *t);
void GinpeProjectile_Create(s32 qPosX, s32 qPosY, u16 regionX, u16 regionY, u8 movingRight);
void GinpeProjectile_TaskFly(void);
void GinpeProjectile_OnDestroy(struct TaskNode *t);

extern const TileLoadEntryAnimFirst kGinpeSprites[4]; // GinpeBadnik
extern const TileLoadEntryAnimFirst kGinpeProjectileSprites[4]; // proj
extern const u8 kYadokkProjectileRiseSpeeds[12];

#define IN_HALF_OPEN_RANGE(v, min, onePastMax) (((v) >= (min)) && ((v) < onePastMax))

void Ginpe_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(Ginpe_TaskPatrol, sizeof(GinpeBadnik), 0x2100, 0, Ginpe_OnDestroy);

    GinpeBadnik *enemy = TASK_PAYLOAD(t);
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

    enemy->qSpawnPos.x = qX;
    enemy->qSpawnPos.y = qY;

    enemy->qLeft = qX + Q(me->params.signedParams[0] * TILE_WIDTH);
    enemy->qRight = enemy->qLeft + Q(me->params.rawParams[2] * TILE_WIDTH);

    enemy->shotTimer = 0;

    if (me->params.rawParams[4] & 0x8) {
        enemy->direction = -1;
    } else {
        enemy->direction = +1;
    }

    enemy->lastFloorDist = 0;

    CpuFill16(0, &enemy->reserved.bounds, sizeof(enemy->reserved.bounds));

    Ginpe_InitSprite(enemy);

    MARK_PLACEMENT_SPAWNED(me);
}

void Ginpe_InitSprite(GinpeBadnik *enemy)
{
    void *tiles = ANIM_VRAM_RESERVE(ANIMATION_GINPE);
    SpriteInstance *s = &enemy->s;
    s->tiles = tiles;

    s->animId = kGinpeSprites[0].animId;
    s->variant = kGinpeSprites[0].variant;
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

void Ginpe_TaskPatrol(void)
{
    GinpeBadnik *enemy = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &enemy->s;
    s->frameFlags |= FRAME_BIT_FIELD(SKIP_PALETTE_LOAD, 1);

    Badnik_SnapToFloor(&enemy->qPos, &enemy->qSpawnPos, enemy->region, &enemy->lastFloorDist);

    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        Ginpe_StepPatrol(enemy);
    }

    if (Ginpe_CheckDefeatOrOffscreen(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }

    Ginpe_UpdateSprite(enemy);

    if ((enemy->qPos.x <= enemy->qLeft) || (enemy->qPos.x >= enemy->qRight)) {
        s32 spriteIndex;

        spriteIndex = 1;

        s->animId = kGinpeSprites[spriteIndex].animId;
        s->variant = kGinpeSprites[spriteIndex].variant;

        gRunningTask->entryFn = Ginpe_TaskTurnAround;
    } else if ((++enemy->shotTimer >= 90)) {
        u8 movingRight;

        if (enemy->s.frameFlags & FRAME_BIT_FIELD(X_FLIP, 1)) {
            movingRight = 0;
        } else {
            movingRight = 1;
        }

        GinpeProjectile_Create(enemy->qPos.x, enemy->qPos.y - Q(22), enemy->region[0], enemy->region[1], movingRight);

        enemy->shotTimer = 0;
    }
}

void GinpeProjectile_InitSprite(GinpeShot *proj)
{
    void *tiles = ANIM_VRAM_RESERVE(ANIMATION_CONDOR_PROJ_EXPLOSION);
    SpriteInstance *s = &proj->s;
    s->tiles = tiles;

    s->animId = kGinpeProjectileSprites[0].animId;
    s->variant = kGinpeProjectileSprites[0].variant;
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

bool32 GinpeProjectile_CheckPlayerCollision(GinpeShot *proj)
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

        if (!EntitiesManager_IsPlayerOutOfLocalPlay(p) && Player_HitboxOverlapsSprite(s, worldX, worldY, 1, p, 0)) {
            if (p->starPowerFrames == 0) {
                Player_HurtOnSpriteHitbox(s, worldX, worldY, 1, p);
            }

            return TRUE;
        }
    }

    return FALSE;
}

void GinpeProjectile_UpdatePosition(GinpeShot *proj)
{
    s16 qDeltaY, qDeltaX;

    qDeltaY = Q(proj->launchDirY) * 2;

    if (proj->movingRight > 0) {
        qDeltaX = FIXED_SHL_SHORT(proj->movingRight + 4) >> 1;
    } else {
        qDeltaX = FIXED_SHL_SHORT(proj->movingRight - 4) >> 1;
    }

    proj->qFallSpeed += 0x10;
    qDeltaY += proj->qFallSpeed;
    proj->reserved0A += 1;
    qDeltaX += proj->movingRight;

    proj->qPos.y += qDeltaY;
    proj->qPos.x += qDeltaX >> 1;
}

void Ginpe_TaskTurnAround(void)
{
    GinpeBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    AnimStepResult acmdRes = Ginpe_UpdateSprite(enemy);

    if (Ginpe_CheckDefeatOrOffscreen(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }

    if (acmdRes == ANIM_STEP_FINISHED) {
        SpriteInstance *s = &enemy->s;

        if (s->frameFlags & FRAME_BIT_FIELD(X_FLIP, 1)) {
            FRAME_BIT_LOWER(s, X_FLIP);
        } else {
            FRAME_BIT_RAISE(s, X_FLIP);
        }

        s->animId = kGinpeSprites[0].animId;
        s->variant = kGinpeSprites[0].variant;

        gRunningTask->entryFn = Ginpe_TaskPatrol;
    }
}

void Ginpe_StepPatrol(GinpeBadnik *enemy)
{
    SpriteInstance *s = &enemy->s;

    if (s->frameFlags & FRAME_BIT_FIELD(X_FLIP, 1)) {
        if (enemy->qPos.x <= enemy->qRight) {
            enemy->qPos.x += Q(0.5);

            if (enemy->qPos.x > enemy->qRight) {
                enemy->qPos.x = enemy->qRight;
            }
        }
    } else {
        if (enemy->qPos.x >= enemy->qLeft) {
            enemy->qPos.x -= Q(0.5);

            if (enemy->qPos.x < enemy->qLeft) {
                enemy->qPos.x = enemy->qLeft;
            }
        }
    }
}

AnimStepResult Ginpe_UpdateSprite(GinpeBadnik *enemy)
{
    AnimStepResult acmdRes;

    SpriteInstance *s = &enemy->s;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;

    acmdRes = SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    return acmdRes;
}

bool32 Ginpe_CheckPlayerHit(GinpeBadnik *enemy, BadnikHitContext *ctx)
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

bool32 Ginpe_CheckDefeatOrOffscreen(GinpeBadnik *enemy)
{
    BadnikHitContext ctx;

    ctx.defeated = Ginpe_CheckPlayerHit(enemy, &ctx);
    ctx.spr = &enemy->s;
    ctx.posX = enemy->qSpawnPos.x;
    ctx.posY = enemy->qSpawnPos.y;
    ctx.regionX = enemy->region[0];
    ctx.regionY = enemy->region[1];
    ctx.mapEntity = enemy->mapEntry;
    ctx.mapEntityX = enemy->savedEntryX;

    return Badnik_CheckDefeatOrDespawn(&ctx);
}

void Ginpe_OnDestroy(struct TaskNode *t)
{
    GinpeBadnik *enemy = TASK_PAYLOAD(t);
    VramHeap_Release(enemy->s.tiles);
}

void GinpeProjectile_Create(s32 qPosX, s32 qPosY, u16 regionX, u16 regionY, u8 movingRight)
{
    struct TaskNode *t = Tasks_Spawn(GinpeProjectile_TaskFly, sizeof(GinpeShot), 0x4040, 0, GinpeProjectile_OnDestroy);
    GinpeShot *proj = TASK_PAYLOAD(t);

    proj->qPos.x = qPosX;
    proj->qPos.y = qPosY;
    proj->region[0] = regionX;
    proj->region[1] = regionY;
    proj->reserved00 = 0;
    proj->movingRight = movingRight;
    proj->launchDirY = -1;
    proj->reserved0A = 0;
    proj->qFallSpeed = 0;
    proj->reserved08 = 0;

    CpuFill16(0, &proj->reserved.bounds, sizeof(proj->reserved.bounds));

    GinpeProjectile_InitSprite(proj);
}

void GinpeProjectile_TaskFly(void)
{
    GinpeShot *proj = TASK_PAYLOAD(gRunningTask);

    bool32 hitPlayer = FALSE;

    GinpeProjectile_UpdatePosition(proj);
    GinpeProjectile_Display(proj);
    if (GinpeProjectile_CheckPlayerCollision(proj) == TRUE) {
        hitPlayer = TRUE;
    }

    if (hitPlayer == TRUE) {
        SpriteInstance *s = &proj->s;

        s->animId = kGinpeProjectileSprites[1].animId;
        s->variant = kGinpeProjectileSprites[1].variant;
        s->frameFlags = 0;

        gRunningTask->entryFn = GinpeProjectile_TaskExplode;
    } else {
        if (GinpeProjectile_CheckOffscreen(proj) == 1) {
            Tasks_Kill(gRunningTask);
        }
    }
}

void GinpeProjectile_TaskExplode(void)
{
    GinpeShot *proj = TASK_PAYLOAD(gRunningTask);

    AnimStepResult acmdRes = GinpeProjectile_Display(proj);
    GinpeProjectile_CheckPlayerCollision(proj);

    if (acmdRes == ANIM_STEP_FINISHED) {
        Tasks_Kill(gRunningTask);
    }
}

static AnimStepResult GinpeProjectile_Display(GinpeShot *proj)
{
    AnimStepResult acmdRes;

    SpriteInstance *s = &proj->s;
    s->x = WORLD_FROM_REGION_PX(I(proj->qPos.x), proj->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(proj->qPos.y), proj->region[1]) - gCameraState.y;

    acmdRes = SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    return acmdRes;
}

bool32 GinpeProjectile_CheckOffscreen(GinpeShot *proj)
{
    BadnikHitContext ctx;

    ctx.defeated = FALSE;
    ctx.spr = &proj->s;
    ctx.posX = proj->qPos.x;
    ctx.posY = proj->qPos.y;
    ctx.regionX = proj->region[0];
    ctx.regionY = proj->region[1];
    ctx.mapEntity = NULL;
    ctx.mapEntityX = 0;

    return Badnik_CheckDefeatOrDespawn(&ctx);
}

void GinpeProjectile_OnDestroy(struct TaskNode *t)
{
    GinpeShot *proj = TASK_PAYLOAD(t);
    VramHeap_Release(proj->s.tiles);
}
