#include "global.h"
#include "core.h"
#include "trig.h"
#include "malloc_vram.h"
#include "mp_link_sync.h"
#include "lib/m4a/m4a.h"
#include "game/save.h"
#include "game/badnik_common.h"
#include "game/shared/stage/screen_shake.h"
#include "game/sa3/bosses/gemerl.h"
#include "game/sa3/bosses/eggman_escape.h"
#include "game/sa3/stage/stage.h"
#include "game/shared/stage/music_manager.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/shared/stage/terrain_collision.h"
#include "game/interactables/blue_red_button.h"
#include "constants/animations.h"
#include "constants/move_states.h"
#include "constants/interactables.h"
#include "constants/songs.h"

typedef struct {
    /* 0x0C */ s32 qPosX;
    /* 0x0C */ s32 qPosY;
    /* 0x0C */ s32 reserved8;
    /* 0x0C */ s32 reservedC;
    /* 0x10 */ u8 *bossPhase;
    /* 0x14 */ u8 hitSpinTimer;
    /* 0x15 */ s8 hitPlayerIndex;
    /* 0x16 */ s8 explosionStatus;
    /* 0x17 */ u8 explosionStep;
    /* 0x18 */ s8 explosionTimer;
    /* 0x19 */ s8 explosionCount;
    /* 0x1A */ s8 reserved1A;
    /* 0x1B */ s8 entranceWallState;
    /* 0x1C */ s8 exitWallState;
    /* 0x1D */ u8 lives;
    /* 0x1E */ u8 surfaceAngle;
    /* 0x1F */ u8 probeAngle;
    /* 0x20 */ u8 contactSide;
    /* 0x21 */ u8 touchDamageSuppressed;
    /* 0x22 */ u8 buttonMapX;
    /* 0x23 */ s8 invincibilityTimer;
    /* 0x24 */ s8 rollDirection;
    /* 0x25 */ u8 remoteHitPending;
    /* 0x26 */ s8 hitSideX;
    /* 0x27 */ s8 hitSideY;
    /* 0x28 */ s16 reserved28;
    /* 0x2A */ u16 bounceCount;
    /* 0x2C */ u16 qSpinAngle;
    /* 0x2E */ u16 phaseTimer;
    /* 0x30 */ u16 redirectTimer;
    /* 0x34 */ u8 *tilePool;
    /* 0x38 */ s32 qVelX;
    /* 0x3C */ s32 qVelY;
    /* 0x40 */ s32 qDriftX;
    /* 0x44 */ s32 qDriftY;
    /* 0x48 */ PointS32 qScreenPos;
    /* 0x50 */ PlayerActor *player;
    /* 0x54 */ PlayerActor *partner;
    /* 0x58 */ EntityPlacement spawnEntity;
    /* 0x60 */ SpriteAffineParams tf;
    /* 0x6C */ SpriteInstance sprBody;
    /* 0x94 */ SpriteInstanceHb2 sprEggman;
    /* 0xC4 */ SpriteInstance sprBlast;
    /* 0xEC */ u8 padEC[0x10];
    /* 0xC4 */ SpriteInstance sprHitProbe;
} Boss2Wheeler; /* 0x124 */

typedef struct {
    /* 0x00 */ s32 reserved0;
    /* 0x04 */ s32 reserved4;
    /* 0x08 */ u8 reserved8;
    /* 0x09 */ u8 playerIndex;
    /* 0x0A */ u8 hitSideX;
    /* 0x0B */ u8 hitSideY;
    /* 0x0C */ u16 offsetX;
    /* 0x0E */ u16 offsetY;
    /* 0x10 */ s32 qWorldX;
    /* 0x10 */ s32 qWorldY;
    /* 0x10 */ s32 pad18;
    /* 0x1C */ SpriteInstance *s;
    /* 0x20 */ u8 pad20[8];
} Boss2HitContext;

typedef struct {
    /* 0x00 */ u8 *data;
    /* 0x04 */ s32 dx;
    /* 0x08 */ s32 qOffsetX;
    /* 0x0C */ s32 qOffsetY;
    /* 0x10 */ SpriteInstanceHb2 s;
} Boss2EntranceWall;

typedef struct {
    /* 0x00 */ u8 *data;
    /* 0x04 */ s32 dx;
    /* 0x08 */ s32 qOffsetX;
    /* 0x0C */ s32 qOffsetY;
    /* 0x10 */ SpriteInstanceHb2 s;
} Boss2ExitWall;

void Boss2Entrance_TaskSlideWall(void);
void Boss2Entrance_OnDestroy(struct TaskNode *t);

void Boss2_TaskAwaitRegroup(void);
void Boss2_TaskAwaitArenaEntry(void);
void Boss2_TaskSealArena(void);
void Boss2_TaskRollIntoPlace(void);
void Boss2_TaskIntroPause(void);
void Boss2_TaskFight(void);
void Boss2_TaskSpawnButtonEntity(void);
void Boss2_OnDestroy(struct TaskNode *t);
void Boss2Exit_TaskSlideWall(void);
void Boss2Exit_OnDestroy(struct TaskNode *);
void Boss2_ResetMotion(Boss2Wheeler *boss);
void Boss2_InitSprites(Boss2Wheeler *boss);
u8 Boss2_ProbeSurface(Boss2Wheeler *boss);
bool32 Boss2_HandleDamage(Boss2Wheeler *boss);
AnimStepResult Boss2_UpdateEggmanSprite(Boss2Wheeler *boss);
void Boss2Entrance_TaskFollowCamera(void);
void Boss2_TaskCoopClientDefeated(void);
void Boss2_TaskDefeatedRiseUp(void);
void Boss2_BeginDefeat(Boss2Wheeler *boss);
void Boss2_BouncePlayerOff(PlayerActor *);
void Boss2_UpdateSpin(Boss2Wheeler *boss);
void Boss2_PickRandomDirection(Boss2Wheeler *boss);
void Boss2_UpdateBodyBg(Boss2Wheeler *boss);
void Boss2Entrance_Create(u8 *out, u8 *vram);
s32 Boss2_CheckPlayerAttack(Boss2Wheeler *boss);
void Boss2Exit_Create(u8 *out, u8 *vram);
void Boss2_ResolveRightWallContact(Boss2Wheeler *boss, PointS32 *vec);
void Boss2_ResolveCeilingContact(Boss2Wheeler *boss, PointS32 *vec);
void Boss2_ResolveLeftWallContact(Boss2Wheeler *boss, PointS32 *vec);
u8 Boss2_ResolveFloorContact(Boss2Wheeler *boss, PointS32 *vec);
void Boss2_SpinBackward(Boss2Wheeler *boss);
void Boss2_SpinForward(Boss2Wheeler *boss);
void Boss2_TaskReleasePlayers(void);
s32 Boss2_ResolvePlayerContacts(Boss2HitContext *); /* extern */
void Boss2_TaskFinish(); /* extern */
void Player_OfferEnemyTarget(s32, s32);
void Boss2Exit_TaskRise(void);
void Boss2Exit_PushPlayersOut(Boss2ExitWall *strc);
bool32 Boss2Exit_RaiseWall(Boss2ExitWall *exit);
bool32 Boss2_StepRiseOffscreen(Boss2Wheeler *boss);
void Boss2_TaskDefeatedExplode(void);
void Boss2_TaskDefeatedBounce(void);

void Boss2_TaskDefeatedFall(void);
void Boss2_BounceOffScreenEdges(Boss2Wheeler *boss);
void Boss2_TaskDefeatedLand(void);
void Boss2_TaskDefeatedEnd(void);
void Boss2_StepExplosionSequence(Boss2Wheeler *boss);
void Boss2_TaskWaitPhaseStart(void);
bool32 Boss2_StepBounceFall(Boss2Wheeler *boss);
void Boss2_TaskFinalExplosion(void);
bool8 BossCommon_PollCoopRegroup(void);
bool32 Boss2_StepFall(Boss2Wheeler *boss);

extern const u8 kBoss2BounceSpeeds[];
extern const u8 kBoss2ExplosionDelays[];
extern void Boss7Wreck_Create(PointS32 *, s8 *);
extern void Boss7Plume_Create(SpriteInstance *s, PointS32 *vec, s8 *param2);
extern void Boss7Radial_Create(SpriteInstance *, PointS32 *vec, s8 *);
extern void EggmanEscape_Create(s32 *, NoArgCallback);
extern bool8 BossCommon_BeginCoopRegroup(void);
extern void BossCommon_ReleasePlayers(void);
extern void BossCommon_ResetCoopSync(void);
extern const TileLoadEntryAnimFirst kBoss2SpriteAnims[8];
extern void BgLayer_QueueSprite(SpriteInstance *);

typedef struct {
    s32 pad00;
    s32 pad04;
    s32 pad08;
    s32 pad0C;
} Boss2UnusedQuad;

static inline void Boss2_SetBgRotationInline(u16 p0, s16 p3, s16 p4, s16 p5, s16 p6)
{
    BgLayer_ComputeAffineReg(p0, 0x100, 0x100, p3, p4, p5, p6, gBgAffineParams);
}

static inline void Boss2_UpdateBodyBgInline(Boss2Wheeler *boss)
{
    SpriteInstance *s;
    PointS32 pos;
    u16 angle;

    pos.x = I(boss->qPosX) - gCameraState.x;
    pos.y = I(boss->qPosY) - gCameraState.y;
    boss->qScreenPos.x = pos.x * 0x100;
    boss->qScreenPos.y = pos.y * 0x100;
    angle = boss->qSpinAngle >> 4;
    BgLayer_ComputeAffineReg(angle, 0x100, 0x100, 0x28, 0x28, pos.x, pos.y, gBgAffineParams);
    s = (SpriteInstance *)&boss->sprBody;
    s->x = 40;
    s->y = 40;
    BgAnim_StepSprite(s);
    BgLayer_QueueSprite(s);
}

// Officially called: "Egg Ball No. 2"
TaskNode *Boss2_Create(u8 *bossPhase, s32 worldX, s32 worldY)
{
    s32 unusedSlot;
    TaskNode *t = Tasks_Spawn(Boss2_TaskAwaitRegroup, sizeof(Boss2Wheeler), 0x2100U, 0U, Boss2_OnDestroy);
    Boss2Wheeler *boss = TASK_PAYLOAD(t);
    gStageData.bossTask = t;
    boss->reserved28 = 0;
    boss->reserved8 = worldX << 8;
    boss->reservedC = worldY << 8;
    boss->bossPhase = bossPhase;
    boss->hitSpinTimer = 0;
    boss->explosionStep = 0;
    boss->explosionStatus = 0;
    boss->bounceCount = 0;
    boss->hitPlayerIndex = 0;
    boss->hitSideX = 0;
    boss->hitSideY = 0;
    boss->qPosX = 0x5DA00;
    boss->qPosY = 0xDC00;
    boss->qScreenPos.x = Q(DISPLAY_CENTER_X);
    boss->qScreenPos.y = Q(DISPLAY_CENTER_Y);

    if (gStageData.difficulty == DIFFICULTY_LEVEL_STANDARD) {
        boss->lives = 8;
    } else {
        boss->lives = 6;
    }

    boss->rollDirection = 1;
    boss->contactSide = 3;
    boss->qSpinAngle = 0x17C0;
    boss->remoteHitPending = 0;
    boss->player = &gPlayers[PLAYER_SLOT_A];
    boss->partner = &gPlayers[PLAYER_SLOT_B];
    Boss2_ResetMotion(boss);
    gDisplayControl |= DISPCNT_BG2_ON;
    DmaFill32(3, 0, BG_CHAR_ADDR_FROM_BGCNT(2), 2 * TILE_SIZE_4BPP);
    Boss2_InitSprites(boss);

    gRngState = gFrameCounter;
    BossCommon_SeedCoopRandom();

    return t;
}

