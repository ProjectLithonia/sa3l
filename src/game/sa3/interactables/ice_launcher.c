#include <string.h>
#include "global.h"
#include "task.h"
#include "trig.h"
#include "malloc_vram.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/sa3/stage/stage.h"
#include "game/interactables/ice_launcher.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ u8 pad34[0x8];
    /* 0x3C */ u16 firingTimer;
    /* 0x3E */ s16 worldX;
    /* 0x40 */ s16 worldY;
    /* 0x42 */ u8 direction;
} IceLauncherEntity; /* 0x44 */

// Shivers that spawn once the player collides with the ground after being shot out by the IceLauncherEntity
typedef struct {
    /* 0x00 */ s32 qWorldX;
    /* 0x04 */ s32 qWorldY;
    /* 0x08 */ s16 qVelX;
    /* 0x0A */ s16 qVelY;
    /* 0x0C */ u16 qGravity;
    /* 0x0E */ u8 framesLeft;
    /* 0x0F */ u8 pad0F;
    /* 0x10 */ SpriteInstance s;
} IceShiverShard; /* 0x38 */

void IceLauncher_TaskFire(void);
void IceLauncher_DisplayOrDestroy(void);
void IceLauncher_OnDestroy(struct TaskNode *t);
void IceShiver_OnDestroy(struct TaskNode *t);
void IceLauncher_InitSprite(SpriteInstance *s, s16 direction);

void IceLauncher_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(IceLauncher_TaskFire, sizeof(IceLauncherEntity), 0x2100, 0, IceLauncher_OnDestroy);
    IceLauncherEntity *launcher = TASK_PAYLOAD(t);
    SpriteInstance *s;

    launcher->base.regionX = regionX;
    launcher->base.regionY = regionY;
    launcher->base.placement = me;
    launcher->base.savedPlacementX = me->x;
    launcher->base.id = id;
    launcher->firingTimer = 0;
    launcher->worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    launcher->worldY = WORLD_FROM_REGION_TILE(me->y, regionY);
    launcher->direction = me->params.rawParams[4] & 0x3;

    s = &launcher->s;
    s->x = launcher->worldX - gCameraState.x;
    s->y = launcher->worldY - gCameraState.y;

    MARK_PLACEMENT_SPAWNED(me);
    IceLauncher_InitSprite(s, launcher->direction);
}

void IceLauncher_TaskFire(void)
{
    IceLauncherEntity *launcher = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &launcher->s;
    s16 worldX = launcher->worldX;
    s16 worldY = launcher->worldY;
    s16 i;
    u32 res;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = PLAYER_FROM_SLOT_A(i);

        if (!EntitiesManager_IsPlayerOutOfLocalPlay(p)) {
            if ((p->stateFn == PlayerGimmick_StateIceLauncherLoad) || (p->stateFn == PlayerGimmick_StateIceLauncherFlight)) {
                continue;
            }

            res = Player_HitboxOverlapsSprite(s, worldX, worldY, 1, p, 0);
            if (res) {
                launcher->firingTimer = 30;

                p->qAnchorX = Q(launcher->worldX) | launcher->direction;
                p->qAnchorY = Q(launcher->worldY);

                PlayerState_AssignHandler(p, PlayerIceLauncher_EnterLaunch);
                PlayerTag_AbortCharge(p);
                continue;
            }
        }

        if ((p->identityBits.inputSource == 1) || (p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 4)) {
            if (!EntitiesManager_IsPlayerIntangible(p)) {
                res = Player_CollideSolidSprite(s, worldX, worldY, p, 0);

                if ((p->stateFn == PlayerIceLauncher_ResolveLanding) && res) {
                    p->qAnchorX = Q(launcher->worldX) | launcher->direction;
                    p->qAnchorY = Q(launcher->worldY);

                    PlayerState_AssignHandler(p, PlayerIceLauncher_EnterLaunch);
                } else {
                    if (res & 0x10000) {
                        p->qWorldY += Q_8_8(res);
                    } else if (res & 0x20000) {
                        p->qWorldY += Q_8_8(res);

                        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                            p->qWorldY -= Q(1.0);
                        } else {
                            p->qWorldY += Q(1.0);
                        }

                        p->qSpeedAirY = 0;
                        p->qSpeedGround = 0;
                    }

                    if (res & 0xC0000) {
                        p->qWorldX += Q((s16)res >> 8);
                        p->qSpeedAirX = 0;
                        p->qSpeedGround = 0;
                    }
                }
            }
        }
    }

    IceLauncher_DisplayOrDestroy();
}

