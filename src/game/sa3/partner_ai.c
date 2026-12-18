#include "global.h"
#include "core.h"
#include "trig.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h" // PlayerDeath_ApplyDeathState
#include "game/sa3/stage/stage.h"
#include "constants/move_states.h"

void PartnerAi_ThinkFollowLeader(PartnerAiState *strc, PlayerActor *partner, PlayerActor *player);
void PartnerAi_UpdateEnemyTargeting(PartnerAiState *strc, PlayerActor *partner, PlayerActor *player);
void PartnerAi_PushInput(PartnerAiController *strc, u16 input);
void PartnerAi_RegisterEnemyTarget(PartnerAiController *strc, PlayerActor *p, s32 qTargetX, s32 qTargetY);
u16 PartnerAi_ReadBufferedInput(PartnerAiController *strc);
bool32 PartnerAi_ShouldJump(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); // B
bool32 PartnerAi_ShouldSpindash(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); // B
bool32 PartnerAi_ShouldFly(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); // B
bool32 PartnerAi_ShouldGroundAttackEnemy(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); // B
bool32 PartnerAi_ShouldAirAttackEnemy(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); // B
bool32 PartnerAi_ShouldTailsFlyingAttack(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); // B
bool32 PartnerAi_ShouldDownAttackEnemy(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); // B
bool32 PartnerAi_ShouldSonicTrickUpEnemy(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); // B
bool32 PartnerAi_ShouldSonicTrickUp(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); // B
u16 PartnerAi_InputSteerInAir(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); // A
u16 PartnerAi_InputFly(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); // A
bool32 PartnerAi_ShouldKnucklesGlide(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); // B
u16 PartnerAi_InputJumpHold(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p);
u16 PartnerAi_InputSpindashCharge(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p);
u16 PartnerAi_InputCreamAirJump(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p);
u16 PartnerAi_InputAmyAirBoost(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p);
u16 PartnerAi_InputKnucklesGlide(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p);
u16 PartnerAi_InputKnucklesClimb(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p);
u16 PartnerAi_InputGroundAttackStart(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); // A
u16 PartnerAi_InputAirAttack(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p);
u16 PartnerAi_InputDownAttack(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p);
u16 PartnerAi_InputSonicTrickUp(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p);
u16 PartnerAi_InputTailsFlyingAttack(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); // A
void PartnerAi_SetAction(PartnerAiController *controller, u32 actionId);
u16 PartnerAi_GetNewInput(PartnerAiController *strc);
void PartnerAi_OverwriteInput(PartnerAiController *strc, u16 input);
bool32 PartnerAi_ShouldPause(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); // B
bool32 PartnerAi_ShouldStepTowardDestination(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); // B
bool32 PartnerAi_ShouldLookUp(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); // B
bool32 PartnerAi_ShouldLookDown(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); // B
bool32 PartnerAi_ShouldSteerInAir(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); // B
bool32 PartnerAi_ShouldCreamAirJump(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); // B
bool32 PartnerAi_ShouldAmyAirBoost(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); // B
u16 PartnerAi_InputRepeatLast(struct PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); // A
u16 PartnerAi_InputStartPause(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); // A
u16 PartnerAi_InputStepTowardDestination(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); // A
u16 PartnerAi_InputJumpWhenGrounded(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); // A
u16 PartnerAi_InputLookUp(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); // A
u16 PartnerAi_InputLookDown(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); // A
u16 PartnerAi_InputTapDown(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); // A
u16 PartnerAi_InputJumpPress(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p);
u16 PartnerAi_InputSpindashCrouch(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); // A
u16 PartnerAi_InputCreamAirJumpStart(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); // A
u16 PartnerAi_InputAmyAirBoostStart(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); // A
u16 PartnerAi_InputKnucklesGlideStart(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); // A
u16 PartnerAi_InputAirAttackStart(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); // A
u32 PartnerAi_InputDownAttackStart(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); // A
u32 PartnerAi_InputSonicTrickUpStart(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); // A
u16 PartnerAi_InputRepeatUntilTimeout(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p);
void PartnerAi_PushTrailPoint(PartnerAiTrail *strc, PlayerActor *p);
s32 PartnerAi_WarpToTrail(PlayerActor *partner, PlayerActor *player, PartnerAiTrail *strc164, s32 requiredDx, s32 requiredDy);
void PartnerAi_ResetTrail(PartnerAiTrail *strc);
void PartnerAi_RecordTrail(PartnerAiTrail *strc, PlayerActor *partner);
bool32 PartnerAi_IsNearTrailPoint(PartnerAiTrail *strc, PlayerActor *partner);
void PartnerAi_InitController(PartnerAiController *controller); /* extern */
void PartnerAi_TeardownController(PartnerAiController *strc); /* extern */
void PartnerAi_RunAction(PartnerAiController *controller, PlayerActor *partner, PlayerActor *player); /* extern */
bool32 PartnerAi_CheckActionCondition(PartnerAiController *, s32, PlayerActor *, PlayerActor *); /* extern */
bool32 PartnerAi_TryAction(PartnerAiController *, s32, PlayerActor *, PlayerActor *); /* extern */
void PartnerAi_SetDestination(PartnerAiController *controller, s32 qDestX, s32 qDestY); /* extern */
void PartnerAi_UpdateDestinationDelta(PartnerAiController *controller); /* extern */
void PartnerAi_SnapshotPositions(PartnerAiController *controller, PlayerActor *partner, PlayerActor *player); /* extern */
void PartnerAi_ClearEnemyTarget(PartnerAiController *strc); /* extern */
bool32 PartnerAi_HasEnemyTarget(PartnerAiController *strc); /* extern */
u16 PartnerAi_InputGroundAttackEnd(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); /* extern */
void PartnerAi_TeardownTrail(PartnerAiTrail *strc164); /* extern */
void PartnerAi_RandomizeFollowOffset(PartnerAiState *strc, PlayerActor *partner, PlayerActor *player); /* static */
u16 PartnerAi_InputTailsFlyingAttackEnd(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p); /* static */
void PartnerAi_Init(PartnerAiState *strc);
void PartnerAi_Teardown(PartnerAiState *strc);
void PartnerAi_UpdateCatchUp(PartnerAiState *strc, PlayerActor *partner, PlayerActor *player);
bool32 PartnerAi_CanTargetEnemies(PartnerAiState *strc);

const PartnerAiController kPartnerAiControllerDefaults = {
    .goalDistSq = -1,
    .targetDistSq = -1,
};

// TODO: Match the functions needing a cast, with correct return type!
const PartnerAiAction kPartnerAiActions[19] = {
    { PartnerAi_InputRepeatLast, NULL, 0 },
    { PartnerAi_InputStartPause, PartnerAi_ShouldPause, 1 },
    { PartnerAi_InputStepTowardDestination, PartnerAi_ShouldStepTowardDestination, 2 },
    { PartnerAi_InputJumpWhenGrounded, PartnerAi_ShouldJump, 3 },
    { PartnerAi_InputLookUp, PartnerAi_ShouldLookUp, 0 },
    { PartnerAi_InputLookDown, PartnerAi_ShouldLookDown, 0 },
    { PartnerAi_InputTapDown, NULL, 0 },
    { PartnerAi_InputSpindashCrouch, PartnerAi_ShouldSpindash, 4 },
    { PartnerAi_InputSteerInAir, PartnerAi_ShouldSteerInAir, 5 },
    { PartnerAi_InputFly, PartnerAi_ShouldFly, 6 },
    { PartnerAi_InputCreamAirJumpStart, PartnerAi_ShouldCreamAirJump, 6 },
    { PartnerAi_InputAmyAirBoostStart, PartnerAi_ShouldAmyAirBoost, 6 },
    { (void *)PartnerAi_InputSonicTrickUpStart, PartnerAi_ShouldSonicTrickUp, 6 },
    { PartnerAi_InputKnucklesGlideStart, PartnerAi_ShouldKnucklesGlide, 6 },
    { PartnerAi_InputGroundAttackStart, PartnerAi_ShouldGroundAttackEnemy, 4 },
    { PartnerAi_InputAirAttackStart, PartnerAi_ShouldAirAttackEnemy, 6 },
    { (void *)PartnerAi_InputDownAttackStart, PartnerAi_ShouldDownAttackEnemy, 6 },
    { (void *)PartnerAi_InputSonicTrickUpStart, PartnerAi_ShouldSonicTrickUpEnemy, 6 },
    { PartnerAi_InputTailsFlyingAttack, PartnerAi_ShouldTailsFlyingAttack, 6 },
};