void Boss2_ResetMotion(Boss2Wheeler *boss)
{
    boss->invincibilityTimer = 0;
    boss->phaseTimer = 0x78;
    boss->redirectTimer = 0;
    boss->entranceWallState = 0;
    boss->exitWallState = 0;
    boss->qDriftX = -0x100;
    boss->qDriftY = 0;
    boss->qVelX = 0;
    boss->qVelY = 0;
    boss->surfaceAngle = 0;
    boss->probeAngle = 0;
    boss->touchDamageSuppressed = 0;
    boss->explosionTimer = 0;
    boss->reserved1A = 0;
    CpuFill16(0, &boss->sprEggman.hitboxSlots[1].bounds, sizeof(boss->sprEggman.hitboxSlots[1].bounds));
    CpuFill16(0, &boss->sprHitProbe.hitboxSlots[0].bounds, sizeof(boss->sprHitProbe.hitboxSlots[0].bounds));
}

void Boss2_InitSprites(Boss2Wheeler *boss)
{
    SpriteInstance *s;
    SpriteInstance *s2;
    SpriteInstance *s3;
    SpriteAffineParams *tf;
    void *unusedPtr;

    u8 *vram = VramHeap_Acquire(0x84);
    s = &boss->sprBody;
    s->tiles = (void *)(BG_VRAM + 0x4040);
    s->animId = kBoss2SpriteAnims[0].animId;
    s->variant = kBoss2SpriteAnims[0].variant;
    s->lastVariantId = -1;
    s->x = 40;
    s->y = 40;
    s->oamOrderBits = 0x500;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0x11000;
    s->hitboxSlots[0].index = -1;
    BgAnim_StepSprite(s);

    s2 = (SpriteInstance *)&boss->sprEggman;
    tf = &boss->tf;
    s2->tiles = vram;
    vram += (kBoss2SpriteAnims[2].tileCount * TILE_SIZE_4BPP);
    s2->animId = kBoss2SpriteAnims[2].animId;
    s2->variant = kBoss2SpriteAnims[2].variant;
    s2->lastVariantId = -1;
    s2->x = I(boss->qScreenPos.x);
    s2->y = I(boss->qScreenPos.y);
    s2->oamOrderBits = 0x640;
    s2->scriptPos = 0;
    s2->qFrameTimer = 0;
    s2->playbackRate = 0x10;
    s2->paletteSlot = 0;
    s2->frameFlags = 0x106A;
    s2->hitboxSlots[0].index = -1;
    tf->rotation = 0x100;
    tf->x = s2->x;
    tf->y = s2->y;
    tf->qScaleX = Q(1);
    tf->qScaleY = Q(1);
    SpriteXform_Apply(s2, tf);
    SpriteAnim_Step(s2);

    s3 = &boss->sprBlast;
    s3->tiles = vram;
    vram += 116 * TILE_SIZE_4BPP;
    s3->animId = ANIMATION_BOSS_EXPLOSION;
    s3->variant = 0;
    s3->lastVariantId = -1;
    s3->x = I(boss->qPosX) - gCameraState.x;
    s3->y = I(boss->qPosY) - gCameraState.y;
    s3->oamOrderBits = 0;
    s3->scriptPos = 0;
    s3->qFrameTimer = 0;
    s3->playbackRate = 0x10;
    s3->paletteSlot = 0;
    s3->frameFlags = 0;
    s3->hitboxSlots[0].index = -1;
    SpriteAnim_Step(s3);

    boss->tilePool = vram;
}

void Boss2_TaskAwaitArenaEntry()
{
    Boss2Wheeler *boss = TASK_PAYLOAD(gRunningTask);
    s16 pid;
    u8 *vram;

    if (*boss->bossPhase == 3) {
        Tasks_Kill(gRunningTask);
        return;
    } else if (*boss->bossPhase == 2) {
        for (pid = 0; pid < SOLO_TEAM_SIZE; pid++) {
            PlayerActor *p = &gPlayers[pid];
            if (I(p->qWorldX) < 1145 || I(p->qWorldX) >= 1545) {
                return;
            }
        }

        m4aSongNumStop(BGM_SUNSET_HILL_ACT_3);
        MusManager_RequestSong(50);

        vram = boss->tilePool;
        vram += (18 * TILE_SIZE_4BPP);
        Boss2Entrance_Create((u8 *)&boss->entranceWallState, vram);
        Boss2Exit_Create((u8 *)&boss->exitWallState, vram);

        vram += (18 * TILE_SIZE_4BPP);
        boss->tilePool = vram;

        boss->surfaceAngle = 0xC0;
        gRunningTask->entryFn = Boss2_TaskSealArena;
    }
}

void Boss2_TaskSealArena(void)
{
    PlayerActor *p = NULL;
    Boss2Wheeler *boss = TASK_PAYLOAD(gRunningTask);
    u8 pid;

    if (*boss->bossPhase == 2) {
        boss->entranceWallState = 1;
        boss->exitWallState = 1;

        for (pid = 0; pid < SOLO_TEAM_SIZE; pid++) {
            p = PLAYER_FROM_SLOT_A(pid);
            p->layer = (p->layer == PLAYER_PLANE_FRONT) ? PLAYER_PLANE_BACK : PLAYER_PLANE_FRONT;
        }

        gRunningTask->entryFn = Boss2_TaskRollIntoPlace;
    }

    Boss2_UpdateBodyBg(boss);
    Boss2_UpdateEggmanSprite(boss);
}

void Boss2_TaskRollIntoPlace(void)
{
    Boss2Wheeler *boss = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s;

    boss->qPosX += boss->qVelX;
    boss->qPosY += boss->qVelY;
    Boss2_ProbeSurface(boss);
    Boss2_UpdateSpin(boss);
    boss->qVelX = COS(boss->surfaceAngle * 4) >> 9;
    boss->qVelY = SIN(boss->surfaceAngle * 4) >> 9;
    boss->qVelY += boss->qDriftY;
    boss->qVelX += boss->qDriftX;
    boss->probeAngle = boss->surfaceAngle;
    Boss2_UpdateBodyBg(boss);
    Boss2_UpdateEggmanSprite(boss);

    if ((ABS(boss->qVelX) < 2) && (boss->surfaceAngle < 2)) {
        BossCommon_ResetCoopSync();
        Boss2_ResetMotion(boss);

        boss->rollDirection = -1;
        do {
            boss->contactSide = 0;
        } while (0);
        boss->qDriftX = 0x80;
        boss->qSpinAngle = 0;
        boss->phaseTimer = 0;

        s = (SpriteInstance *)&boss->sprEggman;
        s->animId = kBoss2SpriteAnims[2].animId;
        s->variant = kBoss2SpriteAnims[2].variant;
        s->lastVariantId = -1;

        gRunningTask->entryFn = Boss2_TaskIntroPause;
    }
}

void Boss2_TaskIntroPause(void)
{
    Boss2Wheeler *boss = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s;
    s16 unusedValue;

    if (++boss->phaseTimer > 0x3CU) {
        boss->phaseTimer = 0;
        gRunningTask->entryFn = Boss2_TaskSpawnButtonEntity;
        return;
    }

    Boss2_UpdateBodyBg(boss);

    if (Boss2_UpdateEggmanSprite(boss) == ANIM_STEP_FINISHED) {
        s = (SpriteInstance *)&boss->sprEggman;
        s->animId = kBoss2SpriteAnims[2].animId;
        s->variant = kBoss2SpriteAnims[2].variant;
        s->lastVariantId = -1;
    }
}

// TODO: Fake-match
void Boss2_TaskSpawnButtonEntity()
{
    Boss2Wheeler *boss = TASK_PAYLOAD(gRunningTask);
    s32 worldX = I(boss->qPosX);
    u16 regionX = (boss->qPosX >> 16);
    u16 regionY = (boss->qPosY >> 16);
    u8 *pByte0 = &boss->spawnEntity.x;
    u8 *pByte;
#ifndef NON_MATCHING
    register u8 *pByteR3 asm("r3");
#else
    u8 *pByteR3;
#endif
    s32 newY;
    s32 worldY;
    s32 zero = 0;
    *pByte0 = ((u8)worldX) >> 3;
    worldY = (I(boss->qPosY) + 38);
    pByte = &boss->spawnEntity.y;
    *pByte = (u8)worldY >> 3;
    pByte = &boss->spawnEntity.index;
    *pByte = IA_ID_BLUE_BUTTON;

    pByte = &boss->spawnEntity.params.rawParams[0];
    *pByte = 10;
    pByteR3 = &boss->spawnEntity.params.rawParams[1];
    *pByteR3 = 1;
    pByteR3 = &boss->spawnEntity.params.rawParams[2];
    *pByteR3 = zero;
    pByteR3 = &boss->spawnEntity.params.rawParams[3];
    *pByteR3 = zero;
    pByteR3 = &boss->spawnEntity.params.rawParams[4];
    *pByteR3 = BIT_MASK_OF(0); // gets set to 0xFF once Boss is defeated, triggering Destructor of button
    boss->buttonMapX = *pByte0;
    BlueRedButton_CreateBlue(&boss->spawnEntity, regionX, regionY, 0);
    gRunningTask->entryFn = Boss2_TaskFight;
}

void Boss2_TaskFight(void)
{
    s16 buttonWorldY;
    s16 probeY;
    s16 buttonWorldX;
    s32 unusedA;
    s32 driftX;
    s32 unusedB;
    s32 velX;
    s32 bossXPos;
    s16 unusedC;
    s32 unusedD;
    s32 unusedE;
    s32 unusedF;
    u16 unusedG;
    u16 unusedH;
    u16 unusedI;
    u8 *unusedJ;
    s32 stoppedFlag;
    s32 unusedK;
    u8 unusedL;

    Boss2Wheeler *boss = TASK_PAYLOAD(gRunningTask);

    if ((boss->redirectTimer == 0) || (--boss->redirectTimer == 0)) {
        boss->qVelX = 0x1F4;
        boss->qDriftX = (s32)boss->qDriftX >> 1;
        boss->qVelY = 0x1F4;
        boss->qDriftY = (s32)boss->qDriftY >> 1;
    }
    boss->qPosX += boss->qVelX;
    boss->qPosY += boss->qVelY;
    stoppedFlag = Boss2_ProbeSurface(boss);
    if ((u8)boss->lives == 1) {
        boss->qVelX = COS(boss->surfaceAngle * 4) >> 7;
        boss->qVelY = SIN(boss->surfaceAngle * 4) >> 7;
    } else {
        boss->qVelX = COS(boss->surfaceAngle * 4) >> 8;
        boss->qVelY = SIN(boss->surfaceAngle * 4) >> 8;
    }
    boss->qVelY += boss->qDriftY;
    driftX = boss->qDriftX;
    velX = boss->qVelX + boss->qDriftX;
    boss->qVelX = velX;

    if (boss->redirectTimer != 0) {
        if (boss->qDriftX < 0) {
            boss->qVelX += Q(2);
        } else if (boss->qDriftX > 0) {
            boss->qVelX -= Q(2);
        }
        if (boss->qDriftY < 0) {
            boss->qVelY += Q(2);
        } else if (boss->qDriftY > 0) {
            boss->qVelY -= Q(2);
        }
    }

    if (boss->redirectTimer == 0) {
        Boss2_PickRandomDirection(boss);
        boss->redirectTimer = 0xFFFF;
    }

    Boss2_UpdateSpin(boss);
    boss->probeAngle = boss->surfaceAngle;
    Boss2_UpdateBodyBg(boss);
    Boss2_UpdateEggmanSprite(boss);
    if (stoppedFlag != 0) {
        Boss2_PickRandomDirection(boss);
    }
    if (Boss2_HandleDamage(boss) == 1) {
        gRunningTask->entryFn = Boss2_TaskDefeatedRiseUp;
        boss->spawnEntity.params.signedParams[4] = 0xFF;
    } else {
        s16 worldY;
        u16 regionX, regionY;
        bossXPos = boss->qPosX;
        regionX = (I(boss->qPosX) >> 8);
        regionY = (I(boss->qPosY) >> 8);
        buttonWorldX = (s16)((boss->buttonMapX));
        buttonWorldX = buttonWorldX * 8 + ((regionX << 8));
        worldY = WORLD_FROM_REGION_TILE(boss->spawnEntity.y, regionY);
        bossXPos = Q(bossXPos);
        probeY = (I(boss->qPosY) + 38);
        if ((buttonWorldX - 0x10 < (bossXPos >> 16)) && ((s32)(buttonWorldX + 0x10) > (bossXPos >> 16))) {
            buttonWorldY = worldY;
            if (((s32)(buttonWorldY - 8) < (s32)probeY) && ((s32)(buttonWorldY + 8) > (s32)probeY)) {
                boss->spawnEntity.params.signedParams[4] = 2;
            }
        }
    }
}

