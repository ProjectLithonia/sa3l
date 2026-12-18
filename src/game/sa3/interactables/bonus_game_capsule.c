#include <string.h> // memcpy
#include "global.h"
#include "core.h"
#include "flags.h"
#include "stage_entry.h"
#include "palette_filter.h"
#include "malloc_vram.h"
#include "trig.h"
#include "game/game_over.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#ifndef NON_MATCHING
// TODO: Fake-match (BonusCapsule_MeasurePlayerContact passes u32 hbIndex without s16 truncation;
// BonusCapsule_CollideSwitches passes u32 0 via r6 without u8 truncation)
#define Player_CalcHitboxContact sub_8020A58_hdr
#define Player_CollideSolidSprite sub_8020950_hdr
#include "game/shared/stage/player.h"
#undef Player_CalcHitboxContact
#undef Player_CollideSolidSprite
bool32 Player_CalcHitboxContact(SpriteInstance *s, u32 hbIndex, s32 worldX, s32 worldY, HitRect8 *param4, PlayerActor *p, u8 allowRisingLanding);
u32 Player_CollideSolidSprite(SpriteInstance *s, s32 worldX, s32 worldY, PlayerActor *p, u32 allowRisingLanding);
#else
#include "game/shared/stage/player.h"
#endif
#include "game/shared/stage/player_callbacks.h"
#include "game/shared/stage/terrain_collision.h"
#include "game/sa3/stage/stage.h"
#include "game/screen_fade.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"
#include "constants/zones.h"
#include "palette_filter.h"

#define CAPSULE_SWITCH_COUNT 5
#define CAPSULE_ANIMAL_COUNT  8

typedef struct {
    /* 0x00 */ u32 state;
    /* 0x04 */ u8 stateTimer;
    /* 0x05 */ s8 bouncesLeft;
    /* 0x06 */ s8 lifeFrames;
    /* 0x07 */ u8 pad07[0x1];
    /* 0x08 */ s16 qVelX;
    /* 0x0A */ s16 qVelY;
    /* 0x0C */ s32 qPosX;
    /* 0x10 */ s32 qPosY;
    /* 0x14 */ SpriteInstance s;
} BonusCapsuleSwitch; /* 0x3C */

typedef struct {
    /* 0x00 */ u16 x;
    /* 0x02 */ u16 y;
    /* 0x04 */ s16 framesLeft;
    /* 0x08 */ SpriteInstance s;
} PointsPopUpState; /* 0x30 */

typedef struct {
    /* 0x000 */ EntitySpawnRef base;
    /* 0x00C */ u8 phase;
    /* 0x00D */ u8 bannerTimer;
    /* 0x00E */ u8 activeSwitch;
    /* 0x00F */ u8 switchSpawnDelay;
    /* 0x010 */ s8 score; // score
    /* 0x011 */ s8 targetScore;
    /* 0x012 */ s8 displayedScore;
    /* 0x013 */ s8 scoreTickDelay;
    /* 0x014 */ u8 extraLivesLeft;
    /* 0x015 */ u8 lifeTickTimer;
    /* 0x016 */ s16 timer;
    /* 0x018 */ s16 phaseTimer;
    /* 0x01A */ u8 pad1A;
    /* 0x01C */ PointS32 playerProbe[SOLO_TEAM_SIZE]; // TODO: Not a pos?
    /* 0x02C */ u16 releaseTick;
    /* 0x02E */ u16 debrisFramesLeft;
    /* 0x030 */ s16 qDebrisVel[2][2];
    /* 0x038 */ s32 qDebrisPos[2][2];
    /* 0x048 */ s16 qAnimalVel[CAPSULE_ANIMAL_COUNT][2];
    /* 0x068 */ s32 qAnimalPos[CAPSULE_ANIMAL_COUNT][2];
    /* 0x0A8 */ SpriteRigNode *debrisRigLeft;
    /* 0x0AC */ SpriteRigNode *debrisRigRight;
    /* 0x0B0 */ SpriteInstance s;
    /* 0x0D8 */ u8 padD8[0x14];
    /* 0x0EC */ BonusCapsuleSwitch targetSwitches[CAPSULE_SWITCH_COUNT];
    /* 0x218 */ SpriteInstance sprClockDigits[21];
    /* 0x560 */ SpriteInstance sprScoreLabel;
    /* 0x588 */ SpriteInstance sprBanner;
    /* 0x5B0 */ SpriteInstance sprHudDigits[3];
    /* 0x628 */ SpriteInstance sprLifeIcons[5];
    /* 0x6F0 */ ScreenFadeState screenFade;
    /* 0x6FC */ s32 savedRandomSeed;
} BonusCapsuleState; /* 0x700 */

#ifndef NON_MATCHING
s32 BonusCapsule_MeasurePlayerContact(SpriteInstance *s, u32 param1, s32 worldX, s32 worldY, PlayerActor *p, s32 playerX);
#else
s32 BonusCapsule_MeasurePlayerContact(SpriteInstance *s, u8 param1, s32 worldX, s32 worldY, PlayerActor *p, s32 playerX);
#endif
void BonusCapsule_TaskIntro(void);
void BonusCapsule_TaskResultsSetup(void);
void BonusCapsule_ApplyIntroDistortion(s16);
void BonusCapsule_TaskCountdown(void);
void BonusCapsule_TaskPlaying(void);
void BonusCapsule_TaskTimeUp(void);
void BonusCapsule_TaskExitFailure(void);
void BonusCapsule_CollidePlayer(BonusCapsuleState *cap, PlayerActor *p, u8 param2);
u32 BonusCapsule_PickNextSwitch(BonusCapsuleState *cap);
void BonusCapsule_UpdateSwitchTimers(BonusCapsuleState *cap);
void BonusCapsule_InitBannerSprite(SpriteInstance *s);
void BonusCapsule_DisplayCapsule(void);
void BonusCapsule_DisplayDebris(void);
void BonusCapsule_DisplayHud(void);
void BonusCapsule_InitAnimals(BonusCapsuleState *cap, s16 worldX, s16 worldY);
void BonusCapsule_UpdateAnimals(void);
void BonusCapsule_DisplayAnimals(void);
void BonusCapsule_UpdateSwitchDebris(void);
void BonusCapsule_DisplaySwitchDebris(void);
void BonusCapsule_DisplayLifeCounter(void);
void BonusCapsule_TaskReleaseAnimals(void);
void BonusCapsule_InitCapsuleSprite(SpriteInstance *s);
void BonusCapsule_InitScoreLabelSprite(SpriteInstance *s);
void BonusCapsule_DisplayBanner(u32 param0);
void BonusCapsule_ScatterSwitches(BonusCapsuleState *cap);
void BonusCapsule_CollidePlayers(u32 param0);
void PointsPopUp_Create(s16 x, s16 y, u8 variant);
void PointsPopUp_TaskBobAndBlink(void);
void PointsPopUp_OnDestroy(struct TaskNode *);
void BonusCapsule_OnDestroy(struct TaskNode *);
void BonusCapsule_InitTimerDigitSprite(SpriteInstance *s, u8, void *tiles);
void BonusCapsule_InitSwitchSprite(SpriteInstance *s, u8 id, u32 frameFlags);

extern const TileLoadEntry kBonusCapsuleClockDigitTileLoads[21];

extern TileLoadEntry kBonusCapsuleZoneAnimalTileLoads[COURSE_ZONE_COUNT][3];
extern const u16 kBonusCapsuleSwitchCoords[5][2];

// const u8 kBonusCapsuleTargetScores[7] = {5, 8, 12, 15, 18, 22, 25};
extern const u8 kBonusCapsuleTargetScores[7];

// const u8 kBonusLifeIconVariants[5] = {
//     [PLAYABLE_SONIC] = 0,
//     [PLAYABLE_CREAM] = 4,
//     [PLAYABLE_TAILS] = 2,
//     [PLAYABLE_KNUCKLES] = 1,
//     [PLAYABLE_AMY] = 3
// };
extern const u8 kBonusLifeIconVariants[5];
extern const u16 kBonusCapsuleGoalDigitPositions[6][2][2];
extern const TileLoadEntry kBonusBannerTiles[7];
extern const u8 kBonusCapsuleDebrisTransform[0x4];
extern const u8 kBonusCapsuleUnusedTable[0x18]; // Unused?
extern const u8 kBonusTimerSecondDigits[61][2];
extern const u8 kBonusTimerFrameDigits[60][2];
extern const s16 kBonusGameFrameTotalsByCount[61];
extern const u16 kBonusTimerMinuteFrames[61];
// const s16 kBonusCapsuleAnimalVelX[CAPSULE_ANIMAL_COUNT] = {+Q(1.00), -Q(1.00), +Q(1.25), -Q(1.25), +Q(1.50), -Q(1.50), +Q(1.75), -Q(1.75) }; // Q_8_8
extern const s16 kBonusCapsuleAnimalVelX[CAPSULE_ANIMAL_COUNT]; // Q_8_8
// const s8 kBonusCapsuleDirSigns[2] = {+1, -1};
extern const s8 kBonusCapsuleDirSigns[2];

extern const SpriteRigNodeDef kBonusCapsuleDebrisLeftAnim[];
extern const SpriteRigNodeDef kBonusCapsuleDebrisLeftNodes[];
extern const SpriteRigNodeDef kBonusCapsuleDebrisRightAnim[];
extern const SpriteRigNodeDef kBonusCapsuleDebrisRightNodes[];