typedef void (*PartnerAiThinkFunc)(PartnerAiState *strc, PlayerActor *partner, PlayerActor *player);
extern PartnerAiThinkFunc kPartnerAiThinkHandlers[2];
extern PartnerAiState kPartnerAiInitialState; // some template

void PartnerAi_ThinkFollowLeader(PartnerAiState *strc, PlayerActor *partner, PlayerActor *player)
{
    PartnerAiController *controller;
    s32 destDy;
    s32 behindOffsetX;
    s32 destDx;

    controller = &strc->controller;
    PartnerAi_RandomizeFollowOffset(strc, partner, player);
    PartnerAi_SnapshotPositions(controller, partner, player);
    if ((gStageData.act != 7) && (gStageData.act != 9) && (gStageData.zone != 7) && (PartnerAi_HasEnemyTarget(controller) != 0)) {
        PartnerAi_SetDestination(controller, controller->qTargetX, controller->qTargetY);
    } else {
        if (player->moveState & MOVE_FLAG_FACING_LEFT) {
            behindOffsetX = +Q(12);
        } else {
            behindOffsetX = -Q(12);
        }
        PartnerAi_SetDestination(controller, player->qWorldX + strc->qFollowOffsetX + behindOffsetX, player->qWorldY + strc->qFollowOffsetY);
        destDx = controller->qGoalX - partner->qWorldX;
        destDy = controller->qGoalY - partner->qWorldY;

        if ((ABS(destDx) < Q(24)) && (ABS(destDy) < Q(24))) {
            if (PartnerAi_TryAction(controller, 4, partner, player)) {
                return;
            }
            if (PartnerAi_TryAction(controller, 5, partner, player)) {
                return;
            }
            if (!PartnerAi_CheckActionCondition(controller, 1, partner, player)) {
                return;
            }
            PartnerAi_SetAction(controller, 1U);
            return;
        }
    }

    PartnerAi_UpdateDestinationDelta(controller);

    if (((gStageData.act == ACT_SLOT_BOSS) || (gStageData.act == ACT_SLOT_BONUS_ENEMIES) || (gStageData.zone == ZONE_INDEX_FINALE)
         || ((!PartnerAi_TryAction(controller, 14, partner, player)) && (!PartnerAi_TryAction(controller, 17, partner, player))
             && (!PartnerAi_TryAction(controller, 16, partner, player)) && (!PartnerAi_TryAction(controller, 15, partner, player))
             && (!PartnerAi_TryAction(controller, 18, partner, player))))
        && (!PartnerAi_TryAction(controller, 9, partner, player)) && (!PartnerAi_TryAction(controller, 10, partner, player))
        && (!PartnerAi_TryAction(controller, 11, partner, player)) && (!PartnerAi_TryAction(controller, 12, partner, player))
        && (!PartnerAi_TryAction(controller, 13, partner, player)) && (!PartnerAi_TryAction(controller, 8, partner, player))
        && (!PartnerAi_TryAction(controller, 7, partner, player)) && (!PartnerAi_TryAction(controller, 3, partner, player))
        && (!PartnerAi_TryAction(controller, 2, partner, player))) {
        PartnerAi_TryAction(controller, 1, partner, player);
    }
}

void PartnerAi_RandomizeFollowOffset(PartnerAiState *strc, PlayerActor *partner, PlayerActor *player)
{
    u32 randomOffset;

    if ((strc->frameCounter & 0x3F) == 0x3F) {
        if (!(0xF00 & LCG_NEXT_U32())) {
            if (((partner->identityBits.character == CHARACTER_TAILS) && (player->identityBits.character == CHARACTER_SONIC))
                || ((partner->identityBits.character == CHARACTER_CREAM))) {
                randomOffset = (u32)(LCG_NEXT_U32() << 15) >> 19;
                strc->qFollowOffsetX = randomOffset - Q(16);
            } else {
                randomOffset = (u32)(LCG_NEXT_U32() << 14) >> 18;
                strc->qFollowOffsetX = randomOffset - Q(32);
            }
        }
    }
}

void PartnerAi_UpdateEnemyTargeting(PartnerAiState *strc, PlayerActor *partner, PlayerActor *player)
{
    s32 engageFrames;
    s16 targetingEnabled;
    s32 unusedRandA;
    s32 unusedRandB;
    s32 engageCap;

    targetingEnabled = 0;
    if (partner->hurtGraceFrames != 0) {
        strc->hurtCooldown = ((((u32)LCG_NEXT_U32() >> 4) & 0xFF) + 30);
    }
    engageFrames = strc->leaderActiveFrames;
    if (player->newKeys & ~0xC0) {
        engageFrames += 90;
    } else if (player->heldKeys & ~0xC0) {
        engageFrames += 2;
    }

    engageCap = (((u32)LCG_NEXT_U32() >> 4) & 0xFF) + 120;
    if (engageCap > engageFrames) {
        engageCap = engageFrames;
    }
    strc->leaderActiveFrames = (s16)engageCap;

    if (strc->leaderActiveFrames != 0) {
        targetingEnabled = 1;
        strc->leaderActiveFrames--;
    }
    if (strc->hurtCooldown != 0) {
        targetingEnabled = 0;
        strc->hurtCooldown--;
    }
    strc->targetingEnabled = targetingEnabled;
}

void PartnerAi_Init(PartnerAiState *strc)
{
    DmaCopy32(3, &kPartnerAiInitialState, strc, sizeof(*strc));
    PartnerAi_InitController(&strc->controller);
    PartnerAi_ResetTrail(&strc->trail);
}

void PartnerAi_Teardown(PartnerAiState *strc)
{
    PartnerAi_TeardownController(&strc->controller);
    PartnerAi_TeardownTrail(&strc->trail);
}

void PartnerAi_Update(PartnerAiState *strc, PlayerActor *partner, PlayerActor *player)
{
    PartnerAiController *controller = &strc->controller;
    s32 mode = strc->plannerMode;

    PartnerAi_UpdateCatchUp(strc, partner, player);
    kPartnerAiThinkHandlers[mode](strc, partner, player);
    PartnerAi_RunAction(controller, partner, player);
    PartnerAi_ClearEnemyTarget(controller);
    PartnerAi_UpdateEnemyTargeting(strc, partner, player);
    strc->frameCounter++;
}

void PartnerAi_UpdateCatchUp(PartnerAiState *strc, PlayerActor *partner, PlayerActor *player)
{
    s32 qDX;
    s32 qDY;
    s32 requiredDx;
    s32 requiredDy;
    s32 qPlayerX, qPlayerY;
    s32 qPartnerX, qPartnerY;

    qPartnerX = partner->qWorldX;
    qPartnerY = partner->qWorldY;
    qPlayerX = player->qWorldX;
    qPlayerY = player->qWorldY;
    qDX = qPlayerX - qPartnerX;
    qDY = qPlayerY - qPartnerY;

    if (!(partner->moveState & MOVE_FLAG_DEAD)) {
        PartnerAi_RecordTrail(&strc->trail, player);
        if ((ABS(qDX) < 0x2D000) && (ABS(qDY) < 0x1E000)) {
            strc->farFromLeaderFrames = 0;
            return;
        }

        if (++strc->farFromLeaderFrames >= 240) {
            if (ABS(qDX) >= Q(720)) {
                requiredDx = qDX;
            } else {
                requiredDx = 0;
            }

            if (ABS(qDY) >= Q(480)) {
                requiredDy = qDY;
            } else {
                requiredDy = 0;
            }

            if (PartnerAi_WarpToTrail(partner, player, &strc->trail, requiredDx, requiredDy)) {
                strc->farFromLeaderFrames = 0;
                return;
            }
            PlayerDeath_ApplyDeathState(partner);
            strc->farFromLeaderFrames = 0;
        }
    }
}

u16 PartnerAi_GetInput(PartnerAiState *strc) { return PartnerAi_ReadBufferedInput(&strc->controller); }

bool32 PartnerAi_CanTargetEnemies(PartnerAiState *strc) { return strc->targetingEnabled; }

void PartnerAi_ThinkNothing(void) { }