u8 Boss2_ProbeSurface(Boss2Wheeler *boss)
{
    u8 result = 0;
    s32 sinVal = -SIN_AS_Q8(boss->probeAngle * 4);
    s32 cosVal = +COS_AS_Q8(boss->probeAngle * 4);
    s32 qWorldX = boss->qPosX + sinVal * 32 + sinVal * 4 + sinVal * 2;
    s32 qWorldY = boss->qPosY + cosVal * 32 + cosVal * 4 + cosVal * 2;
    PointS32 vec;

    vec.x = I(qWorldX);
    vec.y = I(qWorldY);

    if ((u8)(boss->surfaceAngle + 0x60) <= 0x3FU) {
        Boss2_ResolveRightWallContact(boss, &vec);
    } else if ((u8)(boss->surfaceAngle - 0x60) <= 0x3FU) {
        Boss2_ResolveCeilingContact(boss, &vec);
    } else {
        u8 angleOffset = boss->surfaceAngle - 32;
        if (angleOffset < (u8) + Q(0.25)) {
            Boss2_ResolveLeftWallContact(boss, &vec);
        } else if (angleOffset >= (u8)-Q(0.25)) {
            result = Boss2_ResolveFloorContact(boss, &vec);
        }
    }
    return result;
}

// Fake-match
void Boss2_ResolveRightWallContact(Boss2Wheeler *boss, PointS32 *pos)
{
    s32 moveSign = 0;
    s32 unusedA;
    s8 *unusedB;
    s8 leftDist;
    u8 *unusedC;
    u8 unusedD;
    u8 centerDist;
    s32 unusedE;
    u8 nearestDist;
    s32 pushDist;

    centerDist = Terrain_MeasureTileDistanceAngle(pos->x + 0, pos->y, 0, 8, &boss->surfaceAngle, Terrain_ProbeTileAngleAlongX);
    leftDist = Terrain_MeasureTileDistanceAngle(pos->x - 8, pos->y, 0, 8, &boss->surfaceAngle, Terrain_ProbeTileAngleAlongX);
#ifndef NON_MATCHING
    asm("mov %0, %1" : "=r"(nearestDist) : "r"(leftDist));
#else
    nearestDist = leftDist;
#endif
    if (leftDist << 24 > centerDist << 24) {
        nearestDist = centerDist;
    }
    pushDist = nearestDist;
    if (boss->surfaceAngle == 0x80) {
        boss->surfaceAngle = 0;
    }
    if (boss->surfaceAngle == 0) {
        boss->surfaceAngle = 0xA0;
    }

    moveSign = 1;
    if (boss->contactSide == 0) {
        boss->rollDirection = 1;
        boss->qDriftY = 0 - boss->qDriftX;
        boss->qVelY = 0 - boss->qVelX;
    } else {
        if (boss->contactSide == 1) {
            boss->rollDirection = -1;
            boss->qDriftY = boss->qDriftX;
            boss->qVelY = boss->qVelX;
        }
    }
    if (boss->lives != 1) {
        boss->qDriftY += 2;
    }
    if (boss->qVelY > 0) {
        boss->rollDirection = -1;
    } else {
        boss->rollDirection = +1;
    }
    boss->qVelX = 0;
    boss->qDriftX = 0;
    boss->contactSide = 3;
    if (moveSign != 0) {
        if (moveSign > 0) {
            boss->qPosX += Q_8_8(pushDist);
        } else {
            boss->qPosX -= Q_8_8(pushDist);
        }
    }
}

// Fake-match
void Boss2_ResolveCeilingContact(Boss2Wheeler *boss, PointS32 *pos)
{
    u8 pushDist;
    s8 pushSign;

    pushDist = Terrain_MeasureTileDistanceAngle(pos->y, pos->x, 0, -8, &boss->surfaceAngle, Terrain_ProbeTileAngleAlongY);
    if (boss->surfaceAngle == 0) {
        boss->surfaceAngle = 160;
    }

    if (boss->contactSide == 2) {
        boss->rollDirection = -1;
        boss->qDriftX = -boss->qDriftY;
        boss->qVelX = -boss->qVelY;
    } else if (boss->contactSide == 3) {
        boss->rollDirection = +1;
        boss->qDriftX = +boss->qDriftY;
        boss->qVelX = +boss->qVelY;
    }

    if (boss->lives != 1) {
        if (boss->rollDirection < 0) {
            boss->qDriftX -= 2;
        } else {
            boss->qDriftX += 2;
        }
    }

    boss->qDriftY = 0;
    boss->qVelY = 0;
    boss->contactSide = 1;
#ifndef NON_MATCHING
    asm("mov %0, #0xFF" : "=r"(pushSign));
#else
    pushSign = -1;
#endif
    if (pushSign != 0) {
        if (pushSign > 0) {
            boss->qPosY += Q_8_8(pushDist);
        } else {
            boss->qPosY -= Q_8_8(pushDist);
        }
    }
}

// TODO: Fake-match
void Boss2_ResolveLeftWallContact(Boss2Wheeler *boss, PointS32 *vec)
{
    s8 pushSign;
    s32 unusedA;
    s32 unusedB;
    s8 *unusedC;
    s8 unusedD;
    u8 prevSide;
    u8 pushDist;

    pushDist = (u8)Terrain_MeasureTileDistanceAngle(vec->x, vec->y, 0, -8, &boss->surfaceAngle, Terrain_ProbeTileAngleAlongX);
    if (boss->surfaceAngle == 0) {
        boss->surfaceAngle = 0x40;
    }
    prevSide = (u8)boss->contactSide;
    if (prevSide == 0) {
        boss->rollDirection = -1;
        boss->qDriftY = +boss->qDriftX;
        boss->qVelY = +boss->qVelX;
    } else if (prevSide == 1) {
        boss->rollDirection = +1;
        boss->qDriftY = -boss->qDriftX;
        boss->qVelY = -boss->qVelX;
    }
    if (boss->lives != 1) {
        boss->qDriftY += 2;
    }
    if (boss->qVelY > 0) {
        boss->rollDirection = 1;
    } else {
        boss->rollDirection = -1;
    }
    boss->qVelX = 0;
    boss->qDriftX = 0;
    boss->contactSide = 2;
#ifndef NON_MATCHING
    asm("mov %0, #0xFF" : "=r"(pushSign));
#else
    pushSign = -1;
#endif
    if (pushSign != 0) {
        if (pushSign > 0) {
            boss->qPosX = boss->qPosX + (s16)(pushDist << 8);
        } else {
            boss->qPosX = boss->qPosX - (s16)(pushDist << 8);
        }
    }
}

// TODO: Fake-match
u8 Boss2_ResolveFloorContact(Boss2Wheeler *boss, PointS32 *pos)
{
    s32 unusedA;
    s32 unusedB;
    s32 unusedC;
    s32 unusedD;
    s32 unusedE;
    s32 unusedF;
    u8 unusedG;
    u8 unusedH;
    u8 stoppedFlag = 0;
    u8 pushDist = (u8)Terrain_MeasureTileDistanceAngle(pos->y, pos->x, 0, 8, &boss->surfaceAngle, Terrain_ProbeTileAngleAlongY);
    s32 pushSign = 1;
#ifndef NON_MATCHING
    register s32 pushSignCopy asm("r0");
#else
    s32 pushSignCopy;
#endif

    if (boss->surfaceAngle == 0x80) {
        boss->surfaceAngle = 0;
    }

    if (boss->contactSide == 2) {
        boss->rollDirection = pushSign;
        boss->qDriftX = +boss->qDriftY;
        boss->qVelX = +boss->qVelY;
    } else if (boss->contactSide == 3) {
        boss->rollDirection = -1;
        boss->qDriftX = -boss->qDriftY;
        boss->qVelX = -boss->qVelY;
    }

    if (boss->lives != 1) {
        if (boss->rollDirection < 0) {
            boss->qDriftX = boss->qDriftX + 2;
        } else {
            boss->qDriftX = boss->qDriftX - 2;
        }
    }

    if (ABS(boss->qDriftX) <= 0) {
        if (boss->lives != 1) {
            if (boss->rollDirection < 0) {
                boss->qDriftX += 2;
            } else {
                boss->qDriftX -= 2;
            }
        }
        stoppedFlag = 1;
    }
    boss->qVelY = 0;
    boss->qDriftY = 0;
    boss->contactSide = 0;
    pushSignCopy = pushSign;
    if (pushSignCopy != 0) {
        if (pushSignCopy > 0) {
            boss->qPosY += Q_8_8(pushDist);
        } else {
            boss->qPosY -= Q_8_8(pushDist);
        }
    }
    return stoppedFlag;
}