// (100.00%) https://decomp.me/scratch/aJb0e
void BonusCapsule_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(BonusCapsule_TaskIntro, sizeof(BonusCapsuleState), 0x2100, 0, BonusCapsule_OnDestroy);
    BonusCapsuleState *cap = TASK_PAYLOAD(t);
    SpriteInstance *s = &cap->s;
    ScreenFadeState *fade = &cap->screenFade;
    PlayerActor *p1, *p2;
    s32 worldY32;
    u8 i;
#ifndef NON_MATCHING
    register s32 seedSum asm("r3");
#else
    s32 seedSum;
#endif

    gStageData.bonusCapsuleScore = 0;

    cap->savedRandomSeed = gRngState;

    seedSum = gStageData.difficulty;
    seedSum += gStageData.zone;
    seedSum += gStageData.lives;
    seedSum += gPlayers[gStageData.playerIndex].identityBits.character;
    seedSum += gPlayers[gPlayers[gStageData.playerIndex].identityBits.partnerIndex].identityBits.character;

    gRngState = seedSum;

    cap->base.regionX = regionX;
    cap->base.regionY = regionY;
    cap->base.placement = me;

    cap->base.savedPlacementX = me->x;
    cap->base.id = id;
    cap->phase = 0;
    cap->playerProbe[0].x = 0;
    cap->playerProbe[0].y = 0;
    cap->playerProbe[1].x = 0;
    cap->playerProbe[1].y = 0;
    cap->activeSwitch = 0;
    cap->switchSpawnDelay = 1;
    cap->phaseTimer = 216;
    cap->score = 0;
    cap->displayedScore = 0;

    cap->targetScore = kBonusCapsuleTargetScores[gStageData.zone];
    cap->scoreTickDelay = 8;
    cap->timer = DURATION_FRAMES(0, 30);
    cap->bannerTimer = 60;
    cap->releaseTick = 0;
    cap->debrisFramesLeft = 60;

    cap->sprLifeIcons[0].tiles = NULL;
    cap->qDebrisVel[0][0] = -Q(1);
    cap->qDebrisVel[0][1] = -Q(6);
    cap->qDebrisVel[1][0] = +Q(1);
    cap->qDebrisVel[1][1] = -Q(6);

    fade->windowId = 0;
    fade->flags = FADE_OPT_BIT1;
    fade->level = Q(0);
    fade->speed = Q(0.5);
    fade->blendCtrlValue = (BLDCNT_TGT1_ALL | BLDCNT_EFFECT_DARKEN);
    fade->blendAlphaValue = 0;

    s->x = WORLD_FROM_REGION_TILE(me->x, regionX);
    worldY32 = WORLD_FROM_REGION_TILE(me->y, regionY);
    s->y = worldY32;

    cap->qDebrisPos[0][0] = Q(s->x);
    cap->qDebrisPos[0][1] = Q(s->y);
    cap->qDebrisPos[1][0] = Q(s->x);
    cap->qDebrisPos[1][1] = Q(s->y);

    MARK_PLACEMENT_SPAWNED(me);

    ScreenFade_ApplyRegisters(fade);

    BonusCapsule_InitCapsuleSprite(s);
    BonusCapsule_InitScoreLabelSprite(&cap->sprScoreLabel);
    BonusCapsule_InitBannerSprite(&cap->sprBanner);
    BonusCapsule_InitAnimals(cap, s->x, s->y);

    for (i = 0; i < (s32)ARRAY_COUNT(cap->sprClockDigits); i++) {
        BonusCapsule_InitTimerDigitSprite(&cap->sprClockDigits[i], i, cap->sprClockDigits[0].tiles);
    }

    for (i = 0; i < (s32)ARRAY_COUNT(cap->targetSwitches); i++) {
        u16 frameFlags;

        s = &cap->targetSwitches[i].s;
        cap->targetSwitches[i].state = 0;
        cap->targetSwitches[i].stateTimer = 0;

        frameFlags = 0;
        if (i > 2) {
            frameFlags = FRAME_BIT_FIELD(X_FLIP, 1);
        }
        BonusCapsule_InitSwitchSprite(s, i, frameFlags);
    }

    gCameraState.limitBottom = DISPLAY_HEIGHT;
    gCameraState.maxX = DISPLAY_WIDTH + 48; // TODO: Why + 48 ?
}

void BonusCapsule_OnDestroy(struct TaskNode *t)
{
    BonusCapsuleState *cap = TASK_PAYLOAD(t);
    void *tiles;
    u8 i;

    gRngState = cap->savedRandomSeed;
    tiles = cap->s.tiles;

    if (tiles != NULL) {
        VramHeap_Release(tiles);
    } else {
        SpriteRig_FreeNodes(&cap->debrisRigLeft, 1);
        SpriteRig_FreeNodes(&cap->debrisRigRight, 1);
    }

    for (i = 0; i < (s32)ARRAY_COUNT(cap->targetSwitches); i++) {
        VramHeap_Release(cap->targetSwitches[i].s.tiles);
    }

    VramHeap_Release(cap->sprClockDigits->tiles);
    VramHeap_Release(cap->sprHudDigits[0].tiles);
    VramHeap_Release(cap->sprBanner.tiles);

    if (cap->sprLifeIcons[0].tiles != NULL) {
        VramHeap_Release(cap->sprLifeIcons[0].tiles);
        VramHeap_Release(cap->sprLifeIcons[1].tiles);
        VramHeap_Release(cap->sprLifeIcons[2].tiles);
        VramHeap_Release(cap->sprLifeIcons[3].tiles);
        VramHeap_Release(cap->sprLifeIcons[4].tiles);
    }
}

void BonusCapsule_InitTimerDigitSprite(SpriteInstance *s, u8 i, void *inTiles)
{
    void *tiles;

    if (i == 0) {
        BonusCapsuleState *cap;
        tiles = VramHeap_Acquire(kBonusCapsuleClockDigitTileLoads[0].tileCount * ARRAY_COUNT(cap->sprClockDigits));
    } else {
        tiles = inTiles + i * (ANIM_TILE_BUDGET(ANIMATION_BONUS_UI_TIMER_DIGITS) * TILE_SIZE_4BPP);
    }

    s->tiles = tiles;
    s->animId = kBonusCapsuleClockDigitTileLoads[i].animId;
    s->variant = kBonusCapsuleClockDigitTileLoads[i].variant;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(6);
    s->scriptPos = 0;
    s->qFrameTimer = Q(0);
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 0);
}

