#include "global.h"
#include "core.h"
#include "trig.h"
#include "malloc_vram.h"
#include "game/shared/stage/camera.h"
#include "game/badnik_common.h"
#include "game/shared/stage/entity.h"
#include "game/sa3/stage/stage.h"

typedef struct JugglingBadnik {
    /* 0x00 */ EntityPlacement *mapEntry;
    /* 0x04 */ u8 id;
    /* 0x05 */ u8 savedEntryX;
    /* 0x06 */ u8 pinThrown[2];
    /* 0x08 */ s8 floorDist;
    /* 0x09 */ s8 direction;
    /* 0x0A */ u16 region[2];
    /* 0x0E */ u16 jugglePhase[2];
    /* 0x12 */ s16 pad12;
    /* 0x14 */ void *vram;
    /* 0x18 */ s32 qSpawnX;
    /* 0x1C */ s32 qSpawnY;
    /* 0x20 */ PointS32 qPos;
    /* 0x28 */ PointS32 qPinPositions[2];
    /* 0x38 */ u8 pad38[0x4];
    /* 0x3C */ s32 qPatrolLeftX;
    /* 0x40 */ s32 qPatrolRightX;
    /* 0x44 */ SpriteInstanceHb2 s;
    /* 0x74 */ SpriteInstanceHb2 sprLeftPin;
    /* 0xA4 */ SpriteInstanceHb2 sprRightPin;
    /* 0xD4 */ struct TaskNode *leftPinTask;
    /* 0xD8 */ struct TaskNode *rightPinTask;
} JugglingBadnik;

typedef struct JugglingPinState {
    /* 0x00 */ u8 reserved00;
    /* 0x00 */ u8 *ownerThrownFlag;
    /* 0x08 */ u8 flipX;
    /* 0x09 */ u8 pad09;
    /* 0x0A */ u16 region[2];
    /* 0x0E */ u16 flightPhase;
    /* 0x10 */ u16 reserved10;
    /* 0x12 */ u16 reserved12;
    /* 0x14 */ void *vram;
    /* 0x14 */ s32 *pAnchorX;
    /* 0x14 */ s32 *pAnchorY;
    /* 0x20 */ PointS32 qPos;
    /* 0x28 */ SpriteInstanceHb2 s;
} JugglingPinState;

void Juggling_TaskPatrol(void);
void Juggling_InitSprites(JugglingBadnik *enemy);
void Juggling_TossPin(JugglingBadnik *enemy);
void Juggling_UpdateHeldPins(JugglingBadnik *enemy);
AnimStepResult Juggling_UpdateSprites(JugglingBadnik *enemy);
void JugglingPin_InitSprite(JugglingPinState *proj);
bool32 JugglingPin_CheckPlayerContact(JugglingPinState *proj);
void Juggling_TaskDestroyPins(void);
void Juggling_WalkForward(JugglingBadnik *enemy);
bool32 Juggling_IsPlayerAhead(JugglingBadnik *enemy);
bool32 Juggling_CheckPlayerHit(JugglingBadnik *enemy, BadnikHitContext *hitInfo);
bool32 Juggling_CheckDefeatOrDespawn(JugglingBadnik *enemy);
void JugglingPin_TaskFly(void);
void JugglingPin_OnDestroy(struct TaskNode *t);
void Juggling_OnDestroy(struct TaskNode *t);
struct TaskNode *JugglingPin_Create(s32 *pAnchorX, s32 *pAnchorY, u16 regionX, u16 regionY, u8 *thrownFlag, u8 flipX, void *tiles);
void JugglingPin_TaskBurst(void);
bool32 JugglingPin_UpdateFlight(JugglingPinState *proj);
AnimStepResult JugglingPin_UpdateSprite(JugglingPinState *proj);

extern const TileLoadEntryAnimFirst kJugglingSprites[2];
extern const TileLoadEntryAnimFirst kJugglingPinSprites[2];