void Boss2_SpinBackward(Boss2Wheeler *boss)
{
    s32 speedTier;
    s32 spinShift;

    spinShift = 5;
    speedTier = 0;
    if (boss->hitSpinTimer != 0) {
        spinShift = 7;
        boss->hitSpinTimer--;
    }
    if ((ABS(boss->qVelX) >= 500 && (ABS(boss->qVelX) < 800)) || (ABS(boss->qVelY) >= 500 && (ABS(boss->qVelY) < 800))) {
        speedTier = 2;
    } else if ((ABS(boss->qVelX) >= 800 && (ABS(boss->qVelX) < 1100)) || (ABS(boss->qVelY) >= 800 && (ABS(boss->qVelY) < 1100))) {
        speedTier = 3;
    } else if ((ABS(boss->qVelX) >= 1100) || (ABS(boss->qVelY) >= 1100)) {
        speedTier = 4;
    }

    if (boss->contactSide == 0) {
        if (boss->qVelX > -0x80) {
            boss->qSpinAngle -= (speedTier + 1) << spinShift;
        } else if ((u32)(boss->qVelX + 0xFF) <= 0x7FU) {
            boss->qSpinAngle -= (speedTier + 2) << spinShift;
        } else {
            boss->qSpinAngle -= (speedTier + 3) << spinShift;
        }
    } else if (boss->contactSide == 1) {
        if (boss->qVelX <= 0x7F) {
            boss->qSpinAngle -= (speedTier + 1) << spinShift;
        } else if ((u32)(boss->qVelX - 0x80) <= 0x7FU) {
            boss->qSpinAngle -= (speedTier + 2) << spinShift;
        } else {
            boss->qSpinAngle -= (speedTier + 3) << spinShift;
        }
    } else if (boss->contactSide == 2) {
        if (boss->qVelY > -0x80) {
            boss->qSpinAngle -= (speedTier + 1) << spinShift;
        } else if (boss->qVelY > -0x100 && (boss->qVelX <= -0x80)) {
            boss->qSpinAngle -= (speedTier + 2) << spinShift;
        } else {
            boss->qSpinAngle -= (speedTier + 3) << spinShift;
        }
    } else if (boss->contactSide == 3) {
        if (boss->qVelY < 0x80) {
            boss->qSpinAngle -= (speedTier + 1) << spinShift;
        } else if ((boss->qVelY <= 0xFF) && (boss->qVelX > 0x7F)) {
            boss->qSpinAngle -= (speedTier + 2) << spinShift;
        } else {
            boss->qSpinAngle -= (speedTier + 3) << spinShift;
        }
    }

    if (boss->qSpinAngle > 0x3FF0) {
        boss->qSpinAngle = 0x3FF0;
    }
}

void Boss2_SpinForward(Boss2Wheeler *boss)
{
    s32 speedTier;
    s32 spinShift;

    spinShift = 5;
    speedTier = 0;
    if (boss->hitSpinTimer != 0) {
        spinShift = 7;
        boss->hitSpinTimer--;
    }
    if ((ABS(boss->qVelX) >= 500 && (ABS(boss->qVelX) < 800)) || (ABS(boss->qVelY) >= 500 && (ABS(boss->qVelY) < 800))) {
        speedTier = 2;
    } else if ((ABS(boss->qVelX) >= 800 && (ABS(boss->qVelX) < 1100)) || (ABS(boss->qVelY) >= 800 && (ABS(boss->qVelY) < 1100))) {
        speedTier = 3;
    } else if ((ABS(boss->qVelX) >= 1100) || (ABS(boss->qVelY) >= 1100)) {
        speedTier = 4;
    }

    if (boss->contactSide == 0) {
        if (boss->qVelX < 0x80) {
            boss->qSpinAngle += (speedTier + 1) << spinShift;
        } else if (boss->qVelX >= 0x80 && boss->qVelX < 0x100) {
            boss->qSpinAngle += (speedTier + 2) << spinShift;
        } else {
            boss->qSpinAngle += (speedTier + 3) << spinShift;
        }
    } else if (boss->contactSide == 1) {
        if (boss->qVelX > -0x80) {
            boss->qSpinAngle += (speedTier + 1) << spinShift;
        } else if ((u32)(boss->qVelX + 0xFF) <= 0x7FU) {
            boss->qSpinAngle += (speedTier + 2) << spinShift;
        } else {
            boss->qSpinAngle += (speedTier + 3) << spinShift;
        }
    } else if (boss->contactSide == 2) {
        if (boss->qVelY < 0x80) {
            boss->qSpinAngle += (speedTier + 1) << spinShift;
        } else if (boss->qVelY >= 0x80 && boss->qVelY < 0x100) {
            boss->qSpinAngle += (speedTier + 2) << spinShift;
        } else {
            boss->qSpinAngle += (speedTier + 3) << spinShift;
        }
    } else if (boss->contactSide == 3) {
        if (boss->qVelY > -0x80) {
            boss->qSpinAngle += (speedTier + 1) << spinShift;
        } else if ((u32)(boss->qVelY + 0xFF) <= 0x7FU) {
            boss->qSpinAngle += (speedTier + 2) << spinShift;
        } else {
            boss->qSpinAngle += (speedTier + 3) << spinShift;
        }
    }

    if (boss->qSpinAngle > 0x3FF0U) {
        boss->qSpinAngle = 0;
    }
}

s32 Boss2_CheckPlayerAttack(Boss2Wheeler *boss)
{
    Boss2HitContext hitCtx;
    SpriteInstance *s = (SpriteInstance *)&boss->sprEggman;
    s32 hitResult = 0;
    s32 sx, sy;
    s32 x, y;
    hitCtx.reserved0 = 0;
    hitCtx.reserved8 = 0;
    hitCtx.reserved4 = 0;
    hitCtx.playerIndex = 0;
    boss->sprEggman.hitboxSlots[0].bounds.xMin += 0x11;
    boss->sprEggman.hitboxSlots[0].bounds.yMin += 0x29;
    boss->sprEggman.hitboxSlots[0].bounds.xMax += 0x11;
    boss->sprEggman.hitboxSlots[0].bounds.yMax += 0x29;
    hitCtx.s = s;
    sx = s->x;
    x = gCameraState.x + sx;
    hitCtx.qWorldX = Q(x);
    sy = s->y;
    y = gCameraState.y + sy;
    hitCtx.qWorldY = Q(y);
    hitCtx.offsetX = 0;
    hitCtx.offsetY = 0;
    hitResult = Boss2_ResolvePlayerContacts(&hitCtx);
    boss->sprEggman.hitboxSlots[0].bounds.xMin -= 0x11;
    boss->sprEggman.hitboxSlots[0].bounds.yMin -= 0x29;
    boss->sprEggman.hitboxSlots[0].bounds.xMax -= 0x11;
    boss->sprEggman.hitboxSlots[0].bounds.yMax -= 0x29;
    boss->hitPlayerIndex = hitCtx.playerIndex;
    boss->hitSideX = hitCtx.hitSideX;
    boss->hitSideY = hitCtx.hitSideY;

    return hitResult;
}

void Boss2_TaskReleasePlayers(void)
{
    s32 points[4];
    PlayerActor *p;
#ifndef NON_MATCHING
    // TODO: Fake-match (global-alloc spills &gRunningTask to r8, boss->unk2E to ip, x to r4, and pushes unused r5)
    register s32 r5_unused asm("r5");
    register u16 unk2E asm("ip");
    register TaskNode **r8_cur asm("r8");
    TaskNode **curTaskPtr = &gRunningTask;
    u8 playerIdx;
    Boss2Wheeler *boss = TASK_PAYLOAD(*curTaskPtr);

    asm("" : "=r"(r5_unused));
    unk2E = boss->phaseTimer;
    r8_cur = curTaskPtr;
    {
        register u16 cmpVal asm("r1") = unk2E;
        if (cmpVal == 0) {
            register s32 diff asm("r0") = (I(boss->qPosX) - gCameraState.x);
            register s32 x asm("r4");
            s32 px;
            asm("" : "+r"(diff));
            x = diff;
            x += 10;
            boss->phaseTimer = unk2E + 1;
            px = gCameraState.x + x;
            points[0] = px;
            points[1] = gCameraState.limitBottom - 50;
            points[2] = px;
            points[3] = gCameraState.limitBottom - 27;
            EggmanEscape_Create(points, BossCommon_ReleasePlayers);
        }
    }
    if ((u8)boss->exitWallState == 4) {
        register TaskNode **tPtr asm("r1");
        for (playerIdx = 0; playerIdx < 2; playerIdx++) {
            p = PLAYER_FROM_SLOT_A(playerIdx);
            p->layer = 1;
        }
        tPtr = r8_cur;
        (*tPtr)->entryFn = Boss2_TaskFinish;
    }
    asm("" : : "r"(r5_unused));
#else
    u8 playerIdx;
    Boss2Wheeler *boss = TASK_PAYLOAD(gRunningTask);

    if (boss->phaseTimer == 0) {
        s32 x = (I(boss->qPosX) - gCameraState.x) + 10;
        boss->phaseTimer++;
        points[0] = gCameraState.x + x;
        points[1] = gCameraState.limitBottom - 50;
        points[2] = gCameraState.x + x;
        points[3] = gCameraState.limitBottom - 27;
        EggmanEscape_Create(points, BossCommon_ReleasePlayers);
    }
    if ((u8)boss->exitWallState == 4) {
        for (playerIdx = 0; playerIdx < 2; playerIdx++) {
            p = PLAYER_FROM_SLOT_A(playerIdx);
            p->layer = 1;
        }

        gRunningTask->entryFn = Boss2_TaskFinish;
    }
#endif
}