void BonusCapsule_TaskResultsSetup(void)
{
    const SpriteRigNodeDef *debrisRightAnimDef = &kBonusCapsuleDebrisRightAnim[0];
    const SpriteRigNodeDef *debrisRightNodeDef = &kBonusCapsuleDebrisRightNodes[0];
    const SpriteRigNodeDef *debrisLeftAnimDef = &kBonusCapsuleDebrisLeftAnim[0];
    const SpriteRigNodeDef *debrisLeftNodeDef = &kBonusCapsuleDebrisLeftNodes[0];
    void *fixedTiles = (OBJ_VRAM0 + 0x2800);
    BonusCapsuleState *cap;
    SpriteInstance *s;
    PlayerActor *p1, *p2;
    u8 arr[PLAYABLE_COUNT];
    s32 kind;

    memcpy(arr, kBonusLifeIconVariants, sizeof(arr));
    cap = TASK_PAYLOAD(gRunningTask);

    kind = cap->phase;
    switch (kind) {
        case 0: {
            ; // Do nothing
        } break;

        case 2: {
            s = &cap->s;
            VramHeap_Release(s->tiles);
            s->tiles = NULL;
            cap->debrisRigLeft = SpriteRig_CreateNode(&debrisLeftNodeDef, 1);
            SpriteRig_BindAnimation(&cap->debrisRigLeft, 1, (void *)&debrisLeftAnimDef);
            SpriteRig_UpdateSprites(&cap->debrisRigLeft, 1);
        } break;

        case 3: {
            cap->debrisRigRight = SpriteRig_CreateNode(&debrisRightNodeDef, 1);
            SpriteRig_BindAnimation(&cap->debrisRigRight, 1, (void *)&debrisRightAnimDef);
            SpriteRig_UpdateSprites(&cap->debrisRigRight, 1);
        } break;

        case 1: {
            SpriteInstance *s;
            p1 = &gPlayers[gStageData.playerIndex];
            p2 = &gPlayers[p1->identityBits.partnerIndex];

            s = &cap->sprLifeIcons[0];
            cap->sprLifeIcons[0].tiles = fixedTiles;
            fixedTiles += ANIM_TILE_BUDGET(ANIMATION_LIFE_ICONS) * TILE_SIZE_4BPP;
            s->animId = ANIMATION_LIFE_ICONS;
            s->variant = arr[p1->identityBits.character];
            s->oamOrderBits = SPRITE_OAM_ORDER_BITS(0);
            s->scriptPos = 0;
            s->qFrameTimer = Q(0);
            s->lastVariantId = -1;
            s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
            s->paletteSlot = 0;
            s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
            s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 0);
            s->x = DISPLAY_CENTER_X - 25;
            s->y = DISPLAY_CENTER_Y - 2;
            SpriteAnim_Step(s);

            s = &cap->sprLifeIcons[1];
            s->tiles = fixedTiles;
            fixedTiles += ANIM_TILE_BUDGET(ANIMATION_LIFE_ICONS) * TILE_SIZE_4BPP;
            s->animId = ANIMATION_LIFE_ICONS;
            s->variant = arr[p2->identityBits.character];
            s->oamOrderBits = SPRITE_OAM_ORDER_BITS(1);
            s->scriptPos = 0;
            s->qFrameTimer = Q(0);
            s->lastVariantId = -1;
            s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
            s->paletteSlot = 0;
            s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
            s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 0);
            s->x = DISPLAY_CENTER_X - 15;
            s->y = DISPLAY_CENTER_Y - 2;
            SpriteAnim_Step(s);

            s = &cap->sprLifeIcons[2];
            s->tiles = fixedTiles;
            fixedTiles += ANIM_TILE_BUDGET_VARIANT(ANIMATION_BONUS_UI_X, 1) * TILE_SIZE_4BPP;
            s->animId = ANIMATION_BONUS_UI_X;
            s->variant = 1;
            s->oamOrderBits = SPRITE_OAM_ORDER_BITS(2);
            s->scriptPos = 0;
            s->qFrameTimer = Q(0);
            s->lastVariantId = -1;
            s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
            s->paletteSlot = 0;
            s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
            s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 0);
            s->x = DISPLAY_CENTER_X - 12;
            s->y = DISPLAY_CENTER_Y + 5;
            SpriteAnim_Step(s);

            s = &cap->sprLifeIcons[3];
            s->tiles = fixedTiles;
            fixedTiles += ANIM_TILE_BUDGET_VARIANT(ANIMATION_BONUS_UI_X, 0) * TILE_SIZE_4BPP;
            s->animId = ANIMATION_BONUS_UI_X;
            s->variant = 0;
            s->oamOrderBits = SPRITE_OAM_ORDER_BITS(1);
            s->scriptPos = 0;
            s->qFrameTimer = Q(0);
            s->lastVariantId = -1;
            s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
            s->paletteSlot = 0;
            s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
            s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 0);
            s->x = DISPLAY_CENTER_X + 18;
            s->y = DISPLAY_CENTER_Y + 6;
            SpriteAnim_Step(s);

            s = &cap->sprLifeIcons[4];
            s->tiles = fixedTiles;
            s->animId = ANIMATION_BONUS_UI_TIMER_DIGITS;
            s->variant = 0;
            s->oamOrderBits = SPRITE_OAM_ORDER_BITS(1);
            s->scriptPos = 0;
            s->qFrameTimer = Q(0);
            s->lastVariantId = -1;
            s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
            s->paletteSlot = 0;
            s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
            s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 0);
            s->x = DISPLAY_CENTER_X + 30;
            s->y = DISPLAY_CENTER_Y + 5;
            SpriteAnim_Step(s);

        } break;

        default: {
            s32 extraLives;
            if (cap->timer >= 900) {
                extraLives = 5;
            } else if (cap->timer >= 300) {
                extraLives = 2;
            } else {
                extraLives = 1;
            }

            StageStats_AddLivesSilently(extraLives);
            cap->extraLivesLeft = extraLives;

#ifdef APPLY_ORIGINAL_BUGFIXES
            // BUG: p1 and p2 get used but were not initialized originally!
            p1 = &gPlayers[gStageData.playerIndex];
            p2 = &gPlayers[p1->identityBits.partnerIndex];

            if ((p1->moveState & MOVE_FLAG_ON_ENTITY) && (p1->qWorldY < Q(129))) {
                p1->moveState &= ~MOVE_FLAG_ON_ENTITY;
            }

            // BUG: p2's movestate was checked/set, but
            //      the original condition checked p1's y-position
            if ((p2->moveState & MOVE_FLAG_ON_ENTITY) && (p2->qWorldY < Q(129))) {
                p2->moveState &= ~MOVE_FLAG_ON_ENTITY;
            }
#else
            if ((p1->moveState & MOVE_FLAG_ON_ENTITY) && (p1->qWorldY < Q(129))) {
                p1->moveState &= ~MOVE_FLAG_ON_ENTITY;
            }

            if ((p2->moveState & MOVE_FLAG_ON_ENTITY) && (p1->qWorldY < Q(129))) {
                p2->moveState &= ~MOVE_FLAG_ON_ENTITY;
            }
#endif

            gRunningTask->entryFn = BonusCapsule_TaskReleaseAnimals;

            StageAudio_PlaySong(SFX_CAPSULE_DESTROY);
        } break;
    }

    cap->phase++;

    BonusCapsule_UpdateAnimals();
    BonusCapsule_DisplayAnimals();
    BonusCapsule_UpdateSwitchDebris();
    BonusCapsule_DisplaySwitchDebris();
    BonusCapsule_DisplayHud();
}

void BonusCapsule_TaskFadeIn(void)
{
    BonusCapsuleState *cap = TASK_PAYLOAD(gRunningTask);
    u8 i;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = PLAYER_FROM_SLOT_B(i);

        p->moveState |= MOVE_FLAG_IGNORE_INPUT;
    }

    if (cap->phaseTimer != 0) {
        cap->phaseTimer--;
        ScreenFade_ApplyRegisters(&cap->screenFade);
    } else if (ScreenFade_Advance(&cap->screenFade) == FADE_STATE_DONE) {
        cap->phaseTimer = 216;
        gRunningTask->entryFn = BonusCapsule_TaskIntro;
    }

    BonusCapsule_CollidePlayers(0);
    BonusCapsule_UpdateSwitchTimers(cap);
    BonusCapsule_DisplayHud();
    BonusCapsule_DisplayCapsule();
}

void BonusCapsule_TaskIntro(void)
{
    BonusCapsuleState *cap;
    SpriteInstance *s;
    PlayerActor *p;
    u16 arr[6][2][2];
    s16 wipeProgress;
    s8 i;

    memcpy(arr, kBonusCapsuleGoalDigitPositions, sizeof(arr));

    cap = TASK_PAYLOAD(gRunningTask);

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = PLAYER_FROM_SLOT_B(i);

        p->moveState |= MOVE_FLAG_IGNORE_INPUT;
    }

    gDisplayControl |= DISPCNT_BG0_ON;

    gStageData.stageState = STAGE_STATE_INTRO;

    if (--cap->phaseTimer == 0) {
        gDisplayControl &= ~DISPCNT_BG0_ON;
        gCoreFlags &= ~SYS_FLAG_HBLANK_BUFFER_COPY;

        cap->phaseTimer = DURATION_FRAMES(0, 3);
        gRunningTask->entryFn = BonusCapsule_TaskCountdown;
    } else {
        s32 elapsed = 216 - cap->phaseTimer;

        if (elapsed <= 48) {
            u16 v = 216 - cap->phaseTimer;
            wipeProgress = v;
        } else if (cap->phaseTimer > 48) {
            s8 shakeOffsetY;
            u16 tens;
            u16 clampedTarget;
            u16 ones;

            if (elapsed < 59) {
                shakeOffsetY = (elapsed & 0x2) ? -2 : +2;
            } else {
                shakeOffsetY = 0;
            }

            wipeProgress = 48;
            clampedTarget = cap->targetScore;

            if (clampedTarget > 99) {
                clampedTarget = 99;
            }

            tens = (clampedTarget / 10);
            ones = clampedTarget - (tens * 10);

            if (tens != 0) {
                s = &cap->sprClockDigits[tens];

                s->x = arr[gStageData.language][0][0];
                s->y = arr[gStageData.language][0][1] + shakeOffsetY;
                s->frameFlags = 0;
                SpriteAnim_Step(s);
                SpriteDraw_Emit(s);

                s = &cap->sprClockDigits[ones];
                s->x = arr[gStageData.language][1][0];
                s->y = arr[gStageData.language][1][1] + shakeOffsetY;
                s->frameFlags = 0;
                SpriteAnim_Step(s);
                SpriteDraw_Emit(s);
            } else {
                s = &cap->sprClockDigits[ones];
                s->x = arr[gStageData.language][0][0] + 6;
                s->y = arr[gStageData.language][0][1] + shakeOffsetY;
                s->frameFlags = 0;
                SpriteAnim_Step(s);
                SpriteDraw_Emit(s);
            }
        } else {
            wipeProgress = cap->phaseTimer;
        }

        BonusCapsule_ApplyIntroDistortion(wipeProgress);
    }

    BonusCapsule_CollidePlayers(0);
    BonusCapsule_UpdateSwitchTimers(cap);
    BonusCapsule_DisplayHud();
    BonusCapsule_DisplayCapsule();
}

