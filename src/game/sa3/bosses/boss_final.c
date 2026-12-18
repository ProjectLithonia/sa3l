#include "global.h"
#include "core.h"
#include "trig.h"
#include "mp_link_sync.h" // MpSync_QueueBossEvent
#include "malloc_vram.h"
#include "lib/m4a/m4a.h"
#include "game/bosses.h" // BossCommon_BeginCoopRegroup
#include "game/sa3/bosses/eggman_escape.h" // BossCommon_ResetCoopSync
#include "game/sa3/stage/stage.h" // gStageData
#include "game/shared/stage/music_manager.h" // MusManager_RequestSong
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/shared/stage/screen_shake.h"
#include "game/save.h" // DIFFICULTY_LEVEL_STANDARD
#include "constants/animations.h"
#include "constants/move_states.h"
#include "constants/songs.h"
#include "constants/tilemaps.h"

#define BOSSFINAL_PLATFORM_TOTAL 4
#define BOSSFINAL_EMERALD_TOTAL   7

// TODO: Probably identical to BossFinalEmeraldState?
typedef struct {
    PointS32 qPos;
    s32 reserved8;
    s32 qSpeedY;
    s16 timer;
    u16 phase;
} BossFinalPlatform; /* 0x14 */

typedef struct {
    /* 0x00 */ PointS32 qPos;
    /* 0x08 */ PointS32 qVelocity;
    /* 0x12 */ u16 orbitAngle;
    /* 0x12 */ u8 pad12;
    /* 0x13 */ u8 isHurtful;
    /* 0x14 */ s16 timer;
    /* 0x16 */ u16 phase;
    /* 0x18 */ u8 mode;
    /* 0x18 */ u8 targetOrb;
    /* 0x1A */ u8 targetPlatform;
    /* 0x1B */ u8 grabCount;
    /* 0x1C */ s32 qStep;
    /* 0x20 */ s32 lungeProgress;
    /* 0x24 */ s32 lungeDistance;
} BossFinalHand; /* 0x28 */

typedef struct {
    /* 0x00 */ PointS32 qPos;
    /* 0x14 */ s32 qVelX;
    /* 0x14 */ s32 qVelY;
    /* 0x10 */ s32 qSpeed;
    /* 0x14 */ s16 contactTimer;
    /* 0x16 */ u16 angle;
    /* 0x18 */ u16 state;
    /* 0x1A */ s16 flickerFrames;
} BossFinalOrb; /* 0x1C */

typedef struct {
    /* 0x000 */ u8 lives;
    /* 0x001 */ u8 attackId;
    /* 0x002 */ u8 attackVariant;
    /* 0x002 */ u8 handComboId;
    /* 0x004 */ u8 *controlFlagPtr;
    /* 0x008 */ s16 timer;
    /* 0x002 */ s16 subTimer;
    /* 0x00C */ u16 phase;
    /* 0x00E */ u8 stepCount;
    /* 0x00E */ u8 pad0F;
    /* 0x010 */ u8 orbSpeedIndex;
    /* 0x011 */ u8 handSlamActive;
    /* 0x012 */ u8 attackOrderIndex;
    /* 0x013 */ u8 pad13;
    /* 0x014 */ s16 damageTimer;
    /* 0x016 */ u16 damagePhase;
    /* 0x018 */ u8 *vramOrbs;
    /* 0x018 */ u8 pad1C[0x4];
    /* 0x020 */ PlayerActor *playerPair[SOLO_TEAM_SIZE];
    /* 0x028 */ TaskNode *escapeCutsceneTask;
    /* 0x02C */ BossFinalPlatform platforms[BOSSFINAL_PLATFORM_TOTAL];
    /* 0x07C */ SpriteInstance sprFloatPlates[BOSSFINAL_PLATFORM_TOTAL];
    /* 0x11C */ PointS32 qPos;
    /* 0x124 */ s32 qAnchorX;
    /* 0x128 */ s32 qAnchorY;
    /* 0x12C */ s16 shakeIndex;
    /* 0x12E */ u16 bodyMotionMode;
    /* 0x130 */ PointS32 qPodPos;
    /* 0x130 */ u8 pad138[0xC];
    /* 0x144 */ BossFinalHand hands[2];
    /* 0x194 */ BossFinalOrb orbs[3];
    /* 0x1E8 */ BgLayerState bgTorso;
    /* 0x228 */ SpriteInstance sprEggman;
    /* 0x250 */ SpriteInstance sprGlass;
    /* 0x250 */ SpriteInstance sprHands[2];
    /* 0x2C8 */ SpriteInstance sprOrbs[3];
    /* 0x110 */ SpriteAffineParams tfHands[2];
} BossFinalRobo; /* 0x358 */

// TODO: Probably identical to BossFinalPlatform?
typedef struct {
    PointS32 qPos;
    s32 qVelX;
    s32 qVelY;
    s16 reserved10;
    s16 reserved12;
} BossFinalEmeraldState;

typedef struct {
    /* 0x00 */ u8 scriptId;
    /* 0x01 */ u8 emeraldsVisible;
    /* 0x02 */ u16 ringAngle;
    /* 0x14 */ s32 qRadiusX;
    /* 0x14 */ s32 qRadiusY;
    /* 0x14 */ u16 emeraldPhase;
    /* 0x14 */ u16 emeraldTimer; // TODO: type
    /* 0x14 */ s16 scriptTimer;
    /* 0x14 */ u16 scriptPhase;
    /* 0x14 */ u16 keysPlayer1;
    /* 0x16 */ u16 keysPlayer2;
    /* 0x18 */ u8 *vramEmeralds;
    /* 0x1C */ BossFinalEmeraldState emeralds[BOSSFINAL_EMERALD_TOTAL];
    /* 0xA8 */ SpriteInstance sprStones[BOSSFINAL_EMERALD_TOTAL];
} BossFinalEmeraldScene; /* 0x1C0 */

void BossFinal_Create(u8 *initArg);
void BossFinal_TaskIntro(void);
void BossFinal_TaskAppear(void);
void BossFinal_TaskFight(void);
void BossFinal_ReleaseRidersFromSprite(SpriteInstance *sprColliding, s32 qWorldX, s32 qWorldY, s32 qWorldY2);
void BossFinal_InitBody(BossFinalRobo *boss);
void BossFinal_UpdateBodyMotion(BossFinalRobo *boss);
void BossFinal_SetBodyMotion(BossFinalRobo *boss, u8 param1);
void BossFinal_InitCockpit(BossFinalRobo *boss);
void BossFinal_DrawCockpit(BossFinalRobo *boss);
void BossFinal_InitPlatforms(BossFinalRobo *boss);
void BossFinal_UpdatePlatforms(BossFinalRobo *boss);
void BossFinalHand_SetMode(BossFinalRobo *boss, u8 handIndex, u8 mode);
bool8 BossFinal_IsSpawnPointBlocked(BossFinalRobo *boss);
void BossFinal_UpdateOrbs(BossFinalRobo *boss);
void BossFinal_DrawOrbs(BossFinalRobo *boss);
void BossFinal_SpawnOrb(BossFinalRobo *boss);
u8 BossFinal_CollideSolidCarryPlayers(SpriteInstance *s, s32 qX, s32 qY, s32 qMoveDX, s32 qArg4);
u8 BossFinal_CollidePlatform(SpriteInstance *s, s32 qX, s32 qY, s32 qMoveDX, s32 qArg4);
void BossFinalOrb_Reflect(BossFinalOrb *strc194, u8 param1);
void BossFinalHand_DrawAll(BossFinalRobo *boss);
void BossFinalHand_ModeSmashPlatform(BossFinalRobo *boss, u8 param1);
void BossFinal_InitOrbs(BossFinalRobo *boss);
void BossFinalHand_InitSprites(BossFinalRobo *boss);
void BossFinalHand_AssignTargets(BossFinalRobo *boss, u8 param1, u8 param2);
bool8 BossFinalHand_AreBothAtPhase(BossFinalRobo *boss, u8 param1);
void BossFinalHand_StartPunchAtPlayer(BossFinalRobo *boss, u8 param1);
void BossFinalHand_UpdateAll(BossFinalRobo *boss);
void BossFinalHand_ModeDeflectOrbs(BossFinalRobo *boss, u8 param1);
void BossFinal_UpdateDamage(BossFinalRobo *boss);
u8 BossFinal_CheckCockpitHit(BossFinalRobo *boss);
void BossFinal_TakeHit(BossFinalRobo *boss);
void BossFinal_ScriptPlayers(u8);
void BossFinal_DrawPlatforms(BossFinalRobo *boss);
void BossFinalHand_SetAnim(BossFinalRobo *boss, u8 handIndex, u8 animIndex);
void BossFinal_SetEggmanAnim(BossFinalRobo *boss, u8 partIndex, u8 animIndex);
void BossFinalEmeralds_TaskRunScript(void);
void BossFinalEmeralds_InitSprites(BossFinalEmeraldScene *emeraldsCut);
void BossFinalEmeralds_ScriptWalkAndJump(BossFinalEmeraldScene *emeraldsCut);
void BossFinalEmeralds_ScriptSuperTransform(BossFinalEmeraldScene *emeraldsCut);
void BossFinal_BeginDefeatWait(BossFinalRobo *boss);
TaskNode *BossFinalEscape_Create(u8 cutsceneKind);

void BossFinal_TaskInit(void);
void BossFinal_OnDestroy(TaskNode *t);

bool32 BossFinalOrb_CollideWithOrbs(BossFinalRobo *boss, u8 orbIndex);
s32 BossFinalOrb_CollideScreenEdges(BossFinalRobo *boss, BossFinalOrb *strc194);
void BossFinalHand_ModeClapPlayer(BossFinalRobo *boss, u8 param1);
void BossFinalHand_SetHitbox(SpriteInstance *s, SpriteAffineParams *tf, u8 param2, u8 param3);
void BossFinal_TaskDefeated(void);
void BossFinalPlayer_CbCaughtHold(PlayerActor *p);
void BossFinalPlayer_EnterCaughtHold(PlayerActor *p);
void BossFinal_ResetEggmanFace(BossFinalRobo *boss);
void BossFinalPlayer_CbTransformHold(PlayerActor *p);
void BossFinalPlayer_EnterTransformPose(PlayerActor *p);
void BossFinalPlayer_EnterCaughtPose(PlayerActor *p);
void BossFinalPlayer_EnterIdlePose(PlayerActor *p);

bool32 ExtraBoss_MeetsEnableConditions(void);
void BossFinalEmeralds_Create(u8);
void StageController_EnterResults(void);
void BossExtra_CreateForCutscene(TaskNode *taskPostBossCutscene);
void BossFinalEmeralds_UpdateEmeralds(BossFinalEmeraldScene *emeraldsCut);
void BossFinalEscape_TaskRun(void);
void BossFinalEscape_OnDestroy(TaskNode *t);
void BossFinalEscape_UpdateEggman(EggmanEscapeScene *sceneEggman);
void BossFinalEscape_UpdateGemerl(EggmanEscapeScene *sceneEggman);
void BossFinalEmeralds_OnDestroy(TaskNode *t);
extern void BossExtra_SpawnBlastParticle(s16, s16, s16, s16, u8, u8 *vram);
void BossFinal_FreePlatformVram(BossFinalRobo *boss);
void BossFinal_FreeCockpitVram(BossFinalRobo *boss);
void BossFinalHand_FreeVram(BossFinalRobo *boss);

extern bool32 BossCommon_IsCheeseColliding(SpriteInstance *);
// TEMP

#if 0 // M2C
void BossFinal_Create(u8 *arg0, BossFinalRobo *boss);
void BossFinal_TaskIntro(BossFinalRobo *boss);
void BossFinal_TaskAppear(BossFinalRobo *boss);
void BossFinal_TaskFight(BossFinalRobo *boss);
u8 BossFinal_CollideSolidCarryPlayers(SpriteInstance *s, s32 qX, s32 qY, s32 arg3, s32 qArg4, BossFinalRobo *boss);
u8 BossFinal_CollidePlatform(SpriteInstance *s, s32 qX, s32 qY, s32 arg3, s32 qArg4, BossFinalRobo *boss);
void BossFinal_ReleaseRidersFromSprite(SpriteInstance *sprColliding, s32 qWorldX, s32 qWorldY, qWorldY2);
void BossFinalEmeralds_TaskRunScript(BossFinalEmeraldScene *emeraldsCut);
#endif

extern u8 kBossFinalHandPunchOrder[2][4];
extern const s16 kBossFinalBodyShakeOffsets[8][2]; // NOTE: PointS16 does not match!
extern const u16 kBossFinalEggmanAnims[4][2];
extern const u8 kBossFinalDefeatDelays[8];
extern const u16 kBossFinalHandPauseFrames[4];
extern const u8 kBossFinalAttackOrder[4];
extern PointS32 kBossFinalEmeraldLaunchVel[7]; // TODO: Maybe Chaos Emerald starting positions?
extern const s32 kBossFinalOrbSpeeds[5]; // NOTE: Apparently only 0-2 are used.
extern u8 kBossFinalOrbCollideStart[4];
extern u16 kBossFinalEmeraldSpriteParams[7][3];
extern const u16 kBossFinalLeftHandAnimPairs[6][2];
extern const u16 kBossFinalRightHandAnimPairs[6][2];
typedef void (*BossFinalAttackFn)(BossFinalRobo *boss);
typedef void (*BossFinalEmeraldScriptFn)(BossFinalEmeraldScene *emeraldCut);
typedef void (*BossFinalHandModeFn)(BossFinalRobo *boss, u8 param1);
extern const BossFinalAttackFn kBossFinalAttackTable[6];
extern const BossFinalHandModeFn kBossFinalHandModeTable[12];
extern const BossFinalEmeraldScriptFn kBossFinalEmeraldScriptTable[2];

typedef struct {
    s32 dx : 16;
    s32 dy : 16;
    s32 dz : 16;
    s32 dw : 16;
} BossFinalAimVector;

// TODO: Seems like the 1st parameter is a different type, that is just 0x8 bytes? Is it a different function overall?
extern void MathGeom_NormalizeVector(BossFinalAimVector *vec, u8 fracBits);

void BossFinal_Create(u8 *initArg)
{
    struct TaskNode *t = Tasks_Spawn(BossFinal_TaskInit, sizeof(BossFinalRobo), 0x2100U, 0U, BossFinal_OnDestroy);
    BossFinalRobo *boss = TASK_PAYLOAD(t);
    u8 i;

    gStageData.bossTask = t;
    if (gStageData.difficulty == DIFFICULTY_LEVEL_STANDARD) {
        boss->lives = 8;
    } else {
        boss->lives = 6;
    }
    boss->controlFlagPtr = initArg;
    boss->damageTimer = 1;
    boss->damagePhase = 0;
    boss->timer = 1;
    boss->phase = 0;
    boss->playerPair[0] = &gPlayers[PLAYER_SLOT_A];
    boss->playerPair[1] = &gPlayers[gPlayers[PLAYER_SLOT_A].identityBits.partnerIndex];
    boss->sprGlass.tiles = NULL;
    boss->sprEggman.tiles = NULL;

    for (i = 0; i < ARRAY_COUNT(boss->sprFloatPlates); i++) {
        boss->sprFloatPlates[i].tiles = NULL;
    }

    boss->vramOrbs = 0;

    for (i = 0; i < ARRAY_COUNT(boss->sprOrbs); i++) {
        boss->sprOrbs[i].tiles = NULL;
    }

    boss->sprHands[0].tiles = NULL;
    boss->sprHands[1].tiles = NULL;

    gDisplayControl &= ~DISPCNT_BG0_ON;

    gBgScrollShadow[0][0] = 0;
    gBgScrollShadow[0][1] = 0;
    gBgControlRegs[0] = BGCNT_SCREENBASE(27) | BGCNT_CHARBASE(3) | BGCNT_TXT256x512 | BGCNT_16COLOR | BGCNT_PRIORITY(2);
    gBgFillTiles[0] = 0;
    gBgFillRects[0][0] = 0;
    gBgFillRects[0][1] = 0;
    gBgFillRects[0][2] = 0xFF;
    gBgFillRects[0][3] = 0x20;

    BossFinal_InitPlatforms(boss);
}

// TODO: Fake-match!
void BossFinal_TaskIntro(void)
{
    BossFinalRobo *boss = TASK_PAYLOAD(gRunningTask);
    u16 scriptedKeys[SOLO_TEAM_SIZE];
    u16 inputMask;
    u32 prevKeyInput;
    u16 unusedValue;
    PlayerActor *player = boss->playerPair[PLAYER_SLOT_A];
    PlayerActor *partner = boss->playerPair[PLAYER_SLOT_B];

    BossFinal_UpdatePlatforms(boss);
    BossFinal_DrawPlatforms(boss);

    scriptedKeys[0] = scriptedKeys[1] = 0;

    switch (boss->phase) {
        case 0x0:
            BossFinal_ScriptPlayers(12);
            BossFinal_ScriptPlayers(0);
            BossFinal_ScriptPlayers(10);
            BossFinal_ScriptPlayers(11);
            boss->timer = 5;
            boss->phase = 10;
            break;
        case 10:
            if (--boss->timer != 0) {
                return;
            }
            MusManager_RequestSong(BGM_VS_FINAL_BOSS);
            boss->phase = 100;
            break;
        case 100:
            if (I(player->qWorldX) >= 1677) {
                player->qWorldX = Q(1677);
                player->qSpeedGround = 0;
                player->qSpeedAirX = 0;
            } else {
                scriptedKeys[0] |= DPAD_RIGHT;
            }
            if (I(partner->qWorldX) >= 1637) {
                partner->qWorldX = Q(1637);
                partner->qSpeedGround = 0;
                partner->qSpeedAirX = 0;
            } else {
                scriptedKeys[1] |= DPAD_RIGHT;
            }
            prevKeyInput = player->heldKeys;
            inputMask = scriptedKeys[0];
            player->heldKeys = inputMask;
#ifndef NON_MATCHING
            asm("eor %0, %1, %2" : "=r"(prevKeyInput) : "r"(prevKeyInput), "r"(inputMask));
#else
            prevKeyInput ^= inputMask;
#endif
            prevKeyInput &= inputMask;
            player->newKeys = prevKeyInput;
            prevKeyInput = partner->heldKeys;
            inputMask = scriptedKeys[1];
            partner->heldKeys = inputMask;
#ifndef NON_MATCHING
            asm("eor %0, %1, %2" : "=r"(prevKeyInput) : "r"(prevKeyInput), "r"(inputMask));
#else
            prevKeyInput ^= inputMask;
#endif
            prevKeyInput &= inputMask;
            partner->newKeys = prevKeyInput;
            if ((I(player->qWorldX) > 0x68C) && (I(player->qWorldY) > 0xB2) && (I(partner->qWorldX) > 0x664)
                && (I(partner->qWorldY) > 0xB2)) {
                boss->timer = 0x1EU;
                boss->phase = 110;
                return;
            }
            break;
        case 110:
            if (--boss->timer == 0) {
                boss->phase = 200;
                return;
            }
            break;
        case 200:
            gCameraState.limitTop = 0x10;
            BossFinal_InitBody(boss);
            BossFinal_InitCockpit(boss);
            BossFinalHand_InitSprites(boss);
            BossFinal_InitOrbs(boss);
            boss->orbSpeedIndex = 0;
            boss->attackOrderIndex = 0;
            boss->timer = 1;
            boss->phase = 0;
            gRunningTask->entryFn = BossFinal_TaskAppear;
            break;
        case 1000:
            player->qSpeedGround = 0;
            player->qSpeedAirX = 0;
            partner->qSpeedGround = 0;
            partner->qSpeedAirX = 0;
            BossCommon_ResetCoopSync();
            break;
    }
}

void BossFinal_TaskAppear(void)
{
    BossFinalRobo *boss = TASK_PAYLOAD(gRunningTask);
    s32 unusedValue;
    u16 unusedU16A;
    u16 unusedU16B;
    u16 unusedU16C;
    u16 unusedU16D;
    u16 unusedU16E;
    u16 unusedU16F;
    u16 unusedU16G;
    u16 unusedU16H;

    switch (boss->phase) {
        case 0:
            boss->timer = 0x3CU;
            boss->phase = 1;
            break;
        case 1:
            boss->timer -= 1;
            if (boss->timer == 0) {
                m4aSongNumStart(SFX_FINAL_BOSS_APPEAR);
                boss->timer = 0x78;
                boss->phase = 0xAU;
                gDisplayControl |= 0x100;
                ScreenShake_Start(0x800U, 4U, 0U, -1, 0xD3U);
                BossFinal_ScriptPlayers(0xD2U);
            }
            break;
        case 10:
            boss->timer -= 1;
            if (boss->timer == 0) {
                boss->phase = 0xCU;
            }
            break;
        case 12:
            if (I(boss->qPos.y) < 0xB8) {
                BossFinal_ScriptPlayers(0xDCU);
                boss->phase = 0xBU;
            }
            /* fallthrough */
        case 11:
            boss->qPos.y -= 0x80;
            if (boss->qPos.y > 0x9800) {

            } else {
                boss->timer = 0x3CU;
                boss->phase = 0x14;
            }
            break;
        case 20:
            boss->timer -= 1;
            if (boss->timer == 0) {
                boss->phase = 21;
            }
            break;
        case 21:
            boss->hands[0].qPos.x += Q(1);
            boss->hands[1].qPos.x -= Q(1);
            if (boss->hands[0].qPos.x > 0x613FF) {
                boss->timer = 0x1EU;
                boss->phase = 0x1EU;
                m4aSongNumStop(SFX_FINAL_BOSS_APPEAR);
                BossFinal_SetEggmanAnim(boss, 0, 1U);
            }
            break;
        case 30:
            boss->timer -= 1;
            if (boss->timer == 0) {
                boss->timer = 0x24;
                boss->phase = 0x1FU;
                BossFinal_SetEggmanAnim(boss, 0, 0U);
                BossFinalHand_SetAnim(boss, 0U, 4U);
                BossFinalHand_SetAnim(boss, 1U, 4U);
            }
            break;
        case 31:
            boss->timer -= 1;
            if (boss->timer == 0) {
                boss->timer = 0x24;
                boss->phase = 0x20;
                BossFinalHand_SetAnim(boss, 0U, 5U);
                BossFinalHand_SetAnim(boss, 1U, 5U);
            }
            break;
        case 32:
            boss->timer -= 1;
            if (boss->timer == 0) {
                BossFinal_ScriptPlayers(0xFAU);
                BossFinal_ScriptPlayers(0x14U);
                boss->timer = 0x1EU;
                boss->phase = 100;
            }
            break;
        case 100:
            boss->timer -= 1;
            if (boss->timer == 0) {
                boss->phase = 200;
            }
            break;
        case 200:
            boss->timer = 1;
            boss->phase = 0;
            boss->attackId = 0;
            gRunningTask->entryFn = BossFinal_TaskFight;
            break;
    }
    BossFinal_UpdateBodyMotion(boss);
    BossFinal_DrawCockpit(boss);
    BossFinalHand_UpdateAll(boss);
    BossFinalHand_DrawAll(boss);
    BossFinal_UpdatePlatforms(boss);
    BossFinal_DrawPlatforms(boss);
}

