#include "global.h"
#include "core.h"
#include "flags.h"
#include "malloc_ewram.h"
#include "malloc_vram.h"
#include "lib/m4a/m4a.h"
#include "stage_entry.h"
#include "palette_filter.h"
#include "game/game_over.h"
#include "game/notification_text.h"
#include "game/save.h" // LANG_COUNT
#include "game/sa3/stage/stage.h" // gStageData
#include "game/special_stage.h" // TitleScreen_Relaunch
#include "constants/songs.h"

typedef struct {
    /* 0x00 */ s32 readyForLine;
    /* 0x04 */ s32 reserved4;
    /* 0x08 */ u8 lineIndex;
    /* 0x08 */ u8 pad09;
    /* 0x08 */ u8 textId;
    /* 0x08 */ u16 waitFrames;
    /* 0x3C */ NotifTextState *textBuffer;
} NewGameOpeningEndingState;

typedef struct {
    /* 0x00 */ u8 phase;
    /* 0x00 */ s16 waitFrames;
    /* 0x00 */ s32 qX;
    /* 0x00 */ s32 qY;
    /* 0x0C */ SpriteInstanceHb2 sprFirst;
    /* 0x3C */ SpriteInstanceHb2 sprSecond;
} NewGameOpeningArrivalAState;

typedef struct {
    /* 0x00 */ u8 phase;
    /* 0x00 */ u8 pad01;
    /* 0x00 */ s16 waitFrames;
    /* 0x04 */ s32 qX;
    /* 0x08 */ s32 qY;
    /* 0x0C */ SpriteInstanceHb2 sprFirst;
    /* 0x3C */ SpriteInstanceHb2 sprSecond;
    /* 0x6C */ SpriteInstanceHb2 sprThird;
} NewGameOpeningArrivalBCState;

typedef struct {
    /* 0x00 */ u8 language;
    /* 0x00 */ u8 speakerIndex;
    /* 0x00 */ u8 pose;
    /* 0x00 */ u8 fadeSetupPending;
    /* 0x04 */ u16 qFadeY;
    /* 0x08 */ void *tileVram;
    /* 0x0C */ PointS32 qCharacterPos;
    /* 0x0C */ PointS32 reserved14;
    /* 0x0C */ PointS32 qBgScroll;
    /* 0x14 */ BgLayerState bgLayerA;
    /* 0x14 */ BgLayerState bgLayerB;
} NewGameOpeningResultState;

// TODO: struct is probably not used?
// Only used as arg for NewGameOpeningDialog_InitUnusedPanel(), which is itself unused.
// But NewGameOpeningDialog_InitPanelSprites() has a similar structure, so maybe it's an inline.
// NewGameOpeningDialog_InitPanelSprites() gets a (NewGameOpeningDialogState *) though, not NewGameOpeningUnusedPanelState.
typedef struct {
    /* 0x00 */ u8 pad00[0x20];
    /* 0x20 */ PointS32 qPanelPos;
    /* 0x00 */ u8 pad28[0x34];
    /* 0x5C */ SpriteInstance sprPanelA;
    /* 0x84 */ SpriteInstance sprPanelB;
} NewGameOpeningUnusedPanelState;

typedef struct {
    /* 0x00 */ u8 *pPose;
    /* 0x04 */ s32 *pAnchorX;
    /* 0x08 */ s32 *pAnchorY;
    /* 0x0C */ s32 qOffsetX;
    /* 0x10 */ s32 qOffsetY;
    /* 0x14 */ SpriteInstance sprParts[4];
} NewGameOpeningPortraitState;

typedef struct {
    /* 0x00 */ s32 readyForLine;
    /* 0x04 */ s32 qX;
    /* 0x08 */ s32 qY;
    /* 0x10 */ s32 *pTurnFlag;
    /* 0x10 */ u8 lineIndex;
    /* 0x14 */ u8 *reserved14;
    /* 0x18 */ u8 speakerIndex;
    /* 0x19 */ u8 textId;
    /* 0x1A */ u8 portraitPose;
    /* 0x1B */ u8 fadeSetupPending;
    /* 0x1B */ u16 qFadeY;
    /* 0x1B */ u16 pauseTimer;
    /* 0x28 */ PointS32 qPanelPos;
    /* 0x28 */ PointS32 qPortraitPos;
    /* 0x30 */ void **reserved30;
    /* 0x00 */ SpriteInstance sprPanelMain;
    /* 0x00 */ SpriteInstance sprPanelSecond;
    /* 0x00 */ SpriteInstance sprPanelThird;
    /* 0x00 */ SpriteInstance *spriteRefA;
    /* 0x00 */ SpriteInstance *spriteRefB;
    /* 0xB4 */ NotifTextState *textBuffer;
} NewGameOpeningDialogState;

typedef struct {
    /* 0x00 */ u8 speakerIndex;
    /* 0x00 */ u8 *pPose;
    /* 0x00 */ u16 holdFrames;
    /* 0x00 */ s32 *pAnchorX;
    /* 0x00 */ s32 *pAnchorY;
    /* 0x00 */ PointS32 qAccentOffset;
    /* 0x14 */ SpriteInstance sprBody[4];
    /* 0x14 */ SpriteInstance sprAccent[2];
    /* 0x14 */ SpriteInstance sprExtra;
} NewGameOpeningSpeakerState;

void NewGameOpeningDialog_Create(u8 speakerIndex);
void NewGameOpeningDialog_TaskPrintLine(void);
void NewGameOpeningDialog_InitPanelSprites(NewGameOpeningDialogState *strcB8);
void NewGameOpeningDialog_TaskWaitForReply(void);
void NewGameOpeningDialog_TaskFadeOut(void);
void NewGameOpeningDialog_DisplayPanel(NewGameOpeningDialogState *dialog);
void NewGameOpeningPortrait_Create(u8 *pPose, PointS32 *qPos);
void NewGameOpeningPortrait_Display(NewGameOpeningPortraitState *strcB4);
void NewGameOpeningSpeaker_Create(u8 *pPose, PointS32 *pAnchor, u8 speakerArg);
void NewGameOpeningSpeaker_Display(NewGameOpeningSpeakerState *strc134);
void NewGameOpeningDialog_InitUnusedPanel(NewGameOpeningUnusedPanelState *strcAC);
void NewGameOpeningReply_TaskPrintLine(void);
void NewGameOpeningReply_DisplayPanel(NewGameOpeningDialogState *strcB8);
void NewGameOpening_StartText(NotifTextState *notif, u8 textId, u16 startX, u16 startY, u8 *vram);
void NewGameOpening_Create(void);
bool32 NewGameOpeningDialog_SlidePanelIn(NewGameOpeningDialogState *strcB8);
s32 NewGameOpeningDialog_UpdatePortraitAnchor(NewGameOpeningDialogState *strcB8);
void NewGameOpeningResult_Create(u8 speakerIndex);
void NewGameOpeningEnding_Create(void);
void NewGameOpeningEnding_TaskShowLine(void);
void NewGameOpeningArrivalA_TaskInit(void);
void NewGameOpeningArrivalA_TaskFall(void);
void NewGameOpeningArrivalB_TaskInit(void);
void NewGameOpeningArrivalB_TaskFall(void);
void NewGameOpeningArrivalC_TaskInit(void);
void NewGameOpeningArrivalC_TaskRunIn(void);
void NewGameOpeningArrivalC_Create(void); // BUG: make sure to fix one of the VRAM pointers not getting free'd!
void NewGameOpeningArrivalB_OnDestroy(TaskNode *t);
void NewGameOpeningDialog_OnDestroy(TaskNode *t);
void NewGameOpeningDialog_TaskSpawnHelpers(void);
void NewGameOpeningPortrait_OnDestroy(TaskNode *t);
void NewGameOpeningPortrait_TaskUpdate(void);
void NewGameOpeningSpeaker_TaskUpdate(void);
void NewGameOpeningReply_TaskSpawnSpeaker(void);
void NewGameOpeningReply_TaskWaitForTurn(void);
s32 NewGameOpeningReply_UpdatePortraitAnchor(NewGameOpeningDialogState *strcB8);
void NewGameOpening_TaskNextLine(void);
void NewGameOpeningEnding_TaskWaitAndSave(void);
void NewGameOpeningArrivalA_TaskWaitThenTalk(void);
bool32 NewGameOpeningArrivalA_MoveDown(NewGameOpeningArrivalAState *strc6C);
void NewGameOpeningArrivalB_TaskWaitThenTalk(void);
void NewGameOpeningArrivalC_TaskWaitThenTalk(void);
void NewGameOpeningResult_TaskFadeIn(void);
void NewGameOpeningResult_TaskWaitForButton(void);
void NewGameOpeningResult_ScrollBackground(NewGameOpeningResultState *strcA4);

void NewGameOpening_TaskShowLine(void);
AnimStepResult NewGameOpeningArrivalB_Display(NewGameOpeningArrivalBCState *strc9C);
void NewGameOpening_OnDestroy(TaskNode *t);

void NewGameOpeningSpeaker_OnDestroy(TaskNode *t);
bool32 NewGameOpeningReply_SlidePanelIn(NewGameOpeningDialogState *reply);
void NewGameOpeningEnding_OnDestroy(TaskNode *t);
bool32 NewGameOpeningArrivalB_MoveDown(NewGameOpeningArrivalBCState *strc9C);

bool32 NewGameOpeningArrivalC_MoveRight(NewGameOpeningArrivalBCState *strc9C);
AnimStepResult NewGameOpeningArrivalC_Display(NewGameOpeningArrivalBCState *strc9C);

void NewGameOpeningArrivalC_OnDestroy(TaskNode *t);

void NewGameOpening_TaskStartIntro(void);
void NewGameOpeningEnding_TaskReturnToTitle(void);
extern void OpeningRun_Create(u16 state);
extern void Game_RecordVsResult(void);
extern void LinkInit_DisableMultiSio(void);

AnimStepResult NewGameOpeningArrivalA_Display(NewGameOpeningArrivalAState *strc6C);
void NewGameOpeningReply_OnDestroy(TaskNode *t);
void NewGameOpeningArrivalA_OnDestroy(TaskNode *t);
void NewGameOpeningResult_TaskInit(void);
void NewGameOpeningResult_OnDestroy(TaskNode *t);

extern void *CharPortrait_Create(void *charListIndexPtr, void *selectStatePtr, void *qPosXPtr, void *qPosYPtr, void *vramStart);
extern ColorBits PaletteFilter_MapColor(ColorBits color);

extern const u16 kNewGameOpeningResultStartY[4];
extern const u16 kNewGameOpeningResultTilemaps[3][6];
extern const u8 kNewGameOpeningResultCharacterIds[3];
extern const ColorBits *kNewGameOpeningResultPalettes[3];

