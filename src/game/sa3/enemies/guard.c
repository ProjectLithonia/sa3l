#include "global.h"
#include "core.h"
#include "malloc_vram.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/terrain_collision.h"
#include "game/badnik_common.h"
#include "game/sa3/stage/stage.h"

typedef struct GuardSquad {
    /* 0x00 */ EntityPlacement *mapEntry;
    /* 0x04 */ u8 entryBytes[2];
    /* 0x06 */ u8 reserved06;
    /* 0x07 */ u8 patrolLeftOffset;
    /* 0x08 */ u8 reserved08;
    /* 0x09 */ u8 patrolWidth;
    /* 0x0A */ u8 reserved0A;
    /* 0x0B */ u8 defeatedMask;
    /* 0x0C */ u8 spawnIndex;
    /* 0x0D */ u8 aliveMask;
    /* 0x0E */ u8 id;
    /* 0x0F */ u8 savedEntryX;
    /* 0x10 */ u16 region[2];
} GuardSquad; /* 0x14 */

typedef struct GuardBadnik {
    /* 0x00 */ u8 *entryData;
    /* 0x04 */ u8 savedEntryX;
    /* 0x05 */ u8 cycleTimer;
    /* 0x06 */ u8 entryXByte;
    /* 0x07 */ u8 reserved07;
    /* 0x08 */ u8 hasThrown;
    /* 0x09 */ u8 floorDist;
    /* 0x09 */ s8 dir;
    /* 0x0A */ u8 pad0B[1];
    /* 0x0C */ u16 region[2];
    /* 0x10 */ u8 memberIndex;
    /* 0x14 */ u8 *groupAliveMask;
    /* 0x18 */ PointS32 qHomePos;
    /* 0x20 */ PointS32 qPos;
    /* 0x28 */ PointS32 qPatrolBounds;
    /* 0x30 */ SpriteInstanceHb2 s;
} GuardBadnik; /* 0x60 */

typedef struct GuardShot {
    /* 0x00 */ s8 reserved00;
    /* 0x01 */ s8 dir;
    /* 0x02 */ s8 launchVelY;
    /* 0x03 */ s8 pad03;
    /* 0x04 */ u16 region[2];
    /* 0x08 */ s16 reserved08;
    /* 0x0A */ s16 reserved0A;
    /* 0x0C */ s16 qFallVel;
    /* 0x10 */ PointS32 qPos;
    /* 0x18 */ SpriteInstanceHb2 s;
} GuardShot; /* 0x48 */

void Guard_SpawnMember(u8 *meData, u16 regionX, u16 regionY, u8 meX, u8 *aliveMask, u8 memberIndex);
void Guard_TaskWalk(void);
void Guard_TaskThrow(void);
void Guard_InitSprite(GuardBadnik *guard);
void GuardProj_InitSprite(GuardShot *proj);
void GuardProj_TaskFly(void);
bool32 GuardProj_CheckPlayerHit(GuardShot *proj);
void GuardProj_MoveArc(GuardShot *proj);
AnimStepResult GuardProj_UpdateSprite(GuardShot *proj);
void GuardProj_TaskExplode(void);
void Guard_WalkInBounds(GuardBadnik *guard);
bool32 Guard_CheckRemovedAndNotify(GuardBadnik *guard);
bool32 Guard_CheckDefeatOrDespawn(GuardBadnik *guard, u8 *outDefeated);
AnimStepResult Guard_UpdateSprite(GuardBadnik *guard);
bool32 Guard_CheckPlayerHit(GuardBadnik *guard, BadnikHitContext *ctx);
bool32 Guard_CheckDefeatOrDespawn(GuardBadnik *guard, u8 *outDefeated);
void GuardProj_Create(s32 x, s32 y, u16 regionX, u16 regionY, s8 dir);
void Guard_OnDestroy(struct TaskNode *t);
void GuardProj_OnDestroy(struct TaskNode *t);
void GuardGroup_TaskSpawnMembers(void);
void GuardGroup_OnDestroy(struct TaskNode *t);
void Badnik_SnapToFloor(PointS32 *qPos, PointS32 *qLinkedPos, u16 region[2], s8 *lastFloorDist);

extern const TileLoadEntryAnimFirst kGuardSprites[2];
extern const TileLoadEntryAnimFirst kGuardProjSprites[2];

