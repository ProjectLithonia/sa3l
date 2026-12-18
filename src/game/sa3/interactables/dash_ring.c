#include "global.h"
#include "core.h"
#include "sprite.h"
#include "trig.h"
#include "malloc_vram.h"
#include "lib/m4a/m4a.h"
#include "game/interactables/platform_shared.h"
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
    /* 0x00 */ EntitySpawnRefCounter base;
    /* 0x0C */ SpriteInstance sprRingBack;
    /* 0x34 */ u8 pad34[0x10];
    /* 0x44 */ SpriteInstance sprRingFront;
    /* 0x6C */ u16 phase;
    /* 0x6E */ u16 phaseOffset;
    /* 0x70 */ u8 kind;
    /* 0x71 */ u8 launchType;
    /* 0x72 */ u8 speedScale;
    /* 0x73 */ u8 pad73;
    /* 0x74 */ u8 playerLaunched[SOLO_TEAM_SIZE];
    /* 0x76 */ s8 launchDirX[SOLO_TEAM_SIZE];
    /* 0x78 */ u16 launchTimer[SOLO_TEAM_SIZE];
    /* 0x7C */ s32 qWorldX;
    /* 0x80 */ s32 qWorldY;
    /* 0x84 */ PointS32 qLaunchVelocity[2];
} DashRingEntity;

void DashRing_TaskUpdate(void);
bool32 DashRing_HoldLaunchVelocity(PlayerActor *p, u8 i);
static bool32 DashRing_LaunchPlayer(PlayerActor *p, u8 i);
void DashRing_UpdateOscillation(void);
void DashRing_InitSprites(u8 type, SpriteInstance *s, SpriteInstance *s2);
void DashRing_OnDestroy(struct TaskNode *t);

void DashRing_CreateKind(u8 kind, EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(DashRing_TaskUpdate, sizeof(DashRingEntity), 0x2100, 0, DashRing_OnDestroy);
    DashRingEntity *ring = TASK_PAYLOAD(t);
    SpriteInstance *s = &ring->sprRingBack;
    SpriteInstance *s2 = &ring->sprRingFront;

    ring->base.regionX = regionX;
    ring->base.regionY = regionY;
    ring->base.placement = me;
    ring->base.savedPlacementX = me->x;
    ring->base.id = id;
    ring->kind = kind;
    ring->base.counter = 0;
    ring->playerLaunched[PLAYER_SLOT_A] = 0;
    ring->playerLaunched[PLAYER_SLOT_B] = 0;
    ring->launchTimer[PLAYER_SLOT_A] = 0;
    ring->launchTimer[PLAYER_SLOT_B] = 0;
    ring->qLaunchVelocity[0].x = 0;
    ring->qLaunchVelocity[0].y = 0;
    ring->qLaunchVelocity[1].x = 0;
    ring->qLaunchVelocity[1].y = 0;
    ring->launchDirX[PLAYER_SLOT_A] = 0;
    ring->launchDirX[PLAYER_SLOT_B] = 0;

#ifndef APPLY_ORIGINAL_BUGFIXES
    ring->qWorldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    ring->qWorldY = WORLD_FROM_REGION_TILE(me->y, regionY);
    ring->phaseOffset = PlatformShared_ComputePhase(kind, ring->qWorldX, ring->qWorldY, ring->base.placement);
#else
    ring->qWorldX = Q(WORLD_FROM_REGION_TILE(me->x, regionX));
    ring->qWorldY = Q(WORLD_FROM_REGION_TILE(me->y, regionY));
    ring->phaseOffset = PlatformShared_ComputePhase(kind, I(ring->qWorldX), I(ring->qWorldY), ring->base.placement);
#endif

    ring->phase = 0;
    ring->kind = kind;
    ring->launchType = me->params.rawParams[4];
    ring->speedScale = 4;

#ifndef APPLY_ORIGINAL_BUGFIXES
    // NOTE: Sets SpriteInstance position to world position, not screen pos
    s->x = ring->qWorldX;
    s->y = ring->qWorldY;
#else
    s->x = I(ring->qWorldX) - gCameraState.x;
    s->y = I(ring->qWorldY) - gCameraState.y;
#endif
    s2->x = s->x;
    s2->y = s->y;

    MARK_PLACEMENT_SPAWNED(me);

    DashRing_InitSprites(ring->launchType & 0xF, s, s2);
}

