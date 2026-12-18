#include "global.h"
#include "core.h"
#include "trig.h"
#include "lib/m4a/m4a.h"
#include "malloc_vram.h"
#include "mp_link_sync.h"
#include "game/bosses.h"
#include "game/math.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/shared/stage/music_manager.h"
#include "game/shared/stage/screen_shake.h"
#include "game/sa3/bosses/eggman_escape.h"
#include "game/sa3/stage/stage.h"
#include "constants/animations.h"
#include "constants/move_states.h"
#include "constants/songs.h"

#define EGGCHASER_LIVE_PLATFORM_LIMIT 4 // total number of visible platforms
#define EGGCHASER_PLATFORM_LAYOUT_TOTAL      17 // number of pre-determined platform positions

typedef struct {
    /* 0x000 */ s32 qWorldX;
    /* 0x004 */ s32 qWorldY;
    /* 0x008 */ s16 qVelX;
    /* 0x00A */ s16 qVelY;
    /* 0x00C */ u8 *bossPhase;
    /* 0x010 */ s16 hoverOffsetX;
    /* 0x012 */ u8 hitPoints;
    /* 0x012 */ s8 invincibilityTimer;
    /* 0x014 */ u16 phaseTimer;
    /* 0x016 */ u16 attackTimer;
    /* 0x018 */ s16 hoverPhase;
    /* 0x01A */ u8 nextPlatformIndex;
    /* 0x01B */ u8 worldShiftedThisFrame;
    /* 0x01C */ u8 *tilePoolDebris;
    /* 0x020 */ u8 *platformTileBase;
    /* 0x024 */ s16 nextPlatformY;
    /* 0x026 */ u16 maceAngle;
    /* 0x028 */ s32 camMaxY;
    /* 0x02C */ u8 isInvulnerable;
    /* 0x02D */ u8 pad2D;
    /* 0x02D */ u8 pad2E;
    /* 0x02D */ u8 pad2F;
    /* 0x030 */ u16 subState;
    /* 0x032 */ s16 subStateTimer;
    /* 0x034 */ u16 climbState;
    /* 0x036 */ s16 climbTimer;
    /* 0x038 */ u16 gearAngleLeft;
    /* 0x03A */ u16 gearAngleRight;
    /* 0x03A */ u16 maceAimAngle;
    /* 0x03A */ u16 climbProgress;
    /* 0x040 */ s32 qMaceX;
    /* 0x044 */ s32 qMaceY;
    /* 0x048 */ PointS32 qMaceChainPos[8];
    /* 0x088 */ s32 qMaceExtension;
    /* 0x08C */ s32 qMaceExtendSpeed;
    /* 0x090 */ SpriteInstance sprFlail;
    /* 0x0B8 */ SpriteInstance sprFlailLink;
    /* 0x0E0 */ SpriteInstance sprCogs[2];
    /* 0x130 */ PlayerActor *playerPair[2];
    /* 0x138 */ TaskNode *cheeseCompanionTask;
    /* 0x13C */ SpriteInstance sprPod;
    /* 0x164 */ SpriteInstance sprEggman;
    /* 0x18C */ SpriteInstance sprTrack;
    /* 0x1B4 */ SpriteInstance sprTrackSegment;
} Boss5Chaser; /* 0x1DC */

typedef struct {
    /* 0x00 */ Boss5Chaser *boss;
    /* 0x04 */ s32 qWorldX;
    /* 0x08 */ s32 qWorldY;
    /* 0x0C */ s16 qVelX;
    /* 0x0C */ s16 qVelY;
    /* 0x10 */ u8 standingPlayersMask;
    /* 0x11 */ u8 hasBeenStoodOn;
    /* 0x12 */ u8 knockedAwayTimer;
    /* 0x13 */ u8 isBlinking;
    /* 0x13 */ u8 pad14[4];
    /* 0x18 */ SpriteInstance s;
    /* 0x40 */ PlayerActor *playerPair[2];
} Boss5Platform; /* 0x48 */

void Boss5_TaskSelectIntro(void);
void Boss5_TaskAwaitPlayers(void);
void Boss5_TaskIntro(void);
void Boss5_TaskBattle(void);
void Boss5_TaskDefeated(void);
void Boss5_TaskReleasePlayers(void);
void Boss5_WrapWorldVertically(Boss5Chaser *boss);
void Boss5_UpdateMaceAttack(Boss5Chaser *boss);
void Boss5_RenderParts(Boss5Chaser *boss);
void Boss5_UpdateClimb(Boss5Chaser *boss);
void Boss5_FreezePlayersForDefeat(Boss5Chaser *boss);
void Boss5_TakeHit(Boss5Chaser *boss);
void Boss5Platform_Create(s32 x, s32 y, Boss5Chaser *boss);
void Boss5Platform_TaskStandable(void);
void Boss5Platform_TaskFalling(void);
void Boss5Platform_TaskKnockedAway(void);
void Boss5Platform_Display(Boss5Platform *platform);
void Boss5_HandleCoopEvent(u8 *eventData, s16 senderIndex);
void Boss5_TaskSelectIntro(void);
void Boss5_TaskAwaitCoopSync(void);
void Boss5_TaskBeginDefeat(void);
void Boss5_TaskCoopClientDefeated(void);
void Boss5_HurtPlayerOnBody(Boss5Chaser *boss, PlayerActor *inPlayer);
void Boss5_OnDestroy(struct TaskNode *t);
void Boss5_HurtPlayerOnMace(PlayerActor *p);
void Boss5_SpawnPlatformIfNeeded(Boss5Chaser *boss);
void Boss5_UpdateHover(Boss5Chaser *boss);
void Boss5_UpdateCameraBounds(Boss5Chaser *boss);

extern void RingBurst_ShiftParticles(u16 dx, u16 dy);
extern void BossCommon_ReleasePlayers(void);
extern void EggmanEscape_Create(s32 *, NoArgCallback);

// TODO: Make these editable in map editor "BriBaSA"
const s16 kBoss5PlatformSpawnTable[EGGCHASER_PLATFORM_LAYOUT_TOTAL][2] = {
    { 1336, -16 }, //
    { 1224, -56 }, //
    { 1296, -48 }, //
    { 1392, -16 }, //
    { 1224, -48 }, //
    { 1320, -48 }, //
    { 1392, -48 }, //
    { 1296, -40 }, //
    { 1224, -56 }, //
    { 1200, -40 }, //
    { 1272, -40 }, //
    { 1360, -16 }, //
    { 1240, -48 }, //
    { 1384, -8 }, //
    { 1240, -64 }, //
    { 1312, -32 }, //
    { 1208, -64 }, //
};
extern const s16 kBoss5AttackDelay[10];

