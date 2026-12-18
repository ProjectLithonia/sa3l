#include "global.h"
#include "core.h"
#include "sprite.h"
#include "trig.h"
#include "malloc_vram.h"
#include "game/game_over.h"
#include "game/badnik_common.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"
#include "constants/zones.h"

#define BUTTON_COLOR_BLUE 0
#define BUTTON_COLOR_RED  1

#define BUTTON_HOLD_SECONDS(me) (me)->params.signedParams[0]

#define BUTTON_TRIGGER_PLATFORM_TIMER(me, button, sprite)                                                                                              \
    if (((sprite)->variant == 3) || ((sprite)->variant == 7)) {                                                                            \
        BIT_RAISE(gStageData.platformSlotMask, (button)->timerIndex);                                                                       \
        gStageData.platformCountdowns[(button)->timerIndex] = BUTTON_HOLD_SECONDS(me) * NOMINAL_FPS;                                       \
        (sprite)->variant++;                                                                                                               \
        StageAudio_PlaySong(SFX_BUTTON_HIT);                                                                                                        \
    }

#define BUTTON_TRIGGER_SPRING_TIMER(me, button, sprite)                                                                                               \
    if (((sprite)->variant == 15) || ((sprite)->variant == 19)) {                                                                          \
        BIT_RAISE(gStageData.springSlotMask, (button)->timerIndex);                                                                         \
        gStageData.springCountdowns[(button)->timerIndex] = BUTTON_HOLD_SECONDS(me) * NOMINAL_FPS;                                         \
        (sprite)->variant++;                                                                                                               \
        StageAudio_PlaySong(SFX_BUTTON_HIT);                                                                                                        \
    }

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ u8 kind;
    /* 0x35 */ u8 orientation;
    /* 0x35 */ u8 timerIndex;
} BlueRedButtonState;

void BlueRedButton_TaskWatchPress(void);
void BlueRedButton_InitSprite(s16 kind, s16 param1, s16 param2, SpriteInstance *s);
void BlueRedButton_UpdateDisplay(void);
void BlueRedButton_OnDestroy(struct TaskNode *t);

void BlueRedButton_CreateKind(u16 kind, EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(BlueRedButton_TaskWatchPress, sizeof(BlueRedButtonState), 0x2100, 0, BlueRedButton_OnDestroy);
    BlueRedButtonState *button = TASK_PAYLOAD(t);
    SpriteInstance *s = &button->s;
    s16 worldX, worldY;
    u16 v;
    s16 i;

    button->base.regionX = regionX;
    button->base.regionY = regionY;
    button->base.placement = me;
    button->base.savedPlacementX = me->x;
    button->base.id = id;
    button->kind = kind;
    button->orientation = me->params.rawParams[1];

    if (button->orientation == 0) {
        button->orientation = 1;
    }

    FIRST_SET_BIT_WITH_ITER(me->params.rawParams[4], 8, i);
    button->timerIndex = i;

    s->x = WORLD_FROM_REGION_TILE(me->x, regionX);
    s->y = WORLD_FROM_REGION_TILE(me->y, regionY);

    MARK_PLACEMENT_SPAWNED(me);

    BlueRedButton_InitSprite(button->kind, button->orientation - 1, button->timerIndex, s);
}

