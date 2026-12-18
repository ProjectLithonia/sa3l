#include <string.h> // memcpy
#include "global.h"
#include "trig.h"
#include "malloc_vram.h"
#include "game/interactables/platform_shared.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/shared/stage/terrain_collision.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/zones.h"

void MovingPlatform_TaskTravel(void);
bool16 MovingPlatform_DestroyIfOffscreen(SpriteInstance *s);
bool16 MovingPlatform_BeginFall(void);
void MovingPlatform_TaskFallAccel(void);
void MovingPlatform_TaskFallContinue(void);
void MovingPlatform_OnDestroy(struct TaskNode *);

typedef struct {
    /* 0x00 */ PlatformMover common;
    /* 0x2C */ SpriteInstance s;
    /* 0x54 */ u8 riderFrames;
    /* 0x55 */ u8 styleSlot : 2;
    /* 0x55 */ u8 fallsOnRide : 1;
    /* 0x55 */ u8 solidAllSides : 1;
    /* 0x55 */ u8 landsOnTerrain : 1;
    /* 0x55 */ u8 useWoodSkin : 1;
} MovingPlatformEntity;

static void MovingPlatform_InitSprite(u16, u16, SpriteInstance *);

void MovingPlatform_Create(s16 kindA, s16 sharedKind, EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(MovingPlatform_TaskTravel, sizeof(MovingPlatformEntity), 0x2100, 0, MovingPlatform_OnDestroy);
    MovingPlatformEntity *platform = TASK_PAYLOAD(t);
    SpriteInstance *s = &platform->s;
    PlatformMover *shared = &platform->common;
    s32 qWorldX, qWorldY;
    s32 qLeft, qTop;
    s32 qHalfHeight, qHalfWidth;
    s16 i;

    shared->base.regionX = regionX;
    shared->base.regionY = regionY;
    shared->base.placement = me;
    shared->base.savedPlacementX = me->x;
    shared->base.id = id;

    qWorldX = Q(WORLD_FROM_REGION_TILE(me->x, regionX));
    shared->qWorldX = qWorldX;
    qWorldY = Q(WORLD_FROM_REGION_TILE(me->y, regionY));
    shared->qWorldY = qWorldY;

    shared->phase = PlatformShared_ComputePhase(sharedKind, I(qWorldX), I(qWorldY), me);
    shared->kind = sharedKind;
    platform->riderFrames = 0;

    platform->styleSlot = kindA;

    qTop = qWorldY + Q(me->params.signedParams[1] * TILE_WIDTH);
    qHalfHeight = Q(me->params.rawParams[3] * (TILE_WIDTH / 2));

    qLeft = qWorldX + Q(me->params.signedParams[0] * TILE_WIDTH);
    qHalfWidth = Q(me->params.rawParams[2] * (TILE_WIDTH / 2));

    shared->qExtentY = qHalfHeight;
    shared->qExtentX = qHalfWidth;

    shared->qCenterX = qLeft + qHalfWidth;
    shared->qCenterY = qTop + qHalfHeight;

    for (i = 0; i < 5; i++) {
        if (BIT_EXTRACT(me->params.rawParams[4], i)) {
            break;
        }
    }

    shared->speedMultiplier = i + 1;

    switch (kindA) {
        case 0: {
            if (me->params.rawParams[4] & 0x80) {
                platform->solidAllSides = 1;
            } else {
                platform->solidAllSides = 0;
            }

            platform->fallsOnRide = 0;
            platform->landsOnTerrain = 0;
            platform->useWoodSkin = 0;
        } break;

        case 1: {
            platform->solidAllSides = 0;
            platform->fallsOnRide = 1;
            platform->landsOnTerrain = 0;
            platform->useWoodSkin = 0;
        } break;

        case 2: {
            platform->solidAllSides = 1;

            if (me->params.rawParams[4] & 0x80) {
                platform->fallsOnRide = 1;
            } else {
                platform->fallsOnRide = 0;
            }

            if (me->params.rawParams[4] & 0x40) {
                platform->landsOnTerrain = 1;
            } else {
                platform->landsOnTerrain = 0;
            }

            if (me->params.rawParams[4] & 0x20) {
                platform->useWoodSkin = 1;
            } else {
                platform->useWoodSkin = 0;
            }

        } break;
    }

    s->x = I(qWorldX);
    s->y = I(qWorldY);

    MARK_PLACEMENT_SPAWNED(me);

    MovingPlatform_InitSprite(platform->styleSlot, platform->useWoodSkin, s);
}

