#include "global.h"
#include "core.h"
#include "sprite.h"
#include "malloc_vram.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/sa3/stage/stage.h"
#include "game/interactables/trigger_boss_and_goal_ring.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"
#include "constants/zones.h"

/* NOTE(Jace): Trigger for Bosses (Gmerl and main each) as well as the
               Trigger for the Stage Goal Ring (different from main Stage Goal Ring IA) */

typedef struct {
    /* 0x00 */ BossSpawnFn spawnBoss; // Maybe Boss creation func?
    /* 0x04 */ s32 arenaLeft;
    /* 0x08 */ s32 maxX;
    /* 0x0C */ s32 arenaTop;
    /* 0x10 */ s32 arenaBottom;
} TriggerArenaSpec;

typedef struct {
    /* 0x00 */ s32 qMinX;
    /* 0x04 */ s32 qMaxX;
    /* 0x08 */ s32 qLimitTop;
    /* 0x0C */ s32 qMaxY;
    /* 0x10 */ s32 qCamX;
    /* 0x14 */ s32 qViewY;
} TriggerCamLimits;

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ s32 qWorldX;
    /* 0x10 */ s32 qWorldY;
    /* 0x14 */ TriggerCamLimits viewState;
    /* 0x2C */ s16 qCamPanSpeed;
    /* 0x2E */ u8 configIndex;
    /* 0x2F */ u8 arenaState;
    /* 0x30 */ struct TaskNode *spawnedBossTask;
    /* 0x34 */ u16 savedCamMinX;
    /* 0x36 */ u16 savedCamMinY;
    /* 0x38 */ u16 savedCamMaxX;
    /* 0x3A */ u16 savedCamMaxY;
    /* 0x3C */ s32 framesActive;
#if DEBUG
    struct TaskNode *triggerZoneOutlineTask;
#endif
} BossGoalTrigger; /* 0x40 */

void TriggerBossOrGoal_TaskSpawnBossAndPan(void);
void TriggerBossOrGoal_RecheckPlayerInArena(void);
void TriggerBossOrGoal_OnDestroy(struct TaskNode *t);
void TriggerBossOrGoal_TaskArenaLocked(void);
void TriggerBossOrGoal_TaskUnlockArena(void);
void TriggerBossOrGoal_TaskWaitPlayerReturn(void);
void TriggerBossOrGoal_InitCamPan(TriggerCamLimits *camState);
void TriggerBossOrGoal_TaskDespawn(void);

extern const TriggerArenaSpec kTriggerBossOrGoalConfigs[18];

#if DEBUG
typedef struct {
    SpriteInstance s;
    s32 minX, maxX;
    s32 minY, maxY;
    float t;
} BossTriggerZone;

void Task_BossTriggerZone(void);
void TaskDestructor_BossTriggerZone(struct TaskNode *t);

void CreateBossTriggerZoneOutline(BossGoalTrigger *trig)
{
    struct TaskNode *t = Tasks_Spawn(Task_BossTriggerZone, sizeof(BossTriggerZone), 0x2000, 0, TaskDestructor_BossTriggerZone);
    BossTriggerZone *outline = TASK_PAYLOAD(t);
    TriggerCamLimits *camState = &trig->camState;
    SpriteInstance *s = &outline->s;
    trig->triggerZoneOutlineTask = t;

    outline->minX = I(camState->qMinX);
    outline->maxX = I(camState->qMaxX);
    outline->minY = I(camState->qMinY);
    outline->maxY = I(camState->qMaxY);

    s->tiles = VramHeap_Acquire(4);
    s->anim = ANIMATION_SEESAW_1;
    s->variant = 3;
    s->prevVariant = -1;
    s->oamFlags = 0;
    s->animCursor = 0;
    s->qAnimDelay = 0;
    s->animSpeed = 0x10;
    s->palId = 0;
    s->frameFlags = 0;
    SpriteAnim_Step(s);

    outline->t = 0.0f;
}

void Task_BossTriggerZone(void)
{
    BossTriggerZone *outline = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &outline->s;
    s32 minX = outline->minX - gCameraState.x;
    s32 maxX = outline->maxX - gCameraState.x;
    s32 minY = outline->minY - gCameraState.y;
    s32 maxY = outline->maxY - gCameraState.y;
    float tMax = 1.0;

    s->x = minX + (int)((maxX - minX) * outline->t);
    s->y = minY;
    SpriteDraw_Emit(s);

    s->x = maxX;
    s->y = minY + (int)((maxY - minY) * outline->t);
    SpriteDraw_Emit(s);

    s->x = maxX - (int)((maxX - minX) * outline->t);
    s->y = maxY;
    SpriteDraw_Emit(s);

    s->x = minX;
    s->y = maxY - (int)((maxY - minY) * outline->t);
    SpriteDraw_Emit(s);

    outline->t += (1. / 60.); // Assuming 60fps

    if (outline->t >= tMax) {
        outline->t -= tMax;
    }
}

