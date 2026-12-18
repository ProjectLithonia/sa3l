#include "global.h"
#include "core.h"
#include "sprite.h"
#include "trig.h"
#include "malloc_vram.h"
#include "lib/m4a/m4a.h"
#include "game/game_over.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/shared/stage/terrain_collision.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"
#include "constants/zones.h"

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ SpriteInstance fragmentSpriteA;
    /* 0x5C */ SpriteInstance fragmentSpriteB;
    /* 0x84 */ u8 pad84;
    /* 0x85 */ u8 hitsLeft;
    /* 0x86 */ u8 effectTimer;
    /* 0x87 */ u8 pad87;
    /* 0x88 */ PointS32 qFragmentPos[4];
    /* 0xA8 */ s16 qFragmentVel[4][2];
} DecoRockEntity; /* 0xB8 */

void DecoRock_TaskIntact(void);
void DecoRock_OnDestroy(struct TaskNode *t);
void DecoRock_InitSprites(SpriteInstance *s, SpriteInstance *s2, SpriteInstance *s3);
void DecoRock_TaskShatter(void);
void DecoRock_TickTimer(void);

void DecoRock_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(DecoRock_TaskIntact, sizeof(DecoRockEntity), 0x2100, 0, DecoRock_OnDestroy);
    DecoRockEntity *deco = TASK_PAYLOAD(t);
    SpriteInstance *s, *s2, *s3;
    u8 i;

    s = &deco->s;
    s2 = &deco->fragmentSpriteA;
    s3 = &deco->fragmentSpriteB;

    deco->base.regionX = regionX;
    deco->base.regionY = regionY;
    deco->base.placement = me;
    deco->base.savedPlacementX = me->x;
    deco->base.id = id;

    deco->effectTimer = 0;
    deco->hitsLeft = me->params.rawParams[0];

    if (deco->hitsLeft == 0) {
        deco->hitsLeft = 1;
    }

    // NOTE: SpriteInstance.x|y should be screen pos, not world pos!
    s->x = WORLD_FROM_REGION_TILE(me->x, regionX);
    s->y = WORLD_FROM_REGION_TILE(me->y, regionY);
    s2->x = s->x;
    s2->y = s->y;
    s3->x = s->x;
    s3->y = s->y;

    for (i = 0; i < 4; i++) {
        deco->qFragmentPos[i].x = Q(s->x);
        deco->qFragmentPos[i].y = Q(s->y);
    }

    MARK_PLACEMENT_SPAWNED(me);

    DecoRock_InitSprites(s, s2, s3);
}

void DecoRock_CollidePlayers(void)
{
    bool32 hasShattered = 0;
    DecoRockEntity *deco = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &deco->s;
    EntityPlacement *me = deco->base.placement;
    PlayerActor *p;
    s16 worldX, worldY;
    u32 res;
    u8 i, j;

    worldX = WORLD_FROM_REGION_TILE(deco->base.savedPlacementX, deco->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, deco->base.regionY);

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        bool32 wasHit;

        p = PLAYER_FROM_SLOT_B(i);

        wasHit = FALSE;

        if (!EntitiesManager_IsPlayerIntangible(p)) {
            if ((Player_AttackHitboxOverlapsSprite(s, worldX, worldY, 0, p) == 1) && (p->qSpeedAirY >= 0) && !(p->moveState & MOVE_FLAG_SPINDASH_CHARGING)) {
                if (deco->effectTimer < 8) {
                    deco->effectTimer = 0x10;
                }

                wasHit = TRUE;

                if (deco->hitsLeft != 0) {
                    deco->hitsLeft--;
                }
            }

            res = Player_CollideSolidSprite(s, worldX, worldY, p, 0);

            if (res & 0x10000) {
                p->qWorldY += Q_8_8(res);
            } else if (res & 0x40000) {
                p->qWorldX += (s16)(res & 0xFF00);
                p->qSpeedGround = 0;

                if (p->heldKeys & DPAD_LEFT) {
                    p->qWorldX -= Q(1);
                    p->moveState |= MOVE_FLAG_PUSHING;
                }
            } else if (res & 0x80000) {
                p->qWorldX += (s16)(res & 0xFF00);
                p->qSpeedGround = 0;

                if (p->heldKeys & DPAD_RIGHT) {
                    p->qWorldX += Q(1);
                    p->moveState |= MOVE_FLAG_PUSHING;
                }
            }

            if (deco->hitsLeft != 0) {
                if (wasHit) {
                    p->stateFn = Player_EnterIdle;
                    p->moveState &= ~MOVE_FLAG_SPINDASH_CHARGING;
                    p->moveState &= ~MOVE_FLAG_SPINNING;
                    p->moveState |= MOVE_FLAG_PUSHING;
                }
            } else {
                for (j = 0; j < 4; j++) {
                    deco->qFragmentVel[j][0] = (j & 0x1) ? -Q(0.8125) : +Q(0.8125);
                    deco->qFragmentVel[j][0] += (j & 0x2) ? +Q(0.1875) : -Q(0.1875);
                    deco->qFragmentVel[j][1] = (j & 0x2) ? -Q(5) : -Q(6);
                }

                deco->effectTimer = 90;
                gRunningTask->entryFn = DecoRock_TaskShatter;
                hasShattered = TRUE;

                SHIFT_HALF(p->qSpeedAirX);
                p->qSpeedAirY = -Q(3);
                PlayerState_AssignHandler(p, Player_EnterSpinFall);
                StageAudio_PlaySong(SFX_SMASH_ROCK);
            }
        }
    }

    if (hasShattered) {
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            p = PLAYER_FROM_SLOT_B(i);

            if (!(p->moveState & MOVE_FLAG_OBJECT_CONTROLLED)) {
                PlayerCollision_DetachFromSprite(s, p);
            }
        }
    }
}