extern TileLoadEntryAnimFirst kNewGameOpeningSpeakerAccentTile;
extern const u8 kNewGameOpeningReplyLines[3][9];
extern const u8 kNewGameOpeningReplyPoses[3][9];
extern const u16 kNewGameOpeningSpeakerVramTiles[4];
extern const u8 kNewGameOpeningSpeakerInitialPoses[3];
extern const u8 kNewGameOpeningSpeakerExtraCounts[2];
extern u8 kNewGameOpeningEndingTextIds[3];

extern const TileLoadEntryAnimFirst kCreditsLabelAnims[2];
extern const TileLoadEntryAnimFirst *kNewGameOpeningPortraitTiles[4];
extern const u8 kNewGameOpeningPortraitSpriteCounts[4];
extern u8 kNewGameOpeningIntroTextIds[5];
extern const TileLoadEntryAnimFirst kNewGameOpeningArrivalBTiles[3];
extern const TileLoadEntryAnimFirst kNewGameOpeningArrivalBAccentTile;

extern const u8 kNewGameOpeningDialogLines[3][9];
extern const s8 kNewGameOpeningDialogPoses[3][9];
extern TileLoadEntryAnimFirst kNewGameOpeningArrivalCTiles[3];
extern TileLoadEntryAnimFirst kNewGameOpeningArrivalCAccentTile;

extern u8 kNewGameOpeningArrivalCSpeeds[8];

extern const u8 *kNewGameOpeningSpeakerSpriteCounts[];
extern const TileLoadEntryAnimFirst **kNewGameOpeningSpeakerTiles[];

extern const u16 *(*kNotifStringsByLang[LANG_COUNT])[256];

void NewGameOpeningDialog_Create(u8 speakerIndex)
{
    s32 unusedSlot;
    NotifTextState *notifA, *notifB;
    NewGameOpeningDialogState *strcB8;
    s32 bufferSize = 0;

    strcB8 = TASK_PAYLOAD(Tasks_Spawn(NewGameOpeningDialog_TaskSpawnHelpers, sizeof(NewGameOpeningDialogState), 0x100U, 0U, NewGameOpeningDialog_OnDestroy));
    strcB8->fadeSetupPending = 0;
    strcB8->qFadeY = 0;
    strcB8->lineIndex = 0;
    strcB8->pauseTimer = 0;
    strcB8->reserved14 = 0;
    strcB8->speakerIndex = speakerIndex;
    strcB8->portraitPose = 0;
    strcB8->readyForLine = 1;
    strcB8->qY = 0;
    strcB8->pTurnFlag = 0;
    strcB8->textId = 0x12;
    strcB8->qPanelPos.x = -0xD200;
    strcB8->qPanelPos.y = +0x1C00;
    strcB8->qPortraitPos.x = -0xD200;
    strcB8->qPortraitPos.y = +0x4C00;
    bufferSize = sizeof(NotifTextState);
    notifA = EwramHeap_Acquire(bufferSize);
    strcB8->textBuffer = notifA;
    notifA->glyphCount = 0;
    strcB8->textBuffer->s = NULL;
    strcB8->textBuffer->glyphTilesBase = (void *)(OBJ_VRAM0 + 0x2000);
    CpuFastFill16(0, strcB8->textBuffer->glyphTilesBase, 0xF00);
    notifB = strcB8->textBuffer;
    notifB->nextGlyphTiles = notifB->glyphTilesBase;
    NewGameOpeningDialog_InitPanelSprites(strcB8);
    m4aMPlayAllStop();
    m4aSongNumStart(BGM_DEMO);
}