void PartnerAi_PushInput(PartnerAiController *strc, u16 input)
{
    strc->pressedKeys = input & ~strc->keyHistory[strc->keyHistoryHead];
    strc->keyHistoryHead = (strc->keyHistoryHead + 1) & 0x7F;
    strc->keyHistory[strc->keyHistoryHead] = input;
}
// TODO: Match without gotos!
u32 PartnerAi_ShouldJump(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    s16 unusedA;
    s16 unusedB;
    s32 randValue;
    s32 unusedDy;
    s32 unusedC;
    s32 absDy;
    s32 unusedD;
    s32 absDx;
    s32 scaledSpeed;
    s32 chance;
    u32 partnerMoveState;
    u32 result;

    if (strc->actionId == 3)
        goto ret0;
    {
        partnerMoveState = partner->moveState;
        if (partnerMoveState & MOVE_FLAG_IN_AIR)
            goto ret0;

        {
            if (p->moveState & MOVE_FLAG_IN_AIR) {
                if (strc->qLeaderY < (strc->qPartnerY + Q(8))) {
                    chance = 0xF00;
                } else {
                    chance = 0x100;
                }
            } else if (partner->identityBits.animState == PAS_HANG_HANDLE) {
                if (p->identityBits.animState != PAS_HANG_HANDLE) {
                    if (strc->qGoalDY < -Q(8)) {
                        chance = Q(3);
                    } else {
                        chance = Q(15);
                    }
                } else {
                    chance = 0x100;
                }
            } else {
                if (partnerMoveState & MOVE_FLAG_TAG_SUMMONED) {
                ret0:
                    return 0U;
                }
                if (partner->identityBits.animState == PAS_PUSH) {
                    if (p->identityBits.animState != PAS_PUSH) {
                        chance = 0x1000;
                    } else {
                        absDx = strc->qGoalDX;
                        if (absDx < 0) {
                            absDx = 0 - absDx;
                        }
                        absDy = strc->qGoalDY;
                        if (absDy < 0) {
                            absDy = 0 - absDy;
                        }
                        chance = (absDx + absDy) >> 8;
                    }
                } else {
                    if ((strc->qGoalDX ^ partner->qSpeedGround) >= 0) {
                        scaledSpeed = partner->qSpeedGround << 6;

                        if (ABS(strc->qGoalDX) < ABS(scaledSpeed)) {
                            chance = 0x100;
                            if (strc->qGoalDY <= -Q(8)) {
                                chance <<= 2;
                            }
                        } else {
                            chance = 0x20;
                            if (strc->qGoalDY <= -Q(8)) {
                                chance = 0x40;
                            }
                        }
                    } else {
                        unusedDy = strc->qGoalDY;
                        if (strc->qGoalDY > 0) {
                            chance = 0x20;
                        } else if (strc->qGoalDY <= -Q(16)) {
                            chance = 0x200;
                        } else {
                            chance = 0x80;
                        }
                    }
                }
            }
        block_34:
            randValue = LCG_NEXT_U32();
            result = 0;
            if ((u32)chance > (u32)((u32)(randValue << 8) >> 0x10)) {
                result = 1;
            }
            return result;
        }
    }
block_11:
    return result;
}

u32 PartnerAi_ShouldSpindash(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    s32 randValue;
    s32 spinBits;
    s32 destDx;
    s32 unusedDy;
    s32 absDxCopy;
    s32 bonusX;
    s32 unusedA;
    s32 bonusY;
    s32 absDx;
    u32 result;
    u32 chance;

    if ((strc->actionId == 7) || (partner->moveState & MOVE_FLAG_IN_AIR) || ((spinBits = partner->teamAbilities & 6, (spinBits != 2)) && (spinBits != 6))) {
        return 0U;
    }
    destDx = strc->qGoalDX;
    absDx = destDx;
    if (destDx < 0) {
        absDx = 0 - destDx;
    }
    if (absDx > Q(120)) {
        absDxCopy = ABS(destDx);
        chance = (absDxCopy - Q(120)) >> 0xB;
        bonusX = chance;
        if (bonusX > 0x100) {
            bonusX = 0x100;
        }
        chance = bonusX + 0x100;
    } else {
        unusedDy = strc->qGoalDY;
        if (strc->qGoalDY < -Q(120)) {
            chance = (ABS(strc->qGoalDY) - Q(120)) >> 0xB;
            bonusY = chance;
            if (bonusY > 0x80) {
                bonusY = 0x80;
            }
            chance = bonusY + 0x80;
        } else {
            chance = 0x10;
        }
    }
    randValue = LCG_NEXT_U32();
    gRngState = randValue;
    result = 0;
    if (chance > (u32)((u32)(randValue << 8) >> 0x10)) {
        result = 1;
    }
    return result;
}

u32 PartnerAi_ShouldFly(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    s16 unusedSpeed;
    s32 randValue;
    s32 airJumpBits;
    s32 unusedA;
    u32 result;
    u32 chance;

    if (strc->actionId != 9) {
        if (MOVE_FLAG_IN_AIR & partner->moveState) {
            if (!(partner->moveState & MOVE_FLAG_UNDERWATER)) {
                airJumpBits = partner->teamAbilities & 0x180;
                if ((((partner->identityBits.character == CHARACTER_TAILS) && ((airJumpBits == 0) || (airJumpBits == 0x180)))
                     || ((partner->identityBits.character == CHARACTER_CREAM) && ((airJumpBits == 0x100) || (airJumpBits == 0x180))))
                    && (strc->qGoalDY < -Q(16))) {
                    if (partner->qSpeedAirY > -Q(0.65625)) {
                        chance = 0x200;
                        if (partner->qSpeedAirY < +Q(0.65625)) {
                            chance = 0x2000;
                        }
                        randValue = LCG_NEXT_U32();
                        result = 0;
                        if (chance > (u32)((u32)(randValue << 8) >> 0x10)) {
                            result = 1;
                        }
                        return result;
                    }
                }
            }
        }
    }
    return 0U;
}

u32 PartnerAi_ShouldGroundAttackEnemy(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    u32 randValue;
    s32 unusedA;
    s32 unusedB;
    s32 groundAttackBits;
    s32 max;
    s32 unusedC;
    s32 unusedD;
    s32 reachX;
    u32 result;

    if (!(((strc->actionId != 0xE) && !(partner->moveState & MOVE_FLAG_IN_AIR)) && (((0 - ~strc->targetDistSq) | ~strc->targetDistSq) < 0))) {
        return 0U;
    }
    {
        groundAttackBits = partner->teamAbilities & 0x18;
        if (((partner->identityBits.character == CHARACTER_SONIC) && ((groundAttackBits == 0) || (groundAttackBits == 8)))
            || ((partner->identityBits.character == CHARACTER_CREAM) && ((groundAttackBits == 0) || (groundAttackBits == 8) || (groundAttackBits == 0x10)))) {
            reachX = Q(72);
        } else {
            reachX = Q(48);
        }

        if ((ABS(strc->qGoalDX) > reachX) || (ABS(strc->qGoalDY) > (max = Q(32)))) {
            return 0U;
        } else {
            randValue = LCG_NEXT_U32();
            result = 0;
            randValue = (randValue << 8) >> 0x10;
            if (max > randValue) {
                result = 1;
            }
        }
    }

    return result;
}

bool32 PartnerAi_ShouldAirAttackEnemy(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    s32 randValue;
    s32 airAttackBits;
    s32 reachX;
    u32 result;
    s32 max;

    if ((strc->actionId == 0xF) || !(partner->moveState & MOVE_FLAG_IN_AIR) || (((0 - ~strc->targetDistSq) | ~strc->targetDistSq) >= 0)) {
        return 0U;
    }

    airAttackBits = partner->teamAbilities & 0xC000;
    reachX = 0;
    if ((partner->identityBits.character == CHARACTER_CREAM) && ((airAttackBits == 0x4000) || (airAttackBits == 0xC000))) {
        reachX = 0x4000;
    } else if (((partner->identityBits.character == CHARACTER_SONIC) && ((airAttackBits == 0x4000) || (airAttackBits == 0x8000)))
               || ((partner->identityBits.character == CHARACTER_TAILS) && ((airAttackBits == 0x4000) || (airAttackBits == 0x8000)))
               || ((partner->identityBits.character == CHARACTER_KNUCKLES) && (airAttackBits == 0x4000))
               || ((partner->identityBits.character == CHARACTER_AMY) && ((airAttackBits == 0x4000) || (airAttackBits == 0x20)))) {
        reachX = Q(32);
    }

    if ((ABS(strc->qGoalDX) > reachX) || (ABS(strc->qGoalDY) > (max = Q(32)))) {
        return 0U;
    }

    randValue = LCG_NEXT_U32();
    result = 0;
    if ((u32)max > (u32)((u32)(randValue << 8) >> 0x10)) {
        result = 1;
    }
    return result;
}

bool32 PartnerAi_ShouldTailsFlyingAttack(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    s32 randValue;
    u32 result;
    s32 max;

    if (strc->actionId != 18) {
        if (strc->actionId == 9) {
            if ((partner->moveState & MOVE_FLAG_IN_AIR) && (((0 - ~strc->targetDistSq) | ~strc->targetDistSq) < 0)) {
                u32 airJumpBits = (partner->teamAbilities & 0x180);
                if (((partner->identityBits.character) == CHARACTER_TAILS) && (airJumpBits == 0x180)) {
                    if (ABS(strc->qGoalDX) <= (max = Q(32))) {
                        if (ABS(strc->qGoalDY) <= Q(32)) {
                            randValue = LCG_NEXT_U32();
                            result = FALSE;
                            if (max > (u32)((u32)(randValue << 8) >> 0x10)) {
                                result = TRUE;
                            }
                            return result;
                        }
                    }
                }
            }
        }
    }
    return 0U;
}