void BonusCapsule_ApplyIntroDistortion(s16 param0)
{
    s32 stage;
    s16 bandA;
    s16 bandB;
    s16 bandC;
    s16 bandD;
    s16 *offsets;
    s16 i;

    if (param0 < 16) {
        stage = 0;
        if (param0 < 2) {
            param0 = 2;
        }

        bandA = (param0 * 3) / 2u;
    } else if (param0 < 32) {
        stage = 1;

        bandA = 24;

        if (param0 < 17) {
            param0 = 17;
        }

        bandB = ((param0 - 16) * 9) / 4u;
    } else if (param0 < 49) {
        stage = 2;

        bandA = 24;

        bandB = 36;
        bandC = (param0 - 32) * 2;

        bandD = ((param0 - 32) * 15) / 4u;
    }

    gCoreFlags |= SYS_FLAG_HBLANK_BUFFER_COPY;

    gHBlankDmaDest = (void *)&REG_BG0VOFS;
    gHBlankDmaBytes = 2;

    offsets = (s16 *)gHBlankScrollFront;

    for (i = 0; i < DISPLAY_HEIGHT; i++) {
        *offsets++ = -i;
    }

    offsets = (s16 *)gHBlankScrollFront;
    offsets = (s16 *)((void *)offsets + (40 - bandA) * 2);

    for (i = 0; i < 4; i++) {
        *offsets++ = bandA - 24;
    }

    for (i = (40 - bandA); i < (bandA + 36); i++) {
        *offsets++ = (i % 4u) - (i - 16);
    }

    offsets = (s16 *)gHBlankScrollFront;
    offsets = (s16 *)((void *)offsets + (bandA * 2 + 72));

    for (i = 0; i < 4; i++) {
        *offsets++ = 23 - bandA;
    }

    if (stage != 0) {
        offsets = (s16 *)gHBlankScrollFront;
        offsets = (s16 *)((void *)offsets + (108 - bandB) * 2);

        for (i = 0; i < 4; i++) {
            *offsets++ = bandB - 35;
        }

        for (i = (108 - bandB); i < (bandB + 104); i++) {
            *offsets++ = (i % 4u) - (i - 72);
        }

        offsets = (s16 *)gHBlankScrollFront;
        offsets = (s16 *)((void *)offsets + (bandB * 2 + 208));

        for (i = 0; i < 4; i++) {
            *offsets++ = 35 - bandB;
        }

        if (stage != 1) {
            offsets = (s16 *)gHBlankScrollFront;
            offsets = (s16 *)((void *)offsets + (58 - bandC) * 2);

            for (i = (58 - bandC); i < 58; i++) {
                *offsets++ = bandC - 32;
            }

            offsets = (s16 *)gHBlankScrollFront;
            offsets = (s16 *)((void *)offsets + (138 - bandD) * 2);

            for (i = (138 - bandD); i < 138; i++) {
                *offsets++ = bandD - 60;
            }
        }
    }
}

void BonusCapsule_TaskCountdown(void)
{
    BonusCapsuleState *cap = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &cap->sprBanner;
    u8 i;

    if (--cap->phaseTimer == 0) {
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            PlayerActor *p = PLAYER_FROM_SLOT_B(i);
            p->moveState &= ~MOVE_FLAG_IGNORE_INPUT;
        }

        s->animId = kBonusBannerTiles[0].animId;
        s->variant = kBonusBannerTiles[0].variant;
        s->lastVariantId = -1;

        cap->bannerTimer = 128;

        gRunningTask->entryFn = BonusCapsule_TaskPlaying;
        cap->activeSwitch = BonusCapsule_PickNextSwitch(cap);
        BonusCapsule_TaskPlaying();

        gStageData.stageState = STAGE_STATE_PLAYING;
        gStageData.hudHidden = 1;

        return;
    } else if (cap->phaseTimer == 120) {
        // _0803A684+0x4
        cap->bannerTimer = 60;

        s->animId = kBonusBannerTiles[5].animId;
        s->variant = kBonusBannerTiles[5].variant;
        s->lastVariantId = -1;
    } else if (cap->phaseTimer == 60) {
        // _0803A69C+0x4
        cap->bannerTimer = 60;

        s->animId = kBonusBannerTiles[4].animId;
        s->variant = kBonusBannerTiles[4].variant;
        s->lastVariantId = -1;
    }

    BonusCapsule_DisplayBanner(1);
    BonusCapsule_CollidePlayers(0);
    BonusCapsule_UpdateSwitchTimers(cap);
    BonusCapsule_DisplayHud();
    BonusCapsule_DisplayCapsule();
}

void BonusCapsule_TaskPlaying(void)
{
    BonusCapsuleState *cap = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &cap->sprBanner;
    PlayerActor *p;
    ScreenFadeState *fade = &cap->screenFade;
    u8 i;
    u8 prevUnkD;

    cap->score = gStageData.bonusCapsuleScore;

    if ((cap->score >= cap->targetScore) || (--cap->timer == 0)) {
        cap->bannerTimer = 128;

        fade->flags = FADE_OPT_LIGHTEN;
        fade->level = Q(0);
        fade->blendCtrlValue = (BLDCNT_TGT1_ALL | BLDCNT_EFFECT_LIGHTEN);

        if (cap->timer == 0) {
            for (i = 0; i < SOLO_TEAM_SIZE; i++) {
                p = PLAYER_FROM_SLOT_B(i);
                p->moveState |= MOVE_FLAG_IGNORE_INPUT;
            }

            cap->phaseTimer = 30;

            if (gStageData.playerIndex != 0) {
                s->animId = kBonusBannerTiles[2].animId;
                s->variant = kBonusBannerTiles[2].variant;
                s->lastVariantId = -1;
            }

            BonusCapsule_CollidePlayers(1);
            BonusCapsule_UpdateSwitchTimers(cap);
            BonusCapsule_DisplayHud();
            BonusCapsule_DisplayCapsule();

            gRunningTask->entryFn = BonusCapsule_TaskTimeUp;
        } else {
            BonusCapsule_CollidePlayers(1);
            BonusCapsule_UpdateSwitchTimers(cap);
            BonusCapsule_DisplayHud();
            BonusCapsule_ScatterSwitches(cap);

            for (i = 0; i < SOLO_TEAM_SIZE; i++) {
                p = PLAYER_FROM_SLOT_B(i);
                p->moveState |= MOVE_FLAG_IGNORE_INPUT;
            }

            s->animId = kBonusBannerTiles[1].animId;
            s->variant = kBonusBannerTiles[1].variant;
            s->lastVariantId = -1;
            s->y = 60;

            cap->phaseTimer = 100;
            cap->phase = 0;

            gRunningTask->entryFn = BonusCapsule_TaskResultsSetup;
        }

        gStageData.stageState = STAGE_STATE_RESULTS;
    } else {
        u8 res = BonusCapsule_PickNextSwitch(cap);
        if (res != 0xFF) {
            cap->activeSwitch = res;
        }

        prevUnkD = cap->bannerTimer;

        BonusCapsule_DisplayBanner(0);

        if ((prevUnkD != 0) && (cap->bannerTimer == 0)) {
            gStageData.hudHidden = 0;
        }

        BonusCapsule_CollidePlayers(1);
        BonusCapsule_UpdateSwitchTimers(cap);
        BonusCapsule_DisplayHud();
        BonusCapsule_DisplayCapsule();

        gStageData.bonusCapsuleScore = cap->score;
    }
}

void BonusCapsule_TaskTimeUp(void)
{
    BonusCapsuleState *cap = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s;

    if ((gStageData.playerIndex == 0) && (cap->bannerTimer >= 96)) {
        s = &cap->sprBanner;

        cap->score = gStageData.bonusCapsuleScore;

        if (cap->score >= cap->targetScore) {
            BonusCapsule_CollidePlayers(1);
            BonusCapsule_UpdateSwitchTimers(cap);
            BonusCapsule_DisplayHud();
            BonusCapsule_ScatterSwitches(cap);

            s->animId = kBonusBannerTiles[1].animId;
            s->variant = kBonusBannerTiles[1].variant;
            s->lastVariantId = -1;
            s->y = 60;

            cap->phaseTimer = 100;

            gRunningTask->entryFn = BonusCapsule_TaskResultsSetup;

            return;
        } else {
            if (cap->bannerTimer == 96) {
                s->animId = kBonusBannerTiles[2].animId;
                s->variant = kBonusBannerTiles[2].variant;
                s->lastVariantId = -1;
            }

            gStageData.bonusCapsuleScore = cap->score;
        }
    }
    if (--cap->bannerTimer == 0) {
        // _0803A940
        cap->bannerTimer = 128;
        gRunningTask->entryFn = BonusCapsule_TaskExitFailure;
    }

    BonusCapsule_CollidePlayers(0);
    BonusCapsule_UpdateSwitchTimers(cap);
    BonusCapsule_DisplayHud();
    BonusCapsule_DisplayCapsule();
}

void BonusCapsule_TaskExitFailure(void)
{
    BonusCapsuleState *cap = TASK_PAYLOAD(gRunningTask);

    if (cap->bannerTimer == 1) {
        cap->bannerTimer = 2;

        if (cap->phaseTimer == 0) {
            if (ScreenFade_Advance(&cap->screenFade) != FADE_STATE_ACTIVE) {
                TASKS_DESTROY_EVERY();

                BG_UPDATE_QUEUE_STALL();
                gBgSpriteListCount = 0;
                VRAM_COPY_QUEUE_STALL();

                StageEntry_WarpToLevel(LEVEL_ID_OF(gStageData.zone, 2), 6);
                return;
            }
        } else {
            --cap->phaseTimer;
        }
    }

    BonusCapsule_DisplayBanner(1);
    BonusCapsule_CollidePlayers(0);
    BonusCapsule_UpdateSwitchTimers(cap);
    BonusCapsule_DisplayHud();
    BonusCapsule_DisplayCapsule();
}

