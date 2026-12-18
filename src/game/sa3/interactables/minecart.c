#include <string.h>
#include "global.h"
#include "sprite.h"
#include "task.h"
#include "trig.h"
#include "malloc_vram.h"
#include "game/game_over.h"
#include "game/shared/entities_manager.h"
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
    /* 0x34 */ SpriteAffineParams cartTransform;
    /* 0x40 */ SpriteInstance debrisSprite;
    /* 0x68 */ void *tiles;
    /* 0x6C */ s16 worldX;
    /* 0x6E */ s16 worldY;
    /* 0x70 */ u8 rotation;
    /* 0x71 */ u8 phase;
    /* 0x72 */ u8 movesLeft;
    /* 0x73 */ u8 crashTimer;
    /* 0x74 */ s16 debrisYOffsetA;
    /* 0x76 */ s16 debrisYOffsetB;
    /* 0x78 */ s16 debrisYSpeedA;
    /* 0x7A */ s16 debrisYSpeedB;
    /* 0x7C */ s32 qWorldX;
    /* 0x80 */ s32 qWorldY;
    /* 0x84 */ s32 qSpeed;
    /* 0x88 */ s32 qVelX;
    /* 0x8C */ s32 qVelY;
    /* 0x90 */ PlayerActor *player;
} MinecartEntity; /* 0x94 */

void Minecart_TaskRide(void);
void Minecart_UpdateState(void);
u16 Minecart_CheckCrash(void);
void Minecart_InitSprite(MinecartEntity *);
void Minecart_SnapToTrack(void);
void Minecart_UpdateVelocity(void);
void Minecart_InitDebrisSprites(MinecartEntity *);
void Minecart_UpdateDisplay(void);
void Minecart_OnDestroy(struct TaskNode *);

void Minecart_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(Minecart_TaskRide, sizeof(MinecartEntity), 0x2100, 0, Minecart_OnDestroy);
    MinecartEntity *cart = TASK_PAYLOAD(t);
    SpriteAffineParams *transform;

    cart->base.regionX = regionX;
    cart->base.regionY = regionY;
    cart->base.placement = me;
    cart->base.savedPlacementX = me->x;
    cart->base.id = id;

    cart->tiles = NULL;

    cart->worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    cart->worldY = WORLD_FROM_REGION_TILE(me->y, regionY);

    cart->rotation = 0;
    cart->phase = 0;
    cart->movesLeft = me->params.rawParams[4] & 0x1;
    cart->crashTimer = 0;
    cart->qWorldX = Q(cart->worldX);
    cart->qWorldY = Q(cart->worldY);
    cart->qSpeed = Q(0);
    cart->qVelX = Q(0);
    cart->qVelY = Q(0);
    cart->player = 0;

    transform = &cart->cartTransform;
    transform->x = cart->worldX - gCameraState.x;
    transform->y = cart->worldY - gCameraState.y;

    MARK_PLACEMENT_SPAWNED(me);

    Minecart_InitSprite(cart);
}

void Minecart_TaskRide(void)
{
    MinecartEntity *cart = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &cart->s;
    PlayerActor *p;
    s16 worldX, worldY;
    s16 i;

    worldX = I(cart->qWorldX);
    worldY = I(cart->qWorldY);

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = PLAYER_FROM_SLOT_A(i);

        if ((EntitiesManager_IsPlayerIntangible(p) != TRUE) && (p->stateFn != PlayerMp_StateTeleportAwaitSync) && (p->stateFn != PlayerMp_StateTeleportCountdown)
            && Player_HitboxOverlapsSprite(s, worldX, worldY, 0, p, 0) && (cart->phase == 0)) {
            cart->phase = 1;

            if (cart->movesLeft == 0) {
                cart->qSpeed = +Q(5);
                p->moveState &= ~MOVE_FLAG_FACING_LEFT;
            } else {
                cart->qSpeed = -Q(5);
                p->moveState |= MOVE_FLAG_FACING_LEFT;
            }

            cart->qVelX = Q(0);
            cart->qVelY = 0;

            s->animId = ANIMATION_MINECART;
            s->variant = 1;

            if (cart->player == 0) {
                cart->player = p;
                PlayerState_AssignHandler(p, PlayerGimmick_EnterMinecart);
                p->moveState |= MOVE_FLAG_ON_ENTITY;
                p->touchedSprite = s;
            }
        }
    }

    Minecart_UpdateState();
    Minecart_UpdateDisplay();
}

