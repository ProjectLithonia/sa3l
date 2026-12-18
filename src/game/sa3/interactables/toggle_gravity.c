#include "global.h"
#include "task.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/sa3/stage/stage.h"

#include "constants/move_states.h"

#define GRAVITY_ZONE_TOGGLE_ON_EXIT 0
#define GRAVITY_ZONE_FORCE_FLIPPED 1
#define GRAVITY_ZONE_FORCE_NORMAL 2

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ s16 worldX;
    /* 0x0E */ s16 worldY;
    /* 0x10 */ s16 boundLeft;
    /* 0x12 */ s16 top;
    /* 0x14 */ s16 boundRight;
    /* 0x16 */ s16 boundBottom;
    /* 0x18 */ u8 mode;
    /* 0x19 */ u8 insidePlayersMask;
} GravityZone; /* size: 0x1C */

static void GravityZone_TaskCheckPlayers(void);
static void GravityZone_OnDestroy(struct TaskNode *);

static void GravityZone_Spawn(u16 type, EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(GravityZone_TaskCheckPlayers, sizeof(GravityZone), 0x2100, 0, GravityZone_OnDestroy);
    GravityZone *ia = TASK_PAYLOAD(t);

    ia->base.regionX = regionX;
    ia->base.regionY = regionY;
    ia->base.placement = me;
    ia->base.savedPlacementX = me->x;
    ia->base.id = id;
    ia->mode = type;

    ia->worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    ia->worldY = WORLD_FROM_REGION_TILE(me->y, regionY);
    ia->boundLeft = ia->worldX + me->params.signedParams[0] * TILE_WIDTH;
    ia->boundRight = ia->boundLeft + me->params.rawParams[2] * TILE_WIDTH;
    ia->top = ia->worldY + me->params.signedParams[1] * TILE_WIDTH;
    ia->boundBottom = ia->top + me->params.rawParams[3] * TILE_WIDTH;
    ia->mode = type;
    ia->insidePlayersMask = 0;

    MARK_PLACEMENT_SPAWNED(me);
}

void GravityZone_TaskCheckPlayers(void)
{
    GravityZone *ia = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = ia->base.placement;
    PlayerActor *p;
    s16 i;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = PLAYER_FROM_SLOT_A(i);

        if (p->identityBits.inputSource == 1 || p->identityBits.inputSource == 2 || p->identityBits.inputSource == 4) {
            if (!EntitiesManager_IsPlayerIntangible(p) && (p->stateFn != PlayerGimmick_StateMazeTravel)) {
                s16 pWorldX, pWorldY;
                pWorldX = I(p->qWorldX);
                pWorldY = I(p->qWorldY);

                if ((ia->boundLeft > pWorldX) || (ia->boundRight < pWorldX) || (ia->top > pWorldY) || (ia->boundBottom < pWorldY)) {
                    if (ia->mode == GRAVITY_ZONE_TOGGLE_ON_EXIT) {
                        if (BIT_EXTRACT(ia->insidePlayersMask, i)) {
                            BIT_LOWER(ia->insidePlayersMask, i);

                            if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                                p->moveState &= ~MOVE_FLAG_GRAVITY_FLIPPED;
                            } else {
                                p->moveState |= MOVE_FLAG_GRAVITY_FLIPPED;
                            }
                        }
                    }
                } else {
                    switch (ia->mode) {
                        case GRAVITY_ZONE_TOGGLE_ON_EXIT: {
                            BIT_RAISE(ia->insidePlayersMask, i);
                        } break;

                        case GRAVITY_ZONE_FORCE_FLIPPED: {
                            p->moveState |= MOVE_FLAG_GRAVITY_FLIPPED;
                        } break;

                        case GRAVITY_ZONE_FORCE_NORMAL: {
                            p->moveState &= ~MOVE_FLAG_GRAVITY_FLIPPED;
                        } break;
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

void GravityZone_CreateToggleOnExit(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    GravityZone_Spawn(GRAVITY_ZONE_TOGGLE_ON_EXIT, me, regionX, regionY, id);
}

void GravityZone_CreateFlipped(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    GravityZone_Spawn(GRAVITY_ZONE_FORCE_FLIPPED, me, regionX, regionY, id);
}

void GravityZone_CreateNormal(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    GravityZone_Spawn(GRAVITY_ZONE_FORCE_NORMAL, me, regionX, regionY, id);
}

static void GravityZone_OnDestroy(struct TaskNode *t) { }