u32 PartnerAi_ShouldDownAttackEnemy(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    s32 randValue;
    s32 unusedA;
    s32 unusedB;
    s32 unusedC;
    u32 result;
    s32 max;

    if ((strc->actionId != 0x10) && (partner->moveState & MOVE_FLAG_IN_AIR)) {
        if ((((0 - ~strc->targetDistSq) | ~strc->targetDistSq) < 0) && ((u32)strc->goalDistSq <= SQUARED(120))) {
            if ((ABS(strc->qGoalDX) <= Q(32)) && (strc->qGoalDY > 0xFFF)) {
                u32 abilityFlags = partner->teamAbilities;
                if ((((partner->identityBits.character == CHARACTER_SONIC)) || (partner->identityBits.character == CHARACTER_KNUCKLES)
                     || (partner->identityBits.character == CHARACTER_CREAM) || (partner->identityBits.character == CHARACTER_AMY))
                    && (abilityFlags & 0x20000)) {
                    max = Q(32);
                    randValue = LCG_NEXT_U32();
                    result = 0;
                    if (max > (u32)((u32)(randValue << 8) >> 0x10)) {
                        result = 1;
                    }
                    return result;
                }
                goto block_16;
            }
        }
    }
block_16:
    return 0U;
}

u32 PartnerAi_ShouldSonicTrickUpEnemy(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    s32 randValue;
    s32 invTargetDistSq;
    s32 unusedA;
    u32 result;
    s32 max;

    if ((strc->actionId != 0x11) && (partner->moveState & MOVE_FLAG_IN_AIR)) {
        invTargetDistSq = ~strc->targetDistSq;
        if ((((0 - invTargetDistSq) | invTargetDistSq) < 0) && ((u32)strc->goalDistSq <= SQUARED(120))) {
            if ((ABS(strc->qGoalDX) <= (max = Q(32))) && (strc->qGoalDY <= -Q(16))) {
                s32 abilityFlags = partner->teamAbilities;
                if ((partner->identityBits.character == CHARACTER_SONIC) && (abilityFlags & 0x10000)) {
                    randValue = LCG_NEXT_U32();
                    result = 0;
                    if (max > (u32)((u32)(randValue << 8) >> 0x10)) {
                        result = 1;
                    }
                    return result;
                }
            }
            goto block_13;
        }
    }
block_13:
    return 0U;
}

u32 PartnerAi_ShouldSonicTrickUp(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    s16 speedY;
    s32 randValue;
    s32 unusedA;
    u32 result;
    u32 chance;

    if ((strc->actionId != 0xC) && (partner->moveState & MOVE_FLAG_IN_AIR)) {
        u32 abilityFlags = partner->teamAbilities;
        if ((partner->identityBits.character == CHARACTER_SONIC) && (abilityFlags & 0x10000) && ((u32)strc->goalDistSq <= SQUARED(120))) {
            if ((ABS(strc->qGoalDX) <= 0x2000) && (strc->qGoalDY <= -Q(16))) {
                speedY = partner->qSpeedAirY;
                if (speedY > -0xA8) {
                    chance = 0x100;
                    if (speedY <= 0xA7) {
                        chance = 0x1000;
                    }
                    randValue = LCG_NEXT_U32();
                    result = 0;
                    if (chance > (u32)((u32)(randValue << 8) >> 0x10)) {
                        result = 1;
                    }
                    return result;
                }
            }
            goto block_15;
        }
    }
block_15:
    return 0U;
}

u32 PartnerAi_ShouldKnucklesGlide(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    s16 speedY;
    s32 randValue;
    s32 airJumpBits;
    s32 unusedA;
    s32 minDy;
    u32 result;
    u32 chance;

    if ((strc->actionId != 0xD) && (partner->moveState & MOVE_FLAG_IN_AIR)) {
        airJumpBits = partner->teamAbilities & 0x180;
        if ((partner->identityBits.character == CHARACTER_KNUCKLES) && ((airJumpBits == 0x80) || (airJumpBits == 0x100) || (airJumpBits == 0x180))) {
            if (ABS(strc->qGoalDX) >= +Q(80)) {
                if (airJumpBits == 0x180) {
                    minDy = -Q(80);
                } else {
                    minDy = Q(0);
                }
                if (strc->qGoalDY >= minDy) {
                    speedY = partner->qSpeedAirY;
                    if (speedY > -0xA8) {
                        chance = 0x100;
                        if (speedY <= 0xA7) {
                            chance = 0x1000;
                        }
                        randValue = LCG_NEXT_U32();
                        result = 0;
                        if (chance > (u32)((u32)(randValue << 8) >> 0x10)) {
                            result = 1;
                        }
                        return result;
                    }
                }
                goto block_18;
            }
            goto block_18;
        }
    }
block_18:
    return 0U;
}

u16 PartnerAi_InputJumpHold(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    u16 resultKeys = strc->keyHistory[strc->keyHistoryHead];

    if (strc->phaseFramesLeft-- > 0) {
        return resultKeys;
    }

    resultKeys &= ~DPAD_SIDEWAYS;

    if (strc->qGoalDX > +Q(2)) {
        resultKeys |= DPAD_RIGHT;
    }

    if (strc->qGoalDX < -Q(2)) {
        resultKeys |= DPAD_LEFT;
    }

    if (strc->qGoalY < partner->qWorldY && (partner->moveState & MOVE_FLAG_IN_AIR) && partner->qSpeedAirY < 0) {
        return resultKeys;
    }

    resultKeys &= ~gStageData.padLayout.keyJump;
    strc->actionId = 0;
    strc->inputFn = kPartnerAiActions->getInput;
    strc->actionFramesLeft = (((u32)LCG_NEXT_U32() >> 8) & 0x1F) + 60;

    return resultKeys;
}

u16 PartnerAi_InputSpindashCharge(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    s32 unusedRand;
    u16 unusedKeys;
    u16 resultKeys;

    resultKeys = strc->keyHistory[strc->keyHistoryHead];
    if (resultKeys & gStageData.padLayout.keyJump) {
        resultKeys &= ~gStageData.padLayout.keyJump;
    } else {
        if ((0xF & strc->phaseFramesLeft) == 0xF) {
            resultKeys |= gStageData.padLayout.keyJump;
        }
    }

    if (strc->phaseFramesLeft-- <= 0) {
        resultKeys &= ~(gStageData.padLayout.keyJump | 0x80);
        strc->actionId = 0;
        strc->inputFn = kPartnerAiActions->getInput;
        strc->actionFramesLeft = (((u32)LCG_NEXT_U32() >> 8) & 0x1F) + 0x3C;
    }
    return resultKeys;
}

u16 PartnerAi_InputSteerInAir(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    s32 randValue;
    u16 resultKeys;

    resultKeys = strc->keyHistory[strc->keyHistoryHead];
    if (partner->moveState & MOVE_FLAG_IN_AIR) {
        resultKeys &= 0xFFCF;
        if (strc->qGoalDX > +Q(2)) {
            resultKeys |= 0x10;
        }
        if (strc->qGoalDX < -Q(2)) {
            resultKeys |= 0x20;
        }
    } else {
        strc->actionId = 0;
        strc->inputFn = kPartnerAiActions->getInput;
        randValue = LCG_NEXT_U32();
        gRngState = randValue;
        strc->actionFramesLeft = (((u32)randValue >> 8) & 0x1F) + 0x3C;
    }
    return resultKeys;
}

u16 PartnerAi_InputFly(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    s32 randValue;
    u16 resultKeys;

    resultKeys = strc->keyHistory[strc->keyHistoryHead];

    if (!(partner->moveState & MOVE_FLAG_IN_AIR)) {
        strc->actionId = 0;
        strc->inputFn = kPartnerAiActions->getInput;
        randValue = LCG_NEXT_U32();
        gRngState = randValue;
        strc->actionFramesLeft = (((u32)randValue >> 8) & 0x1F) + 0x3C;
        resultKeys = resultKeys & ~gStageData.padLayout.keyJump;
    } else {
        resultKeys = resultKeys & 0xFFCF;

        if (strc->qGoalDX > +Q(2)) {
            resultKeys |= 0x10;
        }
        if (strc->qGoalDX < -Q(2)) {
            resultKeys |= 0x20;
        }
        resultKeys = resultKeys ^ gStageData.padLayout.keyJump;
        if (strc->qGoalDY > 0) {
            if (!(p->moveState & MOVE_FLAG_IN_AIR)) {
                resultKeys &= ~gStageData.padLayout.keyJump;
            } else if (strc->qGoalDY > Q(16)) {
                resultKeys &= ~gStageData.padLayout.keyJump;
            }
        }
    }
    return resultKeys;
}

