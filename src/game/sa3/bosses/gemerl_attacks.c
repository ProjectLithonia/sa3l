#include "global.h"
#include "core.h"
#include "trig.h"
#include "lib/m4a/m4a.h"
#include "game/sa3/stage/stage.h"
#include "game/sa3/bosses/gemerl.h"
#include "game/sa3/bosses/eggman_escape.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/screen_shake.h"
#include "game/shared/stage/terrain_collision.h"
#include "constants/animations.h"
#include "constants/move_states.h"
#include "constants/songs.h"

void GemerlAttack_TaskFly(void);
void GemerlAttack_TaskExplode(void);
void GemerlAttack_DisplayExplosion(GemerlAttackUnit *attack);
void GemerlAttack_Display(GemerlAttackUnit *attack);

void GemerlAttack_InitSprites(GemerlAttackUnit *attack, u8 *vram);

bool32 GemerlAttack_CheckGroundHit(GemerlAttackUnit *attack, bool32 shakeOnImpact);

extern const s32 kGemerlDropColumnX[10];
extern const s32 kGemerlRiseOffsetX[10];
extern const s16 kGemerlSweepSpeeds[10];
extern const s16 kGemerlAccelTable[2][7];

void GemerlAttack_Create(GemerlActor *gemerl, u8 behaviorIndex, u8 slotIndex, u8 serialIndex)
{
    PlayerActor *p;
    GemerlAttackUnit *attack = TASK_PAYLOAD(Tasks_Spawn(GemerlAttack_TaskFly, sizeof(GemerlAttackUnit), 0x2100U, 0U, NULL));
    SpriteAffineParams *tf = &attack->tfBody;
    u32 spriteFlags;
    s32 someX;

    attack->stepFn = kGemerlAttackBehaviors[behaviorIndex].primaryStepFn;
    attack->behaviorIndex = behaviorIndex;
    attack->serialIndex = serialIndex;
    attack->slotIndex = slotIndex;
    someX = gemerl->qPosX;
    attack->qX = (gemerl->sprBody.frameFlags & 0x400) ? someX - Q(4) : someX + Q(4);
    attack->qY = (gemerl->qPosY - Q(8));
    attack->accel = (((4 - gemerl->hitPoints) * 32) + 32);
    attack->qVelX = 0;
    attack->qVelY = 0;
    attack->timer = 0;
    attack->activeFlag = &gemerl->missileActive[slotIndex];
    attack->releaseFlag = &gemerl->releaseMissiles;
    p = PLAYER_FROM_SLOT_B(PLAYER_SLOT_A);
    attack->playerPair[0] = PLAYER_FROM_SLOT_B(PLAYER_SLOT_A);
    attack->playerPair[1] = PLAYER_FROM_SLOT_B(PLAYER_SLOT_B);
    spriteFlags = gemerl->sprBody.frameFlags;
    attack->facingRight = BIT_EXTRACT(spriteFlags, FRAME_BIT_POS_X_FLIP);
    attack->launcherHitPoints = gemerl->hitPoints;
    attack->gemerl = gemerl;
    tf->rotation = 0;
    tf->qScaleX = Q(1);
    tf->qScaleY = Q(1);
    tf->x = 0;
    tf->y = 0;

    GemerlAttack_InitSprites(attack, gemerl->tilePool);

    if (attack->behaviorIndex != 8) {
        m4aSongNumStart(SFX_ATTACK_SPAWN);
    }
}

void GemerlAttack_InitSprites(GemerlAttackUnit *attack, u8 *vram)
{
    u8 i;
    SpriteInstance *s = &attack->sprBody;

    s->tiles = vram;
    s->animId = ANIMATION_GEMERL_TINY_MISSILE;
    s->variant = 0;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(18);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0x1000;
    s->x = 0;
    s->y = 0;
    SpriteAnim_Step(s);
    vram += ANIM_TILE_BUDGET(ANIMATION_GEMERL_TINY_MISSILE) * TILE_SIZE_4BPP;

    for (i = 0; i < (s32)ARRAY_COUNT(attack->sprTrail); i++) {
        s = &attack->sprTrail[i];
        s->tiles = vram;
        s->animId = ANIMATION_BOSS_EXPLOSION;
        s->variant = 1;
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(10);
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;
        s->x = 0;
        s->y = 0;
        s->frameFlags = 0x80000;
        SpriteAnim_Step(s);
    }
}

