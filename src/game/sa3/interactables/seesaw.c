#include "global.h"
#include "core.h"
#include "trig.h"
#include "malloc_vram.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/shared/stage/terrain_collision.h"
#include "game/sa3/stage/stage.h"

#include "constants/move_states.h"
#include "constants/songs.h"

typedef struct SeesawEntity {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ SpriteAffineParams tf;
    /* 0x40 */ SpriteInstance ballSprite;
    /* 0x68 */ u16 tiltAngle;
    /* 0x6A */ s16 pad6A;
    /* 0x6C */ s32 qBallX;
    /* 0x70 */ s32 qBallY;
    /* 0x74 */ s16 qBallSpeedX;
    /* 0x76 */ s16 qBallSpeedY;
    /* 0x78 */ u8 playerOnBoard[2];
    /* 0x7A */ u8 pad7A;
    /* 0x7B */ u8 pad7B;
} SeesawEntity;

void Seesaw_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id);
void Seesaw_Display(void);
u32 Seesaw_UpdateBall(u8 sideFlag, u8 isSwinging);
bool32 Seesaw_TryLandPlayer(PlayerActor *p);
void Seesaw_InitSprites(SpriteInstance *s, SpriteInstance *s2);
void Seesaw_OnDestroy(struct TaskNode *t);
s32 Seesaw_PinPlayerToSurface(PlayerActor *p, SpriteInstance *s, s16 worldX, s16 worldY, u16 angle, s16 halfWidth);
void Seesaw_TaskRestSideA(void);
void Seesaw_TaskRestSideB(void);

void Seesaw_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    SeesawEntity *seesaw;
    SpriteInstance *s2;
    SpriteInstance *s;
#ifndef NON_MATCHING
    register SpriteAffineParams *tf asm("r5");
#else
    SpriteAffineParams *tf;
#endif
    struct TaskNode *t;
    u32 startsOnSideA;
    u8 dataFlags;

    dataFlags = me->params.signedParams[4];
    startsOnSideA = (u32)((0 - dataFlags) | dataFlags) >> 0x1F;
    if (startsOnSideA != 0) {
        t = Tasks_Spawn(Seesaw_TaskRestSideA, sizeof(SeesawEntity), 0x2100U, 0U, Seesaw_OnDestroy);
    } else {
        t = Tasks_Spawn(Seesaw_TaskRestSideB, sizeof(SeesawEntity), 0x2100U, 0U, Seesaw_OnDestroy);
    }
    seesaw = TASK_PAYLOAD(t);
    s = &seesaw->s;
    s2 = &seesaw->ballSprite;
    tf = &seesaw->tf;
    seesaw->base.regionX = regionX;
    seesaw->base.regionY = regionY;
    seesaw->base.placement = me;
    seesaw->base.savedPlacementX = me->x;
    seesaw->base.id = id;
    seesaw->playerOnBoard[0] = 0;
    seesaw->playerOnBoard[1] = 0;

    if (startsOnSideA != 0) {
        seesaw->tiltAngle = 84;
    } else {
        seesaw->tiltAngle = 1024 - 84;
    }
    seesaw->qBallSpeedX = 0;
    seesaw->qBallSpeedY = 0;
    s->x = WORLD_FROM_REGION_PX(me->x * TILE_WIDTH, regionX);
    s->y = WORLD_FROM_REGION_PX(me->y * TILE_WIDTH, regionY);

    if (startsOnSideA != 0) {
        seesaw->qBallX = Q(s->x + 24);
    } else {
        seesaw->qBallX = Q(s->x - 24);
    }

    seesaw->qBallY = Q(s->y + 5);
    s2->x = s->x;
    s2->y = s->y;
    tf->qScaleX = Q(1);
    tf->qScaleY = Q(1);
    tf->rotation = 0;
    MARK_PLACEMENT_SPAWNED(me);
    Seesaw_InitSprites(s, s2);
}

