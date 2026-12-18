#include "global.h"
#include "core.h"
#include "trig.h"
#include "mp_link_sync.h"
#include "lib/m4a/m4a.h"
#include "malloc_vram.h"
#include "game/math.h"
#include "game/sa3/bosses/eggman_escape.h"
#include "game/sa3/stage/stage.h"
#include "game/shared/stage/music_manager.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/shared/stage/screen_shake.h"
#include "game/bosses.h"
#include "constants/animations.h"
#include "constants/move_states.h"
#include "constants/songs.h"

typedef struct {
    /* 0x000 */ s32 qWorldX;
    /* 0x004 */ s32 qWorldY;
    /* 0x004 */ s16 qFallSpeedX;
    /* 0x004 */ s16 qFallSpeedY;
    /* 0x00C */ PointS16 hoverOffset;
    /* 0x010 */ PointS16 hoverTrail[8]; // same type as unkC!
    /* 0x030 */ u8 *bossPhase;
    /* 0x034 */ s16 *platformCommands[2];
    /* 0x058 */ u8 trailIndex;
    /* 0x058 */ u8 lives;
    /* 0x058 */ s16 invincibilityTimer;
    /* 0x058 */ u8 fightStarted;
    /* 0x030 */ u8 pad41[0x3];
    /* 0x058 */ u16 stateTimer;
    /* 0x058 */ u16 ballRecoilTimer;
    /* 0x058 */ u16 ballLaunchTimer;
    /* 0x058 */ u16 hoverPhase;
    /* 0x04C */ u8 *tilePoolDebris;
    /* 0x050 */ u8 *tilePoolBody;
    /* 0x054 */ u8 *tilePoolBall;
    /* 0x058 */ s16 hosePhase;
    /* 0x05A */ u16 hoseAngle;
    /* 0x05C */ s16 debrisAngles[4];
    /* 0x064 */ s32 defeatCameraMaxY;
    /* 0x068 */ PlayerActor *playerPair[2];
    /* 0x070 */ SpriteInstance sprPod;
    /* 0x098 */ SpriteInstance sprHose;
    /* 0x0C0 */ SpriteInstance sprGemerlBust;
    /* 0x0E8 */ SpriteInstance sprShield;
    /* 0x0E8 */ SpriteInstance sprEggman;
    /* 0x0E8 */ SpriteInstance sprPilotAlt;
    /* 0x160 */ SpriteAffineParams tfPod;
} Boss6Pinball; /* 0x16C */

typedef struct {
    /* 0x00 */ Boss6Pinball *boss;
    /* 0x04 */ s32 qX;
    /* 0x08 */ s32 qY;
    /* 0x0C */ s16 qSpeedX;
    /* 0x0C */ s16 qSpeedY;
    /* 0x10 */ s32 speed;
    /* 0x14 */ u16 angle;
    /* 0x16 */ s16 pad16;
    /* 0x18 */ u8 launchTimer;
    /* 0x19 */ u8 bounceCount;
    /* 0x1A */ u8 hitByPlayer;
    /* 0x1B */ u8 cooldownTimer;
    /* 0x1C */ SpriteInstance s;
    /* 0x44 */ PlayerActor *playerPair[2];
} Boss6Ball; /* 0x4C */

typedef struct {
    /* 0x00 */ Boss6Pinball *boss;
    /* 0x04 */ s32 qHomeX;
    /* 0x08 */ s32 qHomeY;
    /* 0x0C */ s32 qX;
    /* 0x10 */ s32 qY;
    /* 0x14 */ s16 reserved14;
    /* 0x16 */ s16 reserved16;
    /* 0x18 */ PlayerActor *playerPair[SOLO_TEAM_SIZE];
    /* 0x1C */ u8 riderMask;
    /* 0x1C */ u8 pad21;
    /* 0x1C */ u8 pad22[2];
    /* 0x1C */ u16 command;
    /* 0x1C */ u16 sinkDelay;
    /* 0x28 */ SpriteInstance s;
} Boss6RidePlatform; /* 0x50 */

TaskNode *Boss6_Create(u8 *bossPhase, s32 worldX, s32 worldY);
void Boss6_TaskIntroWaitCutscene(void);
void Boss6_TaskIntroWaitDrop(void);
void Boss6_TaskIntroWaitBothPlayers(void);
void Boss6_TaskIntroLockCamera(void);
void Boss6_TaskIntroTaunt(void);
void Boss6_TaskFight(void);
void Boss6_TaskDefeatStart(void);
void Boss6_TaskDefeatFall(void);
void Boss6_TaskDefeatExplode(void);
void Boss6_TaskDefeatRelease(void);
void Boss6Ball_TaskFly(void);
void Boss6Platform_TaskUpdate(void);
void Boss6_TaskSelectIntro(void);
void Boss6_TaskAwaitHostDefeat(void);
void Boss6Ball_TaskFall(void);
void Boss6_UpdateHover(Boss6Pinball *boss);
void Boss6_RenderParts(Boss6Pinball *boss);
void Boss6Ball_CollidePlayer(Boss6Ball *ball, PlayerActor *inPlayer);
void Boss6Ball_Create(Boss6Pinball *boss);
void Boss6_TakeHit(Boss6Pinball *boss);
void Boss6Platform_Create(s32 param0, s32 param1, Boss6Pinball *boss, bool8 param3);
void Boss6_HandleLinkMessage(u8 *data);
void Boss6_RecordTrail(Boss6Pinball *boss);
void Boss6_UpdateHoseSway(Boss6Pinball *boss);
void Boss6_CollidePlayerWithCockpit(Boss6Pinball *boss, PlayerActor *inPlayer);
void Boss6_OnDestroy(struct TaskNode *t);
void Boss6Platform_OnDestroy(struct TaskNode *t);
static void Boss6Platform_Render(Boss6RidePlatform *platform);
void Boss6Ball_Render(Boss6Ball *ball);
void Boss6_BeginDefeat(Boss6Pinball *boss);

