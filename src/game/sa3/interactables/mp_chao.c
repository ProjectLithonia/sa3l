#include "global.h"
#include "task.h"
#include "malloc_vram.h"
#include "mp_link_sync.h"
#include "game/sa3/multiplayer/singlepak/chao.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ s16 worldX;
    /* 0x36 */ s16 worldY;
    /* 0x38 */ u8 reserved38;
} MpChao; /* size: 0x3C */

static void MpChao_TaskAwaitPickup(void);
static void MpChao_UpdateDisplay(void);
static void MpChao_OnDestroy(struct TaskNode *t);
static void MpChao_InitSprite(SpriteInstance *s);

void MpChao_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    u32 uData = me->params.rawParams[4];

    if (gStageData.cheeseTask == NULL) {
        u32 activeChaoId = gMpLinkSyncSession.characterChoice;

        if (activeChaoId == uData) {
            struct TaskNode *t = Tasks_Spawn(MpChao_TaskAwaitPickup, sizeof(MpChao), 0x2100, 0, MpChao_OnDestroy);
            MpChao *ia = TASK_PAYLOAD(t);
            SpriteInstance *s;

            ia->base.regionX = regionX;
            ia->base.regionY = regionY;
            ia->base.placement = me;
            ia->base.savedPlacementX = me->x;
            ia->base.id = id;

            ia->worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
            ia->worldY = WORLD_FROM_REGION_TILE(me->y, regionY);
            ia->reserved38 = activeChaoId;

            s = &ia->s;
            s->x = ia->worldX - gCameraState.x;
            s->y = ia->worldY - gCameraState.y;
            MpChao_InitSprite(s);
        }
    }

    MARK_PLACEMENT_SPAWNED(me);
}

static void MpChao_TaskAwaitPickup(void)
{
    bool32 chaoExists = FALSE;
    MpChao *ia = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &ia->s;
    PlayerActor *p = &gPlayers[gStageData.playerIndex];
    // NOTE: Changing worldX|Y to s32 is non-matching
    s16 worldX, worldY;

    worldX = ia->worldX;
    worldY = ia->worldY;

    if (Player_HitboxOverlapsSprite(s, worldX, worldY, 0, p, 0)) {
        MpSync_QueueOpponentChoiceEvent(gStageData.playerIndex);

        SinglePakChao_Spawn(p, worldX, worldY);
        chaoExists = TRUE;
    }

    if (gStageData.cheeseTask != NULL) {
        chaoExists = TRUE;
    }

    if (chaoExists) {
        Tasks_Kill(gRunningTask);
        return;
    } else {
        MpChao_UpdateDisplay();
    }
}

static void MpChao_UpdateDisplay(void)
{
    MpChao *ia = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &ia->s;
    EntityPlacement *me = ia->base.placement;
    s16 worldX, worldY;

    worldX = ia->worldX;
    worldY = ia->worldY;

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        me->x = ia->base.savedPlacementX;
        Tasks_Kill(gRunningTask);
        return;
    } else {
        s->x = worldX - gCameraState.x;
        s->y = worldY - gCameraState.y;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

static void MpChao_OnDestroy(struct TaskNode *t)
{
    MpChao *ia = TASK_PAYLOAD(t);
    VramHeap_Release(ia->s.tiles);
}

static void MpChao_InitSprite(SpriteInstance *s)
{
    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_CHAO_SITTING);
    s->animId = ANIMATION_CHAO_SITTING;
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