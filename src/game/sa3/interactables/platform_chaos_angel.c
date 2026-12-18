#include "global.h"
#include "task.h"
#include "malloc_vram.h"
#include "game/shared/entities_manager.h"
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
    /* 0x34 */ s16 worldX;
    /* 0x36 */ s16 worldY;
    /* 0x38 */ s32 qWorldX;
    /* 0x3C */ s32 qWorldY;
    /* 0x40 */ s16 qFallSpeed;
    /* 0x42 */ u8 shakeStep;
    /* 0x43 */ u8 shakeAmplitude;
} PlatformChaosAngelEntity; /* size: 0x44 */

void PlatformChaosAngel_TaskShakeFall(void);
void PlatformChaosAngel_DisplayOrDestroy(void);
void PlatformChaosAngel_OnDestroy(struct TaskNode *);
static void PlatformChaosAngel_InitSprite(SpriteInstance *s);

// TODO: Is this s8[] ?
const s8 kPlatformChaosAngelShakeOffsets[8][2] = {
    { 0, 0 }, { 2, 1 }, { -1, 2 }, { -3, -2 }, { 1, 1 }, { 3, 0 }, { 2, -3 }, { -1, -1 },
};

void PlatformChaosAngel_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(PlatformChaosAngel_TaskShakeFall, sizeof(PlatformChaosAngelEntity), 0x2100, 0, PlatformChaosAngel_OnDestroy);
    PlatformChaosAngelEntity *platform = TASK_PAYLOAD(t);
    SpriteInstance *s;

    platform->base.regionX = regionX;
    platform->base.regionY = regionY;
    platform->base.placement = me;
    platform->base.savedPlacementX = me->x;
    platform->base.id = id;

    platform->worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    platform->worldY = WORLD_FROM_REGION_TILE(me->y, regionY);

    platform->qWorldX = Q(platform->worldX);
    platform->qWorldY = Q(platform->worldY);

    platform->qFallSpeed = 0;
    platform->shakeStep = 0;
    platform->shakeAmplitude = 1;

    s = &platform->s;
    s->x = platform->worldX - gCameraState.x;
    s->y = platform->worldY - gCameraState.y;

    MARK_PLACEMENT_SPAWNED(me);

    PlatformChaosAngel_InitSprite(s);
}

void PlatformChaosAngel_TaskShakeFall(void)
{
    PlatformChaosAngelEntity *platform;
    SpriteInstance *s;
    s16 qDeltaY;
    s16 i;

    platform = TASK_PAYLOAD(gRunningTask);
    s = &platform->s;
    qDeltaY = 0;

    if ((gStageData.stageState != STAGE_STATE_FROZEN) && (platform->shakeStep & 0x10)) {
        s32 u4316;
        s32 shakeDirX;
        s16 qShakeX;
        s16 qShakeY;
        EntityPlacement *me = platform->base.placement;
        u8 shakeIndex = (platform->shakeStep & 0x7);

        platform->shakeStep = ((platform->shakeStep + 1) & 0xF) | 0x10;

        if ((platform->shakeStep & 0xF) == 0) {
            platform->shakeAmplitude += 6;
        }

        if (platform->shakeAmplitude > 32) {
            platform->shakeAmplitude = 32;
        }

        platform->qFallSpeed += platform->shakeAmplitude / 4;

        shakeDirX = kPlatformChaosAngelShakeOffsets[shakeIndex][0];
        u4316 = (platform->shakeAmplitude * 16);
        qShakeX = (shakeDirX * u4316);
        qShakeY = (kPlatformChaosAngelShakeOffsets[shakeIndex][1] * u4316);

        qDeltaY += (qShakeY + platform->qFallSpeed);

        platform->qWorldX = (Q(platform->worldX) + qShakeX);
        platform->qWorldY += qDeltaY;
    }

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = (i == 0) ? &gPlayers[gStageData.playerIndex] : &gPlayers[p->identityBits.partnerIndex];
        s32 res;

        if (!EntitiesManager_IsPlayerIntangible(p)) {
            if ((p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s)) {
                s32 res = Player_ProbeTerrainRaw(3, p, NULL, NULL);
                if (res > 0) {
                    s32 q4 = Q(4);
                    p->qWorldY = p->qWorldY + q4 + qDeltaY;
                } else {
                    p->qWorldY += Q(res);
                }
            }

            res = Player_CollideSolidSprite(s, I(platform->qWorldX), I(platform->qWorldY), p, 0);
            if (res & 0x10000) {
                p->qWorldY += (s16)Q(res);
                p->qSpeedAirY = 0;
                platform->shakeStep |= 0x10;
            }
        }
    }

    PlatformChaosAngel_DisplayOrDestroy();
}

void PlatformChaosAngel_DisplayOrDestroy(void)
{
    PlatformChaosAngelEntity *platform = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = platform->base.placement;
    SpriteInstance *s;
    s16 worldX, worldY;
    s16 i;

    worldX = I(platform->qWorldX);
    worldY = I(platform->qWorldY);

    s = &platform->s;

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            PlayerActor *p = PLAYER_FROM_SLOT_B(i);

            PlayerCollision_DetachFromSprite(s, p);
        }

        me->x = platform->base.savedPlacementX;
        Tasks_Kill(gRunningTask);
        return;
    } else {
        s->x = worldX - gCameraState.x;
        s->y = worldY - gCameraState.y;
        SpriteAnim_Step(s);

        if (EntitiesManager_IsScreenPosInNarrowMargin(s->x, s->y) == TRUE) {
            SpriteDraw_Emit(s);
        }
    }
}

void PlatformChaosAngel_OnDestroy(struct TaskNode *t)
{
    PlatformChaosAngelEntity *platform = TASK_PAYLOAD(t);
    VramHeap_Release(platform->s.tiles);
}

static void PlatformChaosAngel_InitSprite(SpriteInstance *s)
{
    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_FALL_PLATFORM_CA);
    s->animId = ANIMATION_FALL_PLATFORM_CA;
    s->variant = 0;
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
