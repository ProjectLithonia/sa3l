#include "global.h"
#include "task.h"
#include "trig.h"
#include "game/game_over.h"
#include "game/shared/entities_manager.h"
#include "malloc_vram.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"

#define BRIDGE_PLANK_LIMIT 16

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ s32 qWorldX;
    /* 0x10 */ s32 qWorldY;

    /* 0x14 */ s16 boundLeft;
    /* 0x16 */ s16 top;
    /* 0x18 */ s16 boundRight;
    /* 0x1A */ s16 boundBottom;
    /* 0x1C */ s32 qCenterX;
    /* 0x20 */ s16 halfSpan;
    /* 0x22 */ s16 sagAmplitude;
    /* 0x24 */ u16 segmentAngleStep;
    /* 0x26 */ u8 pad26[0x2];
    /* 0x28 */ s32 segmentSag[BRIDGE_PLANK_LIMIT];
    /* 0x68 */ u16 plankCount;
    /* 0x6C */ s32 qSagWeight;
    /* 0x70 */ s32 qDrawSagWeight;
    /* 0x74 */ PlayerActor *riders[SOLO_TEAM_SIZE];
    /* 0x7C */ PlayerActor *centerPlayer;
    /* 0x80 */ SpriteInstance s;
} SunsetBridgeEntity; /* 0xA8 */

void SunsetBridge_TaskSag(void);
void SunsetBridge_DisplaySegments(SunsetBridgeEntity *bridge);
void SunsetBridge_ComputeSagProfile(SunsetBridgeEntity *bridge);
void SunsetBridge_PlacePlayer(SunsetBridgeEntity *bridge, PlayerActor *p);
void SunsetBridge_OnDestroy(struct TaskNode *);

void SunsetBridge_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(SunsetBridge_TaskSag, sizeof(SunsetBridgeEntity), 0x2100, 0, SunsetBridge_OnDestroy);
    SunsetBridgeEntity *bridge = TASK_PAYLOAD(t);
    SpriteInstance *s = &bridge->s;
    s32 worldX, worldY;
    s32 top, bottom, left, right;
    s32 width;

    bridge->base.regionX = regionX;
    bridge->base.regionY = regionY;
    bridge->base.placement = me;
    bridge->base.meXAlt = me->x;
    bridge->base.idAlt = id;

    worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    bridge->qWorldX = worldX;
    worldY = WORLD_FROM_REGION_TILE(me->y, regionY);
    bridge->qWorldY = worldY;

    bridge->riders[0] = &gPlayers[gStageData.playerIndex];
    bridge->riders[1] = &gPlayers[bridge->riders[0]->identityBits.partnerIndex];

    bridge->top = worldY + me->params.signedParams[1] * TILE_WIDTH;
    bridge->boundBottom = bridge->top + me->params.rawParams[3] * TILE_WIDTH;
    bridge->boundLeft = worldX + me->params.signedParams[0] * TILE_WIDTH;
    bridge->boundRight = bridge->boundLeft + me->params.rawParams[2] * TILE_WIDTH;

    bridge->qWorldX = Q(bridge->qWorldX);
    bridge->qWorldY = Q(bridge->qWorldY);
    bridge->qSagWeight = 0x20;
    bridge->qDrawSagWeight = 0x20;

    // Without setting the variable, the multiplication gets partly optimized out by the compiler
    width = (me->params.rawParams[2] * TILE_WIDTH);
    bridge->plankCount = width / ANIMATION_SUNSET_BRIDGE_WIDTH;

    if (bridge->plankCount > BRIDGE_PLANK_LIMIT) {
        bridge->plankCount = BRIDGE_PLANK_LIMIT;
    }
    // _08044D2A

    bridge->halfSpan = me->params.rawParams[2] * (TILE_WIDTH / 2);
    bridge->qCenterX = Q(bridge->boundLeft + bridge->boundRight) / 2;
    bridge->sagAmplitude = me->params.rawParams[3] * TILE_WIDTH;

    if (bridge->plankCount > 1)
        bridge->segmentAngleStep = (Q(2) / (bridge->plankCount - 1));
    else
        bridge->segmentAngleStep = Q(2);

    SunsetBridge_ComputeSagProfile(bridge);

    MARK_PLACEMENT_SPAWNED(me);

    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_SUNSET_BRIDGE);
