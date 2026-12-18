#include "global.h"
#include "malloc_vram.h"
#include "sprite.h"
#include "game/game_over.h"
#include "game/shared/entities_manager.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"

#define LIFT_SLOT_PLATFORM   0
#define LIFT_SLOT_CHAIN 1
#define LIFT_SLOT_HANDLE     2

#define LIFT_CABLE_RATE       Q(2)
#define LIFT_CABLE_MIN Q(8)
#define LIFT_CABLE_MAX Q(120) // Also the resting length when idle

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance s[3];
    /* 0x84 */ s32 worldX;
    /* 0x88 */ s32 worldY;
    /* 0x8C */ s16 qCableLength;
    /* 0x8E */ bool8 handleGripped[SOLO_TEAM_SIZE];
} LiftEntity; /* 0x90 */

void Lift_TaskAwaitGrab(void);
void Lift_OnDestroy(struct TaskNode *t);
void Lift_TaskRaiseHandle(void);
void Lift_TaskLowerHandle(void);
void Lift_DrawOrCull(void);
void Lift_LoadSprites(SpriteInstance *spritePlatform, SpriteInstance *spriteChainLink, SpriteInstance *spriteHandle);

void Lift_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(Lift_TaskAwaitGrab, sizeof(LiftEntity), 0x2100, 0, Lift_OnDestroy);
    LiftEntity *lift = TASK_PAYLOAD(t);

    lift->base.regionX = regionX;
    lift->base.regionY = regionY;
    lift->base.placement = me;
    lift->base.savedPlacementX = me->x;
    lift->base.id = id;

    lift->qCableLength = LIFT_CABLE_MAX;
    lift->handleGripped[PLAYER_SLOT_A] = FALSE;
    lift->handleGripped[PLAYER_SLOT_B] = FALSE;

    lift->worldX = WORLD_FROM_REGION_TILE(lift->base.savedPlacementX, lift->base.regionX);
    lift->worldY = WORLD_FROM_REGION_TILE(me->y, lift->base.regionY) - 32;

    MARK_PLACEMENT_SPAWNED(me);

    Lift_LoadSprites(&lift->s[LIFT_SLOT_PLATFORM], &lift->s[LIFT_SLOT_CHAIN], &lift->s[LIFT_SLOT_HANDLE]);
}

void Lift_TaskAwaitGrab(void)
{
    SpriteInstance *spritePlatform;
    SpriteInstance *spriteHandle;
    PlayerActor *p;
    u8 i;

    bool32 handleHeld = 0;
    LiftEntity *lift = TASK_PAYLOAD(gRunningTask);
    spritePlatform = &lift->s[LIFT_SLOT_PLATFORM];
    spriteHandle = &lift->s[LIFT_SLOT_HANDLE];

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        lift->handleGripped[i] = FALSE;
        p = PLAYER_FROM_SLOT_B(i);

        if (!EntitiesManager_IsPlayerIntangible(p)) {
            u32 res = Player_CollideSolidSprite(spritePlatform, lift->worldX, lift->worldY, p, 0);

            if (res & 0x10000) {
                p->qWorldY += Q_8_8(res);
            }

            if (Player_HitboxOverlapsSprite(spriteHandle, lift->worldX, lift->worldY + I(LIFT_CABLE_MAX), 0, p, 0) == TRUE) {
                PlayerTag_AbortCharge(p);

                p->identityBits.launchedIntoAir = 0;

                PlayerState_AssignHandler(p, PlayerGimmick_GrabLiftHandle);

                lift->handleGripped[i] = TRUE;
                handleHeld = TRUE;
            }
        }
    }

    if (handleHeld) {
        StageAudio_PlaySong(SFX_LIFT);
        gRunningTask->entryFn = Lift_TaskRaiseHandle;
    }

    Lift_DrawOrCull();
}

