#include "global.h"
#include "core.h"
#include "sprite.h"
#include "trig.h"
#include "malloc_vram.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/parameters/interactables.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/shared/stage/terrain_collision.h"
#include "game/sa3/stage/stage.h"
#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"
#include "constants/zones.h"

typedef enum {
    STAR_TILE_COL_VARIANT = 0,
    STAR_TILE_COL_SIZE = 1,

    STAR_TILE_COLUMN_COUNT
} PandaCartStarTileCol;

#define PANDA_SPARK_COUNT 8

typedef struct {
    /* 0x00 */ EntitySpawnRefCounter base;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ HitboxSlot reserved;
    /* 0x3C */ s32 qWorldX;
    /* 0x40 */ s32 qWorldY;
    /* 0x44 */ s32 qSpeed;
    /* 0x48 */ s32 qVelX;
    /* 0x4C */ s32 qVelY;
    /* 0x50 */ PlayerActor *player;
    /* 0x54 */ bool8 travelsLeft;
    /* 0x55 */ u8 rotation;
    /* 0x56 */ u8 phase;
    /* 0x57 */ u8 subPhase;
    /* 0x58 */ PointS16 qSparkVel[PANDA_SPARK_COUNT];
    /* 0x78 */ PointS32 qSparkPos[PANDA_SPARK_COUNT];
    /* 0xB8 */ SpriteInstance sparkSprites[3];
} PandaCartEntity; /* 0x6C */

void PandaCart_TaskAwaitRider(void);
void PandaCart_TaskRide(void);
void PandaCart_SnapToTrack(void);
void PandaCart_UpdateDisplay(void);
void PandaCart_TaskCrashed(void);
void PandaCart_UpdateStarParticles(PandaCartEntity *cart, u8 simulate);
void PandaCart_OnDestroy(struct TaskNode *t);

void PandaCart_InitStarSprites(PandaCartEntity *);
void PandaCart_DisplayStarParticles(PandaCartEntity *);
void PandaCart_InitSprite(SpriteInstance *);

void PandaCart_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(PandaCart_TaskAwaitRider, sizeof(PandaCartEntity), 0x2100, 0, PandaCart_OnDestroy);
    PandaCartEntity *cart = TASK_PAYLOAD(t);
    SpriteInstance *s;

    cart->base.regionX = regionX;
    cart->base.regionY = regionY;
    cart->base.placement = me;
    cart->base.savedPlacementX = me->x;
    cart->base.id = id;

    cart->qWorldX = Q(WORLD_FROM_REGION_TILE(me->x, regionX));
    cart->qWorldY = Q(WORLD_FROM_REGION_TILE(me->y, regionY));

    cart->qSpeed = 0;
    cart->qVelX = 0;
    cart->qVelY = 0;
    cart->player = NULL;
    cart->travelsLeft = me->params.rawParams[4] & 0x1;
    cart->rotation = 0;
    cart->phase = 0;
    cart->subPhase = 0;

    s = &cart->s;
    s->x = I(cart->qWorldX) - gCameraState.x;
    s->y = I(cart->qWorldY) - gCameraState.y;

    MARK_PLACEMENT_SPAWNED(me);

    PandaCart_InitSprite(s);
    PandaCart_InitStarSprites(cart);
}

