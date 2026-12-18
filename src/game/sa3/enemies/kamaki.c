#include "global.h"
#include "core.h"
#include "malloc_vram.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/badnik_common.h"
#include "game/sa3/stage/stage.h"

#define KAMAKI_SHOT_COUNT 2

typedef struct KamakiBadnik {
    /* 0x00 */ EntityPlacement *mapEntry;
    /* 0x08 */ u8 onCeiling;
    /* 0x05 */ u8 id;
    /* 0x06 */ u8 savedEntryX;
    /* 0x07 */ u8 surfaceDist;
    /* 0x08 */ s8 dir;
    /* 0x0A */ u16 region[2];
    /* 0x0E */ u16 timers[2];
    /* 0x12 */ s16 pad12;
    /* 0x14 */ PointS32 qSpawn;
    /* 0x1C */ PointS32 qPos;
    /* 0x24 */ s32 qLeft;
    /* 0x28 */ s32 qRight;
    /* 0x2C */ SpriteInstanceHb2 s;
} KamakiBadnik;

typedef struct KamakiShot {
    /* 0x00 */ u8 onCeiling;
    /* 0x01 */ u8 pad01;
    /* 0x0A */ u16 region[2];
    /* 0x08 */ u16 shotAngles[KAMAKI_SHOT_COUNT];
    /* 0x0A */ s16 reserved0A;
    /* 0x0C */ s16 reserved0C;
    /* 0x0E */ u16 qGravityVelY;
    /* 0x10 */ PointS32 qPos[KAMAKI_SHOT_COUNT];
    /* 0x20 */ SpriteAffineParams tf[KAMAKI_SHOT_COUNT];
    /* 0x34 */ SpriteInstanceHb2 s[KAMAKI_SHOT_COUNT];
} KamakiShot; /* 0x98 */

void Kamaki_TaskIdle(void);
void Kamaki_InitSprite(KamakiBadnik *enemy);
void Kamaki_TaskAttack(void);
void Kamaki_TaskRecover(void);
void KamakiProj_TaskFly(void);
void KamakiProj_OnDestroy(struct TaskNode *t);
void KamakiProj_Create(s32 qX, s32 qY, u16 regionX, u16 regionY, u8 facingRight, u8 onCeiling);
void KamakiProj_InitSprites(KamakiShot *proj);
void Badnik_SnapToFloor(PointS32 *qPos, PointS32 *qLinkedPos, u16 region[2], s8 *lastFloorDist);
void Badnik_SnapToCeiling(PointS32 *qPos, PointS32 *qLinkedPos, u16 region[2], s8 *lastCeilDist);
bool32 KamakiProj_CheckPlayerHit(KamakiShot *proj);
void KamakiProj_Move(KamakiShot *proj);
AnimStepResult KamakiProj_UpdateLeftSprite(KamakiShot *proj);
AnimStepResult KamakiProj_UpdateRightSprite(KamakiShot *proj);
AnimStepResult Kamaki_UpdateSprite(KamakiBadnik *enemy);
bool32 Kamaki_CheckPlayerCollision(KamakiBadnik *enemy, BadnikHitContext *collisionInfo);
bool32 Kamaki_CheckDefeatOrDespawn(KamakiBadnik *enemy);
bool32 KamakiProj_IsOffScreen(KamakiShot *proj, u8 projIndex);
void Kamaki_OnDestroy(struct TaskNode *t);

extern const TileLoadEntryAnimFirst kKamakiSprites[4];
extern const s16 kKamakiProjOffsetX[2];