void MovingPlatform_TaskTravel()
{
    MovingPlatformEntity *platform;
    PlatformMover *shared;
    SpriteInstance *s;
    s32 qWorldX, qWorldY;
    s32 qInitialWorldX, qInitialWorldY;
    s16 i;
    s16 qSpeed;
    s16 riderState = 0;
    platform = TASK_PAYLOAD(gRunningTask);
    shared = &platform->common;
    s = &platform->s;

    qWorldX = platform->common.qWorldX;
    qWorldY = platform->common.qWorldY;

    PlatformShared_UpdatePosition(&platform->common);

    // TODO: Why are they doing this?
    qInitialWorldX = qWorldX -= shared->qWorldX;
    qInitialWorldY = qWorldY -= shared->qWorldY;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        if ((ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) || (i == 0)) {
            PlayerActor *p = PLAYER_FROM_SLOT_A(i);

            if (!EntitiesManager_IsPlayerIntangible(p)) {
                u32 res;

                if ((p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s)) {
                    p->qWorldX -= qWorldX;

                    if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                        qWorldY += Q(4);
                    } else {
                        qWorldY -= Q(4);
                    }

                    p->qWorldY -= qWorldY;
                    riderState = +1;

                    if (platform->fallsOnRide) {
                        if (MovingPlatform_BeginFall()) {
                            return;
                        }
                    }
                } else if (riderState == 0) {
                    riderState = -1;
                }

                res = Player_CollideSolidSprite(s, I(shared->qWorldX), I(shared->qWorldY), p, 0);

                if (res & 0x10000) {
                    p->qWorldY += Q_8_8(res);
                    p->qSpeedAirY = Q(0);
                    p->rotation = 0;

                    if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
                        if (((riderState == +1) && (qInitialWorldY > Q(2))) || ((riderState != +1) && (qInitialWorldY > Q(0)))) {
                            if (Player_ProbeCrushCeiling(p) < 0) {
                                if (!EntitiesManager_IsPlayerOutOfLocalPlay(p)) {
                                    PlayerDeath_ApplyDeathState(p);
                                }
                            }
                        }
                    }
                } else if (!platform->solidAllSides) {
                    continue;
                } else if (res & 0x20000) {
                    if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                        s32 qPlayerY;
                        s32 qOffsetY = Q(res & 0xFF00);
                        qPlayerY = p->qWorldY;

                        if (riderState == +1) {
                            p->qWorldY = qPlayerY - Q(6);
                            p->qWorldY += qOffsetY;
                        } else {
                            p->qWorldY = qPlayerY - Q(4);
                            p->qWorldY += qOffsetY;
                        }

                    } else {
                        s32 qDiff = Q(res & 0xFF00);
                        s32 qPlayerY = p->qWorldY;

                        if (riderState == +1) {
                            p->qWorldY = qPlayerY + Q(6);
                            p->qWorldY += qDiff;
                        } else {
                            p->qWorldY = qPlayerY + Q(4);
                            p->qWorldY += qDiff;
                        }

                        if (((riderState == +1) && (qInitialWorldY < Q(2))) || ((riderState != +1) && (qInitialWorldY < Q(0)))) {
                            p->qWorldY -= qInitialWorldY;
                        }
                    }

#ifndef NON_MATCHING
                    // NOTE: This is only here to prevent a jump from being optimized out
                    asm("");
#endif
                    if (riderState == +1) {
                        if (qInitialWorldY < Q(2)) {
                            // TODO: Remove goto
                            goto test;
                        } else {
                            p->qSpeedAirY = Q(0);
                        }
                    } else {
                        if (qInitialWorldY < Q(0)) {
                        test:
                            p->qSpeedAirY = -qInitialWorldY;
                        } else {
                            p->qSpeedAirY = Q(0);
                        }
                    }

                    if (!EntitiesManager_IsPlayerOutOfLocalPlay(p)) {
                        if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
                            if (Player_ProbeCrushFloor(p) < 0) {
                                PlayerDeath_ApplyDeathState(p);
                            } else if (!(p->moveState & MOVE_FLAG_IN_AIR)) {
                                Player_SetStandingHitbox(p);

                                p->identityBits.animState = PAS_FALL;
                                Player_EnterFall(p);
                            }
                        }
                    }
                }

                if ((platform->solidAllSides) && (res & 0xC0000)) {
                    p->qWorldX += Q_8_8((s16)res >> 8);

                    if (((res & 0x40000) && (p->moveState & MOVE_FLAG_FACING_LEFT))
                        || ((res & 0x80000) && !(p->moveState & MOVE_FLAG_FACING_LEFT))) {
                        if (p->moveState & MOVE_FLAGS_JUMPING) {
                            p->qSpeedAirX = 0;
                            p->qSpeedGround = 0;

                            if (Player_ProbeTerrainRaw(3, p, 0, 0) < 0) {
                                p->qWorldY -= Q(9);

                                if (p->moveState & MOVE_FLAG_FACING_LEFT) {
                                    p->qWorldX += Q(16);
                                } else {
                                    p->qWorldX -= Q(16);
                                }
                            }
                        } else {
                            if ((p->identityBits.character != PLAYABLE_KNUCKLES) || (p->identityBits.animState != PAS_KNUCKLES_GLIDE)) {
                                if ((res & MOVE_FLAG_SPECIAL_LOCOMOTION) && (p->heldKeys & DPAD_LEFT)) {
                                    if (qWorldX != Q(0)) {
                                        p->qWorldX -= Q(2);
                                    } else {
                                        p->qWorldX -= Q(1);
                                    }

                                    p->qSpeedGround = -qWorldX; // huh?
                                    p->moveState |= MOVE_FLAG_PUSHING;
                                } else if ((res & MOVE_FLAG_NO_WALL_COLLISION) && (p->heldKeys & DPAD_RIGHT)) {
                                    if (qWorldX != Q(0)) {
                                        p->qWorldX += Q(2);
                                    } else {
                                        p->qWorldX += Q(1);
                                    }

                                    p->qSpeedGround = -qWorldX; // huh?
                                    p->moveState |= MOVE_FLAG_PUSHING;
                                } else {
                                    p->qSpeedGround = Q(0);
                                }
                            }
                        }
                    }

                    if ((p->identityBits.animState == PAS_KNUCKLES_WALL_GRAB) || (p->identityBits.animState == PAS_KNUCKLES_WALL_CLIMB) || (p->identityBits.animState == PAS_KNUCKLES_WALL_SPIN_DASH)
                        || (p->identityBits.animState == PAS_KNUCKLES_WALL_CLIMB_OVER)) {
                        PlayerDeath_ApplyDeathState(p);
                    }

                    if ((Player_ProbeCrushLeftWall(p) < 0) || (Player_ProbeCrushRightWall(p) < 0)) {
                        if (!EntitiesManager_IsPlayerOutOfLocalPlay(p)) {
                            PlayerDeath_ApplyDeathState(p);
                        }
                    }
                }
            }
        }
    }

    if (riderState != 0) {
        if ((riderState == +1) && (platform->riderFrames < 16)) {
            platform->riderFrames++;
        } else if ((riderState == -1) && (platform->riderFrames > 0)) {
            platform->riderFrames--;
        }
    }

    qSpeed = SIN(platform->riderFrames * 16) >> 5;
    shared->qWorldY += qSpeed;

    if (!MovingPlatform_DestroyIfOffscreen(s)) {
        PlatformShared_Draw(shared, s);
    }
}

