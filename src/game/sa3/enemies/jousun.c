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
    /* 0x06 */ u16 bobPhase;
    /* 0x08 */ u16 reserved08;
    /* 0x0A */ u16 region[2];
    /* 0x0E */ s8 direction;
    /* 0x0F */ u8 pad0F;
    /* 0x10 */ s32 reserved10;
    /* 0x14 */ s32 qTargetY;
    /* 0x18 */ s32 qHomeX;
    /* 0x1C */ s32 qHomeY;
    /* 0x20 */ PointS32 qPos;
    /* 0x28 */ PointS32 qLungeOrigin;
    /* 0x30 */ SpriteInstance s;
    /* 0x58 */ HitboxSlot reserved;
} JousunBadnik; /* size: 0x60 */

extern const TileLoadEntryAnimFirst kJousunSprites[4]; // JousunBadnik

void Jousun_TaskReturn(void);
bool32 Jousun_UpdateLunge(JousunBadnik *);
bool32 Jousun_UpdateReturn(JousunBadnik *);
bool32 Jousun_DetectPlayerAhead(JousunBadnik *);
void Jousun_TaskPrepareLunge(void);
void Jousun_UpdateHover(JousunBadnik *);
void Jousun_Init(JousunBadnik *enemy, EntityPlacement *me, u16 regionX, u16 regionY, u8 id);
AnimStepResult Jousun_UpdateSprite(JousunBadnik *);
bool32 Jousun_CheckDefeatOrOffscreen(JousunBadnik *);
void Jousun_OnDestroy(struct TaskNode *);

#define IN_HALF_OPEN_RANGE(v, min, onePastMax) (((v) >= (min)) && ((v) < onePastMax))

void Jousun_InitSprite(JousunBadnik *enemy)
{
    void *tiles = ANIM_VRAM_RESERVE(ANIMATION_JOUSUN);
    SpriteInstance *s = &enemy->s;
    s->tiles = tiles;

    s->animId = kJousunSprites[0].animId;
    s->variant = kJousunSprites[0].variant;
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
}

void Jousun_TaskHover(void)
{
    JousunBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        Jousun_UpdateHover(enemy);
    }

    if (Jousun_CheckDefeatOrOffscreen(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }

    Jousun_UpdateSprite(enemy);

    if (Jousun_DetectPlayerAhead(enemy) == TRUE) {
        SpriteInstance *s = &enemy->s;

        s->animId = kJousunSprites[1].animId;
        s->variant = kJousunSprites[1].variant;
        enemy->qLungeOrigin.x = enemy->qPos.x;
        enemy->qLungeOrigin.y = enemy->qPos.y;
        gRunningTask->entryFn = Jousun_TaskPrepareLunge;
    }
}

