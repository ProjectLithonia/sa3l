#include <string.h> // memcpy
#include "global.h"
#include "malloc_vram.h"
#include "task.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ u8 isXFlipped;
    /* 0x35 */ u8 isHoldingPlayer;
    /* 0x36 */ u8 windupFrame;
    /* 0x37 */ u8 pad37;
    /* 0x38 */ PlayerActor *launchTarget;
} BouncyBarEntity; /* size: 0x3C */

static void BouncyBar_InitSprite(SpriteInstance *, u8);
static void BouncyBar_TaskIdle(void);
static void BouncyBar_TaskLaunch(void);
static void BouncyBar_OnDestroy(struct TaskNode *);
static void BouncyBar_UpdateSprite(void);

extern u8 kBouncyBarCoilOffsets[11];

#define BOUNCY_BAR_LAUNCH_SPEED Q(7.5)

void BouncyBar_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(BouncyBar_TaskIdle, sizeof(BouncyBarEntity), 0x2100, 0, BouncyBar_OnDestroy);
    BouncyBarEntity *bar = TASK_PAYLOAD(t);
    SpriteInstance *s = &bar->s;

    bar->base.regionX = regionX;
    bar->base.regionY = regionY;
    bar->base.placement = me;
    bar->base.savedPlacementX = me->x;
    bar->base.id = id;

    bar->isXFlipped = BIT_EXTRACT(me->params.rawParams[4], 0);
    bar->launchTarget = NULL;
    bar->windupFrame = 0;
    bar->isHoldingPlayer = 0;

    s->x = WORLD_FROM_REGION_TILE(me->x, regionX);
    s->y = WORLD_FROM_REGION_TILE(me->y, regionY);

    MARK_PLACEMENT_SPAWNED(me);

    BouncyBar_InitSprite(s, bar->isXFlipped);
}

static void BouncyBar_TaskIdle(void)
{
    BouncyBarEntity *bar = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &bar->s;
    EntityPlacement *me = bar->base.placement;
    s32 worldX, worldY;
    s32 i;

    worldX = WORLD_FROM_REGION_TILE(bar->base.savedPlacementX, bar->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, bar->base.regionY);

    if (bar->windupFrame > 0) {
        bar->windupFrame--;
    }

    if (bar->isHoldingPlayer == 0) {
        for (i = 0; i < 2; i++) {
            PlayerActor *p;

            if (bar->isHoldingPlayer == 0) {
                p = PLAYER_FROM_SLOT_A(i);

                if (((p->identityBits.inputSource == 1) || (p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 4)) && !EntitiesManager_IsPlayerIntangible(p)) {
                    if (((p->stateFn != PlayerMp_StateTeleportAwaitSync) && (p->stateFn != PlayerMp_StateTeleportCountdown))
                        && ((bar->launchTarget != p) || (bar->windupFrame == 0))) {
                        if (p->identityBits.animPattern == 1) {
                            s->y += Q(16. / 256.);
                        }

                        if (Player_HitboxOverlapsSprite(s, worldX, worldY, 0, p, 0)) {
                            if (s->variant == 0) {
                                s->variant = 1;
                            }

                            if (bar->isXFlipped) {
                                p->qWorldX = Q(worldX + 16);
                                p->moveState |= MOVE_FLAG_FACING_LEFT;
                            } else {
                                p->qWorldX = Q(worldX - 16);
                                p->moveState &= ~MOVE_FLAG_FACING_LEFT;
                            }

                            p->qWorldY = Q(worldY + 20);

                            PlayerState_AssignHandler(p, PlayerGimmick_GrabBouncyBar);
                            bar->launchTarget = p;

                            bar->windupFrame = 0;
                            bar->isHoldingPlayer = 1;

                            PlayerSfx_Start(p, SFX_BOUNCY_BAR);

                            gRunningTask->entryFn = BouncyBar_TaskLaunch;
                        }

                        if (p->identityBits.animPattern == 1) {
                            s->y -= Q(16. / 256.);
                        }
                    }
                }
            }
        }

        BouncyBar_UpdateSprite();
    }
}

static void BouncyBar_TaskLaunch(void)
{
    BouncyBarEntity *bar;
    EntityPlacement *me;
    PlayerActor *activePlayer;
    s32 worldX, worldY;
    u8 windupOffsets[11];
    s32 offset;
    memcpy(windupOffsets, kBouncyBarCoilOffsets, sizeof(windupOffsets));

    bar = TASK_PAYLOAD(gRunningTask);
    me = bar->base.placement;
    activePlayer = bar->launchTarget;

    BouncyBar_UpdateSprite();

    if ((activePlayer->stateFn != PlayerGimmick_StateBouncyBarHold) || EntitiesManager_IsPlayerIntangible(activePlayer)) {
        bar->isHoldingPlayer = 0;
        gRunningTask->entryFn = BouncyBar_TaskIdle;
    } else {
        worldX = WORLD_FROM_REGION_TILE(bar->base.savedPlacementX, bar->base.regionX);
        worldY = WORLD_FROM_REGION_TILE(me->y, bar->base.regionY);

        if (bar->isXFlipped) {
            activePlayer->qWorldX = Q(worldX + 16);
        } else {
            activePlayer->qWorldX = Q(worldX - 16);
        }

        offset = windupOffsets[bar->windupFrame] + 20;
        activePlayer->qWorldY = Q(worldY + offset);

        if (++bar->windupFrame < ARRAY_COUNT(windupOffsets) - 1) {
            return;
        }

        PlayerState_AssignHandler(activePlayer, PlayerGimmick_EnterBouncyBarLaunch);
        activePlayer->qSpeedAirX = 0;
        activePlayer->qSpeedAirY = -BOUNCY_BAR_LAUNCH_SPEED;
        bar->isHoldingPlayer = 0;
        gRunningTask->entryFn = BouncyBar_TaskIdle;
    }
}

static void BouncyBar_UpdateSprite(void)
{
    BouncyBarEntity *bar = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &bar->s;
    EntityPlacement *me = bar->base.placement;
    s16 worldX, worldY;

    worldX = WORLD_FROM_REGION_TILE(bar->base.savedPlacementX, bar->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, bar->base.regionY);

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        MARK_PLACEMENT_PENDING(me, bar->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    } else {
        s->x = worldX - gCameraState.x;
        s->y = worldY - gCameraState.y;

        if (((u16)SpriteAnim_Step(s) == ANIM_STEP_FINISHED) && (s->variant == 1)) {
            s->variant = 0;
        }

        SpriteDraw_Emit(s);
    }
}

static void BouncyBar_OnDestroy(struct TaskNode *t)
{
    BouncyBarEntity *bar = TASK_PAYLOAD(t);
    VramHeap_Release(bar->s.tiles);
}

static void BouncyBar_InitSprite(SpriteInstance *s, u8 isXFlipped)
{
    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_BOUNCY_BAR);
    s->animId = ANIMATION_BOUNCY_BAR;
    s->variant = 0;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);

    if (!isXFlipped) {
        s->frameFlags |= FRAME_BIT_MASK_X_FLIP;
    }

    SpriteAnim_Step(s);
}