bool16 MovingPlatform_DestroyIfOffscreen(SpriteInstance *s)
{
    MovingPlatformEntity *platform = TASK_PAYLOAD(gRunningTask);
    PlatformMover *shared = &platform->common;
    EntityPlacement *me = platform->common.base.placement;
    s16 i, j;
    s16 k = 0;

    for (i = 0; i < 2; i++) {
        s32 screenX, screenY;

        if (i == 0) {
            screenX = WORLD_FROM_REGION_TILE(shared->base.savedPlacementX, shared->base.regionX) - gCameraState.x;
            screenY = WORLD_FROM_REGION_TILE(me->y, shared->base.regionY) - gCameraState.y;
        } else {
            screenX = I(shared->qWorldX) - gCameraState.x;
            screenY = I(shared->qWorldY) - gCameraState.y;
        }

        if (OFFSCREEN_BEYOND_REGION_CAST(u32, screenX, screenY)) {
            k++;
        }
    }

    if (k >= 2) {
        for (j = 0; j < SOLO_TEAM_SIZE; j++) {
            PlayerActor *p = PLAYER_FROM_SLOT_B(j);

            PlayerCollision_DetachFromSprite(s, p);
        }

        MARK_PLACEMENT_PENDING(me, shared->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return TRUE;
    } else {
        return FALSE;
    }
}

bool16 MovingPlatform_BeginFall(void)
{
    MovingPlatformEntity *platform = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &platform->s;
    s16 i;

    platform->riderFrames = 0;

    if (MovingPlatform_DestroyIfOffscreen(s)) {
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            PlayerActor *p = PLAYER_FROM_SLOT_A(i);

            if ((p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s)) {
                p->moveState &= ~MOVE_FLAG_ON_ENTITY;
                p->moveState |= MOVE_FLAG_IN_AIR;
                p->touchedSprite = NULL;
            }
        }

        return TRUE;
    } else {
        gRunningTask->entryFn = MovingPlatform_TaskFallAccel;
        return FALSE;
    }
}

