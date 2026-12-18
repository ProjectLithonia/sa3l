#include "global.h"
#include "core.h"
#include "trig.h"
#include "mp_link_sync.h"
#include "lib/m4a/m4a.h"
#include "malloc_vram.h"
#include "game/bosses.h"
#include "game/save.h" // DIFFICULTY_LEVEL_STANDARD
#include "game/sa3/stage/stage.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/shared/stage/screen_shake.h"
#include "game/shared/stage/terrain_collision.h"
#include "game/sa3/bosses/gemerl.h"
#include "game/sa3/bosses/eggman_escape.h"
#include "game/shared/stage/music_manager.h"
#include "game/shared/stage/player.h"
#include "constants/animations.h"
#include "constants/move_states.h"
#include "constants/songs.h"

#define EGGCUBE_CONFETTI_SPRITE_TOTAL    8u
#define EGGCUBE_CONFETTI_PIECE_TOTAL 24u

typedef struct {
    /* 0x000 */ s32 qWorldX;
    /* 0x004 */ s32 qWorldY;
    /* 0x008 */ s32 qSpeedX;
    /* 0x00C */ s32 qMoveProgress;
    /* 0x010 */ u16 moveMode;
    /* 0x012 */ u8 isIntro;
    /* 0x013 */ u8 isAttacking;
    /* 0x014 */ u8 *bossPhase;
    /* 0x018 */ u8 attackKind;
    /* 0x019 */ s8 hitCooldown;
    /* 0x01A */ u8 bounceCount;
    /* 0x01B */ u8 guardSpawnParity;
    /* 0x01C */ u8 isAlive;
    /* 0x01D */ u8 musicIntense;
    /* 0x01E */ u16 reserved1E;
    /* 0x020 */ s16 countdown;
    /* 0x022 */ u16 cockpitRotation;
    /* 0x024 */ u16 cockpitState;
    /* 0x026 */ s16 cockpitTimer;
    /* 0x028 */ s16 armRotation;
    /* 0x02A */ s8 swingCount;
    /* 0x02A */ u8 swingStage;
    /* 0x02C */ u16 stateTimer;
    /* 0x02E */ s16 reserved2E;
    /* 0x030 */ s16 platformVariant;
    /* 0x032 */ u8 confinePlayers;
    /* 0x033 */ u8 pad33;
    /* 0x033 */ u8 *tilePoolSpray;
    /* 0x038 */ u8 *tilePoolBody;
    /* 0x03C */ u8 *tilePoolConfetti;
    /* 0x040 */ PlayerActor *playerPair[2];
    /* 0x048 */ SpriteInstance sprPlatformTrim;
    /* 0x070 */ SpriteInstance sprStandPlatform;
    /* 0x098 */ s32 qCockpitX;
    /* 0x09C */ s32 qCockpitY;
    /* 0x0A0 */ s32 qCockpitOffsetX;
    /* 0x0A4 */ s32 qCockpitOffsetY;
    /* 0x0A8 */ s32 qArmX;
    /* 0x0AC */ s32 qArmY;
    /* 0x0B0 */ s32 qArmVelX;
    /* 0x0B4 */ s32 qArmVelY;
    /* 0x0B8 */ s32 qPartX;
    /* 0x0BC */ s32 qPartY;
    /* 0x0C0 */ u8 padC0[0x8];
    /* 0x0C8 */ u8 *tilePoolCockpit;
    /* 0x0CC */ u8 *tilePoolMace;
    /* 0x0D0 */ SpriteInstance sprCockpit;
    /* 0x0F8 */ SpriteAffineParams tfCockpit;
    /* 0x104 */ SpriteInstance sprMace;
    /* 0x0F8 */ SpriteAffineParams tfMace;
    /* 0x138 */ SpriteInstance sprMaceNodes[2];
} Boss4Cube; /* 0x188 */

typedef struct {
    /* 0x00 */ Boss4Cube *boss;
    /* 0x04 */ SpriteInstance s;
    /* 0x2C */ s32 qWorldX;
    /* 0x30 */ s32 qWorldY;
    /* 0x34 */ s16 qVelX;
    /* 0x36 */ s16 qVelY;
    /* 0x38 */ u8 hasBounced;
    /* 0x39 */ u8 despawnTimer;
    /* 0x3A */ u8 pad3A[2];
} Boss4Guard;

typedef struct {
    /* 0x000 */ u8 pad00[8];
    /* 0x008 */ SpriteInstance pieceSprites[8];
    /* 0x148 */ s32 qPiecePos[24 * 2];
    /* 0x268 */ s16 qPieceVel[24 * 2];
    /* 0x268 */ u8 framesLeft;
} Boss4ConfettiBurst; /* 0x26C */

typedef struct {
    /* 0x00 */ Boss4Cube *boss;
    /* 0x04 */ u16 isActive;
    /* 0x04 */ u16 state;
    /* 0x04 */ s16 timer;
    /* 0x04 */ u16 phaseAngle;
    /* 0x04 */ s32 qOffsetY;
    /* 0x04 */ s16 swayAmplitude;
    /* 0x04 */ s16 pad12;
} Boss4SwayPlatform;

void Boss4_TaskSelectIntro(void);
void Boss4_TaskAwaitTrigger(void);
void Boss4_TaskAwaitPlayers(void);
void Boss4_TaskIntro(void);
void Boss4_TaskFight(void);
void Boss4_UpdateMovement(Boss4Cube *boss);
bool32 Boss4_CollidePlayer(PlayerActor *p);
void Boss4_TaskDefeatedFall(void);
void Boss4_ChooseAttack(Boss4Cube *boss);
void Boss4_Draw(Boss4Cube *boss);
void Boss4_SetPlatformVariant(Boss4Cube *boss, u8 param1);
void Boss4Guard_TaskFall(void);
void Boss4Confetti_Spawn(Boss4Cube *boss);
void Boss4Guard_Spawn(Boss4Cube *boss, u8 param1);
void Boss4Confetti_TaskUpdate(void);
void Boss4_InitCockpit(Boss4Cube *boss);
void Boss4_UpdateCockpit(Boss4Cube *boss);
void Boss4_DrawCockpit(Boss4Cube *boss);
void Boss4Arm_InitSprites(Boss4SwayPlatform *strc14, u8 index);
void Boss4Arm_UpdateMissile(Boss4SwayPlatform *strc14, Boss4Cube *boss);
void Boss4Arm_UpdateMace(Boss4SwayPlatform *strc14, Boss4Cube *boss);
void Boss4_TakeHit(Boss4Cube *boss);
void Boss4_TaskAwaitHostDefeat(void);
void Boss4_SetMoveMode(Boss4Cube *boss, u16 param1);
void Boss4_SetCockpitAnim(Boss4Cube *boss, u8 param1);
void Boss4_AllocArmVram(Boss4Cube *boss);
void Boss4_BeginDefeat(Boss4Cube *boss);
void Boss4Arm_SpawnMace(Boss4Cube *boss);
void Boss4Arm_SpawnClown(Boss4Cube *boss);
void Boss4Arm_SpawnMissile(Boss4Cube *boss);
void Boss4Arm_UpdateClown(Boss4Cube *boss);
void Boss4Arm_Draw(Boss4Cube *boss);
void Boss4_TakeHitFromHost(Boss4Cube *boss, u8 param1);
void Boss4Arm_TaskClown(void);
void Boss4_TaskDefeatedExit(void);
void BossCommon_ReleasePlayers(void);

void Boss4Arm_TaskMace(void);
void Boss4Arm_OnDestroy(struct TaskNode *t);
void Boss4Arm_TaskMissile(void);

void Boss4_OnDestroy(struct TaskNode *t);
extern void EggmanEscape_Create(s32 *, NoArgCallback);
extern bool32 BossCommon_IsCheeseColliding(SpriteInstance *);

const u16 kBoss4GuardSpawnIntervals[4] = {
    0x0276,
    0x021C,
    0x0168,
    0x00E1,
};

static inline void Boss4_SetMoveModeInline(Boss4Cube *boss, u16 newMode)
{
    if (boss->moveMode != newMode) {
        boss->moveMode = newMode;
        switch (boss->moveMode) {
            case 0:
                boss->bounceCount = 0;
                boss->qSpeedX = 0;
                boss->qMoveProgress = 0;
                break;
            case 1:
                boss->qSpeedX = -8;
                boss->qMoveProgress = 0;
                break;
            case 2:
                boss->qSpeedX = 0x80;
                boss->qMoveProgress = 0;
                if (I(boss->qWorldX) > 0x66F) {
                    boss->moveMode = 3U;
                }
                break;
            case 4:
                boss->bounceCount = 0;
                boss->qSpeedX = 0x800;
                boss->qMoveProgress = 0;
                break;
        }
    }
}

TaskNode *Boss4_Create(u8 *bossPhase, s32 worldX, s32 worldY)
{
    TaskNode *t;
    SpriteInstance *s;
    Boss4Cube *boss;
    u8 *vram;
    void *unusedPtrA;
    void *unusedPtrB;

    t = Tasks_Spawn(Boss4_TaskSelectIntro, sizeof(Boss4Cube), 0x2100U, 0U, Boss4_OnDestroy);
    gStageData.bossTask = t;
    boss = TASK_PAYLOAD(t);
    boss->qWorldX = Q(1488);
    boss->qWorldY = Q(worldY);
    boss->stateTimer = 0;
    boss->attackKind = 0;
    boss->bossPhase = bossPhase;
    boss->hitCooldown = 0;
    boss->playerPair[0] = &gPlayers[PLAYER_SLOT_A];
    boss->playerPair[1] = &gPlayers[gPlayers->identityBits.partnerIndex];
    boss->countdown = 0x12C;
    boss->bounceCount = 0;
    boss->reserved2E = 0;
    boss->platformVariant = 0;
    boss->guardSpawnParity = 0;
    boss->isIntro = 1;
    boss->isAttacking = 0;
    boss->isAlive = 1;
    boss->musicIntense = 0;
    boss->reserved1E = 0;
    boss->confinePlayers = 0;
    Boss4_SetMoveMode(boss, 0);

    vram = VramHeap_Acquire(100);
    boss->tilePoolBody = vram;
    vram += 48 * TILE_SIZE_4BPP;
    boss->tilePoolConfetti = vram;
    vram += EGGCUBE_CONFETTI_SPRITE_TOTAL * TILE_SIZE_4BPP;

    s = &boss->sprStandPlatform;
    s->tiles = vram;
    s->oamOrderBits = 0x240;
    s->animId = 0x4C9;
    s->variant = 1;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->x = 0;
    s->y = 0;
    s->frameFlags = 0x1000;
    SpriteAnim_Step(s);

    vram += 28 * TILE_SIZE_4BPP;

    s = &boss->sprPlatformTrim;
    s->tiles = vram;
    s->oamOrderBits = 0x240;
    s->animId = 0x4CA;
    s->variant = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->x = 0;
    s->y = 0;
    s->frameFlags = 0x1000;
    SpriteAnim_Step(s);

    Boss4_InitCockpit(boss);
    Boss4_AllocArmVram(boss);
    boss->tilePoolSpray = NULL;

    BossCommon_SeedCoopRandom();

    return t;
}

void Boss4_TaskAwaitTrigger(void)
{
    Boss4Cube *boss = TASK_PAYLOAD(gRunningTask);
    PlayerActor *p, *partner;

    if (*boss->bossPhase == 3) {
        Tasks_Kill(gRunningTask);
        return;
    }

    Boss4_CollidePlayer(boss->playerPair[0]);
    Boss4_CollidePlayer(boss->playerPair[1]);
    Boss4_UpdateCockpit(boss);
    Boss4_Draw(boss);

    p = PLAYER_FROM_SLOT_A(PLAYER_SLOT_A);
    partner = PLAYER_FROM_SLOT_A(PLAYER_SLOT_B);

    if ((I(p->qWorldX) < 1342) && (partner->qWorldX > p->qWorldX)) {
        p->qWorldX = Q(1342);
    }

    if ((*boss->bossPhase == 2) && (BossCommon_PollCoopRegroup() != 0)) {
        gRunningTask->entryFn = Boss4_TaskAwaitPlayers;
    }
}

