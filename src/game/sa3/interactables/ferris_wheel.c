#include "global.h"
#include "sprite.h"
#include "task.h"
#include "trig.h"
#include "malloc_vram.h"
#include "game/game_over.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/shared/entities_manager.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"
#include "constants/zones.h"

#define FERRIS_WHEEL_CAR_COUNT 8

typedef struct {
    /* 0x00 */ s16 carOffsetX;
    /* 0x02 */ s16 carOffsetY;
    /* 0x04 */ s16 riderOffsetX;
    /* 0x06 */ s16 riderOffsetY;
    /* 0x08 */ s16 angle;
} FerrisWheelCar;

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ SpriteInstance carSprite;
    /* 0x5C */ FerrisWheelCar cars[FERRIS_WHEEL_CAR_COUNT];
    /* 0xBC */ u16 rotatesForward;
    /* 0xBE */ u16 angle;
    /* 0xC0 */ s8 hangingCarIndex[SOLO_TEAM_SIZE];
    /* 0xC2 */ u8 regrabCooldown[SOLO_TEAM_SIZE];
    /* 0xC4 */ s32 worldX;
    /* 0xC8 */ s32 worldY;
    /* 0xCC */ void *tiles;
} FerrisWheelEntity; /* size: 0xD0 */

void FerrisWheel_TaskRotate(void);
void FerrisWheel_InitSprites(FerrisWheelEntity *);
void FerrisWheel_DisplayCars(void);
void FerrisWheel_OnDestroy(struct TaskNode *t);

void FerrisWheel_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(FerrisWheel_TaskRotate, sizeof(FerrisWheelEntity), 0x2100, 0, FerrisWheel_OnDestroy);
    FerrisWheelEntity *wheel = TASK_PAYLOAD(t);

    wheel->base.regionX = regionX;
    wheel->base.regionY = regionY;
    wheel->base.placement = me;
    wheel->base.savedPlacementX = me->x;
    wheel->base.id = id;

    wheel->rotatesForward = me->params.rawParams[4] & 0x1;
    wheel->angle = 0;
    wheel->regrabCooldown[0] = 0;
    wheel->regrabCooldown[1] = 0;
    wheel->hangingCarIndex[0] = 0xFF;
    wheel->hangingCarIndex[1] = 0xFF;

    wheel->worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    wheel->worldY = WORLD_FROM_REGION_TILE(me->y, regionY);

    FerrisWheel_InitSprites(wheel);

    MARK_PLACEMENT_SPAWNED(me);
}

void FerrisWheel_TaskRotate(void)
{
    FerrisWheelEntity *wheel = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s2 = &wheel->carSprite;
    FerrisWheelCar *ball;
    s32 ballAngle;
    u32 cooldown;
    s16 j, i;

    if (wheel->rotatesForward != 0) {
        wheel->angle += 6;
    } else {
        wheel->angle -= 6;
    }
    wheel->angle &= TRIG_INDEX_MASK;
    ballAngle = wheel->angle;

    for (i = 0; i < (s32)ARRAY_COUNT(wheel->cars); i++) {
        s16 sinX, sinY;
        s32 mask;

        ball = &wheel->cars[i];

        sinX = SIN(ballAngle) >> 8;
        sinY = COS(ballAngle) >> 8;
        mask = TRIG_STEPS_PER_TURN - 1;

        ball->carOffsetX = (sinX * 17) >> 4;
        ball->carOffsetY = (sinY * 17) >> 4;
        ball->riderOffsetX = (sinX * 5) >> 2;
        ball->riderOffsetY = (sinY * 5) >> 2;
        ballAngle += 0x80;
        ballAngle = (ballAngle & mask);
        ball->angle = ballAngle;
    }

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = PLAYER_FROM_SLOT_A(i);

        if ((p->identityBits.inputSource == 1) || (p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 4)) {
            // _08046C30

            if (wheel->regrabCooldown[i] > 0) {
                wheel->regrabCooldown[i]--;
            }

            cooldown = wheel->regrabCooldown[i];

            if ((p->moveState & MOVE_FLAG_TAG_SUMMONED) || (p->stateFn == PlayerState_GoalVictoryPose)) {
                wheel->hangingCarIndex[i] = 0xFF;
                p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_OBJECT_CONTROLLED);
                continue;
            }

            if (EntitiesManager_IsPlayerIntangible(p) || (p->stateFn == PlayerMp_StateTeleportAwaitSync) || (p->stateFn == PlayerMp_StateTeleportCountdown)) {
                continue;
            }
            // _08046C9A

            if ((p->stateFn == PlayerGimmick_StateFerrisWheelHang) && (wheel->hangingCarIndex[i] != -1)) {
                if (p->newKeys & gStageData.padLayout.keyJump) {
                    wheel->regrabCooldown[i] = 30;
                    wheel->hangingCarIndex[i] = -1;
                    StageAudio_PlaySong(SFX_JUMP);
                    Player_ClearTransientState(p);
                    p->moveState &= ~MOVE_FLAG_OBJECT_CONTROLLED;

                    p->qSpeedGround = -Q(8);

                    if (wheel->rotatesForward > 0) {
                        FLIP_SIGN(p->qSpeedGround);
                    }

                    Player_GroundSpeedToVelocity(p);
                    p->rotation = 0;
                    PlayerState_AssignHandler(p, Player_EnterSpinFall);
                    continue;
                } else {
                    // _08046D24
                    // PlayerActor has not jumped off
                    s32 hangAngle;

                    ball = &wheel->cars[wheel->hangingCarIndex[i]];
                    hangAngle = TRIG_WRAP_ANGLE(-(903 + ball->angle));
                    p->identityBits.animState = PAS_FERRIS_WHEEL_HANG;
                    p->rotation = hangAngle >> 2;

                    p->qWorldX = Q(wheel->worldX + ball->riderOffsetX);
                    p->qWorldY = Q(wheel->worldY + ball->riderOffsetY);
                    p->qSpeedAirX = 0;
                    p->qSpeedAirY = 0;
                    p->qSpeedGround = 0;
                }
            }
            // _08046D76

            for (j = 0; j < (s32)ARRAY_COUNT(wheel->cars); j++) {
                s32 worldX, worldY;
                ball = &wheel->cars[j];

                worldX = wheel->worldX + ball->riderOffsetX;
                worldY = wheel->worldY + ball->riderOffsetY;

                if ((p->stateFn != PlayerGimmick_StateFerrisWheelHang) && !cooldown) {
                    if (Player_HitboxOverlapsSprite(s2, worldX, worldY, 0, p, 0)) {
                        PlayerGimmick_HangFromFerrisWheel(p);
                        wheel->hangingCarIndex[i] = j;
                    }
                }
            }
        }
    }

    FerrisWheel_DisplayCars();
}

