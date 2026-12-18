#include "global.h"
#include "task.h"
#include "malloc_vram.h"
#include "game/game_over.h"
#include "game/shared/entities_manager.h"
#include "game/interactables/platform_shared.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/zones.h"

// TODO: Maybe rename "Platform Spring"?
typedef struct {
    /* 0x00 */ PlatformMover common;
    /* 0x2C */ SpriteInstance s;
    /* 0x54 */ HitboxSlot reserved;
    /* 0x5C */ u8 strengthTier;
    /* 0x5D */ u8 yFlipped;
} SpringPlatformEntity; /* 0x60 */

void SpringPlatform_TaskMain(void);
static void SpringPlatform_InitSprite(SpriteInstance *s, u16 yFlip);
void SpringPlatform_OnDestroy(struct TaskNode *);

// TODO: The constants used for 'kind' might be the same as used in 'spring'.
//       Double-check, once springs are decompiled!
void SpringPlatform_Create(u16 kind, EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(SpringPlatform_TaskMain, sizeof(SpringPlatformEntity), 0x2100, 0, SpringPlatform_OnDestroy);
    SpringPlatformEntity *spring = TASK_PAYLOAD(t);
#ifndef NON_MATCHING
    // only needed for matching
    SpringPlatformEntity *spring2 = TASK_PAYLOAD(t);
#endif
    SpriteInstance *s;
    s32 qWorldX, qWorldY;
    s32 qLeft, qTop, qMiddleX, qMiddleY;
    s16 i;

    spring->common.base.regionX = regionX;
    spring->common.base.regionY = regionY;
    spring->common.base.placement = me;
    spring->common.base.savedPlacementX = me->x;
    spring->common.base.id = id;
    spring->common.qWorldX = qWorldX = Q(WORLD_FROM_REGION_TILE(me->x, regionX));
    spring->common.qWorldY = qWorldY = Q(WORLD_FROM_REGION_TILE(me->y, regionY));

    spring->common.reserved24 = I(spring->common.qWorldX);
    spring->common.reserved26 = I(spring->common.qWorldY);
    spring->common.phase = PlatformShared_ComputePhase(kind, I(spring->common.qWorldX), I(spring->common.qWorldY), me);
    spring->common.kind = kind;

    qTop = qWorldY + Q(me->params.signedParams[1] * TILE_WIDTH);
    qMiddleY = Q(me->params.rawParams[3] * (TILE_WIDTH / 2));
    qLeft = qWorldX + Q(me->params.signedParams[0] * TILE_WIDTH);
    qMiddleX = Q(me->params.rawParams[2] * (TILE_WIDTH / 2));

    spring->common.qExtentY = qMiddleY;
    spring->common.qExtentX = qMiddleX;
    spring->common.qCenterX = qLeft + qMiddleX;
    spring->common.qCenterY = qTop + qMiddleY;

    for (i = 0; i < 5; i++) {
        if (BIT_EXTRACT(me->params.rawParams[4], i))
            break;
    }
#ifndef NON_MATCHING
    // only needed for matching
    spring2->common.speedMultiplier = i + 1;
#else
    spring->common.speedMultiplier = i + 1;
#endif

    spring->strengthTier = (me->params.rawParams[4] >> 6);
    spring->yFlipped = BIT_EXTRACT(me->params.rawParams[4], 5);
    s = &spring->s;
    s->x = I(qWorldX);
    s->y = I(qWorldY);

    MARK_PLACEMENT_SPAWNED(me);

    SpringPlatform_InitSprite(s, spring->yFlipped);
}