extern void EggmanEscape_Create(s32 *, NoArgCallback);
extern void BossCommon_ReleasePlayers(void);

extern s16 kBoss6BallLaunchDelays[10];

static inline void Boss6_BeginDefeatInline(Boss6Pinball *boss)
{
    boss->stateTimer = 0x12C;
    boss->debrisAngles[0] = 0;
    boss->debrisAngles[1] = 0;
    boss->debrisAngles[2] = 0x200;
    boss->debrisAngles[3] = 0x200;
    boss->playerPair[0]->moveState |= MOVE_FLAG_IGNORE_INPUT;
    boss->playerPair[1]->moveState |= MOVE_FLAG_IGNORE_INPUT;
}

TaskNode *Boss6_Create(u8 *bossPhase, s32 worldX, s32 worldY)
{
    s16 *unusedS16Ptr;
    s8 *unusedS8Ptr;
    s8 unusedS8;
    u8 *vram;
    u8 trailIndex;
    TaskNode *t = Tasks_Spawn(Boss6_TaskSelectIntro, sizeof(Boss6Pinball), 0x2100U, 0U, Boss6_OnDestroy);
    Boss6Pinball *boss = TASK_PAYLOAD(t);
    SpriteInstance *spr70;
    SpriteInstance *spr98;
    SpriteInstance *sprGemerlHead;
    SpriteInstance *s;
    SpriteInstance *sprEggman;
    SpriteInstance *sprEggman2;
    SpriteAffineParams *tf;
    gStageData.bossTask = t;
    boss->qWorldX = Q(worldX + 4);
    boss->qWorldY = Q(worldY) + Q(182);
    boss->hoverOffset.x = 0;
    boss->hoverOffset.y = 0;
    boss->stateTimer = 0;
    boss->hoverPhase = 0;
    if (gStageData.difficulty == 0) {
        boss->lives = 8;
    } else {
        boss->lives = 6;
    }
    boss->bossPhase = bossPhase;
    boss->invincibilityTimer = 0;
    boss->hosePhase = 0;
    boss->hoseAngle = 0;
    boss->ballLaunchTimer = 0;
    boss->ballRecoilTimer = 0;
    boss->playerPair[0] = gPlayers;
    boss->playerPair[1] = &gPlayers[gPlayers->identityBits.partnerIndex];
    boss->trailIndex = 0;
    boss->fightStarted = 0;

    for (trailIndex = 0; trailIndex < ARRAY_COUNT(boss->hoverTrail); trailIndex++) {
        boss->hoverTrail[trailIndex] = boss->hoverOffset;
    }

    boss->tilePoolDebris = VramHeap_Acquire(116);
    boss->tilePoolBody = VramHeap_Acquire(20);
    boss->tilePoolBall = VramHeap_Acquire(4);
    vram = VramHeap_Acquire(108);

    s = &boss->sprPod;
    s->tiles = vram;
    s->animId = ANIMATION_BOSS_6_COCKPIT;
    s->variant = 0;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(17);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0;
    SpriteAnim_Step(s);
    vram += 0x800;

    s = &boss->sprHose;
    s->tiles = vram;
    s->animId = ANIMATION_BOSS_6_HOSE;
    s->variant = 0;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(18);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0x20;
    SpriteAnim_Step(s);
    vram += 0x200;

    s = &boss->sprGemerlBust;
    s->tiles = vram;
    s->animId = ANIMATION_BOSS_6_GEMERL;
    s->variant = 0;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(15);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0;
    SpriteAnim_Step(s);
    vram += 0x200;

    s = &boss->sprShield;
    s->tiles = vram;
    s->animId = ANIMATION_BOSS_6_SHIELDING;
    s->variant = 0;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(14);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0;
    SpriteAnim_Step(s);
    vram += 0x80;

    s = &boss->sprEggman;
    s->tiles = vram;
    s->animId = ANIMATION_BOSS_6_EGGMAN;
    s->variant = 0;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(13);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0;
    SpriteAnim_Step(s);
    vram += 0x100;

    // TODO: This 2nd Eggman sprite seems entirely redundant?
    s = &boss->sprPilotAlt;
    s->tiles = vram;
    s->animId = ANIMATION_BOSS_6_EGGMAN;
    s->variant = 0;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(13);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0;
    SpriteAnim_Step(s);
    vram += 0x100;

    tf = &boss->tfPod;
    tf->qScaleX = 0x100;
    tf->qScaleY = 0x100;
    tf->x = 0;
    tf->y = 0;
    tf->rotation = 0;
    Boss6Platform_Create(1368, 293, boss, 0);
    Boss6Platform_Create(1608, 293, boss, 1);
    BossCommon_SeedCoopRandom();
    return t;
}

// TODO: Fake-match!
void Boss6_TaskIntroWaitCutscene(void)
{
    Boss6Pinball *boss = TASK_PAYLOAD(gRunningTask);
    s32 limitX;
    PlayerActor *p = &gPlayers[gStageData.playerIndex];
    s32 playerX = I(p->qWorldX);
#ifndef NON_MATCHING
    register struct CameraState *cam asm("r4") = &gCameraState;
#else
    struct CameraState *cam = &gCameraState;
#endif
    limitX = cam->limitLeft + 0x30;
    if ((playerX <= limitX) || (limitX = cam->maxX - 0x30, (playerX >= limitX))) {
        p->qWorldX = limitX << 8;
        p->qSpeedAirX = 0;
    }
    if (*boss->bossPhase == 3) {
        Tasks_Kill(gRunningTask);
        return;
    }
    Boss6_RenderParts(boss);
    if ((*boss->bossPhase == 2) && BossCommon_PollCoopRegroup()) {
        gRunningTask->entryFn = Boss6_TaskIntroWaitDrop;
    }
}