void GemerlAttack_TaskFly(void)
{
    GemerlActor *gemerl;
    s16 worldX, worldY;
    GemerlAttackUnit *attack = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &attack->sprBody;
    bool32 playerHit = 0;
    gemerl = attack->gemerl;

    if ((gemerl != NULL) && (gemerl->hitPoints <= 0)) {
        *attack->activeFlag = 0;
        Tasks_Kill(gRunningTask);
        return;
    }

    playerHit |= attack->stepFn(attack);
    worldX = I(attack->qX);
    worldY = I(attack->qY);
    playerHit |= Player_HurtOnSpriteHitbox(s, worldX, worldY, 0, attack->playerPair[0]);
    playerHit |= Player_HurtOnSpriteHitbox(s, worldX, worldY, 0, attack->playerPair[1]);
    playerHit |= GemerlAttack_CheckGroundHit(attack, 1);

    if (playerHit) {
        attack->timer = 0;
        gRunningTask->entryFn = GemerlAttack_TaskExplode;
        GemerlAttack_DisplayExplosion(attack);
        m4aSongNumStart(SFX_CAPSULE_DESTROY);
    } else {
        attack->qPrevX = attack->qX;
        attack->qPrevY = attack->qY;
        GemerlAttack_Display(attack);
    }
}

void GemerlAttack_Display(GemerlAttackUnit *attack)
{
    SpriteInstance *s = &attack->sprBody;
    SpriteAffineParams *tf = &attack->tfBody;

    s->x = I(attack->qX) - gCameraState.x;
    s->y = I(attack->qY) - gCameraState.y;
    s->frameFlags = (s->frameFlags & ~0x7F) | (u8)(gAffineSlotNext++ | 0x60);
    tf->x = s->x;
    tf->y = s->y;
    SpriteAnim_Step(s);
    SpriteXform_Apply(s, tf);
    SpriteDraw_Emit(s);
}

extern const s32 kGemerlExplosionOffsets[4];

