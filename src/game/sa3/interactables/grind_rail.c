#include "global.h"
#include "core.h"
#include "trig.h"
#include "sprite.h"
#include "malloc_vram.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/shared/stage/terrain_collision.h"
#include "game/sa3/stage/stage.h"
#include "game/interactables/platform_shared.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"
#include "constants/zones.h"

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ u8 orientation;
    /* 0x0D */ u8 railId;
    /* 0x0E */ u8 kind;
} GrindRailEntity;

typedef struct {
    EntitySpawnRef base;
} GrindRailZone; /* 0xC */

void GrindRail_TaskMain(void);
bool16 GrindRail_IsPlayerInTriangle(s32 qLeft, s32 qTop, s32 width, s32 height, u8 kind, PlayerActor *p);

void GrindRail_CreateOfKind(u8 railType, EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(GrindRail_TaskMain, sizeof(GrindRailEntity), 0x2100, 0, NULL);
    GrindRailEntity *rail = TASK_PAYLOAD(t);
    s16 i;

    rail->base.regionX = regionX;
    rail->base.regionY = regionY;
    rail->base.placement = me;
    rail->base.savedPlacementX = me->x;
    rail->base.id = id;

    rail->orientation = me->params.rawParams[4] >> 6;

    i = FIRST_SET_BIT(me->params.rawParams[4], 6);

    rail->railId = 1 + i;
    rail->kind = railType;

    MARK_PLACEMENT_SPAWNED(me);
}

void GrindRail_TaskMain(void)
{
    GrindRailEntity *rail = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = rail->base.placement;
    s32 i;
    u8 probeAngle[4];
    s32 qWorldX, qWorldY;
    s32 qLeft, qTop;
    s32 qRight, qBottom;
    s32 screenX, screenY;

    qWorldX = Q(WORLD_FROM_REGION_TILE(rail->base.savedPlacementX, rail->base.regionX));
    qWorldY = Q(WORLD_FROM_REGION_TILE(me->y, rail->base.regionY));

    qTop = qWorldY + Q(me->params.signedParams[1] * TILE_WIDTH);
    qBottom = qTop + Q(me->params.rawParams[3] * TILE_WIDTH);
    qLeft = qWorldX + Q(me->params.signedParams[0] * TILE_WIDTH);
    qRight = qLeft + Q(me->params.rawParams[2] * TILE_WIDTH);

    screenX = I(qWorldX) - gCameraState.x;
    screenY = I(qWorldY) - gCameraState.y;

    if (OFFSCREEN_BEYOND_REGION_CAST(u32, screenX, screenY)) {
        MARK_PLACEMENT_PENDING(me, rail->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    }

    // _080392D8
#ifndef NON_MATCHING
    // TODO: Fake-match (keep me in r9, &p->layer in sl, and loop counter reload in r2)
    for (i = 0;;) {
#else
    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
#endif
        PlayerActor *p;

        if ((ACTIVE_PLAY_MODE == PLAY_MODE_MP_ONE_CART) && (i != 0)) {
#ifndef NON_MATCHING
            goto next_iter;
#else
            continue;
#endif
        }

        p = PLAYER_FROM_SLOT_B(i);

        if (((p->identityBits.inputSource == 1) //
             || (p->identityBits.inputSource == 2) //
             || (p->identityBits.inputSource == 4)) //
            && !(p->moveState & (MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_DEAD)) //
            && (p->stateFn != PlayerGimmick_StateMazeTravel) //
            && (p->stateFn != PlayerGimmick_StatePandaCart) //
            && ((p->qSpeedAirY >= 0) || !(p->moveState & MOVE_FLAG_IN_AIR)) //
            && ((p->identityBits.animState != PAS_KNUCKLES_WALL_GRAB) && (p->identityBits.animState != PAS_KNUCKLES_WALL_CLIMB)) //
            && ((rail->orientation != 3) || (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED)) //
            && ((p->qWorldX >= qLeft) && (p->qWorldX <= qRight)) //
            && ((p->qWorldY >= qTop) && (p->qWorldY <= qBottom))) {
            // _080393B4
            bool32 isInside = FALSE;
            s32 width, height;

            if (rail->kind == 0) {
                isInside = TRUE;
            } else {
                // _080393D8

                width = me->params.rawParams[2] * TILE_WIDTH;
                height = me->params.rawParams[3] * TILE_WIDTH;

                if (GrindRail_IsPlayerInTriangle(qLeft, qTop, width, height, rail->kind, p)) {
                    isInside = TRUE;
                }
            }

            if (isInside) {
#ifndef NON_MATCHING
                asm("" ::"r"(isInside));
#endif
                // _08039400
                p->identityBits.reserved2CBit0 = 1;

                if (p->identityBits.grindRailId != rail->railId) {
                    // _08039420
#ifndef NON_MATCHING
                    register u8 *layer asm("sl");
                    u16 anim0;
                    u32 diff;
#endif
                    s32 res;
                    s16 effectiveFallSpeed;

                    p->layer = PLAYER_LAYER_ID_FRONT;
#ifndef NON_MATCHING
                    anim0 = p->identityBits.animState;
                    diff = (u16)(anim0 - PAS_KNUCKLES_GLIDE);
                    layer = &p->layer;
                    if ((diff <= 1) || (anim0 == PAS_KNUCKLES_GLIDE_SLIDE)) {
                        effectiveFallSpeed = I(p->qSpeedAirY) + 4;
                    } else {
                        effectiveFallSpeed = I(p->qSpeedAirY);
                    }
#else
                    if ((p->identityBits.animState == PAS_KNUCKLES_GLIDE) //
                        || (p->identityBits.animState == PAS_KNUCKLES_GLIDE_TURN) //
                        || (p->identityBits.animState == PAS_KNUCKLES_GLIDE_SLIDE)) {
                        effectiveFallSpeed = I(p->qSpeedAirY) + 4;
                    } else {
                        effectiveFallSpeed = I(p->qSpeedAirY);
                    }
#endif

                    if (!(p->moveState & MOVE_FLAG_GRAVITY_FLIPPED)) {
                        res = Terrain_ScanSurfaceDistanceFar(I(p->qWorldY) + p->spriteOffsetY, I(p->qWorldX), 0, +8, &probeAngle[0], Terrain_ProbeTileAngleAlongY);
                        if (res >= effectiveFallSpeed) {
                            if (!(p->moveState & MOVE_FLAG_GRAVITY_FLIPPED)) {
#ifndef NON_MATCHING
                                {
                                    register u8 b asm("r0") = PLAYER_LAYER_ID_BACK;
                                    *layer = b;
                                }
                                goto next_iter;
#else
                                p->layer = PLAYER_LAYER_ID_BACK;
                                continue;
#endif
                            }
                        } else {
                            goto skip_other_check;
                        }
                    }
                    // _08039490

                    res = Terrain_ScanSurfaceDistanceFar(I(p->qWorldY) - p->spriteOffsetY, I(p->qWorldX), 0, -8, &probeAngle[0], Terrain_ProbeTileAngleAlongY);
                    if (res < effectiveFallSpeed) {
                        // _080394B8
                    skip_other_check:
                        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                            p->qWorldY -= Q(res);
                        } else {
                            p->qWorldY += Q(res);
                        }

                        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                            probeAngle[0] += 0x80;
                        }
                        // _080394F0

                        p->rotation = probeAngle[0];

                        p->gimmickArg = rail->railId;

                        PlayerState_AssignHandler(p, PlayerGimmick_StartGrinding);
                        return;
                    } else {
#ifndef NON_MATCHING
                        {
                            register u8 b asm("r0") = PLAYER_LAYER_ID_BACK;
                            *layer = b;
                        }
#else
                        p->layer = PLAYER_LAYER_ID_BACK;
#endif
                    }
                }
            }
        }
#ifndef NON_MATCHING
    next_iter:
        {
            register s32 next asm("r2") = i + 1;
            i = next;
            if (next > 1) {
                break;
            }
        }
#endif
    }
}

