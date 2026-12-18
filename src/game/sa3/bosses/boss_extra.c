#include "global.h"
#include "core.h"
#include "trig.h"
#include "flags.h"
#include "bg_triangles.h"
#include "lib/m4a/m4a.h"
#include "malloc_vram.h"
#include "game/bosses.h"
#include "game/shared/stage/music_manager.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h" // PlayerExtraBoss_StartDeath
#include "game/save.h"
#include "mp_link_sync.h" // MpSync_QueueBossEvent
#include "game/sa3/bosses/boss_extra.h"
#include "game/sa3/bosses/eggman_escape.h" // BossCommon_SeedCoopRandom(), EggmanEscapeScene
#include "game/sa3/stage/stage.h"
#include "constants/animations.h"
#include "constants/songs.h"
#include "constants/move_states.h"

#define WINDOW_ROW_ADVANCE(window, wordCount) (int_vcount *)(((u8 *)window) + ((wordCount)*gHBlankDmaBytes))

u8 BossExtra_CheckBeamHit(BossExtraFight *boss, PlayerActor *player);
u8 BossExtra_CheckBodyHit(BossExtraFight *boss, PlayerActor *player);
u8 BossExtra_CheckArmNodeHit(BossExtraFight *boss, PlayerActor *player);
void PlayerExtraBoss_EnterBounceBack(PlayerActor *p);

void BossExtra_FillWindowBuffer(u16);
void BossExtra_EnableBeamHit(BossExtraFight *boss);
void BossExtra_LaunchMissile(BossExtraFight *boss, u8 clawIdx);
bool8 BossExtra_CheckWeakPointHit(BossExtraFight *boss, u8 target);
void BossExtra_EnableBandHit(BossExtraFight *boss, s16 beamLength, s16 centerY, s16 halfHeight);
void BossExtra_SpawnBlastParticle(s16 worldX, s16 worldY, s16 speed, u16 angle, u8 lifetime, u8 *vram);
void BossExtraExplosion_TaskPlay(void);
void BossExtraExplosion_OnDestroy(TaskNode *t);

extern const u16 kBossExtraMissileDelays[10];
extern u8 kBossExtraArmNodeOffsetX[0x80];
extern u8 kBossExtraArmNodeOffsetY[0x80];
extern const PointS32 kBossExtraArmRestOffsets[4];
extern const s32 kBossExtraSpinSteps[4];
extern void HBlankFx_DrawWindowLine(u8 bg, u8 startX, u8 startY, u8 endX, u8 endY);
extern void HBlankFx_FillWindowRect(u8 bg, u8 param1, u8 param2, u8 param3, u8 param4);

extern void ExtraClear_Create(void);

typedef void (*BossExtraActionFn)(BossExtraFight *boss);
extern bool32 Player_CheckBodyHitboxOverlap(SpriteInstance *s, s32 offsetX, s32 offsetY, s16 hbIndex, PlayerActor *p);
void PlayerSuperSonic_EnterDashRebound(PlayerActor *p);

extern const u16 kBossExtraSparkAnimPairs[3][2]; // 0x080D5D0C
extern u8 kBossExtraAttackPattern[5];
extern u8 kBossExtraBeamAngles[0x20]; // TODO: Might be [0x1F]?
extern const s16 kBossExtraBeamSlopes[0xA8];
extern const BossExtraActionFn kBossExtraActionHandlers[16];

extern winreg_t kBossExtraBeamWindowRows[DISPLAY_HEIGHT];

static inline void BossExtra_SetClawVariantInline(BossExtraFight *boss, u8 handType)
{
    SpriteInstance *s;
    u8 i;

    for (i = 0; i < ARRAY_COUNT(boss->sprClaws); i++) {
        s = &boss->sprClaws[i];
        if (handType == 0) {
            s->animId = ANIMATION_BOSS_EXTRA_CLAW;
            s->variant = 1;
        } else {
            s->animId = ANIMATION_BOSS_EXTRA_CLAW;
            s->variant = 0;
        }
    }
}

static inline void BossExtra_SetBodyAnimStateInline(BossExtraFight *boss, u8 value) { boss->bodyAnimState = value; }

void BossExtra_Create(void)
{
    TaskNode *t = Tasks_Spawn(BossExtra_TaskWaitStart, sizeof(BossExtraFight), 0x3100U, 0U, BossExtra_OnDestroy);
    BossExtraFight *boss = TASK_PAYLOAD(t);
    gStageData.bossTask = t;

    if (gStageData.difficulty == DIFFICULTY_LEVEL_STANDARD) {
        boss->lives = 12;
    } else {
        boss->lives = 10;
    }

    boss->hitTimer = 1;
    boss->hitPhase = 0;
    boss->timer = 1;
    boss->step = 0;
    boss->actionState[0] = 0;
    boss->attackCursor = 0;
    boss->armLayoutApplied = 0;
    boss->armLayout = 0;
    boss->tilePoolSpare = NULL;
    boss->wrapSmoothTimer = 0;
    boss->camOffsetX = 0;
    gBgScrollShadow[0][0] = 104;
    gBgScrollShadow[0][1] = 48;
    gCameraState.targetLockFlags |= 1;
    boss->sprCore.tiles = NULL;
    boss->sprClaws[0].tiles = NULL;
    boss->sprArmLinks[0][0].tiles = NULL;
    boss->sprSparkFx.tiles = NULL;
    boss->tilePoolMissileFlipped = NULL;
    boss->tilePoolMissile = NULL;
    boss->tilePoolBlast = NULL;
    boss->tilePoolSpare = NULL;
    boss->sprEggmanSide.tiles = NULL;
    BossCommon_SeedCoopRandom();
    boss->duoPlayers[EXTRABOSS_ROLE_SONIC] = &gPlayers[PLAYER_SLOT_A];
    boss->duoPlayers[EXTRABOSS_ROLE_EGGMAN] = &gPlayers[PLAYER_SLOT_B];
    boss->duoPlayers[EXTRABOSS_ROLE_SONIC]->moveScratch.bossData = (PlayerExtraBossState *)&boss->reserved58[0];
    boss->duoPlayers[EXTRABOSS_ROLE_EGGMAN]->moveScratch.bossData = (PlayerExtraBossState *)&boss->reserved68[0];
    boss->partnerCanAttack = 0;
    BossExtra_InitPartnerSprite(boss);
}

void BossExtra_OnDestroy(TaskNode *t)
{
    BossExtraFight *boss = TASK_PAYLOAD(t);

    if (boss->sprCore.tiles != NULL) {
        VramHeap_Release(boss->sprCore.tiles);
    }
    if (boss->sprClaws[0].tiles != NULL) {
        VramHeap_Release(boss->sprClaws[0].tiles);
    }
    if (boss->sprArmLinks[0][0].tiles != NULL) {
        VramHeap_Release(boss->sprArmLinks[0][0].tiles);
    }
    if (boss->sprSparkFx.tiles != NULL) {
        VramHeap_Release(boss->sprSparkFx.tiles);
    }

    if (boss->actionState[0] != 6) {
        if (boss->tilePoolMissileFlipped != NULL) {
            VramHeap_Release(boss->tilePoolMissileFlipped);
        }
        if (boss->tilePoolMissile != NULL) {
            VramHeap_Release(boss->tilePoolMissile);
        }
        if (boss->tilePoolBlast != NULL) {
            VramHeap_Release(boss->tilePoolBlast);
        }
        if (boss->tilePoolSpare != NULL) {
            VramHeap_Release(boss->tilePoolSpare);
        }
        if (boss->sprEggmanSide.tiles != NULL) {
            VramHeap_Release(boss->sprEggmanSide.tiles);
        }
    }
}

void BossExtra_CreateForCutscene(TaskNode *taskCutscene)
{
    BossExtraFight *boss;

    boss = TASK_PAYLOAD(Tasks_Spawn(BossExtra_TaskCutscene, sizeof(BossExtraFight), 0x2100U, 0U, BossExtraCutscene_OnDestroy));
    boss->escapeSceneTask = taskCutscene; // -> (EggmanEscapeScene *)
    boss->timer = 1;
    boss->step = 0;
    boss->actionState[0] = 6;
    boss->attackCursor = 0;
    boss->armLayoutApplied = 0;
    boss->armLayout = 0;
    boss->wrapSmoothTimer = 0;
    boss->camOffsetX = 0;
    boss->tilePoolSpare = NULL;
    boss->duoPlayers[EXTRABOSS_ROLE_SONIC] = &gPlayers[PLAYER_SLOT_A];
    boss->duoPlayers[EXTRABOSS_ROLE_EGGMAN] = &gPlayers[PLAYER_SLOT_B];
    boss->sprCore.tiles = NULL;
    boss->sprArmLinks[0][0].tiles = NULL;
    BossExtra_InitBody(boss);
    BossExtra_InitArmsForCutscene(boss);
}

void BossExtra_TaskWaitStart(void)
{
    BossExtraFight *boss = TASK_PAYLOAD(gRunningTask);
    if (gStageData.stageState == STAGE_STATE_PLAYING) {
        gDisplayControl &= ~(DISPCNT_WIN0_ON | DISPCNT_WIN1_ON);
        gDisplayControl &= ~DISPCNT_BG0_ON;
        gCameraState.targetLockFlags &= ~1;
        boss->timer = 1;
        boss->step = 0;
        boss->ringTickFrames = DURATION_FRAMES(0, 1);
        BossExtra_InitBody(boss);
        BossExtra_InitArms(boss);
        boss->tilePoolMissileFlipped = VramHeap_Acquire(16);
        boss->tilePoolMissile = VramHeap_Acquire(16);
        boss->tilePoolBlast = NULL;
        gRunningTask->entryFn = BossExtra_TaskStartFight;
    }
}

// TODO: Fake-match! (sorta, just very confusingy done)
void BossExtra_UpdateRingDrain(BossExtraFight *boss)
{
    PlayerActor *unusedPlayerA;
    PlayerActor *unusedPlayerB;
    PlayerActor *unusedPlayerC;
    u16 unusedWordA;
    u16 unusedWordB;
    u8 unusedByte;

    if (gStageData.ringCount != 0) {
        if (boss->lives != 0) {
            goto else_block;
        }
    } else {
        {
            if (gStageData.stageState != STAGE_STATE_GAME_OVER) {
                if (!(boss->duoPlayers[EXTRABOSS_ROLE_SONIC]->moveState & MOVE_FLAG_DEAD)) {
                    PlayerState_AssignHandler(boss->duoPlayers[EXTRABOSS_ROLE_SONIC], PlayerExtraBoss_StartDeath);
                }
                if (!(boss->duoPlayers[EXTRABOSS_ROLE_EGGMAN]->moveState & MOVE_FLAG_DEAD)) {
                    PlayerState_AssignHandler(boss->duoPlayers[EXTRABOSS_ROLE_EGGMAN], PlayerExtraBoss_StartDeath);
                }
            }
            if (boss->deathStage == 1) {
                boss->deathStage++;
                boss->timer = 1;
                boss->step = 0;
                boss->actionState[0] = 7;
                boss->armLayout = boss->armLayoutApplied;
            }
            return;
        }

    else_block:
        if (gStageData.stageState == STAGE_STATE_GAME_OVER) {
            boss->actionState[0] = gStageData.stageState;
            return;
        }
        if (!(boss->duoPlayers[EXTRABOSS_ROLE_SONIC]->moveState & MOVE_FLAG_DEAD)) {
            if (--boss->ringTickFrames == 0) {
                boss->ringTickFrames = DURATION_FRAMES(0, 1);
                gStageData.ringCount--;
                if (gStageData.ringCount == 0) {
                    PlayerState_AssignHandler(boss->duoPlayers[EXTRABOSS_ROLE_SONIC], PlayerExtraBoss_StartDeath);
                    PlayerState_AssignHandler(boss->duoPlayers[EXTRABOSS_ROLE_EGGMAN], PlayerExtraBoss_StartDeath);
                }
            }
        }
    }
}

void BossExtra_InitBody(BossExtraFight *boss)
{
    if (boss->actionState[0] != 6) {
        boss->qWorldX = Q(gCameraState.x + 200);
        boss->qWorldY = Q(120);
        boss->qAnchorX = Q(gCameraState.x + DISPLAY_CENTER_X);
        boss->qAnchorY = Q(120);
        boss->qOffsetX = Q(120);
        boss->qOffsetY = 0;
        boss->displayMode = 1;
    } else {
        boss->qWorldX = Q(gCameraState.x + DISPLAY_CENTER_X);
        boss->qWorldY = Q(gCameraState.y + DISPLAY_CENTER_Y);
        boss->qAnchorX = Q(gCameraState.x + DISPLAY_CENTER_X);
        boss->qAnchorY = Q(gCameraState.y + DISPLAY_CENTER_Y);
        boss->qOffsetX = 0;
        boss->qOffsetY = 0;
        boss->displayMode = 2;
    }
    boss->orbitRadius = 0;
    boss->rotation = 0;
    boss->qMoveVelX = 0x400;
    boss->motionDone = 0;
    boss->bodyAnimState = 0;
    boss->bodyAnimTimer = 0;
    BossExtra_SetMotionMode(boss, 0U);
    {
        SpriteInstance *s = &boss->sprCore;
        SpriteAffineParams *tf = &boss->tfCore;
        s->tiles = VramHeap_Acquire(0x80U);
        s->animId = ANIMATION_BOSS_EXTRA_BODY;
        s->variant = 0;
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(10);
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;
        s->frameFlags = 0x1000;
        if (boss->actionState[0] != 6) {
            s->frameFlags |= 0x2A;
            s->frameFlags |= 0x1000;
        }
        s->x = I(boss->qWorldX) - gCameraState.x;
        s->y = I(boss->qWorldY) - gCameraState.y;
        tf->rotation = boss->rotation;
        tf->x = s->x;
        tf->y = s->y;
        tf->qScaleX = Q(1);
        tf->qScaleY = Q(1);
        SpriteAnim_Step(&boss->sprCore);
    }
}

// TODO: Fake-match!
void BossExtra_UpdateBodyMotion(BossExtraFight *boss)
{
#ifndef NON_MATCHING
    register s32 x asm("r0") = I(boss->duoPlayers[0]->qWorldX);
    register s32 camOffset asm("r1");
#else
    s32 x = I(boss->duoPlayers[0]->qWorldX);
    s32 camOffset;
#endif
    x = (((x + (gCameraState.wrapDeltaX * 2)) - gCameraState.x));
    camOffset = x - 0xB4;

    if (camOffset <= 0) {
        camOffset = 0;
    } else {
        camOffset = -camOffset;
    }
    if ((ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) && (camOffset == 0)) {
        s32 x = (I(boss->duoPlayers[1]->qWorldX));
        camOffset = (gCameraState.wrapDeltaX * 2);
        camOffset = (x + camOffset);
        x = (camOffset - gCameraState.x);
        camOffset = x - 180;
        if (camOffset <= 0) {
            camOffset = 0;
        } else {
            camOffset = -camOffset;
        }
    }
    if (boss->actionState[0] == 7) {
        camOffset = 0;
    }
    if ((gCameraState.wrapDeltaX != 0) || (boss->wrapSmoothTimer != 0)) {
        if (boss->wrapSmoothTimer != 0) {
            boss->wrapSmoothTimer--;
        }
        if (gCameraState.wrapDeltaX != 0) {
            boss->wrapSmoothTimer = 1;
        }
        camOffset = boss->camOffsetX;
    }
    boss->camOffsetX = camOffset;
    boss->qAnchorX = Q(gCameraState.x + (camOffset += DISPLAY_CENTER_X));
    boss->motionDone = 0;
    switch (boss->motionMode) {
        case 0:
            break;
        case 1:
            boss->qOffsetX -= Q(2);
            if (boss->qOffsetX <= 0) {
                boss->qOffsetX = 0;
                boss->motionDone = 1;
            }
            break;
        case 2:
            boss->qOffsetX += Q(2);
            if (boss->qOffsetX >= Q(120)) {
                boss->qOffsetX = Q(120);
                boss->motionDone = 1;
            }
            break;
        case 3:
            boss->qOffsetX = ((COS(boss->orbitAngle) * boss->orbitRadius) / 0x40);
            boss->qOffsetY = ((SIN(boss->orbitAngle) * boss->orbitRadius) / 0x40);
            break;
        case 4:
            if (boss->qOffsetY < 0) {
                boss->qOffsetY += Q(0.5);
                if (boss->qOffsetY >= 0) {
                    boss->qOffsetY = 0;
                    boss->motionDone = 1;
                }
            } else {
                boss->qOffsetY -= Q(0.5);
                if (boss->qOffsetY <= 0) {
                    boss->qOffsetY = 0;
                    boss->motionDone = 1;
                }
            }
            break;
        case 5:
            boss->qOffsetY -= 0x80;
            if (boss->qOffsetY <= -Q(96)) {
                boss->qOffsetY = -Q(96);
                boss->motionDone = 1;
            }
            break;
        case 6:
            boss->qOffsetY += Q(0.5);
            if (boss->qOffsetY >= Q(96)) {
                boss->qOffsetY = Q(96);
                boss->motionDone = 1;
            }
            break;
        case 8:
            boss->qMoveVelY = (s32)(boss->qMoveVelY + 4);
            boss->qOffsetX += boss->qMoveVelX;
            boss->qOffsetY += boss->qMoveVelY;
            break;
    }
    boss->qWorldX = boss->qAnchorX + boss->qOffsetX;
    boss->qWorldY = boss->qAnchorY + boss->qOffsetY;
    BossExtra_LayoutArms(boss, 0U);
}

void BossExtra_DisplayBody(BossExtraFight *boss)
{
    SpriteInstance *s = &boss->sprCore;
    SpriteAffineParams *tf = &boss->tfCore;

    switch (boss->displayMode) {
        case 1:
            s->x = I(boss->qWorldX) - gCameraState.x;
            s->y = I(boss->qWorldY) - gCameraState.y;
            tf->rotation = boss->rotation;
            tf->x = s->x;
            tf->y = s->y;
            SpriteXform_Apply(s, &boss->tfCore);
            SpriteAnim_Step(s);
            SpriteDraw_Emit(s);
            break;
        case 2:
            s->x = I(boss->qWorldX) - gCameraState.x;
            s->y = I(boss->qWorldY) - gCameraState.y;
            SpriteAnim_Step(s);
            SpriteDraw_Emit(s);
            break;
    }
}

void BossExtra_UpdateBodyAnim(BossExtraFight *boss)
{
    SpriteInstance *s = &boss->sprCore;

    switch (boss->bodyAnimState) {
        case 0:
            break;
        case 50:
            boss->bodyAnimTimer = 6;
            s->animId = ANIMATION_BOSS_EXTRA_BODY;
            s->variant = 1;
            boss->bodyAnimState++;
            break;
        case 51:
            if (--boss->bodyAnimTimer == 0) {
                s->animId = ANIMATION_BOSS_EXTRA_BODY;
                s->variant = 2;
                boss->bodyAnimState++;
                break;
            }
            break;
        case 52:
            break;
        case 100:
            boss->bodyAnimTimer = 6;
            s->animId = ANIMATION_BOSS_EXTRA_BODY;
            s->variant = 1;
            boss->bodyAnimState++;
            break;
        case 101:
            if (--boss->bodyAnimTimer == 0) {
                s->animId = ANIMATION_BOSS_EXTRA_BODY;
                s->variant = 0;
                boss->bodyAnimState++;
                break;
            }
            break;
        case 102:
            boss->bodyAnimState = 0;
            break;
        case 150:
            boss->displayMode = 2;
            s->animId = ANIMATION_GEMERL_DEFEATED;
            s->variant = 0;
            s->oamOrderBits = 0x4C0;
            s->frameFlags = 0x1000;
            boss->bodyAnimState++;
            break;
    }
}