void Boss4_TaskAwaitPlayers(void)
{
    PlayerActor *p;
    PlayerActor *partner;
    s16 pid;
    Boss4Cube *boss = TASK_PAYLOAD(gRunningTask);

    if (*boss->bossPhase == 3) {
        Tasks_Kill(gRunningTask);
        return;
    }

    Boss4_CollidePlayer(boss->playerPair[0]);
    Boss4_CollidePlayer(boss->playerPair[1]);
    Boss4_UpdateCockpit(boss);
    Boss4_Draw(boss);

    if (*boss->bossPhase == 2) {
        for (pid = 0; pid < SOLO_TEAM_SIZE; pid++) {
            PlayerActor *p = &gPlayers[pid];
            if (I(p->qWorldX) < 1296 || I(p->qWorldX) >= 1712) {
                return;
            }
        }

        p = &gPlayers[gStageData.playerIndex];
        partner = &gPlayers[p->identityBits.partnerIndex];
        if (I(p->qWorldX) < 1342) {
            if (partner->qWorldX > p->qWorldX) {
                p->qWorldX = Q(1342);
            }
        }

        MusManager_RequestSong(50);
        boss->isAttacking = 1;
        gRunningTask->entryFn = Boss4_TaskIntro;
    }
}

void Boss4_TaskIntro(void)
{
    Boss4Cube *boss = TASK_PAYLOAD(gRunningTask);

    boss->stateTimer++;

    Boss4_CollidePlayer(boss->playerPair[0]);
    Boss4_CollidePlayer(boss->playerPair[1]);

    switch (boss->stateTimer) {
        case 60:
            Boss4_SetCockpitAnim(boss, 1);
            m4aSongNumStart(SFX_BOSS4_ATTACK_B);
            Boss4_SetPlatformVariant(boss, 1);
            boss->attackKind = 1;
            Boss4_ChooseAttack(boss);
            break;

        case 240:
            Boss4_SetCockpitAnim(boss, 0);
            SpriteAnim_Step(&boss->sprCockpit);
            break;

        case 300:
            Boss4_SetPlatformVariant(boss, 2);
            break;

        case 400:
            boss->stateTimer = 0;
            boss->attackKind = 1;
            boss->isIntro = 0;
            boss->isAttacking = 0;
            Boss4_SetPlatformVariant(boss, 0);
            Boss4_SetMoveMode(boss, 1);
            BossCommon_ResetCoopSync();
            gRunningTask->entryFn = Boss4_TaskFight;
            break;
    }

    Boss4_UpdateCockpit(boss);
    Boss4_Draw(boss);
}

void Boss4_TaskFight(void)
{
    Boss4Cube *boss = TASK_PAYLOAD(gRunningTask);
    u8 hitCount;

    boss->stateTimer++;
    if (I(boss->qWorldX) > 0x677) {
        if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
            if (gStageData.playerIndex != 0) {
                gRunningTask->entryFn = Boss4_TaskAwaitHostDefeat;
            } else {
                MpSync_QueueBossEvent(1U, I(boss->qWorldX));
                Boss4_BeginDefeat(boss);
                gRunningTask->entryFn = Boss4_TaskDefeatedFall;
            }
        } else {
            Boss4_BeginDefeat(boss);
            gRunningTask->entryFn = Boss4_TaskDefeatedFall;
        }
        Boss4_Draw(boss);
        return;
    }

    hitCount = Boss4_CollidePlayer(boss->playerPair[0]);
    hitCount += Boss4_CollidePlayer(boss->playerPair[1]);
    if (hitCount != 0) {
        if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
            if (gStageData.playerIndex == PLAYER_SLOT_A) {
                Boss4_TakeHit(boss);
            }
        } else {
            Boss4_TakeHit(boss);
        }
    }

    if (boss->hitCooldown != 0) {
        boss->hitCooldown--;
    }

    Boss4_UpdateMovement(boss);
    Boss4_UpdateCockpit(boss);

    if (--boss->countdown == 0) {
        s32 index;

        if (boss->qWorldX >= Q(0x630)) {
            index = 3;
        } else if (boss->qWorldX >= Q(0x612)) {
            index = 2;
        } else if (boss->qWorldX >= Q(0x5D6)) {
            index = 1;
        } else {
            index = 0;
        }
        boss->countdown = kBoss4GuardSpawnIntervals[index];
        boss->guardSpawnParity ^= 1;
        Boss4Guard_Spawn(boss, 0);
        Boss4Guard_Spawn(boss, 1);
        Boss4Guard_Spawn(boss, 2);
    }
    Boss4_Draw(boss);
}

void Boss4_UpdateMovement(Boss4Cube *boss)
{
    s32 dashLimit;
    s32 qPrevWorldX = 0;

    if ((boss->moveMode == 2 || boss->moveMode == 3) && ((I(boss->qMoveProgress) & 3) == 0)) {
        BossParticle_Create(8U, (I(boss->qWorldX) - 32), (I(boss->qWorldY) - 4), 0, 0U, 0x10U, 0, NULL);
    }
    if (boss->moveMode != 4) {
        if (boss->musicIntense == 0) {
            if (I(boss->qWorldX) >= 0x618) {
                MusManager_RequestSong(0x33);
                boss->musicIntense ^= 1;
            }
        } else if (I(boss->qWorldX) < 0x618) {
            MusManager_RequestSong(0x32);
            boss->musicIntense ^= 1;
        }
    }

    qPrevWorldX = boss->qWorldX;

    switch (boss->moveMode) {
        case 0:
            break;
        case 1:
            boss->qWorldX += boss->qSpeedX;
            if (I(boss->qWorldX) <= 0x550) {
                boss->qWorldX = Q(0x550);
                if (boss->isAttacking == 0) {
                    boss->cockpitState = 0x65;
                    boss->isAttacking = 1;
                    if (boss->moveMode != 4) {
                        boss->moveMode = 4U;
                        boss->bounceCount = 0;
                        boss->qSpeedX = 0x800;
                        boss->qMoveProgress = 0;
                    }
                }
            }
            break;
        case 2:
            boss->qWorldX += boss->qSpeedX;
            if (gStageData.difficulty == 0) {
                dashLimit = 0x1000;
            } else {
                dashLimit = 0x1800;
            }
            boss->qMoveProgress += boss->qSpeedX;
            if (boss->qMoveProgress >= dashLimit) {
                Boss4_SetMoveModeInline(boss, 0);
            }
            break;
        case 3:
            boss->qWorldX += boss->qSpeedX;
            boss->qMoveProgress = boss->qMoveProgress + boss->qSpeedX;
            if (boss->qMoveProgress >= 0x2000) {
                Boss4_SetMoveModeInline(boss, 0);
            }
            break;
        case 4:
            boss->qWorldX += boss->qSpeedX;
            if (1 & boss->bounceCount) {
                if (I(boss->qWorldX) <= 0x550) {
                    boss->qWorldX = Q(0x550);
                    boss->qSpeedX = (s32)(0 - boss->qSpeedX);
                    boss->bounceCount++;
                }
            } else if (I(boss->qWorldX) > 0x64F) {
                boss->qWorldX = Q(0x650);
                boss->qSpeedX = (s32)(0 - boss->qSpeedX);
                boss->bounceCount++;
            }
            if (((s8)boss->bounceCount == 10) && (I(boss->qWorldX) > 0x5CF)) {
                boss->qWorldX = Q(0x5D0);
                Boss4_SetMoveModeInline(boss, 0);

                boss->isIntro = 1;
                Boss4_ChooseAttack(boss);
                boss->isIntro = 0;
                Boss4_SetPlatformVariant(boss, 1);
                m4aSongNumStart(SFX_BOSS4_ATTACK_B);
            }
            break;
    }
    qPrevWorldX = boss->qWorldX - qPrevWorldX;
    if ((boss->playerPair[0]->moveState & MOVE_FLAG_ON_ENTITY) && (boss->playerPair[0]->touchedSprite == &boss->sprStandPlatform)) {
        boss->playerPair[0]->qWorldX += qPrevWorldX;
    }
    if ((boss->playerPair[1]->moveState & MOVE_FLAG_ON_ENTITY) && (boss->playerPair[1]->touchedSprite == &boss->sprStandPlatform)) {
        boss->playerPair[1]->qWorldX += qPrevWorldX;
    }
}

void Boss4_ChooseAttack(Boss4Cube *boss)
{
    s32 unusedS32A;
    s32 qBossX;
    s32 zoneIndex;
    u8 rnd;
    u8 unusedU8A;
    u8 attackKind;

    qBossX = boss->qWorldX;
    if (qBossX > 0x62FFF) {
        zoneIndex = 3;
    } else if (qBossX > 0x611FF) {
        zoneIndex = 2;
    } else if (qBossX > 0x5D5FF) {
        zoneIndex = 1;
    } else {
        zoneIndex = 0;
    }

    attackKind = 0;
    rnd = LCG_NEXT_U32() % 100U;
    switch (zoneIndex) {
        case 0:
            attackKind = 1;
            if (rnd < 0x1E) {
                attackKind = 2;
            }
            break;
        case 1:
            attackKind = 2;
            if (rnd > 0x27U) {
                attackKind = 1;
                if (rnd < 0x46) {
                    attackKind = 0;
                }
            }
            break;
        case 2:
            attackKind = 2;
            if (rnd > 0x31U) {
                attackKind = 1;
                if (rnd <= 0x59U) {
                    attackKind = 0;
                }
            }
            break;
        case 3:
            if (rnd <= 0x31U) {
                attackKind = 2;
            }
            break;
    }
    boss->attackKind = attackKind;
    if (boss->isIntro != 0) {
        boss->attackKind = 1;
    }

    switch (boss->attackKind) {
        case 0:
            Boss4Arm_SpawnMace(boss);
            break;
        case 1:
            Boss4Arm_SpawnClown(boss);
            Boss4Confetti_Spawn(boss);
            break;
        case 2:
            Boss4Arm_SpawnMissile(boss);
            break;
    }
    boss->isAttacking = 1;
}

