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
} SpringPadEntity;

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ u8 direction; // (x38)
    /* 0x35 */ u8 enableBitIndex; // (x3A)
    /* 0x36 */ u8 isActive;
    /* 0x36 */ u8 launchSpeedIndex;
    /* 0x36 */ u8 touchingPlayersMask;
} ButtonSpringEntity;

void ButtonSpring_TaskMain(void);
void ButtonSpring_UpdateSprite(void);
void ButtonSpring_InitSprite(u8 direction, SpriteInstance *s);
void ButtonSpring_OnDestroy(struct TaskNode *t);

extern void sub_8007044(PlayerActor *p);
const ALIGNED(4) u8 kSpringLaunchSpeeds[] = { 120, 144, 168, 192, 216, 240, 255, 120 };

// NOTE: Mirrored along the x-axis,
//       because CameraState coordinates are from top-left, not bottom-left
const s16 kSpringLaunchVectors[10][2] = {
    { +Q(HEADING_UNIT_X(90)), -Q(HEADING_UNIT_Y(90)) }, //
    { +Q(HEADING_UNIT_X(270)), -Q(HEADING_UNIT_Y(270)) }, //
    { +Q(HEADING_UNIT_X(0)), -Q(HEADING_UNIT_Y(0)) }, //
    { +Q(HEADING_UNIT_X(180)), -Q(HEADING_UNIT_Y(180)) }, //
    { +Q(HEADING_UNIT_X(45)), -Q(HEADING_UNIT_Y(45)) }, //
    { +Q(HEADING_UNIT_X(315)), -Q(HEADING_UNIT_Y(315)) }, //
    { +Q(HEADING_UNIT_X(135)), -Q(HEADING_UNIT_Y(135)) }, //
    { +Q(HEADING_UNIT_X(225)), -Q(HEADING_UNIT_Y(225)) }, //
    { +Q(HEADING_UNIT_X(45)), -Q(HEADING_UNIT_Y(45)) }, //
    { +Q(HEADING_UNIT_X(135)), -Q(HEADING_UNIT_Y(135)) }, //
};

void ButtonSpring_Create(u8 direction, EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(ButtonSpring_TaskMain, sizeof(ButtonSpringEntity), 0x2100, 0, ButtonSpring_OnDestroy);
    ButtonSpringEntity *spring = TASK_PAYLOAD(t);
    SpriteInstance *s = &spring->s;
    s16 i;

    spring->base.regionX = regionX;
    spring->base.regionY = regionY;

    spring->base.placement = me;
    spring->base.savedPlacementX = me->x;
    spring->base.id = id;
    spring->direction = direction;
    spring->touchingPlayersMask = 0;

    for (i = 0; i < 8; i++) {
        if (BIT_EXTRACT(me->params.rawParams[4], i))
            break;
    }

    spring->enableBitIndex = i;
    spring->isActive = 0;
    spring->launchSpeedIndex = me->params.signedParams[0];

    s->x = WORLD_FROM_REGION_TILE(me->x, regionX);
    s->y = WORLD_FROM_REGION_TILE(me->y, regionY);

    MARK_PLACEMENT_SPAWNED(me);

    ButtonSpring_InitSprite(direction, s);
}

void ButtonSpring_TaskMain(void)
{
    ButtonSpringEntity *spring = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &spring->s;
    EntityPlacement *me = spring->base.placement;
    u8 dir;
    s32 variant;

    PlayerActor *p;
    s16 worldX, worldY;
    s16 i;

    dir = spring->direction;
    variant = 0;
    if (dir > 1) {
        variant = 10;

        if (dir < 4) {
            variant = 5;
        }
    }

    worldX = WORLD_FROM_REGION_TILE(spring->base.savedPlacementX, spring->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, spring->base.regionY);

    if (BIT_EXTRACT(gStageData.springSlotMask, spring->enableBitIndex) && (s->variant == variant && spring->isActive == 0)) {
        s->variant = variant + 1;
        spring->isActive = 1;
    } else if (!BIT_EXTRACT(gStageData.springSlotMask, spring->enableBitIndex)) {
        if ((s->variant == variant + 2) && (spring->isActive == 1)) {
            s->variant = variant + 4;
            spring->isActive = 0;
        }
    }

    if (spring->isActive != 0) {
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            u8 someIndex;
            s32 hitByAttack;
            s16 anim;

            p = PLAYER_FROM_SLOT_A(i);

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

                if ((s->variant) != (variant + 3)) {
                    s->variant = (variant + 3);
                }

                switch (spring->direction) {
                    case 0: {
                        p->identityBits.prevAnimState = PAS_RESET;
                        goto lbl;
                    } break;

                    case 2:
                    case 3:
                    case 4:
                    case 6: {
                        goto lbl;
                    } break;

                    case 1:
                    case 5: {
                        goto lbl2;
                    } break;

                    case 7: {
                        shouldSwapVerticalAcceleration = TRUE;
                    } break;
                }

                if (shouldSwapVerticalAcceleration == FALSE) {
                lbl:
                    if (p->qSpeedAirX > 640) {
                        PlayerState_AssignHandler(p, Player_EnterLaunchDiagonal);
                    } else {
                        PlayerState_AssignHandler(p, Player_EnterLaunchUp);
                    }
                } else {
                lbl2:
                    PlayerState_AssignHandler(p, PlayerGimmick_SpringLaunchDownward);
                }

                {
                    s16 qDirX = kSpringLaunchVectors[spring->direction][0];
                    s16 qDirY = kSpringLaunchVectors[spring->direction][1];
                    p->identityBits.launchedIntoAir = 1;

                    if (qDirX != 0) {
                        p->qSpeedAirX = (kSpringLaunchSpeeds[spring->launchSpeedIndex] * qDirX) >> 4;
                    }

                    if (qDirY != 0) {
                        p->qSpeedAirY = (kSpringLaunchSpeeds[spring->launchSpeedIndex] * qDirY) >> 4;
                    }

                    if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                        FLIP_SIGN(p->qSpeedAirY);
                    }
                }

                if (hitByAttack != 0) {
                    p->qSpeedAirX += p->qSpeedAirX >> 1;
                    p->qSpeedAirY += p->qSpeedAirY >> 1;
                }

            } else {
                BIT_LOWER(spring->touchingPlayersMask, i);
            }
        }
    }

    ButtonSpring_UpdateSprite();
}