void MovingPlatform_TaskFallAccel(void)
{
    MovingPlatformEntity *platform = TASK_PAYLOAD(gRunningTask);
    PlatformMover *shared = &platform->common;
    MovingPlatformEntity *platform2 = TASK_PAYLOAD(gRunningTask);
#ifndef NON_MATCHING
    // TODO: Fake-match
    register SpriteInstance *s asm("sl") = &platform->s;
    register s32 qWorldY asm("sb");
#else
    SpriteInstance *s = &platform->s;
    s32 qWorldY;
#endif
    PlayerActor *p;
    s16 i;

    qWorldY = shared->qWorldY;
    platform->common.qWorldY = qWorldY + platform->riderFrames * 42;
    platform->riderFrames++;

    qWorldY -= shared->qWorldY;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = PLAYER_FROM_SLOT_A(i);

        if (((p->identityBits.inputSource == 1) || (p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 4)) && !EntitiesManager_IsPlayerIntangible(p)) {
            u32 res;

            if ((p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s)) {
                p->qWorldY -= qWorldY * 2;
                Player_AirCollideTerrain(p);
            }

            res = Player_CollideSolidSprite(s, I(platform->common.qWorldX), I(platform->common.qWorldY), p, 0);
            if (res & 0x10000) {
                p->qWorldY += Q_8_8(res);
                p->rotation = 0;

                if (Player_ProbeCrushCeiling(p) < 0) {
                    if (!EntitiesManager_IsPlayerOutOfLocalPlay(p)) {
                        PlayerDeath_ApplyDeathState(p);
                    }
                }
            } else if (platform2->solidAllSides && res & 0x20000) {
                if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                    p->qWorldY += -Q(4) + Q_8_8(res);
                } else {
                    p->qWorldY += +Q(4) + Q_8_8(res);
                }
                p->qSpeedAirY = 0;

                if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
                    if (Player_ProbeCrushFloor(p) < 0) {
                        if (!EntitiesManager_IsPlayerOutOfLocalPlay(p)) {
                            PlayerDeath_ApplyDeathState(p);
                        }
                    } else if ((p->identityBits.animState == PAS_KNUCKLES_WALL_GRAB) || (p->identityBits.animState == PAS_KNUCKLES_WALL_CLIMB) || (p->identityBits.animState == PAS_KNUCKLES_WALL_SPIN_DASH)
                               || (p->identityBits.animState == PAS_KNUCKLES_WALL_CLIMB_OVER)) {
                        Player_SetStandingHitbox(p);

                        p->identityBits.animState = PAS_FALL;
                        Player_EnterFall(p);
                    }
                }
            }

            if (platform2->solidAllSides && (res & 0xC0000)) {
                p->qWorldX += Q_8_8((s16)res >> 8);
                p->qSpeedAirX = 0;

                if (((res & 0x40000) && (p->moveState & MOVE_FLAG_FACING_LEFT))
                    || ((res & 0x80000) && !(p->moveState & MOVE_FLAG_FACING_LEFT))) {
                    p->qSpeedGround = 0;
                }

                if ((p->identityBits.animState == PAS_KNUCKLES_WALL_GRAB) || (p->identityBits.animState == PAS_KNUCKLES_WALL_CLIMB) || (p->identityBits.animState == PAS_KNUCKLES_WALL_SPIN_DASH)
                    || (p->identityBits.animState == PAS_KNUCKLES_WALL_CLIMB_OVER)) {
                    if (!EntitiesManager_IsPlayerOutOfLocalPlay(p)) {
                        PlayerDeath_ApplyDeathState(p);
                    }
                }

                if (Player_ProbeCrushLeftWall(p) < 0) {
                    if (!EntitiesManager_IsPlayerOutOfLocalPlay(p)) {
                        PlayerDeath_ApplyDeathState(p);
                    }
                }

                if ((Player_ProbeCrushRightWall(p) < 0) && !EntitiesManager_IsPlayerOutOfLocalPlay(p)) {
                    PlayerDeath_ApplyDeathState(p);
                }
            }
        }
    }

    if (MovingPlatform_DestroyIfOffscreen(s)) {
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            p = PLAYER_FROM_SLOT_A(i);

            if ((p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s)) {
                p->moveState &= ~MOVE_FLAG_ON_ENTITY;
                p->moveState |= MOVE_FLAG_IN_AIR;
                p->touchedSprite = NULL;
            }
        }
    } else {
        if (platform2->landsOnTerrain) {
            s32 res = Terrain_MeasureTileDistance(I(platform->common.qWorldY), I(platform->common.qWorldX), 1, 8, Terrain_ProbeTileAlongY);

            if (res <= 0) {
                platform->common.qWorldY -= Q(res);
                platform2->riderFrames = 0xFF;
                gRunningTask->entryFn = MovingPlatform_TaskFallContinue;
            }
        }

        PlatformShared_Draw(&platform->common, s);

        if (platform2->riderFrames >= 30) {
            gRunningTask->entryFn = MovingPlatform_TaskFallContinue;
        }
    }
}

