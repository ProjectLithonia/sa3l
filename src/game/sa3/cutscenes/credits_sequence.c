#include "global.h"
#include "core.h"
#include "flags.h"
#include "trig.h" // SIN_AS_Q8
#include "malloc_ewram.h"
#include "stage_entry.h" // StageEntry_InitSessionState / StageEntry_WarpToLevel
#include "palette_filter.h"
#include "lib/m4a/m4a.h"
#include "animation_commands_bg.h" // BgLayer_StreamAnimFrames
#include "game/notification_text.h"
#include "game/main_menu.h" // MainMenu_Create()
#include "game/save.h" // ACTIVE_SAVE_PTR
#include "game/sa3/stage/stage.h" // gStageData
#include "game/shared/stage/player.h" // SOLO_TEAM_SIZE
#include "game/sa3/title_screen.h" // TitleScreen_Create
#include "constants/animations.h"
#include "constants/songs.h"
#include "constants/tilemaps.h"
#include "constants/zones.h"

// TODO: Do we have an enum for this already?
typedef enum {
    CREDITS_CHAR_SONIC,
    CREDITS_CHAR_TAILS,
    CREDITS_CHAR_KNUCKLES,
    CREDITS_CHAR_CREAM,
    CREDITS_CHAR_AMY,

    CREDITS_CHAR_TOTAL
} CreditsCharOrder;

#define CREDITS_BENCH_CHAR_COUNT (CREDITS_CHAR_TOTAL - SOLO_TEAM_SIZE)

typedef enum {
    CREDITS_GFX_SONIC,
    CREDITS_GFX_TAILS,
    CREDITS_GFX_KNUCKLES,
    CREDITS_GFX_CREAM,
    CREDITS_GFX_AMY,
    CREDITS_GFX_CHEESE,

    CREDITS_GFX_TOTAL
} CreditsCharGfx;

typedef struct {
    /* 0x000 */ u8 *sceneStepRef;
    /* 0x004 */ u8 blendIndex;
    /* 0x005 */ u8 cheeseSlot;
    /* 0x006 */ u8 groupASlotChar[3]; // CREDITS_BENCH_CHAR_COUNT
    /* 0x009 */ u8 groupBSlotChar[3]; // CREDITS_BENCH_CHAR_COUNT
    /* 0x00C */ u8 runPhase[3];
    /* 0x010 */ u16 runPhaseTimer[3];
    /* 0x016 */ u16 frameTimer;
    /* 0x018 */ u8 windowInitDone;
    /* 0x01A */ u16 qBlendLevel;
    /* 0x01C */ u8 *vramCursor;
    /* 0x028 */ PointS32 qScroll;
    /* 0x028 */ PointS32 qSlotPos[3];
    /* 0x040 */ PointS32 qSlotOffset;
    /* 0x048 */ SpriteInstance sprCheeseA;
    /* 0x070 */ SpriteInstance sprCheeseB;
    /* 0x098 */ u8 pad98[0x14];
    /* 0x0AC */ SpriteInstance reservedAC;
    /* 0x0D4 */ u8 padD4[0x4];
    /* 0x0D8 */ BgLayerState bg;
    /* 0x118 */ u8 pad118[0x40];
    /* 0x158 */ SpriteInstance sprGroupA0;
    /* 0x180 */ SpriteInstance sprGroupA1;
    /* 0x1A8 */ SpriteInstance sprGroupA2;
    /* 0x1A8 */ SpriteInstance sprGroupB0;
    /* 0x1A8 */ SpriteInstance sprGroupB1;
    /* 0x1A8 */ SpriteInstance sprGroupB2;
} CreditsRosterState;

typedef struct {
    /* 0x000 */ u8 *sceneStepPtr;
    /* 0x000 */ u8 scrollColumns;
    /* 0x000 */ u8 pad05;
    /* 0x000 */ u16 reserved6;
    /* 0x008 */ u8 *vramCursor;
    /* 0x00C */ PointS32 qPos;
    /* 0x014 */ s32 reserved14;
    /* 0x018 */ s32 qRiseOffset;
    /* 0x01C */ s32 *reserved1C;
    /* 0x01C */ s32 *reserved20;
    /* 0x024 */ SpriteInstance sprStrip;
    /* 0x04C */ SpriteInstance sprPatternB;
    /* 0x074 */ SpriteInstance sprPatternA;
    /* 0x09C */ SpriteInstance sprPatternD;
    /* 0x0C4 */ SpriteInstance sprPatternC;
    /* 0x0EC */ BgLayerState bg;
} CreditsAltarState;

typedef struct {
    /* 0x00 */ u8 index;
    /* 0x02 */ u16 reserved2;
    /* 0x04 */ s32 qWinTop;
    /* 0x08 */ s32 qWinExtent;
} CreditsWipeState;

typedef struct {
    /* 0x000 */ u16 reserved0;
    /* 0x004 */ s32 reserved4;
    /* 0x008 */ s32 qX;
    /* 0x00C */ s32 qY;
    /* 0x010 */ SpriteInstance *spr;
} CreditsRiserState;

typedef struct {
    /* 0x00 */ u8 *sceneStepRef;
    /* 0x04 */ u8 *activeFlagRef;
    /* 0x08 */ u8 childActive;
    /* 0x09 */ u8 kind;
    /* 0x0A */ u8 spotVariant;
    /* 0x0B */ u8 phase;
    /* 0x0C */ winreg_t *windowRegV;
    /* 0x10 */ winreg_t *windowRegH;
    /* 0x14 */ u16 frameTimer;
    /* 0x18 */ s32 qHeight;
    /* 0x1C */ s32 qWidth;
    /* 0x20 */ s32 qLeft;
    /* 0x24 */ s32 qTop;
} CreditsSpotlightState;

typedef struct {
    u8 *sceneStepRef;
    u8 windowSpawned;
    u8 pad05;
    u16 frameTimer;
    u8 pad08[0x4];
    s32 qX;
    s32 qY;
    SpriteInstance sprSpark;
    SpriteInstance sprFlashes[2];
} CreditsSparkState;

typedef struct {
    /* 0x000 */ s32 noticeDone; // TODO: type
    /* 0x004 */ u8 sceneStepRef;
    /* 0x005 */ u8 timelineIndex;
    /* 0x006 */ u8 subPhase;
    /* 0x008 */ u16 frameTimer;
    /* 0x008 */ u8 *vramCursor;
    /* 0x008 */ s32 qFadeLevel;
    /* 0x008 */ s32 qLeadX;
    /* 0x008 */ s32 qLeadY;
    /* 0x008 */ s32 qPartnerX;
    /* 0x008 */ s32 qPartnerY;
    /* 0x028 */ PointS32 qNoticePos;
    /* 0x008 */ s32 reserved2C;
    /* 0x008 */ s32 qRiseOffset;
    /* 0x034 */ SpriteInstance sprMarker;
    /* 0x05C */ SpriteInstance sprCheeseA;
    /* 0x084 */ SpriteInstance sprCheeseB;
    /* 0x084 */ SpriteInstance sprLeadB;
    /* 0x0D4 */ SpriteInstance sprLeadA;
    /* 0x0FC */ SpriteInstance sprPartnerB;
    /* 0x124 */ SpriteInstance sprPartnerA;
    /* 0x14C */ NotifTextState *notificationText;
} CreditsPreCutsceneState;

typedef struct {
    u8 section;
    u8 exitStep;
    u8 tilemapOffset;
    u8 initDone;
    u16 qFadeLevel;
    u16 frameTimer;
    s32 qScrollX;
    s32 reservedC;
    BgLayerState bg;
    u8 pad50[0x40]; // TODO: struct BgLayerState ?
} CreditsScrollBgState;

typedef struct {
    u16 frameTimer;
    u8 initDone;
    u8 pad03;
    u16 blendYLevel;
    BgLayerState bg;
} CreditsBackdropState;

typedef struct {
    /* 0x00 */ u8 reserved0;
    /* 0x01 */ u8 stageChoice;
    /* 0x01 */ u8 modeArg;
    /* 0x01 */ u8 pad03;
    /* 0x01 */ u16 reserved4;
    /* 0x01 */ u16 reserved6;
    /* 0x02 */ u8 pad08[0x40];
} CreditsStageWarpState;

typedef struct {
    /* 0x00 */ u8 language;
    /* 0x01 */ u8 mode;
    /* 0x02 */ u16 initDone;
    /* 0x04 */ u16 qFadeLevel;
    /* 0x06 */ s16 frameTimer;
    /* 0x08 */ BgLayerState bg;
} CreditsTextScreenState;

typedef struct {
    /* 0x00 */ u8 reserved0;
    /* 0x02 */ u16 frameTimer;
    /* 0x02 */ u16 stepDone;
    /* 0x02 */ u16 qFadeLevel;
    /* 0x08 */ s32 qGemerlX;
    /* 0x0C */ s32 qGemerlY;
    /* 0x10 */ s32 qCreamX;
    /* 0x14 */ s32 qCreamY;
    /* 0x18 */ u8 *vramCursor;
    /* 0x1C */ SpriteInstance gemerl;
    /* 0x44 */ SpriteInstance sprCream;
} CreditsGemerlCreamState; /* 0x6C */

typedef struct {
    /* 0x000 */ u8 variant;
    /* 0x001 */ u8 fadeStep;
    /* 0x002 */ s16 stepDelay;
    /* 0x004 */ ColorBits srcPalette[16 * PAL_BANK_COLORS];
    /* 0x204 */ s32 fadeDeltas[16 * PAL_BANK_COLORS][3];
} CreditsPaletteFadeState;

typedef struct {
    bool8 initDone;
    u8 pad01;
    u8 sequenceIndex;
    u8 pad03;
    s16 frameTimer;
    u16 qFadeLevel;
} CreditsSequencerState;

typedef struct {
    u8 *sceneStepPtr;
    u8 slot;
    s8 direction;
    u16 reserved6;
    s16 wavePhase; // signed in 40_A, unsigned in 40_B
    u8 *vramCursor;
    s32 qX;
    s32 qY;
    SpriteInstance spr;
} CreditsFlyerState;

typedef struct {
    u8 *sceneStepPtr;
    u8 initDone;
    s8 pad05;
    u16 qFadeLevel;
    u16 frameTimer; // signed in 40_A, unsigned in 40_B
    u8 *vramCursor;
    s32 qX;
    s32 qY;
    SpriteInstance spr;
} CreditsHoverState;

typedef struct {
    u8 pad00;
    u8 pad01[0x17];
} CreditsMarkerState;

typedef struct {
    u8 *sceneStepPtr;
    u16 reserved4;
    s32 qX;
    s32 qY;
    SpriteInstance sprItems[4];
    SpriteInstance sprExtraA;
    SpriteInstance sprExtraB;
} CreditsBannerState;

typedef struct {
    u8 *sceneStepPtr; // TODO: type
    u16 initDone;
    u16 qFadeLevel;
    u16 frameTimer;
    s32 reservedC;
    s32 reserved10;
    BgLayerState bg;
} CreditsTitleCardState;

typedef struct {
    u8 language;
    u8 speed;
    s16 frameTimer;
    u16 qFadeLevel;
    u16 initDone;
    s32 qWinExtent;
    s32 reservedC;
    s32 qWinTop;
    s32 qBgScrollX;
    s32 qBgScrollY;
    s32 qSpriteAX;
    s32 qSpriteAY;
    s32 qSpriteBX;
    s32 qSpriteBY;
    SpriteInstance sprBanner[2];
    SpriteInstance sprIconA;
    SpriteInstance sprIconB;
    BgLayerState bgA;
    BgLayerState bgB;
} CreditsEndScreenState;

typedef struct {
    u8 initDone;
    u8 phase;
    u16 qFadeLevel;
    s16 frameTimer;
    s32 qX;
    s32 qY;
    s32 reserved10;
    s32 reserved14;
    s32 qBgScrollX;
    s32 qBgScrollY;
    s32 qWaveA;
    s32 qWaveB;
    u8 pad28[0x4];
    SpriteInstance spr;
    BgLayerState bgA;
    BgLayerState bgB;
} CreditsEndBgState;

typedef struct {
    u8 mode;
    u8 firstIndex;
    u8 batch;
    u8 pad03;
    u16 reserved4;
    s32 qOffsetA;
    u32 qOffsetB;
    u8 *vramCursor;
    SpriteInstance sprLines[35];
    SpriteInstance sprExtras[4];
} CreditsNameRollState;

#define CREDITS_NAME_CAPACITY 32
// TODO: Assert(ARRAY_COUNT(str) < CREDITS_NAME_CAPACITY)
// TODO: Is \0 part of the string or not? --> data[6] or data[7] ?
// TODO: Data members changed from u8[6], so macro needs to account for that!
#define CREDITS_NAME_INIT(str, ...)                                                                                                            \
    .txtLength = ARRAY_COUNT(str);                                                                                                         \
    .txt = str;                                                                                                                            \
    .data = __VA_ARGS__;
typedef struct {
    u8 charCount;
    u8 chars[CREDITS_NAME_CAPACITY + 1]; // +1 for '\0'
    u16 startX;
    s16 startY;
    u8 styleData[2];
} CreditsNameEntry; /* 0x28 */

typedef struct {
    u8 entryIndex;
    s32 *offsetXRef;
    s32 *scrollYRef;
    s32 x;
    s32 yOffset;
    PointS32 positions[35];
    SpriteInstance *s;
} CreditsEntryLineState;

typedef struct {
    u8 mode;
    u8 step;
    s8 blinkTimer;
    s16 frameTimer;
    u16 qFadeLevel;
    u8 *vramCursor;
    s32 qX;
    s32 qY;
    SpriteInstance sprHead;
    SpriteInstance sprLetters[15];
} CreditsLetterRollState;

typedef struct {
    u8 entryIndex;
    u8 labelIndex;
    s32 *offsetXRef;
    s32 *scrollYRef;
    s32 qX;
    s32 qY;
    SpriteInstance *s;
} CreditsEntrySpriteState;

void CreditsNameRoll_SpawnLine(u8 entryIndex, SpriteInstance *sprArg1, s32 *qOffsetXPtr, s32 *qScrollYPtr);
void CreditsNameRoll_SpawnLabel(u8 entryIndex, u8 labelIndex, SpriteInstance *glyphSprites, s32 *qOffsetXPtr, s32 *qScrollYPtr);
void CreditsNameRoll_UpdateBlendHBlank(CreditsNameRollState *UNUSED strc62C);
void CreditsNameRoll_TaskScrollEnd(void);
void CreditsNameRoll_CreateCongratulations(u8 rollVariant);
void CreditsNameRoll_SpawnLine(u8 entryIndex, SpriteInstance *sprArg1, s32 *qOffsetXPtr, s32 *qScrollYPtr);
extern u32 kCreditsGlyphAdvances[50];
u8 *CreditsRoster_Create(u8 *param0, u8 *vram);
void CreditsRoster_InitSprites(CreditsRosterState *strc248);
void CreditsRoster_SetAnimAll(CreditsRosterState *strc248, u8 param1, u8 param2);
void CreditsRoster_SetAnimAllPalette(CreditsRosterState *strc248, u8 param1, u8 param2);
void CreditsRoster_SetAnimOne(CreditsRosterState *strc248, u8 param1, u8 param2, u8 param3);
void CreditsRoster_InitBackground(CreditsRosterState *strc248);
void CreditsRoster_TaskEnableWindow(void);
void CreditsRoster_TaskScrollIn(void);
void CreditsRoster_TaskFadeDark(void);
void CreditsRoster_TaskBlendIn(void);
void CreditsRoster_TaskSwapPalette(void);
void CreditsRoster_TaskBlendOut(void);
void CreditsRoster_TaskFadeFromDark(void);
void CreditsRoster_TaskRunOff(void);
bool32 CreditsRoster_StepRunOff(CreditsRosterState *strc248, u8 param1);
bool32 CreditsRoster_ScrollDown(CreditsRosterState *strc248);
bool32 CreditsRoster_ScrollUp(CreditsRosterState *strc248);
bool32 CreditsRoster_DrawGroupA(CreditsRosterState *strc248);
bool32 CreditsRoster_DrawGroupB(CreditsRosterState *strc248);
void CreditsPreCutscene_Create(u8 param0);
void CreditsPreCutscene_InitPlayerSprites(CreditsPreCutsceneState *strc150);
void CreditsPreCutscene_SetPlayerAnims(CreditsPreCutsceneState *strc150, u8 param1, u8 param2);
void CreditsPreCutscene_LoadKnucklesAnim(CreditsPreCutsceneState *strc150, u8 param1, u8 param2);
void CreditsPreCutscene_SetPlayerAnimsTrueEnding(CreditsPreCutsceneState *strc150, u8 param1, u8 param2);
void CreditsPreCutscene_TaskEnableWindow(void);
void CreditsPreCutscene_TaskWalkIn(void);
void CreditsPreCutscene_TaskWaitRoster(void);
void CreditsPreCutscene_TaskMoveToMarks(void);
bool32 CreditsPreCutscene_MoveLeadToMark(CreditsPreCutsceneState *strc150);
bool32 CreditsPreCutscene_MovePartnerToMark(CreditsPreCutsceneState *strc150);
void CreditsPreCutscene_TaskInitTrueEnding(void);
void CreditsPreCutscene_TaskSpawnPropsA(void);
void CreditsPreCutscene_TaskSpawnPropsB(void);
void CreditsPreCutscene_TaskWaitStep18(void);
void CreditsPreCutscene_TaskShowNotice(void);
void CreditsPreCutscene_TaskRunOff(void);
void CreditsPreCutscene_TaskHoldThenFade(void);
bool32 CreditsPreCutscene_DrawPlayersA(CreditsPreCutsceneState *strc150); // TODO: called with both strc150 and strc248. Shared base?
bool32 CreditsPreCutscene_DrawPlayersB(CreditsPreCutsceneState *strc150);
bool32 CreditsPreCutscene_DrawPlayersAUnused(CreditsPreCutsceneState *strc150); // Unused. Maybe inline?
bool32 CreditsPreCutscene_DrawPlayersBOffset(CreditsPreCutsceneState *strc150); //
void CreditsAltar_InitBackground(CreditsAltarState *strc12C); //
void CreditsAltar_TaskRise(void);
void CreditsAltar_TaskSettle(void);
u8 CreditsAltar_DrawRow(CreditsAltarState *strc12C, PointU16 *param1); // TODO: maybe not u16, maybe not even PointU16?
void CreditsAltar_DrawStrips(CreditsAltarState *strc12C, PointU16 *param1); // TODO: maybe not u16, maybe not even PointU16?
void CreditsSpotlight_Create(u8 *sceneStepPtr, u8 *activeFlagPtr, u8 kind, u8 spotVariant);
void CreditsSpotlight_TaskShrink(void);
void CreditsSpotlight_TaskFlash(void);
void CreditsSpotlight_TaskHold(void);
void CreditsSpotlight_TaskTrackWait(void);
void CreditsSpotlight_TaskTrack(void);
void CreditsSpotlight_TaskReset(void);
void CreditsSpark_TaskFlicker(void);
void CreditsRoster_OnDestroy(TaskNode *t);
void CreditsRoster_TaskStartPose(void);
void CreditsRoster_TaskWaitStep10(void);
void CreditsRoster_TaskWaitStep11(void);
void CreditsRoster_TaskScrollUp(void);
void CreditsRoster_TaskScrollDown(void);
void CreditsRoster_TaskWaitStep16(void);
void CreditsRoster_TaskChooseExitPose(void);
void CreditsRoster_TaskWaitStep21(void);
void CreditsRoster_TaskInitTrueEnding(void);
void CreditsPreCutscene_TaskWaitPlayersDone(void);
void CreditsPreCutscene_TaskHoldStep8(void);
void CreditsPreCutscene_TaskWaitStep11(void);
void CreditsPreCutscene_TaskFloatToStep13(void);
void CreditsBackdrop_TaskFadeIn(void);
void CreditsBackdrop_OnDestroy(TaskNode *t);
void CreditsSpotlight_OnDestroy(TaskNode *t);
bool32 CreditsSpotlight_StepExpand(CreditsSpotlightState *strc28);
bool32 CreditsSpotlight_StepRetract(CreditsSpotlightState *strc28);
void CreditsSpark_OnDestroy(TaskNode *t);
void CreditsSpark_TaskUpdate(void);
void CreditsRiser_Create(SpriteInstance *);
void CreditsBackdrop_Create(void);
void CreditsAltar_InitBackground(CreditsAltarState *strc12C);
void CreditsAltar_InitSprites(CreditsAltarState *strc12C);
void CreditsAltar_TaskRise(void);
void CreditsAltar_OnDestroy(TaskNode *t);
void CreditsAltar_TaskStart(void);
void CreditsAltar_TaskRun(void);
void CreditsAltar_TaskHold(void);
void CreditsAltar_AdvanceX(CreditsAltarState *strc12C);
void CreditsAltar_TaskWaitExit(void);
void CreditsRiser_TaskRise(void);
void CreditsRiser_OnDestroy(TaskNode *t);
void CreditsScrollBg_Create(u8 slideIndex);

void CreditsPreCutscene_TaskInitNormal(void);
void CreditsPreCutscene_OnDestroy(TaskNode *t);
void CreditsPreCutscene_TaskWaitFinish(void);
void CreditsPreCutscene_TaskSettle(void);
void CreditsPreCutscene_TaskExitLeft(void);
void CreditsPreCutscene_TaskDescend(void);
void CreditsPreCutscene_TaskFadeOut(void);
void CreditsSpotlight_TaskPulse(void);
bool32 CreditsPreCutscene_ScrollLeadOffLeft(CreditsPreCutsceneState *state);
bool32 CreditsPreCutscene_LowerLead(CreditsPreCutsceneState *strc150);
AnimStepResult CreditsPreCutscene_DisplayLead(CreditsPreCutsceneState *strc150);
void CreditsPreCutscene_ScrollPanelLeft(CreditsPreCutsceneState *panel);
u8 *CreditsBanner_Create(u8 *sceneState, u8 *vram);
u8 *CreditsAltar_Create(u8 *sceneState, u8 *vram, s32 *qOffsetPtrs);
bool32 CreditsSpotlight_StepCollapse(CreditsSpotlightState *strc28);
void CreditsPaletteFade_Create(u8 mode);
void CreditsSequencer_TaskHold(void);
void CreditsSequencer_TaskCreateSlide(void);
u8 *CreditsFlyer_Create(u8 *vram, s32 x, s32 y, u8 slot, u8 *sceneState);
u8 *CreditsHover_Create(u8 *sceneState, u8 *vram);

void CreditsScrollBg_TaskFadeInFirst(void);
void CreditsScrollBg_OnDestroy(TaskNode *t);
void CreditsScrollBg_TaskFadeOut(void);
void CreditsScrollBg_TaskFadeIn(void);
void CreditsScrollBg_TaskHold(void);
void CreditsScrollBg_TaskScrollOut(void);
void CreditsNameRoll_Create(u8 a);
void CreditsWipe_Create(void);
void CreditsWipe_TaskAnimate(void);

void CreditsGemerlCream_InitSprites(CreditsGemerlCreamState *strc6C);
void CreditsGemerlCream_TaskFadeIn(void);
void CreditsGemerlCream_TaskEnter(void);
void CreditsGemerlCream_TaskMoveGemerl(void);
void CreditsGemerlCream_TaskHoldPose(void);
void CreditsGemerlCream_TaskPlayPose(void);
void CreditsPaletteFade_TaskPrepare(void);
void CreditsPaletteFade_TaskStep(void);
void CreditsStageWarp_TaskWarp(void);
void CreditsStageWarp_Create(u8 scenePhase);
void CreditsBackdrop_TaskHold(void);
void CreditsWipe_OnDestroy(TaskNode *t);
void CreditsGemerlCream_TaskExit(void);
void CreditsHover_TaskMoveIn(void);
void CreditsGemerlCream_TaskFinish(void);
bool32 CreditsGemerlCream_StepCreamEnter(CreditsGemerlCreamState *strc6C);
bool32 CreditsGemerlCream_StepGemerlEnter(CreditsGemerlCreamState *strc6C);
bool32 CreditsGemerlCream_StepGemerlReturn(CreditsGemerlCreamState *strc6C);
bool32 CreditsGemerlCream_StepBothExit(CreditsGemerlCreamState *strc6C);
AnimStepResult CreditsGemerlCream_DrawSprites(CreditsGemerlCreamState *strc6C);
void CreditsGemerlCream_OnDestroy(TaskNode *t);
void CreditsPaletteFade_OnDestroy(TaskNode *t);
void CreditsStageWarp_OnDestroy(TaskNode *t);
u8 *CreditsTitleCard_Create(u8 *sceneState, u8 *vram);
void CreditsFlyer_TaskFlyIn(void);
void CreditsFlyer_OnDestroy(TaskNode *t);
void CreditsHover_OnDestroy(TaskNode *t);
bool32 CreditsHover_StepToPosition(CreditsHoverState *strc40_B);
void CreditsHover_TaskPose(void);
void CreditsHover_TaskFlash(void);
void CreditsTitleCard_TaskFadeIn(void);
void CreditsEndBg_Create(u8 param0);
void CreditsBanner_TaskSlide(void);
void CreditsBanner_OnDestroy(TaskNode *t);
void CreditsTitleCard_OnDestroy(TaskNode *t);
void CreditsTitleCard_TaskHold(void);
void CreditsTextScreen_OnDestroy(TaskNode *t);
void CreditsTextScreen_TaskInit(void);
void CreditsTextScreen_TaskWait(void);
void CreditsEndScreen_Create(void);
void CreditsTextScreen_TaskLaunchIntroUnlocked(void);
void CreditsTextScreen_TaskDestroy(void);
void CreditsTextScreen_TaskLaunchIntro(void);
void CreditsBanner_Draw(CreditsBannerState *strc100);
bool32 CreditsBanner_StepSlideIn(CreditsBannerState *strc100);
bool32 CreditsBanner_StepSlideOut(CreditsBannerState *strc100);

void CreditsTitleCard_TaskFadeOut(void);
void CreditsTextScreen_TaskFadeIn(void);
void CreditsTextScreen_TaskDispatch(void);
void CreditsEndScreen_InitBackgrounds(CreditsEndScreenState *strc14C);
void CreditsEndScreen_DrawFrame(CreditsEndScreenState *strc14C);
bool32 CreditsEndScreen_StepBackgroundScroll(CreditsEndScreenState *strc14C);
bool32 CreditsEndScreen_StepFrameRise(CreditsEndScreenState *strc14C);
void CreditsEndScreen_TaskOpen(void);
void CreditsEndScreen_TaskRaiseFrame(void);
void CreditsEndScreen_OnDestroy(TaskNode *t);
void CreditsEndScreen_TaskScrollBackground(void);
void CreditsEndBg_TaskLaunchIntro(void);

void CreditsFlyer_StepHover(CreditsFlyerState *strc40_A);
void CreditsFlyer_TaskHover(void);
void CreditsFlyer_Draw(CreditsFlyerState *strc40_A);
bool32 CreditsFlyer_StepToTarget(CreditsFlyerState *strc40_A);

void CreditsEndScreen_DrawLabel(CreditsEndScreenState *strc14C);
void CreditsEndScreen_TaskHold(void);
void CreditsEndScreen_TaskClose(void);
void CreditsEndScreen_TaskLaunchIntro(void);
void CreditsEndBg_TaskFadeIn(void);
void CreditsEndBg_UpdateWave(CreditsEndBgState *strcD4);
void CreditsEndBg_ScrollBackground(CreditsEndBgState *strcD4);
void CreditsEndBg_UpdateSpritePos(CreditsEndBgState *strcD4);
void CreditsEndBg_TaskLoadScreen(void);
void CreditsEndBg_TaskWaitInput(void);
void CreditsTextScreen_DrawBackground(CreditsTextScreenState *strc48_C);
void CreditsEndBg_OnDestroy(TaskNode *t);

void CreditsNameRoll_TaskLoadGlyphs(void);
void CreditsNameRoll_TaskLoadLabels(void);
void CreditsNameRoll_TaskScroll(void);
void CreditsNameRoll_OnDestroy(TaskNode *t);
void CreditsEntryLine_OnDestroy(TaskNode *t);

extern void NewGameOpening_StartText(NotifTextState *notif, u8 textId, u16 startX, u16 startY, u8 *vram);
extern void MpLobby_ResetLink();
extern s16 SaveGame_LoadFromFlash(void);

void CreditsLetterRoll_TaskSlideIn(void);
void CreditsLetterRoll_DrawBanner(CreditsLetterRollState *strc294);
bool32 CreditsLetterRoll_StepSlideIn(CreditsLetterRollState *strc294);
void CreditsLetterRoll_TaskAnnounce(void);
void CreditsLetterRoll_DrawLetters(CreditsLetterRollState *strc294);
void CreditsLetterRoll_TaskHold(void);
void CreditsLetterRoll_TaskFadeOut(void);
void CreditsEntrySprite_TaskDisplay(void);
void CreditsEntrySprite_OnDestroy(TaskNode *t);
void CreditsLetterRoll_OnDestroy(TaskNode *t);

extern ColorBits PaletteFilter_MapColor(ColorBits color);

extern const u8 kCreditsScrollBgSectionLengths[7];
extern u8 kCreditsScrollBgIndices[7];

extern const u8 kCreditsCharacterSlotOrder[PLAYABLE_COUNT]; // 0x80D9B74
extern const u16 kCreditsCharTileCounts[CREDITS_CHAR_TOTAL];
extern const TileLoadEntryAnimFirst kCreditsRosterAnimsSonic[8];
extern const TileLoadEntryAnimFirst kCreditsRosterAnimsTails[8];
extern const TileLoadEntryAnimFirst kCreditsRosterAnimsKnuckles[8];
extern const TileLoadEntryAnimFirst kCreditsRosterAnimsCream[8];
extern const TileLoadEntryAnimFirst kCreditsRosterAnimsAmy[8];
extern const TileLoadEntryAnimFirst kCreditsRosterAnimsCheese[8];
extern const TileLoadEntryAnimFirst *kCreditsRosterAnimSets[CREDITS_GFX_TOTAL];
extern const u8 kCreditsMarkX[PLAYABLE_COUNT];
extern const s16 kCreditsTrueEndingStartX[PLAYABLE_COUNT];
/* * TODO:       The number of entries in this is between 0 and the max value of the GBA's blend register!
/  * NOTE(Jace): I'm not 100% sure about this comment anymore... */
extern const u16 kCreditsBlendAlphaRamp[0x10 + 1];
extern u8 kCreditsRunOffSpeeds[8];
extern const u16 kCreditsRunOffPhaseFrames[7];
extern const u8 kCreditsPlayerAnimSequence[0x10];
extern TileLoadEntryAnimFirst kCreditsPlayerAnimsSonic[13];
extern TileLoadEntryAnimFirst kCreditsPlayerAnimsTails[13];
extern const u16 kCreditsTimelineDurations[8];
extern TileLoadEntryAnimFirst *kCreditsPlayerAnimSets[6];
extern const u32 kCreditsPlayerTileCounts[6];
extern const u8 kCreditsSpawnDelays[0x10];
extern const PointS32 kCreditsSpawnPositions[15];
extern const TileLoadEntryAnimFirst kCreditsAltarAnims[10];
extern const u8 kCreditsAltarStripOrigin[4];
extern const u8 kCreditsTimelineSteps[0x18];
extern const ColorBits kCreditsRosterPalette[16 * PAL_BANK_COLORS];
extern const u8 kCreditsAltarRowPattern[0x21];
extern const u8 kCreditsSpotlightFlashFrames[6];
extern const u8 kCreditsSpotlightPulseFrames[9];
extern const TileLoadEntryAnimFirst kCreditsSparkAnims[3];
extern const u16 kCreditsScrollBgTilemaps[12]; // TODO: TilemapAsset enum!
extern const u8 kCreditsWipeTargets[6];
extern s32 kCreditsWipeSpeeds[5]; // Q_24_8
extern const TileLoadEntryAnimFirst kCreditsEndingGemerlPlayTileLoads[5]; // 5 = Variant/Pattern count
extern const TileLoadEntryAnimFirst kCreditsEndingCreamPlayTileLoads[5]; // 5 = Variant/Pattern count
extern const u16 kCreditsStageWarps[5][3];
extern const TileLoadEntryAnimFirst kCreditsFlyerAnims[3];
extern const TileLoadEntryAnimFirst kCreditsFlyerBodyAnim;
extern const u8 kCreditsFlyerTargets[15][2];
extern const u8 kCreditsFlyerDelays[0xF];
extern const u8 kCreditsFlyerWaveSpeeds[0xF];
extern const TileLoadEntryAnimFirst kCreditsBannerAnims[4];
extern TileLoadEntryAnimFirst kCreditsTitleAnims[2];
extern TileLoadEntryAnimFirst kCreditsLanguageAnims[LANG_COUNT];
extern TileLoadEntryAnimFirst kCreditsCaptionAnim;
extern const u16 kCreditsEndTilemaps[20]; // TilemapAsset IDs
extern const TileLoadEntryAnimFirst kCreditsChaoAnim;
extern ColorBits kCreditsEndPalette[0x60];
extern const TileLoadEntryAnimFirst kCreditsRoleAnim;
extern ColorBits kCreditsObjPaletteA[1 * PAL_BANK_COLORS];
extern ColorBits kCreditsObjPaletteB[1 * PAL_BANK_COLORS];
extern const TileLoadEntryAnimFirst kCreditsLabelAnims[2];
extern const TileLoadEntryAnimFirst kCreditsRoleAnims[4];
extern u16 kCreditsHBlankAlphaRamp[16]; // BLDALPHA values
extern const CreditsNameEntry kCreditsStaffEntries[];
extern const u8 kCreditsSpriteIndexMap[4];
extern const u8 kCreditsLetterPositions[19][2];
extern const u8 kCreditsLetterSpriteOrder[30];
extern const TileLoadEntryAnimFirst kCreditsLetterAnim;

extern ColorBits kCreditsPaletteSetBFirst[16 * PAL_BANK_COLORS];
extern ColorBits kCreditsPaletteSetBSecond[16 * PAL_BANK_COLORS];
extern ColorBits kCreditsPaletteSetAFirst[16 * PAL_BANK_COLORS];
extern ColorBits kCreditsPaletteSetASecond[16 * PAL_BANK_COLORS];

void CreditsTitleCard_TaskDispatch(void);
void CreditsEndScreen_TaskFadeInLabel(void);
extern void Game_StartOpening(void);

u8 *CreditsRoster_Create(u8 *param0, u8 *vram)
{
    TaskNode *t;
    CreditsRosterState *strc248;
    u8 slot;

    if (*param0 == 0x10) {
        t = Tasks_Spawn(CreditsRoster_TaskInitTrueEnding, sizeof(CreditsRosterState), 0x100, 0, CreditsRoster_OnDestroy);
    } else {
        t = Tasks_Spawn(CreditsRoster_TaskEnableWindow, sizeof(CreditsRosterState), 0x100, 0, CreditsRoster_OnDestroy);
    }

    strc248 = TASK_PAYLOAD(t);
    strc248->sceneStepRef = param0;
    strc248->frameTimer = 0;
    strc248->windowInitDone = 0;
    strc248->qBlendLevel = 0;
    strc248->qSlotOffset.x = 0;
    strc248->qSlotOffset.y = 0;

    for (slot = 0; slot < ARRAY_COUNT(strc248->qSlotPos); slot++) {
        strc248->qSlotPos[slot].x = 0;
        strc248->qSlotPos[slot].y = 0;
    }

    strc248->qScroll.x = Q(DISPLAY_WIDTH);
    strc248->qScroll.y = Q(0);
    strc248->vramCursor = vram;

    CreditsRoster_InitSprites(strc248);
    CreditsRoster_InitBackground(strc248);

    gBgFillTiles[1] = 0x12;
    gBgFillRects[1][0] = 0;
    gBgFillRects[1][1] = 0;
    gBgFillRects[1][2] = 0xFF;
    gBgFillRects[1][3] = 0x40;

    return strc248->vramCursor;
}