void BossExtra_InitArms(BossExtraFight *boss)
{
    u16 angle;
    u8 *vram;
    u8 *vram2;
    SpriteInstance *s;
    SpriteAffineParams *tf;
    s32 offsetX;
    s32 offsetY;
    u8 nodeIdx;
    u8 clawIdx;

    vram = VramHeap_Acquire(0x10U);
    vram2 = VramHeap_Acquire(1U);
    for (clawIdx = 0, angle = 0x80; clawIdx < 4; clawIdx++, angle += 0x100) {
        offsetX = (COS(angle) * 0x1C) / 0x40;
        offsetY = (SIN(angle) * 0x1C) / 0x40;
        boss->clawStates[clawIdx].qWorldX = boss->qWorldX + (offsetX);
        boss->clawStates[clawIdx].qWorldY = boss->qWorldY + (offsetY);
        boss->clawStates[clawIdx].angle = angle;
        s = &boss->sprClaws[clawIdx];
        tf = &boss->tfClaws[clawIdx];
        s->tiles = vram;
        s->animId = ANIMATION_BOSS_EXTRA_CLAW;
        s->variant = 1;
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(10);
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;

        s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
        s->frameFlags |= FRAME_BIT_MASK_ROT_SCALE_ENABLE | (11 + clawIdx);
        if (clawIdx != 0) {
            FRAME_BIT_RAISE(s, SKIP_TILE_LOAD);
        }
        s->x = I(boss->clawStates[clawIdx].qWorldX) - gCameraState.x;
        s->y = I(boss->clawStates[clawIdx].qWorldY) - gCameraState.y;
        tf->rotation = (boss->clawStates[clawIdx].angle - 640) & 0x3FF;
        tf->x = s->x;
        tf->y = s->y;
        tf->qScaleX = Q(1);
        tf->qScaleY = Q(1);
        SpriteAnim_Step(s);

        for (nodeIdx = 0; nodeIdx < ARRAY_COUNT(boss->armNodes[0]); nodeIdx++) {
            boss->armNodes[clawIdx][nodeIdx].qWorldX = boss->qWorldX;
            boss->armNodes[clawIdx][nodeIdx].qWorldY = boss->qWorldY;
            s = &boss->sprArmLinks[clawIdx][nodeIdx];
            s->tiles = vram2;
            s->animId = ANIMATION_BOSS_EXTRA_ARM_NODE;
            s->variant = 0;
            s->oamOrderBits = SPRITE_OAM_ORDER_BITS(19);
            s->scriptPos = 0;
            s->qFrameTimer = 0;
            s->lastVariantId = -1;
            s->playbackRate = 0x10;
            s->paletteSlot = 0;
            s->hitboxSlots[0].index = -1;
            s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
            s->x = I(boss->armNodes[clawIdx][nodeIdx].qWorldX) - gCameraState.x;
            s->y = I(boss->armNodes[clawIdx][nodeIdx].qWorldY) - gCameraState.y;

            if ((clawIdx != 0) || (nodeIdx != 0)) {
                FRAME_BIT_RAISE(s, SKIP_TILE_LOAD);
            }
            SpriteAnim_Step(s);
        }
    }
    s = &boss->sprSparkFx;
    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_BOSS_EXTRA_ELECTRIC_SPARK);
    s->animId = ANIMATION_BOSS_EXTRA_ELECTRIC_SPARK;
    s->variant = 0;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(9);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0x1000;
    s->x = I(boss->clawStates[0].qWorldX) - gCameraState.x;
    s->y = I(boss->clawStates[0].qWorldY) - gCameraState.y;
    boss->sparkVisible = 0;
}

void BossExtra_DisplayArms(BossExtraFight *boss)
{
    SpriteInstance *s;
    SpriteAffineParams *tf;
    u8 i, j;

    if (boss->lives != 0) {
        for (j = 0; j < ARRAY_COUNT(boss->sprClaws); j++) {
            s = &boss->sprClaws[j];
            tf = &boss->tfClaws[j];
            s->x = I(boss->clawStates[j].qWorldX) - gCameraState.x;
            s->y = I(boss->clawStates[j].qWorldY) - gCameraState.y;
            tf->rotation = (boss->clawStates[j].angle - 0x280) & 0x3FF;
            tf->x = s->x;
            tf->y = s->y;
            SpriteXform_Apply(s, tf);
            SpriteAnim_Step(s);
            SpriteDraw_Emit(s);
            for (i = 0; i < ARRAY_COUNT(boss->sprArmLinks[j]); i++) {
                s = &boss->sprArmLinks[j][i];
                s->x = I(boss->armNodes[j][i].qWorldX) - gCameraState.x;
                s->y = I(boss->armNodes[j][i].qWorldY) - gCameraState.y;
                SpriteDraw_Emit(s);
            }
        }

        if (boss->sparkVisible != 0) {
            s = &boss->sprSparkFx;
            SpriteAnim_Step(s);
            s->x = (I(boss->clawStates[3].qWorldX) - gCameraState.x) - 0x10;
            s->y = (I(boss->clawStates[3].qWorldY) - gCameraState.y) + 4;
            s->frameFlags &= ~0x800;
            SpriteDraw_Emit(s);
            s->x = (I(boss->clawStates[0].qWorldX) - gCameraState.x) - 0x10;
            s->y = (I(boss->clawStates[0].qWorldY) - gCameraState.y) - 4;
            s->frameFlags |= 0x800;
            SpriteDraw_Emit(s);
        }
    } else {
        for (j = 0; j < ARRAY_COUNT(boss->clawStates); j++) {
            if (boss->clawStates[j].timer != 0) {
                s = &boss->sprClaws[j];
                tf = &boss->tfClaws[j];
                s->x = I(boss->clawStates[j].qWorldX) - gCameraState.x;
                s->y = I(boss->clawStates[j].qWorldY) - gCameraState.y;
                tf->rotation = (boss->clawStates[j].angle - 0x280) & 0x3FF;
                tf->x = s->x;
                tf->y = s->y;
                SpriteXform_Apply(s, tf);
                SpriteAnim_Step(s);
                SpriteDraw_Emit(s);
            }
            for (i = 0; i < ARRAY_COUNT(boss->armNodes[j]); i++) {
                if (boss->armNodes[j][i].isVisible != 0) {
                    s = &boss->sprArmLinks[j][i];
                    s->x = I(boss->armNodes[j][i].qWorldX) - gCameraState.x;
                    s->y = I(boss->armNodes[j][i].qWorldY) - gCameraState.y;
                    SpriteDraw_Emit(s);
                }
            }
        }
    }
}

void BossExtra_InitArmsForCutscene(BossExtraFight *boss)
{
    u16 angle;
    u8 *vram;
    u8 *vramTilesArmNode;
    SpriteInstance *s;
    SpriteAffineParams *tf;
    s32 qVelX;
    s32 qVelY;
    u8 i, j;

    vram = (u8 *)OBJ_VRAM0 + 0x2800;
    vramTilesArmNode = VramHeap_Acquire(1);
    for (j = 0, angle = 0x80; j < ARRAY_COUNT(boss->clawStates); j++, angle += 0x100) {
        qVelX = (COS(angle) * 0x1C) / 0x40;
        qVelY = (SIN(angle) * 0x1C) / 0x40;
        boss->clawStates[j].qWorldX = boss->qWorldX + (qVelX);
        boss->clawStates[j].qWorldY = boss->qWorldY + (qVelY);
        boss->clawStates[j].angle = angle;
        s = &boss->sprClaws[j];
        tf = &boss->tfClaws[j];
        s->tiles = vram;
        s->oamOrderBits = 0x280;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->lastVariantId = -1;
        s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;
        s->frameFlags = 0x1000;
        switch (j) {
            case 0:
                s->animId = ANIMATION_BOSS_EXTRA_CLAW;
                s->variant = 4;
                break;
            case 1:
                s->animId = ANIMATION_BOSS_EXTRA_CLAW;
                s->variant = 2;
                break;
            case 2:
                s->animId = ANIMATION_BOSS_EXTRA_CLAW;
                s->variant = 0;
                s->frameFlags |= 0x20;
                s->frameFlags |= 0xD;
                break;
            case 3:
                s->animId = ANIMATION_BOSS_EXTRA_CLAW;
                s->variant = 6;
                break;
        }
        s->x = I(boss->clawStates[j].qWorldX) - gCameraState.x;
        s->y = I(boss->clawStates[j].qWorldY) - gCameraState.y;
        tf->rotation = (boss->clawStates[j].angle - 0x280) & 0x3FF;
        tf->x = s->x;
        tf->y = s->y;
        tf->qScaleX = Q(1);
        tf->qScaleY = Q(1);
        SpriteAnim_Step(s);
        vram += 0x200;
        for (i = 0; i < ARRAY_COUNT(boss->armNodes[j]); i++) {
            boss->armNodes[j][i].qWorldX = boss->qWorldX;
            boss->armNodes[j][i].qWorldY = boss->qWorldY;
            s = &boss->sprArmLinks[j][i];
            s->tiles = vramTilesArmNode;
            s->animId = ANIMATION_BOSS_EXTRA_ARM_NODE;
            s->variant = 0;
            s->oamOrderBits = 0x4C0;
            s->scriptPos = 0;
            s->qFrameTimer = 0;
            s->lastVariantId = -1;
            s->playbackRate = 0x10;
            s->paletteSlot = 0;
            s->hitboxSlots[0].index = -1;
            s->frameFlags = 0x1000;
            if ((j != 0) || (i != 0)) {
                s->frameFlags |= 0x80000;
            }
            s->x = I(boss->armNodes[j][i].qWorldX) - gCameraState.x;
            s->y = I(boss->armNodes[j][i].qWorldY) - gCameraState.y;
            SpriteAnim_Step(s);
        }
    }

    s = &boss->sprSparkFx;
    s->tiles = NULL;
    boss->sparkVisible = 0;
}

void BossExtra_DisplayArmsForCutscene(BossExtraFight *boss)
{
    SpriteInstance *s;
    SpriteAffineParams *tf;
    u8 j;
    u8 i;

    for (j = 0; j < ARRAY_COUNT(boss->sprClaws); j++) {
        s = &boss->sprClaws[j];
        tf = &boss->tfClaws[j];
        s->x = I(boss->clawStates[j].qWorldX) - gCameraState.x;
        s->y = I(boss->clawStates[j].qWorldY) - gCameraState.y;

        if (j == 2) {
            tf->rotation = (boss->clawStates[j].angle - 0x280) & 0x3FF;
            tf->x = s->x;
            tf->y = s->y;
            SpriteXform_Apply(s, tf);
            SpriteAnim_Step(s);
            SpriteDraw_Emit(s);

            for (i = 0; i < ARRAY_COUNT(boss->sprArmLinks[2]); i++) {
                s = &boss->sprArmLinks[j][i];
                s->x = I(boss->armNodes[j][i].qWorldX) - gCameraState.x;
                s->y = I(boss->armNodes[j][i].qWorldY) - gCameraState.y;
                SpriteDraw_Emit(s);
            }
        } else {
            SpriteAnim_Step(s);
            SpriteDraw_Emit(s);
        }
    }
}

