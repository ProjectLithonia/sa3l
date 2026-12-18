#include "global.h"
#include "task.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/songs.h"

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ bool8 isExit;
    /* 0x0D */ u8 approachSide[SOLO_TEAM_SIZE];
} Pole;

static void Pole_TaskWatchPlayers(void)
{
    Pole *ia = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = ia->base.placement;
    PlayerActor *p;
    s16 i;

    s16 left, top, right, bottom, middle;

    s16 worldX = WORLD_FROM_REGION_TILE(ia->base.savedPlacementX, ia->base.regionX);
    s16 worldY = WORLD_FROM_REGION_TILE(me->y, ia->base.regionY);
    top = worldY + me->params.signedParams[1] * TILE_WIDTH;
    bottom = top + me->params.rawParams[3] * TILE_WIDTH;
    left = worldX + me->params.signedParams[0] * TILE_WIDTH;
    right = left + me->params.rawParams[2] * TILE_WIDTH;
    middle = left + me->params.rawParams[2] * (TILE_WIDTH / 2) + 4;

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        p = &gPlayers[gStageData.playerIndex];

#ifdef APPLY_ORIGINAL_BUGFIXES
        if (p->identityBits.animState != PAS_POLE_SLIDE)
#else
        if (p->stateFn != (void *)CHAR_ANIM_POLE_SPIN)
#endif
        {
            PlayerSfx_Stop(p, SFX_POLE_SLIDE);
        }

        me->x = ia->base.savedPlacementX;
        Tasks_Kill(gRunningTask);
        return;
    } else {
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            p = PLAYER_FROM_SLOT_A(i);

            if (p->identityBits.inputSource == 1 || p->identityBits.inputSource == 2 || p->identityBits.inputSource == 4) {
                if (EntitiesManager_IsPlayerIntangible(p)) {
                    PlayerSfx_Stop(p, SFX_POLE_SLIDE);
                } else {
                    s16 pWorldX = I(p->qWorldX);
                    s16 pWorldY = I(p->qWorldY);

                    if ((pWorldX > left) && (pWorldX < right) && (pWorldY > top) && (pWorldY < bottom)) {
                        if (ia->isExit) {
                            if (p->identityBits.animState == PAS_POLE_SLIDE) {
                                PlayerSfx_Stop(p, SFX_POLE_SLIDE);
                                PlayerState_CurledBounce(p);

                                p->qWorldX = Q(middle);

                                ia->approachSide[i] = 0;
                            }

                        } else if (((middle - (TILE_WIDTH / 2)) <= pWorldX) && ((middle + (TILE_WIDTH / 2)) >= pWorldX)) {
                            if (p->identityBits.animState != PAS_POLE_SLIDE) {
                                PlayerTag_AbortCharge(p);
                                PlayerState_AssignHandler(p, PlayerGimmick_GrabPole);
                                p->qWorldX = Q(middle);

                                ia->approachSide[i] = 0;
                            }
                        } else {
                            s16 approachSide = (middle > pWorldX) ? 1 : 2;

                            if (ia->approachSide[i] != 0 && ia->approachSide[i] != approachSide) {
                                PlayerTag_AbortCharge(p);
                                PlayerState_AssignHandler(p, PlayerGimmick_GrabPole);

                                p->qWorldX = Q(middle);
                                ia->approachSide[i] = 0;
                            } else {
                                ia->approachSide[i] = approachSide;
                            }
                        }

                    } else {
                        ia->approachSide[i] = 0;
                    }
                }
            }
        }
    }
}

void Pole_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(Pole_TaskWatchPlayers, sizeof(Pole), 0x2100, 0, NULL);
    Pole *ia = TASK_PAYLOAD(t);

    ia->base.regionX = regionX;
    ia->base.regionY = regionY;
    ia->base.placement = me;
    ia->base.savedPlacementX = me->x;
    ia->base.id = id;
    ia->isExit = (me->params.rawParams[4] > 0) ? TRUE : FALSE;
    ia->approachSide[0] = 0;
    ia->approachSide[1] = 0;

    MARK_PLACEMENT_SPAWNED(me);
}