void CreditsRoster_InitSprites(CreditsRosterState *strc248)
{
    SpriteInstance *unselected[CREDITS_BENCH_CHAR_COUNT];
    s32 leadOrder;
    s32 partnerOrder;
    s32 unusedValueA;
    s32 *unusedPtrA;
    PointS32 *unusedVecA;
    PointS32 *unusedVecB;
    s32 *unusedPtrB;
    s32 unusedValueB;
    s32 unusedValueC;
    u8 *unusedBytesA;
    u8 *unusedBytesB;
    u8 i;
    u8 unselectedChar;
    void **unusedVoidPtrs;
    SpriteInstance *unusedSprite;

    if (gPlayers->identityBits.character > PLAYABLE_COUNT) {
        leadOrder = kCreditsCharacterSlotOrder[CHARACTER_SONIC];
        partnerOrder = kCreditsCharacterSlotOrder[CHARACTER_TAILS];
    } else {
        leadOrder = kCreditsCharacterSlotOrder[gPlayers[PLAYER_SLOT_A].identityBits.character];
        partnerOrder = kCreditsCharacterSlotOrder[gPlayers[PLAYER_SLOT_B].identityBits.character];
    }
    unselected[0] = &strc248->sprGroupA0;
    unselected[1] = &strc248->sprGroupA1;
    unselected[2] = &strc248->sprGroupA2;

    unselectedChar = 0;
    for (i = 0; i < CREDITS_CHAR_TOTAL; i++) {
        if ((i != leadOrder) && (i != partnerOrder)) {
            SpriteInstance *s = unselected[unselectedChar];
            strc248->groupASlotChar[unselectedChar] = i;
            s->tiles = strc248->vramCursor;
            strc248->vramCursor += kCreditsCharTileCounts[i] << 5;
            s->animId = kCreditsRosterAnimSets[i]->animId;
            s->variant = kCreditsRosterAnimSets[i]->variant;
            s->lastVariantId = -1;
            if (*strc248->sceneStepRef == 0x10) {
                strc248->qSlotPos[unselectedChar].x = Q(kCreditsTrueEndingStartX[i]);
            } else {
                strc248->qSlotPos[unselectedChar].x = Q(kCreditsMarkX[i]) + Q(4);
            }
            s->x = I(strc248->qSlotPos[unselectedChar].x);
            s->y = 0;
            s->oamOrderBits = 0x240;
            s->scriptPos = 0;
            s->qFrameTimer = 0;
            s->playbackRate = 0x10;
            s->paletteSlot = i;
            if (i == CREDITS_CHAR_AMY) {
                s->paletteSlot = 5;
            }
            s->frameFlags = 0x400;
            unusedValueA = 0;
            SpriteAnim_Step(s);

            if (i == CREDITS_CHAR_CREAM) {
                // Draw CheeseFollower
                SpriteInstance *s = &strc248->sprCheeseA;
                strc248->cheeseSlot = unselectedChar;
                s->tiles = strc248->vramCursor;
                strc248->vramCursor += 0x120;
                s->animId = kCreditsRosterAnimSets[CREDITS_GFX_CHEESE]->animId;
                s->variant = kCreditsRosterAnimSets[CREDITS_GFX_CHEESE]->variant;
                s->lastVariantId = -1;
                s->x = I(strc248->qSlotPos[unselectedChar].x) - 18;
                s->y = 0;
                s->oamOrderBits = 0x280;
                s->scriptPos = 0;
                s->qFrameTimer = 0;
                s->playbackRate = 0x10;
                s->paletteSlot = 0;
                s->frameFlags = 0x400;
                SpriteAnim_Step(s);
            }
            unselectedChar += 1;
        }
    }

    unselected[0] = &strc248->sprGroupB0;
    unselected[1] = &strc248->sprGroupB1;
    unselected[2] = &strc248->sprGroupB2;

    unselectedChar = 0;
    for (i = 0; i < CREDITS_CHAR_TOTAL; i++) {
        if ((i != leadOrder) && (i != partnerOrder)) {
            SpriteInstance *s = unselected[unselectedChar];
            strc248->groupBSlotChar[unselectedChar] = i;
            s->tiles = (u8 *)strc248->vramCursor;
            strc248->vramCursor += kCreditsCharTileCounts[unselectedChar] << 5;
            s->oamOrderBits = 0x240;
            s->scriptPos = 0;
            s->qFrameTimer = 0;
            s->playbackRate = 0x10;
            s->paletteSlot = i;
            if (i == CREDITS_CHAR_AMY) {
                s->paletteSlot = 5U;
            }
            s->frameFlags = 0x400;
            if (i == CREDITS_CHAR_CREAM) {
                SpriteInstance *s = &strc248->sprCheeseB;
                s->tiles = strc248->vramCursor;
                strc248->vramCursor += 0x120;
                s->animId = kCreditsRosterAnimSets[CREDITS_GFX_CHEESE]->animId;
                s->variant = kCreditsRosterAnimSets[CREDITS_GFX_CHEESE]->variant;
                s->lastVariantId = -1;
                s->oamOrderBits = 0x280;
                s->scriptPos = 0;
                s->qFrameTimer = 0;
                s->playbackRate = 0x10;
                s->paletteSlot = 0;
                s->frameFlags = 0x400;
                SpriteAnim_Step(s);
            }
            unselectedChar += 1;
        }
    }
}

void CreditsRoster_SetAnimAll(CreditsRosterState *strc248, u8 param1, u8 param2)
{
    SpriteInstance *sp[CREDITS_BENCH_CHAR_COUNT];
    u8 leadOrder;
    u8 partnerOrder;
    SpriteInstance *sprOtherChar;
    TileLoadEntryAnimFirst **unusedAnimTable;
    u32 unusedWord;
    u8 charIndex;
    u8 slot;

    // TODO: BUG? Should be >= PLAYABLE_COUNT, not >.
    if (gPlayers->identityBits.character > PLAYABLE_COUNT) {
        leadOrder = kCreditsCharacterSlotOrder[CHARACTER_SONIC];
        partnerOrder = kCreditsCharacterSlotOrder[CHARACTER_TAILS];
    } else {
        leadOrder = kCreditsCharacterSlotOrder[gPlayers[PLAYER_SLOT_A].identityBits.character];
        partnerOrder = kCreditsCharacterSlotOrder[gPlayers[PLAYER_SLOT_B].identityBits.character];
    }
    if (param2 != 0) {
        sp[0] = &strc248->sprGroupB0;
        sp[1] = &strc248->sprGroupB1;
        sp[2] = &strc248->sprGroupB2;
    } else {
        sp[0] = &strc248->sprGroupA0;
        sp[1] = &strc248->sprGroupA1;
        sp[2] = &strc248->sprGroupA2;
    }
    slot = 0;
    for (charIndex = 0; charIndex < 5; charIndex++) {
        if ((charIndex != leadOrder) && (charIndex != partnerOrder)) {
            sprOtherChar = sp[slot];
            sprOtherChar->animId = kCreditsRosterAnimSets[charIndex][param1].animId;
            sprOtherChar->variant = kCreditsRosterAnimSets[charIndex][param1].variant;
            sprOtherChar->lastVariantId = -1;
            sprOtherChar->oamOrderBits = 0x240;
            sprOtherChar->scriptPos = 0;
            sprOtherChar->qFrameTimer = 0;
            sprOtherChar->playbackRate = 0x10;
            sprOtherChar->paletteSlot = 0;
            sprOtherChar->frameFlags = 0x1000;
            if ((u32)*strc248->sceneStepRef < 20) {
                if ((u32)(u8)(param1 - 3) > 1) {
                    if ((u32)(u8)(charIndex - 2) <= 1) {
                        sprOtherChar->frameFlags = 0x1000;
                        sprOtherChar->frameFlags |= 0x400;
                    } else {
                        sprOtherChar->frameFlags = 0x1000;
                    }
                }
            } else {
                sprOtherChar->frameFlags = 0x1000;
            }
            if (charIndex == 3) {
                SpriteInstance *s = &strc248->sprCheeseA;
                if (param2 != 0) {
                    s = &strc248->sprCheeseB;
                }
                s->animId = kCreditsRosterAnimSets[5][param1].animId;
                s->variant = kCreditsRosterAnimSets[5][param1].variant;
                s->lastVariantId = -1;
                s->oamOrderBits = 0x280;
                s->scriptPos = 0;
                s->qFrameTimer = 0;
                s->playbackRate = 0x10;
                s->paletteSlot = 0;
                s->frameFlags = 0;
                SpriteAnim_Step(s);
            }
            SpriteAnim_Step(sprOtherChar);
            slot += 1;
        }
    }
}

void CreditsRoster_SetAnimAllPalette(CreditsRosterState *strc248, u8 param1, u8 param2)
{
    SpriteInstance *sp[CREDITS_BENCH_CHAR_COUNT];
    s32 leadOrder;
    SpriteInstance *s;
    SpriteInstance *cheeseSprite;
    TileLoadEntryAnimFirst **unusedAnimTable;
    u32 unusedWord;
    u8 partnerOrder;
    u8 charIndex;
    u8 slot;

    if (gPlayers->identityBits.character > PLAYABLE_COUNT) {
        leadOrder = kCreditsCharacterSlotOrder[CHARACTER_SONIC];
        partnerOrder = kCreditsCharacterSlotOrder[CHARACTER_TAILS];
    } else {
        leadOrder = kCreditsCharacterSlotOrder[gPlayers[PLAYER_SLOT_A].identityBits.character];
        partnerOrder = kCreditsCharacterSlotOrder[gPlayers[PLAYER_SLOT_B].identityBits.character];
    }

    if (param2 != 0) {
        sp[0] = &strc248->sprGroupB0;
        sp[1] = &strc248->sprGroupB1;
        sp[2] = &strc248->sprGroupB2;
    } else {
        sp[0] = &strc248->sprGroupA0;
        sp[1] = &strc248->sprGroupA1;
        sp[2] = &strc248->sprGroupA2;
    }

    slot = 0;
    for (charIndex = 0; charIndex < 5; charIndex++) {
        if ((charIndex != leadOrder) && (charIndex != partnerOrder)) {
            s = sp[slot];
            s->animId = kCreditsRosterAnimSets[charIndex][param1].animId;
            s->variant = kCreditsRosterAnimSets[charIndex][param1].variant;
            s->lastVariantId = -1;
            s->oamOrderBits = 0x240;
            s->scriptPos = 0;
            s->qFrameTimer = 0;
            s->playbackRate = 0x10;
            s->paletteSlot = charIndex;
            if (charIndex == 4) {
                s->paletteSlot = 5;
            }
            {
                u32 matchingMask = 0x1000;
                s->frameFlags = matchingMask;
                if ((*strc248->sceneStepRef < 20) && (charIndex == 0 || charIndex == 1)) {
                    s->frameFlags = 0x400;
                    s->frameFlags |= 0x1000;
                } else {
                    // TODO(Jace): Maybe there is a way to match this without the variable, but I couldn't find one yet
                    s->frameFlags = matchingMask;
                }
            }

            if (charIndex == CREDITS_CHAR_CREAM) {
                if (param2 != 0) {
                    cheeseSprite = &strc248->sprCheeseB;
                } else {
                    cheeseSprite = &strc248->sprCheeseA;
                }
                cheeseSprite->animId = kCreditsRosterAnimSets[CREDITS_GFX_CHEESE][param1].animId;
                cheeseSprite->variant = kCreditsRosterAnimSets[CREDITS_GFX_CHEESE][param1].variant;
                cheeseSprite->lastVariantId = -1;
                cheeseSprite->oamOrderBits = 0x280;
                cheeseSprite->scriptPos = 0;
                cheeseSprite->qFrameTimer = 0;
                cheeseSprite->playbackRate = 0x10;
                cheeseSprite->paletteSlot = 0;
                cheeseSprite->frameFlags = 0;
                SpriteAnim_Step(cheeseSprite);
            }
            SpriteAnim_Step(s);
            slot += 1;
        }
    }
}

void CreditsRoster_SetAnimOne(CreditsRosterState *strc248, u8 param1, u8 param2, u8 param3)
{
    SpriteInstance *sp[CREDITS_BENCH_CHAR_COUNT];
    u8 slotIndex;
    u8 partnerOrder;
    u8 leadOrder;
    s8 foundSlot = -1;

    if (gPlayers->identityBits.character > 5) {
        leadOrder = kCreditsCharacterSlotOrder[CHARACTER_SONIC];
        partnerOrder = kCreditsCharacterSlotOrder[CHARACTER_TAILS];
    } else {
        leadOrder = kCreditsCharacterSlotOrder[gPlayers[PLAYER_SLOT_A].identityBits.character];
        partnerOrder = kCreditsCharacterSlotOrder[gPlayers[PLAYER_SLOT_B].identityBits.character];
    }
    if (param3 == partnerOrder) {
        return;
    }

    if (param2 != 0) {
        sp[0] = &strc248->sprGroupB0;
        sp[1] = &strc248->sprGroupB1;
        sp[2] = &strc248->sprGroupB2;
    } else {
        sp[0] = &strc248->sprGroupA0;
        sp[1] = &strc248->sprGroupA1;
        sp[2] = &strc248->sprGroupA2;
    }

    for (slotIndex = 0; slotIndex < 3; slotIndex++) {
        if (strc248->groupBSlotChar[slotIndex] == param3) {
            foundSlot = slotIndex;
        }
    }

    if (((s32)foundSlot >= 0) && (param3 != leadOrder) && (param3 != partnerOrder)) {
        SpriteInstance *s = sp[foundSlot];
        s->animId = kCreditsRosterAnimSets[param3][param1].animId;
        s->variant = kCreditsRosterAnimSets[param3][param1].variant;
        s->lastVariantId = -1;
        s->oamOrderBits = 0x240;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = param3;
        if (param3 == 4) {
            s->paletteSlot = 5;
        }
        {
            u32 matchingMask = 0x1000;
            s->frameFlags = matchingMask;
            if ((*strc248->sceneStepRef < 20) && (param3 == 0 || param3 == 1)) {
                s->frameFlags = 0x400;
                s->frameFlags |= 0x1000;
            } else {
                // TODO(Jace): Maybe there is a way to match this without the variable, but I couldn't find one yet
                s->frameFlags = matchingMask;
            }
        }
        if (param3 == 3) {
            SpriteInstance *sprCheese = &strc248->sprCheeseA;
            if (param2 != 0) {
                sprCheese = &strc248->sprCheeseB;
            }
            sprCheese->animId = kCreditsRosterAnimSets[CREDITS_GFX_CHEESE][param1].animId;
            sprCheese->variant = kCreditsRosterAnimSets[CREDITS_GFX_CHEESE][param1].variant;
            sprCheese->lastVariantId = -1;
            sprCheese->oamOrderBits = 0x280;
            sprCheese->scriptPos = 0;
            sprCheese->qFrameTimer = 0;
            sprCheese->playbackRate = 0x10;
            sprCheese->paletteSlot = 0;
            sprCheese->frameFlags = 0;
            SpriteAnim_Step(sprCheese);
        }
        SpriteAnim_Step(s);
    }
}

void CreditsRoster_InitBackground(CreditsRosterState *strc248)
{
    gBgControlRegs[1] = 0x4501;
    gBgScrollShadow[1][0] = (s16)((s32)strc248->qScroll.x >> 8);
    gBgScrollShadow[1][1] = ((s32)strc248->qScroll.y >> 8) + 0x50;

    {
        BgLayerState *bg = &strc248->bg;
        bg->tileGfx.dstAddr = BG_CHAR_ADDR(0);
        bg->tileGfx.animId = 0;
        bg->vramMap = BG_SCREEN_ADDR(5);
        bg->reserved18 = 0;
        bg->reserved1A = 0;
        bg->mapAssetId = 0x131;
        bg->srcTileX = 0;
        bg->srcTileY = 0;
        bg->destTileX = 0;
        bg->destTileY = 0;
        bg->viewTilesX = 0x20;
        bg->viewTilesY = 0x20;
        bg->paletteOffset = 0;
        bg->flags = 1;
        BgLayer_RenderTilemap(bg);
    }
}

void CreditsRoster_TaskEnableWindow(void)
{
    gDisplayControl |= DISPCNT_WIN0_ON;
    gWindowRegs[WINREG_WIN0H] = WIN_RANGE(0, DISPLAY_WIDTH);
    gWindowRegs[WINREG_WIN0V] = WIN_RANGE(0, DISPLAY_HEIGHT);
    gWindowRegs[4] = 0x3F;
    gWindowRegs[5] = 0x1F;
    gBlendRegs.ctrlBits = 0x3FFF;
    gBlendRegs.fadeAmount = 0;
    gDisplayControl |= DISPCNT_BG1_ON;
    gRunningTask->entryFn = CreditsRoster_TaskScrollIn;
}

void CreditsRoster_TaskScrollIn(void)
{
    CreditsRosterState *strc248 = TASK_PAYLOAD(gRunningTask);

    BgLayer_StreamAnimFrames(&strc248->bg);
    CreditsRoster_DrawGroupA(strc248);

    if (strc248->qScroll.x > 0x400) {
        if (*strc248->sceneStepRef == 6) {
            strc248->qScroll.x -= Q(2);
        } else if (*strc248->sceneStepRef == 7) {
            strc248->qScroll.x -= Q(1);
        } else if (*strc248->sceneStepRef <= 5) {
            strc248->qScroll.x -= Q(2.0625);
        }

        if (strc248->qScroll.x < 0x400) {
            strc248->qScroll.x = 0x400;
        }
    }

    gBgScrollShadow[1][0] = I(strc248->qScroll.x);
    gBgScrollShadow[1][1] = I(strc248->qScroll.y) + 80;

    if (*strc248->sceneStepRef == 9) {
        CreditsRoster_SetAnimAll(strc248, 1, 1);
        gRunningTask->entryFn = CreditsRoster_TaskStartPose;
    }
}

void CreditsRoster_TaskFadeDark(void)
{
    CreditsRosterState *strc248 = TASK_PAYLOAD(gRunningTask);

    BgLayer_StreamAnimFrames(&strc248->bg);

    if (strc248->windowInitDone == 0) {
        gDisplayControl |= DISPCNT_WIN0_ON;
        gWindowRegs[WINREG_WIN0H] = WIN_RANGE(138, 95);
        gWindowRegs[WINREG_WIN0V] = WIN_RANGE(0, 159);
        gWindowRegs[WINREG_WIN1H] = WIN_RANGE(95, 139);
        gWindowRegs[WINREG_WIN1V] = 0xD1A0;
        gWindowRegs[WINREG_WININ] = 0x1E3F;
        gWindowRegs[WINREG_WINOUT] |= 0x1F;
        gBlendRegs.ctrlBits = 0x3FBF;
        gBlendRegs.fadeAmount = 0;
        strc248->qBlendLevel = 0;
        strc248->windowInitDone = 1;
        m4aSongNumStart(SFX_CREDITS_SCENE_C);
    }
    if (gBlendRegs.fadeAmount < 0x10) {
        gBlendRegs.fadeAmount = (strc248->qBlendLevel >> 8);
        strc248->qBlendLevel += 0x100;
    } else {
        gBlendRegs.fadeAmount = 0x10;
        strc248->blendIndex = 0;
        gRunningTask->entryFn = CreditsRoster_TaskBlendIn;
    }
}

void CreditsRoster_TaskBlendIn(void)
{
    CreditsRosterState *strc248 = TASK_PAYLOAD(gRunningTask);
    u32 unusedWord;

    BgLayer_StreamAnimFrames(&strc248->bg);
    if (strc248->windowInitDone != 0) {
        gDisplayControl |= DISPCNT_WIN1_ON;
        gWindowRegs[WINREG_WIN0H] = WIN_RANGE(138, 95);
        gWindowRegs[WINREG_WIN0V] = WIN_RANGE(0, DISPLAY_HEIGHT - 1);
        gWindowRegs[WINREG_WIN1H] = WIN_RANGE(95, 139);
        gWindowRegs[WINREG_WIN1V] = WIN_RANGE(0xD1, DISPLAY_HEIGHT);
        gWindowRegs[WINREG_WININ] = 0x3E00;
        gWindowRegs[WINREG_WINOUT] |= 0x1F;
        gBlendRegs.ctrlBits = 0x2042;
        gBlendRegs.fadeAmount = 0;
        strc248->qBlendLevel = 0;
        strc248->windowInitDone = 0;
    }

    if (I(strc248->qBlendLevel) < ARRAY_COUNT(kCreditsBlendAlphaRamp)) {
        strc248->blendIndex = I(strc248->qBlendLevel);
        gBlendRegs.alphaWeights = kCreditsBlendAlphaRamp[strc248->blendIndex];
        strc248->qBlendLevel += Q(2);
        return;
    } else {
        strc248->qBlendLevel = Q(0x10);
        gRunningTask->entryFn = CreditsRoster_TaskSwapPalette;
    }
}

void CreditsRoster_TaskSwapPalette(void)
{
    CreditsRosterState *strc248 = TASK_PAYLOAD(gRunningTask);
    u8 *unusedPtr;
    void (*unusedCallback)(CreditsRosterState *);

    if (0x10000 & gCoreFlags) {
        PaletteFilter_UploadBgThroughMap(kCreditsRosterPalette, 0, 0x100);
    } else {
        DmaCopy16(3, kCreditsRosterPalette, gBgPaletteShadow, sizeof(kCreditsRosterPalette));
        gCoreFlags |= SYS_FLAG_BG_PAL_DIRTY;
    }

    if (*strc248->sceneStepRef == 16) {
        strc248->windowInitDone = 1;
        strc248->qSlotPos[0].y += Q(1);
        strc248->qSlotPos[1].y += Q(1);
        strc248->qSlotPos[2].y += Q(1);
        gRunningTask->entryFn = CreditsRoster_TaskFadeFromDark;
    } else {
        *strc248->sceneStepRef = 13;
        gRunningTask->entryFn = CreditsRoster_TaskBlendOut;
    }
}

void CreditsRoster_TaskBlendOut(void)
{
    CreditsRosterState *strc248 = TASK_PAYLOAD(gRunningTask);
    u32 blendFrame;
    s16 blendFrameS16;

    BgLayer_StreamAnimFrames(&strc248->bg);

    if (strc248->windowInitDone == 0) {
        gDisplayControl |= DISPCNT_WIN1_ON;
        gWindowRegs[WINREG_WIN0H] = WIN_RANGE(138, 95);
        gWindowRegs[WINREG_WIN0V] = WIN_RANGE(0, DISPLAY_HEIGHT - 1);
        gWindowRegs[WINREG_WIN1H] = WIN_RANGE(95, 139);
        gWindowRegs[WINREG_WIN1V] = WIN_RANGE(209, DISPLAY_HEIGHT);
        gWindowRegs[WINREG_WININ] = 0x3E00;
        gWindowRegs[WINREG_WINOUT] |= 0x1F;
        gBlendRegs.ctrlBits = BLDCNT_TGT1_BG1 | BLDCNT_TGT2_BD | BLDCNT_EFFECT_BLEND;
        gBlendRegs.fadeAmount = 0;
        strc248->windowInitDone = 1U;
    }
    blendFrame = I(strc248->qBlendLevel);
    blendFrameS16 = blendFrame;
    if (blendFrameS16 != 0) {
        strc248->blendIndex = (u8)blendFrame;
        gBlendRegs.alphaWeights = kCreditsBlendAlphaRamp[strc248->blendIndex];
        strc248->qBlendLevel -= Q(2);
        return;
    }
    strc248->qBlendLevel = (u16)blendFrameS16;
    gRunningTask->entryFn = CreditsRoster_TaskFadeFromDark;
}

void CreditsRoster_TaskFadeFromDark(void)
{
    CreditsRosterState *strc248 = TASK_PAYLOAD(gRunningTask);
    s32 unusedValue;
    void (*unusedCallback)(CreditsRosterState *);

    BgLayer_StreamAnimFrames(&strc248->bg);
    if (*strc248->sceneStepRef == 16) {
        CreditsRoster_DrawGroupA(strc248);
    }
    if (strc248->windowInitDone != 0) {
        gDisplayControl |= DISPCNT_WIN0_ON;
        if (*strc248->sceneStepRef == 16) {
            gWindowRegs[WINREG_WIN0H] = WIN_RANGE(0, DISPLAY_WIDTH);
            gWindowRegs[WINREG_WIN0V] = WIN_RANGE(0, DISPLAY_HEIGHT);
            gWindowRegs[1] = 0;
            gWindowRegs[3] = 0;
        } else {
            gWindowRegs[0] = 0x8A5F;
            gWindowRegs[2] = 0x9F;
            gWindowRegs[1] = 0x5F8B;
            gWindowRegs[3] = 0xD1A0;
        }
        gWindowRegs[4] = 0x1E3F;
        gWindowRegs[5] |= 0x1F;
        gBlendRegs.ctrlBits = 0x3FBF;
        gBlendRegs.fadeAmount = 0x10;
        strc248->qBlendLevel = 0x1000;
        strc248->windowInitDone = 0;
    }

    if (gBlendRegs.fadeAmount != 0) {
        if (*strc248->sceneStepRef == 0x10) {
            strc248->qBlendLevel -= Q(1);
        } else {
            strc248->qBlendLevel -= Q(2);
        }
        gBlendRegs.fadeAmount = (u16)((u16)strc248->qBlendLevel >> 8);
        return;
    }
    strc248->frameTimer = gBlendRegs.fadeAmount;
    if (*strc248->sceneStepRef == 16) {
        gRunningTask->entryFn = CreditsRoster_TaskChooseExitPose;
    } else {
        CreditsRoster_SetAnimAll(strc248, 3, 0);
        *strc248->sceneStepRef = 14;
        gRunningTask->entryFn = CreditsRoster_TaskScrollDown;
    }
}

void CreditsRoster_TaskRunOff(void)
{
    SpriteInstance *sp[CREDITS_BENCH_CHAR_COUNT];
    CreditsRosterState *strc248 = TASK_PAYLOAD(gRunningTask);
    u8 i;
    u8 doneCount = 0;
    s8 tailsSlot = -1;
    s8 amySlot = -1;
    s8 creamSlot = -1;

    for (i = 0; i < ARRAY_COUNT(strc248->groupBSlotChar); i++) {
        if (strc248->groupBSlotChar[i] == 1) {
            tailsSlot = i;
        }
        if (strc248->groupBSlotChar[i] == 4) {
            amySlot = i;
        }
        if (strc248->groupBSlotChar[i] == 3) {
            creamSlot = i;
        }
    }

    CreditsRoster_DrawGroupB(strc248);
    BgLayer_StreamAnimFrames(&strc248->bg);

    if (strc248->frameTimer < 90) {
        strc248->frameTimer += 1;
    }

    sp[0] = &strc248->sprGroupB0;
    sp[1] = &strc248->sprGroupB1;
    sp[2] = &strc248->sprGroupB2;

    if (strc248->frameTimer == 9) {
        if (tailsSlot >= 0) {
            strc248->runPhase[(u8)tailsSlot] = 0;
            strc248->runPhaseTimer[(u8)tailsSlot] = 0;
            CreditsRoster_SetAnimOne(strc248, 5, 1, 1);
        }
    } else if (strc248->frameTimer == 0x3B) {
        if (amySlot >= 0) {
            strc248->runPhase[(u8)amySlot] = 0;
            strc248->runPhaseTimer[(u8)amySlot] = 0;
            CreditsRoster_SetAnimOne(strc248, 5, 1, 4);
        }
    } else if (strc248->frameTimer == 89) {
        if (creamSlot >= 0) {
            strc248->runPhase[(u8)creamSlot] = 0;
            strc248->runPhaseTimer[(u8)creamSlot] = 0;
            CreditsRoster_SetAnimOne(strc248, 5, 1, 3);
        }
    }

    if (strc248->frameTimer >= 10) {
        if ((tailsSlot < 0) || (CreditsRoster_StepRunOff(strc248, tailsSlot) == 1)) {
            doneCount += 1;
        }

#ifdef APPLY_ORIGINAL_BUGFIXES
        if (tailsSlot >= 0 && tailsSlot < sizeof(strc248->runPhase) && tailsSlot < sizeof(strc248->runPhaseTimer))
#endif
        {
            if ((strc248->runPhase[(u8)tailsSlot] == 3) && (strc248->runPhaseTimer[(u8)tailsSlot] == 0)) {
                CreditsRoster_SetAnimOne(strc248, 6, 1, 1);
            }
            if ((strc248->runPhase[(u8)tailsSlot] == 6) && (strc248->runPhaseTimer[(u8)tailsSlot] == 0)) {
                CreditsRoster_SetAnimOne(strc248, 7, 1, 1);
            }
        }
    }
    if (strc248->frameTimer >= 60) {
        if ((amySlot < 0) || (CreditsRoster_StepRunOff(strc248, amySlot) == 1)) {
            doneCount += 1;
        }

#ifdef APPLY_ORIGINAL_BUGFIXES
        if (amySlot >= 0 && amySlot < sizeof(strc248->runPhase) && amySlot < sizeof(strc248->runPhaseTimer))
#endif
        {
            if ((strc248->runPhase[(u8)amySlot] == 3) && (strc248->runPhaseTimer[(u8)amySlot] == 0)) {
                CreditsRoster_SetAnimOne(strc248, 6, 1, 4);
            }
            if ((strc248->runPhase[(u8)amySlot] == 6) && (strc248->runPhaseTimer[(u8)amySlot] == 0)) {
                CreditsRoster_SetAnimOne(strc248, 7, 1, 4);
            }
        }
    }

    if (strc248->frameTimer >= 90) {
        if ((creamSlot < 0) || (CreditsRoster_StepRunOff(strc248, creamSlot) == 1)) {
            doneCount += 1;
        }

#ifdef APPLY_ORIGINAL_BUGFIXES
        if (creamSlot >= 0 && creamSlot < sizeof(strc248->runPhase) && creamSlot < sizeof(strc248->runPhaseTimer))
#endif
        {
            if ((strc248->runPhase[(u8)creamSlot] == 3) && (strc248->runPhaseTimer[(u8)creamSlot] == 0)) {
                CreditsRoster_SetAnimOne(strc248, 6, 1, 3);
            }
            if ((strc248->runPhase[(u8)creamSlot] == 6) && (strc248->runPhaseTimer[(u8)creamSlot] == 0)) {
                CreditsRoster_SetAnimOne(strc248, 7, 1, 3);
            }
        }
    }

    if (doneCount == 3) {
        *strc248->sceneStepRef = 22;
    }

    if (gBlendRegs.fadeAmount == 0x10) {
        Tasks_Kill(gRunningTask);
    }
}

bool32 CreditsRoster_StepRunOff(CreditsRosterState *strc248, u8 param1)
{
    if (++strc248->runPhaseTimer[param1] > kCreditsRunOffPhaseFrames[strc248->runPhase[param1]]) {
        strc248->runPhaseTimer[param1] = 0;
        strc248->runPhase[param1] += 1;
        if (strc248->runPhase[param1] > 6) {
            strc248->runPhase[param1] = 6;
        }
    }

    if (strc248->qSlotPos[param1].x > -Q(40)) {
        strc248->qSlotPos[param1].x -= Q(kCreditsRunOffSpeeds[strc248->runPhase[param1]]);
        return FALSE;
    } else {
        return TRUE;
    }
}

bool32 CreditsRoster_ScrollDown(CreditsRosterState *strc248)
{
    bool32 result;
    u8 i;

    result = 0;
    if (strc248->qScroll.y <= 0) {
        strc248->qScroll.y += Q(0.25);
        if (strc248->qScroll.y >= 0) {
            strc248->qScroll.y = 0;
            result = 1;
        }
    } else {
        strc248->qScroll.y = 0;
        result = 1;
    }

    gBgScrollShadow[1][0] = I(strc248->qScroll.x);
    gBgScrollShadow[1][1] = I(strc248->qScroll.y) + 80;

    strc248->qSlotOffset.y -= 0x40;
    if (strc248->qSlotOffset.y <= 0) {
        strc248->qSlotOffset.y = 0;
    }

    for (i = 0; i < ARRAY_COUNT(strc248->qSlotPos); i++) {
        strc248->qSlotPos[i].y = -strc248->qScroll.y + strc248->qSlotOffset.y;
    }

    return result;
}

bool32 CreditsRoster_ScrollUp(CreditsRosterState *strc248)
{
    bool32 result;
    u8 i;

    result = 0;
    if (strc248->qScroll.y >= -Q(52)) {
        strc248->qScroll.y -= Q(0.25);
        if (strc248->qScroll.y <= -Q(52)) {
            strc248->qScroll.y = -Q(52);
            result = 1;
        }
    } else {
        strc248->qScroll.y = -Q(52);
        result = 1;
    }

    gBgScrollShadow[1][0] = I(strc248->qScroll.x);
    gBgScrollShadow[1][1] = I(strc248->qScroll.y) + 80;

    strc248->qSlotOffset.y += Q(0.125);

    for (i = 0; i < ARRAY_COUNT(strc248->qSlotPos); i++) {
        strc248->qSlotPos[i].y = -strc248->qScroll.y + strc248->qSlotOffset.y;
    }

    return result;
}

bool32 CreditsRoster_DrawGroupA(CreditsRosterState *strc248)
{
    SpriteInstance *sp[CREDITS_BENCH_CHAR_COUNT];
    bool32 animRunningOrChanged;
    AnimStepResult acmdRes;
    u8 partnerOrder;
    u8 leadOrder;
    u8 i;
    SpriteInstance *s;

    if (gPlayers->identityBits.character > 5) {
        leadOrder = kCreditsCharacterSlotOrder[CHARACTER_SONIC];
        partnerOrder = kCreditsCharacterSlotOrder[CHARACTER_TAILS];
    } else {
        leadOrder = kCreditsCharacterSlotOrder[gPlayers[PLAYER_SLOT_A].identityBits.character];
        partnerOrder = kCreditsCharacterSlotOrder[gPlayers[PLAYER_SLOT_B].identityBits.character];
    }

    sp[0] = &strc248->sprGroupA0;
    sp[1] = &strc248->sprGroupA1;
    sp[2] = &strc248->sprGroupA2;

    if ((leadOrder != CREDITS_CHAR_CREAM) && (partnerOrder != CREDITS_CHAR_CREAM)) {
        s = &strc248->sprCheeseA;
        s->x = I(strc248->qSlotPos[strc248->cheeseSlot].x) - I(strc248->qScroll.x);
        s->y = I(strc248->qSlotPos[strc248->cheeseSlot].y) + 120;

        if (((s->animId == kCreditsRosterAnimsCheese[0].animId) && (s->variant == kCreditsRosterAnimsCheese[0].variant))
            || ((s->animId == kCreditsRosterAnimsCheese[5].animId) && (s->variant == kCreditsRosterAnimsCheese[5].variant))) {
            s->x += 18;
            s->y -= 15;
        }
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }

    for (i = 0; i < ARRAY_COUNT(sp); i++) {
        s = sp[i];
        if ((*strc248->sceneStepRef < 9)
            && (((s->animId == kCreditsRosterAnimsTails[0].animId) && (s->variant == kCreditsRosterAnimsTails[0].variant))
                || ((s->animId == kCreditsRosterAnimsAmy[0].animId) && (s->variant == kCreditsRosterAnimsAmy[0].variant))
                || ((s->animId == kCreditsRosterAnimsSonic[0].animId) && (s->variant == kCreditsRosterAnimsSonic[0].variant)))
            && (*strc248->sceneStepRef > 5)) {
            s->frameFlags &= ~0x400;
        }
        s->x = I(strc248->qSlotPos[i].x) - I(strc248->qScroll.x);
        s->y = I(strc248->qSlotPos[i].y) + 120;

        if (*strc248->sceneStepRef > 12) {
            s->oamOrderBits = SPRITE_OAM_ORDER_BITS(1);
        }

        acmdRes = SpriteAnim_Step(s);
        animRunningOrChanged = (((u32)-acmdRes | acmdRes) >> 31); // TODO: Match using Ternary Operator instead!
        SpriteDraw_Emit(s);
    }

    return animRunningOrChanged;
}

bool32 CreditsRoster_DrawGroupB(CreditsRosterState *strc248)
{
    SpriteInstance *sp[CREDITS_BENCH_CHAR_COUNT];
    SpriteInstance *s;
    PointS32 *unusedVec;
    s32 *unusedPtr;
    AnimStepResult acmdRes;
    u32 animRunning;
    u8 partnerOrder;
    u8 leadOrder;
    u8 i;

    if (gPlayers->identityBits.character > 5) {
        leadOrder = kCreditsCharacterSlotOrder[CHARACTER_SONIC];
        partnerOrder = kCreditsCharacterSlotOrder[CHARACTER_TAILS];
    } else {
        leadOrder = kCreditsCharacterSlotOrder[gPlayers[PLAYER_SLOT_A].identityBits.character];
        partnerOrder = kCreditsCharacterSlotOrder[gPlayers[PLAYER_SLOT_B].identityBits.character];
    }

    sp[0] = &strc248->sprGroupB0;
    sp[1] = &strc248->sprGroupB1;
    sp[2] = &strc248->sprGroupB2;

    if ((leadOrder != 3) && (partnerOrder != 3)) {
        s = &strc248->sprCheeseB;
        s->x = I(strc248->qSlotPos[strc248->cheeseSlot].x) - I(strc248->qScroll.x);
        s->y = I(strc248->qSlotPos[strc248->cheeseSlot].y) + 120;

        if (((s->animId == kCreditsRosterAnimsCheese[0].animId) && (s->variant == kCreditsRosterAnimsCheese[0].variant))
            || ((s->animId == kCreditsRosterAnimsCheese[5].animId) && (s->variant == kCreditsRosterAnimsCheese[5].variant))) {
            s->x += 18;
            s->y -= 15;
        }
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }

    for (i = 0; i < 3; i++) {
        s = sp[i];
        s->x = I(strc248->qSlotPos[i].x) - ((s32)strc248->qScroll.x >> 8);
        s->y = I(strc248->qSlotPos[i].y) + 120;
        if (*strc248->sceneStepRef > 0xC) {
            s->oamOrderBits = SPRITE_OAM_ORDER_BITS(1);
        }
        acmdRes = SpriteAnim_Step(s);
        animRunning = (u32)((-acmdRes) | acmdRes) >> 31; // TODO: Match using Ternary Operator instead!
        SpriteDraw_Emit(s);
    }

    return animRunning;
}

