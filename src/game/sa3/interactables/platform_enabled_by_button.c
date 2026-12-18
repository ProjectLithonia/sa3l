#include "global.h"
#include "core.h"
#include "trig.h"
#include "sprite.h"
#include "malloc_vram.h"
#include "game/shared/entities_manager.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/sa3/stage/stage.h"
#include "game/interactables/platform_shared.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"
#include "constants/zones.h"

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ s32 qWorldX;
    /* 0x38 */ s32 qWorldY;
    /* 0x3C */ u16 phaseOffset;
    /* 0x3E */ u16 theta;
    /* 0x40 */ u8 sinkStep;
    /* 0x41 */ u8 sharedKind;
    /* 0x42 */ u8 enableBit;
    /* 0x43 */ bool8 isActive;
} ButtonPlatformEntity;

static void ButtonPlatform_TaskFollowSwitch(void);
static void ButtonPlatform_InitSprite(u8 UNUSED timerId, SpriteInstance *s);
static void ButtonPlatform_UpdateAndDisplay(void);
static void ButtonPlatform_OnDestroy(struct TaskNode *t);

extern const u16 kButtonPlatformZoneTileLoads[COURSE_ZONE_COUNT][3];

static void ButtonPlatform_Create(u16 sharedKind, EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(ButtonPlatform_TaskFollowSwitch, sizeof(ButtonPlatformEntity), 0x2100, 0, ButtonPlatform_OnDestroy);
    ButtonPlatformEntity *platform = TASK_PAYLOAD(t);
    SpriteInstance *s = &platform->s;
    s32 worldX, worldY;
    s16 i;

    platform->base.regionX = regionX;
    platform->base.regionY = regionY;
    platform->base.placement = me;
    platform->base.savedPlacementX = me->x;
    platform->base.id = id;

#ifndef APPLY_ORIGINAL_BUGFIXES
    // NOTE/BUG?: qWorldX/Y set to integer value, but ButtonPlatform_TaskFollowSwitch
    //            and other procs apply I(...) to them.
    platform->qWorldX = worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    platform->qWorldY = worldY = WORLD_FROM_REGION_TILE(me->y, regionY);
    platform->phaseOffset = PlatformShared_ComputePhase(sharedKind, worldX, worldY, me);
#else
    worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, regionY);
    platform->qWorldX = Q(worldX);
    platform->qWorldY = Q(worldY);
    platform->phaseOffset = PlatformShared_ComputePhase(sharedKind, worldX, worldY, me);
#endif

    platform->theta = 0;
    platform->sinkStep = 0;
    platform->sharedKind = sharedKind;

    // NOTE: If STAGE_TIMER_SLOTS was changed to be > 8, the logic would have to change here.
    for (i = 0; i < STAGE_TIMER_SLOTS; i++) {
        if (BIT_EXTRACT(me->params.rawParams[4], i)) {
            break;
        }
    }

    platform->enableBit = i;

    if (BIT_EXTRACT(gStageData.platformSlotMask, platform->enableBit)) {
        platform->isActive = TRUE;
    } else {
        platform->isActive = FALSE;
    }

#ifndef APPLY_ORIGINAL_BUGFIXES
    // NOTE: Once again the game sets the SpriteInstance pos to a world- instead of a screen pos on init.
    s->x = platform->qWorldX;
    s->y = platform->qWorldY;
#else
    s->x = worldX - gCameraState.x;
    s->y = worldY - gCameraState.y;
#endif

    MARK_PLACEMENT_SPAWNED(me);

    ButtonPlatform_InitSprite(platform->enableBit, s);
}

static void ButtonPlatform_TaskFollowSwitch(void)
{
    ButtonPlatformEntity *platform = TASK_PAYLOAD(gRunningTask);
    s16 riderState = 0;
    SpriteInstance *s = &platform->s;
    EntityPlacement *me = platform->base.placement;
    s16 i;
    s32 qWorldX, qWorldY;
    s32 dx, dy;
    s32 qPathTop, qPathBottom;
    s32 qPathLeft, qPathRight;
    s32 qPathHalfWidth, qPathHalfHeight;
    s32 qPathMiddleX, qPathMiddleY;

    if (platform->isActive == TRUE) {
        qWorldX = Q(WORLD_FROM_REGION_TILE(platform->base.savedPlacementX, platform->base.regionX));
        qWorldY = Q(WORLD_FROM_REGION_TILE(me->y, platform->base.regionY));

        platform->theta = ((gStageData.timer + (platform->phaseOffset >> 2)) & 0xFF) << 2;

        qPathTop = qWorldY + Q(me->params.signedParams[1] * TILE_WIDTH);
        qPathHalfHeight = Q(me->params.rawParams[3] * (TILE_WIDTH / 2));
        qPathLeft = qWorldX + Q(me->params.signedParams[0] * TILE_WIDTH);
        qPathHalfWidth = Q(me->params.rawParams[2] * (TILE_WIDTH / 2));
        qPathMiddleX = qPathLeft + qPathHalfWidth;
        qPathMiddleY = qPathTop + qPathHalfHeight;

        {
            dx = platform->qWorldX;
            dy = platform->qWorldY;

            platform->qWorldX = qPathMiddleX + ((SIN(platform->theta) * qPathHalfWidth) >> 14);
            platform->qWorldY = qPathMiddleY + ((SIN(platform->theta) * qPathHalfHeight) >> 14);

            dx = dx - platform->qWorldX;
            dy = dy - platform->qWorldY;
        }

        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            PlayerActor *p = PLAYER_FROM_SLOT_A(i);
            u32 res;

            if (!EntitiesManager_IsPlayerIntangible(p)) {
                if ((p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s)) {
                    p->qWorldX -= dx;
                    p->qWorldY -= dy - Q(4);

                    riderState = +1;
                } else if (riderState == 0) {
                    riderState = -1;
                }

                // NOTE/BUG?: I(...) on integer values
                res = Player_CollideSolidSprite(s, I(platform->qWorldX), I(platform->qWorldY), p, 0);

                if (res & 0x10000) {
                    p->qWorldY += Q_8_8(res);
                }
            }
        }

        if (riderState != 0) {
            if ((riderState == +1) && (platform->sinkStep < 16)) {
                platform->sinkStep++;
            } else if ((riderState == -1) && (platform->sinkStep > 0)) {
                platform->sinkStep--;
            }
        }

        platform->qWorldY += (SIN(platform->sinkStep * 16) >> 5);
    }

    ButtonPlatform_UpdateAndDisplay();
}

