#include "global.h"
#include "core.h"
#include "trig.h"
#include "malloc_vram.h"
#include "mp_link_sync.h"
#include "lib/m4a/m4a.h"
#include "game/bosses.h"
#include "game/shared/stage/screen_shake.h"
#include "game/shared/stage/music_manager.h"
#include "game/shared/stage/player.h"
#include "game/sa3/bosses/gemerl.h"
#include "game/sa3/bosses/eggman_escape.h"
#include "game/sa3/stage/stage.h"
#include "game/save.h"
#include "constants/animations.h"
#include "constants/move_states.h"
#include "constants/songs.h"

#define EGGFOOT_BODY_PART_TOTAL 16
#define EGGFOOT_SHOCKWAVE_TOTAL 11

typedef struct {
    s32 qWorldX;
    u8 spriteIndex;
    u8 reserved5;
} Boss3Shockwave;

typedef struct {
    s32 x;
    s32 y;
    SpriteInstanceHb2 s;
} Boss3PartSprite;

typedef struct {
    /* 0x00 */ AnimIndex animId;
    /* 0x02 */ u8 animVariant;
    /* 0x03 */ u8 oamOrder;
    /* 0x04 */ u8 loadsTiles;
    /* 0x05 */ u8 xFlip;
    /* 0x06 */ u8 tileCount;
    /* 0x07 */ u8 pad07;
} Boss3PartDef;

typedef struct {
    /* 0x000 */ s32 qX;
    /* 0x000 */ s32 qY;
    /* 0x000 */ s32 qSpeedX;
    /* 0x000 */ s32 qSpeedY;
    /* 0x010 */ s32 qLegLength;
    /* 0x014 */ s32 qLegSpeed;
    /* 0x018 */ s32 qShockwaveLeftX;
    /* 0x01C */ s32 qShockwaveRightX;
    /* 0x020 */ u16 shockwaveState;
    /* 0x020 */ u16 shockwaveTimer;
    /* 0x024 */ u8 stateBytes[8];
    /* 0x02C */ u8 *bossPhase;
    /* 0x030 */ u8 lives;
    /* 0x031 */ u8 walkDirection;
    /* 0x032 */ s16 invincibilityTimer;
    /* 0x034 */ u16 state;
    /* 0x036 */ s16 stateTimer;
    /* 0x038 */ u8 *tilePoolBody; // 124 tiles
    /* 0x03C */ u8 *tilePoolDebris; // 116 tiles
    /* 0x040 */ PlayerActor *playerPair[SOLO_TEAM_SIZE];
    /* 0x048 */ Boss3PartSprite partSprites[EGGFOOT_BODY_PART_TOTAL];
    /* 0x3C8 */ Boss3Shockwave shockwaves[2][EGGFOOT_SHOCKWAVE_TOTAL];
    /* 0x478 */ Boss3PartSprite shockwaveSprites[EGGFOOT_SHOCKWAVE_TOTAL];
} Boss3Walker;

void Boss3_InitSprites(Boss3Walker *boss);
void Boss3_LayoutParts(Boss3Walker *boss);
void Boss3_Render(Boss3Walker *boss);
void Boss3_TakeHit(Boss3Walker *boss);
void Boss3_UpdateShockwaves(Boss3Walker *boss);
void Boss3_UpdateIntroDrop(Boss3Walker *boss);
void Boss3_UpdateDefeatSequence(Boss3Walker *boss);
void Boss3_UpdateAttackState(Boss3Walker *boss);
void Boss3_BeginDefeat(Boss3Walker *boss);

void Boss3_TaskSelectIntro(void);
void Boss3_TaskIntroWaitPlayers(void);
void Boss3_TaskDefeatedRelease(void);
bool8 Boss3_CollidePlayer(Boss3Walker *boss, u8 pid);
void Boss3_SetEggmanFace(Boss3Walker *boss, u8 pattern);
void Boss3_TaskIntroWaitCutscene(void);
void Boss3_TaskIntroDrop(void);
void Boss3_TaskAwaitHostDefeat(void);
void Boss3_TaskDefeated(void);
void BossCommon_ReleasePlayers(void);
void Boss3_OnDestroy(struct TaskNode *t);
void EggmanEscape_Create(s32 *positions, NoArgCallback func);

extern s32 BossCommon_IsCheeseColliding(SpriteInstance *);

const Boss3PartDef kBoss3PartDefs[EGGFOOT_BODY_PART_TOTAL] = {
    [0] = { ANIMATION_BOSS_3_COCKPIT, 0x00, 0x13, 0x01, 0x00, 0x40, 0x00 }, //
    [1] = { ANIMATION_BOSS_3_EGGMAN, 0x00, 0x12, 0x01, 0x00, 0x08, 0x00 }, //
    [2] = { ANIMATION_BOSS_3_DISC, 0x00, 0x12, 0x01, 0x00, 0x00, 0x00 }, //
    [3] = { ANIMATION_BOSS_3_DISC, 0x00, 0x12, 0x00, 0x01, 0x09, 0x00 }, //
    [4] = { ANIMATION_BOSS_3_ANKLE, 0x00, 0x12, 0x01, 0x00, 0x00, 0x00 }, //
    [5] = { ANIMATION_BOSS_3_ANKLE, 0x00, 0x12, 0x00, 0x01, 0x0C, 0x00 }, //
    [6] = { ANIMATION_BOSS_3_FOOT, 0x01, 0x12, 0x01, 0x00, 0x00, 0x00 }, //
    [7] = { ANIMATION_BOSS_3_FOOT, 0x01, 0x12, 0x00, 0x01, 0x19, 0x00 }, //
    [8] = { ANIMATION_BOSS_3_SCREW, 0x00, 0x12, 0x01, 0x00, 0x00, 0x00 }, //
    [9] = { ANIMATION_BOSS_3_SCREW, 0x00, 0x12, 0x00, 0x00, 0x00, 0x00 }, //
    [10] = { ANIMATION_BOSS_3_SCREW, 0x00, 0x12, 0x00, 0x00, 0x00, 0x00 }, //
    [11] = { ANIMATION_BOSS_3_SCREW, 0x00, 0x12, 0x00, 0x00, 0x00, 0x00 }, //
    [12] = { ANIMATION_BOSS_3_SCREW, 0x00, 0x12, 0x00, 0x01, 0x00, 0x00 }, //
    [13] = { ANIMATION_BOSS_3_SCREW, 0x00, 0x12, 0x00, 0x01, 0x00, 0x00 }, //
    [14] = { ANIMATION_BOSS_3_SCREW, 0x00, 0x12, 0x00, 0x01, 0x00, 0x00 }, //
    [15] = { ANIMATION_BOSS_3_SCREW, 0x00, 0x12, 0x00, 0x01, 0x06, 0x00 } //
};