void BonusCapsule_TaskExitSuccess(void)
{
    BonusCapsuleState *cap = TASK_PAYLOAD(gRunningTask);

    cap->releaseTick++;

    if (cap->bannerTimer == 1) {
        cap->bannerTimer = 2;

        if (cap->phaseTimer == 0) {
            if (ScreenFade_Advance(&cap->screenFade) != FADE_STATE_ACTIVE) {
                TASKS_DESTROY_EVERY();

                BG_UPDATE_QUEUE_STALL();
                gBgSpriteListCount = 0;
                VRAM_COPY_QUEUE_STALL();

                StageEntry_WarpToLevel(LEVEL_ID_OF(gStageData.zone, 2), 6);
                return;
            }
        } else {
            --cap->phaseTimer;
        }
    }

    BonusCapsule_DisplayLifeCounter();
    BonusCapsule_UpdateAnimals();
    BonusCapsule_DisplayAnimals();
    BonusCapsule_UpdateSwitchDebris();
    BonusCapsule_DisplaySwitchDebris();
    BonusCapsule_DisplayBanner(1);
    BonusCapsule_DisplayHud();
    BonusCapsule_DisplayDebris();
}

// (100.00%) https://decomp.me/scratch/LQxHe
void BonusCapsule_CollidePlayer(BonusCapsuleState *cap, PlayerActor *p, u8 pid)
{
    SpriteInstance *s = &cap->s;
    EntityPlacement *me = cap->base.placement;

    s32 worldX = WORLD_FROM_REGION_TILE(cap->base.savedPlacementX, cap->base.regionX);
    s32 worldY = WORLD_FROM_REGION_TILE(me->y, cap->base.regionY);
    u32 res[2];

    res[0] = BonusCapsule_MeasurePlayerContact(s, 0, worldX, worldY, p, cap->playerProbe[pid].x);
    res[1] = BonusCapsule_MeasurePlayerContact(s, 1, worldX, worldY, p, cap->playerProbe[pid].y);

    cap->playerProbe[pid].x = 0;
    cap->playerProbe[pid].y = 0;

    if (res[0] & 0x10000) {
        p->qWorldY += Q_8_8(res[0]);

        cap->playerProbe[pid].x = 1;

        p->moveState |= MOVE_FLAG_ON_ENTITY;
        p->moveState &= ~MOVE_FLAG_IN_AIR;
        p->touchedSprite = s;
    } else if (res[1] & 0x10000) {
        // _0803AB8A+0x8
        p->qWorldY += Q_8_8(res[1]);

        cap->playerProbe[pid].y = 1;

        p->moveState |= MOVE_FLAG_ON_ENTITY;
        p->moveState &= ~MOVE_FLAG_IN_AIR;
        p->touchedSprite = s;

        if (res[0] & 0x80000) {
            if (p->heldKeys & DPAD_RIGHT) {
                p->qWorldX += Q(1);
                p->moveState |= MOVE_FLAG_PUSHING;
            }
            // _0803ABD8
            p->qWorldX += (s16)(res[0] & 0xFF00);
            p->qSpeedGround = Q(0);
        } else if (res[0] & 0x40000) {
            // _0803ABF0

            if (p->heldKeys & DPAD_LEFT) {
                p->qWorldX -= Q(1);
                p->moveState |= MOVE_FLAG_PUSHING;
            }
            // _0803AC08

            p->qWorldX += (s16)(res[0] & 0xFF00);
            p->qSpeedGround = Q(0);
        }
    } else if (res[0] & 0x80000) {
        // _0803AC24+0xC

        if ((p->heldKeys & DPAD_RIGHT) && (p->touchedSprite == &cap->targetSwitches[1].s)) {
            p->qWorldX += Q(1);
            p->moveState |= MOVE_FLAG_PUSHING;
        }

        p->qWorldX += (s16)(res[0] & 0xFF00);
        p->qSpeedGround = Q(0);
    } else if (res[0] & 0x40000) {
        // _0803AC62+0xE
        if ((p->heldKeys & DPAD_LEFT) && (p->touchedSprite == &cap->targetSwitches[3].s)) {
            p->qWorldX -= Q(1);
            p->moveState |= MOVE_FLAG_PUSHING;
        }

        p->qWorldX += (s16)(res[0] & 0xFF00);
        p->qSpeedGround = Q(0);
    } else if (res[1] & 0x80000) {
        // _0803ACB4
        if (p->heldKeys & DPAD_RIGHT) {
            p->qWorldX += Q(1);
            p->moveState |= MOVE_FLAG_PUSHING;
        }
        // _0803ABD8
        p->qWorldX += (s16)(res[1] & 0xFF00);
        p->qSpeedGround = Q(0);
    } else if (res[1] & 0x40000) {
        // _0803ACEE

        if (p->heldKeys & DPAD_LEFT) {
            p->qWorldX -= Q(1);
            p->moveState |= MOVE_FLAG_PUSHING;
        }

        p->qWorldX += (s16)(res[1] & 0xFF00);
        p->qSpeedGround = Q(0);
    }
}

void BonusCapsule_CollideSwitches(BonusCapsuleState *cap, PlayerActor *p, u32 *arr, u32 param3)
{
    u8 i;

    for (i = 0; i < (s32)ARRAY_COUNT(kBonusCapsuleSwitchCoords); i++) {
        SpriteInstance *s = &cap->targetSwitches[i].s;
        u16 switchX = kBonusCapsuleSwitchCoords[i][0];
        u16 switchY = kBonusCapsuleSwitchCoords[i][1];
#ifndef NON_MATCHING
        // TODO: Fake-match (forces 0 into r6 before Player_AttackHitboxOverlapsSprite so cap spills to stack)
        register u32 r6_zero asm("r6") = 0;
        bool32 attackHit;
        u32 res;
        u8 switches_4;
        asm("" : "+r"(r6_zero));

        attackHit = Player_AttackHitboxOverlapsSprite(s, switchX, switchY, 0, p);
        res = Player_CollideSolidSprite(s, switchX, switchY, p, r6_zero);
#else
        bool32 attackHit = Player_AttackHitboxOverlapsSprite(s, switchX, switchY, 0, p);
        u32 res = Player_CollideSolidSprite(s, switchX, switchY, p, 0);
        u8 switches_4;
#endif

        if (i == 0) {
            if (res & 0xC0000) {
                if ((res & 0x80000) && (p->heldKeys & DPAD_RIGHT) && !(p->moveState & MOVE_FLAG_IN_AIR)) {
                    p->qWorldX += Q(1);
                    p->moveState |= MOVE_FLAG_PUSHING;
                } else if ((res & 0x40000) && (p->heldKeys & DPAD_LEFT) && !(p->moveState & MOVE_FLAG_IN_AIR)) {
                    p->qWorldX -= Q(1);
                    p->moveState |= MOVE_FLAG_PUSHING;
                }

                p->qWorldX += (s16)(res & 0xFF00);
                p->qSpeedGround = Q(0);
                p->qSpeedAirX = Q(0);
            }
        } else {
            if (res & 0x10000) {
                p->qWorldY += Q_8_8(res);
                p->moveState |= MOVE_FLAG_ON_ENTITY;
                p->moveState &= ~MOVE_FLAG_IN_AIR;
                p->touchedSprite = s;
                continue;
            }
        }

        if ((attackHit) && (cap->targetSwitches[i].state != 2) && (arr[i] == 0) && (param3 != 0)) {
            u32 hitScore;
            bool32 r5_b = FALSE;
            bool32 r6_b = FALSE;

            if ((p->identityBits.animState == PAS_SONIC_TRICK_DOWN) || (p->identityBits.animState == PAS_AMY_TRICK_DOWN) || (p->identityBits.animState == PAS_CREAM_TRICK_DOWN) || (p->identityBits.animState == PAS_KNUCKLES_DRILL_CLAW)) {
                r5_b = TRUE;
            }

            if (p->identityBits.animState == PAS_AMY_BIG_HAMMER_ATTACK) {
                r6_b = TRUE;
            }

            if (i == 0) {
                if (!r5_b && !r6_b) {
                    s32 speedY = p->qSpeedAirY;
                    hitScore = FALSE;
                    if ((speedY < 0) || (p->qWorldY >= Q(72))) {
                        goto check_r2;
                    }
                    goto hit_switch;
                }
                goto hit_switch;
            } else {
                hitScore = TRUE;
                if (r5_b) {
                    hitScore = FALSE;
                }
            }

        check_r2:
            if (hitScore) {
            hit_switch:
            if (cap->activeSwitch == i) {
                cap->switchSpawnDelay = 19;
                cap->activeSwitch = -1;

                // Switch-hit scores (1 - 3)
                switches_4 = cap->targetSwitches[i].stateTimer;
                hitScore = 3;
                if (switches_4 > 60) {
                    if (switches_4 <= 120) {
                        hitScore = 2;
                    } else {
                        hitScore = 1;
                    }
                }

                if (!(p->moveState & MOVE_FLAG_IGNORE_INPUT)) {
                    u32 sum = hitScore + (u8)cap->score;
                    cap->score = sum;
                }

                PointsPopUp_Create(((const s16 (*)[2])kBonusCapsuleSwitchCoords)[i][0],
                                  ((const s16 (*)[2])kBonusCapsuleSwitchCoords)[i][1], --hitScore);
            }

            arr[i] = 1;
            s->lastVariantId = -1;
            s->variant++;

            cap->targetSwitches[i].stateTimer = 0;
            cap->targetSwitches[i].state = 2;
            StageAudio_PlaySong(SFX_BONUS_CAPSULE_SWITCH);

            p->moveState &= ~MOVE_FLAG_SPINDASH_CHARGING;
            p->moveState |= MOVE_FLAG_IN_AIR;

            if (i == 0) {
                PlayerState_AssignHandler(p, PlayerGimmick_EnterCapsuleSwitchBounce);
                p->qSpeedAirY = -Q(2);
            } else if (i <= 2) {
                p->qSpeedGround = Q(0);
                p->qSpeedAirX = -Q(0.5);
            } else {
                p->qSpeedGround = Q(0);
                p->qSpeedAirX = +Q(0.5);
            }

            continue;
            }
        }
        if (res & 0x10000) {
            p->qWorldY += Q_8_8(res);
            p->moveState |= MOVE_FLAG_ON_ENTITY;
            p->moveState &= ~MOVE_FLAG_IN_AIR;

            p->touchedSprite = s;
        } else if (res & 0x80000) {
            if ((p->heldKeys & DPAD_RIGHT) && !(p->moveState & MOVE_FLAG_IN_AIR)) {
                p->qWorldX += Q(1);
                p->moveState |= MOVE_FLAG_PUSHING;
            }

            p->qWorldX += (s16)(res & 0xFF00);
            p->qSpeedGround = Q(0);
        } else if (res & 0x40000) {
            if ((p->heldKeys & DPAD_LEFT) && !(p->moveState & MOVE_FLAG_IN_AIR)) {
                p->qWorldX -= Q(1);
                p->moveState |= MOVE_FLAG_PUSHING;
            }

            p->qWorldX += (s16)(res & 0xFF00);
            p->qSpeedGround = Q(0);
        }
    }
}

