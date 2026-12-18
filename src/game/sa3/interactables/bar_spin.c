#include "global.h"
#include "sprite.h"
#include "task.h"
#include "game/game_over.h"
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
} BarSpin; /* size: 0x10 */

void BarSpin_TaskSpinPlayers(void);
void BarSpin_OnDestroy(struct TaskNode *);

void BarSpin_TaskSpinPlayers(void)
{
    BarSpin *ia = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = ia->base.placement;
    PlayerActor *p;
    s32 worldX, worldY;
    s16 left, right, top, bottom, middleY;
    s16 i;

    worldX = ia->worldX;
    worldY = ia->worldY;
    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        StageAudio_StopSong(SFX_BAR_SPIN);
        me->x = ia->base.savedPlacementX;
        Tasks_Kill(gRunningTask);
        return;
    }
    // _0804C9F0

    top = worldY + (me->params.signedParams[1] * TILE_WIDTH);
    bottom = top + (me->params.rawParams[3] * TILE_WIDTH);
    left = worldX + (me->params.signedParams[0] * TILE_WIDTH);
    right = left + (me->params.rawParams[2] * TILE_WIDTH);
    middleY = top + (me->params.rawParams[3] * (TILE_WIDTH / 2));

    // __loopy
    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = PLAYER_FROM_SLOT_A(i);

        if ((p->stateFn != PlayerMp_StateTeleportAwaitSync) && (p->stateFn != PlayerMp_StateTeleportCountdown)) {
            if (!EntitiesManager_IsPlayerOutOfLocalPlay(p)) {
                s16 qPlayerX = I(p->qWorldX);
                s16 qPlayerY = I(p->qWorldY);

                if ((qPlayerX > left) && (qPlayerX < right) && (qPlayerY > top) && (qPlayerY < bottom)) {
                    if (qPlayerY < middleY) {
                        if (p->qSpeedAirY < 0)
                            continue;
                    } else {
                        if (p->qSpeedAirY > 0)
                            continue;
                    }

                    if (p->stateFn != PlayerGimmick_StateBarSpin) {
                        p->qAnchorY = Q(middleY);

                        if (qPlayerY < (middleY)) {
                            p->rotation = 0x80;
                        } else {
                            p->rotation = 0x00;
                        }

                        p->idleLookTimer = 0;
                        p->qWorldY = Q(middleY);
                        PlayerGimmick_StartBarSpin(p);
                    }
                }
            }
        }
    }
}

void BarSpin_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(BarSpin_TaskSpinPlayers, sizeof(BarSpin), 0x2100, 0, BarSpin_OnDestroy);
    BarSpin *ia = TASK_PAYLOAD(t);

    ia->base.regionX = regionX;
    ia->base.regionY = regionY;
    ia->base.placement = me;
    ia->base.savedPlacementX = me->x;
    ia->base.id = id;
    ia->worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    ia->worldY = WORLD_FROM_REGION_TILE(me->y, regionY);

    MARK_PLACEMENT_SPAWNED(me);
}

void BarSpin_OnDestroy(struct TaskNode *t) { }