void CreditsPreCutscene_Create(u8 param0)
{
    TaskNode *t;
    u32 charPlayer;
    u32 charPartner;
    CreditsPreCutsceneState *strc150;

    if (gPlayers[PLAYER_SLOT_A].identityBits.character > 5) {
        charPlayer = CHARACTER_SONIC;
        charPartner = CHARACTER_TAILS;
    } else {
        charPlayer = gPlayers[PLAYER_SLOT_A].identityBits.character;
        charPartner = gPlayers[PLAYER_SLOT_B].identityBits.character;
    }

    gDisplayControl = DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP | DISPCNT_MODE_0;
    if (param0 != 0) {
        param0 = 0x10;
        t = Tasks_Spawn(CreditsPreCutscene_TaskInitTrueEnding, sizeof(CreditsPreCutsceneState), 0x100, 0, CreditsPreCutscene_OnDestroy);
        gPlayers[charPlayer].identityBits.character = CHARACTER_SONIC;
        gPlayers[charPartner].identityBits.character = CHARACTER_TAILS;
    } else {
        t = Tasks_Spawn(CreditsPreCutscene_TaskInitNormal, sizeof(CreditsPreCutsceneState), 0x100, 0, CreditsPreCutscene_OnDestroy);
        m4aMPlayAllStop();
        m4aSongNumStart(BGM_PRE_CREDITS);
    }
    strc150 = TASK_PAYLOAD(t);
    strc150->sceneStepRef = param0;
    strc150->noticeDone = 0;
    strc150->frameTimer = 0;
    strc150->subPhase = 0;
    strc150->qLeadX = 0x6400;
    strc150->qLeadY = 0x7800;
    strc150->qPartnerX = 0x8400;
    strc150->qPartnerY = 0x7800;
    strc150->reserved2C = 0;
    strc150->qRiseOffset = 0;
    strc150->timelineIndex = 0;
    strc150->notificationText = EwramHeap_Acquire(sizeof(NotifTextState));

    DmaFill32(3, 0, BG_CHAR_ADDR_FROM_BGCNT(2), 0x40);
    gBgFillTiles[2] = 0;
    gBgFillRects[2][0] = 0;
    gBgFillRects[2][1] = 0;
    gBgFillRects[2][2] = 0xFF;
    gBgFillRects[2][3] = 0x40;

    DmaFill32(3, 0, BG_CHAR_ADDR_FROM_BGCNT(1), 0x40);
    gBgFillTiles[1] = 0x12;
    gBgFillRects[1][0] = 0;
    gBgFillRects[1][1] = 0;
    gBgFillRects[1][2] = -1;
    gBgFillRects[1][3] = 0x40;
    gBgFillTiles[0] = 0;
    gBgFillRects[0][0] = 0;
    gBgFillRects[0][1] = 0;
    gBgFillRects[0][2] = -1;
    gBgFillRects[0][3] = 0x40;
    strc150->vramCursor = OBJ_VRAM0;
}