void PandaCart_TaskAwaitRider(void)
{
    PandaCartEntity *cart = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &cart->s;
    s32 worldX, worldY;
    s32 res;
    s16 i, j;

    worldX = I(cart->qWorldX);
    worldY = I(cart->qWorldY);

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = PLAYER_FROM_SLOT_A(i);
        if (!EntitiesManager_IsPlayerIntangible(p) && (p->stateFn != PlayerMp_StateTeleportAwaitSync) && (p->stateFn != PlayerMp_StateTeleportCountdown)) {
            if ((p->stateFn != PlayerGimmick_StatePandaCart) && (res = Player_HitboxOverlapsSprite(s, worldX, worldY, 1, p, 0))) {
                PlayerTag_AbortCharge(p);
                PlayerState_AssignHandler(p, PlayerGimmick_EnterPandaCart);

                p->moveState |= MOVE_FLAG_ON_ENTITY;
                p->touchedSprite = s;
                cart->player = p;

                // Remove Cart collision from other players
                for (j = 0; j < MULTI_ROSTER_SIZE; j++) {
                    PlayerActor *chkPlayer = &gPlayers[j];
                    if ((chkPlayer != p) && (chkPlayer->moveState & MOVE_FLAG_ON_ENTITY) && (chkPlayer->touchedSprite == s)) {
                        chkPlayer->moveState &= ~MOVE_FLAG_ON_ENTITY;
                        chkPlayer->touchedSprite = NULL;
                    }
                }

                cart->qSpeed = Q(IA_PANDA_CART_LAUNCH_SPEED);

                if (cart->travelsLeft) {
                    FLIP_SIGN(cart->qSpeed);
                }

                cart->rotation = 0;
                cart->phase = 1;
                s->variant = 1;
                gRunningTask->entryFn = PandaCart_TaskRide;
                return;
            } else {
                res = Player_CollideSolidSprite(s, worldX, worldY, p, 0);
                if (res & 0x10000) {
                    p->qWorldY += Q_8_8(res);
                } else if (res & 0x20000) {
                    p->qWorldY += Q_8_8(res) + Q(1);
                    p->qSpeedAirY = 0;
                }

                if (res & 0xC0000) {
                    if (res & 0x80000) {
                        if (p->heldKeys & DPAD_RIGHT) {
                            p->qWorldX += Q(1);
                            p->moveState |= MOVE_FLAG_PUSHING;
                        }
                    } else {
                        if (p->heldKeys & DPAD_LEFT) {
                            p->qWorldX -= Q(1);
                            p->moveState |= MOVE_FLAG_PUSHING;
                        }
                    }

                    p->qWorldX += Q_8_8((s16)res >> 8);
                    p->qSpeedAirX = 0;
                    p->qSpeedGround = 0;
                }
            }
        }
    }

    PandaCart_UpdateDisplay();
}

void PandaCart_TaskRide(void)
{
    PandaCartEntity *cart = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &cart->s;
    PlayerActor *p;

    PandaCart_SnapToTrack();

    if (cart->phase == 2) {
        s16 theta = cart->rotation;

        if ((theta != 0) && (theta <= +Q(0.25))) {
            cart->qSpeed += Q(16. / 256.);
        } else if (theta >= (u8)-Q(0.25)) {
            cart->qSpeed -= Q(16. / 256.);
        }

        if (ABS(cart->qSpeed) > Q(8)) {
            if (cart->qSpeed < 0) {
                cart->qSpeed = -Q(8);
            } else {
                cart->qSpeed = +Q(8);
            }
        }
        {
            s32 scalar = cart->qSpeed;
            cart->qVelX = FIXED_MUL_8(COS_AS_Q8(theta * 4), scalar);
            cart->qVelY = FIXED_MUL_8(SIN_AS_Q8(theta * 4), scalar) + Q(2);
        }
    } else if ((cart->phase == 3) || (cart->phase == 1)) {
        cart->qVelY += Q(32. / 256.);
    }

    cart->qWorldX += cart->qVelX;
    cart->qWorldY += cart->qVelY;

    p = cart->player;
    if (p != NULL) {
        if ((p->stateFn == PlayerMp_StateTeleportAwaitSync) || (p->stateFn == PlayerMp_StateTeleportCountdown)) {
        lbl:
            PlayerSfx_Stop(p, SFX_PANDA_CART);
            cart->player = NULL;
        } else {
            if ((gStageData.stageState == STAGE_STATE_FINISHED) || (gStageData.stageState == STAGE_STATE_RESULTS)) {
                if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
                    // TODO: Remove goto
                    goto lbl;
                }
            }

            if ((p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s)) {
                // TODO: Remove cast
                p->qWorldX = *(volatile s32 *)&cart->qWorldX;
                p->qWorldY = cart->qWorldY;
            } else {
                cart->player = NULL;
            }
        }
    }

    PandaCart_UpdateDisplay();
}

