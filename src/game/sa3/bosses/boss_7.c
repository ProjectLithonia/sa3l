#include "global.h"
#include "core.h"
#include "trig.h"
#include "malloc_vram.h"
#include "mp_link_sync.h"
#include "lib/m4a/m4a.h"
#include "game/bosses.h"
#include "game/sa3/bosses/eggman_escape.h"
#include "game/sa3/stage/stage.h"
#include "game/shared/stage/music_manager.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/screen_shake.h"
#include "game/shared/stage/terrain_collision.h"
#include "game/sa3/bosses/eggman_escape.h"
#include "game/save.h" // DIFFICULTY_LEVEL_STANDARD
#include "constants/animations.h"
#include "constants/move_states.h"
#include "constants/songs.h"

#define EGGGRAV_SHARD_TOTAL 3

typedef struct {
    /* 0x00 */ s32 qBaseX;
    /* 0x04 */ s32 qBaseY;
    /* 0x08 */ s32 qSwingVelX;
    /* 0x0C */ s32 reserved0C;
    /* 0x10 */ u8 pad10[0x4];
    /* 0x14 */ s32 qSwingX;
    /* 0x18 */ s32 reserved18;
    /* 0x1C */ u8 *bossPhase;
    /* 0x20 */ u8 pad20;
    /* 0x21 */ u8 lives;
    /* 0x22 */ u8 movingLeft;
    /* 0x23 */ u8 attackSide;
    /* 0x24 */ u8 attackTimer;
    /* 0x25 */ u8 attackChoice;
    /* 0x26 */ u8 stateId;
    /* 0x27 */ u8 hitFlag;
    /* 0x28 */ u8 defeatComplete;
    /* 0x29 */ u8 stepTimer;
    /* 0x2A */ u8 flipCount;
    /* 0x2B */ u8 subState;
    /* 0x2B */ u16 timer;
    /* 0x2E */ u8 playerTubeState[2];
    /* 0x2B */ u16 stateTimer;
    /* 0x2B */ s16 qDiveVelY;
    /* 0x2B */ u16 particleAngles[4];
    /* 0x2B */ s32 qDiveOffsetY;
    /* 0x30 */ u8 pad40[0x4];
    /* 0x2B */ s32 qFallOffsetY;
    /* 0x48 */ u8 *vramParticles;
    /* 0x4C */ u8 *vramTunnel;
    /* 0x50 */ PlayerActor *playerPair[SOLO_TEAM_SIZE];
    /* 0x58 */ SpriteInstance sprPod;
    /* 0x80 */ SpriteInstance sprEggman;
    /* 0xA8 */ SpriteInstance sprGemerlHook;
    /* 0xD0 */ TaskNode *chainTask;
    /* 0xD4 */ u8 defeatStarted;
} Boss7Gravity; /* 0xD8 */

typedef struct {
    /* 0x00 */ Boss7Gravity *boss;
    /* 0x04 */ s32 qLinkOffsetY[21];
    /* 0x58 */ s32 qLinkVelY[21];
    /* 0xB0 */ s32 reservedAC;
    /* 0xB0 */ u8 reservedB0;
    /* 0xB1 */ u8 hazardsEnabled;
    /* 0xB2 */ u8 dismissRequested;
    /* 0xB3 */ u8 blinkPhase;
    /* 0xB3 */ s8 standingLink;
    /* 0xB3 */ u8 pressedLink;
    /* 0xB3 */ u8 launchMode;
    /* 0xB3 */ s8 launchLink;
    /* 0xB3 */ u8 reboundsLeft;
    /* 0xB3 */ u8 padB9;
    /* 0xB3 */ u8 padBA;
    /* 0xB3 */ u8 padBB;
    /* 0xB3 */ s32 qLinkDeltaY;
    /* 0xB3 */ s32 qAccelY;
    /* 0xC4 */ PointS32 qOrigin;
    /* 0xCC */ SpriteInstance sprLink;
    /* 0xF4 */ PlayerActor *playerPair[SOLO_TEAM_SIZE];
    /* 0xFC */ Boss7Gravity *owner;
} Boss7LinkChain; /* 0x100 */

typedef struct {
    /* 0x00 */ u8 *animActive;
    /* 0x08 */ u8 *doneFlag;
    /* 0x08 */ u8 hasShards;
    /* 0x08 */ u8 reserved09;
    /* 0x0C */ s32 *posXPtr; // BUG: These pointers get used as s32, but sometimes set to be a SpriteInstance's x/y, which are s16 values.
    /* 0x0C */ s32 *posYPtr; // BUG: These pointers get used as s32, but sometimes set to be a SpriteInstance's x/y, which are s16 values.
    /* 0x14 */ s32 qSmokeOffsetX[2];
    /* 0x14 */ s32 qSmokeOffsetY[2];
    /* 0x24 */ s32 qShardPos[2][2];
    /* 0x24 */ s32 qShardVelX;
    /* 0x24 */ s32 qShardVelY;
    /* 0x08 */ u8 *vramCursor;
    /* 0x08 */ EggescRigHeader *anchorEntity;
    /* 0x28 */ SpriteInstanceHb2 sprites[4];
} Boss7DebrisBurst; /* 0x104 */

typedef struct {
    /* 0x00 */ u8 playerState[2];
    /* 0x02 */ u8 pad02[2];
    /* 0x04 */ u16 pushTimer[2];
    /* 0x08 */ PointS16 spritePos[4];
    /* 0x18 */ SpriteInstance s;
    /* 0x40 */ PlayerActor *playerPair[SOLO_TEAM_SIZE];
    /* 0x48 */ Boss7Gravity *boss;
} Boss7PlayerPush; /* 0x4C */

typedef struct {
    s32 offsetXFirst, y0;
    s32 offsetXSecond, y1;
} Boss7PointPair;

typedef struct {
    /* 0x00 */ u8 *doneFlag;
    // TODO: qUnk4 / qUnkC are not Vec2's apparently?
    /* 0x04 */ s32 qOffsetXs[2];
    /* 0x0C */ s32 qOffsetYs[2];
    /* 0x14 */ s32 *baseXPtr;
    /* 0x18 */ s32 *baseYPtr;
    /* 0x1C */ SpriteInstance s;
    /* 0x44 */ u8 pad44[0x8];
} Boss7Flash; /* 0x4C */

typedef struct {
    /* 0x00 */ u8 *bossPhase;
    /* 0x04 */ u8 reserved04;
    /* 0x04 */ u16 reserved06;
    /* 0x04 */ u16 radius[8];
    /* 0x00 */ s32 *centerXPtr;
    /* 0x00 */ s32 *centerYPtr;
    /* 0x00 */ s32 reserved20;
    /* 0x04 */ PointS32 qOffset[8];
    SpriteInstance *sprite;
} Boss7RadialBurst;

typedef struct {
    /* 0x08 */ u8 *doneFlag;
    /* 0x08 */ u8 spriteActive[2];
    /* 0x08 */ s16 *posXPtr;
    /* 0x0C */ s16 *posYPtr;
    /* 0x10 */ s32 qOffsetX[2];
    /* 0x18 */ s32 qOffsetY[2];
    EggescRigHeader *anchorEntity;
    SpriteInstanceHb2 sprExplosionB;
    SpriteInstanceHb2 sprExplosionA;
} Boss7ExplosionPair;

typedef struct {
    /* 0x08 */ u8 *aliveFlag;
    /* 0x08 */ u8 reserved04;
    /* 0x08 */ u16 reserved06;
    /* 0x08 */ s32 *posXPtr;
    /* 0x0C */ s32 *posYPtr;
    /* 0x10 */ s32 qWavePhase;
    /* 0x14 */ s32 qOffset[2][2];
    /* 0x24 */ SpriteInstance *sprite;
} Boss7PlumeData;

typedef struct {
    /* 0x00 */ u8 *statusPtr;
    u8 drawCount;
    s8 dirX;
    s8 dirY;
    u8 pad07;
    u16 settleCounter;
    /* 0x00 */ u8 pad0A[0x2];
    s32 qVelX;
    s32 qVelY;
    s32 reserved14;
    s32 qBounceAccel;
    s32 reserved1C;
    s32 qPosX;
    s32 qPosY;
    /* 0x28 */ SpriteInstance *sprite;
    /* 0x2C */ void *reserved2C;
} Boss7Shard;

typedef struct {
    /* 0x00 */ u8 *activeCountPtr;
    /* 0x04 */ u8 flashActive;
    /* 0x05 */ u8 flashTileIndex;
    /* 0x06 */ u8 shardTileIndex;
    /* 0x07 */ u8 pad07;
    /* 0x08 */ u16 reserved08;
    /* 0x09 */ u16 camXAtSpawn;
    /* 0x09 */ u16 camYAtSpawn;
    /* 0x0A */ u8 pad0E[0x2];
    /* 0x10 */ s32 *anchorXPtr;
    /* 0x14 */ s32 *anchorYPtr;
    /* 0x20 */ s32 qAnchorX;
    /* 0x20 */ s32 qAnchorY;
    /* 0x20 */ s32 reserved20;
    /* 0x24 */ PointS32 qFlashOffset[EGGGRAV_SHARD_TOTAL];
    /* 0x3C */ PointS32 qShardPos[EGGGRAV_SHARD_TOTAL];
    /* 0x54 */ s32 qShardVelX[EGGGRAV_SHARD_TOTAL];
    /* 0x60 */ s32 qShardVelY[EGGGRAV_SHARD_TOTAL];
    /* 0x6C */ SpriteInstance sprFlash;
    /* 0x94 */ SpriteInstance sprShard;
} Boss7ShatterEffect; /* 0xBC */

typedef struct {
    u16 animId;
    u16 variantIndex;
} BossAnimChoice;

TaskNode *Boss7_Create(u8 *bossPhase, s32 worldX, s32 worldY);
void Boss7_TaskDescent(void);
void Boss7_TaskArenaIntro(void);
void Boss7_TaskPatrol(void);
void Boss7_TaskDamaged(void);
void Boss7_TaskFlipFrenzy(void);
void Boss7_TaskSlamAttack(void);
void Boss7_TaskFlipSide(void);
void Boss7_TaskDefeatStart(void);
void Boss7_TaskDefeatFall(void);
void Boss7_TaskDefeatFlicker(void);
void Boss7_TaskDefeatRelease(void);
void Boss7Tube_TaskPlayerEntry(void);
void Boss7_UpdateSprites(Boss7Gravity *boss);
void Boss7_CheckPlayerHits(Boss7Gravity *boss);
void Boss7Tube_Create(Boss7Gravity *boss);
void Boss7_HandleSyncCommand(u8 *param0, s16 param1);
TaskNode *Boss7Chain_Create(Boss7Gravity *boss);
void Boss7Chain_TaskUpdate(void);
void Boss7Chain_StepPhysics(Boss7LinkChain *strc100);
void Boss7_HurtPlayerOnBody(Boss7Gravity *boss, PlayerActor *p);
void Boss7_TaskInit(void);
u8 Boss7Chain_IsSettled(TaskNode *task_EggGravity100);
void Boss7_TaskAwaitPlayersCoop(void);
void Boss7_StepSwing(Boss7Gravity *boss);
void Boss7_UpdateSwingSpeed(Boss7Gravity *boss);
void Boss7_SetBodyAnim(Boss7Gravity *boss, u8 animIndex);
void Boss7_RequestDefeat(Boss7Gravity *boss);
void Boss7_OnDestroy(TaskNode *t);
void Boss7Chain_SetLaunchMode(TaskNode *t, s8 mode);
void Boss7Chain_ApplyImpulse(TaskNode *task_EggGravity100, u8 pushDown, s32 qWorldX, s32 qImpulse);
void Boss7Chain_SetReboundCount(TaskNode *t, s8 value);
bool32 Boss7Radial_StepSpread(Boss7RadialBurst *strc68);
void Boss7Chain_OnDestroy(struct TaskNode *t);
void Boss7Chain_HandlePlayer(Boss7LinkChain *strc100, u8 pid);
extern u8 Boss7Radial_Draw(Boss7RadialBurst *strc68);
s32 Boss7Plume_Draw(Boss7PlumeData *strc28);
bool32 Boss7Plume_StepWobble(Boss7PlumeData *strc28);
AnimStepResult Boss7Wreck_DrawBurst(Boss7ShatterEffect *strcBC);
void Boss7Wreck_DrawChunks(Boss7ShatterEffect *strcBC);
s32 Boss7Wreck_StepFall(Boss7ShatterEffect *strcBC);
void Boss7Bounce_TaskFinish(void);
s32 Boss7Bounce_StepFloorBounce(Boss7Shard *strc30);
void Boss7Bounce_TaskAwaitExit(void);
void Boss7Bounce_StepBounds(Boss7Shard *strc30);
void Boss7Radial_Create(SpriteInstance *s, PointS32 *vec, u8 *);
void Boss7Bounce_DrawSprite(Boss7Shard *strc30);
void Boss7Radial_OnDestroy(TaskNode *t);
void Boss7Radial_TaskRun(void);
void Boss7Bounce_TaskRun(void);
void Boss7Bounce_OnDestroy(TaskNode *t);
void Boss7Plume_OnDestroy(TaskNode *t);
void Boss7Plume_TaskRun(void);
void Boss7_TaskAwaitCutscene(void);
void Boss7_TaskAwaitStart(void);
void Boss7Debris_TaskRun(void);
void Boss7Debris_OnDestroy(TaskNode *t);
void Boss7Debris_InitFragments(Boss7DebrisBurst *strc104);
void Boss7Flash_TaskRun(void);
static void Boss7Wreck_InitSprites(Boss7ShatterEffect *strcBC);
void Boss7Wreck_TaskRun(void);
void Boss7Wreck_OnDestroy(TaskNode *t);
void Boss7Flash_OnDestroy(TaskNode *t);
extern EggescRigHeader *EggescRig_FindNodeByAnim(EggescRigHeader **spriteArray, u8 spriteCount, AnimIndex anim, u8 pattern, u8 *remaining);

// TEMP

#if 0 // M2C
TaskNode *Boss7_Create(u8 *bossPhase, s32 worldX, s32 worldY, Boss7Gravity *boss);
void Boss7_TaskDescent(Boss7Gravity *boss);
void Boss7_TaskArenaIntro(Boss7Gravity *boss);
void Boss7_TaskPatrol(Boss7Gravity *boss);
void Boss7_TaskDamaged(Boss7Gravity *boss);
void Boss7_TaskFlipFrenzy(Boss7Gravity *boss);
void Boss7_TaskSlamAttack(Boss7Gravity *boss);
void Boss7_TaskFlipSide(Boss7Gravity *boss);
void Boss7_TaskDefeatStart(Boss7Gravity *boss);
void Boss7_TaskDefeatFall(Boss7Gravity *boss);
void Boss7_TaskDefeatFlicker(Boss7Gravity *boss);
void Boss7_TaskDefeatRelease(Boss7Gravity *boss);
void Boss7Debris_TaskRun(Boss7DebrisBurst *strc104);
void Boss7Tube_Create(Boss7Gravity *boss, Boss7PlayerPush *strc4C);
TaskNode *Boss7Chain_Create(Boss7Gravity *boss, Boss7LinkChain *strc100);
void Boss7Tube_TaskPlayerEntry(Boss7PlayerPush *strc4C);
void Boss7Chain_TaskUpdate(Boss7LinkChain *strc100);
#endif

extern void BossCommon_ReleasePlayers(void);
extern void EggmanEscape_Create(s32 *, NoArgCallback);
extern bool32 BossCommon_IsCheeseColliding(SpriteInstance *);
extern void Boss7Wreck_Create(PointS32 *, s8 *);
s32 Boss7Debris_StepFall(Boss7DebrisBurst *strc104, PointS32 *pos);
void Boss7Debris_DrawFragments(Boss7DebrisBurst *strc104, PointS32 *pos);

extern const u16 kBoss7TubePositions[4][2];
extern const BossAnimChoice kBoss7AnimsEggman[4];
extern const u16 kBoss7AttackIntervals[8];
extern const u16 kBoss7AttackChances[4][4];
extern const BossAnimChoice kBoss7CockpitAnimChoices[4];
extern const BossAnimChoice kBoss7AnimsGemerl[5];
extern const s32 kBoss7SwingSpeeds[];
extern const u32 kBoss7ChainImpulses[];
extern const TileLoadEntryAnimFirst kBoss7SmokeTiles[4];
extern const TileLoadEntryAnimFirst kBoss7ExplosionTiles[4];
extern const TileLoadEntryAnimFirst kBoss7ShardTiles[6];
extern const u8 kBoss7BurstAngles[ARRAY_COUNT(((Boss7RadialBurst *)NULL)->radius)];
void Boss7Smoke_TaskRun(void);
void Boss7Smoke_OnDestroy(TaskNode *t);