void Juggling_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    s16 unusedHalfA;
    s16 unusedHalfB;
    s16 *unusedHalfPtr;
    s32 unusedWordA;
    s32 unusedWordB;
    s32 unusedWordC;
    s8 unusedByte;
    struct TaskNode *t;
    JugglingBadnik *enemy;

    t = Tasks_Spawn(Juggling_TaskPatrol, sizeof(JugglingBadnik), 0x2100U, 0U, Juggling_OnDestroy);
    enemy = TASK_PAYLOAD(t);
    enemy->mapEntry = me;
    enemy->savedEntryX = me->x;
    enemy->id = id;
    enemy->region[0] = regionX;
    enemy->region[1] = regionY;
    enemy->qPos.x = Q(me->x * TILE_WIDTH);
    enemy->qPos.y = Q(me->y * TILE_WIDTH);
    enemy->qPinPositions[0].x = 0;
    enemy->qPinPositions[0].y = 0;
    enemy->qPinPositions[1].x = 0;
    enemy->qPinPositions[1].y = 0;
    enemy->qSpawnX = enemy->qPos.x;
    enemy->qSpawnY = enemy->qPos.y;
    enemy->qPatrolLeftX = enemy->qPos.x + Q(me->params.signedParams[0] * TILE_WIDTH);
    enemy->qPatrolRightX = enemy->qPatrolLeftX + Q(me->params.rawParams[2] * TILE_WIDTH);
    enemy->jugglePhase[0] = 0;
    enemy->jugglePhase[1] = 0x800;
    enemy->pinThrown[0] = 0;
    enemy->pinThrown[1] = 0;
    enemy->floorDist = 0;
    enemy->leftPinTask = 0;
    enemy->rightPinTask = NULL;

    if (8 & (u8)me->params.signedParams[4]) {
        enemy->direction = -1;
    } else {
        enemy->direction = +1;
    }

    CpuFill16(0, &enemy->s.hitboxSlots[1].bounds, sizeof(enemy->s.hitboxSlots[1].bounds));
    CpuFill16(0, &enemy->sprLeftPin.hitboxSlots[1].bounds, sizeof(enemy->s.hitboxSlots[1].bounds));
    CpuFill16(0, &enemy->sprRightPin.hitboxSlots[1].bounds, sizeof(enemy->s.hitboxSlots[1].bounds));

    Juggling_InitSprites(enemy);

    MARK_PLACEMENT_SPAWNED(me);
}

void Juggling_InitSprites(JugglingBadnik *enemy)
{
    SpriteInstanceHb2 *s;
    u8 *vram;
    u8 variant;

    vram = VramHeap_Acquire(0x30U);
    s = &enemy->s;
    s->tiles = vram;
    vram += (16 * TILE_SIZE_4BPP);
    s->animId = kJugglingSprites[0].animId;
    s->variant = kJugglingSprites[0].variant;
    s->lastVariantId = -1;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(19);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->frameFlags = 0x1000;

    if (enemy->direction < 0) {
        s->frameFlags |= 0x1000;
        FRAME_BIT_RAISE(s, X_FLIP);
    }

    s->hitboxSlots[0].index = -1;
    SpriteAnim_Step((SpriteInstance *)s);

    enemy->vram = vram;
    s = &enemy->sprLeftPin;
    s->tiles = vram;
    vram += (9 * TILE_SIZE_4BPP);
    s->animId = kJugglingSprites[1].animId;
    variant = kJugglingSprites[1].variant;
    s->variant = variant;
    s->lastVariantId = -1;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPinPositions[0].x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPinPositions[0].y), enemy->region[1]) - gCameraState.y;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(18);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->frameFlags = 0x1000;
    s->hitboxSlots[0].index = -1;
    SpriteAnim_Step((SpriteInstance *)s);

    s = &enemy->sprRightPin;
    s->tiles = vram;
    s->animId = kJugglingSprites[1].animId;
    s->variant = kJugglingSprites[1].variant;
    s->lastVariantId = -1;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPinPositions[1].x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPinPositions[1].y), enemy->region[1]) - gCameraState.y;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(18);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->frameFlags = 0x1000;
    s->hitboxSlots[0].index = -1;
    SpriteAnim_Step((SpriteInstance *)s);
}

void Juggling_TaskPatrol(void)
{
    SpriteInstanceHb2 *s;
    s32 phaseGap;
    s32 bothHeld;
    u16 rightPhase;
    u16 leftPhase;

    JugglingBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    Badnik_SnapToFloor((PointS32 *)&enemy->qPos.x, NULL, enemy->region, &enemy->floorDist);
    if (((u8)(gStageData.stageState - 1) > 1U) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        Juggling_WalkForward(enemy);
        Juggling_UpdateHeldPins(enemy);
    }
    rightPhase = enemy->jugglePhase[0];
    leftPhase = enemy->jugglePhase[1];
    phaseGap = rightPhase - leftPhase;
    if (phaseGap >= 0) {
        if (phaseGap < 0x800) {
            goto block_7;
        }
    } else if ((leftPhase - rightPhase) < 0x800) {
    block_7:
        bothHeld = 0;
        if (enemy->pinThrown[0] == 0 && enemy->pinThrown[1] == 0) {
            bothHeld = 1;
        }
        if (bothHeld != 0) {
            enemy->jugglePhase[0] = 0;
            enemy->jugglePhase[1] = 0x800;
        }
    }

    if (Juggling_CheckDefeatOrDespawn(enemy) == 1) {
        gRunningTask->entryFn = Juggling_TaskDestroyPins;
        return;
    }

    if (Juggling_IsPlayerAhead(enemy) == 1) {
        Juggling_TossPin(enemy);
    }

    Juggling_UpdateSprites(enemy);
    if ((enemy->qPos.x <= enemy->qPatrolLeftX) || (enemy->qPos.x >= enemy->qPatrolRightX)) {
        s = &enemy->s;

        if (s->frameFlags & 0x400) {
            s->frameFlags &= ~0x400;
        } else {
            s->frameFlags |= 0x400;
        }
    }
}