void IceLauncher_InitSprite(SpriteInstance *s, s16 direction)
{
    u32 xFlipBit = 0;
    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_ICE_LAUNCHER);

    if (direction == 0) {
        s->animId = ANIMATION_ICE_LAUNCHER;
        s->variant = 0;
    } else {
        s->animId = ANIMATION_ICE_LAUNCHER;
        s->variant = 2;

        if (direction == 1) {
            xFlipBit = FRAME_BIT_FIELD(X_FLIP, 1);
        }
    }

    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(12);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->hitboxSlots[1].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = xFlipBit | FRAME_BIT_FIELD(PRIORITY, 1);

    SpriteAnim_Step(s);
}

void IceLauncher_DisplayOrDestroy(void)
{
    IceLauncherEntity *launcher = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &launcher->s;
    EntityPlacement *me = launcher->base.placement;
    s16 worldX, worldY;

    worldX = launcher->worldX;
    worldY = launcher->worldY;
    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        MARK_PLACEMENT_PENDING(me, launcher->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    }

    if (launcher->firingTimer > 0) {
        launcher->firingTimer--;

        if (launcher->direction == 0) {
            s->variant = 1;
        } else {
            s->variant = 3;
        }
    } else {
        if (launcher->direction != 0) {
            s->variant = 2;
        } else {
            s->variant = 0;
        }
    }
    s->x = worldX - gCameraState.x;
    s->y = worldY - gCameraState.y;

    if (!launcher->direction) {
        FRAME_BIT_RAISE(s, X_FLIP);
        SpriteDraw_Emit(s);

        FRAME_BIT_LOWER(s, X_FLIP);
    }

    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void IceShiver_TaskFlyOut(void)
{
    IceShiverShard *shiver = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &shiver->s;

    if (--shiver->framesLeft == 0) {
        Tasks_Kill(gRunningTask);
        return;
    }

    shiver->qWorldX += shiver->qVelX;
    shiver->qVelY += shiver->qGravity;
    shiver->qWorldY += shiver->qVelY;

    s->x = I(shiver->qWorldX) - gCameraState.x;
    s->y = I(shiver->qWorldY) - gCameraState.y;

    if (shiver->framesLeft & 0x1) {
        SpriteDraw_Emit(s);
    }
}

void IceShiver_Spawn(s16 worldX, s16 worldY, s16 speed, u16 angle, u8 framesLeft)
{
    struct TaskNode *t;
    IceShiverShard *ice;
    SpriteInstance *s;
    u8 array[6] = { 0x40, 0x05, 0x00, 0x00, 0x04, 0x00 };

    t = Tasks_Spawn(IceShiver_TaskFlyOut, sizeof(IceShiverShard), 0x2100, 0, IceShiver_OnDestroy);
    ice = TASK_PAYLOAD(t);
    s = &ice->s;

    ice->framesLeft = framesLeft;
    ice->qGravity = 32;

    ice->qVelX = ((COS(angle & TRIG_INDEX_MASK) * speed) >> 14);
    ice->qVelY = ((SIN(angle & TRIG_INDEX_MASK) * speed) >> 14);

    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_ICE_SHIVER);
    s->animId = ANIMATION_ICE_SHIVER;
    s->variant = 0;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(8);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = 0;

    ice->qWorldX = Q(worldX);
    ice->qWorldY = Q(worldY);
    SpriteAnim_Step(s);
}

static const u8 kIceLauncherStepLevels[] = { 0x00, 0x00, 0x48, 0x60, 0x78, 0x90, 0xA8, 0xC0, 0xC0, 0xC0 }; // TODO: probably from a different module

void IceLauncher_OnDestroy(struct TaskNode *t)
{
    IceLauncherEntity *ice = TASK_PAYLOAD(t);
    VramHeap_Release(ice->s.tiles);
}

void IceShiver_OnDestroy(struct TaskNode *t)
{
    IceShiverShard *ice = TASK_PAYLOAD(t);
    VramHeap_Release(ice->s.tiles);
}