void Boss6_TaskIntroWaitDrop(void)
{
    Boss6Pinball *boss = TASK_PAYLOAD(gRunningTask);
    PlayerActor *p;
    s32 playerX;
    s32 limitX;

    p = &gPlayers[gStageData.playerIndex];
    playerX = I(p->qWorldX);
    limitX = gCameraState.limitLeft + 0x30;
    if ((playerX <= limitX) || (limitX = gCameraState.maxX - 0x30, (playerX >= limitX))) {
        p->qWorldX = limitX << 8;
        p->qSpeedAirX = 0;
    }
    if (*boss->bossPhase == 3) {
        Tasks_Kill(gRunningTask);
        return;
    }
    Boss6_RenderParts(boss);
    if ((*boss->bossPhase == 2) && ((s32)p->qWorldY > 0xF000)) {
        BossCommon_BeginCoopRegroup();
        gRunningTask->entryFn = Boss6_TaskIntroWaitBothPlayers;
    }
}

void Boss6_TaskIntroWaitBothPlayers(void)
{
    Boss6Pinball *boss = TASK_PAYLOAD(gRunningTask);
    PlayerActor *p;
    PlayerActor *partner;
    s32 playerX;
    s32 limitX;

    p = PLAYER_FROM_SLOT_B(PLAYER_SLOT_A);
    partner = PLAYER_FROM_SLOT_B(PLAYER_SLOT_B);
    playerX = (s32)p->qWorldX >> 8;
    limitX = gCameraState.limitLeft + 0x30;
    if ((playerX <= limitX) || (limitX = gCameraState.maxX - 0x30, (playerX >= limitX))) {
        p->qWorldX = limitX << 8;
        p->qSpeedAirX = 0;
    }
    Boss6_RenderParts(boss);
    if (((s32)p->qWorldY > Q(240)) && ((s32)partner->qWorldY > Q(240))) {
        gRunningTask->entryFn = (void (*)())Boss6_TaskIntroLockCamera;
    }
}

void Boss6_TaskIntroLockCamera(void)
{
    Boss6Pinball *boss = TASK_PAYLOAD(gRunningTask);
    PlayerActor *player;
    s32 playerX;
    s32 limitX;

    player = &gPlayers[gStageData.playerIndex];
    playerX = (s32)player->qWorldX >> 8;
    limitX = gCameraState.limitLeft + 0x30;
    if ((playerX <= limitX) || (limitX = gCameraState.maxX - 0x30, (playerX >= limitX))) {
        player->qWorldX = limitX << 8;
        player->qSpeedAirX = 0;
    }
    Boss6_RenderParts(boss);
    if (player->qWorldY > 0xF000) {
        gCameraState.limitTop = 0xB8;
        gCameraState.limitBottom = gCameraState.limitTop + DISPLAY_HEIGHT;
        gCameraState.limitLeft -= 0x10;
        gCameraState.maxX += 0x10;
        boss->defeatCameraMaxY = 0x158;
        MusManager_RequestSong(BGM_VS_BOSS);
        gRunningTask->entryFn = (void (*)())Boss6_TaskIntroTaunt;
    }
}

void Boss6_TaskIntroTaunt(void)
{
    Boss6Pinball *boss = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &boss->sprEggman;

    boss->stateTimer += 1;

    switch (boss->stateTimer) { /* irregular */
        case 60:
            s->animId = ANIMATION_BOSS_6_EGGMAN;
            s->variant = 1;
            break;
        case 120:
            s->animId = ANIMATION_BOSS_6_EGGMAN;
            s->variant = 0;
            break;
        case 180:
            boss->stateTimer = 0U;
            boss->fightStarted = 1;
            BossCommon_ResetCoopSync();
            gRunningTask->entryFn = Boss6_TaskFight;
            break;
    }
    Boss6_RenderParts(boss);
}

void Boss6_TaskFight(void)
{
    Boss6Pinball *boss = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &boss->sprEggman;

    boss->stateTimer += 1;

    if (boss->invincibilityTimer != 0) {
        if (--boss->invincibilityTimer == 0) {
            s->variant = 0;
            s->lastVariantId = -1;
        }
    }

    if (boss->ballRecoilTimer != 0) {
        boss->ballRecoilTimer -= 1;
    } else if (boss->ballLaunchTimer != 0) {
        boss->ballLaunchTimer -= 1;
    }

    if (boss->ballLaunchTimer == 0) {
        Boss6Ball_Create(boss);
        boss->ballRecoilTimer = 0x14U;
        boss->ballLaunchTimer = kBoss6BallLaunchDelays[boss->lives];
        m4aSongNumStart(SFX_BOSS6_FIGHT);
    }

    if (boss->invincibilityTimer < 0x96) {
        Boss6_UpdateHover(boss);
    }

    if (boss->lives == 0) {
        if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
            if (gStageData.playerIndex != 0) {
                gRunningTask->entryFn = Boss6_TaskAwaitHostDefeat;
            } else {
                MpSync_QueueBossEvent(1U, 0);
                Boss6_BeginDefeat(boss);
                gRunningTask->entryFn = Boss6_TaskDefeatStart;
            }
        } else {
            Boss6_BeginDefeat(boss);
            gRunningTask->entryFn = Boss6_TaskDefeatStart;
        }
    }
    Boss6_RecordTrail(boss);
    Boss6_RenderParts(boss);
}

void Boss6_TaskDefeatStart(void)
{
    Boss6Pinball *boss = TASK_PAYLOAD(gRunningTask);
    PlayerActor *unusedPlayerA;
    PlayerActor *unusedPlayerB;
    s32 val;

    boss->qWorldX += boss->hoverOffset.x;
    boss->qWorldY += boss->hoverOffset.y;
    boss->hoverOffset.x = 0;
    boss->hoverOffset.y = 0;
    boss->qFallSpeedX = (-((boss->hoverTrail[boss->trailIndex].x - boss->hoverTrail[(boss->trailIndex - 1) & 7].x) >> 2));
    boss->qFallSpeedY = -Q(8);
    boss->stateTimer = 0xB4;
    gCameraState.limitBottom = boss->defeatCameraMaxY;
    *boss->platformCommands[0] = 1000;
    *boss->platformCommands[1] = 1000;
    m4aSongNumStart(SFX_BOSS_EXPLOSION);
    gRunningTask->entryFn = Boss6_TaskDefeatFall;
    boss->playerPair[0]->moveState |= MOVE_FLAG_IGNORE_INPUT;
    boss->playerPair[1]->moveState |= MOVE_FLAG_IGNORE_INPUT;
    Boss6_RenderParts(boss);
}