void DecoRock_InitSprites(SpriteInstance *s, SpriteInstance *s2, SpriteInstance *s3)
{
    void *tiles = ANIM_VRAM_RESERVE(ANIMATION_DECO_ROCK);

    s->tiles = tiles;
    s->animId = ANIMATION_DECO_ROCK;
    s->variant = 0;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(23);
    s->scriptPos = 0;
    s->qFrameTimer = Q(0);
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);

    s2->tiles = tiles;
    s2->animId = ANIMATION_DECO_ROCK;
    s2->variant = 1;
    s2->oamOrderBits = SPRITE_OAM_ORDER_BITS(8);
    s2->scriptPos = 0;
    s2->qFrameTimer = Q(0);
    s2->lastVariantId = -1;
    s2->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s2->paletteSlot = 0;
    s2->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s2->frameFlags = FRAME_BIT_FIELD(PRIORITY, 0);

    s3->tiles = tiles + 4 * TILE_SIZE_4BPP;
    s3->animId = ANIMATION_DECO_ROCK;
    s3->variant = 2;
    s3->oamOrderBits = SPRITE_OAM_ORDER_BITS(8);
    s3->scriptPos = 0;
    s3->qFrameTimer = Q(0);
    s3->lastVariantId = -1;
    s3->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s3->paletteSlot = 0;
    s3->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s3->frameFlags = FRAME_BIT_FIELD(PRIORITY, 0);

    SpriteAnim_Step(s);
}

void DecoRock_DisplayShaking(void)
{
    DecoRockEntity *deco = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &deco->s;
    EntityPlacement *me = deco->base.placement;
    s16 worldX, worldY;
    s32 screenX, screenY;
    s16 i;

    worldX = WORLD_FROM_REGION_TILE(deco->base.savedPlacementX, deco->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, deco->base.regionY);

    screenX = (worldX - gCameraState.x);
    s->x = (deco->effectTimer & 0x2) ? screenX - 2 : screenX + 2;

    screenY = (worldY - gCameraState.y);
    s->y = (deco->effectTimer & 0x4) ? screenY - 1 : screenY + 1;

    if (deco->effectTimer > 0) {
        deco->effectTimer--;
    }

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            PlayerActor *p = PLAYER_FROM_SLOT_B(i);
            PlayerCollision_DetachFromSprite(s, p);
        }

        MARK_PLACEMENT_PENDING(me, deco->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
    } else {
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void DecoRock_UpdateFragments(void)
{
    DecoRockEntity *deco = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &deco->s;
    EntityPlacement *me = deco->base.placement;
    s16 worldX, worldY;
    s32 res;
    u8 i;

    worldX = WORLD_FROM_REGION_TILE(deco->base.savedPlacementX, deco->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, deco->base.regionY);

    s->x = worldX - gCameraState.x;
    s->y = worldY - gCameraState.y;

    if (OFFSCREEN_BEYOND_REGION(s->x, s->y)) {
        MARK_PLACEMENT_PENDING(me, deco->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    }

    for (i = 0; i < 4; i++) {
        switch (i) {
            case 0: {
                s = &deco->fragmentSpriteA;
            } break;

            case 1: {
                s = &deco->fragmentSpriteB;
            } break;

            case 2: {
                s = &deco->fragmentSpriteB;
            } break;

            case 3: {
                s = &deco->fragmentSpriteA;
            } break;
        }

        deco->qFragmentVel[i][1] += Q(0.5);

        deco->qFragmentPos[i].x += deco->qFragmentVel[i][0];
        deco->qFragmentPos[i].y += deco->qFragmentVel[i][1];

        res = Terrain_MeasureTileDistance(I(deco->qFragmentPos[i].y), I(deco->qFragmentPos[i].x), 1, +8, Terrain_ProbeTileAlongY);

        if (res < 0) {
            deco->qFragmentPos[i].y += Q(res);
            deco->qFragmentVel[i][0] = +(deco->qFragmentVel[i][0] * 3) >> 2;
            deco->qFragmentVel[i][1] = -(deco->qFragmentVel[i][1] * 3) >> 2;
        }

        s->x = I(deco->qFragmentPos[i].x) - gCameraState.x;
        s->y = I(deco->qFragmentPos[i].y) - gCameraState.y;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void DecoRock_OnDestroy(struct TaskNode *t)
{
    DecoRockEntity *deco = TASK_PAYLOAD(t);
    VramHeap_Release(deco->s.tiles);
}

void DecoRock_TaskIntact(void)
{
    DecoRock_CollidePlayers();
    DecoRock_DisplayShaking();
}

void DecoRock_TaskShatter(void)
{
    DecoRockEntity *deco = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = deco->base.placement;

    DecoRock_TickTimer();

    if ((deco->effectTimer & 0x2) || (deco->effectTimer > 30)) {
        DecoRock_UpdateFragments();
    }

    if (deco->effectTimer == 0) {
        MARK_PLACEMENT_PENDING(me, deco->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    }
}

void DecoRock_TickTimer(void)
{
    DecoRockEntity *deco = TASK_PAYLOAD(gRunningTask);

    if (deco->effectTimer > 0) {
        deco->effectTimer--;
    }
}