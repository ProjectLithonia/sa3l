#include "global.h"
#include "core.h"
#include "task.h"
#include "stage_entry.h"
#include "mp_link_sync.h" // MpSync_QueueWarpRingEvent
#include "game/game_over.h"
#include "game/shared/entities_manager.h"
#include "game/sa3/character_select.h"
#include "game/game.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/sa3/stage/stage.h"

#include "constants/move_states.h"
#include "constants/songs.h"

typedef struct {
    /* 0x00 */ EntitySpawnRefCounter base;
} WarpPad; /* size: 0x0C */

void Warp_TaskDetectPlayer(void);
void Warp_TaskCenterPlayer(void);
void Warp_TaskPerformWarp(void);
void Warp_GoToChaoPlayground(void);
void Warp_OpenCharacterSelect(void);
void Warp_TaskHoldPlayer(void);

void Warp_TaskDetectPlayer(void)
{
    if (gStageData.playerIndex == 0) {
        WarpPad *warp = TASK_PAYLOAD(gRunningTask);
        EntityPlacement *me = warp->base.placement;
        u8 meX = warp->base.savedPlacementX;
        u16 regionX = warp->base.regionX;
        u16 regionY = warp->base.regionY;
        PlayerActor *p = &gPlayers[gStageData.playerIndex];
        s16 worldX, worldY;
        s32 qNewWorldY;

        worldX = WORLD_FROM_REGION_TILE(meX, regionX);
        worldY = WORLD_FROM_REGION_TILE(me->y, regionY);

        if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
            MARK_PLACEMENT_PENDING(me, meX);
            Tasks_Kill(gRunningTask);
            return;
        } else if (!(p->moveState & (MOVE_FLAG_IGNORE_INPUT | MOVE_FLAG_TAG_SUMMONED)) && (worldX <= I(p->qWorldX))
                   && ((worldX + (me->params.rawParams[2] * TILE_WIDTH)) >= I(p->qWorldX)) && (worldY <= I(p->qWorldY))
                   && ((worldY + (me->params.rawParams[3] * TILE_WIDTH)) >= I(p->qWorldY))) {
            // TODO: The end of this if block
            //       is a little "unclean", but this matches for now.
            if (warp->base.id == 2) {
                if (warp->base.counter == 0) {
                    PlayerTag_AbortCharge(p);

                    p->moveState |= (MOVE_FLAG_OBJECT_CONTROLLED | MOVE_FLAG_SPINNING);
                    p->identityBits.animState = PAS_ROLL;

                    p->qSpeedGround = Q(0);
                    p->qSpeedAirX = Q(0);
                    p->qSpeedAirY = Q(0);
                    StageAudio_PlaySong(SFX_SPIN_ATTACK);
                    gRunningTask->entryFn = Warp_TaskCenterPlayer;
                    return;
                }
            }
            gRunningTask->entryFn = Warp_TaskPerformWarp;
        }
    }
}

void Warp_TaskCenterPlayer(void)
{
    WarpPad *warp = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = warp->base.placement;
    u8 meX = warp->base.savedPlacementX;
    u16 regionX = warp->base.regionX;
    u16 regionY = warp->base.regionY;
    PlayerActor *p = &gPlayers[gStageData.playerIndex];
    s16 worldX, worldY;
    s32 qWorldX, qWorldY;
    s32 qNewWorldY;

    worldX = WORLD_FROM_REGION_TILE(meX, regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, regionY);

    qWorldX = Q(worldX);
    qWorldY = Q(worldY);

    if (qWorldX != p->qWorldX) {
        if (qWorldX < p->qWorldX) {
            p->qWorldX -= Q(2);

            if (p->qWorldX <= qWorldX) {
                p->qWorldX = qWorldX;
            }
        } else {
            p->qWorldX += Q(2);

            if (p->qWorldX >= qWorldX) {
                p->qWorldX = qWorldX;
            }
        }
    }

    qNewWorldY = qWorldY + Q(5);

    if (qNewWorldY != p->qWorldY) {
        if (qNewWorldY < p->qWorldY) {
            p->qWorldY -= Q(2);

            if (p->qWorldY <= qWorldY) {
                p->qWorldY = qNewWorldY;
            }
        } else {
            p->qWorldY += Q(2);

            if (p->qWorldY >= qWorldY) {
                p->qWorldY = qNewWorldY;
            }
        }
    }

    if ((qWorldX == p->qWorldX) && (qWorldY + Q(5) == p->qWorldY)) {
        gRunningTask->entryFn = Warp_TaskHoldPlayer;
    }
}