void DashRing_UpdatePlayers()
{
    u8 unused[0x8];
    s32 pindex = gStageData.playerIndex;
    s32 partnerIndex = (pindex + 1) & 0x1;
    DashRingEntity *ring = TASK_PAYLOAD(gRunningTask);
    u8 i;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = (i != 0) ? &gPlayers[partnerIndex] : &gPlayers[pindex];

        if (((p->identityBits.inputSource == 1) || (p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 4)) && !EntitiesManager_IsPlayerIntangible(p)) {
            if (ring->playerLaunched[i] == 1) {
                if ((ring->launchType & 0xF) > 2) {
                    if (ring->launchDirX[i] == -1) {
                        p->moveState |= MOVE_FLAG_FACING_LEFT;
                    } else if (ring->launchDirX[i] == +1) {
                        p->moveState &= ~MOVE_FLAG_FACING_LEFT;
                    }
                }

                DashRing_HoldLaunchVelocity(p, i);
            } else {
                DashRing_LaunchPlayer(p, i);
            }

            if (ring->launchTimer[i] != 0) {
                if ((u16)(ring->launchTimer[i] - 1) < 30) {
                    ring->launchTimer[i]--;

                    if (ring->launchTimer[i] > 30) {
                        ring->launchTimer[i] = 0;
                    }
                    continue;
                } else {
                    p->moveState &= ~(MOVE_FLAG_IGNORE_INPUT | MOVE_FLAG_SPECIAL_LOCOMOTION);
                }
            } else {
                p->moveState &= ~(MOVE_FLAG_IGNORE_INPUT | MOVE_FLAG_SPECIAL_LOCOMOTION);
            }
        }
    }
}

bool32 DashRing_HoldLaunchVelocity(PlayerActor *p, u8 i)
{
    DashRingEntity *ring = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &ring->sprRingBack;
    s16 worldX, worldY;

    worldX = I(ring->qWorldX);
    worldY = I(ring->qWorldY);

    if (ring->launchTimer[i] < 30) {
        p->qSpeedAirX = ring->qLaunchVelocity[i].x;
        p->qSpeedAirY = ring->qLaunchVelocity[i].y;

        if (!Player_HitboxOverlapsSprite(s, worldX, worldY, 0, p, 0)) {
            if (!(p->moveState & MOVE_FLAG_SPECIAL_LOCOMOTION)) {
                ring->launchTimer[i] = 0;
                ring->playerLaunched[i] = 0;
                p->moveState &= ~MOVE_FLAG_SPECIAL_LOCOMOTION;
                return 0;
            }
        }
    }

    return 1;
}

static bool32 DashRing_LaunchPlayer(PlayerActor *p, u8 i)
{
    s32 speedExp = 9;
    bool32 launched = 0;
    DashRingEntity *ring = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &ring->sprRingBack;
    s16 worldX, worldY;

    worldX = I(ring->qWorldX);
    worldY = I(ring->qWorldY);

    if (Player_HitboxOverlapsSprite(s, worldX, worldY, 0, p, 0) == 1) {
        if (!(p->moveState & MOVE_FLAG_TAG_SUMMONED)) {
            PlayerTag_AbortCharge(p);
        }

        if (p->moveState & MOVE_FLAG_SPECIAL_LOCOMOTION) {
            p->moveState &= ~MOVE_FLAG_SPECIAL_LOCOMOTION;
            return FALSE;
        }

        p->identityBits.launchedIntoAir = 1;
        launched = TRUE;

        switch ((ring->launchType & 0xF) - 1) {
            case 0: {
                p->identityBits.prevAnimState = PAS_RESET;
                PlayerState_AssignHandler(p, PlayerGimmick_EnterDashRingUp);
                p->qSpeedAirY = -(ring->speedScale << speedExp);
                p->qSpeedAirX = 0;
                p->qWorldX = ring->qWorldX;
                // p->qWorldY = ring->qWorldY;
                p->rotation = 0x40;
            } break;

            case 1: {
                PlayerState_AssignHandler(p, PlayerGimmick_EnterDashRingDown);
                p->qSpeedAirY = +(ring->speedScale << speedExp);
                p->qSpeedAirX = 0;
                p->qWorldX = ring->qWorldX;
                // p->qWorldY = ring->qWorldY;
                p->rotation = 0xC0;
            } break;

            case 3: {
                PlayerState_AssignHandler(p, PlayerGimmick_EnterDashRingSideways);
                p->moveState |= MOVE_FLAG_FACING_LEFT;
                ring->launchDirX[i] = -1;
                p->qSpeedAirX = -(ring->speedScale << speedExp);
                p->qSpeedAirY = 0;
                // p->qWorldX = ring->qWorldX;
                p->qWorldY = ring->qWorldY;
                p->rotation = 0x80;
            } break;

            case 7: {
                PlayerState_AssignHandler(p, PlayerGimmick_EnterDashRingSideways);
                p->moveState &= ~MOVE_FLAG_FACING_LEFT;
                ring->launchDirX[i] = +1;
                p->qSpeedAirX = +(ring->speedScale << speedExp);
                p->qSpeedAirY = 0;
                // p->qWorldX = ring->qWorldX;
                p->qWorldY = ring->qWorldY;
                p->rotation = 0;
            } break;

            case 4: {
                PlayerState_AssignHandler(p, PlayerGimmick_EnterDashRingSideways);
                p->moveState |= MOVE_FLAG_FACING_LEFT;
                ring->launchDirX[i] = -1;
                p->qSpeedAirY = -(ring->speedScale << speedExp);
                p->qSpeedAirX = -(ring->speedScale << speedExp);
                p->qWorldX = ring->qWorldX;
                p->qWorldY = ring->qWorldY;
                p->rotation = 0x60;
            } break;

            case 5: {
                PlayerState_AssignHandler(p, PlayerGimmick_EnterDashRingDown);
                p->moveState |= MOVE_FLAG_FACING_LEFT;
                ring->launchDirX[i] = -1;
                p->qSpeedAirY = +(ring->speedScale << speedExp);
                p->qSpeedAirX = -(ring->speedScale << speedExp);
                p->qWorldX = ring->qWorldX;
                p->qWorldY = ring->qWorldY;
                p->rotation = 0xA0;
            } break;

            case 8: {
                PlayerState_AssignHandler(p, PlayerGimmick_EnterDashRingSideways);
                p->moveState &= ~MOVE_FLAG_FACING_LEFT;
                ring->launchDirX[i] = +1;
                p->qSpeedAirY = -(ring->speedScale << speedExp);
                p->qSpeedAirX = +(ring->speedScale << speedExp);
                p->qWorldX = ring->qWorldX;
                p->qWorldY = ring->qWorldY;
                p->rotation = 0x20;
            } break;

            case 9: {
                PlayerState_AssignHandler(p, PlayerGimmick_EnterDashRingDown);
                p->moveState &= ~MOVE_FLAG_FACING_LEFT;
                ring->launchDirX[i] = +1;
                p->qSpeedAirY = +(ring->speedScale << speedExp);
                p->qSpeedAirX = +(ring->speedScale << speedExp);
                p->qWorldX = ring->qWorldX;
                p->qWorldY = ring->qWorldY;
                p->rotation = 0xE0;
            } break;
        }

        if (ring->launchDirX[i] != 0) {
            p->qSpeedGround = -p->qSpeedGround;
        }

        p->stateFn(p);
        PlayerSfx_Start(p, SFX_DASH_RING);

        ring->qLaunchVelocity[i].x = p->qSpeedAirX;
        ring->qLaunchVelocity[i].y = p->qSpeedAirY;
        ring->playerLaunched[i] = 1;
        ring->launchTimer[i] = 30;
    }

    if (launched) {
        return TRUE;
    } else {
        return FALSE;
    }
}