void BossFinal_TaskFight(void)
{
    BossFinalRobo *boss = TASK_PAYLOAD(gRunningTask);

    kBossFinalAttackTable[boss->attackId](boss);
    BossFinal_UpdateDamage(boss);
    BossFinal_UpdateBodyMotion(boss);
    BossFinalHand_UpdateAll(boss);
    BossFinalHand_DrawAll(boss);
    BossFinal_DrawCockpit(boss);
    BossFinal_UpdatePlatforms(boss);
    BossFinal_DrawPlatforms(boss);

    {
        PlayerActor *p = &gPlayers[gStageData.playerIndex];
        if (I(p->qWorldY) >= 218) {
            if (!(p->moveState & MOVE_FLAG_DEAD)) {
                BossFinal_ScriptPlayers(0xA0U);
                PlayerState_AssignHandler(p, PlayerDeath_ApplyDeathState);
            } else if ((p->stateFn != PlayerDeath_ApplyDeathState) && (p->stateFn != PlayerState_DeadAwaitRespawn)
                       && (p->stateFn != PlayerState_Halted)) {
                BossFinal_ScriptPlayers(0xA0U);
                PlayerState_AssignHandler(p, PlayerDeath_ApplyDeathState);
            }
        }
    }
}

void BossFinal_InitBody(BossFinalRobo *boss)
{
    BgLayerState *bgBody = &boss->bgTorso;

    boss->qAnchorX = 0;
    boss->qAnchorY = 0;
    boss->shakeIndex = 1;
    boss->bodyMotionMode = 0;
    boss->qPos.x = Q(1656);
    boss->qPos.y = Q(352);

    gBgScrollShadow[0][0] = 128 - (I(boss->qPos.x) - gCameraState.x);
    gBgScrollShadow[0][1] = 128 - (I(boss->qPos.y) - gCameraState.y);
    bgBody->tileGfx.dstAddr = BG_CHAR_ADDR(3);
    bgBody->tileGfx.animId = 0;
    bgBody->vramMap = BG_SCREEN_ADDR(27);
    bgBody->reserved18 = 0;
    bgBody->reserved1A = 0;
    bgBody->mapAssetId = TILEMAP_HYPER_EGGROBO;
    bgBody->srcTileX = 0;
    bgBody->srcTileY = 0;
    bgBody->destTileX = 0;
    bgBody->destTileY = 0;
    bgBody->viewTilesX = 256 / TILE_WIDTH;
    bgBody->viewTilesY = 256 / TILE_WIDTH;
    bgBody->paletteOffset = 0;
    bgBody->flags = 0;
    BgLayer_RenderTilemap(bgBody);
}

void BossFinal_UpdateBodyMotion(BossFinalRobo *boss)
{
    s32 unusedS32;
    u16 unusedU16;

    switch (boss->bodyMotionMode) {
        case 0: {
        } break;

        case 10:
            boss->qPos.x = boss->qAnchorX + Q(kBossFinalBodyShakeOffsets[boss->shakeIndex][0]);
            boss->qPos.y = boss->qAnchorY + Q(kBossFinalBodyShakeOffsets[boss->shakeIndex][1]);
            boss->shakeIndex = (boss->shakeIndex + 1) & 7;
            break;
        case 20:
            boss->qPos.y += boss->qAnchorY;
            if (boss->qPos.y > 0x15FFF) {
                boss->bodyMotionMode = 0;
            }
            break;
    }
    gBgScrollShadow[0][0] = 128 - (I(boss->qPos.x) - gCameraState.x);
    gBgScrollShadow[0][1] = 128 - (I(boss->qPos.y) - gCameraState.y);
}

void BossFinal_SetBodyMotion(BossFinalRobo *boss, u8 param1)
{
    switch (param1) {
        case 0:
            boss->qAnchorX = boss->qPos.x;
            boss->qAnchorY = boss->qPos.y;
            boss->shakeIndex = 0;
            boss->bodyMotionMode = 10;
            break;
        case 1:
            boss->bodyMotionMode = 0;
            boss->qPos.x = boss->qAnchorX;
            boss->qPos.y = boss->qAnchorY;
            break;
        case 10:
            boss->qAnchorY = 0x80;
            boss->shakeIndex = 0;
            boss->bodyMotionMode = 0x14;
            break;
    }
}

void BossFinal_InitCockpit(BossFinalRobo *boss)
{

    boss->qPodPos.x = boss->qPos.x;
    boss->qPodPos.y = boss->qPos.y - Q(72);

    {
        SpriteInstance *s = &boss->sprGlass;
        s->tiles = ANIM_VRAM_RESERVE(ANIMATION_BOSS_FINAL_GLASS);
        s->animId = ANIMATION_BOSS_FINAL_GLASS;
        s->variant = 0;
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(22);
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;
        s->frameFlags = 0x2000;
        s->x = I(boss->qPodPos.x) - gCameraState.x;
        s->y = I(boss->qPodPos.y) - gCameraState.y;
        SpriteAnim_Step(s);

        s = &boss->sprEggman;
        s->tiles = VramHeap_Acquire(8U);
        s->animId = ANIMATION_BOSS_FINAL_EGGMAN;
        s->variant = 0;
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(22);
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;
        s->frameFlags = 0x2000;
        s->x = I(boss->qPodPos.x) - gCameraState.x;
        s->y = I(boss->qPodPos.y) - gCameraState.y;
        SpriteAnim_Step(s);
    }
}

void BossFinal_DrawCockpit(BossFinalRobo *boss)
{
    boss->qPodPos.x = boss->qPos.x;
    boss->qPodPos.y = boss->qPos.y - Q(72);
    {
        SpriteInstance *s = &boss->sprEggman;
        s->x = I(boss->qPodPos.x) - gCameraState.x;
        s->y = I(boss->qPodPos.y) - gCameraState.y;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);

        s = &boss->sprGlass;
        s->x = I(boss->qPodPos.x) - gCameraState.x;
        s->y = I(boss->qPodPos.y) - gCameraState.y;
        SpriteDraw_Emit(s);
    }
}

void BossFinal_InitPlatforms(BossFinalRobo *boss)
{
    SpriteInstance *s;
    s32 *unusedPtrA;
    s32 *unusedPtrB;
    s32 unusedS32;
    u8 *vram;
    u8 i;

    vram = VramHeap_Acquire(21);
    for (i = 0; i < ARRAY_COUNT(boss->sprFloatPlates); i++) {
        s = &boss->sprFloatPlates[i];
        s->tiles = vram;
        s->animId = ANIMATION_BOSS_7_WIDE_PLATFORM;
        s->variant = 0;
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(20);
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;
        s->frameFlags = 0x1000;
        boss->platforms[i].timer = 1;
        boss->platforms[i].phase = 0;
        boss->platforms[i].reserved8 = 0;
        boss->platforms[i].qSpeedY = 0;
        boss->platforms[i].qPos.x = Q(1567 + (i * 59));
        boss->platforms[i].qPos.y = Q(204);
        s->x = I(boss->platforms[i].qPos.x) - gCameraState.x;
        s->y = I(boss->platforms[i].qPos.y) - gCameraState.y;
        SpriteAnim_Step(s);
        s->hitboxSlots[0].bounds.yMax += 32;
    }
}

void BossFinal_UpdatePlatforms(BossFinalRobo *boss)
{
    s32 dy;
    u8 i;

    for (i = 0; i < ARRAY_COUNT(boss->platforms); i++) {
        u8 lives = boss->lives;
        if ((lives == 0) && ((boss->platforms[i].phase == 100) || (boss->platforms[i].phase == 110))) {
            boss->platforms[i].qSpeedY = -Q(4);
            boss->platforms[i].phase = 200;
        }

        dy = boss->platforms[i].qPos.y;
        boss->platforms[i].qPos.y += boss->platforms[i].qSpeedY;
        dy -= boss->platforms[i].qPos.y;
        switch (boss->platforms[i].phase) {
            case 0:
                break;
            case 100:
                if (boss->platforms[i].qPos.y >= 0xF400) {
                    boss->platforms[i].qPos.y = 0xF400;
                    boss->platforms[i].timer = 120;
                    boss->platforms[i].phase = 110;
                }
                break;
            case 110:
                if (--boss->platforms[i].timer == 0) {
                    boss->platforms[i].qSpeedY = -boss->platforms[i].qSpeedY / 2;
                    boss->platforms[i].phase = 200;
                }
                break;
            case 200:
                if (boss->platforms[i].qPos.y <= 0xCC00) {
                    boss->platforms[i].qPos.y = 0xCC00;
                    boss->platforms[i].qSpeedY = 0;
                    boss->platforms[i].phase = 0;
                }
                break;
        }
        BossFinal_CollidePlatform(&boss->sprFloatPlates[i], boss->platforms[i].qPos.x, boss->platforms[i].qPos.y, 0, dy);
    }
}

u8 BossFinal_CollideSolidCarryPlayers(SpriteInstance *s, s32 qX, s32 qY, s32 qMoveDX, s32 qArg4)
{
    BossFinalRobo *boss = TASK_PAYLOAD(gRunningTask);
    PlayerActor *p;
    s32 absDX, absDY;
    u32 collideResult;
    u8 i;
    u8 standingMask;

    standingMask = 0;
    for (i = 0; i < ARRAY_COUNT(boss->playerPair); i++) {
        p = boss->playerPair[i];
        if (EntitiesManager_IsPlayerOutOfLocalPlay(p) == 0) {
            if ((MOVE_FLAG_ON_ENTITY & p->moveState) && (p->touchedSprite == s)) {
                p->qWorldX -= qMoveDX;
                if (!(p->moveState & MOVE_FLAG_IN_AIR)) {
                    p->qWorldY += Q(4);
                    p->qWorldY -= qArg4;
                    standingMask |= 1 << i;
                } else {
                    p->qWorldY = (p->qWorldY - qArg4) - Q(2);
                }
            }

            absDX = I(ABS(p->qWorldX - qX));
            if (absDX <= 0x40) {
                absDY = ABS(p->qWorldY - qY);
                if (I(absDY) <= 0x40) {
                    collideResult = Player_CollideSolidSprite(s, I(qX), I(qY), p, 0U);
                    if (0x10000 & collideResult) {
                        p->qWorldY += (s16)(collideResult << 8);
                    } else if (0x20000 & collideResult) {
                        p->qWorldY += 0x100 + (s16)(collideResult << 8);
                        p->qSpeedAirY = 0;
                    }
                    if (0xC0000 & collideResult) {
                        p->qWorldX += ((s32)(collideResult << 0x10) >> 0x18) << 8;
                        p->qSpeedAirX = 0;
                    }
                }
            }
        }
    }

    return standingMask;
}

u8 BossFinal_CollidePlatform(SpriteInstance *s, s32 qX, s32 qY, s32 qMoveDX, s32 qArg4)
{
    BossFinalRobo *boss = TASK_PAYLOAD(gRunningTask);
    PlayerActor *p;
    s32 absDX;
    s32 absDY;
    u8 result = 0;
    u8 i;

    for (i = 0; i < 2; i++) {
        p = boss->playerPair[i];
        if (EntitiesManager_IsPlayerOutOfLocalPlay(p) == 0) {
            if ((p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s)) {
                p->qWorldX -= qMoveDX;
                if (qArg4 != 0) {
                    p->qWorldY += Q(4);
                    p->qWorldY -= qArg4;
                }
            }

            absDX = I(ABS(p->qWorldX - qX));
            if ((absDX) <= 0x40) {
                absDY = I(ABS(p->qWorldY - qY));
                if (absDY <= Q(0.25)) {
                    u32 collideResult = Player_CollideSolidSprite(s, I(qX), I(qY), p, 0U);
                    if (0x10000 & collideResult) {
                        p->qWorldY += Q_8_8(collideResult);
                        result |= 1 << i;
                    } else if (0x20000 & collideResult) {
                        p->qWorldY += Q(1);
                        p->qWorldY += Q_8_8(collideResult);
                        p->qSpeedAirY = 0;
                    }
                    if (0xC0000 & collideResult) {
                        p->qWorldX += Q(I((s16)collideResult));
                        p->qSpeedAirX = 0;
                    }
                }
            }
        }
    }

    return result;
}

void BossFinal_ReleaseRidersFromSprite(SpriteInstance *sprColliding, s32 qWorldX, s32 qWorldY, s32 qWorldY2)
{
    BossFinalRobo *boss = TASK_PAYLOAD(gRunningTask);
    PlayerActor *p;
    s32 unusedS32;
    u32 unusedU32;
    u8 playerIndex;

    for (playerIndex = 0; playerIndex < 2; playerIndex++) {
        p = boss->playerPair[playerIndex];
        if (!EntitiesManager_IsPlayerIntangible(p) && (((p->identityBits.inputSource == 1)) || (p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 4))) {
            if ((MOVE_FLAG_ON_ENTITY & p->moveState) && (p->touchedSprite == sprColliding)) {
                p->moveState &= ~MOVE_FLAG_ON_ENTITY;
                p->moveState |= MOVE_FLAG_IN_AIR;
                p->touchedSprite = NULL;
                PlayerTag_AbortCharge(p);
                p->identityBits.launchedIntoAir = 0;
                Player_EnterIdle(p);
            }
        }
    }
}

void BossFinalHand_HurtPlayersBelow(BossFinalRobo *boss, u8 handIndex)
{
    BossFinalHand *strc144 = &boss->hands[handIndex];
    SpriteInstance *s = &boss->sprHands[handIndex];
    u8 i;

    for (i = 0; i < ARRAY_COUNT(boss->playerPair); i++) {
        PlayerActor *p = boss->playerPair[i];
        if (EntitiesManager_IsPlayerOutOfLocalPlay(p) == 0) {
            if (p->qWorldY > (strc144->qPos.y + Q(s->hitboxSlots[0].bounds.yMax))) {
                if (p->moveState & MOVE_FLAG_ON_ENTITY) {
                    if ((p->touchedSprite == &boss->sprFloatPlates[0]) || ((p->touchedSprite == &boss->sprFloatPlates[1]))
                        || ((p->touchedSprite == &boss->sprFloatPlates[2])) || (p->touchedSprite == &boss->sprFloatPlates[3])) {
                        Player_HurtOnSpriteHitbox(s, I(strc144->qPos.x), I(strc144->qPos.y), 0, p);
                    }
                } else {
                    Player_HurtOnSpriteHitbox(s, I(strc144->qPos.x), I(strc144->qPos.y), 0, p);
                }
            }
        }
    }
}

void BossFinal_ReleaseNonPlatformRiders(void)
{
    BossFinalRobo *boss = TASK_PAYLOAD(gRunningTask);
    u8 i;

    for (i = 0; i < 2; i++) {
        PlayerActor *p = boss->playerPair[i];
        if ((p->identityBits.inputSource == 1) || (p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 4)) {
            if (!EntitiesManager_IsPlayerIntangible(p)) {
                if (p->moveState & MOVE_FLAG_ON_ENTITY) {
                    if (p->touchedSprite != &boss->sprFloatPlates[0]) {
                        if (p->touchedSprite != &boss->sprFloatPlates[1]) {
                            if ((p->touchedSprite != &boss->sprFloatPlates[2]) && (p->touchedSprite != &boss->sprFloatPlates[3])) {
                                p->moveState &= ~MOVE_FLAG_ON_ENTITY;
                                p->moveState |= MOVE_FLAG_IN_AIR;
                                p->touchedSprite = NULL;
                                PlayerTag_AbortCharge(p);
                                p->identityBits.launchedIntoAir = 0;
                                Player_EnterIdle(p);
                            }
                        }
                    }
                }
            }
        }
    }
}

void BossFinal_PickNextAttack(BossFinalRobo *boss)
{
    u8 attackOrder[4];
    u32 roll;
    u8 unusedAttack;
    bool32 isEnraged = 0;
    memcpy(attackOrder, &kBossFinalAttackOrder, sizeof(attackOrder));

    roll = (u32)LCG_NEXT_U32();
    roll %= 10000U;
    if (gStageData.difficulty == DIFFICULTY_LEVEL_STANDARD) {
        if (boss->lives <= 4) {
            isEnraged = 1;
        }
    } else if (boss->lives <= 3) {
        isEnraged = 1;
    }

    if (isEnraged == 0) {
        boss->attackId = attackOrder[boss->attackOrderIndex];
        boss->attackOrderIndex = (boss->attackOrderIndex + 1) & 3;
    } else {
        if (roll < 0x9C4) {
            boss->attackId = 1;
        } else if (roll < 0x1388) {
            boss->attackId = 2;
        } else if (roll < 0x1D4C) {
            boss->attackId = 3;
        } else {
            boss->attackId = 4;
        }
    }
    boss->timer = 1;
    boss->phase = 0;
}

void BossFinal_AttackOrbBarrage(BossFinalRobo *boss)
{
    s32 attackEnded = 0;
    u8 i;

    switch (boss->phase) {
        case 0:
            for (i = 0; i < ARRAY_COUNT(boss->orbs); i++) {
                boss->orbs[i].state = 0;
                boss->orbs[i].qPos.x = boss->qPos.x;
                boss->orbs[i].qPos.y = boss->qPos.y - Q(32);
            }

            boss->attackVariant = LCG_NEXT_U32() & 1;
            boss->subTimer = 600;
            boss->timer = 1;
            boss->phase = 10;
            BossFinalHand_SetMode(boss, 0U, 1);
            BossFinalHand_SetMode(boss, 1U, 1);
            break;
        case 10:
            if (boss->attackVariant == 0) {
                if (--boss->subTimer == 0) {
                    attackEnded = 1;
                }
            } else if (boss->damagePhase != 0) {
                attackEnded = 1;
            }

            if (attackEnded != 0) {
                for (i = 0; i < ARRAY_COUNT(boss->orbs); i++) {
                    if (boss->orbs[i].state == 1) {
                        boss->orbs[i].contactTimer = 239;
                    }
                }
                boss->timer = 0x3C;
                boss->phase = 0x3E8;
            } else {
                if (--boss->timer == 0) {
                    if (!BossFinal_IsSpawnPointBlocked(boss)) {
                        BossFinal_SpawnOrb(boss);
                        boss->timer = 0x3C;
                    } else {
                        boss->timer = 1;
                    }
                }
            }
            break;
        case 1000:
            if (--boss->timer == 0) {
                BossFinalHand_SetMode(boss, 0, 5);
                BossFinalHand_SetMode(boss, 1, 5);
                BossFinal_BeginDefeatWait(boss);
            }
            break;
    }

    BossFinal_UpdateOrbs(boss);
    BossFinal_DrawOrbs(boss);
}

void BossFinal_AttackPlatformSmash(BossFinalRobo *boss)
{
    switch (boss->phase) {
        case 0:
            BossFinalHand_SetMode(boss, 0U, 2);
            BossFinalHand_SetMode(boss, 1U, 2);
            boss->timer = 0xF0;
            boss->stepCount = 1;
            boss->phase = 10;
            break;
        case 10:
            if (--boss->timer == 0) {
                boss->phase = 20;
            }
            break;
        case 20:
            boss->handComboId = ((u32)((u32)LCG_NEXT_U32() % 10000U) >> 2) & 3;
            boss->attackVariant = 1;
            BossFinalHand_AssignTargets(boss, 1U, boss->handComboId);
            boss->phase = 100;
            break;
        case 100:
            if ((BossFinalHand_AreBothAtPhase(boss, 0U) << 0x18) != 0) {
                boss->stepCount += 1;
                boss->phase = 200;
                return;
            }
            break;
        case 200:
            BossFinalHand_AssignTargets(boss, 0x14U, 0U);
            boss->phase = 500;
            return;
        case 500:
            if ((BossFinalHand_AreBothAtPhase(boss, 1U) << 0x18) != 0) {
                boss->phase = 1000;
                return;
            }
            break;
        case 1000:
            BossFinalHand_SetMode(boss, 0U, 5);
            BossFinalHand_SetMode(boss, 1U, 5);
            BossFinal_BeginDefeatWait(boss);
            break;
    }
}

void BossFinal_AttackClap(BossFinalRobo *boss)
{
    switch (boss->phase) {
        case 0:
            BossFinalHand_SetMode(boss, 0U, 3);
            BossFinalHand_SetMode(boss, 1U, 3);
            boss->timer = 1;
            boss->stepCount = 0;
            boss->phase = 10;
            break;

        case 10:
            if (BossFinalHand_AreBothAtPhase(boss, 0U)) {
                boss->phase = 1000;
                return;
            }
            break;

        case 1000:
            BossFinalHand_SetMode(boss, 0U, 5);
            BossFinalHand_SetMode(boss, 1U, 5);
            BossFinal_BeginDefeatWait(boss);
            break;
    }
}

void BossFinal_AttackPunch(BossFinalRobo *boss)
{
    switch (boss->phase) {
        case 0x0:
            BossFinalHand_SetMode(boss, 0U, 4);
            BossFinalHand_SetMode(boss, 1U, 4);
            boss->timer = 1;
            boss->stepCount = 0;
            boss->phase = 10;
            break;

        case 10:
            if ((BossFinalHand_AreBothAtPhase(boss, 2U) << 0x18) != 0) {
            block_28:
                boss->timer = 0x1E;
                boss->phase = 0x64;
            }
            break;

        case 100:
            if (--boss->timer == 0) {
                boss->phase = 0x6E;
            }
            if (boss->timer == 0xA) {
                if (boss->stepCount == 0) {
                    if ((s32)(((s32)boss->playerPair[0]->qWorldX >> 8) - gCameraState.x) <= 0x77) {
                        boss->attackVariant = 0;
                    } else {
                        boss->attackVariant = 1;
                    }
                }
                BossFinalHand_StartPunchAtPlayer(boss, kBossFinalHandPunchOrder[boss->attackVariant][boss->stepCount]);
            }
            break;
        case 110:
            if ((BossFinalHand_AreBothAtPhase(boss, 2U) << 0x18) != 0) {
                if (++boss->stepCount <= 2U) {
                    boss->timer = 0x1E;
                    boss->phase = 0x64;
                } else {
                    boss->phase = 0x1FE;
                    boss->timer = 0x3C;
                }
            }
            break;
        case 500:
            if ((BossFinalHand_AreBothAtPhase(boss, 0U) << 0x18) != 0) {
                boss->phase = 1000;
            }
            break;
        case 510:
            if (--boss->timer == 0) {
                boss->phase = 1000;
            }
            break;
        case 1000:
            BossFinalHand_SetMode(boss, 0U, 5);
            BossFinalHand_SetMode(boss, 1U, 5);
            BossFinal_BeginDefeatWait(boss);
            break;
    }
}