// NOTE: There is also an enemy in the Sonic universe called "Egg Chaser",
//       so we call it Boss5Chaser, to differentiate it.
TaskNode *Boss5_Create(u8 *bossPhase, s32 worldX, s32 worldY)
{
    TaskNode *t;
    SpriteInstance *s, *sprMace;
    Boss5Chaser *boss;
    u8 *vram;
    u8 i;

    t = Tasks_Spawn(Boss5_TaskSelectIntro, sizeof(Boss5Chaser), 0x2100U, 0U, Boss5_OnDestroy);
    boss = TASK_PAYLOAD(t);
    gStageData.bossTask = t;
    boss->qWorldX = Q((worldX + 4));
    boss->qWorldY = Q(worldY);
    boss->hoverOffsetX = 0;
    boss->phaseTimer = 0;
    boss->attackTimer = 0;
    boss->hoverPhase = 0;

    if (gStageData.difficulty == 0) {
        boss->hitPoints = 8;
    } else {
        boss->hitPoints = 6;
    }

    boss->bossPhase = bossPhase;
    boss->invincibilityTimer = 0;
    boss->nextPlatformIndex = 4U;
    boss->worldShiftedThisFrame = 0;
    boss->maceAngle = 0;
    boss->nextPlatformY = 0x49C;
    boss->isInvulnerable = 1;
    boss->playerPair[0] = &gPlayers[PLAYER_SLOT_A];
    boss->playerPair[1] = &gPlayers[gPlayers[PLAYER_SLOT_A].identityBits.partnerIndex];

    boss->cheeseCompanionTask = (TaskNode *)gStageData.cheeseTask;

    boss->platformTileBase = VramHeap_Acquire(246);
    vram = boss->platformTileBase + 12 * TILE_SIZE_4BPP;

    boss->gearAngleLeft = 0x300;
    boss->gearAngleRight = 0x100;

    for (i = 0; i < ARRAY_COUNT(boss->sprCogs); i++) {
        s = &boss->sprCogs[i];
        s->tiles = vram;
        s->animId = ANIMATION_BOSS_5_GEAR;
        s->variant = 0;
        s->oamOrderBits = 0x280;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;
        s->frameFlags = 0;
        s->x = I(boss->qWorldX) - gCameraState.x;
        s->y = I(boss->qWorldY) - gCameraState.y;
        SpriteAnim_Step(s);
        vram += 16 * TILE_SIZE_4BPP;
    }

    s = &boss->sprFlail;
    s->tiles = vram;
    s->animId = ANIMATION_BOSS_5_MACE;
    s->variant = 0;
    s->oamOrderBits = 0x4C0;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId |= ~0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0;
    s->x = I(boss->qWorldX) - gCameraState.x;
    s->y = I(boss->qWorldY) - gCameraState.y;
    SpriteAnim_Step(s);
    vram += 16 * TILE_SIZE_4BPP;

    s = &boss->sprFlailLink;
    s->tiles = vram;
    s->animId = ANIMATION_BOSS_5_MACE_NODE;
    s->variant = 1;
    s->oamOrderBits = 0x4C0;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId |= ~0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0;
    s->x = I(boss->qWorldX) - gCameraState.x;
    s->y = I(boss->qWorldY) - gCameraState.y;
    SpriteAnim_Step(s);
    vram += 1 * TILE_SIZE_4BPP;

    s = &boss->sprPod;
    s->tiles = vram;
    s->animId = ANIMATION_BOSS_5_COCKPIT;
    s->variant = 0;
    s->oamOrderBits = 0x440;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId |= ~0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0;
    SpriteAnim_Step(s);
    vram += 45 * TILE_SIZE_4BPP;

    s = &boss->sprEggman;
    s->tiles = vram;
    s->animId = ANIMATION_BOSS_5_EGGMAN;
    s->variant = 0;
    s->oamOrderBits = 0x400;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId |= ~0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0;
    SpriteAnim_Step(s);
    vram += 12 * TILE_SIZE_4BPP;

    s = &boss->sprTrack;
    s->tiles = vram;
    s->animId = ANIMATION_BOSS_5_RAIL;
    s->variant = 0;
    s->oamOrderBits = 0x480;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId |= ~0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0;
    SpriteAnim_Step(s);
    vram += 10 * TILE_SIZE_4BPP;

    s = &boss->sprTrackSegment;
    s->tiles = vram;
    s->animId = ANIMATION_BOSS_5_RAIL;
    s->variant = 1;
    s->oamOrderBits = 0x480;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0;
    SpriteAnim_Step(s);
    vram += 2 * TILE_SIZE_4BPP;

    boss->tilePoolDebris = vram;
    boss->nextPlatformY = 0x568;

    for (boss->nextPlatformIndex = 0; boss->nextPlatformIndex < EGGCHASER_LIVE_PLATFORM_LIMIT; boss->nextPlatformIndex++) {
        Boss5Platform_Create(kBoss5PlatformSpawnTable[boss->nextPlatformIndex][0], boss->nextPlatformY, boss);
        boss->nextPlatformY += kBoss5PlatformSpawnTable[boss->nextPlatformIndex][1];
    }

    BossCommon_SeedCoopRandom();
    return t;
}

void Boss5_TaskAwaitPlayers(void)
{
    Boss5Chaser *boss = TASK_PAYLOAD(gRunningTask);
    s16 i;

    if (*boss->bossPhase == 3) {
        Tasks_Kill(gRunningTask);
        return;
    }

    Boss5_RenderParts(boss);

    if (*boss->bossPhase == 2) {
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            PlayerActor *p = &gPlayers[i];
            s32 worldX = I(p->qWorldX);
            if (worldX <= 1152 || worldX >= 1448) {
                return;
            }
        }

        MusManager_RequestSong(BGM_VS_BOSS);
        boss->camMaxY = gCameraState.limitBottom;
        gRunningTask->entryFn = Boss5_TaskIntro;
    }
}

void Boss5_TaskIntro(void)
{
    Boss5Chaser *boss = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &boss->sprEggman;

    boss->phaseTimer += 1;

    switch (boss->phaseTimer) {
        case 60:
            s->animId = ANIMATION_BOSS_5_EGGMAN;
            s->variant = 1;
            break;

        case 120:
            s->animId = ANIMATION_BOSS_5_EGGMAN;
            s->variant = 0;
            break;

        case 180:
            boss->phaseTimer = 0;
            boss->attackTimer = kBoss5AttackDelay[boss->hitPoints];
            boss->subState = 0;
            boss->subStateTimer = 1;
            boss->climbState = 0;
            boss->climbTimer = 1;
            boss->isInvulnerable = 0;
            BossCommon_ResetCoopSync();
            gRunningTask->entryFn = Boss5_TaskBattle;
            break;
    }

    Boss5_SpawnPlatformIfNeeded(boss);
    Boss5_RenderParts(boss);
}