void Boss6_TaskDefeatFall(void)
{
    Boss6Pinball *boss = TASK_PAYLOAD(gRunningTask);
    u16 particleAngle;
    s16 worldX;
    s16 worldY;
    u8 ringIndex;

    boss->qFallSpeedY += 0x20;
    boss->qWorldX += boss->qFallSpeedX;
    boss->qWorldY += boss->qFallSpeedY;
    if ((boss->qWorldX <= Q(0x578)) && (boss->qFallSpeedX < 0)) {
        boss->qWorldX = Q(0x578);
        boss->qFallSpeedX *= -1;
    } else if ((boss->qWorldX >= Q(0x622)) && (boss->qFallSpeedX > 0)) {
        boss->qWorldX = Q(0x622);
        boss->qFallSpeedX *= -1;
    }
    worldX = I(boss->qWorldX);
    worldY = I(boss->qWorldY);

#ifndef NON_MATCHING // TODO: Fake-match
    asm("" :: "r"(worldY), "r"(worldY));
#endif
    if (1 & boss->stateTimer) {
        ringIndex = 0;
    } else {
        ringIndex = 1;
    }
    for (; ringIndex < 4; ringIndex += 2) {
        s32 y, x;
        u16 *unk5C = (u16 *)boss->debrisAngles;
        u16 *ptr = &unk5C[ringIndex];
#ifndef NON_MATCHING // TODO: Fake-match
        u16 v = *ptr;
        u32 mask;
        u16 *p2;
        asm("" :: "r"(v), "r"(ptr));
        if (ringIndex & 1) {
            asm("add r1, %0, #0\n\tsub r1, #0x3e" :: "r"(v) : "r1");
        } else {
            asm("add r1, %0, #0\n\tadd r1, #0x3e" :: "r"(v) : "r1");
        }
        mask = 0x3FF;
        asm("" :: "r"(mask) : "r2");
        asm("and r1, %0\n\t"
            "strh r1, [%1]"
            :
            : "r"(mask), "r"(ptr)
            : "r1", "memory");
        asm("add %0, %1, %2" : "=r"(p2) : "r"(unk5C), "r"(ringIndex * 2));
        particleAngle = *p2;
#else
        *ptr = (*ptr + ((ringIndex & 1) ? -0x3E : 0x3E)) & 0x3FF;
        particleAngle = unk5C[ringIndex];
#endif
        y = (SIN(particleAngle) * 5) >> 0xC;
        x = (COS(particleAngle) * 5) >> 0xC;
#ifndef NON_MATCHING // TODO: Fake-match
        {
            s32 ax = worldX + x;
            s32 ay = worldY + y;
            BossParticle_Create(7U, ax, ay, 0x200, particleAngle, 0x14U, 0, boss->tilePoolDebris);
        }
#else
        BossParticle_Create(7U, (s16)(worldX + x), (s16)(worldY + y), 0x200, particleAngle, 0x14U, 0, boss->tilePoolDebris);
#endif
    }
    if (!(0x3F & boss->stateTimer)) {
        m4aSongNumStart(SFX_BOSS_EXPLOSION);
    }

    if ((--boss->stateTimer == 0) || (worldY > 0x01CC)) {
        VramHeap_Release(boss->sprPod.tiles);
        boss->sprPod.tiles = NULL;
        m4aSongNumStart(SFX_BOSS_EXPLOSION);
        boss->stateTimer = 0x12C;
        gRunningTask->entryFn = Boss6_TaskDefeatExplode;
        return;
    }

    boss->playerPair[0]->moveState |= MOVE_FLAG_IGNORE_INPUT;
    boss->playerPair[1]->moveState |= MOVE_FLAG_IGNORE_INPUT;

    Boss6_RecordTrail(boss);
    Boss6_RenderParts(boss);
}

void Boss6_TaskDefeatExplode(void)
{
    u16 debrisAngle;
    u32 debrisRadius;
    Boss6Pinball *boss = TASK_PAYLOAD(gRunningTask);

    if (boss->stateTimer != 0) {
        boss->stateTimer -= 1;

        if (boss->stateTimer == 240) {
            ScreenShake_Start(0x800U, 8U, 0U, -1U, 0x91);
            m4aSongNumStart(SFX_BOSS_EXPLOSION);
        }
        if (boss->stateTimer <= 0xEFU) {
            if (boss->stateTimer & 1) {
                u16 a3;
                u32 x, y;
                debrisAngle = LCG_NEXT_U32() % 256u;
                debrisAngle += 0x280;
                debrisRadius = (u32)LCG_NEXT_U32() % 48U;
                a3 = (debrisRadius & 3) << 8;
                x = (u32)(COS(debrisAngle) * debrisRadius);
                y = (u32)(SIN(debrisAngle) * debrisRadius);
                BossParticle_Create(7U, (s16)((x >> 14) + 0x5D0), (s16)((y >> 14) + 0x170), a3 | 0x400, (u16)debrisAngle, 0x14U, 0, boss->tilePoolDebris);
            }
            if (!(boss->stateTimer & 0x3F)) {
                m4aSongNumStart(SFX_BOSS_EXPLOSION);
            }
        }
    } else {
        gRunningTask->entryFn = Boss6_TaskDefeatRelease;
    }
}