void SpringPlatform_TaskMain(void)
{
    SpringPlatformEntity *spring = TASK_PAYLOAD(gRunningTask);
    SpringPlatformEntity *spring2 = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &spring->s;
    EntityPlacement *me;
    s16 i;
    bool32 hitByAttack;
    s32 worldX, worldY, someX, someY;

    PlatformShared_UpdatePosition(&spring->common);

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = PLAYER_FROM_SLOT_A(i);

        if (EntitiesManager_IsPlayerIntangible(p)) {
            continue;
        }

        hitByAttack = FALSE;

        if ((p->identityBits.animState == PAS_SONIC_HAMMER_ATTACK) || (p->identityBits.animState == PAS_CREAM_HAMMER_ATTACK) || (p->identityBits.animState == PAS_TAILS_HAMMER_ATTACK)
            || ((p->identityBits.animState == PAS_TAILS_ATTACK_FLY) && (p->identityBits.animPattern == 1)) || (p->identityBits.animState == PAS_KNUCKLES_HAMMER_ATTACK) || (p->identityBits.animState == PAS_AMY_HAMMER_ATTACK)
            || (p->identityBits.animState == PAS_AMY_BIG_HAMMER_ATTACK) || (p->identityBits.animState == PAS_AMY_HAMMER_JUMP) || (p->identityBits.animState == PAS_AMY_AIR_HAMMER_SWING) || (p->identityBits.animState == PAS_AMY_AIR_HAMMER_BOUNCE)
            || (p->identityBits.animState == PAS_AMY_TRICK_DOWN)) {
            if (Player_HitboxOverlapsSprite(s, I(spring->common.qWorldX), I(spring->common.qWorldY), 1, p, 1)) {
                hitByAttack = TRUE;
            }
        }

        if (hitByAttack || Player_HitboxOverlapsSprite(s, I(spring->common.qWorldX), I(spring->common.qWorldY), 1, p, hitByAttack)) {
            if (s->variant == 0) {
                FRAME_BIT_LOWER(s, ANIM_OVER);
                s->variant++;
            }

            if (hitByAttack) {
                PlayerState_AssignHandler(p, PlayerGimmick_EnterSpringLaunchBoosted);
            } else {
                PlayerState_AssignHandler(p, PlayerGimmick_EnterSpringPlatformLaunch);
            }

            p->gimmickArg = ((spring2->yFlipped << 4) | (spring2->strengthTier & 0xF));
            PlayerSfx_Start(p, 0x94);
        } else {
            u32 res = Player_GetSpriteHitboxContact(s, I(spring->common.qWorldX), I(spring->common.qWorldY), 0, p, hitByAttack, 1);
            if (res & 0x20000) {
                if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                    p->qWorldY -= Q(4);
                    p->qWorldY += Q_8_8(res);
                } else {
                    p->qWorldY += Q(4);
                    p->qWorldY += Q_8_8(res);
                }
                p->qSpeedAirY = 0;

                if ((p->identityBits.animState == PAS_KNUCKLES_WALL_GRAB) || (p->identityBits.animState == PAS_KNUCKLES_WALL_CLIMB) || (p->identityBits.animState == PAS_KNUCKLES_WALL_SPIN_DASH)
                    || (p->identityBits.animState == PAS_KNUCKLES_WALL_CLIMB_OVER)) {
                    Player_SetStandingHitbox(p);
                    p->identityBits.animState = PAS_FALL;
                    Player_EnterFall(p);
                }
            }

            if (res & 0xC0000) {
                if ((p->moveState & (MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_IN_AIR)) == MOVE_FLAG_SPECIAL_LOCOMOTION) {
#ifndef NON_MATCHING
                    register s32 absDeltaX asm("r0");
                    register s32 platformX asm("r1");
                    register s32 deltaX asm("r2");
#else
                    s32 absDeltaX;
                    s32 platformX;
                    s32 deltaX;
#endif
                    platformX = I(spring->common.qWorldX);
                    absDeltaX = I(p->qWorldX);
                    deltaX = platformX - absDeltaX;
                    absDeltaX = deltaX;
                    if (deltaX < 0)
                        absDeltaX = -deltaX;

                    if ((absDeltaX < 13) && !EntitiesManager_IsPlayerOutOfLocalPlay(p)) {
                        PlayerDeath_ApplyDeathState(p);
                    }
                } else {
                    p->qWorldX += Q((s16)res >> 8);
                }

                if (Player_ProbeCrushLeftWall(p) < 0) {
                    if (!EntitiesManager_IsPlayerOutOfLocalPlay(p)) {
                        PlayerDeath_ApplyDeathState(p);
                    }
                } else if (Player_ProbeCrushRightWall(p) < 0) {
                    if (!EntitiesManager_IsPlayerOutOfLocalPlay(p)) {
                        PlayerDeath_ApplyDeathState(p);
                    }
                }
                p->qSpeedAirX = 0;
            }
        }
    }

    someX = spring->common.qWorldX;
    worldX = I(someX);
    worldY = I(spring->common.qWorldY);
    someX = spring->common.reserved24;
    someY = spring->common.reserved26;
    me = spring->common.base.placement;
    if (!EntitiesManager_IsWorldOrScreenPtActive(someX, someY, worldX, worldY)) {
        MARK_PLACEMENT_PENDING(me, spring->common.base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    }

    PlatformShared_Draw(&spring->common, s);

    // Switch back to idle animation
    if ((s->variant == 1) && (s->frameFlags & FRAME_BIT_MASK_ANIM_OVER)) {
        s->variant = 0;
    }
}

static void SpringPlatform_InitSprite(SpriteInstance *s, u16 yFlip)
{
    if (gStageData.zone == ZONE_INDEX_3) {
        s->tiles = ANIM_VRAM_RESERVE(ANIMATION_SPRING_PLATFORM_4);
        s->animId = ANIMATION_SPRING_PLATFORM_4;
        s->variant = 0;
    } else {
        s->tiles = ANIM_VRAM_RESERVE(ANIMATION_SPRING_PLATFORM_6);
        s->animId = ANIMATION_SPRING_PLATFORM_6;
        s->variant = 0;
    }

    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->hitboxSlots[1].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);

    if (yFlip) {
        FRAME_BIT_RAISE(s, Y_FLIP);
    }

    SpriteAnim_Step(s);
}

void SpringPlatform_CreateA(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    SpringPlatform_Create(0, me, regionX, regionY, id);
}

void SpringPlatform_CreateB(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    SpringPlatform_Create(3, me, regionX, regionY, id);
}

void SpringPlatform_OnDestroy(struct TaskNode *t)
{
    SpringPlatformEntity *spring = TASK_PAYLOAD(t);
    VramHeap_Release(spring->s.tiles);
}