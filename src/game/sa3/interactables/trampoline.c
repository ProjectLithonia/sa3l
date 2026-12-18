#include "global.h"
#include "malloc_vram.h"
#include "task.h"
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

#include "game/interactables/platform_shared.h"

#define TRAMPOLINE_REBOUND_MIN Q(3)
#define TRAMPOLINE_REBOUND_MAX Q(8)

typedef struct {
    /* 0x00 */ PlatformMover common;
    /* 0x2C */ SpriteInstance s;
    /* 0x54 */ u8 pad54[4];
} TrampolineEntity;

static bool32 Trampoline_UpdatePlayerSpeed(void);
static u8 Trampoline_UpdatePlayers(void);
void Trampoline_TaskMain(void);
static void Trampoline_InitSprite(SpriteInstance *);
void Trampoline_OnDestroy(struct TaskNode *);

static void Trampoline_Create(u8 kind, EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(Trampoline_TaskMain, sizeof(TrampolineEntity), 0x2100, 0, Trampoline_OnDestroy);
    TrampolineEntity *trampoline = TASK_PAYLOAD(t);
    SpriteInstance *s = &trampoline->s;
    s32 qLeft, qTop, qMiddleX, qMiddleY;
    s32 qHalfWidth, qHalfHeight;
    s32 qWorldX, qWorldY;
    u8 i;

    trampoline->common.base.regionX = regionX;
    trampoline->common.base.regionY = regionY;
    trampoline->common.base.placement = me;
    trampoline->common.base.savedPlacementX = me->x;
    trampoline->common.base.id = id;
    qWorldX = Q(WORLD_FROM_REGION_TILE(me->x, regionX));
    trampoline->common.qWorldX = qWorldX;
    qWorldY = Q(WORLD_FROM_REGION_TILE(me->y, regionY));
    trampoline->common.qWorldY = qWorldY;

    trampoline->common.phase = PlatformShared_ComputePhase(kind, I(qWorldX), I(qWorldY), me);
    trampoline->common.kind = kind;

    for (i = 0; (i < 6); i++) {
        if (BIT_EXTRACT(me->params.rawParams[4], i))
            break;
    }

    trampoline->common.speedMultiplier = i + 1;

    qTop = qWorldY + Q(me->params.signedParams[1] * TILE_WIDTH);
    qHalfHeight = Q(me->params.rawParams[3] * (TILE_WIDTH / 2));
    qLeft = qWorldX + Q(me->params.signedParams[0] * TILE_WIDTH);
    qHalfWidth = Q(me->params.rawParams[2] * (TILE_WIDTH / 2));

    trampoline->common.qExtentY = qHalfHeight;
    trampoline->common.qExtentX = qHalfWidth;
    trampoline->common.qCenterX = qLeft + qHalfWidth;
    trampoline->common.qCenterY = qTop + qHalfHeight;

    s->x = I(trampoline->common.qWorldX);
    s->y = I(trampoline->common.qWorldY);
    MARK_PLACEMENT_SPAWNED(me);

    Trampoline_InitSprite(s);
}

static bool32 Trampoline_UpdatePlayerSpeed(void)
{
    u8 contactMask = Trampoline_UpdatePlayers();
    TrampolineEntity *trampoline = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &trampoline->s;
    s32 qSpeedAirY;
    u8 i;

    if (contactMask & 0x80) {
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            PlayerActor *p = PLAYER_FROM_SLOT_B(i);

            // TODO: Is there a reason for not saying BIT_EXTRACT(r1, i)?
            if (!BIT_EXTRACT(~contactMask, i)) {
                qSpeedAirY = ABS(p->qSpeedAirY);

                PlayerCollision_DetachFromSprite(s, p);

                p->identityBits.launchedIntoAir = 1;
                PlayerState_AssignHandler(p, PlayerGimmick_LaunchFromTrampoline);

                p->qSpeedAirY = qSpeedAirY + (qSpeedAirY >> 3);

                CLAMP_IN_PLACE_HIGH_THEN_LOW(p->qSpeedAirY, TRAMPOLINE_REBOUND_MIN, TRAMPOLINE_REBOUND_MAX);

                p->qSpeedAirY = -p->qSpeedAirY;

                PlayerSfx_Start(p, SFX_TRAMPOLINE);
            }
        }

        s->animId = ANIMATION_TRAMPOLINE;
        s->variant = 1;
        s->lastAnimId = -1;
        s->lastVariantId = -1;
    }

    return TRUE;
}

static u8 Trampoline_UpdatePlayers(void)
{
    u8 result = 0;
    TrampolineEntity *trampoline = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &trampoline->s;
    s32 qWorldX = trampoline->common.qWorldX;
    s32 qWorldY = trampoline->common.qWorldY;
    u8 i;

    PlatformShared_UpdatePosition(&trampoline->common);

    // TODO: Why?
    qWorldX -= trampoline->common.qWorldX;
    qWorldY -= trampoline->common.qWorldY;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = PLAYER_FROM_SLOT_B(i);

        if ((p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s)) {
            s32 qY;
            p->qWorldX -= qWorldX;
            qY = (p->qWorldY + Q(2));
            p->qWorldY = qY - qWorldY;

            BIT_RAISE(result, i);
        }

        if (!EntitiesManager_IsPlayerIntangible(p)) {
            s32 qSpeedAirY = p->qSpeedAirY;
            u32 mask = Player_CollideSolidSprite(s, I(trampoline->common.qWorldX), I(trampoline->common.qWorldY), p, 0);

            if (mask & 0x10000) {
                if (qSpeedAirY > TRAMPOLINE_REBOUND_MIN) {
                    result |= 0x80;
                }

                p->qWorldY += Q((s8)mask);

                BIT_RAISE(result, i);
            }
        }
    }

    return result;
}

static void Trampoline_UpdateAnimation(void)
{
    TrampolineEntity *trampoline = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &trampoline->s;
    EntityPlacement *me = trampoline->common.base.placement;
    s32 qMiddleX = trampoline->common.qCenterX;
    s32 qMiddleY = trampoline->common.qCenterY;

    s->x = I(trampoline->common.qWorldX) - gCameraState.x;
    s->y = I(trampoline->common.qWorldY) - gCameraState.y;

    if (!EntitiesManager_IsWorldOrScreenPtActive(qMiddleX, qMiddleY, s->x, s->y)) {
        MARK_PLACEMENT_PENDING(me, trampoline->common.base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    } else if (SpriteAnim_Step(s) == ANIM_STEP_FINISHED) {
        if (s->variant != 0) {
            SpriteDraw_Emit(s);
            s->animId = ANIMATION_TRAMPOLINE;
            s->variant = 0;
            s->lastAnimId = -1;
            s->lastVariantId = -1;
            return;
        }
    }
    SpriteDraw_Emit(s);
}

void Trampoline_CreateA(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { Trampoline_Create(0, me, regionX, regionY, id); }

void Trampoline_CreateB(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { Trampoline_Create(3, me, regionX, regionY, id); }

void Trampoline_OnDestroy(struct TaskNode *t)
{
    TrampolineEntity *trampoline = TASK_PAYLOAD(t);
    VramHeap_Release(trampoline->s.tiles);
}

void Trampoline_TaskMain(void)
{
    if (Trampoline_UpdatePlayerSpeed() == TRUE) {
        Trampoline_UpdateAnimation();
    }
}

static void Trampoline_InitSprite(SpriteInstance *s)
{
    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_TRAMPOLINE);
    s->animId = ANIMATION_TRAMPOLINE;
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