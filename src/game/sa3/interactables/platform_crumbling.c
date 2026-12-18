#include "global.h"
#include "trig.h"
#include "game/shared/entities_manager.h"
#include "game/interactables/platform_shared.h"
#include "malloc_vram.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/zones.h"

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ s32 qWorldX;
    /* 0x38 */ s32 qWorldY;
    /* 0x3C */ u16 phaseOffset;
    /* 0x3E */ u16 theta;
    /* 0x40 */ u8 sharedKind;
    /* 0x41 */ u8 speedMultiplier; // fallingSpeedMult?
    /* 0x42 */ u8 crumbleTimer;
    /* 0x43 */ u8 isCrumbling;
} PlatformCrumblingEntity;

void PlatformCrumbling_Create(u16 kind, EntityPlacement *me, u16 regionX, u16 regionY, u8 id);
void PlatformCrumbling_TaskSupportRiders(void);
void PlatformCrumbling_OnDestroy(struct TaskNode *);
void PlatformCrumbling_InitSprite(SpriteInstance *s);
void PlatformCrumbling_DisplayOrDestroy(void);

void PlatformCrumbling_Create(u16 kind, EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(PlatformCrumbling_TaskSupportRiders, sizeof(PlatformCrumblingEntity), 0x2100, 0, PlatformCrumbling_OnDestroy);
    PlatformCrumblingEntity *platform = TASK_PAYLOAD(t);
    SpriteInstance *s = &platform->s;
    s16 i;

    platform->base.regionX = regionX;
    platform->base.regionY = regionY;
    platform->base.placement = me;
    platform->base.savedPlacementX = me->x;
    platform->base.id = id;

    // NOTE: This is not initialized as Q()!
    platform->qWorldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    platform->qWorldY = WORLD_FROM_REGION_TILE(me->y, regionY);

    platform->phaseOffset = PlatformShared_ComputePhase(kind, platform->qWorldX, platform->qWorldY, me);
    platform->theta = 0;
    platform->sharedKind = kind;

    for (i = 0; i < 6; i++) {
        if (BIT_EXTRACT(me->params.rawParams[4], i))
            break;
    }

    platform->speedMultiplier = i + 1;
    platform->crumbleTimer = 0;
    platform->isCrumbling = 0;

    // NOTE: platform->qWorldX/Y are not Q() values right now, but get set to that later!
    s->x = platform->qWorldX;
    s->y = platform->qWorldY;

    MARK_PLACEMENT_SPAWNED(me);

    PlatformCrumbling_InitSprite(s);
}

void PlatformCrumbling_TaskSupportRiders(void)
{
    bool32 hasRider = FALSE;
    PlatformCrumblingEntity *platform = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &platform->s;
    EntityPlacement *me = platform->base.placement;
    s32 qWorldX, qWorldY;
    s32 qLeft, qTop;
    s32 qRelMiddleX, qRelMiddleY;
    s32 qMiddleX, qMiddleY;
    s32 qRight, qBottom;
    s32 qPlatformX, qPlatformY;
    s16 i;

    qWorldX = Q(WORLD_FROM_REGION_TILE(platform->base.savedPlacementX, platform->base.regionX));
    qWorldY = Q(WORLD_FROM_REGION_TILE(me->y, platform->base.regionY));

    if (platform->speedMultiplier != 0) {
        u32 theta = (gStageData.timer * platform->speedMultiplier);
        platform->theta = TRIG_WRAP_ANGLE(theta + platform->phaseOffset);
    } else {
        u32 theta = gStageData.timer;
        theta += (platform->phaseOffset / 4);
        platform->theta = (theta % 256u) * 4;
    }

    qTop = qWorldY + Q(me->params.signedParams[1] * TILE_WIDTH);
    qRelMiddleY = Q(me->params.rawParams[3] * (TILE_WIDTH / 2));
    qLeft = qWorldX + Q(me->params.signedParams[0] * TILE_WIDTH);
    qRelMiddleX = Q(me->params.rawParams[2] * (TILE_WIDTH / 2));
    qMiddleX = qLeft + qRelMiddleX;
    qMiddleY = qTop + qRelMiddleY;

    // TODO: This might be bugged on the first call, due to qWorldX/Y
    //       not being set to fixed-point / Q() values?
    qPlatformX = platform->qWorldX;
    qPlatformY = platform->qWorldY;

    platform->qWorldX = qMiddleX + ((qRelMiddleX * SIN(platform->theta)) >> 14);
    platform->qWorldY = qMiddleY + ((qRelMiddleY * SIN(platform->theta)) >> 14);

    qPlatformX -= platform->qWorldX;
    qPlatformY -= platform->qWorldY;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = PLAYER_FROM_SLOT_A(i);

        if (!EntitiesManager_IsPlayerIntangible(p)) {
            if ((p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s)) {
                p->qWorldX -= qPlatformX;
                p->qWorldY += Q(4) - qPlatformY;
                hasRider = TRUE;
            }

            if (!platform->isCrumbling) {
                u32 res = Player_CollideSolidSprite(s, I(platform->qWorldX), I(platform->qWorldY), p, 0);
                if (res & 0x10000) {
                    p->qWorldY += Q_8_8(res);
                }
            } else if ((p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s)) {
                PlayerCollision_DetachFromSprite(s, p);
            }
        }
    }

    if (hasRider || platform->isCrumbling != 0) {
        if (platform->crumbleTimer < 64) {
            platform->crumbleTimer++;
        }
        if (platform->crumbleTimer > 48) {
            platform->isCrumbling = TRUE;
        }
    } else {
        if (platform->crumbleTimer > 0) {
            platform->crumbleTimer--;
        }
    }

    PlatformCrumbling_DisplayOrDestroy();
}