void Boss4_TaskDefeatedFall(void)
{
    PlayerActor *player0;
    PlayerActor *player1;
    s16 unusedS16A;
    s16 unusedS16B;
    s16 unusedS16C;
    s32 unusedS32A;
    s32 unusedS32B;
    u16 unusedU16A;
    s16 unusedS16D;
    u8 *unusedPtrA;
    void *unusedPtrB;
    void *unusedPtrC;
    Boss4Cube *boss = TASK_PAYLOAD(gRunningTask);
    s16 sprayX = I(boss->qWorldX);
    s32 timer = gStageData.timer;

    switch (boss->stateTimer) {
        case 0x0:
            boss->qSpeedX = 0;
            boss->countdown = 1;
            boss->stateTimer = 10;
            break;

        case 10:
            boss->qSpeedX += 0x20;
            if (boss->qSpeedX >= 0x400) {
                boss->qSpeedX = 0x400;
            }

            boss->qWorldY = boss->qWorldY + boss->qSpeedX;
            if (I(boss->qWorldY) > (gCameraState.limitBottom + 80)) {
                boss->stateTimer = 100;
            }
            break;

        case 100:
            if (boss->tilePoolBody != NULL) {
                VramHeap_Release(boss->tilePoolBody);
                boss->tilePoolBody = NULL;
            }

            if (boss->tilePoolCockpit != NULL) {
                VramHeap_Release(boss->tilePoolCockpit);
                boss->tilePoolCockpit = NULL;
            }

            if (boss->tilePoolMace != NULL) {
                VramHeap_Release(boss->tilePoolMace);
                boss->tilePoolMace = NULL;
            }
            boss->tilePoolSpray = VramHeap_Acquire(158);
            m4aSongNumStart(SFX_BOSS_EXPLOSION);
            ScreenShake_Start(0x800U, 8U, 0U, -1U, 0x91);
            boss->countdown = 0xB4;
            boss->stateTimer = 200;
            break;

        case 200:
            if (1 & timer) {
#ifndef NON_MATCHING
                if (2 & timer) {
                    sprayX = (sprayX += 32) - ((timer & 0x1F) * 2);
                } else {
                    sprayX = (sprayX -= 32) + ((timer & 0x1F) * 2);
                }
#else
                if (2 & timer) {
                    sprayX = (sprayX + 32) - ((timer & 0x1F) * 2);
                } else {
                    sprayX = (sprayX - 32) + ((timer & 0x1F) * 2);
                }
#endif
                BossParticle_Create(6, sprayX, (gCameraState.limitBottom + 16), 0x500, 0x300U, 0x14U, -0xA, boss->tilePoolSpray);
            }
            if (!(gStageData.timer & 0x3F)) {
                m4aSongNumStart(SFX_BOSS_EXPLOSION);
            }
            if (--boss->countdown == 0) {
                boss->countdown = 0x3C;
                boss->stateTimer = 1000;
            }
            break;

        case 1000:
            if (--boss->countdown == 0) {
                gRunningTask->entryFn = Boss4_TaskDefeatedExit;
                boss->stateTimer = 0;
            }
            break;
    }
    player0 = boss->playerPair[0];
    player0->moveState |= MOVE_FLAG_IGNORE_INPUT;
    player1 = boss->playerPair[1];
    player1->moveState |= MOVE_FLAG_IGNORE_INPUT;
    Boss4_UpdateCockpit(boss);
    Boss4_Draw(boss);
}

void Boss4_TaskDefeatedExit()
{
    s32 targetPoints[4];
    u16 unusedU16A;
    Boss4Cube *boss = TASK_PAYLOAD(gRunningTask);
    PlayerActor *player = boss->playerPair[0];

    switch (boss->stateTimer) {
        case 0:
            if (boss->tilePoolSpray != NULL) {
                VramHeap_Release(boss->tilePoolSpray);
                boss->tilePoolSpray = NULL;
            }
            boss->qWorldY -= Q(40);
            targetPoints[0] = I(boss->qWorldX);
            targetPoints[1] = I(boss->qWorldY);
            targetPoints[2] = I(boss->qWorldX);
            targetPoints[3] = I(boss->qWorldY) + 32;
            EggmanEscape_Create(targetPoints, BossCommon_ReleasePlayers);
            boss->stateTimer = 1;
            return;
        case 1:
            if (!(player->moveState & MOVE_FLAG_IGNORE_INPUT)) {
                *boss->bossPhase = 0;
                boss->stateTimer = 100;
                return;
            }
            break;
    }
}

u32 Boss4_CollidePlayer(PlayerActor *p)
{
    PlayerActor *player;
    SpriteInstance *s;
    SpriteInstance *platformSprite;
    u32 collisionResult;
    u32 result = 0;
    Boss4Cube *boss = TASK_PAYLOAD(gRunningTask);

    s = &boss->sprCockpit;
    if (EntitiesManager_IsPlayerOutOfLocalPlay(p) == 0) {
        s32 cockpitX = boss->qCockpitX;
        s32 cockpitY = boss->qCockpitY;
        if ((boss->cockpitRotation == 0) && (boss->hitCooldown == 0)) {
            Player_OfferEnemyTarget(cockpitX, cockpitY);
        }

        if ((gPlayers[gStageData.playerIndex].identityBits.character == CHARACTER_CREAM)
            || (gPlayers[gPlayers[gStageData.playerIndex].identityBits.partnerIndex].identityBits.character == CHARACTER_CREAM)) {
            s->x = I(boss->qCockpitX) - gCameraState.x;
            s->y = I(boss->qCockpitY) - gCameraState.y;

            if (BossCommon_IsCheeseColliding(s) == 1) {
                result = 1;
            }
        }
        boss->sprStandPlatform.hitboxSlots[0].bounds.xMin = -30;
        boss->sprStandPlatform.hitboxSlots[0].bounds.yMin = -53;
        boss->sprStandPlatform.hitboxSlots[0].bounds.xMax = +30;
        boss->sprStandPlatform.hitboxSlots[0].bounds.yMax = 0;
        platformSprite = &boss->sprStandPlatform;
        collisionResult = Player_CollideSolidSprite(platformSprite, I(boss->qWorldX), I(boss->qWorldY), p, 0);

        if (0x10000 & collisionResult) {
            if (((u16)boss->platformVariant == 1) && (boss->isIntro == 0)) {
                if ((p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == platformSprite)) {
                    Player_TakeDamage(p);
                } else {
                    Player_EnterCurledBounce(p);
                    p->qSpeedAirY -= Q(3);
                }
            } else {
                SpriteInstance *s = (SpriteInstance *)&p->bodyDraw->s;
                p->qWorldY = ((p->qWorldY + Q_8_8(collisionResult + 1)) & 0xFFFFFF00) - 1;
                p->qSpeedAirY = 0;
                s->hitboxSlots[1].index = -1;
            }
        } else {
            if (0x40000 & collisionResult) {
                p->qWorldX += (s16)(collisionResult & 0xFF00);
                if ((s32)p->qSpeedAirX < 0) {
                    p->qSpeedAirX = 0;
                }
                p->qSpeedGround = 0;
                if (0x20 & p->heldKeys) {
                    p->qWorldX += 0xFFFFFF00;
                    p->moveState |= MOVE_FLAG_PUSHING;
                }
            }
            if (0x80000 & collisionResult) {
                p->qWorldX += (s16)(collisionResult & 0xFF00);
                if ((s32)p->qSpeedAirX > 0) {
                    p->qSpeedAirX = 0;
                }
                p->qSpeedGround = 0;
                if (0x10 & p->heldKeys) {
                    p->qWorldX += 0x100;
                    p->moveState |= MOVE_FLAG_PUSHING;
                }
            }
        }
        if (boss->cockpitState || boss->isIntro || boss->isAttacking) {
            if (boss->isIntro != 0) {
                collisionResult = Player_CollideSolidSprite(s, (s32)boss->qCockpitX >> 8, (s32)boss->qCockpitY >> 8, p, 0);
                if (0x10000 & collisionResult) {
                    s = (SpriteInstance *)&p->bodyDraw->s;
                    p->qWorldY = ((p->qWorldY + (s16)((collisionResult + 1) << 8)) & 0xFFFFFF00) - 1;
                    p->qSpeedAirY = 0;
                    s->hitboxSlots[1].index = -1;
                } else {
                    if (0x40000 & collisionResult) {
                        p->qWorldX += (s16)(collisionResult & 0xFF00);
                        if ((s32)p->qSpeedAirX < 0) {
                            p->qSpeedAirX = 0;
                        }
                        p->qSpeedGround = 0;
                        if (DPAD_LEFT & p->heldKeys) {
                            p->qWorldX -= Q(1);
                            p->moveState |= MOVE_FLAG_PUSHING;
                        }
                    }
                    if (0x80000 & collisionResult) {
                        p->qWorldX += (s16)(collisionResult & 0xFF00);
                        if ((s32)p->qSpeedAirX > 0) {
                            p->qSpeedAirX = 0;
                        }
                        p->qSpeedGround = 0;
                        if (DPAD_RIGHT & p->heldKeys) {
                            p->qWorldX += Q(1);
                            p->moveState |= MOVE_FLAG_PUSHING;
                        }
                    }
                }
            }
            return FALSE;
        }
    }

    if (!EntitiesManager_IsPlayerIntangible(p) && ((gStageData.stageState != STAGE_STATE_RESULTS && gStageData.stageState != STAGE_STATE_GAME_OVER && gStageData.stageState != STAGE_STATE_WARPING) && (boss->cockpitRotation == 0))) {
        if (Player_AttackHitboxOverlapsSprite(s, I(boss->qCockpitX), I(boss->qCockpitY), 0, p) != 0) {
            if (p->moveState & MOVE_FLAG_IN_AIR) {
                s32 qNewSpeedX = -p->qSpeedAirX;
                s32 qNewSpeedY = -p->qSpeedAirY;
                p->qSpeedAirX = (s16)qNewSpeedX >> 1;
                p->qSpeedAirY = (s16)qNewSpeedY >> 1;

                if (ABS(p->qSpeedAirX) < Q(1.5)) {
                    if (p->qSpeedAirX <= 0) {
                        p->qSpeedAirX = -Q(1.5);
                    } else {
                        p->qSpeedAirX = +Q(1.5);
                    }
                }

                if (ABS(p->qSpeedAirY) < Q(1.5)) {
                    if (p->qSpeedAirY <= 0) {
                        p->qSpeedAirY = -Q(1.5);
                    } else {
                        p->qSpeedAirY = +Q(1.5);
                    }
                }
                p->qWorldY += p->qSpeedAirY;
                p->qWorldX += p->qSpeedAirX;
            } else {
                s32 qSpeedGround;
                qSpeedGround = -p->qSpeedGround;
                p->qSpeedGround = qSpeedGround;
                p->qSpeedGround = (s16)((s32)(p->qSpeedGround + ((u32)p->qSpeedGround >> 0x1F)) >> 1);
                p->qWorldX += p->qSpeedGround;
            }

            if (p->identityBits.animState == PAS_TAILS_GLIDE) {
                Player_EnterSpinFall(p);
            }
            result = 1;
        } else {
            Player_HurtOnSpriteHitbox(s, (s32)boss->qCockpitX >> 8, (s32)boss->qCockpitY >> 8, 0, p);
        }
    }

    return result;
}

// TODO: Fake-match
// (100.00%) https://decomp.me/scratch/H3hQ7
void Boss4_Draw(Boss4Cube *boss)
{
    SpriteInstance *s;
    s16 screenX;
    s16 screenY;
    u8 playerIdx;

    screenX = I(boss->qWorldX) - gCameraState.x;
    screenY = I(boss->qWorldY) - gCameraState.y;
    s = &boss->sprPlatformTrim;
    s->x = screenX;
    s->y = screenY;

    SpriteAnim_Step(s);

    FRAME_BIT_LOWER(s, X_FLIP);
    SpriteDraw_Emit(s);
    FRAME_BIT_RAISE(s, X_FLIP);
    SpriteDraw_Emit(s);

    s = &boss->sprStandPlatform;
    s->x = screenX;
    s->y = screenY;
    FRAME_BIT_LOWER(s, X_FLIP);
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
    FRAME_BIT_RAISE(s, X_FLIP);
    SpriteDraw_Emit(s);

    Boss4_DrawCockpit(boss);

    if (boss->confinePlayers != 0) {
        for (playerIdx = 0; playerIdx < 2; playerIdx++) {
            // TODO: screenX is (probably?) NOT the correct variable name,
            //       but using it, matches the code...
            screenX = 0;

            if (boss->playerPair[playerIdx]->qWorldX >= Q(0x65F)) {
                boss->playerPair[playerIdx]->qWorldX = Q(0x65F);
                screenX = 1;
            } else if (boss->playerPair[playerIdx]->qWorldX <= Q(0x541)) {
                boss->playerPair[playerIdx]->qWorldX = Q(0x541);
                screenX = 1;
            }
            if (screenX != 0) {
                boss->playerPair[playerIdx]->qSpeedAirX = 0;
                boss->playerPair[playerIdx]->qSpeedGround = 0;
            }
        }
    }
}

