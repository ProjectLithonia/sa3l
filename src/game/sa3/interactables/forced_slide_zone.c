#include "global.h"
#include "task.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/sa3/stage/stage.h"

#include "constants/move_states.h"

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ u8 reserved0C;
    /* 0x0D */ u8 reserved0D;
    /* 0x0E */ u8 pad0E[0x2];
    /* 0x10 */ u16 worldX;
    /* 0x12 */ u16 worldY;
    /* 0x14 */ s8 xMin;
    /* 0x15 */ s8 yMin;
    /* 0x16 */ s8 xMax;
    /* 0x17 */ s8 yMax;
} ForcedSlideZone /* size: 0x18 */;

void ForcedSlideZone_TaskWatchPlayers(void);
void ForcedSlideZone_OnDestroy(struct TaskNode *t);

void ForcedSlideZone_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(ForcedSlideZone_TaskWatchPlayers, sizeof(ForcedSlideZone), 0x2100, 0, ForcedSlideZone_OnDestroy);
    ForcedSlideZone *ia = TASK_PAYLOAD(t);
    s32 worldX, worldY;

    ia->base.regionX = regionX;
    ia->base.regionY = regionY;
    ia->base.placement = me;
    ia->base.meXAlt = me->x;
    ia->base.idAlt = id;
    ia->worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    ia->worldY = WORLD_FROM_REGION_TILE(me->y, regionY);

    ia->xMin = me->params.rawParams[0] * TILE_WIDTH;
    ia->yMin = me->params.rawParams[1] * TILE_WIDTH;
    ia->xMax = (me->params.rawParams[2] + me->params.rawParams[0]) << 3;
    ia->yMax = (me->params.rawParams[3] + me->params.rawParams[1]) << 3;

    ia->base.savedPlacementX = ((me->params.rawParams[4] >> 0) & 0x1);
    ia->base.id = ((me->params.rawParams[4] >> 1) & 0x1);
    ia->reserved0C = 0;
    ia->reserved0D = 0;

    MARK_PLACEMENT_SPAWNED(me);
}

void ForcedSlideZone_TaskWatchPlayers(void)
{
    ForcedSlideZone *ia = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = ia->base.placement;
    PlayerActor *p;
    u8 rect[4];
    u8 i;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = PLAYER_FROM_SLOT_B(i);

        if (!EntitiesManager_IsPlayerOutOfLocalPlay(p) && !(p->moveState & MOVE_FLAG_IN_AIR) && (p->stateFn != PlayerGimmick_StateBungeeCord) && (p->stateFn != PlayerMp_StateTeleportAwaitSync)
            && (p->stateFn != PlayerMp_StateTeleportCountdown)) {
            rect[0] = -p->spriteOffsetX;
            rect[1] = -p->spriteOffsetY;
            rect[2] = +p->spriteOffsetX;
            rect[3] = +p->spriteOffsetY;

            if (BOX_OVERLAP(ia->worldX, ia->worldY, ia, I(p->qWorldX), I(p->qWorldY), (HitRect8 *)&rect)) {
                bool32 isExpectedCallback = FALSE;
                void *cmpCallback;

                if (ia->base.id == 0) {
                    cmpCallback = PlayerGimmick_StateForcedSlide;
                } else {
                    void *callback = p->stateFn;
                    cmpCallback = PlayerGimmick_StateForcedSlide;

                    if (callback == PlayerGimmick_StateForcedSlide) {
                        isExpectedCallback = TRUE;
                    }

                    if (!isExpectedCallback) {
                        continue;
                    }
                }

                if (ia->base.savedPlacementX != 0) {
                    p->moveState &= ~MOVE_FLAG_FACING_LEFT;
                } else {
                    p->moveState |= MOVE_FLAG_FACING_LEFT;
                }

                p->identityBits.slideZoneContact = 1;

                if (p->stateFn != cmpCallback) {
                    PlayerState_AssignHandler(p, PlayerGimmick_EnterForcedSlide);
                }
            }
        }
    }

    if (!EntitiesManager_IsWorldPosInRange((u16)ia->worldX, (u16)ia->worldY)) {
        me->x = ia->base.meXAlt;
        Tasks_Kill(gRunningTask);
        return;
    }
}

void ForcedSlideZone_OnDestroy(struct TaskNode *t) { }