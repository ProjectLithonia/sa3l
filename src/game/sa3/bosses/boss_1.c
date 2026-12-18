#include "global.h"
#include "core.h"
#include "trig.h"
#include "malloc_vram.h"
#include "lib/m4a/m4a.h"
#include "mp_link_sync.h"
#include "game/game.h"
#include "game/bosses.h"
#include "game/save.h"
#include "game/sa3/bosses/gemerl.h"
#include "game/sa3/bosses/eggman_escape.h"
#include "game/sa3/stage/stage.h"
#include "game/shared/stage/music_manager.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/shared/stage/screen_shake.h"
#include "constants/animations.h"
#include "constants/move_states.h"
#include "constants/songs.h"

#define HTANK_REACH_RAMP_START_X 1696
#define HTANK_REACH_RAMP_END_X 1760

#define HTANK_STEP_INIT 0
#define HTANK_STEP_CHECK_PHASE 10
#define HTANK_STEP_AWAIT_REGROUP 11
#define HTANK_STEP_AWAIT_PLAYERS_IN_ARENA 19
#define HTANK_STEP_MUSIC_BEAT 20
#define HTANK_STEP_POD_BLINK_END 30
#define HTANK_STEP_PRE_EXTEND_WAIT 40
#define HTANK_STEP_ARM_EXTEND 50
#define HTANK_STEP_EXTENDED_HOLD 60
#define HTANK_STEP_ENTER_FIGHT 90
#define HTANK_STEP_PICK_ATTACK 100
#define HTANK_STEP_SWING_ARM 110
#define HTANK_STEP_DEFEAT_BURST_B 111
#define HTANK_STEP_DEFEAT_BURST_C 112
#define HTANK_STEP_HAMMER_DROP 120
#define HTANK_STEP_SLAM_IMPACT 200
#define HTANK_STEP_SLAM_RECOVER_WAIT 210
#define HTANK_STEP_ARM_RAISE_BACK 300
#define HTANK_STEP_FLIP_SIDE 310
#define HTANK_STEP_ARM_RETRACT 320
#define HTANK_STEP_PLATE_CRUSH_DROP 500
#define HTANK_STEP_PLATE_CRUSH_HOLD 510
#define HTANK_STEP_PLATE_CRUSH_RAISE 520
#define HTANK_STEP_DEFEAT_END_WAIT 1000
#define HTANK_STEP_DEFEAT_DONE 1010

#define HTANK_WAIT_NONE   0
#define HTANK_WAIT_MUSIC_BEAT   60
#define HTANK_WAIT_POD_BLINK   60
#define HTANK_WAIT_PRE_EXTEND   60
#define HTANK_WAIT_EXTENDED_HOLD   60
#define HTANK_WAIT_BETWEEN_ATTACKS 60
#define HTANK_WAIT_FIRST_ATTACK 1
#define HTANK_WAIT_DEFEAT_FALL   180
#define HTANK_WAIT_DEFEAT_PAUSE   20
#define HTANK_WAIT_SLAM_RECOVER 120
#define HTANK_WAIT_DEFEAT_FLASH 10
#define HTANK_WAIT_DEFEAT_END   10
#define HTANK_WAIT_PLATE_HOLD   120

typedef struct {
    /* 0x000 */ s32 qWorldX;
    /* 0x004 */ s32 qWorldY;
    /* 0x008 */ u8 *bossPhase;
    /* 0x00C */ u8 lives;
    /* 0x00D */ s8 invincibilityTimer;
    /* 0x00E */ u8 swingDirection;
    /* 0x00F */ u8 playerOnGroundPlate;
    /* 0x010 */ u8 jointMode;
    /* 0x011 */ u8 plateAnimIndex;
    /* 0x012 */ u8 plateCrushActive;
    /* 0x013 */ u8 explosionCycle;
    /* 0x014 */ s16 hitboxCenters[5][2];
    /* 0x028 */ u8 *tilePoolDebris;
    /* 0x02C */ u16 state;
    /* 0x02E */ s16 waitFrames;
    /* 0x030 */ u16 swingPhase;
    /* 0x032 */ u16 frameCounter;
    /* 0x034 */ s32 qArmAngle;
    /* 0x034 */ s32 qArmAngularSpeed;
    /* 0x03C */ s32 qArmReach;
    /* 0x040 */ s32 qTargetExpansion;
    /* 0x044 */ s32 qExpansionSpeed;
    /* 0x048 */ u8 *tilePoolCockpit;
    /* 0x04C */ u8 *tilePoolBasePlate;
    /* 0x050 */ PlayerActor *player;
    /* 0x054 */ PlayerActor *partner;
    /* 0x058 */ s32 qCockpitX;
    /* 0x05C */ s32 qCockpitY;
    /* 0x060 */ s32 qFallSpeedX;
    /* 0x064 */ s32 qFallSpeedY;
    /* 0x068 */ PointS32 qJointPos[7];
    /* 0x0A0 */ u8 padA0[0x8];
    /* 0x0A8 */ PointS32 qJointVel[7];
    /* 0x0E0 */ u8 padE0[0x8];
    /* 0x0E8 */ s32 qPlateX;
    /* 0x0EC */ s32 qPlateY;
    /* 0x0F0 */ SpriteInstanceHb5 sprPilotPod;
    /* 0x138 */ SpriteInstance sprBasePlate;
    /* 0x160 */ SpriteInstance sprMalletHead;
    /* 0x188 */ SpriteInstance sprArmJoint;
    /* 0x1B0 */ SpriteAffineParams tf;
} Boss1HammerTank; /* 0x1BC */

void Boss1_InitCockpitSprite(Boss1HammerTank *boss);
static void Boss1_InitGroundPlateSprite(Boss1HammerTank *boss);
void Boss1_UpdateGroundPlate(Boss1HammerTank *boss);
static void Boss1_InitHammerHeadSprite(Boss1HammerTank *boss);
void sub_8069360(Boss1HammerTank *boss);
void Boss1_UpdateAttackState(Boss1HammerTank *boss);
void sub_8069818(Boss1HammerTank *boss);
void Boss1_TakeHit(Boss1HammerTank *boss);
void Boss1_BeginDefeat(Boss1HammerTank *boss);
void Boss1_EmptyHook(Boss1HammerTank *boss);
void Boss1_TaskIntro(void);
void Boss1_TaskDefeated(void);
void Boss1_TaskAwaitHostDefeat(void);
void Boss1_OnDestroy(struct TaskNode *t);
void Boss1_RenderArm(Boss1HammerTank *boss);
void Boss1_RenderGroundPlate(Boss1HammerTank *boss);
void Boss1_RenderHammerHead(Boss1HammerTank *boss);
u8 Boss1_CollidePlayerWithCockpit(PlayerActor *);
void Player_OfferEnemyTarget(s32, s32);
bool32 BossCommon_IsCheeseColliding(SpriteInstance *);

extern void Player_ReboundFromEnemyHit(PlayerActor *);
extern void BossCommon_ReleasePlayers(void);
extern void EggmanEscape_Create(s32 *, NoArgCallback);

extern u16 kBoss1GroundPlateAnims[9][2];

void Boss1_TaskDefeatedRelease(); /* extern */
void Boss1_TaskFight(); /* extern */
void BossCommon_RecallPartner(); /* extern */
void BossCommon_PlayEggmanHitVoice(); /* extern */
void BossCommon_ResetCoopSync(); /* extern */
void BgLayer_QueueSprite(void *); /* extern */
void Boss1_TaskDefeated(); /* static */