void Kamaki_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(Kamaki_TaskIdle, sizeof(KamakiBadnik), 0x2100U, 0U, Kamaki_OnDestroy);
    KamakiBadnik *enemy = TASK_PAYLOAD(t);
    enemy->mapEntry = me;
    enemy->savedEntryX = me->x;
    enemy->id = id;
    enemy->region[0] = regionX;
    enemy->region[1] = regionY;
    enemy->qPos.x = Q(me->x * TILE_WIDTH);
    enemy->qPos.y = Q(me->y * TILE_WIDTH);
    enemy->qSpawn.x = enemy->qPos.x;
    enemy->qSpawn.y = enemy->qPos.y;
    enemy->qLeft = enemy->qSpawn.x + Q(me->params.signedParams[0] * TILE_WIDTH);
    enemy->qRight = enemy->qLeft + Q(me->params.rawParams[2] * TILE_WIDTH);
    enemy->surfaceDist = 0;
    enemy->timers[0] = 0;
    enemy->timers[1] = 0;

    if (8 & (u8)me->params.signedParams[4]) {
        enemy->dir = -1;
    } else {
        enemy->dir = +1;
    }

    if ((me->params.rawParams[4] & 0x10) >> 4) {
        enemy->onCeiling = 1;
    } else {
        enemy->onCeiling = 0;
    }

    CpuFill16(0, &enemy->s.hitboxSlots[1].bounds, sizeof(enemy->s.hitboxSlots[1].bounds));

    Kamaki_InitSprite(enemy);

    MARK_PLACEMENT_SPAWNED(me);
}

void Kamaki_InitSprite(KamakiBadnik *enemy)
{
    u8 *vram = VramHeap_Acquire(0x10U);
    SpriteInstanceHb2 *s;

    s = &enemy->s;
    s->tiles = vram;
    s->animId = kKamakiSprites[0].animId;
    s->variant = kKamakiSprites[0].variant;
    s->lastVariantId = -1;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;
    s->oamOrderBits = 0x480;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0x1000;

    if (enemy->dir < 0) {
        s->frameFlags |= 0x400;
        s->frameFlags |= 0x1000;
    }

    if (enemy->onCeiling != 0) {
        s->frameFlags |= 0x800;
    }
    s->hitboxSlots[0].index = -1;
    SpriteAnim_Step((SpriteInstance *)s);
}

void Kamaki_TaskIdle(void)
{
    AnimStepResult acmdRes;

    KamakiBadnik *enemy = TASK_PAYLOAD(gRunningTask);
    SpriteInstanceHb2 *s = &enemy->s;

    if (enemy->onCeiling != 0) {
        Badnik_SnapToCeiling(&enemy->qPos, &enemy->qSpawn, enemy->region, (s8 *)&enemy->surfaceDist);
    } else {
        Badnik_SnapToFloor(&enemy->qPos, &enemy->qSpawn, enemy->region, (s8 *)&enemy->surfaceDist);
    }
    if (Kamaki_CheckDefeatOrDespawn(enemy) == 1) {
        Tasks_Kill(gRunningTask);
        return;
    }

    acmdRes = Kamaki_UpdateSprite(enemy);
    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        if (acmdRes == 0) {
            enemy->timers[0] = acmdRes;
            s->lastVariantId = -1;
        }

        if (++enemy->timers[1] > 0x77U) {
            SpriteInstanceHb2 *s = &enemy->s;
            s->animId = kKamakiSprites[1].animId;
            s->variant = kKamakiSprites[1].variant;
            s->lastVariantId = -1;
            enemy->timers[1] = 0;
            gRunningTask->entryFn = Kamaki_TaskAttack;
        }
    }
}

void Kamaki_TaskAttack(void)
{
    SpriteInstanceHb2 *s;
    AnimStepResult acmdRes;
    u16 unusedValue;

    KamakiBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    if (enemy->onCeiling != 0) {
        Badnik_SnapToCeiling(&enemy->qPos, &enemy->qSpawn, enemy->region, (s8 *)&enemy->surfaceDist);
    } else {
        Badnik_SnapToFloor(&enemy->qPos, &enemy->qSpawn, enemy->region, (s8 *)&enemy->surfaceDist);
    }
    if (Kamaki_CheckDefeatOrDespawn(enemy) == 1) {
        Tasks_Kill(gRunningTask);
        return;
    }

    acmdRes = Kamaki_UpdateSprite(enemy);

    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        if (++enemy->timers[1] == 0x61) {
            u8 v = (u32)(-(enemy->s.frameFlags & 0x400)) >> 0x1F;
            KamakiProj_Create(enemy->qPos.x, enemy->qPos.y, enemy->region[0], enemy->region[1], v, enemy->onCeiling);
        }
        if (acmdRes == ANIM_STEP_FINISHED) {
            s = &enemy->s;
            s->animId = kKamakiSprites[2].animId;
            s->variant = kKamakiSprites[2].variant;
            s->lastVariantId = -1;
            enemy->timers[1] = 0;
            gRunningTask->entryFn = Kamaki_TaskRecover;
        }
    }
}