void NewGameOpeningDialog_InitPanelSprites(NewGameOpeningDialogState *strcB8)
{
    u8 *vramBase = VramHeap_Acquire(0x36U);
    SpriteInstance *s = &strcB8->sprPanelSecond;
    u8 *vramSegment;

    s->tiles = vramBase;
    vramSegment = vramBase + (kCreditsLabelAnims[1].tileCount * TILE_SIZE_4BPP);

    {
        s->animId = kCreditsLabelAnims[1].animId;
        s->variant = kCreditsLabelAnims[1].variant;
        s->lastVariantId = -1;
        s->x = (s16)((s32)strcB8->qPanelPos.x >> 8);
        s->y = (s16)((s32)strcB8->qPanelPos.y >> 8);
        s->oamOrderBits = 0x140;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    {
        SpriteInstance *s = (SpriteInstance *)&strcB8->sprPanelThird;
        s->tiles = vramSegment;
        s->animId = kCreditsLabelAnims[0].animId;
        s->variant = kCreditsLabelAnims[0].variant;
        s->lastVariantId = -1;
        s->x = (s16)((s32)strcB8->qPanelPos.x >> 8);
        s->y = (s16)((s32)strcB8->qPanelPos.y >> 8);
        s->oamOrderBits = 0x140;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }
}

// TODO: Fake-match!
// Probably due to NewGameOpeningDialogState maybe being a different 0xB8-sized struct
// than is used further down below in the file?
void NewGameOpeningDialog_TaskPrintLine(void)
{
    NewGameOpeningDialogState *strcB8 = TASK_PAYLOAD(gRunningTask);
    NotifTextState *unusedNotif;
    volatile NotifTextState *notifVolatile;
    NotifTextState *notifAfterText;
    s32 readyState;
    s32 handoffFlag;
    s32 unusedFlag;
    u8 unusedByte;

    NewGameOpeningDialog_DisplayPanel(strcB8);

    if (NewGameOpeningDialog_SlidePanelIn(strcB8) == 0) {
        NewGameOpeningDialog_UpdatePortraitAnchor(strcB8);
        return;
    }
    strcB8->portraitPose = kNewGameOpeningDialogPoses[strcB8->speakerIndex][strcB8->lineIndex];
    handoffFlag = strcB8->qY;
    if (handoffFlag == 0) {
        readyState = strcB8->readyForLine;
        if (readyState == 1) {
            if (kNewGameOpeningDialogLines[strcB8->speakerIndex][strcB8->lineIndex] != 0) {
                if (kNewGameOpeningDialogLines[strcB8->speakerIndex][strcB8->lineIndex] != 0xFE) {
#ifndef NON_MATCHING
                    register volatile NotifTextState **notif asm("r2");
#else
                    volatile NotifTextState **notif;
#endif

                    NotifTextState *notif0;
                    strcB8->textId = kNewGameOpeningDialogLines[strcB8->speakerIndex][strcB8->lineIndex];
                    notif = (volatile NotifTextState **)&strcB8->textBuffer;
                    notifVolatile = (volatile NotifTextState *)*notif;
                    notifVolatile->nextGlyphTiles = notifVolatile->glyphTilesBase;

#ifndef NON_MATCHING
                    asm("ldr %0, [%1]" : "=r"(notif0) : "r"(notif));
                    asm("" ::"r"(notif));
#else
                    notif0 = (NotifTextState *)*notif;
#endif
                    NewGameOpening_StartText(notif0, strcB8->textId, 0x48U, 0x28U, (notif0)->glyphTilesBase);
                    strcB8->readyForLine = 0;
                    strcB8->qY = 0;
                }
            } else {
                strcB8->qY = 1;
            }
            strcB8->lineIndex += 1;
        }
    }
    if (strcB8->readyForLine == 0) {
        strcB8->readyForLine = NotificationText_Update(strcB8->textBuffer);
        NotificationText_Draw(strcB8->textBuffer);
    }

    if (strcB8->readyForLine == 1) {
        notifAfterText = strcB8->textBuffer;
        if (notifAfterText->glyphCount != 0) {
            NotificationText_Draw(notifAfterText);
        }
        strcB8->pauseTimer = 0;
        strcB8->qY = 1;
        gRunningTask->entryFn = NewGameOpeningDialog_TaskWaitForReply;
    }
}

void NewGameOpeningDialog_TaskWaitForReply(void)
{
    NewGameOpeningDialogState *strcB8 = TASK_PAYLOAD(gRunningTask);

    strcB8->pauseTimer += 1;

    NewGameOpeningDialog_DisplayPanel(strcB8);
    if (kNewGameOpeningDialogLines[strcB8->speakerIndex][strcB8->lineIndex] != 0xFE) {
        NotificationText_Draw(strcB8->textBuffer);
    } else {
        strcB8->textBuffer->glyphCount = 0;
    }
    if (strcB8->qY == 0) {
        strcB8->readyForLine = 1;
        if (kNewGameOpeningDialogLines[strcB8->speakerIndex][strcB8->lineIndex] == 0xFF) {
            strcB8->qY = 1;
            gRunningTask->entryFn = NewGameOpeningDialog_TaskFadeOut;
        } else {
            gRunningTask->entryFn = NewGameOpeningDialog_TaskPrintLine;
        }
    }
}

void NewGameOpeningDialog_TaskFadeOut(void)
{
    NewGameOpeningDialogState *strcB8 = TASK_PAYLOAD(gRunningTask);

    strcB8->qY = 1;

    NewGameOpeningDialog_DisplayPanel(strcB8);
    NotificationText_Draw(strcB8->textBuffer);
    if (gStageData.playerIndex == PLAYER_SLOT_A) {
        if (strcB8->fadeSetupPending != 0) {
            gDisplayControl |= DISPCNT_WIN0_ON;
            gWindowRegs[0] = WIN_RANGE(0, DISPLAY_WIDTH);
            gWindowRegs[2] = WIN_RANGE(0, DISPLAY_HEIGHT);
            gWindowRegs[4] |= 0x3F;
            gWindowRegs[5] |= 0x1F;
            gBlendRegs.ctrlBits = 0x3FFF;
            strcB8->qFadeY = 0;
            strcB8->fadeSetupPending = 0;
        }
        if (gBlendRegs.fadeAmount < 0x10) {
            gBlendRegs.fadeAmount = I(strcB8->qFadeY);
            strcB8->qFadeY += 0x100;
        } else {
            gBlendRegs.fadeAmount = 0x10;
            StageController_DestroyPlayersAndCamera();
            TASKS_DESTROY_EVERY();
            BG_UPDATE_QUEUE_STALL();
            gBgSpriteListCount = 0;
            VRAM_COPY_QUEUE_STALL();
            NewGameOpeningResult_Create(strcB8->speakerIndex);
        }
    }
}

void NewGameOpeningDialog_DisplayPanel(NewGameOpeningDialogState *dialog)
{
    s32 unusedSlot;
    SpriteInstance *s;
    s32 unusedA;
    s32 unusedB;
    u16 offsetX = 0;
    u8 pieceIndex;
    for (pieceIndex = 0; pieceIndex < 3; pieceIndex++) {
        SpriteInstance *s = (SpriteInstance *)&dialog->sprPanelThird;
        s->x = I(dialog->qPanelPos.x);
        s->y = I(dialog->qPanelPos.y);
        s->x += offsetX;
        s->frameFlags &= ~0x400;
        s->paletteSlot = 0;
        SpriteDraw_Emit(s);

        offsetX += 0x40;
    }

    {
        SpriteInstance *s = &dialog->sprPanelSecond;
        s->x = I(dialog->qPanelPos.x);
        s->y = I(dialog->qPanelPos.y);
        s->x += offsetX;
        s->frameFlags &= ~0x400;
        s->paletteSlot = 0;
        SpriteDraw_Emit(s);
    }
}

void NewGameOpeningPortrait_Create(u8 *pPose, PointS32 *qPos)
{
    u8 *vramCursor = NULL;
    u8 spriteIndex;
    const TileLoadEntryAnimFirst *unusedTileInfo;
    NewGameOpeningPortraitState *strcB4 = TASK_PAYLOAD(Tasks_Spawn(NewGameOpeningPortrait_TaskUpdate, sizeof(NewGameOpeningPortraitState), 0x100U, 0U, NewGameOpeningPortrait_OnDestroy));
    s32 one;

    strcB4->pPose = pPose;
    strcB4->pAnchorX = &qPos->x;
    strcB4->pAnchorY = &qPos->y;
    strcB4->qOffsetX = 0;
    strcB4->qOffsetY = 0;
    vramCursor = VramHeap_Acquire(0x49U);

    one = 1;
    for (spriteIndex = 0; spriteIndex < kNewGameOpeningPortraitSpriteCounts[one]; spriteIndex++) {
        SpriteInstance *s = &strcB4->sprParts[spriteIndex];
        s->tiles = vramCursor;
        vramCursor += kNewGameOpeningPortraitTiles[one][spriteIndex].tileCount << 5;
        s->animId = kNewGameOpeningPortraitTiles[one][spriteIndex].animId;
        s->variant = kNewGameOpeningPortraitTiles[one][spriteIndex].variant;
        s->lastVariantId = -1;
        s->x = I(*strcB4->pAnchorX);
        s->y = I(*strcB4->pAnchorY);
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0x400;
        SpriteAnim_Step(s);
    }
}

void NewGameOpeningPortrait_Display(NewGameOpeningPortraitState *strcB4)
{
    SpriteInstance *sprite;
    const TileLoadEntryAnimFirst *unusedTileInfo;
    s32 baseX;
    s32 unusedY;
    s32 baseY;
    u8 *vramCursor;
    u8 unusedByteA;
    u8 unusedByteB;
    u8 poseIndex;
    u8 spriteIndex;
    void *unusedPtr;
    u32 max;

    if (*strcB4->pPose != 0xFF) {
        poseIndex = *strcB4->pPose;
    } else {
        poseIndex = 0;
    }
    vramCursor = strcB4->sprParts[0].tiles;
    for (spriteIndex = 0; spriteIndex < kNewGameOpeningPortraitSpriteCounts[poseIndex]; spriteIndex++) {
        {
            sprite = &strcB4->sprParts[spriteIndex];
            sprite->tiles = vramCursor;
            vramCursor += kNewGameOpeningPortraitTiles[poseIndex][spriteIndex].tileCount << 5;
            sprite->animId = kNewGameOpeningPortraitTiles[poseIndex][spriteIndex].animId;
            sprite->variant = kNewGameOpeningPortraitTiles[poseIndex][spriteIndex].variant;
            sprite->lastVariantId = -1;
            baseX = I(*strcB4->pAnchorX);
            sprite->x = (s16)baseX;
            baseY = I(*strcB4->pAnchorY);
            sprite->y = (s16)baseY;
            sprite->x = baseX + I(strcB4->qOffsetX);
            sprite->y = baseY + I(strcB4->qOffsetY);
            SpriteAnim_Step(sprite);
            SpriteDraw_Emit(sprite);
        }
    }
}

void NewGameOpeningSpeaker_Create(u8 *pPose, PointS32 *pAnchor, u8 speakerArg)
{
    s32 initialPose;
    SpriteInstance *bodySprite;
    SpriteInstance *extraSprite;
    TileLoadEntry **unusedTilePtr;
    s32 unusedA;
    s32 unusedB;
    s32 unusedC;
    u8 *vramCursor = NULL;
    u8 speakerIndex;
    u8 unusedByte;
    u8 spriteIndex;
    u8 unusedIndex;
    void *unusedPtrA;
    void *unusedPtrB;
    NewGameOpeningSpeakerState *strc134 = TASK_PAYLOAD(Tasks_Spawn(NewGameOpeningSpeaker_TaskUpdate, sizeof(NewGameOpeningSpeakerState), 0x100U, 0U, NewGameOpeningSpeaker_OnDestroy));
    strc134->speakerIndex = speakerArg;
    strc134->pPose = pPose;
    strc134->pAnchorX = &pAnchor->x;
    strc134->pAnchorY = &pAnchor->y;
    strc134->qAccentOffset.x = 0x1400;
    strc134->qAccentOffset.y = -0x2800;
    strc134->holdFrames = 0;
    speakerIndex = strc134->speakerIndex;
    vramCursor = VramHeap_Acquire(kNewGameOpeningSpeakerVramTiles[speakerIndex]);
    initialPose = kNewGameOpeningSpeakerInitialPoses[speakerIndex];
    for (spriteIndex = 0; spriteIndex < kNewGameOpeningSpeakerSpriteCounts[speakerIndex][initialPose]; spriteIndex++) {
        const TileLoadEntryAnimFirst **ti;
        bodySprite = &strc134->sprBody[spriteIndex];
        bodySprite->tiles = vramCursor;
        vramCursor += kNewGameOpeningSpeakerTiles[speakerIndex][initialPose][spriteIndex].tileCount << 5;
        bodySprite->animId = kNewGameOpeningSpeakerTiles[speakerIndex][initialPose][spriteIndex].animId;
        bodySprite->variant = kNewGameOpeningSpeakerTiles[speakerIndex][initialPose][spriteIndex].variant;
        bodySprite->lastVariantId = -1;
        bodySprite->x = I(*strc134->pAnchorX);
        bodySprite->y = I(*strc134->pAnchorY);
        bodySprite->oamOrderBits = 0x40;
        bodySprite->scriptPos = 0;
        bodySprite->qFrameTimer = 0;
        bodySprite->playbackRate = 0x10;
        bodySprite->paletteSlot = 0;
        bodySprite->frameFlags = 0;
        SpriteAnim_Step(bodySprite);
    }
    if (strc134->speakerIndex == 1) {
        for (spriteIndex = 0; spriteIndex < 2; spriteIndex++) {
            extraSprite = &strc134->sprAccent[spriteIndex];
            extraSprite->tiles = vramCursor;
            vramCursor += kNewGameOpeningSpeakerTiles[3][0][spriteIndex].tileCount << 5;
            extraSprite->animId = kNewGameOpeningSpeakerTiles[3][0][spriteIndex].animId;
            extraSprite->variant = kNewGameOpeningSpeakerTiles[3][0][spriteIndex].variant;
            extraSprite->lastVariantId = -1;
            extraSprite->x = I(*strc134->pAnchorX);
            extraSprite->y = I(*strc134->pAnchorY);
            extraSprite->oamOrderBits = 0;
            extraSprite->scriptPos = 0;
            extraSprite->qFrameTimer = 0;
            extraSprite->playbackRate = 0x10;
            extraSprite->paletteSlot = 0;
            extraSprite->frameFlags = 0;
            SpriteAnim_Step(extraSprite);
        }
    }

    if (strc134->speakerIndex == 0) {
        SpriteInstance *s = &strc134->sprExtra;
        s->tiles = vramCursor;
        s->animId = kNewGameOpeningSpeakerAccentTile.animId;
        s->variant = kNewGameOpeningSpeakerAccentTile.variant;
        s->lastVariantId = -1;
        s->x = I(*strc134->pAnchorX);
        s->y = I(*strc134->pAnchorY);
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }
}

// TODO: Fake-match!
void NewGameOpeningSpeaker_Display(NewGameOpeningSpeakerState *strc134)
{
    SpriteInstance *bodySprite;
    SpriteInstance *extraSprite;
    TileLoadEntry **unusedTilePtr;
    s32 unusedA;
    s32 unusedB;
    u8 *vramCursor;
    u8 speakerIndex;
    u8 spriteIndex;
    u8 unusedIndex;
    void *unusedPtr;
    TileLoadEntryAnimFirst *unusedTileInfo;
    u8 *pIndex;

    speakerIndex = strc134->speakerIndex;
    vramCursor = strc134->sprBody[0].tiles;
    for (spriteIndex = 0; spriteIndex < kNewGameOpeningSpeakerSpriteCounts[speakerIndex][*(pIndex = strc134->pPose)]; spriteIndex++) {
        {
            bodySprite = &strc134->sprBody[spriteIndex];
            bodySprite->tiles = vramCursor;
            vramCursor += ((kNewGameOpeningSpeakerTiles[speakerIndex])[*pIndex])[spriteIndex].tileCount << 5;
            bodySprite->animId = ((kNewGameOpeningSpeakerTiles[speakerIndex])[*pIndex])[spriteIndex].animId;
            bodySprite->variant = ((kNewGameOpeningSpeakerTiles[speakerIndex])[*strc134->pPose])[spriteIndex].variant;
            bodySprite->lastVariantId = -1;
            bodySprite->x = I(*strc134->pAnchorX);
            bodySprite->y = I(*strc134->pAnchorY);
            bodySprite->oamOrderBits = 0x40;
            bodySprite->scriptPos = 0;
            bodySprite->qFrameTimer = 0;
            bodySprite->playbackRate = 0x10;
            bodySprite->paletteSlot = 0;
            bodySprite->frameFlags = 0;
            SpriteAnim_Step(bodySprite);
            SpriteDraw_Emit(bodySprite);
        }
    }
    if (strc134->speakerIndex == 1) {
        u8 *pIndex;
        for (spriteIndex = 0; spriteIndex < kNewGameOpeningSpeakerExtraCounts[*(pIndex = strc134->pPose)]; spriteIndex++) {
            {
                extraSprite = &strc134->sprAccent[spriteIndex];
                extraSprite->tiles = vramCursor;

                vramCursor += kNewGameOpeningSpeakerTiles[3][*pIndex][spriteIndex].tileCount << 5;
                extraSprite->animId = kNewGameOpeningSpeakerTiles[3][*pIndex][spriteIndex].animId;
                extraSprite->variant = kNewGameOpeningSpeakerTiles[3][*strc134->pPose][spriteIndex].variant;
                extraSprite->lastVariantId = -1;
                extraSprite->x = I(*strc134->pAnchorX);
                extraSprite->y = I(*strc134->pAnchorY);
                extraSprite->oamOrderBits = 0;
                extraSprite->scriptPos = 0;
                extraSprite->qFrameTimer = 0;
                extraSprite->playbackRate = 0x10;
                extraSprite->paletteSlot = 0;
                extraSprite->frameFlags = 0;
                SpriteAnim_Step(extraSprite);
                SpriteDraw_Emit(extraSprite);
            }
        }
    }
}

// NOTE: Seems to be unused.
//       Maybe the reason is that it's bugged, since kCreditsLabelAnims only has 2 array-members,
//       Not the 4 needed to not go out of bounds here.
void NewGameOpeningDialog_InitUnusedPanel(NewGameOpeningUnusedPanelState *strcAC)
{
    u8 *vramSegment;
    u8 *vram = VramHeap_Acquire(0x36U);
    SpriteInstance *s = &strcAC->sprPanelA;

#ifndef APPLY_ORIGINAL_BUGFIXES
    const s32 index_1st = 3, index_2nd = 2;
#else
    s32 index_1st = 1, index_2nd = 0;
#endif

    {
        s->tiles = vram;
        vramSegment = vram + (kCreditsLabelAnims[index_1st].tileCount << 5);
        s->animId = kCreditsLabelAnims[index_1st].animId;
        s->variant = kCreditsLabelAnims[index_1st].variant;
        s->lastVariantId = -1;
        s->x = I(strcAC->qPanelPos.x);
        s->y = I(strcAC->qPanelPos.y);
        s->oamOrderBits = 0x140;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 1;
        s->frameFlags = 0x40000;
        SpriteAnim_Step(s);
    }

    {
        SpriteInstance *s = &strcAC->sprPanelB;
        s->tiles = vramSegment;
        s->animId = kCreditsLabelAnims[index_2nd].animId;
        s->variant = kCreditsLabelAnims[index_2nd].variant;
        s->lastVariantId = -1;
        s->x = I(strcAC->qPanelPos.x);
        s->y = I(strcAC->qPanelPos.y);
        s->oamOrderBits = 0x140;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 1;
        s->frameFlags = 0x40000;
        SpriteAnim_Step(s);
    }
}

void NewGameOpeningReply_TaskPrintLine(void)
{
    NewGameOpeningDialogState *strcB8 = TASK_PAYLOAD(gRunningTask);
    NotifTextState *unusedNotifA;
    NotifTextState *unusedNotifB;
    NotifTextState *notifAfterText;
    s32 *pTurnFlag;
    u16 unusedWord;
    u8 unusedByte;
    s16 textId;

    NewGameOpeningReply_DisplayPanel(strcB8);
    if (NewGameOpeningReply_SlidePanelIn(strcB8) == 0) {
        NewGameOpeningReply_UpdatePortraitAnchor(strcB8);
        return;
    }
    strcB8->portraitPose = kNewGameOpeningReplyPoses[strcB8->speakerIndex][strcB8->lineIndex];
    pTurnFlag = strcB8->pTurnFlag;
    if (*pTurnFlag == 1) {
        if (strcB8->readyForLine == 1) {
            textId = kNewGameOpeningReplyLines[strcB8->speakerIndex][strcB8->lineIndex];
            if (textId != 0) {
                strcB8->textId = textId;
                strcB8->textBuffer->nextGlyphTiles = strcB8->textBuffer->glyphTilesBase;
                NewGameOpening_StartText(strcB8->textBuffer, strcB8->textId, 0x30U, 0x6EU, (u8 *)strcB8->textBuffer->glyphTilesBase);
                strcB8->readyForLine = 0;
            } else {
                *pTurnFlag = 0;
            }
            strcB8->lineIndex += 1;
        }
        if (strcB8->readyForLine == 0) {
            strcB8->readyForLine = (s32)NotificationText_Update(strcB8->textBuffer);
            NotificationText_Draw(strcB8->textBuffer);
        }
        if (strcB8->readyForLine == 1) {
            notifAfterText = strcB8->textBuffer;
            if (notifAfterText->glyphCount != 0) {
                NotificationText_Draw(notifAfterText);
            }
            if (strcB8->lineIndex == 5) {
                strcB8->pauseTimer = 0x78;
            } else {
                strcB8->pauseTimer = 0;
            }
            *strcB8->pTurnFlag = 0;
            strcB8->readyForLine = 0;
            gRunningTask->entryFn = NewGameOpeningReply_TaskWaitForTurn;
        }
    }
}

void NewGameOpeningReply_DisplayPanel(NewGameOpeningDialogState *strcB8)
{
    s16 offsetX;
    SpriteInstance *segmentSprite;
    SpriteInstance *capSprite;
    u8 i;

    offsetX = 0;
    for (i = 0; i < 3; i++) {
        segmentSprite = strcB8->spriteRefB;
        segmentSprite->x = I(strcB8->qPanelPos.x);
        segmentSprite->y = I(strcB8->qPanelPos.y);
        segmentSprite->x += offsetX;
        segmentSprite->frameFlags |= 0x400;
        SpriteAnim_Step(segmentSprite);
        SpriteDraw_Emit(segmentSprite);
        offsetX -= 0x40;
    }

    capSprite = strcB8->spriteRefA;
    capSprite->x = I(strcB8->qPanelPos.x);
    capSprite->y = I(strcB8->qPanelPos.y);
    capSprite->x += offsetX;
    capSprite->frameFlags |= 0x400;
    SpriteAnim_Step((SpriteInstance *)capSprite);
    SpriteDraw_Emit((SpriteInstance *)capSprite);
}

// TODO: arg1's type should be the enum denoting kNotifStringsByLang's inner array,
//       so that adding more lines of text becomes more straightforward for mods.
void NewGameOpening_StartText(NotifTextState *notif, u8 textId, u16 startX, u16 startY, u8 *vram)
{
    u16 startXValue;
    u16 startYValue;
    u8 languageIndex;

    startXValue = startX;
    startYValue = startY;
    notif->s = NULL;
    notif->charDelay = 8;
    notif->cursorX = startXValue;
    notif->cursorY = startYValue;
    notif->lineStartX = (u8)startXValue;
    notif->reserved10 = (u8)startYValue;
    notif->scrollSpeedX = 0;
    notif->scrollSpeedY = 0;
    notif->textPos = 0;
    notif->glyphCount = 0;
    notif->charTimer = 0;
    notif->glyphOffsetY = 0;
    notif->waitingForInput = 0;
    notif->reserved1A = 0;
    notif->slideDirection = 0;
    notif->slideFramesLeft = 0;
    notif->nextGlyphTiles = vram;
    notif->ignoreInput = 1;
    languageIndex = ACTIVE_SAVE_PTR->language;
    if ((u32)languageIndex > 5U) {
        languageIndex = 5;
    }
    notif->messageChars = (u16 *)(*kNotifStringsByLang[languageIndex])[textId];
}

void NewGameOpening_Create(void)
{
    s32 unusedSlotA;
    s32 unusedSlotB;
    NotifTextState *notifAlloc;
    NotifTextState *notifRef;
    NotifTextState *unusedNotif;
    u32 bufferSize = 0;

    NewGameOpeningEndingState *strc14 = TASK_PAYLOAD(Tasks_Spawn(NewGameOpening_TaskShowLine, sizeof(NewGameOpeningEndingState), 0x100U, 0U, NewGameOpening_OnDestroy));
    strc14->waitFrames = 0;
    strc14->lineIndex = 0;
    strc14->readyForLine = 1;
    strc14->reserved4 = 0;
    strc14->textId = 0x12;
    bufferSize = sizeof(NotifTextState);
    notifAlloc = EwramHeap_Acquire(bufferSize);
    strc14->textBuffer = notifAlloc;
    notifAlloc->glyphCount = 0;
    notifRef = strc14->textBuffer;
    notifRef->s = NULL;
    notifRef->glyphTilesBase = (void *)(OBJ_VRAM0 + 0x2000);
    CpuFastFill(0, (OBJ_VRAM0 + 0x2000), 0xF00);

    strc14->textBuffer->nextGlyphTiles = strc14->textBuffer->glyphTilesBase;
    {
        // For matching...
        u16 *pDispCnt = &gDisplayControl;
        u32 value = DISPCNT_OBJ_ON | DISPCNT_WIN0_ON | DISPCNT_OBJ_1D_MAP | DISPCNT_MODE_0;
        *pDispCnt = value;
    }
    gWindowRegs[0] = WIN_RANGE(0, DISPLAY_WIDTH);
    gWindowRegs[2] = WIN_RANGE(0, DISPLAY_HEIGHT);
    gWindowRegs[4] |= 0x3F;
    gWindowRegs[5] |= 0x1F;
    gBlendRegs.ctrlBits = 0x3FFF;
    gBlendRegs.fadeAmount = 0;
    DmaFill32(3, 0, BG_CHAR_ADDR_FROM_BGCNT(2), 0x40);
    gBgFillTiles[2] = 0;
    gBgFillRects[2][0] = 0;
    gBgFillRects[2][1] = 0;
    gBgFillRects[2][2] = 0xFF;
    gBgFillRects[2][3] = 0x40;
    gBgFillTiles[1] = 0x12;
    gBgFillRects[1][0] = 0x20;
    gBgFillRects[1][1] = 0;
    gBgFillRects[1][2] = 0x40;
    gBgFillRects[1][3] = 0x20;
    gBgFillTiles[0] = 0;
    gBgFillRects[0][0] = 0;
    gBgFillRects[0][1] = 0;
    gBgFillRects[0][2] = -1;
    gBgFillRects[0][3] = 0x40;
    *gBgPaletteShadow = PaletteFilter_MapColor(0);
    gCoreFlags |= SYS_FLAG_BG_PAL_DIRTY;
    m4aMPlayAllStop();
    m4aSongNumStart(BGM_NEWGAME_INTRO);
}

void NewGameOpening_TaskShowLine(void)
{
    NewGameOpeningEndingState *strc14 = TASK_PAYLOAD(gRunningTask);
    NotifTextState *notif;

    if (strc14->readyForLine == 1) {
        strc14->textId = kNewGameOpeningIntroTextIds[strc14->lineIndex];
        notif = strc14->textBuffer;
        notif->glyphTilesBase = (void *)(OBJ_VRAM0 + 0x2000);
        notif->nextGlyphTiles = (void *)(OBJ_VRAM0 + 0x2000);
        NewGameOpening_StartText(notif, strc14->textId, 0xAU, 0x41U, (OBJ_VRAM0 + 0x2000));
        strc14->readyForLine = 0;
        strc14->lineIndex += 1;
    }
    if (strc14->readyForLine == 0) {
        strc14->readyForLine = (s32)NotificationText_Update(strc14->textBuffer);
        NotificationText_Draw(strc14->textBuffer);
    }
    if (strc14->readyForLine == 1) {
        strc14->readyForLine = 0;
        gRunningTask->entryFn = NewGameOpening_TaskNextLine;
    }
}

void NewGameOpeningEnding_Create(void)
{
    s32 unusedSlotA;
    s32 unusedSlotB;
    NotifTextState *notifAlloc;
    NotifTextState *notifRef;
    NotifTextState *unusedNotif;
    s32 bufferSize = 0;
    u32 dispCnt;

    NewGameOpeningEndingState *strc14 = TASK_PAYLOAD(Tasks_Spawn(NewGameOpeningEnding_TaskShowLine, sizeof(NewGameOpeningEndingState), 0x100U, 0U, NewGameOpeningEnding_OnDestroy));
    strc14->waitFrames = 0;
    strc14->lineIndex = 0;
    strc14->readyForLine = 1;
    strc14->reserved4 = 0;
    strc14->textId = 0x12;
    bufferSize = sizeof(NotifTextState);
    notifAlloc = EwramHeap_Acquire(bufferSize);
    strc14->textBuffer = notifAlloc;
    notifAlloc->glyphCount = 0;

    notifRef = strc14->textBuffer;
    notifRef->s = NULL;
    notifRef->glyphTilesBase = (void *)(OBJ_VRAM0 + 0x2000);
    CpuFastFill(0, (void *)(OBJ_VRAM0 + 0x2000), 0xF00);

    strc14->textBuffer->nextGlyphTiles = strc14->textBuffer->glyphTilesBase;
    {
        // For matching...
        u16 *pDispCnt = &gDisplayControl;
        u32 value = DISPCNT_OBJ_ON | DISPCNT_WIN0_ON | DISPCNT_OBJ_1D_MAP | DISPCNT_MODE_0;
        *pDispCnt = value;
    }
    gWindowRegs[0] = WIN_RANGE(0, DISPLAY_WIDTH);
    gWindowRegs[2] = WIN_RANGE(0, DISPLAY_HEIGHT);
    gWindowRegs[4] |= 0x3F;
    gWindowRegs[5] |= 0x1F;
    gBlendRegs.ctrlBits = 0x3FFF;

    DmaFill32(3, 0, BG_CHAR_ADDR_FROM_BGCNT(2), 0x40);
    gBgFillTiles[2] = 0;
    gBgFillRects[2][0] = 0;
    gBgFillRects[2][1] = 0;
    gBgFillRects[2][2] = 0xFF;
    gBgFillRects[2][3] = 0x40;
    gBgFillTiles[1] = 0x12;
    gBgFillRects[1][0] = 0x20;
    gBgFillRects[1][1] = 0;
    gBgFillRects[1][2] = 0x40;
    gBgFillRects[1][3] = 0x20;
    gBgFillTiles[0] = 0;
    gBgFillRects[0][0] = 0;
    gBgFillRects[0][1] = 0;
    gBgFillRects[0][2] = -1;
    gBgFillRects[0][3] = 0x40;
    *gBgPaletteShadow = PaletteFilter_MapColor(0);
    gCoreFlags |= SYS_FLAG_BG_PAL_DIRTY;
    m4aMPlayAllStop();
}

void NewGameOpeningEnding_TaskShowLine(void)
{
    NewGameOpeningEndingState *strc14 = TASK_PAYLOAD(gRunningTask);
    NotifTextState *notif;

    gBlendRegs.fadeAmount = 0;
    if (strc14->readyForLine == 1) {
        strc14->textId = kNewGameOpeningEndingTextIds[strc14->lineIndex];
        notif = strc14->textBuffer;
        notif->glyphTilesBase = (void *)(OBJ_VRAM0 + 0x2000);
        notif->nextGlyphTiles = (void *)(OBJ_VRAM0 + 0x2000);
        NewGameOpening_StartText(notif, strc14->textId, 0xAU, 0x41U, (u8 *)(OBJ_VRAM0 + 0x2000));
        strc14->readyForLine = 0;
        strc14->lineIndex += 1;
    }
    if (strc14->readyForLine == 0) {
        strc14->readyForLine = (s32)NotificationText_Update(strc14->textBuffer);
        NotificationText_Draw(strc14->textBuffer);
    }
    if (strc14->readyForLine == 1) {
        strc14->readyForLine = 0;
        gRunningTask->entryFn = NewGameOpeningEnding_TaskWaitAndSave;
    }
}

extern const TileLoadEntryAnimFirst kNewGameOpeningArrivalATiles[4];

void NewGameOpeningArrivalA_TaskInit(void)
{
    NewGameOpeningArrivalAState *strc6C = TASK_PAYLOAD(gRunningTask);
    u8 *vramB = VramHeap_Acquire(20);
    u8 *vramA = VramHeap_Acquire(35);

    {
        SpriteInstance *s = (SpriteInstance *)&strc6C->sprFirst;
        s->tiles = vramA;
        s->animId = kNewGameOpeningArrivalATiles[0].animId;
        s->variant = kNewGameOpeningArrivalATiles[0].variant;
        s->lastVariantId = -1;
        s->x = I(strc6C->qX);
        s->y = I(strc6C->qY);
        s->oamOrderBits = 0x480;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 2;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    {
        SpriteInstance *s = (SpriteInstance *)&strc6C->sprSecond;
        s->tiles = vramB;
        s->animId = kNewGameOpeningArrivalATiles[2].animId;
        s->variant = kNewGameOpeningArrivalATiles[2].variant;
        s->lastVariantId = -1;
        s->x = I(strc6C->qX);
        s->y = I(strc6C->qY);
        s->oamOrderBits = 0x480;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 2;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    gRunningTask->entryFn = NewGameOpeningArrivalA_TaskFall;
}

void NewGameOpeningArrivalA_TaskFall(void)
{
    NewGameOpeningArrivalAState *strc6C = TASK_PAYLOAD(gRunningTask);
    u8 unusedPhase;

    if (strc6C->phase == 0) {
        NewGameOpeningArrivalA_Display(strc6C);
        if (NewGameOpeningArrivalA_MoveDown(strc6C) == 1) {
            strc6C->phase += 1;
        }
    } else if (NewGameOpeningArrivalA_Display(strc6C) == ANIM_STEP_FINISHED) {
        strc6C->phase += 1;
    }

    switch (strc6C->phase) {
        case 1: {
            SpriteInstance *s = (SpriteInstance *)&strc6C->sprFirst;
            s->animId = kNewGameOpeningArrivalATiles[1].animId;
            s->variant = kNewGameOpeningArrivalATiles[1].variant;
            s->lastVariantId = -1;
            strc6C->phase += 1;
        } break;

        case 3: {
            VramHeap_Release(strc6C->sprFirst.tiles);
            gRunningTask->entryFn = NewGameOpeningArrivalA_TaskWaitThenTalk;
        } break;
    }
}

void NewGameOpeningArrivalB_TaskInit(void)
{
    NewGameOpeningArrivalBCState *strc9C = TASK_PAYLOAD(gRunningTask);
    u8 *vramC = VramHeap_Acquire(20);
    u8 *vramB = VramHeap_Acquire(9U);
    u8 *vramA = VramHeap_Acquire(36);

    {
        SpriteInstance *s = (SpriteInstance *)&strc9C->sprSecond;
        s->tiles = vramA;
        s->animId = kNewGameOpeningArrivalBTiles[0].animId;
        s->variant = kNewGameOpeningArrivalBTiles[0].variant;
        s->lastVariantId = -1;
        s->x = (s16)((s32)strc9C->qX >> 8);
        s->y = (s16)((s32)strc9C->qY >> 8);
        s->oamOrderBits = 0x480;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 2;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    {
        SpriteInstance *s = (SpriteInstance *)&strc9C->sprFirst;
        s->tiles = vramB;
        s->animId = kNewGameOpeningArrivalBAccentTile.animId;
        s->variant = kNewGameOpeningArrivalBAccentTile.variant;
        s->lastVariantId = -1;
        s->x = (s16)((s32)strc9C->qX >> 8);
        s->y = (s16)((s32)strc9C->qY >> 8);
        s->oamOrderBits = 0x440;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0x400;
        SpriteAnim_Step(s);
    }

    {
        SpriteInstance *s = (SpriteInstance *)&strc9C->sprThird;
        s->tiles = vramC;
        s->animId = kNewGameOpeningArrivalBTiles[2].animId;
        s->variant = kNewGameOpeningArrivalBTiles[2].variant;
        s->lastVariantId = -1;
        s->x = (s16)((s32)strc9C->qX >> 8);
        s->y = (s16)((s32)strc9C->qY >> 8);
        s->oamOrderBits = 0x480;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 2;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    gRunningTask->entryFn = NewGameOpeningArrivalB_TaskFall;
}

void NewGameOpeningArrivalB_TaskFall(void)
{
    NewGameOpeningArrivalBCState *strc9C = TASK_PAYLOAD(gRunningTask);

    if (strc9C->phase == 1) {
        strc9C->waitFrames += 1;
    }
    if ((NewGameOpeningArrivalB_MoveDown(strc9C) == 1) && (strc9C->phase == 0)) {
        SpriteInstance *s = (SpriteInstance *)&strc9C->sprSecond;
        s->animId = kNewGameOpeningArrivalBTiles[1].animId;
        s->variant = kNewGameOpeningArrivalBTiles[1].variant;
        s->lastVariantId = -1;
        strc9C->phase += 1;
    } else if ((s16)strc9C->waitFrames == 0xD) {
        VramHeap_Release(strc9C->sprSecond.tiles);
        strc9C->phase += 1;
        strc9C->waitFrames = 0U;
        gRunningTask->entryFn = NewGameOpeningArrivalB_TaskWaitThenTalk;
        return;
    }

    NewGameOpeningArrivalB_Display(strc9C);
}

AnimStepResult NewGameOpeningArrivalB_Display(NewGameOpeningArrivalBCState *strc9C)
{
    SpriteInstance *accentSprite;
    SpriteInstance *bodySprite;
    s32 animResult;
    u32 unusedValue;

    accentSprite = (SpriteInstance *)&strc9C->sprFirst;
    if ((u32)strc9C->phase <= 1U) {
        bodySprite = (SpriteInstance *)&strc9C->sprSecond;
    } else {
        bodySprite = (SpriteInstance *)&strc9C->sprThird;
    }
    bodySprite->x = (s16)((s32)strc9C->qX >> 8);
    bodySprite->y = (s16)((s32)strc9C->qY >> 8);
    animResult = SpriteAnim_Step(bodySprite);
    SpriteDraw_Emit(bodySprite);
    accentSprite->x = I(strc9C->qX) - 0x12;
    accentSprite->y = I(strc9C->qY) - 5;
    if ((u32)strc9C->phase <= 1U) {
        accentSprite->frameFlags |= 0x400;
    } else {
        accentSprite->frameFlags &= ~0x400;
    }
    SpriteAnim_Step(accentSprite);
    SpriteDraw_Emit(accentSprite);
    return animResult;
}

void NewGameOpeningArrivalC_TaskInit(void)
{
    NewGameOpeningArrivalBCState *strc9C = TASK_PAYLOAD(gRunningTask);
    u8 *unusedPtr;
    u8 *unusedVram;
    u8 *vram;
    u8 *vramA = VramHeap_Acquire(0x14U);
    vram = VramHeap_Acquire(0x4FU);

    {
        SpriteInstance *s = (SpriteInstance *)&strc9C->sprSecond;
        s->tiles = vram;
        vram += 0x800;
        s->animId = kNewGameOpeningArrivalCTiles[0].animId;
        s->variant = kNewGameOpeningArrivalCTiles[0].variant;
        s->lastVariantId = -1;
        s->x = I(strc9C->qX);
        s->y = I(strc9C->qY);
        s->oamOrderBits = 0x480;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 2;
        s->frameFlags = 0x400;
        SpriteAnim_Step(s);
    }

    {
        SpriteInstance *s = (SpriteInstance *)&strc9C->sprFirst;
        s->tiles = vram;
        s->animId = kNewGameOpeningArrivalCAccentTile.animId;
        s->variant = kNewGameOpeningArrivalCAccentTile.variant;
        s->lastVariantId = -1;
        s->x = I(strc9C->qX);
        s->y = I(strc9C->qY);
        s->oamOrderBits = 0x440;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0x400;
        SpriteAnim_Step(s);
    }

    {
        SpriteInstance *s = (SpriteInstance *)&strc9C->sprThird;
        s->tiles = vramA;
        s->animId = kNewGameOpeningArrivalCTiles[2].animId;
        s->variant = kNewGameOpeningArrivalCTiles[2].variant;
        s->lastVariantId = -1;
        s->x = I(strc9C->qX);
        s->y = I(strc9C->qY);
        s->oamOrderBits = 0x480;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 2;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    gRunningTask->entryFn = NewGameOpeningArrivalC_TaskRunIn;
}

void NewGameOpeningArrivalC_TaskRunIn(void)
{
    NewGameOpeningArrivalBCState *strc9C = TASK_PAYLOAD(gRunningTask);

    if (strc9C->phase == 1) {
        SpriteInstance *s = (SpriteInstance *)&strc9C->sprSecond;
        s->animId = kNewGameOpeningArrivalCTiles[1].animId;
        s->variant = kNewGameOpeningArrivalCTiles[1].variant;
        s->lastVariantId = -1;
        strc9C->phase += 1;
    }
    if (NewGameOpeningArrivalC_MoveRight(strc9C) == 1) {
        VramHeap_Release(strc9C->sprSecond.tiles);
        strc9C->phase += 1;
        gRunningTask->entryFn = NewGameOpeningArrivalC_TaskWaitThenTalk;
        return;
    }
    NewGameOpeningArrivalC_Display(strc9C);
}

bool32 NewGameOpeningArrivalC_MoveRight(NewGameOpeningArrivalBCState *strc9C)
{
    s32 unusedQX;
    s32 unusedValue;

    unusedQX = strc9C->qX;
    if (strc9C->qX <= 0xBDFF) {
        strc9C->qX += Q(kNewGameOpeningArrivalCSpeeds[strc9C->phase]);
        if ((strc9C->qX >= 0x6400) && (strc9C->phase == 0)) {
            strc9C->phase += 1;
        } else if ((strc9C->qX >= 0x8200) && (strc9C->phase == 2)) {
            strc9C->phase += 1;
        } else if ((strc9C->qX >= 0xA000) && (strc9C->phase == 3)) {
            strc9C->phase += 1;
        }
        if (strc9C->qX > 0xBDFF) {
            strc9C->qX = 0xBE00;
            return 1U;
        }
    } else {
        strc9C->qX = 0xBE00;
        return 1U;
    }

    return 0U;
}

s32 NewGameOpeningArrivalC_Display(NewGameOpeningArrivalBCState *strc9C)
{
    SpriteInstance *accentSprite = (SpriteInstance *)&strc9C->sprFirst;
    SpriteInstance *bodySprite;
    s32 animResult;

    if ((u32)strc9C->phase <= 4U) {
        bodySprite = (SpriteInstance *)&strc9C->sprSecond;
    } else {
        bodySprite = (SpriteInstance *)&strc9C->sprThird;
    }
    bodySprite->x = (s16)((s32)strc9C->qX >> 8);
    bodySprite->y = (s16)((s32)strc9C->qY >> 8);
    animResult = SpriteAnim_Step((SpriteInstance *)bodySprite);
    SpriteDraw_Emit((SpriteInstance *)bodySprite);
    if ((u32)(u8)(strc9C->phase - 1) <= 3U) {
        accentSprite->x = (s16)((s32)strc9C->qX >> 8);
        accentSprite->y = ((s32)strc9C->qY >> 8) + 0x10;
        if (SpriteAnim_Step((SpriteInstance *)accentSprite) == ANIM_STEP_FINISHED) {
            accentSprite->lastVariantId = -1;
        }
        SpriteDraw_Emit(accentSprite);
    }
    return animResult;
}

void NewGameOpeningArrivalC_Create(void)
{
    NewGameOpeningArrivalBCState *strc9C = TASK_PAYLOAD(Tasks_Spawn(NewGameOpeningArrivalC_TaskInit, sizeof(NewGameOpeningArrivalBCState), 0x100U, 0U, NewGameOpeningArrivalC_OnDestroy));
    strc9C->phase = 0;
    strc9C->waitFrames = 0;
    strc9C->qX = -Q(40);
    strc9C->qY = +Q(121);
}

void NewGameOpeningArrivalC_OnDestroy(TaskNode *t)
{
    NewGameOpeningArrivalBCState *strc9C = TASK_PAYLOAD(t);
    VramHeap_Release(strc9C->sprThird.tiles);
}

void NewGameOpeningArrivalB_Create(void)
{
    NewGameOpeningArrivalBCState *strc9C = TASK_PAYLOAD(Tasks_Spawn(NewGameOpeningArrivalB_TaskInit, sizeof(NewGameOpeningArrivalBCState), 0x100U, 0U, NewGameOpeningArrivalB_OnDestroy));
    strc9C->phase = 0;
    strc9C->waitFrames = 0;
    strc9C->qX = +Q(190);
    strc9C->qY = -Q(40);
}

void NewGameOpeningArrivalB_OnDestroy(TaskNode *t)
{
    NewGameOpeningArrivalBCState *strc9C = TASK_PAYLOAD(t);

    VramHeap_Release(strc9C->sprThird.tiles);
    VramHeap_Release(strc9C->sprFirst.tiles);
}

void NewGameOpeningDialog_OnDestroy(TaskNode *t)
{
    NewGameOpeningDialogState *strc9C = TASK_PAYLOAD(t);

    VramHeap_Release(strc9C->sprPanelSecond.tiles);
    EwramHeap_Release(strc9C->textBuffer);
}

void NewGameOpeningReply_Create(u8 speakerIndex, void **ppNextGlyphTiles, s32 *pTurnFlag, u8 *pLineIndex, SpriteInstance *pCapSprite, SpriteInstance *pSegmentSprite);
void NewGameOpeningDialog_TaskSpawnHelpers(void)
{
    NewGameOpeningDialogState *strcB8 = TASK_PAYLOAD(gRunningTask);

    if (strcB8->lineIndex == 0) {
        NewGameOpeningPortrait_Create(&strcB8->portraitPose, &strcB8->qPortraitPos);
        strcB8->lineIndex += 1;
        return;
    }
    strcB8->lineIndex = 0;
    NewGameOpeningReply_Create(strcB8->speakerIndex, &strcB8->textBuffer->nextGlyphTiles, &strcB8->qY, &strcB8->lineIndex, &strcB8->sprPanelSecond, &strcB8->sprPanelThird);
    gRunningTask->entryFn = NewGameOpeningDialog_TaskPrintLine;
}

bool32 NewGameOpeningDialog_SlidePanelIn(NewGameOpeningDialogState *dialog)
{
    s32 qPanelX;
    s32 qPanelXNext;

    qPanelX = dialog->qPanelPos.x;
    if ((qPanelX >= 0) || (qPanelXNext = qPanelX + 0x500, dialog->qPanelPos.x = qPanelXNext, (qPanelXNext > 0))) {
        dialog->qPanelPos.x = 0;
        return 1;
    }
    return 0;
}

s32 NewGameOpeningDialog_UpdatePortraitAnchor(NewGameOpeningDialogState *dialog)
{
    dialog->qPortraitPos.x = dialog->qPanelPos.x + 0x2000;
    dialog->qPortraitPos.y = dialog->qPanelPos.y + 0x2C00;
    return 0;
}

void NewGameOpeningReply_Create(u8 speakerIndex, void **ppNextGlyphTiles, s32 *pTurnFlag, u8 *pLineIndex, SpriteInstance *pCapSprite, SpriteInstance *pSegmentSprite)
{
    s32 unusedSlot;
    u32 bufferSize = 0;
    NotifTextState *notifAlloc;
    NotifTextState *notifRef;
    NewGameOpeningDialogState *strcB8 = TASK_PAYLOAD(Tasks_Spawn(NewGameOpeningReply_TaskSpawnSpeaker, sizeof(NewGameOpeningDialogState), 0x100U, 0U, NewGameOpeningReply_OnDestroy));
    strcB8->lineIndex = 0;
    strcB8->reserved14 = pLineIndex;
    strcB8->speakerIndex = speakerIndex;
    strcB8->portraitPose = 0;
    strcB8->readyForLine = 1;
    strcB8->pTurnFlag = pTurnFlag;
    strcB8->textId = 0x12;
    strcB8->qPanelPos.x = 0x1C200;
    strcB8->qPanelPos.y = 0x6200;
    strcB8->qPortraitPos.x = 0x1C200;
    strcB8->qPortraitPos.y = 0x9200;
    strcB8->spriteRefA = pCapSprite;
    strcB8->spriteRefB = pSegmentSprite;
    strcB8->reserved30 = ppNextGlyphTiles;
    bufferSize = 0xCACU;
    notifAlloc = EwramHeap_Acquire(bufferSize);
    strcB8->textBuffer = notifAlloc;
    notifAlloc->glyphCount = 0;
    strcB8->textBuffer->s = NULL;
    strcB8->textBuffer->glyphTilesBase = (void *)(OBJ_VRAM0 + 0x2F00);
    CpuFastFill(0, strcB8->textBuffer->glyphTilesBase, 0xF00);
    notifRef = strcB8->textBuffer;
    notifRef->nextGlyphTiles = notifRef->glyphTilesBase;
}

void NewGameOpeningPortrait_OnDestroy(TaskNode *t)
{
    NewGameOpeningPortraitState *strcB4 = TASK_PAYLOAD(t);
    VramHeap_Release(strcB4->sprParts->tiles);
}

void NewGameOpeningPortrait_SlideOut(NewGameOpeningPortraitState *strcB4);
void NewGameOpeningPortrait_TaskUpdate(void)
{
    NewGameOpeningPortraitState *strcB4 = TASK_PAYLOAD(gRunningTask);

    NewGameOpeningPortrait_Display(strcB4);
    if (*strcB4->pPose == 0xFF) {
        NewGameOpeningPortrait_SlideOut(strcB4);
    }
    if (gBlendRegs.fadeAmount == 0x10) {
        Tasks_Kill(gRunningTask);
    }
}

void NewGameOpeningPortrait_SlideOut(NewGameOpeningPortraitState *strcB4)
{
    if (strcB4->qOffsetX > -Q(70)) {
        strcB4->qOffsetX -= Q(1);
    }
}

void NewGameOpeningSpeaker_OnDestroy(TaskNode *t)
{
    NewGameOpeningSpeakerState *strc134 = TASK_PAYLOAD(t);
    VramHeap_Release(strc134->sprBody->tiles);
}

bool32 NewGameOpeningSpeaker_MoveAccent(NewGameOpeningSpeakerState *strc134);
void NewGameOpeningSpeaker_DisplayAccent(NewGameOpeningSpeakerState *strc134);
void NewGameOpeningSpeaker_TaskUpdate(void)
{
    NewGameOpeningSpeakerState *strc134 = TASK_PAYLOAD(gRunningTask);
    u16 unusedValue;

    NewGameOpeningSpeaker_Display(strc134);
    if (gBlendRegs.fadeAmount == 0x10) {
        Tasks_Kill(gRunningTask);
        return;
    }
    if ((strc134->speakerIndex == 0) && (*strc134->pPose == 2)) {
        if (NewGameOpeningSpeaker_MoveAccent(strc134) == 0) {
            NewGameOpeningSpeaker_DisplayAccent(strc134);
            return;
        }

        if (++strc134->holdFrames < 60) {
            NewGameOpeningSpeaker_DisplayAccent(strc134);
        }
    }
}

void NewGameOpeningSpeaker_DisplayAccent(NewGameOpeningSpeakerState *strc134)
{
    SpriteInstance *sprite;
    s32 baseX;
    s32 baseY;

    sprite = &strc134->sprExtra;
    baseX = (s32)*strc134->pAnchorX >> 8;
    sprite->x = (s16)baseX;
    baseY = (s32)*strc134->pAnchorY >> 8;
    sprite->y = (s16)baseY;
    sprite->x = baseX + ((s32)strc134->qAccentOffset.x >> 8);
    sprite->y = baseY + ((s32)strc134->qAccentOffset.y >> 8);
    SpriteDraw_Emit(sprite);
}

bool32 NewGameOpeningSpeaker_MoveAccent(NewGameOpeningSpeakerState *strc134)
{
    strc134->qAccentOffset.x = Q(20);

    if (strc134->qAccentOffset.y < -Q(24)) {
        strc134->qAccentOffset.y += Q(0.25);

        if (strc134->qAccentOffset.y > -Q(24)) {
            strc134->qAccentOffset.y = -Q(24);
            return 1;
        }
    } else {
        strc134->qAccentOffset.y = -Q(24);
        return 1;
    }
    return 0;
}

void NewGameOpeningReply_OnDestroy(TaskNode *t)
{
    NewGameOpeningDialogState *strcB8 = TASK_PAYLOAD(t);
    EwramHeap_Release(strcB8->textBuffer);
}

void NewGameOpeningReply_TaskSpawnSpeaker(void)
{
    NewGameOpeningDialogState *strcB8 = TASK_PAYLOAD(gRunningTask);

    if (strcB8->lineIndex == 0) {
        NewGameOpeningSpeaker_Create(&strcB8->portraitPose, &strcB8->qPortraitPos, strcB8->speakerIndex);
        strcB8->lineIndex += 1;
        return;
    }
    strcB8->lineIndex = 0;
    gRunningTask->entryFn = NewGameOpeningReply_TaskPrintLine;
}

void NewGameOpeningReply_TaskFinish(void)
{
    NewGameOpeningDialogState *reply = TASK_PAYLOAD(gRunningTask);

    reply->qY = 0;
    NewGameOpeningReply_DisplayPanel(reply);
    NotificationText_Draw(reply->textBuffer);
    if (gBlendRegs.fadeAmount == 0x10) {
        Tasks_Kill(gRunningTask);
    }
}

void NewGameOpeningReply_TaskWaitForTurn(void)
{
    NewGameOpeningDialogState *strcB8 = TASK_PAYLOAD(gRunningTask);
    s32 turnFlag;
    u16 pauseRemaining;

    NewGameOpeningReply_DisplayPanel(strcB8);
    if (strcB8->readyForLine == 0) {
        NotificationText_Draw(strcB8->textBuffer);
    }
    pauseRemaining = strcB8->pauseTimer;
    if (pauseRemaining != 0) {
        strcB8->pauseTimer = pauseRemaining - 1;
        return;
    }
    turnFlag = *strcB8->pTurnFlag;
    if (turnFlag == 1) {
        if (kNewGameOpeningReplyLines[strcB8->speakerIndex][strcB8->lineIndex] == 0xFF) {
            gRunningTask->entryFn = NewGameOpeningReply_TaskFinish;
        } else {
            strcB8->readyForLine = turnFlag;
            gRunningTask->entryFn = NewGameOpeningReply_TaskPrintLine;
        }
    }
}

bool32 NewGameOpeningReply_SlidePanelIn(NewGameOpeningDialogState *reply)
{
    s32 qPanelX;
    s32 qPanelXNext;

    qPanelX = reply->qPanelPos.x;
    if ((qPanelX <= 0xF000) || (qPanelXNext = qPanelX + 0xFFFFFB00, reply->qPanelPos.x = qPanelXNext, (qPanelXNext <= 0xEFFF))) {
        reply->qPanelPos.x = 0xF000;
        return 1;
    }
    return 0;
}

s32 NewGameOpeningReply_UpdatePortraitAnchor(NewGameOpeningDialogState *strcB8)
{
    strcB8->qPortraitPos.x = strcB8->qPanelPos.x - Q(32);
    strcB8->qPortraitPos.y = strcB8->qPanelPos.y + Q(44);
    return 0;
}

void NewGameOpening_OnDestroy(TaskNode *t)
{
    NewGameOpeningEndingState *strc14 = TASK_PAYLOAD(t);
    EwramHeap_Release(strc14->textBuffer);
}

void NewGameOpening_TaskNextLine(void)
{
    NewGameOpeningEndingState *strc14 = TASK_PAYLOAD(gRunningTask);
    if (kNewGameOpeningIntroTextIds[strc14->lineIndex] == 0xFF) {
        gRunningTask->entryFn = NewGameOpening_TaskStartIntro;
    } else {
        strc14->readyForLine = 1;
        gRunningTask->entryFn = NewGameOpening_TaskShowLine;
    }
}

void NewGameOpening_TaskStartIntro(void)
{
    TASKS_DESTROY_EVERY();
    BG_UPDATE_QUEUE_STALL();
    gBgSpriteListCount = 0;
    VRAM_COPY_QUEUE_STALL();

    OpeningRun_Create(0);
}

void NewGameOpeningEnding_OnDestroy(TaskNode *t) { }

void NewGameOpeningEnding_TaskWaitAndSave(void)
{
    NewGameOpeningEndingState *strc14 = TASK_PAYLOAD(gRunningTask);
    u32 unkC;

    NotificationText_Draw(strc14->textBuffer);

    unkC = ++strc14->waitFrames;
    if (unkC >= 60) {
        Game_RecordVsResult();
        SaveGame_WriteIfChanged();
        gRunningTask->entryFn = NewGameOpeningEnding_TaskReturnToTitle;
    }
}

void NewGameOpeningEnding_TaskReturnToTitle(void)
{
    LinkInit_DisableMultiSio();
    TitleScreen_Relaunch(1U);
}

void NewGameOpeningArrivalA_Create(void)
{
    NewGameOpeningArrivalAState *strc6C = TASK_PAYLOAD(Tasks_Spawn(NewGameOpeningArrivalA_TaskInit, sizeof(NewGameOpeningArrivalAState), 0x100U, 0U, NewGameOpeningArrivalA_OnDestroy));
    strc6C->phase = 0;
    strc6C->waitFrames = 0;
    strc6C->qX = 0xBE00;
    strc6C->qY = 0xFFFFD800;
}

void NewGameOpeningArrivalA_OnDestroy(TaskNode *t)
{
    NewGameOpeningArrivalAState *strc6C = TASK_PAYLOAD(t);
    VramHeap_Release(strc6C->sprSecond.tiles);
}

void NewGameOpeningArrivalA_TaskWaitThenTalk(void)
{
    NewGameOpeningArrivalAState *strc6C = TASK_PAYLOAD(gRunningTask);
    u16 unusedTimer;
    u16 unusedLimit;

    NewGameOpeningArrivalA_Display(strc6C);
    if (strc6C->waitFrames <= 0xD2) {
        if (++strc6C->waitFrames == 0xD2) {
            NewGameOpeningDialog_Create(0U);
        }
    }
    if (gBlendRegs.fadeAmount == 0x10) {
        Tasks_Kill(gRunningTask);
    }
}

u32 NewGameOpeningArrivalA_MoveDown(NewGameOpeningArrivalAState *strc6C)
{
    s32 qYNext;
    s32 qYCurrent;

    strc6C->qX = 0xBE00;
    qYCurrent = strc6C->qY;
    if (qYCurrent <= 0x79FF) {
        qYNext = qYCurrent + 0x300;
        strc6C->qY = qYNext;
        if (qYNext > Q(122)) {
            strc6C->qY = Q(122);
            return 1U;
        }
    } else {
        strc6C->qY = Q(122);
        return 1U;
    }

    return 0U;
}

AnimStepResult NewGameOpeningArrivalA_Display(NewGameOpeningArrivalAState *arrival)
{
    s32 result;
    SpriteInstance *s;

    if (arrival->phase < 3) {
        s = (SpriteInstance *)&arrival->sprFirst;
    } else {
        s = (SpriteInstance *)&arrival->sprSecond;
    }
    s->x = I(arrival->qX);
    s->y = I(arrival->qY);
    result = SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
    return result;
}

void NewGameOpeningArrivalB_TaskWaitThenTalk(void)
{
    NewGameOpeningArrivalBCState *strc9C = TASK_PAYLOAD(gRunningTask);
    u16 unusedTimer;
    u16 unusedLimit;

    NewGameOpeningArrivalB_Display(strc9C);
    if ((s32)(s16)strc9C->waitFrames <= 0x78) {
        if (++strc9C->waitFrames == 0x78) {
            NewGameOpeningDialog_Create(1U);
        }
    }
    if (gBlendRegs.fadeAmount == 0x10) {
        Tasks_Kill(gRunningTask);
    }
}

bool32 NewGameOpeningArrivalB_MoveDown(NewGameOpeningArrivalBCState *arrival)
{
    if (arrival->qY < Q(122)) {
        arrival->qY += 0x100;

        if (arrival->qY > Q(122)) {
            arrival->qY = Q(122);
            return 1;
        }
    } else {
        arrival->qY = Q(122);
        return 1;
    }

    return 0;
}

void NewGameOpeningArrivalC_TaskWaitThenTalk(void)
{
    NewGameOpeningArrivalBCState *strc9C = TASK_PAYLOAD(gRunningTask);

    NewGameOpeningArrivalC_Display(strc9C);

    if (strc9C->waitFrames <= 120) {
        if (++strc9C->waitFrames == 120) {
            NewGameOpeningDialog_Create(2U);
        }
    }
    if (gBlendRegs.fadeAmount == 0x10) {
        Tasks_Kill(gRunningTask);
    }
}

void NewGameOpeningResult_Create(u8 speakerIndex)
{
    NewGameOpeningResultState *strcA4;

    gDisplayControl = DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP | DISPCNT_MODE_1;
    strcA4 = TASK_PAYLOAD(Tasks_Spawn(NewGameOpeningResult_TaskInit, sizeof(NewGameOpeningResultState), 0x100U, 0U, NewGameOpeningResult_OnDestroy));
    strcA4->language = ACTIVE_SAVE_PTR->language;
    strcA4->speakerIndex = speakerIndex;
    strcA4->pose = 0x1B;
    strcA4->fadeSetupPending = 0;
    strcA4->qFadeY = 0;
    strcA4->qCharacterPos.x = 0x7800;
    strcA4->qCharacterPos.y = Q(kNewGameOpeningResultStartY[speakerIndex]);
    strcA4->reserved14.x = 0;
    strcA4->reserved14.y = 0;
    strcA4->qBgScroll.x = 0;
    strcA4->qBgScroll.y = 0;
    DmaFill32(3, 0, BG_CHAR_ADDR_FROM_BGCNT(2), 0x40);

    gBgFillTiles[2] = 0;
    gBgFillRects[2][0] = 0;
    gBgFillRects[2][1] = 0;
    gBgFillRects[2][2] = 0xFF;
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

    strcA4->tileVram = (void *)OBJ_VRAM0;
}

void NewGameOpeningResult_TaskInit(void)
{
    NewGameOpeningResultState *strcA4 = TASK_PAYLOAD(gRunningTask);

    {
        BgLayerState *bg = &strcA4->bgLayerA;
        gDisplayControl |= DISPCNT_BG0_ON;
        gBgControlRegs[0] = BGCNT_SCREENBASE(6) | BGCNT_CHARBASE(0) | BGCNT_TXT256x256 | BGCNT_PRIORITY(0);
        gBgScrollShadow[0][0] = -4;
        gBgScrollShadow[0][1] = -0xC;
        bg->tileGfx.dstAddr = (void *)BG_CHAR_ADDR(0);
        bg->tileGfx.animId = 0;
        bg->vramMap = (u16 *)BG_SCREEN_ADDR(6);
        bg->reserved18 = 0;
        bg->reserved1A = 0;
        bg->mapAssetId = kNewGameOpeningResultTilemaps[strcA4->speakerIndex][strcA4->language];
        bg->srcTileX = 0;
        bg->srcTileY = 0;
        bg->destTileX = 0;
        bg->destTileY = 0;
        bg->viewTilesX = 0x20;
        bg->viewTilesY = 0x20;
        bg->paletteOffset = 0;
        bg->flags = 0;
        BgLayer_RenderTilemap(bg);
    }
    {
        BgLayerState *bg = &strcA4->bgLayerB;
        gDisplayControl |= DISPCNT_BG1_ON;
        gBgControlRegs[1] = BGCNT_SCREENBASE(22) | BGCNT_CHARBASE(2) | BGCNT_TXT256x256 | BGCNT_PRIORITY(0);
        gBgScrollShadow[1][0] = 0;
        gBgScrollShadow[1][1] = 0;
        bg->tileGfx.dstAddr = (void *)BG_CHAR_ADDR(2);
        bg->tileGfx.animId = 0;
        bg->vramMap = (u16 *)BG_SCREEN_ADDR(22);
        bg->reserved18 = 0;
        bg->reserved1A = 0;
        bg->mapAssetId = 0x156;
        bg->srcTileX = 0;
        bg->srcTileY = 0;
        bg->destTileX = 0;
        bg->destTileY = 0;
        bg->viewTilesX = 0x20;
        bg->viewTilesY = 0x20;
        bg->paletteOffset = 0;
        bg->flags = 0;
        BgLayer_RenderTilemap(bg);
    }

    if (gCoreFlags & FLAGS_PALETTE_FILTER_BG) {
        PaletteFilter_UploadBgThroughMap(kNewGameOpeningResultPalettes[strcA4->speakerIndex], 0x10U, 0x20U);
    } else {
        DmaCopy16(3, kNewGameOpeningResultPalettes[strcA4->speakerIndex], &gBgPaletteShadow[0x10], 32 * sizeof(ColorBits));
        gCoreFlags |= SYS_FLAG_BG_PAL_DIRTY;
    }
    strcA4->speakerIndex = kNewGameOpeningResultCharacterIds[strcA4->speakerIndex];
    CharPortrait_Create(&strcA4->speakerIndex, &strcA4->pose, &strcA4->qCharacterPos, &strcA4->qCharacterPos.y, strcA4->tileVram);
    gRunningTask->entryFn = NewGameOpeningResult_TaskFadeIn;
}

void NewGameOpeningResult_TaskFadeIn(void)
{
    NewGameOpeningResultState *strcA4 = TASK_PAYLOAD(gRunningTask);
    if (strcA4->fadeSetupPending != 0) {
        gDisplayControl |= DISPCNT_WIN0_ON;
        gWindowRegs[0] = WIN_RANGE(0, DISPLAY_WIDTH);
        gWindowRegs[2] = WIN_RANGE(0, DISPLAY_HEIGHT);
        gWindowRegs[4] |= 0x3F;
        gWindowRegs[5] |= 0x1F;
        gBlendRegs.ctrlBits = 0x3FFF;
        gBlendRegs.fadeAmount = 0x10;
        strcA4->qFadeY = 0x1000U;
        strcA4->fadeSetupPending = 0;
    }
    NewGameOpeningResult_ScrollBackground(strcA4);
    if (gBlendRegs.fadeAmount != 0) {
        gBlendRegs.fadeAmount = (strcA4->qFadeY >> 8);
        strcA4->qFadeY -= Q(1);
        return;
    }
    gBlendRegs.fadeAmount = gBlendRegs.fadeAmount;
    m4aMPlayAllStop();
    m4aSongNumStart(BGM_VS_SUCCESS);
    gRunningTask->entryFn = NewGameOpeningResult_TaskWaitForButton;
}

void NewGameOpeningResult_TaskFadeOutAndWarp(void)
{
    NewGameOpeningResultState *strcA4 = TASK_PAYLOAD(gRunningTask);

    if (strcA4->fadeSetupPending != 0) {
        gDisplayControl |= DISPCNT_WIN0_ON;
        gWindowRegs[0] = WIN_RANGE(0, DISPLAY_WIDTH);
        gWindowRegs[2] = WIN_RANGE(0, DISPLAY_HEIGHT);
        gWindowRegs[4] |= 0x3F;
        gWindowRegs[5] |= 0x1F;
        gBlendRegs.ctrlBits = 0x3FFF;
        strcA4->qFadeY = 0U;
        strcA4->fadeSetupPending = 0U;
    }
    NewGameOpeningResult_ScrollBackground(strcA4);
    if (gBlendRegs.fadeAmount <= 0xFU) {
        gBlendRegs.fadeAmount = (strcA4->qFadeY >> 8);
        strcA4->qFadeY += Q(1);
        return;
    }
    strcA4->qCharacterPos.x = Q(310);
    strcA4->pose = 0x1D;
    gBlendRegs.fadeAmount = 0x10;

    TASKS_DESTROY_EVERY();
    BG_UPDATE_QUEUE_STALL();
    gBgSpriteListCount = 0;
    VRAM_COPY_QUEUE_STALL();

    StageEntry_WarpToLevel(LEVEL_ID_OF(gStageData.zone, ACT_SLOT_HUB_AREA), gStageData.act - 2);
}

void NewGameOpeningResult_OnDestroy(TaskNode *t) { }

void NewGameOpeningResult_TaskWaitForButton(void)
{
    NewGameOpeningResultState *strcA4 = TASK_PAYLOAD(gRunningTask);
    NewGameOpeningResult_ScrollBackground(strcA4);

    if (A_BUTTON & gKeysDown) {
        gRunningTask->entryFn = NewGameOpeningResult_TaskFadeOutAndWarp;
    }
}

void NewGameOpeningResult_ScrollBackground(NewGameOpeningResultState *strcA4)
{
    s32 unusedScrollX;
    s32 unusedScrollY;

    strcA4->qBgScroll.x += Q(0.75);
    strcA4->qBgScroll.y -= Q(0.75);
    gBgScrollShadow[1][0] = I(strcA4->qBgScroll.x);
    gBgScrollShadow[1][1] = I(strcA4->qBgScroll.y);
}
