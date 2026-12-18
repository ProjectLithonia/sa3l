#include "global.h"
#include "malloc_vram.h"
#include "game/game_over.h"
#include "sprite.h"
#include "game/badnik_common.h"
#include "game/shared/entities_manager.h"
#include "game/shared/stage/camera.h"
#include "game/save.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/songs.h"

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ s16 worldX;
    /* 0x36 */ s16 worldY;
    /* 0x38 */ u8 keyVariant;
} SpecialKeyEntity; /* size: 0x3C */

void SpecialKey_TaskAwaitPickup(void);
void SpecialKey_TaskCollectEffect(void);
void SpecialKey_RenderOrDespawn(void);
void SpecialKey_OnDestroy(struct TaskNode *);

static void SpecialKey_InitSprite(SpriteInstance *s);

void SpecialKey_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{

    u8 bits = me->params.rawParams[4];

    bits = SOLE_SET_BIT(bits, 8);

    if ((ACTIVE_PLAY_MODE == PLAY_MODE_SOLO) && (gStageData.actSpKeyTaken == 0)) {
        if (ACTIVE_SAVE_PTR->chaoFoundMask[gStageData.zone] == CHAO_FOUND_MASK_FULL) {
            if ((bits & 1) == (gStageData.specialKeyVariant & 1)) {
                struct TaskNode *t = Tasks_Spawn(SpecialKey_TaskAwaitPickup, sizeof(SpecialKeyEntity), 0x2100, 0, SpecialKey_OnDestroy);
                SpecialKeyEntity *key = TASK_PAYLOAD(t);
                SpriteInstance *s;

                key->base.regionX = regionX;
                key->base.regionY = regionY;
                key->base.placement = me;
                key->base.savedPlacementX = me->x;
                key->base.id = id;

                key->worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
                key->worldY = WORLD_FROM_REGION_TILE(me->y, regionY);
                key->keyVariant = bits;

                s = &key->s;
                s->x = key->worldX - gCameraState.x;
                s->y = key->worldY - gCameraState.y;
                SpecialKey_InitSprite(s);
            }
        }
    }

    MARK_PLACEMENT_SPAWNED(me);
}

void SpecialKey_TaskAwaitPickup(void)
{
    SpriteInstance *s;
    PlayerActor *p;
    s16 worldX, worldY;
    SpecialKeyEntity *key = TASK_PAYLOAD(gRunningTask);
#ifndef APPLY_ORIGINAL_BUGFIXES
    CheeseFollower *cheese = TASK_PAYLOAD(gStageData.cheeseTask);
#else
    CheeseFollower *cheese = (gStageData.cheeseTask) ? TASK_PAYLOAD(gStageData.cheeseTask) : NULL;
#endif

    worldX = key->worldX;
    worldY = key->worldY;
    s = &key->s;

    p = &gPlayers[gStageData.playerIndex];

#ifdef APPLY_ORIGINAL_BUGFIXES
    if (cheese) {
        if (cheese->moveState & 0x4) {
            Player_OfferCheeseFetchTarget(Q(worldX), Q(worldY));
        }

        if (Player_HitboxOverlapsSprite(s, worldX, worldY, 0, p, 0)) {
            s->animId = ANIMATION_RING_COLLECT_EFFECT;
            s->variant = 0;
            gRunningTask->entryFn = SpecialKey_TaskCollectEffect;
            gStageData.actSpKeyTaken = 1;
            StageAudio_PlaySong(SFX_SPECIAL_KEY);
        } else {
            PlayerActor *p2 = cheese->player;
            if (((p2->identityBits.inputSource == 1) || (p2->identityBits.inputSource == 4)) && ((cheese->moveState & 0x6) == 0x6)
                && (Badnik_IsHitByCheese(s) == TRUE)) {
                Tasks_Kill(gRunningTask);
                gStageData.actSpKeyTaken = 1;
                StageAudio_PlaySong(SFX_SPECIAL_KEY);
                return;
            } else {
                SpecialKey_RenderOrDespawn();
            }
        }
    } else {
        if (Player_HitboxOverlapsSprite(s, worldX, worldY, 0, p, 0)) {
            s->animId = ANIMATION_RING_COLLECT_EFFECT;
            s->variant = 0;
            gRunningTask->entryFn = SpecialKey_TaskCollectEffect;
            gStageData.actSpKeyTaken = 1;
            StageAudio_PlaySong(SFX_SPECIAL_KEY);
        } else {
            SpecialKey_RenderOrDespawn();
        }
    }
#else
    /* Matching code in the original game */
    if (cheese->moveState & CMS_FOLLOWING) {
        Player_OfferCheeseFetchTarget(Q(worldX), Q(worldY));
    }

    if (Player_HitboxOverlapsSprite(s, worldX, worldY, 0, p, 0)) {
        s->animId = ANIMATION_RING_COLLECT_EFFECT;
        s->variant = 0;
        gRunningTask->entryFn = SpecialKey_TaskCollectEffect;
        gStageData.actSpKeyTaken = 1;
        StageAudio_PlaySong(SFX_SPECIAL_KEY);
    } else {
        PlayerActor *p2 = cheese->player;
        if (((p2->identityBits.inputSource == 1) || (p2->identityBits.inputSource == 4)) && ((cheese->moveState & (CMS_FOLLOWING | CMS_ATTACKING)) == (CMS_FOLLOWING | CMS_ATTACKING))
            && (Badnik_IsHitByCheese(s) == TRUE)) {
            Tasks_Kill(gRunningTask);
            gStageData.actSpKeyTaken = 1;
            StageAudio_PlaySong(SFX_SPECIAL_KEY);
            return;
        } else {
            SpecialKey_RenderOrDespawn();
        }
    }
#endif
}

void SpecialKey_RenderOrDespawn(void)
{
    SpecialKeyEntity *key = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &key->s;
    EntityPlacement *me = key->base.placement;
    s16 worldX, worldY;

    worldX = key->worldX;
    worldY = key->worldY;

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        me->x = key->base.savedPlacementX;
        Tasks_Kill(gRunningTask);
        return;
    } else {
        s->x = worldX - gCameraState.x;
        s->y = worldY - gCameraState.y;

        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void SpecialKey_OnDestroy(struct TaskNode *t)
{
    SpecialKeyEntity *key = TASK_PAYLOAD(t);
    VramHeap_Release(key->s.tiles);
}

void SpecialKey_TaskCollectEffect(void)
{
    SpecialKeyEntity *key = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &key->s;
    s16 worldX, worldY;

    worldX = key->worldX;
    worldY = key->worldY;

    s->x = worldX - gCameraState.x;
    s->y = worldY - gCameraState.y;

    if (SpriteAnim_Step(s) == ANIM_STEP_FINISHED) {
        Tasks_Kill(gRunningTask);
        return;
    } else {
        SpriteDraw_Emit(s);
    }
}

static void SpecialKey_InitSprite(SpriteInstance *s)
{
    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_SPECIAL_KEY);
    s->animId = ANIMATION_SPECIAL_KEY;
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