void Kamaki_TaskRecover(void)
{
    SpriteInstanceHb2 *s;
    AnimStepResult acmdRes;
    u16 unusedValue;

    KamakiBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    if (enemy->onCeiling != 0) {
        Badnik_SnapToCeiling(&enemy->qPos, &enemy->qSpawn, enemy->region, (s8 *)&enemy->surfaceDist);
    } else {
        Badnik_SnapToFloor(&enemy->qPos, &enemy->qSpawn, enemy->region, (s8 *)&enemy->surfaceDist);
    }
    if (Kamaki_CheckDefeatOrDespawn(enemy) == 1) {
        Tasks_Kill(gRunningTask);
        return;
    }

    acmdRes = Kamaki_UpdateSprite(enemy);

    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        if (acmdRes == ANIM_STEP_FINISHED) {
            s = &enemy->s;
            s->animId = kKamakiSprites[0].animId;
            s->variant = kKamakiSprites[0].variant;
            s->lastVariantId = -1;
            enemy->timers[0] = 0;
            gRunningTask->entryFn = Kamaki_TaskIdle;
        }
    }
}

void KamakiProj_Create(s32 qX, s32 qY, u16 regionX, u16 regionY, u8 facingRight, u8 onCeiling)
{
    s32 qOffsetX;
    KamakiShot *proj;
#ifndef NON_MATCHING
    register s32 qScratch asm("r0");
#else
    s32 qScratch;
#endif

    proj = TASK_PAYLOAD(Tasks_Spawn(KamakiProj_TaskFly, sizeof(KamakiShot), 0x4040U, 0U, KamakiProj_OnDestroy));
    proj->region[0] = regionX;
    proj->region[1] = regionY;
    proj->reserved0C = +Q(5);
    proj->reserved0A = -Q(5);
    proj->qGravityVelY = 0;
    proj->shotAngles[0] = 0;
    proj->shotAngles[1] = 0;
    proj->onCeiling = onCeiling;
    qOffsetX = Q(kKamakiProjOffsetX[facingRight]);
    qScratch = (qOffsetX - Q(8));
    proj->qPos[0].x = qScratch + qX;
    qScratch = Q(8);
    qOffsetX += qScratch;
    qX += qOffsetX;
    proj->qPos[1].x = qX;

    if (onCeiling != 0) {
        qScratch = +Q(32);
        qScratch += qY;
    } else {
        qScratch = -Q(32);
        qScratch += qY;
    }

    proj->qPos[0].y = qScratch;
    proj->qPos[1].y = qScratch;
    CpuFill16(0, &proj->s[0].hitboxSlots[1].bounds, sizeof(proj->s[0].hitboxSlots[1].bounds));
    CpuFill16(0, &proj->s[1].hitboxSlots[1].bounds, sizeof(proj->s[1].hitboxSlots[1].bounds));
    KamakiProj_InitSprites(proj);
}

void KamakiProj_InitSprites(KamakiShot *proj)
{
    SpriteInstanceHb2 *s;
    u8 *vram;
    SpriteAffineParams *tf, *tf2;

    vram = VramHeap_Acquire(0x10U);
    tf = &proj->tf[0];
    s = &proj->s[0];
    s->tiles = vram;
    vram += (kKamakiSprites[3].tileCount * TILE_SIZE_4BPP);
    s->animId = kKamakiSprites[3].animId;
    s->variant = kKamakiSprites[3].variant;
    s->lastVariantId = -1;
    s->x = I(proj->qPos[0].x) - gCameraState.x;
    s->y = I(proj->qPos[0].y) - gCameraState.y;
    s->oamOrderBits = 0x4C0;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0x6A;
    s->hitboxSlots[0].index = -1;
    tf->rotation = 0;
    tf->x = s->x;
    tf->y = s->y;
    tf->qScaleX = Q(1);
    tf->qScaleY = Q(1);
    SpriteXform_Apply((SpriteInstance *)s, tf);
    SpriteAnim_Step((SpriteInstance *)s);

    tf2 = &proj->tf[1];
    s = &proj->s[1];
    s->tiles = vram;
    s->animId = kKamakiSprites[3].animId;
    s->variant = kKamakiSprites[3].variant;
    s->lastVariantId = -1;
    s->x = I(proj->qPos[1].x) - gCameraState.x;
    s->y = I(proj->qPos[1].y) - gCameraState.y;
    s->oamOrderBits = 0x4C0;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0x6B;
    s->hitboxSlots[0].index = -1;
    tf2->rotation = 0x100;
    tf2->x = s->x;
    tf2->y = s->y;
    tf2->qScaleX = Q(1);
    tf2->qScaleY = Q(1);
    SpriteXform_Apply((SpriteInstance *)s, tf2);
    SpriteAnim_Step((SpriteInstance *)s);
}