void Minecart_UpdateState(void)
{
    MinecartEntity *cart = TASK_PAYLOAD(gRunningTask);

    switch (cart->phase) {
        case 0: {
            return;
        } break;

        case 1: {
            if (Minecart_CheckCrash() != 0) {
                cart->phase = 3;
                cart->crashTimer = 0;
                cart->debrisYOffsetA = 0;
                cart->debrisYOffsetB = 0;
                cart->debrisYSpeedA = -20;
                cart->debrisYSpeedB = -16;

                Minecart_InitDebrisSprites(cart);
                StageAudio_PlaySong(SFX_MINECART_DESTROYED);
                return;
            } else {
                Minecart_SnapToTrack();
                Minecart_UpdateVelocity();

                cart->qWorldX += cart->qVelX;
                cart->qWorldY += cart->qVelY;
            }
        } break;

        case 2: {
            cart->qWorldX += cart->qVelX;
            cart->qWorldY += cart->qVelY;

            Minecart_SnapToTrack();
            cart->qVelY += Q(32. / 256.);
        } break;

        case 3: {
            if (cart->crashTimer == 0) {
                StageAudio_PlaySong(SFX_MINECART_DESTROYED);
            }

            if (++cart->crashTimer > 30) {
                cart->phase = 4;
            }

            return;
        } break;

        case 4: {
            Minecart_InitSprite(cart);
            return;
        } break;
    }

    if (cart->player != NULL) {
        PlayerActor *p = cart->player;

        if ((p->stateFn == PlayerMp_StateTeleportAwaitSync) || (p->stateFn == PlayerMp_StateTeleportCountdown)) {
            PlayerSfx_Stop(p, SFX_MINECART_ROLL);
            cart->player = NULL;
        } else if (((gStageData.stageState == STAGE_STATE_FINISHED) || (gStageData.stageState == STAGE_STATE_RESULTS)) && (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP)) {
            PlayerSfx_Stop(p, SFX_MINECART_ROLL);
            cart->player = NULL;
        } else if ((p->moveState & MOVE_FLAG_ON_ENTITY) && p->touchedSprite == &cart->s) {
            p->qWorldX = cart->qWorldX;
            p->qWorldY = cart->qWorldY;
            p->rotation = cart->rotation;
        } else {
            cart->player = NULL;
        }
    }
}

u16 Minecart_CheckCrash(void)
{
    MinecartEntity *cart = TASK_PAYLOAD(gRunningTask);
    u8 probeAngle = cart->rotation;
    s32 sinX, sinY;
    u32 res;

    if (cart->qSpeed < 0) {
        probeAngle += Q(0.25);
    } else {
        probeAngle -= Q(0.25);
    }

    sinX = (-(SIN(probeAngle * 4) * 12) >> 6);
    sinY = (+(COS(probeAngle * 4) * 3) >> 4);

    probeAngle += Q(0.125);

    switch (probeAngle >> 6) {
        case 0: {
            res = Terrain_ScanSurfaceDistance(I(cart->qWorldY + sinY), I(cart->qWorldX + sinX), 1, +8, &probeAngle, Terrain_ProbeTileAngleAlongY);
        } break;

        case 1: {
            res = Terrain_ScanSurfaceDistance(I(cart->qWorldX + sinX), I(cart->qWorldY + sinY), 1, -8, &probeAngle, Terrain_ProbeTileAngleAlongX);
        } break;

        case 2: {
            res = Terrain_ScanSurfaceDistance(I(cart->qWorldY + sinY), I(cart->qWorldX + sinX), 1, -8, &probeAngle, Terrain_ProbeTileAngleAlongY);
        } break;

        case 3: {
            res = Terrain_ScanSurfaceDistance(I(cart->qWorldX + sinX), I(cart->qWorldY + sinY), 1, +8, &probeAngle, Terrain_ProbeTileAngleAlongX);
        } break;

        default: {
            return 0;
        }
    }

    if (res >> 31 != 0) {
        PlayerActor *p = cart->player;
        if (p) {
            p->qSpeedAirX = cart->qVelY;
            p->moveState &= ~MOVE_FLAG_ON_ENTITY;
            cart->player = NULL;
        }
    }

    return res >> 31;
}