s32 BossExtra_LayoutArms(BossExtraFight *boss, u8 param1)
{
    PointS32 clawRestOffsets[4];
    u8 clawIdx;
    u8 chainCursor;
    u16 scratchAngle;
    s32 segmentLength;
    s32 offsetY;
    s32 offsetX;
    u16 angle;
    u8 nodeIdx;
    s32 baseY;
    s32 baseX;

    // TODO: Inline the rodata!
    memcpy(clawRestOffsets, kBossExtraArmRestOffsets, sizeof(clawRestOffsets));

    switch (param1) {
        case 0:
            for (clawIdx = 0, angle = 0x80; clawIdx < 4; clawIdx++, angle += 0x100) {
                boss->clawStates[clawIdx].qWorldX = boss->qWorldX + Q(clawRestOffsets[clawIdx].x);
                boss->clawStates[clawIdx].qWorldY = boss->qWorldY + Q(clawRestOffsets[clawIdx].y);
                boss->clawStates[clawIdx].angle = angle;
                for (nodeIdx = 0; nodeIdx < 6; nodeIdx++) {
                    boss->armNodes[clawIdx][nodeIdx].qWorldX = boss->qWorldX;
                    boss->armNodes[clawIdx][nodeIdx].qWorldY = boss->qWorldY;
                }
            }
            break;
        case 3:
            for (clawIdx = 0; clawIdx < 4; clawIdx++) {
                chainCursor = 0;
                angle = (clawIdx * 0x100) + 0x80;
                baseX = (COS(angle) * 0x1C) / 0x40;
                baseY = (SIN(angle) * 0x1C) / 0x40;
                switch (clawIdx) {
                    case 2:
                        if (boss->attackSide == 0) {
                            offsetX = kBossExtraArmNodeOffsetX[boss->armNodeReach[0]];
                            offsetX = -Q(offsetX);
                            offsetY = kBossExtraArmNodeOffsetY[boss->armNodeReach[0]];
                            offsetY = -Q(offsetY);
                            if (boss->armNodeReach[0] <= 0xCU) {
                                boss->clawStates[clawIdx].angle = 0x280;
                            } else {
                                boss->clawStates[clawIdx].angle = 0x200;
                            }
                        } else {
                            offsetX = kBossExtraArmNodeOffsetX[boss->clawReach[2]];
                            offsetX = -Q(offsetX);
                            offsetY = kBossExtraArmNodeOffsetY[boss->clawReach[2]];
                            offsetY = -Q(offsetY);
                            boss->clawStates[clawIdx].angle = 0x100;
                        }
                        boss->clawStates[clawIdx].qWorldX = boss->qWorldX + baseX + offsetX;
                        boss->clawStates[clawIdx].qWorldY = boss->qWorldY + baseY + offsetY;
                        chainCursor++;
                        for (nodeIdx = 0; nodeIdx < ARRAY_COUNT(boss->armNodes[clawIdx]); nodeIdx++, chainCursor++) {
                            if (boss->armNodeReach[chainCursor] != 0) {
                                offsetX = kBossExtraArmNodeOffsetX[boss->armNodeReach[chainCursor]];
                                scratchAngle = Q(offsetX);
                                offsetY = kBossExtraArmNodeOffsetY[boss->armNodeReach[chainCursor]];
                                offsetY = Q(offsetY);
                                boss->armNodes[clawIdx][nodeIdx].qWorldX = (boss->qWorldX + baseX) - scratchAngle;
                                boss->armNodes[clawIdx][nodeIdx].qWorldY = (boss->qWorldY + baseY) - offsetY;
                            } else {
                                boss->armNodes[clawIdx][nodeIdx].qWorldX = boss->qWorldX;
                                boss->armNodes[clawIdx][nodeIdx].qWorldY = boss->qWorldY;
                            }
                        }
                        break;

                    case 1:
                        if (boss->attackSide == 0) {
                            offsetX = kBossExtraArmNodeOffsetX[boss->armNodeReach[0]];
                            offsetX = -Q(offsetX);
                            offsetY = kBossExtraArmNodeOffsetY[boss->armNodeReach[0]];
                            offsetY = +Q(offsetY);
                            if (boss->armNodeReach[0] <= 12) {
                                boss->clawStates[clawIdx].angle = 0x180;
                            } else {
                                boss->clawStates[clawIdx].angle = 0x200;
                            }
                        } else {
                            offsetX = kBossExtraArmNodeOffsetX[boss->clawReach[1]];
                            offsetX = -Q(offsetX);
                            offsetY = kBossExtraArmNodeOffsetY[boss->clawReach[1]];
                            offsetY = +Q(offsetY);
                            boss->clawStates[clawIdx].angle = 0x300;
                        }
                        boss->clawStates[clawIdx].qWorldX = boss->qWorldX + baseX + offsetX;
                        boss->clawStates[clawIdx].qWorldY = boss->qWorldY + baseY + offsetY;
                        chainCursor++;
                        for (nodeIdx = 0; nodeIdx < 6; nodeIdx++, chainCursor++) {
                            if (boss->armNodeReach[chainCursor] != 0) {
                                offsetX = kBossExtraArmNodeOffsetX[boss->armNodeReach[chainCursor]];
                                scratchAngle = Q(offsetX);
                                offsetY = kBossExtraArmNodeOffsetY[boss->armNodeReach[chainCursor]];
                                offsetY = Q(offsetY);
                                boss->armNodes[clawIdx][nodeIdx].qWorldX = (boss->qWorldX + baseX) - scratchAngle;
                                boss->armNodes[clawIdx][nodeIdx].qWorldY = (boss->qWorldY + baseY) + offsetY;
                            } else {
                                boss->armNodes[clawIdx][nodeIdx].qWorldX = boss->qWorldX;
                                boss->armNodes[clawIdx][nodeIdx].qWorldY = boss->qWorldY;
                            }
                        }
                        break;
                }
            }
            break;
        case 4:
            for (clawIdx = 0; clawIdx < 4; clawIdx++) {
                angle = (clawIdx << 8) | 0x80;
                switch (clawIdx) {
                    case 3:
                        if (boss->armLength[1] != 0) {
                            baseX = (COS(angle) * 0x1C) / 0x40;
                            baseY = (SIN(angle) * 0x1C) / 0x40;
                            baseX = (baseX) + boss->qWorldX;
                            baseY = (baseY) + boss->qWorldY;
                            segmentLength = boss->armLength[1] / 6;
                            angle = 0x2C0;
                            scratchAngle = I(boss->armCurl[0]);
                            for (nodeIdx = 6; nodeIdx != 0; nodeIdx--) {
                                boss->armNodes[clawIdx][nodeIdx - 1].qWorldX = baseX;
                                boss->armNodes[clawIdx][nodeIdx - 1].qWorldY = baseY;
                                offsetX = (COS(angle) * segmentLength) / 0x4000;
                                offsetY = (SIN(angle) * segmentLength) / 0x4000;
                                baseX += offsetX;
                                baseY += offsetY;
                                // if (var_r6 == 1) {
                                //     var_r7 = (var_r7 - (temp_r3 >> 2)) & 0x3FF;
                                // } else if ((var_r6 >= 1) && (var_r6 <= 3)) {
                                //     var_r7 = (var_r7 + (temp_r3 >> 2)) & 0x3FF;
                                // } else {
                                //     var_r7 = (var_r7 - (u16)temp_r3) & 0x3FF;
                                // }
                                switch (nodeIdx) {
                                    case 1:
                                        angle = (angle - (scratchAngle >> 2)) & 0x3FF;
                                        break;
                                    case 2:
                                    case 3:
                                        angle = (angle + (scratchAngle >> 2)) & 0x3FF;
                                        break;
                                    default:
                                        angle = (angle - (u16)scratchAngle) & 0x3FF;
                                        break;
                                }
                            }

                            //                            boss->strc10C[sp24].unk14 = var_r7;
                            //                            boss->strc10C[sp24].qWorldX = var_sl;
                            //                            boss->strc10C[sp24].qWorldY = var_sb;
                            // goto set_strc10C;
                            boss->clawStates[clawIdx].angle = angle;
                            boss->clawStates[clawIdx].qWorldX = baseX;
                            boss->clawStates[clawIdx].qWorldY = baseY;
                        }
                        break;

                    case 0:
                        if (boss->armLength[2] != 0) {
                            baseX = (COS(angle) * 0x1C) / 0x40;
                            baseY = (SIN(angle) * 0x1C) / 0x40;
                            baseX = (baseX) + boss->qWorldX;
                            baseY = (baseY) + boss->qWorldY;
                            segmentLength = boss->armLength[2] / 6;
                            angle = 0x140;
                            scratchAngle = I(boss->armCurl[1]);

                            for (nodeIdx = 6; nodeIdx != 0; nodeIdx--) {
                                boss->armNodes[clawIdx][nodeIdx - 1].qWorldX = baseX;
                                boss->armNodes[clawIdx][nodeIdx - 1].qWorldY = baseY;
                                offsetX = (COS(angle) * segmentLength) / 0x4000;
                                offsetY = (SIN(angle) * segmentLength) / 0x4000;
                                baseX += offsetX;
                                baseY += offsetY;
                                switch (nodeIdx) {
                                    case 1:
                                        angle = (angle + (scratchAngle >> 2)) & 0x3FF;
                                        break;
                                    case 2:
                                    case 3:
                                        angle = (angle - (scratchAngle >> 2)) & 0x3FF;
                                        break;
                                    default:
                                        angle = (angle + scratchAngle) & 0x3FF;
                                        break;
                                }
                            }
                            {
                            set_strc10C:
                                boss->clawStates[clawIdx].angle = angle;
                                boss->clawStates[clawIdx].qWorldX = baseX;
                                boss->clawStates[clawIdx].qWorldY = baseY;
                            }
                        }
                        break;
                }
            }
            break;
        case 1:
            clawIdx = (u32)boss->activeClaw;
            baseX = (COS((boss->activeClaw << 8) + 0x80) * 0x1C) / 0x40;
            baseY = (SIN((boss->activeClaw << 8) + 0x80) * 0x1C) / 0x40;
            baseX = (baseX) + boss->qWorldX;
            baseY = (baseY) + boss->qWorldY;
            segmentLength = (s32)boss->armLength[1] / 6;
            offsetX = (COS(boss->aimAngle) * segmentLength) / 0x4000;
            offsetY = (SIN(boss->aimAngle) * segmentLength) / 0x4000;
            for (nodeIdx = 6; nodeIdx != 0; nodeIdx--) {
                boss->armNodes[clawIdx][nodeIdx - 1].qWorldX = baseX;
                boss->armNodes[clawIdx][nodeIdx - 1].qWorldY = baseY;
                baseX += offsetX;
                baseY += offsetY;
            }

            boss->clawStates[clawIdx].angle = boss->aimAngle;
            boss->clawStates[clawIdx].qWorldX = baseX;
            boss->clawStates[clawIdx].qWorldY = baseY;
            break;
        case 2:
            clawIdx = (u32)boss->activeClaw;
            baseX = (COS((boss->activeClaw << 8) + 0x80) * 0x1C) / 0x40;
            baseY = (SIN((boss->activeClaw << 8) + 0x80) * 0x1C) / 0x40;
            baseX = (baseX) + boss->qWorldX;
            baseY = (baseY) + boss->qWorldY;
            segmentLength = (s32)boss->armLength[1] / 6;
            offsetX = (COS(boss->aimAngle) * segmentLength) / 0x4000;
            offsetY = (SIN(boss->aimAngle) * segmentLength) / 0x4000;
            for (nodeIdx = 6; nodeIdx != 0; nodeIdx--) {
                boss->armNodes[clawIdx][nodeIdx - 1].qWorldX = baseX;
                boss->armNodes[clawIdx][nodeIdx - 1].qWorldY = baseY;
                baseX += offsetX;
                baseY += offsetY;
            }

            boss->clawStates[clawIdx].angle = boss->beamAngle;
            boss->clawStates[clawIdx].qWorldX = baseX;
            boss->clawStates[clawIdx].qWorldY = baseY;
            break;
        case 5: {
            angle = boss->rotation;
            angle = (angle + 0x80) & 0x3FF;
            for (clawIdx = 0; clawIdx < 4; clawIdx++) {
                baseX = (COS(angle) * 0x1C) / 0x40;
                baseY = (SIN(angle) * 0x1C) / 0x40;
                baseX += boss->qWorldX;
                baseY += boss->qWorldY;

                for (nodeIdx = 6, scratchAngle = angle; nodeIdx != 0; nodeIdx--) {
                    if (boss->armNodeReach[nodeIdx] != 0) {
                        offsetX = (COS(scratchAngle) * boss->armNodeReach[nodeIdx]) / 0x40;
                        offsetY = (SIN(scratchAngle) * boss->armNodeReach[nodeIdx]) / 0x40;
                    } else {
                        offsetX = 0;
                        offsetY = 0;
                    }
                    baseX += offsetX;
                    baseY += offsetY;
                    boss->armNodes[clawIdx][nodeIdx - 1].qWorldX = baseX;
                    boss->armNodes[clawIdx][nodeIdx - 1].qWorldY = baseY;
                    scratchAngle = (scratchAngle + 0x20) & 0x3FF;
                }

                if (boss->armNodeReach[nodeIdx] != 0) {
                    offsetX = (COS(scratchAngle) * boss->armNodeReach[nodeIdx]) / 0x40;
                    offsetY = (SIN(scratchAngle) * boss->armNodeReach[nodeIdx]) / 0x40;
                } else {
                    offsetX = 0;
                    offsetY = 0;
                }
                if ((boss->armNodesActive == 0) && (boss->armNodeReach[0] == 0)) {
                    boss->clawStates[clawIdx].angle = angle;
                } else {
                    boss->clawStates[clawIdx].angle = scratchAngle;
                }
                boss->clawStates[clawIdx].qWorldX = baseX + offsetX;
                boss->clawStates[clawIdx].qWorldY = baseY + offsetY;
                angle = (angle + 0x100) & 0x3FF;
            }
        } break;
        case 6: {
            clawIdx = 2;
            angle = (clawIdx * 0x100) + 0x80;
            if (boss->armLength[1] != 0) {
                baseX = (COS(angle) * 0x1C) / 0x40;
                baseY = (SIN(angle) * 0x1C) / 0x40;
                baseX = (baseX) + boss->qWorldX;
                baseY = (baseY) + boss->qWorldY;
                segmentLength = boss->armLength[1] / 6;
                angle = (u16)(boss->armCurl[1] >> 8);
                scratchAngle = boss->armCurl[0] / 0x100;
                for (nodeIdx = 6; nodeIdx != 0; nodeIdx--) {
                    s32 jIndex = 2;
                    boss->armNodes[jIndex][nodeIdx - 1].qWorldX = baseX;
                    boss->armNodes[jIndex][nodeIdx - 1].qWorldY = baseY;
                    offsetX = (COS(angle) * segmentLength) / 0x4000;
                    offsetY = (SIN(angle) * segmentLength) / 0x4000;
                    baseX += offsetX;
                    baseY += offsetY;
                    angle = (angle + scratchAngle) & 0x3FF;
                }
                boss->clawStates[clawIdx].angle = angle;
                boss->clawStates[clawIdx].qWorldX = baseX;
                boss->clawStates[clawIdx].qWorldY = baseY;
            }
            break;
        }
    }
    boss->armLayoutApplied = param1;
    return 0;
}

void BossExtra_AimArmAtPlayer(BossExtraFight *boss, u8 param1)
{
    s32 qWorldX, qWorldY;
    s16 targetY;
    PlayerActor *p = boss->duoPlayers[0];
    u32 len;
    s16 x, y;
    s32 clawIdx;
    s32 deltaY;
    s32 deltaX;

    switch (param1) {
        case 0:
            qWorldX = p->qWorldX + Q(gCameraState.wrapDeltaX);
            qWorldY = p->qWorldY;
            if (qWorldY <= boss->qWorldY) {
                clawIdx = 2;
            } else {
                clawIdx = 1;
            }

            if (qWorldX <= (boss->qWorldX - Q(168))) {
                x = I(boss->qWorldX) - 168;
            } else {
                if (qWorldX >= boss->clawStates[clawIdx].qWorldX) {
                    x = I(boss->clawStates[clawIdx].qWorldX);
                } else {
                    x = I(qWorldX);
                }
            }

            if (qWorldY <= boss->qWorldY - Q(32)) {
                targetY = (I(boss->qWorldY) - 32);
            } else if (qWorldY >= (s32)(boss->qWorldY + Q(32))) {
                targetY = (I(boss->qWorldY) + 32);
            } else {
                targetY = I(qWorldY);
            }
            deltaX = Q(x);
            {
                u32 targetYCopy = targetY;
                deltaY = Q(targetY);
                x -= I(boss->clawStates[clawIdx].qWorldX);
                y = (targetY - I(boss->clawStates[clawIdx].qWorldY));
                boss->aimAngle = Sprite_CalcVectorAngle(y, x);
            }
            deltaX -= boss->clawStates[clawIdx].qWorldX;
            deltaY = deltaY - boss->clawStates[clawIdx].qWorldY;
            len = Sqrt(SQUARED(deltaX) + SQUARED(deltaY));
            boss->armLength[0] = len;
            boss->armLength[1] = 0;
            boss->clawStates[2].extendSpeed = 0x800;
            boss->activeClaw = clawIdx;
            break;
        case 1:
            clawIdx = boss->activeClaw;
            {
                x = I(p->qWorldX) + gCameraState.wrapDeltaX;
                x -= I(boss->clawStates[clawIdx].qWorldX);
                y = I(p->qWorldY) - I(boss->clawStates[clawIdx].qWorldY);
                boss->beamAngle = (u16)Sprite_CalcVectorAngle(y, x);
            }
            break;
    }
}

void BossExtra_ActionArmBeam(BossExtraFight *boss)
{
    SpriteInstance *s;

    switch (boss->step) {
        case 0:
            boss->attackSide = 0;
            boss->activeClaw = 0;
            boss->attackRandomBits = LCG_NEXT_U32();
            boss->actionState[1] = 0;
            /* fallthrough */
        case 1010:
            boss->step = 1000;
            boss->timer = 0x3C;
            BossExtra_SetClawVariantInline(boss, 0);
            /* fallthrough */
        case 1000: {
            if (--boss->timer == 0) {
                u16 *pUnkF2 = &boss->attackRandomBits;
                u32 flag = (1 << boss->attackSide) & *pUnkF2;
                if ((((u32)boss->attackSide <= 4U) && flag) || (boss->attackSide == 0)) {
                    boss->attackSide += 1;
                    boss->timer = 0x3C;
                    BossExtra_SetClawVariantInline(boss, 1);
                    boss->step = 10;
                } else {
                    boss->step = 2000;
                }
            }
        } break;
        case 10:
            if (--boss->timer == 0) {
                boss->step = 100;
                m4aSongNumStart(SFX_EXTRA_BOSS_FIRE);
            } else if (boss->timer == 0xA) {
                BossExtra_AimArmAtPlayer(boss, 0U);
            }
            BossExtra_LayoutArms(boss, 0U);
            break;
        case 100:
            if (boss->armLength[0] > boss->armLength[1]) {
                boss->armLength[1] += boss->clawStates[2].extendSpeed;
            } else {
                boss->timer = 60;
                boss->step = 20;
            }

            BossExtra_LayoutArms(boss, 1U);
            break;
        case 20:
            BossExtra_LayoutArms(boss, 1U);
            if (--boss->timer == 0) {
                boss->step = 200;
            } else if (boss->timer == 10) {
                BossExtra_AimArmAtPlayer(boss, 1U);
            }
            break;
        case 200:
            boss->step = 300;
            if (boss->lives > 2U) {
                boss->timer = 0x78;
                boss->actionState[1] = 0;
            } else {
                if (boss->beamAngle < 0x200) {
                    boss->armCurl[0] = 1;
                } else {
                    boss->armCurl[0] = 0;
                }
                boss->armCurl[1] = 0;
                boss->actionState[1] = 1;
            }
            m4aSongNumStart(SFX_EXTRA_BOSS_BEAM_CHARGE);
            BossExtra_FillWindowBuffer(0);
            BossExtra_LayoutArms(boss, 2U);
            break;
        case 300:
            gDisplayControl |= DISPCNT_WIN0_ON;
            gWindowRegs[0] = WIN_RANGE(0, 160);
            gWindowRegs[2] = WIN_RANGE(0, 240);
            gWindowRegs[4] = 0x3F;
            gWindowRegs[5] = 0x18;
            gBlendRegs.ctrlBits = 0x3FBF;
            gBlendRegs.alphaWeights = 8;
            gBlendRegs.fadeAmount = 8;
            boss->step = 310;
            /* fallthrough */
        case 310: {
            s32 x, y;
            BossExtra_LayoutArms(boss, 2U);
            x = I(boss->clawStates[boss->activeClaw].qWorldX) - gCameraState.x;
            y = I(boss->clawStates[boss->activeClaw].qWorldY) - gCameraState.y;
            BossExtra_DrawBeamWindow(x, y, boss->beamAngle);
            if (boss->actionState[1] == 0) {
                if (--boss->timer == 0) {
                    boss->step = 320;
                }
            } else {
                if (boss->armCurl[0] != 0) {
                    boss->beamAngle = (boss->beamAngle + 8) & 0x3FF;
                } else {
                    boss->beamAngle = (boss->beamAngle - 8) & 0x3FF;
                }
                boss->armCurl[1] += 8;
                if (boss->armCurl[1] >= 0x600) {
                    boss->step = 320;
                }
            }
            BossExtra_EnableBeamHit(boss);
        } break;

        case 320:
            gDisplayControl &= ~DISPCNT_WIN0_ON;
            gWindowRegs[4] = 0;
            gWindowRegs[5] = 0;
            gBlendRegs.ctrlBits = 0;
            gBlendRegs.alphaWeights = 0;
            gBlendRegs.fadeAmount = 0;
            gCoreFlags &= ~4;
            boss->step = 500;
            BossExtra_LayoutArms(boss, 1U);
            break;

        case 500:
            if (boss->armLength[1] != 0) {
                boss->armLength[1] -= boss->clawStates[2].extendSpeed;
            } else {
                boss->step = 1010;
            }
            BossExtra_LayoutArms(boss, 1U);
            break;
        case 2000:
            boss->actionState[0] = 0;
            break;

        case 6000:
            if (--boss->timer == 0) {
                boss->step = 0;
            }
            break;
    }
}

void BossExtra_ActionMissiles(BossExtraFight *boss)
{
    u8 i;

    switch (boss->step) {
        case 0x0: {
            boss->armNodesActive = 0;

            for (i = 0; i < ARRAY_COUNT(boss->armNodeReach); i++) {
                boss->armNodeReach[i] = 0;
                boss->clawReach[i] = 0;
            }

            boss->attackSide = 0;
            boss->actionState[2] = 0;
            boss->actionState[1] = 0;
            boss->timer = 1;
            boss->step = 100;
            m4aSongNumStart(SFX_EXTRA_BOSS_FIRE);

            BossExtra_SetClawVariantInline(boss, 1);

            BossExtra_LayoutArms(boss, 0U);
        } break;

        case 100: {
            if (--boss->timer == 0) {
                boss->timer = 0x14;
                if (boss->armNodesActive < ARRAY_COUNT(boss->armNodeReach)) {
                    if (++boss->armNodesActive == 6) {
                        boss->timer -= 4;
                    }
                }
            }
            for (i = 0; i < boss->armNodesActive; i++) {
                boss->armNodeReach[i] += 1;
            }
            if (boss->armNodeReach[0] >= 120) {
                boss->timer = 0x3C;
                boss->step = 110;
            }
            BossExtra_LayoutArms(boss, 3U);
        } break;

        case 110: {
            if (--boss->timer == 0) {
                boss->attackSide = 1;
                for (i = 1; i < 3; i++) {
                    u8 unusedByte;
                    boss->clawReach[i] = 120;
                    boss->clawStates[i].timer = kBossExtraMissileDelays[LCG_NEXT_U32() % ARRAY_COUNT(kBossExtraMissileDelays)];

                    if (i == 2) {
                        boss->clawStates[i].angle = 0x100;
                    } else {
                        boss->clawStates[i].angle = 0x300;
                    }
                    boss->clawStates[i].reachDir = 1;
                    boss->clawStates[i].state = 0;
                }
                boss->timer = 0x258;
                boss->step = 200;
            }
            BossExtra_LayoutArms(boss, 3U);
        } break;

        case 200: {
            BossExtra_LayoutArms(boss, 3U);
            for (i = 1; i < 3; i++) {
                switch (boss->clawStates[i].state) {
                    case 0:
                        if (--boss->clawStates[i].timer == 0) {
                            boss->clawStates[i].timer = 30;
                            boss->clawStates[i].state = 10;
                        } else if (boss->clawStates[i].reachDir == 0) {
                            if (++boss->clawReach[i] > 105) {
                                boss->clawStates[i].reachDir ^= 1;
                            }
                        } else {
                            if (--boss->clawReach[i] < 21) {
                                boss->clawStates[i].reachDir ^= 1;
                            }
                        }
                        break;
                    case 10:
                        if (--boss->clawStates[i].timer == 0) {
                            u8 *flagBytes = &((u8 *)boss)[i];
                            if (flagBytes[1] != 0) {
                                boss->clawStates[i].timer = 1;
                            } else {
                                BossExtra_LaunchMissile(boss, i);
                                boss->clawStates[i].timer = 0x1E;
                                boss->clawStates[i].state = 0x14;
                            }
                        }
                        break;
                    case 20:
                        if (--boss->clawStates[i].timer == 0) {
#ifndef NON_MATCHING
                            // TODO: Fake-match
                            register u32 randomState asm("r4") = gRngState * 0x196225;
                            register u32 c asm("r5") = 0x3C6EF35F;
                            u32 off;
                            randomState += c;
                            gRngState = randomState;
                            off = (randomState % ARRAY_COUNT(kBossExtraMissileDelays)) << 1;
                            {
                                const u16 *tbl = kBossExtraMissileDelays;
                                asm("" : "+r"(tbl));
                                off += (u32)tbl;
                                boss->clawStates[i].timer = *(const u16 *)off;
                            }
                            {
                                register u32 randomBit asm("r1") = randomState * 0x196225;
                                randomBit += c;
                                gRngState = randomBit;
                                randomBit &= 1;
                                boss->clawStates[i].reachDir = randomBit;
                            }
                            boss->clawStates[i].state = 0;
#else
                            boss->clawStates[i].timer = kBossExtraMissileDelays[LCG_NEXT_U32() % ARRAY_COUNT(kBossExtraMissileDelays)];
                            boss->clawStates[i].reachDir = LCG_NEXT_U32() % 2u;
                            boss->clawStates[i].state = 0;
#endif
                        }
                        break;
                }
            }
            if ((boss->timer == 0) || (--boss->timer == 0)) {
                if ((boss->actionState[1] == 0) && (boss->actionState[2] == 0)) {
                    boss->step = 210;
                }
            }
        } break;

        case 210:
            for (i = 1; i < 3; i++) {
                if (boss->clawReach[i] < 120) {
                    boss->clawReach[i]++;
                }
            }

            if (boss->clawReach[1] == 120 && boss->clawReach[2] == 120) {
                boss->attackSide = 0;
                boss->step = 500;
            }
            BossExtra_LayoutArms(boss, 3U);
            break;

        case 500:
            for (i = 0; i < boss->armNodesActive; i++) {
                if (boss->armNodeReach[i] != 0) {
                    boss->armNodeReach[i]--;
                }
            }
            if (boss->armNodeReach[0] == 0) {
                boss->actionState[0] = 0;
                BossExtra_SetClawVariantInline(boss, 0);
            }

            BossExtra_LayoutArms(boss, 3U);
            break;
        case 510:
            if (--boss->timer == 0) {
                boss->step = 0;
            }
            BossExtra_LayoutArms(boss, 3U);
            break;
    }
}