void MovingPlatform_TaskFallContinue(void)
{
    MovingPlatformEntity *platform = TASK_PAYLOAD(gRunningTask);
    PlatformMover *shared = &platform->common;
    MovingPlatformEntity *platform2 = TASK_PAYLOAD(gRunningTask);
#ifndef NON_MATCHING
    // TODO: Fake-match
    register SpriteInstance *s asm("sl") = &platform->s;
    register s32 qWorldY asm("sb");
#else
    SpriteInstance *s = &platform->s;
    s32 qWorldY;
#endif
    PlayerActor *p;
    s16 i;

    qWorldY = shared->qWorldY;
    if (platform->riderFrames != 0xFF) {
        platform->common.qWorldY = qWorldY + platform->riderFrames * 42;
        platform->riderFrames++;
    }

    qWorldY -= shared->qWorldY;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = PLAYER_FROM_SLOT_A(i);

        if (((p->identityBits.inputSource == 1) || (p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 4)) && !EntitiesManager_IsPlayerIntangible(p)) {
            u32 res;

            if ((p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s)) {
                p->qWorldY -= qWorldY;
                Player_AirCollideTerrain(p);
            }

            res = Player_CollideSolidSprite(s, I(platform->common.qWorldX), I(platform->common.qWorldY), p, 0);
            if (res & 0x10000) {
                p->qWorldY += Q_8_8(res);
                p->rotation = 0;

                if (Player_ProbeCrushCeiling(p) < 0) {
                    if (!EntitiesManager_IsPlayerOutOfLocalPlay(p)) {
                        PlayerDeath_ApplyDeathState(p);
                    }
                }
            } else if (platform2->solidAllSides && res & 0x20000) {
                if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                    p->qWorldY += -Q(4) + Q_8_8(res);
                } else {
                    p->qWorldY += +Q(4) + Q_8_8(res);
                }
                p->qSpeedAirY = 0;

                if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
                    if (Player_ProbeCrushFloor(p) < 0) {
                        if (!EntitiesManager_IsPlayerOutOfLocalPlay(p)) {
                            PlayerDeath_ApplyDeathState(p);
                        }
                    } else if ((p->identityBits.animState == PAS_KNUCKLES_WALL_GRAB) || (p->identityBits.animState == PAS_KNUCKLES_WALL_CLIMB) || (p->identityBits.animState == PAS_KNUCKLES_WALL_SPIN_DASH)
                               || (p->identityBits.animState == PAS_KNUCKLES_WALL_CLIMB_OVER)) {
                        Player_SetStandingHitbox(p);

                        p->identityBits.animState = PAS_FALL;
                        Player_EnterFall(p);
                    }
                }
            }

            if (platform2->solidAllSides && (res & 0xC0000)) {
                p->qWorldX += Q_8_8((s16)res >> 8);
                p->qSpeedAirX = 0;

                if (((res & 0x40000) && (p->moveState & MOVE_FLAG_FACING_LEFT))
                    || ((res & 0x80000) && !(p->moveState & MOVE_FLAG_FACING_LEFT))) {
                    p->qSpeedGround = 0;
                }

                if ((p->identityBits.animState == PAS_KNUCKLES_WALL_GRAB) || (p->identityBits.animState == PAS_KNUCKLES_WALL_CLIMB) || (p->identityBits.animState == PAS_KNUCKLES_WALL_SPIN_DASH)
                    || (p->identityBits.animState == PAS_KNUCKLES_WALL_CLIMB_OVER)) {
                    if (!EntitiesManager_IsPlayerOutOfLocalPlay(p)) {
                        PlayerDeath_ApplyDeathState(p);
                    }
                }

                if (Player_ProbeCrushLeftWall(p) < 0) {
                    if (!EntitiesManager_IsPlayerOutOfLocalPlay(p)) {
                        PlayerDeath_ApplyDeathState(p);
                    }
                }

                if ((Player_ProbeCrushRightWall(p) < 0) && !EntitiesManager_IsPlayerOutOfLocalPlay(p)) {
                    PlayerDeath_ApplyDeathState(p);
                }
            }
        }
    }

    if (MovingPlatform_DestroyIfOffscreen(s)) {
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            p = PLAYER_FROM_SLOT_A(i);

            if ((p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s)) {
                p->moveState &= ~MOVE_FLAG_ON_ENTITY;
                p->moveState |= MOVE_FLAG_IN_AIR;
                p->touchedSprite = NULL;
            }
        }
    } else {
        if ((platform2->landsOnTerrain) && (platform2->riderFrames != 0xFF)) {

            s32 res = Terrain_MeasureTileDistance(I(platform->common.qWorldY) + s->hitboxSlots[0].bounds.yMax, I(platform->common.qWorldX), 1, 8,
                                       Terrain_ProbeTileAlongY);

            if (res <= 0) {
                platform->common.qWorldY += Q(res);
                platform2->riderFrames = 0xFF;
            }
        }

        PlatformShared_Draw(&platform->common, s);
    }
}

