#include "global.h"
#include "core.h"
#include "trig.h"
#include "malloc_vram.h"
#include "lib/m4a/m4a.h"
#include "game/bosses.h"
#include "game/sa3/bosses/gemerl.h"
#include "game/sa3/bosses/eggman_escape.h"
#include "game/sa3/stage/stage.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/shared/stage/terrain_collision.h"
#include "mp_link_sync.h"
#include "constants/animations.h"
#include "constants/move_states.h"
#include "constants/songs.h"

void Gemerl_InitSprites(SpriteInstance *s0, SpriteInstance *s1, SpriteInstance *s2);
AnimStepResult Gemerl_DisplayBody(GemerlActor *gemerl);
void Gemerl_TaskStart(void);
void Gemerl_TaskDefeated(void);
void Gemerl_ClampToCameraX(GemerlActor *gemerl);
void Gemerl_EnterState(GemerlActor *gemerl, s32 state);
bool32 Gemerl_EnterStateOnTimeout(GemerlActor *gemerl, s32 state); // Result: TRUE = State Was Changed
void Gemerl_TakeHit(GemerlActor *gemerl);
void Gemerl_DisplayDashDust(GemerlActor *gemerl);
void Gemerl_DisplayMuzzleFlash(GemerlActor *gemerl);
void Gemerl_FaceScreenCenter(GemerlActor *gemerl);
void Gemerl_NoopHitReaction(GemerlActor *gemerl);
void Gemerl_SetDustStop(GemerlActor *gemerl);
void Gemerl_StartMuzzleFlash(GemerlActor *gemerl);
bool32 Gemerl_CheckPlayerCollision(GemerlActor *gemerl, s32 stateIndex);
bool32 Gemerl_CheckPlayerCollisionAlt(GemerlActor *gemerl, s32 stateIndex);
void Gemerl_PickNextAttack(GemerlActor *gemerl);
void Gemerl_DisplayHitSpark(GemerlActor *gemerl);
void Gemerl_Accelerate(GemerlActor *gemerl, s16, s16);
void Gemerl_SetVelocity(GemerlActor *gemerl, s16, s8);
bool32 Gemerl_FallAndLand(GemerlActor *gemerl, s16);
void Gemerl_StartHitSpark(GemerlActor *gemerl);
void Gemerl_ApplyVelocity(GemerlActor *gemerl);
void Gemerl_OnDestroy(TaskNode *t);
void Gemerl_TaskBattle(void);
void Gemerl_TaskAwaitStart(void);
extern void BossCommon_ResetCoopSync(void);

extern void Player_ReboundFromEnemyHit(PlayerActor *);
extern void Player_OfferEnemyTarget(s32 x, s32 y);
extern s32 BossCommon_IsCheeseColliding(SpriteInstance *);

extern void GemerlAttack_Create(GemerlActor *, u8, u8, u8);

// if ACTIVE_PLAY_MODE is Single PlayerActor TimeAttack,
// then set gRngState = (gStageData.zone * 1001)
extern void BossCommon_SeedCoopRandom(void);

// TODO: Better name than IN_SPAN_EXCLUSIVE and IN_BOX_EXCLUSIVE!
//       The problem with the name is that the max-value, is a delta between min/max, not the max itself.
#define IN_SPAN_EXCLUSIVE(_value, _min, _deltaMax) ((_value) > (_min) && (_value) < (_min) + (_deltaMax))

#define IN_BOX_EXCLUSIVE(_valueX, _valueY, _minX, _minY, _deltaMaxX, _deltaMaxY)                                                               \
    (IN_SPAN_EXCLUSIVE(_valueX, _minX, _deltaMaxX) && ((_valueY) > (_minY)) && ((_valueY) < (_minY) + (_deltaMaxY)))

extern const s16 kGemerlDashSpeeds[][2];
extern const s16 kGemerlJumpParams[][5];
extern const u32 kGemerlZone2AttackStates[2];
extern const u32 kGemerlZone4AttackStates[4];
extern const u32 kGemerlZone6AttackStates[4];
extern const u32 kGemerlFinalAttackStates[4];

// Called on init of Gmerl (in Boss 1 and Extra Boss)
// struct TaskNode Gemerl_Create(u8 *param0, s32 worldX, s32 worldY);
TaskNode *Gemerl_Create(u8 *controlFlag, s32 worldX, s32 worldY)
{
    TaskNode *t;
    SpriteInstance *s;
    SpriteInstance *spr78;
    SpriteInstance *sprA0;
    SpriteInstance *sprC8;
    PlayerActor *p;
    SpriteAffineParams *tf;
    s32 unusedValue;
    s32 initialState;
    u8 *unusedPtr;
    u8 i;
    GemerlActor *gemerl;

    t = Tasks_Spawn(Gemerl_TaskStart, sizeof(GemerlActor), 0x2100U, 0U, Gemerl_OnDestroy);
    gStageData.bossTask = t;
    gemerl = TASK_PAYLOAD(t);
    s = (SpriteInstance *)&gemerl->sprBody;
    spr78 = &gemerl->sprDashDust;
    sprA0 = &gemerl->sprImpactFx;
    tf = &gemerl->tfBody;

    s->x = worldX;
    if ((gStageData.zone == 7) || ((gStageData.zone == ZONE_INDEX_0 && gStageData.act == ACT_SLOT_BOSS))) {
        s->y = gCameraState.limitTop;
    } else {
        s->y = worldY - 116;
    }
    gemerl->tilePool = VramHeap_Acquire(120);
    gemerl->stateTimer = 0;
    gemerl->qPosX = Q(s->x);
    gemerl->qPosY = Q(s->y);
    gemerl->qVelX = 0xFC00;
    gemerl->qVelY = 0;
    gemerl->invincibilityTimer = 0;
    gemerl->hitStunFrames = 0;

    if (gStageData.difficulty == 0) {
        gemerl->hitPoints = 4;
    } else {
        gemerl->hitPoints = 2;
    }

    gemerl->controlFlagPtr = controlFlag;

    for (i = 0; i < 10; i++) {
        gemerl->missileActive[i] = 0;
    }

    gemerl->zone = gStageData.zone;
    gemerl->attackIndex = 0;
    gemerl->missilesFired = 0;
    gemerl->missileSerial = 2;
    gemerl->releaseMissiles = 0;
    gemerl->effectTimer = 0;
    gemerl->spritesLoaded = 1;
    tf->rotation = 0;
    tf->x = 0;
    tf->y = 0;
    tf->qScaleX = Q(1);
    tf->qScaleY = Q(1);
    Gemerl_InitSprites(s, spr78, sprA0);

    switch (gemerl->zone) {
        case ZONE_INDEX_3:
            initialState = 12;
            break;
        case ZONE_INDEX_5:
            initialState = 14;
            break;
        case 7:
            initialState = 14;
            gStageData.act = 3;
            break;
        default:
        case ZONE_INDEX_0:
        case ZONE_INDEX_1:
        case ZONE_INDEX_2:
        case ZONE_INDEX_4:
        case ZONE_INDEX_6:
            initialState = 10;
            break;
    }

    for (i = 0; i < 4; i++) {
        p = &gPlayers[i];
        p->starPowerFrames = 0;
        p->shieldFlags &= 0xBF;
        p->hurtGraceFrames = 0;
        p->speedShoesFrames = 0;
    }

    Gemerl_EnterState(gemerl, initialState);
    BossCommon_SeedCoopRandom();

    s = &gemerl->sprExplosion;
    s->tiles = gemerl->tilePool + 4 * TILE_SIZE_4BPP;
    s->animId = 1273;
    s->variant = 1;
    s->oamOrderBits = 0x280;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0;
    s->x = 0;
    s->y = 0;
    SpriteAnim_Step(s);

    return t;
}

void Gemerl_TaskBattle()
{
    GemerlActor *gemerl = TASK_PAYLOAD(gRunningTask);
    s32 x;
    s32 y;
    s16 i;

    if (gemerl->controlFlagPtr[0] == 3) {
        Tasks_Kill(gRunningTask);
        return;
    }

    Gemerl_ClampToCameraX(gemerl);
    Gemerl_DisplayBody(gemerl);

    for (i = 0; i < 2; i++) {
        PlayerActor *p = &gPlayers[i];
        p->starPowerFrames = 0;
        p->shieldFlags &= 0xBF;
    }

    if (gemerl->controlFlagPtr[0] == 2) {
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            PlayerActor *p = &gPlayers[i];
            switch (gStageData.zone) {
                case ZONE_INDEX_0: {
                    if (!IN_SPAN_EXCLUSIVE(I(p->qWorldX), 1184, DISPLAY_WIDTH)) {
                        return;
                    }
                } break;

                case ZONE_INDEX_1: {
                    if (!(IN_BOX_EXCLUSIVE(I(p->qWorldX), I(p->qWorldY), 6856, 1602, DISPLAY_WIDTH, 139))) {
                        return;
                    }
                } break;

                case ZONE_INDEX_3: {
                    if (!(IN_BOX_EXCLUSIVE(I(p->qWorldX), I(p->qWorldY), 7528, 640, DISPLAY_WIDTH, 131))) {
                        return;
                    }
                } break;

                case ZONE_INDEX_5: {
                    if (!IN_BOX_EXCLUSIVE(I(p->qWorldX), I(p->qWorldY), 11944, 349, DISPLAY_WIDTH, 152)) {
                        return;
                    }
                } break;

                case ZONE_INDEX_FINALE: {
                    if (!IN_SPAN_EXCLUSIVE(I(p->qWorldX), 1104, DISPLAY_WIDTH)) {
                        return;
                    }
                } break;
            }
        }

        BossCommon_ResetCoopSync();
        if (!gemerl->stepFn(gemerl)) {
            gRunningTask->entryFn = Gemerl_TaskDefeated;
        }
    }
}