void BossFinal_AttackDefeatHold(BossFinalRobo *boss)
{
    switch (boss->phase) {
        case 0:
            break;
        case 10:
            if (--boss->timer == 0) {
                boss->phase = 0x14;
                BossFinalHand_SetMode(boss, 0, 10);
                BossFinalHand_SetMode(boss, 1, 10);
            }
            break;
        case 20:
            break;
        case 100:
            boss->timer = 1;
            boss->phase = 0;
            boss->attackId = 0;
            break;
    }
}

void BossFinal_InitOrbs(BossFinalRobo *boss)
{
    SpriteInstance *s;
    u8 i;

    u8 *vram = boss->vramOrbs = VramHeap_Acquire(0x74U);
    for (i = 0; i < 3; i++) {
        s = &boss->sprOrbs[i];
        s->tiles = vram;
        s->animId = ANIMATION_BOSS_FINAL_PROJ;
        s->variant = 0;
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(20);
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;
        s->frameFlags = 0x1000;
        boss->orbs[i].qPos.x = Q(0x678);
        boss->orbs[i].qPos.y = Q(0x160);
        s->x = I(boss->orbs[i].qPos.x) - gCameraState.x;
        s->y = I(boss->orbs[i].qPos.y) - gCameraState.y;
        SpriteAnim_Step(s);
        boss->orbs[i].state = 0;
        boss->orbs[i].flickerFrames = 1;
        vram += 0x480;
    }
}

void BossFinal_DrawOrbs(BossFinalRobo *boss)
{
    SpriteInstance *s;
    u8 i;

    for (i = 0; i < ARRAY_COUNT(boss->orbs); i++) {
        if (boss->orbs[i].state != 0) {
            s = &boss->sprOrbs[i];
            s->x = I(boss->orbs[i].qPos.x) - gCameraState.x;
            s->y = I(boss->orbs[i].qPos.y) - gCameraState.y;

            if (boss->orbs[i].flickerFrames != 0) {
                if (boss->orbs[i].flickerFrames & 1) {
                    SpriteAnim_Step(s);
                    SpriteDraw_Emit(s);
                }
                boss->orbs[i].flickerFrames -= 1;
            } else {
                SpriteAnim_Step(s);
                SpriteDraw_Emit(s);
            }
        }
    }
}

bool8 BossFinal_IsSpawnPointBlocked(BossFinalRobo *boss)
{
    bool8 result = FALSE;
    u8 i;

    if ((boss->orbs[0].state != 0) && (boss->orbs[1].state != 0) && (boss->orbs[2].state != 0)) {
        return result;
    }

    for (i = 0; i < ARRAY_COUNT(boss->orbs); i++) {
        if (boss->orbs[i].state != 0) {
            s32 x = boss->orbs[i].qPos.x - boss->qPos.x;
            s32 y = boss->orbs[i].qPos.y + Q(32);
            y -= boss->qPos.y;
            if (Sqrt(SQUARED(x) + SQUARED(y)) < Q(24)) {
                result = TRUE;
                break;
            }
        }
    }
    return result;
}

void BossFinal_SpawnOrb(BossFinalRobo *boss)
{
    SpriteInstance *s;
    u16 launchAngle;
    u32 angleSector;
    u8 i;

    for (i = 0; i < ARRAY_COUNT(boss->orbs); i++) {
        if (boss->orbs[i].state == 0) {
            boss->orbs[i].state = 1;
            boss->orbs[i].contactTimer = 0;
            boss->orbs[i].flickerFrames = 30;
            boss->orbs[i].qPos.x = boss->qPos.x;
            boss->orbs[i].qPos.y = boss->qPos.y;
            boss->orbs[i].qPos.y -= Q(32);
            launchAngle = (u32)LCG_NEXT_U32() & 0x3FF;
            angleSector = launchAngle >> 7;
            switch (angleSector) {
                case 0:
                case 3:
                case 4:
                case 7:
                    boss->orbs[i].angle = launchAngle;
                    break;
                case 1:
                case 5:
                    boss->orbs[i].angle = launchAngle - 0x80;
                    break;
                case 2:
                case 6:
                    boss->orbs[i].angle = launchAngle + 0x80;
                    break;
            }

            boss->orbs[i].qSpeed = kBossFinalOrbSpeeds[boss->orbSpeedIndex];
            boss->orbs[i].qVelX = (COS(boss->orbs[i].angle) * boss->orbs[i].qSpeed) / 0x4000;
            boss->orbs[i].qVelY = (SIN(boss->orbs[i].angle) * boss->orbs[i].qSpeed) / 0x4000;
            s = &boss->sprOrbs[i];
            s->animId = ANIMATION_BOSS_FINAL_PROJ;
            s->variant = 0;
            m4aSongNumStart(SFX_FINAL_BOSS_ORB);

            if (++boss->orbSpeedIndex >= 3) {
                boss->orbSpeedIndex = 0;
            }

            i = ARRAY_COUNT(boss->orbs);
        }
    }
}

void BossFinal_UpdateOrbs(BossFinalRobo *boss)
{
    u8 i;
    u8 touchMask;
    s32 qBottomY;
    SpriteInstance *s;
    s32 qWorldDX, qWorldDY;
    PlayerActor *player, *partner;

    for (i = 0; i < 3; i++) {
        s = &boss->sprOrbs[i];
        switch (boss->orbs[i].state) {
            case 0: {
            } break;

            case 1: {
                qWorldDX = boss->orbs[i].qPos.x;
                qWorldDY = boss->orbs[i].qPos.y;
                boss->orbs[i].qPos.x += boss->orbs[i].qVelX;
                boss->orbs[i].qPos.y += boss->orbs[i].qVelY;
                BossFinalOrb_CollideWithOrbs(boss, i);
                qWorldDX -= boss->orbs[i].qPos.x;
                qWorldDY -= boss->orbs[i].qPos.y;
                qBottomY = boss->orbs[i].qPos.y + Q(s->hitboxSlots[0].bounds.yMax);
                BossFinalOrb_CollideScreenEdges(boss, &boss->orbs[i]);
                if (boss->orbs[i].flickerFrames == 0) {
                    touchMask = BossFinal_CollideSolidCarryPlayers(s, boss->orbs[i].qPos.x, boss->orbs[i].qPos.y, qWorldDX, qWorldDY);
                    player = boss->playerPair[0];
                    if (EntitiesManager_IsPlayerOutOfLocalPlay(player) == 0) {
                        if (1 & touchMask) {
                            if (((s32)(boss->orbs[i].qPos.y >> 8) <= 32) && (player->hurtGraceFrames == 0) && (boss->lives != 0)) {
                                Player_InflictDamage(player);
                            }
                        } else if ((player->qWorldY > qBottomY) && (boss->lives != 0)) {
                            Player_HurtOnSpriteHitbox(s, I(boss->orbs[i].qPos.x), I(boss->orbs[i].qPos.y), 0, player);
                        }
                    }
                    {
                        partner = boss->playerPair[1];
                        if ((EntitiesManager_IsPlayerOutOfLocalPlay(partner) == 0) && !(2 & touchMask) && (partner->qWorldY > qBottomY) && (boss->lives != 0)) {
                            Player_HurtOnSpriteHitbox(s, I(boss->orbs[i].qPos.x), I(boss->orbs[i].qPos.y), 0, partner);
                        }
                    }
                }

                if (boss->orbs[i].contactTimer != 0) {
                    boss->orbs[i].contactTimer += 1;
                    if (boss->orbs[i].contactTimer != 0xB4) {
                        if (boss->orbs[i].contactTimer == 0xF0) {
                            if (1 & touchMask) {
                                player = boss->playerPair[0];
                                if (EntitiesManager_IsPlayerOutOfLocalPlay(player) == 0) {
                                    Player_InflictDamage(player);
                                }
                            }
                            if (2 & touchMask) {
                                partner = boss->playerPair[1];
                                if (EntitiesManager_IsPlayerOutOfLocalPlay(partner) == 0) {
                                    Player_InflictDamage(partner);
                                }
                            }
                            boss->orbs[i].state = 0x64;
                        }
                    }
                }
                if (touchMask != 0) {
                    if (boss->orbs[i].contactTimer == 0) {
                        boss->orbs[i].contactTimer = 1;
                    }
                } else {
                    boss->orbs[i].contactTimer = touchMask;
                }
            } break;

            case 100: {
                boss->orbs[i].contactTimer = 0x1E;
                boss->orbs[i].state = 0x6E;
                boss->orbs[i].flickerFrames = 0;
                m4aSongNumStart(SFX_ELECTRIC_ARC);
                s->animId = ANIMATION_BOSS_FINAL_EXPLOSION;
                s->variant = 0;
                for (touchMask = 0; touchMask < ARRAY_COUNT(boss->playerPair); touchMask++) {
                    player = boss->playerPair[touchMask];
                    if ((player->moveState & MOVE_FLAG_ON_ENTITY) && (player->touchedSprite == s)) {
                        player->moveState &= ~MOVE_FLAG_ON_ENTITY;
                        player->touchedSprite = NULL;
                    }
                }
            } break;

            case 110: {
                if (--boss->orbs[i].contactTimer == 0) {
                    boss->orbs[i].state = 0;
                }
            } break;
        }
    }
}

void BossFinalOrb_Reflect(BossFinalOrb *strc194, u8 param1)
{
    u16 newAngle = strc194->angle;

    switch (param1) {
        case 0:
            if (newAngle >= 0x300) {
                newAngle = 0x400 - newAngle;
            } else {
                newAngle = 0x400 - newAngle;
            }
            break;
        case 1:
            if (newAngle >= 0x100) {
                newAngle = 0x400 - newAngle;
            } else {
                newAngle = 0x400 - newAngle;
            }
            break;
        case 2:
            if (newAngle >= 0x200) {
                newAngle = 0x600 - newAngle;
            } else {
                newAngle = 0x200 - newAngle;
            }
            break;
        case 3:
            if (newAngle >= 0x300) {
                newAngle = 0x600 - newAngle;
            } else {
                newAngle = 0x200 - newAngle;
            }
            break;
    }
    strc194->angle = newAngle & 0x3FF;
    strc194->qVelX = (strc194->qSpeed * COS(strc194->angle)) / 0x4000;
    strc194->qVelY = (strc194->qSpeed * SIN(strc194->angle)) / 0x4000;
}

s32 BossFinalOrb_CollideScreenEdges(BossFinalRobo *boss, BossFinalOrb *strc194)
{
    s16 unusedS16;
    s32 bounceResult;
    u16 screenY;
    u16 screenX;

    bounceResult = 0;
    screenX = ((s32)strc194->qPos.x >> 8) - gCameraState.x;
    screenY = ((s32)strc194->qPos.y >> 8) - gCameraState.y;
    if (((s32)(screenY << 0x10) <= 0) && ((u32)strc194->angle > 0x200U)) {
        BossFinalOrb_Reflect(strc194, 0U);
        bounceResult = 1;
    }
    if (((s32)(s16)(((s32)strc194->qPos.y >> 8) + 8) > 0xBF) && ((u32)strc194->angle <= 0x1FFU)) {
        if (bounceResult == 0) {
            BossFinalOrb_Reflect(strc194, 1U);
            bounceResult = 2;
            goto block_7;
        }
        goto block_12;
    }
block_7:
    if (bounceResult == 0) {
        if (((s32)(s16)screenY > 0xB3) || (unusedS16 = (s16)screenX, ((s32)unusedS16 <= -0x14)) || ((s32)unusedS16 > 0x103)) {
            strc194->state = 0;
            bounceResult = 3;
        }
    } else {
    block_12:
        m4aSongNumStart(0x238U);
    }
    return bounceResult;
}

// TODO: Fake-match!
bool32 BossFinalOrb_CollideWithOrbs(BossFinalRobo *boss, u8 orbIndex)
{
    bool32 didCollide = 0;
    u8 startIndices[4];
    s32 unusedS32;
    BossFinalOrb *otherOrb;
    BossFinalOrb *thisOrb;
    s32 qDiffY;
    s32 qOffsetX;
    s32 qOffsetY;
    u8 i;

    memcpy(&startIndices, &kBossFinalOrbCollideStart, sizeof(startIndices));

    thisOrb = &boss->orbs[orbIndex];
    for (i = startIndices[orbIndex]; i < 3; i++) {
        if (i != orbIndex) {
            otherOrb = &boss->orbs[i];
            if (otherOrb->state != 0) {
                u32 len;
#ifndef NON_MATCHING
                register s32 qDiffX asm("ip");
                register s32 qDiffXTemp asm("r1") = thisOrb->qPos.x;
                qDiffXTemp -= otherOrb->qPos.x;
                qDiffX = qDiffXTemp;
                asm("" ::"r"(qDiffXTemp));
#else
                s32 qDiffX = thisOrb->qPos.x - otherOrb->qPos.x;
#endif
                qDiffY = thisOrb->qPos.y - otherOrb->qPos.y;
                len = Sqrt(SQUARED(qDiffX) + SQUARED(qDiffY));
                if (I(len) < 20u) {
                    s32 qDX = (thisOrb->qPos.x - otherOrb->qPos.x);
                    s32 qDY = (thisOrb->qPos.y - otherOrb->qPos.y);

                    thisOrb->angle = Sprite_CalcVectorAngle(I(qDY), I(qDX));
                    otherOrb->angle = (thisOrb->angle + 0x200) & 0x3FF;
                    qDiffX = (thisOrb->qPos.x + otherOrb->qPos.x) / 2;
                    qDiffY = (thisOrb->qPos.y + otherOrb->qPos.y) / 2;
                    qOffsetX = ((COS(thisOrb->angle) * 11) / 0x40);
                    qOffsetY = ((SIN(thisOrb->angle) * 11) / 0x40);
                    thisOrb->qPos.x = qDiffX + (qOffsetX);
                    thisOrb->qPos.y = qDiffY + (qOffsetY);
                    thisOrb->qVelX = (COS(thisOrb->angle) * thisOrb->qSpeed) / 0x4000;
                    thisOrb->qVelY = (SIN(thisOrb->angle) * thisOrb->qSpeed) / 0x4000;
                    qOffsetX = (COS(otherOrb->angle) * 11) / 0x40;
                    qOffsetY = (SIN(otherOrb->angle) * 11) / 0x40;
                    otherOrb->qPos.x = qDiffX + qOffsetX;
                    otherOrb->qPos.y = qDiffY + (qOffsetY);
                    otherOrb->qVelX = (COS(otherOrb->angle) * otherOrb->qSpeed) / 0x4000;
                    otherOrb->qVelY = (SIN(otherOrb->angle) * otherOrb->qSpeed) / 0x4000;
                    didCollide = 1;
                }
            }
        }
    }

    if (didCollide != 0) {
        m4aSongNumStart(SFX_FINAL_BOSS_ORB);
    }

    return didCollide;
}

u8 BossFinalHand_FindApproachingOrb(BossFinalRobo *boss, s32 qThresholdX, u8 handIndex)
{
    BossFinalRobo *unusedBoss;
    BossFinalOrb *unusedOrb;
    u8 result = 0;
    u8 orbIndex;

    for (orbIndex = 0; orbIndex < 3; orbIndex++) {
        if (boss->orbs[orbIndex].state != 0) {
            if (handIndex == 0) {
                if (boss->orbs[orbIndex].qPos.x <= qThresholdX) {
                    if (boss->orbs[orbIndex].angle > 0x100) {
                        if (boss->orbs[orbIndex].angle < 0x300) {
                            result = 0x80 | orbIndex;
                            orbIndex = 3;
                        }
                    }
                }
            } else {
                if (boss->orbs[orbIndex].qPos.x >= qThresholdX) {
                    if ((u32)(u16)(boss->orbs[orbIndex].angle - Q(1)) > 0x200U) {
                        result = orbIndex | 0x80;
                        orbIndex = 3;
                    }
                }
            }
        }
    }

    return result;
}

void BossFinalHand_InitSprites(BossFinalRobo *boss)
{
    SpriteAffineParams *tf;
    SpriteInstance *s;

    boss->hands[0].qPos.x = Q(0x5C4);
    boss->hands[0].qPos.y = Q(0x98);
    BossFinalHand_SetMode(boss, 0U, 0U);
    boss->hands[1].qPos.x = Q(0x72C);
    boss->hands[1].qPos.y = Q(0x98);
    BossFinalHand_SetMode(boss, 1U, 0U);
    s = &boss->sprHands[0];
    tf = &boss->tfHands[0];
    s->tiles = VramHeap_Acquire(64);
    s->animId = ANIMATION_BOSS_FINAL_HAND;
    s->variant = 0;
    s->oamOrderBits = 0x500;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0x106A;
    s->x = I(boss->hands[0].qPos.x) - gCameraState.x;
    s->y = I(boss->hands[0].qPos.y) - gCameraState.y;
    tf->rotation = 0;
    tf->x = s->x;
    tf->y = s->y;
    tf->qScaleX = Q(1);
    tf->qScaleY = Q(1);
    SpriteAnim_Step(s);

    s = &boss->sprHands[1];
    tf = &boss->tfHands[1];
    s->tiles = VramHeap_Acquire(64);
    s->animId = ANIMATION_BOSS_FINAL_HAND;
    s->variant = 6;
    s->oamOrderBits = 0x500;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0x106B;
    s->x = I(boss->hands[1].qPos.x) - gCameraState.x;
    s->y = I(boss->hands[1].qPos.y) - gCameraState.y;
    tf->rotation = 0;
    tf->x = s->x;
    tf->y = s->y;
    tf->qScaleX = Q(1);
    tf->qScaleY = Q(1);
    SpriteAnim_Step(s);
}