void KamakiProj_TaskFly(void)
{
    KamakiShot *proj = TASK_PAYLOAD(gRunningTask);
    u8 numOffScreen = 0;

    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        KamakiProj_Move(proj);
        proj->shotAngles[0] += Q(0.25);
        proj->shotAngles[1] += Q(0.25);
    }

    KamakiProj_CheckPlayerHit(proj);

    if (KamakiProj_IsOffScreen(proj, 0) == 1) {
        numOffScreen++;
    } else {
        KamakiProj_UpdateLeftSprite(proj);
    }

    if (KamakiProj_IsOffScreen(proj, 1) == 1) {
        numOffScreen++;
    } else {
        KamakiProj_UpdateRightSprite(proj);
    }

    if (numOffScreen == 2) {
        Tasks_Kill(gRunningTask);
    }
}

bool32 KamakiProj_CheckPlayerHit(KamakiShot *proj)
{
    SpriteInstanceHb2 *s;
    u8 i;
    u8 projIndex;
    PlayerActor *p = NULL;
    s32 worldY, worldX;

    for (projIndex = 0; projIndex < KAMAKI_SHOT_COUNT; projIndex++) {
        worldX = I(proj->qPos[projIndex].x);
        worldY = I(proj->qPos[projIndex].y);

        worldX = WORLD_FROM_REGION_PX(worldX, proj->region[0]);
        worldY = WORLD_FROM_REGION_PX(worldY, proj->region[1]);

        if (projIndex == 0) {
            s = &proj->s[0];
        } else {
            s = &proj->s[1];
        }

        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            p = PLAYER_FROM_SLOT_A(i);
            if (!EntitiesManager_IsPlayerOutOfLocalPlay(p) && Player_HitboxOverlapsSprite((SpriteInstance *)s, worldX, worldY, 1, p, 0)) {
                if (p->starPowerFrames == 0) {
                    Player_HurtOnSpriteHitbox((SpriteInstance *)s, worldX, worldY, 1U, p);
                }
                return TRUE;
            }
        }
    }

    return FALSE;
}

void KamakiProj_Move(KamakiShot *proj)
{
    s32 qPrevGravityVelY;
    s16 qDeltaY;
    s16 unusedDeltaY;
    s32 qLaunchVelY;
    u16 unusedGravityVelY;

    if (proj->onCeiling != 0) {
        qPrevGravityVelY = proj->qGravityVelY;
        proj->qGravityVelY -= 0x10;
        qLaunchVelY = +0x1F0;
        qDeltaY = (qPrevGravityVelY + qLaunchVelY);
    } else {
        qPrevGravityVelY = proj->qGravityVelY;
        proj->qGravityVelY += 0x10;
        qLaunchVelY = -0x1F0;
        qDeltaY = (qPrevGravityVelY + qLaunchVelY);
    }
    proj->qPos[1].x += Q(0.5);
    proj->qPos[0].x -= Q(0.5);
    proj->qPos[0].y += qDeltaY;
    proj->qPos[1].y += qDeltaY;
}

AnimStepResult KamakiProj_UpdateLeftSprite(KamakiShot *proj)
{
    SpriteAffineParams *tf;
    AnimStepResult acmdRes;
    SpriteInstanceHb2 *s;

    s = &proj->s[0];
    s->x = WORLD_FROM_REGION_PX(I(proj->qPos[0].x), proj->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(proj->qPos[0].y), proj->region[1]) - gCameraState.y;
    tf = &proj->tf[0];
    tf->rotation = proj->shotAngles[0];
    tf->x = s->x;
    tf->y = s->y;
    SpriteXform_Apply((SpriteInstance *)s, tf);
    acmdRes = SpriteAnim_Step((SpriteInstance *)s);
    SpriteDraw_Emit((SpriteInstance *)s);

    return acmdRes;
}

