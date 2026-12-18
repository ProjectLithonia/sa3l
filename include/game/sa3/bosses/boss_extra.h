#ifndef INC_GAME_SA3_BOSSES_BOSS_EXTRA_H
#define INC_GAME_SA3_BOSSES_BOSS_EXTRA_H

#include "game/shared/stage/player.h" // PlayerActor

typedef enum {
    EXTRABOSS_ROLE_SONIC,
    EXTRABOSS_ROLE_EGGMAN,

    EXTRABOSS_ROLE_TOTAL
} BossExtraRole;

typedef struct {
    /* 0x00 */ s32 qWorldX;
    /* 0x04 */ s32 qWorldY;
    /* 0x08 */ s32 extendSpeed;
    /* 0x0C */ s32 pad0C;
    /* 0x10 */ s16 timer;
    /* 0x14 */ u16 state;
    /* 0x14 */ u16 angle;
    /* 0x16 */ u8 reachDir;
} BossExtraClawState; /* 0x18 */

typedef struct {
    /* 0x00 */ s32 qWorldX;
    /* 0x04 */ s32 qWorldY;
    /* 0x08 */ u8 pad08[0x8];
    /* 0x10 */ s16 isVisible;
} BossExtraArmNode; /* 0x14 */

typedef struct {
    /* 0x000 */ u8 lives;
    /* 0x001 */ u8 actionState[3];
    /* 0x004 */ s16 timer;
    /* 0x008 */ s16 ringTickFrames;
    /* 0x008 */ u16 step;
    /* 0x00A */ u8 attackCursor;
    /* 0x00B */ u8 pad0B;
    /* 0x00C */ u8 armLayoutApplied;
    /* 0x00D */ u8 armLayout;
    /* 0x00E */ u8 breakIndex;
    /* 0x00F */ u8 sparkVisible;
    /* 0x010 */ s16 hitTimer;
    /* 0x012 */ u16 hitPhase;
    /* 0x014 */ s16 damageCooldown;
    /* 0x016 */ u8 pad16;
    /* 0x017 */ u8 wrapSmoothTimer;
    /* 0x018 */ s32 camOffsetX;
    /* 0x01C */ u8 *tilePoolMissileFlipped;
    /* 0x020 */ u8 *tilePoolMissile;
    /* 0x024 */ u8 *tilePoolBlast;
    /* 0x028 */ PlayerActor *duoPlayers[EXTRABOSS_ROLE_TOTAL]; // 0 : Sonic, 1 : Eggman
    /* 0x030 */ TaskNode *escapeSceneTask; // -> (EggmanEscapeScene *)
    /* 0x060 */ u32 beamHitFlags;
    /* 0x030 */ u8 pad38[0x4];
    /* 0x030 */ HitRect8 beamHitRect;
    /* 0x030 */ u8 pad40[0x8];
    /* 0x048 */ s32 beamHitCenterX;
    /* 0x04C */ s32 beamHitCenterY;
    /* 0x050 */ u8 pad50[0x8];
    /* 0x050 */ u8 reserved58[0x2];
    /* 0x060 */ u16 weakPointFrames;
    /* 0x030 */ u8 pad5C[0x2];
    /* 0x060 */ u8 pad5E;
    /* 0x060 */ u8 deathStage;
    /* 0x060 */ u8 pad60[0x8];
    /* 0x060 */ u8 reserved68[0x4];
    /* 0x06C */ u8 *tilePoolSpare; // TODO: Is this memory unused? (If so, don't alloc/free, or repurpose it)
    /* 0x072 */ u8 partnerCanAttack;
    /* 0x072 */ u8 pad71;
    /* 0x072 */ s16 reserved72;
    /* 0x074 */ SpriteInstance sprEggmanSide;
    /* 0x09C */ s32 qWorldX;
    /* 0x09C */ s32 qWorldY;
    /* 0x0A4 */ s32 qMoveVelX;
    /* 0x0A8 */ s32 qMoveVelY;
    /* 0x0AC */ u8 padAC[0x4];
    /* 0x0B0 */ s32 qOffsetX;
    /* 0x0B4 */ s32 qOffsetY;
    /* 0x0B8 */ u16 rotation;
    /* 0x0BA */ u8 reservedBA;
    /* 0x0BB */ u8 armNodesActive;
    /* 0x0B4 */ u8 armNodeReach[7];
    /* 0x0C3 */ u8 padC3;
    /* 0x0C4 */ u8 clawReach[7];
    /* 0x0CC */ u16 aimAngle;
    /* 0x0CE */ u16 beamAngle;
    /* 0x0D0 */ s32 armLength[3];
    /* 0x0DC */ u8 padDC[0x4];
    /* 0x0E0 */ u16 orbitAngle;
    /* 0x0B2 */ u8 attackSide;
    /* 0x0B3 */ u8 activeClaw;
    /* 0x0E4 */ s32 armCurl[2];
    /* 0x0BC */ u8 padEC;
    /* 0x0BD */ u8 motionMode;
    /* 0x0BE */ u8 motionDone;
    /* 0x0BF */ u8 bodyAnimState;
    /* 0x0F0 */ u16 bodyAnimTimer;
    /* 0x0F2 */ u16 attackRandomBits;
    /* 0x0F4 */ s32 qAnchorX;
    /* 0x0F8 */ s32 qAnchorY;
    /* 0x0F8 */ s32 orbitRadius;
    /* 0x100 */ s32 qSpinAngle;
    /* 0x104 */ s32 qSpinProgress;
    /* 0x108 */ u8 displayMode;
    /* 0x10C */ BossExtraClawState clawStates[4];
    /* 0x16C */ BossExtraArmNode armNodes[4][6];
    /* 0x34C */ u8 pad34C[0x40];
    /* 0x38C */ SpriteInstance sprCore;
    /* 0x3B4 */ SpriteInstance sprClaws[4];
    /* 0x454 */ SpriteInstance sprArmLinks[4][6];
    /* 0x814 */ SpriteInstance sprSparkFx;
    /* 0x83C */ SpriteAffineParams tfCore;
    /* 0x848 */ SpriteAffineParams tfClaws[4];
} BossExtraFight; /* 0x878 */