void Boss4_SetPlatformVariant(Boss4Cube *boss, u8 param1)
{
    u8 unusedU8A;

    switch (param1) {
        case 0: {
            boss->sprPlatformTrim.variant = 0;
            boss->sprStandPlatform.variant = 0;
            boss->platformVariant = 0;
        } break;

        case 1: {
            boss->sprPlatformTrim.variant = 1;
            boss->sprStandPlatform.variant = 1;
            boss->platformVariant = 1;
        } break;

        case 2: {
            boss->sprPlatformTrim.variant = 2;
            boss->sprStandPlatform.variant = 2;
            boss->platformVariant = 2;
        } break;
    }

    boss->sprPlatformTrim.lastVariantId = -1;
    boss->sprStandPlatform.lastVariantId = -1;
}

void Boss4Guard_Spawn(Boss4Cube *boss, u8 param1)
{
    Boss4Guard *guard = TASK_PAYLOAD(Tasks_Spawn(Boss4Guard_TaskFall, sizeof(Boss4Guard), 0x2300U, 0U, NULL));
    SpriteInstance *sprite = &guard->s;
    PlayerActor *p;
    guard->boss = boss;
    p = boss->playerPair[0];
    guard->qVelX = (-Q(1) - (param1 * 0xC0));
    if (p->qWorldX > boss->qWorldX) {
        guard->qVelX *= -1;
    }
    guard->qVelY = 0xFC00;

    if (guard->qVelX >= 0) {
        if (1 & boss->guardSpawnParity) {
            guard->qWorldX = boss->qWorldX - Q(16);
        } else {
            guard->qWorldX = boss->qWorldX;
        }
    } else {
        if (1 & boss->guardSpawnParity) {
            guard->qWorldX = boss->qWorldX + Q(16);
        } else {
            guard->qWorldX = boss->qWorldX;
        }
    }
    guard->qWorldY = boss->qWorldY - Q(8);
    guard->hasBounced = 0;
    guard->despawnTimer = 0x18;

    sprite->tiles = (void *)(boss->tilePoolBody + (param1 << 9));
    sprite->animId = 0x49F;
    sprite->variant = 0;
    sprite->oamOrderBits = 0x480;
    sprite->scriptPos = 0;
    sprite->qFrameTimer = 0;
    sprite->lastVariantId = -1;
    sprite->playbackRate = 0x10;
    sprite->paletteSlot = 0;
    sprite->hitboxSlots[0].index = -1;
    sprite->frameFlags = 0x1000;

    if (guard->qVelX >= 0) {
        sprite->frameFlags |= 0x400;
        sprite->frameFlags |= 0x1000;
    }
}

void Boss4Guard_TaskFall(void)
{
    s32 cheeseHit = 0;
    s16 worldY;
    s16 worldX;
    PlayerActor *player;
    s32 surfaceDist;
    u8 playerIdx;
    Boss4Guard *guard = TASK_PAYLOAD(gRunningTask);
    Boss4Cube *boss = guard->boss;
    SpriteInstance *s = &guard->s;

    if (boss->isAlive == 0) {
        if (s->animId != ANIMATION_ITEM_BOX_CLOUD_EFFECT) {
            s->animId = ANIMATION_ITEM_BOX_CLOUD_EFFECT;
            s->variant = 0;
            s->lastAnimId = -1;
            s->lastVariantId = -1;
            m4aSongNumStart(SFX_POOF);
        }
    }
    if (s->animId == ANIMATION_ITEM_BOX_CLOUD_EFFECT) {
        if (--guard->despawnTimer == 0) {
            Tasks_Kill(gRunningTask);
            return;
        }
    } else {
        guard->qVelY += 0x18;
        guard->qWorldX += guard->qVelX;
        guard->qWorldY += guard->qVelY;
    }

    worldX = I(guard->qWorldX);
    worldY = I(guard->qWorldY);
    if (worldY > gCameraState.limitBottom + 32) {
        Tasks_Kill(gRunningTask);
        return;
    }

    if ((guard->hasBounced == 0) && (s->animId != ANIMATION_ITEM_BOX_CLOUD_EFFECT)) {
        surfaceDist = Terrain_ScanSurfaceDistance(worldY, worldX, 1, 8, NULL, Terrain_ProbeTileAngleAlongY);
        if (surfaceDist <= 0) {
            guard->qWorldY += Q_8_8(surfaceDist);
            guard->qVelY = ((-(guard->qVelY * 3)) >> 3);
            guard->hasBounced = 1;
        }
    }

    for (playerIdx = 0; playerIdx < 2; playerIdx++) {
        player = boss->playerPair[playerIdx];
        if ((EntitiesManager_IsPlayerOutOfLocalPlay(player) == 0) && (s->animId != ANIMATION_ITEM_BOX_CLOUD_EFFECT)) {
            s32 screenX = s->x;
            Player_OfferEnemyTarget(Q(gCameraState.x + screenX), Q(gCameraState.y + s->y));
            if (((gPlayers[gStageData.playerIndex].identityBits.character == CHARACTER_CREAM)
                 || (gPlayers[gPlayers[gStageData.playerIndex].identityBits.partnerIndex].identityBits.character == CHARACTER_CREAM))
                && (BossCommon_IsCheeseColliding(s) == 1)) {
                cheeseHit = 1;
            }

            if (((Player_AttackHitboxOverlapsSprite(s, worldX, worldY, 0, player) != 0) && !(player->moveState & MOVE_FLAG_SPINDASH_CHARGING)) || (cheeseHit == 1)) {
                if (player->moveState & MOVE_FLAG_IN_AIR) {
                    if (player->qSpeedAirY > 0) {
                        player->qSpeedAirY = -(player->qSpeedAirY / 2);
                    }
                }
                s->animId = ANIMATION_ITEM_BOX_CLOUD_EFFECT;
                s->variant = 0;
                s->lastAnimId = -1;
                s->lastVariantId = -1;
                m4aSongNumStart(SFX_POOF);
            } else {
                Player_HurtOnSpriteHitbox(s, worldX, worldY, 0, player);
            }
        }
    }

    s->x = I(guard->qWorldX) - gCameraState.x;
    s->y = I(guard->qWorldY) - gCameraState.y;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void Boss4Confetti_Spawn(Boss4Cube *boss)
{
#ifndef NON_MATCHING // TODO: Fake-match
    s32 originX;
    s32 originY;
    u8 i;
    s32 cFE00;
    register Boss4Cube *b asm("r8") = boss;
    register s32 *posX asm("sl");
    register s32 *posY asm("r9");
    TaskNode *t = Tasks_Spawn(Boss4Confetti_TaskUpdate, sizeof(Boss4ConfettiBurst), 0x2300U, 0U, NULL);
    u16 data = t->data;
    Boss4ConfettiBurst *confetti = (Boss4ConfettiBurst *)(IWRAM_START + data);

    confetti->framesLeft = 0x96;
    {
        register s32 offY asm("r7");
        asm("mov r1, %1\n\t"
            "ldr r0, [r1]\n\t"
            "mov r3, #0xa0\n\t"
            "lsl r3, r3, #5\n\t"
            "add r3, r0, r3\n\t"
            "str r3, %0\n\t"
            "ldr r0, [r1, #4]"
            : "=m"(originX)
            : "r"(b)
            : "r0", "r1", "r3");
        offY = -Q(40);
        asm("add %0, r0, %0\n\t"
            "str %0, %1"
            : "+r"(offY), "=m"(originY)
            :
            : "r0");
    }

    i = 0;
    {
        register u32 px0 asm("r0") = (u32)(IWRAM_START + 0x148);
        asm("" : "+r"(px0));
        px0 += data;
        posX = (s32 *)px0;
        {
            register u32 py1 asm("r1") = (u32)(IWRAM_START + 0x14C);
            asm("" : "+r"(py1));
            py1 += data;
            posY = (s32 *)py1;
        }
    }
    asm("" : "+m"(originX), "+m"(originY), "+m"(confetti));
    for (; i < 24; i++) {
        s32 vx;
        register u32 idx asm("r4");
        register SpriteInstance *s asm("r3");
        register u32 zero asm("r6");
        register u32 pal asm("ip");
        s32 c20A;
        u16 anim;

        asm("lsl r1, %2, #3\n\t"
            "mov r2, %3\n\t"
            "add r0, r2, r1\n\t"
            "ldr r3, %0\n\t"
            "str r3, [r0]\n\t"
            "add r1, %4\n\t"
            "ldr r7, %1\n\t"
            "str r7, [r1]"
            :
            : "m"(originX), "m"(originY), "r"(i), "r"(posX), "r"(posY)
            : "r0", "r1", "r2", "r3", "r7", "memory");

        asm("lsl r1, %1, #2\n\t"
            "ldr r2, %0\n\t"
            "mov r3, #0x82\n\t"
            "lsl r3, r3, #2\n\t"
            "add r0, r2, r3\n\t"
            "add r3, r0, r1"
            :
            : "m"(confetti), "r"(i)
            : "r0", "r1", "r2", "r3");
        vx = (i - 16) * 16;
        if (i & 1) {
            asm("add r0, %0, #0\n\tsub r0, #0x10" :: "r"(vx) : "r0", "r1", "r3");
        } else {
            asm("add r0, %0, #0\n\tadd r0, #0x10" :: "r"(vx) : "r0", "r1", "r3");
        }
        { register u32 p0 asm("r7") = 0; asm("" : "+r"(p0)); pal = p0; }
        zero = 0;
        asm("strh r0, [r3]" ::: "r1", "r3", "memory");

        asm("ldr r0, %0" :: "m"(confetti) : "r0", "r1");
        c20A = 0x20A;
        asm("add r2, r0, %0\n\t"
            "add r2, r2, r1\n\t"
            "mov r0, #2\n\t"
            "and r0, %1\n\t"
            "lsl r0, r0, #0x18\n\t"
            "lsr r0, r0, #0x18\n\t"
            "lsl r0, r0, #5"
            :
            : "r"(c20A), "r"(i)
            : "r0", "r1", "r2");
        asm volatile("" : "=r"(cFE00) : "0"(-Q(2)));
        asm("add r1, %5, #0\n\t"
            "sub r1, r1, r0\n\t"
            "mov r0, #1\n\t"
            "and r0, %4\n\t"
            "lsl r0, r0, #6\n\t"
            "sub r1, r1, r0\n\t"
            "strh r1, [r2]\n\t"
            "mov %1, #7\n\t"
            "and %1, %4\n\t"
            "add r2, %1, #0\n\t"
            "lsl r0, r2, #2\n\t"
            "add r0, r0, r2\n\t"
            "lsl r0, r0, #3\n\t"
            "add r0, #8\n\t"
            "ldr r1, %2\n\t"
            "add %0, r1, r0\n\t"
            "lsl r1, r2, #5\n\t"
            "mov r7, %3\n\t"
            "ldr r0, [r7, #0x3c]\n\t"
            "add r0, r0, r1\n\t"
            "str r0, [%0]"
            : "=r"(s), "=r"(idx)
            : "m"(confetti), "r"(b), "r"(i), "r"(cFE00)
            : "r0", "r1", "r2", "memory");
        anim = ANIMATION_BOSS_4_CONFETTI;
        asm("" : "+r"(anim));
        s->animId = anim;
        asm("strb %1, [%0, #0x1a]\n\t"
            "cmp r2, #5\n\t"
            "bls 3f\n\t"
            "sub r0, %1, #6\n\t"
            "strb r0, [%0, #0x1a]\n"
            "3:"
            :
            : "r"(s), "r"(idx)
            : "r0", "r2", "memory");
        s->oamOrderBits = zero;
        s->scriptPos = zero;
        s->qFrameTimer = zero;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = pal;
        s->hitboxSlots[0].index = -1;
        s->frameFlags = 0x1000;
    }
    asm("" :: "r"(cFE00));
#else
    s32 originX;
    s32 originY;
    u8 i;
    Boss4ConfettiBurst *confetti = TASK_PAYLOAD(Tasks_Spawn(Boss4Confetti_TaskUpdate, sizeof(Boss4ConfettiBurst), 0x2300U, 0U, NULL));

    confetti->framesLeft = 0x96;
    originX = boss->qWorldX + Q(20);
    originY = boss->qWorldY - Q(40);

    for (i = 0; i < 24; i++) {
        s32 vy;
        s32 vx;
        u8 idx;
        SpriteInstance *s;

        confetti->qPiecePos[i * 2 + 0] = originX;
        confetti->qPiecePos[i * 2 + 1] = originY;

        vx = (i - 16) * 16;
        if (i & 1) {
            confetti->qPieceVel[i * 2 + 0] = vx - 16;
        } else {
            confetti->qPieceVel[i * 2 + 0] = vx + 16;
        }
        vy = -Q(2);
        vy -= ((u8)(i & 2)) << 5;
        vy -= (i & 1) << 6;
        confetti->qPieceVel[i * 2 + 1] = vy;

        idx = i % EGGCUBE_CONFETTI_SPRITE_TOTAL;
        s = &confetti->pieceSprites[idx];
        s->tiles = boss->tilePoolConfetti + idx * TILE_SIZE_4BPP;
        s->animId = ANIMATION_BOSS_4_CONFETTI;
        s->variant = idx;
        if (idx >= ANIMATION_BOSS_4_CONFETTI_PATTERN_COUNT) {
            s->variant = idx - ANIMATION_BOSS_4_CONFETTI_PATTERN_COUNT;
        }
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;
        s->frameFlags = 0x1000;
    }
#endif
}

void Boss4Confetti_TaskUpdate(void)
{
    SpriteInstance *s;
    s16 *qVelocityXY;
    s32 *qWorldXY;
    u8 unusedU8A;
    u8 i;
    Boss4ConfettiBurst *confetti = TASK_PAYLOAD(gRunningTask);

    qWorldXY = confetti->qPiecePos;
    qVelocityXY = &confetti->qPieceVel[0];

    if (--confetti->framesLeft == 0) {
        Tasks_Kill(gRunningTask);
        return;
    }
    if ((confetti->framesLeft < 30) && (confetti->framesLeft & 2)) {
        return;
    }

    for (i = 0; i < (EGGCUBE_CONFETTI_PIECE_TOTAL * 1) / 3u; i++) {
        s = &confetti->pieceSprites[i];
        *qWorldXY += *qVelocityXY; // worldX += velX
        s->x = I(*qWorldXY) - gCameraState.x;
        qWorldXY++; // qWorldXY -> Y
        qVelocityXY++;
        *qVelocityXY += 7; // y += 7
        *qWorldXY += *qVelocityXY; // worldY += velY
        s->y = I(*qWorldXY) - gCameraState.y;
        qWorldXY++;
        qVelocityXY++;

        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }

    for (; i < (EGGCUBE_CONFETTI_PIECE_TOTAL * 2) / 3u; i++) {
        s = &confetti->pieceSprites[i % EGGCUBE_CONFETTI_SPRITE_TOTAL];
        *qWorldXY += *qVelocityXY; // worldX += velX
        s->x = I(*qWorldXY) - gCameraState.x;
        qVelocityXY++;
        *qVelocityXY += 8; // y += 8
        qWorldXY++; // qWorldXY -> Y
        *qWorldXY += *qVelocityXY; // worldY += velY
        s->y = I(*qWorldXY) - gCameraState.y;
        qWorldXY++;
        qVelocityXY++;

        SpriteDraw_Emit(s);
    }

    for (; i < (EGGCUBE_CONFETTI_PIECE_TOTAL * 3) / 3u; i++) {
        s = &confetti->pieceSprites[i % EGGCUBE_CONFETTI_SPRITE_TOTAL];
        *qWorldXY += *qVelocityXY; // worldX += velX
        s->x = I(*qWorldXY) - gCameraState.x;
        qVelocityXY++;
        *qVelocityXY += 7; // y += 7
        qWorldXY++; // qWorldXY -> Y
        *qWorldXY += *qVelocityXY; // worldY += velY
        s->y = I(*qWorldXY) - gCameraState.y;
        qWorldXY++;
        qVelocityXY++;

        SpriteDraw_Emit(s);
    }
}

void Boss4_InitCockpit(Boss4Cube *boss)
{
    SpriteInstance *s;
    SpriteAffineParams *tf;
    boss->tilePoolCockpit = ANIM_VRAM_RESERVE(ANIMATION_BOSS_4_COCKPIT);
    boss->cockpitRotation = 0;
    boss->cockpitState = 0;
    boss->cockpitTimer = 1;
    boss->qCockpitOffsetX = -Q(24);
    boss->qCockpitOffsetY = -Q(28);
    boss->qCockpitX = boss->qWorldX + boss->qCockpitOffsetX;
    boss->qCockpitY = boss->qWorldY + boss->qCockpitOffsetY;
    s = &boss->sprCockpit;
    tf = &boss->tfCockpit;
    s->tiles = boss->tilePoolCockpit;
    s->animId = ANIMATION_BOSS_4_COCKPIT;
    s->variant = 0;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(10);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1) | FRAME_BIT_MASK_ROT_SCALE_ENABLE | 30;
    s->x = I(boss->qCockpitX) - gCameraState.x;
    s->y = I(boss->qCockpitY) - gCameraState.y;
    tf->rotation = 0;
    tf->x = s->x;
    tf->y = s->y;
    tf->qScaleX = Q(1);
    tf->qScaleY = Q(1);
    SpriteAnim_Step(s);
}