const s32 kBoss3WalkSpeedByLives[9] = {
    0x0000, 0x0300, 0x0200, 0x0180, 0x0180, 0x0100, 0x0100, 0x0100, 0x0100,
};
const s32 kBoss3DefeatBounceSpeeds[4] = { -8, -6, -4, -3 };

static inline s32 Boss3_CheckSlamLandedInline(Boss3Walker *boss)
{
    s32 landed = 0;

    // TODO: This should be able to be written with 2 conditions...
    s32 bottomEdge = boss->qY + 0x800 + boss->qLegLength;
    if (bottomEdge >= 0xB500) {
        bottomEdge = 0xAD00 - boss->qLegLength;
        boss->qY = bottomEdge;
        landed = 1;
    }
    return landed;
}

static inline s32 Boss3_CheckSlamLandedLowInline(Boss3Walker *boss)
{
    s32 landed = 0;

    // TODO: This should be able to be written with 2 conditions...
    s32 bottomEdge = boss->qY + 0x800 + boss->qLegLength;
    if (bottomEdge >= 0xB900) {
        bottomEdge = 0xB100 - boss->qLegLength;
        boss->qY = bottomEdge;
        landed = 1;
    }
    return landed;
}

TaskNode *Boss3_Create(u8 *bossPhase, s32 worldX, s32 worldY)
{
    TaskNode *t = Tasks_Spawn(Boss3_TaskSelectIntro, sizeof(Boss3Walker), 0x2100U, 0U, Boss3_OnDestroy);
    Boss3Walker *boss = TASK_PAYLOAD(t);

    gStageData.bossTask = t;

    boss->qX = worldX << 8;
    boss->qY = -0xC800;
    boss->playerPair[0] = &gPlayers[PLAYER_SLOT_A];
    boss->playerPair[1] = &gPlayers[PLAYER_SLOT_B];
    boss->qSpeedX = 0;
    boss->qSpeedY = 0;
    boss->bossPhase = bossPhase;

    if (gStageData.difficulty == DIFFICULTY_LEVEL_STANDARD) {
        boss->lives = 8;
    } else {
        boss->lives = 6;
    }

    boss->qLegLength = 0x4800;
    boss->invincibilityTimer = 0;
    boss->stateBytes[3] = 1;
    boss->stateBytes[4] = 0;
    boss->qShockwaveLeftX = 0;
    boss->qShockwaveRightX = 0;
    boss->shockwaveState = 0;
    boss->stateBytes[0] = 0;
    boss->stateBytes[1] = 0;
    boss->tilePoolBody = VramHeap_Acquire(0x7C);
    boss->tilePoolDebris = VramHeap_Acquire(0x74);
    Boss3_InitSprites(boss);
    BossCommon_SeedCoopRandom();

    return t;
}

void Boss3_TaskIntroWaitPlayers(void)
{
    Boss3Walker *boss = TASK_PAYLOAD(gRunningTask);
    s16 unusedS16;
    s16 pid;
    u16 unusedU16;

    if (*boss->bossPhase == 3) {
        Tasks_Kill(gRunningTask);
        return;
    }
    Boss3_Render(boss);

    if (*boss->bossPhase == 2) {
        for (pid = 0; pid < SOLO_TEAM_SIZE; pid++) {
            PlayerActor *p = &gPlayers[pid];
            if (I(p->qWorldX) <= 1248 || I(p->qWorldX) >= 1608) {
                return;
            }
        }

        if (pid >= SOLO_TEAM_SIZE) {
            MusManager_RequestSong(50);
            boss->state = 0;
            boss->stateTimer = 1;
            gRunningTask->entryFn = Boss3_TaskIntroDrop;
        }
    }
}

void Boss3_TaskFight(void)
{
    Boss3Walker *boss = TASK_PAYLOAD(gRunningTask);
    u8 hitCount;

    Boss3_UpdateAttackState(boss);
    Boss3_UpdateShockwaves(boss);
    hitCount = Boss3_CollidePlayer(boss, 0);
    hitCount += Boss3_CollidePlayer(boss, 1);

    if (hitCount) {
        Boss3_TakeHit(boss);
    }

    if (boss->lives == 0) {
        if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
            if (gStageData.playerIndex != PLAYER_SLOT_A) {
                gRunningTask->entryFn = Boss3_TaskAwaitHostDefeat;
            } else {
                MpSync_QueueBossEvent(1U, 0);
                Boss3_BeginDefeat(boss);
                gRunningTask->entryFn = Boss3_TaskDefeated;
            }
        } else {
            Boss3_BeginDefeat(boss);
            gRunningTask->entryFn = Boss3_TaskDefeated;
        }
    }

    Boss3_Render(boss);
}

void Boss3_TaskDefeatedRelease()
{
    s32 walkTarget[4];
    Boss3Walker *boss = TASK_PAYLOAD(gRunningTask);
    PlayerActor *p = boss->playerPair[0];

    switch (boss->state) {
        case 0:
            if (boss->tilePoolBody != NULL) {
                VramHeap_Release(boss->tilePoolBody);
                boss->tilePoolBody = NULL;
            }
            walkTarget[0] = I(boss->qX);
            walkTarget[1] = gCameraState.limitBottom - 50;
            walkTarget[2] = I(boss->qX);
            walkTarget[3] = gCameraState.limitBottom - 37;
            EggmanEscape_Create(walkTarget, BossCommon_ReleasePlayers);
            boss->state = 1;
            break;

        case 1:
            if (!(p->moveState & MOVE_FLAG_IGNORE_INPUT)) {
                *boss->bossPhase = 0;
                boss->state = 100;
            }
            break;
    }
}