void Lift_TaskRaiseHandle(void)
{
    LiftEntity *lift = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *spritePlatform = &lift->s[LIFT_SLOT_PLATFORM];
    SpriteInstance *spriteHandle = &lift->s[LIFT_SLOT_HANDLE];
    s32 worldX, worldY;
    u8 i;

    lift->qCableLength -= LIFT_CABLE_RATE;

    if (lift->qCableLength < LIFT_CABLE_MIN) {
        lift->qCableLength = LIFT_CABLE_MIN;
        StageAudio_StopSong(SFX_LIFT);
    }

    worldX = lift->worldX;
    worldY = lift->worldY + I(lift->qCableLength);

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = PLAYER_FROM_SLOT_B(i);

        if ((p->identityBits.inputSource != 1) && (p->identityBits.inputSource != 2) && (p->identityBits.inputSource != 4)) {
            lift->handleGripped[i] = FALSE;
        } else {
            if (!EntitiesManager_IsPlayerIntangible(p)) {
                u32 res = Player_CollideSolidSprite(spritePlatform, lift->worldX, lift->worldY, p, 0);

                if (res & 0x10000) {
                    p->qWorldY += Q_8_8(res);
                }
            }

            if (p->moveState & (MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_DEAD)) {
                p->moveState &= ~MOVE_FLAG_OBJECT_CONTROLLED;
                lift->handleGripped[i] = FALSE;
            }

            if (p->stateFn == PlayerState_GoalVictoryPose) {
                p->moveState &= ~MOVE_FLAG_OBJECT_CONTROLLED;
                lift->handleGripped[i] = FALSE;
            }

            if (lift->handleGripped[i] != FALSE) {
                p->identityBits.animState = PAS_HANG_HANDLE;

                p->qSpeedAirX = Q(0);
                p->qSpeedAirY = Q(0);

                if (p->moveState & MOVE_FLAG_FACING_LEFT) {
                    p->qWorldX = Q(worldX) + Q(4);
                } else {
                    p->qWorldX = Q(worldX) - Q(4);
                }

                p->qWorldY = Q(worldY) + Q(40);

                if (p->newKeys & gStageData.padLayout.keyJump) {
                    p->moveState &= ~MOVE_FLAG_OBJECT_CONTROLLED;

                    PlayerState_AssignHandler(p, PlayerGimmick_JumpOffLiftHandle);

                    p->qSpeedAirY = -Q(5);
                    p->qSpeedAirX = +Q(0);
                    lift->handleGripped[i] = FALSE;
                }
            } else if ((!EntitiesManager_IsPlayerIntangible(p)) && (p->qSpeedAirY > 0)) {
                if (Player_HitboxOverlapsSprite(spriteHandle, lift->worldX, lift->worldY + I(lift->qCableLength), 0, p, 0) == TRUE) {
                    PlayerTag_AbortCharge(p);

                    p->identityBits.launchedIntoAir = 0;

                    PlayerState_AssignHandler(p, PlayerGimmick_GrabLiftHandle);

                    lift->handleGripped[i] = TRUE;
                }
            }
        }
    }

    if ((lift->handleGripped[PLAYER_SLOT_A] == FALSE) && (lift->handleGripped[PLAYER_SLOT_B] == FALSE)) {
        StageAudio_StopSong(SFX_LIFT);
        gRunningTask->entryFn = Lift_TaskLowerHandle;
    }

    Lift_DrawOrCull();
}

void Lift_TaskLowerHandle(void)
{
    LiftEntity *lift = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *spritePlatform = &lift->s[LIFT_SLOT_PLATFORM];
    PlayerActor *p;
    u8 i;

    lift->qCableLength += LIFT_CABLE_RATE;

    if (lift->qCableLength >= LIFT_CABLE_MAX) {
        lift->qCableLength = LIFT_CABLE_MAX;
        gRunningTask->entryFn = Lift_TaskAwaitGrab;
    }

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = PLAYER_FROM_SLOT_B(i);

        if (!EntitiesManager_IsPlayerIntangible(p)) {
            u32 res = Player_CollideSolidSprite(spritePlatform, lift->worldX, lift->worldY, p, 0);

            if (res & 0x10000) {
                p->qWorldY += Q_8_8(res);
            }
        }
    }

    Lift_DrawOrCull();
}

