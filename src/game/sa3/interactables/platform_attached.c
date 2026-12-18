#include "global.h"
#include "core.h"
#include "sprite.h"
#include "trig.h"
#include "malloc_vram.h"
#include "game/shared/entities_manager.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/save.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"
#include "constants/zones.h"

// Platform that is connected to a hook and rotates around it.

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance sprPlatform;
    /* 0x34 */ HitboxSlot reserved;
    /* 0x3C */ SpriteInstanceHb2 sprArmLink;
    /* 0x6C */ s32 qWorldX;
    /* 0x70 */ s32 qWorldY;
    /* 0x74 */ s32 qPivotX;
    /* 0x78 */ s32 qPivotY;
    /* 0x7C */ s16 angularSpeed;
    /* 0x7E */ s16 qArmLength;
    /* 0x80 */ u16 angle;
} AttachedPlatformEntity;

void AttachedPlatform_TaskOrbit(void);
void AttachedPlatform_InitSprites(SpriteInstance *s, SpriteInstanceHb2 *s2);
void AttachedPlatform_CarryPlayers(void);
void AttachedPlatform_DisplayOrDestroy(void);
static void AttachedPlatform_UpdateAngle(void);
void AttachedPlatform_OnDestroy(struct TaskNode *);

void AttachedPlatform_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(AttachedPlatform_TaskOrbit, sizeof(AttachedPlatformEntity), 0x2100, 0, AttachedPlatform_OnDestroy);
    AttachedPlatformEntity *platform = TASK_PAYLOAD(t);
    SpriteInstance *s = &platform->sprPlatform;
    SpriteInstanceHb2 *s2 = &platform->sprArmLink;
    s32 diameter;
    s32 qDirX, qDirY;

    platform->base.regionX = regionX;
    platform->base.regionY = regionY;
    platform->base.placement = me;
    platform->base.savedPlacementX = me->x;
    platform->base.id = id;

    diameter = ((me->params.rawParams[3] * TILE_WIDTH) * 2) + 128;

    if (me->params.signedParams[0] != 0) {
        diameter = -diameter;
    }

    platform->angularSpeed = diameter;
    platform->qArmLength = Q(me->params.rawParams[2] * TILE_WIDTH) + Q(1);
    platform->angle = 0;

    platform->qPivotX = Q(WORLD_FROM_REGION_TILE(me->x, regionX));
    platform->qPivotY = Q(WORLD_FROM_REGION_TILE(me->y, regionY));

    qDirX = SIN_AS_Q8(platform->angle);
    qDirY = COS_AS_Q8(platform->angle);

    // TODO: Why is this set to an I() value?
    platform->qWorldX = I(platform->qPivotX + FIXED_MUL_8(qDirX, platform->qArmLength));
    platform->qWorldY = I(platform->qPivotY + FIXED_MUL_8(qDirY, platform->qArmLength));

    MARK_PLACEMENT_SPAWNED(me);

    AttachedPlatform_InitSprites(s, s2);
}

void AttachedPlatform_CarryPlayers(void)
{
    AttachedPlatformEntity *platform = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &platform->sprPlatform;
    PlayerActor *p;
    s32 dx, dy;
    s32 qDirX, qDirY;
    u8 i;

    dx = platform->qWorldX;
    dy = platform->qWorldY;

    qDirX = SIN_AS_Q8(platform->angle);
    qDirY = COS_AS_Q8(platform->angle);

    platform->qWorldX = (platform->qPivotX + FIXED_MUL_8(qDirX, platform->qArmLength));
    platform->qWorldY = (platform->qPivotY + FIXED_MUL_8(qDirY, platform->qArmLength));

    dx = dx - platform->qWorldX;
    dy = dy - platform->qWorldY;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = PLAYER_FROM_SLOT_B(i);

        if (((p->identityBits.inputSource == 1) || (p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 4)) && !EntitiesManager_IsPlayerIntangible(p)) {
            u32 res;

            if ((p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s)) {
                p->qWorldX -= dx;
                p->qWorldY -= dy;

                if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                    p->qWorldY -= Q(1);
                } else {
                    p->qWorldY += Q(1);
                }
            }

            res = Player_CollideSolidSprite(s, I(platform->qWorldX), I(platform->qWorldY), p, 0);
            if (res & 0x10000) {
                p->qWorldY += Q_8_8(res);
            }
        }
    }
}

