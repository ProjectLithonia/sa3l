#include "global.h"
#include "core.h"
#include "lib/m4a/m4a.h"
#include "game/sa3/stage/stage.h"
#include "game/save.h"

extern void SceneSwitch_ResetToCallback(NoArgCallback sceneInitFn, u16 color);
extern void StageController_PrepareStageEntry(void);
extern void StageController_PrepareAllPlayersEntry(void);
extern void StageController_ResetCameraAndCreate(void);
extern void VsMosaic_OnDestroy(struct TaskNode *t);

void StageEntry_InitSessionState(void)
{
    PlayerActor *players = &gPlayers[0];
    s16 i;

    if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
        gStageData.lives = 2;

        for (i = 0; i < (s32)ARRAY_COUNT(gStageData.bonusGamesPlayed); i++) {
            gStageData.bonusGamesPlayed[i] = 0;
        }
    } else {
        gStageData.lives = 0;
        gStageData.vsRivalIndex = -1;
        gStageData.cheeseTask = NULL;
        VsMosaic_OnDestroy(NULL);
    }

    {
        PlayerActor *p = &players[PLAYER_SLOT_A];
        for (i = 0; i < 4; i++, p++) {
            p->coreTasks[0] = NULL;
            p->coreTasks[1] = NULL;
            p->coreTasks[2] = NULL;
        }
    }

    if (ACTIVE_PLAY_MODE == PLAY_MODE_ATTRACT_DEMO || ACTIVE_PLAY_MODE == GAME_MODE_CREDITS_DEMO) {
        gStageData.padLayout.keyJump = A_BUTTON;
        gStageData.padLayout.attack = B_BUTTON;
        gStageData.padLayout.keyTrick = R_BUTTON;
    } else {
        gStageData.padLayout.keyJump = ACTIVE_SAVE_PTR->padBindings.keyJump;
        gStageData.padLayout.attack = ACTIVE_SAVE_PTR->padBindings.attack;
        gStageData.padLayout.keyTrick = ACTIVE_SAVE_PTR->padBindings.keyTrick;
    }
}

void StageEntry_WarpToLevel(s16 level, s16 warpId)
{
    StageSession *stageData = &gStageData;
    s16 zone;
    u32 act;

    if (level < 73) {
        if (level < 71) {
            zone = ((level - 1) / 10);
            act = (zone * 10) + 1;
            act = level - act;
            act++;
#ifndef NON_MATCHING
            // stageData->act is a byte anyway, so the cast is redundant.
            act <<= 16;
            act >>= 16;
#endif

            if ((level != 1) && (level != 11)) {
                stageData->zone = zone;
                stageData->act = act;
            } else {
                stageData->act = 1;
            }
        } else {
            stageData->zone = level - 64;
            stageData->act = 1;
        }

        stageData->mapId = level;
    }

    stageData->warpId = warpId;
    stageData->difficulty = ACTIVE_SAVE_PTR->difficulty;
    stageData->language = ACTIVE_SAVE_PTR->language;
    if ((gStageData.zone < 7) && ((gStageData.act == 1 || gStageData.act == 2) || (gStageData.act == 8) || (gStageData.act == 9))) {
        stageData->disableTimeLimit = 1;
    } else {
        stageData->disableTimeLimit = ACTIVE_SAVE_PTR->disableTimeLimit;
    }
    stageData->coopSyncCounter = 0;
    stageData->coopRegroupState = 0;
    stageData->vsWinningTeam = 0;
    stageData->pauseOwnerMask = 0;
    stageData->bonusCapsuleScore = 0;

    SceneSwitch_ResetToCallback(StageController_PrepareStageEntry, RGB_WHITE);
}

void StageEntry_StartMultiplayerLevel(s16 level)
{
    StageSession *stageData = &gStageData;
    s16 zone;
    u32 act;

    if (stageData->playMode != PLAY_MODE_MP_ONE_CART) {
        if (level < 73) {
            if (level > 70) {
                stageData->zone = (u16)level - 63;
                stageData->act = 3;
                stageData->mapId = level;
            } else {
                zone = (level - 1) / 10;
                act = LEVEL_ID_OF(zone, ACT_SLOT_SPECIAL_AREA);
                act = (level - act);
                act++;
                stageData->zone = zone;
                stageData->act = act;
                stageData->mapId = level;
            }
        }
        stageData->difficulty = ACTIVE_SAVE_PTR->difficulty;
        stageData->language = ACTIVE_SAVE_PTR->language;
        stageData->disableTimeLimit = 0;
        stageData->warpId = 0;
    } else {
        stageData->zone = 0;
        stageData->act = 0;
        stageData->mapId = 0;
    }
    stageData->coopSyncCounter = 0;
    stageData->coopRegroupState = 0;
    stageData->vsWinningTeam = 0;
    stageData->pauseOwnerMask = 0;

    SceneSwitch_ResetToCallback(&StageController_PrepareAllPlayersEntry, RGB_BLACK);
}

void StageEntry_RespawnPlayers(void)
{
    PlayerActor *p;
    s16 i;

    gStageData.coopRegroupState = 0;
    gStageData.coopSyncCounter = 0;

#ifndef APPLY_ORIGINAL_BUGFIXES
    // p is uninitialized here
    // TODO: Should we move this into the loop inside an if (i == 0) block?
    p->starPowerFrames = 0;
#endif // APPLY_ORIGINAL_BUGFIXES

    for (i = 0; i < (s32)ARRAY_COUNT(gPlayers); i++) {
        p = &gPlayers[i];
        p->coreTasks[0] = NULL;
        p->coreTasks[1] = NULL;
        p->coreTasks[2] = NULL;
        p->tagChargeTask = NULL;
        p->taskTagGatheredFx = 0;
        p->taskWaterRunFx = 0;
        p->taskItemStatusFx = 0;
        p->qLookShiftX = 0;
        p->qLookShiftY = 0;
        p->qSpeedGround = 0;
        p->slowItemFrames = 0;
        p->speedShoesFrames = 0;
        p->qWorldX = Q(gStageData.spawnPosX);
        p->qWorldY = Q(gStageData.spawnPosY);
    }

    m4aMPlayAllStop();
    StageController_ResetCameraAndCreate();
}
