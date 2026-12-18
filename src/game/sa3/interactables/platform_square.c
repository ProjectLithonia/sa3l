#include "global.h"
#include "task.h"
#include "malloc_vram.h"
#include "game/game_over.h"
#include "game/shared/entities_manager.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/zones.h"

typedef struct {
    /* 0x00*/ EntitySpawnRef base;
    /* 0x0C */ s32 qWorldX;
    /* 0x10 */ s32 qWorldY;
    /* 0x14 */ s16 qSpeedY;
    ;
    /* 0x14 */ u8 riderMask;
    ;
    /* 0x18 */ PlayerActor *riders[SOLO_TEAM_SIZE];
    /* 0x20 */ SpriteInstance s;
    /* 0x48 */ u8 pad48[0x8];
} PlatformSquareEntity; /* 0x50 */

void PlatformSquare_TaskAwaitRider(void);
void PlatformSquare_TaskRising(void);
void PlatformSquare_TaskBobbing(void);
// TODO: Maybe return type is bool8?
u8 PlatformSquare_CollidePlayer(PlayerActor *, u8);
void PlatformSquare_Display(PlatformSquareEntity *);
void PlatformSquare_OnDestroy(struct TaskNode *);

void PlatformSquare_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(PlatformSquare_TaskAwaitRider, sizeof(PlatformSquareEntity), 0x2100, 0, PlatformSquare_OnDestroy);
    PlatformSquareEntity *platform = TASK_PAYLOAD(t);
    SpriteInstance *s;
    s32 worldX, worldY;
    AnimIndex anim;

    platform->base.regionX = regionX;
    platform->base.regionY = regionY;
    platform->base.placement = me;
    platform->base.meXAlt = me->x;
    platform->base.idAlt = id;

    worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    platform->qWorldX = Q(worldX);
    worldY = WORLD_FROM_REGION_TILE(me->y, regionY);
    platform->qWorldY = Q(worldY);

    platform->riders[0] = &gPlayers[gStageData.playerIndex];
    platform->riders[1] = &gPlayers[platform->riders[0]->identityBits.partnerIndex];
    platform->riderMask = 0;
    platform->qSpeedY = 0;

    MARK_PLACEMENT_SPAWNED(me);

    s = &platform->s;
    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_PLATFORM_BONUS);
    if (gStageData.act == ACT_SLOT_BONUS_ENEMIES) {
        s->animId = ANIMATION_PLATFORM_BONUS;
        s->variant = 0;
    } else {
        s->animId = ANIMATION_PLATFORM_TS;
        s->variant = 0;
    }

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

void PlatformSquare_TaskAwaitRider(void)
{
    PlatformSquareEntity *platform = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = platform->base.placement;
    s16 worldX, worldY;
    u8 riderMask;

    worldX = I(platform->qWorldX);
    worldY = I(platform->qWorldY);

    riderMask = PlatformSquare_CollidePlayer(platform->riders[0], 0);
    riderMask |= PlatformSquare_CollidePlayer(platform->riders[1], 1);

    if (riderMask) {
        gRunningTask->entryFn = PlatformSquare_TaskRising;
    }

    if (!EntitiesManager_IsWorldOrScreenPtActive(worldX, worldY, worldX - gCameraState.x, worldY - gCameraState.y)) {
        MARK_PLACEMENT_PENDING(me, platform->base.meXAlt);
        Tasks_Kill(gRunningTask);
        return;
    } else {
        platform->riderMask = riderMask;
        PlatformSquare_Display(platform);
    }
}