TaskNode *Boss7_Create(u8 *bossPhase, s32 worldX, s32 worldY)
{
    Boss7Gravity *boss;
    TaskNode *t;
    u8 *vram;
    u8 lives;
    SpriteInstance *s;

    t = Tasks_Spawn(Boss7_TaskInit, sizeof(Boss7Gravity), 0x2100U, 0U, Boss7_OnDestroy);
    boss = TASK_PAYLOAD(t);
    gStageData.bossTask = t;
    boss->qBaseX = Q(0x408);
    boss->qBaseY = Q(0x249);
    boss->qSwingX = 0;
    boss->reserved18 = 0;
    boss->qDiveVelY = 0;
    boss->qDiveOffsetY = 0;
    boss->qFallOffsetY = 0;
    boss->stateTimer = 0;
    boss->movingLeft = 0;
    boss->attackSide = 0;
    boss->attackTimer = 0;
    boss->attackChoice = 0;
    boss->stateId = 0;
    boss->hitFlag = 0;
    boss->defeatComplete = 0;
    boss->defeatStarted = 0;
    if (gStageData.difficulty == 0) {
        boss->lives = 8;
    } else {
        boss->lives = 6;
    }
    boss->bossPhase = bossPhase;
    boss->playerPair[PLAYER_SLOT_A] = &gPlayers[PLAYER_SLOT_A];
    boss->playerPair[PLAYER_SLOT_B] = &gPlayers[gPlayers->identityBits.partnerIndex];
    boss->particleAngles[0] = 0;
    boss->particleAngles[1] = 0;
    boss->qSwingVelX = 0;
    boss->reserved0C = 0;
    Boss7_UpdateSwingSpeed(boss);
    boss->vramParticles = VramHeap_Acquire(116);
    boss->vramTunnel = VramHeap_Acquire(30);
    vram = VramHeap_Acquire(0x41);
    s = &boss->sprPod;
    s->tiles = vram;
    s->animId = ANIMATION_BOSS_7_COCKPIT;
    s->variant = 0;
    s->oamOrderBits = 0x540;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0x1000;
    SpriteAnim_Step(s);
    vram += 0x480;

    s = &boss->sprEggman;
    s->tiles = vram;
    s->animId = ANIMATION_BOSS_7_EGGMAN_ROTATED;
    s->variant = 0;
    s->oamOrderBits = 0x500;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0x1000;
    SpriteAnim_Step(s);
    vram += 0x120;

    s = &boss->sprGemerlHook;
    s->tiles = vram;
    s->animId = ANIMATION_BOSS_7_GEMERL;
    s->variant = 0;
    s->oamOrderBits = 0x580;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0x1000;
    SpriteAnim_Step(s);

    boss->chainTask = Boss7Chain_Create(boss);
    Boss7Tube_Create(boss);
    BossCommon_SeedCoopRandom();
    return t;
}

void Boss7_TaskDescent(void)
{
    PlayerActor *player;
    PlayerActor *partner;
    u8 i;
    Boss7Gravity *boss = TASK_PAYLOAD(gRunningTask);

    for (i = 0; i < ARRAY_COUNT(boss->playerPair); i++) {
        player = boss->playerPair[i];

        if (!((MOVE_FLAG_IGNORE_INPUT | MOVE_FLAG_DEAD) & player->moveState)) {
            if (player->qWorldY >= 0xD700) {
                player->moveState |= MOVE_FLAG_IGNORE_INPUT;
                if (player->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
                    PlayerTag_AbortCharge(player);
                }
                if (player->moveState & MOVE_FLAG_TAG_SUMMONED) {
                    player->moveState &= ~MOVE_FLAG_TAG_SUMMONED;
                }
                Player_EnterCurledBounce(player);
            }
        } else if ((MOVE_FLAG_IGNORE_INPUT & player->moveState) && (player->qWorldY < 0xD700)) {
            player->moveState = player->moveState & ((u32)~MOVE_FLAG_IGNORE_INPUT);
        }
        if ((s32)player->qWorldX > 0x4A5FF) {
            player->qWorldX = 0x4A600;
            player->qSpeedAirX = 0;
            player->qSpeedGround = 0;
        }
    }

    player = &gPlayers[gStageData.playerIndex];
    partner = &gPlayers[player->identityBits.partnerIndex];
    if ((s32)player->qWorldY > 0x225FF) {
        gCameraState.limitTop = 0x1B8;
        gCameraState.limitBottom = 0x2D8;
        boss->stateTimer = 0;
        if (ACTIVE_PLAY_MODE != GAME_MODE_MP_STORY_COOP) {
            MusManager_RequestSong(0x34);
            gRunningTask->entryFn = Boss7_TaskArenaIntro;
            if ((partner->qWorldY >= 0x28A00) && (partner->identityBits.inputSource == 2)) {
                partner->qSpeedGround = 0;
                partner->qSpeedAirY = 0;
                partner->qSpeedAirX = 0;
                partner->qWorldX = player->qWorldX;
                partner->qWorldY = player->qWorldY;
                partner->layer = player->layer;
                partner->hurtGraceFrames = 0x78;
                partner->airLeft = 0xE;
                partner->airTickTimer = 0x3C;
                partner->moveState &= ((u32)~MOVE_FLAG_DEAD);
                PlayerState_AssignHandler(partner, Player_EnterIdle);
            }
        } else {
            BossCommon_BeginCoopRegroup();
            gRunningTask->entryFn = Boss7_TaskAwaitPlayersCoop;
        }
    }

    Boss7_UpdateSprites(boss);
}

void Boss7_TaskArenaIntro(void)
{
    PlayerActor *player;
    PlayerActor *partner;
    s32 unusedValue;
    u16 unusedHalfA;
    u16 unusedHalfB;
    u16 unusedHalfC;
    u8 i;
    Boss7Gravity *boss = TASK_PAYLOAD(gRunningTask);
    Boss7LinkChain *strc100 = TASK_PAYLOAD(boss->chainTask);

    boss->stateTimer += 1;
    if (!(boss->playerPair[0]->moveState & MOVE_FLAG_DEAD) && !(boss->stateTimer & 2)) {
        gDisplayControl |= 0x100;
    } else {
        gDisplayControl &= ~0x100;
    }

    switch (boss->stateTimer) {
        case 30:
            player = boss->playerPair[0];
            player->moveState &= ~MOVE_FLAG_IGNORE_INPUT;
            partner = boss->playerPair[1];
            partner->moveState &= ~MOVE_FLAG_IGNORE_INPUT;
            break;

        case 67:
            Boss7_SetBodyAnim(boss, 4);
            break;

        case 127:
            strc100->hazardsEnabled = 1;
            gDisplayControl |= 0x100;
            boss->stateTimer = 0U;
            Boss7_SetBodyAnim(boss, 0);
            BossCommon_ResetCoopSync();
            gRunningTask->entryFn = Boss7_TaskPatrol;
            break;
    }

    for (i = 0; i < 2; i++) {
        PlayerActor *p = boss->playerPair[i];
        if ((p->moveState & MOVE_FLAG_IGNORE_INPUT) && ((s32)p->qWorldX >= 0x4A600)) {
            p->qWorldX = 0x4A600;
            p->qSpeedAirX = 0;
            p->qSpeedGround = 0;
        }
    }

    Boss7_UpdateSprites(boss);
}

void Boss7_TaskPatrol(void)
{
    u32 attackAllowed;
    u8 i;
    Boss7Gravity *boss = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *spr80 = &boss->sprEggman;
    SpriteInstance *cockpit = &boss->sprPod;
    SpriteInstance *gemerlAnchor = &boss->sprGemerlHook;
    PlayerActor *p = boss->playerPair[PLAYER_SLOT_A];

    boss->stateTimer = (u16)(boss->stateTimer + 1);
    boss->stateId = 0;
    Boss7_StepSwing(boss);
    Boss7_HurtPlayerOnBody(boss, boss->playerPair[PLAYER_SLOT_A]);
    Boss7_HurtPlayerOnBody(boss, boss->playerPair[PLAYER_SLOT_B]);
    Boss7_CheckPlayerHits(boss);

    if (boss->hitFlag != 0) {
        boss->hitFlag = 0;
        boss->subState = 0;
        boss->timer = 1;
        gRunningTask->entryFn = Boss7_TaskDamaged;
        if (ACTIVE_PLAY_MODE != GAME_MODE_MP_STORY_COOP) {

        } else if (gStageData.playerIndex == 0) {
            MpSync_QueueBossEvent(3U, 0);
        } else {
            MpSync_QueueBossEvent(4U, 0);
        }
    } else {
        if ((boss->attackTimer == 0) || (--boss->attackTimer == 0)) {
            boss->attackTimer = kBoss7AttackIntervals[boss->lives];
            attackAllowed = 0;
            if (boss->attackSide == 0) {
                if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                    attackAllowed = 1;
                } else {
                    attackAllowed = 0;
                }
            } else if (!(p->moveState & MOVE_FLAG_GRAVITY_FLIPPED)) {
                attackAllowed = 1;
            }
            boss->attackChoice = 0;
            if (attackAllowed != 0) {
                // TODO: Fake-match!
#ifndef NON_MATCHING
                register s32 qScratch asm("r0");
                register s32 distPx asm("r1");
#else
                s32 qScratch;
                s32 distPx;
#endif
                qScratch = boss->qBaseX;
                qScratch += boss->qSwingX;
                distPx = p->qWorldX;
                distPx -= qScratch;
                // TODO: Use ABS() macro!
                qScratch = distPx;
                if (distPx < 0) {
                    qScratch = -distPx;
                }
                distPx = I(qScratch);
                for (i = 0; i < 4; i++) {
                    if ((distPx) <= kBoss7AttackChances[i][0]) {
                        if ((LCG_NEXT_U32() % 10000U) <= kBoss7AttackChances[i][1]) {
                            if ((LCG_NEXT_U32() % 10000U) <= kBoss7AttackChances[i][2]) {
                                boss->attackChoice = 1;
                            } else {
                                boss->attackChoice = 2;
                            }
                        }
                        break;
                    }
                }
            }

            switch (boss->attackChoice) {
                case 0:
                    break;
                case 1:
                    boss->subState = 0;
                    boss->timer = 1;
                    gRunningTask->entryFn = Boss7_TaskSlamAttack;
                    break;
                case 2:
                    boss->stepTimer = 0xC;
                    gRunningTask->entryFn = Boss7_TaskFlipSide;
                    if (boss->attackSide != 0) {
                        boss->attackSide = 0;
                        spr80->animId = kBoss7AnimsEggman[2].animId;
                        spr80->variant = (u8)kBoss7AnimsEggman[2].variantIndex;
                        spr80->lastAnimId = -1;
                        spr80->lastVariantId = -1;
                        cockpit->animId = kBoss7CockpitAnimChoices[2].animId;
                        cockpit->variant = (u8)kBoss7CockpitAnimChoices[2].variantIndex;
                        cockpit->lastAnimId = -1;
                        cockpit->lastVariantId = -1;
                        gemerlAnchor->animId = kBoss7AnimsGemerl[2].animId;
                        gemerlAnchor->variant = (u8)kBoss7AnimsGemerl[2].variantIndex;
                        gemerlAnchor->lastAnimId = -1;
                        gemerlAnchor->lastVariantId = -1;
                    } else {
                        boss->attackSide = 1;
                        spr80->animId = kBoss7AnimsEggman[3].animId;
                        spr80->variant = kBoss7AnimsEggman[3].variantIndex;
                        spr80->lastAnimId = -1;
                        spr80->lastVariantId = -1;
                        cockpit->animId = kBoss7CockpitAnimChoices[3].animId;
                        cockpit->variant = (u8)kBoss7CockpitAnimChoices[3].variantIndex;
                        cockpit->lastAnimId = -1;
                        cockpit->lastVariantId = -1;
                        gemerlAnchor->animId = kBoss7AnimsGemerl[3].animId;
                        gemerlAnchor->variant = kBoss7AnimsGemerl[3].variantIndex;
                        gemerlAnchor->lastAnimId = -1;
                        gemerlAnchor->lastVariantId = -1;
                    }
                    break;
            }
        }
    }

    if (boss->lives == 0) {
        if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
            if (boss->defeatStarted == 0) {
                MpSync_QueueBossEvent(1U, (u16)((boss->qSwingX << 8) >> 0x10));
                goto block_36;
            }
        } else if (boss->defeatStarted == 0) {
        block_36:
            Boss7_RequestDefeat(boss);
            gRunningTask->entryFn = Boss7_TaskDefeatStart;
        }
    }
    Boss7_UpdateSprites(boss);
}

void Boss7_TaskDamaged(void)
{
    Boss7Gravity *boss = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *gemerlAnchor = &boss->sprGemerlHook;
    s32 unusedValueA;
    s32 unusedValueB;
    s32 reachedLimit;
    s32 reachedHome;
    u8 unusedByteA;
    u8 unusedByteB;
    u8 unusedByteC;
    void (*unusedCallback)(Boss7Gravity *);

    boss->stateTimer = (u16)(boss->stateTimer + 1);
    Boss7_HurtPlayerOnBody(boss, boss->playerPair[0]);
    Boss7_HurtPlayerOnBody(boss, boss->playerPair[1]);

    switch (boss->subState) {
        case 0:
            boss->stateId = 3;
            gemerlAnchor->animId = kBoss7AnimsGemerl[4].animId;
            gemerlAnchor->variant = kBoss7AnimsGemerl[4].variantIndex;
            gemerlAnchor->lastAnimId = -1;
            gemerlAnchor->lastVariantId = -1;
            if (boss->attackSide != 0) {
                boss->qDiveVelY = +0x600;
            } else {
                boss->qDiveVelY = -0x600;
                gemerlAnchor->frameFlags |= 0x800;
            }
            Boss7Chain_SetLaunchMode(boss->chainTask, 1);
            m4aSongNumStart(SFX_BOSS7_DAMAGED);
            boss->subState = 0xA;
            break;
        case 10:
            boss->qDiveOffsetY += boss->qDiveVelY;
            reachedLimit = 0;
            if (boss->attackSide != 0) {
                if (I(boss->qBaseY) > 0x2C8) {
                    reachedLimit = 1;
                }
            } else if (I(boss->qBaseY) < 456) {
                reachedLimit = 1;
            }

            if (reachedLimit != 0) {
                BossPalAnim_Create(ANIMATION_PALETTE_BOSS_7_A, 0, 0x3A, 0);
                BossPalAnim_Create(ANIMATION_PALETTE_BOSS_7_B, 0, 0x3A, 0);
                boss->qDiveVelY = 0;
                boss->subState = 0xB;
                gemerlAnchor->animId = kBoss7AnimsGemerl[boss->attackSide].animId;
                gemerlAnchor->variant = kBoss7AnimsGemerl[boss->attackSide].variantIndex;
                gemerlAnchor->lastAnimId = -1;
                gemerlAnchor->lastVariantId = -1;
                if (boss->attackSide != 0) {
                    Boss7_SetBodyAnim(boss, 8);
                } else {
                    FRAME_BIT_LOWER(gemerlAnchor, Y_FLIP);
                    Boss7_SetBodyAnim(boss, 5);
                }

                if (boss->lives != 0) {
                    boss->lives--;
                }
                if (gStageData.difficulty == DIFFICULTY_LEVEL_STANDARD) {
                    if (boss->lives == 4) {
                        MusManager_RequestSong(0x35);
                    }
                } else if (boss->lives == 3) {
                    MusManager_RequestSong(0x35);
                }
                m4aSongNumStart(SFX_BOSS_HIT);
                BossCommon_PlayEggmanHitVoice();
            }
            break;
        case 11:
            reachedHome = 0;
            if (boss->attackSide != 0) {
                boss->qDiveVelY -= 0x40;
                boss->qDiveOffsetY += boss->qDiveVelY;
                if (boss->qDiveOffsetY < 0) {
                    boss->qDiveOffsetY = 0;
                    reachedHome = 1;
                }
            } else {
                boss->qDiveVelY += 0x40;
                boss->qDiveOffsetY += boss->qDiveVelY;
                if (boss->qDiveOffsetY > 0) {
                    boss->qDiveOffsetY = 0;
                    reachedHome = 1;
                }
            }

            if (reachedHome != 0) {
                boss->qDiveVelY = 0;
                boss->subState = 0x14;
                if (boss->attackSide != 0) {
                    Boss7_SetBodyAnim(boss, 1);
                } else {
                    Boss7_SetBodyAnim(boss, 0);
                }
            }
            break;
        case 20:
            if (Boss7Chain_IsSettled(boss->chainTask) != 0) {
                m4aSongNumStart(SFX_BOSS7_SLAM);
                Boss7Chain_ApplyImpulse(boss->chainTask, 1 ^ boss->attackSide, boss->qBaseX + boss->qSwingX, 0x800);
                Boss7Chain_SetReboundCount(boss->chainTask, 3);
                boss->timer = 0x3C;
                boss->subState = 0x1E;
            }
            break;
        case 30:
            if ((Boss7Chain_IsSettled(boss->chainTask) << 0x18) != 0) {
                u32 lives;
                Boss7Chain_SetLaunchMode(boss->chainTask, 0);
                boss->subState = 0;
                Boss7_UpdateSwingSpeed(boss);
                lives = boss->lives;
                if ((lives != 0) && (boss->lives < 5)) {
                    boss->stepTimer = 0x1E;
                    boss->flipCount = 0;
                    gRunningTask->entryFn = Boss7_TaskFlipFrenzy;
                } else {
                    gRunningTask->entryFn = Boss7_TaskPatrol;
                }
            }
            break;
    }
    Boss7_UpdateSprites(boss);
}

