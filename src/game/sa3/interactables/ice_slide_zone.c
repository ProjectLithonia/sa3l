#include "global.h"
#include "task.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/move_states.h"
#include "constants/songs.h"

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ s32 worldX;
    /* 0x10 */ s32 worldY;
    /* 0x14 */ u8 slidesLeft;
} IceSlideZone; /* size; 0x18 */

void IceSlideEntry_TaskWatchPlayers(void);
void IceSlideExit_TaskWatchPlayers(void);
void IceSlideEntry_OnDestroy(struct TaskNode *t);
void IceSlideExit_OnDestroy(struct TaskNode *t);

void IceSlideEntry_TaskWatchPlayers(void)
{
    IceSlideZone *ia = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = ia->base.placement;
    s32 worldX, worldY;
    s32 qLeft, qTop;
    s32 qRight, qBottom;
    s16 i;

    worldX = ia->worldX;
    worldY = ia->worldY;

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        me->x = ia->base.savedPlacementX;
        Tasks_Kill(gRunningTask);
        return;
    }

    qTop = Q(worldY) + Q(me->params.signedParams[1] * TILE_WIDTH);
    qBottom = qTop + Q(me->params.rawParams[3] * TILE_WIDTH);

    qLeft = Q(worldX) + Q(me->params.signedParams[0] * TILE_WIDTH);
    qRight = qLeft + Q(me->params.rawParams[2] * TILE_WIDTH);

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = PLAYER_FROM_SLOT_A(i);

        if ((p->identityBits.inputSource == 1) || (p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 4)) {
            if (!EntitiesManager_IsPlayerIntangible(p)) {
                if ((p->stateFn != PlayerGimmick_StateIceSlide) && !(p->moveState & MOVE_FLAG_IN_AIR))
                    if ((p->qWorldX > qLeft) && (p->qWorldX < qRight) && (p->qWorldY > qTop) && (p->qWorldY < qBottom)) {
                        if (ia->slidesLeft) {
                            PlayerState_AssignHandler(p, PlayerGimmick_EnterIceSlideLeft);
                        } else {
                            PlayerState_AssignHandler(p, PlayerGimmick_EnterIceSlideRight);
                        }
                    }
            }
        }
    }
}

void IceSlideExit_TaskWatchPlayers(void)
{
    IceSlideZone *ia = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = ia->base.placement;
    s32 worldX, worldY;
    s32 qLeft, qTop;
    s32 qRight, qBottom;
    s16 i;

    worldX = ia->worldX;
    worldY = ia->worldY;

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        me->x = ia->base.savedPlacementX;
        Tasks_Kill(gRunningTask);
        return;
    }

    qTop = Q(worldY) + Q(me->params.signedParams[1] * TILE_WIDTH);
    qBottom = qTop + Q(me->params.rawParams[3] * TILE_WIDTH);

    qLeft = Q(worldX) + Q(me->params.signedParams[0] * TILE_WIDTH);
    qRight = qLeft + Q(me->params.rawParams[2] * TILE_WIDTH);

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p;

        if (i == 0) {
            p = &gPlayers[gStageData.playerIndex];
        } else {
            p = &gPlayers[p->identityBits.partnerIndex];
        }

        if (!EntitiesManager_IsPlayerIntangible(p)) {
            if ((p->stateFn == PlayerGimmick_StateIceSlide) && (p->qWorldX > qLeft) && (p->qWorldX < qRight) && (p->qWorldY > qTop)
                && (p->qWorldY < qBottom)) {
                PlayerTag_AbortCharge(p);
                PlayerSfx_Stop(p, SFX_PANDA_CART);
                PlayerGimmick_LaunchFromIceSlide(p);
            }
        }
    }
}

void IceSlideEntry_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(IceSlideEntry_TaskWatchPlayers, sizeof(IceSlideZone), 0x2100, 0, IceSlideEntry_OnDestroy);

    IceSlideZone *ia = TASK_PAYLOAD(t);
    ia->base.regionX = regionX;
    ia->base.regionY = regionY;
    ia->base.placement = me;
    ia->base.savedPlacementX = me->x;
    ia->base.id = id;
    ia->worldX = WORLD_FROM_REGION_TILE(ia->base.savedPlacementX, ia->base.regionX);
    ia->worldY = WORLD_FROM_REGION_TILE(me->y, ia->base.regionY);

    // This differentiates
    // IceSlideEntry_Create from 128
    ia->slidesLeft = (me->params.rawParams[4] & 0x1);

    MARK_PLACEMENT_SPAWNED(me);
}

void IceSlideExit_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(IceSlideExit_TaskWatchPlayers, sizeof(IceSlideZone), 0x2100, 0, IceSlideExit_OnDestroy);

    IceSlideZone *ia = TASK_PAYLOAD(t);
    ia->base.regionX = regionX;
    ia->base.regionY = regionY;
    ia->base.placement = me;
    ia->base.savedPlacementX = me->x;
    ia->base.id = id;
    ia->worldX = WORLD_FROM_REGION_TILE(ia->base.savedPlacementX, ia->base.regionX);
    ia->worldY = WORLD_FROM_REGION_TILE(me->y, ia->base.regionY);
    MARK_PLACEMENT_SPAWNED(me);
}

void IceSlideEntry_OnDestroy(struct TaskNode *t) { }

void IceSlideExit_OnDestroy(struct TaskNode *t) { }