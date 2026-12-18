#include "global.h"
#include "core.h"
#include "trig.h"
#include "flags.h"
#include "malloc_ewram.h"
#include "game/stage_clear_results.h" // BossClearFloorAffine
#include "lib/m4a/m4a.h"
//#include "stage_entry.h" // StageEntry_WarpToLevel (see comment below)
#include "game/special_stage.h"
#include "game/save.h"
#include "game/screen_fade.h"
#include "game/sa3/stage/stage.h"
#include "constants/animations.h"
#include "constants/move_states.h"
#include "constants/songs.h"
#include "constants/tilemaps.h"

typedef enum {
    SPSTAGE_LAP_FIRST,
    SPSTAGE_LAP_SECOND,
    SPSTAGE_LAP_TOTAL,
} SpecialStageLap;

/* TODO: StageEntry_WarpToLevel needs to be declared like this for the call in SpecialStageResults_TaskExit() to match to match:
 * 'void StageEntry_WarpToLevel(s32 level, s16 warpId);'
 * but level is s16 in the implementation and most other calls... */
extern void StageEntry_WarpToLevel(s32 level, s16 warpId);
// declare SaveGame_WriteIfChanged() here because of the StageEntry_WarpToLevel issue
bool32 SaveGame_WriteIfChanged(void);

s16 SpecialStageObjects_AdvanceWindow(s16 param0, s16 param1_);
s16 SpecialStageObjects_ProjectEntries(s16 param0, const SpecialStageObjectEntry *param1, SpecialStageProjectedEntry *param2, s32 param3);
s16 SpecialStageObjects_UpdateMissiles(s16, SpecialStageProjectedEntry *, s32 unused);

struct TaskNode *SpecialStagePlayer_Create(SpecialStageSession *ctx);
struct TaskNode *SpecialStageCamera_Create(SpecialStageSession *strc);
void SpecialStageCamera_BeginBoost(SpecialStageSession *strc, s32 boostPhase);
struct TaskNode *SpecialStageObjects_Create(SpecialStageSession *strc);
struct TaskNode *SpecialStageGround_Create(SpecialStageSession *strc);
struct TaskNode *SpecialStageHud_Create(SpecialStageSession *strc);

void SpecialStage_TaskSpawnChildren(void);
void SpecialStage_TaskPlay(void);
void SpecialStage_TaskBeginFadeOut(void);
void SpecialStage_TaskFinish(void);
void SpecialStage_OnDestroy(struct TaskNode *t);
void SpecialStage_TaskShowTitle(void);
void SpecialStage_TaskWaitFadeIn(void);
void SpecialStageHud_TaskMain(void);
void SpecialStageHud_InitCounterSprites(SpecialStageHudLayer *strc2A4);
void SpecialStageHud_DisplayCounter(void);
void SpecialStageHud_UpdateRingCounter(void);
void SpecialStageHud_UpdateStartBanner(SpecialStageHudLayer *strc2A4);
void SpecialStageHud_ShowGoalBanner(SpecialStageHudLayer *strc2A4, SpecialStageLap laps);
void SpecialStageHud_UpdateGoalBanner(SpecialStageHudLayer *strc2A4);
void SpecialStageHud_ShowResultBanner(SpecialStageHudLayer *strc2A4, u8 param1);
void SpecialStageHud_UpdateResultBanner(SpecialStageHudLayer *strc2A4);
void SpecialStageHud_InitSprites(SpecialStageHudLayer *strc2A4);
void SpecialStageHud_BeginStartBanner(SpecialStageHudLayer *strc2A4);
void SpecialStageHud_EndStartBanner(SpecialStageHudLayer *strc2A4);
void SpecialStageHud_AbortGoalBanner(SpecialStageHudLayer *strc2A4);
void SpecialStageHud_EndResultBanner(SpecialStageHudLayer *strc2A4);
void SpecialStageHud_OnDestroy(struct TaskNode *t);
void SpecialStageGround_TaskUpdate(void);
void SpecialStageGround_OnDestroy(TaskNode *t);
void SpecialStageGround_PostInit(SpecialStageGroundLayer *strc);
void SpecialStagePlayer_TaskIntro(void);
void SpecialStagePlayer_TaskMain(void);
void SpecialStagePlayer_UpdateSprite(void);
void SpecialStagePlayer_ProcessEvents(void);
void SpecialStagePlayer_UpdateLap1End(void);
void SpecialStagePlayer_UpdateLap1Fail(void);
void SpecialStagePlayer_UpdateLap1Success(void);
void SpecialStagePlayer_UpdateLap2End(void);
void SpecialStagePlayer_UpdateLap2Fail(void);
void SpecialStagePlayer_UpdateLap2Success(void);
void SpecialStagePlayer_UpdateBoost(void);
void SpecialStagePlayer_UpdateBoostEnd(void);
void SpecialStagePlayer_UpdateIdle(void);
void SpecialStagePlayer_UpdateDrift(void);
void SpecialStagePlayer_UpdateJump(void);
void SpecialStagePlayer_InitSprite(SpriteInstance *s, u16 *vram, s16 yPos, u8 oamOrder, const SpecialStagePlayerAnim *animData);
void SpecialStagePlayer_DisplayIntroSprite(SpecialStagePlayerState *task8);
void SpecialStagePlayer_TakeDamage(SpecialStageSession *ctx, s8 lostRings);
void SpecialStagePlayer_UpdateDisabled(void);
void SpecialStagePlayer_UpdateHurt(void);
void SpecialStagePlayer_UpdateRise(void);
void SpecialStagePlayer_UpdateRisen(void);
void SpecialStagePlayer_UpdateEmeraldGet(void);
void SpecialStageObjects_UpdateEmeraldSprite(SpecialStageSession *ctx);
void SpecialStageObjects_CheckCollisions(void);
void SpecialStageObjects_DrawAll(void);
void SpecialStageObjects_UpdateScatter(SpecialStageSession *);
void SpecialStageObjects_DrawScatterRing(s16, SpecialStageParticle *);
void SpecialStageObjects_DrawExplosion(s16, SpecialStageParticle *);
void SpecialStageObjects_SpawnExplosion(SpecialStageSession *ctx, s32 *origin);
void SpecialStagePlayer_RequestBoost(SpecialStageSession *);
bool8 SpecialStagePlayer_IsSteerable();
void SpecialStagePlayer_SetAnim(SpriteInstance *s, s16 animSpeed, s16 screenX, s16 screenY, const SpecialStagePlayerAnim *animData);
void SpecialStageCamera_TaskIntro(void);
void SpecialStageCamera_UpdatePlaneBg(SpecialStageCameraState *);
void SpecialStageCamera_TaskMain(void);
void SpecialStageCamera_UpdateBounce(SpecialStageCameraState *taskC);
void SpecialStageCamera_HandleAltitudeInput(SpecialStageCameraState *);
void SpecialStage_AddRings(SpecialStageSession *ctx, s16 amount);
void SpecialStage_LoseRings(SpecialStageSession *ctx, s16 amount);
void SpecialStageObjects_TaskInit(void);
void SpecialStageObjects_TaskMain(void);
void SpecialStageObjects_DrawSimple(s16 oamSlot, u16 *projected); // TODO: Should be void SpecialStageObjects_DrawSimple(s16 param0, SpecialStageProjectedEntry *param1);
void SpecialStageObjects_ScatterRings(SpecialStageSession *ctx, s16 requestedCount);
void SpecialStage_ResetVram(void);
void SpecialStageObjects_FireMissile(SpecialStageWorldPoint *);
// TODO: SpecialStageGround_ProjectPoint's arg0 type
s16 SpecialStageGround_ProjectPoint(SpecialStageProjectedEntry *out, SpecialStageWorldPoint *point, SpecialStageSession *ctx, s32 altitudeShift);
void SpecialStage_BuildAffineOam(SpriteInstance *);

void SpecialStage_InitBackground(BgLayerState *bg, s32 charBase, s32 screenBase, u16 tilemapId, u16 targetTilesX, u16 targetTilesY, u8 paletteOffset,
                 u8 flags, u16 scrollX, u16 scrollY);
void SpecialStage_InitSprite(SpriteInstance *inSprite, s8 useSharedVram, s32 tileCount, AnimIndex anim, u32 frameFlags, s16 x, s16 y, s16 oamOrder, u8 pattern, u8 palId);
s16 SpecialStage_MeasureAnimTileCount(const SpecialStagePlayerAnim *animList);
void SpecialStageResults_Create(u8, u8, u8, u8);
void SpecialStageResults_TaskInit(void);
void SpecialStageResults_OnDestroy(struct TaskNode *t);
void SpecialStageResults_DisplayAll(void);
void SpecialStageResults_TaskExit(void);
void SpecialStageResults_TaskFadeOut(void);
void SpecialStageResults_TaskWaitInput(void);
void SpecialStageResults_TaskSlideIn(void);

extern s16 MathInterp_SampleBSplineS16(const s16 *controlPoints, u16 position);

void *gSpecialStageGroupVram = NULL, *gSpecialStageVramCursor = NULL; // VRAM Pointers referencing eachother

const s16 kSpecialStageStartPositions[][3] = {
    { 512, 100, 512 }, { 512, 100, 512 }, { 512, 100, 512 }, { 512, 100, 512 }, { 512, 100, 512 }, { 512, 100, 512 }, { 512, 100, 512 },
};

const s16 kSpecialStageRingGoals[COURSE_ZONE_COUNT][SPSTAGE_LAP_TOTAL] = {
    [ZONE_INDEX_0] = { 80, 160 },  [ZONE_INDEX_1] = { 80, 160 },  [ZONE_INDEX_2] = { 90, 180 },  [ZONE_INDEX_3] = { 90, 180 },
    [ZONE_INDEX_4] = { 100, 200 }, [ZONE_INDEX_5] = { 110, 220 }, [ZONE_INDEX_6] = { 120, 260 },
};

const TileLoadEntryAnimFirst16 kSpecialStageDigitTiles[11] = {
    { ANIMATION_ASCII, ANIMATION_ASCII_CHAR('0'), 2 }, { ANIMATION_ASCII, ANIMATION_ASCII_CHAR('1'), 2 }, { ANIMATION_ASCII, ANIMATION_ASCII_CHAR('2'), 2 },
    { ANIMATION_ASCII, ANIMATION_ASCII_CHAR('3'), 2 }, { ANIMATION_ASCII, ANIMATION_ASCII_CHAR('4'), 2 }, { ANIMATION_ASCII, ANIMATION_ASCII_CHAR('5'), 2 },
    { ANIMATION_ASCII, ANIMATION_ASCII_CHAR('6'), 2 }, { ANIMATION_ASCII, ANIMATION_ASCII_CHAR('7'), 2 }, { ANIMATION_ASCII, ANIMATION_ASCII_CHAR('8'), 2 },
    { ANIMATION_ASCII, ANIMATION_ASCII_CHAR('9'), 2 }, { ANIMATION_ASCII, ANIMATION_ASCII_CHAR(':'), 2 },
};

const TileLoadEntryU16AnimFirst kSpecialStageBannerTiles[14] = {
    [0] = { ANIMATION_SP_STAGE_NOTIF_DIGITS, 9, 4 }, // 0
    [1] = { ANIMATION_SP_STAGE_NOTIF_DIGITS, 0, 4 }, // 1
    [2] = { ANIMATION_SP_STAGE_NOTIF_DIGITS, 1, 4 }, // 2
    [3] = { ANIMATION_SP_STAGE_NOTIF_DIGITS, 2, 4 }, // 3
    [4] = { ANIMATION_SP_STAGE_NOTIF_DIGITS, 3, 4 }, // 4
    [5] = { ANIMATION_SP_STAGE_NOTIF_DIGITS, 4, 4 }, // 5
    [6] = { ANIMATION_SP_STAGE_NOTIF_DIGITS, 5, 4 }, // 6
    [7] = { ANIMATION_SP_STAGE_NOTIF_DIGITS, 6, 4 }, // 7
    [8] = { ANIMATION_SP_STAGE_NOTIF_DIGITS, 7, 4 }, // 8
    [9] = { ANIMATION_SP_STAGE_NOTIF_DIGITS, 8, 4 }, // 9
    [10] = { ANIMATION_SP_STAGE_NOTIF, 0, 10 }, // "GET"
    [11] = { ANIMATION_SP_STAGE_NOTIF, 1, 14 }, // "RINGS"
    [12] = { ANIMATION_SP_STAGE_NOTIF, 2, 14 }, // "GOOD!"
    [13] = { ANIMATION_SP_STAGE_NOTIF, 3, 10 }, // "BAD!"
};

const s16 kSpecialStageBannerSlideCurve[22] = {
    [0] = 0x0000,  [1] = 0x0000,  [2] = 0x0000,  [3] = 0x0000,  [4] = 0x0000,  [5] = 0x0000,  [6] = 0x0000,  [7] = 0x0000,
    [8] = 0x0384,  [9] = 0x03C2,  [10] = 0x0400, [11] = 0x043E, [12] = 0x047C, [13] = 0x0800, [14] = 0x0800, [15] = 0x0800,
    [16] = 0x0800, [17] = 0x0800, [18] = 0x0800, [19] = 0x0800, [20] = 0x0800, [21] = 0x0802,
};

const s16 kSpecialStageBannerOffsets[2][5] = {
    { -436, -404, -388, -372, -336 },
    { -436, -500, -396, -384, -336 },
};

const u16 kSpecialStagePauseTiles[6][3] = {
    { 40, ANIMATION_PAUSE_MENU, 2 }, { 40, ANIMATION_PAUSE_MENU, 3 }, { 40, ANIMATION_PAUSE_MENU, 4 },
    { 40, ANIMATION_PAUSE_MENU, 5 }, { 40, ANIMATION_PAUSE_MENU, 6 }, { 40, ANIMATION_PAUSE_MENU, 7 },
};

const s16 kSpecialStageBannerY[] = { 60, 80, 80, 80, 100, 0 };

const u16 kSpecialStageBgSpriteCounts[] = { 1, 1, 1, 1, 1, 1, 1, 0 };

const ColorBits kSpecialStageFlashColors[2] = { RGB16(31, 2, 1), RGB16(0, 0, 0) };

const u16 kSpecialStageGroundTilemaps[] = { //
    TILEMAP_SPECIAL_STAGE_ZONE_1_BG, TILEMAP_SPECIAL_STAGE_ZONE_2_BG, TILEMAP_SPECIAL_STAGE_ZONE_3_BG, TILEMAP_SPECIAL_STAGE_ZONE_4_BG, TILEMAP_SPECIAL_STAGE_ZONE_5_BG, TILEMAP_SPECIAL_STAGE_ZONE_6_BG, TILEMAP_SPECIAL_STAGE_ZONE_7_BG
};

// Sonic
const SpecialStagePlayerAnim kSpecialStageTornadoAnimsSonic[22] = {
    { 146, 0, 64, 0x10, 0x00 }, { 148, 0, 64, 0x10, SPSTAGE_ANIM_FLIP_H }, { 148, 0, 64, 0x10, 0x00 },
    { 149, 0, 16, 0x10, 0x00 }, { 150, 0, 64, 0x10, 0x00 },        { 147, 0, 64, 0x10, 0x00 },
    { 147, 1, 64, 0x10, 0x00 }, { 103, 0, 25, 0x10, 0x00 },        { 103, 0, 25, 0x10, 0x00 },
    { 146, 0, 64, 0x10, 0x00 }, { 151, 0, 30, 0x10, 0x00 },        { 151, 1, 20, 0x10, 0x00 },
    { 156, 0, 64, 0x10, 0x00 }, { 156, 0, 64, 0x10, 0x00 },        { 146, 0, 64, 0x10, 0x00 },
    { 151, 0, 30, 0x10, 0x00 }, { 151, 0, 30, 0x10, 0x00 },        { 153, 0, 30, 0x10, 0x00 },
    { 153, 0, 30, 0x10, 0x00 }, { 156, 0, 64, 0x10, 0x00 },        { 156, 0, 64, 0x10, 0x00 },
    { -1, -1, -1, 0, 0 },
};

// Amy
const SpecialStagePlayerAnim kSpecialStageTornadoAnimsAmy[22] = {
    { 0x31E, 0, 0x40, 0x10, 0 }, { 0x320, 0, 0x40, 0x10, SPSTAGE_ANIM_FLIP_H }, { 0x320, 0, 0x40, 0x10, 0 },
    { 0x321, 0, 0x10, 0x10, 0 }, { 0x322, 0, 0x40, 0x10, 0 },           { 0x31F, 0, 0x40, 0x10, 0 },
    { 0x31F, 1, 0x40, 0x10, 0 }, { 0x328, 0, 0x40, 0x10, 0 },           { 0x328, 0, 0x40, 0x10, 0 },
    { 0x31E, 0, 0x40, 0x10, 0 }, { 0x323, 0, 0x19, 0x10, 0 },           { 0x323, 0, 0x19, 0x10, 0 },
    { 0x328, 0, 0x40, 0x10, 0 }, { 0x328, 0, 0x40, 0x10, 0 },           { 0x31E, 0, 0x40, 0x10, 0 },
    { 0x323, 0, 0x19, 0x10, 0 }, { 0x323, 0, 0x19, 0x10, 0 },           { 0x325, 0, 0x1E, 0x10, 0 },
    { 0x325, 0, 0x1E, 0x10, 0 }, { 0x328, 0, 0x40, 0x10, 0 },           { 0x328, 0, 0x40, 0x10, 0 },
    { -1, -1, -1, 0, 0 },
};

// Tails
const SpecialStagePlayerAnim kSpecialStageTornadoAnimsTails[22] = {
    { 0x1D8, 0, 0x40, 0x10, 0 }, { 0x1DA, 0, 0x40, 0x10, SPSTAGE_ANIM_FLIP_H }, { 0x1DA, 0, 0x40, 0x10, 0 },
    { 0x1DB, 0, 0x10, 0x10, 0 }, { 0x1DC, 0, 0x40, 0x10, 0 },           { 0x1D9, 0, 0x40, 0x10, 0 },
    { 0x1D9, 1, 0x40, 0x10, 0 }, { 0x1E2, 0, 0x40, 0x10, 0 },           { 0x1E2, 0, 0x40, 0x10, 0 },
    { 0x1D8, 0, 0x40, 0x10, 0 }, { 0x1DD, 0, 0x19, 0x10, 0 },           { 0x1DD, 0, 0x19, 0x10, 0 },
    { 0x1E2, 0, 0x40, 0x10, 0 }, { 0x1E2, 0, 0x40, 0x10, 0 },           { 0x1D8, 0, 0x40, 0x10, 0 },
    { 0x1DD, 0, 0x19, 0x10, 0 }, { 0x1DD, 0, 0x19, 0x10, 0 },           { 0x1DF, 0, 0x23, 0x10, 0 },
    { 0x1DF, 0, 0x23, 0x10, 0 }, { 0x1E2, 0, 0x40, 0x10, 0 },           { 0x1E2, 0, 0x40, 0x10, 0 },
    { -1, -1, -1, 0, 0 },
};

// Cream
const SpecialStagePlayerAnim kSpecialStageTornadoAnimsCream[22] = {
    { 0x0135, 0, 0x0040, 0x10, 0x00 }, { 0x0137, 0, 0x0040, 0x10, SPSTAGE_ANIM_FLIP_H },
    { 0x0137, 0, 0x0040, 0x10, 0x00 }, { 0x0138, 0, 0x0010, 0x10, 0x00 },
    { 0x0139, 0, 0x0040, 0x10, 0x00 }, { 0x0136, 0, 0x0040, 0x10, 0x00 },
    { 0x0136, 1, 0x0040, 0x10, 0x00 }, { 0x013F, 0, 0x0040, 0x10, 0x00 },
    { 0x013F, 0, 0x0040, 0x10, 0x00 }, { 0x0135, 0, 0x0040, 0x10, 0x00 },
    { 0x013A, 0, 0x0019, 0x10, 0x00 }, { 0x013A, 0, 0x0019, 0x10, 0x00 },
    { 0x013F, 0, 0x0040, 0x10, 0x00 }, { 0x013F, 0, 0x0040, 0x10, 0x00 },
    { 0x0135, 0, 0x0040, 0x10, 0x00 }, { 0x013A, 0, 0x0019, 0x10, 0x00 },
    { 0x013A, 0, 0x0019, 0x10, 0x00 }, { 0x013C, 0, 0x0019, 0x10, 0x00 },
    { 0x013C, 0, 0x0019, 0x10, 0x00 }, { 0x013F, 0, 0x0040, 0x10, 0x00 },
    { 0x013F, 0, 0x0040, 0x10, 0x00 }, { -1, -1, -1, 0, 0 },
};

// Knuckles
const SpecialStagePlayerAnim kSpecialStageTornadoAnimsKnuckles[22] = {
    { 0x027B, 0, 0x0040, 0x10, 0x00 }, { 0x027D, 0, 0x0040, 0x10, SPSTAGE_ANIM_FLIP_H },
    { 0x027D, 0, 0x0040, 0x10, 0x00 }, { 0x027E, 0, 0x0010, 0x10, 0x00 },
    { 0x027F, 0, 0x0040, 0x10, 0x00 }, { 0x027C, 0, 0x0040, 0x10, 0x00 },
    { 0x027C, 1, 0x0040, 0x10, 0x00 }, { 0x0067, 0, 0x0019, 0x10, 0x00 },
    { 0x0067, 0, 0x0019, 0x10, 0x00 }, { 0x027B, 0, 0x0040, 0x10, 0x00 },
    { 0x0280, 0, 0x001E, 0x10, 0x00 }, { 0x0280, 0, 0x001E, 0x10, 0x00 },
    { 0x0285, 0, 0x0040, 0x10, 0x00 }, { 0x0285, 0, 0x0040, 0x10, 0x00 },
    { 0x027B, 0, 0x0040, 0x10, 0x00 }, { 0x0280, 0, 0x001E, 0x10, 0x00 },
    { 0x0280, 0, 0x001E, 0x10, 0x00 }, { 0x0282, 0, 0x0023, 0x10, 0x00 },
    { 0x0282, 0, 0x0023, 0x10, 0x00 }, { 0x0285, 0, 0x0040, 0x10, 0x00 },
    { 0x0285, 0, 0x0040, 0x10, 0x00 }, { -1, -1, -1, 0, 0 },
};

