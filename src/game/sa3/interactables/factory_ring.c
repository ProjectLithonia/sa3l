#include "global.h"
#include "malloc_vram.h"
#include "sprite.h"
#include "mp_link_sync.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"

typedef struct {
    EntitySpawnRef base;
    SpriteInstance s;
} FactoryRingEntity; /* size: 0x34 */

void FactoryRing_TaskBoostPlayers(void);
void FactoryRing_OnDestroy(struct TaskNode *t);
void FactoryRing_LoadSprite(SpriteInstance *s);
void FactoryRing_RenderOrDespawn(void);

#define FACTORY_RING_BOOST_SPEED Q(4.0)

void FactoryRing_TaskBoostPlayers(void)
{
    FactoryRingEntity *ring = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &ring->s;
    EntityPlacement *me = ring->base.placement;
    PlayerActor *p, *partner;
    s16 worldX, worldY;

    worldX = WORLD_FROM_REGION_TILE(ring->base.savedPlacementX, ring->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, ring->base.regionY);

    p = &gPlayers[gStageData.playerIndex];

    if ((p->stateFn != PlayerState_SpawnWait) && (p->stateFn != Player_EnterSpawnWait)) {
        if (!(p->moveState & (MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_EXITING_ACT | MOVE_FLAG_DEAD))) {
            if (gStageData.playerIndex == 0) {
                if (Player_HitboxOverlapsSprite(s, worldX, worldY, 0, p, 0)) {
                    PlayerTag_AbortCharge(p);
                    PlayerBoost_Cancel(p);
                    PlayerSfx_Start(p, SFX_BIG_WARP_RING);
                    PlayerState_AssignHandler(p, PlayerGimmick_EnterFactoryRingWarp);

                    partner = &gPlayers[p->identityBits.partnerIndex];

                    if (partner->identityBits.inputSource == 2) {
                        PlayerState_AssignHandler(partner, PlayerGimmick_EnterFactoryRingWarp);
                    }

                    if (!PLAY_MODE_IS_SOLO(ACTIVE_PLAY_MODE)) {
                        MpSync_QueueWarpRingEvent(1, gStageData.zone, 1);
                    }

                    gStageData.stageState = STAGE_STATE_WARPING;
                }
            }
        }
    } else {
        s16 i;
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            if (i == 0) {
                p = &gPlayers[gStageData.playerIndex];
            } else {
                p = &gPlayers[p->identityBits.partnerIndex];
            }

            if (p->identityBits.inputSource == 1 || p->identityBits.inputSource == 2 || p->identityBits.inputSource == 4) {
                if (gStageData.warpId == 0) {
                    p->qSpeedAirX = FACTORY_RING_BOOST_SPEED;
                    p->moveState &= ~MOVE_FLAG_FACING_LEFT;
                }
            }
        }
    }

    FactoryRing_RenderOrDespawn();
}

void FactoryRing_RenderOrDespawn(void)
{
    FactoryRingEntity *ring = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &ring->s;
    EntityPlacement *me = ring->base.placement;
    s16 worldX, worldY;

    worldX = WORLD_FROM_REGION_TILE(ring->base.savedPlacementX, ring->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, ring->base.regionY);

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

void FactoryRing_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(FactoryRing_TaskBoostPlayers, sizeof(FactoryRingEntity), 0x2100, 0, FactoryRing_OnDestroy);
    FactoryRingEntity *ring = TASK_PAYLOAD(t);
    SpriteInstance *s;

    ring->base.regionX = regionX;
    ring->base.regionY = regionY;
    ring->base.placement = me;
    ring->base.savedPlacementX = me->x;
    ring->base.id = id;

    s = &ring->s;
    s->x = WORLD_FROM_REGION_TILE(me->x, regionX);
    s->y = WORLD_FROM_REGION_TILE(me->y, regionY);
    MARK_PLACEMENT_SPAWNED(me);

    FactoryRing_LoadSprite(s);
}

void FactoryRing_OnDestroy(struct TaskNode *t)
{
    FactoryRingEntity *ring = TASK_PAYLOAD(t);
    VramHeap_Release(ring->s.tiles);
}

void FactoryRing_LoadSprite(SpriteInstance *s)
{
    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_FACTORY_RING);
    s->animId = ANIMATION_FACTORY_RING;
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