bool32 Gemerl_StateIntroStartDash(GemerlActor *gemerl)
{
    SpriteInstanceHb2 *s = &gemerl->sprBody;
    bool32 result = (gemerl->stateTimer ^ 1) ? TRUE : FALSE;

    if (--gemerl->stateTimer == 0) {
        const GemerlStateDef *state = &kGemerlStateTable[5];
        gemerl->stepFn = state->stepFn;
        gemerl->stateTimer = state->timerByHp[0];
        gemerl->qVelY = 0;

        s->animId = state->animId;
        s->variant = state->animVariant;
        s->lastAnimId = -1;
        s->lastVariantId = -1;

        Gemerl_SetDustDash(gemerl);
        gemerl->qRestY = gemerl->qPosY;
        m4aSongNumStart(SFX_GEMERL_DASH);
    }

    return result;
}

bool32 Gemerl_StateDash(GemerlActor *gemerl)
{
    SpriteInstanceHb2 *s = &gemerl->sprBody;

    if (s->frameFlags & 0x400) {
        if (Q(gCameraState.maxX - 46) < gemerl->qPosX) {
            Gemerl_EnterState(gemerl, 6);
            m4aSongNumStop(SFX_GEMERL_DASH);
            gemerl->qVelX >>= 1;
            Gemerl_SetDustStop(gemerl);
        }
    } else {
        if (Q(gCameraState.limitLeft + 46) > gemerl->qPosX) {
            Gemerl_EnterState(gemerl, 6);
            m4aSongNumStop(SFX_GEMERL_DASH);
            gemerl->qVelX >>= 1;
            Gemerl_SetDustStop(gemerl);
        }
    }

    if (Gemerl_CheckPlayerCollision(gemerl, 1)) {
        Gemerl_NoopHitReaction(gemerl);
        Gemerl_TakeHit(gemerl);
    }

    Gemerl_DisplayDashDust(gemerl);
    return 0U;
}

bool32 Gemerl_StateDashBrake(GemerlActor *gemerl)
{
    SpriteInstanceHb2 *s = &gemerl->sprBody;
    s32 v = kGemerlDashSpeeds[(4 - (s8)gemerl->hitPoints)][1];
    bool32 overshot = FALSE;

    Gemerl_Accelerate(gemerl, v, 0);
    if (FRAME_BIT_GET(s, X_FLIP)) {
        overshot = (gemerl->qVelX < 0) ? TRUE : FALSE;
    } else {
        overshot = (gemerl->qVelX > 0) ? TRUE : FALSE;
    }

    if (overshot != 0) {
        Gemerl_SetVelocity(gemerl, 0, 0);
        gemerl->stateTimer = 1;
    }

    if (--gemerl->stateTimer == 0) {
        switch (gemerl->zone) {
            case ZONE_INDEX_3:
            case ZONE_INDEX_5:
            case ZONE_INDEX_FINALE: {
                Gemerl_EnterState(gemerl, 50);
            } break;

            default: {
                Gemerl_EnterState(gemerl, 7);
            } break;
        }
    }

    if (Gemerl_CheckPlayerCollision(gemerl, 1)) {
        Gemerl_NoopHitReaction(gemerl);
        Gemerl_TakeHit(gemerl);
    }

    Gemerl_DisplayDashDust(gemerl);
    return 0U;
}

// TODO: Fake-match
// (100.00%) https://decomp.me/scratch/GFe3n
bool32 Gemerl_StateDefeatedHover(GemerlActor *gemerl)
{
    s16 unusedA;
    s32 unusedB;
    s32 unusedC;
    s32 offsetX;
    u32 angle;
    s32 unusedD;
    s32 unusedE;
    u32 unusedF;
    u16 unusedG;
    u16 unusedH;
    u16 unusedI;
    u32 scratch;
    u32 unusedJ;
    SpriteInstanceHb2 *s = &gemerl->sprBody;

    switch (gemerl->stateTimer) {
        case 1:
            offsetX = Q(gCameraState.x + DISPLAY_CENTER_X) - gemerl->qPosX;
            {
                s32 tmp = offsetX;
                if (tmp < 0) {
                    tmp += 0x3F;
                }
                offsetX = tmp;
            }
            gemerl->qVelX = (s16)(offsetX >> 6);
            gemerl->baseY = I(gemerl->qPosY);
            gemerl->qVelY = 0;
            gemerl->stateTimer = 10;
            gemerl->wavePhase = 0;
            /* fallthrough */
        case 10: {
#ifndef NON_MATCHING
            register s32 sinVal asm("r6") = SIN(gemerl->wavePhase);
#else
            s32 sinVal = SIN(gemerl->wavePhase);
#endif
            gemerl->qPosY = (gemerl->baseY << 8) - sinVal;
            gemerl->wavePhase += 8;

            if (gemerl->wavePhase > 0x0200) {
                gemerl->qVelX = 0;
                gemerl->stateTimer = 100;
                gemerl->wavePhase = 120;
            }

            if ((gStageData.timer & 3) == 0) {
                u32 x0, y0;
                s32 x, y;
                angle = LCG_NEXT_U32() & 0x3FF;
                scratch = LCG_NEXT_U32() & 0xF;

                // x0 = COS(temp_r4);
                // x0 *= temp_r6;
                offsetX = (COS(angle) * scratch) >> 6;
                // y0 = SIN(temp_r4);
                // y0 *= temp_r6;
                scratch = (SIN(angle) * scratch) >> 6;

                BossParticle_Create(9, I(gemerl->qPosX + offsetX), I(gemerl->qPosY + scratch), 0x100, angle, 30, 0,
                            gemerl->tilePool + 4 * TILE_SIZE_4BPP);
            }

            if ((gStageData.timer & 0x3F) == 0) {
                m4aSongNumStart(SFX_BOSS_EXPLOSION);
            }
        } break;

        case 100: {
            if (--gemerl->wavePhase == 0) {
                gemerl->stateTimer = 0;
                scratch = s->frameFlags;
                Gemerl_EnterState(gemerl, 9);

                if (scratch & 0x400) {
                    FRAME_BIT_RAISE(s, X_FLIP);
                } else {
                    FRAME_BIT_LOWER(s, X_FLIP);
                }
            }
        } break;
    }

    return 0U;
}

bool32 Gemerl_StateFlyOffDefeated(GemerlActor *gemerl)
{
    s32 radius;
    s32 angle;
    s32 unusedValue;
    SpriteInstanceHb2 *s = &gemerl->sprBody;

    if (gemerl->qPosX > Q(gCameraState.maxX + 16)) {
        if (gemerl->spritesLoaded != 0) {
            VramHeap_Release(gemerl->sprBody.tiles);
            VramHeap_Release(gemerl->sprDashDust.tiles);
            VramHeap_Release(gemerl->sprImpactFx.tiles);
            VramHeap_Release(gemerl->tilePool);
            gemerl->tilePool = NULL;
            gemerl->spritesLoaded = 0;
        }

        if (--gemerl->stateTimer == 0) {
            return TRUE;
        }
    } else {
        s->frameFlags |= 0x400;
        Gemerl_SetVelocity(gemerl, 0x200, 0);

        if ((gStageData.timer % 8u) == 0) {
            s32 x, y;
            angle = LCG_NEXT_U32() & 0x3FF;
            radius = LCG_NEXT_U32() & 0xF;
            x = ((u32)(COS(angle) * radius) >> 6);
            y = ((u32)(SIN(angle) * radius) >> 6);
            BossParticle_Create(8, I(gemerl->qPosX + x), I(gemerl->qPosY + y), 0x10, angle, 0x10, 0, NULL);
        }
    }

    return FALSE;
}

u32 Gemerl_StateJumpAimAtPlayer(GemerlActor *gemerl)
{
    s32 launchVelX;
    s16 launchSpeed;
    s32 unusedValue;
    u32 sinValue;
    u32 angle;
    s16 launchVelY;
    PlayerActor *p = &gPlayers[PLAYER_SLOT_A];
    SpriteInstanceHb2 *s = &gemerl->sprBody;
    s32 a = -kGemerlJumpParams[gemerl->hitPoints][1];

    Gemerl_Accelerate(gemerl, 0U, a);
    if (gemerl->qVelY < -Q(3)) {
        angle = (u16)Sprite_CalcVectorAngle(I(p->qWorldY - gemerl->qPosY), I(p->qWorldX - gemerl->qPosX));
        if (s->frameFlags & 0x400) {
            if (angle >= 0 && angle > 0x1FFU) {
                angle = 0;
            } else if (angle >= 0 && angle > 0xFFU) {
                angle = 0x100;
            }
        } else {
            if (angle >= 0 && angle > 0x200) {
                angle = 0x200;
            } else if (angle >= 0 && angle < 0x100) {
                angle = 0x100;
            }
        }
        launchVelX = COS(angle);
        launchSpeed = kGemerlJumpParams[gemerl->hitPoints][2];
        launchVelX = ABS((launchVelX * launchSpeed) >> 14);

        sinValue = SIN(angle);
        angle = sinValue * launchSpeed;
        launchVelY = (angle * 4) >> 16;
        Gemerl_SetVelocity(gemerl, launchVelX, 0);
        Gemerl_SetVelocity(gemerl, launchVelY, 1);
        Gemerl_EnterState(gemerl, 21);

        if (s->frameFlags & 0x400) {
            s->variant += 1;
        }

        m4aSongNumStart(SFX_GEMERL_JUMP_CHARGE);
    }
    Gemerl_CheckPlayerCollision(gemerl, 0);
    return 0U;
}

