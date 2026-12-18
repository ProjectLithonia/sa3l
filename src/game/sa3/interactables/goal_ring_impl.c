#include "global.h"
#include "core.h"
#include "sprite.h"
#include "trig.h"
#include "malloc_vram.h"
#include "lib/m4a/m4a.h"
#include "game/game_over.h"
#include "game/stage_clear_results.h"
#include "game/bosses.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/parameters/interactables.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/sa3/stage/stage.h"
#include "game/interactables/trigger_boss_and_goal_ring.h"
#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"
#include "constants/zones.h"

typedef struct {
    /* 0x00 */ EntitySpawnRefCounter base;
    /* 0x0C */ SpriteInstance sprites[2];
    /* 0x5C */ u8 *arenaState; // points to a single byte, not an array
    /* 0x60 */ s16 riseTimer;
    /* 0x64 */ s32 worldX;
    /* 0x68 */ s32 worldY;
} GoalRingImplEntity; /* 0x6C */

void GoalRingImpl_InitSprites(SpriteInstance *s);
void GoalRingImpl_RenderOrDespawn(void);
void GoalRingImpl_TaskCoopWaitArena(void);
void GoalRingImpl_TaskCoopWaitSync(void);
void GoalRingImpl_TaskCoopDelay(void);
void GoalRingImpl_StartRiseAway(void);
void GoalRingImpl_DrawIfOnScreen(void);

void GoalRingImpl_TaskAwaitTouch(void);
void GoalRingImpl_OnDestroy(struct TaskNode *);

// BossSpawnFn GoalRingImpl_Create;
struct TaskNode *GoalRingImpl_Create(u8 *arenaState, s32 worldX, s32 worldY);

void GoalRingImpl_TaskAwaitTouch(void)
{
    GoalRingImplEntity *ring = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &ring->sprites[0];
    s16 worldX, worldY;
    PlayerActor *p, *p2;
    worldX = ring->worldX;
    worldY = ring->worldY;
    GoalRingImpl_RenderOrDespawn();

    p = PLAYER_FROM_SLOT_A(PLAYER_SLOT_A);
    p2 = PLAYER_FROM_SLOT_A(PLAYER_SLOT_B);

    if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
        if ((!(p->moveState & MOVE_FLAG_DEAD) && Player_HitboxOverlapsSprite(s, worldX, worldY, 0, p, 0))
            || (!(p2->moveState & MOVE_FLAG_DEAD) && Player_HitboxOverlapsSprite(s, worldX, worldY, 0, p2, 0))
            || (gStageData.stageState == STAGE_STATE_FINISHED)) {
            PlayerSfx_Start(p, SFX_GOAL_RING);
            PlayerTag_AbortCharge(p);

            gStageData.stageState = STAGE_STATE_FINISHED;

            PlayerState_AssignHandler(p, Player_EnterGoalRunOffRight);
            GoalRingImpl_StartRiseAway();
        }
    } else {
        if (!(p->moveState & MOVE_FLAG_DEAD) && Player_HitboxOverlapsSprite(s, worldX, worldY, 0, p, 0)) {
            PlayerSfx_Start(p, SFX_GOAL_RING);
            PlayerTag_AbortCharge(p);

            gStageData.stageState = STAGE_STATE_FINISHED;

            if (ACTIVE_PLAY_MODE != PLAY_MODE_BOSS_TIME_TRIAL) {
                PlayerState_AssignHandler(p, Player_EnterGoalRunOffRight);
                PlayerState_AssignHandler(p2, Player_EnterGoalRunOffRight);
            } else {
                PlayerState_AssignHandler(p, Player_EnterGoalReached);
            }
            GoalRingImpl_StartRiseAway();
        }
    }
}

void GoalRingImpl_TaskRiseAway(void)
{
    GoalRingImplEntity *ring = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &ring->sprites[0];
    PlayerActor *p, *p2;
    s16 characterTemp, character1, character2;
    s16 i;

    if (ring->riseTimer++ >= 120) {
        if (ACTIVE_PLAY_MODE == PLAY_MODE_BOSS_TIME_TRIAL) {
            for (i = 0; i < SOLO_TEAM_SIZE; i++) {
                p = PLAYER_FROM_SLOT_A(i);
                PlayerState_AssignHandler(p, Player_EnterGoalVictoryPose);
            }

            Tasks_Kill(gRunningTask);
            return;
        } else {
            p = PLAYER_FROM_SLOT_A(0);
            character1 = p->identityBits.character;
            p2 = PLAYER_FROM_SLOT_A(1);
            character2 = p2->identityBits.character;

            StageController_DestroyPlayersAndCamera();
            TASKS_DESTROY_EVERY();

            BG_UPDATE_QUEUE_STALL();
            gBgSpriteListCount = 0;
            VRAM_COPY_QUEUE_STALL();

            if (gStageData.playerIndex > p->identityBits.partnerIndex) {
                characterTemp = character1;
                character1 = character2;
                character2 = characterTemp;
            }

            BossClear_Create(character1, character2);
        }
    } else {
        for (i = 0; i < (s32)ARRAY_COUNT(ring->sprites); i++, s++) {
            s->y -= (ring->riseTimer >> 3);

            if (s->y < -16) {
                s->y = -16;
            }

            if (s->playbackRate < SPRITE_PLAYBACK_RATE(4.0)) {
                s->playbackRate += (ring->riseTimer >> 1);
            }
        }

        GoalRingImpl_DrawIfOnScreen();
    }
}