void Boss5_TaskBattle(void)
{
    PlayerActor *localPlayer;
    s32 unusedOffset;
    s8 unusedS8;
    u16 unusedU16A;
    u16 unusedU16B;
    u32 unusedU32;
    u8 unusedU8A;
    u8 unusedU8B;
    u8 unusedU8C;
    u8 chainIndex;
    void (*playerCallback)(PlayerActor *);
    void (*unusedBossFn)(Boss5Chaser *);
    Boss5Chaser *boss = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *sprCockpit = &boss->sprPod;
    SpriteInstance *sprEggman = &boss->sprEggman;

    boss->phaseTimer += 1;

    Boss5_UpdateClimb(boss);
    Boss5_HurtPlayerOnBody(boss, boss->playerPair[0]);
    Boss5_HurtPlayerOnBody(boss, boss->playerPair[1]);
    if (boss->invincibilityTimer != 0) {
        if (--boss->invincibilityTimer == 0) {
            sprEggman->variant = 0;
            sprEggman->lastVariantId = -1;
        }

        if (boss->attackTimer != 0) {
            boss->attackTimer -= 1;
        }
    } else {
        if ((boss->attackTimer == 0) || (boss->attackTimer = boss->attackTimer - 1, Boss5_UpdateMaceAttack(boss), ((u16)boss->attackTimer == 0))) {
            switch (sprCockpit->variant) {
                case 0:
                    boss->attackTimer = 8;
                    sprCockpit->variant = 1;
                    break;
                case 1:
                    boss->attackTimer = 0x104;
                    sprCockpit->variant = 2;
                    boss->maceAngle = 0;
                    boss->qMaceX = boss->qWorldX + boss->hoverOffsetX;
                    boss->qMaceY = boss->qWorldY - Q(24);

                    for (chainIndex = 0; chainIndex < 8; chainIndex++) {
                        unusedOffset = chainIndex * 8;
                        boss->qMaceChainPos[chainIndex].x = boss->qMaceX;
                        boss->qMaceChainPos[chainIndex].y = boss->qMaceY;
                    }

                    boss->qMaceExtension = 0;
                    boss->qMaceExtendSpeed = 0;
                    boss->subState = 0;
                    boss->subStateTimer = 1;
                    break;
                case 2:
                    boss->attackTimer = 8;
                    sprCockpit->variant = 3;
                    break;
                case 3:
                    boss->attackTimer = kBoss5AttackDelay[boss->hitPoints];
                    sprCockpit->variant = 0;
                    break;
            }
            sprCockpit->lastVariantId = -1;
        }
        Boss5_UpdateHover(boss);
    }
    if (boss->hitPoints == 0) {
        if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
            if (gStageData.playerIndex != 0) {
                gRunningTask->entryFn = Boss5_TaskCoopClientDefeated;
            } else {
                MpSync_QueueBossEvent(1U, 0);
                Boss5_FreezePlayersForDefeat(boss);
                gRunningTask->entryFn = Boss5_TaskBeginDefeat;
            }
        } else {
            Boss5_FreezePlayersForDefeat(boss);
            gRunningTask->entryFn = Boss5_TaskBeginDefeat;
        }
        Boss5_RenderParts(boss);
        return;
    }
    localPlayer = &gPlayers[gStageData.playerIndex];
    if (!(MOVE_FLAG_TAG_SUMMONED & localPlayer->moveState) && (I(localPlayer->qWorldY) > (s32)gCameraState.limitBottom)) {
        if (!(localPlayer->moveState & MOVE_FLAG_DEAD)) {
            PlayerState_AssignHandler(localPlayer, PlayerDeath_ApplyDeathState);
        } else {
            playerCallback = localPlayer->stateFn;
            if ((playerCallback != PlayerDeath_ApplyDeathState) && (playerCallback != PlayerState_DeadAwaitRespawn) && (playerCallback != PlayerState_Halted)) {
                localPlayer->qWorldY = Q(gCameraState.limitBottom - 8);
                PlayerState_AssignHandler(localPlayer, PlayerDeath_ApplyDeathState);
            }
        }
    }
    Boss5_WrapWorldVertically(boss);
    Boss5_UpdateCameraBounds(boss);
    Boss5_SpawnPlatformIfNeeded(boss);
    Boss5_RenderParts(boss);
}