void BlueRedButton_TaskWatchPress(void)
{
    struct TaskNode *cheeseTask = gStageData.cheeseTask;
    EntityPlacement *me;
#ifdef APPLY_ORIGINAL_BUGFIXES
    CheeseFollower *cheese = (cheeseTask) ? TASK_PAYLOAD(cheeseTask) : NULL;
#else
    CheeseFollower *cheese = TASK_PAYLOAD(cheeseTask);
#endif // APPLY_ORIGINAL_BUGFIXES
    BlueRedButtonState *button = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &button->s;
    PlayerActor *p;
    s16 worldX, worldY;
    s32 contactMask;
    me = button->base.placement;

    worldX = WORLD_FROM_REGION_TILE(button->base.savedPlacementX, button->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, button->base.regionY);

    if ((s->variant == 3) || (s->variant == 7) || (s->variant == 15) || (s->variant == 19)) {
#ifdef APPLY_ORIGINAL_BUGFIXES
        if (cheese)
#endif
        {
            if (cheese->moveState & 0x4) {
                Player_OfferCheeseFetchTarget(Q(worldX), Q(worldY));
            }
        }
    }

    p = &gPlayers[gStageData.playerIndex];
    if (!EntitiesManager_IsPlayerOutOfLocalPlay(p)) {
        u32 res;

        contactMask = 0x10000 << (button->orientation - 1);

        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            if (contactMask == 0x10000) {
                contactMask = 0x20000;
            } else if (contactMask == 0x20000) {
                contactMask = 0x10000;
            }
        }

        res = Player_CollideSolidSprite(s, worldX, worldY, p, 0);

        if (res) {
            if (res & contactMask) {
                if (button->kind == BUTTON_COLOR_BLUE) {
                    BUTTON_TRIGGER_PLATFORM_TIMER(me, button, s);
                } else {
                    BUTTON_TRIGGER_SPRING_TIMER(me, button, s);
                }

                p->qWorldY += Q_8_8(res);
            } else if ((res & 0xC0000) && (p->identityBits.animState != PAS_KNUCKLES_WALL_CLIMB)) {
                p->qSpeedAirX = 0;
                p->qSpeedGround = 0;
                p->qWorldX += (s16)(res & 0xFF00);

                if (!(p->moveState & MOVE_FLAG_ATTACK_ACTION)) {
                    if ((res & 0x40000) && (p->heldKeys & DPAD_LEFT)) {
                        p->qWorldX -= Q(1);
                        p->moveState |= MOVE_FLAG_PUSHING;
                    } else if ((res & 0x80000) && (p->heldKeys & DPAD_RIGHT)) {
                        p->qWorldX += Q(1);
                        p->moveState |= MOVE_FLAG_PUSHING;
                    }
                }
            } else {
                p->qWorldY += Q_8_8(res);
            }

            if (res & 0x20000) {
                p->qSpeedAirY = 0;
            }
        } else {
#ifdef APPLY_ORIGINAL_BUGFIXES
            if (cheese)
#endif
            {
                PlayerActor *p2 = cheese->player;

                if ((p2->identityBits.inputSource == 1) || (p2->identityBits.inputSource == 4)) {
                    if (((cheese->moveState & 0x6) == 0x6) && (Badnik_IsHitByCheese(s) == TRUE)) {
                        if (button->kind == BUTTON_COLOR_BLUE) {
                            BUTTON_TRIGGER_PLATFORM_TIMER(me, button, s);
                        } else {
                            BUTTON_TRIGGER_SPRING_TIMER(me, button, s);
                        }
                    }
                }
            }

            res = Player_HitboxOverlapsSprite(s, worldX, worldY, 0, p, 1);

            if (res) {
                if (button->kind == BUTTON_COLOR_BLUE) {
                    BUTTON_TRIGGER_PLATFORM_TIMER(me, button, s);
                } else {
                    BUTTON_TRIGGER_SPRING_TIMER(me, button, s);
                }
            }
        }
    }

    if ((gStageData.zone == ZONE_INDEX_1) && (gStageData.act == ACT_SLOT_BOSS)) {
        if (me->params.rawParams[4] == 0xFF) {
            p->moveState &= ~MOVE_FLAG_ON_ENTITY;
            Tasks_Kill(gRunningTask);
            return;
        }

        if ((me->params.rawParams[4] == 2) && (button->kind == BUTTON_COLOR_BLUE)) {
            BUTTON_TRIGGER_PLATFORM_TIMER(me, button, s);
        }

        if ((s->variant != 3) && (s->variant != 7)) {
            me->params.rawParams[4] = 1;
        }
    }

    BlueRedButton_UpdateDisplay();
}