void DashRing_UpdateOscillation(void)
{
    DashRingEntity *ring = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = ring->base.placement;
    SpriteInstance *s = &ring->sprRingBack;
    s32 qLeft, qTop;
    s32 qRight, qBottom;
    s32 qWidth, qHeight;

    qLeft = Q(WORLD_FROM_REGION_TILE(ring->base.savedPlacementX, ring->base.regionX));
    qTop = Q(WORLD_FROM_REGION_TILE(me->y, ring->base.regionY));

    ring->phase = ((gStageData.timer * ring->speedScale) + ring->phaseOffset) & 0x3FF;

    qTop = qTop + Q(me->params.signedParams[1] * TILE_WIDTH);
    qHeight = Q(me->params.rawParams[3] * (TILE_WIDTH / 2));
    qLeft = qLeft + Q(me->params.signedParams[0] * TILE_WIDTH);
    qWidth = Q(me->params.rawParams[2] * (TILE_WIDTH / 2));
    qRight = qLeft + qWidth;
    qBottom = qTop + qHeight;

#ifndef NON_MATCHING
    // TODO: Fake-match
    {
        s32 v = ((SIN(ring->phase) * qWidth) >> 14);
        register s32 res;
        if (ring->kind & 0x2) {
            res = qRight - v;
        } else {
            asm("");
            res = qRight + v;
        }
        ring->qWorldX = res;
    }

    {
        s32 *qy = &ring->qWorldY;
        s32 v = ((qHeight * SIN(ring->phase)) >> 14);
        if (ring->kind & 0x1) {
            *qy = qBottom - v;
        } else {
            asm("");
            *qy = qBottom + v;
        }
    }
#else
    ring->qWorldX = ({
        s32 v = ((SIN(ring->phase) * qWidth) >> 14);
        (ring->kind & 0x2) ? (qRight - v) : (qRight + v);
    });

    ring->qWorldY = ({
        s32 v = ((qHeight * SIN(ring->phase)) >> 14);
        (ring->kind & 0x1) ? (qBottom - v) : (qBottom + v);
    });
#endif
}