void Boss5_TaskDefeated(void)
{
    Boss5Chaser *boss = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *sprCockpit = &boss->sprPod;
    SpriteInstance *sprEggman = &boss->sprEggman;
    s32 randRadius;
    u16 randAngle;
    s32 cosVal, sinVal;

    boss->phaseTimer += 1;

    switch (boss->subState) {
        case 0x0: {
            boss->qWorldX += boss->hoverOffsetX;

            if (I(boss->qWorldX) > 0x514) {
                boss->qVelX = -0x100;
            } else {
                boss->qVelX = +0x100;
            }

            boss->qVelY = -Q(4);
            gCameraState.limitBottom = boss->camMaxY;
            boss->subState = 0xA;
        } break;

        case 10:
            boss->qVelY += 0x40;
            if (boss->qVelY > 0x400) {
                boss->qVelY = 0x400U;
            }
            boss->qWorldX += boss->qVelX;
            boss->qWorldY += boss->qVelY;

            if (boss->qVelX != 0) {
                if (boss->qVelX < 0) {
                    if (I(boss->qWorldX) <= 0x514) {
                        boss->qVelX = 0;
                    }
                } else {
                    if (I(boss->qWorldX) >= 0x514) {
                        boss->qVelX = 0;
                    }
                }
            }
            if (I(boss->qWorldY) > 0x596) {
                boss->qVelY = -Q(6);
                boss->subState = 0x14;
                ScreenShake_Start(0x800U, 4U, 0U, -1U, 0x91);
            }
            if (1 & boss->phaseTimer) {
                randAngle = LCG_NEXT_U32() % TRIG_STEPS_PER_TURN;
                randRadius = LCG_NEXT_U32() % 48U;
                cosVal = (((u32)(COS(randAngle) * randRadius) >> 6));
                sinVal = (((u32)(SIN(randAngle) * randRadius) >> 6));

                BossParticle_Create(7U, I(boss->qWorldX + (cosVal)), I(boss->qWorldY + (sinVal)), 0x400, randAngle, 0x14U, 0x80, boss->tilePoolDebris);
            }
            if (!(0x3F & boss->phaseTimer)) {
                m4aSongNumStart(SFX_BOSS_EXPLOSION);
            }
            break;
        case 20:
            boss->qVelY = (u16)(boss->qVelY + 0x20);
            boss->qWorldX += boss->qVelX;
            boss->qWorldY += boss->qVelY;
            if (I(boss->qWorldY) > 1600) {
                boss->subStateTimer = 0x3C;
                boss->subState = 0x32;
            }
            if (1 & boss->phaseTimer) {
                s16 ddx, ddy;
                randAngle = LCG_NEXT_U32() % TRIG_STEPS_PER_TURN;
                randRadius = LCG_NEXT_U32() % 32u;
                cosVal = (((u32)(COS(randAngle) * randRadius) >> 6));
                sinVal = (((u32)(SIN(randAngle) * randRadius) >> 6));

                BossParticle_Create(7U, I(boss->qWorldX + (cosVal)), I(boss->qWorldY + (sinVal)), 0x400, randAngle, 0x14U, 0x20, boss->tilePoolDebris);
            }
            if (!(0x3F & boss->phaseTimer)) {
                m4aSongNumStart(SFX_BOSS_EXPLOSION);
            }
            break;
        case 50:
            boss->subStateTimer -= 1;
            if (boss->subStateTimer == 0) {
                boss->subStateTimer = 0xB4;
                boss->subState = 0x64;
                m4aSongNumStart(SFX_BOSS_EXPLOSION);
            }
            break;
        case 100:
            if (1 & (u16)boss->subStateTimer) {
                u16 priorityBits;
                s32 cosVal, sinVal;
                randAngle = (LCG_NEXT_U32() % 256u) + 0x280;
                randRadius = LCG_NEXT_U32() % 48U;
                priorityBits = (randRadius & 3);
                priorityBits = priorityBits << 8;
                cosVal = ((u32)(COS(randAngle) * randRadius));
                sinVal = ((u32)(SIN(randAngle) * randRadius));
                BossParticle_Create(7, ((u32)cosVal >> 14) + 0x514, (((u32)sinVal >> 14) + 0x604), priorityBits | 0x400, (u16)randAngle, 0x14U, 0,
                            boss->tilePoolDebris);
            }
            if (!(0x3F & (u16)boss->subStateTimer)) {
                m4aSongNumStart(SFX_BOSS_EXPLOSION);
            }

            if (--boss->subStateTimer == 0) {
                boss->phaseTimer = 0;
                boss->subState = 0x3E8;
                gRunningTask->entryFn = Boss5_TaskReleasePlayers;
            }
            break;
    }
    sprCockpit->x = I(boss->qWorldX) - gCameraState.x;
    sprCockpit->y = I(boss->qWorldY) - gCameraState.y;

    sprCockpit->frameFlags |= 0x400;
    SpriteDraw_Emit(sprCockpit);
    sprCockpit->frameFlags &= ~0x400;
    SpriteDraw_Emit(sprCockpit);

    if (sprCockpit->variant == 0) {
        sprEggman->x = I(boss->qWorldX) - gCameraState.x;
        sprEggman->y = I(boss->qWorldY) - gCameraState.y;
        SpriteAnim_Step(sprEggman);
        SpriteDraw_Emit(sprEggman);
    }
    boss->playerPair[0]->moveState |= MOVE_FLAG_IGNORE_INPUT;
    boss->playerPair[1]->moveState |= MOVE_FLAG_IGNORE_INPUT;
}

void Boss5_TaskReleasePlayers(void)
{
    s32 anchorCoords[4];
    u16 stepState;
    Boss5Chaser *boss = TASK_PAYLOAD(gRunningTask);
    PlayerActor *p = boss->playerPair[0];

    stepState = boss->phaseTimer;
    switch (stepState) {
        case 0:
            anchorCoords[0] = I(boss->qWorldX);
            anchorCoords[1] = I(boss->qWorldY) - 16;
            anchorCoords[2] = I(boss->qWorldX);
            anchorCoords[3] = I(boss->qWorldY);

            EggmanEscape_Create(anchorCoords, BossCommon_ReleasePlayers);
            boss->phaseTimer = 1;
            break;
        case 1:
            if (!(p->moveState & MOVE_FLAG_IGNORE_INPUT)) {
                *boss->bossPhase = 0;
                boss->phaseTimer = 100;
            }
            break;
    }
}

void Boss5_WrapWorldVertically(Boss5Chaser *boss)
{
    PlayerActor *unusedPlayerA;
    PlayerActor *unusedPlayerB;
    s32 bossWorldY;
    CheeseFollower *cheese;

    boss->worldShiftedThisFrame = 0;
    if (boss->qWorldY <= Q(0x361)) {
        boss->worldShiftedThisFrame = 1;
        boss->playerPair[0]->qWorldY += Q(0x200);
        boss->playerPair[1]->qWorldY += Q(0x200);
        boss->qWorldY += Q(0x200);
        boss->nextPlatformY = (u16)boss->nextPlatformY + 0x200;
        if (boss->cheeseCompanionTask != NULL) {
            cheese = TASK_PAYLOAD(gStageData.cheeseTask);
            cheese->qWorldY += Q(512);
        }
        gCameraState.y += 0x200;
        bossWorldY = (s32)boss->qWorldY >> 8;
        gCameraState.limitTop = bossWorldY - 0xB4;
        gCameraState.limitBottom = bossWorldY + 20;

        RingBurst_ShiftParticles(0, 0x200);
    }
}