bool32 Boss2_HandleDamage(Boss2Wheeler *boss)
{
    u8 playerIdx;
    s32 touching;
#ifndef APPLY_ORIGINAL_BUGFIXES
    SpriteInstance *sprEggman;
#else
    // Prevent potential use of uninitted var
    SpriteInstance *sprEggman = (SpriteInstance *)&boss->sprEggman;
#endif
    PlayerDrawBlock *unusedA;
    PlayerDrawBlock *unusedB;
    PlayerDrawBlock *unusedC;
    PlayerDrawBlock *unusedD;
    s32 cornerX;
    s32 cornerY;
    s32 unusedE;
    s32 wasHit;
    u8 savedSurfaceAngle;
    u8 savedProbeAngle;
    PlayerActor *p = NULL;
    s32 knockSpeed = 0x480;
    s32 touchRadius = 0x1C;
    touching = 0;
    wasHit = 0;
    if (boss->remoteHitPending != 0) {
        boss->remoteHitPending = 0;
        wasHit = 1;
    } else {
        SpriteInstance *sprEggmanInner = (SpriteInstance *)&boss->sprEggman;
        u16 eggmanX = sprEggmanInner->x;
        sprEggman = sprEggmanInner;
        if (eggmanX > DISPLAY_WIDTH) {
            goto return_0;
        }
        if (sprEggman->y > DISPLAY_HEIGHT) {
            goto return_0;
        }
        if (sprEggman->y < 0) {
            goto return_0;
        }

        if ((boss->invincibilityTimer == 0) && (boss->lives != 0) && (Boss2_CheckPlayerAttack(boss) == 1)) {
            wasHit = 1;
        }
    }

    if (wasHit) {
        boss->hitSpinTimer = 0x3C;
        savedSurfaceAngle = boss->surfaceAngle;
        savedProbeAngle = (u8)boss->probeAngle;
        Boss2_ResetMotion(boss);
        boss->surfaceAngle = savedSurfaceAngle;
        boss->probeAngle = savedProbeAngle;

        if (boss->contactSide == 0) {
            if (boss->hitSideX > 0) {
                boss->rollDirection = +1;
                boss->qDriftX = +knockSpeed;
            } else {
                boss->rollDirection = -1;
                boss->qDriftX = -knockSpeed;
            }
        } else if (boss->contactSide == 1) {
            if (boss->hitSideX < 0) {
                boss->rollDirection = +1;
                boss->qDriftX = -knockSpeed;
            } else {
                boss->rollDirection = -1;
                boss->qDriftX = +knockSpeed;
            }
        } else if (boss->contactSide == 3) {
            if (boss->hitSideY < 0) {
                boss->rollDirection = +1;
                boss->qDriftY = -knockSpeed;
            } else {
                boss->rollDirection = -1;
                boss->qDriftY = +knockSpeed;
            }
        } else if (boss->contactSide == 2) {
            if (boss->hitSideY < 0) {
                boss->rollDirection = +1;
                boss->qDriftY = -knockSpeed;
            } else {
                boss->rollDirection = -1;
                boss->qDriftY = +knockSpeed;
            }
        }

        m4aSongNumStart(SFX_BOSS2_DAMAGE);
        BossCommon_PlayEggmanHitVoice();
        boss->lives--;
        if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
            if (gStageData.playerIndex == 0) {
                if (boss->lives != 0) {
                    MpSync_QueueBossEvent(3U, boss->lives);
                }
            } else {
                MpSync_QueueBossEvent(4U, boss->lives);
            }
        }
        if (gStageData.difficulty == 0) {
            if ((u8)boss->lives == 4) {
                MusManager_RequestSong(0x33);
            }
        } else if ((u8)boss->lives == 3) {
            MusManager_RequestSong(0x33);
        }
        if ((u8)boss->lives == 1) {
            boss->redirectTimer = 0xFFFF;
        } else {
            boss->redirectTimer = 0x3C;
        }
        boss->sprEggman.animId = kBoss2SpriteAnims[3].animId;
        boss->sprEggman.variant = kBoss2SpriteAnims[3].variant;
        boss->sprEggman.lastVariantId = -1;

        boss->invincibilityTimer = 0x7A;
        BossPalAnim_Create(ANIMATION_PALETTE_BOSS_2_A, 0, 0x7A, 1);
        BossPalAnim_Create(ANIMATION_PALETTE_BOSS_2_B, 0, 0x7A, 0);
    } else {
        if (boss->touchDamageSuppressed == 0) {
            for (playerIdx = 0; playerIdx < SOLO_TEAM_SIZE; playerIdx++) {
                p = PLAYER_FROM_SLOT_A(playerIdx);
                if (EntitiesManager_IsPlayerOutOfLocalPlay(p) == 0) {
                    cornerX = I(p->qWorldX);
                    cornerX += p->bodyDraw->s.hitboxSlots[0].bounds.xMin;
                    cornerY = I(p->qWorldY);
                    cornerY += p->bodyDraw->s.hitboxSlots[0].bounds.yMin;
                    if (((ABS(cornerX - I(boss->qPosX)) < touchRadius)) && ((ABS(cornerY - I(boss->qPosY)) < touchRadius))) {
                        touching = 1;
                    }

                    cornerX = I(p->qWorldX);
                    cornerX += p->bodyDraw->s.hitboxSlots[0].bounds.xMin;
                    cornerY = I(p->qWorldY);
                    cornerY += p->bodyDraw->s.hitboxSlots[0].bounds.yMax;
                    if (((ABS(cornerX - I(boss->qPosX)) < touchRadius)) && ((ABS(cornerY - I(boss->qPosY)) < touchRadius))) {
                        touching = 1;
                    }

                    cornerX = I(p->qWorldX);
                    cornerX += p->bodyDraw->s.hitboxSlots[0].bounds.xMax;
                    cornerY = I(p->qWorldY);
                    cornerY += p->bodyDraw->s.hitboxSlots[0].bounds.yMin;
                    if (((ABS(cornerX - I(boss->qPosX)) < touchRadius)) && ((ABS(cornerY - I(boss->qPosY)) < touchRadius))) {
                        touching = 1;
                    }

                    cornerX = I(p->qWorldX);
                    cornerX += p->bodyDraw->s.hitboxSlots[0].bounds.xMax;
                    cornerY = I(p->qWorldY);
                    cornerY += p->bodyDraw->s.hitboxSlots[0].bounds.yMax;
                    if (((ABS(cornerX - I(boss->qPosX)) < touchRadius)) && ((ABS(cornerY - I(boss->qPosY)) < touchRadius))) {
                        touching = 1;
                    }

                    if (touching != 0) {
                        Player_TakeDamage(p);
                        sprEggman->animId = kBoss2SpriteAnims[2].animId;
                        sprEggman->variant = kBoss2SpriteAnims[2].variant;
                        sprEggman->lastVariantId = -1;
                    }
                    touching = 0;
                }
            }
        }
    }

    if ((u8)boss->lives == 0) {
        if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
            if (gStageData.playerIndex != PLAYER_SLOT_A) {
                gRunningTask->entryFn = Boss2_TaskCoopClientDefeated;
                return FALSE;
            } else {
                MpSync_QueueBossEvent(1, 0);
            }
        }

        Boss2_BeginDefeat(boss);
        return TRUE;
    }

return_0:
    return FALSE;
}

// TODO: Fake-match, using screenX, as command result because of reg-swaps
AnimStepResult Boss2_UpdateEggmanSprite(Boss2Wheeler *boss)
{
    AnimStepResult acmdRes;
    SpriteInstance *s;
    SpriteAffineParams *tf;
    u32 unusedValue;
    s32 screenX, screenY;
    s32 sx, sy;
    s32 x, y;

    if (boss->invincibilityTimer != 0) {
        boss->invincibilityTimer--;
    }

    screenX = I(boss->qPosX) - gCameraState.x;
    screenY = I(boss->qPosY) - gCameraState.y;
    s = (SpriteInstance *)&boss->sprEggman;
    tf = &boss->tf;

    if (boss->touchDamageSuppressed != 0) {
        s->frameFlags |= 0x40000;
    } else {
        s->frameFlags &= ~0x40000;
    }
    s->x = screenX;
    s->y = screenY;
    tf->rotation = (boss->qSpinAngle >> 4);
    tf->x = s->x;
    tf->y = s->y;
    SpriteXform_Apply(s, tf);
    sx = s->x;
    x = gCameraState.x;
    x = Q(x + sx);
    sy = s->y;
    y = gCameraState.y;
    y = Q(y + sy);
    Player_OfferEnemyTarget(x, y);
    screenX = SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    if ((screenX == ANIM_STEP_FINISHED) && (s->variant != kBoss2SpriteAnims[1].variant)) {
        s->animId = kBoss2SpriteAnims[1].animId;
        s->variant = kBoss2SpriteAnims[1].variant;
        s->lastVariantId = -1;
    }

    return screenX;
}

void Boss2Entrance_Create(u8 *out, u8 *vram)
{
    SpriteInstance *s;
    s16 unusedA;
    s16 unusedB;
    s16 unusedC;
    Boss2EntranceWall *entrance;

    entrance = TASK_PAYLOAD(Tasks_Spawn(Boss2Entrance_TaskSlideWall, sizeof(Boss2EntranceWall), 0x2100U, 0U, Boss2Entrance_OnDestroy));
    entrance->data = out;
    entrance->qOffsetX = 0x700;
    entrance->qOffsetY = -0x3200;
    entrance->dx = (gCameraState.maxX - gCameraState.limitLeft);
    s = (SpriteInstance *)&entrance->s;
    s->tiles = VramHeap_Acquire(18);
    s->animId = ANIMATION_BREAKABLE_WALL_2;
    s->variant = 3;
    s->lastVariantId = -1;
    s->x = gCameraState.limitLeft - gCameraState.x;
    s->x += I(entrance->qOffsetX);
    s->y = gCameraState.limitTop + ((gCameraState.limitBottom - gCameraState.limitTop) >> 1);
    s->y = s->y - gCameraState.y;
    s->y += I(entrance->qOffsetY);
    s->oamOrderBits = 0x580;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0x1400;
    s->hitboxSlots[0].index = -1;
    SpriteAnim_Step(s);
}

void Boss2Entrance_TaskSlideWall(void)
{
    SpriteInstance *wallSprite;
    s16 unusedA;
    s16 unusedB;
    s16 unusedC;
    s32 unusedD;
    u8 *unusedE;
    Boss2EntranceWall *entrance = TASK_PAYLOAD(gRunningTask);

    if (*entrance->data == 1) {
        if (entrance->qOffsetY < -Q(25)) {
            entrance->qOffsetY += Q(1);
        } else {
            entrance->qOffsetY = -Q(25);
            *entrance->data = 2;
        }
    }
    wallSprite = (SpriteInstance *)&entrance->s;
    wallSprite->x = gCameraState.limitLeft - gCameraState.x;
    wallSprite->x += I(entrance->qOffsetX);
    wallSprite->y = gCameraState.limitTop + ((gCameraState.limitBottom - gCameraState.limitTop) >> 1);
    wallSprite->y -= gCameraState.y;
    wallSprite->y += I(entrance->qOffsetY);
    SpriteDraw_Emit(wallSprite);

    if (*entrance->data == 3) {
        gRunningTask->entryFn = Boss2Entrance_TaskFollowCamera;
    }
}

void Boss2Entrance_TaskFollowCamera(void)
{
    SpriteInstance *s;
    s16 unusedA;
    s16 unusedB;
    s16 unusedC;
    Boss2EntranceWall *entrance = TASK_PAYLOAD(gRunningTask);

    s = (SpriteInstance *)&entrance->s;
    s->x = gCameraState.limitLeft - gCameraState.x;
    s->x += I(entrance->qOffsetX);
    s->y = gCameraState.limitTop + ((s32)(gCameraState.limitBottom - gCameraState.limitTop) >> 1);
    s->y -= gCameraState.y;
    s->y += ((s32)entrance->qOffsetY >> 8);
    SpriteDraw_Emit(s);

    // TODO: This is an odd compare...
    if (entrance->s.x < (u32)-entrance->dx) {
        Tasks_Kill(gRunningTask);
    }
}

void Boss2Exit_Create(u8 *out, u8 *vram)
{
    SpriteInstance *s;
    s16 unusedA;
    s16 unusedB;
    s16 unusedC;
    Boss2ExitWall *strc = TASK_PAYLOAD(Tasks_Spawn(Boss2Exit_TaskSlideWall, sizeof(Boss2ExitWall), 0x2100U, 0U, Boss2Exit_OnDestroy));

    strc->data = out;
    strc->qOffsetX = -Q(8);
    strc->qOffsetY = -Q(50);
    s = (SpriteInstance *)&strc->s;
    s->tiles = VramHeap_Acquire(18);
    s->animId = ANIMATION_BREAKABLE_WALL_2;
    s->variant = 3;
    s->lastVariantId = -1;
    s->x = gCameraState.limitLeft - gCameraState.x;
    s->x += I(strc->qOffsetX);
    s->y = gCameraState.limitTop + ((s32)(gCameraState.limitBottom - gCameraState.limitTop) >> 1);
    s->y = s->y - gCameraState.y;
    s->y += I(strc->qOffsetY);
    s->oamOrderBits = 0x580;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0x1000;
    s->hitboxSlots[0].index = -1;
    SpriteAnim_Step(s);
}

void Boss2Exit_TaskSlideWall(void)
{
    SpriteInstance *wallSprite;
    s32 camMinY;
    s32 camMaxY;
    s32 unusedA;
    s32 unusedB;
    s32 unusedC;
    s32 unusedD;
    u8 *unusedE;
    Boss2ExitWall *strc = TASK_PAYLOAD(gRunningTask);

    if (*strc->data == 1) {
        if (strc->qOffsetY < -Q(25)) {
            strc->qOffsetY += Q(1);
        } else {
            strc->qOffsetY = -Q(25);
            *strc->data = 2;
        }
    }
    wallSprite = (SpriteInstance *)&strc->s;
    unusedA = gCameraState.maxX - gCameraState.x;
    wallSprite->x = unusedA;
    wallSprite->x = unusedA + ((s32)strc->qOffsetX >> 8);
    camMinY = gCameraState.limitTop;
    camMaxY = gCameraState.limitBottom;
    wallSprite->y = camMinY + ((s32)(camMaxY - camMinY) >> 1);
    wallSprite->y -= gCameraState.y;
    wallSprite->y += I(strc->qOffsetY);
    SpriteDraw_Emit(wallSprite);

    if (*strc->data == 3) {
        gRunningTask->entryFn = Boss2Exit_TaskRise;
    }
}