void Boss6_TaskDefeatRelease(void)
{
    s32 sp[4];
    u16 unusedU16;
    u8 unusedU8;
    Boss6Pinball *boss = TASK_PAYLOAD(gRunningTask);
    PlayerActor *p = boss->playerPair[0];

    switch (boss->stateTimer) { /* irregular */
        case 0: {
            sp[0] = ((s32)boss->qWorldX >> 8);
            sp[1] = (((s32)boss->qWorldY >> 8) - 0x20);
            sp[2] = ((s32)boss->qWorldX >> 8);
            sp[3] = ((s32)boss->qWorldY >> 8);
            EggmanEscape_Create(sp, BossCommon_ReleasePlayers);
            boss->stateTimer = 1;
        } break;

        case 1: {
            if (!(p->moveState & MOVE_FLAG_IGNORE_INPUT)) {
                *boss->bossPhase = 0;
                *boss->platformCommands[0] = 10;
                *boss->platformCommands[1] = 10;
                boss->stateTimer = 100;
            }
        } break;
    }
}

void Boss6_UpdateHover(Boss6Pinball *boss)
{
    s32 unusedS32;

    if (boss->ballRecoilTimer == 0) {
        Boss6_UpdateHoseSway(boss);
        boss->hoverPhase += 3;
        boss->hoverOffset.x = ((SIN(boss->hoverPhase & 0x3FF) * 0x1F) >> 5);
        boss->hoverOffset.y = 0;
        return;
    }

    boss->hoverOffset.y = (kTrigSineSamples[(u32)((u16)boss->hoverPhase << 0x14) >> 0x16] * 5) >> 6;
    boss->hoverOffset.y += SIN(boss->ballRecoilTimer * 12) >> 0x4;
}

void Boss6_RenderParts(Boss6Pinball *boss)
{
    s32 trailSlots[2];
    s32 hoseOffset;
    u16 hoseRotation;
    s32 sinVal, cosVal;
    SpriteInstance *part = &boss->sprPod;
    SpriteAffineParams *tf = &boss->tfPod;
    trailSlots[0] = (s32)boss->trailIndex;
    part->x = I((boss->qWorldX + boss->hoverOffset.x)) - gCameraState.x;
    part->y = I((boss->qWorldY + boss->hoverOffset.y)) - gCameraState.y;
    SpriteAnim_Step(part);
    SpriteDraw_Emit(part);

    part = &boss->sprGemerlBust;
    part->x = I((boss->qWorldX + boss->hoverOffset.x)) - gCameraState.x;
    part->y = I((boss->qWorldY + boss->hoverOffset.y)) - gCameraState.y;
    SpriteAnim_Step(part);
    SpriteDraw_Emit(part);

    part = &boss->sprEggman;
    part->x = I((boss->qWorldX + boss->hoverOffset.x)) - gCameraState.x;
    part->y = I((boss->qWorldY + boss->hoverOffset.y)) - gCameraState.y;
    SpriteAnim_Step(part);
    SpriteDraw_Emit(part);

    hoseRotation = ((u16)boss->hoseAngle - Q(1)) & 0x3FF;
    sinVal = SIN(hoseRotation);
    cosVal = COS(hoseRotation);
    hoseOffset = (s32)((u16)SIN(boss->ballRecoilTimer * 12) << 0x10) >> 0x1B;
    part = &boss->sprHose;
    part->x = I(boss->qWorldX + boss->hoverOffset.x) - gCameraState.x;
    {
        s32 y = I(boss->qWorldY + boss->hoverOffset.y) - gCameraState.y;
        part->x = part->x - ((s32)(hoseOffset * cosVal) >> 0xE);
        part->y = y - ((s32)(hoseOffset * sinVal) >> 0xE);
    }
    part->frameFlags = (gAffineSlotNext++ | 0x20);
    tf->x = part->x;
    tf->y = part->y;
    tf->rotation = hoseRotation;
    SpriteAnim_Step(part);
    SpriteXform_Apply(part, tf);
    SpriteDraw_Emit(part);

    part = &boss->sprShield;
    trailSlots[1] = trailSlots[0] * 4;
    part->x = I(boss->qWorldX + boss->hoverTrail[trailSlots[0]].x) - gCameraState.x;
    part->y = I(boss->qWorldY + boss->hoverTrail[trailSlots[0]].y) - gCameraState.y;
    SpriteAnim_Step(part);
    part->frameFlags &= ~0x400;
    SpriteDraw_Emit(part);
    part->frameFlags |= 0x400;
    SpriteDraw_Emit(part);
}

void Boss6Ball_Create(Boss6Pinball *boss)
{
    u16 unusedU16;
    s32 sinVal;
    s32 cosVal;
    s32 launchSpeed;
    Boss6Ball *ball = TASK_PAYLOAD(Tasks_Spawn(Boss6Ball_TaskFly, sizeof(Boss6Ball), 0x2000U, 0U, NULL));
    SpriteInstance *s = &ball->s;
    u16 a = (boss->hoseAngle - Q(1)) & 0x3FF;
    sinVal = SIN(a);
    cosVal = COS(a);
    launchSpeed = 65 - boss->lives;
    ball->boss = boss;
    ball->qX = boss->qWorldX + boss->hoverOffset.x + (cosVal >> 1);
    ball->qY = boss->qWorldY + boss->hoverOffset.y + (sinVal >> 1);
    ball->qSpeedX = I(launchSpeed * cosVal);
    ball->qSpeedY = I(launchSpeed * sinVal);
    ball->speed = launchSpeed;
    ball->angle = a;
    ball->launchTimer = 0xC;
    ball->bounceCount = 0;
    ball->hitByPlayer = 0;
    ball->cooldownTimer = 0;
    ball->playerPair[0] = boss->playerPair[0];
    ball->playerPair[1] = boss->playerPair[1];
    s->tiles = boss->tilePoolBody;
    s->animId = ANIMATION_BOSS_6_BALL;
    s->variant = 0;
    s->oamOrderBits = 0x400;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0x1000;
    SpriteAnim_Step(s);
}

