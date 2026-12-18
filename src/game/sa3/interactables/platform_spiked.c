#include "global.h"
#include "malloc_vram.h"
#include "game/shared/entities_manager.h"
#include "task.h"
#include "trig.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/sa3/stage/stage.h"
#include "game/interactables/platform_shared.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ s32 qWorldX;
    /* 0x10 */ s32 qWorldY;
    /* 0x14 */ u16 theta;
    /* 0x16 */ u16 phase;
    /* 0x18 */ u8 speedMultiplier;
    /* 0x1C */ s32 qPathTop;
    /* 0x20 */ s32 qPathHalfHeight;
    /* 0x24 */ s32 qPathLeft;
    /* 0x28 */ s32 qPathHalfWidth;
    /* 0x2C */ s32 qPathMiddleX;
    /* 0x30 */ s32 qPathMiddleY;

    /* 0x34 */ s16 spawnWorldX;
    /* 0x36 */ s16 spawnWorldY;
    /* 0x38 */ PlayerActor *riders[SOLO_TEAM_SIZE];
    /* 0x40 */ SpriteInstance s;
    /* 0x68 */ u8 pad68[0x10];
} PlatformSpikedEntity; /* size: 0x78 */

void PlatformSpiked_TaskMove(void);
void PlatformSpiked_Display(PlatformSpikedEntity *);
void PlatformSpiked_OnDestroy(struct TaskNode *);

void PlatformSpiked_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(PlatformSpiked_TaskMove, sizeof(PlatformSpikedEntity), 0x2100, 0, PlatformSpiked_OnDestroy);
    PlatformSpikedEntity *platform = TASK_PAYLOAD(t);
    SpriteInstance *s;
    s32 worldX, worldY;
    u8 i;

    platform->base.regionX = regionX;
    platform->base.regionY = regionY;
    platform->base.placement = me;
    platform->base.meXAlt = me->x;
    platform->base.idAlt = id;

    // NOTE:
    //   platform->qWorldX/Y not yet fixed-point value here
    worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    platform->qWorldX = worldX;
    worldY = WORLD_FROM_REGION_TILE(me->y, regionY);
    platform->qWorldY = worldY;

    platform->spawnWorldX = worldX;
    platform->spawnWorldY = worldY;

    platform->qPathTop = Q(worldY + me->params.signedParams[1] * TILE_WIDTH);
    platform->qPathHalfHeight = Q(me->params.rawParams[3] * (TILE_WIDTH / 2));
    platform->qPathLeft = Q(worldX + me->params.signedParams[0] * TILE_WIDTH);
    platform->qPathHalfWidth = Q(me->params.rawParams[2] * (TILE_WIDTH / 2));

    platform->qPathMiddleX = platform->qPathLeft + platform->qPathHalfWidth;
    platform->qPathMiddleY = platform->qPathTop + platform->qPathHalfHeight;

    platform->riders[0] = &gPlayers[gStageData.playerIndex];
    platform->riders[1] = &gPlayers[platform->riders[0]->identityBits.partnerIndex];

    platform->phase = PlatformShared_ComputePhase(0, worldX, worldY, me);
    platform->theta = 0;

    // NOTE: Only now platform->qWorldX/Y is fixed-point value
    platform->qWorldX = Q(platform->qWorldX);
    platform->qWorldY = Q(platform->qWorldY);

    FIRST_SET_BIT_WITH_ITER(me->params.rawParams[4], 6, i);

    platform->speedMultiplier = i + 1;

    MARK_PLACEMENT_SPAWNED(me);

    s = &platform->s;
    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_PLATFORM_SPIKED);
    s->animId = ANIMATION_PLATFORM_SPIKED;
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