static void ButtonPlatform_InitSprite(u8 UNUSED timerId, SpriteInstance *s)
{
    u32 infoIndex;

    u16 tileInfo[COURSE_ZONE_COUNT][3];
    memcpy(tileInfo, kButtonPlatformZoneTileLoads, sizeof(tileInfo));

    if (gStageData.act == ACT_SLOT_BONUS_ENEMIES) {
        infoIndex = 0;
    } else {
        infoIndex = gStageData.zone;
    }

    s->tiles = VramHeap_Acquire(TILELOAD2_RAW_COUNT(tileInfo[infoIndex]));
    s->animId = TILELOAD2_RAW_ANIM(tileInfo[infoIndex]);
    s->variant = TILELOAD2_RAW_VARIANT(tileInfo[infoIndex]);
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

static void ButtonPlatform_UpdateAndDisplay(void)
{
    ButtonPlatformEntity *platform = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &platform->s;
    EntityPlacement *me = platform->base.placement;
    PlayerActor *p;
    s32 qWorldX, qWorldY; // BUG: uninitialized, copy-paste error?
    s16 i, j;

#ifndef APPLY_ORIGINAL_BUGFIXES
    s16 spawnX, spawnY;
    spawnX = WORLD_FROM_REGION_TILE(platform->base.savedPlacementX, platform->base.regionX);
    spawnY = WORLD_FROM_REGION_TILE(me->y, platform->base.regionY);
#else
    s32 spawnX, spawnY;
    spawnX = WORLD_FROM_REGION_TILE(platform->base.savedPlacementX, platform->base.regionX);
    spawnY = WORLD_FROM_REGION_TILE(me->y, platform->base.regionY);

    // BUG: These are uninitialized usually
    qWorldX = Q(spawnX);
    qWorldY = Q(spawnY);
#endif

    s->x = I(platform->qWorldX) - gCameraState.x;
    s->y = I(platform->qWorldY) - gCameraState.y;

    if (!EntitiesManager_IsWorldOrScreenPtActive(spawnX, spawnY, s->x, s->y)) {
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            p = PLAYER_FROM_SLOT_B(i);

            PlayerCollision_DetachFromSprite(s, p);
        }

        MARK_PLACEMENT_PENDING(me, platform->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    }

    if (BIT_EXTRACT(gStageData.platformSlotMask, platform->enableBit)) {
        s32 qPathTop, qPathBottom;
        s32 qPathLeft, qPathRight;
        s32 qPathHalfWidth, qPathHalfHeight;
        s32 qPathMiddleX, qPathMiddleY;

        if (!platform->isActive) {
            s->variant = 1;
            platform->isActive = TRUE;

            platform->theta = ((gStageData.timer + (platform->phaseOffset >> 2)) & 0xFF) << 2;

            qPathTop = qWorldY + Q(me->params.signedParams[1] * TILE_WIDTH);
            qPathHalfHeight = Q(me->params.rawParams[3] * (TILE_WIDTH / 2));
            qPathLeft = qWorldX + Q(me->params.signedParams[0] * TILE_WIDTH);
            qPathHalfWidth = Q(me->params.rawParams[2] * (TILE_WIDTH / 2));
            qPathMiddleX = qPathLeft + qPathHalfWidth;
            qPathMiddleY = qPathTop + qPathHalfHeight;

            platform->qWorldX = qPathMiddleX + ((SIN(platform->theta) * qPathHalfWidth) >> 14);
            platform->qWorldY = qPathMiddleY + ((SIN(platform->theta) * qPathHalfHeight) >> 14);

            s->x = I(platform->qWorldX) - gCameraState.x;
            s->y = I(platform->qWorldY) - gCameraState.y;
        } else if ((gStageData.platformCountdowns[platform->enableBit] < DURATION_FRAMES(0, 2))) {
            if (s->variant != 2) {
                s->variant = 2;
            }
        } else if (s->variant == 2) {
            s->variant = 0;
        }
    } else if (platform->isActive == TRUE) {
        platform->isActive = FALSE;

        for (j = 0; j < SOLO_TEAM_SIZE; j++) {
            p = PLAYER_FROM_SLOT_A(j);
            PlayerCollision_DetachFromSprite(s, p);
        }
    }

    if (platform->isActive != FALSE) {
        u16 cmdRes = SpriteAnim_Step(s);

        if ((cmdRes == ANIM_STEP_FINISHED) && (s->variant == 1)) {
            s->variant = 0;
        }

        SpriteDraw_Emit(s);
    }
}

void ButtonPlatform_CreateKind0(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { ButtonPlatform_Create(0, me, regionX, regionY, id); }

void ButtonPlatform_CreateKind3(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { ButtonPlatform_Create(3, me, regionX, regionY, id); }

static void ButtonPlatform_OnDestroy(struct TaskNode *t)
{
    ButtonPlatformEntity *platform = TASK_PAYLOAD(t);
    VramHeap_Release(platform->s.tiles);
}