bool16 GrindRail_IsPlayerInTriangle(s32 qLeft, s32 qTop, s32 width, s32 height, u8 kind, PlayerActor *p)
{
    s32 playerRailBoxX = I(p->qWorldX - qLeft);
    s32 playerRailBoxY = I(p->qWorldY - qTop);
    s32 ratio, v;

    if (kind == 1) {
        if (width < height) {
            ratio = ((height << 4) / width);
            v = ((playerRailBoxX * ratio) >> 4) + playerRailBoxY;

            if (v <= height) {
                return TRUE;
            }
        } else {
            ratio = ((width << 4) / height);
            v = ((ratio * playerRailBoxY) >> 4) + playerRailBoxX;

            if (v <= width) {
                return TRUE;
            }
        }
    } else if (kind == 2) {
        if (width < height) {
            ratio = ((height << 8) / width);

            if (playerRailBoxX == 0) {
                return TRUE;
            } else {
                if (ratio <= ((playerRailBoxY << 8) / playerRailBoxX)) {
                    return TRUE;
                }
            }
        } else {
            ratio = ((width << 8) / height);

            if (playerRailBoxY == 0) {
                return TRUE;
            } else {
                if (ratio >= ((playerRailBoxX << 8) / playerRailBoxY)) {
                    return TRUE;
                }
            }
        }
    } else if (kind == 3) {
        if (width < height) {
            ratio = (height << 8) / width;

            if (playerRailBoxX == 0) {
                if (playerRailBoxY == 0) {
                    return TRUE;
                }
            } else {
                if (ratio >= ((playerRailBoxY << 8) / playerRailBoxX)) {
                    return TRUE;
                }
            }
        } else {
            ratio = (width << 8) / height;

            if (playerRailBoxY == 0) {
                return TRUE;
            }

            if (ratio <= ((playerRailBoxX << 8) / playerRailBoxY)) {
                return TRUE;
            }
        }
    } else if (kind == 4) {
        if (width < height) {
            ratio = ((height << 4) / width);

            if ((((ratio * playerRailBoxX) >> 4) + playerRailBoxY) >= height) {
                return TRUE;
            }
        } else {
            ratio = ((width << 4) / height);

            if ((((ratio * playerRailBoxY) >> 4) + playerRailBoxX) >= width) {
                return TRUE;
            }
        }
    }

    return FALSE;
}