void BossFinalHand_DrawAll(BossFinalRobo *boss)
{
    SpriteInstance *s;
    SpriteAffineParams *tf;
    s16 unusedS16A;
    s16 unusedS16B;

    s = boss->sprHands;
    tf = &boss->tfHands[0];
    s->x = I(boss->hands[0].qPos.x) - gCameraState.x;
    s->y = I(boss->hands[0].qPos.y) - gCameraState.y;
    tf->x = s->x;
    tf->y = s->y;
    SpriteXform_Apply(s, tf);
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
    s = &boss->sprHands[1];
    tf = &boss->tfHands[1];
    s->x = I(boss->hands[1].qPos.x) - gCameraState.x;
    s->y = I(boss->hands[1].qPos.y) - gCameraState.y;
    tf->x = s->x;
    tf->y = s->y;
    SpriteXform_Apply(s, tf);
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void BossFinalHand_AssignTargets(BossFinalRobo *boss, u8 param1, u8 param2)
{
    switch (param1) {
        case 0:
            if (param2 < 2) {
                boss->hands[0].targetPlatform = param2 | 0x80;
                boss->hands[1].phase = 0x3E8;
            } else {
                boss->hands[1].targetPlatform = param2 | 0x80;
                boss->hands[0].phase = 0x3E8;
            }
            break;
        case 1:
            switch (param2) {
                case 0:
                    boss->hands[0].targetPlatform = 0x80;
                    boss->hands[1].targetPlatform = 0x82;
                    break;
                case 1:
                    boss->hands[0].targetPlatform = 0x80;
                    boss->hands[1].targetPlatform = 0x83;
                    break;
                case 2:
                    boss->hands[0].targetPlatform = 0x81;
                    boss->hands[1].targetPlatform = 0x82;
                    break;
                case 3:
                    boss->hands[0].targetPlatform = 0x81;
                    boss->hands[1].targetPlatform = 0x83;
                    break;
            }
            break;
        case 10:
            boss->hands[0].targetPlatform = 0;
            boss->hands[1].targetPlatform = 0;
            boss->hands[0].phase = 0x14;
            boss->hands[1].phase = 0x14;
            break;
        case 20:
            boss->hands[0].phase = 0x12C;
            boss->hands[1].phase = 0x12C;
            break;
    }
}

u8 BossFinalHand_AreBothAtPhase(BossFinalRobo *boss, u8 param1)
{
    u16 unusedU16A;
    u16 unusedU16B;
    u8 result;

    result = 0;
    switch (param1) { /* irregular */
        case 0:
            if ((boss->hands[0].phase == 0x3E8) && (boss->hands[1].phase == boss->hands[0].phase)) {
                result = 1;
            }
            break;
        case 1:
            if ((boss->hands[0].phase == 0x15E) && (boss->hands[1].phase == boss->hands[0].phase)) {
                result = 1;
            }
            break;
        case 2:
            if ((boss->hands[0].phase == 0x6E) && (boss->hands[1].phase == 0x6E)) {
                result = 1;
            }
            break;
    }

    return result;
}

void BossFinalHand_StartPunchAtPlayer(BossFinalRobo *boss, u8 param1)
{
    BossFinalAimVector toPlayer;
    BossFinalAimVector unusedVec;

    s16 unusedS16;
    s32 qDY;
    s32 unusedS32;
    s32 qDX;
    u16 unusedU16;
    SpriteInstance *s2;
    BossFinalHand *hand = &boss->hands[param1];
    PlayerActor *p = boss->playerPair[0];
    toPlayer.dx = (I(p->qWorldX) - I(hand->qPos.x));
    toPlayer.dy = (I(p->qWorldY) - I(hand->qPos.y));
    toPlayer.dz = 0;

    MathGeom_NormalizeVector(&toPlayer, 8U);
    hand->qVelocity.x = toPlayer.dx;
    hand->qVelocity.y = toPlayer.dy;
    qDX = p->qWorldX - hand->qPos.x;
    qDY = p->qWorldY - hand->qPos.y;
    hand->lungeDistance = Sqrt(SQUARED(qDX) + SQUARED(qDY));
    hand->qStep = (hand->lungeDistance >> 4);
    hand->lungeProgress = 0;
    hand->timer = 0xA;
    hand->phase = 0xC8;

    s2 = &boss->sprHands[1];
    if (param1 != 0) {
#ifndef NON_MATCHING // TODO: Fake-match
        asm("" :: "r"(param1), "r"(hand), "r"(boss));
#endif
        s2->oamOrderBits = 0x4C0;
    } else {
        s2->oamOrderBits = 0x500;
    }
}

void BossFinalHand_SetMode(BossFinalRobo *boss, u8 handIndex, u8 mode)
{
    boss->hands[handIndex].qVelocity.x = 0;
    boss->hands[handIndex].qVelocity.y = 0;
    boss->hands[handIndex].timer = 1;
    boss->hands[handIndex].phase = 0;
    boss->hands[handIndex].mode = mode;
    boss->hands[handIndex].targetOrb = 0;
    boss->hands[handIndex].isHurtful = 1;
}

void BossFinalHand_HurtPlayersBelow(BossFinalRobo *boss, u8 handIndex);
void BossFinalHand_UpdateAll(BossFinalRobo *boss)
{
    u8 i;
    BossFinalHand *strc144;
    SpriteInstance *s;
    s32 qHandY;
    s32 qHandX;
    BossFinalRobo *boss2;
    u8 playerIndex;

    for (i = 0; i < ARRAY_COUNT(boss->hands); i++) {
        boss->handSlamActive = 0;
        strc144 = &boss->hands[i];
        kBossFinalHandModeTable[strc144->mode](boss, i);
        if ((kBossFinalHandModeTable[strc144->mode] == BossFinalHand_ModeClapPlayer) && (strc144->grabCount != 0)
            && (boss->playerPair[0]->stateFn != BossFinalPlayer_CbCaughtHold)) {
            strc144->grabCount = 0;
        }

        if ((strc144->isHurtful != 0) && (boss->lives != 0)) {
            if (boss->handSlamActive != 0) {
                BossFinalHand_HurtPlayersBelow(boss, (u8)i);
            } else {
#ifndef NON_MATCHING
                // TODO: Fake-match
                s = (SpriteInstance *)((u32)(i * sizeof(SpriteInstance)) + (u32)boss);
                s = (SpriteInstance *)((u8 *)s + 0x278);
#else
                s = &boss->sprHands[i];
#endif
                qHandX = strc144->qPos.x;
                qHandY = strc144->qPos.y;
                boss2 = TASK_PAYLOAD(gRunningTask);
                playerIndex = 0;
                do {
                    PlayerActor *p = boss2->playerPair[playerIndex];
                    if (EntitiesManager_IsPlayerOutOfLocalPlay(p) == 0) {
                        if (p->moveState & MOVE_FLAG_ON_ENTITY) {
                            if ((p->touchedSprite == &boss2->sprFloatPlates[0]) || (p->touchedSprite == &boss2->sprFloatPlates[1])
                                || (p->touchedSprite == &boss2->sprFloatPlates[2]) || (p->touchedSprite == &boss2->sprFloatPlates[3])) {
#ifndef NON_MATCHING
                                // TODO: Fake-match
                                asm("" :: "r"(s));
#endif
                                Player_HurtOnSpriteHitbox(s, qHandX >> 8, qHandY >> 8, 0, p);
                            }
                        } else {
#ifndef NON_MATCHING
                            // TODO: Fake-match
                            asm("" :: "r"(s));
#endif
                            Player_HurtOnSpriteHitbox(s, qHandX >> 8, qHandY >> 8, 0, p);
                        }
                    }
                    playerIndex++;
                } while (playerIndex < ARRAY_COUNT(boss2->playerPair));
            }
        }

        BossFinalHand_SetHitbox(&boss->sprHands[i], &boss->tfHands[i], 0U, i);
    }
}

void BossFinalHand_ModeDeflectOrbs(BossFinalRobo *boss, u8 param1)
{
    BossFinalHand *hand;
    s32 absDY;
    u8 orbRef;
    s32 absDX;
    s32 qTargetX;
    s32 deflected;

    hand = &boss->hands[param1];
    deflected = 0;
    switch (hand->phase) {
        case 0:
            if (param1 == 0) {
                qTargetX = hand->qPos.x + Q(50);
            } else {
                qTargetX = hand->qPos.x - Q(50);
            }
            orbRef = BossFinalHand_FindApproachingOrb(boss, qTargetX, param1);
            if (orbRef != 0) {
                hand->targetOrb = orbRef;
                hand->phase = 10;
            }
            break;
        case 10:
            orbRef = 0x7F & hand->targetOrb;
            if (boss->orbs[orbRef].state == 0) {
                hand->targetOrb = 0;
                hand->timer = 0x3C;
                hand->phase = 0x14;
            } else {
                if (boss->orbs[orbRef].qPos.y > hand->qPos.y) {
                    boss->hands[param1].qVelocity.y = +Q(2);
                } else {
                    boss->hands[param1].qVelocity.y = -Q(2);
                }
                hand->qPos.y += hand->qVelocity.y;
                absDX = hand->qPos.x - boss->orbs[orbRef].qPos.x;
                absDX = ABS(absDX) >> 8;
                absDY = hand->qPos.y - boss->orbs[orbRef].qPos.y;
                absDY = (ABS(absDY) >> 8);
                if (((absDX) < 0x10) && (absDY < 0x20)) {
                    BossFinalOrb_Reflect(&boss->orbs[orbRef], (u8)(param1 + 2));
                    deflected = 1;
                }
                if (deflected != 0) {
                    m4aSongNumStart(SFX_FINAL_BOSS_ORB);
                    hand->targetOrb = 0;
                    hand->timer = 0x3C;
                    hand->phase = 0x14;
                }
            }
            break;
        case 20:
            if (--hand->timer == 0) {
                hand->phase = 0;
            }
            break;
    }
}

void BossFinalHand_ModeSmashPlatform(BossFinalRobo *boss, u8 param1)
{
    BossFinalHand *hand;
    SpriteInstance *spr;
    SpriteAffineParams *tf;
    s32 randomPick;
    s32 platformIndex;
    s32 qScratch;
    s32 qDeltaY;
    s32 absDYPlatform;
    s32 rotationDone;

    hand = &boss->hands[param1];
    spr = &boss->sprHands[param1];
    tf = &boss->tfHands[param1];
    rotationDone = 0;
    switch (hand->phase) {
        case 0: {
            hand->qVelocity.y = -Q(2);
            hand->targetPlatform = 0;
            hand->phase = 10;
        } break;

        case 10: {
            if (param1 == 0) {
                if (tf->rotation != 0x100) {
                    tf->rotation = (tf->rotation + 0x10) & 0x3FF;
                }
            } else {
                if (tf->rotation != 0x300) {
                    tf->rotation = (tf->rotation - 0x10) & 0x3FF;
                }
            }
            {
                qScratch = boss->qPos.y - Q(64);
                hand->qPos.y += hand->qVelocity.y;
                if (hand->qPos.y > qScratch) {
                    return;
                }
                if (param1 == 0) {
                    hand->qVelocity.x = +Q(2);
                } else {
                    hand->qVelocity.x = -Q(2);
                }
                hand->phase = 20;
            }
        } break;

        case 20: {
            hand->qPos.x += hand->qVelocity.x;
            if (param1 == 0) {
                if (hand->qVelocity.x >= 0) {
                    if (hand->qPos.x >= 0x66800) {
                        hand->qPos.x = 0x66800;
                        hand->qVelocity.x = -hand->qVelocity.x;
                    }
                } else {
                    if (hand->qPos.x <= 0x61400) {
                        hand->qPos.x = 0x61400;
                        hand->qVelocity.x = -hand->qVelocity.x;
                    }
                }
            } else if (hand->qVelocity.x >= 0) {
                if (hand->qPos.x >= 0x6DC00) {
                    hand->qPos.x = 0x6DC00;
                    hand->qVelocity.x = -hand->qVelocity.x;
                }
            } else {
                if (hand->qPos.x <= 0x68800) {
                    hand->qPos.x = 0x68800;
                    hand->qVelocity.x = -hand->qVelocity.x;
                }
            }

            if (0x80 & hand->targetPlatform) {
                platformIndex = hand->targetPlatform & 0x7F;
                qScratch = boss->platforms[platformIndex].qPos.x - hand->qPos.x;
                qScratch = I(ABS(qScratch));
                if (qScratch <= 1) {
                    hand->qPos.x = boss->platforms[platformIndex].qPos.x;
                    hand->timer = 0x1E;
                    hand->phase = 30;
                    hand->qVelocity.y = 0x600;
                }
            }
        } break;
        case 30: {
            if (--hand->timer == 0) {
                hand->phase = 100;
            }
        } break;
        case 100: {
            qDeltaY = hand->qPos.y;
            hand->qPos.y += hand->qVelocity.y;
            qDeltaY -= hand->qPos.y;
            BossFinalHand_SetHitbox(spr, tf, 1U, param1);
            BossFinal_CollideSolidCarryPlayers(spr, hand->qPos.x, hand->qPos.y, 0, qDeltaY);
            boss->handSlamActive = 1;
            platformIndex = hand->targetPlatform & 0x7F;
            if (boss->platforms[platformIndex].qSpeedY <= 0) {
                absDYPlatform = ((boss->hands[param1].qPos.y) - (boss->platforms[platformIndex].qPos.y));
                absDYPlatform = I(ABS(absDYPlatform));
                if (absDYPlatform < 20) {
                    boss->platforms[platformIndex].qSpeedY = boss->hands[param1].qVelocity.y;
                    boss->platforms[platformIndex].phase = 100;
                    m4aSongNumStart(SFX_FINAL_BOSS_SMASH_PLATFORM);
                }
            }
            if ((s32)hand->qPos.y >= 0xF400) {
                hand->qVelocity.y = -Q(1.5);
                randomPick = LCG_NEXT_U32() & 3;
                hand->timer = kBossFinalHandPauseFrames[randomPick];
                hand->phase = 110;
            }
        } break;
        case 110: {
            BossFinalHand_SetHitbox(spr, tf, 1U, param1);
            if (--hand->timer == 0) {
                hand->phase = 120;
                hand->isHurtful = 1;
            }
        } break;
        case 120: {
            qDeltaY = hand->qPos.y;
            hand->qPos.y += hand->qVelocity.y;
            qDeltaY -= hand->qPos.y;
            BossFinalHand_SetHitbox(spr, tf, 1U, param1);
            BossFinal_CollideSolidCarryPlayers(spr, hand->qPos.x, hand->qPos.y, 0, qDeltaY);
            boss->handSlamActive = 1;
            qScratch = boss->qPos.y - Q(64);
            if (hand->qPos.y <= qScratch) {
                BossFinal_ReleaseRidersFromSprite(spr, hand->qPos.x, hand->qPos.y, hand->qPos.y);
                hand->isHurtful = 0;
                hand->phase = 200;
            }
        } break;
        case 200:
            if (param1 == 0) {
                tf->rotation = (tf->rotation - 0x10) & 0x3FF;
                if (tf->rotation == 0x100) {
                    rotationDone = 1;
                }
            } else {
                tf->rotation = (tf->rotation + 0x10) & 0x3FF;
                if (tf->rotation == 0x300) {
                    rotationDone = 1;
                }
            }

            if (rotationDone != 0) {
                hand->timer = 0x1E;
                hand->phase = 210;
                break;
            }
            break;
        case 210: {
            if (--hand->timer == 0) {
                hand->phase = 1000;
            }
        } break;
        case 300: {
            if (param1 == 0) {
                hand->qVelocity.x = -Q(2);
            } else {
                hand->qVelocity.x = +Q(2);
            }
            hand->phase = 310;
        } break;
        case 310: {
            hand->qPos.x += hand->qVelocity.x;
            if (param1 == 0) {
                if (hand->qPos.x <= 0x61400) {
                    hand->qPos.x = 0x61400;
                    hand->phase = 320;
                }
            } else if (hand->qPos.x >= 0x6DC00) {
                hand->qPos.x = 0x6DC00;
                hand->phase = 320;
            }
        } break;
        case 320: {
            if (param1 == 0) {
                tf->rotation = (tf->rotation - 0x10) & 0x3FF;
            } else {
                tf->rotation = (tf->rotation + 0x10) & 0x3FF;
            }
            if (tf->rotation == 0) {
                hand->isHurtful = 1;
                hand->phase = 350;
            }
        } break;

        case 350:
            break;

        case 1000:
            break;
    }
}

void BossFinalHand_ModeClapPlayer(BossFinalRobo *boss, u8 param1)
{
    PlayerActor *p;
    s32 unusedS32A;
    SpriteInstance grabHitbox;
    PlayerActor *player;
    s32 qNewX;
    s32 qPrevX;
    s32 unusedS32B;
    s32 reachedEnd;
    BossFinalHand *hand = &boss->hands[param1];

    reachedEnd = 0;
    switch (hand->phase) {
        case 0: {
            hand->qVelocity.x = 0;
            hand->qVelocity.y = 0;
            hand->grabCount = 0;
            hand->qStep = 0;
            hand->timer = 0x79;
            hand->phase = 10;
        } break;

        case 10: {
            hand->qVelocity.y += hand->qStep;
            if (hand->qVelocity.y < 0) {
                if (hand->qVelocity.y <= -Q(2)) {
                    hand->qVelocity.y = -Q(2);
                }
            } else {
                if (hand->qVelocity.y >= +Q(2)) {
                    hand->qVelocity.y = +Q(2);
                }
            }

            reachedEnd = hand->qPos.y + hand->qVelocity.y;
            hand->qPos.y = reachedEnd;

            if (--hand->timer == 0) {
                if (param1 == 0) {
                    hand->qVelocity.x = +Q(4);
                } else {
                    hand->qVelocity.x = -Q(4);
                }
                hand->phase = 100;
                hand->isHurtful = 0;
                return;
            }
            if ((hand->timer % 10) == 0) {
                player = boss->playerPair[0];
                if (hand->qPos.y > player->qWorldY - Q(16)) {
                    hand->qStep = -0x40;
                } else {
                    hand->qStep = +0x40;
                }
            }
        } break;

        case 100: {
            qPrevX = hand->qPos.x;
            qNewX = qPrevX + hand->qVelocity.x;
            hand->qPos.x = qNewX;
            if (param1 == 0) {
                if (qNewX >= Q(1640)) {
                    hand->qPos.x = Q(1640);
                    reachedEnd = 1;
                }
            } else {
                unusedS32B = Q(1672);
                if (qNewX <= Q(1672)) {
                    hand->qPos.x = Q(1672);
                    reachedEnd = 1;
                }
            }
            qPrevX -= hand->qPos.x;
            BossFinal_CollideSolidCarryPlayers(&boss->sprHands[param1], hand->qPos.x, hand->qPos.y, qPrevX, 0);
            if (reachedEnd != 0) {
                hand->phase = 200;
                if (param1 != 0) {
                    BossFinal_ReleaseNonPlatformRiders();
                    grabHitbox.hitboxSlots[0].index = 0;
                    grabHitbox.hitboxSlots[0].bounds.xMin = -16;
                    grabHitbox.hitboxSlots[0].bounds.yMin = -16;
                    grabHitbox.hitboxSlots[0].bounds.xMax = 16;
                    grabHitbox.hitboxSlots[0].bounds.yMax = 30;
                    player = boss->playerPair[0];
                    if (player->hurtGraceFrames == 0) {
                        p = player;
                        if (Player_HitboxOverlapsSprite(&grabHitbox, I(boss->qPos.x), I(hand->qPos.y), 0, player, 0) != 0) {
                            hand->grabCount = 1;
                            BossFinal_ScriptPlayers(0xA0U);
                            BossFinalPlayer_EnterCaughtHold(player);
                            player->qWorldX = boss->qPos.x;
                            player->qWorldY = hand->qPos.y;
                        }
                    }
                    m4aSongNumStart(SFX_FINAL_BOSS_CLAP_A);
                }
            }
        } break;

        case 200: {
            if (param1 != 0) {
                BossFinalHand *otherHand = hand - 1;
                if (otherHand->phase == 0xC8) {
                    if (hand->grabCount != 0) {
                        otherHand->phase = hand->phase = 300;
                    } else {
                        otherHand->phase = hand->phase = 500;
                    }
                    hand->qVelocity.x = -hand->qVelocity.x;
                    otherHand->qVelocity.x = -otherHand->qVelocity.x;
                }
            }
        } break;

        case 300: {
            hand->qVelocity.y = -Q(8);
            hand->grabCount = 4;
            hand->phase = 310;
        } break;

        case 310: {
            hand->qPos.y += hand->qVelocity.y;
            hand->qVelocity.y += Q(0.50);
            if ((param1 != 0) && (hand->grabCount != 0)) {
                player = boss->playerPair[0];
                player->qWorldY = hand->qPos.y;
            }
            if ((hand->qPos.y >= Q(176)) && (hand->qVelocity.y >= 0)) {
                hand->qPos.y = Q(176);
                hand->timer = 0x1E;
                hand->phase = 320;
                if (param1 != 0) {
                    m4aSongNumStart(SFX_FINAL_BOSS_CLAP_B);
                    ScreenShake_Start(0x800U, 0x20U, 0U, -1U, 0x91);
                }
            }
        } break;

        case 320: {
            if (--hand->timer == 0) {
                if (hand->grabCount != 0) {
                    hand->grabCount--;
                }

                if (hand->grabCount <= 1U) {
                    if (param1 != 0) {
                        player = boss->playerPair[0];
                        if (hand->grabCount != 0) {
                            if ((player->hurtGraceFrames > 0) || (player->starPowerFrames > 0)) {
                                player->qLookShiftY = 0;
                                player->moveState &= ~MOVE_FLAG_ON_ENTITY;
                                player->touchedSprite = NULL;
                                PlayerState_AssignHandler(player, Player_StartHurtKnockback);
                                player->hurtGraceFrames = DURATION_FRAMES(0, 2);
                            } else {
                                Player_TakeDamage(player);
                            }
                        }
                    }
                    hand->phase = 500;
                    hand->isHurtful = 1;
                } else {
                    hand->qVelocity.y = -Q(10);
                    hand->phase = 310;
                }
            }
        } break;

        case 500: {
            hand->qPos.x += hand->qVelocity.x;
            if (param1 == 0) {
                if (hand->qPos.x <= Q(1556)) {
                    hand->qPos.x = Q(1556);
                    reachedEnd = 1;
                }
            } else {
                if (hand->qPos.x >= Q(1756)) {
                    hand->qPos.x = Q(1756);
                    reachedEnd = 1;
                }
            }

            if (reachedEnd != 0) {
                hand->phase = 1000;
            }
        } break;
    }
}

void BossFinalHand_ModePunch(BossFinalRobo *boss, u8 param1)
{
    BossFinalAimVector aimVec;
    SpriteInstance *s;
    s32 qOffsetX;
    s32 qOffsetY;
    BossFinalHand *hand = &boss->hands[param1];
    SpriteAffineParams *tf = &boss->tfHands[param1];
    s32 doneMask = 0;
    switch (hand->phase) {
        case 0x0: {
            switch (param1) {
                case 0: {
                    s = &boss->sprHands[0];
                    s->animId = kBossFinalLeftHandAnimPairs[1][0];
                    s->variant = kBossFinalLeftHandAnimPairs[1][1];
                } break;
                case 1: {
                    s = &boss->sprHands[1];
                    s->animId = kBossFinalRightHandAnimPairs[1][0];
                    s->variant = kBossFinalRightHandAnimPairs[1][1];
                } break;
            }
            if (param1 == 0) {
                aimVec.dx = (0x630 - I(hand->qPos.x));
            } else {
                aimVec.dx = (0x6C0 - I(hand->qPos.x));
            }
            aimVec.dy = (0x60 - I(hand->qPos.y));
            aimVec.dz = 0;
            MathGeom_NormalizeVector((void *)&aimVec, 8U);
            hand->qVelocity.x = aimVec.dx * 2;
            hand->qVelocity.y = aimVec.dy * 2;
            hand->orbitAngle = 0x300U;
            hand->phase = 10;
        } break;

        case 10: {
            hand->qPos.x += hand->qVelocity.x;
            hand->qPos.y += hand->qVelocity.y;
            if (hand->qPos.y <= Q(96)) {
                hand->isHurtful = 0;
                hand->timer = 10;
                hand->phase = 20;
            }
            if (param1 == 0) {
                if (tf->rotation == 0x100) {
                    return;
                }
                tf->rotation = (tf->rotation + 0x10) & 0x3FF;
                break;
            } else {
                if (tf->rotation == 0x300) {
                    return;
                }
                tf->rotation = (tf->rotation - 0x10) & 0x3FF;
            }
        } break;

        case 20: {
            if (--hand->timer == 0) {
                hand->timer = 0;
                hand->phase = 0x64U;
            }
        } break;

        case 100: {
            if (param1 == 0) {
                qOffsetX = (COS(hand->orbitAngle) * 24) / 0x40;
                qOffsetY = (SIN(hand->orbitAngle) * 24) / 0x40;
                hand->qPos.x = (0x63000 + qOffsetX);
                hand->qPos.y = (0x7800 + qOffsetY);
                hand->orbitAngle = ((hand->orbitAngle - 0x10) & 0x3FF);
            } else {
                qOffsetX = (COS(hand->orbitAngle) * 24) / 0x40;
                qOffsetY = (SIN(hand->orbitAngle) * 24) / 0x40;
                hand->qPos.x = Q(1728) + (qOffsetX);
                hand->qPos.y = Q(120) + (qOffsetY);
                hand->orbitAngle = ((hand->orbitAngle + 0x10) & 0x3FF);
            }
            hand->timer += 0x10;
            if (hand->timer >= 0x0800) {
                hand->phase = 110;
            }
        } break;
        case 110:
            break;
        case 200:
            if (--hand->timer == 0) {
                m4aSongNumStart(0x23DU);
                hand->phase = 210;
            }
            break;
        case 210:
            if (hand->lungeProgress < hand->lungeDistance) {
                hand->lungeProgress += hand->qStep;
                hand->qPos.x += (hand->qVelocity.x * hand->qStep) / 0x100;
                hand->qPos.y += (hand->qVelocity.y * hand->qStep) / 0x100;
            } else {
                doneMask = 1;
            }
            if (tf->qScaleX < 0x200) {
                tf->qScaleX += 0x10;
                tf->qScaleY += 0x10;
            } else {
                doneMask |= 2;
            }
            if ((s32)tf->qScaleX > 0x180) {
                BossFinalHand_SetHitbox(&boss->sprHands[param1], tf, 2U, param1);
                hand->isHurtful = 1;
            }
            if (doneMask != 3) {
                return;
            }
            hand->timer = 0xA;
            hand->phase = 220;
            break;

        case 220: {
            if (--hand->timer == 0) {
                hand->phase = 230;
                hand->isHurtful = 0;
            }
        } break;

        case 230:
            if (hand->lungeProgress > 0) {
                hand->lungeProgress -= hand->qStep;
                hand->qPos.x += (hand->qVelocity.x * -hand->qStep) / 0x100;
                hand->qPos.y += (hand->qVelocity.y * -hand->qStep) / 0x100;
            } else {
                doneMask = 1;
            }
            if (tf->qScaleX > 0x100) {
                tf->qScaleX -= 0x10;
                tf->qScaleY -= 0x10;
            } else {
                doneMask |= 2;
            }
            if (doneMask == 3) {
                hand->phase = 110;
            }
            break;

        case 300:
            if (param1 == 0) {
                aimVec.dx = (s16)(0x614 - I(hand->qPos.x));
            } else {
                aimVec.dx = (s16)(0x6DC - I(hand->qPos.x));
            }
            aimVec.dy = (s16)(0x98 - I(hand->qPos.y));
            aimVec.dz = 0;
            MathGeom_NormalizeVector(&aimVec, 8U);
            hand->qVelocity.x = aimVec.dx * 2;
            hand->qVelocity.y = aimVec.dy * 2;
            switch (param1) {
                case 0:
                    s = &boss->sprHands[0];
                    s->animId = kBossFinalLeftHandAnimPairs[3][0];
                    s->variant = kBossFinalLeftHandAnimPairs[3][1];
                    break;
                case 1:
                    s = &boss->sprHands[1];
                    s->animId = kBossFinalRightHandAnimPairs[3][0];
                    s->variant = kBossFinalRightHandAnimPairs[3][1];
                    break;
            }
            hand->isHurtful = 1;
            hand->phase = 310;
            break;

        case 310: {
            hand->qPos.x += hand->qVelocity.x;
            hand->qPos.y += hand->qVelocity.y;
            if (param1 == 0) {
                if (hand->qPos.x <= 0x61400) {
                    hand->phase = 0x3E8U;
                }
                if (tf->rotation != 0) {
                    tf->rotation = (tf->rotation - 0x10) & 0x3FF;
                }
            } else {
                if (hand->qPos.x >= 0x6DC00) {
                    hand->phase = 0x3E8U;
                }
                if (tf->rotation != 0) {
                    tf->rotation = (tf->rotation + 0x10) & 0x3FF;
                }
            }
        } break;
    }
}

void BossFinalHand_ModeGuardCockpit(BossFinalRobo *boss, u8 param1)
{
    BossFinalAimVector aimVec;
    BossFinalHand *hand;
    SpriteInstance *spr;
    SpriteAffineParams *tf;
    s32 unusedS32A;
    s32 unusedS32B;
    s32 unusedS32C;
    s32 unusedS32D;
    u16 newRotationLeft;
    u16 newRotationRight;
    BossFinalHand *otherHand;

    hand = &boss->hands[param1];
    tf = &boss->tfHands[param1];
    switch (hand->phase) { /* switch 1; irregular */
        case 0:
            if (param1 == 0) {
                aimVec.dx = (I(boss->qPodPos.x) - 32) - I(hand->qPos.x);
            } else {
                aimVec.dx = (I(boss->qPodPos.x) + 32) - I(hand->qPos.x);
            }
            aimVec.dy = (I(boss->qPodPos.y) - I(hand->qPos.y));
            aimVec.dz = 0;
            MathGeom_NormalizeVector(&aimVec, 8U);
            hand->qVelocity.x = aimVec.dx * 2;
            hand->qVelocity.y = aimVec.dy * 2;
            hand->phase = 10;
            break;
        case 10:
            hand->qPos.x += hand->qVelocity.x;
            hand->qPos.y += hand->qVelocity.y;
            if (param1 == 0) {
                if ((s32)(boss->qPodPos.x - Q(32)) <= hand->qPos.x) {
                    hand->phase = 0x14;
                }
            } else if ((s32)(boss->qPodPos.x + Q(32)) >= hand->qPos.x) {
                hand->phase = 0x14;
            }
            break;
        case 20:
            if (param1 != 0) {
                otherHand = hand - 1;
                if ((hand->phase == 0x14) && (otherHand->phase == 0x14)) {
                    hand->phase = 0x1EU;
                    otherHand->phase = 0x1EU;
                }
            }
            break;
        case 30:
            switch (param1) {
                case 0: /* switch 2 */
                    spr = &boss->sprHands[0];
                    spr->animId = kBossFinalLeftHandAnimPairs[4][0];
                    spr->variant = kBossFinalLeftHandAnimPairs[4][1];
                    break;
                case 1: /* switch 2 */
                    spr = &boss->sprHands[1];
                    spr->animId = kBossFinalRightHandAnimPairs[4][0];
                    spr->variant = kBossFinalRightHandAnimPairs[4][1];
                    break;
            }
            hand->phase = 0x1F;
            break;
        case 31:
            if (param1 == 0) {
                newRotationLeft = (tf->rotation - 8) & 0x3FF;
                tf->rotation = newRotationLeft;
                if (newRotationLeft == 0x300) {
                    hand->phase = 0x64U;
                    boss->phase = 0xA;
                    return;
                }
            } else {
                newRotationRight = (tf->rotation + 8) & 0x3FF;
                tf->rotation = newRotationRight;
                if (newRotationRight == 0x100) {
                    hand->phase = 100;
                }
            }
            break;
    }
}

void BossFinalHand_ModeReturnToSides(BossFinalRobo *boss, u8 param1)
{
    BossFinalAimVector aimVec;
    SpriteInstance *s;
    SpriteAffineParams *tf;
    BossFinalHand *hand = &boss->hands[param1];

    tf = &boss->tfHands[param1];
    switch (hand->phase) {
        case 0: {
            if (param1 == 0) {
                aimVec.dx = (0x614 - I(hand->qPos.x));
            } else {
                aimVec.dx = (0x6DC - I(hand->qPos.x));
            }
            aimVec.dy = (0x98 - I(hand->qPos.y));
            aimVec.dz = 0;
            MathGeom_NormalizeVector(&aimVec, 8U);
            hand->qVelocity.x = aimVec.dx * 2;
            hand->qVelocity.y = aimVec.dy * 2;

            switch (param1) {
                case 0: {
                    s = boss->sprHands;
                    s->animId = kBossFinalLeftHandAnimPairs[5][0];
                    s->variant = kBossFinalLeftHandAnimPairs[5][1];
                } break;

                case 1: {
                    s = &boss->sprHands[1];
                    s->animId = kBossFinalRightHandAnimPairs[5][0];
                    s->variant = kBossFinalRightHandAnimPairs[5][1];
                } break;
            }
            hand->phase = 10;
        } break;

        case 10: {
            if (param1 == 0) {
                tf->rotation = (tf->rotation + 8) & 0x3FF;
            } else {
                tf->rotation = (tf->rotation - 8) & 0x3FF;
            }
            if (tf->rotation == 0) {
                hand->phase = 20;
            }
        } break;

        case 20: {
            hand->qPos.x += hand->qVelocity.x;
            hand->qPos.y += hand->qVelocity.y;
            if (param1 == 0) {
                if (hand->qPos.x <= 0x61400) {
                    hand->phase = 30;
                    boss->phase = 100;
                }
            } else {
                if (hand->qPos.x >= 0x6DC00) {
                    hand->phase = 30;
                }
            }
        } break;

        case 30: {
        } break;
    }
}

void BossFinalHand_ModeFallAway(BossFinalRobo *boss, u8 param1)
{
    BossFinalHand *hand;
    s16 unusedS16;
    s32 unusedS32A;
    s32 unusedS32B;
    s32 qNewX;
    u16 unusedU16A;
    u16 unusedU16B;

    hand = &boss->hands[param1];
    switch (hand->phase) {
        case 0: {
            hand->qVelocity.x = +Q(0);
            hand->qVelocity.y = -Q(3);
            hand->timer = 0;
            hand->phase = 10;
        } break;

        case 10: {
            qNewX = hand->qPos.x + hand->qVelocity.x;
            hand->qPos.x = qNewX;
            hand->qPos.y += hand->qVelocity.y;
            hand->qVelocity.y += 0x40;
            hand->timer++;
            if (hand->timer & 1) {
                BossParticle_Create(7U, I(qNewX), I(hand->qPos.y), 0x300, 0U, 0x1EU, 0, boss->vramOrbs);
            }
            if (I(hand->qPos.y) > 0x12C00) {
                hand->phase = 0x3E8;
            }
        } break;
    }
}

void BossFinal_UpdateDamage(BossFinalRobo *boss)
{
    SpriteInstance *s;
    PlayerActor *player;
    s16 unusedS16A;
    s16 unusedS16B;
    s16 unusedS16C;
    s32 unusedS32A;
    s32 unusedS32B;
    s32 unusedS32C;
    s32 unusedS32D;
    s32 unusedS32E;
    u16 burstAngle;
    s32 unusedS32F;
    u16 unusedU16A;
    u16 unusedU16B;
    u16 unusedU16C;
    u16 unusedU16D;
    u16 unusedU16E;
    u16 unusedU16F;
    u16 unusedU16G;
    u32 burstRadius;
    u8 unusedU8;
    u8 playerIndexA;
    u8 playerIndexB;
    u8 livesIndex;
    u8 playerSlot;
    s32 cosVal, sinVal;

    switch (boss->damagePhase) {
        case 0x0: {
            s32 attackSlot = boss->attackId;
            s32 min = 1; // for matching
            if (attackSlot > 4) {
                return;
            }
            if (attackSlot < min) {
                return;
            }
            if (BossFinal_CheckCockpitHit(boss) == 0) {
                return;
            }
            BossFinal_TakeHit(boss);
        } break;
        case 0x1: {
            if (--boss->damageTimer == 0) {
                BossFinal_SetBodyMotion(boss, 1U);
                if (boss->lives != 0) {
                    // NOTE: SpriteInstance *s needs to be re-declared to match!
                    SpriteInstance *s = &boss->sprEggman;
                    s->animId = kBossFinalEggmanAnims[0][0];
                    s->variant = kBossFinalEggmanAnims[0][1];
                    boss->damagePhase = 0;
                } else {
                    if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
                        if (gStageData.playerIndex != 0) {
                            boss->damagePhase = 110;
                            return;
                        }
                        MpSync_QueueBossEvent(1U, gStageData.stageClock);
                    }

                    BossFinal_ResetEggmanFace(boss);
                    boss->damagePhase = 100;
                }
            }
        } break;
        case 100: {
            if (--boss->damageTimer == 0) {
                for (playerSlot = 0; playerSlot < 2; playerSlot++) {
                    player = &gPlayers[playerSlot];
                    if ((player->moveState & MOVE_FLAG_DEAD) && (((player->identityBits.inputSource == 1)) || (player->identityBits.inputSource == 3))) {
                        boss->damageTimer = 4;
                        return;
                    }
                }
                gStageData.stageState = STAGE_STATE_FROZEN;
                BossFinal_SetBodyMotion(boss, 0xAU);
                ScreenShake_Start(0x800U, 4U, 0U, -1U, 0xD3U);

                if (boss->lives != 0) {
                    livesIndex = boss->lives - 1;
                } else {
                    livesIndex = 0;
                }
                boss->timer = kBossFinalDefeatDelays[livesIndex];
                boss->phase = 0;
                boss->attackId = 5;
                BossFinalHand_SetMode(boss, 0U, 0xBU);
                BossFinalHand_SetMode(boss, 1U, 0xBU);
                s = &boss->sprEggman;
                s->animId = kBossFinalEggmanAnims[3][0];
                s->variant = kBossFinalEggmanAnims[3][1];
                m4aSongNumStart(0x221U);
                BossFinal_ScriptPlayers(0x96U);
                BossFinal_ScriptPlayers(0U);
                boss->damagePhase = 200;
            }
        } break;

        case 110:
            break;

        case 200:
            if (1 & boss->damageTimer) {
                burstAngle = LCG_NEXT_U32() % 1024u;
                burstRadius = LCG_NEXT_U32() % 48U;
                {
                    cosVal = (COS(burstAngle) * burstRadius) >> 6;
                    sinVal = (SIN(burstAngle) * burstRadius) >> 6;
                    BossParticle_Create(7U, I(boss->qPos.x + cosVal), (I(boss->qPos.y + sinVal) - 48), 0x300, (u16)burstAngle, 0x1EU, 0,
                                boss->vramOrbs);
                }
            }
            boss->damageTimer += 1;
            if (!(boss->damageTimer & 0x3F)) {
                m4aSongNumStart(0x221U);
            }
            if (boss->bodyMotionMode != 0) {
                return;
            }
            boss->damagePhase = 210;
            boss->damageTimer = 0x3C;
            BossFinal_ScriptPlayers(0xAU);
            break;
        case 210:
            for (playerIndexA = 0; playerIndexA < 4; playerIndexA++) {
                gPlayers[playerIndexA].idleLookTimer = 0x168;
            }

            if (--boss->damageTimer == 0) {
                boss->damageTimer = 0xB4;
                boss->damagePhase = 220;
                m4aSongNumStart(0x221U);
                gMusManagerRequests.fadeRequestSpeed = Q(1.25);
            }
            break;
        case 220:
            for (playerIndexB = 0; playerIndexB < 4; playerIndexB++) {
                gPlayers[playerIndexB].idleLookTimer = 0x168;
            }

            if (1 & boss->damageTimer) {
                burstAngle = (LCG_NEXT_U32() & 0xFF) + 0x280;
                burstRadius = LCG_NEXT_U32() % 48U;
                {
                    s16 val0 = ((burstRadius & 3));
                    s32 val = Q(val0);
                    cosVal = (COS(burstAngle) * burstRadius) >> 6;
                    sinVal = (SIN(burstAngle) * burstRadius) >> 6;
                    BossParticle_Create(7U, I(boss->qPos.x + cosVal), I(boss->qPos.y + (sinVal)) - 96, 0x400 | val, (u16)burstAngle, 0x1EU, 0,
                                boss->vramOrbs);
                }
            }
            if (!(0x3F & boss->damageTimer)) {
                m4aSongNumStart(SFX_BOSS_EXPLOSION);
            }

            if (boss->damageTimer == 0x3C) {
                gBlendRegs.ctrlBits = 0x3FBF;
                gBlendRegs.alphaWeights = 8;
                gBlendRegs.fadeAmount = 0;
            } else if ((boss->damageTimer <= 0x3B) && (1 & boss->damageTimer) && (gBlendRegs.fadeAmount != 0x10)) {
                gBlendRegs.fadeAmount += 1;
            }

            if (--boss->damageTimer == 0) {
                boss->damageTimer = 0x3C;
                boss->damagePhase = 1000;
                return;
            }
            return;
        case 1000:
            if (--boss->damageTimer == 0) {
                boss->timer = 1;
                boss->phase = 0;

                if (ACTIVE_PLAY_MODE == PLAY_MODE_SOLO) {
                    gPlayers[1].moveState &= ~MOVE_FLAG_DEAD;
                    PlayerState_AssignHandler(&gPlayers[PLAYER_SLOT_B], Player_EnterIdle);
                    gPlayers[1].qWorldX = gPlayers[PLAYER_SLOT_A].qWorldX;
                    gPlayers[1].qWorldY = gPlayers[PLAYER_SLOT_A].qWorldY;
                    gPlayers[1].layer = gPlayers[PLAYER_SLOT_A].layer;
                }
                gRunningTask->entryFn = BossFinal_TaskDefeated;
            }
            break;
    }
}

