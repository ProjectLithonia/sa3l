#include "global.h"
#include "core.h"
#include "sprite.h"
#include "trig.h"
#include "malloc_vram.h"
#include "mp_link_sync.h" // MpSync_QueueWarpRingEvent
#include "game/game_over.h" // StageAudio_PlaySong
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/intro.h" // StageIntro_PresentZoneBanner
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/save.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"
#include "constants/zones.h"

typedef struct {
    /* 0x00 */ EntitySpawnRefCounter base;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ u8 destZone;
} ZoneGate; /* size: 0x38 */

void ZoneWarp_TaskAwaitPlayer(void);
void ZoneWarp_RenderOrDespawn(void);
void ZoneWarp_TaskCenterPlayer(void);
void ZoneWarp_TaskWaitConfirm(void);
void ZoneWarp_TaskWarpToZone(void);
void ZoneWarp_TaskReleasePlayer(void);
void ZoneWarp_OnDestroy(struct TaskNode *);

// TODO: For some reason the callsite only matches with s16 zoneId.
//       But the code itself needs zoneId to be u16, which makes sense.
static void ZoneWarp_InitSprite(s16 zoneId, SpriteInstance *s);

void ZoneWarp_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    s16 zoneId;

    for (zoneId = 0; zoneId < 6; zoneId++) {
        if (BIT_EXTRACT(me->params.rawParams[4], zoneId)) {
            break;
        }
    }

    if (gStageData.zone <= zoneId) {
        zoneId++;
    }

    if (ACTIVE_SAVE_PTR->zoneUnlockCount - 1 >= zoneId) {
        struct TaskNode *t = Tasks_Spawn(ZoneWarp_TaskAwaitPlayer, sizeof(ZoneGate), 0x2100, 0, ZoneWarp_OnDestroy);
        ZoneGate *warp = TASK_PAYLOAD(t);
        SpriteInstance *s = &warp->s;

        warp->base.regionX = regionX;
        warp->base.regionY = regionY;
        warp->base.placement = me;
        warp->base.savedPlacementX = me->x;
        warp->base.id = id;
        warp->destZone = zoneId;

        s->x = WORLD_FROM_REGION_TILE(me->x, regionX);
        s->y = WORLD_FROM_REGION_TILE(me->y, regionY);

        MARK_PLACEMENT_SPAWNED(me);
        ZoneWarp_InitSprite(zoneId, s);
    }
}

void ZoneWarp_TaskAwaitPlayer(void)
{
    ZoneGate *warp = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &warp->s;
    EntityPlacement *me = warp->base.placement;
    PlayerActor *p = PLAYER_FROM_SLOT_A(PLAYER_SLOT_A);
    s16 worldX, worldY;

    worldX = WORLD_FROM_REGION_TILE(warp->base.savedPlacementX, warp->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, warp->base.regionY);

    if (!EntitiesManager_IsPlayerOutOfLocalPlay(p) && (gStageData.playerIndex == 0)) {
        if (Player_HitboxOverlapsSprite(s, worldX, worldY, 0, p, 0)) {
            PlayerTag_AbortCharge(p);

            p->moveState |= (MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_OBJECT_CONTROLLED | MOVE_FLAG_SPINNING);

            p->identityBits.animState = PAS_ROLL;
            p->qSpeedGround = 0;
            p->qSpeedAirX = 0;
            p->qSpeedAirY = 0;

            PlayerFlight_StopLoopSfx(p);
            StageAudio_PlaySong(SFX_SPIN_ATTACK);
            gRunningTask->entryFn = ZoneWarp_TaskCenterPlayer;
        }
    }

    ZoneWarp_RenderOrDespawn();
}

void ZoneWarp_TaskCenterPlayer(void)
{
    PlayerActor *p = PLAYER_FROM_SLOT_A(PLAYER_SLOT_A);
    ZoneGate *warp = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = warp->base.placement;
    s16 qWorldX16, qWorldY16;
    s32 qWorldX, qWorldY;

    // TODO: Match directly using Q() ?
    qWorldX16 = WORLD_FROM_REGION_TILE(warp->base.savedPlacementX, warp->base.regionX);
    qWorldY16 = WORLD_FROM_REGION_TILE(me->y, warp->base.regionY);

    qWorldX = Q(qWorldX16);
    qWorldY = Q(qWorldY16);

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

    if (qWorldY != p->qWorldY) {
        if (qWorldY < p->qWorldY) {
            p->qWorldY -= Q(2);

            if (p->qWorldY <= qWorldY) {
                p->qWorldY = qWorldY;
            }
        } else {
            p->qWorldY += Q(2);

            if (p->qWorldY >= qWorldY) {
                p->qWorldY = qWorldY;
            }
        }
    }

    if ((qWorldX == p->qWorldX) && (qWorldY == p->qWorldY)) {
        gRunningTask->entryFn = ZoneWarp_TaskWaitConfirm;
        warp->base.counter = 120;
    }

    ZoneWarp_RenderOrDespawn();

    if (p->moveState & MOVE_FLAG_TAG_SUMMONED) {
        gRunningTask->entryFn = ZoneWarp_TaskReleasePlayer;
        warp->base.counter = 30;
    }
}

