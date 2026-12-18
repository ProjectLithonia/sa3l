#include "global.h"
#include "sprite.h"
#include "task.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/sa3/stage/stage.h"

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ s32 qWorldX;
    /* 0x10 */ s32 qWorldY;
    /* 0x14 */ s32 top;
    /* 0x18 */ s32 boundBottom;
    /* 0x1C */ s32 boundLeft;
    /* 0x20 */ s32 boundRight;
} DragZone; /* size: 0x24 */

void DragZone_TaskWatchPlayers(void);

void DragZone_TaskWatchPlayers(void)
{
    u8 playersInsideMask = 0;
    DragZone *ia = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = ia->base.placement;
    PlayerActor *p;
    u8 i;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = PLAYER_FROM_SLOT_B(i);

        if (p->identityBits.inputSource == 1 || p->identityBits.inputSource == 2 || p->identityBits.inputSource == 4) {
            if (!EntitiesManager_IsPlayerIntangible(p)) {
                if ((ia->boundLeft < p->qWorldX) && (ia->boundRight > p->qWorldX) && (ia->top < p->qWorldY) && (ia->boundBottom > p->qWorldY)) {
                    p->qSpeedGround = FIXED_24_8_SCALE_INT(p->qSpeedGround, 0.96875);
                    p->qSpeedAirX = FIXED_24_8_SCALE_INT(p->qSpeedAirX, 0.96875);
                    p->qSpeedAirY = FIXED_24_8_SCALE_INT(p->qSpeedAirY, 0.96875);
                    playersInsideMask |= (i + 1);
                }
            }
        }
    }

    if (playersInsideMask == 0) {
        s16 x, y;
        x = I(ia->qWorldX);
        y = I(ia->qWorldY);

        if (!EntitiesManager_IsWorldPosInRange(x, y)) {
            me->x = ia->base.meXAlt;
            Tasks_Kill(gRunningTask);
            return;
        }
    }
}

void DragZone_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    DragZone *ia;
    struct TaskNode *t = Tasks_Spawn(DragZone_TaskWatchPlayers, sizeof(DragZone), 0x2100, 0, NULL);
    s32 qWorldX;
    s32 qWorldY;
    ia = TASK_PAYLOAD(t);

    ia->base.regionX = regionX;
    ia->base.regionY = regionY;
    ia->base.placement = me;
    ia->base.meXAlt = me->x;
    ia->base.idAlt = id;

    qWorldX = Q(WORLD_FROM_REGION_TILE(me->x, regionX));
    ia->qWorldX = qWorldX;
    qWorldY = Q(WORLD_FROM_REGION_TILE(me->y, regionY));
    ia->qWorldY = qWorldY;

    ia->boundLeft = qWorldX + Q(me->params.signedParams[0]) * TILE_WIDTH;
    ia->boundRight = ia->boundLeft + Q(me->params.rawParams[2]) * TILE_WIDTH;

    ia->top = qWorldY + (Q(me->params.signedParams[1]) * TILE_WIDTH);
    ia->boundBottom = ia->top + (Q(me->params.rawParams[3]) * TILE_WIDTH);

    MARK_PLACEMENT_SPAWNED(me);
}