void SpecialStage_Create(s16 character, s16 zone, u8 collectedEmeralds)
{
    s32 *unusedPtr;
    s32 unusedValue;
    SpecialStageSession *ctx;
    s16 searchStep;
    u8 unusedByte;
    u8 firstRow;

    gStageData.taskPauseMenu = NULL;
    gStageData.act = 0xA;
    gStageData.hudHidden = 0;
    gStageData.stageState = STAGE_STATE_PLAYING;
    gPlayers[gStageData.playerIndex].moveState &= ~MOVE_FLAG_DEAD;
    SpecialStage_ResetVram();
    ctx = TASK_PAYLOAD(Tasks_Spawn(SpecialStage_TaskShowTitle, sizeof(SpecialStageSession), 0x2000U, 0U, SpecialStage_OnDestroy));
    ctx->qCamX = 0x01000000;
    ctx->qCamDepth = 0x01000000;
    ctx->reserved8B8 = 0;
    ctx->viewAngle = 0x200;
    if (character < PLAYABLE_COUNT) {
        ctx->character = character;
    } else {
        ctx->character = CHARACTER_TAILS;
    }
    ctx->zone = zone;
    ctx->phaseTimer = 0;
    ctx->reserved8CA = 1;
    ctx->reserved8CB = 2;
    ctx->reserved8CC = 0;
    ctx->reserved8CD = 0;
    ctx->ringCount = 0;
    ctx->ringQuota = kSpecialStageRingGoals[zone][SPSTAGE_LAP_FIRST];
    ctx->phase = 0;
    ctx->frozen = 0;
    ctx->ringDigitHundreds = 0;
    ctx->ringDigitTens = 0;
    ctx->ringDigitOnes = 0;
    ctx->requiredDigitHundreds = (s8)Div(ctx->ringQuota, 100);
    ctx->requiredDigitTens = (s8)(Div(ctx->ringQuota, 10) - (ctx->requiredDigitHundreds * 10));
    ctx->requiredDigitOnes = (s8)Mod(ctx->ringQuota, 10);
    ctx->goalReached = 0;
    ctx->paletteSwapFlag = 0;
    ctx->reserved8D6 = 0;
    ctx->reserved8D7 = 0;
    ctx->horizonCenterX = 120;
    ctx->horizonY = 140;
    ctx->groundScale = 64;
    ctx->perspectiveOriginRow = 40;
    ctx->firstRow = 60;
    ctx->emeraldFlags = collectedEmeralds;
    ctx->searchStep = (u8)((s32)(0x9F - ctx->firstRow) >> 1);

    searchStep = 1;
    while (searchStep < ctx->searchStep) {
        searchStep *= 2;
    }

    ctx->searchStep = (u8)searchStep;
    firstRow = ctx->firstRow;
    ctx->searchStart = (s8)(firstRow + ((s32)(0x9F - firstRow) >> 1));
}

void SpecialStage_InitDisplay(void)
{
    gDisplayControl = 0x1C42;
    gBgControlRegs[2] = 0xD086;
    gBgControlRegs[3] = 0x1C80;
    gBlendRegs.ctrlBits = 0xAF;
    gBlendRegs.fadeAmount = 0x10;
    gBgScrollShadow[2][0] = 0;
    gBgScrollShadow[2][1] = 0;
    gBgScrollShadow[3][0] = 0;
    gBgScrollShadow[3][1] = 0;
    gBgFillTiles[2] = 0;
    gBgFillRects[2][0] = 0;
    gBgFillRects[2][1] = 0;
    gBgFillRects[2][2] = -1;
    gBgFillRects[2][3] = 0x80;
    gBgFillTiles[3] = 0;
    gBgFillRects[3][0] = 0;
    gBgFillRects[3][1] = 0;
    gBgFillRects[3][2] = -1;
    gBgFillRects[3][3] = 0x20;
}

void SpecialStage_TaskTitleCard(void)
{
    SpecialStageSession *strc = TASK_PAYLOAD(gRunningTask);
    ScreenFadeState *fade = &strc->screenFader;

    if ((gStageData.specialStageFromMenu == 0) || (strc->zone == 0)) {
        SpriteInstance *s = &strc->sprCenterBanner;
        SpriteDraw_Emit(s);

        gBlendRegs.ctrlBits = 0xAF;

        if (++strc->phaseTimer < 140) {
            return;
        }
    }

    gBlendRegs.ctrlBits = 0xBF;
    gBlendRegs.fadeAmount = 0x10;

    fade->windowId = 0;
    fade->flags = 2;
    fade->level = 0;
    fade->speed = 0x100;
    fade->blendAlphaValue = 0;
    fade->blendCtrlValue = 0xBF;

    strc->phaseTimer = 0U;
    gRunningTask->entryFn = SpecialStage_TaskSpawnChildren;
}

void SpecialStage_TaskSpawnChildren(void)
{
    SpecialStageSession *strc = TASK_PAYLOAD(gRunningTask);

    strc->phase = 2;

    switch (strc->phaseTimer) {
        case 0: {
            strc->playerTask = SpecialStagePlayer_Create(strc);
            strc->savedVramCursor = gSpecialStageVramCursor;
            strc->cameraTask = SpecialStageCamera_Create(strc);
            strc->objectsTask = SpecialStageObjects_Create(strc);
            strc->groundTask = SpecialStageGround_Create(strc);
            strc->hudTask = SpecialStageHud_Create(strc);
        } break;

        case 1: {
            strc->phase = 3;
            gRunningTask->entryFn = SpecialStage_TaskWaitFadeIn;
            return;
        } break;
    }

    strc->phaseTimer++;
}

void SpecialStage_TaskIntro(void)
{
    SpecialStageSession *ctx = TASK_PAYLOAD(gRunningTask);

    if (ctx->frozen == 0) {
        ctx->phaseTimer++;
    }

    ctx->firstRow = 0x3C;
    ctx->horizonY = 0x8C;
    ctx->qCamX = 0x02000000;
    ctx->qCamDepth = 0x3C0000;

    if (ctx->phaseTimer >= 0xDC) {
        ctx->phaseTimer = 0U;
        ctx->phase = 5;
        gRunningTask->entryFn = SpecialStage_TaskPlay;
    }
}

void SpecialStage_TaskPlay(void)
{
    SpecialStageSession *ctx = TASK_PAYLOAD(gRunningTask);
    SpecialStagePlayerState *task8 = TASK_PAYLOAD(ctx->playerTask);

    switch (task8->action + 1) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
            gStageData.stageState = STAGE_STATE_PLAYING;
            ctx->phase = 5;
            break;
        case 8:
        case 10:
        case 13:
        case 15:
        case 16:
        case 17:
        case 18:
        case 20:
            gStageData.stageState = STAGE_STATE_CUTSCENE;
            ctx->phase = 5;
            break;
        case 11:
        case 12:
            gStageData.stageState = STAGE_STATE_CUTSCENE;
            ctx->phase = 6;
            break;
        case 9:
        case 14:
        case 19:
        case 21:
            gStageData.stageState = STAGE_STATE_RESULTS;
            ctx->phase = 7;
            gRunningTask->entryFn = SpecialStage_TaskBeginFadeOut;
            return;
    }

    if ((START_BUTTON & gKeysDown) && (ACTIVE_PLAY_MODE != PLAY_MODE_ATTRACT_DEMO)) {
        PauseMenu_Create();
    }
}

void SpecialStage_TaskBeginFadeOut(void)
{
    SpecialStageSession *strc = TASK_PAYLOAD(gRunningTask);

    ScreenFadeState *fade = &strc->screenFader;
    fade->windowId = 1;
    fade->flags = 1;
    fade->level = 0;
    fade->speed = Q(0.25);
    fade->blendAlphaValue = 0;
    fade->blendCtrlValue = 0xBF;
    ScreenFade_Advance(fade);

    gDisplayControl = DISPCNT_MODE_2 | DISPCNT_OBJ_1D_MAP | DISPCNT_BG2_ON | DISPCNT_BG3_ON | DISPCNT_OBJ_ON | DISPCNT_OBJWIN_ON;
    gWindowRegs[WINREG_WINOUT] = WINOUT_WINOBJ_OBJ | WINOUT_WIN01_ALL;
    gRunningTask->entryFn = SpecialStage_TaskFinish;
}

void SpecialStage_TaskFinish(void)
{
    SpecialStageSession *strc = TASK_PAYLOAD(gRunningTask);
    ScreenFadeState *fade = &strc->screenFader;
    u8 won;

    if (ScreenFade_Advance(fade) == FADE_STATE_ACTIVE) {
        gDisplayControl = DISPCNT_MODE_2 | DISPCNT_OBJ_1D_MAP | DISPCNT_BG2_ON | DISPCNT_BG3_ON | DISPCNT_OBJ_ON | DISPCNT_OBJWIN_ON;
        gWindowRegs[WINREG_WINOUT] = WINOUT_WINOBJ_OBJ | WINOUT_WIN01_ALL;
        return;
    }

    gCoreFlags &= ~SYS_FLAG_HBLANK_BUFFER_COPY;
    if (strc->groundTask != NULL) {
        Tasks_Kill(strc->groundTask);
        strc->groundTask = NULL;
    }

    if (strc->objectsTask != NULL) {
        Tasks_Kill(strc->objectsTask);
        strc->objectsTask = NULL;
    }

    if (strc->playerTask != NULL) {
        Tasks_Kill(strc->playerTask);
        strc->playerTask = NULL;
    }
    if (strc->cameraTask != NULL) {
        Tasks_Kill(strc->cameraTask);
        strc->cameraTask = NULL;
    }
    if (strc->hudTask != NULL) {
        Tasks_Kill(strc->hudTask);
        strc->hudTask = NULL;
    }
    if (gStageData.specialStageFromMenu == 0) {
        won = 0;
        if (strc->ringQuota <= strc->ringCount) {
            won = 1;
        }
        SpecialStageResults_Create(won, strc->zone, strc->character, strc->emeraldFlags);
    } else if ((strc->goalReached == 0) || (strc->zone == 6)) {
        won = 0;
        if (strc->ringQuota <= strc->ringCount) {
            won = 1;
        }

        SpecialStageResults_Create(won, strc->zone, strc->character, strc->emeraldFlags);
    } else {
        BIT_RAISE(strc->emeraldFlags, strc->zone);
        gStageData.specialStageFromMenu = 1;
        SpecialStage_Create(0U, strc->zone + 1, strc->emeraldFlags);
    }
    Tasks_Kill(gRunningTask);
}

void SpecialStage_OnDestroy(TaskNode *task) { }

void SpecialStage_TaskShowTitle(void)
{
    SpecialStageSession *strc = TASK_PAYLOAD(gRunningTask);
    const u8 pattern = 0; // TODO: Remove magic num!
    const u32 size = 40; // TODO: Remove magic num!
    const AnimIndex anim = ANIMATION_SP_STAGE_TXT_SPECIAL_STAGE;

    SpecialStage_InitDisplay();
    SpecialStage_InitSprite(&strc->sprCenterBanner, pattern, size, anim, 0, DISPLAY_CENTER_X, DISPLAY_CENTER_Y, 0, 0U, 0);
    strc->phase = 1;
    m4aSongNumStart(BGM_SPECIAL_STAGE);
    gRunningTask->entryFn = SpecialStage_TaskTitleCard;
}

void SpecialStage_TaskWaitFadeIn(void)
{
    SpecialStageSession *strc = TASK_PAYLOAD(gRunningTask);
    ScreenFadeState *fade = &strc->screenFader;

    if (ScreenFade_Advance(fade) != FADE_STATE_ACTIVE) {
        strc->phaseTimer = 0;
        strc->phase = 4;
        gRunningTask->entryFn = SpecialStage_TaskIntro;
    }
}

TaskNode *SpecialStageHud_Create(SpecialStageSession *strc)
{
    TaskNode *t = Tasks_Spawn(SpecialStageHud_TaskMain, sizeof(SpecialStageHudLayer), 0xD000U, 0U, SpecialStageHud_OnDestroy);
    SpecialStageHudLayer *strc2A4 = TASK_PAYLOAD(t);

    strc2A4->ctx = strc;
    strc2A4->savedVramCursor = 0;
    strc2A4->startBannerActive = 0;
    strc2A4->startBannerPos = 0;
    strc2A4->paletteSaved = 0;
    strc2A4->goalBannerStage = 0;
    strc2A4->resultBannerStage = 0;
    strc2A4->resultBannerPos = 0;
    strc2A4->goalBannerPos[0] = 0;
    strc2A4->goalBannerPos[1] = 0;
    strc2A4->goalBannerPos[2] = 0;
    SpecialStageHud_InitSprites(strc2A4);

    return t;
}

void SpecialStageHud_TaskMain()
{
    s8 unusedByte;
    u16 actionA;
    u16 actionB;
    SpecialStageHudLayer *strc2A4 = TASK_PAYLOAD(gRunningTask);
    SpecialStageSession *ctx = strc2A4->ctx;
    SpecialStagePlayerState *player = TASK_PAYLOAD(ctx->playerTask);

    SpecialStageHud_DisplayCounter();
    if (strc2A4->startBannerActive == 0) {
        if (ctx->phase == 4) {
            SpecialStageHud_BeginStartBanner(strc2A4);
        }
    } else {
        SpecialStageHud_UpdateStartBanner(strc2A4);
    }

    switch (strc2A4->resultBannerStage) {
        case 0:
            actionA = player->action;
            if (actionA != 0xA) {
                if (actionA == 0xC) {
                    SpecialStageHud_ShowResultBanner(strc2A4, 1);
                }
            } else {
                SpecialStageHud_ShowResultBanner(strc2A4, 0);
            }
            break;

        case 1:
            SpecialStageHud_UpdateResultBanner(strc2A4);
            break;

        case 2:
            actionB = player->action;
            if (actionB == 0xF) {
                SpecialStageHud_ShowResultBanner(strc2A4, 0);
            } else if (actionB == 0x13) {
                SpecialStageHud_ShowResultBanner(strc2A4, 1);
            }
            break;

        case 3:
            SpecialStageHud_UpdateResultBanner(strc2A4);
            break;

        case 4:
            break;
    }

    if ((ctx->phase == 4) && (strc2A4->goalBannerStage == 0)) {
        SpecialStageHud_ShowGoalBanner(strc2A4, SPSTAGE_LAP_FIRST);
    } else if ((ctx->phase == 6) && (strc2A4->goalBannerStage == 4)) {
        SpecialStageHud_ShowGoalBanner(strc2A4, SPSTAGE_LAP_SECOND);
    } else if ((strc2A4->goalBannerStage != 7) && (strc2A4->goalBannerStage != 0) && (strc2A4->goalBannerStage != 4)) {
        if (strc2A4->goalBannerPos[2] > Q(168)) {
            SpecialStageHud_AbortGoalBanner(strc2A4);
        } else {
            SpecialStageHud_UpdateGoalBanner(strc2A4);
        }
    }
}

void SpecialStageHud_InitCounterSprites(SpecialStageHudLayer *strc2A4)
{
    SpecialStageSession *ctx = strc2A4->ctx;
    const TileLoadEntryAnimFirst16 *tiles = &kSpecialStageDigitTiles[(s8)ctx->ringDigitHundreds];

    SpecialStage_InitSprite(&strc2A4->sprRingHundreds, 0, tiles->tileCount, tiles->animId, 0x1000U, 0x64, 0x10, 1, tiles->variant, 0U);
    tiles = &kSpecialStageDigitTiles[(s8)ctx->ringDigitTens];
    SpecialStage_InitSprite(&strc2A4->sprRingTens, 0, tiles->tileCount, tiles->animId, 0x1000U, 0x6C, 0x10, 1, tiles->variant, 0U);

    tiles = &kSpecialStageDigitTiles[(s8)ctx->ringDigitOnes];
    SpecialStage_InitSprite(&strc2A4->sprRingOnes, 0, tiles->tileCount, tiles->animId, 0x1000U, 0x74, 0x10, 1, tiles->variant, 0U);
    SpecialStage_InitSprite(&strc2A4->sprSlashDivider, 0, 8, 1124, 0x1000U, 120, 0xE, 2, 0U, 0U);

    tiles = &kSpecialStageDigitTiles[(s8)ctx->requiredDigitHundreds];
    SpecialStage_InitSprite(&strc2A4->sprQuotaHundreds, 0, tiles->tileCount, tiles->animId, 0x1000U, 0x7C, 0x18, 1, tiles->variant, 0U);

    tiles = &kSpecialStageDigitTiles[(s8)ctx->requiredDigitTens];
    SpecialStage_InitSprite(&strc2A4->sprQuotaTens, 0, tiles->tileCount, tiles->animId, 0x1000U, 0x84, 0x18, 1, tiles->variant, 0U);

    tiles = &kSpecialStageDigitTiles[(s8)ctx->requiredDigitOnes];
    SpecialStage_InitSprite(&strc2A4->sprQuotaOnes, 0, tiles->tileCount, tiles->animId, 0x1000U, 0x8C, 0x18, 1, tiles->variant, 0U);
}

void SpecialStageHud_DisplayCounter(void)
{
    SpecialStageHudLayer *strc = TASK_PAYLOAD(gRunningTask);
    SpecialStageSession *ctx = strc->ctx;
    SpriteInstance *s;

    if (ctx->frozen == 0) {
        SpecialStageHud_UpdateRingCounter();
    }
    if (ctx->ringDigitHundreds) {
        SpriteDraw_Emit(&strc->sprRingHundreds);
    }

    if (ctx->ringDigitHundreds || ctx->ringDigitTens) {
        SpriteDraw_Emit(&strc->sprRingTens);
    }

    SpriteDraw_Emit(&strc->sprRingOnes);

    SpriteDraw_Emit(&strc->sprSlashDivider);

    if (ctx->requiredDigitHundreds) {
        SpriteDraw_Emit(&strc->sprQuotaHundreds);
    }
    if (ctx->requiredDigitHundreds || ctx->requiredDigitTens) {
        SpriteDraw_Emit(&strc->sprQuotaTens);
    }

    SpriteDraw_Emit(&strc->sprQuotaOnes);
}

void SpecialStageHud_UpdateRingCounter(void)
{
    SpecialStageHudLayer *strc = TASK_PAYLOAD(gRunningTask);
    SpecialStageSession *ctx = strc->ctx;

    const TileLoadEntryAnimFirst16 *digits = &kSpecialStageDigitTiles[ctx->ringDigitHundreds];
    SpriteInstance *s = &strc->sprRingHundreds;
    s->animId = digits->animId;
    s->variant = *(u16 *)&digits->variant;
    SpriteAnim_Step(s);

    digits = &kSpecialStageDigitTiles[ctx->ringDigitTens];
    s = &strc->sprRingTens;
    s->animId = digits->animId;
    s->variant = *(u16 *)&digits->variant;
    SpriteAnim_Step(s);

    digits = &kSpecialStageDigitTiles[ctx->ringDigitOnes];
    s = &strc->sprRingOnes;
    s->animId = digits->animId;
    s->variant = *(u16 *)&digits->variant;
    SpriteAnim_Step(s);

    digits = &kSpecialStageDigitTiles[ctx->requiredDigitHundreds];
    s = &strc->sprQuotaHundreds;
    s->animId = digits->animId;
    s->variant = *(u16 *)&digits->variant;
    SpriteAnim_Step(s);

    digits = &kSpecialStageDigitTiles[ctx->requiredDigitTens];
    s = &strc->sprQuotaTens;
    s->animId = digits->animId;
    s->variant = *(u16 *)&digits->variant;
    SpriteAnim_Step(s);

    digits = &kSpecialStageDigitTiles[ctx->requiredDigitOnes];
    s = &strc->sprQuotaOnes;
    s->animId = digits->animId;
    s->variant = *(u16 *)&digits->variant;
    SpriteAnim_Step(s);

    if (ctx->goalReached == 0) {
        if (ctx->ringCount >= ctx->ringQuota) {
            ctx->goalReached = 1;
            ctx->reserved8D6 = 1;
            ctx->reserved8D7 = 120;
            s = &strc->sprSlashDivider;
            s->animId = ANIMATION_SP_STAGE_RING_COUNTER_BACKDROP;
            s->variant = 1;
            SpriteAnim_Step(s);
        }
    } else {
        if (ctx->ringCount < ctx->ringQuota) {
            ctx->goalReached = 0;
            s = &strc->sprSlashDivider;
            s->animId = ANIMATION_SP_STAGE_RING_COUNTER_BACKDROP;
            s->variant = 0;
            SpriteAnim_Step(s);
        } else {
            s = &strc->sprSlashDivider;
            SpriteAnim_Step(s);
        }
    }
}

void SpecialStageHud_UpdateStartBanner(SpecialStageHudLayer *strc2A4)
{
    SpriteInstance *bannerSprite;
    u16 a;
    u16 splinePos;
    SpriteInstance *s;

    bannerSprite = &strc2A4->sprBanner;
    strc2A4->startBannerPos = (u16)strc2A4->startBannerPos + 0xC0;
    a = MathInterp_SampleBSplineS16(kSpecialStageBannerSlideCurve, strc2A4->startBannerPos) >> 1;
    s = &strc2A4->sprBanner;
    s->x = kSpecialStageBannerOffsets[0][1] + a;
    if (s->x > 0x012B) {
        SpecialStageHud_EndStartBanner(strc2A4);
        return;
    }
    splinePos = (u16)strc2A4->startBannerPos;
    if (((u32)((splinePos - 30001) << 0x10) <= 0x0E0E0000U) || ((u32)splinePos > 0xABC0U)) {
        SpriteAnim_Step(bannerSprite);
    }
    SpriteDraw_Emit(bannerSprite);
}

// TODO: Seems to be unused?
// TODO: Fake-match!
void SpecialStageHud_SavePaletteColors(SpecialStageHudLayer *strc2A4)
{
    u16 tileTable[6][3];
    u8 unusedByte;
    SpriteInstance *s = &strc2A4->sprBannerAux;
    s32 frameFlags = 0;
    u16 *ptr2;
    u16 *ptr;

    // TODO: Remove memcpy
    memcpy(&tileTable, &kSpecialStagePauseTiles, sizeof(tileTable));

    ptr = (void *)tileTable;
#ifndef NON_MATCHING
    SpecialStage_InitSprite(s, 1, *ptr++, *ptr++, frameFlags, DISPLAY_CENTER_X, DISPLAY_CENTER_Y, 0, *(ptr2 = &tileTable[0][2]), 0);
#else
    {
        u16 tileCount = *ptr++;
        u16 animId = *ptr++;
        SpecialStage_InitSprite(s, 1, tileCount, animId, frameFlags, DISPLAY_CENTER_X, DISPLAY_CENTER_Y, 0, *(ptr2 = &tileTable[0][2]), 0);
    }
#endif
    DmaCopy16(3, &gObjPaletteShadow[15 * PAL_BANK_COLORS + 9], strc2A4->palSavedHigh, sizeof(strc2A4->palSavedHigh));
    DmaCopy16(3, &gObjPaletteShadow[15 * PAL_BANK_COLORS + 12], strc2A4->palSavedLow, sizeof(strc2A4->palSavedLow));

    strc2A4->paletteSaved = 1;
}