void TaskDestructor_BossTriggerZone(struct TaskNode *t)
{
    BossTriggerZone *outline = TASK_PAYLOAD(t);
    VramHeap_Release(outline->s.tiles);
}
#endif // DEBUG

void TriggerBossOrGoal_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    u32 bossId = me->params.rawParams[4] & 0x1F;

    if ((ACTIVE_PLAY_MODE == GAME_MODE_MP_MULTI_PACK) && (bossId <= 3)) {
        MARK_PLACEMENT_SPAWNED(me);
        return;
    }

    {
        struct TaskNode *t
            = Tasks_Spawn(TriggerBossOrGoal_TaskSpawnBossAndPan, sizeof(BossGoalTrigger), 0x0FFF, 0, TriggerBossOrGoal_OnDestroy);
        BossGoalTrigger *trig = TASK_PAYLOAD(t);
        TriggerCamLimits *camState = &trig->viewState;

        trig->base.regionX = regionX;
        trig->base.regionY = regionY;
        trig->base.placement = me;
        trig->base.savedPlacementX = me->x;
        trig->base.id = id;

        trig->arenaState = 1;
        trig->spawnedBossTask = NULL;
        trig->configIndex = bossId;

        trig->qCamPanSpeed = Q(3) + ((me->params.rawParams[4] >> 5) << 6);
        trig->framesActive = 0;
        trig->qWorldX = Q(WORLD_FROM_REGION_TILE(trig->base.savedPlacementX, trig->base.regionX));
        trig->qWorldY = Q(WORLD_FROM_REGION_TILE(me->y, trig->base.regionY));

        gStageData.arenaRecheckPending = 0;

        trig->savedCamMinX = gCameraState.limitLeft;
        trig->savedCamMinY = gCameraState.limitTop;
        trig->savedCamMaxX = gCameraState.maxX;
        trig->savedCamMaxY = gCameraState.limitBottom;

        camState->qMinX = trig->qWorldX + Q(me->params.signedParams[0] * TILE_WIDTH);
        camState->qMaxX = camState->qMinX + Q(me->params.rawParams[2] * TILE_WIDTH);
        camState->qLimitTop = trig->qWorldY + Q(me->params.signedParams[1] * TILE_WIDTH);
        camState->qMaxY = camState->qLimitTop + Q(me->params.rawParams[3] * TILE_WIDTH);

#if PORTABLE
        {
            s32 dx = camState->qMaxX - camState->qMinX;
            s32 dy = camState->qMaxY - camState->qMinY;
            if (dx < DISPLAY_WIDTH) {
                camState->qMinX = trig->qWorldX - Q(DISPLAY_WIDTH / 2);
                camState->qMaxX = trig->qWorldX + Q(DISPLAY_WIDTH / 2);

                trig->unk34 = gCameraState.minX = I(camState->qMinX);
                trig->unk38 = gCameraState.maxX = I(camState->qMaxX);
            }

            if (dy < DISPLAY_HEIGHT) {
                camState->qMinY = camState->qMaxX - Q(DISPLAY_HEIGHT);

                trig->unk36 = gCameraState.minY = I(camState->qMinY);
                trig->unk3A = gCameraState.maxY = I(camState->qMaxY);
            }
        }
#endif

#if DEBUG
        CreateBossTriggerZoneOutline(trig);
#endif
        TriggerBossOrGoal_InitCamPan(camState);
    }

    MARK_PLACEMENT_SPAWNED(me);
}