void Boss1_RenderArm(Boss1HammerTank *boss);
void Boss1_UpdateAttackState(Boss1HammerTank *boss);
void Boss1_UpdateDefeatSequence(Boss1HammerTank *boss);

// Init Boss 1
TaskNode *Boss1_Create(u8 *phasePtr, s32 worldX, s32 worldY)
{
    TaskNode *t;
    s32 unusedS32;
    s8 unusedS8A;
    s8 unusedS8B;
    s8 unusedS8C;
    u8 hitboxIndex;
    Boss1HammerTank *boss;

    t = Tasks_Spawn(Boss1_TaskIntro, sizeof(Boss1HammerTank), 0x2100U, 0U, Boss1_OnDestroy);
    gStageData.bossTask = t;
    boss = TASK_PAYLOAD(t);
    boss->qWorldX = Q(worldX);
    boss->qWorldY = Q(worldY);

    if (gStageData.difficulty == DIFFICULTY_LEVEL_STANDARD) {
        boss->lives = 8;
    } else {
        boss->lives = 6;
    }

    boss->bossPhase = phasePtr;
    boss->invincibilityTimer = 0;
    boss->frameCounter = 0;
    boss->playerOnGroundPlate = 0;
    boss->state = HTANK_STEP_INIT;
    boss->waitFrames = HTANK_WAIT_NONE;
    boss->jointMode = 0;
    boss->plateAnimIndex = 0;
    boss->plateCrushActive = 0;
    boss->player = &gPlayers[PLAYER_SLOT_A];
    boss->partner = &gPlayers[PLAYER_SLOT_B];
    boss->tilePoolCockpit = NULL;
    boss->tilePoolBasePlate = NULL;
    boss->tilePoolDebris = VramHeap_Acquire(158);

    Boss1_InitCockpitSprite(boss);
    Boss1_InitGroundPlateSprite(boss);
    Boss1_InitHammerHeadSprite(boss);

    for (hitboxIndex = 0; hitboxIndex < ARRAY_COUNT(boss->hitboxCenters); hitboxIndex++) {
        HitboxSlot *hb = &boss->sprPilotPod.hitboxSlots[hitboxIndex];
        boss->hitboxCenters[hitboxIndex][0] = hb->bounds.xMin - ((hb->bounds.xMin - hb->bounds.xMax) >> 1);
        boss->hitboxCenters[hitboxIndex][1] = hb->bounds.yMin - ((hb->bounds.yMin - hb->bounds.yMax) >> 1);
    }

    BossCommon_SeedCoopRandom();

    return t;
}

void Boss1_TaskFight(void)
{
    u8 hitCount;
    Boss1HammerTank *boss = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = (SpriteInstance *)&boss->sprPilotPod;

    boss->frameCounter++;
    Boss1_UpdateAttackState(boss);
    Boss1_UpdateGroundPlate(boss);
    Boss1_EmptyHook(boss);
    hitCount = Boss1_CollidePlayerWithCockpit(boss->player);
    hitCount += Boss1_CollidePlayerWithCockpit(boss->partner);

    if (boss->invincibilityTimer != 0) {
        if (--boss->invincibilityTimer == 0) {
            s->animId = ANIMATION_BOSS_1_COCKPIT;
            s->variant = 0;
        }
    }

    if (hitCount != 0) {
        Boss1_TakeHit(boss);
    }

    if (boss->lives == 0) {
        if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
            if (gStageData.playerIndex != 0) {
                gRunningTask->entryFn = Boss1_TaskAwaitHostDefeat;
            } else {
                MpSync_QueueBossEvent(1, 0);
                Boss1_BeginDefeat(boss);
                gRunningTask->entryFn = Boss1_TaskDefeated;
            }
        } else {
            Boss1_BeginDefeat(boss);
            gRunningTask->entryFn = Boss1_TaskDefeated;
        }
    }

    Boss1_RenderArm(boss);
    Boss1_RenderGroundPlate(boss);
    Boss1_RenderHammerHead(boss);
}

void Boss1_TaskDefeatedRelease(void)
{
    s32 walkTarget[4];
    Boss1HammerTank *boss = TASK_PAYLOAD(gRunningTask);
    PlayerActor *p = boss->player;

    switch (boss->frameCounter) {
        case 0: {
            if (boss->tilePoolCockpit) {
                VramHeap_Release(boss->tilePoolCockpit);
                boss->tilePoolCockpit = NULL;
            }

            if (boss->tilePoolBasePlate) {
                VramHeap_Release(boss->tilePoolBasePlate);
                boss->tilePoolBasePlate = NULL;
            }

            walkTarget[0] = I(boss->qCockpitX);
            walkTarget[1] = I(boss->qCockpitY);
            walkTarget[2] = (boss->plateAnimIndex * 8) + 0x6A0;
            walkTarget[3] = I(boss->qPlateY) - 12;
            EggmanEscape_Create(walkTarget, BossCommon_ReleasePlayers);
            boss->frameCounter = 1;
        } break;

        case 1: {
            if (!(p->moveState & MOVE_FLAG_IGNORE_INPUT)) {
                *boss->bossPhase = 0;
                boss->frameCounter = 100;
            }
        } break;
    }
}

bool32 Boss1_CollidePlayerWithGroundPlate(PlayerActor *p)
{
    bool32 result = FALSE;
    u32 coll;
    Boss1HammerTank *boss = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &boss->sprBasePlate;

    if (EntitiesManager_IsPlayerIntangible(p) == 0) {
        coll = Player_CollideSolidSprite(s, I(boss->qPlateX), I(boss->qPlateY), p, 0);
        if (0x10000 & coll) {
            p->qWorldY += Q_8_8(coll);
            result = TRUE;
        }
        if (0xC0000 & coll) {
            if (0x80000 & coll) {
                if (DPAD_RIGHT & p->heldKeys) {
                    p->qWorldX += Q(1);
                    p->moveState |= MOVE_FLAG_PUSHING;
                }
            } else {
                if (DPAD_LEFT & p->heldKeys) {
                    p->qWorldX -= Q(1);
                    p->moveState |= MOVE_FLAG_PUSHING;
                }
            }

            p->qWorldX += Q((s32)(coll << 0x10) >> 0x18);
            p->qSpeedGround = 0;
            p->qSpeedAirX = 0;
        }
    }

    if (p->moveState & MOVE_FLAG_ON_ENTITY) {
        result = TRUE;
    }

    return result;
}

