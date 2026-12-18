#include "global.h"
#include "core.h"
#include "sprite.h"
#include "trig.h"
#include "malloc_vram.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"
#include "constants/zones.h"

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ s16 worldX;
    /* 0x36 */ s16 worldY;
    /* 0x38 */ u8 direction;
    /* 0x39 */ u8 launchSpeedIndex;
    /* 0x3A */ u8 touchingPlayersMask;
} SpringTaskData;

void Spring_TaskMain(void);
void Spring_UpdateSprite(void);
void Spring_InitSprite(s16 direction, SpriteInstance *s);
void Spring_OnDestroy(struct TaskNode *t);

void Spring_Create(u16 direction, EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(Spring_TaskMain, sizeof(SpringTaskData), 0x2100, 0, Spring_OnDestroy);
    SpringTaskData *spring = TASK_PAYLOAD(t);
    SpriteInstance *s = &spring->s;
    s16 i;

    spring->base.regionX = regionX;
    spring->base.regionY = regionY;

    spring->base.placement = me;
    spring->base.savedPlacementX = me->x;
    spring->base.id = id;
    spring->direction = direction;
    spring->touchingPlayersMask = 0;

    i = FIRST_SET_BIT(me->params.rawParams[4], 8);

    spring->launchSpeedIndex = i;

    spring->worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    spring->worldY = WORLD_FROM_REGION_TILE(me->y, regionY);

    s->x = spring->worldX - gCameraState.x;
    s->y = spring->worldY - gCameraState.y;

    MARK_PLACEMENT_SPAWNED(me);

    Spring_InitSprite(direction, s);
}

void Spring_TaskMain(void)
{
    SpringTaskData *spring = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &spring->s;

    PlayerActor *p;
    s16 worldX, worldY;
    s16 i;

    worldX = spring->worldX;
    worldY = spring->worldY;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        u8 someIndex;
        u32 hitByAttack;
        s16 anim;

        if ((ACTIVE_PLAY_MODE == PLAY_MODE_MP_ONE_CART) && (i != 0)) {
            continue;
        }

        p = PLAYER_FROM_SLOT_B(i);

        if ((p->identityBits.inputSource != 0x1) && (p->identityBits.inputSource != 0x2) && (p->identityBits.inputSource != 0x4)) {
            continue;
        }

        if (EntitiesManager_IsPlayerIntangible(p))
            continue;

        hitByAttack = 0;

        anim = p->identityBits.animState;
        if ((anim == PAS_SONIC_HAMMER_ATTACK) || (anim == PAS_CREAM_HAMMER_ATTACK) || (anim == PAS_TAILS_HAMMER_ATTACK) || ((anim == PAS_TAILS_ATTACK_FLY) && (p->identityBits.animPattern == 1)) || (anim == PAS_KNUCKLES_HAMMER_ATTACK)
            || (anim == PAS_AMY_HAMMER_ATTACK) || (anim == PAS_AMY_BIG_HAMMER_ATTACK) || (anim == PAS_AMY_HAMMER_JUMP) || (anim == PAS_AMY_AIR_HAMMER_SWING) || (anim == PAS_AMY_AIR_HAMMER_BOUNCE) || (anim == PAS_AMY_TRICK_DOWN)) {

            if (Player_HitboxOverlapsSprite(s, worldX, worldY, 0, p, 1)) {
                hitByAttack = 1;
            }
        }

        if ((hitByAttack != 0) || (Player_HitboxOverlapsSprite(s, worldX, worldY, 0, p, hitByAttack))) {
            bool32 shouldSwapVerticalAcceleration = FALSE;

            if (!BIT_EXTRACT(spring->touchingPlayersMask, i)) {
                BIT_RAISE(spring->touchingPlayersMask, i);
                PlayerSfx_Start(p, SFX_SPRING);
            }

            if ((s->variant & 1) == 0) {
                s->variant++;
            }

            switch (spring->direction) {
                case 0:
                case 2:
                case 3:
                case 4:
                case 6:
                case 8:
                case 9: {
                    shouldSwapVerticalAcceleration = FALSE;
                } break;

                case 1:
                case 5:
                case 7: {
                    shouldSwapVerticalAcceleration = TRUE;
                } break;
            }

            if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                shouldSwapVerticalAcceleration = (shouldSwapVerticalAcceleration == FALSE) ? TRUE : FALSE;
            }

            if (hitByAttack != 0) {
                if (shouldSwapVerticalAcceleration == FALSE) {
                    if (p->qSpeedAirX > 640) {
                        PlayerState_AssignHandler(p, PlayerGimmick_SpringLaunchFastHammerBoost);
                    } else {
                        PlayerState_AssignHandler(p, PlayerGimmick_EnterSpringLaunchBoosted);
                    }
                } else {
                    PlayerState_AssignHandler(p, PlayerGimmick_SpringLaunchDownwardHammerBoost);
                }
            } else if (shouldSwapVerticalAcceleration == FALSE) {
                if (p->qSpeedAirX > 640) {
                    PlayerState_AssignHandler(p, PlayerGimmick_SpringLaunchFast);
                } else {
                    PlayerState_AssignHandler(p, PlayerGimmick_EnterSpringLaunch);
                }
            } else {
                PlayerState_AssignHandler(p, PlayerGimmick_SpringLaunchDownward);
            }

            {
                u8 direction = spring->direction;
                u8 speedIndex = spring->launchSpeedIndex;
                p->gimmickArg = ((direction & 0xF) << 4) | (speedIndex & 0xF);
            }

        } else {
            BIT_LOWER(spring->touchingPlayersMask, i);
        }
    }

    Spring_UpdateSprite();
}