void Minecart_SnapToTrack(void)
{
    MinecartEntity *cart = TASK_PAYLOAD(gRunningTask);
    u8 *protation = &cart->rotation;
    u8 surfaceAngle = *protation;
    s32 sinX, sinY;
    s32 res;

    sinX = (-(SIN(surfaceAngle * 4) * 24)) >> 6;
    sinY = (+(COS(surfaceAngle * 4) * 3)) >> 3;

    surfaceAngle += Q(0.125);

    switch (surfaceAngle >> 6) {
        case 0: {
            res = Terrain_ScanSurfaceDistance(I(cart->qWorldY + sinY), I(cart->qWorldX + sinX), 1, +8, &surfaceAngle, Terrain_ProbeTileAngleAlongY);

            if (res < 4) {
                cart->qWorldY += Q(res);

                if (!(surfaceAngle & 0x1)) {
                    *protation = surfaceAngle;
                }
            }
        } break;

        case 1: {
            res = Terrain_ScanSurfaceDistance(I(cart->qWorldX + sinX), I(cart->qWorldY + sinY), 1, -8, &surfaceAngle, Terrain_ProbeTileAngleAlongX);

            if (res < 4) {
                cart->qWorldX -= Q(res);

                if (!(surfaceAngle & 0x1)) {
                    *protation = surfaceAngle;
                }
            }
        } break;

        case 2: {
            res = Terrain_ScanSurfaceDistance(I(cart->qWorldY + sinY), I(cart->qWorldX + sinX), 1, -8, &surfaceAngle, Terrain_ProbeTileAngleAlongY);

            if (res < 4) {
                cart->qWorldY -= Q(res);

                if (!(surfaceAngle & 0x1)) {
                    *protation = surfaceAngle;
                }
            }
        } break;

        case 3: {
            res = Terrain_ScanSurfaceDistance(I(cart->qWorldX + sinX), I(cart->qWorldY + sinY), 1, +8, &surfaceAngle, Terrain_ProbeTileAngleAlongX);

            if (res < 4) {
                cart->qWorldX += Q(res);

                if (!(surfaceAngle & 0x1)) {
                    *protation = surfaceAngle;
                }
            }
        } break;
    }

    if (cart->phase == 1) {
        if (res > 8) {
            cart->phase = 2;
        }
    } else if (cart->phase == 2) {
        if (res <= 0) {
            Minecart_CheckCrash();
            cart->phase = 3;
            cart->crashTimer = 0;
            cart->debrisYOffsetA = 0;
            cart->debrisYOffsetB = 0;
            cart->debrisYSpeedA = -20;
            cart->debrisYSpeedB = -16;

            Minecart_InitDebrisSprites(cart);
        }
    }
}

void Minecart_UpdateVelocity(void)
{
    MinecartEntity *cart = TASK_PAYLOAD(gRunningTask);

    if (cart->phase == 1) {
        s16 angle = cart->rotation;
        s16 qUnk84;

        if ((angle != 0) && (angle <= 64)) {
            cart->qSpeed += Q(16. / 256.);
        } else if (angle >= 192) {
            cart->qSpeed -= Q(16. / 256.);
        }

        if (ABS(cart->qSpeed) > Q(12)) {
            if (cart->qSpeed < 0) {
                cart->qSpeed = -Q(12);
            } else {
                cart->qSpeed = +Q(12);
            }
        }

        if (ABS(cart->qSpeed) < Q(5)) {
            if (cart->qSpeed < 0) {
                cart->qSpeed = -Q(5);
            } else {
                cart->qSpeed = +Q(5);
            }
        }

        qUnk84 = (s16)cart->qSpeed;
        cart->qVelX = FIXED_MUL_8(qUnk84, COS_AS_Q8(angle * 4));
        cart->qVelY = FIXED_MUL_8(qUnk84, SIN_AS_Q8(angle * 4)) + Q(2);
    } else if (cart->phase == 2) {
        cart->qVelY += Q(0.125);
    }
}

void Minecart_InitSprite(MinecartEntity *cart)
{
    SpriteInstance *s = &cart->s;
    SpriteAffineParams *transform = &cart->cartTransform;

    if (cart->tiles == NULL) {
        cart->tiles = ANIM_VRAM_RESERVE(ANIMATION_MINECART);
    }

    s->tiles = cart->tiles;
    s->animId = ANIMATION_MINECART;
    s->variant = 0;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(12);
    s->scriptPos = 0;
    s->qFrameTimer = Q(0);
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1) | FRAME_BIT_FIELD(ROT_SCALE_ENABLE, 1);

    transform->rotation = 0;
    transform->qScaleX = Q(1);
    transform->qScaleY = Q(1);

    SpriteAnim_Step(s);
    SpriteXform_Apply(s, transform);
}