void Jousun_TaskLunge()
{
    JousunBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    Jousun_UpdateSprite(enemy);

    if (Jousun_CheckDefeatOrOffscreen(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }

    if (((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) && (Jousun_UpdateLunge(enemy) == TRUE)) {
        SpriteInstance *s = &enemy->s;

        s->animId = kJousunSprites[3].animId;
        s->variant = kJousunSprites[3].variant;

        CpuFill16(0, &enemy->reserved.bounds, sizeof(enemy->reserved.bounds));

        gRunningTask->entryFn = Jousun_TaskReturn;
    }
}

void Jousun_TaskReturn()
{
    JousunBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    if (Jousun_CheckDefeatOrOffscreen(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }

    if (((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) && (Jousun_UpdateReturn(enemy) == TRUE)) {
        SpriteInstance *s = &enemy->s;

        s->animId = kJousunSprites[0].animId;
        s->variant = kJousunSprites[0].variant;

        Jousun_UpdateSprite(enemy);

        gRunningTask->entryFn = Jousun_TaskHover;
    } else {
        Jousun_UpdateSprite(enemy);
    }
}

bool32 Jousun_UpdateLunge(JousunBadnik *enemy)
{
    s32 speedShift = 2;
    u8 axesDone = 0;
    SpriteInstance *s;

    if (enemy->qHomeY < enemy->qTargetY - (enemy->region[1] << 16)) {
        enemy->qPos.y += Q(4);

        if (enemy->qPos.y > enemy->qTargetY - (enemy->region[1] << 16)) {
            enemy->qPos.y = enemy->qTargetY - (enemy->region[1] << 16);
            axesDone = 1;
        }
    } else {
        enemy->qPos.y -= Q(4);

        if (enemy->qPos.y < enemy->qTargetY - (enemy->region[1] << 16)) {
            enemy->qPos.y = enemy->qTargetY - (enemy->region[1] << 16);
            axesDone = 1;
        }
    }

    s = &enemy->s;

    if (s->frameFlags & FRAME_BIT_FIELD(X_FLIP, 1)) {
        enemy->qPos.x -= (1 << (speedShift + 8));

        if (enemy->qPos.x <= enemy->qLungeOrigin.x - Q(60)) {
            enemy->qPos.x = enemy->qLungeOrigin.x - Q(60);
            axesDone++;
        }
    } else {
        enemy->qPos.x += (1 << (speedShift + 8));

        if (enemy->qPos.x >= enemy->qLungeOrigin.x + Q(60)) {
            enemy->qPos.x = enemy->qLungeOrigin.x + Q(60);
            axesDone++;
        }
    }

    if (axesDone == 2) {
        return TRUE;
    } else {
        return FALSE;
    }
}

bool32 Jousun_UpdateReturn(JousunBadnik *enemy)
{
    u8 axesDone = 0;

    if (enemy->qLungeOrigin.x <= enemy->qPos.x) {
        enemy->qPos.x -= Q(1);

        if (enemy->qLungeOrigin.x >= enemy->qPos.x) {
            enemy->qPos.x = enemy->qLungeOrigin.x;
            axesDone = 1;
        }
    } else {
        enemy->qPos.x += Q(1);

        if (enemy->qLungeOrigin.x <= enemy->qPos.x) {
            enemy->qPos.x = enemy->qLungeOrigin.x;
            axesDone = 1;
        }
    }

    if (enemy->qPos.y > enemy->qLungeOrigin.y) {
        enemy->qPos.y -= Q(1);
    } else {
        enemy->qPos.y = enemy->qLungeOrigin.y;
        axesDone++;
    }

    if (axesDone == 2) {
        return TRUE;
    } else {
        return FALSE;
    }
}

void Jousun_FacePlayer(JousunBadnik *enemy)
{
    SpriteInstance *s = &enemy->s;
    PlayerActor *p = NULL;
    u8 i;

    s32 enemyWorldX = I(enemy->qPos.x);
    enemyWorldX = WORLD_FROM_REGION_PX(enemyWorldX, enemy->region[0]);

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = PLAYER_FROM_SLOT_A(i);

        if (s->frameFlags & FRAME_BIT_FIELD(X_FLIP, 1)) {
            if (I(p->qWorldX) >= enemyWorldX) {
                FRAME_BIT_LOWER(s, X_FLIP);
            }
        }

        if (!(s->frameFlags & FRAME_BIT_FIELD(X_FLIP, 1))) {
            if (I(p->qWorldX) < enemyWorldX) {
                FRAME_BIT_RAISE(s, X_FLIP);
            }
        }
    }
}

bool32 Jousun_DetectPlayerAhead(JousunBadnik *enemy)
{
    PlayerActor *p;
    s32 worldX;
    s32 worldY;
    s32 qDeltaY;
    u8 i;

    worldX = I(enemy->qPos.x);
    worldY = I(enemy->qPos.y);
    worldX = (WORLD_FROM_REGION_PX(worldX, enemy->region[0]));
    worldY = (WORLD_FROM_REGION_PX(worldY, enemy->region[1]));

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        SpriteInstance *s;

        PlayerActor *p = Badnik_GetPlayer(i);
        if (p == NULL)
            break;

        // NOTE/BUG?: Result ignored!
        Sprite_CalcVectorAngle(I(p->qWorldY) - worldY, I(p->qWorldX) - worldX);

        qDeltaY = (p->qWorldY - (enemy->region[1] << 16)) - enemy->qPos.y;

        if (qDeltaY >= 0) {
#ifndef NON_MATCHING
            if (qDeltaY > Q(2))
#endif
                if (qDeltaY > Q(2)) {
                    continue;
                }
        } else {
            if (enemy->qPos.y - (p->qWorldY - (enemy->region[1] << 16)) > Q(2)) {
                continue;
            }
        }

        s = &enemy->s;
        if (s->frameFlags & FRAME_BIT_FIELD(X_FLIP, 1)) {
#ifndef NON_MATCHING
            if ((p->qWorldX - (enemy->region[0] << 16)) > enemy->qPos.x)
#endif
                if ((p->qWorldX - (enemy->region[0] << 16)) > enemy->qPos.x) {
                    continue;
                }
        } else {
            if ((p->qWorldX - (enemy->region[0] << 16)) < enemy->qPos.x) {
                continue;
            }
        }

        enemy->reserved10 = p->qWorldX;
        enemy->qTargetY = p->qWorldY;
        return TRUE;
    }

    return FALSE;
}

void Jousun_CreateFacingRight(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(Jousun_TaskHover, sizeof(JousunBadnik), 0x2100, 0, Jousun_OnDestroy);
    JousunBadnik *enemy = TASK_PAYLOAD(t);

    Jousun_Init(enemy, me, regionX, regionY, id);
    Jousun_InitSprite(enemy);

    MARK_PLACEMENT_SPAWNED(me);
}

void Jousun_CreateFacingLeft(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(Jousun_TaskHover, sizeof(JousunBadnik), 0x2100, 0, Jousun_OnDestroy);
    JousunBadnik *enemy = TASK_PAYLOAD(t);

    Jousun_Init(enemy, me, regionX, regionY, id);
    Jousun_InitSprite(enemy);

    enemy->s.frameFlags |= FRAME_BIT_FIELD(X_FLIP, 1);

    MARK_PLACEMENT_SPAWNED(me);
}

void Jousun_TaskPrepareLunge(void)
{
    JousunBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    AnimStepResult acmdRes = Jousun_UpdateSprite(enemy);

    if (Jousun_CheckDefeatOrOffscreen(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }

    if (acmdRes == ANIM_STEP_FINISHED) {
        SpriteInstance *s = &enemy->s;
        s->animId = kJousunSprites[2].animId;
        s->variant = kJousunSprites[2].variant;
        gRunningTask->entryFn = Jousun_TaskLunge;
    }
}

void Jousun_UpdateHover(JousunBadnik *enemy)
{
    if (enemy->bobPhase < 0x100) {
        enemy->bobPhase++;
    } else {
        enemy->bobPhase = 0;
    }

    enemy->qPos.x = enemy->qHomeX;
    enemy->qPos.y = enemy->qHomeY + SIN_AS_Q8((u8)enemy->bobPhase * 4) * 32;
}

void Jousun_Init(JousunBadnik *enemy, EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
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

    enemy->qHomeX = enemy->qPos.x;
    enemy->qHomeY = enemy->qPos.y;
    enemy->bobPhase = 0;
    enemy->reserved08 = 0;

    CpuFill16(0, &enemy->reserved.bounds, sizeof(enemy->reserved.bounds));
}

AnimStepResult Jousun_UpdateSprite(JousunBadnik *enemy)
{
    AnimStepResult acmdRes;

    SpriteInstance *s = &enemy->s;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;

    acmdRes = SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    return acmdRes;
}

bool32 Jousun_CheckPlayerHit(JousunBadnik *enemy, BadnikHitContext *ctx)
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

bool32 Jousun_CheckDefeatOrOffscreen(JousunBadnik *enemy)
{
    BadnikHitContext ctx;

    ctx.defeated = Jousun_CheckPlayerHit(enemy, &ctx);
    ctx.spr = &enemy->s;
    ctx.posX = enemy->qHomeX;
    ctx.posY = enemy->qHomeY;
    ctx.regionX = enemy->region[0];
    ctx.regionY = enemy->region[1];
    ctx.mapEntity = enemy->mapEntry;
    ctx.mapEntityX = enemy->savedEntryX;

    return Badnik_CheckDefeatOrDespawn(&ctx);
}

void Jousun_OnDestroy(struct TaskNode *t)
{
    JousunBadnik *enemy = TASK_PAYLOAD(t);
    VramHeap_Release(enemy->s.tiles);
}
