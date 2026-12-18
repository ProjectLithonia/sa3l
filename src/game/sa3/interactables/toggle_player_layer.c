#include "sprite.h"
#include "task.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/sa3/stage/stage.h"

#define LAYER_TOGGLE_FRONT PLAYER_LAYER_ID_FRONT
#define LAYER_TOGGLE_BACK  PLAYER_LAYER_ID_BACK
#define LAYER_TOGGLE_SWAP  2

// NOTE(Jace): LAYER_TYPE and Interactable-IDs do differ!
// IA000: LAYER_TOGGLE_SWAP(2)
// IA001: LAYER_TOGGLE_FRONT(0)
// IA002: LAYER_TOGGLE_BACK(1)

typedef struct {
    EntitySpawnRef base;
} LayerToggleEntity;

void LayerToggle_TaskCheckPlayers(void);
void LayerToggle_Spawn(u16 layerType, EntityPlacement *me, u16 regionX, u16 regionY, u8 id);

void LayerToggle_TaskCheckPlayers(void)
{
    LayerToggleEntity *layer = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = layer->base.placement;
    PlayerActor *p;
    u8 meX;
    s32 regionX, regionY;
    s32 worldX, worldY;
    u8 i;

    meX = layer->base.meXAlt;
    regionX = layer->base.regionX;
    regionY = layer->base.regionY;
    worldX = WORLD_FROM_REGION_TILE(meX, regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, regionY);

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        me->x = meX;
        Tasks_Kill(gRunningTask);
        return;
    }

    for (i = 0; i < 2; i++) {
        if ((ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) || (i == 0)) {
            p = PLAYER_FROM_SLOT_A(i);

            if (p->identityBits.inputSource == 1 || p->identityBits.inputSource == 2 || p->identityBits.inputSource == 4) {
                if ((p->stateFn != PlayerGimmick_StateMazeTravel) && (worldX <= I(p->qWorldX)) && (worldX + me->params.rawParams[2] * TILE_WIDTH >= I(p->qWorldX))
                    && (worldY <= I(p->qWorldY)) && (worldY + me->params.rawParams[3] * TILE_WIDTH >= I(p->qWorldY))) {
                    switch (layer->base.idAlt) {
                        case LAYER_TOGGLE_FRONT: {
                            p->layer = layer->base.idAlt;
                        } break;

                        case LAYER_TOGGLE_BACK: {
                            p->layer = layer->base.idAlt;
                        } break;

                        case LAYER_TOGGLE_SWAP: {
                            u32 newLayer = LAYER_TOGGLE_FRONT;

                            if (p->layer == LAYER_TOGGLE_FRONT) {
                                newLayer = LAYER_TOGGLE_BACK;
                            }

                            p->layer = newLayer;
                        } break;
                    }
                }
            }
        }
    }
}

void LayerToggle_CreateSwap(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    LayerToggle_Spawn(LAYER_TOGGLE_SWAP, me, regionX, regionY, id);
}

void LayerToggle_CreateFront(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    LayerToggle_Spawn(LAYER_TOGGLE_FRONT, me, regionX, regionY, id);
}

void LayerToggle_CreateBack(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    LayerToggle_Spawn(LAYER_TOGGLE_BACK, me, regionX, regionY, id);
}

void LayerToggle_Spawn(u16 layerType, EntityPlacement *me, u16 regionX, u16 regionY, u8 UNUSED id)
{
    struct TaskNode *t = Tasks_Spawn(LayerToggle_TaskCheckPlayers, sizeof(LayerToggleEntity), 0x2000, 0, NULL);
    LayerToggleEntity *layer = TASK_PAYLOAD(t);

    layer->base.regionX = regionX;
    layer->base.regionY = regionY;
    layer->base.placement = me;
    layer->base.meXAlt = me->x;
    layer->base.idAlt = layerType;

    MARK_PLACEMENT_SPAWNED(me);
}