void Boss2Exit_TaskRise(void)
{
    SpriteInstance *wallSprite;
    s32 camMinY;
    s32 camMaxY;
    s32 wallBaseX;
    s32 unusedA;
    Boss2ExitWall *strc = TASK_PAYLOAD(gRunningTask);

    wallSprite = (SpriteInstance *)&strc->s;
    wallBaseX = gCameraState.maxX - gCameraState.x;
    wallSprite->x = wallBaseX;
    wallSprite->x = wallBaseX + ((s32)strc->qOffsetX >> 8);
    camMinY = gCameraState.limitTop;
    camMaxY = gCameraState.limitBottom;
    wallSprite->y = camMinY + ((s32)(camMaxY - camMinY) >> 1);
    wallSprite->y -= gCameraState.y;
    wallSprite->y += I(strc->qOffsetY);
    SpriteDraw_Emit(wallSprite);
    if (Boss2Exit_RaiseWall(strc) == 1) {
        *strc->data = 4;
        Tasks_Kill(gRunningTask);
    }
}

void Boss2Exit_PushPlayersOut(Boss2ExitWall *strc)
{
    s32 worldY;
    s32 worldX;
    s32 unusedA;
    u32 unusedB;
    u8 unusedC;
    u8 playerIdx;
    SpriteInstance *s = (SpriteInstance *)&strc->s;
    PlayerActor *p = NULL;

    worldX = s->x + gCameraState.x;
    worldY = s->y + gCameraState.y;
    for (playerIdx = 0; playerIdx < 2; playerIdx++) {
        p = PLAYER_FROM_SLOT_A(playerIdx);
        if (EntitiesManager_IsPlayerOutOfLocalPlay(p) || !Player_CollideSolidSprite(s, worldX, worldY, p, 0)) {
            continue;
        }

        while (Player_CollideSolidSprite(s, worldX, worldY, p, 0)) {
            if (I(strc->qOffsetX) == 4) {
                p->qWorldX -= Q(1);
            } else {
                p->qWorldX += Q(1);
            }
        }
    }
}

void Boss2_TaskCoopClientDefeated(void)
{
    PointS32 screenPos;
    PlayerActor *unusedA;
    PlayerActor *unusedB;
    SpriteInstance *bodySprite;
    s32 unusedC;
    Boss2Wheeler *boss = TASK_PAYLOAD(gRunningTask);
    s32 x, y;

    boss->player->moveState |= MOVE_FLAG_IGNORE_INPUT;
    boss->partner->moveState |= MOVE_FLAG_IGNORE_INPUT;
    x = ((s32)boss->qPosX >> 8) - gCameraState.x;
    screenPos.x = x;
    y = ((s32)boss->qPosY >> 8) - gCameraState.y;
    screenPos.y = y;
    boss->qScreenPos.x = x << 8;
    boss->qScreenPos.y = y << 8;
    Boss2_SetBgRotationInline(boss->qSpinAngle >> 4, 0x28, 0x28, screenPos.x, screenPos.y);
    bodySprite = (SpriteInstance *)&boss->sprBody;
    bodySprite->x = 0x28;
    bodySprite->y = 0x28;
    BgAnim_StepSprite(bodySprite);
    BgLayer_QueueSprite(bodySprite);
    Boss2_UpdateEggmanSprite(boss);
}

void Boss2_TaskDefeatedRiseUp(void)
{
    PointS32 screenPos;
    SpriteInstance *sprBody;
    SpriteInstance *s2;
    s32 unusedA;
    s32 riseDone;
    s8 unusedB;
    u8 playerIdx;
    Boss2Wheeler *boss = TASK_PAYLOAD(gRunningTask);

    screenPos.x = ((s32)boss->qPosX >> 8) - gCameraState.x;
    screenPos.y = ((s32)boss->qPosY >> 8) - gCameraState.y;
    boss->qScreenPos.x = (screenPos.x) * 0x100;
    boss->qScreenPos.y = (screenPos.y) * 0x100;
    Boss2_SetBgRotationInline(boss->qSpinAngle >> 4, 0x28, 0x28, screenPos.x, screenPos.y);
    sprBody = &boss->sprBody;
    sprBody->x = 0x28;
    sprBody->y = 0x28;
    BgAnim_StepSprite((SpriteInstance *)sprBody);
    BgLayer_QueueSprite(sprBody);
    Boss2_UpdateEggmanSprite(boss);
    for (playerIdx = 0; playerIdx < 4; playerIdx++) {
        gPlayers[playerIdx].idleLookTimer = DURATION_FRAMES(0, 6);
    }

    riseDone = Boss2_StepRiseOffscreen(boss);
    if (riseDone == 1) {
        s32 x, y;
        boss->qPosX = Q(gCameraState.x + DISPLAY_CENTER_X);
        boss->qDriftY = 0;
        boss->qDriftX = 0;
        boss->qVelX = 0x200;
        boss->qVelY = 0;
#ifndef NON_MATCHING // TODO: Fake-match
        boss->rollDirection = 1;
        asm("mov r3, #0" :: "r"(boss) : "r3");
        boss->bounceCount = 0;
        asm("strb r3, [%0, #0x17]" :: "r"(boss) : "r3");
#else
        boss->rollDirection = 1;
        boss->bounceCount = 0;
        boss->explosionStep = 0;
#endif
        x = (((s32)boss->qPosX >> 8) - gCameraState.x);
        y = (((s32)boss->qPosY >> 8) - gCameraState.y);
        boss->qScreenPos.x = Q(x);
        boss->qScreenPos.y = Q(y);
        boss->explosionStatus = 1;
        s2 = (SpriteInstance *)&boss->sprEggman;
        s2->animId = kBoss2SpriteAnims[4].animId;
        s2->variant = kBoss2SpriteAnims[4].variant;
        s2->lastVariantId = -1;
        gRunningTask->entryFn = Boss2_TaskDefeatedExplode;
    }

    boss->player->moveState |= MOVE_FLAG_IGNORE_INPUT;
    boss->partner->moveState |= MOVE_FLAG_IGNORE_INPUT;
}

void Boss2_TaskDefeatedExplode()
{
    s8 unusedA;
    Boss2Wheeler *boss = TASK_PAYLOAD(gRunningTask);
    u8 playerIdx;

    for (playerIdx = 0; playerIdx < MULTI_ROSTER_SIZE; playerIdx++) {
        gPlayers[playerIdx].idleLookTimer = DURATION_FRAMES(0, 6);
    }

    if (++boss->explosionTimer > 5U) {
        Boss7Plume_Create((SpriteInstance *)&boss->sprBlast, &boss->qScreenPos, &boss->explosionStatus);
        boss->explosionTimer = 0;
        boss->explosionCount = (u8)boss->explosionCount + 1;
    }
    if (boss->explosionCount > 5U) {
        gRunningTask->entryFn = Boss2_TaskDefeatedBounce;
    }
}

void Boss2_TaskDefeatedBounce(void)
{
    PointS32 screenPos;
    PointS32 screenPos2;
    PointS32 probePos;
    SpriteInstance *bodySprite;
    s32 screenY;
    s32 screenY2;
    s32 screenX2;
    s32 sinVal;
    s32 cosVal;
    s32 speedY;
    u16 unusedA;
    u8 unusedB;
    u8 playerIdx;
    Boss2Wheeler *boss = TASK_PAYLOAD(gRunningTask);

    screenPos.x = I(boss->qPosX) - gCameraState.x;
    screenY = I(boss->qPosY) - gCameraState.y;
    screenPos.y = screenY;
    boss->qScreenPos.x = Q(screenPos.x);
    boss->qScreenPos.y = Q(screenY);

    for (playerIdx = 0; playerIdx < 4; playerIdx++) {
        gPlayers[playerIdx].idleLookTimer = DURATION_FRAMES(0, 6);
    }

    screenX2 = ((s32)boss->qPosX >> 8) - gCameraState.x;
    screenPos2.x = screenX2;
    screenY2 = ((s32)boss->qPosY >> 8) - gCameraState.y;
    screenPos2.y = screenY2;
    boss->qScreenPos.x = screenX2 * 0x100;
    boss->qScreenPos.y = screenY2 * 0x100;
    Boss2_SetBgRotationInline(boss->qSpinAngle >> 4, 0x28, 0x28, screenPos2.x, screenPos2.y);
    bodySprite = &boss->sprBody;
    bodySprite->x = 0x28;
    bodySprite->y = 0x28;
    BgAnim_StepSprite(bodySprite);
    BgLayer_QueueSprite(bodySprite);
    Boss2_UpdateEggmanSprite(boss);
    boss->qSpinAngle -= 0xE0;
    if (boss->qSpinAngle > 0x3FF0) {
        boss->qSpinAngle = 0x3FF0;
    }
    Boss2_StepExplosionSequence(boss);

    if (screenPos.y > 10) {
        Boss2_BounceOffScreenEdges(boss);
    }
    if (Boss2_StepBounceFall(boss) == 1) {
        speedY = boss->qVelY;
        if (speedY != 0) {
            gRunningTask->entryFn = Boss2_TaskDefeatedFall;
        } else {
            sinVal = -SIN_AS_Q8(boss->probeAngle * 4);
            cosVal = +COS_AS_Q8(boss->probeAngle * 4);
            probePos.x = boss->qPosX + (sinVal << 5) + (sinVal * 4) + (sinVal * 2);
            probePos.y = boss->qPosY + (cosVal << 5) + (cosVal * 4) + (cosVal * 2);
            probePos.x = probePos.x >> 8;
            probePos.y = probePos.y >> 8;
            boss->qPosY += (s16)(Terrain_MeasureTileDistanceAngle(probePos.y, probePos.x, 0, 8, NULL, Terrain_ProbeTileAngleAlongY) << 8);
            boss->bounceCount = (s16)speedY;
            gRunningTask->entryFn = Boss2_TaskDefeatedLand;
        }
    }
}

void Boss2_TaskDefeatedFall(void)
{
    Boss2Wheeler *boss = TASK_PAYLOAD(gRunningTask);
    u8 i;

    for (i = 0; i < 4; i++) {
        gPlayers[i].idleLookTimer = DURATION_FRAMES(0, 6);
    }

    Boss2_UpdateBodyBgInline(boss);
    Boss2_UpdateEggmanSprite(boss);
    boss->qSpinAngle -= 0xE0;
    if (boss->qSpinAngle > 0x3FF0U) {
        boss->qSpinAngle = 0x3FF0;
    }
    Boss2_StepExplosionSequence(boss);
    if (Boss2_StepFall(boss) == 1) {
        gRunningTask->entryFn = Boss2_TaskDefeatedBounce;
    }
}