void Boss4_UpdateCockpit(Boss4Cube *boss)
{
    switch (boss->cockpitState) {
        case 0:
            break;
        case 100:
            Boss4_SetPlatformVariant(boss, 1);
            // fallthrough
        case 101:
            Boss4_SetCockpitAnim(boss, 2);
            boss->cockpitTimer = 30;
            boss->cockpitState = 110;

            break;
        case 110:
            if (--boss->cockpitTimer == 0) {
                Boss4_SetCockpitAnim(boss, 0);
                boss->cockpitRotation = 0;
                boss->cockpitState = 120;
                BossCommon_PlayEggmanHitVoice();
            }
            break;
        case 120:
            boss->cockpitRotation += 0x10;

            if (boss->cockpitRotation >= 0x100) {
                boss->cockpitState = 130;
            }
            break;
        case 130:
            if (boss->cockpitRotation != 0x200) {
                boss->cockpitRotation += 0x10;
            }

            boss->qCockpitOffsetX += Q(1);

            if (boss->qCockpitOffsetX >= -Q(8)) {
                boss->cockpitState = 0;
            }
            break;

        case 200:
            boss->cockpitTimer = 60;
            boss->cockpitState = 210;
            Boss4_SetPlatformVariant(boss, 2);
            break;
        case 210:
            if (--boss->cockpitTimer == 0) {
                boss->cockpitState = 220;
            }
            break;
        case 220:
            boss->cockpitRotation -= 0x10;
            boss->qCockpitOffsetX -= Q(1);

            if (boss->qCockpitOffsetX <= -Q(24)) {
                boss->cockpitState = 230;
            }
            break;

        case 230:
            boss->cockpitRotation -= 0x10;

            if (boss->cockpitRotation == 0) {
                Boss4_SetPlatformVariant(boss, 0);
                if (boss->moveMode != 1) {
                    boss->moveMode = 1;
                    boss->qSpeedX = -8;
                    boss->qMoveProgress = 0;
                } else {
#ifndef NON_MATCHING
                    boss->cockpitRotation += 0;
#endif
                }
                boss->isAttacking = 0;
                boss->cockpitState = 0;

                break;
            }
            break;
    }

    boss->qCockpitX = boss->qWorldX + boss->qCockpitOffsetX;
    boss->qCockpitY = boss->qWorldY + boss->qCockpitOffsetY;
}

