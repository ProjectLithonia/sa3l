#include "global.h"
#include "sprite.h"
#include "task.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/sa3/stage/stage.h"

#include "constants/move_states.h"

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ s16 worldX;
    /* 0x0E */ s16 worldY;
    /* 0x10 */ s16 edgeLeft;
    /* 0x12 */ s16 top;
    /* 0x14 */ s16 edgeRight;
    /* 0x16 */ s16 edgeBottom;
    /* 0x18 */ u8 isCounterClockwise;
} WheelZone; /* size: 0x1C */

void WheelZone_TaskSteerPlayers(void);
void WheelZone_OnDestroy(struct TaskNode *t);

void WheelZone_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(WheelZone_TaskSteerPlayers, sizeof(WheelZone), 0x2100, 0, WheelZone_OnDestroy);
    WheelZone *ia = TASK_PAYLOAD(t);

    ia->base.regionX = regionX;
    ia->base.regionY = regionY;
    ia->base.placement = me;
    ia->base.savedPlacementX = me->x;
    ia->base.id = id;
    ia->worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    ia->worldY = WORLD_FROM_REGION_TILE(me->y, regionY);
    ia->edgeLeft = ia->worldX + (me->params.signedParams[0] * TILE_WIDTH);
    ia->edgeRight = ia->edgeLeft + (me->params.rawParams[2] * TILE_WIDTH);
    ia->top = ia->worldY + (me->params.signedParams[1] * TILE_WIDTH);
    ia->edgeBottom = ia->top + (me->params.rawParams[3] * TILE_WIDTH);

    ia->isCounterClockwise = (me->params.rawParams[4] & 0x1);

    MARK_PLACEMENT_SPAWNED(me);
}

void WheelZone_TaskSteerPlayers(void)
{
    WheelZone *ia = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = ia->base.placement;
    s16 i;
    u8 probeAngle;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = PLAYER_FROM_SLOT_A(i);

        if (p->identityBits.inputSource == 1 || p->identityBits.inputSource == 2 || p->identityBits.inputSource == 4) {
            if (!EntitiesManager_IsPlayerIntangible(p) && (p->stateFn != PlayerMp_StateTeleportAwaitSync) && (p->stateFn != PlayerMp_StateTeleportCountdown)) {
                s8 halfWidth;
                s16 halfHeight;
                s16 worldX, worldY;
                s32 qSpeedY;

                worldX = I(p->qWorldX);
                worldY = I(p->qWorldY);

                halfWidth = p->spriteOffsetX;
                halfHeight = p->spriteOffsetY;
                if (((ia->edgeLeft <= (worldX + halfWidth)) && (ia->edgeRight >= (worldX - halfWidth)))
                    && ((ia->top <= (worldY + halfHeight)) && (ia->edgeBottom >= (worldY - halfHeight)))) {
                    s32 res;
                    bool32 collided = 0;

                    if ((p->moveState & MOVE_FLAG_IN_AIR) || ((p->stateFn != PlayerGimmick_StateWheelClockwise) && (p->stateFn != PlayerGimmick_StateWheelCounterClockwise))) {
                        if (p->qSpeedAirX <= 0) {
                            res = Player_ProbeTerrainRaw(0, p, &probeAngle, NULL);
                            if (res < 8) {
                                collided = TRUE;
                                p->qWorldX -= res;
                                p->rotation = probeAngle;
                            }
                        }

                        if (!collided && (p->qSpeedAirX >= 0)) {
                            res = Player_ProbeTerrainRaw(1, p, &probeAngle, NULL);
                            if (res < 8) {
                                collided = TRUE;
                                p->qWorldX += res;
                                p->rotation = probeAngle;
                            }
                        }

                        qSpeedY = p->qSpeedAirY;
                        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                            qSpeedY = -qSpeedY;
                        }

                        if ((!collided) && (qSpeedY <= 0)) {
                            res = Player_ProbeTerrainRaw(2, p, &probeAngle, NULL);
                            if (res < 8) {
                                collided = TRUE;
                                p->qWorldY -= res;
                                p->rotation = probeAngle;
                            }
                        }

                        if ((!collided) && (qSpeedY >= 0)) {
                            res = Player_ProbeTerrainRaw(3, p, &probeAngle, NULL);
                            if (res < 8) {
                                collided = TRUE;
                                p->qWorldY += res;
                                p->rotation = probeAngle;
                            }
                        }
#ifndef NON_MATCHING
                        asm("" : "=r"(collided) : "r"(collided));
#endif

                        if (collided) {
                            p->moveState &= ~MOVE_FLAG_IN_AIR;

                            if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                                p->rotation = (-(p->rotation + 0x80) & ~0x1);
                            }

                            PlayerTag_AbortCharge(p);
                            p->qAnchorX = Q(ia->worldX);
                            p->qAnchorY = Q(ia->worldY);

                            if (ia->isCounterClockwise != 0) {
                                PlayerState_AssignHandler(p, PlayerGimmick_MountWheelCounterClockwise);
                            } else {
                                PlayerState_AssignHandler(p, PlayerGimmick_MountWheelClockwise);
                            }
                        }
                    }
                }
            }
        }
    }

    if (!EntitiesManager_IsWorldPosInRange(ia->worldX, ia->worldY)) {
        me->x = ia->base.savedPlacementX;
        Tasks_Kill(gRunningTask);
        return;
    }
}

void WheelZone_OnDestroy(struct TaskNode *t) { }