// TODO: Fake-match!
void BossExtra_ActionElectricArc(BossExtraFight *boss)
{
    s32 bandHalfHeight;
    u16 armSelect;
    s16 screenX;
    s16 screenY;
    s32 armSelectCopy;
    SpriteInstance *s;

    switch (boss->step) {
        case 0:
            boss->attackSide = LCG_NEXT_U32() & 1;
            boss->armLength[0] = 0x7800;
            boss->armLength[1] = 0;
            boss->armLength[2] = 0;
            boss->clawStates[2].extendSpeed = 0x200;
            boss->armCurl[0] = 0;
            boss->armCurl[1] = 0;
            boss->timer = 0;
            boss->step = 100;
            m4aSongNumStart(SFX_ELECTRIC_ARC);

            BossExtra_SetClawVariantInline(boss, 1);
            break;
        case 10:
            if (--boss->timer == 0) {
                boss->attackSide ^= 1;
                boss->step = 100;
            }
            break;
        case 100: {
            if (boss->attackSide != 0) {
                armSelect = 2;
            } else {
                armSelect = 1;
            }
            armSelectCopy = armSelect;
            if (boss->armLength[0] > boss->armLength[armSelect]) {
                boss->armLength[armSelect] += boss->clawStates[2].extendSpeed;
            } else {
                m4aSongNumStart(SFX_ELECTRIC_ARC);
                boss->step = 110;
            }
            boss->armCurl[armSelectCopy - 1] += 0x180;
            BossExtra_LayoutArms(boss, 4U);
        } break;
        case 110: {
            if (boss->attackSide != 0) {
                armSelect = 1;
            } else {
                armSelect = 2;
            }
            armSelectCopy = armSelect;
            if (boss->armLength[0] > boss->armLength[armSelectCopy]) {
                boss->armLength[armSelect] += boss->clawStates[2].extendSpeed;
            } else {
                boss->timer = 0x3C;
                boss->step = 200;
            }
            boss->armCurl[armSelectCopy - 1] += 0x180;
            BossExtra_LayoutArms(boss, 4U);
        } break;
        case 200:
            if (--boss->timer == 0) {
                BossPalAnim_Create(0x505, 0, 0x21C, 1U);
                boss->step = 300;
            }
            BossExtra_LayoutArms(boss, 4U);
            break;
        case 300: {
            SpriteInstance *s;
            gDisplayControl |= (DISPCNT_WIN0_ON | DISPCNT_BG0_ON);
            gWindowRegs[0] = WIN_RANGE(0, DISPLAY_WIDTH);
            gWindowRegs[2] = WIN_RANGE(0, DISPLAY_HEIGHT);
            gWindowRegs[WINREG_WININ] = 0x3F;
            gWindowRegs[WINREG_WINOUT] = 24;
            gBlendRegs.ctrlBits = 0x3841;
            gBlendRegs.alphaWeights = 0xC0C;
            gBlendRegs.fadeAmount = 0xC;
            boss->sparkVisible = 1;
            s = &boss->sprSparkFx;
            s->animId = kBossExtraSparkAnimPairs[0][0];
            s->variant = kBossExtraSparkAnimPairs[0][1];
            s->lastVariantId = -1;
            boss->aimAngle = 0;
            m4aSongNumStart(SFX_ELECTRIC_ARC_B);
            boss->step = 330;
        }
            /* fallthrough */
        case 330:
            boss->aimAngle += 4;
            if (boss->aimAngle >= 0x100) {
                s32 unkED;
                SpriteInstance *s;
                if (boss->attackSide == 0) {
                    u32 unkED_0 = 5;
                    boss->motionMode = unkED_0;
                } else {
                    unkED = 6;
                    boss->motionMode = unkED;
                }
                boss->timer = 0xB4;
                s = &boss->sprSparkFx;
                s->animId = kBossExtraSparkAnimPairs[1][0];
                s->variant = (u8)kBossExtraSparkAnimPairs[1][1];
                s->lastVariantId = -1;
                boss->step = 340;
            }
            screenX = I(boss->qWorldX) - gCameraState.x;
            screenY = (I(boss->qWorldY) - gCameraState.y);
            bandHalfHeight = (SIN(boss->aimAngle) * 24) / 0x4000;
            BossExtra_FillBeamBand(screenX - 88, screenY, bandHalfHeight);
            BossExtra_EnableBandHit(boss, screenX - 88, screenY, bandHalfHeight);
            BossExtra_LayoutArms(boss, 4U);
            gBgScrollShadow[0][0] = 344 - screenX;
            gBgScrollShadow[0][1] = 24 - screenY;
            break;
        case 340: {
            if (boss->motionDone != 0) {
                u32 unkED = 4;
                boss->motionMode = unkED;
                {
#ifndef NON_MATCHING
                    u32 stateValue;
                    asm("mov %0, #0xAF\n"
                        "lsl %0, #1\n"
                        : "=r"(stateValue));
#else
                    u32 stateValue = 350;
#endif
                    boss->step = stateValue;
                }
            }
            screenX = I(boss->qWorldX) - gCameraState.x;
            screenY = I(boss->qWorldY) - gCameraState.y;
            BossExtra_FillBeamBand(screenX - 88, screenY, 24);
            BossExtra_EnableBandHit(boss, screenX - 88, screenY, 24);
            BossExtra_LayoutArms(boss, 4U);
            gBgScrollShadow[0][0] = 344 - screenX;
            gBgScrollShadow[0][1] = 24 - screenY;
            break;
            case 350:
                if (boss->motionDone != 0) {
                    SpriteInstance *s;
                    boss->motionMode = 0;
                    s = &boss->sprSparkFx;
                    s->animId = kBossExtraSparkAnimPairs[0][0];
                    s->variant = kBossExtraSparkAnimPairs[0][1];
                    s->lastVariantId = -1;
                    boss->step = 360;
                }
                screenX = I(boss->qWorldX) - gCameraState.x;
                screenY = I(boss->qWorldY) - gCameraState.y;
                BossExtra_FillBeamBand(screenX - 88, screenY, 24);
                BossExtra_EnableBandHit(boss, screenX - 88, screenY, 24);
                BossExtra_LayoutArms(boss, 4U);
                gBgScrollShadow[0][0] = 344 - screenX;
                gBgScrollShadow[0][1] = 24 - screenY;
        } break;

        case 360: {
            boss->aimAngle -= 4;
            if (boss->aimAngle == 0) {
                SpriteInstance *s;
                gDisplayControl &= ~(DISPCNT_WIN0_ON | DISPCNT_BG0_ON);
                gWindowRegs[WINREG_WININ] = 0;
                gWindowRegs[WINREG_WINOUT] = 0;
                gBlendRegs.ctrlBits = 0;
                gBlendRegs.alphaWeights = 0;
                gBlendRegs.fadeAmount = 0;
                gCoreFlags &= ~SYS_FLAG_HBLANK_BUFFER_COPY;
                s = &boss->sprSparkFx;
                s->animId = kBossExtraSparkAnimPairs[2][0];
                s->variant = (u8)kBossExtraSparkAnimPairs[2][1];
                s->lastVariantId = -1;
                boss->step = 500;
            }
#ifndef NON_MATCHING
            // TODO: Match without volatile pointer
            if (*(volatile u16 *)&boss->aimAngle != 0)
#else
            if (boss->aimAngle != 0)
#endif
            {
                screenX = I(boss->qWorldX) - gCameraState.x;
                screenY = I(boss->qWorldY) - gCameraState.y;
                bandHalfHeight = (SIN(boss->aimAngle) * 24) / 0x4000;
                BossExtra_FillBeamBand(screenX - 88, screenY, bandHalfHeight);
                BossExtra_EnableBandHit(boss, screenX - 88, screenY, bandHalfHeight);
            }
            BossExtra_LayoutArms(boss, 4U);
            gBgScrollShadow[0][0] = 344 - screenX;
            gBgScrollShadow[0][1] = 24 - screenY;
        } break;
        case 500: {
            if (boss->armLength[1] != 0) {
                boss->armLength[1] -= boss->clawStates[2].extendSpeed;
                boss->armLength[2] -= boss->clawStates[2].extendSpeed;
            } else {
                boss->sparkVisible = 0;
                boss->actionState[0] = 0;
                BossExtra_SetClawVariantInline(boss, 0);
            }
            boss->armCurl[0] -= 0x180;
            boss->armCurl[1] -= 0x180;
            BossExtra_LayoutArms(boss, 4U);
        } break;
    }
}

// (100.00%) https://decomp.me/scratch/YsDC7
// TODO: Fake-match!
void BossExtra_ActionSpin(BossExtraFight *boss)
{
    u8 stepIdx;
    u8 nodeIdx;
    s32 unusedTimer, unkED;

    switch (boss->step) {
        case 0: {
            boss->rotation = 0;
            boss->reservedBA = 0;
            boss->armNodesActive = 0;

            for (nodeIdx = 0; nodeIdx < ARRAY_COUNT(boss->armNodeReach); nodeIdx++) {
                boss->armNodeReach[nodeIdx] = 0;
            }

            boss->motionMode = 1;
            boss->timer = boss->motionMode - 1;
            boss->step = 10;
        } break;

        case 10: {
            if (boss->motionDone != 0) {
                boss->motionMode = 0;
                {
#ifndef NON_MATCHING
                    s32 *spinAnglePtr = &boss->qSpinAngle;
                    s32 zeroValue;
                    asm("mov %0, #0" : "=r"(zeroValue));
                    *spinAnglePtr = zeroValue;
#else
                    boss->qSpinAngle = 0;
#endif
                    boss->qSpinProgress = boss->qSpinAngle;
                }
                m4aSongNumStart(SFX_TAIL_SPIN_LOOP);
                BossExtra_SetClawVariantInline(boss, 1);
                boss->step = 100;
            }
        } break;

        case 100: {
            if (boss->armNodesActive < ARRAY_COUNT(boss->armNodeReach) - 1) {
                if (++boss->armNodeReach[boss->armNodesActive] > 0x17U) {
                    boss->armNodesActive += 1;
                }
            }
            boss->timer++;
            stepIdx = I(boss->qSpinProgress) / 0x400;
            boss->qSpinAngle = (boss->qSpinAngle - kBossExtraSpinSteps[stepIdx]) % 0x40000u;
            boss->rotation = (boss->qSpinAngle >> 8);
            boss->qSpinProgress += kBossExtraSpinSteps[stepIdx];
            if (boss->qSpinProgress >= 0xC0000) {
                boss->qSpinProgress -= 0x80000;
                boss->step = 0x6E;
            }
            BossExtra_LayoutArms(boss, 5U);
        } break;

        case 110: {
            if (boss->armNodesActive != 0) {
                if (--boss->armNodeReach[boss->armNodesActive - 1] == 0) {
                    boss->armNodesActive -= 1;
                }
            }
            boss->qSpinAngle = (boss->qSpinAngle - kBossExtraSpinSteps[2]) % 0x40000u;
            boss->rotation = I(boss->qSpinAngle);
            boss->qSpinProgress -= kBossExtraSpinSteps[2];
            if (boss->qSpinProgress <= 0) {
                boss->rotation = 0;
                m4aSongNumStop(SFX_TAIL_SPIN_LOOP);
                BossExtra_SetClawVariantInline(boss, 0);
                boss->step = 200;
            }

            BossExtra_LayoutArms(boss, 5U);
        } break;

        case 200: {
            u32 unkED = 2;
            boss->motionMode = unkED;
            boss->step = 210;
        } break;

        case 210: {
            if (boss->motionDone != 0) {
                boss->motionMode = 0;
                boss->actionState[0] = 0;
            }
        } break;
    }
}

void BossExtra_ActionDefeated(BossExtraFight *boss)
{
    switch (boss->step) {
        case 0x0:
            boss->timer = 240;
            boss->step = 10;
            break;

        case 10:
            if (--boss->timer == 0) {
                boss->timer = 120;
                boss->step = 100;
            }
            break;

        case 100:
            if (1 & (u16)boss->timer) {
                boss->displayMode ^= 1;
            }
            if (--boss->timer == 0) {
                boss->timer = 180;
                {
                    s32 modeValue = 8;
                    boss->motionMode = modeValue;
                }
                boss->qMoveVelX = -Q(2);
                boss->qMoveVelY = -Q(1);
                BossExtra_SetBodyAnimStateInline(boss, 150);
                boss->step = 200;
            }
            break;

        case 200:
            if (--boss->timer == 0) {
                boss->displayMode = 0;
                boss->motionMode = 0;
                boss->hitPhase = 3000;
                boss->step = 300;
            }
            break;

        case 300:
            break;
    }
    BossExtra_LayoutArms(boss, boss->armLayout);
}

void BossExtra_ActionIdleAfterPlayerDeath(BossExtraFight *boss)
{
    switch (boss->step) {
        case 0:
            boss->timer = 1;
            boss->step = 1000;

            if (DISPCNT_WIN0_ON & gDisplayControl) {
                gDisplayControl &= ~(DISPCNT_WIN0_ON | DISPCNT_BG0_ON);
                gWindowRegs[WINREG_WININ] = 0;
                gWindowRegs[WINREG_WINOUT] = 0;
                gBlendRegs.ctrlBits = 0;
                gBlendRegs.alphaWeights = 0;
                gBlendRegs.fadeAmount = 0;
                gCoreFlags &= ~SYS_FLAG_HBLANK_BUFFER_COPY;
            }
            break;

        case 1000:
            break;
    }
    BossExtra_LayoutArms(boss, boss->armLayout);
}

void BossExtra_ActionCutscene(BossExtraFight *boss)
{
    EggmanEscapeScene *sceneEggman = TASK_PAYLOAD(boss->escapeSceneTask);

    switch (boss->step) {
        case 0: {
            boss->timer = 0x78;
            boss->step = 10;
        } break;

        case 10: {
            if (--boss->timer == 0) {
                boss->step = 100;
            }
        } break;

        case 100: {
            boss->armLength[0] = 0x8C00;
            boss->armLength[1] = 0;
            boss->clawStates[2].extendSpeed = 0x400;
            boss->armCurl[0] = 0;
            boss->armCurl[1] = 0x36000;
            m4aSongNumStart(SFX_EXTRA_BOSS_FIRE);
            boss->step = 110;
        } break;

        case 110: {
            if (boss->armLength[0] > boss->armLength[1]) {
                boss->armLength[1] += boss->clawStates[2].extendSpeed;
            } else {
                sceneEggman->actors[0].state = 0x42E;
                boss->timer = 0x3C;
                boss->step = 120;
            }
            boss->armCurl[0] += 0x180;
            BossExtra_LayoutArms(boss, 6U);
        } break;

        case 120: {
            if (--boss->timer == 0) {
                boss->step = 130;
            }
            BossExtra_LayoutArms(boss, 6U);
        } break;

        case 130: {
            boss->armCurl[1] -= Q(2);
            if (I(boss->armCurl[1]) <= 0x2E0) {
                sceneEggman->actors[0].state = 0x438;
                boss->step = 140;
            }

            BossExtra_LayoutArms(boss, 6U);
            sceneEggman->actors[0].qPos.x = boss->clawStates[2].qWorldX;
            sceneEggman->actors[0].qPos.y = boss->clawStates[2].qWorldY;
            sceneEggman->actors[1].qPos.x = sceneEggman->actors[0].qPos.x;
            sceneEggman->actors[1].qPos.y = sceneEggman->actors[0].qPos.y;
        } break;

        case 140: {
            boss->armCurl[0] -= Q(8);
            if (boss->armCurl[0] <= -Q(106)) {
                sceneEggman->actors[0].state = 0x44C;
                boss->timer = 0x78;
                boss->step = 150;
            }
            BossExtra_LayoutArms(boss, 6U);
            sceneEggman->actors[0].qPos.x = boss->clawStates[2].qWorldX;
            sceneEggman->actors[0].qPos.y = boss->clawStates[2].qWorldY;
            sceneEggman->actors[1].qPos.x = sceneEggman->actors[0].qPos.x;
            sceneEggman->actors[1].qPos.y = sceneEggman->actors[0].qPos.y;
        } break;

        case 150: {
            if (--boss->timer == 0) {
                boss->clawStates[2].extendSpeed = -Q(4);
                boss->step = 160;
            }
            BossExtra_LayoutArms(boss, 6U);
        } break;

        case 160: {
            if (boss->armCurl[0] != 0) {
                boss->armCurl[0] += Q(4);
                if (boss->armCurl[0] >= 0) {
                    boss->armCurl[0] = 0;
                }
            }
            if (I(boss->armCurl[1]) != 0x2C0) {
                boss->armCurl[1] -= Q(1);
            }
            boss->armLength[1] += boss->clawStates[2].extendSpeed;
            if (boss->armLength[1] <= 0) {
                boss->armLength[1] = 0;
                boss->timer = 0x3C;
                boss->step = 200;
            }
            BossExtra_LayoutArms(boss, 6U);
        } break;

        case 200: {
            if (--boss->timer == 0) {
                boss->orbitAngle = Sprite_CalcVectorAngle(-80, 120);
                boss->orbitRadius = 0;
                boss->qMoveVelX = 0;
                {
                    s32 unkED = 3;
                    boss->motionMode = unkED;
                }
                boss->step = 210;
            }
        } break;

        case 210: {
            boss->qMoveVelX += 0x80;
            boss->orbitRadius += I(boss->qMoveVelX);
            if (boss->orbitRadius >= 200) {
                boss->step = 220;
            }
        } break;

        case 220: {
            gRunningTask->entryFn = BossExtra_TaskDestroySelf;
            boss->step = 1000;
        } break;
    }
}