u16 PartnerAi_InputCreamAirJump(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    s32 randValue;
    u16 resultKeys;

    resultKeys = strc->keyHistory[strc->keyHistoryHead];
    if (!(partner->moveState & MOVE_FLAG_IN_AIR)) {
        strc->actionId = 0;
        strc->inputFn = kPartnerAiActions->getInput;
        randValue = LCG_NEXT_U32();
        gRngState = randValue;
        strc->actionFramesLeft = (((u32)randValue >> 8) & 0x1F) + 0x3C;
        resultKeys = resultKeys & ~gStageData.padLayout.keyJump;
    } else {
        resultKeys = resultKeys & 0xFFCF;
        if (strc->qGoalDX > +Q(2)) {
            resultKeys |= 0x10;
        }
        if (strc->qGoalDX < -Q(2)) {
            resultKeys |= 0x20;
        }
        resultKeys = resultKeys | gStageData.padLayout.keyJump;
        if (strc->qGoalDY < -Q(16)) {
            resultKeys &= ~gStageData.padLayout.keyJump;
        }
    }
    return resultKeys;
}

u16 PartnerAi_InputAmyAirBoost(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    s32 randValue;
    s32 unusedA;
    u16 resultKeys;
    u8 unusedB;

    resultKeys = strc->keyHistory[strc->keyHistoryHead];
    resultKeys &= ~gStageData.padLayout.attack;

    if (!(partner->moveState & MOVE_FLAG_IN_AIR)) {
        strc->actionId = 0;
        strc->inputFn = kPartnerAiActions->getInput;
        randValue = LCG_NEXT_U32();
        gRngState = randValue;
        strc->actionFramesLeft = (((u32)randValue >> 8) & 0x1F) + 0x3C;
    } else {
        resultKeys &= 0xFFCF;
        if (strc->qGoalDX > +Q(2)) {
            resultKeys |= 0x10;
        }
        if (strc->qGoalDX < -Q(2)) {
            resultKeys |= 0x20;
        }
    }
    return resultKeys;
}

u16 PartnerAi_InputKnucklesGlide(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    s32 randValue;
    u16 resultKeys;

    resultKeys = strc->keyHistory[strc->keyHistoryHead];
    if (!(partner->moveState & MOVE_FLAG_IN_AIR)) {
        if ((u32)(u16)((u16)partner->identityBits.animState - PAS_KNUCKLES_WALL_GRAB) <= 1U) {
            strc->inputFn = PartnerAi_InputKnucklesClimb;
            resultKeys &= ~gStageData.padLayout.keyJump;
        } else {
            resultKeys &= ~gStageData.padLayout.keyJump;
            strc->actionId = 0;
            strc->inputFn = kPartnerAiActions->getInput;
            randValue = LCG_NEXT_U32();
            gRngState = randValue;
            strc->actionFramesLeft = (((u32)randValue >> 8) & 0x1F) + 0x3C;
        }
    } else {
        resultKeys &= 0xFFCF;
        if (strc->qGoalDX > +Q(2)) {
            resultKeys |= 0x10;
        }
        if (strc->qGoalDX < -Q(2)) {
            resultKeys |= 0x20;
        }
    }
    return resultKeys;
}

// TODO: Match without gotos!
u16 PartnerAi_InputKnucklesClimb(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    s32 unusedA;
    s32 unusedB;
    s32 unusedC;
    u16 resultKeys;
    u8 unusedD;

    resultKeys = strc->keyHistory[strc->keyHistoryHead];
    if (partner->moveState & MOVE_FLAG_IN_AIR) {
        resultKeys = resultKeys & 0xFF3F;
        strc->actionId = 0;
    block_2:
        strc->inputFn = kPartnerAiActions->getInput;
        strc->actionFramesLeft = (((u32)LCG_NEXT_U32() >> 8) & 0x1F) + 60;
    } else if (partner->identityBits.animState != PAS_KNUCKLES_WALL_GRAB && partner->identityBits.animState != PAS_KNUCKLES_WALL_CLIMB) {
        resultKeys = resultKeys & 0xFF3F;
        strc->actionId = 0;
        goto block_2;
    } else {
        if (strc->qGoalDY < -Q(8)) {
            resultKeys = resultKeys & 0xFF7F;
            resultKeys = resultKeys | 0x40;
        } else if (strc->qGoalDY > +Q(8)) {
            resultKeys = resultKeys & 0xFFBF;
            resultKeys = resultKeys | 0x80;
        } else {
            resultKeys = resultKeys & 0xFF3F;
        }
    }
    return resultKeys;
}

u16 PartnerAi_InputGroundAttackStart(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    u16 resultKeys = strc->keyHistory[strc->keyHistoryHead];
    s32 attackDownMask = gStageData.padLayout.attack | 0x80;

    if (resultKeys & attackDownMask) {
        resultKeys = resultKeys & ~attackDownMask;
    } else {
        if ((strc->qGoalDX < 0) && !(partner->moveState & MOVE_FLAG_FACING_LEFT)) {
            resultKeys = (resultKeys & ~0x10);
            resultKeys |= 0x20;
        }
        if ((strc->qGoalDX > 0) && (partner->moveState & MOVE_FLAG_FACING_LEFT)) {
            resultKeys = (resultKeys & ~0x20);
            resultKeys |= 0x10;
        }
        resultKeys = resultKeys | gStageData.padLayout.attack;
        strc->inputFn = PartnerAi_InputGroundAttackEnd;
    }

    return resultKeys;
}

u16 PartnerAi_InputAirAttack(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    s32 randValue;
    u16 resultKeys = strc->keyHistory[strc->keyHistoryHead];

    if (!(partner->moveState & MOVE_FLAG_IN_AIR)) {
        strc->actionId = 0;
        strc->inputFn = kPartnerAiActions->getInput;
        randValue = LCG_NEXT_U32();
        gRngState = randValue;
        strc->actionFramesLeft = (((u32)randValue >> 8) & 0x1F) + 0x3C;
        resultKeys = resultKeys & ~(gStageData.padLayout.attack | 0x80);
    } else {
        resultKeys = resultKeys & 0xFFCF;
        if (strc->qGoalDX > +Q(2)) {
            resultKeys |= 0x10;
        }
        if (strc->qGoalDX < -Q(2)) {
            resultKeys |= 0x20;
        }
    }
    return resultKeys;
}

u16 PartnerAi_InputDownAttack(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    s32 randValue;
    s32 unusedA;
    u16 resultKeys;
    u8 unusedB;

    resultKeys = strc->keyHistory[strc->keyHistoryHead];
    if (!(partner->moveState & MOVE_FLAG_IN_AIR)) {
        strc->actionId = 0;
        strc->inputFn = kPartnerAiActions->getInput;
        randValue = LCG_NEXT_U32();
        gRngState = randValue;
        strc->actionFramesLeft = (((u32)randValue >> 8) & 0x1F) + 0x3C;
        resultKeys = resultKeys & ~(gStageData.padLayout.attack | 0x80);
    } else {
        resultKeys = resultKeys & 0xFFCF;
        if (strc->qGoalDX > +Q(2)) {
            resultKeys |= 0x10;
        }
        if (strc->qGoalDX < -Q(2)) {
            resultKeys |= 0x20;
        }
    }
    return resultKeys;
}

u16 PartnerAi_InputSonicTrickUp(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    s32 randValue;
    s32 destDx;
    u16 resultKeys;

    resultKeys = strc->keyHistory[strc->keyHistoryHead];
    if (!(partner->moveState & MOVE_FLAG_IN_AIR)) {
        strc->actionId = 0;
        strc->inputFn = kPartnerAiActions->getInput;
        randValue = LCG_NEXT_U32();
        gRngState = randValue;
        strc->actionFramesLeft = (((u32)randValue >> 8) & 0x1F) + 0x3C;
        resultKeys = resultKeys & ~(gStageData.padLayout.attack | 0x40);
    } else {
        resultKeys = resultKeys & 0xFFCF;
        destDx = strc->qGoalDX;
        if (destDx > +Q(2)) {
            resultKeys |= 0x10;
        }
        if (destDx < -Q(2)) {
            resultKeys |= 0x20;
        }
    }
    return resultKeys;
}