void PandaCart_SnapToTrack(void)
{
    PandaCartEntity *cart = TASK_PAYLOAD(gRunningTask);
    s32 offsetY, offsetX;
    u8 surfaceAngle;
    s32 res;
    u8 idx;

    surfaceAngle = cart->rotation;

    offsetX = -(SIN(surfaceAngle * 4) * 24) >> 6;
    offsetY = +(COS(surfaceAngle * 4) * 24) >> 6;

    surfaceAngle = (u8)(surfaceAngle + 0x20);
    idx = surfaceAngle >> 6;
    switch (surfaceAngle >> 6) {
        case 0: {
            res = Terrain_ScanSurfaceDistance(I(cart->qWorldY + offsetY), I(cart->qWorldX + offsetX), 1, +8, &surfaceAngle, Terrain_ProbeTileAngleAlongY);

            if (res < 8) {
                cart->qWorldY += Q(res);

                if (!(surfaceAngle & 0x1)) {
                    cart->rotation = surfaceAngle;
                }
            }
        } break;

        case 1: {
            res = Terrain_ScanSurfaceDistance(I(cart->qWorldX + offsetX), I(cart->qWorldY + offsetY), 1, -8, &surfaceAngle, Terrain_ProbeTileAngleAlongX);

            if (res < 8) {
                cart->qWorldX -= Q(res);

                if (!(surfaceAngle & 0x1)) {
                    cart->rotation = surfaceAngle;
                }
            }
        } break;

        case 2: {
            cart->rotation = 0;
        } break;

        case 3: {
            res = Terrain_ScanSurfaceDistance(I(cart->qWorldX + offsetX), I(cart->qWorldY + offsetY), 1, +8, &surfaceAngle, Terrain_ProbeTileAngleAlongX);

            if (res < 8) {
                cart->qWorldX += Q(res);

                if (!(surfaceAngle & 0x1)) {
                    cart->rotation = surfaceAngle;
                }
            }
        } break;
    }

    if (res > 8) {
        if (cart->phase == 2) {
            cart->phase = 3;

            if (cart->subPhase == 0) {
                cart->qVelX = Q(IA_PANDA_CART_LAUNCH_SPEED);

                if (cart->travelsLeft) {
                    FLIP_SIGN(cart->qVelX);
                }

                cart->qVelY = -Q(6);
            }

            if (cart->subPhase < 8) {
                cart->subPhase++;
            } else {
                cart->rotation = 0;
            }

            PlayerSfx_Stop(cart->player, SFX_PANDA_CART);
        }
    } else {
        if (cart->phase == 1) {
            cart->phase = 2;
        } else if (cart->phase == 3) {
            cart->phase = 4;
        }

        cart->subPhase = 0;
    }
}