void CreditsPreCutscene_InitPlayerSprites(CreditsPreCutsceneState *strc150)
{
    s32 leadTileBytes;
    s32 unusedA;
    s32 unusedB;
    s32 unusedC;
    u16 cheeseIndex;
    u32 unusedWord;
    u8 *unusedBytes;
    u8 partnerOrder;
    u8 leadOrder;
    void **unusedPtrA;
    void **unusedPtrB;

    if (gPlayers->identityBits.character > 5) {
        leadOrder = kCreditsCharacterSlotOrder[CHARACTER_SONIC];
        partnerOrder = kCreditsCharacterSlotOrder[CHARACTER_TAILS];
    } else {
        leadOrder = kCreditsCharacterSlotOrder[gPlayers[PLAYER_SLOT_A].identityBits.character];
        partnerOrder = kCreditsCharacterSlotOrder[gPlayers[PLAYER_SLOT_B].identityBits.character];
    }

    {
        SpriteInstance *s = &strc150->sprLeadA;
        s->tiles = strc150->vramCursor;
        leadTileBytes = kCreditsPlayerTileCounts[leadOrder] * TILE_SIZE_4BPP;
        strc150->vramCursor += leadTileBytes;
        s->animId = kCreditsPlayerAnimSets[leadOrder]->animId;
        s->variant = kCreditsPlayerAnimSets[leadOrder]->variant;
        s->lastVariantId = -1;
        s->x = (s16)((s32)strc150->qLeadX >> 8);
        s->y = (s16)((s32)strc150->qLeadY >> 8);
        s->oamOrderBits = 0x40;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = leadOrder;
        if (leadOrder == CHARACTER_AMY) {
            s->paletteSlot = 5;
        }
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    {
        SpriteInstance *s = &strc150->sprPartnerA;
        s->tiles = strc150->vramCursor;
        strc150->vramCursor += kCreditsPlayerTileCounts[partnerOrder] << 5;
        s->animId = kCreditsPlayerAnimSets[partnerOrder]->animId;
        s->variant = kCreditsPlayerAnimSets[partnerOrder]->variant;
        s->lastVariantId = -1;
        s->x = (s16)((s32)strc150->qPartnerX >> 8);
        s->y = (s16)((s32)strc150->qPartnerY >> 8);
        s->oamOrderBits = 0x80;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = partnerOrder;
        if (partnerOrder == 4) {
            s->paletteSlot = 5;
        }
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }
    strc150->sprLeadB.tiles = strc150->vramCursor;
    strc150->vramCursor += leadTileBytes;
    strc150->sprPartnerB.tiles = strc150->vramCursor;
    strc150->vramCursor += kCreditsPlayerTileCounts[partnerOrder] << 5;

    if ((leadOrder == 3) || (partnerOrder == 3)) {
        for (cheeseIndex = 0; cheeseIndex < 2; cheeseIndex++) {
            SpriteInstance *cheeseSprite = &strc150->sprCheeseA;
            if (cheeseIndex != 0) {
                cheeseSprite = &strc150->sprCheeseB;
            }
            cheeseSprite->tiles = strc150->vramCursor;
            strc150->vramCursor += 0x120;
            cheeseSprite->animId = kCreditsPlayerAnimSets[5]->animId;
            cheeseSprite->variant = kCreditsPlayerAnimSets[5]->variant;
            cheeseSprite->lastVariantId = -1;
            cheeseSprite->oamOrderBits = 0x280;
            cheeseSprite->scriptPos = 0;
            cheeseSprite->qFrameTimer = 0;
            cheeseSprite->playbackRate = 0x10;
            cheeseSprite->paletteSlot = 0;
            cheeseSprite->frameFlags = 0;
            SpriteAnim_Step(cheeseSprite);
        }
    }
}

void CreditsPreCutscene_SetPlayerAnims(CreditsPreCutsceneState *strc150, u8 param1, u8 param2)
{
    SpriteInstance *sp[0];
    u8 leadOrder;
    u8 partnerOrder;

    if (gPlayers->identityBits.character > 5) {
        leadOrder = kCreditsCharacterSlotOrder[CHARACTER_SONIC];
        partnerOrder = kCreditsCharacterSlotOrder[CHARACTER_TAILS];
    } else {
        leadOrder = kCreditsCharacterSlotOrder[gPlayers[PLAYER_SLOT_A].identityBits.character];
        partnerOrder = kCreditsCharacterSlotOrder[gPlayers[PLAYER_SLOT_B].identityBits.character];
    }

    {
        SpriteInstance *s = &strc150->sprLeadA;
        if (param2 != 0) {
            s = &strc150->sprLeadB;
        }
        s->animId = kCreditsPlayerAnimSets[leadOrder][param1].animId;
        s->variant = kCreditsPlayerAnimSets[leadOrder][param1].variant;
        s->lastVariantId = -1;
        s->oamOrderBits = 0x40;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        if ((u32)strc150->sceneStepRef <= 8) {
            s->paletteSlot = leadOrder;
        } else {
            s->paletteSlot = 0;
        }

        s->frameFlags = 0;
        if (param1 <= 5) {
            if ((leadOrder == 2 || leadOrder == 3) && ((u32)strc150->sceneStepRef > 7)) {
                s->frameFlags = 0x400;
            } else {
                s->frameFlags &= ~0x400;
            }
        } else {
            s->frameFlags = 0;
        }
        SpriteAnim_Step(s);
    }
    {
        SpriteInstance *s;

        if (param2 != 0) {
            s = &strc150->sprPartnerB;
        } else {
            s = &strc150->sprPartnerA;
        }
        s->animId = kCreditsPlayerAnimSets[partnerOrder][param1].animId;
        s->variant = kCreditsPlayerAnimSets[partnerOrder][param1].variant;
        s->lastVariantId = -1;
        s->oamOrderBits = 0x80;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        if ((u32)strc150->sceneStepRef <= 8) {
            s->paletteSlot = partnerOrder;
        } else {
            s->paletteSlot = 0;
        }
        s->frameFlags = 0;
        if ((u32)param1 <= 5) {
            if ((partnerOrder == 2 || partnerOrder == 3) && (strc150->sceneStepRef > 7)) {
                s->frameFlags = 0x400;
            } else {
                s->frameFlags &= ~0x400;
            }
        } else if ((partnerOrder == 3) && (param1 == 7)) {
            s->frameFlags = 0x400;
        } else {
            s->frameFlags &= ~0x400;
        }
        SpriteAnim_Step(s);
    }

    if ((leadOrder == 3) || (partnerOrder == 3)) {
        SpriteInstance *s = &strc150->sprCheeseA;

        if (param2 != 0) {
            s = &strc150->sprCheeseB;
        }
        s->animId = kCreditsPlayerAnimSets[5][param1].animId;
        s->variant = kCreditsPlayerAnimSets[5][param1].variant;
        s->lastVariantId = -1;
        s->oamOrderBits = 0x280;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;

        s->frameFlags = 0;
        if (param1 < 4) {
            if (strc150->sceneStepRef > 7) {
                s->frameFlags = 0x400;
            } else {
                s->frameFlags = 0;
            }
        } else {
            s->frameFlags = 0;
        }
        SpriteAnim_Step(s);
    }
}

void CreditsPreCutscene_LoadKnucklesAnim(CreditsPreCutsceneState *strc150, u8 param1, u8 param2)
{
    SpriteInstance *sprite = &strc150->sprLeadA;
    s32 unusedValue;

    if (param2) {
        sprite = &strc150->sprLeadB;
    }
    sprite->tiles = strc150->vramCursor;
    strc150->vramCursor += (kCreditsPlayerTileCounts[2] << 5);
    sprite->animId = kCreditsPlayerAnimSets[2][param1].animId;
    sprite->variant = kCreditsPlayerAnimSets[2][param1].variant;
    sprite->lastVariantId = -1;
    sprite->oamOrderBits = 0;
    sprite->scriptPos = 0;
    sprite->qFrameTimer = 0;
    sprite->playbackRate = 0x10;
    sprite->paletteSlot = 2;
    sprite->frameFlags = 0;
    SpriteAnim_Step(sprite);
}

void CreditsPreCutscene_SetPlayerAnimsTrueEnding(CreditsPreCutsceneState *strc150, u8 param1, u8 param2)
{
    SpriteInstance *partnerSprite;
    SpriteInstance *leadSprite;
    SpriteInstance *cheeseSprite;
    s32 *unusedPtrA;
    s32 *unusedPtrB;
    s32 unusedValue;
    u8 unusedByte;
    u8 leadOrder;
    u8 partnerOrder;

    if (gPlayers->identityBits.character > 5) {
        leadOrder = kCreditsCharacterSlotOrder[CHARACTER_SONIC];
        partnerOrder = kCreditsCharacterSlotOrder[CHARACTER_TAILS];
    } else {
        leadOrder = kCreditsCharacterSlotOrder[gPlayers[PLAYER_SLOT_A].identityBits.character];
        partnerOrder = kCreditsCharacterSlotOrder[gPlayers[PLAYER_SLOT_B].identityBits.character];
    }
    leadSprite = &strc150->sprLeadA;
    if (param2 != 0) {
        leadSprite = &strc150->sprLeadB;
    }
    leadSprite->animId = kCreditsPlayerAnimSets[leadOrder][param1].animId;
    leadSprite->variant = kCreditsPlayerAnimSets[leadOrder][param1].variant;
    leadSprite->lastVariantId = -1;
    leadSprite->oamOrderBits = 0;
    leadSprite->scriptPos = 0;
    leadSprite->qFrameTimer = 0;

    if ((leadOrder == 0) && (param1 == 0xA)) {
        leadSprite->playbackRate = SPRITE_PLAYBACK_RATE(2.0);
    } else {
        leadSprite->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    }
    leadSprite->paletteSlot = leadOrder;
    if (leadOrder == 4) {
        leadSprite->paletteSlot = 5;
    }
    leadSprite->frameFlags = 0;
    if (leadOrder == 0) {
        if (strc150->sceneStepRef > 0x12) {
            leadSprite->frameFlags = 0;
        } else {
            leadSprite->frameFlags = 0x400;
        }
    } else if (leadOrder == 1) {
        if ((u32)strc150->sceneStepRef <= 0x13) {
            leadSprite->frameFlags = 0x400;
        } else {
            leadSprite->frameFlags = 0;
        }
    } else {
        leadSprite->frameFlags = 0;
    }
    SpriteAnim_Step(leadSprite);

    if (((u32)strc150->sceneStepRef > 0x14) || (param1 != 0xA)) {
        if (param2 != 0) {
            partnerSprite = &strc150->sprPartnerB;
        } else {
            partnerSprite = &strc150->sprPartnerA;
        }
        partnerSprite->animId = kCreditsPlayerAnimSets[partnerOrder][param1].animId;
        partnerSprite->variant = kCreditsPlayerAnimSets[partnerOrder][param1].variant;
        partnerSprite->lastVariantId = -1;
        partnerSprite->oamOrderBits = 0x40;
        partnerSprite->scriptPos = 0;
        partnerSprite->qFrameTimer = 0;
        partnerSprite->playbackRate = 0x10;
        partnerSprite->paletteSlot = partnerOrder;
        if (partnerOrder == 4) {
            partnerSprite->paletteSlot = 5;
        }
        partnerSprite->frameFlags = 0;
        if (strc150->sceneStepRef < 20) {
            if (partnerOrder == 0 || partnerOrder == 1) {
                partnerSprite->frameFlags = 0x400;
            } else {
                partnerSprite->frameFlags = 0;
            }
        } else {
            partnerSprite->frameFlags = 0;
        }
        SpriteAnim_Step(partnerSprite);

        if ((leadOrder == 3) || (partnerOrder == 3)) {
            cheeseSprite = &strc150->sprCheeseA;
            if (param2 != 0) {
                cheeseSprite = &strc150->sprCheeseB;
            }
            cheeseSprite->animId = kCreditsPlayerAnimSets[5][param1].animId;
            cheeseSprite->variant = kCreditsPlayerAnimSets[5][param1].variant;
            cheeseSprite->lastVariantId = -1;
            cheeseSprite->oamOrderBits = 0x280;
            cheeseSprite->scriptPos = 0;
            cheeseSprite->qFrameTimer = 0;
            cheeseSprite->playbackRate = 0x10;
            cheeseSprite->paletteSlot = 0;
            cheeseSprite->frameFlags = 0;
            SpriteAnim_Step(cheeseSprite);
        }
    }
}

void CreditsPreCutscene_TaskEnableWindow(void)
{
    CreditsPreCutsceneState *strc150 = TASK_PAYLOAD(gRunningTask);

    CreditsPreCutscene_DrawPlayersA(strc150);
    gDisplayControl |= DISPCNT_WIN0_ON;
    gWindowRegs[WINREG_WIN0H] = WIN_RANGE(0, DISPLAY_WIDTH);
    gWindowRegs[WINREG_WIN0V] = WIN_RANGE(0, DISPLAY_HEIGHT);
    gWindowRegs[WINREG_WININ] = 0x3F;
    gWindowRegs[WINREG_WINOUT] = 0x1F;
    gBlendRegs.ctrlBits = 0x3FFF;
    gBlendRegs.fadeAmount = 0;
    gRunningTask->entryFn = CreditsPreCutscene_TaskWalkIn;
}

void CreditsPreCutscene_TaskWalkIn(void)
{
    u16 unusedWord;
    u8 animIndex;
    void (*unusedCallback)(CreditsPreCutsceneState *);
    CreditsPreCutsceneState *strc150 = TASK_PAYLOAD(gRunningTask);

#ifndef NON_MATCHING
    u8 playerChar = gPlayers[PLAYER_SLOT_A].identityBits.character;
    asm("" ::"r"(playerChar));
#endif

    CreditsPreCutscene_DrawPlayersA(strc150);
    if (strc150->sceneStepRef == 6) {
        strc150->qLeadX += Q(1);
        strc150->qPartnerX += Q(1);
    }

    if (++strc150->frameTimer >= kCreditsTimelineDurations[strc150->timelineIndex]) {
        strc150->frameTimer = 0U;
        strc150->timelineIndex = strc150->sceneStepRef + 1;
        strc150->sceneStepRef = kCreditsTimelineSteps[strc150->timelineIndex];
        animIndex = kCreditsPlayerAnimSequence[strc150->timelineIndex];
        CreditsPreCutscene_SetPlayerAnims(strc150, animIndex, 0);
        if (animIndex == 3) {
            gRunningTask->entryFn = CreditsPreCutscene_TaskWaitRoster;
        } else if (strc150->sceneStepRef == 7) {
            gRunningTask->entryFn = CreditsPreCutscene_TaskMoveToMarks;
        }
    }
}

void CreditsPreCutscene_TaskWaitRoster(void)
{
    CreditsPreCutsceneState *strc150 = TASK_PAYLOAD(gRunningTask);

#ifndef NON_MATCHING
    u8 playerChar = gPlayers[PLAYER_SLOT_A].identityBits.character;
    asm("" ::"r"(playerChar));
#endif

    CreditsPreCutscene_DrawPlayersA(strc150);
    if (strc150->sceneStepRef == 4) {
        strc150->vramCursor = CreditsRoster_Create(&strc150->sceneStepRef, strc150->vramCursor);
        strc150->sceneStepRef = 5;
    }
    if (strc150->sceneStepRef == 6) {
        strc150->frameTimer = 0;
        strc150->timelineIndex += 1;
        CreditsPreCutscene_SetPlayerAnims(strc150, 2, 0);
        gRunningTask->entryFn = CreditsPreCutscene_TaskWalkIn;
    }
}

void CreditsPreCutscene_TaskMoveToMarks(void)
{
    CreditsPreCutsceneState *strc150 = TASK_PAYLOAD(gRunningTask);
    u8 leadOrder;
    u8 partnerOrder;
#ifndef NON_MATCHING
    register SpriteInstance *s asm("r2");
#else
    SpriteInstance *s;
#endif
    u8 arrivedCount = 0;

    if (gPlayers->identityBits.character > 5) {
        leadOrder = kCreditsCharacterSlotOrder[CHARACTER_SONIC];
        partnerOrder = kCreditsCharacterSlotOrder[CHARACTER_TAILS];
    } else {
        leadOrder = kCreditsCharacterSlotOrder[gPlayers[PLAYER_SLOT_A].identityBits.character];
        partnerOrder = kCreditsCharacterSlotOrder[gPlayers[PLAYER_SLOT_B].identityBits.character];
    }
    strc150->frameTimer++;

    if (CreditsPreCutscene_MoveLeadToMark(strc150) == 1) {
        s32 index;
        s = &strc150->sprLeadA;
        index = kCreditsPlayerAnimSequence[0];
        if (s->animId != kCreditsPlayerAnimSets[leadOrder][index].animId) {
            s->animId = kCreditsPlayerAnimSets[leadOrder][index].animId;
            s->variant = kCreditsPlayerAnimSets[leadOrder][index].variant;
            s->lastVariantId = -1;
            if (leadOrder == 2 || leadOrder == 3) {
                s->frameFlags |= 0x400;
            } else {
                s->frameFlags &= ~0x400;
            }
        }
        arrivedCount++;
    }
    if (CreditsPreCutscene_MovePartnerToMark(strc150) == 1) {
        s32 index;
        s = &strc150->sprPartnerA;
        index = kCreditsPlayerAnimSequence[0];
        if (s->animId != kCreditsPlayerAnimSets[partnerOrder][index].animId) {
            s->animId = kCreditsPlayerAnimSets[partnerOrder][index].animId;
            s->variant = kCreditsPlayerAnimSets[partnerOrder][index].variant;
            s->lastVariantId = -1;
            if (partnerOrder == 2 || partnerOrder == 3) {
                s->frameFlags |= 0x400;
            } else {
                s->frameFlags &= ~0x400;
            }
        }
        arrivedCount++;
    }

    if (arrivedCount == 2) {
        CreditsPreCutscene_SetPlayerAnims(strc150, 0, 0);
        strc150->timelineIndex += 1;
        gRunningTask->entryFn = CreditsPreCutscene_TaskHoldStep8;
        return;
    }
    CreditsPreCutscene_DrawPlayersA(strc150);
}

bool32 CreditsPreCutscene_MoveLeadToMark(CreditsPreCutsceneState *strc150)
{
    s32 targetX;
    s32 unusedValue;
    const u8 *unusedPtr;
    SpriteInstance *s = &strc150->sprLeadA;
    PlayerActor *player = &gPlayers[PLAYER_SLOT_A];
    u8 playerChar = player->identityBits.character;
    u8 order;

    if (player->identityBits.character > 5) {
        order = kCreditsCharacterSlotOrder[CHARACTER_SONIC];
    } else {
        order = kCreditsCharacterSlotOrder[player->identityBits.character];
    }
    targetX = kCreditsMarkX[order];

    if (strc150->qLeadX < Q(targetX)) {
        s->frameFlags |= 0x400;
        strc150->qLeadX += Q(2);
        if (strc150->qLeadX < Q(targetX)) {
            return 0U;
        } else {
            strc150->qLeadX = Q(targetX);
            return 1U;
        }
    } else {
        if (strc150->qLeadX <= Q(targetX)) {
            strc150->qLeadX = Q(targetX);
            return 1U;
        }
        s->frameFlags &= ~0x400;
        strc150->qLeadX -= Q(2);
        if (strc150->qLeadX > Q(targetX)) {
            return 0U;
        } else {
            strc150->qLeadX = Q(targetX);
            return 1U;
        }
    }
}

bool32 CreditsPreCutscene_MovePartnerToMark(CreditsPreCutsceneState *strc150)
{
    s32 targetX;
    s32 unusedValue;
    const u8 *unusedPtr;
    SpriteInstance *s = &strc150->sprPartnerA;
    u8 order = kCreditsCharacterSlotOrder[gPlayers[PLAYER_SLOT_B].identityBits.character];
    targetX = kCreditsMarkX[order];

    if (strc150->qPartnerX < Q(targetX)) {
        s->frameFlags |= 0x400;
        strc150->qPartnerX += Q(1);
        if (strc150->qPartnerX < Q(targetX)) {
            return 0U;
        } else {
            strc150->qPartnerX = Q(targetX);
            return 1U;
        }
    } else {
        if (strc150->qPartnerX <= Q(targetX)) {
            strc150->qPartnerX = Q(targetX);
            return 1U;
        }
        s->frameFlags &= ~0x400;
        strc150->qPartnerX -= Q(1);
        if (strc150->qPartnerX > Q(targetX)) {
            return 0U;
        } else {
            strc150->qPartnerX = Q(targetX);
            return 1U;
        }
    }
}

void CreditsPreCutscene_TaskInitTrueEnding(void)
{
    CreditsPreCutsceneState *strc150 = TASK_PAYLOAD(gRunningTask);
    u32 unusedWord;
    u8 *unusedPtr;
    u8 leadOrder = 0;
    u8 partnerOrder = 0;

    if (strc150->subPhase == 0) {
        if (gPlayers->identityBits.character > 5) {
            leadOrder = kCreditsCharacterSlotOrder[CHARACTER_SONIC];
            partnerOrder = kCreditsCharacterSlotOrder[CHARACTER_TAILS];
        } else {
            leadOrder = kCreditsCharacterSlotOrder[gPlayers[PLAYER_SLOT_A].identityBits.character];
            partnerOrder = kCreditsCharacterSlotOrder[gPlayers[PLAYER_SLOT_B].identityBits.character];
        }
        strc150->qLeadX = kCreditsTrueEndingStartX[leadOrder] << 8;
        strc150->qLeadY = 0x7900;
        strc150->qPartnerX = kCreditsTrueEndingStartX[partnerOrder] << 8;
        strc150->qPartnerY = 0x7900;
        CreditsPreCutscene_InitPlayerSprites(strc150);
        {
            SpriteInstance *s = &strc150->sprMarker;
            s->tiles = strc150->vramCursor;
            strc150->vramCursor += 0x280;
            s->animId = 0x533;
            s->variant = 0;
            s->lastVariantId = -1;
            s->x = (s16)((s32)strc150->qLeadX >> 8);
            s->y = ((s32)strc150->qLeadY >> 8) + 0xA;
            s->oamOrderBits = 0;
            s->scriptPos = 0;
            s->qFrameTimer = 0;
            s->playbackRate = 0x10;
            s->paletteSlot = 0;
            s->frameFlags = 0;
            SpriteAnim_Step(s);
        }
        strc150->vramCursor = CreditsAltar_Create(&strc150->sceneStepRef, strc150->vramCursor, &strc150->qLeadX);
    } else if (strc150->subPhase == 1) {
        CreditsPreCutscene_SetPlayerAnimsTrueEnding(strc150, 0, 1);
        strc150->vramCursor = CreditsRoster_Create(&strc150->sceneStepRef, strc150->vramCursor);
    } else if (strc150->subPhase == 2) {
        strc150->vramCursor = CreditsFlyer_Create(strc150->vramCursor, -0x14, -0x5A, 0, &strc150->sceneStepRef);
        strc150->frameTimer = leadOrder;
        strc150->subPhase = 0;
        gRunningTask->entryFn = CreditsPreCutscene_TaskSpawnPropsA;
        return;
    }
    strc150->subPhase += 1;
}

void CreditsPreCutscene_TaskSpawnPropsA(void)
{
    CreditsPreCutsceneState *strc150 = TASK_PAYLOAD(gRunningTask);

    CreditsPreCutscene_DrawPlayersBOffset(strc150);

    if (++strc150->frameTimer > kCreditsSpawnDelays[strc150->subPhase]) {
        strc150->subPhase += 1;
        strc150->vramCursor = CreditsFlyer_Create(strc150->vramCursor, kCreditsSpawnPositions[strc150->subPhase].x, kCreditsSpawnPositions[strc150->subPhase].y, strc150->subPhase,
                                     &strc150->sceneStepRef);
        if (strc150->subPhase > 0xC) {
            gRunningTask->entryFn = CreditsPreCutscene_TaskShowNotice;
        }
    }
}

void CreditsPreCutscene_TaskSpawnPropsB(void)
{
    CreditsPreCutsceneState *strc150 = TASK_PAYLOAD(gRunningTask);

    strc150->qPartnerY = strc150->qLeadY;
    CreditsPreCutscene_DrawPlayersA(strc150);
    if (strc150->sceneStepRef == 0xE) {
        s32 value;
        strc150->qRiseOffset -= Q(0.25);
        if (strc150->qRiseOffset <= 0) {
            strc150->qRiseOffset = 0;
        }
        value = strc150->qRiseOffset;
        value += Q(120) - Q(gBgScrollShadow[1][1] - DISPLAY_CENTER_Y);
        strc150->qLeadY = value;
    }
    strc150->qPartnerY = strc150->qLeadY;
    if (++strc150->frameTimer > kCreditsSpawnDelays[strc150->subPhase]) {
        strc150->subPhase += 1;

        strc150->vramCursor = CreditsFlyer_Create(strc150->vramCursor, kCreditsSpawnPositions[strc150->subPhase].x, kCreditsSpawnPositions[strc150->subPhase].y, strc150->subPhase,
                                     &strc150->sceneStepRef);
        if (strc150->subPhase > 13) {
            CreditsPreCutscene_SetPlayerAnims(strc150, 6, 1);
            gRunningTask->entryFn = CreditsPreCutscene_TaskSettle;
        }
    }
}

void CreditsPreCutscene_TaskWaitStep18(void)
{
    CreditsPreCutsceneState *strc150 = TASK_PAYLOAD(gRunningTask);

    CreditsPreCutscene_DrawPlayersB(strc150);

    if (strc150->frameTimer < 0x1E0) {
        strc150->frameTimer += 1;
    }

    if (strc150->frameTimer == 0x1E0) {
        strc150->frameTimer += 1;
        strc150->vramCursor = CreditsHover_Create(&strc150->sceneStepRef, strc150->vramCursor);
    }

    if (strc150->sceneStepRef == 0x12) {
        CreditsPreCutscene_SetPlayerAnims(strc150, 7, 0);
        gRunningTask->entryFn = CreditsPreCutscene_TaskWaitFinish;
    }
}

void CreditsPreCutscene_TaskShowNotice(void)
{
    CreditsPreCutsceneState *strc150 = TASK_PAYLOAD(gRunningTask);
    u16 phaseFrames[3] = { 0 };
    SpriteInstance *s;
    u16 unusedWordA;
    u16 unusedWordB;
    u32 unusedWordC;
    u8 partnerOrder;
    u8 leadOrder;

    if (gPlayers->identityBits.character > 5) {
        leadOrder = kCreditsCharacterSlotOrder[CHARACTER_SONIC];
        partnerOrder = kCreditsCharacterSlotOrder[CHARACTER_TAILS];
    } else {
        leadOrder = kCreditsCharacterSlotOrder[gPlayers[PLAYER_SLOT_A].identityBits.character];
        partnerOrder = kCreditsCharacterSlotOrder[gPlayers[PLAYER_SLOT_B].identityBits.character];
    }
    phaseFrames[0] = 0x1E0;
    phaseFrames[1] = 0x258;
    phaseFrames[2] = 0x30CU;

    CreditsPreCutscene_DrawPlayersBOffset(strc150);

    if (strc150->frameTimer >= (u32)phaseFrames[0]) {
        s = &strc150->sprMarker;
        s->x = I(strc150->qLeadX);
        s->y = I(strc150->qLeadY) + 8;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }

    if (strc150->frameTimer <= (u32)phaseFrames[2]) {
        strc150->frameTimer += 1;
    }

    if (strc150->frameTimer == phaseFrames[0]) {
        strc150->frameTimer += 1;
        strc150->sceneStepRef = 0x13;
        CreditsPreCutscene_SetPlayerAnimsTrueEnding(strc150, 8, 1);
        strc150->vramCursor = CreditsBanner_Create(&strc150->sceneStepRef, strc150->vramCursor);
        if (leadOrder == 0) {
            strc150->qLeadY += Q(6);
        } else if (partnerOrder == 0) {
            strc150->qPartnerY += Q(6);
        }
    }
    if (strc150->frameTimer == phaseFrames[1]) {
        NewGameOpening_StartText(strc150->notificationText, 0x2B, 100, 40, strc150->vramCursor);
        strc150->qNoticePos.x = Q(100);
        strc150->qNoticePos.y = Q(40);
    }
    if (strc150->frameTimer > (u32)phaseFrames[1]) {
        strc150->noticeDone = NotificationText_Update(strc150->notificationText);
        NotificationText_Draw(strc150->notificationText);
    }
    if (strc150->noticeDone == 1) {
        NotificationText_Draw(strc150->notificationText);

        if (strc150->frameTimer >= phaseFrames[2]) {
            if (leadOrder == 0) {
                strc150->qLeadY -= Q(8);
            } else if (partnerOrder == 0) {
                strc150->qPartnerY -= Q(8);
            }
            strc150->sceneStepRef = 0x14;
            CreditsPreCutscene_ScrollPanelLeft(strc150);
            CreditsPreCutscene_SetPlayerAnimsTrueEnding(strc150, 0xA, 1);
            gRunningTask->entryFn = CreditsPreCutscene_TaskExitLeft;
        }
    }
}

void CreditsPreCutscene_TaskRunOff(void)
{
    CreditsPreCutsceneState *strc150 = TASK_PAYLOAD(gRunningTask);
    s32 allOffScreen = 0;

    if (strc150->subPhase < 6) {
        if (++strc150->frameTimer > kCreditsRunOffPhaseFrames[strc150->subPhase]) {
            strc150->frameTimer = 0;

            if (++strc150->subPhase > 6) {
                strc150->subPhase = 6;
            }
        }
    }
    if ((strc150->subPhase == 3) && (strc150->frameTimer == 0)) {
        CreditsPreCutscene_SetPlayerAnimsTrueEnding(strc150, 0xB, 1);
    }
    if ((strc150->subPhase == 6) && (strc150->frameTimer == 0)) {
        CreditsPreCutscene_SetPlayerAnimsTrueEnding(strc150, 0xC, 1);
    }

    if (strc150->qPartnerX > -Q(40)) {
        strc150->qPartnerX -= Q(kCreditsRunOffSpeeds[strc150->subPhase]);
    } else {
        allOffScreen = 1;
    }
    CreditsPreCutscene_DrawPlayersBOffset(strc150);
    if ((strc150->sceneStepRef == 0x16) && (allOffScreen != 0)) {
        strc150->qLeadX = 0x8200;
        strc150->qLeadY = -0x1E00;
        strc150->frameTimer = 0;
        CreditsPreCutscene_LoadKnucklesAnim(strc150, 0xD, 0);
        gRunningTask->entryFn = CreditsPreCutscene_TaskDescend;
    }
}

void CreditsPreCutscene_TaskHoldThenFade(void)
{
    CreditsPreCutsceneState *strc150 = TASK_PAYLOAD(gRunningTask);
    u16 unusedWord;

    CreditsPreCutscene_DisplayLead(strc150);

    if (++strc150->frameTimer == 0xB4) {
        gDisplayControl |= DISPCNT_WIN0_ON;
        gWindowRegs[WINREG_WIN0H] = WIN_RANGE(0, DISPLAY_WIDTH);
        gWindowRegs[WINREG_WIN0V] = WIN_RANGE(0, DISPLAY_HEIGHT);
        gWindowRegs[WINREG_WININ] = 0x3FFF;
        gWindowRegs[WINREG_WINOUT] |= 0x1F;
        gBlendRegs.ctrlBits = 0x3FFF;
        gBlendRegs.fadeAmount = 0;
        strc150->qFadeLevel = 0;
        strc150->frameTimer = 0;
        gRunningTask->entryFn = CreditsPreCutscene_TaskFadeOut;
    }
}

u32 CreditsPreCutscene_DrawPlayersA(CreditsPreCutsceneState *strc150)
{
    s32 unusedA;
    s32 unusedB;
    s32 unusedC;
    u32 unusedD;
    u8 unusedByte;
    u8 leadOrder;
    u8 partnerOrder;
    u8 finishedCount = 0;

    if (gPlayers->identityBits.character > 5) {
        leadOrder = kCreditsCharacterSlotOrder[CHARACTER_SONIC];
        partnerOrder = kCreditsCharacterSlotOrder[CHARACTER_TAILS];
    } else {
        leadOrder = kCreditsCharacterSlotOrder[gPlayers[PLAYER_SLOT_A].identityBits.character];
        partnerOrder = kCreditsCharacterSlotOrder[gPlayers[PLAYER_SLOT_B].identityBits.character];
    }
    if (leadOrder == 3) {
        SpriteInstance *s = &strc150->sprCheeseA;
        s->x = I(strc150->qLeadX);
        s->y = I(strc150->qLeadY);

        if (strc150->sceneStepRef < 9) {
            s->x += 18;
            s->y -= 15;
        }
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
    if (partnerOrder == 3) {
        SpriteInstance *s = &strc150->sprCheeseA;
        s->x = I(strc150->qPartnerX);
        s->y = I(strc150->qPartnerY);

        if (strc150->sceneStepRef < 9) {
            s->x += 18;
            s->y -= 15;
        }
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
    {
        SpriteInstance *s = &strc150->sprLeadA;
        if ((strc150->sceneStepRef < 9)
            && ((((s->animId == kCreditsPlayerAnimsTails[0].animId) && (s->variant == kCreditsPlayerAnimsTails[0].variant))
                 || ((s->animId == kCreditsPlayerAnimsSonic[0].animId) && (s->variant == kCreditsPlayerAnimsSonic[0].variant)))
                && (strc150->sceneStepRef > 5))) {
            s->frameFlags |= 0x400;
        }
        s->x = I(strc150->qLeadX);
        s->y = I(strc150->qLeadY);
        if (SpriteAnim_Step(s) == ANIM_STEP_FINISHED) {
            finishedCount += 1;
        }
        SpriteDraw_Emit(s);
    }

    {
        SpriteInstance *s = &strc150->sprPartnerA;
        if ((strc150->sceneStepRef <= 8)
            && (((s->animId == kCreditsPlayerAnimsTails[0].animId) && (s->variant == kCreditsPlayerAnimsTails[0].variant))
                || ((s->animId == kCreditsPlayerAnimsSonic[0].animId) && (s->variant == kCreditsPlayerAnimsSonic[0].variant)))
            && ((u32)strc150->sceneStepRef > 5)) {
            s->frameFlags |= 0x400;
        }
        s->x = I(strc150->qPartnerX);
        s->y = I(strc150->qPartnerY);

        if (SpriteAnim_Step(s) == ANIM_STEP_FINISHED) {
            finishedCount += 1;
        }
        SpriteDraw_Emit(s);
    }

    if (finishedCount == 2) {
        return 0;
    } else {
        return 1;
    }
}

bool32 CreditsPreCutscene_DrawPlayersB(CreditsPreCutsceneState *strc150)
{
    u8 leadOrder;
    u8 partnerOrder;
    u8 finishedCount = 0;

    if (gPlayers->identityBits.character > 5) {
        leadOrder = kCreditsCharacterSlotOrder[CHARACTER_SONIC];
        partnerOrder = kCreditsCharacterSlotOrder[CHARACTER_TAILS];
    } else {
        leadOrder = kCreditsCharacterSlotOrder[gPlayers[PLAYER_SLOT_A].identityBits.character];
        partnerOrder = kCreditsCharacterSlotOrder[gPlayers[PLAYER_SLOT_B].identityBits.character];
    }

    if (leadOrder == 3) {
        SpriteInstance *s = &strc150->sprCheeseB;
        s->x = I(strc150->qLeadX);
        s->y = I(strc150->qLeadY);

        if (strc150->sceneStepRef <= 8) {
            s->x += 18;
            s->y -= 15;
        }

        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }

    if (partnerOrder == 3) {
        SpriteInstance *s = &strc150->sprCheeseB;
        s->x = I(strc150->qPartnerX);
        s->y = I(strc150->qPartnerY);

        if (strc150->sceneStepRef < 9) {
            s->x += 18;
            s->y -= 15;
        }
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }

    {
        SpriteInstance *s = &strc150->sprLeadB;
        s->x = I(strc150->qLeadX);
        s->y = I(strc150->qLeadY);
        if (SpriteAnim_Step(s) == ANIM_STEP_FINISHED) {
            finishedCount += 1;
        }
        SpriteDraw_Emit(s);
    }
    {
        SpriteInstance *s = &strc150->sprPartnerB;
        s->x = I(strc150->qPartnerX);
        s->y = I(strc150->qPartnerY);

        if (SpriteAnim_Step(s) == ANIM_STEP_FINISHED) {
            finishedCount += 1;
        }
        SpriteDraw_Emit(s);
    }

    if (finishedCount == 2) {
        return 0U;
    } else {

        return 1U;
    }
}

bool32 CreditsPreCutscene_DrawPlayersAUnused(CreditsPreCutsceneState *strc150)
{
    u8 leadOrder;
    u8 partnerOrder;
    u8 finishedCount = 0;

    if (gPlayers->identityBits.character > 5) {
        leadOrder = kCreditsCharacterSlotOrder[CHARACTER_SONIC];
        partnerOrder = kCreditsCharacterSlotOrder[CHARACTER_TAILS];
    } else {
        leadOrder = kCreditsCharacterSlotOrder[gPlayers[PLAYER_SLOT_A].identityBits.character];
        partnerOrder = kCreditsCharacterSlotOrder[gPlayers[PLAYER_SLOT_B].identityBits.character];
    }

    if (leadOrder == 3) {
        SpriteInstance *s = &strc150->sprCheeseA;
        s->x = I(strc150->qLeadX);
        s->y = I(strc150->qLeadY);
        s->x += 18;
        s->y -= 15;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
    if (partnerOrder == 3) {
        SpriteInstance *partnerCheeseSprite = &strc150->sprCheeseA;
        partnerCheeseSprite->x = I(strc150->qPartnerX);
        partnerCheeseSprite->y = I(strc150->qPartnerY);
        partnerCheeseSprite->x += 18;
        partnerCheeseSprite->y -= 15;
        SpriteAnim_Step(partnerCheeseSprite);
        SpriteDraw_Emit(partnerCheeseSprite);
    }
    {
        SpriteInstance *leadSprite = &strc150->sprLeadA;
        leadSprite->x = I(strc150->qLeadX);
        leadSprite->y = I(strc150->qLeadY);
        if (SpriteAnim_Step(leadSprite) == ANIM_STEP_FINISHED) {
            finishedCount += 1;
        }
        SpriteDraw_Emit(leadSprite);
    }
    {
        SpriteInstance *partnerSprite = &strc150->sprPartnerA;
        partnerSprite->x = I(strc150->qPartnerX);
        partnerSprite->y = I(strc150->qPartnerY);
        if (SpriteAnim_Step(partnerSprite) == ANIM_STEP_FINISHED) {
            finishedCount += 1;
        }
        SpriteDraw_Emit(partnerSprite);
    }

    if (finishedCount == 2) {
        return 0U;
    } else {

        return 1U;
    }
}

bool32 CreditsPreCutscene_DrawPlayersBOffset(CreditsPreCutsceneState *strc150)
{
    u8 leadOrder;
    u8 partnerOrder;
    u8 finishedCount = 0;

    if (gPlayers->identityBits.character > 5) {
        leadOrder = kCreditsCharacterSlotOrder[CHARACTER_SONIC];
        partnerOrder = kCreditsCharacterSlotOrder[CHARACTER_TAILS];
    } else {
        leadOrder = kCreditsCharacterSlotOrder[gPlayers[PLAYER_SLOT_A].identityBits.character];
        partnerOrder = kCreditsCharacterSlotOrder[gPlayers[PLAYER_SLOT_B].identityBits.character];
    }

    if (leadOrder == 3) {
        SpriteInstance *s = &strc150->sprCheeseB;
        s->x = I(strc150->qLeadX);
        s->y = I(strc150->qLeadY);
        s->x += 18;
        s->y -= 15;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
    if (partnerOrder == 3) {
        SpriteInstance *partnerCheeseSprite = &strc150->sprCheeseB;
        partnerCheeseSprite->x = I(strc150->qPartnerX);
        partnerCheeseSprite->y = I(strc150->qPartnerY);
        partnerCheeseSprite->x += 18;
        partnerCheeseSprite->y -= 15;
        SpriteAnim_Step(partnerCheeseSprite);
        SpriteDraw_Emit(partnerCheeseSprite);
    }
    {
        SpriteInstance *leadSprite = &strc150->sprLeadB;
        leadSprite->x = I(strc150->qLeadX);
        leadSprite->y = I(strc150->qLeadY);
        if (SpriteAnim_Step(leadSprite) == ANIM_STEP_FINISHED) {
            finishedCount += 1;
        }
        SpriteDraw_Emit(leadSprite);
    }
    {
        SpriteInstance *partnerSprite = &strc150->sprPartnerB;
        partnerSprite->x = I(strc150->qPartnerX);
        partnerSprite->y = I(strc150->qPartnerY);
        if (SpriteAnim_Step(partnerSprite) == ANIM_STEP_FINISHED) {
            finishedCount += 1;
        }
        SpriteDraw_Emit(partnerSprite);
    }

    if (finishedCount == 2) {
        return 0U;
    } else {

        return 1U;
    }
}

void CreditsAltar_InitBackground(CreditsAltarState *strc12C)
{
    gDisplayControl |= DISPCNT_BG0_ON; // NOTE: DISPCNT_MODE_0;

    gBgControlRegs[0] = BGCNT_SCREENBASE(13) | BGCNT_CHARBASE(1) | BGCNT_TXT256x512 | BGCNT_16COLOR | BGCNT_PRIORITY(3);
    gBgScrollShadow[0][0] = 8;
    gBgScrollShadow[0][1] = 48;

    {
        BgLayerState *bg = &strc12C->bg;
        bg->tileGfx.dstAddr = BG_CHAR_ADDR(1);
        bg->tileGfx.animId = 0;
        bg->vramMap = BG_SCREEN_ADDR(13);
        bg->reserved18 = 0;
        bg->reserved1A = 0;
        bg->mapAssetId = TILEMAP_ALTAR_EMERALD_BG_COPY;
        bg->srcTileX = 0;
        bg->srcTileY = 0;
        bg->destTileX = 0;
        bg->destTileY = 0;
        bg->viewTilesX = 256 / TILE_WIDTH;
        bg->viewTilesY = 512 / TILE_WIDTH;
        bg->paletteOffset = 0;
        bg->flags = 0;
        BgLayer_RenderTilemap(bg);
    }
}

void CreditsAltar_InitSprites(CreditsAltarState *strc12C)
{
    {
        SpriteInstance *s = &strc12C->sprPatternA;
        s->tiles = strc12C->vramCursor;
        strc12C->vramCursor += (kCreditsAltarAnims[1].tileCount << 5);
        s->animId = kCreditsAltarAnims[1].animId;
        s->variant = kCreditsAltarAnims[1].variant;
        s->lastVariantId = -1;
        s->x = I(strc12C->qPos.x);
        s->y = I(strc12C->qPos.y);
        s->oamOrderBits = 0x500;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }
    {
        SpriteInstance *s = &strc12C->sprPatternB;
        s->tiles = strc12C->vramCursor;
        strc12C->vramCursor += kCreditsAltarAnims[4].tileCount * TILE_SIZE_4BPP;
        s->animId = kCreditsAltarAnims[4].animId;
        s->variant = kCreditsAltarAnims[4].variant;
        s->lastVariantId = -1;
        s->x = I(strc12C->qPos.x);
        s->y = I(strc12C->qPos.y);
        s->oamOrderBits = 0x500;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }
    {
        SpriteInstance *s = &strc12C->sprPatternC;
        s->tiles = strc12C->vramCursor;
        strc12C->vramCursor += (kCreditsAltarAnims[3].tileCount * TILE_SIZE_4BPP);
        s->animId = kCreditsAltarAnims[3].animId;
        s->variant = kCreditsAltarAnims[3].variant;
        s->lastVariantId = -1;
        s->x = I(strc12C->qPos.x);
        s->y = I(strc12C->qPos.y);
        s->oamOrderBits = 0x500;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 1;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }
    {
        SpriteInstance *s = &strc12C->sprPatternD;
        s->tiles = strc12C->vramCursor;
        strc12C->vramCursor += kCreditsAltarAnims[4].tileCount * TILE_SIZE_4BPP;
        s->animId = kCreditsAltarAnims[4].animId;
        s->variant = kCreditsAltarAnims[4].variant;
        s->lastVariantId = -1;
        s->x = I(strc12C->qPos.x);
        s->y = I(strc12C->qPos.y);
        s->oamOrderBits = 0x500;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 1;
        s->frameFlags = 0;
        SpriteAnim_Step(&strc12C->sprPatternD);
    }
    {
        SpriteInstance *s = &strc12C->sprStrip;
        s->tiles = strc12C->vramCursor;
        strc12C->vramCursor += 21 * TILE_SIZE_4BPP;
        s->animId = kCreditsAltarAnims[0].animId;
        s->variant = kCreditsAltarAnims[0].variant;
        s->lastVariantId = -1;
        s->x = I(strc12C->qPos.x);
        s->y = I(strc12C->qPos.y);
        s->oamOrderBits = 0x500;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 4;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }
}

void CreditsAltar_TaskRise(void)
{
    CreditsAltarState *strc12C = TASK_PAYLOAD(gRunningTask);
    PointU16 stripOrigin;
    s32 unusedValue;

    memcpy(&stripOrigin, &kCreditsAltarStripOrigin, sizeof(stripOrigin));
    if (*strc12C->sceneStepPtr <= 0xB) {
        s32 riseOffset = strc12C->qRiseOffset;
        strc12C->qRiseOffset += 0x20;
        riseOffset += 0x9620;
        strc12C->qPos.y = (s32)((riseOffset) - ((gBgScrollShadow[1][1] - 0x50) << 8));
    }
    if (*strc12C->sceneStepPtr > 0xC) {
        SpriteInstance *s = &strc12C->sprStrip;
        s->animId = kCreditsAltarAnims[5].animId;
        s->variant = kCreditsAltarAnims[5].variant;
        s->lastVariantId = -1;
        s->paletteSlot = 0;
        SpriteAnim_Step(s);
        gRunningTask->entryFn = CreditsAltar_TaskSettle;
        return;
    }
    CreditsAltar_DrawStrips(strc12C, &stripOrigin);
}

void CreditsAltar_TaskSettle(void)
{
    CreditsAltarState *strc12C = TASK_PAYLOAD(gRunningTask);
    PointU16 stripOrigin;
    s32 unusedValue;

    memcpy(&stripOrigin, &kCreditsAltarStripOrigin, sizeof(stripOrigin));
    if (*strc12C->sceneStepPtr == 0xE) {
        s32 riseOffset;
        strc12C->qRiseOffset -= Q(0.25);
        if (strc12C->qRiseOffset <= 0) {
            strc12C->qRiseOffset = 0;
        }
        riseOffset = strc12C->qRiseOffset;
        riseOffset -= ((gBgScrollShadow[1][1] - 0x50) << 8);
        strc12C->qPos.y = riseOffset + 0x9800;
    } else {
        strc12C->qPos.y = (s32)(0x9800 - ((gBgScrollShadow[1][1] - 0x50) << 8));
    }
    CreditsAltar_DrawStrips(strc12C, &stripOrigin);
    if (((u32)*strc12C->sceneStepPtr > 0x11) && (gBlendRegs.fadeAmount == 0x10)) {
        Tasks_Kill(gRunningTask);
    }
}

u8 CreditsAltar_DrawRow(CreditsAltarState *strc12C, PointU16 *param1)
{
    SpriteInstance *sp[4];
    SpriteInstance *s;
    s32 isAltVariant;
    s32 tileIndex;
    u8 patternIndex;
    u8 columnShift;
    u8 column;

    sp[0] = &strc12C->sprPatternA;
    sp[1] = &strc12C->sprPatternB;
    sp[2] = &strc12C->sprPatternC;
    sp[3] = &strc12C->sprPatternD;

    {
        u8 result = 0;

        param1->x = 8;

        for (column = 0; column < 16; column++) {
            isAltVariant = 0;
            if (strc12C->qPos.x > Q(240)) {
                columnShift = I(strc12C->qPos.x - Q(240));
            } else {
                columnShift = 0;
            }
            if (columnShift > 0xF) {
                columnShift = 0;
                strc12C->qPos.x -= Q(16);
                strc12C->scrollColumns += 1;
            } else {
                columnShift = 0;
            }

            if (strc12C->scrollColumns != 0) {
                columnShift += strc12C->scrollColumns;
            }
            tileIndex = columnShift + column;

            if (tileIndex > 32) {
                result = 2;
                if (column != 0) {
                    result = 1;
                    if (*strc12C->sceneStepPtr < 4) {
                        *strc12C->sceneStepPtr = 4;
                    }
                }
                if (column == 5) {
                    if (*strc12C->sceneStepPtr <= 5) {
                        *strc12C->sceneStepPtr = 6;
                    }
                }
                break;
            } else {
                patternIndex = kCreditsAltarRowPattern[tileIndex];
                if (patternIndex > 3) {
                    patternIndex -= 4;
                    isAltVariant = 1;
                }
                s = sp[patternIndex];
                s->x = I(strc12C->qPos.x);
                s->y = I(strc12C->qPos.y);
                s->x -= param1->x;

                if (isAltVariant != 0) {
                    s->frameFlags |= 0x400;
                } else {
                    s->frameFlags &= ~0x400;
                }
                SpriteDraw_Emit(s);
                param1->x += 16;
            }
        }

        return result;
    }
}

void CreditsAltar_DrawStrips(CreditsAltarState *strc12C, PointU16 *param1)
{
    u16 offsets[2] = { 0 };
    u8 i;

    offsets[0] = 24;
    offsets[1] = 3;

    for (i = 0; i < 4; i++) {
        SpriteInstance *s = &strc12C->sprStrip;

        s->x = I(strc12C->qPos.x) - param1->x;
        s->y = I(strc12C->qPos.y);
        s->x -= offsets[0];
        s->y -= offsets[1];

        SpriteDraw_Emit(s);

        offsets[0] += 60;
    }
}

void CreditsSpotlight_Create(u8 *sceneStepPtr, u8 *activeFlagPtr, u8 kind, u8 spotVariant)
{
    TaskNode *t;
    s32 randOffset;
    s32 leftEdge;
    CreditsSpotlightState *strc28;
    winreg_t *unusedWinPtr;

    if (kind == 0) {
        t = Tasks_Spawn(CreditsSpotlight_TaskShrink, sizeof(CreditsSpotlightState), 0x100, 0, CreditsSpotlight_OnDestroy);
    } else {
        t = Tasks_Spawn(CreditsSpotlight_TaskFlash, sizeof(CreditsSpotlightState), 0x100, 0, CreditsSpotlight_OnDestroy);
    }

    strc28 = TASK_PAYLOAD(t);
    strc28->kind = kind;
    strc28->spotVariant = spotVariant;
    strc28->activeFlagRef = activeFlagPtr;
    strc28->frameTimer = 0;
    strc28->childActive = 0;
    strc28->phase = 0;
    strc28->sceneStepRef = sceneStepPtr;

    if (kind == 0) {
        gDisplayControl |= DISPCNT_WIN0_ON;
        strc28->windowRegH = &gWindowRegs[WINREG_WIN0H];
        strc28->windowRegV = &gWindowRegs[WINREG_WIN0V];

        if (strc28->spotVariant != 0) {
            gWindowRegs[WINREG_WININ] |= (WININ_WIN0_BG2 | WININ_WIN0_BG3 | WININ_WIN0_OBJ | WININ_WIN0_CLR);
        } else {
            gWindowRegs[WINREG_WININ] |= (WININ_WIN0_BG1 | WININ_WIN0_BG2 | WININ_WIN0_BG3 | WININ_WIN0_OBJ | WININ_WIN0_CLR);
        }
        gWindowRegs[WINREG_WINOUT] |= WINOUT_WIN01_BG_ALL | WINOUT_WIN01_OBJ;

        strc28->qWidth = Q(1);
        strc28->qHeight = Q(42);
        strc28->qLeft = Q(115);
        randOffset = ((u32)LCG_NEXT_U32() >> 8) & 0xF;

        if (LCG_NEXT_U32() & 2) {
            leftEdge = Q(115) + Q(randOffset);
        } else {
            leftEdge = Q(115) - Q(randOffset);
        }
        strc28->qLeft = leftEdge;
        strc28->qTop = (s32)(0x1B00 - ((gBgScrollShadow[1][1] - 0x50) << 8));
    } else {
        gDisplayControl |= DISPCNT_WIN1_ON;
        strc28->windowRegH = &gWindowRegs[WINREG_WIN1H];
        strc28->windowRegV = &gWindowRegs[WINREG_WIN1V];
        gWindowRegs[WINREG_WININ] = WINOUT_WINOBJ_ALL;
        gWindowRegs[WINREG_WINOUT] |= WINOUT_WIN01_BG_ALL | WINOUT_WIN01_OBJ;
        strc28->qWidth = Q(DISPLAY_WIDTH);
        strc28->qHeight = Q(DISPLAY_HEIGHT);
        strc28->qLeft = 0;
        strc28->qTop = 0;
        gBlendRegs.ctrlBits = BLDCNT_EFFECT_LIGHTEN | BLDCNT_TGT1_ALL;
        gBlendRegs.fadeAmount = 0;
    }

    // NOTE: Redundant, as they get immediately overridden below
    *strc28->windowRegV = WIN_RANGE(0, DISPLAY_WIDTH);
    *strc28->windowRegH = WIN_RANGE(0, DISPLAY_HEIGHT);

    *strc28->windowRegV = (I(strc28->qTop) * WIN_RANGE(1, 1)) + I(strc28->qHeight);
    *strc28->windowRegH = (I(strc28->qLeft) * WIN_RANGE(1, 1)) + I(strc28->qWidth);
}

void CreditsSpotlight_TaskShrink(void)
{
    CreditsSpotlightState *strc28 = TASK_PAYLOAD(gRunningTask);

    if (CreditsSpotlight_StepCollapse(strc28) == 1) {
        *strc28->windowRegV = (I(strc28->qTop) * WIN_RANGE(1, 1)) + I(strc28->qHeight);
        *strc28->windowRegH = (I(strc28->qLeft) * WIN_RANGE(1, 1)) + I(strc28->qWidth);
        if (strc28->activeFlagRef != NULL) {
            *strc28->activeFlagRef = 0;
        }
        Tasks_Kill(gRunningTask);
        return;
    }
    *strc28->windowRegV = (I(strc28->qTop) * WIN_RANGE(1, 1)) + I(strc28->qHeight);
    *strc28->windowRegH = (I(strc28->qLeft) * WIN_RANGE(1, 1)) + I(strc28->qWidth);
}

void CreditsSpotlight_TaskFlash(void)
{
    CreditsSpotlightState *strc28 = TASK_PAYLOAD(gRunningTask);
    if (strc28->phase > 4) {
        strc28->qWidth = 0x500;
        strc28->qHeight = 0;
        strc28->qLeft = 0x7100;
        strc28->qTop = 0x5A00;
        gBlendRegs.ctrlBits = 0x3F7F;
        gBlendRegs.fadeAmount = 0;
        gBlendRegs.alphaWeights = 0x81F;
        gWindowRegs[4] = 0x3F3E;
        *strc28->sceneStepRef = 0xB;
        strc28->qTop = 0;
        m4aSongNumStart(SFX_CREDITS_SCENE_B);
        gRunningTask->entryFn = CreditsSpotlight_TaskTrack;
        return;
    }

    strc28->frameTimer += 1;
    if (strc28->frameTimer >= kCreditsSpotlightFlashFrames[strc28->phase]) {
        strc28->phase += 1;
        strc28->frameTimer = 0;
        gBlendRegs.fadeAmount = 0xF;
    } else {
        gBlendRegs.fadeAmount = 0;
    }
    if (strc28->childActive == 0) {
        strc28->childActive = 1;

        if (LCG_NEXT_U32() & 2) {
            CreditsSpotlight_Create(strc28->sceneStepRef, &strc28->childActive, 0, 1);
            return;
        }
        CreditsSpotlight_Create(strc28->sceneStepRef, &strc28->childActive, 0, 0);
    }
}

void CreditsSpotlight_TaskTrack(void)
{
    CreditsSpotlightState *strc28 = TASK_PAYLOAD(gRunningTask);

    if (CreditsSpotlight_StepExpand(strc28) == 1) {
        strc28->frameTimer = 0;
        gRunningTask->entryFn = CreditsSpotlight_TaskHold;
        return;
    }
    {
        s32 top = strc28->qTop;
        s32 height = Q(90) - top;
        height -= Q(gBgScrollShadow[1][1] - 80);
        strc28->qHeight = height;

        if (strc28->childActive == 0) {
            strc28->childActive = 1;

            if (LCG_NEXT_U32() & 2) {
                CreditsSpotlight_Create(strc28->sceneStepRef, &strc28->childActive, 0, 1);
            } else {
                CreditsSpotlight_Create(strc28->sceneStepRef, &strc28->childActive, 0, 0);
            }
        }
        *strc28->windowRegV = (I(strc28->qTop) * WIN_RANGE(1, 1)) + I(strc28->qHeight);
        *strc28->windowRegH = (I(strc28->qLeft) * WIN_RANGE(1, 1)) + I(strc28->qWidth);
    }
}

void CreditsSpotlight_TaskHold(void)
{
    CreditsSpotlightState *strc28 = TASK_PAYLOAD(gRunningTask);

    if (strc28->frameTimer <= 120) {
        strc28->frameTimer += 1;
        {
            s32 top = strc28->qTop;
            s32 height = Q(90);
            height -= top;
            height -= Q(gBgScrollShadow[1][1] - 80);
            strc28->qHeight = height;
            *strc28->windowRegV = (I(top) * WIN_RANGE(1, 1)) + I(strc28->qHeight);
            *strc28->windowRegH = (I(strc28->qLeft) * WIN_RANGE(1, 1)) + I(strc28->qWidth);
            if (strc28->frameTimer == 0x78) {
                *strc28->sceneStepRef = 12;
            }
        }
    }

    if (*strc28->sceneStepRef == 14) {
        gRunningTask->entryFn = CreditsSpotlight_TaskReset;
    }
}

void CreditsSpotlight_TaskReset(void)
{
    CreditsSpotlightState *strc28 = TASK_PAYLOAD(gRunningTask);
    s32 bottomEdge;
    s32 top;

    if (strc28->phase > 4) {
        gDisplayControl &= ~DISPCNT_WIN0_ON;
        strc28->qLeft = 0x5E00;
        strc28->qTop = 0;
        strc28->qWidth = ((Q(115) - strc28->qLeft)) * 2 + Q(2);
        strc28->qHeight = 0;
        gBlendRegs.ctrlBits = 0x3F7F;
        gBlendRegs.fadeAmount = 0;
        gBlendRegs.alphaWeights = 0x81F;
        gWindowRegs[4] = 0x3F3E;
    }

    top = strc28->qTop;
    bottomEdge = Q(90);
    strc28->qHeight = bottomEdge - top - Q(gBgScrollShadow[1][1] - 80);
    *strc28->windowRegV = (I(strc28->qTop) * WIN_RANGE(1, 1)) + I(strc28->qHeight);
    *strc28->windowRegH = (I(strc28->qLeft) * WIN_RANGE(1, 1)) + I(strc28->qWidth);
    gRunningTask->entryFn = CreditsSpotlight_TaskTrackWait;
}

void CreditsSpotlight_TaskTrackWait(void)
{
    CreditsSpotlightState *strc28 = TASK_PAYLOAD(gRunningTask);
    s32 height;
    s32 top;

    top = strc28->qTop;
    height = Q(90);
    height -= top;
    height -= ((gBgScrollShadow[1][1] - 0x50) << 8);
    strc28->qHeight = height;
    *strc28->windowRegV = (I(top) * WIN_RANGE(1, 1)) + (height >> 8);
    *strc28->windowRegH = (I(strc28->qLeft) * WIN_RANGE(1, 1)) + ((s32)strc28->qWidth >> 8);

    if (*strc28->sceneStepRef == 0xF) {
        strc28->phase = 0;
        strc28->frameTimer = 0;
        gRunningTask->entryFn = CreditsSpotlight_TaskPulse;
    }
}

void CreditsSpotlight_TaskPulse(void)
{
    CreditsSpotlightState *strc28 = TASK_PAYLOAD(gRunningTask);
    s32 unusedS32;
    s32 height;
    s32 top;
    u16 unusedWord;
    u8 unusedByte;

    CreditsSpotlight_StepRetract(strc28);

    strc28->frameTimer += 1;
    if ((strc28->frameTimer >= kCreditsSpotlightPulseFrames[strc28->phase]) && (strc28->childActive == 0)) {
        strc28->childActive = 1;
        if (LCG_NEXT_U32() & 2) {
            CreditsSpotlight_Create(strc28->sceneStepRef, &strc28->childActive, 0, 1);
        } else {
            CreditsSpotlight_Create(strc28->sceneStepRef, &strc28->childActive, 0, 0);
        }
        strc28->frameTimer = 0;
        strc28->phase += 1;
        if (strc28->phase == 8) {
            *strc28->sceneStepRef = 0x10;
            Tasks_Kill(gRunningTask);
            return;
        }
    }

    top = strc28->qTop;
    height = 0x5A00 - top;
    height -= ((gBgScrollShadow[1][1] - 0x50) << 8);
    strc28->qHeight = height;
    *strc28->windowRegV = ((top >> 8) * WIN_RANGE(1, 1)) + (height >> 8);
    *strc28->windowRegH = (((s32)strc28->qLeft >> 8) * WIN_RANGE(1, 1)) + ((s32)strc28->qWidth >> 8);
}

u8 *CreditsSpark_Create(u8 *sceneStepPtr, u8 *vram)
{
    u8 i;
    void *unusedPtr;
    TaskNode *t = Tasks_Spawn(CreditsSpark_TaskFlicker, sizeof(CreditsSparkState), 0x100, 0, CreditsSpark_OnDestroy);
    CreditsSparkState *strc8C = TASK_PAYLOAD(t);
    strc8C->sceneStepRef = sceneStepPtr;
    strc8C->qX = 0x7300;
    strc8C->qY = 0x1400;
    strc8C->frameTimer = 0;
    strc8C->windowSpawned = 0;
    {
        SpriteInstance *s = &strc8C->sprSpark;
        s->tiles = vram;
        vram += (kCreditsSparkAnims[0].tileCount * TILE_SIZE_4BPP);
        s->animId = kCreditsSparkAnims[0].animId;
        s->variant = kCreditsSparkAnims[0].variant;
        s->lastVariantId = -1;
        s->x = (s16)((s32)strc8C->qX >> 8);
        s->y = (s16)((s32)strc8C->qY >> 8);
        s->oamOrderBits = 0x280;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    for (i = 0; i < 2; i++) {
        SpriteInstance *s = &strc8C->sprFlashes[i];
        s->tiles = vram;
        vram += kCreditsSparkAnims[i + 1].tileCount * TILE_SIZE_4BPP;
        s->animId = kCreditsSparkAnims[i + 1].animId;
        s->variant = kCreditsSparkAnims[i + 1].variant;
        s->lastVariantId = -1;
        s->x = 0;
        s->y = 0;
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(10);
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 2;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    m4aSongNumStart(SFX_CREDITS_SCENE_A);

    if (gStageData.playerIndex != 0) {
        gStageData.creditsAsLinkGuest = 1;
    }

    MpLobby_ResetLink();
    SaveGame_LoadFromFlash();

    return vram;
}

void CreditsSpark_TaskFlicker(void)
{
    CreditsSparkState *strc8C = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s;
    s32 unusedA;
    s32 unusedB;
    s32 randValue;
    s32 unusedC;
    u8 *unusedPtr;
    u32 rand;
    s32 frame;

    strc8C->qY = (s32)(0x5D00 - ((gBgScrollShadow[1][1] - 0x50) << 8));

    s = &strc8C->sprSpark;
    s->x = I(strc8C->qX);
    s->y = I(strc8C->qY);
    SpriteAnim_Step(s);
    if (3 & strc8C->frameTimer) {
        SpriteDraw_Emit(s);
    }
    {
        AnimStepResult acmdRes = SpriteAnim_Step(&strc8C->sprFlashes[0]);
        if (acmdRes == ANIM_STEP_FINISHED) {
            strc8C->sprFlashes[0].qFrameTimer = 0;
            strc8C->sprFlashes[0].lastVariantId = -1;
        }
    }
    {
        AnimStepResult acmdRes = SpriteAnim_Step(&strc8C->sprFlashes[1]);
        if (acmdRes == ANIM_STEP_FINISHED) {
            strc8C->sprFlashes[1].qFrameTimer = 0;
            strc8C->sprFlashes[1].lastVariantId = -1;
        }
    }
    if (*strc8C->sceneStepRef == 0x10) {
        gRunningTask->entryFn = CreditsSpark_TaskUpdate;
        return;
    }
    strc8C->frameTimer += 1;
    if ((strc8C->windowSpawned == 0 && strc8C->frameTimer == 0xB4)) {
        strc8C->windowSpawned = 1;
        CreditsSpotlight_Create(strc8C->sceneStepRef, NULL, 1, 0);
    }
    rand = (((u32)LCG_NEXT_U32()));
    frame = strc8C->frameTimer;
    if (frame >= (u32)(((rand >> 8) & 0x1F) + 0xC4)) {
        SpriteInstance *s;
        randValue = LCG_NEXT_U32();
        s = &strc8C->sprFlashes[((u32)randValue >> 8) & 1];
        strc8C->frameTimer = 0xB5U;
        CreditsRiser_Create(s);
    }
}

void CreditsRoster_OnDestroy(TaskNode *t) { }

void CreditsRoster_TaskStartPose(void)
{
    CreditsRosterState *strc248 = TASK_PAYLOAD(gRunningTask);
    BgLayer_StreamAnimFrames(&strc248->bg);
    CreditsRoster_DrawGroupB(strc248);
    CreditsRoster_SetAnimAll(strc248, 2, 1);
    gRunningTask->entryFn = CreditsRoster_TaskWaitStep10;
}

void CreditsRoster_TaskWaitStep10(void)
{
    CreditsRosterState *strc248 = TASK_PAYLOAD(gRunningTask);
    BgLayer_StreamAnimFrames(&strc248->bg);
    if ((CreditsRoster_DrawGroupB(strc248) == 0) && (*strc248->sceneStepRef == 10)) {
        gRunningTask->entryFn = CreditsRoster_TaskWaitStep11;
    }
}

void CreditsRoster_TaskWaitStep11(void)
{
    CreditsRosterState *strc248 = TASK_PAYLOAD(gRunningTask);
    BgLayer_StreamAnimFrames(&strc248->bg);
    CreditsRoster_DrawGroupB(strc248);
    if (*strc248->sceneStepRef == 0xB) {
        strc248->frameTimer = 0;
        gRunningTask->entryFn = CreditsRoster_TaskScrollUp;
    }
}

void CreditsRoster_TaskScrollUp(void)
{
    CreditsRosterState *strc248 = TASK_PAYLOAD(gRunningTask);
    BgLayer_StreamAnimFrames(&strc248->bg);
    CreditsRoster_DrawGroupB(strc248);
    if ((CreditsRoster_ScrollUp(strc248) == 1) && (*strc248->sceneStepRef == 0xC)) {
        strc248->windowInitDone = 0;
        gRunningTask->entryFn = CreditsRoster_TaskFadeDark;
    }
}

void CreditsRoster_TaskScrollDown(void)
{
    CreditsRosterState *strc248 = TASK_PAYLOAD(gRunningTask);
    BgLayer_StreamAnimFrames(&strc248->bg);
    CreditsRoster_DrawGroupA(strc248);
    if (CreditsRoster_ScrollDown(strc248) == 1) {
        *strc248->sceneStepRef = 0xF;
        gRunningTask->entryFn = CreditsRoster_TaskWaitStep16;
    }
}

void CreditsRoster_TaskWaitStep16(void)
{
    CreditsRosterState *strc248 = TASK_PAYLOAD(gRunningTask);
    BgLayer_StreamAnimFrames(&strc248->bg);
    CreditsRoster_DrawGroupA(strc248);
    if (*strc248->sceneStepRef == 0x10) {
        gRunningTask->entryFn = CreditsRoster_TaskChooseExitPose;
    }
}

void CreditsRoster_TaskChooseExitPose(void)
{
    CreditsRosterState *strc248 = TASK_PAYLOAD(gRunningTask);
    u8 sceneStep;

    BgLayer_StreamAnimFrames(&strc248->bg);
    CreditsRoster_DrawGroupA(strc248);
    sceneStep = *strc248->sceneStepRef;
    if (sceneStep == 0x12) {
        CreditsRoster_SetAnimAll(strc248, 4, 1);
        gRunningTask->entryFn = CreditsRoster_TaskWaitStep21;
    } else if (sceneStep == 0x14) {
        CreditsRoster_SetAnimAllPalette(strc248, 0, 1);
        gRunningTask->entryFn = CreditsRoster_TaskWaitStep21;
    }
}

void CreditsRoster_TaskWaitStep21(void)
{
    CreditsRosterState *strc248 = TASK_PAYLOAD(gRunningTask);
    CreditsRoster_DrawGroupB(strc248);
    BgLayer_StreamAnimFrames(&strc248->bg);
    if (*strc248->sceneStepRef == 0x15) {
        gRunningTask->entryFn = CreditsRoster_TaskRunOff;
        return;
    }
    if (gBlendRegs.fadeAmount == 0x10) {
        Tasks_Kill(gRunningTask);
    }
}

void CreditsRoster_TaskInitTrueEnding(void)
{
    CreditsRosterState *strc248 = TASK_PAYLOAD(gRunningTask);
    gDisplayControl |= DISPCNT_BG1_ON;
    strc248->qScroll.x = Q(4);
    gBgScrollShadow[1][0] = 4;
    gBgScrollShadow[1][1] = I(strc248->qScroll.y) + DISPLAY_CENTER_Y;
    CreditsRoster_SetAnimAllPalette(strc248, 0, 0);
    gRunningTask->entryFn = CreditsRoster_TaskSwapPalette;
}

void CreditsPreCutscene_OnDestroy(TaskNode *t)
{
    CreditsPreCutsceneState *strc = TASK_PAYLOAD(t);
    EwramHeap_Release(strc->notificationText);
}

void CreditsPreCutscene_TaskInitNormal(void)
{
    CreditsPreCutsceneState *strc = TASK_PAYLOAD(gRunningTask);
    if (strc->subPhase == 0) {
        CreditsPreCutscene_InitPlayerSprites(strc);
        strc->subPhase += 1;
        return;
    }

    strc->vramCursor = CreditsAltar_Create(&strc->sceneStepRef, strc->vramCursor, &strc->qLeadX);
    strc->subPhase = 0;

    gRunningTask->entryFn = CreditsPreCutscene_TaskEnableWindow;
}

void CreditsPreCutscene_TaskSetPose(void)
{
    CreditsPreCutsceneState *strc150 = TASK_PAYLOAD(gRunningTask);
    CreditsPreCutscene_DrawPlayersB(strc150);
    CreditsPreCutscene_SetPlayerAnims(strc150, 5, 0);
    gRunningTask->entryFn = CreditsPreCutscene_TaskWaitPlayersDone;
}

void CreditsPreCutscene_TaskWaitPlayersDone(void)
{
    CreditsPreCutsceneState *strc150 = TASK_PAYLOAD(gRunningTask);
    if (CreditsPreCutscene_DrawPlayersA(strc150) == 0) {
        strc150->sceneStepRef = 10;
        strc150->vramCursor = CreditsSpark_Create(&strc150->sceneStepRef, strc150->vramCursor);
        gRunningTask->entryFn = CreditsPreCutscene_TaskWaitStep11;
    }
}

void CreditsPreCutscene_TaskHoldStep8(void)
{
    CreditsPreCutsceneState *strc150 = TASK_PAYLOAD(gRunningTask);

    CreditsPreCutscene_DrawPlayersA(strc150);

    if (strc150->frameTimer <= 0xB3) {
        strc150->frameTimer += 1;
        if (strc150->frameTimer == 0xB4) {
            strc150->sceneStepRef = 8;
        }
    }
    if (strc150->sceneStepRef == 9) {
        strc150->frameTimer = 0U;
        CreditsPreCutscene_SetPlayerAnims((CreditsPreCutsceneState *)strc150, 4, 1);
        gRunningTask->entryFn = CreditsPreCutscene_TaskSetPose;
    }
}

void CreditsPreCutscene_TaskWaitStep11(void)
{
    CreditsPreCutsceneState *strc150 = TASK_PAYLOAD(gRunningTask);
    CreditsPreCutscene_DrawPlayersA(strc150);
    if (strc150->sceneStepRef == 0xB) {
        gRunningTask->entryFn = CreditsPreCutscene_TaskFloatToStep13;
    }
}

void CreditsPreCutscene_TaskFloatToStep13(void)
{
    CreditsPreCutsceneState *strc150 = TASK_PAYLOAD(gRunningTask);
    s32 unusedValueA;
    s32 unusedValueB;

    CreditsPreCutscene_DrawPlayersA(strc150);

    if (strc150->sceneStepRef == 0xB) {
        // TODO: Can this be matched a bit more cleanly?
        s32 qUnk30 = strc150->qRiseOffset;
        strc150->qRiseOffset += Q(0.125);
        qUnk30 += Q(120.125);
        strc150->qLeadY = qUnk30 - Q(gBgScrollShadow[1][1] - 80);
        strc150->qPartnerY = strc150->qLeadY;
    }
    if (strc150->sceneStepRef == 0xD) {
        strc150->frameTimer = 0;
        strc150->subPhase = 0;
        strc150->vramCursor = CreditsFlyer_Create(strc150->vramCursor, -0x14, -0x5A, 0, &strc150->sceneStepRef);
        gRunningTask->entryFn = CreditsPreCutscene_TaskSpawnPropsB;
    }
}

void CreditsPreCutscene_TaskWaitFinish(void)
{
    CreditsPreCutsceneState *strc150 = TASK_PAYLOAD(gRunningTask);
    CreditsPreCutscene_DrawPlayersA(strc150);
    if (strc150->sceneStepRef == 0x16) {
        CreditsBackdrop_Create();
        Tasks_Kill(gRunningTask);
    }
}

void CreditsPreCutscene_TaskSettle(void)
{
    CreditsPreCutsceneState *strc150 = TASK_PAYLOAD(gRunningTask);

    CreditsPreCutscene_DrawPlayersB(strc150);
    if (strc150->sceneStepRef == 0xE) {
        strc150->qRiseOffset -= 0x40;
        if (strc150->qRiseOffset <= 0) {
            strc150->qRiseOffset = 0;
        }

        {
            s32 qUnk30 = strc150->qRiseOffset;
            qUnk30 += Q(120);
            strc150->qLeadY = qUnk30 - Q(gBgScrollShadow[1][1] - 80);
            strc150->qPartnerY = strc150->qLeadY;
        }
    }

    if (strc150->sceneStepRef == 0x10) {
        gRunningTask->entryFn = CreditsPreCutscene_TaskWaitStep18;
    }
}

void CreditsPreCutscene_TaskExitLeft(void)
{
    CreditsPreCutsceneState *strc150 = TASK_PAYLOAD(gRunningTask);

    NotificationText_Draw(strc150->notificationText);
    CreditsPreCutscene_ScrollPanelLeft(strc150);
    if (CreditsPreCutscene_ScrollLeadOffLeft(strc150) == 1) {
        strc150->frameTimer = 0;
        strc150->subPhase = 0;
        strc150->sceneStepRef = 0x15;
        CreditsPreCutscene_SetPlayerAnimsTrueEnding(strc150, 0xA, 1);
        gRunningTask->entryFn = CreditsPreCutscene_TaskRunOff;
        return;
    }
    CreditsPreCutscene_DrawPlayersBOffset(strc150);
}

void CreditsPreCutscene_TaskDescend(void)
{
    CreditsPreCutsceneState *strc150 = TASK_PAYLOAD(gRunningTask);
    u16 frameCount;

    CreditsPreCutscene_DisplayLead(strc150);
    frameCount = strc150->frameTimer;
    if ((u32)frameCount <= 0x77) {
        strc150->frameTimer = frameCount + 1;
        return;
    }
    if (CreditsPreCutscene_LowerLead(strc150) == 1) {
        strc150->frameTimer = 0;
        CreditsPreCutscene_LoadKnucklesAnim(strc150, 0xE, 0);
        gRunningTask->entryFn = CreditsPreCutscene_TaskHoldThenFade;
    }
}

void CreditsPreCutscene_TaskFadeOut(void)
{
    CreditsPreCutsceneState *strc150 = TASK_PAYLOAD(gRunningTask);

    CreditsPreCutscene_DisplayLead(strc150);

    if (gBlendRegs.fadeAmount < 0x10) {
        strc150->qFadeLevel += 0x20;
        gBlendRegs.fadeAmount = (u16)(strc150->qFadeLevel >> 8);
        return;
    }

    strc150->frameTimer += 1;
    if (strc150->frameTimer > 0xB4) {
        CreditsScrollBg_Create(1);
        Tasks_Kill(gRunningTask);
    }
}

bool32 CreditsPreCutscene_ScrollLeadOffLeft(CreditsPreCutsceneState *state)
{
    if (state->qLeadX > -Q(40)) {
        state->qLeadX -= Q(5);
        return 0;
    } else {
        return 1;
    }
}

bool32 CreditsPreCutscene_LowerLead(CreditsPreCutsceneState *strc150)
{
    s32 unusedValue;

    if (strc150->qLeadY < Q(121)) {
        strc150->qLeadY += Q(3);
        return 0;
    } else {
        strc150->qLeadY = Q(121);
        return 1;
    }
}

AnimStepResult CreditsPreCutscene_DisplayLead(CreditsPreCutsceneState *state)
{
    SpriteInstance *s = &state->sprLeadA;
    s->x = I(state->qLeadX);
    s->y = I(state->qLeadY);

    {
        AnimStepResult acmdRes = SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
        return acmdRes;
    }
}

void CreditsPreCutscene_ScrollPanelLeft(CreditsPreCutsceneState *panel)
{
    s16 scrollSpeed = 0;

    if (panel->qNoticePos.x > -Q(210)) {
        panel->qNoticePos.x -= Q(5);
        scrollSpeed = -5;
    }

    panel->notificationText->scrollSpeedX = scrollSpeed;
}

u8 *CreditsAltar_Create(u8 *sceneState, u8 *vram, s32 *qOffsetPtrs)
{
    TaskNode *t;
    CreditsAltarState *strc12C;

    if (*sceneState == 0x10) {
        t = Tasks_Spawn(CreditsAltar_TaskRise, sizeof(CreditsAltarState), 0x100, 0, CreditsAltar_OnDestroy);
    } else {
        t = Tasks_Spawn(CreditsAltar_TaskStart, sizeof(CreditsAltarState), 0x100, 0, CreditsAltar_OnDestroy);
    }
    strc12C = TASK_PAYLOAD(t);
    strc12C->sceneStepPtr = sceneState;
    strc12C->vramCursor = vram;
    strc12C->scrollColumns = 0;
    strc12C->reserved6 = 0;
    strc12C->reserved14 = 0;
    strc12C->qRiseOffset = 0;
    strc12C->reserved1C = &qOffsetPtrs[0];
    strc12C->reserved20 = &qOffsetPtrs[1];

    if (*sceneState == 0x10) {
        strc12C->qPos.x = Q(240);
    } else {
        strc12C->qPos.x = Q(160);
    }

    strc12C->qPos.y = Q(150);
    CreditsAltar_InitSprites(strc12C);
    CreditsAltar_InitBackground(strc12C);

    return strc12C->vramCursor;
}

void CreditsAltar_OnDestroy(TaskNode *t) { }

void CreditsAltar_TaskStart(void)
{
    CreditsAltarState *strc12C = TASK_PAYLOAD(gRunningTask);
    u16 animState[2] = { 0 };

    CreditsAltar_DrawRow(strc12C, (void *)&animState);
    gRunningTask->entryFn = CreditsAltar_TaskRun;
}

void CreditsAltar_TaskRun(void)
{
    CreditsAltarState *strc12C = TASK_PAYLOAD(gRunningTask);
    u16 animState[2] = { 0, 0 };
    u8 stepResult = CreditsAltar_DrawRow(strc12C, (void *)&animState);

    if (stepResult != 0) {
        CreditsAltar_DrawStrips(strc12C, (void *)&animState);
        if (stepResult == 2) {
            strc12C->reserved6 = 0;
            gRunningTask->entryFn = CreditsAltar_TaskHold;
            return;
        }
    }
    if ((u32)(u8)(*strc12C->sceneStepPtr - 1) <= 6) {
        CreditsAltar_AdvanceX(strc12C);
    }
}

void CreditsAltar_TaskHold(void)
{
    CreditsAltarState *strc12C = TASK_PAYLOAD(gRunningTask);
    u16 animState[2];
    u16 unusedValue;
    u16 unusedValue2;
    u8 *unusedValue3;

    memcpy(&animState, &kCreditsAltarStripOrigin, 4);
    CreditsAltar_DrawStrips(strc12C, (void *)&animState);

    if (*strc12C->sceneStepPtr > 7) {
        strc12C->reserved6 += 1;
        if (strc12C->reserved6 > 0x77) {
            strc12C->reserved6 = 0U;
            *strc12C->sceneStepPtr = 9;
            gRunningTask->entryFn = CreditsAltar_TaskWaitExit;
        }
    }
}

void CreditsAltar_TaskWaitExit(void)
{
    CreditsAltarState *strc12C = TASK_PAYLOAD(gRunningTask);
    u16 animState[2];
    memcpy(&animState, &kCreditsAltarStripOrigin, 4);

    CreditsAltar_DrawStrips(strc12C, (void *)&animState);
    if (*strc12C->sceneStepPtr == 0xB) {
        gRunningTask->entryFn = CreditsAltar_TaskRise;
    }
}

void CreditsAltar_AdvanceX(CreditsAltarState *strc12C)
{
    switch (*strc12C->sceneStepPtr - 1) {
        case 1:
            strc12C->qPos.x += 0x200;
            break;
        case 2:
            strc12C->qPos.x += 0x210;
            break;
        case 3:
            strc12C->qPos.x += 0x210;
            break;
        case 4:
            strc12C->qPos.x += 0x210;
            break;
        case 5:
            strc12C->qPos.x += 0x200;
            break;
        case 0:
        case 6:
            strc12C->qPos.x += 0x100;
            break;
    }
}

void CreditsSpotlight_OnDestroy(TaskNode *task) { }

bool32 CreditsSpotlight_StepCollapse(CreditsSpotlightState *strc28)
{
    if (strc28->qTop != 0) {
        strc28->qTop -= Q(5);
    } else {
        strc28->qHeight -= Q(5);
    }
    if (strc28->qTop < 0) {
        strc28->qTop = 0;
    }

    if (I(strc28->qTop + strc28->qHeight) <= 0) {
        return TRUE;
    }

    return FALSE;
}

bool32 CreditsSpotlight_StepExpand(CreditsSpotlightState *strc28)
{
    s32 unusedValue;

    if (strc28->qLeft <= 0x5E00) {
        strc28->qLeft = 0x5E00;
        return 1U;
    } else {
        strc28->qLeft -= 0x10;
        if (strc28->qLeft >= 0x5E00) {
            strc28->qWidth = ((0x7300 - strc28->qLeft) * 2) + 0x200;
            return 0U;
        } else {
            strc28->qLeft = 0x5E00;
            return 1U;
        }
    }
}

// TODO: Fake-matchcity!
bool32 CreditsSpotlight_StepDrop(CreditsSpotlightState *strc28)
{
#ifndef NON_MATCHING
    register s32 offset asm("r2") = strc28->qTop;
#else
    s32 offset = strc28->qTop;
#endif
    if (offset <= 0) {
        strc28->qTop = 0;
        return 1;
    } else {
        if (Q(gBgScrollShadow[1][1] - 80) > -90) {
            s32 nextOffset = offset - 0x10;
            s16 *scrollRegs = (s16 *)gBgScrollShadow;
#ifndef NON_MATCHING
            register s32 bgScrollY asm("r0");
            register s32 offsetReg asm("r2");
            asm("mov %2, #6\n"
                "ldrsh %0, [%1, %2]\n"
                : "=r"(bgScrollY)
                : "r"(scrollRegs), "r"(offsetReg));
#else
            s32 bgScrollY = gBgScrollShadow[1][1];
#endif
            bgScrollY = Q(bgScrollY - 80);
            nextOffset -= bgScrollY;
            strc28->qTop = nextOffset;
        } else {
#ifndef NON_MATCHING
            register s32 bgScrollY asm("r0");
            asm("mov %0, %1" : "=r"(bgScrollY) : "r"(offset));
#else
            s32 bgScrollY = offset;
#endif

            bgScrollY -= 0x40;
            strc28->qTop = bgScrollY;
        }
        if (strc28->qTop >= 0) {
            return 0;
        } else {
            strc28->qTop = 0;
            return 1;
        }
    }
}

bool32 CreditsSpotlight_StepRetract(CreditsSpotlightState *strc28)
{
    s32 curPos;
    s32 nextPos;

    curPos = strc28->qLeft;
    if ((curPos >= 0x7300) || (nextPos = curPos + 0x10, strc28->qLeft = nextPos, (nextPos > 0x72FF))) {
        strc28->qLeft = 0x7300;
        strc28->qWidth = 0;
        return 1;
    }
    strc28->qWidth = (s32)(((0x7300 - nextPos) * 2) + 0x200);
    return 0;
}

void CreditsSpark_OnDestroy(TaskNode *t) { }

void CreditsSpark_TaskUpdate(void)
{
    CreditsSparkState *strc8C = TASK_PAYLOAD(gRunningTask);
    s32 unusedValue;
    s32 unusedValue2;

    {
        if (SpriteAnim_Step(&strc8C->sprFlashes[0]) == ANIM_STEP_FINISHED) {
            strc8C->sprFlashes[0].qFrameTimer = 0;
            strc8C->sprFlashes[0].lastVariantId = -1;
        }
    }
    {
        if (SpriteAnim_Step(&strc8C->sprFlashes[1]) == ANIM_STEP_FINISHED) {
            strc8C->sprFlashes[1].qFrameTimer = 0;
            strc8C->sprFlashes[1].lastVariantId = -1;
        }
    }
    if (*strc8C->sceneStepRef == 0x11) {
        Tasks_Kill(gRunningTask);
    }
}

void CreditsRiser_Create(SpriteInstance *sprIn)
{
    s32 unusedValue;
    CreditsRiserState *strc14;
    u32 rand0, rand;

    TaskNode *t = Tasks_Spawn(CreditsRiser_TaskRise, sizeof(CreditsRiserState), 0x100, 0, CreditsRiser_OnDestroy);
    strc14 = TASK_PAYLOAD(t);
    strc14->reserved0 = 0;
    strc14->reserved4 = 0;
    strc14->spr = sprIn;
    rand0 = gRngState;
    rand = LCG_NEXT_U32();
    strc14->qX = Q(((u32)rand >> 8) % 32u);
    strc14->qX += Q(95);
    strc14->qY = 0x4600;
}

void CreditsRiser_OnDestroy(TaskNode *t) { }

void CreditsRiser_TaskRise(void)
{
    CreditsRiserState *floater = TASK_PAYLOAD(gRunningTask);

    {
        SpriteInstance *s = floater->spr;
        s->x = I(floater->qX);
        s->y = I(floater->qY);
        s->y += (80 - gBgScrollShadow[1][1]);
        SpriteDraw_Emit(s);
    }

    floater->qY -= Q(1);
    if (floater->qY < -Q(20)) {
        Tasks_Kill(gRunningTask);
    }
}

// TODO: Fake-match!
void CreditsScrollBg_Create(u8 slideIndex)
{
    BgLayerState *bg;
    TaskNode *t;
    u8 unusedValue;
    u8 tilemapIndex;
#ifndef NON_MATCHING
    register CreditsScrollBgState *strc90 asm("r4");
#else
    CreditsScrollBgState *strc90;
#endif

    gDisplayControl = DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP | DISPCNT_MODE_0;
    if (slideIndex == 0) {
        t = Tasks_Spawn(CreditsScrollBg_TaskFadeInFirst, sizeof(CreditsScrollBgState), 0x100, 0, CreditsScrollBg_OnDestroy);
        m4aMPlayAllStop();
    } else {
        t = Tasks_Spawn(CreditsScrollBg_TaskFadeIn, sizeof(CreditsScrollBgState), 0x100, 0, CreditsScrollBg_OnDestroy);
    }
#ifndef NON_MATCHING
    {
        register u32 data asm("r0") = t->data;
        register u32 iwramBase asm("r1") = IWRAM_START;
        asm("add %0, %1, %2" : "=r"(strc90) : "r"(data), "r"(iwramBase));
    }
#else
    strc90 = TASK_PAYLOAD(t);
#endif
    strc90->tilemapOffset = 0;
    strc90->initDone = 0;
    strc90->qFadeLevel = 0;
    strc90->frameTimer = 0;
    strc90->exitStep = 0;

    if (slideIndex != 0) {
        if (slideIndex >= 11) {
            strc90->exitStep = 11;
        } else if (slideIndex == 1 || slideIndex == 2 || slideIndex == 3 || slideIndex == 4 || slideIndex == 5 || slideIndex == 6) {
            strc90->exitStep = 10;
        }
    }

    strc90->section = slideIndex;
    strc90->qScrollX = 0;
    strc90->reservedC = 0;
    gBgFillTiles[0] = 0;
    gBgFillRects[0][0] = 0;
    gBgFillRects[0][1] = 0;
    gBgFillRects[0][2] = 0xFF;
    gBgFillRects[0][3] = 0x40;
    gBgControlRegs[0] = 0x4000 | 0x1C81;
    gBgScrollShadow[0][0] = 0;
    gBgScrollShadow[0][1] = 0;

    bg = &strc90->bg;
    tilemapIndex = kCreditsScrollBgIndices[strc90->section + strc90->tilemapOffset];
    if (strc90->exitStep == 0xB) {
        tilemapIndex = 11;
    }
    bg->tileGfx.dstAddr = BG_CHAR_ADDR(0);
    bg->tileGfx.animId = 0;
    bg->vramMap = BG_SCREEN_ADDR(28);
    bg->reserved18 = 0;
    bg->reserved1A = 0;
    bg->mapAssetId = kCreditsScrollBgTilemaps[tilemapIndex];
    bg->srcTileX = 0;
    bg->srcTileY = 0;
    bg->destTileX = 0;
    bg->destTileY = 0;
    bg->viewTilesX = 64;
    bg->viewTilesY = 32;
#ifndef NON_MATCHING
    {
        u8 *urgh = (u8 *)strc90;
        urgh += offsetof(CreditsScrollBgState, bg.paletteOffset);
        asm("" ::"r"(strc90));
        *urgh = 0;
    }
#else
    bg->paletteOffset = 0;
#endif
    bg->flags = 4;
    BgLayer_RenderTilemap(bg);
}

void CreditsScrollBg_TaskFadeInFirst()
{
    CreditsScrollBgState *strc90 = TASK_PAYLOAD(gRunningTask);
    u16 unusedValue;

    if (strc90->initDone == 0) {
        gDisplayControl |= DISPCNT_WIN1_ON;
        gWindowRegs[WINREG_WIN1H] = WIN_RANGE(0, DISPLAY_WIDTH);
        gWindowRegs[WINREG_WIN1V] = WIN_RANGE(0, DISPLAY_HEIGHT);
        if (strc90->exitStep <= 2) {
            gWindowRegs[4] = 0x2100;
        } else {
            gWindowRegs[4] = 0x3FFF;
        }
        gWindowRegs[5] |= 0x1F;
        gBlendRegs.ctrlBits = 0x3FBF;
        gBlendRegs.fadeAmount = 0x10;
        strc90->qFadeLevel = 0x1000U;
        strc90->initDone = 1;
    }
    if (gBlendRegs.fadeAmount != 0) {
        gBlendRegs.fadeAmount = (u16)((u16)strc90->qFadeLevel >> 8);
        if (strc90->exitStep == 0) {
            strc90->qFadeLevel -= 0x40;
            return;
        }
        strc90->qFadeLevel -= Q(1);
        return;
    }
    gBlendRegs.fadeAmount = gBlendRegs.fadeAmount;
    strc90->exitStep += 1;
    gRunningTask->entryFn = CreditsScrollBg_TaskFadeOut;
}

void CreditsScrollBg_TaskFadeOut(void)
{
    CreditsScrollBgState *strc90 = TASK_PAYLOAD(gRunningTask);
    u16 unusedValue;
    u16 unusedValue2;
    u32 holdFrames;
    u8 unusedValue3;
    u8 unusedValue4;
    u8 unusedValue5;
    u8 stepIndex;
    u8 unusedValue6;
    u8 slideBase;

    if (strc90->initDone != 0) {
        gDisplayControl |= DISPCNT_WIN1_ON;
        gWindowRegs[WINREG_WIN1H] = WIN_RANGE(0, DISPLAY_WIDTH);
        gWindowRegs[WINREG_WIN1V] = WIN_RANGE(0, DISPLAY_HEIGHT);
        if ((u32)strc90->exitStep <= 2) {
            gWindowRegs[4] = 0x2100;
        } else {
            gWindowRegs[4] = 0x3FFF;
        }
        gWindowRegs[5] |= 0x1F;
        gBlendRegs.ctrlBits = 0x3FFF;
        strc90->qFadeLevel = 0;
        strc90->initDone = 0;
    }
    if (gBlendRegs.fadeAmount < 0x10) {
        gBlendRegs.fadeAmount = (u16)((u16)strc90->qFadeLevel >> 8);
        if (strc90->section == 0) {
            strc90->qFadeLevel += 0x40;
            return;
        }
        strc90->qFadeLevel += 0x100;
        return;
    }
    if (strc90->section == 0) {
        stepIndex = strc90->exitStep;
        holdFrames = 0x3C;
        if (stepIndex == 1) {
            holdFrames = 0x78;
        }
        if (strc90->frameTimer < holdFrames) {
            strc90->frameTimer += 1;
            return;
        }
        if (stepIndex == 1) {
            gDisplayControl |= DISPCNT_BG0_ON;
            strc90->exitStep += 1;
            m4aSongNumStart(BGM_ENDING_A_COPY);
            CreditsWipe_Create();
            gRunningTask->entryFn = CreditsScrollBg_TaskFadeIn;
            return;
        }
    }

    if (strc90->section > 0xB) {
        slideBase = strc90->section - 11;
    } else {
        slideBase = strc90->section;
    }

    if (strc90->tilemapOffset < kCreditsScrollBgSectionLengths[slideBase]) {
        BgLayerState *bg = &strc90->bg;
        strc90->exitStep += 1;
        strc90->tilemapOffset += 1;
        bg->tileGfx.dstAddr = BG_CHAR_ADDR(0);
        bg->tileGfx.animId = 0;
        bg->vramMap = BG_SCREEN_ADDR(28);
        bg->reserved18 = 0;
        bg->reserved1A = 0;
        bg->mapAssetId = kCreditsScrollBgTilemaps[strc90->section + strc90->tilemapOffset];
        bg->srcTileX = 0;
        bg->srcTileY = 0;
        bg->destTileX = 0;
        bg->destTileY = 0;
        bg->viewTilesX = 0x20;
        bg->viewTilesY = 0x20;
        bg->paletteOffset = 0;
        bg->flags = 4;
        BgLayer_RenderTilemap(bg);
        strc90->frameTimer = 0;
        gRunningTask->entryFn = CreditsScrollBg_TaskFadeIn;
        return;
    }

    if (strc90->section > 0xB) {
        strc90->section -= 0xB;
    }

    if (strc90->section == 0) {
        CreditsPreCutscene_Create(1);
    } else if (strc90->section == 1 || strc90->section == 2 || strc90->section == 3 || strc90->section == 4 || strc90->section == 5) {
        CreditsStageWarp_Create((u8)(strc90->section + 11));
    }

    Tasks_Kill(gRunningTask);
}

void CreditsScrollBg_TaskFadeIn(void)
{
    CreditsScrollBgState *strc90 = TASK_PAYLOAD(gRunningTask);
    u16 unusedValue;

    if (strc90->initDone == 0) {
        gDisplayControl |= 0x4000;
        gWindowRegs[WINREG_WIN1H] = WIN_RANGE(0, DISPLAY_WIDTH);
        gWindowRegs[WINREG_WIN1V] = WIN_RANGE(0, DISPLAY_HEIGHT);

        if ((strc90->section == 0) && ((u32)strc90->exitStep < 3)) {
            gWindowRegs[4] = 0x2100;
        } else {
            gDisplayControl |= 0x100;
            gWindowRegs[4] = 0x3FFF;
        }
        gWindowRegs[5] |= 0x1F;
        gBlendRegs.ctrlBits = 0x3FFF;
        gBlendRegs.fadeAmount = 0x10;
        strc90->qFadeLevel = Q(16);
        strc90->initDone = 1;
    }
    if (gBlendRegs.fadeAmount != 0) {
        gBlendRegs.fadeAmount = (u16)((u16)strc90->qFadeLevel >> 8);
        if (strc90->section == 0 && strc90->exitStep == 0) {
            strc90->qFadeLevel -= Q(16. / 256.);
            return;
        }
        if (strc90->section == 0) {
            strc90->qFadeLevel -= Q(0.25);
            return;
        }
        strc90->qFadeLevel -= Q(1);
        return;
    }
    gBlendRegs.fadeAmount = gBlendRegs.fadeAmount;
    if (strc90->section == 6) {
        strc90->frameTimer = 300;
    }
    gRunningTask->entryFn = CreditsScrollBg_TaskHold;
}

void CreditsScrollBg_TaskHold(void)
{
    u16 unusedValue;
    u32 holdFrames;
    u8 unusedValue2;
    CreditsScrollBgState *strc90 = TASK_PAYLOAD(gRunningTask);

    switch (strc90->exitStep) { /* irregular */
        case 2:
            holdFrames = 0x168;
            break;
        case 10:
            holdFrames = 0x12C;
            break;
        case 11:
            holdFrames = 0x258;
            break;
        default:
            holdFrames = 0xB4;
            break;
    }

    if (++strc90->frameTimer >= holdFrames) {
        strc90->frameTimer = 0U;
        if (strc90->section == 6) {
            gRunningTask->entryFn = CreditsScrollBg_TaskScrollOut;
        } else {
            strc90->frameTimer = 0U;
            gRunningTask->entryFn = CreditsScrollBg_TaskFadeOut;
        }
    }
}

void CreditsScrollBg_TaskScrollOut(void)
{
    CreditsScrollBgState *strc90 = TASK_PAYLOAD(gRunningTask);
    s32 unusedValue;
    s32 unusedValue2;
    u16 unusedValue3;

    if (++strc90->frameTimer >= 60) {
        strc90->qScrollX += 0x100;

        gBgScrollShadow[0][0] = I(strc90->qScrollX);
        if (gBgScrollShadow[0][0] >= 120) {
            gBgScrollShadow[0][0] = 120;

            strc90->frameTimer += 1;
            if (strc90->frameTimer >= 120) {
                CreditsPaletteFade_Create(1);
                Tasks_Kill(gRunningTask);
            }
        }
    }
}

void CreditsBackdrop_Create(void)
{
    CreditsBackdropState *strc48A;
    BgLayerState *bg;

    gDisplayControl = 0x1140;
    strc48A = TASK_PAYLOAD(Tasks_Spawn(CreditsBackdrop_TaskFadeIn, sizeof(CreditsBackdropState), 0x100, 0, CreditsBackdrop_OnDestroy));
    strc48A->initDone = 0;
    strc48A->blendYLevel = Q(0);
    strc48A->frameTimer = 0;
    gBgControlRegs[0] = BGCNT_SCREENBASE(22) | 0x81;
    gBgScrollShadow[0][0] = 0;
    gBgScrollShadow[0][1] = 0;
    {
        BgLayerState *bg = &strc48A->bg;
        bg->tileGfx.dstAddr = BG_CHAR_ADDR(0);
        bg->tileGfx.animId = 0;
        bg->vramMap = BG_SCREEN_ADDR(22);
        bg->reserved18 = 0;
        bg->reserved1A = 0;
        bg->mapAssetId = TILEMAP_CREDITS_BG_A;
        bg->srcTileX = 0;
        bg->srcTileY = 0;
        bg->destTileX = 0;
        bg->destTileY = 0;
        bg->viewTilesX = 0x20;
        bg->viewTilesY = 0x20;
        bg->paletteOffset = 0;
        bg->flags = 4;
        BgLayer_RenderTilemap(bg);
    }
}

void CreditsBackdrop_TaskFadeIn(void)
{
    CreditsBackdropState *strc48_A = TASK_PAYLOAD(gRunningTask);

    if (strc48_A->initDone == 0) {
        gDisplayControl |= DISPCNT_WIN0_ON;
        gWindowRegs[WINREG_WIN0H] = WIN_RANGE(0, DISPLAY_WIDTH);
        gWindowRegs[WINREG_WIN0V] = WIN_RANGE(0, DISPLAY_HEIGHT);
        gWindowRegs[4] |= 0x3F;
        gWindowRegs[5] |= 0x1F;
        gBlendRegs.ctrlBits = 0x3FBF;
        gBlendRegs.fadeAmount = 0x10;
        strc48_A->blendYLevel = Q(0x10);
        strc48_A->initDone = 1U;
    }

    if (strc48_A->frameTimer < 120) {
        strc48_A->frameTimer += 1;
        return;
    }
    if (gBlendRegs.fadeAmount != 0) {
        gBlendRegs.fadeAmount = I(strc48_A->blendYLevel);
        strc48_A->blendYLevel -= 0x20;
        return;
    }
    strc48_A->frameTimer = gBlendRegs.fadeAmount;
    gBlendRegs.fadeAmount = strc48_A->frameTimer;
    gRunningTask->entryFn = CreditsBackdrop_TaskHold;
}

void UNUSED CreditsBackdrop_TaskFadeToTitle(void)
{
    CreditsBackdropState *strc48_A = TASK_PAYLOAD(gRunningTask);
    if (strc48_A->initDone != 0) {
        gDisplayControl |= DISPCNT_WIN0_ON;
        gWindowRegs[WINREG_WIN0H] = WIN_RANGE(0, DISPLAY_WIDTH);
        gWindowRegs[WINREG_WIN0V] = WIN_RANGE(0, DISPLAY_HEIGHT);
        gWindowRegs[4] |= 0x3F;
        gWindowRegs[5] |= 0x1F;
        gBlendRegs.ctrlBits = 0x3FFF;
        strc48_A->blendYLevel = 0U;
        strc48_A->initDone = 0U;
    }

    if (gBlendRegs.fadeAmount < 0x10) {
        gBlendRegs.fadeAmount = I(strc48_A->blendYLevel);
        strc48_A->blendYLevel += Q(1);
    } else {
        gBlendRegs.fadeAmount = 0x10;
        TitleScreen_Create(1);
        Tasks_Kill(gRunningTask);
        return;
    }
}

void CreditsWipe_Create(void)
{
    TaskNode *t = Tasks_Spawn(CreditsWipe_TaskAnimate, sizeof(CreditsWipeState), 0x100, 0, CreditsWipe_OnDestroy);
    CreditsWipeState *strcC = TASK_PAYLOAD(t);
    strcC->index = 0;
    strcC->reserved2 = 0;
    strcC->qWinTop = 0;
    strcC->qWinExtent = 0xA000;

    gDisplayControl |= DISPCNT_WIN0_ON;
    gWindowRegs[WINREG_WIN0H] = WIN_RANGE(0, DISPLAY_WIDTH);
    gWindowRegs[WINREG_WIN0V] = WIN_RANGE(0, DISPLAY_HEIGHT);
    gWindowRegs[WINREG_WININ] = 0x2100;
    gWindowRegs[WINREG_WINOUT] |= 0x1F;
    gWindowRegs[WINREG_WIN0V] = (I(strcC->qWinTop) * WIN_RANGE(1, 1)) + I(strcC->qWinExtent);
}

void CreditsWipe_TaskAnimate(void)
{
    CreditsWipeState *strcC = TASK_PAYLOAD(gRunningTask);

    if (strcC->qWinExtent > Q(kCreditsWipeTargets[strcC->index])) {
        strcC->qWinExtent -= kCreditsWipeSpeeds[strcC->index];
        if (strcC->qWinExtent <= Q(kCreditsWipeTargets[strcC->index])) {
            strcC->index += 1;
            if (strcC->qWinExtent <= 0 || strcC->qWinExtent >= 0xA000) {
                strcC->qWinExtent = 0;
                if (gStageData.playerIndex != 0) {
                    gStageData.creditsAsLinkGuest = 1;
                }
                MpLobby_ResetLink();
                SaveGame_LoadFromFlash();
                Tasks_Kill(gRunningTask);
                return;
            }
        }
    } else {
        strcC->qWinExtent += kCreditsWipeSpeeds[strcC->index];
        if (strcC->qWinExtent >= Q(kCreditsWipeTargets[strcC->index])) {
            strcC->index += 1;
        }
    }

    if (strcC->index > 6) {
        strcC->index = 6;
    }

    gWindowRegs[WINREG_WIN0V] = (I(strcC->qWinTop) * WIN_RANGE(1, 1)) + I(strcC->qWinExtent);
}

void CreditsGemerlCream_Create(void)
{
    s32 unusedValue;
    CreditsGemerlCreamState *strc6C;

    strc6C = TASK_PAYLOAD(Tasks_Spawn(CreditsGemerlCream_TaskFadeIn, sizeof(CreditsGemerlCreamState), 0x100, 0, CreditsGemerlCream_OnDestroy));
    strc6C->vramCursor = OBJ_VRAM0;
    strc6C->reserved0 = 0;
    strc6C->frameTimer = 0;
    strc6C->qCreamX = -Q(100);
    strc6C->qCreamY = +Q(110);
    strc6C->qGemerlX = -Q(50);
    strc6C->qGemerlY = +Q(110);

    DmaFill32(3, 0, BG_CHAR_ADDR_FROM_BGCNT(2), 0x40);

    gBgFillTiles[0] = 0;
    gBgFillRects[0][0] = 0;
    gBgFillRects[0][1] = 0;
    gBgFillRects[0][2] = -1;
    gBgFillRects[0][3] = 0x40;
    gBgFillTiles[1] = 0;
    gBgFillRects[1][0] = 0;
    gBgFillRects[1][1] = 0;
    gBgFillRects[1][2] = -1;
    gBgFillRects[1][3] = 0x40;
    gBgFillTiles[2] = 0;
    gBgFillRects[2][0] = 0;
    gBgFillRects[2][1] = 0;
    gBgFillRects[2][2] = -1;
    gBgFillRects[2][3] = 0x40;

    gBgPaletteShadow[0] = PaletteFilter_MapColor(0);
    gCoreFlags |= SYS_FLAG_BG_PAL_DIRTY;

    CreditsGemerlCream_InitSprites(strc6C);
}

void CreditsGemerlCream_InitSprites(CreditsGemerlCreamState *strc6C)
{
    {
        SpriteInstance *s = &strc6C->gemerl;
        s->tiles = strc6C->vramCursor;
        strc6C->vramCursor += 30 * TILE_SIZE_4BPP;
        s->animId = kCreditsEndingGemerlPlayTileLoads[0].animId;
        s->variant = kCreditsEndingGemerlPlayTileLoads[0].variant;
        s->lastVariantId = -1;
        s->x = I(strc6C->qGemerlX);
        s->y = I(strc6C->qGemerlY);
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0x1400;
        s->hitboxSlots[0].index = -1;
        SpriteAnim_Step(s);
    }

    {
        SpriteInstance *s = &strc6C->sprCream;
        s->tiles = strc6C->vramCursor;
        strc6C->vramCursor += 25 * TILE_SIZE_4BPP;
        s->animId = kCreditsEndingCreamPlayTileLoads[0].animId;
        s->variant = kCreditsEndingCreamPlayTileLoads[0].variant;
        s->lastVariantId = -1;
        s->x = I(strc6C->qGemerlX);
        s->y = I(strc6C->qGemerlY);
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0x1400;
        s->hitboxSlots[0].index = -1;
        SpriteAnim_Step(s);
    }
}

void CreditsGemerlCream_TaskFadeIn(void)
{
    CreditsGemerlCreamState *strc6C = TASK_PAYLOAD(gRunningTask);

    if (strc6C->frameTimer < 240) {
        strc6C->frameTimer += 1;
        return;
    }
    if (strc6C->stepDone != 0) {
        gDisplayControl |= DISPCNT_WIN0_ON;
        gWindowRegs[WINREG_WIN0H] = WIN_RANGE(0, DISPLAY_WIDTH);
        gWindowRegs[WINREG_WIN0V] = WIN_RANGE(0, DISPLAY_HEIGHT);
        gWindowRegs[4] |= 0x3F;
        gWindowRegs[5] |= 0x1F;
        gBlendRegs.ctrlBits = 0x3FFF;
        gBlendRegs.fadeAmount = 0x10;
        strc6C->qFadeLevel = 0x1000;
        strc6C->stepDone = 0;
    }
    CreditsGemerlCream_DrawSprites(strc6C);

    if (gBlendRegs.fadeAmount != 0) {
        gBlendRegs.fadeAmount = I(strc6C->qFadeLevel);
        strc6C->qFadeLevel -= Q(1);
    } else {
        strc6C->frameTimer = gBlendRegs.fadeAmount;
        gBlendRegs.fadeAmount = strc6C->frameTimer;
        gRunningTask->entryFn = CreditsGemerlCream_TaskEnter;
    }
}

void CreditsGemerlCream_TaskEnter(void)
{
    u8 arrivedCount = 0;
    CreditsGemerlCreamState *strc6C = TASK_PAYLOAD(gRunningTask);

    if (CreditsGemerlCream_StepCreamEnter(strc6C) == 1) {
        arrivedCount += 1;
    }

    if (CreditsGemerlCream_StepGemerlEnter(strc6C) == 1) {
        arrivedCount += 1;
    }

    if (arrivedCount == 2) {
        {
            SpriteInstance *s = &strc6C->gemerl;
            s->animId = kCreditsEndingGemerlPlayTileLoads[1].animId;
            s->variant = kCreditsEndingGemerlPlayTileLoads[1].variant;
            s->lastVariantId = -1;
            SpriteAnim_Step(s);
        }

        {
            SpriteInstance *s = &strc6C->sprCream;
            s->animId = kCreditsEndingCreamPlayTileLoads[1].animId;
            s->variant = kCreditsEndingCreamPlayTileLoads[1].variant;
            s->lastVariantId = -1;
            SpriteAnim_Step(s);
        }

        strc6C->frameTimer = 0;
        m4aSongNumStart(SFX_CREDITS_SCENE_D);
        gRunningTask->entryFn = CreditsGemerlCream_TaskMoveGemerl;
    } else {
        CreditsGemerlCream_DrawSprites(strc6C);
    }
}

void CreditsGemerlCream_TaskMoveGemerl(void)
{
    CreditsGemerlCreamState *strc6C = TASK_PAYLOAD(gRunningTask);

    strc6C->frameTimer++;
    if ((strc6C->frameTimer > 240) && (CreditsGemerlCream_StepGemerlReturn(strc6C) == 1)) {
        {
            SpriteInstance *s = &strc6C->gemerl;
            s->animId = kCreditsEndingGemerlPlayTileLoads[2].animId;
            s->variant = kCreditsEndingGemerlPlayTileLoads[2].variant;
            s->lastVariantId = -1;
            SpriteAnim_Step(s);
        }

        {
            SpriteInstance *s = &strc6C->sprCream;
            s->animId = kCreditsEndingCreamPlayTileLoads[2].animId;
            s->variant = kCreditsEndingCreamPlayTileLoads[2].variant;
            s->lastVariantId = -1;
            SpriteAnim_Step(s);
        }

        strc6C->frameTimer = 0;
        gRunningTask->entryFn = CreditsGemerlCream_TaskHoldPose;
    } else {
        CreditsGemerlCream_DrawSprites(strc6C);
    }
}

void CreditsGemerlCream_TaskHoldPose(void)
{
    CreditsGemerlCreamState *strc6C = TASK_PAYLOAD(gRunningTask);

    CreditsGemerlCream_DrawSprites(strc6C);

    strc6C->frameTimer += 1;
    if (strc6C->frameTimer > 0xB4) {
        {
            SpriteInstance *s = &strc6C->gemerl;
            s->animId = kCreditsEndingGemerlPlayTileLoads[3].animId;
            s->variant = kCreditsEndingGemerlPlayTileLoads[3].variant;
            s->lastVariantId = -1;
            SpriteAnim_Step(s);
        }
        {
            SpriteInstance *s = &strc6C->sprCream;
            s->animId = kCreditsEndingCreamPlayTileLoads[3].animId;
            s->variant = kCreditsEndingCreamPlayTileLoads[3].variant;
            s->lastVariantId = -1;
            SpriteAnim_Step(s);
        }
        gRunningTask->entryFn = CreditsGemerlCream_TaskPlayPose;
    }
}

void CreditsGemerlCream_TaskPlayPose(void)
{
    CreditsGemerlCreamState *strc6C = TASK_PAYLOAD(gRunningTask);

    if (CreditsGemerlCream_DrawSprites(strc6C) == ANIM_STEP_FINISHED) {
        {
            SpriteInstance *s = &strc6C->gemerl;
            s->animId = kCreditsEndingGemerlPlayTileLoads[4].animId;
            s->variant = kCreditsEndingGemerlPlayTileLoads[4].variant;
            s->lastVariantId = -1;
            SpriteAnim_Step(s);
        }

        {
            SpriteInstance *s = &strc6C->sprCream;
            s->animId = kCreditsEndingCreamPlayTileLoads[4].animId;
            s->variant = kCreditsEndingCreamPlayTileLoads[4].variant;
            s->lastVariantId = -1;
            SpriteAnim_Step(s);
        }

        strc6C->frameTimer = 0;
        gRunningTask->entryFn = CreditsGemerlCream_TaskExit;
    }
}

void CreditsPaletteFade_TaskPrepare(void)
{
    CreditsPaletteFadeState *strcE04 = TASK_PAYLOAD(gRunningTask);
    ColorBits paletteSP[2][16 * PAL_BANK_COLORS];
    u16 i;

    if (strcE04->variant != 0) {
        CpuFastCopy(kCreditsPaletteSetAFirst, paletteSP[0], sizeof(paletteSP[0]));
        CpuFastCopy(kCreditsPaletteSetASecond, paletteSP[1], sizeof(paletteSP[1]));
    } else {
        CpuFastCopy(kCreditsPaletteSetBFirst, paletteSP[0], sizeof(paletteSP[0]));
        CpuFastCopy(kCreditsPaletteSetBSecond, paletteSP[1], sizeof(paletteSP[1]));
    }

    for (i = 0; i < ARRAY_COUNT(strcE04->fadeDeltas); i++) {
        strcE04->fadeDeltas[i][CHANNEL_INDEX_RED] = (COLOR_UNPACK_RED_SHIFT_FIRST(paletteSP[1][i]) - COLOR_UNPACK_RED_SHIFT_FIRST(paletteSP[0][i])) << 4;
        strcE04->fadeDeltas[i][CHANNEL_INDEX_GREEN] = (COLOR_UNPACK_GREEN_SHIFT_FIRST(paletteSP[1][i]) - COLOR_UNPACK_GREEN_SHIFT_FIRST(paletteSP[0][i])) << 4;
        strcE04->fadeDeltas[i][CHANNEL_INDEX_BLUE] = (COLOR_UNPACK_BLUE_SHIFT_FIRST(paletteSP[1][i]) - COLOR_UNPACK_BLUE_SHIFT_FIRST(paletteSP[0][i])) << 4;
    }

    gRunningTask->entryFn = CreditsPaletteFade_TaskStep;
}

void CreditsPaletteFade_TaskStep(void)
{
    CreditsPaletteFadeState *strcE04 = TASK_PAYLOAD(gRunningTask);
    ColorBits paletteSP[2][16 * PAL_BANK_COLORS];
    u16 i;

    if (strcE04->variant != 0) {
        CpuFastCopy(kCreditsPaletteSetAFirst, paletteSP[0], sizeof(paletteSP[0]));
        CpuFastCopy(kCreditsPaletteSetASecond, paletteSP[1], sizeof(paletteSP[1]));
    } else {
        CpuFastCopy(kCreditsPaletteSetBFirst, paletteSP[0], sizeof(paletteSP[0]));
        CpuFastCopy(kCreditsPaletteSetBSecond, paletteSP[1], sizeof(paletteSP[1]));
    }

    if (++strcE04->stepDelay < 11) {
        return;
    }
    if (strcE04->fadeStep == 0x10) {
        TASKS_DESTROY_EVERY();
        BG_UPDATE_QUEUE_STALL();
        gBgSpriteListCount = 0;
        VRAM_COPY_QUEUE_STALL();
        CreditsNameRoll_Create(strcE04->variant);
        return;
    }

    for (i = 0; i < ARRAY_COUNT(strcE04->fadeDeltas); i++) {
        u8 rgb[3] = { 0 };
        rgb[CHANNEL_INDEX_RED] = ((COLOR_UNPACK_RED_SHIFT_FIRST(strcE04->srcPalette[i]) << 8) + (strcE04->fadeDeltas[i][CHANNEL_INDEX_RED] * strcE04->fadeStep)) >> 8;
        rgb[CHANNEL_INDEX_GREEN] = ((COLOR_UNPACK_GREEN_SHIFT_FIRST(strcE04->srcPalette[i]) << 8) + (strcE04->fadeDeltas[i][CHANNEL_INDEX_GREEN] * strcE04->fadeStep)) >> 8;
        rgb[CHANNEL_INDEX_BLUE] = ((COLOR_UNPACK_BLUE_SHIFT_FIRST(strcE04->srcPalette[i]) << 8) + (strcE04->fadeDeltas[i][CHANNEL_INDEX_BLUE] * strcE04->fadeStep)) >> 8;
        gBgPaletteShadow[i] = PaletteFilter_MapColor(((rgb[0] << COLOR_RED_SHIFT) | (rgb[1] << COLOR_GREEN_SHIFT) | (rgb[2] << COLOR_BLUE_SHIFT)));
    }

    gCoreFlags |= SYS_FLAG_BG_PAL_DIRTY;

    strcE04->stepDelay = 0;
    strcE04->fadeStep += 1;
}

// NOTE: This is probably for the in-between gameplay scenes in the credits!
void CreditsStageWarp_TaskWarp(void)
{
    CreditsStageWarpState *strc48_B = TASK_PAYLOAD(gRunningTask);

    gStageData.playerIndex = 0;
    ACTIVE_PLAY_MODE = GAME_MODE_CREDITS_DEMO;
    gStageData.act = kCreditsStageWarps[strc48_B->stageChoice][1];
    ACTIVE_LEVEL_ID = kCreditsStageWarps[strc48_B->stageChoice][0];
    gStageData.zone = kCreditsStageWarps[strc48_B->stageChoice][0] / ZONE_ACT_COUNT;
    gStageData.warpId = 1;
    StageEntry_InitSessionState();

    gPlayers[PLAYER_SLOT_A].identityBits.partnerIndex = PLAYER_SLOT_B;
    gPlayers[PLAYER_SLOT_A].identityBits.character = CHARACTER_SONIC;
    gPlayers[PLAYER_SLOT_A].identityBits.inputSource = 4;
    gPlayers[PLAYER_SLOT_B].identityBits.partnerIndex = PLAYER_SLOT_A;
    gPlayers[PLAYER_SLOT_B].identityBits.character = kCreditsStageWarps[strc48_B->stageChoice][2];
    gPlayers[PLAYER_SLOT_B].identityBits.inputSource = 2;
    gPlayers[PLAYER_SLOT_C].identityBits.inputSource = 0;
    gPlayers[PLAYER_SLOT_D].identityBits.inputSource = 0;

    StageEntry_WarpToLevel(ACTIVE_LEVEL_ID, 1);
}

void CreditsSequencer_TaskFadeIn(void)
{
    // TODO: This is probably actually using a different struct!
    CreditsSequencerState *interlude = TASK_PAYLOAD(gRunningTask);

    if (interlude->initDone == 0) {
        gDisplayControl |= DISPCNT_WIN1_ON;
        gWindowRegs[WINREG_WIN1H] = WIN_RANGE(0, DISPLAY_WIDTH);
        gWindowRegs[WINREG_WIN1V] = WIN_RANGE(0, DISPLAY_HEIGHT);
        gWindowRegs[4] = 0x3FFF;
        gWindowRegs[5] |= 0x1F;
        gBlendRegs.ctrlBits = 0x3FFF;
        gBlendRegs.fadeAmount = 0x10;
        interlude->initDone = 1U;
        interlude->qFadeLevel = 0x1000U;
    }
    if (gBlendRegs.fadeAmount != 0) {
        gBlendRegs.fadeAmount = I(interlude->qFadeLevel);
        interlude->qFadeLevel -= Q(1);
        return;
    }
    gBlendRegs.fadeAmount = gBlendRegs.fadeAmount;
    gRunningTask->entryFn = CreditsSequencer_TaskHold;
}

void CreditsSequencer_TaskFadeOut(void)
{
    // TODO: This is probably actually using a different struct!
    CreditsSequencerState *interlude = TASK_PAYLOAD(gRunningTask);

    if (interlude->initDone != 0) {
        gDisplayControl |= 0x4000;
        gWindowRegs[WINREG_WIN1H] = WIN_RANGE(0, DISPLAY_WIDTH);
        gWindowRegs[WINREG_WIN1V] = WIN_RANGE(0, DISPLAY_HEIGHT);
        gWindowRegs[4] = 0x3FFF;
        gWindowRegs[5] |= 0x1F;
        gBlendRegs.ctrlBits = 0x3FFF;
        interlude->initDone = 0U;
        interlude->qFadeLevel = 0U;
    }

    if ((u32)gBlendRegs.fadeAmount < 0x10) {
        gBlendRegs.fadeAmount = I(interlude->qFadeLevel);
        interlude->qFadeLevel += Q(1);
        return;
    }

    gRunningTask->entryFn = CreditsSequencer_TaskCreateSlide;
}

void CreditsScrollBg_OnDestroy(TaskNode *task) { }

void CreditsPaletteFade_Create(u8 mode)
{
    CreditsPaletteFadeState *strcE04 = TASK_PAYLOAD(Tasks_Spawn(CreditsPaletteFade_TaskPrepare, sizeof(CreditsPaletteFadeState), 0x100, 0, CreditsPaletteFade_OnDestroy));
    strcE04->variant = mode;
    strcE04->fadeStep = 0;
    strcE04->stepDelay = 0;

    if (mode != 0) {
        CpuFastCopy(&kCreditsPaletteSetAFirst, strcE04->srcPalette, sizeof(strcE04->srcPalette));
    } else {
        CpuFastCopy(&kCreditsPaletteSetBFirst, strcE04->srcPalette, sizeof(strcE04->srcPalette));
    }
}

void CreditsStageWarp_Create(u8 scenePhase)
{
    CreditsStageWarpState *strc48_B
        = TASK_PAYLOAD(Tasks_Spawn(CreditsStageWarp_TaskWarp, sizeof(CreditsStageWarpState), 0x2100, 0, CreditsStageWarp_OnDestroy));
    strc48_B->modeArg = scenePhase;
    strc48_B->stageChoice = (scenePhase - 12);
    strc48_B->reserved4 = 0;
    strc48_B->reserved0 = 0;
    strc48_B->reserved6 = 0;
}

void CreditsBackdrop_OnDestroy(TaskNode *task) { }

void CreditsBackdrop_TaskHold(void)
{
    CreditsBackdropState *strc48_A = TASK_PAYLOAD(gRunningTask);

    if (++strc48_A->frameTimer > 0xB3) {
        CreditsPaletteFade_Create(0);
        Tasks_Kill(gRunningTask);
    }
}

// NOTE: Parameter type is a guess!
bool32 CreditsBackdrop_IsDone(CreditsBackdropState *strc48_A);
void CreditsBackdrop_StartRoll(void)
{
    CreditsBackdropState *strc48_A = TASK_PAYLOAD(gRunningTask);
    if (CreditsBackdrop_IsDone(strc48_A) == 1) {
        CreditsNameRoll_Create(0);
        Tasks_Kill(gRunningTask);
    }
}

// NOTE: Parameter type is a guess!
bool32 CreditsBackdrop_IsDone(CreditsBackdropState *strc48_A) { return 1; }

void CreditsWipe_OnDestroy(TaskNode *t) { }

void CreditsGemerlCream_TaskExit(void)
{
    CreditsGemerlCreamState *strc6C = TASK_PAYLOAD(gRunningTask);

    CreditsGemerlCream_DrawSprites(strc6C);
    if (CreditsGemerlCream_StepBothExit(strc6C) == 1) {
        if (strc6C->frameTimer < 0x78) {
            strc6C->frameTimer += 1;
        }
        if (strc6C->frameTimer == 0x78) {
            CreditsTitleCard_Create(NULL, strc6C->vramCursor);
            gRunningTask->entryFn = CreditsGemerlCream_TaskFinish;
        }
    }
}

void CreditsGemerlCream_TaskFinish(void)
{
    CreditsGemerlCreamState *strc6C = TASK_PAYLOAD(gRunningTask);
    if (CreditsGemerlCream_StepBothExit(strc6C) == 1) {
        Tasks_Kill(gRunningTask);
    }
}

bool32 CreditsGemerlCream_StepCreamEnter(CreditsGemerlCreamState *strc6C)
{
    if (strc6C->qCreamX < Q(120)) {
        strc6C->qCreamX += Q(1.5);

        if (strc6C->qCreamX >= Q(120)) {
            strc6C->qCreamX = Q(120);
            return 1;
        }
    } else {
        strc6C->qCreamX = Q(120);
        return 1;
    }

    return 0;
}

bool32 CreditsGemerlCream_StepGemerlEnter(CreditsGemerlCreamState *strc6C)
{
    if (strc6C->qGemerlX < Q(290)) {
        strc6C->qGemerlX += Q(2.5);

        if (strc6C->qGemerlX >= Q(290)) {
            strc6C->qGemerlX = Q(290);
            return 1;
        }
    } else {
        strc6C->qGemerlX = Q(290);
        return 1;
    }

    return 0;
}

bool32 CreditsGemerlCream_StepGemerlReturn(CreditsGemerlCreamState *strc6C)
{
    if (strc6C->qGemerlX > 0) {
        strc6C->qGemerlX -= Q(1);

        if (strc6C->qGemerlX <= Q(143)) {
            strc6C->qGemerlX = Q(143);
            return 1;
        }
    } else {
        strc6C->qGemerlX = 0x8F00;
        return 1;
    }

    return 0;
}

bool32 CreditsGemerlCream_StepBothExit(CreditsGemerlCreamState *strc6C)
{
    u8 arrivedCount = 0;

    if (strc6C->qGemerlX < Q(290)) {
        strc6C->qGemerlX += Q(1.25);

        if (strc6C->qGemerlX >= Q(290)) {
            arrivedCount += 1;
        }
    } else {
        arrivedCount += 1;
    }

    if (strc6C->qCreamX < Q(290)) {
        strc6C->qCreamX += Q(1.25);

        // TODO: Is this supposed to check strc6C->unk10?
        if (strc6C->qGemerlX >= Q(290)) {
            arrivedCount += 1;
        }
    } else {
        arrivedCount += 1;
    }

    if (arrivedCount == 2) {
        return 1;
    } else {
        return 0;
    }
}

AnimStepResult CreditsGemerlCream_DrawSprites(CreditsGemerlCreamState *strc6C)
{
    SpriteInstance *s;
    SpriteInstance *s_2;
    AnimStepResult acmdRes;

    s = &strc6C->gemerl;
    s->x = I(strc6C->qGemerlX);
    s->y = I(strc6C->qGemerlY);
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    s_2 = &strc6C->sprCream;
    s_2->x = I(strc6C->qCreamX);
    s_2->y = I(strc6C->qCreamY);
    acmdRes = SpriteAnim_Step(s_2);
    SpriteDraw_Emit(s_2);
    return acmdRes;
}

void CreditsGemerlCream_OnDestroy(TaskNode *t) { }

void CreditsPaletteFade_OnDestroy(TaskNode *t) { }

void CreditsStageWarp_OnDestroy(TaskNode *t) { }

void CreditsSequencer_TaskHold(void)
{
    // TODO: This is probably actually using a different struct!
    CreditsSequencerState *interlude = TASK_PAYLOAD(gRunningTask);
    u16 unusedValue;

    if (++interlude->frameTimer > 0x0257) {
        interlude->frameTimer = 0U;
        gRunningTask->entryFn = CreditsSequencer_TaskFadeOut;
    }
}

void CreditsSequencer_TaskCreateSlide(void)
{
    // TODO: This is probably actually using a different struct!
    CreditsSequencerState *strc = TASK_PAYLOAD(gRunningTask);

    CreditsScrollBg_Create((strc->sequenceIndex++ - 10));
    Tasks_Kill(gRunningTask);
}

u8 *CreditsFlyer_Create(u8 *vram, s32 x, s32 y, u8 slot, u8 *sceneState)
{
    CreditsFlyerState *strc40_A
        = TASK_PAYLOAD(Tasks_Spawn(CreditsFlyer_TaskFlyIn, sizeof(CreditsFlyerState), 0x100, 0, CreditsFlyer_OnDestroy));

    strc40_A->reserved6 = 0;
    strc40_A->direction = (slot & 1) ? +1 : -1;
    strc40_A->slot = slot;
    strc40_A->vramCursor = vram;
    strc40_A->wavePhase = 0;
    strc40_A->qX = Q(x);
    strc40_A->qY = Q(y);
    strc40_A->sceneStepPtr = sceneState;

    {
        SpriteInstance *s = &strc40_A->spr;
        s->tiles = vram;
        strc40_A->vramCursor += 4 * TILE_SIZE_4BPP;
        s->animId = kCreditsFlyerBodyAnim.animId;
        s->variant = kCreditsFlyerBodyAnim.variant;
        s->lastVariantId = -1;
        s->x = 0;
        s->y = 0;
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(8);
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;

        if (strc40_A->direction == 1) {
            s->frameFlags = 0x400;
        } else {
            s->frameFlags = 0;
        }
        SpriteAnim_Step(s);
    }
    return strc40_A->vramCursor;
}

bool32 CreditsFlyer_StepToTarget(CreditsFlyerState *strc40_A)
{
    u8 axesDone = 0;
    SpriteInstance *s = &strc40_A->spr;

    if (I(strc40_A->qX) < kCreditsFlyerTargets[strc40_A->slot][0]) {
        strc40_A->qX += Q(1);
        s->frameFlags |= 0x400;
        if (I(strc40_A->qX) >= kCreditsFlyerTargets[strc40_A->slot][0]) {
            strc40_A->qX = Q(kCreditsFlyerTargets[strc40_A->slot][0]);
        }
    } else if (I(strc40_A->qX) > kCreditsFlyerTargets[strc40_A->slot][0]) {
        strc40_A->qX -= Q(1);
        s->frameFlags &= ~0x400;
        if (I(strc40_A->qX) <= kCreditsFlyerTargets[strc40_A->slot][0]) {
            strc40_A->qX = Q(kCreditsFlyerTargets[strc40_A->slot][0]);
        }
    } else {
        strc40_A->qX = Q(kCreditsFlyerTargets[strc40_A->slot][0]);
        axesDone += 1;
    }

    if (I(strc40_A->qY) < kCreditsFlyerTargets[strc40_A->slot][1]) {
        strc40_A->qY += Q(1);
        if (I(strc40_A->qY) >= kCreditsFlyerTargets[strc40_A->slot][1]) {
            strc40_A->qY = Q(kCreditsFlyerTargets[strc40_A->slot][1]);
        }
    } else if (I(strc40_A->qY) > kCreditsFlyerTargets[strc40_A->slot][1]) {
        strc40_A->qY -= Q(1);
        if (I(strc40_A->qY) <= kCreditsFlyerTargets[strc40_A->slot][1]) {
            strc40_A->qY = Q(kCreditsFlyerTargets[strc40_A->slot][1]);
        }
    } else {
        strc40_A->qY = Q(kCreditsFlyerTargets[strc40_A->slot][1]);
        axesDone += 1;
    }
    if (axesDone == 2) {
        return TRUE;
    }

    return FALSE;
}

void CreditsFlyer_StepHover(CreditsFlyerState *strc40_A)
{
    s32 qAmplitude;
    s32 qMinX;
    s32 qCenterX;
    s32 qMaxX;
    SpriteInstance *s = &strc40_A->spr;

    qCenterX = kCreditsFlyerTargets[strc40_A->slot][0];
    qCenterX = Q(qCenterX);
    qAmplitude = (kCreditsFlyerDelays[strc40_A->slot]);
    qAmplitude = Q(qAmplitude);
    qMinX = qCenterX - qAmplitude;
    qMaxX = qCenterX + qAmplitude;

    if (strc40_A->qX <= qMinX) {
        strc40_A->direction = +1;
    } else if (strc40_A->qX >= qMaxX) {
        strc40_A->direction = -1;
    }

    if (strc40_A->direction > 0) {
        s->frameFlags |= 0x400;
    } else {
        s->frameFlags &= ~0x400;
    }
    strc40_A->qX += Q(strc40_A->direction);
    strc40_A->qY = Q(kCreditsFlyerTargets[strc40_A->slot][1]);
    strc40_A->qY += SIN_AS_Q8(((strc40_A->wavePhase >> 4) & 0xFF) * 4) * 0x10;
    strc40_A->wavePhase += kCreditsFlyerWaveSpeeds[strc40_A->slot] * 0x10;
}

u8 *CreditsHover_Create(u8 *sceneState, u8 *vram)
{
    struct TaskNode *t = Tasks_Spawn(CreditsHover_TaskMoveIn, sizeof(CreditsHoverState), 0x100, 0, CreditsHover_OnDestroy);
    CreditsHoverState *strc40_B = TASK_PAYLOAD(t);
    strc40_B->sceneStepPtr = sceneState;
    strc40_B->initDone = 0;
    strc40_B->qFadeLevel = 0;
    strc40_B->frameTimer = 0;
    strc40_B->vramCursor = vram;
    strc40_B->qX = -Q(50);
    strc40_B->qY = Q(60);

    {
        SpriteInstance *s = &strc40_B->spr;
        s->tiles = vram;
        strc40_B->vramCursor += 20 * TILE_SIZE_4BPP;
        s->animId = kCreditsFlyerAnims[0].animId;
        s->variant = kCreditsFlyerAnims[0].variant;
        s->lastVariantId = -1;
        s->x = 0;
        s->y = 0;
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(1);
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }
    return strc40_B->vramCursor;
}

void CreditsHover_TaskMoveIn(void)
{
    CreditsHoverState *strc40_B = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s;

    CreditsHover_StepToPosition(strc40_B);
    s = &strc40_B->spr;
    s->x = I(strc40_B->qX);
    s->y = I(strc40_B->qY);
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    if (++strc40_B->frameTimer == 120) {
        *strc40_B->sceneStepPtr = 0x12;
    }
    if (strc40_B->frameTimer > 0xB3) {
        s->animId = kCreditsFlyerAnims[1].animId;
        s->variant = kCreditsFlyerAnims[1].variant;
        s->lastVariantId = -1;
        s->x = 0;
        s->y = 0;
        SpriteAnim_Step(s);
        strc40_B->frameTimer = 0U;
        gRunningTask->entryFn = CreditsHover_TaskPose;
    }
}

void CreditsHover_TaskPose(void)
{
    CreditsHoverState *strc40_B = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s;
    u16 unusedValue;

    CreditsHover_StepToPosition(strc40_B);
    s = &strc40_B->spr;
    s->x = I(strc40_B->qX);
    s->y = I(strc40_B->qY);
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    if (++strc40_B->frameTimer >= 30) {
        s->animId = kCreditsFlyerAnims[2].animId;
        s->variant = kCreditsFlyerAnims[2].variant;
        s->lastVariantId = -1;
        s->x = 0;
        s->y = 0;
        SpriteAnim_Step(s);
        gRunningTask->entryFn = CreditsHover_TaskFlash;
    }
}

void CreditsHover_TaskFlash(void)
{
    CreditsHoverState *strc40_B = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s;
    s32 acmdRes;

    s = &strc40_B->spr;
    s->x = I(strc40_B->qX);
    s->y = I(strc40_B->qY);
    acmdRes = SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    if (acmdRes != ANIM_STEP_CONTINUE) {
        if (strc40_B->initDone == 0) {
            gDisplayControl |= DISPCNT_WIN0_ON;
            gWindowRegs[WINREG_WIN0H] = WIN_RANGE(0, DISPLAY_WIDTH);
            gWindowRegs[WINREG_WIN0V] = WIN_RANGE(0, DISPLAY_HEIGHT);
            gWindowRegs[4] = 0x3FFF;
            gWindowRegs[5] |= 0x1F;
            gBlendRegs.ctrlBits = 0x3FBF;
            gBlendRegs.fadeAmount = 0;
            strc40_B->qFadeLevel = 0;
            strc40_B->initDone = 1U;
            m4aSongNumStart(SFX_PHOTO_CAMERA);
        }
        if (gBlendRegs.fadeAmount < 0x10) {
            strc40_B->qFadeLevel += Q(1);
            gBlendRegs.fadeAmount = I(strc40_B->qFadeLevel);
            return;
        }
        gBlendRegs.fadeAmount = 0x10;
        *strc40_B->sceneStepPtr = 0x16;
        Tasks_Kill(gRunningTask);
    }
}

u8 *CreditsBanner_Create(u8 *sceneState, u8 *vram)
{
    s32 unusedValue;
    u8 i;
    TaskNode *t = Tasks_Spawn(CreditsBanner_TaskSlide, sizeof(CreditsBannerState), 0x100U, 0U, CreditsBanner_OnDestroy);
    CreditsBannerState *strc100 = TASK_PAYLOAD(t);

    strc100->sceneStepPtr = sceneState;
    strc100->reserved4 = 0;
    strc100->qX = -0xD200;
    strc100->qY = 0x1C00;

    {
        SpriteInstance *s = &strc100->sprExtraA;
        s->tiles = vram;
        vram += (kCreditsLabelAnims[1].tileCount << 5);
        s->animId = kCreditsLabelAnims[1].animId;
        s->variant = kCreditsLabelAnims[1].variant;
        s->lastVariantId = -1;
        s->x = I(strc100->qX);
        s->y = I(strc100->qY);
        s->oamOrderBits = 0x140;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }
    {
        SpriteInstance *s = &strc100->sprExtraB;
        s->tiles = vram;
        vram += (kCreditsLabelAnims[0].tileCount << 5);
        s->animId = kCreditsLabelAnims[0].animId;
        s->variant = kCreditsLabelAnims[0].variant;
        s->lastVariantId = -1;
        s->x = I(strc100->qX);
        s->y = I(strc100->qY);
        s->oamOrderBits = 0x140;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    for (i = 0; i < ARRAY_COUNT(strc100->sprItems); i++) {
        SpriteInstance *s = &strc100->sprItems[i];
        s->tiles = vram;
        vram += kCreditsBannerAnims[i].tileCount * TILE_SIZE_4BPP;
        s->animId = kCreditsBannerAnims[i].animId;
        s->variant = kCreditsBannerAnims[i].variant;
        s->lastVariantId = -1;
        s->x = I(strc100->qX);
        s->y = I(strc100->qY);
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    return vram;
}

void CreditsBanner_Draw(CreditsBannerState *strc100)
{
    u16 x = 0;
    u8 i;

    for (i = 0; i < 3; i++) {
        SpriteInstance *s = &strc100->sprExtraB;
        s->x = I(strc100->qX);
        s->y = I(strc100->qY);
        s->x += x;
        s->frameFlags &= ~0x400;
        s->paletteSlot = 0;
        SpriteDraw_Emit(s);

        x += 64;
    }

    {
        SpriteInstance *s = &strc100->sprExtraA;
        s->x = I(strc100->qX);
        s->y = I(strc100->qY);
        s->x += x;
        s->frameFlags &= ~0x400;
        s->paletteSlot = 0;
        SpriteDraw_Emit(s);
    }

    for (i = 0; i < ARRAY_COUNT(strc100->sprItems); i++) {
        SpriteInstance *s = &strc100->sprItems[i];
        s->x = I(strc100->qX);
        s->y = I(strc100->qY);
        s->x += 58;
        s->y += 40;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

u8 *CreditsTitleCard_Create(u8 *sceneState, u8 *vram)
{
    gDisplayControl = DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP | DISPCNT_MODE_1;

    {
        TaskNode *t = Tasks_Spawn(CreditsTitleCard_TaskFadeIn, sizeof(CreditsTitleCardState), 0x100, 0, CreditsTitleCard_OnDestroy);
        CreditsTitleCardState *strc54 = TASK_PAYLOAD(t);
        strc54->sceneStepPtr = sceneState;
        strc54->frameTimer = 0;
        strc54->initDone = 0;
        strc54->qFadeLevel = 0;
        strc54->reservedC = 0;
        strc54->reserved10 = 0;
        DmaFill32(3, 0, BG_CHAR_ADDR_FROM_BGCNT(2), 0x40);

        gBgFillTiles[3] = 0;
        gBgFillRects[3][0] = 0;
        gBgFillRects[3][1] = 0;
        gBgFillRects[3][2] = 0xFF;
        gBgFillRects[3][3] = 0x40;
        gBgFillTiles[2] = 0;
        gBgFillRects[2][0] = 0;
        gBgFillRects[2][1] = 0;
        gBgFillRects[2][2] = -1;
        gBgFillRects[2][3] = 0x40;
        gBgFillTiles[1] = 0;
        gBgFillRects[1][0] = 0;
        gBgFillRects[1][1] = 0;
        gBgFillRects[1][2] = -1;
        gBgFillRects[1][3] = 0x40;

        gBgControlRegs[0] = BGCNT_SCREENBASE(14) | BGCNT_CHARBASE(1) | BGCNT_TXT512x256 | BGCNT_16COLOR | BGCNT_PRIORITY(3);
        gBgScrollShadow[0][0] = 0;
        {
            BgLayerState *bg = &strc54->bg;
            bg->tileGfx.dstAddr = BG_CHAR_ADDR(1);
            bg->tileGfx.animId = 0;
            bg->vramMap = BG_SCREEN_ADDR(14);
            bg->reserved18 = 0;
            bg->reserved1A = 0;
            bg->mapAssetId = TILEMAP_CREDITS_BG_B;
            bg->srcTileX = 0;
            bg->srcTileY = 0;
            bg->destTileX = 0;
            bg->destTileY = 0;
            bg->viewTilesX = 256 / TILE_WIDTH;
            bg->viewTilesY = 256 / TILE_WIDTH;
            bg->paletteOffset = 0;
            bg->flags = 0;
            BgLayer_RenderTilemap(bg);
        }
    }
    return vram;
}

void CreditsTitleCard_TaskFadeIn(void)
{
    CreditsTitleCardState *strc54 = TASK_PAYLOAD(gRunningTask);

    if (strc54->initDone == 0) {
        gDisplayControl |= DISPCNT_WIN0_ON;
        gWindowRegs[WINREG_WIN0H] = WIN_RANGE(0, DISPLAY_WIDTH);
        gWindowRegs[WINREG_WIN0V] = WIN_RANGE(0, DISPLAY_HEIGHT);
        gWindowRegs[4] = 0x31;
        gWindowRegs[5] = 0;
        gBlendRegs.ctrlBits = 0x1C1;
        gBlendRegs.fadeAmount = 0x10;
        strc54->qFadeLevel = Q(0x10);
        strc54->initDone = 1;
        gDisplayControl = 0x1141;
    }

    if (gBlendRegs.fadeAmount != 0) {
        gBlendRegs.fadeAmount = I(strc54->qFadeLevel);
        strc54->qFadeLevel -= Q(0.25);
        return;
    }

    gBlendRegs.fadeAmount = gBlendRegs.fadeAmount;
    gRunningTask->entryFn = CreditsTitleCard_TaskHold;
}

void CreditsTitleCard_TaskFadeOut(void)
{
    CreditsTitleCardState *strc54 = TASK_PAYLOAD(gRunningTask);

    if (strc54->initDone != 0) {
        gDisplayControl |= DISPCNT_WIN0_ON;
        gWindowRegs[WINREG_WIN0H] = WIN_RANGE(0, DISPLAY_WIDTH);
        gWindowRegs[WINREG_WIN0V] = WIN_RANGE(0, DISPLAY_HEIGHT);
        gWindowRegs[4] = 0x31;
        gWindowRegs[5] = 0;
        gBlendRegs.ctrlBits = 0x1C1;
        strc54->qFadeLevel = 0;
        strc54->initDone = 0;
        gBlendRegs.fadeAmount = 0;
    }
    if ((u32)gBlendRegs.fadeAmount <= 0xFU) {
        gBlendRegs.fadeAmount = (u16)((u16)strc54->qFadeLevel >> 8);
        strc54->qFadeLevel += 0x40;
        return;
    }
    gBlendRegs.fadeAmount = 0x10;

    if (++strc54->frameTimer > 0xB4U) {
        gRunningTask->entryFn = CreditsTitleCard_TaskDispatch;
    }
}

void CreditsTitleCard_TaskDispatch(void)
{
    u8 zoneIndex;
    u8 unusedValue;
    u8 slot;
    u8 medalCount;

    medalCount = 0;
    for (zoneIndex = 0; zoneIndex < 7; zoneIndex++) {
        for (slot = 0; slot < ARRAY_COUNT(ACTIVE_SAVE_PTR->medalBits[0]); slot++) {
            if (ACTIVE_SAVE_PTR->medalBits[zoneIndex][slot] & 0x4) {
                medalCount += 1;
            }
        }
    }

    if (((3 & ACTIVE_SAVE_PTR->featureUnlockBits) == 3) || ((ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) && (gStageData.creditsAsLinkGuest == 1))
        || (gStageData.creditsAsLinkGuest == 1)) {
        Game_StartOpening();
        Tasks_Kill(gRunningTask);
        return;
    }
    if (!BIT_EXTRACT(ACTIVE_SAVE_PTR->featureUnlockBits, 0)) {
        CreditsEndBg_Create(1);
        Tasks_Kill(gRunningTask);
        return;
    }
    if ((medalCount == 0x1C) && !(2 & ACTIVE_SAVE_PTR->featureUnlockBits)) {
        CreditsEndBg_Create(2);
        Tasks_Kill(gRunningTask);
        return;
    }
    Game_StartOpening();
    Tasks_Kill(gRunningTask);
}

void CreditsTextScreen_Create(u8 endingType)
{
    CreditsTextScreenState *strc48_C
        = TASK_PAYLOAD(Tasks_Spawn(CreditsTextScreen_TaskInit, sizeof(CreditsTextScreenState), 0x100, 0, CreditsTextScreen_OnDestroy));
    strc48_C->language = ACTIVE_SAVE_PTR->language;
    strc48_C->mode = endingType;
    strc48_C->frameTimer = 0;
    strc48_C->initDone = 0;
    strc48_C->qFadeLevel = 0;

    DmaFill32(3, 0, BG_CHAR_ADDR_FROM_BGCNT(2), 0x40);
    gBgFillTiles[3] = 0;
    gBgFillRects[3][0] = 0;
    gBgFillRects[3][1] = 0;
    gBgFillRects[3][2] = 0xFF;
    gBgFillRects[3][3] = 0x40;
    gBgFillTiles[2] = 0;
    gBgFillRects[2][0] = 0;
    gBgFillRects[2][1] = 0;
    gBgFillRects[2][2] = -1;
    gBgFillRects[2][3] = 0x40;
    gBgFillTiles[1] = 0;
    gBgFillRects[1][0] = 0;
    gBgFillRects[1][1] = 0;
    gBgFillRects[1][2] = -1;
    gBgFillRects[1][3] = 0x40;
    gBgFillTiles[0] = 0;
    gBgFillRects[0][0] = 0;
    gBgFillRects[0][1] = 0;
    gBgFillRects[0][2] = -1;
    gBgFillRects[0][3] = 0x40;

    gBgPaletteShadow[0] = PaletteFilter_MapColor(0);
    gCoreFlags |= SYS_FLAG_BG_PAL_DIRTY;
}

void CreditsTextScreen_DrawBackground(CreditsTextScreenState *strc48_C)
{
    gDisplayControl |= DISPCNT_BG0_ON;
    gBgControlRegs[0] = BGCNT_SCREENBASE(22) | BGCNT_CHARBASE(1) | BGCNT_256COLOR | BGCNT_TXT512x256 | BGCNT_PRIORITY(3);
    gBgScrollShadow[0][0] = 0;
    gBgScrollShadow[0][1] = 0;
    {
        BgLayerState *bg = &strc48_C->bg;
        bg->tileGfx.dstAddr = BG_CHAR_ADDR(1);
        bg->tileGfx.animId = 0;
        bg->vramMap = BG_SCREEN_ADDR(22);
        bg->reserved18 = 0;
        bg->reserved1A = 0;
        bg->mapAssetId = 0x141;
        bg->srcTileX = 0;
        bg->srcTileY = 0;
        bg->destTileX = 0;
        bg->destTileY = 0;
        bg->viewTilesX = 0x20;
        bg->viewTilesY = 0x20;
        bg->paletteOffset = 0;
        bg->flags = BGLAYER_FLAG_AFFINE_HINT | BGLAYER_FLAGS_SLOT(0);
        BgLayer_RenderTilemap(bg);
    }
}

void CreditsTextScreen_TaskFadeIn(void)
{
    CreditsTextScreenState *strc48_C = TASK_PAYLOAD(gRunningTask);
    u8 unusedValue;

    if ((u32)strc48_C->mode > 1U) {
        m4aMPlayFadeOut(&gMPlayInfo_BGM, 4);
        m4aMPlayFadeOut(&gMPlayInfo_SE1, 4);
        m4aMPlayFadeOut(&gMPlayInfo_SE2, 4);
        m4aMPlayFadeOut(&gMPlayInfo_SE3, 4);
    }

    if (strc48_C->initDone == 0) {
        gDisplayControl |= DISPCNT_WIN0_ON;
        gWindowRegs[WINREG_WIN0H] = WIN_RANGE(0, DISPLAY_WIDTH);
        gWindowRegs[WINREG_WIN0V] = WIN_RANGE(0, DISPLAY_HEIGHT);
        gWindowRegs[4] |= 0x3F;
        gWindowRegs[5] |= 0x1F;
        gBlendRegs.ctrlBits = 0x3FFF;
        gBlendRegs.fadeAmount = 0x10;
        strc48_C->qFadeLevel = 0x1000;
        strc48_C->initDone = 1;
    }
    if (gBlendRegs.fadeAmount != 0) {
        gBlendRegs.fadeAmount = (u16)((u16)strc48_C->qFadeLevel >> 8);
        strc48_C->qFadeLevel -= 0x40;
        return;
    }
    gBlendRegs.fadeAmount = 0;
    if (strc48_C->mode >= 2) {
        strc48_C->mode -= 2;
    }
    gRunningTask->entryFn = CreditsTextScreen_TaskWait;
}

void CreditsTextScreen_TaskDispatch(void)
{
    u8 zoneIndex;
    u8 slot;
    u8 medalCount;

    CreditsTextScreenState *strc48_C = TASK_PAYLOAD(gRunningTask);
    if (strc48_C->initDone != 0) {
        gDisplayControl |= DISPCNT_WIN0_ON;
        gWindowRegs[WINREG_WIN0H] = WIN_RANGE(0, DISPLAY_WIDTH);
        gWindowRegs[WINREG_WIN0V] = WIN_RANGE(0, DISPLAY_HEIGHT);
        gWindowRegs[4] |= 0x3F;
        gWindowRegs[5] |= 0x1F;
        gBlendRegs.ctrlBits = 0x3FFF;
        strc48_C->qFadeLevel = 0U;
        strc48_C->initDone = 0U;
    }
    if (gBlendRegs.fadeAmount <= 0xF) {
        gBlendRegs.fadeAmount = I(strc48_C->qFadeLevel);
        strc48_C->qFadeLevel += 0x40;
        return;
    }
    gBlendRegs.fadeAmount = 0x10;
    if (strc48_C->mode == 0) {
        medalCount = 0;
        if (!(ACTIVE_SAVE_PTR->progressFlags & 0x10)) {
            ACTIVE_SAVE_PTR->progressFlags |= 0x10;
            SaveGame_WriteIfChanged();
        }
        for (zoneIndex = 0; zoneIndex < 7; zoneIndex++) {
            for (slot = 0; slot < 4; slot++) {
                if (BIT_TEST_MASK(ACTIVE_SAVE_PTR->medalBits[zoneIndex][slot], 2)) {
                    medalCount += 1;
                }
            }
        }

        if (ACTIVE_SAVE_PTR->emeraldMask != EMERALD_FOUND_MASK_FULL) {
            CreditsEndScreen_Create();
            Tasks_Kill(gRunningTask);
            return;
        }
        if (((3 & ACTIVE_SAVE_PTR->featureUnlockBits) == 3) || ((ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) && (gStageData.creditsAsLinkGuest == 1))
            || (gStageData.creditsAsLinkGuest == 1)) {
            strc48_C->frameTimer = 0;
            gRunningTask->entryFn = CreditsTextScreen_TaskLaunchIntroUnlocked;
            return;
        }
        if (!(1 & ACTIVE_SAVE_PTR->featureUnlockBits)) {
            CreditsEndBg_Create(1);
            Tasks_Kill(gRunningTask);
            return;
        }
        if (medalCount == 28) {
            CreditsEndBg_Create(2);
            gRunningTask->entryFn = CreditsTextScreen_TaskDestroy;
            return;
        }
        gRunningTask->entryFn = CreditsTextScreen_TaskLaunchIntro;
    } else {
        if (!(ACTIVE_SAVE_PTR->progressFlags & 0x20)) {
            ACTIVE_SAVE_PTR->progressFlags |= 0x20;
            SaveGame_WriteIfChanged();
        }
        CreditsGemerlCream_Create();
        Tasks_Kill(gRunningTask);
        return;
    }
}

void CreditsEndScreen_Create(void)
{
    s32 unusedValue;
    CreditsEndScreenState *strc14C;

    gDisplayControl = DISPCNT_OBJ_1D_MAP | DISPCNT_MODE_0; // NOTE: split for matching
    gDisplayControl |= DISPCNT_WIN0_ON | DISPCNT_WIN1_ON;
    strc14C = TASK_PAYLOAD(Tasks_Spawn(CreditsEndScreen_TaskOpen, sizeof(CreditsEndScreenState), 0x100U, 0U, CreditsEndScreen_OnDestroy));
    strc14C->language = ACTIVE_SAVE_PTR->language;
    strc14C->frameTimer = 0;
    strc14C->speed = 2;
    strc14C->reservedC = 0;
    strc14C->qWinTop = 0x4000;
    strc14C->qWinExtent = 0x2000;
    strc14C->qBgScrollX = +Q(0);
    strc14C->qBgScrollY = -Q(100);
    strc14C->qSpriteAX = +Q(180);
    strc14C->qSpriteAY = +Q(160);
    strc14C->qSpriteBX = +Q(120);
    strc14C->qSpriteBY = +Q(130);
    strc14C->initDone = 0;
    strc14C->qFadeLevel = 0;
    DmaFill32(3, 0, BG_CHAR_ADDR_FROM_BGCNT(0), 0x40);
    gBgFillTiles[0] = 0;
    gBgFillRects[0][0] = 0;
    gBgFillRects[0][1] = 0;
    gBgFillRects[0][2] = -1;
    gBgFillRects[0][3] = 0x40;
    gBgFillTiles[1] = 0;
    gBgFillRects[1][0] = 0;
    gBgFillRects[1][1] = 0;
    gBgFillRects[1][2] = -1;
    gBgFillRects[1][3] = 0x40;
    gBgFillTiles[2] = 0;
    gBgFillRects[2][0] = 0;
    gBgFillRects[2][1] = 0;
    gBgFillRects[2][2] = -1;
    gBgFillRects[2][3] = 0x40;
    gBgFillTiles[3] = 0;
    gBgFillRects[3][0] = 0;
    gBgFillRects[3][1] = 0;
    gBgFillRects[3][2] = -1;
    gBgFillRects[3][3] = 0x40;
    CreditsEndScreen_InitBackgrounds(strc14C);

    gWindowRegs[WINREG_WIN0V] = (I(strc14C->qWinTop) * WIN_RANGE(1, 1)) + I(strc14C->qWinExtent);

    gBgPaletteShadow[0] = PaletteFilter_MapColor(0U);
    gCoreFlags |= SYS_FLAG_BG_PAL_DIRTY;
}

void CreditsEndScreen_InitSprites(CreditsEndScreenState *strc14C)
{
    u8 *vram;
    u8 i;

    for (i = 0, vram = (u8 *)OBJ_VRAM0; i < ARRAY_COUNT(strc14C->sprBanner); i++) {
        SpriteInstance *s = &strc14C->sprBanner[i];
        s->tiles = vram;
        vram += kCreditsTitleAnims[i].tileCount * TILE_SIZE_4BPP;
        s->animId = kCreditsTitleAnims[i].animId;
        s->variant = kCreditsTitleAnims[i].variant;
        s->lastVariantId = -1;
        s->x = I(strc14C->qSpriteAX);
        s->y = I(strc14C->qSpriteAY);
        s->oamOrderBits = 0x40;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }
    {
        SpriteInstance *s = &strc14C->sprIconA;
        s->tiles = vram;
        vram += kCreditsLanguageAnims[strc14C->language].tileCount * TILE_SIZE_4BPP;
        s->animId = kCreditsLanguageAnims[strc14C->language].animId;
        s->variant = kCreditsLanguageAnims[strc14C->language].variant;
        s->lastVariantId = -1;
        s->x = I(strc14C->qSpriteBX);
        s->y = I(strc14C->qSpriteBY);
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }
    {
        SpriteInstance *s = &strc14C->sprIconB;
        s->tiles = vram;
        s->animId = kCreditsCaptionAnim.animId;
        s->variant = kCreditsCaptionAnim.variant;
        s->lastVariantId |= ~0;
        s->x = I(strc14C->qSpriteBX);
        s->y = I(strc14C->qSpriteBY);
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }
}

void CreditsEndScreen_InitBackgrounds(CreditsEndScreenState *strc14C)
{
    gBgControlRegs[2] = BGCNT_SCREENBASE(24) | BGCNT_CHARBASE(2) | BGCNT_256COLOR | BGCNT_TXT512x256 | BGCNT_PRIORITY(0);
    gBgScrollShadow[2][0] = I(strc14C->qBgScrollX);
    gBgScrollShadow[2][1] = I(strc14C->qBgScrollY);
    {
        BgLayerState *bg2 = &strc14C->bgA;
        bg2->tileGfx.dstAddr = BG_CHAR_ADDR(2);
        bg2->tileGfx.animId = 0;
        bg2->vramMap = BG_SCREEN_ADDR(24);
        bg2->reserved18 = 0;
        bg2->reserved1A = 0;
        bg2->mapAssetId = TILEMAP_OPENING_BG2_A;
        bg2->srcTileX = 0;
        bg2->srcTileY = 0;
        bg2->destTileX = 0;
        bg2->destTileY = 0;
        bg2->viewTilesX = 256 / TILE_WIDTH;
        bg2->viewTilesY = 256 / TILE_WIDTH;
        bg2->paletteOffset = 0;
        bg2->flags = BGLAYER_FLAGS_SLOT(2) | BGLAYER_FLAG_AFFINE_HINT;
        BgLayer_RenderTilemap(bg2);
    }

    gBgControlRegs[1] = BGCNT_SCREENBASE(6) | BGCNT_CHARBASE(0) | BGCNT_256COLOR | BGCNT_TXT256x256 | BGCNT_PRIORITY(1);
    gBgScrollShadow[1][0] = 0;
    gBgScrollShadow[1][1] = 0;
    {
        BgLayerState *bg1 = &strc14C->bgB;
        bg1->tileGfx.dstAddr = BG_CHAR_ADDR(0);
        bg1->tileGfx.animId = 0;
        bg1->vramMap = BG_SCREEN_ADDR(6);
        bg1->reserved18 = 0;
        bg1->reserved1A = 0;
        bg1->mapAssetId = TILEMAP_OPENING_BG1_A;
        bg1->srcTileX = 0;
        bg1->srcTileY = 0;
        bg1->destTileX = 0;
        bg1->destTileY = 0;
        bg1->viewTilesX = 256 / TILE_WIDTH;
        bg1->viewTilesY = 256 / TILE_WIDTH;
        bg1->paletteOffset = 0;
        bg1->flags = BGLAYER_FLAGS_SLOT(1) | BGLAYER_FLAG_AFFINE_HINT;
        BgLayer_RenderTilemap(bg1);
    }
}

void CreditsEndScreen_TaskOpen(void)
{
    CreditsEndScreenState *strc14C = TASK_PAYLOAD(gRunningTask);
    s32 unusedValue;
    s32 unusedValue2;
    s32 unusedValue3;
    s32 unusedValue4;
    u8 readyCount;

    readyCount = 0;
    if (strc14C->initDone == 0) {
        gBlendRegs.ctrlBits = 0xC2;
        gDisplayControl |= DISPCNT_WIN0_ON | DISPCNT_WIN1_ON;
        gWindowRegs[0] = 0xFF;
        gWindowRegs[1] = 0xFF;
        gWindowRegs[3] = 0xFF;
        gWindowRegs[4] = 0x1137;
        gWindowRegs[5] = 0;
        gBlendRegs.fadeAmount = 0x10;
        strc14C->qFadeLevel = 0x1000;
        strc14C->initDone = 1;
        CreditsEndScreen_InitSprites(strc14C);
        gDisplayControl |= DISPCNT_BG1_ON;
        gDisplayControl |= DISPCNT_BG2_ON;
        gDisplayControl |= DISPCNT_OBJ_ON;
        m4aMPlayAllStop();
        m4aSongNumStart(BGM_MESSAGE);
    }

    if (strc14C->qWinTop >= 0x3000) {
        strc14C->qWinTop -= Q(1);
        if (strc14C->qWinTop <= 0x3000) {
            strc14C->qWinTop = 0x3000;
            readyCount = 1;
        }
    }

    if (strc14C->qWinExtent <= 0x4000) {
        strc14C->qWinExtent += 0x200;
        if (strc14C->qWinExtent >= 0x4000) {
            strc14C->qWinExtent = 0x4000;
            readyCount += 1;
        }
    }
    if (gBlendRegs.fadeAmount != 0) {
        gBlendRegs.fadeAmount = (u16)((u16)strc14C->qFadeLevel >> 8);
        strc14C->qFadeLevel -= Q(1);
    } else {
        readyCount += 1;
    }
    gWindowRegs[2] = (I(strc14C->qWinTop) * WIN_RANGE(1, 1)) + I(strc14C->qWinExtent);
    if (readyCount == 3) {
        gBlendRegs.ctrlBits = 0xF0;
        gWindowRegs[WINREG_WININ] = WININ_WIN1_OBJ | WININ_WIN1_CLR | WININ_WIN0_BG0 | WININ_WIN0_BG1 | WININ_WIN0_BG2 | WININ_WIN0_OBJ;
        gBlendRegs.alphaWeights = 0x1F;
        gBlendRegs.fadeAmount = 0;
        strc14C->initDone = 0;
        strc14C->qFadeLevel = 0;
        strc14C->frameTimer = 0;
        gRunningTask->entryFn = CreditsEndScreen_TaskScrollBackground;
    }
}

void CreditsEndScreen_TaskScrollBackground(void)
{
    CreditsEndScreenState *strc14C = TASK_PAYLOAD(gRunningTask);
    u16 unusedValue;
    u16 unusedValue2;

    CreditsEndScreen_StepBackgroundScroll(strc14C);
    if ((u32)gBlendRegs.fadeAmount <= 0xFU) {
        strc14C->qFadeLevel += 0x80;
        gBlendRegs.fadeAmount = (strc14C->qFadeLevel >> 8);
    } else {
        *gBgPaletteShadow = PaletteFilter_MapColor(0U);
        gCoreFlags |= SYS_FLAG_BG_PAL_DIRTY;
    }

    if (++strc14C->frameTimer > 0x96) {
        strc14C->qFadeLevel = 0x1000;
        strc14C->frameTimer = 0;
        gBlendRegs.ctrlBits = 0xD0;
        gWindowRegs[4] = 0x3017;
        gBlendRegs.alphaWeights = 0x1F;
        gBlendRegs.fadeAmount = 0x10;
        strc14C->initDone = 0;
        strc14C->qFadeLevel = 0x1000;
        *gBgPaletteShadow = PaletteFilter_MapColor(0U);
        gCoreFlags |= SYS_FLAG_BG_PAL_DIRTY;
        gRunningTask->entryFn = CreditsEndScreen_TaskRaiseFrame;
        return;
    }
    gWindowRegs[2] = (((s32)strc14C->qWinTop >> 8) * WIN_RANGE(1, 1)) + ((s32)strc14C->qWinExtent >> 8);
    gBgScrollShadow[2][0] = I(strc14C->qBgScrollX);
    gBgScrollShadow[2][1] = I(strc14C->qBgScrollY);
}

void CreditsEndScreen_TaskRaiseFrame(void)
{
    CreditsEndScreenState *strc14C = TASK_PAYLOAD(gRunningTask);
    u16 unusedValue;

    CreditsEndScreen_DrawFrame(strc14C);
    if (CreditsEndScreen_StepFrameRise(strc14C) == 1) {
        if (++strc14C->frameTimer > 0x3C) {
            strc14C->frameTimer = 0;
            gRunningTask->entryFn = CreditsEndScreen_TaskFadeInLabel;
            return;
        }
    }
    gWindowRegs[2] = (((s32)strc14C->qWinTop >> 8) * WIN_RANGE(1, 1)) + ((s32)strc14C->qWinExtent >> 8);
    gBgScrollShadow[2][0] = I(strc14C->qBgScrollX);
    gBgScrollShadow[2][1] = I(strc14C->qBgScrollY);
}

void CreditsEndScreen_DrawLabel(CreditsEndScreenState *strc14C);
void CreditsEndScreen_TaskHold(void);
void CreditsEndScreen_TaskClose(void);
void CreditsEndScreen_TaskLaunchIntro(void);
void CreditsEndScreen_TaskFadeInLabel(void)
{
    CreditsEndScreenState *strc14C = TASK_PAYLOAD(gRunningTask);
    u16 unusedValue;
    u16 unusedValue2;
    u16 unusedValue3;

    CreditsEndScreen_DrawFrame(strc14C);
    CreditsEndScreen_DrawLabel(strc14C);

    if (gBlendRegs.fadeAmount != 0) {
        strc14C->qFadeLevel -= Q(1);
        gBlendRegs.fadeAmount = (strc14C->qFadeLevel) >> 0x8;
    } else {
        gBlendRegs.fadeAmount = 0;
        if (++strc14C->frameTimer > 0x3C) {
            strc14C->frameTimer = 0;
            strc14C->qFadeLevel = 0;
            gRunningTask->entryFn = CreditsEndScreen_TaskHold;
            return;
        }
    }
    gWindowRegs[2] = (((s32)strc14C->qWinTop >> 8) * WIN_RANGE(1, 1)) + ((s32)strc14C->qWinExtent >> 8);
    gBgScrollShadow[2][0] = I(strc14C->qBgScrollX);
    gBgScrollShadow[2][1] = I(strc14C->qBgScrollY);
}

void CreditsEndScreen_TaskFadeOut(void)
{
    CreditsEndScreenState *strc14C = TASK_PAYLOAD(gRunningTask);
    CreditsEndScreen_DrawFrame(strc14C);
    CreditsEndScreen_DrawLabel(strc14C);
    if (gBlendRegs.fadeAmount < 0x10) {
        gBlendRegs.fadeAmount = (strc14C->qFadeLevel >> 8);
        strc14C->qFadeLevel += 0x100;
        return;
    }
    gWindowRegs[4] = 0x17;
    gBlendRegs.fadeAmount = 0x10;
    gRunningTask->entryFn = CreditsEndScreen_TaskClose;
}

void CreditsEndScreen_TaskClose(void)
{
    CreditsEndScreenState *strc14C = TASK_PAYLOAD(gRunningTask);
    u8 zoneIndex;
    u8 unlockKind;
    u8 slot;
    u8 doneCount = 0;
    u8 medalCount = 0;

    CreditsEndScreen_DrawFrame(strc14C);
    CreditsEndScreen_DrawLabel(strc14C);

    if (strc14C->qWinTop < 0x5000) {
        strc14C->qWinTop += 0x100;
        if (strc14C->qWinTop >= 0x5000) {
            strc14C->qWinTop = 0x5000;
            doneCount = 1;
        }
    } else {
        doneCount = 1;
    }

    if (strc14C->qWinExtent > 0) {
        strc14C->qWinExtent -= Q(2);
        if (strc14C->qWinExtent <= 0) {
            strc14C->qWinExtent = 0;
            doneCount += 1;
        }
    } else {
        doneCount += 1;
    }
    gWindowRegs[2] = (((s32)strc14C->qWinTop >> 8) * WIN_RANGE(1, 1)) + ((s32)strc14C->qWinExtent >> 8);
    if (doneCount == 2) {
        if (((3 & ACTIVE_SAVE_PTR->featureUnlockBits) != 3) && ((ACTIVE_PLAY_MODE != GAME_MODE_MP_STORY_COOP) || (gStageData.creditsAsLinkGuest != 1))
            && (gStageData.creditsAsLinkGuest != 1)) {
            for (zoneIndex = 0; zoneIndex < 7; zoneIndex++) {
                for (slot = 0; slot < 4; slot++) {
                    if (4 & ACTIVE_SAVE_PTR->medalBits[zoneIndex][slot]) {
                        medalCount += 1;
                    }
                }
            }

            if (!(1 & ACTIVE_SAVE_PTR->featureUnlockBits)) {
                unlockKind = 1;
                goto block_23;
            }
            if (medalCount == 0x1C) {
                unlockKind = 2;
            block_23:
                CreditsEndBg_Create(unlockKind);
                Tasks_Kill(gRunningTask);
                return;
            }
            goto block_24;
        }
    block_24:
        gRunningTask->entryFn = CreditsEndScreen_TaskLaunchIntro;
    }
}

void CreditsEndScreen_DrawLabel(CreditsEndScreenState *strc14C)
{
    {
        SpriteInstance *s = &strc14C->sprIconA;
        s->x = I(strc14C->qSpriteBX);
        s->y = I(strc14C->qSpriteBY);

        if (strc14C->language != LANG_JA) {
            s->y -= 4;
        }

        SpriteDraw_Emit(s);
    }

    if (strc14C->language != LANG_JA) {
        SpriteInstance *s = &strc14C->sprIconB;
        s->x = I(strc14C->qSpriteBX);
        s->y = I(strc14C->qSpriteBY) + 10;
        SpriteDraw_Emit(s);
    }
}

void CreditsEndBg_Create(u8 param0)
{
    CreditsEndBgState *strcD4;
    gDisplayControl = 0x1040;
    strcD4 = TASK_PAYLOAD(Tasks_Spawn(CreditsEndBg_TaskLoadScreen, sizeof(CreditsEndBgState), 0x100U, 0U, CreditsEndBg_OnDestroy));
    strcD4->initDone = param0;
    strcD4->frameTimer = 0;
    strcD4->qX = 0x7800;
    strcD4->qY = 0x5000;
    strcD4->reserved10 = 0;
    strcD4->reserved14 = 0;
    strcD4->qBgScrollX = 0;
    strcD4->qBgScrollY = 0;
    strcD4->qWaveA = 0;
    strcD4->phase = 0;
    strcD4->qFadeLevel = 0;
    strcD4->qWaveB = 0;
    gDisplayControl |= DISPCNT_WIN0_ON;
    gWindowRegs[WINREG_WIN0H] = WIN_RANGE(0, DISPLAY_WIDTH);
    gWindowRegs[WINREG_WIN0V] = WIN_RANGE(0, DISPLAY_HEIGHT);
    gWindowRegs[4] |= 0x3F;
    gWindowRegs[5] |= 0x1F;
    gBlendRegs.ctrlBits = 0x3FFF;
    gBlendRegs.fadeAmount = 0x10;
}

void CreditsEndBg_TaskLoadScreen(void)
{
    CreditsEndBgState *strcD4 = TASK_PAYLOAD(gRunningTask);
    u32 lang = ACTIVE_SAVE_PTR->language;
    BgLayerState *bg0;
    BgLayerState *bg1;
    s32 langRowOffset;
    u16 unusedValue;
    u32 unusedValue2;
    u8 unusedValue3;
    u8 unusedValue4;

    if (strcD4->frameTimer == 0) {
        u8 *objVram = OBJ_VRAM0;
        SpriteInstance *s = &strcD4->spr;
        s->tiles = objVram;
        objVram += kCreditsChaoAnim.tileCount;
        s->animId = kCreditsChaoAnim.animId; // ANIMATION_MP_SINGLEPAK_TRANSFER_SCREEN_CHAO
        s->variant = kCreditsChaoAnim.variant;
        s->lastVariantId = -1;
        s->x = I(strcD4->qX);
        s->y = I(strcD4->qY);
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        s->hitboxSlots[0].index = -1;
        SpriteAnim_Step(s);

        gDisplayControl |= 0x200;
        gBgControlRegs[1] = 0x602;
        gBgScrollShadow[1][0] = 0;
        gBgScrollShadow[1][1] = 0;
        bg1 = &strcD4->bgB;
        bg1->tileGfx.dstAddr = BG_CHAR_ADDR(0);
        bg1->tileGfx.animId = 0;
        bg1->vramMap = BG_SCREEN_ADDR(6);
        bg1->reserved18 = 0;
        bg1->reserved1A = 0;
        bg1->mapAssetId = TILEMAP_CREDITS_BG1_C;
        bg1->srcTileX = 0;
        bg1->srcTileY = 0;
        bg1->destTileX = 0;
        bg1->destTileY = 0;
        bg1->viewTilesX = 0x20;
        bg1->viewTilesY = 0x20;
        bg1->paletteOffset = 0;
        bg1->flags = 1;
        BgLayer_RenderTilemap(bg1);
    } else if (strcD4->frameTimer == 1) {
        gBgControlRegs[0] = BGCNT_SCREENBASE(14) | BGCNT_CHARBASE(1) | BGCNT_16COLOR | BGCNT_PRIORITY(0);
        gDisplayControl |= 0x100;
        gBgScrollShadow[0][0] = 0;
        gBgScrollShadow[0][1] = 0;
        bg0 = &strcD4->bgA;
        langRowOffset = 0;

        // TODO(Jace): I couldn't get this to match using a switch-case, but it just isn't one?
        if (strcD4->initDone == 0 || strcD4->initDone == 3) {
            langRowOffset = 0xC;
        } else if (strcD4->initDone != 1) {
            if (strcD4->initDone == 2) {
                langRowOffset = 6;
            }
        }

        {
            bg0->tileGfx.dstAddr = BG_CHAR_ADDR(1);
            bg0->tileGfx.animId = 0;
            bg0->vramMap = BG_SCREEN_ADDR(14);
            bg0->reserved18 = 0;
            bg0->reserved1A = 0;
            bg0->mapAssetId = kCreditsEndTilemaps[langRowOffset + lang];
            bg0->srcTileX = 0;
            bg0->srcTileY = 0;
            bg0->destTileX = 0;
            bg0->destTileY = 0;
            bg0->viewTilesX = 0x20;
            bg0->viewTilesY = 0x20;
            bg0->paletteOffset = 0;
            bg0->flags = 0;
            BgLayer_RenderTilemap(bg0);
        }

        gDisplayControl |= DISPCNT_BG2_ON;
        gBgControlRegs[2] = BGCNT_SCREENBASE(29) | BGCNT_CHARBASE(3) | BGCNT_16COLOR | BGCNT_PRIORITY(1);
        gBgScrollShadow[2][0] = 0;
        gBgScrollShadow[2][1] = 0;
        {
            BgLayerState *bg2 = &strcD4->bgB;
            bg2->tileGfx.dstAddr = BG_CHAR_ADDR(3);
            bg2->tileGfx.animId = 0;
            bg2->vramMap = BG_SCREEN_ADDR(29);
            bg2->reserved18 = 0;
            bg2->reserved1A = 0;
            bg2->mapAssetId = kCreditsEndTilemaps[19];
            bg2->srcTileX = 0;
            bg2->srcTileY = 0;
            bg2->destTileX = 0;
            bg2->destTileY = 0;
            bg2->viewTilesX = 0x20;
            bg2->viewTilesY = 0x20;
            bg2->paletteOffset = 0;
            bg2->flags = 2;
            BgLayer_RenderTilemap(bg2);
        }
    } else if (strcD4->frameTimer == 2) {
        if ((strcD4->initDone == 0) || (strcD4->initDone == 3)) {
            gDisplayControl |= DISPCNT_BG3_ON;
            gBgControlRegs[3] = BGCNT_SCREENBASE(22) | BGCNT_CHARBASE(2) | BGCNT_16COLOR | BGCNT_PRIORITY(0);
            gBgScrollShadow[3][0] = 0;
            gBgScrollShadow[3][1] = 0;
            {
                BgLayerState *bg3 = &strcD4->bgB;
                bg3->tileGfx.dstAddr = BG_CHAR_ADDR(2);
                bg3->tileGfx.animId = 0;
                bg3->vramMap = BG_SCREEN_ADDR(22);
                bg3->reserved18 = 0;
                bg3->reserved1A = 0;
                bg3->mapAssetId = kCreditsEndTilemaps[18];
                bg3->srcTileX = 0;
                bg3->srcTileY = 0;
                bg3->destTileX = 0;
                bg3->destTileY = 0;
                bg3->viewTilesX = 0x20;
                bg3->viewTilesY = 0x20;
                bg3->paletteOffset = 0;
                bg3->flags = BGLAYER_FLAGS_SLOT(3);
                BgLayer_RenderTilemap(bg3);
            }
        }
        gBgPaletteShadow[0] = 0;
        gCoreFlags |= SYS_FLAG_BG_PAL_DIRTY;
        strcD4->frameTimer = 0;
        if (0x10000 & gCoreFlags) {
            PaletteFilter_UploadBgThroughMap(kCreditsEndPalette, 0U, (sizeof(kCreditsEndPalette) - (16 * sizeof(ColorBits))) / sizeof(ColorBits));
        } else {
            DmaCopy16(3, kCreditsEndPalette, gBgPaletteShadow, sizeof(kCreditsEndPalette) - (16 * sizeof(ColorBits)));
            gCoreFlags |= SYS_FLAG_BG_PAL_DIRTY;
        }
        gRunningTask->entryFn = CreditsEndBg_TaskFadeIn;
        return;
    }

    strcD4->frameTimer += 1;
}

void CreditsEndBg_TaskFadeIn(void)
{
    CreditsEndBgState *strcD4 = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s;

    if (strcD4->phase == 0) {
        gDisplayControl |= DISPCNT_WIN0_ON;
        gWindowRegs[WINREG_WIN0H] = WIN_RANGE(0, DISPLAY_WIDTH);
        gWindowRegs[WINREG_WIN0V] = WIN_RANGE(0, DISPLAY_HEIGHT);
        gWindowRegs[4] |= 0x3F;
        gWindowRegs[5] |= 0x1F;
        gBlendRegs.ctrlBits = 0x3FFF;
        gBlendRegs.fadeAmount = 0x10;
        strcD4->qFadeLevel = 0x1000U;
        strcD4->phase = 1;
        gBgScrollShadow[0][0] = 0;
        gBgScrollShadow[0][1] = 0;
        gBgScrollShadow[1][0] = 0;
        gBgScrollShadow[1][1] = 0;
        gBgScrollShadow[2][0] = 0;
        gBgScrollShadow[2][1] = 0;
        gBgScrollShadow[3][0] = 0;
        gBgScrollShadow[3][1] = 0;
    }
    CreditsEndBg_UpdateSpritePos(strcD4);
    CreditsEndBg_UpdateWave(strcD4);
    CreditsEndBg_ScrollBackground(strcD4);
    s = &strcD4->spr;
    s->x = I(strcD4->qX);
    s->y = I(strcD4->qY);
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
    if (gBlendRegs.fadeAmount != 0) {
        gBlendRegs.fadeAmount = I(strcD4->qFadeLevel);
        strcD4->qFadeLevel -= Q(1);
        return;
    }
    gBlendRegs.fadeAmount = gBlendRegs.fadeAmount;
    m4aMPlayAllStop();
    if (strcD4->initDone == 3) {
        m4aSongNumStart(SFX_CREDITS_SCENE_E);
    } else {
        m4aSongNumStart(SFX_CREDITS_SCENE_F);
    }
    gRunningTask->entryFn = CreditsEndBg_TaskWaitInput;
}

// TODO: Match without goto!
void CreditsEndBg_TaskFadeOut(void)
{
    CreditsEndBgState *strcD4 = TASK_PAYLOAD(gRunningTask);
    CreditsEndBgState *unusedValue;
    SpriteInstance *s;
    u8 unusedValue2;
    u8 zoneIndex;
    u8 slot;
    u8 medalCount;

    if (strcD4->phase != 0) {
        gDisplayControl |= DISPCNT_WIN0_ON;
        gWindowRegs[WINREG_WIN0H] = WIN_RANGE(0, DISPLAY_WIDTH);
        gWindowRegs[WINREG_WIN0V] = WIN_RANGE(0, DISPLAY_HEIGHT);
        gWindowRegs[4] |= 0x3F;
        gWindowRegs[5] |= 0x1F;
        gBlendRegs.ctrlBits = 0x3FFF;
        strcD4->qFadeLevel = 0;
        strcD4->phase = 0;
    }
    CreditsEndBg_UpdateSpritePos(strcD4);
    CreditsEndBg_UpdateWave(strcD4);
    CreditsEndBg_ScrollBackground(strcD4);
    s = &strcD4->spr;
    s->x = I(strcD4->qX);
    s->y = I(strcD4->qY);
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
    if (gBlendRegs.fadeAmount < 0x10) {
        gBlendRegs.fadeAmount = (u16)((u16)strcD4->qFadeLevel >> 8);
        strcD4->qFadeLevel += 0x100;
    } else {
        gBlendRegs.fadeAmount = 0x10;
        unusedValue2 = strcD4->initDone;
        if (strcD4->initDone == 1) {
            medalCount = 0;
            for (zoneIndex = 0; zoneIndex < COURSE_ZONE_COUNT; zoneIndex++) {
                for (slot = 0; slot < ARRAY_COUNT(ACTIVE_SAVE_PTR->medalBits[0]); slot++) {
                    if (4 & ACTIVE_SAVE_PTR->medalBits[zoneIndex][slot]) {
                        medalCount += 1;
                    }
                }
            }

            ACTIVE_SAVE_PTR->featureUnlockBits |= 1;
            SaveGame_WriteIfChanged();
            if (medalCount == 0x1C) {
                CreditsEndBg_Create(2U);
                goto TaskDest;
            }
            strcD4->frameTimer = 0;
            gRunningTask->entryFn = CreditsEndBg_TaskLaunchIntro;
        } else if (strcD4->initDone == 2) {
            ACTIVE_SAVE_PTR->featureUnlockBits |= 2;
            SaveGame_WriteIfChanged();
            strcD4->frameTimer = 0;
            gRunningTask->entryFn = CreditsEndBg_TaskLaunchIntro;
            return;
        } else if (strcD4->initDone == 0) {
            Tasks_KillByPriorityRange(0U, 0xFFFFU);
            BG_UPDATE_QUEUE_STALL();
            gBgSpriteListCount = 0;
            VRAM_COPY_QUEUE_STALL();
            StageEntry_WarpToLevel(LEVEL_ID_OF(gStageData.zone, 2), 4);
            return;
        } else {
            MainMenu_Create(3, 1U);
        TaskDest:
            Tasks_Kill(gRunningTask);
            return;
        }
    }
}

void CreditsEndBg_TaskWaitInput(void)
{
    CreditsEndBgState *strcD4 = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s;
    s16 unusedValue;
    s16 unusedValue2;
    u8 unusedValue3;

    CreditsEndBg_UpdateSpritePos(strcD4);
    CreditsEndBg_UpdateWave(strcD4);
    CreditsEndBg_ScrollBackground(strcD4);
    s = &strcD4->spr;
    s->x = I(strcD4->qX);
    s->y = I(strcD4->qY);
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    if (strcD4->initDone == 0 || strcD4->initDone == 3) {
        if (strcD4->initDone == 0) {
            if (strcD4->frameTimer < 120) {
                strcD4->frameTimer += 1;
            } else {
                strcD4->frameTimer = 120;
            }
        } else if (strcD4->initDone == 3) {
            strcD4->frameTimer = 120;
        }

        if ((strcD4->frameTimer >= 120) && (A_BUTTON & gKeysDown)) {
            gRunningTask->entryFn = CreditsEndBg_TaskFadeOut;
        }
    } else {
        if (++strcD4->frameTimer > 0x012C) {
            gRunningTask->entryFn = CreditsEndBg_TaskFadeOut;
        }
    }
}

void CreditsFlyer_OnDestroy(TaskNode *t) { }

void CreditsFlyer_TaskFlyIn(void)
{
    CreditsFlyerState *strc40_A = TASK_PAYLOAD(gRunningTask);
    CreditsFlyer_Draw(strc40_A);
    if (CreditsFlyer_StepToTarget(strc40_A) == 1) {
        gRunningTask->entryFn = CreditsFlyer_TaskHover;
    }
}

void CreditsFlyer_TaskHover(void)
{
    CreditsFlyerState *strc40_A = TASK_PAYLOAD(gRunningTask);
    CreditsFlyer_StepHover(strc40_A);
    CreditsFlyer_Draw(strc40_A);
    if ((*strc40_A->sceneStepPtr >= 15) && (gBlendRegs.fadeAmount == 0x10)) {
        Tasks_Kill(gRunningTask);
    }
}

void CreditsFlyer_Draw(CreditsFlyerState *strc40_A)
{
    SpriteInstance *s;

    s = &strc40_A->spr;
    s->x = (s16)((s32)strc40_A->qX >> 8);
    s->y = (s16)((s32)strc40_A->qY >> 8);
    SpriteDraw_Emit(s);
    SpriteAnim_Step(s);
}

bool32 CreditsHover_StepToPosition(CreditsHoverState *strc40_B)
{
    s32 curX;
    s32 nextX;
    s32 curY;
    s32 nextY;

    curX = strc40_B->qX;
    if ((curX > 0x1DFF) || (nextX = curX + 0x100, strc40_B->qX = nextX, (nextX > 0x1DFF))) {
        strc40_B->qX = 0x1E00;
        return 1U;
    }
    curY = strc40_B->qY;
    if ((curY <= 0x2800) || (nextY = curY - 0x40, strc40_B->qY = nextY, (nextY <= 0x2800))) {
        strc40_B->qY = 0x2800;
        return 1U;
    }
    return 0U;
}

void CreditsHover_OnDestroy(TaskNode *t) { }

void CreditsBanner_TaskSlide(void)
{
    CreditsBannerState *strc100 = TASK_PAYLOAD(gRunningTask);
    CreditsBanner_Draw(strc100);
    if (*strc100->sceneStepPtr < 20) {
        CreditsBanner_StepSlideIn(strc100);
    } else if (CreditsBanner_StepSlideOut(strc100) == 1) {
        Tasks_Kill(gRunningTask);
    }
}

bool32 CreditsBanner_StepSlideIn(CreditsBannerState *strc100)
{
    if (strc100->qX >= 0) {
        strc100->qX = 0;
        return TRUE;
    } else {
        strc100->qX += 0x700;
        if (strc100->qX <= 0) {
            return FALSE;
        } else {
            strc100->qX = 0;
            return TRUE;
        }
    }
}

bool32 CreditsBanner_StepSlideOut(CreditsBannerState *banner)
{
    s32 unusedValue;
    s32 unusedValue2;

    unusedValue = banner->qX;
    if (banner->qX <= -Q(210)) {
        banner->qX = -Q(210);
        return 1;
    } else {
        banner->qX -= Q(5);
        if (banner->qX >= -Q(210)) {
            return FALSE;
        } else {
            banner->qX = -Q(210);
            return 1;
        }
    }
}

void CreditsBanner_OnDestroy(TaskNode *task) { }

void CreditsTitleCard_OnDestroy(TaskNode *task) { }

void CreditsTitleCard_TaskHold(void)
{
    CreditsTitleCardState *strc54 = TASK_PAYLOAD(gRunningTask);
    u16 unusedValue;

    if (++strc54->frameTimer > 0x012C) {
        strc54->frameTimer = 0;
        gRunningTask->entryFn = CreditsTitleCard_TaskFadeOut;
    }
}

void CreditsTextScreen_OnDestroy(TaskNode *t) { }

void CreditsTextScreen_TaskInit(void)
{
    CreditsTextScreenState *strc48_C = TASK_PAYLOAD(gRunningTask);
    CreditsTextScreen_DrawBackground(strc48_C);
    gRunningTask->entryFn = CreditsTextScreen_TaskFadeIn;
}

void CreditsTextScreen_TaskWait(void)
{
    CreditsTextScreenState *strc48_C = TASK_PAYLOAD(gRunningTask);

    strc48_C->frameTimer += 2;
    if (strc48_C->frameTimer > 0xB4) {
        gRunningTask->entryFn = CreditsTextScreen_TaskDispatch;
    }
}

void CreditsTextScreen_TaskLaunchIntroUnlocked(void)
{
    CreditsTextScreenState *strc48_C = TASK_PAYLOAD(gRunningTask);
    u16 unusedValue;

    if (++strc48_C->frameTimer >= 0xB4) {
        TASKS_DESTROY_EVERY();
        BG_UPDATE_QUEUE_STALL();
        gBgSpriteListCount = 0;
        VRAM_COPY_QUEUE_STALL();
        Game_StartOpening();
    }
}

void CreditsTextScreen_TaskDestroy(void) { Tasks_Kill(gRunningTask); }

void CreditsTextScreen_TaskLaunchIntro(void)
{
    CreditsTextScreenState *strc48_C = TASK_PAYLOAD(gRunningTask);
    u16 unusedValue;

    if (++strc48_C->frameTimer >= 0xB4) {
        TASKS_DESTROY_EVERY();
        BG_UPDATE_QUEUE_STALL();
        gBgSpriteListCount = 0;
        VRAM_COPY_QUEUE_STALL();
        Game_StartOpening();
    }
}

void CreditsEndScreen_OnDestroy(TaskNode *t) { }

void CreditsEndScreen_TaskHold(void)
{
    CreditsEndScreenState *strc14C = TASK_PAYLOAD(gRunningTask);
    u16 unusedValue;
    u16 unusedValue2;

    CreditsEndScreen_DrawFrame(strc14C);
    CreditsEndScreen_DrawLabel(strc14C);
    if (++strc14C->frameTimer > 180) {
        strc14C->frameTimer = 0U;
        gRunningTask->entryFn = CreditsEndScreen_TaskFadeOut;
    }
}

void CreditsEndScreen_TaskLaunchIntro(void)
{
    CreditsEndScreenState *strc14C = TASK_PAYLOAD(gRunningTask);

    if (++strc14C->frameTimer >= 180) {
        TASKS_DESTROY_EVERY();
        BG_UPDATE_QUEUE_STALL();
        gBgSpriteListCount = 0;
        VRAM_COPY_QUEUE_STALL();
        Game_StartOpening();
    }
}

void CreditsEndScreen_DrawFrame(CreditsEndScreenState *strc14C)
{
    SpriteInstance *s;
    u8 i;

    for (i = 0; i < ARRAY_COUNT(strc14C->sprBanner); i++) {
        s = &strc14C->sprBanner[i];
        s->x = (s16)((s32)strc14C->qSpriteAX >> 8);
        s->y = (s16)((s32)strc14C->qSpriteAY >> 8);
        SpriteDraw_Emit(s);
    }
}

bool32 CreditsEndScreen_StepBackgroundScroll(CreditsEndScreenState *strc14C)
{
    if (strc14C->qBgScrollY < 0) {
        strc14C->qBgScrollY += (strc14C->speed << 8);
        if (strc14C->qBgScrollY >= 0) {
            strc14C->qBgScrollY = 0;
            return 1U;
        }
    }

    return 0U;
}

bool32 CreditsEndScreen_StepFrameRise(CreditsEndScreenState *strc14C)
{
    s32 unusedValue;

    if (strc14C->qSpriteAY >= 0x7000) {
        strc14C->qSpriteAY -= 0x80;
        strc14C->qSpriteAY -= (strc14C->speed << 7);
        if (strc14C->qSpriteAY <= 0x7000) {
            strc14C->qSpriteAY = 0x7000;
            return 1U;
        }
    }
    return 0U;
}

void CreditsEndBg_OnDestroy(TaskNode *task) { }

void CreditsEndBg_TaskLaunchIntro(void)
{
    CreditsEndBgState *strcD4 = TASK_PAYLOAD(gRunningTask);

    if (++strcD4->frameTimer > 0xB3) {
        TASKS_DESTROY_EVERY();
        BG_UPDATE_QUEUE_STALL();
        gBgSpriteListCount = 0;
        VRAM_COPY_QUEUE_STALL();
        Game_StartOpening();
    }
}

void CreditsEndBg_UpdateWave(CreditsEndBgState *strcD4)
{
    u16 *offsetY;
    u16 line = 0;
    u16 sinVal;
    strcD4->qWaveB += 0x90;

    sinVal = (SIN((I(strcD4->qWaveB) & 0xFF) * 4) >> 12) - 5;
    gCoreFlags |= 4;
    gHBlankDmaDest = (void *)&REG_BG2VOFS;
    gHBlankDmaBytes = sizeof(REG_BG2VOFS);
    offsetY = gHBlankScrollFront;

    for (line = 0; line < DISPLAY_HEIGHT; line++) {
        if (line >= 100) {
            *offsetY = sinVal;
        } else {
            *offsetY = 0U;
        }
        offsetY++;
    }
}

void CreditsEndBg_ScrollBackground(CreditsEndBgState *strcD4)
{
    strcD4->qBgScrollX += Q(0.75);
    strcD4->qBgScrollY -= Q(0.75);
    gBgScrollShadow[1][0] = I(strcD4->qBgScrollX);
    gBgScrollShadow[1][1] = I(strcD4->qBgScrollY);
}

void CreditsEndBg_UpdateSpritePos(CreditsEndBgState *strcD4)
{
    strcD4->qWaveA += Q(2.125);
    strcD4->qX = Q(120);
    {
        s32 sinVal = SIN_AS_Q8((I(strcD4->qWaveA) & 0xFF) * 4) * 8;
        strcD4->qY = sinVal + Q(122);
    }
}

void CreditsNameRoll_Create(u8 a)
{
    CreditsNameRollState *strc62C;

    strc62C = TASK_PAYLOAD(Tasks_Spawn(CreditsNameRoll_TaskLoadGlyphs, sizeof(CreditsNameRollState), 0x100U, 0U, CreditsNameRoll_OnDestroy));
    strc62C->firstIndex = 0;
    strc62C->reserved4 = 0;
    strc62C->vramCursor = OBJ_VRAM0;
    strc62C->qOffsetA = 0;
    strc62C->qOffsetB = 0;
    strc62C->batch = 0;
    strc62C->mode = a;

    if (FLAGS_PALETTE_FILTER_OBJ & gCoreFlags) {
        PaletteFilter_UploadObjThroughMap(kCreditsObjPaletteB, 0x70U, 0x10U);
    } else {
        DmaCopy16(3, kCreditsObjPaletteB, &gObjPaletteShadow[0x70], 16 * sizeof(ColorBits));
        gCoreFlags |= SYS_FLAG_OBJ_PAL_DIRTY;
    }

    if (FLAGS_PALETTE_FILTER_OBJ & gCoreFlags) {
        PaletteFilter_UploadObjThroughMap(kCreditsObjPaletteA, 0xE0U, 0x10U);
    } else {
        DmaCopy16(3, kCreditsObjPaletteA, &gObjPaletteShadow[0xE0], 16 * sizeof(ColorBits));
        gCoreFlags |= SYS_FLAG_OBJ_PAL_DIRTY;
    }
}

void CreditsNameRoll_TaskLoadGlyphs(void)
{
    CreditsNameRollState *strc62C = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *glyphSprite;
    SpriteInstance *periodSprite;
    SpriteInstance *ampersandSprite;
    SpriteInstance *openParenSprite;
    SpriteInstance *closeParenSprite;
    SpriteInstance *hyphenSprite;
    s32 unusedValue;
    u8 unusedValue2;
    u8 glyphIndex;

    for (glyphIndex = strc62C->firstIndex; glyphIndex < (strc62C->firstIndex + 10); glyphIndex++) {
        glyphSprite = &strc62C->sprLines[glyphIndex];
        glyphSprite->tiles = strc62C->vramCursor;
        strc62C->vramCursor += kCreditsRoleAnim.tileCount << 5;
        glyphSprite->animId = kCreditsRoleAnim.animId;
        glyphSprite->variant = glyphIndex + kCreditsRoleAnim.variant;
        glyphSprite->lastVariantId = -1;
        glyphSprite->x = 0;
        glyphSprite->y = 0;
        glyphSprite->oamOrderBits = 0x200;
        glyphSprite->scriptPos = 0;
        glyphSprite->qFrameTimer = 0;
        glyphSprite->playbackRate = 0x10;
        glyphSprite->paletteSlot = 0;
        glyphSprite->frameFlags = 0x80;
        SpriteAnim_Step(glyphSprite);
    }
    strc62C->firstIndex += 10;
    if (strc62C->firstIndex < 30) {
        return;
    }
    periodSprite = &strc62C->sprLines[strc62C->firstIndex];
    periodSprite->tiles = strc62C->vramCursor;
    strc62C->vramCursor = (u8 *)(strc62C->vramCursor + 0x20);
    periodSprite->animId = 0x462;
    periodSprite->variant = 0xE;
    periodSprite->lastVariantId = -1;
    periodSprite->x = 0;
    periodSprite->y = 0;
    periodSprite->oamOrderBits = 0x200;
    periodSprite->scriptPos = 0;
    periodSprite->qFrameTimer = 0;
    periodSprite->playbackRate = 0x10;
    periodSprite->paletteSlot = 0;
    periodSprite->frameFlags = 0x80;
    SpriteAnim_Step(periodSprite);
    strc62C->firstIndex += 1;

    ampersandSprite = &strc62C->sprLines[strc62C->firstIndex];
    ampersandSprite->tiles = strc62C->vramCursor;
    strc62C->vramCursor = (u8 *)(strc62C->vramCursor + 0x40);
    ampersandSprite->animId = 0x462;
    ampersandSprite->variant = 6;
    ampersandSprite->lastVariantId = -1;
    ampersandSprite->x = 0;
    ampersandSprite->y = 0;
    ampersandSprite->oamOrderBits = 0x200;
    ampersandSprite->scriptPos = 0;
    ampersandSprite->qFrameTimer = 0;
    ampersandSprite->playbackRate = 0x10;
    ampersandSprite->paletteSlot = 0;
    ampersandSprite->frameFlags = 0x80;
    SpriteAnim_Step(ampersandSprite);
    strc62C->firstIndex += 1;

    openParenSprite = &strc62C->sprLines[strc62C->firstIndex];
    openParenSprite->tiles = strc62C->vramCursor;
    strc62C->vramCursor = (u8 *)(strc62C->vramCursor + 0x40);
    openParenSprite->animId = 0x462;
    openParenSprite->variant = 8;
    openParenSprite->lastVariantId = -1;
    openParenSprite->x = 0;
    openParenSprite->y = 0;
    openParenSprite->oamOrderBits = 0x200;
    openParenSprite->scriptPos = 0;
    openParenSprite->qFrameTimer = 0;
    openParenSprite->playbackRate = 0x10;
    openParenSprite->paletteSlot = 0;
    openParenSprite->frameFlags = 0x80;
    SpriteAnim_Step(openParenSprite);
    strc62C->firstIndex += 1;

    closeParenSprite = &strc62C->sprLines[strc62C->firstIndex];
    closeParenSprite->tiles = strc62C->vramCursor;
    strc62C->vramCursor = (u8 *)(strc62C->vramCursor + 0x40);
    closeParenSprite->animId = 0x462;
    closeParenSprite->variant = 9;
    closeParenSprite->lastVariantId = -1;
    closeParenSprite->x = 0;
    closeParenSprite->y = 0;
    closeParenSprite->oamOrderBits = 0x200;
    closeParenSprite->scriptPos = 0;
    closeParenSprite->qFrameTimer = 0;
    closeParenSprite->playbackRate = 0x10;
    closeParenSprite->paletteSlot = 0;
    closeParenSprite->frameFlags = 0x80;
    SpriteAnim_Step(closeParenSprite);
    strc62C->firstIndex += 1;

    hyphenSprite = &strc62C->sprLines[strc62C->firstIndex];
    hyphenSprite->tiles = strc62C->vramCursor;
    strc62C->vramCursor = (u8 *)(strc62C->vramCursor + 0x40);
    hyphenSprite->animId = 0x462;
    hyphenSprite->variant = 0xD;
    hyphenSprite->lastVariantId = -1;
    hyphenSprite->x = 0;
    hyphenSprite->y = 0;
    hyphenSprite->oamOrderBits = 0x200;
    hyphenSprite->scriptPos = 0;
    hyphenSprite->qFrameTimer = 0;
    hyphenSprite->playbackRate = 0x10;
    hyphenSprite->paletteSlot = 0;
    hyphenSprite->frameFlags = 0x80;
    SpriteAnim_Step(hyphenSprite);
    strc62C->firstIndex = 0U;

    gRunningTask->entryFn = CreditsNameRoll_TaskLoadLabels;
}

void CreditsNameRoll_TaskLoadLabels(void)
{
    CreditsNameRollState *strc62C = TASK_PAYLOAD(gRunningTask);
    s32 unusedValue;
    u8 labelIndex;

    for (labelIndex = 0; labelIndex < ARRAY_COUNT(strc62C->sprExtras); labelIndex++) {
        SpriteInstance *labelSprite = &strc62C->sprExtras[labelIndex];
        labelSprite->tiles = strc62C->vramCursor;
        strc62C->vramCursor += kCreditsRoleAnims[labelIndex].tileCount << 5;
        labelSprite->animId = kCreditsRoleAnims[labelIndex].animId;
        labelSprite->variant = kCreditsRoleAnims[labelIndex].variant;
        labelSprite->lastVariantId = -1;
        labelSprite->x = 0;
        labelSprite->y = 0;
        labelSprite->oamOrderBits = 0x200;
        labelSprite->scriptPos = 0;
        labelSprite->qFrameTimer = 0;
        labelSprite->playbackRate = 0x10;
        labelSprite->paletteSlot = 0;
        labelSprite->frameFlags = 0x80;
        SpriteAnim_Step(labelSprite);
    }

    gRunningTask->entryFn = CreditsNameRoll_TaskScroll;
}

void CreditsNameRoll_TaskScroll(void)
{
    CreditsNameRollState *strc62C = TASK_PAYLOAD(gRunningTask);
    u8 unusedValue;
    u8 unusedValue2;

    CreditsNameRoll_UpdateBlendHBlank(strc62C);
    if (((strc62C->mode == 0) && (0x10 & ACTIVE_SAVE_PTR->progressFlags)) || ((strc62C->mode != 0) && (0x20 & ACTIVE_SAVE_PTR->progressFlags))) {
        if (8 & gHeldKeys) {
            TASKS_DESTROY_EVERY();
            BG_UPDATE_QUEUE_STALL();
            gBgSpriteListCount = 0;
            VRAM_COPY_QUEUE_STALL();
            CreditsTextScreen_Create(strc62C->mode + 2);
            return;
        }
    }
    strc62C->qOffsetB += 0x80;
    {
        s16 val = I(strc62C->qOffsetB) - 10;
        const CreditsNameEntry *credits = kCreditsStaffEntries;
        const CreditsNameEntry *credit = &credits[strc62C->firstIndex];
        if (val >= kCreditsStaffEntries[strc62C->firstIndex].startY) {
            if (credit->styleData[0] == 2) {
                CreditsNameRoll_SpawnLabel(strc62C->firstIndex, strc62C->batch, strc62C->sprExtras, &strc62C->qOffsetA, (s32 *)&strc62C->qOffsetB);
                strc62C->batch += 1;
            } else {
                CreditsNameRoll_SpawnLine(strc62C->firstIndex, strc62C->sprLines, &strc62C->qOffsetA, (s32 *)&strc62C->qOffsetB);
            }
            if (++strc62C->firstIndex > 0x7EU) {
                gRunningTask->entryFn = CreditsNameRoll_TaskScrollEnd;
            }
        }
    }
}

void CreditsNameRoll_TaskScrollEnd(void)
{
    u32 unusedValue;
    CreditsNameRollState *strc62C = TASK_PAYLOAD(gRunningTask);
    CreditsNameRoll_UpdateBlendHBlank(strc62C);

    if (((strc62C->mode == 0) && (0x10 & ACTIVE_SAVE_PTR->progressFlags)) || ((strc62C->mode != 0) && (0x20 & ACTIVE_SAVE_PTR->progressFlags))) {
        if (START_BUTTON & gHeldKeys) {
            TASKS_DESTROY_EVERY();
            BG_UPDATE_QUEUE_STALL();
            gBgSpriteListCount = 0;
            VRAM_COPY_QUEUE_STALL();
            CreditsTextScreen_Create(strc62C->mode + 2);
            return;
        }
    }

    strc62C->qOffsetB += 0x80;
    if ((strc62C->qOffsetB >> 8) >= (u16)kCreditsStaffEntries[0x7E].startY + 0x82) {
        CreditsNameRoll_CreateCongratulations(strc62C->mode);
        Tasks_Kill(gRunningTask);
    }
}

void CreditsNameRoll_UpdateBlendHBlank(CreditsNameRollState *UNUSED strc62C)
{
    u8 line;
    u8 arrIndex;
    u16 *hblankDataSrc;

    arrIndex = 0;
    gCoreFlags |= SYS_FLAG_HBLANK_BUFFER_COPY;
    gHBlankDmaDest = (void *)&REG_BLDALPHA;
    gHBlankDmaBytes = sizeof(REG_BLDALPHA);
    hblankDataSrc = gHBlankScrollFront;

    for (line = 0; line < 40; line++) {
        *hblankDataSrc = 0xFF00;
        hblankDataSrc++;
    }

    for (line = 40; line < 50; line++) {
        *hblankDataSrc = 0xF00;
        hblankDataSrc++;
    }

    for (line = 50; line < 65; line++) {
        *hblankDataSrc = kCreditsHBlankAlphaRamp[arrIndex];
        hblankDataSrc++;
        arrIndex += 1;
    }

    for (line = 65; line < 105; line++) {
        *hblankDataSrc = 0xF;
        hblankDataSrc++;
    }

    arrIndex = 0xE;
    for (line = 105; line < 120; line++) {
        *hblankDataSrc = kCreditsHBlankAlphaRamp[arrIndex];
        hblankDataSrc++;
        arrIndex -= 1;
    }

    for (line = 115; line < 131; line++) {
        *hblankDataSrc = 0xF00;
        hblankDataSrc++;
    }

    for (line = 130; line <= 160; line++) {
        *hblankDataSrc = 0xFF00;
        hblankDataSrc++;
    }
}

void CreditsEntryLine_TaskDisplay(void)
{
    s32 qHalf = Q(0.5);
    CreditsEntryLineState *strc130 = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s;
    s8 charIndex;
    u8 entryStyle;
    s8 txtChar;
    u32 encChar;

    for (charIndex = 0; charIndex < kCreditsStaffEntries[strc130->entryIndex].charCount; charIndex++) {
        txtChar = kCreditsStaffEntries[strc130->entryIndex].chars[charIndex];
        encChar = (u8)txtChar;

        if (encChar == 48) {
            strc130->positions[charIndex + 1].x = strc130->positions[charIndex].x + 0x800;
            strc130->positions[charIndex].y -= qHalf;
            continue;
        } else if (encChar == 46) {
            txtChar = 0x1E;
        } else if (encChar == 38) {
            txtChar = 0x1F;
        } else if (encChar == 40) {
            txtChar = 0x20;
        } else if (encChar == 41) {
            txtChar = 0x21;
        } else {
            if (encChar == 45) {
                txtChar = 0x22;
            } else {
                txtChar = kCreditsStaffEntries[strc130->entryIndex].chars[charIndex] - 0x41;
            }
        }

        s = &strc130->s[txtChar];
        s->x = strc130->x;
        if (charIndex != 0) {
            s->x += ((s32)strc130->positions[charIndex].x >> 8);
        }
        strc130->positions[charIndex + 1].x = strc130->positions[charIndex].x + (kCreditsGlyphAdvances[txtChar] << 8);
        s->y = strc130->yOffset + (strc130->positions[charIndex].y >> 8);
        strc130->positions[charIndex].y -= qHalf;
        entryStyle = kCreditsStaffEntries[strc130->entryIndex].styleData[0];
        if (entryStyle == 1) {
            s->paletteSlot = 8;
        } else if (entryStyle == 3) {
            s->paletteSlot = 0;
        } else {
            s->paletteSlot = 1;
        }
        SpriteDraw_Emit(s);
    }

    if (strc130->positions[0].y < 0x2D00) {
        Tasks_Kill(gRunningTask);
    }
}

void CreditsLetterRoll_TaskLoadSprites(void)
{
    CreditsLetterRollState *strc294 = TASK_PAYLOAD(gRunningTask);
    u8 letterIndex;
    u32 prevUnk1_0 = strc294->step;
    u8 prevUnk1 = prevUnk1_0;

    if (strc294->step < 15) {
        prevUnk1_0 += 5;
        strc294->step = prevUnk1_0;
        for (letterIndex = prevUnk1; letterIndex < strc294->step; letterIndex++) {
            SpriteInstance *s = &strc294->sprLetters[letterIndex];
            s->tiles = strc294->vramCursor;
            strc294->vramCursor += 0x80;
            s->animId = kCreditsLetterAnim.animId;
            s->variant = letterIndex + kCreditsLetterAnim.variant;
            s->lastVariantId = -1;
            s->x = kCreditsLetterPositions[letterIndex][0] + 0x38;
            s->y = kCreditsLetterPositions[letterIndex][1] + 0x84;
            s->oamOrderBits = 0;
            s->scriptPos = 0;
            s->qFrameTimer = 0;
            s->playbackRate = 0x10;
            s->paletteSlot = 0;
            s->frameFlags = 0;
            SpriteAnim_Step(s);
        }
    } else {
        SpriteInstance *s = &strc294->sprHead;
        s->tiles = strc294->vramCursor;
        strc294->vramCursor += 0x580;
        s->animId = ANIMATION_CREDITS_CONGRATULATIONS;
        s->variant = 0;
        s->lastVariantId = -1;
        s->x = I(strc294->qX);
        s->y = I(strc294->qY);
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
        strc294->step = 0;
        gRunningTask->entryFn = CreditsLetterRoll_TaskSlideIn;
    }
}

void CreditsLetterRoll_TaskSlideIn(void)
{
    CreditsLetterRollState *strc294 = TASK_PAYLOAD(gRunningTask);
    CreditsLetterRoll_DrawBanner(strc294);
    if (((strc294->mode == 0) && (0x10 & ACTIVE_SAVE_PTR->progressFlags)) || ((strc294->mode != 0) && (0x20 & ACTIVE_SAVE_PTR->progressFlags))) {
        if (START_BUTTON & gHeldKeys) {
            TASKS_DESTROY_EVERY();
            BG_UPDATE_QUEUE_STALL();
            gBgSpriteListCount = 0;
            VRAM_COPY_QUEUE_STALL();
            CreditsTextScreen_Create(strc294->mode + 2);
            return;
        }
    }

    if (CreditsLetterRoll_StepSlideIn(strc294) == 1) {
        m4aSongNumStart(SFX_VOICE_ANNOUNCER_CONGRATULATIONS);
        gRunningTask->entryFn = CreditsLetterRoll_TaskAnnounce;
    }
}

void CreditsLetterRoll_TaskAnnounce(void)
{
    CreditsLetterRollState *strc294 = TASK_PAYLOAD(gRunningTask);
    s16 unusedValue;
    s8 unusedValue2;
    u8 unusedValue3;
    u8 unusedValue4;

    if (--strc294->blinkTimer < 30) {
        CreditsLetterRoll_DrawBanner(strc294);
        if (strc294->blinkTimer < 0) {
            strc294->blinkTimer = 50;
        }
    }
    CreditsLetterRoll_DrawLetters(strc294);
    if (((strc294->mode == 0) && (0x10 & ACTIVE_SAVE_PTR->progressFlags)) || ((strc294->mode != 0) && (0x20 & ACTIVE_SAVE_PTR->progressFlags))) {
        if (START_BUTTON & gHeldKeys) {
            TASKS_DESTROY_EVERY();
            BG_UPDATE_QUEUE_STALL();
            gBgSpriteListCount = 0;
            VRAM_COPY_QUEUE_STALL();
            CreditsTextScreen_Create((u8)(strc294->mode + 2));
            return;
        }
    }

    if (strc294->step <= 0x12U) {
        if (++strc294->frameTimer == 0xA) {
            strc294->frameTimer = 0;
            if (++strc294->step > 0x13U) {
                strc294->step = 0x13;
            }
        }
    } else {
        gRunningTask->entryFn = CreditsLetterRoll_TaskHold;
    }
}

void CreditsLetterRoll_TaskHold(void)
{
    CreditsLetterRollState *strc294 = TASK_PAYLOAD(gRunningTask);
    s16 unusedValue;
    s8 unusedValue2;

    CreditsLetterRoll_DrawLetters(strc294);
    if (((strc294->mode == 0) && (0x10 & ACTIVE_SAVE_PTR->progressFlags)) || ((strc294->mode != 0) && (0x20 & ACTIVE_SAVE_PTR->progressFlags))) {
        if (8 & gHeldKeys) {
            Tasks_KillByPriorityRange(0U, 0xFFFFU);
            gBgUploadQueueRead = gBgUploadQueueWrite;
            gBgSpriteListCount = 0;
            gGfxUploadQueueRead = gGfxUploadQueueWrite;
            CreditsTextScreen_Create((u8)(strc294->mode + 2));
            return;
        }
    }

    if (++strc294->frameTimer > 120) {
        gDisplayControl |= DISPCNT_WIN0_ON;
        gWindowRegs[WINREG_WIN0H] = WIN_RANGE(0, DISPLAY_WIDTH);
        gWindowRegs[WINREG_WIN0V] = WIN_RANGE(0, DISPLAY_HEIGHT);
        gWindowRegs[4] |= 0x3F;
        gWindowRegs[5] |= 0x1F;
        gBlendRegs.ctrlBits = 0x3FFF;
        strc294->qFadeLevel = 0;
        gRunningTask->entryFn = CreditsLetterRoll_TaskFadeOut;
        return;
    }
    if (--strc294->blinkTimer < 30) {
        CreditsLetterRoll_DrawBanner(strc294);
        if ((s32)strc294->blinkTimer < 0) {
            strc294->blinkTimer = 0x32;
        }
    }
}

void CreditsLetterRoll_TaskFadeOut(void)
{
    CreditsLetterRollState *strc294 = TASK_PAYLOAD(gRunningTask);
    s16 unusedValue;
    s8 unusedValue2;

    if (((strc294->mode == 0) && (0x10 & ACTIVE_SAVE_PTR->progressFlags)) || ((strc294->mode != 0) && (0x20 & ACTIVE_SAVE_PTR->progressFlags))) {
        if (8 & gHeldKeys) {
            TASKS_DESTROY_EVERY();
            BG_UPDATE_QUEUE_STALL();
            gBgSpriteListCount = 0;
            VRAM_COPY_QUEUE_STALL();
            CreditsTextScreen_Create((u8)(strc294->mode + 2));
            return;
        }
    }

    if (gBlendRegs.fadeAmount > 0xFU) {
        gBlendRegs.fadeAmount = 0x10;
        CreditsTextScreen_Create(strc294->mode);
        Tasks_Kill(gRunningTask);
        return;
    }

    gBlendRegs.fadeAmount = (u16)((u16)strc294->qFadeLevel >> 8);
    strc294->qFadeLevel += 0x100;
    if (--strc294->blinkTimer <= 0x1D) {
        CreditsLetterRoll_DrawBanner(strc294);
        if (strc294->blinkTimer < 0) {
            strc294->blinkTimer = 0x32U;
        }
    }
    CreditsLetterRoll_DrawLetters(strc294);
}

void CreditsNameRoll_OnDestroy(TaskNode *task) { }

void CreditsNameRoll_SpawnLine(u8 entryIndex, SpriteInstance *sprArg1, s32 *qOffsetXPtr, s32 *qScrollYPtr)
{
    s32 unusedValue;
    u8 posIndex;
    CreditsEntryLineState *strc130 = TASK_PAYLOAD(Tasks_Spawn(CreditsEntryLine_TaskDisplay, sizeof(CreditsEntryLineState), 0x100U, 0U, CreditsEntryLine_OnDestroy));
    strc130->s = sprArg1;
    strc130->entryIndex = entryIndex;
    strc130->offsetXRef = qOffsetXPtr;
    strc130->scrollYRef = qScrollYPtr;
    strc130->x = (s32)kCreditsStaffEntries[strc130->entryIndex].startX;
    strc130->yOffset = 0;
    for (posIndex = 0; posIndex < ARRAY_COUNT(strc130->positions); posIndex++) {
        strc130->positions[posIndex].x = 0;
        strc130->positions[posIndex].y = 0x8200;
    }
}

void CreditsNameRoll_SpawnLabel(u8 entryIndex, u8 labelIndex, SpriteInstance *glyphSprites, s32 *qOffsetXPtr, s32 *qScrollYPtr)
{
    CreditsEntrySpriteState *label = TASK_PAYLOAD(Tasks_Spawn(CreditsEntrySprite_TaskDisplay, sizeof(CreditsEntrySpriteState), 0x100U, 0U, CreditsEntrySprite_OnDestroy));
    label->labelIndex = labelIndex;
    label->entryIndex = entryIndex;
    label->offsetXRef = qOffsetXPtr;
    label->scrollYRef = qScrollYPtr;
    label->qX = Q(kCreditsStaffEntries[label->entryIndex].startX);
    label->qY = 0x8200;
    label->s = glyphSprites;
}

void CreditsNameRoll_CreateCongratulations(u8 rollVariant)
{
    CreditsLetterRollState *strc294 = TASK_PAYLOAD(Tasks_Spawn(CreditsLetterRoll_TaskLoadSprites, sizeof(CreditsLetterRollState), 0x100U, 0U, CreditsLetterRoll_OnDestroy));
    strc294->mode = rollVariant;
    strc294->step = 0;
    strc294->frameTimer = 0;
    strc294->blinkTimer = 0x1E;
    strc294->qX = 0x7800;
    strc294->qY = 0x8C00;
    strc294->qFadeLevel = 0;
    strc294->vramCursor = OBJ_VRAM0;
}

void CreditsEntryLine_OnDestroy(TaskNode *task) { }

void CreditsEntrySprite_OnDestroy(TaskNode *task) { }

void CreditsEntrySprite_TaskDisplay(void)
{
    CreditsEntrySpriteState *strc18 = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *glyphSprite;
    s32 nextY;

    glyphSprite = &strc18->s[kCreditsSpriteIndexMap[strc18->labelIndex]];
    glyphSprite->x = (s16)((s32)strc18->qX >> 8);
    glyphSprite->y = (s16)((s32)strc18->qY >> 8);
    SpriteDraw_Emit(glyphSprite);
    nextY = strc18->qY - 0x80;
    strc18->qY = nextY;
    if (nextY <= 0x1DFF) {
        Tasks_Kill(gRunningTask);
    }
}

void CreditsLetterRoll_OnDestroy(TaskNode *t) { }

bool32 CreditsLetterRoll_StepSlideIn(CreditsLetterRollState *strc294)
{
    if (strc294->qY <= Q(20)) {
        strc294->qY = Q(20);
        return 1U;
    } else {
        strc294->qY -= Q(2);

        if (strc294->qY > Q(20)) {
            return 0U;
        } else {
            strc294->qY = Q(20);
            return 1U;
        }
    }
}

void CreditsLetterRoll_DrawBanner(CreditsLetterRollState *strc294)
{
    SpriteInstance *s = &strc294->sprHead;
    s->x = (s16)((s32)strc294->qX >> 8);
    s->y = (s16)((s32)strc294->qY >> 8);
    SpriteDraw_Emit(s);
}

void CreditsLetterRoll_DrawLetters(CreditsLetterRollState *strc294)
{
    SpriteInstance *s;
    s32 unusedValue;
    u8 letterIndex;

    for (letterIndex = 0; letterIndex < strc294->step; letterIndex++) {
        SpriteInstance *s = &strc294->sprLetters[kCreditsLetterSpriteOrder[letterIndex]];
        s->x = kCreditsLetterPositions[letterIndex][0] + 0x38;
        s->y = kCreditsLetterPositions[letterIndex][1] + 0x84;
        SpriteDraw_Emit(s);
    }
}