void Juggling_TossPin(JugglingBadnik *enemy)
{
    if (enemy->pinThrown[0] == 0) {
        if (enemy->jugglePhase[0] == 0) {
            enemy->rightPinTask
                = JugglingPin_Create(&enemy->qPinPositions[0].x, &enemy->qPos.y, enemy->region[0], enemy->region[1], &enemy->pinThrown[0], 0, enemy->vram);
            enemy->pinThrown[0] = 1;
            enemy->jugglePhase[0] = 0x800;
            return;
        }
    }
    if ((enemy->pinThrown[1] == 0) && (enemy->jugglePhase[1] == 0)) {
        enemy->leftPinTask
            = JugglingPin_Create(&enemy->qPinPositions[1].x, &enemy->qPos.y, enemy->region[0], enemy->region[1], &enemy->pinThrown[1], 1, enemy->vram + 0x200);
        enemy->pinThrown[1] = 1;
        enemy->jugglePhase[1] = 0x800;
    }
}

void Juggling_UpdateHeldPins(JugglingBadnik *enemy)
{
    u8 i;

    for (i = 0; i < 2; i++) {
        if (enemy->pinThrown[i] == 0) {
            enemy->jugglePhase[i] += Q(0.5);

            if (enemy->jugglePhase[i] > Q(16)) {
                enemy->jugglePhase[i] = 0;
            }

            if (enemy->jugglePhase[i] > Q(8)) {
                s32 val;
                enemy->qPinPositions[i].y = enemy->qPos.y - (val = (((SIN(((enemy->jugglePhase[i] >> 0x4) & 0xFF) * 4)) >> 6) * 4) + 0x1200);
            } else {
                s32 val;
                enemy->qPinPositions[i].y = enemy->qPos.y - (val = (((SIN(((enemy->jugglePhase[i] >> 0x4) & 0xFF) * 4)) >> 6) * 16) + 0x2000);
            }
        }
        if (i == 0) {
            enemy->qPinPositions[i].x = enemy->qPos.x + Q(8);
        } else {
            enemy->qPinPositions[i].x = enemy->qPos.x - Q(8);
        }
    }
}

AnimStepResult Juggling_UpdateSprites(JugglingBadnik *enemy)
{
    SpriteInstanceHb2 *s;
    AnimStepResult acmdRes;

    s = &enemy->s;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;
    acmdRes = SpriteAnim_Step((SpriteInstance *)s);
    SpriteDraw_Emit((SpriteInstance *)s);

    if (enemy->pinThrown[0] == 0) {
        s = &enemy->sprLeftPin;
        s->x = WORLD_FROM_REGION_PX(I(enemy->qPinPositions[0].x), enemy->region[0]) - gCameraState.x;
        s->y = WORLD_FROM_REGION_PX(I(enemy->qPinPositions[0].y), enemy->region[1]) - gCameraState.y;
        FRAME_BIT_LOWER(s, X_FLIP);
        SpriteAnim_Step((SpriteInstance *)s);
        SpriteDraw_Emit((SpriteInstance *)s);
    }

    if (enemy->pinThrown[1] == 0) {
        s = &enemy->sprRightPin;
        s->x = WORLD_FROM_REGION_PX(I(enemy->qPinPositions[1].x), enemy->region[0]) - gCameraState.x;
        s->y = WORLD_FROM_REGION_PX(I(enemy->qPinPositions[1].y), enemy->region[1]) - gCameraState.y;
        FRAME_BIT_RAISE(s, X_FLIP);
        SpriteAnim_Step((SpriteInstance *)s);
        SpriteDraw_Emit((SpriteInstance *)s);
    }

    return acmdRes;
}