void Boss6Ball_TaskFly(void)
{
    Boss6Pinball *owner;
    SpriteInstance *sprBall;
    SpriteInstance *bossSprite;
    s32 unusedS32A;
    s32 unusedS32B;
    s32 unusedS32C;
    s32 unusedS32D;
    s32 unusedS32E;
    s32 unusedS32F;
    s8 unusedS8A;
    s8 unusedS8B;
    s8 unusedS8C;
    s8 unusedS8D;
    s32 bounced = 0;
    Boss6Ball *ball = TASK_PAYLOAD(gRunningTask);

    owner = ball->boss;
    sprBall = &ball->s;
    bossSprite = &owner->sprPod;
    if ((s8)ball->launchTimer != 0) {
        ball->launchTimer -= 1;
        ball->speed -= 4;
        ball->qSpeedX = (ball->speed * COS(ball->angle)) >> 8;
        ball->qSpeedY = (ball->speed * SIN(ball->angle)) >> 8;
    }

    ball->qX += ball->qSpeedX;
    ball->qY += ball->qSpeedY;
    if ((ball->qX <= Q(0x544)) && (ball->qSpeedX < 0)) {
        ball->bounceCount += 1;
        ball->qX = Q(0x544);
        ball->qSpeedX *= -1;
        bounced = 1;
    } else if ((ball->qX >= Q(0x65C)) && (ball->qSpeedX > 0)) {
        ball->bounceCount += 1;
        ball->qX = Q(0x65C);
        ball->qSpeedX *= -1;
        bounced = 1;
    }
    if ((ball->qY <= Q(0xB8)) && ((s32)ball->qSpeedY < 0)) {
        if (bounced == 0) {
            ball->bounceCount += 1;
        }
        ball->qY = Q(0xB8);
        ball->qSpeedY *= -1;
        bounced = 1;
    }
    if (bounced != 0) {
        m4aSongNumStart(SFX_BOSS6_BALL_FLY);
    }
    if ((s32)ball->qY > 0x15FFF) {
        Tasks_Kill(gRunningTask);
        return;
    }
    if (((u32)ball->bounceCount > 9U) || (owner->lives == 0)) {
        ball->cooldownTimer = 0x1E;
        gRunningTask->entryFn = Boss6Ball_TaskFall;
        Boss6Ball_TaskFall();
        return;
    }
    Boss6Ball_CollidePlayer(ball, ball->playerPair[0]);
    Boss6Ball_CollidePlayer(ball, ball->playerPair[1]);
    if ((ball->hitByPlayer != 0) && ((s16)owner->invincibilityTimer == 0) && (owner->lives != 0)) {
        if (DBOX_OVERLAP(I(ball->qX), I(ball->qY), sprBall->hitboxSlots[0].bounds, I(owner->qWorldX + owner->hoverOffset.x),
                         I(owner->qWorldY + owner->hoverOffset.y), bossSprite->hitboxSlots[0].bounds)) {
            Boss6_TakeHit(owner);
            ball->qSpeedY = -0x180;
            if ((s32)ball->qX < (s32)(owner->qWorldX + owner->hoverOffset.x)) {
                ball->qSpeedX = -0x180;
            } else {
                ball->qSpeedX = +0x180;
            }
            ball->cooldownTimer = 30;
            gRunningTask->entryFn = (void (*)())Boss6Ball_TaskFall;
        }
    }
    Boss6Ball_Render(ball);
}

void Boss6Ball_CollidePlayer(Boss6Ball *ball, PlayerActor *inPlayer)
{
    SpriteInstance *ballSprite;
    s32 angleDiffA;
    s32 angleDiffB;
    Boss6Pinball *boss;
    s32 angleTermA;
    s32 angleTermB;
    u16 hitAngle;
    u8 prevCooldown;

    boss = ball->boss;
    ballSprite = &ball->s;
    prevCooldown = ball->cooldownTimer;
    if (prevCooldown != 0) {
        ball->cooldownTimer = prevCooldown - 1;
        return;
    }
    if (EntitiesManager_IsPlayerOutOfLocalPlay(inPlayer) != 0) {
        return;
    }
    if (Player_AttackHitboxOverlapsSprite(ballSprite, (s32)ball->qX >> 8, (s32)ball->qY >> 8, 0, inPlayer) == 0) {
        goto block_22;
    }
    if (inPlayer->moveState & MOVE_FLAG_SPINDASH_CHARGING) {
        goto block_22;
    }
    if (inPlayer->identityBits.animState == PAS_AMY_SPIN_DASH) {
        goto block_22;
    }
    ball->cooldownTimer = 0xA;
    ball->hitByPlayer = 1;
    ball->bounceCount += 1;
    hitAngle = (u16)Sprite_CalcVectorAngle((s16)((s32)((inPlayer->qWorldY - ball->qY) << 8) >> 0x10),
                                    (s16)((s32)((inPlayer->qWorldX - ball->qX) << 8) >> 0x10));
    if ((MathInterp_GetShortestAngleDelta((u16)ball->angle, hitAngle, 0xAU) << 0x10) < 0) {
#ifndef NON_MATCHING
        // TODO: Fake-match (prevent jump.c tail-merge and force r1/r0 operand polarity)
        register s32 u14 asm("r1") = ball->angle;
#else
        s32 u14 = ball->angle;
#endif
        angleDiffA = u14 - hitAngle;
        if (angleDiffA >= 0) {
            angleTermB = u14 - angleDiffA;
            angleTermA = 0x3FF;
        } else {
            angleTermA = u14 - (hitAngle - u14);
            angleTermB = 0x3FF;
        }
        ball->angle = angleTermA & angleTermB;
    } else {
#ifndef NON_MATCHING
        // TODO: Fake-match (prevent jump.c tail-merge across if/else)
        register s32 angleTermD asm("r1");
        register s32 angleTermC asm("r0");
        angleDiffB = ball->angle - hitAngle;
        if (angleDiffB >= 0) {
            angleTermD = ball->angle + angleDiffB;
            angleTermC = 0x3FF;
            asm("" : "+r"(angleTermC), "+r"(angleTermD));
        } else {
            angleTermC = 0x3FF;
            angleTermD = hitAngle;
            asm("" : "+r"(angleTermC), "+r"(angleTermD));
        }
        angleTermD &= angleTermC;
        ball->angle = angleTermD;
#else
        s32 val;
        angleDiffB = ball->angle - hitAngle;
        if (angleDiffB >= 0) {
            val = ball->angle + angleDiffB;
        } else {
            val = hitAngle;
        }
        ball->angle = val & 0x3FF;
#endif
    }
    ball->qSpeedX = (-(kTrigSineSamples[ball->angle + 0x100] * ball->speed)) >> 8;
    ball->qSpeedY = (-(kTrigSineSamples[ball->angle] * ball->speed)) >> 8;
    inPlayer->qSpeedGround = 0 - ((s32)((u16)inPlayer->qSpeedGround << 0x10) >> 0x11);
    inPlayer->qSpeedAirX = 0 - ((s32)((u16)inPlayer->qSpeedAirX << 0x10) >> 0x11);
    inPlayer->qSpeedAirY = 0 - ((s32)((u16)inPlayer->qSpeedAirY << 0x10) >> 0x11);
    ballSprite->tiles = boss->tilePoolBall;
    ballSprite->animId = ANIMATION_BOSS_6_BALL;
    ballSprite->variant = 1;
    ballSprite->lastVariantId = -1;

    if (inPlayer->identityBits.animState == PAS_TAILS_GLIDE) {
        Player_EnterSpinFall(inPlayer);
    }
    m4aSongNumStart(SFX_BOSS6_BALL_HIT);
    return;
    {
    block_22:
        Player_HurtOnSpriteHitbox(ballSprite, (s32)ball->qX >> 8, (s32)ball->qY >> 8, 0, inPlayer);
    }
}

