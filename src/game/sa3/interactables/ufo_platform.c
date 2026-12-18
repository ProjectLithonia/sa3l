#include "global.h"
#include "task.h"
#include "malloc_vram.h"
#include "game/game_over.h"
#include "game/shared/entities_manager.h"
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
    /* 0x00 */ EntityPlacement *mapEntry;
    /* 0x04 */ u16 regionX;
    /* 0x06 */ u16 regionY;
    /* 0x08 */ u8 pad08; // only in SA3
    /* 0x09 */ u8 pad09; // only in SA3
    /* 0x0A */ u8 soundPlaying;
    /* 0x0B */ u8 entryX;
    /* 0x0C */ u8 id;
    /* 0x10 */ SpriteInstance s;
    /* 0x38 */ s32 qWorldX;
    /* 0x3C */ s32 qWorldY;
    /* 0x40 */ s16 reserved40;
    /* 0x42 */ u16 spinPhase;
    /* 0x44 */ PointS16 homePos; // TODO: Rename to 'start' ?
    /* 0x48 */ PointS16 farPos;
} UfoShuttle;

void UfoPlatform_TaskShuttle(void);
void UfoPlatform_Display(void);
static void UfoPlatform_InitSprite(SpriteInstance *);
void UfoPlatform_OnDestroy(struct TaskNode *);

void UfoPlatform_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(UfoPlatform_TaskShuttle, sizeof(UfoShuttle), 0x2100, 0, UfoPlatform_OnDestroy);
    UfoShuttle *ufo = TASK_PAYLOAD(t);
    SpriteInstance *s;

    ufo->regionX = regionX;
    ufo->regionY = regionY;
    ufo->mapEntry = me;
    ufo->entryX = me->x;
    ufo->id = id;
    ufo->reserved40 = 0;
    ufo->spinPhase = 0;
    ufo->homePos.x = WORLD_FROM_REGION_TILE(me->x, regionX);
    ufo->homePos.y = WORLD_FROM_REGION_TILE(me->y, regionY);

    ufo->qWorldX = Q(ufo->homePos.x);
    ufo->qWorldY = Q(ufo->homePos.y);

    ufo->farPos.x = ufo->homePos.x + (me->params.signedParams[0] * TILE_WIDTH);
    ufo->farPos.y = ufo->homePos.y + (me->params.signedParams[1] * TILE_WIDTH);
    ufo->soundPlaying = 0;

    s = &ufo->s;
    s->x = ufo->homePos.x;
    s->y = ufo->homePos.y;

    MARK_PLACEMENT_SPAWNED(me);
    UfoPlatform_InitSprite(s);
}