void Lift_LoadSprites(SpriteInstance *spritePlatform, SpriteInstance *spriteChainLink, SpriteInstance *spriteHandle)
{
    void *tiles = VramHeap_Acquire(ANIM_TILE_BUDGET_VARIANT(ANIMATION_LIFT, 0) + ANIM_TILE_BUDGET_VARIANT(ANIMATION_LIFT, 1) + ANIM_TILE_BUDGET_VARIANT(ANIMATION_LIFT, 2));

    spritePlatform->tiles = tiles;
    spritePlatform->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    spritePlatform->animId = ANIMATION_LIFT;
    spritePlatform->variant = 2;
    spritePlatform->qFrameTimer = Q(0);
    spritePlatform->lastVariantId = -1;
    spritePlatform->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    spritePlatform->paletteSlot = 0;
    spritePlatform->x = 0;
    spritePlatform->y = 0;
    spritePlatform->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);

    tiles += ANIM_TILE_BUDGET_VARIANT(ANIMATION_LIFT, 2) * TILE_SIZE_4BPP;
    spriteChainLink->tiles = tiles;
    spriteChainLink->oamOrderBits = SPRITE_OAM_ORDER_BITS(25);
    spriteChainLink->animId = ANIMATION_LIFT;
    spriteChainLink->variant = 1;
    spriteChainLink->qFrameTimer = Q(0);
    spriteChainLink->lastVariantId = -1;
    spriteChainLink->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    spriteChainLink->paletteSlot = 0;
    spriteChainLink->x = 0;
    spriteChainLink->y = 0;
    spriteChainLink->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);

    tiles += ANIM_TILE_BUDGET_VARIANT(ANIMATION_LIFT, 1) * TILE_SIZE_4BPP;
    spriteHandle->tiles = tiles;
    spriteHandle->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    spriteHandle->animId = ANIMATION_LIFT;
    spriteHandle->variant = 0;
    spriteHandle->qFrameTimer = Q(0);
    spriteHandle->lastVariantId = -1;
    spriteHandle->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    spriteHandle->paletteSlot = 0;
    spriteHandle->x = 0;
    spriteHandle->y = 0;
    spriteHandle->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);

    SpriteAnim_Step(spritePlatform);
    SpriteAnim_Step(spriteChainLink);
    SpriteAnim_Step(spriteHandle);
}

void Lift_DrawOrCull(void)
{
    LiftEntity *lift = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &lift->s[LIFT_SLOT_PLATFORM];
    EntityPlacement *me = lift->base.placement;

    s16 screenX, screenY;
    s16 worldX, worldY;
    s16 handleY, linkY;

    worldX = screenX = lift->worldX;
    worldY = screenY = lift->worldY;
    handleY = (worldY - gCameraState.y) + I(lift->qCableLength);

    s->x = worldX - gCameraState.x;
    s->y = worldY - gCameraState.y;

    if (((lift->handleGripped[PLAYER_SLOT_A] == FALSE) && (lift->handleGripped[PLAYER_SLOT_B] == FALSE))
        && !EntitiesManager_IsWorldOrScreenPtActive(worldX, worldY + 0x20, s->x, s->y)) {
        MARK_PLACEMENT_PENDING(me, lift->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    }

    screenX = s->x;
    screenY = s->y;
    FRAME_BIT_RAISE(s, X_FLIP);
    SpriteDraw_Emit(s);
    FRAME_BIT_LOWER(s, X_FLIP);
    SpriteDraw_Emit(s);

    s = &lift->s[LIFT_SLOT_HANDLE];
    s->x = screenX;
    s->y = handleY;
    linkY = handleY;
    FRAME_BIT_RAISE(s, X_FLIP);
    SpriteDraw_Emit(s);
    FRAME_BIT_LOWER(s, X_FLIP);
    SpriteDraw_Emit(s);

    s = &lift->s[LIFT_SLOT_CHAIN];

    for (; linkY > screenY; linkY -= 16) {
        s->x = screenX;
        s->y = linkY;
        SpriteDraw_Emit(s);
    }
}

void Lift_OnDestroy(struct TaskNode *t)
{
    LiftEntity *lift = TASK_PAYLOAD(t);
    VramHeap_Release(lift->s->tiles);
}