void Boss7_TaskFlipFrenzy(void)
{
    s32 unusedValue;
    u32 swingVel;
    u8 unusedByteA;
    u8 unusedByteB;
    u8 unusedByteC;
    Boss7Gravity *boss = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *spr80 = &boss->sprEggman;
    SpriteInstance *sprCockpit = &boss->sprPod;
    SpriteInstance *gemerlAnchor = &boss->sprGemerlHook;
    boss->stateTimer = (u16)(boss->stateTimer + 1);
    boss->stateId = 4;
    Boss7_HurtPlayerOnBody(boss, boss->playerPair[0]);
    Boss7_HurtPlayerOnBody(boss, boss->playerPair[1]);
    if (boss->flipCount == 0) {
        boss->stepTimer = 1;
        boss->flipCount += 1;
        boss->movingLeft = ((u32)LCG_NEXT_U32() >> 8) % 2u;
        if (boss->movingLeft != 0) {
            boss->qSwingVelX = -0x400;
        } else {
            boss->qSwingVelX = +0x400;
        }
        if (boss->lives > 1) {
            swingVel = boss->qSwingVelX;
            boss->qSwingVelX = (u32)((s32)(swingVel + (swingVel >> 0x1F)) >> 1);
        }
    } else {
        Boss7_StepSwing(boss);
        if (--boss->stepTimer == 0) {
            if (1 & boss->flipCount) {
                boss->stepTimer = 0xC;
                if (boss->attackSide != 0) {
                    boss->attackSide = 0;
                    spr80->animId = kBoss7AnimsEggman[2].animId;
                    spr80->variant = kBoss7AnimsEggman[2].variantIndex;
                    spr80->lastAnimId = -1;
                    spr80->lastVariantId = -1;
                    sprCockpit->animId = kBoss7CockpitAnimChoices[2].animId;
                    sprCockpit->variant = (u8)kBoss7CockpitAnimChoices[2].variantIndex;
                    sprCockpit->lastAnimId = -1;
                    sprCockpit->lastVariantId = -1;
                    gemerlAnchor->animId = kBoss7AnimsGemerl[2].animId;
                    gemerlAnchor->variant = kBoss7AnimsGemerl[2].variantIndex;
                    gemerlAnchor->lastAnimId = -1;
                    gemerlAnchor->lastVariantId = -1;
                } else {
                    boss->attackSide = 1;
                    spr80->animId = kBoss7AnimsEggman[3].animId;
                    spr80->variant = kBoss7AnimsEggman[3].variantIndex;
                    spr80->lastAnimId = -1;
                    spr80->lastVariantId = -1;
                    sprCockpit->animId = kBoss7CockpitAnimChoices[3].animId;
                    sprCockpit->variant = kBoss7CockpitAnimChoices[3].variantIndex;
                    sprCockpit->lastAnimId = -1;
                    sprCockpit->lastVariantId = -1;
                    gemerlAnchor->animId = kBoss7AnimsGemerl[3].animId;
                    gemerlAnchor->variant = kBoss7AnimsGemerl[3].variantIndex;
                    gemerlAnchor->lastAnimId = -1;
                    gemerlAnchor->lastVariantId = -1;
                }
            } else {
                boss->stepTimer = 4;
                spr80->animId = kBoss7AnimsEggman[boss->attackSide].animId;
                spr80->variant = kBoss7AnimsEggman[boss->attackSide].variantIndex;
                spr80->lastAnimId = -1;
                spr80->lastVariantId = -1;
                sprCockpit->animId = kBoss7CockpitAnimChoices[boss->attackSide].animId;
                sprCockpit->variant = kBoss7CockpitAnimChoices[boss->attackSide].variantIndex;
                sprCockpit->lastAnimId = -1;
                sprCockpit->lastVariantId = -1;
                gemerlAnchor->animId = kBoss7AnimsGemerl[boss->attackSide].animId;
                gemerlAnchor->variant = kBoss7AnimsGemerl[boss->attackSide].variantIndex;
                gemerlAnchor->lastAnimId = -1;
                gemerlAnchor->lastVariantId = -1;
            }

            if (++boss->flipCount > 0x14U) {
                Boss7_UpdateSwingSpeed(boss);
                gRunningTask->entryFn = Boss7_TaskPatrol;
            }
        }
    }
    Boss7_UpdateSprites(boss);
}

void Boss7_TaskSlamAttack(void)
{
    Boss7Gravity *boss = TASK_PAYLOAD(gRunningTask);
    s32 reachedHome;

    boss->stateTimer = (u16)(boss->stateTimer + 1);
    Boss7_HurtPlayerOnBody(boss, boss->playerPair[0]);
    Boss7_HurtPlayerOnBody(boss, boss->playerPair[1]);

    switch (boss->subState) {
        case 0: {
            boss->stateId = 2;
            if (boss->attackSide != 0) {
                boss->qDiveVelY = +0x600;
            } else {
                boss->qDiveVelY = -0x600;
            }
            Boss7Chain_SetLaunchMode(boss->chainTask, 1);
            m4aSongNumStart(SFX_BOSS7_DAMAGED);
            boss->subState = 0xA;
        } break;

        case 10: {
            reachedHome = 0;
            if (boss->attackSide != 0) {
                boss->qDiveVelY -= 0x40;
                boss->qDiveOffsetY += boss->qDiveVelY;
                if (boss->qDiveOffsetY < 0) {
                    boss->qDiveOffsetY = 0;
                    reachedHome = 1;
                }
            } else {
                boss->qDiveVelY += 0x40;
                boss->qDiveOffsetY += boss->qDiveVelY;
                if (boss->qDiveOffsetY > 0) {
                    boss->qDiveOffsetY = 0;
                    reachedHome = 1;
                }
            }

            if (reachedHome != 0) {
                boss->qDiveVelY = 0U;
                boss->subState = 0x14;
            }
        } break;

        case 20: {
            if (Boss7Chain_IsSettled(boss->chainTask) != 0) {
                m4aSongNumStart(SFX_BOSS7_SLAM);
                Boss7Chain_ApplyImpulse(boss->chainTask, 1 ^ boss->attackSide, boss->qBaseX + boss->qSwingX, 0x800);
                Boss7Chain_SetReboundCount(boss->chainTask, 3);
                boss->subState = 30;
            }
        } break;

        case 30: {
            if (Boss7Chain_IsSettled(boss->chainTask) != 0) {
                boss->subState = 0;
                gRunningTask->entryFn = Boss7_TaskPatrol;
                Boss7Chain_SetLaunchMode(boss->chainTask, 0);
            }
        } break;
    }
    Boss7_UpdateSprites(boss);
}

void Boss7_TaskFlipSide(void)
{
    Boss7Gravity *boss = TASK_PAYLOAD(gRunningTask);
    s32 unusedValue;
    u8 unusedByte;
    SpriteInstance *spr80 = &boss->sprEggman;
    SpriteInstance *sprCockpit = &boss->sprPod;
    SpriteInstance *sprGemerlAnchor = &boss->sprGemerlHook;

    boss->stateTimer += 1;
    boss->stateId = 1;
    Boss7_HurtPlayerOnBody(boss, boss->playerPair[0]);
    Boss7_HurtPlayerOnBody(boss, boss->playerPair[1]);
    if (--boss->stepTimer == 0) {
        gRunningTask->entryFn = Boss7_TaskPatrol;
        spr80->animId = kBoss7AnimsEggman[boss->attackSide].animId;
        spr80->variant = kBoss7AnimsEggman[boss->attackSide].variantIndex;
        spr80->lastAnimId = -1;
        spr80->lastVariantId = -1;
        sprCockpit->animId = kBoss7CockpitAnimChoices[boss->attackSide].animId;
        sprCockpit->variant = kBoss7CockpitAnimChoices[boss->attackSide].variantIndex;
        sprCockpit->lastAnimId = -1;
        sprCockpit->lastVariantId = -1;
        sprGemerlAnchor->animId = kBoss7AnimsGemerl[boss->attackSide].animId;
        sprGemerlAnchor->variant = kBoss7AnimsGemerl[boss->attackSide].variantIndex;
        sprGemerlAnchor->lastAnimId = -1;
        sprGemerlAnchor->lastVariantId = -1;
        if ((u32)((u32)LCG_NEXT_U32() % 10000) < 3000) {
            boss->movingLeft ^= 1;
            boss->qSwingVelX = -boss->qSwingVelX;
        }
    }
    Boss7_UpdateSprites(boss);
}

void Boss7_TaskDefeatStart(void)
{
    Boss7Gravity *boss = TASK_PAYLOAD(gRunningTask);
    PlayerActor *unusedPlayer;
    PlayerActor *player1;
    PlayerActor *player2;
    u16 unusedHalf;
    u8 playerIdx;
    SpriteInstance *spr80 = &boss->sprEggman;
    SpriteInstance *sprCockpit = &boss->sprPod;
    SpriteInstance *sprGemerlAnchor = &boss->sprGemerlHook;

    switch (boss->subState) {
        case 0x0:
            boss->timer = 0xCU;
            boss->subState = 0xA;

            for (playerIdx = 0; playerIdx < 2; playerIdx++) {
                boss->playerPair[playerIdx]->moveState |= MOVE_FLAG_IGNORE_INPUT;
            }

            ScreenShake_Start(0x800U, 0x40U, 0U, -1U, 0x91U);
            if (boss->attackSide != 0) {
                boss->attackSide = 0;
                spr80->animId = kBoss7AnimsEggman[2].animId;
                spr80->variant = kBoss7AnimsEggman[2].variantIndex;
                spr80->lastAnimId = -1;
                spr80->lastVariantId = -1;
                sprCockpit->animId = kBoss7CockpitAnimChoices[2].animId;
                sprCockpit->variant = kBoss7CockpitAnimChoices[2].variantIndex;
                sprCockpit->lastAnimId = -1;
                sprCockpit->lastVariantId = -1;
                sprGemerlAnchor->animId = kBoss7AnimsGemerl[2].animId;
                sprGemerlAnchor->variant = kBoss7AnimsGemerl[2].variantIndex;
                sprGemerlAnchor->lastAnimId = -1;
                sprGemerlAnchor->lastVariantId = -1;
            }
            break;
        case 0xA:
            if (--boss->timer == 0) {
                boss->subState = 0x64;
                if (boss->attackSide != 0) {
                    Boss7_SetBodyAnim(boss, 9);
                } else {
                    Boss7_SetBodyAnim(boss, 6);
                }
            }
            break;
        case 0x64:
            boss->subState = 0;
            boss->stateTimer = 0xB4;
            m4aSongNumStart(SFX_BOSS_EXPLOSION);
            gRunningTask->entryFn = Boss7_TaskDefeatFall;
            break;
    }
    player1 = boss->playerPair[0];
    player1->moveState |= MOVE_FLAG_IGNORE_INPUT;
    player2 = boss->playerPair[1];
    player2->moveState |= MOVE_FLAG_IGNORE_INPUT;
    Boss7_UpdateSprites(boss);
}

void Boss7_TaskDefeatFall(void)
{
    Boss7Gravity *boss = TASK_PAYLOAD(gRunningTask);
    s16 centerX;
    s16 centerY;
    s16 particleX;
    s16 particleY;
    u16 angle;
    u8 i;

    switch (boss->subState) {
        case 0:
            boss->qDiveVelY = -Q(6);
            boss->timer = 0;
            boss->subState = 0xA;
            break;

        case 10:
            boss->qDiveVelY += 0x40;
            boss->qFallOffsetY += boss->qDiveVelY;
            boss->timer += 1;
            centerX = I(boss->qBaseX + boss->qSwingX);
            centerY = I(boss->qBaseY + boss->qFallOffsetY);

            for (i = 0; i < ARRAY_COUNT(boss->particleAngles); i++) {
                s32 sinVal, cosVal;

                boss->particleAngles[i] = (boss->particleAngles[i] + (((i & 1)) ? -0x40 : +0x40)) % 1024u;
                angle = boss->particleAngles[i];

                sinVal = ((SIN(angle) * 5) >> 12);
                cosVal = ((COS(angle) * 5) >> 12);
                particleX = centerX + cosVal;
                particleY = centerY + sinVal;
                if (1 & boss->timer) {
                    if (i & 1) {
                        BossParticle_Create(7U, particleX, particleY, 0x200, angle, 0x14U, 0, boss->vramParticles);
                    }
                } else {
                    if (!(i & 1)) {
                        BossParticle_Create(7U, particleX, particleY, 0x200, angle, 0x14U, 0, boss->vramParticles);
                    }
                }
            }

            if (!(0x3F & boss->timer)) {
                m4aSongNumStart(SFX_BOSS_EXPLOSION);
            }
            if (I(boss->qFallOffsetY) > 0x12C) {
                boss->subState = 0xC8;
            }
            break;

        case 200:
            boss->subState = 0;
            boss->timer = 0U;
            boss->stateTimer = 0x78;
            m4aSongNumStart(SFX_BOSS_EXPLOSION);
            gRunningTask->entryFn = Boss7_TaskDefeatFlicker;
            break;
    }
    Boss7_UpdateSprites(boss);
}

void Boss7_TaskDefeatFlicker(void)
{
    Boss7Gravity *boss = TASK_PAYLOAD(gRunningTask);
    Boss7LinkChain *strc100 = TASK_PAYLOAD(boss->chainTask);

    if (boss->stateTimer & 2) {
        gDisplayControl &= ~DISPCNT_BG0_ON;
    } else {
        gDisplayControl |= DISPCNT_BG0_ON;
    }

    if (--boss->stateTimer == 0) {
        gDisplayControl &= ~DISPCNT_BG0_ON;
        gCameraState.limitBottom = 980;
        strc100->dismissRequested = 1;
        boss->defeatComplete = 1;
        boss->stateTimer = 0;
        gRunningTask->entryFn = Boss7_TaskDefeatRelease;
    }
}

void Boss7_TaskDefeatRelease(void)
{
    s32 triggerLine[4];
    Boss7Gravity *boss = TASK_PAYLOAD(gRunningTask);
    PlayerActor *player = boss->playerPair[0];

    switch (boss->stateTimer) {
        case 0: {
            triggerLine[0] = I(boss->qBaseX + boss->qSwingX);
            triggerLine[1] = 0x3AE;
            triggerLine[2] = I(boss->qBaseX + boss->qSwingX);
            triggerLine[3] = 0x3B6;
            EggmanEscape_Create(triggerLine, &BossCommon_ReleasePlayers);
            boss->stateTimer = 1;
        } break;

        case 1:
            if (!(player->moveState & MOVE_FLAG_IGNORE_INPUT)) {
                *boss->bossPhase = 0;
                boss->stateTimer = 100;
                break;
            }
            break;
    }
}

