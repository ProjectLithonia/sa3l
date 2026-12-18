#include "global.h"
#include "core.h"
#include "sprite.h"
#include "trig.h"
#include "malloc_vram.h"
#include "lib/m4a/m4a.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/interactables/ramp.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"
#include "constants/zones.h"

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ s16 worldX;
    /* 0x36 */ s16 worldY;
    /* 0x38 */ u8 shape;
    /* 0x39 */ u8 mirrored;
} RampEntity;

void Ramp_InitSprite(u8 rampShape, u8 flipX, SpriteInstance *s);
void Ramp_TaskGuidePlayers(void);
void Ramp_OnDestroy(struct TaskNode *t);
bool32 Ramp_SnapPlayerToSurface(RampEntity *ramp, PlayerActor *p);
void Ramp_LaunchPlayer(PlayerActor *p, u8 flipX, u8 rampShape, u8 launchMode);

extern s8 kRampSurfaceHeights[2][40];
extern s16 kRampLaunchSpeeds[6][2];

void Ramp_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(Ramp_TaskGuidePlayers, sizeof(RampEntity), 0x2100, 0, Ramp_OnDestroy);
    RampEntity *ramp = TASK_PAYLOAD(t);
    SpriteInstance *s = &ramp->s;

    ramp->base.regionX = regionX;
    ramp->base.regionY = regionY;
    ramp->base.placement = me;
    ramp->base.savedPlacementX = me->x;
    ramp->base.id = id;

    ramp->worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    ramp->worldY = WORLD_FROM_REGION_TILE(me->y, regionY);

    if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
        ramp->shape = me->params.rawParams[4] & 0x1;
    } else {
        ramp->shape = 0;
    }

    ramp->mirrored = (me->params.rawParams[4] >> 1) & 0x1;

    s->x = ramp->worldX - gCameraState.x;
    s->y = ramp->worldY - gCameraState.y;

    MARK_PLACEMENT_SPAWNED(me);

    Ramp_InitSprite(ramp->shape, ramp->mirrored, s);
}

// Used by player.c
u8 Ramp_GetRideDirection(PlayerActor *p)
{
    if (!(p->moveState & MOVE_FLAG_ON_ENTITY) || (p->touchedSprite == NULL) || (p->touchedSprite->animId != ANIMATION_RAMP)
        || (p->touchedSprite->variant > 1)) {
        return 0;
    } else if (p->identityBits.stateStep <= 1) {
        return 1;
    } else if (p->touchedSprite->frameFlags & FRAME_BIT_FIELD(X_FLIP, 1)) {
        if (p->qSpeedGround > 0) {
            return 1;
        } else {
            return 2;
        }
    } else {
        // X_FLIP not set
        if (p->qSpeedGround >= 0) {
            return 2;
        } else {
            return 1;
        }
    }
}