void AttachedPlatform_InitSprites(SpriteInstance *s, SpriteInstanceHb2 *s2)
{
    u16 tileSizes[2];
    u16 anims[2];
    u16 patterns[2];
    void *tiles;

    if ((gStageData.zone == ZONE_INDEX_1) || ((gStageData.zone != ZONE_INDEX_5) && (gStageData.act == 9))) {
        tileSizes[0] = ANIM_TILE_BUDGET_VARIANT(ANIMATION_PLATFORM_2_2, 0);
        anims[0] = ANIMATION_PLATFORM_2_2;
        patterns[0] = 0;

        tileSizes[1] = ANIM_TILE_BUDGET_VARIANT(ANIMATION_BUNGEE_CORD, 0);
        anims[1] = ANIMATION_BUNGEE_CORD;
        patterns[1] = 0;
    } else {
        tileSizes[0] = ANIM_TILE_BUDGET_VARIANT(ANIMATION_ATTACHED_PLATFORM, 0);
        anims[0] = ANIMATION_ATTACHED_PLATFORM;
        patterns[0] = 0;

        tileSizes[1] = ANIM_TILE_BUDGET_VARIANT(ANIMATION_ATTACHED_PLATFORM, 2);
        anims[1] = ANIMATION_ATTACHED_PLATFORM;
        patterns[1] = 2;
    }

    tiles = VramHeap_Acquire(tileSizes[0] + tileSizes[1]);
    s->tiles = tiles;
    s->animId = anims[0];
    s->variant = patterns[0];
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = Q(0);
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
    SpriteAnim_Step(s);

    tiles += tileSizes[0] * TILE_SIZE_4BPP;
    s2->tiles = tiles;
    s2->animId = anims[1];
    s2->variant = patterns[1];
    s2->oamOrderBits = SPRITE_OAM_ORDER_BITS(25);
    s2->scriptPos = 0;
    s2->qFrameTimer = Q(0);
    s2->lastVariantId = -1;
    s2->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s2->paletteSlot = 0;
    s2->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s2->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
    SpriteAnim_Step((SpriteInstance *)s2);
}

void AttachedPlatform_DisplayOrDestroy()
{
    AttachedPlatformEntity *platform = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &platform->sprPlatform;
    SpriteInstanceHb2 *s2 = &platform->sprArmLink;
    EntityPlacement *me = platform->base.placement;
    PlayerActor *p;
    s32 qHookWorldX, qHookWorldY;
    s32 hookWorldX, hookWorldY;
    s32 hookScreenX, hookScreenY;
    s16 i;
    s32 qRadMax;

    qHookWorldX = platform->qPivotX;
    qHookWorldY = platform->qPivotY;

    hookWorldX = I(qHookWorldX);
    hookWorldY = I(qHookWorldY);

    hookScreenX = hookWorldX - gCameraState.x;
    hookScreenY = hookWorldY - gCameraState.y;

    if (!EntitiesManager_IsWorldOrScreenPtActive(hookWorldX, hookWorldY, hookScreenX, hookScreenY)) {
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            p = PLAYER_FROM_SLOT_B(i);

            PlayerCollision_DetachFromSprite(s, p);
        }

        MARK_PLACEMENT_PENDING(me, platform->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    } else {
        s32 qRad;
        s32 qDirX, qDirY;

        SpriteAnim_Step((SpriteInstance *)s2);

        qDirX = SIN_AS_Q8(platform->angle);
        qDirY = COS_AS_Q8(platform->angle);

        qRadMax = platform->qArmLength - Q(22);

        for (qRad = 0; qRad < qRadMax;) {
            qRad += Q(22);

            s2->x = I(qHookWorldX + FIXED_MUL_8(qDirX, qRad)) - gCameraState.x;
            s2->y = I(qHookWorldY + FIXED_MUL_8(qDirY, qRad)) - gCameraState.y;

            SpriteDraw_Emit((SpriteInstance *)s2);
        }

        s->x = I(qHookWorldX + FIXED_MUL_8(qDirX, platform->qArmLength)) - gCameraState.x;
        s->y = I(qHookWorldY + FIXED_MUL_8(qDirY, platform->qArmLength)) - gCameraState.y;

        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void AttachedPlatform_TaskOrbit(void)
{
    AttachedPlatform_UpdateAngle();
    AttachedPlatform_CarryPlayers();
    AttachedPlatform_DisplayOrDestroy();
}

void AttachedPlatform_UpdateAngle(void)
{
    AttachedPlatformEntity *platform = TASK_PAYLOAD(gRunningTask);
    platform->angle = ((gStageData.timer * platform->angularSpeed) << 14) >> 22;
}

void AttachedPlatform_OnDestroy(struct TaskNode *t)
{
    AttachedPlatformEntity *platform = TASK_PAYLOAD(t);
    VramHeap_Release(platform->sprPlatform.tiles);
}