u8 Boss1_CollidePlayerWithCockpit(PlayerActor *inPlayer)
{
    u8 hitboxIndex;
    u8 result = 0;
    s32 tookDamage = 0;
    s8 playerHitbox[4] = { -inPlayer->spriteOffsetX, -9, //
                  +inPlayer->spriteOffsetX, +9 };
    u16 angle;
    s32 upperAngle;
    s32 lowerAngle;
    s32 inFrontArc;
    s16 contactAngle;
    s16 armAngle;
    s32 screenX;
    s32 screenY;
    u8 chara;

    s32 sinVal;
    s32 cosVal;
    s16 *unusedPtrA;
    s16 *unusedPtrB;
    Boss1HammerTank *boss = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *sprCockpit = (SpriteInstance *)&boss->sprPilotPod;
    if (EntitiesManager_IsPlayerOutOfLocalPlay(inPlayer) != 0) {
        return 0U;
    }
    Player_OfferEnemyTarget(boss->qCockpitX, boss->qCockpitY);
    chara = gPlayers[gStageData.playerIndex].identityBits.character;
    if (((chara == CHARACTER_CREAM) || (gPlayers[gPlayers[gStageData.playerIndex].identityBits.partnerIndex].identityBits.character == CHARACTER_CREAM))
        && (BossCommon_IsCheeseColliding((SpriteInstance *)sprCockpit) == 1)) {
        result = 1;
    }

    sprCockpit->hitboxSlots[0].bounds.yMax = 20;

    if (DBOX_OVERLAP((I(inPlayer->qWorldX) - gCameraState.x), (I(inPlayer->qWorldY) - gCameraState.y), (*(HitRect8 *)&playerHitbox), sprCockpit->x, sprCockpit->y,
                     sprCockpit->hitboxSlots[0].bounds)) {
        s32 unkX, unkY;
        unkX = I(inPlayer->qWorldX);
        unkX -= I(boss->qCockpitX);
        unkY = I(inPlayer->qWorldY);
        unkY -= I(boss->qCockpitY);
        contactAngle = Sprite_CalcVectorAngle(unkY, unkX);
        armAngle = (boss->qArmAngle >> 8);
        inFrontArc = 0;
        lowerAngle = armAngle - 0x100;
        if (lowerAngle < 0) {
            if (armAngle <= contactAngle) {
                armAngle = 0x3FF & lowerAngle;
                if (armAngle < contactAngle) {
                    inFrontArc = 1;
                }
            } else {
                inFrontArc = 1;
            }
        } else {
            if ((lowerAngle < contactAngle) && (armAngle > contactAngle)) {
                inFrontArc = 1;
            }
        }
        upperAngle = (armAngle + 0x100);
        if (upperAngle > 0x3FF) {
            if (armAngle >= contactAngle) {
                if ((upperAngle & 0x3FF) > contactAngle) {
                    inFrontArc = 1;
                }
            } else {
                inFrontArc = 1;
            }
        } else if ((upperAngle > contactAngle) && (armAngle < (contactAngle))) {
            inFrontArc = 1;
        }

        if (inFrontArc) {
            if (!(inPlayer->moveState & MOVE_FLAG_DEAD)) {
                if (HITBOX_SLOT_IN_USE(inPlayer->bodyDraw->s.hitboxSlots[1])) {
                    if (boss->invincibilityTimer == 0) {
                        Player_ReboundFromEnemyHit(inPlayer);
                    }
                    result = 1;
                } else {
                    Player_TakeDamage(inPlayer);
                    tookDamage = 1;
                }
            }
        } else {
            Player_TakeDamage(inPlayer);
            tookDamage = 1;
        }
    }

    if ((tookDamage == 0) && (result == 0) && !(inPlayer->moveState & MOVE_FLAG_DEAD)) {
        if (HITBOX_SLOT_IN_USE(inPlayer->bodyDraw->s.hitboxSlots[1])) {
            if (DBOX_OVERLAP(I(inPlayer->qWorldX), I(inPlayer->qWorldY), inPlayer->bodyDraw->s.hitboxSlots[1].bounds, I(boss->qCockpitX),
                             I(boss->qCockpitY), sprCockpit->hitboxSlots[0].bounds)) {
                if (boss->invincibilityTimer == 0) {
                    Player_ReboundFromEnemyHit(inPlayer);
                }
                result = 1;
            }
        }
    }

    sprCockpit->hitboxSlots[0].bounds.yMax = 0;
    angle = boss->qArmAngle >> 8;
    angle = (angle + 0x100) & 0x3FF;
    sinVal = SIN(angle);
    cosVal = COS(angle);

    for (hitboxIndex = 1; hitboxIndex < 5; hitboxIndex++) {
        s32 rotatedX = (cosVal * boss->hitboxCenters[hitboxIndex][0]);
        s32 rotatedY = (sinVal * boss->hitboxCenters[hitboxIndex][0]);
        rotatedX -= (sinVal * boss->hitboxCenters[hitboxIndex][1]);
        rotatedY += (cosVal * boss->hitboxCenters[hitboxIndex][1]);
        rotatedX >>= 14;
        rotatedY >>= 14;

        if (DBOX_OVERLAP((I(inPlayer->qWorldX) - gCameraState.x), (I(inPlayer->qWorldY) - gCameraState.y), (*(HitRect8 *)&playerHitbox),
                         sprCockpit->x + rotatedX - boss->hitboxCenters[hitboxIndex][0], sprCockpit->y + rotatedY - boss->hitboxCenters[hitboxIndex][1], sprCockpit->hitboxSlots[hitboxIndex].bounds)) {
            Player_TakeDamage(inPlayer);
        }
    }

    return (u8)result;
}

static void Boss1_InitGroundPlateSprite(Boss1HammerTank *boss)
{
    SpriteInstance *s = &boss->sprBasePlate;

    boss->qPlateX = boss->qWorldX;
    boss->qPlateY = boss->qWorldY + Q(8);

    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_BOSS_1_GROUND_PLATE);
    s->animId = ANIMATION_BOSS_1_GROUND_PLATE;
    s->variant = 0;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(20);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0x1000;
    s->x = I(boss->qPlateX) - gCameraState.x;
    s->y = I(boss->qPlateY) - gCameraState.y;
    SpriteAnim_Step(s);
    boss->tilePoolBasePlate = s->tiles;
}

// TODO: Fake-match
void Boss1_UpdateGroundPlate(Boss1HammerTank *boss)
{
    SpriteInstance *s = &boss->sprBasePlate;
    PlayerActor *player = boss->player;
    PlayerActor *partner;
    s32 worldX;
    u8 res;
    u8 gemerlTurnIndex;

    boss->playerOnGroundPlate = Boss1_CollidePlayerWithGroundPlate(player);
    if ((boss->qArmReach <= Q(64)) && (boss->playerOnGroundPlate != 0) && (boss->plateCrushActive != 0)) {
        Player_TakeDamage(player);
    }
    worldX = I(player->qWorldX);
    if (worldX < HTANK_REACH_RAMP_START_X) {
        gemerlTurnIndex = 0;
    } else if (worldX >= HTANK_REACH_RAMP_END_X) {
        gemerlTurnIndex = ARRAY_COUNT(kBoss1GroundPlateAnims) - 1;
    } else {
#ifndef NON_MATCHING
        register s32 dx asm("r0") = worldX - HTANK_REACH_RAMP_START_X;
        if (dx < 0) {
            dx += 7;
        }
        gemerlTurnIndex = (u8)(dx >> 3);
#else
        s32 dx = (worldX - HTANK_REACH_RAMP_START_X) / 8;
        gemerlTurnIndex = (u8)dx;
#endif
    }

    s->animId = kBoss1GroundPlateAnims[gemerlTurnIndex][0];
    s->variant = kBoss1GroundPlateAnims[gemerlTurnIndex][1];
    boss->plateAnimIndex = gemerlTurnIndex;
    partner = boss->partner;
    res = Boss1_CollidePlayerWithGroundPlate(partner);

    if ((boss->qArmReach <= Q(64)) && (res != 0) && (boss->plateCrushActive != 0)) {
        Player_TakeDamage(partner);
    }
}