void BossExtra_UpdateHitState(BossExtraFight *boss)
{
    PlayerActor *player;
    PlayerActor *partner;
    s16 unusedTimer;
    u16 sparkAngle;
    u32 sparkRadius;
    u8 unusedByte;

    switch (boss->hitPhase) {
        case 0:
            if (BossExtra_CheckWeakPointHit(boss, 0U)) {
                BossExtra_ApplyHitEvent(boss, 0U);
            }
            break;
        case 10:
            if (--boss->hitTimer != 0) {
                if (BossExtra_CheckWeakPointHit(boss, 1U)) {
                    BossExtra_ApplyHitEvent(boss, 1U);
                }
            } else {
                BossExtra_SetBodyAnimStateInline(boss, 100);
                boss->hitPhase = 0;
            }
            break;
        case 100:
            if (--boss->damageCooldown == 0) {
                if (boss->lives != 0) {
                    boss->hitTimer -= 120;
                    if (boss->hitTimer <= 0) {
                        boss->hitTimer = 0;
                        boss->hitPhase = 0;
                    } else {
                        boss->hitPhase = 10;
                    }
                } else {
                    if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
                        if (gStageData.playerIndex != 0) {
                            boss->hitPhase = 0x6E;
                        } else {
                            MpSync_QueueBossEvent(1U, 0U);
                            BossExtra_BeginDefeat(boss);
                            boss->hitTimer = 120;
                            boss->hitPhase = 1000;
                        }
                    } else {
                        BossExtra_BeginDefeat(boss);
                        boss->hitTimer = 120;
                        boss->hitPhase = 1000;
                    }
                    boss->duoPlayers[0]->ringCollectBlocked = 1;
                    boss->duoPlayers[1]->ringCollectBlocked = 1;
                    player = boss->duoPlayers[0];
                    player->moveState |= MOVE_FLAG_IGNORE_INPUT;
                    partner = boss->duoPlayers[1];
                    partner->moveState |= MOVE_FLAG_IGNORE_INPUT;
                }
                if (boss->hitPhase == 10) {
                    return;
                }
                BossExtra_SetBodyAnimStateInline(boss, 100);
            }
            break;
        case 110:
            break;
        case 1000:
            if (--boss->hitTimer == 0) {
                VramHeap_Release(boss->tilePoolMissileFlipped);
                VramHeap_Release(boss->tilePoolMissile);
                boss->tilePoolMissileFlipped = NULL;
                boss->tilePoolMissile = NULL;
                boss->tilePoolBlast = VramHeap_Acquire(0x74U);
                BossExtra_BreakArms(boss, 1U);
                m4aSongNumStart(SFX_BOSS_EXPLOSION);
                boss->hitTimer = 0xF;
                boss->hitPhase = 1010;
            }
            break;
        case 1010:
            if (--boss->hitTimer == 0) {
                BossExtra_BreakArms(boss, (u8)(boss->breakIndex + 0xA));
                m4aSongNumStart(SFX_BOSS_EXPLOSION);
                if (++boss->breakIndex <= 5U) {
                    boss->hitTimer = 0xF;
                    return;
                }
                boss->hitTimer = 0x78;
                boss->hitPhase = 1020;
            }
            break;
        case 1020:
            if (--boss->hitTimer == 0) {
                m4aSongNumStart(SFX_BOSS_EXPLOSION);
                unusedTimer = 0x7D0;
                boss->hitPhase = 2000;
            }
            break;
        case 2000:
            if (gStageData.timer & 1) {
                s32 cosVal, sinVal;
                sparkAngle = LCG_NEXT_U32() % 1024u;
                sparkRadius = LCG_NEXT_U32() % 48U;
                cosVal = (COS(sparkAngle) * sparkRadius) >> 6;
                sinVal = (SIN(sparkAngle) * sparkRadius) >> 6;
                BossExtra_SpawnBlastParticle(I((s32)(boss->qWorldX + cosVal)), I(boss->qWorldY + sinVal), 0x300U, sparkAngle, 0x1E, boss->tilePoolBlast);
            }
            if (((++boss->hitTimer) & 0x3F) == 0) {
                m4aSongNumStart(SFX_BOSS_EXPLOSION);
            }
            break;
        case 3000:
            gBlendRegs.ctrlBits = 0x3FBF;
            gBlendRegs.alphaWeights = 8;
            gBlendRegs.fadeAmount = 0;
            boss->hitTimer = 8;
            boss->hitPhase = 0xBC2;
            gPlayers[0].moveState |= MOVE_FLAG_IGNORE_INPUT;
            gPlayers[1].moveState |= MOVE_FLAG_IGNORE_INPUT;
            gMusManagerRequests.fadeRequestSpeed = 0x140;
            break;
        case 3010:
            if (--boss->hitTimer == 0) {
                gBlendRegs.fadeAmount += 1;
                if (gBlendRegs.fadeAmount == 0x10) {
                    boss->hitPhase = 5000;
                    boss->hitTimer = 0x78;
                } else {
                    boss->hitTimer = 8;
                }
                return;
            }
            break;
        case 5000:
            ExtraClear_Create();
            boss->hitPhase = 5010;
            break;
    }
}

void BossExtra_BreakArms(BossExtraFight *boss, u8 param1)
{
    u16 angle;
    s32 cosVal, sinVal;
    u8 i, j;

    switch (param1) {
        case 0: {
            boss->armLayout = boss->armLayoutApplied;
            boss->breakIndex = 0;
            for (j = 0; j < ARRAY_COUNT(boss->clawStates); j++) {
                boss->clawStates[j].timer = 1;
                for (i = 0; i < ARRAY_COUNT(boss->armNodes[j]); i++) {
                    boss->armNodes[j][i].isVisible = 1;
                }
            }
        } break;

        case 1: {
            for (j = 0; j < 4; j++) {
                BossExtra_SpawnBlastParticle(I(boss->clawStates[j].qWorldX), I(boss->clawStates[j].qWorldY), 0x200U, 0U, 30, boss->tilePoolBlast);
                boss->clawStates[j].timer = 0;
            }
        } break;

        default: {
            for (j = 0, angle = 0x80; j < 4; j++, angle += 0x100) {
                i = param1 - 10;
                cosVal = (COS(angle) * 28) / 0x40;
                sinVal = (SIN(angle) * 28) / 0x40;
                if (boss->armNodes[j][i].qWorldX == boss->qWorldX) {
                    if (boss->armNodes[j][i].qWorldY == boss->qWorldY) {
                        boss->armNodes[j][i].qWorldX += cosVal;
                        boss->armNodes[j][i].qWorldY = boss->qWorldY + sinVal;
                    }
                }
                BossExtra_SpawnBlastParticle(I(boss->armNodes[j][i].qWorldX), I(boss->armNodes[j][i].qWorldY), 0x200U, 0U, 0x1E, boss->tilePoolBlast);
                boss->armNodes[j][i].isVisible = 0;
            }
        } break;
    }
}

void BossExtra_InitPartnerSprite(BossExtraFight *boss)
{
    PlayerActor *partner = boss->duoPlayers[EXTRABOSS_ROLE_EGGMAN];

    boss->tilePoolSpare = VramHeap_Acquire(64);
    boss->reserved72 = 300;

    {
        SpriteInstance *s = &boss->sprEggmanSide;
        s->tiles = ANIM_VRAM_RESERVE(ANIMATION_EGGMAN_SIDE);
        s->animId = ANIMATION_EGGMAN_SIDE;
        s->variant = 0;
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(17);
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->lastVariantId = -1;
        s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;
        s->frameFlags = 0x1400;
        s->x = I(partner->qWorldX) - gCameraState.x;
        s->y = I(partner->qWorldY) - gCameraState.y;
        SpriteAnim_Step(s);
    }
}

void BossExtra_BeginDefeat(BossExtraFight *boss)
{
    boss->actionState[0] = 5;
    boss->timer = 1;
    boss->step = 0;
    if (0x2000 & gDisplayControl) {
        gDisplayControl &= 0xDEFF;
        gWindowRegs[WINREG_WININ] = 0;
        gWindowRegs[WINREG_WINOUT] = 0;
        gBlendRegs.ctrlBits = 0;
        gBlendRegs.alphaWeights = 0;
        gBlendRegs.fadeAmount = 0;
        gCoreFlags &= ~4;
    }
    gStageData.stageState = STAGE_STATE_RESULTS;
}

void BossExtra_ApplyHitEvent(BossExtraFight *boss, u8 param1)
{
    if (param1 == 0) {
        boss->hitTimer = boss->weakPointFrames;
        BossExtra_SetBodyAnimStateInline(boss, 50);
        boss->hitPhase = 10;
        m4aSongNumStart(SFX_EXTRA_BOSS_OPEN);

        if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
            if (gStageData.playerIndex == PLAYER_SLOT_A) {
                MpSync_QueueBossEvent(5, 0);
            } else {
                MpSync_QueueBossEvent(6, 0);
            }
        }
    } else {
        boss->damageCooldown = 120;
        BossPalAnim_Create(ANIMATION_PALETTE_BOSS_EXTRA_A, 0, 120, 0U);
        boss->hitPhase = 100;
        m4aSongNumStart(SFX_BOSS_HIT);

        if ((boss->lives == 0) || (--boss->lives == 0)) {
            BossExtra_BreakArms(boss, 0U);
        }
        if (gStageData.difficulty == 0) {
            if (boss->lives == 6) {
                MusManager_RequestSong(0x39U);
            }
        } else if (boss->lives == 5) {
            MusManager_RequestSong(0x39U);
        }
        if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
            if (gStageData.playerIndex == PLAYER_SLOT_A) {
                MpSync_QueueBossEvent(3U, boss->lives);
            } else {
                MpSync_QueueBossEvent(4U, boss->lives);
            }
        }
    }
}

void BossExtra_HandleNetMessage(u8 *param0, s16 param1)
{
    BossExtraFight *boss = TASK_PAYLOAD(gStageData.bossTask);
    u32 messageType = (0x7F & param0[2]);
    u16 lives = (param0[3] | (param0[4] << 8));

    switch (messageType) {
        case 1:
            boss->lives = 0;
            BossExtra_BeginDefeat(boss);
            boss->hitTimer = 0x78;
            boss->hitPhase = 0x3E8;
            break;
        case 2:
            break;
        case 3:
        case 4:
            if (boss->lives != (u8)lives) {
                BossExtra_ApplyHitEvent(boss, 1U);
            }
            break;
        case 5:
        case 6:
            if ((u16)boss->hitPhase == 0) {
                BossExtra_ApplyHitEvent(boss, 0U);
            }
            break;
        default:
            break;
    }
}

void BossExtra_FillBeamBand(s16 param0, s16 param1, s16 param2)
{
    s16 unusedTemp;
    u16 rawTop = 0;
    u16 rawBottom;
    u16 bottomRow;
    s16 topRow;

    // Probably inline of BossExtra_FillWindowBuffer!
    if (gHBlankScrollFront == gHBlankScrollBuffers) {
        DmaFill16(3, 0, gHBlankScrollBuffers[0], 0x280);
    } else {
        DmaFill16(3, 0, gHBlankScrollBuffers[1], 0x280);
    }
    if (param2 == 0) {
        param2 = 1;
    }

    rawTop = param1 - param2;
    topRow = rawTop;
    if ((s32)(rawTop << 0x10) < 0) {
        topRow = 0;
    }
    rawBottom = param1 + param2;
    bottomRow = rawBottom;
    if ((s32)(s16)rawBottom > 0xA0) {
        bottomRow = 0xA0;
    }
    if ((topRow > 0x9F) || ((s32)(bottomRow << 0x10) <= 0)) {
        gCoreFlags |= 4;
    } else {
        HBlankFx_FillWindowRect(0, 0U, topRow, param0, (s32)(u8)bottomRow);
    }
}

void BossExtra_FillCircleWindowUnused(s16 param0, s16 param1, s16 param2)
{
    s16 unusedSample;
    s16 unusedA;
    s16 unusedB;
    u16 rawTop;
    u16 rawBottom;
    u16 topRow = 0;
    u16 bottomRow;

    // Probably inline of BossExtra_FillWindowBuffer!
    if (gHBlankScrollFront == gHBlankScrollBuffers) {
        DmaFill16(3, 0, gHBlankScrollBuffers[0], 0x280);
    } else {
        DmaFill16(3, 0, gHBlankScrollBuffers[1], 0x280);
    }
    if (param2 == 0) {
        param2 = 1;
    }

    rawTop = param1 - param2;
    topRow = rawTop;
    if ((s32)(rawTop << 0x10) < 0) {
        topRow = 0;
    }
    rawBottom = param1 + param2;
    bottomRow = rawBottom;
    if ((s32)(s16)rawBottom > 0xA0) {
        bottomRow = 0xA0;
    }
    HBlankFx_FillWindowCircle(0U, topRow, bottomRow, param0, param1, param2);
}

static inline void BossExtra_ConsumeValue(s16 input) { asm("" ::"r"(input)); };

void BossExtra_DrawWindowTestLines(void)
{
    s16 unusedSample;
    u16 angle;
    s16 unusedValue;
    s32 fillValue = 0;

    // Probably inline of BossExtra_FillWindowBuffer!
    if (gHBlankScrollFront == gHBlankScrollBuffers) {
        DmaFill16(3, 0, gHBlankScrollBuffers[0], 0x280);
    } else {
        DmaFill16(3, 0, gHBlankScrollBuffers[1], 0x280);
    }

    HBlankFx_DrawWindowLine(0, 0, 0, 0x42, 0xA0);

#ifndef NON_MATCHING
    // TODO: Fake-match
    // Unused data
    {
        register u32 ang1 asm("r2") = 0x3C0;
        register const s16 *tbl asm("r1") = kTrigSineSamples;
        register u32 off asm("r3") = 0x100;
        BossExtra_ConsumeValue(*(const s16 *)((u32)tbl + ((ang1 + off) << 1)));
        BossExtra_ConsumeValue(*(const s16 *)((u32)tbl + (({
                                 register u32 tmp asm("r0") = ang1 << 1;
                                 tmp;
                             }))));
        {
            register u32 ang2 asm("r2") = 0x1C0;
            BossExtra_ConsumeValue(*(const s16 *)((u32)tbl + (({
                                     register u32 tmp asm("r0") = off + ang2;
                                     tmp << 1;
                                 }))));
            BossExtra_ConsumeValue(*(const s16 *)((u32)tbl + (({
                                     register u32 tmp asm("r0") = ang2 << 1;
                                     tmp;
                                 }))));
        }
    }
#endif

    fillValue = 0;
    // Probably inline of BossExtra_FillWindowBuffer!
    if (gHBlankScrollFront == gHBlankScrollBuffers) {
        DmaFill16(3, fillValue, gHBlankScrollBuffers[0], 0x280);
    } else {
        DmaFill16(3, fillValue, gHBlankScrollBuffers[1], 0x280);
    }
    HBlankFx_DrawWindowLine(0, 0, 0, 0xE, 6);
}