void Spring_InitSprite(s16 direction, SpriteInstance *s)
{
    s32 mask = 0;
    s32 variant;

    if (direction & 0x8) {
        variant = 6;

        mask = (direction & 1) ? FRAME_BIT_FIELD(X_FLIP, 1) : 0;
    } else if (direction & 0x4) {
        variant = 4;

        if (direction & 0x2) {
            mask = FRAME_BIT_FIELD(X_FLIP, 1);
        }

        if (direction & 0x1) {
            mask |= FRAME_BIT_FIELD(Y_FLIP, 1);
        }
    } else if (direction & 0x2) {
        variant = 2;

        if (direction & 0x1) {
            mask = FRAME_BIT_FIELD(X_FLIP, 1);
        }
    } else {
        variant = 0;

        if (direction & 0x1) {
            mask = FRAME_BIT_FIELD(Y_FLIP, 1);
        }
    }

    if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
        if ((gStageData.act >= ACT_SLOT_STAGE_1) && (gStageData.act <= ACT_SLOT_BONUS_CAPSULE)) {
            if (gStageData.zone == ZONE_INDEX_5) {
                s->tiles = ANIM_VRAM_RESERVE(ANIMATION_SPRING_6);
                s->animId = ANIMATION_SPRING_6;
            } else if (gStageData.zone == ZONE_INDEX_3) {
                s->tiles = ANIM_VRAM_RESERVE(ANIMATION_SPRING_4);
                s->animId = ANIMATION_SPRING_4;
            } else {
                s->tiles = ANIM_VRAM_RESERVE(ANIMATION_SPRING);
                s->animId = ANIMATION_SPRING;
            }
        } else {
            s->tiles = ANIM_VRAM_RESERVE(ANIMATION_SPRING);
            s->animId = ANIMATION_SPRING;
        }
    } else {
        s->tiles = ANIM_VRAM_RESERVE(ANIMATION_SPRING);
        s->animId = ANIMATION_SPRING;
        mask |= FRAME_BIT_MASK_MOSAIC;
    }

    s->variant = variant;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = Q(0);
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = mask | FRAME_BIT_FIELD(PRIORITY, 1);
}

void Spring_UpdateSprite(void)
{
    SpringTaskData *spring = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &spring->s;
    EntityPlacement *me = spring->base.placement;
    s16 worldX, worldY;

    worldX = spring->worldX;
    worldY = spring->worldY;

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        MARK_PLACEMENT_PENDING(me, spring->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    }

    s->x = worldX - gCameraState.x;
    s->y = worldY - gCameraState.y;

    if (SpriteAnim_Step(s) == ANIM_STEP_FINISHED) {
        if (s->variant & 0x1) {
            s->variant--;
        }
    }

    SpriteDraw_Emit(s);
}

void Spring_CreateUp(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { Spring_Create(0, me, regionX, regionY, id); }

void Spring_CreateDown(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { Spring_Create(1, me, regionX, regionY, id); }

void Spring_CreateLeft(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { Spring_Create(3, me, regionX, regionY, id); }

void Spring_CreateRight(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { Spring_Create(2, me, regionX, regionY, id); }

void Spring_CreateUpLeft(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { Spring_Create(6, me, regionX, regionY, id); }

void Spring_CreateDownLeft(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { Spring_Create(7, me, regionX, regionY, id); }

void Spring_CreateUpRight(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { Spring_Create(4, me, regionX, regionY, id); }

void Spring_CreateDownRight(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { Spring_Create(5, me, regionX, regionY, id); }

void Spring_CreateSmallUpRight(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { Spring_Create(8, me, regionX, regionY, id); }

void Spring_CreateSmallUpLeft(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { Spring_Create(9, me, regionX, regionY, id); }

void Spring_OnDestroy(struct TaskNode *t)
{
    SpringTaskData *spring = TASK_PAYLOAD(t);
    VramHeap_Release(spring->s.tiles);
}