void Guard_SpawnMember(u8 *meData, u16 regionX, u16 regionY, u8 meX, u8 *aliveMask, u8 memberIndex)
{
    s32 qY;
    s32 qX;
    s32 unusedQ;
    GuardBadnik *guard;

    guard = TASK_PAYLOAD(Tasks_Spawn(Guard_TaskWalk, sizeof(GuardBadnik), 0x2100U, 0U, Guard_OnDestroy));
    guard->entryData = meData;
    guard->entryXByte = meData[0];
    guard->savedEntryX = meX;
    guard->region[0] = regionX;
    guard->region[1] = regionY;
    qX = ((memberIndex * 2) + meData[0]) << 0xB;
    guard->qPos.x = qX;
    qY = meData[1] << 0xB;
    guard->qPos.y = qY;
    guard->qHomePos.x = guard->qPos.x;
    guard->qHomePos.y = guard->qPos.y;
    qX = qX + ((s8)meData[3] << 0xB);
    guard->qPatrolBounds.x = qX;
    guard->qPatrolBounds.y = (s32)(qX + (meData[5] << 0xB));
    guard->groupAliveMask = aliveMask;
    guard->memberIndex = memberIndex;
    guard->cycleTimer = 0;
    guard->reserved07 = 0;
    guard->hasThrown = 0;
    guard->floorDist = 0;

    if (8 & meData[7]) {
        guard->dir = -1;
    } else {
        guard->dir = +1;
    }

    CpuFill16(0, &guard->s.hitboxSlots[1].bounds, sizeof(guard->s.hitboxSlots[1].bounds));
    Guard_InitSprite(guard);
}

void Guard_InitSprite(GuardBadnik *guard)
{
    u8 *vram = VramHeap_Acquire(0x10U);
    SpriteInstanceHb2 *s = &guard->s;
    s->tiles = vram;
    s->animId = kGuardSprites[0].animId;
    s->variant = kGuardSprites[0].variant;
    s->lastVariantId = -1;
    s->x = WORLD_FROM_REGION_PX(I(guard->qPos.x), guard->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(guard->qPos.y), guard->region[1]) - gCameraState.y;
    s->oamOrderBits = 0x480;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0x1000;

    if (guard->dir < 0) {
        s->frameFlags |= 0x400;
        s->frameFlags |= 0x1000;
    }

    s->hitboxSlots[0].index = -1;
}

void Guard_TaskWalk(void)
{
    SpriteInstanceHb2 *s;
    SpriteInstanceHb2 *s2;
    s32 qX;
    s32 qLeft;
    s32 acmdRes;
    u32 flags;

    GuardBadnik *guard = TASK_PAYLOAD(gRunningTask);

    Badnik_SnapToFloor(&guard->qPos, &guard->qHomePos, guard->region, (s8 *)&guard->floorDist);
    if (Guard_CheckRemovedAndNotify(guard) == 1) {
        Tasks_Kill(gRunningTask);
        return;
    }
    acmdRes = Guard_UpdateSprite(guard);
    ++guard->cycleTimer;
    if ((acmdRes == ANIM_STEP_FINISHED) || (guard->cycleTimer > 0x1DU)) {
        guard->cycleTimer = 0;
    }
    if (((u32)(u8)(gStageData.stageState - 1) > 1U) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        if ((u32)guard->cycleTimer > 0x14U) {
            Guard_WalkInBounds(guard);
        }
        qX = guard->qPos.x;
        qLeft = guard->qPatrolBounds.x;
        if ((qX <= qLeft) || (qX >= (s32)guard->qPatrolBounds.y)) {
            s = &guard->s;
            flags = s->frameFlags;
            if (flags & 0x400) {
                if (qX >= (s32)guard->qPatrolBounds.y) {
                    s->frameFlags &= ~0x400;
                    guard->reserved07 = 0;
                }
            } else if (qX <= qLeft) {
                s->frameFlags = flags | 0x400;
                guard->reserved07 = 0;
            }
        }
        if (acmdRes == ANIM_STEP_FINISHED) {
            s2 = &guard->s;
            s2->animId = kGuardSprites[1].animId;
            s2->variant = kGuardSprites[1].variant;
            s2->scriptPos = 0;
            s2->qFrameTimer = 0;
            guard->reserved07 = 0;
            guard->s.lastVariantId = -1;
            guard->cycleTimer = 0;
            gRunningTask->entryFn = Guard_TaskThrow;
        }
    }
}

