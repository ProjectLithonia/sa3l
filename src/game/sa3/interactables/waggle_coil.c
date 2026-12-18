#include "global.h"
#include "malloc_vram.h"
#include "task.h"
#include "game/game_over.h" // StageAudio_PlaySong
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"

// TODO: Rename?
// The "Waggle Coil Spring thingy" from Sunset Hill

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ u8 forcedFacing;
} WobbleCoil; /* size: 0x38 */

void WaggleCoil_TaskMain(void);
void sub_8040140(SpriteInstance *s);
void WaggleCoil_UpdateSprite(void);
void WaggleCoil_OnDestroy(struct TaskNode *t);

void WaggleCoil_TaskMain(void)
{
    WobbleCoil *coil = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &coil->s;
    EntityPlacement *me = coil->base.placement;
    PlayerActor *p;
    s16 worldX, worldY;
    s16 i;

    worldX = WORLD_FROM_REGION_TILE(coil->base.savedPlacementX, coil->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, coil->base.regionY);

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = PLAYER_FROM_SLOT_A(i);

        if (!(p->moveState & MOVE_FLAG_ON_ENTITY) || p->touchedSprite != s) {
            if (!EntitiesManager_IsPlayerOutOfLocalPlay(p)) {
                u32 collision = Player_GetSpriteHitboxContact(s, worldX, worldY, 0, p, 0, 0);

                if (collision != 0) {
                    bool32 faceLeft;

                    PlayerTag_AbortCharge(p);

                    if (coil->forcedFacing != 0) {
                        u32 xored = (coil->forcedFacing ^ 0x1);
                        faceLeft = (-xored | xored) >> 31;
                    } else if (collision & 0xC0000) {
                        faceLeft = -(collision & 0x40000) >> 31;
                    } else {
                        if (I(p->qWorldX) != worldX) {
                            faceLeft = FALSE;

                            if (I(p->qWorldX) < worldX) {
                                faceLeft = TRUE;
                            }
                        } else {
                            faceLeft = (p->moveState & MOVE_FLAG_FACING_LEFT);
                        }
                    }

                    if (faceLeft == FALSE) {
                        s->frameFlags |= FRAME_BIT_MASK_X_FLIP;
                        p->moveState &= ~MOVE_FLAG_FACING_LEFT;
                    } else {
#ifndef NON_MATCHING
                        asm("" ::"r"(faceLeft));
#endif
                        s->frameFlags &= ~FRAME_BIT_MASK_X_FLIP;
                        p->moveState |= MOVE_FLAG_FACING_LEFT;
                    }

                    p->moveState |= MOVE_FLAG_ON_ENTITY;
                    p->touchedSprite = s;
                    p->qWorldX = Q(worldX);
                    p->qWorldY = Q(worldY);

                    s->variant = 1;

                    StageAudio_PlaySong(SFX_WAGGLE_COIL);
                    PlayerState_AssignHandler(p, PlayerGimmick_GrabWaggleCoil);
                }
            }
        }
    }

    WaggleCoil_UpdateSprite();
}

void WaggleCoil_SetupSprite(SpriteInstance *s)
{
    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_WAGGLE_COIL);
    s->animId = ANIMATION_WAGGLE_COIL;
    s->variant = 0;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->x = 0;
    s->y = 0;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    SpriteAnim_Step(s);
}

void WaggleCoil_UpdateSprite(void)
{
    WobbleCoil *coil = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &coil->s;
    EntityPlacement *me = coil->base.placement;
    s32 worldX, worldY;

    worldX = WORLD_FROM_REGION_TILE(coil->base.savedPlacementX, coil->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, coil->base.regionY);

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        me->x = coil->base.savedPlacementX;
        Tasks_Kill(gRunningTask);
        return;
    }

    s->x = worldX - gCameraState.x;
    s->y = worldY - gCameraState.y;
    if (SpriteAnim_Step(s) == ANIM_STEP_FINISHED) {
        if (s->variant == 1) {
            s->variant = 0;
        }
    }

    SpriteDraw_Emit(s);
}

void WaggleCoil_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(WaggleCoil_TaskMain, sizeof(WobbleCoil), 0x2100, 0, WaggleCoil_OnDestroy);
    WobbleCoil *coil = TASK_PAYLOAD(t);
    SpriteInstance *s = &coil->s;

    coil->base.regionX = regionX;
    coil->base.regionY = regionY;
    coil->base.placement = me;
    coil->base.savedPlacementX = me->x;
    coil->base.id = id;
    coil->forcedFacing = me->params.rawParams[4] & 0x3;
    MARK_PLACEMENT_SPAWNED(me);

    WaggleCoil_SetupSprite(s);
}

void WaggleCoil_OnDestroy(struct TaskNode *t)
{
    WobbleCoil *coil = TASK_PAYLOAD(t);
    VramHeap_Release(coil->s.tiles);
}