u8 BossFinal_CheckCockpitHit(BossFinalRobo *boss)
{
    u8 playerSlot;
    s32 wasHit = 0;
    SpriteInstance *s = &boss->sprGlass;

    Player_OfferEnemyTarget(boss->qPodPos.x, boss->qPodPos.y);
    if (((gPlayers[gStageData.playerIndex].identityBits.character == CHARACTER_CREAM)
         || (gPlayers[gPlayers[gStageData.playerIndex].identityBits.partnerIndex].identityBits.character == 1))
        && (BossCommon_IsCheeseColliding(s) == 1)) {
        wasHit = 1;
    }

    for (playerSlot = 0; playerSlot < 2; playerSlot++) {
        PlayerActor *p = &gPlayers[playerSlot];
        if ((EntitiesManager_IsPlayerOutOfLocalPlay(p) == 0) && (s->hitboxSlots[0].index != -1)) {
            if (Player_AttackHitboxOverlapsSprite(s, I(boss->qPodPos.x), I(boss->qPodPos.y), 0, p) == 1) {
                wasHit = 1;
                Player_ReboundFromEnemyHit(p);
            } else {
                Player_HurtOnSpriteHitbox(s, I(boss->qPodPos.x), I(boss->qPodPos.y), 0, p);
            }
        }
    }

    return wasHit;
}

void BossFinalHand_SetHitbox(SpriteInstance *s, SpriteAffineParams *tf, u8 param2, u8 param3)
{
    switch (param2) {
        default:
        case 0: {
            if (param3 == 0) {
                s->hitboxSlots[0].bounds.xMin = -13;
                s->hitboxSlots[0].bounds.yMin = -19;
                s->hitboxSlots[0].bounds.xMax = +8;
                s->hitboxSlots[0].bounds.yMax = +30;
            } else {
                s->hitboxSlots[0].bounds.xMin = -8;
                s->hitboxSlots[0].bounds.yMin = -19;
                s->hitboxSlots[0].bounds.xMax = +13;
                s->hitboxSlots[0].bounds.yMax = +30;
            }
        } break;

        case 1: {
            if (param3 == 0) {
                s->hitboxSlots[0].bounds.xMin = -30;
                s->hitboxSlots[0].bounds.yMin = -13;
                s->hitboxSlots[0].bounds.xMax = +19;
                s->hitboxSlots[0].bounds.yMax = +8;
            } else {
                s->hitboxSlots[0].bounds.xMin = -19;
                s->hitboxSlots[0].bounds.yMin = -13;
                s->hitboxSlots[0].bounds.xMax = +30;
                s->hitboxSlots[0].bounds.yMax = +8;
            }
        } break;

        case 2: {
            if (param3 == 0) {
                s->hitboxSlots[0].bounds.xMin = -30;
                s->hitboxSlots[0].bounds.yMin = -13;
                s->hitboxSlots[0].bounds.xMax = +19;
                s->hitboxSlots[0].bounds.yMax = +8;
            } else {
                s->hitboxSlots[0].bounds.xMin = -19;
                s->hitboxSlots[0].bounds.yMin = -13;
                s->hitboxSlots[0].bounds.xMax = +30;
                s->hitboxSlots[0].bounds.yMax = +8;
            }

            s->hitboxSlots[0].bounds.xMin = I(s->hitboxSlots[0].bounds.xMin * tf->qScaleX);
            s->hitboxSlots[0].bounds.yMin = I(s->hitboxSlots[0].bounds.yMin * tf->qScaleY);
            s->hitboxSlots[0].bounds.xMax = I(s->hitboxSlots[0].bounds.xMax * tf->qScaleX);
            s->hitboxSlots[0].bounds.yMax = I(s->hitboxSlots[0].bounds.yMax * tf->qScaleY);
        } break;
    }
}