void PlatformCrumbling_InitSprite(SpriteInstance *s)
{
    switch (gStageData.zone) {
        case ZONE_INDEX_0: {
            s->tiles = ANIM_VRAM_RESERVE(ANIMATION_PLATFORM_CRUMBLING_1);
            s->animId = ANIMATION_PLATFORM_CRUMBLING_1;
            s->variant = 0;
        } break;
        case ZONE_INDEX_1: {
            s->tiles = ANIM_VRAM_RESERVE(ANIMATION_PLATFORM_CRUMBLING_2);
            s->animId = ANIMATION_PLATFORM_CRUMBLING_2;
            s->variant = 0;
        } break;
        case ZONE_INDEX_2: {
            s->tiles = ANIM_VRAM_RESERVE(ANIMATION_PLATFORM_CRUMBLING_3);
            s->animId = ANIMATION_PLATFORM_CRUMBLING_3;
            s->variant = 0;
        } break;
        case ZONE_INDEX_3: {
            s->tiles = ANIM_VRAM_RESERVE(ANIMATION_PLATFORM_CRUMBLING_4);
            s->animId = ANIMATION_PLATFORM_CRUMBLING_4;
            s->variant = 0;
        } break;
        case ZONE_INDEX_4: {
#ifdef APPLY_ORIGINAL_BUGFIXES
            s->tiles = ANIM_VRAM_RESERVE(ANIMATION_PLATFORM_CRUMBLING_5);
#else
            s->tiles = VramHeap_Acquire(ANIMATION_PLATFORM_CRUMBLING_5);
#endif
            s->animId = ANIMATION_PLATFORM_CRUMBLING_5;
            s->variant = 0;
        } break;
        case ZONE_INDEX_5: {
            s->tiles = ANIM_VRAM_RESERVE(ANIMATION_PLATFORM_CRUMBLING_6);
            s->animId = ANIMATION_PLATFORM_CRUMBLING_6;
            s->variant = 0;
        } break;
        case ZONE_INDEX_6: {
            s->tiles = ANIM_VRAM_RESERVE(ANIMATION_PLATFORM_CRUMBLING_7);
            s->animId = ANIMATION_PLATFORM_CRUMBLING_7;
            s->variant = 0;
        } break;

        default: {
            return;
        }
    }

    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
    SpriteAnim_Step(s);
}

void PlatformCrumbling_DisplayOrDestroy(void)
{
    PlatformCrumblingEntity *platform = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &platform->s;
    EntityPlacement *me = platform->base.placement;

    s16 worldX, worldY;
    s16 i;
    s16 variant;

    worldX = WORLD_FROM_REGION_TILE(platform->base.savedPlacementX, platform->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, platform->base.regionY);
    s->x = I(platform->qWorldX) - gCameraState.x;
    s->y = I(platform->qWorldY) - gCameraState.y;

    if (!EntitiesManager_IsWorldOrScreenPtActive(worldX, worldY, s->x, s->y)) {
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            PlayerActor *p = PLAYER_FROM_SLOT_B(i);

            PlayerCollision_DetachFromSprite(s, p);
        }

        MARK_PLACEMENT_PENDING(me, platform->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    }

    variant = platform->crumbleTimer >> 2;

    if (variant < 4) {
        variant = 0;
    } else {
        variant -= 4;
    }

    if (variant < 12) {
        s->variant = variant;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void PlatformCrumbling_CreateKind0(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    PlatformCrumbling_Create(0, me, regionX, regionY, id);
}

void PlatformCrumbling_CreateKind3(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    PlatformCrumbling_Create(3, me, regionX, regionY, id);
}

void PlatformCrumbling_OnDestroy(struct TaskNode *t)
{
    PlatformCrumblingEntity *platform = TASK_PAYLOAD(t);
    VramHeap_Release(platform->s.tiles);
}