void Boss5_UpdateMaceAttack(Boss5Chaser *boss)
{
    u8 *unusedBytePtrA;
    PlayerActor *unusedPlayer;
    s16 unusedS16A;
    s16 unusedS16B;
    s16 unusedS16C;
    s16 unusedS16D;
    s32 qChainStep;
    s32 unusedS32A;
    s32 unusedS32B;
    s32 unusedS32C;
    s32 unusedS32D;
    s32 unusedS32E;
    s32 qExtension;
    s32 unusedS32F;
    s32 qChainDy;
    s32 unusedS32G;
    s32 unusedS32H;
    s32 qChainDx;
    s32 unusedS32I;
    s32 unusedS32J;
    s32 unusedS32K;
    u16 unusedU16A;
    u16 aimAngle;
    u16 unusedU16B;
    u16 unusedU16C;
    u8 *unusedBytePtrB;
    u8 chainIndex;
    SpriteInstance *s = &boss->sprPod;
    s32 x;
    s32 y;

    if (s->variant != 2) {
        return;
    }

    switch (boss->subState) {
        case 0:
            boss->subStateTimer = 0x3C;
            boss->subState = 0xA;
            boss->attackTimer = 0x3E8;
            boss->qMaceExtension = 0;
            boss->qMaceExtendSpeed = 0x400;
            boss->maceAngle = 0;
            boss->maceAimAngle = 0x300U;
            break;

        case 10: {
            u16 targetAngle;
            boss->subStateTimer -= 1;
            if (boss->subStateTimer == 0) {
                m4aSongNumStart(SFX_BOSS5_MACE_ATTACK);
                boss->subStateTimer = 10;
                boss->subState = 0x64;
            }
            x = I(boss->qWorldX + boss->hoverOffsetX);
            y = I(boss->qWorldY) - 24;

            if (boss->playerPair[0]->qWorldY < (boss->qWorldY - Q(24))) {
                aimAngle = Sprite_CalcVectorAngle((I(boss->playerPair[0]->qWorldY) - y), I(boss->playerPair[0]->qWorldX) - x);
                boss->maceAimAngle = aimAngle;
                targetAngle = (boss->maceAimAngle - Q(1)) & 0x3FF;
                if (MathInterp_GetShortestAngleDelta(boss->maceAngle, targetAngle, 10) < 0) {
                    boss->maceAngle = (boss->maceAngle + 4) & 0x3FF;
                } else {
                    boss->maceAngle = (boss->maceAngle - 4) & 0x3FF;
                }
            }
        } break;

        case 100:
            if (boss->subStateTimer != 0) {
                boss->subStateTimer -= 1;
            } else {
                boss->qMaceExtension += boss->qMaceExtendSpeed;
                if (boss->qMaceExtension >= 0x8C00) {
                    boss->subStateTimer = 0x3C;
                    boss->subState = 0xC8;
                }
            }
            break;

        case 200:
            boss->subStateTimer -= 1;
            if (boss->subStateTimer == 0) {
                boss->subState = 0x12C;
            }
            break;

        case 300:
            boss->qMaceExtension -= boss->qMaceExtendSpeed;
            if (boss->qMaceExtension <= 0) {
                boss->qMaceExtension = 0;
                boss->qMaceExtendSpeed = 0;
                boss->subStateTimer = 0x3C;
                boss->subState = 0x3E8;
                boss->attackTimer = 0x78;
            }
            break;

        case 1000:
            if (boss->maceAngle != 0) {
                if (boss->maceAngle > 0x200U) {
                    boss->maceAngle = boss->maceAngle + 8;
                } else {
                    boss->maceAngle = boss->maceAngle - 8;
                }
                if (boss->maceAngle > 0x400U) {
                    boss->maceAngle = 0;
                }
            }
            break;
    }

    qExtension = boss->qMaceExtension;
    if (qExtension != 0) {
        x = boss->qWorldX + boss->hoverOffsetX;
        y = boss->qWorldY - Q(24);
        qChainStep = (qExtension / 8);
        qChainDx = (COS(boss->maceAimAngle) * qChainStep) / 0x4000;
        qChainDy = (SIN(boss->maceAimAngle) * qChainStep) / 0x4000;

        for (chainIndex = 0; chainIndex < 8; chainIndex++) {
            boss->qMaceChainPos[chainIndex].x = x;
            boss->qMaceChainPos[chainIndex].y = y;
            x += qChainDx;
            y += qChainDy;
        }

        x = (COS(boss->maceAimAngle) * boss->qMaceExtension) / 0x4000;
        y = (SIN(boss->maceAimAngle) * boss->qMaceExtension) / 0x4000;
    } else {
        x = 0;
        y = 0;
    }
    boss->qMaceX = (boss->qWorldX + boss->hoverOffsetX + x);
    {
        s32 dy = (y - Q(24));
        boss->qMaceY = (boss->qWorldY + dy);
    }
}

static inline void Boss5_HurtPlayerOnMaceInline(PlayerActor *p)
{
    u8 i;
    Boss5Chaser *taskBoss = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &taskBoss->sprFlail;

    if (EntitiesManager_IsPlayerOutOfLocalPlay(p) == 0) {
        Player_HurtOnSpriteHitbox(s, I(taskBoss->qMaceX), I(taskBoss->qMaceY), 0, p);

        s = &taskBoss->sprFlailLink;
        for (i = 0; i < 8; i++) {
            Player_HurtOnSpriteHitbox(s, I(taskBoss->qMaceChainPos[i].x), I(taskBoss->qMaceChainPos[i].y), 0, p);
        }
    }
}

void Boss5_RenderParts(Boss5Chaser *boss)
{
    u8 i;

    SpriteInstance *sprCockpit = &boss->sprPod;
    SpriteInstance *sprEggman = &boss->sprEggman;
    SpriteInstance *sprRail = &boss->sprTrack;
    SpriteInstance *sprRailPiece = &boss->sprTrackSegment;
    SpriteInstance *s = boss->sprCogs;

    s->x = I(boss->qWorldX) - gCameraState.x - 120;
    s->y = I(boss->qWorldY) - gCameraState.y;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
    s = &boss->sprCogs[1];
    s->x = I(boss->qWorldX) - gCameraState.x + 120;
    s->y = I(boss->qWorldY) - gCameraState.y;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    if (sprCockpit->variant == 2) {
        s = &boss->sprFlail;
        s->x = I(boss->qMaceX) - gCameraState.x;
        s->y = I(boss->qMaceY) - gCameraState.y;
        SpriteDraw_Emit(s);
        s = &boss->sprFlailLink;

        for (i = 0; i < 8; i++) {
            s->x = I(boss->qMaceChainPos[i].x) - gCameraState.x;
            s->y = I(boss->qMaceChainPos[i].y) - gCameraState.y;
            SpriteDraw_Emit(s);
        }

        Boss5_HurtPlayerOnMaceInline(boss->playerPair[0]);
        Boss5_HurtPlayerOnMaceInline(boss->playerPair[1]);
    }
    sprCockpit->x = I(boss->qWorldX + boss->hoverOffsetX) - gCameraState.x;
    sprCockpit->y = I(boss->qWorldY) - gCameraState.y;
    SpriteAnim_Step(sprCockpit);
    sprCockpit->frameFlags |= 0x400;
    SpriteDraw_Emit(sprCockpit);
    sprCockpit->frameFlags &= ~0x400;
    SpriteDraw_Emit(sprCockpit);

    if (sprCockpit->variant == 0) {
        sprEggman->x = I(boss->qWorldX + boss->hoverOffsetX) - gCameraState.x;
        sprEggman->y = I(boss->qWorldY) - gCameraState.y;
        SpriteAnim_Step(sprEggman);
        SpriteDraw_Emit(sprEggman);
    }

    sprRail->x = I(boss->qWorldX) - gCameraState.x;
    sprRail->y = I(boss->qWorldY) - gCameraState.y;

    sprRail->frameFlags |= 0x400;
    SpriteDraw_Emit(sprRail);
    sprRail->frameFlags &= ~0x400;
    SpriteDraw_Emit(sprRail);

    sprRailPiece->x = (I(boss->qWorldX) - gCameraState.x) - 0x5C;
    sprRailPiece->y = I(boss->qWorldY) - gCameraState.y;
    sprRailPiece->frameFlags &= 0xFFFFFBFF;

    for (i = 0; i < 23; i++) {
        SpriteDraw_Emit(sprRailPiece);
        sprRailPiece->x += 8;
    }
}