u32 BonusCapsule_PickNextSwitch(BonusCapsuleState *cap)
{
    u32 switchId;
    BonusCapsuleSwitch *swit;
    SpriteInstance *s;

    if ((cap->switchSpawnDelay == 0) || (--cap->switchSpawnDelay != 0)) {
        return 0xFF;
    }

    switchId = LCG_NEXT_U32();
    switchId = (switchId >> 8) % 8u;

    switch (switchId) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4: {
            ;
        } break;

        case 5: {
            switchId = 0;
        } break;

        case 6: {
            switchId = 1;
        } break;

        case 7: {
            switchId = 2;
        } break;
    }

    swit = &cap->targetSwitches[switchId];
    s = &swit->s;
    s->lastVariantId = -1;
    s->animId = ANIMATION_BONUS_CAPSULE_SWITCH;
    s->variant = (switchId == 0) ? 0 : 11;
    swit->stateTimer = 0;
    swit->state = 1;

    return switchId;
}

// Unused, inline?
void BonusCapsule_SetActiveSwitch(BonusCapsuleState *cap, u8 i)
{
    BonusCapsuleSwitch *swit;
    SpriteInstance *s;

    if ((cap->activeSwitch == 0xFF) || i == cap->activeSwitch) {
        return;
    }

    swit = &cap->targetSwitches[cap->activeSwitch];
    s = &swit->s;

    swit->state = 0;
    swit->stateTimer = 0;

    s->animId = ANIMATION_BONUS_CAPSULE_SWITCH;
    s->variant = (cap->activeSwitch == 0) ? 9 : 20;
    s->lastVariantId = -1;
    SpriteAnim_Step(s);

    if (i != 0xFF) {
        swit = &cap->targetSwitches[i];
        s = &swit->s;

        swit->stateTimer = 0;
        swit->state = 1;

        s->animId = ANIMATION_BONUS_CAPSULE_SWITCH;
        s->variant = (i == 0) ? 0 : 11;
        s->lastVariantId = -1;

        SpriteAnim_Step(s);
    }

    cap->switchSpawnDelay = 0;
    cap->activeSwitch = i;
}

void BonusCapsule_UpdateSwitchTimers(BonusCapsuleState *cap)
{
    u8 i;

    for (i = 0; i < ARRAY_COUNT(cap->targetSwitches); i++) {
        BonusCapsuleSwitch *swit = &cap->targetSwitches[i];
        SpriteInstance *s = &swit->s;

        if (swit->state != 0) {
            if (swit->stateTimer < 255) {
                swit->stateTimer++;
            }

            if (swit->state == 2) {
                if (swit->stateTimer > 19) {
                    s->lastVariantId = -1;

                    s->animId = ANIMATION_BONUS_CAPSULE_SWITCH;
                    s->variant = (i == 0) ? 9 : 20;
                    swit->state = 0;
                    swit->stateTimer = 0;
                }
            } else if (swit->stateTimer == 60) {
                s->lastVariantId = -1;

                s->animId = ANIMATION_BONUS_CAPSULE_SWITCH;
                s->variant = (i == 0) ? 3 : 14;
            } else if (swit->stateTimer == 120) {
                s->lastVariantId = -1;

                s->animId = ANIMATION_BONUS_CAPSULE_SWITCH;
                s->variant = (i == 0) ? 6 : 17;
            }
        }
    }
}

void BonusCapsule_InitBannerSprite(SpriteInstance *s)
{
    s->tiles = VramHeap_Acquire(kBonusBannerTiles[0].tileCount);
    s->animId = kBonusBannerTiles[6].animId;
    s->variant = kBonusBannerTiles[6].variant;
    s->oamOrderBits = 0;
    s->scriptPos = 0;
    s->qFrameTimer = Q(0);
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->x = DISPLAY_CENTER_X;
    s->y = DISPLAY_CENTER_Y;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 0);
    SpriteAnim_Step(s);
}