bool32 Gemerl_StateJumpSpinFall(GemerlActor *gemerl)
{
    s32 landed;
    u16 unusedSpeed;
    u16 dashSpeed;
    u16 dashSpeedCopy;
    SpriteInstanceHb2 *s = &gemerl->sprBody;
    SpriteAffineParams *tf = &gemerl->tfBody;

    dashSpeed = kGemerlDashSpeeds[4 - gemerl->hitPoints][0];
    dashSpeedCopy = dashSpeed;
    landed = Gemerl_FallAndLand(gemerl, 0);

    if (s->frameFlags & 0x400) {
        tf->rotation = (tf->rotation + kGemerlJumpParams[gemerl->hitPoints][4]) & 0x3FF;
        if (Q(gCameraState.maxX - 46) < gemerl->qPosX) {
            tf->rotation = 0;
            gemerl->qVelX >>= 1;
            Gemerl_EnterState(gemerl, 22);
        } else if (landed != 0) {
            tf->rotation = 0;
            Gemerl_SetDustDash(gemerl);
            Gemerl_EnterState(gemerl, 23);
            Gemerl_SetVelocity(gemerl, (s16)dashSpeed, 0);
        }
    } else {
        tf->rotation = (tf->rotation - kGemerlJumpParams[gemerl->hitPoints][4]) & 0x3FF;

        if (Q(gCameraState.limitLeft + 46) > gemerl->qPosX) {
            tf->rotation = 0;
            gemerl->qVelX >>= 1;
            Gemerl_EnterState(gemerl, 22);
        } else if (landed != 0) {
            tf->rotation = 0;
            Gemerl_SetDustDash(gemerl);
            Gemerl_EnterState(gemerl, 23);
            Gemerl_SetVelocity(gemerl, (s16)dashSpeedCopy, 0);
        }
    }
    Gemerl_CheckPlayerCollision(gemerl, 0);
    return 0U;
}

bool32 Gemerl_StateVolleyFire(GemerlActor *gemerl)
{
    const GemerlAttackSpec *strc = &kGemerlAttackBehaviors[gemerl->attackIndex];

    if (--gemerl->stateTimer == 0) {
        if (++gemerl->missilesFired == strc->missileCount) {
            Gemerl_EnterState(gemerl, 26);
        } else {
            Gemerl_EnterState(gemerl, 25);
        }
    } else if (gemerl->stateTimer == 9) {
        gemerl->missileActive[gemerl->missilesFired] = 1;

        GemerlAttack_Create(gemerl, gemerl->attackIndex, gemerl->missilesFired, gemerl->missileSerial);

        if (++gemerl->missileSerial == 10) {
            gemerl->missileSerial = 0;
        }
        Gemerl_StartMuzzleFlash(gemerl);
    }

    if (Gemerl_CheckPlayerCollision(gemerl, 1)) {
        Gemerl_NoopHitReaction(gemerl);
        Gemerl_TakeHit(gemerl);
    }

    Gemerl_DisplayMuzzleFlash(gemerl);

    return FALSE;
}

bool32 Gemerl_StateGrabLunge(GemerlActor *gemerl)
{
    const GemerlStateDef *state = &kGemerlStateTable[29];
    s16 dashSpeed = kGemerlDashSpeeds[4 - gemerl->hitPoints][0];

    if (--gemerl->stateTimer == 0) {
        Gemerl_SetVelocity(gemerl, dashSpeed, 0);
        Gemerl_SetVelocity(gemerl, 0, 1);
        gemerl->stepFn = state->stepFn;

        if (gemerl->hitPoints) {
            gemerl->stateTimer = state->timerByHp[gemerl->hitPoints - 1];
        } else {
            gemerl->stateTimer = state->timerByHp[0];
        }

        Gemerl_SetDustDash(gemerl);
    }

    return FALSE;
}

bool32 Gemerl_StateGrabCarry(GemerlActor *gemerl)
{
    PlayerActor *player;
    SpriteInstanceHb2 *bodySprite;
    s32 unusedValue;
    s32 shouldRelease;
    u32 outOfPlay;
    u32 overlapResult;
    u8 pid;

    shouldRelease = 0;
    bodySprite = &gemerl->sprBody;
    if (bodySprite->frameFlags & 0x400) {
        if (Q(gCameraState.maxX - 12) < gemerl->qPosX) {
            shouldRelease = 1;
        }
    } else {
        if (Q(gCameraState.limitLeft + 12) > gemerl->qPosX) {
            shouldRelease = 1;
        }
    }

    Gemerl_DisplayDashDust(gemerl);

    for (pid = 0; pid < SOLO_TEAM_SIZE; pid++) {
        player = &gPlayers[pid];
        outOfPlay = EntitiesManager_IsPlayerOutOfLocalPlay(player);
        if (outOfPlay) {
            if ((MOVE_FLAG_ON_ENTITY & player->moveState) && (player->touchedSprite == (SpriteInstance *)bodySprite)) {
                player->moveState &= ~MOVE_FLAG_ON_ENTITY;
                player->touchedSprite = NULL;
            }
        } else {
            overlapResult = Player_HitboxOverlapsSprite((SpriteInstance *)bodySprite, I(gemerl->qPosX), I(gemerl->qPosY), 1, player, 0);

            if (overlapResult == 1) {
                Player_FreezeInHitPose(player);
                if (bodySprite->frameFlags & 0x400) {
                    player->moveState &= ~MOVE_FLAG_FACING_LEFT;
                } else {
                    player->moveState |= MOVE_FLAG_FACING_LEFT;
                }
                player->moveState |= MOVE_FLAG_ON_ENTITY;
                player->touchedSprite = (SpriteInstance *)bodySprite;
            }
        }
    }

    for (pid = 0; pid < SOLO_TEAM_SIZE; pid++) {
        player = &gPlayers[pid];
        if ((player->moveState & MOVE_FLAG_ON_ENTITY) && (player->touchedSprite == (SpriteInstance *)bodySprite)) {
            if (bodySprite->frameFlags & 0x400) {
                player->qWorldX = gemerl->qPosX + Q(30);
                player->qWorldY = gemerl->qPosY;
            } else {
                player->qWorldX = gemerl->qPosX - Q(30);
                player->qWorldY = gemerl->qPosY;
            }

            if (I(player->qWorldX) >= gCameraState.maxX - 1) {
                player->qWorldX = Q(gCameraState.maxX - 1);
                shouldRelease = 1;
            } else if (I(player->qWorldX) <= gCameraState.limitLeft + 1) {
                player->qWorldX = Q(gCameraState.limitLeft + 1);
                shouldRelease = 1;
            }
        }
    }

    if (shouldRelease == 1) {
        Gemerl_EnterState(gemerl, 30);
        Gemerl_SetVelocity(gemerl, 0, 0);
        Gemerl_SetDustStop(gemerl);

        for (pid = 0; pid < SOLO_TEAM_SIZE; pid++) {
            player = &gPlayers[pid];
            if ((player->moveState & MOVE_FLAG_ON_ENTITY) && (player->touchedSprite == (SpriteInstance *)bodySprite)) {
                player->hurtGraceFrames = 0;
                player->starPowerFrames = 0;
                Player_InflictDamage(player);
            }
        }
    }
    return 0U;
}

bool32 Gemerl_StateSweepRise(GemerlActor *gemerl)
{

    Gemerl_Accelerate(gemerl, 0U, kGemerlJumpParams[gemerl->hitPoints][1]);

    if (gemerl->qVelY > 0x200) {
        Gemerl_EnterState(gemerl, 34);

        gemerl->missilesFired = 0;
        gemerl->releaseMissiles = 0;
        gemerl->missileSerial = 0;

        {
            u8 i;
            for (i = 0; i < ARRAY_COUNT(gemerl->missileActive); i++) {
                gemerl->missileActive[i] = 0;
            }
        }
    }

    if (Gemerl_CheckPlayerCollision(gemerl, 1)) {
        Gemerl_NoopHitReaction(gemerl);
        Gemerl_TakeHit(gemerl);
    }

    return FALSE;
}

bool32 Gemerl_StateSweepAim(GemerlActor *gemerl)
{
    s16 launchSpeed;
    s32 launchVelX;
    s32 scaledSin;
    s16 launchVelY;
    s32 angle;
    SpriteInstanceHb2 *s = &gemerl->sprBody;
    s32 v = -kGemerlJumpParams[gemerl->hitPoints][1];
    s32 cosVal, sinVal;

    Gemerl_Accelerate(gemerl, 0U, v);

    if (gemerl->qVelY < -Q(3)) {
        if (s->frameFlags & 0x400) {
            angle = 0;
        } else {
            angle = 0x200;
        }

        cosVal = COS(angle);
        launchSpeed = kGemerlJumpParams[gemerl->hitPoints][2];
        launchVelX = ABS((cosVal * launchSpeed) >> 0xE);

        sinVal = SIN(angle);
        scaledSin = (sinVal * launchSpeed);
        launchVelY = (scaledSin * 4) >> 16;

        Gemerl_SetVelocity(gemerl, launchVelX, 0);
        Gemerl_SetVelocity(gemerl, launchVelY, 1);
        Gemerl_EnterState(gemerl, 35);

        if (s->frameFlags & 0x400) {
            s->variant += 1;
        }
    }
    Gemerl_CheckPlayerCollision(gemerl, 0);

    return FALSE;
}

