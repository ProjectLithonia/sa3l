#include "global.h"
#include "task.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/sa3/stage/stage.h"

#include "constants/move_states.h"

#define CORKSCREW_EXIT_RIGHT 0
#define CORKSCREW_EXIT_LEFT 1

void CorkscrewZone_TaskWatchPlayers(void);
void CorkscrewZone_OnDestroy(struct TaskNode *t);
static void CorkscrewZone_Spawn(u8 type, EntityPlacement *me, u16 regionX, u16 regionY, u8 id);

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ u8 exitSide;
    /* 0x0D */ u8 playerInside[SOLO_TEAM_SIZE];
} CorkscrewZone;

// TODO: Fakematch
// (100.0%) https://decomp.me/scratch/ehSCd
void CorkscrewZone_TaskWatchPlayers(void)
{
    CorkscrewZone *ia = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = ia->base.placement;
    PlayerActor *p;
    s32 worldX, worldY;
    s32 qLeft, qTop, qRight, qBottom;
    s32 i;

    worldX = WORLD_FROM_REGION_TILE(ia->base.savedPlacementX, ia->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, ia->base.regionY);

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        me->x = ia->base.savedPlacementX;
        Tasks_Kill(gRunningTask);
        return;
    }
    // _0803D820

    qTop = Q(worldY) + Q(me->params.signedParams[1] * TILE_WIDTH);
    qBottom = qTop + Q(me->params.rawParams[3] * TILE_WIDTH);
    qLeft = Q(worldX) + Q(me->params.signedParams[0] * TILE_WIDTH);
    qRight = qLeft + Q(me->params.rawParams[2] * TILE_WIDTH);

    if (ia->exitSide == CORKSCREW_EXIT_RIGHT) {
        qRight -= Q_8_8(6.0);
    } else {
        qLeft += Q_8_8(6.0);
    }

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        bool32 enterCorkscrew = FALSE;
        p = PLAYER_FROM_SLOT_A(i);

        if (p->identityBits.inputSource == 1 || p->identityBits.inputSource == 2 || p->identityBits.inputSource == 4) {
            if (!EntitiesManager_IsPlayerIntangible(p)) {
                if ((p->qWorldX > qLeft) && (p->qWorldX < qRight) && (p->qWorldY > qTop) && (p->qWorldY < qBottom)) {
                    // __ia_ptr
                    if (ia->playerInside[i] == FALSE) {
                        if (!(p->moveState & MOVE_FLAG_IN_AIR)) {
                            if (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
                                PlayerState_AssignHandler(p, Player_EnterTagChargedGround);
                            } else if (!(p->moveState & MOVE_FLAG_SPINNING)) {
                                PlayerState_AssignHandler(p, Player_EnterIdle);
                            } else {
                                PlayerState_AssignHandler(p, Player_EnterRoll);
                            }
                        }

                        ia->playerInside[i] = TRUE;
                    }
                } else {
                    // _0803D928
                    if (ia->playerInside[i] == TRUE) {
                        if (!(p->moveState & MOVE_FLAG_IN_AIR)) {
                            if (ia->exitSide == 0) {
                                if (p->qWorldX > qRight) {
                                    p->qAnchorX = qRight;
                                    p->qAnchorY = qBottom;
#ifndef NON_MATCHING
                                    asm("mov r3, #1");
                                    goto lbl;
#else
                                    enterCorkscrew = TRUE;
#endif
                                }
                            } else {
                                // _0803D956
                                if (p->qWorldX < qLeft) {
                                    p->qAnchorX = qLeft;
                                    p->qAnchorY = qBottom;
                                    enterCorkscrew = TRUE;
                                }
                            }
                            // _0803D964

                            if (enterCorkscrew) {
                            lbl:
                                PlayerTag_AbortCharge(p);
                                PlayerGimmick_EnterCorkscrew(p);
                            }
                        }
                    }

                    ia->playerInside[i] = FALSE;
                }
            }
        }
    }
}

void CorkscrewZone_CreateExitRight(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    CorkscrewZone_Spawn(CORKSCREW_EXIT_RIGHT, me, regionX, regionY, id);
}

void CorkscrewZone_CreateExitLeft(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    CorkscrewZone_Spawn(CORKSCREW_EXIT_LEFT, me, regionX, regionY, id);
}

void CorkscrewZone_OnDestroy(struct TaskNode *t) { }

static void CorkscrewZone_Spawn(u8 type, EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(CorkscrewZone_TaskWatchPlayers, sizeof(CorkscrewZone), 0x2100, 0, CorkscrewZone_OnDestroy);
    CorkscrewZone *ia = TASK_PAYLOAD(t);

    ia->base.regionX = regionX;
    ia->base.regionY = regionY;
    ia->base.placement = me;
    ia->base.savedPlacementX = me->x;
    ia->base.id = id;
    MARK_PLACEMENT_SPAWNED(me);

    ia->exitSide = type;
    ia->playerInside[0] = 0;
    ia->playerInside[1] = 0;
}
