#include "global.h"
#include "malloc_vram.h"
#include "task.h"
#include "mp_link_sync.h" // MpSync_QueueWarpRingEvent
#include "game/game.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/save.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance sprRingMain;
    /* 0x34 */ SpriteInstance sprClearedCrown;
    /* 0x5C */ s16 worldX;
    /* 0x5E */ s16 worldY;
    /* 0x60 */ u8 reserved60;
    /* 0x61 */ u8 act;
    /* 0x62 */ u8 exitFacingLeft;
    /* 0x63 */ u8 alreadyCleared;
} ActRingState; /* size: 0x64 */

void ActRing_TaskAwaitPlayer(void);
void ActRing_OnDestroy(struct TaskNode *);
static void ActRing_InitSprites(ActRingState *);
bool32 ActRing_RenderOrDespawn(void);

void ActRing_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(ActRing_TaskAwaitPlayer, sizeof(ActRingState), 0x2100, 0, ActRing_OnDestroy);
    ActRingState *ring = TASK_PAYLOAD(t);
    s16 act;

    ring->base.regionX = regionX;
    ring->base.regionY = regionY;
    ring->base.placement = me;
    ring->base.savedPlacementX = me->x;
    ring->base.id = id;

    for (act = 0; act < 3; act++) {
        if (BIT_EXTRACT(me->params.rawParams[4], act)) {
            break;
        }
    }

    ring->worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    ring->worldY = WORLD_FROM_REGION_TILE(me->y, regionY);
    ring->act = act;
    ring->reserved60 = 0;
    ring->exitFacingLeft = me->params.rawParams[4] >> 7;
    ring->alreadyCleared = BIT_EXTRACT(ACTIVE_SAVE_PTR->stageClearBits[gStageData.zone], act);

    {
        SpriteInstance *s = &ring->sprRingMain;
        s->x = ring->worldX - gCameraState.x;
        s->y = ring->worldY - gCameraState.y;
    }

    MARK_PLACEMENT_SPAWNED(me);

    ActRing_InitSprites(ring);
}

void ActRing_TaskAwaitPlayer(void)
{
    PlayerActor *p = &gPlayers[gStageData.playerIndex];
    ActRingState *ring = TASK_PAYLOAD(gRunningTask);
    PlayerActor *partner;
    s16 i;

    if ((p->stateFn != PlayerState_SpawnWait) && (p->stateFn != Player_EnterSpawnWait)) {
        if (!(p->moveState & (MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_EXITING_ACT | MOVE_FLAG_DEAD)) && (gStageData.playerIndex == PLAYABLE_SONIC)) {
            SpriteInstance *s = &ring->sprRingMain;
            s16 worldX = ring->worldX;
            s16 worldY = ring->worldY;
            if (Player_HitboxOverlapsSprite(s, worldX, worldY, 0, p, 0)) {
                PlayerTag_AbortCharge(p);
                PlayerBoost_Cancel(p);
                PlayerSfx_Start(p, SFX_BIG_WARP_RING);

                gStageData.nextMapIndex = LEVEL_ID_OF(gStageData.zone, ring->act) + ACT_SLOT_STAGE_1;
                gStageData.nextWarpId = 0;

                PlayerState_AssignHandler(p, PlayerGimmick_EnterWarpRing);

                partner = &gPlayers[p->identityBits.partnerIndex];

                if (partner->identityBits.inputSource == 2) {
                    PlayerState_AssignHandler(partner, PlayerGimmick_EnterWarpRing);
                }

                if (PLAY_MODE_IS_LINKED(ACTIVE_PLAY_MODE)) {
                    MpSync_QueueWarpRingEvent((u8)gStageData.nextMapIndex, 0, gStageData.nextWarpId);
                }

                gStageData.stageState = STAGE_STATE_WARPING;
            }
        }
    } else {
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            p = PLAYER_FROM_SLOT_A(i);

            if ((p->identityBits.inputSource == 1) || (p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 4)) {
                if (gStageData.warpId == (ring->act + 1)) {
                    if (ring->exitFacingLeft != 0) {
                        p->qSpeedAirX = -Q(4);
                        p->moveState |= MOVE_FLAG_FACING_LEFT;
                    } else {
                        p->qSpeedAirX = +Q(4);
                        p->moveState &= ~MOVE_FLAG_FACING_LEFT;
                    }
                }
            }
        }
    }

    ActRing_RenderOrDespawn();
}

static void ActRing_InitSprites(ActRingState *ring)
{
    SpriteInstance *s = &ring->sprRingMain;
    u8 act = ring->act;

    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_ACT_RING);
    s->animId = ANIMATION_ACT_RING;
    s->variant = act;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
    SpriteAnim_Step(s);

    if (ring->alreadyCleared) {
        // Add crown on-top
        s = &ring->sprClearedCrown;
        s->tiles = ANIM_VRAM_RESERVE_VARIANT(ANIMATION_ACT_RING, 3);
        s->animId = ANIMATION_ACT_RING;
        s->variant = 3;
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
}

bool32 ActRing_RenderOrDespawn(void)
{
    ActRingState *ring = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &ring->sprRingMain;
    EntityPlacement *me = ring->base.placement;
    s16 worldX, worldY;

    worldX = ring->worldX;
    worldY = ring->worldY;

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        MARK_PLACEMENT_PENDING(me, ring->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return FALSE;
    } else {
        s->x = worldX - gCameraState.x;
        s->y = worldY - gCameraState.y;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);

        if (ring->alreadyCleared) {
            SpriteInstance *s = &ring->sprClearedCrown;
            s->x = worldX - gCameraState.x;
            s->y = worldY - gCameraState.y;
            SpriteAnim_Step(s);
            SpriteDraw_Emit(s);
        }
    }

    return TRUE;
}

void ActRing_OnDestroy(struct TaskNode *t)
{
    ActRingState *ring = TASK_PAYLOAD(t);

    VramHeap_Release(ring->sprRingMain.tiles);

    if (ring->alreadyCleared) {
        VramHeap_Release(ring->sprClearedCrown.tiles);
    }
}

void ActRing_TaskDisplayOnly(void) { ActRing_RenderOrDespawn(); }