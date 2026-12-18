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

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"
#include "constants/zones.h"

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ SpriteInstance sprMirroredHalf;
    /* 0x5C */ s32 qWorldX;
    /* 0x60 */ s32 qWorldY;
    /* 0x64 */ u16 angle;
    /* 0x66 */ s16 qSpeed;
    /* 0x68 */ s16 qVelX;
    /* 0x6A */ s16 qVelY;
} SlowChaosLiftEntity;

void SlowChaosLift_TaskSupportRiders(void);
static void SlowChaosLift_InitSprites(SlowChaosLiftEntity *lift);
void SlowChaosLift_TaskFall(void);
void SlowChaosLift_TaskSlide(void);
static void SlowChaosLift_DisplayOrDestroy(void);
void SlowChaosLift_OnDestroy(struct TaskNode *t);

void SlowChaosLift_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(SlowChaosLift_TaskSupportRiders, sizeof(SlowChaosLiftEntity), 0x2100, 0, SlowChaosLift_OnDestroy);
    SlowChaosLiftEntity *lift = TASK_PAYLOAD(t);
    SpriteInstance *s = &lift->s;
    s32 worldX, worldY;

    lift->base.regionX = regionX;
    lift->base.regionY = regionY;
    lift->base.placement = me;
    lift->base.savedPlacementX = me->x;
    lift->base.id = id;

    lift->qWorldX = Q(WORLD_FROM_REGION_TILE(me->x, regionX));
    lift->qWorldY = Q(WORLD_FROM_REGION_TILE(me->y, regionY));

    lift->angle = 0;
    lift->qSpeed = 0x30;
    lift->qVelX = 0;
    lift->qVelY = 0;

    s->x = I(lift->qWorldX) - gCameraState.x;
    s->y = I(lift->qWorldY) - gCameraState.y;

    MARK_PLACEMENT_SPAWNED(me);

    SlowChaosLift_InitSprites(lift);
}

static void SlowChaosLift_InitSprites(SlowChaosLiftEntity *lift)
{
    SpriteInstance *s = &lift->s;
    void *tiles;

    tiles = ANIM_VRAM_RESERVE(ANIMATION_SLOW_LIFT_7);

    s->tiles = tiles;
    s->animId = ANIMATION_SLOW_LIFT_7;
    s->variant = 0;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);

    s = &lift->sprMirroredHalf;
    s->tiles = tiles;
    s->animId = ANIMATION_SLOW_LIFT_7;
    s->variant = 0;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1) | FRAME_BIT_FIELD(X_FLIP, 1);
}

void SlowChaosLift_TaskSupportRiders(void)
{
    SlowChaosLiftEntity *lift = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &lift->s;
    s16 i;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = PLAYER_FROM_SLOT_A(i);

        if (!EntitiesManager_IsPlayerIntangible(p)) {
            u32 res = Player_CollideSolidSprite(s, I(lift->qWorldX), I(lift->qWorldY), p, 1);

            if (res & 0x10000) {
                p->qWorldY += Q_8_8(res);
                gRunningTask->entryFn = SlowChaosLift_TaskFall;
            }
        }
    }

    SlowChaosLift_DisplayOrDestroy();
}

void SlowChaosLift_TaskFall(void)
{
    SlowChaosLiftEntity *lift = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &lift->s;
    s16 i;
    u8 arr[4];
    u32 res;

    s32 offY = Terrain_ScanSurfaceDistance(I(lift->qWorldY), I(lift->qWorldX), 0, +8, arr, Terrain_ProbeTileAngleAlongY);

    if (offY <= 0) {
        lift->qWorldY += Q(offY);
        lift->angle = arr[0] * 4;
        lift->qSpeed = Q(1.25);

        lift->qVelX = (COS(lift->angle) * lift->qSpeed) >> 14;
        lift->qVelY = (SIN(lift->angle) * lift->qSpeed) >> 14;

        lift->qWorldX += lift->qVelX;
        lift->qWorldY += lift->qVelY;

        gRunningTask->entryFn = SlowChaosLift_TaskSlide;
    } else {
        lift->qVelY = lift->qSpeed;
        lift->qWorldY += lift->qVelY;
        lift->qSpeed += Q(0.1875);
    }

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        bool32 cond = FALSE;
        PlayerActor *p = PLAYER_FROM_SLOT_A(i);

        if (!EntitiesManager_IsPlayerIntangible(p)) {
            if ((p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s)) {
                if (lift->angle < Q(2)) {
                    p->qWorldY += Q(8);
                }

                p->qWorldX += lift->qVelX;
                p->qWorldY += lift->qVelY;

                if (!(p->moveState & MOVE_FLAG_EXITING_ACT) && (Player_ProbeCrushCeiling(p) < 0)) {
                    PlayerDeath_ApplyDeathState(p);
                } else {
                    cond = TRUE;
                }
            }

            res = Player_CollideSolidSprite(s, I(lift->qWorldX), I(lift->qWorldY), p, 1);

            if (res & 0x10000) {
                p->qWorldY += Q_8_8(res);

                if (!cond) {
                    p->qSpeedGround >>= 2;
                    p->qSpeedAirX >>= 2;
                    p->qSpeedAirY >>= 2;
                }
            }
        }
    }

    SlowChaosLift_DisplayOrDestroy();
}

