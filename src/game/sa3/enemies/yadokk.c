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
    /* 0x06 */ u8 hasFired;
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
} YadokkBadnik; /* size: 0x58 */

typedef struct {
    /* 0x00 */ u16 qRiseIndex;
    /* 0x02 */ u16 region[2];
    /* 0x06 */ u16 reserved06;
    /* 0x08 */ u16 reserved08;
    /* 0x04 */ PointS32 qPos;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ HitboxSlot reserved;
} YadokkShot; /* size: 0x44 */

extern const TileLoadEntryAnimFirst kJousunSprites[4]; // Jousun

void Yadokk_TaskPatrol(void);
void Yadokk_TaskTurnAround(void);
void Yadokk_StepPatrol(YadokkBadnik *enemy);
AnimStepResult Yadokk_UpdateSprite(YadokkBadnik *enemy);
bool32 Yadokk_CheckDefeatOrOffscreen(YadokkBadnik *enemy);
void Yadokk_InitSprite(YadokkBadnik *enemy);
void YadokkProjectile_InitSprite(YadokkShot *proj);
static bool32 Yadokk_IsPlayerInFront(YadokkBadnik *enemy);
static bool32 YadokkProjectile_UpdatePosition(YadokkShot *proj);
static AnimStepResult YadokkProjectile_Display(YadokkShot *proj);
bool32 YadokkProjectile_CheckOffscreen(YadokkShot *proj);
void Yadokk_OnDestroy(struct TaskNode *t);
void YadokkProjectile_Create(s32 qPosX, s32 qPosY, u16 regionX, u16 regionY);
void YadokkProjectile_TaskRise(void);
void YadokkProjectile_OnDestroy(struct TaskNode *t);

extern const TileLoadEntryAnimFirst kYadokkSprites[4]; // YadokkBadnik
extern const TileLoadEntryAnimFirst kYadokkProjectileSprites[1]; // proj
extern const u8 kYadokkProjectileRiseSpeeds[12];

#define IN_HALF_OPEN_RANGE(v, min, onePastMax) (((v) >= (min)) && ((v) < onePastMax))

void Yadokk_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(Yadokk_TaskPatrol, sizeof(YadokkBadnik), 0x2100, 0, Yadokk_OnDestroy);

    YadokkBadnik *enemy = TASK_PAYLOAD(t);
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

    if (me->params.rawParams[4] & 0x8) {
        enemy->direction = -1;
    } else {
        enemy->direction = +1;
    }

    enemy->hasFired = 0;
    enemy->lastFloorDist = 0;

    CpuFill16(0, &enemy->reserved.bounds, sizeof(enemy->reserved.bounds));

    Yadokk_InitSprite(enemy);

    MARK_PLACEMENT_SPAWNED(me);
}

void Yadokk_InitSprite(YadokkBadnik *enemy)
{
    void *tiles = ANIM_VRAM_RESERVE(ANIMATION_YADOKK);
    SpriteInstance *s = &enemy->s;
    s->tiles = tiles;

    s->animId = kYadokkSprites[0].animId;
    s->variant = kYadokkSprites[0].variant;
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

void Yadokk_TaskPatrol(void)
{
    YadokkBadnik *enemy = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &enemy->s;
    s->frameFlags |= FRAME_BIT_FIELD(SKIP_PALETTE_LOAD, 1);

    Badnik_SnapToFloor(&enemy->qPos, 0, enemy->region, &enemy->lastFloorDist);

    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        Yadokk_StepPatrol(enemy);
    }

    if (Yadokk_CheckDefeatOrOffscreen(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }

    Yadokk_UpdateSprite(enemy);

    if ((enemy->qPos.x <= enemy->qLeft) || (enemy->qPos.x >= enemy->qRight)) {
        s32 spriteIndex;

        if (enemy->hasFired == 0) {
            spriteIndex = 1;
        } else {
            spriteIndex = 3;
        }

        s->animId = kYadokkSprites[spriteIndex].animId;
        s->variant = kYadokkSprites[spriteIndex].variant;

        gRunningTask->entryFn = Yadokk_TaskTurnAround;
    } else if ((Yadokk_IsPlayerInFront(enemy) == TRUE) && (enemy->hasFired == 0)) {
        SpriteInstance *s = &enemy->s;

        YadokkProjectile_Create(enemy->qPos.x, enemy->qPos.y, enemy->region[0], enemy->region[1]);

        enemy->hasFired = 1;

        CpuFill16(0, &enemy->reserved.bounds, sizeof(enemy->reserved.bounds));
        s->animId = kYadokkSprites[2].animId;
        s->variant = kYadokkSprites[2].variant;
    }
}

void Yadokk_TaskTurnAround(void)
{
    YadokkBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    AnimStepResult acmdRes = Yadokk_UpdateSprite(enemy);

    if (Yadokk_CheckDefeatOrOffscreen(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }

    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN) && (acmdRes == ANIM_STEP_FINISHED)) {
        SpriteInstance *s = &enemy->s;
        s32 spriteIndex;
        if (enemy->hasFired == 0) {
            spriteIndex = 0;
        } else {
            spriteIndex = 2;
        }

        if (s->frameFlags & FRAME_BIT_FIELD(X_FLIP, 1)) {
            FRAME_BIT_LOWER(s, X_FLIP);
        } else {
            FRAME_BIT_RAISE(s, X_FLIP);
        }

        s->animId = kYadokkSprites[spriteIndex].animId;
        s->variant = kYadokkSprites[spriteIndex].variant;

        gRunningTask->entryFn = Yadokk_TaskPatrol;
    }
}