void ZoneWarp_TaskWaitConfirm(void)
{
    PlayerActor *p = PLAYER_FROM_SLOT_A(PLAYER_SLOT_A);
    ZoneGate *warp = TASK_PAYLOAD(gRunningTask);

    ZoneWarp_RenderOrDespawn();

    p->identityBits.hideLimbsOnce = 1;

    warp->base.counter--;

    if ((p->heldKeys & DPAD_DOWN) || (p->moveState & MOVE_FLAG_TAG_SUMMONED)) {
        PlayerState_AssignHandler(p, Player_EnterSpinFall);
        gRunningTask->entryFn = ZoneWarp_TaskReleasePlayer;
        warp->base.counter = 30;
    } else if ((warp->base.counter == 0) || (p->heldKeys & DPAD_UP)) {
        gRunningTask->entryFn = ZoneWarp_TaskWarpToZone;
        warp->base.counter = 30;
    }
}

void ZoneWarp_TaskWarpToZone(void)
{
    ZoneGate *warp = TASK_PAYLOAD(gRunningTask);

    gStageData.zone = warp->destZone;
    gStageData.act = ACT_SLOT_HUB_AREA;
    gStageData.mapId = LEVEL_ID_OF(warp->destZone, ACT_SLOT_HUB_AREA);
    gStageData.nextMapIndex = LEVEL_ID_OF(warp->destZone, ACT_SLOT_HUB_AREA);
    gStageData.nextWarpId = 0;

    if (PLAY_MODE_IS_LINKED(ACTIVE_PLAY_MODE)) {
        MpSync_QueueWarpRingEvent(LEVEL_ID_OF(gStageData.zone, gStageData.act), 0, 0);
    }

    StageController_DestroyPlayersAndCamera();

    TASKS_DESTROY_EVERY();

    BG_UPDATE_QUEUE_STALL();
    gBgSpriteListCount = 0;
    VRAM_COPY_QUEUE_STALL();

    StageIntro_PresentZoneBanner(gStageData.zone, 0, 0);
}

void ZoneWarp_TaskReleasePlayer(void)
{
    PlayerActor *p = PLAYER_FROM_SLOT_A(PLAYER_SLOT_A);
    ZoneGate *warp = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &warp->s;
    EntityPlacement *me = warp->base.placement;
    s16 worldX, worldY;

    worldX = WORLD_FROM_REGION_TILE(warp->base.savedPlacementX, warp->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, warp->base.regionY);

    p->qWorldY += p->qSpeedAirY;
    p->qSpeedAirY += Q(42. / 256.);
    ZoneWarp_RenderOrDespawn();

    if (--warp->base.counter == 0) {
        if (!Player_HitboxOverlapsSprite(s, worldX, worldY, 0, p, 0)) {
            p->moveState &= ~MOVE_FLAG_OBJECT_CONTROLLED;
            gRunningTask->entryFn = ZoneWarp_TaskAwaitPlayer;
        }
    }
}

void ZoneWarp_RenderOrDespawn(void)
{
    ZoneGate *warp = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &warp->s;
    EntityPlacement *me = warp->base.placement;
    s16 worldX, worldY;

    worldX = WORLD_FROM_REGION_TILE(warp->base.savedPlacementX, warp->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, warp->base.regionY);

    s->x = worldX - gCameraState.x;
    s->y = worldY - gCameraState.y;

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        MARK_PLACEMENT_PENDING(me, warp->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    } else {
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void ZoneWarp_OnDestroy(struct TaskNode *t)
{
    ZoneGate *zone = TASK_PAYLOAD(t);
    VramHeap_Release(zone->s.tiles);
}

static void ZoneWarp_InitSprite(s16 in_zoneId, SpriteInstance *s)
{
    u16 zoneId = in_zoneId;

    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_ZONE_WARP);
    s->animId = ANIMATION_ZONE_WARP;
    s->variant = (zoneId * 2 + 1);
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(8);
    s->scriptPos = 0;
    s->qFrameTimer = Q(0);
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 0);
}