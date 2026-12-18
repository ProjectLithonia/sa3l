#include "global.h"
#include "core.h"
#include "trig.h"
#include "sprite.h"
#include "malloc_vram.h"
#include "game/game_over.h"
#include "game/shared/entities_manager.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/shared/stage/terrain_collision.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"
#include "constants/zones.h"

typedef struct {
    s32 qOffsetX;
    s32 qOffsetY;
    s32 qSpeedX;
    s32 qSpeedY;
} IceSpikeShardMotion;

typedef struct {
    /* 0x00 */ EntitySpawnRefIceSpike base;
    /* 0x1C */ PlayerActor *trackedPlayers[SOLO_TEAM_SIZE];
    /* 0x24 */ SpriteInstance s;
    /* 0x4C */ HitboxSlot reserved;
    /* 0x54 */ s32 qShardPosA[14];
    /* 0x8C */ u32 qShardPosB[14];
    /* 0xC4 */ u16 shardSpeedA[14];
    /* 0xC4 */ u16 shardSpeedB[14];
    /* 0xFC */ SpriteInstance shardSprites[3];
} IceSpikeEntity; /* 0x174 */

// const u16 kIceSpikeTileOffsets[3] = {64, 32, 32};
extern const u16 kIceSpikeTileOffsets[3];
extern const IceSpikeShardMotion kIceSpikeShardParams[28];
extern u8 kIceSpikeShardSpriteIndices[0x1C];

void IceSpike_TaskHang(void);
void IceSpike_TaskFall(void);
void IceSpike_TaskShatter(void);
void IceSpike_StartShatter(IceSpikeEntity *spike);
void IceSpike_SplitShards(IceSpikeEntity *spike);
void IceSpike_StepShards(IceSpikeEntity *spike);
void IceSpike_DisplayShards(IceSpikeEntity *spike);
void IceSpike_DisplayBody(IceSpikeEntity *spike);
void IceSpike_OnDestroy(struct TaskNode *t);

void IceSpike_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    u16 arr[3];
    struct TaskNode *t;
    IceSpikeEntity *spike;
    SpriteInstance *s;
    void *tiles;
    u8 i;

    memcpy(arr, kIceSpikeTileOffsets, sizeof(arr));

    t = Tasks_Spawn(IceSpike_TaskHang, sizeof(IceSpikeEntity), 0x2100, 0, IceSpike_OnDestroy);
    spike = TASK_PAYLOAD(t);

    spike->base.regionX = regionX;
    spike->base.regionY = regionY;
    spike->base.placement = me;
    spike->base.savedPlacementX = me->x;
    spike->base.id = id;

    spike->base.qWorldX = Q(WORLD_FROM_REGION_TILE(me->x, regionX));
    spike->base.qWorldY = Q(WORLD_FROM_REGION_TILE(me->y, regionY));
    spike->base.qVelY = 0;

    spike->trackedPlayers[PLAYER_SLOT_A] = &gPlayers[gStageData.playerIndex];
    spike->trackedPlayers[PLAYER_SLOT_B] = &gPlayers[spike->trackedPlayers[PLAYER_SLOT_A]->identityBits.partnerIndex];

    spike->base.playersOnTopMask = 0;
    spike->base.layer = 1;
    spike->base.shatterTimer = 80;
    spike->base.shardCount = 7;
    spike->base.stepsPerFrame = 2;

    tiles = ANIM_VRAM_RESERVE(ANIMATION_ICE_SPIKE);

    s = &spike->s;
    s->tiles = tiles;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->animId = ANIMATION_ICE_SPIKE;
    s->variant = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->x = 0;
    s->y = 0;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
    SpriteAnim_Step(s);

    for (i = 0; i < (s32)ARRAY_COUNT(spike->shardSprites); i++) {
        s = &spike->shardSprites[i];
        s->tiles = tiles;
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
        s->animId = ANIMATION_ICE_SPIKE;
        s->variant = 1 + i;
        s->qFrameTimer = 0;
        s->lastVariantId = -1;
        s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
        s->paletteSlot = 0;
        s->x = 0;
        s->y = 0;
        s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);

        tiles += arr[i];
    }

    MARK_PLACEMENT_SPAWNED(me);
}

