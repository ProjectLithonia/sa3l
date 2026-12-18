#include "global.h"
#include "core.h"
#include "flags.h"
#include "trig.h"
#include "mp_link_sync.h"
#include "palette_filter.h"
#include "game/main_menu.h"
#include "malloc_ewram.h"
#include "malloc_vram.h"
#include "lib/m4a/m4a.h"
#include "game/stage_clear_results.h"
#include "game/game_over.h"
#include "game/sa3/character_select.h"
#include "game/interactables/ice_launcher.h"
#include "game/interactables/ramp.h"
#include "game/parameters/player.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/music_manager.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/shared/stage/terrain_collision.h"
#include "game/save.h"
#include "game/sa3/stage/stage.h"
#include "constants/animations.h"
#include "constants/anim_commands.h" // for ANIMATION_CMD_PALETTE
#include "constants/move_states.h"
#include "constants/songs.h"
#include "constants/vram_hardcoded.h"
#include "constants/zones.h"
#include "game/game.h"

typedef enum PlayerRingSpeedTier {
    RING_TIER_BASE,
    RING_TIER_OVER_10,
    RING_TIER_OVER_49,
    RING_TIER_OVER_99,
    RING_TIER_OVER_149,

    RING_TIER_TOTAL
} PlayerRingSpeedTier;

void StageController_DestroyPlayersAndCamera(void);
void PlayerControl_TaskUpdate(void); // -> PlayerTaskData
void Player_ReadLocalPadInput();
void Player_TrackHomingTargetAhead(PlayerActor *p, s32 qWorldX, s32 qWorldY);
void PlayerAnim_TaskDisplay(void); // -> PlayerTaskData
void PlayerControl_TaskStorePrevMoveState(void); // -> PlayerTaskData
void Player_TrackCheeseTarget(PlayerActor *p, s32 qWorldX, s32 qWorldY);
void Player_TrackHomingTargetAround(PlayerActor *p, s32 qWorldX, s32 qWorldY);
void Player_AccelerateOnGround(PlayerActor *, u16);
s8 Player_BrakeOnGround(PlayerActor *p, s32 unused);
u8 Player_ApplyGroundFriction(PlayerActor *p);
s8 Player_StartMovingFromRest(PlayerActor *p);
void Player_ApplyJumpImpulse(PlayerActor *p, s32 param1);
void PlayerAnim_InitBodySprite(s16 playerId);
void PlayerAnim_InitLimbsSprite(s16 playerId);
void Player_ResetForSpawn(PlayerActor *p);
void Player_InitTeamAbilityFlags(PlayerActor *p, u8 charIndexPlayer, u8 charIndexPartner);
bool16 Player_TryCrouchJumpMove(PlayerActor *p);
void PartnerAi_Init(PartnerAiState *strc);
void PartnerAi_Teardown(PartnerAiState *strc);
bool32 PartnerAi_CanTargetEnemies(PartnerAiState *strc);
void PartnerAi_RegisterEnemyTarget(PartnerAiController *strc, PlayerActor *p, s32 qTargetX, s32 qTargetY);
void SceneSwitch_ResetToCallback(NoArgCallback sceneInitFn, u16 color);
void GameOver_Create();
extern void StageEntry_RespawnPlayers(void);
void PlayerControl_OnDestroy(struct TaskNode *t);

void PlayerFxSuperCharge_TaskAdvanceLevel(void);
void PlayerFxSuperTagCharge_OnDestroy(struct TaskNode *t);
void PlayerFxSpindashDust_Task(void);
void PlayerAmyHearts_TaskHammer(void);
void PlayerAmyHearts_TaskTagAir(void);
void PlayerAmyHearts_TaskAirAttack(void);
void PlayerFxWorldSprite_Task(void);
void PlayerFxDrownCountdown_Task(void);
void PlayerAmyHearts_TaskAirPiko(void);
void PlayerAmyHearts_TaskDownAttack(void);
void PlayerAmyHearts_TaskTrick(void);
void PlayerFxTagCharge_TaskOnPartner(void);
void PlayerFxTagCharge_TaskFinish(void);
void PlayerFxDebuffIndicator_Task(void);
void PlayerFxTagCharge_TaskTrackOwner(void);
void PlayerFxTagPartnerPalette_Task(void);
void PlayerFxAfterImages_TaskFollow();
void PlayerFxAfterImages_ClearPoses();
void SpriteAnim_UploadFirstPalette(u16 animId, u16 insertOffset);
void PlayerFxAfterImages_SpawnTrail(PlayerActor *p);
void PlayerFxAfterImages_OnDestroy(TaskNode *t);
void PlayerAmyHearts_OnDestroy(TaskNode *t);
void PlayerAmyHeartsAirPiko_OnDestroy(TaskNode *t);
void PlayerFxWaterSplash_Task(void);

void PlayerFxSpindashDust_OnDestroy(struct TaskNode *t);
void PlayerFxBrakeDust_OnDestroy(struct TaskNode *t);
void PlayerFxGrindSparks_OnDestroy(struct TaskNode *t);
void PlayerFxWaterSplash_OnDestroy(struct TaskNode *t);
void PlayerFxWaterRun_OnDestroy(struct TaskNode *t);
void PlayerFxDebuffIndicator_OnDestroy(struct TaskNode *t);
void PlayerFxTagCharge_OnDestroy(struct TaskNode *t);
void PlayerFxDrownCountdown_OnDestroy(struct TaskNode *t);
void PlayerFxForcedSlide_OnDestroy(TaskNode *t);
void PlayerFxSlideDust_OnDestroy(struct TaskNode *t);
void PlayerFxBoundEcho_OnDestroy(struct TaskNode *t);
void PlayerAmyHearts_OnDestroy(struct TaskNode *t);
void PlayerAmyHeartsAirAttack_OnDestroy(struct TaskNode *t);
void PlayerAmyHeartsTagAir_OnDestroy(struct TaskNode *t);

void PlayerAnim_UpdateBodyAnim(PlayerActor *p, PlayerDrawBlock *spriteInfoBody);
void PlayerAnim_RenderBody(s16 playerID);
void PlayerAnim_RenderLimbs(s16 playerID);
bool16 Player_TryCrouchOrRoll(PlayerActor *p);
bool16 PlayerTag_CancelChargeOnSlope(PlayerActor *p);
s16 Player_EnforceStageBounds(PlayerActor *p);
bool32 Player_TryGroundAttack(PlayerActor *p);
bool16 Player_TryLookUp(PlayerActor *p);
bool32 Player_TryAirAction(PlayerActor *p);
extern void PlayerFxRingCollect_Task(void);
void PlayerFxWaterRun_Task(void);
void PlayerFxSparkleBurst_Task(void);
void PlayerFxBoundEcho_Task(void);
void PlayerFxKnucklesFloat_Task(void);
void PlayerFxKnucklesFloat_OnDestroy(struct TaskNode *t);
void PlayerFxForcedSlide_Task(void);
void PlayerSonic_StateJumpDash(PlayerActor *p);
void PlayerState_TrickSideSonicAmy(PlayerActor *p);
void PlayerKnuckles_StateKnuckleheadDash(PlayerActor *p);
void PlayerKnuckles_StateUppercutRise(PlayerActor *p);
void ChaoMap_Create();
void MpSync_BuildSendPacket(PlayerActor *p);
void MpSync_ApplyRemotePlayerPacket(s16);
void MpSync_QueueSetLivesEvent(u8);
void MpSync_QueuePartnerDeathEvent(void);

void PartnerAi_Update(PartnerAiState *, PlayerActor *, PlayerActor *);
u16 PartnerAi_GetInput(PartnerAiState *);

extern void StageController_EnterResults(void);
extern void MpSync_QueueTeleportGoEvent(void);
extern void RingWarp_Create(s16 param0);
extern void RingWarp_CreateFactory(void);

bool32 Player_CheckBodyHitboxOverlap(SpriteInstance *s, s32 offsetX, s32 offsetY, s16 hbIndex, PlayerActor *p);

typedef struct {
    AnimIndex animId;
    u16 variant;
} PlayerShieldAnimEntry;

typedef struct PlayerTagSuperChargeFx {
    /* 0x00 */ s32 qWorldX;
    /* 0x04 */ s32 qWorldY;
    /* 0x08 */ s16 reserved08;
    /* 0x0A */ u16 chargeLevel;
    /* 0x0C */ u8 pad0C[0x4];
    /* 0x10 */ PlayerActor *p;
    /* 0x14 */ SpriteInstance s;
} PlayerTagSuperChargeFx; /* size: 0x3C */

typedef struct PlayerFxWorldSprite {
    /* 0x00 */ SpriteInstance s;
    /* 0x28 */ s16 worldX;
    /* 0x2A */ s16 worldY;
} PlayerFxWorldSprite; /* 0x2C */

typedef struct PlayerFxOwnedSprite {
    /* 0x00 */ SpriteInstance s;
    /* 0x28 */ PlayerActor *p;
} PlayerFxOwnedSprite; /* 0x2C */

// NOTE/TODO: It's possible every single PlayerFxOwnedSpriteParam task creates its own version
//            of the struct, with different layouts.
typedef struct PlayerFxOwnedSpriteParam {
    /* 0x00 */ SpriteInstance s;
    /* 0x28 */ PlayerActor *p;
    /* 0x2C */ s16 effectParam;
} PlayerFxOwnedSpriteParam; /* 0x30 */

typedef struct PlayerFxDrownCountdown {
    /* 0x00 */ SpriteInstance s;
    /* 0x2C */ s16 elapsedFrames;
    /* 0x28 */ PlayerActor *p;
} PlayerFxDrownCountdown; /* 0x30 */

typedef struct PlayerSonicBoundEchoFx {
    /* 0x00 */ SpriteInstance s;
    /* 0x28 */ PlayerActor *p;
    /* 0x2C */ s8 echoPhase;
    /* 0x2D */ s8 historyIndex;
    /* 0x2E */ s16 posHistory[8][2];
} PlayerSonicBoundEchoFx;

typedef struct PlayerAmyHeartSprite {
    SpriteInstance s;
    u8 active;
    u8 pad29[0x1];
    s16 worldX;
    s16 worldY;
    u8 pad2E[0x2];
} PlayerAmyHeartSprite;

typedef struct PlayerAmyHeartsFx {
    /* 0x00 */ u8 *vram;
    /* 0x04 */ s16 frameCounter;
    /* 0x06 */ s16 startFacingLeft;
    /* 0x08 */ PlayerActor *p;
    /* 0x0C */ PlayerAmyHeartSprite sprites[4];
    /* 0xA8 */
} PlayerAmyHeartsFx;

typedef struct PlayerFxSparkleBurst {
    /* 0x00 */ void *vram;
    /* 0x04 */ SpriteInstance sprLeadSparkle;
    /* 0x2C */ SpriteInstance sprSmallSparkle;
    /* 0x54 */ PointS16 extraScreenPos[10];
    /* 0x7C */ s16 originWorldX;
    /* 0x7E */ s16 originWorldY;
    /* 0x84 */ s16 particleOffsets[12][2];
    /* 0xB4 */ s16 particleVelocities[12][2];
} PlayerFxSparkleBurst;

typedef struct PlayerFxAfterImageFrame {
    /* 0x00 */ s32 qWorldX;
    /* 0x04 */ s32 qWorldY;
    /* 0x08 */ u32 frameFlags;
    /* 0x0C */ u32 moveState;
    /* 0x10 */ s16 animId;
    /* 0x12 */ s16 rotation;
    /* 0x14 */ s8 variantId;
    /* 0x15 */ s8 playbackRate;
} PlayerFxAfterImageFrame; /* size: 0x18 */
typedef struct PlayerFxAfterImageHistory {
    PlayerFxAfterImageFrame frames[8];
    PlayerActor *owner;
    u8 index;
} PlayerFxAfterImageHistory;

extern PlayerFxAfterImageHistory gPlayerAfterImageHistory;

extern u16 kGameMedalTimeThresholds[][2];
extern u8 kSpringLaunchSpeeds[];
extern s16 kSpringLaunchVectors[][2];
const s16 kPlayerSpindashLaunchSpeeds[9] = {
    Q(6.00), Q(6.375), Q(6.75), Q(7.125), Q(7.50), Q(7.875), Q(8.25), Q(8.625), Q(9.00),
}; // Spindash accel related

extern const s16 kPlayerRingSpeedAccel[RING_TIER_TOTAL][2];
extern const s16 kPlayerRingSpeedBoostThresholds[RING_TIER_TOTAL];
extern s16 gUnknown_080CECD0[PLAYABLE_COUNT][2];
extern s16 gUnknown_080CECE4[PLAYABLE_COUNT][2];
extern u16 kCameraMapLimits[][2];
extern PointS16 *kStageRespawnPointsByLevel[];

extern PlayerDrawBlock gPlayerTailsDrawBlock; // Tails
extern PlayerDrawBlock gPlayerCreamDrawBlock; // Cream
extern PlayerDrawBlock gPlayerBodyDrawBlocks[4];

extern PlayerShieldAnimEntry kPlayerShieldTileLoads[];
extern u16 kPlayerFxDrownCountdownSprites[][3];
extern u16 kPlayerTagPartnerAnimByCharacter[PLAYABLE_COUNT][2];
extern u16 kCheeseSpriteAnimPairs[][2];
PartnerAiState gPartnerAiState;

static inline void PlayerSfx_StopIfOnWater(PlayerActor *p, u16 song)
{
    if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
        if (p->moveState & MOVE_FLAG_ON_WATER_SURFACE) {
            PlayerSfx_Stop(p, song);
        }
    }
}

static inline void PlayerBoost_TickEngageDelay(PlayerActor *p)
{
    if (p->moveScratch.bossData->superSonic.boostEngageDelay != 0) {
        p->moveScratch.bossData->superSonic.boostEngageDelay -= 1;
    } else {
        PlayerBoost_Activate(p);
    }
}

static inline void PlayerTag_CancelChargeBeforeAction(PlayerActor *p)
{
    PlayerActor *partner = PLAYER_FROM_SLOT_B(PLAYER_SLOT_B);
    PlayerTag_FinishChargeFx(p);
    PlayerSfx_Stop(p, SFX_TAG_ACTION_CHARGING);
    if (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGING) {
        p->tagChargeElapsed = 0;
        p->moveState &= ~MOVE_FLAG_TAG_ACTION_CHARGING;
    }

    if (MOVE_FLAG_TAG_ACTION_CHARGED & p->moveState) {
        p->moveState &= ~MOVE_FLAG_TAG_ACTION_CHARGED;
        partner->qWorldX = p->qWorldX;
        partner->qWorldY = p->qWorldY;
        partner->moveState &= ((u32)~MOVE_FLAG_TAG_SUMMONED);
    }
}

static inline void PlayerFxTagCharge_BeginFinish(PlayerActor *p)
{
    if (p->tagChargeTask != NULL) {
        PlayerFxOwnedSpriteParam *strcTag = TASK_PAYLOAD(p->tagChargeTask);
        strcTag->s.variant = 1;
        p->tagChargeTask->entryFn = PlayerFxTagCharge_TaskFinish;
    }
}

void Player_SetupSlot(s16 playerId)
{
    PlayerActor *player;
    PlayerActor *partner;
    PlayerTaskData *unkC4;
    TaskNode *t;
    TaskNode *unusedTaskA;
    TaskNode *unusedTaskB;
    s16 unusedIndex;
    u16 unusedValueA;
    u16 unusedValueB;
    u16 unusedValueC;

    player = &gPlayers[playerId];
    partner = &gPlayers[player->identityBits.partnerIndex];

    player->coreTasks[0] = Tasks_Spawn(PlayerControl_TaskUpdate, sizeof(PlayerTaskData), playerId + 0x3000, 0U, PlayerControl_OnDestroy);
    unkC4 = TASK_PAYLOAD(player->coreTasks[0]);
    unkC4->playerId = playerId;
    unkC4->reserved0 = 0;

    player->coreTasks[1] = Tasks_Spawn(PlayerAnim_TaskDisplay, sizeof(PlayerTaskData), playerId + 0x3010, 0U, NULL);
    unkC4 = TASK_PAYLOAD(player->coreTasks[1]);
    unkC4->playerId = playerId;
    unkC4->reserved0 = 0;

    player->coreTasks[2] = Tasks_Spawn(PlayerControl_TaskStorePrevMoveState, sizeof(PlayerTaskData), playerId + 0x3020, 0U, NULL);
    unkC4 = TASK_PAYLOAD(player->coreTasks[2]);
    unkC4->playerId = playerId;
    unkC4->reserved0 = 0;

    Player_ResetForSpawn(player);
    Player_InitTeamAbilityFlags(player, player->identityBits.character, partner->identityBits.character);

    if ((gStageData.zone != 8) && (player->stateFn != Player_EnterSpawnWait)) {
        PlayerState_AssignHandler(player, Player_EnterIdle);
    }

    PlayerAnim_InitBodySprite(playerId);
    if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
        PlayerAnim_InitLimbsSprite(playerId);
        if (playerId == gStageData.playerIndex) {
            if (gStageData.mapId != 72) {
                PlayerFxAfterImages_SpawnTrail(player);
            } else {
                PlayerFxAfterImages_SpawnTrail(&gPlayers[PLAYER_SLOT_A]);
            }
        }

        Cheese_SpawnForCream(player);
        PartnerAi_Init(&gPartnerAiState);

        if (PLAY_MODE_IS_SOLO_OR_COOP(ACTIVE_PLAY_MODE)) {
            PlayerShield_SetupSprite(player);
        }
    }
}

void Player_ShiftForHalfHeightChange(PlayerActor *p, s32 spriteOffsetY)
{
    s32 roundedAngle;
    u8 surfaceAngle;

    if (p->spriteOffsetY != spriteOffsetY) {
        surfaceAngle = p->rotation;
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            surfaceAngle += 0x40;
            surfaceAngle = -surfaceAngle;
            surfaceAngle = surfaceAngle - 0x40;
        }

        roundedAngle = surfaceAngle + 0x20;
        if (roundedAngle > 0) {
            if (surfaceAngle != 0) {
                roundedAngle -= 1;
                surfaceAngle = (u8)roundedAngle;
            } else {
                surfaceAngle = 0x20;
            }
        } else if (surfaceAngle != 0) {
            surfaceAngle = roundedAngle;
        } else {
            surfaceAngle = 0x1F;
        }

        switch (surfaceAngle >> 6) {
            case 0:
                p->qWorldY -= Q(spriteOffsetY - p->spriteOffsetY);
                return;
            case 2:
                p->qWorldY += Q(spriteOffsetY - p->spriteOffsetY);
                return;
            case 1:
                p->qWorldX += Q(spriteOffsetY - p->spriteOffsetY);
                break;
            case 3:
                p->qWorldX -= Q(spriteOffsetY - p->spriteOffsetY);
                break;
        }
    }
}

void Player_ResetTargetCandidates(void)
{
    PlayerActor *p = &gPlayers[PLAYER_SLOT_A];
    s16 i;

    for (i = 0; i < 4; i++, p++) {
        if ((p->identityBits.inputSource == 1) || (p->identityBits.inputSource == 4)) {
            p->qHomingTargetX = -1;
            p->qHomingTargetY = -1;
            p->qFrontTargetX = -1;
            p->qFrontTargetY = -1;
            p->homingTargetDistSq = -1;
            p->frontTargetDistSq = -1;
            p->homingTargetAngle |= 0xFFFF;
            p->reservedC2 |= 0xFFFF;
        }
    }
}

void Player_OfferTarget(s32 qTargetX, s32 qTargetY)
{
    PlayerActor *player;
    s16 i;

    player = gPlayers;
    for (i = 0; i < 4; i++, player++) {
        if ((player->identityBits.inputSource == 1) || (player->identityBits.inputSource == 4)) {
            switch (player->identityBits.character) {
                case 0:
                    Player_TrackHomingTargetAhead(player, qTargetX, qTargetY);
                    Player_TrackCheeseTarget(player, qTargetX, qTargetY);
                    break;
                case 1:
                    Player_TrackCheeseTarget(player, qTargetX, qTargetY);
                    break;
                case 2:
                    Player_TrackHomingTargetAhead(player, qTargetX, qTargetY);
                    Player_TrackCheeseTarget(player, qTargetX, qTargetY);
                    break;
                case 3:
                    Player_TrackHomingTargetAround(player, qTargetX, qTargetY);
                    Player_TrackCheeseTarget(player, qTargetX, qTargetY);
                    break;
                case 4:
                    Player_TrackCheeseTarget(player, qTargetX, qTargetY);
                    break;
            }
        }
    }
}

void Player_ReboundFromEnemyHit(PlayerActor *p)
{
    p->moveState |= MOVE_FLAG_ATTACK_REBOUND;

    if (gStageData.act == 7) {
        if (p->moveState & MOVE_FLAG_IN_AIR) {
            p->qSpeedAirX = 0;

            if (gStageData.zone == ZONE_INDEX_2) {
                p->qSpeedAirY = 0;
            } else {
                p->qSpeedAirY = -Q(3);
            }
            Player_EnterSpinFall(p);
        }
    } else if (((p->moveState & MOVE_FLAGS_JUMPING) == MOVE_FLAGS_JUMPING) || (p->identityBits.animState == PAS_AMY_AIR_HAMMER_SWING) || (p->identityBits.animState == PAS_AMY_AIR_HAMMER_BOUNCE)) {
        p->qSpeedAirX >>= 1;

        if (p->qSpeedAirY >= 0) {
            p->qSpeedAirY = -Q(3);
        }

        Player_EnterSpinFall(p);
        PlayerBoost_Cancel(p);
    }
}

void PlayerMp_TaskAwaitCharacterSelect(void)
{
    s16 i;

    for (i = 0; i < 4; i++) {
        PlayerActor *p = &gPlayers[i];
        s32 magic = 0x68FC;

        if (((p->identityBits.inputSource == 1) || (p->identityBits.inputSource == 3))) {
            union LinkPacketBlock *sioData = &gLinkSioInbox[i];
            if (sioData->handshake.packetId != magic) {
                return;
            }
        }
    }

    StageController_DestroyPlayersAndCamera();

    TASKS_DESTROY_EVERY();
    BG_UPDATE_QUEUE_STALL();
    gBgSpriteListCount = 0;
    VRAM_COPY_QUEUE_STALL();

    CharSelect_Create(CHARSEL_ENTRY_FACTORY);
}

void PlayerControl_TaskUpdate(void)
{
    PlayerActor *p;
    PlayerActor *partner;
    u16 prevInput;
    u16 demoInput;
    u16 prevAiInput;

    PlayerTaskData *strc = TASK_PAYLOAD(gRunningTask);

    p = &gPlayers[strc->playerId];

    if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
        Player_UpdateRingSpeedFactor(p);
        Player_UpdateBoostMode(p);
    }

    Player_UpdateSpeedLimits(p);
    PlayerAnim_UpdateRunSpeedTier(p);
    switch (p->identityBits.inputSource - 1) {
        case 0:
            Player_ReadLocalPadInput();

            if (gStageData.mapId == 11) {
                if (SELECT_BUTTON & p->newKeys) {
                    StageController_DestroyPlayersAndCamera();
                    TASKS_DESTROY_EVERY();
                    BG_UPDATE_QUEUE_STALL();
                    gBgSpriteListCount = 0;
                    VRAM_COPY_QUEUE_STALL();
                    ChaoMap_Create();
                    return;
                }
            }
            break;
        case 1:
        case 4:
            partner = PLAYER_FROM_SLOT_A(PLAYER_SLOT_B);

            if (MOVE_FLAG_TAG_SUMMONED & p->moveState) {
                if (p->tagJoinTimer > 30) {
                    s32 qX;
                    if (FRAME_BIT_GET(&partner->bodyDraw->s, X_FLIP)) {
                        qX = partner->qWorldX + Q(10);
                    } else {
                        qX = partner->qWorldX - Q(10);
                    }
                    p->qWorldX = qX;
                    p->qWorldY = partner->qWorldY;

                    if (partner->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                        p->moveState |= MOVE_FLAG_GRAVITY_FLIPPED;
                    } else {
                        p->moveState &= ~MOVE_FLAG_GRAVITY_FLIPPED;
                    }
                }

                p->heldKeys = 0;
                p->newKeys = 0;
                break;
            } else {
                if (p->identityBits.inputSource == 5) {
                    return;
                }

                if (ACTIVE_PLAY_MODE != PLAY_MODE_ATTRACT_DEMO && ACTIVE_PLAY_MODE != GAME_MODE_CREDITS_DEMO) {
                    if (p->identityBits.partnerIndex != gStageData.playerIndex) {
                        p->identityBits.inputSource = 5;
                        return;
                    }
                }

                prevAiInput = p->heldKeys;
                if ((gStageData.stageState != STAGE_STATE_CUTSCENE) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
                    if (MOVE_FLAG_TAG_PAIRED & p->moveState) {
                        p->heldKeys = partner->heldKeys;
                        p->newKeys = partner->newKeys;
                    } else {
                        if (gStageData.zone != 8) {
                            PartnerAi_Update(&gPartnerAiState, p, partner);
                            p->heldKeys = PartnerAi_GetInput(&gPartnerAiState);
                        } else {
                            p->heldKeys = 0;

                            if (p->qWorldY < partner->qWorldY - Q(32)) {
                                p->heldKeys |= DPAD_DOWN;
                            } else if (p->qWorldY > partner->qWorldY + Q(32)) {
                                p->heldKeys |= DPAD_UP;
                            }

                            if (p->qWorldX < partner->qWorldX - Q(32)) {
                                p->heldKeys |= DPAD_RIGHT;
                            } else if (p->qWorldX > partner->qWorldX + Q(32)) {
                                p->heldKeys |= DPAD_LEFT;
                            }
                        }

                        p->newKeys = (prevAiInput ^ p->heldKeys) & p->heldKeys;
                    }
                }
            }
            break;
        case 2:
            MpSync_ApplyRemotePlayerPacket((s16)strc->playerId);
            partner = &gPlayers[p->identityBits.partnerIndex];

            if (MOVE_FLAG_TAG_ACTION_CHARGED & partner->moveState) {
                if (!(partner->moveState & MOVE_FLAG_DEAD)) {
                    s32 qX = partner->qWorldX;
                    p->qWorldX = qX;

                    if (partner->moveState & MOVE_FLAG_FACING_LEFT) {
                        p->qWorldX = qX - Q(10);
                        p->qWorldY = partner->qWorldY;
                    } else {
                        p->qWorldX = qX + Q(10);
                        p->qWorldY = partner->qWorldY;
                    }
                }
            }
            break;
        case 3:
            demoInput = *p->replayCursor;
            p->replayCursor++;

            if (p->moveState & MOVE_FLAG_IGNORE_INPUT) {
                p->heldKeys = 0;
                p->newKeys = 0;
            } else {
                prevInput = p->heldKeys;
                p->heldKeys = demoInput;
                p->newKeys = p->heldKeys & ~prevInput;
            }
            break;

        default:
            return;
    }

    if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
        Player_UpdateWaterContact(p);
        if (gStageData.zone != 8) {
            if ((p->identityBits.inputSource == 1) || (p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 4)) {
                if (!(p->moveState & MOVE_FLAG_OBJECT_CONTROLLED)) {
                    p->stateFn(p);
                }
                if (gStageData.stageState == STAGE_STATE_PLAYING) {
                    if ((u32)PLAY_MODE_IS_LINKED_NO_COOP(ACTIVE_PLAY_MODE)) {
                        PlayerMp_CollideWithPlayers(p);
                    }
                }
            }
        } else if (!(p->moveState & MOVE_FLAG_OBJECT_CONTROLLED)) {
            p->stateFn(p);
        }

        if (gStageData.stageState == STAGE_STATE_PLAYING) {
            if (!(p->moveState & MOVE_FLAG_DEAD)) {
                if (MOVE_FLAG_TAG_ACTION_CHARGING & p->moveState) {
                    PlayerFxTagCharge_SpawnTask(p);
                    if (++p->tagChargeElapsed == TAG_ACTION_PARTNER_LAUNCH_FRAME) {
                        PlayerActor *partner = PLAYER_FROM_SLOT_A(PLAYER_SLOT_B);
                        if (!(partner->moveState & MOVE_FLAG_DEAD) || ((partner->identityBits.inputSource) == 2)) {
                            partner->tagJoinTimer = 0;
                            partner->moveState = (partner->moveState & ~(MOVE_FLAG_ON_ENTITY | MOVE_FLAG_DEAD | MOVE_FLAG_OBJECT_CONTROLLED))
                                | MOVE_FLAG_TAG_SUMMONED;
                            partner->touchedSprite = NULL;
                            PlayerTag_StartPartnerGather(partner);
                            if (gStageData.arenaRecheckPending == 0) {
                                gStageData.arenaRecheckPending = 1;
                            } else if ((partner->identityBits.inputSource) == 1) {
                                u16 map = gStageData.mapId;
                                gCameraState.limitLeft = 0;
                                gCameraState.limitTop = 0;
                                gCameraState.maxX = kCameraMapLimits[map][0];
                                gCameraState.limitBottom = kCameraMapLimits[map][1];
                            }
                        }
                    }
                } else if (MOVE_FLAG_TAG_ACTION_CHARGED & p->moveState) {
                    PlayerActor *partner = PLAYER_FROM_SLOT_A(PLAYER_SLOT_B);
                    PlayerTag_FinishChargeFx(p);
                    p->tagChargeElapsed = 0;

                    if (partner->moveState & MOVE_FLAG_DEAD) {
                        PlayerTag_AbortCharge(p);
                        PlayerTag_AbortCharge(partner);
                    }
                } else {
                    if (MOVE_FLAG_TAG_SUMMONED & p->moveState) {
                        PlayerActor *partner = PLAYER_FROM_SLOT_A(PLAYER_SLOT_B);
                        PlayerTag_AbortCharge(p);
                        PlayerTag_StartPartnerPaletteFx(p);
                        p->moveState &= ~MOVE_FLAG_ON_ENTITY;
                        p->touchedSprite = NULL;
                        p->tagChargeElapsed = 0;

                        if (partner->moveState & MOVE_FLAG_DEAD) {
                            PlayerTag_AbortCharge(p);
                            PlayerTag_AbortCharge(partner);
                        }
                    } else {
                        PlayerTag_DestroyChargeFx(p);
                        p->tagChargeElapsed = 0;
                    }
                }
            }
        }

        if (p->moveState & MOVE_FLAG_EXITING_ACT) {
            if ((p->goalPoseDelay != 0) && (--p->goalPoseDelay == 0)) {
                if (gStageData.act == 7) {
                    Player_EnterGoalRunOffRight(p);
                    return;
                }
                Player_EnterGoalVictoryPose(p);
                return;
            }
        }
    } else {
        if (p->identityBits.inputSource == 1) {
            if (!(p->moveState & MOVE_FLAG_OBJECT_CONTROLLED)) {
                p->stateFn(p);
            }
            PlayerMp_CollideWithPlayers(p);
        }
    }
}

// TODO: Fake-match!
void Player_ReadLocalPadInput(void)
{
    PlayerActor *p;
#ifndef NON_MATCHING
    register u32 frameTimer asm("r0");
    register s32 rotationThenInput asm("r1");
#else
    u32 frameTimer;
    s32 rotationThenInput;
#endif
    u16 prevInput;
    u8 rotatedDpad;
    u32 input;

    PlayerTaskData *strc = TASK_PAYLOAD(gRunningTask);

    p = &gPlayers[strc->playerId];
    if (gStageData.stageState != STAGE_STATE_CUTSCENE) {
        if (p->moveState & MOVE_FLAG_IGNORE_INPUT) {
            p->heldKeys = 0;
            p->newKeys = 0;
            p->ignoredKeyInput = gHeldKeys;
        } else {
            if (p->ignoredKeyInput) {
                prevInput = p->ignoredKeyInput;
                p->ignoredKeyInput = 0;
            } else {
                prevInput = p->heldKeys;
            }
            input = gHeldKeys;
            p->heldKeys = input;
            if ((ACTIVE_PLAY_MODE == GAME_MODE_MP_MULTI_PACK) && (p->timerConfusion != 0)) {
                u32 dpadAny;
                u32 dpad;
#ifndef NON_MATCHING
                asm("mov %0, #0xF0" : "=r"(dpadAny));
#else
                dpadAny = DPAD_ANY;
#endif
                dpad = (input & dpadAny) >> 4;

                frameTimer = ((gStageData.timer));
                rotationThenInput = frameTimer >> 6;
                rotationThenInput = rotationThenInput % 4u;
                if (rotationThenInput == 0) {
                    rotationThenInput = 1;
                }

                rotatedDpad = dpad << rotationThenInput;
                p->heldKeys = (rotatedDpad | (rotatedDpad >> 4));
                rotationThenInput = ((u16) ~(DPAD_ANY)&input);
                rotationThenInput |= (((rotatedDpad | (rotatedDpad >> 4)) << 4) & DPAD_ANY);
                p->heldKeys = rotationThenInput;
            }

            p->newKeys = (prevInput ^ p->heldKeys) & p->heldKeys;
        }
    }
}

void Player_TrackHomingTargetAhead(PlayerActor *p, s32 qWorldX, s32 qWorldY)
{
    s32 qPlayerX, qPlayerY;
    s32 dx, dy;
    s32 squaredDistance;
    s32 maxSquaredDistance;
    s16 angle;
    PlayerActor *partner;

    partner = &gPlayers[p->identityBits.partnerIndex];
    if (partner->identityBits.character == CHARACTER_CREAM) {
        qPlayerX = p->qWorldX;
        qPlayerY = p->qWorldY;
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            if (qPlayerY >= qWorldY) {
                if (p->moveState & MOVE_FLAG_FACING_LEFT) {
                    if (qPlayerX > qWorldX) {
                        return;
                    }
                } else if (qPlayerX < qWorldX) {
                    return;
                }
            } else {
                return;
            }
        } else {
            if (qPlayerY <= qWorldY) {
                if (p->moveState & MOVE_FLAG_FACING_LEFT) {
                    if (qPlayerX < qWorldX) {
                        return;
                    }
                } else if (qPlayerX > qWorldX) {
                    return;
                }
            } else {
                return;
            }
        }
        qPlayerX = p->qWorldX; // duplicate assignment for matching
        dx = I(qWorldX - qPlayerX);
        dy = I(qWorldY - qPlayerY);

        maxSquaredDistance = SQUARED(80);
        squaredDistance = SQUARED(dx) + SQUARED(dy);
        if ((maxSquaredDistance >= squaredDistance) && (p->homingTargetDistSq >= squaredDistance)) {
            if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                dy = -dy;
            }
            angle = Sprite_CalcVectorAngle(dy, dx);
            if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                angle = TRIG_WRAP_ANGLE((s32)TRIG_STEPS_PER_TURN - angle);
            }
            p->qHomingTargetX = qWorldX;
            p->qHomingTargetY = qWorldY;
            p->homingTargetDistSq = squaredDistance;
            p->homingTargetAngle = angle;
        }
    }
}

void Player_DestroyTasks(s16 playerId)
{
    PlayerActor *p;
    TaskNode **unusedSlotA;
    TaskNode **unusedSlotB;
    TaskNode **unusedSlotC;
    TaskNode **unusedSlotD;

    p = &gPlayers[playerId];
    Tasks_Kill(p->coreTasks[0]);
    p->coreTasks[0] = NULL;
    Tasks_Kill(p->coreTasks[1]);
    p->coreTasks[1] = NULL;
    Tasks_Kill(p->coreTasks[2]);
    p->coreTasks[2] = NULL;

    p->tagChargeTask = NULL;
    p->taskTagGatheredFx = 0;
    p->taskWaterRunFx = 0;
    p->taskItemStatusFx = 0;

    if (playerId != PLAYER_SLOT_A) {
        PartnerAi_Teardown(&gPartnerAiState);
    }
}

void PlayerControl_OnDestroy(TaskNode *t) { }

void PlayerMp_RequestCharacterSelect(void)
{
    PlayerActor *p = &gPlayers[gStageData.playerIndex];
    gLinkSioOutbox.handshake.packetId = 0x68FC;
    p->coreTasks[0]->entryFn = PlayerMp_TaskAwaitCharacterSelect;
}

void Player_OfferEnemyTarget(s32 x, s32 y)
{
    PlayerActor *p;
    s16 i;

    p = &gPlayers[PLAYER_SLOT_A];
    for (i = 0; i < 4; i++, p++) {
        if (((p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 5)) && PartnerAi_CanTargetEnemies(&gPartnerAiState)) {
            PartnerAi_RegisterEnemyTarget(&gPartnerAiState.controller, p, x, y);
        }
    }
    Player_OfferTarget(x, y);
}

void Player_OfferCheeseFetchTarget(s32 qWorldX, s32 qWorldY)
{
    PlayerActor *p;
    s16 i;

    p = &gPlayers[PLAYER_SLOT_A];
    for (i = 0; i < 4; i++, p++) {
        if ((p->identityBits.inputSource == 1) || (p->identityBits.inputSource == 4)) {
            Player_TrackCheeseTarget(p, qWorldX, qWorldY);
        }
    }
}

// Result:
// TRUE     : In water
// FALSE    : Not in water
// *outYPos : WaterEffectState's upper y-position
#ifndef NON_MATCHING
bool16 Water_ContainsPoint(s16 worldX, s16 worldY, s16 *outYPos)
#else
// TODO: WaterBox contains u16 values.
//       It is unlikely to cause problems, because maps would have to be huge,
//       but we may have to account for that.
//       Even so, the original Water_ContainsPoint() code taking s16 coords leads to
//       ranges effectively only being half as big as they could be,
//       because of signed vs. unsigned checks of the same integer width.
bool16 Water_ContainsPoint(CameraPosInt worldX, CameraPosInt worldY, s16 *outYPos)
#endif
{
    // TODO: waterRange type: (WaterBox *)
    u16 *waterRange;
    s16 i;
    s32 max;
    s16 rangeCount;

    rangeCount = gStageData.waterBoxCount;
    if (rangeCount == 0) {
        return FALSE;
    }

    waterRange = (u16 *)gStageData.waterBoxes;
    for (i = 0; i < rangeCount; i++, waterRange += 4) {
        if ((waterRange[0] < worldX) && (waterRange[2] > worldX)) {
            if (outYPos != NULL) {
                *outYPos = waterRange[1];
            }

            if ((waterRange[1] < worldY) && (waterRange[3] > worldY)) {
                return TRUE;
            }
        }
    }

    return FALSE;
}

bool32 PlayerSfx_Start(PlayerActor *p, u16 song)
{
    if ((&gPlayers[gStageData.playerIndex] == p) && (ACTIVE_PLAY_MODE != GAME_MODE_CREDITS_DEMO)) {
        m4aSongNumStart(song);
        return TRUE;
    }
    return FALSE;
}

s32 PlayerSfx_StartOrKeep(PlayerActor *p, u16 song)
{
    if ((&gPlayers[gStageData.playerIndex] == p) && (ACTIVE_PLAY_MODE != GAME_MODE_CREDITS_DEMO)) {
        m4aSongNumStartOrContinue(song);
        return TRUE;
    }
    return FALSE;
}

void PlayerSfx_Stop(PlayerActor *p, u16 song)
{
    if ((&gPlayers[gStageData.playerIndex] == p) && (ACTIVE_PLAY_MODE != GAME_MODE_CREDITS_DEMO)) {
        m4aSongNumStop(song);
    }
}

extern u8 *kDemoPlayRecordings[];
void DemoPlay_LoadInputTape(PlayerActor *p, s16 zoneIndex)
{
    const s32 BUFFER_SIZE = 0x1000;

    void *compressedInput = kDemoPlayRecordings[zoneIndex];
    void *inputBuffer = EwramHeap_Acquire(BUFFER_SIZE);
    CpuFill16(0, inputBuffer, BUFFER_SIZE);
    LZ77UnCompWram(compressedInput, inputBuffer);

    p->replayBufStart = p->replayCursor = inputBuffer;
}

// // DemoPlay_LoadInputTape gets called on demo creation, but DemoPlay_ReleaseInputTape is not called when it is done.
void DemoPlay_ReleaseInputTape(PlayerActor *p)
{
    u16 *inputBuffer = p->replayBufStart;

    if (inputBuffer) {
        EwramHeap_Release(inputBuffer);
    }

    p->replayBufStart = NULL;
    p->replayCursor = NULL;
}

void Player_ReadDemoInput(PlayerActor *p)
{
    u16 prevInput;
    u16 newInput;
    u16 *cursor;

    cursor = p->replayCursor;
    newInput = *p->replayCursor;
    p->replayCursor = cursor += 1;

    if (p->moveState & MOVE_FLAG_IGNORE_INPUT) {
        p->heldKeys = 0;
        p->newKeys = 0;
    } else {
        prevInput = p->heldKeys;
        p->heldKeys = newInput;
        p->newKeys = newInput & ~prevInput;
    }
}

void PlayerFlight_StopLoopSfx(PlayerActor *p)
{
    switch (p->identityBits.character) {
        case CHARACTER_TAILS:
            if ((&gPlayers[gStageData.playerIndex] == p) && (ACTIVE_PLAY_MODE != GAME_MODE_CREDITS_DEMO)) {
                m4aSongNumStop(SFX_TAILS_FLYING);
                return;
            }
            return;
        case CHARACTER_CREAM:
            if ((&gPlayers[gStageData.playerIndex] == p) && (ACTIVE_PLAY_MODE != GAME_MODE_CREDITS_DEMO)) {
                m4aSongNumStop(SFX_CREAM_FLYING);
            }
            break;
    }
}

void PlayerAnim_TaskDisplay(void)
{
    PlayerTaskData *ctrl = TASK_PAYLOAD(gRunningTask);
    PlayerActor *p = &gPlayers[ctrl->playerId];

    if (p->identityBits.inputSource != 5) {
        PlayerAnim_UpdateBodyAnim(p, p->bodyDraw);
        PlayerAnim_RenderBody(ctrl->playerId);
        if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
            PlayerAnim_RenderLimbs(ctrl->playerId);
        }
        Player_TickStatusTimers(p);
        if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
            PlayerFx_UpdateShieldOverlay(p);
        }
    }
}

void PlayerControl_TaskStorePrevMoveState(void)
{
    PlayerTaskData *ctrl = TASK_PAYLOAD(gRunningTask);
    PlayerActor *p;

    p = &gPlayers[ctrl->playerId];
    p->moveStateSnapshot = p->moveState;

    if (PLAY_MODE_IS_LINKED(ACTIVE_PLAY_MODE)) {
        if (p->identityBits.inputSource == 1) {
            MpSync_BuildSendPacket(p);
        }
    }
}

void Player_TrackCheeseTarget(PlayerActor *p, s32 qWorldX, s32 qWorldY)
{
    s32 dy;
    s32 dx;
    s32 distance;
    s32 max;
    s16 angle;
    s32 qPlayerWorldX = p->qWorldX;
    s32 qPlayerWorldY = p->qWorldY;

    dx = I(qWorldX - qPlayerWorldX);
    dy = I(qWorldY - qPlayerWorldY);
    max = SQUARED(120);
    distance = SQUARED(dx) + SQUARED(dy);
    if ((max >= distance) && (p->frontTargetDistSq >= distance)) {
        angle = Sprite_CalcVectorAngle(dy, dx);

        if (p->moveState & MOVE_FLAG_FACING_LEFT) {
            if ((angle <= 256) || (angle >= 768))
                return;
        } else {
            if ((angle >= 256) && (angle <= 768))
                return;
        }

        p->qFrontTargetX = qWorldX;
        p->qFrontTargetY = qWorldY;
        p->frontTargetDistSq = distance;
        p->reservedC2 = angle;
    }
}

void Player_TrackHomingTargetAround(PlayerActor *p, s32 qWorldX, s32 qWorldY)
{
    s32 dy;
    s32 dx;
    s32 distance;
    s32 max;
    s16 angle;
    s32 qPlayerWorldX = p->qWorldX;
    s32 qPlayerWorldY = p->qWorldY;

    dx = I(qWorldX - qPlayerWorldX);
    dy = I(qWorldY - qPlayerWorldY);
    max = SQUARED(120);
    distance = SQUARED(dx) + SQUARED(dy);

    if ((max >= distance) && (p->frontTargetDistSq >= distance)) {
        angle = Sprite_CalcVectorAngle(dy, dx);

        p->qHomingTargetX = qWorldX;
        p->qHomingTargetY = qWorldY;
        p->homingTargetDistSq = distance;
        p->homingTargetAngle = angle;
    }
}

void Player_EnterSpawnWait(PlayerActor *p)
{
    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;

    p->moveState |= MOVE_FLAG_IGNORE_INPUT;

    if (gStageData.act == 2) {
        p->qSpeedAirX = 0;
        p->qSpeedAirY = 0;
        p->moveState |= MOVE_FLAGS_JUMPING;
        Player_ResizeToCurledHitbox(p);
        p->identityBits.animState = PAS_SPIN_JUMP_SLOW;
    } else {
        Player_ResizeToStandingHitbox(p);
        p->identityBits.animState = PAS_IDLE;
    }

    p->stateFn = PlayerState_SpawnWait;
    PlayerState_SpawnWait(p);
}

void PlayerState_SpawnWait(PlayerActor *p)
{
    s16 *unusedPtr;
    s16 unusedValue;
    u32 unusedFlags;
    void (*unusedCallback)(PlayerActor * p);

    if (!Player_EnforceStageBounds(p)) {
        if (!(p->moveState & MOVE_FLAG_IN_AIR)) {
            Player_HandleGroundRunInput(p);
            Player_ApplySlopeGravity(p);
            Player_GroundSpeedToVelocity(p);
            Player_MoveByVelocity(p);
            Player_KeepGroundedOrFall(p);
        } else {
            PlayerAnim_UpdateJumpPhase(p);
            Player_ApplyGravity(p);
            Player_MoveByVelocity(p);
            Player_LevelAirRotation(p);
            Player_AirCollideTerrain(p);
        }
        if ((gStageData.stageState == STAGE_STATE_INTRO) || (gStageData.stageState == STAGE_STATE_WARPING) || (gStageData.stageState == STAGE_STATE_WAIT_START)) {
            p->stateFn = PlayerState_SpawnWait;
        } else {
            if (ACTIVE_PLAY_MODE == GAME_MODE_MP_MULTI_PACK) {
                p->hurtGraceFrames = 120;
            } else {
                p->hurtGraceFrames = 0;
            }

            p->moveState &= ~MOVE_FLAG_IGNORE_INPUT;
            if (p->moveState & MOVE_FLAG_IN_AIR) {
                p->stateFn = Player_EnterSpinFall;
            } else {
                p->stateFn = Player_EnterIdle;
            }
        }
    }
}

void Player_EnterIdle(PlayerActor *p)
{
    s16 slopeQuadrant;
    u16 *unusedPtrA;
    u8 *unusedPtrB;
    u8 *unusedPtrC;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;

    Player_ResizeToStandingHitbox(p);
    if ((p->qSpeedGround != 0) || (slopeQuadrant = (p->rotation + 0x20) & 0xC0, (slopeQuadrant != 0))) {
        Player_EnterWalk(p);
        return;
    }
    p->idleLookTimer = 360;
    p->identityBits.animState = slopeQuadrant;
    p->identityBits.grindRailId = 0;
    PlayerBoost_Cancel(p);
    p->stateFn = PlayerState_Idle;
    PlayerState_Idle(p);
}

void PlayerState_Idle(PlayerActor *p)
{
    PlayerActor *partner = PLAYER_FROM_SLOT_A(PLAYER_SLOT_B);

    if (((p->moveState & (MOVE_FLAG_EXITING_ACT | MOVE_FLAG_ON_ENTITY | MOVE_FLAG_IN_AIR)) != MOVE_FLAG_EXITING_ACT) && !PlayerTag_HandleChargeInput(p) && !Player_TryCrouchOrRoll(p) && !Player_TryLookUp(p) && !Player_TryGroundAttack(p)) {
        Player_CheckLedgeBalance(p);
        Player_HandleGroundRunInput(p);

        if (!Player_TryJump(p)) {
            Player_ApplySlopeGravity(p);
            PlayerAnim_TriggerIdleWait(p);

            if (!Player_EnforceStageBounds(p)) {
                Player_GroundSpeedToVelocity(p);
                Player_MoveByVelocity(p);
                Player_KeepGroundedOrFall(p);
                Player_SlipOnSteepSlope(p);

                if (!Player_EnforceStageBounds(p)) {
                    if (p->qSpeedGround != 0) {
                        p->stateFn = Player_EnterWalk;
                        return;
                    }

                    if (((p->identityBits.inputSource == 2) && (p->identityBits.character == CHARACTER_AMY))
                        && ((partner->identityBits.character == CHARACTER_SONIC) && (p->identityBits.animState == PAS_IDLE))) {
                        p->identityBits.animState = PAS_AMY_IDLE_WITH_SONIC;
                    }
                }
            }
        }
    }
}

void Player_EnterWalk(PlayerActor *p)
{
    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);

    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;

    Player_ResizeToStandingHitbox(p);
    p->identityBits.animState = PAS_RUN;
    p->dustSpawnCounter = 0;
    p->idleLookTimer = 0;
    p->identityBits.grindRailId = 0;
    p->stateFn = PlayerState_Walk;
    PlayerState_Walk(p);
}

void PlayerState_Walk(PlayerActor *p)
{
    PlayerActor *partner = PLAYER_FROM_SLOT_A(PLAYER_SLOT_B);

    if (((p->moveState & (MOVE_FLAG_EXITING_ACT | MOVE_FLAG_ON_ENTITY | MOVE_FLAG_IN_AIR)) != MOVE_FLAG_EXITING_ACT) && !PlayerTag_HandleChargeInput(p)
        && !Player_TryCrouchOrRoll(p) && !Player_TryGroundAttack(p)) {
        Player_CheckLedgeBalance(p);
        Player_HandleGroundRunInput(p);

        if (!Player_TryJump(p)) {
            Player_ApplySlopeGravity(p);

            if (!Player_EnforceStageBounds(p)) {
                Player_GroundSpeedToVelocity(p);
                Player_MoveByVelocity(p);
                Player_KeepGroundedOrFall(p);
                Player_SlipOnSteepSlope(p);
                PlayerFx_UpdateBrakeDust(p);

                if ((p->qSpeedGround == 0) && !((p->rotation + 0x20) & 0xC0)) {
                    {
                        if (p->idleLookTimer < 10) {
                            p->idleLookTimer++;
                        } else {
                            p->stateFn = Player_EnterIdle;
                            return;
                        }
                    }
                } else {
                    p->idleLookTimer = 0;
                }

                if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
                    if (((p->identityBits.inputSource == 2) && (p->identityBits.character == CHARACTER_AMY))
                        && ((partner->identityBits.character == CHARACTER_SONIC) && (p->identityBits.animState == PAS_RUN))) {
                        p->identityBits.animState = PAS_AMY_RUN_WITH_SONIC;
                    }
                }
            }
        }
    }
}

void PlayerTag_EnterBoostWalk(PlayerActor *p)
{
    if (p->moveState & MOVE_FLAG_IN_AIR) {
        p->rotation = 0;
    }

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;

    Player_ResizeToStandingHitbox(p);

    p->moveState |= (MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED);
    p->identityBits.animState = PAS_RUN;

    p->dustSpawnCounter = 0;
    p->idleLookTimer = 30;
    p->identityBits.grindRailId = 0;
    p->stateFn = PlayerState_Walk;
    PlayerState_Walk(p);
}

void PlayerTag_StateBoostWalkTimed(PlayerActor *p)
{
    if (!PlayerTag_HandleChargeInput(p) && !Player_TryCrouchOrRoll(p) && !Player_TryGroundAttack(p)) {
        Player_HandleGroundRunInput(p);

        if (!Player_TryJump(p)) {
            Player_ApplySlopeGravity(p);
            if (!Player_EnforceStageBounds(p)) {
                Player_GroundSpeedToVelocity(p);
                Player_MoveByVelocity(p);
                Player_KeepGroundedOrFall(p);
                Player_SlipOnSteepSlope(p);

                if (--p->idleLookTimer == 0) {
                    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED);
                    Player_EnterWalk(p);
                }
            }
        }
    }
}

void Player_HandleGroundRunInput(PlayerActor *p)
{
    s16 unusedValue;
    s16 anim;
    s16 pushAnim;
    s8 unusedSigned;
    s8 moveAnim;

    moveAnim = -1;
    if ((p->controlLockTimer == 0) && (DPAD_SIDEWAYS & p->heldKeys) != 0) {
        if (p->qSpeedGround > 0) {
            if (DPAD_RIGHT & p->heldKeys) {
                Player_AccelerateOnGround(p, 0);
            } else {
                moveAnim = Player_BrakeOnGround(p, 0);
            }
        } else if (p->qSpeedGround < 0) {
            if (DPAD_LEFT & p->heldKeys) {
                Player_AccelerateOnGround(p, 1);
            } else {
                moveAnim = Player_BrakeOnGround(p, 1);
            }
        } else {
            moveAnim = Player_StartMovingFromRest(p);
        }
    } else {
        moveAnim = Player_ApplyGroundFriction(p);
    }
    if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
        if (MOVE_FLAG_TAG_ACTION_CHARGED & p->moveState) {
            if (p->identityBits.stateStep > 3U) {
                p->qSpeedGround = Q(7);
                if (p->moveState & MOVE_FLAG_FACING_LEFT) {
                    p->qSpeedGround = -p->qSpeedGround;
                }
                p->identityBits.stateStep = 3;
            }

            switch (moveAnim) {
                case 16:
                case 17:
                    moveAnim = 0x12;
                    break;
                case 0:
                    moveAnim = 3;
                    break;
                case 8:
                    moveAnim = 9;
                    break;
            }
        }

        if (moveAnim != -1) {
            p->identityBits.animState = moveAnim;
        }
    }
    Player_CollideGroundWalls(p);
    if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
        if ((((MOVE_FLAG_PUSHING | MOVE_FLAG_IN_AIR) & p->moveState) == MOVE_FLAG_PUSHING) && !((p->rotation + 0x20) & 0xC0)) {
            if (((DPAD_RIGHT & p->heldKeys) && !(DPAD_RIGHT & p->newKeys))
                || ((DPAD_LEFT & p->heldKeys) && !(DPAD_LEFT & p->newKeys))) {
                if (!(MOVE_FLAG_TAG_ACTION_CHARGED & p->moveState)) {
                    pushAnim = 0x21;
                    p->identityBits.animState = pushAnim;
                }
            } else {
                pushAnim = 0;
                p->identityBits.animState = pushAnim;
            }
        } else {
            anim = p->identityBits.animState;
            if ((anim != PAS_IDLE) && (anim != PAS_BRAKE_FAST) && (anim != PAS_BRAKE) && (anim != PAS_TAG_ACTION_IDLE) && (anim != PAS_TAG_ACTION_TURN) && (anim != PAS_TAG_ACTION_BRAKE_TURN) && (anim != PAS_TAG_ACTION_BRAKE)) {
                if (MOVE_FLAG_TAG_ACTION_CHARGED & p->moveState) {
                    p->identityBits.animState = PAS_TAG_ACTION_RUN;
                } else {
                    p->identityBits.animState = PAS_RUN;
                }
            }
        }
        if (p->moveStateSnapshot & 0x40) {
            p->moveState = (~MOVE_FLAG_PUSHING) & p->moveState;
        }
    }
}

// TODO: Fake-match!
void Player_AccelerateOnGround(PlayerActor *p, u16 toLeft)
{
    s16 dirSpeed;
#ifndef NON_MATCHING
    register s32 toLeftShifted asm("r0");
#else
    s32 toLeftShifted;
#endif
    s32 leftFlag;
    s32 accel;

    accel = p->qAcceleration;
    if (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
        p->identityBits.animState = PAS_TAG_ACTION_RUN;
    } else {
        p->identityBits.animState = PAS_RUN;
    }

    toLeftShifted = toLeft << 0x10;
    leftFlag = toLeftShifted;
#ifndef NON_MATCHING
    asm("" ::"r"(toLeftShifted));
#endif
    if (leftFlag == 0) {
        dirSpeed = +p->qSpeedGround;
    } else {
        dirSpeed = -p->qSpeedGround;
    }

    if (dirSpeed < p->qTopSpeed) {
        dirSpeed += accel;
        if (dirSpeed > p->qTopSpeed) {
            dirSpeed = (u16)p->qTopSpeed;
        }
    } else {
        p->boostGauge += accel;
    }
    if (leftFlag == 0) {
        p->qSpeedGround = +dirSpeed;
        p->moveState &= ~MOVE_FLAG_FACING_LEFT;
    } else {
        p->qSpeedGround = -dirSpeed;
        p->moveState |= MOVE_FLAG_FACING_LEFT;
    }
}

s8 Player_BrakeOnGround(PlayerActor *p, s32 unused)
{
    s16 unusedValueA;
    s16 unusedValueB;
    s32 unusedWide;
    u16 curAnim;
    u16 unusedAnim;
    s16 brakedSpeed;
    u8 result;
    void (*unusedCallback)(PlayerActor * p);
    s16 qSpeed;

    result = 0xFF;
    qSpeed = ABS(p->qSpeedGround);
    brakedSpeed = qSpeed - p->qBrakeDeceleration;
    curAnim = p->identityBits.animState;
    if (curAnim >= PAS_BRAKE && curAnim <= PAS_TAG_ACTION_BRAKE) {
        result = (u8)curAnim;
    } else {
        if (brakedSpeed >= 512) {
            if (p->identityBits.stateStep > 3U) {
                result = 0x11;
            } else {
                if (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
                    result = 0x12;
                } else {
                    result = 0x10;
                }
            }

            PlayerSfx_StartOrKeep(p, SFX_STOPPING);
        }
    }

    if (brakedSpeed > 0 && brakedSpeed < 512) {
        if ((((p->qSpeedGround < 0)) && (MOVE_FLAG_FACING_LEFT & p->moveState)) || ((p->qSpeedGround > 0) && !(MOVE_FLAG_FACING_LEFT & p->moveState))) {
            if ((ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) && (MOVE_FLAG_TAG_ACTION_CHARGED & p->moveState)) {
                p->stateFn = Player_EnterTagChargedTurnAround;
            } else {
                p->stateFn = Player_EnterTurnAround;
            }
        }
    }
    if (p->qSpeedGround < 0) {
        brakedSpeed = -brakedSpeed;
    }
    p->qSpeedGround = (s16)brakedSpeed;

    return result;
}

u8 Player_ApplyGroundFriction(PlayerActor *p)
{
    s16 qSpeed;

    if ((p->qSpeedGround == 0) && !((p->rotation + 0x20) & 0xC0)) {
        return 0U;
    }

    qSpeed = ABS(p->qSpeedGround);

    qSpeed -= 8;
    if (qSpeed < 0) {
        if (((p->rotation + 0x20) & 0xC0) == 0) {
            p->qSpeedGround = 0;
            p->idleLookTimer = 360;
            return 0U;
        }
    }

    if (p->qSpeedGround < 0) {
        qSpeed = -qSpeed;
    }
    p->qSpeedGround = qSpeed;
    return 8U;
}

s8 Player_StartMovingFromRest(PlayerActor *p)
{
    s8 result;
    s32 accel;
    u32 unusedFlags;
    void (*unusedCallback)(PlayerActor * p);

    accel = p->qAcceleration;
    if ((MOVE_FLAG_FACING_LEFT & p->moveState) != ((DPAD_RIGHT & p->heldKeys) >> 4)) {
        if (MOVE_FLAG_FACING_LEFT & p->moveState) {
            p->qSpeedGround = p->qSpeedGround - accel;
        } else {
            p->qSpeedGround = p->qSpeedGround + accel;
        }
        result = 8;

        Player_ResizeToStandingHitbox(p);
    } else {
        if (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
            p->stateFn = Player_EnterTagChargedTurnAround;
        } else {
            p->stateFn = Player_EnterTurnAround;
        }

        result = 8;
    }

    return result;
}

void Player_EnterGoalReached(PlayerActor *p)
{
    u32 unusedFlags;
    u8 *unusedPtr;
    u32 airborneFlag = ((-((s32)p->moveState & MOVE_FLAG_IN_AIR)) >> 31) & 4;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState &= ~MOVE_FLAG_OBJECT_CONTROLLED;
    p->moveState |= (MOVE_FLAG_IGNORE_INPUT | MOVE_FLAG_EXITING_ACT);
    p->moveState |= airborneFlag;
    p->goalPoseDelay = 0x78;
    gStageData.stageState = STAGE_STATE_FINISHED;
    Player_ResizeToStandingHitbox(p);
    p->identityBits.grindRailId = 0;
    PlayerTag_AbortCharge(p);
    PlayerTag_AbortCharge(PLAYER_FROM_SLOT_A(PLAYER_SLOT_B));
    PlayerBoost_Cancel(p);
    p->moveState &= ~MOVE_FLAG_GRAVITY_FLIPPED;
    p->stateFn = PlayerState_GoalAutoWalk;
    PlayerState_GoalAutoWalk(p);
}

void PlayerState_GoalAutoWalk(PlayerActor *p)
{
    s32 minScreenX;
    s32 maxScreenX;
    s16 screenX = I(p->qWorldX) - gCameraState.x;

    if ((uintptr_t)p < (uintptr_t)PLAYER_FROM_SLOT_A(PLAYER_SLOT_B)) {
        maxScreenX = 0x96;
        minScreenX = 0x82;
    } else {
        maxScreenX = 0x6E;
        minScreenX = 0x5A;
    }

    if ((s32)screenX < minScreenX) {
        p->newKeys = DPAD_RIGHT;
        p->heldKeys = DPAD_RIGHT;
    } else if ((s32)screenX > maxScreenX) {
        p->heldKeys = DPAD_LEFT;
        p->newKeys = DPAD_LEFT;
    } else {
        p->heldKeys = 0;
        p->newKeys = 0;
        if (!(p->moveState & MOVE_FLAG_IN_AIR)) {
            if (p->qSpeedGround == 0) {
                p->identityBits.animState = PAS_IDLE;
            }
        }
    }
    if ((Player_EnforceStageBounds(p) << 0x10) == 0) {
        if (!(p->moveState & MOVE_FLAG_IN_AIR)) {
            Player_HandleGroundRunInput(p);
            Player_ApplySlopeGravity(p);
            Player_GroundSpeedToVelocity(p);
            Player_MoveByVelocity(p);
            Player_KeepGroundedOrFall(p);
            p->identityBits.animState = PAS_RUN;
        } else {
            Player_ApplyAirSteering(p);
            Player_ApplyGravity(p);
            Player_MoveByVelocity(p);
            Player_LevelAirRotation(p);
            Player_AirCollideTerrain(p);
            p->identityBits.animState = PAS_FALL;
            if (!(p->moveState & MOVE_FLAG_IN_AIR)) {
                p->identityBits.animState = PAS_RUN;
                PlayerFlight_StopLoopSfx(p);
            }
        }
        p->stateFn = PlayerState_GoalAutoWalk;
    }
}

void Player_EnterGoalReachedRemote(PlayerActor *p)
{
    u32 unusedFlags;
    u8 *unusedPtr;
    u32 airborneFlag = ((-((s32)p->moveState & MOVE_FLAG_IN_AIR)) >> 31) & 4;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState &= ~MOVE_FLAG_OBJECT_CONTROLLED;
    p->moveState |= (MOVE_FLAG_IGNORE_INPUT | MOVE_FLAG_EXITING_ACT);
    p->moveState |= airborneFlag;
    PlayerTag_AbortCharge(p);
    PlayerTag_AbortCharge(PLAYER_FROM_SLOT_A(PLAYER_SLOT_B));
    PlayerBoost_Cancel(p);
    p->moveState &= ~MOVE_FLAG_GRAVITY_FLIPPED;
    gStageData.stageState = STAGE_STATE_FINISHED;
    p->goalPoseDelay = 0x78;
    Player_ResizeToStandingHitbox(p);
    p->stateFn = PlayerState_GoalCoast;
    PlayerState_GoalCoast(p);
}

void Player_EnterGoalVictoryPose(PlayerActor *p)
{
    u16 clearVoices[PLAYABLE_COUNT][2] = {
        [CHARACTER_SONIC] = { 0x268, 0x268 },    [CHARACTER_CREAM] = { 0x27B, 0x27B }, [CHARACTER_TAILS] = { 0x26C, 0x26D },
        [CHARACTER_KNUCKLES] = { 0x271, 0x273 }, [CHARACTER_AMY] = { 0x277, 0x277 },
    };
    s16 *unusedPtrA;
    s16 unusedValue;
    u8 *unusedPtrB;
    u8 recordActIndex;
#ifndef NON_MATCHING
    register s32 resultBits asm("r1");
    register u32 gameMode asm("r2");
#else
    s32 resultBits;
    u32 gameMode;
#endif
    u16 time;
    StageSession *pStageData;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    PlayerTag_AbortCharge(p);
    PlayerTag_AbortCharge(PLAYER_FROM_SLOT_A(PLAYER_SLOT_B));
    PlayerBoost_Cancel(p);
    p->moveState &= ~MOVE_FLAG_GRAVITY_FLIPPED;
    p->shieldFlags = 0;
    p->displayedShield = 0;
    p->moveState &= ~MOVE_FLAG_ON_ENTITY;
    p->touchedSprite = NULL;
    p->qLookShiftY = -0x320;
    if (p->identityBits.inputSource == 2) {
        p->qWorldX = Q(gCameraState.x + 100);
        p->qWorldY = Q(gCameraState.y + 120);
        p->layer = gPlayers[p->identityBits.partnerIndex].layer;
    }

    gameMode = ACTIVE_PLAY_MODE;
    if (gameMode == GAME_MODE_MP_MULTI_PACK) {
        resultBits = gStageData.vsOutcomes;
        resultBits >>= (gStageData.playerIndex * 2);
        resultBits &= 3;
        if (resultBits == 0) {
            p->identityBits.animState = PAS_STAGE_CLEAR_GOLD;
        } else {
            p->identityBits.animState = gameMode;
        }
    } else if ((gStageData.stageClock <= kGameMedalTimeThresholds[gStageData.mapId][0]) && (gStageData.hadTimeOver == 0)) {
        p->identityBits.animState = PAS_STAGE_CLEAR_GOLD;
        PlayerSfx_Start(p, clearVoices[p->identityBits.character][1]);
    } else {
        p->identityBits.animState = PAS_STAGE_CLEAR;
        PlayerSfx_Start(p, clearVoices[p->identityBits.character][0]);
    }

    if ((ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) && (p->identityBits.character == CHARACTER_CREAM)) {
        if ((ACTIVE_PLAY_MODE != GAME_MODE_MP_MULTI_PACK) || (p->identityBits.animState == PAS_STAGE_CLEAR_GOLD)) {
            p->moveState &= ~MOVE_FLAG_FACING_LEFT;
            if (p->identityBits.animState == PAS_STAGE_CLEAR) {
                Cheese_RequestAction(6U, p);
            } else {
                Cheese_RequestAction(7U, p);
            }
        }
    }
    if (ACTIVE_PLAY_MODE == GAME_MODE_MP_MULTI_PACK) {
        p->idleLookTimer = 30;
        p->stateFn = PlayerState_GoalVictoryPose;
        PlayerState_GoalVictoryPose(p);
        return;
    }
    MusManager_StopAndSuspend();
    if (ACTIVE_PLAY_MODE == PLAY_MODE_TIME_TRIAL || ACTIVE_PLAY_MODE == PLAY_MODE_BOSS_TIME_TRIAL) {
        u8 zone = gStageData.zone;
        if (gStageData.act == 7) {
            recordActIndex = 3;
        } else {
            recordActIndex = gStageData.act - 3;
        }

        if (ACTIVE_SAVE_PTR->bestTimes.entries[zone][recordActIndex][0].time > gStageData.stageClock) {
            StageAudio_PlaySong(BGM_TIME_ATTACK_CLEAR_2);
        } else {
            StageAudio_PlaySong(BGM_TIME_ATTACK_CLEAR_1);
        }
    } else if (gStageData.zone == 7) {
        StageAudio_PlaySong(BGM_FINAL_CLEAR);
    } else {
        u8 map = gStageData.mapId;
        if ((gStageData.stageClock <= kGameMedalTimeThresholds[map][0]) && (gStageData.hadTimeOver == 0)) {
            StageAudio_PlaySong(BGM_STAGE_CLEAR_GOLD);
        } else {
            StageAudio_PlaySong(BGM_STAGE_CLEAR);
        }
    }
    p->idleLookTimer = 30;
    p->stateFn = PlayerState_GoalVictoryPose;
    PlayerState_GoalVictoryPose(p);
}

void Player_EnterGoalRunOffRight(PlayerActor *p)
{
    u32 unusedFlags;
    u8 *unusedPtr;
    u32 airborneFlag;
    PlayerTag_AbortCharge(p);
    airborneFlag = ((-((s32)p->moveState & MOVE_FLAG_IN_AIR)) >> 31) & 4;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState |= (MOVE_FLAG_IGNORE_INPUT | MOVE_FLAG_EXITING_ACT);
    p->moveState |= airborneFlag;
    p->moveState &= ~MOVE_FLAG_FACING_LEFT;
    gStageData.stageState = STAGE_STATE_FINISHED;
    Player_ResizeToStandingHitbox(p);
    p->stateFn = PlayerState_GoalRunOffRight;
    PlayerState_GoalRunOffRight(p);
}

void PlayerState_GoalRunOffRight(PlayerActor *p)
{
    p->heldKeys = DPAD_RIGHT;
    p->newKeys = DPAD_RIGHT;

    if (!(p->moveState & MOVE_FLAG_IN_AIR)) {
        Player_HandleGroundRunInput(p);
        Player_ApplySlopeGravity(p);
        Player_GroundSpeedToVelocity(p);
        Player_MoveByVelocity(p);
        Player_KeepGroundedOrFall(p);
    } else {
        Player_ApplyAirSteering(p);
        Player_ApplyGravity(p);
        Player_MoveByVelocity(p);
        Player_LevelAirRotation(p);
        Player_AirCollideTerrain(p);
        p->identityBits.animState = PAS_FALL;

        if (!(p->moveState & MOVE_FLAG_IN_AIR)) {
            p->identityBits.animState = PAS_RUN;
            PlayerFlight_StopLoopSfx(p);
        }
    }

    p->stateFn = PlayerState_GoalRunOffRight;
}

void Player_EnterSpinJump(PlayerActor *p)
{
    s32 jumpSpeed;
    u32 rollJumpLock = ((-((s32)p->moveState & MOVE_FLAG_SPINNING)) >> 31) & 8;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState |= MOVE_FLAGS_JUMPING;
    p->moveState |= rollJumpLock;
    p->moveState &= ~MOVE_FLAG_ON_ENTITY;
    Player_SetCurledHitbox(p);

    if (ABS(p->qSpeedAirX) < 0x140) {
        p->identityBits.animState = PAS_SPIN_JUMP_SLOW;
    } else {
        p->identityBits.animState = PAS_SPIN_JUMP_FAST;
    }

    if (p->moveState & MOVE_FLAG_UNDERWATER) {
        jumpSpeed = 0x2A0;
    } else {
        jumpSpeed = 0x4E0;
    }
    Player_ApplyJumpImpulse(p, jumpSpeed);
    p->stateFn = PlayerState_SpinJumpRise;
    PlayerState_SpinJumpRise(p);
}

void Player_EnterUncurledJump(PlayerActor *p)
{
    s16 unusedSpeedA;
    s16 unusedSpeedB;
    s32 jumpSpeed;
    u32 unusedFlags;
    u8 *unusedPtr;
    u32 rollJumpLock = ((-((s32)p->moveState & MOVE_FLAG_SPINNING)) >> 31) & 8;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState |= MOVE_FLAG_IN_AIR;
    p->moveState |= rollJumpLock;
    Player_ResizeToStandingHitbox(p);

    p->identityBits.animState = PAS_JUMP;

    if (p->moveState & MOVE_FLAG_UNDERWATER) {
        jumpSpeed = 0x2A0;
    } else {
        jumpSpeed = 0x4E0;
    }
    Player_ApplyJumpImpulse(p, jumpSpeed);
    p->stateFn = PlayerState_UncurledJumpRise;
    PlayerState_UncurledJumpRise(p);
}

void Player_ApplyJumpImpulse(PlayerActor *p, s32 jumpSpeed)
{
    PlayerDrawBlock *playerSprite;
    u8 launchAngle;

    launchAngle = p->rotation - 0x40;
    p->qSpeedAirX += I(jumpSpeed * (COS_AS_Q8(launchAngle * 4)));
    p->qSpeedAirY += I(jumpSpeed * (SIN_AS_Q8(launchAngle * 4)));
    p->identityBits.launchedIntoAir = 0;
    PlayerSfx_StartOrKeep(p, SFX_JUMP);

    playerSprite = p->bodyDraw;
    playerSprite->s.frameFlags &= ~0x4000;
}

void Player_StartAirCurl(PlayerActor *p)
{
    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState |= MOVE_FLAGS_JUMPING;
    Player_ResizeToCurledHitbox(p);

    if (ABS(p->qSpeedAirX) < Q(1.25)) {
        p->identityBits.animState = PAS_SPIN_JUMP_SLOW;
    } else {
        p->identityBits.animState = PAS_SPIN_JUMP_FAST;
    }

    {
        PlayerDrawBlock *playerSprite = p->bodyDraw;
        playerSprite->s.frameFlags &= ~0x4000;
    }
    PlayerSfx_Start(p, SFX_AIR_ATTACK);
    p->stateFn = PlayerState_SpinJumpRise;
    PlayerState_SpinJumpRise(p);
}

void PlayerState_UncurledJumpRise(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    s16 jumpCutSpeed;
    s16 unusedValue;
    u16 unusedAnim;
    u32 unusedFlags;

    jumpCutSpeed = -Q(3);
    if (p->moveState & MOVE_FLAG_UNDERWATER) {
        jumpCutSpeed = -Q(1.5);
    }
    if ((Player_TryAirAction(p) == 0) && ((PlayerTag_HandleChargeInput(p) << 0x10) == 0)) {
        if ((p->qSpeedAirY < jumpCutSpeed) && !(p->heldKeys & gStageData.padLayout.keyJump)) {
            p->qSpeedAirY = jumpCutSpeed;
            p->stateFn = PlayerState_UncurledJumpAirborne;
        } else if (p->qSpeedAirY > 0) {
            p->stateFn = PlayerState_UncurledJumpAirborne;
        }

        if ((p->identityBits.animPattern == 0) && (p->qSpeedAirY >= 0)) {
            p->identityBits.animPattern = 1;
        } else if (p->identityBits.animPattern == 1) {
            bodySprite = p->bodyDraw;
            if (bodySprite->s.frameFlags & 0x4000) {
                bodySprite->s.frameFlags &= ~0x4000;
                p->identityBits.animPattern = 2;
            }
        }
        Player_UpdateAirMotion(p);
    }
}

void PlayerKnuckles_StartClimbJumpOff(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    u8 *unusedPtr;
    void (*unusedCallback)(PlayerActor * p);

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;
    p->moveState ^= MOVE_FLAG_FACING_LEFT;
    p->rotation = 0;
    p->qSpeedAirX = +Q(3);
    p->qSpeedAirY = -Q(2.625);

    if (p->moveState & MOVE_FLAG_FACING_LEFT) {
        p->qSpeedAirX = -p->qSpeedAirX;
    }

    if (p->teamAbilities & 0x40) {
        p->moveState |= MOVE_FLAGS_JUMPING;
        Player_SetCurledHitbox(p);
        p->identityBits.animState = PAS_SPIN_JUMP_FAST;
        p->stateFn = PlayerState_SpinJumpAirborne;
    } else {
        p->moveState |= MOVE_FLAG_IN_AIR;
        Player_SetStandingHitbox(p);
        p->identityBits.animState = PAS_JUMP;
        p->stateFn = PlayerState_UncurledJumpAirborne;
    }
}

void PlayerState_Airborne(PlayerActor *);

void PlayerGimmick_JumpOffGrindRail(PlayerActor *p)
{
    PlayerDrawBlock *playerSprite;
    u8 v;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;

    p->moveState |= MOVE_FLAG_IN_AIR;
    Player_SetStandingHitbox(p);
    p->identityBits.animState = PAS_LAUNCH_FORWARD;
    playerSprite = p->bodyDraw;
    playerSprite->s.frameFlags &= ~0x4000;
    v = p->rotation - 0x40;
    p->qSpeedAirX += ((COS_AS_Q8(v * 4) * 39) >> 3);
    p->qSpeedAirY += ((SIN_AS_Q8(v * 4) * 39) >> 3);

    p->identityBits.launchedIntoAir = 1;
    p->stateFn = PlayerState_Airborne;
    PlayerState_Airborne(p);
}

void PlayerGimmick_JumpOffGrindRailWithAmy(PlayerActor *p)
{
    PlayerDrawBlock *playerSprite;
    u8 v;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;

    p->moveState |= MOVE_FLAG_IN_AIR;
    Player_SetStandingHitbox(p);
    p->identityBits.animState = PAS_SONIC_GRIND_WITH_AMY_EXIT;
    playerSprite = p->bodyDraw;
    playerSprite->s.frameFlags &= ~0x4000;
    v = p->rotation - 0x40;
    p->qSpeedAirX += ((COS_AS_Q8(v * 4) * 39) >> 3);
    p->qSpeedAirY += ((SIN_AS_Q8(v * 4) * 39) >> 3);

    p->identityBits.launchedIntoAir = 1;
    p->stateFn = PlayerState_Airborne;
    PlayerState_Airborne(p);
}

void PlayerGimmick_LaunchFromIceSlide(PlayerActor *p)
{
    PlayerDrawBlock *playerSprite;
    s16 unusedSpeedA;
    s16 unusedSpeedB;
    s32 unusedSpeedC;
    u32 unusedFlags;
    u8 *unusedPtr;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState |= MOVE_FLAG_IN_AIR;
    Player_SetStandingHitbox(p);
    p->identityBits.launchedIntoAir = 1;

    p->identityBits.animState = PAS_LAUNCH_FORWARD;
    playerSprite = p->bodyDraw;
    playerSprite->s.frameFlags &= ~0x4000;

    if (p->qSpeedAirX < Q(0.00)) {
        p->qSpeedAirX = -Q(5);
    } else {
        p->qSpeedAirX = +Q(5);
    }
    p->qSpeedAirY = -Q(7);

    p->qWorldX += p->qSpeedAirX;
    p->qWorldY += p->qSpeedAirY;

    p->stateFn = PlayerState_Airborne;
    PlayerState_Airborne(p);
}

void Player_EnterForcedSpinJump(PlayerActor *p)
{
    PlayerDrawBlock *playerSprite;
    s16 unusedSpeedA;
    s16 unusedSpeedB;
    s32 unusedSpeedC;
    s32 jumpSpeed;
    u32 unusedFlags;
    u8 *unusedPtr;
    u8 v;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState |= MOVE_FLAGS_JUMPING;
    Player_SetCurledHitbox(p);

    if (ABS(p->qSpeedAirX) < 0x140) {
        p->identityBits.animState = PAS_SPIN_JUMP_SLOW;
    } else {
        p->identityBits.animState = PAS_SPIN_JUMP_FAST;
    }

    if (p->moveState & MOVE_FLAG_UNDERWATER) {
        jumpSpeed = 0x2A0;
    } else {
        jumpSpeed = 0x4E0;
    }

    playerSprite = p->bodyDraw;
    playerSprite->s.frameFlags &= ~0x4000;
    v = p->rotation - 0x40;
    p->qSpeedAirX += ((COS_AS_Q8(v * 4) * jumpSpeed) >> 8);
    p->qSpeedAirY += ((SIN_AS_Q8(v * 4) * jumpSpeed) >> 8);
    p->stateFn = PlayerState_Airborne;
    PlayerState_Airborne(p);
}

void Player_EnterItemBoxRebound(PlayerActor *p)
{
    PlayerDrawBlock *playerSprite;
    s16 unusedSpeedA;
    s16 unusedSpeedB;
    s32 unusedSpeedC;
    s32 jumpSpeed;
    u32 unusedFlags;
    u8 *unusedPtr;
    u8 v;
    s32 qSpeed;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState |= MOVE_FLAGS_JUMPING;
    Player_SetCurledHitbox(p);

    if (ABS(p->qSpeedAirX) < 0x140) {
        p->identityBits.animState = PAS_SPIN_JUMP_SLOW;
    } else {
        p->identityBits.animState = PAS_SPIN_JUMP_FAST;
    }

    if (p->moveState & MOVE_FLAG_UNDERWATER) {
        jumpSpeed = 0x2A0;
    } else {
        jumpSpeed = 0x4E0;
    }

    playerSprite = p->bodyDraw;
    playerSprite->s.frameFlags &= ~0x4000;
    v = p->rotation - 0x40;
    p->qSpeedAirX += ((COS_AS_Q8(v * 4) * jumpSpeed) >> 8);
    p->qSpeedAirY += ((SIN_AS_Q8(v * 4) * jumpSpeed) >> 8);
    p->qSpeedAirY >>= 2;
    p->qSpeedAirY += p->qSpeedAirY >> 2;
    p->stateFn = PlayerState_Airborne;
    PlayerState_Airborne(p);
}

void Player_EnterSpinAirborne(PlayerActor *p)
{
    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState |= MOVE_FLAGS_JUMPING;
    Player_ResizeToCurledHitbox(p);

    if (ABS(p->qSpeedAirX) < Q(1.25)) {
        p->identityBits.animState = PAS_SPIN_JUMP_SLOW;
    } else {
        p->identityBits.animState = PAS_SPIN_JUMP_FAST;
    }

    {
        PlayerDrawBlock *playerSprite = p->bodyDraw;
        playerSprite->s.frameFlags &= ~0x4000;
    }

    p->stateFn = PlayerState_AirborneNoTagCharge;
    PlayerState_AirborneNoTagCharge(p);
}

void Player_EnterSurfaceLaunchUp(PlayerActor *p)
{
    PlayerDrawBlock *playerSprite;
    s16 unusedSpeedA;
    s16 unusedSpeedB;
    s32 unusedSpeedC;
    s32 jumpSpeed;
    u32 unusedFlags;
    u8 *unusedPtr;
    u8 v;
    s32 qSpeed;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState &= ~MOVE_FLAG_ON_ENTITY;
    p->moveState |= MOVE_FLAG_IN_AIR;
    Player_ResizeToStandingHitbox(p);

    p->identityBits.animState = PAS_JUMP;

    if (p->moveState & MOVE_FLAG_UNDERWATER) {
        jumpSpeed = 0x2A0;
    } else {
        jumpSpeed = 0x4E0;
    }

    v = p->rotation - 0x40;
    p->qSpeedAirX += ((COS_AS_Q8(v * 4) * jumpSpeed) >> 8);
    p->qSpeedAirY += ((SIN_AS_Q8(v * 4) * jumpSpeed) >> 8);
    playerSprite = p->bodyDraw;
    playerSprite->s.frameFlags &= ~0x4000;
    p->stateFn = PlayerState_LaunchUpAirborne;
    PlayerState_LaunchUpAirborne(p);
}

void PlayerState_LaunchUpAirborne(PlayerActor *p)
{
    PlayerDrawBlock *unusedSprite;
    u16 unusedValue;
    u16 unusedPhase;
    u32 unusedFlags;

    if (!PlayerTag_HandleChargeInput(p)) {
        if ((p->identityBits.animPattern == 0) && ((s32)p->qSpeedAirY >= 0)) {
            unusedPhase = 1;
            p->identityBits.animPattern = 1;
        } else if (p->identityBits.animPattern == 1) {
            if (0x4000 & p->bodyDraw->s.frameFlags) {
                p->bodyDraw->s.frameFlags &= ~0x4000;
                p->identityBits.animPattern = 2;
            }
        }
        Player_ApplyAirSteering(p);

        if (!Player_EnforceStageBounds(p)) {
            Player_ApplyGravity(p);
            Player_MoveByVelocity(p);
            Player_LevelAirRotation(p);
            Player_AirCollideTerrain(p);
            Player_LandOnObjectIfStanding(p);
        }
    }
}

void PlayerGimmick_JumpInWaterfall(PlayerActor *p)
{
    PlayerDrawBlock *playerSprite;
    s16 unusedSpeedA;
    s16 unusedSpeedB;
    s32 unusedSpeedC;
    s32 jumpSpeed;
    u32 unusedFlags;
    u8 *unusedPtr;
    u8 v;
    s32 qSpeed;
    s32 theta;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState &= ~MOVE_FLAG_ON_ENTITY;
    p->moveState |= MOVE_FLAG_IN_AIR;
    Player_ResizeToStandingHitbox(p);

    p->identityBits.animState = PAS_ROLL;

    theta = 768;
    jumpSpeed = 0x4E0;
    p->qSpeedAirX += ((COS_AS_Q8(theta) * jumpSpeed) >> 8);
    p->qSpeedAirY += ((SIN_AS_Q8(theta) * jumpSpeed) >> 8);
    playerSprite = p->bodyDraw;
    playerSprite->s.frameFlags &= ~0x4000;
    p->stateFn = PlayerGimmick_StateWaterfallAirborne;
    PlayerGimmick_StateWaterfallAirborne(p);
}

void PlayerGimmick_EnterBouncyBarLaunch(PlayerActor *p)
{
    PlayerDrawBlock *playerSprite;
    s16 unusedSpeedA;
    s16 unusedSpeedB;
    s32 unusedSpeedC;
    s32 unusedJumpSpeed;
    s32 tagChargedFlag;
    u8 v;

    tagChargedFlag = p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState &= ~(MOVE_FLAG_OBJECT_CONTROLLED | MOVE_FLAG_IGNORE_INPUT);

    p->moveState |= (MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_IN_AIR);
    p->moveState |= tagChargedFlag;

    playerSprite = p->bodyDraw;
    playerSprite->s.frameFlags &= ~0x4000;
    p->idleLookTimer = 0xa;

    if (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
        Player_EnterTagChargedAirborne(p);
    } else {
        p->identityBits.animState = PAS_JUMP;
        p->stateFn = PlayerGimmick_StateBouncyBarRise;
        PlayerGimmick_StateBouncyBarRise(p);
    }
}

void PlayerGimmick_StateBouncyBarRise(PlayerActor *p)
{
    if (!PlayerTag_HandleChargeInput(p)) {
        if ((p->identityBits.animPattern == 0) && ((s32)p->qSpeedAirY >= 0)) {
            p->identityBits.animPattern = 1;
        } else if (p->identityBits.animPattern == 1) {
            if (0x4000 & p->bodyDraw->s.frameFlags) {
                p->bodyDraw->s.frameFlags &= ~0x4000;
                p->identityBits.animPattern = 2;
            }
        }
        Player_ApplyAirSteering(p);

        if (!Player_EnforceStageBounds(p)) {
            Player_ApplyGravity(p);
            Player_MoveByVelocity(p);
            Player_LevelAirRotation(p);
            Player_AirCollideTerrain(p);
            Player_LandOnObjectIfStanding(p);

            if (--p->idleLookTimer == 0) {
                p->stateFn = Player_EnterLaunchUp;
            }
        }
    }
}

void Player_EnterLaunchUpUncurled(PlayerActor *p)
{
    PlayerDrawBlock *playerSprite;
    s16 unusedSpeedA;
    s16 unusedSpeedB;
    s32 unusedSpeedC;
    s32 unusedJumpSpeed;
    s32 unusedChargedFlag;
    u8 v;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState &= ~(MOVE_FLAG_OBJECT_CONTROLLED | MOVE_FLAG_IGNORE_INPUT | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAG_SPINNING);

    p->moveState |= (MOVE_FLAG_IN_AIR);

    playerSprite = p->bodyDraw;
    playerSprite->s.frameFlags &= ~0x4000;

    p->identityBits.animState = PAS_JUMP;

    p->stateFn = PlayerState_LaunchUpAirborne;
    PlayerState_LaunchUpAirborne(p);
}

void Player_EnterLaunchUp(PlayerActor *p)
{
    PlayerDrawBlock *playerSprite;
    s32 tagChargedFlag;
    u8 v;

    tagChargedFlag = p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState &= ~(MOVE_FLAG_OBJECT_CONTROLLED | MOVE_FLAG_IGNORE_INPUT);

    p->moveState |= (MOVE_FLAG_IN_AIR);
    p->moveState |= tagChargedFlag;

    playerSprite = p->bodyDraw;
    playerSprite->s.frameFlags &= ~0x4000;

    if (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
        Player_EnterTagChargedAirborne(p);
    } else {
        p->identityBits.animState = PAS_JUMP;
        p->stateFn = PlayerState_LaunchUpAirborne;
        PlayerState_LaunchUpAirborne(p);
    }
}

void Player_EnterLaunchDiagonal(PlayerActor *p)
{
    PlayerDrawBlock *playerSprite;
    s32 tagChargedFlag;
    u8 v;

    tagChargedFlag = p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState &= ~(MOVE_FLAG_OBJECT_CONTROLLED | MOVE_FLAG_IGNORE_INPUT);

    p->moveState |= (MOVE_FLAG_IN_AIR);
    p->moveState |= tagChargedFlag;

    if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
        s32 qSpeed = p->qSpeedAirY;
        p->qSpeedAirY = -qSpeed;
    }

    p->identityBits.launchedIntoAir = 1;
    p->identityBits.animPattern = 0;
    playerSprite = p->bodyDraw;
    playerSprite->s.frameFlags &= ~0x4000;

    if (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
        Player_EnterTagChargedAirborne(p);
    } else {
        p->identityBits.animState = PAS_LAUNCH_FORWARD;
        p->stateFn = PlayerState_AirborneLaunched;
        PlayerState_AirborneLaunched(p);
    }
}

void PlayerGimmick_EnterDashRingSideways(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    u8 *unusedPtr;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;

    p->moveState |= MOVE_FLAG_IN_AIR;
    p->moveState |= (MOVE_FLAG_IGNORE_INPUT | MOVE_FLAG_SPECIAL_LOCOMOTION);
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;
    PlayerTag_AbortCharge(p);
    p->identityBits.animState = PAS_LAUNCH_DASH;
    p->identityBits.animPattern = 0;
    p->stateFn = PlayerState_AirborneLaunched;
    PlayerState_AirborneLaunched(p);
}

void PlayerGimmick_EnterDashRingUp(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    u8 *unusedPtr;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;

    p->moveState |= MOVE_FLAG_IN_AIR;
    p->moveState |= (MOVE_FLAG_IGNORE_INPUT | MOVE_FLAG_SPECIAL_LOCOMOTION);
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;
    PlayerTag_AbortCharge(p);
    p->identityBits.animState = PAS_JUMP;
    p->stateFn = PlayerState_LaunchUpAirborne;
    PlayerState_LaunchUpAirborne(p);
}

void PlayerGimmick_EnterDashRingDown(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    u8 *unusedPtr;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;

    p->moveState |= MOVE_FLAG_IN_AIR;
    p->moveState |= (MOVE_FLAG_IGNORE_INPUT | MOVE_FLAG_SPECIAL_LOCOMOTION);
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;
    PlayerTag_AbortCharge(p);
    p->identityBits.animState = PAS_FALL;
    p->stateFn = PlayerState_AirborneLaunched;
    PlayerState_AirborneLaunched(p);
}

void PlayerGimmick_EnterCapsuleSwitchBounce(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    u8 *unusedPtr;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;

    p->moveState &= ~(MOVE_FLAG_OBJECT_CONTROLLED | MOVE_FLAG_IGNORE_INPUT);
    p->moveState |= MOVE_FLAG_IN_AIR;
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;
    p->identityBits.animState = PAS_CAPSULE_BOUNCE;
    p->stateFn = PlayerState_AirborneLaunched;
    PlayerState_AirborneLaunched(p);
}

void Player_StartUpTrickSonicAmy(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    s16 unusedSpeed;
    s32 trickSpeed;
    u32 unusedFlags;
    u8 *unusedPtr;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;

    p->moveState = (p->moveState & ~MOVE_FLAG_ON_ENTITY) | MOVE_FLAG_IN_AIR;
    Player_ResizeToStandingHitbox(p);
    switch (p->identityBits.character) {
        case CHARACTER_SONIC:
            p->identityBits.animState = PAS_SONIC_TRICK_UP;
            break;
        case CHARACTER_AMY:
            p->identityBits.animState = PAS_AMY_TRICK_UP;
            break;
    }
    if (p->moveState & MOVE_FLAG_UNDERWATER) {
        trickSpeed = 0x2A0;
    } else {
        trickSpeed = 0x4E0;
    }
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0 - trickSpeed;
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;
    p->stateFn = PlayerState_UpTrickSonicAmy;
    PlayerState_UpTrickSonicAmy(p);
}

void PlayerState_UpTrickSonicAmy(PlayerActor *p)
{
    if (!PlayerTag_HandleChargeInput(p)) {
        if ((p->identityBits.animPattern == 0) && (p->bodyDraw->s.frameFlags & 0x4000)) {
            p->identityBits.animPattern = 1;
        } else if ((p->identityBits.animPattern == 1) && ((s32)p->qSpeedAirY >= 0)) {
            p->bodyDraw->s.frameFlags &= ~0x4000;
            p->identityBits.animPattern = 2;
        }
        Player_ApplyAirSteering(p);

        if (!Player_EnforceStageBounds(p)) {
            Player_ApplyGravity(p);
            Player_MoveByVelocity(p);
            Player_LevelAirRotation(p);
            Player_AirCollideTerrain(p);
            Player_LandOnObjectIfStanding(p);
        }
    }
}

void Player_StartForwardTrickCreamTails(PlayerActor *p)
{
    PlayerDrawBlock *unusedSprite;
    s16 unusedSpeed;
    s32 unusedTrickSpeed;
    u32 unusedFlags;
    u8 *unusedPtr;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;

    p->bodyDraw->s.frameFlags &= ~0x4000;
    Player_SetStandingHitbox(p);

    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    p->moveState |= MOVE_FLAG_IN_AIR;

    switch (p->identityBits.character) {
        case CHARACTER_CREAM:
            p->identityBits.animState = PAS_CREAM_TRICK_SIDE;
            break;
        case CHARACTER_TAILS:
            p->identityBits.animState = PAS_TAILS_TRICK_SIDE;
            break;
    }
    if (p->moveState & MOVE_FLAG_UNDERWATER) {
        unusedTrickSpeed = 0x2A0;
    } else {
        unusedTrickSpeed = 0x4E0;
    }
    p->stateFn = PlayerState_ForwardTrickCreamTails;
    PlayerState_ForwardTrickCreamTails(p);
}

void PlayerState_ForwardTrickCreamTails(PlayerActor *p)
{
    if (p->bodyDraw->s.frameFlags & 0x4000) {
        if (p->identityBits.animPattern == 0) {
            p->identityBits.animPattern = 1;
            if (p->moveState & MOVE_FLAG_FACING_LEFT) {
                if (p->qSpeedAirX > -Q(3)) {
                    p->qSpeedAirX -= Q(3);

                    if (p->qSpeedAirX < -Q(5)) {
                        p->qSpeedAirX = -Q(5);
                    }
                }
            } else if (p->qSpeedAirX < Q(3)) {
                p->qSpeedAirX += Q(3);
                if (p->qSpeedAirX > +Q(5)) {
                    p->qSpeedAirX = +Q(5);
                }
            }
            p->qSpeedAirY = -Q(3);
        }
    }

    if (p->identityBits.animPattern != 0) {
        PlayerAnim_UpdateJumpPhase(p);
        Player_ApplyAirSteering(p);
        if (!Player_EnforceStageBounds(p)) {
            Player_ApplyGravity(p);
            Player_MoveByVelocity(p);
            Player_LevelAirRotation(p);
            Player_AirCollideTerrain(p);
            Player_LandOnObjectIfStanding(p);
        }
    }
}

void Player_StartHomingAttack(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    s16 homingAngle;
    u8 *unusedPtr;

    if (p->homingTargetDistSq != -1) {
        PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

        p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                          | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                          | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
        p->identityBits.reserved2BBit5 = 0;
        p->identityBits.airActionPhase = 0;
        p->reserved99 = 0;
        p->reserved9A = 0;
        p->qLookShiftY = 0;
        p->moveState |= (MOVE_FLAG_ATTACK_ACTION | MOVE_FLAGS_JUMPING);
        bodySprite = p->bodyDraw;
        bodySprite->s.frameFlags &= ~0x4000;
        p->identityBits.animState = PAS_SPIN_JUMP_FAST;
        Player_ResizeToCurledHitbox(p);
        homingAngle = (s16)p->homingTargetAngle;
        p->qSpeedAirX = COS(homingAngle) >> 4; // = COS_AS_Q8(temp_r1_2) * 4;
        p->qSpeedAirY = SIN(homingAngle) >> 4; // = SIN_AS_Q8(temp_r1_2) * 4;
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            s32 qSpeedAirY = p->qSpeedAirY;
            p->qSpeedAirY = -qSpeedAirY;
        }
        p->idleLookTimer = 30;
        PlayerSfx_Start(p, SFX_AIR_DASH);
        PlayerBoost_Activate(p);
        p->stateFn = PlayerState_HomingAttack;
        PlayerState_HomingAttack(p);
    }
}

void PlayerState_HomingAttack(PlayerActor *p)
{
    PlayerDrawBlock *unusedSprite;
    s16 theta;
    u8 *unusedPtr;

    if ((--p->idleLookTimer == 0) || (p->homingTargetDistSq == -1)) {
        p->moveState &= ((u32)~MOVE_FLAG_ATTACK_ACTION);
        p->stateFn = Player_EnterSpinFall;
        PlayerBoost_Cancel(p);
        return;
    }

    theta = (s16)p->homingTargetAngle;
    p->qSpeedAirX = COS(theta) >> 3; // = COS_AS_Q8(theta) * 2;
    p->qSpeedAirY = SIN(theta) >> 3; // = SIN_AS_Q8(theta) * 2;
    if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
        s32 qSpeedAirY = p->qSpeedAirY;
        p->qSpeedAirY = -qSpeedAirY;
    }

    PlayerAnim_UpdateJumpPhase(p);
    if (!Player_EnforceStageBounds(p)) {
        Player_ApplyGravity(p);
        Player_MoveByVelocity(p);
        Player_LevelAirRotation(p);
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);
    }
}

void Player_EnterTagChargedGround(PlayerActor *p)
{
    PlayerDrawBlock *unusedSprite;
    s16 unusedAngle;
    u8 *unusedPtr;
    u32 moveState = (p->moveState & (MOVE_FLAG_ON_ENTITY | MOVE_FLAG_IN_AIR));

    if (moveState || !(p->moveState & MOVE_FLAG_FREEZE_GROUND_STATE)) {
        PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

        p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                          | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                          | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
        p->identityBits.reserved2BBit5 = 0;
        p->identityBits.airActionPhase = 0;
        p->reserved99 = 0;
        p->reserved9A = 0;
        p->qLookShiftY = 0;
        p->moveState |= MOVE_FLAG_TAG_ACTION_CHARGED;
        unusedSprite = p->bodyDraw;
        Player_ResizeToStandingHitbox(p);
        p->dustSpawnCounter = 0;

        if (p->qSpeedGround) {
            p->identityBits.animState = PAS_TAG_ACTION_RUN;
        } else if (p->moveState & MOVE_FLAG_PUSHING) {
            p->identityBits.animState = PAS_PUSH;
            p->stateFn = Player_EnterTagChargedGround;
            return;
        } else {
            p->identityBits.animState = PAS_TAG_ACTION_IDLE;
        }

        p->identityBits.grindRailId = 0;
        p->stateFn = PlayerState_TagChargedGround;
        PlayerState_TagChargedGround(p);
    }
}

void PlayerState_TagChargedGround(PlayerActor *p)
{
    u32 entityOrAirBits = p->moveState & (MOVE_FLAG_ON_ENTITY | MOVE_FLAG_IN_AIR);

    if ((entityOrAirBits || !(p->moveState & MOVE_FLAG_FREEZE_GROUND_STATE)) && PlayerTag_HandleChargeInput(p) && !PlayerTag_CancelChargeOnSlope(p) && !Player_TryCrouchOrRoll(p) && !Player_TryLookUp(p)) {
        Player_HandleGroundRunInput(p);
        Player_ApplySlopeGravity(p);
        Player_GroundSpeedToVelocity(p);
        Player_MoveByVelocity(p);
        Player_CollideGroundWalls(p);
        if (!Player_TryJump(p)) {
            Player_KeepGroundedOrFall(p);
            Player_SlipOnSteepSlope(p);
            if (!Player_EnforceStageBounds(p)) {
                PlayerFx_UpdateBrakeDust(p);
            }
        }
    }
}

void PlayerTag_StartPartnerGather(PlayerActor *p)
{
    PlayerTaskData *unkC4 = TASK_PAYLOAD(gRunningTask);
    PlayerActor *partner;
    TaskNode *unusedTask;
    s16 unusedIndex;
    s16 colorId;
    s32 unusedValue;
    s32 screenY;
    s32 screenX;
    u16 unusedColorA;
    u16 unusedColorB;
    u32 unusedFlags;
    void *unusedData;

    partner = PLAYER_FROM_SLOT_A(PLAYER_SLOT_B);
    p->moveState &= ((u32)~(MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_DEAD));
    if (partner->moveState & MOVE_FLAG_TAG_SUMMONED) {
        p->moveState &= ~MOVE_FLAG_TAG_SUMMONED;
        p->stateFn = Player_EnterIdle;
        return;
    }
    p->moveState &= ~MOVE_FLAG_PUSHING;
    p->moveState |= MOVE_FLAG_TAG_SUMMONED;
    p->identityBits.animState = PAS_ROLL;
    p->qSpeedGround = 0;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    p->tagChargeElapsed = 0;
    p->tagJoinTimer = 0;
    p->qLookShiftY = 0;
    p->layer = partner->layer;
    p->moveState = (p->moveState & ((u32)~(MOVE_FLAG_GRAVITY_FLIPPED | MOVE_FLAG_FACING_LEFT))) | (partner->moveState & (MOVE_FLAG_GRAVITY_FLIPPED | MOVE_FLAG_FACING_LEFT));

    for (colorId = 0; colorId < 16; colorId++) {
        p->paletteColors[colorId] = gObjPaletteShadow[unkC4->playerId * 16 + colorId];
    }

    PlayerTag_AbortCharge(p);
    if ((p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 5) || (p->identityBits.inputSource == 4)) {
        screenX = I(p->qWorldX) - gCameraState.x;
        screenY = I(p->qWorldY) - gCameraState.y;
    } else {
        screenX = I(partner->qWorldX) - gCameraState.x;
        screenY = I(partner->qWorldY) - gCameraState.y;
    }
    p->qTagJoinX = partner->qWorldX;
    p->qTagJoinY = partner->qWorldY;

    // TODO: Use cam-range macros!
    if (((u32)(screenX + 32) <= (DISPLAY_WIDTH + 32) + 32) && (screenY >= -32) && (screenY <= (DISPLAY_HEIGHT + 32))) {
        p->qTagJoinStartY = p->qWorldY;
        p->stateFn = PlayerTag_StatePartnerGatherArc;
        PlayerTag_StatePartnerGatherArc(p);
    } else {
        p->stateFn = PlayerTag_StatePartnerGatherOffscreen;
        PlayerTag_StatePartnerGatherOffscreen(p);
    }

    if (gStageData.cheeseTask != NULL) {
        CheeseFollower *taskCheese = TASK_PAYLOAD(gStageData.cheeseTask);
        screenX = I(taskCheese->qWorldX) - gCameraState.x;
        screenY = I(taskCheese->qWorldY) - gCameraState.y;

        // TODO: Use cam-range macros!
        if ((((u32)(screenX + 32) > (DISPLAY_WIDTH + 32) + 32)) || (screenY < -32) || (screenY > (DISPLAY_HEIGHT + 32))) {
            taskCheese->qWorldX = partner->qWorldX - Q(150);
            taskCheese->qWorldY = partner->qWorldY;
        }
    }
}

void PlayerTag_StatePartnerGatherArc(PlayerActor *p)
{
    PlayerActor *partner;
    s16 unusedValue;
    s32 arcSine;
    s16 *unusedPtr;
    s32 unusedA;
    s32 unusedB;
    s32 qWorldY;
    s32 arcOffset;
    s32 arcPeakY;
    u32 unusedFlags;
    s32 qWorldX;

    partner = PLAYER_FROM_SLOT_A(PLAYER_SLOT_B);
    p->layer = partner->layer;
    p->moveState = (p->moveState & ((u32)~(MOVE_FLAG_GRAVITY_FLIPPED | MOVE_FLAG_FACING_LEFT))) | (partner->moveState & (MOVE_FLAG_GRAVITY_FLIPPED | MOVE_FLAG_FACING_LEFT));
    if (!(partner->moveState & MOVE_FLAG_TAG_SUMMONED)) {
        p->qTagJoinX = partner->qWorldX;
        p->qTagJoinY = partner->qWorldY;
    }
    qWorldX = p->qTagJoinX;
    qWorldY = p->qTagJoinY;

    if (++p->tagJoinTimer <= 30) {
        s32 qUnkF0 = p->qTagJoinStartY;

        if (qUnkF0 < qWorldY) {
            arcPeakY = qUnkF0 - Q(32);
        } else {
            arcPeakY = qWorldY - Q(32);
        }
        arcSine = SIN(p->tagJoinTimer * 16);
        if (p->tagJoinTimer > 0xF) {
            arcOffset = (arcSine * (arcPeakY - qWorldY)) >> 0xE;
            p->qWorldY = qWorldY;
        } else {
            arcOffset = (arcSine * (arcPeakY - qUnkF0)) >> 0xE;
            p->qWorldY = qUnkF0;
        }
        p->qWorldY += arcOffset;
        p->qWorldX += partner->qSpeedAirX;
#ifdef APPLY_ORIGINAL_BUGFIXES
        // Prevent div. by zero.
        if (p->tagJoinTimer < 30)
#endif
        {
            p->qWorldX += ((qWorldX - p->qWorldX) / (30 - p->tagJoinTimer));
        }
    } else {
        p->qWorldX = partner->qWorldX;
        p->qWorldY = partner->qWorldY;
        if (!(MOVE_FLAG_TAG_ACTION_CHARGING & partner->moveState)) {
            if (!(partner->moveState & MOVE_FLAG_TAG_ACTION_CHARGED)) {
                p->stateFn = Player_EnterIdle;
            } else {
                p->stateFn = PlayerTag_StatePartnerReady;
            }
        }
    }
}

void PlayerTag_StatePartnerGatherOffscreen(PlayerActor *p)
{
    PlayerActor *partner;
    s32 maxCamX;
    s32 maxCamY;
    s32 unusedValue;
    s32 camY;
    s32 camX;
    s32 fromLeft;
    u32 qMaxX;
    u32 qMaxY;
    void (*unusedCallback)(PlayerActor *);

    partner = PLAYER_FROM_SLOT_A(PLAYER_SLOT_B);
    fromLeft = 0;
    p->layer = partner->layer;
    p->moveState = (p->moveState & ~(MOVE_FLAG_GRAVITY_FLIPPED | MOVE_FLAG_FACING_LEFT))
        | (partner->moveState & (MOVE_FLAG_GRAVITY_FLIPPED | MOVE_FLAG_FACING_LEFT));
    if (!(partner->moveState & MOVE_FLAG_TAG_SUMMONED)) {
        p->qTagJoinX = partner->qWorldX;
        p->qTagJoinY = partner->qWorldY;
    }

    if (p->qWorldX < p->qTagJoinX) {
        fromLeft = 1;
    }
    p->qWorldX = p->qTagJoinX;
    p->qWorldY = p->qTagJoinY;
    if (++p->tagJoinTimer <= 30) {
        p->qWorldY -= SIN(p->tagJoinTimer * 16) >> 1;
        if (fromLeft != 0) {
            p->qWorldX = p->qWorldX - ((30 - p->tagJoinTimer) * Q(5));
        } else {
            p->qWorldX = p->qWorldX + ((30 - p->tagJoinTimer) * Q(5));
        }

        if (p->qWorldX < 0) {
            p->qWorldX = 0;
        } else {
            qMaxX = Q(kCameraMapLimits[gStageData.mapId][0]) - 1;

            if (p->qWorldX > qMaxX) {
                p->qWorldX = qMaxX;
            }
        }

        if (p->qWorldY < 0) {
            p->qWorldY = 0;
        } else {
            qMaxY = Q(kCameraMapLimits[gStageData.mapId][1]) - 1;

            if (p->qWorldY > qMaxY) {
                p->qWorldY = qMaxY;
            }
        }

        if (p->qWorldX < 0) {
            p->qWorldX = 0;
        }

        if (p->identityBits.inputSource == 1) {
            camX = I(p->qWorldX) - DISPLAY_CENTER_X;
            camY = I(p->qWorldY) - DISPLAY_CENTER_Y;
            if (camX < 0) {
                camX = 0;
            } else {
                maxCamX = kCameraMapLimits[gStageData.mapId][0] - 0xF1;
                if (camX > maxCamX) {
                    camX = maxCamX;
                }
            }
            if (camY < 0) {
                camY = 0;
            } else {
                maxCamY = kCameraMapLimits[gStageData.mapId][1] - 0xA1;
                if (camY > maxCamY) {
                    camY = maxCamY;
                }
            }
            gCameraState.x = camX;
            gCameraState.targetX = camX;
            gCameraState.y = camY;
            gCameraState.targetY = camY;
        }
    } else {
        if (!(MOVE_FLAG_TAG_ACTION_CHARGING & partner->moveState)) {
            if (!(partner->moveState & MOVE_FLAG_TAG_ACTION_CHARGED)) {
                p->stateFn = Player_EnterIdle;
            } else {
                p->stateFn = PlayerTag_StatePartnerReady;
            }
        }
    }
}

void PlayerTag_StatePartnerReady(PlayerActor *p)
{
    PlayerActor *partner;
    s16 *unusedPtr;
    s32 qLeaderX;
    s32 unusedOffset;

    partner = PLAYER_FROM_SLOT_A(PLAYER_SLOT_B);
    p->layer = partner->layer;
    p->moveState = (p->moveState & ((u32)~(MOVE_FLAG_GRAVITY_FLIPPED | MOVE_FLAG_FACING_LEFT))) | (partner->moveState & (MOVE_FLAG_GRAVITY_FLIPPED | MOVE_FLAG_FACING_LEFT));
    qLeaderX = partner->qWorldX;
    p->qWorldX = qLeaderX;
    if (partner->moveState & MOVE_FLAG_FACING_LEFT) {
        p->qWorldX += -Q(10);
    } else {
        p->qWorldX += +Q(10);
    }

    p->qWorldY = partner->qWorldY;
    p->tagJoinTimer++;
    if (MOVE_FLAG_TAG_PAIRED & partner->moveState) {
        PlayerTag_ExecuteTagAction(partner);
        p->moveState &= ~(MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED);
        PlayerSfx_Stop(p, SFX_TAG_ACTION_CHARGING);
        return;
    }
    if (!(partner->moveState & MOVE_FLAG_TAG_ACTION_CHARGED)) {
        p->qWorldX = partner->qWorldX;
        p->qWorldY = partner->qWorldY;
        p->stateFn = Player_EnterIdle;
    }
}

void Player_EnterTagChargedJump(PlayerActor *p)
{
    PlayerDrawBlock *unusedSprite;
    s16 unusedAngle;
    s32 jumpSpeed;
    u8 *unusedPtr;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState &= ~MOVE_FLAG_NO_PLAYER_BUMP;
    p->moveState |= (MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_IN_AIR);
    p->identityBits.animState = PAS_TAG_ACTION_JUMP;
    if (p->moveState & MOVE_FLAG_UNDERWATER) {
        jumpSpeed = 0x2A0;
    } else {
        jumpSpeed = 0x4E0;
    }
    Player_ResizeToStandingHitbox(p);
    Player_ApplyJumpImpulse(p, jumpSpeed);

    p->stateFn = PlayerState_TagChargedJumpRise;
    PlayerState_TagChargedJumpRise(p);
}

void PlayerState_TagChargedJumpRise(PlayerActor *p)
{
    s16 jumpCutSpeed;

    jumpCutSpeed = -Q(3);
    if (p->moveState & MOVE_FLAG_UNDERWATER) {
        jumpCutSpeed = -Q(1.5);
    }
    if (!Player_TryAirAction(p) && PlayerTag_HandleChargeInput(p)) {
        if ((p->qSpeedAirY < jumpCutSpeed) && !(p->heldKeys & gStageData.padLayout.keyJump)) {
            p->qSpeedAirY = jumpCutSpeed;
            p->stateFn = PlayerState_TagChargedJumpAirborne;
        } else if (p->qSpeedAirY > 0) {
            p->stateFn = PlayerState_TagChargedJumpAirborne;
        }
        PlayerAnim_UpdateJumpPhase(p);
        Player_ApplyAirSteering(p);
        if (!Player_EnforceStageBounds(p)) {
            Player_ApplyGravity(p);
            Player_MoveByVelocity(p);
            Player_LevelAirRotation(p);
            Player_AirCollideTerrain(p);
            Player_LandOnObjectIfStanding(p);
        }
    }
}

void Player_EnterCrouch(PlayerActor *p)
{
    PlayerDrawBlock *unusedSprite;
    s16 unusedAngle;
    s32 unusedSpeed;
    u8 *unusedPtr;
    s32 tagChargedFlag = MOVE_FLAG_TAG_ACTION_CHARGED & p->moveState;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState |= tagChargedFlag;

    if (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
        p->identityBits.animState = PAS_TAG_ACTION_LOOK_DOWN;
    } else {
        p->identityBits.animState = PAS_LOOK_DOWN;
    }

    p->qSpeedGround = 0;
    p->qLookShiftY = 0;
    p->idleLookTimer = 0x28;
    p->stateFn = PlayerState_Crouch;
    PlayerState_Crouch(p);
}

void PlayerState_Crouch(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    SpriteInstanceHb2 *s;
    s16 unusedValueA;
    s16 unusedValueB;
    s16 unusedValueC;
    s16 unusedValueD;
    s16 *unusedPtrA;
    s16 *unusedPtrB;
    s16 *unusedPtrC;
    s32 unusedWide;
    u16 charAnim;
    void (*unusedCallbackA)(PlayerActor *);
    void (*unusedCallbackB)(PlayerActor *);

    s = &p->bodyDraw->s;
    charAnim = p->identityBits.animIndex - kPlayerCharAnimBases[p->identityBits.character];
    if (Player_TryCrouchJumpMove(p)) {
        p->moveState &= ~MOVE_FLAG_TAG_ACTION_CHARGED;
        p->qLookShiftY = 0;
        return;
    }
    if (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
        if (PlayerTag_HandleChargeInput(p) == 0) {
            p->qLookShiftY = 0;
            return;
        }
    } else {
        PlayerTag_HandleChargeInput(p);
    }

    if (!(p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED)) {
        p->identityBits.animState = PAS_LOOK_DOWN;
        if (Player_TryGroundAttack(p) != 0) {
            p->qLookShiftY = 0;
            return;
        }
    } else {
        p->identityBits.animState = PAS_TAG_ACTION_LOOK_DOWN;
    }

    if ((DPAD_ANY & p->heldKeys) == 0) {
        u16 state1 = p->identityBits.animPattern;
        if (((charAnim == 2) && (state1 == 0))) {
            p->identityBits.animPattern = 1;
            bodySprite = p->bodyDraw;
            bodySprite->s.frameFlags &= ~0x4000;
        } else if ((charAnim == 5) && (p->identityBits.animPattern == 0)) {
            p->identityBits.animPattern = 1;
            bodySprite = p->bodyDraw;
            bodySprite->s.frameFlags &= ~0x4000;
        }
    } else if ((DPAD_ANY & p->heldKeys) != DPAD_DOWN) {
        if (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
            p->stateFn = Player_EnterTagChargedGround;
        } else {
            p->stateFn = Player_EnterIdle;
        }
        p->qLookShiftY = 0;
    }
    if (((charAnim == 2) || (charAnim == 5)) && (p->identityBits.animPattern == 0)) {
        if (p->idleLookTimer > 0) {
            p->idleLookTimer = p->idleLookTimer - 1;
        } else if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            if (p->qLookShiftY > -Q(3.75)) {
                p->qLookShiftY -= 0x20;
            }
        } else {
            if (p->qLookShiftY <= 0x3BF) {
                p->qLookShiftY += 0x20;
            }
        }
    } else if ((charAnim == 2) || (charAnim == 5)) {
        if (p->identityBits.animPattern == 1) {
            if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                if (p->qLookShiftY < 0) {
                    p->qLookShiftY += 0x20;
                }
            } else {
                if (p->qLookShiftY > 0) {
                    p->qLookShiftY -= 0x20;
                }
            }
        } else {
            goto block_48;
        }
    }
block_40:
    if ((p->identityBits.animPattern == 1) && (s->frameFlags & 0x4000)) {
        if (charAnim == 2) {
            p->stateFn = Player_EnterIdle;
        } else {
            if (charAnim != 5) {
                p->stateFn = Player_EnterIdle;
                return;
            }
            p->stateFn = Player_EnterTagChargedGround;
        }

        p->qLookShiftY = 0;
    }
block_48:
    Player_ApplySlopeGravity(p);
    if (!Player_EnforceStageBounds(p)) {
        Player_GroundSpeedToVelocity(p);
        Player_MoveByVelocity(p);
        Player_CollideGroundWalls(p);

        if (Player_TryJump(p)) {
            p->qLookShiftY = 0;
        } else {
            Player_KeepGroundedOrFall(p);
            Player_SlipOnSteepSlope(p);
            if (p->moveState & MOVE_FLAG_IN_AIR) {
                p->qLookShiftY = 0;
            }
        }
    }
}

void Player_EnterLookUp(PlayerActor *p)
{
    PlayerDrawBlock *unusedSprite;
    s16 unusedAngle;
    s32 unusedSpeed;
    u8 *unusedPtr;
    s32 tagChargedFlag = p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState |= tagChargedFlag;

    if (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
        p->identityBits.animState = PAS_TAG_ACTION_LOOK_UP;
    } else {
        p->identityBits.animState = PAS_LOOK_UP;
    }

    p->qSpeedGround = 0;
    p->qLookShiftY = 0;
    p->idleLookTimer = 0x28;
    p->stateFn = PlayerState_LookUp;
    PlayerState_LookUp(p);
}

void PlayerState_LookUp(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    SpriteInstanceHb2 *s;
    s16 unusedValueA;
    s16 unusedValueB;
    s16 unusedValueC;
    s16 unusedValueD;
    s16 *unusedPtrA;
    s16 *unusedPtrB;
    s16 *unusedPtrC;
    s32 unusedWide;
    u16 charAnim;
    void (*unusedCallbackA)(PlayerActor *);
    void (*unusedCallbackB)(PlayerActor *);

    s = &p->bodyDraw->s;
    charAnim = p->identityBits.animIndex - kPlayerCharAnimBases[p->identityBits.character];

    if (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
        if (PlayerTag_HandleChargeInput(p) == 0) {
            p->qLookShiftY = 0;
            return;
        }
    } else {
        PlayerTag_HandleChargeInput(p);
    }

    if (!(p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED)) {
        p->identityBits.animState = PAS_LOOK_UP;
        if (Player_TryGroundAttack(p) != 0) {
            p->qLookShiftY = 0;
            return;
        }
    } else {
        p->identityBits.animState = PAS_TAG_ACTION_LOOK_UP;
    }

    if ((DPAD_ANY & p->heldKeys) == 0) {
        u16 state1 = p->identityBits.animPattern;
        if (((charAnim == 1) && (state1 == 0))) {
            p->identityBits.animPattern = 1;
            bodySprite = p->bodyDraw;
            bodySprite->s.frameFlags &= ~0x4000;
        } else if ((charAnim == 4) && (p->identityBits.animPattern == 0)) {
            p->identityBits.animPattern = 1;
            bodySprite = p->bodyDraw;
            bodySprite->s.frameFlags &= ~0x4000;
        }
    } else if ((DPAD_ANY & p->heldKeys) != DPAD_UP) {
        if (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
            p->stateFn = Player_EnterTagChargedGround;
        } else {
            p->stateFn = Player_EnterIdle;
        }
        p->qLookShiftY = 0;
    }
    if (((charAnim == 1) || (charAnim == 4)) && (p->identityBits.animPattern == 0)) {
        if (p->idleLookTimer > 0) {
            p->idleLookTimer = p->idleLookTimer - 1;
        } else if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            if (p->qLookShiftY < +Q(4.3125)) {
                p->qLookShiftY += 0x20;
            }
        } else {
            if (p->qLookShiftY > -Q(4.3125)) {
                p->qLookShiftY -= 0x20;
            }
        }
    } else if ((charAnim == 1) || (charAnim == 4)) {
        if (p->identityBits.animPattern == 1) {
            if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                if (p->qLookShiftY > 0) {
                    p->qLookShiftY -= 4;
                }
            } else {
                if (p->qLookShiftY < 0) {
                    p->qLookShiftY += 4;
                }
            }
        } else {
            goto block_48;
        }
    }
block_40:
    if ((p->identityBits.animPattern == 1) && (s->frameFlags & 0x4000)) {
        if (charAnim == 1) {
            p->stateFn = Player_EnterIdle;
        } else {
            if (charAnim != 4) {
                p->stateFn = Player_EnterIdle;
                return;
            }
            p->stateFn = Player_EnterTagChargedGround;
        }

        p->qLookShiftY = 0;
    }
block_48:
    Player_ApplySlopeGravity(p);
    if (!Player_EnforceStageBounds(p)) {
        Player_GroundSpeedToVelocity(p);
        Player_MoveByVelocity(p);
        Player_CollideGroundWalls(p);

        if (Player_TryJump(p)) {
            p->qLookShiftY = 0;
        } else {
            Player_KeepGroundedOrFall(p);
            Player_SlipOnSteepSlope(p);
            if (p->moveState & MOVE_FLAG_IN_AIR) {
                p->qLookShiftY = 0;
            }
        }
    }
}

// TODO: Fake-match!
void PlayerState_EdgeBalanceForward(PlayerActor *p)
{
    s32 inputKind;
    s32 inputKindCopy;

    if (!PlayerTag_HandleChargeInput(p)) {
        if (p->moveState & MOVE_FLAG_FACING_LEFT) {
            if (DPAD_SIDEWAYS & p->heldKeys) {
                if (DPAD_RIGHT & p->heldKeys) {
                    p->moveState &= ~MOVE_FLAG_FACING_LEFT;
                }
                inputKind = 1;
            } else {
                inputKind = 2;
            }
        } else {
            if (DPAD_SIDEWAYS & p->heldKeys) {
                if (DPAD_LEFT & p->heldKeys) {
                    p->moveState |= MOVE_FLAG_FACING_LEFT;
                }

                inputKind = 1;
            } else {
                inputKind = 2;
            }
        }

#ifndef NON_MATCHING
        asm("mov %0, %1" : "=r"(inputKindCopy) : "r"(inputKind));
#else
        inputKindCopy = inputKind;
#endif

        if (inputKindCopy != 0) {
            Player_HandleGroundRunInput(p);
            if (inputKindCopy == 1) {
                p->stateFn = Player_EnterIdle;
                Player_CheckLedgeBalance(p);
                if (p->stateFn != &Player_EnterEdgeBalanceForward) {
                    return;
                }

                p->stateFn = PlayerState_EdgeBalanceForward;
            } else {
                p->identityBits.animState = PAS_EDGE_FORWARD;
            }
        }

        if ((p->heldKeys & gStageData.padLayout.keyTrick) && (p->identityBits.animState == PAS_EDGE_FORWARD)) {
            p->identityBits.animState = PAS_IDLE;
        }
        Player_ApplySlopeGravity(p);
        if (!Player_EnforceStageBounds(p)) {
            Player_GroundSpeedToVelocity(p);
            Player_MoveByVelocity(p);
            Player_CollideGroundWalls(p);
            if (!Player_TryJump(p)) {
                Player_KeepGroundedOrFall(p);
                Player_SlipOnSteepSlope(p);
            }
        }
    }
}

void PlayerState_EdgeBalanceBackward(PlayerActor *p)
{
    u32 prevMoveState;
    u32 unusedFlags;

    if (!PlayerTag_HandleChargeInput(p)) {
        prevMoveState = p->moveState;
        if (p->moveState & MOVE_FLAG_FACING_LEFT) {
            if (DPAD_RIGHT & p->heldKeys) {
                p->moveState &= ~MOVE_FLAG_FACING_LEFT;
                p->stateFn = Player_EnterEdgeBalanceForward;
                return;
            }
        } else if (DPAD_LEFT & p->heldKeys) {
            p->moveState |= MOVE_FLAG_FACING_LEFT;
            p->stateFn = Player_EnterEdgeBalanceForward;
            return;
        }

        Player_HandleGroundRunInput(p);
        p->stateFn = Player_EnterIdle;
        Player_CheckLedgeBalance(p);

        if (p->stateFn == Player_EnterEdgeBalanceBackward) {
            p->stateFn = PlayerState_EdgeBalanceBackward;
            if (p->qSpeedGround == 0) {
                p->identityBits.animState = PAS_EDGE_BACKWARD;
            }
            if ((p->heldKeys & gStageData.padLayout.keyTrick) && (p->identityBits.animState == PAS_EDGE_BACKWARD)) {
                p->identityBits.animState = PAS_IDLE;
            }
            Player_ApplySlopeGravity(p);
            if (!Player_EnforceStageBounds(p)) {
                Player_GroundSpeedToVelocity(p);
                Player_MoveByVelocity(p);
                Player_CollideGroundWalls(p);
                if (!Player_TryJump(p)) {
                    Player_KeepGroundedOrFall(p);
                    Player_SlipOnSteepSlope(p);
                }
            }
        }
    }
}

void Player_EnterSpindash(PlayerActor *p)
{
    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState |= MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_SPINNING;
    p->identityBits.animState = PAS_SPIN_DASH;
    Player_ResizeToCurledHitbox(p);

    p->qSpinRevSpeed = Q(2);
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    p->qSpeedGround = 0;

    PlayerTag_AbortCharge(p);
    PlayerFx_SpawnSpindashDust(p);

    PlayerSfx_Start(p, SFX_SPIN_ATTACK);

    p->stateFn = PlayerState_Spindash;
    PlayerState_Spindash(p);
}

void PlayerState_Spindash(PlayerActor *p)
{
    SpriteInstanceHb2 *bodySpr;
    s32 qSpeed;
    u16 charAnim;
    s16 qVelocity;

    bodySpr = &p->bodyDraw->s;
    charAnim = p->identityBits.animIndex - kPlayerCharAnimBases[p->identityBits.character];
    if (!(DPAD_DOWN & p->heldKeys)) {
        p->moveState &= ~MOVE_FLAG_SPINDASH_CHARGING;
        qVelocity = p->qSpinRevSpeed >> 8;
        if (qVelocity > 8) {
            qVelocity = 8;
        }

        qSpeed = kPlayerSpindashLaunchSpeeds[qVelocity];
        if (p->moveState & MOVE_FLAG_FACING_LEFT) {
            qSpeed = -qSpeed;
        }
        p->qSpeedGround = qSpeed;
        p->stateFn = Player_EnterRoll;
        PlayerSfx_Start(p, SFX_SPIN_RELEASE);
        return;
    }

    qVelocity = p->qSpinRevSpeed;
    if (qVelocity != 0) {
        qVelocity -= (qVelocity >> 5);
        if (qVelocity <= 0) {
            qVelocity = 0;
        }
    }
    if (p->newKeys & gStageData.padLayout.keyJump) {
        qVelocity += Q(2);
        qVelocity = (qVelocity < Q(8)) ? Q(8) : qVelocity;

        p->identityBits.animPattern = 1;
        p->identityBits.forceAnimRestart = 1;
        PlayerSfx_Start(p, SFX_SPIN_ATTACK);
    }
    p->qSpinRevSpeed = qVelocity;
    if ((charAnim == 10) && (p->identityBits.animPattern == 1) && (bodySpr->frameFlags & 0x4000)) {
        p->identityBits.animPattern = 0;
    }
    Player_ApplySlopeGravity(p);
    if (!Player_EnforceStageBounds(p)) {
        Player_GroundSpeedToVelocity(p);
        Player_MoveByVelocity(p);
        Player_CollideGroundWalls(p);
        Player_KeepGroundedOrFall(p);
        Player_SlipOnSteepSlope(p);
        if (p->moveState & MOVE_FLAG_IN_AIR) {
            p->stateFn = Player_EnterIdle;
        }
    }
}

void Player_EnterRoll(PlayerActor *p)
{
    PlayerDrawBlock *unusedSprite;
    s16 unusedAngle;
    u8 *unusedPtr;
    u32 moveState = (p->moveState & (MOVE_FLAG_ON_ENTITY | MOVE_FLAG_IN_AIR));

    if (moveState || !(p->moveState & MOVE_FLAG_FREEZE_GROUND_STATE)) {
        PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

        p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                          | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                          | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
        p->identityBits.reserved2BBit5 = 0;
        p->identityBits.airActionPhase = 0;
        p->reserved99 = 0;
        p->reserved9A = 0;
        p->qLookShiftY = 0;
        p->moveState |= MOVE_FLAG_SPINNING;
        Player_ResizeToCurledHitbox(p);
        PlayerTag_AbortCharge(p);
        p->identityBits.animState = PAS_ROLL;
        p->bodyDraw->s.frameFlags &= ~0x4000;
        p->rollJumpDelay[0] = 0;

        p->stateFn = PlayerState_Roll;
        PlayerState_Roll(p);
    }
}

void PlayerState_Roll(PlayerActor *p)
{
    u32 moveState = p->moveState;

    if ((((MOVE_FLAG_ON_ENTITY | MOVE_FLAG_IN_AIR) & p->moveState) || !(moveState & MOVE_FLAG_FREEZE_GROUND_STATE)) && !PlayerTag_HandleChargeInput(p)) {
        if (p->qSpeedGround > 0) {
            p->qSpeedGround = p->qSpeedGround - 8;
        } else if (p->qSpeedGround < 0) {
            p->qSpeedGround = p->qSpeedGround + 8;
        }
        if ((u16)(p->qSpeedGround + Q(0.5) - 1) < Q(1) - 1) {
            p->qSpeedGround = 0;
        }

        if (p->qSpeedGround == 0) {
            Player_EnterIdle(p);
        } else {
            Player_ApplySlopeGravity(p);
            if (!Player_EnforceStageBounds(p)) {
                Player_GroundSpeedToVelocity(p);
                if (p->moveState & MOVE_FLAG_IN_AIR) {
                    Player_ApplyGravity(p);
                }
                Player_MoveByVelocity(p);
                Player_CollideGroundWalls(p);

                if (p->rollJumpDelay[0] != 0) {
                    p->rollJumpDelay[0] -= 1;
                } else if (Player_TryJump(p)) {
                    return;
                }

                Player_KeepGroundedOrFall(p);
                Player_SlipOnSteepSlope(p);
            }
        }
    }
}

typedef struct { u8 lowNibble : 4; u8 highNibble : 4; } PlayerMpTeleportNibbles;

// (90.44%) https://decomp.me/scratch/FrTJ0
void PlayerMp_StateTeleportAwaitSync(PlayerActor *p)
{
    s32 targetId;
    u32 newMoveState;
    u8 slot;
    s32 selfId;
#ifndef NON_MATCHING // TODO: Fake-match
    register s32 one asm("r8");
#else
    s32 lowNibble;
    s32 gravityBit;
#endif

    if (++p->idleLookTimer > 0x1F) {
        p->qLookShiftY = 0;
        newMoveState = (p->moveState & ~((MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_PUSHING))) | MOVE_FLAG_IN_AIR;
        p->moveState = newMoveState;
        if (newMoveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
            Player_EnterTagChargedAirborne(p);
            return;
        }
        p->stateFn = PlayerState_Airborne;
        PlayerState_Airborne(p);
        return;
    }
    if (gMpLinkSyncSession.connectedMask != gMpLinkSyncSession.teleportSeenMask) {
        return;
    }

    for (slot = 0; slot < 4; slot++) {
        if (p == &gPlayers[slot]) {
            selfId = slot;
            break;
        }
    }

#ifndef NON_MATCHING // TODO: Fake-match
    targetId = (2 & selfId);
    one = 1;
    {
        s32 b = selfId & 1;
        s32 o = one;
        asm("bic %0, %1" : "+l"(o) : "l"(b));
        targetId |= o;
    }
    if (!((gMpLinkSyncSession.connectedMask >> targetId) & 1)) {
        targetId &= 1;
    }
    if ((gMpLinkSyncSession.teleportSeenMask >> targetId) & 1) {
        if (((gMpLinkSyncSession.teleportFlagBits >> (targetId + 4)) & 1) && ((gMpLinkSyncSession.teleportFlagBits >> (selfId + 4)) & 1)) {
            register u8 val asm("r4");
            register u8 *pEC asm("r3");
            register u8 ec asm("r1");
            register s32 mask asm("r0");
            register s32 v1 asm("r1");
            p->teleportDest.x = I(gPlayers[targetId].qWorldX);
            p->teleportDest.y = I(gPlayers[targetId].qWorldY);
            val = (gMpLinkSyncSession.teleportFlagBits >> targetId) & one;
            pEC = &p->teleportDestFlags;
            ec = *pEC;
            asm("mov %0, #16\n\tneg %0, %0" : "=l"(mask));
            asm("and %0, %1\n\torr %0, %2" : "+l"(mask) : "l"(ec), "l"(val));
            *pEC = mask;
            v1 = ((gPlayers[targetId].moveState >> 16) & one) << 4;
            mask &= 0xF;
            *pEC = (s8)(mask | v1);
        } else {
            register u8 ownLayer asm("r0");
            register s32 v1 asm("r1");
            p->teleportDest.x = I(p->qWorldX);
            p->teleportDest.y = I(p->qWorldY);
            ownLayer = p->layer;
            ((PlayerMpTeleportNibbles *)&p->teleportDestFlags)->lowNibble = ownLayer;
            v1 = ((p->moveState >> 16) & 0x1) << 4;
            p->teleportDestFlags = (s8)((p->teleportDestFlags & 0xF) | v1);
        }
    }
#else
    targetId = (2 & selfId) | (1 & ~(selfId & 1));
    if (!((gMpLinkSyncSession.connectedMask >> targetId) & 1)) {
        targetId &= 1;
    }
    if ((gMpLinkSyncSession.teleportSeenMask >> targetId) & 1) {
        if (((gMpLinkSyncSession.teleportFlagBits >> (targetId + 4)) & 1) && ((gMpLinkSyncSession.teleportFlagBits >> (selfId + 4)) & 1)) {
            u8 val;
            p->teleportDest.x = I(gPlayers[targetId].qWorldX);
            p->teleportDest.y = I(gPlayers[targetId].qWorldY);
            val = BIT_EXTRACT(gMpLinkSyncSession.teleportFlagBits, targetId);
            p->teleportDestFlags = (p->teleportDestFlags & -0x10) | val;
            gravityBit = ((gPlayers[targetId].moveState >> 16) & 0x1) << 4;
            lowNibble = p->teleportDestFlags & 0xF;
        } else {
            u8 ownLayer;
            p->teleportDest.x = I(p->qWorldX);
            p->teleportDest.y = I(p->qWorldY);
            ownLayer = p->layer;
            ((PlayerMpTeleportNibbles *)&p->teleportDestFlags)->lowNibble = ownLayer;
            gravityBit = ((p->moveState >> 16) & 0x1) << 4;
            lowNibble = p->teleportDestFlags & 0xF;
        }
        p->teleportDestFlags = (s8)(lowNibble | gravityBit);
    }
#endif
    p->idleLookTimer = 0;
    p->stateFn = PlayerMp_StateTeleportCountdown;
}

void PlayerMp_TeleportToDestination(PlayerActor *p)
{
    p->qWorldX = Q((u16)p->teleportDest.x);
    p->qWorldY = Q((u16)p->teleportDest.y);
    p->layer = (u8)((u32)(p->teleportDestFlags << 0x1C) >> 0x1C);

    if (0xF0 & p->teleportDestFlags) {
        p->moveState |= MOVE_FLAG_GRAVITY_FLIPPED;
    } else {
        p->moveState &= ~MOVE_FLAG_GRAVITY_FLIPPED;
    }

    p->hurtGraceFrames = DURATION_FRAMES(0, 2);
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    p->qSpeedGround = 0;
    p->qLookShiftY = 0;
    gMpLinkSyncSession.teleportSeenMask = 0;
    gMpLinkSyncSession.teleportFlagBits = 0;

    if (&gPlayers[gStageData.playerIndex] == p) {
        gCameraState.x = I(p->qWorldX) - DISPLAY_CENTER_X;
        gCameraState.targetX = gCameraState.x;
        gCameraState.y = I(p->qWorldY) - DISPLAY_CENTER_Y;
        gCameraState.targetY = gCameraState.y;
    }
    p->stateFn = Player_EnterFall;
}

void Player_StartHurtKnockback(PlayerActor *p)
{
    s16 speedX;
    s16 knockbackSpeedX;
    s16 unusedSpeedA;
    s16 unusedSpeedB;
    u8 *unusedFieldPtr;

    p->hurtGraceFrames = DURATION_FRAMES(0, 2);
    PlayerTag_AbortCharge(p);
    p->moveState &= ~MOVE_FLAG_TAG_PAIRED;
    PlayerBoost_Cancel(p);
    PlayerFlight_StopLoopSfx(p);

    if (ABS(p->qSpeedAirX) <= Q(2.5)) {
        speedX = p->qSpeedAirX;
        if (speedX > 0xA0) {
            knockbackSpeedX = -Q(1.5);
            p->qSpeedAirX = knockbackSpeedX;
        } else if (speedX < -Q(0.625)) {
            p->qSpeedAirX = Q(1.5);
        } else {
            if (p->moveState & MOVE_FLAG_FACING_LEFT) {
                p->qSpeedAirX = +Q(1.5);
            } else {
                p->qSpeedAirX = -Q(1.5);
            }
        }
        p->identityBits.animState = PAS_HURT;
    } else {
        if (p->qSpeedAirX >= 0) {
            p->qSpeedAirX = +Q(1.5);
        } else {
            p->qSpeedAirX = -Q(1.5);
        }
        p->identityBits.animState = PAS_HURT;
    }
    p->qSpeedAirY = -Q(3);
    if (MOVE_FLAG_UNDERWATER & p->moveState) {
        p->qSpeedAirY >>= 1;
        p->qSpeedAirX >>= 1;
    }

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);
    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
#ifndef NON_MATCHING
    unusedFieldPtr = &p->reserved6A[0x2F];
#else
    unusedFieldPtr = (u8 *)&p->reserved99;
    (void)unusedFieldPtr;
#endif
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;

    // TODO: Match without goto!
    if ((p->identityBits.character) == CHARACTER_CREAM) {
        if (p->cheeseLendTimer == 0) {
            goto block_26;
        }
    } else if (p->cheeseLendTimer != 0) {
    block_26:
        Cheese_RequestAction(4U, p);
    }
    p->moveState |= MOVE_FLAG_IN_AIR;
    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_IGNORE_INPUT | MOVE_FLAG_ON_ENTITY | MOVE_FLAG_SPINNING);
    Player_ResizeToStandingHitbox(p);
    p->stateFn = PlayerState_HurtKnockback;
    PlayerState_HurtKnockback(p);
}

void PlayerDeath_ApplyDeathState(PlayerActor *p)
{
    u16 charDeadSongIDs[PLAYABLE_COUNT] = { [CHARACTER_SONIC] = SFX_VOICE_SONIC_WHOA,
                                 [CHARACTER_CREAM] = SFX_VOICE_CREAM_OH,
                                 [CHARACTER_TAILS] = SFX_VOICE_TAILS_UARGH,
                                 [CHARACTER_KNUCKLES] = SFX_VOICE_KNUCKLES_HUH,
                                 [CHARACTER_AMY] = SFX_VOICE_AMY_NO };
    PlayerActor *partner;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;

    p->moveState &= ~(MOVE_FLAG_ON_ENTITY | MOVE_FLAG_FACING_LEFT);
    p->moveState &= ~MOVE_FLAG_OBJECT_CONTROLLED;
    p->moveState |= MOVE_FLAG_DEAD;
    Player_SetStandingHitbox(p);
    p->identityBits.animState = PAS_DEATH;
    p->shieldFlags = 0;
    p->displayedShield = 0;
    p->starPowerFrames = 0;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = (p->moveState & MOVE_FLAG_UNDERWATER) ? -Q(2.625) : -Q(4.875);
    p->qLookShiftY = 0;

    if ((gStageData.stageClock == (COURSE_TIME_LIMIT - 1)) && (gStageData.disableTimeLimit == 0)) {
        // TODO: You get longer invulnerability when you reached the max timer?
        p->hurtGraceFrames = DURATION_FRAMES(0, 10);
    } else if ((p->moveState & MOVE_FLAG_UNDERWATER) && (ACTIVE_PLAY_MODE == PLAY_MODE_SOLO)) {
        p->hurtGraceFrames = DURATION_FRAMES(0, 3);
    } else {
        p->hurtGraceFrames = DURATION_FRAMES(0, 2);
    }

    PlayerTag_AbortCharge(p);
    p->moveState &= ~(MOVE_FLAG_TAG_PAIRED);
    PlayerSfx_Start(p, SFX_HIT_WITH_NO_RINGS);
    PlayerSfx_Start(p, charDeadSongIDs[p->identityBits.character]);
    if (PLAY_MODE_IS_LINKED(ACTIVE_PLAY_MODE)) {
        if (p->identityBits.inputSource == 1) {
            partner = &gPlayers[p->identityBits.partnerIndex];
            if (!(partner->moveState & MOVE_FLAG_DEAD)) {
                Player_StartDeathWithLeader(partner);
            }
            MpSync_QueuePartnerDeathEvent();
            if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
                MpSync_QueueSetLivesEvent(gStageData.lives);
            }
        }
    }
    p->stateFn = PlayerState_DeadAwaitRespawn;
    PlayerState_DeadAwaitRespawn(p);
}

void PlayerDeath_EnterDying(PlayerActor *p)
{
    u16 charDeadSongIDs[PLAYABLE_COUNT] = { [CHARACTER_SONIC] = SFX_VOICE_SONIC_WHOA,
                                            [CHARACTER_CREAM] = SFX_VOICE_CREAM_OH,
                                            [CHARACTER_TAILS] = SFX_VOICE_TAILS_UARGH,
                                            [CHARACTER_KNUCKLES] = SFX_VOICE_KNUCKLES_HUH,
                                            [CHARACTER_AMY] = SFX_VOICE_AMY_NO };
    PlayerActor *partner;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;

    p->moveState &= ~(MOVE_FLAG_ON_ENTITY | MOVE_FLAG_FACING_LEFT);
    p->moveState &= ((u32)~MOVE_FLAG_OBJECT_CONTROLLED);
    p->moveState |= MOVE_FLAG_DEAD;
    Player_SetStandingHitbox(p);
    p->identityBits.animState = PAS_DEATH;
    p->shieldFlags = 0;
    p->displayedShield = 0;
    p->starPowerFrames = 0;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    p->qLookShiftY = 0;
    p->hurtGraceFrames = DURATION_FRAMES(0, 2);

    PlayerTag_AbortCharge(p);
    p->moveState &= ~MOVE_FLAG_TAG_PAIRED;
    PlayerSfx_Start(p, SFX_HIT_WITH_NO_RINGS);
    PlayerSfx_Start(p, charDeadSongIDs[p->identityBits.character]);
    if (PLAY_MODE_IS_LINKED(ACTIVE_PLAY_MODE)) {
        if (p->identityBits.inputSource == 1) {
            partner = &gPlayers[p->identityBits.partnerIndex];
            if (!(partner->moveState & MOVE_FLAG_DEAD)) {
                Player_StartDeathWithLeader(partner);
            }
            MpSync_QueuePartnerDeathEvent();
            if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
                MpSync_QueueSetLivesEvent(gStageData.lives);
            }
        }
    }
    p->stateFn = PlayerState_DeadAwaitRespawn;
    PlayerState_DeadAwaitRespawn(p);
}

#define PLAYER_RESET_FOR_RESPAWN(_player)                                                                                                       \
    (_player)->moveState = MOVE_FLAG_IGNORE_INPUT;                                                                                         \
    (_player)->qWorldX = Q(gStageData.spawnPosX);                                                                                           \
    (_player)->qWorldY = Q(gStageData.spawnPosY);                                                                                           \
    (_player)->qSpeedAirX = 0;                                                                                                             \
    (_player)->qSpeedAirY = 0;                                                                                                             \
    (_player)->qSpeedGround = 0;                                                                                                           \
    (_player)->identityBits.boostEngaged = 0;                                                                                                \
    (_player)->boostGauge = 0;                                                                                                     \
    (_player)->layer = PLAYER_LAYER_ID_BACK;                                                                                                  \
    (_player)->tagInputElapsed = 0;                                                                                                \
    (_player)->tagChargeElapsed = 0;                                                                                               \
    (_player)->tagJoinTimer = 0;                                                                                                                  \
    (_player)->qSpinRevSpeed = 0;                                                                                                      \
    (_player)->ringCollectBlocked = 0;                                                                                                                  \
    (_player)->hurtGraceFrames = 0;                                                                                                     \
    (_player)->starPowerFrames = 0;                                                                                                       \
    (_player)->controlLockTimer = 0;                                                                                                                  \
    (_player)->boostGauge = 0;                                                                                                     \
    (_player)->idleLookTimer = 0;                                                                                                      \
    (_player)->cheeseLendTimer = 0;                                                                                                                  \
    (_player)->reserved59 = 0;                                                                                                                  \
    (_player)->dustSpawnCounter = 0;                                                                                                                  \
    (_player)->sfxTimer = 0;                                                                                                                  \
    (_player)->speedShoesFrames = 0;                                                                                                           \
    (_player)->slowItemFrames = 0;                                                                                                          \
    (_player)->timerConfusion = 0;                                                                                                                  \
    (_player)->reserved64 = 0;                                                                                                                  \
    (_player)->timerInvisibility = 0;                                                                                                                  \
    (_player)->reserved68 = 0;

void PlayerState_DeadAwaitRespawn(PlayerActor *p)
{
    PlayerActor *partner;
    u32 aliveMoveState;

    Player_ApplyGravity(p);
    Player_MoveByVelocity(p);
    if (I(p->qWorldY) - gCameraState.y > 0xD0) {
        p->qSpeedAirY = 0;
    }

    if (p->hurtGraceFrames > 0) {
        return;
    }

    partner = &gPlayers[p->identityBits.partnerIndex];
    if (p->identityBits.inputSource == 2) {
        if (((s32)partner->hurtGraceFrames > 0) && (ACTIVE_PLAY_MODE == PLAY_MODE_SOLO)) {
            return;
        }
        if ((ACTIVE_PLAY_MODE == PLAY_MODE_SOLO) && (gStageData.lives == 0) && (partner->moveState & MOVE_FLAG_DEAD)) {
            return;
        }
        p->qSpeedGround = 0;
        p->qSpeedAirY = 0;
        p->qSpeedAirX = 0;
        p->qWorldX = partner->qWorldX;
        p->qWorldY = partner->qWorldY;
        p->layer = partner->layer;
        p->hurtGraceFrames = 0x78;
        p->airLeft = 0xE;
        p->airTickTimer = 0x3C;
        aliveMoveState = p->moveState & ~MOVE_FLAG_DEAD;
        p->moveState = aliveMoveState;
        p->moveState = (aliveMoveState & ~MOVE_FLAG_GRAVITY_FLIPPED) | (partner->moveState & MOVE_FLAG_GRAVITY_FLIPPED);
        p->stateFn = Player_EnterIdle;
        return;
    }

    if (ACTIVE_PLAY_MODE == PLAY_MODE_TIME_TRIAL) {
        StageController_DestroyPlayersAndCamera();
        TASKS_DESTROY_EVERY();
        BG_UPDATE_QUEUE_STALL();
        gBgSpriteListCount = 0;
        VRAM_COPY_QUEUE_STALL();
        MainMenu_Create(0, 2);
        return;
    }

    if (ACTIVE_PLAY_MODE == PLAY_MODE_BOSS_TIME_TRIAL) {
        StageController_DestroyPlayersAndCamera();
        TASKS_DESTROY_EVERY();
        BG_UPDATE_QUEUE_STALL();
        gBgSpriteListCount = 0;
        VRAM_COPY_QUEUE_STALL();
        MainMenu_Create(0, 3);
        return;
    }

    if (PLAY_MODE_IS_SOLO_OR_COOP(ACTIVE_PLAY_MODE)) {
        if (gStageData.lives == 0) {
            if (gStageData.act != 9) {
                GameOver_Create();
            }
            goto block_22;
        } else if (gStageData.act == 9) {
        block_22:
            p->stateFn = PlayerState_Halted;
            return;
        }
        gStageData.lives--;
        if (((u32)gStageData.zone < 7) && ((u32)gStageData.act > 2U) && ((u32)gStageData.act < 7)) {
            gStageData.actSpKeyTaken = 0;
        }
        partner = &gPlayers[p->identityBits.partnerIndex];
        if (partner->identityBits.inputSource == 2) {
            partner->hurtGraceFrames = 0;
        }
        SceneSwitch_ResetToCallback(&StageEntry_RespawnPlayers, 0);
        return;
    }
    if (gStageData.stageState == STAGE_STATE_FINISHED) {
        p->hurtGraceFrames = DURATION_FRAMES(0, 0.5);
        return;
    }

    PLAYER_RESET_FOR_RESPAWN(p);
    p->airLeft = 14;
    p->airTickTimer = 60;

    gStageData.arenaRecheckPending = 1;
    p->stateFn = Player_EnterSpawnWait;
    if (p->identityBits.inputSource == 1) {
        gStageData.ringCount = 1;
    }
    gStageData.ringSyncCooldown = 7;
    MPlayStop(&gMPlayInfo_SE1);
    MPlayStop(&gMPlayInfo_SE2);
    MPlayStop(&gMPlayInfo_SE3);
    partner = &gPlayers[p->identityBits.partnerIndex];
    if (partner->identityBits.inputSource == 2) {
        PLAYER_RESET_FOR_RESPAWN(partner);
        p->airLeft = 14; // TODO: Should these not be set to partner->?
        p->airTickTimer = 60;
        partner->stateFn = Player_EnterSpawnWait;
    }
    gCameraState.x = gCameraState.targetX = gStageData.spawnPosX - DISPLAY_CENTER_X;
    gCameraState.y = gCameraState.targetY = gStageData.spawnPosY - DISPLAY_CENTER_Y;
}

void Player_StartDeathWithLeader(PlayerActor *p)
{
    PlayerActor *partner;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    PlayerTag_AbortCharge(p);

    p->moveState &= ((u32)~(MOVE_FLAG_OBJECT_CONTROLLED | MOVE_FLAG_TAG_PAIRED));
    p->moveState &= ~(MOVE_FLAG_ON_ENTITY | MOVE_FLAG_FACING_LEFT);
    p->moveState |= MOVE_FLAG_DEAD;
    p->identityBits.animState = PAS_DIED_WITH_PARTNER;
    p->shieldFlags = 0;
    p->displayedShield = 0;
    p->starPowerFrames = 0;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;

    if ((gStageData.stageClock == (COURSE_TIME_LIMIT - 1)) && (gStageData.disableTimeLimit == 0)) {
        // TODO: You get longer invulnerability when you reached the max timer?
        p->hurtGraceFrames = DURATION_FRAMES(0, 10);
    } else {
        p->hurtGraceFrames = DURATION_FRAMES(0, 2);
    }

    p->stateFn = PlayerState_DeadWithLeader;
    PlayerState_DeadWithLeader(p);
}

void PlayerState_DeadWithLeader(PlayerActor *p)
{
    PlayerActor *partner;
    u32 unusedMoveState;

    if (p->hurtGraceFrames > 0) {
        return;
    }

    // partner = &gPlayers[p->charFlags.partnerIndex];

    if (ACTIVE_PLAY_MODE == PLAY_MODE_TIME_TRIAL || ACTIVE_PLAY_MODE == PLAY_MODE_BOSS_TIME_TRIAL) {
        StageController_DestroyPlayersAndCamera();
        TASKS_DESTROY_EVERY();
        BG_UPDATE_QUEUE_STALL();
        gBgSpriteListCount = 0;
        VRAM_COPY_QUEUE_STALL();
        MainMenu_Create(0, 2);
        return;
    }

    if (ACTIVE_PLAY_MODE != GAME_MODE_MP_MULTI_PACK) {
        if ((gStageData.lives == 0) && (gStageData.act != 9)) {
            GameOver_Create();
            p->stateFn = PlayerState_Halted;
            return;
        } else {
            gStageData.lives--;
            SceneSwitch_ResetToCallback(StageEntry_RespawnPlayers, 0);
            return;
        }
    }

    MPlayStop(&gMPlayInfo_SE1);
    MPlayStop(&gMPlayInfo_SE2);
    MPlayStop(&gMPlayInfo_SE3);

    if (p->identityBits.inputSource == 1) {
        gStageData.ringCount = 1;
    }

    gStageData.ringSyncCooldown = 7;

    PLAYER_RESET_FOR_RESPAWN(p);

    p->airLeft = 14;
    p->airTickTimer = 60;
    gStageData.arenaRecheckPending = 1;

    p->stateFn = Player_EnterSpawnWait;

    gCameraState.x = gStageData.spawnPosX;
    gCameraState.y = gStageData.spawnPosY;
}

void Player_StartHammerAttack(PlayerActor *p)
{
    u16 hammerAnims[PLAYABLE_COUNT] = { 168, 184, 204, 230, 254 };

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    PlayerTag_AbortCharge(p);
    p->bodyDraw->s.frameFlags &= ~0x4000;
    Player_ResizeToStandingHitbox(p);
    p->qSpeedGround = 0;
    p->moveState |= MOVE_FLAG_ATTACK_ACTION;
    p->identityBits.animState = hammerAnims[p->identityBits.character];
    p->sfxTimer = 0xA;

    if (p->identityBits.character == CHARACTER_AMY) {
        PlayerAmy_SpawnHammerHearts(p);
    }

    p->stateFn = PlayerState_PikoHammerAttack;
    PlayerState_PikoHammerAttack(p);
}

void Player_FreezeInHitPose(PlayerActor *p)
{
    u8 *unusedPtr;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    PlayerTag_AbortCharge(p);
    p->moveState &= ~MOVE_FLAG_TAG_PAIRED;
    if (p->identityBits.animState != PAS_HURT) {
        p->identityBits.animState = PAS_HURT;
    }
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    p->qSpeedGround = 0;
    p->stateFn = PlayerState_HeldByObject;
}

void PlayerGimmick_StartGrinding(PlayerActor *p)
{
    PlayerActor *partner;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState = (p->moveState & ~MOVE_FLAGS_JUMPING) | MOVE_FLAG_GRINDING;
    Player_ResizeToStandingHitbox(p);

    partner = PLAYER_FROM_SLOT_B(PLAYER_SLOT_B);
    if ((p->identityBits.character == CHARACTER_SONIC) && (partner->identityBits.character == CHARACTER_AMY)) {
        p->identityBits.animState = PAS_SONIC_GRIND_WITH_AMY;
    } else {
        p->identityBits.animState = PAS_GRIND;
    }

    if (p->qSpeedAirX > -Q(1) && p->qSpeedAirX < +Q(1)) {
        if (p->qSpeedAirX < 0) {
            p->qSpeedGround = -Q(1);
        } else {
            p->qSpeedGround = +Q(1);
        }
    } else {
        p->qSpeedGround = p->qSpeedAirX;
    }

    p->layer = PLAYER_LAYER_ID_FRONT;
    p->identityBits.grindRailId = p->gimmickArg;
    p->identityBits.launchedIntoAir = 0;
    p->dustSpawnCounter = 0;
    PlayerSfx_Start(p, SFX_GRINDING);
    p->stateFn = PlayerGimmick_StateGrinding;
    PlayerGimmick_StateGrinding(p);
}

void PlayerGimmick_StateGrinding(PlayerActor *p)
{
    s8 dir;

    if (p->moveState & MOVE_FLAG_IN_AIR) {
        PlayerSfx_Stop(p, SFX_GRINDING);
        p->stateFn = Player_EnterFall;
    } else {
        Player_ApplyGrindSlopeAndInput(p);
        if (Player_EnforceStageBounds(p)) {
            return;
        }
        Player_GroundSpeedToVelocity(p);
        Player_MoveByVelocity(p);
        Player_GrindBounceOffWall(p);
        dir = +1;
        if (p->qSpeedGround < 0) {
            dir = -1;
        }
        if (dir < 0) {
            p->moveState |= MOVE_FLAG_FACING_LEFT;
        } else {
            p->moveState &= ~MOVE_FLAG_FACING_LEFT;
        }

        if (Player_TryJump(p) != 0) {
            p->moveState &= ~MOVE_FLAG_GRINDING;
            PlayerSfx_Stop(p, SFX_GRINDING);
            p->layer = PLAYER_LAYER_ID_BACK;
            p->identityBits.reserved2CBit0 = 0;
            return;
        } else {
            PlayerFx_UpdateGrindSparks(p);
            Player_KeepGroundedOrFall(p);
            if ((p->qSpeedGround == 0) && (p->rotation == 0)) {
                p->layer = PLAYER_LAYER_ID_BACK;
                p->identityBits.reserved2CBit0 = 0;
                PlayerSfx_Stop(p, SFX_GRINDING);
                p->moveState &= ~MOVE_FLAG_GRINDING;
                Player_SetStandingHitbox(p);
                p->identityBits.animState = PAS_FALL;
                p->stateFn = Player_EnterFall;
                return;
            }
        }
    }

    PlayerTag_HandleChargeInput(p);
    if (MOVE_FLAG_GRINDING & p->moveState) {
        if (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
            p->layer = PLAYER_LAYER_ID_BACK;
            PlayerSfx_Stop(p, SFX_GRINDING);
            p->moveState &= ~MOVE_FLAG_GRINDING;
            p->moveState |= MOVE_FLAG_IN_AIR;
            p->stateFn = Player_EnterTagChargedAirborne;
        }
    }

    p->identityBits.reserved2CBit0 = 0;
}

void PlayerGimmick_SpringLaunchFast(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    u32 curMoveState;

    PlayerGimmick_ApplySpringVelocity(p);
    curMoveState = p->moveState;
    if (curMoveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
        p->moveState = (curMoveState & ((u32)~(MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_SPINNING))) | MOVE_FLAG_TAG_ACTION_CHARGED;
        p->identityBits.animState = PAS_TAG_ACTION_JUMP;
        Player_ResizeToStandingHitbox(p);
        bodySprite = p->bodyDraw;
        bodySprite->s.frameFlags &= ~0x4000;
        p->stateFn = PlayerState_TagChargedAirborne;
        PlayerState_TagChargedAirborne(p);
        return;
    }
    p->identityBits.animState = PAS_LAUNCH_FORWARD;
    p->stateFn = PlayerState_AirborneLaunched;
    if ((PlayerTag_HandleChargeInput(p) << 0x10) == 0) {
        PlayerAnim_UpdateJumpPhase(p);
        Player_ApplyAirSteering(p);
        if ((Player_EnforceStageBounds(p) << 0x10) == 0) {
            Player_ApplyGravity(p);
            Player_MoveByVelocity(p);
            Player_LevelAirRotation(p);
            Player_AirCollideTerrain(p);
            Player_LandOnObjectIfStanding(p);
        }
    }
}

void PlayerGimmick_SpringLaunchDownward(PlayerActor *p)
{
    PlayerGimmick_ApplySpringVelocity(p);
    if (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
        p->moveState = (p->moveState & ((u32)~(MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_SPINNING))) | MOVE_FLAG_TAG_ACTION_CHARGED;
        p->identityBits.animState = PAS_TAG_ACTION_JUMP;
        Player_ResizeToStandingHitbox(p);
        p->bodyDraw->s.frameFlags &= ~0x4000;
        p->stateFn = PlayerState_TagChargedAirborne;
        PlayerState_TagChargedAirborne(p);
        return;
    }
    p->identityBits.animState = PAS_FALL;
    p->stateFn = PlayerState_AirborneLaunched;
    if ((PlayerTag_HandleChargeInput(p) << 0x10) == 0) {
        PlayerAnim_UpdateJumpPhase(p);
        Player_ApplyAirSteering(p);
        if ((Player_EnforceStageBounds(p) << 0x10) == 0) {
            Player_ApplyGravity(p);
            Player_MoveByVelocity(p);
            Player_LevelAirRotation(p);
            Player_AirCollideTerrain(p);
            Player_LandOnObjectIfStanding(p);
        }
    }
}

void PlayerGimmick_SpringLaunchFastHammerBoost(PlayerActor *p)
{
    PlayerGimmick_ApplySpringVelocity(p);
    p->qSpeedAirX += p->qSpeedAirX >> 1;
    p->qSpeedAirY += p->qSpeedAirY >> 1;
    p->identityBits.animState = PAS_LAUNCH_FORWARD;
    p->stateFn = PlayerState_AirborneLaunched;

    if (!PlayerTag_HandleChargeInput(p)) {
        PlayerAnim_UpdateJumpPhase(p);
        Player_ApplyAirSteering(p);
        if (!Player_EnforceStageBounds(p)) {
            Player_ApplyGravity(p);
            Player_MoveByVelocity(p);
            Player_LevelAirRotation(p);
            Player_AirCollideTerrain(p);
            Player_LandOnObjectIfStanding(p);
        }
    }
}

void PlayerGimmick_SpringLaunchDownwardHammerBoost(PlayerActor *p)
{
    PlayerGimmick_ApplySpringVelocity(p);
    p->qSpeedAirX += p->qSpeedAirX >> 1;
    p->qSpeedAirY += p->qSpeedAirY >> 1;
    p->identityBits.animState = PAS_FALL;
    p->stateFn = PlayerState_AirborneLaunched;

    if (!PlayerTag_HandleChargeInput(p)) {
        PlayerAnim_UpdateJumpPhase(p);
        Player_ApplyAirSteering(p);
        if (!Player_EnforceStageBounds(p)) {
            Player_ApplyGravity(p);
            Player_MoveByVelocity(p);
            Player_LevelAirRotation(p);
            Player_AirCollideTerrain(p);
            Player_LandOnObjectIfStanding(p);
        }
    }
}

void PlayerGimmick_ApplySpringVelocity(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    s16 qSpeedFactorX;
    s32 powerIndex;
    s16 qSpeedFactorY;
    u32 moveState;
    u32 direction;
    u8 springParams;

    springParams = p->gimmickArg;
    direction = springParams >> 4;
    powerIndex = 0xF & springParams;
    moveState = p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState &= ~(MOVE_FLAG_OBJECT_CONTROLLED | MOVE_FLAG_IGNORE_INPUT);
    p->moveState |= MOVE_FLAG_IN_AIR;
    p->moveState |= moveState;
    qSpeedFactorX = kSpringLaunchVectors[direction][0];
    qSpeedFactorY = kSpringLaunchVectors[direction][1];

    if (MOVE_FLAG_GRAVITY_FLIPPED & p->moveState) {
        qSpeedFactorY = -qSpeedFactorY;
    }

    if (qSpeedFactorX != 0) {
        p->qSpeedAirX = (qSpeedFactorX * kSpringLaunchSpeeds[powerIndex]) >> 4;
        if (p->qSpeedAirX < 0) {
            p->moveState |= MOVE_FLAG_FACING_LEFT;
        } else if (p->qSpeedAirX > 0) {
            p->moveState &= ~MOVE_FLAG_FACING_LEFT;
        }
    }

    if (qSpeedFactorY != 0) {
        p->qSpeedAirY = (qSpeedFactorY * kSpringLaunchSpeeds[powerIndex]) >> 4;
    }
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;
    p->identityBits.launchedIntoAir = 1;
    p->identityBits.animPattern = 0;
    p->identityBits.grindRailId = 0;
}

void PlayerGimmick_StartSpringRise(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    s16 qSpeedFactorX;
    s32 unusedPowerIndex;
    s16 qSpeedFactorY;
    u32 moveState;
    u32 unusedDirIndex;
    u8 unusedSpringParams;

    moveState = p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState &= ~(MOVE_FLAG_OBJECT_CONTROLLED | MOVE_FLAG_IGNORE_INPUT | MOVE_FLAG_ON_ENTITY);
    p->touchedSprite = NULL;
    p->moveState |= MOVE_FLAG_IN_AIR;
    p->moveState |= moveState;
    Player_ResizeToStandingHitbox(p);

    p->identityBits.grindRailId = 0;
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;

    if (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
        p->moveState &= ~(MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_SPINNING);
        p->moveState |= MOVE_FLAG_TAG_ACTION_CHARGED;
        p->identityBits.animState = PAS_TAG_ACTION_JUMP;
        Player_ResizeToStandingHitbox(p);
        p->bodyDraw->s.frameFlags &= ~0x4000;
        p->stateFn = PlayerState_TagChargedAirborne;
        PlayerState_TagChargedAirborne(p);
    } else {
        p->identityBits.animState = PAS_JUMP;
        p->identityBits.animPattern = 0;
        p->stateFn = PlayerState_LaunchUpAirborne;
        PlayerState_LaunchUpAirborne(p);
    }
}

void PlayerGimmick_LaunchFromRamp(PlayerActor *p, s16 qAddSpeedX, s16 qAddSpeedY)
{
    PlayerDrawBlock **bodySpritePtr;
    PlayerDrawBlock *bodySprite;
    PlayerDrawBlock *chargedBodySprite;
    u32 moveState;
    u32 curMoveState;
    u8 *unusedPtr;

    moveState = p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED;
    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);
    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState &= ~(MOVE_FLAG_OBJECT_CONTROLLED | MOVE_FLAG_IGNORE_INPUT | MOVE_FLAG_ON_ENTITY);
    p->touchedSprite = NULL;
    p->moveState |= (MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAG_IN_AIR);
    p->moveState |= moveState;
    bodySpritePtr = &p->bodyDraw;
    bodySprite = *bodySpritePtr;
    bodySprite->s.frameFlags &= ~0x4000;
    p->qSpeedAirX += qAddSpeedX;
    p->qSpeedAirY = qAddSpeedY - Q(4.875);
    PlayerSfx_Start(p, SFX_LAUNCH_PAD);
    curMoveState = p->moveState;
    if (curMoveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
        p->moveState = (curMoveState & ((u32)~(MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_SPINNING))) | MOVE_FLAG_TAG_ACTION_CHARGED;
        p->identityBits.animState = PAS_TAG_ACTION_JUMP;
        Player_ResizeToStandingHitbox(p);
        chargedBodySprite = *bodySpritePtr;
        chargedBodySprite->s.frameFlags &= ~0x4000;
        p->stateFn = PlayerState_TagChargedAirborne;
        PlayerState_TagChargedAirborne(p);
        return;
    }
    p->identityBits.launchedIntoAir = 1;
    p->identityBits.animState = PAS_LAUNCH_DASH;
    p->stateFn = PlayerState_LaunchUpAirborne;
    PlayerState_LaunchUpAirborne(p);
}

void PlayerGimmick_JumpOffLiftHandle(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    u8 *unusedPtr;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);
    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState = (p->moveState | MOVE_FLAGS_JUMPING) & ~MOVE_FLAG_OBJECT_CONTROLLED;
    Player_ResizeToCurledHitbox(p);
    p->identityBits.animState = PAS_SPIN_JUMP_SLOW;
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;
    p->stateFn = PlayerState_Airborne;
    if ((PlayerTag_HandleChargeInput(p) << 0x10) == 0) {
        PlayerAnim_UpdateJumpPhase(p);
        Player_ApplyAirSteering(p);
        if ((Player_EnforceStageBounds(p) << 0x10) == 0) {
            Player_ApplyGravity(p);
            Player_MoveByVelocity(p);
            Player_LevelAirRotation(p);
            Player_AirCollideTerrain(p);
            Player_LandOnObjectIfStanding(p);
        }
    }
}

void PlayerGimmick_GrabLiftHandle(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    u8 *unusedPtrA;
    u8 *unusedPtrB;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState = (p->moveState & ~MOVE_FLAGS_JUMPING) | (MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_OBJECT_CONTROLLED);
    Player_ResizeToCurledHitbox(p);
    p->identityBits.animState = PAS_HANG_HANDLE;
    p->identityBits.grindRailId = 0;
    p->identityBits.launchedIntoAir = 0;
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;
    p->stateFn = PlayerState_Halted;
    PlayerState_Halted(p);
}

void PlayerGimmick_EnterCorkscrew(PlayerActor *p)
{
    PlayerDrawBlock *unusedBodySprite;
    u8 *unusedPtrA;
    u8 *unusedPtrB;
    u32 moveState = p->moveState & MOVE_FLAG_SPINNING;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState = (p->moveState & ~(MOVE_FLAG_PUSHING | MOVE_FLAG_IN_AIR)) | moveState;

    if (!(p->moveState & MOVE_FLAG_SPINNING)) {
        p->identityBits.animState = PAS_CORKSCREW_RUN;
    }
    p->identityBits.grindRailId = 0;
    p->identityBits.launchedIntoAir = 0;
    p->stateFn = PlayerGimmick_StateCorkscrew;
    PlayerGimmick_StateCorkscrew(p);
}

void PlayerGimmick_StateCorkscrew(PlayerActor *p)
{
    u16 theta;
    s32 isLeftOfStart;
    s16 distThenFrame;
    s32 cosValue;
    s32 cosValueB;
    s32 v;

    if (p->qWorldX < p->qAnchorX) {
        distThenFrame = I(p->qAnchorX - p->qWorldX);
        isLeftOfStart = 1;
    } else {
        distThenFrame = I(p->qWorldX - p->qAnchorX);
        isLeftOfStart = 0;
    }

    if (ABS(p->qSpeedGround) < Q(4)) {
        if (!(p->moveState & MOVE_FLAG_SPINNING)) {
            p->stateFn = Player_EnterIdle;
        } else {
            p->stateFn = Player_EnterSpinFall;
        }

        return;
    }

    Player_HandleGroundRunInput(p);

    if (!Player_TryJump(p)) {
        Player_MoveByVelocity(p);
        p->qSpeedAirX = p->qSpeedGround;
        theta = ((((distThenFrame << 16) >> 6) + 0x1000) / 288);
        cosValue = COS(theta & 0x3FF);
        cosValueB = (0x26 - p->spriteOffsetY);
        v = cosValue;
        v *= cosValueB;
        v >>= 6;
        v -= Q(35);
        p->qWorldY = p->qAnchorY + v;

        if (!(p->moveState & MOVE_FLAG_SPINNING)) {
            p->identityBits.animState = PAS_CORKSCREW_RUN;
            p->identityBits.animIndex = kPlayerCharAnimBases[p->identityBits.character] + 0x81;
            distThenFrame = ((unsigned)((theta & 0x3FF) * 11) >> 10);
            if (isLeftOfStart == 0) {
                p->identityBits.animPattern = 00 + distThenFrame;
            } else {
                p->identityBits.animPattern = 10 - distThenFrame;
            }
        } else {
            p->identityBits.animState = PAS_ROLL;
        }
    }
}

void PlayerGimmick_GrabBungeeCord(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    u8 *unusedPtr;

    Player_ResizeToStandingHitbox(p);
    p->moveState = (p->moveState & ~(MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAG_SPINNING)) | MOVE_FLAG_NO_PLAYER_BUMP;
    PlayerTag_AbortCharge(p);
    p->identityBits.animState = PAS_BUNGEE_CORD;
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;
    p->rotation = 0;
    p->qSpeedGround = 0;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = Q(5);
    p->identityBits.grindRailId = 0;
    p->identityBits.launchedIntoAir = 0;
    p->stateFn = PlayerGimmick_StateBungeeCord;
    PlayerGimmick_StateBungeeCord(p);
}

void PlayerGimmick_StateBungeeCord(PlayerActor *p)
{
    if (p->qSpeedAirY <= -Q(10)) {
        p->identityBits.launchedIntoAir = 1;
        p->stateFn = Player_EnterLaunchUp;
        p->moveState &= ~MOVE_FLAG_ON_ENTITY;
        p->touchedSprite = NULL;
        PlayerSfx_Start(p, SFX_BUNGEE_CORD);
    } else {
        if (p->qSpeedAirY > 0) {
            p->qSpeedAirY -= 24;
        } else if (p->qSpeedAirY > -Q(10)) {
            p->qSpeedAirY -= 80;
        }

        if (!Player_EnforceStageBounds(p)) {
            Player_MoveByVelocity(p);

            if ((p->qSpeedAirY > 0) && Player_TryJump(p)) {
                p->moveState &= ~MOVE_FLAG_ON_ENTITY;
                p->touchedSprite = NULL;
            }
        }
    }
}

void PlayerGimmick_GrabWaggleCoil(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    u8 *unusedPtr;

    Player_ResizeToStandingHitbox(p);
    p->moveState = (p->moveState & ((u32)~(MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING))) | MOVE_FLAG_NO_PLAYER_BUMP;
    PlayerTag_AbortCharge(p);
    p->identityBits.animState = PAS_COIL_LAUNCH;
    p->identityBits.animPattern = 0;
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;
    p->rotation = 0;
    p->qSpeedGround = 0;
    p->qSpeedAirX = Q(0);
    p->qSpeedAirY = Q(0);
    p->identityBits.grindRailId = 0;
    p->identityBits.launchedIntoAir = 0;
    p->stateFn = PlayerGimmick_StateWaggleCoil;
    PlayerGimmick_StateWaggleCoil(p);
}

void PlayerGimmick_StateWaggleCoil(PlayerActor *p)
{
    if (p->bodyDraw->s.frameFlags & 0x4000) {
        p->qSpeedAirX = Q(3.5);
        p->qSpeedAirY = -Q(6);

        if (MOVE_FLAG_FACING_LEFT & p->moveState) {
            p->qWorldX += Q(20);
        } else {
            p->qSpeedAirX = -p->qSpeedAirX;
            p->qWorldX -= Q(20);
        }
        p->qWorldY -= Q(20);
        p->moveState = MOVE_FLAG_IN_AIR | (~((MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_ON_ENTITY)) & p->moveState);
        p->touchedSprite = NULL;
        p->identityBits.animPattern = 1;
        p->stateFn = Player_EnterFall;
    }
}

void PlayerGimmick_GrabPole(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    u8 *unusedPtr;

    Player_ResizeToStandingHitbox(p);
    p->moveState = (p->moveState & 0xFDFFFFD1);
    PlayerTag_AbortCharge(p);
    p->identityBits.animState = PAS_POLE_SLIDE;
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;
    p->rotation = 0;
    p->qSpeedGround = 0;
    p->qSpeedAirX = Q(0);
    p->qSpeedAirY = Q(1);
    p->identityBits.grindRailId = 0;
    p->identityBits.launchedIntoAir = 0;
    PlayerSfx_Start(p, SFX_POLE_SLIDE);
    p->stateFn = PlayerGimmick_StatePoleSlide;
    PlayerGimmick_StatePoleSlide(p);
}

void PlayerGimmick_StatePoleSlide(PlayerActor *p)
{
    s32 dir;

    Player_MoveByVelocity(p);
    if (Player_TryJump(p)) {
        PlayerSfx_Stop(p, SFX_POLE_SLIDE);

        if (DPAD_LEFT & p->heldKeys) {
            dir = 0;
        } else {
            dir = 1;
        }

        p->qSpeedAirX = Q(3);
        if (dir == 0) {
            p->qSpeedAirX = -p->qSpeedAirX;
        }

        p->qWorldX += p->qSpeedAirX * 2;
        p->qSpeedAirY = -Q(1);
        p->moveState |= MOVE_FLAG_IN_AIR;
        p->stateFn = Player_EnterSpinFall;
    }
}

void PlayerGimmick_StartBarSpinSlideRight(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    u8 *unusedPtr;

    Player_SetStandingHitbox(p);
    p->moveState = (p->moveState & 0xFDFFFFD1) | MOVE_FLAG_NO_PLAYER_BUMP;
    PlayerTag_AbortCharge(p);
    p->identityBits.animState = PAS_SPIN_HANG;
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;
    p->rotation = 0;
    p->qSpeedGround = 0;

    if (p->qSpeedAirX < 0) {
        p->qSpeedAirX = -Q(1);
    } else {
        p->qSpeedAirX = +Q(1);
    }

    p->qSpeedAirY = Q(0);
    p->identityBits.grindRailId = 0;
    p->identityBits.launchedIntoAir = 0;
    PlayerSfx_Start(p, SFX_BAR_SLIDE);
    p->stateFn = PlayerGimmick_StateBarSpinSlideRight;
    PlayerGimmick_StateBarSpinSlideRight(p);
}

void PlayerGimmick_StateBarSpinSlideRight(PlayerActor *p)
{
    u8 tempUnk26;

    p->rotation += 8;
    p->identityBits.animPattern = p->rotation / 26U;
    tempUnk26 = p->rotation;
    p->rotation = 0;
    Player_MoveByVelocity(p);
    if (Player_TryJump(p)) {
        PlayerSfx_Stop(p, SFX_BAR_SLIDE);
        p->qSpeedAirX = 0;
        if (tempUnk26 & 0x80) {
            p->qSpeedAirY = +Q(7);
        } else {
            p->qSpeedAirY = -Q(7);
        }

        if (MOVE_FLAG_GRAVITY_FLIPPED & p->moveState) {
            p->qWorldY -= (p->qSpeedAirY * 2);
        } else {
            p->qWorldY += (p->qSpeedAirY * 2);
        }

        p->moveState = MOVE_FLAG_IN_AIR | ((~MOVE_FLAG_NO_PLAYER_BUMP) & p->moveState);
        p->stateFn = Player_EnterSpinFall;
        return;
    } else {
        Player_AirCollideTerrain(p);
        p->rotation = tempUnk26;
    }
}

void PlayerGimmick_StartBarSpinSlideLeft(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;

    Player_SetStandingHitbox(p);
    p->moveState &= ~(MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_ON_ENTITY | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->moveState |= MOVE_FLAG_NO_PLAYER_BUMP;
    PlayerTag_AbortCharge(p);
    p->identityBits.animState = PAS_SPIN_HANG;
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~FRAME_BIT_MASK_ANIM_OVER;
    p->rotation = 0;
    p->qSpeedGround = 0;

    if (p->qSpeedAirX < 0) {
        p->qSpeedAirX = -Q(1);
    } else {
        p->qSpeedAirX = +Q(1);
    }

    p->qSpeedAirY = Q(0);
    p->identityBits.grindRailId = 0;
    p->identityBits.launchedIntoAir = 0;
    PlayerSfx_Start(p, SFX_BAR_SLIDE);
    p->stateFn = PlayerGimmick_StateBarSpinSlideLeft;
    PlayerGimmick_StateBarSpinSlideLeft(p);
}

void PlayerGimmick_StateBarSpinSlideLeft(PlayerActor *p)
{
    u8 tempUnk26;

    p->rotation += 8;
    p->identityBits.animPattern = 9 - (p->rotation / 26U);
    tempUnk26 = p->rotation;
    p->rotation = 0;
    Player_MoveByVelocity(p);
    if (Player_TryJump(p)) {
        PlayerSfx_Stop(p, SFX_BAR_SLIDE);
        p->qSpeedAirX = 0;
        if (tempUnk26 & 0x80) {
            p->qSpeedAirY = +0x700;
        } else {
            p->qSpeedAirY = -0x700;
        }

        if (MOVE_FLAG_GRAVITY_FLIPPED & p->moveState) {
            p->qWorldY = p->qWorldY - (p->qSpeedAirY * 2);
        } else {
            p->qWorldY = p->qWorldY + (p->qSpeedAirY * 2);
        }

        p->moveState = MOVE_FLAG_IN_AIR | (~MOVE_FLAG_NO_PLAYER_BUMP & p->moveState);
        p->stateFn = Player_EnterSpinFall;
        return;
    } else {
        Player_AirCollideTerrain(p);
        p->rotation = tempUnk26;
    }
}

void PlayerGimmick_StartBarSpin(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    u8 *unusedPtr;

    u8 tempUnk26 = p->rotation;
    p->rotation = 0;
    Player_ResizeToStandingHitbox(p);
    p->moveState = (p->moveState & 0xFDFFFFD1) | MOVE_FLAG_NO_PLAYER_BUMP;
    PlayerTag_AbortCharge(p);
    p->identityBits.animState = PAS_SPIN_HANG;
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;
    p->qSpeedGround = 0;

    p->qSpeedAirX = Q(0);
    p->identityBits.grindRailId = 0;
    p->identityBits.launchedIntoAir = 0;
    p->rotation = tempUnk26;
    PlayerSfx_Start(p, SFX_BAR_SPIN);
    p->stateFn = PlayerGimmick_StateBarSpin;
    PlayerGimmick_StateBarSpin(p);
}

void PlayerGimmick_StateBarSpin(PlayerActor *p)
{
    PlayerDrawBlock *unusedSpriteA;
    PlayerDrawBlock *unusedSpriteB;
    PlayerDrawBlock *unusedSpriteC;
    PlayerDrawBlock *unusedSpriteD;
    PlayerDrawBlock *unusedSpriteE;
    PlayerDrawBlock **unusedSpritePtrA;
    PlayerDrawBlock **unusedSpritePtrB;
    PlayerDrawBlock **unusedSpritePtrC;
    s16 *unusedCounterPtr;
    s32 unusedValueA;
    s32 unusedValueB;
    u32 unusedFlags;
    u8 tempUnk26;
    s32 unusedValueC;

    p->rotation += 8;
    p->idleLookTimer += 8;

    p->identityBits.animPattern = (0x80 & p->rotation) ? (((p->rotation - 128) / 26) + 5) : (((p->rotation + 000) / 26) + 0);

    tempUnk26 = p->rotation;
    p->rotation = 0;
    p->qWorldY = p->qAnchorY + COS_AS_Q8(tempUnk26 * 4) * 24;

    if (p->idleLookTimer > 0x180) {
        p->qSpeedAirX = 0;

        if (tempUnk26 & 0x80) {
            p->qSpeedAirY -= Q(8);
        } else {
            p->qSpeedAirY += Q(3);
        }

        p->qWorldY += p->qSpeedAirY * 2;
        p->bodyDraw->s.frameFlags &= 0xFFFFCFFF;
        p->bodyDraw->s.frameFlags |= 0x1000;
        p->moveState |= MOVE_FLAG_IN_AIR;
        p->stateFn = Player_EnterSpinFall;
        PlayerSfx_Stop(p, SFX_BAR_SPIN);
        return;
    }
    if (0x80 & tempUnk26) {
        p->bodyDraw->s.frameFlags &= 0xFFFFCFFF;
        p->bodyDraw->s.frameFlags |= 0x2000;
    } else {
        p->bodyDraw->s.frameFlags &= 0xFFFFCFFF;
        p->bodyDraw->s.frameFlags |= 0x1000;
    }
    Player_AirCollideTerrain(p);
    p->rotation = tempUnk26;
}

void PlayerGimmick_EnterWaterCannon(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    u8 *unusedPtr;

    Player_ResizeToCurledHitbox(p);
    p->moveState = (p->moveState & ((u32)~(MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_ON_ENTITY | MOVE_FLAG_NO_AIR_CONTROL))) | (MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAGS_JUMPING);
    p->identityBits.animState = PAS_ROLL;
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;
    PlayerTag_AbortCharge(p);
    p->rotation = 0;
    p->qSpeedGround = 0;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    p->idleLookTimer = 0x3C;
    p->identityBits.grindRailId = 0;
    p->identityBits.launchedIntoAir = 0;
    p->moveState |= MOVE_FLAG_NO_PLAYER_BUMP;
    p->stateFn = PlayerGimmick_StateWaterCannonLoad;
    PlayerGimmick_StateWaterCannonLoad(p);
}

void PlayerGimmick_StateWaterCannonLoad(PlayerActor *p)
{
    s32 qTargetX;
    s32 qTargetY;

    qTargetX = p->qAnchorX;
    qTargetY = p->qAnchorY - Q(24);

    if (p->qWorldX > qTargetX) {
        p->qWorldX -= Q(1);
    }

    if (p->qWorldX < qTargetX) {
        p->qWorldX += Q(1);
    }

    if (p->qWorldY > qTargetY) {
        p->qWorldY -= Q(1);
    }

    if (p->qWorldY < qTargetY) {
        p->qWorldY += Q(1);
    }

    p->identityBits.hideLimbsOnce = 1;
    if (--p->idleLookTimer == 0) {
        p->qSpeedAirX = +Q(0);
        p->qSpeedAirY = -Q(11);
        p->moveState &= ~MOVE_FLAG_NO_PLAYER_BUMP;
        p->identityBits.animState = PAS_SPIN_JUMP_SLOW;
        p->stateFn = Player_EnterCurledBounce;
    }
}

void PlayerGimmick_EnterSpecialSpringLaunch(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    u8 *unusedPtrA;
    u8 *unusedPtrB;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);
    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState |= MOVE_FLAG_IGNORE_INPUT;
    p->moveState |= (MOVE_FLAG_EXITING_ACT | MOVE_FLAG_IN_AIR);
    p->qSpeedAirX = +Q(0);
    p->qSpeedAirY = -Q(5);
    PlayerTag_AbortCharge(p);
    p->identityBits.animState = PAS_JUMP;
    p->identityBits.animPattern = 0;
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;
    p->idleLookTimer = 0;
    p->identityBits.grindRailId = 0;
    p->identityBits.launchedIntoAir = 0;
    gCameraState.limitLeft = gCameraState.x;
    gCameraState.maxX = gCameraState.x + DISPLAY_WIDTH;
    gCameraState.limitTop = gCameraState.y;
    gCameraState.limitBottom = gCameraState.y + DISPLAY_HEIGHT;
    p->stateFn = PlayerGimmick_StateSpecialSpringFlight;
    PlayerGimmick_StateSpecialSpringFlight(p);
}

void PlayerGimmick_StateSpecialSpringFlight(PlayerActor *p)
{
    Player_MoveByVelocity(p);

    // TODO: Macro!
    if (((gCameraState.x - 32) > I(p->qWorldX)) || ((gCameraState.x + (DISPLAY_WIDTH + 32)) < I(p->qWorldX)) || (((gCameraState.y - 32) > I(p->qWorldY)))
        || (((gCameraState.y + (DISPLAY_HEIGHT + 32)) < I(p->qWorldY)))) {
        p->qSpeedAirX = 0;
        p->qSpeedAirY = 0;
        p->qSpeedGround = 0;
        p->idleLookTimer++;
    }

    if (p->idleLookTimer > 89) {
        SpecialStageEntry_Create(p->identityBits.character);
        p->stateFn = PlayerState_AwaitStageExit;
    }
}

// Used by Special Spring, ACT_LOOP_VAR Ring and Final ZONE_LOOP_VAR Ring.
void PlayerGimmick_EnterWarpRing(PlayerActor *p)
{
    s16 *unusedCounterPtr;
    u8 *unusedPtrA;
    u8 *unusedPtrB;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);
    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState |= MOVE_FLAG_IGNORE_INPUT;
    p->moveState |= MOVE_FLAG_INVISIBLE;
    p->moveState |= MOVE_FLAG_EXITING_ACT | MOVE_FLAG_IN_AIR;
    PlayerTag_AbortCharge(p);
    PlayerBoost_Cancel(p);
    gStageData.stageState = STAGE_STATE_WARPING;
    p->identityBits.animState = PAS_SPIN_DASH;
    p->idleLookTimer = 90;
    p->identityBits.grindRailId = 0;
    p->identityBits.launchedIntoAir = 0;
    p->qSpeedGround = 0;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    if (gStageData.playerIndex != 0) {
        p->idleLookTimer += 30;
    }
    PlayerFx_SpawnWarpRingBurst(p);
    gCameraState.limitLeft = gCameraState.x;
    gCameraState.maxX = gCameraState.x + DISPLAY_WIDTH;
    gCameraState.limitTop = gCameraState.y;
    gCameraState.limitBottom = gCameraState.y + DISPLAY_HEIGHT;
    PlayerFlight_StopLoopSfx(p);
    p->stateFn = PlayerGimmick_StateActRingWarp;
    PlayerGimmick_StateActRingWarp(p);
}

void PlayerGimmick_EnterFactoryRingWarp(PlayerActor *p)
{
    u8 *unusedPtrA;
    u8 *unusedPtrB;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);
    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState |= MOVE_FLAG_IGNORE_INPUT;
    p->moveState |= MOVE_FLAG_INVISIBLE;
    p->moveState |= MOVE_FLAG_EXITING_ACT | MOVE_FLAG_IN_AIR;
    gStageData.stageState = STAGE_STATE_WARPING;
    PlayerTag_AbortCharge(p);
    PlayerBoost_Cancel(p);
    gCameraState.limitLeft = gCameraState.x;
    gCameraState.maxX = gCameraState.x + DISPLAY_WIDTH;
    gCameraState.limitTop = gCameraState.y;
    gCameraState.limitBottom = gCameraState.y + DISPLAY_HEIGHT;
    p->identityBits.animState = PAS_SPIN_DASH;
    p->idleLookTimer = 90;
    p->identityBits.grindRailId = 0;
    p->identityBits.launchedIntoAir = 0;
    p->qSpeedGround = 0;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    PlayerFx_SpawnWarpRingBurst(p);
    PlayerFlight_StopLoopSfx(p);
    p->stateFn = PlayerGimmick_StateFactoryRingWarp;
    PlayerGimmick_StateFactoryRingWarp(p);
}

void PlayerGimmick_EnterBonusUfoWarp(PlayerActor *p)
{
    u8 *unusedPtrA;
    u8 *unusedPtrB;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);
    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    PlayerTag_AbortCharge(p);
    p->moveState |= MOVE_FLAG_IGNORE_INPUT;
    p->moveState |= MOVE_FLAG_EXITING_ACT | MOVE_FLAG_IN_AIR;
    p->idleLookTimer = 90;
    p->identityBits.grindRailId = 0;
    p->identityBits.launchedIntoAir = 0;
    p->identityBits.animState = PAS_ROLL;
    p->stateFn = PlayerGimmick_StateBonusUfoWarp;
    PlayerGimmick_StateBonusUfoWarp(p);
}

void PlayerGimmick_InitSuctionIntake(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    u8 *unusedPtr;

    Player_ResizeToCurledHitbox(p);
    p->moveState = (p->moveState & ((u32)~(MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_ON_ENTITY))) | (MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAGS_JUMPING);
    p->identityBits.animState = PAS_ROLL;
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;
    PlayerTag_AbortCharge(p);
    p->rotation = 0;
    p->qSpeedGround = 0;
    p->idleLookTimer = 0x3C;
    p->identityBits.grindRailId = 0;
    p->identityBits.launchedIntoAir = 0;
}

void PlayerGimmick_StateSuctionTravel(PlayerActor *p)
{
    u8 *unusedPtr;

    if (p->moveState & MOVE_FLAG_IN_AIR) {
        p->qWorldX += p->qSpeedAirX;
        p->qWorldY += p->qSpeedAirY;
        Player_LandOnFloorOrCeiling(p);
        Player_AirCollideTerrain(p);
        if (!(p->moveState & MOVE_FLAG_IN_AIR)) {
            p->identityBits.animState = PAS_ROLL;
            p->stateFn = PlayerGimmick_StateSuctionTravel;
        }
    } else {
        p->qSpeedGround = Q(12);
        p->qSpeedAirX = FIXED_MUL_8(p->qSpeedGround, COS_AS_Q8(p->rotation * 4));
        p->qSpeedAirY = Q(0);
        p->qSpeedAirY = FIXED_MUL_8(p->qSpeedGround, SIN_AS_Q8(p->rotation * 4));
        PlayerGimmick_SuctionTravelPushOutOfWall(p);
        p->qWorldX += p->qSpeedAirX;
        p->qWorldY += p->qSpeedAirY;
        Player_FollowGroundChecked(p);
    }
}

void PlayerGimmick_SuctionTravelPushOutOfWall(PlayerActor *p)
{
    s32 quadrant;
    s32 qWallDist;
    s32 qNewX;
    s32 probeAngleOffset;
    u8 probeAngle;

    probeAngleOffset = 0x40;
    if ((s32)p->qSpeedGround >= 0) {
        probeAngleOffset = 0xC0;
    }
    probeAngle = p->rotation + probeAngleOffset;
    qWallDist = Q(Player_ProbeTerrainAtAngle(probeAngle, p));
    if (qWallDist <= 0) {
        quadrant = (s32)((probeAngle + 0x20) & 0xC0) >> 6;
        switch (quadrant) {
            case 0:
                p->qWorldY += qWallDist;
                p->qSpeedAirY = (s16)quadrant;
                return;
            case 1:
                qNewX = p->qWorldX - qWallDist;
                p->qWorldX = qNewX;
                p->qSpeedAirX = 0;
                break;
            case 2:
                p->qWorldY -= qWallDist;
                p->qSpeedAirY = 0;
                return;
            case 3:
                qNewX = p->qWorldX + qWallDist;
                p->qWorldX = qNewX;
                p->qSpeedAirX = 0;
                break;
        }
    }
}

void PlayerGimmick_StateSuctionExitApproach(PlayerActor *p)
{
    s32 qSomeX;
    s32 qSomeY;

    qSomeX = p->qAnchorX;
    qSomeY = p->qAnchorY;
    if (p->qWorldX > qSomeX) {
        p->qWorldX -= Q(5);
        if (p->qWorldX < qSomeX) {
            p->qWorldX = qSomeX;
            goto block_3;
        }
    } else {
    block_3:
        if (p->qWorldX < qSomeX) {
            p->qWorldX += Q(5);
            if (p->qWorldX > qSomeX) {
                p->qWorldX = qSomeX;
            }
        }
    }

    if (p->qWorldY > qSomeY) {
        p->qWorldY -= Q(5);

        if (p->qWorldY < qSomeY) {
            p->qWorldY = qSomeY;
            goto block_9;
        }
    } else {
    block_9:
        if (p->qWorldY < qSomeY) {
            p->qWorldY += Q(5);
            if (p->qWorldY > qSomeY) {
                p->qWorldY = qSomeY;
            }
        }
    }

    if (--p->idleLookTimer == 0) {
        StageAudio_PlaySong(SFX_SUCTION_EXIT);
        p->idleLookTimer = 0xA;
        p->qWorldX = qSomeX;
        p->qWorldY = qSomeY;
        p->stateFn = PlayerGimmick_StateSuctionShotFly;
        PlayerGimmick_StateSuctionShotFly(p);
    }
}

void PlayerGimmick_MountWheelClockwise(PlayerActor *p)
{
    u32 unusedMoveState;
    u8 *unusedPtr;

    p->moveState &= ((u32)~(MOVE_FLAG_TAG_PAIRED | MOVE_FLAGS_JUMPING));
    Player_ResizeToStandingHitbox(p);
    p->identityBits.animState = PAS_CART_RIDE;
    gPlayers[p->identityBits.partnerIndex].moveState &= ~MOVE_FLAG_TAG_PAIRED;
    p->identityBits.grindRailId = 0;
    p->identityBits.launchedIntoAir = 0;
    p->qSpeedGround = 0;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    p->stateFn = PlayerGimmick_StateWheelClockwise;
    PlayerGimmick_StateWheelClockwise(p);
}

void PlayerGimmick_StateWheelClockwise(PlayerActor *p)
{
    u16 unusedSinValue;
    u16 unusedCosValue;
    u8 angle;

    angle = p->rotation;
    if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
        angle = (u8)((u32)(((0 - angle) << 0x18) + 0x80000000) >> 0x18);
    }
    if ((Player_TryJump(p) << 0x10) != 0) {
        p->qWorldX = p->qAnchorX + (SIN_AS_Q8(angle * 4) << 6);
        p->qWorldY = p->qAnchorY - (COS_AS_Q8(angle * 4) << 6);
        p->qSpeedGround = 0;
        p->qSpeedAirX = 0;
        p->qSpeedAirY = 0;
        p->moveState |= MOVE_FLAG_IN_AIR;
        return;
    }

    if (DPAD_LEFT & p->heldKeys) {
        p->identityBits.animState = PAS_RUN;
        p->qSpeedGround = -Q(3);
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            p->moveState &= ~MOVE_FLAG_FACING_LEFT;
        } else {
            p->moveState |= MOVE_FLAG_FACING_LEFT;
        }
    } else if (DPAD_RIGHT & p->heldKeys) {
        angle += 4;
        p->identityBits.animState = PAS_RUN;
        p->qSpeedGround = +Q(6);
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            p->moveState |= MOVE_FLAG_FACING_LEFT;
        } else {
            p->moveState &= ~MOVE_FLAG_FACING_LEFT;
        }
    } else {
        angle += 2;
        p->qSpeedGround = Q(0);
        p->identityBits.animState = PAS_CART_RIDE;
    }
    p->qWorldX = p->qAnchorX + (0x34 * SIN_AS_Q8(angle * 4));
    p->qWorldY = p->qAnchorY - (0x34 * COS_AS_Q8(angle * 4));
    if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
        angle = (u8)((u32)(((0 - angle) << 0x18) + 0x80000000) >> 0x18);
    }
    p->rotation = angle & 0xFE;
}

void PlayerGimmick_MountWheelCounterClockwise(PlayerActor *p)
{
    u32 unusedMoveState;
    u8 *unusedPtr;

    p->moveState &= ((u32)~(MOVE_FLAG_TAG_PAIRED | MOVE_FLAGS_JUMPING));
    Player_ResizeToStandingHitbox(p);
    p->identityBits.animState = PAS_CART_RIDE;
    gPlayers[p->identityBits.partnerIndex].moveState &= ~MOVE_FLAG_TAG_PAIRED;
    p->identityBits.grindRailId = 0;
    p->identityBits.launchedIntoAir = 0;
    p->qSpeedGround = 0;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    p->stateFn = PlayerGimmick_StateWheelCounterClockwise;
    PlayerGimmick_StateWheelCounterClockwise(p);
}

void PlayerGimmick_StateWheelCounterClockwise(PlayerActor *p)
{
    u16 unusedSinValue;
    u16 unusedCosValue;
    u8 angle;

    angle = p->rotation;
    if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
        angle = (u8)((u32)(((0 - angle) << 0x18) + 0x80000000) >> 0x18);
    }
    if ((Player_TryJump(p) << 0x10) != 0) {
        p->qWorldX = p->qAnchorX + (SIN_AS_Q8(angle * 4) << 6);
        p->qWorldY = p->qAnchorY - (COS_AS_Q8(angle * 4) << 6);
        p->qSpeedGround = 0;
        p->qSpeedAirX = 0;
        p->qSpeedAirY = 0;
        p->moveState |= MOVE_FLAG_IN_AIR;
        return;
    }

    if (DPAD_LEFT & p->heldKeys) {
        angle -= 4;
        p->identityBits.animState = PAS_RUN;
        p->qSpeedGround = -Q(6);
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            p->moveState &= ~MOVE_FLAG_FACING_LEFT;
        } else {
            p->moveState |= MOVE_FLAG_FACING_LEFT;
        }
    } else if (DPAD_RIGHT & p->heldKeys) {
        p->identityBits.animState = PAS_RUN;
        p->qSpeedGround = +Q(3);
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            p->moveState |= MOVE_FLAG_FACING_LEFT;
        } else {
            p->moveState &= ~MOVE_FLAG_FACING_LEFT;
        }
    } else {
        angle -= 2;
        p->qSpeedGround = Q(0);
        p->identityBits.animState = PAS_CART_RIDE;
    }
    p->qWorldX = p->qAnchorX + (0x34 * SIN_AS_Q8(angle * 4));
    p->qWorldY = p->qAnchorY - (0x34 * COS_AS_Q8(angle * 4));
    if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
        angle = (u8)((u32)(((0 - angle) << 0x18) + 0x80000000) >> 0x18);
    }
    p->rotation = angle & 0xFE;
}

void PlayerGimmick_InitMazeEntry(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;

    Player_ResizeToCurledHitbox(p);
    p->moveState = (p->moveState & ((u32)~(MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_ON_ENTITY))) | (MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAGS_JUMPING);
    p->identityBits.animState = PAS_ROLL;
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;
    PlayerTag_AbortCharge(p);
    p->rotation = 0;
    p->qSpeedGround = 0;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    p->idleLookTimer = DURATION_FRAMES(0, 5);
    p->identityBits.grindRailId = 0;
    p->identityBits.launchedIntoAir = 0;
}

void PlayerGimmick_StateMazeEntryVertical(PlayerActor *p)
{
    s16 unusedSpeed;

    PlayerGimmick_MazeStepTowardNode(p);
    if (0x20 & p->idleLookTimer) {
        p->qSpeedAirY = -0x800;
    } else {
        p->qSpeedAirY = +0x800;
    }

    p->identityBits.hideLimbsOnce = 1;
    if ((p->idleLookTimer == 0) || (p->newKeys & gStageData.padLayout.keyJump)) {
        PlayerSfx_Start(p, SFX_MAZE_TRANSIT);

        p->qWorldX = p->qAnchorX;
        p->qWorldY = p->qAnchorY;
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            s32 qSpeedAirY = p->qSpeedAirY;
            p->qSpeedAirY = -qSpeedAirY;
        }
        p->stateFn = PlayerGimmick_StateMazeTravel;
        PlayerGimmick_StateMazeTravel(p);
    }
}

void PlayerGimmick_StateMazeCornerTurn(PlayerActor *p)
{
    s16 unusedSpeed;
    s16 *unusedCounterPtr;
    s32 qPosX;
    s32 qPosXStepped;
    s32 qPosY;
    s32 qPosYStepped;
    s32 qTargetX;
    s32 qTargetY;

    qTargetX = p->qAnchorX;
    qTargetY = p->qAnchorY;
    PlayerTag_AbortCharge(p);
    qPosX = p->qWorldX;
    if (qPosX > qTargetX) {
        p->qWorldX = qPosX + 0xFFFFFE00;
    }
    qPosXStepped = p->qWorldX;
    if (qPosXStepped < qTargetX) {
        p->qWorldX = qPosXStepped + Q(2);
    }
    qPosY = p->qWorldY;
    if (qPosY > qTargetY) {
        p->qWorldY = qPosY - Q(2);
    }
    qPosYStepped = p->qWorldY;
    if (qPosYStepped < qTargetY) {
        p->qWorldY = qPosYStepped + Q(2);
    }

    if (--p->idleLookTimer == 0) {
        PlayerSfx_Start(p, SFX_MAZE_TRANSIT);
        p->qWorldX = p->qAnchorX + p->qSpeedAirX;
        p->qWorldY = p->qAnchorY + p->qSpeedAirY;
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            s32 qSpeedAirY = p->qSpeedAirY;
            p->qSpeedAirY = -qSpeedAirY;
        }
        p->stateFn = PlayerGimmick_StateMazeTravel;
        PlayerGimmick_StateMazeTravel(p);
    }
}

void PlayerGimmick_StateMazeExitApproach(PlayerActor *p)
{
    s16 *unusedCounterPtr;
    s32 unusedPosA;
    s32 unusedPosB;
    s32 unusedPosC;
    s32 unusedPosD;
    s32 qTargetX;
    s32 qTargetY;

    qTargetX = p->qAnchorX;
    qTargetY = p->qAnchorY;
    PlayerTag_AbortCharge(p);

    if (p->qWorldX > qTargetX) {
        p->qWorldX -= Q(2);
    }

    if (p->qWorldX < qTargetX) {
        p->qWorldX += Q(2);
    }

    if (p->qWorldY > qTargetY) {
        p->qWorldY -= Q(2);
    }

    if (p->qWorldY < qTargetY) {
        p->qWorldY += Q(2);
    }

    p->idleLookTimer--;
    p->identityBits.hideLimbsOnce = 1;

    if (p->idleLookTimer == 0) {
        p->idleLookTimer = 30;
        p->qWorldX = p->qAnchorX;
        p->qWorldY = p->qAnchorY;
        p->stateFn = PlayerGimmick_StateMazeExitPop;
        PlayerGimmick_StateMazeExitPop(p);
    }
}

void PlayerGimmick_StateMazeExitPop(PlayerActor *p)
{
    p->identityBits.hideLimbsOnce = 1;
    if (--p->idleLookTimer == 0) {
        PlayerSfx_Start(p, SFX_MAZE_TRANSIT);

        if (p->qSpeedAirX > Q(0)) {
            p->qWorldX += Q(28);
        } else if (p->qSpeedAirX < Q(0)) {
            p->qWorldX -= Q(28);
        } else {
            if (p->qSpeedAirY > Q(0)) {
                p->qWorldY += Q(32);
            } else if (p->qSpeedAirY < Q(0)) {
                p->qWorldY -= Q(32);
            }
        }

        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            s32 qSpeedAirY = p->qSpeedAirY;
            p->qSpeedAirY = -qSpeedAirY;
        }
        if (p->qSpeedAirX == Q(0)) {
            p->identityBits.animState = PAS_SPIN_JUMP_SLOW;
        } else {
            p->identityBits.animState = PAS_SPIN_JUMP_FAST;
        }

        p->stateFn = Player_EnterFall;
        p->moveState = (p->moveState & ~(MOVE_FLAG_PUSHING | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_NO_PLAYER_BUMP)) | MOVE_FLAG_IN_AIR;
        if (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
            Player_EnterTagChargedAirborne(p);
            return;
        }
        p->stateFn = PlayerState_Airborne;
        PlayerState_Airborne(p);
    }
}

void PlayerGimmick_StateRideUfoPlatform(PlayerActor *p)
{
    u16 unusedKeys;
    u32 unusedMoveStateA;
    u32 unusedMoveStateB;

    Player_HandleGroundRunInput(p);
    Player_SlipOnSteepSlope(p);
    p->stateFn = PlayerGimmick_StateRideUfoPlatform;
    if (Player_TryJump(p)) {
        p->moveState &= ~MOVE_FLAG_ON_ENTITY;
        p->qWorldY -= Q(8);
        PlayerSfx_Stop(p, SFX_UFO_PLATFORM);
        return;
    }

    if (DPAD_SIDEWAYS & p->heldKeys) {
        if (DPAD_LEFT & p->heldKeys) {
            if (!(p->moveState & MOVE_FLAG_FACING_LEFT)) {
                p->moveState |= MOVE_FLAG_FACING_LEFT;
                return;
            }
        }
        if (DPAD_RIGHT & p->heldKeys) {
            if (MOVE_FLAG_FACING_LEFT & p->moveState) {
                p->moveState &= ~MOVE_FLAG_FACING_LEFT;
            }
        }
    }
}

void PlayerIceLauncher_EnterLaunch(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    u8 *unusedPtr;

    Player_ResizeToCurledHitbox(p);
    p->moveState = (p->moveState & ((u32)~(MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_ON_ENTITY))) | (MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAGS_JUMPING);
    p->identityBits.animState = PAS_ROLL;
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;
    PlayerTag_AbortCharge(p);
    p->rotation = 0;
    p->qSpeedGround = 0;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    p->idleLookTimer = 30;
    p->identityBits.grindRailId = 0;
    p->identityBits.launchedIntoAir = 0;
    p->stateFn = PlayerGimmick_StateIceLauncherLoad;
}

// TODO: Fake-match
void PlayerGimmick_StateIceLauncherLoad(PlayerActor *p)
{
    s16 unusedSpeed;
    s16 launchKind;
    s16 unusedValue;
    s16 unusedSpeedB;
    s16 *unusedCounterPtr;
    s32 unusedPosA;
    s32 unusedPosB;
    s32 unusedPosC;
    s32 unusedPosD;
#ifndef NON_MATCHING
    register s32 qTargetX asm("r3");
#else
    s32 qTargetX;
#endif
    s32 qTargetY;

    qTargetX = p->qAnchorX & 0xFFFFFF00;
    qTargetY = p->qAnchorY;

    if (p->qWorldX > qTargetX) {
        p->qWorldX += 0xFFFFFE00;
    }

    if (p->qWorldX < qTargetX) {
        p->qWorldX += 0x200;
    }

    if (p->qWorldY > qTargetY) {
        p->qWorldY = p->qWorldY + 0xFFFFFE00;
    }

    if (p->qWorldY < qTargetY) {
        p->qWorldY = p->qWorldY + 0x200;
    }
    if (--p->idleLookTimer == 0) {
        launchKind = (p->qAnchorX & 3);
        p->qWorldX = qTargetX;
        p->qWorldY = qTargetY;
        p->qSpeedGround = 0;

        if ((p->qAnchorX & 3) == 0) {
            p->qSpeedAirX = 0;
            p->qSpeedAirY = -Q(12);
        } else {
            p->qSpeedAirX = Q(8);
            if ((p->qAnchorX & 3) == 2) {
                p->qSpeedAirX = -p->qSpeedAirX;
            }
            p->qSpeedAirY = -0xB00;
        }

        p->idleLookTimer = 30;
        p->identityBits.animState = PAS_ICE_LAUNCHER_FROZEN;
        StageAudio_PlaySong(SFX_ICE_LAUNCHER_LOAD);
        p->stateFn = PlayerGimmick_StateIceLauncherFlight;
        PlayerGimmick_StateIceLauncherFlight(p);
    }
}

void PlayerIceLauncher_ResolveLanding(PlayerActor *p)
{
    if (!Player_EnforceStageBounds(p)) {
        Player_ApplyGravity(p);
        Player_MoveByVelocity(p);
        Player_LevelAirRotation(p);
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);

        if (!(p->moveState & MOVE_FLAG_IN_AIR)) {
            p->qSpeedAirX >>= 1;
            p->qSpeedAirY = -Q(3);
            p->stateFn = Player_EnterSpinFall;
            IceShiver_Spawn(I(p->qWorldX) - 8, I(p->qWorldY) + 0, 0x200, 0x2C4U, 0x1E);
            IceShiver_Spawn(I(p->qWorldX) + 0, I(p->qWorldY) + 0, 0x200, 0x314U, 0x1E);
            IceShiver_Spawn(I(p->qWorldX) + 8, I(p->qWorldY) + 0, 0x200, 0x33CU, 0x1E);
        }
    }
}

void PlayerGimmick_HangFromFerrisWheel(PlayerActor *p)
{
    u8 *unusedPtrA;
    u8 *unusedPtrB;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);
    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    Player_ResizeToStandingHitbox(p);
    p->moveState |= MOVE_FLAG_NO_PLAYER_BUMP;
    p->moveState &= ~MOVE_FLAG_ON_ENTITY;
    p->touchedSprite = NULL;
    p->identityBits.animState = PAS_FERRIS_WHEEL_HANG;
    p->bodyDraw->s.frameFlags &= ~0x4000;
    PlayerTag_AbortCharge(p);
    p->qSpeedGround = 0;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    p->identityBits.grindRailId = 0;
    p->identityBits.launchedIntoAir = 0;
    p->stateFn = PlayerGimmick_StateFerrisWheelHang;
    PlayerGimmick_StateFerrisWheelHang(p);
}

void PlayerGimmick_ReboundFromBreakableWall(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    s16 unusedSpeedA;
    s16 unusedSpeedB;

    PlayerTag_AbortCharge(p);
    if (p->qSpeedAirX < 0) {
        p->qSpeedAirX = +0x200;
    } else if (p->qSpeedAirX > 0) {
        p->qSpeedAirX = -0x200;
    }
    p->moveState = (p->moveState & ((u32)~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_ON_ENTITY))) | MOVE_FLAGS_JUMPING;
    Player_SetCurledHitbox(p);
    p->identityBits.animState = PAS_SPIN_JUMP_SLOW;
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;
    p->rotation = 0;
    p->qSpeedGround = 0;
    p->stateFn = PlayerState_CurledBounce;
    PlayerState_CurledBounce(p);
}

void PlayerGimmick_StartBreathingAirBubble(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    u8 *unusedPtrA;
    u8 *unusedPtrB;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);
    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;
    PlayerBoost_Cancel(p);
    PlayerTag_AbortCharge(p);
    Player_ResizeToStandingHitbox(p);
    p->qSpeedGround = 0;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    p->identityBits.animState = PAS_BREATHE_AIR_BUBBLE;
    p->stateFn = PlayerState_BreatheAirBubble;
    PlayerState_BreatheAirBubble(p);
}

void PlayerGimmick_LaunchFromTrampoline(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    PlayerDrawBlock *chargedBodySprite;
    PlayerDrawBlock **bodySpritePtr;
    u32 unusedMoveState;
    void *unusedCharFlagsPtr;

    p->moveState = (p->moveState & 0xE5FFFFF5) | MOVE_FLAG_IN_AIR;
    unusedCharFlagsPtr = p + 0x2C;
    p->identityBits.launchedIntoAir = 1;
    p->identityBits.animPattern = 0;
    p->identityBits.grindRailId = 0;
    if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
        s32 qSpeedAirY = p->qSpeedAirY;
        p->qSpeedAirY = -qSpeedAirY;
    }
    bodySpritePtr = &p->bodyDraw;
    bodySprite = *bodySpritePtr;
    bodySprite->s.frameFlags &= ~0x4000;

    if (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
        p->moveState = (p->moveState & ((u32)~(MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_SPINNING))) | MOVE_FLAG_TAG_ACTION_CHARGED;
        p->identityBits.animState = PAS_TAG_ACTION_JUMP;
        Player_ResizeToStandingHitbox(p);
        chargedBodySprite = *bodySpritePtr;
        chargedBodySprite->s.frameFlags &= ~0x4000;
        p->stateFn = PlayerState_TagChargedAirborne;
        PlayerState_TagChargedAirborne(p);
        return;
    }
    p->identityBits.animState = PAS_JUMP;
    p->stateFn = PlayerState_LaunchUpAirborne;
    PlayerState_LaunchUpAirborne(p);
}

void PlayerGimmick_EnterForcedSlide(PlayerActor *p)
{
    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);
    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState &= ~MOVE_FLAGS_JUMPING;
    Player_ResizeToStandingHitbox(p);
    p->identityBits.animState = PAS_SLOPE_SLIDE;
    p->identityBits.grindRailId = 0;
    p->identityBits.launchedIntoAir = 0;
    PlayerBoost_Cancel(p);
    PlayerTag_AbortCharge(p);
    PlayerFx_SpawnSlideSpray(p);
    p->stateFn = PlayerGimmick_StateForcedSlide;
    PlayerGimmick_StateForcedSlide(p);
}

void PlayerGimmick_StateForcedSlide(PlayerActor *p)
{
    s32 qSlopeAccel = (SIN_AS_Q8(p->rotation * 4) * 0xF) >> 6;

    if (p->qSpeedGround == 0) {
        p->qSpeedGround = p->qSpeedGround + qSlopeAccel;
    } else if (p->qSpeedGround > 0) {
        if (qSlopeAccel <= 0) {
            p->qSpeedGround >>= 1;
        }
    } else if (qSlopeAccel >= 0) {
        p->qSpeedGround >>= 1;
    }
    p->qSpeedGround += qSlopeAccel;

    if (ABS(p->qSpeedGround) < Q(1)) {
        if (p->moveState & MOVE_FLAG_FACING_LEFT) {
            p->qSpeedGround = -Q(1);
        } else {
            p->qSpeedGround = +Q(1);
        }
    }
    if (!Player_EnforceStageBounds(p)) {
        Player_GroundSpeedToVelocity(p);
        Player_MoveByVelocity(p);
        Player_CollideGroundWalls(p);
        if (Player_TryJump(p)) {
            p->moveState |= MOVE_FLAG_IN_AIR;
            return;
        }
        Player_KeepGroundedOrFall(p);
        Player_SlipOnSteepSlope(p);

        if ((p->identityBits.slideZoneContact == 0) || (p->moveState & MOVE_FLAG_IN_AIR)) {
            Player_EnterUncontrolledFall(p);
        }
        p->identityBits.slideZoneContact = 0;
    }
}

void PlayerGimmick_GrabRocketHandle(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    u8 *unusedPtrA;
    u8 *unusedPtrB;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);
    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState |= MOVE_FLAG_OBJECT_CONTROLLED;
    p->identityBits.animState = PAS_HANG_HANDLE;
    p->identityBits.grindRailId = 0;
    p->identityBits.launchedIntoAir = 0;
    bodySprite = p->bodyDraw;
    p->stateFn = PlayerState_HeldByObject;
}

void PlayerGimmick_GrabBouncyBar(PlayerActor *p)
{
    u8 *unusedPtrA;
    void *unusedPtrB;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);
    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->identityBits.animState = PAS_HANG_HANDLE;
    p->identityBits.launchedIntoAir = 1;
    PlayerTag_AbortCharge(p);
    p->moveState |= MOVE_FLAG_NO_PLAYER_BUMP;
    Player_ResizeToStandingHitbox(p);
    p->stateFn = PlayerGimmick_StateBouncyBarHold;
    PlayerGimmick_StateBouncyBarHold(p);
}

void PlayerTag_ExecuteTagAction(PlayerActor *p)
{
    PlayerActor *partner;
    u32 charPartner;

    partner = &gPlayers[p->identityBits.partnerIndex];
    charPartner = partner->identityBits.character;
    partner->layer = p->layer;
    partner->moveState = (partner->moveState & ~MOVE_FLAG_GRAVITY_FLIPPED) | (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED);
    if (p->moveState & MOVE_FLAG_IN_AIR) {
#ifndef NON_MATCHING
        register s32 airPartnerChar asm("r0") = charPartner;
#else
        s32 airPartnerChar = charPartner;
#endif
        switch (airPartnerChar) {
            case CHARACTER_SONIC:
                PlayerTag_StartSonicBoostDash(p);
                break;
            case CHARACTER_CREAM:
                PlayerTag_StartCreamCheeseShare(p);
                break;
            case CHARACTER_TAILS:
                PlayerTag_StartTailsFlyCarry(p);
                break;
            case CHARACTER_KNUCKLES:
                PlayerTag_StartKnucklesGlideCarry(p);
                break;
            case CHARACTER_AMY:
                PlayerTag_ReleaseWithAmy(p);
                break;
        }
    } else {
#ifndef NON_MATCHING
        register s32 charPartner_r0 asm("r0") = charPartner;
#else
        s32 charPartner_r0 = charPartner;
#endif
        switch (charPartner_r0) {
            case CHARACTER_SONIC:
                PlayerTag_StartSonicBoostDash(p);
                break;
            case CHARACTER_CREAM:
                PlayerTag_StartCreamCheeseShare(p);
                break;
            case CHARACTER_TAILS:
                PlayerTag_ReleaseWithTailsOnGround(p);
                break;
            case CHARACTER_KNUCKLES:
                PlayerTag_ReleaseWithKnucklesOnGround(p);
                break;
            case CHARACTER_AMY:
                PlayerTag_ReleaseWithAmy(p);
                break;
            default:
                break;
        }
    }
}

void PlayerTag_StartSonicBoostDash(PlayerActor *p)
{
    PlayerActor *partner;
    s16 qDashSpeed;

    partner = &gPlayers[p->identityBits.partnerIndex];
    qDashSpeed = +Q(12);
    p->reserved99 = 0;
    PlayerBoost_Activate(p);
    if (p->moveState & MOVE_FLAG_FACING_LEFT) {
        // TODO: Macro?
        partner->moveState |= MOVE_FLAG_FACING_LEFT;
        qDashSpeed = -qDashSpeed;
    } else {
        partner->moveState &= ~MOVE_FLAG_FACING_LEFT;
    }
    if (p->moveState & MOVE_FLAG_IN_AIR) {
        p->rotation = 0;
        partner->rotation = 0;
    }
    partner->moveState |= p->moveState & MOVE_FLAG_IN_AIR;
    partner->qWorldX = p->qWorldX;
    partner->qWorldY = p->qWorldY;
    PlayerTag_EnterBoostPartnerSpinDash(partner);
    p->qSpeedAirX = qDashSpeed;
    p->qSpeedAirY = 0;
    p->qSpeedGround = qDashSpeed;
    PlayerTag_EnterBoostWalk(p);

    PlayerSfx_Start(p, SFX_SPEED_BOOSTER);
}

void PlayerTag_StartCreamCheeseShare(PlayerActor *p)
{
    PlayerActor *partner;
    u32 unusedMoveState;
    s32 wasInAir;
    u8 *unusedPtr;

    partner = &gPlayers[p->identityBits.partnerIndex];
    wasInAir = BIT_EXTRACT(p->moveState, 2);
    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);
    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState |= (MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED);
    if (wasInAir) {
        p->rotation = 0;
        partner->rotation = 0;
        if (p->teamAbilities & 0x40) {
            PlayerTag_StartCreamTagSpinJump(p);
        } else {
            PlayerTag_StartCreamTagJump(p);
        }
        if (partner->teamAbilities & 0x40) {
            PlayerTag_StartCreamTagSpinJump(partner);
        } else {
            PlayerTag_StartCreamTagJump(partner);
        }
        PlayerSfx_Start(p, SFX_JUMP);
    } else {
        PlayerTag_EnterCreamLinkedGround(p);
        PlayerTag_EnterCreamLinkedGround(partner);
    }
    p->cheeseLendTimer = 600;
    partner->cheeseLendTimer = 600;
    Cheese_RequestAction(0xC, p);
}

void PlayerTag_StartTailsFlyCarry(PlayerActor *p)
{
    PlayerActor *partner;
    s32 qSavedWorldY;
    s32 unusedValue;
    u32 curMoveState;
    u32 unusedMoveState;
    u32 partnerMoveState;
    u32 unusedFlags;

    partner = PLAYER_FROM_SLOT_B(PLAYER_SLOT_B);
    qSavedWorldY = p->qWorldY;
    if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
        p->qWorldY += -Q(32);
    } else {
        p->qWorldY += +Q(32);
    };
    p->rotation = 0;
    partner->rotation = 0;
    if (Player_ProbeFloorOrCeiling(1, p, 0, 0) < 0) {
        p->qWorldY = qSavedWorldY;
        PlayerTag_AbortCharge(p);
        Player_SetStandingHitbox(p);
        p->identityBits.animState = PAS_FALL;
        if ((s32)p->qSpeedAirY < 0) {
            p->qSpeedAirY = 0;
        }
        curMoveState = (p->moveState & ((u32)~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_PUSHING))) | MOVE_FLAG_IN_AIR;
        p->moveState = curMoveState;
        if (curMoveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
            Player_EnterTagChargedAirborne(p);
        } else {
            p->stateFn = PlayerState_Airborne;
            PlayerState_Airborne(p);
        }
        partner->qWorldX = p->qWorldX;
        partner->qWorldY = p->qWorldY;
        PlayerTag_AbortCharge(partner);
        Player_SetStandingHitbox(partner);
        partner->identityBits.animState = PAS_FALL;
        if ((s32)partner->qSpeedAirY < 0) {
            partner->qSpeedAirY = 0;
        }
        partner->moveState = (partner->moveState & ((u32)~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_PUSHING))) | MOVE_FLAG_IN_AIR;
        if (partner->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
            Player_EnterTagChargedAirborne(partner);
        } else {
            partner->stateFn = PlayerState_Airborne;
            PlayerState_Airborne(partner);
        }
    } else {
        p->qWorldY = qSavedWorldY;
        partnerMoveState = partner->moveState | (MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_IN_AIR);
        partner->moveState = partnerMoveState;
        if (p->moveState & MOVE_FLAG_FACING_LEFT) {
            partner->moveState = partnerMoveState | MOVE_FLAG_FACING_LEFT;
        } else {
            partner->moveState = partnerMoveState & ~MOVE_FLAG_FACING_LEFT;
        }

        partner->qWorldX = p->qWorldX;
        partner->qWorldY = p->qWorldY;
        PlayerTag_StartTailsCarryFlight(partner);
        PlayerTag_EnterCarriedByTails(p);
    }
}

void PlayerTag_StartKnucklesGlideCarry(PlayerActor *p)
{
    PlayerActor *partner = PLAYER_FROM_SLOT_B(PLAYER_SLOT_B);

    p->rotation = 0;
    partner->rotation = 0;
    PlayerTag_EnterCarriedByKnuckles(p);
    partner->moveState |= (MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED);
    if (p->moveState & MOVE_FLAG_FACING_LEFT) {
        partner->moveState |= MOVE_FLAG_FACING_LEFT;
    } else {
        partner->moveState &= ~MOVE_FLAG_FACING_LEFT;
    }

    partner->qWorldX = p->qWorldX;
    partner->qWorldY = p->qWorldY;
    partner->qSpeedAirY = -0x200;
    partner->identityBits.animState = PAS_KNUCKLES_GLIDE;
    PlayerKnuckles_StartGlide(partner);
}

void Player_TryStartAirTrick(PlayerActor *p)
{
    u16 trickVoices[PLAYABLE_COUNT] = { SFX_VOICE_SONIC_YEAH, SFX_VOICE_CREAM_YEAH, SFX_VOICE_TAILS_YEAH, 0, SFX_VOICE_AMY_HEY };
    u16 unusedVoice;
    s32 character;
    u8 unusedFlags;

    if ((p->identityBits.character != CHARACTER_KNUCKLES) && (p->moveState & MOVE_FLAG_IN_AIR) && (p->teamAbilities & 0x800000)) {
        character = p->identityBits.character;
        PlayerSfx_Start(p, trickVoices[character]);
        if (DPAD_UP & p->heldKeys) {
            switch (character) {
                case CHARACTER_CREAM:
                    Player_EnterAirTrickUpCreamTails(p);
                    break;
                case CHARACTER_TAILS:
                    Player_EnterAirTrickUpCreamTails(p);
                    break;
                case CHARACTER_SONIC:
                    Player_EnterAirTrickUpSonicAmy(p);
                    break;
                case CHARACTER_AMY:
                    Player_EnterAirTrickUpSonicAmy(p);
                    break;
            }
        } else if (DPAD_DOWN & p->heldKeys) {
            switch (character) {
                case CHARACTER_SONIC:
                    Player_EnterAirTrickDownSonic(p);
                    break;
                case CHARACTER_CREAM:
                    Player_EnterAirTrickDownCreamTails(p);
                    break;
                case CHARACTER_TAILS:
                    Player_EnterAirTrickDownCreamTails(p);
                    break;
                case CHARACTER_AMY:
                    Player_EnterAirTrickDownAmy(p);
                    break;
            }
        } else {
            switch (character) {
                case CHARACTER_SONIC:
                    Player_EnterAirTrickForwardSonicAmy(p);
                    break;
                case CHARACTER_CREAM:
                    Player_EnterAirTrickForwardCreamTails(p);
                    break;
                case CHARACTER_TAILS:
                    Player_EnterAirTrickForwardCreamTails(p);
                    break;
                case CHARACTER_AMY:
                    Player_EnterAirTrickForwardSonicAmy(p);
                    break;
            }
        }
    }
}

void PlayerTag_StateCreamTagIdle(PlayerActor *p)
{
    if (!PlayerTag_HandleChargeInput(p) && !Player_TryCrouchOrRoll(p) && !Player_TryLookUp(p) && !Player_TryGroundAttack(p)) {
        Player_CheckLedgeBalance(p);
        Player_HandleGroundRunInput(p);

        if (!Player_TryJump(p)) {
            Player_ApplySlopeGravity(p);

            if (!Player_EnforceStageBounds(p)) {
                Player_GroundSpeedToVelocity(p);
                Player_MoveByVelocity(p);
                Player_KeepGroundedOrFall(p);
                Player_SlipOnSteepSlope(p);
                if (p->qSpeedGround != 0) {
                    p->stateFn = PlayerTag_EnterCreamLinkedRun;
                    return;
                }

                if (--p->idleLookTimer == 0) {
                    p->moveState &= ((u32)~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED));
                    Player_EnterIdle(p);
                }
            }
        }
    }
}

void PlayerTag_StateCreamTagRun(PlayerActor *p)
{
    if (!PlayerTag_HandleChargeInput(p) && !Player_TryCrouchOrRoll(p) && !Player_TryGroundAttack(p)) {
        Player_CheckLedgeBalance(p);
        Player_HandleGroundRunInput(p);

        if (!Player_TryJump(p)) {
            Player_ApplySlopeGravity(p);

            if (!Player_EnforceStageBounds(p)) {
                Player_GroundSpeedToVelocity(p);
                Player_MoveByVelocity(p);
                Player_KeepGroundedOrFall(p);
                Player_SlipOnSteepSlope(p);

                if (--p->idleLookTimer == 0) {
                    p->moveState &= ((u32)~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED));
                    Player_EnterWalk(p);
                }
            }
        }
    }
}

void PlayerTag_StartCreamTagSpinJump(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    s16 unusedAnim;
    s32 absSpeedX;
    s32 qSpeed;

    p->moveState = (p->moveState | MOVE_FLAGS_JUMPING) & ~MOVE_FLAG_NO_PLAYER_BUMP;
    Player_SetCurledHitbox(p);
    absSpeedX = p->qSpeedAirX;
    if (absSpeedX < 0) {
        absSpeedX = -absSpeedX;
    }
    if (absSpeedX < Q(1.25)) {
        p->identityBits.animState = PAS_SPIN_JUMP_SLOW;
    } else {
        p->identityBits.animState = PAS_SPIN_JUMP_FAST;
    }

    if (p->moveState & MOVE_FLAG_UNDERWATER) {
        qSpeed = 0x2A0;
    } else {
        qSpeed = 0x4E0;
    }
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;

    p->rotation = 0;
    p->qSpeedAirX += FIXED_MUL_8(qSpeed, COS_AS_Q8(0x300));
    p->qSpeedAirY += FIXED_MUL_8(qSpeed, SIN_AS_Q8(0x300));
    p->idleLookTimer = 30;
    p->stateFn = PlayerTag_StateCreamTagSpinJump;
    PlayerTag_StateCreamTagSpinJump(p);
}

void PlayerTag_StateCreamTagSpinJump(PlayerActor *p)
{
    s16 unusedValue;
    s16 *unusedCounterPtr;
    u32 unusedMoveState;

    if (!PlayerTag_HandleChargeInput(p)) {
        PlayerAnim_UpdateJumpPhase(p);
        Player_ApplyAirSteering(p);

        if (!Player_EnforceStageBounds(p)) {
            Player_ApplyGravity(p);
            Player_MoveByVelocity(p);
            Player_LevelAirRotation(p);
            Player_AirCollideTerrain(p);
            Player_LandOnObjectIfStanding(p);

            if (--p->idleLookTimer == 0) {
                p->moveState &= ((u32)~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED));
                p->moveState &= ((u32)~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_PUSHING));
                p->moveState |= MOVE_FLAG_IN_AIR;

                if (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
                    Player_EnterTagChargedAirborne(p);
                } else {
                    p->stateFn = PlayerState_Airborne;
                    PlayerState_Airborne(p);
                }
            }
        }
    }
}

void PlayerTag_StartCreamTagJump(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    s32 qJumpSpeed;
    u8 jumpAngle;

    p->moveState &= ~MOVE_FLAG_ON_ENTITY;
    p->moveState &= ~MOVE_FLAG_NO_PLAYER_BUMP;
    p->moveState |= MOVE_FLAG_IN_AIR;
    Player_ResizeToStandingHitbox(p);
    p->identityBits.animState = PAS_JUMP;
    if (p->moveState & MOVE_FLAG_UNDERWATER) {
        qJumpSpeed = 0x2A0;
    } else {
        qJumpSpeed = 0x4E0;
    }
    jumpAngle = p->rotation - 0x40;
    p->qSpeedAirX += FIXED_MUL_8(qJumpSpeed, COS_AS_Q8(jumpAngle * 4));
    p->qSpeedAirY += FIXED_MUL_8(qJumpSpeed, SIN_AS_Q8(jumpAngle * 4));
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;
    p->idleLookTimer = 30;
    p->stateFn = PlayerTag_StateCreamTagJump;
    PlayerTag_StateCreamTagJump(p);
}

void PlayerTag_StateCreamTagJump(PlayerActor *p)
{
    PlayerDrawBlock *spriteSprite;
    u32 unusedMoveState;

    if (!PlayerTag_HandleChargeInput(p)) {
        if ((p->identityBits.animPattern == 0) && (p->qSpeedAirY >= 0)) {
            p->identityBits.animPattern = 1;
        } else if (p->identityBits.animPattern == 1) {
            spriteSprite = p->bodyDraw;
            if (0x4000 & spriteSprite->s.frameFlags) {
                spriteSprite->s.frameFlags &= ~0x4000;
                p->identityBits.animPattern = 2;
            }
        }

        Player_ApplyAirSteering(p);

        if (!Player_EnforceStageBounds(p)) {
            Player_ApplyGravity(p);
            Player_MoveByVelocity(p);
            Player_LevelAirRotation(p);
            Player_AirCollideTerrain(p);
            Player_LandOnObjectIfStanding(p);

            if (--p->idleLookTimer == 0) {
                p->moveState &= ((u32)~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED));
                p->moveState &= ((u32)~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_PUSHING));
                p->moveState |= MOVE_FLAG_IN_AIR;

                if (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
                    Player_EnterTagChargedAirborne(p);
                } else {
                    p->stateFn = PlayerState_Airborne;
                    PlayerState_Airborne(p);
                }
            }
        }
    }
}

void PlayerTag_StartSharedCheeseAttack(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    s16 unusedAnim;
    u8 *unusedPtr;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;
    Player_ResizeToStandingHitbox(p);

    if (p->qSpeedGround == 0) {
        p->identityBits.animState = PAS_COMMAND_CHEESE;
    } else {
        p->identityBits.animState = PAS_COMMAND_CHEESE_MOVING;
    }

    p->stateFn = PlayerState_CheeseCommandGround;
    PlayerState_CheeseCommandGround(p);
}

void PlayerTag_StartSharedCheeseAirAttack(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    s16 unusedAnim;
    u8 *unusedPtr;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;
    Player_ResizeToStandingHitbox(p);

    p->moveState |= MOVE_FLAG_IN_AIR;
    p->identityBits.animState = PAS_COMMAND_CHEESE_AIR;
    p->stateFn = Player_EnterFall;
    p->moveState &= ((u32)~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_PUSHING));
    p->moveState |= MOVE_FLAG_IN_AIR;

    if (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
        Player_EnterTagChargedAirborne(p);
    } else {
        p->stateFn = PlayerState_Airborne;
        PlayerState_Airborne(p);
    }
}

void PlayerTag_StateCarriedByTails(PlayerActor *p)
{
    PlayerActor *partner;
    s32 unusedOffsetA;
    s32 unusedOffsetB;
    u16 unusedAnim;
    u32 curMoveState;
    u32 moveStateNoGravity;
    void (*callback)(PlayerActor *);

    partner = PLAYER_FROM_SLOT_B(PLAYER_SLOT_B);
    if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
        p->qWorldY += -Q(32);
    } else {
        p->qWorldY += +Q(32);
    }

    if (partner->moveState & MOVE_FLAG_FACING_LEFT) {
        p->moveState |= MOVE_FLAG_FACING_LEFT;
    } else {
        p->moveState &= ~MOVE_FLAG_FACING_LEFT;
    }

    moveStateNoGravity = p->moveState & ((u32)~MOVE_FLAG_GRAVITY_FLIPPED);
    p->moveState = moveStateNoGravity;
    p->moveState = moveStateNoGravity | (partner->moveState & MOVE_FLAG_GRAVITY_FLIPPED);
    if (Player_EnforceStageBounds(p)) {
        return;
    }
    Player_AirCollideMovingDown(p);
    Player_AirCollideMovingUp(p);
    Player_AirCollideMovingLeft(p);
    Player_AirCollideMovingRight(p);
    if ((p->identityBits.animState != PAS_HANG_FROM_PARTNER) || (callback = p->stateFn, (callback != PlayerTag_StateCarriedByTails))
        || (Player_LandOnObjectIfStanding(p), (p->identityBits.animState != PAS_HANG_FROM_PARTNER)) || (p->stateFn != callback)) {
        do {
            partner->moveState &= ~MOVE_FLAG_TAG_PAIRED;
        } while (0);
        p->stateFn(p);
        return;
    }
    if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
        p->qWorldY += +Q(32);
    } else {
        p->qWorldY += -Q(32);
    }

    if ((PLAY_MODE_IS_SOLO(ACTIVE_PLAY_MODE)) || (p->identityBits.inputSource == 2) || (partner->identityBits.inputSource == 2)) {
        if (partner->identityBits.animState == PAS_TAILS_FLY || partner->identityBits.animState == PAS_TAILS_FLY_TURN || partner->identityBits.animState == PAS_TAILS_FLY_TIRED) {
            return;
        } else {
            goto block_25;
        }
    }
    {
        if ((partner->identityBits.animIndex != 0x151) && (partner->identityBits.animIndex != 0x15F) && (partner->identityBits.animIndex != 0x19D)
            && (partner->identityBits.animIndex != 0x160)) {
        block_25:
            p->qSpeedAirX = 0;
            partner->moveState &= ~MOVE_FLAG_TAG_PAIRED;
            Player_SetStandingHitbox(p);
            p->identityBits.animState = PAS_FALL;
            curMoveState = (p->moveState & ((u32)~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_PUSHING))) | MOVE_FLAG_IN_AIR;
            p->moveState = curMoveState;
            if (curMoveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
                Player_EnterTagChargedAirborne(p);
                return;
            }
            p->stateFn = PlayerState_Airborne;
            PlayerState_Airborne(p);
        }
    }
}

void PlayerTag_StartTailsPiggybackLaunch(PlayerActor *p)
{
    PlayerDrawBlock *unusedBodySprite;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState |= (MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED);
    p->identityBits.animState = PAS_PIGGY_BACK;
    p->bodyDraw->s.frameFlags &= ~0x4000;

    p->qSpeedGround = 0;

    p->stateFn = PlayerTag_StateTailsPiggybackLaunch;
    PlayerTag_StateTailsPiggybackLaunch(p);
}

void PlayerTag_StateTailsPiggybackLaunch(PlayerActor *p)
{
    PlayerActor *partner;
    s32 unusedValueA;
    s32 unusedValueB;
    u32 unusedMoveStateA;
    u32 unusedMoveStateB;
    gPlayers;

    p->moveState &= ~MOVE_FLAG_GRAVITY_FLIPPED;

    p->moveState |= gPlayers[p->identityBits.partnerIndex].moveState & MOVE_FLAG_GRAVITY_FLIPPED;

    if (FRAME_BIT_GET(&p->bodyDraw->s, ANIM_OVER)) {
        if (FRAME_BIT_GET(&p->bodyDraw->s, X_FLIP)) {
            p->qSpeedAirX = Q(2);
            p->qWorldX += Q(5);
            p->qSpeedAirY = -Q(11);
        } else {
            p->qSpeedAirX = -Q(2);
            p->qWorldX += -Q(5);
            p->qSpeedAirY = -Q(11);
        }

        if (MOVE_FLAG_GRAVITY_FLIPPED & p->moveState) {
            p->qWorldY += +Q(5);
        } else {
            p->qWorldY += -Q(5);
        }

        p->moveState |= MOVE_FLAG_IN_AIR;
        p->stateFn = PlayerTag_StatePiggyBackLeap;
        p->identityBits.animPattern += 1;
        PlayerSfx_Start(p, SFX_JUMP);
    }
    Player_CollideGroundWalls(p);
}

void PlayerTag_StartTailsPiggybackLift(PlayerActor *p)
{
    PlayerActor *partner;
    PlayerDrawBlock *bodySprite;
    u32 curMoveState;
    u8 *unusedPtr;

    partner = PLAYER_FROM_SLOT_B(PLAYER_SLOT_B);

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    curMoveState = (p->moveState | MOVE_FLAG_NO_PLAYER_BUMP) & ~MOVE_FLAG_FACING_LEFT;
    p->moveState = curMoveState;
    p->moveState = curMoveState | (partner->moveState & MOVE_FLAG_FACING_LEFT);
    p->identityBits.animState = PAS_TAILS_LAUNCH_PARTNER;
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;
    p->qSpeedGround = 0;
    p->stateFn = PlayerTag_StateTailsPiggyBackBase;
    PlayerTag_StateTailsPiggyBackBase(p);
}

void PlayerTag_StartKnucklesThrow(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    s16 unusedAnim;
    s32 character_r0;
    s32 character_r5;
    u8 *unusedPtr;

    character_r5 = p->identityBits.character;
    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState |= (MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED);

#ifndef NON_MATCHING
    asm("mov %0, %1" : "=r"(character_r0) : "r"(character_r5));
#else
    character_r0 = character_r5;
#endif

    switch (character_r0) {
        case 0:
            p->identityBits.animState = PAS_SONIC_THROW_PARTNER;
            break;
        case 1:
            p->identityBits.animState = PAS_CREAM_THROW_PARTNER;
            break;
        case 2:
            p->identityBits.animState = PAS_TAILS_THROW_PARTNER;
            break;
        case 4:
            p->identityBits.animState = PAS_AMY_THROW_PARTNER;
            break;
    }
    p->idleLookTimer = 0x14;
    p->qSpeedGround = 0;
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;
    p->stateFn = PlayerTag_StateKnucklesThrow;
    PlayerTag_StateKnucklesThrow(p);
}

void PlayerTag_StateKnucklesThrow(PlayerActor *p)
{
    PlayerActor *partner;
    s16 unusedValueA;
    s16 unusedValueB;
    u16 unusedValueC;

    partner = PLAYER_FROM_SLOT_B(PLAYER_SLOT_B);

    if (p->idleLookTimer > 0) {
        p->idleLookTimer--;
        partner->qWorldX = p->qWorldX;
        partner->qWorldY = p->qWorldY;
    } else if (p->idleLookTimer == 0) {
        p->idleLookTimer = -1;
        if (p->moveState & MOVE_FLAG_FACING_LEFT) {
            partner->qSpeedAirX = -Q(7);
        } else {
            partner->qSpeedAirX = +Q(7);
        }
        partner->qSpeedAirY = -Q(2);

        partner->idleLookTimer = 0;
        PlayerSfx_Start(p, SFX_KNUCKLES_THROW);
    }

    if (p->bodyDraw->s.frameFlags & 0x4000) {
        p->moveState &= ((u32)~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED));
        p->stateFn = Player_EnterIdle;
    }

    Player_ApplySlopeGravity(p);

    if (!Player_EnforceStageBounds(p)) {
        Player_GroundSpeedToVelocity(p);
        Player_MoveByVelocity(p);
        Player_CollideGroundWalls(p);
        Player_KeepGroundedOrFall(p);
        Player_SlipOnSteepSlope(p);
    }
}

void PlayerTag_EnterCarriedByKnuckles(PlayerActor *p)
{
    s16 unusedAnim;
    u32 unusedMoveState;
    s8 character = p->identityBits.character;

    p->moveState = (p->moveState & ~MOVE_FLAG_PUSHING) | (MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED);
    switch (character) {
        case 0:
            p->identityBits.animState = PAS_SONIC_RIDE_PARTNER;
            break;
        case 1:
            p->identityBits.animState = PAS_CREAM_RIDE_PARTNER;
            break;
        case 2:
            p->identityBits.animState = PAS_TAILS_RIDE_PARTNER;
            break;
        case 4:
            p->identityBits.animState = PAS_AMY_RIDE_PARTNER;
            break;
    }
    p->qSpeedGround = 0;
    p->stateFn = PlayerTag_StateCarriedByKnuckles;
}

// TODO: Fake-match!
void PlayerTag_StateCarriedByKnuckles(PlayerActor *p)
{
    PlayerActor *partner;
    s32 scratchValue;
    s32 carryPose;
    s32 unusedPose;
    s32 shouldLetGo;
    u16 partnerAnim;
    u16 unusedAnim;
    u32 curMoveState;
    u32 moveStateNoGravity;
    u32 unusedMoveState;

    partner = PLAYER_FROM_SLOT_B(PLAYER_SLOT_B);
    shouldLetGo = 0;
    if (partner->moveState & MOVE_FLAG_FACING_LEFT) {
        p->moveState = p->moveState | MOVE_FLAG_FACING_LEFT;
    } else {
        p->moveState = p->moveState & ~MOVE_FLAG_FACING_LEFT;
    }

    moveStateNoGravity = p->moveState & ((u32)~MOVE_FLAG_GRAVITY_FLIPPED);
    p->moveState = moveStateNoGravity;
    p->moveState = moveStateNoGravity | (partner->moveState & MOVE_FLAG_GRAVITY_FLIPPED);
    if (PLAY_MODE_IS_SOLO(ACTIVE_PLAY_MODE)) {
        if (partner->identityBits.animState == PAS_KNUCKLES_GLIDE_TURN) {
            carryPose = 1;
        } else {
            carryPose = 2;
        }
    } else {
        if (partner->identityBits.animIndex == 0x203) {
            carryPose = 1;
        } else {
            carryPose = 2;
        }
    }

    scratchValue = carryPose;
    if (scratchValue == 1) {
        switch (p->identityBits.character) {
            case CHARACTER_SONIC:
                p->identityBits.animState = PAS_SONIC_RIDE_PARTNER_TURN;
                p->identityBits.animIndex = 0x5F;
                break;
            case CHARACTER_CREAM:
                p->identityBits.animState = PAS_CREAM_RIDE_PARTNER_TURN;
                p->identityBits.animIndex = 0x102;
                break;
            case CHARACTER_TAILS:
                p->identityBits.animState = PAS_TAILS_RIDE_PARTNER_TURN;
                p->identityBits.animIndex = 0x1A5;
                break;
            case CHARACTER_AMY:
                p->identityBits.animState = PAS_AMY_RIDE_PARTNER_TURN;
                p->identityBits.animIndex = 0x2EB;
                break;
        }
        p->identityBits.animPattern = partner->identityBits.animPattern;
    } else if (scratchValue == 2) {
        switch (p->identityBits.character) {
            case CHARACTER_SONIC:
                p->identityBits.animState = PAS_SONIC_RIDE_PARTNER;
                break;
            case CHARACTER_CREAM:
                p->identityBits.animState = PAS_CREAM_RIDE_PARTNER;
                break;
            case CHARACTER_TAILS:
                p->identityBits.animState = PAS_TAILS_RIDE_PARTNER;
                break;
            case CHARACTER_AMY:
                p->identityBits.animState = PAS_AMY_RIDE_PARTNER;
                break;
        }
    }
    if (((u32)PLAY_MODE_IS_SOLO(ACTIVE_PLAY_MODE)) || ((p->identityBits.inputSource) == 2) || (partner->identityBits.inputSource == 2)) {
        if (partner->identityBits.animState != PAS_KNUCKLES_GLIDE && partner->identityBits.animState != PAS_KNUCKLES_GLIDE_TURN) {
#ifndef NON_MATCHING
            // NOTE: Weirdly the fake-match compile only matches with var_r5 as input, not as output variable.
            asm("mov %0, #1" ::"r"(shouldLetGo));
#else
            shouldLetGo = 1;
#endif
            goto block_44;
        }
    } else {
        partnerAnim = partner->identityBits.animIndex;
        if (((u32)(u16)(partnerAnim - 514) > 1U) && (partnerAnim != 0x1F4)) {
            shouldLetGo = 1;
        }
    }
block_43:
    if (shouldLetGo != 0) {
    block_44:
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            p->qWorldY += +0x900;
        } else {
            p->qWorldY += -0x900;
        }

        p->qSpeedAirX = 0;
        p->qSpeedAirY = 0;
        partner->moveState &= ~MOVE_FLAG_TAG_PAIRED;
        Player_SetStandingHitbox(p);
        p->identityBits.animState = PAS_FALL;
        curMoveState = (p->moveState & ((u32)~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_PUSHING))) | MOVE_FLAG_IN_AIR;
        p->moveState = curMoveState;
        if (curMoveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
            Player_EnterTagChargedAirborne(p);
            return;
        }
        p->stateFn = PlayerState_Airborne;
        PlayerState_Airborne(p);
        return;
    }
    if (Player_ProbeTerrainRaw(3U, p, NULL, NULL) < 0) {
        if (MOVE_FLAG_GRAVITY_FLIPPED & p->moveState) {
            p->qWorldY += 0x900;
        } else {
            p->qWorldY += -0x900;
        }

        if (MOVE_FLAG_FACING_LEFT & p->moveState) {
            scratchValue = p->qWorldX + 0x1000;
        } else {
            scratchValue = p->qWorldX + 0xFFFFF000;
        }
        p->qWorldX = scratchValue;
    }
    Player_AirCollideTerrain(p);
    Player_LandOnObjectIfStanding(p);
    Player_EnforceStageBounds(p);
}

void PlayerTag_StartAmyHammerLaunchAir(PlayerActor *p)
{
    PlayerDrawBlock *unusedBodySprite;
    u8 *unusedPtr;

    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState |= (MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_IN_AIR);
    p->identityBits.animState = PAS_ROLL;
    p->bodyDraw->s.frameFlags &= ~0x4000;
    p->idleLookTimer = 0xF;
    p->qSpeedGround = 0;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    p->stateFn = PlayerTag_StateAmyHammerLaunchAirHold;
    PlayerTag_StateAmyHammerLaunchAirHold(p);
}

void PlayerTag_StateAmyHammerLaunchHold(PlayerActor *p)
{
    s32 ceilingTooClose;
    u16 unusedDist;
    u32 curMoveState;
    u32 unusedMoveState;
    void (*nextCallback)(PlayerActor *);

    ceilingTooClose = 0;
    p->moveState &= ~MOVE_FLAG_GRAVITY_FLIPPED;
    p->moveState |= gPlayers[p->identityBits.partnerIndex].moveState & MOVE_FLAG_GRAVITY_FLIPPED;
    if (--p->idleLookTimer == 0) {
        curMoveState = p->moveState | MOVE_FLAG_IN_AIR;
        p->moveState = curMoveState;
        if (curMoveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            if (Terrain_ScanSurfaceDistanceFar(I(p->qWorldY), I(p->qWorldX), (s32)p->layer, 8, NULL, Terrain_ProbeTileAngleAlongY) >= 40) {
                goto block_6;
            } else {
                goto block_7;
            }
        }
        if (Terrain_ScanSurfaceDistanceFar((s32)p->qWorldY >> 8, (s32)p->qWorldX >> 8, (s32)p->layer, -8, NULL, Terrain_ProbeTileAngleAlongY) <= 0x27) {
            ceilingTooClose = 1;
        }
    block_6:
        if (ceilingTooClose != 0) {
        block_7:
            p->qSpeedAirY = -0x600;
            nextCallback = Player_EnterLaunchUpUncurled;
        } else {
            p->identityBits.animState = PAS_HAMMER_LAUNCHED;
            Player_ResizeToStandingHitbox(p);
            nextCallback = PlayerTag_StateAmyHammerLaunchRise;
        }
        p->stateFn = nextCallback;
        PlayerSfx_Start(p, SFX_AMY_PIKO_PIKO_NEUTRAL);
    }
    if ((Player_EnforceStageBounds(p) << 0x10) == 0) {
        Player_CollideGroundWalls(p);
        Player_SlipOnSteepSlope(p);
    }
}

void PlayerTag_StateAmyHammerLaunchRise(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    s16 phase;
    s16 animEnded;
    s32 unusedValueA;
    s32 unusedValueB;

    animEnded = 0;
    if (p->bodyDraw->s.frameFlags & 0x4000) {
        if (p->identityBits.animPattern == 0) {
            p->identityBits.animPattern = 1;
            if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                p->qWorldY += Q(1);
            } else {
                p->qWorldY -= Q(1);
            }
            p->qSpeedAirY = -Q(4);
        } else {
            animEnded = 1;
        }
        bodySprite = p->bodyDraw;
        bodySprite->s.frameFlags &= ~0x4000;
    }
    if (animEnded != 0) {
        p->idleLookTimer = -1;
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            p->qWorldY += Q(1);
        } else {
            p->qWorldY -= Q(1);
        }

        p->qSpeedAirY = -Q(4);
        p->identityBits.animState = PAS_SPIN_JUMP_SLOW;
    } else {
        phase = p->idleLookTimer;
        if (phase == -1) {
            p->idleLookTimer = -2;
            p->qSpeedAirX = animEnded;
            p->qSpeedAirY = -0xA00;
        } else if (phase == -2) {
            p->stateFn = Player_EnterLaunchUpUncurled;
            p->moveState |= MOVE_FLAG_IN_AIR;
        }
    }
    if (!Player_EnforceStageBounds(p)) {
        Player_MoveByVelocity(p);
        Player_CollideGroundWalls(p);
        Player_SlipOnSteepSlope(p);
    }
}

void PlayerTag_StartAmyHammerSwing(PlayerActor *p)
{
    PlayerActor *partner;
    PlayerDrawBlock *bodySprite;
    u32 prevMoveState;
    u32 curMoveState;
    u32 unusedFlags;
    u8 *unusedPtr;

    partner = PLAYER_FROM_SLOT_B(PLAYER_SLOT_B);
    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;
    prevMoveState = p->moveState;
    curMoveState = p->moveState |= MOVE_FLAG_NO_PLAYER_BUMP;
    p->moveState = curMoveState;
    p->qWorldX = partner->qWorldX;
    p->qWorldY = partner->qWorldY;

    if (partner->moveState & MOVE_FLAG_FACING_LEFT) {
        p->moveState |= MOVE_FLAG_FACING_LEFT;
    } else {
        p->moveState = curMoveState & ~MOVE_FLAG_FACING_LEFT;
    }

    p->qWorldY = partner->qWorldY;
    p->idleLookTimer = 0x14;
    p->qSpeedGround = 0;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    PlayerAmy_SpawnHammerHearts(p);
    p->stateFn = PlayerTag_StateAmyPartnerHammerGround;
    PlayerTag_StateAmyPartnerHammerGround(p);
}

void PlayerTag_StateAmyHammerLaunchAirHold(PlayerActor *p)
{
    s32 ceilingTooClose;
    u16 unusedDist;
    u32 curMoveState;
    u32 moveStateNoGravity;
    void (*unusedCallback)(PlayerActor *);

    ceilingTooClose = 0;
    moveStateNoGravity = p->moveState & ((u32)~MOVE_FLAG_GRAVITY_FLIPPED);
    p->moveState = moveStateNoGravity;
    p->moveState |= gPlayers[p->identityBits.partnerIndex].moveState & MOVE_FLAG_GRAVITY_FLIPPED;
    if (--p->idleLookTimer == 0) {
        curMoveState = p->moveState | MOVE_FLAG_IN_AIR;
        p->moveState = curMoveState;
        if (curMoveState & 0x10000) {
            if (Terrain_ScanSurfaceDistanceFar(I(p->qWorldY), I(p->qWorldX), p->layer, 8, NULL, Terrain_ProbeTileAngleAlongY) >= 40) {
                goto block_6;
            } else {
                goto block_7;
            }
        }
        if (Terrain_ScanSurfaceDistanceFar((s32)p->qWorldY >> 8, (s32)p->qWorldX >> 8, (s32)p->layer, -8, NULL, Terrain_ProbeTileAngleAlongY) <= 0x27) {
            ceilingTooClose = 1;
        }
    block_6:
        if (ceilingTooClose != 0) {
        block_7:
            p->qSpeedAirY = -0x600;
            p->stateFn = Player_EnterSpinFall;
        } else {
            p->identityBits.animState = PAS_HAMMER_LAUNCHED;
            Player_ResizeToStandingHitbox(p);
            p->stateFn = PlayerTag_StateAmyHammerLaunchAirRise;
        }

        PlayerSfx_Start(p, SFX_AMY_PIKO_PIKO_NEUTRAL);
    }

    if (!Player_EnforceStageBounds(p)) {
        Player_CollideGroundWalls(p);
        Player_SlipOnSteepSlope(p);
    }
}

void PlayerTag_StateAmyHammerLaunchAirRise(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    s16 phase;
    s16 animEnded;
    s32 unusedValueA;
    s32 unusedValueB;

    animEnded = 0;
    if (p->bodyDraw->s.frameFlags & 0x4000) {
        if (p->identityBits.animPattern == 0) {
            p->identityBits.animPattern = 1;
            if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                p->qWorldY += Q(1);
            } else {
                p->qWorldY -= Q(1);
            }
            p->qSpeedAirY = -Q(4);
        } else {
            animEnded = 1;
        }
        bodySprite = p->bodyDraw;
        bodySprite->s.frameFlags &= ~0x4000;
    }
    if (animEnded != 0) {
        p->idleLookTimer = -1;
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            p->qWorldY += Q(1);
        } else {
            p->qWorldY -= Q(1);
        }
        p->qSpeedAirY = -Q(4);
        p->identityBits.animState = PAS_SPIN_JUMP_SLOW;
    } else {
        phase = p->idleLookTimer;
        if (phase == -1) {
            p->idleLookTimer = -2;
            p->qSpeedAirX = animEnded;
            p->qSpeedAirY = -0x700;
        } else if (phase == -2) {
            p->stateFn = Player_EnterSpinFall;
            p->moveState |= MOVE_FLAG_IN_AIR;
        }
    }
    if ((Player_EnforceStageBounds(p) << 0x10) == 0) {
        Player_MoveByVelocity(p);
        Player_CollideGroundWalls(p);
        Player_SlipOnSteepSlope(p);
    }
}

void PlayerTag_StartAmyHammerSwingAir(PlayerActor *p)
{
    PlayerActor *partner;
    PlayerDrawBlock *bodySprite;
    u32 unusedMoveStateA;
    u32 unusedMoveStateB;
    u32 unusedFlags;
    u8 *unusedPtr;

    partner = PLAYER_FROM_SLOT_B(PLAYER_SLOT_B);
    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;

    p->moveState |= (MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_IN_AIR);
    p->qWorldX = partner->qWorldX;
    p->qWorldY = partner->qWorldY;

    if (partner->moveState & MOVE_FLAG_FACING_LEFT) {
        p->moveState |= MOVE_FLAG_FACING_LEFT;
    } else {
        p->moveState = p->moveState & ~MOVE_FLAG_FACING_LEFT;
    }

    p->qWorldY = partner->qWorldY;
    p->idleLookTimer = 30;
    p->qSpeedGround = 0;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    PlayerAmy_SpawnTagAirHearts(p);
    p->stateFn = PlayerTag_StateAmyPartnerHammerAir;
    PlayerTag_StateAmyPartnerHammerAir(p);
}

void PlayerFx_UpdateBrakeDust(PlayerActor *p)
{
    s32 unusedValue;
    u8 *unusedBytePtr;
    u8 unusedByte;

    if ((ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART)
        && (((p->identityBits.inputSource == 1)) || (p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 4))
        && ((u32)(u16)((u16)p->identityBits.animState - PAS_BRAKE) <= 2U)) {
        s32 dustTimer, dustPhase;
        dustTimer = p->dustSpawnCounter = (p->dustSpawnCounter + 1) % 16u;
        dustPhase = 3;
        dustPhase &= dustTimer;
        if (dustPhase == 3) {
            PlayerFx_SpawnBrakeDust(p);
        }
    }
}

void PlayerFx_UpdateGrindSparks(PlayerActor *p)
{
    s32 sparkPhase, timerCopy;
    s32 unusedValue;
    u8 sparkTimer;
    u8 *sparkTimerPtr;

    if (((p->identityBits.inputSource == 1) || (p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 4)) && (p->moveState & MOVE_FLAG_GRINDING)) {
        sparkTimerPtr = &p->dustSpawnCounter;
        sparkTimer = (*sparkTimerPtr + 1) & 0xF;
        *sparkTimerPtr = sparkTimer;
        if (p->identityBits.animState == PAS_SONIC_GRIND_WITH_AMY || p->identityBits.animState == PAS_SONIC_GRIND_WITH_AMY_ALT) {
            sparkPhase = 7;
            timerCopy = sparkTimer;
            sparkPhase &= timerCopy;
            if (sparkPhase == 7) {
                PlayerFx_SpawnGrindSparksAlt(p);
            }
        } else {
            sparkPhase = 7;
            timerCopy = sparkTimer;
            sparkPhase &= timerCopy;
            if (sparkPhase == 7) {
                PlayerFx_SpawnGrindSparks(p);
            }
        }
    }
}

void PlayerState_AssignHandler(PlayerActor *p, void (*callback)(PlayerActor *)) { p->stateFn = callback; }

void Player_ClearTransientState(PlayerActor *p)
{
    PlayerDrawBlock *unusedBodySprite;
    u32 unusedMaskA;
    u32 unusedMaskB;
    u32 unusedMaskC;
    u8 *unusedBytePtr;

    // NOTE: This only matches without call to PlayerSfx_StopIfOnWater().
    if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
        if (p->moveState & MOVE_FLAG_ON_WATER_SURFACE) {
            PlayerSfx_Stop(p, SFX_PLAYER_LOOP_STOP);
        }
    }

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
}

void PlayerState_GoalCoast(PlayerActor *p)
{
    if (!(MOVE_FLAG_OBJECT_CONTROLLED & p->moveState)) {
        if (!(p->moveState & MOVE_FLAG_IN_AIR)) {
            Player_HandleGroundRunInput(p);
            Player_ApplySlopeGravity(p);
            Player_GroundSpeedToVelocity(p);
            Player_MoveByVelocity(p);
            Player_KeepGroundedOrFall(p);
            return;
        }
        Player_ApplyAirSteering(p);
        Player_ApplyGravity(p);
        Player_MoveByVelocity(p);
        Player_LevelAirRotation(p);
        Player_AirCollideTerrain(p);

        if (!(p->moveState & MOVE_FLAG_IN_AIR)) {
            p->identityBits.animState = PAS_RUN;
        }
    }
}

void PlayerState_GoalVictoryPose(PlayerActor *p)
{
    if (p->idleLookTimer != -1) {
        p->idleLookTimer--;
    }
    if ((p->idleLookTimer == 0) && (PLAY_MODE_IS_SOLO_OR_COOP(ACTIVE_PLAY_MODE))) {
        StageController_EnterResults();
    }
}

void PlayerGimmick_LeaveGrindRail(PlayerActor *p)
{
    p->moveState &= ~MOVE_FLAG_GRINDING;
    p->layer = PLAYER_LAYER_ID_BACK;
    PlayerSfx_Stop(p, SFX_GRINDING);

    p->identityBits.grindRailId = 0;
    Player_EnterIdle(p);
}

void PlayerGimmick_LaunchOffGrindRailEnd(PlayerActor *p)
{
    p->moveState &= ~MOVE_FLAG_GRINDING;
    p->layer = PLAYER_LAYER_ID_BACK;
    PlayerSfx_Stop(p, SFX_GRINDING);

    if ((u32)(u16)((u16)p->identityBits.animState - PAS_SONIC_GRIND_WITH_AMY) <= 1U) {
        PlayerGimmick_JumpOffGrindRailWithAmy(p);
        return;
    }
    PlayerGimmick_JumpOffGrindRail(p);
}

void Player_EnterTurnAround(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    u16 unusedAnim;

    p->moveState &= ((u32)~(MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_PUSHING));
    if ((u32)(u16)(p->identityBits.animState - PAS_BRAKE) <= 1U) {
        p->identityBits.animState = PAS_BRAKE_TURN;
    } else {
        p->identityBits.animState = PAS_TURN;
    }

    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;
    p->identityBits.grindRailId = 0;
    PlayerBoost_Cancel(p);
    p->qSpeedGround = 0;
    p->moveState ^= MOVE_FLAG_FACING_LEFT;
    p->stateFn = PlayerState_TurnAround;
    PlayerState_TurnAround(p);
}

void PlayerState_TurnAround(PlayerActor *p)
{
    if (!Player_TryCrouchOrRoll(p) && !Player_TryLookUp(p)) {
        if (PlayerTag_HandleChargeInput(p)) {
            p->stateFn = Player_EnterTagChargedGround;
            return;
        }
        if (Player_TryGroundAttack(p) == 0) {
            if (p->bodyDraw->s.frameFlags & 0x4000) {
                p->stateFn = Player_EnterIdle;
                return;
            }
            if (!Player_EnforceStageBounds(p)) {
                Player_GroundSpeedToVelocity(p);
                Player_MoveByVelocity(p);
                Player_CollideGroundWalls(p);
                if (!Player_TryJump(p)) {
                    Player_KeepGroundedOrFall(p);
                    Player_SlipOnSteepSlope(p);
                }
            }
        }
    }
}

void Player_EnterFall(PlayerActor *p)
{
    u32 newMoveState;

    newMoveState = (p->moveState & ((u32)~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_PUSHING))) | MOVE_FLAG_IN_AIR;
    p->moveState = newMoveState;
    if (newMoveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
        Player_EnterTagChargedAirborne(p);
        return;
    }
    p->stateFn = PlayerState_Airborne;
    PlayerState_Airborne(p);
}

void Player_EnterSpinFall(PlayerActor *p)
{
    s16 unusedAbsA;
    s16 unusedAbsB;

    p->moveState = (p->moveState & ((u32)~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_PUSHING))) | MOVE_FLAGS_JUMPING;

    if (ABS(p->qSpeedAirX) < Q(1.25)) {
        p->identityBits.animState = PAS_SPIN_JUMP_SLOW;
    } else {
        p->identityBits.animState = PAS_SPIN_JUMP_FAST;
    }

    Player_SetCurledHitbox(p);
    p->stateFn = PlayerState_Airborne;
    PlayerState_Airborne(p);
}

void PlayerGimmick_EnterPandaCart(PlayerActor *p)
{
    p->moveState = (p->moveState & ((u32)~(MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAG_SPINNING))) | MOVE_FLAG_NO_PLAYER_BUMP;
    PlayerTag_AbortCharge(p);
    p->qSpeedGround = 0;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    p->identityBits.grindRailId = 0;
    p->identityBits.launchedIntoAir = 0;
    p->identityBits.animState = PAS_PANDA_CART_RIDE;
    PlayerTag_AbortCharge(p);
    PlayerBoost_Cancel(p);
    PlayerSfx_Start(p, SFX_PANDA_CART);
    p->stateFn = PlayerGimmick_StatePandaCart;
    PlayerGimmick_StatePandaCart(p);
}

void PlayerGimmick_EnterMinecart(PlayerActor *p)
{
    u8 *unusedBytePtr;

    p->moveState = (p->moveState & ((u32)~(MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAG_SPINNING))) | MOVE_FLAG_NO_PLAYER_BUMP;
    PlayerTag_AbortCharge(p);
    PlayerBoost_Cancel(p);
    p->qSpeedGround = 0;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    p->identityBits.grindRailId = 0;
    p->identityBits.launchedIntoAir = 0;
    p->identityBits.animState = PAS_CART_RIDE;
    PlayerSfx_Start(p, SFX_MINECART_ROLL);
    p->stateFn = PlayerGimmick_StateMinecart;
    PlayerGimmick_StateMinecart(p);
}

void PlayerGimmick_StateMinecart(PlayerActor *p)
{
    if ((Player_TryJump(p) << 0x10) != 0) {
        PlayerSfx_Stop(p, SFX_MINECART_ROLL);
        return;
    }

    PlayerSfx_StartOrKeep(p, SFX_MINECART_ROLL);
    if (!(p->moveState & MOVE_FLAG_ON_ENTITY)) {
        p->rotation = 0;
        p->qSpeedGround = Q(0);
        p->qSpeedAirX = Q(0);
        p->qSpeedAirY = Q(0);
        p->qWorldY -= Q(32);
        p->stateFn = Player_EnterForcedSpinJump;
        PlayerSfx_Stop(p, SFX_MINECART_ROLL);
    }
}

void PlayerGimmick_StatePandaCart(PlayerActor *p)
{
    u8 unusedByte;

    if ((Player_TryJump(p) << 0x10) != 0) {
        PlayerSfx_Stop(p, SFX_PANDA_CART);
        return;
    }

    if (!(p->moveState & MOVE_FLAG_ON_ENTITY)) {
        p->rotation = 0;
        p->qSpeedGround = Q(0);
        p->qSpeedAirX = Q(0);
        p->qSpeedAirY = Q(0);
        p->qWorldY -= Q(32);
        p->stateFn = Player_EnterForcedSpinJump;
        PlayerSfx_Stop(p, SFX_PANDA_CART);
    }
}

void PlayerGimmick_EnterMazeAimVertical(PlayerActor *p)
{
    PlayerGimmick_InitMazeEntry(p);
    p->stateFn = PlayerGimmick_StateMazeEntryVertical;
    PlayerGimmick_StateMazeEntryVertical(p);
}

void PlayerGimmick_EnterMazeAimHorizontal(PlayerActor *p)
{
    PlayerGimmick_InitMazeEntry(p);
    p->stateFn = PlayerGimmick_StateMazeAimHorizontal;
    PlayerGimmick_StateMazeAimHorizontal(p);
}

void PlayerGimmick_StateMazeAimHorizontal(PlayerActor *p)
{
    s16 unusedSpeed;

    PlayerGimmick_MazeStepTowardNode(p);
    if (0x20 & (u16)p->idleLookTimer) {
        p->qSpeedAirX = -0x800;
    } else {
        p->qSpeedAirX = +0x800;
    }

    p->identityBits.hideLimbsOnce = 1;
    if ((p->idleLookTimer == 0) || (p->newKeys & gStageData.padLayout.keyJump)) {
        PlayerSfx_Start(p, SFX_MAZE_TRANSIT);
        p->qWorldX = p->qAnchorX;
        p->qWorldY = p->qAnchorY;
        p->stateFn = PlayerGimmick_StateMazeTravel;
        PlayerGimmick_StateMazeTravel(p);
    }
}

void PlayerGimmick_EnterMazeCorner(PlayerActor *p)
{
    p->idleLookTimer = 10;
    p->stateFn = PlayerGimmick_StateMazeCornerTurn;
    PlayerGimmick_StateMazeCornerTurn(p);
}

void PlayerGimmick_StateMazeTravel(PlayerActor *p)
{
    s16 unusedScreenPos;
    s32 unusedValue;
    s16 screenX, screenY;

    p->qWorldX += p->qSpeedAirX;
    if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
        p->qWorldY = p->qWorldY - p->qSpeedAirY;
    } else {
        p->qWorldY = p->qWorldY + p->qSpeedAirY;
    }

    screenX = I(p->qWorldX) - gCameraState.x;
    screenY = I(p->qWorldY) - gCameraState.y;

    if ((screenX < -127) || (screenX > (DISPLAY_WIDTH + 127)) || (((s32)screenY <= -128)) || ((s32)screenY >= DISPLAY_HEIGHT + 128)) {
        Player_EnterIdle(p);
    }
}

void PlayerGimmick_EnterMazeExit(PlayerActor *p)
{
    p->idleLookTimer = 30;
    p->stateFn = PlayerGimmick_StateMazeExitApproach;
    PlayerGimmick_StateMazeExitApproach(p);
}

void PlayerGimmick_EnterUfoPlatform(PlayerActor *p)
{
    u8 *unusedBytePtr;

    Player_ResizeToStandingHitbox(p);
    p->moveState = (p->moveState & ((u32)~(MOVE_FLAG_TAG_PAIRED | MOVE_FLAGS_JUMPING))) | MOVE_FLAG_NO_PLAYER_BUMP;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    p->rotation = 0;
    p->identityBits.animState = PAS_RUN;
    p->identityBits.grindRailId = 0;
    p->identityBits.launchedIntoAir = 0;
    PlayerTag_AbortCharge(p);
    p->stateFn = PlayerGimmick_StateRideUfoPlatform;
    PlayerGimmick_StateRideUfoPlatform(p);
}

void PlayerGimmick_StateIceLauncherFlight(PlayerActor *p)
{
    if (!Player_EnforceStageBounds(p)) {
        Player_ApplyGravity(p);
        Player_MoveByVelocity(p);
        Player_LevelAirRotation(p);
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);

        if (--p->idleLookTimer == 0) {
            p->stateFn = PlayerIceLauncher_ResolveLanding;
        }
    }
}

void PlayerState_Airborne(PlayerActor *p)
{
    if (!PlayerTag_HandleChargeInput(p)) {
        PlayerAnim_UpdateJumpPhase(p);
        Player_ApplyAirSteering(p);
        if (!Player_EnforceStageBounds(p)) {
            Player_ApplyGravity(p);
            Player_MoveByVelocity(p);
            Player_LevelAirRotation(p);
            Player_AirCollideTerrain(p);
            Player_LandOnObjectIfStanding(p);
        }
    }
}

void PlayerState_AirborneNoTagCharge(PlayerActor *p)
{
    PlayerAnim_UpdateJumpPhase(p);
    Player_ApplyAirSteering(p);
    if (!Player_EnforceStageBounds(p)) {
        Player_ApplyGravity(p);
        Player_MoveByVelocity(p);
        Player_LevelAirRotation(p);
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);
    }
}

void PlayerState_Halted(PlayerActor *p) { }

void PlayerState_AirborneLaunched(PlayerActor *p)
{
    if (!PlayerTag_HandleChargeInput(p)) {
        PlayerAnim_UpdateJumpPhase(p);
        Player_ApplyAirSteering(p);
        if (!Player_EnforceStageBounds(p)) {
            Player_ApplyGravity(p);
            Player_MoveByVelocity(p);
            Player_LevelAirRotation(p);
            Player_AirCollideTerrain(p);
            Player_LandOnObjectIfStanding(p);
        }
    }
}

void Player_EnterEdgeBalanceForward(PlayerActor *p)
{
    p->moveState &= ~MOVE_FLAG_TAG_PAIRED;
    p->identityBits.animState = PAS_EDGE_FORWARD;
    p->qSpeedGround = 0;
    p->rotation = 0;
    p->stateFn = PlayerState_EdgeBalanceForward;
    PlayerState_EdgeBalanceForward(p);
}

void Player_EnterEdgeBalanceBackward(PlayerActor *p)
{
    p->moveState &= ~MOVE_FLAG_TAG_PAIRED;
    p->identityBits.animState = PAS_EDGE_BACKWARD;
    p->qSpeedGround = 0;
    p->rotation = 0;
    p->stateFn = PlayerState_EdgeBalanceBackward;
    PlayerState_EdgeBalanceBackward(p);
}

void Player_ApplyFlightPhysics(PlayerActor *p)
{
    p->qAcceleration >>= 1;
    Player_ApplyAirSteering(p);
    Player_MoveByVelocity(p);
    Player_LevelAirRotation(p);
    Player_AirCollideTerrain(p);
    Player_LandOnObjectIfStanding(p);
    Player_EnforceStageBounds(p);
}

void Player_EnterTagChargedTurnAround(PlayerActor *p)
{
    p->moveState = (p->moveState & ((u32)~(MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_PUSHING))) | MOVE_FLAG_TAG_ACTION_CHARGED;
    p->identityBits.animState = PAS_TAG_ACTION_TURN;
    p->bodyDraw->s.frameFlags &= ~0x4000;
    p->qSpeedGround = 0;
    p->moveState ^= MOVE_FLAG_FACING_LEFT;
    p->stateFn = PlayerState_TagChargedTurnAround;
    PlayerState_TagChargedTurnAround(p);
}

void PlayerState_TagChargedTurnAround(PlayerActor *p)
{
    if (PlayerTag_HandleChargeInput(p) && !Player_TryCrouchOrRoll(p) && !Player_TryLookUp(p)) {
        if (p->bodyDraw->s.frameFlags & 0x4000) {
            p->stateFn = Player_EnterTagChargedGround;
        }
        Player_ApplySlopeGravity(p);
        if ((Player_EnforceStageBounds(p) << 0x10) == 0) {
            Player_GroundSpeedToVelocity(p);
            Player_MoveByVelocity(p);
            Player_CollideGroundWalls(p);
            if ((Player_TryJump(p) << 0x10) == 0) {
                Player_KeepGroundedOrFall(p);
                Player_SlipOnSteepSlope(p);
            }
        }
    }
}

void Player_EnterTagChargedAirborne(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;

    p->moveState = (p->moveState & ((u32)~(MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_SPINNING))) | MOVE_FLAG_TAG_ACTION_CHARGED;
    p->identityBits.animState = PAS_TAG_ACTION_JUMP;
    Player_ResizeToStandingHitbox(p);
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;
    p->stateFn = PlayerState_TagChargedAirborne;
    PlayerState_TagChargedAirborne(p);
}

void PlayerState_TagChargedAirborne(PlayerActor *p)
{
    if (PlayerTag_HandleChargeInput(p)) {
        PlayerAnim_UpdateJumpPhase(p);
        Player_ApplyAirSteering(p);
        if (!Player_EnforceStageBounds(p)) {
            Player_ApplyGravity(p);
            Player_MoveByVelocity(p);
            Player_LevelAirRotation(p);
            Player_AirCollideTerrain(p);
            Player_LandOnObjectIfStanding(p);
        }
    }
}

void PlayerState_HurtKnockback(PlayerActor *p)
{
    if (!Player_EnforceStageBounds(p)) {
        Player_ApplyGravity(p);
        Player_MoveByVelocity(p);
        Player_CollideGroundWalls(p);
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);
    }
}

void PlayerTag_EnterCreamLinkedGround(PlayerActor *p)
{
    p->moveState = (p->moveState | MOVE_FLAG_TAG_PAIRED) & ~MOVE_FLAG_NO_PLAYER_BUMP;
    Player_ResizeToStandingHitbox(p);
    p->idleLookTimer = 360;
    if (p->qSpeedGround != 0) {
        PlayerTag_EnterCreamLinkedRun(p);
    } else {
        p->identityBits.animState = PAS_IDLE;
        p->idleLookTimer = 30;
        p->identityBits.grindRailId = 0;
        PlayerBoost_Cancel(p);
        p->stateFn = PlayerTag_StateCreamTagIdle;
        PlayerTag_StateCreamTagIdle(p);
    }
}

void PlayerTag_EnterCreamLinkedRun(PlayerActor *p)
{
    p->moveState = (p->moveState | MOVE_FLAG_TAG_PAIRED) & ~MOVE_FLAG_NO_PLAYER_BUMP;
    Player_ResizeToStandingHitbox(p);
    p->identityBits.animState = PAS_RUN;
    p->dustSpawnCounter = 0;
    p->identityBits.grindRailId = 0;
    p->stateFn = PlayerTag_StateCreamTagRun;
    PlayerTag_StateCreamTagRun(p);
}

void PlayerState_PikoHammerAttack(PlayerActor *p)
{
    u8 *unusedDelayPtr;
    u8 unusedDelayA;
    u8 unusedDelayB;

    Player_ApplySlopeGravity(p);
    if (!Player_EnforceStageBounds(p)) {
        Player_GroundSpeedToVelocity(p);
        Player_MoveByVelocity(p);
        Player_CollideGroundWalls(p);
        Player_KeepGroundedOrFall(p);
        Player_SlipOnSteepSlope(p);

        if (p->sfxTimer != 0) {
            if (--p->sfxTimer == 0) {
                PlayerSfx_Start(p, SFX_AMY_PIKO_PIKO_NEUTRAL);
            }
        }
        if (p->bodyDraw->s.frameFlags & 0x4000) {
            p->stateFn = Player_EnterIdle;
        }
        if (p->moveState & MOVE_FLAG_IN_AIR) {
            p->stateFn = Player_EnterSpinFall;
        }
    }
}

void PlayerGimmick_EnterSuctionDashUp(PlayerActor *p)
{
    PlayerGimmick_InitSuctionIntake(p);
    p->qSpeedAirX = 0;
    p->qSpeedAirY = -0xC00;
    p->stateFn = PlayerGimmick_StateSuctionDashAlign;
    PlayerGimmick_StateSuctionDashAlign(p);
}

void PlayerGimmick_EnterSuctionDashDown(PlayerActor *p)
{
    PlayerGimmick_InitSuctionIntake(p);
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0xC00;
    p->stateFn = PlayerGimmick_StateSuctionDashAlign;
    PlayerGimmick_StateSuctionDashAlign(p);
}

void PlayerGimmick_EnterSuctionDashLeft(PlayerActor *p)
{
    PlayerGimmick_InitSuctionIntake(p);
    p->qSpeedAirX = -0xC00;
    p->qSpeedAirY = -0x80;
    p->stateFn = PlayerGimmick_StateSuctionDashAlign;
    PlayerGimmick_StateSuctionDashAlign(p);
}

void PlayerGimmick_EnterSuctionDashRight(PlayerActor *p)
{
    PlayerGimmick_InitSuctionIntake(p);
    p->qSpeedAirX = 0xC00;
    p->qSpeedAirY = 0x80;
    p->stateFn = PlayerGimmick_StateSuctionDashAlign;
    PlayerGimmick_StateSuctionDashAlign(p);
}

void PlayerGimmick_StateSuctionDashAlign(PlayerActor *p)
{
    s16 *unusedCounterPtr;
    s16 unusedCounter;
    s32 qPosX;
    s32 qPosXStepped;
    s32 qPosY;
    s32 qPosYStepped;
    s32 qTargetX;
    s32 qTargetY;

    qTargetX = p->qAnchorX;
    qTargetY = p->qAnchorY;
    qPosX = p->qWorldX;
    if (qPosX > qTargetX) {
        p->qWorldX = qPosX + 0xFFFFFE00;
    }
    qPosXStepped = p->qWorldX;
    if (qPosXStepped < qTargetX) {
        p->qWorldX = qPosXStepped + 0x200;
    }
    qPosY = p->qWorldY;
    if (qPosY > qTargetY) {
        p->qWorldY = qPosY + 0xFFFFFE00;
    }
    qPosYStepped = p->qWorldY;
    if (qPosYStepped < qTargetY) {
        p->qWorldY = qPosYStepped + 0x200;
    }

    if (--p->idleLookTimer == 0) {
        StageAudio_StopSong(SFX_SUCTION);
        StageAudio_PlaySong(SFX_SUCTION_EXIT);
        p->qWorldX = qTargetX;
        p->qWorldY = qTargetY;
        p->stateFn = PlayerGimmick_StateSuctionTravel;
        PlayerGimmick_StateSuctionTravel(p);
    }
}

void PlayerGimmick_EnterSuctionShotUp(PlayerActor *p)
{
    PlayerGimmick_PrepareSuctionShot(p);
    p->qSpeedAirX = 0;
    p->qSpeedAirY = -0xA00;
    p->stateFn = PlayerGimmick_StateSuctionExitApproach;
    PlayerGimmick_StateSuctionExitApproach(p);
}

void PlayerGimmick_EnterSuctionShotDown(PlayerActor *p)
{
    PlayerGimmick_PrepareSuctionShot(p);
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0xA00;
    p->stateFn = PlayerGimmick_StateSuctionExitApproach;
    PlayerGimmick_StateSuctionExitApproach(p);
}

void PlayerGimmick_EnterSuctionShotLeft(PlayerActor *p)
{
    PlayerGimmick_PrepareSuctionShot(p);
    p->qSpeedAirX = -0xA00;
    p->qSpeedAirY = 0;
    p->stateFn = PlayerGimmick_StateSuctionExitApproach;
    PlayerGimmick_StateSuctionExitApproach(p);
}

void PlayerGimmick_EnterSuctionShotRight(PlayerActor *p)
{
    PlayerGimmick_PrepareSuctionShot(p);
    p->qSpeedAirX = 0xA00;
    p->qSpeedAirY = 0;
    p->stateFn = PlayerGimmick_StateSuctionExitApproach;
    PlayerGimmick_StateSuctionExitApproach(p);
}

void PlayerGimmick_PrepareSuctionShot(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    u8 *unusedBytePtr;

    Player_ResizeToCurledHitbox(p);
    p->moveState = (p->moveState & ((u32)~(MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_ON_ENTITY))) | MOVE_FLAGS_JUMPING;
    p->identityBits.animState = PAS_ROLL;
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;
    p->rotation = 0;
    p->idleLookTimer = 30;
    p->identityBits.grindRailId = 0;
    p->identityBits.launchedIntoAir = 0;
}

void PlayerGimmick_StateSuctionShotFly(PlayerActor *p)
{
    u32 newMoveState;

    p->qWorldX += p->qSpeedAirX;
    p->qWorldY += p->qSpeedAirY;

    if (--p->idleLookTimer == 0) {
        p->stateFn = Player_EnterFall;
        newMoveState = (p->moveState & ((u32)~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_PUSHING))) | MOVE_FLAG_IN_AIR;
        p->moveState = newMoveState;
        if (newMoveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
            Player_EnterTagChargedAirborne(p);
            return;
        }
        p->stateFn = PlayerState_Airborne;
        PlayerState_Airborne(p);
    }
}

void PlayerGimmick_StateFerrisWheelHang(PlayerActor *p) { }

void PlayerGimmick_EnterIceSlideRight(PlayerActor *p)
{
    p->moveState &= ~MOVE_FLAG_FACING_LEFT;
    p->qSpeedGround = 0x300;
    PlayerGimmick_StartForcedSlide(p);
}

void PlayerGimmick_EnterIceSlideLeft(PlayerActor *p)
{
    p->moveState |= MOVE_FLAG_FACING_LEFT;
    p->qSpeedGround = -0x300;
    PlayerGimmick_StartForcedSlide(p);
}

void PlayerGimmick_StateIceSlide(PlayerActor *p)
{
    s16 unusedAbsA;
    s16 unusedAbsB;

    if (ABS(p->qSpeedGround) < Q(3)) {
        if ((s32)p->qSpeedGround < 0) {
            p->qSpeedGround = -Q(3);
        } else {
            p->qSpeedGround = +Q(3);
        }
    }
    Player_ApplySlopeGravity(p);
    if (!Player_EnforceStageBounds(p)) {
        Player_GroundSpeedToVelocity(p);
        Player_MoveByVelocity(p);
        Player_KeepGroundedOrFall(p);
        Player_SlipOnSteepSlope(p);
        if (p->stateFn != PlayerGimmick_StateIceSlide) {
            PlayerSfx_Stop(p, SFX_PANDA_CART);
        }
    }
}

void Player_EnterCurledBounce(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;

    p->moveState = (p->moveState & ((u32)~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_ON_ENTITY))) | MOVE_FLAGS_JUMPING;
    Player_SetCurledHitbox(p);
    p->identityBits.animState = PAS_SPIN_JUMP_SLOW;
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;
    p->rotation = 0;
    p->qSpeedGround = 0;
    p->stateFn = PlayerState_CurledBounce;
    PlayerState_CurledBounce(p);
}

void PlayerState_CurledBounce(PlayerActor *p)
{
    PlayerAnim_UpdateJumpPhase(p);
    if ((Player_EnforceStageBounds(p) << 0x10) == 0) {
        Player_ApplyGravity(p);
        Player_MoveByVelocity(p);
        Player_LevelAirRotation(p);
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);
        if ((s32)p->qSpeedAirY >= 0) {
            p->identityBits.animState = PAS_FALL;
            Player_SetStandingHitbox(p);
            p->stateFn = Player_EnterFall;
        }
    }
}

void Player_UnreferencedNoOp(void) { }

void PlayerTag_EnterBoostPartnerSpinDash(PlayerActor *partner)
{
    partner->moveState = (partner->moveState & ~MOVE_FLAG_PUSHING) | (MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_SPINNING);
    Player_ResizeToCurledHitbox(partner);
    partner->identityBits.animState = PAS_SPIN_DASH;
    partner->qSpeedGround = 0;
    partner->idleLookTimer = 0xA;
    partner->stateFn = PlayerTag_StateBoostPartnerSpinDash;
    PlayerTag_StateBoostPartnerSpinDash(partner);
}

void PlayerTag_StateBoostPartnerSpinDash(PlayerActor *p)
{
    s16 *unusedCounterPtr;
    s16 unusedCounter;
    u32 newMoveState;
    void (*unusedNextCallback)(PlayerActor *);

    if (--p->idleLookTimer == 0) {
        newMoveState = p->moveState & ~MOVE_FLAG_NO_PLAYER_BUMP;
        p->moveState = newMoveState;
        if (newMoveState & 4) {
            p->stateFn = Player_EnterSpinFall;
        } else {
            p->stateFn = Player_EnterIdle;
        }
    }
    if (!Player_EnforceStageBounds(p)) {
        Player_CollideGroundWalls(p);
        Player_LandOnObjectIfStanding(p);
    }
}

void PlayerTag_EnterCarriedByTails(PlayerActor *p)
{
    p->moveState = (p->moveState & ~MOVE_FLAG_PUSHING) | (MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_IN_AIR);
    p->identityBits.animState = PAS_HANG_FROM_PARTNER;
    p->qSpeedGround = 0;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    p->rotation = 0;
    Player_SetStandingHitbox(p);
    PlayerSfx_Start(p, SFX_TAILS_FLYING);
    p->stateFn = PlayerTag_StateCarriedByTails;
    PlayerTag_StateCarriedByTails(p);
}

void PlayerTag_StatePiggyBackLeap(PlayerActor *p)
{
    if ((s32)p->qSpeedAirY >= 0) {
        if (p->identityBits.animPattern == 1) {
            p->identityBits.animPattern++;
        }
    }
    if (p->bodyDraw->s.frameFlags & 0x4000) {
        if (p->identityBits.animPattern == 2) {
            p->identityBits.animPattern++;
            p->stateFn = PlayerState_Airborne;
        }
    }
    PlayerAnim_UpdateJumpPhase(p);
    Player_ApplyAirSteering(p);

    if (!Player_EnforceStageBounds(p)) {
        Player_ApplyGravity(p);
        Player_MoveByVelocity(p);
        Player_LevelAirRotation(p);
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);
    }
}

void PlayerTag_StateTailsPiggyBackBase(PlayerActor *p)
{
    if (p->bodyDraw->s.frameFlags & 0x4000) {
        if (p->identityBits.animPattern == 1) {
            p->stateFn = Player_EnterIdle;
        } else {
            p->identityBits.animPattern++;
        }
    }
    Player_ApplySlopeGravity(p);
    if (!Player_EnforceStageBounds(p)) {
        Player_GroundSpeedToVelocity(p);
        Player_MoveByVelocity(p);
        Player_CollideGroundWalls(p);
        Player_KeepGroundedOrFall(p);
        Player_SlipOnSteepSlope(p);
    }
}

void PlayerTag_EnterAmyHammerLaunchGround(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;

    p->moveState |= (MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED);
    p->identityBits.animState = PAS_ROLL;
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;
    p->idleLookTimer = 0xA;
    p->qSpeedGround = 0;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    p->stateFn = PlayerTag_StateAmyHammerLaunchHold;
    PlayerTag_StateAmyHammerLaunchHold(p);
}

void PlayerTag_StateAmyPartnerHammerGround(PlayerActor *p)
{
    if (!Player_EnforceStageBounds(p)) {
        Player_CollideGroundWalls(p);
        Player_SlipOnSteepSlope(p);
        if (--p->idleLookTimer == 0) {
            p->moveState &= ~MOVE_FLAG_NO_PLAYER_BUMP;
            p->stateFn = Player_EnterIdle;
        }
    }
}

void PlayerTag_StateAmyPartnerHammerAir(PlayerActor *p)
{
    s16 *unusedCounterPtr;
    s16 unusedCounter;

    if (!Player_EnforceStageBounds(p)) {
        Player_LandOnObjectIfStanding(p);
        if (--p->idleLookTimer == 0) {
            p->moveState |= MOVE_FLAG_NO_PLAYER_BUMP;
            p->stateFn = Player_EnterFall;
        }
    }
}

void PlayerGimmick_EnterSpringPlatformLaunch(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    u32 prevMoveState;

    PlayerGimmick_ApplySpringVelocity(p);
    prevMoveState = p->moveState;
    if (prevMoveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
        p->moveState = (prevMoveState & ((u32)~(MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_SPINNING))) | MOVE_FLAG_TAG_ACTION_CHARGED;
        p->identityBits.animState = PAS_TAG_ACTION_JUMP;
        Player_ResizeToStandingHitbox(p);
        bodySprite = p->bodyDraw;
        bodySprite->s.frameFlags &= ~0x4000;
        p->stateFn = PlayerState_TagChargedAirborne;
        PlayerState_TagChargedAirborne(p);
        return;
    }
    p->identityBits.animState = PAS_JUMP;
    p->stateFn = PlayerState_LaunchUpAirborne;
    PlayerState_LaunchUpAirborne(p);
}

void PlayerGimmick_EnterSpringLaunch(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    u32 unusedMoveState;

    PlayerGimmick_ApplySpringVelocity(p);
    if (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
        p->moveState = (p->moveState & ((u32)~(MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_SPINNING))) | MOVE_FLAG_TAG_ACTION_CHARGED;
        p->identityBits.animState = PAS_TAG_ACTION_JUMP;
        Player_ResizeToStandingHitbox(p);
        bodySprite = p->bodyDraw;
        bodySprite->s.frameFlags &= ~0x4000;
        p->stateFn = PlayerState_TagChargedAirborne;
        PlayerState_TagChargedAirborne(p);
        return;
    }
    p->identityBits.animState = PAS_JUMP;
    p->stateFn = PlayerState_LaunchUpAirborne;
    PlayerState_LaunchUpAirborne(p);
}

void PlayerGimmick_EnterSpringLaunchBoosted(PlayerActor *p)
{
    PlayerGimmick_ApplySpringVelocity(p);
    p->qSpeedAirX += p->qSpeedAirX >> 1;
    p->qSpeedAirY += p->qSpeedAirY >> 1;
    p->identityBits.animState = PAS_JUMP;
    p->stateFn = PlayerState_LaunchUpAirborne;
    PlayerState_LaunchUpAirborne(p);
}

void PlayerGimmick_StateBouncyBarHold(PlayerActor *p) { }

void PlayerGimmick_StateActRingWarp(PlayerActor *p)
{
    if (--p->idleLookTimer <= 0) {
        if (p->identityBits.inputSource == 1) {
            RingWarp_Create(gStageData.nextMapIndex);
        }
        p->stateFn = PlayerState_AwaitStageExit;
    }
}

void PlayerGimmick_StateFactoryRingWarp(PlayerActor *p)
{
    if (--p->idleLookTimer <= 0) {
        RingWarp_CreateFactory();
        p->stateFn = PlayerState_AwaitStageExit;
    }
}

void PlayerGimmick_StateBonusUfoWarp(PlayerActor *p)
{
    p->identityBits.hideLimbsOnce = 1;
    if (--p->idleLookTimer == 0) {
        RingWarp_Create((s16)p->gimmickArg);
        p->stateFn = PlayerState_AwaitStageExit;
    }
}

void PlayerState_AwaitStageExit(PlayerActor *p) { p->identityBits.hideLimbsOnce = 1; }

void PlayerState_HeldByObject(PlayerActor *p) { }

void PlayerGimmick_StateWaterfallAirborne(PlayerActor *p)
{
    PlayerTag_AbortCharge(p);
    Player_ApplyAirSteering(p);
    if (!Player_EnforceStageBounds(p)) {
        Player_ApplyGravity(p);
        Player_MoveByVelocity(p);
        Player_LevelAirRotation(p);
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);
    }
}

void Player_EnterScriptedRunRight(PlayerActor *p)
{
    p->identityBits.animState = PAS_RUN;
    p->qWorldY = Q(177);
    PlayerTag_AbortCharge(p);
    p->moveState &= ~MOVE_FLAG_TAG_PAIRED;
    p->moveState &= ~MOVE_FLAG_IN_AIR;
    p->stateFn = PlayerState_ScriptedRunRight;
    PlayerState_ScriptedRunRight(p);
}

void PlayerState_ScriptedRunRight(PlayerActor *p)
{
    p->qSpeedGround = Q(3);
    Player_GroundSpeedToVelocity(p);
    Player_MoveByVelocity(p);
    Player_KeepGroundedOrFall(p);
    Player_SlipOnSteepSlope(p);

    if (I(p->qWorldX) > Q(6.421875)) {
        p->identityBits.animState = PAS_LOOK_UP;
        p->qSpeedGround = 0;
        p->stateFn = PlayerState_ScriptedWalkDone;
    }
}

void PlayerState_BreatheAirBubble(PlayerActor *p)
{
    if (!Player_EnforceStageBounds(p)) {
        Player_GroundSpeedToVelocity(p);
        Player_MoveByVelocity(p);
        Player_KeepGroundedOrFall(p);
        Player_SlipOnSteepSlope(p);
        if (p->bodyDraw->s.frameFlags & 0x4000) {
            p->stateFn = Player_EnterIdle;
        }
    }
}

void Player_EnterUncontrolledFall(PlayerActor *p)
{
    PlayerSfx_StopIfOnWater(p, SFX_PLAYER_LOOP_STOP);

    p->moveState &= ~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_RESERVED_BIT21
                      | MOVE_FLAG_NO_WALL_COLLISION | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_GRINDING | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_AIR_TURN_LOCKED
                      | MOVE_FLAG_ON_WATER_SURFACE | MOVE_FLAG_RESERVED_BIT10 | MOVE_FLAG_PUSHING | MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING);
    p->identityBits.reserved2BBit5 = 0;
    p->identityBits.airActionPhase = 0;
    p->reserved99 = 0;
    p->reserved9A = 0;
    p->qLookShiftY = 0;
    p->moveState |= MOVE_FLAG_IN_AIR;
    PlayerBoost_Cancel(p);
    p->stateFn = PlayerState_UncontrolledFall;
    PlayerState_UncontrolledFall(p);
}

void PlayerState_UncontrolledFall(PlayerActor *p)
{
    if (!Player_EnforceStageBounds(p)) {
        Player_ApplyGravity(p);
        Player_MoveByVelocity(p);
        Player_LevelAirRotation(p);
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);
    }
}

void PlayerGimmick_EnterOmochaoPickUp(PlayerActor *p)
{
    PlayerTag_AbortCharge(p);
    p->identityBits.animState = PAS_SHARED_OMOCHAO_PICK_PICK_UP;
    p->stateFn = PlayerGimmick_StateOmochaoHold;
    PlayerGimmick_StateOmochaoHold(p);
}

void PlayerGimmick_EnterOmochaoSitDown(PlayerActor *p)
{
    p->identityBits.animState = PAS_SHARED_OMOCHAO_PICK_SQUAT;
    p->stateFn = PlayerGimmick_StateOmochaoHold;
    PlayerGimmick_StateOmochaoHold(p);
}

void PlayerGimmick_StateOmochaoHold(PlayerActor *p) { }

void PlayerMp_StartTeleport(PlayerActor *p)
{
    p->hurtGraceFrames = DURATION_FRAMES(0, 1);
    PlayerTag_AbortCharge(p);
    p->idleLookTimer = 0;
    p->stateFn = PlayerMp_StateTeleportAwaitSync;
    PlayerMp_StateTeleportAwaitSync(p);
}

void PlayerMp_StateTeleportCountdown(PlayerActor *p)
{
    if (((p->idleLookTimer & 7) == 0) && (p->identityBits.inputSource == 1)) {
        MpSync_QueueTeleportGoEvent();
    }

    if (++p->idleLookTimer > 0x1F) {
        p->qLookShiftY = 0;
        PlayerMp_TeleportToDestination(p);
    }
}

void PlayerState_SpinJumpRise(PlayerActor *p)
{
    s16 qSpeed = -Q(3);
    if (p->moveState & MOVE_FLAG_UNDERWATER) {
        qSpeed = -Q(1.5);
    }

    if (!Player_TryAirAction(p) && (PlayerTag_HandleChargeInput(p) == 0)) {
        if ((p->qSpeedAirY < qSpeed) && !(p->heldKeys & gStageData.padLayout.keyJump)) {
            p->qSpeedAirY = qSpeed;
            p->stateFn = PlayerState_SpinJumpAirborne;
        } else if (p->qSpeedAirY > 0) {
            p->stateFn = PlayerState_SpinJumpAirborne;
        }
        PlayerAnim_UpdateJumpPhase(p);
        Player_UpdateAirMotion(p);
    }
}

void PlayerState_SpinJumpAirborne(PlayerActor *p)
{
    if ((Player_TryAirAction(p) == 0) && !PlayerTag_HandleChargeInput(p)) {
        PlayerAnim_UpdateJumpPhase(p);
        Player_UpdateAirMotion(p);
    }
}

void PlayerState_UncurledJumpAirborne(PlayerActor *p)
{
    PlayerDrawBlock *unusedBodySprite;

    if (!Player_TryAirAction(p) && !PlayerTag_HandleChargeInput(p)) {
        if ((p->identityBits.animPattern == 0) && (p->qSpeedAirY >= 0)) {
            p->identityBits.animPattern = 1;
        } else if (p->identityBits.animPattern == 1) {
            if (0x4000 & p->bodyDraw->s.frameFlags) {
                p->bodyDraw->s.frameFlags &= ~0x4000;
                p->identityBits.animPattern = 2;
            }
        }
        Player_UpdateAirMotion(p);
    }
}

void PlayerState_TagChargedJumpAirborne(PlayerActor *p)
{
    if (!Player_TryAirAction(p) && PlayerTag_HandleChargeInput(p)) {
        PlayerAnim_UpdateJumpPhase(p);
        Player_ApplyAirSteering(p);
        if (!Player_EnforceStageBounds(p)) {
            Player_ApplyGravity(p);
            Player_MoveByVelocity(p);
            Player_LevelAirRotation(p);
            Player_AirCollideTerrain(p);
            Player_LandOnObjectIfStanding(p);
        }
    }
}

void Player_UpdateAirMotion(PlayerActor *p)
{
    Player_ApplyAirSteering(p);

    if (!Player_EnforceStageBounds(p)) {
        Player_ApplyGravity(p);
        Player_MoveByVelocity(p);
        Player_LevelAirRotation(p);
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);
    }
}

void PlayerTag_ReleaseWithTailsOnGround(PlayerActor *p)
{
    PlayerActor *partner;
    u32 unusedValue;

    partner = PLAYER_FROM_SLOT_B(PLAYER_SLOT_B);
    PlayerSfx_Stop(p, SFX_TAILS_FLYING);
    partner->identityBits.animState = PAS_TAILS_LAUNCH_PARTNER;
    if (p->moveState & MOVE_FLAG_FACING_LEFT) {
        partner->moveState = partner->moveState | MOVE_FLAG_FACING_LEFT;
    } else {
        partner->moveState = partner->moveState & ~MOVE_FLAG_FACING_LEFT;
    }

    PlayerTag_StartTailsPiggybackLift(partner);
    PlayerTag_StartTailsPiggybackLaunch(p);
    partner->qWorldX = p->qWorldX;
    partner->qWorldY = p->qWorldY;
}

void PlayerTag_ReleaseWithKnucklesOnGround(PlayerActor *p)
{
    PlayerActor *partner;
    u32 partnerMoveState;
    u32 taggedMoveState;
    u32 unusedValue;

    partner = PLAYER_FROM_SLOT_B(PLAYER_SLOT_B);
    partnerMoveState = partner->moveState;
    taggedMoveState = partnerMoveState | (MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED);
    partner->moveState = taggedMoveState;
    if (p->moveState & MOVE_FLAG_FACING_LEFT) {
        partner->moveState |= MOVE_FLAG_FACING_LEFT;
    } else {
        partner->moveState &= ~MOVE_FLAG_FACING_LEFT;
    }

    PlayerTag_StartKnucklesSpinCharge(partner);
    PlayerTag_StartKnucklesThrow(p);
}

void PlayerTag_ReleaseWithAmy(PlayerActor *p)
{
    PlayerActor *partner;

    partner = PLAYER_FROM_SLOT_B(PLAYER_SLOT_B);
    if (p->moveState & MOVE_FLAG_IN_AIR) {
        partner->identityBits.animState = PAS_AMY_TAG_HAMMER_SWING_AIR;
        p->rotation = 0;
        partner->rotation = 0;
        PlayerTag_StartAmyHammerLaunchAir(p);
        PlayerTag_StartAmyHammerSwingAir(partner);
    } else {
        partner->identityBits.animState = PAS_AMY_TAG_HAMMER_SWING;
        PlayerTag_EnterAmyHammerLaunchGround(p);
        PlayerTag_StartAmyHammerSwing(partner);
    }
}

void Player_EnterAirTrickUpSonicAmy(PlayerActor *p) { p->stateFn = Player_StartUpTrickSonicAmy; }

void Player_EnterAirTrickUpCreamTails(PlayerActor *p) { p->stateFn = Player_StartTrickUpCreamTails; }

void Player_EnterAirTrickDownSonic(PlayerActor *p) { p->stateFn = PlayerSonic_EnterBoundAttack; }

void Player_EnterAirTrickDownCreamTails(PlayerActor *p) { p->stateFn = Player_StartTrickDownCreamTails; }

void Player_EnterAirTrickDownAmy(PlayerActor *p) { p->stateFn = PlayerAmy_StartHammerDrop; }

void Player_EnterAirTrickForwardSonicAmy(PlayerActor *p) { p->stateFn = Player_StartTrickSideSonicAmy; }

void Player_EnterAirTrickForwardCreamTails(PlayerActor *p) { p->stateFn = Player_StartForwardTrickCreamTails; }

void Player_LandOnFloorOrCeiling(PlayerActor *p)
{
    if (p->qSpeedAirY >= 0) {
        Player_TryLandOnFloor(p);
        Player_TryLandOnCeiling(p);
        return;
    }
    Player_TryLandOnCeiling(p);
    Player_TryLandOnFloor(p);
}

void Player_TryLandOnFloor(PlayerActor *p)
{
    u8 hitAngle[4];
    u32 farDist;
    s32 floorDist;

    floorDist = Player_ProbeFloorOrCeiling(1U, p, hitAngle, &farDist);
    if (floorDist <= 0) {
        p->moveState &= ~(MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAG_IN_AIR);
        p->qWorldY += floorDist << 8;
        p->rotation = hitAngle[0];
        p->qSpeedAirY = 0;
        p->qSpeedGround = (s16)(u16)p->qSpeedAirX;
    }
}

void Player_TryLandOnCeiling(PlayerActor *p)
{
    u8 hitAngle[4];
    u32 farDist;
    s32 ceilingDist;

    ceilingDist = Player_ProbeFloorOrCeiling(0U, p, hitAngle, &farDist);
    if (ceilingDist <= 0) {
        p->moveState &= ~(MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAG_IN_AIR);
        p->qWorldY += ceilingDist << 8;
        p->rotation = hitAngle[0];
        p->qSpeedAirY = 0;
        p->qSpeedGround = (s16)(u16)p->qSpeedAirX;
    }
}

void PlayerGimmick_MazeStepTowardNode(PlayerActor *p)
{
    s32 qTargetX;
    s32 qTargetY;

    qTargetX = p->qAnchorX;
    qTargetY = p->qAnchorY;

    PlayerTag_AbortCharge(p);
    if (p->qWorldX > qTargetX) {
        p->qWorldX -= Q(2);
    }
    if (p->qWorldX < qTargetX) {
        p->qWorldX += Q(2);
    }
    if (p->qWorldY > qTargetY) {
        p->qWorldY -= Q(2);
    }
    if (p->qWorldY < qTargetY) {
        p->qWorldY += Q(2);
    }
    p->idleLookTimer--;
}

void PlayerGimmick_StartForcedSlide(PlayerActor *p)
{
    PlayerDrawBlock *bodyInfo;

    Player_ResizeToCurledHitbox(p);
    p->moveState &= ~(MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_ON_ENTITY);
    p->moveState |= MOVE_FLAG_SPINNING;
    PlayerTag_AbortCharge(p);
    p->identityBits.animState = PAS_ICE_SKATE;
    bodyInfo = p->bodyDraw;
    bodyInfo->s.frameFlags &= ~0x4000;
    p->identityBits.grindRailId = 0;
    PlayerSfx_Start(p, SFX_PANDA_CART);
    p->stateFn = PlayerGimmick_StateIceSlide;
    PlayerGimmick_StateIceSlide(p);
}

void PlayerState_ScriptedWalkDone(PlayerActor *p) { }

void PlayerSuperSonic_StateSpawn(PlayerActor *p)
{
    s16 *unusedPtr;
    PlayerExtraBossState *sonicData;

    sonicData = p->moveScratch.bossData;
    Player_ClearTransientState(p);
    gStageData.ringCount = 50;
    p->identityBits.animState = PAS_SUPER_SONIC_MOVE_0;
    p->identityBits.character = CHARACTER_SONIC;
    p->starPowerFrames = 0;
    p->hurtGraceFrames = 0;
    sonicData->superSonic.bufferedTrick = 0;
    sonicData->superSonic.outOfLives = 0;
    sonicData->superSonic.boostEngageDelay = 0;
    p->qWorldX = Q(gCameraState.x);
    p->qWorldY = Q(gCameraState.y + 104);
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    p->moveScratch2.scratchBytes[0] = 0;
    PlayerState_AssignHandler(p, PlayerSuperSonic_StateWaitForStart);
    PlayerSuperSonic_StateWaitForStart(p);
}

void PlayerSuperSonic_EnterFlying(PlayerActor *p)
{
    PlayerExtraBossState *sonicData;
    u8 *unusedPtr;
    u16 keyInput;

    sonicData = p->moveScratch.bossData;
    Player_ClearTransientState(p);
    p->identityBits.animState = PAS_SUPER_SONIC_MOVE_0;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    p->rotation = 0;
    p->ringCollectBlocked = 0;
    if ((ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) && (gStageData.playerIndex != 0)) {
        PlayerState_AssignHandler(p, PlayerSuperSonic_StateFlyingRemote);
        PlayerExtraBoss_FollowCameraWrap(p);
        PlayerExtraBoss_MoveWithScroll(p);
        PlayerExtraBoss_ClampToScreen(p);

        PlayerBoost_TickEngageDelay(p);

        if (p->identityBits.animPattern == 0) {
            p->identityBits.animState = PAS_SUPER_SONIC_MOVE_3;
        } else {
            p->identityBits.animState = PAS_RESET;
        }
    } else {
        keyInput = p->heldKeys & gStageData.padLayout.keyTrick;
        if (keyInput != 0) {
            keyInput = A_BUTTON;
        }
        sonicData->superSonic.bufferedTrick = keyInput;
        PlayerState_AssignHandler(p, PlayerSuperSonic_StateFlying);
        PlayerSuperSonic_StateFlying(p);
    }
}

const PlayerAnimStateId kPlayerSuperSonicDashAnims[8] = {
    PAS_SUPER_SONIC_DASH_RIGHT, PAS_SUPER_SONIC_DASH_DOWN_RIGHT,  PAS_SUPER_SONIC_DASH_DOWN, PAS_SUPER_SONIC_DASH_DOWN_LEFT,
    PAS_SUPER_SONIC_DASH_LEFT, PAS_SUPER_SONIC_DASH_UP_LEFT, PAS_SUPER_SONIC_DASH_UP, PAS_SUPER_SONIC_DASH_UP_RIGHT,
};

const PlayerAnimStateId kPlayerSuperSonicDashEndAnims[8] = {
    PAS_SUPER_SONIC_DASH_END_RIGHT, PAS_SUPER_SONIC_DASH_END_DOWN_RIGHT, PAS_SUPER_SONIC_DASH_END_DOWN, PAS_SUPER_SONIC_DASH_END_DOWN_LEFT,
    PAS_SUPER_SONIC_DASH_END_LEFT, PAS_SUPER_SONIC_DASH_END_UP_LEFT, PAS_SUPER_SONIC_DASH_END_UP, PAS_SUPER_SONIC_DASH_END_UP_RIGHT,
};

// NOTE(Jace):
// It seems like the diagonal values are LOWER than they should be to me.
// From the axis-aligned values we can infer dash accelerations should be 8.00.
// That means, in the diagonal it should be ~5.65685 per axis (or: sin(+/- 45 deg|135 deg) * 8.0)
//
// sin(45 deg) * 8  = ~5.65685
// 0.65685 * 256 = ~168.155 (so the fraction should be 168 (0xA8))
//
// But the fraction they chose is 153 (0x99).
// 153 / 256 = ~0.59765625
// 168 / 256 =  0.65625
//
// A delta of ~9%!
//
// I might be missing something here,
// but it seems like they made diagonal movement lower than it should have been.
// Whether or not it was an error or on purpose, I don't know.

#if !PATCH_SUPER_SONIC_DASH_DIAGONAL
#define SUPER_DASH_SPEED_STRAIGHT Q(8.0)
#define SUPER_DASH_SPEED_SLANTED Q(5.59765625)
#else
#define SUPER_DASH_SPEED_STRAIGHT Q(8.0)
#define SUPER_DASH_SPEED_SLANTED Q(5.65685424)
#endif

const s16 kPlayerSuperDashVectors[8][2] = {
    { +SUPER_DASH_SPEED_STRAIGHT, +0 }, //
    { +SUPER_DASH_SPEED_SLANTED, +SUPER_DASH_SPEED_SLANTED }, //
    { +0, +SUPER_DASH_SPEED_STRAIGHT }, //
    { -SUPER_DASH_SPEED_SLANTED, +SUPER_DASH_SPEED_SLANTED }, //
    { -SUPER_DASH_SPEED_STRAIGHT, +0 }, //
    { -SUPER_DASH_SPEED_SLANTED, -SUPER_DASH_SPEED_SLANTED }, //
    { +0, -SUPER_DASH_SPEED_STRAIGHT }, //
    { +SUPER_DASH_SPEED_SLANTED, -SUPER_DASH_SPEED_SLANTED }, //
};

void PlayerSuperSonic_StartDash(PlayerActor *p)
{
    PlayerExtraBossState *sonicData = p->moveScratch.bossData;

    p->identityBits.animState = kPlayerSuperSonicDashAnims[sonicData->superSonic.dashDir];
    p->qSpeedAirX = kPlayerSuperDashVectors[sonicData->superSonic.dashDir][0];
    p->qSpeedAirY = kPlayerSuperDashVectors[sonicData->superSonic.dashDir][1];
    sonicData->superSonic.dashFrame = 0;
    p->moveScratch2.scratchBytes[0] |= 1;
    PlayerBoost_Cancel(p);
    m4aSongNumStart(SFX_AIR_DASH);
    PlayerState_AssignHandler(p, PlayerSuperSonic_StateDash);
    PlayerSuperSonic_StateDash(p);
}

void PlayerSuperSonic_StateDash(PlayerActor *p)
{
    PlayerExtraBossState *sonicData;
    s16 qSpeedX;
    s16 unusedHalf;
    s32 unusedSpeedX;
    s32 unusedValue;
    u8 *unusedFlagsPtr;
    u8 unusedByte;

    sonicData = p->moveScratch.bossData;
    PlayerExtraBoss_FollowCameraWrapFast(p);
    PlayerExtraBoss_MoveWithFastScroll(p);
    PlayerExtraBoss_ClampToScreen(p);
    unusedSpeedX = p->qSpeedAirX;
    qSpeedX = p->qSpeedAirX;
    if (qSpeedX != 0) {
        if ((s32)qSpeedX < 0) {
            p->qSpeedAirX += 0x64;
            if (p->qSpeedAirX >= 0) {
                p->qSpeedAirX = 0;
            }
        } else {
            p->qSpeedAirX -= 0x64;
            if (p->qSpeedAirX <= 0) {
                p->qSpeedAirX = 0;
            }
        }
    }

    if (p->qSpeedAirY != 0) {
        if (p->qSpeedAirY < 0) {
            p->qSpeedAirY += 0x64;
            if (p->qSpeedAirY >= 0) {
                p->qSpeedAirY = 0;
            }
        } else {
            p->qSpeedAirY -= 0x64;
            if (p->qSpeedAirY <= 0) {
                p->qSpeedAirY = 0;
            }
        }
    }

    sonicData->superSonic.dashFrame += 1;
    switch (sonicData->superSonic.dashFrame) {
        case 8:
            p->identityBits.animState = kPlayerSuperSonicDashEndAnims[sonicData->superSonic.dashDir];
            return;
        case 20:
            sonicData->superSonic.dashFrame = 0;
            sonicData->superSonic.boostEngageDelay = 8;
            p->moveScratch2.scratchBytes[0] &= 0xFE;
            PlayerState_AssignHandler(p, PlayerSuperSonic_EnterFlying);
            return;
    }
}

void PlayerSuperSonic_StateTagCharge(PlayerActor *p)
{
    PlayerExtraBossState *unusedData;
    PlayerExtraBossState *sonicData;
    s16 unusedHalf;
    s16 unusedHalf2;
    s32 releaseNow;
    u16 unusedHalf3;
    u16 unusedHalf4;

    releaseNow = 0;
    sonicData = p->moveScratch.bossData;
    PlayerExtraBoss_FollowCameraWrap(p);
    PlayerExtraBoss_ApplyChargeFlightInput(p);
    PlayerExtraBoss_MoveWithScroll(p);
    PlayerExtraBoss_ClampToScreen(p);

    PlayerBoost_TickEngageDelay(p);

    if (p->heldKeys & gStageData.padLayout.keyTrick) {
        if (++sonicData->superSonic.chargeFrames > 480) {
            sonicData->superSonic.chargeFrames--;
        }
        goto block_13;
    } else {
        if (sonicData->superSonic.chargeFrames < 120) {
            sonicData->superSonic.tagPowerFrames = 0;
            PlayerState_AssignHandler(p, PlayerSuperSonic_EnterFlying);
        } else {
            if (sonicData->superSonic.chargeFrames <= 0xEF) {
                sonicData->superSonic.tagPowerFrames = 60;
                goto block_14;
            } else if (sonicData->superSonic.chargeFrames < 0x168) {
                sonicData->superSonic.tagPowerFrames = 0x78;
                goto block_14;
            } else {
                sonicData->superSonic.tagPowerFrames = 0xF0;
                releaseNow = 1;
            }
        }
    }
block_13:
    if (releaseNow != 0) {
    block_14:
        PlayerState_AssignHandler(p, PlayerSuperSonic_StartTagRelease);
    }
}

void PlayerSuperSonic_StateTagRelease(PlayerActor *p)
{
    PlayerExtraBossState *unusedData;
    PlayerExtraBossState *sonicData;
    u8 unusedByte;

    sonicData = p->moveScratch.bossData;
    PlayerExtraBoss_FollowCameraWrap(p);
    if (p->qSpeedAirX != 0) {
        p->qSpeedAirX = (u16)p->qSpeedAirX + 0x20;
    }
    PlayerExtraBoss_MoveWithScroll(p);
    PlayerExtraBoss_ClampToScreen(p);

    PlayerBoost_TickEngageDelay(p);

    if (--sonicData->superSonic.tagRecoilFrames == 0) {
        PlayerState_AssignHandler(p, PlayerSuperSonic_EnterFlying);
    }
}

void PlayerSuperSonic_StateHurt(PlayerActor *p)
{
    PlayerExtraBossState *sonicData;
    u8 *rotationPtr;
    u8 *bossFlags;

    rotationPtr = &p->rotation;
    *rotationPtr -= 0x10;
    PlayerExtraBoss_FollowCameraWrap(p);
    PlayerExtraBoss_MoveWithScroll(p);
    PlayerExtraBoss_ClampToScreen(p);
    sonicData = p->moveScratch.bossData;
    if ((s16)sonicData->superSonic.boostEngageDelay != 0) {
        sonicData->superSonic.boostEngageDelay -= 1;
    } else {
        PlayerBoost_Activate(p);
    }
    if ((s32)p->hurtGraceFrames <= 0x3C) {
        bossFlags = &p->moveScratch2.scratchBytes[0];
        *bossFlags &= 0xFD;
        PlayerState_AssignHandler(p, PlayerSuperSonic_EnterFlying);
    }
}

void PlayerSuperSonic_StateParalysed(PlayerActor *p)
{
    PlayerExtraBossState *unusedData;
    PlayerExtraBossState *sonicData;
    s32 timerDrain;
    u16 unusedHalf;
    u8 *unusedFlagsPtr;

    sonicData = p->moveScratch.bossData;
    PlayerExtraBoss_FollowCameraWrapFast(p);
    PlayerExtraBoss_MoveWithFastScroll(p);
    PlayerExtraBoss_ClampToScreen(p);

    PlayerBoost_TickEngageDelay(p);

    if (sonicData->superSonic.paralysisTimer == 0) {
        p->moveScratch2.scratchBytes[0] &= 0xF7;
        PlayerState_AssignHandler(p, PlayerSuperSonic_EnterFlying);
        return;
    }
    timerDrain = 1;
    if ((DPAD_ANY | gStageData.padLayout.keyJump | gStageData.padLayout.attack) & p->newKeys) {
        timerDrain = 5;
    }

    sonicData->superSonic.paralysisTimer -= timerDrain;
    if (sonicData->superSonic.paralysisTimer <= 0) {
        sonicData->superSonic.paralysisTimer = 0U;
    }
}

void PlayerSuperSonic_StartDashRebound(PlayerActor *p)
{
    PlayerExtraBossState *sonicData = p->moveScratch.bossData;

    if (p->qSpeedAirX != 0) {
        s32 qSpeedAirY = -kPlayerSuperDashVectors[sonicData->superSonic.dashDir][0];
        p->qSpeedAirX = qSpeedAirY;
    }
    if (p->qSpeedAirY != 0) {
        s32 qSpeedAirY = kPlayerSuperDashVectors[sonicData->superSonic.dashDir][1];
        p->qSpeedAirY = -qSpeedAirY;
    }

    p->moveScratch2.scratchBytes[0] &= ~1;
    PlayerState_AssignHandler(p, PlayerSuperSonic_StateDashRebound);
    PlayerSuperSonic_StateDashRebound(p);
}

void PlayerSuperSonic_StateDashRebound(PlayerActor *p)
{
    PlayerExtraBossState *sonicData = p->moveScratch.bossData;

    PlayerExtraBoss_FollowCameraWrap(p);

    if (p->qSpeedAirX != 0) {
        if (p->qSpeedAirX < 0) {
            p->qSpeedAirX += 0x64;
            if (p->qSpeedAirX >= 0) {
                p->qSpeedAirX = 0;
            }
        } else {
            p->qSpeedAirX -= 0x64;
            if (p->qSpeedAirX <= 0) {
                p->qSpeedAirX = 0;
            }
        }
    }

    if (p->qSpeedAirY != 0) {
        if (p->qSpeedAirY < 0) {
            p->qSpeedAirY += 0x64;
            if (p->qSpeedAirY >= 0) {
                p->qSpeedAirY = 0;
            }
        } else {
            p->qSpeedAirY -= 0x64;
            if (p->qSpeedAirY <= 0) {
                p->qSpeedAirY = 0;
            }
        }
    }

    if (p->qSpeedAirX == 0 && p->qSpeedAirY == 0) {
        sonicData->superSonic.boostEngageDelay = 8;
        PlayerState_AssignHandler(p, PlayerSuperSonic_EnterFlying);
    }

    PlayerExtraBoss_MoveWithScroll(p);
    PlayerExtraBoss_ClampToScreen(p);
}

void PlayerEggman_StateSpawn(PlayerActor *p)
{
    PlayerExtraBossState *eggmanData;
    s16 *unusedPtr;

    eggmanData = p->moveScratch.bossData;
    Player_ClearTransientState(p);
    p->identityBits.animState = PAS_NEO_EGGMOBILE_A;
    p->identityBits.character = CHARACTER_TAILS;
    p->starPowerFrames = 0;
    p->hurtGraceFrames = 0;
    p->qWorldX = Q(gCameraState.x);
    p->qWorldY = Q(gCameraState.y + 104);
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    eggmanData->superSonic.chargeFrames = 0;
    p->moveScratch2.scratchBytes[0] = 0;
    PlayerState_AssignHandler(p, PlayerEggman_StateWaitForStart);
    PlayerEggman_StateWaitForStart(p);
}

void PlayerEggman_StateTagCharge(PlayerActor *p)
{
    PlayerExtraBossState *sonicData;
    s32 heldButtons;
    u32 isHolding;
    u8 chargeLevel;

    chargeLevel = 0;
    isHolding = 0;
    sonicData = gPlayers->moveScratch.bossData;
    PlayerExtraBoss_FollowCameraWrap(p);
    PlayerExtraBoss_ApplyChargeFlightInput(p);
    PlayerExtraBoss_MoveWithScroll(p);
    PlayerExtraBoss_ClampToScreen(p);
    if ((ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) && (gStageData.playerIndex != 0)) {
        heldButtons = (gStageData.padLayout.keyJump | gStageData.padLayout.attack | gStageData.padLayout.keyTrick) & p->heldKeys;
        isHolding = (u32)((0 - heldButtons) | heldButtons) >> 0x1F;
    } else if ((gStageData.padLayout.keyJump | gStageData.padLayout.attack) & p->heldKeys) {
        isHolding = 1;
    }
    if (isHolding != 0) {
        if (++sonicData->superSonic.chargeFrames > 0x01E0) {
            sonicData->superSonic.chargeFrames--;
        }
    } else if (sonicData->superSonic.chargeFrames < 0x78) {
        sonicData->superSonic.tagPowerFrames = (s16)isHolding;
        PlayerState_AssignHandler(p, PlayerEggman_EnterFlying);
    } else if (sonicData->superSonic.chargeFrames < 0xF0) {
        sonicData->superSonic.tagPowerFrames = 0x3C;
        chargeLevel = 2;
    } else if (sonicData->superSonic.chargeFrames < 0x168) {
        sonicData->superSonic.tagPowerFrames = 0x78;
        chargeLevel = 3;
    } else {
        sonicData->superSonic.tagPowerFrames = 0xF0;
        chargeLevel = 4;
    }
    if (chargeLevel != 0) {
        p->rotation = chargeLevel;
        PlayerState_AssignHandler(p, PlayerEggman_StartRam);
    }
    PlayerEggman_UpdateSprite(p);
}

void PlayerEggman_StateTagChargeRemote(PlayerActor *p)
{
    s16 chargePowers[4] = { 60, 120, 240, 0 };
    PlayerExtraBossState *sonicData = gPlayers->moveScratch.bossData;
    PlayerExtraBossState *eggmanData = p->moveScratch.bossData;

    PlayerExtraBoss_FollowCameraWrap(p);
    PlayerExtraBoss_MoveWithScroll(p);
    PlayerExtraBoss_ClampToScreen(p);

    switch (p->rotation) {
        case 2:
        case 3:
        case 4:
            sonicData->superSonic.tagPowerFrames = chargePowers[p->rotation - 2];
            eggmanData->eggmobile.isAttacking = 1;
            m4aSongNumStart(SFX_EGGMAN_RAM);
            PlayerState_AssignHandler(p, PlayerEggman_StateRamRemote);
            break;
        case 0:
            PlayerState_AssignHandler(p, PlayerEggman_StateFlyingRemote);
            break;
        case 1:
            if (++sonicData->superSonic.chargeFrames > 0x01E0) {
                sonicData->superSonic.chargeFrames--;
            }
            break;
    }
    PlayerEggman_UpdateSprite(p);
}

void PlayerEggman_StartParalysis(PlayerActor *p)
{
    PlayerExtraBossState *eggmanData;
    u8 *unusedFlagsPtr;

    eggmanData = p->moveScratch.bossData;
    p->identityBits.animState = PAS_NEO_EGGMOBILE_H;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    if (eggmanData->eggmobile.paralysisTimer == 0) {
        eggmanData->eggmobile.paralysisTimer = 240;
        eggmanData->eggmobile.mashStep = 0;
        m4aSongNumStart(SFX_PLAYER_PARALYZED);
    }

    p->moveScratch2.scratchBytes[0] |= 8;
    PlayerState_AssignHandler(p, PlayerEggman_StateParalysed);
    PlayerEggman_StateParalysed(p);
}

void PlayerEggman_StateParalysed(PlayerActor *p)
{
    PlayerExtraBossState *eggmanData;
    s16 unusedHalf;
    u16 unusedHalf2;
    s16 timerDrain;
    u8 *bossFlags;

    eggmanData = p->moveScratch.bossData;
    PlayerExtraBoss_FollowCameraWrapFast(p);
    PlayerExtraBoss_MoveWithFastScroll(p);
    PlayerExtraBoss_ClampToScreen(p);
    if (eggmanData->superSonic.chargeFrames == 0) {
        bossFlags = &p->moveScratch2.scratchBytes[0];
        *bossFlags &= 0xF7;
        PlayerState_AssignHandler(p, PlayerEggman_EnterFlying);
    } else {
        timerDrain = 1;
        if (DPAD_LEFT & p->heldKeys) {
            if (eggmanData->eggmobile.mashStep == 0) {
                eggmanData->eggmobile.mashStep += 1;
            }
        } else if ((DPAD_RIGHT & p->heldKeys) && (eggmanData->eggmobile.mashStep == 1)) {
            eggmanData->eggmobile.mashStep += 1;
        }
        if (eggmanData->eggmobile.mashStep == 2) {
            timerDrain += 2;
            eggmanData->eggmobile.mashStep = 0;
        }

        eggmanData->eggmobile.paralysisTimer -= timerDrain;
        if (eggmanData->eggmobile.paralysisTimer <= 0) {
            eggmanData->eggmobile.paralysisTimer = 0;
        }
    }
    PlayerEggman_UpdateSprite(p);
}

void PlayerExtraBoss_ClampToScreen(PlayerActor *p)
{
    s16 screenX;
    s16 screenY;
    s16 unusedHalf;
    s32 qWrappedX;
    s32 qPosX;
    s32 clampedX;
    s16 relX;

    if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
        if ((gStageData.playerIndex == 0) && (p->identityBits.character != CHARACTER_SONIC)) {
            p->qWorldX += 0x1000;
            return;
        }
        if ((gStageData.playerIndex != 1) || (p->identityBits.character != CHARACTER_SONIC)) {
            goto block_6;
        }
    } else {
    block_6:
        qPosX = p->qWorldX;
        relX = (qPosX >> 8) - gCameraState.x;
        if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
            if (ABS(relX) > 0x1E0) {
                qWrappedX = qPosX + 0xFFF5B000;
                p->qWorldX = qWrappedX;
                relX = (qWrappedX >> 8) - gCameraState.x;
            }
        }
        screenX = (s16)relX;
        if ((s32)screenX <= 7) {
            clampedX = gCameraState.x + 8;
            goto block_15;
        }
        if ((s32)screenX > 0xE8) {
            clampedX = gCameraState.x + 0xE8;
        block_15:
            p->qWorldX = clampedX << 8;
        }
        screenY = ((s32)p->qWorldY >> 8) - gCameraState.y;
        if ((s32)screenY <= 7) {
            p->qWorldY = Q(gCameraState.y + 8);
            return;
        }
        if ((s32)screenY > 0xA0) {
            p->qWorldY = Q(gCameraState.y + DISPLAY_HEIGHT);
        }
    }
}

void PlayerExtraBoss_ClampToScreenAxis(PlayerActor *p, u8 axis)
{
    s16 screenPos;
    if ((ACTIVE_PLAY_MODE != GAME_MODE_MP_STORY_COOP)
        || (((gStageData.playerIndex != PLAYER_SLOT_A) || (p->identityBits.character == CHARACTER_SONIC))
            && ((gStageData.playerIndex != PLAYER_SLOT_B) || (p->identityBits.character != CHARACTER_SONIC)))) {
        if (axis == 0) {
            screenPos = (p->qWorldX >> 8) - gCameraState.x;
            if (screenPos <= 7) {
                p->qWorldX = Q(gCameraState.x + 8);
            } else if (screenPos > DISPLAY_WIDTH) {
                p->qWorldX = Q(gCameraState.x + DISPLAY_WIDTH);
            }
        } else {
            screenPos = (p->qWorldY >> 8) - gCameraState.y;
            if (screenPos <= 7) {
                p->qWorldY = Q(gCameraState.y + 8);
            } else if (screenPos > DISPLAY_HEIGHT) {
                p->qWorldY = Q(gCameraState.y + DISPLAY_HEIGHT);
            }
        }
    }
}

void PlayerExtraBoss_ApplyFlightInput(PlayerActor *p)
{
    s32 qSpeedY;
    s32 unusedSlot1;
    s32 unusedSlot2;
    s32 unusedSlot3;
    s32 unusedSlot4;
    s32 unusedSlot5;
    s32 unusedSlot6;
    s32 unusedSlot7;
    s16 unusedSlot8;
    u16 unusedSlot9;
    u16 unusedSlot10;
    u16 unusedSlot11;
    s16 unusedSlot12;
    s16 unusedSlot13;
    s16 unusedSlot14;
    s16 unusedSlot15;
    bool32 playerNotSonic = (p->identityBits.character == CHARACTER_SONIC) ? FALSE : TRUE;

    if (DPAD_UP & p->heldKeys) {
        p->qSpeedAirY -= 0x40;
    } else if (DPAD_DOWN & p->heldKeys) {
        p->qSpeedAirY += 0x40;
    } else {
        if (p->qSpeedAirY != 0) {
            if (p->qSpeedAirY < 0) {
                p->qSpeedAirY += 0x10;
            } else {
                p->qSpeedAirY -= 0x10;
            }
        }

        if (ABS(p->qSpeedAirY) < 0x40) {
            p->qSpeedAirY = 0;
        }
    }

    if (ABS(p->qSpeedAirY) > Q(2)) {
        if (p->qSpeedAirY < 0) {
            p->qSpeedAirY = -Q(2);
        } else {
            p->qSpeedAirY = +Q(2);
        }
    }

    if (DPAD_LEFT & p->heldKeys) {
        p->qSpeedAirX -= Q(0.25);
    } else if (DPAD_RIGHT & p->heldKeys) {
        p->qSpeedAirX += Q(0.25);
    } else {
        if (p->qSpeedAirX != 0) {
            if (p->qSpeedAirX < 0) {
                p->qSpeedAirX += 0x10;
            } else {
                p->qSpeedAirX -= 0x10;
            }
        }

        if (ABS(p->qSpeedAirX) < 0x40) {
            p->qSpeedAirX = 0;
        }
    }

    if (ABS(p->qSpeedAirX) > Q(2)) {
        if (p->qSpeedAirX < 0) {
            p->qSpeedAirX = -Q(2);
        } else {
            p->qSpeedAirX = +Q(2);
        }
    }
    qSpeedY = (s16)p->qSpeedAirY;
    if ((s32)qSpeedY < 0) {
        p->identityBits.animState = (!playerNotSonic) ? PAS_SUPER_SONIC_MOVE_1 : PAS_NEO_EGGMOBILE_B;
    } else if ((s32)qSpeedY > 0) {
        p->identityBits.animState = (!playerNotSonic) ? PAS_SUPER_SONIC_MOVE_2 : PAS_NEO_EGGMOBILE_C;
    } else {
        p->identityBits.animState = (!playerNotSonic) ? PAS_SUPER_SONIC_MOVE_0 : PAS_NEO_EGGMOBILE_A;
    }
}

void PlayerExtraBoss_ApplyChargeFlightInput(PlayerActor *p)
{
    if (DPAD_UP & p->heldKeys) {
        p->qSpeedAirY -= Q(0.25);
    } else if (DPAD_DOWN & p->heldKeys) {
        p->qSpeedAirY += Q(0.25);
    } else {
        if (p->qSpeedAirY != 0) {
            if (p->qSpeedAirY < 0) {
                p->qSpeedAirY += 0x10;
            } else {
                p->qSpeedAirY -= 0x10;
            }
        }

        if (ABS(p->qSpeedAirY) < Q(0.25)) {
            p->qSpeedAirY = 0;
        }
    }

    if (ABS(p->qSpeedAirY) > Q(1.5)) {
        if (p->qSpeedAirY < 0) {
            p->qSpeedAirY = -Q(1.5);
        } else {
            p->qSpeedAirY = +Q(1.5);
        }
    }

    if (DPAD_LEFT & p->heldKeys) {
        p->qSpeedAirX -= Q(0.25);
    } else if (DPAD_RIGHT & p->heldKeys) {
        p->qSpeedAirX += Q(0.25);
    } else {
        if (p->qSpeedAirX != 0) {
            if (p->qSpeedAirX < 0) {
                p->qSpeedAirX += 0x10;
            } else {
                p->qSpeedAirX -= 0x10;
            }
        }

        if (ABS(p->qSpeedAirX) <= 0x3F) {
            p->qSpeedAirX = 0;
        }
    }

    if (ABS(p->qSpeedAirX) > Q(1.5)) {
        if (p->qSpeedAirX < 0) {
            p->qSpeedAirX = -Q(1.5);
        } else {
            p->qSpeedAirX = +Q(1.5);
        }
    }
}

void PlayerExtraBoss_CheckTagChargeInput(PlayerActor *p)
{
    PlayerExtraBossState *sonicData;

    if (p->identityBits.character == CHARACTER_SONIC) {
        sonicData = p->moveScratch.bossData;
        if (ACTIVE_PLAY_MODE != GAME_MODE_MP_STORY_COOP) {
            if ((p->newKeys & gStageData.padLayout.keyTrick) || (sonicData->superSonic.bufferedTrick != 0)) {
                sonicData->superSonic.bufferedTrick = 0;
                PlayerState_AssignHandler(p, PlayerSuperSonic_StartTagCharge);
            }
        } else {
            sonicData->superSonic.bufferedTrick = 0;
        }
    } else if (ACTIVE_PLAY_MODE != GAME_MODE_MP_STORY_COOP) {
        if (gPlayers->identityBits.animState == PAS_SUPER_SONIC_TAG_ACTION_0) {
            PlayerState_AssignHandler(p, PlayerEggman_StartTagAssist);
        }
    } else if ((gStageData.padLayout.keyJump | gStageData.padLayout.attack | gStageData.padLayout.keyTrick) & p->newKeys) {
        PlayerState_AssignHandler(p, PlayerEggman_StartTagCharge);
    }
}

void PlayerSuperSonic_CheckDashInput(PlayerActor *p)
{
    u8 dashDir = 0;
    PlayerExtraBossState *sonicData = p->moveScratch.bossData;

    if (!(p->heldKeys & gStageData.padLayout.keyTrick)
        && ((gStageData.padLayout.keyJump | gStageData.padLayout.attack) & p->newKeys)) {
        if (DPAD_UP & p->heldKeys) {
            dashDir = 6;
            if (DPAD_LEFT & p->heldKeys) {
                dashDir = 5;
            } else if (DPAD_RIGHT & p->heldKeys) {
                dashDir = 7;
            }
        } else if (DPAD_DOWN & p->heldKeys) {
            dashDir = 2;
            if (DPAD_LEFT & p->heldKeys) {
                dashDir = 3;
            } else if (DPAD_RIGHT & p->heldKeys) {
                dashDir = 1;
            }
        } else if (DPAD_LEFT & p->heldKeys) {
            dashDir = 4;
        }
        sonicData->superSonic.dashDir = dashDir;
        PlayerState_AssignHandler(p, PlayerSuperSonic_StartDash);
    }
}

void PlayerFxSuperTagCharge_Create(PlayerActor *p)
{
    PlayerExtraBossState *eggmanData;
    SpriteInstance *s;
    struct TaskNode *t;
    PlayerTagSuperChargeFx *chargeFx;

    eggmanData = p->moveScratch.bossData;
    t = Tasks_Spawn(PlayerFxSuperCharge_TaskAdvanceLevel, sizeof(PlayerTagSuperChargeFx), 0x2100U, 0U, PlayerFxSuperTagCharge_OnDestroy);

    chargeFx = TASK_PAYLOAD(t);
    chargeFx->p = p;
    chargeFx->reserved08 = 1;
    chargeFx->chargeLevel = 0;
    chargeFx->qWorldX = p->qWorldX;
    chargeFx->qWorldY = p->qWorldY;

    s = &chargeFx->s;
    s->tiles = eggmanData->eggmobileTiles.tiles;
    s->animId = ANIMATION_SUPER_TAG_ACTION_CHARGING;
    s->variant = 0;
    s->oamOrderBits = 0x2C0;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0x1000;
    s->x = I(chargeFx->qWorldX) - gCameraState.x;
    s->y = I(chargeFx->qWorldY) - gCameraState.y;
    SpriteAnim_Step(s);
}

void PlayerFxSuperCharge_TaskAdvanceLevel(void)
{
    PlayerActor *p0 = &gPlayers[PLAYER_SLOT_A];
    PlayerExtraBossState *sonicData = p0->moveScratch.bossData;
    PlayerTagSuperChargeFx *strc = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &strc->s;
    PlayerActor *p;

    switch (strc->chargeLevel) {
        case 0x0:
            if (sonicData->superSonic.chargeFrames >= 70) {
                s->animId = ANIMATION_SUPER_TAG_ACTION_CHARGING;
                s->variant = 1;
                strc->chargeLevel = 10;
            }
            break;
        case 10:
            if (sonicData->superSonic.chargeFrames >= 120) {
                s->animId = ANIMATION_SUPER_TAG_ACTION_CHARGED;
                s->variant = 0;
                strc->chargeLevel = 11;
            }
            break;
        case 11:
            if (sonicData->superSonic.chargeFrames >= 180) {
                s->animId = ANIMATION_SUPER_TAG_ACTION_CHARGED;
                s->variant = 1;
                strc->chargeLevel = 20;
            }
            break;
        case 20:
            if (sonicData->superSonic.chargeFrames >= 240) {
                s->animId = ANIMATION_SUPER_TAG_ACTION_CHARGED;
                s->variant = 2;
                strc->chargeLevel = 21;
            }
            break;
        case 21:
            if (sonicData->superSonic.chargeFrames >= 300) {
                s->animId = ANIMATION_SUPER_TAG_ACTION_CHARGED;
                s->variant = 3;
                strc->chargeLevel = 100;
            }
            break;
        case 100:
            if (sonicData->superSonic.chargeFrames >= 360) {
                s->animId = ANIMATION_SUPER_TAG_ACTION_CHARGED;
                s->variant = 4;
                strc->chargeLevel = 200;
            }
            break;
    }

    p = strc->p;
    strc->qWorldX = p->qWorldX;
    strc->qWorldY = p->qWorldY;

    if (ACTIVE_PLAY_MODE != GAME_MODE_MP_STORY_COOP) {
        if (p0->identityBits.animState != PAS_SUPER_SONIC_TAG_ACTION_0) {
            Tasks_Kill(gRunningTask);
            return;
        }
    } else if (gStageData.playerIndex == 0) {
        if (p->rotation != 1) {
            Tasks_Kill(gRunningTask);
            return;
        }
    } else if (!((gStageData.padLayout.keyJump | gStageData.padLayout.attack | gStageData.padLayout.keyTrick) & p->heldKeys)
               || (0xA & p->moveScratch2.scratchBytes[0])) {
        Tasks_Kill(gRunningTask);
        return;
    }

    s->x = I(strc->qWorldX) - gCameraState.x;
    s->y = I(strc->qWorldY) - gCameraState.y;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

bool32 Player_CheckBodyHitboxOverlap(SpriteInstance *s, s32 offsetX, s32 offsetY, s16 hbIndex, PlayerActor *p)
{
    SpriteInstanceHb2 *sprite = &p->bodyDraw->s;

    if (!(p->moveState & MOVE_FLAG_DEAD)) {
        if ((s->hitboxSlots[hbIndex].index != -1) && (sprite->hitboxSlots[0].index != -1)) {
            if (DBOX_OVERLAP(offsetX, offsetY, s->hitboxSlots[hbIndex].bounds, I(p->qWorldX) + gCameraState.wrapDeltaX, I(p->qWorldY),
                             sprite->hitboxSlots[0].bounds)) {
                return TRUE;
            }
        }
    }

    return FALSE;
}

bool32 Player_CheckAttackHitboxOverlap(SpriteInstance *s, s32 offsetX, s32 offsetY, s16 hbIndex, PlayerActor *p)
{
    SpriteInstanceHb2 *sprite = &p->bodyDraw->s;

    if (!(p->moveState & MOVE_FLAG_DEAD)) {
        if ((s->hitboxSlots[hbIndex].index != -1) && (sprite->hitboxSlots[1].index != -1)) {
            if (DBOX_OVERLAP(offsetX, offsetY, s->hitboxSlots[hbIndex].bounds, I(p->qWorldX) + gCameraState.wrapDeltaX, I(p->qWorldY),
                             sprite->hitboxSlots[1].bounds)) {
                return TRUE;
            }
        }
    }

    return FALSE;
}

void PlayerExtraBoss_TakeHit(PlayerActor *p, u8 hitKind)
{
    if (p->hurtGraceFrames <= 0) {
        p->ringCollectBlocked = 1;
        if (p->identityBits.character == CHARACTER_SONIC) {
            PlayerExtraBossState *sonicData = p->moveScratch.bossData;
            if (hitKind == 1) {
                if (8 & p->moveScratch2.scratchBytes[0]) {
                    sonicData->superSonic.paralysisTimer = 0;
                    return;
                }
                p->hurtGraceFrames = 120;

                PlayerState_AssignHandler(p, PlayerSuperSonic_StartHurt);
            } else {
                PlayerState_AssignHandler(p, PlayerSuperSonic_StartParalysis);
            }
        } else {
            PlayerExtraBossState *eggmanData = p->moveScratch.bossData;
            PlayerExtraBossSuperSonic *eggmanFields = &eggmanData->superSonic;

            if (hitKind == 1) {
                if (8 & p->moveScratch2.scratchBytes[0]) {
                    eggmanFields->chargeFrames = 0;
                    return;
                }
                p->hurtGraceFrames = 120;
                PlayerState_AssignHandler(p, PlayerEggman_StartHurt);
                return;
            } else {
                PlayerState_AssignHandler(p, PlayerEggman_StartParalysis);
            }
        }
    }
}

void PlayerEggman_UpdateSprite(PlayerActor *p)
{
    PlayerExtraBossState *eggmanData;
    s16 unusedHalf;
    SpriteInstance *s;
    s32 unusedWord;
    s32 hidden;
    s8 newVariant;

    eggmanData = p->moveScratch.bossData;
    s = &eggmanData->eggmobileSprite.s;
    hidden = 0;
    if ((ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) && (gStageData.playerIndex == PLAYER_SLOT_A)) {
        switch (p->identityBits.animPattern) {
            case 0:
                s->animId = ANIMATION_EGGMAN_SIDE;
                s->variant = 0;
                break;
            case 2:
                s->animId = ANIMATION_EGGMAN_SIDE;
                s->variant = 9;
                break;
            case 3:
                s->animId = ANIMATION_EGGMAN_SIDE;
                s->variant = 0xA;
                break;
            case 1:
                s->animId = ANIMATION_EGGMAN_SIDE;
                s->variant = 1;
                break;
            case 4:
                s->animId = ANIMATION_EGGMAN_SIDE;
                s->variant = 0xB;
                break;
            case 5:
                s->animId = ANIMATION_EGGMAN_SIDE;
                s->variant = 0xC;
                break;
        }
    } else if (p->identityBits.animState != eggmanData->eggmobileSprite.lastAnimState) {
#ifndef NON_MATCHING
        switch (p->identityBits.animState) {
#else
        switch ((u32)p->identityBits.animState) {
#endif
            case PAS_NEO_EGGMOBILE_A:
                s->animId = ANIMATION_EGGMAN_SIDE;
                s->variant = 0;
                break;
            case PAS_NEO_EGGMOBILE_B:
                s->animId = ANIMATION_EGGMAN_SIDE;
                newVariant = 9;
                s->variant = newVariant;
                break;
            case PAS_NEO_EGGMOBILE_C:
                s->animId = ANIMATION_EGGMAN_SIDE;
                newVariant = 0xA;
                s->variant = newVariant;
                break;
            case PAS_NEO_EGGMOBILE_D:
                s->animId = ANIMATION_EGGMAN_SIDE;
                newVariant = 1;
                s->variant = newVariant;
                break;
            case PAS_NEO_EGGMOBILE_E:
                s->animId = ANIMATION_EGGMAN_SIDE;
                newVariant = 0xB;
                s->variant = newVariant;
                break;
            case PAS_NEO_EGGMOBILE_F:
                s->animId = ANIMATION_EGGMAN_SIDE;
                newVariant = 2;
                s->variant = newVariant;
                break;
            case PAS_NEO_EGGMOBILE_G:
                s->animId = ANIMATION_EGGMAN_SIDE;
                newVariant = 0xC;
                s->variant = newVariant;
                break;
            case PAS_NEO_EGGMOBILE_H:
                s->animId = ANIMATION_EGGMAN_SIDE;
                newVariant = 6;
                s->variant = newVariant;
                break;
        }
        eggmanData->eggmobileSprite.lastAnimState = p->identityBits.animState;
    }

    s->x = (I(p->qWorldX) - gCameraState.x);
    s->y = (I(p->qWorldY) - gCameraState.y);

    if (gStageData.stageState == STAGE_STATE_INTRO) {
        if (gStageData.introObjFlags & INTRO_OBJ_TRANSLUCENT) {
            s->frameFlags |= FRAME_BIT_FIELD(OBJ_MODE, 1);
        } else {
            s->frameFlags &= ~FRAME_BIT_FIELD(OBJ_MODE, 1);
        }

        if (INTRO_OBJ_HIDDEN & gStageData.introObjFlags) {
            hidden = 1;
        }
    } else {
        s->frameFlags &= ~0x80;
    }
    SpriteAnim_Step(s);
    if (hidden == 0) {
        SpriteDraw_Emit(s);
    }
}

void PlayerExtraBoss_StartDeath(PlayerActor *p)
{
    s16 *unusedPtr;
    s16 *unusedPtr2;
    s16 unusedHalf;
    s16 unusedHalf2;
    s16 unusedHalf3;
    u32 unusedWord;

    if (p->identityBits.character == CHARACTER_SONIC) {
        Player_ClearTransientState(p);
        p->moveState &= ~(MOVE_FLAG_ON_ENTITY | MOVE_FLAG_FACING_LEFT);
        p->moveState |= MOVE_FLAG_DEAD;
        p->identityBits.animState = PAS_DEATH;
        p->qSpeedAirX = 0;
        p->qSpeedAirY = (p->moveState & MOVE_FLAG_UNDERWATER) ? -Q(2.625) : -Q(4.875);

        p->hurtGraceFrames = DURATION_FRAMES(0, 2);
        p->ringCollectBlocked = 1;
        PlayerSfx_Start(p, SFX_HIT_WITH_NO_RINGS);
        PlayerSfx_Start(p, SFX_VOICE_SONIC_WHOA);
        PlayerBoost_Cancel(p);
        PlayerState_AssignHandler(p, PlayerSuperSonic_StateDying);
        PlayerSuperSonic_StateDying(p);
    } else {
        p->moveState |= MOVE_FLAG_DEAD;
        if ((gStageData.stageClock == (COURSE_TIME_LIMIT - 1)) && (gStageData.disableTimeLimit == 0)) {
            p->hurtGraceFrames = DURATION_FRAMES(0, 10);
        } else {
            p->hurtGraceFrames = DURATION_FRAMES(0, 2);
        }
        p->ringCollectBlocked = 1;
        p->qSpeedAirX = 0;
        p->qSpeedAirY = 0;
        PlayerState_AssignHandler(p, PlayerEggman_StateDying);
        PlayerEggman_StateDying(p);
    }
    gStageData.ringCount = 0;
}

void PlayerSuperSonic_StateDying(PlayerActor *p)
{
    PlayerExtraBossState *sonicData;
    s32 qBaseX;
    s32 qWrapShift;
    s32 qScrollX;
    u8 prevLives;

    sonicData = p->moveScratch.bossData;
    if (gCameraState.wrapDeltaX != 0) {
        qBaseX = p->qWorldX + Q(gCameraState.wrapDeltaX) + Q(4.5);
        qWrapShift = 0;
        p->qWorldX = qBaseX + qWrapShift;
    } else {
        if (gCameraState.x == 0) {
            p->qWorldX -= 896;
        }
        qWrapShift = Q(gCameraState.wrapDeltaX);
        qBaseX = p->qWorldX;
        p->qWorldX = qBaseX + qWrapShift;
    }

    qScrollX = Q(3.5);
    if (p->identityBits.inputSource != 0x3) {
        if (gStageData.stageState != STAGE_STATE_PLAYING) {
            qScrollX = 0;
        }
        p->qWorldX += p->qSpeedAirX + qScrollX;
        p->qWorldY += p->qSpeedAirY;
    }
    Player_ApplyGravity(p);
    PlayerExtraBoss_ClampToScreenAxis(p, 0);

    if (p->hurtGraceFrames <= 0) {
        if (gStageData.lives == 0) {
            GameOver_Create();
            PlayerState_AssignHandler(p, PlayerState_Halted);
            sonicData->superSonic.outOfLives = 1;
        } else {
            gStageData.lives--;
            SceneSwitch_ResetToCallback(&StageEntry_RespawnPlayers, 0);
        }
    }
}

void PlayerEggman_StateDying(PlayerActor *p)
{
    s32 qShiftedX;
    s32 qPrevWorldX;
    s32 unusedWord;

    qPrevWorldX = p->qWorldX;
    qShiftedX = qPrevWorldX - Q(1);
    p->qWorldX -= Q(1);

    if (gCameraState.wrapDeltaX != 0) {
        p->qWorldX = qShiftedX + Q(gCameraState.wrapDeltaX) + Q(4.5);
    } else {
        if (gCameraState.x == 0) {
            p->qWorldX = qPrevWorldX - Q(4.5);
        }
        p->qWorldX = p->qWorldX + Q(gCameraState.wrapDeltaX);
    }

    PlayerEggman_UpdateSprite(p);
}

void PlayerSuperSonic_StateWaitForStart(PlayerActor *p)
{
    PlayerExtraBossState *sonicData;

    PlayerExtraBoss_FollowCameraWrap(p);
    PlayerExtraBoss_MoveWithScroll(p);
    PlayerExtraBoss_ClampToScreen(p);
    sonicData = p->moveScratch.bossData;
    if (sonicData->superSonic.boostEngageDelay != 0) {
        sonicData->superSonic.boostEngageDelay--;
    } else {
        PlayerBoost_Activate(p);
    }
    if (gStageData.stageState == STAGE_STATE_PLAYING) {
        gStageData.timer = 8;
        p->moveState &= ~MOVE_FLAG_IGNORE_INPUT;
        PlayerState_AssignHandler(p, PlayerSuperSonic_EnterFlying);
    }
}

void PlayerSuperSonic_StateFlying(PlayerActor *p)
{
    PlayerExtraBossState *sonicData;

    PlayerExtraBoss_FollowCameraWrap(p);
    PlayerExtraBoss_ApplyFlightInput(p);
    PlayerExtraBoss_MoveWithScroll(p);
    PlayerExtraBoss_ClampToScreen(p);
    sonicData = p->moveScratch.bossData;
    if (sonicData->superSonic.boostEngageDelay != 0) {
        sonicData->superSonic.boostEngageDelay--;
    } else {
        PlayerBoost_Activate(p);
    }
    PlayerExtraBoss_CheckTagChargeInput(p);
    PlayerSuperSonic_CheckDashInput(p);
}

void PlayerEggman_StateWaitForStart(PlayerActor *p)
{
    PlayerExtraBoss_FollowCameraWrap(p);
    PlayerExtraBoss_MoveWithScroll(p);
    PlayerExtraBoss_ClampToScreen(p);
    PlayerEggman_UpdateSprite(p);
    if (gStageData.stageState == STAGE_STATE_PLAYING) {
        p->moveState &= ~MOVE_FLAG_IGNORE_INPUT;
        PlayerState_AssignHandler(p, PlayerEggman_EnterFlying);
    }
}

void PlayerEggman_EnterFlying(PlayerActor *p)
{
    Player_ClearTransientState(p);
    p->identityBits.animState = PAS_NEO_EGGMOBILE_A;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    p->rotation = 0;
    p->ringCollectBlocked = 0;

    if ((ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) && (gStageData.playerIndex == PLAYER_SLOT_A)) {
        PlayerState_AssignHandler(p, PlayerEggman_StateFlyingRemote);
        PlayerEggman_StateFlyingRemote(p);
        return;
    }
    PlayerState_AssignHandler(p, PlayerEggman_StateFlying);
    PlayerEggman_StateFlying(p);
}

void PlayerEggman_StateFlying(PlayerActor *p)
{
    PlayerExtraBoss_FollowCameraWrap(p);
    PlayerExtraBoss_ApplyFlightInput(p);
    PlayerExtraBoss_MoveWithScroll(p);
    PlayerExtraBoss_ClampToScreen(p);
    PlayerExtraBoss_CheckTagChargeInput(p);
    PlayerEggman_UpdateSprite(p);
}

void PlayerSuperSonic_StartTagCharge(PlayerActor *p)
{
    PlayerExtraBossState *sonicData;

    sonicData = p->moveScratch.bossData;
    p->identityBits.animState = PAS_SUPER_SONIC_TAG_ACTION_0;
    sonicData->superSonic.chargeFrames = 0;
    sonicData->superSonic.tagPowerFrames = 0;
    PlayerState_AssignHandler(p, PlayerSuperSonic_StateTagCharge);
    PlayerSuperSonic_StateTagCharge(p);
}

void PlayerSuperSonic_StartTagRelease(PlayerActor *p)
{
    PlayerExtraBossState *sonicData = p->moveScratch.bossData;

    p->identityBits.animState = PAS_SUPER_SONIC_TAG_ACTION_1;
    p->qSpeedAirX = -0x200;
    p->qSpeedAirY = 0;
    sonicData->superSonic.tagRecoilFrames = 0x14;
    PlayerState_AssignHandler(p, PlayerSuperSonic_StateTagRelease);
    PlayerSuperSonic_StateTagRelease(p);
}

void PlayerEggman_StartTagAssist(PlayerActor *p)
{
    p->moveScratch.bossData->eggmobile.isAttacking = 0;
    p->moveScratch2.scratchBytes[0] |= 4;
    PlayerFxSuperTagCharge_Create(p);
    PlayerState_AssignHandler(p, PlayerEggman_StateTagAssist);
    PlayerEggman_StateTagAssist(p);
}

// TODO: Remove gotos!
void PlayerEggman_StateTagAssist(PlayerActor *p)
{
    p->qWorldX = gPlayers->qWorldX + Q(48);
    p->qWorldY = gPlayers->qWorldY;

    if (gPlayers->identityBits.animState == PAS_SUPER_SONIC_TAG_ACTION_0) {
        goto lbl;
    } else if (gPlayers->identityBits.animState > PAS_SUPER_SONIC_TAG_ACTION_0) {
        if (gPlayers->identityBits.animState == PAS_SUPER_SONIC_TAG_ACTION_1) {
            PlayerState_AssignHandler(p, PlayerEggman_StartRam);
            goto lbl;
        }
    }

    p->moveScratch2.scratchBytes[0] &= 0xFB;
    PlayerState_AssignHandler(p, PlayerEggman_EnterFlying);

lbl:

    PlayerEggman_UpdateSprite(p);
}

void PlayerEggman_StartRam(PlayerActor *p)
{
    PlayerExtraBossState *eggmanData = p->moveScratch.bossData;

    p->identityBits.animState = PAS_NEO_EGGMOBILE_E;
    eggmanData->eggmobile.isAttacking = 1;
    p->qSpeedAirX = Q(8);
    p->qSpeedAirY = 0;
    m4aSongNumStart(SFX_EGGMAN_RAM);
    PlayerState_AssignHandler(p, PlayerEggman_StateRam);
    PlayerEggman_StateRam(p);
}

void PlayerEggman_StateRam(PlayerActor *p)
{
    PlayerExtraBossState *eggmanData;
    s16 unusedHalf;
    u8 *unusedFlagsPtr;

    eggmanData = p->moveScratch.bossData;
    PlayerExtraBoss_FollowCameraWrap(p);
    if (p->qSpeedAirX != 0) {
        p->qSpeedAirX -= Q(0.25);
    } else {
        // NOTE: union variant b might not  be correct!
        eggmanData->eggmobile.isAttacking = 0;
        p->moveScratch2.scratchBytes[0] &= 0xFB;
        PlayerState_AssignHandler(p, PlayerEggman_EnterFlying);
    }
    PlayerExtraBoss_MoveWithScroll(p);
    PlayerExtraBoss_ClampToScreen(p);
    PlayerEggman_UpdateSprite(p);
}

void PlayerEggman_StartBounceBack(PlayerActor *p)
{
    u8 *unusedFlagsPtr;

    p->moveScratch.bossData->eggmobile.isAttacking = 0;
    p->moveScratch2.scratchBytes[0] &= 0xFB;
    p->qSpeedAirX = -0x800;
    p->qSpeedAirY = 0;
    PlayerState_AssignHandler(p, PlayerEggman_StateBounceBack);
    PlayerEggman_StateBounceBack(p);
}

void PlayerEggman_StateBounceBack(PlayerActor *p)
{
    PlayerExtraBoss_FollowCameraWrap(p);
    if (p->qSpeedAirX != 0) {
        p->qSpeedAirX += Q(0.5);
    } else {
        PlayerState_AssignHandler(p, PlayerEggman_EnterFlying);
    }
    PlayerExtraBoss_MoveWithScroll(p);
    PlayerExtraBoss_ClampToScreen(p);
    PlayerEggman_UpdateSprite(p);
}

void PlayerSuperSonic_StartHurt(PlayerActor *p)
{
    u8 *unusedFlagsPtr;

    p->identityBits.animState = PAS_SUPER_SONIC_MOVE_3;
    p->qSpeedAirX = -0x400;
    p->qSpeedAirY = 0;
    m4aSongNumStart(SFX_PLAYER_PARALYZED);
    p->moveScratch2.scratchBytes[0] |= 2;
    PlayerState_AssignHandler(p, PlayerSuperSonic_StateHurt);
    PlayerSuperSonic_StateHurt(p);
}

void PlayerSuperSonic_StartParalysis(PlayerActor *p)
{
    PlayerExtraBossState *sonicData;
    u8 *unusedFlagsPtr;

    sonicData = p->moveScratch.bossData;
    p->identityBits.animState = PAS_SUPER_SONIC_PARALYSED;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    sonicData->superSonic.paralysisTimer = 0xF0;
    sonicData->superSonic.reserved0A = 0;
    m4aSongNumStart(SFX_PLAYER_PARALYZED);
    p->moveScratch2.scratchBytes[0] |= 8;
    PlayerState_AssignHandler(p, PlayerSuperSonic_StateParalysed);
    PlayerSuperSonic_StateParalysed(p);
}

void PlayerExtraBoss_EnterBounceBack(PlayerActor *p)
{
    if (p->identityBits.character == CHARACTER_SONIC) {
        PlayerState_AssignHandler(p, PlayerSuperSonic_StartBounceBack);
        return;
    }
    PlayerState_AssignHandler(p, PlayerEggman_StartBounceBack);
}

void PlayerSuperSonic_EnterDashRebound(PlayerActor *p) { PlayerState_AssignHandler(p, PlayerSuperSonic_StartDashRebound); }

void PlayerSuperSonic_StartBounceBack(PlayerActor *p)
{
    u8 *unusedFlagsPtr;

    p->moveScratch2.scratchBytes[0] &= 0xFE;
    p->qSpeedAirX = -0x800;
    p->qSpeedAirY = 0;
    PlayerState_AssignHandler(p, PlayerSuperSonic_StateBounceBack);
    PlayerSuperSonic_StateBounceBack(p);
}

void PlayerSuperSonic_StateBounceBack(PlayerActor *p)
{
    PlayerExtraBossState *sonicData;

    PlayerExtraBoss_FollowCameraWrap(p);
    if (p->qSpeedAirX != 0) {
        p->qSpeedAirX += Q(0.5);
    } else {
        PlayerState_AssignHandler(p, PlayerSuperSonic_EnterFlying);
    }
    PlayerExtraBoss_MoveWithScroll(p);
    PlayerExtraBoss_ClampToScreen(p);
    sonicData = p->moveScratch.bossData;
    if (sonicData->superSonic.boostEngageDelay != 0) {
        sonicData->superSonic.boostEngageDelay--;
        return;
    }
    PlayerBoost_Activate(p);
}

void PlayerEggman_StartHurt(PlayerActor *p)
{
    u8 *unusedFlagsPtr;

    p->identityBits.animState = PAS_NEO_EGGMOBILE_F;
    p->qSpeedAirX = -0x400;
    p->qSpeedAirY = 0;
    m4aSongNumStart(SFX_PLAYER_PARALYZED);
    p->moveScratch2.scratchBytes[0] |= 2;
    PlayerState_AssignHandler(p, PlayerEggman_StateHurt);
    PlayerEggman_StateHurt(p);
}

void PlayerEggman_StateHurt(PlayerActor *p)
{
    u8 *unusedPtr;
    u8 *unusedFlagsPtr;

    p->rotation -= 0x10;
    PlayerExtraBoss_FollowCameraWrap(p);
    PlayerExtraBoss_MoveWithScroll(p);
    PlayerExtraBoss_ClampToScreen(p);
    if ((s32)p->hurtGraceFrames <= 0x3C) {
        p->moveScratch2.scratchBytes[0] &= 0xFD;
        PlayerState_AssignHandler(p, PlayerEggman_EnterFlying);
    }
    PlayerEggman_UpdateSprite(p);
}

void PlayerEggman_StartTagCharge(PlayerActor *p)
{
    PlayerExtraBossState *sonicData;

    sonicData = gPlayers->moveScratch.bossData;
    p->rotation = 1;
    sonicData->superSonic.chargeFrames = 0;
    sonicData->superSonic.tagPowerFrames = 0;
    PlayerFxSuperTagCharge_Create(p);
    PlayerState_AssignHandler(p, PlayerEggman_StateTagCharge);
    PlayerEggman_StateTagCharge(p);
}

void PlayerExtraBoss_FollowCameraWrap(PlayerActor *p)
{
    s32 qWorldX;

    if (gCameraState.wrapDeltaX != 0) {
        qWorldX = p->qWorldX + Q(gCameraState.wrapDeltaX);
        p->qWorldX = qWorldX + Q(4.5);
    } else {
        if (gCameraState.x == 0) {
            p->qWorldX -= Q(3.5);
        }

        p->qWorldX += Q(gCameraState.wrapDeltaX);
    }
}

void PlayerExtraBoss_FollowCameraWrapFast(PlayerActor *p)
{
    s32 qWorldX;

    if (gCameraState.wrapDeltaX != 0) {
        qWorldX = p->qWorldX + Q(gCameraState.wrapDeltaX);
        p->qWorldX = qWorldX + Q(4.0);
    } else {
        if (gCameraState.x == 0) {
            p->qWorldX -= Q(4.0);
        }

        p->qWorldX += Q(gCameraState.wrapDeltaX);
    }
}

void PlayerExtraBoss_MoveWithScroll(PlayerActor *p)
{
    s32 qScrollX;

    qScrollX = Q(3.5);
    if (p->identityBits.inputSource != 3) {
        if (gStageData.stageState != STAGE_STATE_PLAYING) {
            qScrollX = 0;
        }
        p->qWorldX += p->qSpeedAirX + qScrollX;
        p->qWorldY += p->qSpeedAirY;
    }
}

void PlayerExtraBoss_MoveWithFastScroll(PlayerActor *p)
{
    s32 qScrollX;

    qScrollX = Q(4.0);
    if (p->identityBits.inputSource != 3) {
        if (gStageData.stageState != STAGE_STATE_PLAYING) {
            qScrollX = 0;
        }
        p->qWorldX += p->qSpeedAirX + qScrollX;
        p->qWorldY += p->qSpeedAirY;
    }
}

void PlayerSuperSonic_TickBoostResume(PlayerActor *p)
{
    PlayerExtraBossState *sonicData;

    sonicData = p->moveScratch.bossData;
    if ((s16)sonicData->superSonic.boostEngageDelay != 0) {
        sonicData->superSonic.boostEngageDelay -= 1;
        return;
    }
    PlayerBoost_Activate(p);
}

void PlayerFxSuperTagCharge_OnDestroy(TaskNode *t) { }

void PlayerSuperSonic_StateFlyingRemote(PlayerActor *p)
{
    PlayerExtraBossState *sonicData;
    s16 unusedHalf;

    PlayerExtraBoss_FollowCameraWrap(p);
    PlayerExtraBoss_MoveWithScroll(p);
    PlayerExtraBoss_ClampToScreen(p);
    sonicData = p->moveScratch.bossData;
    if (sonicData->superSonic.boostEngageDelay != 0) {
        sonicData->superSonic.boostEngageDelay--;
    } else {
        PlayerBoost_Activate(p);
    }

    if (p->identityBits.animPattern == 0) {
        p->identityBits.animState = PAS_SUPER_SONIC_MOVE_3;
    } else {
        p->identityBits.animState = PAS_RESET;
    }
}

void PlayerEggman_StateFlyingRemote(PlayerActor *p)
{
    PlayerExtraBossState *sonicData;
    PlayerExtraBossState *eggmanData;

    sonicData = gPlayers->moveScratch.bossData;
    eggmanData = p->moveScratch.bossData;
    PlayerExtraBoss_FollowCameraWrap(p);
    PlayerExtraBoss_MoveWithScroll(p);
    PlayerExtraBoss_ClampToScreen(p);
    if (p->rotation != 0) {
        eggmanData->eggmobile.isAttacking = 0;
        sonicData->superSonic.chargeFrames = 0;
        sonicData->superSonic.tagPowerFrames = 0;
        PlayerFxSuperTagCharge_Create(p);
        PlayerState_AssignHandler(p, PlayerEggman_StateTagChargeRemote);
    }
    PlayerEggman_UpdateSprite(p);
}

void PlayerEggman_StateRamRemote(PlayerActor *p)
{
    PlayerExtraBossState *eggmanData;
    u8 remoteTagState;

    eggmanData = p->moveScratch.bossData;
    PlayerExtraBoss_FollowCameraWrap(p);
    PlayerExtraBoss_MoveWithScroll(p);
    PlayerExtraBoss_ClampToScreen(p);
    remoteTagState = p->rotation;
    if (remoteTagState == 0) {
        eggmanData->eggmobile.isAttacking = remoteTagState;
        PlayerState_AssignHandler(p, PlayerEggman_StateFlyingRemote);
    }
    PlayerEggman_UpdateSprite(p);
}

s32 Player_ProbeTerrain(s16 direction, PlayerActor *p, u8 *outAngle, u32 *outFarDist)
{
    u8 scratchAngle;
    u32 scratchFarDist;
    s32 dist;
    u16 dirIndex;
    u16 probeDir;
    s32 angleValue;

    dirIndex = direction;
    if (outAngle == NULL) {
        outAngle = &scratchAngle;
    }
    if (outFarDist == NULL) {
        outFarDist = &scratchFarDist;
    }
    if ((dirIndex != 2) && Player_TryRunOnWater(p)) {
        *outAngle = 0;
        *outFarDist = 0;
        p->qSpeedGround = p->qSpeedAirX;

        if (p->moveState & MOVE_FLAG_SPINNING) {
            PlayerState_AssignHandler(p, Player_EnterRoll);
        } else {
            PlayerState_AssignHandler(p, Player_EnterIdle);
        }
        return 0;
    }
    switch (dirIndex) {
        case 0:
            probeDir = 0;
            dist = Player_ProbeTerrainRaw(probeDir, p, outAngle, outFarDist);
            break;
        case 1:
            probeDir = 1;
            dist = Player_ProbeTerrainRaw(probeDir, p, outAngle, outFarDist);
            break;
        case 2:
            probeDir = 2;
            dist = Player_ProbeTerrainRaw(probeDir, p, outAngle, outFarDist);
            break;
        case 3:
            probeDir = 3;
            dist = Player_ProbeTerrainRaw(probeDir, p, outAngle, outFarDist);
            break;
        default:
            return 0;
    }

    angleValue = *outAngle;
    if (1 & angleValue) {
        *outAngle = 0;
    } else if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
        s32 v = (0 - 128) - angleValue;
        *outAngle = v;
    }
    return dist;
}

s32 Player_ProbeTerrainRaw(u16 direction, PlayerActor *p, u8 *outAngle, u32 *outFarDist)
{
    u8 scratchAngle;
    u8 angleA;
    u8 angleB;
    u32 scratchFarDist;
    s32 unusedWord;
    s32 nearDist;
    s32 distA;
    s32 distB;
    s16 worldX;
    s16 worldY;
    u32 scanLayer;

    if (outAngle == NULL) {
        outAngle = &scratchAngle;
    }
    if (outFarDist == NULL) {
        outFarDist = &scratchFarDist;
    }
    worldX = I(p->qWorldX);
    worldY = I(p->qWorldY);
    switch (direction) {
        case 0: {
            s32 px, px2, py, py2;
            s32 tempX = worldX - 2;
            px = tempX - p->spriteOffsetX;
            py = worldY - p->spriteOffsetY;
            scanLayer = p->layer;
            if (p->qSpeedAirY < Q(3)) {
                scanLayer |= 0x80;
            }
            distA = Terrain_ScanSurfaceDistance(px, py, scanLayer, -8, &angleA, Terrain_ProbeTileAngleAlongX);

            px2 = tempX - p->spriteOffsetX;
            py2 = worldY + p->spriteOffsetY;
            scanLayer = p->layer;
            if (p->qSpeedAirY < Q(3)) {
                scanLayer |= 0x80;
            }
            distB = Terrain_ScanSurfaceDistance(px2, py2, scanLayer, -8, &angleB, Terrain_ProbeTileAngleAlongX);
            break;
        }
        case 1: {
            s32 py, px, py2, px2;
            s32 tempX = worldX + 2;
            px = tempX + p->spriteOffsetX;
            py = worldY - p->spriteOffsetY;
            scanLayer = p->layer;
            if (p->qSpeedAirY < Q(3)) {
                scanLayer |= 0x80;
            }
            distA = Terrain_ScanSurfaceDistance(px, py, scanLayer, +8, &angleA, Terrain_ProbeTileAngleAlongX);

            px2 = tempX + p->spriteOffsetX;
            py2 = worldY + p->spriteOffsetY;
            scanLayer = p->layer;
            if (p->qSpeedAirY < Q(3)) {
                scanLayer |= 0x80;
            }
            distB = Terrain_ScanSurfaceDistance(px2, py2, scanLayer, +8, &angleB, Terrain_ProbeTileAngleAlongX);
            break;
        }
        case 2: {
            s32 py, px, py2, px2;
            py = worldY - p->spriteOffsetY;
            px = (worldX - 2);
            px -= p->spriteOffsetX;
            scanLayer = p->layer;
            if (p->qSpeedAirY < Q(3)) {
                scanLayer |= 0x80;
            }
            distA = Terrain_ScanSurfaceDistance(py, px, scanLayer, -8, &angleA, Terrain_ProbeTileAngleAlongY);

            py2 = worldY - p->spriteOffsetY;
            px2 = worldX + 2;
            px2 += p->spriteOffsetX;
            scanLayer = p->layer;
            if (p->qSpeedAirY < Q(3)) {
                scanLayer |= 0x80;
            }
            distB = Terrain_ScanSurfaceDistance(py2, px2, scanLayer, -8, &angleB, Terrain_ProbeTileAngleAlongY);
            break;
        }
        case 3: {
            s32 py, px, py2, px2;
            py = worldY + p->spriteOffsetY;
            px = (worldX - 2);
            px -= p->spriteOffsetX;
            scanLayer = p->layer;
            if (p->qSpeedAirY < 0) {
                scanLayer |= 0x80;
            }
            distA = Terrain_ScanSurfaceDistance(py, px, scanLayer, +8, &angleA, Terrain_ProbeTileAngleAlongY);

            py2 = worldY + p->spriteOffsetY;
            px2 = worldX + 2;
            px2 += p->spriteOffsetX;
            scanLayer = p->layer;
            if (p->qSpeedAirY < 0) {
                scanLayer |= 0x80;
            }

            distB = Terrain_ScanSurfaceDistance(py2, px2, scanLayer, +8, &angleB, Terrain_ProbeTileAngleAlongY);
            break;
        }
    }
    if (distA < distB) {
        nearDist = distA;
        *outAngle = angleA;
        *outFarDist = distB;
    } else {
        nearDist = distB;
        *outAngle = angleB;
        *outFarDist = distA;
    }
    return nearDist;
}

// NOTE: Basically identical to Player_ForceFollowGround()!
s16 Player_FollowGround(PlayerActor *p)
{
    s32 surfaceMode;
    u8 unusedByte;
    s8 angle = 0;

    if (MOVE_FLAG_ON_ENTITY & p->moveState) {
        p->identityBits.sensorRotationB = 0;
        p->identityBits.sensorRotationA = 0;
    } else {
        angle = p->rotation;
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            angle = ((s32)(0 - ((angle << 0x18) + 0x40000000)) >> 0x18) - 0x40;
        }

        if (angle + 0x20 > 0) {
            if (angle <= 0) {
                angle += 0x20;
            } else {
                angle += 0x1F;
            }
        } else if (angle > 0) {
            angle += 0x20;
        } else {
            angle += 0x1F;
        }

        switch ((u8)angle >> 6) {
            case 0:
                surfaceMode = 0;
                break;
            case 1:
                surfaceMode = 2;
                break;
            case 2:
                surfaceMode = 1;
                break;
            case 3:
                surfaceMode = 3;
                break;
            default:
                goto ret0;
        }

        return Player_SnapToSurface(surfaceMode, p);
    }
    {
    ret0:
        return 0;
    }
}

// NOTE: Basically identical to Player_FollowGround()!
s16 Player_ForceFollowGround(PlayerActor *p)
{
    s32 surfaceMode;
    u8 unusedByte;
    s8 angle = 0;

    if (MOVE_FLAG_ON_ENTITY & p->moveState) {
        p->identityBits.sensorRotationB = 0;
        p->identityBits.sensorRotationA = 0;
    } else {
        angle = p->rotation;
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            angle = ((s32)(0 - ((angle << 0x18) + 0x40000000)) >> 0x18) - 0x40;
        }

        if (angle + 0x20 > 0) {
            if (angle <= 0) {
                angle += 0x20;
            } else {
                angle += 0x1F;
            }
        } else if (angle > 0) {
            angle += 0x20;
        } else {
            angle += 0x1F;
        }

        switch ((u8)angle >> 6) {
            case 0:
                surfaceMode = 0;
                break;
            case 1:
                surfaceMode = 2;
                break;
            case 2:
                surfaceMode = 1;
                break;
            case 3:
                surfaceMode = 3;
                break;
            default:
                goto ret0;
        }

        return Player_ForceSnapToSurface(surfaceMode, p);
    }
    {
    ret0:
        return 0;
    }
}

u16 Player_TryRunOnWater(PlayerActor *p)
{
    s16 surfaceY;
    s16 alignedY;
    u32 mask;

    if (gCameraState.waterVisible == 0) {
        return 0U;
    }
    alignedY = I(p->qWorldY);
    Water_ContainsPoint(I(p->qWorldX), (p->spriteOffsetY + I(p->qWorldY)), &surfaceY);
    mask = ~3;
    alignedY = (u16)alignedY & mask;
    surfaceY = (surfaceY - p->spriteOffsetY) & mask;
    if ((alignedY == surfaceY) && (p->qSpeedAirY >= 0)) {
        if ((u8)(p->rotation + 24) <= 48) {
            if ((!(p->moveState & MOVE_FLAG_IN_AIR) && (ABS(p->qSpeedGround) >= Q(4)))
                || ((p->moveState & MOVE_FLAG_IN_AIR) && ((ABS(p->qSpeedAirX) >= Q(4)) && (ABS(p->qSpeedAirY) <= Q(1.5))))) {
                Player_SnapToSurface(0, p);
                if (p->qWorldY >= Q(surfaceY)) {
                    if (!(p->moveState & MOVE_FLAG_ON_WATER_SURFACE)) {
                        p->moveState = p->moveState | MOVE_FLAG_ON_WATER_SURFACE;
                        PlayerFx_StartWaterRunSpray(p);
                        PlayerSfx_Start(p, SFX_PLAYER_LOOP_STOP);
                    }
                    PlayerSfx_StartOrKeep(p, SFX_PLAYER_LOOP_STOP);
                    p->qWorldY = Q(surfaceY);
                    p->rotation = 0;
                    p->moveState &= ~MOVE_FLAG_IN_AIR;
                    return 1U;
                }
                if (p->moveState & MOVE_FLAG_ON_WATER_SURFACE) {
                    PlayerSfx_Stop(p, SFX_PLAYER_LOOP_STOP);
                }

                p->moveState &= ~MOVE_FLAG_ON_WATER_SURFACE;
                return 0;
            }
        }
    }

    if ((alignedY >= surfaceY) && (alignedY <= (surfaceY + 8)) && ((0x180000 & p->teamAbilities) != 0)) {
        if (p->moveState & MOVE_FLAG_IN_AIR) {
            if (p->teamAbilities & 0x80000) {
                PlayerState_AssignHandler(p, PlayerCream_StartWaterFloat);
            } else {
                PlayerState_AssignHandler(p, PlayerKnuckles_StartWaterFloat);
            }
        }
        PlayerSfx_Stop(p, SFX_PLAYER_LOOP_STOP);
        p->moveState |= MOVE_FLAG_ON_WATER_SURFACE;
        p->moveState &= ~MOVE_FLAG_IN_AIR;
        return 0U;
    } else {
        if (MOVE_FLAG_ON_WATER_SURFACE & p->moveState) {
            p->moveState &= ~MOVE_FLAG_ON_WATER_SURFACE;
            PlayerSfx_Stop(p, SFX_PLAYER_LOOP_STOP);
        }

        return 0U;
    }
}

s16 Player_SnapToSurface(s16 surfaceMode, PlayerActor *p)
{
    s32 qPosX;
    s32 qPosY;
    s32 scanLayer;
    s32 distA;
    s32 qSpeed;
    s32 snapLimit;
    s32 nearDist;
    s32 distB;
    u8 hitAngle;
    u8 newAngle;
    s32 scanPos;
    s32 crossPos;
    s32 pixelX;
    s32 pixelY;
    qPosX = p->qWorldX;
    qPosY = p->qWorldY;
    scanLayer = (s32)p->layer;
    nearDist = +2;
    switch (surfaceMode) {
        case 0:
            pixelY = I(qPosY);
            scanPos = pixelY + p->spriteOffsetY;
            pixelX = I(qPosX);
            crossPos = pixelX - 2;
            crossPos -= p->spriteOffsetX;
            distA = Terrain_ScanSurfaceDistance(scanPos, crossPos, scanLayer, 8, &p->identityBits.sensorRotationA, Terrain_ProbeTileAngleAlongY);
            distB = Terrain_ScanSurfaceDistance(pixelY + p->spriteOffsetY, (pixelX += 2) + p->spriteOffsetX, scanLayer, 8, &p->identityBits.sensorRotationB,
                                            Terrain_ProbeTileAngleAlongY);
            break;

        case 1:
            distA = Terrain_ScanSurfaceDistance(I(qPosY) - p->spriteOffsetY, ((+(I(qPosX) & 0xFFFFFFFFFFFFFFFF)) + 2) + p->spriteOffsetX, scanLayer, -8,
                                          &p->identityBits.sensorRotationA, Terrain_ProbeTileAngleAlongY);
            distB = Terrain_ScanSurfaceDistance(I(qPosY) - p->spriteOffsetY, ((-2) - p->spriteOffsetX) + I(qPosX), scanLayer, -8, &p->identityBits.sensorRotationB,
                                            Terrain_ProbeTileAngleAlongY);
            break;

        case 2:
            distA = Terrain_ScanSurfaceDistance(I(qPosX) - p->spriteOffsetY, ((-2) - p->spriteOffsetX) + I(qPosY), scanLayer, -8, &p->identityBits.sensorRotationA,
                                          Terrain_ProbeTileAngleAlongX);
            distB = Terrain_ScanSurfaceDistance(I(qPosX) - p->spriteOffsetY, (nearDist + I(qPosY)) + p->spriteOffsetX, scanLayer, -8, &p->identityBits.sensorRotationB,
                                            Terrain_ProbeTileAngleAlongX);
            break;

        case 3:
            distA = Terrain_ScanSurfaceDistance(I(qPosX) + p->spriteOffsetY, (nearDist + I(qPosY)) + p->spriteOffsetX, scanLayer, 8, &p->identityBits.sensorRotationA,
                                          Terrain_ProbeTileAngleAlongX);
            distB = Terrain_ScanSurfaceDistance(I(qPosX) + p->spriteOffsetY, ((-2) - p->spriteOffsetX) + I(qPosY), scanLayer, 8, &p->identityBits.sensorRotationB,
                                            Terrain_ProbeTileAngleAlongX);
            break;

        default:
            return 0;
    }

    nearDist = distB;
    if (nearDist > distA) {
        nearDist = distA;
    }
    if (nearDist != 0) {
        if (nearDist < 0) {
            if (nearDist >= (-14)) {
                switch (surfaceMode) {
                    case 0:
                        qPosY += Q(nearDist);
                        break;

                    case 1:
                        qPosY -= Q(nearDist);
                        break;

                    case 2:
                        qPosX -= Q(nearDist);
                        break;

                    case 3:
                        qPosX += Q(nearDist);
                        break;
                }

            } else {
                return 0;
            }
        } else {
            if (!(surfaceMode & 2)) {
                qSpeed = p->qSpeedAirX;
            } else {
                qSpeed = p->qSpeedAirY;
            }
            snapLimit = I(ABS(qSpeed)) + 3;
            if (snapLimit > 11) {
                snapLimit = 11;
            }
            if (nearDist <= snapLimit) {
                switch (surfaceMode) {
                    case 0:
                        qPosY += Q(nearDist);
                        break;

                    case 1:
                        qPosY -= Q(nearDist);
                        break;

                    case 2:
                        qPosX -= Q(nearDist);
                        break;

                    case 3:
                        qPosX += Q(nearDist);
                        break;
                }

            } else {
                return 1;
            }
        }
    }
block_43:
    if (distA < distB) {
        hitAngle = p->identityBits.sensorRotationA;
    } else {
        hitAngle = p->identityBits.sensorRotationB;
    }

    newAngle = hitAngle;
    if (!(((s16)surfaceMode) & 2)) {
        p->qWorldY = qPosY;
    } else {
        p->qWorldX = qPosX;
    }
    if (!(1 & newAngle)) {
        p->rotation = newAngle;
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            newAngle = p->rotation;
            newAngle = ((u32)(0 - ((newAngle + 0x40) << 0x18))) >> 0x18;
            p->rotation = newAngle - 0x40;
        }
    }
    return 0;
}

s16 Player_ForceSnapToSurface(s16 surfaceMode, PlayerActor *p)
{
    s32 unusedMode;
    s32 qPosX;
    s32 qPosY;
    s32 distA;
    s32 nearDist;
    s32 distB;
    u8 scanLayer;
    u8 newAngle;
    u8 hitAngle;

    qPosX = p->qWorldX;
    qPosY = p->qWorldY;
    scanLayer = p->layer;
    unusedMode = (u16)surfaceMode;
    switch (surfaceMode) {
        case 0: {
            s32 isp10 = I(qPosY);
            s32 a = isp10 + p->spriteOffsetY;
            s32 ispC = I(qPosX);
            s32 b = ispC - 2;
            b -= p->spriteOffsetX;
            distA = Terrain_ScanSurfaceDistance(a, b, scanLayer, +8, &p->identityBits.sensorRotationA, Terrain_ProbeTileAngleAlongY);
            distB = Terrain_ScanSurfaceDistance(isp10 + p->spriteOffsetY, (ispC += 2) + p->spriteOffsetX, scanLayer, +8, &p->identityBits.sensorRotationB,
                                            Terrain_ProbeTileAngleAlongY);
        } break;
        case 1: {
            s32 isp10 = I(qPosY);
            s32 a = isp10 - p->spriteOffsetY;
            s32 ispC = I(qPosX);
            s32 b = ispC + 2;
            b += p->spriteOffsetX;
            distA = Terrain_ScanSurfaceDistance(a, b, scanLayer, -8, &p->identityBits.sensorRotationA, Terrain_ProbeTileAngleAlongY);
            distB = Terrain_ScanSurfaceDistance(isp10 - p->spriteOffsetY, (ispC -= 2) - p->spriteOffsetX, scanLayer, -8, &p->identityBits.sensorRotationB,
                                            Terrain_ProbeTileAngleAlongY);
        } break;
        case 2: {
            s32 ispC = I(qPosX);
            s32 a = ispC - p->spriteOffsetY;
            s32 isp10 = I(qPosY);
            s32 b = isp10 - 2;
            b -= p->spriteOffsetX;
            distA = Terrain_ScanSurfaceDistance(a, b, scanLayer, -8, &p->identityBits.sensorRotationA, Terrain_ProbeTileAngleAlongX);
            distB = Terrain_ScanSurfaceDistance(ispC - p->spriteOffsetY, (isp10 += 2) + p->spriteOffsetX, scanLayer, -8, &p->identityBits.sensorRotationB,
                                            Terrain_ProbeTileAngleAlongX);
        } break;
        case 3: {
            s32 ispC = I(qPosX);
            s32 a = ispC + p->spriteOffsetY;
            s32 isp10 = I(qPosY);
            s32 b = isp10 + 2;
            b += p->spriteOffsetX;
            distA = Terrain_ScanSurfaceDistance(a, b, scanLayer, +8, &p->identityBits.sensorRotationA, Terrain_ProbeTileAngleAlongX);
            distB = Terrain_ScanSurfaceDistance(ispC + p->spriteOffsetY, (isp10 -= 2) - p->spriteOffsetX, scanLayer, +8, &p->identityBits.sensorRotationB,
                                            Terrain_ProbeTileAngleAlongX);
        } break;
    }

    nearDist = distB;

    if (nearDist > distA) {
        nearDist = distA;
    }
    if (nearDist != 0) {
        switch (surfaceMode) {
            case 0:
                qPosY += Q(nearDist);
                break;
            case 1:
                qPosY -= Q(nearDist);
                break;
            case 2:
                qPosX -= Q(nearDist);
                break;
            case 3:
                qPosX += Q(nearDist);
                break;
        }
    }

    if (distA < distB) {
        hitAngle = p->identityBits.sensorRotationA;
    } else {
        hitAngle = p->identityBits.sensorRotationB;
    }
    newAngle = hitAngle;

    if (!(surfaceMode & 2)) {
        p->qWorldY = qPosY;
    } else {
        p->qWorldX = qPosX;
    }
    if (!(1 & newAngle)) {
        p->rotation = newAngle;
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            newAngle = p->rotation;
            newAngle = ((u32)(0 - ((newAngle + 0x40) << 0x18)) >> 0x18);
            p->rotation = newAngle - 0x40;
        }
    }
    return 0;
}

#ifdef NON_MATCHING
// TODO: Fake-match
#endif
s32 Player_ProbeTerrainAtAngle(u8 dirAngle, PlayerActor *p)
{
    s32 worldY;
    s32 worldX;
    s32 shiftedAngle;
#ifndef NON_MATCHING
    register s32 signedAngle asm("r3");
    register u32 val asm("r2");
#else
    s32 signedAngle;
    u8 val;
#endif

    worldX = I(p->qWorldX);
    worldY = I(p->qWorldY);
    p->identityBits.sensorRotationB = dirAngle;
#ifndef NON_MATCHING
    shiftedAngle = dirAngle << 24;
    signedAngle = shiftedAngle >> 24;
    {
        register u32 tmp asm("r0") = (u32)shiftedAngle >> 24;
        p->identityBits.sensorRotationA = tmp;
    }
#else
    signedAngle = (s8)dirAngle;
    p->identityBits.sensorRotationA = signedAngle;
#endif
    shiftedAngle = ((dirAngle + 0x20) << 24);
    if (((shiftedAngle > 0) && (signedAngle > 0)) || ((shiftedAngle <= 0) && (signedAngle <= 0))) {
        shiftedAngle = ((dirAngle + 0x1F) << 24);
    }
    val = (u32)shiftedAngle >> 24;
#ifndef NON_MATCHING
    asm("" : "+r"(val));
#endif

    switch ((s32)(val >> 6)) {
        case 0: {
            s32 p0 = +2 + worldY;
            return Terrain_ScanSurfaceDistance(p0 + p->spriteOffsetX, worldX, p->layer, +8, NULL, Terrain_ProbeTileAngleAlongY);
        } break;

        case 2: {
            s32 p0 = -2 + worldY;
            return Terrain_ScanSurfaceDistance(p0 - p->spriteOffsetX, worldX, p->layer, -8, NULL, Terrain_ProbeTileAngleAlongY);
        } break;

        case 1: {
            s32 p0 = -2 + worldX;
            return Terrain_ScanSurfaceDistance(p0 - p->spriteOffsetX, worldY, p->layer, -8, NULL, Terrain_ProbeTileAngleAlongX);
        } break;

        case 3: {
            s32 p0 = worldX + 2;
            return Terrain_ScanSurfaceDistance(p0 + p->spriteOffsetX, worldY, p->layer, +8, NULL, Terrain_ProbeTileAngleAlongX);
        } break;
        default:
            return 0;
    }
}

// TODO: Fake-match!
void Player_AirCollideMovingDown(PlayerActor *p)
{
    s8 hitAngle;
    u32 farDist;
    u32 *farDistPtr;
    s32 slopeBit;
    s32 scratchValue;
    s32 leftDist;
    s32 floorDist;
    s32 probeDown;
    s32 dist;
    s8 *unusedPtr;
    s32 unusedWord;
    u8 landAngle;
#ifndef NON_MATCHING
    register s32 scanValue asm("r0");
    register s32 rightX asm("r3");
    register s32 baseLayer asm("r5");
#else
    s32 scanValue;
    s32 rightX;
    s32 baseLayer;
#endif
    u8 leftLayer;
    u8 rightLayer;
    s32 worldX, worldY;

    baseLayer = p->layer;
    worldX = -3 - p->spriteOffsetX + I(p->qWorldX);
    worldY = I(p->qWorldY);
    leftLayer = baseLayer;
    if (p->qSpeedAirY < Q(3)) {
        leftLayer = 0x80;
        leftLayer |= baseLayer;
    }
    leftDist = Terrain_ScanSurfaceDistance(worldX, worldY, leftLayer, -8, NULL, Terrain_ProbeTileAngleAlongX);
    dist = leftDist;
    if (dist <= 0) {
        p->qWorldX -= Q(dist);
        p->qSpeedAirX = 0;
    }
    scanValue = I(p->qWorldX);
    scanValue += 3;
    scratchValue = p->spriteOffsetX;
    rightX = scanValue + scratchValue;
    worldY = I(p->qWorldY);
    rightLayer = baseLayer;
    if ((s32)p->qSpeedAirY < Q(3)) {
        rightLayer |= 0x80;
    }
    scanValue = Terrain_ScanSurfaceDistance(rightX, worldY, (s32)rightLayer, 8, NULL, Terrain_ProbeTileAngleAlongX);
    dist = scanValue;
    if (dist <= 0) {
        p->qWorldX += Q(dist);
        p->qSpeedAirX = 0;
    }
    farDistPtr = &farDist;
    probeDown = 1;
    if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
        probeDown = 0;
    }
    if (probeDown == 0) {
        floorDist = Player_ProbeTerrain(2, p, (u8 *)&hitAngle, farDistPtr);
    } else {
        floorDist = Player_ProbeTerrain(3, p, (u8 *)&hitAngle, farDistPtr);
    }
    dist = floorDist;
    if (dist < 0) {
        p->rotation = hitAngle;
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            dist = -dist;
        }
        p->qWorldY += dist << 8;
        Player_EnterGroundState(p);
        landAngle = hitAngle;
        if ((landAngle + 0x20) & 0x40) {
            p->qSpeedAirX = 0;
            if ((s32)p->qSpeedAirY > Q(11.8125)) {
                p->qSpeedAirY = Q(11.8125);
            }
            goto block_22;
        }
        slopeBit = (landAngle + 0x10) & 0x20;
        if (slopeBit == 0) {
            p->qSpeedAirY = 0;
            p->qSpeedGround = p->qSpeedAirX;
        } else {
            p->qSpeedAirY >>= 1;
        block_22:
            scratchValue = ABS(p->qSpeedAirY);
            p->qSpeedGround = scratchValue;
            if (hitAngle < 0) {
                p->qSpeedGround = -scratchValue;
            }
        }
    }
}

void Player_AirCollideMovingUp(PlayerActor *p)
{
    u8 hitAngle;
    u32 farDist;
    u32 *farDistPtr;
    s32 verticalOnly;
    s32 ceilingDist;
    s32 dist;
    u8 landAngle;
    u32 layer;
    s32 worldX, worldY;
    s32 worldX2, worldY2;
    u32 leftLayer;
    u32 rightLayer;

    layer = p->layer;
    verticalOnly = p->moveState & MOVE_FLAG_NO_WALL_COLLISION;
    if (verticalOnly != 0) {
        Player_AirCollideFloorAndCeiling(p);
        return;
    }

    {
        s32 tmp = I(p->qWorldX);
        tmp -= 3;
        worldX = tmp - p->spriteOffsetX;
    }
    worldY = I(p->qWorldY);
    leftLayer = layer;
    if (p->qSpeedAirY < Q(3)) {
        leftLayer = 0x80 | layer;
    }
    dist = Terrain_ScanSurfaceDistance(worldX, worldY, leftLayer, -8, NULL, Terrain_ProbeTileAngleAlongX);
    if (dist <= 0) {
        p->qWorldX -= Q(dist);
        p->qSpeedAirX = Q(0);
    }
    {
        s32 tmp = I(p->qWorldX);
        tmp += 3;
        worldX2 = tmp + p->spriteOffsetX;
    }
    worldY2 = I(p->qWorldY);
    rightLayer = layer;
    if (p->qSpeedAirY < Q(3)) {
        rightLayer |= 0x80;
    }
    dist = Terrain_ScanSurfaceDistance(worldX2, worldY2, rightLayer, 8, NULL, Terrain_ProbeTileAngleAlongX);
    if (dist <= 0) {
        p->qWorldX += Q(dist);
        p->qSpeedAirX = Q(0);
    }
    farDistPtr = &farDist;
    if (!(p->moveState & MOVE_FLAG_GRAVITY_FLIPPED)) {
        ceilingDist = Player_ProbeTerrain(2, p, &hitAngle, farDistPtr);
    } else {
        ceilingDist = Player_ProbeTerrain(3, p, &hitAngle, farDistPtr);
    }
    dist = ceilingDist;
    if (dist <= 0) {
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            dist = 0 - dist;
        }
        p->qWorldY -= dist << 8;
        landAngle = hitAngle;
        if (((landAngle + 0x20) & 0x40) && ((s32)((s8)hitAngle - 0x40) > 0)) {
            p->rotation = landAngle;
            Player_EnterGroundState(p);
            p->qSpeedGround = ABS(p->qSpeedAirY);
            return;
        }
        p->qSpeedAirY = 0;
    }
}

void Player_AirCollideMovingLeft(PlayerActor *p)
{
    u8 hitAngle;
    u32 farDist;
    u32 *farDistPtr;
    s32 ceilingDist;
    s32 floorDist;
    s32 dist;
    s32 probeDown;
    s32 floorGap;
    u32 layer;
    u32 scanLayer;
    u32 moveState;

    layer = p->layer;
    moveState = p->moveState & MOVE_FLAG_GRAVITY_FLIPPED;
    if (moveState != 0) {
        s32 x;
        {
            s32 tmp = I(p->qWorldX);
            tmp -= 3;
            x = tmp - p->spriteOffsetX;
        }
        dist = Terrain_ScanSurfaceDistance(x, I(p->qWorldY), layer, -8, NULL, Terrain_ProbeTileAngleAlongX);
    } else {
        s32 x;
        s32 y;
        {
            s32 tmp = I(p->qWorldX);
            tmp -= 3;
            x = tmp - p->spriteOffsetX;
        }
        y = I(p->qWorldY);
        scanLayer = layer;
        if (p->qSpeedAirY < Q(3)) {
            scanLayer |= 0x80;
        }
        dist = Terrain_ScanSurfaceDistance(x, y, scanLayer, -8, NULL, Terrain_ProbeTileAngleAlongX);
    }
    if (dist <= 0) {
        p->qWorldX -= Q(dist);
        p->qSpeedAirX = 0;
        p->qSpeedGround = p->qSpeedAirY;
    }

    if ((moveState = p->moveState & MOVE_FLAG_GRAVITY_FLIPPED), farDistPtr = &farDist, moveState == 0) {
        ceilingDist = Player_ProbeTerrain(2, p, &hitAngle, farDistPtr);
    } else {
        ceilingDist = Player_ProbeTerrain(3, p, &hitAngle, farDistPtr);
    }
    dist = ceilingDist;
    if (dist <= 0) {
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            dist = -dist;
        }
        p->qWorldY -= Q(dist);
        if (p->qSpeedAirY < 0) {
            p->qSpeedAirY = 0;
        }
    } else if (p->qSpeedAirY >= 0) {
        u32 *farDistPtr2 = &farDist;
        probeDown = 1;
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            probeDown = 0;
        }
        if (probeDown == 0) {
            floorDist = Player_ProbeTerrain(2, p, &hitAngle, farDistPtr2);
        } else {
            floorDist = Player_ProbeTerrain(3, p, &hitAngle, farDistPtr2);
        }
        floorGap = floorDist;
        if (floorGap <= 0) {
            if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                floorGap = 0 - floorGap;
            }
            p->qWorldY += floorGap << 8;
            p->rotation = hitAngle;
            Player_EnterGroundState(p);
            p->qSpeedAirY = 0;
            p->qSpeedGround = p->qSpeedAirX;
        }
    }
}

void Player_AirCollideMovingRight(PlayerActor *p)
{
    u8 hitAngle;
    u32 farDist;
    u32 *farDistPtr;
    s32 ceilingDist;
    s32 floorDist;
    s32 dist;
    s32 probeDown;
    s32 floorGap;
    u32 layer;
    u32 scanLayer;
    u32 moveState;

    layer = p->layer;
    moveState = p->moveState & MOVE_FLAG_GRAVITY_FLIPPED;
    if (moveState != 0) {
        s32 x;
        {
            s32 tmp = I(p->qWorldX);
            tmp += 3;
            x = tmp + p->spriteOffsetX;
        }
        dist = Terrain_ScanSurfaceDistance(x, I(p->qWorldY), layer, +8, NULL, Terrain_ProbeTileAngleAlongX);
    } else {
        s32 x;
        s32 y;
        {
            s32 tmp = I(p->qWorldX);
            tmp += 3;
            x = tmp + p->spriteOffsetX;
        }
        y = I(p->qWorldY);
        scanLayer = layer;
        if (p->qSpeedAirY < Q(3)) {
            scanLayer |= 0x80;
        }
        dist = Terrain_ScanSurfaceDistance(x, y, scanLayer, +8, NULL, Terrain_ProbeTileAngleAlongX);
    }
    if (dist <= 0) {
        p->qWorldX += Q(dist);
        p->qSpeedAirX = 0;
        p->qSpeedGround = p->qSpeedAirY;
    }

    if ((moveState = p->moveState & MOVE_FLAG_GRAVITY_FLIPPED), farDistPtr = &farDist, moveState == 0) {
        ceilingDist = Player_ProbeTerrain(2, p, &hitAngle, farDistPtr);
    } else {
        ceilingDist = Player_ProbeTerrain(3, p, &hitAngle, farDistPtr);
    }
    dist = ceilingDist;
    if (dist <= 0) {
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            dist = -dist;
        }
        p->qWorldY -= Q(dist);
        if (p->qSpeedAirY < 0) {
            p->qSpeedAirY = 0;
        }
    } else if (p->qSpeedAirY >= 0) {
        u32 *farDistPtr2 = &farDist;
        probeDown = 1;
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            probeDown = 0;
        }
        if (probeDown == 0) {
            floorDist = Player_ProbeTerrain(2, p, &hitAngle, farDistPtr2);
        } else {
            floorDist = Player_ProbeTerrain(3, p, &hitAngle, farDistPtr2);
        }
        floorGap = floorDist;
        if (floorGap <= 0) {
            if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                floorGap = 0 - floorGap;
            }
            p->qWorldY += floorGap << 8;
            p->rotation = hitAngle;
            Player_EnterGroundState(p);
            p->qSpeedAirY = 0;
            p->qSpeedGround = p->qSpeedAirX;
        }
    }
}

s32 Player_ProbeCrushCeiling(PlayerActor *p)
{
    s32 qSavedX;
    s32 qSavedY;
    s32 qSavedSpeedX;
    s32 qSavedSpeedY;
    s32 res;
    u32 layer = p->layer;
    u32 leftScanLayer;
    u32 rightScanLayer;
    s32 worldX, worldY;
    s32 worldX2, worldY2;

    qSavedX = p->qWorldX;
    qSavedY = p->qWorldY;
    qSavedSpeedX = p->qSpeedAirX;
    qSavedSpeedY = p->qSpeedAirY;
    {
        s32 tmp = I(qSavedX);
        tmp -= 3;
        worldX = tmp - p->spriteOffsetX;
    }
    worldY = I(qSavedY);
    leftScanLayer = layer;
    if (p->qSpeedAirY < Q(3)) {
        leftScanLayer = 0x80 | layer;
    }
    res = Terrain_ScanSurfaceDistance(worldX, worldY, leftScanLayer, -8, NULL, Terrain_ProbeTileAngleAlongX);
    if (res <= 0) {
        p->qWorldX -= Q(res);
    }
    {
        s32 tmp = I(p->qWorldX);
        tmp += 3;
        worldX2 = tmp + p->spriteOffsetX;
    }
    worldY2 = I(p->qWorldY);
    rightScanLayer = layer;
    if (p->qSpeedAirY < Q(3)) {
        rightScanLayer |= 0x80;
    }
    res = Terrain_ScanSurfaceDistance(worldX2, worldY2, rightScanLayer, 8, NULL, Terrain_ProbeTileAngleAlongX);
    if (res <= 0) {
        p->qWorldX += Q(res);
    }
    if (!(p->moveState & MOVE_FLAG_GRAVITY_FLIPPED)) {
        res = Player_ProbeTerrain(2, p, NULL, NULL);
    } else {
        res = Player_ProbeTerrain(3, p, NULL, NULL);
    }
    p->qWorldX = qSavedX;
    p->qWorldY = qSavedY;
    p->qSpeedAirX = qSavedSpeedX;
    p->qSpeedAirY = qSavedSpeedY;
    return res;
}

s32 Player_ProbeCrushFloor(PlayerActor *p)
{
    s32 qSavedX;
    s32 qSavedY;
    s32 qSavedSpeedX;
    s32 qSavedSpeedY;
    s32 res;
    u32 layer = p->layer;
    u32 leftScanLayer;
    u32 rightScanLayer;
    s32 worldX, worldY;
    s32 worldX2, worldY2;
    s32 isUpright;

    qSavedX = p->qWorldX;
    qSavedY = p->qWorldY;
    qSavedSpeedX = p->qSpeedAirX;
    qSavedSpeedY = p->qSpeedAirY;
    {
        s32 tmp = I(qSavedX);
        tmp -= 3;
        worldX = tmp - p->spriteOffsetX;
    }
    worldY = I(qSavedY);
    leftScanLayer = layer;
    if (p->qSpeedAirY < Q(3)) {
        leftScanLayer = 0x80 | layer;
    }
    res = Terrain_ScanSurfaceDistance(worldX, worldY, leftScanLayer, -8, NULL, Terrain_ProbeTileAngleAlongX);
    if (res <= 0) {
        p->qWorldX -= Q(res);
    }
    {
        s32 tmp = I(p->qWorldX);
        tmp += 3;
        worldX2 = tmp + p->spriteOffsetX;
    }
    worldY2 = I(p->qWorldY);
    rightScanLayer = layer;
    if (p->qSpeedAirY < Q(3)) {
        rightScanLayer |= 0x80;
    }
    res = Terrain_ScanSurfaceDistance(worldX2, worldY2, rightScanLayer, 8, NULL, Terrain_ProbeTileAngleAlongX);
    if (res <= 0) {
        p->qWorldX += Q(res);
    }

    isUpright = TRUE;
    if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
        isUpright = FALSE;
    }
    if (!isUpright) {
        res = Player_ProbeTerrain(2, p, NULL, NULL);
    } else {
        isUpright = FALSE;
        res = Player_ProbeTerrain(3, p, NULL, NULL);
    }
    p->qWorldX = qSavedX;
    p->qWorldY = qSavedY;
    p->qSpeedAirX = qSavedSpeedX;
    p->qSpeedAirY = qSavedSpeedY;
    return res;
}

s32 Player_ProbeCrushLeftWall(PlayerActor *p)
{
    s32 qSavedX;
    s32 qSavedY;
    s32 qSavedSpeedX;
    s32 qSavedSpeedY;
    s32 res;
    u32 layer = p->layer;
    u32 upScanLayer;
    u32 downScanLayer;
    s32 worldX, worldY;
    s32 worldX2, worldY2;

    qSavedX = p->qWorldX;
    qSavedY = p->qWorldY;
    qSavedSpeedX = p->qSpeedAirX;
    qSavedSpeedY = p->qSpeedAirY;

    {
        s32 tmp = I(qSavedY);
        tmp -= 3;
        worldX = tmp - p->spriteOffsetY;
    }
    worldY = I(qSavedX);
    upScanLayer = layer;
    if (p->qSpeedAirY < Q(3)) {
        upScanLayer = 0x80 | layer;
    }
    res = Terrain_ScanSurfaceDistance(worldX, worldY, upScanLayer, -8, NULL, Terrain_ProbeTileAngleAlongY);
    if (res <= 0) {
        p->qWorldY -= Q(res);
    }

    {
        s32 tmp = I(p->qWorldY);
        tmp += 3;
        worldX2 = tmp + p->spriteOffsetY;
    }
    worldY2 = I(p->qWorldX);
    downScanLayer = layer;
    if (p->qSpeedAirY < Q(0)) {
        downScanLayer |= 0x80;
    }
    res = Terrain_ScanSurfaceDistance(worldX2, worldY2, downScanLayer, 8, NULL, Terrain_ProbeTileAngleAlongY);
    if (res <= 0) {
        p->qWorldY += Q(res);
    }

    res = Player_ProbeTerrain(0, p, NULL, NULL);
    p->qWorldX = qSavedX;
    p->qWorldY = qSavedY;
    p->qSpeedAirX = qSavedSpeedX;
    p->qSpeedAirY = qSavedSpeedY;
    return res;
}

s32 Player_ProbeCrushRightWall(PlayerActor *p)
{
    s32 qSavedX;
    s32 qSavedY;
    s32 qSavedSpeedX;
    s32 qSavedSpeedY;
    s32 res;
    u32 layer = p->layer;
    u32 upScanLayer;
    u32 downScanLayer;
    s32 worldX, worldY;
    s32 worldX2, worldY2;

    qSavedX = p->qWorldX;
    qSavedY = p->qWorldY;
    qSavedSpeedX = p->qSpeedAirX;
    qSavedSpeedY = p->qSpeedAirY;

    {
        s32 tmp = I(qSavedY);
        tmp -= 3;
        worldX = tmp - p->spriteOffsetY;
    }
    worldY = I(qSavedX);
    upScanLayer = layer;
    if (p->qSpeedAirY < Q(3)) {
        upScanLayer = 0x80 | layer;
    }
    res = Terrain_ScanSurfaceDistance(worldX, worldY, upScanLayer, -8, NULL, Terrain_ProbeTileAngleAlongY);
    if (res <= 0) {
        p->qWorldY -= Q(res);
    }

    {
        s32 tmp = I(p->qWorldY);
        tmp += 3;
        worldX2 = tmp + p->spriteOffsetY;
    }
    worldY2 = I(p->qWorldX);
    downScanLayer = layer;
    if (p->qSpeedAirY < Q(0)) {
        downScanLayer |= 0x80;
    }
    res = Terrain_ScanSurfaceDistance(worldX2, worldY2, downScanLayer, 8, NULL, Terrain_ProbeTileAngleAlongY);
    if (res <= 0) {
        p->qWorldY += Q(res);
    }

    res = Player_ProbeTerrain(1, p, NULL, NULL);
    p->qWorldX = qSavedX;
    p->qWorldY = qSavedY;
    p->qSpeedAirX = qSavedSpeedX;
    p->qSpeedAirY = qSavedSpeedY;
    return res;
}

// NOTE: Fake-match!
void Player_FlightCollideTerrain(PlayerActor *p)
{
    s16 qSpeedAirX = p->qSpeedAirX;
    s16 qSpeedAirY = p->qSpeedAirY;
    u16 zero = 0;

    if (p->moveState & MOVE_FLAG_ON_ENTITY) {
        p->moveScratch.scratchBytes[2] &= ~0x4;
        p->identityBits.sensorRotationB = zero;
        p->identityBits.sensorRotationA = zero;
        return;
    }

    zero = ArcTan2(qSpeedAirX, qSpeedAirY) >> 8;
    zero = zero;
    zero = ((zero - 0x20) & 0xC0);
    zero = zero >> 6;

    switch (zero) {
        case 0:
            Player_FlightCollideDescending(p);
            return;
        case 1:
            Player_FlightCollideLeftward(p);
            return;
        case 2:
            Player_FlightCollideAscending(p);
            return;
        case 3:
            Player_FlightCollideRightward(p);
            return;
    }
}

// NOTE: Fake-match!
void Player_FlightCollideDescending(PlayerActor *p)
{
    u8 surfaceAngle;
    u32 otherSensorDist;
    u32 *pSpC;
    s32 floorProbe;
    s32 isUpright;
    s32 floorDist;
    u8 probeLayer;
    s32 worldX, worldY;
    s32 worldX2, worldY2;
    s32 worldX3, worldY3;
#ifndef NON_MATCHING
    register s32 scanDist asm("r0");
    register s32 off asm("r2");
    register u32 baseLayer asm("r5") = p->layer;
#else
    s32 scanDist;
    s32 off;
    u32 baseLayer = p->layer;
#endif

    worldX = -3 - p->spriteOffsetX + I(p->qWorldX);
    worldY = I(p->qWorldY);

    probeLayer = baseLayer;
    if ((s32)p->qSpeedAirY <= 0x2FF) {
        probeLayer = 0x80;
        probeLayer |= baseLayer;
    }
    scanDist = Terrain_ScanSurfaceDistance(worldX, worldY, (s32)probeLayer, -8, NULL, Terrain_ProbeTileAngleAlongX);
    off = scanDist;
    if (off <= 0) {
        scanDist = Q(off);
        p->qWorldX -= scanDist;
        if ((s32)p->qSpeedAirX < 0) {
            p->moveScratch.scratchBytes[2] |= 0x40;
        }
        p->qSpeedAirX = 0;
    }

    worldX2 = I(p->qWorldX);
    worldX2 += 3;
    worldX3 = worldX2 + p->spriteOffsetX;
    worldY3 = I(p->qWorldY);

    probeLayer = baseLayer;
    if ((s32)p->qSpeedAirY <= 0x2FF) {
        probeLayer |= 0x80;
    }
    scanDist = Terrain_ScanSurfaceDistance(worldX3, worldY3, probeLayer, 8, NULL, Terrain_ProbeTileAngleAlongX);
    off = scanDist;
    if (off <= 0) {
        scanDist = Q(off);
        p->qWorldX += scanDist;
        if (p->qSpeedAirX > 0) {
            p->moveScratch.scratchBytes[2] |= 0x40;
        }
        p->qSpeedAirX = 0;
    }
    pSpC = &otherSensorDist;
    isUpright = 1;
    if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
        isUpright = 0;
    }
    if (isUpright == 0) {
        floorProbe = Player_ProbeTerrain(2, p, (u8 *)&surfaceAngle, pSpC);
    } else {
        floorProbe = Player_ProbeTerrain(3, p, (u8 *)&surfaceAngle, pSpC);
    }
    floorDist = floorProbe;
    if (floorDist <= 0) {
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            floorDist = 0 - floorDist;
        }
        p->qWorldY += floorDist << 8;
        p->rotation = surfaceAngle;
        p->qSpeedAirY = 0;
        p->moveScratch.scratchBytes[2] &= ~0x4;
    }
}

// NOTE: Fake-match!
void Player_FlightCollideAscending(PlayerActor *p)
{
    u8 surfaceAngle;
    u32 otherSensorDist;
    u32 *pSpC;
    s32 ceilingProbe;
    s32 unusedUpright;
    s32 ceilingDist;
    u8 probeLayer;
    s32 worldX, worldY;
    s32 worldX2, worldY2;
    s32 worldX3, worldY3;
#ifndef NON_MATCHING
    register s32 scanDist asm("r0");
    register s32 off asm("r2");
    register u32 baseLayer asm("r5") = p->layer;
#else
    s32 scanDist;
    s32 off;
    u32 baseLayer = p->layer;
#endif

    worldX = -3 - p->spriteOffsetX + I(p->qWorldX);
    worldY = I(p->qWorldY);

    probeLayer = baseLayer;
    if ((s32)p->qSpeedAirY <= 0x2FF) {
        probeLayer = 0x80;
        probeLayer |= baseLayer;
    }
    scanDist = Terrain_ScanSurfaceDistance(worldX, worldY, (s32)probeLayer, -8, NULL, Terrain_ProbeTileAngleAlongX);
    off = scanDist;
    if (off <= 0) {
        scanDist = Q(off);
        p->qWorldX -= scanDist;
        if ((s32)p->qSpeedAirX < 0) {
            p->moveScratch.scratchBytes[2] |= 0x40;
        }
        p->qSpeedAirX = 0;
    }

    worldX2 = I(p->qWorldX);
    worldX2 += 3;
    worldX3 = worldX2 + p->spriteOffsetX;
    worldY3 = I(p->qWorldY);

    probeLayer = baseLayer;
    if ((s32)p->qSpeedAirY <= 0x2FF) {
        probeLayer |= 0x80;
    }
    scanDist = Terrain_ScanSurfaceDistance(worldX3, worldY3, probeLayer, 8, NULL, Terrain_ProbeTileAngleAlongX);
    off = scanDist;
    if (off <= 0) {
        scanDist = Q(off);
        p->qWorldX += scanDist;
        if (p->qSpeedAirX > 0) {
            p->moveScratch.scratchBytes[2] |= 0x40;
        }
        p->qSpeedAirX = 0;
    }
    pSpC = &otherSensorDist;

    if (!(p->moveState & MOVE_FLAG_GRAVITY_FLIPPED)) {
        ceilingProbe = Player_ProbeTerrain(2, p, &surfaceAngle, pSpC);
    } else {
        ceilingProbe = Player_ProbeTerrain(3, p, &surfaceAngle, pSpC);
    }
    ceilingDist = ceilingProbe;
    if (ceilingDist <= 0) {
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            ceilingDist = -ceilingDist;
        }
        p->qWorldY -= Q(ceilingDist);
        p->qSpeedAirY = 0;
    }
}

// NOTE: Fake-match!
void Player_FlightCollideLeftward(PlayerActor *p)
{
    u8 surfaceAngle;
    u32 otherSensorDist;
    u32 *pSpC, *pSpC2;
    s32 ceilingProbe;
    s32 floorProbe;
    s32 ceilingDist;
    s32 isUpright;
    s32 floorDist;
    u8 probeLayer;
    u8 *pLayer;
    s32 worldX, worldY;
    u32 mask;
#ifndef NON_MATCHING
    register s32 scanDist asm("r0");
    register s32 res asm("r2");
#else
    s32 scanDist;
    s32 res;
#endif

    pLayer = &p->layer;
    worldX = -2 - p->spriteOffsetX + I(p->qWorldX);
    worldY = I(p->qWorldY);
    probeLayer = *pLayer;
    if ((s32)p->qSpeedAirY <= 0x2FF) {
        probeLayer |= 0x80;
    }
    scanDist = Terrain_ScanSurfaceDistance(worldX, worldY, probeLayer, -8, NULL, Terrain_ProbeTileAngleAlongX);
    res = scanDist;
    if (res <= 0) {
        scanDist = Q(res);
        p->qWorldX -= scanDist;
        if ((s32)p->qSpeedAirX < 0) {
            p->moveScratch.scratchBytes[2] |= 0x40;
        }
        p->qSpeedAirX = 0;
    }

    mask = p->moveState & MOVE_FLAG_GRAVITY_FLIPPED;
    pSpC = &otherSensorDist;

    if (!mask) {
        ceilingProbe = Player_ProbeTerrain(2, p, &surfaceAngle, pSpC);
    } else {
        ceilingProbe = Player_ProbeTerrain(3, p, &surfaceAngle, pSpC);
    }
    ceilingDist = ceilingProbe;
    if (ceilingDist <= 0) {
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            ceilingDist = 0 - ceilingDist;
        }
        p->qWorldY -= ceilingDist << 8;
        if ((s32)p->qSpeedAirY < 0) {
            p->qSpeedAirY = 0;
        }
    } else if ((s32)p->qSpeedAirY >= 0) {
        pSpC2 = &otherSensorDist;
        isUpright = 1;
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            isUpright = 0;
        }
        if (isUpright == 0) {
            floorProbe = Player_ProbeTerrain(2, p, &surfaceAngle, pSpC2);
        } else {
            floorProbe = Player_ProbeTerrain(3, p, &surfaceAngle, pSpC2);
        }
        floorDist = floorProbe;
        if (floorDist <= 0) {
            if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                floorDist = 0 - floorDist;
            }
            p->qWorldY += floorDist << 8;
            p->rotation = surfaceAngle;
            p->qSpeedAirY = 0;
            p->moveScratch.scratchBytes[2] &= 0xFB;
        }
    }
}

void Player_FlightCollideRightward(PlayerActor *p)
{
    u8 surfaceAngle;
    u32 otherSensorDist;
    u32 *pSpC, *pSpC2;
    s32 ceilingProbe;
    s32 floorProbe;
    s32 ceilingDist;
    s32 isUpright;
    s32 floorDist;
    u8 probeLayer;
    u8 *pLayer;
    s32 worldX, worldY;
    s32 worldX2;
    u32 mask;
#ifndef NON_MATCHING
    register s32 scanDist asm("r0");
    register s32 res asm("r2");
#else
    s32 scanDist;
    s32 res;
#endif

    pLayer = &p->layer;
    worldX = I(p->qWorldX) + 2;
    worldX2 = worldX + p->spriteOffsetX;
    worldY = I(p->qWorldY);
    probeLayer = *pLayer;
    if (p->qSpeedAirY < Q(3)) {
        probeLayer |= 0x80;
    }
    scanDist = Terrain_ScanSurfaceDistance(worldX2, worldY, probeLayer, +8, NULL, Terrain_ProbeTileAngleAlongX);
    res = scanDist;
    if (res <= 0) {
        scanDist = Q(res);
        p->qWorldX += scanDist;
        if (p->qSpeedAirX > 0) {
            p->moveScratch.scratchBytes[2] |= 0x40;
        }
        p->qSpeedAirX = 0;
    }

    mask = p->moveState & MOVE_FLAG_GRAVITY_FLIPPED;
    pSpC = &otherSensorDist;

    if (!mask) {
        ceilingProbe = Player_ProbeTerrain(2, p, &surfaceAngle, pSpC);
    } else {
        ceilingProbe = Player_ProbeTerrain(3, p, &surfaceAngle, pSpC);
    }
    ceilingDist = ceilingProbe;
    if (ceilingDist <= 0) {
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            ceilingDist = 0 - ceilingDist;
        }
        p->qWorldY -= ceilingDist << 8;
        if (p->qSpeedAirY < 0) {
            p->qSpeedAirY = 0;
        }
    } else if (p->qSpeedAirY >= 0) {
        pSpC2 = &otherSensorDist;
        isUpright = 1;
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            isUpright = 0;
        }
        if (isUpright == 0) {
            floorProbe = Player_ProbeTerrain(2, p, &surfaceAngle, pSpC2);
        } else {
            floorProbe = Player_ProbeTerrain(3, p, &surfaceAngle, pSpC2);
        }
        floorDist = floorProbe;
        if (floorDist <= 0) {
            if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                floorDist = 0 - floorDist;
            }
            p->qWorldY += floorDist << 8;
            p->rotation = surfaceAngle;
            p->qSpeedAirY = 0;
            p->moveScratch.scratchBytes[2] &= 0xFB;
        }
    }
}

void Player_RestoreStandingFromAir(PlayerActor *p)
{
    s32 worldY;

    if (!(MOVE_FLAG_SPINNING & p->moveState)) {
        p->spriteOffsetX = 6;
        p->spriteOffsetY = 14;
    } else {
        p->moveState &= ~MOVE_FLAG_SPINNING;
        p->identityBits.animState = PAS_IDLE;
        worldY = p->spriteOffsetY - 14;
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            worldY = -worldY;
        }
        if ((s8)(p->rotation + 0x40) <= 0) {
            worldY = -worldY;
        }
        p->spriteOffsetX = 6;
        p->spriteOffsetY = 14;
        p->qWorldY += Q(worldY);
    }
    p->moveState &= ~(MOVE_FLAG_PUSHING | MOVE_FLAG_IN_AIR | MOVE_FLAG_SPINNING);
    p->identityBits.airActionPhase = 0;

    if (p->identityBits.animState > 230) {
        p->identityBits.animState = PAS_IDLE;
    }
}

void Player_AirLandOnFloor(PlayerActor *p)
{
    u8 surfaceAngle;
    u32 otherSensorDist;
    u32 *pSp4;
    s32 floorProbe;
    s32 isUpright;
    s32 floorDist;
    s8 *unusedAnglePtr;
    u32 curMoveState;

    pSp4 = &otherSensorDist;
    isUpright = 1;
    if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
        isUpright = 0;
    }
    if (isUpright == 0) {
        floorProbe = Player_ProbeTerrain(2, p, &surfaceAngle, pSp4);
    } else {
        floorProbe = Player_ProbeTerrain(3, p, &surfaceAngle, pSp4);
    }
    floorDist = floorProbe;
    if (floorDist <= 0) {
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            floorDist = 0 - floorDist;
        }
        p->qWorldY += floorDist << 8;
        p->rotation = surfaceAngle;
        if (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
            PlayerState_AssignHandler(p, Player_EnterTagChargedGround);
        } else {
            PlayerState_AssignHandler(p, Player_EnterIdle);
        }
        curMoveState = p->moveState;
        if (MOVE_FLAG_SPINNING & curMoveState) {
            p->moveState = curMoveState & ~MOVE_FLAG_SPINNING;
            Player_ShiftForHalfHeightChange(p, 0xE);
        }
        p->spriteOffsetX = 6;
        p->spriteOffsetY = 14;
        p->moveState &= ~(MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAG_IN_AIR);
        p->qSpeedAirY = 0;
        p->qSpeedGround = (s16)(u16)p->qSpeedAirX;
    }
}

void Player_AirLandOnCeiling(PlayerActor *p)
{
    s8 surfaceAngle;
    u32 otherSensorDist;
    s16 unusedSpeed;
    s32 ceilingProbe;
    s32 ceilingDist;
    s8 *unusedAnglePtr;
    u32 unusedFlags;
    u32 curMoveState;
    u32 unusedSpeedBits;
    u32 *pSp4 = &otherSensorDist;
    u8 state0_other;

    if (!(p->moveState & MOVE_FLAG_GRAVITY_FLIPPED)) {
        ceilingProbe = Player_ProbeTerrain(2, p, (u8 *)&surfaceAngle, pSp4);
    } else {
        ceilingProbe = Player_ProbeTerrain(3, p, (u8 *)&surfaceAngle, pSp4);
    }
    ceilingDist = ceilingProbe;
    if (ceilingDist <= 0) {
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            ceilingDist = -ceilingDist;
        }
        p->qWorldY -= ceilingDist << 8;
        p->rotation = surfaceAngle;
        if (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
            PlayerState_AssignHandler(p, Player_EnterTagChargedGround);
        } else {
            PlayerState_AssignHandler(p, Player_EnterIdle);
        }
        curMoveState = p->moveState;
        if (MOVE_FLAG_SPINNING & curMoveState) {
            p->moveState = curMoveState & ~MOVE_FLAG_SPINNING;
            Player_ShiftForHalfHeightChange(p, 0xE);
        }
        p->spriteOffsetX = 6;
        p->spriteOffsetY = 14;
        p->moveState &= ~(MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAG_IN_AIR);
        p->qSpeedGround = ABS(p->qSpeedAirY);
        if (surfaceAngle >= 0) {
            p->qSpeedGround = -p->qSpeedGround;
        }

        state0_other = p->identityBits.stateMode;
        switch (state0_other) {
            case 0:
                break;
            case 1:
                p->moveState &= ~MOVE_FLAG_FACING_LEFT;
                break;
            case 2:
                p->moveState |= MOVE_FLAG_FACING_LEFT;
                break;
            case 3:
                p->moveState ^= MOVE_FLAG_FACING_LEFT;
                break;
        }
        if (p->identityBits.stateExtraBit) {
            p->moveState ^= MOVE_FLAG_FACING_LEFT;
            p->qSpeedGround = 0 - (u16)p->qSpeedGround;
        }
    }
}

s32 Player_ProbeFloorOrCeiling(s32 probeFloor, PlayerActor *p, u8 *outAngle, u32 *outOtherDist)
{
    s32 result;
    u16 useFloorSensor;

    useFloorSensor = probeFloor;
    if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
        useFloorSensor = (useFloorSensor ^ 1) & 1;
    }

    if (useFloorSensor == 0) {
        result = Player_ProbeTerrain(2, p, outAngle, outOtherDist);
    } else {
        result = Player_ProbeTerrain(3, p, outAngle, outOtherDist);
    }

    return result;
}

s32 Player_ProbeTerrainTowardAngle(u8 angle, PlayerActor *p)
{
    s16 probeDir;
    s32 quadrant;
    s32 dist;
    u8 angleCopy;

    angleCopy = angle;
    dist = 0;
    p->identityBits.sensorRotationB = angleCopy;
    p->identityBits.sensorRotationA = angleCopy;
    quadrant = (s32)((angleCopy + 0x20) & 0xC0) >> 6;
    switch (quadrant) { /* irregular */
        case 0:
            probeDir = 3;
        block_11:
            dist = Player_ProbeTerrain(probeDir, p, NULL, NULL);
            break;
        case 1:
            probeDir = 0;
            dist = Player_ProbeTerrain(probeDir, p, NULL, NULL);
            break;
        case 2:
            probeDir = 2;
            dist = Player_ProbeTerrain(probeDir, p, NULL, NULL);
            break;
        case 3:
            probeDir = 1;
            dist = Player_ProbeTerrain(probeDir, p, NULL, NULL);
            break;
    }
    return dist;
}

s16 Player_FollowGroundChecked(PlayerActor *p) { return Player_FollowGround(p); }

void Player_KeepGroundedOrFall(PlayerActor *p)
{
    if ((Player_TryRunOnWater(p) << 0x10) == 0) {
        if ((Player_FollowGround(p) << 0x10) != 0) {
            p->moveState |= MOVE_FLAG_IN_AIR;
            PlayerState_AssignHandler(p, Player_EnterFall);
            return;
        }
        p->identityBits.launchedIntoAir = 0;
        p->moveState &= ~MOVE_FLAG_IN_AIR;
    }
}

void Player_ForceFollowGroundUnchecked(PlayerActor *p) { Player_ForceFollowGround(p); }

void Player_EnterGroundState(PlayerActor *p)
{
    if (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
        PlayerState_AssignHandler(p, Player_EnterTagChargedGround);
    } else {
        PlayerState_AssignHandler(p, Player_EnterIdle);
    }

    if (MOVE_FLAG_SPINNING & p->moveState) {
        p->moveState &= ~MOVE_FLAG_SPINNING;
        Player_ShiftForHalfHeightChange(p, 0xE);
    }
    p->spriteOffsetX = 6;
    p->spriteOffsetY = 14;
    p->moveState &= ~(MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAG_IN_AIR);
}

void Player_ResizeHitbox(PlayerActor *p, s32 spriteOffsetX, s32 spriteOffsetY)
{
    Player_ShiftForHalfHeightChange(p, spriteOffsetY);
    p->spriteOffsetX = spriteOffsetX;
    p->spriteOffsetY = spriteOffsetY;
}

void Player_SetHitboxSize(PlayerActor *p, s8 spriteOffsetX, s8 spriteOffsetY)
{
    p->spriteOffsetX = spriteOffsetX;
    p->spriteOffsetY = spriteOffsetY;
}

void Player_ResizeToStandingHitbox(PlayerActor *p)
{
    s32 offsetX = 6;
    s32 offsetY = 14;
    Player_ShiftForHalfHeightChange(p, offsetY);
    p->spriteOffsetX = offsetX;
    p->spriteOffsetY = offsetY;
}

void Player_ResizeToCurledHitbox(PlayerActor *p)
{
    s32 offsetX = 6;
    s32 offsetY = 9;
    Player_ShiftForHalfHeightChange(p, offsetY);
    p->spriteOffsetX = offsetX;
    p->spriteOffsetY = offsetY;
}

void Player_SetStandingHitbox(PlayerActor *p)
{
    s32 offsetX = 6;
    s32 offsetY = 14;
    p->spriteOffsetX = offsetX;
    p->spriteOffsetY = offsetY;
}

void Player_SetCurledHitbox(PlayerActor *p)
{
    s32 offsetX = 6;
    s32 offsetY = 9;
    p->spriteOffsetX = offsetX;
    p->spriteOffsetY = offsetY;
}

void Player_FollowGroundNoResult(PlayerActor *p) { Player_FollowGround(p); }

void PlayerAnim_InitBodySprite(s16 playerId)
{
    PlayerActor *p;
    PlayerDrawBlock *playerSprite;
    SpriteInstanceHb2 *s;
    u8 priority;

    p = &gPlayers[playerId];
    playerSprite = p->bodyDraw;
    s = &playerSprite->s;

    if (PLAY_MODE_IS_SOLO_OR_COOP(ACTIVE_PLAY_MODE)) {
        if (playerId == 0) {
            playerSprite->s.tiles = (u8 *)OBJ_VRAM0;
        } else {
            playerSprite->s.tiles = (u8 *)(OBJ_VRAM0 + 0x800);
        }
    } else if (ACTIVE_PLAY_MODE == GAME_MODE_MP_MULTI_PACK) {
        switch (playerId) {
            case 0:
                playerSprite->s.tiles = OBJ_VRAM0;
                break;
            case 1:
                playerSprite->s.tiles = (OBJ_VRAM0 + 0x800);
                break;
            case 2:
                playerSprite->s.tiles = (OBJ_VRAM0 + 0x1000);
                break;
            case 3:
                playerSprite->s.tiles = (OBJ_VRAM0 + 0x1800);
                break;
        }
    } else {
        playerSprite->s.tiles = OBJ_VRAM0 + (playerId << 0xB);
    }

    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
    s->frameFlags |= playerId | FRAME_BIT_FIELD(ROT_SCALE_ENABLE, 1);
    s->animId = p->identityBits.animIndex;
    s->x = I(p->qWorldX);
    s->y = I(p->qWorldY);

    if (gStageData.playerIndex == playerId) {
        priority = 16;
    } else {
        priority = 17 + playerId;
    }

    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(priority);
    s->qFrameTimer = 0;
    s->lastAnimId = 0xFFFF;
    s->variant = p->identityBits.animPattern;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = playerId;
    s->hitboxSlots[0].index = -1;
    s->hitboxSlots[1].index = -1;
    playerSprite->tf.rotation = 0;
    playerSprite->tf.qScaleX = Q(1);
    playerSprite->tf.qScaleY = Q(1);
    playerSprite->tf.x = 0;
    playerSprite->tf.y = 0;
}

void PlayerAnim_InitLimbsSprite(s16 playerIndex)
{
    PlayerActor *p;
    s32 unusedValueA;
    s32 unusedValueB;
    void *unusedPtr;
    PlayerDrawBlock *limbs;
    u8 prio;
    SpriteInstanceHb2 *s;
    u8 *tiles;

    p = &gPlayers[playerIndex];
    limbs = p->limbsDraw;
    s = &limbs->s;

    switch (p->identityBits.character) {
        case CHARACTER_CREAM:
            if (PLAY_MODE_IS_SOLO_OR_COOP(ACTIVE_PLAY_MODE)) {
                s->tiles = OBJ_VRAM0 + 0x1800;
            } else if (ACTIVE_PLAY_MODE == GAME_MODE_MP_MULTI_PACK) {
                s->tiles = OBJ_VRAM0 + 0x3000;
            }

            s->animId = ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_CREAM, SPIN_NEUTRAL);
            s->variant = 1;
            s->frameFlags = FRAME_BIT_FIELD(ROT_SCALE, 2);
            break;
        case CHARACTER_TAILS:
            if (PLAY_MODE_IS_SOLO_OR_COOP(ACTIVE_PLAY_MODE)) {
                s->tiles = OBJ_VRAM0 + 0x1000;
            } else if (ACTIVE_PLAY_MODE == GAME_MODE_MP_MULTI_PACK) {
                s->tiles = OBJ_VRAM0 + 0x2800;
            }
            s->animId = ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_TAILS, SPIN_NEUTRAL);
            s->variant = 1;
            s->frameFlags = FRAME_BIT_FIELD(ROT_SCALE, 3);
            break;
        default:
            return;
    }
    s->frameFlags |= MOVE_FLAG_ON_WATER_SURFACE;
    s->frameFlags |= (MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_ON_ENTITY);
    s->x = I(p->qWorldX);
    s->y = I(p->qWorldY);
    if (gStageData.playerIndex == playerIndex) {
        prio = 16;
    } else {
        prio = 17 + playerIndex;
    }
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(prio);
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = (s8)playerIndex;
    s->hitboxSlots[0].index = -1;
    s->hitboxSlots[1].index = -1;

    limbs->tf.rotation = 0;
    limbs->tf.qScaleX = Q(1);
    limbs->tf.qScaleY = Q(1);
    limbs->tf.x = 0;
    limbs->tf.y = 0;
}

extern const u16 kPlayerStateAnims[][2];

void PlayerAnim_UpdateBodyAnim(PlayerActor *p, PlayerDrawBlock *spriteInfoBody)
{
    PlayerActor *partner;
    SpriteInstanceHb2 *s;
    s32 attachMode;
    u16 unusedAnim;
    u32 unusedValue;

    s = &spriteInfoBody->s;
    if (p->identityBits.animState != PAS_RESET) {
        if (p->identityBits.animState != p->identityBits.prevAnimState) {
            AnimIndex anim = kPlayerStateAnims[p->identityBits.animState][0];
            s16 pattern = kPlayerStateAnims[p->identityBits.animState][1];
            if (pattern != -1) {
                p->identityBits.animIndex = anim;
                p->identityBits.animPattern = pattern;
            }
            s->playbackRate = 0x10;
        }

#ifndef NON_MATCHING
        switch (p->identityBits.animState) {
#else
        switch ((u32)p->identityBits.animState) {
#endif
            case PAS_RUN:
                p->identityBits.animIndex = kPlayerCharAnimBases[p->identityBits.character] + 8;
                p->identityBits.animPattern = p->identityBits.stateStep;
                PlayerAnim_ScaleRunAnimSpeed(p, s);
                break;
            case PAS_AMY_RUN_WITH_SONIC:
                p->identityBits.animIndex = ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_AMY, RUN_2);
                p->identityBits.animPattern = MIN(4, p->identityBits.stateStep);
                PlayerAnim_ScaleRunAnimSpeed(p, s);
                break;
            case PAS_TAG_ACTION_RUN:
                p->identityBits.animIndex = kPlayerCharAnimBases[p->identityBits.character] + 9;
                p->identityBits.animPattern = MIN(3, p->identityBits.stateStep);
                PlayerAnim_ScaleRunAnimSpeed(p, s);
                break;
            default:
                if ((p->identityBits.animState < PAS_SHARED_TOTAL) && (p->identityBits.animState != PAS_RESET)) {
                    p->identityBits.animIndex = kPlayerStateAnims[p->identityBits.animState][0] + kPlayerCharAnimBases[p->identityBits.character];
                }
                break;
        }
    }
    if (p->identityBits.inputSource == 3) {
        if ((p->identityBits.animIndex == kPlayerCharAnimBases[p->identityBits.character] + 8)
            || (p->identityBits.animIndex == kPlayerCharAnimBases[p->identityBits.character] + 9)) {
            PlayerAnim_ScaleRunAnimSpeed(p, s);
        } else {
            s->playbackRate = 0x10;
        }
    }
    if ((p->identityBits.forceAnimRestart) || (s->animId != p->identityBits.animIndex) || (s->variant != p->identityBits.animPattern)) {
        p->identityBits.forceAnimRestart = 0;
        s->animId = p->identityBits.animIndex;
        s->variant = (u8)p->identityBits.animPattern;
        s->lastVariantId = -1;
        s->hitboxSlots[0].index = -1;
        s->hitboxSlots[1].index = -1;
    }
    PlayerAnim_StopLoopSfxOnAnimExit(p);
    attachMode = 0;
    partner = &gPlayers[p->identityBits.partnerIndex];
    if (partner->identityBits.inputSource != 5) {
        if (((s->animId == kPlayerCharAnimBases[p->identityBits.character] + CHAR_ANIM_ENTRY(SA3, HANGING))
             || (s->animId == kPlayerCharAnimBases[p->identityBits.character] + CHAR_ANIM_ENTRY(SA3, HANGING_TURN)))
            && (((partner->identityBits.animIndex == ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_TAILS, FLY)))
                || (partner->identityBits.animIndex == ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_TAILS, FLY_TURN))
                || (partner->identityBits.animIndex == ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_TAILS, FLY_EXHAUSTED)))) {
            attachMode = 1;
        }
        if ((s->animId == (kPlayerCharAnimBases[p->identityBits.character] + CHAR_ANIM_ENTRY(SA3, GLIDING_ATOP)))
            && (partner->identityBits.animIndex == ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_KNUCKLES, GLIDE))) {
            attachMode = 1;
        }
        if ((s->animId == (kPlayerCharAnimBases[p->identityBits.character] + CHAR_ANIM_ENTRY(SA3, GLIDING_ATOP_TURN)))
            && (partner->identityBits.animIndex == ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_KNUCKLES, GLIDE_TURN))) {
            attachMode = 2;
        }

        if ((MOVE_FLAG_TAG_SUMMONED & p->moveState) && (gPlayers[p->identityBits.partnerIndex].moveState & MOVE_FLAG_TAG_ACTION_CHARGED)) {
            attachMode = 3;
        }
        if (attachMode != 0) {
            PlayerActor *partner = &gPlayers[p->identityBits.partnerIndex];
            p->qWorldX = partner->qWorldX;
            p->qWorldY = partner->qWorldY;
            p->moveState |= (p->moveState & ~MOVE_FLAG_FACING_LEFT) | (partner->moveState & MOVE_FLAG_FACING_LEFT);
            if (attachMode == 2) {
                p->identityBits.animPattern = partner->identityBits.animPattern;
                s->variant = (u8)partner->identityBits.animPattern;
            }
            if (attachMode == 3) {
                if (partner->moveState & MOVE_FLAG_FACING_LEFT) {
                    p->qWorldX -= Q(10);
                } else {
                    p->qWorldX += Q(10);
                }
            }
        }
    }
    p->identityBits.prevAnimState = (s16)(u16)p->identityBits.animState;
}

void PlayerAnim_UpdateJumpPhase(PlayerActor *p)
{
    SpriteInstanceHb2 *s;
    s32 tagGroundDist;
    s32 gravityFlipped;
    s32 spinGroundDist;
    u16 animState;
    u16 variant;
    u16 anim2;

    s = &p->bodyDraw->s;
    animState = p->identityBits.animState;
    anim2 = p->identityBits.animIndex;
    variant = p->identityBits.animPattern;
    anim2 -= kPlayerCharAnimBases[p->identityBits.character];
    if (p->identityBits.animState == PAS_SPIN_JUMP_SLOW || p->identityBits.animState == PAS_SPIN_JUMP_FAST) {
        if ((variant == 0) && (s->frameFlags & 0x4000) && (anim2 == 19 || anim2 == 20)) {
            p->identityBits.animPattern = 1;
            p->moveState |= MOVE_FLAG_SPINNING;
            Player_SetCurledHitbox(p);
            return;
        }
        if ((s32)p->qSpeedAirY <= 0) {
            return;
        }
        if (variant != 1) {
            return;
        }
        if (anim2 == 19 || anim2 == 20) {
            gravityFlipped = p->moveState & MOVE_FLAG_GRAVITY_FLIPPED;
            if (gravityFlipped != 0) {
                spinGroundDist
                    = Terrain_ScanSurfaceDistanceFar(I(p->qWorldY) - p->spriteOffsetY, I(p->qWorldX), p->layer, -8, NULL, Terrain_ProbeTileAngleAlongY);
            } else {
                spinGroundDist
                    = Terrain_ScanSurfaceDistanceFar(I(p->qWorldY) + p->spriteOffsetY, I(p->qWorldX), p->layer, +8, NULL, Terrain_ProbeTileAngleAlongY);
            }
            if (spinGroundDist <= 32) {
                p->identityBits.animPattern = 2;
                return;
            }
        }
    } else if ((p->identityBits.animState == PAS_TAG_ACTION_JUMP) && ((s32)p->qSpeedAirY > 0)) {
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            tagGroundDist = Terrain_ScanSurfaceDistanceFar(I(p->qWorldY) - p->spriteOffsetY, I(p->qWorldX), p->layer, -8, NULL, Terrain_ProbeTileAngleAlongY);
        } else {
            tagGroundDist = Terrain_ScanSurfaceDistanceFar(I(p->qWorldY) + p->spriteOffsetY, I(p->qWorldX), p->layer, +8, NULL, Terrain_ProbeTileAngleAlongY);
        }
        if ((anim2 == 0x15) && (variant == 0)) {
            p->identityBits.animPattern = 1;
            return;
        }
        if ((p->identityBits.animPattern == 1) && (anim2 == 0x15) && (s->frameFlags & 0x4000)) {
            p->identityBits.animPattern = 2;
            return;
        }
        if (tagGroundDist <= 0x20) {
            if (!(p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED)) {
                p->identityBits.animIndex = 0x17 + kPlayerCharAnimBases[p->identityBits.character];
                p->identityBits.animPattern = 0;
            }
        }
    }
}

void PlayerAnim_RenderBody(s16 playerId)
{
    PlayerActor *p;
    SpriteInstance *s;
    s8 display;
    bool32 transform;
    SpriteAffineParams *tf;
    s16 camX, camY;
    s32 moveState;
    bool32 playerDead;

    p = &gPlayers[playerId];
    s = (SpriteInstance *)&p->bodyDraw->s;
    tf = &p->bodyDraw->tf;
    camX = gCameraState.x;
    camY = gCameraState.y;
    transform = FALSE;
    s->x = I(p->qWorldX) - camX;
    s->y = I(p->qWorldY) - camY;
    tf->x = I(p->qWorldX) - camX;
    tf->y = I(p->qWorldY) - camY;
    if (ACTIVE_PLAY_MODE == PLAY_MODE_MP_ONE_CART) {
        if (gStageData.playerIndex != playerId) {
            FRAME_BIT_RAISE(s, MOSAIC);
        } else {
            FRAME_BIT_LOWER(s, MOSAIC);
        }
    }
    if (p->identityBits.inputSource == 3) {
        u16 anim = p->identityBits.animIndex;
        u16 state = p->identityBits.animPattern;
        if (anim - kPlayerCharAnimBases[p->identityBits.character] <= 0xA4) {
            anim -= kPlayerCharAnimBases[p->identityBits.character];
        }
        if ((anim != 8) && (anim != 0x6F) && (anim != 0x8C) && (anim != 0x8D) && (anim != 0x2BD) && (anim != 0x73) && (anim != 0x2BD)) {
            if ((anim == 0x519) && (state == 0)) {
                transform = TRUE;
            }
        } else {
            transform = TRUE;
        }
    } else if ((p->identityBits.animState == PAS_RUN) || (p->identityBits.animState == PAS_GRIND) || (p->identityBits.animState == PAS_FERRIS_WHEEL_HANG) || (p->identityBits.animState == PAS_CART_RIDE)
               || (p->identityBits.animState == PAS_AMY_RUN_WITH_SONIC) || (p->identityBits.animState == PAS_SONIC_GRIND_WITH_AMY) || (p->identityBits.animState == PAS_SONIC_GRIND_WITH_AMY_ALT)
               || (p->identityBits.animState == PAS_SUPER_SONIC_MOVE_3)) {
        transform = TRUE;
    }

    if (transform) {
        s32 qScaleX, qScaleY;
        tf->rotation = p->rotation * 4;
        s->frameFlags &= ~(FRAME_BIT_MASK_X_FLIP | FRAME_BIT_MASK_Y_FLIP);
        FRAME_BIT_LOWER(s, ROT_SCALE);
        s->frameFlags |= (playerId | FRAME_BIT_MASK_ROT_SCALE_ENABLE);
        if (!(p->moveState & MOVE_FLAG_FACING_LEFT)) {
            tf->qScaleX = Q(-1);
        } else {
            tf->qScaleX = Q(+1);
        }

        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            tf->qScaleX = Q(0) - (u16)tf->qScaleX;
        }
        if (tf->qScaleX < Q(0)) {
            tf->x--;
        }
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            tf->qScaleY = Q(1);
            tf->rotation = (-(tf->rotation + DEGREES_TO_TRIG_IDX(90)) - DEGREES_TO_TRIG_IDX(90));
            tf->rotation = TRIG_WRAP_ANGLE(tf->rotation);
        } else {
            tf->qScaleY = Q(1);
        }
        qScaleX = FIXED_MUL_8(tf->qScaleX, p->qSpriteScaleX);
        qScaleY = FIXED_MUL_8(tf->qScaleY, p->qSpriteScaleY);
        tf->qScaleX = qScaleX;
        tf->qScaleY = qScaleY;
        FRAME_BIT_LOWER(s, PRIORITY);
        if ((p->identityBits.animState != PAS_GRIND) && (p->identityBits.animState != PAS_SONIC_GRIND_WITH_AMY) && (p->identityBits.animState != PAS_SONIC_GRIND_WITH_AMY_ALT)) {
            FRAME_BIT_ASSIGN(s, PRIORITY, 1);
        }
        SpriteAnim_Step(s);
        SpriteXform_Apply(s, tf);
    } else {
        tf->rotation = 0;
        s->frameFlags &= ~(FRAME_BIT_MASK_ROT_SCALE | FRAME_BIT_MASK_ROT_SCALE_ENABLE);

        if (!(p->moveState & MOVE_FLAG_FACING_LEFT)) {
            FRAME_BIT_RAISE(s, X_FLIP);
        } else {
            FRAME_BIT_LOWER(s, X_FLIP);
            s->x++;
        }
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            FRAME_BIT_RAISE(s, Y_FLIP);
        } else {
            FRAME_BIT_LOWER(s, Y_FLIP);
        }

        if (p->identityBits.animState == PAS_DEATH) {
            FRAME_BIT_LOWER(s, PRIORITY);
        } else if ((p->identityBits.animIndex - kPlayerCharAnimBases[p->identityBits.character]) != 0x8E) {
            FRAME_BIT_LOWER(s, PRIORITY);
            FRAME_BIT_ASSIGN(s, PRIORITY, 1);
        }
        SpriteAnim_Step(s);
    }
    display = TRUE;
    playerDead = p->moveState & MOVE_FLAG_DEAD;
    moveState = p->moveState;
    if (!playerDead) {
        if ((ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) || (gStageData.stageClock != 0)) {
            if (moveState & MOVE_FLAG_INVISIBLE) {
                display = FALSE;
            } else {
                moveState = p->moveState;
                if (!(moveState & MOVE_FLAG_EXITING_ACT)) {
                    if ((p->hurtGraceFrames != 0) && (gStageData.timer & 2)) {
                        display = FALSE;
                    }

                    if (p->timerInvisibility != 0) {
                        if ((p != &gPlayers[gStageData.playerIndex]) || (gStageData.timer & 2)) {
                            display = FALSE;
                        }
                    }
                }
                if (gStageData.stageState == STAGE_STATE_FINISHED) {
                    display = TRUE;
                }
            }
        }
    }

    if (display) {
        SpriteDraw_Emit(s);
    }

    if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
        if ((((playerId == gStageData.playerIndex)) && (gStageData.zone != 8)) || ((gStageData.zone == 8) && (playerId == 0))) {
            PlayerFxAfterImages_RecordPose(p);
        }
    }
}

void PlayerAnim_RenderLimbs(s16 playerID)
{
    PlayerActor *p;
    SpriteInstance *s;
    u16 state;
    s16 camX, camY;
    SpriteAffineParams *tf;
    u16 anim2;
    s32 state1;
    u8 theta;

    p = &gPlayers[playerID];
    s = (SpriteInstance *)&p->limbsDraw->s;
    tf = &p->limbsDraw->tf;
    camX = gCameraState.x;
    camY = gCameraState.y;
    if (!(p->identityBits.character == CHARACTER_CREAM || p->identityBits.character == CHARACTER_TAILS)) {
        return;
    }
    if (p->moveState & MOVE_FLAG_TAG_SUMMONED) {
        return;
    }
    if (p->identityBits.hideLimbsOnce) {
        p->identityBits.hideLimbsOnce = 0;
        return;
    }
    tf->x = I(p->qWorldX) - camX;
    tf->y = I(p->qWorldY) - camY;
    s->playbackRate = 0x10;
    if (p->moveState & MOVE_FLAG_UNDERWATER) {
        s->playbackRate = 8;
    }
    anim2 = p->identityBits.animIndex;
    state = p->identityBits.animPattern;
    anim2 -= kPlayerCharAnimBases[p->identityBits.character];
    if ((!(anim2 == 19 || anim2 == 20) || (state != 1)) && ((anim2 != 11) || (state != 0))) {
        if (anim2 != 0x83) {
            return;
        }
        if (state != 0) {
            return;
        }
    }

    if (p->identityBits.character == CHARACTER_CREAM) { // Cream => two ears
        s32 qScaleX, qScaleY;
        theta = p->rotation;
        p->moveScratch2.scratchBytes[0] = theta;
        tf->rotation = theta * 4;

        FRAME_BIT_LOWER(s, ROT_SCALE);
        s->frameFlags |= FRAME_BIT_FIELD(ROT_SCALE, 4) | FRAME_BIT_MASK_ROT_SCALE_ENABLE;

        if (!(p->moveState & MOVE_FLAG_FACING_LEFT)) {
            tf->qScaleX = Q(-1);
        } else {
            tf->qScaleX = Q(+1);
        }

        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            tf->qScaleX = -tf->qScaleX;
        }
        if (tf->qScaleX < Q(0)) {
            tf->x--;
        }
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            tf->qScaleY = Q(1);
            tf->rotation = (-(tf->rotation + DEGREES_TO_TRIG_IDX(90)) - DEGREES_TO_TRIG_IDX(90));
            tf->rotation = TRIG_WRAP_ANGLE(tf->rotation);
        } else {
            tf->qScaleY = Q(1);
        }
        qScaleX = FIXED_MUL_8(tf->qScaleX, p->qSpriteScaleX);
        qScaleY = FIXED_MUL_8(tf->qScaleY, p->qSpriteScaleY);
        tf->qScaleX = qScaleX;
        tf->qScaleY = qScaleY;
        SpriteAnim_Step(s);
        SpriteXform_Apply(s, tf);

        if (!(p->moveState & MOVE_FLAG_DEAD)) {
            if (p->moveState & MOVE_FLAG_INVISIBLE) {
                return;
            }
            if ((p->hurtGraceFrames != 0) && (gStageData.timer & 2)) {
                return;
            }
        }
        SpriteDraw_Emit(s);
    } else if (p->identityBits.character == CHARACTER_TAILS) { // Tails => two tails
        s32 qScaleX, qScaleY;
        s32 qSpeedAirX, qSpeedAirY;
        qSpeedAirX = p->qSpeedAirX;
        qSpeedAirY = p->qSpeedAirY;
        if ((qSpeedAirX != 0) || (qSpeedAirY != 0)) {
            theta = (ArcTan2(qSpeedAirX, qSpeedAirY) >> 8) + (DEGREES_TO_TRIG_IDX(90) / 4);
        } else {
            if (p->moveState & MOVE_FLAG_FACING_LEFT) {
                theta = DEGREES_TO_TRIG_IDX(-90) / 4;
            } else {
                theta = DEGREES_TO_TRIG_IDX(+90) / 4;
            }
        }
        p->moveScratch.scratchBytes[1] = theta;
        tf->rotation = theta * 4;
        FRAME_BIT_LOWER(s, ROT_SCALE);
        s->frameFlags |= FRAME_BIT_FIELD(ROT_SCALE, 5) | FRAME_BIT_MASK_ROT_SCALE_ENABLE;
        if (!(p->moveState & MOVE_FLAG_FACING_LEFT)) {
            tf->qScaleX = Q(-1);
        } else {
            tf->qScaleX = Q(+1);
        }

        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            tf->qScaleX = -tf->qScaleX;
        }
        if (tf->qScaleX < Q(0)) {
            tf->x--;
        }
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            tf->qScaleY = Q(1);
            tf->rotation = (-(tf->rotation + DEGREES_TO_TRIG_IDX(90)) - DEGREES_TO_TRIG_IDX(90));
            tf->rotation = TRIG_WRAP_ANGLE(tf->rotation);
        } else {
            tf->qScaleY = Q(1);
        }
        qScaleX = FIXED_MUL_8(tf->qScaleX, p->qSpriteScaleX);
        qScaleY = FIXED_MUL_8(tf->qScaleY, p->qSpriteScaleY);
        tf->qScaleX = qScaleX;
        tf->qScaleY = qScaleY;
        SpriteAnim_Step(s);
        SpriteXform_Apply(s, tf);

        if (!(p->moveState & MOVE_FLAG_DEAD)) {
            if (p->moveState & MOVE_FLAG_INVISIBLE) {
                return;
            }
            if ((p->hurtGraceFrames != 0) && (gStageData.timer & 2)) {
                return;
            }
        }
        SpriteDraw_Emit(s);
    }
}

extern const s16 kPlayerMpSinglePakSpawnPoints[4][2]; // TODO: const data order
void PlayerSpawn_ApplyStartPoint(s32 levelIndex, s32 pid)
{
    PlayerActor *p;
    u8 warpId;

    p = &gPlayers[pid];
    warpId = gStageData.warpId;
    if (PLAY_MODE_IS_SOLO(ACTIVE_PLAY_MODE) || ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
        gStageData.spawnPosX = kStageRespawnPointsByLevel[levelIndex][warpId].x;
        gStageData.spawnPosY = kStageRespawnPointsByLevel[levelIndex][warpId].y;
    } else {
        if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
            gStageData.spawnPosX = kStageRespawnPointsByLevel[levelIndex][warpId].x;
            gStageData.spawnPosY = kStageRespawnPointsByLevel[levelIndex][warpId].y;
        } else {
            s16 singlePakSpawns[4][2]; // TODO: const data order
            memcpy(singlePakSpawns, kPlayerMpSinglePakSpawnPoints, sizeof(singlePakSpawns));
            if (gStageData.playerIndex == pid) {
                gStageData.spawnPosX = singlePakSpawns[warpId][0];
                gStageData.spawnPosY = singlePakSpawns[warpId][1];
            }
        }
    }
    gStageData.checkpointTime = 0;
    gStageData.hadTimeOver = 0;
    p->qSpeedGround = 0;
    if ((ACTIVE_PLAY_MODE == GAME_MODE_CREDITS_DEMO) && (pid == 0)) {
        switch (levelIndex) {
            case 13:
            case 24:
            case 35:
            case 45:
            case 55:
                p->qSpeedGround = 0;
                break;
        }
    }
    p->qWorldX = -1;
    p->qWorldY = -1;
    p->bodyDraw = &gPlayerBodyDrawBlocks[pid];
    if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
        switch (p->identityBits.character) {
            case CHARACTER_TAILS:
                p->limbsDraw = &gPlayerTailsDrawBlock;
                break;
            case CHARACTER_CREAM:
                p->limbsDraw = &gPlayerCreamDrawBlock;
                break;
            default:
                p->limbsDraw = NULL;
                break;
        }
    } else {
        p->limbsDraw = NULL;
    }
}

void Player_ResetForSpawn(PlayerActor *p)
{
    s32 wordsLeft;
    s32 *cursor;
    void (*callback)(PlayerActor *);

    p->qWorldX = Q(gStageData.spawnPosX);
    p->qWorldY = Q(gStageData.spawnPosY);
    if ((ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) && (gStageData.zone == 8)) {
        if (p == &gPlayers[PLAYER_SLOT_A]) {
            callback = PlayerSuperSonic_StateSpawn;
        } else {
            callback = PlayerEggman_StateSpawn;
        }
        p->stateFn = callback;
    } else {
        p->stateFn = Player_EnterSpawnWait;
    }
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    p->moveState = MOVE_FLAG_IGNORE_INPUT;
    if (((gStageData.mapId == LEVEL_ID_OF(ZONE_INDEX_1, ACT_SLOT_CHAO_GARDEN)) && (gStageData.warpId == 0))
        || ((gStageData.mapId == LEVEL_ID_OF(ZONE_INDEX_0, ACT_SLOT_FACTORY)) && (gStageData.warpId == 1))) {
        p->moveState |= MOVE_FLAG_FACING_LEFT;
    }

    p->spriteOffsetX = 6;
    p->spriteOffsetY = 0xE;
    p->layer = PLAYER_LAYER_ID_BACK;
    p->qMaxSpeed = Q(9.5);
    p->qTopSpeed = Q(7.5);
    p->qAcceleration = 8;
    p->qBrakeDeceleration = 0x40;
    p->identityBits.animState = PAS_IDLE;
    p->identityBits.prevAnimState = PAS_RESET;
    p->identityBits.animIndex = -1;
    p->identityBits.animPattern = -1;
    p->tagInputElapsed = 0;
    p->tagChargeElapsed = 0;
    p->tagJoinTimer = 0;
    p->qSpinRevSpeed = 0;
    p->ringCollectBlocked = 0;
    p->hurtGraceFrames = 0;
    p->starPowerFrames = 0;
    p->controlLockTimer = 0;
    p->idleLookTimer = DURATION_FRAMES(0, 6);
    p->cheeseLendTimer = 0;
    p->reserved58 = 0x3C;
    p->reserved59 = 0xA;
    p->airLeft = 0xE;
    p->airTickTimer = 0x3C;
    p->boostGauge = 0;
    p->speedShoesFrames = 0;
    p->dustSpawnCounter = 0;
    p->sfxTimer = 0;
    p->goalPoseDelay = 0;
    p->qSpriteScaleX = 0x100;
    p->qSpriteScaleY = 0x100;

    if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
        Player_UpdateRingSpeedFactor(p);
    }

#ifndef NON_MATCHING
    cursor = (s32 *)&p->rollJumpDelay[0];
    wordsLeft = sizeof(p->rollJumpDelay) / sizeof(*cursor);
    while (wordsLeft-- != 0) {
        *cursor = 0;
        cursor++;
    }
#else
    memset(p->rollJumpDelay, 0, sizeof(p->rollJumpDelay));
#endif
    p->rollJumpDelay[0] = 0x7F;
}

void PlayerAnim_StopLoopSfxOnAnimExit(PlayerActor *p)
{
    PlayerActor *partner;
    s16 prevAnimFlyA;
    s16 curAnimFlyA;
    s16 prevAnimGrind;
    s16 curAnimGrind;
    s16 prevAnimFlyB;
    s16 curAnimFlyB;
    u16 prevAnimFlyABits;
    u16 curAnimFlyABits;
    u16 unusedPrevAnimBits;
    u16 curAnimFlyBBits;

    partner = PLAYER_FROM_SLOT_B(PLAYER_SLOT_B);
    if ((p->identityBits.prevAnimState == PAS_TAILS_TAIL_SPIN) && (p->identityBits.animState != PAS_TAILS_TAIL_SPIN)) {
        PlayerSfx_Stop(p, SFX_TAIL_SPIN_LOOP);
    }
    if ((p->identityBits.prevAnimState == PAS_HANG_FROM_PARTNER) && ((p->identityBits.animState != PAS_HANG_FROM_PARTNER) || (partner->identityBits.animState == PAS_TAILS_FLY_TIRED))) {
        PlayerSfx_Stop(p, SFX_TAILS_FLYING);
    }
    prevAnimFlyABits = (u16)p->identityBits.prevAnimState;
    if (((u32)(u16)(prevAnimFlyABits - PAS_TAILS_FLY) <= 1U) || (prevAnimFlyA = (s16)prevAnimFlyABits, (prevAnimFlyA == 0xD1)) || (prevAnimFlyA == 0xD2) || (prevAnimFlyA == 0xD5)
        || (prevAnimFlyA == 0xD4)) {
        curAnimFlyABits = (u16)p->identityBits.animState;
        if ((u32)(u16)(curAnimFlyABits - PAS_TAILS_FLY) > 1U) {
            curAnimFlyA = (s16)curAnimFlyABits;
            if (curAnimFlyA != 0xD1) {
                if ((curAnimFlyA != 0xD2) && (curAnimFlyA != 0xD5) && (curAnimFlyA != 0xD4)) {
                    PlayerSfx_Stop(p, SFX_TAILS_FLYING);
                }
            }
        }
    }
    prevAnimGrind = p->identityBits.prevAnimState;
    if ((prevAnimGrind == PAS_GRIND) || (prevAnimGrind == PAS_SONIC_GRIND_WITH_AMY) || (prevAnimGrind == PAS_SONIC_GRIND_WITH_AMY_ALT)) {
        curAnimGrind = p->identityBits.animState;
        if ((curAnimGrind != PAS_GRIND) && (curAnimGrind != PAS_SONIC_GRIND_WITH_AMY) && (curAnimGrind != PAS_SONIC_GRIND_WITH_AMY_ALT)) {
            PlayerSfx_Stop(p, SFX_GRINDING);
        }
    }
    unusedPrevAnimBits = (u16)p->identityBits.prevAnimState;
    if (((u32)(u16)(p->identityBits.prevAnimState - PAS_TAILS_SWIM) <= 1U) || (prevAnimFlyB = (s16)p->identityBits.prevAnimState, (prevAnimFlyB == PAS_TAILS_SWIM_DASH))
        || (prevAnimFlyB == PAS_TAILS_SWIM_DASH_TURN)) {
        curAnimFlyBBits = (u16)p->identityBits.animState;
        if (curAnimFlyBBits != PAS_TAILS_SWIM && curAnimFlyBBits != PAS_TAILS_SWIM_TURN) {
            curAnimFlyB = (s16)curAnimFlyBBits;
            if (curAnimFlyB != 0xD9) {
                if (curAnimFlyB != 0xDA) {
                    PlayerSfx_Stop(p, SFX_TAILS_SWIM_LOOP);
                }
            }
        }
    }
    if (((u32)(u16)((u16)p->identityBits.prevAnimState - PAS_CREAM_FLY) <= 1U) && ((u32)(u16)((u16)p->identityBits.animState - PAS_CREAM_FLY) > 1U)) {
        PlayerSfx_Stop(p, SFX_CREAM_FLYING);
    }
    if ((p->identityBits.prevAnimState == PAS_AMY_SPIN_DASH) && (p->identityBits.animState != PAS_AMY_SPIN_DASH)) {
        PlayerSfx_Stop(p, SFX_AMY_SPINDASH_CHARGE);
    }
}

void Player_InitTeamAbilityFlags(PlayerActor *p, u8 charIndexPlayer, u8 charIndexPartner)
{
    s32 sp[PLAYABLE_COUNT][PLAYABLE_COUNT] = {
        [CHARACTER_SONIC] = {
             [CHARACTER_SONIC] = 0,   
             [CHARACTER_CREAM] = 0x40343,   
             [CHARACTER_TAILS] = 0x800043,    
             [CHARACTER_KNUCKLES] = 0x3804b,     
             [CHARACTER_AMY] = 0x601b,
        },
        [CHARACTER_CREAM] = {
            [CHARACTER_SONIC] = 0x8814b,          
            [CHARACTER_CREAM] = 0,     
            [CHARACTER_TAILS] = 0x40c2,     
            [CHARACTER_KNUCKLES] = 0xc1d2,   
            [CHARACTER_AMY] = 0x82611au
        },
        [CHARACTER_TAILS] = {
            [CHARACTER_SONIC] = 0xa00043,   
            [CHARACTER_CREAM] = 0x200342,          
            [CHARACTER_TAILS] = 0,   
            [CHARACTER_KNUCKLES] = 0x4080ca,   
            [CHARACTER_AMY] = 0x20619a,
        },
        [CHARACTER_KNUCKLES] = {
            [CHARACTER_SONIC] = 0x100943,   
            [CHARACTER_CREAM] = 0x100cc2,   
            [CHARACTER_TAILS] = 0x1009ca,          
            [CHARACTER_KNUCKLES] = 0,   
            [CHARACTER_AMY] = 0x12709a,
        },
        [CHARACTER_AMY] =  {
            [CHARACTER_SONIC] = 0x2615b,   
            [CHARACTER_CREAM] = 0x80619c,     
            [CHARACTER_TAILS] = 0xa19c,    
            [CHARACTER_KNUCKLES] = 0x26026,          
            [CHARACTER_AMY] = 0,
        }
    };

    if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
        p->teamAbilities = sp[charIndexPlayer][charIndexPartner];
    } else {
        p->teamAbilities = 0x42;
    }
}

// TODO: const data order
const s16 kPlayerMpSinglePakSpawnPoints[4][2] = {
    { 0x14A, 0x351 },
    { 0x640, 0x411 },
    { 0x0F0, 0x261 },
    { 0x4B8, 0x141 },
};

void PlayerAnim_ScaleRunAnimSpeed(PlayerActor *p, SpriteInstanceHb2 *s)
{
    s32 speed;

    speed = p->qSpeedGround;
    speed = (speed >> 5) + (speed >> 6);
    speed = ABS(speed);
    if (speed >= 8) {
        if (speed > SPRITE_PLAYBACK_RATE(8)) {
            speed = SPRITE_PLAYBACK_RATE(8);
        }
    } else {
        speed = 8;
    }
    s->playbackRate = speed;
}

void Player_UpdateRingSpeedFactor(PlayerActor *p)
{
    u16 rings = gStageData.ringCount;

    if (p->teamAbilities & 1) {
        if (rings > 149) {
            p->identityBits.ringSpeedTier = RING_TIER_OVER_149;
        } else if (rings > 99) {
            p->identityBits.ringSpeedTier = RING_TIER_OVER_99;
        } else if (rings > 49) {
            p->identityBits.ringSpeedTier = RING_TIER_OVER_49;
        } else if (rings > 10) {
            p->identityBits.ringSpeedTier = RING_TIER_OVER_10;
        } else {
            p->identityBits.ringSpeedTier = RING_TIER_BASE;
        }
    } else {
        p->identityBits.ringSpeedTier = 0;
    }
}

void Player_UpdateSpeedLimits(PlayerActor *p)
{
    u8 ringSpeedFactor = p->identityBits.ringSpeedTier;

    if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
        if ((p->identityBits.boostEngaged) && (p->teamAbilities & 1) && !(MOVE_FLAG_TAG_ACTION_CHARGED & p->moveState)) {
            p->qTopSpeed = Q(10);
            p->qMaxSpeed = Q(12);
        } else if (p->moveState & MOVE_FLAG_SPINNING) {
            p->qTopSpeed = Q(10);
            p->qMaxSpeed = Q(12);
        } else {
            p->qTopSpeed = Q(7.5);
            p->qMaxSpeed = Q(9.5);
        }

        p->qAcceleration = kPlayerRingSpeedAccel[ringSpeedFactor][0];
        p->qBrakeDeceleration = kPlayerRingSpeedAccel[ringSpeedFactor][1];

        if (p->speedShoesFrames != 0) {
            p->qAcceleration *= 2;
            p->qBrakeDeceleration *= 2;
            return;
        }
        if ((ACTIVE_PLAY_MODE == GAME_MODE_MP_MULTI_PACK) && (p->slowItemFrames != 0)) {
            p->qTopSpeed >>= 2;
            p->qMaxSpeed >>= 2;
            p->qAcceleration >>= 1;
            p->qBrakeDeceleration >>= 1;
        }
    } else {
        p->qTopSpeed = Q(7.5);
        p->qMaxSpeed = Q(9.5);
        p->qAcceleration = 0xC;
        p->qBrakeDeceleration = 0x40;
    }
}

void Player_UpdateBoostMode(PlayerActor *p)
{
    if (p->teamAbilities & 1) {
        if (p->identityBits.boostEngaged) {
            if (!(p->moveState & MOVE_FLAG_IN_AIR)) {
                p->boostGauge = kPlayerRingSpeedBoostThresholds[p->identityBits.ringSpeedTier];
                if (ABS(p->qSpeedGround) < Q(4.75)) {
                    PlayerBoost_Cancel(p);
                }
            }
        } else if (!(p->moveState & MOVE_FLAG_IN_AIR)) {
            if (ABS(p->qSpeedGround) >= p->qTopSpeed) {
                s16 boostEffectCounter = p->boostGauge;
                s16 newCounter = kPlayerRingSpeedBoostThresholds[p->identityBits.ringSpeedTier];
                if (boostEffectCounter >= newCounter) {
                    PlayerBoost_Activate(p);

                    if (p->identityBits.inputSource == 1) {
                        gCameraState.qMaxScrollSpeedX = Q(4);
                        PlayerSfx_Start(p, SFX_CHAR_BOOST);
                    }
                }
            } else {
                p->boostGauge = 0;
            }
        } else {
        block_14:
            p->boostGauge = 0;
        }
    }
}

void PlayerAnim_UpdateRunSpeedTier(PlayerActor *p)
{
    s32 qSpeedGround = ABS(p->qSpeedGround);

    if (qSpeedGround <= Q(1.25)) {
        p->identityBits.stateStep = 0;
    } else if (qSpeedGround <= Q(2.5)) {
        p->identityBits.stateStep = 1;
    } else if (qSpeedGround <= Q(4)) {
        p->identityBits.stateStep = 2;
    } else if ((qSpeedGround <= Q(7)) || (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED)) {
        p->identityBits.stateStep = 3;
    } else if (qSpeedGround <= Q(9)) {
        p->identityBits.stateStep = 4;
    } else {
        p->identityBits.stateStep = 5;
    }
}

void Player_TakeDamage(PlayerActor *p)
{
    u16 rings;

    if (!(gStageData.stageState == STAGE_STATE_FINISHED || gStageData.stageState == STAGE_STATE_RESULTS) && ((p->hurtGraceFrames <= 0)) && (p->starPowerFrames <= 0)) {
        if (p->moveState & MOVE_FLAG_GRINDING) {
            p->layer = PLAYER_LAYER_ID_BACK;
            PlayerSfx_Stop(p, SFX_GRINDING);
            p->moveState &= ~MOVE_FLAG_GRINDING;
        }

        p->qLookShiftY = 0;

        if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
            PlayerBoost_Cancel(p);

            if ((p->identityBits.inputSource != 2) && (gStageData.act != ACT_SLOT_SPECIAL_AREA && gStageData.act != ACT_SLOT_WORLD_MAP)
                && (gStageData.act != ACT_SLOT_BONUS_CAPSULE) && (gStageData.act != ACT_SLOT_BONUS_ENEMIES)) {
                if (0x30 & p->shieldFlags) {
                    p->shieldFlags &= 0xCF;
                } else if (gStageData.ringCount == 0) {
                    PlayerDeath_ApplyDeathState(p);
                    return;
                } else if (p->identityBits.inputSource == 1) {
                    rings = gStageData.ringCount;
                    gStageData.ringCount = 0;
                    RingBurst_ScatterFromPlayer(p, rings);
                    if ((PLAY_MODE_IS_LINKED(ACTIVE_PLAY_MODE)) && (p->identityBits.inputSource == 1)) {
                        MpSync_QueueRingScatterEvent(rings, gStageData.ringCount);
                    }
                }
            }
        }

        p->moveState &= ~MOVE_FLAG_ON_ENTITY;
        p->touchedSprite = NULL;
        PlayerState_AssignHandler(p, Player_StartHurtKnockback);
        p->hurtGraceFrames = 120;
    }
}

void Player_TickStatusTimers(PlayerActor *p)
{
    if (gStageData.stageState == STAGE_STATE_PLAYING) {
        if (p->identityBits.animState != PAS_HURT) {
            if (p->hurtGraceFrames > 0) {
                p->hurtGraceFrames--;
            }
        }

        if (p->starPowerFrames > 0) {
            if (--p->starPowerFrames == 0) {
                p->shieldFlags &= 0xBF;
            }
        }

        if (p->speedShoesFrames > 0) {
            p->speedShoesFrames--;
        }

        if (p->slowItemFrames > 0) {
            p->slowItemFrames--;
        }

        if (p->timerConfusion > 0) {
            p->timerConfusion--;
        }

        if (p->timerInvisibility > 0) {
            p->timerInvisibility--;
        }
    }
}

void Player_UpdateDrowning(PlayerActor *p)
{
    u8 unusedCount;

    if (p->identityBits.inputSource == 1) {
        bool32 shouldDrown = FALSE;
        // asm("mov r5, #0" : "=r"(var_r5));

        if ((gStageData.stageState == STAGE_STATE_PLAYING) && !(p->teamAbilities & 0x40000) && !(p->moveState & MOVE_FLAG_DEAD)) {
            if ((p->airTickTimer == 0) || (--p->airTickTimer == 0)) {
                if (p->airLeft == 0) {
                    shouldDrown = TRUE;
                    goto yeet;
                } else {
                    p->airLeft -= 1;
                    p->airTickTimer = 120;
                    PlayerFx_SpawnDrownCountdown(p, p->airLeft);
                }
            }

            if (shouldDrown) {
            yeet:
                asm("" ::"r"(shouldDrown));
                PlayerSfx_Start(p, SFX_DROWNING_WARNING);
                PlayerDeath_EnterDying(p);
            }
        }
    }
}

void Player_GroundSpeedToVelocity(PlayerActor *p)
{
    u8 *pGroundAngle;
    u8 groundAngle;
    s32 unusedMaxSpeed;
    u8 unusedAngle;
    s32 *pMaxGroundSpeed = &p->qMaxSpeed;
    s32 qSpeed;

    if (p->qSpeedGround > (s16)p->qMaxSpeed) {
        p->qSpeedGround = +p->qMaxSpeed;
    } else if (p->qSpeedGround < -(s16)p->qMaxSpeed) {
        p->qSpeedGround = -p->qMaxSpeed;
    }

    qSpeed = p->qSpeedGround;
    pGroundAngle = &p->rotation;

    p->qSpeedAirX = FIXED_MUL_8(COS_AS_Q8((groundAngle = *pGroundAngle) * 4), qSpeed);

    if (!(p->moveState & MOVE_FLAG_IN_AIR)) {
        p->qSpeedAirY = 0;
    }

    p->qSpeedAirY += FIXED_MUL_8(SIN_AS_Q8(groundAngle * 4), qSpeed);
}

s16 Player_TryJump(PlayerActor *p)
{
    u32 abilityFlags;
    u8 rampContact;
    u8 groundAngle;
    void (*callback)(PlayerActor *);

    groundAngle = p->rotation;
    if (p->newKeys & gStageData.padLayout.keyJump) {
        rampContact = Ramp_GetRideDirection(p);
        if (rampContact != 2) {
            if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                groundAngle = ((u32)(0 - ((groundAngle + 0x40) << 0x18)) >> 0x18);
                groundAngle = groundAngle - 0x40;
            }
            if (Player_ProbeTerrainTowardAngle((u8)(groundAngle + 0x80), p) > 3) {
                if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
                    if (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
                        if (rampContact != 0) {
                            p->qWorldY -= Q(2);
                        }
                        callback = Player_EnterTagChargedJump;
                    } else {
                        abilityFlags = p->teamAbilities;
                        if (0x40 & abilityFlags) {
                            if (rampContact != 0) {
                                p->qWorldY -= Q(2);
                            }
                            callback = Player_EnterSpinJump;
                        } else if (((abilityFlags & 6) == 4) && (DPAD_DOWN & p->heldKeys)) {
                            callback = PlayerAmy_StartCrouchLeap;
                        } else {
                            if (rampContact != 0) {
                                p->qWorldY -= Q(2);
                            }
                            callback = Player_EnterUncurledJump;
                        }
                    }
                    PlayerState_AssignHandler(p, callback);
                } else {
                    if (rampContact != 0) {
                        p->qWorldY -= Q(2);
                    }
                    PlayerState_AssignHandler(p, Player_EnterSpinJump);
                }

                if (MOVE_FLAG_ON_ENTITY & p->moveState) {
                    p->moveState &= ~MOVE_FLAG_ON_ENTITY;
                    p->touchedSprite = NULL;
                }
                return TRUE;
            }
        }
    }

    return FALSE;
}

void Player_ApplyAirSteering(PlayerActor *p)
{
    s32 forMatching;
    s32 airAccel;
    s32 topSpeed;
    s16 qSpeed;

    forMatching = p->qAcceleration * 2;
    airAccel = forMatching;

    topSpeed = p->qTopSpeed;
    if (p->identityBits.animState != PAS_HURT) {
        if (!(MOVE_FLAG_NO_AIR_CONTROL & p->moveState)) {
            qSpeed = p->qSpeedAirX;
            if (DPAD_LEFT & p->heldKeys) {
                if (!(MOVE_FLAG_AIR_TURN_LOCKED & p->moveState)) {
                    p->moveState |= MOVE_FLAG_FACING_LEFT;
                }

                qSpeed -= airAccel;
                if (qSpeed < -topSpeed) {
                    qSpeed += airAccel;
                    if (qSpeed > -topSpeed) {
                        qSpeed = -topSpeed;
                    }
                }
            } else if (DPAD_RIGHT & p->heldKeys) {
                if (!(MOVE_FLAG_AIR_TURN_LOCKED & p->moveState)) {
                    p->moveState &= ~MOVE_FLAG_FACING_LEFT;
                }
                qSpeed += airAccel;
                if (qSpeed > topSpeed) {
                    qSpeed -= airAccel;
                    if (qSpeed < topSpeed) {
                        qSpeed = topSpeed;
                    }
                }
            }
            p->qSpeedAirX = (s16)qSpeed;
        }
    }
}

void Player_AirCollideTerrain(PlayerActor *p)
{
    s16 qSpeedX;
    s16 qSpeedY;
    u8 heading;

    qSpeedY = (u16)p->qSpeedAirY;
    heading = (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) ? 0x80 : 0;
    qSpeedX = p->qSpeedAirX;
    if ((qSpeedX != 0) || (qSpeedY != 0)) {
        heading = ArcTan2(qSpeedX, (s16)qSpeedY) >> 0x8;
    }
    heading = ((heading - 0x20) & ~0x3F);
    switch (heading >> 6) {
        case 0:
            Player_AirCollideMovingDown(p);
            break;
        case 2:
            Player_AirCollideMovingUp(p);
            break;
        case 1:
            Player_AirCollideMovingLeft(p);
            break;
        case 3:
            Player_AirCollideMovingRight(p);
            break;
    }
}

bool16 Player_TryCrouchOrRoll(PlayerActor *p)
{
    if ((DPAD_ANY & p->heldKeys) == DPAD_DOWN) {
        if ((p->qSpeedGround == 0) && !((p->rotation + 0x20) & 0xC0) && !(p->moveState & (MOVE_FLAG_GRINDING | MOVE_FLAGS_JUMPING))) {
            PlayerState_AssignHandler(p, Player_EnterCrouch);
            return TRUE;
        }

        if (p->qSpeedGround <= -Q(0.5) || p->qSpeedGround >= +Q(0.5)) {
            if (!((MOVE_FLAG_GRINDING | MOVE_FLAGS_JUMPING) & p->moveState) && ((p->teamAbilities & 6) == 2)
                && !(p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED)) {
                PlayerState_AssignHandler(p, Player_EnterRoll);
                PlayerSfx_Start(p, SFX_SPIN_ATTACK);

                return TRUE;
            }
        }
    }

    return FALSE;
}

bool32 PlayerAnim_TriggerIdleWait(PlayerActor *p)
{
    PlayerTaskData *unkC4 = TASK_PAYLOAD(gRunningTask);
    PlayerActor *partner = PLAYER_FROM_SLOT_B(PLAYER_SLOT_B);

    if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
        if ((p->qSpeedGround == 0) && !((p->rotation + 0x20) & 0xC0) && !(p->heldKeys & gStageData.padLayout.keyTrick)
            && !(p->moveState
                 & (MOVE_FLAG_IGNORE_INPUT | MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_GRINDING | MOVE_FLAG_PUSHING | MOVE_FLAGS_JUMPING))) {
            u16 newAnim;
            if (p->idleLookTimer > 0) {
                p->idleLookTimer--;
            } else {
                if (unkC4->playerId == 0) {
                    p->identityBits.animState = PAS_IDLE_WAIT;
                } else if ((PLAY_MODE_IS_SOLO(ACTIVE_PLAY_MODE)) && (p->identityBits.character == CHARACTER_AMY)
                           && (partner->identityBits.character == CHARACTER_SONIC)) {
                    p->identityBits.animState = PAS_AMY_IDLE_WAIT_WITH_SONIC;
                } else {
                    p->identityBits.animState = PAS_IDLE_WAIT_PARTNER;
                }

                return TRUE;
            }
        } else {
            p->idleLookTimer = DURATION_FRAMES(0, 6);
        }
    }

    return FALSE;
}

s16 PlayerTag_HandleChargeInput(PlayerActor *p)
{
    if (ACTIVE_PLAY_MODE == PLAY_MODE_MP_ONE_CART) {
        return FALSE;
    }
    if (gStageData.mapId == 1) {
        return FALSE;
    }
    if (gStageData.mapId == 11) {
        return FALSE;
    }

    if (p->heldKeys & gStageData.padLayout.keyTrick) {
        if (MOVE_FLAG_TAG_ACTION_CHARGED & p->moveState) {
            return TRUE;
        }

        if (p->tagInputElapsed < TAG_ACTION_INPUT_WINDOW) {
            p->tagInputElapsed++;
        } else {
            if (!(p->moveState & MOVE_FLAG_TAG_ACTION_CHARGING)) {
                PlayerSfx_Start(p, SFX_TAG_ACTION_CHARGING);
            }
            p->moveState |= MOVE_FLAG_TAG_ACTION_CHARGING;

            if (p->tagChargeElapsed == TAG_ACTION_CHARGE_DURATION) {
                PlayerBoost_Cancel(p);
                PlayerTag_FinishChargeFx(p);

                if ((p->moveState & (MOVE_FLAG_ON_ENTITY | MOVE_FLAG_IN_AIR)) == MOVE_FLAG_IN_AIR) {
                    PlayerState_AssignHandler(p, Player_EnterTagChargedAirborne);
                } else {
                    PlayerState_AssignHandler(p, Player_EnterTagChargedGround);
                }

                PlayerSfx_Stop(p, SFX_TAG_ACTION_CHARGING);
                PlayerSfx_Start(p, SFX_TAG_ACTION_CHARGED);
                p->moveState &= ~(MOVE_FLAG_TAG_ACTION_CHARGING | MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAG_SPINNING);
                p->moveState |= MOVE_FLAG_TAG_ACTION_CHARGED;
                p->tagChargeElapsed = 0;
                return TRUE;
            }
        }
    } else {
        if ((p->teamAbilities & 0x800000) && (p->identityBits.launchedIntoAir) && (p->tagInputElapsed != 0)
            && (p->tagInputElapsed < TAG_ACTION_INPUT_WINDOW)) {
            p->identityBits.launchedIntoAir = 0;
            p->tagInputElapsed = 0;
            Player_TryStartAirTrick(p);
        } else {
            p->tagInputElapsed = 0;

            if (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
                PlayerActor *partner = PLAYER_FROM_SLOT_B(PLAYER_SLOT_B);
                PlayerTag_ExecuteTagAction(p);
                partner->moveState &= ~(MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_TAG_SUMMONED);
                p->moveState &= ~(MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_TAG_SUMMONED);
                PlayerTag_DestroyChargeFx(p);
                PlayerSfx_Stop(p, SFX_TAG_ACTION_CHARGING);
            } else {
                if (p->tagChargeElapsed != 0) {
                    PlayerSfx_Stop(p, SFX_TAG_ACTION_CHARGING);
                }
                PlayerTag_FinishChargeFx(p);
                p->moveState &= ~MOVE_FLAG_TAG_ACTION_CHARGING;
            }
            p->tagChargeElapsed = 0;
        }
    }

    return FALSE;
}

bool16 PlayerTag_CancelChargeOnSlope(PlayerActor *p)
{
    PlayerActor *partner;

    if ((p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) && ((p->rotation + 0x20) & 0xC0)) {
#ifndef NON_MATCHING
        switch (p->identityBits.animState) {
#else
        switch ((u32)p->identityBits.animState) {
#endif
            case PAS_RUN:
            case PAS_TAG_ACTION_RUN:
                p->identityBits.animState = PAS_RUN;
                PlayerState_AssignHandler(p, Player_EnterIdle);
                break;
            case PAS_TAG_ACTION_BRAKE:
                p->identityBits.animState = PAS_BRAKE;
                PlayerState_AssignHandler(p, Player_EnterIdle);
                break;
            case PAS_IDLE:
            case PAS_TAG_ACTION_IDLE:
            case PAS_TAG_ACTION_TURN:
                p->identityBits.animState = PAS_IDLE;
                PlayerState_AssignHandler(p, Player_EnterIdle);
                break;
            case PAS_TAG_ACTION_JUMP:
                if (p->teamAbilities & 0x40) {
                    p->identityBits.animState = PAS_SPIN_JUMP_FAST;
                } else {
                    p->identityBits.animState = PAS_JUMP;
                }

                PlayerState_AssignHandler(p, Player_EnterFall);
                break;
        }
        partner = PLAYER_FROM_SLOT_B(PLAYER_SLOT_B);
        partner->moveState &= ~(MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_TAG_SUMMONED);
        p->moveState &= ~(MOVE_FLAG_TAG_ACTION_CHARGED | MOVE_FLAG_TAG_SUMMONED);
    }

    return 0;
}

void Player_CollideGroundWalls(PlayerActor *p)
{
    s32 quadrant;
    s32 qWallDist;
    s32 qNewWorldX;
    s32 hitWall;
    s8 probeOffset;
    u8 probeAngle;
    s16 i;

    hitWall = 0;
    for (i = 0; i < 2; i++) {
        probeOffset = 0x40;
        if (p->qSpeedGround != 0) {
            if (p->qSpeedGround > 0) {
                probeOffset = 0xC0;
            }
        } else if (!(p->moveState & MOVE_FLAG_FACING_LEFT)) {
            probeOffset = -0x40;
        }

        if (i != 0) {
            if (ABS(p->qSpeedGround) <= Q(3)) {
                probeOffset += 0x80;
            } else {
                continue;
            }
        }

        probeAngle = p->rotation;
        probeAngle += probeOffset;
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            probeAngle += 0x40;
            probeAngle = ((-(probeAngle << 0x18)) >> 0x18);
            probeAngle -= 0x40;
        }
        qWallDist = Q(Player_ProbeTerrainAtAngle(probeAngle, p));

        if (qWallDist <= 0) {
            hitWall = 1;
            quadrant = (s32)((probeAngle + 0x20) & 0xC0) >> 6;
            switch (quadrant) {
                case 0:
                    p->qWorldY += qWallDist;
                    p->rotation = (u8)quadrant;
                    if (i == 0) {
                        p->qSpeedAirY = 0;
                        p->qSpeedGround = 0;
                    }
                    break;
                case 1:
                    qNewWorldX = p->qWorldX - qWallDist;
                    goto block_28;
                case 2:
                    p->qWorldY -= qWallDist;
                    p->rotation = 0;
                    if (i == 0) {
                        p->qSpeedAirY = 0;
                        p->qSpeedAirX = 0;
                        p->qSpeedGround = 0;
                    }
                    p->moveState |= MOVE_FLAG_IN_AIR;
                    break;
                case 3:
                    qNewWorldX = p->qWorldX + qWallDist;
                block_28:
                    p->qWorldX = qNewWorldX;
                    if (i == 0) {
                        if (!(MOVE_FLAG_TAG_ACTION_CHARGED & p->moveState)) {
                            p->moveState |= MOVE_FLAG_PUSHING;
                        }
                        p->qSpeedAirX = 0;
                        p->qSpeedGround = 0;
                    }
                    break;
            }
        }
    }

    if (hitWall != 0) {
        p->reserved99 = 0;
        p->reserved9A = 0;
    }
}

void Player_GrindBounceOffWall(PlayerActor *p)
{
    u8 savedSensorAngles[2];
    s32 quadrant;
    s32 qWallDist;
    s32 unusedValue;
    s32 probeOffset;
    struct _anonymous *unusedStrc;
    u8 probeAngle;
    u8 *unusedPtrA;
    u8 *unusedPtrB;
    s32 qSpeedGround;
    s32 qSpeedX;
    s32 qSpeedY;

    probeOffset = 0x40;
    if (!(p->moveState & MOVE_FLAG_FACING_LEFT)) {
        probeOffset = 0xC0;
    }
    probeAngle = p->rotation + probeOffset;
    savedSensorAngles[0] = p->identityBits.sensorRotationA;
    savedSensorAngles[1] = p->identityBits.sensorRotationB;
    qWallDist = Q(Player_ProbeTerrainAtAngle(probeAngle, p));
    p->identityBits.sensorRotationA = savedSensorAngles[0];
    p->identityBits.sensorRotationB = savedSensorAngles[1];
    if (qWallDist <= 0) {
        quadrant = (s32)((probeAngle + 0x20) & 0xC0) >> 6;
        switch (quadrant) {
            case 0:
                p->qWorldY += qWallDist;
                qSpeedY = p->qSpeedAirY;
                p->qSpeedAirY = -qSpeedY;
                break;
            case 1:
                p->qWorldX -= qWallDist;
                qSpeedX = p->qSpeedAirX;
                p->qSpeedAirX = -qSpeedX;
                break;
            case 2:
                p->qWorldY -= qWallDist;
                qSpeedY = p->qSpeedAirY;
                p->qSpeedAirY = -qSpeedY;
                qSpeedX = p->qSpeedAirX;
                p->qSpeedAirX = -qSpeedX;
                break;
            case 3:
                p->qWorldX += qWallDist;
                qSpeedX = p->qSpeedAirX;
                p->qSpeedAirX = -qSpeedX;
                break;
        }
        qSpeedGround = p->qSpeedGround;
        p->qSpeedGround = -qSpeedGround;
        p->reserved99 = 0;
        p->reserved9A = 0;
    }
}

s16 Player_EnforceStageBounds(PlayerActor *p)
{
    s16 result;
    s32 qWorldX;
    s32 qWorldY;
    s32 camUnk10, camUnk14;
    s32 prevX, prevY;
    struct CameraState *cam = &gCameraState;

    qWorldX = p->qWorldX;
    qWorldY = p->qWorldY;
    result = 0;

    if (p->moveState & MOVE_FLAG_DEAD) {
        return TRUE;
    }

    if ((Player_HasFallenIntoPit(p) << 0x10) != 0) {
        p->moveState |= MOVE_FLAG_DEAD;
        if (p->moveState & MOVE_FLAG_UNDERWATER) {
            p->qSpeedAirY = -0x2A0;
        } else {
            p->qSpeedAirY = -0x4E0;
        }

        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            qWorldY = Q(cam->limitTop);
        } else {
            qWorldY = Q(cam->limitBottom) - 1;
        }
        PlayerDeath_ApplyDeathState(p);
        result = 1;
    }

    camUnk10 = cam->limitTop;
    camUnk14 = cam->limitBottom;
    prevX = qWorldX;
    prevY = qWorldY;

    qWorldX = CLAMP_TO_S32(qWorldX, Q(cam->limitLeft + 12), Q(cam->maxX) - Q(11) - 1);
    qWorldY = CLAMP_TO_S32(qWorldY, Q(camUnk10), Q(camUnk14) - 1);

    if (qWorldX != prevX) {
        p->qSpeedAirX = 0;
        p->qSpeedGround = 0;
    }
    if (qWorldY != prevY) {
        p->qSpeedAirY = 0;
        p->qSpeedGround = 0;
    }
    p->qWorldX = qWorldX;
    p->qWorldY = qWorldY;

    return result;
}

void Player_ApplySlopeGravity(PlayerActor *p)
{
    s32 sinValue;
    s32 shiftedAngle;
    s32 qSpeed;

    shiftedAngle = (p->rotation + 0x60) & 0xFF;
    if (shiftedAngle < (u8)-0x40) {
        if (!(p->moveState & MOVE_FLAG_SPINNING)) {
            qSpeed = (SIN_AS_Q8(p->rotation * 4) * 3) >> 5;
            if (p->qSpeedGround != 0) {
                p->qSpeedGround += qSpeed;
            }
        } else {
            if (p->qSpeedGround != 0) {
                sinValue = SIN_AS_Q8(p->rotation * 4) * 60;
                qSpeed = I(sinValue);

                if (p->qSpeedGround > 0) {
                    if (qSpeed <= 0) {
                        qSpeed = I(sinValue) >> 2;
                    }
                } else if (qSpeed >= 0) {
                    qSpeed = I(sinValue) >> 2;
                }

                p->qSpeedGround += qSpeed;
            }
        }
    }
}

void Player_ApplyGrindSlopeAndInput(PlayerActor *p)
{
    p->qSpeedGround += ((SIN_AS_Q8(p->rotation * 4) * 5) >> 5);

    if (DPAD_LEFT & p->heldKeys) {
        if (p->qSpeedGround < 0 || p->qSpeedGround > Q(1)) {
            p->qSpeedGround -= Q(8. / 256.);
        }
    } else if (DPAD_RIGHT & p->heldKeys) {
        if ((p->qSpeedGround + Q(1)) < Q(0) || (p->qSpeedGround + Q(1)) > Q(1)) {
            p->qSpeedGround += Q(8. / 256.);
        }
    }
}

void Player_CheckLedgeBalance(PlayerActor *p)
{
    u8 leftFloorAngle, rightFloorAngle;
    s16 unusedValue;
    s32 worldX;
    s32 worldY;
    s32 rightFloorDist;
    s32 leftFloorDist;
    s8 *unusedPtrA;
    s8 *unusedPtrB;
    s8 *unusedPtrC;
    u8 worldX_2;
    u8 unusedByte;
    u8 *unusedPtrD;
    u8 *unusedPtrE;
    void (*unusedCallback)(PlayerActor *);

    worldX = I(p->qWorldX);
    worldY = I(p->qWorldY);
    if (ACTIVE_PLAY_MODE == PLAY_MODE_MP_ONE_CART) {
        return;
    }

    if (ABS(p->qSpeedGround) >= Q(0.5)) {
        return;
    }

    if (Terrain_ScanSurfaceDistance(worldY + p->spriteOffsetY, worldX, p->layer, 8, NULL, Terrain_ProbeTileAngleAlongY) < 9) {
        return;
    }
    if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
        {
            s32 y = worldY - p->spriteOffsetY;
            s32 v = worldX - 2;
            leftFloorDist = Terrain_ScanSurfaceDistance(y, v - p->spriteOffsetX, p->layer, -8, &leftFloorAngle, Terrain_ProbeTileAngleAlongY);
        }
        {
            s32 y = worldY - p->spriteOffsetY;
            s32 v = worldX + 2;
            rightFloorDist = Terrain_ScanSurfaceDistance(y, v + p->spriteOffsetX, p->layer, -8, &rightFloorAngle, Terrain_ProbeTileAngleAlongY);
        }
    } else {
        {
            s32 y = worldY + p->spriteOffsetY;
            s32 v = worldX - 2;
            leftFloorDist = Terrain_ScanSurfaceDistance(y, v - p->spriteOffsetX, p->layer, 8, &leftFloorAngle, Terrain_ProbeTileAngleAlongY);
        }
        {
            s32 y = worldY + p->spriteOffsetY;
            s32 v = worldX + 2;
            rightFloorDist = Terrain_ScanSurfaceDistance(y, v + p->spriteOffsetX, p->layer, 8, &rightFloorAngle, Terrain_ProbeTileAngleAlongY);
        }
    }
    if ((leftFloorDist > 8) && (rightFloorDist == 0) && ((rightFloorAngle == 0xFF) || (rightFloorAngle == 1) || (rightFloorAngle == 0x7F) || (rightFloorAngle == 0x81))) {
        if (p->moveState & MOVE_FLAG_FACING_LEFT) {
            PlayerState_AssignHandler(p, Player_EnterEdgeBalanceForward);
        } else {
            PlayerState_AssignHandler(p, Player_EnterEdgeBalanceBackward);
        }
    } else if ((leftFloorDist == 0) && (rightFloorDist > 8) && ((leftFloorAngle == 0xFF) || (leftFloorAngle == 1) || (leftFloorAngle == 0x7F) || (leftFloorAngle == 0x81))) {
        if (p->moveState & MOVE_FLAG_FACING_LEFT) {
            PlayerState_AssignHandler(p, Player_EnterEdgeBalanceBackward);
        } else {
            PlayerState_AssignHandler(p, Player_EnterEdgeBalanceForward);
        }
    }
}

void Player_UpdateWaterContact(PlayerActor *p)
{
    u16 waterSurfaceY;
    s32 crossedSurface;
    s8 *unusedPtr;
    u32 unusedFlagsA;
    u32 unusedFlagsB;

    crossedSurface = 0;
    if ((Water_ContainsPoint(I(p->qWorldX), I(p->qWorldY), (s16 *)&waterSurfaceY) << 0x10) != 0) {
        if (!(p->moveState & MOVE_FLAG_UNDERWATER)) {
            crossedSurface = 1;
            p->qSpeedAirX >>= 2;
            p->qSpeedAirY >>= 2;
        }
        p->moveState |= MOVE_FLAG_UNDERWATER;
    } else {
        if (MOVE_FLAG_UNDERWATER & p->moveState) {
            crossedSurface = 1;
        }
        p->moveState &= ~MOVE_FLAG_UNDERWATER;
        p->airLeft = 0xE;
        p->airTickTimer = 0x78;
    }
    if ((crossedSurface != 0) && (gStageData.stageState == STAGE_STATE_PLAYING) && !(p->moveState & MOVE_FLAG_DEAD)) {
        PlayerFx_SpawnWaterSplash(p, waterSurfaceY);
        PlayerSfx_Start(p, SFX_WATER_SPLASH);
    }
    Player_UpdateDrowning(p);
}

s32 Player_UpdateSurfaceFloat(PlayerActor *p)
{
    s16 waterSurfaceY;
    s32 unusedValue;
    s32 inputResult;
    u16 unusedSpeedA;
    u16 zeroSpeed;
    u16 unusedSpeedB;
    u32 unusedFlagsA;
    u32 unusedFlagsB;

    inputResult = 0;
    Water_ContainsPoint(I(p->qWorldX), I(p->qWorldY) + p->spriteOffsetY, &waterSurfaceY);
    if ((p->qWorldY > Q(waterSurfaceY)) || (p->qSpeedAirY > 0)) {
        p->qSpeedAirY -= Q(16. / 256.);
    } else {
        p->qWorldY = Q(waterSurfaceY);
        p->qSpeedAirY = 0;
    }

    if (DPAD_RIGHT & p->heldKeys) {
        if (p->moveState & MOVE_FLAG_FACING_LEFT) {
            p->moveState &= ~MOVE_FLAG_FACING_LEFT;
            zeroSpeed = 0;
            p->qSpeedAirX = zeroSpeed;
            inputResult = 3;
        } else if (p->qSpeedAirX < +Q(1)) {
            p->qSpeedAirX += 8;
            inputResult = 1;
        } else {
            inputResult = 1;
        }
    } else if (DPAD_LEFT & p->heldKeys) {
        if (!(p->moveState & MOVE_FLAG_FACING_LEFT)) {
            p->moveState |= MOVE_FLAG_FACING_LEFT;
            p->qSpeedAirX = 0;
            inputResult = 3;
        } else {
            if (p->qSpeedAirX > -Q(1)) {
                p->qSpeedAirX -= Q(8. / 256.);
            }

            inputResult = 1;
        }
    } else if (DPAD_UP & p->heldKeys) {
        p->qSpeedAirX >>= 1;
        if (p->qSpeedAirY != 0) {
            p->qSpeedAirY -= Q(32. / 256.);
        }
        inputResult = 2;
    } else if (DPAD_DOWN & p->heldKeys) {
        inputResult = 4;
    } else {
        p->qSpeedAirX >>= 1;
    }

    Player_AirCollideTerrain(p);
    p->moveState &= ~MOVE_FLAG_PUSHING;
    return inputResult;
}

bool32 Player_TryGroundAttack(PlayerActor *p)
{
    PlayerActor *partner;
    s16 unusedTimerCopy;
    s16 *unusedTimerPtr;
    u32 unusedFlagsA;
    u32 unusedFlagsB;
    u32 unusedFlagsC;
    u32 unusedFlagsD;
    u32 unusedFlagsE;
    u32 unusedFlagsF;
    u32 unusedFlagsG;
    u32 unusedFlagsH;
    void (*unusedCallback)(PlayerActor *);

    if (ACTIVE_PLAY_MODE == PLAY_MODE_MP_ONE_CART) {
        return 0;
    }
    if ((s32)((p->rotation + 0x40) << 0x18) <= 0) {
        return 0;
    }
    if (!(p->newKeys & gStageData.padLayout.attack)) {
        return 0;
    }

    switch (p->identityBits.character) { /* irregular */
        case CHARACTER_SONIC: {
            PlayerTag_CancelChargeBeforeAction(p);

            if (p->cheeseLendTimer != 0) {
                PlayerState_AssignHandler(p, PlayerTag_StartSharedCheeseAttack);
                Cheese_RequestAction(0xD, p);
                return 1;
            }

            switch (p->teamAbilities & 0x18) {
                case 0:
                    PlayerState_AssignHandler(p, PlayerSonic_StartSomersault);
                    return 1;
                case 8:
                    PlayerState_AssignHandler(p, PlayerSonic_StartFireSomersault);
                    return 1;
                case 0x18:
                    PlayerState_AssignHandler(p, Player_StartHammerAttack);
                    return 1;
            }
        } break;

        case CHARACTER_CREAM: {
            PlayerTag_CancelChargeBeforeAction(p);

            switch (p->teamAbilities & 0x18) {
                case 0:
                    PlayerState_AssignHandler(p, PlayerCream_StartCheeseAttack);
                    return 1;
                case 8:
                    PlayerState_AssignHandler(p, PlayerCream_StartCheeseAttackWithSonic);
                    return 1;
                case 0x10:
                    PlayerState_AssignHandler(p, PlayerCream_StartCheeseAttackWithKnuckles);
                    return 1;
                case 0x18:
                    PlayerState_AssignHandler(p, Player_StartHammerAttack);
                    return 1;
            }
        } break;

        case CHARACTER_TAILS: {
            PlayerTag_CancelChargeBeforeAction(p);

            if (p->cheeseLendTimer != 0) {
                PlayerState_AssignHandler(p, PlayerTag_StartSharedCheeseAttack);
                Cheese_RequestAction(0xD, p);
                return 1;
            }

            switch (p->teamAbilities & 0x18) {
                case 0:
                    PlayerState_AssignHandler(p, PlayerTails_StartTailAttack);
                    return 1;
                case 8:
                    PlayerState_AssignHandler(p, PlayerTails_StartTailSpin);
                    return 1;
                case 0x18:
                    PlayerState_AssignHandler(p, Player_StartHammerAttack);
                    return 1;
            }
        } break;

        case CHARACTER_KNUCKLES: {
            PlayerTag_CancelChargeBeforeAction(p);

            if (p->cheeseLendTimer == 0) {
                switch (p->teamAbilities & 0x18) {
                    case 0:
                        PlayerState_AssignHandler(p, PlayerKnuckles_StartPunchCombo);
                        return 1;
                    case 8:
                        PlayerState_AssignHandler(p, PlayerKnuckles_StartUppercut);
                        return 1;
                    case 0x18:
                        PlayerState_AssignHandler(p, Player_StartHammerAttack);
                        return 1;
                }
            } else {
                PlayerState_AssignHandler(p, PlayerTag_StartSharedCheeseAttack);
                Cheese_RequestAction(0xD, p);
                return 1;
            }
        } break;

        case CHARACTER_AMY: {
            unusedTimerPtr = &p->cheeseLendTimer;
            unusedTimerCopy = p->cheeseLendTimer;
            if (p->cheeseLendTimer != 0) {
                PlayerTag_CancelChargeBeforeAction(p);

                PlayerState_AssignHandler(p, PlayerTag_StartSharedCheeseAttack);
                Cheese_RequestAction(0xD, p);
                return 1;
            } else if (((DPAD_ANY & p->heldKeys) == DPAD_DOWN) && (p->teamAbilities & 0x20)) {
                PlayerTag_CancelChargeBeforeAction(p);

                PlayerState_AssignHandler(p, PlayerAmy_StartHammerJump);
                return 1;
            } else {
                PlayerTag_CancelChargeBeforeAction(p);

                switch (p->teamAbilities & 0x18) {
                    case 0:
                        PlayerState_AssignHandler(p, PlayerAmy_StartGroundSlam);
                        return 1;
                    case 0x18:
                        PlayerState_AssignHandler(p, Player_StartHammerAttack);
                        return 1;
                }
            }
        } break;
    }

    return 0;
}

#ifndef NON_MATCHING // TODO: Fake-match
void PlayerMp_CollideWithPlayers(PlayerActor *p)
{
    s16 dx;
    s16 dy;
    register s32 i asm("sb");
    register s32 iShift asm("r8");
    s32 param2;

    register PlayerActor *partner asm("sl") = PLAYER_FROM_SLOT_B(PLAYER_SLOT_B);
    if ((p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 5)) {
        return;
    }
    if (gStageData.stageState != STAGE_STATE_PLAYING) {
        return;
    }
    if (p->hurtGraceFrames != 0) {
        return;
    }
    if (p->moveState & MOVE_FLAG_TAG_SUMMONED) {
        return;
    }

    i = 0;
loop_top:
    {
        register s32 iLo asm("r3");
        register s32 iShifted asm("r0");
        s32 idx;
        PlayerActor *playerLoop;
        asm("mov %0, %1" : "=l"(iLo) : "r"(i));
        iShifted = iLo << 16;
        idx = iShifted >> 16;
        playerLoop = &gPlayers[idx];
        iShift = iShifted;
        if (playerLoop == p) {
            goto loop_next;
        }
        if (playerLoop->identityBits.inputSource == 5) {
            goto loop_next;
        }
        if (playerLoop->identityBits.inputSource == 2) {
            goto loop_next;
        }
        if (MOVE_FLAG_TAG_SUMMONED & playerLoop->moveState) {
            goto loop_next;
        }
        if (p->moveState & MOVE_FLAG_NO_PLAYER_BUMP) {
            goto loop_next;
        }
        if (playerLoop->moveState & MOVE_FLAG_NO_PLAYER_BUMP) {
            goto loop_next;
        }
        dx = I(p->qWorldX - playerLoop->qWorldX);
        dy = I(p->qWorldY - playerLoop->qWorldY);
        if (ABS(dx) > 0x40) {
            goto loop_next;
        }
        if (ABS(dy) > 0x40) {
            goto loop_next;
        }
        asm("" ::: "r6");
        if ((param2 = Player_CalcPlayerContact(playerLoop, 1, p, 1))) {
            register StageSession *sd1 asm("r6") = &gStageData;
            if (sd1->playMode != PLAY_MODE_MP_ONE_CART) {
                PlayerMp_BounceOffPlayer(p, param2);
                return;
            } else if (p->identityBits.animState != PAS_SPIN_DASH) {
                register s32 off30 asm("r3");
                register s32 anim0 asm("r0");
                asm("mov %0, #0x30" : "=l"(off30));
                asm("ldrsh %0, [%1, %2]" : "=l"(anim0) : "l"(playerLoop), "l"(off30));
                if (anim0 == 0xA) {
                    register StageSession *sd2 asm("r2");
                    u8 gm;
                    PlayerMp_BounceOffPlayer(p, param2);
                    {
                        register s16 *fi asm("r0") = &playerLoop->hurtGraceFrames;
                        *fi = 120;
                    }
                    sd2 = &gStageData;
                    gm = sd2->playMode;
                    asm("cmp %0, #7\n\tbeq 1f\n\tb .Lsub_8015A44_ret\n1:" :: "l"(gm), "r"(sd2) : "cc");
                    goto line158;
                } else {
                    PlayerMp_BounceOffPlayer(p, param2);
                    return;
                }
            } else if (playerLoop->identityBits.animState != PAS_SPIN_DASH) {
                Player_TakeDamage(p);
                {
                    u8 opp = sd1->vsRivalIndex;
                    if ((opp != idx) && (opp != sd1->playerIndex)) {
                        return;
                    }
                    {
                        register s32 tmpI asm("r3");
                        asm("mov %0, %1" : "=l"(tmpI) : "r"(i));
                        asm("lsl r0, %0, #24\n\tb .Lsub_8015A44_bb40" :: "l"(tmpI) : "r0");
                    }
                }
            line158:
                {
                    register StageSession *sd2 asm("r2");
                    register u8 opp asm("r1");
                    register s32 sh asm("r3");
                    register s32 idx30 asm("r0");
                    asm("" : "=r"(sd2));
                    opp = sd2->vsRivalIndex;
                    asm("mov %0, %1" : "=l"(sh) : "r"(iShift));
                    idx30 = sh >> 16;
                    if ((opp == idx30) || (opp == sd2->playerIndex)) {
                        MpSync_QueueOpponentChoiceEvent(sd2->playerIndex);
                        SinglePakChao_AttachToPlayer(p);
                    }
                }
                return;
            } else {
                PlayerMp_BounceOffPlayer(p, param2);
                return;
            }
        } else if ((param2 = Player_CalcPlayerContact(playerLoop, 1, p, 0))) {
            if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
                if (playerLoop != partner) {
                    Player_TakeDamage(p);
                } else {
                    PlayerMp_BounceOffPlayer(p, param2);
                }
            } else {
                Player_TakeDamage(p);
                if ((gStageData.vsRivalIndex == idx) || (gStageData.vsRivalIndex == gStageData.playerIndex)) {
                    register s32 tmpI asm("r1");
                    asm("mov %0, %1" : "=l"(tmpI) : "r"(i));
                    asm("lsl r0, %0, #24\n.Lsub_8015A44_bb40:\n\tlsr r0, r0, #24\n\tbl MpSync_QueueOpponentChoiceEvent"
                        :: "l"(tmpI)
                        : "r0", "r1", "r2", "r3", "ip", "lr", "cc", "memory");
                    SinglePakChao_AttachToPlayer(playerLoop);
                }
            }
            return;
        } else if ((param2 = Player_CalcPlayerContact(playerLoop, 0, p, 1))) {
            PlayerMp_BounceOffPlayer(p, param2);
            {
                register s16 *fi asm("r0") = &playerLoop->hurtGraceFrames;
                *fi = 120;
            }
            if (ACTIVE_PLAY_MODE == PLAY_MODE_MP_ONE_CART) {
                if ((gStageData.vsRivalIndex == idx) || (gStageData.vsRivalIndex == gStageData.playerIndex)) {
                    MpSync_QueueOpponentChoiceEvent(gStageData.playerIndex);
                    SinglePakChao_AttachToPlayer(p);
                }
            }
            return;
        } else if ((param2 = Player_CalcPlayerContact(playerLoop, 0, p, 0))) {
            PlayerMp_BounceOffPlayer(p, param2);
            return;
        }
    }
loop_next:
    {
        s32 nextSh = iShift + 0x10000;
        register s32 nextI asm("r3");
        asm("lsr %0, %1, #16" : "=l"(nextI) : "l"(nextSh));
        i = nextI;
        if ((nextSh >> 16) <= 3) {
            goto loop_top;
        }
    }
    asm(".Lsub_8015A44_ret:");
}
#else
void PlayerMp_CollideWithPlayers(PlayerActor *p)
{
    s16 dx;
    s16 dy;
    s16 i;
    s32 param2;

    PlayerActor *partner = PLAYER_FROM_SLOT_B(PLAYER_SLOT_B);
    if ((p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 5)) {
        return;
    }
    if (gStageData.stageState != STAGE_STATE_PLAYING) {
        return;
    }
    if (p->hurtGraceFrames != 0) {
        return;
    }
    if (p->moveState & MOVE_FLAG_TAG_SUMMONED) {
        return;
    }

    for (i = 0; i < 4; i++) {
        PlayerActor *playerLoop = &gPlayers[i];
        if (playerLoop == p) {
            continue;
        }

        if (playerLoop->identityBits.inputSource == 5) {
            continue;
        }
        if (playerLoop->identityBits.inputSource == 2) {
            continue;
        }

        if (MOVE_FLAG_TAG_SUMMONED & playerLoop->moveState) {
            continue;
        }
        if (p->moveState & MOVE_FLAG_NO_PLAYER_BUMP) {
            continue;
        }
        if (playerLoop->moveState & MOVE_FLAG_NO_PLAYER_BUMP) {
            continue;
        }
        dx = I(p->qWorldX - playerLoop->qWorldX);
        dy = I(p->qWorldY - playerLoop->qWorldY);
        if (ABS(dx) > 0x40) {
            continue;
        }
        if (ABS(dy) > 0x40) {
            continue;
        }
        if ((param2 = Player_CalcPlayerContact(playerLoop, 1, p, 1))) {
            if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
                PlayerMp_BounceOffPlayer(p, param2);
                break;
            } else if (p->identityBits.animState != PAS_SPIN_DASH) {
                if (playerLoop->identityBits.animState == PAS_SPIN_DASH) {
                    PlayerMp_BounceOffPlayer(p, param2);
                    playerLoop->hurtGraceFrames = 120;

                    if (ACTIVE_PLAY_MODE == PLAY_MODE_MP_ONE_CART) {
                        if ((gStageData.vsRivalIndex == i) || (gStageData.vsRivalIndex == gStageData.playerIndex)) {
                            MpSync_QueueOpponentChoiceEvent(gStageData.playerIndex);
                            SinglePakChao_AttachToPlayer(p);
                        }
                    }
                    break;
                } else {
                    PlayerMp_BounceOffPlayer(p, param2);
                    break;
                }
            } else if (playerLoop->identityBits.animState != PAS_SPIN_DASH) {
                Player_TakeDamage(p);
                if ((gStageData.vsRivalIndex == i) || (gStageData.vsRivalIndex == gStageData.playerIndex)) {
                    MpSync_QueueOpponentChoiceEvent(i);
                    SinglePakChao_AttachToPlayer(playerLoop);
                }
                break;
            } else {
                PlayerMp_BounceOffPlayer(p, param2);
                break;
            }
        } else if ((param2 = Player_CalcPlayerContact(playerLoop, 1, p, 0))) {
            if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
                if (playerLoop != partner) {
                    Player_TakeDamage(p);
                } else {
                    PlayerMp_BounceOffPlayer(p, param2);
                }
            } else {
                Player_TakeDamage(p);
                if ((gStageData.vsRivalIndex == i) || (gStageData.vsRivalIndex == gStageData.playerIndex)) {
                    MpSync_QueueOpponentChoiceEvent(i);
                    SinglePakChao_AttachToPlayer(playerLoop);
                }
            }

            break;
        } else if ((param2 = Player_CalcPlayerContact(playerLoop, 0, p, 1))) {
            PlayerMp_BounceOffPlayer(p, param2);
            playerLoop->hurtGraceFrames = 120;
            if (ACTIVE_PLAY_MODE == PLAY_MODE_MP_ONE_CART) {
                if ((gStageData.vsRivalIndex == i) || (gStageData.vsRivalIndex == gStageData.playerIndex)) {
                    MpSync_QueueOpponentChoiceEvent(gStageData.playerIndex);
                    SinglePakChao_AttachToPlayer(p);
                }
            }

            break;
        } else if ((param2 = Player_CalcPlayerContact(playerLoop, 0, p, 0))) {
            PlayerMp_BounceOffPlayer(p, param2);
            break;
        }
    }
}
#endif

const s16 kPlayerMpBounceSpeeds[PLAYABLE_COUNT][2] = {
    [CHARACTER_SONIC] = { 0x0160, 0x02C0 },    [CHARACTER_CREAM] = { 0x01C0, 0x0380 }, [CHARACTER_TAILS] = { 0x01A0, 0x0340 },
    [CHARACTER_KNUCKLES] = { 0x0140, 0x0280 }, [CHARACTER_AMY] = { 0x0180, 0x0300 },
};

void PlayerMp_BounceOffPlayer(PlayerActor *p, u32 hitFlags)
{
    s16 *unusedInvulnPtr;

    unusedInvulnPtr = &p->hurtGraceFrames;
    p->hurtGraceFrames = 4;
    if (0xC0000 & hitFlags) {
        if (0x40000 & hitFlags) {
            p->qSpeedAirX = +kPlayerMpBounceSpeeds[p->identityBits.character][0];
        } else {
            p->qSpeedAirX = -kPlayerMpBounceSpeeds[p->identityBits.character][0];
        }
    }
    if (!(0x20000 & hitFlags)) {
        p->qSpeedAirY = -kPlayerMpBounceSpeeds[p->identityBits.character][1];
    } else {
        p->qSpeedAirY = 0;
    }
    if (p->moveState & MOVE_FLAG_GRINDING) {
        p->layer = 1;
        PlayerSfx_Stop(p, SFX_GRINDING);
        p->moveState &= ~MOVE_FLAG_GRINDING;
    }

    if (p->identityBits.character == CHARACTER_KNUCKLES) {
#ifndef NON_MATCHING
        switch (p->identityBits.animState) {
#else
        switch ((u32)p->identityBits.animState) {
#endif
            case PAS_KNUCKLES_WATER_FLOAT:
            case PAS_KNUCKLES_WATER_FLOAT_TURN:
            case PAS_KNUCKLES_WATER_FLOAT_LOOK_UP:
                p->identityBits.animState = PAS_FALL;
                goto done;
        }
    } else if (p->identityBits.character == CHARACTER_CREAM) {
#ifndef NON_MATCHING
        switch (p->identityBits.animState) {
#else
        switch ((u32)p->identityBits.animState) {
#endif
            case PAS_CREAM_WATER_FLOAT:
            case PAS_CREAM_WATER_FLOAT_TURN:
            case PAS_CREAM_WATER_FLOAT_LOOK_UP:
            case PAS_CREAM_WATER_FLOAT_MOVE:
                p->identityBits.animState = PAS_FALL;
                goto done;
        }
    }
    if (p->identityBits.animState == PAS_POLE_SLIDE) {
        p->identityBits.animState = PAS_FALL;
    }
done:
    PlayerState_AssignHandler(p, Player_EnterFall);
}

s32 PlayerMp_IsInFreeState(PlayerActor *p)
{
    s16 i;

    if ((ACTIVE_PLAY_MODE != GAME_MODE_MP_MULTI_PACK) || (gStageData.stageState != STAGE_STATE_PLAYING)
        || (p->moveState & (MOVE_FLAG_MP_NOT_READY | MOVE_FLAG_OBJECT_CONTROLLED | MOVE_FLAG_IGNORE_INPUT | MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_EXITING_ACT))
        || (gCameraState.maxX != kCameraMapLimits[gStageData.mapId][0])
        || (gCameraState.limitBottom != kCameraMapLimits[gStageData.mapId][1])) {
        return FALSE;
    } else {
        PlayerStateFn callbacks[] = { Player_EnterGoalReached,
                                       PlayerState_GoalAutoWalk,
                                       Player_EnterGoalReachedRemote,
                                       PlayerState_GoalCoast,
                                       Player_EnterGoalVictoryPose,
                                       PlayerState_GoalVictoryPose,
                                       Player_EnterGoalRunOffRight,
                                       PlayerState_GoalRunOffRight,
                                       PlayerGimmick_GrabLiftHandle,
                                       PlayerState_Halted,
                                       PlayerDeath_ApplyDeathState,
                                       PlayerState_DeadAwaitRespawn,
                                       Player_StartDeathWithLeader,
                                       PlayerState_DeadWithLeader,
                                       PlayerGimmick_EnterWaterCannon,
                                       PlayerGimmick_StateWaterCannonLoad,
                                       PlayerGimmick_EnterSuctionDashUp,
                                       PlayerGimmick_EnterSuctionDashDown,
                                       PlayerGimmick_EnterSuctionDashLeft,
                                       PlayerGimmick_EnterSuctionDashRight,
                                       PlayerGimmick_InitSuctionIntake,
                                       PlayerGimmick_StateSuctionDashAlign,
                                       PlayerGimmick_StateSuctionTravel,
                                       PlayerGimmick_EnterSuctionShotUp,
                                       PlayerGimmick_EnterSuctionShotDown,
                                       PlayerGimmick_EnterSuctionShotLeft,
                                       PlayerGimmick_EnterSuctionShotRight,
                                       PlayerGimmick_StateSuctionExitApproach,
                                       PlayerGimmick_StateSuctionShotFly,
                                       PlayerGimmick_EnterOmochaoPickUp,
                                       PlayerGimmick_EnterOmochaoSitDown,
                                       PlayerGimmick_StateOmochaoHold,
                                       PlayerGimmick_EnterMazeAimVertical,
                                       PlayerGimmick_EnterMazeAimHorizontal,
                                       PlayerGimmick_StateMazeEntryVertical,
                                       PlayerGimmick_StateMazeAimHorizontal,
                                       PlayerGimmick_EnterMazeCorner,
                                       PlayerGimmick_StateMazeCornerTurn,
                                       PlayerGimmick_StateMazeTravel,
                                       PlayerGimmick_EnterMazeExit,
                                       PlayerGimmick_StateMazeExitApproach,
                                       PlayerGimmick_StateMazeExitPop,
                                       PlayerIceLauncher_EnterLaunch,
                                       PlayerGimmick_StateIceLauncherLoad,
                                       PlayerGimmick_StateIceLauncherFlight,
                                       PlayerIceLauncher_ResolveLanding,
                                       PlayerGimmick_StateRideUfoPlatform,
                                       PlayerGimmick_StateBouncyBarHold,
                                       PlayerGimmick_StateIceSlide,
                                       PlayerGimmick_EnterPandaCart,
                                       PlayerGimmick_StatePandaCart,
                                       PlayerGimmick_EnterMinecart,
                                       PlayerGimmick_StateMinecart,
                                       NULL };

        for (i = 0; callbacks[i] != NULL; i++) {
            if (p->stateFn == callbacks[i]) {
                return FALSE;
            }
        }
    }

    return TRUE;
}

bool32 Player_TryAirAttack(PlayerActor *p)
{
    PlayerActor *partner;

    if (p->newKeys & gStageData.padLayout.attack) {
        switch (p->identityBits.character) {
            case CHARACTER_SONIC: {
                if (p->cheeseLendTimer != 0) {
                    PlayerTag_CancelChargeBeforeAction(p);
                    PlayerState_AssignHandler(p, PlayerTag_StartSharedCheeseAirAttack);
                    Cheese_RequestAction(0xD, p);
                    return 1;
                }

                switch (DPAD_ANY & p->heldKeys) {
                    case DPAD_UP:
                        if (0x10000 & p->teamAbilities) {
                            PlayerTag_CancelChargeBeforeAction(p);
                            PlayerState_AssignHandler(p, PlayerSonic_EnterUpwardDash);
                            return 1;
                        }
                        break;
                    case DPAD_DOWN:
                        if (0x20000 & p->teamAbilities) {
                            PlayerTag_CancelChargeBeforeAction(p);
                            PlayerState_AssignHandler(p, PlayerSonic_EnterBoundAttack);
                            return 1;
                        }
                        break;
                }

                switch (0xC000 & p->teamAbilities) {
                    case 0x4000:
                        if (!(p->moveState & MOVE_FLAG_SPINNING)) {
                            PlayerTag_CancelChargeBeforeAction(p);
                            PlayerState_AssignHandler(p, Player_StartAirCurl);
                            return 1;
                        } else {
                            return 0;
                        }
                    case 0x8000:
                        PlayerTag_CancelChargeBeforeAction(p);
                        PlayerState_AssignHandler(p, PlayerSonic_StartAirAttack);
                        return 1;
                }

            } break;

            case CHARACTER_CREAM: {
                if (((DPAD_ANY & p->heldKeys) == DPAD_DOWN) && (0x20000 & p->teamAbilities)) {
                    PlayerTag_CancelChargeBeforeAction(p);
                    PlayerState_AssignHandler(p, Player_StartTrickDownCreamTails);
                    return 1;
                }

                switch (p->teamAbilities & 0xC000) {
                    case 0x4000:
                        PlayerTag_CancelChargeBeforeAction(p);
                        PlayerState_AssignHandler(p, PlayerCream_StartAirCheeseAttackVariant0);
                        return 1;
                    case 0x8000:
                        PlayerTag_CancelChargeBeforeAction(p);
                        PlayerState_AssignHandler(p, PlayerCream_StartAirCheeseAttackVariant1);
                        return 1;
                    case 0xC000:
                        PlayerTag_CancelChargeBeforeAction(p);
                        PlayerState_AssignHandler(p, PlayerCream_StartAirCheeseAttackVariant2);
                        return 1;
                }
            } break;

            case CHARACTER_TAILS: {
                if (p->cheeseLendTimer != 0) {
                    PlayerTag_CancelChargeBeforeAction(p);
                    PlayerState_AssignHandler(p, PlayerTag_StartSharedCheeseAirAttack);
                    Cheese_RequestAction(0xD, p);
                    return 1;
                }

                switch (p->teamAbilities & 0xC000) {
                    case 0x4000:
                        if (p->moveState & MOVE_FLAG_SPINNING) {
                            return 0;
                        }
                        PlayerTag_CancelChargeBeforeAction(p);
                        PlayerState_AssignHandler(p, Player_StartAirCurl);
                        return 1;
                    case 0x8000:
                        PlayerTag_CancelChargeBeforeAction(p);
                        PlayerState_AssignHandler(p, PlayerTails_StartAirTailAttack);
                        return 1;
                }
            } break;

            case CHARACTER_KNUCKLES: {
                if (p->cheeseLendTimer != 0) {
                    PlayerTag_CancelChargeBeforeAction(p);

                    PlayerState_AssignHandler(p, PlayerTag_StartSharedCheeseAirAttack);
                    Cheese_RequestAction(0xD, p);
                    return 1;
                }
                if (((DPAD_ANY & p->heldKeys) == DPAD_DOWN) && (0x20000 & p->teamAbilities)) {
                    PlayerTag_CancelChargeBeforeAction(p);
                    PlayerState_AssignHandler(p, PlayerKnuckles_StartDrillClaw);
                    return 1;
                }
                if ((0xC000 & p->teamAbilities) != 0x4000) {
                    return 0;
                }

                if (!(p->moveState & MOVE_FLAG_SPINNING)) {
                    PlayerTag_CancelChargeBeforeAction(p);
                    PlayerState_AssignHandler(p, Player_StartAirCurl);
                    return 1;
                } else {
                    return 0;
                }
            } break;

            case CHARACTER_AMY: {
                if (p->cheeseLendTimer != 0) {
                    PlayerTag_CancelChargeBeforeAction(p);

                    PlayerState_AssignHandler(p, PlayerTag_StartSharedCheeseAirAttack);
                    Cheese_RequestAction(0xD, p);
                    return 1;
                }

                if (((DPAD_ANY & p->heldKeys) == DPAD_DOWN) && (0x20000 & p->teamAbilities)) {
                    PlayerTag_CancelChargeBeforeAction(p);
                    PlayerState_AssignHandler(p, PlayerAmy_StartHammerDrop);
                    return 1;
                }

                switch (0xC000 & p->teamAbilities) {
                    case 0x4000:
                        PlayerTag_CancelChargeBeforeAction(p);
                        PlayerState_AssignHandler(p, PlayerAmy_StartAirHammer);
                        return 1;
                    case 0x8000:
                        PlayerTag_CancelChargeBeforeAction(p);
                        PlayerState_AssignHandler(p, PlayerAmy_StartAirHammerHop);
                        return 1;
                }
            } break;
        }
    }

    return 0;
}

bool32 Player_TryAirJumpAbility(PlayerActor *p)
{
    PlayerActor *partner;

    if (!(p->newKeys & gStageData.padLayout.keyJump)) {
        return 0;
    }
    switch (p->identityBits.character) {
        case CHARACTER_SONIC: {
            if ((p->teamAbilities & 0x180) != 0x100) {
                return 0;
            }
            PlayerTag_CancelChargeBeforeAction(p);

            if (p->homingTargetDistSq != -1U) {
                PlayerState_AssignHandler(p, Player_StartHomingAttack);
                Player_StartHomingAttack(p);
            } else {
                PlayerState_AssignHandler(p, PlayerSonic_StartJumpDash);
                PlayerSonic_StartJumpDash(p);
            }

            return 1;
        } break;

        case CHARACTER_CREAM: {
            PlayerTag_CancelChargeBeforeAction(p);

            switch (p->teamAbilities & 0x180) { /* switch 1; irregular */
                case 0x80:
                    PlayerState_AssignHandler(p, PlayerCream_StartUmbrellaGlide);
                    return 1;
                case 0x100:
                    if (p->moveState & MOVE_FLAG_UNDERWATER) {
                        return 0;
                    }
                    PlayerState_AssignHandler(p, PlayerCream_StartFlying);
                    return 1;
                case 0x180:
                    if (p->moveState & MOVE_FLAG_UNDERWATER) {
                        return 0;
                    }
                    PlayerState_AssignHandler(p, PlayerCream_StartFlying);
                    return 1;
            }
        } break;

        case CHARACTER_TAILS: {
            if (p->moveState & MOVE_FLAG_UNDERWATER) {
                if (0x200000 & p->teamAbilities) {
                    PlayerTag_CancelChargeBeforeAction(p);

                    PlayerState_AssignHandler(p, PlayerTails_StartSwimming);
                    return 1;
                } else if (!(p->teamAbilities & 0x400000)) {
                    return 0;
                }
                PlayerTag_CancelChargeBeforeAction(p);
                PlayerState_AssignHandler(p, PlayerTails_StartDashSwim);
                return 1;
            } else {
                PlayerTag_CancelChargeBeforeAction(p);

                switch (p->teamAbilities & 0x180) {
                    case 0x0:
                        PlayerState_AssignHandler(p, PlayerTails_StartFlying);
                        return 1;
                    case 0x80:
                        PlayerState_AssignHandler(p, PlayerTails_StartGlide);
                        return 1;
                    case 0x100:
                        if (p->homingTargetDistSq != -1U) {
                            PlayerState_AssignHandler(p, Player_StartHomingAttack);
                            Player_StartHomingAttack(p);
                        } else {
                            PlayerState_AssignHandler(p, PlayerTails_StartVerticalFlight);
                            PlayerTails_StartVerticalFlight(p);
                        }
                        return 1;
                    case 0x180:
                        PlayerState_AssignHandler(p, PlayerTails_StartAttackFlight);
                        return 1;
                }
            }
        } break;

        case CHARACTER_KNUCKLES: {
            PlayerTag_CancelChargeBeforeAction(p);
            if (p->moveState & MOVE_FLAG_UNDERWATER) {
                PlayerState_AssignHandler(p, PlayerKnuckles_StartSwimGlide);
                return 1;
            }

            switch (p->teamAbilities & 0x180) { /* switch 3; irregular */
                case 0x80:
                    PlayerState_AssignHandler(p, PlayerKnuckles_StartGlide);
                    return 1;
                case 0x100:
                    PlayerState_AssignHandler(p, PlayerKnuckles_StartKnuckleheadDash);
                    return 1;
                case 0x180:
                    PlayerState_AssignHandler(p, PlayerKnuckles_StartAirPunch);
                    return 1;
            }
        } break;

        case CHARACTER_AMY: {
            PlayerTag_CancelChargeBeforeAction(p);

            switch (p->teamAbilities & 0x180) { /* switch 4; irregular */
                case 0x80:
                    PlayerState_AssignHandler(p, PlayerAmy_StartAirPause);
                    return 1;
                case 0x100:
                    PlayerState_AssignHandler(p, PlayerAmy_StartAirDash);
                    return 1;
                case 0x180:
                    PlayerState_AssignHandler(p, PlayerAmy_StartFloat);
                    return 1;
            }
        } break;
    }

    return 0;
}

void Player_InhaleAirBubble(PlayerActor *p)
{
    PlayerState_AssignHandler(p, PlayerGimmick_StartBreathingAirBubble);
    PlayerSfx_Start(p, SFX_AIR_BUBBLE_BREATH);
    p->airLeft = 14;
    p->airTickTimer = 120;
}

void Player_MoveByVelocity(PlayerActor *p)
{
    p->qWorldX += p->qSpeedAirX;

    if ((p->moveState ^ p->moveStateSnapshot) & MOVE_FLAG_GRAVITY_FLIPPED) {
        p->qSpeedAirY = -p->qSpeedAirY;
    }

    // TODO/BUG(Jace):
    // From what I understand, this check only properly works
    // if p->qSpeedAirY is positive, because the check was not done on an absolute value.
    p->qSpeedAirY = MIN(p->qSpeedAirY, Q(15));

    if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
        p->qWorldY -= p->qSpeedAirY;
    } else {
        p->qWorldY += p->qSpeedAirY;
    }
}

bool16 Player_TryCrouchJumpMove(PlayerActor *p)
{
    if ((p->identityBits.animState != PAS_LOOK_DOWN) || !(p->newKeys & gStageData.padLayout.keyJump)) {
        return FALSE;
    }

    if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
        switch (p->teamAbilities & 6) {
            case 2:
                PlayerState_AssignHandler(p, Player_EnterSpindash);
                break;
            case 4:
                PlayerState_AssignHandler(p, PlayerAmy_StartCrouchLeap);
                break;
            case 6:
                PlayerState_AssignHandler(p, PlayerAmy_StartSpindash);
                break;
            default:
                return FALSE;
        }
    } else {
        PlayerState_AssignHandler(p, Player_EnterSpindash);
    }

    return TRUE;
}

void Player_SlipOnSteepSlope(PlayerActor *p)
{
    if (p->controlLockTimer != 0) {
        p->controlLockTimer--;
    } else if ((p->rotation + 0x20) & 0xC0) {
        if (ABS(p->qSpeedGround) < Q(1.875)) {
            PlayerState_AssignHandler(p, Player_EnterFall);
            p->controlLockTimer = 30;
        }
    }
}

void Player_ApplyGravity(PlayerActor *p)
{
    if (p->moveState & MOVE_FLAG_UNDERWATER) {
        p->qSpeedAirY += Q(0.046875);
    } else {
        p->qSpeedAirY += Q(0.1640625);
    }
}

void Player_AirCollideFloorAndCeiling(PlayerActor *p)
{
    if (p->qSpeedAirY >= 0) {
        Player_AirLandOnFloor(p);
        Player_AirLandOnCeiling(p);
    } else {
        Player_AirLandOnCeiling(p);
        Player_AirLandOnFloor(p);
    }

    if (!(MOVE_FLAG_IN_AIR & p->moveState)) {
        p->moveState = p->moveState & ((u32)~MOVE_FLAG_NO_WALL_COLLISION);
    }
}

void Player_LevelAirRotation(PlayerActor *p)
{
    s32 angle;

    angle = (s8)p->rotation;
    if (angle < 0) {
        angle += 2;
        if (angle > 0) {
            angle = 0;
        }
    } else if (angle > 0) {
        angle -= 2;
        if (angle < 0) {
            angle = 0;
        }
    }
    p->rotation = angle;
}

bool16 Player_TryLookUp(PlayerActor *p)
{
    if ((DPAD_ANY & p->heldKeys) == DPAD_UP) {
        if ((p->qSpeedGround == 0) && !((p->rotation + 0x20) & 0xC0) && !(p->moveState & (MOVE_FLAG_GRINDING | MOVE_FLAGS_JUMPING))) {
            PlayerState_AssignHandler(p, Player_EnterLookUp);
            return 1;
        }
    }
    return 0;
}

// TODO: Implementation of PlayerTag_CancelChargeBeforeAction() ?
//       Unlikely, because it's called a lot, instead of not getting called ever.
void PlayerTag_AbortCharge(PlayerActor *p)
{
    PlayerActor *partner;
    u32 curMoveState;

    partner = PLAYER_FROM_SLOT_B(PLAYER_SLOT_B);
    PlayerTag_FinishChargeFx(p);
    PlayerSfx_Stop(p, SFX_TAG_ACTION_CHARGING);
    if (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGING) {
        p->tagChargeElapsed = 0;
        p->moveState &= ~MOVE_FLAG_TAG_ACTION_CHARGING;
    }
    curMoveState = p->moveState;
    if (MOVE_FLAG_TAG_ACTION_CHARGED & curMoveState) {
        p->moveState = curMoveState & ~MOVE_FLAG_TAG_ACTION_CHARGED;
        partner->qWorldX = p->qWorldX;
        partner->qWorldY = p->qWorldY;
        partner->moveState &= ((u32)~MOVE_FLAG_TAG_SUMMONED);
    }
}

u32 Player_HasFallenIntoPit(PlayerActor *p)
{
    struct CameraState *cam = &gCameraState;
    s32 qWorldY = p->qWorldY;

    if ((p == &gPlayers[gStageData.playerIndex]) || (gStageData.stageState != STAGE_STATE_INTRO)) {
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            if (qWorldY <= Q(cam->limitTop)) {
                return 1U;
            }
            return 0U;
        }
        if (qWorldY < (Q(cam->limitBottom) - 1)) {
            return 0U;
        }
        return 1U;
    }
    return 0U;
}

void Player_LandOnObjectIfStanding(PlayerActor *p)
{
    if (((MOVE_FLAG_ON_ENTITY | MOVE_FLAG_IN_AIR) & p->moveState) == MOVE_FLAG_ON_ENTITY) {
        if ((ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) && (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED)) {
            PlayerState_AssignHandler(p, Player_EnterTagChargedGround);
        } else {
            PlayerState_AssignHandler(p, Player_EnterIdle);
        }
        p->qSpeedGround = p->qSpeedAirX;
        p->rotation = 0;
    }
}

bool32 Player_TryAirAction(PlayerActor *p)
{
    s32 moveState;

    if ((ACTIVE_PLAY_MODE == PLAY_MODE_MP_ONE_CART) || (moveState = p->moveState, (p->moveState & MOVE_FLAG_ATTACK_ACTION))
        || (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) || (!Player_TryAirAttack(p) && !Player_TryAirJumpAbility(p))) {
        return 0;
    }
    return 1;
}

void PlayerFx_SpawnSpindashDust(PlayerActor *p)
{
    PlayerFxOwnedSpriteParam *strc;
    SpriteInstance *s;

    strc = TASK_PAYLOAD(Tasks_Spawn(PlayerFxSpindashDust_Task, sizeof(PlayerFxOwnedSpriteParam), 0x3100U, 0U, PlayerFxSpindashDust_OnDestroy));
    strc->p = p;
    s = &strc->s;
    s->tiles = VramHeap_Acquire(0x14);
    s->frameFlags = 0x1000;
    if (!(p->moveState & MOVE_FLAG_FACING_LEFT)) {
        s->frameFlags |= 0x400;
        s->frameFlags |= 0x1000;
    }
    if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
        s->frameFlags |= 0x800;
    }
    s->animId = 0x533;
    s->x = 0;
    s->y = 0;
    s->oamOrderBits = 0;
    s->qFrameTimer = 0;
    s->lastAnimId = -1;
    s->variant = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
}

void PlayerFx_SpawnBrakeDust(PlayerActor *p)
{
    s16 unusedValue;
    PlayerFxWorldSprite *strc;
    SpriteInstance *s;

    strc = TASK_PAYLOAD(Tasks_Spawn(PlayerFxWorldSprite_Task, sizeof(PlayerFxWorldSprite), 0x3100U, 0U, PlayerFxBrakeDust_OnDestroy));
    s = &strc->s;
    s->tiles = VramHeap_Acquire(4);
    s->frameFlags = 0x1000;
    s->animId = 0x534;
    s->x = 0;
    s->y = 0;
    s->oamOrderBits = 0;
    s->qFrameTimer = 0;
    s->lastAnimId = -1;
    s->variant = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;

    strc->worldX = I(p->qWorldX);
    if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
        strc->worldY = I(p->qWorldY) - 14;
    } else {
        strc->worldY = I(p->qWorldY) + 14;
    }
}

void PlayerFx_SpawnGrindSparks(PlayerActor *p)
{
    PlayerFxWorldSprite *strc;
    SpriteInstance *s;
    SpriteInstanceHb2 *s2;

    strc = TASK_PAYLOAD(Tasks_Spawn(PlayerFxWorldSprite_Task, sizeof(PlayerFxWorldSprite), 0x3100U, 0U, PlayerFxGrindSparks_OnDestroy));
    s = &strc->s;
    s->tiles = VramHeap_Acquire(20);
    s->frameFlags = p->bodyDraw->s.frameFlags & 0x3000;
    if (p->qSpeedGround > 0) {
        s->frameFlags |= 0x400;
    }
    s->animId = ANIMATION_GRINDING;
    s->x = 0;
    s->y = 0;
    s->oamOrderBits = p->bodyDraw->s.oamOrderBits + 0x40;
    s->qFrameTimer = 0;
    s->lastAnimId = -1;
    s->variant = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;

    strc->worldX = I(p->qWorldX);
    strc->worldY = I(p->qWorldY) + 14;
}

void PlayerFx_SpawnGrindSparksAlt(PlayerActor *p)
{
    PlayerFxWorldSprite *strc;
    SpriteInstance *s;
    SpriteInstanceHb2 *s2;

    strc = TASK_PAYLOAD(Tasks_Spawn(PlayerFxWorldSprite_Task, sizeof(PlayerFxWorldSprite), 0x3100U, 0U, PlayerFxGrindSparks_OnDestroy));
    s = &strc->s;
    s->tiles = VramHeap_Acquire(25);
    s->frameFlags = p->bodyDraw->s.frameFlags & 0x3000;
    if (p->qSpeedGround > 0) {
        s->frameFlags |= 0x400;
    }
    s->animId = ANIMATION_GRIND_SPARKS_ALT;
    s->x = 0;
    s->y = 0;
    s->oamOrderBits = p->bodyDraw->s.oamOrderBits + 0x40;
    s->qFrameTimer = 0;
    s->lastAnimId = -1;
    s->variant = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;

    strc->worldX = I(p->qWorldX);
    strc->worldY = I(p->qWorldY) + 14;
}

void PlayerFx_SpawnWaterSplash(PlayerActor *p, s16 newY)
{
    s16 unusedValue;
    PlayerFxWorldSprite *strc;
    SpriteInstance *s;

    strc = TASK_PAYLOAD(Tasks_Spawn(PlayerFxWaterSplash_Task, sizeof(PlayerFxWorldSprite), 0x3100U, 0U, PlayerFxWaterSplash_OnDestroy));
    s = &strc->s;
    s->tiles = VramHeap_Acquire(12);
    s->frameFlags = 0x0000;
    s->animId = 0x3CB;
    s->x = 0;
    s->y = 0;
    s->oamOrderBits = 0;
    s->qFrameTimer = 0;
    s->lastAnimId = -1;
    s->variant = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;

    strc->worldX = I(p->qWorldX);
    strc->worldY = newY;
}

void PlayerFx_StartWaterRunSpray(PlayerActor *p)
{
    PlayerFxOwnedSpriteParam *strc;
    SpriteInstance *s;

    if (p->taskWaterRunFx == 0) {
        p->taskWaterRunFx = Tasks_Spawn(PlayerFxWaterRun_Task, sizeof(PlayerFxOwnedSpriteParam), 0x3100U, 0U, PlayerFxWaterRun_OnDestroy);
        strc = TASK_PAYLOAD(p->taskWaterRunFx);
        strc->p = p;
        strc->effectParam = I(p->qWorldY);
        s = &strc->s;
        s->tiles = VramHeap_Acquire(12);
        s->frameFlags = 0x1000;
        if (!(p->moveState & MOVE_FLAG_FACING_LEFT)) {
            s->frameFlags |= 0x400;
            s->frameFlags |= 0x1000;
        }
        s->animId = ANIMATION_WATER_RUNNING_PARTICLES;
        s->x = 0;
        s->y = 0;
        s->oamOrderBits = 0;
        s->qFrameTimer = 0;
        s->lastAnimId = -1;
        s->variant = 0;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;
    }
}

void PlayerFx_SpawnWarpRingBurst(PlayerActor *p)
{
    SpriteInstance *s;
    s16 unusedS16;
    s16 particle;
    s32 unusedS32A;
    s32 unusedS32B;
    u16 unusedU16;
    PlayerFxSparkleBurst *strc;
    u16 theta;
    void *vram;
    void **unusedVramPtr;

    strc = TASK_PAYLOAD(Tasks_Spawn(PlayerFxSparkleBurst_Task, sizeof(PlayerFxSparkleBurst), 0x3100U, 0U, PlayerFxSpindashDust_OnDestroy));
    vram = VramHeap_Acquire(0xD);
    strc->vram = vram;
    strc->originWorldX = I(p->qWorldX);
    strc->originWorldY = I(p->qWorldY);
    s = &strc->sprLeadSparkle;
    s->tiles = vram;
    s->frameFlags = 0x1000;
    s->animId = ANIMATION_FACTORY_RING;
    s->x = 0;
    s->y = 0;
    s->oamOrderBits = 0;
    s->qFrameTimer = 0;
    s->lastAnimId = 0xFFFF;
    s->variant = 1;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    SpriteAnim_Step(s);
    strc->particleOffsets[0][0] = 0;
    strc->particleOffsets[0][1] = 0;
    strc->particleVelocities[0][0] = 0;
    strc->particleVelocities[0][1] = 0;
    s = &strc->sprSmallSparkle;
    s->tiles = (vram + 0x120);
    s->frameFlags = 0x1000;
    s->animId = ANIMATION_FACTORY_RING;
    s->x = 0;
    s->y = 0;
    s->oamOrderBits = 0;
    s->qFrameTimer = 0;
    s->lastAnimId = -1;
    s->variant = 2;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    SpriteAnim_Step(s);
    theta = Sprite_CalcVectorAngle(p->qSpeedAirY >> 6, p->qSpeedAirX >> 6);

    for (particle = 1; particle < (s32)ARRAY_COUNT(strc->particleOffsets); particle++) {
        particle = particle;
        strc->particleOffsets[particle][0] = 0;
        strc->particleOffsets[particle][1] = 0;
        strc->particleVelocities[particle][0] = COS(theta) >> ((particle >> 2) + 8);
        strc->particleVelocities[particle][1] = SIN(theta) >> ((particle >> 2) + 8);
        theta = (theta + 0xE0) % 1024u & 0x3FF; // NOTE/TODO: Match without double "% 1024u & 0x3FF" expr.
    }
}

void PlayerShield_SetupSprite(PlayerActor *p)
{
    SpriteInstance *s;

    if ((gStageData.act != 7) && (PLAY_MODE_IS_SOLO_OR_COOP(ACTIVE_PLAY_MODE))) {
        if (p == gPlayers) {
            p->sprShield.tiles = OBJ_VRAM0 + 0x2800;
        } else {
            p->sprShield.tiles = OBJ_VRAM0 + 0x3000;
        }

        s = &p->sprShield;
        s->frameFlags = 0x1000;
        s->animId = kPlayerShieldTileLoads[0].animId;
        s->x = 0;
        s->y = 0;
        s->oamOrderBits = 0;
        s->qFrameTimer = 0;
        s->lastAnimId = -1;
        s->variant = kPlayerShieldTileLoads[0].variant;
        s->lastVariantId = -1;
        s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;

        p->shieldFlags = 0;
        p->displayedShield = 0;
    }
}

// TODO: Match without gotos!
void PlayerFx_UpdateShieldOverlay(PlayerActor *p)
{
    PlayerDrawBlock **unusedInfoPtr;
    u8 blinkCounter;
    bool32 shouldRender;
    u8 overlayKind;
    SpriteInstance *s;

    shouldRender = FALSE;
    if (PLAY_MODE_IS_LINKED_NO_COOP(ACTIVE_PLAY_MODE)) {
        return;
    }
    if (gStageData.stageState == STAGE_STATE_FINISHED || gStageData.stageState == STAGE_STATE_RESULTS) {
        return;
    }
    if (gStageData.hudHidden) {
        p->displayedShield = 0;
        return;
    }
    if (gStageData.act == 7) {
        return;
    }

    overlayKind = 0x40 & p->shieldFlags;
    if (overlayKind == 0) {
        overlayKind = 0x20 & p->shieldFlags;
        if (overlayKind == 0) {
            overlayKind = 0x10 & p->shieldFlags;
            if ((overlayKind == 0) && (p->teamAbilities & 0x40000) && ((p->moveState & (MOVE_FLAG_DEAD | MOVE_FLAG_UNDERWATER)) == MOVE_FLAG_UNDERWATER)) {
                overlayKind = 0x80;
            }
        }
    }

    blinkCounter = (0xF & p->shieldFlags);
    blinkCounter++;
    p->shieldFlags = (0xF0 & p->shieldFlags) | (blinkCounter & 0xF);

    if (overlayKind == 0) {
        p->shieldFlags = 0;
        p->displayedShield = 0;
        return;
    }

    s = &p->sprShield;
    if (p->displayedShield != overlayKind) {
        switch (overlayKind) {
            case 0x40:
                s->animId = kPlayerShieldTileLoads[2].animId;
                s->variant = kPlayerShieldTileLoads[2].variant;
#ifndef NON_MATCHING
                goto lbl;
#endif
                s->lastAnimId = -1;
                s->lastVariantId = -1;
                p->displayedShield = overlayKind;
                break;
            case 0x20:
                s->animId = kPlayerShieldTileLoads[1].animId;
                s->variant = kPlayerShieldTileLoads[1].variant;
#ifndef NON_MATCHING
                goto lbl_10;
#endif
                PlayerSfx_Start(p, SFX_SHIELD_ACTIVATE);
                s->lastAnimId = -1;
                s->lastVariantId = -1;
                p->displayedShield = overlayKind;
                break;
            case 0x10:
                s->animId = kPlayerShieldTileLoads[0].animId;
                s->variant = kPlayerShieldTileLoads[0].variant;
#ifndef NON_MATCHING
            lbl_10:
#endif
                PlayerSfx_Start(p, SFX_SHIELD_ACTIVATE);
#ifndef NON_MATCHING
                goto lbl;
#endif
                s->lastAnimId = -1;
                s->lastVariantId = -1;
                p->displayedShield = overlayKind;
                break;
            case 0x80:
                s->animId = kPlayerShieldTileLoads[3].animId;
                s->variant = kPlayerShieldTileLoads[3].variant;
                PlayerSfx_Start(p, SFX_SHIELD_ACTIVATE);
#ifndef NON_MATCHING
            lbl:
#endif
                s->lastAnimId = -1;
                s->lastVariantId = -1;
                p->displayedShield = overlayKind;
                break;
            default:
                return;
        }
    }
    {
        s->x = I(p->qWorldX) - gCameraState.x;
        s->y = I(p->qWorldY) - gCameraState.y;
        s->oamOrderBits = ((u16)p->bodyDraw->s.oamOrderBits - 0x40);
        s->frameFlags = (s->frameFlags & 0xFFFFCFFF);
        s->frameFlags = (p->bodyDraw->s.frameFlags & 0x3000);
        SpriteAnim_Step((SpriteInstance *)s);
        if (p == gPlayers) {
            if (blinkCounter & 2) {
                shouldRender = TRUE;
            }
        } else if (!(blinkCounter & 2)) {
            shouldRender = TRUE;
        }
        if (gStageData.stageState == STAGE_STATE_INTRO) {
            if (gStageData.introObjFlags & INTRO_OBJ_TRANSLUCENT) {
                s->frameFlags |= 0x80;
            } else {
                s->frameFlags &= ~0x80;
            }
            if (!(INTRO_OBJ_HIDDEN & gStageData.introObjFlags)) {
                goto shouldRenderCheck;
            } else {
                return;
            }
        } else {
            s->frameFlags &= ~0x80;
        }
    shouldRenderCheck:

        if (shouldRender != 0) {
            SpriteDraw_Emit(s);
        }
    }
}

void PlayerFx_SpawnDrownCountdown(PlayerActor *p, s16 secondsLeft)
{
    SpriteInstance *s;
    PlayerFxDrownCountdown *strc;

    if (secondsLeft < 6) {
        if ((secondsLeft == 5) && (&gPlayers[gStageData.playerIndex] == p)) {
            gMusManagerRequests.drowningMusicRequest = 0x10;
        }
        strc = TASK_PAYLOAD(Tasks_Spawn(PlayerFxDrownCountdown_Task, sizeof(PlayerFxDrownCountdown), 0x3100U, 0U, PlayerFxDrownCountdown_OnDestroy));
        strc->p = p;
        strc->elapsedFrames = 0;
        s = &strc->s;
        s->tiles = VramHeap_Acquire(kPlayerFxDrownCountdownSprites[secondsLeft][2]);
        s->frameFlags = 0;
        s->animId = kPlayerFxDrownCountdownSprites[secondsLeft][0];
        s->variant = kPlayerFxDrownCountdownSprites[secondsLeft][1];
        s->x = I(p->qWorldX) - gCameraState.x;
        s->y = I(p->qWorldY) - gCameraState.y - 16;
        s->oamOrderBits = 0;
        s->qFrameTimer = 0;
        s->lastAnimId = -1;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;
        SpriteAnim_Step(s);
    }
}

void PlayerFx_SpawnSlideSpray(PlayerActor *p)
{
    s16 unusedValue;
    PlayerFxOwnedSpriteParam *fx;
    SpriteInstance *s;

    fx = TASK_PAYLOAD(Tasks_Spawn(PlayerFxForcedSlide_Task, sizeof(PlayerFxOwnedSpriteParam), 0x3100U, 0U, PlayerFxForcedSlide_OnDestroy));
    fx->p = p;
    s = &fx->s;
    if (gStageData.zone == 6) {
        s->tiles = VramHeap_Acquire(0xF);
        s->animId = 0x3E8;
        s->variant = 0;
    } else {
        s->tiles = VramHeap_Acquire(0xF);
        s->animId = 0x3CA;
        s->variant = 0;
    }
    s->frameFlags = 0x1000;
    if (p->moveState & MOVE_FLAG_FACING_LEFT) {
        s->frameFlags = 0x400;
        s->frameFlags |= 0x1000;
    }
    s->x = 0;
    s->y = 0;
    s->oamOrderBits = 0;
    s->qFrameTimer = 0;
    s->lastAnimId = -1;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    PlayerSfx_Start(p, SFX_SLIDE_SPRAY);
}

void PlayerFx_ShowMpItemStatusIcon(PlayerActor *p)
{
    TaskNode *unusedTask;
    s32 unusedValue;
    PlayerFxOwnedSpriteParam *fx;
    SpriteInstance *s;

    if ((p->identityBits.inputSource != 0) && (p->identityBits.inputSource != 5)) {
        if (p->taskItemStatusFx == NULL) {
            p->taskItemStatusFx = Tasks_Spawn(PlayerFxDebuffIndicator_Task, sizeof(PlayerFxOwnedSpriteParam), 0x3100U, 0U, PlayerFxDebuffIndicator_OnDestroy);
            fx = TASK_PAYLOAD(p->taskItemStatusFx);
            fx->p = p;
            s = &fx->s;
            s->tiles = VramHeap_Acquire(8);
            s->frameFlags = 0x1000;
            if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                s->frameFlags |= 0x800;
                s->frameFlags |= 0x1000;
            }
            s->animId = 0x5E3;
            s->x = 0;
            s->y = 0;
            s->oamOrderBits = 0;
            s->qFrameTimer = 0;
            s->lastAnimId = -1;
            s->variant = 0;
            s->lastVariantId = -1;
            s->playbackRate = 0x10;
            s->paletteSlot = 0;
            s->hitboxSlots[0].index = -1;
        }
    }
}

void PlayerFx_SpawnRingGainEffect(PlayerActor *p)
{
    PlayerFxOwnedSpriteParam *strc;
    SpriteInstance *s;

    if ((p->identityBits.inputSource != 0) && (p->identityBits.inputSource != 5)) {
        strc = TASK_PAYLOAD(Tasks_Spawn(PlayerFxRingCollect_Task, sizeof(PlayerFxOwnedSpriteParam), 0x3100U, 0U, NULL));
        strc->p = p;
        strc->effectParam = 30;
        s = &strc->s;
        if (PLAY_MODE_IS_SOLO_OR_COOP(ACTIVE_PLAY_MODE)) {
            s->tiles = OBJ_VRAM0 + 0x4180;
        } else if (ACTIVE_PLAY_MODE == GAME_MODE_MP_MULTI_PACK) {
            s->tiles = OBJ_VRAM0 + 0x41A0;
        }
        s->oamOrderBits = 0x280;
        s->animId = ANIMATION_RING;
        s->variant = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->lastAnimId = -1;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0xC1200;
        s->hitboxSlots[0].index = -1;
    }
}

void PlayerFx_SpawnSlideDust(PlayerActor *p)
{
    s16 unusedValue;
    PlayerFxWorldSprite *strc;
    SpriteInstance *s;

    strc = TASK_PAYLOAD(Tasks_Spawn(PlayerFxWorldSprite_Task, sizeof(PlayerFxWorldSprite), 0x3100U, 0U, PlayerFxSlideDust_OnDestroy));
    s = &strc->s;
    s->tiles = VramHeap_Acquire(4);
    s->frameFlags = 0x1000;
    s->animId = ANIMATION_SMALL_DUST_PARTICLE;
    s->x = 0;
    s->y = 0;
    s->oamOrderBits = 0;
    s->qFrameTimer = 0;
    s->lastAnimId = -1;
    s->variant = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(0.5);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;

    strc->worldX = I(p->qWorldX);
    if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
        strc->worldY = I(p->qWorldY) - 14;
    } else {
        strc->worldY = I(p->qWorldY) + 14;
    }
}

void PlayerFxSonicAirAttack_Task(void);
void PlayerFxSonicAirAttack_OnDestroy(struct TaskNode *t);

void PlayerFx_SpawnSonicAirAttackOverlay(PlayerActor *p)
{
    s16 unusedValue;
    PlayerFxOwnedSprite *strc;
    SpriteInstance *s;

    strc = TASK_PAYLOAD(Tasks_Spawn(PlayerFxSonicAirAttack_Task, sizeof(PlayerFxOwnedSprite), 0x3100U, 0U, PlayerFxSonicAirAttack_OnDestroy));
    strc->p = p;
    s = &strc->s;
    s->tiles = VramHeap_Acquire(16);
    s->frameFlags = 0x1000;
    if (!(p->moveState & MOVE_FLAG_FACING_LEFT)) {
        s->frameFlags |= 0x400;
    }
    s->animId = ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, ATK_AIR);
    s->x = 0;
    s->y = 0;
    s->oamOrderBits = 0;
    s->qFrameTimer = 0;
    s->lastAnimId = -1;
    s->variant = 1;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
}

void PlayerSonic_SpawnBoundEcho(PlayerActor *p)
{
    struct TaskNode *t;
    PlayerSonicBoundEchoFx *strc;
    SpriteInstance *s;
    s16 i;

    t = Tasks_Spawn(PlayerFxBoundEcho_Task, sizeof(PlayerSonicBoundEchoFx), 0x3100U, 0U, PlayerFxBoundEcho_OnDestroy);
    strc = TASK_PAYLOAD(t);
    strc->p = p;
    strc->s.tiles = VramHeap_Acquire(16);
    strc->s.frameFlags = 0x1000;
    strc->s.animId = CHAR_ANIM_DIVE_STRIKE_ALT;
    strc->s.x = 0;
    strc->s.y = 0;
    strc->s.oamOrderBits = 0x600;
    strc->s.qFrameTimer = 0;
    strc->s.lastAnimId = 0xFFFF;
    strc->s.variant = 3;
    strc->s.lastVariantId = -1;
    strc->s.playbackRate = 0x10;
    strc->s.paletteSlot = 0;
    strc->s.hitboxSlots[0].index = -1;
    strc->echoPhase = 0;
    strc->historyIndex = 0;

    for (i = 0; i < (s32)ARRAY_COUNT(strc->posHistory); i++) {
        strc->posHistory[i][0] = I(p->qWorldX);
        strc->posHistory[i][1] = I(p->qWorldY);
    }
}

void PlayerKnuckles_SpawnWaterFloatFx(PlayerActor *p)
{
    s16 unusedValue;
    PlayerFxOwnedSprite *strc;
    SpriteInstance *s;

    strc = TASK_PAYLOAD(Tasks_Spawn(PlayerFxKnucklesFloat_Task, sizeof(PlayerFxOwnedSprite), 0x3100U, 0U, PlayerFxKnucklesFloat_OnDestroy));
    strc->p = p;
    s = &strc->s;
    s->tiles = VramHeap_Acquire(8);
    s->frameFlags = 0x1000;
    s->animId = ANIMATION_KNUCKLES_WATER_FLOAT_FX;
    s->x = 0;
    s->y = 0;
    s->oamOrderBits = 0x3C0;
    s->qFrameTimer = 0;
    s->lastAnimId = -1;
    s->variant = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
}

void PlayerAmy_SpawnHammerHearts(PlayerActor *p)
{
    PlayerAmyHeartsFx *strc;
    void *tiles;
    SpriteInstance *s;
    s16 i;

    strc = TASK_PAYLOAD(Tasks_Spawn(PlayerAmyHearts_TaskHammer, sizeof(PlayerAmyHeartsFx), 0x3100U, 0U, PlayerAmyHearts_OnDestroy));
    strc->p = p;
    strc->frameCounter = 0;

    strc->vram = VramHeap_Acquire(0x10);
    tiles = strc->vram;

    for (i = 0; i < 4; i++) {
        strc->sprites[i].active = 0;

        s = &strc->sprites[i].s;
        s->tiles = tiles;
        s->frameFlags = 0x1000;
        s->animId = ANIMATION_HEART;
        s->x = 0;
        s->y = 0;
        s->oamOrderBits = 0x500;
        s->qFrameTimer = 0;
        s->lastAnimId = 0xFFFF;
        s->variant = 0;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;
        tiles += 0x80;
    }
}

void PlayerAmy_SpawnTagAirHearts(PlayerActor *p)
{
    PlayerAmyHeartsFx *strc;
    void *tiles;
    SpriteInstance *s;
    s16 i;

    strc = TASK_PAYLOAD(Tasks_Spawn(PlayerAmyHearts_TaskTagAir, sizeof(PlayerAmyHeartsFx), 0x3100U, 0U, PlayerAmyHeartsTagAir_OnDestroy));
    strc->p = p;
    strc->frameCounter = 0;

    strc->vram = VramHeap_Acquire(0x10);
    tiles = strc->vram;

    for (i = 0; i < 4; i++) {
        strc->sprites[i].active = 0;

        s = &strc->sprites[i].s;
        s->tiles = tiles;
        s->frameFlags = 0x1000;
        s->animId = ANIMATION_HEART;
        s->x = 0;
        s->y = 0;
        s->oamOrderBits = 0x500;
        s->qFrameTimer = 0;
        s->lastAnimId = 0xFFFF;
        s->variant = 0;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;
        tiles += 0x80;
    }
}

void PlayerAmy_SpawnAirAttackHearts(PlayerActor *p)
{
    PlayerAmyHeartsFx *strc;
    void *tiles;
    SpriteInstance *s;
    s16 i;

    strc = TASK_PAYLOAD(Tasks_Spawn(PlayerAmyHearts_TaskAirAttack, sizeof(PlayerAmyHeartsFx), 0x3100U, 0U, PlayerAmyHeartsAirAttack_OnDestroy));
    strc->p = p;
    strc->frameCounter = 0;
    strc->startFacingLeft = p->moveState & 1;

    strc->vram = VramHeap_Acquire(0x10);
    tiles = strc->vram;

    for (i = 0; i < 4; i++) {
        strc->sprites[i].active = 0;

        s = &strc->sprites[i].s;
        s->tiles = tiles;
        s->frameFlags = 0x1000;
        s->animId = ANIMATION_HEART;
        s->x = 0;
        s->y = 0;
        s->oamOrderBits = 0x500;
        s->qFrameTimer = 0;
        s->lastAnimId = 0xFFFF;
        s->variant = 0;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;
        tiles += 0x80;
    }
}

void PlayerAmy_SpawnAirPikoHearts(PlayerActor *p)
{
    PlayerAmyHeartsFx *strc;
    void *tiles;
    SpriteInstance *s;
    s16 i;

    strc = TASK_PAYLOAD(Tasks_Spawn(PlayerAmyHearts_TaskAirPiko, sizeof(PlayerAmyHeartsFx), 0x3100U, 0U, PlayerAmyHeartsAirPiko_OnDestroy));
    strc->p = p;
    strc->frameCounter = 0;
    strc->startFacingLeft = p->moveState & 1;

    strc->vram = VramHeap_Acquire(0x10);
    tiles = strc->vram;

    for (i = 0; i < 4; i++) {
        strc->sprites[i].active = 0;

        s = &strc->sprites[i].s;
        s->tiles = tiles;
        s->frameFlags = 0x1000;
        s->animId = ANIMATION_HEART;
        s->x = 0;
        s->y = 0;
        s->oamOrderBits = 0x500;
        s->qFrameTimer = 0;
        s->lastAnimId = 0xFFFF;
        s->variant = 0;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;
        tiles += 0x80;
    }
}

void PlayerAmy_SpawnDownAttackHearts(PlayerActor *p)
{
    PlayerAmyHeartsFx *strc;
    void *tiles;
    SpriteInstance *s;
    s16 i;

    strc = TASK_PAYLOAD(Tasks_Spawn(PlayerAmyHearts_TaskDownAttack, sizeof(PlayerAmyHeartsFx), 0x3100U, 0U, PlayerAmyHearts_OnDestroy));
    strc->p = p;
    strc->frameCounter = 0;

    strc->vram = VramHeap_Acquire(0x10);
    tiles = strc->vram;

    for (i = 0; i < 4; i++) {
        strc->sprites[i].active = 0;

        s = &strc->sprites[i].s;
        s->tiles = tiles;
        s->frameFlags = 0x1000;
        s->animId = ANIMATION_HEART;
        s->x = 0;
        s->y = 0;
        s->oamOrderBits = 0x500;
        s->qFrameTimer = 0;
        s->lastAnimId = 0xFFFF;
        s->variant = 0;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;
        tiles += 0x80;
    }
}

void PlayerAmy_SpawnTrickHearts(PlayerActor *p)
{
    PlayerAmyHeartsFx *strc;
    void *tiles;
    SpriteInstance *s;
    s16 i;

    strc = TASK_PAYLOAD(Tasks_Spawn(PlayerAmyHearts_TaskTrick, sizeof(PlayerAmyHeartsFx), 0x3100U, 0U, PlayerAmyHeartsAirPiko_OnDestroy));
    strc->p = p;
    strc->frameCounter = 0;
    strc->startFacingLeft = p->moveState & 1;

    strc->vram = VramHeap_Acquire(0x10);
    tiles = strc->vram;

    for (i = 0; i < 4; i++) {
        strc->sprites[i].active = 0;

        s = &strc->sprites[i].s;
        s->tiles = tiles;
        s->frameFlags = 0x1000;
        s->animId = ANIMATION_HEART;
        s->x = 0;
        s->y = 0;
        s->oamOrderBits = 0x500;
        s->qFrameTimer = 0;
        s->lastAnimId = 0xFFFF;
        s->variant = 0;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;
        tiles += 0x80;
    }
}

void PlayerFxTagCharge_SpawnTask(PlayerActor *p)
{
    TaskNode *unusedTask;
    s32 unusedValue;
    PlayerFxOwnedSpriteParam *strc;
    SpriteInstance *s;

    if (p->tagChargeTask == NULL) {
        p->tagChargeTask = Tasks_Spawn(PlayerFxTagCharge_TaskTrackOwner, sizeof(PlayerFxOwnedSpriteParam), 0x3100U, 0U, PlayerFxTagCharge_OnDestroy);
        strc = TASK_PAYLOAD(p->tagChargeTask);
        strc->p = p;
        s = &strc->s;
        if (PLAY_MODE_IS_SOLO_OR_COOP(ACTIVE_PLAY_MODE)) {
            s->tiles = OBJ_VRAM0 + 0x4580;
        } else {
            s->tiles = OBJ_VRAM0 + 0x45A0;
        }

        s->frameFlags = 0x1000;
        s->animId = ANIMATION_TAG_ACTION_CHARGE;
        s->x = 0;
        s->y = 0;
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(15);
        s->qFrameTimer = 0;
        s->lastAnimId = -1;
        s->variant = 0;
        s->lastVariantId = -1;
        s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;
    }
}

void PlayerTag_StartPartnerPaletteFx(PlayerActor *p)
{
    PlayerFxOwnedSpriteParam *strc;
    SpriteInstance *s;
    s16 i;

    if (p->taskTagGatheredFx == NULL) {
        for (i = 0; i < 4; i++) {
            if (p == &gPlayers[i]) {
                break;
            }
        }

        p->taskTagGatheredFx = Tasks_Spawn(PlayerFxTagCharge_TaskTrackOwner, sizeof(PlayerFxOwnedSpriteParam), 0x3100U, 0U, NULL);
        strc = TASK_PAYLOAD(p->taskTagGatheredFx);
        s = &strc->s;
        strc->p = p;
        s->tiles = NULL;
        s->frameFlags = 0x80000;
        s->animId = kPlayerTagPartnerAnimByCharacter[p->identityBits.character][0];
        s->x = 0;
        s->y = 0;
        s->oamOrderBits = 0;
        s->qFrameTimer = 0;
        s->lastAnimId = -1;
        s->variant = kPlayerTagPartnerAnimByCharacter[p->identityBits.character][1];
        s->lastVariantId = -1;
        s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
        s->paletteSlot = i;
        s->hitboxSlots[0].index = -1;

        p->taskTagGatheredFx->entryFn = PlayerFxTagPartnerPalette_Task;
    }
}

void PlayerFxSpindashDust_Task(void)
{
    PlayerActor *p;
    s16 unusedA;
    s16 unusedB;
    s16 unusedC;
    u16 unusedD;
    s32 velocity;

    PlayerFxOwnedSpriteParam *strc = TASK_PAYLOAD(gRunningTask);

    p = strc->p;
    if (((p->identityBits.animState != PAS_SPIN_DASH) && (p->identityBits.animState != PAS_AMY_SPIN_DASH)) || (p->moveState & MOVE_FLAG_EXITING_ACT)) {
        Tasks_Kill(gRunningTask);
        return;
    }

    velocity = p->qSpinRevSpeed;
    if (velocity < Q(1)) {
        strc->s.animId = 0x532;
        strc->s.variant = 0;
    } else {
        strc->s.animId = 0x533;
        strc->s.variant = 0;
    }

    strc->s.x = I(p->qWorldX) - gCameraState.x;
    strc->s.y = I(p->qWorldY) - gCameraState.y;

    if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
        strc->s.y -= 9;
    } else {
        strc->s.y += 9;
    }

    SpriteAnim_Step(&strc->s);
    SpriteDraw_Emit(&strc->s);
}

void PlayerFxWaterRun_Task(void)
{
    PlayerActor *p;
    SpriteInstance *s;
    struct TaskNode **t = &gRunningTask;
    PlayerFxOwnedSpriteParam *strc = TASK_PAYLOAD(*t);

    s = &strc->s;
    ;
    p = strc->p;
    if ((((MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_ON_WATER_SURFACE) & p->moveState) != MOVE_FLAG_ON_WATER_SURFACE) || ((s16)I(p->qWorldY) < (strc->effectParam - 8)) || ((s16)I(p->qWorldY) > (strc->effectParam + 8))) {
        PlayerSfx_Stop(p, SFX_PLAYER_LOOP_STOP);
        p->taskWaterRunFx = NULL;
        Tasks_Kill(*t);
        return;
    }

    if (p->moveState & MOVE_FLAG_FACING_LEFT) {
        s->x = I(p->qWorldX) - gCameraState.x;
        s->frameFlags |= 0x400;
    } else {
        s->x = I(p->qWorldX) - gCameraState.x;
        s->frameFlags &= ~0x400;
    }

    s->y = I(p->qWorldY) - gCameraState.y + p->spriteOffsetY + 2;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void PlayerFxSparkleBurst_Task(void)
{
    SpriteInstance *s;
    s16 i;
    PlayerFxSparkleBurst *strc = TASK_PAYLOAD(gRunningTask);

    for (i = 0; i < (s32)ARRAY_COUNT(strc->particleOffsets); i++) {
        strc->particleOffsets[i][0] += strc->particleVelocities[i][0];
        strc->particleOffsets[i][1] += strc->particleVelocities[i][1];
    }

    s = &strc->sprLeadSparkle;
    s->x = (strc->originWorldX - gCameraState.x) + (strc->particleOffsets[0][0] >> 4);
    s->y = (strc->originWorldY - gCameraState.y) + (strc->particleOffsets[0][1] >> 4);
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    s = &strc->sprSmallSparkle;
    s->x = (strc->originWorldX - gCameraState.x) + (strc->particleOffsets[1][0] >> 4);
    s->y = (strc->originWorldY - gCameraState.y) + (strc->particleOffsets[1][1] >> 4);
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    for (i = 0; i < (s32)ARRAY_COUNT(strc->extraScreenPos); i++) {
        PointS16 *pos = &strc->extraScreenPos[i];
        s16 i2 = i;
        i2 += 2;
        pos->x = (strc->originWorldX - gCameraState.x) + (strc->particleOffsets[i2][0] >> 4);
        pos->y = (strc->originWorldY - gCameraState.y) + (strc->particleOffsets[i2][1] >> 4);
    }

    SpriteDraw_EmitAtOffsets(s, strc->extraScreenPos, ARRAY_COUNT(strc->extraScreenPos));
}

void PlayerFxDrownCountdown_Task(void)
{
    PlayerFxDrownCountdown *strc = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &strc->s;
    PlayerActor *p = strc->p;

    if (++strc->elapsedFrames > 0x27) {
        Tasks_Kill(gRunningTask);
        return;
    }

    s->x = I(p->qWorldX) - gCameraState.x;
    s->y = I(p->qWorldY) - gCameraState.y - 16 - (strc->elapsedFrames >> 1);
    SpriteDraw_Emit(s);
}

void PlayerFxBoundEcho_Task(void)
{
    u8 sp[] = { 7, 3, 5, 1 };
    s32 index, index0;
    PlayerSonicBoundEchoFx *strc;
    SpriteInstance *s;
    PlayerActor *p;

    strc = TASK_PAYLOAD(gRunningTask);
    s = &strc->s;
    p = strc->p;
    strc->echoPhase = (u8)((strc->echoPhase + 1) & 3);

    if ((p->identityBits.animState != PAS_SONIC_TRICK_DOWN) || ((u32)p->identityBits.animPattern > 1U)) {
        Tasks_Kill(gRunningTask);
        return;
    }

    strc->historyIndex = (u8)((strc->historyIndex + 1) & 7);
    strc->posHistory[strc->historyIndex][0] = I(p->qWorldX);
    strc->posHistory[strc->historyIndex][1] = I(p->qWorldY);

    if ((p->identityBits.animPattern == 1) && (p->qSpeedAirY >= 0)) {
        index0 = sp[strc->echoPhase] - 8;
        index = ((u8)strc->historyIndex - index0) & 7;
        s->x = strc->posHistory[index][0] - gCameraState.x;
        s->y = strc->posHistory[index][1] - gCameraState.y;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void PlayerFxKnucklesFloat_Task(void)
{
    PlayerFxOwnedSprite *strc = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &strc->s;
    PlayerActor *p = strc->p;

    if (p->identityBits.animState != PAS_KNUCKLES_WATER_FLOAT && p->identityBits.animState != PAS_KNUCKLES_WATER_FLOAT_TURN
        && p->identityBits.animState != PAS_KNUCKLES_WATER_FLOAT_LOOK_UP && p->identityBits.animState != PAS_KNUCKLES_SWIM) {
        Tasks_Kill(gRunningTask);
        return;
    }

    s->x = I(p->qWorldX) - gCameraState.x;
    s->y = I(p->qWorldY) - gCameraState.y;

    if (p->moveState & MOVE_FLAG_FACING_LEFT) {
        s->frameFlags &= ~0x400;
    } else {
        s->frameFlags |= 0x400;
    }

    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

// TODO: const data order
const s8 kPlayerAmyHammerHeartOffsets[][2] = { { +18, -20 }, { +00, -24 }, { -16, -14 }, { -24, +00 } };
const s8 kPlayerAmyTagAirHeartOffsets[][2] = { { -19, +21 }, { -23, +12 }, { -23, +05 }, { -23, -05 } };
const s8 kPlayerAmyAirHeartOffsets[][2] = { { -16, -14 }, { -22, +00 }, { -16, +14 }, { +00, +22 } };
const s8 kPlayerAmyTrickHeartOffsets[][2] = { { -26, -02 }, { -02, +8 }, { +25, -2 }, { +16, -6 } };
const s8 kPlayerFxRingCollectDirections[][2] = { { +5, +0 }, { -5, +0 }, { +0, +5 }, { +0, -5 }, { +4, +4 }, { +4, -4 }, { -4, +4 }, { -4, -4 } };

void PlayerAmyHearts_TaskHammer()
{
    PlayerActor *p;
    PlayerAmyHeartSprite *newHeart;
    PlayerAmyHeartSprite *heart;
    s16 spriteIndex;
    s16 animState;
    s16 i;
    u32 unusedPrevCounter;
    PlayerAmyHeartsFx *strc = TASK_PAYLOAD(gRunningTask);

    p = strc->p;
    animState = p->identityBits.animState;
    if ((animState != PAS_AMY_HAMMER_ATTACK) && (animState != PAS_AMY_TAG_HAMMER_SWING)) {
        Tasks_Kill(gRunningTask);
        return;
    }

    strc->frameCounter++;
    if ((strc->frameCounter >= 9 && strc->frameCounter < 16) && (strc->frameCounter & 1)) {
        spriteIndex = (strc->frameCounter - 9) >> 1;
        newHeart = &strc->sprites[spriteIndex];
        newHeart->active = 1;
        newHeart->worldX = I(p->qWorldX);
        newHeart->worldY = I(p->qWorldY);

        if (p->moveState & MOVE_FLAG_FACING_LEFT) {
            newHeart->worldX += kPlayerAmyHammerHeartOffsets[spriteIndex][0];
        } else {
            newHeart->worldX -= kPlayerAmyHammerHeartOffsets[spriteIndex][0];
        }

        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            newHeart->worldY -= kPlayerAmyHammerHeartOffsets[spriteIndex][1];
        } else {
            newHeart->worldY += kPlayerAmyHammerHeartOffsets[spriteIndex][1];
        }
    }

    for (i = 0; i < (s32)ARRAY_COUNT(strc->sprites); i++) {
        heart = &strc->sprites[i];
        if (heart->active != 0) {
            SpriteInstance *s = &heart->s;

            s->x = heart->worldX - gCameraState.x;
            s->y = heart->worldY - gCameraState.y;

            if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                s->frameFlags |= 0x800;
            } else {
                s->frameFlags &= ~0x800;
            }

            SpriteAnim_Step(s);
            SpriteDraw_Emit(s);

            if (s->frameFlags & 0x4000) {
                heart->active = 0;
            }
        }
    }
}

void PlayerAmyHearts_TaskDownAttack()
{
    PlayerActor *p;
    PlayerAmyHeartSprite *newHeart;
    PlayerAmyHeartSprite *heart;
    s16 spriteIndex;
    s16 animState;
    s16 i;
    u32 unusedPrevCounter;
    PlayerAmyHeartsFx *strc = TASK_PAYLOAD(gRunningTask);

    p = strc->p;
    animState = p->identityBits.animState;
    if ((animState != PAS_AMY_HAMMER_JUMP)) {
        Tasks_Kill(gRunningTask);
        return;
    }

    strc->frameCounter++;
    if ((strc->frameCounter >= 3 && strc->frameCounter < 10) && (strc->frameCounter & 1)) {
        spriteIndex = (strc->frameCounter - 3) >> 1;
        newHeart = &strc->sprites[spriteIndex];
        newHeart->active = 1;
        newHeart->worldX = I(p->qWorldX);
        newHeart->worldY = I(p->qWorldY);

        if (p->moveState & MOVE_FLAG_FACING_LEFT) {
            newHeart->worldX += kPlayerAmyHammerHeartOffsets[spriteIndex][0];
        } else {
            newHeart->worldX -= kPlayerAmyHammerHeartOffsets[spriteIndex][0];
        }

        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            newHeart->worldY -= kPlayerAmyHammerHeartOffsets[spriteIndex][1];
        } else {
            newHeart->worldY += kPlayerAmyHammerHeartOffsets[spriteIndex][1];
        }
    }

    for (i = 0; i < (s32)ARRAY_COUNT(strc->sprites); i++) {
        heart = &strc->sprites[i];
        if (heart->active != 0) {
            SpriteInstance *s = &heart->s;

            s->x = heart->worldX - gCameraState.x;
            s->y = heart->worldY - gCameraState.y;

            if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                s->frameFlags |= 0x800;
            } else {
                s->frameFlags &= ~0x800;
            }

            SpriteAnim_Step(s);
            SpriteDraw_Emit(s);

            if (s->frameFlags & 0x4000) {
                heart->active = 0;
            }
        }
    }
}

void PlayerAmyHearts_TaskTagAir()
{
    PlayerActor *p;
    PlayerAmyHeartSprite *newHeart;
    PlayerAmyHeartSprite *heart;
    s16 spriteIndex;
    s16 unusedAnimState;
    s16 i;
    u32 unusedPrevCounter;
    PlayerAmyHeartsFx *strc = TASK_PAYLOAD(gRunningTask);

    p = strc->p;
    if (p->identityBits.animState != PAS_AMY_TAG_HAMMER_SWING_AIR) {
        Tasks_Kill(gRunningTask);
        return;
    }

    strc->frameCounter++;
    if ((strc->frameCounter >= 17 && strc->frameCounter < 24) && (strc->frameCounter & 1)) {
        spriteIndex = (strc->frameCounter - 17) >> 1;
        newHeart = &strc->sprites[spriteIndex];
        newHeart->active = 1;
        newHeart->worldX = I(p->qWorldX);
        newHeart->worldY = I(p->qWorldY);

        if (p->moveState & MOVE_FLAG_FACING_LEFT) {
            newHeart->worldX += kPlayerAmyTagAirHeartOffsets[spriteIndex][0];
        } else {
            newHeart->worldX -= kPlayerAmyTagAirHeartOffsets[spriteIndex][0];
        }

        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            newHeart->worldY -= kPlayerAmyTagAirHeartOffsets[spriteIndex][1];
        } else {
            newHeart->worldY += kPlayerAmyTagAirHeartOffsets[spriteIndex][1];
        }
    }

    for (i = 0; i < (s32)ARRAY_COUNT(strc->sprites); i++) {
        heart = &strc->sprites[i];
        if (heart->active != 0) {
            SpriteInstance *s = &heart->s;

            s->x = heart->worldX - gCameraState.x;
            s->y = heart->worldY - gCameraState.y;

            if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                s->frameFlags |= 0x800;
            } else {
                s->frameFlags &= ~0x800;
            }

            SpriteAnim_Step(s);
            SpriteDraw_Emit(s);

            if (s->frameFlags & 0x4000) {
                heart->active = 0;
            }
        }
    }
}

void PlayerAmyHearts_TaskAirAttack()
{
    PlayerAmyHeartSprite *newHeart;
    PlayerAmyHeartSprite *heart;
    s16 spriteIndex;
    s16 unusedAnimState;
    s16 i;
    u32 unusedPrevCounter;
    PlayerAmyHeartsFx *strc = TASK_PAYLOAD(gRunningTask);
    PlayerActor *p = strc->p;

    if ((p->identityBits.animState != PAS_AMY_AIR_HAMMER_SWING)) {
        Tasks_Kill(gRunningTask);
        return;
    }

    strc->frameCounter++;
    if ((strc->frameCounter >= 9 && strc->frameCounter < 16) && (strc->frameCounter & 1)) {
        spriteIndex = (strc->frameCounter - 9) >> 1;
        newHeart = &strc->sprites[spriteIndex];
        newHeart->active = 1;
        newHeart->worldX = I(p->qWorldX);
        newHeart->worldY = I(p->qWorldY);

        if (strc->startFacingLeft) {
            newHeart->worldX += kPlayerAmyAirHeartOffsets[spriteIndex][0];
        } else {
            newHeart->worldX -= kPlayerAmyAirHeartOffsets[spriteIndex][0];
        }

        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            newHeart->worldY -= kPlayerAmyAirHeartOffsets[spriteIndex][1];
        } else {
            newHeart->worldY += kPlayerAmyAirHeartOffsets[spriteIndex][1];
        }
    }

    for (i = 0; i < (s32)ARRAY_COUNT(strc->sprites); i++) {
        heart = &strc->sprites[i];
        if (heart->active != 0) {
            SpriteInstance *s = &heart->s;

            s->x = heart->worldX - gCameraState.x;
            s->y = heart->worldY - gCameraState.y;

            if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                s->frameFlags |= 0x800;
            } else {
                s->frameFlags &= ~0x800;
            }

            SpriteAnim_Step(s);
            SpriteDraw_Emit(s);

            if (s->frameFlags & 0x4000) {
                heart->active = 0;
            }
        }
    }
}

void PlayerAmyHearts_TaskAirPiko()
{
    PlayerAmyHeartSprite *newHeart;
    PlayerAmyHeartSprite *heart;
    s16 spriteIndex;
    s16 unusedAnimState;
    s16 i;
    u32 unusedPrevCounter;
    PlayerAmyHeartsFx *strc = TASK_PAYLOAD(gRunningTask);
    PlayerActor *p = strc->p;

    if ((p->identityBits.animState != PAS_AMY_AIR_HAMMER_BOUNCE)) {
        Tasks_Kill(gRunningTask);
        return;
    }

    strc->frameCounter++;
    if ((strc->frameCounter >= 13 && strc->frameCounter < 20) && (strc->frameCounter & 1)) {
        spriteIndex = (strc->frameCounter - 13) >> 1;
        newHeart = &strc->sprites[spriteIndex];
        newHeart->active = 1;
        newHeart->worldX = I(p->qWorldX);
        newHeart->worldY = I(p->qWorldY);

        if (strc->startFacingLeft) {
            newHeart->worldX += kPlayerAmyAirHeartOffsets[spriteIndex][0];
        } else {
            newHeart->worldX -= kPlayerAmyAirHeartOffsets[spriteIndex][0];
        }

        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            newHeart->worldY -= kPlayerAmyAirHeartOffsets[spriteIndex][1];
        } else {
            newHeart->worldY += kPlayerAmyAirHeartOffsets[spriteIndex][1];
        }
    }

    for (i = 0; i < (s32)ARRAY_COUNT(strc->sprites); i++) {
        heart = &strc->sprites[i];
        if (heart->active != 0) {
            SpriteInstance *s = &heart->s;

            s->x = heart->worldX - gCameraState.x;
            s->y = heart->worldY - gCameraState.y;

            if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                s->frameFlags |= 0x800;
            } else {
                s->frameFlags &= ~0x800;
            }

            SpriteAnim_Step(s);
            SpriteDraw_Emit(s);

            if (s->frameFlags & 0x4000) {
                heart->active = 0;
            }
        }
    }
}

void PlayerAmyHearts_TaskTrick()
{
    PlayerAmyHeartSprite *newHeart;
    PlayerAmyHeartSprite *heart;
    s16 spriteIndex;
    s16 unusedAnimState;
    s16 i;
    u32 unusedPrevCounter;
    PlayerAmyHeartsFx *strc = TASK_PAYLOAD(gRunningTask);
    PlayerActor *p = strc->p;
    PlayerDrawBlock *psiBody = p->bodyDraw;

    if ((psiBody->s.animId == 0x2F7 && psiBody->s.variant == 2)) {
        Tasks_Kill(gRunningTask);
        return;
    }

    if ((p->identityBits.animState != PAS_AMY_TRICK_DOWN && p->identityBits.animState != PAS_AMY_TRICK_SIDE)) {
        Tasks_Kill(gRunningTask);
        return;
    }

    strc->frameCounter++;
    if (strc->frameCounter > 9 && (strc->frameCounter & 4)) {
        s16 spriteIndex = ((u32)(strc->frameCounter - 10) & 0xF) >> 2;
        newHeart = &strc->sprites[spriteIndex];
        newHeart->active = 1;
        newHeart->worldX = I(p->qWorldX);
        newHeart->worldY = I(p->qWorldY);

        if (strc->startFacingLeft) {
            newHeart->worldX += kPlayerAmyTrickHeartOffsets[spriteIndex][0];
        } else {
            newHeart->worldX -= kPlayerAmyTrickHeartOffsets[spriteIndex][0];
        }

        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            newHeart->worldY -= kPlayerAmyTrickHeartOffsets[spriteIndex][1];
        } else {
            newHeart->worldY += kPlayerAmyTrickHeartOffsets[spriteIndex][1];
        }

        newHeart->s.lastAnimId = -1;
        newHeart->s.lastVariantId = -1;
        newHeart->s.frameFlags &= ~0x4000;
    }

    for (i = 0; i < (s32)ARRAY_COUNT(strc->sprites); i++) {
        heart = &strc->sprites[i];
        if (heart->active != 0) {
            SpriteInstance *s = &heart->s;

            s->x = heart->worldX - gCameraState.x;
            s->y = heart->worldY - gCameraState.y;

            if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                s->frameFlags |= 0x800;
            } else {
                s->frameFlags &= ~0x800;
            }

            SpriteAnim_Step(s);
            SpriteDraw_Emit(s);

            if (s->frameFlags & 0x4000) {
                heart->active = 0;
            }
        }
    }
}

void PlayerFxTagCharge_TaskTrackOwner(void)
{
    s16 partnerChar;
    u32 moveState;
    u32 mask;
    PlayerFxOwnedSpriteParam *strc = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &strc->s;
    PlayerActor *p = strc->p;

    moveState = p->moveState;
    mask = MOVE_FLAG_DEAD;
    mask &= moveState;

    if (mask) {
        PlayerFxTagCharge_BeginFinish(p);
        return;
    }

    if (0x4000 & s->frameFlags) {
        PlayerActor *partner;
        gRunningTask->entryFn = PlayerFxTagCharge_TaskOnPartner;
        partner = PLAYER_FROM_SLOT_B(PLAYER_SLOT_B);
        partnerChar = partner->identityBits.character;
        if (PLAY_MODE_IS_SOLO_OR_COOP(ACTIVE_PLAY_MODE)) {
            s->tiles = OBJ_VRAM0 + 0x4580;
        } else {
            s->tiles = OBJ_VRAM0 + 0x45A0;
        }

        s->frameFlags = 0x1000;
        s->x = 0;
        s->y = 0;
        s->oamOrderBits = 0x600;
        s->qFrameTimer = 0;
        s->lastAnimId = -1;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;

        if ((partnerChar == CHARACTER_SONIC) || (partnerChar == CHARACTER_KNUCKLES) || (partnerChar == CHARACTER_AMY)) {
            s->animId = 0x53D;
            s->variant = 0;
        } else {
            s->animId = 0x53D;
            s->variant = 1;
        }
    } else {
        if (p->moveState & MOVE_FLAG_FACING_LEFT) {
            s->frameFlags &= ~0x400;
        } else {
            s->frameFlags |= 0x400;
        }

        s->x = I(p->qWorldX) - gCameraState.x;
        s->y = I(p->qWorldY) - gCameraState.y;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void PlayerFxTagCharge_TaskOnPartner(void)
{
    void *unusedPtr;
    PlayerFxOwnedSpriteParam *strc = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &strc->s;
    PlayerActor *p = strc->p;
    PlayerActor *partner = PLAYER_FROM_SLOT_B(PLAYER_SLOT_B);

    if (p->moveState & MOVE_FLAG_DEAD) {
        PlayerFxTagCharge_BeginFinish(p);
    } else {
        s->x = I(partner->qWorldX) - gCameraState.x;
        s->y = I(partner->qWorldY) - gCameraState.y;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void PlayerFxTagCharge_TaskFinish(void)
{
    PlayerFxOwnedSpriteParam *strc = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &strc->s;
    PlayerActor *p = strc->p;

    if (0x4000 & s->frameFlags) {
        Tasks_Kill(p->tagChargeTask);
        p->tagChargeTask = NULL;
        return;
    }
    if (p->moveState & MOVE_FLAG_FACING_LEFT) {
        FRAME_BIT_LOWER(s, X_FLIP);
    } else {
        FRAME_BIT_RAISE(s, X_FLIP);
    }

    s->x = I(p->qWorldX) - gCameraState.x;
    s->y = I(p->qWorldY) - gCameraState.y;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void PlayerFxDebuffIndicator_Task(void)
{
    SpriteInstance *s;
    s32 unusedA;
    u32 unusedB;
    PlayerActor *p;
    PlayerFxOwnedSpriteParam *strc = TASK_PAYLOAD(gRunningTask);

    s = &strc->s;
    p = strc->p;

    if (p->slowItemFrames == 0 && p->timerConfusion == 0) {
        p->taskItemStatusFx = NULL;
        Tasks_Kill(gRunningTask);
        return;
    }

    s->x = I(p->qWorldX) - gCameraState.x;
    s->y = I(p->qWorldY) - gCameraState.y;
    if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
        s->frameFlags |= 0x800;
    } else {
        s->frameFlags &= ~0x800;
    }
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void PlayerFxRingCollect_Task(void)
{
    s8 directions[8][2];
    PlayerActor *p;
    SpriteInstance *s;
    s16 i;
    s16 framesLeft;
    PlayerFxOwnedSpriteParam *strc;

    memcpy(directions, kPlayerFxRingCollectDirections, sizeof(directions));
    strc = TASK_PAYLOAD(gRunningTask);
    s = &strc->s;
    p = strc->p;
    if (--strc->effectParam == 0) {
        StageAudio_PlaySong(SFX_RING_OLD_2);
        Tasks_Kill(gRunningTask);
        return;
    }
    framesLeft = strc->effectParam;
    SpriteAnim_Step(s);

    for (i = 0; i < 4; i++) {
        s32 idx = i + ((1 & framesLeft) * 4);
        s32 x = directions[idx][0] * framesLeft;
        s32 y = directions[idx][1] * framesLeft;
        s32 bx = I(p->qWorldX) - gCameraState.x;
        s32 by;

        s->x = I((s16)(x * 64)) + bx;
        by = I(p->qWorldY) - gCameraState.y;
        s->y = I((s16)(y * 64)) + by + 8;
        SpriteDraw_Emit(s);
    }
}

void PlayerFxSpindashDust_OnDestroy(TaskNode *t)
{
    PlayerFxSparkleBurst *strc = TASK_PAYLOAD(t);
    VramHeap_Release(strc->vram);
}

void PlayerFxBrakeDust_OnDestroy(TaskNode *t)
{
    PlayerFxWorldSprite *strc = TASK_PAYLOAD(t);
    VramHeap_Release(strc->s.tiles);
}

void PlayerFxGrindSparks_OnDestroy(TaskNode *t)
{
    PlayerFxWorldSprite *strc = TASK_PAYLOAD(t);
    VramHeap_Release(strc->s.tiles);
}

void PlayerFxWaterSplash_OnDestroy(TaskNode *t)
{
    PlayerFxWorldSprite *strc = TASK_PAYLOAD(t);
    VramHeap_Release(strc->s.tiles);
}

void PlayerFxWaterRun_OnDestroy(TaskNode *t)
{
    PlayerFxSparkleBurst *strc = TASK_PAYLOAD(t);
    VramHeap_Release(strc->vram);
}

void PlayerFxOrphanA_OnDestroy(TaskNode *t)
{
    PlayerFxOwnedSpriteParam *strc = TASK_PAYLOAD(t);
    VramHeap_Release(strc->s.tiles);
}

void PlayerFxDebuffIndicator_OnDestroy(TaskNode *t)
{
    PlayerFxOwnedSpriteParam *strc = TASK_PAYLOAD(t);
    VramHeap_Release(strc->s.tiles);
}

void PlayerTag_FinishChargeFx(PlayerActor *p) { PlayerFxTagCharge_BeginFinish(p); }

void PlayerTag_DestroyChargeFx(PlayerActor *p)
{
    if (p->tagChargeTask != NULL) {
        Tasks_Kill(p->tagChargeTask);
        p->tagChargeTask = NULL;
    }
}

void PlayerFxTagCharge_OnDestroy(TaskNode *t) { }

void PlayerFxDrownCountdown_OnDestroy(TaskNode *t)
{
    PlayerFxSparkleBurst *strc = TASK_PAYLOAD(t);
    VramHeap_Release(strc->vram);
}

void PlayerFxForcedSlide_OnDestroy(TaskNode *t)
{
    PlayerFxSparkleBurst *strc = TASK_PAYLOAD(t);
    VramHeap_Release(strc->vram);
}

void PlayerFxOrphanB_OnDestroy(TaskNode *t)
{
    PlayerFxSparkleBurst *strc = TASK_PAYLOAD(t);
    VramHeap_Release(strc->vram);
}

void PlayerFxSlideDust_OnDestroy(TaskNode *t)
{
    PlayerFxSparkleBurst *strc = TASK_PAYLOAD(t);
    VramHeap_Release(strc->vram);
}

void PlayerFxOrphanC_OnDestroy(TaskNode *t)
{
    PlayerFxSparkleBurst *strc = TASK_PAYLOAD(t);
    VramHeap_Release(strc->vram);
}

void PlayerFxOrphanD_OnDestroy(TaskNode *t)
{
    PlayerFxSparkleBurst *strc = TASK_PAYLOAD(t);
    VramHeap_Release(strc->vram);
}

void PlayerFxSonicAirAttack_OnDestroy(TaskNode *t)
{
    PlayerFxSparkleBurst *strc = TASK_PAYLOAD(t);
    VramHeap_Release(strc->vram);
}

void PlayerFxOrphanE_OnDestroy(TaskNode *t)
{
    PlayerFxSparkleBurst *strc = TASK_PAYLOAD(t);
    VramHeap_Release(strc->vram);
}

void PlayerFxBoundEcho_OnDestroy(TaskNode *t)
{
    PlayerFxSparkleBurst *strc = TASK_PAYLOAD(t);
    VramHeap_Release(strc->vram);
}

void PlayerFxKnucklesFloat_OnDestroy(TaskNode *t)
{
    PlayerFxSparkleBurst *strc = TASK_PAYLOAD(t);
    VramHeap_Release(strc->vram);
}

void PlayerAmyHearts_OnDestroy(TaskNode *t)
{
    PlayerFxSparkleBurst *strc = TASK_PAYLOAD(t);
    VramHeap_Release(strc->vram);
}

void PlayerAmyHeartsAirAttack_OnDestroy(TaskNode *t)
{
    PlayerFxSparkleBurst *strc = TASK_PAYLOAD(t);
    VramHeap_Release(strc->vram);
}

void PlayerAmyHeartsAirPiko_OnDestroy(TaskNode *t)
{
    PlayerFxSparkleBurst *strc = TASK_PAYLOAD(t);
    VramHeap_Release(strc->vram);
}

void PlayerFxOrphanF_OnDestroy(TaskNode *t)
{
    PlayerFxSparkleBurst *strc = TASK_PAYLOAD(t);
    VramHeap_Release(strc->vram);
}

void PlayerAmyHeartsTagAir_OnDestroy(TaskNode *t)
{
    PlayerFxSparkleBurst *strc = TASK_PAYLOAD(t);
    VramHeap_Release(strc->vram);
}

void PlayerFxOrphanG_OnDestroy(TaskNode *t)
{
    PlayerFxSparkleBurst *strc = TASK_PAYLOAD(t);
    VramHeap_Release(strc->vram);
}

void PlayerFxWorldSprite_Task(void)
{
    PlayerFxWorldSprite *strc = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &strc->s;

    if (FRAME_BIT_GET(s, ANIM_OVER)) {
        Tasks_Kill(gRunningTask);
        return;
    }
    s->x = strc->worldX - gCameraState.x;
    s->y = strc->worldY - gCameraState.y;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void PlayerFxWaterSplash_Task(void)
{
    PlayerFxWorldSprite *strc = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &strc->s;

    if (FRAME_BIT_GET(s, ANIM_OVER)) {
        Tasks_Kill(gRunningTask);
        return;
    }
    s->x = strc->worldX - gCameraState.x;
    s->y = strc->worldY - gCameraState.y;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void PlayerFxSonicAirAttack_Task(void)
{
    PlayerFxOwnedSprite *strc = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &strc->s;
    PlayerActor *p = strc->p;

    if (FRAME_BIT_GET(s, ANIM_OVER) || (p->identityBits.animState != PAS_SONIC_AIR_ATTACK)) {
        Tasks_Kill(gRunningTask);
        return;
    }
    s->x = I(p->qWorldX) - gCameraState.x;
    s->y = I(p->qWorldY) - gCameraState.y;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void PlayerFxTagPartnerPalette_Task(void)
{
    PlayerFxOwnedSpriteParam *strc = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &strc->s;
    PlayerActor *p = strc->p;

    if (MOVE_FLAG_DEAD & p->moveState) {
        PlayerFxTagCharge_BeginFinish(p);
    } else {
        if (!(MOVE_FLAG_TAG_SUMMONED & p->moveState)) {
            Tasks_Kill(p->taskTagGatheredFx);
            p->taskTagGatheredFx = NULL;
            return;
        }
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void PlayerFxForcedSlide_Task(void)
{
    PlayerActor *player;
    PlayerFxOwnedSpriteParam *strc = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &strc->s;

    player = strc->p;
    if (player->stateFn != PlayerGimmick_StateForcedSlide) {
        PlayerSfx_Stop(player, SFX_SLIDE_SPRAY);
        Tasks_Kill(gRunningTask);
        return;
    }
    PlayerSfx_StartOrKeep(player, SFX_SLIDE_SPRAY);
    s->x = ((s32)player->qWorldX >> 8) - gCameraState.x;
    s->y = ((s32)player->qWorldY >> 8) - gCameraState.y;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void PlayerFxOrphanH_OnDestroy(struct TaskNode *t)
{
    PlayerFxSparkleBurst *strc = TASK_PAYLOAD(t);
    VramHeap_Release(strc->vram);
}

// TODO: const data order
const s16 kPlayerCharAnimBases[PLAYABLE_COUNT] = {
    [CHARACTER_SONIC] = ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, IDLE), [CHARACTER_CREAM] = ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_CREAM, IDLE),
    [CHARACTER_TAILS] = ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_TAILS, IDLE), [CHARACTER_KNUCKLES] = ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_KNUCKLES, IDLE),
    [CHARACTER_AMY] = ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_AMY, IDLE),
};
const u16 kPlayerStateAnims[][2] = {
    // TODO(Jace): Use ANIM_SET_ID_AND_PATTERN() / ANIM__ID_PATTERN() macros for ALL entries in here?
    // Shared anims/states
    [PAS_IDLE] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, IDLE), 0 },
    [PAS_LOOK_UP] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, LOOK_UP), 0 },
    [PAS_LOOK_DOWN] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, LOOK_DOWN), 0 },
    [3] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, TAG_ACTION_HOLD), 0 },
    [4] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, TAG_ACTION_HOLD_LOOK_UP), 0 },
    [5] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, TAG_ACTION_HOLD_LOOK_DOWN), 0 },
    [6] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, AWAIT_INPUT_A), 0 },
    [7] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, AWAIT_INPUT_B), 0 },
    [8] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, RUN), 0 },
    [9] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, TAG_ACTION_RUN), 0 },
    [10] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, SPIN_DASH), 0 },
    [11] = { ANIM_SET_ID_AND_PATTERN(SA3, CHARACTERS, CHARACTER_SONIC, SPIN_NEUTRAL, BALL) },
    [12] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, TURN), 0 },
    [13] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, PLY_013), 0 },
    [14] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, PLY_014), 0 },
    [15] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, PLY_015), 0 },
    [16] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, BRAKE), 0 },
    [17] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, BRAKE_SLIDING), 0 },
    [18] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, BRAKE_TAG_ACTION), 0 },
    [19] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, SPIN_JUMP_A), 0 },
    [20] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, SPIN_JUMP_B), 0 },
    [21] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, JUMP_TAG_ACTION), 0 },
    [22] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, LANDING), 0 },
    [23] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, LANDING_TAG_ACTION), 0 },
    [24] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, FALL), 0 },
    [25] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, JUMP_DASH), 0 },
    [26] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, UNUSED__FLY_EXHAUSTED), 0 },
    [27] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, UNUSED__FLY_CANCEL), 0 },
    [28] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, NULL_28), 0 },
    [29] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, UNNAMED_29), 0 },
    [30] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, NULL_30), 0 },
    [31] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, NULL_31), 0 },
    [32] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, NULL_32), 0 },
    [PAS_PUSH] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, PUSH), 0 },
    [PAS_EDGE_FORWARD] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, EDGE_FORWARD), 0 },
    [PAS_EDGE_BACKWARD] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, EDGE_BACKWARD), 0 },
    [36] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, BREATHE), 0 },
    [37] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, ATK_NEUTRAL_A), 0 },
    [38] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, ATK_NEUTRAL_B), 0 },
    [39] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, NULL_39), 0 },
    [40] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, NULL_40), 0 },
    [41] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, NULL_41), 0 },
    [42] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, ATK_PIKO_PIKO), 0 },
    [43] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, ATK_AIR), 0 },
    [44] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, ATK_PIKO_PIKO_AIR), 0 },
    [45] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, NULL_45), 0 },
    [46] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, NULL_46), 0 },
    [47] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, ATK_AIR_2), 0 },
    [48] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, AWAIT_INPUT_AMY_HEARTS), 0 },
    [49] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, RUN_2), 0 },
    [50] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, IDLE_2), 0 },
    [51] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, NULL_51), 0 },
    [52] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, UNUSED__LEAP), 0 },
    [53] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, CURL), 0 },
    [54] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, WALL_SPIN_DASH), 0 },
    [55] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, EDGE_HOLD), 0 },
    [56] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, SPIN_ATTACK_2), 0 },
    [57] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, SPIN_ATTACK_2), 0 },
    [58] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, NULL_58), 0 },
    [59] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, NULL_59), 0 },
    [60] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, NULL_60), 0 },
    [61] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, NULL_61), 0 },
    [62] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, NULL_62), 0 },
    [63] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, NULL_63), 0 },
    [64] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, NULL_64), 0 },
    [65] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, NULL_65), 0 },
    [66] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, NULL_66), 0 },
    [67] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, SWIM), 0 },
    [68] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, FLY_CHANGE_DIR), 0 },
    [69] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, FLY_EXHAUSTED_2), 0 },
    [70] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, SWIM_DASH), 0 },
    [71] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, SWIM_TURN), 0 },
    [72] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, NULL_72), 0 },
    [73] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, TRIP_DASH), 0 },
    [74] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, NULL_74), 0 },
    [75] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, SWIM_FLOAT), 0 },
    [76] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, SWIM_FLOAT_TURN), 0 },
    [77] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, SWIM_FLOAT_LOOK_UP), 0 },
    [78] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, SWIM_FLOAT_MOVE), 0 },
    [79] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, NULL_79), 0 },
    [80] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, UPPER_DASH), 0 },
    [81] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, BOUNCE_ATTACK), 0 },
    [82] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, NULL_82), 0 },
    [83] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, NULL_83), 0 },
    [84] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, NULL_84), 0 },
    [85] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, NULL_85), 0 },
    [86] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, NULL_86), 0 },
    [87] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, NULL_87), 0 },
    [88] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, NULL_88), 0 },
    [89] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, AIR_DASH), 0 },
    [90] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, NULL_90), 0 },
    [91] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, PIGGY_BACK), 0 },
    [92] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, HANGING), 0 },
    [93] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, HANGING_TURN), 0 },
    [94] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, GLIDING_ATOP), 0 },
    [95] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, GLIDING_ATOP_TURN), 0 },
    [96] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, THROW), 0 },
    [97] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, NULL_97), 0 },
    [98] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, COMMAND_CHEESE), 0 },
    [99] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, COMMAND_CHEESE_AIR), 0 },
    [100] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, COMMAND_CHEESE_AIR_2), 0 },
    [101] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, UPPER_SPIN), 0 },
    [102] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, HIT), 0 },
    [103] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, DIED), 0 },
    [104] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, TRICK_UP), 0 },
    [105] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, TRICK_SIDE), 0 },
    [106] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, TRICK_NEUTRAL), 0 },
    [107] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, TRICK_DOWN), 0 },
    [108] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, JUMP), 0 },
    [109] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, CORKSCREW_RUN), 0 },
    [110] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, AIR_DASH), 0 },
    [111] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, GRINDING_NEUTRAL), 0 },
    [112] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, CORKSCREW_RUN), 0 },
    [113] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, GRINDING_BAIL_JUMP), 0 },
    [114] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, NULL_114), 0 },
    [115] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, GRINDING_2), 0 },
    [116] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, GRINDING_2_DASH), 0 },
    [117] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, GRINDING_2_SPIN), 0 },
    [118] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, NULL_118), 0 },
    [119] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, AIR_STREAM), 0 },
    [120] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, ROTATING_HANDLE_A), 0 },
    [121] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, ROTATING_HANDLE_B), 0 },
    [122] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, HANDLE_HANGING), 0 },
    [123] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, UNUSED_123), 0 },
    [124] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, UNUSED_124), 0 },
    [125] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, HANDLE_GROUND), 0 },
    [126] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, UNUSED_126), 0 },
    [127] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, BOUNCE_CAPSULE_TOP), 0 },
    [128] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, UNUSED_128), 0 },
    [129] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, CORKSCREW_RUN_2), 0 },
    [130] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, CORKSCREW_RUN_Y_AXIS), 0 },
    [131] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, SPIN_ATTACK_3), 0 },
    [132] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, UNUSED_132), 0 },
    [133] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, POLE_DANCE), 0 },
    [134] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, UNUSED_134), 0 },
    [135] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, UNUSED_135), 0 },
    [136] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, ICE_SLIDE), 0 },
    [137] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, UNKNOWN_137), 0 },
    [138] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, FALL_GRIP), 0 },
    [139] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, HIT_2), 0 },
    [140] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, HANGING_2), 0 },
    [141] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, IDLE_3), 0 },
    [142] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, BARREL_HANG), 0 },
    [143] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, FROZEN), 0 },
    [144] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, SP_STAGE_PILOT), 0 },
    [145] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, UNKNOWN_145), 0 },
    [146] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, SP_STAGE_IDLE), 0 },
    [147] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, SP_STAGE_TRIPPING), 0 },
    [148] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, SP_STAGE_WALK), 0 },
    [149] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, SP_STAGE_JUMP), 0 },
    [150] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, SP_STAGE_TRIPPING_2), 0 },
    [151] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, SP_STAGE_LAP_1_SUCCESS), 0 },
    [152] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, UNKNOWN_152), 0 },
    [153] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, SP_STAGE_LAP_2_SUCCESS), 0 },
    [154] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, SP_STAGE_CHAOS_EMERALD), 0 },
    [155] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, UNKNOWN_155), 0 },
    [156] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, SP_STAGE_FAILURE), 0 },
    [157] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, STAGE_CLEAR_NEUTRAL), 0 },
    [158] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, STAGE_CLEAR_GOLD), 0 },
    [159] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, UNKNOWN_159), 0 },
    [160] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, UNKNOWN_160), 0 },
    [161] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, BOSS_CLEAR), 0 },
    [162] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, SNAP), 0 },
    [PAS_SHARED_OMOCHAO_PICK_PICK_UP] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, OMOCHAO_PICK_UP), 0 },
    [PAS_SHARED_OMOCHAO_PICK_SQUAT] = { CHAR_ANIM_ENTRY(SA3, OMOCHAO_PICK_UP), 1 },

    // CHARACTER_SONIC
    [PAS_SONIC_SOMERSAULT] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, ATK_NEUTRAL_A), 0 },
    [166] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, ATK_NEUTRAL_B), 0 },
    [167] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, ATK_AIR), 0 },
    [168] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, ATK_PIKO_PIKO), 0 },
    [169] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, TRICK_SIDE), 0 },
    [170] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, TRICK_DOWN), 0 },
    [171] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, JUMP_DASH), 0 },
    [172] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, UPPER_DASH), 0 },
    [173] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, TRICK_UP), 0 },
    [174] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, THROW), 0 },
    [175] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, GLIDING_ATOP), 0 },
    [176] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, GLIDING_ATOP_TURN), -1 },
    [177] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, GRINDING_2), 0 },
    [178] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, GRINDING_2), 1 },
    [179] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, GRINDING_2_SPIN), 0 },

    // CHARACTER_CREAM
    [180] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_CREAM, ATK_NEUTRAL_A), 0 },
    [181] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_CREAM, ATK_NEUTRAL_B), 0 },
    [182] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_CREAM, NULL_40), 0 },
    [183] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_CREAM, NULL_41), 0 },
    [184] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_CREAM, ATK_PIKO_PIKO), 0 },
    [185] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_CREAM, ATK_AIR), 0 },
    [186] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_CREAM, ATK_AIR_2), 0 },
    [187] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_CREAM, GROUND_POUND), 0 },
    [188] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_CREAM, FLY), 0 },
    [189] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_CREAM, FLY), 1 },
    [190] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_CREAM, FLY_EXHAUSTED), 0 },
    [191] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_CREAM, FLY_CANCEL), 0 },
    [192] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_CREAM, UMBRELLA_GLIDE), 0 },
    [193] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_CREAM, SWIM_FLOAT), 0 },
    [194] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_CREAM, SWIM_FLOAT_TURN), 0 },
    [195] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_CREAM, SWIM_FLOAT_LOOK_UP), 0 },
    [196] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_CREAM, SWIM_FLOAT_MOVE), 0 },
    [197] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_CREAM, TRICK_UP), 0 },
    [198] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_CREAM, TRICK_SIDE), 0 },
    [199] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_CREAM, THROW), 0 },
    [200] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_CREAM, GLIDING_ATOP), 0 },
    [201] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_CREAM, GLIDING_ATOP_TURN), -1 },

    // CHARACTER_TAILS
    [202] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_TAILS, ATK_NEUTRAL_A), 0 },
    [203] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_TAILS, ATK_NEUTRAL_B), 0 },
    [204] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_TAILS, ATK_PIKO_PIKO), 0 },
    [205] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_TAILS, ATK_AIR), 0 },
    [206] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_TAILS, FLY), 0 },
    [207] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_TAILS, FLY_TURN), 0 },
    [208] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_TAILS, FLY_EXHAUSTED), 0 },
    [209] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_TAILS, UNNAMED_29), 0 },
    [210] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_TAILS, UNNAMED_29), 1 },
    [211] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_TAILS, NULL_30), 0 },
    [212] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_TAILS, NULL_31), 0 },
    [213] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_TAILS, NULL_32), 0 },
    [214] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_TAILS, SWIM), 0 },
    [215] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_TAILS, FLY_CHANGE_DIR), 0 },
    [216] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_TAILS, FLY_EXHAUSTED_2), 0 },
    [217] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_TAILS, SWIM_DASH), 0 },
    [218] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_TAILS, SWIM_TURN), 0 },
    [219] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_TAILS, TRICK_UP), 0 },
    [220] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_TAILS, TRICK_SIDE), 0 },
    [221] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_TAILS, TRICK_DOWN), 0 },
    [222] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_TAILS, NULL_85), 0 },
    [223] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_TAILS, THROW), 0 },
    [224] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_TAILS, GLIDING_ATOP), 0 },
    [225] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_TAILS, GLIDING_ATOP_TURN), -1 },

    // CHARACTER_KNUCKLES
    [226] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_KNUCKLES, ATK_NEUTRAL_A), 0 },
    [227] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_KNUCKLES, ATK_NEUTRAL_B), 0 },
    [228] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_KNUCKLES, SPIRAL_UPPER), 0 },
    [229] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_KNUCKLES, DRILL_CLAW), 0 },
    [230] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_KNUCKLES, ATK_PIKO_PIKO), 0 },
    [231] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_KNUCKLES, GLIDE), 0 },
    [232] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_KNUCKLES, GLIDE_TURN), -1 },
    [233] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_KNUCKLES, GLIDE_LAND), 0 },
    [234] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_KNUCKLES, GLIDE_GROUND_SLIDE), 0 },
    [235] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_KNUCKLES, ATK_AIR_PUNCH), 1 },
    [236] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_KNUCKLES, ATK_AIR_PUNCH), 0 },
    [237] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_KNUCKLES, KNUCKLEHEAD), 0 },
    [238] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_KNUCKLES, WALL_ATTACH), 0 },
    [239] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_KNUCKLES, WALL_CLIMB), 2 },
    [240] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_KNUCKLES, SWIM_FLOAT), 0 },
    [241] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_KNUCKLES, SWIM_FLOAT_TURN), 0 },
    [242] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_KNUCKLES, SWIM_FLOAT_LOOK_UP), 0 },
    [243] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_KNUCKLES, SWIM_MOVE), 0 },
    [244] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_KNUCKLES, WALL_SPIN_DASH), 0 },
    [245] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_KNUCKLES, WALL_CLIMB), 3 },
    [246] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_KNUCKLES, OUTLIER_SPIN), 0 },

    // CHARACTER_AMY
    [247] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_AMY, SPIN_DASH_CHARGE), 0 },
    [248] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_AMY, LEAP), 0 },
    [249] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_AMY, AWAIT_INPUT_AMY_HEARTS), 0 },
    [250] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_AMY, RUN_2), 0 },
    [251] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_AMY, IDLE_2), 0 },
    [252] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_AMY, JUMP), 0 },
    [253] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_AMY, AIR_DASH), 0 },
    [254] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_AMY, ATK_PIKO_PIKO), 0 },
    [255] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_AMY, BIG_HAMMER_ATTACK), 0 },
    [256] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_AMY, TRICK_DOWN), 0 },
    [257] = { 725, 0 },
    [258] = { 726, 0 },
    [259] = { 695, 0 },
    [260] = { 696, 0 },
    [261] = { 681, 0 },
    [262] = { 683, 0 },
    [263] = { 756, 0 },
    [264] = { 757, 0 },
    [265] = { 748, 0 },
    [266] = { 746, 0 },
    [267] = { 747, -1 },
    [268] = { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_AMY, ATK_PIKO_PIKO), 0 },
    [269] = { 738, 0 },

    // Super Sonic
    [PAS_SUPER_SONIC_MOVE_0] = { ANIMATION_SUPER_SONIC_MOVES, 2 },
    [PAS_SUPER_SONIC_MOVE_1] = { ANIMATION_SUPER_SONIC_MOVES, 1 },
    [PAS_SUPER_SONIC_MOVE_2] = { ANIMATION_SUPER_SONIC_MOVES, 3 },
    [PAS_SUPER_SONIC_MOVE_3] = { ANIMATION_SUPER_SONIC_MOVES, 0 },
    [PAS_SUPER_SONIC_DASH_RIGHT] = { ANIMATION_SUPER_SONIC_MOVES, 6 },
    [PAS_SUPER_SONIC_DASH_LEFT] = { ANIMATION_SUPER_SONIC_MOVES, 14 },
    [PAS_SUPER_SONIC_DASH_UP] = { ANIMATION_SUPER_SONIC_MOVES, 18 },
    [PAS_SUPER_SONIC_DASH_DOWN] = { ANIMATION_SUPER_SONIC_MOVES, 10 },
    [PAS_SUPER_SONIC_DASH_UP_RIGHT] = { ANIMATION_SUPER_SONIC_MOVES, 4 },
    [PAS_SUPER_SONIC_DASH_DOWN_RIGHT] = { ANIMATION_SUPER_SONIC_MOVES, 8 },
    [PAS_SUPER_SONIC_DASH_UP_LEFT] = { ANIMATION_SUPER_SONIC_MOVES, 16 },
    [PAS_SUPER_SONIC_DASH_DOWN_LEFT] = { ANIMATION_SUPER_SONIC_MOVES, 12 },
    [PAS_SUPER_SONIC_DASH_END_RIGHT] = { ANIMATION_SUPER_SONIC_MOVES, 7 },
    [PAS_SUPER_SONIC_DASH_END_LEFT] = { ANIMATION_SUPER_SONIC_MOVES, 15 },
    [PAS_SUPER_SONIC_DASH_END_UP] = { ANIMATION_SUPER_SONIC_MOVES, 19 },
    [PAS_SUPER_SONIC_DASH_END_DOWN] = { ANIMATION_SUPER_SONIC_MOVES, 11 },
    [PAS_SUPER_SONIC_DASH_END_UP_RIGHT] = { ANIMATION_SUPER_SONIC_MOVES, 5 },
    [PAS_SUPER_SONIC_DASH_END_DOWN_RIGHT] = { ANIMATION_SUPER_SONIC_MOVES, 9 },
    [PAS_SUPER_SONIC_DASH_END_UP_LEFT] = { ANIMATION_SUPER_SONIC_MOVES, 17 },
    [PAS_SUPER_SONIC_DASH_END_DOWN_LEFT] = { ANIMATION_SUPER_SONIC_MOVES, 13 },
    [PAS_SUPER_SONIC_TAG_ACTION_0] = { ANIMATION_SUPER_SONIC_TAG_ACTION_HOLD, 0 },
    [PAS_SUPER_SONIC_TAG_ACTION_1] = { ANIMATION_SUPER_SONIC_TAG_ACTION_HOLD, 1 },
    [PAS_SUPER_SONIC_PARALYSED] = { ANIMATION_SUPER_SONIC_PARALYSED, 0 },
    [PAS_SUPER_SONIC_TRANSFORMATION_0] = { ANIMATION_SONIC_TO_SUPER_SONIC, 0 },
    [PAS_SUPER_SONIC_TRANSFORMATION_1] = { ANIMATION_SONIC_TO_SUPER_SONIC, 1 },
    [PAS_SUPER_SONIC_TRANSFORMATION_2] = { ANIMATION_SONIC_TO_SUPER_SONIC, 2 },
    [PAS_SUPER_SONIC_TRANSFORMATION_3] = { ANIMATION_SONIC_TO_SUPER_SONIC, 3 },
    [PAS_SUPER_SONIC_TRANSFORMATION_4] = { ANIMATION_SONIC_TO_SUPER_SONIC, 4 },
    [PAS_SUPER_SONIC_TRANSFORMATION_5] = { ANIMATION_SONIC_TO_SUPER_SONIC, 5 },
    [PAS_SUPER_SONIC_TRANSFORMATION_6] = { ANIMATION_SONIC_TO_SUPER_SONIC, 6 },
    [PAS_NEO_EGGMOBILE_A] = { ANIMATION_NEO_EGGMOBILE, 0 },
    [PAS_NEO_EGGMOBILE_B] = { ANIMATION_NEO_EGGMOBILE, 2 },
    [PAS_NEO_EGGMOBILE_C] = { ANIMATION_NEO_EGGMOBILE, 3 },
    [PAS_NEO_EGGMOBILE_D] = { ANIMATION_NEO_EGGMOBILE, 1 },
    [PAS_NEO_EGGMOBILE_E] = { ANIMATION_NEO_EGGMOBILE, 4 },
    [PAS_NEO_EGGMOBILE_F] = { ANIMATION_NEO_EGGMOBILE, 0 },
    [PAS_NEO_EGGMOBILE_G] = { ANIMATION_NEO_EGGMOBILE, 5 },
    [PAS_NEO_EGGMOBILE_H] = { ANIMATION_NEO_EGGMOBILE, 0 },
};
const s16 kPlayerRingSpeedAccel[RING_TIER_TOTAL][2] = {
    { 8, Q(0.25) }, { 12, Q(0.25) }, { 14, Q(0.25) }, { 16, Q(0.25) }, { 18, Q(0.25) },
};
const s16 kPlayerRingSpeedBoostThresholds[RING_TIER_TOTAL] = {
    Q(8.00), Q(7.96875), Q(6.5625), Q(5.625), Q(4.21875),
};

void PlayerFxAfterImages_SpawnTrail(PlayerActor *p)
{
    AfterImageTrail *strc;
    u32 unusedValue;
    SpriteInstanceHb2 *s;
    SpriteAffineParams *tf;

    if (ACTIVE_PLAY_MODE == GAME_MODE_MP_MULTI_PACK) {
        gStageData.afterImageTask = NULL;
    } else if (((gStageData.zone == ZONE_INDEX_EXTRA) || (&gPlayers[gStageData.playerIndex] == p))) {
        if ((gStageData.zone != ZONE_INDEX_EXTRA) || (p == &gPlayers[PLAYER_SLOT_A])) {
            if (gStageData.afterImageTask == NULL) {
                gStageData.afterImageTask = Tasks_Spawn(PlayerFxAfterImages_TaskFollow, sizeof(AfterImageTrail), 0x4000U, 0U, PlayerFxAfterImages_OnDestroy);
                strc = TASK_PAYLOAD(gStageData.afterImageTask);
                s = &strc->s;
                if ((PLAY_MODE_IS_SOLO_OR_COOP(ACTIVE_PLAY_MODE))) {
                    s->tiles = OBJ_VRAM0 + 0x2000;
                } else if (ACTIVE_PLAY_MODE == GAME_MODE_MP_MULTI_PACK) {
                    s->tiles = OBJ_VRAM0 + 0x2000;
                }
                s->frameFlags = 0x2000;
                s->animId = ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, IDLE); // probably gets overwritten
                s->x = 0;
                s->y = 0;
                s->oamOrderBits = 0x480;
                s->qFrameTimer = 0;
                s->lastAnimId = -1;
                s->variant = 0;
                s->lastVariantId = -1;
                s->playbackRate = 0x10;
                s->paletteSlot = 2;
                s->hitboxSlots[0].index = -1;
                s->hitboxSlots[1].index = -1;
                tf = &strc->tf;
                tf->rotation = 0;
                tf->qScaleX = Q(1);
                tf->qScaleY = Q(1);
                tf->x = 0;
                tf->y = 0;
                strc->historyLag = 2;

                if (gStageData.zone != ZONE_INDEX_EXTRA) {
                    SpriteAnim_UploadFirstPalette((u16)(kPlayerStateAnims[PAS_AFTER_IMAGE_PALETTE][0] + kPlayerCharAnimBases[p->identityBits.character]),
                                                    0x10);
                } else {
                    SpriteAnim_UploadFirstPalette(ANIMATION_PALETTE_SUPER_SONIC_AFTER_IMAGE, 0x10);
                }

                gPlayerAfterImageHistory.owner = p;
                gPlayerAfterImageHistory.index = 0;
                PlayerFxAfterImages_ClearPoses();
            }
        }
    }
}

void PlayerFxAfterImages_RecordPose(PlayerActor *p)
{
    PlayerDrawBlock *psiBody;
    SpriteAffineParams *tf;
    PlayerFxAfterImageFrame *pose;
    SpriteInstanceHb2 *s;

    pose = &gPlayerAfterImageHistory.frames[gPlayerAfterImageHistory.index];
    psiBody = p->bodyDraw;
    tf = &psiBody->tf;
    s = &psiBody->s;
    gPlayerAfterImageHistory.index = (u8)((gPlayerAfterImageHistory.index + 1) & 7);
    pose->qWorldX = p->qWorldX;
    pose->qWorldY = p->qWorldY;
    pose->frameFlags = s->frameFlags;
    pose->moveState = p->moveState;
    pose->animId = p->identityBits.animIndex;
    pose->rotation = tf->rotation;
    pose->variantId = p->identityBits.animPattern;
    pose->playbackRate = s->playbackRate;
}

void PlayerFxAfterImages_TaskFollow(void)
{
    PlayerFxAfterImageFrame *subStrc;
    AfterImageTrail *afterImgs = TASK_PAYLOAD(gRunningTask);
    SpriteInstanceHb2 *s;
    u32 unkVal;

    if (!gPlayerAfterImageHistory.owner->identityBits.boostEngaged) {
        return;
    }
    if (gStageData.hudHidden) {
        return;
    }
    if ((gStageData.zone == ZONE_INDEX_EXTRA) && (gPlayers[PLAYER_SLOT_A].moveState & MOVE_FLAG_DEAD)) {
        return;
    }

    subStrc = &gPlayerAfterImageHistory.frames[((gPlayerAfterImageHistory.index + 8 - afterImgs->historyLag) % 8u & 6)];
    if (afterImgs->historyLag == 6) {
        afterImgs->historyLag = 2;
    } else {
        afterImgs->historyLag += 2;
    }

    s = &afterImgs->s;
    s->animId = subStrc->animId;
    s->variant = subStrc->variantId;
    s->playbackRate = subStrc->playbackRate;
    s->frameFlags = subStrc->frameFlags | 0x40000;
    s->x = I(subStrc->qWorldX) - gCameraState.x;
    s->y = I(subStrc->qWorldY) - gCameraState.y;
    afterImgs->tf.rotation = (u16)subStrc->rotation;
    afterImgs->tf.x = s->x;
    afterImgs->tf.y = s->y;
    SpriteAnim_Step((SpriteInstance *)s);

    if (0x20 & s->frameFlags) {
        s->frameFlags = s->frameFlags & ~0x1F;
        s->frameFlags |= (u8)(gAffineSlotNext++ | 0x20);
        if (subStrc->moveState & 1) {
            afterImgs->tf.qScaleX = +Q(1);
        } else {
            afterImgs->tf.qScaleX = -Q(1);
        }

        if (subStrc->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            afterImgs->tf.qScaleX = -afterImgs->tf.qScaleX;
        }
        SpriteXform_Apply((SpriteInstance *)s, &afterImgs->tf);
    } else {
        s->frameFlags &= ~0x3F;
        if (subStrc->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            FRAME_BIT_RAISE(s, Y_FLIP);
        } else {
            FRAME_BIT_LOWER(s, Y_FLIP);
        }
    }
    if (gStageData.stageState == STAGE_STATE_INTRO) {
        if (gStageData.introObjFlags & INTRO_OBJ_TRANSLUCENT) {
            s->frameFlags |= 0x80;
        } else {
            s->frameFlags &= ~0x80;
        }
        if (INTRO_OBJ_HIDDEN & gStageData.introObjFlags) {
            unkVal = 0;
        }
    } else {
        s->frameFlags &= ~0x80;
        unkVal = 1;
    }
    if (unkVal != 0) {
        SpriteDraw_Emit((SpriteInstance *)s);
    }
}

void PlayerBoost_Activate(PlayerActor *p) { p->identityBits.boostEngaged = TRUE; }

void PlayerBoost_Cancel(PlayerActor *p)
{
    p->identityBits.boostEngaged = FALSE;
    p->boostGauge = 0;
}

void PlayerFxAfterImages_OnDestroy(struct TaskNode *t) { }

void PlayerFxAfterImages_ClearPoses(void)
{
    PlayerFxAfterImageFrame *pose = &gPlayerAfterImageHistory.frames[0];
    s16 i;

    for (i = 0; i < (s32)ARRAY_COUNT(gPlayerAfterImageHistory.frames); i++, pose++) {
        pose->qWorldX = 0;
        pose->qWorldY = 0;
        pose->frameFlags = 0;
        pose->moveState = 0;
        pose->animId = 0;
        pose->rotation = 0;
        pose->variantId = 0;
        pose->playbackRate = 0x10;
    }
}

#ifndef NON_MATCHING
void SpriteAnim_UploadFirstPalette(u16 animId, u16 insertOffset)
{
    s32 palId;
    u16 destOffset;
    u32 numColors;
    const s32 *cmd;
    u32 cmdId;
#ifndef NON_MATCHING
    // NOTE: This #ifdef is a bit unnecessary,
    //       since other platforms use the AnimOpRecord implementation, but we'll keep it for now.
    register u32 flags asm("r3");
#else
    u32 flags;
#endif

    cmd = (s32 *)*kAnimCmdLists[animId];
    cmdId = *cmd, cmd++;
    if (cmdId == ANIMATION_CMD_PALETTE) {
        palId = *cmd, cmd++;
        numColors = *cmd;
        destOffset = (numColors >> 16);
        destOffset += insertOffset;
        numColors &= 0xFF;
        flags = gCoreFlags;
        if (FLAGS_PALETTE_FILTER_OBJ & flags) {
            PaletteFilter_UploadObjThroughMap(&gSpriteTableBase->palettes[palId * 16], destOffset, numColors);
            return;
        }

        DmaCopy16(3, &gSpriteTableBase->palettes[palId * 16], &gObjPaletteShadow[destOffset], numColors << 1);

        flags |= SYS_FLAG_OBJ_PAL_DIRTY;
        gCoreFlags = flags;
    }
}
#else
// This should be kept for Big Endian platforms...
void SpriteAnim_UploadFirstPalette(u16 animId, u16 insertOffset)
{
    s32 palId;
    u16 destOffset;
    u32 numColors;
    const AnimOpRecord *cmd;
    u32 cmdId;

    cmd = *kAnimCmdLists[animId];
    if (cmd->loadPalette.opcode == ANIMATION_CMD_PALETTE) {
        palId = cmd->loadPalette.paletteIndex;
        numColors = cmd->loadPalette.numColors;
        destOffset = cmd->loadPalette.destColorOffset + insertOffset;
        if (FLAGS_PALETTE_FILTER_OBJ & gCoreFlags) {
            PaletteFilter_UploadObjThroughMap(&gSpriteTableBase->palettes[palId * 16], destOffset, numColors);
            return;
        }

        DmaCopy16(3, &gSpriteTableBase->palettes[palId * 16], &gObjPaletteShadow[destOffset], numColors << 1);

        gCoreFlags |= SYS_FLAG_OBJ_PAL_DIRTY;
    }
}
#endif

void PlayerSonic_StartJumpDash(PlayerActor *p)
{
    Player_ClearTransientState(p);
    p->bodyDraw->s.frameFlags &= ~0x4000;
    p->moveState |= (MOVE_FLAG_IN_AIR | MOVE_FLAG_SPINNING);
    Player_SetCurledHitbox(p);
    p->identityBits.animState = PAS_SONIC_AIR_DASH;
    p->identityBits.animPattern = 0;
    p->rotation = 0;

    if (p->moveState & MOVE_FLAG_FACING_LEFT) {
        if (p->qSpeedAirX > -Q(4)) {
            p->qSpeedAirX -= Q(4);
            if (p->qSpeedAirX < -Q(6)) {
                p->qSpeedAirX = -Q(6);
            } else if (p->qSpeedAirX > -Q(4)) {
                p->qSpeedAirX = -Q(4);
            }
        }
    } else if (p->qSpeedAirX < +Q(4)) {
        p->qSpeedAirX += Q(4);

        if (p->qSpeedAirX > +Q(6)) {
            p->qSpeedAirX = +Q(6);
        } else if (p->qSpeedAirX < +Q(4)) {
            p->qSpeedAirX = +Q(4);
        }
    }
    p->qSpeedAirY = -Q(1.5);
    p->idleLookTimer = 4;
    PlayerSfx_Start(p, SFX_AIR_DASH);
    PlayerState_AssignHandler(p, PlayerSonic_StateJumpDash);
    PlayerSonic_StateJumpDash(p);
}

void Player_StartTrickSideSonicAmy(PlayerActor *p)
{
    Player_ClearTransientState(p);
    p->bodyDraw->s.frameFlags &= ~0x4000;
    Player_SetStandingHitbox(p);
    if (p->moveState & MOVE_FLAG_FACING_LEFT) {
        if (p->qSpeedAirX > -Q(3)) {
            p->qSpeedAirX -= Q(3);
            if (p->qSpeedAirX < -Q(5)) {
                p->qSpeedAirX = -Q(5);
            }
        }
    } else {
        if (p->qSpeedAirX < Q(3)) {
            p->qSpeedAirX += Q(3);
            if (p->qSpeedAirX > +Q(5)) {
                p->qSpeedAirX = +Q(5);
            }
        }
    }
    p->qSpeedAirY = -Q(1);
    p->moveState |= (MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_IN_AIR);

    switch (p->identityBits.character) {
        case CHARACTER_SONIC:
            p->identityBits.animState = PAS_SONIC_TRICK_SIDE;
            break;
        case CHARACTER_AMY:
            p->identityBits.animState = PAS_AMY_TRICK_SIDE;
            PlayerAmy_SpawnTrickHearts(p);
            break;
    }

    PlayerState_AssignHandler(p, PlayerState_TrickSideSonicAmy);
    PlayerState_TrickSideSonicAmy(p);
}

void PlayerSonic_StateJumpDash(PlayerActor *p)
{
    if (p->identityBits.animPattern != 0) {
        if (p->identityBits.animPattern == 1) {
            if (--p->idleLookTimer == 0) {
                p->identityBits.animPattern += 1;
                Player_SetStandingHitbox(p);
                p->moveState &= ~MOVE_FLAG_SPINNING;
                p->bodyDraw->s.frameFlags &= ~0x4000;
                PlayerState_AssignHandler(p, Player_EnterFall);
                return;
            }
        }
    } else {
        if (--p->idleLookTimer == 0) {
            p->identityBits.animPattern += 1;
            p->idleLookTimer = 20;
        }
    }

    if ((Player_EnforceStageBounds(p) << 0x10) == 0) {
        Player_ApplyGravity(p);
        Player_MoveByVelocity(p);
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);
        if (!(p->moveState & MOVE_FLAG_IN_AIR)) {
            PlayerState_AssignHandler(p, Player_EnterIdle);
        }
    }
}

void PlayerSonic_StateSomersault(PlayerActor *p)
{
    if (p->moveState & MOVE_FLAG_FACING_LEFT) {
        p->qSpeedGround += 14;
        if (p->qSpeedGround > 0) {
            p->qSpeedGround = 0;
        }
    } else {
        p->qSpeedGround -= 14;
        if (p->qSpeedGround < 0) {
            p->qSpeedGround = 0;
        }
    }

    if ((p->bodyDraw->s.frameFlags & 0x4000) || ((s16)p->qSpeedGround == 0)) {
        p->identityBits.animPattern = 1;
        p->identityBits.forceAnimRestart = 1;
        PlayerState_AssignHandler(p, PlayerSonic_StateSomersaultSlide);

        if ((s8)p->dustSpawnCounter == -1) {
            PlayerSfx_Start(p, SFX_SONIC_SOMERSAULT);
            p->idleLookTimer = 64;
        } else {
            PlayerSfx_Start(p, SFX_GROUND_SLIDE);
            p->idleLookTimer = 32;
        }
    }
    if (Player_EnforceStageBounds(p) == 0) {
        Player_GroundSpeedToVelocity(p);
        Player_MoveByVelocity(p);
        Player_CollideGroundWalls(p);
        Player_KeepGroundedOrFall(p);
        Player_SlipOnSteepSlope(p);

        if (p->moveState & MOVE_FLAG_IN_AIR) {
            PlayerState_AssignHandler(p, Player_EnterSpinFall);
            PlayerSfx_Stop(p, SFX_SONIC_SOMERSAULT);
            PlayerSfx_Stop(p, SFX_GROUND_SLIDE);
        }
    }
}

void PlayerSonic_StateSomersaultSlide(PlayerActor *p)
{
    if (p->moveState & MOVE_FLAG_FACING_LEFT) {
        p->qSpeedGround += 14;
        if (p->qSpeedGround > 0) {
            p->qSpeedGround = 0;
        }
    } else {
        p->qSpeedGround -= 14;
        if (p->qSpeedGround < 0) {
            p->qSpeedGround = 0;
        }
    }

    if (p->idleLookTimer-- == 0) {
        p->identityBits.animPattern = 2;
        p->identityBits.forceAnimRestart = 1;
        p->qSpeedGround = 0;
        PlayerState_AssignHandler(p, PlayerSonic_StateSomersaultRecover);
    }

    if (Player_EnforceStageBounds(p) == 0) {
        Player_GroundSpeedToVelocity(p);
        Player_MoveByVelocity(p);
        Player_CollideGroundWalls(p);
        Player_KeepGroundedOrFall(p);
        Player_SlipOnSteepSlope(p);
        if (p->moveState & MOVE_FLAG_IN_AIR) {
            PlayerState_AssignHandler(p, Player_EnterSpinFall);
            PlayerSfx_Stop(p, SFX_SONIC_SOMERSAULT);
            PlayerSfx_Stop(p, SFX_GROUND_SLIDE);
        }

        if (((s8)p->dustSpawnCounter != -1) && !(p->teamAbilities & 0x18)) {
            p->dustSpawnCounter = (p->dustSpawnCounter + 1) & 0xF;
            if ((p->dustSpawnCounter & 0x7) == 7) {
                PlayerFx_SpawnSlideDust(p);
            }
        }
    }
}

void PlayerSonic_StateTrickUp(PlayerActor *p)
{
    if (p->bodyDraw->s.frameFlags & 0x4000) {
        if (p->identityBits.animPattern == 0) {
            p->identityBits.animPattern++;
        }
    }

    PlayerAnim_UpdateJumpPhase(p);

    if (Player_EnforceStageBounds(p) == 0) {
        Player_ApplyGravity(p);
        Player_MoveByVelocity(p);
        Player_LevelAirRotation(p);
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);
        if (p->qSpeedAirY > 0) {
            p->identityBits.animPattern = 2;
            p->moveState &= ((u32)~(MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_SPINNING));
            PlayerState_AssignHandler(p, Player_EnterFall);
        }
    }
}

void PlayerSonic_StartSomersault(PlayerActor *p)
{
    PlayerDrawBlock *unusedSpriteInfo;
    s16 unusedValue;
    u32 unusedFlags;

    Player_ClearTransientState(p);
    p->bodyDraw->s.frameFlags &= ~0x4000;
    Player_ResizeToStandingHitbox(p);

    p->moveState |= MOVE_FLAG_ATTACK_ACTION;
    p->identityBits.animState = PAS_SONIC_SOMERSAULT;

    if (p->moveState & MOVE_FLAG_FACING_LEFT) {
        p->qSpeedGround = -Q(3);
    } else {
        p->qSpeedGround = +Q(3);
    }
    p->dustSpawnCounter = 0;
    PlayerState_AssignHandler(p, PlayerSonic_StateSomersault);
    PlayerSonic_StateSomersault(p);
}

void PlayerSonic_StartFireSomersault(PlayerActor *p)
{
    Player_ClearTransientState(p);
    p->bodyDraw->s.frameFlags &= ~0x4000;
    Player_ResizeToStandingHitbox(p);
    p->moveState |= MOVE_FLAG_ATTACK_ACTION;
    p->identityBits.animState = PAS_SONIC_SOMERSAULT_FAST;
    if (p->moveState & MOVE_FLAG_FACING_LEFT) {
        p->qSpeedGround = -Q(5);
    } else {
        p->qSpeedGround = +Q(5);
    }
    p->dustSpawnCounter = -1;
    PlayerState_AssignHandler(p, PlayerSonic_StateSomersault);
    PlayerSonic_StateSomersault(p);
}

void PlayerSonic_StartAirAttack(PlayerActor *p)
{
    Player_ClearTransientState(p);
    p->bodyDraw->s.frameFlags &= ~0x4000;
    Player_ResizeToCurledHitbox(p);
    p->moveState |= MOVE_FLAG_ATTACK_ACTION | MOVE_FLAGS_JUMPING;
    p->identityBits.animState = PAS_SONIC_AIR_ATTACK;
    p->idleLookTimer = 0x10;
    PlayerSfx_Start(p, SFX_AIR_ATTACK);
    PlayerFx_SpawnSonicAirAttackOverlay(p);
    PlayerState_AssignHandler(p, PlayerSonic_StateAirAttack);
    PlayerSonic_StateAirAttack(p);
}

void PlayerSonic_EnterUpwardDash(PlayerActor *p)
{
    PlayerDrawBlock *unusedSpriteInfo;

    Player_ClearTransientState(p);
    p->bodyDraw->s.frameFlags &= ~0x4000;
    Player_ResizeToCurledHitbox(p);
    p->moveState |= MOVE_FLAG_ATTACK_ACTION | MOVE_FLAGS_JUMPING;
    p->identityBits.animState = PAS_SONIC_UPWARD_DASH;
    p->qSpeedAirX = +Q(0);
    p->qSpeedAirY = -Q(5);
    PlayerSfx_Start(p, SFX_AIR_DASH);
    PlayerState_AssignHandler(p, PlayerSonic_StateTrickUp);
    PlayerSonic_StateTrickUp(p);
}

void PlayerSonic_EnterBoundAttack(PlayerActor *p)
{
    Player_ClearTransientState(p);
    p->bodyDraw->s.frameFlags &= ~0x4000;
    Player_ResizeToCurledHitbox(p);
    p->moveState |= MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_IN_AIR;
    p->identityBits.animState = PAS_SONIC_TRICK_DOWN;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    PlayerSonic_SpawnBoundEcho(p);
    PlayerState_AssignHandler(p, PlayerSonic_StateBoundAttackWindup);
    PlayerSonic_StateBoundAttackWindup(p);
}

void PlayerSonic_StateSomersaultRecover(PlayerActor *p)
{
    if (p->bodyDraw->s.frameFlags & 0x4000) {
        PlayerState_AssignHandler(p, Player_EnterIdle);
    }

    if (Player_EnforceStageBounds(p) == 0) {
        Player_GroundSpeedToVelocity(p);
        Player_MoveByVelocity(p);
        Player_CollideGroundWalls(p);
        Player_KeepGroundedOrFall(p);
        Player_SlipOnSteepSlope(p);
    }
}

void PlayerState_TrickSideSonicAmy(PlayerActor *p)
{
    if ((p->bodyDraw->s.frameFlags & 0x4000) && (p->identityBits.animPattern == 0)) {
        p->identityBits.animPattern = 1;
    }
    PlayerAnim_UpdateJumpPhase(p);
    Player_ApplyAirSteering(p);
    if (Player_EnforceStageBounds(p) == 0) {
        Player_ApplyGravity(p);
        Player_MoveByVelocity(p);
        Player_LevelAirRotation(p);
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);
    }
}

void PlayerSonic_StateAirAttack(PlayerActor *p)
{
    PlayerAnim_UpdateJumpPhase(p);
    Player_ApplyAirSteering(p);

    if (Player_EnforceStageBounds(p) == 0) {
        Player_ApplyGravity(p);
        Player_MoveByVelocity(p);
        Player_LevelAirRotation(p);
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);

        if (--p->idleLookTimer == 0) {
            PlayerState_AssignHandler(p, PlayerState_Airborne);
        }
    }
}

void PlayerSonic_StateBoundAttackWindup(PlayerActor *p)
{
    if (Player_EnforceStageBounds(p) == 0) {
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);

        if (p->bodyDraw->s.frameFlags & 0x4000) {
            if (p->identityBits.animPattern == 0) {
                p->identityBits.animPattern++;
                p->qSpeedAirX = Q(0);
                p->qSpeedAirY = Q(3);
                PlayerState_AssignHandler(p, PlayerSonic_StateBoundAttackDive);
            }
        }
    }
}

void PlayerSonic_StateBoundAttackDive(PlayerActor *p)
{
    if (Player_EnforceStageBounds(p) == 0) {
        Player_ApplyGravity(p);
        Player_MoveByVelocity(p);
        Player_LevelAirRotation(p);
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);
        if (!(p->moveState & MOVE_FLAG_IN_AIR)) {
            p->qSpeedAirX = +Q(0);
            p->qSpeedAirY = -Q(4.5);
            PlayerState_AssignHandler(p, PlayerSonic_StateBoundAttackRebound);
            PlayerSfx_Start(p, SFX_GROUND_POUND_REBOUND);
        }
    }
}

void PlayerSonic_StateBoundAttackRebound(PlayerActor *p)
{
    if (Player_EnforceStageBounds(p) == 0) {
        Player_ApplyGravity(p);
        Player_MoveByVelocity(p);
        Player_LevelAirRotation(p);
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);

        if (p->qSpeedAirY > 0) {
            p->identityBits.animPattern = 2;
            Player_SetStandingHitbox(p);
            PlayerState_AssignHandler(p, Player_EnterFall);
        }
    }
}

void Player_StartTrickUpCreamTails(PlayerActor *p)
{
    Player_ClearTransientState(p);

    if (MOVE_FLAG_SPINNING & p->moveState) {
        p->moveState &= ~MOVE_FLAG_SPINNING;
        Player_ResizeToStandingHitbox(p);
    }
    PlayerTag_AbortCharge(p);
    switch (p->identityBits.character) {
        case CHARACTER_CREAM:
            p->identityBits.animState = PAS_CREAM_TRICK_UP;
            break;
        case CHARACTER_TAILS:
            p->identityBits.animState = PAS_TAILS_TRICK_UP;
    }
    p->identityBits.animPattern = 0;
    p->identityBits.airActionPhase = 1;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    PlayerBoost_Cancel(p);
    p->bodyDraw->s.frameFlags &= ~0x4000;
    p->moveState |= MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_IN_AIR;
    PlayerState_AssignHandler(p, PlayerState_TrickUpCreamTails);
    PlayerState_TrickUpCreamTails(p);
}

void Player_StartTrickDownCreamTails(PlayerActor *p)
{
    Player_ClearTransientState(p);

    if (MOVE_FLAG_SPINNING & p->moveState) {
        p->moveState &= ~MOVE_FLAG_SPINNING;
        Player_ResizeToStandingHitbox(p);
    }
    PlayerTag_AbortCharge(p);
    p->bodyDraw->s.frameFlags &= ~0x4000;

    switch (p->identityBits.character) {
        case CHARACTER_CREAM:
            p->identityBits.animState = PAS_CREAM_TRICK_DOWN;
            PlayerSfx_Start(p, SFX_AIR_TRICK_SA2);
            break;
        case CHARACTER_TAILS:
            p->identityBits.animState = PAS_TAILS_TRICK_DOWN;
            break;
    }

    p->identityBits.airActionPhase = 1;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    PlayerBoost_Cancel(p);
    p->moveState |= MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_IN_AIR;
    PlayerState_AssignHandler(p, PlayerCream_StateGroundPoundWindup);
    PlayerCream_StateGroundPoundWindup(p);
}

void PlayerCream_StartWaterFloat(PlayerActor *p)
{
    s16 sp;
    p->moveState &= ~MOVE_FLAG_SPINNING;
    Player_ResizeToStandingHitbox(p);
    PlayerTag_AbortCharge(p);
    p->moveState &= ~MOVE_FLAG_IN_AIR;
    p->moveState |= MOVE_FLAG_SPECIAL_LOCOMOTION;
    Water_ContainsPoint(I(p->qWorldX), I(p->qWorldY), &sp);
    p->identityBits.animState = PAS_CREAM_WATER_FLOAT;
    if (p->qSpeedAirY < Q(1)) {
        p->qSpeedAirY = Q(1);
    }
    p->qWorldY = Q(sp) + p->qSpeedAirY;
    p->qSpeedAirY >>= 2;
    p->qSpeedGround = 0;
    p->rotation = 0;
    p->identityBits.grindRailId = 0;
    PlayerState_AssignHandler(p, PlayerCream_StateWaterFloat);
    PlayerCream_StateWaterFloat(p);
}

void PlayerCream_StateUmbrellaGlide(PlayerActor *p)
{
    if (!(p->heldKeys & gStageData.padLayout.keyJump)) {
        p->identityBits.animPattern = 2;
        p->identityBits.forceAnimRestart = 1;
        PlayerState_AssignHandler(p, PlayerCream_StateUmbrellaGlideEnd);
        return;
    }
    if ((p->identityBits.animPattern == 0) && (p->bodyDraw->s.frameFlags & 0x4000)) {
        p->identityBits.animPattern = 1;
        p->identityBits.forceAnimRestart = 1;
    }
    Player_ApplyAirSteering(p);
    p->qSpeedAirX = (p->qSpeedAirX * 15) >> 4;
    if (p->qSpeedAirY < Q(0.5)) {
        p->qSpeedAirY += Q(16. / 256.);
    }
    if (!Player_EnforceStageBounds(p)) {
        Player_MoveByVelocity(p);
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);
    }
}

void PlayerState_TrickUpCreamTails(PlayerActor *p)
{
    s32 jumpSpeed;
    u16 unusedValue;

    if (p->moveState & MOVE_FLAG_UNDERWATER) {
        jumpSpeed = 0x2A0;
    } else {
        jumpSpeed = 0x4E0;
    }
    if ((p->identityBits.animPattern == 0) && (p->bodyDraw->s.frameFlags & 0x4000)) {
        p->identityBits.animPattern = 1;
        p->qSpeedAirY = ((-jumpSpeed * 5) >> 2);
    }

    if ((p->identityBits.animPattern == 1) && (p->qSpeedAirY >= 0)) {
        p->identityBits.animPattern = 2;
        PlayerState_AssignHandler(p, PlayerState_Airborne);
        return;
    }

    if (p->identityBits.animPattern != 0) {
        Player_ApplyAirSteering(p);
        if (!Player_EnforceStageBounds(p)) {
            Player_ApplyGravity(p);
            Player_MoveByVelocity(p);
            Player_LevelAirRotation(p);
            Player_AirCollideTerrain(p);
            Player_LandOnObjectIfStanding(p);
        }
    }
}

void PlayerCream_StateFlying(PlayerActor *p)
{
    if (p->moveScratch.scratchHalves[0] != 0) {
        p->moveScratch.scratchHalves[0]--;

        if (p->heldKeys & gStageData.padLayout.attack) {
            p->identityBits.animState = PAS_CREAM_FLY_CANCEL;
            PlayerState_AssignHandler(p, Player_EnterFall);
            PlayerSfx_Stop(p, SFX_CREAM_FLYING);
            return;
        }
    }
    if ((u8)p->identityBits.airActionPhase != 1) {
        if (p->qSpeedAirY >= -Q(0.75)) {
            p->qSpeedAirY = p->qSpeedAirY - 24;

            if ((u8)++p->identityBits.airActionPhase == 0x20)
                p->identityBits.airActionPhase = 1U;
        } else {
            p->identityBits.airActionPhase = 1U;
        }

    } else {
        if ((p->newKeys & gStageData.padLayout.keyJump) && ((s32)p->qSpeedAirY >= -0xC0) && (p->moveScratch.scratchHalves[0] != 0)) {
            p->identityBits.airActionPhase = 2U;
        }
        p->qSpeedAirY = (u16)p->qSpeedAirY + 8;
    }
    PlayerCream_UpdateFlyingAnim(p);

    if (ABS(p->qSpeedAirX) > Q(8)) {
        if (p->qSpeedAirX > 0) {
            p->qSpeedAirX -= (p->qAcceleration * 2);
        } else {
            p->qSpeedAirX += (p->qAcceleration * 2);
        }
    }
    Player_ApplyFlightPhysics(p);
    if (!Player_EnforceStageBounds(p) && !(p->moveState & MOVE_FLAG_IN_AIR)) {
        PlayerSfx_Stop(p, SFX_CREAM_FLYING);
        PlayerState_AssignHandler(p, Player_EnterIdle);
    }
}

void PlayerCream_UpdateFlyingAnim(PlayerActor *p)
{
    if (p->moveScratch.scratchHalves[0] == 0) {
        p->identityBits.animState = PAS_CREAM_FLY_TIRED;
        PlayerSfx_Stop(p, SFX_CREAM_FLYING);
        Cheese_RequestAction(5, p);
        return;
    }

    if (((DPAD_LEFT & p->heldKeys) && !(p->moveState & MOVE_FLAG_FACING_LEFT)) || ((DPAD_RIGHT & p->heldKeys) && (p->moveState & MOVE_FLAG_FACING_LEFT))) {
        p->identityBits.animState = PAS_CREAM_FLY_TURN;
    } else if ((p->identityBits.animState != PAS_CREAM_FLY_TURN) || (p->bodyDraw->s.frameFlags & 0x4000)) {
        p->identityBits.animState = PAS_CREAM_FLY;
    }
    PlayerSfx_StartOrKeep(p, SFX_CREAM_FLYING);
}

void PlayerCream_StateWaterFloat(PlayerActor *p)
{
    s16 floatAction;
    s16 action;

    if ((Player_TryJump(p) << 0x10) != 0) {
        p->qLookShiftY = 0;
        return;
    }
    floatAction = Player_UpdateSurfaceFloat(p);
    p->qWorldX += p->qSpeedAirX;
    p->qWorldY += p->qSpeedAirY;
    action = floatAction;
    switch (action) {
        case 0:
            p->identityBits.animState = PAS_CREAM_WATER_FLOAT;
            goto def;
            break;
        case 1:
            p->identityBits.animState = PAS_CREAM_WATER_FLOAT_MOVE;
            goto def;
            break;
        case 2:
            PlayerCream_StartWaterFloatLookUp(p);
            break;
        case 3:
            p->identityBits.animState = PAS_CREAM_WATER_FLOAT_TURN;
            goto def;
            break;
        case 4:
            p->moveState |= MOVE_FLAG_IN_AIR;
            p->moveState &= ((u32)~MOVE_FLAG_SPECIAL_LOCOMOTION);
            p->qSpeedGround = 0;
            p->qSpeedAirX = 0;
            p->qSpeedAirY = 0;
            p->identityBits.animState = PAS_FALL;
            Player_EnterFall(p);
            break;
        default:
        def:
            if (!Player_EnforceStageBounds(p)) {
                Player_LandOnObjectIfStanding(p);
            }
            break;
    }
}

void PlayerCream_StateWaterFloatLookUp(PlayerActor *p)
{

    if (Player_TryJump(p)) {
        p->qLookShiftY = 0;
        return;
    } else {
        s16 res = Player_UpdateSurfaceFloat(p);
        p->qWorldX += p->qSpeedAirX;
        p->qWorldY += p->qSpeedAirY;
        if (res != 2) {
            PlayerState_AssignHandler(p, PlayerCream_StateWaterFloat);
            PlayerCream_StateWaterFloat(p);
            p->qLookShiftY = 0;
        } else {
            if (p->idleLookTimer > 0) {
                p->idleLookTimer--;
            } else {
                if (p->qLookShiftY > -1104) {
                    p->qLookShiftY -= Q(32. / 256.);
                }
            }

            if ((p->identityBits.animPattern == 0) && (p->bodyDraw->s.frameFlags & 0x4000)) {
                p->identityBits.animPattern++;
            }
            if ((Player_EnforceStageBounds(p) << 0x10) == 0) {
                Player_LandOnObjectIfStanding(p);
            }
        }
    }
}

void PlayerCream_StartUmbrellaGlide(PlayerActor *p)
{
    PlayerDrawBlock *spriteInfo;

    Player_ClearTransientState(p);
    spriteInfo = p->bodyDraw;
    spriteInfo->s.frameFlags &= ~0x4000;
    PlayerTag_AbortCharge(p);
    Player_ResizeToStandingHitbox(p);
    p->qSpeedAirY = -0x1D4;
    p->identityBits.animState = PAS_CREAM_SLOW_FALL;
    p->identityBits.airActionPhase = 1;
    PlayerBoost_Cancel(p);
    p->moveState |= (MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_IN_AIR);
    PlayerState_AssignHandler(p, PlayerCream_StateUmbrellaGlide);
    PlayerCream_StateUmbrellaGlide(p);
}

void PlayerCream_StartCheeseAttack(PlayerActor *p)
{
    if (p->cheeseLendTimer == 0) {
        Cheese_RequestAction(9, p);
    }
    PlayerCream_EnterGroundCheeseAttack(p, 0);
}

void PlayerState_CheeseCommandGround(PlayerActor *p)
{
    Player_ApplyGroundFriction(p);
    Player_ApplySlopeGravity(p);
    if (!Player_EnforceStageBounds(p)) {
        Player_GroundSpeedToVelocity(p);
        Player_MoveByVelocity(p);
        Player_CollideGroundWalls(p);
        Player_KeepGroundedOrFall(p);
        Player_SlipOnSteepSlope(p);
        if (p->bodyDraw->s.frameFlags & 0x4000) {
            PlayerState_AssignHandler(p, Player_EnterIdle);
        }
        if (p->moveState & MOVE_FLAG_IN_AIR) {
            PlayerState_AssignHandler(p, Player_EnterSpinFall);
        }
    }
}

void PlayerCream_StartCheeseAttackWithSonic(PlayerActor *p)
{
    if (p->cheeseLendTimer == 0) {
        Cheese_RequestAction(0xA, p);
    }
    PlayerCream_EnterGroundCheeseAttack(p, 1);
}

void PlayerCream_StartCheeseAttackWithKnuckles(PlayerActor *p)
{
    if (p->cheeseLendTimer == 0) {
        Cheese_RequestAction(9, p);
    }
    PlayerCream_EnterGroundCheeseAttack(p, 2);
}

void PlayerCream_StartAirCheeseAttackVariant0(PlayerActor *p)
{
    if (p->cheeseLendTimer == 0) {
        Cheese_RequestAction(9, p);
    }
    PlayerCream_EnterAirCheeseAttack(p, 0);
}

void PlayerCream_StartAirCheeseAttackVariant1(PlayerActor *p)
{
    if (p->cheeseLendTimer == 0) {
        Cheese_RequestAction(0xA, p);
    }
    PlayerCream_EnterAirCheeseAttack(p, 1);
}

void PlayerCream_StartAirCheeseAttackVariant2(PlayerActor *p)
{
    if (p->cheeseLendTimer == 0) {
        Cheese_RequestAction(9, p);
    }
    PlayerCream_EnterAirCheeseAttack(p, 2);
}

void PlayerCream_StartFlying(PlayerActor *p)
{
    Player_ClearTransientState(p);
    if (MOVE_FLAG_SPINNING & p->moveState) {
        p->moveState = p->moveState & ~MOVE_FLAG_SPINNING;
        Player_ResizeToStandingHitbox(p);
    }
    p->moveScratch.scratchHalves[0] = 0xF0;
    p->identityBits.airActionPhase = 1;
    PlayerTag_AbortCharge(p);
    PlayerBoost_Cancel(p);
    p->moveState |= (MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_IN_AIR);
    PlayerState_AssignHandler(p, PlayerCream_StateFlying);
    PlayerCream_StateFlying(p);
}

void PlayerCream_StateUmbrellaGlideEnd(PlayerActor *p)
{
    Player_ApplyAirSteering(p);
    if (!Player_EnforceStageBounds(p)) {
        Player_ApplyGravity(p);
        Player_MoveByVelocity(p);
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);
        if (p->bodyDraw->s.frameFlags & 0x4000) {
            p->identityBits.animState = PAS_CREAM_FLY_CANCEL;
            PlayerState_AssignHandler(p, Player_EnterFall);
        }
    }
}

void PlayerCream_EnterGroundCheeseAttack(PlayerActor *p, u16 variant)
{
    PlayerDrawBlock *bodySprite;
    s16 unusedSpeed;

    Player_ClearTransientState(p);
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;
    Player_ResizeToStandingHitbox(p);

    if (variant == 1) {
        if (p->qSpeedGround == 0) {
            p->identityBits.animState = PAS_CREAM_CHEESE_ATTACK_WITH_SONIC;
        } else {
            p->identityBits.animState = PAS_CREAM_CHEESE_ATTACK_WITH_SONIC_MOVING;
        }
    } else if (p->qSpeedGround == 0) {
        p->identityBits.animState = PAS_CREAM_CHEESE_ATTACK;
    } else {
        p->identityBits.animState = PAS_CREAM_CHEESE_ATTACK_MOVING;
    }

    PlayerState_AssignHandler(p, PlayerState_CheeseCommandGround);
    PlayerState_CheeseCommandGround(p);
}

void PlayerCream_EnterAirCheeseAttack(PlayerActor *p, u16 variant)
{
    Player_ClearTransientState(p);
    p->bodyDraw->s.frameFlags &= ~0x4000;
    Player_ResizeToStandingHitbox(p);
    p->moveState |= MOVE_FLAG_IN_AIR;

    if (variant == 1) {
        p->identityBits.animState = PAS_CREAM_CHEESE_ATTACK_AIR_WITH_SONIC;
    } else {
        p->identityBits.animState = PAS_CREAM_CHEESE_ATTACK_AIR;
    }

    PlayerState_AssignHandler(p, Player_EnterFall);
    Player_EnterFall(p);
}

void PlayerCream_StateGroundPoundWindup(PlayerActor *p)
{
    u16 unusedValue;

    if ((Player_EnforceStageBounds(p) << 0x10) == 0) {
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);
        if ((p->identityBits.animPattern == 0) && (p->bodyDraw->s.frameFlags & 0x4000)) {
            p->identityBits.animPattern++;
            p->qSpeedAirX = Q(0);
            p->qSpeedAirY = Q(1);
            PlayerState_AssignHandler(p, PlayerCream_StateGroundPoundFall);
        }
    }
}

void PlayerCream_StateGroundPoundFall(PlayerActor *p)
{
    if ((Player_EnforceStageBounds(p) << 0x10) == 0) {
        Player_ApplyGravity(p);
        Player_MoveByVelocity(p);
        Player_LevelAirRotation(p);
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);
        if (p->qSpeedAirY < -Q(0.5)) {
            p->qSpeedAirY -= Q(8. / 256.);
        }
        if (!(p->moveState & MOVE_FLAG_IN_AIR)) {
            PlayerState_AssignHandler(p, Player_EnterIdle);
        }
    }
}

void PlayerCream_StartWaterFloatLookUp(PlayerActor *p)
{
    p->identityBits.animState = PAS_CREAM_WATER_FLOAT_LOOK_UP;
    p->qSpeedGround = 0;
    p->qLookShiftY = 0;
    p->idleLookTimer = 0x28;
    PlayerState_AssignHandler(p, PlayerCream_StateWaterFloatLookUp);
    PlayerCream_StateWaterFloatLookUp(p);
}

void PlayerTails_StartGlide(PlayerActor *p)
{
    s16 unusedSpeed;
    u32 unusedMoveState;

    Player_ClearTransientState(p);

    if (MOVE_FLAG_SPINNING & p->moveState) {
        p->moveState = p->moveState & ~MOVE_FLAG_SPINNING;
        Player_SetStandingHitbox(p);
    }
    p->moveScratch2.scratchHalves[0] = 120;
    p->identityBits.airActionPhase = 1;
    PlayerBoost_Cancel(p);

    if (p->moveState & MOVE_FLAG_FACING_LEFT) {
        p->qSpeedAirX = -Q(1);
    } else {
        p->qSpeedAirX = +Q(1);
    }
    p->qSpeedAirY = -Q(0.5);

    p->moveState |= (MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_IN_AIR);
    PlayerState_AssignHandler(p, PlayerTails_StateGlide);
    PlayerTails_StateGlide(p);
}

void PlayerTails_StartDashSwim(PlayerActor *p)
{
    s16 unusedSpeedA;
    s16 unusedSpeedB;
    u32 curMoveState;
    u32 unusedMoveState;
    u8 *unusedPtr;

    Player_ClearTransientState(p);
    curMoveState = p->moveState;
    if (MOVE_FLAG_SPINNING & curMoveState) {
        p->moveState = curMoveState & ~MOVE_FLAG_SPINNING;
        Player_SetStandingHitbox(p);
    }
    p->qSpeedAirY += Q(1.5);
    if (p->qSpeedAirY < 0) {
        p->qSpeedAirY = 0;
    }
    p->qSpeedGround = Q(1);
    if (p->moveState & MOVE_FLAG_UNDERWATER) {
        p->qSpeedGround = Q(0.5);
    }
    if (p->moveState & MOVE_FLAG_FACING_LEFT) {
        p->qSpeedAirX = p->qSpeedGround = -p->qSpeedGround;
        p->moveScratch.scratchBytes[0] = 0x80;
    } else {
        p->qSpeedAirX = p->qSpeedGround;
        p->moveScratch.scratchBytes[0] = 0;
    }
    p->moveScratch2.scratchHalves[0] = 0xF0;
    p->identityBits.airActionPhase = 1;
    p->identityBits.animState = PAS_TAILS_SWIM_DASH;
    PlayerBoost_Cancel(p);
    p->rotation = 0;
    p->moveScratch.scratchBytes[2] = 0;
    p->moveScratch.scratchBytes[3] = 0;
    PlayerBoost_Cancel(p);
    p->moveScratch.scratchBytes[2] |= 4;
    p->moveState = (p->moveState | (MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_IN_AIR)) & ~MOVE_FLAG_NO_AIR_CONTROL;
    PlayerState_AssignHandler(p, PlayerTails_StateDashSwim);
    PlayerTails_StateDashSwim(p);
}

void PlayerTails_StateTailAttack(PlayerActor *p)
{
    bool32 speedIsNegative;
    s16 qSpeed;

    if (p->bodyDraw->s.frameFlags & 0x4000) {
        PlayerState_AssignHandler(p, Player_EnterIdle);
    }

    speedIsNegative = (p->qSpeedGround < 0) ? 1 : 0;
    qSpeed = ABS(p->qSpeedGround);
    qSpeed -= Q(32. / 256.);
    if (qSpeed < 0) {
        p->qSpeedGround = Q(0);
    } else {
        if (speedIsNegative) {
            p->qSpeedGround = -qSpeed;
        } else {
            p->qSpeedGround = +qSpeed;
        }
    }
    Player_ApplySlopeGravity(p);
    if (!Player_EnforceStageBounds(p)) {
        Player_GroundSpeedToVelocity(p);
        Player_MoveByVelocity(p);
        Player_CollideGroundWalls(p);
        Player_KeepGroundedOrFall(p);
        Player_SlipOnSteepSlope(p);

        if (p->moveState & MOVE_FLAG_IN_AIR) {
            PlayerState_AssignHandler(p, Player_EnterSpinFall);
        }
    }
}

void PlayerTails_StateTailSpin(PlayerActor *p)
{
    s16 qSpeed;
    bool32 speedIsNegative;

    p->moveScratch2.scratchHalves[1] -= 1;
    p->moveScratch2.scratchHalves[0]++;
    if (p->moveScratch2.scratchHalves[1] == 0) {
        p->identityBits.animPattern = 2;
        p->identityBits.forceAnimRestart = 1;
        PlayerState_AssignHandler(p, PlayerTails_StateTailSpinEnd);
        p->moveScratch2.scratchHalves[0] = 0;
        PlayerSfx_Stop(p, SFX_TAIL_SPIN_LOOP);
        return;
    }
    if (p->moveScratch2.scratchHalves[0] > 0xB3) {
        p->identityBits.animPattern = 1;
        p->identityBits.forceAnimRestart = 1;
        PlayerSfx_Stop(p, SFX_TAIL_SPIN_LOOP);
        PlayerState_AssignHandler(p, PlayerTails_StateTailSpinRecovery);
        p->moveScratch2.scratchHalves[1] = 120;
        return;
    }
    if (p->newKeys & gStageData.padLayout.attack) {
        p->moveScratch2.scratchHalves[1] = 0x1E;
    }

    speedIsNegative = (p->qSpeedGround < 0) ? 1 : 0;
    qSpeed = ABS(p->qSpeedGround);

    if (qSpeed < Q(4)) {
        qSpeed -= Q(16. / 256.);
    } else {
        qSpeed -= Q(64. / 256.);
    }

    if (qSpeed < Q(0)) {
        p->qSpeedGround = Q(0);
    } else {
        if (speedIsNegative) {
            p->qSpeedGround = -qSpeed;
        } else {
            p->qSpeedGround = +qSpeed;
        }
    }

    if (DPAD_SIDEWAYS & p->heldKeys) {
        if (DPAD_LEFT & p->heldKeys) {
            p->qSpeedGround -= Q(16. / 256.);
        } else {
            p->qSpeedGround += Q(16. / 256.);
        }
    }
    Player_ApplySlopeGravity(p);
    if (!Player_EnforceStageBounds(p)) {
        Player_GroundSpeedToVelocity(p);
        Player_MoveByVelocity(p);
        Player_CollideGroundWalls(p);
        Player_KeepGroundedOrFall(p);
        Player_SlipOnSteepSlope(p);
    }
}

void PlayerTails_StateTailSpinEnd(PlayerActor *p)
{
    s16 qSpeed;
    bool32 speedIsNegative;

    if (p->bodyDraw->s.frameFlags & 0x4000) {
        PlayerState_AssignHandler(p, Player_EnterIdle);
    }

    speedIsNegative = (p->qSpeedGround < 0) ? 1 : 0;
    qSpeed = ABS(p->qSpeedGround);

    if (qSpeed < Q(4)) {
        qSpeed -= Q(32. / 256.);
    } else {
        qSpeed -= Q(128. / 256.);
    }

    if (qSpeed < Q(0)) {
        p->qSpeedGround = Q(0);
    } else {
        if (speedIsNegative) {
            p->qSpeedGround = -qSpeed;
        } else {
            p->qSpeedGround = +qSpeed;
        }
    }
    if (!Player_EnforceStageBounds(p)) {
        Player_GroundSpeedToVelocity(p);
        Player_MoveByVelocity(p);
        Player_CollideGroundWalls(p);
        Player_KeepGroundedOrFall(p);
        Player_SlipOnSteepSlope(p);
    }
}

void PlayerTails_StateTailSpinRecovery(PlayerActor *p)
{
    s16 qSpeed;
    bool32 speedIsNegative;

    if (--p->moveScratch2.scratchHalves[1] == 0) {
        p->identityBits.animPattern = 3;
        p->identityBits.forceAnimRestart = 1;
        PlayerState_AssignHandler(p, PlayerTails_StateTailSpinEnd);
        return;
    }

    speedIsNegative = (p->qSpeedGround < 0) ? 1 : 0;
    qSpeed = ABS(p->qSpeedGround);

    if (qSpeed < Q(4)) {
        qSpeed -= Q(32. / 256.);
    } else {
        qSpeed -= Q(128. / 256.);
    }

    if (qSpeed < Q(0)) {
        p->qSpeedGround = Q(0);
    } else {
        if (speedIsNegative) {
            p->qSpeedGround = -qSpeed;
        } else {
            p->qSpeedGround = +qSpeed;
        }
    }
    if (!Player_EnforceStageBounds(p)) {
        Player_GroundSpeedToVelocity(p);
        Player_MoveByVelocity(p);
        Player_CollideGroundWalls(p);
        Player_KeepGroundedOrFall(p);
        Player_SlipOnSteepSlope(p);
    }
}

void PlayerTails_StateAirTailAttack(PlayerActor *p)
{
    Player_ApplyAirSteering(p);

    if (!Player_EnforceStageBounds(p)) {
        Player_ApplyGravity(p);
        Player_MoveByVelocity(p);
        Player_CollideGroundWalls(p);
        Player_LevelAirRotation(p);
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);
        if (0x4000 & p->bodyDraw->s.frameFlags) {
            p->bodyDraw->s.frameFlags &= ~0x4000;
            p->identityBits.animState = PAS_SPIN_JUMP_FAST;
            p->identityBits.animIndex = kPlayerCharAnimBases[p->identityBits.character] + 0x13;
            p->identityBits.animPattern = 1;
            Player_ResizeToCurledHitbox(p);
            PlayerState_AssignHandler(p, PlayerState_AirborneNoTagCharge);
        }
    }
}

void PlayerTails_StateFlying(PlayerActor *p)
{
    PlayerActor *partner;
    s32 dropPartner;
    u16 partnerAnim;
    u32 curMoveState;
    u32 unusedMoveState;
    u8 unusedByteA;
    u8 unusedByteB;

    dropPartner = 0;
    if (p->moveScratch2.scratchHalves[0] != 0) {
        p->moveScratch2.scratchHalves[0]--;
    }
    if ((u8)p->identityBits.airActionPhase != 1) {
        if ((p->qSpeedAirY < -Q(0.75)) || (p->qSpeedAirY -= 0x18, (u8)++p->identityBits.airActionPhase == 0x20)) {
            p->identityBits.airActionPhase = 1U;
        }
    } else {
        if ((p->newKeys & gStageData.padLayout.keyJump) && (p->qSpeedAirY >= -Q(0.75)) && (p->moveScratch2.scratchHalves[0] != 0)) {
            p->identityBits.airActionPhase = 2U;
        }
        p->qSpeedAirY += 8;
    }
    if ((!Player_EnforceStageBounds(p)) && (PlayerTails_UpdateFlyingAnim(p), Player_ApplyFlightPhysics(p), curMoveState = p->moveState, ((MOVE_FLAG_DEAD & curMoveState) == 0))) {
        if (!(MOVE_FLAG_IN_AIR & curMoveState)) {
            PlayerState_AssignHandler(p, Player_EnterIdle);
            PlayerSfx_Stop(p, SFX_TAILS_FLYING);
            return;
        }
        if (curMoveState & MOVE_FLAG_TAG_PAIRED) {
            partner = PLAYER_FROM_SLOT_B(PLAYER_SLOT_B);
            if ((PLAY_MODE_IS_SOLO(ACTIVE_PLAY_MODE)) || ((p->identityBits.inputSource) == 2)
                || ((partner->identityBits.inputSource) == 2)) {
                if ((partner->identityBits.animState != PAS_HANG_FROM_PARTNER) && (partner->identityBits.animState != PAS_HANG_FROM_PARTNER_TURN)) {
                    dropPartner = 1;
                }
            } else {
                partnerAnim = partner->identityBits.animIndex;
                if ((partner->identityBits.animIndex != (kPlayerCharAnimBases[partner->identityBits.character] + 0x5C))
                    && (partner->identityBits.animIndex != (kPlayerCharAnimBases[partner->identityBits.character] + 0x5D))) {
                    dropPartner = 1;
                }
            }
        block_24:
            if (dropPartner != 0) {
            block_25:
#ifndef NON_MATCHING
                // TODO: Make the jump without this assembly hack
                asm("" ::"r"(dropPartner));
#endif
                p->moveState &= ((u32)~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_SPECIAL_LOCOMOTION));
                Player_SetStandingHitbox(p);
                p->identityBits.animState = PAS_FALL;
                Player_EnterFall(p);
            }
        } else {
            PlayerTails_SwitchToSwimInWater(p);
        }
    }
}

void PlayerTails_UpdateFlyingAnim(PlayerActor *p)
{
    s16 unusedSpeed;
    u16 unusedValue;

    if (p->moveScratch2.scratchHalves[0] == 0) {
        p->identityBits.animState = PAS_TAILS_FLY_TIRED;
        PlayerSfx_Stop(p, SFX_TAILS_FLYING);
        return;
    }

    if (((DPAD_LEFT & p->heldKeys) && !(p->moveState & MOVE_FLAG_FACING_LEFT)) || ((DPAD_RIGHT & p->heldKeys) && (p->moveState & MOVE_FLAG_FACING_LEFT))) {
        p->identityBits.animState = PAS_TAILS_FLY_TURN;
    } else if ((p->identityBits.animState != PAS_TAILS_FLY_TURN) || (p->bodyDraw->s.frameFlags & 0x4000)) {
        p->identityBits.animState = PAS_TAILS_FLY;
    }
    PlayerSfx_StartOrKeep(p, SFX_TAILS_FLYING);
}

void PlayerTails_StateVerticalFlight(PlayerActor *p)
{
    u8 unusedByte;

    if ((s16)p->moveScratch2.scratchHalves[0] != 0) {
        p->moveScratch2.scratchHalves[0] = (u16)(p->moveScratch2.scratchHalves[0] - 1);
    }
    if (p->identityBits.airActionPhase != 1) {
        if ((p->qSpeedAirY < -Q(1.5)) || (p->qSpeedAirY -= 0x30, ++p->identityBits.airActionPhase == 0x20)) {
            p->identityBits.airActionPhase = 1U;
        }
    } else {
        if ((p->newKeys & gStageData.padLayout.keyJump) && (p->qSpeedAirY >= -Q(1.5)) && (p->moveScratch2.scratchHalves[0] != 0)) {
            p->identityBits.airActionPhase = 2U;
        }
        p->qSpeedAirY += 8;
    }
    if ((Player_EnforceStageBounds(p) << 0x10) == 0) {
        PlayerTails_UpdateVerticalFlightAnim(p);
        PlayerTails_ApplyDampedAirControl(p);
        if (!(p->moveState & MOVE_FLAG_IN_AIR)) {
            PlayerState_AssignHandler(p, Player_EnterIdle);
            PlayerSfx_Stop(p, SFX_TAILS_FLYING);
            return;
        }
        PlayerTails_SwitchToSwimInWater(p);
    }
}

void PlayerTails_UpdateVerticalFlightAnim(PlayerActor *p)
{
    if (p->moveScratch2.scratchHalves[0] == 0) {
        p->identityBits.animState = PAS_TAILS_FLY_TIRED;
        p->qSpeedAirY += Q(16. / 256.);
        PlayerSfx_Stop(p, SFX_TAILS_FLYING);
        return;
    }

    if (((DPAD_LEFT & p->heldKeys) && !(p->moveState & MOVE_FLAG_FACING_LEFT)) || ((DPAD_RIGHT & p->heldKeys) && (p->moveState & MOVE_FLAG_FACING_LEFT))) {
        p->identityBits.animState = PAS_TAILS_POWER_FLY_TURN;
    } else if ((p->identityBits.animState != PAS_TAILS_FLY_TURN) || (p->bodyDraw->s.frameFlags & 0x4000)) {
        p->identityBits.animState = PAS_TAILS_POWER_FLY;
    }
    PlayerSfx_StartOrKeep(p, SFX_TAILS_FLYING);
}

void PlayerTails_StateGlide(PlayerActor *p)
{
    s16 unusedSpeed;
    u32 unusedFlags;
    void (*unusedCallback)(PlayerActor *);

    if (!(p->heldKeys & gStageData.padLayout.keyJump)) {
        p->identityBits.animState = PAS_TAILS_GLIDE_END;
        PlayerState_AssignHandler(p, PlayerTails_StateGlideFall);
        PlayerSfx_Stop(p, SFX_TAILS_FLYING);
        return;
    } else {
        p->qSpeedAirY += 8;
        PlayerTails_UpdateGlideAnim(p);
        Player_ApplyAirSteering(p);

        if (p->qSpeedAirX < 0) {
            p->moveState |= MOVE_FLAG_FACING_LEFT;
        } else if (p->qSpeedAirX > 0) {
            p->moveState &= ~MOVE_FLAG_FACING_LEFT;
        }
        if ((Player_EnforceStageBounds(p) << 0x10) == 0) {
            Player_MoveByVelocity(p);
            Player_LevelAirRotation(p);
            Player_AirCollideTerrain(p);
            Player_LandOnObjectIfStanding(p);
            if (!(p->moveState & MOVE_FLAG_IN_AIR)) {
                PlayerState_AssignHandler(p, Player_EnterIdle);
                PlayerSfx_Stop(p, SFX_TAILS_FLYING);
                return;
            }
            PlayerTails_SwitchToSwimInWater(p);
        }
    }
}

void PlayerTails_UpdateGlideAnim(PlayerActor *p)
{
    if (p->moveScratch2.scratchHalves[0] == 0) {
        p->identityBits.animState = PAS_TAILS_FLY_TIRED;
        PlayerSfx_Stop(p, SFX_TAILS_FLYING);
        return;
    }

    if (((DPAD_LEFT & p->heldKeys) && !(p->moveState & MOVE_FLAG_FACING_LEFT)) || ((DPAD_RIGHT & p->heldKeys) && (p->moveState & MOVE_FLAG_FACING_LEFT))
        || (p->identityBits.animState != PAS_TAILS_GLIDE)) {
        p->identityBits.animState = PAS_TAILS_GLIDE;
    } else if (p->bodyDraw->s.frameFlags & 0x4000) {
        p->identityBits.animState = PAS_TAILS_GLIDE;
    }
    PlayerSfx_StartOrKeep(p, SFX_TAILS_FLYING);
}

void PlayerTails_StateAttackFlight(PlayerActor *p)
{
    u32 curMoveState;
    u8 unusedByte;
    u8 *unusedPtr;
    void (*nextCallback)(PlayerActor *);

    if (p->moveScratch2.scratchHalves[0] != 0) {
        p->moveScratch2.scratchHalves[0]--;
    }
    if (p->identityBits.airActionPhase != 1) {
        if (((s32)p->qSpeedAirY < -Q(1.5)) || (p->qSpeedAirY -= 0x30, ++p->identityBits.airActionPhase == 0x20)) {
            p->identityBits.airActionPhase = 1U;
        }
    } else {
        if ((p->newKeys & gStageData.padLayout.keyJump) && ((s32)p->qSpeedAirY >= -Q(1.5)) && (p->moveScratch2.scratchHalves[0] != 0)) {
            p->identityBits.airActionPhase = 2U;
        }
        p->qSpeedAirY = (u16)p->qSpeedAirY + 8;
    }
    if ((p->identityBits.animState != PAS_TAILS_FLY_TIRED) && (p->moveScratch2.scratchHalves[0] <= 0xEE) && (p->newKeys & gStageData.padLayout.attack)) {
        p->identityBits.animPattern = 1;
        p->identityBits.forceAnimRestart = 1;
        nextCallback = PlayerTails_StateFlightTailAttack;
        goto block_19;
    }
    if (((Player_EnforceStageBounds(p) << 0x10) == 0) && (PlayerTails_UpdateAttackFlightAnim(p), Player_ApplyFlightPhysics(p), curMoveState = p->moveState, ((MOVE_FLAG_DEAD & curMoveState) == 0))) {
        if (!(curMoveState & MOVE_FLAG_IN_AIR)) {
            PlayerSfx_Stop(p, SFX_TAILS_FLYING);
            nextCallback = Player_EnterIdle;
        block_19:
            PlayerState_AssignHandler(p, nextCallback);
            return;
        }
        PlayerTails_SwitchToSwimInWater(p);
    }
}

void PlayerTails_StateFlightTailAttack(PlayerActor *p)
{
    u32 unusedMoveState;
    u8 unusedByte;
    u8 *unusedPtr;

    if (p->moveScratch2.scratchHalves[0] != 0) {
        p->moveScratch2.scratchHalves[0]--;
    }
    if (p->identityBits.airActionPhase != 1) {
        if (((s32)p->qSpeedAirY < -Q(1.5)) || (p->qSpeedAirY = (u16)p->qSpeedAirY - 0x30, ++p->identityBits.airActionPhase == 0x20)) {
            p->identityBits.airActionPhase = 1U;
        }
    } else {
        p->qSpeedAirY += 8;
    }
    if (p->bodyDraw->s.frameFlags & 0x4000) {
        p->identityBits.animPattern = 0;
        PlayerState_AssignHandler(p, PlayerTails_StateAttackFlight);
        return;
    }
    if ((Player_EnforceStageBounds(p) << 0x10) == 0) {
        Player_ApplyFlightPhysics(p);

        if (!(MOVE_FLAG_DEAD & p->moveState)) {
            if (!(p->moveState & MOVE_FLAG_IN_AIR)) {
                PlayerSfx_Stop(p, SFX_TAILS_FLYING);
                PlayerState_AssignHandler(p, Player_EnterIdle);
            }
        }
    }
}

void PlayerTails_StateSwimming(PlayerActor *p)
{
    u32 curMoveState;
    u8 unusedByte;

    if ((s16)p->moveScratch2.scratchHalves[0] != 0) {
        p->moveScratch2.scratchHalves[0] = (u16)(p->moveScratch2.scratchHalves[0] - 1);
    }
    if (p->identityBits.airActionPhase != 1) {
        if ((p->qSpeedAirY < -Q(0.75)) || (p->qSpeedAirY -= 0x18, ++p->identityBits.airActionPhase == 0x20)) {
            p->identityBits.airActionPhase = 1U;
        }
    } else {
        if ((p->newKeys & gStageData.padLayout.keyJump) && ((s32)(s16)p->qSpeedAirY >= -0xC0) && ((s16)p->moveScratch2.scratchHalves[0] != 0)) {
            p->identityBits.airActionPhase = 2U;
        }
        p->qSpeedAirY += 8;
    }
    if (((Player_EnforceStageBounds(p) << 0x10) == 0) && (PlayerTails_UpdateSwimmingAnim(p), Player_ApplyFlightPhysics(p), curMoveState = p->moveState, ((MOVE_FLAG_DEAD & curMoveState) == 0))) {
        if (!(curMoveState & MOVE_FLAG_IN_AIR)) {
            PlayerState_AssignHandler(p, Player_EnterIdle);
            return;
        }
        PlayerSfx_StartOrKeep(p, SFX_TAILS_SWIM_LOOP);
        PlayerTails_SwitchToFlightOutOfWater(p);
    }
}

void PlayerTails_UpdateSwimmingAnim(PlayerActor *p)
{
    if (p->moveScratch2.scratchHalves[0] == 0) {
        p->identityBits.animState = PAS_TAILS_SWIM_TIRED;
        PlayerSfx_Stop(p, SFX_TAILS_SWIM_LOOP);
        return;
    }

    if (((DPAD_LEFT & p->heldKeys) && !(p->moveState & MOVE_FLAG_FACING_LEFT)) || ((DPAD_RIGHT & p->heldKeys) && (p->moveState & MOVE_FLAG_FACING_LEFT))) {
        p->identityBits.animState = PAS_TAILS_SWIM_TURN;
        return;
    }
    if (p->identityBits.animState != PAS_TAILS_FLY_TURN) {
        p->identityBits.animState = PAS_TAILS_SWIM;
        return;
    }
    if (p->bodyDraw->s.frameFlags & 0x4000) {
        p->identityBits.animState = PAS_TAILS_SWIM;
        PlayerSfx_StartOrKeep(p, SFX_TAILS_SWIM_LOOP);
    }
}

void PlayerTails_StateDashSwim(PlayerActor *p)
{
    u8 dashFramesLeft = p->moveScratch.scratchBytes[3];

    if (dashFramesLeft == 0) {
        PlayerTails_UpdateDashSwimControl(p);
    } else {
        if (--p->moveScratch.scratchBytes[3] == 0) {
            p->identityBits.animPattern = 0;
        }
    }
    if (p->moveScratch2.scratchHalves[0] != 0) {
        p->moveScratch2.scratchHalves[0]--;
    }
    if ((u8)p->identityBits.airActionPhase != 1) {
        if ((p->qSpeedAirY < -Q(1)) || (p->qSpeedAirY -= Q(32. / 256.), ++p->identityBits.airActionPhase == 0x20)) {
            p->identityBits.airActionPhase = 1U;
        }
    } else {
        if ((p->newKeys & gStageData.padLayout.keyJump) && (p->qSpeedAirY >= -Q(1)) && (p->moveScratch2.scratchHalves[0] != 0)) {
            p->identityBits.airActionPhase = 2U;
        }
        p->qSpeedAirY += Q(8. / 256.);
    }
    PlayerTails_UpdateDashSwimAnim(p);

    if (!Player_EnforceStageBounds(p)) {
        Player_MoveByVelocity(p);
        PlayerTails_UpdateDashSwimCollision(p);
        PlayerTails_SwitchToFlightOutOfWater(p);
    }
}

void PlayerTails_UpdateDashSwimControl(PlayerActor *p)
{
    if (p->identityBits.animState == PAS_TAILS_SWIM_DASH_TURN) {
        if (p->bodyDraw->s.frameFlags & 0x4000) {
            if (p->moveState & MOVE_FLAG_FACING_LEFT) {
                p->moveState = p->moveState & ~MOVE_FLAG_FACING_LEFT;
            } else {
                p->moveState = p->moveState | MOVE_FLAG_FACING_LEFT;
            }
            p->identityBits.animState = PAS_TAILS_SWIM_DASH;
        }
    } else {
        if (DPAD_LEFT & p->heldKeys) {
            if (!(p->moveState & MOVE_FLAG_FACING_LEFT)) {
                p->identityBits.animState = PAS_TAILS_SWIM_DASH_TURN;
            }
            p->qSpeedAirX -= 0x20;
        } else if (DPAD_RIGHT & p->heldKeys) {
            if (p->moveState & MOVE_FLAG_FACING_LEFT) {
                p->identityBits.animState = PAS_TAILS_SWIM_DASH_TURN;
            }
            p->qSpeedAirX += 0x20;
        }
    }
    if (ABS(p->qSpeedAirX) < 8) {
        p->qSpeedAirX = 0;
    } else if (ABS(p->qSpeedAirX) > Q(3)) {
        if (p->qSpeedAirX < 0) {
            p->qSpeedAirX = -Q(3);
        } else {
            p->qSpeedAirX = +Q(3);
        }
    } else {
        if (p->qSpeedAirX < 0) {
            p->qSpeedAirX += 8;
        } else {
            p->qSpeedAirX -= 8;
        }
    }
    if ((p->moveScratch2.scratchHalves[0] != 0) && (p->newKeys & gStageData.padLayout.attack)) {
        p->moveScratch.scratchBytes[3] = 0x3C;
        p->identityBits.animState = PAS_TAILS_SWIM_DASH;
        p->identityBits.animIndex = 0x18C;
        p->identityBits.animPattern = 1;
        PlayerSfx_Start(p, SFX_TAILS_SWIM_LOOP);
        if (p->moveState & MOVE_FLAG_FACING_LEFT) {
            p->qSpeedAirX = -Q(3);
        } else {
            p->qSpeedAirX = +Q(3);
        }
    }

    p->qSpeedAirY = (p->qSpeedAirY < Q(0.5)) ? (p->qSpeedAirY + 24) : (p->qSpeedAirY - 24);

    if (gCameraState.targetBiasY > 0) {
        gCameraState.targetBiasY -= 2;
    } else if (gCameraState.targetBiasY < 0) {
        gCameraState.targetBiasY += 4;
    }
}

void PlayerTails_UpdateDashSwimAnim(PlayerActor *p)
{
    u16 unusedValue;

    if (p->moveScratch2.scratchHalves[0] == 0) {
        p->identityBits.animState = PAS_TAILS_SWIM_TIRED;
        PlayerSfx_Stop(p, SFX_TAILS_SWIM_LOOP);

        if (DPAD_LEFT & p->heldKeys) {
            p->moveState |= MOVE_FLAG_FACING_LEFT;
        } else if (DPAD_RIGHT & p->heldKeys) {
            p->moveState &= ~MOVE_FLAG_FACING_LEFT;
        }
    } else {
        if (p->moveScratch.scratchBytes[3] != 0) {
            p->identityBits.animState = PAS_TAILS_SWIM_DASH;
            p->identityBits.animIndex = 0x18C;
            p->identityBits.animPattern = 1;
            if ((s32)p->qSpeedAirX < 0) {
                p->moveState |= MOVE_FLAG_FACING_LEFT;
                return;
            } else {
                p->moveState &= ~MOVE_FLAG_FACING_LEFT;
            }
        } else {
            PlayerSfx_StartOrKeep(p, 0x21A);
        }
    }
}

void PlayerTails_StartTailAttack(PlayerActor *p)
{
    PlayerDrawBlock *unusedSprite;

    Player_ClearTransientState(p);
    p->bodyDraw->s.frameFlags &= ~0x4000;
    Player_ResizeToStandingHitbox(p);
    p->moveState |= MOVE_FLAG_ATTACK_ACTION;
    p->identityBits.animState = PAS_TAILS_TAIL_ATTACK;
    PlayerSfx_Start(p, SFX_TAILS_TAIL_HIT);
    PlayerState_AssignHandler(p, PlayerTails_StateTailAttack);
    PlayerTails_StateTailAttack(p);
}

void PlayerTails_StartTailSpin(PlayerActor *p)
{
    PlayerDrawBlock *unusedSprite;

    Player_ClearTransientState(p);
    p->bodyDraw->s.frameFlags &= ~0x4000;
    Player_ResizeToStandingHitbox(p);
    p->moveState |= MOVE_FLAG_ATTACK_ACTION;
    p->identityBits.animState = PAS_TAILS_TAIL_SPIN;
    p->moveScratch2.scratchHalves[0] = 0;
    p->moveScratch2.scratchHalves[1] = 30;
    PlayerSfx_Start(p, SFX_TAIL_SPIN_LOOP);
    PlayerState_AssignHandler(p, PlayerTails_StateTailSpin);
    PlayerTails_StateTailSpin(p);
}

void PlayerTails_StartAirTailAttack(PlayerActor *p)
{
    PlayerDrawBlock *unusedSprite;

    Player_ClearTransientState(p);
    p->moveState |= (MOVE_FLAG_ATTACK_ACTION | MOVE_FLAGS_JUMPING);
    Player_ResizeToCurledHitbox(p);
    p->identityBits.animState = PAS_TAILS_AIR_ATTACK;
    p->bodyDraw->s.frameFlags &= ~0x4000;
    PlayerSfx_Start(p, SFX_AIR_ATTACK);
    PlayerState_AssignHandler(p, PlayerTails_StateAirTailAttack);
    PlayerTails_StateAirTailAttack(p);
}

void PlayerTails_StartFlying(PlayerActor *p)
{
    u32 curMoveState;

    curMoveState = p->moveState;
    if (MOVE_FLAG_SPINNING & curMoveState) {
        p->moveState = curMoveState & ~MOVE_FLAG_SPINNING;
        Player_SetStandingHitbox(p);
    }
    p->moveScratch2.scratchHalves[0] = 0xF0;
    p->identityBits.airActionPhase = 1;
    p->qSpeedAirY = 0;
    p->identityBits.animState = PAS_TAILS_FLY;
    PlayerBoost_Cancel(p);
    p->moveState = (p->moveState | (MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_IN_AIR)) & ~MOVE_FLAG_NO_AIR_CONTROL;
    PlayerState_AssignHandler(p, PlayerTails_StateFlying);
    PlayerTails_StateFlying(p);
}

void PlayerTag_StartTailsCarryFlight(PlayerActor *p)
{
    u32 curMoveState;

    curMoveState = p->moveState;
    if (MOVE_FLAG_SPINNING & curMoveState) {
        p->moveState = curMoveState & ~MOVE_FLAG_SPINNING;
        Player_SetStandingHitbox(p);
    }
    p->moveScratch2.scratchHalves[0] = 0x186;
    p->identityBits.airActionPhase = 1;
    p->qSpeedAirY = 0;
    p->identityBits.animState = PAS_TAILS_FLY;
    PlayerBoost_Cancel(p);
    p->moveState = (p->moveState | (MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_IN_AIR)) & ~MOVE_FLAG_NO_AIR_CONTROL;
    PlayerState_AssignHandler(p, PlayerTails_StateFlying);
}

void PlayerTails_StartVerticalFlight(PlayerActor *p)
{
    u32 curMoveState;

    Player_ClearTransientState(p);
    curMoveState = p->moveState;
    if (MOVE_FLAG_SPINNING & curMoveState) {
        p->moveState = curMoveState & ~MOVE_FLAG_SPINNING;
        Player_SetStandingHitbox(p);
    }
    p->moveScratch2.scratchHalves[0] = 0x78;
    p->identityBits.airActionPhase = 1;
    p->qSpeedAirY = -0x200;
    p->qSpeedAirX = 0;
    PlayerBoost_Cancel(p);
    p->moveState |= (MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_IN_AIR);
    PlayerState_AssignHandler(p, PlayerTails_StateVerticalFlight);
    PlayerTails_StateVerticalFlight(p);
}

void PlayerTails_StartAttackFlight(PlayerActor *p)
{
    u32 curMoveState;

    Player_ClearTransientState(p);
    curMoveState = p->moveState;
    if (MOVE_FLAG_SPINNING & curMoveState) {
        p->moveState = curMoveState & ~MOVE_FLAG_SPINNING;
        Player_SetStandingHitbox(p);
    }
    p->moveScratch2.scratchHalves[0] = 0xF0;
    p->identityBits.airActionPhase = 1;
    p->identityBits.animState = PAS_TAILS_ATTACK_FLY;
    PlayerBoost_Cancel(p);
    p->moveState |= (MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_IN_AIR);
    PlayerState_AssignHandler(p, PlayerTails_StateAttackFlight);
    PlayerTails_StateAttackFlight(p);
}

void PlayerTails_StartSwimming(PlayerActor *p)
{
    u32 curMoveState;

    Player_ClearTransientState(p);
    curMoveState = p->moveState;
    if (MOVE_FLAG_SPINNING & curMoveState) {
        p->moveState = curMoveState & ~MOVE_FLAG_SPINNING;
        Player_SetStandingHitbox(p);
    }
    p->moveScratch2.scratchHalves[0] = 0xF0;
    p->identityBits.airActionPhase = 1;
    p->identityBits.animState = PAS_TAILS_SWIM;
    PlayerBoost_Cancel(p);
    p->moveState = (p->moveState | (MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_IN_AIR)) & ~MOVE_FLAG_NO_AIR_CONTROL;
    PlayerState_AssignHandler(p, PlayerTails_StateSwimming);
    PlayerTails_StateSwimming(p);
}

void PlayerTails_StateGlideFall(PlayerActor *p)
{
    p->qSpeedAirY += 0x2A;
    if ((Player_EnforceStageBounds(p) << 0x10) == 0) {
        PlayerTails_ApplyDampedAirControl(p);
        if (!(p->moveState & MOVE_FLAG_IN_AIR)) {
            PlayerState_AssignHandler(p, Player_EnterIdle);
        }
    }
}

void PlayerTails_ApplyDampedAirControl(PlayerActor *p)
{
    s16 qSpeedX;
    s16 qClampedSpeedX;

    p->qAcceleration = (s32)p->qAcceleration >> 1;
    Player_ApplyAirSteering(p);
    qSpeedX = p->qSpeedAirX;
    if ((s32)qSpeedX < -0x80) {
        qClampedSpeedX = -0x80;
        goto block_4;
    }
    if ((s32)qSpeedX > 0x80) {
        qClampedSpeedX = 0x80;
    block_4:
        p->qSpeedAirX = qClampedSpeedX;
    }
    if ((Player_EnforceStageBounds(p) << 0x10) == 0) {
        Player_MoveByVelocity(p);
        Player_LevelAirRotation(p);
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);
    }
}

void PlayerTails_UpdateAttackFlightAnim(PlayerActor *p)
{
    if (p->moveScratch2.scratchHalves[0] == 0) {
        p->identityBits.animState = PAS_TAILS_FLY_TIRED;
        PlayerSfx_Stop(p, SFX_TAILS_FLYING);
        return;
    }
    p->identityBits.animState = PAS_TAILS_ATTACK_FLY;
    PlayerSfx_StartOrKeep(p, 0x78);
}

void PlayerTails_UpdateDashSwimCollision(PlayerActor *p)
{
    u32 unusedFlagsA;
    u32 unusedFlagsB;

    Player_FlightCollideTerrain(p);
    if (!(4 & p->moveScratch.scratchBytes[2])) {
        if (p->qSpeedAirX <= 0) {
            p->moveState |= MOVE_FLAG_FACING_LEFT;
        } else {
            p->moveState &= ~MOVE_FLAG_FACING_LEFT;
        }

        if ((s32)((p->moveScratch.scratchBytes[0] + 0x40) << 0x18) <= 0) {
            p->moveState |= MOVE_FLAG_FACING_LEFT;
        } else {
            p->moveState &= ~MOVE_FLAG_FACING_LEFT;
        }

        p->qSpeedAirY = 0;
        PlayerState_AssignHandler(p, Player_EnterIdle);
        PlayerSfx_Stop(p, SFX_TAILS_SWIM_LOOP);
    }
}

void PlayerTails_StopRiseAtWaterSurface(PlayerActor *p)
{
    s16 waterSurfaceY;
    s16 worldX = I(p->qWorldX);
    s16 worldY = I(p->qWorldY);
    Water_ContainsPoint(worldX, worldY, &waterSurfaceY);
    if ((p->qWorldY + p->qSpeedAirY) <= Q(waterSurfaceY + 4)) {
        p->qSpeedAirY = 0;
    }
}

void PlayerTails_SwitchToFlightOutOfWater(PlayerActor *p)
{
    if (!(p->moveState & MOVE_FLAG_UNDERWATER) && (p->moveScratch2.scratchHalves[0] != 0)) {
        switch (p->teamAbilities & 0x180) { /* irregular */
            case 0x0:
                PlayerState_AssignHandler(p, PlayerTails_StateFlying);
                break;
            case 0x80:
                PlayerState_AssignHandler(p, PlayerTails_StateGlide);
                break;
            case 0x100:
                PlayerState_AssignHandler(p, PlayerTails_StateVerticalFlight);
                break;
            case 0x180:
                PlayerState_AssignHandler(p, PlayerTails_StateAttackFlight);
                break;
        }
        PlayerSfx_Stop(p, SFX_TAILS_SWIM_LOOP);
        PlayerSfx_StartOrKeep(p, SFX_TAILS_FLYING);
    }
}

void PlayerTails_SwitchToSwimInWater(PlayerActor *p)
{
    s16 unusedSpeed;
    u32 abilityFlags;

    if ((p->moveState & MOVE_FLAG_UNDERWATER) && (p->moveScratch2.scratchHalves[0] != 0)) {
        abilityFlags = p->teamAbilities;
        if (0x200000 & abilityFlags) {
            PlayerState_AssignHandler(p, PlayerTails_StateSwimming);
            p->identityBits.animState = PAS_TAILS_SWIM;
        } else if (abilityFlags & MOVE_FLAG_TAG_ACTION_CHARGING) {
            PlayerState_AssignHandler(p, PlayerTails_StateDashSwim);
            p->identityBits.animState = PAS_TAILS_SWIM_DASH;
        }
        PlayerSfx_Stop(p, SFX_TAILS_FLYING);
    }
}

void PlayerKnuckles_StartWaterFloat(PlayerActor *p)
{
    s16 waterSurfaceY;
    p->moveState &= ~MOVE_FLAG_SPINNING;
    Player_ResizeToStandingHitbox(p);
    p->moveState = (p->moveState & ~MOVE_FLAG_IN_AIR) | MOVE_FLAG_SPECIAL_LOCOMOTION;
    Water_ContainsPoint(I(p->qWorldX), I(p->qWorldY), &waterSurfaceY);
    p->identityBits.animState = PAS_KNUCKLES_WATER_FLOAT;
    if ((s32)p->qSpeedAirY <= 0xFF) {
        p->qSpeedAirY = 0x100;
    }
    p->qWorldY = Q(waterSurfaceY) + p->qSpeedAirY;
    p->qSpeedAirY >>= 2;
    p->qSpeedGround = 0;
    p->rotation = 0;
    PlayerTag_AbortCharge(p);
    PlayerKnuckles_SpawnWaterFloatFx(p);
    p->identityBits.grindRailId = 0;
    PlayerState_AssignHandler(p, PlayerKnuckles_StateWaterFloat);
    PlayerKnuckles_StateWaterFloat(p);
}

void PlayerKnuckles_StartAirPunch(PlayerActor *p)
{
    u8 *unusedPtr;

    p->moveState &= ~MOVE_FLAG_SPINNING;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = -Q(3);
    p->identityBits.animState = PAS_KNUCKLES_RISING_PUNCH;
    p->rotation = 0;
    p->moveScratch.scratchBytes[2] = 0;
    p->idleLookTimer = 0xF;
    PlayerBoost_Cancel(p);
    p->moveScratch.scratchBytes[2] |= 4;
    p->moveState |= MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_IN_AIR;
    PlayerSfx_Start(p, SFX_JUMP);
    PlayerState_AssignHandler(p, PlayerKnuckles_StateAirPunchRise);
    PlayerKnuckles_StateAirPunchRise(p);
}

void PlayerKnuckles_StartKnuckleheadDash(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;
    s16 unusedSpeedA;
    s16 unusedSpeedB;
    s16 unusedSpeedC;
    s16 unusedSpeedD;
    s16 unusedSpeedE;

    Player_ClearTransientState(p);
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;
    p->moveState |= MOVE_FLAGS_JUMPING;
    Player_SetCurledHitbox(p);
    p->identityBits.animState = PAS_KNUCKLES_AIR_DASH;
    p->identityBits.animPattern = 0;
    p->rotation = 0;

    if (p->moveState & MOVE_FLAG_FACING_LEFT) {
        if (p->qSpeedAirX > -Q(4)) {
            p->qSpeedAirX -= Q(4);
            if (p->qSpeedAirX < -Q(6)) {
                p->qSpeedAirX = -Q(6);
            } else if (p->qSpeedAirX > -Q(4)) {
                p->qSpeedAirX = -Q(4);
            }
        }
    } else {
        if (p->qSpeedAirX < +Q(4)) {
            p->qSpeedAirX += Q(4);
            if (p->qSpeedAirX > +Q(6)) {
                p->qSpeedAirX = +Q(6);
            } else if (p->qSpeedAirX < +Q(4)) {
                p->qSpeedAirX = +Q(4);
            }
        }
    }

    p->qSpeedAirY = 0;
    p->idleLookTimer = 0x10;
    PlayerState_AssignHandler(p, PlayerKnuckles_StateKnuckleheadDash);
    PlayerKnuckles_StateKnuckleheadDash(p);
}

void PlayerKnuckles_StateUppercutWindup(PlayerActor *p)
{
    if (p->bodyDraw->s.frameFlags & 0x4000) {
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            p->qWorldY += Q(3);
        } else {
            p->qWorldY -= Q(3);
        }
        p->qSpeedAirY = -Q(3);
        p->identityBits.animPattern += 1;
        PlayerSfx_Start(p, SFX_KNUCKLES_UPPERCUT_WINDUP);
        p->touchedSprite = NULL;
        p->moveState = (p->moveState & ~MOVE_FLAG_ON_ENTITY);
        p->moveState |= MOVE_FLAG_IN_AIR;
        PlayerState_AssignHandler(p, PlayerKnuckles_StateUppercutRise);
        return;
    }

    if (!Player_EnforceStageBounds(p)) {
        Player_KeepGroundedOrFall(p);
        Player_SlipOnSteepSlope(p);
    }
}

// TODO: Fix gotos.
void PlayerKnuckles_UpdateWallClimb(PlayerActor *p)
{
    u8 surfaceAngle;
    s32 unusedZero;
    s32 newMoveState;
    s32 qNewWorldY;
    s32 surfaceDist;
    s32 unusedOffset;
    s32 qHeightOffset;

    if ((s8)p->moveScratch.scratchBytes[1] >= 0) {
        if (MOVE_FLAG_ON_ENTITY & p->moveState) {
            goto block_52;
        }
        p->qSpeedGround = 0;
        p->qSpeedAirX = 0;
        p->qSpeedAirY = 0;
        if (p->identityBits.animState != PAS_KNUCKLES_WALL_GRAB) {
            p->identityBits.animState = PAS_KNUCKLES_WALL_CLIMB;
        }

        if ((DPAD_UP & p->heldKeys) && (p->identityBits.animIndex == 0x23C)) {
            p->moveState = p->moveState & ~MOVE_FLAG_NO_PLAYER_BUMP;
            p->sfxTimer = (p->sfxTimer + 1) & 0xF;
            qHeightOffset = (s8)(u8)p->spriteOffsetY << 8;
            if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                qHeightOffset = -qHeightOffset;
            }
            p->qWorldY -= qHeightOffset;
            unusedZero = (s32)0;
            surfaceDist = PlayerKnuckles_ProbeClimbWall(p);
            p->qWorldY += qHeightOffset;
            if (surfaceDist > 2) {
                PlayerKnuckles_StartClimbOverLedge(p);
                return;
            }
            if (surfaceDist > 0) {
                p->rotation = surfaceAngle;
                p->qSpeedGround = 0;
                p->qSpeedAirX = 0;
                p->qSpeedAirY = 0;
                p->identityBits.animState = PAS_KNUCKLES_GLIDE_DROP;
                Player_SetStandingHitbox(p);
                p->qWorldY += 0xFFFFFB00;
                newMoveState = p->moveState | MOVE_FLAG_IN_AIR;
                p->moveState = newMoveState & ~MOVE_FLAG_NO_PLAYER_BUMP;
                PlayerState_AssignHandler(p, PlayerKnuckles_StateDropFall);
                PlayerKnuckles_StateDropFall(p);
                return;
            }
            p->identityBits.animState = PAS_KNUCKLES_WALL_CLIMB;
            p->identityBits.animPattern = (u16)0;
            if (p->sfxTimer == 1) {
                PlayerSfx_Stop(p, SFX_KNUCKLES_WALL_CLIMBING);
                PlayerSfx_Start(p, SFX_KNUCKLES_WALL_CLIMBING);
            }
            if (surfaceDist < 0) {
                return;
            }
            if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                p->qWorldY += Q(9);
                surfaceDist = Player_ProbeTerrain(3, p, &surfaceAngle, NULL);
                p->qWorldY -= Q(9);
            } else {
                p->qWorldY -= Q(9);
                surfaceDist = Player_ProbeTerrain(2, p, &surfaceAngle, NULL);
                p->qWorldY += Q(9);
            }
            if (surfaceDist < 0) {
                if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                    p->qWorldY += (surfaceDist + 1) << 8;
                } else {
                    p->qWorldY -= (surfaceDist + 1) << 8;
                }
                surfaceDist = 0;
            } else {
                s32 qSpeedAirY;
                if (p->moveState & MOVE_FLAG_UNDERWATER) {
                    qSpeedAirY = Q(0.50);
                } else {
                    qSpeedAirY = Q(0.75);
                }
                p->qSpeedAirY = -qSpeedAirY;
                surfaceDist = 0;
            }
        } else if ((p->heldKeys & DPAD_DOWN) && (p->identityBits.animIndex == 0x23C)) {
            p->moveState = p->moveState & ~MOVE_FLAG_NO_PLAYER_BUMP;
            p->sfxTimer = (p->sfxTimer + 1) & 0xF;
            qHeightOffset = Q(p->spriteOffsetY);
            if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                qHeightOffset = -qHeightOffset;
            }
            p->qWorldY += qHeightOffset;
            surfaceDist = PlayerKnuckles_ProbeClimbWall(p);
            p->qWorldY -= qHeightOffset;
            if (surfaceDist > 0) {
                p->identityBits.animState = PAS_KNUCKLES_GLIDE_DROP;
                Player_SetStandingHitbox(p);
                p->qWorldY -= Q(5);
                p->moveState |= MOVE_FLAG_IN_AIR;

                p->moveState &= ~MOVE_FLAG_NO_PLAYER_BUMP;
                PlayerState_AssignHandler(p, PlayerKnuckles_StateDropFall);
                PlayerKnuckles_StateDropFall(p);
                return;
            } else {
                if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                    surfaceDist = Player_ProbeTerrain(2, p, &surfaceAngle, NULL);
                } else {
                    surfaceDist = Player_ProbeTerrain(3, p, &surfaceAngle, NULL);
                }

                if (surfaceDist < 0) {
                    if (!(p->moveState & MOVE_FLAG_GRAVITY_FLIPPED)) {
                        goto block_50;
                    } else {
                        qNewWorldY = p->qWorldY - Q(surfaceDist);
                        goto block_51;
                    }
                } else {
                    p->identityBits.animState = PAS_KNUCKLES_WALL_CLIMB;
                    p->identityBits.animPattern = 1;
                    {
                        s32 qSpeedAirY;
                        if (p->moveState & MOVE_FLAG_UNDERWATER) {
                            qSpeedAirY = Q(0.50);
                        } else {
                            qSpeedAirY = Q(0.75);
                        }
                        p->qSpeedAirY = +qSpeedAirY;

                        if (p->sfxTimer == 1) {
                            PlayerSfx_Stop(p, SFX_KNUCKLES_WALL_CLIMBING);
                            PlayerSfx_Start(p, SFX_KNUCKLES_WALL_CLIMBING);
                        }
                        goto block_47;
                    }
                }
            }
            surfaceDist = 1;
        } else {
            p->sfxTimer = 0;
            surfaceDist = PlayerKnuckles_ProbeClimbWall(p);
        }

        if (surfaceDist <= 0) {
        block_47:
            if (!(p->heldKeys & DPAD_VERTICAL) || (p->identityBits.animIndex == 0x23B)) {
                surfaceDist = Player_ProbeTerrain(3, p, &surfaceAngle, NULL);
                if (surfaceDist < 0) {
                block_50:
                    qNewWorldY = p->qWorldY + (surfaceDist << 8);
                block_51:
                    p->qWorldY = qNewWorldY;
                    p->rotation = surfaceAngle;
                    p->qSpeedGround = 0;
                    p->qSpeedAirX = 0;
                    p->qSpeedAirY = 0;
                block_52:
                    p->identityBits.animState = PAS_KNUCKLES_GLIDE_DROP;
                    Player_SetStandingHitbox(p);
                    p->qWorldY += 0xFFFFFB00;
                    newMoveState = p->moveState | MOVE_FLAG_IN_AIR;

                    p->moveState = newMoveState & ~MOVE_FLAG_NO_PLAYER_BUMP;
                    PlayerState_AssignHandler(p, PlayerKnuckles_StateDropFall);
                    PlayerKnuckles_StateDropFall(p);
                    return;
                }
                if ((p->identityBits.animIndex != 0x23B) || (p->bodyDraw->s.frameFlags & 0x4000)) {
                    p->identityBits.animState = PAS_KNUCKLES_WALL_CLIMB;
                    p->identityBits.prevAnimState = PAS_RESET;
                }
            }
        } else {
            goto block_52;
        }

        if (p->newKeys & gStageData.padLayout.keyJump) {
            if ((p->teamAbilities & 0x1800) == 0x1000) {
                if (p->moveState & MOVE_FLAG_FACING_LEFT) {
                    if (DPAD_LEFT & p->heldKeys) {
                        PlayerState_AssignHandler(p, PlayerKnuckles_StartWallSpindash);
                    } else {
                        PlayerState_AssignHandler(p, PlayerKnuckles_StartClimbJumpOff);
                    }
                } else if (DPAD_RIGHT & p->heldKeys) {
                    PlayerState_AssignHandler(p, PlayerKnuckles_StartWallSpindash);
                } else {
                    PlayerState_AssignHandler(p, PlayerKnuckles_StartClimbJumpOff);
                }
            } else {
                PlayerState_AssignHandler(p, PlayerKnuckles_StartClimbJumpOff);
            }
        }
    } else {
        p->identityBits.animState = PAS_KNUCKLES_GLIDE_DROP;
        Player_SetStandingHitbox(p);
        p->qWorldY += 0xFFFFFB00;
        p->moveState = (p->moveState | MOVE_FLAG_IN_AIR) & ~MOVE_FLAG_NO_PLAYER_BUMP;
        PlayerState_AssignHandler(p, PlayerKnuckles_StateDropFall);
        PlayerKnuckles_StateDropFall(p);
    }
}

s32 PlayerKnuckles_ProbeClimbWall(PlayerActor *p)
{
    u8 rotation;
    s32 res;

    if (p->moveState & MOVE_FLAG_FACING_LEFT) {
        s32 qWorldX = I(p->qWorldX) - 2;
        res = Terrain_ScanSurfaceDistance(qWorldX - p->spriteOffsetX, I(p->qWorldY), p->layer, -8, &rotation, Terrain_ProbeTileAngleAlongX);
        if (1 & rotation) {
            p->rotation = +0x40;
        } else {
            p->rotation = rotation;
        }
    } else {
        s32 qWorldX = I(p->qWorldX) + 2;
        res = Terrain_ScanSurfaceDistance(qWorldX + p->spriteOffsetX, I(p->qWorldY), p->layer, +8, &rotation, Terrain_ProbeTileAngleAlongX);
        if (!(1 & rotation)) {
            p->rotation = rotation;
        } else {
            p->rotation = -0x40;
        }
    }
    return res;
}

void PlayerKnuckles_StateClimbOverLedge(PlayerActor *p)
{
    if (p->bodyDraw->s.frameFlags & 0x4000) {
        p->rotation = 0;

        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            p->qWorldY = p->qWorldY + Q(p->spriteOffsetY);
        } else {
            p->qWorldY = p->qWorldY - Q(p->spriteOffsetY);
        }

        if (p->moveState & MOVE_FLAG_FACING_LEFT) {
            p->qWorldX += -Q(16);
        } else {
            p->qWorldX += +Q(16);
        }

        Player_EnterIdle(p);
    } else if (p->moveState & MOVE_FLAG_ON_ENTITY) {
        p->identityBits.animState = PAS_KNUCKLES_GLIDE_DROP;
        Player_SetStandingHitbox(p);
        p->qWorldY -= Q(5);
        p->moveState = (p->moveState | MOVE_FLAG_IN_AIR) & ~MOVE_FLAG_NO_PLAYER_BUMP;
        PlayerState_AssignHandler(p, PlayerKnuckles_StateDropFall);
        PlayerKnuckles_StateDropFall(p);
    } else if (!Player_EnforceStageBounds(p)) {
        Player_MoveByVelocity(p);
    }
}

// TODO: Fake-match!
void PlayerKnuckles_StateWallSpinDash(PlayerActor *p)
{
    s16 qChargeTemp;
    s32 qSpeedGround;
    s16 *unusedPtr;
    s32 unusedValueA;
    s32 unusedValueB;
    s32 unusedValueC;
    u16 unusedValueD;
    s16 charge;
    u32 unusedValueE;
    u32 unusedValueF;
    u32 unusedValueG;
    u32 unusedValueH;

#ifndef NON_MATCHING
    register s32 holdingTowardWall asm("r3") = 0;
#else
    s32 holdingTowardWall = 0;
#endif

    if (p->moveState & MOVE_FLAG_ON_ENTITY) {
        p->identityBits.animState = PAS_KNUCKLES_GLIDE_DROP;
        Player_SetStandingHitbox(p);
        p->qWorldY += 0xFFFFFB00;
        p->moveState = (p->moveState | MOVE_FLAG_IN_AIR) & ~MOVE_FLAG_NO_PLAYER_BUMP;
        PlayerState_AssignHandler(p, PlayerKnuckles_StateDropFall);
        PlayerKnuckles_StateDropFall(p);
        return;
    } else {
        if (p->moveState & MOVE_FLAG_FACING_LEFT) {
            if (DPAD_LEFT & p->heldKeys) {
                holdingTowardWall = 1;
            }
        } else {
            if (DPAD_RIGHT & p->heldKeys) {
                holdingTowardWall = 1;
            }
        }

        if (holdingTowardWall == 0) {
            p->moveState &= ~MOVE_FLAG_SPINDASH_CHARGING;

            charge = I(p->qSpinRevSpeed);
            if (charge > 8) {
                charge = 8;
            }
            qSpeedGround = kPlayerSpindashLaunchSpeeds[charge];
            if (p->moveState & MOVE_FLAG_FACING_LEFT) {
                qSpeedGround = -qSpeedGround;
            }
            if (MOVE_FLAG_GRAVITY_FLIPPED & p->moveState) {
                if (p->moveState & MOVE_FLAG_FACING_LEFT) {
                    p->moveState = p->moveState & ~MOVE_FLAG_FACING_LEFT;
                } else {
                    p->moveState = p->moveState | MOVE_FLAG_FACING_LEFT;
                }
            }
            p->qSpeedGround = qSpeedGround;
            Player_EnterRoll(p);
            PlayerSfx_Start(p, SFX_SPIN_RELEASE);
            return;
        } else {
#ifndef NON_MATCHING
            asm("" ::"r"(holdingTowardWall));
#endif
            charge = p->qSpinRevSpeed;
            qChargeTemp = charge;
            if (qChargeTemp != 0) {
                charge = qChargeTemp - (p->qSpinRevSpeed >> 5);
                if (charge <= 0) {
                    charge = 0;
                }
            }
            if (p->newKeys & gStageData.padLayout.keyJump) {
                s32 q8;
                charge += 0x0200;

#ifndef NON_MATCHING
                asm("mov %0, %1" : "=r"(qChargeTemp) : "r"(charge));
#else
                qChargeTemp = charge;
#endif
                if (charge < (q8 = Q(8))) {
                    qChargeTemp = q8;
                }
#ifndef NON_MATCHING
                asm("mov %0, %1" : "=r"(charge) : "r"(qChargeTemp));
#else
                charge = qChargeTemp;
#endif
                PlayerSfx_Start(p, SFX_SPIN_ATTACK);
            }
            p->qSpinRevSpeed = (s16)charge;
            if (!Player_EnforceStageBounds(p)) {
                Player_KeepGroundedOrFall(p);
                if ((p->moveState & (MOVE_FLAG_DEAD | MOVE_FLAG_IN_AIR)) == MOVE_FLAG_IN_AIR) {
                    Player_SetStandingHitbox(p);
                    p->identityBits.animState = PAS_FALL;
                    Player_EnterFall(p);
                }
            }
        }
    }
}

// TODO: Fix gotos!
void PlayerKnuckles_StateWaterFloat(PlayerActor *p)
{
    s16 floatInput;
    s16 floatInputCopy;

    if ((Player_TryJump(p) << 0x10) != 0) {
        p->qLookShiftY = 0;
        return;
    }
    floatInput = Player_UpdateSurfaceFloat(p);
    p->qWorldX += p->qSpeedAirX;
    p->qWorldY += p->qSpeedAirY;
    floatInputCopy = floatInput;
    switch (floatInputCopy) {
        case 0:
        case 1:
            p->identityBits.animState = PAS_KNUCKLES_WATER_FLOAT;

            break;
        case 2:
            PlayerKnuckles_StartWaterLookUp(p);
            return;
        case 3:
            p->identityBits.animState = PAS_KNUCKLES_WATER_FLOAT_TURN;
            break;
        case 4:
            p->moveState = (p->moveState | MOVE_FLAG_IN_AIR) & ((u32)~MOVE_FLAG_SPECIAL_LOCOMOTION);
            p->qSpeedGround = 0;
            p->qSpeedAirX = 0;
            p->qSpeedAirY = 0;
            p->identityBits.animState = PAS_FALL;
            Player_EnterFall(p);
            return;
    }
    if (!Player_EnforceStageBounds(p)) {
        Player_LandOnObjectIfStanding(p);
    }
}

void PlayerKnuckles_StateWaterFloatLookUp(PlayerActor *p)
{
    s16 floatInput;
    s32 jumped;
    s16 *unusedPtrA;
    s16 *unusedPtrB;

    jumped = Player_TryJump(p);
    if (jumped != 0) {
        p->qLookShiftY = 0;
        return;
    }
    floatInput = Player_UpdateSurfaceFloat(p);
    p->qWorldX += p->qSpeedAirX;
    p->qWorldY += p->qSpeedAirY;
    if (floatInput != 2) {
        PlayerState_AssignHandler(p, PlayerKnuckles_StateWaterFloat);
        PlayerKnuckles_StateWaterFloat(p);
        p->qLookShiftY = jumped;
        return;
    }

    if (p->idleLookTimer > 0) {
        p->idleLookTimer--;
    } else {
        if (p->qLookShiftY > -1104) {
            p->qLookShiftY -= 0x20;
        }
    }
    if (!Player_EnforceStageBounds(p)) {
        Player_LandOnObjectIfStanding(p);
    }
}

void PlayerKnuckles_InitGlideMotion(PlayerActor *p)
{
    s16 unusedSpeedA;
    s16 unusedSpeedB;
    u32 curMoveState;
    u8 *unusedPtr;

    p->moveState &= ~MOVE_FLAG_SPINNING;
    Player_SetHitboxSize(p, 6, 6);
    p->qSpeedAirY += Q(1.5);
    if (p->qSpeedAirY < 0) {
        p->qSpeedAirY = 0;
    }
    p->qSpeedGround = 0x300;
    curMoveState = p->moveState;
    if (curMoveState & MOVE_FLAG_UNDERWATER) {
        p->qSpeedGround >>= 1;
    }
    if (curMoveState & MOVE_FLAG_FACING_LEFT) {
        p->qSpeedAirX = p->qSpeedGround = -p->qSpeedGround;
        p->moveScratch.scratchBytes[0] = 0x80;
    } else {
        p->qSpeedAirX = (s16)(u16)p->qSpeedGround;
        p->moveScratch.scratchBytes[0] = 0;
    }
    p->rotation = 0;
    p->moveScratch.scratchBytes[2] = 0;
    PlayerBoost_Cancel(p);
    p->moveScratch.scratchBytes[2] |= 4;
    p->moveState |= (MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_IN_AIR);
}

// TODO: Fake-match!
void PlayerKnuckles_StateGlide(PlayerActor *p)
{
    s32 dropRider = 0;
    u16 riderAnimStates[PLAYABLE_COUNT][2] = {
        [CHARACTER_SONIC] = { 0x00AF, 0x00B0 },    [CHARACTER_CREAM] = { 0x00C8, 0x00C9 }, [CHARACTER_TAILS] = { 0x00E0, 0x00E1 },
        [CHARACTER_KNUCKLES] = { 0x0000, 0x0000 }, [CHARACTER_AMY] = { 0x010A, 0x010B },
    };
    u16 riderAnimIds[PLAYABLE_COUNT][2] = {
        [CHARACTER_SONIC] = { 0x005E, 0x005F },    [CHARACTER_CREAM] = { 0x0101, 0x0102 }, [CHARACTER_TAILS] = { 0x01A4, 0x01A5 },
        [CHARACTER_KNUCKLES] = { 0x0000, 0x0000 }, [CHARACTER_AMY] = { 0x02EA, 0x02EB },
    };
    PlayerActor *partner;

    PlayerKnuckles_UpdateGlideMotion(p);
    if (!PlayerKnuckles_UpdateGlideCollision(p)) {
        PlayerKnuckles_HandleGlideInput(p);
    }

    if (MOVE_FLAG_TAG_PAIRED & p->moveState) {
        partner = PLAYER_FROM_SLOT_B(PLAYER_SLOT_B);
        if ((PLAY_MODE_IS_SOLO(ACTIVE_PLAY_MODE)) || ((p->identityBits.inputSource) == 2) || ((partner->identityBits.inputSource) == 2)) {
            if ((partner->identityBits.animState != riderAnimStates[partner->identityBits.character][0])
                && (partner->identityBits.animState != riderAnimStates[partner->identityBits.character][1])) {
                dropRider = 1;
            }
        } else {
            if ((partner->identityBits.animIndex != riderAnimIds[partner->identityBits.character][0])
                && (partner->identityBits.animIndex != riderAnimIds[partner->identityBits.character][1])) {
                dropRider = 1;
            }
        }

        if (dropRider != 0) {
#ifndef NON_MATCHING
            asm("" ::"r"(dropRider));
#endif

            p->moveState &= ((u32)~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED | MOVE_FLAG_SPECIAL_LOCOMOTION));
            Player_SetStandingHitbox(p);
            p->identityBits.animState = PAS_FALL;
            Player_EnterFall(p);
            return;
        }
    } else if ((p->teamAbilities & 0x400) && (p->homingTargetDistSq != -1U) && (p->heldKeys & gStageData.padLayout.attack)) {
        Player_StartHomingAttack(p);
        return;
    }
block_18:
    Player_MoveByVelocity(p);
    Player_EnforceStageBounds(p);
}

void PlayerKnuckles_HandleGlideInput(PlayerActor *p)
{
    PlayerActor *partner;
    u32 unusedFlags;
    u32 endGlide;

    partner = PLAYER_FROM_SLOT_B(PLAYER_SLOT_B);
    endGlide = 0;
    if (p->newKeys & gStageData.padLayout.keyJump) {
        endGlide = (u32)(0 - (p->moveState & MOVE_FLAG_TAG_PAIRED)) >> 0x1F;
    }
    if (!(p->heldKeys & gStageData.padLayout.keyJump) && !(p->moveState & MOVE_FLAG_TAG_PAIRED)) {
        endGlide = 1;
    }
    if (endGlide != 0) {
        if (p->qSpeedAirX <= 0) {
            p->moveState = p->moveState | MOVE_FLAG_FACING_LEFT;
        } else {
            p->moveState = p->moveState & ~MOVE_FLAG_FACING_LEFT;
        }

        p->qSpeedAirX >>= 2;
        PlayerState_AssignHandler(p, PlayerKnuckles_EnterDrop);
        return;
    }
    PlayerKnuckles_UpdateGlideAnim(p);
    if (p->moveState & MOVE_FLAG_TAG_PAIRED) {
        partner->qWorldX = p->qWorldX + p->qSpeedAirX;
        partner->qWorldY = p->qWorldY + p->qSpeedAirY;
    }
}

void PlayerKnuckles_UpdateGlideAnim(PlayerActor *p)
{
    s8 signedHeading;
    u32 newMoveState;
    u8 heading;

    heading = p->moveScratch.scratchBytes[0];
    newMoveState = p->moveState & ~(MOVE_FLAG_PUSHING | MOVE_FLAG_FACING_LEFT);
    p->moveState = newMoveState;
    signedHeading = (s8)heading;
    if (!(signedHeading & 0x7F)) {
        p->identityBits.animState = PAS_KNUCKLES_GLIDE;
        if ((u8)signedHeading == 0x80) {
            p->moveState = newMoveState | MOVE_FLAG_FACING_LEFT;
        }
    } else {
        if ((s32)signedHeading < 0) {
            heading = 0 - signedHeading;
        }
        p->identityBits.animState = PAS_KNUCKLES_GLIDE_TURN;
        p->identityBits.animIndex = 0x203;
        p->identityBits.animPattern = (u16)((u32)(heading & 0x7F) >> 5);
    }
}

void PlayerKnuckles_UpdateSwimGlideAnim(PlayerActor *p)
{
    s32 unusedValue;
    s8 unusedHeading;
    s8 heading;

    heading = p->moveScratch.scratchBytes[0];
    p->moveState &= ~(MOVE_FLAG_PUSHING | MOVE_FLAG_FACING_LEFT);
    if (!(heading & 0x7F)) {
        p->identityBits.animState = PAS_KNUCKLES_SWIM;

        if ((u8)heading == 0x80) {
            p->moveState |= MOVE_FLAG_FACING_LEFT;
        }
    } else {
        if (heading < 0) {
            heading = -heading;
        }
        p->identityBits.animState = PAS_KNUCKLES_GLIDE_TURN;
        p->identityBits.animIndex = 0x203;
        p->identityBits.animPattern = (s16)((u32)(heading & 0x7F) >> 5);
    }
}

void PlayerKnuckles_StateAirPunchRise(PlayerActor *p)
{
    s16 unusedSpeedA;
    s16 unusedSpeedB;
    s16 unusedSpeedC;
    s16 unusedSpeedD;
    s16 *unusedPtrA;
    s8 *unusedPtrB;
    u32 curMoveState;
    u8 *unusedPtrC;

    if ((Player_EnforceStageBounds(p) << 0x10) == 0) {
        Player_MoveByVelocity(p);
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);
        if (!(p->moveState & MOVE_FLAG_DEAD)) {
            if (--p->idleLookTimer == 0) {
                p->idleLookTimer = 0xE;
                p->moveState &= ~MOVE_FLAG_SPINNING;
                p->spriteOffsetX = 6;
                p->spriteOffsetY = 6;
                p->qSpeedAirY += Q(1.5);
                if (p->qSpeedAirY < 0) {
                    p->qSpeedAirY = 0;
                }
                p->qSpeedGround = Q(3);
                curMoveState = p->moveState;
                if (curMoveState & MOVE_FLAG_UNDERWATER) {
                    p->qSpeedGround >>= 1;
                }
                if (curMoveState & MOVE_FLAG_FACING_LEFT) {
                    p->qSpeedAirX = p->qSpeedGround = -p->qSpeedGround;
                    p->moveScratch.scratchBytes[0] = 0x80;
                } else {
                    p->qSpeedAirX = p->qSpeedGround;
                    p->moveScratch.scratchBytes[0] = 0;
                }
                p->identityBits.animState = PAS_KNUCKLES_AIR_PUNCH;
                p->rotation = 0;
                p->moveScratch.scratchBytes[2] = 0;
                PlayerBoost_Cancel(p);
                p->moveScratch.scratchBytes[2] |= 4;
                p->moveState |= (MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_IN_AIR);
                PlayerState_AssignHandler(p, PlayerKnuckles_StateAirPunchHold);
            }
        }
    }
}

void PlayerKnuckles_HandleAirPunchGlideInput(PlayerActor *p)
{
    u32 endGlide;

    endGlide = 0;
    if (p->newKeys & gStageData.padLayout.keyJump) {
        endGlide = (u32)(0 - (p->moveState & MOVE_FLAG_TAG_PAIRED)) >> 0x1F;
    }

    if (!(p->heldKeys & gStageData.padLayout.keyJump) && !(MOVE_FLAG_TAG_PAIRED & p->moveState)) {
        endGlide = 1;
    }
    if (MOVE_FLAG_UNDERWATER & p->moveState) {
        endGlide = 1;
    }
    if (endGlide != 0) {
        if (p->qSpeedAirX <= 0) {
            p->moveState = p->moveState | MOVE_FLAG_FACING_LEFT;
        } else {
            p->moveState = p->moveState & ~MOVE_FLAG_FACING_LEFT;
        }
        p->qSpeedAirX >>= 2;
        PlayerState_AssignHandler(p, PlayerKnuckles_EnterDrop);
        return;
    }
    PlayerKnuckles_UpdateAirPunchGlideAnim(p);
}

void PlayerKnuckles_UpdateAirPunchGlideAnim(PlayerActor *p)
{
    u32 unusedFlags;
    s8 heading;

    heading = p->moveScratch.scratchBytes[0];
    p->moveState &= ~(MOVE_FLAG_PUSHING | MOVE_FLAG_FACING_LEFT);
    if (!(heading & 0x7F)) {
        p->identityBits.animState = PAS_KNUCKLES_AIR_PUNCH;

        if ((u8)heading == 0x80) {
            p->moveState |= MOVE_FLAG_FACING_LEFT;
        }
    } else {
        if (heading < 0) {
            heading = 0 - heading;
        }
        p->identityBits.animState = PAS_KNUCKLES_GLIDE_TURN;
        p->identityBits.animIndex = 0x203;
        p->identityBits.animPattern = (u16)((u32)(heading & 0x7F) >> 5);
        PlayerState_AssignHandler(p, PlayerKnuckles_StateGlide);
    }
}

// TODO: Fake-match
void PlayerKnuckles_UpdateGlideMotion(PlayerActor *p)
{
    u32 cosIndex;
    s8 heading;
    s32 max;
    s32 qHeadingCos;
#ifndef NON_MATCHING
    register s32 qSpeedGround asm("r3");
#else
    s32 qSpeedGround;
#endif

    qSpeedGround = ABS(p->qSpeedGround);

    heading = p->moveScratch.scratchBytes[0];
    if (qSpeedGround < Q(3)) {
        qSpeedGround += 6;
    } else if ((qSpeedGround < Q(15)) && !(0x7F & heading)) {
        qSpeedGround += 3;
    }

    if (p->moveState & MOVE_FLAG_UNDERWATER) {
        max = Q(3);
        if (qSpeedGround > max) {
            qSpeedGround -= 9;
            if (qSpeedGround < max) {
                qSpeedGround = max;
            }
        }
    }
    if (((p->moveScratch.scratchBytes[0] + 0x40) << 0x18) <= 0) {
        p->qSpeedGround = -qSpeedGround;
    } else {
        p->qSpeedGround = +qSpeedGround;
    }

    if (DPAD_LEFT & p->heldKeys) {
        if ((u8)heading != 0x80) {
            if (heading < 0) {
                heading = -heading;
            }
            heading += 2;
        }
    } else if (DPAD_RIGHT & p->heldKeys) {
        if (heading != 0) {
            if (heading > 0) {
                heading = -heading;
            }
            heading += 2;
        }
    } else {
        if (0x7F & heading) {
            heading += 2;
        }
    }
    p->moveScratch.scratchBytes[0] = heading;

#ifndef NON_MATCHING
    {
        register const s16 *tbl asm("r1") = kTrigSineSamples;
        register u32 r2_tmp asm("r2") = (u8)heading;
        register u32 r0_tmp asm("r0");
        asm("" : "=r"(r2_tmp) : "0"(r2_tmp));
        r0_tmp = r2_tmp << 24;
        cosIndex = (r0_tmp >> 21) + 512;
        qHeadingCos = FIXED_2_14_RESCALE_24_8(*(const s16 *)(cosIndex + (uintptr_t)tbl));
    }
#else
    cosIndex = (u8)heading;
    qHeadingCos = COS_AS_Q8((cosIndex)*4);
#endif
    p->qSpeedAirX = FIXED_MUL_8(qHeadingCos, qSpeedGround);

    if (p->qSpeedAirY < Q(0.5)) {
        p->qSpeedAirY += 24;
    } else {
        p->qSpeedAirY -= 24;
    }

    if (gCameraState.targetBiasY > 0) {
        gCameraState.targetBiasY -= 2;
    } else if (gCameraState.targetBiasY < 0) {
        gCameraState.targetBiasY += 4;
    }
}

bool16 PlayerKnuckles_UpdateGlideCollision(PlayerActor *p)
{
    Player_FlightCollideTerrain(p);
    if (!(4 & p->moveScratch.scratchBytes[2])) {
        if (p->qSpeedAirX <= 0) {
            p->moveState |= MOVE_FLAG_FACING_LEFT;
        } else {
            p->moveState &= ~MOVE_FLAG_FACING_LEFT;
        }
        if ((((u8)((p->rotation + 0x20) & (~0x3F)))) != 0) {
            if (((s8)(p->moveScratch.scratchBytes[0] + 0x40)) <= 0) {
                p->moveState |= MOVE_FLAG_FACING_LEFT;
            } else {
                p->moveState &= ~MOVE_FLAG_FACING_LEFT;
            }
            p->qSpeedAirY = 0;
            Player_RestoreStandingFromAir(p);
            PlayerState_AssignHandler(p, Player_EnterIdle);
        } else {
            PlayerState_AssignHandler(p, PlayerKnuckles_StateGlideSlide);
            p->identityBits.animState = PAS_KNUCKLES_GLIDE_SLIDE;
            p->moveState &= ~MOVE_FLAG_IN_AIR;
            Player_ResizeHitbox(p, 6, 6);
            PlayerSfx_Start(p, SFX_GROUND_SLIDE);
        }

        return TRUE;
    } else if (0x40 & p->moveScratch.scratchBytes[2]) {
        if (((s8)p->moveScratch.scratchBytes[1]) >= 0) {
            PlayerKnuckles_SnapGlideToWall(p);
            p->qSpeedGround = 0;
            p->qSpeedAirX = 0;
            p->qSpeedAirY = 0;
            PlayerState_AssignHandler(p, PlayerKnuckles_StartWallClimb);
        }
        return TRUE;
    }
    return FALSE;
}

void PlayerKnuckles_SnapGlideToWall(PlayerActor *p)
{
    u32 secondSensorDist;
    s32 wallDist;
    s32 unusedDistA;
    s32 unusedDistB;
    s32 unusedDistC;
    s32 unusedDistD;
    s32 qWorldX, qWorldY;

    if ((s32)((p->moveScratch.scratchBytes[0] + 0x40) << 0x18) <= 0) {
        p->moveState |= MOVE_FLAG_FACING_LEFT;
        wallDist = Player_ProbeTerrain(0, p, NULL, &secondSensorDist);
        if (wallDist != secondSensorDist) {
            PlayerState_AssignHandler(p, PlayerKnuckles_EnterDrop);
            return;
        }
        if (wallDist == 0) {
            return;
        }

        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            qWorldY = I(p->qWorldY);
            qWorldY -= 1;
            qWorldY -= p->spriteOffsetY;
            qWorldX = I(p->qWorldX);
            qWorldX -= 1;
            qWorldX -= p->spriteOffsetX;
            if (Terrain_ScanSurfaceDistance(qWorldY, qWorldX, p->layer, -8, NULL, Terrain_ProbeTileAngleAlongY) >= 0) {
                goto blk0;
                // p->qWorldX -= Q(temp_r0);
            } else {
                goto blk;
                // PlayerState_AssignHandler(p, PlayerKnuckles_EnterDrop);
            }
        } else {
            s32 qWorldX, qWorldY;
            qWorldY = I(p->qWorldY);
            qWorldY += 1;
            qWorldY += p->spriteOffsetY;
            qWorldX = I(p->qWorldX);
            qWorldX -= 1;
            qWorldX -= p->spriteOffsetX;
            if (Terrain_ScanSurfaceDistance(qWorldY, qWorldX, p->layer, 8, NULL, Terrain_ProbeTileAngleAlongY) >= 0) {
            blk0:
                p->qWorldX -= Q(wallDist);
            } else {
                goto blk;
                // PlayerState_AssignHandler(p, PlayerKnuckles_EnterDrop);
            }
        }
    } else {
        p->moveState &= ~MOVE_FLAG_FACING_LEFT;

        wallDist = Player_ProbeTerrain(1, p, NULL, &secondSensorDist);
        if (wallDist == secondSensorDist) {
            if (wallDist != 0) {
                if (!(p->moveState & MOVE_FLAG_GRAVITY_FLIPPED)) {
                    s32 qWorldX, qWorldY;
                    qWorldY = I(p->qWorldY);
                    qWorldY += 1;
                    qWorldY += p->spriteOffsetY;
                    qWorldX = I(p->qWorldX);
                    qWorldX += 1;
                    qWorldX += p->spriteOffsetX;
                    if (Terrain_ScanSurfaceDistance(qWorldY, qWorldX, p->layer, 8, NULL, Terrain_ProbeTileAngleAlongY) < 0) {
                    blk:
                        PlayerState_AssignHandler(p, PlayerKnuckles_EnterDrop);
                    } else {
                        p->qWorldX += Q(wallDist);
                    }
                } else {
                    p->qWorldX += Q(wallDist);
                }
            }
        } else {
            goto blk;
            // PlayerState_AssignHandler(p, PlayerKnuckles_EnterDrop);
        }
    }
}

void PlayerKnuckles_UpdateGlideSlide(PlayerActor *p)
{
    s16 unusedSpeed;
    u16 unusedValueA;
    u16 unusedValueB;
    u16 prevSpeedX;

    prevSpeedX = p->qSpeedAirX;
    if ((s32)(s16)p->qSpeedAirX <= 0) {
        p->qSpeedAirX += 24;
        if (p->qSpeedAirX < 0) {
            PlayerKnuckles_GlideSlideFollowFloor(p);
            return;
        }
    } else {
        p->qSpeedAirX -= 24;
        if (p->qSpeedAirX > 0) {
            PlayerKnuckles_GlideSlideFollowFloor(p);
            return;
        }
    }

    if (p->moveState & MOVE_FLAG_IN_AIR) {
        PlayerState_AssignHandler(p, PlayerKnuckles_EnterDrop);
    } else {
        p->qSpeedGround = 0;
        p->qSpeedAirX = 0;
        p->qSpeedAirY = 0;
        Player_RestoreStandingFromAir(p);
        p->controlLockTimer = 0xF;
        Player_EnterIdle(p);
        Player_FollowGroundChecked(p);
        PlayerState_AssignHandler(p, Player_EnterIdle);
    }
}

void PlayerKnuckles_StateKnuckleheadDash(PlayerActor *p)
{
    u16 unusedValue;
    u32 unusedFlagsA;
    u32 unusedFlagsB;

    if ((s16)p->idleLookTimer != 0) {
        if (--p->idleLookTimer == 0) {
            p->qSpeedAirY = -Q(1.5);
            PlayerSfx_Start(p, SFX_AIR_DASH);
        }
        Player_LandOnObjectIfStanding(p);
        if (((MOVE_FLAG_ON_ENTITY | MOVE_FLAG_IN_AIR) & p->moveState) != 4) {
            p->moveState = p->moveState | MOVE_FLAG_SPINNING;
            Player_ResizeToCurledHitbox(p);
            p->identityBits.animPattern = 1;
            PlayerState_AssignHandler(p, PlayerKnuckles_StateKnuckleheadLandingRoll);
        }
    } else if ((Player_EnforceStageBounds(p) << 0x10) == 0) {
        Player_ApplyGravity(p);
        Player_MoveByVelocity(p);
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);

        if (!(MOVE_FLAG_DEAD & p->moveState) && (((MOVE_FLAG_ON_ENTITY | MOVE_FLAG_IN_AIR) & p->moveState) != 4)) {
            p->moveState = p->moveState | MOVE_FLAG_SPINNING;
            Player_ResizeToCurledHitbox(p);
            p->identityBits.animPattern = 1;
            PlayerState_AssignHandler(p, PlayerKnuckles_StateKnuckleheadLandingRoll);
        }
    }
}

void PlayerKnuckles_StateKnuckleheadLandingRoll(PlayerActor *p)
{
    s16 unusedSpeedA;
    s16 unusedSpeedB;
    u16 unusedValue;

    if (p->bodyDraw->s.frameFlags & 0x4000) {
        PlayerState_AssignHandler(p, Player_EnterRoll);
        return;
    }

    if (p->qSpeedGround > 0) {
        p->qSpeedGround -= 8;
    } else if (p->qSpeedGround < 0) {
        p->qSpeedGround += 8;
    }
    if ((u32)(u16)((u16)p->qSpeedGround + 0x7F) <= 0xFEU) {
        p->qSpeedGround = 0;
    }
    if (p->qSpeedGround == 0) {
        Player_EnterIdle(p);
        Player_FollowGroundChecked(p);
        return;
    }
    Player_ApplySlopeGravity(p);
    if ((Player_EnforceStageBounds(p) << 0x10) == 0) {
        Player_GroundSpeedToVelocity(p);
        Player_MoveByVelocity(p);
        Player_CollideGroundWalls(p);
        if ((Player_TryJump(p) << 0x10) == 0) {
            Player_KeepGroundedOrFall(p);
            Player_SlipOnSteepSlope(p);
            if (p->moveState & MOVE_FLAG_IN_AIR) {
                PlayerState_AssignHandler(p, Player_EnterSpinFall);
            }
        }
    }
}

void PlayerTag_StateKnucklesSpinCharge(PlayerActor *p)
{
    if (--p->idleLookTimer == 0) {
        PlayerActor *partner = PLAYER_FROM_SLOT_B(PLAYER_SLOT_B);
        if (partner->moveState & MOVE_FLAG_FACING_LEFT) {
            p->qSpeedAirX = -Q(7);
        } else {
            p->qSpeedAirX = +Q(7);
        }

        p->qSpeedAirY = -0x200;
        p->moveState |= MOVE_FLAG_IN_AIR;
        p->identityBits.animState = PAS_SPIN_JUMP_FAST;
        p->identityBits.animIndex = 0x1FC;
        p->identityBits.animPattern = 1;
        PlayerState_AssignHandler(p, PlayerTag_StateKnucklesLaunched);
    }
}

void PlayerKnuckles_StartPunchCombo(PlayerActor *p)
{
    PlayerDrawBlock *unusedSprite;

    Player_ClearTransientState(p);
    p->bodyDraw->s.frameFlags &= ~0x4000;
    Player_ResizeToStandingHitbox(p);
    p->moveState |= MOVE_FLAG_ATTACK_ACTION;
    p->identityBits.animState = PAS_KNUCKLES_PUNCH;
    PlayerSfx_Start(p, SFX_KNUCKLES_PUNCH);
    p->qSpeedGround = 0;
    PlayerState_AssignHandler(p, PlayerKnuckles_StatePunchComboFirst);
    PlayerKnuckles_StatePunchComboFirst(p);
}

void PlayerKnuckles_StartUppercut(PlayerActor *p)
{
    PlayerDrawBlock *unusedSprite;

    Player_ClearTransientState(p);
    p->bodyDraw->s.frameFlags &= ~0x4000;
    Player_ResizeToStandingHitbox(p);
    p->moveState |= MOVE_FLAG_ATTACK_ACTION;
    p->identityBits.animState = PAS_KNUCKLES_UPPERCUT;
    PlayerState_AssignHandler(p, PlayerKnuckles_StateUppercutWindup);
    PlayerKnuckles_StateUppercutWindup(p);
}

void PlayerKnuckles_StartDrillClaw(PlayerActor *p)
{
    PlayerDrawBlock *unusedSprite;

    Player_ClearTransientState(p);
    p->bodyDraw->s.frameFlags &= ~0x4000;
    Player_ResizeToStandingHitbox(p);
    p->moveState |= (MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_IN_AIR);
    p->identityBits.animState = PAS_KNUCKLES_DRILL_CLAW;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0x100;
    PlayerSfx_Start(p, SFX_KNUCKLES_DRILL_CLAW);
    PlayerState_AssignHandler(p, PlayerKnuckles_StateDrillClawWindup);
    PlayerKnuckles_StateDrillClawWindup(p);
}

void PlayerKnuckles_StartGlide(PlayerActor *p)
{
    PlayerKnuckles_InitGlideMotion(p);
    p->identityBits.animState = PAS_KNUCKLES_GLIDE;

    if (p->qSpeedAirY > +Q(3)) {
        p->qSpeedAirY = +Q(3);
    } else if (p->qSpeedAirY < -Q(3)) {
        p->qSpeedAirY = -Q(3);
    }

    PlayerState_AssignHandler(p, PlayerKnuckles_StateGlide);
    PlayerKnuckles_StateGlide(p);
}

void PlayerKnuckles_StartWallClimb(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;

    p->moveScratch.scratchBytes[0] = 3;
    p->identityBits.animState = PAS_KNUCKLES_WALL_GRAB;
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;
    p->moveState = (p->moveState & ~(MOVE_FLAG_NO_AIR_CONTROL | MOVE_FLAGS_JUMPING)) | MOVE_FLAG_SPECIAL_LOCOMOTION;
    Player_SetHitboxSize(p, 6, 0xA);
    p->identityBits.grindRailId = 0;
    PlayerState_AssignHandler(p, PlayerKnuckles_StateWallClimb);
    PlayerKnuckles_StateWallClimb(p);
}

void PlayerKnuckles_StartSwimGlide(PlayerActor *p)
{
    PlayerKnuckles_InitGlideMotion(p);
    p->identityBits.animState = PAS_KNUCKLES_SWIM;
    PlayerState_AssignHandler(p, PlayerKnuckles_StateSwimGlide);
    PlayerKnuckles_StateSwimGlide(p);
}

void PlayerTag_StartKnucklesSpinCharge(PlayerActor *p)
{
    PlayerDrawBlock *bodySprite;

    Player_ClearTransientState(p);
    bodySprite = p->bodyDraw;
    bodySprite->s.frameFlags &= ~0x4000;
    Player_ResizeToCurledHitbox(p);
    p->moveState |= (MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_IN_AIR);
    p->identityBits.animState = PAS_KNUCKLES_THROWN;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    p->idleLookTimer = 0x14;
    PlayerState_AssignHandler(p, PlayerTag_StateKnucklesSpinCharge);
    PlayerTag_StateKnucklesSpinCharge(p);
}

void PlayerKnuckles_StateDropFall(PlayerActor *p)
{
    if ((Player_EnforceStageBounds(p) << 0x10) == 0) {
        Player_ApplyGravity(p);
        Player_MoveByVelocity(p);
        Player_LevelAirRotation(p);
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);
    }
}

void PlayerKnuckles_StatePunchComboFirst(PlayerActor *p)
{
    Player_ApplySlopeGravity(p);
    if ((Player_EnforceStageBounds(p) << 0x10) == 0) {
        Player_GroundSpeedToVelocity(p);
        Player_MoveByVelocity(p);
        Player_CollideGroundWalls(p);
        Player_KeepGroundedOrFall(p);
        Player_SlipOnSteepSlope(p);
        if (!(p->moveState & MOVE_FLAG_DEAD) && (p->bodyDraw->s.frameFlags & 0x4000)) {
            PlayerSfx_Start(p, SFX_KNUCKLES_PUNCH);
            p->identityBits.animPattern += 1;
            PlayerState_AssignHandler(p, PlayerKnuckles_StatePunchComboSecond);
        }
    }
}

void PlayerKnuckles_StatePunchComboSecond(PlayerActor *p)
{
    Player_ApplySlopeGravity(p);
    if ((Player_EnforceStageBounds(p) << 0x10) == 0) {
        Player_GroundSpeedToVelocity(p);
        Player_MoveByVelocity(p);
        Player_CollideGroundWalls(p);
        Player_KeepGroundedOrFall(p);
        Player_SlipOnSteepSlope(p);
        if (!(p->moveState & MOVE_FLAG_DEAD) && (p->bodyDraw->s.frameFlags & 0x4000)) {
            PlayerState_AssignHandler(p, Player_EnterIdle);
        }
    }
}

void PlayerKnuckles_StateUppercutRise(PlayerActor *p)
{
    if ((s32)p->qSpeedAirY > 0) {
        PlayerState_AssignHandler(p, Player_EnterFall);
        return;
    }
    if ((Player_EnforceStageBounds(p) << 0x10) == 0) {
        Player_ApplyGravity(p);
        Player_MoveByVelocity(p);
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);
    }
}

void PlayerKnuckles_StateDrillClawWindup(PlayerActor *p)
{
    if ((Player_EnforceStageBounds(p) << 0x10) == 0) {
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);
        if (!(p->moveState & MOVE_FLAG_DEAD) && (p->bodyDraw->s.frameFlags & 0x4000)) {
            p->identityBits.animPattern += 1;
            PlayerState_AssignHandler(p, PlayerKnuckles_StateDrillClawFall);
        }
    }
}

void PlayerKnuckles_StateDrillClawFall(PlayerActor *p)
{
    void (*unusedCallback)(PlayerActor *);

    if ((Player_EnforceStageBounds(p) << 0x10) == 0) {
        Player_ApplyGravity(p);
        Player_MoveByVelocity(p);
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);
        if (!(p->moveState & MOVE_FLAG_DEAD)) {
            if ((p->stateFn == Player_EnterIdle) || (p->stateFn == Player_EnterTagChargedGround)) {
                p->identityBits.animPattern += 1;
                PlayerState_AssignHandler(p, PlayerKnuckles_StateDrillClawLanding);
            }
        }
    }
}

void PlayerKnuckles_StateDrillClawLanding(PlayerActor *p)
{
    Player_ApplySlopeGravity(p);
    if ((Player_EnforceStageBounds(p) << 0x10) == 0) {
        Player_GroundSpeedToVelocity(p);
        Player_MoveByVelocity(p);
        Player_CollideGroundWalls(p);
        Player_KeepGroundedOrFall(p);
        Player_SlipOnSteepSlope(p);
        if (!(p->moveState & MOVE_FLAG_DEAD) && (p->bodyDraw->s.frameFlags & 0x4000)) {
            PlayerState_AssignHandler(p, Player_EnterIdle);
        }
    }
}

void PlayerKnuckles_StateSwimGlide(PlayerActor *p)
{
    PlayerKnuckles_UpdateGlideMotion(p);
    if (!PlayerKnuckles_UpdateGlideCollision(p)) {
        PlayerKnuckles_HandleSwimGlideInput(p);
    }
    Player_MoveByVelocity(p);
    Player_EnforceStageBounds(p);
}

void PlayerKnuckles_HandleSwimGlideInput(PlayerActor *p)
{
    u32 unusedFlags;
    u32 endGlide;

    endGlide = 0;
    if (p->newKeys & gStageData.padLayout.keyJump) {
        endGlide = (u32)(0 - (p->moveState & MOVE_FLAG_TAG_PAIRED)) >> 0x1F;
    }
    if (!(p->heldKeys & gStageData.padLayout.keyJump) && !(p->moveState & MOVE_FLAG_TAG_PAIRED)) {
        endGlide = 1;
    }
    if (endGlide != 0) {
        if (p->qSpeedAirX <= 0) {
            p->moveState = p->moveState | MOVE_FLAG_FACING_LEFT;
        } else {
            p->moveState = p->moveState & ~MOVE_FLAG_FACING_LEFT;
        }

        p->qSpeedAirX >>= 2;
        PlayerState_AssignHandler(p, PlayerKnuckles_EnterDrop);
        return;
    }
    PlayerKnuckles_UpdateSwimGlideAnim(p);
}

void PlayerKnuckles_StateAirPunchHold(PlayerActor *p)
{
    s16 unusedValue;
    s16 *unusedPtr;

    if (--p->idleLookTimer == 0) {
        PlayerState_AssignHandler(p, PlayerKnuckles_StateAirPunchGlide);
    }
}

void PlayerKnuckles_StateAirPunchGlide(PlayerActor *p)
{
    PlayerKnuckles_UpdateGlideMotion(p);
    if (!PlayerKnuckles_UpdateGlideCollision(p)) {
        PlayerKnuckles_HandleAirPunchGlideInput(p);
    }
    Player_MoveByVelocity(p);
    Player_EnforceStageBounds(p);
}

void PlayerKnuckles_StateGlideSlide(PlayerActor *p)
{
    PlayerKnuckles_UpdateGlideSlide(p);
    if (p->moveState & MOVE_FLAG_IN_AIR) {
        Player_ApplyGravity(p);
    }
    if (!Player_EnforceStageBounds(p)) {
        Player_MoveByVelocity(p);
        Player_CollideGroundWalls(p);
        Player_SlipOnSteepSlope(p);
    }
}

void PlayerKnuckles_GlideSlideFollowFloor(PlayerActor *p)
{
    u8 floorAngle;
    s32 floorDist;

    Player_FlightCollideTerrain(p);
    floorDist = Player_ProbeFloorOrCeiling(1, p, &floorAngle, NULL);
    if (floorDist <= 0xB) {
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            floorDist = 0 - floorDist;
        }
        p->qWorldY += floorDist << 8;
        p->rotation = floorAngle;
        return;
    }
    if (!(p->moveState & MOVE_FLAG_ON_ENTITY)) {
        p->identityBits.animState = PAS_KNUCKLES_GLIDE_DROP;
        Player_SetStandingHitbox(p);
        p->qWorldY += 0xFFFFFB00;
        p->moveState = (p->moveState | MOVE_FLAG_IN_AIR) & ~MOVE_FLAG_NO_PLAYER_BUMP;
        PlayerState_AssignHandler(p, PlayerKnuckles_StateDropFall);
        PlayerKnuckles_StateDropFall(p);
    }
}

void PlayerKnuckles_StateWallClimb(PlayerActor *p)
{
    PlayerKnuckles_UpdateWallClimb(p);
    if ((Player_EnforceStageBounds(p) << 0x10) == 0) {
        Player_MoveByVelocity(p);
        Player_LandOnObjectIfStanding(p);
    }
}

void PlayerKnuckles_StartClimbOverLedge(PlayerActor *p)
{
    PlayerDrawBlock *unusedPsi;
    s32 unusedValue;
    u32 newMoveState;

    p->identityBits.animState = PAS_KNUCKLES_WALL_CLIMB_OVER;
    newMoveState = p->moveState & ~MOVE_FLAG_NO_PLAYER_BUMP;
    p->moveState = newMoveState;
    if (newMoveState & 0x10000) {
        p->qWorldY += Q(p->spriteOffsetY);
    } else {
        p->qWorldY -= Q(p->spriteOffsetY);
    }
    p->bodyDraw->s.frameFlags &= ~0x4000;
    p->moveScratch.scratchBytes[0] = 0;
    PlayerState_AssignHandler(p, PlayerKnuckles_StateClimbOverLedge);
    PlayerKnuckles_StateClimbOverLedge(p);
}

void PlayerKnuckles_StartWallSpindash(PlayerActor *p)
{
    Player_ClearTransientState(p);
    p->moveState |= (MOVE_FLAG_SPINDASH_CHARGING | MOVE_FLAG_SPINNING);
    p->identityBits.animState = PAS_KNUCKLES_WALL_SPIN_DASH;
    Player_ResizeToCurledHitbox(p);
    p->qSpinRevSpeed = 0x200;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    p->qSpeedGround = 0;
    PlayerSfx_Start(p, SFX_SPIN_ATTACK);
    PlayerState_AssignHandler(p, PlayerKnuckles_StateWallSpinDash);
    PlayerKnuckles_StateWallSpinDash(p);
}

void PlayerKnuckles_StartWaterLookUp(PlayerActor *p)
{
    p->identityBits.animState = PAS_KNUCKLES_WATER_FLOAT_LOOK_UP;
    p->qSpeedGround = 0;
    p->qLookShiftY = 0;
    p->idleLookTimer = 0x28;
    PlayerState_AssignHandler(p, PlayerKnuckles_StateWaterFloatLookUp);
    PlayerKnuckles_StateWaterFloatLookUp(p);
}

void PlayerTag_StateKnucklesLaunched(PlayerActor *p)
{
    u32 moveFlags;

    if ((Player_EnforceStageBounds(p) << 0x10) == 0) {
        Player_ApplyGravity(p);
        Player_MoveByVelocity(p);
        Player_LevelAirRotation(p);
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);
        if (p->identityBits.animPattern != 1) {
            p->identityBits.animPattern = 1;
        }
        moveFlags = p->moveState;
        if (!(MOVE_FLAG_IN_AIR & moveFlags) || (p->stateFn != PlayerTag_StateKnucklesLaunched)) {
            p->moveState = moveFlags & ((u32)~(MOVE_FLAG_NO_PLAYER_BUMP | MOVE_FLAG_TAG_PAIRED));
            PlayerState_AssignHandler(p, Player_EnterRoll);
        }
    }
}

void PlayerKnuckles_EnterDrop(PlayerActor *p)
{
    p->identityBits.animState = PAS_KNUCKLES_GLIDE_DROP;
    Player_SetStandingHitbox(p);
    p->qWorldY -= Q(5);
    p->moveState = (p->moveState | MOVE_FLAG_IN_AIR) & ~MOVE_FLAG_NO_PLAYER_BUMP;
    PlayerState_AssignHandler(p, PlayerKnuckles_StateDropFall);
    PlayerKnuckles_StateDropFall(p);
}

void PlayerAmy_StartCrouchLeap(PlayerActor *p)
{
    Player_ClearTransientState(p);
    p->moveState |= MOVE_FLAG_IN_AIR;
    p->bodyDraw->s.frameFlags &= ~0x4000;
    Player_ResizeToStandingHitbox(p);
    p->identityBits.animState = PAS_AMY_LEAP;

    if (p->moveState & MOVE_FLAG_FACING_LEFT) {
        p->qSpeedAirX = -Q(4);
    } else {
        p->qSpeedAirX = +Q(4);
    }

    p->qSpeedAirY = -0x200;
    PlayerSfx_Start(p, SFX_AMY_CROUCH_LEAP);
    PlayerTag_AbortCharge(p);
    PlayerState_AssignHandler(p, PlayerAmy_StateCrouchLeap);
    PlayerAmy_StateCrouchLeap(p);
}

void PlayerAmy_StartAirDash(PlayerActor *p)
{
    Player_ClearTransientState(p);
    p->moveState |= MOVE_FLAG_IN_AIR;
    Player_ResizeToStandingHitbox(p);
    p->identityBits.animState = PAS_AMY_AIR_DASH;
    p->bodyDraw->s.frameFlags &= ~0x4000;

    if (p->moveState & MOVE_FLAG_FACING_LEFT) {
        p->qSpeedAirX = -Q(3);
    } else {
        p->qSpeedAirX = +Q(3);
    }

    p->qSpeedAirY = 0;
    p->moveScratch.scratchHalves[0] = 0x14;
    PlayerSfx_Start(p, SFX_AIR_DASH);
    PlayerState_AssignHandler(p, PlayerAmy_StateAirDash);
    PlayerAmy_StateAirDash(p);
}

void PlayerAmy_StartSlideAttack(PlayerActor *p)
{
    s32 qDiff;
    Player_ResizeToCurledHitbox(p);

    qDiff = Q(4);
    if (p->qSpeedAirX >= -Q(4) && p->qSpeedAirX <= +Q(4)) {
        if (p->moveState & MOVE_FLAG_FACING_LEFT) {
            p->qSpeedAirX = -Q(4);
        } else {
            p->qSpeedAirX = +Q(4);
        }
    }

    p->qSpeedAirY = 0;
    p->qSpeedGround = 0;
    p->moveState |= MOVE_FLAG_ATTACK_ACTION;
    p->identityBits.animState = PAS_AMY_SLIDE_ATTACK;
    PlayerSfx_Start(p, SFX_GROUND_SLIDE);
    PlayerTag_AbortCharge(p);
    PlayerState_AssignHandler(p, PlayerAmy_StateSlideAttack);
    PlayerAmy_StateSlideAttack(p);
}

void PlayerAmy_StateSpindash(PlayerActor *p)
{
    s16 chargeLevel;
    s32 releaseSpeed;
    s16 qSpindashVelocity;

    if (!(DPAD_DOWN & p->heldKeys)) {
        chargeLevel = I(p->qSpinRevSpeed);
        qSpindashVelocity = chargeLevel;
        if (chargeLevel > 8) {
            qSpindashVelocity = 8;
        }
        releaseSpeed = kPlayerSpindashLaunchSpeeds[qSpindashVelocity];
        if (p->moveState & MOVE_FLAG_FACING_LEFT) {
            releaseSpeed = -releaseSpeed;
        }
        p->qSpeedGround = releaseSpeed;
        PlayerState_AssignHandler(p, Player_EnterIdle);
        PlayerSfx_Start(p, SFX_SPIN_RELEASE);
    } else {
        qSpindashVelocity = p->qSpinRevSpeed;
        if (p->qSpinRevSpeed != 0) {
            qSpindashVelocity = qSpindashVelocity - (qSpindashVelocity >> 5);

            if (qSpindashVelocity <= 0) {
                qSpindashVelocity = 0;
            }
        }

        if (p->newKeys & gStageData.padLayout.keyJump) {
            qSpindashVelocity += Q(2);
            qSpindashVelocity = MAX(qSpindashVelocity, Q(8));
            p->identityBits.forceAnimRestart = 1;
            PlayerSfx_Start(p, SFX_AMY_SPINDASH_CHARGE);
        }
        p->qSpinRevSpeed = qSpindashVelocity;
    }
    if (p->moveState & MOVE_FLAG_IN_AIR) {
        if (!Player_EnforceStageBounds(p)) {
            Player_ApplyGravity(p);
            Player_MoveByVelocity(p);
            Player_CollideGroundWalls(p);
            Player_LevelAirRotation(p);
            Player_AirCollideTerrain(p);
            Player_LandOnObjectIfStanding(p);
        }
    } else {
        Player_ApplySlopeGravity(p);
        if (!Player_EnforceStageBounds(p)) {
            Player_GroundSpeedToVelocity(p);
            Player_MoveByVelocity(p);
            Player_CollideGroundWalls(p);
            Player_KeepGroundedOrFall(p);
            Player_SlipOnSteepSlope(p);
        }
    }
}

void PlayerAmy_StateHammerDropFall(PlayerActor *p)
{
    void (*unusedCallback)(PlayerActor *);

    if (!Player_EnforceStageBounds(p)) {
        Player_ApplyGravity(p);
        Player_MoveByVelocity(p);
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);
        if ((p->identityBits.animPattern == 0) && (p->bodyDraw->s.frameFlags & 0x4000)) {
            p->identityBits.animPattern = 1;
        }

        if ((p->stateFn == Player_EnterIdle) || (p->stateFn == Player_EnterTagChargedGround) || ((p->moveState & (MOVE_FLAG_ATTACK_REBOUND | MOVE_FLAG_ON_ENTITY | MOVE_FLAG_IN_AIR)) != 4)) {
            p->qSpeedAirY = -0x400;
            PlayerState_AssignHandler(p, PlayerAmy_StateHammerDropBounce);
            if (!(p->moveState & MOVE_FLAG_ATTACK_REBOUND)) {
                PlayerSfx_Start(p, SFX_GROUND_POUND_REBOUND);
            }
        }
    }
}

void PlayerAmy_StateAirHammer(PlayerActor *p)
{
    if (--p->moveScratch.scratchHalves[0] == 0) {
        p->moveState &= ~MOVE_FLAG_ATTACK_ACTION;
        PlayerState_AssignHandler(p, Player_EnterFall);
    }
    if (p->sfxTimer != 0) {
        if (--p->sfxTimer == 0) {
            PlayerSfx_Start(p, SFX_AMY_PIKO_PIKO_NEUTRAL_AIR);
        }
    }
    if (!Player_EnforceStageBounds(p)) {
        Player_ApplyGravity(p);
        Player_MoveByVelocity(p);
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);
    }
}

void PlayerAmy_StateAirHammerHop(PlayerActor *p)
{
    u16 unusedTimer;
    u8 unusedByteA;
    u8 unusedByteB;
    u8 *unusedPtr;

    if (--p->moveScratch.scratchHalves[0] == 0) {
        p->qSpeedAirY = -0x400;
        p->moveState &= ~MOVE_FLAG_ATTACK_ACTION;
        PlayerState_AssignHandler(p, Player_EnterFall);
    } else {
        if (p->sfxTimer != 0) {
            if (--p->sfxTimer == 0) {
                PlayerSfx_Start(p, SFX_AMY_PIKO_PIKO_NEUTRAL_AIR);
            }
        }
        if (!Player_EnforceStageBounds(p)) {
            Player_ApplyGravity(p);
            Player_MoveByVelocity(p);
            Player_AirCollideTerrain(p);
            Player_LandOnObjectIfStanding(p);
        }
    }
}

void PlayerAmy_StateAirPause(PlayerActor *p)
{
    s16 unusedSpeed;
    s16 unusedSpeedA;
    s16 unusedSpeedB;
    u16 unusedTimer;

    if (--p->moveScratch.scratchHalves[0] == 0) {
        if (p->moveState & MOVE_FLAG_UNDERWATER) {
            p->qSpeedAirY = -504;
        } else {
            p->qSpeedAirY = -936;
        }

        if (p->qSpeedAirX < -Q(3)) {
            p->qSpeedAirX = -0x300;
        } else if (p->qSpeedAirX > 0x300) {
            p->qSpeedAirX = 0x300;
        }

        PlayerState_AssignHandler(p, PlayerAmy_StateAirPauseLeap);
        return;
    }
    Player_AirCollideTerrain(p);
    Player_LandOnObjectIfStanding(p);
}

void PlayerAmy_StateHammerJump(PlayerActor *p)
{
    s16 unusedSpeed;
    u16 unusedTimer;

    if (--p->moveScratch.scratchHalves[0] == 1) {
        PlayerSfx_Start(p, SFX_AMY_PIKO_PIKO_NEUTRAL);
    }

    if (p->moveScratch.scratchHalves[0] == 0) {
        p->qSpeedAirY = -0x5B0;
        if (p->moveState & MOVE_FLAG_FACING_LEFT) {
            p->qSpeedAirX = -0x200;
        } else {
            p->qSpeedAirX = 0x200;
        }
        PlayerState_AssignHandler(p, Player_EnterFall);
    } else if (!Player_EnforceStageBounds(p)) {
        Player_ApplyGravity(p);
        Player_MoveByVelocity(p);
    }
}

void PlayerAmy_StateSlideAttack(PlayerActor *p)
{
    PlayerDrawBlock *psiBody;
    PlayerDrawBlock *psiBodyStopped;
    s16 unusedSpeedA;
    s16 unusedSpeedB;
    s16 unusedSpeedC;
    s16 unusedSpeedD;
    u16 unusedTimer;
    u32 unusedFlagsA;
    u32 unusedFlagsB;
    void (*nextCallback)(PlayerActor *);

    if (p->qSpeedAirX < 0) {
        p->qSpeedAirX += 0x10;
        if (p->qSpeedAirX > 0) {
            p->qSpeedAirX = 0;
        }
    } else if (p->qSpeedAirX > 0) {
        p->qSpeedAirX -= 0x10;
        if (p->qSpeedAirX < 0) {
            p->qSpeedAirX = 0;
        }
    }
    if (p->identityBits.animPattern == 0) {
        psiBody = p->bodyDraw;
        if (0x4000 & p->bodyDraw->s.frameFlags) {
            psiBody->s.frameFlags &= ~0x4000;
            p->identityBits.animPattern = 1;
        }
    }
    if (p->qSpeedAirX == 0) {
        if (!(p->moveState & MOVE_FLAG_IN_AIR)) {
            p->qSpeedAirY = 0;
            p->qSpeedAirX = 0;
            p->qSpeedGround = 0;
            psiBodyStopped = p->bodyDraw;
            psiBodyStopped->s.frameFlags &= ~0x4000;
            p->identityBits.animPattern = 2;
            nextCallback = PlayerAmy_StateSlideAttackEnd;
            goto block_16;
        }
        goto block_13;
    }
    if (p->moveState & MOVE_FLAG_IN_AIR) {
    block_13:
        if (!Player_EnforceStageBounds(p)) {
            Player_ApplyGravity(p);
            Player_MoveByVelocity(p);
            Player_LevelAirRotation(p);
            Player_AirCollideTerrain(p);
            Player_LandOnObjectIfStanding(p);
            if (!(p->moveState & MOVE_FLAG_IN_AIR)) {
                Player_SetCurledHitbox(p);
                p->identityBits.animState = PAS_AMY_SLIDE_ATTACK;
                nextCallback = PlayerAmy_StateSlideAttack;
            block_16:
                PlayerState_AssignHandler(p, nextCallback);
            }
        }
    } else if (!Player_EnforceStageBounds(p)) {
        Player_MoveByVelocity(p);
        if ((Player_FollowGroundChecked(p) << 0x10) != 0) {
            p->moveState = p->moveState | MOVE_FLAG_IN_AIR;
        } else {
            p->moveState = p->moveState & ~MOVE_FLAG_IN_AIR;
        }

        Player_SlipOnSteepSlope(p);
        Player_CollideGroundWalls(p);
    }
}

void PlayerAmy_StateFloat(PlayerActor *p)
{
    if (!(p->heldKeys & gStageData.padLayout.keyJump)) {
        p->identityBits.animPattern = 1;
        p->identityBits.forceAnimRestart = 1;
        PlayerState_AssignHandler(p, Player_EnterFall);
        return;
    }
    Player_ApplyAirSteering(p);
    p->qSpeedAirX = (s16)((s32)(p->qSpeedAirX * 0xF) >> 4);
    if ((s32)p->qSpeedAirY <= 0x7F) {
        p->qSpeedAirY = (u16)p->qSpeedAirY + 0x10;
    }
    if (!Player_EnforceStageBounds(p)) {
        Player_MoveByVelocity(p);
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);
    }
}

void PlayerAmy_StartSpindash(PlayerActor *p)
{
    Player_ResizeToCurledHitbox(p);
    p->identityBits.animState = PAS_AMY_SPIN_DASH;
    PlayerTag_AbortCharge(p);
    PlayerFx_SpawnSpindashDust(p);
    PlayerSfx_Start(p, SFX_AMY_SPINDASH_CHARGE);
    PlayerState_AssignHandler(p, PlayerAmy_StateSpindash);
    PlayerAmy_StateSpindash(p);
}

void PlayerAmy_StartGroundSlam(PlayerActor *p)
{
    PlayerDrawBlock *psiBody;

    Player_ClearTransientState(p);
    psiBody = p->bodyDraw;
    psiBody->s.frameFlags &= ~0x4000;
    Player_ResizeToStandingHitbox(p);
    p->qSpeedGround = 0;
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0;
    p->sfxTimer = 0x1E;
    p->moveState |= MOVE_FLAG_ATTACK_ACTION;
    p->identityBits.animState = PAS_AMY_BIG_HAMMER_ATTACK;
    PlayerState_AssignHandler(p, PlayerAmy_StateGroundSlam);
    PlayerAmy_StateGroundSlam(p);
}

void PlayerAmy_StartAirHammer(PlayerActor *p)
{
    PlayerDrawBlock *psiBody;

    Player_ClearTransientState(p);
    psiBody = p->bodyDraw;
    psiBody->s.frameFlags &= ~0x4000;
    Player_ResizeToStandingHitbox(p);
    p->moveState |= (MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_IN_AIR);
    p->identityBits.animState = PAS_AMY_AIR_HAMMER_SWING;
    p->moveScratch.scratchHalves[0] = 0x10;
    p->sfxTimer = 0xA;
    PlayerAmy_SpawnAirAttackHearts(p);
    PlayerState_AssignHandler(p, PlayerAmy_StateAirHammer);
    PlayerAmy_StateAirHammer(p);
}

void PlayerAmy_StartAirHammerHop(PlayerActor *p)
{
    PlayerDrawBlock *psiBody;

    Player_ClearTransientState(p);
    psiBody = p->bodyDraw;
    psiBody->s.frameFlags &= ~0x4000;
    Player_ResizeToStandingHitbox(p);
    p->moveState |= (MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_IN_AIR);
    p->identityBits.animState = PAS_AMY_AIR_HAMMER_BOUNCE;
    p->moveScratch.scratchHalves[0] = 0x10;
    p->sfxTimer = 0xA;
    PlayerAmy_SpawnAirPikoHearts(p);
    PlayerState_AssignHandler(p, PlayerAmy_StateAirHammerHop);
    PlayerAmy_StateAirHammerHop(p);
}

void PlayerAmy_StartHammerDrop(PlayerActor *p)
{
    PlayerDrawBlock *psiBody;

    Player_ClearTransientState(p);
    p->moveState |= (MOVE_FLAG_ATTACK_ACTION | MOVE_FLAG_IN_AIR);
    psiBody = p->bodyDraw;
    psiBody->s.frameFlags &= ~0x4000;
    Player_ResizeToStandingHitbox(p);
    p->qSpeedAirX = 0;
    p->qSpeedAirY = 0x100;
    p->moveScratch.scratchHalves[0] = 0xA;
    p->moveState |= MOVE_FLAG_ATTACK_ACTION;
    p->identityBits.animState = PAS_AMY_TRICK_DOWN;
    PlayerAmy_SpawnTrickHearts(p);
    PlayerState_AssignHandler(p, PlayerAmy_StateHammerDrop);
    PlayerAmy_StateHammerDrop(p);
}

void PlayerAmy_StartAirPause(PlayerActor *p)
{
    Player_ClearTransientState(p);
    Player_ResizeToStandingHitbox(p);
    p->qSpeedAirY = 0;
    p->qSpeedAirX = 0;
    p->rotation = 0;
    p->identityBits.animState = PAS_AMY_AIR_JUMP;
    p->identityBits.airActionPhase = 1;
    PlayerBoost_Cancel(p);
    p->moveScratch.scratchHalves[0] = 0x14;
    p->moveState |= MOVE_FLAG_IN_AIR;
    PlayerState_AssignHandler(p, PlayerAmy_StateAirPause);
    PlayerAmy_StateAirPause(p);
}

void PlayerAmy_StartHammerJump(PlayerActor *p)
{
    Player_ClearTransientState(p);
    p->moveState |= MOVE_FLAG_IN_AIR;
    Player_ResizeToStandingHitbox(p);
    p->qSpeedAirY = 0;
    p->identityBits.animState = PAS_AMY_HAMMER_JUMP;
    p->identityBits.airActionPhase = 1;
    PlayerBoost_Cancel(p);
    p->moveScratch.scratchHalves[0] = 4;
    PlayerAmy_SpawnDownAttackHearts(p);
    PlayerState_AssignHandler(p, PlayerAmy_StateHammerJump);
    PlayerAmy_StateHammerJump(p);
}

void PlayerAmy_StartFloat(PlayerActor *p)
{
    Player_ClearTransientState(p);
    Player_ResizeToStandingHitbox(p);
    p->qSpeedAirY = 0;
    p->identityBits.animState = PAS_AMY_SLOW_FALL;
    p->identityBits.airActionPhase = 1;
    PlayerBoost_Cancel(p);
    p->moveState |= (MOVE_FLAG_SPECIAL_LOCOMOTION | MOVE_FLAG_IN_AIR);
    PlayerState_AssignHandler(p, PlayerAmy_StateFloat);
    PlayerAmy_StateFloat(p);
}

void PlayerAmy_StateCrouchLeap(PlayerActor *p)
{
    if (p->newKeys & gStageData.padLayout.attack) {
        PlayerState_AssignHandler(p, PlayerAmy_StartSlideAttack);
        return;
    }
    if (!Player_EnforceStageBounds(p)) {
        Player_ApplyGravity(p);
        Player_MoveByVelocity(p);
        Player_LevelAirRotation(p);
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);
    }
}

void PlayerAmy_StateGroundSlam(PlayerActor *p)
{
    u8 unusedByteA;
    u8 unusedByteB;
    u8 *unusedPtr;

    if (p->sfxTimer != 0) {
        if (--p->sfxTimer == 0) {
            PlayerSfx_Start(p, SFX_AMY_GROUND_SLAM);
        }
    }
    if (!Player_EnforceStageBounds(p)) {
        Player_ApplyGravity(p);
        Player_CollideGroundWalls(p);
        if (p->bodyDraw->s.frameFlags & 0x4000) {
            PlayerState_AssignHandler(p, Player_EnterIdle);
        }
    }
}

void PlayerAmy_StateHammerDrop(PlayerActor *p)
{
    union _anonymous *unusedTimerSlot;

    p->moveScratch.scratchHalves[0]--;
    if (!Player_EnforceStageBounds(p)) {
        Player_CollideGroundWalls(p);
        Player_LevelAirRotation(p);
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);
        if ((p->identityBits.animPattern == 0) && (p->bodyDraw->s.frameFlags & 0x4000)) {
            p->identityBits.animPattern = 1;
            PlayerState_AssignHandler(p, PlayerAmy_StateHammerDropFall);
        }
    }
}

void PlayerAmy_StateHammerDropBounce(PlayerActor *p)
{
    if ((s32)p->qSpeedAirY > 0) {
        p->identityBits.animPattern = 2;
        p->moveState &= ((u32)~MOVE_FLAG_ATTACK_ACTION);
        PlayerState_AssignHandler(p, Player_EnterFall);
        return;
    }
    if (!Player_EnforceStageBounds(p)) {
        Player_ApplyGravity(p);
        Player_MoveByVelocity(p);
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);
    }
}

void PlayerAmy_StateAirPauseLeap(PlayerActor *p)
{
    if ((PlayerTag_HandleChargeInput(p) << 0x10) == 0) {
        if ((p->identityBits.animPattern == 0) && ((s32)p->qSpeedAirY >= 0)) {
            p->identityBits.animPattern = 1;
        }
        Player_ApplyAirSteering(p);
        if (!Player_EnforceStageBounds(p)) {
            Player_ApplyGravity(p);
            Player_MoveByVelocity(p);
            Player_LevelAirRotation(p);
            Player_AirCollideTerrain(p);
            Player_LandOnObjectIfStanding(p);
        }
    }
}

void PlayerAmy_StateAirDash(PlayerActor *p)
{
    p->moveScratch.scratchHalves[0] -= 1;
    if (!Player_EnforceStageBounds(p)) {
        Player_MoveByVelocity(p);
        Player_LevelAirRotation(p);
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);
        if ((s32)p->moveScratch.scratchHalves[0] <= 0) {
            PlayerState_AssignHandler(p, PlayerAmy_StateAirDashFall);
        }
    }
}

void PlayerAmy_StateAirDashFall(PlayerActor *p)
{
    Player_ApplyAirSteering(p);
    if (!Player_EnforceStageBounds(p)) {
        Player_ApplyGravity(p);
        Player_MoveByVelocity(p);
        Player_LevelAirRotation(p);
        Player_AirCollideTerrain(p);
        Player_LandOnObjectIfStanding(p);
        if (!(p->moveState & MOVE_FLAG_IN_AIR)) {
            PlayerState_AssignHandler(p, Player_EnterIdle);
        }
    }
}

void PlayerAmy_StateSlideAttackEnd(PlayerActor *p)
{
    if (p->bodyDraw->s.frameFlags & 0x4000) {
        PlayerState_AssignHandler(p, Player_EnterIdle);
    }
    Player_CollideGroundWalls(p);
}

void Cheese_RequestAction(s16 requestedAction, PlayerActor *p)
{
    CheeseFollower *unusedCheese;
    s8 facingLeft;
    CheeseFollower *cheese;

    if ((gStageData.cheeseTask != NULL) && (p != NULL)) {
        cheese = TASK_PAYLOAD(gStageData.cheeseTask);
        switch (requestedAction) {
            case 6:
                cheese->player = p;
                cheese->lenderPlayer = 0;
                Cheese_StartClearPose(p);
                break;

            case 7:
                cheese->player = p;
                cheese->lenderPlayer = 0;
                Cheese_StartBestClearPose(p);
                break;

            default:
                if (cheese->player != p) {
                    Cheese_TransferToPlayer(p);
                    return;
                }

                if ((cheese->action != requestedAction) && (cheese->action != 0xF)) {
                    switch (requestedAction) {
                        case 0:
                        case 1:
                        case 12:
                            Cheese_StartIdle(p);
                            break;
                        case 9:
                        case 10:
                        case 13:
                            Cheese_StartAttack(p);
                            break;
                        case 4:
                            Cheese_StartHolderHurt(p);
                            break;
                        case 5:
                            Cheese_StartAboveHolder(p);
                            break;
                    }
                    cheese->player = p;
                    cheese->action = requestedAction;
                    facingLeft = p->moveState & MOVE_FLAG_FACING_LEFT;
                    if (facingLeft != 0) {
                        cheese->holderFacingLeft = 1;
                    } else {
                        cheese->holderFacingLeft = facingLeft;
                    }
                    cheese->holderRotation = (u8)p->rotation;
                }
                break;
        }
    }
}

void Cheese_TransferToPlayer(PlayerActor *p)
{
    PlayerActor *prevHolder;
    TaskNode *t;
    s32 unusedValueA;
    s32 unusedValueB;
    u8 i;
    CheeseFollower *cheese;

    t = gStageData.cheeseTask;
    cheese = TASK_PAYLOAD(t);
    prevHolder = cheese->player;
    if ((prevHolder != p) && (p != NULL)) {
        if (p->identityBits.character == 1) {
            if (cheese->lenderPlayer != NULL) {
                prevHolder->cheeseLendTimer = 0;
            }
            cheese->lenderPlayer = NULL;
            cheese->player = p;
        } else {
            cheese->lenderPlayer = prevHolder;
            cheese->player = p;
        }

        if ((cheese->lenderPlayer != NULL) && (cheese->lenderPlayer->identityBits.inputSource == 5)) {
            PlayerActor *holder = cheese->player;
            if (holder->moveState & MOVE_FLAG_FACING_LEFT) {
                cheese->qWorldX = (cheese->player->qWorldX + Q(24));
            } else {
                cheese->qWorldX = (cheese->player->qWorldX - Q(24));
            }

            if (cheese->player->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                cheese->qWorldY = cheese->player->qWorldY + Q(24);
            } else {
                cheese->qWorldY = cheese->player->qWorldY - Q(24);
            }
        }
        cheese->action = 0xF;
        if (p->moveState & MOVE_FLAG_FACING_LEFT) {
            cheese->holderFacingLeft = 1;
        } else {
            cheese->holderFacingLeft = 0;
        }
        cheese->holderRotation = p->rotation;
        if (PLAY_MODE_IS_LINKED(ACTIVE_PLAY_MODE)) {
            for (i = 0; i < 4; i++) {
                if (&gPlayers[i] == p) {
                    break;
                }
            }
            if (i == gStageData.playerIndex) {
                MpSync_QueueOpponentChoiceEvent(i);
            }
        }

        t->entryFn = Cheese_TaskEnterHandOver;
    }
}

void Cheese_TaskInitFollower(void)
{
    CheeseFollower *cheese;
    SpriteInstanceHb2 *s;

    cheese = TASK_PAYLOAD(gRunningTask);
    cheese->qTargetX = (s32)(cheese->qWorldX + Q(24));
    cheese->qTargetY = (s32)(cheese->qWorldY - Q(24));
    cheese->spriteOffsetX = 0;
    cheese->spriteOffsetY = 0;
    cheese->qMoveSpeed = 0x100;
    cheese->moveState = 0;
    cheese->stateTimer = 0x3C;
    cheese->orbitPhase = 0;
    cheese->animIndex = 0;
    s = &cheese->s;
    if (PLAY_MODE_IS_SOLO_OR_COOP(ACTIVE_PLAY_MODE)) {
        s->tiles = OBJ_VRAM_FIXED_CHEESE;
    } else if (ACTIVE_PLAY_MODE == GAME_MODE_MP_MULTI_PACK) {
        s->tiles = OBJ_VRAM_FIXED_CHEESE_GAME_MODE_6;
    }
    s->frameFlags = 0x1000;
    s->animId = kCheeseSpriteAnimPairs[0][0];
    s->x = I(cheese->player->qWorldX);
    s->y = I(cheese->player->qWorldY);
    s->oamOrderBits = 0x540;
    s->qFrameTimer = 0;
    s->lastAnimId = -1;
    s->variant = kCheeseSpriteAnimPairs[0][1];
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->hitboxSlots[1].index = -1;
    gRunningTask->entryFn = Cheese_TaskSpawnFollow;
}

void Cheese_TaskEnterFollow(void)
{
    CheeseFollower *cheese = TASK_PAYLOAD(gRunningTask);
    SpriteInstanceHb2 *s;
    cheese->qTargetX = cheese->qWorldX;
    cheese->qTargetY = cheese->qWorldY;
    cheese->spriteOffsetX = 0;
    cheese->spriteOffsetY = 0;
    cheese->moveState = (u16)(0xFFF9 & cheese->moveState);
    cheese->action = 0;
    cheese->animIndex = 0;
    cheese->stateTimer = 0;

    s = &cheese->s;
    s->animId = kCheeseSpriteAnimPairs[0][0];
    s->variant = kCheeseSpriteAnimPairs[0][1];
    s->qFrameTimer = 0;
    s->lastAnimId = -1;
    s->lastVariantId = -1;
    s->hitboxSlots[0].index = -1;
    s->hitboxSlots[1].index = -1;
    gRunningTask->entryFn = Cheese_TaskFollow;
    Cheese_TaskFollow();
}

void Cheese_TaskFollow(void)
{
    CheeseFollower *cheese = TASK_PAYLOAD(gRunningTask);

    if (cheese->player->moveState & MOVE_FLAG_FACING_LEFT) {
        cheese->qTargetX = (s32)(cheese->player->qWorldX + Q(24));
    } else {
        cheese->qTargetX = (s32)(cheese->player->qWorldX - Q(24));
    }

    if (cheese->player->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
        cheese->qTargetY = (s32)(cheese->player->qWorldY + Q(24));
    } else {
        cheese->qTargetY = (s32)(cheese->player->qWorldY - Q(24));
    }

    if (cheese->player->qWorldX < (s32)cheese->qWorldX) {
        cheese->moveState |= 1;
    } else {
        cheese->moveState &= ~1;
    }

    Cheese_MoveTowardTarget(1);
    Cheese_UpdateSprite();
}

void Cheese_TaskEnterOrbit(void)
{
    CheeseFollower *cheese = TASK_PAYLOAD(gRunningTask);
    SpriteInstanceHb2 *s;

    cheese->qTargetX = cheese->qWorldX;
    cheese->qTargetY = cheese->qWorldY;
    cheese->spriteOffsetX = 0;
    cheese->spriteOffsetY = 0;
    cheese->moveState = (u16)((0xFFFB & cheese->moveState) | 2);
    cheese->action = 1;
    cheese->animIndex = 4;
    cheese->stateTimer = 0;

    s = &cheese->s;
    s->animId = kCheeseSpriteAnimPairs[4][0];
    s->variant = kCheeseSpriteAnimPairs[4][1];
    s->qFrameTimer = 0;
    s->lastAnimId = -1;
    s->lastVariantId = -1;
    s->hitboxSlots[0].index = -1;
    s->hitboxSlots[1].index = -1;
    gRunningTask->entryFn = Cheese_TaskOrbit;
    Cheese_TaskOrbit();
}

void Cheese_TaskOrbit(void)
{
    u32 theta;
    s32 v, v2;
    PlayerActor *player;
    CheeseFollower *cheese;
    s32 qX;

    cheese = TASK_PAYLOAD(gRunningTask);
    cheese->orbitPhase = (cheese->orbitPhase + 1) % 64u;
    theta = cheese->orbitPhase;
    player = cheese->player;

    cheese->qTargetX = (player->qWorldX + ((v = COS(theta *= 16)) >> 1));
    cheese->qTargetY = (player->qWorldY + ((v2 = SIN(theta)) >> 1));

    if (player->moveState & MOVE_FLAG_FACING_LEFT) {
        cheese->moveState |= 1;
    } else {
        cheese->moveState &= ~1;
    }
    Cheese_MoveTowardTarget(4);
    Cheese_UpdateSprite();
}

void Cheese_TaskEnterHandOver(void)
{
    CheeseFollower *cheese = TASK_PAYLOAD(gRunningTask);
    SpriteInstanceHb2 *s;

    cheese->qTargetX = cheese->qWorldX;
    cheese->qTargetY = cheese->qWorldY;
    cheese->spriteOffsetX = 0;
    cheese->spriteOffsetY = 0;
    cheese->moveState = (u16)((0xFFFD & cheese->moveState) | 4);
    cheese->action = 15;
    cheese->animIndex = 12;
    cheese->stateTimer = 30;

    s = &cheese->s;
    s->animId = kCheeseSpriteAnimPairs[12][0];
    s->variant = kCheeseSpriteAnimPairs[12][1];
    s->qFrameTimer = 0;
    s->lastAnimId = -1;
    s->lastVariantId = -1;
    s->hitboxSlots[0].index = -1;
    s->hitboxSlots[1].index = -1;
    gRunningTask->entryFn = Cheese_TaskHandOver;
}

void Cheese_TaskEnterHolderHurt(void)
{
    CheeseFollower *cheese = TASK_PAYLOAD(gRunningTask);
    s32 unusedValue;
    s16 animIndex;
    SpriteInstanceHb2 *s;
    PlayerActor *player;
    u16 anim;
    u16 variant;

    player = cheese->player;
    animIndex = 15 + (player->identityBits.character * 4);
    anim = kCheeseSpriteAnimPairs[animIndex][0];
    variant = kCheeseSpriteAnimPairs[animIndex][1];
    cheese->spriteOffsetX = 0;
    cheese->spriteOffsetY = 0;
    cheese->action = 4;
    if ((player->identityBits.character) != 1) {
        cheese->animIndex = animIndex;
    } else {
        cheese->animIndex = 6;
    }
    cheese->moveState &= 0xFFFD;
    cheese->stateTimer = 0x3C;
    s = &cheese->s;
    s->frameFlags = (s32)((s->frameFlags & 0x400) | 0x1000);
    s->animId = anim;
    s->variant = variant;
    s->qFrameTimer = 0;
    s->lastAnimId = 0xFFFF;
    s->lastVariantId = -1;
    s->hitboxSlots[0].index = -1;
    s->hitboxSlots[1].index = -1;
    gRunningTask->entryFn = Cheese_TaskHolderHurt;
}

void Cheese_TaskHolderHurt(void)
{
    CheeseFollower *cheese = TASK_PAYLOAD(gRunningTask);

    if (cheese->player->moveState & MOVE_FLAG_FACING_LEFT) {
        cheese->qTargetX = cheese->player->qWorldX + Q(24);
    } else {
        cheese->qTargetX = cheese->player->qWorldX - Q(24);
    }

    if (cheese->player->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
        cheese->qTargetY = cheese->player->qWorldY + Q(24);
    } else {
        cheese->qTargetY = cheese->player->qWorldY - Q(24);
    }

    Cheese_MoveTowardTarget(1);
    Cheese_UpdateSprite();
    if (--cheese->stateTimer == 0) {
        if (cheese->player->identityBits.character != CHARACTER_CREAM) {
            gRunningTask->entryFn = Cheese_TaskEnterLentFollow;
        } else if (cheese->player->moveState & MOVE_FLAG_DEAD) {
            cheese->stateTimer = 0x3C;
        } else if ((cheese->player->teamAbilities & 0x18) == 0x10) {
            gRunningTask->entryFn = Cheese_TaskEnterOrbit;
        } else {
            gRunningTask->entryFn = Cheese_TaskEnterFollow;
        }
    }
}

void Cheese_TaskEnterAboveHolder()
{
    CheeseFollower *cheese = TASK_PAYLOAD(gRunningTask);
    SpriteInstanceHb2 *s;
    u32 frameFlags;

    frameFlags = 0;
    cheese->qTargetX = cheese->player->qWorldX;
    if (cheese->player->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
        cheese->qTargetY = cheese->player->qWorldY + Q(16);
    } else {
        cheese->qTargetY = cheese->player->qWorldY - Q(16);
    }
    cheese->stateTimer = 0x18;
    cheese->spriteOffsetX = 0;
    cheese->spriteOffsetY = 0;
    cheese->action = 5;
    cheese->animIndex = 7;
    cheese->moveState &= 0xFFF9;
    s = &cheese->s;
    if (cheese->player->moveState & MOVE_FLAG_FACING_LEFT) {
        frameFlags = 0x400;
    }
    s->frameFlags = frameFlags;
    s->animId = kCheeseSpriteAnimPairs[0][0];
    s->variant = (u8)kCheeseSpriteAnimPairs[0][1];
    s->qFrameTimer = 0;
    s->lastAnimId = -1;
    s->lastVariantId = -1;
    s->hitboxSlots[0].index = -1;
    s->hitboxSlots[1].index = -1;
    gRunningTask->entryFn = Cheese_TaskApproachAboveHolder;
}

void Cheese_TaskApproachAboveHolder()
{
    CheeseFollower *cheese = TASK_PAYLOAD(gRunningTask);
    PlayerActor *player = cheese->player;

    cheese->qTargetX = player->qWorldX;
    if (player->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
        cheese->qTargetY = player->qWorldY + Q(12);
    } else {
        cheese->qTargetY = player->qWorldY - Q(12);
    }
    if (cheese->player->moveState & MOVE_FLAG_FACING_LEFT) {
        cheese->moveState |= 1;
    } else {
        cheese->moveState &= ~1;
    }

    if (cheese->stateTimer != 0) {
        cheese->stateTimer--;
        Cheese_MoveTowardTarget(4);
    } else {
        Cheese_MoveTowardTarget(6);
    }

    Cheese_UpdateSprite();

    if ((ABS(cheese->qTargetX - cheese->qWorldX) < (Q(4) - 1)) && (ABS(cheese->qTargetY - cheese->qWorldY) < (Q(5) - 1))) {
        cheese->s.animId = kCheeseSpriteAnimPairs[7][0];
        cheese->s.variant = kCheeseSpriteAnimPairs[7][1];
        gRunningTask->entryFn = Cheese_TaskAboveHolder;
    }

    if (cheese->player->identityBits.animState != PAS_CREAM_FLY_TIRED) {
        if ((cheese->player->teamAbilities & 0x18) == 0x10) {
            gRunningTask->entryFn = Cheese_TaskEnterOrbit;
        } else {
            gRunningTask->entryFn = Cheese_TaskEnterFollow;
        }
    }
}

void Cheese_TaskAboveHolder(void)
{
    CheeseFollower *cheese = TASK_PAYLOAD(gRunningTask);
    PlayerActor *player = cheese->player;

    cheese->qWorldX = player->qWorldX;

    if (player->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
        cheese->qWorldY = player->qWorldY + Q(12);
    } else {
        cheese->qWorldY = player->qWorldY - Q(12);
    }

    if (cheese->player->moveState & MOVE_FLAG_FACING_LEFT) {
        cheese->moveState |= 1;
    } else {
        cheese->moveState &= ~1;
    }

    Cheese_UpdateSprite();
    if (cheese->player->identityBits.animState != PAS_CREAM_FLY_TIRED) {
        if ((cheese->player->teamAbilities & 0x18) == 0x10) {
            gRunningTask->entryFn = Cheese_TaskEnterOrbit;
        } else {
            gRunningTask->entryFn = Cheese_TaskEnterFollow;
        }
    }
}

void Cheese_TaskEnterClearPose(void)
{
    CheeseFollower *cheese = TASK_PAYLOAD(gRunningTask);
    PlayerActor *player = cheese->player;
    SpriteInstanceHb2 *s;

    cheese->qTargetX = player->qWorldX;
    cheese->qTargetY = player->qWorldY;
    cheese->qWorldX = player->qWorldX;
    cheese->qWorldY = player->qWorldY;
    cheese->spriteOffsetX = 0;
    cheese->spriteOffsetY = 0;
    cheese->action = 4;
    cheese->animIndex = 9;
    cheese->moveState &= 0xFFF9;

    s = &cheese->s;
    s->frameFlags = 0x1000;
    s->animId = kCheeseSpriteAnimPairs[9][0];
    s->variant = kCheeseSpriteAnimPairs[9][1];
    s->qFrameTimer = 0;
    s->lastAnimId = -1;
    s->lastVariantId = -1;
    s->hitboxSlots[0].index = -1;
    s->hitboxSlots[1].index = -1;
    gRunningTask->entryFn = Cheese_TaskClearPose;
}

void Cheese_TaskEnterBestClearPose()
{
    CheeseFollower *cheese = TASK_PAYLOAD(gRunningTask);
    PlayerActor *player = cheese->player;
    SpriteInstanceHb2 *s;

    cheese->qTargetX = player->qWorldX;
    cheese->qTargetY = player->qWorldY;
    cheese->qWorldX = player->qWorldX;
    cheese->qWorldY = player->qWorldY;
    cheese->spriteOffsetX = 0;
    cheese->spriteOffsetY = 0;
    cheese->action = 4;
    cheese->animIndex = 0xA;
    cheese->moveState &= 0xFFF9;

    s = &cheese->s;
    s->frameFlags = 0x1000;
    s->animId = kCheeseSpriteAnimPairs[10][0];
    s->variant = kCheeseSpriteAnimPairs[10][1];
    s->qFrameTimer = 0;
    s->lastAnimId = -1;
    s->lastVariantId = -1;
    s->hitboxSlots[0].index = -1;
    s->hitboxSlots[1].index = -1;
    gRunningTask->entryFn = Cheese_TaskBestClearPose;
}

void Cheese_TaskEnterHomingAttack()
{
    CheeseFollower *cheese = TASK_PAYLOAD(gRunningTask);
    PlayerActor *player = cheese->player;
    SpriteInstanceHb2 *s;

    cheese->qTargetX = (s32)player->qFrontTargetX;
    cheese->qTargetY = (s32)player->qFrontTargetY;
    cheese->moveState |= 2;
    cheese->action = 9;
    cheese->animIndex = 2;
    cheese->stateTimer = 0x1E;

    s = &cheese->s;
    s->animId = kCheeseSpriteAnimPairs[2][0];
    s->variant = kCheeseSpriteAnimPairs[2][1];
    s->qFrameTimer = 0;
    s->lastAnimId = -1;
    s->lastVariantId = -1;
    s->hitboxSlots[0].index = -1;
    s->hitboxSlots[1].index = -1;
    PlayerSfx_Start(cheese->player, SFX_CREAM_CHEESE_ATTACK);
    gRunningTask->entryFn = Cheese_TaskHomingAttack;
}

void Cheese_TaskHomingAttack()
{
    CheeseFollower *cheese = TASK_PAYLOAD(gRunningTask);
    PlayerActor *player = cheese->player;

    if (player->frontTargetDistSq != -1U) {
        cheese->qTargetX = player->qFrontTargetX;
        cheese->qTargetY = player->qFrontTargetY;
    }
    if (cheese->qTargetX < cheese->qWorldX) {
        cheese->moveState |= 1;
    } else {
        cheese->moveState &= ~1;
    }

    Cheese_MoveTowardTarget(2);
    Cheese_UpdateSprite();

    if (--cheese->stateTimer == 0) {
        cheese->moveState &= 0xFFFD;
        if ((cheese->player->teamAbilities & 0x18) == 0x10) {
            gRunningTask->entryFn = Cheese_TaskEnterOrbit;
        } else {
            gRunningTask->entryFn = Cheese_TaskEnterFollow;
        }
    }
}

void Cheese_TaskEnterNoTargetFollow()
{
    CheeseFollower *cheese = TASK_PAYLOAD(gRunningTask);
    SpriteInstanceHb2 *s;

    cheese->moveState &= 0xFFFD;
    cheese->action = 0xB;
    cheese->animIndex = 3;
    cheese->stateTimer = 0x1E;

    s = &cheese->s;
    s->animId = kCheeseSpriteAnimPairs[3][0];
    s->variant = kCheeseSpriteAnimPairs[3][1];
    s->qFrameTimer = 0;
    s->lastAnimId = -1;
    s->lastVariantId = -1;
    s->hitboxSlots[0].index = -1;
    s->hitboxSlots[1].index = -1;
    gRunningTask->entryFn = Cheese_TaskNoTargetFollow;
}

void Cheese_TaskNoTargetFollow()
{
    CheeseFollower *cheese = TASK_PAYLOAD(gRunningTask);

    if (cheese->player->moveState & MOVE_FLAG_FACING_LEFT) {
        cheese->qTargetX = cheese->player->qWorldX + Q(24);
    } else {
        cheese->qTargetX = cheese->player->qWorldX - Q(24);
    }

    if (cheese->player->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
        cheese->qTargetY = cheese->player->qWorldY + Q(24);
    } else {
        cheese->qTargetY = cheese->player->qWorldY - Q(24);
    }

    if (cheese->player->qWorldX < cheese->qWorldX) {
        cheese->moveState |= 1;
    } else {
        cheese->moveState &= ~1;
    }

    Cheese_MoveTowardTarget(1);
    Cheese_UpdateSprite();

    if (--cheese->stateTimer == 0) {
        gRunningTask->entryFn = Cheese_TaskEnterFollow;
    }
}

void Cheese_TaskEnterNoTargetOrbit(void)
{
    CheeseFollower *cheese = TASK_PAYLOAD(gRunningTask);
    SpriteInstanceHb2 *s;

    cheese->moveState &= 0xFFFD;
    cheese->action = 0xB;
    cheese->animIndex = 3;
    cheese->stateTimer = 0x1E;

    s = &cheese->s;
    s->animId = kCheeseSpriteAnimPairs[3][0];
    s->variant = kCheeseSpriteAnimPairs[3][1];
    s->qFrameTimer = 0;
    s->lastAnimId = -1;
    s->lastVariantId = -1;
    s->hitboxSlots[0].index = -1;
    s->hitboxSlots[1].index = -1;
    gRunningTask->entryFn = Cheese_TaskNoTargetOrbit;
}

void Cheese_TaskNoTargetOrbit(void)
{
    CheeseFollower *cheese = TASK_PAYLOAD(gRunningTask);
    PlayerActor *player;
    s32 v, v2;
    u32 theta;
    s32 qX;

    //    cheese->unk1B = (cheese->unk1B + 1) % 64u;
    theta = cheese->orbitPhase;
    player = cheese->player;

    cheese->qTargetX = (player->qWorldX + ((v = COS(theta *= 16)) >> 1));
    cheese->qTargetY = (player->qWorldY + ((v2 = SIN(theta)) >> 1));

    if (player->moveState & MOVE_FLAG_FACING_LEFT) {
        cheese->moveState |= 1;
    } else {
        cheese->moveState &= ~1;
    }
    Cheese_MoveTowardTarget(1);
    Cheese_UpdateSprite();

    if (--cheese->stateTimer == 0) {
        gRunningTask->entryFn = Cheese_TaskEnterOrbit;
    }
}

void Cheese_TaskEnterStraightDash(void)
{
    CheeseFollower *cheese = TASK_PAYLOAD(gRunningTask);
    PlayerActor *player = cheese->player;
    SpriteInstanceHb2 *spr;
    s32 unusedValue;

    if (player->moveState & MOVE_FLAG_FACING_LEFT) {
        cheese->qTargetX = player->qWorldX - Q(24);
    } else {
        cheese->qTargetX = player->qWorldX + Q(24);
    }

    cheese->qTargetY = cheese->player->qWorldY;
    cheese->moveState |= 2;
    cheese->action = 9;
    cheese->animIndex = 8;
    cheese->stateTimer = 0xA;

    spr = &cheese->s;
    spr->animId = kCheeseSpriteAnimPairs[8][0];
    spr->variant = (u8)kCheeseSpriteAnimPairs[8][1];
    spr->qFrameTimer = 0;
    spr->lastAnimId = -1;
    spr->lastVariantId = -1;
    spr->hitboxSlots[0].index = -1;
    spr->hitboxSlots[1].index = -1;
    PlayerSfx_Start(cheese->player, SFX_CREAM_CHEESE_ATTACK);
    gRunningTask->entryFn = Cheese_TaskStraightDashAim;
}

void Cheese_TaskStraightDashAim()
{
    CheeseFollower *cheese = TASK_PAYLOAD(gRunningTask);

    if (cheese->player->moveState & MOVE_FLAG_FACING_LEFT) {
        cheese->moveState |= 1;
    } else {
        cheese->moveState &= ~1;
    }

    Cheese_MoveTowardTarget(2);
    Cheese_UpdateSprite();

    if (--cheese->stateTimer == 0) {
        cheese->stateTimer = 0xF;
        gRunningTask->entryFn = Cheese_TaskStraightDash;
    }
}

void Cheese_TaskStraightDash(void)
{
    CheeseFollower *cheese = TASK_PAYLOAD(gRunningTask);
    s32 unusedOffset;
    u16 unusedFlags;

    if (cheese->player->moveState & MOVE_FLAG_FACING_LEFT) {
        cheese->moveState |= 1;
    } else {
        cheese->moveState &= ~1;
    }

    Cheese_MoveTowardTarget(0);
    cheese->stateTimer -= 1;
    if (cheese->holderFacingLeft != 0) {
        cheese->qWorldX = cheese->player->qWorldX - ((0xF - cheese->stateTimer) * 0x600);
    } else {
        cheese->qWorldX = cheese->player->qWorldX + ((0xF - cheese->stateTimer) * 0x600);
    }

    Cheese_UpdateSprite();
    if (cheese->stateTimer == 0) {
        gRunningTask->entryFn = Cheese_TaskEnterFollow;
    }
}

void Cheese_TaskEnterSlopeDash(void)
{
    CheeseFollower *cheese = TASK_PAYLOAD(gRunningTask);
    SpriteInstanceHb2 *s;

    if (cheese->player->moveState & MOVE_FLAG_FACING_LEFT) {
        cheese->qTargetX = cheese->player->qWorldX - Q(24);
    } else {
        cheese->qTargetX = cheese->player->qWorldX + Q(24);
    }

    cheese->qTargetY = cheese->player->qWorldY;
    cheese->moveState |= 2;
    cheese->action = 9;
    cheese->animIndex = 8;
    cheese->stateTimer = 0xA;
    s = &cheese->s;
    s->animId = kCheeseSpriteAnimPairs[8][0];
    s->variant = (u8)kCheeseSpriteAnimPairs[8][1];
    s->qFrameTimer = 0;
    s->lastAnimId = -1;
    s->lastVariantId = -1;
    s->hitboxSlots[0].index = -1;
    s->hitboxSlots[1].index = -1;
    PlayerSfx_Start(cheese->player, SFX_CREAM_CHEESE_ATTACK);
    gRunningTask->entryFn = Cheese_TaskSlopeDashAim;
}

void Cheese_TaskSlopeDashAim()
{
    CheeseFollower *cheese = TASK_PAYLOAD(gRunningTask);

    if (cheese->player->moveState & MOVE_FLAG_FACING_LEFT) {
        cheese->moveState |= 1;
    } else {
        cheese->moveState &= ~1;
    }

    Cheese_MoveTowardTarget(2);
    Cheese_UpdateSprite();

    if (--cheese->stateTimer == 0) {
        cheese->qTargetX = (((COS(cheese->holderRotation * 4)) * 2) / 5) >> 2;
        cheese->qTargetY = (((SIN(cheese->holderRotation * 4)) * 2) / 5) >> 2;
        if (cheese->holderFacingLeft != 0) {
            cheese->qTargetX = -cheese->qTargetX;
            cheese->qTargetY = -cheese->qTargetY;
        }
        cheese->stateTimer = 0xF;
        gRunningTask->entryFn = Cheese_TaskSlopeDash;
    }
}

void Cheese_TaskSlopeDash(void)
{
    CheeseFollower *cheese = TASK_PAYLOAD(gRunningTask);

    if (cheese->player->moveState & MOVE_FLAG_FACING_LEFT) {
        cheese->moveState |= 1;
    } else {
        cheese->moveState &= ~1;
    }

    Cheese_MoveTowardTarget(0);
    cheese->stateTimer -= 1;
    cheese->qWorldX = cheese->player->qWorldX + (cheese->qTargetX * (15 - cheese->stateTimer));
    cheese->qWorldY = cheese->player->qWorldY + (cheese->qTargetY * (15 - cheese->stateTimer));
    Cheese_UpdateSprite();
    if (cheese->stateTimer == 0) {
        gRunningTask->entryFn = Cheese_TaskEnterFollow;
    }
}

void Cheese_TaskEnterLentFollow(void)
{
    CheeseFollower *cheese = TASK_PAYLOAD(gRunningTask);
    SpriteInstanceHb2 *s;
    u16 charIndex;
    u16 anim;
    u16 variant;

    charIndex = (cheese->player->identityBits.character * 4 + 0xD);
    anim = kCheeseSpriteAnimPairs[charIndex][0];
    variant = kCheeseSpriteAnimPairs[charIndex][1];

    cheese->qTargetX = cheese->qWorldX;
    cheese->qTargetY = cheese->qWorldY;
    cheese->spriteOffsetX = 0;
    cheese->spriteOffsetY = 0;
    cheese->moveState = (0xFFFD & cheese->moveState) | 4;
    cheese->action = 0;
    cheese->animIndex = (u8)charIndex;
    cheese->stateTimer = 0;

    s = &cheese->s;
    s->animId = anim;
    s->variant = variant;
    s->qFrameTimer = 0;
    s->lastAnimId = -1;
    s->lastVariantId = -1;
    s->hitboxSlots[0].index = -1;
    s->hitboxSlots[1].index = -1;
    gRunningTask->entryFn = Cheese_TaskLentFollow;
}

void Cheese_TaskLentFollow()
{
    CheeseFollower *cheese = TASK_PAYLOAD(gRunningTask);
    s16 *unusedPtrA;
    s16 *unusedPtrB;
    s16 unusedCount;
    s32 unusedValueA;
    s32 unusedValueB;
    u16 unusedFlags;

    if (cheese->player->moveState & MOVE_FLAG_FACING_LEFT) {
        cheese->qTargetX = cheese->player->qWorldX + Q(24);
    } else {
        cheese->qTargetX = cheese->player->qWorldX - Q(24);
    }

    if (cheese->player->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
        cheese->qTargetY = cheese->player->qWorldY + Q(24);
    } else {
        cheese->qTargetY = cheese->player->qWorldY - Q(24);
    }

    if (cheese->player->qWorldX < cheese->qWorldX) {
        cheese->moveState |= 1;
    } else {
        cheese->moveState &= ~1;
    }

    Cheese_MoveTowardTarget(1);
    Cheese_UpdateSprite();

    if (cheese->player->cheeseLendTimer != 0) {
        cheese->player->cheeseLendTimer--;
    }

    if (cheese->lenderPlayer->cheeseLendTimer != 0) {
        cheese->lenderPlayer->cheeseLendTimer--;
    }

    if (cheese->player->cheeseLendTimer == 0) {
        cheese->lenderPlayer->cheeseLendTimer = 0;
        cheese->moveState &= 0xFFFB;
        Cheese_TransferToPlayer(cheese->lenderPlayer);
    }
}

void Cheese_TaskEnterLentAttack()
{
    CheeseFollower *cheese = TASK_PAYLOAD(gRunningTask);
    AnimIndex anim;
    u16 variant;
    SpriteInstanceHb2 *s;
    s16 charIndex;

    if (cheese->player->frontTargetDistSq == -1U) {
        charIndex = (cheese->player->identityBits.character * 4 + 16);
        anim = kCheeseSpriteAnimPairs[charIndex][0];
        variant = kCheeseSpriteAnimPairs[charIndex][1];
        cheese->moveState &= 0xFFFD;
        cheese->action = 0xB;
        cheese->animIndex = (u8)charIndex;
        cheese->stateTimer = 0x1E;
        s = &cheese->s;
        s->animId = anim;
        s->variant = variant;
        s->qFrameTimer = 0;
        s->lastAnimId = -1;
        s->lastVariantId = -1;
        s->hitboxSlots[0].index = -1;
        s->hitboxSlots[1].index = -1;
        gRunningTask->entryFn = Cheese_TaskLentNoTarget;
    } else {
        charIndex = (cheese->player->identityBits.character * 4 + 14);
        anim = kCheeseSpriteAnimPairs[charIndex][0];
        variant = kCheeseSpriteAnimPairs[charIndex][1];
        cheese->qTargetX = cheese->player->qFrontTargetX;
        cheese->qTargetY = cheese->player->qFrontTargetY;
        cheese->moveState |= 2;
        cheese->action = 9;
        cheese->animIndex = (u8)charIndex;
        cheese->stateTimer = 0x1E;
        s = &cheese->s;
        s->animId = anim;
        s->variant = variant;
        s->qFrameTimer = 0;
        s->lastAnimId = -1;
        s->lastVariantId = -1;
        s->hitboxSlots[0].index = -1;
        s->hitboxSlots[1].index = -1;
        PlayerSfx_Start(cheese->player, SFX_CREAM_CHEESE_ATTACK);
        gRunningTask->entryFn = Cheese_TaskLentHomingAttack;
    }
}

void Cheese_TaskLentHomingAttack()
{
    CheeseFollower *cheese = TASK_PAYLOAD(gRunningTask);

    if (cheese->player->frontTargetDistSq != -1U) {
        cheese->qTargetX = cheese->player->qFrontTargetX;
        cheese->qTargetY = cheese->player->qFrontTargetY;
    }
    if (cheese->qTargetX < cheese->qWorldX) {
        cheese->moveState |= 1;
    } else {
        cheese->moveState &= ~1;
    }

    Cheese_MoveTowardTarget(2);
    Cheese_UpdateSprite();

    if (--cheese->stateTimer == 0) {
        cheese->moveState &= 0xFFFD;
        gRunningTask->entryFn = (void (*)())Cheese_TaskEnterLentFollow;
        return;
    }

    if (cheese->player->cheeseLendTimer != 0) {
        cheese->player->cheeseLendTimer--;
    }

    if (cheese->lenderPlayer->cheeseLendTimer != 0) {
        cheese->lenderPlayer->cheeseLendTimer--;
    }

    if (cheese->player->cheeseLendTimer == 0) {
        cheese->lenderPlayer->cheeseLendTimer = 0;
        cheese->moveState &= 0xFFF9;
        Cheese_TransferToPlayer(cheese->lenderPlayer);
    }
}

void Cheese_TaskEnterLentNoTarget(void)
{
    CheeseFollower *cheese = TASK_PAYLOAD(gRunningTask);
    AnimIndex anim;
    u16 variant;
    SpriteInstanceHb2 *s;
    s16 charIndex;

    charIndex = (cheese->player->identityBits.character * 4 + 16);
    anim = kCheeseSpriteAnimPairs[charIndex][0];
    variant = kCheeseSpriteAnimPairs[charIndex][1];
    cheese->moveState &= ~2;
    cheese->action = 11;
    cheese->animIndex = (u8)charIndex;
    cheese->stateTimer = 0x1E;
    s = &cheese->s;
    s->animId = anim;
    s->variant = variant;
    s->qFrameTimer = 0;
    s->lastAnimId = -1;
    s->lastVariantId = -1;
    s->hitboxSlots[0].index = -1;
    s->hitboxSlots[1].index = -1;
    gRunningTask->entryFn = Cheese_TaskLentNoTarget;
    Cheese_TaskLentNoTarget();
}

void Cheese_TaskLentNoTarget(void)
{
    CheeseFollower *cheese = TASK_PAYLOAD(gRunningTask);

    Cheese_MoveTowardTarget(1);
    Cheese_UpdateSprite();

    if (cheese->player->moveState & MOVE_FLAG_FACING_LEFT) {
        cheese->qTargetX = cheese->player->qWorldX + Q(24);
    } else {
        cheese->qTargetX = cheese->player->qWorldX - Q(24);
    }

    if (cheese->player->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
        cheese->qTargetY = cheese->player->qWorldY + Q(24);
    } else {
        cheese->qTargetY = cheese->player->qWorldY - Q(24);
    }

    if (cheese->player->qWorldX < cheese->qWorldX) {
        cheese->moveState = 1 | cheese->moveState;
    } else {
        cheese->moveState = 0xFFFE & cheese->moveState;
    }

    if (--cheese->stateTimer == 0) {
        gRunningTask->entryFn = Cheese_TaskEnterLentFollow;
        return;
    }

    if (cheese->player->cheeseLendTimer != 0) {
        cheese->player->cheeseLendTimer--;
    }

    if (cheese->lenderPlayer->cheeseLendTimer != 0) {
        cheese->lenderPlayer->cheeseLendTimer--;
    }

    if (cheese->player->cheeseLendTimer == 0) {
        cheese->lenderPlayer->cheeseLendTimer = 0;
        cheese->moveState &= 0xFFFB;
        Cheese_TransferToPlayer(cheese->lenderPlayer);
    }
}

// TODO: Fake-match!
void Cheese_MoveTowardTarget(s16 speedFactor)
{
    CheeseFollower *cheese = TASK_PAYLOAD(gRunningTask);
    s32 qSpeed;
    s16 rotation;
    s32 qWorldX2;
    s32 qWorldY2;
    s16 qStepX;
    s16 qStepY;

    s32 dx;
    s32 dy;
#ifndef NON_MATCHING
    register s32 v0 asm("r0");
#else
    s32 v0;
#endif

    qWorldX2 = cheese->qTargetX;
    qWorldY2 = cheese->qTargetY;
    rotation = 0;
    if ((gStageData.hudHidden) && (gStageData.act != ACT_SLOT_BONUS_CAPSULE) && (gStageData.act != ACT_SLOT_BONUS_ENEMIES) && (gStageData.stageState != STAGE_STATE_CUTSCENE)) {
        return;
    }

    dx = I(qWorldX2 - cheese->qWorldX);
    dy = I(qWorldY2 - cheese->qWorldY);
    if ((dx != 0) || (dy != 0)) {
        rotation = (u16)Sprite_CalcVectorAngle(dy, dx);
    }

    if (ABS(dx) > ABS(dy)) {
        v0 = dx;
    } else {
        v0 = dy;
    }
    qSpeed = (ABS(v0) << 5) * speedFactor;

    if (qSpeed > 0x7FFF) {
        qSpeed = 0x7FFF;
    } else {
        v0 = speedFactor << 7;
        qSpeed = MAX(v0, qSpeed);
    }
    cheese->qMoveSpeed = qSpeed;

    qStepX = FIXED_MUL_8(COS_AS_Q8(rotation), cheese->qMoveSpeed);
    cheese->qWorldX += qStepX;
    qStepY = FIXED_MUL_8(SIN_AS_Q8(rotation), cheese->qMoveSpeed);
    cheese->qWorldY += (s32)qStepY;
    if (qStepX < 0) {
        if (qWorldX2 > cheese->qWorldX) {
            cheese->qWorldX = qWorldX2;
        }
    } else {
        if (qWorldX2 < cheese->qWorldX) {
            cheese->qWorldX = qWorldX2;
        }
    }
    if (qStepY < 0) {
        if (qWorldY2 > (s32)cheese->qWorldY) {
            cheese->qWorldY = qWorldY2;
        }
    } else if (qWorldY2 < (s32)cheese->qWorldY) {
        cheese->qWorldY = qWorldY2;
    }

    if (cheese->player->moveState & MOVE_FLAG_DEAD) {
        if (cheese->lenderPlayer != NULL) {
            Cheese_RequestAction(0, cheese->lenderPlayer);
            return;
        }
        Cheese_RequestAction(4, cheese->player);
    }
}

void Cheese_UpdateSprite()
{
    CheeseFollower *cheese = TASK_PAYLOAD(gRunningTask);
    PlayerActor *player = cheese->player;
    SpriteInstanceHb2 *s = &cheese->s;
    s16 screenX, screenY;

    if (player->identityBits.inputSource == 0x5) {
        return;
    }

    screenX = I(cheese->qWorldX) - gCameraState.x;
    screenY = I(cheese->qWorldY) - gCameraState.y;

    s->x = screenX + cheese->spriteOffsetX;
    s->y = screenY + cheese->spriteOffsetY;
    s->oamOrderBits = player->bodyDraw->s.oamOrderBits + SPRITE_OAM_ORDER_BITS(1);

    s->frameFlags &= ~0x3000;
    s->frameFlags |= (player->bodyDraw->s.frameFlags & 0x3000);

    if (cheese->animIndex > 0xCU) {
        s->paletteSlot = player->bodyDraw->s.paletteSlot;
        s->frameFlags |= MOVE_FLAG_SPECIAL_LOCOMOTION;
    } else {
        s->paletteSlot = 0;
        s->frameFlags &= ~MOVE_FLAG_SPECIAL_LOCOMOTION;
    }

    if (cheese->moveState & 1) {
        FRAME_BIT_LOWER(s, X_FLIP);
    } else {
        FRAME_BIT_RAISE(s, X_FLIP);
    }

    if (cheese->player->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
        FRAME_BIT_RAISE(s, Y_FLIP);
    } else {
        FRAME_BIT_LOWER(s, Y_FLIP);
    }

    SpriteAnim_Step((SpriteInstance *)s);

    if ((cheese->player->stateFn == PlayerGimmick_StateFactoryRingWarp) || (cheese->player->stateFn == PlayerGimmick_StateActRingWarp)
        || ((gPlayers[cheese->player->identityBits.partnerIndex].stateFn == PlayerGimmick_StateFactoryRingWarp))
        || (gPlayers[cheese->player->identityBits.partnerIndex].stateFn == PlayerGimmick_StateActRingWarp)) {
        cheese->moveState |= 8;
    }
    if (!(cheese->moveState & CHEESE_MOVE_HIDDEN)) {
        SpriteDraw_Emit((SpriteInstance *)s);
    }
}

void Cheese_SpawnForCream(PlayerActor *p)
{
    CheeseFollower *cheese;

    if ((gStageData.cheeseTask == NULL) && (p->identityBits.character == CHARACTER_CREAM)) {
        gStageData.cheeseTask = Tasks_Spawn(Cheese_TaskInitFollower, sizeof(CheeseFollower), 0x3010U, 0U, Cheese_OnDestroy);
        cheese = TASK_PAYLOAD(gStageData.cheeseTask);
        cheese->qWorldX = p->qWorldX;
        cheese->qWorldY = p->qWorldY;
        cheese->player = p;
        cheese->lenderPlayer = NULL;
    }
}

void Cheese_OnDestroy(TaskNode *t) { gStageData.cheeseTask = NULL; }

void Cheese_StartIdle(PlayerActor *p)
{
    struct TaskNode *t = gStageData.cheeseTask;

    if (p->identityBits.character == CHARACTER_CREAM) {
        if ((p->teamAbilities & 0x18) != 0x10) {
            t->entryFn = Cheese_TaskEnterFollow;
        } else {
            t->entryFn = Cheese_TaskEnterOrbit;
        }
    } else {
        t->entryFn = Cheese_TaskEnterLentFollow;
    }
}

void Cheese_StartAttack(PlayerActor *p)
{
    struct TaskNode *t = gStageData.cheeseTask;

    if (p->identityBits.character == CHARACTER_CREAM) {
        if ((p->teamAbilities & 0x18) != 8) {
            if (p->frontTargetDistSq == -1U) {
                if ((p->teamAbilities & 0x18) != 0x10) {
                    t->entryFn = Cheese_TaskEnterNoTargetFollow;
                } else {
                    t->entryFn = Cheese_TaskEnterNoTargetOrbit;
                }
            } else {
                t->entryFn = Cheese_TaskEnterHomingAttack;
            }
        } else if (p->moveState & CMS_FOLLOWING) {
            t->entryFn = Cheese_TaskEnterStraightDash;
        } else {
            t->entryFn = Cheese_TaskEnterSlopeDash;
        }
    } else if (p->frontTargetDistSq == -1U) {
        t->entryFn = Cheese_TaskEnterLentNoTarget;
    } else {
        t->entryFn = Cheese_TaskEnterLentAttack;
    }
}

void Cheese_StartHolderHurt(PlayerActor *p) { gStageData.cheeseTask->entryFn = Cheese_TaskEnterHolderHurt; }

void Cheese_StartAboveHolder(PlayerActor *p) { gStageData.cheeseTask->entryFn = Cheese_TaskEnterAboveHolder; }

void Cheese_StartClearPose(PlayerActor *p) { gStageData.cheeseTask->entryFn = Cheese_TaskEnterClearPose; }

void Cheese_StartBestClearPose(PlayerActor *p) { gStageData.cheeseTask->entryFn = Cheese_TaskEnterBestClearPose; }

void Cheese_TaskSpawnFollow(void)
{
    CheeseFollower *cheese = TASK_PAYLOAD(gRunningTask);
    PlayerActor *player = cheese->player;
    s32 unusedValue;
    u8 unusedByte;
    void (*unusedCallback)();

    if (player->moveState & MOVE_FLAG_FACING_LEFT) {
        cheese->qTargetX = player->qWorldX + Q(24);
    } else {
        cheese->qTargetX = player->qWorldX - Q(24);
    }
    cheese->qTargetY = cheese->player->qWorldY - Q(24);
    Cheese_MoveTowardTarget(1);
    Cheese_UpdateSprite();

    if (--cheese->stateTimer == 0) {
        if ((cheese->player->teamAbilities & 0x18) == 0x10) {
            gRunningTask->entryFn = Cheese_TaskEnterOrbit;
        } else {
            gRunningTask->entryFn = Cheese_TaskEnterFollow;
        }
    }
}

void Cheese_TaskHandOver()
{
    CheeseFollower *cheese = TASK_PAYLOAD(gRunningTask);

    Cheese_MoveTowardTarget(0);

    if (--cheese->stateTimer == 0) {
        PlayerActor *player = cheese->player;
        struct TaskNode *taskCheese = gStageData.cheeseTask;

        if (player->identityBits.character == CHARACTER_CREAM) {
            if ((player->teamAbilities & 0x18) != 0x10) {
                taskCheese->entryFn = Cheese_TaskEnterFollow;
            } else {
                taskCheese->entryFn = Cheese_TaskEnterOrbit;
            }
        } else {
            taskCheese->entryFn = Cheese_TaskEnterLentFollow;
        }
    }

    Cheese_UpdateSprite();
}

void Cheese_TaskClearPose()
{
    CheeseFollower *cheese = TASK_PAYLOAD(gRunningTask);
    PlayerActor *player;
    s32 unusedValue;
    u16 unusedFlags;

    if (cheese->player->moveState & MOVE_FLAG_FACING_LEFT) {
        cheese->moveState |= CHEESE_MOVE_MIRRORED;
    } else {
        cheese->moveState &= ~CHEESE_MOVE_MIRRORED;
    }

    player = cheese->player;
    cheese->qTargetX = player->qWorldX;
    cheese->qTargetY = player->qWorldY;
    cheese->qWorldX = player->qWorldX;
    cheese->qWorldY = player->qWorldY;
    Cheese_UpdateSprite();
}

void Cheese_TaskBestClearPose()
{
    CheeseFollower *cheese = TASK_PAYLOAD(gRunningTask);
    PlayerActor *player;
    s32 unusedValue;

    if (cheese->player->moveState & MOVE_FLAG_FACING_LEFT) {
        cheese->moveState |= CHEESE_MOVE_MIRRORED;
    } else {
        cheese->moveState &= ~CHEESE_MOVE_MIRRORED;
    }

    player = cheese->player;
    cheese->qTargetX = player->qWorldX;
    cheese->qTargetY = player->qWorldY;
    cheese->qWorldX = player->qWorldX;
    cheese->qWorldY = player->qWorldY;
    Cheese_UpdateSprite();
}

bool32 Player_HitboxOverlapsSprite(SpriteInstance *s, s32 worldX, s32 worldY, s16 hbIndex, PlayerActor *p, s16 playerHbIndex)
{
    u8 playerBox[4];
    PlayerDrawBlock *psiBody;
    SpriteInstanceHb2 *sprPlayer;
    s32 playerWorldX, playerWorldY;

    psiBody = p->bodyDraw;
    sprPlayer = &psiBody->s;
    if (p->moveState & MOVE_FLAG_DEAD) {
        return 0U;
    }

    if (s->hitboxSlots[hbIndex].index == -1) {
        return 0U;
    }

    if (psiBody->s.hitboxSlots[playerHbIndex].index == -1) {
        return 0U;
    }

    if (playerHbIndex == 0) {
        playerBox[0] = -p->spriteOffsetX;
        playerBox[1] = -p->spriteOffsetY;
        playerBox[2] = +p->spriteOffsetX;
        playerBox[3] = +p->spriteOffsetY;
    } else {
        playerBox[0] = sprPlayer->hitboxSlots[playerHbIndex].bounds.xMin;
        playerBox[1] = sprPlayer->hitboxSlots[playerHbIndex].bounds.yMin;
        playerBox[2] = sprPlayer->hitboxSlots[playerHbIndex].bounds.xMax;
        playerBox[3] = sprPlayer->hitboxSlots[playerHbIndex].bounds.yMax;
    }

    playerWorldX = I(p->qWorldX);
    playerWorldY = I(p->qWorldY);
    if (p->identityBits.animState == PAS_HANG_FROM_PARTNER || p->identityBits.animState == PAS_HANG_FROM_PARTNER_TURN) {
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            playerWorldY -= 32;
        } else {
            playerWorldY += 32;
        }
    }

    if (DBOX_OVERLAP(worldX, worldY, s->hitboxSlots[hbIndex].bounds, playerWorldX, playerWorldY,
                     ((HitRect8) { playerBox[0], playerBox[1], playerBox[2], playerBox[3] }))) {
        return TRUE;
    }

    return FALSE;
}

u32 Player_GetSpriteHitboxContact(SpriteInstance *s, s32 worldX, s32 worldY, s16 spriteHbIndex, PlayerActor *p, s16 playerHbIndex, u8 allowRisingLanding)
{
    u8 playerBox[4];
    SpriteInstanceHb2 *sprBody = &p->bodyDraw->s;

    if ((p->moveState & MOVE_FLAG_DEAD) || (s->hitboxSlots[spriteHbIndex].index == -1) || (p->bodyDraw->s.hitboxSlots[playerHbIndex].index == -1)) {
        return 0U;
    }

    if (playerHbIndex == 0) {
        playerBox[0] = -p->spriteOffsetX;
        playerBox[1] = -p->spriteOffsetY;
        playerBox[2] = +p->spriteOffsetX;
        playerBox[3] = +p->spriteOffsetY;
    } else {
        playerBox[0] = sprBody->hitboxSlots[playerHbIndex].bounds.xMin;
        playerBox[1] = sprBody->hitboxSlots[playerHbIndex].bounds.yMin;
        playerBox[2] = sprBody->hitboxSlots[playerHbIndex].bounds.xMax;
        playerBox[3] = sprBody->hitboxSlots[playerHbIndex].bounds.yMax;
    }

    return Player_CalcHitboxContact(s, spriteHbIndex, worldX, worldY, (HitRect8 *)&playerBox, p, allowRisingLanding);
}

u32 Player_CollideSolidSprite(SpriteInstance *s, s32 worldX, s32 worldY, PlayerActor *p, u8 allowRisingLanding)
{
    u8 playerBox[4] = { -p->spriteOffsetX, -p->spriteOffsetY, +p->spriteOffsetX, +p->spriteOffsetY };
    s8 unusedByte;
    s32 wasStanding;
    u32 contact;
    u32 unusedFlags;

    wasStanding = 0;
    if ((s->hitboxSlots[0].index == -1) || (MOVE_FLAG_DEAD & p->moveState)) {
        return 0U;
    }
    if ((MOVE_FLAG_ON_ENTITY & p->moveState) && (p->touchedSprite == s)) {
        wasStanding = 1;
        p->moveState &= ~MOVE_FLAG_ON_ENTITY;
        p->moveState |= MOVE_FLAG_IN_AIR;
    }

    if (p->identityBits.animState == PAS_TAILS_FLY || p->identityBits.animState == PAS_TAILS_FLY_TURN || p->identityBits.animState == PAS_TAILS_FLY_TIRED || (p->identityBits.animState == PAS_CREAM_FLY)
        || (p->identityBits.animState == PAS_CREAM_FLY_TURN) || (p->identityBits.animState == PAS_CREAM_FLY_TIRED)) {
        allowRisingLanding = 1;
    }

    contact = Player_CalcHitboxContact(s, 0, worldX, worldY, (HitRect8 *)&playerBox, p, allowRisingLanding);
    if (contact != 0) {
        if (0x10000 & contact) {
            p->moveState |= MOVE_FLAG_ON_ENTITY;
            p->moveState &= ~MOVE_FLAG_IN_AIR;
            p->touchedSprite = s;
            if ((wasStanding == 0) && (s == NULL)) {
                p->qSpeedGround = p->qSpeedAirX;
            }
        }
    } else if (wasStanding != 0) {
        if (!(MOVE_FLAG_ON_ENTITY & p->moveState)) {
            p->moveState &= ~MOVE_FLAG_PUSHING;
            p->moveState |= MOVE_FLAG_IN_AIR;
            p->touchedSprite = 0;
        }
    }
    return contact;
}

u32 Player_CalcHitboxContact(SpriteInstance *s, s16 hbIndex, s32 worldX, s32 worldY, HitRect8 *playerBox, PlayerActor *p, u8 allowRisingLanding)
{
    s32 pushYBiased;
    s32 pushX;
    s32 midX;
    s32 midY;
    s32 playerX = I(p->qWorldX);
    s32 playerY = I(p->qWorldY);
    u32 contact = 0;
    if ((p->identityBits.animState == PAS_HANG_FROM_PARTNER) || (p->identityBits.animState == PAS_HANG_FROM_PARTNER_TURN)) {
        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
            playerY -= 32;
        } else {
            playerY += 32;
        }
    }
    if (DBOX_OVERLAP(worldX, worldY, s->hitboxSlots[hbIndex].bounds, playerX, playerY, (*playerBox))) {
        s32 centerX = ((s->hitboxSlots[hbIndex].bounds.xMin + s->hitboxSlots[hbIndex].bounds.xMax) >> 1) + worldX;
        midY = worldY + ((s->hitboxSlots[hbIndex].bounds.yMin + s->hitboxSlots[hbIndex].bounds.yMax) >> 1);
        if (centerX <= playerX) {
            pushX = (worldX + s->hitboxSlots[hbIndex].bounds.xMax) - (playerBox->xMin + playerX);
            contact |= 0x40000;
        } else {
            pushX = (worldX + s->hitboxSlots[hbIndex].bounds.xMin) - (playerBox->xMax + playerX);
            contact |= 0x80000;
        }
        if (midY > playerY) {
            midY = (worldY + s->hitboxSlots[hbIndex].bounds.yMin) - (playerY + playerBox->yMax);
            if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                pushYBiased = MIN(midY - 2, 0);
                contact |= 0x20000;
            } else {
                pushYBiased = MIN(midY + 5, 0);
                contact |= 0x10000;
            }
        } else {
            midY = (worldY + s->hitboxSlots[hbIndex].bounds.yMax) - (playerY + playerBox->yMin);
            if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                pushYBiased = MAX(midY - 5, 0);
                contact |= 0x10000;
            } else {
                pushYBiased = MAX(midY + 2, 0);
                contact |= 0x20000;
            }
        }
        if (ABS(pushX) < ABS(pushYBiased)) {
            contact &= 0xC0000;
        } else {
            contact &= 0x30000;
            if (contact & 0x10000) {
                if ((p->qSpeedAirY < 0) && (allowRisingLanding == 0)) {
                    return 0;
                }
                if ((!(p->moveState & MOVE_FLAG_IN_AIR)) && ((p->rotation + 0x20) & 0x40)) {
                    p->qSpeedGround = 0;
                }
            }
        }
        contact |= ((pushX << 8) & 0xFF00) | (midY & 0xFF);
        if (contact & 0xC0000) {
            if (!(contact & 0xFF00)) {
                contact &= 0xFFF300FF;
            }
        } else {
            contact &= 0xFFFF00FF;
        }
        if (!(contact & 0x30000)) {
            contact &= 0xFFFFFF00;
        }
    }

    return contact;
}

bool32 Player_HurtOnSpriteHitbox(SpriteInstance *s, s32 worldX, s32 worldY, s16 hbIndex, PlayerActor *p)
{
    PlayerDrawBlock *psiBody = p->bodyDraw; // r7
    SpriteInstanceHb2 *sprBody = &psiBody->s;
    s8 playerBox[4] = { -p->spriteOffsetX, -p->spriteOffsetY, +p->spriteOffsetX, +p->spriteOffsetY };
    s16 playerWorldX;
    s16 playerWorldY;

    if (EntitiesManager_IsPlayerOutOfLocalPlay(p) == 0) {
        if ((s->hitboxSlots[hbIndex].index != -1) && (sprBody->hitboxSlots[0].index != -1)) {
            playerWorldX = I(p->qWorldX);
            playerWorldY = I(p->qWorldY);
            if (p->identityBits.animState == PAS_HANG_FROM_PARTNER || p->identityBits.animState == PAS_HANG_FROM_PARTNER_TURN) {
                if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                    playerWorldY -= 32;
                } else {
                    playerWorldY += 32;
                }
            }

            if (DBOX_OVERLAP(worldX, worldY, s->hitboxSlots[hbIndex].bounds, playerWorldX, playerWorldY,
                             ((HitRect8) { playerBox[0], playerBox[1], playerBox[2], playerBox[3] }))) {
                Player_TakeDamage(p);
                return 1U;
            }
        }
    }

    return FALSE;
}

bool32 Player_AttackHitboxOverlapsSprite(SpriteInstance *s, s32 worldX, s32 worldY, s16 hbIndex, PlayerActor *p)
{
    PlayerDrawBlock *psiBody = p->bodyDraw; // r7
    SpriteInstanceHb2 *sprBody = &psiBody->s;
    s32 playerWorldX;
    s32 playerWorldY;

    if (!(p->moveState & MOVE_FLAG_DEAD)) {
        if ((s->hitboxSlots[hbIndex].index != -1) && (sprBody->hitboxSlots[1].index != -1)) {
            if (DBOX_OVERLAP(worldX, worldY, s->hitboxSlots[hbIndex].bounds, I(p->qWorldX), I(p->qWorldY), sprBody->hitboxSlots[1].bounds)) {
                return 1U;
            }
        }
    }

    return FALSE;
}

bool32 Player_HitboxesOverlapPlayer(PlayerActor *playerA, s16 hbIndexA, PlayerActor *playerB, s16 hbIndexB)
{
    u8 boxB[4];
    u8 boxA[4];
    PlayerDrawBlock *psiBodyA;
    PlayerDrawBlock *psiBodyB;
    SpriteInstanceHb2 *sprBodyA;
    SpriteInstanceHb2 *sprBodyB;

    psiBodyB = playerB->bodyDraw;
    sprBodyB = &psiBodyB->s;
    psiBodyA = playerA->bodyDraw;
    sprBodyA = &psiBodyA->s;
    if (playerB->moveState & MOVE_FLAG_DEAD) {
        return FALSE;
    }
    if (sprBodyA->hitboxSlots[hbIndexA].index == -1) {
        return FALSE;
    }

    if (psiBodyB->s.hitboxSlots[hbIndexB].index == -1) {
        return FALSE;
    }

    if (hbIndexB == 0) {
        boxB[0] = -playerB->spriteOffsetX;
        boxB[1] = -playerB->spriteOffsetY;
        boxB[2] = +playerB->spriteOffsetX;
        boxB[3] = +playerB->spriteOffsetY;
    } else {
        boxB[0] = sprBodyB->hitboxSlots[hbIndexB].bounds.xMin;
        boxB[1] = sprBodyB->hitboxSlots[hbIndexB].bounds.yMin;
        boxB[2] = sprBodyB->hitboxSlots[hbIndexB].bounds.xMax;
        boxB[3] = sprBodyB->hitboxSlots[hbIndexB].bounds.yMax;
    }

    if (hbIndexA == 0) {
        boxA[0] = -playerA->spriteOffsetX;
        boxA[1] = -playerA->spriteOffsetY;
        boxA[2] = +playerA->spriteOffsetX;
        boxA[3] = +playerA->spriteOffsetY;
    } else {
        boxA[0] = sprBodyA->hitboxSlots[hbIndexA].bounds.xMin;
        boxA[1] = sprBodyA->hitboxSlots[hbIndexA].bounds.yMin;
        boxA[2] = sprBodyA->hitboxSlots[hbIndexA].bounds.xMax;
        boxA[3] = sprBodyA->hitboxSlots[hbIndexA].bounds.yMax;
    }

    if (DBOX_OVERLAP(I(playerA->qWorldX), I(playerA->qWorldY), ((HitRect8) { boxA[0], boxA[1], boxA[2], boxA[3] }), I(playerB->qWorldX),
                     I(playerB->qWorldY), ((HitRect8) { boxB[0], boxB[1], boxB[2], boxB[3] }))) {
        return TRUE;
    }

    return FALSE;
}

s32 Player_CalcPlayerContact(PlayerActor *playerA, s16 hbIndexA, PlayerActor *playerB, s16 hbIndexB)
{
    s8 rectB[4];
    s8 rectA[4];
    SpriteInstanceHb2 *sprBodyA;
    SpriteInstanceHb2 *sprBodyB;
    s32 playerAWorldX;
    s32 playerBWorldX;
    s32 playerAWorldY;
    s32 playerBWorldY;
    s32 sideFlag;
    s32 dy;
    s32 dx;
    s32 result;
    s32 byteMaskFF00;

    sprBodyB = &playerB->bodyDraw->s;
    sprBodyA = &playerA->bodyDraw->s;
    result = 0;

    if (playerB->moveState & MOVE_FLAG_DEAD) {
        return result;
    }
    if (sprBodyA->hitboxSlots[hbIndexA].index == -1) {
        return result;
    }

    if (sprBodyB->hitboxSlots[hbIndexB].index == -1) {
        return result;
    }

    if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
        if (hbIndexB == 0) {
            rectB[0] = -playerB->spriteOffsetX;
            rectB[1] = -playerB->spriteOffsetY;
            rectB[2] = +playerB->spriteOffsetX;
            rectB[3] = +playerB->spriteOffsetY;
        } else {
            rectB[0] = sprBodyB->hitboxSlots[hbIndexB].bounds.xMin;
            rectB[1] = sprBodyB->hitboxSlots[hbIndexB].bounds.yMin;
            rectB[2] = sprBodyB->hitboxSlots[hbIndexB].bounds.xMax;
            rectB[3] = sprBodyB->hitboxSlots[hbIndexB].bounds.yMax;
        }

        if (hbIndexA != 0) {
            rectA[0] = sprBodyA->hitboxSlots[hbIndexA].bounds.xMin;
            rectA[1] = sprBodyA->hitboxSlots[hbIndexA].bounds.yMin;
            rectA[2] = sprBodyA->hitboxSlots[hbIndexA].bounds.xMax;
            rectA[3] = sprBodyA->hitboxSlots[hbIndexA].bounds.yMax;
        } else {
            rectA[0] = -playerA->spriteOffsetX;
            rectA[1] = -playerA->spriteOffsetY;
            rectA[2] = +playerA->spriteOffsetX;
            rectA[3] = +playerA->spriteOffsetY;
        }
    } else {
        rectB[0] = -playerB->spriteOffsetX;
        rectB[1] = -playerB->spriteOffsetY;
        rectB[2] = +playerB->spriteOffsetX;
        rectB[3] = +playerB->spriteOffsetY;

        rectA[0] = -playerA->spriteOffsetX;
        rectA[1] = -playerA->spriteOffsetY;
        rectA[2] = +playerA->spriteOffsetX;
        rectA[3] = +playerA->spriteOffsetY;
    }

    playerBWorldX = I(playerB->qWorldX);
    playerBWorldY = I(playerB->qWorldY);
    playerAWorldX = I(playerA->qWorldX);
    playerAWorldY = I(playerA->qWorldY);

    if (DBOX_OVERLAP(playerAWorldX, playerAWorldY, ((HitRect8) { rectA[0], rectA[1], rectA[2], rectA[3] }), playerBWorldX, playerBWorldY,
                     ((HitRect8) { rectB[0], rectB[1], rectB[2], rectB[3] }))) {
        s32 middleX = playerAWorldX + ((rectA[0] + rectA[2]) >> 1);
        s32 middleY = playerAWorldY + ((rectA[1] + rectA[3]) >> 1);
        if ((middleX) <= playerBWorldX) {
            dx = (playerAWorldX + rectA[2]) - (playerBWorldX + rectB[0]);
            sideFlag = 0x40000;
        } else {
            dx = (playerAWorldX + rectA[0]) - (playerBWorldX + rectB[2]);
            sideFlag = 0x80000;
        }
        result |= sideFlag;

        if (middleY > playerBWorldY) {
            dy = (rectA[1] + playerAWorldY) - (rectB[3] + playerBWorldY);
            if ((playerB->moveState & MOVE_FLAG_GRAVITY_FLIPPED)) {
                result = result | 0x20000;
            } else {
                result = result | 0x10000;
            }
        } else {
            dy = (rectA[3] + playerAWorldY) - (rectB[1] + playerBWorldY);
            if (playerB->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                result = result | 0x10000;
            } else {
                result = result | 0x20000;
            }
        }

        if (ABS(dx) < ABS(dy)) {
            result = (result & 0xC0000) | (((dx << 8) & (byteMaskFF00 = 0xFF00)) | (dy & 0xFF));
        } else {
            result = (result & 0x30000) | (((dx << 8) & (byteMaskFF00 = 0xFF00)) | (dy & 0xFF));
        }

        if (0xC0000 & result) {
#ifndef NON_MATCHING
            register s32 sideFlag asm("r0") = result;
#else
            sideFlag = result;
#endif
            sideFlag &= byteMaskFF00;
            if (!(sideFlag)) {
                result &= 0xFFF300FF;
            }
        } else {
            result &= 0xFFFF00FF;
        }
        if (0x30000 & result) {
            if (!(0xFF & result)) {
                result &= 0xFFFCFF00;
            }
        } else {
            result &= 0xFFFFFF00;
        }
    }
    return result;
}

void PlayerCollision_DetachFromSprite(SpriteInstance *s, PlayerActor *p)
{
    if (s->hitboxSlots[0].index != HITBOX_SLOT_EMPTY) {
        if (!(MOVE_FLAG_DEAD & p->moveState)) {
            if ((MOVE_FLAG_ON_ENTITY & p->moveState) && (p->touchedSprite == s)) {
                p->moveState &= ~MOVE_FLAG_ON_ENTITY;
                p->moveState |= MOVE_FLAG_IN_AIR;
                p->touchedSprite = NULL;
            }
        }
    }
}

void Player_InflictDamage(PlayerActor *p) { Player_TakeDamage(p); }