bool32 Gemerl_StateSweepFire(GemerlActor *gemerl)
{
    s32 unusedA;
    s32 unusedB;
    s32 unusedC;
    s32 targetX;
    s32 slotReached;
    s32 reachedEdge;
    s16 relX;
    s32 qPrevSomeX;
    s32 val;
    s32 tmp = 0x1C;
    SpriteInstanceHb2 *s = &gemerl->sprBody;
    SpriteAffineParams *tf = &gemerl->tfBody;
    const GemerlAttackSpec *behavior = &kGemerlAttackBehaviors[6 + (1 & gemerl->missileSerial)];
    reachedEdge = 0;
    slotReached = 0;
    Gemerl_FallAndLand(gemerl, 0);

    if (s->frameFlags & 0x400) {
        tf->rotation = (tf->rotation + kGemerlJumpParams[gemerl->hitPoints][4]) & 0x3FF;
        if (Q(gCameraState.maxX - 46) < gemerl->qPosX) {
            reachedEdge = 1;
        }
    } else {
        tf->rotation = (tf->rotation - kGemerlJumpParams[gemerl->hitPoints][4]) & 0x3FF;
        if (Q(gCameraState.limitLeft + 46) > gemerl->qPosX) {
            reachedEdge = 1;
        }
    }

    qPrevSomeX = gemerl->qPosX;
    relX = I(gemerl->qPosX) - gCameraState.limitLeft;
    if (s->frameFlags & 0x400) {
        relX -= 40;
        if (relX > (tmp * gemerl->missilesFired)) {
            slotReached = 1;
            targetX = gCameraState.limitLeft + 40;
            gemerl->qPosX = Q((tmp * gemerl->missilesFired) + targetX);
        }
    } else {
        if (relX < 200 - (tmp * gemerl->missilesFired)) {
            slotReached = 1;
            targetX = gCameraState.limitLeft + 200;
            gemerl->qPosX = Q(targetX - (tmp * gemerl->missilesFired));
        }
    }

    if (slotReached != 0) {
        gemerl->missileActive[gemerl->missilesFired] = 1;
        GemerlAttack_Create(gemerl, (1 & gemerl->missileSerial) + 6, gemerl->missilesFired, gemerl->missileSerial);
        gemerl->missilesFired += 1;
        gemerl->qPosX = qPrevSomeX;
        if ((gemerl->missilesFired == behavior->missileCount) && (reachedEdge != 0)) {
            gemerl->qVelX >>= 1;
            gemerl->releaseMissiles = 1;
            tf->rotation = 0;
            Gemerl_EnterState(gemerl, 0x24);
            Gemerl_SetVelocity(gemerl, 0, 1);
        }
    }
    Gemerl_CheckPlayerCollision(gemerl, 0);

    return FALSE;
}

bool32 Gemerl_StateSweepAwaitMissiles(GemerlActor *gemerl)
{
    s32 allDone;
    s16 brakeAccel;
    u8 i;
    const GemerlAttackSpec *behavior = &kGemerlAttackBehaviors[6 + (gemerl->missileSerial & 0x1)];

    brakeAccel = (kGemerlJumpParams[4][1] >> 4);
    allDone = 1;
    if (gemerl->attackIndex != 7) {
        Gemerl_Accelerate(gemerl, 0U, brakeAccel >> 3);
    } else {
        Gemerl_Accelerate(gemerl, 0U, brakeAccel);
    }

    gemerl->qVelX >>= 1;

    for (i = 0; i < behavior->missileCount; i++) {
        if (gemerl->missileActive[i] != 0) {
            allDone = 0;
            break;
        }
    }

    if (allDone) {
        if (gemerl->missileSerial == 1) {
            Gemerl_EnterState(gemerl, 37);
        } else {
            gemerl->missileSerial = 1;
            gemerl->missilesFired = 0;
            gemerl->releaseMissiles = 0;

            for (i = 0; i < ARRAY_COUNT(gemerl->missileActive); i++) {
                gemerl->missileActive[i] = 0;
            }

            Gemerl_SetVelocity(gemerl, 0x250, 1);
            Gemerl_EnterState(gemerl, 34);
        }
    }

    return FALSE;
}

bool32 Gemerl_StateBarrageCrouch(GemerlActor *gemerl)
{
    u8 i;
    u16 val = kGemerlJumpParams[gemerl->hitPoints][0];

    if (--gemerl->stateTimer == 0) {
        gemerl->missilesFired = 0;
        gemerl->releaseMissiles = 0;
        gemerl->missileSerial = 0;

        for (i = 0; i < ARRAY_COUNT(gemerl->missileActive); i++) {
            gemerl->missileActive[i] = 0;
        }

        gemerl->qPosY -= Q(8);

        Gemerl_SetVelocity(gemerl, val, 1);
        Gemerl_EnterState(gemerl, 40);
        m4aSongNumStart(SFX_GEMERL_CROUCH);
    }

    if (Gemerl_CheckPlayerCollision(gemerl, 1)) {
        Gemerl_NoopHitReaction(gemerl);
        Gemerl_TakeHit(gemerl);
    }

    return FALSE;
}

bool32 Gemerl_StateBarrageRise(GemerlActor *gemerl)
{
    u8 i;
    u16 val = kGemerlJumpParams[gemerl->hitPoints][1];

    Gemerl_Accelerate(gemerl, 0U, val);

    if (gemerl->qVelY > 0x200) {
        Gemerl_EnterState(gemerl, 41);
        gemerl->missilesFired = 0;
        gemerl->releaseMissiles = 0;
        gemerl->missileSerial = 0;

        for (i = 0; i < ARRAY_COUNT(gemerl->missileActive); i++) {
            gemerl->missileActive[i] = 0;
        }
    }

    if (Gemerl_CheckPlayerCollision(gemerl, 1)) {
        Gemerl_NoopHitReaction(gemerl);
        Gemerl_TakeHit(gemerl);
    }

    return FALSE;
}

bool32 Gemerl_StateBarrageSpinFire(GemerlActor *gemerl)
{
    const GemerlAttackSpec *strc = &kGemerlAttackBehaviors[8];
    SpriteAffineParams *tf = &gemerl->tfBody;
    SpriteInstanceHb2 *s = &gemerl->sprBody;

    if (s->frameFlags & 0x400) {
        tf->rotation = (tf->rotation + kGemerlJumpParams[gemerl->hitPoints][4]) & 0x3FF;
    } else {
        tf->rotation = (tf->rotation - kGemerlJumpParams[gemerl->hitPoints][4]) & 0x3FF;
    }

    if (gemerl->stateTimer == 90) {
        u8 i;
        for (i = 0; i < strc->missileCount; i++) {
            gemerl->missileActive[gemerl->missilesFired] = 1;
            GemerlAttack_Create(gemerl, 8U, gemerl->missilesFired, gemerl->missileSerial);
            gemerl->missilesFired += 1;
        }
    } else if (gemerl->stateTimer == 30) {
        gemerl->releaseMissiles = 1;
    }

    if (Gemerl_EnterStateOnTimeout(gemerl, 45)) {
        tf->rotation = 0;
        gemerl->qPosY += Q(8);
    }
    return 0U;
}

bool32 Gemerl_StateBarrageDescend(GemerlActor *gemerl)
{
    s16 fallAccel = (-kGemerlJumpParams[gemerl->hitPoints][1] >> 2);
    const GemerlAttackSpec *behavior = &kGemerlAttackBehaviors[8];
    s32 allDone = 1;
    u8 i;

    for (i = 0; i < behavior->missileCount; i++) {
        if (gemerl->missileActive[i] != 0) {
            allDone = 0;
            break;
        }
    }

    if ((Gemerl_FallAndLand(gemerl, fallAccel) == 1) && (allDone != 0)) {
        Gemerl_EnterState(gemerl, 48);
        Gemerl_SetVelocity(gemerl, 0, 0);
        Gemerl_SetVelocity(gemerl, 0, 1);
    }
    if (Gemerl_CheckPlayerCollision(gemerl, 1) != 0) {
        Gemerl_NoopHitReaction(gemerl);
        Gemerl_TakeHit(gemerl);
    }

    return FALSE;
}

void Gemerl_TakeHit(GemerlActor *gemerl)
{
    SpriteInstanceHb2 *s = &gemerl->sprBody;

    if ((gemerl->invincibilityTimer == 0) && (gemerl->hitPoints != 0)) {
        gemerl->hitPoints -= 1;
        gemerl->hitStunFrames = 2;
        gemerl->invincibilityTimer = 0x78;
        m4aSongNumStart(SFX_GEMERL_HIT);

        BossPalAnim_Create(1304, 0, 120, 0);

        if (gemerl->hitPoints) {
            if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
                if (gStageData.playerIndex == PLAYER_SLOT_A) {
                    s32 a = gemerl->hitPoints;
                    MpSync_QueueBossEvent(0x83, a);
                } else {
                    s32 a = gemerl->hitPoints;
                    MpSync_QueueBossEvent(0x84, a);
                }
            }
        } else {
            u8 pid;
            for (pid = 0; pid < 2; pid++) {
                PlayerActor *p = &gPlayers[pid];
                if (p->touchedSprite == (SpriteInstance *)s) {
                    if (!(p->moveState & MOVE_FLAG_DEAD)) {
                        p->touchedSprite = NULL;
                        Player_EnterIdle(p);
                    }
                }
            }

            s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
            gemerl->tfBody.rotation = 0;
            if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
                gemerl->wavePhase = 0;
                gemerl->qPosY = gemerl->qRestY;
                if (gStageData.playerIndex == 0) {
                    s32 qSomeX = (gemerl->qPosX);
                    MpSync_QueueBossEvent(0x81, qSomeX >> 8);
                    Gemerl_EnterState(gemerl, 51);
                } else {
                    MpSync_QueueBossEvent(0x84, gemerl->hitPoints);
                    Gemerl_EnterState(gemerl, 54);
                }
            } else if (Gemerl_FallAndLand(gemerl, 0x100) == 1) {
                Gemerl_EnterState(gemerl, 51);
            } else {
                Gemerl_EnterState(gemerl, 53);
            }
        }
    }
}