void ButtonSpring_InitSprite(u8 direction, SpriteInstance *s)
{
    s32 mask = 0;
    s32 variant;

    switch (direction) {
        case 1:
            mask = FRAME_BIT_FIELD(Y_FLIP, 1);
            // fallthrough!!!
        case 0: {
            s->tiles = ANIM_VRAM_RESERVE_VARIANT(ANIMATION_BUTTON_SPRING_1, 0);
            s->variant = 0;
        } break;

        case 3:
            mask = FRAME_BIT_FIELD(X_FLIP, 1);
            // fallthrough!!!
        case 2: {
            s->tiles = ANIM_VRAM_RESERVE_VARIANT(ANIMATION_BUTTON_SPRING_1, 5);
            s->variant = 5;
        } break;

        case 4:
        case 5:
        case 6:
        case 7: {
            s->tiles = ANIM_VRAM_RESERVE_VARIANT(ANIMATION_BUTTON_SPRING_1, 10);
            s->variant = 10;

            if (direction & 0x1) {
                mask = FRAME_BIT_FIELD(Y_FLIP, 1);
            }

            if (direction & 0x2) {
                mask = FRAME_BIT_FIELD(X_FLIP, 1);
            }
        } break;
    }

    if ((gStageData.zone == ZONE_INDEX_5) && (gStageData.act != ACT_SLOT_BONUS_ENEMIES)) {
        s->animId = ANIMATION_BUTTON_SPRING_6;
    } else {
        s->animId = ANIMATION_BUTTON_SPRING_1;
    }

    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = Q(0);
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = mask | FRAME_BIT_FIELD(PRIORITY, 1);
    SpriteAnim_Step(s);
}

// TODO: Fix gotos and lack of clarity at the bottom
void ButtonSpring_UpdateSprite(void)
{
    ButtonSpringEntity *spring = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s;
    EntityPlacement *me = spring->base.placement;
    s16 worldX, worldY;
    s16 i;
    u8 dir;
    s32 variant;

    worldX = WORLD_FROM_REGION_TILE(spring->base.savedPlacementX, spring->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, spring->base.regionY);

    s = &spring->s;

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            PlayerActor *p = PLAYER_FROM_SLOT_B(i);

            PlayerCollision_DetachFromSprite(s, p);
        }

        MARK_PLACEMENT_PENDING(me, spring->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    }

    dir = spring->direction;
    variant = 0;
    if (dir > 1) {
        variant = 10;

        if (dir < 4) {
            variant = 5;
        }
    }

    s->x = worldX - gCameraState.x;
    s->y = worldY - gCameraState.y;

    if ((s16)SpriteAnim_Step(s) == ANIM_STEP_FINISHED) {
        u32 spriteVar = s->variant;
        u8 baseVariant = variant;

        if (spriteVar != baseVariant + 1) {
            if (spriteVar == baseVariant + 3) {
                if (BIT_EXTRACT(gStageData.springSlotMask, spring->enableBitIndex)) {
                lbl3:
                    s->variant = variant + 2;
                } else {
                    s->variant = variant;
                    spring->isActive = 0;
                }
            } else if (spriteVar == baseVariant + 4) {
                s->variant = variant;
            }
        } else {
            goto lbl3;
        }
    }

    SpriteDraw_Emit(s);
}

void ButtonSpring_CreateUp(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    ButtonSpring_Create(0, me, regionX, regionY, id);
}

void ButtonSpring_CreateDown(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    ButtonSpring_Create(1, me, regionX, regionY, id);
}

void ButtonSpring_CreateLeft(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    ButtonSpring_Create(3, me, regionX, regionY, id);
}

void ButtonSpring_CreateRight(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    ButtonSpring_Create(2, me, regionX, regionY, id);
}

void ButtonSpring_CreateUpLeft(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    ButtonSpring_Create(6, me, regionX, regionY, id);
}

void ButtonSpring_CreateDownLeft(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    ButtonSpring_Create(7, me, regionX, regionY, id);
}

void ButtonSpring_CreateUpRight(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    ButtonSpring_Create(4, me, regionX, regionY, id);
}

void ButtonSpring_CreateDownRight(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    ButtonSpring_Create(5, me, regionX, regionY, id);
}

void ButtonSpring_OnDestroy(struct TaskNode *t)
{
    ButtonSpringEntity *spring = TASK_PAYLOAD(t);
    VramHeap_Release(spring->s.tiles);
}