u16 PartnerAi_InputTailsFlyingAttack(PartnerAiController *strc, PlayerActor *partner, PlayerActor *player)
{
    s32 randValue;
    s32 destDy;
    s32 destDx;
    u16 resultKeys;
    u16 unusedKeys;

    resultKeys = strc->keyHistory[strc->keyHistoryHead];
    if (!(partner->moveState & MOVE_FLAG_IN_AIR)) {
        strc->actionId = 0;
        strc->inputFn = kPartnerAiActions->getInput;
        randValue = LCG_NEXT_U32();
        strc->actionFramesLeft = (((u32)randValue >> 8) & 0x1F) + 0x3C;
        resultKeys &= ~gStageData.padLayout.keyJump;
    } else {
        resultKeys ^= gStageData.padLayout.keyJump;
        destDy = strc->qGoalDY;
        if (destDy > 0) {
            if (!(player->moveState & MOVE_FLAG_IN_AIR)) {
                resultKeys &= ~gStageData.padLayout.keyJump;
            } else if (destDy > 0x1000) {
                resultKeys &= ~gStageData.padLayout.keyJump;
            }
        }
        if (resultKeys & gStageData.padLayout.attack) {
            resultKeys = resultKeys & ~gStageData.padLayout.attack;
        } else {
            destDx = strc->qGoalDX;
            if ((destDx < 0) && !(partner->moveState & MOVE_FLAG_FACING_LEFT)) {
                resultKeys = (resultKeys & ~0x10);
                resultKeys |= 0x20;
            }
            if ((destDx > 0) && (partner->moveState & MOVE_FLAG_FACING_LEFT)) {
                resultKeys = (resultKeys & ~0x20);
                resultKeys |= 0x10;
            }
            resultKeys = resultKeys | gStageData.padLayout.attack;
            strc->inputFn = PartnerAi_InputTailsFlyingAttackEnd;
        }
    }
    return resultKeys;
}

u16 PartnerAi_InputTailsFlyingAttackEnd(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    s32 destDy;
    u16 resultKeys;

    resultKeys = strc->keyHistory[strc->keyHistoryHead];
    if (!(partner->moveState & MOVE_FLAG_IN_AIR)) {
        strc->actionId = 0;
        strc->inputFn = kPartnerAiActions->getInput;
        strc->actionFramesLeft = (((u32)LCG_NEXT_U32() >> 8) & 0x1F) + 0x3C;
        return resultKeys & ~gStageData.padLayout.keyJump;
    } else {
        resultKeys = resultKeys ^ gStageData.padLayout.keyJump;
        destDy = strc->qGoalDY;
        if (destDy > 0) {
            if (!(p->moveState & MOVE_FLAG_IN_AIR)) {
                resultKeys &= ~gStageData.padLayout.keyJump;
            } else if (destDy > 0x1000) {
                resultKeys &= ~gStageData.padLayout.keyJump;
            }
        }
        resultKeys = resultKeys & 0xFFCF;

        if (strc->qGoalDX > +Q(2)) {
            resultKeys |= 0x10;
        }
        if (strc->qGoalDX < -Q(2)) {
            resultKeys |= 0x20;
        }
        strc->actionId = 9;
        strc->inputFn = kPartnerAiActions[9].getInput;
        strc->actionFramesLeft = (((u32)LCG_NEXT_U32() >> 8) & 0x1F) + 0x3C;
    }
    return resultKeys;
}

void PartnerAi_InitController(PartnerAiController *controller)
{
    DmaFill16(3, 0, controller, sizeof(*controller));
    DmaCopy16(3, &kPartnerAiControllerDefaults, controller, sizeof(*controller));
    PartnerAi_SetAction(controller, 0U);
}

void PartnerAi_TeardownController(PartnerAiController *strc) { }

void PartnerAi_RunAction(PartnerAiController *controller, PlayerActor *partner, PlayerActor *player)
{
    PartnerAi_PushInput(controller, controller->inputFn(controller, partner, player));

    // TODO: Might be off-by-one error?
    if (controller->actionFramesLeft-- < 0) {
        PartnerAi_SetAction(controller, 0U);
    }
}

u8 PartnerAi_ReadByte(u8 *bytePtr) { return *bytePtr; }

bool32 PartnerAi_CheckActionCondition(struct PartnerAiController *strc, s32 index, PlayerActor *partner, PlayerActor *p)
{
    PartnerAiConditionFn func = kPartnerAiActions[index].canStart;

    if (func != NULL) {
        return func(strc, partner, p);
    }

    return 1;
}

void PartnerAi_RequestAction(PartnerAiController *strc, u32 actionId)
{
    u8 currentAction = strc->actionId;
    if ((currentAction != actionId) && (kPartnerAiActions[currentAction].priority <= kPartnerAiActions[actionId].priority)) {
        PartnerAi_SetAction(strc, actionId);
    }
}

void PartnerAi_SetAction(PartnerAiController *controller, u32 actionId)
{
    s32 randValue;

    controller->actionId = actionId;
    controller->inputFn = kPartnerAiActions[actionId].getInput;
    randValue = LCG_NEXT_U32();
    controller->actionFramesLeft = (((u32)randValue >> 8) & 0x1F) + 0x3C;
}

bool32 PartnerAi_TryAction(struct PartnerAiController *strc, s32 index, PlayerActor *partner, PlayerActor *p)
{
    PartnerAiConditionFn condition;
    s32 allowed;

    condition = kPartnerAiActions[index].canStart;
    if (condition != NULL) {
        allowed = condition(strc, partner, p);
    } else {
        allowed = 1;
    }

    if (allowed != 0) {
        PartnerAi_RequestAction(strc, index);
    } else {
        return 0;
    }

    return 1;
}

void PartnerAi_SetDestination(PartnerAiController *controller, s32 qDestX, s32 qDestY)
{
    controller->qGoalX = qDestX;
    controller->qGoalY = qDestY;
}

void PartnerAi_GetDestination(PartnerAiController *controller, s32 *outQDestX, s32 *outQDestY)
{
    if (outQDestX != NULL) {
        *outQDestX = controller->qGoalX;
    }
    if (outQDestY != NULL) {
        *outQDestY = controller->qGoalY;
    }
}

void PartnerAi_UpdateDestinationDelta(PartnerAiController *controller)
{
    s16 angle;
    s32 qDy;
    s32 qDx;
    s32 pxDx;
    s32 distSq;
    s32 pxDy;

    qDx = controller->qGoalX - controller->qPartnerX;
    qDy = controller->qGoalY - controller->qPartnerY;
    pxDx = I(qDx);
    pxDy = I(qDy);
    distSq = SQUARED(pxDx) + SQUARED(pxDy);
    angle = Sprite_CalcVectorAngle(qDy, qDx);
    controller->qGoalDX = qDx;
    controller->qGoalDY = qDy;
    controller->goalDistSq = (distSq);
    controller->goalAngle = angle;
}

void PartnerAi_SnapshotPositions(PartnerAiController *controller, PlayerActor *partner, PlayerActor *player)
{
    controller->qPartnerX = partner->qWorldX;
    controller->qPartnerY = partner->qWorldY;
    controller->qLeaderX = player->qWorldX;
    controller->qLeaderY = player->qWorldY;
}

void PartnerAi_RegisterEnemyTarget(PartnerAiController *strc, PlayerActor *p, s32 qTargetX, s32 qTargetY)
{
    s32 pxDy;
    s32 pxDx;
    u32 distSq;

    pxDx = (qTargetX - p->qWorldX);
    pxDy = (qTargetY - p->qWorldY);
    pxDx >>= 8;
    pxDy >>= 8;
    distSq = (pxDx * pxDx) + (pxDy * pxDy);
    if ((u32)strc->targetDistSq >= distSq) {
        strc->qTargetX = qTargetX;
        strc->qTargetY = qTargetY;
        strc->targetDistSq = (s32)distSq;
    }
}

void PartnerAi_ClearEnemyTarget(PartnerAiController *strc) { strc->targetDistSq = -1; }

bool32 PartnerAi_HasEnemyTarget(PartnerAiController *strc)
{
    if (strc->targetDistSq == -1) {
        return 0;
    }

    return 1;
}

u16 PartnerAi_ReadBufferedInput(PartnerAiController *strc) { return strc->keyHistory[strc->keyHistoryHead]; }

u16 PartnerAi_GetNewInput(PartnerAiController *strc) { return strc->pressedKeys; }

void PartnerAi_OverwriteInput(PartnerAiController *strc, u16 input)
{
    strc->pressedKeys = input & ~strc->keyHistory[strc->keyHistoryHead];
    strc->keyHistory[strc->keyHistoryHead] = input;
}