void Boss3_InitSprites(Boss3Walker *boss)
{
    SpriteInstance *s;
    const Boss3PartDef *partDef;
    u8 *vram = boss->tilePoolBody;
    u8 i;

    for (i = 0; i < EGGFOOT_BODY_PART_TOTAL; i++) {
        Boss3PartSprite *ext = &boss->partSprites[i];
        s = (SpriteInstance *)&ext->s;
        boss->partSprites[i].x = boss->qX;
        boss->partSprites[i].y = boss->qY;
        s->tiles = vram;
        partDef = &kBoss3PartDefs[i];
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(partDef->oamOrder + 2);
        s->animId = partDef->animId;
        s->variant = partDef->animVariant;
        s->qFrameTimer = 0;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->x = 0;
        s->y = 0;
        s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);

        if (partDef->loadsTiles == 0) {
            s->frameFlags |= FRAME_BIT_MASK_SKIP_TILE_LOAD;
        }

        if (partDef->xFlip != 0) {
            s->frameFlags |= FRAME_BIT_MASK_X_FLIP;
        }

        SpriteAnim_Step((SpriteInstance *)&ext->s);
        vram += partDef->tileCount * TILE_SIZE_4BPP;
    }

    vram = boss->tilePoolDebris;
    for (i = 0; i < EGGFOOT_SHOCKWAVE_TOTAL; i++) {
        Boss3PartSprite *ext;
        boss->shockwaves[0][i].qWorldX = 0;
        boss->shockwaves[0][i].spriteIndex = 0;
        boss->shockwaves[0][i].reserved5 = 1;
        boss->shockwaves[1][i].qWorldX = 0;
        boss->shockwaves[1][i].spriteIndex = 0;
        boss->shockwaves[1][i].reserved5 = 1;
        ext = &boss->shockwaveSprites[i];
        s = (SpriteInstance *)&ext->s;
        boss->shockwaveSprites[i].x = 0;
        boss->shockwaveSprites[i].y = 0;
        s->tiles = vram;
        s->oamOrderBits = 0x540;
        s->animId = ANIMATION_BOSS_3_PROJ;
        s->variant = 0;
        s->qFrameTimer = 0;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->x = 0;
        s->y = 0;
        s->frameFlags = 0x1000;
        SpriteAnim_Step(s);
        vram += 5 * TILE_SIZE_4BPP;
    }
}

void Boss3_LayoutParts(Boss3Walker *boss)
{
    s32 x;
    s32 y;
    s32 yIncr;
    u8 i;

    x = boss->partSprites[0].x = boss->qX;
    y = boss->partSprites[0].y = boss->qY;
    boss->partSprites[1].x = x;
    boss->partSprites[1].y = y;
    boss->partSprites[2].x = x - Q(37);
    boss->partSprites[2].y = y + Q(8);
    boss->partSprites[3].x = x + Q(37);
    boss->partSprites[3].y = y + Q(8);
    boss->partSprites[4].x = boss->partSprites[2].x;
    boss->partSprites[4].y = boss->partSprites[2].y + boss->qLegLength;
    boss->partSprites[5].x = boss->partSprites[3].x;
    boss->partSprites[5].y = boss->partSprites[3].y + boss->qLegLength;
    boss->partSprites[6].x = boss->partSprites[4].x;
    boss->partSprites[6].y = boss->partSprites[4].y;
    boss->partSprites[7].x = boss->partSprites[5].x;
    boss->partSprites[7].y = boss->partSprites[5].y;

    yIncr = ((boss->qLegLength - Q(28)) / 4) + 1;
    y = boss->partSprites[2].y + Q(12);
    for (i = 0; i < 4; i++, y += yIncr) {
        boss->partSprites[8 + i].x = boss->partSprites[2].x;
        boss->partSprites[8 + i].y = y;
    }

    y = boss->partSprites[3].y + Q(12);
    for (i = 0; i < 4; i++, y += yIncr) {
        boss->partSprites[12 + i].x = boss->partSprites[3].x;
        boss->partSprites[12 + i].y = y;
    }
}

void Boss3_Render(Boss3Walker *boss)
{
    u32 unusedWord;
    Boss3PartSprite *unusedExtSprite;
    SpriteInstance *s;
    Boss3Shockwave *unusedShockwave;
    AnimStepResult acmdRes;
    s32 animCountdown;
    u8 spriteIdx;
    u8 j;

    if (boss->stateBytes[3] != 0) {
        for (spriteIdx = 0; spriteIdx < EGGFOOT_BODY_PART_TOTAL; spriteIdx++) {
            s32 qExtX, qExtY;
            s = (SpriteInstance *)&boss->partSprites[spriteIdx].s;
            s->x = I(boss->partSprites[spriteIdx].x) - gCameraState.x;
            s->y = I(boss->partSprites[spriteIdx].y) - gCameraState.y;

            switch (spriteIdx) {
                case 1:
                case 6:
                case 7: {
                    SpriteAnim_Step(s);
                } break;
            }
            SpriteDraw_Emit(s);
        }
    }

    for (spriteIdx = 0; spriteIdx < EGGFOOT_SHOCKWAVE_TOTAL; spriteIdx++) {
        if (boss->shockwaveSprites[spriteIdx].x != ANIM_STEP_FINISHED) {
            s = (SpriteInstance *)&boss->shockwaveSprites[spriteIdx].s;
            acmdRes = SpriteAnim_Step(s);
            if (acmdRes == ANIM_STEP_FINISHED) {
                boss->shockwaveSprites[spriteIdx].x = 0;
            }
        }
    }

    for (spriteIdx = 0; spriteIdx < EGGFOOT_SHOCKWAVE_TOTAL; spriteIdx++) {
        for (j = 0; j < (s32)ARRAY_COUNT(boss->shockwaves); j++) {
            if (boss->shockwaves[j][spriteIdx].qWorldX != 0) {
                s = (SpriteInstance *)&boss->shockwaveSprites[boss->shockwaves[j][spriteIdx].spriteIndex].s;
                s->x = I(boss->shockwaves[j][spriteIdx].qWorldX) - gCameraState.x;
                s->y = 192 - gCameraState.y; // TODO: 192 might be (DISPLAY_HEIGHT + 32) instead?
                SpriteDraw_Emit(s);
                animCountdown = boss->shockwaveSprites[boss->shockwaves[j][spriteIdx].spriteIndex].x;
                if (animCountdown == 0) {
                    boss->shockwaves[j][spriteIdx].qWorldX = 0;
                }
            }
        }
    }
}