void Boss6Platform_Create(s32 posX, s32 posY, Boss6Pinball *boss, u8 param3)
{
    TaskNode *t = Tasks_Spawn(Boss6Platform_TaskUpdate, sizeof(Boss6RidePlatform), 0x2000U, 0U, Boss6Platform_OnDestroy);
    Boss6RidePlatform *platform = TASK_PAYLOAD(t);
    SpriteInstance *s = &platform->s;
    platform->boss = boss;
    platform->qX = Q(posX);
    platform->qY = Q(posY);
    *(PointS32 *)&platform->qHomeX = *(PointS32 *)&platform->qX;
    platform->reserved14 = 0;
    platform->reserved16 = 0;
    platform->riderMask = 0;
    platform->command = 0x7D0;
    platform->sinkDelay = 0;
    platform->playerPair[0] = boss->playerPair[0];
    platform->playerPair[1] = boss->playerPair[1];
    boss->platformCommands[param3] = (s16 *)&platform->command;
    s->tiles = VramHeap_Acquire(18);
    s->animId = ANIMATION_PLATFORM_BOSS_6;
    s->variant = 0;
    s->oamOrderBits = 0x480;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0x1000;
    SpriteAnim_Step(s);
}

void Boss6Platform_TaskUpdate(void)
{
    Boss6RidePlatform *platform = TASK_PAYLOAD(gRunningTask);
    Boss6Pinball *boss = platform->boss;
    s32 prevRiders;
    SpriteInstance *sprite;
    PlayerActor *p;
    u32 contact;
    u8 playerIdx;

    sprite = &platform->s;
    prevRiders = (s32)platform->riderMask;
    if ((platform->command == 0x7D0) && (boss->fightStarted != 0)) {
        platform->command = 0U;
    }

    for (playerIdx = 0; playerIdx < 2; playerIdx++) {
#ifndef NON_MATCHING
        // TODO: Fake-match (prevent 1 << var_r5 from outranking &platform->unk20 in r8/r9)
        asm("");
#endif
        p = platform->playerPair[playerIdx];
        contact = Player_CollideSolidSprite(sprite, I(platform->qX), I(platform->qY), p, 0);
        if (0x10000 & contact) {
            p->qWorldY += Q_8_8(contact);
            platform->riderMask |= (1 << playerIdx);
        } else {
            platform->riderMask &= ~(1 << playerIdx);
        }
    }

    if (platform->command >= 2 && platform->command < 1000) {
        platform->command -= 1;
    }

    if (prevRiders == 0) {
        if (platform->riderMask == 0) {
            goto block_47;
        }
        if ((platform->command == 0) && (platform->qY == platform->qHomeY)) {
            platform->sinkDelay = 0x3CU;
        }
    }
    if (platform->riderMask != 0) {
        if (ABS(platform->qY - platform->qHomeY) < 0x6000) {
            switch (platform->command) {
                case 0:
                    if ((s16)platform->sinkDelay != 0) {
                        platform->sinkDelay -= 1;
                    } else {
                        platform->qY = platform->qY + 0x600;
                        for (playerIdx = 0; playerIdx < 2; playerIdx++) {
                            p = platform->playerPair[playerIdx];
                            if (BIT_EXTRACT(platform->riderMask, playerIdx)) {
                                p->qWorldY += Q(6);
                            }
                        }
                    }
                    break;
                case 1:
                    platform->qY -= 0x600;
                    for (playerIdx = 0; playerIdx < 2; playerIdx++) {
                        if (BIT_EXTRACT(platform->riderMask, playerIdx)) {
                            p = platform->playerPair[playerIdx];
                            p->qWorldY -= Q(6);
                        }
                    }
                    break;
                case 1000:
                    if (platform->qY <= platform->qHomeY) {
                        platform->qY = platform->qHomeY;
                    } else {
                        platform->qY -= 0x600;
                        for (playerIdx = 0; playerIdx < 2; playerIdx++) {
                            if (BIT_EXTRACT(platform->riderMask, playerIdx)) {
                                p = platform->playerPair[playerIdx];
                                p->qWorldY -= Q(6);
                            }
                        }
                    }
                    break;
            }
        }
    } else {
    block_47:
        if (platform->qY != platform->qHomeY) {
            if (platform->qY > platform->qHomeY) {
                platform->qY -= 0x600;
                if (platform->qY <= platform->qHomeY) {
                    platform->qY = platform->qHomeY;
                }
            } else {
                platform->qY += 0x600;
                if (platform->qY >= platform->qHomeY) {
                    platform->qY = platform->qHomeY;
                }
            }
        }

        platform->sinkDelay = 0;
    }
    Boss6Platform_Render(platform);
}

