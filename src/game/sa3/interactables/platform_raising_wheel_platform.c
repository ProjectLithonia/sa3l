#include "global.h"
#include "malloc_vram.h"
#include "sprite.h"
#include "task.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ u8 wheelIndex;
    /* 0x36 */ s16 worldX;
    /* 0x38 */ s16 worldY;
    /* 0x3C */ s32 qPosX;
    /* 0x40 */ s32 qPosY;
} RaisingWheelPlatformEntity; /* size: 0x44 */

void RaisingWheelPlatform_TaskFollowWheel(void);
void RaisingWheelPlatform_DisplayOrDestroy(void);
void RaisingWheelPlatform_InitSprite(SpriteInstance *s);
void RaisingWheelPlatform_OnDestroy(struct TaskNode *);

void RaisingWheelPlatform_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(RaisingWheelPlatform_TaskFollowWheel, sizeof(RaisingWheelPlatformEntity), 0x2100, 0,
                                RaisingWheelPlatform_OnDestroy);
    RaisingWheelPlatformEntity *platform = TASK_PAYLOAD(t);
    SpriteInstance *s = &platform->s;
    s16 worldX, worldY;
    s16 i;

    platform->base.regionX = regionX;
    platform->base.regionY = regionY;
    platform->base.placement = me;
    platform->base.savedPlacementX = me->x;
    platform->base.id = id;

    i = FIRST_SET_BIT(me->params.rawParams[4], 8);

    platform->wheelIndex = i;

    // TODO: It's confusing that qWorldX32|Y32 aren't explicitly converted
    //       to a Q-value, but are treated as such in all others functions.
    platform->worldX = worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    platform->qPosX = worldX;
    platform->worldY = worldY = WORLD_FROM_REGION_TILE(me->y, regionY);
    platform->qPosY = worldY;

    s->x = platform->qPosX - gCameraState.x;
    s->y = platform->qPosY - gCameraState.y;

    MARK_PLACEMENT_SPAWNED(me);

    RaisingWheelPlatform_InitSprite(s);
}

void RaisingWheelPlatform_TaskFollowWheel(void)
{
    RaisingWheelPlatformEntity *platform = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &platform->s;
    EntityPlacement *me = platform->base.placement;
    s32 qWorldX, qWorldY;
    s32 qWorldX32, qWorldY32;
    s32 qLeft, qTop;
    s16 i;

    qWorldX = Q(platform->worldX);
    qWorldY = Q(platform->worldY);

    qTop = Q(me->params.signedParams[1] * TILE_WIDTH);
    qLeft = Q(me->params.signedParams[0] * TILE_WIDTH);

    qWorldX32 = platform->qPosX;
    qWorldY32 = platform->qPosY;

    qLeft = (qLeft * gStageData.wheelPlatformLevels[platform->wheelIndex]) >> 10;
    qLeft += qWorldX;
    platform->qPosX = qLeft;

    qTop = (qTop * gStageData.wheelPlatformLevels[platform->wheelIndex]) >> 10;
    qTop += qWorldY;
    platform->qPosY = qTop;

    qWorldX32 -= qLeft;
    qWorldY32 -= qTop;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p;

        if (i == 0) {
            p = &gPlayers[gStageData.playerIndex];
        } else {
            p = &gPlayers[p->identityBits.partnerIndex];
        }

        if (((p->identityBits.inputSource == 1) || (p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 4)) && !EntitiesManager_IsPlayerIntangible(p)) {
            s32 res;

            if ((p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s)) {
                p->qWorldX -= qWorldX32;
                p->qWorldY -= (qWorldY32 - Q(4));

                res = Player_ProbeTerrainRaw(3, p, NULL, NULL);
                if (res <= -6) {
                    p->qWorldY += Q(res);
                }

                Player_AirCollideTerrain(p);
            }

            res = Player_CollideSolidSprite(s, I(platform->qPosX), I(platform->qPosY), p, 0);

            if (res & 0x10000) {
                s16 res16 = Q(res);
                p->qWorldY += res16;
            }

            Player_ProbeTerrainRaw(3, p, 0, 0);
        }
    }

    RaisingWheelPlatform_DisplayOrDestroy();
}

void RaisingWheelPlatform_DisplayOrDestroy(void)
{
    RaisingWheelPlatformEntity *platform = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &platform->s;
    EntityPlacement *me = platform->base.placement;
    PlayerActor *p;
    s16 worldX, worldY;
    s16 i;

    worldX = I(platform->qPosX);
    worldY = I(platform->qPosY);

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY) && !EntitiesManager_IsWorldPosInRange(platform->worldX, platform->worldY)) {
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            p = PLAYER_FROM_SLOT_B(i);

            PlayerCollision_DetachFromSprite(s, p);
        }

        me->x = platform->base.savedPlacementX;
        Tasks_Kill(gRunningTask);
        return;
    } else {
        s->x = worldX - gCameraState.x;
        s->y = worldY - gCameraState.y;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void RaisingWheelPlatform_OnDestroy(struct TaskNode *t)
{
    RaisingWheelPlatformEntity *platform = TASK_PAYLOAD(t);

    VramHeap_Release(platform->s.tiles);
}

void RaisingWheelPlatform_InitSprite(SpriteInstance *s)
{
    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_PLATFORM_RAISING_WHEEL_PLATFORM);
    s->animId = ANIMATION_PLATFORM_RAISING_WHEEL;
    s->variant = 2;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(28);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 2);
    SpriteAnim_Step(s);
}