#ifndef NON_MATCHING
    // TODO: Fake-match (prevent agbcc from hoisting 0 into r4 across VramHeap_Acquire)
    {
        register u32 z2 asm("r2") = 0;
        register u32 z1 asm("r1") = 0;
        u16 oam;
        asm("" : "+r"(z2), "+r"(z1));
        oam = SPRITE_OAM_ORDER_BITS(24);
        s->oamOrderBits = oam;
        s->animId = ANIMATION_SUNSET_BRIDGE;
        s->variant = z2;
        s->qFrameTimer = z1;
        s->lastVariantId = -1;
        s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
        s->paletteSlot = z2;
        s->x = z1;
        s->y = z1;
        s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
        SpriteAnim_Step(s);
    }
#else
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->animId = ANIMATION_SUNSET_BRIDGE;
    s->variant = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->x = 0;
    s->y = 0;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
    SpriteAnim_Step(s);
#endif
}

void SunsetBridge_TaskSag(void)
{
    volatile u32 unused;
    SunsetBridgeEntity *bridge = TASK_PAYLOAD(gRunningTask);
    EntitySpawnRef *base = &bridge->base;
    EntityPlacement *me = base->placement;
    SpriteInstance *s = &bridge->s;

#ifndef NON_MATCHING
    // TODO: Fake-match (swap declaration order and shift GCSE hash bucket for stack slot order)
    s16 worldY, worldX;
    u16 numSegments;
    s32 _d0, _d1, _d2, _d3, _d4, _d5, _d6, _d7, _d8, _d9, _d10, _d11;
    s32 _d12, _d13, _d14, _d15, _d16, _d17, _d18, _d19, _d20, _d21, _d22, _d23;
#else
    s16 worldX, worldY;
    u16 numSegments;
#endif
    u8 i;

    worldX = I(bridge->qWorldX);
    worldY = I(bridge->qWorldY);

    numSegments = bridge->plankCount;
    bridge->centerPlayer = NULL;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        // _08044E18
        PlayerActor *p = bridge->riders[i];

        bool32 someBool = FALSE;
        s16 segmentX;
        u8 j = 0;
        segmentX = bridge->boundLeft + (ANIMATION_SUNSET_BRIDGE_WIDTH / 2);
        for (; j < numSegments; j++) {
            // _08044E3A
            s32 segmentY = Q(bridge->segmentSag[j] * bridge->qDrawSagWeight);

            if (Player_HitboxOverlapsSprite(s, segmentX, worldY + (segmentY >> 16), 0, p, 0) && p->qSpeedAirY >= Q(0)) {
                // _mid_section
                p->moveState |= MOVE_FLAG_ON_ENTITY;
                p->moveState &= ~MOVE_FLAG_IN_AIR;
                p->touchedSprite = s;

                SunsetBridge_PlacePlayer(bridge, p);

                someBool = TRUE;

                if (bridge->centerPlayer == NULL) {
                    bridge->centerPlayer = p;
                }

                break;
            }

            segmentX += ANIMATION_SUNSET_BRIDGE_WIDTH;
        }
        // _08044EB8

        if (!someBool && (p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s)) {
            p->moveState &= ~MOVE_FLAG_ON_ENTITY;
            p->touchedSprite = NULL;
        }
    }
    // __08044EE2

    if (!EntitiesManager_IsWorldOrScreenPtActive(worldX, worldY, worldX - gCameraState.x, worldY - gCameraState.y)) {
        PlayerActor *p;
        s16 i;
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            p = PLAYER_FROM_SLOT_B(i);

            PlayerCollision_DetachFromSprite(s, p);
        }

        MARK_PLACEMENT_PENDING(me, bridge->base.meXAlt);
        Tasks_Kill(gRunningTask);
        return;
    } else {
        SunsetBridge_DisplaySegments(bridge);
    }
}

