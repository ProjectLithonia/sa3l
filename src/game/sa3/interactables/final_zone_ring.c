#include "global.h"
#include "malloc_vram.h"
#include "sprite.h"
#include "mp_link_sync.h" // MpSync_QueueWarpRingEvent
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/save.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/move_states.h"
#include "constants/songs.h"

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ s16 worldX;
    /* 0x36 */ s16 worldY;
} FinalZoneRingEntity; /* size: 0x38 */

void FinalZoneRing_TaskAwaitTouch(void);
void FinalZoneRing_RenderOrDespawn(void);
void FinalZoneRing_OnDestroy(struct TaskNode *t);
void FinalZoneRing_InitSprite(SpriteInstance *s);

void FinalZoneRing_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    if (ACTIVE_SAVE_PTR->zoneUnlockCount > ZONE_INDEX_FINALE) {
        struct TaskNode *t = Tasks_Spawn(FinalZoneRing_TaskAwaitTouch, sizeof(FinalZoneRingEntity), 0x2100, 0, FinalZoneRing_OnDestroy);
        FinalZoneRingEntity *ring = TASK_PAYLOAD(t);
        SpriteInstance *s;

        ring->base.regionX = regionX;
        ring->base.regionY = regionY;
        ring->base.placement = me;
        ring->base.savedPlacementX = me->x;
        ring->base.id = id;
        ring->worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
        ring->worldY = WORLD_FROM_REGION_TILE(me->y, regionY);

        s = &ring->s;
        s->x = ring->worldX - gCameraState.x;
        s->y = ring->worldY - gCameraState.y;
        FinalZoneRing_InitSprite(s);
    }

    MARK_PLACEMENT_SPAWNED(me);
}

void FinalZoneRing_TaskAwaitTouch(void)
{
    FinalZoneRingEntity *ring = TASK_PAYLOAD(gRunningTask);
    PlayerActor *p = &gPlayers[gStageData.playerIndex];
    PlayerActor *partner;

    if (!(p->moveState & (MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_EXITING_ACT | MOVE_FLAG_DEAD))) {
        if (gStageData.playerIndex == PLAYABLE_SONIC) {
            SpriteInstance *s = &ring->s;

            if (Player_HitboxOverlapsSprite(s, ring->worldX, ring->worldY, 0, p, 0)) {
                PlayerTag_AbortCharge(p);

                gStageData.nextMapIndex = LEVEL_ID_ALTAR_EMERALD;
                gStageData.nextWarpId = 0;

                PlayerState_AssignHandler(p, PlayerGimmick_EnterWarpRing);

                partner = &gPlayers[p->identityBits.partnerIndex];

                if (partner->identityBits.inputSource == 0x2) {
                    PlayerState_AssignHandler(partner, PlayerGimmick_EnterWarpRing);
                }

                PlayerSfx_Start(p, SFX_BIG_WARP_RING);

                if (PLAY_MODE_IS_LINKED(ACTIVE_PLAY_MODE)) {
                    if (p->identityBits.inputSource == 0x1) {
                        u8 maybeStageId = 71;
                        MpSync_QueueWarpRingEvent(maybeStageId, 0, gStageData.nextWarpId);
                    }
                }
            }
        }
    }

    FinalZoneRing_RenderOrDespawn();
}

void FinalZoneRing_RenderOrDespawn(void)
{
    FinalZoneRingEntity *ring = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &ring->s;
    EntityPlacement *me = ring->base.placement;
    s32 worldX, worldY;

    worldX = ring->worldX;
    worldY = ring->worldY;

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        me->x = ring->base.savedPlacementX;
        Tasks_Kill(gRunningTask);
        return;
    }

    s->x = worldX - gCameraState.x;
    s->y = worldY - gCameraState.y;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void FinalZoneRing_OnDestroy(struct TaskNode *t)
{
    FinalZoneRingEntity *ring = TASK_PAYLOAD(t);

    VramHeap_Release(ring->s.tiles);
}

void FinalZoneRing_InitSprite(SpriteInstance *s)
{
    // TODO: Use ANIM_VRAM_RESERVE() here with the proper anim!
    s->tiles = VramHeap_Acquire(36);
    s->animId = ANIMATION_FINALZONE_RING;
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
}