void Guard_TaskThrow(void)
{
    SpriteInstanceHb2 *s;
    SpriteInstanceHb2 *s2;
    s32 qX;
    s32 qLeft;
    s32 acmdRes;
    u32 unusedFlags;

    GuardBadnik *guard = TASK_PAYLOAD(gRunningTask);

    Badnik_SnapToFloor(&guard->qPos, &guard->qHomePos, guard->region, (s8 *)&guard->floorDist);
    if (Guard_CheckRemovedAndNotify(guard) == 1) {
        Tasks_Kill(gRunningTask);
        return;
    }
    acmdRes = Guard_UpdateSprite(guard);
    ++guard->cycleTimer;
    if ((acmdRes == ANIM_STEP_FINISHED) || (guard->cycleTimer > 0x1DU)) {
        guard->cycleTimer = 0;
    }
    if (((u32)(u8)(gStageData.stageState - 1) > 1U) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        if ((u32)guard->cycleTimer > 0x14U) {
            Guard_WalkInBounds(guard);
        }

        if (guard->cycleTimer == 0x1D && guard->hasThrown == 0) {
            s8 dir;
            if (guard->s.frameFlags & 0x400) {
                dir = +1;
            } else {
                dir = -1;
            }

            GuardProj_Create(guard->qPos.x + (dir << 12), guard->qPos.y - Q(27), guard->region[0], guard->region[1], dir);
            guard->hasThrown = 1;
        }

        qX = guard->qPos.x;
        qLeft = guard->qPatrolBounds.x;
        if ((qX <= qLeft) || (qX >= (s32)guard->qPatrolBounds.y)) {
            s = &guard->s;
            if (FRAME_BIT_GET(s, X_FLIP)) {
                if (qX >= (s32)guard->qPatrolBounds.y) {
                    FRAME_BIT_LOWER(s, X_FLIP);
                }
            } else if (qX <= qLeft) {
                FRAME_BIT_RAISE(s, X_FLIP);
            }
        }
        if (acmdRes == ANIM_STEP_FINISHED) {
            s2 = &guard->s;
            s2->animId = kGuardSprites[0].animId;
            s2->variant = kGuardSprites[0].variant;
            s2->scriptPos = 0;
            s2->qFrameTimer = 0;
            guard->s.lastVariantId = -1;
            guard->hasThrown = 0;
            gRunningTask->entryFn = Guard_TaskWalk;
        }
    }
}

void GuardProj_InitSprite(GuardShot *proj)
{
    u8 *tiles = VramHeap_Acquire(0x10U);
    SpriteInstanceHb2 *s = &proj->s;
    s->tiles = tiles;
    s->animId = kGuardProjSprites[0].animId;
    s->variant = kGuardProjSprites[0].variant;
    s->lastVariantId = 0xFF;
    s->x = I(proj->qPos.x) - gCameraState.x;
    s->y = I(proj->qPos.y) - gCameraState.y;
    s->oamOrderBits = 0x4C0;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0x1000;
    s->hitboxSlots[0].index = -1;
    SpriteAnim_Step((SpriteInstance *)s);
}

void GuardProj_TaskFly(void)
{
    SpriteInstanceHb2 *s;
    GuardShot *proj = TASK_PAYLOAD(gRunningTask);
    bool32 impact = 0;
    s32 worldX, worldY;
    s32 res;

    if (((u8)(gStageData.stageState - 1) > 1U) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        GuardProj_MoveArc(proj);
    }

    GuardProj_UpdateSprite(proj);

    if (GuardProj_CheckPlayerHit(proj) == 1) {
        impact = 1;
    }

    worldX = I(proj->qPos.x);
    worldY = I(proj->qPos.y);
    worldX = WORLD_FROM_REGION_PX(worldX, proj->region[0]);
    worldY = WORLD_FROM_REGION_PX(worldY, proj->region[1]);

    res = Terrain_MeasureTileDistanceAngle(worldY, worldX, 1, 8, NULL, Terrain_ProbeTileAngleAlongY);
    if (res < 0) {
        impact = 1;
    }
    if (impact == 1) {
        s = &proj->s;
        s->animId = kGuardProjSprites[1].animId;
        s->variant = kGuardProjSprites[1].variant;
        s->frameFlags = 0;
        gRunningTask->entryFn = GuardProj_TaskExplode;
    }
}

