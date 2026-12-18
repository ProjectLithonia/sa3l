#include "global.h"
#include "malloc_vram.h"
#include "task.h"
#include "mp_link_sync.h"
#include "game/game_over.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/songs.h"

typedef struct {
    EntitySpawnRef base;
    SpriteInstance s;
    u8 checkpointId;
} CheckpointEntity; /* size: 0x38 */

void Checkpoint_TaskWatchPlayers(void);
void Checkpoint_OnDestroy(struct TaskNode *);
void Checkpoint_InitSprite(SpriteInstance *s, s16 variant);
void Checkpoint_RenderOrDespawn(void);

void Checkpoint_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(Checkpoint_TaskWatchPlayers, sizeof(CheckpointEntity), 0x2100, 0, Checkpoint_OnDestroy);
    CheckpointEntity *checkpoint = TASK_PAYLOAD(t);
    SpriteInstance *s;
    s16 i;
    s16 variant;

    checkpoint->base.regionX = regionX;
    checkpoint->base.regionY = regionY;
    checkpoint->base.placement = me;
    checkpoint->base.savedPlacementX = me->x;
    checkpoint->base.id = id;

    i = FIRST_SET_BIT(me->params.rawParams[4], 8);

    checkpoint->checkpointId = i + 1;

    s = &checkpoint->s;
    s->x = WORLD_FROM_REGION_TILE(me->x, regionX);
    s->y = WORLD_FROM_REGION_TILE(me->y, regionY);

    MARK_PLACEMENT_SPAWNED(me);

    variant = 0;
    if (gStageData.lastCheckpointId >= checkpoint->checkpointId) {
        variant = 1;
    }
    Checkpoint_InitSprite(s, variant);
}

void Checkpoint_TaskWatchPlayers(void)
{
    CheckpointEntity *checkpoint = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &checkpoint->s;
    s32 worldX, worldY;
    s32 i;

    if (s->variant == 0) {
        EntityPlacement *me = checkpoint->base.placement;
        worldX = WORLD_FROM_REGION_TILE(checkpoint->base.savedPlacementX, checkpoint->base.regionX);
        worldY = WORLD_FROM_REGION_TILE(me->y, checkpoint->base.regionY);

        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            PlayerActor *p = PLAYER_FROM_SLOT_A(i);

            if (p->identityBits.inputSource != 2) {
                if (!EntitiesManager_IsPlayerOutOfLocalPlay(p) && Player_HitboxOverlapsSprite(s, worldX, worldY, 0, p, 0)) {
                    s->variant = 1;
                    StageAudio_PlaySong(SFX_CHECKPOINT);

                    gStageData.lastCheckpointId = checkpoint->checkpointId;
                    gStageData.checkpointTime = gStageData.stageClock;

                    gStageData.spawnPosX = worldX - 16;
                    gStageData.spawnPosY = worldY - 12;

                    if (PLAY_MODE_IS_LINKED(ACTIVE_PLAY_MODE)) {
                        if (p->identityBits.inputSource == 1) {
                            MpSync_QueueCheckpointEvent(checkpoint->checkpointId & 0x7, gStageData.spawnPosX, gStageData.spawnPosY);
                        }
                    }
                }
            }
        }
    }

    Checkpoint_RenderOrDespawn();
}

void Checkpoint_InitSprite(SpriteInstance *s, s16 variant)
{
    u32 tileCount;
    if (variant == 0) {
        tileCount = ANIM_TILE_BUDGET_VARIANT(ANIMATION_CHECKPOINT, 1);
    } else {
        tileCount = ANIM_TILE_BUDGET_VARIANT(ANIMATION_CHECKPOINT, 0);
    }
    s->tiles = VramHeap_Acquire(tileCount);

    s->animId = ANIMATION_CHECKPOINT;
    s->variant = ((variant == 0) ? 0 : 2);
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
    SpriteAnim_Step(s);
}

void Checkpoint_RenderOrDespawn(void)
{
    bool32 isInvisible = FALSE;
    CheckpointEntity *checkpoint = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &checkpoint->s;
    EntityPlacement *me = checkpoint->base.placement;
    s16 worldX, worldY;

    worldX = WORLD_FROM_REGION_TILE(checkpoint->base.savedPlacementX, checkpoint->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, checkpoint->base.regionY);

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        me->x = checkpoint->base.savedPlacementX;
        Tasks_Kill(gRunningTask);
        return;
    }

    s->x = worldX - gCameraState.x;
    s->y = worldY - gCameraState.y;

    if (gStageData.stageState == STAGE_STATE_INTRO) {
        if (gStageData.introObjFlags & INTRO_OBJ_TRANSLUCENT) {
            s->frameFlags |= FRAME_BIT_FIELD(OBJ_MODE, 1);
        } else {
            s->frameFlags &= ~FRAME_BIT_FIELD(OBJ_MODE, 1);
        }

        if (gStageData.introObjFlags & INTRO_OBJ_HIDDEN) {
            isInvisible = TRUE;
        }
    } else {
        s->frameFlags &= ~FRAME_BIT_FIELD(OBJ_MODE, 1);
    }

    if ((s16)SpriteAnim_Step(s) == ANIM_STEP_FINISHED) {
        if (s->variant == 1) {
            s->variant = 2;
        }
    }

    if (!isInvisible) {
        SpriteDraw_Emit(s);
    }
}

void Checkpoint_OnDestroy(struct TaskNode *t)
{
    CheckpointEntity *checkpoint = TASK_PAYLOAD(t);

    VramHeap_Release(checkpoint->s.tiles);
}