void Gemerl_EnterState(GemerlActor *gemerl, s32 stateId)
{
    SpriteInstanceHb2 *s = &gemerl->sprBody;
    const GemerlStateDef *state = &kGemerlStateTable[stateId];

    gemerl->stepFn = state->stepFn;

    if (gemerl->hitPoints != 0) {
        gemerl->stateTimer = state->timerByHp[gemerl->hitPoints - 1];
    } else {
        gemerl->stateTimer = state->timerByHp[0];
    }

    s->animId = state->animId;
    s->variant = state->animVariant;
    s->lastAnimId = -1;
    s->lastVariantId = -1;
    s->hitboxSlots[0].index = -1;
    s->hitboxSlots[1].index = -1;

    if (state->refaceOnEnter != 0) {
        Gemerl_FaceScreenCenter(gemerl);
    }
}

// TODO: Fake-match
void Gemerl_PickNextAttack(GemerlActor *gemerl)
{
    s32 index;
    s32 newState;
#ifndef NON_MATCHING
    register s32 mask asm("r1");
#else
    s32 mask;
#endif

    switch (gStageData.zone) {
        case ZONE_INDEX_0: {
            newState = 49;
        } break;

        case ZONE_INDEX_1: {
            index = ((u32)LCG_NEXT_U32() >> 16);
            mask = ARRAY_COUNT(kGemerlZone2AttackStates) - 1;
            newState = kGemerlZone2AttackStates[index & mask];
        } break;

        case ZONE_INDEX_2:
        case ZONE_INDEX_4:
        case ZONE_INDEX_6: {
            newState = 1;
        } break;

        case ZONE_INDEX_3: {
            index = ((u32)LCG_NEXT_U32() >> 16);
            mask = ARRAY_COUNT(kGemerlZone4AttackStates) - 1;
            newState = kGemerlZone4AttackStates[index & mask];
        } break;

        case ZONE_INDEX_5: {
            index = ((u32)LCG_NEXT_U32() >> 16);
            mask = ARRAY_COUNT(kGemerlZone6AttackStates) - 1;
            newState = kGemerlZone6AttackStates[index & mask];
        } break;

        case ZONE_INDEX_FINALE: {
            index = ((u32)LCG_NEXT_U32() >> 16);
            mask = ARRAY_COUNT(kGemerlFinalAttackStates) - 1;
            newState = kGemerlFinalAttackStates[index & mask];
        } break;

        default: {
            newState = 1;
        } break;
    }

    if (--gemerl->stateTimer == 0) {
        Gemerl_EnterState(gemerl, newState);
    }
}

void Gemerl_ApplyVelocity(GemerlActor *gemerl)
{
    s32 res;
    void *ptr;

    gemerl->qPosX += gemerl->qVelX;
    gemerl->qPosY += gemerl->qVelY;
    ptr = 0;
    res = Terrain_ScanSurfaceDistance(I(gemerl->qPosY + Q(11)), I(gemerl->qPosX), 1, 8, ptr, Terrain_ProbeTileAngleAlongY);
    if (res <= 0) {
        gemerl->qPosY = ((gemerl->qPosY + (Q(res + 1))) & 0xFFFFFF00) - 1;
        gemerl->qVelY = 0;
    }

    if (gemerl->stepFn != Gemerl_StateFlyOffDefeated) {
        if (gemerl->qPosX < Q(gCameraState.limitLeft)) {
            gemerl->qPosX = Q(gCameraState.limitLeft);
        } else if (gemerl->qPosX > Q(gCameraState.maxX)) {
            gemerl->qPosX = Q(gCameraState.maxX);
        }
    }
}

void Gemerl_InitSprites(SpriteInstance *s0, SpriteInstance *s1, SpriteInstance *s2)
{
    s0->tiles = ANIM_VRAM_RESERVE(ANIMATION_GEMERL_IDLE);
    s0->animId = ANIMATION_GEMERL_IDLE;
    s0->variant = 0;
    s0->oamOrderBits = SPRITE_OAM_ORDER_BITS(19);
    s0->scriptPos = 0;
    s0->qFrameTimer = 0;
    s0->lastVariantId = -1;
    s0->playbackRate = 0x10;
    s0->paletteSlot = 0;
    s0->hitboxSlots[0].index = -1;
    s0->frameFlags = 0x1000;

    s1->tiles = ANIM_VRAM_RESERVE(ANIMATION_GEMERL_DASH_DUST);
    s1->animId = ANIMATION_GEMERL_DASH_DUST;
    s1->variant = 0;
    s1->oamOrderBits = SPRITE_OAM_ORDER_BITS(19);
    s1->scriptPos = 0;
    s1->qFrameTimer = 0;
    s1->lastVariantId = -1;
    s1->playbackRate = 0x10;
    s1->paletteSlot = 0;
    s1->hitboxSlots[0].index = -1;
    s1->frameFlags = 0x1000;

    s2->tiles = ANIM_VRAM_RESERVE(ANIMATION_GEMERL_SHIELD);
    s2->animId = ANIMATION_GEMERL_SHIELD;
    s2->variant = 0;
    s2->oamOrderBits = SPRITE_OAM_ORDER_BITS(18);
    s2->scriptPos = 0;
    s2->qFrameTimer = 0;
    s2->lastVariantId = -1;
    s2->playbackRate = 0x10;
    s2->paletteSlot = 0;
    s2->hitboxSlots[0].index = -1;
    s2->frameFlags = 0x1000;

    SpriteAnim_Step(s0);
    SpriteAnim_Step(s1);
    SpriteAnim_Step(s2);
}

AnimStepResult Gemerl_DisplayBody(GemerlActor *gemerl)
{
    SpriteInstanceHb2 *s = &gemerl->sprBody;
    SpriteAffineParams *tf = &gemerl->tfBody;
    AnimStepResult result = ANIM_STEP_FINISHED;
    u8 unusedValue;

    if (gemerl->spritesLoaded == 0) {
        return ANIM_STEP_FINISHED;
    }

    s->x = I(gemerl->qPosX) - gCameraState.x;
    s->y = I(gemerl->qPosY) - gCameraState.y;

    if (gemerl->invincibilityTimer != 0) {
        gemerl->invincibilityTimer--;
    }

    if ((s->lastVariantId == 0xFF) || (gemerl->hitStunFrames == 0) || (gemerl->hitPoints <= 0)) {
        result = SpriteAnim_Step((SpriteInstance *)s);
    }

    if ((tf->rotation != 0) && (gemerl->hitPoints > 0)) {
        s->frameFlags |= (u8)(gAffineSlotNext++ | 0x60);
        tf->x = s->x;
        tf->y = s->y;
        SpriteXform_Apply((SpriteInstance *)s, tf);
    } else {
        s->frameFlags &= ~0x7F;
    }
    SpriteDraw_Emit((SpriteInstance *)s);

    return result;
}

void Gemerl_DisplayDashDust(GemerlActor *gemerl)
{
    SpriteInstance *s = &gemerl->sprDashDust;

    if (SpriteAnim_Step(s) != ANIM_STEP_FINISHED) {
        s->x = I(gemerl->qPosX) - gCameraState.x;

        if (gemerl->sprBody.frameFlags & 0x400) {
            s->frameFlags |= 0x400;
            s->x -= 16;
        } else {
            s->frameFlags &= ~0x400;
            s->x += 16;
        }

        s->y = (I(gemerl->qPosY) - gCameraState.y) - 8;
        SpriteDraw_Emit(s);
    }
}