void IceSpike_TaskHang(void)
{
    IceSpikeEntity *spike = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = spike->base.placement;
    SpriteInstance *s = &spike->s;
    s16 worldX, worldY;
    u16 nearFlags[SOLO_TEAM_SIZE];
    u8 onTopThisFrame;
    u8 i;

    worldX = I(spike->base.qWorldX);
    worldY = I(spike->base.qWorldY);

    onTopThisFrame = 0;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = spike->trackedPlayers[i];

        if ((p->identityBits.inputSource == 1) || (p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 4)) {
            if (!EntitiesManager_IsPlayerIntangible(p)) {
                u32 res = Player_CollideSolidSprite(s, worldX, worldY, p, 0);

                if (res & 0x10000) {
                    p->qWorldY += Q_8_8(res + 1);
                    BIT_RAISE(onTopThisFrame, i);
                } else if (!EntitiesManager_IsPlayerOutOfLocalPlay(p)) {
                    Player_HurtOnSpriteHitbox(s, worldX, worldY, 1, p);
                }
            }
        }
    }

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = spike->trackedPlayers[i];
        u16 isInCone;

        nearFlags[i] = Sprite_CalcVectorAngle(I(p->qWorldY - spike->base.qWorldY), I(p->qWorldX - spike->base.qWorldX));

        isInCone = 0;
        if ((u16)(nearFlags[i] - 0x81) < 0xFF) {
            isInCone = 1;
        }

        nearFlags[i] = isInCone;

        if (isInCone) {
            s32 lenX, lenY, c2;
            PlayerActor *p2 = spike->trackedPlayers[i];

            { // Is this a macro? GetVectorLength or something?
                lenX = (ABS(I(p2->qWorldX - spike->base.qWorldX)));
                lenX = SQUARED(lenX);
                lenY = (ABS(I(p2->qWorldY - spike->base.qWorldY)));
                lenY = SQUARED(lenY);
                lenX += lenY;
            }

            if (lenX > 0x2710) {
                nearFlags[i] = 0;
            }
        }
    }

    if (((spike->base.playersOnTopMask != 0) && (onTopThisFrame == 0)) || (nearFlags[PLAYER_SLOT_A] != 0) || (nearFlags[PLAYER_SLOT_B] != 0)) {
        gRunningTask->entryFn = IceSpike_TaskFall;
    }

    if (!EntitiesManager_IsWorldOrScreenPtActive(worldX, worldY, worldX - gCameraState.x, worldY - gCameraState.y)) {
        MARK_PLACEMENT_PENDING(me, spike->base.savedPlacementX);

        Tasks_Kill(gRunningTask);
        return;
    } else {
        spike->base.playersOnTopMask = onTopThisFrame;
        IceSpike_DisplayBody(spike);
    }
}

void IceSpike_TaskFall(void)
{
    IceSpikeEntity *spike = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = spike->base.placement;
    SpriteInstance *s = &spike->s;
    PlayerActor *p;
    s16 worldX, worldY;
    s32 res;
    u8 i;

    worldX = I(spike->base.qWorldX);
    worldY = I(spike->base.qWorldY);

    spike->base.qVelY += 0x20;
    spike->base.qWorldY += spike->base.qVelY;

    s->x = worldX - gCameraState.x;
    s->y = worldY - gCameraState.y;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = spike->trackedPlayers[i];

        if (!EntitiesManager_IsPlayerOutOfLocalPlay(p)) {
            s32 res;
            if ((p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s)) {
                p->qWorldY += spike->base.qVelY;
            }

            res = Player_CollideSolidSprite(s, worldX, worldY, p, 0);

            if (res & 0x10000) {
                p->qWorldY += Q_8_8(res + 1);
            } else {
                Player_HurtOnSpriteHitbox(s, worldX, worldY, 1, p);
            }
        }
    }

    res = Terrain_ScanSurfaceDistance(worldY + 6, worldX, spike->base.layer, +8, NULL, Terrain_ProbeTileAngleAlongY);

    if (res < 0) {
        spike->base.qWorldY += Q_8_8(res);
        gRunningTask->entryFn = IceSpike_TaskShatter;

        IceSpike_StartShatter(spike);
        IceSpike_TaskShatter();

        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            p = spike->trackedPlayers[i];

            if (!EntitiesManager_IsPlayerIntangible(p)) {
                if ((p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s)) {
                    PlayerCollision_DetachFromSprite(s, p);

                    Player_EnterCurledBounce(p);

                    p->qSpeedAirY -= Q(3);
                }
            }
        }
    } else {
        if (!EntitiesManager_IsWorldOrScreenPtActive(worldX, worldY, s->x, s->y)) {
            MARK_PLACEMENT_PENDING(me, spike->base.savedPlacementX);
            Tasks_Kill(gRunningTask);
            return;
        }

        IceSpike_DisplayBody(spike);
    }
}