void PandaCart_UpdateDisplay(void)
{
    PandaCartEntity *cart = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &cart->s;
    PlayerActor *p;
    EntityPlacement *me = cart->base.placement;
    s16 worldX, worldY;

    worldX = I(cart->qWorldX);
    worldY = I(cart->qWorldY);

    if (cart->phase == 4) {
        if (cart->player != NULL) {
            p = cart->player;
            p->moveState &= ~MOVE_FLAG_ON_ENTITY;
            cart->player = NULL;
            PlayerSfx_Start(p, SFX_MINECART_DESTROYED);
        }

        cart->subPhase = 0;
        gRunningTask->entryFn = PandaCart_TaskCrashed;
    }

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        if (cart->player != NULL) {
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
        s->x = worldX - gCameraState.x;
        s->y = worldY - gCameraState.y;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void PandaCart_TaskCrashed(void)
{
    PandaCartEntity *cart = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = cart->base.placement;

    switch (cart->subPhase) {
        case 0: {
            cart->subPhase = 10;
            cart->base.counter = 30;
            PandaCart_UpdateStarParticles(cart, 0);
        } break;

        case 10: {
            if (--cart->base.counter == 0) {
                cart->base.counter = 60;
                cart->subPhase = 20;
            }

            PandaCart_UpdateStarParticles(cart, 1);
        } break;

        case 20: {
            if (--cart->base.counter == 0) {
                cart->subPhase = 100;
            }

            PandaCart_UpdateStarParticles(cart, 1);
        } break;

        case 100: {
            MARK_PLACEMENT_PENDING(me, cart->base.savedPlacementX);
            Tasks_Kill(gRunningTask);
            return;
        } break;
    }

    PandaCart_DisplayStarParticles(cart);
}

void PandaCart_InitStarSprites(PandaCartEntity *cart)
{
    u8 tileInfo[4][STAR_TILE_COLUMN_COUNT] = { { 1, ANIM_TILE_BUDGET_VARIANT(ANIMATION_ROCKET, 1) },
                                   { 2, ANIM_TILE_BUDGET_VARIANT(ANIMATION_ROCKET, 2) },
                                   { 3, ANIM_TILE_BUDGET_VARIANT(ANIMATION_ROCKET, 3) },
                                   { 0, 0 } };
    u8 i;
    void *tiles;

    for (i = 0; i < PANDA_SPARK_COUNT; i++) {
        cart->qSparkVel[i].x = 0;
        cart->qSparkVel[i].y = 0;
        cart->qSparkPos[i].x = cart->qWorldX;
        cart->qSparkPos[i].y = cart->qWorldY;
    }

    tiles = cart->s.tiles;

    for (i = 0; i < (s32)ARRAY_COUNT(cart->sparkSprites); i++) {
        SpriteInstance *s = &cart->sparkSprites[i];

        s->tiles = tiles;
        s->animId = ANIMATION_ROCKET;
        s->variant = tileInfo[i][STAR_TILE_COL_VARIANT];
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(8);
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->lastVariantId = -1;
        s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
        s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 0);

        s->x = I(cart->qWorldX) - gCameraState.x;
        s->y = I(cart->qWorldY) - gCameraState.y;
        SpriteAnim_Step(s);

        tiles += tileInfo[i][STAR_TILE_COL_SIZE] * TILE_SIZE_4BPP;
    }
}

void PandaCart_UpdateStarParticles(PandaCartEntity *cart, u8 simulate)
{
    u8 i;

    if (simulate == 0) {
        for (i = 0; i < PANDA_SPARK_COUNT; i++) {
            u16 theta = (LCG_NEXT_U32() % 256u) + (s32)(0.625 * TRIG_STEPS_PER_TURN);
            u16 index = (i % 2u) + 3;
            cart->qSparkVel[i].x = ((COS(theta) * index) / 64);
            cart->qSparkVel[i].y = ((SIN(theta) * index) / 64);
            cart->qSparkPos[i].x = cart->qWorldX;
            cart->qSparkPos[i].y = cart->qWorldY;
        }
    } else {
        for (i = 0; i < PANDA_SPARK_COUNT; i++) {
            cart->qSparkVel[i].y += Q(32. / 256.);

            cart->qSparkPos[i].x += cart->qSparkVel[i].x;
            cart->qSparkPos[i].y += cart->qSparkVel[i].y;
        }
    }
}

void PandaCart_DisplayStarParticles(PandaCartEntity *cart)
{
    u8 particleIndex;
    u8 is;

    for (particleIndex = 0, is = 0; particleIndex < (s32)ARRAY_COUNT(cart->qSparkPos); particleIndex++) {
        SpriteInstance *s = &cart->sparkSprites[is];

        s->x = I(cart->qSparkPos[particleIndex].x) - gCameraState.x;
        s->y = I(cart->qSparkPos[particleIndex].y) - gCameraState.y;

        if (particleIndex < 3) {
            SpriteAnim_Step(s);
        }
        SpriteDraw_Emit(s);

        if (++is >= ARRAY_COUNT(cart->sparkSprites))
            is = 0;
    }
}

void PandaCart_OnDestroy(struct TaskNode *t)
{
    PandaCartEntity *cart = TASK_PAYLOAD(t);
    VramHeap_Release(cart->s.tiles);
}

void PandaCart_InitSprite(SpriteInstance *s)
{
    s->tiles = VramHeap_Acquire(ANIM_TILE_BUDGET(ANIMATION_PANDA_CART) //
                          + ANIM_TILE_BUDGET_VARIANT(ANIMATION_ROCKET, 1) //
                          + ANIM_TILE_BUDGET_VARIANT(ANIMATION_ROCKET, 2) //
                          + ANIM_TILE_BUDGET_VARIANT(ANIMATION_ROCKET, 3));
    s->animId = ANIMATION_PANDA_CART;
    s->variant = 0;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(12);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->hitboxSlots[1].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
    SpriteAnim_Step(s);
}