// NOTE: This is drawn via background graphics on GBA
static void Boss1_InitHammerHeadSprite(Boss1HammerTank *boss)
{
    SpriteInstance *s = &boss->sprMalletHead;
    s->tiles = (u8 *)(BG_VRAM + 0x4040);
    s->animId = ANIMATION_BOSS_1_HAMMER_HEAD;
    s->variant = 0;
    s->lastVariantId = -1;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(10);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->frameFlags = 0x10000;
    s->hitboxSlots[0].index = -1;
    s->x = 64;
    s->y = 104;
    BgAnim_StepSprite(s);
    boss->swingPhase = 0;
}

void Boss1_InitCockpitSprite(Boss1HammerTank *boss)
{
    SpriteInstance *s = (SpriteInstance *)&boss->sprPilotPod;
    SpriteAffineParams *tf = &boss->tf;
    u8 *vram;

    boss->qCockpitX = boss->qWorldX;
    boss->qCockpitY = boss->qWorldY;
    vram = VramHeap_Acquire(ANIM_TILE_BUDGET(ANIMATION_BOSS_1_COCKPIT) + ANIM_TILE_BUDGET(ANIMATION_BOSS_1_JOINT));
    boss->tilePoolCockpit = vram;

    s->tiles = vram;
    s->animId = ANIMATION_BOSS_1_COCKPIT;
    s->variant = 0;
    s->oamOrderBits = 0x4C0;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0x1000;
    s->frameFlags |= 0x7F;
    s->x = I(boss->qCockpitX) - gCameraState.x;
    s->y = I(boss->qCockpitY) - gCameraState.y;
    tf->rotation = 0;
    tf->x = s->x;
    tf->y = s->y;
    tf->qScaleX = Q(1);
    tf->qScaleY = Q(1);
    SpriteAnim_Step(s);

    vram += ANIM_TILE_BUDGET(ANIMATION_BOSS_1_COCKPIT) * TILE_SIZE_4BPP;

    s = &boss->sprArmJoint;
    s->tiles = vram;
    s->animId = ANIMATION_BOSS_1_JOINT;
    s->variant = 0;
    s->oamOrderBits = 0x540;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0x1000;
    s->x = I(boss->qCockpitX) - gCameraState.x;
    s->y = I(boss->qCockpitY) - gCameraState.y;
    SpriteAnim_Step(s);

    boss->qArmAngle = 0x30000;
    boss->qArmAngularSpeed = 0;
    boss->qArmReach = Q(56);
    boss->qTargetExpansion = 0;
}

void Boss1_RenderArm(Boss1HammerTank *boss)
{
    s32 stepAngle;
    SpriteInstance *s;
    SpriteAffineParams *tf;
    s16 *unusedPtr;
    s32 segmentLength;
    s32 segAngleA, segAngleB;
    s32 cosVal, sinVal;
    s32 accumAngle;
    s32 xVal;
    s32 yVal;
    u8 i;

    s = (SpriteInstance *)&boss->sprPilotPod;
    tf = &boss->tf;
    tf->rotation = (((u32)(boss->qArmAngle << 8) >> 0x10) + 0x100) & 0x3FF;
    tf->x = s->x;
    tf->y = s->y;
    SpriteXform_Apply(s, tf);
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    s = &boss->sprArmJoint;
    switch (boss->jointMode) {
        case 0:
            stepAngle = (boss->qArmAngle - 0x30000);
            stepAngle = stepAngle / 8;
            accumAngle = (boss->qArmAngle + 0x30000) / 2;
            segmentLength = (boss->qArmReach) / 8;
            xVal = boss->qWorldX;
            yVal = boss->qWorldY;
            for (i = 0; i < 7; i++) {
                accumAngle = (accumAngle + stepAngle) & 0x3FFFF;
                segAngleA = accumAngle >> 8;
                cosVal = FIXED_MUL_2_14_DIVIDE(COS(segAngleA), segmentLength);
                sinVal = FIXED_MUL_2_14_DIVIDE(SIN(segAngleA), segmentLength);
                xVal += cosVal;
                yVal += sinVal;
                s->x = I(xVal) - gCameraState.x;
                s->y = I(yVal) - gCameraState.y;
                SpriteDraw_Emit(s);
            }
            break;
        case 10:
            stepAngle = (boss->qArmAngle - 0x30000);
            stepAngle = stepAngle / 8;
            accumAngle = (boss->qArmAngle + 0x30000) / 2;
            segmentLength = boss->qArmReach / 8;
            xVal = boss->qWorldX;
            yVal = boss->qWorldY;
            for (i = 0; i < 7; i++) {
                accumAngle = ((accumAngle + stepAngle) & 0x3FFFF);
                segAngleB = accumAngle >> 8;
                cosVal = FIXED_MUL_2_14_DIVIDE(COS(segAngleB), segmentLength);
                sinVal = FIXED_MUL_2_14_DIVIDE(SIN(segAngleB), segmentLength);
                xVal += cosVal;
                yVal += sinVal;
                boss->qJointPos[i].x = xVal;
                boss->qJointPos[i].y = yVal;
                boss->qJointVel[i].x = Q((i >> 1)) + Q(1);
                if (i & 0x1) {
                    boss->qJointVel[i].x = -boss->qJointVel[i].x;
                }
                boss->qJointVel[i].y = -Q(4);
            }

            boss->jointMode = 100;
            // through
        case 100: {
            for (i = 0; i < ARRAY_COUNT(boss->qJointPos); i++) {
                boss->qJointPos[i].x += boss->qJointVel[i].x;
                boss->qJointVel[i].y += Q(0.125);
                boss->qJointPos[i].y += boss->qJointVel[i].y;
                s->x = I(boss->qJointPos[i].x) - gCameraState.x;
                s->y = I(boss->qJointPos[i].y) - gCameraState.y;
                SpriteDraw_Emit(s);
            }
        } break;
    }
}