void IceSpike_TaskShatter(void)
{
    IceSpikeEntity *spike = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = spike->base.placement;
    u8 i;

    spike->base.shatterTimer -= spike->base.stepsPerFrame;

    if (spike->base.shatterTimer == 0) {
        MARK_PLACEMENT_PENDING(me, spike->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    }

    for (i = 0; i < spike->base.stepsPerFrame; i++) {
        IceSpike_StepShards(spike);
    }

    if ((spike->base.shatterTimer >= 30) || ((spike->base.shatterTimer & 0x2) == 0)) {
        IceSpike_DisplayShards(spike);
    }
}

void IceSpike_StartShatter(IceSpikeEntity *spike)
{
    IceSpikeShardMotion arr[28];
    s32 qWorldX, qWorldY;
    s32 *ptr32;
    u16 *ptr16;
    u8 i;

    qWorldX = spike->base.qWorldX;
    qWorldY = spike->base.qWorldY;

    ptr32 = &spike->qShardPosA[0];
    ptr16 = &spike->shardSpeedA[0];

    memcpy(arr, kIceSpikeShardParams, sizeof(arr));

    {
        s16 time = gStageData.timer * 16;

        for (i = 0; i < spike->base.shardCount; i++, time += 0x40) {
            *ptr32++ = qWorldX + arr[i].qOffsetX;
            *ptr16++ = arr[i].qSpeedX >> 1;
            *ptr32++ = qWorldY + arr[i].qOffsetY;
            *ptr16++ = arr[i].qSpeedY + (time & 0xFF);
        }
    }

    spike->base.stepsPerFrame = 2;

    StageAudio_PlaySong(SFX_ICE_SPIKE);
}

void IceSpike_SplitShards(IceSpikeEntity *spike)
{
    IceSpikeShardMotion arr[28];
    s32 *ptr32_a;
    s32 *ptr32_b;
    u16 *ptr16_a;
    u16 *ptr16_b;
    u8 i;

    ptr32_a = &spike->qShardPosA[0];
    ptr16_a = &spike->shardSpeedA[0];
    ptr32_b = (s32 *)&spike->qShardPosB[0];
    ptr16_b = &spike->shardSpeedB[0];

    memcpy(arr, kIceSpikeShardParams, sizeof(arr));

    {
        s16 time = gStageData.timer * 16;

        for (i = 0; i < 7; i++, time += 0x40) {
            *ptr16_a++ = (arr[i].qSpeedX >> 1) + (time & 0xFF);
            *ptr16_a++ = arr[i].qSpeedY + (time & 0xFF);
        }

        for (; i < spike->base.shardCount; i++, time += 0x40) {
            *ptr32_b++ = *ptr32_a++;
            *ptr16_b++ = (arr[i].qSpeedX >> 1) + (time & 0xFF);

            *ptr32_b++ = *ptr32_a++;
            *ptr16_b++ = arr[i].qSpeedY + (time & 0xFF);
        }
    }

    spike->base.stepsPerFrame = 1;
}

void IceSpike_StepShards(IceSpikeEntity *spike)
{
    s32 *ptr32 = &spike->qShardPosA[0];
    s16 *ptr16 = (s16 *)&spike->shardSpeedA[0];
    s32 unusedSlot;
    s16 speedScale;
    s32 v;
    u8 i;

    if (spike->base.shatterTimer >= 16) {
        speedScale = spike->base.shatterTimer - 16;

        if ((speedScale == 0) && (spike->base.shardCount != 14)) {
            spike->base.shardCount = 14;
            spike->base.shatterTimer = 80;
            IceSpike_SplitShards(spike);
        }

        speedScale = 64 - (COS_AS_Q8(speedScale * 4) >> 2);
        speedScale = 64 - (COS_AS_Q8(speedScale * 4) >> 2);
        speedScale = 64 - (COS_AS_Q8(speedScale * 4) >> 2);
        speedScale = 96 - ((COS(speedScale * 4) * 3) >> 9);

        if (speedScale < 10)
            speedScale = 10;

        for (i = 0; i < spike->base.shardCount; i++) {
            ptr16[1] += 0x10;

            *ptr32++ += ((*ptr16++) * speedScale) >> 5;
            *ptr32++ += ((*ptr16++) * speedScale) >> 5;
        }
    } else {
        for (i = 0; i < spike->base.shardCount; i++) {
            ptr16[1] += 0x10;

            *ptr32++ += *ptr16++;
            *ptr32++ += *ptr16++;
        }
    }
}

void IceSpike_DisplayShards(IceSpikeEntity *spike)
{
    s32 *ptr32 = &spike->qShardPosA[0];
    SpriteInstance *s;
    u8 arr[28];
    u32 spriteIndexBias;
    u8 i;

    memcpy(arr, kIceSpikeShardSpriteIndices, sizeof(arr));

    spriteIndexBias = 0;

    if (spike->base.shardCount == 14) {
        spriteIndexBias = 1;
    }

    for (i = 0; i < (s32)ARRAY_COUNT(spike->shardSprites); i++) {
        s = &spike->shardSprites[i];
        SpriteAnim_Step(s);
    }

    for (i = 0; i < spike->base.shardCount; i++) {
        SpriteInstance *s = &spike->shardSprites[arr[i] + spriteIndexBias];

        s->x = I(*ptr32++) - gCameraState.x;
        s->y = I(*ptr32++) - gCameraState.y;
        SpriteDraw_Emit(s);
    }
}

void IceSpike_DisplayBody(IceSpikeEntity *spike)
{
    SpriteInstance *s = &spike->s;
    s->x = I(spike->base.qWorldX) - gCameraState.x;
    s->y = I(spike->base.qWorldY) - gCameraState.y;

    if (spike->base.playersOnTopMask != 0) {
        SpriteAnim_Step(s);
    }

    SpriteDraw_Emit(s);
}

void IceSpike_OnDestroy(struct TaskNode *t)
{
    IceSpikeEntity *spike = TASK_PAYLOAD(t);
    VramHeap_Release(spike->s.tiles);
}