void JugglingPin_InitSprite(JugglingPinState *proj)
{
    u8 *vram = proj->vram;
    SpriteInstanceHb2 *s;

    s = &proj->s;
    s->tiles = vram;
    s->animId = kJugglingPinSprites[0].animId;
    s->variant = kJugglingPinSprites[0].variant;
    s->lastVariantId = -1;
    s->x = I(proj->qPos.x) - gCameraState.x;
    s->y = I(proj->qPos.y) - gCameraState.y;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(19);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = SPRITE_PLAYBACK_RATE(2.0);
    s->paletteSlot = 0;
    s->frameFlags = 0x1000;

    if (proj->flipX != 0) {
        s->frameFlags |= 0x400;
        s->frameFlags |= 0x1000;
    }
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    SpriteAnim_Step((SpriteInstance *)s);
}

bool32 JugglingPin_CheckPlayerContact(JugglingPinState *proj)
{
    PlayerActor *p;
    SpriteInstanceHb2 *s;
    u32 unusedResult;
    u8 i;
    s32 worldX, worldY;

    p = NULL;
    worldX = I(proj->qPos.x);
    worldY = I(proj->qPos.y);
    worldX = WORLD_FROM_REGION_PX(worldX, proj->region[0]);
    worldY = WORLD_FROM_REGION_PX(worldY, proj->region[1]);
    s = &proj->s;

    for (i = 0; i < 2; i++) {
        p = PLAYER_FROM_SLOT_A(i);
        if (!EntitiesManager_IsPlayerOutOfLocalPlay(p) && (Player_HitboxOverlapsSprite((SpriteInstance *)s, worldX, worldY, 1, p, 0) != 0)) {
            if (p->starPowerFrames == 0) {
                Player_HurtOnSpriteHitbox((SpriteInstance *)s, worldX, worldY, 1U, p);
            }
            return TRUE;
        }
    }

    return FALSE;
}

void Juggling_TaskDestroyPins(void)
{
    JugglingBadnik *enemy = TASK_PAYLOAD(gRunningTask);
    s32 destroyedPin = 0;

    if ((enemy->pinThrown[1] != 0) && (enemy->leftPinTask != 0)) {
        Tasks_Kill(enemy->leftPinTask);
        enemy->leftPinTask = 0;
        destroyedPin = 1;
    }

    if ((enemy->pinThrown[0] != 0) && (enemy->rightPinTask != 0)) {
        if (destroyedPin == 0) {
            Tasks_Kill(enemy->rightPinTask);
            enemy->rightPinTask = NULL;
            destroyedPin = 1;
        }
    }

    if (destroyedPin == 0) {
        Tasks_Kill(gRunningTask);
        return;
    }
}

void Juggling_WalkForward(JugglingBadnik *enemy)
{
    s32 unusedStartX;
    s32 unusedA;
    s32 unusedB;
    s32 unusedC;
    s32 unusedD;

    if (enemy->s.frameFlags & 0x400) {
        unusedStartX = enemy->qPos.x;
        if (enemy->qPos.x <= enemy->qPatrolRightX) {
            enemy->qPos.x += Q(0.5);
            if (enemy->qPos.x > enemy->qPatrolRightX) {
                enemy->qPos.x = enemy->qPatrolRightX;
            }
        }
    } else {
        if (enemy->qPos.x >= enemy->qPatrolLeftX) {
            enemy->qPos.x -= 0x80;
            if (enemy->qPos.x < enemy->qPatrolLeftX) {
                enemy->qPos.x = enemy->qPatrolLeftX;
            }
        }
    }
}

u32 Juggling_IsPlayerAhead(JugglingBadnik *enemy)
{
    SpriteInstanceHb2 *s = &enemy->s;
    PlayerActor *p;
    s32 distAhead;
    s32 worldX;
    u8 i;

    worldX = I(enemy->qPos.x);
    worldX = WORLD_FROM_REGION_PX(worldX, enemy->region[0]);
    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = Badnik_GetPlayer(i);
        if (p == NULL) {
            break;
        }

        if (s->frameFlags & 0x400) {
            distAhead = I(p->qWorldX) - worldX;
        } else {
            distAhead = worldX - I(p->qWorldX);
        }
        if (distAhead > 0 && (distAhead) < 80) {
            return TRUE;
        }
    }

    return FALSE;
}

bool32 Juggling_CheckPlayerHit(JugglingBadnik *enemy, BadnikHitContext *hitInfo)
{
    hitInfo->mapEntity = NULL;
    hitInfo->mapEntityX = 0;
    hitInfo->defeated = 0;
    hitInfo->spr = (SpriteInstance *)&enemy->s;
    hitInfo->posX = enemy->qPos.x;
    hitInfo->posY = enemy->qPos.y;
    hitInfo->regionX = enemy->region[0];
    hitInfo->regionY = enemy->region[1];
    return Badnik_HandlePlayerContact(hitInfo);
}