void Boss1_UpdateAttackState(Boss1HammerTank *boss)
{
    PlayerActor *leadPlayer;
    s16 playerIdx;
    s32 conditionMet;
    s32 xVal;
    s32 yVal;
    SpriteInstance *s = (SpriteInstance *)&boss->sprPilotPod;

    leadPlayer = boss->player;
    switch (boss->state) {
        case HTANK_STEP_INIT: {
            gDisplayControl |= DISPCNT_BG2_ON;
            DmaFill32(3, 0, BG_CHAR_ADDR_FROM_BGCNT(2), 2 * TILE_SIZE_4BPP);
            boss->state = HTANK_STEP_CHECK_PHASE;

            if (*boss->bossPhase != 3) {
                BossCommon_RecallPartner();
                break;
            } else {
                Tasks_Kill(gRunningTask);
                return;
            }
        } break;

        case HTANK_STEP_CHECK_PHASE:
            if (*boss->bossPhase != 3) {
                if (BossCommon_BeginCoopRegroup() != 0) {
                    boss->state = HTANK_STEP_AWAIT_REGROUP;
                } else {
                    boss->state = HTANK_STEP_AWAIT_PLAYERS_IN_ARENA;
                }
            } else {
                Tasks_Kill(gRunningTask);
                return;
            }
            break;

        case HTANK_STEP_AWAIT_REGROUP:
            if (*boss->bossPhase == 3) {
                Tasks_Kill(gRunningTask);
                return;
            } else if (*boss->bossPhase == 2) {
                if (BossCommon_PollCoopRegroup()) {
                    boss->state = HTANK_STEP_AWAIT_PLAYERS_IN_ARENA;
                }
            }
            break;

        case HTANK_STEP_AWAIT_PLAYERS_IN_ARENA:
            if (*boss->bossPhase == 2) {
                conditionMet = 1;
                for (playerIdx = 0; playerIdx < 2; playerIdx++) {
                    PlayerActor *p = &gPlayers[playerIdx];
                    if (I(p->qWorldX) < 1553 || (I(p->qWorldX) > 1935)) {
                        conditionMet = 0;
                    }
                }

                if (conditionMet != 0) {
                    boss->waitFrames = HTANK_WAIT_MUSIC_BEAT;
                    boss->state = HTANK_STEP_MUSIC_BEAT;
                    MusManager_RequestSong(BGM_VS_BOSS);
                }
            }
            break;

        case HTANK_STEP_MUSIC_BEAT:
            if (--boss->waitFrames == 0) {
                BossCommon_ResetCoopSync();
                s->animId = ANIMATION_BOSS_1_COCKPIT;
                s->variant = 1;
                boss->waitFrames = HTANK_WAIT_POD_BLINK;
                boss->state = HTANK_STEP_POD_BLINK_END;
            }
            break;

        case HTANK_STEP_POD_BLINK_END:
            if (--boss->waitFrames == 0) {
                s->animId = ANIMATION_BOSS_1_COCKPIT;
                s->variant = 0;
                boss->waitFrames = HTANK_WAIT_PRE_EXTEND;
                boss->state = HTANK_STEP_PRE_EXTEND_WAIT;
            }
            break;

        case HTANK_STEP_PRE_EXTEND_WAIT:
            if (--boss->waitFrames == 0) {
                boss->state = HTANK_STEP_ARM_EXTEND;
            }
            break;

        case HTANK_STEP_ARM_EXTEND:
            boss->qArmReach += Q(2);
            if (boss->qArmReach >= Q(96)) {
                boss->qArmReach = Q(96);
                boss->waitFrames = HTANK_WAIT_EXTENDED_HOLD;
                boss->state = HTANK_STEP_EXTENDED_HOLD;
            }
            break;

        case HTANK_STEP_EXTENDED_HOLD:
            if (--boss->waitFrames == 0) {
                boss->state = HTANK_STEP_ENTER_FIGHT;
            }
            break;

        case HTANK_STEP_ENTER_FIGHT:
            gRunningTask->entryFn = Boss1_TaskFight;
            boss->swingDirection = 0;
            boss->swingPhase = 0;
            boss->waitFrames = HTANK_WAIT_FIRST_ATTACK;
            boss->state = HTANK_STEP_PICK_ATTACK;
            break;

        case HTANK_STEP_PICK_ATTACK:
            if (--boss->waitFrames == 0) {
                boss->plateCrushActive = 0;
                if (boss->playerOnGroundPlate != 0) {
                    boss->plateCrushActive = 1;
                    boss->swingPhase = 0;
                    boss->qExpansionSpeed = Q(4);
                    boss->state = HTANK_STEP_PLATE_CRUSH_DROP;
                } else {
                    boss->swingPhase = 0;
                    boss->state = HTANK_STEP_SWING_ARM;
                }
            }
            break;

        case HTANK_STEP_SWING_ARM:
            boss->qArmAngularSpeed = SIN((u16)boss->swingPhase) / 0x40;
            if (boss->swingDirection == 0) {
                boss->qArmAngle = (boss->qArmAngle + boss->qArmAngularSpeed) & 0x3FFFF;
            } else {
                boss->qArmAngle = (boss->qArmAngle - boss->qArmAngularSpeed) & 0x3FFFF;
            }
            boss->swingPhase += 4;
            if (boss->swingPhase > 0x01FF) {
                boss->swingPhase = 0;
                boss->qArmAngularSpeed = 0;
                boss->qExpansionSpeed = Q(0);
                boss->state = HTANK_STEP_HAMMER_DROP;
            }
            if (boss->swingPhase == 0x100) {
                conditionMet = 0;
                if (boss->swingDirection == 0) {
                    if (boss->qWorldX > leadPlayer->qWorldX) {
                        conditionMet = 1;
                    }
                } else if (boss->qWorldX < leadPlayer->qWorldX) {
                    conditionMet = 1;
                }

                if (conditionMet != 0) {
                    xVal = ABS(boss->qWorldX - leadPlayer->qWorldX);
                    if (xVal <= Q(96)) {
                        boss->qTargetExpansion = Q(96);
                    } else {
                        boss->qTargetExpansion = xVal;
                    }
                } else {
                    boss->qTargetExpansion = Q(128);
                }
            }
            break;

        case HTANK_STEP_HAMMER_DROP:
            if (boss->qArmReach != boss->qTargetExpansion) {
                boss->qExpansionSpeed += Q(0.25);
                boss->qArmReach += boss->qExpansionSpeed;
                if (boss->qArmReach >= boss->qTargetExpansion) {
                    boss->qArmReach = boss->qTargetExpansion;
                }
            }
            if (boss->swingDirection == 0) {
                boss->qArmAngularSpeed -= 0x80;
                if (boss->qArmAngularSpeed <= -0x1000) {
                    boss->qArmAngularSpeed = -0x1000;
                }
            } else {
                boss->qArmAngularSpeed += 0x80;
                if (boss->qArmAngularSpeed >= 0x1000) {
                    boss->qArmAngularSpeed = 0x1000;
                }
            }
            boss->qArmAngle = (boss->qArmAngle + boss->qArmAngularSpeed) & 0x3FFFF;
            break;

        case HTANK_STEP_SLAM_IMPACT:
            boss->waitFrames = HTANK_WAIT_SLAM_RECOVER;
            ScreenShake_Start(0x800U, 0x20U, 0U, -1U, 0x91);
            m4aSongNumStart(SFX_BOSS1_SLAM);
            boss->state = HTANK_STEP_SLAM_RECOVER_WAIT;
            break;

        case HTANK_STEP_SLAM_RECOVER_WAIT:
            if (--boss->waitFrames == 0) {
                boss->qArmAngularSpeed = 0;
                boss->qExpansionSpeed = Q(0);
                boss->state = HTANK_STEP_ARM_RAISE_BACK;
            }
            break;

        case HTANK_STEP_ARM_RAISE_BACK:
            if (boss->swingDirection == 0) {
                boss->qArmAngularSpeed += 8;
                if (boss->qArmAngularSpeed >= 0x400) {
                    boss->qArmAngularSpeed = 0x400;
                }
                boss->qArmAngle = (boss->qArmAngle + boss->qArmAngularSpeed) & 0x3FFFF;
                if (boss->qArmAngle >= 0x30000) {
                    boss->qArmAngle = 0x30000;
                    boss->state = HTANK_STEP_ARM_RETRACT;
                }
            } else {
                boss->qArmAngularSpeed -= 8;
                if (boss->qArmAngularSpeed <= -0x400) {
                    boss->qArmAngularSpeed = -0x400;
                }
                boss->qArmAngle = (boss->qArmAngle + boss->qArmAngularSpeed) & 0x3FFFF;
                if (boss->qArmAngle <= 0x30000) {
                    boss->qArmAngle = 0x30000;
                    boss->state = HTANK_STEP_ARM_RETRACT;
                }
            }
            break;
        case HTANK_STEP_ARM_RETRACT:
            boss->qArmReach -= Q(2);
            if (boss->qArmReach <= Q(96)) {
                boss->qArmReach = Q(96);
                boss->state = HTANK_STEP_FLIP_SIDE;
            }
            break;
        case HTANK_STEP_FLIP_SIDE:
            boss->swingDirection ^= 1;
            boss->swingPhase = 0;
            boss->waitFrames = HTANK_WAIT_BETWEEN_ATTACKS;
            boss->state = HTANK_STEP_PICK_ATTACK;
            break;

        case HTANK_STEP_PLATE_CRUSH_DROP:
            boss->qExpansionSpeed -= Q(0.125);
            boss->qArmReach += boss->qExpansionSpeed;
            if (boss->qArmReach <= Q(56)) {
                boss->qArmReach = Q(56);
                boss->waitFrames = HTANK_WAIT_PLATE_HOLD;
                ScreenShake_Start(0x800U, 0x20U, 0U, -1U, 0x91);
                m4aSongNumStart(SFX_BOSS1_SLAM);
                boss->state = HTANK_STEP_PLATE_CRUSH_HOLD;
            }
            break;

        case HTANK_STEP_PLATE_CRUSH_HOLD:
            if (--boss->waitFrames == 0) {
                boss->state = HTANK_STEP_PLATE_CRUSH_RAISE;
            }
            break;

        case HTANK_STEP_PLATE_CRUSH_RAISE:
            boss->qArmReach += Q(2);
            if (boss->qArmReach >= Q2P14_ENCODE(1.5)) {
                boss->qArmReach = Q2P14_ENCODE(1.5);
                boss->plateCrushActive = 0;
                boss->swingPhase = 0;
                boss->waitFrames = HTANK_WAIT_BETWEEN_ATTACKS;
                boss->state = HTANK_STEP_PICK_ATTACK;
                break;
            }
            break;
    }

    {
        u16 armAngleIndex = boss->qArmAngle >> 8;
        // TODO: From my understanding of fixed-point math,
        // xVal and yVal should be Q2.14, but apparently they are Q24.8?
        xVal = FIXED_MUL_2_14_DIVIDE(boss->qArmReach, COS(armAngleIndex));
        yVal = FIXED_MUL_2_14_DIVIDE(boss->qArmReach, SIN(armAngleIndex));
        boss->qCockpitX = boss->qWorldX + xVal;
        boss->qCockpitY = boss->qWorldY + yVal;
        s->x = I(boss->qCockpitX) - gCameraState.x;
        s->y = I(boss->qCockpitY) - gCameraState.y;

        if (boss->state == HTANK_STEP_HAMMER_DROP) {
            s32 b;
            s32 conditionMet;
            armAngleIndex = (armAngleIndex + 0x100) & 0x3FF;

            yVal = SIN(armAngleIndex);
            xVal = COS(armAngleIndex);
            if (boss->swingDirection == 0) {
                conditionMet = 2;
            } else {
                conditionMet = 4;
            }
            b = ((yVal * boss->hitboxCenters[conditionMet][0]) + (xVal * boss->hitboxCenters[conditionMet][1])) >> 6;

            yVal = boss->qCockpitY + b - (boss->hitboxCenters[conditionMet][1] << 8);
            if (yVal >= 0xAA00) {
                boss->state = HTANK_STEP_SLAM_IMPACT;
            }
        }
    }
}