// TODO_ Fix fakematch
void SlowChaosLift_TaskSlide(void)
{
    SlowChaosLiftEntity *lift = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &lift->s;
    s32 quadrant = I((lift->angle + Q(0.5)) & TRIG_INDEX_MASK);
    u8 arr[4];
    s16 i;

#ifndef NON_MATCHING
    register s32 quadrantCopy asm("r0") = quadrant;
    register s32 qSnapDistance asm("r1");
    register s32 surfaceDistance asm("r2");
#else
    s32 quadrantCopy = quadrant;
    s32 qSnapDistance;
    s32 surfaceDistance;
#endif

    switch (quadrantCopy) {
        case 0: {
            surfaceDistance = Terrain_ScanSurfaceDistance(I(lift->qWorldY), I(lift->qWorldX), 0, +8, arr, Terrain_ProbeTileAngleAlongY);
        } break;

        case 1: {
            surfaceDistance = Terrain_ScanSurfaceDistance(I(lift->qWorldX), I(lift->qWorldY), 0, -8, arr, Terrain_ProbeTileAngleAlongX);
        } break;

        case 2: {
            surfaceDistance = Terrain_ScanSurfaceDistance(I(lift->qWorldY), I(lift->qWorldX), 0, -8, arr, Terrain_ProbeTileAngleAlongY);
        } break;

        case 3: {
            surfaceDistance = Terrain_ScanSurfaceDistance(I(lift->qWorldX), I(lift->qWorldY), 0, +8, arr, Terrain_ProbeTileAngleAlongX);
        } break;
    }

    quadrantCopy = quadrant;
    switch (quadrantCopy) {
        case 0: {
            qSnapDistance = Q(surfaceDistance);
            lift->qWorldY += qSnapDistance;
        } break;

        case 1: {
            qSnapDistance = Q(surfaceDistance);
            lift->qWorldX -= qSnapDistance;
        } break;

        case 2: {
            qSnapDistance = Q(surfaceDistance);
            lift->qWorldY -= qSnapDistance;
        } break;

        case 3: {
            qSnapDistance = Q(surfaceDistance);
            lift->qWorldX += qSnapDistance;
        } break;
    }

    lift->angle = arr[0] * 4;
    lift->qSpeed = Q(1.25);

    lift->qVelX = (COS(lift->angle) * lift->qSpeed) >> 14;
    lift->qVelY = (SIN(lift->angle) * lift->qSpeed) >> 14;

    lift->qWorldX += lift->qVelX;
    lift->qWorldY += lift->qVelY;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        bool32 cond = FALSE;
        PlayerActor *p = PLAYER_FROM_SLOT_A(i);
        u32 res;

        if (!EntitiesManager_IsPlayerIntangible(p)) {
            if ((p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s)) {
                p->qWorldY += Q(2);

                p->qWorldX += lift->qVelX;
                p->qWorldY += lift->qVelY;

                if (Player_ProbeCrushCeiling(p) < 0) {
                    PlayerDeath_ApplyDeathState(p);
                } else {
                    cond = TRUE;
                }
            }

            res = Player_CollideSolidSprite(s, I(lift->qWorldX), I(lift->qWorldY), p, 1);

            if (res & 0x10000) {
                p->qWorldY += Q_8_8(res);

                if (!cond) {
                    p->qSpeedGround >>= 2;
                    p->qSpeedAirX >>= 2;
                    p->qSpeedAirY >>= 2;
                }
            }
        }
    }

    SlowChaosLift_DisplayOrDestroy();
}

static void SlowChaosLift_DisplayOrDestroy(void)
{
    SlowChaosLiftEntity *lift = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = lift->base.placement;
    SpriteInstance *s, *s2;
    s32 screenX, screenY;
    s16 i;

    screenX = I(lift->qWorldX) - gCameraState.x;
    screenY = I(lift->qWorldY) - gCameraState.y;

    if (!EntitiesManager_IsScreenPosInWideMargin(screenX, screenY)) {
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            PlayerActor *p = PLAYER_FROM_SLOT_B(i);

#ifdef APPLY_ORIGINAL_BUGFIXES
            s = &lift->s;
            PlayerCollision_DetachFromSprite(s, p);

            s2 = &lift->sprMirroredHalf;
            PlayerCollision_DetachFromSprite(s2, p);
#else
            // BUG: PlayerCollision_DetachFromSprite gets called with an uninitialized SpriteInstance pointer without the fix
            PlayerCollision_DetachFromSprite(s, p);
#endif
        }

        MARK_PLACEMENT_PENDING(me, lift->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    } else {
        s = &lift->s;

        s->x = screenX;
        s->y = screenY;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);

        s = &lift->sprMirroredHalf;
        s->x = screenX;
        s->y = screenY;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void SlowChaosLift_OnDestroy(struct TaskNode *t)
{
    SlowChaosLiftEntity *lift = TASK_PAYLOAD(t);
    VramHeap_Release(lift->s.tiles);
}