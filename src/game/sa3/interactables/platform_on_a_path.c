#include "global.h"
#include "sprite.h"
#include "task.h"
#include "malloc_vram.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/zones.h"

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ bool8 isMoving;
    /* 0x35 */ u8 qMoveSpeed; // Q_4_4
    /* 0x36 */ u16 waitFrames;
    /* 0x38 */ const u16 *routeCursor;
    /* 0x3C */ PointS32 qPos;
    /* 0x44 */ PointS32 qGoal;
} PlatformOnPathEntity; /* size: 0x4C */

void PlatformOnPath_TaskFollowRoute(void);
static void PlatformOnPath_InitSprite(SpriteInstance *);
void PlatformOnPath_DisplayOrDestroy(void);
void PlatformOnPath_OnDestroy(struct TaskNode *);

extern const u16 **kPlatformPathZoneTable[COURSE_ZONE_COUNT];

#define ROUTE_ADVANCE_NODE(platform) ((platform)->routeCursor += 3)
#define ROUTE_MARK_WAIT       ((u16)-2)
#define ROUTE_MARK_END         ((u16)-1)

void PlatformOnPath_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    u8 zone = gStageData.zone;
    struct TaskNode *t = Tasks_Spawn(PlatformOnPath_TaskFollowRoute, sizeof(PlatformOnPathEntity), 0x2100, 0, PlatformOnPath_OnDestroy);
    PlatformOnPathEntity *platform = TASK_PAYLOAD(t);
    const u16 *path;
    s32 pathNum;
    SpriteInstance *s;

    platform->base.regionX = regionX;
    platform->base.regionY = regionY;
    platform->base.placement = me;
    platform->base.savedPlacementX = me->x;
    platform->base.id = id;
    platform->isMoving = FALSE;

    platform->qPos.x = Q(WORLD_FROM_REGION_TILE(me->x, regionX));
    platform->qPos.y = Q(WORLD_FROM_REGION_TILE(me->y, regionY));

    path = kPlatformPathZoneTable[zone][me->params.rawParams[4]];
    platform->routeCursor = path;
    platform->qGoal.x = Q(path[0]);
    platform->qGoal.y = Q(path[1]);
    platform->qMoveSpeed = path[2];
    platform->waitFrames = 0;
    ROUTE_ADVANCE_NODE(platform);

    s = &platform->s;
    s->x = I(platform->qPos.x);
    s->y = I(platform->qPos.y);

    MARK_PLACEMENT_SPAWNED(me);

    PlatformOnPath_InitSprite(s);
}