void GrindRailCutoff_TaskWatchPlayers(void)
{
    GrindRailZone *ia = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = ia->base.placement;
    s32 worldX, worldY;
    s32 qLeft, qRight;
    s32 qTop, qBottom;
    s32 i;

    worldX = WORLD_FROM_REGION_TILE(ia->base.savedPlacementX, ia->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, ia->base.regionY);

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        MARK_PLACEMENT_PENDING(me, ia->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    }

    qTop = Q(worldY) + Q(me->params.signedParams[1] * TILE_WIDTH);
    qBottom = qTop + Q(me->params.rawParams[3] * TILE_WIDTH);
    qLeft = Q(worldX) + Q(me->params.signedParams[0] * TILE_WIDTH);
    qRight = qLeft + Q(me->params.rawParams[2] * TILE_WIDTH);

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        if ((ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) || (i == 0)) {
            PlayerActor *p = PLAYER_FROM_SLOT_B(i);

            if (((p->identityBits.inputSource == 1) || (p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 4))
                && !(p->moveState & (MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_DEAD)) && (p->qWorldX > qLeft) && (p->qWorldX < qRight)
                && (p->qWorldY > qTop) && (p->qWorldY < qBottom)) {

                if (p->moveState & MOVE_FLAG_GRINDING) {
                    PlayerState_AssignHandler(p, PlayerGimmick_LeaveGrindRail);
                }

                p->layer = PLAYER_LAYER_ID_BACK;
            }
        }
    }
}

void GrindRailLaunch_TaskWatchPlayers(void)
{
    GrindRailZone *ia = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = ia->base.placement;
    s32 worldX, worldY;
    s32 qLeft, qRight;
    s32 qTop, qBottom;
    s32 i;

    worldX = WORLD_FROM_REGION_TILE(ia->base.savedPlacementX, ia->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, ia->base.regionY);

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        MARK_PLACEMENT_PENDING(me, ia->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    }

    qTop = Q(worldY) + Q(me->params.signedParams[1] * TILE_WIDTH);
    qBottom = qTop + Q(me->params.rawParams[3] * TILE_WIDTH);
    qLeft = Q(worldX) + Q(me->params.signedParams[0] * TILE_WIDTH);
    qRight = qLeft + Q(me->params.rawParams[2] * TILE_WIDTH);

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        if ((ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) || (i == 0)) {
            PlayerActor *p = PLAYER_FROM_SLOT_B(i);

            if (((p->identityBits.inputSource == 1) || (p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 4))
                && !(p->moveState & (MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_DEAD))
                && ((p->moveState & MOVE_FLAG_GRINDING) && (p->qWorldX > qLeft) && (p->qWorldX < qRight) && (p->qWorldY > qTop)
                    && (p->qWorldY < qBottom))) {
                {
                    PlayerGimmick_LaunchOffGrindRailEnd(p);
                }
            }
        }
    }
}

void GrindRail_CreateFull(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { GrindRail_CreateOfKind(0, me, regionX, regionY, id); }

void GrindRail_CreateUpperLeft(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { GrindRail_CreateOfKind(1, me, regionX, regionY, id); }

void GrindRail_CreateLowerLeft(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { GrindRail_CreateOfKind(2, me, regionX, regionY, id); }

void GrindRail_CreateUpperRight(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { GrindRail_CreateOfKind(3, me, regionX, regionY, id); }

void GrindRail_CreateLowerRight(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { GrindRail_CreateOfKind(4, me, regionX, regionY, id); }

void GrindRailCutoff_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(GrindRailCutoff_TaskWatchPlayers, sizeof(GrindRailZone), 0x2100, 0, NULL);
    GrindRailZone *ia = TASK_PAYLOAD(t);

    ia->base.regionX = regionX;
    ia->base.regionY = regionY;
    ia->base.placement = me;
    ia->base.savedPlacementX = me->x;
    ia->base.id = id;

    MARK_PLACEMENT_SPAWNED(me);
}

void GrindRailLaunch_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(GrindRailLaunch_TaskWatchPlayers, sizeof(GrindRailZone), 0x2100, 0, NULL);
    GrindRailZone *ia = TASK_PAYLOAD(t);

    ia->base.regionX = regionX;
    ia->base.regionY = regionY;
    ia->base.placement = me;
    ia->base.savedPlacementX = me->x;
    ia->base.id = id;

    MARK_PLACEMENT_SPAWNED(me);
}