void GoalRingImpl_InitSprites(SpriteInstance *s)
{
    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_GOAL_RING);
    s->animId = ANIMATION_GOAL_RING;
    s->variant = 0;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = Q(0);
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
    SpriteAnim_Step(s);

    s++;
    s->tiles = ANIM_VRAM_RESERVE_VARIANT(ANIMATION_GOAL_RING, 8);
    s->animId = ANIMATION_GOAL_RING;
    s->variant = 8;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = Q(0);
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1) | FRAME_BIT_MASK_SKIP_PALETTE_LOAD;
    SpriteAnim_Step(s);
}

void GoalRingImpl_RenderOrDespawn(void)
{
    GoalRingImplEntity *ring = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &ring->sprites[0];
    EntityPlacement *me = ring->base.placement;
    u16 screenX, screenY;
    s16 i;

    if (!EntitiesManager_IsWorldPosInRange(ring->worldX, ring->worldY)) {
        MARK_PLACEMENT_PENDING(me, ring->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    }

    screenX = ring->worldX - gCameraState.x;
    screenY = ring->worldY - gCameraState.y;

    for (i = 0; i < (s32)ARRAY_COUNT(ring->sprites); i++, s++) {
        s->x = screenX;
        s->y = screenY;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

struct TaskNode *GoalRingImpl_Create(u8 *arenaState, s32 worldX, s32 worldY)
{
    struct TaskNode *t = Tasks_Spawn(GoalRingImpl_TaskAwaitTouch, sizeof(GoalRingImplEntity), 0x2100, 0, GoalRingImpl_OnDestroy);
    GoalRingImplEntity *ring = TASK_PAYLOAD(t);
    SpriteInstance *s = &ring->sprites[0];
    s16 i;

    ring->arenaState = arenaState;
    ring->riseTimer = 0;
    ring->worldX = worldX;
    ring->worldY = worldY;

    for (i = 0; i < (s32)ARRAY_COUNT(ring->sprites); i++, s++) {
        // NOTE: SpriteInstance initialized to world-, not screen-pos
        s->x = worldX;
        s->y = worldY;
    }

    GoalRingImpl_InitSprites(&ring->sprites[0]);

    if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
        t->entryFn = GoalRingImpl_TaskCoopWaitArena;
    }

    return t;
}

void GoalRingImpl_OnDestroy(struct TaskNode *t)
{
    GoalRingImplEntity *ring = TASK_PAYLOAD(t);
    VramHeap_Release(ring->sprites[0].tiles);
    VramHeap_Release(ring->sprites[1].tiles);
}

void GoalRingImpl_TaskCoopWaitArena(void)
{
    GoalRingImplEntity *ring = TASK_PAYLOAD(gRunningTask);

    if (*ring->arenaState == 3) {
        Tasks_Kill(gRunningTask);
        return;
    }

    if ((*ring->arenaState == 2) && BossCommon_BeginCoopRegroup()) {
        gRunningTask->entryFn = GoalRingImpl_TaskCoopWaitSync;
    }

    GoalRingImpl_RenderOrDespawn();
}

void GoalRingImpl_TaskCoopWaitSync(void)
{
    GoalRingImplEntity *ring = TASK_PAYLOAD(gRunningTask);

    if (BossCommon_PollCoopRegroup()) {
        ring->base.counter = 0;
        gRunningTask->entryFn = GoalRingImpl_TaskCoopDelay;
    }

    GoalRingImpl_RenderOrDespawn();
}

void GoalRingImpl_TaskCoopDelay(void)
{
    GoalRingImplEntity *ring = TASK_PAYLOAD(gRunningTask);

    if (++ring->base.counter > 8) {
        gRunningTask->entryFn = GoalRingImpl_TaskAwaitTouch;
    }

    GoalRingImpl_RenderOrDespawn();
}

void GoalRingImpl_StartRiseAway()
{
    GoalRingImplEntity *ring = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s;

    ring->riseTimer = 0;

    s = &ring->sprites[0];
    s->variant = 4;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    gRunningTask->entryFn = GoalRingImpl_TaskRiseAway;
}

void GoalRingImpl_DrawIfOnScreen(void)
{
    GoalRingImplEntity *ring = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &ring->sprites[0];
    s16 screenX, screenY;
    s16 i;

    screenY = s->y;
    screenX = s->x;

    if (!OFFSCREEN_BEYOND_REGION(screenX, screenY)) {
        for (i = 0; i < (s32)ARRAY_COUNT(ring->sprites); i++, s++) {
            SpriteAnim_Step(s);
            SpriteDraw_Emit(s);
        }
    }
}