void TriggerBossOrGoal_TaskSpawnBossAndPan()
{
    BossGoalTrigger *trig = TASK_PAYLOAD(gRunningTask);
    TriggerCamLimits *camState = &trig->viewState;

    trig->framesActive++;

    if (trig->spawnedBossTask == NULL) {
        const TriggerArenaSpec *tcBase = &kTriggerBossOrGoalConfigs[0];
        const TriggerArenaSpec *tc = (tcBase + trig->configIndex); // For matching

        if ((tc->spawnBoss != NULL) && (trig->framesActive > 4)) {
            trig->spawnedBossTask = tc->spawnBoss(&trig->arenaState, I(trig->qWorldX), I(trig->qWorldY));
        }
    }

    if (camState->qCamX < camState->qMinX) {
        camState->qCamX += trig->qCamPanSpeed;

        if (camState->qCamX > camState->qMinX) {
            camState->qCamX = camState->qMinX;
        }
    } else if (camState->qCamX + Q(DISPLAY_WIDTH) > camState->qMaxX) {
        camState->qCamX -= trig->qCamPanSpeed;

        if (camState->qCamX + Q(DISPLAY_WIDTH) < camState->qMaxX) {
            camState->qCamX = camState->qMaxX - Q(DISPLAY_WIDTH);
        }
    }

    if (camState->qViewY < camState->qLimitTop) {
        camState->qViewY += trig->qCamPanSpeed >> 1;

        if (camState->qViewY > camState->qLimitTop) {
            camState->qViewY = camState->qLimitTop;
        }
    } else if (camState->qViewY + Q(DISPLAY_HEIGHT) > camState->qMaxY) {
        camState->qViewY -= trig->qCamPanSpeed >> 1;

        if (camState->qViewY + Q(DISPLAY_HEIGHT) < camState->qMaxY) {
            camState->qViewY = camState->qMaxY - Q(DISPLAY_HEIGHT);
        }
    }

    if (camState->qMinX >= camState->qCamX) {
        gCameraState.limitLeft = I(camState->qCamX);
    } else {
        gCameraState.limitLeft = I(camState->qMinX);
    }

    if (camState->qMaxX <= camState->qCamX + Q(DISPLAY_WIDTH)) {
        gCameraState.maxX = I(camState->qCamX) + DISPLAY_WIDTH;
    } else {
        gCameraState.maxX = I(camState->qMaxX);
    }

    if (camState->qLimitTop >= camState->qViewY) {
        gCameraState.limitTop = I(camState->qViewY);
    } else {
        gCameraState.limitTop = I(camState->qLimitTop);
    }

    if (camState->qMaxY <= camState->qViewY + Q(DISPLAY_HEIGHT)) {
        gCameraState.limitBottom = I(camState->qViewY) + DISPLAY_HEIGHT;
    } else {
        gCameraState.limitBottom = I(camState->qMaxY);
    }

    {
#ifndef NON_MATCHING
        // TODO: Fake-match
        s32 qx = camState->qMinX;
        register s32 x asm("r5") = I(qx);
        asm("" ::"r"(qx));
#else
        s32 x = I(camState->qMinX);
#endif
        if ((gCameraState.x >= x) && (gCameraState.y >= I(camState->qLimitTop)) && (gCameraState.x + DISPLAY_WIDTH <= I(camState->qMaxX))
            && (gCameraState.y + DISPLAY_HEIGHT <= I(camState->qMaxY))) {
            if (trig->framesActive > 4) {
                gCameraState.limitLeft = x;
                gCameraState.maxX = I(camState->qMaxX);
                {
#ifndef NON_MATCHING
                    // TODO: Fake-match
                    s32 qy0 = camState->qLimitTop;
                    register s32 minY asm("r5") = I(qy0);
                    asm("" ::"r"(qy0));
                    gCameraState.limitTop = minY;
                    {
                        s32 qy1 = camState->qMaxY;
                        register s32 maxY asm("r2") = I(qy1);
                        asm("" ::"r"(qy1));
                        gCameraState.limitBottom = maxY;
                    }
#else
                    gCameraState.limitTop = I(camState->qLimitTop);
                    gCameraState.limitBottom = I(camState->qMaxY);
#endif
                }

#ifndef NON_MATCHING
                if (gStageData.act == ACT_SLOT_BOSS) {
                    asm("\tldrb %0, [%0, #9]\n"
                        "\tsub r0, %0, #4\n"
                        "\tlsl r0, #24\n"
                        "\tlsr r0, #24" ::"r"(&gStageData));
                }
#else
                if (gStageData.act == ACT_SLOT_BOSS) {
                    u8 unusedZone = gStageData.zone - 4;
                    (void)unusedZone;
                }
#endif
                trig->arenaState = 2;

                gRunningTask->entryFn = TriggerBossOrGoal_TaskArenaLocked;
            }
        }
    }

    TriggerBossOrGoal_RecheckPlayerInArena();
}