void YadokkProjectile_InitSprite(YadokkShot *proj)
{
    void *tiles = ANIM_VRAM_RESERVE_VARIANT(ANIMATION_YADOKK, 2);
    SpriteInstance *s = &proj->s;
    s->tiles = tiles;

    s->animId = kYadokkProjectileSprites[0].animId;
    s->variant = kYadokkProjectileSprites[0].variant;
    s->lastVariantId = -1;
    s->x = I(proj->qPos.x) - gCameraState.x;
    s->y = I(proj->qPos.y) - gCameraState.y;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(19);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = SPRITE_PLAYBACK_RATE(2.0);
    s->paletteSlot = 0;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;

    SpriteAnim_Step(s);
}

static bool32 YadokkProjectile_CheckPlayerCollision(YadokkShot *proj)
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

void Yadokk_StepPatrol(YadokkBadnik *enemy)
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

static bool32 Yadokk_IsPlayerInFront(YadokkBadnik *enemy)
{
    SpriteInstance *s = &enemy->s;
    PlayerActor *p;
    s32 worldX;
    u8 i;

    worldX = I(enemy->qPos.x);

    worldX = WORLD_FROM_REGION_PX(worldX, enemy->region[0]);

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = Badnik_GetPlayer(i);
        if (p == 0) {
            break;
        }

        if (s->frameFlags & FRAME_BIT_FIELD(X_FLIP, 1)) {
            if (((I(p->qWorldX) - worldX) > 0) && ((I(p->qWorldX) - worldX) < 40)) {
                return TRUE;
            }
        } else {
            if (((worldX - I(p->qWorldX)) > 0) && ((worldX - I(p->qWorldX)) < 40)) {
                return TRUE;
            }
        }
    }

    return FALSE;
}

AnimStepResult Yadokk_UpdateSprite(YadokkBadnik *enemy)
{
    AnimStepResult acmdRes;

    SpriteInstance *s = &enemy->s;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;

    acmdRes = SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    return acmdRes;
}

bool32 Yadokk_CheckPlayerHit(YadokkBadnik *enemy, BadnikHitContext *ctx)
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

bool32 Yadokk_CheckDefeatOrOffscreen(YadokkBadnik *enemy)
{
    BadnikHitContext ctx;

    ctx.defeated = Yadokk_CheckPlayerHit(enemy, &ctx);
    ctx.spr = &enemy->s;
    ctx.posX = enemy->qSpawnPos.x;
    ctx.posY = enemy->qSpawnPos.y;
    ctx.regionX = enemy->region[0];
    ctx.regionY = enemy->region[1];
    ctx.mapEntity = enemy->mapEntry;
    ctx.mapEntityX = enemy->savedEntryX;

    return Badnik_CheckDefeatOrDespawn(&ctx);
}

void Yadokk_OnDestroy(struct TaskNode *t)
{
    YadokkBadnik *enemy = TASK_PAYLOAD(t);
    VramHeap_Release(enemy->s.tiles);
}

void YadokkProjectile_Create(s32 qPosX, s32 qPosY, u16 regionX, u16 regionY)
{
    struct TaskNode *t = Tasks_Spawn(YadokkProjectile_TaskRise, sizeof(YadokkShot), 0x4040, 0, YadokkProjectile_OnDestroy);
    YadokkShot *proj = TASK_PAYLOAD(t);

    proj->qPos.x = qPosX;
    proj->qPos.y = qPosY;
    proj->region[0] = regionX;
    proj->region[1] = regionY;
    proj->qRiseIndex = 0;
    proj->reserved06 = 0;
    proj->reserved08 = 0;

    CpuFill16(0, &proj->reserved.bounds, sizeof(proj->reserved.bounds));

    YadokkProjectile_InitSprite(proj);
}

void YadokkProjectile_TaskRise(void)
{
    YadokkShot *proj = TASK_PAYLOAD(gRunningTask);

    YadokkProjectile_UpdatePosition(proj);
    YadokkProjectile_Display(proj);
    YadokkProjectile_CheckPlayerCollision(proj);

    if (YadokkProjectile_CheckOffscreen(proj) == 1) {
        Tasks_Kill(gRunningTask);
    }
}

static bool32 YadokkProjectile_UpdatePosition(YadokkShot *proj)
{
    if (proj->qRiseIndex < Q(10)) {
        proj->qRiseIndex += Q(0.25);
    }

    proj->qPos.y -= Q(kYadokkProjectileRiseSpeeds[I(proj->qRiseIndex)]) / 2;

    return FALSE;
}

static AnimStepResult YadokkProjectile_Display(YadokkShot *proj)
{
    AnimStepResult acmdRes;

    SpriteInstance *s = &proj->s;
    s->x = WORLD_FROM_REGION_PX(I(proj->qPos.x), proj->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(proj->qPos.y), proj->region[1]) - gCameraState.y;

    acmdRes = SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    return acmdRes;
}

bool32 YadokkProjectile_CheckOffscreen(YadokkShot *proj)
{
    BadnikHitContext ctx;

    ctx.defeated = 0;
    ctx.spr = &proj->s;
    ctx.posX = proj->qPos.x;
    ctx.posY = proj->qPos.y;
    ctx.regionX = proj->region[0];
    ctx.regionY = proj->region[1];
    ctx.mapEntity = 0;
    ctx.mapEntityX = 0;

    return Badnik_CheckDefeatOrDespawn(&ctx);
}

void YadokkProjectile_OnDestroy(struct TaskNode *t)
{
    YadokkShot *proj = TASK_PAYLOAD(t);
    VramHeap_Release(proj->s.tiles);
}