void SpecialStageHud_ShowGoalBanner(SpecialStageHudLayer *strc2A4, SpecialStageLap lap)
{
    s16 glyphs[5];
    s16 targetRingCount;
    u8 i;
    u8 shortLayout;
    SpecialStageSession *ctx = strc2A4->ctx;

    targetRingCount = kSpecialStageRingGoals[ctx->zone][lap];
    glyphs[0] = 10; // GET
    glyphs[4] = 11; // RINGS
    glyphs[1] = Div(targetRingCount, 100); // Digit of hundreds
    glyphs[2] = (Div(targetRingCount, 10) - (glyphs[1] * 10)); // Digit of tens
    glyphs[3] = Mod(targetRingCount, 10); // Lowest digit
    if (glyphs[1] != 0) {
        shortLayout = 0;
    } else {
        shortLayout = 1;
    }
    for (i = 0; i < ARRAY_COUNT(glyphs); i++) {
        const TileLoadEntryU16AnimFirst *digits = &kSpecialStageBannerTiles[glyphs[i]];
        SpecialStage_InitSprite(&strc2A4->sprBannerDigits[i], 1, digits->tileCount, digits->animId, 0, kSpecialStageBannerOffsets[shortLayout][i], kSpecialStageBannerY[i], 1,
                    digits->variant, 0);
        strc2A4->sprBannerDigits[i].playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    }
    if (strc2A4->goalBannerStage != 0) {
        strc2A4->goalBannerPos[0] = 0;
        strc2A4->goalBannerPos[1] = 0;
        strc2A4->goalBannerPos[2] = 0;
    } else {
        strc2A4->goalBannerPos[0] = 0x7380;
        strc2A4->goalBannerPos[1] = 0x6C80;
        strc2A4->goalBannerPos[2] = 0x6580;
    }
    strc2A4->goalBannerStage += shortLayout + 1;
}

void SpecialStageHud_UpdateGoalBanner(SpecialStageHudLayer *strc2A4)
{
    s16 groupX[ARRAY_COUNT(strc2A4->goalBannerPos)];
    SpriteInstance *s;
    s32 groupIndex;
    u8 layoutIndex;
    u8 i;

    groupIndex = 0;
    strc2A4->goalBannerPos[0] += 0xC0;
    if (strc2A4->goalBannerPos[0] > 0x700U) {
        strc2A4->goalBannerPos[1] += 0xC0;
    }
    if (strc2A4->goalBannerPos[1] > 0x700U) {
        strc2A4->goalBannerPos[2] += 0xC0;
    }

    layoutIndex = (strc2A4->goalBannerStage <= 3) ? strc2A4->goalBannerStage : strc2A4->goalBannerStage - 4;

    for (i = 0; i < ARRAY_COUNT(strc2A4->goalBannerPos); i++) {
        groupX[i] = MathInterp_SampleBSplineS16(kSpecialStageBannerSlideCurve, strc2A4->goalBannerPos[i]) >> 1;
    }

    for (i = 0; i < ARRAY_COUNT(kSpecialStageBannerOffsets[0]); i++) {
        switch (i) {
            case 0:
                groupIndex = 0;
                break;
            case 1:
            case 2:
            case 3:
                groupIndex = 1;
                break;
            case 4:
                groupIndex = 2;
                break;
        }

        s = &strc2A4->sprBannerDigits[i];
        if ((layoutIndex != 2) || (i != 1)) {
            s->x = groupX[groupIndex] + kSpecialStageBannerOffsets[layoutIndex - 1][i];
            if (strc2A4->goalBannerPos[groupIndex] >= 0x7340 && ((u32)(u16)(strc2A4->goalBannerPos[groupIndex] + 0x7F40) > 0x2340U)) {
                SpriteAnim_Step(s);
            }
            SpriteDraw_Emit(s);
        }
    }

    gBlendRegs.ctrlBits = 0x2F40;
    gBlendRegs.alphaWeights = 0x1010;
}

void SpecialStageHud_ShowResultBanner(SpecialStageHudLayer *strc2A4, u8 isBad)
{
    const TileLoadEntryU16AnimFirst *glyph;

    if (isBad == 0) {
        // "GOOD!"
        glyph = &kSpecialStageBannerTiles[12];
    } else {
        // "BAD!"
        glyph = &kSpecialStageBannerTiles[13];
    }

    SpecialStage_InitSprite(&strc2A4->sprResultGlyph, 1, glyph->tileCount, glyph->animId, 0, DISPLAY_CENTER_X, DISPLAY_CENTER_Y, 1, glyph->variant, 0);
    strc2A4->resultBannerPos = 0x7380;
    strc2A4->resultBannerStage++;

    gBlendRegs.ctrlBits = 0x2F40;
    gBlendRegs.alphaWeights = 0x1010;
    gBlendRegs.fadeAmount = 0;
}

void SpecialStageHud_UpdateResultBanner(SpecialStageHudLayer *strc2A4)
{
    SpriteInstance *s;
    s16 x;
    strc2A4->resultBannerPos += 0xC0;
    x = (MathInterp_SampleBSplineS16(kSpecialStageBannerSlideCurve, strc2A4->resultBannerPos) >> 1);
    s = &strc2A4->sprResultGlyph;
    s->x = x;
    s->x += (u16)kSpecialStageBannerOffsets[0][1];
    if (s->x > 0x012C) {
        SpecialStageHud_EndResultBanner(strc2A4);
        return;
    }

    // TODO: These casts are off...
    if ((strc2A4->resultBannerPos >= 0x7340) && (u16)(strc2A4->resultBannerPos + 0x7F40) > 0x2340) {
        SpriteAnim_Step(s);
    }
    SpriteDraw_Emit(s);
}

void SpecialStageHud_OnDestroy(TaskNode *t) { }

void SpecialStageHud_StubA(void) { }

void SpecialStageHud_StubB(void) { }

void SpecialStageHud_InitSprites(SpecialStageHudLayer *strc2A4) { SpecialStageHud_InitCounterSprites(strc2A4); }

void SpecialStageHud_BeginStartBanner(SpecialStageHudLayer *strc2A4)
{
    const u8 pattern = 0; // TODO: Remove magic num!
    const u32 size = 20; // TODO: Remove magic num!
    const AnimIndex anim = ANIMATION_SP_STAGE_START;
    SpriteInstance *s = &strc2A4->sprBanner;
    strc2A4->startBannerActive = 1;
    strc2A4->savedVramCursor = gSpecialStageVramCursor;
    SpecialStage_InitSprite(s, pattern, size, anim, 0U, DISPLAY_CENTER_X, DISPLAY_CENTER_Y, 1, 0U, 0U);
    strc2A4->startBannerPos = 0;
}

void SpecialStageHud_EndStartBanner(SpecialStageHudLayer *strc2A4)
{
    gSpecialStageVramCursor = strc2A4->savedVramCursor;
    strc2A4->savedVramCursor = 0;
    strc2A4->startBannerActive = 0;
    strc2A4->startBannerPos = 0;
}

void SpecialStageHud_SwapCounterPalette(SpecialStageHudLayer *strc2A4)
{
    SpriteInstance *s = &strc2A4->sprBannerAux;
    ColorBits *palA;
    ColorBits *palB;

    if (strc2A4->ctx->paletteSwapFlag == 0) {
        palA = &OBJ_PLTT[15 * PAL_BANK_COLORS + 12];
        palB = &OBJ_PLTT[15 * PAL_BANK_COLORS + 9];
    } else {
        palA = &OBJ_PLTT[15 * PAL_BANK_COLORS + 9];
        palB = &OBJ_PLTT[15 * PAL_BANK_COLORS + 12];
    }

    DmaCopy16(3, strc2A4->palSavedLow, palA, 6);
    DmaCopy16(3, strc2A4->palSavedHigh, palB, 6);

    SpriteDraw_Emit(s);
}

void SpecialStageHud_ClearPaletteSaved(SpecialStageHudLayer *strc2A4)
{
    strc2A4->paletteSaved = 0;
    gSpecialStageGroupVram = NULL;
}

void SpecialStageHud_AbortGoalBanner(SpecialStageHudLayer *strc2A4)
{
    if (strc2A4->goalBannerStage < 4) {
        strc2A4->goalBannerStage = 4;
    } else {
        strc2A4->goalBannerStage = 7;
    }

    gSpecialStageGroupVram = NULL;
    gBlendRegs.ctrlBits = 0xBF;
    gBlendRegs.alphaWeights = 0;
    gBlendRegs.fadeAmount = 0;
}

void SpecialStageHud_EndResultBanner(SpecialStageHudLayer *strc2A4)
{
    strc2A4->resultBannerStage += 1;
    gSpecialStageGroupVram = NULL;
    gBlendRegs.ctrlBits = 0xBF;
    gBlendRegs.alphaWeights = 0;
    gBlendRegs.fadeAmount = 0;
}

void SpecialStageGround_InitTables(SpecialStageGroundLayer *strc)
{
    s16 *ptr;
    s16 identityMatrix[2][4]; // TODO: Possibly BossClearFloorAffine[2] ?
    SpecialStageSession *ctx;
    s32 *rowOut;
    s16 groundScale;
    s16 k;
    s16 i;
    s32 scaled;
    s32 horizonDelta;
    s16 j;
    u8 firstRow;
    void *buffer4;
    s32 *buffer8;
    s32 *bufferC;
    s32 *buffer8_cursor;
    s32 *bufferC_cursor;
    s16 *buffer4_cursor;
    s32 v00, v0, v;

    ctx = strc->ctx;
    horizonDelta = (ctx->horizonY - ctx->perspectiveOriginRow) << 0x10;
    bufferC = EwramHeap_Acquire(0x400U);
    strc->rowScaleTable = bufferC;

    for (i = 0, bufferC_cursor = bufferC; i < 256; i++, bufferC_cursor++) {
        s32 v = i - ctx->perspectiveOriginRow;
        if (v == 0) {
            *bufferC_cursor = 0;
        } else {
            *bufferC_cursor = horizonDelta / v;
        }
    }

    buffer8 = EwramHeap_Acquire(0x400U);
    strc->rowInverseScaleTable = buffer8;

    for (i = 0, buffer8_cursor = buffer8; i < 256; i++, buffer8_cursor++) {
        s32 v = (i - ctx->perspectiveOriginRow);
        if (horizonDelta == 0) {
            *buffer8_cursor = 0;
        } else {
            *buffer8_cursor = v / horizonDelta;
        }
    }

    firstRow = ctx->firstRow;
    rowOut = (s32 *)&ctx->rowTable[firstRow];

    for (j = firstRow, groundScale = (s16)ctx->groundScale; j < 256; j++) {
        scaled = (s32)(strc->rowScaleTable[j] * groundScale) >> 8;
        v00 = -ctx->horizonCenterX;
        v0 = v00;
        v0 *= scaled;
        v = -(ctx->horizonY - j);
        scaled *= v;
        *rowOut++ = ((-(v0 * 2)) >> 8) * groundScale;
        *rowOut++ = ((-(scaled * 4)) >> 8) * groundScale;
    }

    buffer4 = EwramHeap_Acquire(0x1000U);
    strc->hblankBuffer = buffer4;
    gHBlankScrollFront = buffer4;
    buffer4_cursor = buffer4;
    ptr = (s16 *)identityMatrix;
    memset(identityMatrix, 0, sizeof(identityMatrix));
    v00 = 0x100;
    ptr[0] = v00;
    ptr[3] = v00;

    for (k = 0; k < 256; k++, buffer4_cursor += 8) {
        CpuSet(identityMatrix[0], buffer4_cursor, sizeof(identityMatrix[0]));
        buffer4_cursor[6] = (k << 8);
    }

    SpecialStageGround_PostInit(strc);
}

void SpecialStageGround_TaskUpdate(void)
{
    s32 sinAngle;
    s32 groundScaleVal;
    s16 skyRow;
    s16 skyRows;
    s32 scaleSigned;
    s16 *centerPtr;
    s16 *unusedShortPtr;
    s32 *unusedWordPtr;
    s32 offsetX;
    s16 tableIndex;
    s32 scaleHi;
    s32 scaledCos;
    s32 rowScale;
    s32 rowScaleHi;
    s32 negSin;
    s32 rowDepthHi;
    s32 offsetXHi;
    s32 cosAngle;
    u16 angle;
    s16 scanline;
    void *ioData;
    SpecialStageGroundLayer *strc = TASK_PAYLOAD(gRunningTask);
    SpecialStageSession *ctx = strc->ctx;
    SpecialStageCameraState *taskC = TASK_PAYLOAD(ctx->cameraTask);

    gHBlankDmaBytes = sizeof(BossClearFloorAffine);
    gHBlankDmaDest = (void *)&REG_BG2PA;
    gHBlankScrollFront = strc->hblankBuffer;
    strc->qScrollY += 0x55000;

    // TODO: CLAMP macro to match?
    scanline = I(taskC->qBaseAltitude);
    if (scanline < 20) {
        scanline = 20;
    } else if (scanline > 120) {
        scanline = 120;
    }

    ioData = (BossClearFloorAffine *)gHBlankScrollFront;
    angle = ctx->viewAngle;
    sinAngle = SIN(angle) * 4;
    cosAngle = COS(angle) * 4;
    groundScaleVal = (s32)(u16)ctx->groundScale;
    {
        BossClearFloorAffine bgAffine;
        BossClearFloorAffine *pBgAffine = &bgAffine;
        memset(&bgAffine, 0, sizeof(bgAffine));
        pBgAffine->affineA = 0x100;
        pBgAffine->affineD = 0x100;
        skyRows = ((s32)(120 - scanline) >> 2) + 60;
        gCoreFlags |= SYS_FLAG_HBLANK_BUFFER_COPY;

        skyRow = 90 - skyRows;
        scanline = 0;
        while ((scanline < skyRows)) {
            CpuSet(&bgAffine, ioData, 8U);
            ((BossClearFloorAffine *)ioData)->originYLow = (s16)(skyRow << 8);
            ioData = ((BossClearFloorAffine *)ioData) + 1;
            scanline++;
            skyRow++;
        }
    }

    ioData = gHBlankScrollFront;
    tableIndex = 0x3C;
    ioData = (void *)&((BossClearFloorAffine *)ioData)[skyRows];
    while (scanline < DISPLAY_HEIGHT) {
        s32 vx, vy;
        s32 v;
        scaleSigned = (s32)(s16)groundScaleVal;
        centerPtr = &ctx->horizonCenterX;
        negSin = 0 - sinAngle;

        rowScale = strc->rowScaleTable[tableIndex] * scaleSigned;
        scaleHi = rowScale >> 8;
        offsetX = -centerPtr[0] * scaleHi;
        v = ((scanline - ctx->horizonY) * scaleHi) * 2;
        rowScaleHi = rowScale >> 0x10;
        scaledCos = (s32)(rowScaleHi * cosAngle) >> 0x10;
#ifndef NON_MATCHING
        // NOTE: Modern compilers don't like this.
        // TODO: Use a macro instead!
        /* bg2pa */ *((s16 *)ioData)++ = (s16)scaledCos;
        /* bg2pb */ *((s16 *)ioData)++ = (s16)((s32)(sinAngle * rowScaleHi) >> 0x10);
        /* bg2pc */ *((s16 *)ioData)++ = (s16)((s32)(rowScaleHi * negSin) >> 0x10);
        /* bg2pd */ *((s16 *)ioData)++ = (s16)scaledCos;
#else
        {
            s16 *ioDataS16 = ioData;
            /* bg2pa */ *ioDataS16++ = (s16)scaledCos;
            /* bg2pb */ *ioDataS16++ = (s16)((s32)(sinAngle * rowScaleHi) >> 0x10);
            /* bg2pc */ *ioDataS16++ = (s16)((s32)(rowScaleHi * negSin) >> 0x10);
            /* bg2pd */ *ioDataS16++ = (s16)scaledCos;
        }
#endif
        rowDepthHi = (s32)(v) >> 0x10;
        vx = sinAngle * rowDepthHi;
        offsetXHi = offsetX >> 0x10;
        vx += offsetXHi * cosAngle;
        vx += ctx->qCamX;
        vy = offsetXHi * negSin;
        vy += rowDepthHi * cosAngle;
        vy += strc->qScrollY;
        /* bg2px */ ((PointS32 *)ioData)->x = vx >> 8;
        /* bg2py */ ((PointS32 *)ioData)->y = (((u32)vy << 8) >> 16) | 0x20000;
        ioData += sizeof(PointS32);
        scanline++;
        tableIndex++;
    }
}

void SpecialStageGround_UpdateBackdrop(void)
{
    s16 i;

    SpecialStageGroundLayer *strc = TASK_PAYLOAD(gRunningTask);
    SpecialStageSession *ctx = strc->ctx;
    u8 *index = &ctx->zone;
    s16 bgSpriteCount = kSpecialStageBgSpriteCounts[*index];

    u8 *unk8BC = (u8 *)&ctx->viewAngle;
    gBgScrollShadow[1][0] = -(*unk8BC);
    gBgScrollShadow[1][1] = 0x30;

    if (ctx->frozen != 1) {
        for (i = 0; i < bgSpriteCount; i++) {
            SpriteInstance *s = &strc->sprGroundTiles[i];
            BgAnim_StepSprite(s);
            BgLayer_QueueSprite(s);
        }
    }
}

TaskNode *SpecialStageGround_Create(SpecialStageSession *strc)
{
    AnimIndex tilemapIds[7];
    TaskNode *t;
    SpecialStageGroundLayer *task0;
    const s32 charBase = 1;
    const s32 screenBase = 16;

    memcpy(&tilemapIds, &kSpecialStageGroundTilemaps, sizeof(tilemapIds));
    t = Tasks_Spawn(SpecialStageGround_TaskUpdate, sizeof(SpecialStageGroundLayer), 0x8000U, 0U, SpecialStageGround_OnDestroy);
    task0 = TASK_PAYLOAD(t);
    task0->ctx = strc;
    task0->hblankBuffer = 0;
    task0->rowInverseScaleTable = 0;
    task0->rowScaleTable = 0;
    task0->qScrollY = 0;
    SpecialStage_InitBackground(&task0->bgGround, charBase, screenBase, tilemapIds[strc->zone], 0x80, 0x80, 0, 2, 0, 0);
    SpecialStageGround_InitTables(task0);
    return t;
}

void SpecialStageGround_OnDestroy(TaskNode *t)
{
    SpecialStageGroundLayer *groundData = TASK_PAYLOAD(t);

    if (groundData->rowInverseScaleTable != NULL) {
        EwramHeap_Release(groundData->rowInverseScaleTable);
    }

    if (groundData->rowScaleTable != NULL) {
        EwramHeap_Release(groundData->rowScaleTable);
    }

    if (groundData->hblankBuffer != NULL) {
        EwramHeap_Release(groundData->hblankBuffer);
    }
}

void SpecialStageGround_PostInit(SpecialStageGroundLayer *strc) { }

TaskNode *SpecialStagePlayer_Create(SpecialStageSession *ctx)
{
    SpecialStagePlayerState *unusedPlayer;
    u8 *characterPtr;
    SpriteInstance *unusedSprite;
    s16 animTileCount;
    s32 unusedValue;
    u16 unusedWord;
    u8 *unusedBytePtr;
    u8 unusedByte;
    u8 zoneIndex;
    SpecialStagePlayerState *strc;
    struct TaskNode *t;

    const SpecialStagePlayerAnim *animLists[PLAYABLE_COUNT]
        = { &kSpecialStageTornadoAnimsSonic[0], &kSpecialStageTornadoAnimsCream[0], &kSpecialStageTornadoAnimsTails[0], &kSpecialStageTornadoAnimsKnuckles[0],
            &kSpecialStageTornadoAnimsAmy[0] };
    SpecialStagePlayerAnim multiplierAnim = { ANIMATION_SP_STAGE_MULTIPLIER, 0, 2, 0x10, 0 };

    zoneIndex = ctx->zone;
    t = Tasks_Spawn(SpecialStagePlayer_TaskIntro, sizeof(SpecialStagePlayerState), 0x9000U, 0U, NULL);
    strc = TASK_PAYLOAD(t);
    strc->ctx = ctx;
    strc->reserved4 = 0;
    strc->qPosX = kSpecialStageStartPositions[zoneIndex][0] << 16;
    strc->qPosDepth = kSpecialStageStartPositions[zoneIndex][1] << 16;
    strc->qAltitude = 0;
    strc->action = 0;
    strc->lastAction = 0;
    strc->atLateralLimit = 0;
    strc->animTable = animLists[ctx->character];
    characterPtr = &ctx->character;
    animTileCount = SpecialStage_MeasureAnimTileCount(strc->animTable);
    strc->playerTileBase = gSpecialStageVramCursor;
    gSpecialStageVramCursor += animTileCount * TILE_SIZE_4BPP;
    SpecialStagePlayer_InitSprite(&strc->sprPlayer, strc->playerTileBase, ctx->horizonY, 9U, strc->animTable);
    SpecialStagePlayer_InitSprite(&strc->sprMultiplierBadge, gSpecialStageVramCursor, 0, 4U, &multiplierAnim);
    gSpecialStageVramCursor += (multiplierAnim.tileCount * TILE_SIZE_4BPP);
    strc->qVelX = 0;
    strc->reserved98 = 0;
    strc->qVelAltitude = 0;
    strc->screenX = 120;
    strc->screenY = 120;
    strc->ringMultiplier = 1;
    strc->qBoostSpeed = 0;
    strc->damagePending = 0;
    strc->boostPending = 0;
    strc->inputLocked = 0;
    strc->hurtTimer = 0;
    strc->actionTimer = 0;
    strc->multiplierBadgeTimer = 0;

    switch (*characterPtr) {
        case 0:
            SpecialStage_InitSprite(&strc->sprPlayerFx, 0, 4, 154, 0x1000U, 0x14, 0x14, 8, 0U, 0U);
            break;
        case 1:
            SpecialStage_InitSprite(&strc->sprPlayerFx, 0, 4, 317, 0x1000U, 0x14, 0x14, 8, 0U, 0U);
            break;
        case 2:
            SpecialStage_InitSprite(&strc->sprPlayerFx, 0, 4, 480, 0x1000U, 0x14, 0x14, 8, 0U, 0U);
            break;
        case 3:
            SpecialStage_InitSprite(&strc->sprPlayerFx, 0, 4, 643, 0x1000U, 0x14, 0x14, 8, 0U, 0U);
            break;
        case 4:
            SpecialStage_InitSprite(&strc->sprPlayerFx, 0, 4, 806, 0x1000U, 0x14, 0x14, 8, 0U, 0U);
            break;
    }
    return t;
}

