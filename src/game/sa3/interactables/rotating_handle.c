#include "global.h"
#include "core.h"
#include "sprite.h"
#include "trig.h"
#include "malloc_vram.h"
#include "lib/m4a/m4a.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"
#include "constants/zones.h"

typedef struct {
    /* 0x00 */ EntitySpawnRefHandle base;
    /* 0x10 */ SpriteInstance s;
    /* 0x38 */ u16 qAngle;
    /* 0x3A */ s16 qAngularSpeed;
    /* 0x3C */ u8 entryQuadrant;
    /* 0x3D */ u8 playerIndex;
    /* 0x40 */ PlayerActor *player;
} RotatingHandleEntity;

void RotatingHandle_TaskAwaitGrab(void);
void RotatingHandle_UpdateDisplay(s16 skipDespawnCheck);
void RotatingHandle_TaskSpin(void);
void RotatingHandle_TaskSlowDown(void);
void RotatingHandle_InitSprite(SpriteInstance *s);
void RotatingHandle_OnDestroy(struct TaskNode *t);

void RotatingHandle_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(RotatingHandle_TaskAwaitGrab, sizeof(RotatingHandleEntity), 0x2100, 0, RotatingHandle_OnDestroy);
    RotatingHandleEntity *handle = TASK_PAYLOAD(t);
    SpriteInstance *s = &handle->s;

    handle->base.regionX = regionX;
    handle->base.regionY = regionY;
    handle->base.placement = me;
    handle->base.savedPlacementX = me->x;
    handle->base.id = id;

    handle->qAngle = 0;
    handle->qAngularSpeed = 0;
    handle->entryQuadrant = 0;
    handle->playerIndex = 0;
    handle->player = NULL;
    handle->base.qSpeedAirX = 0;
    handle->base.qSpeedAirY = 0;

    // NOTE: SpriteInstance.x|y should be screen pos, not world pos!
    s->x = WORLD_FROM_REGION_TILE(me->x, regionX);
    s->y = WORLD_FROM_REGION_TILE(me->y, regionY);

    MARK_PLACEMENT_SPAWNED(me);

    RotatingHandle_InitSprite(s);
}