void BonusCapsule_DisplayCapsule(void)
{
    BonusCapsuleState *cap = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &cap->s;
    EntityPlacement *me = cap->base.placement;
    s16 worldX, worldY;
    u8 i;

    worldX = WORLD_FROM_REGION_TILE(cap->base.savedPlacementX, cap->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, cap->base.regionY);

    s->x = worldX - gCameraState.x;
    s->y = worldY - gCameraState.y;
    SpriteAnim_Step(s);

    FRAME_BIT_RAISE(s, X_FLIP);
    SpriteDraw_Emit(s);

    FRAME_BIT_LOWER(s, X_FLIP);
    SpriteDraw_Emit(s);

    for (i = 0; i < ARRAY_COUNT(cap->targetSwitches); i++) {
        s = &cap->targetSwitches[i].s;
        s->x = kBonusCapsuleSwitchCoords[i][0] - gCameraState.x;
        s->y = kBonusCapsuleSwitchCoords[i][1] - gCameraState.y;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

// (100.00%) https://decomp.me/scratch/fR98n
void BonusCapsule_DisplayDebris(void)
{
    BonusCapsuleState *cap;
    u8 arr[4];
    PointS32 screenPos; // sp08
    u8 i;

    memcpy(arr, kBonusCapsuleDebrisTransform, sizeof(arr));

    cap = TASK_PAYLOAD(gRunningTask);

    if (cap->debrisFramesLeft != 0) {
#ifndef NON_MATCHING
        // TODO: Fake-match
        register u32 val asm("r1");
#else
        u32 val;
#endif
        // _0803B37E
        --cap->debrisFramesLeft;

        for (i = 0; i < 2; i++) {
            cap->qDebrisVel[i][1] += Q(0.25);
            cap->qDebrisPos[i][0] += cap->qDebrisVel[i][0];
            cap->qDebrisPos[i][1] += cap->qDebrisVel[i][1];

            val = cap->debrisFramesLeft;
            if ((val & 0x2) != 0) {
                if (i == 0) {
                    SpriteRig_AdvanceSmooth(&cap->debrisRigLeft, 1, 0);

                    screenPos.x = Q(I(cap->qDebrisPos[0][0]) - gCameraState.x);
                    screenPos.y = Q(I(cap->qDebrisPos[0][1]) - gCameraState.y);

#ifndef NON_MATCHING
                    SpriteRig_DrawTransformed(&cap->debrisRigLeft, 1, (void *)&screenPos, (void *)&arr, ({
                                    register s32 z asm("r0") = 0;
                                    z;
                                }));
#else
                    SpriteRig_DrawTransformed(&cap->debrisRigLeft, 1, (void *)&screenPos, (void *)&arr, 0);
#endif
                }
            } else {
                // _0803B444
                if (i == 1) {
                    SpriteRig_AdvanceSmooth(&cap->debrisRigRight, 1, 0);

                    screenPos.x = Q(I(cap->qDebrisPos[1][0]) - gCameraState.x);
                    screenPos.y = Q(I(cap->qDebrisPos[1][1]) - gCameraState.y);

#ifndef NON_MATCHING
                    SpriteRig_DrawTransformed(&cap->debrisRigRight, 1, (void *)&screenPos, (void *)&arr, ({
                                    register s32 z asm("r0") = 0;
                                    z;
                                }));
#else
                    SpriteRig_DrawTransformed(&cap->debrisRigRight, 1, (void *)&screenPos, (void *)&arr, 0);
#endif
                }
            }
        }
    }
}

// ShowSprites() ?
void BonusCapsule_DisplayHud(void)
{
    BonusCapsuleState *cap = TASK_PAYLOAD(gRunningTask);
    s32 seconds, minutes, secondsPerMinute, frames, timer;
    SpriteInstance *s;
    u8 i;

    timer = cap->timer;
    seconds = Div(timer, NOMINAL_FPS);
    minutes = Div(seconds, NOMINAL_FPS);
    secondsPerMinute = kBonusGameFrameTotalsByCount[minutes];
    seconds -= secondsPerMinute;
    frames = kBonusGameFrameTotalsByCount[seconds];

    timer -= frames;
    timer -= kBonusTimerMinuteFrames[minutes];

    s = &cap->sprClockDigits[ARRAY_COUNT(cap->sprClockDigits) - 1];

    s->x = 128;
    s->y = 22;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    s = &cap->sprClockDigits[kBonusTimerFrameDigits[timer][0]];
    s->x = 134;
    s->y = 18;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    s = &cap->sprClockDigits[kBonusTimerFrameDigits[timer][1]];
    s->x = 140;
    s->y = 18;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    if (kBonusTimerSecondDigits[seconds][0]) {
        s = &cap->sprClockDigits[kBonusTimerSecondDigits[seconds][0]];
        s->x = 112;
        s->y = 14;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }

    s = &cap->sprClockDigits[kBonusTimerSecondDigits[seconds][1]];
    s->x = 120;
    s->y = 14;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    s = &cap->sprScoreLabel;
    s->x = 200;
    s->y = 14;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    if (cap->displayedScore < cap->score && (--cap->scoreTickDelay == 0)) {
        cap->scoreTickDelay = 8;
        cap->displayedScore++;
    }

    for (i = 0; i < 2; i++) {
        u8 liftRaw;
        s8 liftY;
        s32 shownValue = (i != 0) ? cap->targetScore : cap->displayedScore;
        s32 tens, ones;

        if (shownValue > 99) {
            shownValue = 99;
        }

        liftRaw = ((i == 0) && (cap->scoreTickDelay != 8)) ? cap->scoreTickDelay >> 1 : 0;

        liftY = liftRaw;

        tens = shownValue / 10;

        shownValue -= tens * 10;

        if (tens != 0) {
            s = &cap->sprClockDigits[tens];
            s->x = (i != 0) ? 210 : 180;
            s->y = ((i != 0) ? 17 : 11) - liftY;
            SpriteAnim_Step(s);
            SpriteDraw_Emit(s);
        }

        s = &cap->sprClockDigits[shownValue];
        if ((tens == 0) && (i != 0)) {
            s->x = 210;
        } else {
            s->x = (i != 0) ? 220 : 190;
        }
        s->y = ((i != 0) ? 17 : 11) - liftY;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void BonusCapsule_InitAnimals(BonusCapsuleState *cap, s16 worldX, s16 worldY)
{
    u8 i;
    void *tiles;

    for (i = 0; i < CAPSULE_ANIMAL_COUNT; i++) {
        u8 i2;
        cap->qAnimalVel[i][0] = kBonusCapsuleAnimalVelX[i];
        cap->qAnimalVel[i][1] = (i != 0) ? -Q(4.75) : -Q(4.50);

        cap->qAnimalPos[i][0] = Q(worldX + ((i2 = i / 2), (((i & 1) == 0) ? -(i2 * 6) : (i2 * 6))));
        cap->qAnimalPos[i][1] = Q(worldY) + Q(23);
    }

    // NOTE: All animals have only 3 frames a 4 tiles.
    // TODO: Why does it allocate one extra frame's # of tiles?
    tiles = VramHeap_Acquire(4 * ANIM_TILE_BUDGET(ANIMATION_ANIMAL));

    for (i = 0; i < 3; i++) {
        SpriteInstance *s = &cap->sprHudDigits[i];

        s->tiles = tiles;
        tiles += ANIM_TILE_BUDGET(ANIMATION_ANIMAL) * TILE_SIZE_4BPP;

        s->animId = kBonusCapsuleZoneAnimalTileLoads[gStageData.zone][i].animId;
        s->variant = kBonusCapsuleZoneAnimalTileLoads[gStageData.zone][i].variant;
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(2);
        s->scriptPos = 0;
        s->qFrameTimer = Q(0);
        s->lastVariantId = -1;
        s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
        s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 0);
        SpriteAnim_Step(s);
    }
}

void BonusCapsule_UpdateAnimals(void)
{
    BonusCapsuleState *cap = TASK_PAYLOAD(gRunningTask);
    u32 maximum = ((cap->releaseTick / 4) <= 7) ? (u8)(cap->releaseTick / 4) : CAPSULE_ANIMAL_COUNT;
    u8 i;
    s32 res;

    for (i = 0; i < maximum; i++) {
        cap->qAnimalVel[i][1] += Q(0.25);
        cap->qAnimalPos[i][0] += cap->qAnimalVel[i][0];
        cap->qAnimalPos[i][1] += cap->qAnimalVel[i][1];

        res = Terrain_MeasureTileDistance(I(cap->qAnimalPos[i][1]), I(cap->qAnimalPos[i][0]), 1, +8, Terrain_ProbeTileAlongY);

        if ((res < 0) && (cap->qAnimalVel[i][1] > 0)) {
            cap->qAnimalPos[i][1] += Q(res);

            if (cap->qAnimalPos[i][0] > Q(200)) {
                if (cap->qAnimalVel[i][0] > 0) {
                    cap->qAnimalVel[i][0] *= -1;
                }
            } else if (cap->qAnimalPos[i][0] < Q(80)) {
                if (cap->qAnimalVel[i][0] < 0) {
                    cap->qAnimalVel[i][0] *= -1;
                }
            }

            cap->qAnimalVel[i][1] = -Q(4.5) - (Q((i % 4u)) >> 2);
        }
    }
}

// (100.00%)
void BonusCapsule_DisplayAnimals(void)
{
    s8 arr[2];
    BonusCapsuleState *cap;
    EntityPlacement *me;
    SpriteInstance *s;
    s16 worldX, worldY;
    s16 centerLift;
    s16 verticalRadius;
    s16 horizontalRadius;
    u16 unk2C_5;
    u16 unk2C_13;
    u8 i;

    memcpy(arr, kBonusCapsuleDirSigns, sizeof(arr));

    cap = TASK_PAYLOAD(gRunningTask);
    me = cap->base.placement;

    worldX = WORLD_FROM_REGION_TILE(cap->base.savedPlacementX, cap->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, cap->base.regionY);

    for (i = 0; i < (s32)ARRAY_COUNT(cap->sprHudDigits); i++) {
        SpriteAnim_Step(&cap->sprHudDigits[i]);
    }

    for (i = 0; i < CAPSULE_ANIMAL_COUNT; i++) {
        s = &cap->sprHudDigits[0];

        if ((i & 0x2) != 0) {
            s = &cap->sprHudDigits[1];
        }

        s->x = I(cap->qAnimalPos[i][0]) - gCameraState.x;
        s->y = I(cap->qAnimalPos[i][1]) - gCameraState.y;

        if (cap->qAnimalVel[i][0] <= 0) {
            FRAME_BIT_LOWER(s, X_FLIP);
        } else {
            FRAME_BIT_RAISE(s, X_FLIP);
        }

        SpriteDraw_Emit(s);
    }

#ifndef NON_MATCHING
    // TODO: Fake-match
    {
        register u16 r1_u asm("r1") = *(volatile u16 *)&cap->releaseTick;
        register u32 r2_u asm("r2");
        asm("lsl %0, %1, #16" : "=r"(r2_u) : "r"(r1_u));
        if ((r2_u >> 16) < 60) {
            register u32 r0_u asm("r0");
            asm("lsl %0, %1, #17" : "=r"(r0_u) : "r"(r1_u));
            horizontalRadius = r0_u >> 16;
            verticalRadius = r2_u >> 18;
            centerLift = (*(volatile u16 *)&cap->releaseTick * 5) >> 3;
        } else {
            horizontalRadius = 120;
            verticalRadius = 15;
            centerLift = 40;
            asm volatile("ldrh r1, [%0, #0x2c]" : : "l"(cap));
        }
        // _0803BA1C

        s = &cap->sprHudDigits[2];
        {
            register u32 r0_o asm("r0");
            asm volatile("lsl %0, r1, #2\n\tadd %0, %0, r1" : "=r"(r0_o));
            unk2C_5 = r0_o;
            asm volatile("mov %0, #13\n\tmul %0, r1, %0" : "=r"(r0_o));
            unk2C_13 = r0_o;
        }
    }
#else
    if (cap->releaseTick < 60) {
        horizontalRadius = cap->releaseTick * 2;
        verticalRadius = cap->releaseTick / 4;
        centerLift = (cap->releaseTick * 5) >> 3;
    } else {
        horizontalRadius = 120;
        verticalRadius = 15;
        centerLift = 40;
    }
    // _0803BA1C

    s = &cap->sprHudDigits[2];
    unk2C_5 = cap->releaseTick * 5;
    unk2C_13 = cap->releaseTick * 13;
#endif
    worldX = worldX - gCameraState.x;
    worldY = worldY - (gCameraState.y + centerLift);

    for (i = 0; i < CAPSULE_ANIMAL_COUNT; i++) {
        s32 val = unk2C_5 + (i * 40);
        s32 offset = I(SIN_AS_Q8(val & TRIG_INDEX_MASK) * horizontalRadius) * arr[i % 2u];
        s16 val3;

        s->x = worldX + offset;

        val3 = (i * 24) + unk2C_13;
        val3 = COS_AS_Q8(val3 & TRIG_INDEX_MASK);
        offset = I(val3 * verticalRadius) * arr[(i >> 1) % 2u];

        s->y = worldY + offset;

        if ((i % 2u) != 0) {
            if (!((val - Q(1)) & 0x200)) {
                FRAME_BIT_RAISE(s, X_FLIP);
            } else {
                FRAME_BIT_LOWER(s, X_FLIP);
            }
        } else {
            if ((val - Q(1)) & 0x200) {
                FRAME_BIT_RAISE(s, X_FLIP);
            } else {
                FRAME_BIT_LOWER(s, X_FLIP);
            }
        }

        SpriteDraw_Emit(s);
    }
}

void BonusCapsule_UpdateSwitchDebris(void)
{
    BonusCapsuleState *cap = TASK_PAYLOAD(gRunningTask);
    s32 res;
    u8 i;

    for (i = 0; i < 5; i++) {
        BonusCapsuleSwitch *swit = &cap->targetSwitches[i];

        if (swit->bouncesLeft == 0) {
            if (swit->lifeFrames == 0) {
                continue;
            }

            swit->lifeFrames--;
        }

        swit->qVelY += 24;
        swit->qPosX += swit->qVelX;
        swit->qPosY += swit->qVelY;

        res = Terrain_MeasureTileDistance(I(swit->qPosY), I(swit->qPosX), 1, +8, Terrain_ProbeTileAlongY);

        if ((res < 0) && (swit->qVelY > 0)) {
            s32 unkA = swit->qVelY;
            swit->qVelY = (-(swit->qVelY * 12 + unkA) >> 4);

            swit->qPosY += Q(res);

            if (swit->bouncesLeft != 0) {
                swit->bouncesLeft--;
            }
        }
    }
}

void BonusCapsule_DisplaySwitchDebris(void)
{
    BonusCapsuleState *cap = TASK_PAYLOAD(gRunningTask);
    u8 i;

    for (i = 0; i < (s32)ARRAY_COUNT(cap->targetSwitches); i++) {
        BonusCapsuleSwitch *swit = &cap->targetSwitches[i];

        if ((swit->lifeFrames != 0) && ((swit->bouncesLeft != 0) || ((swit->lifeFrames & 0x2) != 2))) {
            SpriteInstance *s = &swit->s;

            s->x = I(swit->qPosX) - gCameraState.x;
            s->y = I(swit->qPosY) - gCameraState.y;

            SpriteAnim_Step(s);
            SpriteDraw_Emit(s);
        }
    }
}

void PointsPopUp_Create(s16 x, s16 y, u8 variant)
{
    struct TaskNode *t = Tasks_Spawn(PointsPopUp_TaskBobAndBlink, sizeof(PointsPopUpState), 0x2100, 0, PointsPopUp_OnDestroy);
    PointsPopUpState *popup = TASK_PAYLOAD(t);
    SpriteInstance *s = &popup->s;

    popup->x = x;
    popup->y = y;
    popup->framesLeft = 45;

    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_BONUS_CAPSULE_POINTS);
    s->animId = ANIMATION_BONUS_CAPSULE_POINTS;
    s->variant = variant;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(2);
    s->scriptPos = 0;
    s->qFrameTimer = Q(0);
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
    SpriteAnim_Step(s);
}

void PointsPopUp_TaskBobAndBlink(void)
{
    PointsPopUpState *popup = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &popup->s;

    if (--popup->framesLeft == 0) {
        Tasks_Kill(gRunningTask);
        return;
    } else if ((popup->framesLeft >= 20) || !(popup->framesLeft & 0x2)) {
        s->x = (popup->x - gCameraState.x);
        s->y = (popup->y - gCameraState.y) - (COS(popup->framesLeft * 4) >> 9);

        SpriteDraw_Emit(s);
    }
}

void BonusCapsule_DisplayLifeCounter(void)
{
    BonusCapsuleState *cap = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s;

    s = &cap->sprLifeIcons[0];
    SpriteDraw_Emit(s);
    s = &cap->sprLifeIcons[1];
    SpriteDraw_Emit(s);
    s = &cap->sprLifeIcons[2];
    SpriteDraw_Emit(s);
    s = &cap->sprLifeIcons[3];
    SpriteDraw_Emit(s);
    s = &cap->sprLifeIcons[4];

    if ((cap->extraLivesLeft != 0) && (cap->lifeTickTimer-- == 0)) {
        cap->lifeTickTimer = 20;
        StageAudio_PlaySong(SFX_BONUS_1UP_COUNTER);
        cap->extraLivesLeft--;

        s->variant++;
    }
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void PointsPopUp_OnDestroy(struct TaskNode *t)
{
    PointsPopUpState *popup = TASK_PAYLOAD(t);
    VramHeap_Release(popup->s.tiles);
}

void BonusCapsule_TaskReleaseAnimals(void)
{
    BonusCapsuleState *cap = TASK_PAYLOAD(gRunningTask);

    cap->releaseTick++;

    if (--cap->bannerTimer == 0) {
        cap->bannerTimer = 128;
        cap->lifeTickTimer = 0;

        gRunningTask->entryFn = BonusCapsule_TaskExitSuccess;
    }

    BonusCapsule_UpdateAnimals();
    BonusCapsule_DisplayAnimals();
    BonusCapsule_UpdateSwitchDebris();
    BonusCapsule_DisplaySwitchDebris();
    BonusCapsule_DisplayHud();
    BonusCapsule_DisplayDebris();
}

void BonusCapsule_InitCapsuleSprite(SpriteInstance *s)
{
    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_BONUS_CAPSULE);
    s->animId = ANIMATION_BONUS_CAPSULE;
    s->variant = 0;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(21);
    s->scriptPos = 0;
    s->qFrameTimer = Q(0);
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->hitboxSlots[1].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
    SpriteAnim_Step(s);
}

void BonusCapsule_InitScoreLabelSprite(SpriteInstance *s)
{
    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_BONUS_UI_SCORE);
    s->animId = ANIMATION_BONUS_UI_SCORE;
    s->variant = 0;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(8);
    s->scriptPos = 0;
    s->qFrameTimer = Q(0);
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 0);
    SpriteAnim_Step(s);
}