void FerrisWheel_InitSprites(FerrisWheelEntity *wheel)
{
    SpriteInstance *s, *s2;

    wheel->tiles = VramHeap_Acquire(ANIM_TILE_BUDGET_VARIANT(ANIMATION_FERRIS_WHEEL, 0) + ANIM_TILE_BUDGET_VARIANT(ANIMATION_FERRIS_WHEEL, 1));

    s = &wheel->s;
    s->tiles = wheel->tiles;
    s->animId = ANIMATION_FERRIS_WHEEL;
    s->variant = 1;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = Q(0);
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
    SpriteAnim_Step(s);

    s2 = &wheel->carSprite;
    s2->tiles = wheel->tiles + ANIM_TILE_BUDGET_VARIANT(ANIMATION_FERRIS_WHEEL, 0) * TILE_SIZE_4BPP;
    s2->animId = ANIMATION_FERRIS_WHEEL;
    s2->variant = 0;
    s2->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s2->scriptPos = 0;
    s2->qFrameTimer = Q(0);
    s2->lastVariantId = -1;
    s2->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s2->paletteSlot = 0;
    s2->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s2->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
    SpriteAnim_Step(s2);
}

void FerrisWheel_DisplayCars(void)
{
    // 'me' goes onto the stack, so for matching we have to split decls.
    EntityPlacement *me;
    bool32 anyCarVisible = FALSE;
    FerrisWheelEntity *wheel = TASK_PAYLOAD(gRunningTask);

    me = wheel->base.placement;
    {
        s16 centerX = wheel->worldX - gCameraState.x;
        s16 centerY = wheel->worldY - gCameraState.y;
        SpriteInstance *s = &wheel->s;
        SpriteInstance *s2 = &wheel->carSprite;
        s16 i;

        for (i = 0; i < (s32)ARRAY_COUNT(wheel->cars); i++) {
            FerrisWheelCar *ball = &wheel->cars[i];

            s2->x = centerX + ball->riderOffsetX;
            s2->y = centerY + ball->riderOffsetY;

            if (EntitiesManager_IsScreenPosInWideMargin(s2->x, s2->y) == TRUE) {
                // BUG(Jace): SpriteDraw_Emit calls are done in the wrong order.
                //            This leads to one segment of balls not getting
                //            updated correctly. All others get their position
                //            from the previous iteration
#ifndef APPLY_ORIGINAL_BUGFIXES
                SpriteDraw_Emit(s);

                s->x = centerX + ball->carOffsetX;
                s->y = centerY + ball->carOffsetY;
                SpriteDraw_Emit(s2);
#else
                SpriteDraw_Emit(s2);

                // Fixed by calling SpriteDraw_Emit() with 's' immediately
                // after setting position of 's'.
                s->x = centerX + ball->carOffsetX;
                s->y = centerY + ball->carOffsetY;
                SpriteDraw_Emit(s);
#endif

                anyCarVisible = TRUE;
            }
        }

        if (((wheel->hangingCarIndex[0] == -1) && (wheel->hangingCarIndex[1] == -1)) && !anyCarVisible) {
            MARK_PLACEMENT_PENDING(me, wheel->base.savedPlacementX);
            Tasks_Kill(gRunningTask);
            return;
        }
    }
}

void FerrisWheel_OnDestroy(struct TaskNode *t)
{
    FerrisWheelEntity *wheel = TASK_PAYLOAD(t);
    VramHeap_Release(wheel->tiles);
}