void SpecialStagePlayer_TaskIntro(void)
{
    SpecialStagePlayerState *task8 = TASK_PAYLOAD(gRunningTask);
    SpecialStageSession *ctx = task8->ctx;
    SpecialStageCameraState *taskC = TASK_PAYLOAD(ctx->cameraTask);
    task8->qPosX += task8->qVelX;
    task8->qPosDepth += 0x1BF00;
    ctx->qCamDepth = task8->qPosDepth;

    if (ctx->frozen == 0) {
        task8->qAltitude = taskC->qBaseAltitude;
        task8->action = 0;

        SpecialStagePlayer_ProcessEvents();
    } else {
        SpecialStagePlayer_UpdateDisabled();
    }

    SpecialStagePlayer_DisplayIntroSprite(task8);

    if (taskC->timer > 300) {
        taskC->timer = 0U;
        gRunningTask->entryFn = SpecialStagePlayer_TaskMain;
    }
}

void SpecialStagePlayer_TaskMain(void)
{
    SpecialStagePlayerState *task8 = TASK_PAYLOAD(gRunningTask);
    SpecialStageSession *ctx = task8->ctx;
    TaskEntryFn tasks[24] = { SpecialStagePlayer_ProcessEvents, SpecialStagePlayer_UpdateDisabled, SpecialStagePlayer_UpdateIdle, SpecialStagePlayer_UpdateDrift, SpecialStagePlayer_UpdateDrift, SpecialStagePlayer_UpdateJump, SpecialStagePlayer_UpdateHurt, SpecialStagePlayer_UpdateBoost,
                           SpecialStagePlayer_UpdateBoostEnd, SpecialStagePlayer_UpdateRise, SpecialStagePlayer_UpdateRisen, SpecialStagePlayer_UpdateLap1End, SpecialStagePlayer_UpdateLap1Success, SpecialStagePlayer_UpdateLap1Success, SpecialStagePlayer_UpdateLap1Fail, SpecialStagePlayer_UpdateLap1Fail,
                           SpecialStagePlayer_UpdateLap2End, SpecialStagePlayer_UpdateLap2Success, SpecialStagePlayer_UpdateLap2Success, SpecialStagePlayer_UpdateEmeraldGet, SpecialStagePlayer_UpdateEmeraldGet, SpecialStagePlayer_UpdateLap2Fail, SpecialStagePlayer_UpdateLap2Fail, NULL };
    task8->qPosX += task8->qVelX;
    task8->qPosDepth += 0x1BF00;
    ctx->qCamDepth = task8->qPosDepth;

    if (task8->qBoostSpeed != 0) {
        task8->ringMultiplier = 2;
    } else {
        task8->ringMultiplier = 1;
    }

    if (ctx->frozen == 0) {
        if (ctx->phase != 7) {
            // TODO: ASSERT((task8->unkAC + 2) < ARRAY_COUNT(tasks))
            tasks[task8->action + 2]();
            tasks[0]();
        }

        SpecialStagePlayer_UpdateSprite();

        if (!(2 & task8->hurtTimer)) {
            SpriteDraw_Emit(&task8->sprPlayer);
        }
    } else {
        tasks[1]();
        SpecialStagePlayer_UpdateSprite();
        SpriteDraw_Emit(&task8->sprPlayer);
    }

    if ((task8->action != 9) && (task8->action != 0xE)) {
        task8->lastAction = task8->action;
    }
}

