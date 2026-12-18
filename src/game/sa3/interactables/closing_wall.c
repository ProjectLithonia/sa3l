#include "global.h"
#include "task.h"
#include "malloc_vram.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"

#define CLOSING_WALL_OPEN 0
#define CLOSING_WALL_CLOSING 1
#define CLOSING_WALL_SEALED 2

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance s[2];
    /* 0x5C */ u8 state;
    /* 0x5D */ u8 reserved5D;
    /* 0x5E */ u16 gapHalfWidth;
    /* 0x60 */ s16 prevTimer;
    /* 0x62 */ s16 worldX;
    /* 0x64 */ s16 worldY;
    /* 0x68 */ void *tiles;
} ClosingWallEntity; /* 0x6C */

void ClosingWall_TaskSqueeze(void);
void ClosingWall_InitSprites(ClosingWallEntity *);
void ClosingWall_DisplayOrDestroy(void);
void ClosingWall_OnDestroy(struct TaskNode *);

void ClosingWall_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(ClosingWall_TaskSqueeze, sizeof(ClosingWallEntity), 0x2100, 0, ClosingWall_OnDestroy);
    ClosingWallEntity *wall = TASK_PAYLOAD(t);
    SpriteInstance *s;

    wall->base.regionX = regionX;
    wall->base.regionY = regionY;
    wall->base.placement = me;
    wall->base.savedPlacementX = me->x;
    wall->base.id = id;

    wall->state = CLOSING_WALL_OPEN;
    wall->reserved5D = 0;
    wall->gapHalfWidth = me->params.rawParams[2] * (TILE_WIDTH / 2);
    wall->prevTimer = gStageData.timer;
    wall->worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    wall->worldY = WORLD_FROM_REGION_TILE(me->y, regionY);

    s = &wall->s[0];
    s->x = wall->worldX;
    s->y = wall->worldY;

    s = &wall->s[1];
    s->x = wall->worldX;
    s->y = wall->worldY;

    MARK_PLACEMENT_SPAWNED(me);

    ClosingWall_InitSprites(wall);
}

void ClosingWall_TaskSqueeze(void)
{
    ClosingWallEntity *const wall = TASK_PAYLOAD(gRunningTask);
    s16 i = 0;
    s16 j = 0;
    s16 crushLeft, crushTop, crushRight, crushBottom;
    s16 worldX;
#ifndef NON_MATCHING
    // TODO: Fake-match (keep wy in r5 without shifting p/wy allocation)
    register s16 wy asm("r5");
#else
    s16 wy;
#endif
    s16 worldY;

    if (wall->state != CLOSING_WALL_SEALED) {
        crushLeft = wall->worldX - wall->gapHalfWidth;
        crushRight = wall->worldX + wall->gapHalfWidth;
        crushTop = wall->worldY - 24;
        crushBottom = wall->worldY + 24;
    } else {
        // _0804AA78
        crushLeft = 0;
        crushRight = 0;
        crushTop = 0;
        crushBottom = 0;
    }
    // _0804AA88

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = (i == 0) ? &gPlayers[gStageData.playerIndex] : &gPlayers[p->identityBits.partnerIndex];

        for (j = 0; j < (s32)ARRAY_COUNT(wall->s); j++) {
            // _0804AAD2_inner_loop
            s16 halfWorldX;
            SpriteInstance *const s = &wall->s[j];
            const s32 wallWorldXCopy = wall->worldX;

            if (j != 0) {
                s32 t = wallWorldXCopy + wall->gapHalfWidth;
                halfWorldX = t;
            } else {
                halfWorldX = wallWorldXCopy - wall->gapHalfWidth;
            }
            wy = wall->worldY;

            if (!EntitiesManager_IsPlayerIntangible(p)) {
                const s32 res = Player_CollideSolidSprite(s, halfWorldX, wy, p, 0);

                if (res & 0x10000) {
                    p->qWorldY += Q_8_8(res);
                } else if (res & 0x20000) {
                    p->qWorldY += Q_8_8(res) + Q(1);
                    p->qSpeedAirY = 0;
                }

                if (res & 0xC0000) {
                    p->qWorldX += Q_8_8((s16)res >> 8);
                    p->qSpeedAirX = 0;
                    p->qSpeedGround = 0;
                }
                // _0804AB76

                if (wall->state == CLOSING_WALL_SEALED) {
                    continue;
                }

                worldX = I(p->qWorldX);
                worldY = I(p->qWorldY);

                if ((worldX <= crushLeft) || (worldX >= crushRight) || (worldY <= crushTop) || (worldY >= crushBottom)) {
                    continue;
                }

                if (wall->state == CLOSING_WALL_OPEN) {
                    if ((p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 5)) {
                        continue;
                    }

                    wall->state = CLOSING_WALL_CLOSING;
                } else {
                    // _0804ABD2
                    if (wall->gapHalfWidth < 38) {
                        if (!EntitiesManager_IsPlayerOutOfLocalPlay(p)) {
                            PlayerDeath_ApplyDeathState(p);
                        }
                    }
                }
            }
        }
    }
    // _0804AC0A

    if (wall->state == CLOSING_WALL_CLOSING) {
        const u16 time = gStageData.timer - wall->prevTimer;

        if ((wall->gapHalfWidth <= 32) || ((wall->gapHalfWidth -= time) <= 32)) {
            wall->state = CLOSING_WALL_SEALED;
        }
    }
    // _0804AC3A
    wall->prevTimer = gStageData.timer;

    ClosingWall_DisplayOrDestroy();
}