void PlatformSpiked_TaskMove(void)
{
    PlatformSpikedEntity *platform = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = platform->base.placement;
    SpriteInstance *s = &platform->s;
    PlayerActor **p0;
    PlayerActor *p;
    s32 qWorldX0, qWorldY0;
    s32 qWorldX, qWorldY;
    s32 worldX, worldY;
    u8 i;

    qWorldX0 = platform->qWorldX;
    qWorldY0 = platform->qWorldY;

    if (platform->speedMultiplier > 0) {
        s32 val = gStageData.timer * platform->speedMultiplier + platform->phase;
        platform->theta = val & TRIG_INDEX_MASK;
    } else {
        s32 val = gStageData.timer;
        platform->theta = ((val + (platform->phase / 4)) & 0xFF) << 2;
    }

    qWorldX = platform->qWorldX;
    qWorldY = platform->qWorldY;

    platform->qWorldX = platform->qPathMiddleX + ((SIN(platform->theta) * platform->qPathHalfWidth) >> 14);
    platform->qWorldY = platform->qPathMiddleY + ((SIN(platform->theta) * platform->qPathHalfHeight) >> 14);

    qWorldX -= platform->qWorldX;
    qWorldY -= platform->qWorldY;

    for (i = 0, p0 = &platform->riders[0], worldX = I(qWorldX0), worldY = I(qWorldY0); i < (s32)ARRAY_COUNT(platform->riders); i++) {
        p = p0[i];

        if ((p->identityBits.inputSource != 1) && (p->identityBits.inputSource != 2) && (p->identityBits.inputSource != 4)) {
            continue;
        }

        if (EntitiesManager_IsPlayerIntangible(p)) {
            continue;
        }

        if ((p->moveState & MOVE_FLAG_ON_ENTITY) && p->touchedSprite == s) {
            p->qWorldX -= qWorldX;
            p->qWorldY += +Q(2);
            p->qWorldY -= qWorldY;
        }

        if ((p->starPowerFrames != 0) || (p->hurtGraceFrames != 0) || EntitiesManager_IsPlayerOutOfLocalPlay(p)
            || (!Player_HurtOnSpriteHitbox(s, I(platform->qWorldX), I(platform->qWorldY), 1, p)
                && !Player_HurtOnSpriteHitbox(s, I(platform->qWorldX), I(platform->qWorldY), 2, p))) {
            u32 res = Player_CollideSolidSprite(s, I(platform->qWorldX), I(platform->qWorldY), p, 0);

            if (res & 0x10000) {
                p->qWorldY += Q_8_8(res);

                if (p->identityBits.animState == PAS_HANG_FROM_PARTNER || p->identityBits.animState == PAS_HANG_FROM_PARTNER_TURN) {
                    if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                        p->qWorldY -= Q(32);
                    } else {
                        p->qWorldY += Q(32);
                    }
                }

                if ((Player_ProbeCrushCeiling(p) < 0) && (!EntitiesManager_IsPlayerOutOfLocalPlay(p))) {
                    PlayerDeath_ApplyDeathState(p);
                }
            } else if (res & 0x20000) {
                p->qWorldY += +Q(1);
                p->qWorldY += Q_8_8(res);
                p->qSpeedAirY = 0;

                if ((Player_ProbeCrushFloor(p) < 0) && (!EntitiesManager_IsPlayerOutOfLocalPlay(p))) {
                    PlayerDeath_ApplyDeathState(p);
                }
            } else if (res & 0x40000) {
                p->qWorldX += Q((s16)res >> 8);

                if (p->heldKeys & DPAD_LEFT) {
                    s32 qPlatformX = platform->qWorldX;
                    p->qWorldX = qPlatformX + Q(16); // NOTE: This should be a nop, right?

                    if (qWorldX != 0) {
                        p->qWorldX = qPlatformX + Q(18);
                    } else {
                        p->qWorldX = qPlatformX + Q(17);
                    }

                    p->qSpeedGround = -qWorldX;

                    p->moveState |= MOVE_FLAG_PUSHING;
                }

                if ((Player_ProbeCrushLeftWall(p) < 0) && (!EntitiesManager_IsPlayerOutOfLocalPlay(p))) {
                    PlayerDeath_ApplyDeathState(p);
                }
            } else if (res & 0x80000) {
                p->qWorldX += Q((s16)res >> 8);

                if (p->heldKeys & DPAD_RIGHT) {
                    s32 qPlatformX = platform->qWorldX;
                    p->qWorldX = qPlatformX - Q(16); // NOTE: This should be a nop, right?

                    if (qWorldX != 0) {
                        p->qWorldX = qPlatformX - Q(18);
                    } else {
                        p->qWorldX = qPlatformX - Q(17);
                    }

                    p->qSpeedGround = -qWorldX;

                    p->moveState |= MOVE_FLAG_PUSHING;
                }

                if ((Player_ProbeCrushRightWall(p) < 0) && (!EntitiesManager_IsPlayerOutOfLocalPlay(p))) {
                    PlayerDeath_ApplyDeathState(p);
                }
            }
        }
    }

    if (!EntitiesManager_IsWorldOrScreenPtActive(platform->spawnWorldX, platform->spawnWorldY, worldX - gCameraState.x, worldY - gCameraState.y)) {
        s16 j;

        for (j = 0; j < (s32)ARRAY_COUNT(platform->riders); j++) {
            p = PLAYER_FROM_SLOT_B(j);

            PlayerCollision_DetachFromSprite(s, p);
        }

        MARK_PLACEMENT_PENDING(me, platform->base.meXAlt);
        Tasks_Kill(gRunningTask);
        return;
    } else {
        PlatformSpiked_Display(platform);
    }
}

void PlatformSpiked_Display(PlatformSpikedEntity *platform)
{
    SpriteInstance *s = &platform->s;

    s->x = I(platform->qWorldX) - gCameraState.x;
    s->y = I(platform->qWorldY) - gCameraState.y;
    SpriteAnim_Step(s);

    FRAME_BIT_RAISE(s, X_FLIP);
    SpriteDraw_Emit(s);

    FRAME_BIT_LOWER(s, X_FLIP);
    SpriteDraw_Emit(s);
}

void PlatformSpiked_OnDestroy(struct TaskNode *t)
{
    PlatformSpikedEntity *platform = TASK_PAYLOAD(t);
    VramHeap_Release(platform->s.tiles);
}