void SpecialStagePlayer_UpdateSprite(void)
{
    s16 screenXVal;
    u32 animSpeedVal;
    SpriteInstance *s;
    s16 unusedShort;
    s32 absVelX;
    const SpecialStagePlayerAnim *animData;
    u16 unusedWord;
    u16 screenXRaw;
    SpecialStageCameraState *taskC;
    s16 screenYVal;
    u32 animSpeedRaw;
    SpecialStagePlayerState *task8 = TASK_PAYLOAD(gRunningTask);

    taskC = TASK_PAYLOAD(task8->ctx->cameraTask);

    if ((task8->action == 9) || (task8->action == 0xE)) {
        animData = &task8->animTable[task8->lastAction];
    } else {
        animData = &task8->animTable[task8->action];
    }
    screenXRaw = 240 - ((s32)((task8->qPosX + 0xFE1B0000) * 0x47) >> 0x14);
    screenXVal = (s32)screenXRaw;
    task8->screenX = screenXVal;
    if ((u32)(u16)(task8->action - 1) <= 1U) {
        absVelX = task8->qVelX;
        if (absVelX < 0) {
            absVelX = 0 - absVelX;
        }
        animSpeedRaw = (u32)(absVelX << 6) >> 0x10;
    } else {
        animSpeedRaw = 0x10;
    }
    animSpeedVal = animSpeedRaw;
    if (SpecialStagePlayer_IsSteerable()) {
#ifndef NON_MATCHING
        register s32 a asm("r1");
        register s32 b asm("r0");
#else
        s32 a;
        s32 b;
#endif
        b = taskC->qLateralPos;
        a = task8->qPosX;
        b -= a;
        a = b * 5;
        b = SIN((u32)(taskC->qRoll << 14) >> 22);
        a >>= 0x11;
        b *= a;
        b <<= 2;
        a = I(task8->qAltitude);
        b >>= 16;
        screenYVal = b + a;

        if (task8->atLateralLimit != 0) {
            task8->sprPlayer.lastVariantId = -1;
            animData = task8->animTable;
        }
    } else {
        screenYVal = (task8->qAltitude >> 8);
    }

    task8->screenY = screenYVal;
    if (task8->multiplierBadgeTimer != 0) {
        task8->multiplierBadgeTimer -= 1;
        s = &task8->sprMultiplierBadge;
        s->x = screenXVal - 8;
        s->y = screenYVal - 20;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
    SpecialStagePlayer_SetAnim(&task8->sprPlayer, (s16)animSpeedVal, (s16)screenXVal, screenYVal, animData);
    if (task8->action == 5 || task8->action == 6) {
        task8->sprPlayer.frameFlags &= 0xFFFFCFFF;
    }

    if (task8->action == 17 || task8->action == 18) {
        s = &task8->sprPlayerFx;
        s->x = (s16)screenXVal;
        s->y = (s16)screenYVal;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void SpecialStagePlayer_ProcessEvents(void)
{
    SpecialStagePlayerState *task8 = TASK_PAYLOAD(gRunningTask);
    SpecialStageCameraState *taskC = TASK_PAYLOAD(task8->ctx->cameraTask);
    task8->qVelX = (task8->qVelX * 29) >> 5;

    if (task8->inputLocked != 0) {
        task8->hurtTimer = 120;
        task8->sprPlayer.lastVariantId = -1;
        task8->qVelX = 0;
        task8->damagePending = 0;
        task8->boostPending = 0;
        task8->qBoostSpeed = 0;
    } else if (task8->damagePending != 0) {
        task8->hurtTimer = 120;
        task8->qVelAltitude = -0x400;
        task8->action = 4;
        task8->sprPlayer.lastVariantId = -1;
        task8->qVelX = 0;
        task8->damagePending = 0;
        task8->boostPending = 0;
        task8->qBoostSpeed = 0;
    }

    if (task8->hurtTimer != 0) {
        if (task8->inputLocked == 0) {
            task8->hurtTimer--;
        }

        task8->boostPending = 0;
    }

    if ((task8->boostPending != 0) && SpecialStagePlayer_IsSteerable()) {
        if (task8->qBoostSpeed == 0) {
            SpecialStageCamera_BeginBoost(task8->ctx, 1);
            taskC->qLateralPos = task8->qPosX;

            if (taskC->qLateralPos < 0x01F00000) {
                taskC->qLateralPos = 0x01F00000;
            } else if (taskC->qLateralPos > 0x020F0000) {
                taskC->qLateralPos = 0x020F0000;
            }
        }

        task8->qBoostSpeed = 0xC800;
        task8->action = 5;
        task8->sprPlayer.lastVariantId = -1;
        task8->qVelX = 0;
        task8->boostPending = 0;
    }
}

void SpecialStagePlayer_UpdateLap1End(void)
{
    s32 unusedValue;
    s32 velY;
    s32 altitude;
    s8 *unusedPtr;
    SpecialStageCameraState *taskC;
    SpecialStageSession *ctx;

    SpecialStagePlayerState *task8 = TASK_PAYLOAD(gRunningTask);
    ctx = task8->ctx;
    taskC = TASK_PAYLOAD(ctx->cameraTask);
    altitude = task8->qAltitude;
    velY = task8->qVelAltitude;
    velY += 0x30;
    altitude += velY;
    task8->qVelX = 0;
    task8->qBoostSpeed = 0;

    if (altitude >= taskC->qBaseAltitude) {
        altitude = taskC->qBaseAltitude;
        velY = 0;
        task8->actionTimer = 0;
        taskC->qBounceOffset = 0;
        taskC->qBounceVel = 0;
        if (ctx->ringCount >= ctx->ringQuota) {
            task8->action = 0xA;
            task8->sprPlayer.lastVariantId = -1;
        } else {
            velY = -Q(4);
            task8->action = 0xC;
            task8->sprPlayer.lastVariantId = -1;
        }
    }
    task8->qAltitude = altitude;
    task8->qVelAltitude = velY;
}

void SpecialStagePlayer_UpdateLap1Fail()
{
    s32 velY;
    u16 unusedWord;
    SpecialStagePlayerState *task8 = TASK_PAYLOAD(gRunningTask);
    u16 *unkAC = &task8->action;
    s32 *altitudePtr = &task8->qAltitude;
    s32 altitude = *altitudePtr;

    velY = task8->qVelAltitude;
    velY += 0x30;
    altitude += velY;
    *altitudePtr = altitude;
    task8->qVelAltitude = velY;

    if (*unkAC == 0xC) {
        if (++task8->actionTimer > 0xB4U) {
            task8->actionTimer = 0;
            task8->action = 0xD;
        }
    }
}

void SpecialStagePlayer_UpdateLap1Success(void)
{
    SpecialStageSession *ctx;
    s32 zeroValue;
    s32 unusedValue;
    u16 ringsRaw;
    SpecialStagePlayerState *task8 = TASK_PAYLOAD(gRunningTask);

    ctx = task8->ctx;
    if (task8->action == 0xA) {
        s32 a, b;
        task8->actionTimer += 1;
        if (ctx->ringQuota < kSpecialStageRingGoals[ctx->zone][SPSTAGE_LAP_SECOND]) {
            s32 ringsSigned;
            ringsRaw = (u16)ctx->ringQuota + 1;
            ctx->ringQuota = (s16)ringsRaw;
            ringsSigned = (s16)ringsRaw;
            ctx->requiredDigitHundreds = Div(ringsSigned, 100);
            ctx->requiredDigitTens = Div(ringsSigned, 10) - (ctx->requiredDigitHundreds * 10);
            ctx->requiredDigitOnes = Mod(ringsSigned, 10);
        }
        if (task8->actionTimer > 0x168U) {
            zeroValue = 0;
            task8->actionTimer = zeroValue;
            task8->action = zeroValue;
            ringsRaw = (u16)kSpecialStageRingGoals[ctx->zone][SPSTAGE_LAP_SECOND];
            unusedValue = ringsRaw;
            ctx->ringQuota = (s16)unusedValue;
            zeroValue = unusedValue << 16;
            zeroValue >>= 16;
            ctx->requiredDigitHundreds = (s8)Div(zeroValue, 100);
            ctx->requiredDigitTens = Div(zeroValue, 10) - (ctx->requiredDigitHundreds * 10);
            ctx->requiredDigitOnes = (u8)Mod(zeroValue, 10);
        }
    }
}

void SpecialStagePlayer_UpdateLap2End()
{
    s32 velY;
    SpecialStagePlayerState *task8 = TASK_PAYLOAD(gRunningTask);
    SpecialStageSession *ctx = task8->ctx;
    SpecialStageCameraState *camera = TASK_PAYLOAD(ctx->cameraTask);
    s32 altitude = task8->qAltitude;
    velY = task8->qVelAltitude;
    velY += 0x30;
    altitude += velY;
    task8->qVelX = 0;
    task8->qBoostSpeed = 0;

    if (altitude >= camera->qBaseAltitude) {
        altitude = camera->qBaseAltitude;
        velY = 0;
        task8->actionTimer = 0;
        camera->qBounceOffset = 0;
        camera->qBounceVel = 0;
        if (ctx->ringCount >= ctx->ringQuota) {
            task8->action = 0xF;
            task8->sprPlayer.lastVariantId = -1;
            m4aSongNumStart(BGM_SPECIAL_STAGE_CLEAR);
        } else {
            velY = -0x400;
            task8->action = 0x13;
            task8->sprPlayer.lastVariantId = -1;
        }
    }
    task8->qAltitude = altitude;
    task8->qVelAltitude = velY;
}

void SpecialStagePlayer_UpdateLap2Fail()
{
    s32 velY;
    SpecialStagePlayerState *task8 = TASK_PAYLOAD(gRunningTask);
    u16 *unkAC = &task8->action;
    s32 *altitudePtr = &task8->qAltitude;
    s32 unk90Val = *altitudePtr;

    velY = task8->qVelAltitude;
    velY += 0x30;
    *altitudePtr = unk90Val + velY;
    task8->qVelAltitude = velY;

    if (*unkAC == 0x13) {
        if (++task8->actionTimer > 0xB4U) {
            task8->actionTimer = 0;
            task8->action = 0x14;
        }
    }
}

void SpecialStagePlayer_UpdateLap2Success(void)
{
    SpecialStagePlayerState *task8 = TASK_PAYLOAD(gRunningTask);

    SpecialStageCameraState *taskC = TASK_PAYLOAD(task8->ctx->cameraTask);
    if (task8->action == 0xF) {
        if (++task8->actionTimer > 0x0168) {
            task8->actionTimer = 0U;
            task8->action = 0x10U;
        }
        task8->qPosX += ((0x01FFC000 - task8->qPosX) * 8) >> 8;
        task8->qAltitude += (0x7800 - task8->qAltitude) >> 5;
        taskC->qLateralPos += ((0x01FFC000 - taskC->qLateralPos) * 8) >> 8;
        taskC->qBaseAltitude += (0x7800 - taskC->qBaseAltitude) >> 5;
    } else {
        task8->actionTimer = 0U;
        task8->action = 0x11U;
        task8->sprPlayer.lastVariantId = -1;
    }
}

void SpecialStagePlayer_UpdateBoost(void)
{
    s16 *unusedPtr;
    s32 unusedValue;
    s32 stepUpX;
    s32 stepDownX;
    s32 unusedValue2;
    s32 playerX;
    s32 targetX;
    s32 unusedValue3;
    s32 altitude;
    s32 finished;

    SpecialStagePlayerState *task8 = TASK_PAYLOAD(gRunningTask);
    SpecialStageSession *ctx = task8->ctx;
    SpecialStageCameraState *camera = TASK_PAYLOAD(ctx->cameraTask);
    SpecialStageGroundLayer *ground = TASK_PAYLOAD(ctx->groundTask);
    altitude = task8->qAltitude;
    finished = 0;
    task8->qPosDepth += task8->qBoostSpeed;
    ground->qScrollY += task8->qBoostSpeed * 4;
    task8->qBoostSpeed--;
    if ((s32)(0xC800 - task8->qBoostSpeed) > 0xB0) {
        task8->qBoostSpeed -= 0x400;
        if (task8->qBoostSpeed <= 0) {
            finished = 1;
        }
    }
    playerX = task8->qPosX;
    targetX = camera->qLateralPos;
    if (playerX < targetX) {
        stepUpX = playerX + 0x20000;
        task8->qPosX = stepUpX;
        if (stepUpX > (s32)camera->qLateralPos) {
            task8->qPosX = camera->qLateralPos;
        }
    } else if (playerX > targetX) {
        stepDownX = playerX - 0x20000;
        task8->qPosX = stepDownX;
        if (stepDownX < (s32)camera->qLateralPos) {
            task8->qPosX = camera->qLateralPos;
        }
    }

    if (DPAD_LEFT & gHeldKeys) {
        if ((camera->qLateralPos + 0x8000) < 0x020F0000) {
            task8->qPosX += 0x8000;
            camera->qLateralPos += 0x8000;
        }
    } else if (DPAD_RIGHT & gHeldKeys) {
        if ((camera->qLateralPos - 0x8000) > 0x01F00000) {
            task8->qPosX -= 0x8000;
            camera->qLateralPos -= 0x8000;
        }
    }

    if (DPAD_DOWN & gHeldKeys) {
        altitude += 0x180;
        if (altitude > 0x7800) {
            altitude = 0x7800;
        }
    } else if (DPAD_UP & gHeldKeys) {
        altitude -= 0x180;
        if (altitude < 0x1400) {
            altitude = 0x1400;
        }
    }
    task8->qAltitude = altitude;
    camera->qBaseAltitude = altitude;

    if (finished != 0) {
        task8->boostEndTimer = 0x14;
        task8->qBoostSpeed = 0;
        task8->qVelX = 0;
        task8->action = 6;
        task8->sprPlayer.lastVariantId = -1;
    }
}

void SpecialStagePlayer_UpdateBoostEnd(void)
{
    SpecialStagePlayerState *task8 = TASK_PAYLOAD(gRunningTask);
    SpecialStageSession *ctx = task8->ctx;
    SpecialStageCameraState *camera = TASK_PAYLOAD(ctx->cameraTask);
    SpecialStageGroundLayer *ground = TASK_PAYLOAD(ctx->groundTask);
    s32 altitude = task8->qAltitude;
    s32 finished = 0;

    if (--task8->boostEndTimer <= 0) {
        finished = 1;
    }

    if (task8->qPosX < camera->qLateralPos) {
        task8->qPosX += 0x20000;
        if (task8->qPosX > camera->qLateralPos) {
            task8->qPosX = camera->qLateralPos;
        }
    } else if (task8->qPosX > camera->qLateralPos) {
        task8->qPosX -= 0x20000;
        if (task8->qPosX < camera->qLateralPos) {
            task8->qPosX = camera->qLateralPos;
        }
    }

    if (DPAD_LEFT & gHeldKeys) {
        if ((camera->qLateralPos + 0x8000) < 0x020F0000) {
            task8->qPosX += 0x8000;
            camera->qLateralPos += 0x8000;
        }
    } else if (DPAD_RIGHT & gHeldKeys) {
        if ((camera->qLateralPos - 0x8000) > 0x01F00000) {
            task8->qPosX -= 0x8000;
            camera->qLateralPos -= 0x8000;
        }
    }

    if (DPAD_DOWN & gHeldKeys) {
        altitude += 0x180;
        if (altitude > 0x7800) {
            altitude = 0x7800;
        }
    } else if (DPAD_UP & gHeldKeys) {
        altitude -= 0x180;
        if (altitude < 0x1400) {
            altitude = 0x1400;
        }
    }
    task8->qAltitude = altitude;
    camera->qBaseAltitude = altitude;

    if (finished != 0) {
        task8->boostEndTimer = 0;
        task8->qVelX = 0;
        task8->action = 0;
        task8->sprPlayer.lastVariantId = -1;
    }
}

void SpecialStagePlayer_UpdateIdle(void)
{
    SpecialStagePlayerState *task8 = TASK_PAYLOAD(gRunningTask);
    SpecialStageSession *ctx = task8->ctx;
    SpecialStageCameraState *camera = TASK_PAYLOAD(ctx->cameraTask);
    u16 nextAction = 0;

    if (ctx->phase > 4U) {
        if (task8->atLateralLimit == 0) {
            if (0x20 & gHeldKeys) {
                nextAction = 1;
                task8->sprPlayer.lastVariantId = -1;
            } else if (0x10 & gHeldKeys) {
                nextAction = 2;
                task8->sprPlayer.lastVariantId = -1;
            }
        } else if (task8->qPosX <= 0x01E50000) {
            if (0x20 & gHeldKeys) {
                nextAction = 1;
                task8->sprPlayer.lastVariantId = -1;
            }
        } else if (task8->qPosX >= 0x021B0000) {
            if (0x10 & gHeldKeys) {
                nextAction = 2;
                task8->sprPlayer.lastVariantId = -1;
            }
        }
        if (gKeysDown & gStageData.padLayout.keyJump) {
            nextAction = 3;
            task8->sprPlayer.lastVariantId = -1;
            task8->qVelAltitude = -0x400;
            camera->qBounceVel = 0x300;
            m4aSongNumStart(SFX_JUMP);
        }
    }
    task8->qAltitude = camera->qBaseAltitude;
    task8->action = nextAction;
}

void SpecialStagePlayer_UpdateDrift(void)
{
    SpecialStagePlayerState *task8 = TASK_PAYLOAD(gRunningTask);
    SpecialStageCameraState *taskC = TASK_PAYLOAD(task8->ctx->cameraTask);
    u16 nextAction = task8->action;

    if (DPAD_LEFT & gHeldKeys) {
        task8->qVelX += 0xA80;
    } else if (DPAD_RIGHT & gHeldKeys) {
        task8->qVelX -= 0xA80;
    }

    if (task8->qPosX <= 0x01E50000) {
        task8->atLateralLimit = 1;
        task8->qPosX = 0x01E50000;
    } else if (task8->qPosX >= 0x021B0000) {
        task8->atLateralLimit = 1;
        task8->qPosX = 0x021B0000;
    }

    if ((ABS(task8->qVelX) < 0x4FF) && !(DPAD_SIDEWAYS & gHeldKeys)) {
        nextAction = 0;
        task8->sprPlayer.lastVariantId = -1;
        task8->qVelX = 0;
    } else {
        if (task8->qVelX > 0) {
            nextAction = 2;
        } else if (task8->qVelX < 0) {
            nextAction = 1;
        }
    }

    if (gKeysDown & gStageData.padLayout.keyJump) {
        nextAction = 3;
        task8->sprPlayer.lastVariantId = -1;
        task8->qVelAltitude = -0x400;
        taskC->qBounceVel = 0x300;
        m4aSongNumStart(SFX_JUMP);
    }
    task8->qAltitude = taskC->qBaseAltitude;
    task8->action = nextAction;
}

void SpecialStagePlayer_UpdateJump(void)
{
    SpecialStagePlayerState *task8 = TASK_PAYLOAD(gRunningTask);
    SpecialStageCameraState *taskC = TASK_PAYLOAD(task8->ctx->cameraTask);
    u16 nextAction = task8->action;
    s32 altitude = task8->qAltitude;
    s32 velY = task8->qVelAltitude;

    velY += 0x30;
    altitude += velY;

    if (velY < 0) {
        if (gHeldKeys & gStageData.padLayout.keyJump) {
            velY -= 0x10;
        }
    }

    if (0x20 & gHeldKeys) {
        task8->qVelX += 0xA80;
    } else if (0x10 & gHeldKeys) {
        task8->qVelX -= 0xA80;
    }

    if (task8->qPosX < 0x01E50000) {
        task8->qPosX = 0x01E50000;
    } else if (task8->qPosX > 0x021B0000) {
        task8->qPosX = 0x021B0000;
    }

    if (altitude >= taskC->qBaseAltitude) {
        altitude = taskC->qBaseAltitude;
        velY = 0;

        if (task8->qVelX == 0) {
            nextAction = 0;
        } else if (task8->qVelX > 0) {
            nextAction = 2;
        } else if (task8->qVelX < 0) {
            nextAction = 1;
        }
        taskC->qBounceOffset = 0;
        taskC->qBounceVel = 0;
    }

    task8->qAltitude = altitude;
    task8->qVelAltitude = velY;
    task8->action = nextAction;
}

void SpecialStagePlayer_InitSprite(SpriteInstance *s, u16 *vram, s16 yPos, u8 oamOrder, const SpecialStagePlayerAnim *animData)
{
    u32 frameFlags = FRAME_BIT_FIELD(PRIORITY, 1) | FRAME_BIT_FIELD(OBJ_MODE, 0);

    if (SPSTAGE_ANIM_FLIP_H & animData->flags) {
        frameFlags |= FRAME_BIT_MASK_X_FLIP;
    }
    if (SPSTAGE_ANIM_FLIP_V & animData->flags) {
        frameFlags |= FRAME_BIT_MASK_Y_FLIP;
    }
    s->tiles = (u8 *)vram;
    s->animId = animData->animId;
    s->frameFlags = frameFlags;
    s->x = DISPLAY_CENTER_X;
    s->y = yPos;
    s->oamOrderBits = oamOrder << 6;
    s->qFrameTimer = 0;
    s->lastAnimId = -1;
    s->variant = (u8)animData->variant;
    s->lastVariantId = -1;
    s->playbackRate = animData->playbackSpeed;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    SpriteAnim_Step(s);
}

// (43.90%) https://decomp.me/scratch/y40ZZ
void SpecialStagePlayer_DisplayIntroSprite(SpecialStagePlayerState *task8)
{
    s32 depthOffset;
    s32 depthDelta;
    s16 sinRot;
    s16 cosRot;
    s32 posX;
    s16 screenYTmp;
    s32 scaleOffset;
    s32 depthHi;
    s16 screenXTmp;
    u16 rotAngle;
    u16 x;
    u16 y;
    s32 y0;
    s32 a;
    s32 s0;
    s32 b;
    s32 c;
    SpecialStageCameraState *camera = TASK_PAYLOAD(task8->ctx->cameraTask);
    SpriteInstance *s = &task8->sprPlayer;
    SpriteAffineParams *tf = &task8->playerTransform;

    posX = task8->qPosX;
    depthOffset = 0xFE1B0000;
    depthOffset = (s32)((posX + depthOffset) * 0x47) >> 0x14;
    screenXTmp = 0xF0;
    a = (camera->qLateralPos - posX) * 5;
    s0 = SIN(((s32)camera->qRoll >> 8) & 0x3FF);
    b = ((a >> 0x11) * s0) * 4;
    c = (s32)task8->qAltitude >> 8;
    screenYTmp = (b >> 0x10) + c;
    s->frameFlags = 0x1070;
    rotAngle = ((s32)camera->qRoll >> 8) & 0x3FF;
    depthDelta = camera->qLateralPos - task8->qPosX;
    scaleOffset = (s32)(((u32)camera->qScale >> 8) * 0x1C00) >> 0x10;
    sinRot = SIN(rotAngle);
    screenXTmp -= depthOffset;
    screenXTmp += ((s32)(scaleOffset * sinRot) >> 0xE);
    y0 = screenYTmp + 0x18;
    cosRot = COS(rotAngle);
    screenYTmp = y0 - ((s32)(scaleOffset * cosRot) >> 0xE);
    depthHi = depthDelta >> 0x10;
    screenXTmp = (s16)screenXTmp + ((s32)(depthHi * cosRot) >> 0xC);
    x = (s16)screenXTmp - ((s32)(depthHi * 9) >> 1);
    y = (s16)screenYTmp + ((s32)(depthHi * sinRot) >> 0xE);
    s->x = x;
    s->y = y;
    tf->qScaleX = (s16)((u32)camera->qScale >> 8);
    tf->qScaleY = (s16)((u32)camera->qScale >> 8);
    tf->x = x;
    tf->y = y;
    task8->playerTransform.rotation = rotAngle;
    SpriteAnim_Step(s);
    SpriteXform_Apply(s, tf);
    SpriteDraw_Emit(s);
}

// TODO: split modules?

void SpecialStagePlayer_TakeDamage(SpecialStageSession *ctx, s8 lostRings)
{
    s16 unusedValue;

    SpecialStagePlayerState *player = TASK_PAYLOAD(ctx->playerTask);
    if (player->hurtTimer == 0) {
        if (player->damagePending == 0) {
            player->damagePending = 1U;

            if (ctx->ringCount != 0) {
                if (ctx->ringCount < 5) {
                    lostRings = (u8)ctx->ringCount;
                }
                SpecialStage_LoseRings(ctx, lostRings);
                m4aSongNumStart(SFX_LOST_RINGS);
            }
        }
    }
}

void SpecialStagePlayer_RequestBoost(SpecialStageSession *ctx)
{
    SpecialStagePlayerState *player = TASK_PAYLOAD(ctx->playerTask);

    if (player->hurtTimer == 0 && player->inputLocked == 0) {
        player->boostPending = 1;
    }
}

void SpecialStagePlayer_UpdateDisabled(void) { }

void SpecialStagePlayer_UpdateHurt()
{
    s32 unusedValue;
    s32 velY;
    s32 altitude;
    u16 nextAction;
    SpecialStagePlayerState *task8 = TASK_PAYLOAD(gRunningTask);
    SpecialStageCameraState *taskC = TASK_PAYLOAD(task8->ctx->cameraTask);
    nextAction = task8->action;
    altitude = task8->qAltitude;
    velY = task8->qVelAltitude;
    velY += 0x40;
    altitude += velY;

    if (altitude >= taskC->qBaseAltitude) {
        altitude = taskC->qBaseAltitude;
        velY = 0;
        task8->sprPlayer.lastVariantId = -1;
        nextAction = 0;
    }

    task8->qAltitude = altitude;
    task8->qVelAltitude = velY;
    task8->action = nextAction;
}

void SpecialStagePlayer_UpdateRise()
{
    SpecialStagePlayerState *task8 = TASK_PAYLOAD(gRunningTask);
    s32 velY;
    s32 altitude;

    altitude = task8->qAltitude;
    velY = task8->qVelAltitude;
    velY += 0x30;
    altitude += velY;
    if ((s32)(altitude >> 8) > 0xC8) {
        task8->action = 8;
    }
    task8->qAltitude = altitude;
    task8->qVelAltitude = velY;
}

void SpecialStagePlayer_UpdateRisen(void) { }

void SpecialStagePlayer_UpdateEmeraldGet(void)
{
    SpecialStagePlayerState *task8 = TASK_PAYLOAD(gRunningTask);

    if (task8->action != 0x12) {
        if (task8->actionTimer++ >= 60) {
            task8->action = 0x12;
        }
    }

    if (task8->actionTimer == 0x12) {
        m4aSongNumStart(BGM_EMERALD_GET);
    }
}

bool8 SpecialStagePlayer_IsSteerable(void)
{
    SpecialStagePlayerState *task8 = TASK_PAYLOAD(gRunningTask);
    u16 action;
    u8 result;

    result = 0;
    action = task8->action;
    if (((u32)action <= 2U) || (action == 5)) {
        result = 1;
    }
    return result;
}

void SpecialStagePlayer_SetAnim(SpriteInstance *s, s16 animSpeed, s16 screenX, s16 screenY, const SpecialStagePlayerAnim *animData)
{
    u32 frameFlags = FRAME_BIT_FIELD(PRIORITY, 1) | FRAME_BIT_FIELD(OBJ_MODE, 0);

    if (SPSTAGE_ANIM_FLIP_H & animData->flags) {
        frameFlags |= FRAME_BIT_MASK_X_FLIP;
    }
    if (SPSTAGE_ANIM_FLIP_V & animData->flags) {
        frameFlags |= FRAME_BIT_MASK_Y_FLIP;
    }
    s->animId = animData->animId;
    s->frameFlags = frameFlags;
    s->x = screenX;
    s->y = screenY;
    s->variant = (u8)animData->variant;
    s->playbackRate = (animSpeed != -1) ? animSpeed : SPRITE_PLAYBACK_RATE(1.0);
    SpriteAnim_Step(s);
}

void SpecialStagePlayer_SetTranslucentAnim(SpriteInstance *s, s16 animSpeed, s16 posY, SpecialStagePlayerAnim *animData)
{
    u32 frameFlags = FRAME_BIT_FIELD(PRIORITY, 1) | FRAME_BIT_FIELD(OBJ_MODE, 2);

    if (SPSTAGE_ANIM_FLIP_H & animData->flags) {
        frameFlags |= FRAME_BIT_MASK_X_FLIP;
    }
    if (SPSTAGE_ANIM_FLIP_V & animData->flags) {
        frameFlags |= FRAME_BIT_MASK_Y_FLIP;
    }
    s->animId = animData->animId;
    s->frameFlags = frameFlags;
    s->y = posY;
    s->variant = (u8)animData->variant;
    s->playbackRate = (animSpeed != -1) ? animSpeed : SPRITE_PLAYBACK_RATE(1.0);
    SpriteAnim_Step(s);
}

// -> taskC
TaskNode *SpecialStageCamera_Create(SpecialStageSession *ctx)
{
    u8 index = ctx->zone;
    TaskNode *t = Tasks_Spawn(SpecialStageCamera_TaskIntro, sizeof(SpecialStageCameraState), 0xA000U, 0U, NULL);
    SpecialStageCameraState *camera = TASK_PAYLOAD(t);
    camera->ctx = ctx;
    camera->reserved4 = 0;
    camera->qLateralPos = (kSpecialStageStartPositions[index][0] << 0x10);
    camera->reserved50 = (kSpecialStageStartPositions[index][1] << 0x10);
    camera->qBaseAltitude = 0x7800;
    camera->qRoll = 0;
    camera->timer = 0;
    camera->qScale = 0x18000;
    camera->boostAnimPhase = 0;
    camera->qCrashSpeed = 0;
    camera->qBounceVel = 0;
    camera->qBounceOffset = 0;
    camera->tickPhase = 1;

    m4aSongNumStart(SFX_SPECIAL_STAGE_ALERT);

    return t;
}

const s16 kSpecialStageIntroRollCurve[] = { 0x0000, 0x0000, 0x0000, 0x0400, 0x0400, 0x0400, 0x0400, 0x0400 };

const s16 kSpecialStageIntroLateralCurve[] = { 0x0000, 0x0000, 0x007C, 0x007C, 0x0000, 0x0040, 0x0040, 0x0040 };

const s16 kSpecialStageIntroAltitudeCurve[] = { 0x01E0, 0x0190, 0x0140, 0x0028, 0x0078, 0x00F0, 0x0140, 0x01E0 };

const s16 kSpecialStageIntroScaleCurve[] = { 0x0800, 0x0200, 0x0080, 0x0080, 0x0202, 0x0202, 0x0202, 0x0202 };

void SpecialStageCamera_TaskIntro(void)
{
    s32 rollSample;
    s32 altitudeSample;
    s32 lateralSample;
    s32 scaleSample;
    s32 camX;
    u16 unusedWord;
    s16 rollMasked;
    s32 groundScroll;

    SpecialStageCameraState *camera = TASK_PAYLOAD(gRunningTask);
    SpecialStageSession *stage = camera->ctx;
    SpecialStageGroundLayer *ground = TASK_PAYLOAD(stage->groundTask);
    SpecialStagePlayerState *player = TASK_PAYLOAD(stage->playerTask);
    camera->tickPhase = ((camera->tickPhase + 1) & 3);
    scaleSample = MathInterp_SampleBSplineS16(&kSpecialStageIntroScaleCurve[0], (u16)(camera->timer << 6));
    altitudeSample = MathInterp_SampleBSplineS16(&kSpecialStageIntroAltitudeCurve[0], (u16)(camera->timer << 6));
    lateralSample = MathInterp_SampleBSplineS16(&kSpecialStageIntroLateralCurve[0], (u16)(camera->timer << 6));
    rollSample = MathInterp_SampleBSplineS16(&kSpecialStageIntroRollCurve[0], (u16)(camera->timer << 6));

    camera->qBaseAltitude = altitudeSample << 6;

    if (camera->qBaseAltitude < 0x1400) {
        camera->qBaseAltitude = 0x1400;
    }
    if (camera->qBaseAltitude > 0x7800) {
        camera->qBaseAltitude = 0x7800;
    }

    camera->qScale = (scaleSample << 7);
    groundScroll = ground->qScrollY - 0x20000;
    groundScroll += (scaleSample << 8);
    ground->qScrollY = groundScroll;
    camX = (lateralSample << 0xE);
    camX += 0x1F00000;
    camera->qLateralPos = camX;
    rollMasked = 0x3FF;
    rollMasked &= rollSample;
    camera->qRoll = (rollMasked << 8);
    player->qPosX = camX;
    SpecialStageCamera_HandleAltitudeInput(camera);
    SpecialStageCamera_UpdatePlaneBg(camera);

    if (++camera->timer > 300) {
        camera->qScale = 0x10000;
        gRunningTask->entryFn = SpecialStageCamera_TaskMain;
    }
}

void SpecialStageCamera_UpdateFollow(SpecialStageCameraState *camera)
{
    s32 unusedValue;
    s32 unusedValue2;
    s32 bankInput;
    s32 crashSpeed;
    SpecialStagePlayerState *task8 = TASK_PAYLOAD(camera->ctx->playerTask);
    u8 followed = 0;
    s32 playerX = task8->qPosX;

    s32 steerable = 1;
    switch (task8->action) {
        case 12:
        case 13:
        case 19:
        case 20: {
            steerable = 0;
        } break;
    }

    if (steerable != 0) {
        if (playerX < (camera->qLateralPos - 0xB0000)) {
            camera->qLateralPos = playerX + 0xB0000;
            followed = 1;
        } else if (playerX > (camera->qLateralPos + 0xC0000)) {
            camera->qLateralPos = playerX - 0xC0000;
            followed = 1;
        }

        if (camera->qLateralPos < 0x01F00000) {
            camera->qLateralPos = 0x01F00000;
        } else if (camera->qLateralPos > 0x020F0000) {
            camera->qLateralPos = 0x020F0000;
        }
        bankInput = task8->qVelX >> 11;
        bankInput = bankInput * bankInput * bankInput;
        bankInput *= 5;
        bankInput >>= 11;
        camera->qRoll = SIN((-bankInput) & TRIG_INDEX_MASK) * 4;
        task8->atLateralLimit = followed;
    } else {
        crashSpeed = camera->qCrashSpeed + 0x80;
        camera->qCrashSpeed = crashSpeed;
        camera->qBaseAltitude += 0x60;
        camera->qLateralPos -= crashSpeed;
        camera->qScale += crashSpeed >> 6;
        camera->qRoll += 0x1000;
    }
}

void SpecialStageCamera_UpdatePlaneBg(SpecialStageCameraState *camera)
{
    s16 *unusedPtr;
    s16 affineScale;
    s32 boostDelta;
    s32 boostDeltaAbs;
    s32 absValue;
    u16 unusedWord;
    u16 unusedWord2;
    u16 unusedWord3;
    u16 unusedWord4;
    s16 tileId;
    u32 phaseValue;
    s16 scale;
    SpecialStageSession *stage = camera->ctx;
    SpecialStagePlayerState *player = TASK_PAYLOAD(stage->playerTask);
    u16 screenYBase = 0xBE - ((s32)((camera->qLateralPos + 0xFE100000) * 0x47) >> 0x14);
    const s32 charBase = 0;
    const s32 screenBase = 28;

    tileId = 0;
    switch (camera->boostAnimPhase) {
        case 0:
            tileId = ((u8)camera->tickPhase >> 1) + 0x1AC;
            if (player->qBoostSpeed > 0xC750) {
                phaseValue = 1;
                camera->boostAnimPhase = phaseValue;
                camera->timer = 0U;
            }
            break;
        case 1:
            tileId = (camera->timer < 6) ? 0x1AE : 0x1AF;
            if (camera->timer > 0xCU) {
                camera->boostAnimPhase = 2U;
                camera->timer = 0;
            }
            break;
        case 2:
            tileId = ((u8)camera->tickPhase >> 1) + 0x1B0;
            if ((0xC800 - player->qBoostSpeed) > 0xB0) {
                phaseValue = 3;
                camera->boostAnimPhase = phaseValue;
                camera->timer = 0U;
            }
            break;
        case 3:
            tileId = (camera->timer > 6) ? 0x1AE : 0x1AF;
            if (camera->timer > 0xCU) {
                camera->boostAnimPhase = 0U;
                camera->timer = 0;
            }
            break;
    }
    scale = (u32)(camera->qScale << 8) >> 0x10;
    boostDelta = 0xC800 - player->qBoostSpeed;
    if (boostDelta < 0xB0) {
        boostDeltaAbs = boostDelta - 0x58;
        absValue = ABS(boostDeltaAbs);
        boostDeltaAbs = absValue;
        boostDeltaAbs -= 0x58;
        scale += (boostDeltaAbs) >> 1;
    }

    SpecialStage_InitBackground(&camera->bgHorizon, charBase, screenBase, tileId, 0x10, 0x10, 0, 0x13, 0, 0);

    affineScale = (s16)scale;
    BgLayer_ComputeAffineReg((u16)((u32)(camera->qRoll << 0xE) >> 0x16), affineScale, affineScale, 0x40, 0x40, (s16)(s32)(s16)screenYBase,
                     (s16)(s32)(s16)(((s32)camera->qBaseAltitude >> 8) + (((s32)camera->qBounceOffset >> 9) + 0x19)), &gBgAffineParams[1]);
    stage->qCamX = (s32)camera->qLateralPos;
}

void SpecialStageCamera_BeginBoost(SpecialStageSession *ctx, s32 boostPhase)
{
    SpecialStageCameraState *taskC = TASK_PAYLOAD(ctx->cameraTask);
    taskC->timer = 0;
    taskC->boostAnimPhase = boostPhase;
}

void SpecialStageCamera_TaskMain(void)
{
    SpecialStageCameraState *taskC = TASK_PAYLOAD(gRunningTask);

    taskC->tickPhase = ((taskC->tickPhase + 1) & 3);
    taskC->timer = (taskC->timer + 1);
    SpecialStageCamera_UpdateBounce(taskC);
    SpecialStageCamera_UpdateFollow(taskC);
    SpecialStageCamera_HandleAltitudeInput(taskC);
    SpecialStageCamera_UpdatePlaneBg(taskC);
}

void SpecialStageCamera_UpdateBounce(SpecialStageCameraState *taskC)
{

    if ((taskC->qBounceOffset != 0) || (taskC->qBounceVel != 0)) {
        s32 prevUnk60 = taskC->qBounceOffset;

        if (taskC->qBounceOffset < 0) {
            taskC->qBounceVel += 0x28;
        } else {
            taskC->qBounceVel -= 0x28;
        }

        taskC->qBounceOffset += taskC->qBounceVel;
        if (prevUnk60 < 0) {
            if (taskC->qBounceOffset > 0) {
                taskC->qBounceVel = (taskC->qBounceVel * 100) >> 8;
            }

        } else {
            if (taskC->qBounceOffset < 0) {
                taskC->qBounceVel = (taskC->qBounceVel * 100) >> 8;
            }
        }

        if (taskC->qBounceOffset < 0) {
            taskC->qBounceOffset = 0;
            taskC->qBounceVel = 0;
        }
    }
}

void SpecialStageCamera_HandleAltitudeInput(SpecialStageCameraState *taskC)
{
    SpecialStageSession *ctx = taskC->ctx;
    SpecialStagePlayerState *task8 = TASK_PAYLOAD(ctx->playerTask);

    if ((ctx->phase > 4U) && (task8->action <= 2U)) {
        if (DPAD_DOWN & gHeldKeys) {
            taskC->qBaseAltitude += 0x180;
            if (taskC->qBaseAltitude > 0x7800) {
                taskC->qBaseAltitude = 0x7800;
            }
        } else if (DPAD_UP & gHeldKeys) {
            taskC->qBaseAltitude -= 0x180;
            if (taskC->qBaseAltitude < 0x1400) {
                taskC->qBaseAltitude = 0x1400;
            }
        }
    }
}

TaskNode *SpecialStageObjects_Create(SpecialStageSession *ctx)
{
    const s16 zoneValues[7] = {
        0x00CA, 0x00D8, 0x00ED, 0x00E8, 0x0112, 0x0106, 0x0126,
    };
    u8 slotIndex;
    u8 unusedByte;
    SpecialStageParticle *particle;
    TaskNode *t = Tasks_Spawn(SpecialStageObjects_TaskInit, sizeof(SpecialStageObjectLayer), 0xB000U, 0U, NULL);
    SpecialStageObjectLayer *objects = TASK_PAYLOAD(t);

    objects->ctx = ctx;
    objects->reserved8DA = zoneValues[ctx->zone];
    objects->frameParity = 0;
    objects->spinPhase = 0;
    objects->swayAngle = 0;
    objects->firstEntryIndex = 0;

    for (particle = &objects->scatterRings[0], slotIndex = 0; slotIndex < (s32)ARRAY_COUNT(objects->scatterRings); slotIndex++, particle++) {

        particle->qX = 0;
        particle->qDepth = 0;
        particle->qHeight = 0;
        particle->qVelX = 0;
        particle->qVelDepth = 0;
        particle->qVelHeight = 0;
        particle->qGravity = 0;
        particle->life = 0;
        particle->age = 0;
    }

    for (particle = &objects->missiles[0], slotIndex = 0; slotIndex < (s32)ARRAY_COUNT(objects->missiles); slotIndex++, particle++) {
        particle->qX = 0;
        particle->qDepth = 0;
        particle->qHeight = 0;
        particle->qVelX = 0;
        particle->qVelDepth = 0;
        particle->qVelHeight = 0;
        particle->qGravity = 0;
        particle->life = 0;
        particle->age = 0;
    }

    return t;
}

void SpecialStage_AddRings(SpecialStageSession *ctx, s16 amount)
{
    SpecialStagePlayerState *player = TASK_PAYLOAD(ctx->playerTask);
    s16 i;

    if (player->qBoostSpeed != 0) {
        player->multiplierBadgeTimer = 0x3C;
    }
    ctx->ringCount += amount;
    m4aSongNumStart(SFX_RING_OLD_2);
    if (ctx->ringCount > 999) {
        ctx->ringCount = 999;
    }

    for (i = 0; i < amount; i++) {
        if (++ctx->ringDigitOnes > 9) {
            ctx->ringDigitOnes = 0;

            if (++ctx->ringDigitTens > 9) {
                ctx->ringDigitTens = 0;

                if (++ctx->ringDigitHundreds > 9) {
                    ctx->ringDigitHundreds = 9;
                    ctx->ringDigitTens = 9;
                    ctx->ringDigitOnes = 9;
                }
            }
        }
    }
}

void SpecialStage_LoseRings(SpecialStageSession *ctx, s16 amount)
{
    s16 i;

    SpecialStageObjects_ScatterRings(ctx, -1);

    ctx->ringCount -= amount;
    if (ctx->ringCount < 0) {
        ctx->ringCount = 0;
    }

    for (i = amount; i > 0; i--) {
        if (--ctx->ringDigitOnes < 0) {
            ctx->ringDigitOnes = 9;

            if (--ctx->ringDigitTens < 0) {
                ctx->ringDigitTens = 9;

                if (--ctx->ringDigitHundreds < 0) {
                    ctx->ringDigitHundreds = 0;
                    ctx->ringDigitTens = 0;
                    ctx->ringDigitOnes = 0;
                }
            }
        }
    }
}

void SpecialStageObjects_TaskInit(void)
{
    SpecialStageObjectLayer *objects = TASK_PAYLOAD(gRunningTask);
    s16 i;

    for (i = 0; i < (s32)ARRAY_COUNT(objects->entryStates); i++) {
        objects->entryStates[i] = 1;
    }

    objects->frameParity = 0;

    // TODO: Add tile-sizes instead of magic nums!
    SpecialStage_InitSprite(&objects->sprPropA, 0, 16, ANIMATION_SP_STAGE_RING, 0x3000, 0x14, 0x14, 0xE, 0U, 0);
    SpecialStage_InitSprite(&objects->sprPropB, 0, 4U, ANIMATION_SP_STAGE_RING, 0x3000, 0x14, 0x14, 0xE, 5U, 0);
    SpecialStage_InitSprite(&objects->sprPropC, 0, 4U, ANIMATION_SP_STAGE_IRON_BALL, 0x3000, 0x14, 0x14, 0xE, 0U, 0);
    SpecialStage_InitSprite(&objects->sprPropD, 0, 4U, ANIMATION_SP_STAGE_RING_BOOSTER, 0x3000, 0x14, 0x14, 0xE, 0U, 0);
    SpecialStage_InitSprite(&objects->sprPropE, 0, 16, ANIMATION_SP_STAGE_MISSILE_BADNIK, 0x3000, 0x14, 0x14, 0xE, 0U, 0);
    SpecialStage_InitSprite(&objects->sprPropF, 0, 4U, ANIMATION_SP_STAGE_MISSILE_BADNIK_PROJ, 0x3000, 0x14, 0x14, 0xE, 0U, 0);
    SpecialStage_InitSprite(&objects->sprPropG, 0, 16, ANIMATION_SP_STAGE_EXPLOSION, 0x1000, 0x14, 0x14, 0xE, 0U, 0);
    SpecialStage_InitSprite(&objects->sprEmerald, 0, 4U, ANIMATION_SP_STAGE_EMERALD, 0x1000, 0x14, 0x14, 0xE, 0U, 0);
    SpecialStage_InitSprite(&objects->sprRingSparkle[0], 0, 4U, ANIMATION_SP_STAGE_RING_COLLECT_EFFECT, 0x1000, 0x14, 0x14, 0xE, 0U, 0);
    SpecialStage_InitSprite(&objects->sprRingSparkle[1], 0, 4U, ANIMATION_SP_STAGE_RING_COLLECT_EFFECT, 0x1000, 0x14, 0x14, 0xE, 1U, 0);

    gRunningTask->entryFn = SpecialStageObjects_TaskMain;
}

void SpecialStageObjects_UpdateEmeraldSprite(SpecialStageSession *ctx)
{
    SpriteInstance *s = &ctx->sprZoneEmerald;
    const s16 sp[8] = { ANIMATION_SP_STAGE_EMERALD, 0x047B, 0x047C, 0x047D, 0x047E, 0x047F, 0x0480, 0 };
    s->tiles = NULL;
    s->oamOrderBits = 0;
    s->animId = sp[ctx->zone];
    s->variant = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->x = 0;
    s->y = 0;
    s->frameFlags = 0x80000;
    SpriteAnim_Step(s);
}

void SpecialStageObjects_TaskMain()
{
    SpecialStageObjectLayer *strc4 = TASK_PAYLOAD(gRunningTask);
    SpecialStageSession *ctx = strc4->ctx;

    if (ctx->frozen == 0) {
        strc4->spinPhase += 8;
        strc4->swayAngle = (strc4->swayAngle + 4) & 0x3FF;

        SpriteAnim_Step(&strc4->sprPropA);
        SpriteAnim_Step(&strc4->sprPropB);
        SpriteAnim_Step(&strc4->sprPropC);
        SpriteAnim_Step(&strc4->sprPropD);
        SpriteAnim_Step(&strc4->sprPropE);
        SpriteAnim_Step(&strc4->sprPropF);
        SpriteAnim_Step(&strc4->sprPropG);
        SpriteAnim_Step(&strc4->sprEmerald);
        SpecialStageObjects_UpdateEmeraldSprite(ctx);
        SpecialStageObjects_CheckCollisions();
        SpecialStageObjects_UpdateScatter(ctx);

        strc4->frameParity = (strc4->frameParity + 1) & 1;

        if (strc4->scatterRings[strc4->frameParity + 0].life == 1) {
            SpecialStageObjects_DrawScatterRing(0, &strc4->scatterRings[strc4->frameParity + 0]);
        }

        if (strc4->scatterRings[strc4->frameParity + 2].life == 1) {
            SpecialStageObjects_DrawScatterRing(1, &strc4->scatterRings[strc4->frameParity + 2]);
        }

        if (strc4->scatterRings[strc4->frameParity + 4].life == 1) {
            SpecialStageObjects_DrawScatterRing(2, &strc4->scatterRings[strc4->frameParity + 4]);
        }

        if (strc4->scatterRings[strc4->frameParity + 6].life == 1) {
            SpecialStageObjects_DrawScatterRing(3, &strc4->scatterRings[strc4->frameParity + 6]);
        }

        if (strc4->explosions[0].life > 0) {
            strc4->explosions[0].life--;
            SpecialStageObjects_DrawExplosion(0U, &strc4->explosions[0]);
        }
        if (strc4->explosions[1].life > 0) {
            strc4->explosions[1].life--;
            SpecialStageObjects_DrawExplosion(0U, &strc4->explosions[1]);
        }
        if (strc4->explosions[2].life > 0) {
            strc4->explosions[2].life--;
            SpecialStageObjects_DrawExplosion(0U, &strc4->explosions[2]);
        }
        if (strc4->explosions[3].life > 0) {
            strc4->explosions[3].life--;
            SpecialStageObjects_DrawExplosion(0U, &strc4->explosions[3]);
        }
    }
    SpecialStageObjects_DrawAll();
}

void SpecialStageObjects_CheckCollisions(void)
{
    s32 sp[5];
    SpecialStageObjectLayer *strc4 = TASK_PAYLOAD(gRunningTask);
    SpecialStageSession *ctx = strc4->ctx;
    const SpecialStageObjectEntry *array = kSpecialStageObjectTables[ctx->zone];
    SpecialStagePlayerState *strc8 = TASK_PAYLOAD(ctx->playerTask);
    SpecialStageCameraState *strcC = TASK_PAYLOAD(ctx->cameraTask);
    s16 sinSway;
    s16 cosSway;
    u16 *unusedPtr;
    s32 playerDepth;
    s32 playerScreenX;
    s32 playerHeight;
    u16 action;
    s16 entryX;
    s16 entryDepth;
    s16 entryHeight;
    u8 *unusedBytePtr;
    s32 altitudeShift, heightBias;
    s8 i;

    sinSway = SIN(strc4->swayAngle);
    cosSway = COS(strc4->swayAngle) >> 2;
    action = strc8->action;
    switch (action + 1) {
        case 0:
        case 8:
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
        case 16:
        case 17:
        case 20:
        case 21: {
            break;
        }

        default:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 18:
        case 19:
            if (strc8->hurtTimer != 0) {
                break;
            }
            playerScreenX = (ctx->qCamX >> 16);
            playerScreenX += ((120 - strc8->screenX) >> 2);
            playerDepth = (strc8->qPosDepth >> 16);
            playerHeight = (120 - (strc8->qAltitude >> 8));
            altitudeShift = strcC->qBaseAltitude >> 10;
            heightBias = 30;
            heightBias -= altitudeShift;
            playerHeight += heightBias;
            if (strc8->action == 5) {
                playerHeight -= 0x14;
            }

            for (array = &array[strc4->firstEntryIndex], i = 0; (array->id != -1) && i < 16; array++, i++) {
                if ((s8)strc4->entryStates[array->id] == 1) {
                    entryX = ((array->swayX * sinSway) >> 0x10) + array->x;
                    entryDepth = array->depth;
                    entryHeight = ((array->swayHeight * cosSway) >> 0xE) + array->height;

                    switch ((s8)array->kind + 1) {
                        case 0:
                            break;
                        case 1:
                            if ((entryX > playerScreenX - 10) && (entryX < playerScreenX + 10)) {
                                if ((entryDepth > playerDepth - 10) && (entryDepth < playerDepth + 8)) {
                                    if ((entryHeight >= playerHeight - 26) && (entryHeight <= playerHeight + 32)) {
                                        SpecialStage_AddRings(ctx, strc8->ringMultiplier);
                                        strc4->entryStates[array->id] = 0xB;
                                    }
                                }
                            }
                            break;
                        case 2:
                            if ((entryX > playerScreenX - 10) && (entryX < playerScreenX + 10)) {
                                if ((entryDepth > playerDepth - 10) && (entryDepth < playerDepth + 8)) {
                                    if ((entryHeight >= playerHeight - 26) && (entryHeight <= playerHeight + 32)) {
                                        SpecialStage_AddRings(ctx, strc8->ringMultiplier * 5);
                                        strc4->entryStates[array->id] = 0xB;
                                    }
                                }
                            }
                            break;
                        case 3:
                            if (((entryX > playerScreenX - 5) && entryX < (playerScreenX + 5))
                                && ((entryDepth > playerDepth - 10) && (entryDepth < playerDepth + 8))
                                && ((entryHeight >= playerHeight - 14) && (entryHeight <= playerHeight + 28))) {
                                SpecialStagePlayer_TakeDamage(ctx, 5);
                                strc4->entryStates[array->id] = 0;
                            }
                            break;
                        case 4:
                            if (((entryX > playerScreenX - 10) && (entryX < playerScreenX + 10)) && ((s16)entryDepth < (playerDepth + 7))
                                && ((entryHeight >= playerHeight - 32) && (entryHeight <= playerHeight + 32))) {
                                SpecialStagePlayer_RequestBoost(ctx);
                                strc4->entryStates[array->id] = 0;
                            }

                            break;
                        case 5:
                        case 10:
                            if (strc8->action == 3) {
                                if ((entryX > playerScreenX - 5) && (entryX < playerScreenX + 9)) {
                                    if ((entryDepth > playerDepth - 10) && (entryDepth < playerDepth + 8)) {
                                        if ((entryHeight >= playerHeight - 6) && entryHeight <= (playerHeight - 6 + 0x2A)) {
                                            strc8->qVelAltitude = -0x400;
                                            strc8->qVelX = 0 - strc8->qVelX;
                                            SpecialStage_AddRings(ctx, strc8->ringMultiplier * 5);
                                            sp[0] = (array->x << 0x10) + (array->swayX * sinSway);
                                            sp[1] = ((s16)array->depth << 0x10);
                                            sp[2] = (((s16)array->height << 12) + (array->swayHeight * (COS(strc4->swayAngle) >> 4)));
                                            SpecialStageObjects_SpawnExplosion(ctx, sp);
                                            strc4->entryStates[array->id] = 0;
                                        }
                                    }
                                }
                            } else {
                                s16 heightMin = playerHeight - 6;
                                s16 heightMax = playerHeight + 36;
                                s16 idk = playerScreenX - 5;
                                s16 idk2 = (playerScreenX + 9);
                                if ((entryX > idk) && (entryX < idk2)) {
                                    if ((entryDepth > playerDepth - 0xA) && (entryDepth < (playerDepth - 0xA + 0x12))) {
                                        if ((entryHeight >= heightMin) && (entryHeight <= heightMax)) {
                                            SpecialStagePlayer_TakeDamage(ctx, 5);
                                            strc4->entryStates[array->id] = 0;
                                        }
                                    }
                                }
                            }
                            break;
                        case 11:
                            break;
                    }
                }
            }
            break;
    }
}

// TODO: Fake-match
s16 SpecialStageObjects_AdvanceWindow(s16 param0, s16 param1_)
{
    s32 fakematch = param1_ << 16;
    SpecialStageObjectLayer *strc4 = TASK_PAYLOAD(gRunningTask);
    SpecialStageSession *ctx = strc4->ctx;
    const SpecialStageObjectEntry *array0 = kSpecialStageObjectTables[ctx->zone];
    s16 max = param1_;
    const SpecialStageObjectEntry *array = &array0[max];
    SpecialStagePlayerState *player = TASK_PAYLOAD(ctx->playerTask);
    SpecialStageCameraState *taskC = TASK_PAYLOAD(ctx->cameraTask);

    while (array->id != -1) {
        if (array->depth < param0) {
            if (array->kind == 7) {
                player->action = 0xE;
                player->qAltitude = taskC->qBaseAltitude;
            }
            if (array->kind == 6) {
                player->action = 9;
            }
            max++;
            array++;
        } else {
            break;
        }
    }

    return max;
}

// // TODO: Should be void SpecialStageObjects_DrawNothing(s16 param0, SpecialStageProjectedEntry *param1);
void SpecialStageObjects_DrawNothing(s16 slot, u16 *projected);
void SpecialStageObjects_DrawEmerald(s16 oamSlot, u16 *projected);
void SpecialStageObjects_DrawBooster(s16 oamSlot, u16 *projected);
void SpecialStageObjects_DrawCollectEffect(s16 oamSlot, u16 *projected);
// TODO: Fake-match
void SpecialStageObjects_DrawAll(void)
{
    SpecialStageProjectedEntry projected[20];
    SpecialStageProjectedEntry *cursor;
    s16 entryCount;
    s32 altitudeShift;
    s16 slotIndex;
    SpecialStageObjectLayer *strc4 = TASK_PAYLOAD(gRunningTask);
    SpecialStageSession *ctx = strc4->ctx;
    SpecialStagePlayerState *player = TASK_PAYLOAD(ctx->playerTask);
    SpecialStageCameraState *camera = TASK_PAYLOAD(ctx->cameraTask);
    const SpecialStageObjectEntry *entries = kSpecialStageObjectTables[ctx->zone];

    // TODO: Remove temporary (void*) casts!
    SpecialStageProjectFn funcs[27] = {
        (void *)SpecialStageObjects_DrawNothing, (void *)SpecialStageObjects_DrawSimple, (void *)SpecialStageObjects_DrawSimple, (void *)SpecialStageObjects_DrawSimple, (void *)SpecialStageObjects_DrawBooster, (void *)SpecialStageObjects_DrawSimple,
        (void *)SpecialStageObjects_DrawSimple, (void *)NULL,        (void *)NULL,        (void *)SpecialStageObjects_DrawEmerald, (void *)SpecialStageObjects_DrawSimple, (void *)SpecialStageObjects_DrawCollectEffect,
        (void *)SpecialStageObjects_DrawCollectEffect, (void *)SpecialStageObjects_DrawCollectEffect, (void *)SpecialStageObjects_DrawCollectEffect, (void *)SpecialStageObjects_DrawCollectEffect, (void *)SpecialStageObjects_DrawCollectEffect, (void *)SpecialStageObjects_DrawCollectEffect,
        (void *)SpecialStageObjects_DrawCollectEffect, (void *)SpecialStageObjects_DrawCollectEffect, (void *)SpecialStageObjects_DrawCollectEffect, (void *)SpecialStageObjects_DrawCollectEffect, (void *)SpecialStageObjects_DrawCollectEffect, (void *)SpecialStageObjects_DrawCollectEffect,
        (void *)SpecialStageObjects_DrawCollectEffect, (void *)SpecialStageObjects_DrawCollectEffect, (void *)NULL,
    };

    altitudeShift = 30 - ((s32)camera->qBaseAltitude >> 10);
    for (slotIndex = 0, cursor = &projected[0]; slotIndex < 20; slotIndex++, cursor++) {
        cursor->drawCode = 0;
    }
    strc4->firstEntryIndex = SpecialStageObjects_AdvanceWindow((player->qPosDepth >> 16), strc4->firstEntryIndex);

    {
#ifndef NON_MATCHING
        register s32 zeroValue asm("r0");
        zeroValue = 0;
        asm("" : "=r"(zeroValue) : "r"(zeroValue));
#else
        s32 zeroValue = 0;
#endif
        entryCount = SpecialStageObjects_ProjectEntries(SpecialStageObjects_UpdateMissiles(zeroValue, projected, altitudeShift), &entries[strc4->firstEntryIndex], projected, altitudeShift);
    }
    for (slotIndex = 0, cursor = projected; slotIndex < entryCount; slotIndex++, cursor++) {

        funcs[cursor->drawCode](slotIndex, cursor);
    }
}

s16 SpecialStageObjects_ProjectEntries(s16 startCount, const SpecialStageObjectEntry *entries, SpecialStageProjectedEntry *outList, s32 altitudeShift)
{
    SpecialStageWorldPoint worldPoint;
    SpecialStageProjectedEntry projection;
    SpecialStageObjectLayer *task4 = TASK_PAYLOAD(gRunningTask);
    const SpecialStageObjectEntry *entry = entries;
    s16 dirX = SIN(task4->swayAngle);
    s16 dirY = COS(task4->swayAngle) >> 4;
    s16 count = startCount;
    s16 unusedValue;
    s32 kindPlusOne;
    s8 unusedByte;
    s16 i;
    s16 max;
    SpecialStageProjectedEntry *unusedPtr;

    i = task4->firstEntryIndex;
    max = (task4->firstEntryIndex + 20);
    for (; (entry->id != -1) && (i < max); entry++, i++) {
        u32 flag;
        if (task4->entryStates[entry->id] == 0) {
            continue;
        }

        kindPlusOne = entry->kind;
        kindPlusOne++;
        switch (kindPlusOne) {
            case 7:
            case 8:
                flag = 1;
                break;
            case 5:
                worldPoint.spriteOffsetX = 16;
                worldPoint.spriteOffsetY = 16;
                flag = 0;
                break;
            default:
                worldPoint.spriteOffsetX = 8;
                worldPoint.spriteOffsetY = 8;
                flag = 0;
                break;
        }
        if (flag) {
            continue;
        }

        worldPoint.qX = (entry->x << 16) + (entry->swayX * dirX);
        worldPoint.qHeight = (entry->height << 12) + (entry->swayHeight * dirY);
        worldPoint.qDepth = (entry->depth << 16);
        worldPoint.reserved10 = 0;
        worldPoint.heightBias = 5;

        if (SpecialStageGround_ProjectPoint(&projection, &worldPoint, task4->ctx, altitudeShift) != 0) {
            if (count < 20) {
                CpuCopy32(&projection, &outList[count], sizeof(projection));
                if (task4->entryStates[entry->id] > 10) {
                    outList[count].drawCode = task4->entryStates[entry->id];
                } else {
                    outList[count].drawCode = entry->kind + 1;
                    if (outList[count].drawCode == 4) {
                        outList[count].centerX = i;
                    } else if ((outList[count].drawCode == 5)) {
                        if (!(((i << 6) + task4->spinPhase) & 0x1FF)) {
                            SpecialStageObjects_FireMissile(&worldPoint);
                            m4aSongNumStart(SFX_ATTACK_SPAWN);
                        }
                    }
                }
                count++;
                continue;
            }
            return count;
        }
    }

    return count;
}

// // TODO: Should be void SpecialStageObjects_DrawSimple(s16 param0, SpecialStageProjectedEntry *param1);
void SpecialStageObjects_DrawSimple(s16 oamSlot, u16 *projected)
{
    SpecialStageSession *ctx;
    SpriteInstance *sprSrc;
    u16 spriteY;
    u32 frameFlags0;
    u32 frameFlags;
    u16 spriteX;
    u16 *oamAffine;
    SpriteInstance *sprDest;
    SpecialStageObjectLayer *strc4 = TASK_PAYLOAD(gRunningTask);

    ctx = strc4->ctx;
    sprDest = &strc4->sprWorldPool[oamSlot];
    sprSrc = NULL;
    switch ((s16)projected[0]) {
        case 1:
            sprSrc = &strc4->sprPropA;
            break;
        case 2:
            sprSrc = &strc4->sprPropB;
            break;
        case 3:
            sprSrc = &strc4->sprPropC;
            break;
        case 5:
            sprSrc = &strc4->sprPropE;
            break;
        case 6:
            sprSrc = &strc4->sprPropF;
            break;
        case 9:
            sprSrc = &strc4->sprEmerald;
            break;
        case 10:
            sprSrc = &strc4->sprPropE;
            break;
    }
    spriteX = projected[1];
    spriteY = projected[2] - projected[3];
    CpuCopy32(sprSrc, sprDest, sizeof(*sprSrc));
    sprDest->frameFlags = 0x1060 | oamSlot | 0xC0000;
    sprDest->x = spriteX;
    sprDest->y = spriteY;
    sprDest->oamOrderBits = ((s16)projected[2] < (s32)(ctx->horizonY - 0xF)) ? 0x340 : 0x180;
    SpecialStage_BuildAffineOam(sprDest);
    oamAffine = (u16 *)&gOamShadow[oamSlot * 4] + 3;
    oamAffine[0] = projected[6];
    oamAffine += 4;
    oamAffine[0] = projected[7];
    oamAffine += 4;
    oamAffine[0] = projected[8];
    oamAffine[4] = projected[9];
}

// // TODO: Should be void SpecialStageObjects_DrawEmerald(s16 param0, SpecialStageProjectedEntry *param1);
void SpecialStageObjects_DrawEmerald(s16 oamSlot, u16 *projected)
{
    u16 action;
    s16 spriteY;
    s16 spriteX;
    u16 *oamAffine;
    u16 *oamAffine2;
    SpriteInstance *sprDest;
    SpriteInstance *sprSrc;
    SpecialStageObjectLayer *strc4 = TASK_PAYLOAD(gRunningTask);
    SpecialStageSession *ctx = strc4->ctx;
    SpecialStagePlayerState *player = TASK_PAYLOAD(ctx->playerTask);
    sprDest = &strc4->sprWorldPool[oamSlot];
    sprSrc = &strc4->sprEmerald;
    spriteX = projected[1];
    spriteY = projected[2] - projected[3];
    CpuCopy32(sprSrc, sprDest, sizeof(*sprDest));
    sprDest->frameFlags = 0x1060 | oamSlot | 0xC0000;
    sprDest->x = spriteX;
    sprDest->y = spriteY;
    sprDest->oamOrderBits = 0x340;
    action = player->action;
    switch (player->action) {
        case 19:
        case 20: {
            ;
        } break;

        default: {
            SpecialStage_BuildAffineOam(sprDest);
        } break;
    }
    oamAffine = &gOamShadow[oamSlot * 4].all.affineParam;
    *oamAffine = (u16)projected[6];
    oamAffine += 4;
    *oamAffine = (u16)projected[7];
    oamAffine += 4;
    *oamAffine = (u16)projected[8];
    oamAffine += 4;
    *oamAffine = (u16)projected[9];
}

void SpecialStageObjects_DrawBooster(s16 oamSlot, u16 *projected)
{
    SpecialStageWorldPoint worldPoint;
    SpecialStageProjectedEntry projection;
    SpecialStageObjectLayer *strc4 = TASK_PAYLOAD(gRunningTask);
    SpecialStageSession *ctx = strc4->ctx;
    SpecialStageCameraState *camera = (void *)TASK_PAYLOAD(ctx->cameraTask);
    SpriteInstance *sprDest = &strc4->sprWorldPool[oamSlot];
    s32 altitudeShift;
    const SpecialStageObjectEntry *entries = kSpecialStageObjectTables[ctx->zone];
    const SpecialStageObjectEntry *entry = &entries[(s16)projected[4]];
    s16 dirX = SIN(strc4->swayAngle);
    s16 dirY = COS(strc4->swayAngle) >> 4;
    s32 angle;
    s16 ringIndex;
    s16 direction;
    u16 *oamAffine;

    CpuCopy32(&strc4->sprPropD, sprDest, sizeof(*sprDest));
    sprDest->frameFlags = 0x1060 | oamSlot | 0xC0000;
    sprDest->oamOrderBits = ((s16)projected[2] < (s32)(ctx->horizonY - 0xF)) ? 0x340 : 0x180;

    altitudeShift = 30 - (camera->qBaseAltitude >> 10);
    worldPoint.spriteOffsetX = 8;
    worldPoint.spriteOffsetY = 8;
    worldPoint.reserved10 = 0;
    worldPoint.heightBias = 5;
    worldPoint.qDepth = entry->depth << 16;

    for (direction = 0; direction < 2; direction++) {
        for (ringIndex = 0; ringIndex < 3; ringIndex++) {
            if (direction != 0) {
                angle = -strc4->spinPhase;
            } else {
                angle = +strc4->spinPhase;
            }
            angle = (angle + (ringIndex * 0x154)) & 0x3FF;
            worldPoint.qX = (entry->x << 16) + (entry->swayX * dirX);
            worldPoint.qX += (SIN(angle) << 5);
            worldPoint.qHeight = (entry->height << 12) + (entry->swayHeight * dirY);
            worldPoint.qHeight += (+(COS(angle) * 8));

            if (SpecialStageGround_ProjectPoint(&projection, (SpecialStageWorldPoint *)&worldPoint, strc4->ctx, altitudeShift)) {
                sprDest->x = (s16)(u16)projection.screenX;
                sprDest->y = (u16)projection.screenY - (u16)projection.heightOffset;
                SpecialStage_BuildAffineOam(sprDest);
            }
        }
    }

    oamAffine = &gOamShadow[oamSlot * 4].all.affineParam;
    *oamAffine = projected[6];
    oamAffine += 4;
    *oamAffine = projected[7];
    oamAffine += 4;
    *oamAffine = projected[8];
    oamAffine += 4;
    *oamAffine = projected[9];
}

void SpecialStageObjects_DrawCollectEffect(s16 oamSlot, u16 *projected)
{
    SpecialStageObjectLayer *strc4 = TASK_PAYLOAD(gRunningTask);
    SpecialStageSession *ctx = strc4->ctx;
    SpriteInstance *sprDest = &strc4->sprWorldPool[oamSlot];
    s16 srcIndex = (projected[0] - 11);
    SpriteInstance *sprSrc = &strc4->sprRingSparkle[srcIndex >> 3];
    u16 *oamAffine;

    CpuCopy32(sprSrc, sprDest, sizeof(*sprDest));
    sprDest->frameFlags = 0x1060 | oamSlot | 0xC0000;
    sprDest->x = (s16)projected[1];
    sprDest->y = projected[2] - projected[3];
    sprDest->oamOrderBits = ((s16)projected[2] < (s32)(ctx->horizonY - 0xF)) ? 0x340 : 0x180;
    SpecialStage_BuildAffineOam(sprDest);

    oamAffine = &gOamShadow[oamSlot * 4].all.affineParam;
    *oamAffine = projected[6];
    oamAffine += 4;
    *oamAffine = projected[7];
    oamAffine += 4;
    *oamAffine = projected[8];
    oamAffine += 4;
    *oamAffine = projected[9];
}

// (89.66%) https://decomp.me/scratch/HH5Dp
void SpecialStageObjects_ScatterRings(SpecialStageSession *ctx, s16 requestedCount)
{
#ifndef NON_MATCHING // TODO: Fake-match
    s32 scratch[2];
    s16 slotIndex;
    register u32 angle asm("r3");
    s16 count;
    s16 cappedCount;
    register SpecialStageParticle *particle asm("r2");
    SpecialStageObjectLayer *task4 = TASK_PAYLOAD(ctx->objectsTask);
    register u32 t8d asm("r4") = ctx->playerTask->data;
    SpecialStageCameraState *taskC = TASK_PAYLOAD(ctx->cameraTask);
    s32 some0;
    register s32 some1 asm("r5");
    scratch[0] = *(s32 *)(t8d + (s32)IWRAM_START + 0x8C);
    {
        s32 u90 = *(s32 *)(t8d + (s32)IWRAM_START + 0x90);
        some0 = 0x7900 - ((u90 - Q(20)) * 2);
        {
            s32 diff = ((s16)(taskC->qBaseAltitude - u90) >> 8);
            register s32 c8e0 asm("r3") = (s32)IWRAM_START + 0x8E0;
            asm("" : "+r"(c8e0));
            *(s16 *)(ctx->objectsTask->data + c8e0) = diff;
        }
    }
    some1 = ctx->qCamX;
    {
        register s32 c0a0 asm("r3") = (s32)IWRAM_START + 0xA0;
        asm("" : "+r"(c0a0));
        t8d += c0a0;
        some1 += ((120 - *(s32 *)t8d) << 0xE);
    }
    if (requestedCount == -1) {
        cappedCount = (u16)ctx->ringCount;
        if (ctx->ringCount > 8) {
            cappedCount = 8;
        }
        count = cappedCount;
    } else {
        count = requestedCount;
    }

    slotIndex = 0;
    if (slotIndex < count) {
        register u16 *unk8E2 asm("r8");
        const s16 *sinTbl;
        register s32 idx asm("r4");
        register s32 gravityValue asm("sl");
        {
            register s32 o8e2 asm("r3") = 0x8E2;
            asm("" :: "r"(o8e2));
            o8e2 += (s32)task4;
            unk8E2 = (u16 *)o8e2;
        }
        sinTbl = kTrigSineSamples;
        {
            s32 u18v = (u16)-0xA0;
            gravityValue = u18v;
            asm("" ::"r"(gravityValue));
        }
        scratch[1] = count;
        do {
            register s32 sinVal asm("r1");
            s32 cosVal;
            {
                register s32 sh asm("r0") = (s32)slotIndex << 16;
                idx = sh >> 16;
            }
            {
                register s32 off asm("r0") = (idx * 7) * 4;
                register s32 c5f4 asm("r1") = 0x5F4;
                asm("" :: "r"(c5f4));
                off += c5f4;
                asm("" :: "r"(off));
                {
                    register s32 t4 asm("r3") = (s32)task4;
                    asm("" :: "r"(t4));
                    particle = (SpecialStageParticle *)(t4 + off);
                    particle->qX = some1;
                    particle->qDepth = scratch[0];
                    asm("" :: "r"(off), "r"(c5f4), "r"(t4));
                }
            }
            {
                register s32 x8 asm("r0") = (s32)(some0);
                asm("" :: "r"(x8));
                particle->qHeight = x8;
            }
            {
                register s32 sh7 asm("r0") = idx << 7;
                asm("" :: "r"(sh7));
                {
                    register s32 val asm("r1") = *unk8E2;
                    register s32 raw asm("r0") = sh7 + val;
                    register s32 m asm("r3") = 0x3FF;
                    asm("" :: "r"(m));
                    {
                        register s32 tmp asm("r1") = m;
                        asm("" :: "r"(tmp));
                        asm("and %0, %1" : "+l"(raw) : "l"(tmp));
                        angle = raw;
                    }
                }
            }
            sinVal = sinTbl[angle];
            {
                s32 ci = angle + 0x100;
                cosVal = sinTbl[ci];
            }
            sinVal >>= 7;
            asm("" ::"r"(cosVal));
            particle->qVelX = sinVal;
            particle->qVelDepth = 0xA0;
            {
                register s32 u14 asm("r0") = (s32)(angle + 0x500);
                particle->qVelHeight = u14;
            }
            {
                register s32 u18 asm("r3") = gravityValue;
                particle->qGravity = u18;
            }
            particle->life = 1;
            particle->age = 0;
            {
                register s32 nxt asm("r0") = idx + 1;
                asm("" :: "r"(idx));
                nxt <<= 16;
                slotIndex = (u32)nxt >> 16;
                nxt >>= 16;
                if (nxt >= scratch[1]) {
                    break;
                }
            }
        } while (1);
    }

    while (slotIndex < 8) {
        SpecialStageParticle *ptr = &task4->scatterRings[slotIndex];
        ptr->life = 0;
        slotIndex++;
    }
#else
    s32 scratch[2];
    s16 slotIndex;
    u16 angle;
    s16 count;
    s16 cappedCount;
    SpecialStageParticle *particle;
    SpecialStageObjectLayer *task4 = TASK_PAYLOAD(ctx->objectsTask);
    SpecialStagePlayerState *task8 = TASK_PAYLOAD(ctx->playerTask);
    SpecialStageCameraState *taskC = TASK_PAYLOAD(ctx->cameraTask);
    s32 some0, some1;
    scratch[0] = task8->qPosDepth;
    some0 = 0x7900 - ((task8->qAltitude - Q(20)) * 2);
    task4->scatterYShift = ((s16)(taskC->qBaseAltitude - task8->qAltitude) >> 8);
    some1 = ctx->qCamX;
    some1 += ((120 - task8->screenX) << 0xE);
    if (requestedCount == -1) {
        cappedCount = (u16)ctx->ringCount;
        if (ctx->ringCount > 8) {
            cappedCount = 8;
        }
        count = cappedCount;
    } else {
        count = requestedCount;
    }

    slotIndex = 0;
    if (slotIndex < count) {
        s16 *unk8E2 = (s16 *)&task4->spinPhase;
        s32 gravityValue = (u16)-0xA0;
        scratch[1] = count;
        do {
            s32 sinVal;
            s32 cosVal;
            particle = &task4->scatterRings[slotIndex];
            particle->qX = some1;
            particle->qDepth = scratch[0];
            particle->qHeight = some0;
            angle = *unk8E2;
            angle += (slotIndex << 7);
            angle &= 0x3FF;
            sinVal = SIN(angle);
            cosVal = COS(angle);
            sinVal >>= 7;
            (void)cosVal;
            particle->qVelX = sinVal;
            particle->qVelDepth = 0xA0;
            particle->qVelHeight = (s32)(angle + 0x500);
            particle->qGravity = gravityValue;
            particle->life = 1;
            particle->age = 0;
        } while (++slotIndex < scratch[1]);
    }

    while (slotIndex < 8) {
        SpecialStageParticle *ptr = &task4->scatterRings[slotIndex];
        ptr->life = 0;
        slotIndex++;
    }
#endif
}

void SpecialStageObjects_UpdateScatter(SpecialStageSession *ctx)
{
    s16 slotIndex;
    s32 unusedValue;
    u32 unusedWord;
    u8 unusedByte;
    SpecialStageParticle *particle;
    SpecialStageObjectLayer *task4 = TASK_PAYLOAD(ctx->objectsTask);

    for (slotIndex = 0; slotIndex < 8; slotIndex++) {
        particle = &task4->scatterRings[slotIndex];
        if (particle->life != 0) {
            particle->qX = (s32)(particle->qX + (particle->qVelX << 8));
            particle->qDepth = (s32)(particle->qDepth + (particle->qVelDepth << 8));
            particle->qHeight = (s32)(particle->qHeight + particle->qVelHeight);
            particle->qVelHeight = (s32)(particle->qVelHeight + particle->qGravity);

            if (++particle->age > 0x1DU) {
                particle->life = 0U;
            }
        }
    }
}

void SpecialStageObjects_DrawScatterRing(s16 slot, SpecialStageParticle *particle)
{
    SpecialStageWorldPoint worldPoint;
    SpecialStageProjectedEntry projection;
    u16 *pSp14;
    s32 spriteX;
    s32 oamSlot;
    s32 spriteY;
    u16 *oamAffine;
    void *unusedPtr;
    SpecialStageObjectLayer *strc4 = TASK_PAYLOAD(gRunningTask);
    SpecialStageSession *ctx = strc4->ctx;
    SpriteInstance *sprDest = &strc4->sprWorldPool[20 + slot];
    SpecialStageCameraState *taskC = TASK_PAYLOAD(ctx->cameraTask);
    s32 value;
    value = 30 - (taskC->qBaseAltitude >> 8);

    worldPoint.qX = particle->qX;
    worldPoint.qDepth = particle->qDepth;
    worldPoint.qHeight = particle->qHeight * 0x10;

    worldPoint.spriteOffsetX = 8;
    worldPoint.spriteOffsetY = 8;
    worldPoint.reserved10 = 0;
    worldPoint.heightBias = 5;

    pSp14 = (u16 *)&projection;
    if (SpecialStageGround_ProjectPoint(&projection, &worldPoint, strc4->ctx, value)) {
        spriteX = projection.screenX;
        spriteY = projection.screenY - projection.heightOffset;
        CpuCopy32(&strc4->sprPropA, sprDest, sizeof(*sprDest));
        oamSlot = slot + 0x18;
        sprDest->frameFlags = 0xC0060 | oamSlot;
        sprDest->x = spriteX;
        sprDest->y = strc4->scatterYShift + spriteY;
        sprDest->oamOrderBits = 0x180;
        SpecialStage_BuildAffineOam(sprDest);

        oamAffine = &gOamShadow[oamSlot * 4].all.affineParam;
        *oamAffine = pSp14[6];
        oamAffine += 4;
        *oamAffine = pSp14[7];
        oamAffine += 4;
        *oamAffine = pSp14[8];
        oamAffine += 4;
        *oamAffine = pSp14[9];
    }
}

void SpecialStageObjects_DrawExplosion(s16 slot, SpecialStageParticle *particle)
{
    SpecialStageWorldPoint worldPoint;
    SpecialStageProjectedEntry projection;
    u16 *pSp14;
    s32 spriteY;
    s32 spriteX;
    s32 oamSlot;
    u16 *oamAffine;
    SpecialStageObjectLayer *strc4 = TASK_PAYLOAD(gRunningTask);
    SpecialStageSession *ctx = strc4->ctx;
    SpriteInstance *s = &strc4->sprPropG;
    SpecialStageCameraState *taskC = TASK_PAYLOAD(ctx->cameraTask);
    s32 value = 30 - (taskC->qBaseAltitude >> 10);

    worldPoint.qX = particle->qX;
    worldPoint.qDepth = particle->qDepth;
    worldPoint.qHeight = particle->qHeight;
    worldPoint.spriteOffsetX = 8;
    worldPoint.spriteOffsetY = 8;
    worldPoint.reserved10 = 0;
    worldPoint.heightBias = 5;

    pSp14 = (u16 *)&projection;
    if ((SpecialStageGround_ProjectPoint(&projection, &worldPoint, strc4->ctx, value))) {
        spriteX = projection.screenX;
        spriteY = projection.screenY - projection.heightOffset;
        // TODO: A CpuCopy to itself? This must've been a macro in all these functions, right?
        CpuCopy32(s, s, sizeof(*s));
        oamSlot = (s16)slot + 0x14;
        s->frameFlags = oamSlot | 0xC0060;
        s->x = spriteX;
        s->y = spriteY;
        s->oamOrderBits = 0xC0;
        SpecialStage_BuildAffineOam(s);

        oamAffine = &gOamShadow[oamSlot * 4].all.affineParam;
        *oamAffine = pSp14[6];
        oamAffine += 4;
        *oamAffine = pSp14[7];
        oamAffine += 4;
        *oamAffine = pSp14[8];
        oamAffine += 4;
        *oamAffine = pSp14[9];
    }
}

void SpecialStageObjects_FireMissile(SpecialStageWorldPoint *origin)
{
    SpecialStageParticle *missile;
    u8 unusedByte;
    u8 slotIndex;
    SpecialStageObjectLayer *strc4 = TASK_PAYLOAD(gRunningTask);
    SpecialStageSession *ctx = strc4->ctx;
    SpecialStagePlayerState *player = TASK_PAYLOAD(ctx->playerTask);
    s32 value = ctx->qCamX;
    s32 *pUnk8C;
    value += ((120 - player->screenX) << 14);

    for (slotIndex = 0, pUnk8C = &player->qPosDepth; slotIndex < 4; slotIndex++) {
        missile = &strc4->missiles[slotIndex];
        if (missile->life == 0) {
            s32 unusedValue, depthRel, heightScaled;
            missile->qX = origin->qX;
            missile->qDepth = origin->qDepth;
            missile->qHeight = origin->qHeight;
            missile->qVelX = (s32)((value - origin->qX) * 0x23) >> 11;
            depthRel = origin->qDepth;
            depthRel -= Q(0x68C4);
            missile->qVelDepth = (s32)(*pUnk8C - depthRel) >> 6;
            heightScaled = (origin->qHeight) >> 4;
            unusedValue = 0x8C00 - heightScaled;
            missile->qVelHeight = (s32)(unusedValue - player->qAltitude) >> 2;
            missile->qGravity = 0;
            missile->life = 1;
            missile->age = 0;
            return;
        }
    }
}

s16 SpecialStageObjects_UpdateMissiles(s16 startCount, SpecialStageProjectedEntry *outList, s32 unused)
{
    SpecialStageWorldPoint worldPoint;
    SpecialStageProjectedEntry projection;
    s32 altitudeShift;
    SpecialStageObjectLayer *strc4 = TASK_PAYLOAD(gRunningTask);
    SpecialStageSession *ctx = strc4->ctx;
    SpecialStagePlayerState *task8 = TASK_PAYLOAD(ctx->playerTask);
    SpecialStageCameraState *taskC = TASK_PAYLOAD(ctx->cameraTask);
    s32 playerDepth;
    s32 unusedValue;
    SpecialStageParticle *missile;
    SpecialStageProjectedEntry *outEntry;
    s16 unusedShort;
    s16 slotIndex;
    s32 hitXMin;
    s32 hitHeightMin;
    s32 missileHeight;
    s32 unusedValue2;
    s32 missileDepth;
    s32 missileDepthHi;
    s32 missileX;
    s32 missileXHi;
    s32 playerHeight;
    s32 playerX;
    s16 result;
    s32 playerScreenXRaw;

    result = startCount;
    playerX = (ctx->qCamX >> 16);
    playerScreenXRaw = task8->screenX;
    missileX = 120;
    playerX += ((s32)(missileX - playerScreenXRaw) >> 2);
    playerDepth = (task8->qPosDepth >> 16);
    playerScreenXRaw = (task8->qAltitude >> 8);
    missileX = 120;
    missileX -= playerScreenXRaw;
    playerHeight = missileX;
    altitudeShift = 30 - (taskC->qBaseAltitude >> 10);
    playerHeight += altitudeShift;

    for (slotIndex = 0; slotIndex < 4; slotIndex++) {
        missile = &strc4->missiles[slotIndex];
        if (missile->life != 0) {
            missileX = missile->qX;
            missileX += missile->qVelX;
            missile->qX = missileX;
            missileDepth = missile->qDepth + missile->qVelDepth;
            missile->qDepth = missileDepth;
            missile->qHeight += missile->qVelHeight;
            missileXHi = missileX >> 0x10;
            missileDepthHi = missileDepth >> 0x10;
            missileHeight = missile->qHeight >> 0xC;
            hitXMin = playerX - 10;
            if ((missileXHi > hitXMin) && (missileXHi < (s32)(hitXMin + 0x14)) && (missileDepthHi > (s32)(playerDepth - 10))
                && (missileDepthHi < (s32)(playerDepth + 8))) {
                hitHeightMin = playerHeight - 0x11;
                if ((missileHeight >= hitHeightMin) && (missileHeight <= (s32)(hitHeightMin + 0x25))) {
                    SpecialStagePlayer_TakeDamage(ctx, 5);
                }
            }

            worldPoint.qX = missile->qX;
            worldPoint.qDepth = missile->qDepth;
            worldPoint.qHeight = missile->qHeight;
            worldPoint.spriteOffsetX = 8;
            worldPoint.spriteOffsetY = 8;
            worldPoint.reserved10 = 0;
            worldPoint.heightBias = 5;

            if (SpecialStageGround_ProjectPoint(&projection, &worldPoint, strc4->ctx, altitudeShift) == 0) {
                missile->life = 0;
            } else {
                outEntry = &outList[result];
                CpuCopy32(&projection, outEntry, sizeof(*outEntry));
                outEntry->drawCode = 6;
                result++;
            }
        }
    }

    return (s16)result;
}

// // TODO: Should be void SpecialStageObjects_DrawNothing(s16 param0, SpecialStageProjectedEntry *param1);
void SpecialStageObjects_DrawNothing(s16 slot, u16 *projected) { }

void SpecialStageObjects_SpawnExplosion(SpecialStageSession *ctx, s32 *origin)
{
    s16 slotIndex;
    u8 unusedByte;
    SpecialStageObjectLayer *strc = TASK_PAYLOAD(ctx->objectsTask);

    SpecialStageParticle *explosion = &strc->explosions[0];

    for (slotIndex = 0; slotIndex < (s32)ARRAY_COUNT(strc->explosions); slotIndex++, explosion++) {
        if (explosion->life == 0) {
            explosion->qX = origin[0];
            explosion->qDepth = origin[1];
            explosion->qHeight = origin[2];
            explosion->qVelX = 0;
            explosion->qVelDepth = 0;
            explosion->qVelHeight = 0;
            explosion->qGravity = 0;
            explosion->age = 0;
            explosion->life = 4;
            break;
        }
    }
}

s16 SpecialStageGround_ProjectPoint(SpecialStageProjectedEntry *out, SpecialStageWorldPoint *point, SpecialStageSession *ctx, s32 altitudeShift)
{
    s32 altitudeShiftCopy;
    SpecialStageGroundLayer *ground;
    s32 rowFixed;
    s32 screenCenterX;
    s32 viewAngleIdx;
    s32 sinView;
    s32 relDepth;
    s32 viewDepth;
    s32 relX;
    s32 cosView;
    s32 viewX;
    s32 halfWidth;
    s32 minX, maxX;
    s32 rowScaleInt;
    s32 yMin, yMax;
    s16 stepSize;
    s16 row;
    SpecialStageCameraState *taskC;

    altitudeShiftCopy = altitudeShift;
    ground = TASK_PAYLOAD(ctx->groundTask);
    taskC = TASK_PAYLOAD(ctx->cameraTask);
    viewAngleIdx = TRIG_WRAP_ANGLE(-ctx->viewAngle);
    sinView = SIN(viewAngleIdx) * 4;
    cosView = COS(viewAngleIdx);
    {
        s32 a1x = point->qX;
        s32 a1y;
        relX = (taskC->qLateralPos - a1x);
        a1y = point->qDepth;
        relDepth = (ctx->qCamDepth - a1y);
    }
    viewX = (((sinView >> 8) * (relDepth >> 8)) + ((cosView >>= 6) * (relX >> 8))) >> 2;
    viewDepth = ((((-sinView) >> 8) * (relX >> 8)) + (cosView * (relDepth >> 8))) >> 1;

    yMin = ctx->rowDepthMin;
    {
        u8 *p8DF = &ctx->firstRow;
        yMax = ctx->rowTable[*p8DF].y;
        if ((viewDepth <= yMin) || (viewDepth >= yMax)) {
            return 0;
        }
        stepSize = ctx->searchStep;
        row = ctx->searchStart;
        while (stepSize != 0) {
            if (row > 0x9F) {
                row = row - (stepSize >> 1);
            } else if (row < *p8DF) {
                row = row + (stepSize >> 1);
            } else if (ctx->rowTable[row].y > viewDepth) {
                row = row + (stepSize >> 1);
            } else if (ctx->rowTable[row].y < viewDepth) {
                row = row - (stepSize >> 1);
            } else {
                break;
            }
            stepSize >>= 1;
        }
        halfWidth = ctx->rowTable[row].x >> 1;
        minX = ((-halfWidth) * 9) >> 3;
        maxX = (halfWidth * 9) >> 3;
        rowFixed = row << 0x10;
        if ((viewX <= minX) || (viewX >= maxX)) {
            return 0;
        }
        out->row = (s16)row;
        out->screenY = (s16)((((u16)row - point->spriteOffsetY) - ((point->heightBias << 0x10) / ((s32 *)ground->rowScaleTable)[row])) + altitudeShiftCopy);
        screenCenterX = 0x78 - ((viewX * 0x87) / maxX);
        out->centerX = screenCenterX;
        out->screenX = (s16)(screenCenterX - point->spriteOffsetX);

        if (point->qHeight != 0) {
            out->heightOffset = ((((point->qHeight * 8) / ((s32 *)ground->rowScaleTable)[row]) * 9) >> 2);
        } else {
            out->heightOffset = point->qHeight;
        }
        rowScaleInt = (((s32 *)ground->rowScaleTable)[row]) >> 8;
        out->affinePA = (s16)rowScaleInt;
        out->affinePD = (s16)rowScaleInt;
        out->affinePC = 0;
        out->affinePB = 0;
        return 1;
    }
}

void SpecialStage_BuildAffineOam(SpriteInstance *s)
{
    s32 x;
    s32 y;
    OamData *oam;
    const SpriteFrameInfo *sprDims;
    const u16 *oamSrc;
    u32 tileOffsetX;
    u32 width, height;
    s16 subFrameIndex;
    s16 numSubFrames;

    if ((s->frameIdx >> 0x1C) == 0) {
        sprDims = &gSpriteTableBase->dimensions[s->animId][s->frameIdx];
    } else {
        sprDims = (const SpriteFrameInfo *)(((u8 *)gSpriteTableBase->dimensions[s->animId]) + s->frameIdx * 16);
    }
    s->subFrameCount = sprDims->numSubframes;
    width = sprDims->width;
    height = sprDims->height;
    x = s->x - (width >> 1);
    y = s->y - (height >> 1);

    numSubFrames = sprDims->numSubframes;
    for (subFrameIndex = 0; subFrameIndex < numSubFrames; subFrameIndex++) {
        oamSrc = gSpriteTableBase->oamData[s->animId];
        oam = SpriteOam_Claim(SPRITE_READ_OAM_ORDER(s));
        if (oam == iwram_end) {
            break;
        }

        if (subFrameIndex == 0) {
            s->oamFirstSlot = gOamNodeNext - 1;
        }
        DmaCopy16(3, (void *)(oamSrc + ((sprDims->oamIndex + subFrameIndex) * 3)), oam, sizeof(OamDataShort));
        tileOffsetX = oam->all.attr1 & 0x1FF;
        oam->all.attr0 = (y + (oam->all.attr0 & 0xFF)) & 0xFF;
        oam->all.attr0 |= 0x300;
        oam->all.attr1 &= 0xFE00;
        oam->all.attr1 |= (s->frameFlags & 0x1F) << 9;
        oam->all.attr1 |= (x + tileOffsetX) & 0x1FF;
        oam->all.attr2 += s->paletteSlot << 0xC;
        oam->all.attr2 |= (s->frameFlags & 0x3000) >> 2;
        oam->all.attr2 += GET_TILE_NUM(s->tiles);
    }
}

void SpecialStage_ResetVram(void)
{
    gSpecialStageVramCursor = (u16 *)(OBJ_VRAM0);
    gSpecialStageGroupVram = NULL;
}

void SpecialStage_InitBackground(BgLayerState *bg, s32 charBase, s32 screenBase, u16 tilemapId, u16 targetTilesX, u16 targetTilesY, u8 paletteOffset,
                 u8 flags, u16 scrollX, u16 scrollY)
{
    bg->tileGfx.dstAddr = BG_CHAR_ADDR(charBase);
    bg->tileGfx.animId = 0;
    bg->vramMap = BG_SCREEN_ADDR(screenBase);
    bg->reserved18 = 0;
    bg->reserved1A = 0;
    bg->mapAssetId = tilemapId;
    bg->srcTileX = 0;
    bg->srcTileY = 0;
    bg->destTileX = 0;
    bg->destTileY = 0;
    bg->viewTilesX = targetTilesX;
    bg->viewTilesY = targetTilesY;
    bg->paletteOffset = paletteOffset;
    bg->animFrameIdx = 0;
    bg->animTicksLeft = 0;
    bg->flags = flags;
    bg->scrollX = scrollX;
    bg->scrollY = scrollY;
    BgLayer_RenderTilemap(bg);
}

void SpecialStage_InitSprite(SpriteInstance *inSprite, s8 useSharedVram, s32 tileCount, AnimIndex anim, u32 frameFlags, s16 x, s16 y, s16 oamOrder, u8 pattern, u8 palId)
{
    SpriteInstance sprDummy;
    SpriteInstance *s;

    if (inSprite != NULL) {
        s = inSprite;
    } else {
        s = &sprDummy;
    }

    if (useSharedVram != 0) {
        if (gSpecialStageGroupVram == NULL) {
            gSpecialStageGroupVram = gSpecialStageVramCursor;
        }
        s->tiles = gSpecialStageGroupVram;
    } else {
        s->tiles = gSpecialStageVramCursor;
    }

    s->animId = anim;
    s->frameFlags = frameFlags;
    s->x = x;
    s->y = y;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(oamOrder);
    s->qFrameTimer = 0;
    s->lastAnimId = -1;
    s->variant = pattern;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = palId;
    s->hitboxSlots[0].index = -1;
    SpriteAnim_Step(s);

    switch (useSharedVram) {
        case 0:
            gSpecialStageVramCursor += tileCount * TILE_SIZE_4BPP;
            gSpecialStageGroupVram = NULL;
            return;
        case 1:
            gSpecialStageGroupVram += tileCount * TILE_SIZE_4BPP;
            return;
    }
}

s16 SpecialStage_MeasureAnimTileCount(const SpecialStagePlayerAnim *animList)
{
    s16 numTiles;

    numTiles = 0;
    while (animList->animId != (u16)-1) {
        if (numTiles < animList->tileCount) {
            numTiles = animList->tileCount;
        }

        animList++;
    }

    return numTiles;
}

void SpecialStageResults_Create(u8 won, u8 zone, u8 character, u8 emeraldFlags)
{
    SpecialStageResultScene *results = TASK_PAYLOAD(Tasks_Spawn(SpecialStageResults_TaskInit, sizeof(SpecialStageResultScene), 0x2000U, 0U, SpecialStageResults_OnDestroy));
    results->character = character;
    results->zone = zone;
    results->gotEmerald = (won == 0) ? 0 : 1;
    results->holdTimer = 0;
    results->orbitPhase = 0;
    results->slideFramesLeft = 0x10;
    results->emeraldFlags = emeraldFlags;

    if (results->gotEmerald != 0) {
        results->emeraldFlags = (u8)((1 << zone) | emeraldFlags);
    } else {
        results->orbitPhase = 0x8000;
    }
}

void SpecialStageResults_TaskInit(void)
{
    s32 multiEmerald;
    SpriteInstance *s;
    s16 yShift;
    u8 i;
    u8 emeraldCount;
    const s32 charBase = 0;
    const s32 screenBase = 7;

    SpecialStageResultScene *strc288 = TASK_PAYLOAD(gRunningTask);

    gDisplayControl = DISPCNT_OBJ_ON | DISPCNT_BG1_ON | DISPCNT_OBJ_1D_MAP | DISPCNT_MODE_0;
    gBgControlRegs[1] = BGCNT_SCREENBASE(screenBase) | BGCNT_CHARBASE(charBase) | BGCNT_PRIORITY(3);
    gBgScrollShadow[1][0] = 0;
    gBgScrollShadow[1][1] = 0;
    SpecialStage_InitBackground(&strc288->bgGround, charBase, screenBase, TILEMAP_SPECIAL_STAGE_BG1, DISPLAY_WIDTH / TILE_WIDTH, DISPLAY_HEIGHT / TILE_WIDTH, 0,
                BGLAYER_FLAGS_SLOT(1), 0, 0);
    gBlendRegs.fadeAmount = 0;
    gBlendRegs.ctrlBits = 0;
    gBlendRegs.alphaWeights = 0;
    gSpecialStageVramCursor = (void *)OBJ_VRAM0;
    gSpecialStageGroupVram = NULL;

    if (gStageData.specialStageFromMenu == 0) {
        if (strc288->gotEmerald != 0) {
            s = &strc288->sprMsgMiddle;
            SpecialStage_InitSprite(s, 1, kSpecialStageResultEmeraldTiles[strc288->character].tileCount, kSpecialStageResultEmeraldTiles[strc288->character].animId, 0, 0x104, 0x14, 0,
                        kSpecialStageResultEmeraldTiles[strc288->character].variant, 0);
            SpecialStage_InitSprite(&strc288->sprMsgLeft, 1, ANIM_TILE_BUDGET_VARIANT(ANIMATION_SP_STAGE_UI_RESULT_MESSAGES, 1), ANIMATION_SP_STAGE_UI_RESULT_MESSAGES, 0,
                        0x14A, 0x1C, 0, 1U, 0);
            m4aSongNumStart(BGM_SPECIAL_STAGE_RESULT_GOT_EMERALD);
        } else {
            SpecialStage_InitSprite(&strc288->sprMsgRight, 1, ANIM_TILE_BUDGET_VARIANT(ANIMATION_SP_STAGE_UI_RESULT_MESSAGES, 0), ANIMATION_SP_STAGE_UI_RESULT_MESSAGES, 0,
                        0x42, 0x1C, 0, 0, 0);
            m4aSongNumStart(BGM_SPECIAL_STAGE_RESULT_NO_EMERALD);
        }
    } else {
        const AnimIndex anim = ANIMATION_SP_STAGE_DISCLAIMERS;
        emeraldCount = 0;
        multiEmerald = 0;
        yShift = 0;

        for (i = 0; i < 7; i++) {
            if (BIT_EXTRACT(strc288->emeraldFlags, i)) {
                emeraldCount += 1;
            }
        }

        if (emeraldCount > 1) {
            multiEmerald = 1;
        }
        if (strc288->gotEmerald == 0) {
            yShift = -16;
        }
        SpecialStage_InitSprite(&strc288->sprMsgLeft, 1, 8U, anim, 0, 0x1C, yShift + 28, 0, 8U, 0);
        SpecialStage_InitSprite(&strc288->sprEmeraldCount, 1, 6U, anim, 0, 0x40, yShift + 28, 0, emeraldCount, 0);
        SpecialStage_InitSprite(&strc288->sprMsgMiddle, 1, 12, anim, 0, 0x58, yShift + 28, 0, 9U, 0);
        SpecialStage_InitSprite(&strc288->sprMsgRight, 1, 22, anim, 0, 0x8C, yShift + 28, 0, multiEmerald + 10, 0);

        if (strc288->gotEmerald != 0) {
            m4aSongNumStart(BGM_SPECIAL_STAGE_RESULT_GOT_EMERALD);
        } else {
            SpecialStage_InitSprite(&strc288->sprMenuLeft, 1, 20, anim, 0, 0x24, 0x8C, 0, 0xCU, 0);
            SpecialStage_InitSprite(&strc288->sprMenuRight, 1, 8U, anim, 0, 0xAC, 0x8C, 0, 0xEU, 0);
            strc288->menuChoice = 0;
            m4aSongNumStart(BGM_SPECIAL_STAGE_RESULT_NO_EMERALD);
        }
    }

    for (i = 0; i < ARRAY_COUNT(kSpecialStageResultEmeraldSprites); i++) {
        SpriteInstance *s = &strc288->sprEmeraldOrbit[i];
        SpecialStage_InitSprite(s, 1, kSpecialStageResultEmeraldSprites[i].tileCount, kSpecialStageResultEmeraldSprites[i].animId, 0, 0, 0, 0, kSpecialStageResultEmeraldSprites[i].variant, 0);
    }

    gRunningTask->entryFn = SpecialStageResults_TaskSlideIn;
}

void SpecialStageResults_DisplayAll(void)
{
    s16 phaseOffset;
    u16 splinePos;
    SpriteInstance *s;
    s16 x, y;
    s16 wobblePhase;
    s16 res1, res2;
    SpecialStageResultScene *strc288 = TASK_PAYLOAD(gRunningTask);
    u8 i, j;
    s16 orbitX[12];
    s16 orbitY[12];
    s16 yOffset;

    memcpy(&orbitX, kSpecialStageResultOrbitXInit, sizeof(orbitX));
    memcpy(&orbitY, kSpecialStageResultOrbitYInit, sizeof(orbitY));
    yOffset = 0;

    if (gStageData.specialStageFromMenu == 0) {
        if (strc288->gotEmerald != 0) {
            SpriteDraw_Emit(&strc288->sprMsgMiddle);
            SpriteDraw_Emit(&strc288->sprMsgLeft);
        } else {
            SpriteDraw_Emit(&strc288->sprMsgRight);
        }
    } else {
        SpriteDraw_Emit(&strc288->sprMsgLeft);
        SpriteDraw_Emit(&strc288->sprMsgMiddle);
        SpriteDraw_Emit(&strc288->sprMsgRight);
        SpriteDraw_Emit(&strc288->sprEmeraldCount);
        if (strc288->gotEmerald == 0) {
            s = &strc288->sprMenuLeft;
            s->variant = (1 & strc288->menuChoice) + 0xC;
            SpriteAnim_Step(s);
            SpriteDraw_Emit(s);
            s = &strc288->sprMenuRight;
            s->variant = ((strc288->menuChoice ^ 1) & 1) + 0xE;
            SpriteAnim_Step(s);
            SpriteDraw_Emit(s);
            yOffset = -16;
        }
    }
    if (strc288->gotEmerald == 0) {
        strc288->orbitPhase |= 0x8000;
    }

    if ((s16)strc288->orbitPhase >= 0) {
        splinePos = strc288->orbitPhase;
    } else {
        splinePos = 0x8000;
    }
    phaseOffset = (strc288->orbitPhase * 10) / 84;
    wobblePhase = strc288->orbitPhase / 32;

    for (i = 0; i < 7; i++) {
        s16 rowPhase = phaseOffset + (0x92 * i);
        for (j = 0; j < 7; j++) {
            orbitX[j] = (SIN((rowPhase + (j * 0x92)) & TRIG_INDEX_MASK) * (7 - j)) >> 9;
            orbitY[j] = (COS((rowPhase + (j * 0x46)) & TRIG_INDEX_MASK) * (7 - j)) >> 9;
        }

        res1 = MathInterp_SampleBSplineS16(orbitX, splinePos);
        res2 = MathInterp_SampleBSplineS16(orbitY, splinePos);

        x = res1 + 0x6C;
        x += (SIN(((i * 0x91) + wobblePhase) & 0x3FF) * 5) >> 11;

        y = res2 + 0x5D;
        y -= (COS(((i * 0x91) + wobblePhase) & 0x3FF) * 5) >> 11;
        y += yOffset;

        if (BIT_EXTRACT(strc288->emeraldFlags, i)) {
            s = &strc288->sprEmeraldOrbit[i];
        } else {
            s = &strc288->sprEmeraldOrbit[ARRAY_COUNT(strc288->sprEmeraldOrbit) - 1];
        }
        s->x = x;
        s->y = y;
        SpriteDraw_Emit(s);
    }
}

void SpecialStageResults_TaskSlideIn(void)
{
    SpecialStageResultScene *strc288;

    strc288 = TASK_PAYLOAD(gRunningTask);
    if (gStageData.specialStageFromMenu == 0) {
        if (strc288->slideFramesLeft > 0) {
            strc288->slideFramesLeft--;
            if (strc288->gotEmerald != 0) {
                strc288->sprMsgMiddle.x -= 16;
                strc288->sprMsgLeft.x -= 16;
            } else {
                strc288->sprMsgRight.x -= 16;
            }
        }
    }

    strc288->orbitPhase += 0x80;
    SpecialStageResults_DisplayAll();

    if ((s16)strc288->orbitPhase < 0) {
        gRunningTask->entryFn = SpecialStageResults_TaskWaitInput;
    }
}

void SpecialStageResults_TaskWaitInput(void)
{
    SpecialStageResultScene *strc288 = TASK_PAYLOAD(gRunningTask);
    ScreenFadeState *fade = &strc288->screenFader;

    strc288->orbitPhase += 0x80;
    SpecialStageResults_DisplayAll();

    if ((gStageData.specialStageFromMenu == 0) || ((0x7F & strc288->emeraldFlags) == 0x7F)) {
        if (strc288->holdTimer++ > 120) {
            fade->windowId = 1;
            fade->flags = 1;
            fade->level = 0;
            fade->speed = Q(0.25);
            fade->blendAlphaValue = 0;
            fade->blendCtrlValue = 0xBF;
            gRunningTask->entryFn = SpecialStageResults_TaskFadeOut;
        }
    } else {
        if (A_BUTTON & gKeysDown) {
            m4aSongNumStart(SFX_SELECT);
            fade->windowId = 1;
            fade->flags = 1;
            fade->level = 0;
            fade->speed = Q(1);
            fade->blendAlphaValue = 0;
            fade->blendCtrlValue = 0xBF;
            gRunningTask->entryFn = SpecialStageResults_TaskFadeOut;
        } else if (DPAD_SIDEWAYS & gKeysDown) {
            strc288->menuChoice ^= 1;
            m4aSongNumStart(SFX_DPAD_SELECT);
        }
    }
}

void SpecialStageResults_TaskExit(void)
{
    SpecialStageResultScene *results = TASK_PAYLOAD(gRunningTask);
    s32 allEmeraldsNew = 0;

    if (gStageData.specialStageFromMenu == 0) {
        if (results->gotEmerald != 0) {
            if (((0x7F & results->emeraldFlags) == 0x7F) && !(4 & ACTIVE_SAVE_PTR->featureUnlockBits)) {
                allEmeraldsNew = 1;
                ACTIVE_SAVE_PTR->featureUnlockBits |= 4;
            }
            ACTIVE_SAVE_PTR->emeraldMask = results->emeraldFlags;
            SaveGame_WriteIfChanged();
        }

        TASKS_DESTROY_EVERY();
        BG_UPDATE_QUEUE_STALL();
        gBgSpriteListCount = 0;
        VRAM_COPY_QUEUE_STALL();

        if (allEmeraldsNew != 0) {
            CreditsEndBg_Create(0);
        } else {
            s16 zone = gStageData.zone;
            StageEntry_WarpToLevel(LEVEL_ID_OF(zone, 2), 4);
        }
    } else {
        TASKS_DESTROY_EVERY();
        BG_UPDATE_QUEUE_STALL();
        gBgSpriteListCount = 0;
        VRAM_COPY_QUEUE_STALL();

        if ((results->menuChoice != 0) || (results->gotEmerald != 0)) {
            TitleScreen_Relaunch(1);
        } else {
            SpecialStage_Create(0U, 0U, 0U);
        }
    }
}

void SpecialStageResults_OnDestroy(TaskNode *t) { }

void SpecialStageResults_TaskFadeOut(void)
{
    SpecialStageResultScene *strc288 = TASK_PAYLOAD(gRunningTask);
    strc288->orbitPhase += 0x80;
    SpecialStageResults_DisplayAll();

    if (ScreenFade_Advance(&strc288->screenFader) == FADE_STATE_DONE) {
        gRunningTask->entryFn = SpecialStageResults_TaskExit;
    }
}
