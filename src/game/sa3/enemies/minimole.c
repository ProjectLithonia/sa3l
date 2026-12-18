#include "global.h"
#include "malloc_vram.h"
#include "task.h"
#include "trig.h"
#include "game/shared/stage/camera.h"
#include "game/badnik_common.h"
#include "game/shared/stage/entity.h"
#include "game/sa3/stage/stage.h"

typedef struct {
    /* 0x00 */ EntityPlacement *mapEntry;
    /* 0x04 */ u8 id;
    /* 0x05 */ u8 savedEntryX;
    /* 0x06 */ s8 floorDist;
    /* 0x07 */ s8 pad07;
    /* 0x08 */ u16 region[2];
    /* 0x0C */ u16 hopPhase;
    /* 0x0E */ u16 hopCooldown;
    /* 0x10 */ PointS32 qHomePos;
    /* 0x18 */ PointS32 qPos;
    /* 0x20 */ PointS32 qGroundSpritePos;
    /* 0x28 */ SpriteInstance sprMound;
    /* 0x50 */ SpriteInstance sprBody;
    /* 0x78 */ u8 pad78[0x4];
    /* 0x7C */ u8 reserved7C[0x4];
} MinimoleBadnik; /* size: 0x80 */

void Minimole_TaskWait(void);
void Minimole_TaskHop(void);
void Minimole_OnDestroy(struct TaskNode *);

void Minimole_InitSprites(MinimoleBadnik *);
AnimStepResult Minimole_UpdateSprites(MinimoleBadnik *);
bool32 Minimole_StepHop(MinimoleBadnik *);
bool32 Minimole_CheckPlayerNear(MinimoleBadnik *);
bool32 Minimole_HandleDefeatOrDespawn(MinimoleBadnik *);

extern TileLoadEntryAnimFirst kMinimoleSprites[4];

void Minimole_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(Minimole_TaskWait, sizeof(MinimoleBadnik), 0x2100, 0, Minimole_OnDestroy);
    MinimoleBadnik *enemy = TASK_PAYLOAD(t);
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
    enemy->qGroundSpritePos.x = qX;
    enemy->qGroundSpritePos.y = qY;
    enemy->qPos.x = qX;
    enemy->qPos.y = Q(me->y * TILE_WIDTH);
    enemy->hopCooldown = 0;
    enemy->hopPhase = 0;

    enemy->floorDist = 0;

    CpuFill16(0, &enemy->reserved7C, sizeof(enemy->reserved7C));

    Minimole_InitSprites(enemy);

    MARK_PLACEMENT_SPAWNED(me);
}

void Minimole_InitSprites(MinimoleBadnik *enemy)
{
    // TODO/NOTE:
    // Usually we want to use ANIM_VRAM_RESERVE() instead,
    // but for this enemy, tiles are stored in a "pseudo-compressed" way,
    // so we have to come up with a different macro.
    void *tiles = VramHeap_Acquire(22);
    SpriteInstance *s = &enemy->sprMound;
    u32 tileSize;
    s->tiles = tiles;

    tiles += kMinimoleSprites[2].tileCount * TILE_SIZE_4BPP;
    s->animId = kMinimoleSprites[2].animId;
    s->variant = kMinimoleSprites[2].variant;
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
    s->animId = kMinimoleSprites[0].animId;
    s->variant = kMinimoleSprites[0].variant;
    s->lastVariantId = -1;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(19);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 2);

    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;

    SpriteAnim_Step(s);
}

void Minimole_TaskWait(void)
{
    MinimoleBadnik *enemy = TASK_PAYLOAD(gRunningTask);
    Badnik_SnapToFloor(&enemy->qGroundSpritePos, NULL, enemy->region, &enemy->floorDist);
    Badnik_SnapToFloor(&enemy->qPos, &enemy->qHomePos, enemy->region, &enemy->floorDist);

    if (Minimole_HandleDefeatOrDespawn(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }

    Minimole_UpdateSprites(enemy);

    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        if (Minimole_CheckPlayerNear(enemy) == TRUE) {
            if (enemy->hopCooldown == 0) {
                SpriteInstance *s = &enemy->sprBody;

                s->animId = kMinimoleSprites[0].animId;
                s->variant = kMinimoleSprites[0].variant;

                gRunningTask->entryFn = Minimole_TaskHop;
            } else {
                enemy->hopCooldown--;
            }
        }
    }
}

