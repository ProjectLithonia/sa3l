#include "global.h"
#include "task.h"
#include "malloc_vram.h"
#include "game/game_over.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/shared/entities_manager.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"
#include "constants/zones.h"

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance s[2];
    /* 0x5C */ s16 riseTimer;
} GoalRingEntity; /* 0x60 */

void GoalRing_TaskAwaitTouch(void);
void GoalRing_OnDestroy(struct TaskNode *);
void GoalRing_InitSprites(SpriteInstance *);
void GoalRing_RenderOrDespawn(void);
void GoalRing_StartRiseAway(void);
void GoalRing_DrawIfOnScreen(void);

void GoalRing_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    if (gStageData.stageState == STAGE_STATE_PLAYING) {
        struct TaskNode *t = Tasks_Spawn(GoalRing_TaskAwaitTouch, sizeof(GoalRingEntity), 0x2100, 0, GoalRing_OnDestroy);
        GoalRingEntity *ring = TASK_PAYLOAD(t);
        SpriteInstance *s = &ring->s[0];
        s16 i;

        ring->base.regionX = regionX;
        ring->base.regionY = regionY;
        ring->base.placement = me;
        ring->base.savedPlacementX = me->x;
        ring->base.id = id;

        for (i = 0; i < (s32)ARRAY_COUNT(ring->s); i++, s++) {
            // NOTE: Technically this is incorrect, since SpriteInstance
            //       coordinates are usually in screen-space.
            s->x = WORLD_FROM_REGION_TILE(me->x, regionX);
            s->y = WORLD_FROM_REGION_TILE(me->y, regionY);
        }

        MARK_PLACEMENT_SPAWNED(me);

        GoalRing_InitSprites(ring->s);
    }
}

void GoalRing_TaskAwaitTouch(void)
{
    GoalRingEntity *ring = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &ring->s[0];
    EntityPlacement *me = ring->base.placement;
    s16 worldX, worldY;
    PlayerActor *player, *partner;

    worldX = WORLD_FROM_REGION_TILE(ring->base.savedPlacementX, ring->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, ring->base.regionY);

    GoalRing_RenderOrDespawn();

    player = &gPlayers[gStageData.playerIndex];
    partner = &gPlayers[player->identityBits.partnerIndex];

    if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
        if ((!(player->moveState & MOVE_FLAG_DEAD) && Player_HitboxOverlapsSprite(s, worldX, worldY, 0, player, 0))
            || (!(partner->moveState & MOVE_FLAG_DEAD) && Player_HitboxOverlapsSprite(s, worldX, worldY, 0, partner, 0)) || (gStageData.stageState == STAGE_STATE_FINISHED)) {
            PlayerSfx_Start(player, SFX_GOAL_RING);
            PlayerState_AssignHandler(player, Player_EnterGoalReached);
            gStageData.stageState = STAGE_STATE_FINISHED;
            GoalRing_StartRiseAway();
        }
    } else if ((!(player->moveState & (MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_DEAD)) && Player_HitboxOverlapsSprite(s, worldX, worldY, 0, player, 0))
               || (gStageData.stageState == STAGE_STATE_FINISHED)) {
        bool32 alreadyFinished = (gStageData.stageState == STAGE_STATE_FINISHED) ? TRUE : FALSE;

        PlayerSfx_Start(player, SFX_GOAL_RING);
        PlayerState_AssignHandler(player, Player_EnterGoalReached);

        if (PLAY_MODE_IS_SOLO(ACTIVE_PLAY_MODE) || ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
            partner = &gPlayers[player->identityBits.partnerIndex];

            if (partner->identityBits.inputSource == 2) {
                PlayerState_AssignHandler(partner, Player_EnterGoalReached);
            }
        }

        gStageData.stageState = STAGE_STATE_FINISHED;

        if ((ACTIVE_PLAY_MODE == GAME_MODE_MP_MULTI_PACK) && !alreadyFinished) {
            s32 outcomeBits = 0x55; // = 0b01010101;
            outcomeBits -= (1 << gStageData.playerIndex * 2);
            outcomeBits -= (1 << player->identityBits.partnerIndex * 2);
            gStageData.vsOutcomes = outcomeBits;

#ifdef APPLY_ORIGINAL_BUGFIXES
            if (gStageData.taskStageController != NULL)
#endif
            {
                gStageData.taskStageController->entryFn = StageController_TaskVsResolveWinner;
            }
        }

        GoalRing_StartRiseAway();
    }
}