void Boss3_SetEggmanFace(Boss3Walker *boss, u8 pattern)
{
    SpriteInstance *s = (SpriteInstance *)&boss->partSprites[1].s;

    switch (pattern) {
        case 1:
            s->animId = ANIMATION_BOSS_3_EGGMAN;
            s->variant = pattern;
            break;
        case 0:
            s->animId = ANIMATION_BOSS_3_EGGMAN;
            s->variant = pattern;
            break;
        case 2:
            s->animId = ANIMATION_BOSS_3_EGGMAN;
            s->variant = pattern;
            break;
        case 3:
            s->animId = ANIMATION_BOSS_3_EGGMAN;
            s->variant = pattern;
            break;
    }

    s->lastVariantId = -1;
}

bool8 Boss3_CollidePlayer(Boss3Walker *boss, u8 playerIndex)
{
    SpriteInstance *s;
    s32 unusedS32A;
    s32 unusedS32B;
    s32 shockwaveX;
    s32 qX, qY;
    u32 contactFlags;
    u8 pid;
    u8 loopIndex;
    u8 result = 0;
    PlayerActor *p;

    p = boss->playerPair[playerIndex];
    s = (SpriteInstance *)&boss->partSprites[0].s;
    qX = boss->partSprites[0].x;
    qY = boss->partSprites[0].y;
    if ((boss->lives == 0) || (EntitiesManager_IsPlayerOutOfLocalPlay(p) != 0)) {
        return FALSE;
    }
    if (boss->stateBytes[4] == 0) {
        Player_OfferEnemyTarget(qX, qY);
        if (((p->identityBits.character == CHARACTER_CREAM)
             || ((ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP)
                 && ((boss->playerPair[0]->identityBits.character == CHARACTER_CREAM) || (boss->playerPair[1]->identityBits.character == CHARACTER_CREAM))
                 && (gStageData.playerIndex == 0)))
            && (BossCommon_IsCheeseColliding(s) == 1)) {
            result = TRUE;
        }

        if (Player_AttackHitboxOverlapsSprite(s, I(qX), I(qY), 0, p) == 1) {
            result = 1;
            contactFlags = Player_GetSpriteHitboxContact(s, I(qX), I(qY), 0, p, 1, 0);
            if (0x20000 & contactFlags) {
                p->qWorldY += Q(4) + Q_8_8(contactFlags);
                if (p->qWorldY >= Q(177)) {
                    p->qWorldY = Q(177);
                }
                p->qSpeedAirY = 0;
            }
            if ((s16)boss->invincibilityTimer == 0) {
                Player_ReboundFromEnemyHit(p);
            }
        }
    } else {
        Player_HurtOnSpriteHitbox(s, I(qX), I(qY), 0, p);
    }

    for (loopIndex = 0; loopIndex < 11; loopIndex++) {
        for (pid = 0; pid < 2; pid++) {
            shockwaveX = boss->shockwaves[pid][loopIndex].qWorldX;
            if (shockwaveX != 0) {
                s = (SpriteInstance *)&boss->shockwaveSprites[boss->shockwaves[pid][loopIndex].spriteIndex].s;
                if (Player_HurtOnSpriteHitbox(s, I(shockwaveX), 0xC0, 1, p) != 0) {
                    loopIndex = 11;
                    pid = 2;
                }
            }
        }
    }

    for (loopIndex = 0; loopIndex < 16; loopIndex++) {
        if (loopIndex != 1) {
            s = (SpriteInstance *)&boss->partSprites[loopIndex].s;
            if ((Player_HurtOnSpriteHitbox(s, I(boss->partSprites[loopIndex].x), I(boss->partSprites[loopIndex].y), 1, p) != 0)) {
                loopIndex = 0x10;
            }
        }
    }

    return result;
}