void Boss5_UpdateClimb(Boss5Chaser *boss)
{
    s16 unusedS16A;
    s16 unusedS16B;
    s16 unusedS16C;
    s16 unusedS16D;
    s32 dy;
    u16 unusedU16A;
    u16 unusedU16B;
    u16 unusedU16C;
    u16 unusedU16D;
    PlayerActor *player = boss->playerPair[0];
    SpriteInstance *s = &boss->sprPod;

    if (!(player->moveState & MOVE_FLAG_DEAD)) {
        switch (boss->climbState) {
            case 0x0:
                boss->climbProgress = 0;
                boss->gearAngleLeft = 0x300;
                boss->gearAngleRight = 0x100;
                boss->climbTimer = 0x3C;
                boss->climbState = 0x14;
                break;
            case 20:
                if (--boss->climbTimer == 0) {
                    s = &boss->sprCogs[0];
                    s->animId = ANIMATION_BOSS_5_GEAR;
                    s->variant = 1;
                    s = &boss->sprCogs[1];
                    s->animId = ANIMATION_BOSS_5_GEAR;
                    s->variant = 2;
                    boss->climbTimer = 1;
                    boss->climbState = 10;
                }
                break;
            case 10:
                if (--boss->climbTimer == 0) {
                    dy = I(boss->qWorldY - player->qWorldY);

                    if (ABS(dy) > 0x64) {
                        boss->climbState = 0x96;
                    } else {
                        boss->climbState = 0x64;
                    }

                    m4aSongNumStart(SFX_BOSS5_CLIMB);
                    return;
                }
                break;
            case 100:
                boss->gearAngleLeft = (boss->gearAngleLeft - 0x10) & 0x3FF;
                boss->gearAngleRight = (boss->gearAngleRight + 0x10) & 0x3FF;
                boss->qWorldY -= 0x80;
                boss->climbProgress += 0x10;
                if (boss->climbProgress > 0x0154) {
                    boss->climbProgress = 0;
                    boss->gearAngleLeft = 0x300;
                    boss->gearAngleRight = 0x100;
                    boss->climbTimer = 1;
                    boss->climbState = 10;
                    break;
                }
                break;
            case 0x96:
                boss->gearAngleLeft = (boss->gearAngleLeft - 0x10) & 0x3FF;
                boss->gearAngleRight = (boss->gearAngleRight + 0x10) & 0x3FF;
                boss->qWorldY -= Q(1);
                boss->climbProgress += 0x10;

                if (boss->climbProgress > 0x0154) {
                    boss->climbProgress = 0;
                    boss->gearAngleLeft = 0x300;
                    boss->gearAngleRight = 0x100;
                    boss->climbTimer = 1;
                    boss->climbState = 10;
                    break;
                }
                break;
            case 0xC8: {
                if (s->variant == 0) {
                    boss->climbTimer = 30;
                    boss->climbState = 10;
                }
            } break;
            case 0x3E8:
                boss->gearAngleLeft = (boss->gearAngleLeft - 0x10) & 0x3FF;
                boss->gearAngleRight = (boss->gearAngleRight + 0x10) & 0x3FF;
                boss->qWorldY -= 0x80;
                break;
        }
    }
}

void Boss5_FreezePlayersForDefeat(Boss5Chaser *boss)
{
    PlayerActor *player;
    s16 speedGround;
    s16 speedAirX;
    u32 newMoveState;
    u8 playerIndex;

    boss->phaseTimer = 0x12C;
    playerIndex = 0;
    do {
        player = boss->playerPair[playerIndex];
        player->moveState |= MOVE_FLAG_IGNORE_INPUT;
        speedGround = player->qSpeedGround;
        player->qSpeedGround = (s16)((s32)(speedGround + ((u32)speedGround >> 0x1F)) >> 1);
        speedAirX = player->qSpeedAirX;
        player->qSpeedAirX = (s16)((s32)(speedAirX + ((u32)speedAirX >> 0x1F)) >> 1);
        PlayerTag_AbortCharge(player);
        PlayerState_AssignHandler(player, Player_EnterCurledBounce);
        player->identityBits.launchedIntoAir = 0;
        newMoveState = player->moveState & ((u32)~MOVE_FLAG_DEAD);
        player->moveState = newMoveState;
        if (!(newMoveState & 4)) {
            Player_EnterCurledBounce(player);
        }
        playerIndex += 1;
    } while ((u32)playerIndex <= 1U);
    ScreenShake_Start(0x800U, 0x40U, 0U, -1U, 0x91U);
}

void Boss5_TakeHit(Boss5Chaser *boss)
{
    u8 oldHitPoints;
    u8 unusedU8;
    SpriteInstance *sprEggman = &boss->sprEggman;

    if (boss->invincibilityTimer == 0) {
        oldHitPoints = boss->hitPoints;
        if (oldHitPoints != 0) {
            boss->hitPoints = oldHitPoints - 1;
        }
        if (gStageData.difficulty == 0) {
            if (boss->hitPoints == 4) {
                MusManager_RequestSong(0x33);
            }
        } else if (boss->hitPoints == 3) {
            MusManager_RequestSong(0x33);
        }
        m4aSongNumStart(SFX_BOSS_HIT);
        BossCommon_PlayEggmanHitVoice();
        boss->invincibilityTimer = 0x7A;
        sprEggman->variant = 2;
        sprEggman->lastVariantId = -1;
        BossPalAnim_Create(ANIMATION_PALETTE_BOSS_5_A, 0, 0x7A, 0);
        BossPalAnim_Create(ANIMATION_PALETTE_BOSS_5_B, 0, 0x7A, 0);
        if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
            if (gStageData.playerIndex == 0) {
                if (boss->hitPoints != 0) {
                    MpSync_QueueBossEvent(3U, boss->hitPoints);
                }
            } else {
                MpSync_QueueBossEvent(4U, boss->hitPoints);
            }
        }
    }
}