void Ramp_UpdatePlayers(u8 flipX)
{
    RampEntity *ramp = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &ramp->s;
    PlayerActor *p;
    s16 worldX, worldY;
    s32 qWorldX, qWorldY;
    u8 i;

    worldX = ramp->worldX;
    worldY = ramp->worldY;

    // Original code checks (i == 0), effectively running once for player 0
    for (i = 0; (i == 0); i++) {
        if ((ACTIVE_PLAY_MODE == PLAY_MODE_MP_ONE_CART) && (i != 0)) {
            continue;
        }

        p = PLAYER_FROM_SLOT_B(i);

        if (((p->identityBits.inputSource == 1) || (p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 4)) && !EntitiesManager_IsPlayerIntangible(p)) {
            // _08031CBA
            if (!(p->moveState & (MOVE_FLAG_ON_ENTITY | MOVE_FLAG_IN_AIR))) {
                u32 res = Player_GetSpriteHitboxContact(s, worldX, worldY, 0, p, 0, 0);

                if (flipX) {
                    if (res & 0x80000) {
                        if (p->heldKeys & DPAD_RIGHT) {
                            p->qWorldX += Q(1);
                            p->moveState |= MOVE_FLAG_PUSHING;
                        }

                        p->qWorldX += (s16)(res & 0xFF00);
                        p->qSpeedGround = 0;

                        continue;
                    }
                } else {
                    // _08031D28
                    if (res & 0x40000) {
                        if (p->heldKeys & DPAD_LEFT) {
                            p->qWorldX -= Q(1);
                            p->moveState |= MOVE_FLAG_PUSHING;
                        }

                        p->qWorldX += (s16)(res & 0xFF00);
                        p->qSpeedGround = 0;

                        continue;
                    }
                }
            }
            // _08031D68

            if (!Ramp_SnapPlayerToSurface(ramp, p)) {
                // _08031D76
                if (!(p->moveState & MOVE_FLAG_ON_ENTITY) || (p->touchedSprite != s)) {
                    continue;
                }
                // _08031D8C

                if ((p->identityBits.stateStep > 1)
                    && (((I(p->qWorldX) < worldX) && flipX && (p->qSpeedGround < 0))
                        || ((I(p->qWorldX) > worldX) && !flipX && (p->qSpeedGround > 0)))) {
                    // _08031DCC
                    Ramp_LaunchPlayer(p, ramp->mirrored, ramp->shape, 0);
                    p->moveState &= ~MOVE_FLAG_ON_ENTITY;
                    continue;
                } else {
                    // _08031DEA
                    if ((ABS(I(p->qWorldX) - worldX) < 20) && (p->qSpeedAirY >= 0)) {
                        s16 dx = I(p->qWorldX) - ramp->worldX;
                        s32 x;

                        if (ramp->mirrored != 0) {
                            dx = -dx;
                        }

                        dx += 20;

                        if (dx < 0)
                            dx = 0;

                        else if (dx > 39)
                            dx = 39;

                        x = ramp->worldY + kRampSurfaceHeights[ramp->shape][dx];
                        p->qWorldY = Q(x - p->spriteOffsetY);
                    } else {
                        // _08031E74
                        p->moveState &= ~MOVE_FLAG_ON_ENTITY;
                        p->touchedSprite = NULL;
                    }
                }

                continue;
            } else if (!(p->moveState & MOVE_FLAG_ON_ENTITY) || (p->touchedSprite != s)) {
                // _08031E94
                p->moveState |= MOVE_FLAG_ON_ENTITY;
                p->touchedSprite = s;

                if (p->moveState & MOVE_FLAG_IN_AIR) {
                    p->qSpeedGround = p->qSpeedAirX;
                }
                // _08031EA8

                if (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
                    PlayerState_AssignHandler(p, Player_EnterTagChargedGround);
                } else {
                    PlayerState_AssignHandler(p, Player_EnterWalk);
                }
            }
            // _08031ECC

            if ((p->qSpeedAirY >= 0) && !(gStageData.padLayout.keyJump & p->newKeys) && !(p->moveState & MOVE_FLAG_IN_AIR)
                && ((p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s))
                && (ABS(I(p->qWorldX) - worldX) < 20)) {
                s16 dx;
                s32 x;

                dx = I(p->qWorldX) - ramp->worldX;

                if (ramp->mirrored != 0) {
                    dx = -dx;
                }

                dx += 20;

                if (dx < 0)
                    dx = 0;

                else if (dx > 39)
                    dx = 39;

                x = ramp->worldY + kRampSurfaceHeights[ramp->shape][dx];
                p->qWorldY = Q(x - p->spriteOffsetY);
            }
            // _08031F86

            if (p->qSpeedGround >= Q(9.25)) {
                if (p->qSpeedGround < 0) {
                    p->qWorldX += +Q(4);
                    p->qWorldY += -Q(1);
                } else {
                    p->qWorldX += -Q(3);
                    p->qWorldY += -Q(1);
                }
            }
            // _08031FB8

            if ((p->newKeys & gStageData.padLayout.keyJump) && (p->identityBits.stateStep > 1)) {
                if (ramp->mirrored == 0) {
                    if (p->qSpeedGround > 0) {
                        if (ramp->worldX >= I(p->qWorldX)) {
                            Ramp_LaunchPlayer(p, ramp->mirrored, ramp->shape, 2);
                        } else {
                            Ramp_LaunchPlayer(p, ramp->mirrored, ramp->shape, 1);
                        }
                    }
                } else {
                    // _08032008
                    if (p->qSpeedGround < 0) {
                        if (ramp->worldX > I(p->qWorldX)) {
                            Ramp_LaunchPlayer(p, ramp->mirrored, ramp->shape, 1);
                        } else {
                            Ramp_LaunchPlayer(p, ramp->mirrored, ramp->shape, 2);
                        }
                    }
                }
            }
        }
    }
}