void UfoPlatform_TaskShuttle(void)
{
    UfoShuttle *ufo = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &ufo->s;
    s16 unusedValue;
    s16 riderSpeed;
    s16 i;
    PlayerActor *p;

    riderSpeed = 0;
    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = PLAYER_FROM_SLOT_A(i);

        if ((p->stateFn == Player_StartHurtKnockback) || (p->stateFn == PlayerState_HurtKnockback)) {
            continue;
        }

        if ((p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s)) {
            if ((p->stateFn != PlayerGimmick_StateRideUfoPlatform) && (p->qSpeedGround != 0)) {
                PlayerState_AssignHandler(p, PlayerGimmick_EnterUfoPlatform);
            }

            p->qWorldX = ufo->qWorldX;
            p->qWorldY = ufo->qWorldY - Q(p->spriteOffsetY + 12);

            riderSpeed += I(p->qSpeedGround);
        } else if (!EntitiesManager_IsPlayerIntangible(p)) {
            u32 res = Player_CollideSolidSprite(s, I(ufo->qWorldX), I(ufo->qWorldY), p, 0);

            if (res & 0x10000) {
                PlayerTag_AbortCharge(p);
                p->qWorldY += Q_8_8(res);

                if (Player_ProbeCrushCeiling(p) < 0) {
                    PlayerDeath_ApplyDeathState(p);
                } else if (p->stateFn != PlayerGimmick_StateRideUfoPlatform) {
                    PlayerGimmick_EnterUfoPlatform(p);
                }
            } else if (res & 0x20000) {
                p->qWorldY += Q(1) + Q_8_8(res);
                p->qSpeedAirY = 0;

                if (Player_ProbeCrushFloor(p) < 0) {
                    PlayerDeath_ApplyDeathState(p);
                }
            }

            if (res & 0xC0000) {
                if (res & 0x80000) {
                    if (p->heldKeys & DPAD_RIGHT) {
                        p->qWorldX += Q(1);
                        p->moveState |= MOVE_FLAG_PUSHING;
                    }
                } else {
                    if (p->heldKeys & DPAD_LEFT) {
                        p->qWorldX -= Q(1);
                        p->moveState |= MOVE_FLAG_PUSHING;
                    }
                }

                p->qSpeedGround = 0;
                p->qWorldX += Q((s16)res >> 8);
                p->qSpeedAirX = 0;
            }
        }
    }

    if (riderSpeed != 0) {
        if (riderSpeed < 0) {
            if (++riderSpeed > 0) {
                riderSpeed = 0;
            }
        } else {
            if (--riderSpeed < 0) {
                riderSpeed = 0;
            }
        }
    }

    ufo->spinPhase += riderSpeed;
    s->variant = (((-ufo->spinPhase) >> 2) & 0x7);

    if (riderSpeed != 0) {
        // TODO: p doesn't make sense. Or it's always the partner here?
#ifndef NON_MATCHING
        u32 v = p->moveState & MOVE_FLAG_FACING_LEFT;
        asm("" ::"r"(v));
#endif

        if (ufo->soundPlaying == 0) {
            StageAudio_PlaySong(SFX_UFO_PLATFORM);
            ufo->soundPlaying = 1;
        }
    } else {
        StageAudio_StopSong(SFX_UFO_PLATFORM);
        ufo->soundPlaying = 0;
    }

    if (riderSpeed > 0) {
        if (I(ufo->qWorldX) < ufo->farPos.x) {
            ufo->qWorldX += Q(riderSpeed) / 4;

            if (I(ufo->qWorldX) > ufo->farPos.x) {
                ufo->qWorldX = Q(ufo->farPos.x);
            }
        } else if (I(ufo->qWorldX) < ufo->homePos.x) {
            ufo->qWorldX += Q(riderSpeed) / 4;

            if (I(ufo->qWorldX) > ufo->homePos.x) {
                ufo->qWorldX = Q(ufo->homePos.x);
            }
        }

        if (I(ufo->qWorldY) > ufo->farPos.y) {
            ufo->qWorldY -= Q(riderSpeed) / 4;

            if (I(ufo->qWorldY) < ufo->farPos.y) {
                ufo->qWorldY = Q(ufo->farPos.y);
            }
        } else if (I(ufo->qWorldY) > ufo->homePos.y) {
            ufo->qWorldY -= Q(riderSpeed) / 4;

            if (I(ufo->qWorldY) < ufo->homePos.y) {
                ufo->qWorldY = Q(ufo->homePos.y);
            }
        }
    } else if (riderSpeed < 0) {
        if (I(ufo->qWorldX) > ufo->farPos.x) {
            ufo->qWorldX += Q(riderSpeed) / 4;

            if (I(ufo->qWorldX) < ufo->farPos.x) {
                ufo->qWorldX = Q(ufo->farPos.x);
            }
        } else if (I(ufo->qWorldX) > ufo->homePos.x) {
            ufo->qWorldX += Q(riderSpeed) / 4;

            if (I(ufo->qWorldX) < ufo->homePos.x) {
                ufo->qWorldX = Q(ufo->homePos.x);
            }
        }

        if (I(ufo->qWorldY) < ufo->farPos.y) {
            ufo->qWorldY -= Q(riderSpeed) / 4;

            if (I(ufo->qWorldY) > ufo->farPos.y) {
                ufo->qWorldY = Q(ufo->farPos.y);
            }
        } else if (I(ufo->qWorldY) < ufo->homePos.y) {
            ufo->qWorldY -= Q(riderSpeed) / 4;

            if (I(ufo->qWorldY) > ufo->homePos.y) {
                ufo->qWorldY = Q(ufo->homePos.y);
            }
        }
    }

    UfoPlatform_Display();
}

void UfoPlatform_Display(void)
{
    UfoShuttle *ufo = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &ufo->s;
    EntityPlacement *me = ufo->mapEntry;
    s16 worldX, worldY;

    worldX = I(ufo->qWorldX);
    worldY = I(ufo->qWorldY);

    s->x = worldX - gCameraState.x;
    s->y = worldY - gCameraState.y;

    if (!EntitiesManager_IsWorldOrScreenPtActive(ufo->homePos.x, ufo->homePos.y, s->x, s->y)) {
        s16 i;
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            PlayerActor *p = PLAYER_FROM_SLOT_B(i);

            PlayerCollision_DetachFromSprite(s, p);
        }

        MARK_PLACEMENT_PENDING(me, ufo->entryX);
        Tasks_Kill(gRunningTask);
        return;
    } else {
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void UfoPlatform_OnDestroy(struct TaskNode *t)
{
    UfoShuttle *ufo = TASK_PAYLOAD(t);
    VramHeap_Release(ufo->s.tiles);
}

static void UfoPlatform_InitSprite(SpriteInstance *s)
{
    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_UFO_PLATFORM);
    s->animId = ANIMATION_UFO_PLATFORM;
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