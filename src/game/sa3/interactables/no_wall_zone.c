#include "sprite.h"
#include "task.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/sa3/stage/stage.h"

#include "constants/move_states.h"

void NoWallZone_TaskApplyToPlayers(void);
void NoWallZone_OnDestroy(struct TaskNode *);

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ u8 charStateHighBit;
    /* 0x0D */ u8 charStateOther;
} NoWallZone;

void NoWallZone_TaskApplyToPlayers(void)
{
    NoWallZone *ia = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = ia->base.placement;
    s16 worldX, worldY;
    s32 regionX, regionY;
    u8 meX;
    s16 i;
    PlayerActor *p;

    meX = ia->base.savedPlacementX;
    regionX = ia->base.regionX;
    regionY = ia->base.regionY;

    worldX = WORLD_FROM_REGION_TILE(meX, regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, regionY);

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        me->x = ia->base.savedPlacementX;
        Tasks_Kill(gRunningTask);
        return;
    }

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        if ((ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) || (i == 0)) {
            p = PLAYER_FROM_SLOT_A(i);

            if (p->identityBits.inputSource == 1 || p->identityBits.inputSource == 2 || p->identityBits.inputSource == 4) {
                if (!EntitiesManager_IsPlayerIntangible(p) && (p->moveState & MOVE_FLAG_IN_AIR)) {
                    if ((worldX <= I(p->qWorldX)) && ((worldX + me->params.rawParams[2] * TILE_WIDTH) >= I(p->qWorldX)) && (worldY <= I(p->qWorldY))
                        && ((worldY + me->params.rawParams[3] * TILE_WIDTH) >= I(p->qWorldY))) {
                        p->moveState |= MOVE_FLAG_NO_WALL_COLLISION;

                        p->identityBits.stateExtraBit = (ia->charStateHighBit & 0x1);
                        p->identityBits.stateMode = (ia->charStateOther & 0x3);
                    }
                }
            }
        }
    }
}

void NoWallZone_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(NoWallZone_TaskApplyToPlayers, sizeof(NoWallZone), 0x2100, 0, NoWallZone_OnDestroy);
    NoWallZone *ia = TASK_PAYLOAD(t);

    ia->base.regionX = regionX;
    ia->base.regionY = regionY;
    ia->base.placement = me;
    ia->base.savedPlacementX = me->x;
    ia->base.id = id;

    ia->charStateHighBit = (me->params.rawParams[4] & 0x10) >> 4;
    ia->charStateOther = (me->params.rawParams[4] & 0x03);

    MARK_PLACEMENT_SPAWNED(me);
}

void NoWallZone_OnDestroy(struct TaskNode *t) { }