void Minecart_InitDebrisSprites(MinecartEntity *cart)
{
    SpriteInstance *s = &cart->s;
    SpriteInstance *s2 = &cart->debrisSprite;

    if (cart->tiles) {
        s->tiles = cart->tiles;
        s->animId = ANIMATION_MINECART;
        s->variant = 2;
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(8);
        s->scriptPos = 0;
        s->qFrameTimer = Q(0);
        s->lastVariantId = -1;
        s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
        s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 0);
        SpriteAnim_Step(s);

        s2->tiles = cart->tiles + ANIM_TILE_BUDGET_VARIANT(ANIMATION_MINECART, 2) * TILE_SIZE_4BPP;
        s2->animId = ANIMATION_MINECART;
        s2->variant = 3;
        s2->oamOrderBits = SPRITE_OAM_ORDER_BITS(8);
        s2->scriptPos = 0;
        s2->qFrameTimer = Q(0);
        s2->lastVariantId = -1;
        s2->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
        s2->paletteSlot = 0;
        s2->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
        s2->frameFlags = FRAME_BIT_FIELD(PRIORITY, 0);
        SpriteAnim_Step(s2);
    }
}

void Minecart_UpdateDisplay(void)
{
    MinecartEntity *cart = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = cart->base.placement;
    s16 worldX, worldY;

    if ((cart->phase == 4)) {
        MARK_PLACEMENT_PENDING(me, cart->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    }

    worldX = I(cart->qWorldX);
    worldY = I(cart->qWorldY);

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        PlayerActor *p;

        StageAudio_StopSong(SFX_MINECART_ROLL);

        if (cart->player) {
            p = cart->player;
            p->moveState &= ~MOVE_FLAG_ON_ENTITY;
            p->touchedSprite = NULL;
            p->qSpeedAirX = 0;
            p->qSpeedAirY = 0;
            p->qSpeedGround = 0;

            PlayerState_AssignHandler(p, Player_EnterIdle);
        }

        MARK_PLACEMENT_PENDING(me, cart->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    } else {
        SpriteInstance *s, *s2;
        SpriteAffineParams *transform;

        if (cart->phase != 3) {
            s = &cart->s;
            transform = &cart->cartTransform;

            transform->rotation = cart->rotation * 4;
            transform->x = worldX - gCameraState.x;
            transform->y = worldY - gCameraState.y;

            s->frameFlags = gAffineSlotNext | FRAME_BIT_FIELD(PRIORITY, 1) | FRAME_BIT_FIELD(ROT_SCALE_ENABLE, 1);
            gAffineSlotNext++;

            SpriteAnim_Step(s);
            SpriteXform_Apply(s, transform);
            SpriteDraw_Emit(s);
        } else {
            s16 crashTick = cart->crashTimer;
            s16 crashTickDouble = cart->crashTimer * 2;

            s = &cart->s;
            s->x = (worldX - gCameraState.x) + ((crashTick & 0x2) ? -(crashTickDouble) : (crashTick * 1));
            s->y = worldY - gCameraState.y + (cart->debrisYOffsetA >> 2);

            SpriteAnim_Step(s);
            SpriteDraw_Emit(s);

            s2 = &cart->debrisSprite;
            s2->x = (worldX - gCameraState.x) + ((crashTick & 0x2) ? (crashTickDouble >> 1) : (-crashTick >> 1));
            s2->y = (worldY - gCameraState.y) + (cart->debrisYOffsetB >> 2);

            SpriteAnim_Step(s2);
            SpriteDraw_Emit(s2);

            cart->debrisYOffsetA += cart->debrisYSpeedA >> 1;
            cart->debrisYOffsetB += cart->debrisYSpeedB >> 1;

            cart->debrisYSpeedA++;
            cart->debrisYSpeedB++;
        }
    }
}

void Minecart_OnDestroy(struct TaskNode *t)
{
    MinecartEntity *cart = TASK_PAYLOAD(t);
    VramHeap_Release(cart->tiles);
}