void Boss6_TakeHit(Boss6Pinball *boss)
{
    SpriteInstance *s = &boss->sprEggman;

    if (boss->invincibilityTimer == 0) {
        if (boss->lives != 0) {
            boss->lives -= 1;
        }
        if (gStageData.difficulty == 0) {
            if (boss->lives == 4) {
                MusManager_RequestSong(BGM_VS_BOSS_PINCH);
            }
        } else {
            if (boss->lives == 3) {
                MusManager_RequestSong(BGM_VS_BOSS_PINCH);
            }
        }

        m4aSongNumStart(SFX_BOSS_HIT);
        BossCommon_PlayEggmanHitVoice();
        boss->invincibilityTimer = 0xB4;
        s->variant = 2;
        s->lastVariantId = -1;

        BossPalAnim_Create(ANIMATION_PALETTE_BOSS_6_A, 0, 0xB4, 0);
        BossPalAnim_Create(ANIMATION_PALETTE_BOSS_6_B, 0, 0xB4, 0);

        if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
            if (gStageData.playerIndex == PLAYER_SLOT_A) {
                if (boss->lives != 0) {
                    MpSync_QueueBossEvent(3U, boss->lives);
                }
            } else {
                MpSync_QueueBossEvent(4U, boss->lives);
            }
        }
    }
}

void Boss6_HandleLinkMessage(u8 *data)
{
    Boss6Pinball *boss = TASK_PAYLOAD(gStageData.bossTask);
    s32 payload = data[2];
    s32 messageType = 0x7F;
    messageType &= payload;
    payload = (data[3]);
    payload |= (data[4] << 8);

    switch (messageType) {
        case 1: {
            boss->lives = 0U;
            Boss6_BeginDefeatInline(boss);
            gStageData.bossTask->entryFn = Boss6_TaskDefeatStart;
        } break;

        case 3:
        case 4: {
            if (boss->lives != (u8)payload) {
                Boss6_TakeHit(boss);
            }
        } break;
    }
}

void Boss6_TaskSelectIntro(void)
{
    Boss6Pinball *boss = TASK_PAYLOAD(gRunningTask);

    if (BossCommon_BeginCoopRegroup()) {
        gRunningTask->entryFn = Boss6_TaskIntroWaitCutscene;
    } else {
        gRunningTask->entryFn = Boss6_TaskIntroLockCamera;
    }

    Boss6_RenderParts(boss);
}

void Boss6_TaskAwaitHostDefeat(void)
{
    Boss6Pinball *boss = TASK_PAYLOAD(gRunningTask);

    boss->playerPair[0]->moveState |= MOVE_FLAG_IGNORE_INPUT;
    boss->playerPair[1]->moveState |= MOVE_FLAG_IGNORE_INPUT;

    Boss6_RenderParts(boss);
}

void Boss6_OnDestroy(TaskNode *t)
{
    Boss6Pinball *boss = TASK_PAYLOAD(t);

    if (boss->sprPod.tiles != NULL) {
        VramHeap_Release(boss->sprPod.tiles);
    }

    VramHeap_Release(boss->tilePoolDebris);
    VramHeap_Release(boss->tilePoolBody);
    VramHeap_Release(boss->tilePoolBall);
}

void Boss6_RecordTrail(Boss6Pinball *boss)
{
    boss->hoverTrail[boss->trailIndex] = boss->hoverOffset;

    boss->trailIndex += 1;

    if (boss->trailIndex == 8) {
        boss->trailIndex = 0U;
    }
}

void Boss6_UpdateHoseSway(Boss6Pinball *boss)
{
    s32 sinVal;

    boss->hosePhase += 7;
    sinVal = SIN(boss->hosePhase & 0x3FF);
    boss->hoseAngle = FIXED_2_14_RESCALE_24_8(sinVal >> 1);
}

void Boss6_CollidePlayerWithCockpit(Boss6Pinball *boss, PlayerActor *inPlayer)
{
    SpriteInstance *s = &boss->sprPod;
    if (EntitiesManager_IsPlayerOutOfLocalPlay(inPlayer) == 0) {
        Player_HurtOnSpriteHitbox(s, I(boss->qWorldX + boss->hoverOffset.x), I(boss->qWorldY), 0, inPlayer);
    }
}

void Boss6Platform_OnDestroy(TaskNode *t)
{
    Boss6RidePlatform *platform = TASK_PAYLOAD(t);
    VramHeap_Release(platform->s.tiles);
}

static void Boss6Platform_Render(Boss6RidePlatform *platform)
{
    SpriteInstance *s = &platform->s;

    s->x = (I(platform->qX) - gCameraState.x);
    s->y = (I(platform->qY) - gCameraState.y);

    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void Boss6Ball_TaskFall(void)
{
    Boss6Ball *ball = TASK_PAYLOAD(gRunningTask);

    ball->qSpeedY += 24;
    ball->qX += ball->qSpeedX;
    ball->qY += ball->qSpeedY;

    if (--ball->cooldownTimer == 0) {
        Tasks_Kill(gRunningTask);
        return;
    }

    if (ball->cooldownTimer & 2) {
        Boss6Ball_Render(ball);
    }
}

void Boss6Ball_Render(Boss6Ball *ball)
{
    SpriteInstance *s = &ball->s;
    s->x = I(ball->qX) - gCameraState.x;
    s->y = I(ball->qY) - gCameraState.y;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void Boss6_BeginDefeat(Boss6Pinball *boss) { Boss6_BeginDefeatInline(boss); }