// TODO: Match this mess without gotos!
u32 PartnerAi_ShouldPause(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    s32 leaderAnim;
    s32 rand;
    u32 result;
    u32 chance;

    leaderAnim = p->identityBits.animState;
    if (leaderAnim == PAS_LOOK_UP) {
        goto set100;
    }

    if (leaderAnim == PAS_IDLE) {
        goto setF00;
    }

    if (leaderAnim != PAS_LOOK_DOWN) {
        goto set20;
    }

set100:
    chance = 0x100;
    goto skip;

set20:
    asm("");
    chance = 0x20;

    if (leaderAnim != PAS_IDLE_WAIT) {
        goto skip;
    }

    if (chance == 0xF00) {
    set800:
        chance = 0x800;
        asm("");
        goto skip;
    }

setF00:
    chance = 0xF00;
    asm("");
skip:

    rand = LCG_NEXT_U32();
    result = 0;
    if (chance > (u32)((u32)(rand << 8) >> 0x10)) {
        result = 1;
    }
    return result;
}

u32 PartnerAi_ShouldStepTowardDestination(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    s32 randValue;
    s32 absDx;
    u32 result;
    u32 chance;

    if ((strc->actionId == 3) || (partner->moveState & MOVE_FLAG_IN_AIR)) {
        return 0U;
    }
    absDx = strc->qGoalDX;
    if (absDx < 0) {
        absDx = 0 - absDx;
    }
    if (absDx > 0x1800) {
        chance = 0x8000;
    } else {
        chance = 0x100;
    }
    randValue = (gRngState * 0x196225) + 0x3C6EF35F;
    gRngState = randValue;
    result = 0;
    if (chance > (u32)((u32)(randValue << 8) >> 0x10)) {
        result = 1;
    }
    return result;
}

// TODO: Match this mess without gotos!
u32 PartnerAi_ShouldLookUp(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    s16 leaderAnim;
    s32 randValue;
    u32 result;
    u32 chance;

#ifndef NON_MATCHING
    leaderAnim = p->identityBits.animState;
    if (leaderAnim != PAS_LOOK_UP) {
        asm("");
        goto check_6;
    } else {
        chance = 0x1000;
        goto skip;
    }
check_6:
    if (leaderAnim == PAS_IDLE_WAIT) {
        chance = 0x10;
        asm("");
        goto skip;
    } else {
        chance = 0x20;
    }
skip:
#else
    leaderAnim = p->identityBits.animState;
    switch (leaderAnim) {
        case PAS_LOOK_UP: {
            chance = 0x1000;
        } break;

        case PAS_IDLE_WAIT: {
            chance = 0x10;
        } break;

        default: {
            chance = 0x20;
        } break;
    }
#endif

    randValue = LCG_NEXT_U32();
    result = 0;
    if (chance > (u32)((u32)(randValue << 8) >> 0x10)) {
        result = 1;
    }
    return result;
}

bool32 PartnerAi_ShouldLookDown(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    s16 anim0 = p->identityBits.animState;
    u32 chance;
    s32 randValue;

#ifndef NON_MATCHING
    if (anim0 == PAS_LOOK_UP) {
        chance = 0x20;
    } else if (anim0 == PAS_IDLE) {
        chance = 0x20;
    } else if (anim0 == PAS_LOOK_DOWN) {
        chance = 0x1000;
        asm("");
    } else {
        chance = (anim0 == PAS_IDLE_WAIT) ? 0x10 : 0x20;
    }
#else
    // TODO: Fake-match
    switch (anim0) {
        case PAS_IDLE:
        case PAS_LOOK_UP:
        default:
            chance = 0x20;
            break;

        case PAS_LOOK_DOWN:
            chance = 0x1000;
            break;

        case PAS_IDLE_WAIT:
            chance = 0x10;
            break;
    }
#endif

    randValue = LCG_NEXT_U32();
    return (chance > (u32)((u32)(randValue << 8) >> 0x10)) ? 1 : 0;
}

/* ----- */

bool32 PartnerAi_ShouldSteerInAir(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    if ((strc->actionId != 8) && (partner->moveState & MOVE_FLAG_IN_AIR)) {
        return TRUE;
    }
    return FALSE;
}

bool32 PartnerAi_ShouldCreamAirJump(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    s16 speedY;
    u32 result;
    u32 chance;

    if (strc->actionId != 10) {
        if (MOVE_FLAG_IN_AIR & partner->moveState) {
            if (!(partner->moveState & MOVE_FLAG_UNDERWATER)) {
                u32 airJumpBits = (partner->teamAbilities & 0x180);

                if (((partner->identityBits.character) == CHARACTER_CREAM) && (airJumpBits == 0x80) && (strc->qGoalDY < -Q(8))) {
                    speedY = partner->qSpeedAirY;
                    if (speedY > -0xA8) {
                        u32 rand;
                        chance = 0x200;
                        if (speedY < 0xA8) {
                            chance = 0x2000;
                        }

                        rand = LCG_NEXT_U32();
                        result = 0;
                        rand = (rand << 8) >> 16;

                        if (chance > rand) {
                            result = TRUE;
                        }

                        return result;
                    }
                }
            }
        }
    }

    return FALSE;
}

bool32 PartnerAi_ShouldAmyAirBoost(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    s16 speedY;
    u32 result;
    u32 chance;

    if (strc->actionId != 0xB) {
        if (MOVE_FLAG_IN_AIR & partner->moveState) {
            if (!(partner->moveState & MOVE_FLAG_UNDERWATER)) {
                u32 airAttackBits = (partner->teamAbilities & 0xC000);

                if (((partner->identityBits.character) == 4) && (airAttackBits == 0x4000) && (strc->qGoalDY < -Q(8))) {
                    speedY = partner->qSpeedAirY;
                    if (speedY > -0xA8) {
                        u32 rand;
                        chance = 0x200;
                        if (speedY < 0xA8) {
                            chance = 0x2000;
                        }

                        rand = LCG_NEXT_U32();
                        result = 0;
                        rand = (rand << 8) >> 16;

                        if (chance > rand) {
                            result = TRUE;
                        }

                        return result;
                    }
                }
            }
        }
    }

    return FALSE;
}

u16 PartnerAi_InputRepeatLast(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p) { return strc->keyHistory[strc->keyHistoryHead]; }

u16 PartnerAi_InputStartPause(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    strc->phaseFramesLeft = (((u32)LCG_NEXT_U32() >> 8) & 0x1F) + 6;
    strc->inputFn = PartnerAi_InputRepeatUntilTimeout;
    return 0U;
}

u16 PartnerAi_InputStepTowardDestination(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    s32 unusedRand;
    u16 dpadKeys;

    dpadKeys = 0;
    if (strc->qGoalX > partner->qWorldX) {
        dpadKeys = 0x10;
    } else if (strc->qGoalX < partner->qWorldX) {
        dpadKeys = 0x20;
    }
    strc->actionId = 0;
    strc->inputFn = kPartnerAiActions[0].getInput;
    strc->actionFramesLeft = (((u32)LCG_NEXT_U32() >> 8) & 0x1F) + 0x3C;
    return dpadKeys;
}

u16 PartnerAi_InputJumpWhenGrounded(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    u16 input = strc->keyHistory[strc->keyHistoryHead];

    if (partner->moveState & MOVE_FLAG_IN_AIR) {
        return input;
    }

    strc->inputFn = PartnerAi_InputJumpPress;
    return PartnerAi_InputJumpPress(strc, partner, p);
}

u16 PartnerAi_InputLookUp(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    s32 unusedRand;

    strc->inputFn = PartnerAi_InputRepeatUntilTimeout;
    strc->phaseFramesLeft = (((u32)LCG_NEXT_U32() >> 8) & 0x3F) + 0x20;
    return 0x40U;
}

u16 PartnerAi_InputLookDown(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    s32 unusedRand;

    strc->inputFn = PartnerAi_InputRepeatUntilTimeout;
    strc->phaseFramesLeft = (((u32)LCG_NEXT_U32() >> 8) & 0x3F) + 0x20;
    return 0x80U;
}

u16 PartnerAi_InputTapDown(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    s32 randValue;

    strc->actionId = 0;
    strc->inputFn = kPartnerAiActions[0].getInput;
    randValue = (gRngState * 0x196225) + 0x3C6EF35F;
    gRngState = randValue;
    strc->actionFramesLeft = (((u32)randValue >> 8) & 0x1F) + 0x3C;
    return 0x80U;
}

u16 PartnerAi_InputSpindashCrouch(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    s32 randValue;

    if (partner->qSpeedGround == 0) {
        strc->inputFn = PartnerAi_InputSpindashCharge;
        randValue = (gRngState * 0x196225) + 0x3C6EF35F;
        gRngState = randValue;
        strc->phaseFramesLeft = (randValue & 0x3F) + 0x10;
    }
    return 0x80U;
}