typedef struct {
    /* 0x00 */ s32 qWorldX;
    /* 0x04 */ s32 qWorldY;
    /* 0x08 */ s32 qTargetY;
    /* 0x0C */ s32 qVelY;
    /* 0x10 */ u16 timer;
    /* 0x12 */ u16 state;
    /* 0x14 */ u16 rotation;
    /* 0x16 */ u8 clawIndex;
    /* 0x17 */ u8 pad17;
    /* 0x18 */ SpriteInstance sprWarhead;
    /* 0x40 */ SpriteAffineParams tfWarhead;
    /* 0x4C */ BossExtraFight *boss;
} BossExtraMissile;

typedef struct {
    /* 0x00 */ s32 qWorldX;
    /* 0x04 */ s32 qWorldY;
    /* 0x04 */ s16 qVelX;
    /* 0x04 */ s16 qVelY;
    /* 0x04 */ s16 qAccelY;
    /* 0x04 */ u8 framesLeft;
    /* 0x10 */ SpriteInstance s;
} BossExtraBlast; /* 0x38 */

// TODO: This probably can be used globally, there are other places with a struct like this.
typedef struct {
    AnimIndex animId;
    u16 variantIndex;
} BossAnimChoice;

// -> (EggmanEscapeScene *)
void BossExtra_CreateForCutscene(TaskNode *taskCutscene);

// TODO: These are all temporarily in the header.
//       Move back into boss_extra.c once no longer needed by M2C.
void BossExtra_Create(void);
void BossExtra_OnDestroy(TaskNode *t);
void BossExtra_TaskWaitStart(void);
void BossExtra_UpdateRingDrain(BossExtraFight *boss);
void BossExtra_InitBody(BossExtraFight *boss);
void BossExtra_UpdateBodyMotion(BossExtraFight *boss);
void BossExtra_DisplayBody(BossExtraFight *boss);
void BossExtra_UpdateBodyAnim(BossExtraFight *boss);
void BossExtra_InitArms(BossExtraFight *boss);
void BossExtra_DisplayArms(BossExtraFight *boss);
void BossExtra_InitArmsForCutscene(BossExtraFight *boss);
void BossExtra_DisplayArmsForCutscene(BossExtraFight *boss);
s32 BossExtra_LayoutArms(BossExtraFight *boss, u8 param1);
void BossExtra_AimArmAtPlayer(BossExtraFight *boss, u8 param1);
void BossExtra_SetMotionMode(BossExtraFight *boss, u8 param1);
void BossExtra_ActionArmBeam(BossExtraFight *boss);
void BossExtra_ActionMissiles(BossExtraFight *boss);
void BossExtra_ActionElectricArc(BossExtraFight *boss);
void BossExtra_ActionSpin(BossExtraFight *boss);
void BossExtra_ActionDefeated(BossExtraFight *boss);
void BossExtra_ActionIdleAfterPlayerDeath(BossExtraFight *boss);
void BossExtra_ActionCutscene(BossExtraFight *boss);
void BossExtra_UpdateHitState(BossExtraFight *boss);
void BossExtra_BreakArms(BossExtraFight *boss, u8 param1);
void BossExtra_InitPartnerSprite(BossExtraFight *boss);
void BossExtra_BeginDefeat(BossExtraFight *boss);
void BossExtra_ApplyHitEvent(BossExtraFight *boss, u8 param1);
void BossExtra_HandleNetMessage(u8 *param0, s16 param1);
void BossExtra_FillBeamBand(s16 param0, s16 param1, s16 param2); // TODO: Smae type as BossExtra_DrawBeamWindow?
void BossExtra_FillCircleWindowUnused(s16 param0, s16 param1, s16 param2); // TODO: Smae type as BossExtra_DrawBeamWindow?
void BossExtra_DrawBeamWindow(s16 param0, s16 param1, u16 param2);
void BossExtra_CheckPlayerCollisions(BossExtraFight *boss);
void BossExtraCutscene_OnDestroy(TaskNode *t);
void BossExtra_TaskStartFight(void);
void BossExtra_TaskFight(void);
void BossExtra_TaskCutscene(void);
void BossExtra_TaskDestroySelf(void);
void BossExtraMissile_TaskFly(void);
void BossExtra_SetSparkAnim(BossExtraFight *boss, u8 param1);
void BossExtra_SetClawVariant(BossExtraFight *boss, u8 param1);
void BossExtra_PickNextAttack(BossExtraFight *boss);
u8 BossExtra_CheckClawHit(BossExtraFight *boss, PlayerActor *p);

#endif // INC_GAME_SA3_BOSSES_BOSS_EXTRA_H