void Boss7_UpdateSprites(Boss7Gravity *boss)
{
    s32 linkIndexRaw;
    s16 chainY;
    s8 linkIndexSigned;
    s8 linkIndex;
    Boss7LinkChain *strc100 = TASK_PAYLOAD(boss->chainTask);
    SpriteInstance *s = &boss->sprPod;
    s16 worldX = I(boss->qBaseX + boss->qSwingX);
    s32 relX = worldX - 0x360;
    if (relX < 0) {
        relX = worldX - 849;
    }
    linkIndexRaw = relX >> 4;
    linkIndex = (u8)linkIndexRaw;
    linkIndexSigned = (s8)linkIndexRaw;
    if (linkIndexSigned < 0) {
        linkIndex = 0;
    } else if (linkIndexSigned > 0x14) {
        linkIndex = 0x14;
    }
    chainY = I(strc100->qOrigin.y + strc100->qLinkOffsetY[linkIndex]);
    s->x = worldX - gCameraState.x;
    s->y = ((chainY + I(boss->qDiveOffsetY)) - gCameraState.y) + I(boss->qFallOffsetY);
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
    boss->qBaseY = Q(chainY + I(boss->qDiveOffsetY));

    s = &boss->sprEggman;
    s->x = worldX - gCameraState.x;
    s->y = ((chainY + I(boss->qDiveOffsetY)) - gCameraState.y) + I(boss->qFallOffsetY);
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    s = &boss->sprGemerlHook;
    s->x = worldX - gCameraState.x;
    s->y = (chainY - gCameraState.y) + I(boss->qFallOffsetY);
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void Boss7_CheckPlayerHits(Boss7Gravity *boss)
{
    PlayerActor *p;
    u8 i;
    SpriteInstance *sprGemerlAnchor = &boss->sprGemerlHook;
    u8 hitLanded = 0;
    if (boss->lives == 0) {
        return;
    }
    if (!(boss->playerPair[gStageData.playerIndex]->moveState & MOVE_FLAG_DEAD)) {
        PlayerActor *players;
        s32 x0 = sprGemerlAnchor->x;
        s32 x = Q(gCameraState.x + x0);
        s32 y0 = sprGemerlAnchor->y;
        s32 y = Q(gCameraState.y + y0);
        Player_OfferEnemyTarget(x, y);
        players = gPlayers;
        p = &players[gStageData.playerIndex];
        // NOTE(Jace): The cast is necessary to match... but it's a 4-bit unsigned value!?
        if ((((s8)p->identityBits.character == CHARACTER_CREAM) || (gPlayers[p->identityBits.partnerIndex].identityBits.character == CHARACTER_CREAM))
            && (BossCommon_IsCheeseColliding(sprGemerlAnchor) == 1)) {
            hitLanded = 1;
        }

        for (i = 0; i < ARRAY_COUNT(boss->playerPair); i++) {
            PlayerActor *p = boss->playerPair[i];
            if ((EntitiesManager_IsPlayerOutOfLocalPlay(p) == 0) && (sprGemerlAnchor->hitboxSlots[0].index != -1)) {
                if (Player_AttackHitboxOverlapsSprite(sprGemerlAnchor, (s32)(boss->qBaseX + boss->qSwingX) >> 8, (s32)boss->qBaseY >> 8, 0, p) == 1) {
                    hitLanded = 1;
                    Player_ReboundFromEnemyHit(p);
                } else {
                    Player_HurtOnSpriteHitbox(sprGemerlAnchor, (s32)(boss->qBaseX + boss->qSwingX) >> 8, (s32)boss->qBaseY >> 8, 0, p);
                }
            }
        }

        if (hitLanded == 1) {
            boss->hitFlag = 1;
        }
    }
}

void Boss7Tube_Create(Boss7Gravity *boss)
{
    Boss7PlayerPush *strc4C = TASK_PAYLOAD(Tasks_Spawn(Boss7Tube_TaskPlayerEntry, sizeof(Boss7PlayerPush), 0x2200U, 0U, NULL));
    u8 i;

    strc4C->boss = boss;
    for (i = 0; i < 2; i++) {
        strc4C->playerState[i] = 0;
        strc4C->playerPair[i] = boss->playerPair[i];
        strc4C->pushTimer[i] = 1;
    }

    for (i = 0; i < ARRAY_COUNT(strc4C->spritePos); i++) {
        strc4C->spritePos[i].x = kBoss7TubePositions[i][0];
        strc4C->spritePos[i].y = kBoss7TubePositions[i][1];
    }

    {
        SpriteInstance *s = &strc4C->s;
        s->tiles = boss->vramTunnel;
        s->animId = ANIMATION_BOSS_7_TUNNEL;
        s->variant = 0;
        s->oamOrderBits = 0x200;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }
}

void Boss7Tube_TaskPlayerEntry(void)
{
    Boss7PlayerPush *strc4C = TASK_PAYLOAD(gRunningTask);
    Boss7LinkChain *strc100 = TASK_PAYLOAD(strc4C->boss->chainTask);
    SpriteInstance *s = &strc4C->s;
    u8 pid, i;
    PlayerActor *player;
    PlayerActor *partner;
    s32 unusedValue;
    s32 qDx;
    bool32 enteredTube;

    for (pid = 0; pid < ARRAY_COUNT(strc4C->playerPair); pid++) {
        player = strc4C->playerPair[pid];
        partner = &gPlayers[player->identityBits.partnerIndex];

        if (EntitiesManager_IsPlayerOutOfLocalPlay(player) == 0) {
            switch (strc4C->playerState[pid]) {
                case 0: {
                    if (!(MOVE_FLAG_IGNORE_INPUT & player->moveState)) {
                        if (I(player->qWorldY) >= 440) {
                            if (I(player->qWorldX) < 1032) {
                                if (I(player->qWorldY) < 584) {
                                    i = 0;
                                } else {
                                    i = 1;
                                }
                            } else {
                                if (I(player->qWorldY) < 584) {
                                    i = 2;
                                } else {
                                    i = 3;
                                }
                            }
                            enteredTube = 0;
                            switch (i) {
                                case 0: {
                                    if ((I(player->qWorldX) <= 864) && (I(player->qWorldY) < 584)) {
                                        player->qWorldX = Q(864);
                                        player->moveState |= MOVE_FLAG_GRAVITY_FLIPPED;
                                        player->moveState &= ~MOVE_FLAG_FACING_LEFT;
                                        enteredTube = 1;
                                    }
                                } break;

                                case 1: {
                                    if ((I(player->qWorldX) <= 864) && (I(player->qWorldY) > 584)) {
                                        player->qWorldX = Q(864);
                                        player->moveState &= ~MOVE_FLAG_GRAVITY_FLIPPED;
                                        player->moveState &= ~MOVE_FLAG_FACING_LEFT;
                                        enteredTube = 1;
                                    }
                                } break;

                                case 2: {
                                    if ((I(player->qWorldX) >= 1199) && (I(player->qWorldY) < 584)) {
                                        player->qWorldX = Q(1199);
                                        player->moveState |= MOVE_FLAG_GRAVITY_FLIPPED;
                                        player->moveState |= MOVE_FLAG_FACING_LEFT;
                                        enteredTube = 1;
                                    }
                                } break;

                                case 3: {
                                    if ((I(player->qWorldX) >= 1199) && (I(player->qWorldY) > 584)) {
                                        player->qWorldX = Q(1199);
                                        player->moveState &= ~MOVE_FLAG_GRAVITY_FLIPPED;
                                        player->moveState |= MOVE_FLAG_FACING_LEFT;
                                        enteredTube = 1;
                                    }
                                } break;
                            }

                            if (enteredTube != 0) {
                                strc4C->playerState[pid] = 0xA;
                                strc4C->pushTimer[pid] = 4;
                                player->qSpeedAirY = 0;
                                qDx = Q(584) - player->qWorldY;
                                if (ABS(qDx) >= Q(32)) {
                                    if (qDx < 0) {
                                        qDx = -Q(32);
                                    } else {
                                        qDx = +Q(32);
                                    }
                                }
                                player->qWorldY = qDx + Q(584);
                                player->moveState |= MOVE_FLAG_IGNORE_INPUT;

                                if (i < 2) {
                                    strc100->standingLink = 20;
                                    player->qSpeedAirX = +Q(2);
                                    player->qSpeedGround = +Q(2);
                                    player->qWorldX = Q(player->spriteOffsetX + 864);
                                } else {
                                    strc100->standingLink = 0;
                                    player->qSpeedAirX = -Q(2);
                                    player->qSpeedGround = -Q(2);
                                    player->qWorldX = Q(1199 - player->spriteOffsetX);
                                }

                                if (player->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
                                    PlayerTag_AbortCharge(player);
                                    player->identityBits.launchedIntoAir = 0;
                                    Player_EnterWalk(player);
                                    partner->qSpeedAirX = player->qSpeedAirX;
                                    partner->qSpeedAirY = player->qSpeedAirY;
                                    partner->qSpeedGround = player->qSpeedGround;
                                    partner->qWorldX = player->qWorldX;
                                    partner->qWorldY = player->qWorldY;
                                    partner->moveState &= ~MOVE_FLAG_GRAVITY_FLIPPED;
                                    partner->moveState |= (player->moveState & MOVE_FLAG_GRAVITY_FLIPPED);
                                    Player_EnterWalk(partner);
                                }
                                if (player->identityBits.animIndex == 514 || player->identityBits.animIndex == 515) {
                                    player->moveScratch.scratchBytes[0] = 0x80 - player->moveScratch.scratchBytes[0];
                                    player->qSpeedAirX *= -1;
                                    Player_EnterWalk(player);
                                }
                            }
                        }
                    }
                } break;

                case 10: {
                    strc4C->pushTimer[pid] -= 1;
                    if (strc4C->pushTimer[pid] == 0) {
                        strc4C->playerState[pid] = 0;
                        if (strc4C->boss->lives != 0) {
                            player->moveState &= ~MOVE_FLAG_IGNORE_INPUT;
                        } else if (strc4C->boss->defeatComplete != 0) {
                            player->moveState &= ~MOVE_FLAG_GRAVITY_FLIPPED;
                            player->moveState &= ~MOVE_FLAG_IGNORE_INPUT;
                        }
                    }
                } break;
            }

            strc4C->boss->playerTubeState[pid] = strc4C->playerState[pid];
        }
    }
    player = strc4C->playerPair[0];

    if ((I(player->qWorldY) > 900) && !(player->moveState & MOVE_FLAG_DEAD)) {
        Tasks_Kill(gRunningTask);
    }
    for (i = 0; i < ARRAY_COUNT(strc4C->spritePos); i++) {
        s->x = strc4C->spritePos[i].x - gCameraState.x;
        s->y = strc4C->spritePos[i].y - gCameraState.y;
        SpriteDraw_Emit(s);
    }
}

void Boss7_HandleSyncCommand(u8 *param0, s16 param1)
{
    Boss7Gravity *boss = TASK_PAYLOAD(gStageData.bossTask);
    u16 commandId = param0[2] & 0x7F;
    u16 val = (param0[3] | (param0[4] << 8));

    switch (commandId) {
        case 1:
            boss->lives = 0;
            if (boss->defeatStarted == 0) {
                boss->qSwingX = (s32)Q(val);
                boss->subState = 0;
                boss->timer = 1;
                boss->defeatStarted = 1U;
                gStageData.bossTask->entryFn = Boss7_TaskDefeatStart;
            }
            break;
        case 3:
        case 4: {
            if (boss->stateId == 0) {
                boss->hitFlag = 1;
            }
        } break;
    }
}

TaskNode *Boss7Chain_Create(Boss7Gravity *boss)
{
    TaskNode *t = Tasks_Spawn(Boss7Chain_TaskUpdate, sizeof(Boss7LinkChain), 0x2200U, 0U, Boss7Chain_OnDestroy);
    Boss7LinkChain *strc100 = TASK_PAYLOAD(t);
    SpriteInstance *sprCC;
    s32 qX, qY;
#ifndef NON_MATCHING
    register PointS32 *pos asm("r2");
#else
    PointS32 *pos;
#endif
    u8 i;

    strc100->owner = boss;
    pos = &strc100->qOrigin;
    qX = boss->qBaseX;
    qY = boss->qBaseY;
    pos->x = qX;
    pos->y = qY;
    strc100->boss = NULL;

    for (i = 0; i < ARRAY_COUNT(strc100->qLinkOffsetY); i++) {
        strc100->qLinkOffsetY[i] = 0;
        strc100->qLinkVelY[i] = 0;
    }

    strc100->playerPair[0] = boss->playerPair[0];
    strc100->playerPair[1] = boss->playerPair[1];
    strc100->reservedAC = 0;
    strc100->reservedB0 = 0;
    strc100->hazardsEnabled = 0;
    strc100->dismissRequested = 0;
    strc100->blinkPhase = 0;
    strc100->standingLink = -1;
    strc100->pressedLink = 0;
    strc100->launchMode = 0;
    strc100->launchLink = 0;
    strc100->qAccelY = 0;
    strc100->reboundsLeft = 0;
    strc100->qLinkDeltaY = 0;

    sprCC = &strc100->sprLink;
    sprCC->tiles = VramHeap_Acquire(ANIM_TILE_BUDGET(ANIMATION_BOSS_7_RAIL_CHAIN));
    sprCC->animId = ANIMATION_BOSS_7_RAIL_CHAIN;
    sprCC->variant = 0;
    sprCC->oamOrderBits = SPRITE_OAM_ORDER_BITS(23);
    sprCC->scriptPos = 0;
    sprCC->qFrameTimer = 0;
    sprCC->lastVariantId = -1;
    sprCC->playbackRate = 0x10;
    sprCC->paletteSlot = 0;
    sprCC->hitboxSlots[0].index = -1;
    sprCC->frameFlags = 0x1000;
    SpriteAnim_Step(sprCC);

    return t;
}

void Boss7Chain_TaskUpdate(void)
{
    Boss7LinkChain *strc100 = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *chainSprite;
    PlayerActor *partnerRef;
    PlayerActor *player;
    PlayerActor *partner;
    PlayerActor *releasedPlayer;
    PlayerActor *checkedPlayer;
    s32 unusedValue;
    s32 worldX;
    s32 clampedX;
    s32 outOfRange;
    u8 i;
    u8 unusedIndex;
    u8 playerIdx;

    chainSprite = &strc100->sprLink;
    strc100->blinkPhase = (strc100->blinkPhase + 1) & 3;
    if ((strc100->owner->lives != 0) && (strc100->hazardsEnabled != 0)) {
        for (playerIdx = 0; playerIdx < 2; playerIdx++) {
            checkedPlayer = strc100->playerPair[playerIdx];
            if (EntitiesManager_IsPlayerOutOfLocalPlay(checkedPlayer) == 0) {
                outOfRange = 0;
                if ((I(checkedPlayer->qWorldY) > 0x2C8)) {
                    outOfRange = 1;
                } else if (I(checkedPlayer->qWorldY) < 0x1C8) {
                    outOfRange = 1;
                }
                if (((s32)checkedPlayer->hurtGraceFrames > 0) || ((s32)checkedPlayer->starPowerFrames > 0)) {
                    outOfRange = 0;
                }
                if (outOfRange != 0) {
                    player = strc100->playerPair[0];
                    if (player->moveState & (MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_TAG_ACTION_CHARGING)) {
                        PlayerTag_AbortCharge(player);
                        strc100->playerPair[0]->identityBits.launchedIntoAir = 0;
                    }
                    partner = strc100->playerPair[1];
                    if (partner->moveState & (MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_TAG_ACTION_CHARGING)) {
                        PlayerTag_AbortCharge(partner);
                        partnerRef = strc100->playerPair[1];
                        partnerRef->identityBits.launchedIntoAir = 0;
                        Player_EnterIdle(strc100->playerPair[1]);
                    }
                    Player_InflictDamage(checkedPlayer);
                }
            }
        }
    }
    if (strc100->dismissRequested != 0) {
        for (i = 0; i < 2; i++) {
            releasedPlayer = strc100->playerPair[i];
            releasedPlayer->moveState &= ((u32)~MOVE_FLAG_GRAVITY_FLIPPED);
            PlayerCollision_DetachFromSprite(chainSprite, releasedPlayer);
            PlayerTag_AbortCharge(releasedPlayer);
            PlayerState_AssignHandler(releasedPlayer, Player_EnterCurledBounce);
            releasedPlayer->identityBits.launchedIntoAir = 0;
            releasedPlayer->moveState &= ((u32)~MOVE_FLAG_DEAD);
            worldX = releasedPlayer->qWorldX;
            if (worldX > 0x369FF) {
                clampedX = worldX;
                if (clampedX > 0x4A500) {
                    clampedX = 0x4A500;
                }
            } else {
                clampedX = 0x36A00;
            }
            releasedPlayer->qWorldX = clampedX;
            releasedPlayer->qSpeedAirX = 0;
        }

        m4aSongNumStart(SFX_BOSS7_CHAIN);
        Tasks_Kill(gRunningTask);
        return;
    } else {
        Boss7Chain_StepPhysics(strc100);
        Boss7Chain_HandlePlayer(strc100, gStageData.playerIndex);
        if (ACTIVE_PLAY_MODE != GAME_MODE_MP_STORY_COOP) {
            checkedPlayer = &gPlayers[gStageData.playerIndex];
            Boss7Chain_HandlePlayer(strc100, checkedPlayer->identityBits.partnerIndex);
        }
        strc100->qLinkOffsetY[0] = 0;
        strc100->qLinkOffsetY[0x14] = 0;
        if (!(2 & strc100->blinkPhase) || (strc100->owner->lives != 0)) {
            SpriteInstance *s = &strc100->sprLink;
            s16 screenX = (((s32)strc100->qOrigin.x >> 8) - gCameraState.x) - 160;
            for (i = 0; i < ARRAY_COUNT(strc100->qLinkOffsetY); i++, screenX += 16) {
                s->x = screenX;
                s->y = I(strc100->qOrigin.y + strc100->qLinkOffsetY[i]) - gCameraState.y;
                SpriteDraw_Emit(s);
            }
        }
    }
}

// (99.21%) https://decomp.me/scratch/CqvJ2
void Boss7Chain_StepPhysics(Boss7LinkChain *strc100)
{
#ifndef NON_MATCHING // TODO: Fake-match
    s32 _d0 = 0, _d1 = 0;
#endif
    s32 pressedLink;
    s32 halfHeight;
    s32 falloff;
    s32 qAccumHeight;
    s32 absHalfHeight;
    u16 angleStep;
    u16 angle;
    u8 linkIdx;
    u8 loopFlag;

#ifndef NON_MATCHING // TODO: Fake-match
    asm(""); asm("");
#endif
    for (linkIdx = 0; linkIdx < 21; linkIdx++) {
        if (strc100->qLinkVelY[linkIdx] != 0) {
            pressedLink = linkIdx;
            break;
        }
    }

    if ((u8)(linkIdx - 1) > 18) {
        for (loopFlag = 0; loopFlag < 21; loopFlag++) {
            strc100->qLinkOffsetY[loopFlag] = 0;
        }
        return;
    }

    strc100->qLinkDeltaY = strc100->qLinkOffsetY[pressedLink];
    if (strc100->pressedLink != 0) {
        loopFlag = 1;
        qAccumHeight = 0;
        while (loopFlag != 0) {
#ifndef NON_MATCHING // TODO: Fake-match
            asm("" :: "r"(loopFlag));
            asm("" :: "r"(loopFlag));
#endif
            if (strc100->qAccelY < 0) {
                if (qAccumHeight < strc100->qLinkOffsetY[strc100->pressedLink]) {
                    strc100->qLinkVelY[strc100->pressedLink] += strc100->qAccelY;
                    qAccumHeight += strc100->qLinkVelY[strc100->pressedLink];
                } else {
                    break;
                }
            } else {
                if (qAccumHeight > strc100->qLinkOffsetY[strc100->pressedLink]) {
                    strc100->qLinkVelY[strc100->pressedLink] += strc100->qAccelY;
                    qAccumHeight += strc100->qLinkVelY[strc100->pressedLink];
                } else {
                    break;
                }
            }
        }
        strc100->pressedLink = 0;
    }

    strc100->qLinkVelY[pressedLink] += strc100->qAccelY;
    strc100->qLinkOffsetY[pressedLink] += strc100->qLinkVelY[pressedLink];
    if (strc100->launchLink != 0) {
        if (strc100->qAccelY < 0) {
            if (strc100->qLinkVelY[strc100->launchLink] < 0) {
                strc100->launchLink = 0;
            }
        } else if (strc100->qLinkVelY[strc100->launchLink] > 0) {
            strc100->launchLink = 0;
        }
    }

    if (strc100->reboundsLeft != 0) {
        if (strc100->qLinkDeltaY < 0) {
            if (strc100->qLinkOffsetY[pressedLink] >= 0) {
                strc100->qLinkVelY[pressedLink] = (s32)(strc100->qLinkVelY[pressedLink] + ((u32)strc100->qLinkVelY[pressedLink] >> 0x1F)) >> 1;
                strc100->qAccelY = -strc100->qAccelY;
                strc100->reboundsLeft -= 1;
            }
        } else if ((strc100->qLinkDeltaY != 0) && (strc100->qLinkOffsetY[pressedLink] < 0)) {
            strc100->qLinkVelY[pressedLink] = (s32)(strc100->qLinkVelY[pressedLink] + ((u32)strc100->qLinkVelY[pressedLink] >> 0x1F)) >> 1;
            strc100->qAccelY = -strc100->qAccelY;
            strc100->reboundsLeft -= 1;
        }
    } else {
        if (strc100->qLinkDeltaY < 0) {
            if (strc100->qLinkOffsetY[pressedLink] >= 0) {
                strc100->qLinkVelY[pressedLink] = 0;
                strc100->qLinkOffsetY[pressedLink] = 0;
            }
        } else if (strc100->qLinkDeltaY != 0) {
            if (strc100->qLinkOffsetY[pressedLink] < 0) {
                strc100->qLinkVelY[pressedLink] = 0;
                strc100->qLinkOffsetY[pressedLink] = 0;
            }
        }
    }

    strc100->qLinkDeltaY -= strc100->qLinkOffsetY[pressedLink];
    if (strc100->qAccelY < 0) {
#ifndef NON_MATCHING
        register s32 pressedLinkCopy asm("r3") = pressedLink;
#else
        s32 pressedLinkCopy = pressedLink;
#endif
        angleStep = 0x200 / pressedLinkCopy;
        halfHeight = (s32)(strc100->qLinkOffsetY[pressedLink] + ((u32)strc100->qLinkOffsetY[pressedLink] >> 0x1F)) >> 1;
        absHalfHeight = ABS(halfHeight);
        linkIdx = (u8)(pressedLink - 1);
        angle = angleStep;
        while (linkIdx != 0) {
            falloff = (absHalfHeight * COS(angle)) / 0x4000;
            strc100->qLinkOffsetY[linkIdx] = halfHeight + falloff;
            linkIdx -= 1;
            angle += angleStep;
        }
        angleStep = (u8)(0x14 - pressedLink);
        angleStep = (u16)(0x200 / angleStep);
        linkIdx = (u8)(pressedLink + 1);
        angle = angleStep;
        while (linkIdx < 0x14) {
            falloff = ((absHalfHeight * COS(angle)) / 0x4000);
            strc100->qLinkOffsetY[linkIdx] = halfHeight + falloff;
            linkIdx += 1;
            angle += angleStep;
        }
    } else {
#ifndef NON_MATCHING
        register s32 pressedLinkCopy asm("r3") = pressedLink;
#else
        s32 pressedLinkCopy = pressedLink;
#endif
        angleStep = 0x200 / pressedLinkCopy;
        halfHeight = (s32)(strc100->qLinkOffsetY[pressedLink] + ((u32)strc100->qLinkOffsetY[pressedLink] >> 0x1F)) >> 1;
        absHalfHeight = ABS(halfHeight);
        linkIdx = (u8)(pressedLink - 1);
        angle = (TRIG_STEPS_PER_TURN / 2) - angleStep;
        while (linkIdx != 0) {
            falloff = (COS(angle) * absHalfHeight) / 0x4000;
            strc100->qLinkOffsetY[linkIdx] = halfHeight + falloff;
            linkIdx--;
            angle -= angleStep;
        }
        angleStep = (u8)(0x14 - pressedLink);
        angleStep = (u16)(0x200 / angleStep);
        linkIdx = (u8)(pressedLink + 1);
        angle = ((TRIG_STEPS_PER_TURN / 2) - angleStep);
        while (linkIdx < 0x14) {
            falloff = (COS(angle) * absHalfHeight) / 0x4000;
            strc100->qLinkOffsetY[linkIdx] = halfHeight + (falloff);
            linkIdx += 1;
            angle -= angleStep;
        }
    }
}


u8 Boss7Chain_IsSettled(TaskNode *task_EggGravity100)
{
    s32 *unusedPtrA;
    s32 *unusedPtrB;
    s32 unusedValueA;
    s32 unusedOffset;
    s32 unusedValueB;
    s32 unusedValueC;
    s32 unusedValueD;
    s32 unusedValueE;
    s32 maxAbsOffset;
    u8 linkIdx;
    u8 scanIdx;
    u8 zeroOffsetCount;
    u8 maxIdx;
    u8 zeroVelCount;
    u8 settled;
    Boss7LinkChain *strc100;

    settled = 0;
    strc100 = TASK_PAYLOAD(task_EggGravity100);
    linkIdx = 0;
    zeroOffsetCount = 0;
    zeroVelCount = 0;

    do {
        unusedValueB = linkIdx * 4;
        if (strc100->qLinkOffsetY[linkIdx] == 0) {
            zeroOffsetCount += 1;
        }
        if (strc100->qLinkVelY[linkIdx] == 0) {
            zeroVelCount += 1;
        }
        linkIdx += 1;
    } while ((u32)linkIdx <= 0x14U);
    if (zeroOffsetCount == 0x15) {
        strc100->launchLink = 0;
        settled = 1;
    } else if (zeroVelCount == 0x15) {
        maxAbsOffset = 0;
        scanIdx = 0;
        maxIdx = 0;
        do {
            if (ABS(strc100->qLinkOffsetY[scanIdx]) > maxAbsOffset) {
                maxAbsOffset = ABS(strc100->qLinkOffsetY[scanIdx]);
                maxIdx = scanIdx;
            }
            scanIdx += 1;
        } while ((u32)scanIdx <= 0x14U);
        unusedOffset = maxIdx * 4;
        if (strc100->qLinkOffsetY[maxIdx] < 0) {
            strc100->qLinkVelY[maxIdx] = +0x20;
        } else {
            strc100->qLinkVelY[maxIdx] = -0x20;
        }
    }
    return settled;
}

void Boss7Chain_ApplyImpulse(TaskNode *task_EggGravity100, u8 pushDown, s32 qWorldX, s32 qImpulse)
{
    s32 unusedValueA;
    s32 worldX;
    s32 relX;
    s8 linkSigned;
    s8 unusedSigned;
    s8 i;
    u8 unusedByte;
    s8 linkIdx;
    Boss7LinkChain *strc100 = TASK_PAYLOAD(task_EggGravity100);

    worldX = qWorldX >> 8;
    relX = worldX - 864;
    if (relX < 0) {
        relX = worldX - 849;
    }
    relX >>= 4;
    linkIdx = relX;
    linkSigned = relX;
    if (linkSigned < 0) {
        linkIdx = 0;
    } else if (linkSigned > 0x14) {
        linkIdx = 0x14;
    }

    for (i = 0; i < 21; i++) {
        if (i != linkIdx) {
            strc100->qLinkVelY[i] = 0;
        }
    }

    if (pushDown != 0) {
        strc100->qLinkVelY[linkIdx] = +qImpulse + 1;
        strc100->qAccelY = -0x80;
    } else {
        strc100->qLinkVelY[linkIdx] = -qImpulse + 1;
        strc100->qAccelY = +0x80;
    }

    strc100->launchLink = linkIdx;
}

#ifndef NON_MATCHING // TODO: Fake-match
void Boss7Chain_HandlePlayer(Boss7LinkChain *strc100, u8 pid)
{
    s32 playerIdx;
    s32 linkIdx;
    s32 fastFall;
    s32 standingOnChain;
    s32 linkWorldY;
    PlayerActor *player;
    SpriteInstance *chainSprite;
    u32 collideTopFlag;
    s32 absSpeedY;
    s32 linkRaw;
    s32 playerX;
    s32 linkWorldX;
    s32 relPlayerX;
    s32 absLinkVel;
    s32 reversedAccel;
    s32 absLinkOffset;
    s8 linkSigned;
    s8 linkIdxSigned;
    s8 launchLinkSigned;
    s8 standingLinkSigned;
    register s32 linkIdxReg asm("r5");
    s8 clearIdxA;
    s8 clearIdxB;
    u32 isIntangible;
    u32 collideResult;
    u32 moveStateA;
    u32 moveStateB;
    u32 onLaunchSide;
    s8 *standingLinkPtr;
    u32 newStandingLink;

    playerIdx = pid;
    chainSprite = &strc100->sprLink;
    asm("" :: "g"(chainSprite));
    asm("" :: "g"(chainSprite));
    player = strc100->playerPair[playerIdx];
    fastFall = 0;
    standingOnChain = 0;
    linkWorldX = I(strc100->qOrigin.x) - 0xA0;
    playerX = I(player->qWorldX);
    {
        register s32 c1 asm("r3") = 0xFFFFFCA0;
        asm("" : "+r"(c1));
        relPlayerX = playerX + c1;
        if (relPlayerX < 0) {
            register s32 c2 asm("r2") = 0xFFFFFCAF;
            asm("" : "+r"(c2));
            relPlayerX = playerX + c2;
        }
    }
    linkRaw = relPlayerX >> 4;
    linkIdx = (u8)linkRaw;
    linkSigned = (s8)linkRaw;
    if ((s32)linkSigned < 0) {
        linkIdx = 0;
    } else if ((s32)linkSigned > 0x14) {
        linkIdx = 0x14;
    }
    linkIdxReg = (s8)linkIdx;
    linkWorldX += linkIdxReg * 0x10;
    linkWorldY = (s32)(strc100->qOrigin.y + strc100->qLinkOffsetY[linkIdxReg]) >> 8;
    moveStateA = player->moveState;
    {
        register u32 has20 asm("r0") = MOVE_FLAG_ON_ENTITY & moveStateA;
        asm volatile ("" : "+r"(has20));
            if (has20 && (player->touchedSprite == chainSprite) && (strc100->standingLink == linkIdxReg)) {
        {
            register s32 adjustedY asm("r0");
            if (moveStateA & MOVE_FLAG_GRAVITY_FLIPPED) {
                register s32 qy asm("r0") = player->qWorldY;
                register s32 m400 asm("r3");
                asm volatile ("" : "+r"(qy));
                m400 = 0xFFFFFC00;
                asm volatile ("" : "+r"(m400));
                adjustedY = qy + m400;
            } else {
                register s32 qy asm("r0") = player->qWorldY;
                register s32 p400 asm("r1");
                asm volatile ("" : "+r"(qy));
                p400 = 0x400;
                asm volatile ("" : "+r"(p400));
                adjustedY = qy + p400;
            }
            player->qWorldY = adjustedY - strc100->qLinkDeltaY;
        }
    }
    }
    asm("" :: "g"(strc100->qLinkOffsetY));
    {
        register s32 off26 asm("r2") = 0x1A;
        asm volatile ("ldrsh %0, [%1, %2]" : "=l"(absSpeedY) : "l"(player), "l"(off26));
    }
    if (absSpeedY < 0) {
        absSpeedY = 0 - absSpeedY;
    }
    if (absSpeedY > 0x300) {
        register s32 one asm("r3") = 1;
        asm("" : "+r"(one));
        fastFall = one;
    }
    isIntangible = EntitiesManager_IsPlayerIntangible(player);
    if (isIntangible == 0) {
        collideResult = Player_CollideSolidSprite(chainSprite, linkWorldX, linkWorldY, player, (u8)isIntangible);
        collideTopFlag = collideResult & 0x10000;
        if (collideTopFlag != 0) {
            if (player->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                player->qWorldY += Q((s8)collideResult);
            } else {
                player->qWorldY += Q((s8)collideResult);
            }
        } else if (0x20000 & collideResult) {
            {
                register s32 qy asm("r1") = player->qWorldY;
                register s32 neg256 asm("r7");
                asm volatile ("" : "+r"(qy));
                neg256 = (s32)0xFFFFFF00;
                asm volatile ("" : "+r"(neg256));
                player->qWorldY = (qy + neg256) - Q((s8)collideResult);
            }
            player->qSpeedAirY = collideTopFlag;
        }
    }
    {
        register u8 *gd asm("r0") = (u8 *)&gStageData;
        register s32 p4 asm("r1") = playerIdx;
        asm volatile ("" : "+r"(gd));
        asm volatile ("" : "+r"(p4));
        if (p4 != gd[6]) {
            return;
        }
    }
    if (strc100->launchMode != 0) {
        if ((s8)strc100->launchLink != 0) {
            onLaunchSide = 0;
            moveStateB = player->moveState;
            if ((MOVE_FLAG_ON_ENTITY & moveStateB) && (player->touchedSprite == chainSprite)) {
                if (strc100->owner->attackSide == 0) {
                    onLaunchSide = (u32)(0 - (moveStateB & MOVE_FLAG_GRAVITY_FLIPPED)) >> 0x1F;
                } else if (!(moveStateB & MOVE_FLAG_GRAVITY_FLIPPED)) {
                    onLaunchSide = 1;
                }
                launchLinkSigned = (s8)strc100->launchLink;
                linkIdxSigned = (s8)linkIdx;
                if (((s32)(launchLinkSigned - 3) <= (s32)linkIdxSigned) && ((s32)(launchLinkSigned + 3) >= (s32)linkIdxSigned) && (onLaunchSide != 0)
                    && (strc100->owner->lives != 0)) {
                    PlayerState_AssignHandler(player, Player_EnterForcedSpinJump);
                    player->qSpeedAirY = -0x400;
                }
            }
        }
    } else if ((player->moveState & MOVE_FLAG_ON_ENTITY) && (player->touchedSprite == chainSprite)) {
        standingOnChain = 1;
    }
    if (standingOnChain != 0) {
        register s8 *pB4 asm("r0") = &strc100->standingLink;
        register s32 b4 asm("r2") = *pB4;
        register s32 idx asm("r1") = (s8)linkIdx;
        asm volatile ("" : "+r"(b4), "+r"(idx) : "r"(pB4));
        standingLinkPtr = pB4;
        if (b4 == idx) {
            if ((b4 != 0) && (b4 != 0x14)) {
                register s32 b4_off asm("r2") = b4 << 2;
                s32 *base58 = strc100->qLinkVelY;
                s32 *p58;
                s32 *p4;
                asm volatile ("" : "+r"(base58), "+r"(b4_off));
                p58 = (s32 *)((u8 *)base58 + b4_off);
                absLinkVel = *p58;
                if (absLinkVel < 0) {
                    absLinkVel = 0 - absLinkVel;
                }
                if (absLinkVel <= 0x80) {
                    { s32 *u4 = strc100->qLinkOffsetY; p4 = (s32 *)((u8 *)u4 + b4_off); }
                    absLinkOffset = ABS(*p4);
                    if (absLinkOffset <= 0xE00) {
                        if (*p4 != 0) {
                            reversedAccel = 0 - strc100->qAccelY;
                            *p58 = reversedAccel;
                        } else if (player->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                            *p58 = -0x400;
                            strc100->qAccelY = 0x80;
                        } else {
                            *p58 = 0x400;
                            strc100->qAccelY = -0x80;
                        }
                    }
                }
            }
        } else if (((b4 != -1) && (ABS(strc100->qLinkOffsetY[*standingLinkPtr]) <= 0xE00)) || (fastFall != 0)) {
            if (((s8)linkIdx != 0) && ((s8)linkIdx != 0x14)) {
                for (clearIdxB = 0; clearIdxB <= 20; clearIdxB++) {
                    if (clearIdxB != (s8)linkIdx) {
                        strc100->qLinkVelY[clearIdxB] = 0;
                    }
                }
                if (fastFall != 0) {
                    goto L_gunk;
                }
                {
                    s32 _v;
                    {
                        s32 *_p;
                        s32 _off = ((s8)linkIdx) << 2;
                        asm("mov r2, %1\n\tadd %0, r2, %2" : "=l"(_p) : "r"(strc100->qLinkOffsetY), "l"(_off) : "r2");
                        _v = *_p;
                    }
                    if (ABS(_v) > 0xDFF) {
                    L_gunk:;
                        strc100->qLinkVelY[(s8)linkIdx] = kBoss7ChainImpulses[(s8)linkIdx] + 1;
                    } else {
                        strc100->qLinkVelY[(s8)linkIdx] = 0x400;
                    }
                }
                strc100->pressedLink = linkIdx;
                if (player->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                    strc100->qLinkVelY[(s8)linkIdx] = -strc100->qLinkVelY[(s8)linkIdx];
                    strc100->qAccelY = 0x80;
                } else {
                    register s32 *pC0 asm("r3") = &strc100->qAccelY;
                    *pC0 = -0x80;
                }
            }
        }
        {
            register u32 _r0 asm("r0");
            asm("mov %0, sp\n\tldrb %0, [%0, #8]" : "=r"(_r0));
            newStandingLink = _r0;
        }
    } else {
        {
            s8 *pB4 = &strc100->standingLink;
            register s32 b4 asm("r2") = *pB4;
            register s32 m1 asm("r1") = -1;
            asm volatile ("" : "+r"(b4), "+r"(m1));
            standingLinkPtr = pB4;
            if (b4 != m1) {
                s32 b4_2;
                asm volatile ("mov %0, #0\n\tldrsb %0, [%1, %0]" : "=l"(b4_2) : "l"(standingLinkPtr));
                if (strc100->qLinkOffsetY[b4_2] != 0) {
            for (clearIdxA = 0; clearIdxA <= 20; clearIdxA++) {
                if (clearIdxA != strc100->standingLink) {
                    strc100->qLinkVelY[clearIdxA] = 0;
                }
            }
            if (strc100->qLinkVelY[*standingLinkPtr] == 0) {
                if (player->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                    strc100->qLinkVelY[*standingLinkPtr] = -0x20;
                } else {
                    strc100->qLinkVelY[*standingLinkPtr] = +0x20;
                }
            }
            }
            }
        }
        newStandingLink = 0xFF;
    }
    *standingLinkPtr = newStandingLink;
}

#else
void Boss7Chain_HandlePlayer(Boss7LinkChain *strc100, u8 pid)
{
    s32 playerIdx;
    s32 linkIdx;
    s32 fastFall;
    s32 standingOnChain;
    s32 linkWorldY;
    PlayerActor *player;
    SpriteInstance *chainSprite;
    u32 collideTopFlag;
    s32 absSpeedY;
    s32 *offsetArray;
    s32 linkRaw;
    s32 playerX;
    s32 linkIdxPacked;
    s32 linkWorldX;
    s32 relPlayerX;
    s32 adjustedY;
    s32 absLinkVel;
    s32 reversedAccel;
    s32 absLinkOffset;
    s8 linkSigned;
    s8 linkIdxSigned;
    s8 launchLinkSigned;
    s8 standingLinkSigned;
    s8 linkIdxReg;
    s8 clearIdxA;
    s8 clearIdxB;
    u32 isIntangible;
    u32 collideResult;
    u32 moveStateA;
    u32 moveStateB;
    u32 onLaunchSide;
    u8 *standingLinkPtr;
    u8 newStandingLink;

    playerIdx = pid;
    chainSprite = &strc100->sprLink;
    player = strc100->playerPair[playerIdx];
    fastFall = 0;
    standingOnChain = 0;
    linkWorldX = I(strc100->qOrigin.x) - 0xA0;
    playerX = I(player->qWorldX);
    relPlayerX = playerX + 0xFFFFFCA0;
    if (relPlayerX < 0) {
        relPlayerX = playerX + 0xFFFFFCAF;
    }
    linkRaw = relPlayerX >> 4;
    linkIdx = (u8)linkRaw;
    linkSigned = (s8)linkRaw;
    if ((s32)linkSigned < 0) {
        linkIdx = 0;
    } else if ((s32)linkSigned > 0x14) {
        linkIdx = 0x14;
    }
    linkIdxPacked = linkIdx << 0x18;
    linkIdxReg = (s8)(linkIdxPacked >> 0x18);
    linkWorldX += linkIdxReg * 0x10;
    linkWorldY = (s32)(strc100->qOrigin.y + strc100->qLinkOffsetY[linkIdxReg]) >> 8;
    offsetArray = strc100->qLinkOffsetY;
    moveStateA = player->moveState;
    if ((MOVE_FLAG_ON_ENTITY & moveStateA) && (player->touchedSprite == chainSprite) && (strc100->standingLink == linkIdxReg)) {
        if (moveStateA & MOVE_FLAG_GRAVITY_FLIPPED) {
            adjustedY = player->qWorldY + 0xFFFFFC00;
        } else {
            adjustedY = player->qWorldY + 0x400;
        }
        player->qWorldY = adjustedY - strc100->qLinkDeltaY;
    }
    absSpeedY = player->qSpeedAirY;
    if (absSpeedY < 0) {
        absSpeedY = 0 - absSpeedY;
    }
    if (absSpeedY > 0x300) {
        fastFall = 1;
    }
    isIntangible = EntitiesManager_IsPlayerIntangible(player);
    if (isIntangible == 0) {
        collideResult = Player_CollideSolidSprite(chainSprite, linkWorldX, linkWorldY, player, (u8)isIntangible);
        collideTopFlag = collideResult & 0x10000;
        if (collideTopFlag != 0) {
            if (player->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                player->qWorldY += Q((s8)collideResult);
            } else {
                player->qWorldY += Q((s8)collideResult);
            }
        } else if (0x20000 & collideResult) {
            player->qWorldY = (player->qWorldY + (s32)0xFFFFFF00) - Q((s8)collideResult);
            player->qSpeedAirY = collideTopFlag;
        }
    }
    if (playerIdx != gStageData.playerIndex) {
        return;
    }
    if (strc100->launchMode != 0) {
        if ((s8)strc100->launchLink != 0) {
            onLaunchSide = 0;
            moveStateB = player->moveState;
            if ((MOVE_FLAG_ON_ENTITY & moveStateB) && (player->touchedSprite == chainSprite)) {
                if (strc100->owner->attackSide == 0) {
                    onLaunchSide = (u32)(0 - (moveStateB & MOVE_FLAG_GRAVITY_FLIPPED)) >> 0x1F;
                } else if (!(moveStateB & MOVE_FLAG_GRAVITY_FLIPPED)) {
                    onLaunchSide = 1;
                }
                launchLinkSigned = (s8)strc100->launchLink;
                linkIdxSigned = (s8)linkIdx;
                if (((s32)(launchLinkSigned - 3) <= (s32)linkIdxSigned) && ((s32)(launchLinkSigned + 3) >= (s32)linkIdxSigned) && (onLaunchSide != 0)
                    && (strc100->owner->lives != 0)) {
                    PlayerState_AssignHandler(player, Player_EnterForcedSpinJump);
                    player->qSpeedAirY = -0x400;
                }
            }
        }
    } else if ((player->moveState & MOVE_FLAG_ON_ENTITY) && (player->touchedSprite == chainSprite)) {
        standingOnChain = 1;
    }
    if (standingOnChain != 0) {
        standingLinkPtr = (u8 *)&strc100->standingLink;
        standingLinkSigned = strc100->standingLink;
        if (standingLinkSigned == (s8)(linkIdxPacked >> 24)) {
            if ((standingLinkSigned != 0) && (standingLinkSigned != 0x14)) {
                absLinkVel = strc100->qLinkVelY[standingLinkSigned];
                if (absLinkVel < 0) {
                    absLinkVel = 0 - absLinkVel;
                }
                if (absLinkVel <= 0x80) {
                    absLinkOffset = ABS(offsetArray[standingLinkSigned]);
                    if (absLinkOffset <= 0xE00) {
                        if (offsetArray[standingLinkSigned] != 0) {
                            reversedAccel = 0 - strc100->qAccelY;
                            strc100->qLinkVelY[standingLinkSigned] = reversedAccel;
                        } else if (player->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                            strc100->qLinkVelY[standingLinkSigned] = -0x400;
                            strc100->qAccelY = 0x80;
                        } else {
                            strc100->qLinkVelY[standingLinkSigned] = 0x400;
                            strc100->qAccelY = -0x80;
                        }
                    }
                }
            }
        } else if (((standingLinkSigned != -1) && (ABS(offsetArray[strc100->standingLink]) <= 0xE00)) || (fastFall != 0)) {
            if (((s8)(linkIdxPacked >> 24) != 0) && ((s8)(linkIdxPacked >> 24) != 0x14)) {
                for (clearIdxB = 0; clearIdxB <= 20; clearIdxB++) {
                    if (clearIdxB != (s8)(linkIdxPacked >> 24)) {
                        strc100->qLinkVelY[clearIdxB] = 0;
                    }
                }
                if ((fastFall == 0) && (ABS(offsetArray[linkIdxPacked >> 24]) <= 0xDFF)) {
                    strc100->qLinkVelY[linkIdxPacked >> 24] = 0x400;
                } else {
                    strc100->qLinkVelY[linkIdxPacked >> 24] = kBoss7ChainImpulses[linkIdxPacked >> 24] + 1;
                }
                strc100->pressedLink = linkIdx;
                if (player->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                    strc100->qLinkVelY[linkIdxPacked >> 24] = -strc100->qLinkVelY[linkIdxPacked >> 24];
                    strc100->qAccelY = 0x80;
                } else {
                    strc100->qAccelY = -0x80;
                }
            }
        }
        newStandingLink = linkIdx;
    } else {
        standingLinkPtr = (u8 *)&strc100->standingLink;
        if ((strc100->standingLink != -1) && (offsetArray[strc100->standingLink] != 0)) {
            for (clearIdxA = 0; clearIdxA <= 20; clearIdxA++) {
                if (clearIdxA != strc100->standingLink) {
                    strc100->qLinkVelY[clearIdxA] = 0;
                }
            }
            if (strc100->qLinkVelY[strc100->standingLink] == 0) {
                if (player->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                    strc100->qLinkVelY[strc100->standingLink] = -0x20;
                } else {
                    strc100->qLinkVelY[strc100->standingLink] = +0x20;
                }
            }
        }
        newStandingLink = 0xFF;
    }
    *standingLinkPtr = newStandingLink;
}

#endif

void Boss7_TaskInit(void)
{
    Boss7Gravity *boss = TASK_PAYLOAD(gRunningTask);

    if (*boss->bossPhase == 3) {
        Tasks_Kill(gRunningTask);
        return;
    }
    if ((BossCommon_BeginCoopRegroup() << 0x18) != 0) {
        gRunningTask->entryFn = Boss7_TaskAwaitCutscene;
    } else {
        gRunningTask->entryFn = Boss7_TaskAwaitStart;
    }

    Boss7_UpdateSprites(boss);
}

void Boss7_TaskAwaitCutscene(void)
{
    Boss7Gravity *boss = TASK_PAYLOAD(gRunningTask);
    if (*boss->bossPhase == 3) {
        Tasks_Kill(gRunningTask);
        return;
    }
    Boss7_UpdateSprites(boss);
    if ((*boss->bossPhase == 2) && ((BossCommon_PollCoopRegroup() << 0x18) != 0)) {
        gRunningTask->entryFn = Boss7_TaskAwaitStart;
    }
}

void Boss7_TaskAwaitStart(void)
{
    Boss7Gravity *boss = TASK_PAYLOAD(gRunningTask);
    if (*boss->bossPhase == 3) {
        Tasks_Kill(gRunningTask);
        return;
    }
    Boss7_UpdateSprites(boss);
    if (*boss->bossPhase == 2) {
        boss->stateTimer = 0;
        gRunningTask->entryFn = Boss7_TaskDescent;
    }
}

void Boss7_TaskAwaitPlayersCoop(void)
{
    Boss7Gravity *boss = TASK_PAYLOAD(gRunningTask);
    s16 pid;

    if (BossCommon_PollCoopRegroup() != 0) {
        for (pid = 0; pid < SOLO_TEAM_SIZE; pid++) {
            PlayerActor *p = &gPlayers[pid];
            if (I(p->qWorldY) < 450) {
                return;
            }
        }

        MusManager_RequestSong(BGM_VS_7_BOSS);
        gRunningTask->entryFn = Boss7_TaskArenaIntro;
    }

    Boss7_UpdateSprites(boss);
}

void Boss7_StubA(void) { }

void Boss7_StubB(void) { }

void Boss7_TaskLockPlayers(void)
{
    Boss7Gravity *boss = TASK_PAYLOAD(gRunningTask);

    boss->playerPair[0]->moveState |= MOVE_FLAG_IGNORE_INPUT;
    boss->playerPair[1]->moveState |= MOVE_FLAG_IGNORE_INPUT;
    Boss7_UpdateSprites(boss);
}

void Boss7_OnDestroy(TaskNode *t)
{
    Boss7Gravity *boss = TASK_PAYLOAD(t);

    VramHeap_Release(boss->vramParticles);
    VramHeap_Release(boss->vramTunnel);
    VramHeap_Release(boss->sprPod.tiles);
}

void Boss7_HurtPlayerOnBody(Boss7Gravity *boss, PlayerActor *p)
{
    SpriteInstance *s = &boss->sprPod;

    if ((EntitiesManager_IsPlayerOutOfLocalPlay(p) == 0) && (p->identityBits.inputSource == 1 || p->identityBits.inputSource == 2 || p->identityBits.inputSource == 4)
        && (boss->lives != 0)) {
        Player_HurtOnSpriteHitbox(s, I(boss->qBaseX + boss->qSwingX), I(boss->qBaseY), 0, p);
    }
}

void Boss7_StubC(void) { }

void Boss7_StubD(void) { }

void Boss7_StepSwing(Boss7Gravity *boss)
{
    s32 unusedValueA;
    s32 unusedValueB;
    u8 unusedByte;

    if (boss->movingLeft != 0) {
        boss->qSwingX += boss->qSwingVelX;
        if (boss->qSwingX < -Q(140)) {
            boss->movingLeft = 0;
            boss->qSwingVelX = -boss->qSwingVelX;
        }
    } else {
        boss->qSwingX += boss->qSwingVelX;
        if (boss->qSwingX > +Q(140)) {
            boss->movingLeft = 1;
            boss->qSwingVelX = -boss->qSwingVelX;
        }
    }
    boss->reserved18 = 0;
}

void Boss7_UpdateSwingSpeed(Boss7Gravity *boss)
{
    if (boss->movingLeft != 0) {
        boss->qSwingVelX = -kBoss7SwingSpeeds[boss->lives];
    } else {
        boss->qSwingVelX = +kBoss7SwingSpeeds[boss->lives];
    }
}

void Boss7_SetBodyAnim(Boss7Gravity *boss, u8 animIndex)
{
    SpriteInstance *s = &boss->sprEggman;
    s->animId = kBoss7AnimsEggman[animIndex].animId;
    s->variant = kBoss7AnimsEggman[animIndex].variantIndex;
    s->lastAnimId = -1;
    s->lastVariantId = -1;
}

void Boss7_StubE(void) { }

void Boss7_StubF(void) { }

void Boss7_StubG(void) { }

void Boss7Chain_Draw(Boss7LinkChain *strc100)
{
    SpriteInstance *s = &strc100->sprLink;
    s16 screenX = (((s32)strc100->qOrigin.x >> 8) - gCameraState.x) - 0xA0;
    u8 linkIdx;
    for (linkIdx = 0; linkIdx < 21; linkIdx++, screenX += 0x10) {
        s32 *ptr = &strc100->qOrigin.y;
        s32 *ptr2;
        s32 *ptr3;
        s32 y;
        s->x = screenX;
        y = *ptr + strc100->qLinkOffsetY[linkIdx];
        s->y = I(y) - gCameraState.y;
        SpriteDraw_Emit(s);
    }
}

void Boss7Chain_OnDestroy(TaskNode *t)
{
    Boss7LinkChain *strc100 = TASK_PAYLOAD(t);
    VramHeap_Release(strc100->sprLink.tiles);
}

void Boss7Chain_SetLaunchMode(TaskNode *t, s8 mode)
{
    Boss7LinkChain *strc100 = TASK_PAYLOAD(t);
    strc100->launchMode = mode;
}

void Boss7Chain_SetReboundCount(TaskNode *t, s8 value)
{
    Boss7LinkChain *strc100 = TASK_PAYLOAD(t);
    strc100->reboundsLeft = value;
}

void Boss7_Nop(void) { }

void Boss7_RequestDefeat(Boss7Gravity *boss)
{
    boss->subState = 0;
    boss->timer = 1;
    boss->defeatStarted = 1;
}

void Boss7Smoke_Create(EggescRigHeader *anchorEntity, s16 *posXPtr, s16 *posYPtr, u8 *vram, u8 *doneFlag)
{
    SpriteInstance *unusedSprite;
    u8 *unusedBytesA;
    u8 *unusedBytesB;
    SpriteInstance *s;
    TileLoadEntryAnimFirst *unusedTileInfo;
    s32 *unusedPtrA;
    s32 *unusedPtrB;
    s32 unusedValueA;
    s32 unusedValueB;
    s32 variantIndex;
    u32 unusedWord;
    s8 unusedDir;
    s8 dir = 1;
    u8 *unusedBytesC;
    u8 unusedByteA;
    u8 unusedByteB;
    u32 rand;
    u8 slotIndex = 1;
    Boss7ExplosionPair *strc84 = TASK_PAYLOAD(Tasks_Spawn(Boss7Smoke_TaskRun, sizeof(Boss7ExplosionPair), 0x2100U, 0U, Boss7Smoke_OnDestroy));
    strc84->anchorEntity = anchorEntity;
    if (anchorEntity != NULL) {
        EggescRigHeader *sth = EggescRig_FindNodeByAnim(&anchorEntity, 1, 0x4C0, 0, &slotIndex);
        strc84->posXPtr = &sth->spriteRef->x;
        strc84->posYPtr = &sth->spriteRef->y;
    } else {
        strc84->posXPtr = posXPtr;
        strc84->posYPtr = posYPtr;
    }

    if ((((u32)LCG_NEXT_U32() >> 8) & 0x7F) < 60) {
        dir = -1;
    } else {
        dir = +1;
    }

    for (slotIndex = 0; slotIndex < 2; slotIndex++) {
        strc84->qOffsetX[slotIndex] = (((u32)LCG_NEXT_U32() >> 8) & 0x1F) * dir;
        strc84->qOffsetY[slotIndex] = (((u32)LCG_NEXT_U32() >> 8) & 0x1F) * dir;
        strc84->qOffsetX[slotIndex] <<= 8;
        strc84->qOffsetY[slotIndex] <<= 8;
    }

    strc84->doneFlag = doneFlag;
    variantIndex = ((u32)LCG_NEXT_U32() >> 8) % ARRAY_COUNT(kBoss7ExplosionTiles);
    for (slotIndex = 0; slotIndex < 2; slotIndex++) {
        if (slotIndex != 0) {
            s = (SpriteInstance *)&strc84->sprExplosionB;
        } else {
            s = (SpriteInstance *)&strc84->sprExplosionA;
        }
        s->tiles = vram;
        vram += kBoss7ExplosionTiles[variantIndex].tileCount << 5;
        s->animId = kBoss7ExplosionTiles[variantIndex].animId;
        s->variant = kBoss7ExplosionTiles[variantIndex].variant;
        s->lastVariantId = -1;
        s->x = 0;
        s->y = 0;
        s->oamOrderBits = 0x480;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0x1000;
        s->hitboxSlots[0].index = -1;
        SpriteAnim_Step(s);
        strc84->spriteActive[slotIndex] = 1;
    }
}

// (80.28%) https://decomp.me/scratch/DCy2M
void Boss7Smoke_TaskRun(void)
{
#ifndef NON_MATCHING // TODO: Fake-match

    register s32 originX asm("r4");
    register s32 originY asm("r5");
    register s32 animResult asm("r6") = 1;
    u8 slotIndex;
    u32 endedCount;
    u32 savedOriginX;
    SpriteInstanceHb2 *spriteCursor;
    Boss7ExplosionPair *strc84;
    u8 *pSp4;
    register u8 *activeFlags asm("r9");
    register u32 *prng asm("sl");

    asm("" : "+r"(animResult));
    slotIndex = animResult;
    endedCount = 0;
    asm("" : "+m"(endedCount));
    strc84 = TASK_PAYLOAD(gRunningTask);
    if (strc84->anchorEntity != NULL) {
        SpriteInstanceHb2 *sp = EggescRig_FindNodeByAnim(&strc84->anchorEntity, 1U, 0x4C0U, 0U, &slotIndex)->spriteRef;
        originX = sp->x;
        {
            register s32 y0 asm("r0") = sp->y;
            asm("" : "+r"(y0));
            originY = y0 + 32;
        }
    } else {
        originX = (*(s32 *)strc84->posXPtr);
        originY = (*(s32 *)strc84->posYPtr);
        originX >>= 8;
        originY >>= 8;
    }
    slotIndex = 0;
    spriteCursor = &strc84->sprExplosionA;
    {
        register u32 offsetBase asm("r1") = 4;
        asm("" : "+r"(offsetBase));
        activeFlags = (u8 *)(offsetBase + (u32)strc84);
    }
    pSp4 = &slotIndex;
    asm("" : "=m"(savedOriginX));
    asm("mov r2, sp\n\tstrh %0, [r2, #12]" :: "r"(originX) : "r2", "memory");
    {
        register u32 *g asm("r0") = &gRngState;
        asm("" : "+r"(g));
        prng = g;
    }
    asm("" :: "r"(prng), "r"(pSp4), "r"(activeFlags));
s_set:
    {
        register SpriteInstanceHb2 *s asm("r4") = spriteCursor;
        goto loop_cond;
    loop_body:
        asm("" :: "r"(pSp4), "r"(activeFlags));
        asm("" :: "r"(pSp4), "r"(prng));
        asm("" :: "r"(strc84), "r"(pSp4));
        {
            register u32 *p asm("r2") = prng;
            *p = (*p) * 0x196225 + 0x3C6EF35F;
        }
        {
            register s32 dx asm("r0") = I(strc84->qOffsetX[*pSp4]);
            register s32 rx asm("r2");
            register s32 sum asm("r0");
            asm("" : "+r"(dx));
            asm("mov r2, sp\n\tldrh %0, [r2, #12]" : "=r"(rx));
            sum = rx + dx;
            s->x = sum;
        }
        s->y = originY + I(strc84->qOffsetY[*pSp4]);
        animResult = SpriteAnim_Step((SpriteInstance *)s);
        SpriteDraw_Emit((SpriteInstance *)s);
        if (animResult == ANIM_STEP_FINISHED) {
            endedCount = (u8)(endedCount + 1);
            asm("" : "+m"(endedCount));
        }
        activeFlags[*pSp4] = (u8)animResult;
        if (++(*pSp4) > 1) {
            goto loop_end;
        }
        if (*pSp4 == 0) {
            goto s_set;
        }
        s = &strc84->sprExplosionB;
    loop_cond:
        if (activeFlags[*pSp4] != 0) {
            goto loop_body;
        }
    }
loop_end:
    if (endedCount == 2) {
        *strc84->doneFlag = 0;
        Tasks_Kill(gRunningTask);
    }
#else
    s32 originX;
    s32 originY;
    s32 animResult;
    u8 slotIndex = 1;
    u8 endedCount = 0;
    Boss7ExplosionPair *strc84 = TASK_PAYLOAD(gRunningTask);

    if (strc84->anchorEntity != NULL) {
        SpriteInstanceHb2 *s = EggescRig_FindNodeByAnim(&strc84->anchorEntity, 1U, 0x4C0U, 0U, &slotIndex)->spriteRef;
        originX = s->x;
        originY = s->y + 32;
    } else {
        originX = (*(s32 *)strc84->posXPtr) >> 8;
        originY = (*(s32 *)strc84->posYPtr) >> 8;
    }

    for (slotIndex = 0; slotIndex < ARRAY_COUNT(strc84->spriteActive); slotIndex++) {
        SpriteInstanceHb2 *s = (slotIndex != 0) ? &strc84->sprExplosionB : &strc84->sprExplosionA;
        if (strc84->spriteActive[slotIndex] != 0) {
            LCG_NEXT_U32();
            s->x = originX + I(strc84->qOffsetX[slotIndex]);
            s->y = originY + I(strc84->qOffsetY[slotIndex]);
            animResult = SpriteAnim_Step((SpriteInstance *)s);
            SpriteDraw_Emit((SpriteInstance *)s);
            if (animResult == ANIM_STEP_FINISHED) {
                endedCount += 1;
            }
            strc84->spriteActive[slotIndex] = (u8)animResult;
        } else {
            break;
        }
    }
    if (endedCount == 2) {
        *strc84->doneFlag = 0;
        Tasks_Kill(gRunningTask);
    }
#endif
}

void Boss7Debris_InitFragments(Boss7DebrisBurst *strc104)
{
    SpriteInstanceHb2 *s;
    s8 dirX;
    u32 variantIndex;
    u8 i;
    u32 randX, randY;

    strc104->hasShards = 0;
    strc104->animActive = (u8 *)1;

    if ((((u32)LCG_NEXT_U32() >> 8) % 128u) < 60) {
        dirX = -1;
    } else {
        dirX = +1;
    }

    for (i = 0; i < 2; i++) {
        strc104->qSmokeOffsetX[i] = (((u32)LCG_NEXT_U32() >> 8) % 32u) * dirX;
        strc104->qSmokeOffsetY[i] = (((u32)LCG_NEXT_U32() >> 8) % 32u) * dirX;
        strc104->qSmokeOffsetX[i] <<= 8;
        strc104->qSmokeOffsetY[i] <<= 8;
        strc104->qShardPos[0][i] = strc104->qSmokeOffsetX[i];
        strc104->qShardPos[1][i] = strc104->qSmokeOffsetY[i];
    }

    randX = (+(((u32)LCG_NEXT_U32() >> 8) % 16u) * dirX);
    randY = (-(((u32)LCG_NEXT_U32() >> 8) % 64u));
    strc104->qShardVelX = randX << 5;
    strc104->qShardVelY = randY << 5;

    for (i = 0; i < 2; i++) {
        variantIndex = ((u32)LCG_NEXT_U32() >> 8) % 4u;
        if (variantIndex > 2U) {
            variantIndex = 2;
        }
        if (strc104->anchorEntity == NULL) {
            if (i != 0) {
                s = &strc104->sprites[2];
            } else {
                s = &strc104->sprites[3];
            }
        } else {
            s = &strc104->sprites[2];

            if (i != 0)
                break;
        }

        {
            s->tiles = (u8 *)strc104->vramCursor;
            strc104->vramCursor += kBoss7SmokeTiles[variantIndex].tileCount << 5;
            s->animId = kBoss7SmokeTiles[variantIndex].animId;
            s->variant = kBoss7SmokeTiles[variantIndex].variant;
            s->lastVariantId = -1;
            s->x = 0;
            s->y = 0;
            s->oamOrderBits = 0x40;
            s->scriptPos = 0;
            s->qFrameTimer = 0;
            s->playbackRate = 0x10;
            s->paletteSlot = 0;
            s->frameFlags = 0x1000;
            s->hitboxSlots[0].index = -1;
            SpriteAnim_Step((SpriteInstance *)s);
        }
    }

    for (i = 0; i < 2; i++) {
        variantIndex = ((u32)LCG_NEXT_U32() >> 8) % 8u;
        if (variantIndex > 5U) {
            variantIndex = 5;
        }
        if (strc104->anchorEntity == NULL) {
            if (i != 0) {
                s = &strc104->sprites[0];
            } else {
                s = &strc104->sprites[1];
            }
        } else {
            s = &strc104->sprites[0];

            if (i != 0)
                break;
        }

        {
            s->tiles = (u8 *)strc104->vramCursor;
            strc104->vramCursor += kBoss7ShardTiles[variantIndex].tileCount << 5;
            s->animId = kBoss7ShardTiles[variantIndex].animId;
            s->variant = kBoss7ShardTiles[variantIndex].variant;
            s->lastVariantId = -1;
            s->x = 0;
            s->y = 0;
            s->oamOrderBits = 0;
            s->scriptPos = 0;
            s->qFrameTimer = 0;
            s->playbackRate = 0x10;
            s->paletteSlot = 0;
            s->frameFlags = 0x1000;
            s->hitboxSlots[0].index = -1;
            SpriteAnim_Step((SpriteInstance *)s);
            strc104->hasShards = 1;
        }
    }
}

void Boss7Debris_TaskRun(void)
{
    u8 slotIndex = 1;
    u8 offscreenCount = 0;
    Boss7DebrisBurst *strc104 = TASK_PAYLOAD(gRunningTask);
    PointS32 anchorPos;
    EggescRigHeader *anchorEntity;
    s32 anchorXRaw;
    s32 unusedValue;
    u8 *unusedPtrA;
    u8 *unusedPtrB;
    u8 unusedByteA;
    u8 unusedByteB;

    if (strc104->anchorEntity != NULL) {
        anchorEntity = EggescRig_FindNodeByAnim(&strc104->anchorEntity, 1U, 0x4C0U, 0U, &slotIndex);
        anchorPos.x = anchorEntity->spriteRef->x;
        anchorPos.y = anchorEntity->spriteRef->y + 0x20;
    } else {
        anchorXRaw = *strc104->posXPtr;
        anchorPos.x = anchorXRaw;
        anchorPos.y = (s32)*strc104->posYPtr;
        anchorPos.x >>= 8;
        anchorPos.y >>= 8;
    }

    Boss7Debris_StepFall(strc104, &anchorPos);
    Boss7Debris_DrawFragments(strc104, &anchorPos);

    if (strc104->hasShards != 0) {
        for (slotIndex = 0; slotIndex < 2; slotIndex++) {
            if ((anchorPos.y + I(strc104->qShardPos[1][slotIndex])) > 0xB3) {
                offscreenCount += 1;
            }
        }

        if ((strc104->animActive == NULL) && (offscreenCount == 2)) {
            *strc104->doneFlag = 0;
            Tasks_Kill(gRunningTask);
        }
    } else {
        if (strc104->animActive == NULL) {
            *strc104->doneFlag = 0;
            Tasks_Kill(gRunningTask);
        }
    }
}

void Boss7Debris_DrawFragments(Boss7DebrisBurst *strc104, PointS32 *pos)
{
    SpriteInstance *fragSprite;
    u8 slotIndex;

    for (slotIndex = 0; slotIndex < 2; slotIndex++) {
        if (strc104->anchorEntity == NULL) {
            if (slotIndex != 0) {
                fragSprite = (SpriteInstance *)&strc104->sprites[2];
            } else {
                fragSprite = (SpriteInstance *)&strc104->sprites[3];
            }
        } else {
            fragSprite = (SpriteInstance *)&strc104->sprites[2];
        }

        LCG_NEXT_U32();

        if (strc104->animActive == (u8 *)1) {
            fragSprite->x = pos->x + I(strc104->qSmokeOffsetX[slotIndex]);
            fragSprite->y = pos->y + I(strc104->qSmokeOffsetY[slotIndex]);
            strc104->animActive = (u8 *)SpriteAnim_Step(fragSprite);
            SpriteDraw_Emit(fragSprite);
        }
        if (strc104->hasShards != 0) {
            if (strc104->anchorEntity == NULL) {
                if (slotIndex != 0) {
                    fragSprite = (SpriteInstance *)&strc104->sprites[0];
                } else {
                    fragSprite = (SpriteInstance *)&strc104->sprites[1];
                }
            } else {
                fragSprite = (SpriteInstance *)&strc104->sprites[0];
            }
            fragSprite->x = pos->x + ((s32)strc104->qShardPos[0][slotIndex] >> 8);
            fragSprite->y = pos->y + ((s32)strc104->qShardPos[1][slotIndex] >> 8);
            SpriteAnim_Step((SpriteInstance *)fragSprite);
            SpriteDraw_Emit((SpriteInstance *)fragSprite);
        }
    }
}

void Boss7Bounce_StepBounds(Boss7Shard *strc30)
{
#ifndef NON_MATCHING
    // TODO: Fake-match
    register s32 qPosX asm("r0");
    register s32 unkC asm("r3");
    register s32 camX asm("r2");
    register s32 worldX asm("r5");
    register s32 worldX2 asm("r1");
    register s32 worldY asm("r0");
    register s32 worldY2 asm("r6");

    qPosX = strc30->qPosX;
    unkC = strc30->qVelX;
    qPosX += unkC;
    strc30->qPosX = qPosX;
    qPosX = I(qPosX);
    camX = gCameraState.x;
    worldX = qPosX + camX;
    if (worldX > gCameraState.maxX) {
        strc30->dirX = -1;
        {
            register s32 negUnkC asm("r0") = -unkC;
            strc30->qVelX = negUnkC;
        }
    } else if (worldX < gCameraState.limitLeft) {
        strc30->dirX = +1;
        {
            register s32 negUnkC asm("r0") = -unkC;
            strc30->qVelX = negUnkC;
        }
    }
#else
    s32 worldX;
    s32 worldX2;
    s32 worldY;
    s32 worldY2;

    strc30->qPosX += strc30->qVelX;
    worldX = I(strc30->qPosX) + gCameraState.x;
    if (worldX > gCameraState.maxX) {
        strc30->dirX = -1;
        strc30->qVelX = -strc30->qVelX;
    } else if (worldX < gCameraState.limitLeft) {
        strc30->dirX = +1;
        strc30->qVelX = -strc30->qVelX;
    }
#endif
    strc30->qPosY += strc30->qVelY;

    worldX2 = I(strc30->qPosX);
    worldX2 += gCameraState.x;
    worldY = I(strc30->qPosY);
    worldY += gCameraState.y;
    worldY2 = worldY;

    if ((s8)Terrain_MeasureTileDistanceAngle(worldY, worldX2, 1, 8, NULL, Terrain_ProbeTileAngleAlongY) < 0) {
        strc30->dirY = -1;
        strc30->qVelY = -strc30->qVelY;
    } else if (worldY2 < gCameraState.limitTop) {
        strc30->dirY = +1;
        strc30->qVelY = -strc30->qVelY;
    }
}

void Boss7Wreck_Create(PointS32 *anchorPos, s8 *activeCount)
{
    s32 *unusedPtr;
    s32 unusedValue;
    u8 slotIndex;
    u32 rnd;
    Boss7ShatterEffect *strcBC = TASK_PAYLOAD(Tasks_Spawn(Boss7Wreck_TaskRun, sizeof(Boss7ShatterEffect), 0x2100U, 0U, Boss7Wreck_OnDestroy));
    strcBC->activeCountPtr = (u8 *)activeCount;
    strcBC->flashTileIndex = (s8)(((u32)LCG_NEXT_U32() >> 8) % 2u);
    strcBC->shardTileIndex = (s8)(((u32)LCG_NEXT_U32() >> 8) & 0x5);
    strcBC->reserved08 = 0;
    strcBC->reserved20 = 0;
    strcBC->flashActive = 1;
    strcBC->anchorXPtr = &anchorPos->x;
    strcBC->anchorYPtr = &anchorPos->y;
    strcBC->qAnchorX = (s32)anchorPos->x;
    strcBC->qAnchorY = (s32)anchorPos->y;
    strcBC->camXAtSpawn = (s16)gCameraState.x;
    strcBC->camYAtSpawn = (s16)gCameraState.y;

    for (slotIndex = 0; slotIndex < ARRAY_COUNT(strcBC->qFlashOffset); slotIndex++) {
        strcBC->qFlashOffset[slotIndex].x = Q(((u32)LCG_NEXT_U32() >> 8) % 32u);
        strcBC->qFlashOffset[slotIndex].x -= Q(16);
    }

    for (slotIndex = 0; slotIndex < ARRAY_COUNT(strcBC->qFlashOffset); slotIndex++) {
        strcBC->qFlashOffset[slotIndex].y = Q(((u32)LCG_NEXT_U32() >> 8) % 32u);
        strcBC->qFlashOffset[slotIndex].y -= Q(16);
    }

    for (slotIndex = 0; slotIndex < ARRAY_COUNT(strcBC->qShardPos); slotIndex++) {
        strcBC->qShardPos[slotIndex].x = strcBC->qFlashOffset[slotIndex].x;
        strcBC->qShardPos[slotIndex].y = strcBC->qFlashOffset[slotIndex].y;
    }

    for (slotIndex = 0; slotIndex < ARRAY_COUNT(strcBC->qShardVelY); slotIndex++) {
        strcBC->qShardVelY[slotIndex] = -(((((u32)LCG_NEXT_U32() >> 8) & 7) + 5) * 0x80);
        strcBC->qShardVelX[slotIndex] = +(((((u32)LCG_NEXT_U32() >> 8) & 5) * 16));
        if (((u32)LCG_NEXT_U32() >> 8) & 1) {
            strcBC->qShardVelX[slotIndex] = -strcBC->qShardVelX[slotIndex];
        }
    }

    m4aSongNumStart(SFX_CAPSULE_DESTROY);

    Boss7Wreck_InitSprites(strcBC);
}

static void Boss7Wreck_InitSprites(Boss7ShatterEffect *strcBC)
{
    u16 numTilesA = kBoss7SmokeTiles[strcBC->flashTileIndex].tileCount;
    u16 numTilesB = kBoss7ShardTiles[strcBC->shardTileIndex].tileCount;
    u8 *vram = VramHeap_Acquire(numTilesA + numTilesB);

    {
        SpriteInstance *s = &strcBC->sprFlash;
        s->tiles = vram;
        vram += (numTilesA * TILE_SIZE_4BPP);
        s->animId = kBoss7SmokeTiles[strcBC->flashTileIndex].animId;
        s->variant = kBoss7SmokeTiles[strcBC->flashTileIndex].variant;
        s->lastVariantId = -1;
        s->x = I(strcBC->qFlashOffset[0].x);
        s->y = I(strcBC->qFlashOffset[0].y);
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(1);
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        s->hitboxSlots[0].index = -1;
        SpriteAnim_Step(s);
    }

    if (strcBC->shardTileIndex != 7) {
        SpriteInstance *s = &strcBC->sprShard;
        s->tiles = vram;
        s->animId = kBoss7ShardTiles[strcBC->shardTileIndex].animId;
        s->variant = kBoss7ShardTiles[strcBC->shardTileIndex].variant;
        s->lastVariantId = -1;
        s->x = I(strcBC->qShardPos[0].x);
        s->y = I(strcBC->qShardPos[0].y);
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(0);
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        s->hitboxSlots[0].index = -1;
        SpriteAnim_Step(s);
    }
}

s32 Boss7Wreck_StepFall(Boss7ShatterEffect *strcBC)
{
    u8 landedCount = 0;
    u8 i;

    for (i = 0; i < ARRAY_COUNT(strcBC->qShardPos); i++) {
        if ((s32)(strcBC->qAnchorY + strcBC->qShardPos[i].y) < Q(180)) {
            if (strcBC->qShardVelX[i] > 0) {
                strcBC->qShardVelX[i] += 0x10;
            } else {
                strcBC->qShardVelX[i] -= 0x10;
            }
            strcBC->qShardPos[i].x += strcBC->qShardVelX[i];
            strcBC->qShardVelY[i] += 0x40;
            strcBC->qShardPos[i].y += strcBC->qShardVelY[i];
        } else {
            landedCount += 1;
        }
    }

    if (landedCount == 3) {
        return 1;
    }
    return 0;
}

AnimStepResult Boss7Wreck_DrawBurst(Boss7ShatterEffect *strcBC)
{
    SpriteInstance *s;
    AnimStepResult animState;
    u8 i;

    s = &strcBC->sprFlash;
    animState = SpriteAnim_Step(s);
    for (i = 0; i < 3; i++) {
        s->x = I(*strcBC->anchorXPtr + strcBC->qFlashOffset[i].x);
        s->y = I(*strcBC->anchorYPtr + strcBC->qFlashOffset[i].y);

        if (i != 0) {
            s->x += I(strcBC->qFlashOffset[i].x);
            s->y += I(strcBC->qFlashOffset[i].y);
        }

        SpriteDraw_Emit(s);
    }

    return animState;
}

void Boss7Wreck_DrawChunks(Boss7ShatterEffect *strcBC)
{
#ifndef NON_MATCHING
    // BUG: How did this even work?
    s16 sp[0];
#else
    s16 sp[2];
#endif
    u8 i;

    for (i = 0; i < EGGGRAV_SHARD_TOTAL; i++) {
        if (strcBC->shardTileIndex != 7) {
            SpriteInstance *spr94 = &strcBC->sprShard;
            if ((strcBC->anchorXPtr[0] != strcBC->qAnchorX) && (*strcBC->anchorYPtr != strcBC->qAnchorY)) {
                sp[0] = gCameraState.x - strcBC->camXAtSpawn;
                sp[1] = gCameraState.y - strcBC->camYAtSpawn;
                spr94->x = I(strcBC->qAnchorX + sp[0] + strcBC->qShardPos[i].x);
                spr94->y = I(strcBC->qAnchorY + sp[1] + strcBC->qShardPos[i].y);
            } else {
                spr94->x = I(strcBC->anchorXPtr[0] + strcBC->qShardPos[i].x);
#ifdef NON_MATCHING
                spr94->y = I(strcBC->anchorYPtr[0] + strcBC->qShardPos[i].y);
#endif
            }
#ifndef NON_MATCHING
            // NOTE/TODO: This function only matches like this, but it has got to be a bug, right?
            spr94->y = I(strcBC->anchorYPtr[0] + strcBC->qShardPos[i].y);
#endif

            if (i != 0) {
                spr94->x += I(strcBC->qFlashOffset[i].x);
                spr94->y += I(strcBC->qFlashOffset[i].y);
            }

            SpriteDraw_Emit(spr94);
        }
    }
}

bool32 Boss7Plume_StepWobble(Boss7PlumeData *strc28)
{
    s32 unusedValueA;
    s16 sineOffset;
    s32 unusedValueB;

    strc28->qWavePhase += Q(10);
    sineOffset = SIN_AS_Q8(((strc28->qWavePhase >> 7) & 0xFF) * 4);
    strc28->qOffset[0][0] = +sineOffset * 0x10;
    strc28->qOffset[1][0] = -sineOffset * 0x10;
    strc28->qOffset[0][1] -= Q(4);
    strc28->qOffset[1][1] -= Q(4);

    if (strc28->qOffset[0][1] < -Q(60)) {
        strc28->sprite->lastVariantId = -1;
        strc28->qOffset[0][1] = 0;
        strc28->qOffset[1][1] = 0;
        strc28->qWavePhase = 0;
        return 1;
    } else {
        return 0;
    }
}

void Boss7Flash_TaskRun(void);
void Boss7Flash_OnDestroy(TaskNode *t);

void Boss7Flash_Create(Boss7PointPair *positions, s32 *anchorX, s32 *anchorY, u8 *doneFlag)
{
    Boss7Flash *flash = TASK_PAYLOAD(Tasks_Spawn(Boss7Flash_TaskRun, sizeof(Boss7Flash), 0x2100U, 0U, Boss7Flash_OnDestroy));
    SpriteInstance *s;
    u8 *vram;
    flash->qOffsetXs[0] = positions->offsetXFirst;
    flash->qOffsetYs[0] = positions->y0;
    flash->qOffsetXs[1] = positions->offsetXSecond;
    flash->qOffsetYs[1] = positions->y1;
    flash->baseXPtr = anchorX;
    flash->baseYPtr = anchorY;
    flash->doneFlag = doneFlag;

    vram = VramHeap_Acquire(kBoss7SmokeTiles[1].tileCount);
    s = &flash->s;
    s->tiles = vram;
    s->animId = kBoss7SmokeTiles[1].animId;
    s->variant = kBoss7SmokeTiles[1].variant;
    s->lastVariantId = -1;
    s->x = I(flash->qOffsetXs[0]);
    s->y = I(flash->qOffsetYs[0]);
    s->oamOrderBits = 0x80;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0;
    s->hitboxSlots[0].index = -1;
    SpriteAnim_Step(s);
}

void Boss7Flash_TaskRun(void)
{
    Boss7Flash *strc4C = TASK_PAYLOAD(gRunningTask);
    AnimStepResult acmdRes;

    strc4C->s.x = I(*strc4C->baseXPtr + strc4C->qOffsetXs[0]);
    strc4C->s.y = I(*strc4C->baseYPtr + strc4C->qOffsetYs[0]);
    SpriteDraw_Emit(&strc4C->s);

    strc4C->s.x = I(*strc4C->baseXPtr + strc4C->qOffsetXs[1]);
    strc4C->s.y = I(*strc4C->baseYPtr + strc4C->qOffsetYs[1]);
    acmdRes = SpriteAnim_Step(&strc4C->s);
    SpriteDraw_Emit(&strc4C->s);

    if (acmdRes == ANIM_STEP_FINISHED) {
        *strc4C->doneFlag = 0;
        Tasks_Kill(gRunningTask);
    }
}

bool32 Boss7Radial_StepSpread(Boss7RadialBurst *strc68)
{
    s32 sp[4];
    u8 angle;
    u8 i;
    u32 unusedValue;
    u32 max = 0x10;

    for (i = 0; i < ARRAY_COUNT(strc68->radius); i++) {
        sp[0] = 0;
        sp[1] = 0;
        angle = kBoss7BurstAngles[i];
        sp[2] = (SIN_AS_Q8(angle * 4) << 3) + (SIN_AS_Q8(angle * 4) << 2);
        sp[3] = (COS_AS_Q8(angle * 4) << 3) + (COS_AS_Q8(angle * 4) << 2);
        strc68->qOffset[i].y = 0;
        strc68->qOffset[i].x = 0;
        strc68->qOffset[i].y += ((sp[3] >> 6) * (strc68->radius[i] >> 6)) * 0x10;
        strc68->qOffset[i].x += ((sp[2] >> 6) * (strc68->radius[i] >> 6)) * 0x10;

        if (strc68->radius[i] / 0x40u >= max) {
            return 1U;
        } else {
            strc68->radius[i] += 0x80;
        }
    }

    return 0U;
}

void Boss7Debris_Create(EggescRigHeader *sth, s32 *screenX, s32 *screenY, u8 *vram, u8 *doneFlag)
{
    u8 flagByte = 1;
    Boss7DebrisBurst *debris = TASK_PAYLOAD(Tasks_Spawn(Boss7Debris_TaskRun, sizeof(Boss7DebrisBurst), 0x2100U, 0U, Boss7Debris_OnDestroy));
    debris->anchorEntity = sth;
    debris->vramCursor = vram;

    if (sth != NULL) {
        SpriteInstance *s = (SpriteInstance *)EggescRig_FindNodeByAnim(&sth, 1, 0x4C0, 0, &flagByte)->spriteRef;
        // BUG:
        debris->posXPtr = (s32 *)&s->x;
        debris->posYPtr = (s32 *)&s->y;
    } else {
        debris->posXPtr = screenX;
        debris->posYPtr = screenY;
    }

    debris->reserved09 = 0;
    debris->doneFlag = doneFlag;
    Boss7Debris_InitFragments(debris);
}

void Boss7Plume_Create(SpriteInstance *s, PointS32 *vec, s8 *param2)
{
    Boss7PlumeData *plume = TASK_PAYLOAD(Tasks_Spawn(Boss7Plume_TaskRun, sizeof(Boss7PlumeData), 0x2100U, 0U, Boss7Plume_OnDestroy));
    plume->aliveFlag = (u8 *)param2;
    plume->posXPtr = &vec->x;
    plume->posYPtr = &vec->y;
    plume->qWavePhase = 0;
    plume->qOffset[0][0] = 0;
    plume->qOffset[0][1] = 0;
    plume->qOffset[1][0] = 0;
    plume->qOffset[1][1] = 0;
    plume->reserved06 = 0;
    plume->reserved04 = 0;
    plume->sprite = s;
}

void Boss7Bounce_Create(SpriteInstance *s, void *extraData, PointS32 *startPos, u8 drawCount, u8 *stateFlag)
{
    Boss7Shard *bounce = TASK_PAYLOAD(Tasks_Spawn(Boss7Bounce_TaskRun, sizeof(Boss7Shard), 0x2100U, 0U, Boss7Bounce_OnDestroy));
    bounce->settleCounter = 0;
    bounce->reserved1C = 0;
    bounce->dirX = +1;
    bounce->dirY = -1;
    bounce->drawCount = drawCount;
    bounce->statusPtr = stateFlag;
    bounce->qPosX = startPos->x;
    bounce->qPosY = startPos->y;
    bounce->qVelX = +0x400;
    bounce->qVelY = -0x400;
    bounce->reserved14 = 0;
    bounce->qBounceAccel = 0;
    bounce->sprite = s;
    bounce->reserved2C = extraData;
}

void Boss7Radial_Create(SpriteInstance *s, PointS32 *vec, u8 *bossPhase)
{
    s32 unusedValue;
    u8 i;
    Boss7RadialBurst *strc68 = TASK_PAYLOAD(Tasks_Spawn(Boss7Radial_TaskRun, sizeof(Boss7RadialBurst), 0x2100U, 0U, Boss7Radial_OnDestroy));

    strc68->bossPhase = bossPhase;
    strc68->centerXPtr = &vec->x;
    strc68->centerYPtr = &vec->y;
    strc68->reserved20 = 0;
    strc68->reserved06 = strc68->reserved20;
    strc68->reserved04 = 0;
    strc68->sprite = s;

    for (i = 0; i < ARRAY_COUNT(strc68->radius); i++) {
        strc68->qOffset[i].x = 0;
        strc68->qOffset[i].y = 0;
        strc68->radius[i] = 0;
    }
}

void Boss7Smoke_OnDestroy(TaskNode *task) { }

void Boss7Debris_OnDestroy(TaskNode *t)
{
    Boss7DebrisBurst *strc104 = TASK_PAYLOAD(t);
    *strc104->doneFlag = 0;
}

s32 Boss7Debris_StepFall(Boss7DebrisBurst *strc104, PointS32 *pos)
{
    u8 i;

    for (i = 0; i < 2; i++) {
        if ((pos->y + (strc104->qShardPos[1][i] >> 8)) < 180) {
            strc104->qShardPos[0][i] += strc104->qShardVelX;
            strc104->qShardVelY += 0x20;
            strc104->qShardPos[1][i] += strc104->qShardVelY;
        }
    }

    return 0;
}

void Boss7Bounce_OnDestroy(TaskNode *strc30) { }

void Boss7Bounce_TaskRun(void)
{
    Boss7Shard *strc30 = TASK_PAYLOAD(gRunningTask);
    Boss7Bounce_DrawSprite(strc30);
    Boss7Bounce_StepBounds(strc30);
    if (*strc30->statusPtr == 1) {
        Tasks_Kill(gRunningTask);
    }
}

void Boss7Bounce_TaskSettle(void)
{
    Boss7Shard *strc30 = TASK_PAYLOAD(gRunningTask);
    if (Boss7Bounce_StepFloorBounce(strc30) == 1) {
        gRunningTask->entryFn = Boss7Bounce_TaskAwaitExit;
    }
}

void Boss7Bounce_TaskAwaitExit(void)
{
    Boss7Shard *strc30 = TASK_PAYLOAD(gRunningTask);

    if (strc30->settleCounter > 0xB3U) {
        *strc30->statusPtr = 1;
        gRunningTask->entryFn = Boss7Bounce_TaskFinish;
    }
}

void Boss7Bounce_TaskFinish(void)
{
    Boss7Shard *strc30 = TASK_PAYLOAD(gRunningTask);
    *strc30->statusPtr = 2;
    Tasks_Kill(gRunningTask);
}

void Boss7Bounce_DrawSprite(Boss7Shard *strc30)
{
    u8 unusedByte;
    u8 drawIndex;
    u32 cmpVal = 0;
    SpriteInstance *s = strc30->sprite;

    if (strc30->drawCount != 0) {
        for (drawIndex = 0; drawIndex < strc30->drawCount; drawIndex++) {
            s->x = (s16)((s32)strc30->qPosX >> 8);
            s->y = (s16)((s32)strc30->qPosY >> 8);
            SpriteDraw_Emit(s);
        }
    }
}

static inline s8 Boss7Bounce_MeasureFloorDist(s32 x, s32 y, u8 *outAngle) { return Terrain_MeasureTileDistanceAngle(y, x, 0, 8, outAngle, Terrain_ProbeTileAngleAlongY); }

s32 Boss7Bounce_StepFloorBounce(Boss7Shard *strc30)
{
    s8 floorDist;
#ifndef NON_MATCHING
    // TODO: Fake-match
    register void *outAngle asm("r4") = NULL;
    register u32 zeroX asm("r1") = 0;
    register u32 zeroScratch asm("r2") = 0;
    s32 y;
    asm("" ::"r"(zeroX), "r"(zeroScratch));
    y = strc30->sprite->y + gCameraState.y;
    asm("" ::"r"(zeroX), "r"(zeroScratch));
    floorDist = Terrain_MeasureTileDistanceAngle(y, zeroX, 0, 8, outAngle, ({
                                         register void *fn asm("r3") = Terrain_ProbeTileAngleAlongY;
                                         asm volatile("" : "+r"(zeroScratch));
                                         fn;
                                     }));
#else
    floorDist = Terrain_MeasureTileDistanceAngle(strc30->sprite->y + gCameraState.y, 0, 0, 8, NULL, Terrain_ProbeTileAngleAlongY);
#endif
    if (floorDist < 0) {
        strc30->qPosY += Q(floorDist);
        strc30->dirY = -1;
        strc30->qVelY = (strc30->qVelY >> 1);
        strc30->qBounceAccel = -strc30->qBounceAccel;
    }
    strc30->qBounceAccel -= Q(strc30->dirY);
    strc30->qVelY += strc30->qBounceAccel;
    strc30->qPosY += strc30->qVelY;

    if (strc30->qVelY == 0) {
        return 1;
    } else {
        return 0;
    }
}

void Boss7Wreck_OnDestroy(TaskNode *t)
{
    Boss7ShatterEffect *strcBC = TASK_PAYLOAD(t);
    VramHeap_Release(strcBC->sprFlash.tiles);
}

void Boss7Wreck_TaskRun(void)
{
    Boss7ShatterEffect *strcBC = TASK_PAYLOAD(gRunningTask);
    u8 *unusedPtrA;
    u8 *unusedPtrB;

    if (strcBC->flashActive == 1) {
        strcBC->flashActive = Boss7Wreck_DrawBurst(strcBC);
    }
    Boss7Wreck_DrawChunks(strcBC);
    if (Boss7Wreck_StepFall(strcBC) == 1) {
        *strcBC->activeCountPtr -= 1;
        if (*strcBC->activeCountPtr > 0xC8U) {
            *strcBC->activeCountPtr = 0;
        }
        Tasks_Kill(gRunningTask);
    }
}

void Boss7Plume_OnDestroy(TaskNode *t) { }

void Boss7Plume_TaskRun(void)
{
    Boss7PlumeData *strc28 = TASK_PAYLOAD(gRunningTask);

    Boss7Plume_StepWobble(strc28);

    if (*strc28->aliveFlag == 0) {
        Tasks_Kill(gRunningTask);
        return;
    }
    Boss7Plume_Draw(strc28);
}

s32 Boss7Plume_Draw(Boss7PlumeData *strc28)
{
    s32 animResult;
    SpriteInstance *s;

    s = strc28->sprite;
    s->x = I(*strc28->posXPtr + strc28->qOffset[0][0]);
    s->y = I(*strc28->posYPtr + strc28->qOffset[0][1]);
    SpriteDraw_Emit(s);

    s->x = I(*strc28->posXPtr + strc28->qOffset[1][0]);
    s->y = I(*strc28->posYPtr + strc28->qOffset[1][1]);
    animResult = SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    return animResult;
}

void Boss7Flash_OnDestroy(TaskNode *t)
{
    Boss7Flash *strc4C = TASK_PAYLOAD(t);
    VramHeap_Release(strc4C->s.tiles);
}

void Boss7Radial_Nop(void) { }

void Boss7Radial_OnDestroy(TaskNode *task) { }

void Boss7Radial_TaskRun(void)
{
    Boss7RadialBurst *strc68 = TASK_PAYLOAD(gRunningTask);
    Boss7Radial_Draw(strc68);

    if (Boss7Radial_StepSpread(strc68) == 1) {
        *strc68->bossPhase += 1;
        Tasks_Kill(gRunningTask);
    }
}

u8 Boss7Radial_Draw(Boss7RadialBurst *strc68)
{
    SpriteInstance *s;
    u8 i;

    for (i = 0; i < 8; i++) {
        s = strc68->sprite;
        s->x = I(strc68->centerXPtr[0] + strc68->qOffset[i].x);
        s->y = I(strc68->centerYPtr[0] + strc68->qOffset[i].y);
        SpriteDraw_Emit(s);
    }

    return 1U;
}