bool32 GuardProj_CheckPlayerHit(GuardShot *proj)
{
    SpriteInstanceHb2 *s;
    s32 worldY;
    s32 worldX;
    u32 outOfPlay;
    u8 i;
    PlayerActor *p = NULL;

    worldX = I(proj->qPos.x);
    worldY = I(proj->qPos.y);
    worldX = WORLD_FROM_REGION_PX(worldX, proj->region[0]);
    worldY = WORLD_FROM_REGION_PX(worldY, proj->region[1]);
    s = &proj->s;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = PLAYER_FROM_SLOT_A(i);
        outOfPlay = EntitiesManager_IsPlayerOutOfLocalPlay(p);
        if ((outOfPlay == 0) && Player_HitboxOverlapsSprite((SpriteInstance *)s, worldX, worldY, 1, p, outOfPlay)) {
            if (p->starPowerFrames == 0) {
                Player_HurtOnSpriteHitbox((SpriteInstance *)s, worldX, worldY, 1U, p);
            }
            return TRUE;
        }
    }

    return FALSE;
}

void GuardProj_MoveArc(GuardShot *proj)
{
    s16 dx, dy;

    dy = (proj->launchVelY << 9);

    if (proj->dir > 0) {
        dx = (proj->dir + 4) << 7;
    } else {
        dx = (proj->dir - 4) << 7;
    }

    proj->qFallVel += 16;
    dy += proj->qFallVel;

    proj->reserved0A += 1;
    dx += proj->dir;

    proj->qPos.y += dy;
    proj->qPos.x += dx >> 1;
}

void Guard_WalkInBounds(GuardBadnik *guard)
{
    if (FRAME_BIT_GET(&guard->s, X_FLIP)) {
        if (guard->qPos.x <= guard->qPatrolBounds.y) {
            guard->qPos.x += Q(2);
            if (guard->qPos.x > guard->qPatrolBounds.y) {
                guard->qPos.x = guard->qPatrolBounds.y;
            }
        }
    } else {
        if (guard->qPos.x >= guard->qPatrolBounds.x) {
            guard->qPos.x -= Q(2);
            if (guard->qPos.x < guard->qPatrolBounds.x) {
                guard->qPos.x = guard->qPatrolBounds.x;
            }
        }
    }
}

bool32 Guard_CheckRemovedAndNotify(GuardBadnik *guard)
{
    s32 removed;

    u8 defeated = 0;
    removed = Guard_CheckDefeatOrDespawn(guard, &defeated);
    if (removed == 1) {
        if (defeated != 0) {
#ifndef NON_MATCHING
            register u8 *ptr asm("r2") = guard->entryData;
#else
            u8 *ptr = guard->entryData;
#endif
            u32 b = (1 << guard->memberIndex);
            ptr[7] |= b;
        }

        guard->groupAliveMask[0] &= ~(1 << guard->memberIndex);
        return TRUE;
    }

    return FALSE;
}

AnimStepResult Guard_UpdateSprite(GuardBadnik *guard)
{
    SpriteInstanceHb2 *s;
    AnimStepResult acmdRes;

    s = &guard->s;
    s->x = WORLD_FROM_REGION_PX(I(guard->qPos.x), guard->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(guard->qPos.y), guard->region[1]) - gCameraState.y;
    acmdRes = SpriteAnim_Step((SpriteInstance *)s);
    SpriteDraw_Emit((SpriteInstance *)s);
    return acmdRes;
}

bool32 Guard_CheckPlayerHit(GuardBadnik *guard, BadnikHitContext *ctx)
{
    ctx->mapEntity = NULL;
    ctx->mapEntityX = 0;
    ctx->defeated = 0;
    ctx->spr = (SpriteInstance *)&guard->s;
    ctx->posX = guard->qPos.x;
    ctx->posY = guard->qPos.y;
    ctx->regionX = guard->region[0];
    ctx->regionY = guard->region[1];
    return Badnik_HandlePlayerContact(ctx);
}

bool32 Guard_CheckDefeatOrDespawn(GuardBadnik *guard, u8 *outDefeated)
{
    BadnikHitContext ctx;

    ctx.defeated = Guard_CheckPlayerHit(guard, (BadnikHitContext *)&ctx);
    ctx.spr = (SpriteInstance *)&guard->s;
    ctx.posX = (((s32)guard->qHomePos.x >> 0xB) - (guard->memberIndex * 2)) << 0xB;
    ctx.posY = guard->qHomePos.y;
    ctx.regionX = guard->region[0];
    ctx.regionY = guard->region[1];
    ctx.mapEntity = NULL;
    ctx.mapEntityX = guard->entryXByte;
    *outDefeated = ctx.defeated;
    return Badnik_CheckDefeatOrDespawn(&ctx);
}