void ClosingWall_InitSprites(ClosingWallEntity *wall)
{
    SpriteInstance *s;
    wall->tiles = ANIM_VRAM_RESERVE(ANIMATION_CLOSING_WALL);

    s = &wall->s[0];
    s->tiles = wall->tiles;
    s->animId = ANIMATION_CLOSING_WALL;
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

    s = &wall->s[1];
    s->tiles = wall->tiles;
    s->animId = ANIMATION_CLOSING_WALL;
    s->variant = 0;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_MASK_SKIP_TILE_LOAD | FRAME_BIT_MASK_X_FLIP | FRAME_BIT_FIELD(PRIORITY, 1);
    SpriteAnim_Step(s);
}

void ClosingWall_DisplayOrDestroy(void)
{
    ClosingWallEntity *wall = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = wall->base.placement;
    PlayerActor *p;
    SpriteInstance *s;
    s16 worldX, worldY;
    s16 i, j;

    worldX = wall->worldX;
    worldY = wall->worldY;

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        // i,j shadowed here for matching
        s16 i, j;

        for (i = 0; i < (s32)ARRAY_COUNT(wall->s); i++) {
            s = &wall->s[i];

            for (j = 0; j < SOLO_TEAM_SIZE; j++) {
                p = PLAYER_FROM_SLOT_B(j);

                PlayerCollision_DetachFromSprite(s, p);
            }
        }

        MARK_PLACEMENT_PENDING(me, wall->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    }

    for (i = 0; i < (s32)ARRAY_COUNT(wall->s); i++) {
        s = &wall->s[i];

        s->x = worldX - gCameraState.x;

        if (i == 0) {
            s->x -= wall->gapHalfWidth;
        } else {
            s->x += wall->gapHalfWidth;
        }

        s->y = worldY - gCameraState.y;

        for (j = 0; j < 2; j++) {
            if (j != 0) {
                s->frameFlags |= FRAME_BIT_MASK_Y_FLIP;
            } else {
                s->frameFlags &= ~FRAME_BIT_MASK_Y_FLIP;
            }

            SpriteDraw_Emit(s);
        }
    }
}

void ClosingWall_OnDestroy(struct TaskNode *t)
{
    ClosingWallEntity *wall = TASK_PAYLOAD(t);
    VramHeap_Release(wall->tiles);
}