AnimStepResult KamakiProj_UpdateRightSprite(KamakiShot *proj)
{
    SpriteInstanceHb2 *s;
    SpriteAffineParams *tf;
    AnimStepResult acmdRes;

    s = &proj->s[1];
    s->x = WORLD_FROM_REGION_PX(I(proj->qPos[1].x), proj->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(proj->qPos[1].y), proj->region[1]) - gCameraState.y;
    tf = &proj->tf[1];
    tf->rotation = proj->shotAngles[1];
    tf->x = s->x;
    tf->y = s->y;
    SpriteXform_Apply((SpriteInstance *)s, tf);
    acmdRes = SpriteAnim_Step((SpriteInstance *)s);
    SpriteDraw_Emit((SpriteInstance *)s);

    return acmdRes;
}

AnimStepResult Kamaki_UpdateSprite(KamakiBadnik *enemy)
{
    SpriteInstanceHb2 *s;
    SpriteAffineParams *tf;
    AnimStepResult acmdRes;

    s = &enemy->s;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;
    acmdRes = SpriteAnim_Step((SpriteInstance *)s);
    SpriteDraw_Emit((SpriteInstance *)s);

    return acmdRes;
}

bool32 Kamaki_CheckPlayerCollision(KamakiBadnik *enemy, BadnikHitContext *collisionInfo)
{
    collisionInfo->mapEntity = NULL;
    collisionInfo->mapEntityX = 0;
    collisionInfo->defeated = 0;
    collisionInfo->spr = (SpriteInstance *)&enemy->s;
    collisionInfo->posX = enemy->qSpawn.x;
    collisionInfo->posY = enemy->qSpawn.y;
    if (enemy->onCeiling != 0) {
        collisionInfo->posY = enemy->qSpawn.y + Q(16);
    }
    collisionInfo->regionX = enemy->region[0];
    collisionInfo->regionY = enemy->region[1];
    return Badnik_HandlePlayerContact(collisionInfo);
}

bool32 Kamaki_CheckDefeatOrDespawn(KamakiBadnik *enemy)
{
    BadnikHitContext collisionInfo;

    collisionInfo.defeated = Kamaki_CheckPlayerCollision(enemy, &collisionInfo);
    collisionInfo.spr = (SpriteInstance *)&enemy->s;
    collisionInfo.posX = enemy->qPos.x;
    collisionInfo.posY = enemy->qPos.y;

    if (enemy->onCeiling != 0) {
        collisionInfo.posY += Q(16);
    }
    collisionInfo.regionX = (u16)enemy->region[0];
    collisionInfo.regionY = (u16)enemy->region[1];
    collisionInfo.mapEntity = enemy->mapEntry;
    collisionInfo.mapEntityX = (u8)enemy->savedEntryX;
    return Badnik_CheckDefeatOrDespawn(&collisionInfo);
}

void Kamaki_OnDestroy(struct TaskNode *t)
{
    KamakiBadnik *enemy = TASK_PAYLOAD(t);
    VramHeap_Release(enemy->s.tiles);
}

bool32 KamakiProj_IsOffScreen(KamakiShot *proj, u8 projIndex)
{
    s32 worldX, worldY;
    s16 screenX, screenY;

    worldX = WORLD_FROM_REGION_PX(I(proj->qPos[projIndex].x), proj->region[0]);
    screenX = worldX - gCameraState.x;

    worldY = WORLD_FROM_REGION_PX(I(proj->qPos[projIndex].y), proj->region[1]);
    screenY = worldY - gCameraState.y;

    if ((screenX < 0 || screenX > DISPLAY_WIDTH) || (screenY > DISPLAY_HEIGHT)) {
        return TRUE;
    }

    return FALSE;
}

void KamakiProj_OnDestroy(TaskNode *t)
{
    KamakiShot *proj = TASK_PAYLOAD(t);
    VramHeap_Release(proj->s[0].tiles);
}