void PlatformOnPath_TaskFollowRoute(void)
{
    s32 qWorldX = 0;
    s32 qWorldY = 0;
    PlatformOnPathEntity *platform = TASK_PAYLOAD(gRunningTask);
    s16 qEpsilon = platform->qMoveSpeed << 4;
    SpriteInstance *s;
    s16 i;

    if (platform->isMoving) {
        qWorldX = platform->qPos.x;
        qWorldY = platform->qPos.y;

        if (platform->qPos.x < platform->qGoal.x) {
            platform->qPos.x = platform->qPos.x + qEpsilon;
        } else if (platform->qPos.x > platform->qGoal.x) {
            platform->qPos.x = platform->qPos.x - qEpsilon;
        }

        if (platform->qPos.y < platform->qGoal.y) {
            platform->qPos.y = platform->qPos.y + qEpsilon;
        } else if (platform->qPos.y > platform->qGoal.y) {
            platform->qPos.y = platform->qPos.y - qEpsilon;
        }

        if (ABS(platform->qPos.x - platform->qGoal.x) < qEpsilon) {
            platform->qPos.x = platform->qGoal.x;
        }

        if (ABS(platform->qPos.y - platform->qGoal.y) < qEpsilon) {
            platform->qPos.y = platform->qGoal.y;
        }

        {
            const u16 *node = platform->routeCursor;

            if ((node[0] != ROUTE_MARK_END) && (node[1] != ROUTE_MARK_END) && (platform->qPos.x == platform->qGoal.x)
                && (platform->qPos.y == platform->qGoal.y)) {
                if (node[0] == ROUTE_MARK_WAIT) {
                    if (node[1] <= platform->waitFrames) {
                        platform->waitFrames = 0;
                        ROUTE_ADVANCE_NODE(platform);

                        platform->qGoal.x = Q(platform->routeCursor[0]);
                        platform->qGoal.y = Q(platform->routeCursor[1]);
                        platform->qMoveSpeed = platform->routeCursor[2];

                        ROUTE_ADVANCE_NODE(platform);
                    } else {
                        platform->waitFrames++;
                    }
                } else {
                    platform->qGoal.x = Q(node[0]);
                    platform->qGoal.y = Q(node[1]);
                    platform->qMoveSpeed = platform->routeCursor[2];

                    ROUTE_ADVANCE_NODE(platform);
                }
            }
        }

        qWorldX -= platform->qPos.x;
        qWorldY -= platform->qPos.y;
    }

    s = &platform->s;
    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = PLAYER_FROM_SLOT_A(i);

        if (!EntitiesManager_IsPlayerIntangible(p)) {
            s32 res;

            if ((p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s)) {
                p->qWorldX -= qWorldX;

                qWorldY += (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) ? +Q(2) : -Q(2);

                p->qWorldY -= qWorldY;

                platform->isMoving = TRUE;
            }

            res = Player_CollideSolidSprite(s, I(platform->qPos.x), I(platform->qPos.y), p, 1);
            if (res & 0x10000) {
                p->qWorldY += Q_8_8(res);

                if ((platform->qPos.y != platform->qGoal.y) && (platform->qPos.y > platform->qGoal.y) && (Player_ProbeCrushCeiling(p) < 0)
                    && (EntitiesManager_IsPlayerOutOfLocalPlay(p) == 0)) {
                    PlayerDeath_ApplyDeathState(p);
                }
            } else if (res & 0x20000) {
                p->qWorldY += Q_8_8(res);

                if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                    p->qWorldY -= Q(1);
                } else {
                    p->qWorldY += Q(1);
                }

                p->qSpeedAirY = 0;
            }

            if (res & 0xC0000) {
                p->qWorldX += Q_8_8((s16)res >> 8);
                p->qSpeedAirX = 0;

                if (!(p->moveState & MOVE_FLAG_IN_AIR)) {
                    if ((res & 0x40000) && (p->heldKeys & DPAD_LEFT)) {
                        p->qWorldX -= Q(1);
                        p->qSpeedGround = 0;
                        p->moveState |= MOVE_FLAG_PUSHING;
                    } else if ((res & 0x80000) && (p->heldKeys & DPAD_RIGHT)) {
                        p->qWorldX += Q(1);
                        p->qSpeedGround = 0;
                        p->moveState |= MOVE_FLAG_PUSHING;
                    }
                }
            }
        }
    }

    PlatformOnPath_DisplayOrDestroy();
}

static void PlatformOnPath_InitSprite(SpriteInstance *s)
{
    switch (gStageData.zone) {
        case ZONE_INDEX_2: {
            s->tiles = ANIM_VRAM_RESERVE(ANIMATION_PLATFORM_ON_A_PATH_3);
            s->animId = ANIMATION_PLATFORM_ON_A_PATH_3;
            s->variant = 0;
        } break;

        case ZONE_INDEX_5: {
            s->tiles = ANIM_VRAM_RESERVE(ANIMATION_PLATFORM_ON_A_PATH_6);
            s->animId = ANIMATION_PLATFORM_ON_A_PATH_6;
            s->variant = 0;
        } break;

        default:
            return;
    }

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

void PlatformOnPath_DisplayOrDestroy(void)
{
    PlatformOnPathEntity *platform = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &platform->s;
    EntityPlacement *me = platform->base.placement;
    s16 i;
    s32 screenX, screenY;

    screenX = I(platform->qPos.x) - gCameraState.x;
    s->x = screenX;
    screenY = I(platform->qPos.y) - gCameraState.y;
    s->y = screenY;

    if (!EntitiesManager_IsScreenPosInWideMargin((s16)screenX, (s16)screenY)) {
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            PlayerActor *p = PLAYER_FROM_SLOT_B(i);

            PlayerCollision_DetachFromSprite(s, p);
        }

        MARK_PLACEMENT_PENDING(me, platform->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    } else {
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void PlatformOnPath_OnDestroy(struct TaskNode *t)
{
    PlatformOnPathEntity *platform = TASK_PAYLOAD(t);
    VramHeap_Release(platform->s.tiles);
}