void Boss1_UpdateDefeatSequence(Boss1HammerTank *boss)
{
    PlayerActor *player;
    PlayerActor *partner;
    s32 prevFallSpeed;
    u32 randRadius;
    u16 angle;
    u16 i;
    u32 sinVal, cosVal;
    SpriteInstance *s;
    s32 offsetX, offsetY;

    boss->frameCounter++;
    switch (boss->state) {
        case HTANK_STEP_INIT:
            if (boss->invincibilityTimer != 0) {
                boss->invincibilityTimer--;
            } else {
                boss->state = HTANK_STEP_CHECK_PHASE;
            }

        default:
            break;

        case HTANK_STEP_CHECK_PHASE:
            if (boss->qCockpitX < boss->qWorldX) {
                boss->qFallSpeedX = +0x100;
            } else {
                boss->qFallSpeedX = -0x100;
            }
            boss->qFallSpeedY = -0x600;
            ScreenShake_Start(0x800U, 0x20U, 0U, -1U, 0x91);
            boss->jointMode = 10;
            boss->state = HTANK_STEP_PICK_ATTACK;
            break;

        case HTANK_STEP_PICK_ATTACK:
            prevFallSpeed = boss->qFallSpeedY;
            boss->qFallSpeedY += 0x20;
            if (boss->qFallSpeedY >= 0x800) {
                boss->qFallSpeedY = 0x800;
            }

            boss->qCockpitX += boss->qFallSpeedX;
            boss->qCockpitY += boss->qFallSpeedY;

            if (1 & boss->frameCounter) {
                angle = LCG_NEXT_U32() % TRIG_STEPS_PER_TURN;
                randRadius = LCG_NEXT_U32() % 48U;
                offsetX = (randRadius * COS(angle)) >> 6;
                offsetY = (randRadius * SIN(angle)) >> 6;
                BossParticle_Create(6, I(boss->qCockpitX + offsetX), I(boss->qCockpitY + offsetY), 0x400, angle, 0x14, 0x80, boss->tilePoolDebris);
            }
            if ((0x3F & boss->frameCounter) == 0) {
                m4aSongNumStart(SFX_BOSS_EXPLOSION);
            }

            if (boss->qFallSpeedX != 0) {
                if (boss->qFallSpeedX < 0) {
                    if (boss->qCockpitX <= boss->qWorldX) {
                        boss->qFallSpeedX = 0;
                    }
                } else if (boss->qCockpitX >= boss->qWorldX) {
                    boss->qFallSpeedX = 0;
                }
            };
            if ((prevFallSpeed < 0) && (boss->qFallSpeedY >= 0)) {
                s = (SpriteInstance *)&boss->sprPilotPod;
                s->animId = ANIMATION_BOSS_1_COCKPIT;
                s->variant = 3;
                s->oamOrderBits = 0x4C0;
                s->frameFlags = 0x2000;
                s->frameFlags |= 0x7F;
                s = &boss->sprArmJoint;
                s->oamOrderBits = 0x540;
                s->frameFlags = 0x2000;
                s = &boss->sprBasePlate;
                s->oamOrderBits = 0x500;
                s->frameFlags = 0x2000;
                s = &boss->sprMalletHead;
                s->frameFlags = 0x11000;
            }
            if (boss->qCockpitY >= 0x9E00) {
                boss->qCockpitY = 0x9E00;
                ScreenShake_Start(0x800U, 0x20U, 0U, -1U, 0x91);
                boss->qFallSpeedY = -0x400;
                boss->state = HTANK_STEP_SWING_ARM;
            }
            break;

        case HTANK_STEP_SWING_ARM:
            boss->qFallSpeedY = boss->qFallSpeedY + 0x20;
            boss->qCockpitX += boss->qFallSpeedX;
            boss->qCockpitY += boss->qFallSpeedY;
            if (boss->frameCounter & 1) {
                angle = LCG_NEXT_U32() % TRIG_STEPS_PER_TURN;
                randRadius = LCG_NEXT_U32() % 48U;
                offsetX = (u32)(randRadius * COS(angle)) >> 6;
                offsetY = (u32)(randRadius * SIN(angle)) >> 6;
                BossParticle_Create(6U, (s16)((boss->qCockpitX + offsetX) >> 8), (s16)((boss->qCockpitY + offsetY) >> 8), 0x400, angle, 0x14, 0x80,
                            boss->tilePoolDebris);
            }
            if (!(0x3F & boss->frameCounter)) {
                m4aSongNumStart(SFX_BOSS_EXPLOSION);
            }
            if (boss->qFallSpeedX != 0) {
                if (boss->qFallSpeedX < 0) {
                    if (boss->qCockpitX <= boss->qWorldX) {
                        boss->qFallSpeedX = 0;
                    }
                } else if (boss->qCockpitX >= boss->qWorldX) {
                    boss->qFallSpeedX = 0;
                }
            };
            if (boss->qCockpitY >= 0x9E00) {
                boss->qCockpitY = 0x9E00;
                ScreenShake_Start(0x800U, 0x20U, 0U, -1U, 0x91);
                boss->qFallSpeedY = -0x300;
                boss->state = HTANK_STEP_DEFEAT_BURST_B;
            }
            break;

        case HTANK_STEP_DEFEAT_BURST_B:
            boss->qFallSpeedY += 0x20;
            boss->qCockpitX += boss->qFallSpeedX;
            boss->qCockpitY += boss->qFallSpeedY;
            if (boss->frameCounter & 1) {
                angle = LCG_NEXT_U32() % TRIG_STEPS_PER_TURN;
                randRadius = LCG_NEXT_U32() % 48U;
                offsetX = (u32)(randRadius * COS(angle)) >> 6;
                offsetY = (u32)(randRadius * SIN(angle)) >> 6;
                BossParticle_Create(6U, (s16)((boss->qCockpitX + offsetX) >> 8), (s16)((boss->qCockpitY + offsetY) >> 8), 0x400, angle, 0x14, 0x80,
                            boss->tilePoolDebris);
            }
            if (!(0x3F & boss->frameCounter)) {
                m4aSongNumStart(SFX_BOSS_EXPLOSION);
            }

            if (boss->qFallSpeedX != 0) {
                if (boss->qFallSpeedX < 0) {
                    if (boss->qCockpitX <= boss->qWorldX) {
                        boss->qFallSpeedX = 0;
                    }
                } else if (boss->qCockpitX >= boss->qWorldX) {
                    boss->qFallSpeedX = 0;
                }
            };

            if (boss->qCockpitY >= 0x9E00) {
                boss->qCockpitY = 0x9E00;
                ScreenShake_Start(0x800U, 0x20U, 0U, -1U, 0x91);
                boss->qFallSpeedY = -0x200;
                boss->state = HTANK_STEP_DEFEAT_BURST_C;
            }
            break;

        case HTANK_STEP_DEFEAT_BURST_C:
            boss->qFallSpeedY = boss->qFallSpeedY + 0x20;
            boss->qCockpitX = boss->qCockpitX + boss->qFallSpeedX;
            ;
            boss->qCockpitY = boss->qCockpitY + boss->qFallSpeedY;
            if (boss->frameCounter & 1) {
                angle = LCG_NEXT_U32() % TRIG_STEPS_PER_TURN;
                randRadius = LCG_NEXT_U32() % 48U;
                offsetX = (u32)(randRadius * COS(angle)) >> 6;
                offsetY = (u32)(randRadius * SIN(angle)) >> 6;
                BossParticle_Create(6U, (s16)((boss->qCockpitX + offsetX) >> 8), (s16)((boss->qCockpitY + offsetY) >> 8), 0x400, angle, 0x14, 0x80,
                            boss->tilePoolDebris);
            }
            if (!(0x3F & boss->frameCounter)) {
                m4aSongNumStart(SFX_BOSS_EXPLOSION);
            }

            if (boss->qFallSpeedX != 0) {
                if (boss->qFallSpeedX < 0) {
                    if (boss->qCockpitX <= boss->qWorldX) {
                        boss->qFallSpeedX = 0;
                    }
                } else if (boss->qCockpitX >= boss->qWorldX) {
                    boss->qFallSpeedX = 0;
                }
            }

            if (boss->qCockpitY >= 0x9E00) {
                boss->qCockpitY = 0x9E00;
                ScreenShake_Start(0x800U, 0x20U, 0U, -1U, 0x91);
                boss->waitFrames = HTANK_WAIT_DEFEAT_FALL;
                boss->state = HTANK_STEP_HAMMER_DROP;
                boss->explosionCycle = 0;
            }
            break;

        case HTANK_STEP_HAMMER_DROP:
            if (--boss->waitFrames == 0) {
                boss->waitFrames = HTANK_WAIT_DEFEAT_PAUSE;
                boss->state = HTANK_STEP_SLAM_IMPACT;
            }
            if ((boss->waitFrames > 60) && ((0x3F & boss->frameCounter) == 0)) {
                m4aSongNumStart(SFX_BOSS_EXPLOSION);
            }

            if ((boss->frameCounter & 0x3) == 0) {
                angle = (LCG_NEXT_U32() % TRIG_STEPS_PER_TURN);
                if (angle < 0x200) {
                    angle += 0x200;
                }
                randRadius = LCG_NEXT_U32() % 32u;
                offsetX = (u32)(randRadius * COS(angle)) >> 6;
                offsetY = (u32)(randRadius * SIN(angle)) >> 6;
                BossParticle_Create((u8)(boss->explosionCycle * 2), I(boss->qCockpitX + offsetX), I(boss->qCockpitY + offsetY), 0x300, angle, 0x1E, 0x20,
                            boss->tilePoolDebris);
                if (++boss->explosionCycle > 2U) {
                    boss->explosionCycle = 0;
                }
                if ((boss->frameCounter & 0x3) == 0) {
                    angle = LCG_NEXT_U32() % TRIG_STEPS_PER_TURN;
                    randRadius = LCG_NEXT_U32() % 80U;
                    offsetX = (u32)(COS(angle) * randRadius) >> 6;
                    sinVal = (u32)(SIN(angle) * randRadius);
                    BossParticle_Create(6U, I(boss->qCockpitX + offsetX), (s16)(gCameraState.y + (80 + (sinVal >> 0xE))), 0x200, angle, 0x1E, 0,
                                boss->tilePoolDebris);
                }
            }
            break;

        case HTANK_STEP_SLAM_IMPACT:
            if (1 & boss->waitFrames) {
                gDisplayControl &= ~0x400;
            } else {
                gDisplayControl |= 0x400;
            }

            if (--boss->waitFrames == 0) {
                for (i = 0; i < TRIG_STEPS_PER_TURN; i += 4 * TILE_SIZE_4BPP) {
                    BossParticle_Create(6U, I(boss->qCockpitX), I(boss->qCockpitY), 0x200, i, 30, 0, boss->tilePoolDebris);
                }
                m4aSongNumStart(SFX_BOSS_EXPLOSION);
                gDisplayControl &= ~DISPCNT_BG2_ON;
                boss->waitFrames = HTANK_WAIT_DEFEAT_FLASH;
                boss->state = HTANK_STEP_SLAM_RECOVER_WAIT;
            }
            break;

        case HTANK_STEP_SLAM_RECOVER_WAIT:
            if (--boss->waitFrames == 0) {
                for (i = 0; i < TRIG_STEPS_PER_TURN; i += 4 * TILE_SIZE_4BPP) {
                    BossParticle_Create(6U, I(boss->qCockpitX), I(boss->qCockpitY), 0x200, i, 30, 0, boss->tilePoolDebris);
                }
                boss->waitFrames = HTANK_WAIT_DEFEAT_END;
                boss->state = HTANK_STEP_DEFEAT_END_WAIT;
            }
            break;

        case HTANK_STEP_DEFEAT_END_WAIT:
            if (--boss->waitFrames == 0) {
                boss->frameCounter = 0;
                boss->state = HTANK_STEP_DEFEAT_DONE;
                gRunningTask->entryFn = Boss1_TaskDefeatedRelease;
            }
            break;
    }
    s = (SpriteInstance *)&boss->sprPilotPod;
    s->x = I(boss->qCockpitX) - gCameraState.x;
    s->y = I(boss->qCockpitY) - gCameraState.y;
    player = boss->player;
    player->moveState |= MOVE_FLAG_IGNORE_INPUT;
    partner = boss->partner;
    partner->moveState |= MOVE_FLAG_IGNORE_INPUT;
}