void DashRing_InitSprites(u8 type, SpriteInstance *s, SpriteInstance *s2)
{
    u32 mask = 0;
    void *tiles;

    switch (type) {
        case 2:
            mask = FRAME_BIT_FIELD(Y_FLIP, 1);
            // FALLTHROUGH!!!
        case 0:
        case 1:
        case 3:
        case 7:
        case 11:
        case 12:
        case 13:
        case 14:
        case 15: {
            // TODO: Remove direct VramHeap_Acquire call!
            tiles = VramHeap_Acquire(ANIM_TILE_BUDGET_VARIANT(ANIMATION_DASH_RING, 2) + ANIM_TILE_BUDGET_VARIANT(ANIMATION_DASH_RING, 3));
            s->tiles = tiles;
            tiles += ANIM_TILE_BUDGET_VARIANT(ANIMATION_DASH_RING, 2) * TILE_SIZE_4BPP;
            s2->tiles = tiles;
            s->variant = 2;
            s2->variant = 3;
        } break;

        case 4:
            mask = FRAME_BIT_FIELD(X_FLIP, 1);
            // FALLTHROUGH!!!
        case 8: {
            // TODO: Remove direct VramHeap_Acquire call!
            tiles = VramHeap_Acquire(ANIM_TILE_BUDGET_VARIANT(ANIMATION_DASH_RING, 0) + ANIM_TILE_BUDGET_VARIANT(ANIMATION_DASH_RING, 1));
            s->tiles = tiles;
            tiles += ANIM_TILE_BUDGET_VARIANT(ANIMATION_DASH_RING, 0) * TILE_SIZE_4BPP;
            s2->tiles = tiles;
            s->variant = 0;
            s2->variant = 1;
        } break;

        case 5:
        case 6:
        case 9:
        case 10: {
            // TODO: Remove direct VramHeap_Acquire call!
            tiles = VramHeap_Acquire(ANIM_TILE_BUDGET_VARIANT(ANIMATION_DASH_RING, 4) + ANIM_TILE_BUDGET_VARIANT(ANIMATION_DASH_RING, 5));
            s->tiles = tiles;
            tiles += ANIM_TILE_BUDGET_VARIANT(ANIMATION_DASH_RING, 4) * TILE_SIZE_4BPP;
            s2->tiles = tiles;
            s->variant = 4;
            s2->variant = 5;

            if (type & 0x2) {
                // TODO/BUG?: Does not OR 'mask' value
                mask = FRAME_BIT_FIELD(Y_FLIP, 1);
            }
            if (!(type & 0x4)) {
                mask |= FRAME_BIT_FIELD(X_FLIP, 1);
            }
        } break;
    }

    s->animId = ANIMATION_DASH_RING;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(12);
    s->scriptPos = 0;
    s->qFrameTimer = Q(0);
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;

    s2->animId = ANIMATION_DASH_RING;
    s2->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s2->scriptPos = 0;
    s2->qFrameTimer = Q(0);
    s2->lastVariantId = -1;
    s2->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s2->paletteSlot = 0;
    s2->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;

    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1) | mask;
    s2->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1) | mask;

    SpriteAnim_Step(s);
    SpriteAnim_Step(s2);
}

void DashRing_Display(void)
{
    DashRingEntity *ring = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &ring->sprRingBack;
    SpriteInstance *s2 = &ring->sprRingFront;
    EntityPlacement *me = ring->base.placement;
    s16 worldX, worldY;
    s16 i;

    worldX = WORLD_FROM_REGION_TILE(ring->base.savedPlacementX, ring->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, ring->base.regionY);

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        MARK_PLACEMENT_PENDING(me, ring->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    } else {
        s->x = I(ring->qWorldX) - gCameraState.x;
        s->y = I(ring->qWorldY) - gCameraState.y;
        s2->x = s->x;
        s2->y = s->y;
        SpriteDraw_Emit(s);
        SpriteDraw_Emit(s2);
    }
}

void DashRing_CreateKindA(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { DashRing_CreateKind(0, me, regionX, regionY, id); }

void DashRing_CreateKindB(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { DashRing_CreateKind(1, me, regionX, regionY, id); }

void DashRing_OnDestroy(struct TaskNode *t)
{
    u32 p1Index = gStageData.playerIndex;
    u32 p2Index = ((gStageData.playerIndex + 1) % 2u);
    u8 i;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = (i != 0) ? &gPlayers[p2Index] : &gPlayers[p1Index];
        p->moveState &= ~(MOVE_FLAG_IGNORE_INPUT | MOVE_FLAG_SPECIAL_LOCOMOTION);
    }

    {
        DashRingEntity *ring = TASK_PAYLOAD(t);
        VramHeap_Release(ring->sprRingBack.tiles);
    }
}

void DashRing_TaskUpdate(void)
{
    DashRing_UpdatePlayers();
    DashRing_UpdateOscillation();
    DashRing_Display();
}