void Boss2_BounceOffScreenEdges(Boss2Wheeler *boss)
{
    u8 edgeDist = 0;
    u8 *n2 = NULL;
    PointS32 probePos = { 0, 0 };
    s32 probeY;
    s32 sinVal;
    s32 cosVal;
    s32 x;

    sinVal = -SIN_AS_Q8(boss->probeAngle * 4);
    cosVal = +COS_AS_Q8(boss->probeAngle * 4);
    probePos.x = boss->qPosX + (sinVal << 5) + (sinVal * 4) + (sinVal * 2);
    probePos.y = boss->qPosY + (cosVal << 5) + (cosVal * 4) + (cosVal * 2);
    probePos.x >>= 8;
    probeY = probePos.y >> 8;
    edgeDist = (u8)Terrain_MeasureTileDistanceAngle(probePos.x, probeY, edgeDist, -8, NULL, Terrain_ProbeTileAngleAlongX);
    Terrain_MeasureTileDistanceAngle(probePos.x, probeY, 0, 8, n2, Terrain_ProbeTileAngleAlongX);
    x = boss->qPosX >> 8;
    if ((s32)(x - 30) < (s32)gCameraState.x) {
        boss->qVelX = +ABS(boss->qVelX);
        boss->qPosX += Q((s8)edgeDist);
        ScreenShake_Start(0x800U, 0x20U, 0U, -1U, 0x51);
    } else if ((s32)(x + 0x1E) > (s32)(gCameraState.x + 0xF0)) {
        boss->qVelX = -ABS(boss->qVelX);
        boss->qPosX += Q((s8)edgeDist);
        ScreenShake_Start(0x800U, 0x20U, 0U, -1U, 0x51);
    }

    boss->qVelX += boss->qDriftX;
    boss->qPosX += boss->qVelX;
}

u32 Boss2_StepBounceFall(Boss2Wheeler *boss)
{
#ifndef NON_MATCHING
    // TODO: Fake-match (global-alloc register pinning matching Boss2_StepFall idiom)
    register u32 fallDist asm("r6") = 0;
    register s32 qY asm("r4") = boss->qPosY;
    register s32 worldY asm("r3");
    register s32 scratch asm("r0");
    register struct CameraState *cam asm("r5");
    s32 penetration;
    asm("mov %0, %1" : "=r"(worldY) : "r"(qY));
    worldY >>= 8;
    scratch = qY >> 8;
    cam = &gCameraState;
    scratch -= cam->y;
    if (scratch > 0x14) {
        register s32 scratch2 asm("r1");
        scratch = cam->limitBottom;
        scratch2 = worldY;
        scratch2 += 0x30;
        fallDist = (u8)(scratch - scratch2);
    }
    scratch = fallDist << 24;
    asm("" : : "r"(fallDist));
    penetration = scratch >> 24;
    if (penetration < -1) {
        s32 val;
        scratch = qY + (penetration << 8);
        boss->qPosY = scratch;
        boss->rollDirection = 1;
        val = kBoss2BounceSpeeds[boss->bounceCount];
        boss->qVelY = (val << 8) - (val << 9);
        boss->qDriftY = 0;
        if (boss->bounceCount < 4) {
            boss->bounceCount++;
        }
        ScreenShake_Start(0x800U, 0x20U, 0U, -1U, 0x91);
        return 1U;
    }
#else
    s8 penetration;
    u8 fallDist = 0;

    if ((s32)(I(boss->qPosY) - gCameraState.y) > 0x14) {
        fallDist = gCameraState.limitBottom - ((boss->qPosY >> 8) + 0x30);
    }
    penetration = (s8)fallDist;
    if ((s32)penetration < -1) {
        s32 val;
        boss->qPosY += Q(penetration);
        boss->rollDirection = 1;
        val = kBoss2BounceSpeeds[boss->bounceCount];
        boss->qVelY = (val << 8) - (val << 9);
        boss->qDriftY = 0;
        if (boss->bounceCount < 4) {
            boss->bounceCount++;
        }
        ScreenShake_Start(0x800U, 0x20U, 0U, -1U, 0x91);
        return 1U;
    }
#endif
    boss->qDriftY += ((s8)(u8)boss->rollDirection * 4);
    boss->qVelY += boss->qDriftY;
    if (boss->qVelY > 0x600) {
        boss->qVelY = 0x600;
    }
    boss->qPosY += boss->qVelY;
    return 0U;
}

void Boss2_TaskDefeatedLand(void)
{
    PointS32 screenPos;
    SpriteInstance *bodySprite;
    s32 unusedA;
    s32 unusedB;
    u8 unusedC;
    u8 playerIdx;
    Boss2Wheeler *boss = TASK_PAYLOAD(gRunningTask);
    s32 x, y;

    x = (((s32)boss->qPosX >> 8) - gCameraState.x);
    y = (((s32)boss->qPosY >> 8) - gCameraState.y);
    boss->qScreenPos.x = Q(x);
    boss->qScreenPos.y = Q(y);

    for (playerIdx = 0; playerIdx < 4; playerIdx++) {
        gPlayers[playerIdx].idleLookTimer = DURATION_FRAMES(0, 6);
    }

    screenPos.x = ((s32)boss->qPosX >> 8) - gCameraState.x;
    screenPos.y = ((s32)boss->qPosY >> 8) - gCameraState.y;
    boss->qScreenPos.x = screenPos.x * 0x100;
    boss->qScreenPos.y = screenPos.y * 0x100;
    Boss2_SetBgRotationInline(boss->qSpinAngle >> 4, 0x28, 0x28, screenPos.x, screenPos.y);
    bodySprite = &boss->sprBody;
    bodySprite->x = 0x28;
    bodySprite->y = 0x28;
    BgAnim_StepSprite((SpriteInstance *)bodySprite);
    BgLayer_QueueSprite((SpriteInstance *)bodySprite);
    boss->explosionStatus = 0;

    if (boss->explosionStep == 0) {
        boss->bounceCount = 0;
        boss->explosionTimer = 0;
        ScreenShake_Start(0x800U, 0x20U, 0U, -1U, 0x51);
        Boss7Radial_Create((SpriteInstance *)&boss->sprBlast, &boss->qScreenPos, &boss->explosionStatus);
        gDisplayControl &= 0xFBFF;
        gRunningTask->entryFn = Boss2_TaskFinalExplosion;
    }
}

void Boss2_TaskFinalExplosion(void)
{
    s8 unusedA;
    u16 unusedB;
    u8 playerIdx;
    Boss2Wheeler *boss = TASK_PAYLOAD(gRunningTask);
    s32 x, y;

    x = (((s32)boss->qPosX >> 8) - gCameraState.x);
    y = (((s32)boss->qPosY >> 8) - gCameraState.y);
    boss->qScreenPos.x = Q(x);
    boss->qScreenPos.y = Q(y);
    playerIdx = 0;
    do {
        gPlayers[playerIdx].idleLookTimer = DURATION_FRAMES(0, 6);
        playerIdx += 1;
    } while ((u32)playerIdx <= 3U);
    if (++boss->explosionTimer > 5U) {
        if (boss->bounceCount <= 1U) {
            boss->bounceCount++;
            Boss7Radial_Create((SpriteInstance *)&boss->sprBlast, &boss->qScreenPos, &boss->explosionStatus);
            boss->explosionTimer = 0;
        }
    }
    if ((u32)(u8)boss->explosionStatus <= 1U) {
        SpriteAnim_Step(&boss->sprBlast);
        return;
    }
    m4aSongNumStart(SFX_BOSS_EXPLOSION);
    gRunningTask->entryFn = Boss2_TaskDefeatedEnd;
}

void Boss2_TaskDefeatedEnd(void)
{
    Boss2Wheeler *boss = TASK_PAYLOAD(gRunningTask);
    u8 playerIdx;

    playerIdx = 0;
    do {
        gPlayers[playerIdx].idleLookTimer = DURATION_FRAMES(0, 6);
        playerIdx += 1;
    } while ((u32)playerIdx <= 3U);
    boss->phaseTimer = 0;
    boss->entranceWallState = 3;
    boss->exitWallState = 3;
    gRunningTask->entryFn = Boss2_TaskReleasePlayers;
}

void Boss2_StepExplosionSequence(Boss2Wheeler *boss)
{
    s32 x = (I(boss->qPosX) - gCameraState.x);
    s32 y = (I(boss->qPosY) - gCameraState.y);

    boss->qScreenPos.x = Q(x);
    boss->qScreenPos.y = Q(y);

    if (++boss->phaseTimer > kBoss2ExplosionDelays[boss->explosionStep]) {
        boss->phaseTimer = 0;
        if (++boss->explosionStep < 4) {
            Boss7Wreck_Create(&boss->qScreenPos, (s8 *)&boss->explosionStep);
            return;
        }
        boss->explosionStep = 3;
    }
}

void Boss2_BeginDefeat(Boss2Wheeler *boss)
{
    PlayerActor *p;
    u32 unusedA;
    u8 playerIdx;
    SpriteInstance *s;

    p = NULL;
    boss->phaseTimer = 0x12C;
    for (playerIdx = 0; playerIdx < SOLO_TEAM_SIZE; playerIdx++) {
        p = PLAYER_FROM_SLOT_B(playerIdx);
        if (!(p->moveState & MOVE_FLAG_DEAD)) {
            Player_EnterIdle(p);
            p->moveState |= MOVE_FLAG_IGNORE_INPUT;
        }
    }

    s = (SpriteInstance *)&boss->sprEggman;
    s->animId = (u16)kBoss2SpriteAnims[4].animId;
    s->variant = (u8)kBoss2SpriteAnims[4].variant;
    s->lastVariantId = -1;
}

s32 Boss2_ResolvePlayerContacts(Boss2HitContext *inArg0)
{
#ifndef NON_MATCHING
    // TODO: Fake-match (global-alloc puts arg0 in r7 instead of r5)
    register Boss2HitContext *ctx asm("r5") = inArg0;
#else
    Boss2HitContext *ctx = inArg0;
#endif
    SpriteInstance *hitSprite;
    u8 playerIdx;
    PlayerActor *p = NULL;
    s32 wasHit = 0;
    s32 x = I(ctx->qWorldX);
    s32 y = I(ctx->qWorldY);
    x += Q(ctx->offsetX);
    y += Q(ctx->offsetY);
    hitSprite = ctx->s;
    Player_OfferEnemyTarget(x << 8, y << 8);

    for (playerIdx = 0; playerIdx < 2; playerIdx++) {
        p = PLAYER_FROM_SLOT_A(playerIdx);
        if (!(p->moveState & MOVE_FLAG_TAG_SUMMONED)) {
            if (((p->identityBits.character) == CHARACTER_CREAM) && (Badnik_IsHitByCheese(hitSprite) == 1)) {
                wasHit = 1;
            }
            if (!EntitiesManager_IsPlayerOutOfLocalPlay(p)) {
                if (Player_HitboxOverlapsSprite(hitSprite, x, y, 1, p, 0) != 0) {
                    if (p->starPowerFrames == 0) {
                        Player_HurtOnSpriteHitbox(hitSprite, x, y, 0, p);
                        Player_HurtOnSpriteHitbox(hitSprite, x, y, 1, p);
                    }
                } else {
                    if (Player_HitboxOverlapsSprite(hitSprite, x, y, 0, p, 1)) {
                        if (I(p->qWorldX) < x) {
                            ctx->hitSideX = +1;
                        } else {
                            ctx->hitSideX = -1;
                        }
                        if (I(p->qWorldY) < y) {
                            ctx->hitSideY = +1;
                        } else {
                            ctx->hitSideY = -1;
                        }

                        Boss2_BouncePlayerOff(p);
                        ctx->playerIndex = (playerIdx == 0) ? gStageData.playerIndex : p->identityBits.partnerIndex;

                        wasHit = 1;
                    } else if (Player_HitboxOverlapsSprite(hitSprite, x, y, 0, p, 0) != 0) {
                        if (p->starPowerFrames == 0) {
                            Player_HurtOnSpriteHitbox(hitSprite, x, y, 0, p);
                            Player_HurtOnSpriteHitbox(hitSprite, x, y, 1, p);
                        } else {
                            if (I(p->qWorldX) < x) {
                                ctx->hitSideX = +1;
                            } else {
                                ctx->hitSideX = -1;
                            }
                            if (I(p->qWorldY) < y) {
                                ctx->hitSideY = +1;
                            } else {
                                ctx->hitSideY = -1;
                            }
                            Boss2_BouncePlayerOff(p);
                            if (playerIdx == 0) {
                                ctx->playerIndex = gStageData.playerIndex;
                            } else {
                                ctx->playerIndex = p->identityBits.partnerIndex;
                            }
                            wasHit = 1;
                        }
                    } else if ((Player_HitboxOverlapsSprite(hitSprite, x, y, 1, p, 1) != 0) && (p->starPowerFrames == 0)) {
                        Player_HurtOnSpriteHitbox(hitSprite, x, y, 0, p);
                        Player_HurtOnSpriteHitbox(hitSprite, x, y, 1, p);
                    }
                }
            }
        }
    }
    return wasHit;
}