void BlueRedButton_InitSprite(s16 kind, s16 param1, s16 param2, SpriteInstance *s)
{
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = Q(0);
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);

    if (kind == BUTTON_COLOR_BLUE) {
        if (param1 == 1) {
            FRAME_BIT_RAISE(s, Y_FLIP);
        } else if (param1 == 3) {
            FRAME_BIT_RAISE(s, X_FLIP);
        }

        s->tiles = ANIM_VRAM_RESERVE(ANIMATION_BUTTON_BLUE);
        s->animId = ANIMATION_BUTTON_BLUE;

        if (BIT_EXTRACT(gStageData.platformSlotMask, param2)) {
            if (param1 & 0x2) {
                s->variant = 9;
            } else {
                s->variant = 5;
            }
        } else {
            if (param1 & 0x2) {
                s->variant = 7;
            } else {
                s->variant = 3;
            }
        }
    } else {
        if (param1 == 1) {
            FRAME_BIT_RAISE(s, Y_FLIP);
        } else if (param1 == 3) {
            FRAME_BIT_RAISE(s, X_FLIP);
        }

        s->tiles = ANIM_VRAM_RESERVE_VARIANT(ANIMATION_BUTTON_SPRING_1, 15);
        s->animId = ANIMATION_BUTTON_SPRING_1;

        if (BIT_EXTRACT(gStageData.springSlotMask, param2)) {
            if (param1 & 0x2) {
                s->variant = 21;
            } else {
                s->variant = 17;
            }
        } else {
            if (param1 & 0x2) {
                s->variant = 19;
            } else {
                s->variant = 15;
            }
        }
    }

    SpriteAnim_Step(s);
}

void BlueRedButton_UpdateDisplay(void)
{
    BlueRedButtonState *button = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &button->s;
    EntityPlacement *me = button->base.placement;
    s16 worldX, worldY;
    // TODO: acmdRes should be AnimStepResult, but u16 required for matching.
    u16 acmdRes;
    s16 i;
    u8 orientationIdx = button->orientation - 1;

    worldX = WORLD_FROM_REGION_TILE(button->base.savedPlacementX, button->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, button->base.regionY);

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            PlayerActor *p = PLAYER_FROM_SLOT_B(i);
            PlayerCollision_DetachFromSprite(s, p);
        }

        MARK_PLACEMENT_PENDING(me, button->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    }

    s->x = worldX - gCameraState.x;
    s->y = worldY - gCameraState.y;

    acmdRes = SpriteAnim_Step(s);

    if (button->kind == BUTTON_COLOR_BLUE) {
        if (orientationIdx & 0x2) {
            if ((acmdRes == ANIM_STEP_FINISHED) && (s->variant == 8)) {
                s->variant = 9;
            } else if (!BIT_EXTRACT(gStageData.platformSlotMask, button->timerIndex) && (s->variant == 9)) {
                s->variant = 10;
            } else if ((acmdRes == ANIM_STEP_FINISHED) && (s->variant == 10)) {
                s->variant = 7;
            }
        } else {
            if ((acmdRes == ANIM_STEP_FINISHED) && (s->variant == 4)) {
                s->variant = 5;
            } else if (!BIT_EXTRACT(gStageData.platformSlotMask, button->timerIndex) && (s->variant == 5)) {
                s->variant = 6;
            } else if ((acmdRes == ANIM_STEP_FINISHED) && (s->variant == 6)) {
                s->variant = 3;
            }
        }
    } else {
        if (orientationIdx & 0x2) {
            if ((acmdRes == ANIM_STEP_FINISHED) && (s->variant == 20)) {
                s->variant = 21;
            } else if (!BIT_EXTRACT(gStageData.springSlotMask, button->timerIndex) && s->variant == 21) {
                s->variant = 22;
            } else if ((acmdRes == ANIM_STEP_FINISHED) && (s->variant == 22)) {
                s->variant = 19;
            }
        } else {
            if ((acmdRes == ANIM_STEP_FINISHED) && (s->variant == 16)) {
                s->variant = 17;
            } else if (!BIT_EXTRACT(gStageData.springSlotMask, button->timerIndex) && (s->variant == 17)) {
                s->variant = 18;
            } else if ((acmdRes == ANIM_STEP_FINISHED) && (s->variant == 18)) {
                s->variant = 15;
            }
        }
    }

    SpriteDraw_Emit(s);
}

void BlueRedButton_CreateBlue(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    BlueRedButton_CreateKind(BUTTON_COLOR_BLUE, me, regionX, regionY, id);
}

void BlueRedButton_CreateRed(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    BlueRedButton_CreateKind(BUTTON_COLOR_RED, me, regionX, regionY, id);
}

void BlueRedButton_OnDestroy(struct TaskNode *t)
{
    BlueRedButtonState *button = TASK_PAYLOAD(t);
    VramHeap_Release(button->s.tiles);
}