s32 Seesaw_UpdateWaiting(u8 sideFlag)
{
    SeesawEntity *seesaw;
    SpriteInstance *s;
    s32 flipTriggered = 0;
    s16 worldX;
    s16 worldY;
    u8 i;
    PlayerActor *p;
    s32 clearAirborne;
    s16 qTempSpeedAirY;
    s32 qTempWorldY;
    u32 intangible;
    u32 prevMoveState;
    u32 curMoveState;
    u32 contactMoveState;
    u32 contact;
    EntityPlacement *me;

    seesaw = TASK_PAYLOAD(gRunningTask);
    me = seesaw->base.placement;
    s = &seesaw->s;

    worldX = (s32)(u16)((seesaw->base.savedPlacementX * 8) + (seesaw->base.regionX << 8));
    worldY = (s32)(u16)((me->y * 8) + (seesaw->base.regionY << 8));

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = PLAYER_FROM_SLOT_B(i);
        intangible = EntitiesManager_IsPlayerIntangible(p);
        if (intangible == 0) {
            contact = Player_GetSpriteHitboxContact(s, worldX, worldY, 0, p, 0, 0);
            if (contact == 0) {
                if (seesaw->playerOnBoard[i]) {
                    prevMoveState = p->moveState;
                    if ((MOVE_FLAG_ON_ENTITY & prevMoveState) && (p->touchedSprite == s)) {
                        p->moveState = prevMoveState & ~MOVE_FLAG_ON_ENTITY;
                        p->touchedSprite = (SpriteInstance *)NULL;
                    }
                    seesaw->playerOnBoard[i] = 0;
                }
            } else {
                contactMoveState = p->moveState;
                if (!(contactMoveState & MOVE_FLAG_ON_ENTITY) || (p->touchedSprite != s)) {
                    if (sideFlag != 0) {
                        if (0x80000 & contact) {
                            if (0x10 & p->heldKeys) {
                                p->qWorldX += Q(1);
                                p->moveState = contactMoveState | MOVE_FLAG_PUSHING;
                            }
                            p->qWorldX += (s16)(contact & 0xFF00);
                            p->qSpeedGround = 0;
                            p->qSpeedAirX = 0;
                        } else {
                            goto block_24;
                        }
                    } else if (0x40000 & contact) {
                        if (0x20 & p->heldKeys) {
                            p->qWorldX -= Q(1);
                            p->moveState |= MOVE_FLAG_PUSHING;
                        }
                        p->qWorldX += (s16)(contact & 0xFF00);
                        p->qSpeedGround = 0;
                        p->qSpeedAirX = 0;
                    } else {
                    block_24:
                        if (Seesaw_TryLandPlayer(p) == 1) {
                            seesaw->playerOnBoard[i] = 1;
                            p->moveState |= MOVE_FLAG_ON_ENTITY;
                            p->touchedSprite = s;
                            if (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
                                PlayerState_AssignHandler(p, Player_EnterTagChargedGround);
                            } else {
                                PlayerState_AssignHandler(p, Player_EnterIdle);
                            }
                            goto block_29;
                        }
                    }
                } else {
                block_29:
                    if (seesaw->playerOnBoard[i] != 0) {
                        if (((sideFlag != 0) && (worldX > I(p->qWorldX))) || ((sideFlag == 0) && (worldX < I(p->qWorldX)))) {
                            qTempSpeedAirY = p->qSpeedAirY;
                            qTempWorldY = p->qWorldY;
                            if (0x10000 & Player_CollideSolidSprite(s, worldX, worldY, p, 0U)) {
                                p->moveState |= MOVE_FLAG_IN_AIR;
                                p->qSpeedAirY = qTempSpeedAirY;
                                p->qWorldY = qTempWorldY;
                                flipTriggered = 1;
                            }
                            if (((Player_HitboxOverlapsSprite(s, worldX, worldY, 0, p, 0) == 1) && (p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s))
                                || ((p->moveState & MOVE_FLAG_IN_AIR) && ((s32)p->qSpeedAirY > 0))) {
                                flipTriggered |= Seesaw_PinPlayerToSurface(p, s, (s16)worldX, worldY, (s32)(u16)seesaw->tiltAngle, 0x30);
                            } else {
                                PlayerCollision_DetachFromSprite(s, p);
                            }
                        } else {
                            if (Seesaw_PinPlayerToSurface(p, s, (s16)worldX, worldY, (s32)(u16)seesaw->tiltAngle, 0x30) == 0) {
                                curMoveState = p->moveState;
                                if ((((MOVE_FLAGS_JUMPING & curMoveState) != MOVE_FLAGS_JUMPING) || ((s32)p->qSpeedAirY <= 0))
                                    && (curMoveState & MOVE_FLAG_IN_AIR)
                                    && ((Terrain_MeasureTileDistance((s32)p->qWorldY >> 8, (s32)p->qWorldX >> 8, (s32)p->layer, 8, Terrain_ProbeTileAlongY)
                                         <= 4)
                                        || ((p->moveState & MOVE_FLAG_IN_AIR) && ((s32)p->qSpeedAirY < 0)))) {
                                    clearAirborne = 0;
                                } else {
                                    clearAirborne = 1;
                                }
                                PlayerCollision_DetachFromSprite(s, p);
                                if (clearAirborne != 0) {
                                    p->moveState &= ~MOVE_FLAG_IN_AIR;
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    flipTriggered |= Seesaw_UpdateBall(sideFlag, 0U);

    return flipTriggered;
}

void Seesaw_UpdateSwinging(u8 sideFlag)
{
    s16 worldX, worldY;
    SpriteInstance *s;
    s16 dx;
    u32 coll;
    u8 i;

    PlayerActor *p;
    SeesawEntity *seesaw = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = seesaw->base.placement;

    s = &seesaw->s;
    worldX = WORLD_FROM_REGION_PX(seesaw->base.savedPlacementX * TILE_WIDTH, seesaw->base.regionX);
    worldY = WORLD_FROM_REGION_PX(me->y * TILE_WIDTH, seesaw->base.regionY);

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = PLAYER_FROM_SLOT_B(i);
        if (!EntitiesManager_IsPlayerIntangible(p)) {
            coll = Player_GetSpriteHitboxContact(s, worldX, worldY, 0, p, 0, 0);
            if (coll == 0) {
                if (seesaw->playerOnBoard[i] != 0) {
                    if ((MOVE_FLAG_ON_ENTITY & p->moveState) && (p->touchedSprite == s)) {
                        p->moveState &= ~MOVE_FLAG_ON_ENTITY;
                        p->touchedSprite = NULL;
                    }
                    seesaw->playerOnBoard[i] = 0;
                }
            } else {
                if (!(p->moveState & MOVE_FLAG_ON_ENTITY) || (p->touchedSprite != s)) {
                    if (sideFlag != 0) {
                        if (0x80000 & coll) {
                            if (0x10 & p->heldKeys) {
                                p->qWorldX += 0x100;
                                p->moveState |= MOVE_FLAG_PUSHING;
                            }
                            p->qWorldX += (s16)(coll & 0xFF00);
                            p->qSpeedGround = 0;
                            p->qSpeedAirX = 0;
                        } else {
                            goto block_24;
                        }
                    } else if (0x40000 & coll) {
                        if (DPAD_LEFT & p->heldKeys) {
                            p->qWorldX -= Q(1);
                            p->moveState |= MOVE_FLAG_PUSHING;
                        }
                        p->qWorldX += (s16)(coll & 0xFF00);
                        p->qSpeedGround = 0;
                        p->qSpeedAirX = 0;
                    } else {
                    block_24:
                        if (Seesaw_TryLandPlayer(p) == 1) {
                            seesaw->playerOnBoard[i] = 1;
                            p->moveState |= MOVE_FLAG_ON_ENTITY;
                            p->touchedSprite = s;
                            if (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
                                PlayerState_AssignHandler(p, Player_EnterTagChargedGround);
                            } else {
                                PlayerState_AssignHandler(p, Player_EnterIdle);
                            }
                            goto block_29;
                        }
                    }
                } else {
                block_29:
                    if (seesaw->playerOnBoard[i] != 0) {
                        if (sideFlag != 0) {
                            if (worldX < I(p->qWorldX)) {
                                goto block_34;
                            }
                            goto block_38;
                        }
                        if (worldX > I(p->qWorldX)) {
                        block_34:
                            if (Seesaw_PinPlayerToSurface(p, s, worldX, worldY, seesaw->tiltAngle, 0x30) == 1) {
                                PlayerCollision_DetachFromSprite(s, p);
                                dx = I(p->qWorldX) - worldX;
                                p->qSpeedAirY = ((s32)(0 - (ABS(dx) << 10)) >> 5) - Q(5);
                                p->identityBits.launchedIntoAir = 1;
                                PlayerState_AssignHandler(p, Player_EnterLaunchUp);
                                PlayerSfx_Start(p, SFX_WAGGLE_COIL);
                            }
                        } else {
                        block_38:
                            if ((p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s)) {
                                p->qWorldY += Q(16);
                                if (Seesaw_PinPlayerToSurface(p, s, worldX, worldY, seesaw->tiltAngle, 0x30) == 0) {
                                    p->qWorldY -= Q(16);
                                    PlayerCollision_DetachFromSprite(s, p);
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    Seesaw_UpdateBall(sideFlag, 1);
}

u32 Seesaw_UpdateBall(u8 sideFlag, u8 isSwinging)
{
    s32 unusedA;
    s32 unusedB;
    s32 ballLanded = 0;
    s32 unusedC;
    s32 surfaceBaseY;
    s16 worldX, worldY;
    s32 ballX;
    s32 unusedD;
    s16 dist;
    s32 ballY;
    u32 unusedE;
    u8 playerIdx;
    s16 w;
    s32 sinVal;
    s32 qSinVal;
    s32 unusedF;

    PlayerActor *p;
    SeesawEntity *seesaw = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = seesaw->base.placement;
    SpriteInstance *s2 = &seesaw->ballSprite;

    worldX = WORLD_FROM_REGION_PX((seesaw->base.savedPlacementX * TILE_WIDTH), seesaw->base.regionX);
    worldY = WORLD_FROM_REGION_PX(me->y * TILE_WIDTH, seesaw->base.regionY);
    seesaw->qBallSpeedY += Q(32. / 256.);
    if (seesaw->qBallSpeedY > Q(6)) {
        seesaw->qBallSpeedY = Q(6);
    }
    seesaw->qBallY += seesaw->qBallSpeedY;

    for (playerIdx = 0; playerIdx < 2; playerIdx++) {
        p = PLAYER_FROM_SLOT_B(playerIdx);
        Player_HurtOnSpriteHitbox(s2, I(seesaw->qBallX), I(seesaw->qBallY), 0U, p);
    }

    ballX = I(seesaw->qBallX);
    w = (ballX - worldX);
    sinVal = ((w * SIN(seesaw->tiltAngle)) << 2);
    qSinVal = Q(worldY + (sinVal >> 16));

    if (seesaw->qBallY >= qSinVal) {
        seesaw->qBallY = qSinVal;
        if (isSwinging != 0) {
            if (((sideFlag != 0) && (worldX < ballX)) || ((sideFlag == 0) && (worldX > ballX))) {
                seesaw->qBallSpeedY = -Q(6);
                seesaw->qBallSpeedX = (worldX > I(seesaw->qBallX)) ? +160 : -160;
            }
        } else {
            if (((sideFlag != 0) && (worldX > ballX)) || ((sideFlag == 0) && (worldX < ballX))) {
                ballLanded = 1;
            }
        }
    } else {
        seesaw->qBallX += seesaw->qBallSpeedX;
        if (worldX > I(seesaw->qBallX)) {
            dist = worldX - I(seesaw->qBallX);
        } else {
            dist = I(seesaw->qBallX) - worldX;
        }

        if (dist > 30) {
            if (worldX > I(seesaw->qBallX)) {
                seesaw->qBallX = Q(worldX - 30);
            } else {
                seesaw->qBallX = Q(worldX + 30);
            }
        }
    }
    ballY = I(seesaw->qBallY);
    surfaceBaseY = WORLD_FROM_REGION_PX((seesaw->base.placement->y * TILE_WIDTH), seesaw->base.regionY);
    if (ballY > (surfaceBaseY + 4)) {
        seesaw->qBallY = Q(surfaceBaseY) + Q(4);
    }
    return ballLanded;
}

void Seesaw_TaskSwingToB()
{
    SeesawEntity *seesaw = TASK_PAYLOAD(gRunningTask);

    Seesaw_UpdateSwinging(1);

    seesaw->tiltAngle -= 20;
    seesaw->tiltAngle &= 0x3FF;

    if ((seesaw->tiltAngle > 512) && (seesaw->tiltAngle < 940)) {
        seesaw->tiltAngle = 940;
        gRunningTask->entryFn = Seesaw_TaskRestSideB;
    }

    Seesaw_Display();
}

void Seesaw_TaskSwingToA()
{
    SeesawEntity *seesaw = TASK_PAYLOAD(gRunningTask);

    Seesaw_UpdateSwinging(0);

    seesaw->tiltAngle += 20;
    seesaw->tiltAngle &= 0x3FF;

    if ((seesaw->tiltAngle > 84) && (seesaw->tiltAngle < 512)) {
        seesaw->tiltAngle = 84;
        gRunningTask->entryFn = Seesaw_TaskRestSideA;
    }

    Seesaw_Display();
}

u32 Seesaw_TryLandPlayer(PlayerActor *p)
{
    s16 worldX, worldY;
    s16 dx;
    s32 playerFeetY;

    u32 result = 0;
    SeesawEntity *seesaw = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = seesaw->base.placement;
    SpriteInstance *s = &seesaw->s;
    s32 surfaceY = seesaw->tiltAngle;
    s32 sinVal;
    s16 surfaceOffset;

    worldX = WORLD_FROM_REGION_PX(seesaw->base.savedPlacementX * TILE_WIDTH, seesaw->base.regionX);
    worldY = WORLD_FROM_REGION_PX(me->y * TILE_WIDTH, seesaw->base.regionY);

    dx = I(p->qWorldX) - worldX;
    if (ABS(dx) > 32) {
        PlayerCollision_DetachFromSprite(s, p);
        return FALSE;
    }

    sinVal = SIN(surfaceY);
    surfaceOffset = ((dx * sinVal * 4) >> 16);
    surfaceY = worldY + surfaceOffset;
    playerFeetY = I(p->qWorldY) + p->spriteOffsetY;

    if (p->identityBits.animState == PAS_HANG_FROM_PARTNER || p->identityBits.animState == PAS_HANG_FROM_PARTNER_TURN) {
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            playerFeetY -= 32;
        } else {
            playerFeetY += 32;
        }
    }

    if ((playerFeetY > surfaceY) && (playerFeetY < (surfaceY + 8)) && (p->qSpeedAirY >= 0)) {
        p->qWorldY = (playerFeetY - p->spriteOffsetY) << 8;
        result = 1;
    }

    return result;
}

void Seesaw_InitSprites(SpriteInstance *s, SpriteInstance *s2)
{
    s32 tilesBall;
    u16 anim;
    u8 variantA, variantB;
    u32 unusedValue;
    s32 tileCount;
    u8 *vram;

    if (gStageData.zone == 6) {
        anim = 0x3C8;
        variantA = 0;
        variantB = 3;
        tilesBall = 40;
        tileCount = 44;
    } else {
        anim = 0x375;
        variantA = 0;
        variantB = 3;
        tilesBall = 48;
        tileCount = 52;
    }

    vram = VramHeap_Acquire(tileCount);

    s->tiles = vram;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->animId = anim;
    s->variant = variantA;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->frameFlags = 0x1000;
    s2->tiles = vram + (tilesBall * TILE_SIZE_4BPP);
    s2->oamOrderBits = SPRITE_OAM_ORDER_BITS(23);
    s2->animId = anim;
    s2->variant = variantB;
    s2->qFrameTimer = 0;
    s2->lastVariantId = -1;
    s2->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s2->paletteSlot = 0;
    s2->frameFlags = 0x1000;
    SpriteAnim_Step(s);
    SpriteAnim_Step(s2);
}

void Seesaw_Display()
{
    EntityPlacement *me;
    PlayerActor *p;
    SpriteInstance *s;
    s16 worldX;
    s16 worldY;
    u16 angleFromFlat;
    u32 angle;
    s16 i;
    u8 variant;

    SeesawEntity *seesaw = TASK_PAYLOAD(gRunningTask);

    s = &seesaw->s;
    me = seesaw->base.placement;
    worldX = WORLD_FROM_REGION_PX(seesaw->base.savedPlacementX * TILE_WIDTH, seesaw->base.regionX);
    worldY = WORLD_FROM_REGION_PX(me->y * TILE_WIDTH, seesaw->base.regionY);

    if (EntitiesManager_IsWorldPosInRange(worldX, worldY) == 0) {
        for (i = 0; i < 2; i++) {
            p = PLAYER_FROM_SLOT_B(i);
            PlayerCollision_DetachFromSprite(s, p);
        }
        MARK_PLACEMENT_PENDING(me, seesaw->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    }

    angle = 0x3FF & seesaw->tiltAngle;
    if (angle > 0x200U) {
        FRAME_BIT_LOWER(s, X_FLIP);
    } else {
        FRAME_BIT_RAISE(s, X_FLIP);
    }

    if (angle > 0x200U) {
        s32 v = 0x400 - angle;
        if (v < 0) {
            angleFromFlat = angle - 0x400;
        } else {
            angleFromFlat = v;
        }
    } else {
        angleFromFlat = angle;
    }
    variant = 0;
    if (angleFromFlat > 27) {
        if (angleFromFlat < 56) {
            variant = 1;
        } else {
            variant = 2;
        }
    }

    s->variant = variant;
    s->x = worldX - gCameraState.x;
    s->y = worldY - gCameraState.y;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    s = &seesaw->ballSprite;
    s->x = I(seesaw->qBallX) - gCameraState.x;
    s->y = I(seesaw->qBallY) - gCameraState.y;
    SpriteDraw_Emit(s);
}

void Seesaw_OnDestroy(struct TaskNode *t)
{
    SeesawEntity *seesaw = TASK_PAYLOAD(t);
    VramHeap_Release(seesaw->s.tiles);
}

s32 Seesaw_PinPlayerToSurface(PlayerActor *p, SpriteInstance *s, s16 worldX, s16 worldY, u16 angle, s16 halfWidth)
{
    s16 dx;
    s32 unusedValue;
    s32 res;
    s32 surfaceY;
    s32 qTargetY;
    s32 pinned;
    s16 surfaceOffset;
    s32 sinVal;

    pinned = 0;
    dx = I(p->qWorldX) - worldX;

    if (ABS(dx) >= halfWidth) {
        PlayerCollision_DetachFromSprite(s, p);
        return 0;
    }

    sinVal = SIN(angle);
    surfaceOffset = ((dx * sinVal * 4) >> 16);
    surfaceY = worldY + surfaceOffset;

    if (MOVE_FLAG_SPINNING & p->moveState) {
        qTargetY = Q(surfaceY - 0xB);
    } else {
        qTargetY = Q(surfaceY - 0x10);
    }

    if ((p->qWorldY >= qTargetY)
        || ((((MOVE_FLAG_ON_ENTITY | MOVE_FLAG_IN_AIR) & p->moveState) == MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s))) {
        pinned = 1;
        p->qWorldY = qTargetY;
        res = Terrain_ScanSurfaceDistance(I(p->qWorldY), I(p->qWorldX), p->layer, 8, NULL, Terrain_ProbeTileAngleAlongY);
        if (res < 0) {
            p->qWorldY += Q(res);
        }
        p->moveState = (p->moveState | MOVE_FLAG_ON_ENTITY) & ~MOVE_FLAG_IN_AIR;
        p->touchedSprite = s;
    }
    return pinned;
}

void Seesaw_TaskRestSideA(void)
{
    SeesawEntity *seesaw = TASK_PAYLOAD(gRunningTask);

    if (Seesaw_UpdateWaiting(1)) {
        gRunningTask->entryFn = Seesaw_TaskSwingToB;
    }

    Seesaw_Display();
}

void Seesaw_TaskRestSideB(void)
{
    SeesawEntity *seesaw = TASK_PAYLOAD(gRunningTask);

    if (Seesaw_UpdateWaiting(0)) {
        gRunningTask->entryFn = Seesaw_TaskSwingToA;
    }

    Seesaw_Display();
}