u16 PartnerAi_InputJumpPress(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    u16 result = strc->keyHistory[strc->keyHistoryHead];

    if ((result & ~(DPAD_SIDEWAYS)) == 0) {
        result &= DPAD_SIDEWAYS;
        result |= gStageData.padLayout.keyJump;
        strc->inputFn = PartnerAi_InputJumpHold;
        strc->phaseFramesLeft = 4;

    } else {
        result &= DPAD_SIDEWAYS;
    }

    return result;
}

u16 PartnerAi_InputCreamAirJumpStart(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    u16 result = strc->keyHistory[strc->keyHistoryHead];
    result &= ~gStageData.padLayout.keyJump;
    strc->inputFn = PartnerAi_InputCreamAirJump;
    return result;
}

u16 PartnerAi_InputAmyAirBoostStart(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    u16 input = strc->keyHistory[strc->keyHistoryHead];
    if (!(input & gStageData.padLayout.attack)) {
        input = input | gStageData.padLayout.attack;
        strc->inputFn = PartnerAi_InputAmyAirBoost;
    } else {
        input = input & ~gStageData.padLayout.attack;
    }
    return input;
}

u16 PartnerAi_InputKnucklesGlideStart(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    u16 input = strc->keyHistory[strc->keyHistoryHead];

    if (input & gStageData.padLayout.keyJump) {
        input &= ~gStageData.padLayout.keyJump;
    } else {
        input |= gStageData.padLayout.keyJump;
        strc->inputFn = PartnerAi_InputKnucklesGlide;
        input &= ~DPAD_SIDEWAYS;

        if (strc->qGoalDX > +Q(2)) {
            input |= DPAD_RIGHT;
        }
        if (strc->qGoalDX < -Q(2)) {
            input |= DPAD_LEFT;
        }
    }

    return input;
}

u16 PartnerAi_InputGroundAttackEnd(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    u16 result = strc->keyHistory[strc->keyHistoryHead];

    result &= ~gStageData.padLayout.attack;

    strc->actionId = 0;
    strc->inputFn = kPartnerAiActions[0].getInput;
    strc->actionFramesLeft = (((u32)LCG_NEXT_U32() >> 8) & 0x1F) + 60;
    return result;
}

u16 PartnerAi_InputAirAttackStart(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    u16 resultKeys;
    u32 heldKeys;

    heldKeys = strc->keyHistory[strc->keyHistoryHead];
    if (!(heldKeys & gStageData.padLayout.attack)) {
        resultKeys = heldKeys | gStageData.padLayout.attack;
        strc->inputFn = PartnerAi_InputAirAttack;
    } else {
        resultKeys = heldKeys & ~gStageData.padLayout.attack;
    }
    return resultKeys;
}

// TODO: This is supposed to return a u16
u32 PartnerAi_InputDownAttackStart(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    u16 attackBtn;
    s32 clearMask;
    u32 keys;

    keys = strc->keyHistory[strc->keyHistoryHead];
    attackBtn = gStageData.padLayout.attack;
    clearMask = attackBtn | (DPAD_ANY & ~DPAD_DOWN);
    if ((keys & clearMask) || !(DPAD_DOWN & keys)) {
        keys = (u16)((keys & ~clearMask) | DPAD_DOWN);
    } else {
        keys = keys | gStageData.padLayout.attack;
        strc->inputFn = PartnerAi_InputDownAttack;
    }
    return keys;
}

// TODO: This is supposed to return a u16
u32 PartnerAi_InputSonicTrickUpStart(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    u16 attackBtn;
    s32 clearMask;
    u32 input;

    input = strc->keyHistory[strc->keyHistoryHead];
    attackBtn = gStageData.padLayout.attack;
    clearMask = attackBtn | (DPAD_ANY & ~DPAD_UP);
    if ((input & clearMask) || !(DPAD_UP & input)) {
        input = (u16)((input & ~clearMask) | DPAD_UP);
    } else {
        input = input | gStageData.padLayout.attack;
        strc->inputFn = PartnerAi_InputSonicTrickUp;
    }
    return input;
}

u16 PartnerAi_InputRepeatUntilTimeout(PartnerAiController *strc, PlayerActor *partner, PlayerActor *p)
{
    u16 result = strc->keyHistory[strc->keyHistoryHead];

    if (strc->phaseFramesLeft-- <= 0) {
        strc->actionId = 0;
        strc->inputFn = kPartnerAiActions[0].getInput;
        strc->actionFramesLeft = (((u32)LCG_NEXT_U32() >> 8) & 0x1F) + 60;
    }
    return result;
}

void PartnerAi_PushTrailPoint(PartnerAiTrail *trail, PlayerActor *p)
{
    PartnerAiTrailPoint *point;

    point = &trail->points[trail->nextIndex];
    point->qWorldX = p->qWorldX;
    point->qWorldY = p->qWorldY;
    point->qSpeedAirX = p->qSpeedAirX;
    point->qSpeedAirY = p->qSpeedAirY;
    point->qSpeedGround = p->qSpeedGround;
    point->groundAngle = p->rotation;
    point->layer = p->layer;
    trail->nextIndex = ((u16)trail->nextIndex + 1) % ARRAY_COUNT(trail->points);
}

s32 PartnerAi_WarpToTrail(PlayerActor *partner, PlayerActor *player, PartnerAiTrail *strc164, s32 requiredDx, s32 requiredDy)
{
    PartnerAiTrailPoint *point;
    s32 index;
    s32 max;
    s32 qDX;
    s32 qDY;

    max = (strc164->nextIndex + 1) % ARRAY_COUNT(strc164->points);
    if (!(partner->moveState & (MOVE_FLAG_KEEP_CAMERA_ON_DEATH | MOVE_FLAG_OBJECT_CONTROLLED | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING))) {
        index = strc164->nextIndex;
        while (index != max) {
            point = &strc164->points[index];
            if ((s8)point->layer != -1) {
                qDX = player->qWorldX - point->qWorldX;
                qDY = player->qWorldY - point->qWorldY;

                // NOTE: Unsure about the use of DISPLAY_WIDTH / DISPLAY_HEIGHT!
                if ((ABS(qDX) >= Q(2 * DISPLAY_WIDTH)) || (ABS(qDY) >= Q(2 * DISPLAY_HEIGHT))) {
                    if (((requiredDx == 0) || !((qDX ^ requiredDx) & 0x80000000)) && ((requiredDy == 0) || !((qDY ^ requiredDy) & 0x80000000))) {
                        partner->qWorldX = point->qWorldX;
                        partner->qWorldY = point->qWorldY;
                        partner->qSpeedAirX = point->qSpeedAirX;
                        partner->qSpeedAirY = point->qSpeedAirY;
                        partner->qSpeedGround = point->qSpeedGround;
                        partner->rotation = point->groundAngle;
                        partner->layer = point->layer;
                        return TRUE;
                    }
                }
            }

            index = (index - 1) % ARRAY_COUNT(strc164->points);
        }
    }

    return FALSE;
}

// Clears the array
void PartnerAi_ResetTrail(PartnerAiTrail *strc)
{
    s32 i;

    for (i = 0; i < (s32)ARRAY_COUNT(strc->points); i++) {
        strc->points[i].layer |= -1;
    };
    strc->nextIndex = 0;
}

void PartnerAi_TeardownTrail(PartnerAiTrail *strc164) { }

void PartnerAi_RecordTrail(PartnerAiTrail *strc, PlayerActor *player)
{
    if (!(player->moveState & (MOVE_FLAG_KEEP_CAMERA_ON_DEATH | MOVE_FLAG_OBJECT_CONTROLLED | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_IN_AIR))
        && !PartnerAi_IsNearTrailPoint(strc, player)) {
        PartnerAi_PushTrailPoint(strc, player);
    }
}

bool32 PartnerAi_IsNearTrailPoint(PartnerAiTrail *strc, PlayerActor *player)
{
    s32 i, maxIndex;
    s32 qDx, qDy;
    PartnerAiTrailPoint *point;

    maxIndex = (strc->nextIndex + 1) % ARRAY_COUNT(strc->points);
    i = strc->nextIndex;
    while (i != maxIndex) {
        point = &strc->points[i];

        if ((s8)point->layer != -1) {
            qDx = player->qWorldX - point->qWorldX;
            qDy = player->qWorldY - point->qWorldY;

            if (ABS(qDx) < Q(60) && ABS(qDy) < Q(40) && (point->layer == player->layer)) {
                return TRUE;
            }
        }

        i = (i - 1) % ARRAY_COUNT(strc->points);
    }

    return FALSE;
}