void Gemerl_DisplayHitSpark(GemerlActor *gemerl)
{
    SpriteInstance *s = &gemerl->sprImpactFx;

    if ((gemerl->effectTimer != 0) && (s->animId == 0x50E)) {
        gemerl->effectTimer--;
        s->x = (gemerl->qPosX >> 8) - gCameraState.x;
        s->y = ((gemerl->qPosY >> 8) - gCameraState.y) + 0xC;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void Gemerl_DisplayMuzzleFlash(GemerlActor *gemerl)
{
    SpriteInstance *s = &gemerl->sprImpactFx;

    if ((gemerl->effectTimer != 0) && (s->animId == 0x514)) {
        gemerl->effectTimer--;
        if (gemerl->sprBody.frameFlags & 0x400) {
            s->x = (I(gemerl->qPosX) - gCameraState.x) - 4;
        } else {
            s->x = (I(gemerl->qPosX) - gCameraState.x) + 4;
        }
        s->y = (I(gemerl->qPosY) - gCameraState.y) - 16;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

bool32 Gemerl_CheckPlayerCollision(GemerlActor *gemerl, s32 stateIndex)
{
    PlayerActor *p;
    s8 hitTimer;
    u8 pid;
    u32 result = 0;
    s32 canHurt = 1;
    SpriteInstance *s = (SpriteInstance *)&gemerl->sprBody;
    hitTimer = gemerl->invincibilityTimer;
    if (hitTimer != 0) {
        if (hitTimer < 60) {
            for (pid = 0; pid < 2; pid++) {
                p = &gPlayers[pid];
                if ((EntitiesManager_IsPlayerOutOfLocalPlay(p) == 0) && (s->hitboxSlots[1].index != -1) && (canHurt != 0)) {
                    Player_HurtOnSpriteHitbox(s, I(gemerl->qPosX), I(gemerl->qPosY), 1, p);
                }
            }
        }
    } else {
        u8 chara;
        Player_OfferEnemyTarget(gemerl->qPosX, gemerl->qPosY);
        chara = gPlayers[gStageData.playerIndex].identityBits.character;
        if (((chara == CHARACTER_CREAM) || (gPlayers[gPlayers[gStageData.playerIndex].identityBits.partnerIndex].identityBits.character == CHARACTER_CREAM))
            && (BossCommon_IsCheeseColliding((SpriteInstance *)s) == 1)) {
            result = 1;
        }
        for (pid = 0; pid < 2; pid++) {
            p = &gPlayers[pid];
            if (EntitiesManager_IsPlayerOutOfLocalPlay(p) == 0) {
                if ((s->hitboxSlots[0].index != -1) && (canHurt != 0)) {
                    if ((Player_AttackHitboxOverlapsSprite((SpriteInstance *)s, I(gemerl->qPosX), I(gemerl->qPosY), 0, p) == 1) && (stateIndex != 0)) {
                        result = 1;
                        canHurt = 0;
                        Player_ReboundFromEnemyHit(p);
                    } else if (Player_HurtOnSpriteHitbox((SpriteInstance *)s, I(gemerl->qPosX), I(gemerl->qPosY), 0, p) != 0) {
                        canHurt = 0;
                    }
                }
                if ((s->hitboxSlots[1].index != -1) && (canHurt != 0)) {
                    Player_HurtOnSpriteHitbox((SpriteInstance *)s, I(gemerl->qPosX), I(gemerl->qPosY), 1, p);
                }
            }
        }
    }
    return result;
}

bool32 Gemerl_CheckPlayerCollisionAlt(GemerlActor *gemerl, s32 stateIndex)
{
    PlayerActor *p;
    bool32 result = 0;
    s32 canHurt = 1;
    SpriteInstance *s = (SpriteInstance *)&gemerl->sprBody;
    u8 pid;

    if ((s8)gemerl->invincibilityTimer != 0) {
        for (pid = 0; pid < 2; pid++) {
            p = &gPlayers[pid];
            if ((EntitiesManager_IsPlayerOutOfLocalPlay(p) == 0) && (s->hitboxSlots[1].index != -1) && (canHurt != 0)) {
                Player_HurtOnSpriteHitbox(s, I(gemerl->qPosX), I(gemerl->qPosY), 1, p);
            }
        }
    } else {
        u8 chara;
        Player_OfferEnemyTarget(gemerl->qPosX, gemerl->qPosY);
        chara = gPlayers[gStageData.playerIndex].identityBits.character;
        if (((chara == CHARACTER_CREAM) || (gPlayers[gPlayers[gStageData.playerIndex].identityBits.partnerIndex].identityBits.character == CHARACTER_CREAM))
            && (BossCommon_IsCheeseColliding(s) == 1)) {
            result = 1;
        }
        for (pid = 0; pid < 2; pid++) {
            p = &gPlayers[pid];
            if (EntitiesManager_IsPlayerOutOfLocalPlay(p) == 0) {
                if (s->hitboxSlots[1].index != -1) {
                    if (Player_HurtOnSpriteHitbox(s, I(gemerl->qPosX), I(gemerl->qPosY), 1, p) != 0) {
                        canHurt = 0;
                    }
                }

                if ((s->hitboxSlots[0].index != -1) && (canHurt)) {
                    if ((Player_AttackHitboxOverlapsSprite(s, I(gemerl->qPosX), I(gemerl->qPosY), 0, p) == 1) && (stateIndex != 0)) {
                        Player_ReboundFromEnemyHit(p);
                        result = 1;
                    } else {
                        Player_HurtOnSpriteHitbox(s, I(gemerl->qPosX), I(gemerl->qPosY), 0, p);
                    }
                }
            }
        }
    }
    return result;
}

void Gemerl_HandleCoopMessage(u8 *message)
{
    GemerlActor *gemerl = TASK_PAYLOAD(gStageData.bossTask);
    SpriteInstance *s = (SpriteInstance *)&gemerl->sprBody;
    s32 x = message[2];
    s32 messageType = 0x7F;
    u32 xMatch;
    messageType &= x;
    x = message[3];
    x |= (message[4] << 8);
    xMatch = x;

    switch (messageType) {
        case 1: {
            gemerl->hitPoints = 0;
            gemerl->qPosX = Q(x);
            gemerl->qPosY = gemerl->qRestY;
            s->playbackRate = 0x10;
            Gemerl_EnterState((GemerlActor *)gemerl, 0x33);
        } break;
        case 2:
        case 3:
        case 4: {
            s32 value = 3;
            if (messageType >= value && gemerl->hitPoints != (u8)xMatch) {
                Gemerl_TakeHit((GemerlActor *)gemerl);
            }
        } break;
    }
}

bool32 Gemerl_StateIdleStart(GemerlActor *gemerl)
{
    Gemerl_EnterStateOnTimeout(gemerl, 1);
    return 0U;
}

bool32 Gemerl_StateIdleHoverA(GemerlActor *gemerl)
{
    u32 hitResult;

    Gemerl_EnterStateOnTimeout(gemerl, 3);
    if (gemerl->zone == 5) {
        hitResult = Gemerl_CheckPlayerCollisionAlt(gemerl, 1);
    } else {
        hitResult = Gemerl_CheckPlayerCollision(gemerl, 1);
    }
    if (hitResult != 0) {
        if (gemerl->zone == 5) {
            Gemerl_StartHitSpark(gemerl);
        } else {
            Gemerl_NoopHitReaction(gemerl);
            Gemerl_TakeHit(gemerl);
        }
    }
    Gemerl_DisplayHitSpark(gemerl);
    return 0U;
}

bool32 Gemerl_StateIdleHoverB(GemerlActor *gemerl)
{
    u32 hitResult;

    Gemerl_EnterStateOnTimeout(gemerl, 3);
    if (gemerl->zone == 5) {
        hitResult = Gemerl_CheckPlayerCollisionAlt(gemerl, 1);
    } else {
        hitResult = Gemerl_CheckPlayerCollision(gemerl, 1);
    }
    if (hitResult != 0) {
        if (gemerl->zone == 5) {
            Gemerl_StartHitSpark(gemerl);
        } else {
            Gemerl_NoopHitReaction(gemerl);
            Gemerl_TakeHit(gemerl);
        }
    }
    Gemerl_DisplayHitSpark(gemerl);
    return 0U;
}

bool32 Gemerl_StateIdleHoverC(GemerlActor *gemerl)
{
    Gemerl_EnterStateOnTimeout(gemerl, 3);

    if (Gemerl_CheckPlayerCollision(gemerl, 1) != 0) {
        Gemerl_NoopHitReaction(gemerl);
        Gemerl_TakeHit(gemerl);
    }
    Gemerl_DisplayHitSpark(gemerl);
    return 0U;
}

bool32 Gemerl_StateDashWindup(GemerlActor *gemerl)
{
    u16 dashSpeed;

    dashSpeed = kGemerlDashSpeeds[4 - gemerl->hitPoints][0];
    if (--gemerl->stateTimer == 0) {
        m4aSongNumStart(SFX_GEMERL_DASH);
        Gemerl_EnterState(gemerl, 5);
        Gemerl_SetVelocity(gemerl, (s16)dashSpeed, 0);
        Gemerl_SetVelocity(gemerl, 0, 1);
        Gemerl_SetDustDash(gemerl);
    } else if (Gemerl_CheckPlayerCollision(gemerl, 1) != 0) {
        Gemerl_NoopHitReaction(gemerl);
        Gemerl_TakeHit(gemerl);
    }
    return 0U;
}

bool32 Gemerl_StateHitPause(GemerlActor *gemerl)
{
    if (--gemerl->stateTimer == 0) {
        if (gemerl->hitPoints != 0) {
            Gemerl_EnterState(gemerl, 9);
        } else {
            Gemerl_EnterState(gemerl, 8);
        }
    }
    return 0U;
}

bool32 Gemerl_StateDefeatedStagger(GemerlActor *gemerl)
{
    SpriteInstance *s = (SpriteInstance *)&gemerl->sprBody;

    if (--gemerl->stateTimer == 0) {
        Gemerl_EnterState(gemerl, 8);
        s->frameFlags |= 0x400;
    }
    if (!(gStageData.timer & 0x3F)) {
        m4aSongNumStart(SFX_GEMERL_STAGGER);
    }
    return 0U;
}

bool32 Gemerl_StateCoopDefeatedFall(GemerlActor *gemerl)
{
    if (Gemerl_FallAndLand(gemerl, 0x200) == 1) {
        Gemerl_EnterState(gemerl, 0x33);
    }
    return 0U;
}

bool32 Gemerl_StateCoopIdle(GemerlActor *gemerl) { return 0U; }

bool32 Gemerl_StateTurnAround(GemerlActor *gemerl)
{
    SpriteInstance *s = (SpriteInstance *)&gemerl->sprBody;
    u32 unusedValue;

    if (Gemerl_CheckPlayerCollision(gemerl, 1) != 0) {
        Gemerl_NoopHitReaction(gemerl);
        Gemerl_TakeHit(gemerl);
        if (s->frameFlags & 0x400) {
            s->frameFlags &= ~0x400;
        } else {
            s->frameFlags |= 0x400;
        }
    } else {
        Gemerl_PickNextAttack(gemerl);
    }
    return 0U;
}

bool32 Gemerl_StatePickAttack(GemerlActor *gemerl)
{
    if (Gemerl_CheckPlayerCollision(gemerl, 1) != 0) {
        Gemerl_NoopHitReaction(gemerl);
        Gemerl_TakeHit(gemerl);
    } else {
        Gemerl_PickNextAttack(gemerl);
    }
    return 0U;
}

bool32 Gemerl_StateHitRecover(GemerlActor *gemerl)
{
    SpriteInstance *s = (SpriteInstance *)&gemerl->sprBody;
    s16 unusedShort;
    u32 savedFlags;
    u32 unusedValue;

    if (--gemerl->stateTimer == 0) {
        if (gemerl->hitPoints != 0) {
            gemerl->stateTimer = 1;
            Gemerl_PickNextAttack(gemerl);
        } else {
            savedFlags = s->frameFlags;
            Gemerl_EnterState(gemerl, 0x34);
            if (savedFlags & 0x400) {
                s->frameFlags |= 0x400;
            } else {
                s->frameFlags &= 0xFFFFFBFF;
            }
        }
    }
    return 0U;
}

bool32 Gemerl_StateIntroFall(GemerlActor *gemerl)
{
    s32 prevQY;
    s32 surfaceDist;
    s32 landedState;
    u8 zoneId;

    landedState = 0xB;
    zoneId = gemerl->zone;
    switch (zoneId) {
        case 0:
        case 1:
            landedState = 0xB;
            break;
        case 3:
            landedState = 0xD;
            break;
        case 5:
        case 7:
            landedState = 0xF;
            break;
    }
    prevQY = gemerl->qPosY;
    gemerl->qPosY = prevQY + 0x200;
    surfaceDist = Terrain_ScanSurfaceDistance((s32)(prevQY + 0xD00) >> 8, (s32)gemerl->qPosX >> 8, 1, 8, NULL, Terrain_ProbeTileAngleAlongY);
    if (surfaceDist <= 2) {
        gemerl->qPosY += surfaceDist << 8;
        Gemerl_EnterState(gemerl, landedState);
    }
    return 1U;
}

bool32 Gemerl_StateIntroLanded(GemerlActor *gemerl)
{
    Gemerl_EnterStateOnTimeout(gemerl, 0x10);
    return 1U;
}

bool32 Gemerl_StateIntroPose(GemerlActor *gemerl)
{
    Gemerl_EnterStateOnTimeout(gemerl, 0x11);
    return 1U;
}

bool32 Gemerl_StateJumpCrouch(GemerlActor *gemerl)
{
    s16 val = kGemerlJumpParams[gemerl->hitPoints][0];

    if (--gemerl->stateTimer == 0) {
        gemerl->qPosY -= Q(8);
        Gemerl_SetVelocity(gemerl, val, 1);
        Gemerl_EnterState(gemerl, 0x13);
        m4aSongNumStart(SFX_GEMERL_CROUCH);
    }
    if (Gemerl_CheckPlayerCollision(gemerl, 1) != 0) {
        Gemerl_NoopHitReaction(gemerl);
        Gemerl_TakeHit(gemerl);
    }
    return 0U;
}

bool32 Gemerl_StateJumpRise(GemerlActor *gemerl)
{
    s16 val = kGemerlJumpParams[gemerl->hitPoints][1];

    Gemerl_Accelerate(gemerl, 0, val);
    if ((s32)gemerl->qVelY > 0x200) {
        Gemerl_EnterState(gemerl, 0x14);
    }
    if (Gemerl_CheckPlayerCollision(gemerl, 1) != 0) {
        Gemerl_NoopHitReaction(gemerl);
        Gemerl_TakeHit(gemerl);
    }
    return 0U;
}

bool32 Gemerl_StateJumpLand(GemerlActor *gemerl)
{
    s16 val = -kGemerlJumpParams[gemerl->hitPoints][1];

    if (Gemerl_FallAndLand(gemerl, val) == 1) {
        if (gemerl->zone == ZONE_INDEX_3) {
            Gemerl_EnterState(gemerl, 0x32);
        } else {
            Gemerl_EnterState(gemerl, 7);
        }
        Gemerl_SetVelocity(gemerl, 0, 0);
        Gemerl_SetVelocity(gemerl, 0, 1);
        m4aSongNumStop(SFX_GEMERL_JUMP_CHARGE);
    }
    return 0U;
}

bool32 Gemerl_StateJumpSlide(GemerlActor *gemerl)
{
    SpriteInstance *s = (SpriteInstance *)&gemerl->sprBody;
    s32 reachedEdge;

    reachedEdge = 0;
    if (s->frameFlags & 0x400) {
        if (Q(gCameraState.maxX - 46) < gemerl->qPosX) {
            reachedEdge = 1;
        }
    } else if (Q(gCameraState.limitLeft + 46) > gemerl->qPosX) {
        reachedEdge = 1;
    }

    if (reachedEdge != 0) {
        Gemerl_SetDustStop(gemerl);
        Gemerl_EnterState(gemerl, 6);
        gemerl->qVelX >>= 1;
        m4aSongNumStop(SFX_GEMERL_JUMP_CHARGE);
    }

    Gemerl_CheckPlayerCollision(gemerl, 0);
    Gemerl_DisplayDashDust(gemerl);
    return 0U;
}

bool32 Gemerl_StateVolleyStart(GemerlActor *gemerl)
{
    if (Gemerl_EnterStateOnTimeout(gemerl, 0x19) == 1) {
        if (gStageData.zone == 3) {
            gemerl->attackIndex = 2;
        } else {
            gemerl->attackIndex = 0;
        }
        gemerl->missilesFired = 0;
    }
    if (Gemerl_CheckPlayerCollision(gemerl, 1) != 0) {
        Gemerl_NoopHitReaction(gemerl);
        Gemerl_TakeHit(gemerl);
    }
    return 0U;
}

bool32 Gemerl_StateVolleyAwaitMissiles(GemerlActor *gemerl)
{
    const GemerlAttackSpec *behavior = &kGemerlAttackBehaviors[gemerl->attackIndex];
    s32 allDone = 1;
    u8 i;

    for (i = 0; i < behavior->missileCount; i++) {
        if (gemerl->missileActive[i] != 0) {
            allDone = 0;
            break;
        }
    }

    if (allDone != 0) {
        Gemerl_EnterState(gemerl, 0x1F);
    }

    if (Gemerl_CheckPlayerCollision(gemerl, 1) != 0) {
        Gemerl_NoopHitReaction(gemerl);
        Gemerl_TakeHit(gemerl);
    }
    return 0U;
}

bool32 Gemerl_StateGrabApproach(GemerlActor *gemerl)
{
    PlayerActor *p = &gPlayers[PLAYER_SLOT_A];
    SpriteInstance *s = (SpriteInstance *)&gemerl->sprBody;

    if (Gemerl_EnterStateOnTimeout(gemerl, 0x1C) == 1) {
        if (s->frameFlags & 0x400) {
            if (Q(gCameraState.maxX - 46) >= p->qWorldX) {
                gemerl->qPosX = p->qWorldX + Q(40);
                s->frameFlags &= ~0x400;
            } else {
                gemerl->qPosX = p->qWorldX - Q(40);
                s->frameFlags |= 0x400;
            }
        } else {
            if (Q(gCameraState.limitLeft + 46) > p->qWorldX) {
#ifndef NON_MATCHING
                register s32 offsetX asm("r3") = Q(40);
                gemerl->qPosX = p->qWorldX + offsetX;
                asm("" ::"r"(offsetX));
#else
                gemerl->qPosX = p->qWorldX + Q(40);
#endif
                s->frameFlags &= ~0x400;
            } else {
                gemerl->qPosX = p->qWorldX - Q(40);
                s->frameFlags |= 0x400;
            }
        }
    }
    return 0U;
}

bool32 Gemerl_StateGrabRelease(GemerlActor *gemerl)
{
    Gemerl_EnterStateOnTimeout(gemerl, 0x32);
    Gemerl_DisplayDashDust(gemerl);
    return 0U;
}

bool32 Gemerl_StatePickAttackAfterVolley(GemerlActor *gemerl)
{
    if (Gemerl_CheckPlayerCollision(gemerl, 1) != 0) {
        Gemerl_NoopHitReaction(gemerl);
        Gemerl_TakeHit(gemerl);
    } else {
        Gemerl_PickNextAttack(gemerl);
    }
    return 0U;
}

bool32 Gemerl_StateSweepCrouch(GemerlActor *gemerl)
{
    s16 jumpSpeed = kGemerlJumpParams[gemerl->hitPoints][0];

    if (--gemerl->stateTimer == 0) {
        gemerl->qPosY -= Q(8);
        Gemerl_SetVelocity(gemerl, jumpSpeed, 1);
        Gemerl_EnterState(gemerl, 0x21);
        m4aSongNumStart(SFX_GEMERL_CROUCH);
    }
    if (Gemerl_CheckPlayerCollision(gemerl, 1) != 0) {
        Gemerl_NoopHitReaction(gemerl);
        Gemerl_TakeHit(gemerl);
    }
    return 0U;
}

bool32 Gemerl_StateSweepDescend(GemerlActor *gemerl)
{
    s16 fallAccel = -kGemerlJumpParams[gemerl->hitPoints][1];
    if (Gemerl_FallAndLand(gemerl, fallAccel) == 1) {
        Gemerl_EnterState(gemerl, 0x26);
        Gemerl_SetVelocity(gemerl, 0, 0);
        Gemerl_SetVelocity(gemerl, 0, 1);
    }
    if (Gemerl_CheckPlayerCollision(gemerl, 1) != 0) {
        Gemerl_NoopHitReaction(gemerl);
        Gemerl_TakeHit(gemerl);
    }
    return 0U;
}

bool32 Gemerl_StateSweepRecover(GemerlActor *gemerl)
{
    Gemerl_EnterStateOnTimeout(gemerl, 0x32);
    return 0U;
}

bool32 Gemerl_StateBarrageBrake(GemerlActor *gemerl)
{
    s32 riseAccel = -kGemerlJumpParams[gemerl->hitPoints][1];
    Gemerl_Accelerate(gemerl, 0, riseAccel);
    if ((s32)gemerl->qVelY < -Q(2.5)) {
        Gemerl_SetVelocity(gemerl, 0, 0);
        Gemerl_SetVelocity(gemerl, 0, 1);
        Gemerl_EnterState(gemerl, 0x2A);
        gemerl->qPosY += 0x800;
    }
    Gemerl_CheckPlayerCollision(gemerl, 0);
    return 0U;
}

bool32 Gemerl_StateBarrageHoldHigh(GemerlActor *gemerl)
{
    s16 unusedValue;

    if (--gemerl->stateTimer == 0) {
        gemerl->qPosX = ((s32)(gCameraState.limitLeft + gCameraState.maxX) >> 1) << 8;
        Gemerl_EnterState(gemerl, 0x2B);
    }
    return 0U;
}

bool32 Gemerl_StateBarrageSettleCenter(GemerlActor *gemerl)
{
    SpriteInstance *s = (SpriteInstance *)&gemerl->sprBody;

    if (Gemerl_EnterStateOnTimeout(gemerl, 0x2C) != 0) {
        gemerl->qPosY += 0xFFFFF800;
        if (s->frameFlags & 0x400) {
            s->variant += 1;
        }
    }
    return 0U;
}

bool32 Gemerl_StateBarrageSnapToEdge(GemerlActor *gemerl)
{
    SpriteInstance *s = (SpriteInstance *)&gemerl->sprBody;
    s32 edgeX;

    if (Gemerl_EnterStateOnTimeout(gemerl, 0x2E) != 0) {
        if (s->frameFlags & 0x400) {
            edgeX = gCameraState.maxX - 0xC;
        } else {
            edgeX = gCameraState.limitLeft + 0xC;
        }
        gemerl->qPosX = edgeX << 8;
    }
    return 0U;
}

bool32 Gemerl_StateBarrageDropIn(GemerlActor *gemerl)
{
    if (Gemerl_EnterStateOnTimeout(gemerl, 0x2F) != 0) {
        gemerl->qPosY += 0xFFFFF800;
    }
    return 0U;
}

bool32 Gemerl_StateBarrageRecover(GemerlActor *gemerl)
{
    Gemerl_EnterStateOnTimeout(gemerl, 0x32);
    return 0U;
}

void Gemerl_OnDestroy(TaskNode *t)
{
    GemerlActor *gemerl = TASK_PAYLOAD(t);

    if (gemerl->tilePool != NULL) {
        VramHeap_Release(gemerl->sprBody.tiles);
        VramHeap_Release(gemerl->sprDashDust.tiles);
        VramHeap_Release(gemerl->sprImpactFx.tiles);
        VramHeap_Release(gemerl->tilePool);
    }
}

void Gemerl_TaskStart()
{
    GemerlActor *gemerl = TASK_PAYLOAD(gRunningTask);
    void (*unusedCallback)(GemerlActor *);

    if (*gemerl->controlFlagPtr == 3) {
        Tasks_Kill(gRunningTask);
        return;
    }
    Gemerl_ClampToCameraX(gemerl);
    Gemerl_DisplayBody(gemerl);
    if (BossCommon_BeginCoopRegroup()) {
        gRunningTask->entryFn = Gemerl_TaskAwaitStart;
    } else {
        gRunningTask->entryFn = Gemerl_TaskBattle;
    }
}

void Gemerl_TaskAwaitStart(void)
{
    GemerlActor *gemerl = TASK_PAYLOAD(gRunningTask);
    if (*gemerl->controlFlagPtr == 3) {
        Tasks_Kill(gRunningTask);
        return;
    }
    Gemerl_ClampToCameraX(gemerl);
    Gemerl_DisplayBody(gemerl);
    if ((*gemerl->controlFlagPtr == 2) && BossCommon_PollCoopRegroup()) {
        gRunningTask->entryFn = Gemerl_TaskBattle;
    }
}

void Gemerl_TaskDefeated(void)
{
    GemerlActor *gemerl = TASK_PAYLOAD(gRunningTask);
    if (gemerl->hitStunFrames) {
        gemerl->hitStunFrames -= 1;
    } else if (gemerl->stepFn(gemerl) != 0) {
        *gemerl->controlFlagPtr = 0;
        return;
    }

    Gemerl_ApplyVelocity(gemerl);
    Gemerl_DisplayBody(gemerl);
}

void Gemerl_ClampToCameraX(GemerlActor *gemerl)
{
    s32 qX;
    s32 limit;

    if ((gemerl->stepFn != Gemerl_StateFlyOffDefeated)
        && ((limit = gCameraState.limitLeft << 8, qX = gemerl->qPosX, (qX < limit))
            || (limit = gCameraState.maxX << 8, (qX > limit)))) {
        gemerl->qPosX = limit;
    }
}

u32 Gemerl_FallAndLand(GemerlActor *gemerl, s16 accel)
{
    s32 surfaceDist;
    u32 landed;

    landed = 0;
    gemerl->qVelY += accel;
    surfaceDist = Terrain_ScanSurfaceDistance((s32)(gemerl->qPosY + 0xB00) >> 8, (s32)gemerl->qPosX >> 8, 1, 8, NULL, Terrain_ProbeTileAngleAlongY);
    if (surfaceDist <= 0) {
        gemerl->qPosY = ((gemerl->qPosY + ((surfaceDist + 1) << 8)) & 0xFFFFFF00) - 1;
        gemerl->qVelY = 0;
        landed = 1;
    }
    return landed;
}

bool32 Gemerl_EnterStateOnTimeout(GemerlActor *gemerl, s32 stateIndex)
{
    bool32 result = 0;

    if (--gemerl->stateTimer == 0) {
        result = 1;
        Gemerl_EnterState(gemerl, stateIndex);
    }

    return result;
}

void Gemerl_FaceScreenCenter(GemerlActor *gemerl)
{
    SpriteInstance *s = (SpriteInstance *)&gemerl->sprBody;

    if ((s32)(((s32)(gCameraState.limitLeft + gCameraState.maxX) >> 1) << 8) > (s32)gemerl->qPosX) {
        s->frameFlags |= 0x400;
    } else {
        s->frameFlags &= ~0x400;
    }
}

void Gemerl_SetVelocity(GemerlActor *gemerl, s16 speed, s8 axis)
{
    SpriteInstance *s = (SpriteInstance *)&gemerl->sprBody;
    if (axis == 0) {
        if (s->frameFlags & 0x400) {
            gemerl->qVelX = +speed;
            return;
        } else {
            gemerl->qVelX = -speed;
        }
        return;
    } else {
        gemerl->qVelY = speed;
    }
}

void Gemerl_Accelerate(GemerlActor *gemerl, s16 accelX, s16 accelY)
{
    SpriteInstance *s = (SpriteInstance *)&gemerl->sprBody;
    if (s->frameFlags & 0x400) {
        gemerl->qVelX -= accelX;
    } else {
        gemerl->qVelX += accelX;
    }
    gemerl->qVelY -= accelY;
}

void Gemerl_NoopHitReaction(GemerlActor *gemerl)
{
    if (gemerl->invincibilityTimer == 0) {
        u8 i;
        for (i = 0; i < 4; i++) {
            //
        }
    }
}

void Gemerl_SetDustStop(GemerlActor *gemerl)
{
    SpriteInstance *s = &gemerl->sprDashDust;
    s->variant = 1;
    s->lastVariantId = -1;
}

void Gemerl_SetDustDash(GemerlActor *gemerl)
{
    SpriteInstance *s = &gemerl->sprDashDust;
    s->variant = 0;
    s->lastVariantId = -1;
}

void Gemerl_StartHitSpark(GemerlActor *gemerl)
{
    SpriteInstance *s = &gemerl->sprImpactFx;
    gemerl->effectTimer = 0x14;
    s->animId = 0x50E;
    s->variant = 0;
    s->lastAnimId = -1;
    s->lastVariantId = -1;
    s->oamOrderBits = 0x480;
}

void Gemerl_StartMuzzleFlash(GemerlActor *gemerl)
{
    SpriteInstance *s = &gemerl->sprImpactFx;
    gemerl->effectTimer = 0x12;
    s->animId = 0x514;
    s->variant = 0;
    s->lastAnimId = -1;
    s->lastVariantId = -1;
    s->oamOrderBits = 0x500;
}