u32 Juggling_CheckDefeatOrDespawn(JugglingBadnik *enemy)
{
    SpriteInstance *s;
    BadnikHitContext hitInfo;

    hitInfo.defeated = Juggling_CheckPlayerHit(enemy, &hitInfo);
    hitInfo.spr = (SpriteInstance *)&enemy->s;
    hitInfo.posX = enemy->qSpawnX;
    hitInfo.posY = enemy->qSpawnY;
    hitInfo.regionX = enemy->region[0];
    hitInfo.regionY = enemy->region[1];
    hitInfo.mapEntity = enemy->mapEntry;
    hitInfo.mapEntityX = enemy->savedEntryX;

    return Badnik_CheckDefeatOrDespawn(&hitInfo);
}

void Juggling_OnDestroy(TaskNode *t)
{
    JugglingBadnik *enemy = TASK_PAYLOAD(t);
    VramHeap_Release(enemy->s.tiles);
}

TaskNode *JugglingPin_Create(s32 *pAnchorX, s32 *pAnchorY, u16 regionX, u16 regionY, u8 *thrownFlag, u8 flipX, void *tiles)
{
    TaskNode *t = Tasks_Spawn(JugglingPin_TaskFly, sizeof(JugglingPinState), 0x4040U, 0U, JugglingPin_OnDestroy);
    JugglingPinState *proj = TASK_PAYLOAD(t);

    proj->pAnchorX = pAnchorX;
    proj->pAnchorY = pAnchorY;
    proj->qPos.x = 0;
    proj->qPos.y = 0;
    proj->region[0] = regionX;
    proj->region[1] = regionY;
    proj->flipX = flipX;
    proj->reserved00 = 0;
    proj->reserved10 = 0;
    proj->reserved12 = 0;
    proj->flightPhase = 0;
    proj->ownerThrownFlag = thrownFlag;
    proj->vram = tiles;

    CpuFill16(0, &proj->s.hitboxSlots[1].bounds, sizeof(proj->s.hitboxSlots[1].bounds));
    JugglingPin_InitSprite(proj);

    return t;
}

void JugglingPin_TaskFly(void)
{
    SpriteInstanceHb2 *s;
    bool32 finished;

    JugglingPinState *proj = TASK_PAYLOAD(gRunningTask);

    finished = JugglingPin_UpdateFlight(proj);
    JugglingPin_UpdateSprite(proj);

    if (finished == 1) {
        *proj->ownerThrownFlag = 0;
        Tasks_Kill(gRunningTask);
        return;
    }

    if (JugglingPin_CheckPlayerContact(proj) == 1) {
        finished = 1;
    }

    if (finished == 1) {
        s = &proj->s;
        s->animId = kJugglingPinSprites[1].animId;
        s->variant = kJugglingPinSprites[1].variant;
        gRunningTask->entryFn = JugglingPin_TaskBurst;
    }
}

void JugglingPin_TaskBurst()
{
    JugglingPinState *proj = TASK_PAYLOAD(gRunningTask);
    AnimStepResult acmdRes;

    acmdRes = JugglingPin_UpdateSprite(proj);
    JugglingPin_CheckPlayerContact(proj);

    if (acmdRes == 0) {
        *proj->ownerThrownFlag = 0;
        Tasks_Kill(gRunningTask);
        return;
    }
}

u32 JugglingPin_UpdateFlight(JugglingPinState *proj)
{
    s32 unusedWord;
    s16 unusedHalf;

    proj->flightPhase += 0x20;
    if (proj->flightPhase > 0x800) {
        return TRUE;
    } else {
        s32 *ptr = proj->pAnchorY;
        const s16 *pSin = &kTrigSineSamples[0];
        s32 theta, v;
        theta = ((proj->flightPhase >> 4) & 0xFF) * 4;
        v = (((((pSin[theta])) >> 0x6) * 64) + 0x2000);
        proj->qPos.y = *ptr - v;
        proj->qPos.x = *proj->pAnchorX;
        return FALSE;
    }
}

AnimStepResult JugglingPin_UpdateSprite(JugglingPinState *proj)
{
    AnimStepResult acmdRes;

    SpriteInstanceHb2 *s = &proj->s;
    s->x = WORLD_FROM_REGION_PX(I(proj->qPos.x), proj->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(proj->qPos.y), proj->region[1]) - gCameraState.y;

    acmdRes = SpriteAnim_Step((SpriteInstance *)s);
    SpriteDraw_Emit((SpriteInstance *)s);

    return acmdRes;
}

void JugglingPin_OnDestroy(struct TaskNode *t) { }