static void MovingPlatform_InitSprite(u16 kindA, u16 kindA2MakeWoodPlatform, SpriteInstance *s)
{
    u32 flagEnableMosaic = 0;
    const u16 animsDefault[8][3] = {
        { ANIMATION_PLATFORM_1_1, 1, ANIM_TILE_BUDGET_VARIANT(ANIMATION_PLATFORM_1_1, 1) },
        { ANIMATION_PLATFORM_WIDE_2_1, 0, ANIM_TILE_BUDGET(ANIMATION_PLATFORM_WIDE_2_1) },
        { ANIMATION_PLATFORM_SQUARE_3, 0, ANIM_TILE_BUDGET(ANIMATION_PLATFORM_SQUARE_3) },
        { ANIMATION_PLATFORM_SQUARE_4, 0, ANIM_TILE_BUDGET(ANIMATION_PLATFORM_SQUARE_4) },
        { ANIMATION_PLATFORM_TS, 0, ANIM_TILE_BUDGET(ANIMATION_PLATFORM_TS) },
        { ANIMATION_PLATFORM_BOSS_6, 1, ANIM_TILE_BUDGET_VARIANT(ANIMATION_PLATFORM_BOSS_6, 1) },
        { ANIMATION_PLATFORM_CA, 1, ANIM_TILE_BUDGET_VARIANT(ANIMATION_PLATFORM_CA, 1) },
        { ANIMATION_PLATFORM_TALL_2_1, 0, ANIM_TILE_BUDGET(ANIMATION_PLATFORM_TALL_2_1) },
    };
    const u16 animsHubworld[COURSE_ZONE_COUNT][3] = {
        { ANIMATION_PLATFORM_HUBWORLD, ZONE_INDEX_0, 10 }, { ANIMATION_PLATFORM_HUBWORLD, ZONE_INDEX_1, 10 }, { ANIMATION_PLATFORM_HUBWORLD, ZONE_INDEX_2, 10 }, { ANIMATION_PLATFORM_HUBWORLD, ZONE_INDEX_3, 10 },
        { ANIMATION_PLATFORM_HUBWORLD, ZONE_INDEX_4, 10 }, { ANIMATION_PLATFORM_HUBWORLD, ZONE_INDEX_5, 10 }, { ANIMATION_PLATFORM_HUBWORLD, ZONE_INDEX_6, 10 },
    };
    const u16 array2[7][3] = {
        { ANIMATION_PLATFORM_1_1, 0, ANIM_TILE_BUDGET_VARIANT(ANIMATION_PLATFORM_1_1, 0) },
        { ANIMATION_PLATFORM_2, 0, ANIM_TILE_BUDGET_VARIANT(ANIMATION_PLATFORM_2, 0) },
        { ANIMATION_PLATFORM_CRUMBLING_3_IDLE, 0, 18 },
        { ANIMATION_PLATFORM_4_1, 0, 18 },
        { ANIMATION_PLATFORM_5_1, 0, 18 },
        { ANIMATION_PLATFORM_BOSS_6, 0, 18 },
        { ANIMATION_PLATFORM_CA, 0, 18 },
    };
    AnimIndex anim;
    u16 variant;
    u16 tileCount;

    if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
        if (kindA == 2) {
            if (gStageData.act == ACT_SLOT_BONUS_ENEMIES) {
                anim = ANIMATION_PLATFORM_BONUS;
                variant = 0;
                tileCount = ANIM_TILE_BUDGET_VARIANT(ANIMATION_PLATFORM_BONUS, 0);
            } else if (kindA2MakeWoodPlatform) {
                anim = animsDefault[7][0];
                variant = animsDefault[7][1];
                tileCount = animsDefault[7][2];
            } else {
                anim = animsDefault[gStageData.zone][0];
                variant = animsDefault[gStageData.zone][1];
                tileCount = animsDefault[gStageData.zone][2];
            }
        } else {
            if (gStageData.act == ACT_SLOT_BONUS_ENEMIES) {
                anim = ANIMATION_PLATFORM_BONUS;
                variant = 1;
                tileCount = ANIM_TILE_BUDGET_VARIANT(ANIMATION_PLATFORM_BONUS, 1);
            } else if (gStageData.act != ACT_SLOT_HUB_AREA) {
                anim = array2[gStageData.zone][0];
                variant = array2[gStageData.zone][1];
                tileCount = array2[gStageData.zone][2];
            } else {
                anim = animsHubworld[gStageData.zone][0];
                variant = animsHubworld[gStageData.zone][1];
                tileCount = animsHubworld[gStageData.zone][2];
            }
        }
    } else {
        anim = ANIMATION_PLATFORM_2;
        variant = 0;
        tileCount = ANIM_TILE_BUDGET_VARIANT(ANIMATION_PLATFORM_2, 0);
        flagEnableMosaic = FRAME_BIT_MASK_MOSAIC;
    }

    s->tiles = VramHeap_Acquire(tileCount);
    s->animId = anim;
    s->variant = variant;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = flagEnableMosaic | FRAME_BIT_FIELD(PRIORITY, 1);
}