void SunsetBridge_DisplaySegments(SunsetBridgeEntity *bridge)
{
    SpriteInstance *s = &bridge->s;
    PlayerActor *playerUnk = bridge->centerPlayer;
    s32 numSegments = bridge->plankCount;
    s32 segmentX;
    s32 qSagTarget;
    u8 i;

    s16 screenY = I(bridge->qWorldY) - gCameraState.y + 19;

    if (playerUnk != NULL) {
        qSagTarget = ABS(playerUnk->qWorldX - bridge->qCenterX);
        qSagTarget = qSagTarget / bridge->halfSpan;
        qSagTarget = Q(1) - qSagTarget;

        CLAMP_IN_PLACE_ELSEIF(qSagTarget, Q(0), Q(1));
    } else {
        qSagTarget = 0;
    }

    bridge->qDrawSagWeight = bridge->qSagWeight;

    if (qSagTarget < bridge->qDrawSagWeight) {
        if (bridge->centerPlayer != NULL) {
            bridge->qSagWeight = qSagTarget;
        } else {
            bridge->qSagWeight = bridge->qDrawSagWeight - 4;
        }
    } else if (qSagTarget > bridge->qDrawSagWeight) {
        bridge->qSagWeight = bridge->qDrawSagWeight + 4;
    }

    qSagTarget = bridge->qDrawSagWeight;
    CLAMP_IN_PLACE_ELSEIF(qSagTarget, Q(0.125), Q(1));

    segmentX = bridge->boundLeft + (ANIMATION_SUNSET_BRIDGE_WIDTH / 2);
    for (i = 0; i < numSegments; i++) {
        s->x = segmentX - gCameraState.x;
        s->y = screenY + I(qSagTarget * bridge->segmentSag[i]);
        SpriteDraw_Emit(s);

        segmentX += ANIMATION_SUNSET_BRIDGE_WIDTH;
    }
}

void SunsetBridge_ComputeSagProfile(SunsetBridgeEntity *bridge)
{
    s32 numSegments = bridge->plankCount;
#ifndef NON_MATCHING
    // TODO: Fake-match
    register s32 angle asm("r1") = 0;
#else
    s32 angle = 0;
#endif
    u8 i;

    for (i = 0; i < numSegments;) {
        bridge->segmentSag[i] = (SIN(angle = (s16)angle) * bridge->sagAmplitude) >> 14;
        i++;
        angle = (u16)(angle + bridge->segmentAngleStep);
    }

    // Set remaining segments' y positions to 0
    for (; i < BRIDGE_PLANK_LIMIT; i++) {
        bridge->segmentSag[i] = 0;
    }
}

void SunsetBridge_PlacePlayer(SunsetBridgeEntity *bridge, PlayerActor *p)
{
    s32 fullWidth = bridge->halfSpan * 2;
    s32 x = I(p->qWorldX) - bridge->boundLeft;
    s16 sinVal;
    s32 v;
    s32 y;

    if (x < 0)
        x = 0;

    sinVal = Q(x * 2) / fullWidth;
    v = (SIN(sinVal) * bridge->sagAmplitude) >> 6;
    y = bridge->qWorldY + I(v * bridge->qSagWeight);
    p->qWorldY = y - Q(p->spriteOffsetY);
}

void SunsetBridge_OnDestroy(struct TaskNode *t)
{
    SunsetBridgeEntity *bridge = TASK_PAYLOAD(t);
    VramHeap_Release(bridge->s.tiles);
}