void TriggerBossOrGoal_RecheckPlayerInArena()
{
    BossGoalTrigger *trig = TASK_PAYLOAD(gRunningTask);
    PlayerActor *p;
    s16 playerX, playerY;

    if (gStageData.arenaRecheckPending == 0) {
        return;
    }

    p = &gPlayers[gStageData.playerIndex];
    playerX = I(p->qWorldX);
    playerY = I(p->qWorldY);

    if ((playerX >= gCameraState.limitLeft - 10) && (playerX <= gCameraState.maxX + 10) && (playerY >= gCameraState.limitTop - 10)
        && (playerY <= gCameraState.limitBottom + 10)) {
        gStageData.arenaRecheckPending = 0;
    } else {
        gCameraState.limitLeft = trig->savedCamMinX;
        gCameraState.limitTop = trig->savedCamMinY;
        gCameraState.maxX = trig->savedCamMaxX;
        gCameraState.limitBottom = trig->savedCamMaxY;

        if ((trig->configIndex >= 3) && (trig->configIndex < 13)) {
            gRunningTask->entryFn = TriggerBossOrGoal_TaskWaitPlayerReturn;
        } else {
            EntityPlacement *me = trig->base.placement;

            MARK_PLACEMENT_PENDING(me, trig->base.savedPlacementX);

            trig->arenaState = 3;

            if (trig->spawnedBossTask) {
                Tasks_Kill(trig->spawnedBossTask);
                trig->spawnedBossTask = NULL;
            }

            gRunningTask->entryFn = TriggerBossOrGoal_TaskDespawn;
        }
    }
}

void TriggerBossOrGoal_OnDestroy(struct TaskNode *t)
{
#if DEBUG
    BossGoalTrigger *trig = TASK_PAYLOAD(t);
    Tasks_Kill(trig->triggerZoneOutlineTask);
    trig->triggerZoneOutlineTask = NULL;
#endif
}

void TriggerBossOrGoal_TaskArenaLocked(void)
{
    BossGoalTrigger *trig = TASK_PAYLOAD(gRunningTask);

    if (trig->arenaState == 0) {
        if (trig->spawnedBossTask) {
            Tasks_Kill(trig->spawnedBossTask);
            trig->spawnedBossTask = NULL;
        }

        gRunningTask->entryFn = TriggerBossOrGoal_TaskUnlockArena;
    }

    TriggerBossOrGoal_RecheckPlayerInArena();
}

void TriggerBossOrGoal_TaskUnlockArena(void)
{
    BossGoalTrigger *trig = TASK_PAYLOAD(gRunningTask);
    const TriggerArenaSpec *tc = &kTriggerBossOrGoalConfigs[trig->configIndex];

    if (tc->arenaLeft != -1) {
        gCameraState.limitLeft = tc->arenaLeft;
    }

    if (tc->arenaTop != -1) {
        gCameraState.limitTop = tc->arenaTop;
    }

    if (tc->maxX != -1) {
        gCameraState.maxX = tc->maxX;
    }

    if (tc->arenaBottom != -1) {
        gCameraState.limitBottom = tc->arenaBottom;
    }

    Tasks_Kill(gRunningTask);
}

void TriggerBossOrGoal_TaskRecheckOnly(void) { TriggerBossOrGoal_RecheckPlayerInArena(); }

void TriggerBossOrGoal_TaskWaitPlayerReturn()
{
    BossGoalTrigger *trig = TASK_PAYLOAD(gRunningTask);
    TriggerCamLimits *camState = &trig->viewState;
    PlayerActor *p = &gPlayers[gStageData.playerIndex];

    if ((p->qWorldX >= camState->qMinX - Q(128)) && (p->qWorldX <= camState->qMaxX + Q(128)) && (p->qWorldY >= camState->qLimitTop - Q(128))
        && (p->qWorldY <= camState->qMaxY + Q(128))) {
        trig->framesActive = 0;

        TriggerBossOrGoal_InitCamPan(camState);

        gRunningTask->entryFn = TriggerBossOrGoal_TaskSpawnBossAndPan;
    }
}

void TriggerBossOrGoal_InitCamPan(TriggerCamLimits *camState)
{
    camState->qCamX = Q(gCameraState.x);

    if ((gStageData.act == ACT_SLOT_BOSS) && ((gStageData.zone == ZONE_INDEX_4) || (gStageData.zone == ZONE_INDEX_5))) {
        if (gStageData.zone != ZONE_INDEX_4) {
            camState->qViewY = Q(gCameraState.y);
            return;
        }

        if (gCameraState.x < 1280) {
            camState->qViewY = Q(gCameraState.y);
            camState->qLimitTop = Q(1340);
        } else {
            camState->qViewY = Q(gCameraState.y);
            camState->qLimitTop = Q(1304);
        }
    } else {
        camState->qViewY = Q(gCameraState.y);
    }
}

void TriggerBossOrGoal_TaskDespawn(void) { Tasks_Kill(gRunningTask); }