void Boss3_TakeHit(Boss3Walker *boss)
{
    if ((boss->lives != 0) && (boss->invincibilityTimer == 0)) {
        boss->lives--;
        if (gStageData.difficulty == 0) {
            if (boss->lives == 4) {
                MusManager_RequestSong(51);
            }
        } else if (boss->lives == 3) {
            MusManager_RequestSong(51);
        }
        m4aSongNumStart(SFX_BOSS_HIT);
        BossCommon_PlayEggmanHitVoice();
        Boss3_SetEggmanFace(boss, 2);
        BossPalAnim_Create(ANIMATION_PALETTE_BOSS_3_A, 0, 0x7A, 0);
        BossPalAnim_Create(ANIMATION_PALETTE_BOSS_3_B, 0, 0x7A, 0);
        boss->invincibilityTimer = 0x7A;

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

void Boss3_HandleLinkMessage(u8 *data, s16 param1)
{
    Boss3Walker *boss = TASK_PAYLOAD(gStageData.bossTask);
    s32 messageType = 0x7F & data[2];
    u16 someLivesVal = (data[3] | (data[4] << 8));
    u8 pid;

    if (messageType != 1) {
        switch (messageType) {
            case 1:
            case 3:
            case 4: {
                if (boss->lives != (u8)someLivesVal) {
                    Boss3_TakeHit(boss);
                }
            } break;
        }
    } else {
        boss->lives = 0;
        boss->state = 0;
        boss->stateTimer = 1;
        boss->shockwaveState = 0;

        for (pid = 0; pid < ARRAY_COUNT(boss->playerPair); pid++) {
            boss->playerPair[pid]->moveState |= MOVE_FLAG_IGNORE_INPUT;
            boss->playerPair[pid]->qSpeedGround = 0;
            boss->playerPair[pid]->qSpeedAirX = 0;
        }

        gStageData.bossTask->entryFn = Boss3_TaskDefeated;
    }
}

void Boss3_UpdateShockwaves(Boss3Walker *boss)
{
    SpriteInstance *s;
    u8 animDelay;
    u8 i;

    switch (boss->shockwaveState) {
        case 0:
            for (i = 0; i < EGGFOOT_SHOCKWAVE_TOTAL; i++) {
                boss->shockwaveSprites[i].x = 100;
            }
            break;

        case 10:
            for (i = 0, animDelay = 4; i < EGGFOOT_SHOCKWAVE_TOTAL; i++, animDelay += 4) {
                boss->shockwaveSprites[i].x = animDelay;
                s = (SpriteInstance *)&boss->shockwaveSprites[i].s;
                s->lastVariantId = -1;
            }

            boss->qShockwaveLeftX = boss->qX - Q(37);
            boss->qShockwaveRightX = boss->qX + Q(37);
            boss->stateBytes[0] = 0;
            boss->stateBytes[1] = 0;
            boss->shockwaveTimer = 4U;
            m4aSongNumStart(SFX_BOSS3_SHOCKWAVE);
            boss->shockwaveState = 100;
            break;

        case 100:
            if (boss->qShockwaveLeftX != 0) {
                boss->qShockwaveLeftX -= Q(3);

                if (I(boss->qShockwaveLeftX) <= gCameraState.limitLeft) {
                    boss->qShockwaveLeftX = 0;
                }
            }

            if (boss->qShockwaveRightX != 0) {
                boss->qShockwaveRightX += Q(3);
                if (I(boss->qShockwaveRightX) >= gCameraState.maxX) {
                    boss->qShockwaveRightX = 0;
                }
            }

            if (--boss->shockwaveTimer == 0) {
                i = boss->stateBytes[0];
                boss->shockwaveSprites[i].x = 1;
                s = (SpriteInstance *)&boss->shockwaveSprites[i].s;
                s->lastVariantId = -1;

                if (boss->qShockwaveLeftX != 0) {
                    boss->shockwaves[0][i].qWorldX = boss->qShockwaveLeftX;
                    boss->shockwaves[0][i].spriteIndex = boss->stateBytes[0];
                    boss->shockwaves[0][i].reserved5 = 0x14;
                }

                if (boss->qShockwaveRightX != 0) {
                    boss->shockwaves[1][i].qWorldX = boss->qShockwaveRightX;
                    boss->shockwaves[1][i].spriteIndex = boss->stateBytes[0];
                    boss->shockwaves[1][i].reserved5 = 0x14;
                }

                if (++boss->stateBytes[0] >= 11) {
                    boss->stateBytes[0] = 0;
                }
                boss->shockwaveTimer = 4U;
            }

            m4aSongNumStartOrContinue(SFX_BOSS3_SHOCKWAVE);

            if ((boss->qShockwaveLeftX == 0) && (boss->qShockwaveRightX == 0)) {
                boss->shockwaveState = 1000;
                break;
            }
            break;

        case 1000:
            boss->shockwaveState = 0;
            break;
    }
}

void Boss3_UpdateIntroDrop(Boss3Walker *boss)
{
    s32 unusedS32;

    switch (boss->state) {
        case 0:
            boss->stateTimer = 1;
            boss->state = 10;
            boss->qSpeedX = 0;
            boss->qSpeedY = 0;
            boss->qLegSpeed = 0x200;
            break;

        case 10:
            boss->qSpeedY += 0x20;
            if (boss->qSpeedY >= 0x400) {
                boss->qSpeedY = 0x400;
            }
            boss->qY += boss->qSpeedY;
            boss->qLegLength += boss->qLegSpeed;
            if (boss->qLegLength >= 0x8000) {
                boss->qLegLength = 0x8000;
            }

            if (Boss3_CheckSlamLandedInline(boss) == 1) {
                ScreenShake_Start(0x800U, 0x20U, 0U, -1U, 0x91);
                boss->qLegSpeed = -0x200;
                boss->stateTimer = 0x3C;
                boss->state = 100;
                m4aSongNumStart(SFX_BOSS3_IMPACT);
            }
            break;

        case 100:
            boss->qLegLength += boss->qLegSpeed;
            if (boss->qLegLength <= 0x4800) {
                boss->qLegSpeed = -0x1C0;
                boss->state = 110;
            }
            boss->qY = 0xAD00 - boss->qLegLength;
            break;

        case 110:
            boss->qLegSpeed += 0x10;
            boss->qLegLength += boss->qLegSpeed;

            if (boss->qLegLength >= 0x4800) {
                boss->qLegLength = 0x4800;
                boss->stateTimer = 0x3C;
                boss->state = 200;
            }
            boss->qY = 0xAD00 - boss->qLegLength;
            break;

        case 200:
            if (--boss->stateTimer == 0) {
                Boss3_SetEggmanFace(boss, 1);
                boss->stateTimer = 0x3C;
                boss->state = 210;
            }
            break;

        case 210:
            if (--boss->stateTimer == 0) {
                Boss3_SetEggmanFace(boss, 0);
                boss->stateTimer = 0x3C;
                boss->state = 1000;
            }
            break;

        case 1000:
            if (--boss->stateTimer == 0) {
                boss->stateTimer = 1;
                boss->state = 0;
                BossCommon_ResetCoopSync();
                gRunningTask->entryFn = Boss3_TaskFight;
            }
            break;
    }
    Boss3_LayoutParts(boss);
}

void Boss3_UpdateDefeatSequence(Boss3Walker *boss)
{
    s32 bounceSpeeds[4];
    s32 offsetStep;
    u32 randRadius;
    u32 angle;
    u16 burstAngle;
    u8 partIndex;
    s32 dirX, dirY;

    // TODO: This matches by just setting sp10 directly,
    //       but Boss3_UpdateAttackState (which is later in the ROM)
    //       references kBoss3WalkSpeedByLives, which is above kBoss3DefeatBounceSpeeds.
    //       And none of the other functions reference them... unless they're unused somewhere?
    //       So the .rodata section would not be correct.
    memcpy(bounceSpeeds, kBoss3DefeatBounceSpeeds, sizeof(bounceSpeeds));

    switch (boss->state) {
        case 0: {
            if (boss->invincibilityTimer == 0 || --boss->invincibilityTimer == 0) {
                boss->state = 10;
                Boss3_SetEggmanFace(boss, 3);
            }
        } break;

        case 10: {
            boss->stateTimer = 0;
            boss->stateBytes[2] = 0;
            boss->qSpeedX = 0;
            boss->qSpeedY = bounceSpeeds[boss->stateBytes[2]] << 8;
            boss->qLegSpeed = -0x400;
            m4aSongNumStart(SFX_BOSS_EXPLOSION);
            boss->state = 100;
        } break;

        case 100: {
            boss->stateTimer++;
            boss->qSpeedY += 0x20;
            if (boss->qSpeedY >= 0x800) {
                boss->qSpeedY = 0x800;
            }
            boss->qY += boss->qSpeedY;
            boss->qLegSpeed += 0x20;
            for (partIndex = 2, offsetStep = 0x80; partIndex < EGGFOOT_BODY_PART_TOTAL; partIndex++) {
                if (1 & partIndex) {
                    boss->partSprites[partIndex].x += offsetStep;
                    offsetStep += 0x80;
                } else {
                    boss->partSprites[partIndex].x -= offsetStep;
                }
                boss->partSprites[partIndex].y += boss->qLegSpeed;
            }

            if (1 & boss->stateTimer) {
                s32 offsetY;
                angle = LCG_NEXT_U32() & 0x3FF;
                randRadius = LCG_NEXT_U32() % 48U;
                dirX = (((u32)(randRadius * COS(angle)) >> 6));
                offsetY = (((u32)(randRadius * SIN(angle)) >> 6));
                dirY = offsetY;
                BossParticle_Create(7, (boss->qX + dirX) >> 8, (boss->qY + dirY) >> 8, 0x400, angle, 0x14, 0x80, boss->tilePoolDebris);
            }
            if ((0x3F & boss->stateTimer) == 0) {
                m4aSongNumStart(SFX_BOSS_EXPLOSION);
            }
            if ((boss->qY + 0x1000) >= 0xB500) {
                ScreenShake_Start(0x800U, 0x20U, 0U, -1U, 0x91U);
                if (++boss->stateBytes[2] > 3U) {
                    boss->stateTimer = 0xB4;
                    boss->state = 0x6E;
                } else {
                    boss->qSpeedY = bounceSpeeds[boss->stateBytes[2]] << 8;
                }
                m4aSongNumStart(SFX_BOSS3_IMPACT);
            }
        } break;

        case 110: {
            if (--boss->stateTimer == 0) {
                boss->stateTimer = 0x19;
                boss->state = 200;
            }
            if (1 & boss->stateTimer) {
                u32 sinVal;
                angle = LCG_NEXT_U32() % TRIG_STEPS_PER_TURN;
                randRadius = LCG_NEXT_U32() % 80U;
                dirX = (((u32)(randRadius * COS(angle)) >> 6));
                sinVal = (randRadius * SIN(angle));
#ifndef NON_MATCHING
                BossParticle_Create(7, (boss->qX + dirX) >> 8, gCameraState.y + (sinVal = ((sinVal >>= 14) + 80)), 0x200, angle, 0x1E, 0,
                            boss->tilePoolDebris);
#else
                sinVal = (sinVal >> 14) + 80;
                BossParticle_Create(7, (boss->qX + dirX) >> 8, gCameraState.y + sinVal, 0x200, angle, 0x1E, 0, boss->tilePoolDebris);
#endif
            }

            if ((0x3F & boss->stateTimer) == 0) {
                m4aSongNumStart(SFX_BOSS_EXPLOSION);
            }
        } break;

        case 200: {
            boss->stateBytes[3] ^= 1;
            if (--boss->stateTimer == 0) {
                for (burstAngle = 0; burstAngle < 0x400; burstAngle += 0x80) {
                    BossParticle_Create(7, boss->qX >> 8, boss->qY >> 8, 0x200, burstAngle, 30, 0, boss->tilePoolDebris);
                }
                m4aSongNumStart(SFX_BOSS_EXPLOSION);
                boss->stateBytes[3] = 0;
                boss->stateTimer = 0xA;
                boss->state = 210;
            }
        } break;

        case 210: {
            if (--boss->stateTimer == 0) {
                for (burstAngle = 0; burstAngle < 0x400; burstAngle += 0x80) {
                    BossParticle_Create(7, boss->qX >> 8, boss->qY >> 8, 0x200, burstAngle, 30, 0, boss->tilePoolDebris);
                }
                boss->stateTimer = 0xA;
                boss->state = 1000;
            }
        } break;

        case 1000: {
            if (--boss->stateTimer == 0) {
                boss->state = 0;
                gRunningTask->entryFn = Boss3_TaskDefeatedRelease;
            }
        } break;
    }

    boss->partSprites[0].x = boss->qX;
    boss->partSprites[0].y = boss->qY;
    boss->partSprites[1].x = boss->partSprites[0].x;
    boss->partSprites[1].y = boss->partSprites[0].y;
    boss->playerPair[0]->moveState |= MOVE_FLAG_IGNORE_INPUT;
    boss->playerPair[1]->moveState |= MOVE_FLAG_IGNORE_INPUT;
}

void Boss3_UpdateAttackState(Boss3Walker *boss)
{
    s32 lowLivesFlag;
    u32 rnd;
    SpriteInstance *s;

    switch (boss->state) {
        case 0x0:
            boss->stateTimer = 1;
            boss->state = 0x64;
            boss->walkDirection = 0;
            boss->qSpeedX = 0;
            boss->qSpeedY = 0;
            break;
        case 0x64:
            boss->qLegSpeed = -0x1C0;
            boss->state = 0x6E;
            break;
        case 0x6E:
            boss->qLegSpeed += 0x10;
            boss->qLegLength += boss->qLegSpeed;

            if (boss->qLegLength >= 0x8000) {
                boss->qLegLength = 0x8000;
                boss->qSpeedY = -boss->qLegSpeed;
                boss->qLegSpeed = -0x180;
                boss->state = 0xC8;
            }

            boss->qY = 0xAD00 - boss->qLegLength;
            break;
        case 0xC8:
            boss->qSpeedY -= 0x20;
            boss->qY += boss->qSpeedY;
            if (boss->qY <= 0) {
                boss->qY = 0;
            }
            boss->qLegLength += boss->qLegSpeed;
            if (boss->qLegLength <= 0x4800) {
                boss->qLegLength = 0x4800;
            }

            if ((boss->qY <= 0) && (boss->qLegLength <= 0x4800)) {
                s = (SpriteInstance *)&boss->partSprites[6].s;
                s->animId = 0x4C4;
                s->variant = 1;
                s = (SpriteInstance *)&boss->partSprites[7].s;
                s->animId = 0x4C4;
                s->variant = 1;
                boss->qSpeedY = 0;
                boss->stateTimer = 0x3C;
                boss->state = 0x12C;
            }
            break;
        case 0x12C:
            if (--boss->stateTimer == 0) {
                boss->stateBytes[4] = 0;
                if (boss->walkDirection != 0) {
                    boss->qSpeedX = +kBoss3WalkSpeedByLives[boss->lives];
                } else {
                    boss->qSpeedX = -kBoss3WalkSpeedByLives[boss->lives];
                }

                rnd = (u32)LCG_NEXT_U32();
                rnd = rnd % 10000U;

                if (rnd <= 0x3E7U) {
                    boss->stateTimer = 0x3C;
                } else if (rnd <= 0xF9FU) {
                    boss->stateTimer = 0xB4;
                } else if (rnd <= 0x1F3FU) {
                    boss->stateTimer = 0xF0;
                } else {
                    boss->stateTimer = 0x12C;
                }
                boss->walkDirection ^= 1;
                boss->state = 0x136;
            }
            break;
        case 0x136:
            boss->qX += boss->qSpeedX;
            if (boss->qSpeedX < 0) {
                if (boss->qX <= 0x52000) {
                    boss->qX = 0x52000;
                    boss->qSpeedX = -boss->qSpeedX;
                }
            } else {
                if (boss->qX >= 0x60800) {
                    boss->qX = 0x60800;
                    boss->qSpeedX = -boss->qSpeedX;
                }
            }

            if (--boss->stateTimer == 0) {
                boss->qSpeedX = 0;
                boss->stateTimer = 0x3C;
                boss->state = 0x190;
            }
            break;
        case 0x190:
            if (--boss->stateTimer == 0) {
                boss->state = 0x19A;
            }
            break;
        case 0x19A:
            lowLivesFlag = 0;
            if (gStageData.difficulty == 0) {
                if ((u32)boss->lives < 5) {
                    lowLivesFlag = 1;
                }
            } else if ((u32)boss->lives < 4) {
                lowLivesFlag = 1;
            }

            rnd = (u32)LCG_NEXT_U32() >> 1;
            rnd = rnd % 10000U;
            if (lowLivesFlag != 0) {
                if (rnd < 0x1770) {
                    boss->state = 0x1F4;
                } else {
                    boss->state = 0x258;
                }
            } else {
                if (rnd < 0x1F40) {
                    boss->state = 0x1F4;
                } else {
                    boss->state = 0x258;
                }
            }
            break;
        case 0x1F4:
            boss->qSpeedX = 0;
            boss->qSpeedY = 0;
            boss->qLegSpeed = 0x200;
            boss->state = 0x1FE;
            break;
        case 0x1FE:
            boss->qSpeedY += 0x20;
            if (boss->qSpeedY >= 0x400) {
                boss->qSpeedY = 0x400;
            }
            boss->qY += boss->qSpeedY;
            boss->qLegLength += boss->qLegSpeed;
            if (boss->qLegLength >= 0x8000) {
                boss->qLegLength = 0x8000;
            }

            if (Boss3_CheckSlamLandedInline(boss) == 1) {
                ScreenShake_Start(0x800U, 0x20U, 0U, -1U, 0x91);
                boss->qLegSpeed = -0x200;
                boss->state = 0x203;
                m4aSongNumStart(SFX_BOSS3_IMPACT);
            }
            break;
        case 0x203:
            boss->qLegLength += boss->qLegSpeed;
            if (boss->qLegLength <= 0x4800) {
                boss->qLegSpeed = -0x1C0;
                boss->state = 0x208;
            }
            boss->qY = 0xAD00 - boss->qLegLength;
            break;
        case 0x208:
            boss->qLegSpeed += 0x10;
            boss->qLegLength += boss->qLegSpeed;
            if (boss->qLegLength >= 0x4800) {
                boss->qLegLength = 0x4800;
                boss->stateTimer = 0x3C;
                boss->state = 0x212;
            }
            boss->qY = 0xAD00 - boss->qLegLength;
            break;
        case 0x212:
            if (--boss->stateTimer == 0) {
                boss->state = 100;
            }
            break;
        case 0x258: {
            s = (SpriteInstance *)&boss->partSprites[6].s;
            s->animId = 0x4C4;
            s->variant = 0;
            s = (SpriteInstance *)&boss->partSprites[7].s;
            s->animId = 0x4C4;
            s->variant = 0;
            boss->stateTimer = 0x3C;
            boss->state = 0x262;
        } break;
        case 0x262:
            if (--boss->stateTimer == 0) {
                boss->qSpeedX = 0;
                boss->qSpeedY = 0;
                boss->qLegSpeed = 0x200;
                boss->state = 0x26C;
            }
            break;
        case 0x26C:
            boss->qSpeedY += 0x20;
            if (boss->qSpeedY >= 0x400) {
                boss->qSpeedY = 0x400;
            }
            boss->qY += boss->qSpeedY;
            boss->qLegLength += boss->qLegSpeed;
            if (boss->qLegLength >= 0x8000) {
                boss->qLegLength = 0x8000;
            }

            if (Boss3_CheckSlamLandedLowInline(boss) == 1) {
                ScreenShake_Start(0x800U, 0x20U, 0U, -1U, 0x91);
                boss->qLegSpeed = -0x200;
                boss->state = 0x271;
                boss->shockwaveState = 0xA;
                m4aSongNumStart(SFX_BOSS3_IMPACT);
            }
            break;
        case 0x271:
            boss->qLegLength += boss->qLegSpeed;
            if (boss->qLegLength <= 0x4800) {
                boss->qLegSpeed = -0x1C0;
                boss->state = 0x276;
            }
            boss->qY = 0xB100 - boss->qLegLength;
            break;
        case 0x276:
            boss->qLegSpeed += 0x10;
            boss->qLegLength += boss->qLegSpeed;
            if (boss->qLegLength >= 0x4800) {
                boss->qLegLength = 0x4800;
                boss->stateTimer = 0x3C;
                boss->state = 0x280;
            }
            boss->qY = 0xB100 - boss->qLegLength;
            break;
        case 0x280:
            if (--boss->stateTimer == 0) {
                boss->state = 0x28A;
            }
            break;
        case 0x28A:
            boss->qLegSpeed = -0x1C0;
            boss->state = 0x294;
            break;
        case 0x294:
            boss->qLegSpeed += 0x10;
            boss->qLegLength += boss->qLegSpeed;
            if (boss->qLegLength >= 0x8000) {
                boss->qLegLength = 0x8000;
                boss->qSpeedY = -boss->qLegSpeed;
                boss->qLegSpeed = -0x180;
                boss->state = 0xC8;
            }
            boss->qY = 0xB100 - boss->qLegLength;
            break;
    }
    if (boss->invincibilityTimer != 0) {
        if (--boss->invincibilityTimer == 0) {
            Boss3_SetEggmanFace(boss, 0);
        }
    }
    Boss3_LayoutParts(boss);
}

void Boss3_TaskSelectIntro(void)
{
    Boss3Walker *boss = TASK_PAYLOAD(gRunningTask);

    if (BossCommon_BeginCoopRegroup() != 0) {
        gRunningTask->entryFn = Boss3_TaskIntroWaitCutscene;
    } else {
        gRunningTask->entryFn = Boss3_TaskIntroWaitPlayers;
    }
    Boss3_Render(boss);
}

void Boss3_TaskIntroWaitCutscene(void)
{
    Boss3Walker *boss = TASK_PAYLOAD(gRunningTask);
    if (*boss->bossPhase == 3) {
        Tasks_Kill(gRunningTask);
        return;
    }
    Boss3_Render(boss);
    if ((*boss->bossPhase == 2) && ((BossCommon_PollCoopRegroup() << 0x18) != 0)) {
        gRunningTask->entryFn = (void (*)())Boss3_TaskIntroWaitPlayers;
    }
}

void Boss3_TaskIntroDrop(void)
{
    Boss3Walker *boss = TASK_PAYLOAD(gRunningTask);

    Boss3_UpdateIntroDrop(boss);
    Boss3_Render(boss);
}

void Boss3_TaskAwaitHostDefeat(void)
{
    Boss3Walker *boss = TASK_PAYLOAD(gRunningTask);

    boss->playerPair[0]->moveState |= MOVE_FLAG_IGNORE_INPUT;
    boss->playerPair[1]->moveState |= MOVE_FLAG_IGNORE_INPUT;
    Boss3_Render(boss);
}

void Boss3_TaskDefeated(void)
{
    Boss3Walker *boss = TASK_PAYLOAD(gRunningTask);

    Boss3_UpdateDefeatSequence(boss);
    Boss3_Render(boss);
}

void Boss3_OnDestroy(TaskNode *t)
{
    Boss3Walker *boss = TASK_PAYLOAD(t);

    if (boss->tilePoolBody != NULL) {
        VramHeap_Release(boss->tilePoolBody);
        boss->tilePoolBody = NULL;
    }

    if (boss->tilePoolDebris != NULL) {
        VramHeap_Release(boss->tilePoolDebris);
        boss->tilePoolDebris = NULL;
    }
}

s32 Boss3_CheckSlamLanded(Boss3Walker *boss)
{
    s32 landed = 0;

    // TODO: This should be able to be written with 2 conditions...
    s32 bottomEdge = boss->qY + 0x800 + boss->qLegLength;
    if (bottomEdge >= 0xB500) {
        bottomEdge = 0xAD00 - boss->qLegLength;
        boss->qY = bottomEdge;
        landed = 1;
    }
    return landed;
}

s32 Boss3_CheckSlamLandedLow(Boss3Walker *boss)
{
    s32 landed = 0;

    // TODO: This should be able to be written with 2 conditions...
    s32 bottomEdge = boss->qY + 0x800 + boss->qLegLength;
    if (bottomEdge >= 0xB900) {
        bottomEdge = 0xB100 - boss->qLegLength;
        boss->qY = bottomEdge;
        landed = 1;
    }
    return landed;
}

void Boss3_BeginDefeat(Boss3Walker *boss)
{
    u8 pid;

    boss->state = 0;
    boss->stateTimer = 1;
    boss->shockwaveState = 0;

    for (pid = 0; pid < ARRAY_COUNT(boss->playerPair); pid++) {
        boss->playerPair[pid]->moveState |= MOVE_FLAG_IGNORE_INPUT;
        boss->playerPair[pid]->qSpeedGround = 0;
        boss->playerPair[pid]->qSpeedAirX = 0;
    }
}