void Warp_TaskPerformWarp(void)
{
    WarpPad *warp = TASK_PAYLOAD(gRunningTask);

    u8 id = warp->base.id;

    if ((id != 2) || (ACTIVE_PLAY_MODE == PLAY_MODE_SOLO)) {
        StageController_DestroyPlayersAndCamera();
        TASKS_DESTROY_EVERY();
        BG_UPDATE_QUEUE_STALL();
        gBgSpriteListCount = 0;
        VRAM_COPY_QUEUE_STALL();
    }

    switch (id) {
        case 0: {
            if (!PLAY_MODE_IS_SOLO(ACTIVE_PLAY_MODE)) {
                MpSync_QueueWarpRingEvent(gStageData.zone * 10 + 2, 0, 0);
            }

            StageEntry_WarpToLevel(gStageData.zone * 10 + 2, 0);
        } break;

        case 1: {
            Warp_GoToChaoPlayground();
        } break;

        case 2: {
            Warp_OpenCharacterSelect();
        } break;

        case 3: {
            gDisplayControl |= DISPCNT_WIN1_ON;
            gWindowRegs[WINREG_WIN1H] = WIN_RANGE(0, DISPLAY_WIDTH);
            gWindowRegs[WINREG_WIN1V] = WIN_RANGE(0, DISPLAY_HEIGHT);
            gWindowRegs[WINREG_WININ] = WININ_WIN1_ALL;
            gWindowRegs[WINREG_WINOUT] = 0;

            gBlendRegs.ctrlBits = (BLDCNT_TGT1_ALL | BLDCNT_EFFECT_LIGHTEN);
            gBlendRegs.alphaWeights = 0;
            gBlendRegs.fadeAmount = 16;

            StageEntry_WarpToLevel(1, 2);
        } break;
    }
}

void Warp_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    u8 i;

    FIRST_SET_BIT_WITH_ITER(me->params.rawParams[4], 4, i);

    if ((i != 1) || (ACTIVE_PLAY_MODE == PLAY_MODE_SOLO)) {
        struct TaskNode *t = Tasks_Spawn(Warp_TaskDetectPlayer, sizeof(WarpPad), 0x2000, 0, NULL);
        WarpPad *warp = TASK_PAYLOAD(t);

        warp->base.regionX = regionX;
        warp->base.regionY = regionY;
        warp->base.placement = me;
        warp->base.savedPlacementX = me->x;
        warp->base.id = i;
        warp->base.counter = 0;
    }

    MARK_PLACEMENT_SPAWNED(me);
}

void Warp_GoToChaoPlayground(void)
{
    switch (ACTIVE_PLAY_MODE) {
        case PLAY_MODE_SOLO: {
            StageEntry_WarpToLevel(11, 0);
        } break;

        case GAME_MODE_MP_STORY_COOP: {
            StageEntry_WarpToLevel(11, 0);
        } break;
    }
}

void Warp_OpenCharacterSelect(void)
{
    switch (ACTIVE_PLAY_MODE) {
        case PLAY_MODE_SOLO: {
            CharSelect_Create(CHARSEL_ENTRY_FACTORY);
        } break;

        case GAME_MODE_MP_STORY_COOP: {
            PlayerMp_RequestCharacterSelect();
            Tasks_Kill(gRunningTask);
            return;
        } break;
    }
}

void Warp_TaskHoldPlayer(void)
{
    WarpPad *warp = TASK_PAYLOAD(gRunningTask);
    PlayerActor *p;

    p = &gPlayers[gStageData.playerIndex];
    p->identityBits.hideLimbsOnce = 1;

    warp->base.counter++;

    if (warp->base.counter >= 120) {
        gRunningTask->entryFn = Warp_TaskPerformWarp;
    }
}