bool32 Minimole_StepHop(MinimoleBadnik *enemy)
{
    if (enemy->hopPhase < Q(0.5)) {
        if (!((enemy->hopPhase >= Q(0.1875)) && (enemy->hopPhase <= Q(0.3125)))) {
            enemy->hopPhase = enemy->hopPhase + 2;
        } else {
            enemy->hopPhase = enemy->hopPhase + 1;
        }

        if (enemy->hopPhase > Q(0.25)) {
            SpriteInstance *s = &enemy->sprBody;
            s->animId = kMinimoleSprites[1].animId;
            s->variant = kMinimoleSprites[1].variant;
        }

        enemy->qPos.y = enemy->qHomePos.y - SIN_AS_Q8((enemy->hopPhase & 0xFF) * 4) * 64;
        enemy->qPos.x = enemy->qHomePos.x;

        return FALSE;
    } else {
        enemy->hopPhase = 0;
        enemy->qPos.y = enemy->qHomePos.y + Q(20);
        return TRUE;
    }
}

AnimStepResult Minimole_UpdateSprites(MinimoleBadnik *enemy)
{
    AnimStepResult acmdRes;

    SpriteInstance *s = &enemy->sprBody;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y + 20;

    acmdRes = SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    s = &enemy->sprMound;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qGroundSpritePos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qGroundSpritePos.y), enemy->region[1]) - gCameraState.y;

    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    return acmdRes;
}

void Minimole_TaskHop(void)
{
    MinimoleBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    Minimole_UpdateSprites(enemy);

    if (Minimole_HandleDefeatOrDespawn(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }

    if (gStageData.stageState != STAGE_STATE_INTRO && gStageData.stageState != STAGE_STATE_WAIT_START && gStageData.stageState != STAGE_STATE_FROZEN) {
        if (Minimole_StepHop(enemy) == TRUE) {
            enemy->hopCooldown = 60;
            gRunningTask->entryFn = Minimole_TaskWait;
        }
    }
}

// TODO: Match without goto
bool32 Minimole_CheckPlayerNear(MinimoleBadnik *enemy)
{
    u8 i;
    s32 worldX = I(enemy->qPos.x);
    worldX = WORLD_FROM_REGION_PX(worldX, enemy->region[0]);

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        s32 playerToMoleX;
        PlayerActor *p;

        p = Badnik_GetPlayer(i);
        if (!p) {
            break;
        }

        if ((I(p->qWorldX) - worldX) >= 0) {
            if ((I(p->qWorldX) - worldX) < 100) {
                goto label;
            } else {
                continue;
            }
        } else if ((worldX - I(p->qWorldX)) >= 100) {
            continue;
        }
    label:
        return TRUE;
    }

    return FALSE;
}

bool32 Minimole_CheckPlayerHit(MinimoleBadnik *enemy, BadnikHitContext *ctx)
{
    SpriteInstance *s;

    ctx->mapEntity = NULL;
    ctx->mapEntityX = 0;
    ctx->defeated = 0;

    s = &enemy->sprBody;
    ctx->spr = s;
    ctx->posX = enemy->qPos.x;
    ctx->posY = enemy->qPos.y + Q(20);
    ctx->regionX = enemy->region[0];
    ctx->regionY = enemy->region[1];

    return Badnik_HandlePlayerContact(ctx);
}

bool32 Minimole_HandleDefeatOrDespawn(MinimoleBadnik *enemy)
{
    BadnikHitContext ctx;

    ctx.defeated = Minimole_CheckPlayerHit(enemy, &ctx);
    ctx.spr = &enemy->sprBody;
    ctx.posX = enemy->qHomePos.x;
    ctx.posY = enemy->qHomePos.y;
    ctx.regionX = enemy->region[0];
    ctx.regionY = enemy->region[1];
    ctx.mapEntity = enemy->mapEntry;
    ctx.mapEntityX = enemy->savedEntryX;

    return Badnik_CheckDefeatOrDespawn(&ctx);
}

void Minimole_OnDestroy(struct TaskNode *t)
{
    MinimoleBadnik *enemy = TASK_PAYLOAD(t);
    VramHeap_Release(enemy->sprMound.tiles);
}