void BossExtra_DrawBeamWindow(s16 screenX, s16 screenY, u16 unkCE)
{
#ifndef NON_MATCHING
    // TODO: Fake-match
    u8 flags[2];
    u16 x;
    int_vcount y;
    u8 i;
    s16 offset;
    u16 tu;
    u8 f;
    s16 t;
    u32 uY;
    u8 a, b;
    s16 top;
    int_vcount *pWin0H;
    u8 index;
    u8 shape;
    s16 bottom = 0;

    // Probably inline of BossExtra_FillWindowBuffer!
    if (gHBlankScrollFront == gHBlankScrollBuffers) {
        DmaFill16(3, bottom, gHBlankScrollBuffers[0], 0x280);
    } else {
        DmaFill16(3, bottom, gHBlankScrollBuffers[1], 0x280);
    }
    gCoreFlags |= SYS_FLAG_HBLANK_BUFFER_COPY;
    asm("" : "+r"(screenY));

    if (screenX < 0 || screenX >= DISPLAY_WIDTH) {
        return;
    }
    if (screenY >= DISPLAY_HEIGHT) {
        return;
    }
    if (screenY < 0) {
        return;
    }

    { register u32 u asm("r1") = unkCE; register u32 s asm("r0") = (u >> 5) << 24; register u32 idx asm("r2") = s >> 24; register u32 tbl asm("r0") = (u32)kBossExtraBeamAngles; register u32 ptr asm("r0") = idx + tbl; shape = *(u8 *)ptr; }
    if (3 & shape) {
        gHBlankDmaBytes = sizeof(winreg_t);
        pWin0H = gHBlankScrollFront;
        gHBlankDmaDest = (void *)&REG_WIN0H;
    }

    asm("" :"=r"(offset));
    switch (shape) {
        case 0:
            top = screenY - 8;
            if (top < 0) {
                top = 0;
            }
            bottom = screenY + 8;
            if (bottom > DISPLAY_HEIGHT) {
                bottom = DISPLAY_HEIGHT;
            }
            HBlankFx_FillWindowRect(0, screenX, top, DISPLAY_WIDTH, bottom);
            break;

        case 1:
            x = screenX + 3;
            uY = (winreg_t)(screenY - 7);
            y = uY;
            pWin0H = WINDOW_ROW_ADVANCE(pWin0H, y);
            flags[0] = flags[1] = 0;
            i = 0;
            offset = 0;
            if (y < DISPLAY_HEIGHT) {
                register u8 *pFlags asm("r4") = flags;
                register u8 w240 asm("r5") = DISPLAY_WIDTH;
                register const winreg_t *tbl asm("sl") = kBossExtraBeamWindowRows;
                register s32 sx_in asm("r1") = x;
                register s32 sx_tmp asm("r0") = sx_in << 16;
                register s32 sx asm("r1") = sx_tmp >> 16;
                register u8 one asm("sb") = 1;
                do {
                    if (pFlags[0] != 0) {
                        *pWin0H = w240;
                    } else {
                        s32 k = i;
                        k += 14;
                        asm("" : "+r"(k));
                        t = sx + tbl[k];
                        if (t >= DISPLAY_WIDTH) {
                            pFlags[0] = one;
                        }
                        *pWin0H = t;
                    }
                    pWin0H++;
                    if (pFlags[1] != 0) {
                        *pWin0H = w240;
                        pWin0H++;
                    } else {
                        t = sx + tbl[i];
                        if (t >= DISPLAY_WIDTH) {
                            *pWin0H = w240;
                            pWin0H++;
                            pFlags[1] = one;
                        } else {
                            *pWin0H = t + offset;
                            pWin0H++;
                        }
                    }
                    if (i == 13) {
                        offset = -6;
                    }
                    y++;
                    i++;
                } while (y < DISPLAY_HEIGHT);
            }
            break;

        case 2:
            x = screenX + 6;
            uY = (winreg_t)(screenY - 6);
            y = uY;
            pWin0H = WINDOW_ROW_ADVANCE(pWin0H, y);
            b = x;
            a = b;
            flags[0] = flags[1] = 0;
            i = 0;
            for (; y < DISPLAY_HEIGHT; y++) {
                *pWin0H = a;
                pWin0H++;
                *pWin0H = b;
                pWin0H++;
                if (a < DISPLAY_WIDTH) {
                    a++;
                }
                if (flags[0] != 0) {
                    if (b < DISPLAY_WIDTH) {
                        b++;
                    }
                } else {
                    b--;
                    i++;
                    if (i > 10) {
                        flags[0] = 1;
                    }
                }
            }
            break;

        case 3:
            x = screenX + 7;
            uY = (winreg_t)(screenY - 3);
            y = uY;
            pWin0H = WINDOW_ROW_ADVANCE(pWin0H, y);
            flags[0] = flags[1] = 0;
            i = 0;
            offset = 0;
            if (y < DISPLAY_HEIGHT) {
                register u8 *pFlags asm("r4") = flags;
                register u8 w240 asm("r5") = DISPLAY_WIDTH;
                register const s16 *tbl asm("sl") = kBossExtraBeamSlopes;
                register s32 sx_in asm("r1") = x;
                register s32 sx_tmp asm("r0") = sx_in << 16;
                register s32 sx asm("r1") = sx_tmp >> 16;
                register u8 one asm("sb") = 1;
                do {
                    if (pFlags[0] != 0) {
                        *pWin0H = w240;
                    } else {
                        s32 k = i;
                        k += 7;
                        asm("" : "+r"(k));
                        t = sx + ((const u16 *)tbl)[k];
                        if (t >= DISPLAY_WIDTH) {
                            pFlags[0] = one;
                        }
                        *pWin0H = t;
                    }
                    pWin0H++;
                    if (pFlags[1] != 0) {
                        *pWin0H = w240;
                        pWin0H++;
                    } else {
                        t = sx + ((const u16 *)tbl)[i];
                        if (t >= DISPLAY_WIDTH) {
                            *pWin0H = w240;
                            pWin0H++;
                            pFlags[1] = one;
                        } else {
                            *pWin0H = t + offset;
                            pWin0H++;
                        }
                    }
                    if (i == 6) {
                        offset = -14;
                    }
                    y++;
                    i++;
                } while (y < DISPLAY_HEIGHT);
            }
            break;

        case 4: {
            register s16 t4 asm("r2") = screenY;
            if (screenY < 0) {
                t4 = 0;
            }
            HBlankFx_FillWindowRect(0, screenX - 8, (u8)t4, screenX + 8, DISPLAY_HEIGHT);
        } break;

        case 5:
            x = screenX - 7;
            uY = (winreg_t)(screenY - 3);
            y = uY;
            pWin0H = WINDOW_ROW_ADVANCE(pWin0H, y);
            flags[0] = flags[1] = 0;
            i = 0;
            offset = 0;
            if (y < DISPLAY_HEIGHT) {
                register u8 *pFlags asm("r5") = flags;
                register const s16 *tbl asm("sl") = kBossExtraBeamSlopes;
                register s32 sx_in asm("r1") = x;
                register s32 sx_tmp asm("r0") = sx_in << 16;
                register s32 sx asm("ip") = sx_tmp >> 16;
                register u8 one asm("sb") = 1;
                do {
                    register u32 f0 asm("r0") = pFlags[1];
                    register u32 f asm("r4");
                    asm("" : "+r"(f0));
                    f = f0;
                    if (f != 0) {
                        f = 0;
                        *pWin0H = f;
                        pWin0H ++;
                    } else {
                        register u16 v asm("r1") = ((const u16 *)tbl)[i];
                        register s32 sx0 asm("r0") = sx;
                        register s32 diff1 asm("r1") = sx0 - v;
                        register s32 off_in asm("r2") = offset;
                        register s32 off_tmp asm("r0") = off_in << 16;
                        register s32 off_s asm("r0") = off_tmp >> 16;
                        register s32 sum1 asm("r0") = off_s + diff1;
                        register s32 s16_1 asm("r0") = sum1 << 16;
                        register u16 tu1 asm("r2") = (u32)s16_1 >> 16;
                        if (s16_1 < 0) {
                            *pWin0H = f;
                            pWin0H ++;
                            {
                                register u8 w1 asm("r4") = one;
                                pFlags[1] = w1;
                            }
                        } else {
                            *pWin0H = tu1;
                            pWin0H ++;
                        }
                    }
                    {
                        register u8 f2 asm("r1") = pFlags[0];
                        if (f2 != 0) {
                            *pWin0H = 0;
                            pWin0H ++;
                        } else {
                            s32 k = i;
                            k += 7;
                            asm("" : "+r"(k));
                            {
                                register u16 v2 asm("r0") = ((const u16 *)tbl)[k];
                                register s32 sx2 asm("r2") = sx;
                                register s32 diff2 asm("r0") = sx2 - v2;
                                register s32 s16_2 asm("r0") = diff2 << 16;
                                register u16 tu2 asm("r2") = (u32)s16_2 >> 16;
                                if (s16_2 < 0) {
                                    *pWin0H = f2;
                                    pWin0H ++;
                                    {
                                        register u8 w1 asm("r4") = one;
                                        pFlags[0] = w1;
                                    }
                                } else {
                                    *pWin0H = tu2;
                                    pWin0H ++;
                                }
                            }
                        }
                    }
                    if (i == 6) {
                        offset = 14;
                    }
                    y++;
                    i++;
                } while (y < DISPLAY_HEIGHT);
            }
            break;

        case 6:
            x = screenX - 6;
            uY = (winreg_t)(screenY - 6);
            y = uY;
            pWin0H = WINDOW_ROW_ADVANCE(pWin0H, y);
            b = x;
            a = b;
            flags[0] = flags[1] = 0;
            i = 0;
            for (; y < DISPLAY_HEIGHT; y++) {
                *pWin0H = a;
                pWin0H++;
                *pWin0H = b;
                pWin0H++;
                if (b != 0) {
                    b--;
                }
                if (flags[1] != 0) {
                    if (a != 0) {
                        a--;
                    }
                } else {
                    a++;
                    i++;
                    if (i > 10) {
                        flags[1] = 1;
                    }
                }
            }
            break;

        case 7:
            x = screenX - 3;
            uY = (winreg_t)(screenY - 7);
            y = uY;
            pWin0H = WINDOW_ROW_ADVANCE(pWin0H, y);
            flags[0] = flags[1] = 0;
            i = 0;
            offset = 0;
            if (y < DISPLAY_HEIGHT) {
                register u8 *pFlags asm("r5") = flags;
                register const winreg_t *tbl asm("sl") = kBossExtraBeamWindowRows;
                register s32 sx_in asm("r1") = x;
                register s32 sx_tmp asm("r0") = sx_in << 16;
                register s32 sx asm("ip") = sx_tmp >> 16;
                register u8 one asm("sb") = 1;
                do {
                    register u32 f0 asm("r0") = pFlags[1];
                    register u32 f asm("r4");
                    asm("" : "+r"(f0));
                    f = f0;
                    if (f != 0) {
                        f = 0;
                        *pWin0H = f;
                        pWin0H ++;
                    } else {
                        register u16 v asm("r1") = ((const u16 *)tbl)[i];
                        register s32 sx0 asm("r0") = sx;
                        register s32 diff1 asm("r1") = sx0 - v;
                        register s32 off_in asm("r2") = offset;
                        register s32 off_tmp asm("r0") = off_in << 16;
                        register s32 off_s asm("r0") = off_tmp >> 16;
                        register s32 sum1 asm("r0") = off_s + diff1;
                        register s32 s16_1 asm("r0") = sum1 << 16;
                        register u16 tu1 asm("r2") = (u32)s16_1 >> 16;
                        if (s16_1 < 0) {
                            *pWin0H = f;
                            pWin0H ++;
                            {
                                register u8 w1 asm("r4") = one;
                                pFlags[1] = w1;
                            }
                        } else {
                            *pWin0H = tu1;
                            pWin0H ++;
                        }
                    }
                    {
                        register u8 f2 asm("r1") = pFlags[0];
                        if (f2 != 0) {
                            *pWin0H = 0;
                            pWin0H ++;
                        } else {
                            s32 k = i;
                            k += 14;
                            asm("" : "+r"(k));
                            {
                                register u16 v2 asm("r0") = ((const u16 *)tbl)[k];
                                register s32 sx2 asm("r2") = sx;
                                register s32 diff2 asm("r0") = sx2 - v2;
                                register s32 s16_2 asm("r0") = diff2 << 16;
                                register u16 tu2 asm("r2") = (u32)s16_2 >> 16;
                                if (s16_2 < 0) {
                                    *pWin0H = f2;
                                    pWin0H ++;
                                    {
                                        register u8 w1 asm("r4") = one;
                                        pFlags[0] = w1;
                                    }
                                } else {
                                    *pWin0H = tu2;
                                    pWin0H ++;
                                }
                            }
                        }
                    }
                    if (i == 13) {
                        offset = 6;
                    }
                    y++;
                    i++;
                } while (y < DISPLAY_HEIGHT);
            }
            break;

        case 8:
            top = screenY - 8;
            if (top < 0) {
                top = 0;
            }
            bottom = screenY + 8;
            if (bottom > DISPLAY_HEIGHT) {
                bottom = DISPLAY_HEIGHT;
            }
            HBlankFx_FillWindowRect(0, 0, top, screenX, bottom);
            break;

        case 9:
            x = screenX - 3;
            uY = (winreg_t)(screenY + 7);
            y = uY;
            pWin0H = WINDOW_ROW_ADVANCE(pWin0H, y);
            pWin0H[1] = x;
            flags[0] = flags[1] = 0;
            i = 0;
            offset = 0;
            if (y != 0) {
                register u8 *pFlags asm("r5") = flags;
                register const winreg_t *tbl asm("sl") = kBossExtraBeamWindowRows;
                register s32 sx_in asm("r1") = x;
                register s32 sx_tmp asm("r0") = sx_in << 16;
                register s32 sx asm("ip") = sx_tmp >> 16;
                register u8 one asm("sb") = 1;
                do {
                    register u32 f0 asm("r0") = pFlags[1];
                    register u32 f asm("r4");
                    asm("" : "+r"(f0));
                    f = f0;
                    if (f != 0) {
                        { register u32 z asm("r0") = 0; *pWin0H = z; }
                        pWin0H --;
                    } else {
                        register s32 diff1 asm("r1");
                        {
                            register u16 v asm("r1") = ((const u16 *)tbl)[i];
                            register s32 sx0 asm("r2") = sx;
                            asm("" : "+r"(sx0));
                            diff1 = sx0 - v;
                        }
                        {
                            register s32 off_in asm("r2") = offset;
                            register s32 off_tmp asm("r0") = off_in << 16;
                            register s32 off_s asm("r0") = off_tmp >> 16;
                            register s32 sum1 asm("r0") = off_s + diff1;
                            register s32 s16_1 asm("r0") = sum1 << 16;
                            register u16 tu1 asm("r2") = (u32)s16_1 >> 16;
                            if (s16_1 < 0) {
                                *pWin0H = f;
                                pWin0H--;
                                {
                                    register u8 w1 asm("r4") = one;
                                    pFlags[1] = w1;
                                }
                            } else {
                                *pWin0H = tu1;
                                pWin0H--;
                            }
                        }
                    }
                    {
                        register u8 f2 asm("r1") = pFlags[0];
                        if (f2 != 0) {
                            *pWin0H = 0;
                            pWin0H --;
                        } else {
                            s32 k = i;
                            k += 14;
                            asm("" : "+r"(k));
                            {
                                register u16 v2 asm("r0") = ((const u16 *)tbl)[k];
                                register s32 sx2 asm("r2") = sx;
                                register s32 diff2 asm("r0") = sx2 - v2;
                                register s32 s16_2 asm("r0") = diff2 << 16;
                                register u16 tu2 asm("r2") = (u32)s16_2 >> 16;
                                if (s16_2 < 0) {
                                    *pWin0H = f2;
                                    pWin0H --;
                                    {
                                        register u8 w1 asm("r4") = one;
                                        pFlags[0] = w1;
                                    }
                                } else {
                                    *pWin0H = tu2;
                                    pWin0H --;
                                }
                            }
                        }
                    }
                    if (i == 13) {
                        offset = 6;
                    }
                    y--;
                    i++;
                } while (y != 0);
            }
            pWin0H[1] = 0;
            break;

        case 10:
            x = screenX - 6;
            uY = (winreg_t)(screenY + 6);
            y = uY;
            pWin0H = WINDOW_ROW_ADVANCE(pWin0H, y);
            pWin0H[1] = x;
            b = x;
            a = b;
            flags[0] = flags[1] = 0;
            i = 0;
            for (; y != 0; y--) {
                *pWin0H = a;
                pWin0H--;
                *pWin0H = b;
                pWin0H--;
                if (b != 0) {
                    b--;
                }
                if (flags[1] != 0) {
                    if (a != 0) {
                        a--;
                    }
                } else {
                    a++;
                    i++;
                    if (i > 10) {
                        flags[1] = 1;
                    }
                }
            }
            pWin0H[1] = 0;
            break;

        case 11:
            x = screenX - 7;
            uY = (winreg_t)(screenY + 3);
            y = uY;
            pWin0H = WINDOW_ROW_ADVANCE(pWin0H, y);
            pWin0H[1] = x;
            flags[0] = flags[1] = 0;
            i = 0;
            offset = 0;
            if (y != 0) {
                register u8 *pFlags asm("r5") = flags;
                register const s16 *tbl asm("sl") = kBossExtraBeamSlopes;
                register s32 sx_in asm("r1") = x;
                register s32 sx_tmp asm("r0") = sx_in << 16;
                register s32 sx asm("ip") = sx_tmp >> 16;
                register u8 one asm("sb") = 1;
                do {
                    register u32 f0 asm("r0") = pFlags[1];
                    register u32 f asm("r4");
                    asm("" : "+r"(f0));
                    f = f0;
                    if (f != 0) {
                        { register u32 z asm("r1") = 0; *pWin0H = z; }
                        pWin0H --;
                    } else {
                        register u16 v asm("r1") = ((const u16 *)tbl)[i];
                        register s32 sx0 asm("r0") = sx;
                        register s32 diff1 asm("r1") = sx0 - v;
                        {
                            register s32 off_in asm("r2") = offset;
                            register s32 off_tmp asm("r0") = off_in << 16;
                            register s32 off_s asm("r0") = off_tmp >> 16;
                            register s32 sum1 asm("r0") = off_s + diff1;
                            register s32 s16_1 asm("r0") = sum1 << 16;
                            register u16 tu1 asm("r2") = (u32)s16_1 >> 16;
                            if (s16_1 < 0) {
                                *pWin0H = f;
                                pWin0H--;
                                {
                                    register u8 w1 asm("r4") = one;
                                    pFlags[1] = w1;
                                }
                            } else {
                                *pWin0H = tu1;
                                pWin0H--;
                            }
                        }
                    }
                    {
                        register u8 f2 asm("r1") = pFlags[0];
                        if (f2 != 0) {
                            *pWin0H = 0;
                            pWin0H --;
                        } else {
                            s32 k = i;
                            k += 7;
                            asm("" : "+r"(k));
                            {
                                register u16 v2 asm("r0") = ((const u16 *)tbl)[k];
                                register s32 sx2 asm("r2") = sx;
                                register s32 diff2 asm("r0") = sx2 - v2;
                                register s32 s16_2 asm("r0") = diff2 << 16;
                                register u16 tu2 asm("r2") = (u32)s16_2 >> 16;
                                if (s16_2 < 0) {
                                    *pWin0H = f2;
                                    pWin0H --;
                                    {
                                        register u8 w1 asm("r4") = one;
                                        pFlags[0] = w1;
                                    }
                                } else {
                                    *pWin0H = tu2;
                                    pWin0H --;
                                }
                            }
                        }
                    }
                    if (i == 6) {
                        offset = 14;
                    }
                    y--;
                    i++;
                } while (y != 0);
            }
            pWin0H[1] = 0;
            break;

        case 12:
            HBlankFx_FillWindowRect(0, screenX - 8, 0, screenX + 8, screenY);
            break;

        case 13:
            x = screenX + 7;
            uY = (winreg_t)(screenY + 3);
            y = uY;
            pWin0H = WINDOW_ROW_ADVANCE(pWin0H, y);
            pWin0H[1] = x;
            flags[0] = flags[1] = 0;
            i = 0;
            offset = 0;
            if (y != 0) {
                register u8 *pFlags asm("r4") = flags;
                register u8 w240 asm("sb") = DISPLAY_WIDTH;
                register const s16 *tbl asm("sl") = kBossExtraBeamSlopes;
                register s32 sx_in asm("r1") = x;
                register s32 sx_tmp asm("r0") = sx_in << 16;
                register s32 sx asm("r5") = sx_tmp >> 16;
                register u8 one asm("ip") = 1;
                do {
                    if (pFlags[0] != 0) {
                        *pWin0H = w240;
                    } else {
                        s32 k = i;
                        k += 7;
                        asm("" : "+r"(k));
                        t = sx + ((const u16 *)tbl)[k];
                        if (t >= DISPLAY_WIDTH) {
                            pFlags[0] = one;
                        }
                        *pWin0H = t;
                    }
                    pWin0H--;
                    if (pFlags[1] == 0) {
                        { register u16 v asm("r1") = ((const u16 *)tbl)[i]; t = (s16)offset + (sx + v); }
                        if (t >= DISPLAY_WIDTH) {
                            *pWin0H = w240;
                            pWin0H--;
                            pFlags[1] = one;
                        } else {
                            *pWin0H = t;
                            pWin0H--;
                        }
                    } else {
                        *pWin0H = w240;
                        pWin0H--;
                    }
                    if (i == 6) {
                        register u32 d0 asm("r0");
                        register u32 d1 asm("r1");
                        asm("" : "=r"(d0), "=r"(d1));
                        offset = -14;
                        asm("" :: "r"(d0), "r"(d1));
                    }
                    y--;
                    i++;
                } while (y != 0);
            }
            pWin0H[1] = 0;
            break;

        case 14:
            x = screenX + 6;
            uY = (winreg_t)(screenY + 6);
            y = uY;
            pWin0H = WINDOW_ROW_ADVANCE(pWin0H, y);
            pWin0H[1] = x;
            b = x;
            a = b;
            flags[0] = flags[1] = 0;
            i = 0;
            for (; y != 0; y--) {
                *pWin0H = a;
                pWin0H--;
                *pWin0H = b;
                pWin0H--;
                if (a < DISPLAY_WIDTH) {
                    a++;
                }
                if (flags[0] != 0) {
                    if (b < DISPLAY_WIDTH) {
                        b++;
                    }
                } else {
                    b--;
                    i++;
                    if (i > 10) {
                        flags[0] = 1;
                    }
                }
            }
            pWin0H[1] = 0;
            break;

        case 15:
            x = screenX + 3;
            uY = (winreg_t)(screenY + 7);
            y = uY;
            pWin0H = WINDOW_ROW_ADVANCE(pWin0H, y);
            pWin0H[1] = x;
            flags[0] = flags[1] = 0;
            i = 0;
            offset = 0;
            if (y != 0) {
                register u8 *pFlags asm("r4") = flags;
                register u8 w240 asm("sb") = DISPLAY_WIDTH;
                register s32 sx_in asm("r2") = x;
                register s32 sx_tmp asm("r0") = sx_in << 16;
                register s32 sx asm("r5") = sx_tmp >> 16;
                register u8 one asm("sl") = 1;
                do {
                    if (pFlags[0] != 0) {
                        *pWin0H = w240;
                    } else {
                        s32 k = i;
                        k += 14;
                        asm("" : "+r"(k));
                        t = sx + kBossExtraBeamWindowRows[k];
                        if (t >= DISPLAY_WIDTH) {
                            pFlags[0] = one;
                        }
                        *pWin0H = t;
                    }
                    pWin0H--;
                    if (pFlags[1] != 0) {
                        *pWin0H = w240;
                        pWin0H--;
                    } else {
                        register u16 v asm("r1") = kBossExtraBeamWindowRows[i];
                        t = (s16)offset + (sx + v);
                        if (t >= DISPLAY_WIDTH) {
                            *pWin0H = w240;
                            pWin0H--;
                            pFlags[1] = one;
                        } else {
                            *pWin0H = t;
                            pWin0H--;
                        }
                    }
                    if (i == 13) {
                        offset = -6;
                    }
                    y--;
                    i++;
                } while (y != 0);
                asm("" ::"r"(x));
            }
            pWin0H[1] = 0;
            break;
      }
    asm("" ::"r"(offset));
#else
    u8 flags[2];
    u16 x;
    int_vcount y;
    u8 i;
    s16 offset;
    s16 xs;
    u16 tu;
    u8 f;
    s16 t;
    u32 uY;
    u16 a, b;
    s16 top;
    int_vcount *pWin0H;
    u8 index;
    u8 shape;
    s16 bottom = 0;

    // Probably inline of BossExtra_FillWindowBuffer!
    if (gHBlankScrollFront == gHBlankScrollBuffers) {
        DmaFill16(3, bottom, gHBlankScrollBuffers[0], 0x280);
    } else {
        DmaFill16(3, bottom, gHBlankScrollBuffers[1], 0x280);
    }
    gCoreFlags |= SYS_FLAG_HBLANK_BUFFER_COPY;

    if (screenX < 0 || screenX >= DISPLAY_WIDTH) {
        return;
    }
    if (screenY >= DISPLAY_HEIGHT) {
        return;
    }
    if (screenY < 0) {
        return;
    }

    index = unkCE >> 5;
    shape = kBossExtraBeamAngles[index];
    if (3 & shape) {
        gHBlankDmaBytes = sizeof(winreg_t);
        pWin0H = gHBlankScrollFront;
        gHBlankDmaDest = (void *)&REG_WIN0H;
    }

    switch (shape) {
        case 0:
            top = screenY - 8;
            if (top < 0) {
                top = 0;
            }
            bottom = screenY + 8;
            if (bottom > DISPLAY_HEIGHT) {
                bottom = DISPLAY_HEIGHT;
            }
            HBlankFx_FillWindowRect(0, screenX, top, (u8)DISPLAY_WIDTH, bottom);
            break;

        case 1:
            x = screenX + 3;
            uY = (winreg_t)(screenY - 7);
            y = uY;
            pWin0H = WINDOW_ROW_ADVANCE(pWin0H, y);
            flags[0] = flags[1] = 0;
            i = 0;
            offset = 0;
            for (; y < DISPLAY_HEIGHT; y++, i++) {
                s32 sx = (s16)x;
                if (flags[0] != 0) {
                    *pWin0H = DISPLAY_WIDTH;
                } else {
                    t = sx + kBossExtraBeamWindowRows[i + 14];
                    if (t >= DISPLAY_WIDTH) {
                        flags[0] = 1;
                    }
                    *pWin0H = t;
                }
                pWin0H++;
                if (flags[1] != 0) {
                    *pWin0H = DISPLAY_WIDTH;
                    pWin0H++;
                } else {
                    t = sx + kBossExtraBeamWindowRows[i];
                    if (t >= DISPLAY_WIDTH) {
                        *pWin0H = DISPLAY_WIDTH;
                        pWin0H++;
                        flags[1] = 1;
                    } else {
                        *pWin0H = t + offset;
                        pWin0H++;
                    }
                }
                if (i == 13) {
                    offset = -6;
                }
            }
            break;

        case 2:
            x = screenX + 6;
            uY = (winreg_t)(screenY - 6);
            y = uY;
            pWin0H = WINDOW_ROW_ADVANCE(pWin0H, y);
            b = x;
            a = b;
            flags[0] = flags[1] = 0;
            i = 0;
            for (; y < DISPLAY_HEIGHT; y++) {
                *pWin0H = a;
                pWin0H++;
                *pWin0H = b;
                pWin0H++;
                if (a < DISPLAY_WIDTH) {
                    a++;
                }
                if (flags[0] != 0) {
                    if (b < DISPLAY_WIDTH) {
                        b++;
                    }
                } else {
                    b--;
                    i++;
                    if (i > 10) {
                        flags[0] = 1;
                    }
                }
            }
            break;

        case 3:
            x = screenX + 7;
            uY = (winreg_t)(screenY - 3);
            y = uY;
            pWin0H = WINDOW_ROW_ADVANCE(pWin0H, y);
            flags[0] = flags[1] = 0;
            i = 0;
            offset = 0;
            for (; y < DISPLAY_HEIGHT; y++, i++) {
                s32 sx = (s16)x;
                if (flags[0] != 0) {
                    *pWin0H = DISPLAY_WIDTH;
                } else {
                    t = sx + kBossExtraBeamSlopes[i + 7];
                    if (t >= DISPLAY_WIDTH) {
                        flags[0] = 1;
                    }
                    *pWin0H = t;
                }
                pWin0H++;
                if (flags[1] != 0) {
                    *pWin0H = DISPLAY_WIDTH;
                    pWin0H++;
                } else {
                    t = sx + kBossExtraBeamSlopes[i];
                    if (t >= DISPLAY_WIDTH) {
                        *pWin0H = DISPLAY_WIDTH;
                        pWin0H++;
                        flags[1] = 1;
                    } else {
                        *pWin0H = t + offset;
                        pWin0H++;
                    }
                }
                if (i == 6) {
                    offset = -14;
                }
            }
            break;

        case 4:
            top = screenY;
            if (screenY < 0) {
                top = 0;
            }
            HBlankFx_FillWindowRect(0, screenX - 8, top, screenX + 8, DISPLAY_HEIGHT);
            break;

        case 5:
            xs = screenX - 7;
            uY = (winreg_t)(screenY - 3);
            y = uY;
            pWin0H = WINDOW_ROW_ADVANCE(pWin0H, y);
            flags[0] = flags[1] = 0;
            i = 0;
            offset = 0;
            for (; y < DISPLAY_HEIGHT; y++, i++) {
                f = flags[1];
                if (f != 0) {
                    *pWin0H = 0;
                    pWin0H++;
                } else {
                    tu = offset + (xs - kBossExtraBeamSlopes[i]);
                    if ((s32)(tu << 16) < 0) {
                        *pWin0H = f;
                        pWin0H++;
                        flags[1] = 1;
                    } else {
                        *pWin0H = tu;
                        pWin0H++;
                    }
                }
                f = flags[0];
                if (f != 0) {
                    *pWin0H = 0;
                    pWin0H++;
                } else {
                    tu = xs - kBossExtraBeamSlopes[i + 7];
                    if ((s32)(tu << 16) < 0) {
                        *pWin0H = f;
                        pWin0H++;
                        flags[0] = 1;
                    } else {
                        *pWin0H = tu;
                        pWin0H++;
                    }
                }
                if (i == 6) {
                    offset = 14;
                }
            }
            break;

        case 6:
            b = screenX - 6;
            uY = (winreg_t)(screenY - 6);
            y = uY;
            pWin0H = WINDOW_ROW_ADVANCE(pWin0H, y);
            a = b;
            flags[0] = flags[1] = 0;
            i = 0;
            for (; y < DISPLAY_HEIGHT; y++) {
                *pWin0H = a;
                pWin0H++;
                *pWin0H = b;
                pWin0H++;
                if (b != 0) {
                    b--;
                }
                if (flags[1] != 0) {
                    if (a != 0) {
                        a--;
                    }
                } else {
                    a++;
                    i++;
                    if (i > 10) {
                        flags[1] = 1;
                    }
                }
            }
            break;

        case 7:
            xs = screenX - 3;
            uY = (winreg_t)(screenY - 7);
            y = uY;
            pWin0H = WINDOW_ROW_ADVANCE(pWin0H, y);
            flags[0] = flags[1] = 0;
            i = 0;
            offset = 0;
            for (; y < DISPLAY_HEIGHT; y++, i++) {
                f = flags[1];
                if (f != 0) {
                    *pWin0H = 0;
                    pWin0H++;
                } else {
                    tu = offset + (xs - kBossExtraBeamWindowRows[i]);
                    if ((s32)(tu << 16) < 0) {
                        *pWin0H = f;
                        pWin0H++;
                        flags[1] = 1;
                    } else {
                        *pWin0H = tu;
                        pWin0H++;
                    }
                }
                f = flags[0];
                if (f != 0) {
                    *pWin0H = 0;
                    pWin0H++;
                } else {
                    tu = xs - kBossExtraBeamWindowRows[i + 14];
                    if ((s32)(tu << 16) < 0) {
                        *pWin0H = f;
                        pWin0H++;
                        flags[0] = 1;
                    } else {
                        *pWin0H = tu;
                        pWin0H++;
                    }
                }
                if (i == 13) {
                    offset = 6;
                }
            }
            break;

        case 8:
            top = screenY - 8;
            if (top < 0) {
                top = 0;
            }
            bottom = screenY + 8;
            if (bottom > DISPLAY_HEIGHT) {
                bottom = DISPLAY_HEIGHT;
            }
            HBlankFx_FillWindowRect(0, 0, top, screenX, bottom);
            break;

        case 9:
            xs = screenX - 3;
            uY = (winreg_t)(screenY + 7);
            y = uY;
            pWin0H = WINDOW_ROW_ADVANCE(pWin0H, y);
            pWin0H[1] = xs;
            flags[0] = flags[1] = 0;
            i = 0;
            offset = 0;
            for (; y != 0; y--, i++) {
                f = flags[1];
                if (f != 0) {
                    *pWin0H = 0;
                    pWin0H--;
                } else {
                    tu = offset + (xs - kBossExtraBeamWindowRows[i]);
                    if ((s32)(tu << 16) < 0) {
                        *pWin0H = f;
                        pWin0H--;
                        flags[1] = 1;
                    } else {
                        *pWin0H = tu;
                        pWin0H--;
                    }
                }
                f = flags[0];
                if (f != 0) {
                    *pWin0H = 0;
                    pWin0H--;
                } else {
                    tu = xs - kBossExtraBeamWindowRows[i + 14];
                    if ((s32)(tu << 16) < 0) {
                        *pWin0H = f;
                        pWin0H--;
                        flags[0] = 1;
                    } else {
                        *pWin0H = tu;
                        pWin0H--;
                    }
                }
                if (i == 13) {
                    offset = 6;
                }
            }
            pWin0H[1] = 0;
            break;

        case 10:
            x = screenX - 6;
            uY = (winreg_t)(screenY + 6);
            y = uY;
            pWin0H = WINDOW_ROW_ADVANCE(pWin0H, y);
            pWin0H[1] = x;
            b = x;
            a = b;
            flags[0] = flags[1] = 0;
            i = 0;
            for (; y != 0; y--) {
                *pWin0H = a;
                pWin0H--;
                *pWin0H = b;
                pWin0H--;
                if (b != 0) {
                    b--;
                }
                if (flags[1] != 0) {
                    if (a != 0) {
                        a--;
                    }
                } else {
                    a++;
                    i++;
                    if (i > 10) {
                        flags[1] = 1;
                    }
                }
            }
            pWin0H[1] = 0;
            break;

        case 11:
            xs = screenX - 7;
            uY = (winreg_t)(screenY + 3);
            y = uY;
            pWin0H = WINDOW_ROW_ADVANCE(pWin0H, y);
            pWin0H[1] = xs;
            flags[0] = flags[1] = 0;
            i = 0;
            offset = 0;
            for (; y != 0; y--, i++) {
                f = flags[1];
                if (f != 0) {
                    *pWin0H = 0;
                    pWin0H--;
                } else {
                    tu = offset + (xs - kBossExtraBeamSlopes[i]);
                    if ((s32)(tu << 16) < 0) {
                        *pWin0H = f;
                        pWin0H--;
                        flags[1] = 1;
                    } else {
                        *pWin0H = tu;
                        pWin0H--;
                    }
                }
                f = flags[0];
                if (f != 0) {
                    *pWin0H = 0;
                    pWin0H--;
                } else {
                    tu = xs - kBossExtraBeamSlopes[i + 7];
                    if ((s32)(tu << 16) < 0) {
                        *pWin0H = f;
                        pWin0H--;
                        flags[0] = 1;
                    } else {
                        *pWin0H = tu;
                        pWin0H--;
                    }
                }
                if (i == 6) {
                    offset = 14;
                }
            }
            pWin0H[1] = 0;
            break;

        case 12:
            HBlankFx_FillWindowRect(0, screenX - 8, 0, screenX + 8, screenY);
            break;

        case 13:
            x = screenX + 7;
            uY = (winreg_t)(screenY + 3);
            y = uY;
            pWin0H = WINDOW_ROW_ADVANCE(pWin0H, y);
            pWin0H[1] = x;
            flags[0] = flags[1] = 0;
            i = 0;
            offset = 0;
            for (; y != 0; y--, i++) {
                s32 sx = (s16)x;
                if (flags[0] != 0) {
                    *pWin0H = DISPLAY_WIDTH;
                } else {
                    t = sx + kBossExtraBeamSlopes[i + 7];
                    if (t >= DISPLAY_WIDTH) {
                        flags[0] = 1;
                    }
                    *pWin0H = t;
                }
                pWin0H--;
                if (flags[1] != 0) {
                    *pWin0H = DISPLAY_WIDTH;
                    pWin0H--;
                } else {
                    t = (s16)offset + (sx + kBossExtraBeamSlopes[i]);
                    if (t >= DISPLAY_WIDTH) {
                        *pWin0H = DISPLAY_WIDTH;
                        pWin0H--;
                        flags[1] = 1;
                    } else {
                        *pWin0H = t;
                        pWin0H--;
                    }
                }
                if (i == 6) {
                    offset = -14;
                }
            }
            pWin0H[1] = 0;
            break;

        case 14:
            x = screenX + 6;
            uY = (winreg_t)(screenY + 6);
            y = uY;
            pWin0H = WINDOW_ROW_ADVANCE(pWin0H, y);
            pWin0H[1] = x;
            b = x;
            a = b;
            flags[0] = flags[1] = 0;
            i = 0;
            for (; y != 0; y--) {
                *pWin0H = a;
                pWin0H--;
                *pWin0H = b;
                pWin0H--;
                if (a < DISPLAY_WIDTH) {
                    a++;
                }
                if (flags[0] != 0) {
                    if (b < DISPLAY_WIDTH) {
                        b++;
                    }
                } else {
                    b--;
                    i++;
                    if (i > 10) {
                        flags[0] = 1;
                    }
                }
            }
            pWin0H[1] = 0;
            break;

        case 15:
            x = screenX + 3;
            uY = (winreg_t)(screenY + 7);
            y = uY;
            pWin0H = WINDOW_ROW_ADVANCE(pWin0H, y);
            pWin0H[1] = x;
            flags[0] = flags[1] = 0;
            i = 0;
            offset = 0;
            for (; y != 0; y--, i++) {
                s32 sx = (s16)x;
                if (flags[0] != 0) {
                    *pWin0H = DISPLAY_WIDTH;
                } else {
                    t = sx + kBossExtraBeamWindowRows[i + 14];
                    if (t >= DISPLAY_WIDTH) {
                        flags[0] = 1;
                    }
                    *pWin0H = t;
                }
                pWin0H--;
                if (flags[1] != 0) {
                    *pWin0H = DISPLAY_WIDTH;
                    pWin0H--;
                } else {
                    t = (s16)offset + (sx + kBossExtraBeamWindowRows[i]);
                    if (t >= DISPLAY_WIDTH) {
                        *pWin0H = DISPLAY_WIDTH;
                        pWin0H--;
                        flags[1] = 1;
                    } else {
                        *pWin0H = t;
                        pWin0H--;
                    }
                }
                if (i == 13) {
                    offset = -6;
                }
            }
            pWin0H[1] = 0;
            break;
    }
#endif
}