void BonusCapsule_InitSwitchSprite(SpriteInstance *s, u8 id, u32 frameFlags)
{
    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_BONUS_CAPSULE_SWITCH);
    s->animId = ANIMATION_BONUS_CAPSULE_SWITCH;
    s->variant = (id == 0) ? 9 : 20;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(22);
    s->scriptPos = 0;
    s->qFrameTimer = Q(0);
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 2) | frameFlags;
    SpriteAnim_Step(s);
}

void BonusCapsule_DisplayBanner(u32 param0)
{
    BonusCapsuleState *cap = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s;

    if (cap->bannerTimer != 0) {
        --cap->bannerTimer;

        if ((param0 == 0) && (cap->bannerTimer < 31)) {
            if (!(cap->bannerTimer & 0x2)) {
                return;
            }
        }

        s = &cap->sprBanner;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void BonusCapsule_ScatterSwitches(BonusCapsuleState *cap)
{
    u8 i;

    for (i = 0; i < 5; i++) {
        BonusCapsuleSwitch *swit = &cap->targetSwitches[i];
        swit->qVelX = 0;
        swit->qVelY = 0;
        swit->qPosX = Q(kBonusCapsuleSwitchCoords[i][0]);
        swit->qPosY = Q(kBonusCapsuleSwitchCoords[i][1]);
        swit->bouncesLeft = 4;
        swit->lifeFrames = 60;
    }
}

void BonusCapsule_CollidePlayers(u32 param0)
{
    u32 arr[5] = { 0 };
    BonusCapsuleState *cap = TASK_PAYLOAD(gRunningTask);
    s32 i;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = PLAYER_FROM_SLOT_B(i);

        if (!EntitiesManager_IsPlayerIntangible(p)) {
            BonusCapsule_CollideSwitches(cap, p, arr, param0);
            BonusCapsule_CollidePlayer(cap, p, i);
        }
    }
}

// (100.00%) https://decomp.me/scratch/V0Lp2
#ifndef NON_MATCHING
// TODO: Fake-match
s32 BonusCapsule_MeasurePlayerContact(SpriteInstance *s, u32 hbIndex, s32 worldX, s32 worldY, PlayerActor *p, s32 playerX)
{
    register u32 r1_hb asm("r1") = hbIndex;
    register u32 r6_hb asm("r6");
    asm("lsl %0, %1, #24\n\tlsr %0, %0, #24" : "=r"(r1_hb) : "0"(r1_hb));
    r6_hb = r1_hb;
    {
        s8 playerBounds[] = { -p->spriteOffsetX, -p->spriteOffsetY, +p->spriteOffsetX, +p->spriteOffsetY };

        if (!HITBOX_SLOT_IN_USE(s->hitboxSlots[r6_hb]) || (p->moveState & MOVE_FLAG_DEAD)) {
            return 0;
        }

        if (playerX != 0) {
            p->moveState &= ~MOVE_FLAG_ON_ENTITY;
            p->moveState |= MOVE_FLAG_IN_AIR;
        }

        return Player_CalcHitboxContact(s, r6_hb, worldX, worldY, (HitRect8 *)playerBounds, p, 0);
    }
}
#else
s32 BonusCapsule_MeasurePlayerContact(SpriteInstance *s, u8 hbIndex, s32 worldX, s32 worldY, PlayerActor *p, s32 playerX)
{
    s8 playerBounds[] = { -p->spriteOffsetX, -p->spriteOffsetY, +p->spriteOffsetX, +p->spriteOffsetY };

    if (!HITBOX_SLOT_IN_USE(s->hitboxSlots[hbIndex]) || (p->moveState & MOVE_FLAG_DEAD)) {
        return 0;
    }

    if (playerX != 0) {
        p->moveState &= ~MOVE_FLAG_ON_ENTITY;
        p->moveState |= MOVE_FLAG_IN_AIR;
    }

    return Player_CalcHitboxContact(s, hbIndex, worldX, worldY, (HitRect8 *)playerBounds, p, 0);
}
#endif