void Boss2_BouncePlayerOff(PlayerActor *p)
{
    Boss2Wheeler *boss = TASK_PAYLOAD(gRunningTask);

    if (p->moveState & MOVE_FLAG_IN_AIR) {
        s32 dx = I(p->qWorldX) - I(boss->qPosX);
        s32 dy = I(p->qWorldY) - I(boss->qPosY);
        s16 angle = Sprite_CalcVectorAngle(dy, dx);
        if (COS(angle) < 0) {
            if (p->qSpeedGround >= 0) {
                p->qSpeedGround = -(p->qSpeedGround >> 1);
            }
            if (p->qSpeedAirX >= 0) {
                p->qSpeedAirX = -(p->qSpeedAirX >> 1);
            }
        } else {
            if (p->qSpeedGround < 0) {
                p->qSpeedGround = -(p->qSpeedGround >> 1);
            }
            if (p->qSpeedAirX < 0) {
                p->qSpeedAirX = -(p->qSpeedAirX >> 1);
            }
        }

        if (ABS(p->qSpeedGround) > 0x300) {
            if (p->qSpeedGround >= 0) {
                p->qSpeedGround = +0x300;
            } else {
                p->qSpeedGround = -0x300;
            }
        }

        if (ABS(p->qSpeedAirX) > 0x300) {
            if ((s32)p->qSpeedAirX >= 0) {
                p->qSpeedAirX = +0x300;
            } else {
                p->qSpeedAirX = -0x300;
            }
        }
        if (SIN(angle) < 0) {
            p->qSpeedAirY = -0x300;
        } else {
            p->qSpeedAirY = +0x200;
        }
        Player_EnterSpinFall(p);
    }
}

// TODO: Fake-match
void Boss2_ApplySyncPacket(u8 *packet, s16 unused)
{
    Boss2Wheeler *boss = TASK_PAYLOAD(gStageData.bossTask);
#ifndef NON_MATCHING
    register s32 rawEvent asm("r2") = packet[2];
#else
    s32 rawEvent = packet[2];
#endif
    s32 eventType;
    u16 someLivesVal;
    eventType = 0x7F;
    eventType &= rawEvent;
    someLivesVal = (packet[3] | (packet[4] << 8));

    switch (eventType) {
        case 1: {
            boss->spawnEntity.params.signedParams[4] = -1;
            boss->lives = 0U;
            Boss2_BeginDefeat(boss);
            gStageData.bossTask->entryFn = Boss2_TaskDefeatedRiseUp;
        } break;

        case 3:
        case 4: {
            eventType = boss->lives;
            if (eventType != (u8)someLivesVal) {
                boss->remoteHitPending = 1;
            }
        } break;
    }
}

void Boss2_TaskAwaitRegroup(void)
{
    Boss2Wheeler *boss = TASK_PAYLOAD(gRunningTask);

    if (*boss->bossPhase == 3) {
        Tasks_Kill(gRunningTask);
        return;
    } else if (BossCommon_BeginCoopRegroup()) {
        gRunningTask->entryFn = Boss2_TaskWaitPhaseStart;
    } else {
        gRunningTask->entryFn = Boss2_TaskAwaitArenaEntry;
    }
}

void Boss2_TaskWaitPhaseStart(void)
{
    Boss2Wheeler *boss = TASK_PAYLOAD(gRunningTask);

    if (*boss->bossPhase == 3) {
        Tasks_Kill(gRunningTask);
        return;
    } else if (*boss->bossPhase == 2) {
        if (BossCommon_PollCoopRegroup() != 0) {
            gRunningTask->entryFn = Boss2_TaskAwaitArenaEntry;
        }
    }
}

void Boss2_TaskFinish(void)
{
    Boss2Wheeler *boss = TASK_PAYLOAD(gRunningTask);

    VramHeap_Release(boss->sprEggman.tiles);
    *boss->bossPhase = 0;
}

void Boss2_OnDestroy(TaskNode *t) { }

void Boss2_UpdateSpin(Boss2Wheeler *boss)
{
    if (boss->contactSide == 1) {
        if (boss->qVelX > 0) {
            Boss2_SpinBackward(boss);
        } else {
            Boss2_SpinForward(boss);
        }
    } else if (boss->contactSide == 0) {
        if (boss->qVelX > 0) {
            Boss2_SpinForward(boss);
        } else {
            Boss2_SpinBackward(boss);
        }
    } else if (boss->contactSide == 2) {
        if (boss->qVelY > 0) {
            Boss2_SpinForward(boss);
        } else {
            Boss2_SpinBackward(boss);
        }
    } else if (boss->contactSide == 3) {
        if (boss->qVelY > 0) {
            Boss2_SpinBackward(boss);
        } else {
            Boss2_SpinForward(boss);
        }
    }
}

bool32 Boss2_CheckDefeatOrDespawn(Boss2Wheeler *boss)
{
    BadnikHitContext hitCtx;
    hitCtx.defeated = Boss2_CheckPlayerAttack(boss);
    hitCtx.spr = (SpriteInstance *)&boss->sprEggman;
    hitCtx.posX = boss->qScreenPos.x;
    hitCtx.posY = boss->qScreenPos.y;
    hitCtx.regionX = 0;
    hitCtx.regionY = 0;
    hitCtx.mapEntity = 0;
    hitCtx.mapEntityX = 0;
    return Badnik_CheckDefeatOrDespawn(&hitCtx);
}

// Fake-match
bool32 Boss2_StepFall(Boss2Wheeler *boss)
{
    s8 fallDist = 0;
#ifndef NON_MATCHING
    register s32 scratch asm("r1");
    register s32 worldY asm("r3");
    register struct CameraState *cam asm("r5");
    scratch = boss->qPosY;
    asm("mov %0, %1" : "=r"(worldY) : "r"(scratch));
#else
    s32 scratch;
    s32 worldY;
    struct CameraState *cam;
    scratch = boss->qPosY;
    worldY = scratch;
    ;
#endif
    worldY >>= 8;
    scratch >>= 8;
    cam = &gCameraState;

    scratch -= cam->y;

    if (scratch > 10) {
        s32 camMaxY = cam->limitBottom;
        scratch = worldY;
        scratch += 0x30;
        fallDist = camMaxY - scratch;
    }
    if (worldY > 0xA) {
        Boss2_BounceOffScreenEdges(boss);
    }
    if (fallDist < 0) {
        return TRUE;
    } else {
        boss->qDriftY += ((s8)(u8)boss->rollDirection * 4);
        boss->qVelY += boss->qDriftY;
        boss->qPosY += boss->qVelY;
        return 0U;
    }
}

bool32 Boss2_StepRiseOffscreen(Boss2Wheeler *inBoss)
{
#ifndef NON_MATCHING
    // TODO: Fake-match (global-alloc register order r4/r1/r3/r0/r5 skipping r2)
    register Boss2Wheeler *boss asm("r4") = inBoss;
    register s32 limitY asm("r0");
    register s32 camY asm("r1");
    register s32 y asm("r3");

    limitY = I(boss->qPosY);
    camY = gCameraState.y;
    y = limitY - camY;
    y <<= 8;
    limitY = -Q(120);
    if ((y <= limitY) || (y += ({ register s32 step asm("r5") = -Q(4); asm("" : "+r"(step)); step; }), (y < limitY))) {
        y = limitY;
        asm("" : "+r"(y));
        limitY = Q(camY) + y;
        boss->qPosY = limitY;
        return 1U;
    }
    limitY = Q(camY) + y;
    boss->qPosY = limitY;
    return 0U;
#else
    Boss2Wheeler *boss = inBoss;
    s32 y = (((s32)boss->qPosY >> 8) - gCameraState.y);

    y <<= 8;
    if ((y <= -Q(120)) || (y = y - Q(4), (y < -Q(120)))) {
        y = -Q(120);
        boss->qPosY = Q(gCameraState.y) + y;
        return 1U;
    }
    boss->qPosY = Q(gCameraState.y) + y;
    return 0U;
#endif
}

void Boss2_PickRandomDirection(Boss2Wheeler *boss)
{
    if (((u32)LCG_NEXT_U32() >> 8) & 1) {
        boss->rollDirection = +1;
        if ((u8)boss->lives == 1) {
            boss->qDriftX = -0x700;
        } else {
            boss->qDriftX = -0x100;
        }
    } else {
        boss->rollDirection = -1;
        if (boss->lives == 1) {
            boss->qDriftX = -0x700;
        } else {
            boss->qDriftX = -0x100;
        }
    }
}

void Boss2_UpdateBodyBg(Boss2Wheeler *boss)
{
    SpriteInstance *s;
    PointS32 pos;
    u16 angle;

    pos.x = I(boss->qPosX) - gCameraState.x;
    pos.y = I(boss->qPosY) - gCameraState.y;
    boss->qScreenPos.x = pos.x * 0x100;
    boss->qScreenPos.y = pos.y * 0x100;
    angle = boss->qSpinAngle >> 4;
    BgLayer_ComputeAffineReg(angle, 0x100, 0x100, 0x28, 0x28, pos.x, pos.y, gBgAffineParams);
    s = (SpriteInstance *)&boss->sprBody;
    s->x = 40;
    s->y = 40;
    BgAnim_StepSprite(s);
    BgLayer_QueueSprite(s);
}

void Boss2_RefreshBodyBg(Boss2Wheeler *boss)
{
    PointS32 pos;
    SpriteInstance *s;
    u16 angle;

    pos.x = I(boss->qPosX) - gCameraState.x;
    pos.y = I(boss->qPosY) - gCameraState.y;
    boss->qScreenPos.x = pos.x * 0x100;
    boss->qScreenPos.y = pos.y * 0x100;
    angle = boss->qSpinAngle >> 4;
    BgLayer_ComputeAffineReg(angle, 0x100, 0x100, 0x28, 0x28, pos.x, pos.y, gBgAffineParams);
    s = &boss->sprBody;
    s->x = 0x28;
    s->y = 0x28;
    BgAnim_StepSprite(s);
    BgLayer_QueueSprite(s);
}

void Boss2Entrance_OnDestroy(TaskNode *t)
{
    Boss2EntranceWall *strc = TASK_PAYLOAD(t);
    VramHeap_Release(strc->s.tiles);
}

void Boss2Exit_OnDestroy(TaskNode *t)
{
    Boss2ExitWall *strc = TASK_PAYLOAD(t);
    VramHeap_Release(strc->s.tiles);
}

bool32 Boss2Exit_RaiseWall(Boss2ExitWall *exitWall)
{
    if (exitWall->qOffsetY > -Q(70)) {
        exitWall->qOffsetY -= Q(1);
        return 0;
    } else {
        return 1;
    }
}