void Boss1_TakeHit(Boss1HammerTank *boss)
{
    SpriteInstance *s = (SpriteInstance *)&boss->sprPilotPod;

    if ((boss->lives != 0) && (boss->invincibilityTimer == 0)) {
        boss->lives--;
        if (gStageData.difficulty == DIFFICULTY_LEVEL_STANDARD) {
            if (boss->lives == 4) {
                MusManager_RequestSong(BGM_VS_BOSS_PINCH);
            }
        } else if (boss->lives == 3) {
            MusManager_RequestSong(BGM_VS_BOSS_PINCH);
        }

        s->animId = ANIMATION_BOSS_1_COCKPIT;
        s->variant = 2;

        boss->invincibilityTimer = 0x7A;
        BossPalAnim_Create(ANIMATION_PALETTE_BOSS_1_HAMMER_HIT, 0, 0x7A, 1); // Body
        BossPalAnim_Create(ANIMATION_PALETTE_BOSS_1_MACHINE_HIT, 0, 0x7A, 0); // Joints and Base
        BossPalAnim_Create(ANIMATION_PALETTE_BOSS_1_COCKPIT_HIT, 0, 0x7A, 0); // Eggman
        m4aSongNumStart(SFX_BOSS_HIT);
        BossCommon_PlayEggmanHitVoice();

        if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
            if (gStageData.playerIndex == 0) {
                if (boss->lives != 0) {
                    MpSync_QueueBossEvent(3U, boss->lives);
                }
            } else {
                MpSync_QueueBossEvent(4U, boss->lives);
            }
        }
    }
}