void Guard_OnDestroy(struct TaskNode *t)
{
    GuardBadnik *guard = TASK_PAYLOAD(t);
    VramHeap_Release(guard->s.tiles);
}

void GuardProj_Create(s32 x, s32 y, u16 regionX, u16 regionY, s8 dir)
{
    GuardShot *proj;

    proj = TASK_PAYLOAD(Tasks_Spawn(GuardProj_TaskFly, sizeof(GuardShot), 0x4040U, 0U, GuardProj_OnDestroy));
    proj->qPos.x = x;
    proj->qPos.y = y;
    proj->region[0] = regionX;
    proj->region[1] = regionY;
    proj->reserved00 = 0;
    proj->dir = dir;
    proj->launchVelY = -1;
    proj->reserved0A = 0;
    proj->qFallVel = 0;
    proj->reserved08 = 0;

    CpuFill16(0, &proj->s.hitboxSlots[1].bounds, sizeof(proj->s.hitboxSlots[1].bounds));
    GuardProj_InitSprite((GuardShot *)proj);
}

void GuardProj_TaskExplode(void)
{
    GuardShot *proj;
    AnimStepResult acmdRes;

    proj = TASK_PAYLOAD(gRunningTask);
    acmdRes = GuardProj_UpdateSprite(proj);
    GuardProj_CheckPlayerHit(proj);

    if (acmdRes == ANIM_STEP_FINISHED) {
        Tasks_Kill(gRunningTask);
    }
}

AnimStepResult GuardProj_UpdateSprite(GuardShot *proj)
{
    SpriteInstanceHb2 *s;
    AnimStepResult acmdRes;
    s32 worldX, worldY;

    s = &proj->s;
    s->x = WORLD_FROM_REGION_PX(I(proj->qPos.x), proj->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(proj->qPos.y), proj->region[1]) - gCameraState.y;
    acmdRes = SpriteAnim_Step((SpriteInstance *)s);
    SpriteDraw_Emit((SpriteInstance *)s);

    return acmdRes;
}

void GuardProj_OnDestroy(struct TaskNode *t)
{
    GuardShot *proj = TASK_PAYLOAD(t);
    VramHeap_Release(proj->s.tiles);
}

void Guard_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    GuardSquad *state;

    state = TASK_PAYLOAD(Tasks_Spawn(GuardGroup_TaskSpawnMembers, sizeof(GuardSquad), 0x2100U, 0U, GuardGroup_OnDestroy));
    state->mapEntry = me;
    state->savedEntryX = me->x;
    state->id = id;
    state->region[0] = regionX;
    state->region[1] = regionY;
    state->spawnIndex = 0;
    state->aliveMask = 0;
    state->entryBytes[0] = me->x;
    state->entryBytes[1] = me->y;
    state->defeatedMask = me->params.signedParams[4];
    state->patrolLeftOffset = me->params.signedParams[0];
    state->patrolWidth = me->params.signedParams[2];

    MARK_PLACEMENT_SPAWNED(me);
}

void GuardGroup_TaskWaitMembersGone(void)
{
    GuardSquad *state = TASK_PAYLOAD(gRunningTask);

    if (state->aliveMask == 0) {
        state->mapEntry->params.rawParams[4] = state->defeatedMask;
        if (state->mapEntry->params.rawParams[4] < 7) {
            state->mapEntry->x = state->savedEntryX;
        }

        Tasks_Kill(gRunningTask);
        return;
    }
}

void GuardGroup_TaskSpawnMembers(void)
{
    GuardSquad *state = TASK_PAYLOAD(gRunningTask);
    u8 unusedBit;

    if (!BIT_EXTRACT(state->defeatedMask, state->spawnIndex)) {
        Guard_SpawnMember(state->entryBytes, state->region[0], state->region[1], state->savedEntryX, &state->aliveMask, state->spawnIndex);
        BIT_RAISE(state->aliveMask, state->spawnIndex);
    }

    if (++state->spawnIndex == 3) {
        gRunningTask->entryFn = GuardGroup_TaskWaitMembersGone;
    }
}

void GuardGroup_OnDestroy(TaskNode *t) { }
