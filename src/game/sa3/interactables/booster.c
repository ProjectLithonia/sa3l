#include "global.h"
#include "malloc_vram.h"
#include "sprite.h"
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
    /* 0x34 */ u8 kind;
    /* 0x35 */ u8 isXFlipped;
    /* 0x36 */ u8 isYFlipped;
} BoosterEntity; /* size: 0x38 */

enum BoosterKind {
    BOOSTER_KIND_STANDARD = 0,
    BOOSTER_KIND_TILT_RIGHT_SHALLOW = 1,
    BOOSTER_KIND_TILT_LEFT_SHALLOW = 2,
    BOOSTER_KIND_TILT_RIGHT_STEEP = 3,
    BOOSTER_KIND_TILT_LEFT_STEEP = 4,
    BOOSTER_KIND_WALL = 5,
};

void Booster_TaskMain(void);
static void Booster_UpdateSprite(void);
static void Booster_InitSprite(u8 kind, u8 xFlip, u8 yFlip, SpriteInstance *s);
void Booster_OnDestroy(struct TaskNode *t);

void Booster_Create(u8 kind, EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(Booster_TaskMain, sizeof(BoosterEntity), 0x2100, 0, Booster_OnDestroy);
    BoosterEntity *booster = TASK_PAYLOAD(t);
    SpriteInstance *s = &booster->s;

    booster->base.regionX = regionX;
    booster->base.regionY = regionY;
    booster->base.placement = me;
    booster->base.savedPlacementX = me->x;
    booster->base.id = id;
    booster->kind = kind;

    booster->isXFlipped = me->params.rawParams[4] & 1;
    booster->isYFlipped = (me->params.rawParams[4] >> 1) & 1;

    s->x = WORLD_FROM_REGION_TILE(me->x, regionX);
    s->y = WORLD_FROM_REGION_TILE(me->y, regionY);
    MARK_PLACEMENT_SPAWNED(me);

    Booster_InitSprite(kind, booster->isXFlipped, booster->isYFlipped, s);
}

void Booster_TaskMain(void)
{
    BoosterEntity *booster = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &booster->s;
    EntityPlacement *me = booster->base.placement;
    s16 worldX, worldY;
    s16 qGroundSpeed;
    s16 i;

    worldX = WORLD_FROM_REGION_TILE(booster->base.savedPlacementX, booster->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, booster->base.regionY);

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p;

        if ((ACTIVE_PLAY_MODE == PLAY_MODE_MP_ONE_CART) && (i != 0)) {
            continue;
        }

        p = PLAYER_FROM_SLOT_A(i);

        if ((p->identityBits.inputSource == 1) || (p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 4)) {
            if (!EntitiesManager_IsPlayerIntangible(p)) {
                if (p->moveState & MOVE_FLAG_IN_AIR) {
                    continue;
                }

                if (!Player_HitboxOverlapsSprite(s, worldX, worldY, 0, p, 0)) {
                    continue;
                }

                PlayerSfx_Start(p, SFX_SPEED_BOOSTER);

                p->reserved99 = 0;
                p->qLookShiftY = Q(0);

                if ((ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) && (p->teamAbilities & 0x1) && !(p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED)) {
                    PlayerBoost_Activate(p);

                    qGroundSpeed = Q(12);
                } else {
                    qGroundSpeed = Q(9.5);
                }

                if (booster->isXFlipped != 0) {
                    qGroundSpeed = -qGroundSpeed;
                }

                if (booster->isYFlipped != 0) {
                    qGroundSpeed = -qGroundSpeed;
                }

                if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                    qGroundSpeed = -qGroundSpeed;
                }

                if (p->qSpeedGround < Q(0)) {
                    if (qGroundSpeed < Q(0)) {
                        if (p->qSpeedGround > qGroundSpeed) {
                            p->qSpeedGround = qGroundSpeed;
                        }
                    } else {
                        p->moveState &= ~MOVE_FLAG_FACING_LEFT;
                        p->qSpeedGround = qGroundSpeed;
                    }
                } else if (qGroundSpeed < Q(0)) {
                    p->moveState |= MOVE_FLAG_FACING_LEFT;
                    p->qSpeedGround = qGroundSpeed;
                } else {
                    if (p->qSpeedGround < qGroundSpeed) {
                        p->qSpeedGround = qGroundSpeed;
                    }
                }

                if (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
                    PlayerState_TagChargedGround(p);
                } else if (p->identityBits.animState == PAS_ROLL) {
                    Player_EnterRoll(p);
                } else {
                    Player_EnterWalk(p);
                }
            }
        }
    }

    Booster_UpdateSprite();
}

static void Booster_InitSprite(u8 kind, u8 xFlip, u8 yFlip, SpriteInstance *s)
{
    u32 mask = 0;

    // Since the wall-mounted booster is rotated by 90 degrees
    // it needs a different way of flipping the graphics
    if (yFlip != 0) {
        mask |= (kind == BOOSTER_KIND_WALL) ? FRAME_BIT_MASK_X_FLIP : FRAME_BIT_MASK_Y_FLIP;
    }

    if (xFlip != 0) {
        mask |= (kind == BOOSTER_KIND_WALL) ? FRAME_BIT_MASK_Y_FLIP : FRAME_BIT_MASK_X_FLIP;
    }

    // TODO: s->tiles = ANIM_VRAM_RESERVE(ANIMATION_BOOSTER);
    s->tiles = VramHeap_Acquire(20);
    s->animId = ANIMATION_BOOSTER;

    if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
        s->variant = kind;
    } else {
        s->variant = 0;
        mask |= FRAME_BIT_MASK_MOSAIC;
    }

    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = mask | FRAME_BIT_FIELD(PRIORITY, 1);
}

static void Booster_UpdateSprite(void)
{
    BoosterEntity *booster = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &booster->s;
    EntityPlacement *me = booster->base.placement;
    s16 worldX, worldY;

    worldX = WORLD_FROM_REGION_TILE(booster->base.savedPlacementX, booster->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, booster->base.regionY);

    s->x = worldX - gCameraState.x;
    s->y = worldY - gCameraState.y;

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        MARK_PLACEMENT_PENDING(me, booster->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    } else {
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void Booster_CreateDefault(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    Booster_Create(BOOSTER_KIND_STANDARD, me, regionX, regionY, id);
}

void Booster_CreateTiltRightSmall(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    Booster_Create(BOOSTER_KIND_TILT_RIGHT_SHALLOW, me, regionX, regionY, id);
}

void Booster_CreateTiltRightBig(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    Booster_Create(BOOSTER_KIND_TILT_RIGHT_STEEP, me, regionX, regionY, id);
}

void Booster_CreateTiltLeftSmall(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    Booster_Create(BOOSTER_KIND_TILT_LEFT_SHALLOW, me, regionX, regionY, id);
}

void Booster_CreateTiltLeftBig(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    Booster_Create(BOOSTER_KIND_TILT_LEFT_STEEP, me, regionX, regionY, id);
}

void Booster_CreateWall(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { Booster_Create(BOOSTER_KIND_WALL, me, regionX, regionY, id); }

void Booster_OnDestroy(struct TaskNode *t)
{
    BoosterEntity *booster = TASK_PAYLOAD(t);
    VramHeap_Release(booster->s.tiles);
}