void PlatformSquare_TaskRising(void)
{
    PlatformSquareEntity *platform = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = platform->base.placement;
    s16 worldX, worldY;
    u8 riderMask;
    worldX = I(platform->qWorldX);
    // TODO: Was this supposed to be - Q(1.5)?
    worldY = I(platform->qWorldY -= Q(1.5));

    riderMask = PlatformSquare_CollidePlayer(platform->riders[0], 0);
    riderMask |= PlatformSquare_CollidePlayer(platform->riders[1], 1);

    if (!Water_ContainsPoint(worldX, worldY - 16, NULL)) {
        platform->qSpeedY = -Q(0.5);
        gRunningTask->entryFn = PlatformSquare_TaskBobbing;
    }

    if (!EntitiesManager_IsWorldOrScreenPtActive(worldX, worldY, worldX - gCameraState.x, worldY - gCameraState.y)) {
        MARK_PLACEMENT_PENDING(me, platform->base.meXAlt);
        Tasks_Kill(gRunningTask);
        return;
    } else {
        platform->riderMask = riderMask;
        PlatformSquare_Display(platform);
    }
}

void PlatformSquare_TaskBobbing(void)
{
    PlatformSquareEntity *platform = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = platform->base.placement;
    s16 worldX, worldY;
    u8 riderMask;

    worldX = I(platform->qWorldX);
    worldY = I(platform->qWorldY);

    riderMask = 0;

    if (!Water_ContainsPoint(worldX, worldY - 16, NULL)) {
        platform->qSpeedY += Q(8. / 256.);
    } else {
        platform->qSpeedY -= Q(8. / 256.);
    }

    platform->qWorldY += platform->qSpeedY;

    riderMask |= PlatformSquare_CollidePlayer(platform->riders[0], 0);
    riderMask |= PlatformSquare_CollidePlayer(platform->riders[1], 1);

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        s16 i;
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            PlayerActor *p = PLAYER_FROM_SLOT_B(i);
            PlayerCollision_DetachFromSprite(&platform->s, p);
        }

        MARK_PLACEMENT_PENDING(me, platform->base.meXAlt);
        Tasks_Kill(gRunningTask);
        return;
    } else {
        platform->riderMask = riderMask;
        PlatformSquare_Display(platform);
    }
}

u8 PlatformSquare_CollidePlayer(PlayerActor *p, u8 param1)
{
    PlatformSquareEntity *platform = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &platform->s;
    s16 worldX, worldY;
    u32 res;
    u8 riderMask;

    worldX = I(platform->qWorldX);
    worldY = I(platform->qWorldY);
    riderMask = 0;

    if (EntitiesManager_IsPlayerIntangible(p)) {
        return 0;
    }

    if ((p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s)) {
        p->qWorldY += platform->qSpeedY;
    }

    res = Player_CollideSolidSprite(s, worldX, worldY, p, 1);
    if (res & 0x10000) {
        p->qWorldY = ((p->qWorldY + Q_8_8(res + 1)) & ~0xFF) - 1;
        BIT_RAISE(riderMask, param1);
    } else if (res & 0x20000) {
        p->qWorldY += +Q(1);
        p->qWorldY += Q_8_8(res);
        p->qSpeedAirY = 0;
    } else if (res & 0x40000) {
        p->qWorldX += (s16)(res & 0xFF00);

        if (p->qSpeedAirX < 0) {
            p->qSpeedAirX = 0;
        }
        p->qSpeedGround = 0;

        if (p->heldKeys & DPAD_LEFT) {
            p->qWorldX -= Q(1.0);
            p->moveState |= MOVE_FLAG_PUSHING;
        }
    } else if (res & 0x80000) {
        p->qWorldX += (s16)(res & 0xFF00);

        if (p->qSpeedAirX > 0) {
            p->qSpeedAirX = 0;
        }
        p->qSpeedGround = 0;

        if (p->heldKeys & DPAD_RIGHT) {
            p->qWorldX += Q(1.0);
            p->moveState |= MOVE_FLAG_PUSHING;
        }
    }

    return riderMask;
}

void PlatformSquare_Display(PlatformSquareEntity *platform)
{
    SpriteInstance *s = &platform->s;
    s->x = I(platform->qWorldX) - gCameraState.x;
    s->y = I(platform->qWorldY) - gCameraState.y;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void PlatformSquare_OnDestroy(struct TaskNode *t)
{
    PlatformSquareEntity *platform = TASK_PAYLOAD(t);
    VramHeap_Release(platform->s.tiles);
}