void BossExtra_CheckPlayerCollisions(BossExtraFight *boss)
{
    u8 param1;

    if (boss->lives == 0) {
        return;
    }

    if (!(boss->duoPlayers[PLAYER_SLOT_A]->moveState & MOVE_FLAG_DEAD) && !(boss->duoPlayers[PLAYER_SLOT_B]->moveState & MOVE_FLAG_DEAD)) {
        PlayerActor *p = boss->duoPlayers[PLAYER_SLOT_A];
        if (!(2 & p->moveScratch2.scratchBytes[0])
            && ((param1 = BossExtra_CheckBeamHit(boss, p)) || (param1 = BossExtra_CheckBodyHit(boss, p)) || (param1 = BossExtra_CheckClawHit(boss, p))
                || (param1 = BossExtra_CheckArmNodeHit(boss, p)))) {
            PlayerExtraBoss_TakeHit(p, param1);
        }

        p = boss->duoPlayers[PLAYER_SLOT_B];
        if (boss->partnerCanAttack != 0) {
            if ((param1 = BossExtra_CheckBodyHit(boss, p)) || (param1 = BossExtra_CheckClawHit(boss, p)) || (param1 = BossExtra_CheckArmNodeHit(boss, p))) {
                PlayerExtraBoss_EnterBounceBack(p);
            }
        } else if ((ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) && !(2 & p->moveScratch2.scratchBytes[0])
                   && ((param1 = BossExtra_CheckBeamHit(boss, p)) || (param1 = BossExtra_CheckBodyHit(boss, p)) || (param1 = BossExtra_CheckClawHit(boss, p))
                       || (param1 = BossExtra_CheckArmNodeHit(boss, p)))) {
            PlayerExtraBoss_TakeHit(p, param1);
        }
    }
}