void Boss1_HandleLinkMessage(u8 *data)
{
    Boss1HammerTank *boss = TASK_PAYLOAD(gStageData.bossTask);
    u16 messageType = data[2] & 0x7F;
    u16 lives = (data[3] | (data[4] << 8));
#ifdef APPLY_ORIGINAL_BUGFIXES
    // Prevent potential uninitted pointer deref.
    SpriteInstance *s = NULL;
#else
    SpriteInstance *s;
#endif

    switch (messageType) {
        case 1: {
            boss->lives = 0;
            s = &boss->sprBasePlate;
            boss->player->moveState |= MOVE_FLAG_IGNORE_INPUT;
            boss->partner->moveState |= MOVE_FLAG_IGNORE_INPUT;
            boss->frameCounter = 0;
            boss->state = HTANK_STEP_INIT;
            boss->waitFrames = HTANK_WAIT_NONE;
            PlayerCollision_DetachFromSprite(s, boss->player);
            PlayerCollision_DetachFromSprite(s, boss->partner);
            gStageData.bossTask->entryFn = Boss1_TaskDefeated;
        } break;

        case 3:
        case 4: {
            if (boss->lives != (u8)lives) {
                Boss1_TakeHit(boss);
            }
        } break;
    }
}

void Boss1_TaskIntro(void)
{
    Boss1HammerTank *boss = TASK_PAYLOAD(gRunningTask);

    Boss1_UpdateAttackState(boss);
    Boss1_UpdateGroundPlate(boss);
    Boss1_RenderArm(boss);
    Boss1_RenderGroundPlate(boss);
    Boss1_RenderHammerHead(boss);
}

void Boss1_TaskDefeated(void)
{
    Boss1HammerTank *boss = TASK_PAYLOAD(gRunningTask);
    Boss1_UpdateDefeatSequence(boss);

    if (DISPCNT_BG2_ON & gDisplayControl) {
        Boss1_RenderArm(boss);
        Boss1_RenderGroundPlate(boss);
        Boss1_RenderHammerHead(boss);
    }
}

void Boss1_TaskAwaitHostDefeat(void)
{
    Boss1HammerTank *boss = TASK_PAYLOAD(gRunningTask);
    PlayerActor *player = boss->player;
    PlayerActor *partner;

    player->moveState |= MOVE_FLAG_IGNORE_INPUT;
    partner = boss->partner;
    partner->moveState |= MOVE_FLAG_IGNORE_INPUT;
    Boss1_RenderArm(boss);
    Boss1_RenderGroundPlate(boss);
    Boss1_RenderHammerHead(boss);
}

void Boss1_OnDestroy(TaskNode *t)
{
    Boss1HammerTank *boss = TASK_PAYLOAD(t);

    VramHeap_Release(boss->tilePoolDebris);

    if (boss->tilePoolCockpit != NULL) {
        VramHeap_Release(boss->tilePoolCockpit);
        boss->tilePoolCockpit = NULL;
    }

    if (boss->tilePoolBasePlate != NULL) {
        VramHeap_Release(boss->tilePoolBasePlate);
        boss->tilePoolBasePlate = NULL;
    }
}

void Boss1_BeginDefeat(Boss1HammerTank *boss)
{
    SpriteInstance *s = &boss->sprBasePlate;
    boss->player->moveState |= MOVE_FLAG_IGNORE_INPUT;
    boss->partner->moveState |= MOVE_FLAG_IGNORE_INPUT;
    boss->frameCounter = 0;
    boss->state = HTANK_STEP_INIT;
    boss->waitFrames = HTANK_WAIT_NONE;
    PlayerCollision_DetachFromSprite(s, boss->player);
    PlayerCollision_DetachFromSprite(s, boss->partner);
}

void Boss1_RenderGroundPlate(Boss1HammerTank *boss)
{
    SpriteInstance *sprGroundPlate = &boss->sprBasePlate;

    sprGroundPlate->x = I(boss->qPlateX) - gCameraState.x;
    sprGroundPlate->y = I(boss->qPlateY) - gCameraState.y;
    SpriteAnim_Step(sprGroundPlate);
    SpriteDraw_Emit(sprGroundPlate);
}

void Boss1_EmptyHook(Boss1HammerTank *boss) { }

void Boss1_RenderHammerHead(Boss1HammerTank *boss)
{
    SpriteInstance *sprHammerHead = &boss->sprMalletHead;
    PointS32 pos;
    u16 angle;
    pos.x = (I(boss->qCockpitX) - gCameraState.x);
    pos.y = (I(boss->qCockpitY) - gCameraState.y);
    angle = I(boss->qArmAngle);

    BgLayer_ComputeAffineReg((angle + 0x100) & 0x3FF, 0x100, 0x100, 0x40, 0x40, pos.x, pos.y, gBgAffineParams);
    sprHammerHead->x = 64;
    sprHammerHead->y = 104;
    BgLayer_QueueSprite(sprHammerHead);
}

s32 Boss1_GetZero(void) { return 0; }