void Boss5Platform_Create(s32 x, s32 y, Boss5Chaser *boss)
{
    Boss5Platform *platform = TASK_PAYLOAD(Tasks_Spawn(Boss5Platform_TaskStandable, sizeof(Boss5Platform), 0x2000U, 0U, NULL));
    SpriteInstance *s = &platform->s;
    platform->boss = boss;
    platform->qWorldX = Q(x);
    platform->qWorldY = Q(y);
    platform->qVelX = 0;
    platform->qVelY = 0;
    platform->standingPlayersMask = 0;
    platform->hasBeenStoodOn = 0;
    platform->isBlinking = 0;
    platform->playerPair[0] = boss->playerPair[0];
    platform->playerPair[1] = boss->playerPair[1];
    s->tiles = boss->platformTileBase;
    s->animId = ANIMATION_BOSS_5_FALLING_PLATFORM;
    s->variant = 0;
    s->oamOrderBits = 0x600;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0x1000;
    SpriteAnim_Step(s);
}

void Boss5Platform_TaskStandable(void)
{
    Boss5Platform *platform = TASK_PAYLOAD(gRunningTask);
    Boss5Chaser *chaser;
    PlayerActor *player;
    SpriteInstance *sprPlatform;
    u32 intangible;
    u32 collisionResult;
    u8 playerSlot;

    chaser = platform->boss;
    sprPlatform = &platform->s;
    if (chaser->worldShiftedThisFrame != 0) {
        platform->qWorldY += 0x20000;
    }
    playerSlot = 0;
    do {
        player = platform->playerPair[playerSlot];
        intangible = EntitiesManager_IsPlayerIntangible(player);
        if (intangible == 0) {
            collisionResult = Player_CollideSolidSprite(sprPlatform, (s32)platform->qWorldX >> 8, (s32)platform->qWorldY >> 8, player, (u8)intangible);
            if (0x10000 & collisionResult) {
                player->qWorldY += (s16)(collisionResult << 8);
                if ((gStageData.playerIndex == playerSlot)
                    && ((player->qSpeedGround != 0) || (player->qSpeedAirX != 0) || (player->qSpeedAirY != 0))) {
                    BIT_RAISE(platform->standingPlayersMask, playerSlot);
                    platform->hasBeenStoodOn = 1;
                }
            } else if (gStageData.playerIndex == playerSlot) {
                platform->standingPlayersMask &= ~(1 << playerSlot);
            }
        }
        playerSlot += 1;
    } while ((u32)playerSlot <= 1U);
    if ((u32)(((I(platform->qWorldY) - gCameraState.y) << 0x10) + 0xA00000) > 0x01680000U) {
        Tasks_Kill(gRunningTask);
        return;
    }
    if (((platform->standingPlayersMask == 0) && (platform->hasBeenStoodOn != 0)) || (chaser->hitPoints == 0)) {
        PlayerCollision_DetachFromSprite(sprPlatform, platform->playerPair[0]);
        PlayerCollision_DetachFromSprite(sprPlatform, platform->playerPair[1]);
        platform->hasBeenStoodOn = 0;
        gRunningTask->entryFn = (void (*)())Boss5Platform_TaskFalling;
        if (chaser->hitPoints == 0) {
            platform->isBlinking = 1;
        }
    }
    Boss5Platform_Display(platform);
}

void Boss5Platform_TaskFalling(void)
{
    Boss5Platform *platform = TASK_PAYLOAD(gRunningTask);
    Boss5Chaser *boss;
    SpriteInstance *sprCockpit;
    SpriteInstance *sprPlatform;
    s16 unusedS16;
    s32 unusedS32A;
    s32 unusedS32B;
    s32 unusedS32C;
    s32 unusedS32D;
    s8 unusedS8A;
    s8 unusedS8B;
    s8 unusedS8C;

    boss = platform->boss;
    sprCockpit = &boss->sprPod;
    sprPlatform = &platform->s;
    if (boss->worldShiftedThisFrame != 0) {
        platform->qWorldY += Q(0x200);
    }
    platform->qVelY += 0x20;
    platform->qWorldY += platform->qVelY;

    if ((sprCockpit->variant == 0) && (boss->invincibilityTimer == 0)) {
        if (boss->hitPoints != 0) {
            if (DBOX_OVERLAP(I(platform->qWorldX), I(platform->qWorldY), sprPlatform->hitboxSlots[0].bounds, I(boss->qWorldX + boss->hoverOffsetX),
                             I(boss->qWorldY), sprCockpit->hitboxSlots[0].bounds)) {
                platform->qVelY *= -1;
                if (platform->qWorldX < (boss->qWorldX + boss->hoverOffsetX)) {
                    platform->qVelX = -0x180;
                } else {
                    platform->qVelX = +0x180;
                }
                platform->knockedAwayTimer = 0x1E;
                gRunningTask->entryFn = Boss5Platform_TaskKnockedAway;
                if (boss->isInvulnerable == 0) {
                    Boss5_TakeHit(boss);
                }
            }
        }
    }
    if ((u32)(((I(platform->qWorldY) - gCameraState.y) << 0x10) + 0xA00000) > 0x01680000U) {
        Tasks_Kill(gRunningTask);
        return;
    }
    Boss5Platform_Display(platform);
}

void Boss5Platform_TaskKnockedAway(void)
{
    Boss5Platform *platform = TASK_PAYLOAD(gRunningTask);
    s16 screenY;

    if (platform->boss->worldShiftedThisFrame != 0) {
        platform->qWorldY += Q(0x200);
    }
    platform->qVelY += 0x20;
    platform->qWorldX += platform->qVelX;
    platform->qWorldY += platform->qVelY;
    platform->knockedAwayTimer -= 1;

    screenY = I(platform->qWorldY) - gCameraState.y;
    if ((screenY < -160) || screenY > 200) {
        Tasks_Kill(gRunningTask);
        return;
    }
    if (!(platform->knockedAwayTimer & 2)) {
        Boss5Platform_Display(platform);
    }
}

void Boss5Platform_Display(Boss5Platform *platform)
{
    SpriteInstance *s = &platform->s;
    s32 screenX;

    if (platform->hasBeenStoodOn != 0) {
        screenX = I(platform->qWorldX) - gCameraState.x;
        s->x = screenX;
        if (gStageData.timer & 2) {
            s->x = screenX + 1;
        } else {
            s->x = screenX - 1;
        }
    } else {
        s->x = I(platform->qWorldX) - gCameraState.x;
    }
    s->y = I(platform->qWorldY) - gCameraState.y;
    if ((platform->isBlinking == 0) || !(gStageData.timer & 2)) {
        SpriteDraw_Emit(s);
    }
}