void RotatingHandle_UpdateDisplay(s16 skipDespawnCheck)
{
    RotatingHandleEntity *handle = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &handle->s;
    EntityPlacement *me = handle->base.placement;
    s16 worldX, worldY;

    worldX = WORLD_FROM_REGION_TILE(handle->base.savedPlacementX, handle->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, handle->base.regionY);

    if (!skipDespawnCheck && !EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        MARK_PLACEMENT_PENDING(me, handle->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    }

    s->x = worldX - gCameraState.x;
    s->y = worldY - gCameraState.y;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void RotatingHandle_TaskAwaitGrab(void)
{
    s32 grabbed = 0;
    RotatingHandleEntity *handle = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &handle->s;
    EntityPlacement *me = handle->base.placement;
    s32 worldX, worldY;
    u8 i;

    worldX = WORLD_FROM_REGION_TILE(handle->base.savedPlacementX, handle->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, handle->base.regionY);

    s->x = worldX - gCameraState.x;
    s->y = worldY - gCameraState.y;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = PLAYER_FROM_SLOT_B(i);

        if ((p->identityBits.inputSource != 2) && (PLAY_MODE_IS_SOLO(ACTIVE_PLAY_MODE) || p->identityBits.inputSource != 3) && !grabbed
            && !EntitiesManager_IsPlayerIntangible(p) && (Player_HitboxOverlapsSprite(s, worldX, worldY, 0, p, 0) == 1)) {
            s32 speedSum;
            grabbed = 1;
            handle->player = p;
            handle->playerIndex = i;
            handle->qAngle = 0;
            speedSum = ABS(p->qSpeedAirX);
            speedSum += ABS(p->qSpeedAirY);
            handle->qAngularSpeed = speedSum;

            CLAMP_IN_PLACE_LOW_THEN_HIGH(handle->qAngularSpeed, 0xE0, 0x180);

            if (p->qSpeedAirX > 0) {
                p->moveState &= ~MOVE_FLAG_FACING_LEFT;

                if (I(p->qWorldY) > worldY) {
                    FRAME_BIT_RAISE(s, X_FLIP);
                    p->identityBits.animState = PAS_ROTATING_HANDLE_FROM_BELOW;
                    handle->entryQuadrant = 0;
                } else {
                    FRAME_BIT_LOWER(s, X_FLIP);
                    p->identityBits.animState = PAS_ROTATING_HANDLE_FROM_ABOVE;
                    handle->entryQuadrant = grabbed;
                }
            } else {
                p->moveState |= grabbed;

                if (I(p->qWorldY) > worldY) {
                    FRAME_BIT_LOWER(s, X_FLIP);
                    p->identityBits.animState = PAS_ROTATING_HANDLE_FROM_BELOW;
                    handle->entryQuadrant = 2;
                } else {
                    FRAME_BIT_RAISE(s, X_FLIP);
                    p->identityBits.animState = PAS_ROTATING_HANDLE_FROM_ABOVE;
                    handle->entryQuadrant = 3;
                }
            }

            p->qWorldX = Q(worldX);
            p->qWorldY = Q(worldY);
            p->identityBits.animPattern = 0;

            p->identityBits.forceAnimRestart = 1;
            PlayerTag_AbortCharge(p);
            PlayerSfx_Start(p, SFX_ROTATING_HANDLE);

            p->reserved99 = 0;
            handle->base.qSpeedAirX = p->qSpeedAirX;
            handle->base.qSpeedAirY = p->qSpeedAirY;

            p->moveState |= MOVE_FLAG_NO_PLAYER_BUMP;
            p->moveState |= MOVE_FLAG_OBJECT_CONTROLLED;
            gRunningTask->entryFn = RotatingHandle_TaskSpin;
        }
    }

    RotatingHandle_UpdateDisplay(0);
}

void RotatingHandle_TaskSpin(void)
{
    s32 worldX;
    s32 worldY;
    u32 angle;
    u8 pid;
    PlayerActor *p;
#ifndef NON_MATCHING
    // TODO: Fake-match
    register struct TaskNode **pt0 asm("r3") = &gRunningTask;
    RotatingHandleEntity *handle = TASK_PAYLOAD(*pt0);
#else
    RotatingHandleEntity *handle = TASK_PAYLOAD(gRunningTask);
#endif
    SpriteInstance *s = &handle->s;
    EntityPlacement *me = handle->base.placement;

    worldX = WORLD_FROM_REGION_TILE(handle->base.savedPlacementX, handle->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, handle->base.regionY);
    handle->qAngle = (handle->qAngle + handle->qAngularSpeed) & 0x3FF0;
    angle = handle->qAngle >> 4;
    s->x = worldX - gCameraState.x;
    s->y = worldY - gCameraState.y;
    for (pid = 0; pid < 2; pid++) {
#ifndef NON_MATCHING
        // TODO: Fake-match
        asm("" ::"r"(s));
        asm("" ::"r"(s));
        asm("" ::"r"(s));
        asm("" ::"r"(s));
        asm("" ::"r"(worldY));
        asm("" ::"r"(angle));
        asm("" ::"r"(angle));
#endif
        p = PLAYER_FROM_SLOT_B(pid);

        if (PLAY_MODE_IS_LINKED(ACTIVE_PLAY_MODE) && (p->identityBits.inputSource == 3)) {
            continue;
        }
        if (handle->playerIndex != pid) {
            PlayerActor *attachedPlayer;
            if (p->moveState & (MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_DEAD)) {
                continue;
            }
            if (Player_HitboxOverlapsSprite(s, worldX, worldY, 0, p, 0) != 1) {
                continue;
            }
            attachedPlayer = handle->player;
            if (attachedPlayer->identityBits.inputSource == 2) {
                attachedPlayer->newKeys |= gStageData.padLayout.keyJump;
                p->qSpeedAirX >>= 1;
                p->qSpeedAirY >>= 1;
#ifndef NON_MATCHING
                // TODO: Fake-match
                {
                    register struct TaskNode **pt asm("r2") = &gRunningTask;
                    register struct TaskNode *t asm("r0") = *pt;
                    register TaskEntryFn fn asm("r1") = RotatingHandle_TaskSlowDown;
                    t->entryFn = fn;
                }
#else
                gRunningTask->entryFn = RotatingHandle_TaskSlowDown;
#endif
                continue;
            } else if ((attachedPlayer->identityBits.inputSource == 1) && (p->identityBits.inputSource == 2)) {
                RotatingHandle_UpdateDisplay(1);
                return;
            }
        } else {
            if (p->identityBits.animState == PAS_HURT) {
                PlayerActor *grabber = handle->player;
                grabber->newKeys |= gStageData.padLayout.keyJump;
                p->qSpeedAirX >>= 1;
                p->qSpeedAirY >>= 1;
#ifndef NON_MATCHING
                // TODO: Fake-match
                {
                    register struct TaskNode **pt asm("r1") = &gRunningTask;
                    register struct TaskNode *t asm("r0") = *pt;
                    register TaskEntryFn fn asm("r2") = RotatingHandle_TaskSlowDown;
                    t->entryFn = fn;
                }
#else
                gRunningTask->entryFn = RotatingHandle_TaskSlowDown;
#endif
                return;
            }
            if ((u32)(u16)((u16)p->identityBits.animState - PAS_ROTATING_HANDLE_FROM_BELOW) > 1U) {
#ifndef NON_MATCHING
                // TODO: Fake-match
                {
                    register struct TaskNode **pt asm("r1") = &gRunningTask;
                    register struct TaskNode *t asm("r0") = *pt;
                    register TaskEntryFn fn asm("r2") = RotatingHandle_TaskSlowDown;
                    t->entryFn = fn;
                }
#else
                gRunningTask->entryFn = RotatingHandle_TaskSlowDown;
#endif
                return;
            }
            p->qSpeedAirX = (s16)handle->base.qSpeedAirX;
            p->qSpeedAirY = (s16)handle->base.qSpeedAirY;
        }

        if (((MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_DEAD) & p->moveState) || (p->stateFn == PlayerState_GoalVictoryPose)) {
            p->moveState &= ~MOVE_FLAG_OBJECT_CONTROLLED;
#ifndef NON_MATCHING
            // TODO: Fake-match
            {
                register struct TaskNode **pt asm("r1") = &gRunningTask;
                register struct TaskNode *t asm("r0") = *pt;
                register TaskEntryFn fn asm("r2") = RotatingHandle_TaskSlowDown;
                t->entryFn = fn;
            }
            asm("");
#else
            gRunningTask->entryFn = RotatingHandle_TaskSlowDown;
#endif
        } else {
            if (p->newKeys & gStageData.padLayout.keyJump) {
                s32 exitAngle;
                p->identityBits.launchedIntoAir = 1;
                PlayerState_AssignHandler(p, Player_EnterSpinFall);
                p->moveState &= ~(MOVE_FLAG_OBJECT_CONTROLLED | MOVE_FLAG_NO_AIR_CONTROL);
#ifndef NON_MATCHING
                // TODO: Fake-match
                {
                    register struct TaskNode **pt asm("r1") = &gRunningTask;
                    register struct TaskNode *t asm("r0") = *pt;
                    register TaskEntryFn fn asm("r2") = RotatingHandle_TaskSlowDown;
                    t->entryFn = fn;
                }
#else
                gRunningTask->entryFn = RotatingHandle_TaskSlowDown;
#endif
                PlayerSfx_Stop(p, SFX_ROTATING_HANDLE);

                switch (handle->entryQuadrant) {
                    case 0:
                        exitAngle = (0x20 - angle) & 0x3FF;
                        p->qWorldX += ({
#ifndef NON_MATCHING
                            // TODO: Fake-match
                            register s32 sv asm("r1");
                            register const s16 *pSin asm("r2");
                            register s32 z asm("r0");
                            asm("mov %1, %3\n\tmov %2, #0\n\tldrsh %0, [%1, %2]"
                                : "=l"(sv), "=l"(pSin), "=l"(z)
                                : "r"(&SIN(angle)));
#else
                            s32 sv = SIN(angle);
#endif
                            sv >> 1;
                        });
                        goto add_y;
                    case 1:
                        exitAngle = (angle + 0x20) & 0x3FF;
                        p->qWorldX += ({
#ifndef NON_MATCHING
                            // TODO: Fake-match
                            register s32 sv asm("r1");
                            register const s16 *pSin asm("r2");
                            register s32 z asm("r0");
                            asm("mov %1, %3\n\tmov %2, #0\n\tldrsh %0, [%1, %2]"
                                : "=l"(sv), "=l"(pSin), "=l"(z)
                                : "r"(&SIN(angle)));
#else
                            s32 sv = SIN(angle);
#endif
                            sv >> 1;
                        });
                        goto sub_y;
                    case 2:
#ifndef NON_MATCHING
                        // TODO: Fake-match
                        {
                            register s32 c480 = angle + 0x1E0;
                            register s32 mask2 asm("r1");
                            asm("" : "+r"(c480));
                            mask2 = 0x3FF;
                            exitAngle = c480 & mask2;
                        }
#else
                        exitAngle = (angle + 0x1E0) & 0x3FF;
#endif
                        p->qWorldX -= ({
                            s32 sv = SIN(angle);
                            sv >> 1;
                        });
                    add_y:
#ifndef NON_MATCHING
                        // TODO: Fake-match
                        {
                            register s32 c256 asm("r1") = 256;
                            register s32 off asm("r0") = angle + c256;
                            register const u8 *tbl asm("r2");
                            s32 cv;
                            off <<= 1;
                            tbl = (const u8 *)kTrigSineSamples;
                            cv = *(const s16 *)(off + (s32)tbl);
                            p->qWorldY += cv >> 1;
                        }
#else
                        p->qWorldY += ({
                            s32 cv = COS(angle);
                            cv >> 1;
                        });
#endif
                        break;
                    case 3:
#ifndef NON_MATCHING
                        // TODO: Fake-match
                        {
                            register s32 c544 asm("r1") = 0x220;
                            register s32 tmp asm("r0");
                            register s32 mask3 asm("r2");
                            asm("" : "+r"(c544));
                            tmp = c544;
                            asm("" : "+r"(tmp));
                            exitAngle = tmp - angle;
                            asm("" : "+r"(exitAngle));
                            mask3 = 0x3FF;
                            exitAngle &= mask3;
                        }
#else
                        exitAngle = (0x220 - angle) & 0x3FF;
#endif
                        p->qWorldX -= ({
                            s32 sv = SIN(angle);
                            sv >> 1;
                        });
                    sub_y:
#ifndef NON_MATCHING
                        // TODO: Fake-match
                        {
                            register s32 c256 asm("r1") = 256;
                            register s32 off asm("r0") = angle + c256;
                            register const u8 *tbl asm("r2");
                            s32 cv;
                            off <<= 1;
                            tbl = (const u8 *)kTrigSineSamples;
                            cv = *(const s16 *)(off + (s32)tbl);
                            p->qWorldY -= cv >> 1;
                        }
#else
                        p->qWorldY -= ({
                            s32 cv = COS(angle);
                            cv >> 1;
                        });
#endif
                        break;
                    default:
                        exitAngle = 0;
                        break;
                }
#ifndef NON_MATCHING
                // TODO: Fake-match
                asm("" ::"r"(exitAngle));
#endif
                p->qSpeedAirX = (s16)Div(COS(exitAngle) * 2, 17);
#ifndef NON_MATCHING
                // TODO: Fake-match
                {
                    register s32 off asm("r4") = exitAngle << 1;
                    register const u8 *tbl asm("r2") = (const u8 *)kTrigSineSamples;
                    off += (s32)tbl;
                    p->qSpeedAirY = (s16)Div(*(const s16 *)off * 2, 17);
                }
#else
                p->qSpeedAirY = (s16)Div(SIN(exitAngle) * 2, 17);
#endif
                p->identityBits.forceAnimRestart = 1;
            } else {
                u8 pattern;
#ifndef NON_MATCHING
                // TODO: Fake-match
                s32 matchingVal = p->identityBits.animState;
                asm("" ::"r"(matchingVal));
#endif
                pattern = (u8)Div(angle, 86);
                if ((u32)pattern > 0xBU) {
                    pattern = 0xB;
                }
                s->animId = ANIMATION_ROTATING_HANDLE;
                s->variant = pattern;
                s->lastVariantId = -1;
                p->identityBits.animPattern = (u16)pattern;
                p->identityBits.forceAnimRestart = 1;
                p->qWorldX = Q(worldX);
                p->qWorldY = Q(worldY);
                p->qSpeedAirX = 0;
                p->qSpeedAirY = 0;
            }
        }
    }
    RotatingHandle_UpdateDisplay(1);
}

void RotatingHandle_TaskSlowDown(void)
{
    RotatingHandleEntity *handle = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &handle->s;
    u8 newVariant;

    if (--handle->qAngularSpeed < 0xE0) {
        handle->qAngularSpeed = 0xE0;
    }

    handle->qAngle = (handle->qAngle + handle->qAngularSpeed) & 0x3FF0;

    newVariant = Div(handle->qAngle >> 4, 85);

    if (newVariant > 11) {
        newVariant = 11;
    }

    s->animId = ANIMATION_ROTATING_HANDLE;
    s->variant = newVariant;
    s->lastVariantId = -1;

    if (newVariant == 0) {
        handle->qAngle = 0;
        handle->qAngularSpeed = 0;
        gRunningTask->entryFn = RotatingHandle_TaskAwaitGrab;
    }

    RotatingHandle_UpdateDisplay(0);
}

void RotatingHandle_OnDestroy(struct TaskNode *t)
{
    RotatingHandleEntity *handle = TASK_PAYLOAD(t);
    VramHeap_Release(handle->s.tiles);
}

void RotatingHandle_InitSprite(SpriteInstance *s)
{
    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_ROTATING_HANDLE);
    s->animId = ANIMATION_ROTATING_HANDLE;
    s->variant = 0;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = Q(0);
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
    SpriteAnim_Step(s);
}