void Boss4_DrawCockpit(Boss4Cube *boss)
{
    SpriteInstance *s = &boss->sprCockpit;
    SpriteAffineParams *tf = &boss->tfCockpit;

    s->x = I(boss->qCockpitX) - gCameraState.x;
    s->y = I(boss->qCockpitY) - gCameraState.y;

    if ((s->animId == ANIMATION_BOSS_4_COCKPIT) && (s->variant == 0)) {
        tf->rotation = boss->cockpitRotation;
        tf->x = s->x;
        tf->y = s->y;
        SpriteXform_Apply(s, tf);
    }

    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void Boss4Arm_TaskClown(void)
{
    Boss4SwayPlatform *strc14 = TASK_PAYLOAD(gRunningTask);
    Boss4Cube *boss = strc14->boss;
    SpriteInstance *s = &boss->sprMace;

    if ((strc14->isActive == 0) || (boss->isAlive == 0)) {
        Tasks_Kill(gRunningTask);
        return;
    }

    Boss4Arm_UpdateClown(boss);

    if (boss->isIntro == 0) {
        Player_HurtOnSpriteHitbox(s, I(boss->qArmX), I(boss->qArmY), 0, strc14->boss->playerPair[0]);
        Player_HurtOnSpriteHitbox(s, I(boss->qArmX), I(boss->qArmY), 0, strc14->boss->playerPair[1]);
    }

    Boss4Arm_Draw(strc14->boss);
}

void Boss4Arm_InitSprites(Boss4SwayPlatform *strc14, u8 index)
{
    Boss4Cube *boss;
    SpriteInstance *s;
    SpriteAffineParams *tf;
    u8 *vram;

    boss = strc14->boss;
    vram = boss->tilePoolMace;
    switch (index) {
        case 0:
            boss->armRotation = 0;
            boss->qArmX = boss->qWorldX + Q(8);
            boss->qArmY = boss->qWorldY - Q(32);

            s = &boss->sprMace;
            tf = &boss->tfMace;
            s->tiles = vram;
            s->animId = ANIMATION_BOSS_4_GEMERL_MACE;
            s->variant = 0;
            s->oamOrderBits = SPRITE_OAM_ORDER_BITS(11);
            s->scriptPos = 0;
            s->qFrameTimer = 0;
            s->lastVariantId = -1;
            s->playbackRate = 0x10;
            s->paletteSlot = 0;
            s->hitboxSlots[0].index = -1;
            s->frameFlags = 0x1000;
            s->frameFlags |= 0x3F;
            s->x = I(boss->qArmX) - gCameraState.x;
            s->y = I(boss->qArmY) - gCameraState.y;
            tf->rotation = 0;
            tf->x = s->x;
            tf->y = s->y;
            tf->qScaleX = 0x100;
            tf->qScaleY = 0x100;
            SpriteAnim_Step(s);
            vram += 0x800;

            s = &boss->sprMaceNodes[0];
            s->tiles = vram;
            s->animId = ANIMATION_BOSS_4_GEMERL_MACE_NODE;
            s->variant = 0;
            s->oamOrderBits = SPRITE_OAM_ORDER_BITS(19);
            s->scriptPos = 0;
            s->qFrameTimer = 0;
            s->lastVariantId = -1;
            s->playbackRate = 0x10;
            s->paletteSlot = 0;
            s->hitboxSlots[0].index = -1;
            s->frameFlags = 0x1000;
            s->x = I(boss->qArmX) - gCameraState.x;
            s->y = I(boss->qArmY) - gCameraState.y;
            SpriteAnim_Step(s);
            break;

        case 1:
            boss->qArmX = boss->qWorldX;
            boss->qArmY = boss->qWorldY - Q(32);
            s = &boss->sprMace;
            tf = &boss->tfMace;
            s->tiles = vram;
            s->animId = ANIMATION_BOSS_4_CLOWN_FACE;
            s->variant = 4;
            s->oamOrderBits = SPRITE_OAM_ORDER_BITS(11);
            s->scriptPos = 0;
            s->qFrameTimer = 0;
            s->lastVariantId = -1;
            s->playbackRate = 0x10;
            s->paletteSlot = 0;
            s->hitboxSlots[0].index = -1;
            s->frameFlags = 0x1000;
            s->x = I(boss->qArmX) - gCameraState.x;
            s->y = I(boss->qArmY) - gCameraState.y;
            tf->rotation = 0;
            tf->x = (s16)(u16)s->x;
            tf->y = (s16)(u16)s->y;
            tf->qScaleX = 0x100;
            tf->qScaleY = 0x100;
            SpriteAnim_Step(s);
            vram += 0x800;

            s = &boss->sprMaceNodes[0];
            s->tiles = vram;
            s->animId = ANIMATION_BOSS_4_CLOWN_COUPLING;
            s->variant = 0;
            s->oamOrderBits = SPRITE_OAM_ORDER_BITS(12);
            s->scriptPos = 0;
            s->qFrameTimer = 0;
            s->lastVariantId = -1;
            s->playbackRate = 0x10;
            s->paletteSlot = 0;
            s->hitboxSlots[0].index = -1;
            s->frameFlags = 0x1000;
            s->x = I(boss->qArmX) - gCameraState.x;
            s->y = I(boss->qArmY) - gCameraState.y;
            SpriteAnim_Step(&boss->sprMaceNodes[0]);
            vram += 0x100;

            s = &boss->sprMaceNodes[1];
            s->tiles = vram;
            s->animId = ANIMATION_BOSS_4_CLOWN_NECK;
            s->variant = 0;
            s->oamOrderBits = SPRITE_OAM_ORDER_BITS(12);
            s->scriptPos = 0;
            s->qFrameTimer = 0;
            s->lastVariantId = -1;
            s->playbackRate = 0x10;
            s->paletteSlot = 0;
            s->hitboxSlots[0].index = -1;
            s->frameFlags = 0x1000;
            s->x = I(boss->qArmX) - gCameraState.x;
            s->y = I(boss->qArmY) - gCameraState.y;
            SpriteAnim_Step(s);
            break;

        case 2:
            s = &boss->sprMace;
            boss->qArmX = Q(500);
            boss->qArmY = Q(0);
            s->tiles = vram;
            s->animId = ANIMATION_BOSS_4_GEMERL_MISSILE;
            s->variant = 0;
            s->oamOrderBits = SPRITE_OAM_ORDER_BITS(11);
            s->scriptPos = 0;
            s->qFrameTimer = 0;
            s->lastVariantId = -1;
            s->playbackRate = 0x10;
            s->paletteSlot = 0;
            s->hitboxSlots[0].index = -1;
            s->frameFlags = 0x1000;
            s->x = I(boss->qArmX) - gCameraState.x;
            s->y = I(boss->qArmY) - gCameraState.y;
            SpriteAnim_Step(s);
            vram += 0x600;

            s = &boss->sprMaceNodes[0];
            boss->qPartX = Q(500);
            boss->qPartY = Q(0);
            s->tiles = vram;
            s->animId = ANIMATION_BOSS_4_ARROW;
            s->variant = 0;
            s->oamOrderBits = SPRITE_OAM_ORDER_BITS(4);
            s->scriptPos = 0;
            s->qFrameTimer = 0;
            s->lastVariantId = -1;
            s->playbackRate = 0x10;
            s->paletteSlot = 0;
            s->hitboxSlots[0].index = -1;
            s->frameFlags = 0x1000;
            s->x = I(boss->qPartX) - gCameraState.x;
            s->y = I(boss->qPartY) - gCameraState.y;
            SpriteAnim_Step(s);
            break;
    }
}

void Boss4Arm_UpdateMissile(Boss4SwayPlatform *strc14, Boss4Cube *boss)
{
    PlayerActor *player;
    s16 unusedS16A;
    s16 unusedS16B;
    s16 unusedS16C;
    s16 unusedS16D;
    s16 unusedS16E;
    s16 unusedS16F;
    s32 *unusedPtrA;
    s32 unusedS32A;
    s32 surfaceDist;
    s32 unusedS32B;
    s32 playerTileX;
    s32 qPlayerX;
    s32 unusedS32C;
    s32 hopHeight;
    u16 unusedU16A;
    u16 nextState;
    s32 trackPlayer = 0;
    SpriteInstance *s = &boss->sprMace;

    player = boss->playerPair[0];
    switch (strc14->state) {
        case 0x0:
            strc14->timer = 0x3C;
            nextState = 0xA;
            strc14->state = nextState;
            break;
        case 0xA:
            if (--strc14->timer == 0) {
                strc14->phaseAngle = 0;
                boss->qArmX = boss->qWorldX;
                boss->qArmY = boss->qWorldY + 0xFFFFE400;
                boss->qArmVelX = 0;
                boss->qArmVelY = -Q(4);
                strc14->state = 0x64;
                m4aSongNumStart(SFX_BOSS4_MISSILE_LAUNCH);
            }
            break;
        case 0x64:
            boss->qArmY += boss->qArmVelY;
            if (I(boss->qArmY) < -0x28) {
                strc14->timer = 0xB4;
                strc14->state = 0xC8;
            }
            break;
        case 0xC8:
            if (--strc14->timer == 0) {
                strc14->timer = 0xA;
                strc14->state = 0xD2;
            } else {
                trackPlayer = 1;
            }
            break;
        case 0xD2:
            if (--strc14->timer == 0) {
                s->animId = 0x4CC;
                s->variant = 1;
                s->lastVariantId = -1;
                boss->qArmX = boss->qPartX;
                boss->qArmVelY = 0x800;
                boss->qPartY = 0x12C00;
                strc14->state = 0x12C;
            }
            break;
        case 0x12C:
            boss->qArmY += boss->qArmVelY;
            surfaceDist = Terrain_ScanSurfaceDistance(I(boss->qArmY), I(boss->qArmX), 1, 8, NULL, Terrain_ProbeTileAngleAlongY);
            if (((surfaceDist < 0) || (I(boss->qArmY) > gCameraState.limitBottom))) {
                boss->qArmY += Q(surfaceDist);
                s->animId = 0x4CD;
                s->variant = 0;
                s->lastVariantId = -1;
                s = &boss->sprMaceNodes[0];
                boss->qPartX = boss->qArmX;
                boss->qPartY = boss->qArmY + 0xFFFFF600;
                s->animId = 0x506;
                s->variant = 0;
                s->oamOrderBits = 0x2C0;
                s->lastVariantId = -1;
                s->frameFlags = 0x1400;
                ScreenShake_Start(0x800U, 0x40U, 0U, -1U, 0x91);
                m4aSongNumStart(SFX_BOSS4_MISSILE_FLY);
                strc14->timer = 0x22;
                strc14->state = 0x190;
            }
            break;
        case 0x190:
            if (--strc14->timer == 0) {
                boss->qArmX = 0x1F400;
                strc14->timer = 0x78;
                strc14->state = 0x19A;
            }
            break;
        case 0x19A:
            if (--strc14->timer == 0) {
                s = &boss->sprMaceNodes[0];
                s->animId = 0x50B;
                s->variant = 2;
                s->lastVariantId = -1;
                strc14->timer = 0x64;
                strc14->state = 0x1A4;
            }
            break;
        case 0x1A4:
            if (--strc14->timer == 0) {
                s32 unusedS32D, qDeltaX;
                s = &boss->sprMaceNodes[0];
                s->animId = 0x50A;
                s->variant = 0;
                s->lastVariantId = -1;
                qDeltaX = boss->qWorldX - boss->qPartX;
                boss->qArmVelX = qDeltaX / 64;
                boss->qArmY = boss->qPartY;
                strc14->phaseAngle = 0;
                strc14->state = 0x1F4;
                m4aSongNumStart(SFX_JUMP);
            }
            break;
        case 0x1F4:
            hopHeight = (kTrigSineSamples[strc14->phaseAngle] * 0x60) / 64;
            boss->qPartY = boss->qArmY - hopHeight;
            boss->qPartX += boss->qArmVelX;
            strc14->phaseAngle += 8;
            if (strc14->phaseAngle > 0x0200) {
                strc14->state = 0x3E8;
            }
            break;
        case 0x3E8:
            strc14->isActive = 0;
            strc14->state = 0x3F2;
            break;
    }

    if (trackPlayer) {
        qPlayerX = player->qWorldX;
        playerTileX = qPlayerX >> 8;
        if (playerTileX <= 0x540) {
            boss->qPartX = 0x54000;
        } else if (playerTileX > 0x63F) {
            boss->qPartX = 0x64000;
        } else {
            boss->qPartX = qPlayerX;
        }
        boss->qPartY = 0x9600;
    }
}

void Boss4Arm_UpdateMace(Boss4SwayPlatform *strc14, Boss4Cube *boss)
{
    s16 unusedS16A;
    s16 unusedS16B;
    s16 unusedS16C;
    s16 unusedS16D;
    s16 unusedS16E;
    s16 unusedS16F;
    s16 unusedS16G;
    s16 unusedS16H;
    s16 unusedS16I;
    s16 unusedS16J;
    s16 unusedS16K;
    s16 unusedS16L;
    s16 unusedS16M;
    s16 unusedS16N;
    s16 unusedS16O;
    s32 unusedS32A;
    s32 unusedS32B;
    s32 unusedS32C;
    s32 unusedS32D;
    s32 unusedS32E;
    s32 unusedS32F;
    s32 unusedS32G;
    s32 unusedS32H;
    s32 unusedS32I;
    s32 unusedS32J;
    s32 unusedS32K;
    s32 arcHeight;
    u16 unusedU16A;
    u16 unusedU16B;
    u16 unusedU16C;
    u16 unusedU16D;
    u16 armAngle;
    u16 unusedU16E;
    u16 unusedU16F;
    u8 unusedU8A;
    u8 unusedU8B;
    u8 unusedU8C;
    u8 unusedU8D;
    u8 unusedU8E;
    u8 unusedU8F;
    u8 unusedU8G;
    u8 unusedU8H;

    switch (strc14->state) {
        case 0x0:
            strc14->timer = 0x3C;
            boss->armRotation = 0;
            strc14->state = 10;
            break;
        case 0xA:
            if (--strc14->timer == 0) {
                boss->qArmVelX = 0;
                boss->qArmVelY = -0x400;
                strc14->state = 100;
            }
            break;
        case 100: {
            boss->qArmY += boss->qArmVelY;
            if (boss->qArmY <= (boss->qWorldY - Q(80))) {
                boss->qArmVelX = -0x100;
                boss->qArmVelY = -0x300;
                strc14->state = 0xC8;
            }
        } break;
        case 0xC8:
            boss->qArmX += boss->qArmVelX;
            boss->qArmVelY += 0x20;
            boss->qArmY += boss->qArmVelY;
            if (boss->qArmY > 0xADFF) {
                boss->qArmY = 0xAE00;
                boss->qArmVelX = -0x100;
                boss->qArmVelY = -0x300;
                m4aSongNumStart(SFX_BOSS4_MACE_SWING);
                ScreenShake_Start(0x800U, 0x40U, 0U, -1U, 0x91);
                strc14->state = 0xD2;
            }
            armAngle = (u16)boss->armRotation;
            if (armAngle == 0x380) {
                return;
            }
            boss->armRotation = (armAngle - 2) & 0x3FF;
            break;

        case 0xD2:
            boss->qArmX += boss->qArmVelX;
            boss->qArmVelY += 0x20;
            boss->qArmY += boss->qArmVelY;
            if (boss->qArmY <= 0xADFF) {
                return;
            }
            boss->qArmY = 0xAE00;
            boss->qArmVelX = -0x100;
            boss->qArmVelY = -0x200;
            m4aSongNumStart(SFX_BOSS4_MACE_SWING);
            ScreenShake_Start(0x800U, 0x40U, 0U, -1U, 0x91);
            strc14->state = 0xDC;
            break;
        case 0xDC: {
            boss->qArmX += boss->qArmVelX;
            boss->qArmVelY += 0x20;
            boss->qArmY += boss->qArmVelY;
            if (boss->qArmY >= 0xAE00) {
                boss->qArmY = 0xAE00;
                boss->qArmVelX = 0;
                boss->qArmVelY = 0;
                m4aSongNumStart(SFX_BOSS4_MACE_SWING);
                ScreenShake_Start(0x800U, 0x80U, 0U, -1U, 0x91);
                strc14->timer = 0x3C;
                strc14->state = 0xE6;
            }
        } break;
        case 0xE6: {
            if (--strc14->timer == 0) {
                strc14->phaseAngle = 0;
                boss->swingCount = 0U;
                boss->swingStage = 0U;
                boss->armRotation = 0x380;
                if (1 & (u16)boss->countdown) {
                    strc14->state = 0x12C;
                } else {
                    strc14->state = 0x15E;
                }
                m4aSongNumStart(SFX_BOSS4_MACE_IMPACT);
            }
        } break;
        case 0x12C:
            boss->qArmVelX = SIN(strc14->phaseAngle) / 64;
            boss->qArmX += boss->qArmVelX;
            switch (boss->swingStage) {
                case 0:
                    boss->armRotation = (boss->armRotation - 4) & 0x3FF;
                    if (boss->armRotation == 0x300) {
                        boss->swingStage = 1;
                    }
                    break;
                case 1:
                    boss->armRotation = ((u16)boss->armRotation + 4) & 0x3FF;
                    if (boss->armRotation == 0x380) {
                        boss->swingStage = 2;
                    }
                    break;
            }
            strc14->phaseAngle = strc14->phaseAngle + 8;
            if (strc14->phaseAngle > 0x01FF) {
                strc14->phaseAngle = 0;
                boss->swingStage = 0U;
                if (++boss->swingCount > 1U) {
                    strc14->timer = 0x3C;
                    strc14->state = 0x190;
                } else {
                    m4aSongNumStart(SFX_BOSS4_MACE_IMPACT);
                }
            }

            if ((0x7F & strc14->phaseAngle) == 0) {
                BossParticle_Create(8U, (s16)(I(boss->qArmX) - 16), (I(boss->qWorldY) - 4), 0, 0, 0x10U, 0, NULL);
            }
            break;
        case 0x15E:
            boss->qArmVelX = SIN(strc14->phaseAngle) / 64;
            boss->qArmX += boss->qArmVelX;
            switch (boss->swingStage) { /* switch 3; irregular */
                case 0: /* switch 3 */
                    boss->armRotation = ((u16)boss->armRotation - 8) & 0x3FF;
                    if (boss->armRotation == 0x300) {
                        boss->swingStage = 1;
                    }
                    break;
                case 1: /* switch 3 */
                    boss->armRotation = (boss->armRotation + 8) & 0x3FF;
                    if (boss->armRotation == 0x380) {
                        boss->swingStage = 2;
                    }
                    break;
            }
            strc14->phaseAngle += 0x10;
            if (strc14->phaseAngle > 0x01FF) {
                strc14->phaseAngle = 0;
                boss->swingStage = 0U;
                if (++boss->swingCount > 3U) {
                    strc14->timer = 0x3C;
                    strc14->state = 0x190;
                } else {
                    m4aSongNumStart(SFX_BOSS4_MACE_IMPACT);
                }
            }
            if ((0x7F & strc14->phaseAngle) == 0) {
                BossParticle_Create(8U, (s16)(I(boss->qArmX) - 16), (I(boss->qWorldY) - 4), 0, 0, 0x10U, 0, NULL);
            }
            break;
        case 0x190:
            if (--strc14->timer == 0) {
                s32 qStartX, qTargetX;
                strc14->phaseAngle = 0;
                boss->swingStage = 0U;
                qStartX = boss->qArmX - Q(8);
                qTargetX = boss->qWorldX;
                boss->qArmVelX = (qTargetX - qStartX) / 64;
                boss->qPartY = boss->qArmY;
                strc14->state = 0x19A;
            }
            break;
        case 0x19A:
            boss->qArmX += boss->qArmVelX;
            arcHeight = (SIN(strc14->phaseAngle) * 0x50) / 0x40;
            boss->qArmY = boss->qPartY - arcHeight;
            switch (boss->swingStage) { /* switch 4; irregular */
                case 0: /* switch 4 */
                    boss->armRotation = (boss->armRotation - 0x10) & 0x3FF;
                    if (boss->armRotation == 0x280) {
                        boss->swingStage = 2;
                    }
                    break;
                case 1: /* switch 4 */
                    if (strc14->phaseAngle >= 0x100) {
                        boss->swingStage = 2;
                    }
                    break;
                case 2: /* switch 4 */
                    boss->armRotation = ((u16)boss->armRotation + 0x10) & 0x3FF;
                    if (boss->armRotation == 0) {
                        boss->swingStage = 10;
                    }
                    break;
            }
            strc14->phaseAngle += 8;
            if (strc14->phaseAngle > 0x01E0) {
                strc14->state = 0x3E8;
            }
            break;
        case 0x7D0:
            if (--strc14->timer == 0) {
                strc14->state = 0x3E8;
                return;
            }
            break;
        case 0x3E8:
            strc14->isActive = 0;
            strc14->state = 0x3F2;
            break;
    }
}

void Boss4Arm_UpdateClown(Boss4Cube *boss)
{
    s16 unusedS16A;
    s32 unusedS32A;
    s32 unusedS32B;
    s32 unusedS32C;
    u16 unusedU16A;
    u16 unusedU16B;
    u16 unusedU16C;
    u16 unusedU16D;
    u16 unusedU16E;
    s32 qSwayOffsetY = 0;
    Boss4SwayPlatform *arm = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &boss->sprMace;

    switch (arm->state) {
        case 0: {
            arm->timer = 0U;
            arm->phaseAngle = 0U;
            arm->qOffsetY = -0x2000;
            arm->swayAmplitude = 0x18;
            arm->state = 10;
        } break;

        case 10: {
            arm->qOffsetY -= Q(8);
            if (arm->qOffsetY <= -Q(100)) {
                arm->qOffsetY = -Q(100);
                arm->state = 100;
            }
        } break;

        case 100: {
            qSwayOffsetY = (SIN(arm->phaseAngle) * arm->swayAmplitude) / 64;
            arm->phaseAngle = (arm->phaseAngle - 32) & 0x3FF;
            if (arm->phaseAngle == 0) {
                arm->swayAmplitude -= 8;

                if (arm->swayAmplitude <= 0) {
                    arm->state = 0xC8U;
                }
            }
            s->animId = ANIMATION_BOSS_4_CLOWN_FACE;
            s->variant = 4;
            if ((arm->phaseAngle >= 0xC0) && (arm->phaseAngle <= 0x140)) {
                s->variant = 1;
            } else if ((arm->phaseAngle > 0x140) && (arm->phaseAngle < 0x02C0)) {
                s->animId = ANIMATION_BOSS_4_CLOWN_FACE;
                s->variant = 2;
            } else if ((arm->phaseAngle >= 0x2C0) && (arm->phaseAngle <= 0x340)) {
                s->animId = ANIMATION_BOSS_4_CLOWN_FACE;
                s->variant = 3;
            }
        } break;

        case 200: {
            s->animId = ANIMATION_BOSS_4_CLOWN_FACE;
            s->variant = 0;
            arm->timer = 0x3CU;
            arm->state = 210;
        } break;

        case 210: {
            if (--arm->timer == 0) {
                arm->state = 0x12CU;
            }
        } break;

        case 300: {
            arm->qOffsetY += 0x400;
            if (arm->qOffsetY >= -Q(32)) {
                arm->qOffsetY = -0x2000;
                arm->state = 0x3E8;
            }
        } break;

        case 1000: {
            arm->isActive = 0;
            arm->state = 0x3F2;
        } break;

            //    case 0x3F2:
            //        break;
    }
    boss->qArmX = boss->qWorldX;
    boss->qArmY = boss->qWorldY + arm->qOffsetY + qSwayOffsetY;
}

void Boss4Arm_Draw(Boss4Cube *boss)
{
    SpriteInstance *s;
    SpriteAffineParams *tf;
    s32 qVecX;
    s32 qVecY;
    s32 qWork;
    s32 qChainY;
    s32 qChainX;
    u16 chainAngle;
    u8 i;

    s = &boss->sprMace;
    tf = &boss->tfMace;
    switch (boss->attackKind) {
        case 0:
            s->x = I(boss->qArmX) - gCameraState.x;
            s->y = I(boss->qArmY) - gCameraState.y;
            tf->rotation = boss->armRotation;
            tf->x = s->x;
            tf->y = s->y;
            SpriteXform_Apply(s, tf);
            SpriteAnim_Step(s);
            SpriteDraw_Emit(s);

            if (boss->qArmY != (boss->qWorldY - Q(32))) {
                s = &boss->sprMaceNodes[0];
                qChainX = boss->qWorldX;
                qChainY = boss->qWorldY - Q(56);
                qVecX = boss->qArmX - qChainX;
                qVecY = boss->qArmY - qChainY;
                chainAngle = Sprite_CalcVectorAngle(I(qVecY), I(qVecX));
                qWork = (qVecX * qVecX) + (qVecY * qVecY);
                qVecX = Sqrt(qWork);
                qWork = qVecX / 8;
                qVecX = (qWork * COS(chainAngle)) / 0x4000;
                qVecY = (qWork * SIN(chainAngle)) / 0x4000;
                for (i = 0; i < 8; i++) {
                    s->x = I(qChainX) - gCameraState.x;
                    s->y = I(qChainY) - gCameraState.y;
                    SpriteDraw_Emit(s);
                    qChainX += qVecX;
                    qChainY += qVecY;
                }
            }
            break;
        case 1: {
            s->x = I(boss->qArmX) - gCameraState.x;
            s->y = I(boss->qArmY) - gCameraState.y;
            SpriteAnim_Step(s);
            SpriteDraw_Emit(s);
            qVecX = -(boss->qArmY + 0x3C00) + boss->qWorldY;
            qVecX /= 5;
            qWork = boss->qArmY + 0x1800;
            for (i = 0; i < 5; i++, qWork += qVecX) {
                if (i < 2) {
                    s = &boss->sprMaceNodes[i];
                    SpriteAnim_Step(s);
                }
                s->x = I(boss->qArmX) - gCameraState.x;
                s->y = I(qWork) - gCameraState.y;
                SpriteDraw_Emit(s);
            }
        } break;
        case 2:
            s->x = I(boss->qArmX) - gCameraState.x;
            s->y = I(boss->qArmY) - gCameraState.y;
            SpriteAnim_Step(s);
            SpriteDraw_Emit(s);

            s = &boss->sprMaceNodes[0];
            s->x = I(boss->qPartX) - gCameraState.x;
            s->y = I(boss->qPartY) - gCameraState.y;
            SpriteAnim_Step(s);
            SpriteDraw_Emit(s);
            break;
    }
}

static inline u16 Boss4_GetAttackSfx(Boss4Cube *boss)
{
    if (boss->attackKind == 1)
        return SFX_BOSS4_ATTACK_B;
    else
        return SFX_BOSS4_ATTACK_A;
}

void Boss4_TakeHit(Boss4Cube *boss)
{
    u16 unusedU16A;
    u32 prevHitCooldown = boss->hitCooldown;

    if (prevHitCooldown == 0) {
        BossPalAnim_Create(ANIMATION_PALETTE_BOSS_4_A, 0, 0x40, 0);
        boss->hitCooldown = 0x40;
        boss->cockpitState = 0x64;
        Boss4_ChooseAttack(boss);
        m4aSongNumStart(Boss4_GetAttackSfx(boss));

        if (boss->moveMode != 2) {
            boss->moveMode = 2;
            boss->qSpeedX = 0x80;
            boss->qMoveProgress = prevHitCooldown;
            if (I(boss->qWorldX) > 0x66F) {
                boss->moveMode = 3;
            }
        }
        if (gStageData.difficulty == 0) {
            if ((boss->qWorldX + 0x1000) > 0x677FF) {
                boss->confinePlayers = 1;
            }
        } else {
            if ((boss->qWorldX + 0x1800) > 0x677FF) {
                boss->confinePlayers = 1;
            }
        }

        if ((ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) && (gStageData.playerIndex == 0)) {
            MpSync_QueueBossEvent(3U, (u16)boss->attackKind);
        }
    }
}

void Boss4_TakeHitFromHost(Boss4Cube *boss, u8 attackKind)
{
    s32 unusedS32A;
    u16 unusedU16A;
    u8 unusedU8A;
    s32 songId;
    s32 unusedS32B;
    s32 zero;

    if (boss->hitCooldown == 0) {
        BossPalAnim_Create(ANIMATION_PALETTE_BOSS_4_A, 0, 0x40, 0);
        boss->hitCooldown = 0x40;
        boss->cockpitState = 0x64;
        boss->attackKind = attackKind;

        switch (boss->attackKind) {
            case 0:
                Boss4Arm_SpawnMace(boss);
                break;
            case 1:
                Boss4Arm_SpawnClown(boss);
                Boss4Confetti_Spawn(boss);
                break;
            case 2:
                Boss4Arm_SpawnMissile(boss);
                break;
        }
        zero = 0;
#ifndef NON_MATCHING
        asm("" ::"r"(zero));
#endif
        boss->isAttacking = 1;

        m4aSongNumStart(Boss4_GetAttackSfx(boss));

        if (boss->moveMode != 2) {
            boss->moveMode = 2;
            boss->qSpeedX = 0x80;
            boss->qMoveProgress = zero;
            if (I(boss->qWorldX) >= 0x670) {
                boss->moveMode = 3;
            }
        }

        if (gStageData.difficulty == DIFFICULTY_LEVEL_STANDARD) {
            if (boss->qWorldX + Q(16) >= Q(0x678)) {
                boss->confinePlayers = 1;
            }
        } else {
            if (boss->qWorldX + Q(24) >= Q(0x678)) {
                boss->confinePlayers = 1;
            }
        }
    }
}

void Boss4_HandleCoopMessage(u8 *msg, s16 param1)
{
    s32 msgType;
    Boss4Cube *boss;
    u16 msgValue;
    void *unusedPtrA;

    boss = TASK_PAYLOAD(gStageData.bossTask);
    msgType = 0x7F & msg[2];
    msgValue = msg[3] | (msg[4] << 8);

    switch (msgType) {
        case 1:
            boss->qWorldX = Q(msgValue);
            boss->isAlive = 0;
            boss->playerPair[0]->moveState |= MOVE_FLAG_IGNORE_INPUT;
            boss->playerPair[0]->moveState &= ~MOVE_FLAG_ON_ENTITY;
            boss->playerPair[0]->qSpeedGround = 0;
            boss->playerPair[0]->qSpeedAirX = 0;
            boss->playerPair[1]->moveState |= MOVE_FLAG_IGNORE_INPUT;
            boss->playerPair[1]->moveState &= ~MOVE_FLAG_ON_ENTITY;
            boss->playerPair[1]->qSpeedGround = 0;
            boss->playerPair[1]->qSpeedAirX = 0;
            boss->stateTimer = 0;
            gStageData.bossTask->entryFn = (void (*)())Boss4_TaskDefeatedFall;
            return;
        case 3:
            Boss4_TakeHitFromHost(boss, msgValue);
            return;
    }
}

void Boss4_TaskSelectIntro(void)
{
    Boss4Cube *boss;

    boss = TASK_PAYLOAD(gRunningTask);
    if (*boss->bossPhase == 3) {
        Tasks_Kill(gRunningTask);
        return;
    }
    if ((BossCommon_BeginCoopRegroup() << 0x18) != 0) {
        gRunningTask->entryFn = Boss4_TaskAwaitTrigger;
    } else {
        gRunningTask->entryFn = Boss4_TaskAwaitPlayers;
    }
    Boss4_Draw(boss);
}

void Boss4_TaskAwaitHostDefeat(void)
{
    Boss4Cube *boss = TASK_PAYLOAD(gRunningTask);
    boss->playerPair[0]->moveState |= MOVE_FLAG_IGNORE_INPUT;
    boss->playerPair[1]->moveState |= MOVE_FLAG_IGNORE_INPUT;
    Boss4_Draw(boss);
}

void Boss4_OnDestroy(TaskNode *t)
{
    Boss4Cube *boss = TASK_PAYLOAD(t);

    if (boss->tilePoolBody != NULL) {
        VramHeap_Release(boss->tilePoolBody);
    }

    if (boss->tilePoolCockpit != NULL) {
        VramHeap_Release(boss->tilePoolCockpit);
    }

    if (boss->tilePoolMace != NULL) {
        VramHeap_Release(boss->tilePoolMace);
    }

    if (boss->tilePoolSpray != NULL) {
        VramHeap_Release(boss->tilePoolSpray);
    }
}

void Boss4_BeginAttack(Boss4Cube *boss, u8 attackKind)
{
    boss->attackKind = attackKind;

    switch (boss->attackKind) {
        case 0:
            Boss4Arm_SpawnMace(boss);
            break;
        case 1:
            Boss4Arm_SpawnClown(boss);
            Boss4Confetti_Spawn(boss);
            break;
        case 2:
            Boss4Arm_SpawnMissile(boss);
            break;
    }

    boss->isAttacking = 1;
}

void Boss4Arm_SpawnMace(Boss4Cube *boss)
{
    Boss4SwayPlatform *strc14 = TASK_PAYLOAD(Tasks_Spawn(Boss4Arm_TaskMace, sizeof(Boss4SwayPlatform), 0x2200U, 0U, Boss4Arm_OnDestroy));
    strc14->boss = boss;
    strc14->isActive = 1;
    strc14->state = 0;
    strc14->timer = 0;
    strc14->phaseAngle = 0;
    Boss4Arm_InitSprites(strc14, 0);
}

void Boss4Arm_SpawnClown(Boss4Cube *boss)
{
    Boss4SwayPlatform *strc14 = TASK_PAYLOAD(Tasks_Spawn(Boss4Arm_TaskClown, sizeof(Boss4SwayPlatform), 0x2200U, 0U, Boss4Arm_OnDestroy));
    strc14->boss = boss;
    strc14->isActive = 1;
    strc14->state = 0;
    strc14->timer = 0;
    strc14->phaseAngle = 0;
    Boss4Arm_InitSprites(strc14, 1);
}

void Boss4Arm_SpawnMissile(Boss4Cube *boss)
{
    Boss4SwayPlatform *strc14 = TASK_PAYLOAD(Tasks_Spawn(Boss4Arm_TaskMissile, sizeof(Boss4SwayPlatform), 0x2200U, 0U, Boss4Arm_OnDestroy));
    strc14->boss = boss;
    strc14->isActive = 1;
    strc14->state = 0;
    strc14->timer = 0;
    strc14->phaseAngle = 0;
    Boss4Arm_InitSprites(strc14, 2);
}

void Boss4Arm_TaskMace(void)
{
    Boss4SwayPlatform *arm = TASK_PAYLOAD(gRunningTask);
    Boss4Cube *owner = arm->boss;
    SpriteInstance *armSprite = &owner->sprMace;

    if ((arm->isActive == 0) || (owner->isAlive == 0)) {
        Tasks_Kill(gRunningTask);
        return;
    }
    Boss4Arm_UpdateMace(arm, owner);
    Player_HurtOnSpriteHitbox(armSprite, (s32)owner->qArmX >> 8, (s32)owner->qArmY >> 8, 0, arm->boss->playerPair[0]);
    Player_HurtOnSpriteHitbox(armSprite, (s32)owner->qArmX >> 8, (s32)owner->qArmY >> 8, 0, arm->boss->playerPair[1]);
    Boss4Arm_Draw(arm->boss);
}

void Boss4Arm_TaskMissile(void)
{
    Boss4SwayPlatform *strc14 = TASK_PAYLOAD(gRunningTask);
    Boss4Cube *boss = strc14->boss;
    SpriteInstance *s = &boss->sprMace;
    if ((strc14->isActive == 0) || (boss->isAlive == 0)) {
        Tasks_Kill(gRunningTask);
        return;
    }
    Boss4Arm_UpdateMissile(strc14, boss);
    Player_HurtOnSpriteHitbox(s, I(boss->qArmX), I(boss->qArmY), 0, strc14->boss->playerPair[0]);
    Player_HurtOnSpriteHitbox(s, I(boss->qArmX), I(boss->qArmY), 0, strc14->boss->playerPair[1]);
    Boss4Arm_Draw(strc14->boss);
}

void Boss4Arm_OnDestroy(TaskNode *t)
{
    s16 unusedS16A;
    Boss4SwayPlatform *strc14 = TASK_PAYLOAD(t);
    Boss4Cube *boss = strc14->boss;

    if (boss->isIntro != 0) {
        boss->cockpitState = 0;
    } else {
        boss->cockpitState = 0xC8;
    }
}

void Boss4_NoOpA(void) { }

void Boss4_NoOpB(void) { }

void Boss4_SetMoveMode(Boss4Cube *boss, u16 param1)
{
    if (boss->moveMode != param1) {
        boss->moveMode = param1;
        switch (boss->moveMode) {
            case 0:
                boss->bounceCount = 0;
                boss->qSpeedX = 0;
                boss->qMoveProgress = 0;
                break;
            case 1:
                boss->qSpeedX = -8;
                boss->qMoveProgress = 0;
                break;
            case 2:
                boss->qSpeedX = 0x80;
                boss->qMoveProgress = 0;
                if ((s32)((s32)boss->qWorldX >> 8) > 0x66F) {
                    boss->moveMode = 3;
                    return;
                }
                break;
            case 4:
                boss->bounceCount = 0;
                boss->qSpeedX = 0x800;
                boss->qMoveProgress = 0;
                break;
        }
    }
}

void Boss4_SetCockpitAnim(Boss4Cube *boss, u8 param1)
{
    SpriteInstance *s = &boss->sprCockpit;

    s->frameFlags = 0x1000;
    switch (param1) { /* irregular */
        case 0:
            s->animId = 0x4CB;
            s->variant = 0;
            s->frameFlags = 0x1000;
            s->frameFlags |= 0x3E;
            s->frameFlags |= 0x1000;
            break;
        case 1:
            s->animId = 0x4CB;
            s->variant = 1;
            break;
        case 2:
            s->animId = 0x4CB;
            s->variant = 2;
            break;
    }
    s->lastVariantId = -1;
}

void Boss4_AllocArmVram(Boss4Cube *boss) { boss->tilePoolMace = VramHeap_Acquire(0x54); }

void Boss4_BeginDefeat(Boss4Cube *boss)
{
    boss->isAlive = 0;
    boss->playerPair[0]->moveState |= MOVE_FLAG_IGNORE_INPUT;
    boss->playerPair[0]->moveState &= ~MOVE_FLAG_ON_ENTITY;
    boss->playerPair[0]->qSpeedGround = 0;
    boss->playerPair[0]->qSpeedAirX = 0;
    boss->playerPair[1]->moveState |= MOVE_FLAG_IGNORE_INPUT;
    boss->playerPair[1]->moveState &= ~MOVE_FLAG_ON_ENTITY;
    boss->playerPair[1]->qSpeedGround = 0;
    boss->playerPair[1]->qSpeedAirX = 0;
    boss->stateTimer = 0;
}

void Boss4_NoOpC(void) { }

void Boss4_NoOpD(void) { }