// TODO: Fake-match
void Boss5_HandleCoopEvent(u8 *eventData, s16 senderIndex)
{
    Boss5Chaser *boss = TASK_PAYLOAD(gStageData.bossTask);
#ifndef NON_MATCHING
    register s32 val asm("r2") = eventData[2];
    register s32 eventType asm("r1") = 0x7F & val;
    register u32 hitPointsArg asm("r0");
#else
    s32 val = eventData[2];
    s32 eventType = 0x7F & val;
    u32 hitPointsArg;
#endif
    val = (eventData[3] | (eventData[4] << 8));

    switch (eventType) {
        case 1: {
            boss->hitPoints = 0U;
            Boss5_FreezePlayersForDefeat(boss);
            gStageData.bossTask->entryFn = Boss5_TaskBeginDefeat;
        } break;

        case 3:
        case 4: {
            eventType = boss->hitPoints;
            hitPointsArg = (val << 24);
            hitPointsArg >>= 24;
            if (eventType != hitPointsArg) {
                Boss5_TakeHit(boss);
            }
        } break;
    }
}

void Boss5_TaskSelectIntro(void)
{
    Boss5Chaser *boss = TASK_PAYLOAD(gRunningTask);

    if (*boss->bossPhase == 3) {
        Tasks_Kill(gRunningTask);
        return;
    }

    if (BossCommon_BeginCoopRegroup()) {
        gRunningTask->entryFn = Boss5_TaskAwaitCoopSync;
    } else {
        gRunningTask->entryFn = Boss5_TaskAwaitPlayers;
    }

    Boss5_RenderParts(boss);
}

void Boss5_TaskAwaitCoopSync(void)
{
    Boss5Chaser *boss = TASK_PAYLOAD(gRunningTask);

    if (*boss->bossPhase == 3) {
        Tasks_Kill(gRunningTask);
        return;
    }
    Boss5_RenderParts(boss);

    if ((*boss->bossPhase == 2) && (BossCommon_PollCoopRegroup())) {
        gRunningTask->entryFn = Boss5_TaskAwaitPlayers;
    }
}

void Boss5_TaskBeginDefeat(void)
{
    Boss5Chaser *boss = TASK_PAYLOAD(gRunningTask);

    boss->subState = 0;
    boss->subStateTimer = 1;
    boss->phaseTimer = 0;

    gRunningTask->entryFn = Boss5_TaskDefeated;

    boss->playerPair[0]->moveState |= MOVE_FLAG_IGNORE_INPUT;
    boss->playerPair[1]->moveState |= MOVE_FLAG_IGNORE_INPUT;

    Boss5_RenderParts(boss);
}

void Boss5_TaskCoopClientDefeated(void)
{
    Boss5Chaser *boss = TASK_PAYLOAD(gRunningTask);

    boss->playerPair[0]->moveState |= MOVE_FLAG_IGNORE_INPUT;
    boss->playerPair[1]->moveState |= MOVE_FLAG_IGNORE_INPUT;

    Boss5_RenderParts(boss);
}

void Boss5_OnDestroy(TaskNode *t)
{
    Boss5Chaser *boss = TASK_PAYLOAD(t);

    if (boss->platformTileBase != NULL) {
        VramHeap_Release(boss->platformTileBase);
        boss->platformTileBase = NULL;
    }
}

void Boss5_HurtPlayerOnBody(Boss5Chaser *boss, PlayerActor *inPlayer)
{
    if (EntitiesManager_IsPlayerOutOfLocalPlay(inPlayer) == 0) {
        SpriteInstance *s = &boss->sprCogs[0];
        Player_HurtOnSpriteHitbox(s, I(boss->qWorldX) - 120, I(boss->qWorldY), 0, inPlayer);
        s = &boss->sprCogs[1];
        Player_HurtOnSpriteHitbox(s, I(boss->qWorldX) + 120, I(boss->qWorldY), 0, inPlayer);
        s = &boss->sprPod;
        Player_HurtOnSpriteHitbox(s, I(boss->qWorldX + boss->hoverOffsetX), I(boss->qWorldY), 0, inPlayer);
    }
}

void Boss5_HurtPlayerOnMace(PlayerActor *p)
{
    s32 unusedS32;
    u16 unusedU16;
    u8 nodeIndex;
    Boss5Chaser *taskBoss = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &taskBoss->sprFlail;

    if (EntitiesManager_IsPlayerOutOfLocalPlay(p) == 0) {
        Player_HurtOnSpriteHitbox(s, I(taskBoss->qMaceX), I(taskBoss->qMaceY), 0, p);

        s = &taskBoss->sprFlailLink;
        for (nodeIndex = 0; nodeIndex < 8; nodeIndex++) {
            Player_HurtOnSpriteHitbox(s, I(taskBoss->qMaceChainPos[nodeIndex].x), I(taskBoss->qMaceChainPos[nodeIndex].y), 0, p);
        }
    }
}

void Boss5_SpawnPlatformIfNeeded(Boss5Chaser *boss)
{
    if (boss->nextPlatformY > (s32)gCameraState.y) {
        Boss5Platform_Create(kBoss5PlatformSpawnTable[boss->nextPlatformIndex][0], boss->nextPlatformY, boss);
        boss->nextPlatformY += kBoss5PlatformSpawnTable[boss->nextPlatformIndex][1];

        if (++boss->nextPlatformIndex > 0x10U) {
            boss->nextPlatformIndex = 0;
        }
    }
}

void Boss5_UpdateHover(Boss5Chaser *boss)
{
    if (boss->sprPod.variant == 0) {
        boss->hoverPhase = ((s32)((9 - boss->hitPoints) * 3) >> 1) + (u16)boss->hoverPhase;
        boss->hoverOffsetX = (s16)((s32)(SIN(boss->hoverPhase & 0x3FF) * 0x1F) >> 5);
    }
}

void Boss5_UpdateCameraBounds(Boss5Chaser *boss)
{
    s32 bossScreenY;
    s32 unusedS32;

    bossScreenY = (s32)boss->qWorldY >> 8;
    if (bossScreenY > 0x513) {
        gCameraState.limitTop = bossScreenY - 160;
    } else {
        gCameraState.limitTop = bossScreenY - 180;
    }
    gCameraState.limitBottom = I(boss->qWorldY) + 20;
}