void MovingPlatform_CreateKind0Dir0(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { MovingPlatform_Create(0, 0, me, regionX, regionY, id); }

void MovingPlatform_CreateKind0Dir1(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { MovingPlatform_Create(0, 1, me, regionX, regionY, id); }

void MovingPlatform_CreateKind0Dir2(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { MovingPlatform_Create(0, 2, me, regionX, regionY, id); }

void MovingPlatform_CreateKind0Dir3(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { MovingPlatform_Create(0, 3, me, regionX, regionY, id); }

void MovingPlatform_CreateKind1Dir0(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { MovingPlatform_Create(1, 0, me, regionX, regionY, id); }

void MovingPlatform_CreateKind1Dir1(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { MovingPlatform_Create(1, 1, me, regionX, regionY, id); }

void MovingPlatform_CreateKind1Dir2(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { MovingPlatform_Create(1, 2, me, regionX, regionY, id); }

void MovingPlatform_CreateKind1Dir3(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { MovingPlatform_Create(1, 3, me, regionX, regionY, id); }

void MovingPlatform_CreateKind2Dir0(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { MovingPlatform_Create(2, 0, me, regionX, regionY, id); }

void MovingPlatform_CreateKind2Dir1(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { MovingPlatform_Create(2, 1, me, regionX, regionY, id); }

void MovingPlatform_CreateKind2Dir2(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { MovingPlatform_Create(2, 2, me, regionX, regionY, id); }

void MovingPlatform_CreateKind2Dir3(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { MovingPlatform_Create(2, 3, me, regionX, regionY, id); }

void MovingPlatform_OnDestroy(struct TaskNode *t)
{
    MovingPlatformEntity *platform = TASK_PAYLOAD(t);
    VramHeap_Release(platform->s.tiles);
}