void GoalRing_TaskRiseAway(void)
{
    GoalRingEntity *ring = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &ring->s[0];
    s16 i;

    if (++ring->riseTimer > DURATION_FRAMES(0, 2)) {
        ring->riseTimer = 0;

        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            PlayerActor *p = PLAYER_FROM_SLOT_A(i);

            PlayerState_AssignHandler(p, Player_EnterGoalVictoryPose);
        }

        MARK_PLACEMENT_PENDING(ring->base.placement, ring->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    } else {
        for (i = 0; i < (s32)ARRAY_COUNT(ring->s); i++, s++) {
            s->y -= (ring->riseTimer >> 3);

            if (s->y < -16) {
                s->y = -16;
            }

            if (s->playbackRate < SPRITE_PLAYBACK_RATE(4.0)) {
                s->playbackRate += (ring->riseTimer >> 1);
            }
        }

        GoalRing_DrawIfOnScreen();
    }
}

void GoalRing_InitSprites(SpriteInstance *s)
{
    // Main sprite
    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_GOAL_RING);
    s->animId = ANIMATION_GOAL_RING;
    s->variant = 0;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
    SpriteAnim_Step(s);
    s++;

    // Sparkle effect
    s->tiles = ANIM_VRAM_RESERVE_VARIANT(ANIMATION_GOAL_RING, 8);
    s->animId = ANIMATION_GOAL_RING;
    s->variant = 8;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(23);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(SKIP_PALETTE_LOAD, 1) | FRAME_BIT_FIELD(PRIORITY, 1);
    SpriteAnim_Step(s);
    s++;
}

void GoalRing_RenderOrDespawn(void)
{
    GoalRingEntity *ring = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &ring->s[0];
    EntityPlacement *me = ring->base.placement;
    s16 worldX, worldY;

    worldX = WORLD_FROM_REGION_TILE(ring->base.savedPlacementX, ring->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, ring->base.regionY);

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        MARK_PLACEMENT_PENDING(me, ring->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    } else {
        // NOTE: worldX/Y are screenX/Y after this
        worldX = worldX - gCameraState.x;
        worldY = worldY - gCameraState.y;

        s->x = worldX;
        s->y = worldY;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);

        s++;
        s->x = worldX;
        s->y = worldY;
        SpriteAnim_Step(s);

        Sprite_DisplayCulledSubframes(s);
    }
}

void GoalRing_OnDestroy(struct TaskNode *t)
{
    GoalRingEntity *ring = TASK_PAYLOAD(t);
    VramHeap_Release(ring->s[0].tiles);
    VramHeap_Release(ring->s[1].tiles);
}

void GoalRing_StartRiseAway(void)
{
    GoalRingEntity *ring = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s;

    ring->riseTimer = 0;

    s = &ring->s[0];
    s->variant = 4;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    gRunningTask->entryFn = GoalRing_TaskRiseAway;
}

void GoalRing_DrawIfOnScreen(void)
{
    GoalRingEntity *ring = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &ring->s[0];
    s16 x = s->x;
    s16 y = s->y;

    if (!OFFSCREEN_BEYOND_REGION(x, y)) {
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);

        s = &ring->s[1];
        SpriteAnim_Step(s);
        Sprite_DisplayCulledSubframes(s);
    }
}