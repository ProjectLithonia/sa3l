#include "global.h"
#include "malloc_vram.h"
#include "sprite.h"
#include "task.h"
#include "game/game_over.h"
#include "game/shared/entities_manager.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ u8 pad34[0x8];
    /* 0x3C */ s16 worldX;
    /* 0x3E */ s16 worldY;
    /* 0x40 */ s16 maxSpinPower;
    /* 0x40 */ s16 spinPower;
    /* 0x44 */ u8 wheelIndex;
    /* 0x45 */ u8 isCharged;
} RaisingWheelEntity; /* size: 0x48 */

void RaisingWheel_TaskSpinUp(void);
void RaisingWheel_OnDestroy(struct TaskNode *t);
void RaisingWheel_DisplayOrDestroy(void);
static void RaisingWheel_InitSprite(SpriteInstance *s);

void RaisingWheel_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(RaisingWheel_TaskSpinUp, sizeof(RaisingWheelEntity), 0x2100, 0, RaisingWheel_OnDestroy);
    RaisingWheelEntity *wheel = TASK_PAYLOAD(t);
    SpriteInstance *s = &wheel->s;
    s16 i;

    wheel->base.regionX = regionX;
    wheel->base.regionY = regionY;
    wheel->base.placement = me;
    wheel->base.savedPlacementX = me->x;
    wheel->base.id = id;

    i = FIRST_SET_BIT(me->params.rawParams[4], 8);

    wheel->wheelIndex = i;
    wheel->maxSpinPower = (me->params.signedParams[0] * TILE_WIDTH);
    wheel->spinPower = 0;
    wheel->worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    wheel->worldY = WORLD_FROM_REGION_TILE(me->y, regionY);
    wheel->isCharged = 0;

    s->x = wheel->worldX - gCameraState.x;
    s->y = wheel->worldY - gCameraState.y;

    MARK_PLACEMENT_SPAWNED(me);

    RaisingWheel_InitSprite(s);
}

void RaisingWheel_TaskSpinUp(void)
{
    RaisingWheelEntity *wheel = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &wheel->s;
    PlayerActor *p;
    s16 worldX, worldY;

    worldX = wheel->worldX;
    worldY = wheel->worldY;

    p = &gPlayers[gStageData.playerIndex];

    if (!EntitiesManager_IsPlayerIntangible(p)) {
        u32 mask = Player_CollideSolidSprite(s, worldX, worldY, p, 0);
        s16 qDX, qDY;

        if (mask) {
            if (!(mask & 0x10000) && (mask & 0xC0000)) {
                p->qSpeedAirX = 0;
                p->qSpeedGround = 0;

                qDX = mask & 0xFF00;
                p->qWorldX += qDX;

                if ((mask & 0x40000) && (p->heldKeys & DPAD_LEFT)) {
                    p->qWorldX -= Q(1.0);
                    p->moveState |= MOVE_FLAG_PUSHING;
                } else if ((mask & 0x80000) && (p->heldKeys & DPAD_RIGHT)) {
                    p->qWorldX += Q(1.0);
                    p->moveState |= MOVE_FLAG_PUSHING;
                }
            } else {
                qDY = (mask & 0x00FF) << 8;
                p->qWorldY += qDY;
            }
        }

        if (Player_HitboxOverlapsSprite(s, worldX, worldY, 1, p, 0)) {
            if ((p->identityBits.animState == PAS_SPIN_DASH) || (p->identityBits.animState == PAS_AMY_SPIN_DASH)) {
                if ((p->newKeys & gStageData.padLayout.keyJump) || (wheel->isCharged == 0)) {
                    wheel->spinPower = wheel->maxSpinPower;
                    wheel->isCharged = 1;
                    gStageData.wheelDrainSpeeds[wheel->wheelIndex] = 0;
                }
            } else {
                wheel->isCharged = 0;
            }
        } else {
            s->playbackRate = 0;
        }
    }
    gStageData.wheelRaiseLevels[wheel->wheelIndex] += wheel->spinPower >> 4;

    if (wheel->spinPower != 0) {
        wheel->spinPower -= 2;
        StageAudio_PlaySongOrContinue(588);
    }

    if (wheel->spinPower < 0) {
        wheel->spinPower = 0;
    }

    {
        s16 speed = (wheel->spinPower >> 2);
        s->playbackRate = (speed > SPRITE_PLAYBACK_RATE(2.0)) ? SPRITE_PLAYBACK_RATE(2.0) : speed;
    }

    RaisingWheel_DisplayOrDestroy();
}

void RaisingWheel_DisplayOrDestroy(void)
{
    RaisingWheelEntity *wheel = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &wheel->s;
    EntityPlacement *me = wheel->base.placement;
    s16 worldX, worldY;
    s16 i;

    worldX = wheel->worldX;
    worldY = wheel->worldY;

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            PlayerActor *p = PLAYER_FROM_SLOT_B(i);

            PlayerCollision_DetachFromSprite(s, p);
        }

        MARK_PLACEMENT_PENDING(me, wheel->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    } else {
        s->x = worldX - gCameraState.x;
        s->y = worldY - gCameraState.y;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void RaisingWheel_OnDestroy(struct TaskNode *t)
{
    RaisingWheelEntity *wheel = TASK_PAYLOAD(t);
    VramHeap_Release(wheel->s.tiles);
}

static void RaisingWheel_InitSprite(SpriteInstance *s)
{
    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_PLATFORM_RAISING_WHEEL);
    s->animId = ANIMATION_PLATFORM_RAISING_WHEEL;
    s->variant = 1;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(0.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);

    SpriteAnim_Step(s);
}