// TODO: Fake-match!
u8 BossExtra_CheckBeamHit(BossExtraFight *boss, PlayerActor *player)
{
    s32 distanceTolerance;
    s32 angleDiff;
    s32 beamAngleScaled;
    s16 deltaY;
    s16 deltaX;
    s16 playerAngle;
#ifndef NON_MATCHING
    register s32 distanceSq asm("r1");
    register s32 beamAngleValue asm("r8");
#else
    s32 distanceSq;
    s32 beamAngleValue;
#endif
    u8 hitType = 0;
    PlayerDrawBlock *psi = player->bodyDraw;
    SpriteInstance *sprPlayer = (SpriteInstance *)&psi->s;

    if ((player->moveState & MOVE_FLAG_DEAD) || (sprPlayer->hitboxSlots[0].index == -1)) {
        return 0U;
    }
    if (1 & boss->beamHitFlags) {
        s32 twelve;
        deltaX = (I(player->qWorldX) + (u16)gCameraState.wrapDeltaX) + 4 - I(boss->clawStates[boss->activeClaw].qWorldX);
        deltaY = I(player->qWorldY) - I(boss->clawStates[boss->activeClaw].qWorldY);
        playerAngle = (u16)Sprite_CalcVectorAngle(deltaY, deltaX);
        beamAngleValue = kBossExtraBeamAngles[boss->beamAngle >> 5];
        distanceSq = beamAngleValue << 6;
        beamAngleValue = distanceSq;
        distanceSq = SQUARED(deltaX);
        distanceSq += SQUARED(deltaY);
        twelve = 12; // Without this, it does an unsigned div, which is non-matching
        distanceTolerance = ((signed)Sqrt(distanceSq)) / twelve;
        distanceTolerance = 32 - (distanceTolerance);
        beamAngleScaled = beamAngleValue;
        angleDiff = beamAngleScaled - playerAngle;
        if (angleDiff >= 0) {
            if (angleDiff <= distanceTolerance) {
                goto blk;
            }
        } else if ((s32)(playerAngle - beamAngleScaled) <= distanceTolerance) {
        blk:
            hitType = 2;
        }
    } else if (boss->beamHitFlags & 2) {
        s32 screenX = ((I(player->qWorldX) + gCameraState.wrapDeltaX) - gCameraState.x);
        s32 screenY = (I(player->qWorldY) - gCameraState.y);

        if (DBOX_OVERLAP(boss->beamHitCenterX, boss->beamHitCenterY, boss->beamHitRect, screenX, screenY, sprPlayer->hitboxSlots[0].bounds)) {
            hitType = 1;
        }
    }
    return hitType;
}

u8 BossExtra_CheckBodyHit(BossExtraFight *boss, PlayerActor *player)
{
    u8 isColliding = 0;
    SpriteInstance *sprBoss = &boss->sprCore;
    PlayerDrawBlock *psi = player->bodyDraw;
    SpriteInstance *sprPlayer = (SpriteInstance *)&psi->s;

    if ((player->moveState & MOVE_FLAG_DEAD) || (sprBoss->hitboxSlots[0].index == -1)) {
        return 0U;
    }

    if (sprPlayer->hitboxSlots[0].index != -1) {
        if (DBOX_OVERLAP(I(boss->qWorldX), I(boss->qWorldY), sprBoss->hitboxSlots[0].bounds, I(player->qWorldX) + gCameraState.wrapDeltaX, I(player->qWorldY),
                         sprPlayer->hitboxSlots[0].bounds)) {
            isColliding = 1;
        }
    } else if (sprPlayer->hitboxSlots[1].index != -1) {
        if (DBOX_OVERLAP(I(boss->qWorldX), I(boss->qWorldY), sprBoss->hitboxSlots[0].bounds, I(player->qWorldX) + gCameraState.wrapDeltaX, I(player->qWorldY),
                         sprPlayer->hitboxSlots[1].bounds)) {
            isColliding = 1;
        }
    }

    return isColliding;
}

u8 BossExtra_CheckArmNodeHit(BossExtraFight *boss, PlayerActor *player)
{
    u8 hit = 0;
    u8 nodeIdx;
    u8 clawIdx;

    for (clawIdx = 0; clawIdx < ARRAY_COUNT(boss->sprArmLinks); clawIdx++) {
        for (nodeIdx = 0; nodeIdx < ARRAY_COUNT(boss->sprArmLinks[clawIdx]); nodeIdx++) {
            if (Player_CheckBodyHitboxOverlap(&boss->sprArmLinks[clawIdx][nodeIdx], I(boss->armNodes[clawIdx][nodeIdx].qWorldX),
                            I(boss->armNodes[clawIdx][nodeIdx].qWorldY), 0, player)
                == 1) {
                hit = 1;
                clawIdx = ARRAY_COUNT(boss->sprArmLinks);
                nodeIdx = ARRAY_COUNT(boss->sprArmLinks[0]);
            }
        }
    }

    return hit;
}

bool8 BossExtra_CheckWeakPointHit(BossExtraFight *boss, u8 target)
{
    bool8 result = 0;
    HitboxSlot rec;
    PlayerDrawBlock *sprPartner;
    PlayerDrawBlock *playerInfo;
    s32 angle;
    s32 boxCenterX;
    s32 boxCenterY;
    SpriteInstance *s;
    PlayerActor *player = boss->duoPlayers[0];
    PlayerActor *partner = boss->duoPlayers[1];

    rec.bounds.xMin = -8;
    rec.bounds.yMin = -8;
    rec.bounds.xMax = +8;
    rec.bounds.yMax = +8;

    angle = TRIG_WRAP_ANGLE(boss->rotation + 0x200);
    boxCenterX = COS(angle) / 2;
    boxCenterY = SIN(angle) / 2;
    boxCenterX += boss->qWorldX;
    boxCenterY += boss->qWorldY;
    switch (target) {
        case 0:
            if (boss->partnerCanAttack != 0) {
                sprPartner = partner->bodyDraw;
                s = (SpriteInstance *)&sprPartner->s;

                if (DBOX_OVERLAP(I(boxCenterX), I(boxCenterY), rec.bounds, I(partner->qWorldX) + gCameraState.wrapDeltaX, I(partner->qWorldY),
                                 s->hitboxSlots[1].bounds)) {
                    PlayerExtraBoss_EnterBounceBack(partner);
                    result = 1;
                }
            }
            break;
        case 1:
            playerInfo = player->bodyDraw;
            s = (SpriteInstance *)&playerInfo->s;
            if (s->hitboxSlots[1].index != -1) {
                if (DBOX_OVERLAP(I(boxCenterX), I(boxCenterY), rec.bounds, I(player->qWorldX) + gCameraState.wrapDeltaX, I(player->qWorldY),
                                 s->hitboxSlots[1].bounds)) {
                    PlayerSuperSonic_EnterDashRebound(player);
                    result = 1;
                }
            }
            break;
    }

    return result;
}

void BossExtraMissile_OnDestroy(TaskNode *t);
void BossExtra_LaunchMissile(BossExtraFight *boss, u8 clawIdx)
{
    s32 unusedDelta;
    s32 unusedSign;
    BossExtraMissile *missile;
    u8 unusedIdx;
    void *unusedPtr;
    SpriteAffineParams *tf;
    SpriteInstance *s;

    if (boss->timer == 0) {
        return;
    }
    missile = TASK_PAYLOAD(Tasks_Spawn(BossExtraMissile_TaskFly, sizeof(BossExtraMissile), 0x2100U, 0U, BossExtraMissile_OnDestroy));
    missile->boss = boss;
    missile->clawIndex = clawIdx;
    if (LCG_NEXT_U32() & 1) {
        missile->qVelY = 0x200;
    } else {
        missile->qVelY = 0x100;
    }
    if (missile->clawIndex == 2) {
        missile->qTargetY = (s32)boss->clawStates[1].qWorldY;
        missile->rotation = 0U;
        boss->actionState[2] = 1;
    } else {
        missile->qVelY = (s32)(0 - missile->qVelY);
        missile->qTargetY = (s32)boss->clawStates[2].qWorldY;
        missile->rotation = 0U;
        boss->actionState[1] = 1;
    }
    missile->qWorldX = boss->clawStates[clawIdx].qWorldX;
    missile->qWorldY = boss->clawStates[clawIdx].qWorldY;
    missile->timer = 1;
    missile->state = 0;
    m4aSongNumStart(SFX_MINECART_DESTROYED);
    s = &missile->sprWarhead;
    tf = &missile->tfWarhead;
    s->animId = ANIMATION_BOSS_EXTRA_MISSILE;
    s->variant = 0;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(11);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0x1000;
    if (missile->clawIndex == 2) {
        s->tiles = boss->tilePoolMissileFlipped;
#ifndef NON_MATCHING
        asm("" : "=r"(s));
#endif
        s->frameFlags |= 0x800;
    } else {
        s->tiles = boss->tilePoolMissile;
    }
    s->x = I(missile->qWorldX) - gCameraState.x;
    s->y = I(missile->qWorldY) - gCameraState.y;
    tf->rotation = missile->rotation;
    tf->x = s->x;
    tf->y = s->y;
    tf->qScaleX = Q(1);
    tf->qScaleY = Q(1);
}

void BossExtraMissile_TaskFly(void)
{
    BossExtraMissile *missile = TASK_PAYLOAD(gRunningTask);
    PlayerActor *player;
    PlayerActor *partner;
    s32 nextY;
    s32 nextX;
    s32 shouldDestroy;
    u16 unusedAngle;
    BossExtraFight *boss = missile->boss;
    SpriteInstance *s = &missile->sprWarhead;
    SpriteAffineParams *tf = &missile->tfWarhead;
    shouldDestroy = 0;
    if ((boss->lives == 0) && (missile->state == 0)) {
        missile->state = 0x64;
    }
    switch (missile->state) { /* irregular */
        case 0x0:
            nextY = missile->qWorldY + missile->qVelY;
            missile->qWorldY = nextY;
            if (missile->clawIndex == 2) {
                if (nextY >= (s32)missile->qTargetY) {
                    missile->state = 100;
                }
            } else if (nextY <= (s32)missile->qTargetY) {
                missile->state = 100;
            }
            break;
        case 100:
            s->animId = ANIMATION_BOSS_EXTRA_MISSILE_EXPLOSION;
            s->variant = 0;
            m4aSongNumStart(SFX_CAPSULE_DESTROY);
            missile->timer = 0x15;
            missile->state = 110;
            break;
        case 110:
            if (--missile->timer == 0) {
                shouldDestroy = 1;
            }
            break;
    }
    nextX = missile->qWorldX + (gCameraState.wrapDeltaX << 8) + 0x400;
    missile->qWorldX = nextX;
    player = boss->duoPlayers[0];
    if (!(player->moveState & MOVE_FLAG_DEAD)) {
        if (Player_CheckBodyHitboxOverlap(s, nextX >> 8, (s32)missile->qWorldY >> 8, 0, player) != 0) {
            PlayerExtraBoss_TakeHit(player, 1);
        } else if (Player_CheckAttackHitboxOverlap(s, I(missile->qWorldX), I(missile->qWorldY), 0, player) != 0) {
            if (missile->state == 0) {
                missile->state = 0x64;
            }
            PlayerSuperSonic_EnterDashRebound(player);
        }
    }
    partner = boss->duoPlayers[1];
    if ((ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) && !(partner->moveState & MOVE_FLAG_DEAD)
        && (Player_CheckBodyHitboxOverlap(s, I(missile->qWorldX), I(missile->qWorldY), 0, partner) != 0)) {
        if (boss->partnerCanAttack != 0) {
            if (missile->state == 0) {
                missile->state = 0x64;
            }
            PlayerExtraBoss_EnterBounceBack(partner);
        } else {
            PlayerExtraBoss_TakeHit(partner, 1);
        }
    }
    if (shouldDestroy != 0) {
        if (missile->clawIndex == 2) {
            boss->actionState[2] = 0;
        } else {
            boss->actionState[1] = 0;
        }
        Tasks_Kill(gRunningTask);
        return;
    }
    s->x = I(missile->qWorldX) - gCameraState.x;
    s->y = I(missile->qWorldY) - gCameraState.y;
    tf->rotation = missile->rotation;
    tf->x = s->x;
    tf->y = s->y;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void BossExtra_SpawnBlastParticle(s16 worldX, s16 worldY, s16 speed, u16 angle, u8 lifetime, u8 *vram)
{
    BossExtraBlast *expl
        = TASK_PAYLOAD(Tasks_Spawn(BossExtraExplosion_TaskPlay, sizeof(BossExtraBlast), 0x2100U, 0U, BossExtraExplosion_OnDestroy));
    SpriteInstance *s = &expl->s;

    expl->framesLeft = (u8)lifetime;
    expl->qAccelY = 0;
    expl->qVelX = ((COS(angle & 0x3FF) * speed) >> 0xE);
    expl->qVelY = ((SIN(angle & 0x3FF) * speed) >> 0xE);
    s->tiles = vram;
    s->animId = ANIMATION_BOSS_EXPLOSION;
    s->variant = 0;
    s->oamOrderBits = 0x200;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0x1000;
    expl->qWorldX = (s32)((s32)(worldX << 0x10) >> 8);
    expl->qWorldY = (s32)((s32)(worldY << 0x10) >> 8);
}

void BossExtraExplosion_TaskPlay(void)
{
    BossExtraBlast *expl = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &expl->s;

    if (--expl->framesLeft == 0) {
        Tasks_Kill(gRunningTask);
        return;
    }

    expl->qWorldX += Q(gCameraState.wrapDeltaX);
    expl->qWorldX += expl->qVelX;
    expl->qVelY += expl->qAccelY;
    expl->qWorldY += expl->qVelY;
    s->x = I(expl->qWorldX) - gCameraState.x;
    s->y = I(expl->qWorldY) - gCameraState.y;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void BossExtraCutscene_OnDestroy(TaskNode *t)
{
    void *unusedPtrA;
    void *unusedPtrB;
    BossExtraFight *boss = TASK_PAYLOAD(t);

    if (boss->sprCore.tiles != NULL) {
        VramHeap_Release(boss->sprCore.tiles);
    }
    if (boss->sprArmLinks[0][0].tiles != NULL) {
        VramHeap_Release(boss->sprArmLinks[0][0].tiles);
    }
}

void BossExtra_TaskStartFight(void)
{
    BossExtraFight *boss = TASK_PAYLOAD(gRunningTask);
    m4aSongNumStart(0x23FU);
    BossExtra_UpdateBodyMotion(boss);
    BossExtra_DisplayBody(boss);
    BossExtra_DisplayArms(boss);
    gRunningTask->entryFn = BossExtra_TaskFight;
}

void BossExtra_ClearBeamHitFlags(BossExtraFight *boss);
void BossExtra_TaskFight(void)
{
    BossExtraFight *boss = TASK_PAYLOAD(gRunningTask);
    BossExtra_ClearBeamHitFlags(boss);
    BossExtra_UpdateBodyMotion(boss);
    kBossExtraActionHandlers[boss->actionState[0]](boss);
    BossExtra_CheckPlayerCollisions(boss);
    BossExtra_UpdateHitState(boss);
    BossExtra_UpdateBodyAnim(boss);
    BossExtra_DisplayBody(boss);
    BossExtra_DisplayArms(boss);
    BossExtra_UpdateRingDrain(boss);
}

void BossExtra_TaskCutscene(void)
{
    BossExtraFight *boss = TASK_PAYLOAD(gRunningTask);
    BossExtra_UpdateBodyMotion(boss);
    kBossExtraActionHandlers[boss->actionState[0]](boss);
    BossExtra_DisplayBody(boss);
    BossExtra_DisplayArmsForCutscene(boss);
}

void BossExtra_TaskDestroySelf(void) { Tasks_Kill(gRunningTask); }

void BossExtra_SetMotionMode(BossExtraFight *boss, u8 param1)
{
    boss->motionMode = param1;
    switch (boss->motionMode) { /* irregular */
        case 7:
            boss->qOffsetX = 0x7800;
            boss->qOffsetY = 0;
            break;
        case 8:
            boss->qMoveVelX = -0x200;
            boss->qMoveVelY = -0x100;
            break;
    }
}

void BossExtra_SetBodyAnimState(BossExtraFight *boss, s8 animState) { boss->bodyAnimState = animState; }

void BossExtra_StubA(void) { }

void BossExtra_SetSparkAnim(BossExtraFight *boss, u8 param1)
{
    SpriteInstance *s = &boss->sprSparkFx;
    s->animId = kBossExtraSparkAnimPairs[param1][0];
    s->variant = kBossExtraSparkAnimPairs[param1][1];
    s->lastVariantId = 0xFF;
}

void BossExtra_SetClawVariant(BossExtraFight *boss, u8 param1)
{
    SpriteInstance *claw;
    u8 clawIdx;

    clawIdx = 0;
    do {
        claw = &boss->sprClaws[clawIdx];
        if (param1 == 0) {
            claw->animId = ANIMATION_BOSS_EXTRA_CLAW;
            claw->variant = 1;
        } else {
            claw->animId = ANIMATION_BOSS_EXTRA_CLAW;
            claw->variant = 0;
        }
        clawIdx += 1;
    } while ((u32)clawIdx <= 3U);
}

void BossExtraMissile_OnDestroy(TaskNode *t) { }

void BossExtra_PickNextAttack(BossExtraFight *boss)
{
    u8 unusedByte;

    boss->actionState[0] = kBossExtraAttackPattern[boss->attackCursor];
    if (++boss->attackCursor > 4U) {
        boss->attackCursor = 0;
    }
    boss->timer = 1;
    boss->step = 0;
}

s32 BossExtra_ReturnZero(void) { return 0; }

void BossExtra_FillWindowBuffer(u16 fillValue)
{
    if (gHBlankScrollFront == gHBlankScrollBuffers) {
        DmaFill16(3, fillValue, gHBlankScrollBuffers[0], 0x280);
    } else {
        DmaFill16(3, fillValue, gHBlankScrollBuffers[1], 0x280);
    }
}

void BossExtra_SetWindowRows(u16 windowValue, int_vcount minY, int_vcount maxY)
{
    winreg_t *pWin0H = (winreg_t *)gHBlankScrollFront;
    pWin0H += minY;

    for (; minY < maxY; pWin0H += 1, minY += 1) {
        {
            *pWin0H = windowValue;
        }
    }
}

void BossExtra_ClearBeamHitFlags(BossExtraFight *boss) { boss->beamHitFlags = 0; }

void BossExtra_EnableBeamHit(BossExtraFight *boss) { boss->beamHitFlags |= 1; }

void BossExtra_EnableBandHit(BossExtraFight *boss, s16 beamLength, s16 centerY, s16 halfHeight)
{
    s32 halfLength;
    u16 halfHeightU16;

    halfHeightU16 = halfHeight;
    boss->beamHitFlags = (s32)(boss->beamHitFlags | 2);
    halfLength = (s32)(beamLength + ((u32)(beamLength << 0x10) >> 0x1F)) >> 1;
    boss->beamHitCenterX = halfLength;
    boss->beamHitCenterY = (s32)centerY;
    boss->beamHitRect.xMin = 0 - halfLength;
    boss->beamHitRect.yMin = 0 - halfHeightU16;
    boss->beamHitRect.xMax = (u8)halfLength;
    boss->beamHitRect.yMax = (s8)halfHeightU16;
}

u8 BossExtra_CheckClawHit(BossExtraFight *boss, PlayerActor *p)
{
    u8 clawIdx;
    u8 hit;

    hit = 0;
    for (clawIdx = 0; clawIdx < 4; clawIdx++) {
        if (Player_CheckBodyHitboxOverlap(&boss->sprClaws[clawIdx], I(boss->clawStates[clawIdx].qWorldX), I(boss->clawStates[clawIdx].qWorldY), 0, p) == 1) {
            hit = 1;
            break;
        }
    }
    return hit;
}

void BossExtraExplosion_OnDestroy(TaskNode *t) { }

void BossExtra_StubB(void) { }