void BossFinal_TakeHit(BossFinalRobo *boss)
{
    u8 unusedU8;
    SpriteInstance *s;

    boss->damageTimer = 0x78;
    BossFinal_SetBodyMotion(boss, 0U);
    s = &boss->sprEggman;
    s->animId = kBossFinalEggmanAnims[2][0];
    s->variant = kBossFinalEggmanAnims[2][1];
    BossPalAnim_Create(0x4F4, 0, boss->damageTimer, 0U);
    BossPalAnim_Create(0x4F5, 0, boss->damageTimer, 0U);
    boss->lives--;
    boss->damagePhase = 1;
    if (gStageData.difficulty == DIFFICULTY_LEVEL_STANDARD) {
        if (boss->lives == 4) {
            MusManager_RequestSong(0x37U);
        }
    } else if (boss->lives == 3) {
        MusManager_RequestSong(0x37U);
    }
    m4aSongNumStart(0xEBU);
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

// TODO: Fake-match!
void BossFinal_HandleLinkMessage(u8 *packet, s16 unusedLength)
{
    BossFinalRobo *boss = TASK_PAYLOAD(gStageData.bossTask);
#ifndef NON_MATCHING
    register s32 messageTypeRaw asm("r2") = packet[2];
    register s32 messageType asm("r1") = 0x7F & messageTypeRaw;
#else
    s32 messageType = 0x7F & packet[2];
#endif
    u16 payload = packet[3] | (packet[4] << 8);
    SpriteInstance *s;

    if (messageType == 1) {
        boss->lives = 0;
        gStageData.stageClock = payload;
        boss->damageTimer = 0x3C;
        s = &boss->sprEggman;
        s->animId = kBossFinalEggmanAnims[0][0];
        s->variant = kBossFinalEggmanAnims[0][1];
        boss->damagePhase = 0x64;
        return;
    }

    switch (messageType) {
        case 1:
            break;
        case 3:
        case 4:
            if (boss->lives != (u8)payload) {
                BossFinal_TakeHit(boss);
            }
            break;
    }
}

void BossFinal_TaskDefeated(void)
{
    PlayerActor *p;
    SpriteInstance *platformSprite;
    s16 unusedS16;
    s16 winRight;
    s16 winLeft;
    u8 playerSlot;
    u8 platformIndex;
    BossFinalRobo *boss = TASK_PAYLOAD(gRunningTask);

    gStageData.ringCount = 0;
    BossFinal_UpdatePlatforms(boss);
    for (platformIndex = 0; platformIndex < 4; platformIndex++) {
        platformSprite = &boss->sprFloatPlates[platformIndex];
        platformSprite->x = I(boss->platforms[platformIndex].qPos.x) - gCameraState.x;
        platformSprite->y = I(boss->platforms[platformIndex].qPos.y) - gCameraState.y;
        SpriteDraw_Emit(platformSprite);
    }

    if (boss->phase != 1030) {
        for (playerSlot = 0; playerSlot < 4; playerSlot++) {
            gPlayers[playerSlot].idleLookTimer = 0x168;
        }
    }

    switch (boss->phase) {
        case 0x0: {
            p = &gPlayers[gStageData.playerIndex];
            p->hurtGraceFrames = 0;
            gPlayers[p->identityBits.partnerIndex].hurtGraceFrames = 0;
            if (boss->vramOrbs != NULL) {
                VramHeap_Release(boss->vramOrbs);
                boss->vramOrbs = NULL;
            }
            if (boss->sprHands[0].tiles != NULL) {
                VramHeap_Release(boss->sprHands[0].tiles);
                boss->sprHands[0].tiles = NULL;
            }
            if (boss->sprHands[1].tiles != NULL) {
                VramHeap_Release(boss->sprHands[1].tiles);
                boss->sprHands[1].tiles = NULL;
            }
            if (boss->sprGlass.tiles != NULL) {
                VramHeap_Release(boss->sprGlass.tiles);
                boss->sprGlass.tiles = NULL;
            }
            if (boss->sprEggman.tiles != NULL) {
                VramHeap_Release(boss->sprEggman.tiles);
                boss->sprEggman.tiles = NULL;
            }
            gDisplayControl &= ~(DISPCNT_WIN0_ON | DISPCNT_WIN1_ON | DISPCNT_BG0_ON);
            gBgScrollShadow[0][0] = 0;
            gBgScrollShadow[0][1] = 0;
            MusManager_StopAndSuspend();
            gStageData.stageState = STAGE_STATE_CUTSCENE;
            gStageData.zone = 7;
            boss->phase = 10;
        } break;
        case 10:
            boss->phase = 100;
            break;
        case 100:
            if (ExtraBoss_MeetsEnableConditions()) {
                boss->phase = 2000;
            } else {
                boss->phase = 1000;
            }
            break;
        case 1000:
            BossFinal_ScriptPlayers(1U);
            BossFinalEmeralds_Create(0U);
            BossFinalEscape_Create(0U);
            BossFinal_ScriptPlayers(2U);
            gCameraState.maxX += 0x258;
            boss->timer = 0x4B0;
            boss->phase = 0x3E9;
            return;
            return;
        case 1001:
            gBlendRegs.fadeAmount -= 1;
            if (gBlendRegs.fadeAmount == 0) {
                gBlendRegs.ctrlBits = 0;
                gBlendRegs.alphaWeights = 0;
                gBlendRegs.fadeAmount = 0;
                boss->timer = 0x4B0;
                boss->phase = 1010;
            }
            break;

        case 1010:
            boss->timer -= 1;
            if (boss->timer == 0) {
                boss->phase = 1020;
            }
            break;
        case 1020: {
            PlayerActor *p = PLAYER_FROM_SLOT_B(PLAYER_SLOT_A);
            PlayerState_AssignHandler(p, Player_EnterGoalVictoryPose);
            p = PLAYER_FROM_SLOT_B(PLAYER_SLOT_B);
            PlayerState_AssignHandler(p, Player_EnterGoalVictoryPose);
            boss->phase = 1030;
        } break;

        case 1030:
            break;
        case 2000:
            BossFinal_ScriptPlayers(1U);
            boss->escapeCutsceneTask = BossFinalEscape_Create(1U);
            BossFinalEmeralds_Create(1U);
            BossFinal_ScriptPlayers(2U);
            gCameraState.maxX += 480;
            gCameraState.limitTop = gCameraState.y;
            boss->timer = 0x2E0;
            m4aMPlayAllStop();
            boss->phase = 2001;
            break;
        case 2001: {
            gBlendRegs.fadeAmount -= 1;
            if (gBlendRegs.fadeAmount == 0) {
                gBlendRegs.ctrlBits = 0;
                gBlendRegs.alphaWeights = 0;
                gBlendRegs.fadeAmount = 0;
                boss->timer = 0x2E0;
                boss->phase = 2010;
            }
        } break;

        case 2010: {
            boss->timer -= 1;
            if (boss->timer == 0) {
                gCameraState.limitLeft = gCameraState.maxX - DISPLAY_WIDTH;
                boss->timer = 0xC8;
                m4aSongNumStart(BGM_EX_DEMO_1);
                boss->phase = 2020;
            }
        } break;

        case 2020: {
            boss->timer -= 1;
            if (boss->timer == 0) {
                gDisplayControl |= 0x2000;
                gWindowRegs[WINREG_WIN0H] = 0x7778;
                gWindowRegs[2] = WIN_RANGE(0, DISPLAY_HEIGHT);
                gWindowRegs[4] = 0x3C;
                gWindowRegs[5] = 0x1C;
                gBlendRegs.ctrlBits = 0x3FBF;
                gBlendRegs.alphaWeights = 8;
                gBlendRegs.fadeAmount = 8;
                boss->subTimer = 0;
                boss->phase = 2030;
                m4aSongNumStart(SFX_CREDITS_SCENE_B);
            }
        } break;

        case 2030: {
            s32 sineOffset;
            boss->subTimer += 0x20;
            if (boss->subTimer >= 0x100) {
                boss->timer = 0x78;
                boss->subTimer = 2;
                boss->stepCount = 0;
                boss->phase = 2035;
            }

            sineOffset = (SIN(boss->subTimer) / 0x200);
            winLeft = 120 - sineOffset;
            if (winLeft < 0) {
                winLeft = 0;
            }

            winRight = 120 + sineOffset;
            if (winRight > 240) {
                winRight = 240;
            }

            gWindowRegs[WINREG_WIN0H] = WIN_RANGE(winLeft, winRight);
        } break;

        case 2035:
            winLeft = 0x58;
            winRight = 0x98;
            if (--boss->timer == 0) {
                boss->subTimer = 0;
                boss->phase = 0x7F8;
            } else {
                if (--boss->subTimer == 0) {
                    boss->subTimer = 2;
                    boss->stepCount ^= 1;
                    if (boss->stepCount == 0) {
                        winLeft = 0x60;
                        winRight = 0x90;
                    }
                }
            }
            gWindowRegs[WINREG_WIN0H] = WIN_RANGE(winLeft, winRight);
            break;
        case 2040: {
            s32 sineOffset;
            boss->subTimer += 8;
            if (boss->subTimer >= 0x100) {
                boss->timer = 4;
                m4aSongNumStop(0x29BU);
                boss->phase = 0x802;
            }

            sineOffset = ((SIN(boss->subTimer) * 88) / 0x4000);
            winLeft = 88 - sineOffset;
            if (winLeft < 0) {
                winLeft = 0;
            }

            winRight = 152 + sineOffset;
            if (winRight > 240) {
                winRight = 240;
            }

            gWindowRegs[WINREG_WIN0H] = WIN_RANGE(winLeft, winRight);
        } break;
        case 2050: {
            boss->timer -= 1;
            if (boss->timer == 0) {
                gBlendRegs.fadeAmount += 1;
                if (gBlendRegs.fadeAmount == 0x10) {
                    boss->timer = 0x78;
                    boss->phase = 0x80C;
                } else {
                    boss->timer = 4;
                }
            }
        } break;
        case 2060: {
            if (--boss->timer == 0) {
                BossExtra_CreateForCutscene(boss->escapeCutsceneTask);
                m4aSongNumStart(SFX_FINAL_BOSS_DEFEATED);
                boss->phase = 2070;
            }
        } break;

        case 2070: {
            gBlendRegs.fadeAmount -= 1;
            if (gBlendRegs.fadeAmount == 0) {
                gDisplayControl &= 0xDFFF;
                gWindowRegs[4] = 0;
                gWindowRegs[5] = 0;
                gBlendRegs.ctrlBits = 0;
                gBlendRegs.alphaWeights = 0;
                gBlendRegs.fadeAmount = 0;
                boss->timer = 0x78A;
                boss->phase = 2080;
            }
        } break;

        case 2080:
            if (--boss->timer == 0) {
                boss->phase = 2300;
            }
            break;

        case 2300: {
            m4aSongNumStart(0x58U);
            StageController_EnterResults();
            boss->phase = 0x91A;
            BossFinal_ScriptPlayers(0x1EU);
        } break;

        case 2330: {

        } break;
    }
}

void BossFinal_ScriptPlayers(u8 action)
{
    PlayerActor *player = &gPlayers[PLAYER_SLOT_A];
    PlayerActor *partner = &gPlayers[player->identityBits.partnerIndex];

    if (player->moveState & MOVE_FLAG_DEAD) {
        return;
    }
    if (!(partner->moveState & MOVE_FLAG_DEAD)) {
        switch (action) {
            case 0:
                player->moveState |= MOVE_FLAG_IGNORE_INPUT;
                partner->moveState |= MOVE_FLAG_IGNORE_INPUT;
                break;
            case 1:
                gStageData.ringCount = 0;
                player->moveState &= ~MOVE_FLAG_FACING_LEFT;
                partner->moveState &= ~MOVE_FLAG_FACING_LEFT;
                partner->moveState &= ~MOVE_FLAG_DEAD;
                partner->moveStateSnapshot &= ~MOVE_FLAG_DEAD;
                player->qSpeedGround = (s16)0;
                player->qSpeedAirX = (s16)0;
                player->qSpeedAirY = (s16)0;
                player->hurtGraceFrames = (s16)0;
                Player_EnterIdle(player);
                player->qWorldX = Q(1656);
                player->qWorldY = Q(179);
                partner->qSpeedGround = (s16)0;
                partner->qSpeedAirX = (s16)0;
                partner->qSpeedAirY = (s16)0;
                partner->hurtGraceFrames = (s16)0;
                Player_EnterIdle(partner);
                partner->qWorldX = Q(1624);
                partner->qWorldY = Q(179);
                player->moveState |= MOVE_FLAG_ON_ENTITY;
                partner->moveState |= MOVE_FLAG_ON_ENTITY;
                break;
            case 2:
                player->moveState &= ~MOVE_FLAG_IGNORE_INPUT;
                partner->moveState &= ~MOVE_FLAG_IGNORE_INPUT;
                break;
            case 10:
                gStageData.stageState = STAGE_STATE_CUTSCENE;
                player->heldKeys = 0;
                player->newKeys = 0;
                partner->heldKeys = 0;
                partner->newKeys = 0;
                break;
            case 11:
                if (player->moveState & (MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_TAG_ACTION_CHARGING)) {
                    PlayerTag_AbortCharge(gPlayers);
                    player->identityBits.launchedIntoAir = 0;
                }
                if (partner->moveState & (MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_TAG_ACTION_CHARGING)) {
                    PlayerTag_AbortCharge(partner);
                    partner->identityBits.launchedIntoAir = 0;
                }
                if (!(player->moveState & MOVE_FLAG_DEAD)) {
                    Player_EnterIdle(gPlayers);
                }
                if (!(partner->moveState & MOVE_FLAG_DEAD) || ((player->identityBits.inputSource) == 2)) {
                    Player_EnterIdle(partner);
                }
                player->moveState &= ~MOVE_FLAG_ON_ENTITY;
                partner->moveState &= (~MOVE_FLAG_ON_ENTITY);
                break;
            case 12:
                break;
            case 20:
                gStageData.stageState = STAGE_STATE_PLAYING;
                player->moveState &= ~MOVE_FLAG_IGNORE_INPUT;
                partner->moveState &= ~MOVE_FLAG_IGNORE_INPUT;
                player->heldKeys = 0;
                player->newKeys = 0;
                partner->heldKeys = 0;
                partner->newKeys = 0;
                break;
            case 30:
                partner->identityBits.character = CHARACTER_TAILS;
                break;
            case 100:
                PlayerState_AssignHandler(gPlayers, BossFinalPlayer_EnterTransformPose);
                break;
            case 150:
                BossFinal_ReleaseNonPlatformRiders();
                if (player->stateFn == BossFinalPlayer_CbCaughtHold) {
                    Player_EnterIdle(gPlayers);
                    return;
                }
                break;
            case 160:
                if (player->moveState & (MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_TAG_ACTION_CHARGING)) {
                    PlayerTag_AbortCharge(gPlayers);
                    player->identityBits.launchedIntoAir = 0;
                }
                if (partner->moveState & (MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_TAG_ACTION_CHARGING)) {
                    PlayerTag_AbortCharge(partner);
                    partner->identityBits.launchedIntoAir = 0;
                    Player_EnterIdle(partner);
                    return;
                }
                break;
            case 200:
                partner->qSpeedAirX = 0;
                partner->qSpeedAirY = 0;
                PlayerState_AssignHandler(partner, BossFinalPlayer_CbTransformHold);
                BossFinalPlayer_CbTransformHold(partner);
                break;
            case 210:
                player->moveState |= MOVE_FLAG_FACING_LEFT;
                PlayerState_AssignHandler(gPlayers, BossFinalPlayer_EnterCaughtPose);
                PlayerState_AssignHandler(partner, BossFinalPlayer_EnterCaughtPose);
                break;
            case 220:
                PlayerState_AssignHandler(gPlayers, BossFinalPlayer_EnterIdlePose);
                PlayerState_AssignHandler(partner, BossFinalPlayer_EnterIdlePose);
                break;
            case 250:
                PlayerState_AssignHandler(gPlayers, Player_EnterIdle);
                PlayerState_AssignHandler(partner, Player_EnterIdle);
                break;
        }
    }
}

// TODO: Fake-match!
void BossFinalEmeralds_TaskRunScript(void)
{
    BossFinalEmeraldScene *emeraldsCut = TASK_PAYLOAD(gRunningTask);
    PlayerActor *p;
    u16 scriptKeys;
    u16 unusedU16;
    u32 prevKeys;

    p = &gPlayers[gPlayers[PLAYER_SLOT_A].identityBits.partnerIndex];
    emeraldsCut->keysPlayer2 = 0;
    emeraldsCut->keysPlayer1 = 0;
    kBossFinalEmeraldScriptTable[emeraldsCut->scriptId](emeraldsCut);
    prevKeys = gPlayers[PLAYER_SLOT_A].heldKeys;
    scriptKeys = emeraldsCut->keysPlayer1;
    gPlayers[PLAYER_SLOT_A].heldKeys = emeraldsCut->keysPlayer1;
    prevKeys ^= scriptKeys;
#ifndef NON_MATCHING
    asm("" ::"r"(prevKeys));
#endif
    prevKeys &= scriptKeys;
    gPlayers[PLAYER_SLOT_A].newKeys = prevKeys;
    prevKeys = p->heldKeys;
    scriptKeys = emeraldsCut->keysPlayer2;
    p->heldKeys = scriptKeys;
    prevKeys ^= scriptKeys;
#ifndef NON_MATCHING
    asm("" ::"r"(prevKeys));
#endif
    prevKeys &= scriptKeys;
    p->newKeys = (prevKeys);
    BossFinalEmeralds_UpdateEmeralds(emeraldsCut);
}

void BossFinalEmeralds_ScriptWalkAndJump(BossFinalEmeraldScene *emeraldsCut)
{
    PlayerActor *p;

    p = &gPlayers[gPlayers[PLAYER_SLOT_A].identityBits.partnerIndex];
    switch (emeraldsCut->scriptPhase) {
        case 0: {
            emeraldsCut->scriptTimer = 0x172U;
            emeraldsCut->scriptPhase = 10;
        } break;

        case 10: {
            if (--emeraldsCut->scriptTimer == 0) {
                emeraldsCut->scriptTimer = 0xB4U;
                emeraldsCut->scriptPhase = 100;
            }
        } break;

        case 100: {
            emeraldsCut->keysPlayer1 |= 0x10;
            if (emeraldsCut->scriptTimer <= 0x95) {
                emeraldsCut->keysPlayer2 |= 0x10;
            }
            if (--emeraldsCut->scriptTimer == 0) {
                emeraldsCut->scriptPhase = 300;
            }
        } break;

        case 300: {
            if (I(gPlayers[PLAYER_SLOT_A].qWorldX) > 0x898) {
                emeraldsCut->keysPlayer1 |= 0x20;
            }
            if ((I(gPlayers[PLAYER_SLOT_A].qWorldX) > 0x8CB) && (gPlayers[PLAYER_SLOT_A].moveState & MOVE_FLAG_FACING_LEFT)) {
                emeraldsCut->scriptTimer = 0x3CU;
                gPlayers[PLAYER_SLOT_A].qSpeedGround = 0;
                gPlayers[PLAYER_SLOT_A].qSpeedAirX = 0;
                gPlayers[PLAYER_SLOT_A].qSpeedAirY = 0;
                Player_EnterIdle(gPlayers);
                emeraldsCut->scriptPhase = 0x136U;
            }
        } break;

        case 310: {
            if (--emeraldsCut->scriptTimer == 0) {
                emeraldsCut->scriptTimer = 0x14U;
                emeraldsCut->scriptPhase = 0x140U;
            }
            if ((I(p->qWorldX) > 0x897) && (p->qSpeedAirX != 0)) {
                p->qSpeedGround = 0;
                p->qSpeedAirX = 0;
                p->qSpeedAirY = 0;
                Player_EnterIdle(p);
            }
        } break;

        case 320: {
            emeraldsCut->keysPlayer1 |= 0x10;
            if (--emeraldsCut->scriptTimer == 0) {
                gPlayers[PLAYER_SLOT_A].teamAbilities |= 0x40;
                emeraldsCut->keysPlayer1 |= gStageData.padLayout.keyJump;
                emeraldsCut->scriptPhase = 0x14A;
            }
        } break;

        case 330: {
            emeraldsCut->keysPlayer1 |= 0x10;
            emeraldsCut->keysPlayer1 |= gStageData.padLayout.keyJump;
            if (I(gPlayers[PLAYER_SLOT_A].qWorldX) >= Q(9.0625)) {
                gPlayers[PLAYER_SLOT_A].qSpeedAirX *= -1;
                gPlayers[PLAYER_SLOT_A].qSpeedAirY = 0;
                Player_ReboundFromEnemyHit(gPlayers);
                emeraldsCut->scriptPhase = 0x82;
            }
        } break;

        case 130: {
            if (((s32)((s32)gPlayers[PLAYER_SLOT_A].qWorldY >> 8) > 0xB0) && ((s32)gPlayers[PLAYER_SLOT_A].qSpeedAirY > 0)) {
                gPlayers[PLAYER_SLOT_A].qSpeedGround = 0;
                gPlayers[PLAYER_SLOT_A].qSpeedAirX = 0;
                gPlayers[PLAYER_SLOT_A].qSpeedAirY = 0;
                Player_EnterIdle(gPlayers);
                emeraldsCut->scriptPhase = 200;
            }
        } break;

        case 200: {
        } break;
    }
}

void BossFinalEmeralds_ScriptSuperTransform(BossFinalEmeraldScene *emeraldsCut)
{
    PlayerActor *player = &gPlayers[PLAYER_SLOT_A];

    gStageData.stageState = STAGE_STATE_CUTSCENE;
    switch (emeraldsCut->scriptPhase) {
        case 0:
            emeraldsCut->scriptTimer = 0x181U;
            emeraldsCut->scriptPhase = 10;
            break;
        case 10:
            if (--emeraldsCut->scriptTimer == 0) {
                emeraldsCut->scriptTimer = 0x87U;
                emeraldsCut->scriptPhase = 100;
            }
            break;
        case 100:
            emeraldsCut->keysPlayer1 |= 0x10;
            if (emeraldsCut->scriptTimer <= 0x45) {
                emeraldsCut->keysPlayer2 |= 0x10;
            }
            if (--emeraldsCut->scriptTimer == 0) {
                emeraldsCut->scriptPhase = 110;
            }
            break;
        case 110:
            if ((s32)(player->qWorldX >> 8) > 0x85C) {
                player->qSpeedGround = 0;
                player->qSpeedAirX = 0;
                player->qSpeedAirY = 0;
                Player_EnterIdle(gPlayers);
                emeraldsCut->scriptTimer = 0xD6U;
                emeraldsCut->scriptPhase = 120;
                BossFinal_ScriptPlayers(0xC8U);
            }
            break;
        case 120:
            if (--emeraldsCut->scriptTimer == 0) {
                PlayerState_AssignHandler(gPlayers, Player_StartHurtKnockback);
                m4aSongNumStart(0x29AU);
                emeraldsCut->emeraldPhase = 10;
                emeraldsCut->scriptPhase = 130;
            }
            break;
        case 130:
            if (I(player->qWorldX) <= 0x803) {
                player->moveState &= ~MOVE_FLAG_FACING_LEFT;
                player->qSpeedGround = 0;
                player->qSpeedAirX = 0;
                player->qSpeedAirY = 0;
                player->hurtGraceFrames = 0;
                Player_EnterIdle(gPlayers);
                emeraldsCut->scriptPhase = 140;
            }
            break;
        case 140:
            if (gBlendRegs.fadeAmount != 0x10) {
                return;
            }
            emeraldsCut->keysPlayer1 |= 0x80;
            emeraldsCut->scriptTimer = 0x1A4U;
            emeraldsCut->scriptPhase = 500;
            break;
        case 500:
            if (--emeraldsCut->scriptTimer == 0) {
                PlayerState_AssignHandler(gPlayers, Player_StartHurtKnockback);
                emeraldsCut->scriptTimer = 0xB4;
                emeraldsCut->scriptPhase = 510;
            }
            break;
        case 510: {
            if (--emeraldsCut->scriptTimer == 0) {
                emeraldsCut->scriptPhase = 520;
                player->hurtGraceFrames = 0;
            }
        } break;

        case 520: {
            emeraldsCut->keysPlayer1 |= 0x10;
            if (I(player->qWorldX) >= (gCameraState.x + DISPLAY_CENTER_X)) {
                BossFinal_ScriptPlayers(0x64U);
                player->qWorldX = (gCameraState.x + 0x78) << 8;
                emeraldsCut->scriptTimer = 0x3CU;
                emeraldsCut->scriptPhase = 530;
                m4aSongNumStart(0x73U);
            }
        } break;

        case 530: {
            if (--emeraldsCut->scriptTimer == 0) {
                player->identityBits.animState = PAS_SUPER_SONIC_TRANSFORMATION_1;
                emeraldsCut->scriptTimer = 0x1E0U;
                emeraldsCut->scriptPhase = 170;
                emeraldsCut->emeraldPhase = 100;
                m4aSongNumStart(0x3DU);
            }
        } break;

        case 170: {
            if (--emeraldsCut->scriptTimer == 0) {
                player->identityBits.animState = PAS_SUPER_SONIC_TRANSFORMATION_2;
                emeraldsCut->scriptTimer = 30;
                emeraldsCut->scriptPhase = 171;
            }
        } break;

        case 171: {
            if (--emeraldsCut->scriptTimer == 0) {
                player->qSpeedAirY = -Q(0.5);
                emeraldsCut->scriptPhase = 172;
            }
        } break;

        case 172:
            player->qWorldY += player->qSpeedAirY;
            if ((player->qWorldY >> 8) > (s32)(gCameraState.y + 0x64)) {
                return;
            }
            emeraldsCut->scriptTimer = 1U;
            emeraldsCut->scriptPhase = 180;
            break;

        case 180:
            if (--emeraldsCut->scriptTimer == 0) {
                player->identityBits.animState = PAS_SUPER_SONIC_TRANSFORMATION_3;
                emeraldsCut->scriptTimer = 0x78U;
                emeraldsCut->scriptPhase = 190;
            }
            break;

        case 190: {
            if (--emeraldsCut->scriptTimer == 0) {
                gBlendRegs.ctrlBits = 0x3FBF;
                gBlendRegs.alphaWeights = 8;
                gBlendRegs.fadeAmount = 0;
                emeraldsCut->scriptTimer = 1U;
                emeraldsCut->scriptPhase = 200;
            }
        } break;

        case 200:
            if (--emeraldsCut->scriptTimer == 0) {
                emeraldsCut->scriptTimer = 4U;
                gBlendRegs.fadeAmount += 1;
                if (gBlendRegs.fadeAmount == 0x10) {
                    emeraldsCut->emeraldsVisible = 0;
                    emeraldsCut->emeraldPhase = 0x3E8;
                    emeraldsCut->scriptTimer = 0x3CU;
                    emeraldsCut->scriptPhase = 210;
                    break;
                }
            }
            break;

        case 210:
            if (--emeraldsCut->scriptTimer == 0) {
                player->identityBits.animState = PAS_SUPER_SONIC_TRANSFORMATION_4;
                emeraldsCut->scriptPhase = 220;
                m4aSongNumStart(SFX_FINAL_BOSS_DEFEATED);
            }
            break;

        case 220:
            if (--gBlendRegs.fadeAmount == 0) {
                gBlendRegs.ctrlBits = 0;
                gBlendRegs.alphaWeights = 0;
                gBlendRegs.fadeAmount = 0;
                emeraldsCut->scriptTimer = 120;
                emeraldsCut->scriptPhase = 600;
            }
            break;

        // 350
        case 600: {
            if (--emeraldsCut->scriptTimer == 0) {
                player->moveState |= MOVE_FLAG_FACING_LEFT;
                emeraldsCut->scriptTimer = 120;
                emeraldsCut->scriptPhase = 230;
            }
        } break;

        case 230:
            if (--emeraldsCut->scriptTimer == 0) {
                player->moveState &= ~MOVE_FLAG_FACING_LEFT;
                player->identityBits.animState = PAS_SUPER_SONIC_TRANSFORMATION_5;
                emeraldsCut->scriptTimer = 0x1EU;
                emeraldsCut->scriptPhase = 240;
            }
            break;
        case 240:
            if (--emeraldsCut->scriptTimer == 0) {
                player->identityBits.animState = PAS_SUPER_SONIC_TRANSFORMATION_6;
                player->qSpeedAirX = 0;
                player->qSpeedAirY = -0x200;
                emeraldsCut->scriptPhase = 0xFAU;
                m4aSongNumStart(0x70U);
                return;
            }
            break;
        case 250:
            player->qSpeedAirY -= 0x2A;
            player->qWorldY += player->qSpeedAirY;
            if (I(player->qWorldY) < -16) {
                emeraldsCut->scriptPhase = 300;
            }
            break;

        case 601:
            break;
    }
}

void BossFinalEmeralds_InitSprites(BossFinalEmeraldScene *emeraldsCut)
{
    SpriteInstance *emeraldSprite;
    s32 unusedS32A;
    s32 unusedS32B;
    u8 *vramCursor;
    u8 emeraldIndex;

    emeraldSprite = emeraldsCut->sprStones;
    vramCursor = emeraldsCut->vramEmeralds;
    emeraldsCut->emeraldsVisible = 0;

    for (emeraldIndex = 0; emeraldIndex < 7; emeraldIndex++, emeraldSprite++, vramCursor += 0x80) {
        emeraldsCut->emeralds[emeraldIndex].qPos.x = 0;
        emeraldsCut->emeralds[emeraldIndex].qPos.y = 0;
        emeraldsCut->emeralds[emeraldIndex].qVelX = 0;
        emeraldsCut->emeralds[emeraldIndex].qVelY = 0;
        emeraldsCut->emeralds[emeraldIndex].reserved10 = 1;
        emeraldsCut->emeralds[emeraldIndex].reserved12 = 0;
        emeraldSprite->tiles = vramCursor;
        emeraldSprite->oamOrderBits = 0x280;
        emeraldSprite->animId = kBossFinalEmeraldSpriteParams[emeraldIndex][0];
        emeraldSprite->variant = kBossFinalEmeraldSpriteParams[emeraldIndex][1];
        emeraldSprite->qFrameTimer = 0;
        emeraldSprite->lastVariantId = 0xFF;
        emeraldSprite->playbackRate = 0x10;
        emeraldSprite->paletteSlot = kBossFinalEmeraldSpriteParams[emeraldIndex][2];
        emeraldSprite->x = 0;
        emeraldSprite->y = 0;
        emeraldSprite->frameFlags = 0x1000;
    }
}

void BossFinalEmeralds_UpdateEmeralds(BossFinalEmeraldScene *cutscene)
{
    s32 *unusedS32Ptr;
    SpriteInstance *emeraldSprite;
    s32 qOffsetX;
    s32 qOffsetY;
    u16 orbitAngle;
    u8 emeraldIndex;
    u8 landedCount;
    SpriteInstance *s;
    PlayerActor *player = &gPlayers[PLAYER_SLOT_A];

    switch (cutscene->emeraldPhase) {
        case 0: {
        } break;
        case 10: {
            for (emeraldIndex = 0; emeraldIndex < 7; emeraldIndex++) {
                cutscene->emeralds[emeraldIndex].qPos.x = Q(gCameraState.x + DISPLAY_CENTER_X);
                cutscene->emeralds[emeraldIndex].qPos.y = player->qWorldY;
                cutscene->emeralds[emeraldIndex].qVelX = kBossFinalEmeraldLaunchVel[emeraldIndex].x;
                cutscene->emeralds[emeraldIndex].qVelY = kBossFinalEmeraldLaunchVel[emeraldIndex].y;
            }
            cutscene->emeraldsVisible = 1;
            cutscene->emeraldPhase = 20;
        } break;
        case 20:
            for (emeraldIndex = 0, landedCount = 0; emeraldIndex < 7; emeraldIndex++) {
                if (I(cutscene->emeralds[emeraldIndex].qPos.y) >= 0xBC) {
                    cutscene->emeralds[emeraldIndex].qPos.y = Q(0xBC);
                    landedCount += 1;
                } else {
                    cutscene->emeralds[emeraldIndex].qPos.x += cutscene->emeralds[emeraldIndex].qVelX;
                    cutscene->emeralds[emeraldIndex].qVelY += 0x2A;
                    cutscene->emeralds[emeraldIndex].qPos.y += cutscene->emeralds[emeraldIndex].qVelY;
                }
            }

            if (landedCount == 7) {
                cutscene->emeraldTimer = 0xB4U;
                cutscene->emeraldPhase = 30;
            }
            break;
        case 30:
            if (--cutscene->emeraldTimer == 0) {
                for (emeraldIndex = 0; emeraldIndex < ARRAY_COUNT(cutscene->emeralds); emeraldIndex++) {
                    cutscene->emeralds[emeraldIndex].qVelY = kBossFinalEmeraldLaunchVel[emeraldIndex].y / 8;
                }
                cutscene->emeraldPhase = 40;
            }
            break;
        case 40:
            for (emeraldIndex = 0; emeraldIndex < ARRAY_COUNT(cutscene->emeralds); emeraldIndex++) {
                cutscene->emeralds[emeraldIndex].qPos.y += cutscene->emeralds[emeraldIndex].qVelY;
            }

            if (gBlendRegs.fadeAmount == 0x10) {
                cutscene->emeraldsVisible = 0;
                cutscene->emeraldPhase = 1000;
            }
            break;
        case 1000:
            break;
        case 100: {
            cutscene->ringAngle = 0;
            cutscene->qRadiusY = 0x7800;
            cutscene->qRadiusX = cutscene->qRadiusY * 4;
            cutscene->emeralds[0].qVelX = Q(gCameraState.x + 120);
            cutscene->emeralds[0].qVelY = Q(gCameraState.y + 104);
            for (emeraldIndex = 0, orbitAngle = 0; emeraldIndex < ARRAY_COUNT(cutscene->emeralds); emeraldIndex++) {
                qOffsetX = (COS(orbitAngle) * cutscene->qRadiusX) / 0x4000;
                qOffsetY = (SIN(orbitAngle) * cutscene->qRadiusY) / 0x4000;

                cutscene->emeralds[emeraldIndex].qPos.x = (qOffsetX + cutscene->emeralds[0].qVelX);
                cutscene->emeralds[emeraldIndex].qPos.y = (qOffsetY + cutscene->emeralds[0].qVelY);
                orbitAngle = (orbitAngle + 146) & 0x3FF;
            }
            cutscene->emeraldsVisible = 1;
            cutscene->emeraldPhase = 110;
        } break;
        case 110:
            cutscene->ringAngle = (cutscene->ringAngle - 8) & 0x3FF;
            cutscene->qRadiusY -= Q(0.25);
            if (I(cutscene->qRadiusY) <= 8) {
                cutscene->qRadiusY = Q(8);
            }
            cutscene->qRadiusX = cutscene->qRadiusY * 4;
            emeraldSprite = cutscene->sprStones;
            for (emeraldIndex = 0, orbitAngle = cutscene->ringAngle; emeraldIndex < ARRAY_COUNT(cutscene->emeralds); emeraldIndex++, emeraldSprite++) {
                qOffsetX = (COS(orbitAngle) * cutscene->qRadiusX) / 0x4000;
                qOffsetY = (SIN(orbitAngle) * cutscene->qRadiusY) / 0x4000;
                cutscene->emeralds[emeraldIndex].qPos.x = qOffsetX + cutscene->emeralds[0].qVelX;
                cutscene->emeralds[emeraldIndex].qPos.y = qOffsetY + cutscene->emeralds[0].qVelY;
                if ((u32)orbitAngle < 0x200U) {
                    emeraldSprite->oamOrderBits = SPRITE_OAM_ORDER_BITS(8);
                } else {
                    emeraldSprite->oamOrderBits = SPRITE_OAM_ORDER_BITS(19);
                }
                orbitAngle = (orbitAngle + 0x92) & 0x3FF;
            }
            break;
    }
    if (cutscene->emeraldsVisible != 0) {
        emeraldSprite = cutscene->sprStones;
        for (emeraldIndex = 0; emeraldIndex < ARRAY_COUNT(cutscene->emeralds); emeraldIndex++, emeraldSprite++) {
            emeraldSprite->x = I(cutscene->emeralds[emeraldIndex].qPos.x) - gCameraState.x;
            emeraldSprite->y = I(cutscene->emeralds[emeraldIndex].qPos.y) - gCameraState.y;
            SpriteAnim_Step(emeraldSprite);
            SpriteDraw_Emit(emeraldSprite);
        }
    }
}

TaskNode *BossFinalEscape_Create(u8 cutsceneKind)
{
    EggmanEscapeActor *unusedEscapeState;
    u8 escapeIndex;
    TaskNode *t
        = Tasks_Spawn(BossFinalEscape_TaskRun, sizeof(EggmanEscapeScene), 0x2100U, 0U, BossFinalEscape_OnDestroy);
    u8 *vram;

    EggmanEscapeScene *sceneEggman = TASK_PAYLOAD(t);
    sceneEggman->entryMode = cutsceneKind;
    sceneEggman->reserved4 = 1;
    sceneEggman->reserved6 = 0;
    sceneEggman->tfRotation = 0;
    sceneEggman->tilePoolEggman = NULL;
    sceneEggman->tilePoolGemerl = NULL;
    for (escapeIndex = 0; escapeIndex < 3; escapeIndex++) {
        sceneEggman->sprites[escapeIndex].tiles = NULL;
    }

    for (escapeIndex = 0; escapeIndex < ARRAY_COUNT(sceneEggman->actors); escapeIndex++) {
        if (escapeIndex != 2) {
            sceneEggman->actors[escapeIndex].qPos.x = Q(gCameraState.x + DISPLAY_CENTER_X);
            sceneEggman->actors[escapeIndex].qPos.y = Q(gCameraState.y + 180);
        } else {
            sceneEggman->actors[escapeIndex].qPos.x = Q(gCameraState.x + 140);
            sceneEggman->actors[escapeIndex].qPos.y = Q(gCameraState.y + 212);
        }
        sceneEggman->actors[escapeIndex].qMotionX = 0;
        sceneEggman->actors[escapeIndex].qMotionY = 0;
        sceneEggman->actors[escapeIndex].reserved10 = 0;
        sceneEggman->actors[escapeIndex].timer = 1;
        sceneEggman->actors[escapeIndex].counter = 0;

        if (sceneEggman->entryMode != 0) {
            sceneEggman->actors[escapeIndex].state = 1000;
        } else {
            sceneEggman->actors[escapeIndex].state = 0;
        }
    }

    if (sceneEggman->entryMode == 0) {
        sceneEggman->tilePoolBlastParticles = VramHeap_Acquire(0x74U);
    } else {
        sceneEggman->tilePoolBlastParticles = NULL;
    }
    vram = VramHeap_Acquire(0x80U);
    sceneEggman->tilePoolEggman = vram;
    {
        SpriteInstance *s = (SpriteInstance *)&sceneEggman->sprites[0];
        s->tiles = vram;
        s->oamOrderBits = 0x540;
        s->animId = ANIMATION_EGGMAN_SIDE;
        s->variant = 4;
        s->qFrameTimer = 0;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->x = 0;
        s->y = 0;
        s->frameFlags = 0x1000;
        vram += 0x800;
    }
    {
        SpriteInstance *s = (SpriteInstance *)&sceneEggman->sprites[1];
        s->tiles = vram;
        s->oamOrderBits = 0x580;
        s->animId = ANIMATION_NEO_EGGMOBILE;
        s->variant = 0;
        s->qFrameTimer = 0;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 9;
        s->x = 0;
        s->y = 0;
        s->frameFlags = 0x1000;
        {
            SpriteAffineParams *tf = &sceneEggman->tf;
            tf->rotation = sceneEggman->tfRotation;
            tf->x = s->x;
            tf->y = s->y;
            tf->qScaleX = Q(1);
            tf->qScaleY = Q(1);
        }
    }
    {
        SpriteInstance *s = (SpriteInstance *)&sceneEggman->sprites[2];
        vram = VramHeap_Acquire(0x24U);
        sceneEggman->tilePoolGemerl = vram;
        s->tiles = vram;
        s->oamOrderBits = 0x500;
        s->animId = ANIMATION_GEMERL_HOVER_AWAY;
        s->variant = 0;
        s->qFrameTimer = 0;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->x = 0;
        s->y = 0;
        s->frameFlags = 0x1000;
    }
    return t;
}

void BossFinalEscape_TaskRun(void)
{
    EggmanEscapeScene *sceneEggman = TASK_PAYLOAD(gRunningTask);
    SpriteAffineParams *tf = &sceneEggman->tf;
    u8 i;

    if (((sceneEggman->actors[0].state == 0xC8) && (sceneEggman->actors[2].state == 0xC8))
        || ((sceneEggman->actors[0].state == 0x7D0) && (sceneEggman->actors[2].state == sceneEggman->actors[0].state))) {
        Tasks_Kill(gRunningTask);
        return;
    }
    BossFinalEscape_UpdateEggman(sceneEggman);
    BossFinalEscape_UpdateGemerl(sceneEggman);

    for (i = 0; i < ARRAY_COUNT(sceneEggman->actors); i++) {
        if ((i == 2) && (sceneEggman->tilePoolGemerl == NULL)) {
            break;
        }

        {
            SpriteInstance *s = (SpriteInstance *)&sceneEggman->sprites[i];
            s->x = I(sceneEggman->actors[i].qPos.x) - gCameraState.x;
            s->y = I(sceneEggman->actors[i].qPos.y) - gCameraState.y;
            if (s->frameFlags & 0x20) {
                tf->rotation = sceneEggman->tfRotation;
                tf->x = s->x;
                tf->y = s->y;
                SpriteXform_Apply(s, tf);
                SpriteAnim_Step(s);
                SpriteDraw_Emit(s);
            } else {
                SpriteAnim_Step(s);
                SpriteDraw_Emit(s);
            }
        }
    }
}

void BossFinalEscape_UpdateEggman(EggmanEscapeScene *scene)
{
    s32 burstAngle;
    s32 burstRadius;
    u16 unusedU16A;
    u16 unusedU16B;
    EggmanEscapeActor *eggmanState = &scene->actors[0];
    EggmanEscapeActor *mobileState = &scene->actors[1];
    SpriteInstance *sprEggman = (SpriteInstance *)&scene->sprites[0];
    SpriteInstance *sprMobile = (SpriteInstance *)&scene->sprites[1];
    s32 cosVal, sinVal;

    switch (eggmanState->state) {
        case 0: {
            eggmanState->timer = 0x4BU;
            eggmanState->state = 10;
        } break;

        case 10: {
            if (--eggmanState->timer == 0) {
                eggmanState->qMotionX = 0;
                eggmanState->qMotionY = -0x100;
                eggmanState->state = 20;
            }
        } break;

        case 20: {
            eggmanState->qPos.y += eggmanState->qMotionY;
            if (I(eggmanState->qPos.y) <= 110) {
                eggmanState->timer = 0x28U;
                eggmanState->state = 30;
                break;
            }
        } break;

        case 30: {
            if (--eggmanState->timer == 0) {
                eggmanState->qMotionX = 0x180;
                eggmanState->qMotionY = 0;
                eggmanState->state = 40;
                sprEggman->animId = ANIMATION_EGGMAN_SIDE;
                sprEggman->variant = 8;
                sprEggman->lastVariantId = -1;
                sprEggman->frameFlags |= 0x400;
                sprMobile->frameFlags |= 0x400;
                m4aSongNumStart(SFX_VOICE_EGGMAN_YOURE_GOING_TO_PAY_FOR_THIS);
            }
        } break;

        case 40: {
            eggmanState->qPos.x += eggmanState->qMotionX;
            if (I(eggmanState->qPos.x) >= 2340) {
                eggmanState->counter = 0U;
                eggmanState->timer = 0x20U;
                eggmanState->qMotionX = eggmanState->qPos.x;
                eggmanState->qMotionY = eggmanState->qPos.y;
                eggmanState->state = 50;
                m4aSongNumStart(SFX_VOICE_EGGMAN_OW);
            } else if (I(eggmanState->qPos.x) > 0x833) {
                eggmanState->qMotionX = 0x180;
            }
        } break;

        case 50:
            eggmanState->qPos.x = eggmanState->qMotionX + Q(kBossFinalBodyShakeOffsets[eggmanState->counter][0]);
            eggmanState->qPos.y = eggmanState->qMotionY + Q(kBossFinalBodyShakeOffsets[eggmanState->counter][1]);
            eggmanState->counter = (u16)((eggmanState->counter + 1) % 8u);
            if (--eggmanState->timer == 0) {
                eggmanState->qMotionY = 0x80;
                eggmanState->state = 100;
                m4aSongNumStart(SFX_BOSS_EXPLOSION);
            }
            break;

        case 100:
            eggmanState->counter = (u16)((eggmanState->counter + 8) & 0x1FF);
            cosVal = SIN(eggmanState->counter) / 0x40;
            eggmanState->qPos.x += cosVal;
            eggmanState->qPos.y += eggmanState->qMotionY;
            if (++eggmanState->timer > 9) {
                if (!(gStageData.timer & 3)) {
                    s32 x, y;
                    burstAngle = LCG_NEXT_U32() & 0x3FF;
                    burstRadius = LCG_NEXT_U32() % 16u;
                    cosVal = ((u32)(COS(burstAngle) * burstRadius) >> 6);
                    sinVal = ((u32)(SIN(burstAngle) * burstRadius) >> 6);
                    BossExtra_SpawnBlastParticle(I(eggmanState->qPos.x + cosVal), I(eggmanState->qPos.y + sinVal), 0x100, 0x200, 0x1E,
                                              scene->tilePoolBlastParticles);
                }
                if ((I(eggmanState->qPos.x) <= 2454) && !(0x3F & eggmanState->timer)) {
                    m4aSongNumStart(0x221U);
                }
            }
            if (eggmanState->timer == 10) {
                sprEggman->animId = ANIMATION_EGGMAN_SIDE;
                sprEggman->variant = 4;
                sprEggman->lastVariantId = -1;
            }
            if (I(eggmanState->qPos.y) >= 250) {
                eggmanState->state = 200;
                break;
            }
            break;
        case 1000:
            eggmanState->timer = 75;
            eggmanState->state = 1010;
            break;

        case 1010:
            if (--eggmanState->timer == 0) {
                eggmanState->qMotionX = 0;
                eggmanState->qMotionY = -0x100;
                eggmanState->state = 1020;
                break;
            }
            break;

        case 1020: {
            s32 max = 0x6E;
            eggmanState->qPos.y += eggmanState->qMotionY;

            if (I(eggmanState->qPos.y) <= max) {
                eggmanState->timer = 0x28;
                eggmanState->state = 1030;
            }
        } break;

        case 1030: {
            if (--eggmanState->timer == 0) {
                eggmanState->qMotionX = 0x180;
                eggmanState->qMotionY = 0;
                eggmanState->state = 1040;
                sprEggman->animId = ANIMATION_EGGMAN_SIDE;
                sprEggman->variant = 8;
                sprEggman->lastVariantId = -1;
                sprEggman->frameFlags |= 0x400;
                sprMobile->frameFlags |= 0x400;
                m4aSongNumStart(SFX_VOICE_EGGMAN_YOURE_GOING_TO_PAY_FOR_THIS);
            }
        } break;

        case 1040: {
            eggmanState->qPos.x += eggmanState->qMotionX;
            if (I(eggmanState->qPos.x) >= 2300) {
                eggmanState->qMotionX = -0x100;
                sprEggman->animId = ANIMATION_EGGMAN_SIDE;
                sprEggman->variant = 0;
                sprEggman->lastVariantId = -1;
                sprEggman->frameFlags &= ~0x400;
                sprMobile->frameFlags &= ~0x400;
                eggmanState->state = 1050;
            } else {
                if (I(eggmanState->qPos.x) >= 2000) {
                    eggmanState->qMotionX = 0x280;
                }
            }
        } break;

        case 1050: {
            eggmanState->qPos.x += eggmanState->qMotionX;
            if (I(eggmanState->qPos.x) <= 2235) {
                eggmanState->state = 1060;
            }
        } break;

        case 1060:
            break;

        case 1070:
            sprEggman->animId = ANIMATION_EGGMAN_SIDE;
            sprEggman->variant = 8;
            sprEggman->lastVariantId = -1;
            eggmanState->state = 1060;
            break;

        case 1080:
            sprEggman->animId = ANIMATION_EGGMAN_SIDE;
            sprEggman->variant = 12;
            sprEggman->lastVariantId = -1;
            sprEggman->oamOrderBits = 0x280;
            sprMobile->animId = ANIMATION_NEO_EGGMOBILE;
            sprMobile->variant = 5;
            sprMobile->lastVariantId = -1;
            sprMobile->oamOrderBits = 0x2C0;
            sprEggman->frameFlags |= 0x3E;
            sprMobile->frameFlags |= 0x3F;
            scene->tfRotation = 0x380;
            eggmanState->state = 1060;
            break;
        case 1100:
            eggmanState->qMotionX = 0;
            eggmanState->qMotionY = 0x800;
            eggmanState->state = 1110;
            break;
        case 1110:
            eggmanState->qPos.x += eggmanState->qMotionX;
            eggmanState->qPos.y += eggmanState->qMotionY;
            if (I(eggmanState->qPos.y) >= gCameraState.y + 121) {
                ScreenShake_Start(0x800U, 0x40U, 0U, -1U, 0x91U);
                m4aSongNumStart(SFX_VOICE_EGGMAN_OW);
                eggmanState->qMotionY = -0x400;
                eggmanState->state = 1120;
            }
            break;
        case 1120:
            eggmanState->qMotionY += 0x2A;
            eggmanState->qPos.y += eggmanState->qMotionY;
            if (scene->tfRotation != 0x300) {
                scene->tfRotation -= 8;
            }
            if ((I(eggmanState->qPos.y) >= (s32)(gCameraState.y + 0x79)) && ((s32)eggmanState->qMotionY > 0)) {
                eggmanState->qMotionY = 0;
                eggmanState->state = 1130;
            }
            break;

        case 1130:
            eggmanState->timer = 0x4E2U;
            eggmanState->state = 1140;
            break;

        case 1140:
            if (--eggmanState->timer == 0) {
                eggmanState->state = 1170;
                break;
            }
            break;

        case 1170:
            scene->tfRotation = (scene->tfRotation + 8) & 0x3FF;
            if (scene->tfRotation == 0) {
                eggmanState->timer = 0xB4;
                eggmanState->state = 1180;
            }
            break;
        case 1150:
            if (--eggmanState->timer == 0) {
                eggmanState->timer = 300;
                eggmanState->state = 1160;
            }
            break;

        case 1160:
            if (--eggmanState->timer == 0) {
                eggmanState->state = 1170;
                break;
            }
            break;
        case 1180:
            if (--eggmanState->timer == 0) {
                eggmanState->qMotionX = 0x400;
                eggmanState->qMotionY = -0x400;
                eggmanState->state = 1190;
                m4aSongNumStart(SFX_AIR_DASH);
            }
            break;
        case 1190:
            eggmanState->qPos.x += eggmanState->qMotionX;
            eggmanState->qPos.y += eggmanState->qMotionY;
            if (eggmanState->qPos.y < 0) {
                eggmanState->state = 0x7D0;
                break;
            }
            break;
    }

    mobileState->qPos.x = eggmanState->qPos.x;
    mobileState->qPos.y = eggmanState->qPos.y;
}

void BossFinalEscape_UpdateGemerl(EggmanEscapeScene *sceneEggman)
{
    EggmanEscapeActor *gemerlState = &sceneEggman->actors[2];
    SpriteInstance *sprGemerl = (SpriteInstance *)&sceneEggman->sprites[2];

    switch (gemerlState->state) {
        case 0:
            gemerlState->timer = 0x4B;
            gemerlState->state = 10;
            break;
        case 10:
            if (--gemerlState->timer == 0) {
                gemerlState->qMotionX = 0;
                gemerlState->qMotionY = -0x100;
                gemerlState->state = 20;
            }
            break;
        case 20:
            gemerlState->qPos.y += gemerlState->qMotionY;
            if (I(gemerlState->qPos.y) > 0x8E) {
                return;
            }
            gemerlState->timer = 0x28;
            gemerlState->state = 30;
            break;

        case 30:
            if (--gemerlState->timer == 0) {
                gemerlState->qMotionX = 0x180;
                gemerlState->qMotionY = 0;
                gemerlState->state = 40;
                sprGemerl->animId = ANIMATION_GEMERL_HOVER_AWAY;
                sprGemerl->variant = 0;
                sprGemerl->lastVariantId = -1;
                sprGemerl->frameFlags |= 0x400;
            }
            break;
        case 40:
            gemerlState->qPos.x += gemerlState->qMotionX;
            if (I(gemerlState->qPos.x) >= 2074) {
                gemerlState->qMotionX = 0x100;
                gemerlState->state = 50;
            }
            break;
        case 50:
            gemerlState->qPos.x += gemerlState->qMotionX;
            if (I(gemerlState->qPos.x) >= 2291) {
                gemerlState->qMotionX = 0;
                gemerlState->qMotionY = 0x80;
                gemerlState->timer = 60;
                gemerlState->state = 60;
            }
            break;
        case 60:
            gemerlState->qPos.y += gemerlState->qMotionY;
            if (I(gemerlState->qPos.y) >= 180) {
                sprGemerl->animId = ANIMATION_GEMERL_DASH;
                sprGemerl->variant = 1;
                sprGemerl->lastVariantId = -1;
                gemerlState->timer = 0x14;
                gemerlState->state = 70;
            }
            break;
        case 70:
            if (--gemerlState->timer == 0) {
                gemerlState->timer = 0x3C;
                gemerlState->state = 80;
                sprGemerl->animId = ANIMATION_GEMERL_IDLE;
                sprGemerl->variant = 0;
                sprGemerl->lastVariantId = -1;
            }
            break;
        case 80:
            if (--gemerlState->timer == 0) {
                gemerlState->timer = 0x96;
                gemerlState->state = 90;
                sprGemerl->animId = ANIMATION_GEMERL_DASH;
                sprGemerl->variant = 2;
                sprGemerl->lastVariantId = -1;
                sprGemerl->frameFlags &= ~0x400;
            }
            break;
        case 90:
            if (--gemerlState->timer == 0) {
                gemerlState->qMotionX = 0x100;
                gemerlState->qMotionY = -0x400;
                sprGemerl->animId = ANIMATION_GEMERL_HOVER_AWAY;
                sprGemerl->variant = 0;
                sprGemerl->lastVariantId = -1;
                sprGemerl->frameFlags |= 0x400;
                gemerlState->state = 100;
                m4aSongNumStart(SFX_JUMP);
            }
            break;
        case 100:
            gemerlState->qMotionY += 0x2A;
            gemerlState->qPos.x += gemerlState->qMotionX;
            gemerlState->qPos.y += gemerlState->qMotionY;
            if (I(gemerlState->qPos.y) >= 250) {
                gemerlState->state = 200;
            }
            break;
        case 1000:
            gemerlState->timer = 0x4B;
            gemerlState->state = 1010;
            return;
        case 1010:
            if (--gemerlState->timer == 0) {
                gemerlState->qMotionX = 0;
                gemerlState->qMotionY = -0x100;
                gemerlState->state = 1020;
            }
            break;
        case 1020:
            gemerlState->qPos.y += gemerlState->qMotionY;
            if (I(gemerlState->qPos.y) <= 142) {
                gemerlState->timer = 0x28;
                gemerlState->state = 1030;
            }
            break;
        case 1030:
            if (--gemerlState->timer == 0) {
                gemerlState->qMotionX = 0x180;
                gemerlState->qMotionY = 0;
                gemerlState->state = 0x410;
                sprGemerl->animId = ANIMATION_GEMERL_HOVER_AWAY;
                sprGemerl->variant = 0;
                sprGemerl->lastVariantId = -1;
                sprGemerl->frameFlags |= 0x400;
            }
            break;
        case 1040:
            gemerlState->qPos.x += gemerlState->qMotionX;
            if (I(gemerlState->qPos.x) >= 2220) {
                gemerlState->qMotionX = 0;
                gemerlState->qMotionY = 0x200;
                gemerlState->timer = 0x3C;
                gemerlState->state = 1050;
            } else if (I(gemerlState->qPos.x) >= 1900) {
                gemerlState->qMotionX = 0x200;
            }

            break;
        case 1050:
            gemerlState->qPos.y += gemerlState->qMotionY;
            if (I(gemerlState->qPos.y) >= 180) {
                sprGemerl->animId = ANIMATION_GEMERL_DASH;
                sprGemerl->variant = 1;
                sprGemerl->lastVariantId = -1;
                gemerlState->timer = 0x14;
                gemerlState->state = 1060;
            }
            break;

        case 1060:
            if (--gemerlState->timer == 0) {
                gemerlState->timer = 0xB4;
                gemerlState->state = 1070;
                sprGemerl->animId = ANIMATION_GEMERL_SNIFF;
                sprGemerl->variant = 0;
                sprGemerl->lastVariantId = -1;
            }
            break;
        case 1070:
            if (--gemerlState->timer == 0) {
                gemerlState->timer = 0xA;
                gemerlState->state = 1075;
                sprGemerl->animId = ANIMATION_GEMERL_DASH;
                sprGemerl->variant = 0;
                sprGemerl->lastVariantId = -1;
                sprGemerl->frameFlags &= ~0x400;
                m4aSongNumStart(SFX_GEMERL_DASH);
            } else if ((gemerlState->timer & 0x3F) == 0) {
                m4aSongNumStart(SFX_GEMERL_STAGGER);
            }
            break;
        case 1075:
            if (--gemerlState->timer == 0) {
                gemerlState->qMotionX = -0x400;
                gemerlState->state = 1080;
            }
            break;

        case 1080:
            gemerlState->qPos.x += gemerlState->qMotionX;
            if (I(gemerlState->qPos.x) <= 2140) {
                sprGemerl->animId = ANIMATION_GEMERL_SNIFF;
                sprGemerl->variant = 0;
                sprGemerl->lastVariantId = -1;
                gemerlState->qMotionX = 0;
                gemerlState->qMotionY = 0;
                gemerlState->timer = 0x78;
                gemerlState->state = 1090;
                m4aSongNumStop(SFX_GEMERL_DASH);
                return;
            }
            break;

        case 1090:
            if (--gemerlState->timer == 0) {
                sprGemerl->animId = ANIMATION_GEMERL_TRANSFORM_INTO_ULTIMATE;
                sprGemerl->variant = 0;
                sprGemerl->lastVariantId = -1;
                gemerlState->timer = 0xB4;
                gemerlState->state = 1100;
            }
            break;
        case 1100:
            if (--gemerlState->timer == 0) {
                sprGemerl->animId = ANIMATION_GEMERL_TRANSFORM_INTO_ULTIMATE;
                sprGemerl->variant = 1;
                sprGemerl->lastVariantId = -1;
                gemerlState->qMotionY = -0x80;
                gemerlState->state = 1110;
                return;
            }
            break;
        case 1110:
            gemerlState->qPos.y += gemerlState->qMotionY;
            if (gBlendRegs.fadeAmount == 0x10) {
                gemerlState->state = 1120;
            }
            break;
        case 1120:
            VramHeap_Release(sceneEggman->tilePoolGemerl);
            sceneEggman->tilePoolGemerl = NULL;
            gemerlState->state = 2000;
            break;
    }
}

void BossFinal_DrawPlatforms(BossFinalRobo *boss)
{
    u8 i;

    for (i = 0; i < ARRAY_COUNT(boss->sprFloatPlates); i++) {
        SpriteInstance *s = &boss->sprFloatPlates[i];
        s->x = I(boss->platforms[i].qPos.x) - gCameraState.x;
        s->y = I(boss->platforms[i].qPos.y) - gCameraState.y;
        SpriteDraw_Emit(s);
    }
}

void BossFinal_FreePlatformVram(BossFinalRobo *boss)
{
    u8 *vramTiles;

    vramTiles = boss->sprFloatPlates[0].tiles;
    if (vramTiles != NULL) {
        VramHeap_Release(vramTiles);
        boss->sprFloatPlates[0].tiles = NULL;
    }
}

void BossFinal_PushPlatformByHand(BossFinalRobo *boss, u8 handIndex, u8 platformIndex)
{
    if (boss->platforms[platformIndex].qSpeedY <= 0) {
        s32 diffY = boss->hands[handIndex].qPos.y - boss->platforms[platformIndex].qPos.y;
        s32 absDiffY = ABS(diffY);
        diffY = I(absDiffY);
        if (diffY < 20) {
            boss->platforms[platformIndex].qSpeedY = boss->hands[handIndex].qVelocity.y;
            boss->platforms[platformIndex].phase = 0x64;
            m4aSongNumStart(0x23AU);
        }
    }
}

void BossFinalEmeralds_Create(u8 cutsceneScript)
{
    BossFinalEmeraldScene *sceneSuperSonic;

    sceneSuperSonic = TASK_PAYLOAD(Tasks_Spawn(BossFinalEmeralds_TaskRunScript, sizeof(BossFinalEmeraldScene), 0x2200U, 0U,
                                           BossFinalEmeralds_OnDestroy));
    sceneSuperSonic->scriptId = cutsceneScript;
    sceneSuperSonic->scriptTimer = 1;
    sceneSuperSonic->scriptPhase = 0;
    sceneSuperSonic->emeraldPhase = 0;
    sceneSuperSonic->keysPlayer2 = 0;
    sceneSuperSonic->keysPlayer1 = 0;
    sceneSuperSonic->vramEmeralds = VramHeap_Acquire(28);
    BossFinalEmeralds_InitSprites(sceneSuperSonic);
}

void BossFinal_OnDestroy(TaskNode *t)
{
    BossFinalRobo *boss = TASK_PAYLOAD(t);

    if (boss->vramOrbs != NULL) {
        VramHeap_Release(boss->vramOrbs);
        boss->vramOrbs = NULL;
    }

    BossFinalHand_FreeVram(boss);
    BossFinal_FreeCockpitVram(boss);
    BossFinal_FreePlatformVram(boss);
}

void BossFinalPlayer_EnterTransformPose(PlayerActor *p)
{
    p->identityBits.animState = PAS_SUPER_SONIC_TRANSFORMATION_0;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    PlayerState_AssignHandler(p, BossFinalPlayer_CbTransformHold);
    BossFinalPlayer_CbTransformHold(p);
}

void BossFinalPlayer_CbTransformHold(PlayerActor *p) { }

void BossFinalPlayer_CbPoseHold(PlayerActor *p);
void BossFinal_TaskAwaitCoopStart(void);
void BossFinal_TaskAwaitCoopRelease(void);
void BossFinalPlayer_EnterCaughtPose(PlayerActor *p)
{
    p->qSpeedGround = 0;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    p->identityBits.animState = PAS_FINAL_BOSS_CAUGHT;
    PlayerState_AssignHandler(p, BossFinalPlayer_CbPoseHold);
    BossFinalPlayer_CbPoseHold(p);
}

void BossFinalPlayer_EnterIdlePose(PlayerActor *p)
{
    p->qSpeedGround = 0;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    p->identityBits.animState = PAS_IDLE;
    PlayerState_AssignHandler(p, BossFinalPlayer_CbPoseHold);
    BossFinalPlayer_CbPoseHold(p);
}

void BossFinalPlayer_CbPoseHold(PlayerActor *p) { }

void BossFinal_TaskAwaitPlayers(void)
{
    BossFinalRobo *boss = TASK_PAYLOAD(gRunningTask);
    PlayerActor *p = boss->playerPair[0];

    BossFinal_UpdatePlatforms(boss);
    BossFinal_DrawPlatforms(boss);
    if (I(p->qWorldX) > 1644) {
        gCameraState.limitTop = 0x10;
        BossFinal_InitBody(boss);
        BossFinal_InitCockpit(boss);
        BossFinalHand_InitSprites(boss);
        BossFinal_InitOrbs(boss);
        boss->orbSpeedIndex = 0;
        boss->timer = 1;
        boss->phase = 0;
        gRunningTask->entryFn = (void (*)())BossFinal_TaskAppear;
    }
}

void BossFinal_TaskInit(void)
{
    BossFinalRobo *boss = TASK_PAYLOAD(gRunningTask);
    void (*unusedHandler)(BossFinalRobo *);

    BossFinal_UpdatePlatforms(boss);
    BossFinal_DrawPlatforms(boss);
    if (*boss->controlFlagPtr == 3) {
        Tasks_Kill(gRunningTask);
        return;
    }
    if ((BossCommon_BeginCoopRegroup() << 0x18) != 0) {
        gRunningTask->entryFn = BossFinal_TaskAwaitCoopStart;
    } else {
        gRunningTask->entryFn = BossFinal_TaskIntro;
    }
}

void BossFinal_TaskAwaitCoopStart(void)
{
    BossFinalRobo *boss = TASK_PAYLOAD(gRunningTask);

    if (*boss->controlFlagPtr == 3) {
        Tasks_Kill(gRunningTask);
        return;
    }
    BossFinal_UpdatePlatforms(boss);
    BossFinal_DrawPlatforms(boss);
    if ((*boss->controlFlagPtr == 2) && ((BossCommon_PollCoopRegroup() << 0x18) != 0)) {
        BossFinal_ScriptPlayers(0U);
        BossFinal_ScriptPlayers(0xAU);
        BossFinal_ScriptPlayers(0xBU);
        gRunningTask->entryFn = BossFinal_TaskAwaitCoopRelease;
    }
}

void BossFinal_TaskAwaitCoopRelease(void)
{
    BossFinalRobo *boss = TASK_PAYLOAD(gRunningTask);
    if (*boss->controlFlagPtr == 3) {
        Tasks_Kill(gRunningTask);
        return;
    }
    BossFinal_UpdatePlatforms(boss);
    BossFinal_DrawPlatforms(boss);
    if (*boss->controlFlagPtr == 2) {
        boss->timer = 5;
        boss->phase = 0xA;
        BossCommon_SeedCoopRandom();
        gRunningTask->entryFn = (void (*)())BossFinal_TaskIntro;
    }
}

void BossFinalPlayer_EnterCaughtHold(PlayerActor *p)
{
    p->qSpeedGround = 0;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    p->identityBits.animState = PAS_FINAL_BOSS_CAUGHT;
    PlayerState_AssignHandler(p, BossFinalPlayer_CbCaughtHold);
    BossFinalPlayer_CbCaughtHold(p);
}

void BossFinalPlayer_CbCaughtHold(PlayerActor *p) { }

void BossFinal_FreeCockpitVram(BossFinalRobo *boss)
{
    if (boss->sprGlass.tiles != NULL) {
        VramHeap_Release(boss->sprGlass.tiles);
        boss->sprGlass.tiles = NULL;
    }

    if (boss->sprEggman.tiles != NULL) {
        VramHeap_Release(boss->sprEggman.tiles);
        boss->sprEggman.tiles = NULL;
    }
}

void BossFinal_SetEggmanAnim(BossFinalRobo *boss, u8 partIndex, u8 animIndex)
{
    if (partIndex == 0) {
        SpriteInstance *s = &boss->sprEggman;
        s->animId = kBossFinalEggmanAnims[animIndex][0];
        s->variant = kBossFinalEggmanAnims[animIndex][1];
    }
}

void BossFinalHand_FreeVram(BossFinalRobo *boss)
{
    if (boss->sprHands[0].tiles != NULL) {
        VramHeap_Release(boss->sprHands[0].tiles);
        boss->sprHands[0].tiles = NULL;
    }

    if (boss->sprHands[1].tiles != NULL) {
        VramHeap_Release(boss->sprHands[1].tiles);
        boss->sprHands[1].tiles = NULL;
    }
}

void BossFinalHand_SetAnim(BossFinalRobo *boss, u8 handIndex, u8 animIndex)
{
    SpriteInstance *s;

    switch (handIndex) {
        case 0: {
            s = &boss->sprHands[0];
            s->animId = kBossFinalLeftHandAnimPairs[animIndex][0];
            s->variant = kBossFinalLeftHandAnimPairs[animIndex][1];
        } break;
        case 1: {
            s = &boss->sprHands[1];
            s->animId = kBossFinalRightHandAnimPairs[animIndex][0];
            s->variant = kBossFinalRightHandAnimPairs[animIndex][1];
        } break;
        default:
            return;
    }
}

void BossFinalHand_ModeIdle(void) { }

void BossFinalHand_ModeIdleAlt(void) { }

void BossFinalHand_ModeIdleSpare(void) { }

// TODO: Unused?
void BossFinalHand_HurtPlayersOffPlatforms(SpriteInstance *hurtSprite, s32 qWorldX, s32 qWorldY)
{
    PlayerActor *player;
    BossFinalRobo *boss = TASK_PAYLOAD(gRunningTask);
    u8 i;

    for (i = 0; i < ARRAY_COUNT(boss->playerPair); i++) {
        player = boss->playerPair[i];
        if (EntitiesManager_IsPlayerOutOfLocalPlay(player) == 0) {
            if (player->moveState & MOVE_FLAG_ON_ENTITY) {
                if ((player->touchedSprite == &boss->sprFloatPlates[0]) || (player->touchedSprite == &boss->sprFloatPlates[1])
                    || (player->touchedSprite == &boss->sprFloatPlates[2]) || (player->touchedSprite == &boss->sprFloatPlates[3])) {
                    Player_HurtOnSpriteHitbox(hurtSprite, I(qWorldX), I(qWorldY), 0, player);
                }
            } else {
                Player_HurtOnSpriteHitbox(hurtSprite, I(qWorldX), I(qWorldY), 0, player);
            }
        }
    }
}

void BossFinal_BeginDefeatWait(BossFinalRobo *boss)
{
    u8 lives;

    // TODO: Ternary op?
    if (boss->lives != 0) {
        lives = boss->lives - 1;
    } else {
        lives = 0;
    }
    boss->timer = (u16)kBossFinalDefeatDelays[lives];
    boss->phase = 0;
    boss->attackId = 5;
}

void BossFinal_SetPhaseByKind(BossFinalRobo *boss, u8 kind)
{
    switch (kind) {
        case 0:
            boss->phase = 10;
            break;
        case 1:
            boss->phase = 100;
            break;
    }
}

void BossFinal_ResetEggmanFace(BossFinalRobo *boss)
{
    boss->damageTimer = 0x3C;
    {
        SpriteInstance *s = &boss->sprEggman;
        s->animId = kBossFinalEggmanAnims[0][0];
        s->variant = kBossFinalEggmanAnims[0][1];
    }
}

void BossFinalEmeralds_OnDestroy(TaskNode *t)
{
    BossFinalEmeraldScene *sceneSuperSonic = TASK_PAYLOAD(t);
    gStageData.stageState = STAGE_STATE_FINISHED;

    if (sceneSuperSonic->vramEmeralds != NULL) {
        VramHeap_Release(sceneSuperSonic->vramEmeralds);
        sceneSuperSonic->vramEmeralds = NULL;
    }
}

void BossFinalEscape_OnDestroy(TaskNode *t)
{
    EggmanEscapeScene *scene = TASK_PAYLOAD(t);

    if (scene->tilePoolBlastParticles != NULL) {
        VramHeap_Release(scene->tilePoolBlastParticles);
        scene->tilePoolBlastParticles = NULL;
    }
    if (scene->tilePoolEggman != NULL) {
        VramHeap_Release(scene->tilePoolEggman);
#ifdef APPLY_ORIGINAL_BUGFIXES
        scene->tilePoolEggman = NULL;
#endif
    }
    if (scene->tilePoolGemerl != NULL) {
        VramHeap_Release(scene->tilePoolGemerl);
#ifdef APPLY_ORIGINAL_BUGFIXES
        scene->tilePoolGemerl = NULL;
#endif
    }
}