void GemerlAttack_DisplayExplosion(GemerlAttackUnit *attack)
{
    s16 unusedY;
    s16 unusedX;
    s32 unusedOffset, offset;
    u8 firstVisible;
    u8 explosionIndex;
    SpriteInstance *s;
    SpriteAffineParams *tf;
    s32 lastIndex = (u8)(attack->timer >> 2);
    s16 screenX, screenY;
#if 0
    s32 offsets[4] = { //
        Q(0), -Q(4), //
        +Q(4), Q(0)//
    };
#else
    s32 offsets[4];
    memcpy(offsets, kGemerlExplosionOffsets, sizeof(offsets));
#endif
    if (lastIndex > 3U) {
        lastIndex = 3;
    }

    screenX = I(attack->qX) - gCameraState.x;
    screenY = I(attack->qY) - gCameraState.y;

    if (((attack->timer & 0x3) == 0) && (attack->timer < 13)) {
        s = &attack->sprTrail[lastIndex];
        tf = &attack->tfBody;
        offset = offsets[lastIndex];
        s->x = screenX + ((SIN(tf->rotation) * offset) >> 0x16);
        s->y = screenY + ((COS(tf->rotation) * offset) >> 0x16);
    }
    if (attack->timer < 21) {
        firstVisible = 0;
    } else {
        firstVisible = ((attack->timer - 20) >> 2);
    }

    for (explosionIndex = firstVisible; explosionIndex < lastIndex + 1; explosionIndex++) {
        s = &attack->sprTrail[explosionIndex];
        screenX = s->x + gCameraState.x;
        screenY = s->y + gCameraState.y;
        Player_HurtOnSpriteHitbox(s, screenX, screenY, 0, attack->playerPair[0]);
        Player_HurtOnSpriteHitbox(s, screenX, screenY, 0, attack->playerPair[1]);
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

bool32 GemerlAttack_MoveRiseToTop(GemerlAttackUnit *attack)
{
    const GemerlAttackSpec *entry = &kGemerlAttackBehaviors[attack->behaviorIndex];

    attack->tfBody.rotation = 0;
    attack->qVelX = ((s32)(COS(0x300) * attack->accel) >> 0xE) + attack->qVelX;
    attack->qVelY = ((s32)(SIN(0x300) * attack->accel) >> 0xE) + attack->qVelY;
    attack->qY += attack->qVelY;
    if (attack->qY < Q(gCameraState.limitTop)) {
        attack->qVelY = 0;
        attack->stepFn = entry->secondaryStepFn;
    }
    return 0U;
}

bool32 GemerlAttack_MoveDropFromTop(GemerlAttackUnit *attack)
{
    s32 dropColumns[10];
    void *unusedPtrA;
    void *unusedPtrB;
    void *unusedPtrC;
    void *unusedPtrD;
    u16 angle = 0x100;

    memcpy(dropColumns, kGemerlDropColumnX, sizeof(dropColumns));
    attack->tfBody.rotation = 0x200;
    attack->qX = dropColumns[attack->serialIndex] + Q(gCameraState.x);
    attack->qVelX += ((COS(angle) * attack->accel) >> 14);
    attack->qVelY += ((SIN(angle) * attack->accel) >> 14);
    attack->qY += attack->qVelY;

    return 0U;
}

bool32 GemerlAttack_MoveRiseOffscreen(GemerlAttackUnit *attack)
{
    s32 riseOffsets[10];
    s32 newY;
    u16 unusedAngle;
    void *unusedPtrA;
    void *unusedPtrB;
    void *unusedPtrC;
    void *unusedPtrD;
    const GemerlAttackSpec *entry = &kGemerlAttackBehaviors[attack->behaviorIndex];

    memcpy(riseOffsets, kGemerlRiseOffsetX, sizeof(riseOffsets));

    attack->qVelY = (u16)attack->qVelY - 0x40;
    newY = attack->qY + attack->qVelY;
    attack->qY = newY;
    if (newY < (s32)(gCameraState.limitTop << 8)) {
        attack->tfBody.rotation = 0x200;
        if (attack->facingRight != 0) {
            attack->qX -= Q(riseOffsets[attack->slotIndex]);
            attack->tfBody.rotation = attack->tfBody.rotation - 0x50;
        } else {
            attack->qX += Q(riseOffsets[attack->slotIndex]);
            attack->tfBody.rotation = attack->tfBody.rotation + 0x50;
        }

        attack->qY = 0;
        attack->qVelY = 0;
        attack->qVelX = 0;
        attack->stepFn = entry->secondaryStepFn;
    }
    return 0U;
}

static inline void GemerlAttack_SetRotation(SpriteAffineParams *tf, s32 angle) { tf->rotation = (angle - Q(1)) & 0x3FF; }

bool32 GemerlAttack_MoveLob(GemerlAttackUnit *attack)
{
    if (attack->facingRight != 0) {
        attack->qVelX += (attack->accel >> 2) + (attack->slotIndex * 4);
    } else {
        attack->qVelX -= (attack->accel >> 2) + (attack->slotIndex * 4);
    }
    attack->qVelY += (attack->accel >> 1) + 32;
    attack->qX += attack->qVelX;
    attack->qY += attack->qVelY;
    GemerlAttack_SetRotation(&attack->tfBody, Sprite_CalcVectorAngle((I(attack->qPrevY - attack->qY)), (I(attack->qPrevX - attack->qX))));
    return 0U;
}

bool32 GemerlAttack_MoveLoopAround(GemerlAttackUnit *attack)
{
    const GemerlAttackSpec *entry = &kGemerlAttackBehaviors[attack->behaviorIndex];
    s32 offscreen = 0;
    s32 newX;

    if ((s32)attack->qVelY > -Q(3)) {
        attack->qVelY = (u16)attack->qVelY - 0x30;
    } else {
        if (attack->facingRight != 0) {
            attack->qVelX += 80;
        } else {
            attack->qVelX -= 80;
        }
    }
    newX = attack->qX + attack->qVelX;
    attack->qX = newX;
    attack->qY += attack->qVelY;
    if (attack->facingRight != 0) {
        if (newX > (s32)((gCameraState.maxX + 0x14) << 8)) {
            offscreen = 1;
        }
    } else {
        if (newX < (s32)((gCameraState.limitLeft - 0x14) << 8)) {
            offscreen = 1;
        }
    }

    if (offscreen != 0) {
        s32 baseY;
        attack->stepFn = entry->secondaryStepFn;
        attack->qVelX = 0;
        attack->qVelY = 0;
        baseY = (gCameraState.limitBottom - 0x28);
        attack->qY = (baseY - (0x46 * (1 & attack->slotIndex))) << 8;

        if (attack->launcherHitPoints == 1) {
            if (1 & attack->slotIndex) {
                attack->qY += (attack->slotIndex << 8);
            } else {
                attack->qY -= (attack->slotIndex << 8);
            }
        }
        if (attack->facingRight != 0) {
            attack->qX = ((gCameraState.maxX + 0x14) << 8) + ((0x32 - (attack->slotIndex * 4)) << 0xA);
        } else {
            attack->qX = ((gCameraState.limitLeft - 0x14) << 8) - ((0x32 - (attack->slotIndex * 4)) << 0xA);
        }
    }
    GemerlAttack_SetRotation(&attack->tfBody, Sprite_CalcVectorAngle((I(attack->qPrevY - attack->qY)), (I(attack->qPrevX - attack->qX))));
    return 0U;
}

bool32 GemerlAttack_MoveSweepAcross(GemerlAttackUnit *attack)
{
    s16 sweepSpeeds[10];
    u32 reachedEdge;

    memcpy(sweepSpeeds, kGemerlSweepSpeeds, sizeof(sweepSpeeds));
    reachedEdge = 0;
    if (attack->facingRight != 0) {
        if (attack->qX >= (s32)((gCameraState.limitLeft + 0x28) << 8)) {
            attack->qVelX = -sweepSpeeds[attack->slotIndex];
        } else {
            reachedEdge = 1;
        }
    } else {
        if (attack->qX > (s32)((gCameraState.maxX - 0x28) << 8)) {
            reachedEdge = 1;
        } else {
            attack->qVelX = +sweepSpeeds[attack->slotIndex];
        }
    }
    attack->qX += attack->qVelX;
    attack->qY += attack->qVelY;
    GemerlAttack_SetRotation(&attack->tfBody, Sprite_CalcVectorAngle(I(attack->qPrevY - attack->qY), I(attack->qPrevX - attack->qX)));
    return reachedEdge;
}

static inline s32 GemerlAttack_CalcHoverLineY(GemerlAttackUnit *attack)
{
    s32 y = gCameraState.limitBottom - DISPLAY_HEIGHT;
    return Q(y + attack->slotIndex * 20);
}

bool32 GemerlAttack_MoveBounceAndAim(GemerlAttackUnit *attack)
{
    const GemerlAttackSpec *entry = &kGemerlAttackBehaviors[attack->behaviorIndex];
    bool32 flag = 0;
    bool32 flag2 = 0;

    if (attack->qY <= GemerlAttack_CalcHoverLineY(attack)) {
        if (++attack->timer < 16) {
            flag2 = 1;
        }
        flag = 1;
    } else {
        if (attack->timer == 0) {
            if (attack->facingRight != 0) {
                attack->qVelX = +0xD0;
            } else {
                attack->qVelX = -0xD0;
            }
            attack->qVelY = -Q(3) - ((6 - attack->slotIndex) * 0x6C);
        }
        attack->timer += 1;
        attack->qVelY += 0x20;
        attack->qX += attack->qVelX;
        attack->qY += attack->qVelY;
        if (attack->qY < GemerlAttack_CalcHoverLineY(attack)) {
            attack->timer = 0;
        }
    }

    if (flag != 0) {
        if (flag2 == 0) {
            PlayerActor *p;
            attack->stepFn = entry->secondaryStepFn;
            attack->timer = 0;
            p = attack->playerPair[0];
            attack->tfBody.rotation = (u16)Sprite_CalcVectorAngle(I(attack->qY - p->qWorldY), I(attack->qX - p->qWorldX));
        } else {
            if (attack->facingRight != 0) {
                attack->tfBody.rotation = (attack->tfBody.rotation + 0x40) & 0x3FF;
            } else {
                attack->tfBody.rotation = (attack->tfBody.rotation - 0x40) & 0x3FF;
            }
        }

        attack->qVelX = 0;
        attack->qVelY = 0;
        attack->qY = GemerlAttack_CalcHoverLineY(attack);
    } else {
        attack->tfBody.rotation = Sprite_CalcVectorAngle(I(attack->qPrevY - attack->qY), I(attack->qPrevX - attack->qX));
    }

    attack->tfBody.rotation = (attack->tfBody.rotation - Q(1)) & 0x3FF;

    return 0;
}

bool32 GemerlAttack_MoveAccelerateForward(GemerlAttackUnit *attack)
{
    u16 heading;
    u32 result = 0;
    if (++attack->timer == 0x78) {
        result = 1;
    } else if ((s32)attack->timer >= (s32)(attack->launcherHitPoints * 0x14)) {
        heading = (attack->tfBody.rotation - Q(1)) & 0x3FF;
        attack->qVelX = ((s32)(kTrigSineSamples[heading + 0x100] * (attack->accel + 0x40)) >> 0x10) + (u16)attack->qVelX;
        attack->qVelY = ((s32)(kTrigSineSamples[heading] * (attack->accel + 0x40)) >> 0x10) + (u16)attack->qVelY;
    }
    attack->qX += attack->qVelX;
    attack->qY += attack->qVelY;
    return result;
}

bool32 GemerlAttack_MoveRiseToLine(GemerlAttackUnit *attack)
{
    SpriteAffineParams *unusedTf;
    s32 unusedValue;
    s32 lineY;
    s32 unusedY;
    const GemerlAttackSpec *entry = &kGemerlAttackBehaviors[attack->behaviorIndex];

    lineY = (gCameraState.limitBottom - 0x96) << 8;
    if (attack->qY > lineY) {
        s32 currentX;
        attack->qVelX = 0;
        attack->qVelY = -0x3E0;
        currentX = attack->qX;
        attack->qY += attack->qVelY;
        attack->tfBody.rotation = Sprite_CalcVectorAngle((s16)((s32)((attack->qPrevY - attack->qY) << 8) >> 0x10),
                                                        (s16)((s32)((attack->qPrevX - currentX) << 8) >> 0x10));

    } else {
        attack->stepFn = entry->secondaryStepFn;
        attack->timer = 0;
        attack->qVelX = 0;
        attack->qVelY = 0;
        attack->qY = lineY;
        if (attack->facingRight != 0) {
            attack->tfBody.rotation = 0x220;
        } else {
            attack->tfBody.rotation = 0x3E0;
        }
    }
    attack->tfBody.rotation = (attack->tfBody.rotation - 0x100) & 0x3FF;
    return 0U;
}

bool32 GemerlAttack_MoveBounceOffEdges(GemerlAttackUnit *attack)
{
    SpriteAffineParams *rotTarget;
    u16 angle;
    s16 velX;
    SpriteAffineParams *tf = &attack->tfBody;

    angle = (tf->rotation - Q(1)) & 0x3FF;
    velX = (u32)((COS(angle) * ((attack->accel >> 1) + 0x40)) << 6) >> 16;
    attack->qVelX = velX;
    attack->qVelY = (s16)((SIN(angle) * ((attack->accel >> 1) + 0x40)) >> 10);
    attack->qX += attack->qVelX;
    attack->qY += attack->qVelY;
    if ((velX < 0) && (attack->qX < Q(gCameraState.limitLeft))) {
        attack->qX = Q(gCameraState.limitLeft);
        angle = 0x220;
        rotTarget = tf;
    } else if (velX > 0) {
#ifndef NON_MATCHING
        // TODO: Fake-match
        register s32 maxX asm("r0") = Q(gCameraState.maxX);
        register s32 x asm("r1") = attack->qX;
#else
        s32 maxX = Q(gCameraState.maxX);
        s32 x = attack->qX;
#endif
        if (x > maxX) {
            attack->qX = maxX;
            angle = 0x3E0;
            rotTarget = &attack->tfBody;
        } else {
            angle = attack->tfBody.rotation + 0x100;
            rotTarget = &attack->tfBody;
        }
    } else {
        angle = attack->tfBody.rotation + 0x100;
        rotTarget = &attack->tfBody;
    }
    rotTarget->rotation = (angle - Q(1)) & 0x3FF;
    return 0U;
}

bool32 GemerlAttack_MoveSpinInPlace(GemerlAttackUnit *attack)
{
    const GemerlAttackSpec *entry = &kGemerlAttackBehaviors[attack->behaviorIndex];
    PlayerActor *p;

    if (attack->facingRight != 0) {
        attack->tfBody.rotation = (attack->tfBody.rotation + 0xC0) & 0x3FF;
    } else {
        attack->tfBody.rotation = (attack->tfBody.rotation - 0xC0) & 0x3FF;
    }
    if (attack->timer == 0) {
        attack->qY += 0x800;
        attack->timer = 1;
    }
    if (*attack->releaseFlag != 0) {
        attack->stepFn = entry->secondaryStepFn;
        attack->timer = 0x5A;
        p = attack->playerPair[0];
        attack->tfBody.rotation = (Sprite_CalcVectorAngle(I(attack->qY - p->qWorldY), I(attack->qX - p->qWorldX)) - Q(1)) & 0x3FF;
    }
    return 0U;
}

bool32 GemerlAttack_MoveHomeTimed(GemerlAttackUnit *attack)
{
    s32 tableRow;
    u32 finished;
    s16 accelTable[2][7];
    SpriteAffineParams *tf = &attack->tfBody;
    u16 angle = (tf->rotation - Q(1)) & 0x3FF;

    memcpy(accelTable, &kGemerlAccelTable, sizeof(accelTable));
    finished = 0;
    tableRow = ((attack->behaviorIndex ^ 6) ? 1 : 0);
    if (--attack->timer == 0) {
        finished = 1;
    }
    attack->qVelX += ((s32)(COS(angle) * (accelTable[tableRow][attack->slotIndex] - ({
                                               s32 v = ((attack->launcherHitPoints * 4) - 0x10);
                                               v;
                                           })))
                       >> 0xE);
    attack->qVelY += ((s32)(SIN(angle) * (accelTable[tableRow][attack->slotIndex] - ({
                                               s32 v = ((attack->launcherHitPoints * 4) - 0x10);
                                               v;
                                           })))
                       >> 0xE);
    attack->qX += attack->qVelX;
    attack->qY += attack->qVelY;
    return finished;
}

bool32 GemerlAttack_MoveSpiralOut(GemerlAttackUnit *attack)
{
    SpriteAffineParams *unusedTf;
    u16 angle;
    s32 unusedValue;
    const GemerlAttackSpec *entry = &kGemerlAttackBehaviors[attack->behaviorIndex];

    if (attack->timer < 16) {
        if (attack->timer == 0) {
            attack->accel = ((4 - attack->launcherHitPoints) * 4) + 0x20;
            if (attack->facingRight != 0) {
                attack->qX += 0x400;
            } else {
                attack->qX -= 0x400;
            }
            attack->qY += 0x800;
            attack->tfBody.rotation = 170 * attack->slotIndex;
            attack->timer = 1;
        }
        attack->qX += attack->qVelX;
        attack->qY += attack->qVelY;
    }
    if (attack->facingRight != 0) {
        attack->tfBody.rotation = (attack->tfBody.rotation + 0x10) & 0x3FF;
    } else {
        attack->tfBody.rotation = (attack->tfBody.rotation - 0x10) & 0x3FF;
    }
    angle = (attack->tfBody.rotation - Q(1)) & 0x3FF;
    attack->qVelX = (s16)((s32)(COS(angle) * attack->accel) >> 0xB);
    attack->qVelY = (s16)((s32)(SIN(angle) * attack->accel) >> 0xB);
    attack->qX += attack->qVelX;
    attack->qY += attack->qVelY;

    if (*attack->releaseFlag != 0) {
        attack->stepFn = entry->secondaryStepFn;
        attack->timer = 0x2D;
    }

    return 0U;
}

bool32 GemerlAttack_MoveCurveTimed(GemerlAttackUnit *attack)
{
    s16 unusedVel;
    s32 unusedValue;
    u32 result;
    u16 angle = (attack->tfBody.rotation - Q(1)) & 0x3FF;
    result = 0;
    if (--attack->timer == 0) {
        result = 1;
    }
    if (attack->facingRight != 0) {
        attack->tfBody.rotation = (attack->tfBody.rotation + 8) & 0x3FF;
    } else {
        attack->tfBody.rotation = (attack->tfBody.rotation - 8) & 0x3FF;
    }
    attack->qVelX = ((COS(angle) * attack->accel) >> 9);
    attack->qVelY = ((SIN(angle) * attack->accel) >> 9);
    attack->qX += attack->qVelX;
    attack->qY += attack->qVelY;

    return result;
}

bool32 GemerlAttack_MoveAccelerateHeading(GemerlAttackUnit *attack)
{
    u16 angle = (attack->tfBody.rotation - Q(1)) & 0x3FF;
    attack->qVelX = ((s32)(COS(angle) * attack->accel) >> 0xE) + (u16)attack->qVelX;
    attack->qVelY = ((s32)(SIN(angle) * attack->accel) >> 0xE) + (u16)attack->qVelY;
    attack->qX += attack->qVelX;
    attack->qY += attack->qVelY;
    return 0U;
}

bool32 GemerlAttack_MoveRiseFast(GemerlAttackUnit *attack)
{
    const GemerlAttackSpec *entry = &kGemerlAttackBehaviors[attack->behaviorIndex];
    s32 unusedValue;

    attack->tfBody.rotation = 0;
    attack->qVelY -= 0x20;
    attack->qY += attack->qVelY;
    if (attack->qVelY < -Q(4)) {
        attack->stepFn = entry->secondaryStepFn;
    }
    return 0U;
}

void GemerlAttack_TaskExplode(void)
{
    GemerlAttackUnit *attack = TASK_PAYLOAD(gRunningTask);
    s16 unusedValue;

    if ((attack->gemerl != NULL) && (attack->gemerl->hitPoints <= 0)) {
        *attack->activeFlag = 0;
        Tasks_Kill(gRunningTask);
        return;
    }
    attack->qX += attack->qVelX;
    attack->qY += attack->qVelY;
    GemerlAttack_CheckGroundHit(attack, 0);
    if (++attack->timer == 0x20) {
        *attack->activeFlag = 0;
        Tasks_Kill(gRunningTask);
        return;
    }
    GemerlAttack_DisplayExplosion(attack);
}

bool32 GemerlAttack_CheckGroundHit(GemerlAttackUnit *attack, u32 shakeOnImpact)
{
    s32 surfaceDist;
    u32 hitGround;

    hitGround = 0;
    surfaceDist = Terrain_ScanSurfaceDistance((s32)(attack->qY + 0xA) >> 8, (s32)attack->qX >> 8, 1, 8, NULL, Terrain_ProbeTileAngleAlongY);
    if (surfaceDist <= 0) {
        attack->qY = ((attack->qY + ((surfaceDist + 1) << 8)) & 0xFFFFFF00) - 1;
        if (shakeOnImpact != 0) {
            ScreenShake_Start(0x200U, 0x40U, 0U, -1U, 0x91);
        }
        hitGround = 1;
    }
    return hitGround;
}
#if 0
#endif