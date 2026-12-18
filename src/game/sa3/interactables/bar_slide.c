#include "global.h"
#include "sprite.h"
#include "task.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/sa3/stage/stage.h"

#include "constants/songs.h"

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ s16 worldX;
    /* 0x0E */ s16 worldY;
    /* 0x10 */ u8 slidesRight;
    /* 0x11 */ u8 lastSide[SOLO_TEAM_SIZE];
} BarSlide; /* size: 0x10 */

void BarSlide_TaskCarryPlayers(void);
void BarSlide_OnDestroy(struct TaskNode *);

void BarSlide_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(BarSlide_TaskCarryPlayers, sizeof(BarSlide), 0x2100, 0, BarSlide_OnDestroy);
    BarSlide *ia = TASK_PAYLOAD(t);

    ia->base.regionX = regionX;
    ia->base.regionY = regionY;
    ia->base.placement = me;
    ia->base.savedPlacementX = me->x;
    ia->base.id = id;
    ia->worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    ia->worldY = WORLD_FROM_REGION_TILE(me->y, regionY);
    ia->slidesRight = me->params.rawParams[4] & 0x1;
    ia->lastSide[0] = 0;
    ia->lastSide[1] = 0;

    MARK_PLACEMENT_SPAWNED(me);
}

void BarSlide_TaskCarryPlayers(void)
{
    PlayerActor *p;
    s16 left, top, right, bottom, middle;
    s32 qWorldX, qWorldY;
    s16 worldX, worldY;
    s16 i;
    BarSlide *ia = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = ia->base.placement;

    s32 top0 = me->params.signedParams[1] * TILE_WIDTH;
    s32 left0;
    qWorldY = ia->worldY;
    top = qWorldY + top0;
    bottom = top + me->params.rawParams[3] * TILE_WIDTH;

    left0 = me->params.signedParams[0] << 3;
    qWorldX = ia->worldX;
    left = qWorldX + left0;
    right = left + me->params.rawParams[2] * TILE_WIDTH;
    middle = top + me->params.rawParams[3] * (TILE_WIDTH / 2) + 4;

    if (!EntitiesManager_IsWorldPosInRange(qWorldX, qWorldY)) {
        me->x = ia->base.savedPlacementX;
        Tasks_Kill(gRunningTask);
        return;
    }

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = PLAYER_FROM_SLOT_A(i);

        if (p->identityBits.inputSource == 1 || p->identityBits.inputSource == 2 || p->identityBits.inputSource == 4) {
            if (EntitiesManager_IsPlayerIntangible(p)) {
                PlayerSfx_Stop(p, SFX_BAR_SLIDE);
            } else if ((p->stateFn != PlayerMp_StateTeleportAwaitSync) && (p->stateFn != PlayerMp_StateTeleportCountdown)) {
                worldX = I(p->qWorldX);
                worldY = I(p->qWorldY);

                if ((worldX > left) && (worldX < right) && (worldY > top) && (worldY < bottom)) {
                    if (((middle - 4) <= worldY) && ((middle + 4) >= worldY)) {
                        if ((p->stateFn != PlayerGimmick_StateBarSpinSlideRight) && (p->stateFn != PlayerGimmick_StateBarSpinSlideLeft)) {
                            PlayerTag_AbortCharge(p);

                            p->qWorldY = Q(middle);
                            ia->lastSide[i] = 0;

                            if (ia->slidesRight == 0) {
                                p->qSpeedAirX = -Q(1.5);
                                PlayerState_AssignHandler(p, PlayerGimmick_StartBarSpinSlideLeft);
                            } else {
                                p->qSpeedAirX = +Q(1.5);
                                PlayerState_AssignHandler(p, PlayerGimmick_StartBarSpinSlideRight);
                            }
                        }
                    } else {
                        s32 newSide = (middle > worldY) ? 0x1 : 0x2;
                        s32 newSideCopy = newSide;

                        if ((ia->lastSide[i] != 0) && (ia->lastSide[i] != newSide)) {
                            p->qWorldY = Q(middle);
                            ia->lastSide[i] = 0;

                            if (ia->slidesRight != 0) {
                                p->qSpeedAirX = +Q(1.5);
                                PlayerState_AssignHandler(p, PlayerGimmick_StartBarSpinSlideRight);
                            } else {
                                p->qSpeedAirX = -Q(1.5);
                                PlayerState_AssignHandler(p, PlayerGimmick_StartBarSpinSlideLeft);
                            }
                        } else {
                            ia->lastSide[i] = newSideCopy;
                        }
                    }
                } else {
                    ia->lastSide[i] = 0;
                }
            }
        }
    }
}

void BarSlide_OnDestroy(struct TaskNode *t) { }