bool32 Ramp_SnapPlayerToSurface(RampEntity *ramp, PlayerActor *p)
{
    SpriteInstance *s = &ramp->s;
    s16 dx, dy;
    s16 feetY, relFeetY;
    s32 relX;
    s8 surfaceY;
    s32 flipX;

    if (!Player_HitboxOverlapsSprite(s, ramp->worldX, ramp->worldY, 0, p, 0)) {
        return 0;
    }

    dx = I(p->qWorldX);
    dy = I(p->qWorldY);

    feetY = p->spriteOffsetY + I(p->qWorldY);

    dx -= ramp->worldX;
    dy = feetY - ramp->worldY;

    relFeetY = dy;
    relX = dx;

    dx += 19;

    if ((u16)dx > 38) {
        return 0;
    }

    flipX = ramp->mirrored;
    if (ramp->shape) {
        if (flipX) {
            surfaceY = kRampSurfaceHeights[0][20 - relX];
            if (surfaceY > relFeetY) {
                return 0;
            }
        } else {
            surfaceY = kRampSurfaceHeights[0][relX + 20];
            if (surfaceY > relFeetY) {
                return 0;
            }
        }
    } else {
        if (flipX) {
            surfaceY = kRampSurfaceHeights[1][20 - relX];
            if (surfaceY > relFeetY) {
                return 0;
            }
        } else {
            surfaceY = kRampSurfaceHeights[1][relX + 20];
            if (surfaceY > relFeetY) {
                return 0;
            }
        }
    }

    p->qWorldY = Q(ramp->worldY + surfaceY - p->spriteOffsetY);

    if (p->qSpeedAirY > 0) {
        p->qSpeedAirY = 0;
    }

    return 1;
}

void Ramp_InitSprite(u8 rampShape, u8 flipX, SpriteInstance *s)
{
    u32 mask = (flipX & 0x1) ? FRAME_BIT_FIELD(X_FLIP, 1) : 0;

    if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
        if (rampShape != 0) {
            s->tiles = ANIM_VRAM_RESERVE(ANIMATION_RAMP);
            s->animId = ANIMATION_RAMP;
            s->variant = 0;
        } else {
            s->tiles = ANIM_VRAM_RESERVE_VARIANT(ANIMATION_RAMP, 1);
            s->animId = ANIMATION_RAMP;
            s->variant = 1;
        }
    } else {
        s->tiles = ANIM_VRAM_RESERVE_VARIANT(ANIMATION_RAMP, 1);
        s->animId = ANIMATION_RAMP;
        s->variant = 1;
        mask |= FRAME_BIT_FIELD(MOSAIC, 1);
    }

    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = Q(0);
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1) | mask;
}

void Ramp_Display(void)
{
    RampEntity *ramp = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &ramp->s;
    EntityPlacement *me = ramp->base.placement;
    s16 worldX, worldY;
    s16 i;

    worldX = ramp->worldX;
    worldY = ramp->worldY;

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            PlayerActor *p = PLAYER_FROM_SLOT_B(i);
            PlayerCollision_DetachFromSprite(s, p);
        }

        MARK_PLACEMENT_PENDING(me, ramp->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    } else {
        s->x = worldX - gCameraState.x - 0;
        s->y = worldY - gCameraState.y - 2;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void Ramp_OnDestroy(struct TaskNode *t)
{
    RampEntity *ramp = TASK_PAYLOAD(t);
    VramHeap_Release(ramp->s.tiles);
}

void Ramp_TaskGuidePlayers(void)
{
    RampEntity *ramp = TASK_PAYLOAD(gRunningTask);
    Ramp_UpdatePlayers(ramp->mirrored);
    Ramp_Display();
}

void Ramp_LaunchPlayer(PlayerActor *p, u8 flipX, u8 rampShape, u8 launchMode)
{
    s16 arr[6][2];
    s16 launchVelX, launchVelY;
    memcpy(arr, kRampLaunchSpeeds, sizeof(arr));

    launchVelX = arr[((rampShape * 3) + launchMode)][0];
    launchVelY = arr[((rampShape * 3) + launchMode)][1];

    if (flipX) {
        launchVelX = -launchVelX;
        p->moveState |= MOVE_FLAG_FACING_LEFT;
    } else {
        p->moveState &= ~MOVE_FLAG_FACING_LEFT;
    }

    p->moveState &= ~MOVE_FLAG_ON_ENTITY;
    p->touchedSprite = NULL;
    PlayerGimmick_LaunchFromRamp(p, launchVelX, launchVelY);
}
