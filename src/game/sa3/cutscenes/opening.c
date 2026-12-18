#include "global.h"
#include "core.h"
#include "flags.h"
#include "lib/m4a/m4a.h"
#include "malloc_ewram.h"
#include "game/stage_clear_results.h" // BossClearFloorAffine
#include "stage_entry.h" // StageEntry_WarpToLevel
#include "game/game.h"
#include "game/save.h"
#include "game/special_stage.h" // TitleScreen_Relaunch
#include "game/sa3/cutscenes/opening.h"
#include "game/sa3/stage/stage.h"
#include "constants/animations.h"
#include "constants/characters.h"
#include "constants/songs.h"
#include "constants/tilemaps.h"

typedef struct {
    /* 0x00 */ SpriteInstance sprRunnerA;
    /* 0x28 */ SpriteInstance sprRunnerB;
    /* 0x50 */ SpriteAffineParams tfRunnerA;
    /* 0x50 */ SpriteAffineParams tfRunnerB;
    /* 0x68 */ BgLayerState bgLayerA;
    /* 0x0A8 */ BgLayerState bgLayerB;
    /* 0x0E8 */ BgLayerState bgLayerC;
    /* 0x128 */ s16 introState;
    /* 0x12C */ BossClearFloorAffine *dmaBuffer;
    /* 0x130 */ u32 *hblankTable;
    /* 0x134 */ s16 floorCenterX;
    /* 0x136 */ s16 horizonY;
    /* 0x138 */ u16 floorScrollX;
    /* 0x13A */ u16 floorScrollY;
    /* 0x13C */ s16 phaseTimer;
    /* 0x13E */ s16 runProgress;
    /* 0x140 */ s16 floorScrollSpeedX;
    /* 0x142 */ s16 floorScrollSpeedY;
    /* 0x144 */ s16 reserved144;
    /* 0x146 */ s16 reserved146;
    /* 0x148 */ s16 reserved148;
    /* 0x14A */ s16 reserved14A;
    /* 0x14A */ s16 rampFrame;
    /* 0x14A */ ColorBits floorPalette[PAL_BANK_COLORS];
} OpeningRunState;

typedef struct {
    /* 0x00 */ u8 isNewGameIntro;
    /* 0x01 */ u8 scrollSpeed;
    /* 0x02 */ u8 pad02[0x2];
    /* 0x04 */ u16 delayFrames;
    /* 0x04 */ u16 reserved6;
    /* 0x04 */ u16 reserved8;
    /* 0x0C */ s32 qWindowHeight;
    /* 0x10 */ s32 pad10;
    /* 0x14 */ s32 qWindowTop;
    /* 0x18 */ s32 qScrollX;
    /* 0x1C */ s32 qScrollY;
    /* 0x20 */ BgLayerState bgLayerA;
    /* 0x60 */ BgLayerState bgLayerB;
} OpeningPanState;

typedef struct {
    /* 0x000 */ u8 startMode;
    /* 0x001 */ u8 speed;
    /* 0x002 */ u16 frameCounter;
    /* 0x004 */ u16 qFadeY;
    /* 0x006 */ u16 phaseSetupDone;
    /* 0x008 */ s32 qWindowHeight;
    /* 0x00C */ s32 pad0C;
    /* 0x010 */ s32 qWindowTop;
    /* 0x014 */ s32 qBgScrollX;
    /* 0x018 */ s32 qBgScrollY;
    /* 0x01C */ s32 qHandX;
    /* 0x020 */ s32 qHandY;
    /* 0x020 */ s32 qNameTagX;
    /* 0x020 */ s32 qNameTagY;
    /* 0x02C */ BgLayerState bgLayerA;
    /* 0x06C */ BgLayerState bgLayerB;
    /* 0x0AC */ SpriteInstance sprMain;
    /* 0x0D4 */ SpriteInstance sprPairA[2];
    /* 0x124 */ SpriteInstance sprPairB[2];
} OpeningEggmanState; /* 0x174 */

typedef struct {
    /* 0x00 */ u8 isNewGameIntro;
    /* 0x01 */ u8 pad01;
    /* 0x01 */ u16 frameCounter;
    /* 0x01 */ u16 qFadeY;
    /* 0x01 */ u16 phaseSetupDone;
    /* 0x01 */ s32 qWindowHeight;
    /* 0x01 */ s32 pad0C;
    /* 0x01 */ s32 qWindowTop;
    /* 0x54 */ BgLayerState bgLayerA;
    /* 0x54 */ BgLayerState bgLayerB;
} OpeningBackdropState;

typedef struct {
    /* 0x00 */ u8 slideSpeed;
    /* 0x01 */ u8 characterState;
    /* 0x02 */ u8 nameTagIndex; // Used for looking up name-tag GFX of characters
    /* 0x03 */ s8 slideDirection;
    /* 0x04 */ u16 frameCounter;
    /* 0x06 */ u16 reserved6;
    /* 0x08 */ u16 phaseSetupDone;
    /* 0x0C */ s32 qWindowHeight;
    /* 0x10 */ s32 pad10;
    /* 0x14 */ s32 qWindowTop;
    /* 0x18 */ s32 qCharacterX;
    /* 0x1C */ s32 qCharacterY;
    /* 0x20 */ s32 qNameTagX;
    /* 0x24 */ s32 qNameTagY;
    /* 0x24 */ u8 *tileVram;
    /* 0x2C */ SpriteInstance sprNameTag;
    /* 0x54 */ BgLayerState bgLayer;
} OpeningCharacterSlideState;

typedef struct {
    /* 0x00 */ u8 startMode;
    /* 0x01 */ u8 pad01;
    /* 0x02 */ u16 reserved2;
    /* 0x02 */ u16 qFadeY;
    /* 0x02 */ u16 reserved6;
    /* 0x08 */ s32 qWindowHeight;
    /* 0x0C */ s32 pad0C;
    /* 0x10 */ s32 qWindowTop;
    /* 0x14 */ BgLayerState bg;
} OpeningFadeState;

void OpeningRun_InitBackgrounds(OpeningRunState *strc170);
void OpeningRun_InitSprites(OpeningRunState *strc170);
void OpeningRun_UpdateFloorAffine(void);
void OpeningRun_TaskInit(void);
void OpeningRun_TaskWaitStart(void);
void OpeningRun_TaskPaletteRamp(void);
void OpeningRun_TaskRunAndFadeOut(void);
void OpeningRun_PositionRunners(s16 progress);
void OpeningRun_LoadFloorPalette(s16 param0);
void OpeningRun_TaskWaitBeforeBlend(void);
void OpeningRun_TaskCrossfade(void);
void OpeningRun_TaskSpawnNextScene(void);
void OpeningRun_OnDestroy(TaskNode *t);
void OpeningRun_TaskExit(void);
void OpeningRun_DisplayRunners(void);
s16 OpeningRun_CheckSkip(void);
void OpeningPan_Create(u8 param0);
void OpeningPan_InitBackgrounds(OpeningPanState *strcA0);
void OpeningPan_TaskInit(void);
void OpeningPan_TaskScroll(void);
void OpeningEggman_Create(u8 param0);
void OpeningEggman_InitSprites(OpeningEggmanState *opEggman);
void OpeningEggman_InitBackgrounds(OpeningEggmanState *opEggman);
void OpeningEggman_TaskOpenWindow(void);
void OpeningEggman_TaskScrollBackdrop(void);
void OpeningEggman_TaskShowNameTag(void);
void OpeningEggman_TaskFadeOut(void);
void OpeningEggman_TaskRaiseHand(void);
void OpeningEggman_TaskPressButton(void);
void OpeningBackdrop_Create(u8 param0);
void OpeningBackdrop_InitBackground(OpeningBackdropState *strc94_A);
void OpeningBackdrop_TaskInit(void);
void OpeningBackdrop_TaskReveal(void);
void OpeningBackdrop_TaskFadeOut(void);
void OpeningCard_Create(u8 param0);
void OpeningCard_InitBackground(OpeningFadeState *strc54);
void OpeningCard_TaskInit(void);
void OpeningCard_TaskFadeToRun(void);
void OpeningPan_OnDestroy(TaskNode *t);
void OpeningEggman_OnDestroy(TaskNode *t);
bool32 OpeningEggman_ScrollBackdrop(OpeningEggmanState *opEggman);
bool32 OpeningEggman_RaiseHand(OpeningEggmanState *opEggman);
void OpeningEggman_DisplayNameTag(OpeningEggmanState *opEggman);
void OpeningEggman_DisplayHand(OpeningEggmanState *opEggman);
void OpeningEggman_DisplayHandPressed(OpeningEggmanState *opEggman);
void OpeningBackdrop_OnDestroy(TaskNode *t);
void OpeningCard_OnDestroy(TaskNode *t);
void OpeningCast_Create(void);
void OpeningCast_InitGraphics(OpeningCharacterSlideState *strc94_B);
void OpeningCast_TaskOpenWindow(void);
void OpeningCast_TaskEnter(void);
void OpeningCast_TaskHold(void);
void OpeningCast_TaskNextCharacter(void);
void OpeningCast_TaskFinish(void);
void OpeningCast_OnDestroy(TaskNode *t);
bool32 OpeningCast_MoveCharacterIn(OpeningCharacterSlideState *strc94_B);
bool32 OpeningCast_DriftCharacter(OpeningCharacterSlideState *strc94_B);
bool32 OpeningCast_MoveCharacterOut(OpeningCharacterSlideState *strc94_B);
bool32 OpeningCast_MoveNameTagOut(OpeningCharacterSlideState *strc94_B); // TODO: Unused. Inline?
bool32 OpeningCast_MoveNameTagIn(OpeningCharacterSlideState *strc94_B);
void OpeningCast_DisplayNameTag(OpeningCharacterSlideState *strc94_B);

void *CharPortrait_Create(void *charListIndexPtr, void *selectStatePtr, void *qPosXPtr, void *qPosYPtr, void *vramStart);
extern ColorBits PaletteFilter_MapColor(ColorBits color);
extern ColorBits kOpeningCharacterPalettes[16 * 16];
extern const TileLoadEntryAnimFirst kOpeningEggmanTileLoads[5]; // TODO: 4 for Eggman's Hand + Button, 1 for Eggman's Nametag
extern const TileLoadEntryAnimFirst kOpeningNameTagTileLoads[PLAYABLE_COUNT];

void OpeningRun_Create(s16 state)
{
    OpeningRunState *strc170 = TASK_PAYLOAD(Tasks_Spawn(OpeningRun_TaskInit, sizeof(OpeningRunState), 0x1000U, 0U, OpeningRun_OnDestroy));

    if (state == 1 || state == 2) {
        gStageData.openingSkippable = 0;
    } else {
        gStageData.openingSkippable = 1;
    }
    strc170->floorCenterX = -240;
    strc170->horizonY = 0x8C;
    strc170->floorScrollX = 0;
    strc170->floorScrollY = 0;
    strc170->phaseTimer = 0;
    strc170->runProgress = 0;
    strc170->floorScrollSpeedX = 0;
    strc170->floorScrollSpeedY = -48;
    strc170->reserved144 = 0x10;
    strc170->reserved146 = 0x10;
    strc170->reserved148 = 0;
    strc170->reserved14A = 0;
    strc170->introState = state;
    gBlendRegs.ctrlBits = 0xFF;
    gBlendRegs.alphaWeights = 0;
    gBlendRegs.fadeAmount = 0x10;
}

void OpeningRun_InitBackgrounds(OpeningRunState *strc170)
{
    BgLayerState *bg2 = &strc170->bgLayerA;

    gDisplayControl = DISPCNT_OBJ_1D_MAP | DISPCNT_MODE_2;
    // TODO: BG0 and BG1 are unused in Mode 2... does the mode get changed later?
    gBgControlRegs[0] = BGCNT_SCREENBASE(31) | BGCNT_CHARBASE(3) | BGCNT_TXT256x256 | BGCNT_16COLOR | BGCNT_PRIORITY(0);
    gBgControlRegs[1] = BGCNT_SCREENBASE(23) | BGCNT_CHARBASE(2) | BGCNT_TXT256x256 | BGCNT_16COLOR | BGCNT_PRIORITY(0);
    gBgControlRegs[2] = BGCNT_SCREENBASE(11) | BGCNT_CHARBASE(0) | BGCNT_AFF256x256 | BGCNT_WRAP | BGCNT_256COLOR | BGCNT_PRIORITY(1);
    gBgScrollShadow[0][0] = 0;
    gBgScrollShadow[0][1] = 0;
    gBgScrollShadow[1][0] = 16;
    gBgScrollShadow[1][1] = 116;
    gBgScrollShadow[2][0] = 0;
    gBgScrollShadow[2][1] = 0;
    gBgScrollShadow[3][0] = 0;
    gBgScrollShadow[3][1] = 0;
    {
        bg2->tileGfx.dstAddr = BG_CHAR_ADDR(0);
        bg2->tileGfx.animId = 0;
        bg2->vramMap = BG_SCREEN_ADDR(11);
        bg2->reserved18 = 0;
        bg2->reserved1A = 0;
        bg2->mapAssetId = TILEMAP_OPENING_BG2_D;
        bg2->srcTileX = 0;
        bg2->srcTileY = 0;
        bg2->destTileX = 0;
        bg2->destTileY = 0;
        bg2->viewTilesX = 0x20;
        bg2->viewTilesY = 0x20;
        bg2->paletteOffset = 0;
        bg2->animFrameIdx = 0;
        bg2->animTicksLeft = 0;
        bg2->flags = BGLAYER_FLAG_AFFINE_HINT | BGLAYER_FLAGS_SLOT(2);
        bg2->scrollX = 0;
        bg2->scrollY = 0;
        BgLayer_RenderTilemap(bg2);
    }

    if ((strc170->introState == 3) || (strc170->introState == 5)) {
        BgLayerState *bg1 = &strc170->bgLayerC;
        bg1->tileGfx.dstAddr = BG_CHAR_ADDR(2);
        bg1->tileGfx.animId = 0;
        bg1->vramMap = BG_SCREEN_ADDR(23);
        bg1->reserved18 = 0;
        bg1->reserved1A = 0;
        bg1->mapAssetId = TILEMAP_OPENING_BG1_C;
        bg1->srcTileX = 0;
        bg1->srcTileY = 0;
        bg1->destTileX = 0;
        bg1->destTileY = 0;
        bg1->viewTilesX = 0x20;
        bg1->viewTilesY = 0x20;
        bg1->paletteOffset = 0;
        bg1->animFrameIdx = 0;
        bg1->animTicksLeft = 0;
        bg1->flags = BGLAYER_SKIP_PALETTE_UPLOAD | BGLAYER_FLAGS_SLOT(1);
        bg1->scrollX = 0;
        bg1->scrollY = 0;
        BgLayer_RenderTilemap(bg1);
    }

    if (strc170->introState == 1 || strc170->introState == 2) {
        BgLayerState *bg0 = &strc170->bgLayerB;
        bg0->tileGfx.dstAddr = BG_CHAR_ADDR(3);
        bg0->tileGfx.animId = 0;
        bg0->vramMap = BG_SCREEN_ADDR(31);
        bg0->reserved18 = 0;
        bg0->reserved1A = 0;
        if (strc170->introState == 1) {
            bg0->mapAssetId = TILEMAP_OPENING_BG0_B;
        } else {
            bg0->mapAssetId = TILEMAP_OPENING_BG0_C;
        }
        bg0->srcTileX = 0;
        bg0->srcTileY = 0;
        bg0->destTileX = 0;
        bg0->destTileY = 0;
        bg0->viewTilesX = 0x20;
        bg0->viewTilesY = 0x20;
        bg0->paletteOffset = 0;
        bg0->animFrameIdx = 0;
        bg0->animTicksLeft = 0;
        bg0->flags = BGLAYER_FLAGS_SLOT(0);
        bg0->scrollX = 0;
        bg0->scrollY = 0;
        BgLayer_RenderTilemap(bg0);
    }
}

void OpeningRun_InitSprites(OpeningRunState *strc170)
{

    SpriteAffineParams *tf = &strc170->tfRunnerA;
    SpriteInstance *s = &strc170->sprRunnerA;
    {
        s->tiles = OBJ_VRAM0;
        s->frameFlags = 0x1020;
        s->animId = (CHARACTER_SONIC * 163 + CHAR_ANIM_DEPTH_RUN); // TODO: 163 : Number of anims per character
        s->x = 130;
        s->y = 140;
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(17);
        s->qFrameTimer = 0;
        s->lastAnimId = -1;
        s->variant = 3;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;
        tf->rotation = 0;
        tf->qScaleX = -Q(0.875);
        tf->qScaleY = +Q(0.875);
        tf->x = s->x;
        tf->y = s->y;
    }
    {
        s = &strc170->sprRunnerB;
        tf = &strc170->tfRunnerB;
        s->tiles = OBJ_VRAM0 + (64 * TILE_SIZE_4BPP);
        s->frameFlags = 0x1021;
        s->animId = (CHARACTER_TAILS * 163 + CHAR_ANIM_DEPTH_RUN); // TODO: 163 : Number of anims per character
        s->x = 100;
        s->y = 140;
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(16);
        s->qFrameTimer = 0;
        s->lastAnimId = -1;
        s->variant = 4;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 1;
        s->hitboxSlots[0].index = -1;
        tf->rotation = 0;
        tf->qScaleX = -Q(1);
        tf->qScaleY = +Q(1);
        tf->x = s->x;
        tf->y = s->y;
    }
}

// TODO: Fake-match!
void OpeningRun_UpdateFloorAffine(void)
{
    OpeningRunState *strc170 = TASK_PAYLOAD(gRunningTask);
    s16 distFromHorizon;
    s16 scanline;
    u16 rowShift;
#ifndef NON_MATCHING
    register BossClearFloorAffine *bgAffine asm("r4");
#else
    BossClearFloorAffine *bgAffine;
#endif

    gHBlankDmaBytes = sizeof(*strc170->dmaBuffer);
    gHBlankDmaDest = (void *)&REG_BG2PA;
    gHBlankScrollFront = bgAffine = strc170->dmaBuffer;
    gCoreFlags |= SYS_FLAG_HBLANK_BUFFER_COPY;
    strc170->floorScrollX += strc170->floorScrollSpeedX;
    strc170->floorScrollX &= 0xFFF;
    strc170->floorScrollY += strc170->floorScrollSpeedY;
    strc170->floorScrollY &= 0x7FF;
    strc170->reserved148 += strc170->reserved144;
    strc170->reserved14A += strc170->reserved146;

    for (scanline = 0; scanline < DISPLAY_HEIGHT; scanline++, bgAffine++) {
        distFromHorizon = ABS(scanline - strc170->horizonY);
        rowShift = (strc170->hblankTable[distFromHorizon] * distFromHorizon * 2) + (strc170->floorScrollY * 0x10);
        if (scanline < strc170->horizonY) {
            if ((s16)rowShift < 0) {
                s32 shiftedValue = rowShift - Q(128);
                rowShift = shiftedValue;
            }
        } else if ((s16)rowShift >= 0) {
            rowShift += Q(128);
        }
        bgAffine->affineA = strc170->hblankTable[distFromHorizon] / 4;
        bgAffine->originXLow = (((strc170->hblankTable[distFromHorizon] * strc170->floorCenterX) >> 2) + (strc170->floorScrollX * 0x10));
        bgAffine->originYLow = rowShift;
    }
}

void OpeningRun_TaskInit(void)
{
    s16 *unusedPtr;
    s16 unusedShortA;
    s16 unusedShortB;
    s16 unusedShortC;
    s16 unusedShortD;
    s16 unusedIndexA;
    s16 unusedIndexB;
    s16 unusedIndexC;
    u16 unusedWordA;
    u16 unusedWordB;
    u16 unusedWordC;
    u32 unusedLong;
    s16 loopIndex;
    void (*unusedFn)(OpeningRunState *);
    void *unusedPtrB;
    BossClearFloorAffine *affineRegs;
#ifndef NON_MATCHING
    OpeningRunState *strc170 = TASK_PAYLOAD(gRunningTask);
    BossClearFloorAffine affineSrc;
    BossClearFloorAffine *pAffineSrc = &affineSrc;
    memset(pAffineSrc, 0, sizeof(*pAffineSrc));
    pAffineSrc->affineA = 0x100;
    pAffineSrc->affineD = 0x100;
#else
    OpeningRunState *strc170 = TASK_PAYLOAD(gRunningTask);
    BossClearFloorAffine affineSrc = { 0 };
    affineSrc.affineA = 0x100;
    affineSrc.affineD = 0x100;
#endif

    gDisplayControl = DISPCNT_OBJ_1D_MAP | DISPCNT_MODE_2;
    OpeningRun_InitBackgrounds(strc170);
    OpeningRun_InitSprites(strc170);
    strc170->dmaBuffer = EwramHeap_Acquire(DISPLAY_HEIGHT * sizeof(BossClearFloorAffine));

    affineRegs = strc170->dmaBuffer;
    for (loopIndex = 0; loopIndex < DISPLAY_HEIGHT; loopIndex++, affineRegs++) {
        CpuCopy16(&affineSrc, affineRegs, sizeof(*affineRegs));
    }
    strc170->hblankTable = EwramHeap_Acquire(256 * sizeof(*strc170->hblankTable));

    for (loopIndex = 0; loopIndex < 256; loopIndex++) {
        strc170->hblankTable[loopIndex] = 0x100000 / (s32)((loopIndex * 0x10) + 0x400);
    }
    for (loopIndex = 0; loopIndex < 16; loopIndex++) {
        gBgPaletteShadow[0x50 + loopIndex] = PaletteFilter_MapColor(0U);
    }
    gCoreFlags |= SYS_FLAG_BG_PAL_DIRTY;
    gBlendRegs.ctrlBits = 0x1D42;
    gBlendRegs.alphaWeights = BLDALPHA_BLEND(0x10, 0x10);
    gBlendRegs.fadeAmount = 0;
    strc170->rampFrame = 0;
    for (loopIndex = 0; loopIndex < 16; loopIndex++) {
        strc170->floorPalette[loopIndex] = 0;
    }

    // TODO: Can this switch be matched without fallthrough?
    switch (strc170->introState) {
        case 0:
            gRunningTask->entryFn = OpeningRun_TaskWaitBeforeBlend;
            break;
        case 1:
            m4aMPlayAllStop();
            m4aSongNumStart(BGM_INTRO);
        case 2: // FALLTHROUGH!
            strc170->phaseTimer = 10;
            gRunningTask->entryFn = OpeningRun_TaskWaitBeforeBlend;
            break;
        case 3:
            strc170->phaseTimer = 0;
            gRunningTask->entryFn = OpeningRun_TaskWaitStart;
            break;
        case 4:
            gRunningTask->entryFn = OpeningRun_TaskWaitBeforeBlend;
            break;
        case 5:
            strc170->phaseTimer = 0;
            gRunningTask->entryFn = OpeningRun_TaskWaitStart;
            break;
    }
}

void OpeningRun_TaskWaitStart(void)
{
    OpeningRunState *strc170 = TASK_PAYLOAD(gRunningTask);
    s16 unusedValue;

    gDisplayControl = 0x1641;

    if (OpeningRun_CheckSkip() == 0) {
        OpeningRun_PositionRunners(strc170->runProgress);
        OpeningRun_LoadFloorPalette(0);
        OpeningRun_DisplayRunners();
        OpeningRun_UpdateFloorAffine();
        if (strc170->phaseTimer > 0) {
            strc170->phaseTimer -= 1;
            return;
        }
        strc170->phaseTimer = 0;
        gRunningTask->entryFn = OpeningRun_TaskPaletteRamp;
    }
}

void OpeningRun_TaskPaletteRamp(void)
{
    OpeningRunState *strc170 = TASK_PAYLOAD(gRunningTask);
    s16 unusedSigned;
    u16 unusedUnsigned;

    if (OpeningRun_CheckSkip() == 0) {
        OpeningRun_PositionRunners(strc170->runProgress >> 1);
        OpeningRun_LoadFloorPalette(strc170->phaseTimer >> 3);
        OpeningRun_DisplayRunners();
        OpeningRun_UpdateFloorAffine();
        if (++strc170->phaseTimer <= 0x3F) {
            if (strc170->phaseTimer > 0x20) {
                strc170->runProgress = (u16)(strc170->runProgress + 1);
            }
        } else {
            strc170->runProgress = (u16)(strc170->runProgress + 1);
            OpeningRun_LoadFloorPalette(7);
            gRunningTask->entryFn = OpeningRun_TaskRunAndFadeOut;
        }
    }
}

void OpeningRun_TaskRunAndFadeOut(void)
{
    OpeningRunState *strc170 = TASK_PAYLOAD(gRunningTask);
    s16 i;

    strc170->rampFrame = (strc170->rampFrame + 1) & 0xFF;

    if (OpeningRun_CheckSkip() == 0) {
        OpeningRun_PositionRunners(strc170->runProgress >> 1);
        strc170->phaseTimer += 1;
        strc170->runProgress += 1;
        if (strc170->rampFrame == 0) {
            for (i = 0; i < (s32)ARRAY_COUNT(strc170->floorPalette); i++) {
                strc170->floorPalette[i] = 0;
            }
        }
        for (i = 0; i < (s32)ARRAY_COUNT(strc170->floorPalette); i++) {
            if (strc170->rampFrame > (i * 4)) {
                s16 chan = strc170->rampFrame - (i * 4);
                s16 mask = CHANNEL_VALUE_MASK;
                strc170->floorPalette[i] = (chan > mask) ? mask : chan;
            }
        }

        for (i = 0; i < (s32)PAL_BANK_COLORS; i++) {
            s32 color = CHANNEL_VALUE_MASK & strc170->floorPalette[i];
            gBgPaletteShadow[0x50 + i] = PaletteFilter_MapColor((color << COLOR_RED_SHIFT) | (color << COLOR_GREEN_SHIFT) | (color << COLOR_BLUE_SHIFT));
        }
        gCoreFlags |= SYS_FLAG_BG_PAL_DIRTY;
        OpeningRun_DisplayRunners();
        OpeningRun_UpdateFloorAffine();

        if (strc170->rampFrame == 0x95) {
            m4aMPlayFadeOut(&gMPlayInfo_BGM, 5U);
            m4aMPlayFadeOut(&gMPlayInfo_SE1, 5U);
            m4aMPlayFadeOut(&gMPlayInfo_SE2, 5U);
            m4aMPlayFadeOut(&gMPlayInfo_SE3, 5U);
        }

        if (strc170->rampFrame > 0x9F) {
            gBlendRegs.ctrlBits = 0xBF;
            gBlendRegs.alphaWeights = 0;
            gBlendRegs.fadeAmount = 0x10;
            gCoreFlags &= ~4;
            gRunningTask->entryFn = OpeningRun_TaskExit;
        }
    }
}

// TODO: Fake-match!
void OpeningRun_PositionRunners(s16 progress)
{
    OpeningRunState *strc170 = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &strc170->sprRunnerA;
    s32 tailsX;
    s32 halfProgress;
    s32 combinedOffset;
    s16 sonicScale;
    s16 tailsScaleRaw;
    s16 tailsScale;
    s32 tailsXBase;

    if (progress < 256) {
#ifndef NON_MATCHING
        register s32 rowOffset asm("r0");
#else
        s32 rowOffset;
#endif
        s16 *pUnk136 = &strc170->horizonY;
        rowOffset = ((progress + 32) >> 4) - 4;
        strc170->sprRunnerA.y = (u16)*pUnk136 - (rowOffset);
        strc170->tfRunnerA.y = strc170->sprRunnerA.y;
        rowOffset = ((progress >> 4) - 4);

        strc170->tfRunnerB.y = strc170->sprRunnerB.y = *pUnk136 - rowOffset;
        halfProgress = (progress >> 1);
        strc170->sprRunnerA.x = (halfProgress + 0x82);
        strc170->sprRunnerA.x += progress;
        strc170->tfRunnerA.x = strc170->sprRunnerA.x;
        combinedOffset = halfProgress + progress;
        sonicScale = 0xE0 - combinedOffset;
        if (sonicScale > 0) {
            strc170->tfRunnerA.qScaleX = -sonicScale;
            strc170->tfRunnerA.qScaleY = +sonicScale;
        }
        tailsX = (progress * 2);
        tailsXBase = (progress >> 2);
        tailsXBase -= 100;
        tailsX -= tailsXBase;
        strc170->sprRunnerB.x = tailsX;
        strc170->tfRunnerB.x = tailsX;
        tailsScaleRaw = 0x100 - combinedOffset;
        tailsScale = (s16)tailsScaleRaw;
        if (tailsScale > 0) {
            strc170->tfRunnerB.qScaleX = -tailsScale;
            strc170->tfRunnerB.qScaleY = +tailsScaleRaw;
        }
    }
}

void OpeningRun_LoadFloorPalette(s16 palId)
{
    OpeningRunState *strc170 = TASK_PAYLOAD(gRunningTask);
    ColorBits *palette;
    s16 i;

    if (palId < 0) {
        palId = 0;
    } else if (palId > 7) {
        palId = 7;
    }

    palette = &kOpeningCharacterPalettes[palId * (PAL_BANK_COLORS * sizeof(ColorBits))];
    for (i = 0; i < 32; i++) {
        s32 a = PaletteFilter_MapColor(palette[i]);
        gBgPaletteShadow[i] = a;
    }
    gCoreFlags |= SYS_FLAG_BG_PAL_DIRTY;
}

void OpeningRun_TaskWaitBeforeBlend(void)
{
    OpeningRunState *strc170 = TASK_PAYLOAD(gRunningTask);
    s16 stateCopy;
    s32 unusedValue;
    u16 unusedWord;

    gDisplayControl = 0x1441;
    gBlendRegs.ctrlBits = 0;
    gBlendRegs.alphaWeights = 0;
    gBlendRegs.fadeAmount = 0;
    strc170->phaseTimer -= 1;
    if (OpeningRun_CheckSkip() == 0) {
        OpeningRun_DisplayRunners();
        OpeningRun_UpdateFloorAffine();
        if (strc170->phaseTimer <= 0) {
            strc170->phaseTimer = 150;
            stateCopy = strc170->introState;
            if ((stateCopy != 0) && ((s32)stateCopy <= 3)) {
                gDisplayControl = 0x1541;
            }
            if (strc170->introState == 5) {
                gDisplayControl = 0x1541;
            }
            gBlendRegs.ctrlBits = 0x3F41;
            gBlendRegs.alphaWeights = 0x1000;
            gBlendRegs.fadeAmount = 0;
            gRunningTask->entryFn = OpeningRun_TaskCrossfade;
        }
    }
}

void OpeningRun_TaskCrossfade(void)
{
    OpeningRunState *strc170 = TASK_PAYLOAD(gRunningTask);
    s16 *unusedPtr;
    s16 timerValue;
    s16 fadeOutStep;
    s16 fadeInStep;
    s32 nextTimer;
    u16 unk13C = strc170->phaseTimer;

    nextTimer = unk13C - 1;
    timerValue = (s16)nextTimer;
    strc170->phaseTimer = nextTimer;
    if (timerValue > 0x8D) {
        fadeInStep = (0x96 - nextTimer) * 2;
        gBlendRegs.alphaWeights = ((0x10 - fadeInStep) << 8) | fadeInStep;
    } else if (timerValue <= 8) {
        fadeOutStep = nextTimer * 2;
        gBlendRegs.alphaWeights = (s16)(((0x10 - fadeOutStep) << 8) | fadeOutStep);
    } else {
        fadeInStep = 0x10;
        gBlendRegs.alphaWeights = 0x10;
    }

    if (OpeningRun_CheckSkip() == 0) {
        OpeningRun_DisplayRunners();
        OpeningRun_UpdateFloorAffine();
        if (strc170->phaseTimer <= 0) {
            switch (strc170->introState) {
                case 0:
                    break;
                case 1:
                    strc170->phaseTimer = 10;
                    break;
                case 2:
                    strc170->phaseTimer = 0x78;
                    gStageData.openingSkippable = 1;
                    break;
                case 3:
                case 4:
                case 5:
                default:
                    strc170->phaseTimer = 1;
                    break;
            }
            gDisplayControl = 0x1441;
            gRunningTask->entryFn = OpeningRun_TaskSpawnNextScene;
        }
    }
}

void OpeningRun_TaskSpawnNextScene(void)
{
    OpeningRunState *strc170 = TASK_PAYLOAD(gRunningTask);

    strc170->phaseTimer -= 1;
    if (OpeningRun_CheckSkip() == 0) {
        if (strc170->phaseTimer > 0) {
            OpeningRun_DisplayRunners();
            OpeningRun_UpdateFloorAffine();
            return;
        }
        gBlendRegs.ctrlBits = 0xFF;
        gBlendRegs.alphaWeights = 0;
        gBlendRegs.fadeAmount = 0x10;
        {
            switch (strc170->introState) {
                case 0:
                    OpeningPan_Create(1);
                    break;
                case 1:
                    OpeningPan_Create(0U);
                    break;
                case 2: {
                    OpeningCast_Create();
                } break;
                case 4:
                    OpeningEggman_Create(1);
                    break;
            }
        }
        Tasks_Kill(gRunningTask);
    }
}

void OpeningRun_OnDestroy(TaskNode *t)
{
    OpeningRunState *strc170 = TASK_PAYLOAD(t);
    EwramHeap_Release(strc170->dmaBuffer);
    EwramHeap_Release(strc170->hblankTable);
    gCoreFlags &= ~SYS_FLAG_HBLANK_BUFFER_COPY;
}

void OpeningRun_TaskExit(void)
{
    OpeningRunState *strc170 = TASK_PAYLOAD(gRunningTask);

    switch (strc170->introState) {
        case 3:
            TitleScreen_Relaunch(2U);
            return;
        case 5:
            gLoadedSaveGame.progressFlags |= 1;
            SaveGame_WriteIfChanged();
            StageEntry_WarpToLevel(2, 0);
            return;
    }
}

void OpeningRun_DisplayRunners(void)
{
    OpeningRunState *strc170 = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *tailsSprite;

    SpriteAnim_Step(&strc170->sprRunnerA);
    SpriteXform_Apply(&strc170->sprRunnerA, &strc170->tfRunnerA);
    SpriteDraw_Emit(&strc170->sprRunnerA);
    tailsSprite = &strc170->sprRunnerB;
    SpriteAnim_Step(tailsSprite);
    SpriteXform_Apply(tailsSprite, &strc170->tfRunnerB);
    SpriteDraw_Emit(tailsSprite);
}

s16 OpeningRun_CheckSkip(void)
{
    OpeningRunState *strc170 = TASK_PAYLOAD(gRunningTask);
    s16 unusedValue;

    if (gStageData.openingSkippable != 0) {
        if ((strc170->introState != 0) && (strc170->introState < 4) && (gKeysDown & START_BUTTON)) {
            gCoreFlags &= ~SYS_FLAG_HBLANK_BUFFER_COPY;
            TitleScreen_Relaunch(2U);
            return 1;
        }
    }

    return 0;
}

void OpeningPan_Create(u8 param0)
{
    OpeningPanState *strcA0;
    s32 unusedSlot;

    gDisplayControl = 0x1040;
    strcA0 = TASK_PAYLOAD(Tasks_Spawn(OpeningPan_TaskInit, sizeof(OpeningPanState), 0x100U, 0U, OpeningPan_OnDestroy));
    strcA0->qWindowTop = 0x3000;
    strcA0->qWindowHeight = 0x4000;
    strcA0->qScrollX = 0;
    strcA0->qScrollY = 0;
    strcA0->scrollSpeed = 2;
    strcA0->delayFrames = 0;
    strcA0->isNewGameIntro = param0;
    DmaFill32(3, 0, BG_CHAR_ADDR_FROM_BGCNT(0), 0x40);
    gBgFillTiles[1] = 0;
    gBgFillRects[1][0] = 0;
    gBgFillRects[1][1] = 0;
    gBgFillRects[1][2] = 0xFF;
    gBgFillRects[1][3] = 0x40;
    gBgFillTiles[2] = 0;
    gBgFillRects[2][0] = 0;
    gBgFillRects[2][1] = 0;
    gBgFillRects[2][2] = -1;
    gBgFillRects[2][3] = 0x40;
    OpeningPan_InitBackgrounds(strcA0);
    gBgPaletteShadow[0] = PaletteFilter_MapColor(0U);
    gCoreFlags |= SYS_FLAG_BG_PAL_DIRTY;
}

void OpeningPan_InitBackgrounds(OpeningPanState *strcA0)
{
    u16 *unusedDispCntPtr;

    gDisplayControl |= 0x200;
    gBgControlRegs[1] = 0xC81;
    gBgScrollShadow[1][0] = 0;
    gBgScrollShadow[1][1] = 0;
    {
        BgLayerState *bg1 = &strcA0->bgLayerB;
        bg1->tileGfx.dstAddr = BG_CHAR_ADDR(0);
        bg1->tileGfx.animId = 0;
        bg1->vramMap = BG_SCREEN_ADDR(12);
        bg1->reserved18 = 0;
        bg1->reserved1A = 0;
        bg1->mapAssetId = TILEMAP_OPENING_BG1_B;
        bg1->srcTileX = 0;
        bg1->srcTileY = 0;
        bg1->destTileX = 0;
        bg1->destTileY = 0;
        bg1->viewTilesX = 0x20;
        bg1->viewTilesY = 0x20;
        bg1->paletteOffset = 0;
        bg1->flags = 4 | BGLAYER_FLAGS_SLOT(1);
        unusedDispCntPtr = &gDisplayControl;
        BgLayer_RenderTilemap(bg1);
    }

    gDisplayControl |= 0x400;
    gBgControlRegs[2] = 0x5888;
    gBgScrollShadow[2][0] = 0;
    gBgScrollShadow[2][1] = 0;
    {
        BgLayerState *bg2 = &strcA0->bgLayerA;
        bg2->tileGfx.dstAddr = BG_CHAR_ADDR(2);
        bg2->tileGfx.animId = 0;
        bg2->vramMap = BG_SCREEN_ADDR(24);
        bg2->reserved18 = 0;
        bg2->reserved1A = 0;
        bg2->mapAssetId = TILEMAP_OPENING_BG2_B;
        bg2->srcTileX = 0;
        bg2->srcTileY = 0;
        bg2->destTileX = 0;
        bg2->destTileY = 0;
        bg2->viewTilesX = 0x20;
        bg2->viewTilesY = 0x20;
        bg2->paletteOffset = 0;
        bg2->flags = 4 | BGLAYER_FLAGS_SLOT(2);
        BgLayer_RenderTilemap(bg2);
    }
}

void OpeningPan_TaskInit(void)
{
    OpeningPanState *strcA0 = TASK_PAYLOAD(gRunningTask);
    gBlendRegs.ctrlBits = 0x3FFF;
    gDisplayControl |= 0x6000;
    gWindowRegs[WINREG_WIN0H] = 0xFF;
    gWindowRegs[WINREG_WIN1H] = 0xFF;
    gWindowRegs[WINREG_WIN1V] = 0xFF;
    gWindowRegs[WINREG_WININ] = 0x3117;
    gWindowRegs[WINREG_WINOUT] = 0;
    gBlendRegs.fadeAmount = 0x10;
    strcA0->reserved6 = 0x1000;
    strcA0->reserved8 = 1;
    gWindowRegs[WINREG_WIN0V] = (((s32)strcA0->qWindowTop >> 8) * WIN_RANGE(1, 1)) + ((s32)strcA0->qWindowHeight >> 8);
    gBlendRegs.alphaWeights = 0x1F;
    gBlendRegs.fadeAmount = 0x10;
    gRunningTask->entryFn = OpeningPan_TaskScroll;
}

void OpeningPan_TaskScroll(void)
{
    OpeningPanState *strcA0 = TASK_PAYLOAD(gRunningTask);
    s32 qScrollXNext;
    s32 qScrollX;
    s32 doneFlag;
    u16 unusedA;
    u16 unusedB;

    doneFlag = 0;
    if ((strcA0->delayFrames > 4U) || (++strcA0->delayFrames > 4U)) {
        qScrollX = strcA0->qScrollX;
        if (qScrollX <= 0x4FFF) {
            qScrollXNext = qScrollX + (strcA0->scrollSpeed << 8);
            strcA0->qScrollX = qScrollXNext;
            if (qScrollXNext > 0x4FFF) {
                strcA0->qScrollX = 0x5000;
                doneFlag += 1;
            }
        }
    }
    gWindowRegs[WINREG_WIN0V] = (((s32)strcA0->qWindowTop >> 8) * WIN_RANGE(1, 1)) + ((s32)strcA0->qWindowHeight >> 8);
    gBgScrollShadow[2][0] = (s16)((s32)strcA0->qScrollX >> 8);
    gBgScrollShadow[2][1] = (s16)((s32)strcA0->qScrollY >> 8);
    if (doneFlag != 0) {
        if (strcA0->isNewGameIntro == 0) {
            OpeningRun_Create(2U);
        } else {
            OpeningRun_Create(4U);
        }
        Tasks_Kill(gRunningTask);
    }
}

void OpeningEggman_Create(u8 param0)
{
    OpeningEggmanState *opEggman;
    // TODO: Can we match mask1 and the DispCnt part more cleanly?
    u32 mask1; // NOTE: For matching
    u16 *pDispCnt = &gDisplayControl;
    u32 dispCnt = 0x7140;
    *pDispCnt = dispCnt;

    opEggman = TASK_PAYLOAD(Tasks_Spawn(OpeningEggman_TaskOpenWindow, sizeof(OpeningEggmanState), 0x100U, 0U, OpeningEggman_OnDestroy));
    opEggman->startMode = param0;
    opEggman->qWindowTop = 0x4000;
    opEggman->qWindowHeight = 0x2000;
    opEggman->qBgScrollX = 0;
    opEggman->qBgScrollY = 0xFFFF9C00;
    opEggman->qNameTagX = 0xE600;
    opEggman->qNameTagY = 0x8200;
    opEggman->qHandX = 0xB400;
    opEggman->qHandY = 0xA000;
    mask1 = 1;
    opEggman->speed = 1;
    opEggman->phaseSetupDone = 0;
    opEggman->qFadeY = 0;
    opEggman->frameCounter = 0;
    DmaFill32(3, 0, BG_CHAR_ADDR_FROM_BGCNT(0), 0x40);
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
    OpeningEggman_InitBackgrounds(opEggman);
    gWindowRegs[WINREG_WIN0V] = (I(opEggman->qWindowTop) * WIN_RANGE(1, 1)) + I(opEggman->qWindowHeight);
    if (opEggman->startMode != 0) {
        gBgPaletteShadow[0] = PaletteFilter_MapColor(0);
    } else {
        gBgPaletteShadow[0] = PaletteFilter_MapColor(0xFFFF);
    }
    gCoreFlags |= mask1;
}

void OpeningEggman_InitSprites(OpeningEggmanState *opEggman)
{
    s32 unusedA;
    s32 unusedB;
    u16 unusedWord;
    u8 *vramCursor;
    u8 unusedByteA;
    u8 spriteIndex;
    u8 unusedByteB;
    void *unusedPtr;

    spriteIndex = 0;
    vramCursor = OBJ_VRAM0;
    {
        SpriteInstance *s = &opEggman->sprMain;
        s->tiles = vramCursor;
        vramCursor += (kOpeningEggmanTileLoads->tileCount << 5);
        s->animId = kOpeningEggmanTileLoads->animId;
        s->variant = kOpeningEggmanTileLoads->variant;
        s->lastVariantId = 0xFF;
        s->x = (s16)((s32)opEggman->qNameTagX >> 8);
        s->y = (s16)((s32)opEggman->qNameTagY >> 8);
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    for (spriteIndex = 0; spriteIndex < 2; spriteIndex++) {
        SpriteInstance *s = &opEggman->sprPairA[spriteIndex];
        s->tiles = vramCursor;
        vramCursor += (kOpeningEggmanTileLoads[spriteIndex + 1].tileCount) << 5;
        s->animId = kOpeningEggmanTileLoads[spriteIndex + 1].animId;
        s->variant = kOpeningEggmanTileLoads[spriteIndex + 1].variant;
        s->lastVariantId = -1;
        s->x = I(opEggman->qHandX);
        s->y = I(opEggman->qHandY);
        s->oamOrderBits = 0x40;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    for (spriteIndex = 0; spriteIndex < 2; spriteIndex++) {
        SpriteInstance *s = &opEggman->sprPairB[spriteIndex];
        s->tiles = vramCursor;
        vramCursor += kOpeningEggmanTileLoads[spriteIndex + 3].tileCount << 5;
        s->animId = kOpeningEggmanTileLoads[spriteIndex + 3].animId;
        s->variant = kOpeningEggmanTileLoads[spriteIndex + 3].variant;
        s->lastVariantId = -1;
        s->x = I(opEggman->qHandX);
        s->y = I(opEggman->qHandY);
        s->oamOrderBits = 0x40;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }
}

void OpeningEggman_InitBackgrounds(OpeningEggmanState *opEggman)
{
    gDisplayControl |= DISPCNT_BG2_ON;
    gBgControlRegs[2] = 0x5888;
    gBgScrollShadow[2][0] = I(opEggman->qBgScrollX);
    gBgScrollShadow[2][1] = I(opEggman->qBgScrollY);
    {
        BgLayerState *bg2 = &opEggman->bgLayerA;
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
        bg2->viewTilesX = 0x20;
        bg2->viewTilesY = 0x20;
        bg2->paletteOffset = 0;
        bg2->flags = BGLAYER_FLAG_AFFINE_HINT | BGLAYER_FLAGS_SLOT(2);
        BgLayer_RenderTilemap(&opEggman->bgLayerA);
    }

    gDisplayControl |= DISPCNT_BG1_ON;
    gBgControlRegs[1] = 0x681;
    gBgScrollShadow[1][0] = 0;
    gBgScrollShadow[1][1] = 0;
    {
        BgLayerState *bg1 = &opEggman->bgLayerB;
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
        bg1->viewTilesX = 0x20;
        bg1->viewTilesY = 0x20;
        bg1->paletteOffset = 0;
        bg1->flags = BGLAYER_FLAG_AFFINE_HINT | BGLAYER_FLAGS_SLOT(1);
        BgLayer_RenderTilemap(bg1);
    }
}

void OpeningEggman_TaskOpenWindow(void)
{
    OpeningEggmanState *opEggman = TASK_PAYLOAD(gRunningTask);
    u8 doneCount = 0;
    if (opEggman->phaseSetupDone == 0) {
        gBlendRegs.ctrlBits = 0xC2;
        gDisplayControl |= 0x6000;
        gWindowRegs[WINREG_WIN0H] = 0xFF;
        gWindowRegs[WINREG_WIN1H] = 0xFF;
        gWindowRegs[WINREG_WIN1V] = 0xFF;
        gWindowRegs[WINREG_WININ] = 0x1137;
        gWindowRegs[WINREG_WINOUT] = 0;
        gBlendRegs.fadeAmount = 0x10;
        opEggman->qFadeY = 0x1000;
        opEggman->phaseSetupDone = 1;
        OpeningEggman_InitSprites(opEggman);
        gDisplayControl &= 0xFEFF;
    }

    if (opEggman->qWindowTop >= 0x3000) {
        opEggman->qWindowTop -= Q(1);
        if (opEggman->qWindowTop <= 0x3000) {
            opEggman->qWindowTop = 0x3000;
            doneCount += 1;
        }
    }

    if (opEggman->qWindowHeight <= 0x4000) {
        opEggman->qWindowHeight += 0x200;
        if (opEggman->qWindowHeight >= 0x4000) {
            opEggman->qWindowHeight = 0x4000;
            doneCount += 1;
        }
    }
    if (gBlendRegs.fadeAmount != 0) {
        gBlendRegs.fadeAmount = (u16)((u16)opEggman->qFadeY >> 8);
        opEggman->qFadeY -= Q(1);
    } else {
        doneCount += 1;
    }
    gWindowRegs[WINREG_WIN0V] = (I(opEggman->qWindowTop) * WIN_RANGE(1, 1)) + I(opEggman->qWindowHeight);
    if (doneCount == 3) {
        gBlendRegs.ctrlBits = 0xF0;
        gWindowRegs[WINREG_WININ] = 0x3017;
        gBlendRegs.alphaWeights = 0x1F;
        gBlendRegs.fadeAmount = 0;
        opEggman->phaseSetupDone = 0;
        opEggman->qFadeY = 0;
        gRunningTask->entryFn = OpeningEggman_TaskScrollBackdrop;
    }
}

void OpeningEggman_TaskScrollBackdrop(void)
{
    OpeningEggmanState *opEggman = TASK_PAYLOAD(gRunningTask);
    u16 unusedA;
    u16 unusedB;

    OpeningEggman_ScrollBackdrop(opEggman);
    if (gBlendRegs.fadeAmount < 0x10) {
        opEggman->qFadeY += 0x80;
        gBlendRegs.fadeAmount = I(opEggman->qFadeY);
    } else {
        gBgPaletteShadow[0] = PaletteFilter_MapColor(0U);
        gCoreFlags |= SYS_FLAG_BG_PAL_DIRTY;
    }
    opEggman->frameCounter += 1;
    if (opEggman->frameCounter > 150) {
        opEggman->qFadeY = 0x1000;
        opEggman->frameCounter = 0;
        gBlendRegs.ctrlBits = 0xD0;
        gWindowRegs[WINREG_WININ] = 0x3017;
        gBlendRegs.alphaWeights = 0x1F;
        gBlendRegs.fadeAmount = 0x10;
        opEggman->phaseSetupDone = 0;
        opEggman->qFadeY = 0x1000;
        gBgPaletteShadow[0] = PaletteFilter_MapColor(0U);
        gCoreFlags |= SYS_FLAG_BG_PAL_DIRTY;
        gRunningTask->entryFn = OpeningEggman_TaskShowNameTag;
        return;
    }
    gWindowRegs[WINREG_WIN0V] = (I(opEggman->qWindowTop) * WIN_RANGE(1, 1)) + I(opEggman->qWindowHeight);
    gBgScrollShadow[2][0] = I(opEggman->qBgScrollX);
    gBgScrollShadow[2][1] = I(opEggman->qBgScrollY);

    if ((opEggman->startMode == 0) && (gKeysDown & START_BUTTON)) {
        TitleScreen_Relaunch(2U);
    }
}

void OpeningEggman_TaskShowNameTag(void)
{
    OpeningEggmanState *opEggman = TASK_PAYLOAD(gRunningTask);
    u16 unusedA;
    u16 unusedB;
    u16 bldYValue;

    if (opEggman->startMode == 0) {
        OpeningEggman_DisplayNameTag(opEggman);
    }
    bldYValue = gBlendRegs.fadeAmount;
    if (bldYValue == 0) {
        gBlendRegs.fadeAmount = bldYValue;
        opEggman->frameCounter += 1;
        if (opEggman->frameCounter > 60) {
            opEggman->frameCounter = bldYValue;
            opEggman->qFadeY = bldYValue;
            gRunningTask->entryFn = OpeningEggman_TaskFadeOut;
            return;
        }
    } else {
        opEggman->qFadeY -= Q(1);
        gBlendRegs.fadeAmount = I(opEggman->qFadeY);
    }

    gWindowRegs[WINREG_WIN0V] = (I(opEggman->qWindowTop) * WIN_RANGE(1, 1)) + I(opEggman->qWindowHeight);
    gBgScrollShadow[2][0] = I(opEggman->qBgScrollX);
    gBgScrollShadow[2][1] = I(opEggman->qBgScrollY);
    if ((opEggman->startMode == 0) && (gKeysDown & START_BUTTON)) {
        TitleScreen_Relaunch(2U);
    }
}

void OpeningEggman_TaskFadeOut(void)
{
    OpeningEggmanState *opEggman = TASK_PAYLOAD(gRunningTask);

    if (opEggman->startMode == 0) {
        OpeningEggman_DisplayNameTag(opEggman);
    }
    if (gBlendRegs.fadeAmount >= 0x10) {
        gBlendRegs.fadeAmount = 0x10;
        gWindowRegs[WINREG_WININ] = 0x2017;
        opEggman->frameCounter = 0;
        gRunningTask->entryFn = OpeningEggman_TaskRaiseHand;
        return;
    }
    opEggman->qFadeY += 0x100;
    gBlendRegs.fadeAmount = I(opEggman->qFadeY);
    gWindowRegs[WINREG_WIN0V] = (I(opEggman->qWindowTop) * WIN_RANGE(1, 1)) + I(opEggman->qWindowHeight);
    gBgScrollShadow[2][0] = I(opEggman->qBgScrollX);
    gBgScrollShadow[2][1] = I(opEggman->qBgScrollY);
    if ((opEggman->startMode == 0) && (gKeysDown & START_BUTTON)) {
        TitleScreen_Relaunch(2U);
    }
}

void OpeningEggman_TaskRaiseHand(void)
{
    OpeningEggmanState *opEggman = TASK_PAYLOAD(gRunningTask);

    OpeningEggman_DisplayHand(opEggman);
    if (OpeningEggman_RaiseHand(opEggman) == 1) {
        opEggman->frameCounter += 1;
        if (opEggman->frameCounter > 60) {
            opEggman->frameCounter = 0;
            gRunningTask->entryFn = OpeningEggman_TaskPressButton;
            return;
        }
    }
    gWindowRegs[WINREG_WIN0V] = (I(opEggman->qWindowTop) * WIN_RANGE(1, 1)) + I(opEggman->qWindowHeight);
    gBgScrollShadow[2][0] = I(opEggman->qBgScrollX);
    gBgScrollShadow[2][1] = I(opEggman->qBgScrollY);
    if ((opEggman->startMode == 0) && (gKeysDown & START_BUTTON)) {
        TitleScreen_Relaunch(2U);
    }
}

void OpeningEggman_TaskPressButton(void)
{
    OpeningEggmanState *opEggman = TASK_PAYLOAD(gRunningTask);

    OpeningEggman_DisplayHandPressed(opEggman);
    if (opEggman->frameCounter > 0x13U) {
        OpeningBackdrop_Create(opEggman->startMode);
        Tasks_Kill(gRunningTask);
        return;
    }
    opEggman->frameCounter += 1;
    gWindowRegs[WINREG_WIN0V] = (I(opEggman->qWindowTop) * WIN_RANGE(1, 1)) + I(opEggman->qWindowHeight);
    gBgScrollShadow[2][0] = I(opEggman->qBgScrollX);
    gBgScrollShadow[2][1] = I(opEggman->qBgScrollY);
    if ((opEggman->startMode == 0) && (gKeysDown & START_BUTTON)) {
        TitleScreen_Relaunch(2U);
    }
}

void OpeningBackdrop_Create(u8 param0)
{
    OpeningBackdropState *strc94_A;
    s32 unusedSlot;

    gDisplayControl = 0x1040;
    strc94_A = TASK_PAYLOAD(Tasks_Spawn(OpeningBackdrop_TaskInit, 0x94U, 0x100U, 0U, OpeningBackdrop_OnDestroy));
    strc94_A->isNewGameIntro = param0;
    strc94_A->qWindowTop = 0x3000;
    strc94_A->qWindowHeight = 0x4000;
    strc94_A->frameCounter = 0;
    DmaFill32(3, 0, BG_CHAR_ADDR_FROM_BGCNT(0), 0x40);
    gBgFillTiles[1] = 0;
    gBgFillRects[1][0] = 0;
    gBgFillRects[1][1] = 0;
    gBgFillRects[1][2] = 0xFF;
    gBgFillRects[1][3] = 0x40;
    gBgFillTiles[2] = 0;
    gBgFillRects[2][0] = 0;
    gBgFillRects[2][1] = 0;
    gBgFillRects[2][2] = -1;
    gBgFillRects[2][3] = 0x40;
    OpeningBackdrop_InitBackground(strc94_A);
    *gBgPaletteShadow = PaletteFilter_MapColor(0U);
    gCoreFlags |= SYS_FLAG_BG_PAL_DIRTY;
}

void OpeningBackdrop_InitBackground(OpeningBackdropState *strc94_A)
{
    gDisplayControl |= 0x200;
    gBgControlRegs[1] = 0xD81;
    gBgScrollShadow[1][0] = 0;
    gBgScrollShadow[1][1] = 0;
    {
        BgLayerState *bg1 = &strc94_A->bgLayerB;
        bg1->tileGfx.dstAddr = BG_CHAR_ADDR(0);
        bg1->tileGfx.animId = 0;
        bg1->vramMap = BG_SCREEN_ADDR(13);
        bg1->reserved18 = 0;
        bg1->reserved1A = 0;
        bg1->mapAssetId = TILEMAP_OPENING_BG1_B;
        bg1->srcTileX = 0;
        bg1->srcTileY = 0;
        bg1->destTileX = 0;
        bg1->destTileY = 0;
        bg1->viewTilesX = 0x20;
        bg1->viewTilesY = 0x20;
        bg1->paletteOffset = 0;
        bg1->flags = BGLAYER_FLAG_AFFINE_HINT | BGLAYER_FLAGS_SLOT(1);
        BgLayer_RenderTilemap(bg1);
    }
}

void OpeningBackdrop_TaskInit(void)
{
    OpeningBackdropState *strc94_A = TASK_PAYLOAD(gRunningTask);
    gBlendRegs.ctrlBits = 0x3FFF;
    gDisplayControl |= 0x6000;
    gWindowRegs[WINREG_WIN0H] = 0xFF;
    gWindowRegs[WINREG_WIN1H] = 0xFF;
    gWindowRegs[WINREG_WIN1V] = 0xFF;
    gWindowRegs[WINREG_WININ] = 0x3117;
    gWindowRegs[WINREG_WINOUT] = 0;
    gBlendRegs.fadeAmount = 0x10;
    strc94_A->qFadeY = 0x1000;
    strc94_A->phaseSetupDone = 1;
    gWindowRegs[WINREG_WIN0V] = (I(strc94_A->qWindowTop) * WIN_RANGE(1, 1)) + I(strc94_A->qWindowHeight);
    gBlendRegs.alphaWeights = 0x1F;
    gBlendRegs.fadeAmount = 0x10;
    gRunningTask->entryFn = OpeningBackdrop_TaskReveal;
}

void OpeningBackdrop_TaskReveal(void)
{
    OpeningBackdropState *strc94_A = TASK_PAYLOAD(gRunningTask);

    gWindowRegs[WINREG_WIN0V] = (I(strc94_A->qWindowTop) * WIN_RANGE(1, 1)) + I(strc94_A->qWindowHeight);

    strc94_A->frameCounter += 1;
    if (strc94_A->frameCounter == 4) {
        gDisplayControl |= 0x400;
    }
    if (strc94_A->frameCounter == 5) {
        gBgControlRegs[2] = 0x5D88;
        gBgScrollShadow[2][0] = 0;
        gBgScrollShadow[2][1] = 0;
        {
            BgLayerState *bg2 = &strc94_A->bgLayerA;
            bg2->tileGfx.dstAddr = BG_CHAR_ADDR(2);
            bg2->tileGfx.animId = 0;
            bg2->vramMap = BG_SCREEN_ADDR(29);
            bg2->reserved18 = 0;
            bg2->reserved1A = 0;
            bg2->mapAssetId = TILEMAP_OPENING_BG2_C;
            bg2->srcTileX = 0;
            bg2->srcTileY = 0;
            bg2->destTileX = 0;
            bg2->destTileY = 0;
            bg2->viewTilesX = 0x20;
            bg2->viewTilesY = 0x20;
            bg2->paletteOffset = 0;
            bg2->flags = 6;
            BgLayer_RenderTilemap(bg2);
        }
    }
    if ((u32)strc94_A->frameCounter > 0xAU) {
        strc94_A->phaseSetupDone = 0;
        gRunningTask->entryFn = OpeningBackdrop_TaskFadeOut;
        return;
    }
    if ((strc94_A->isNewGameIntro == 0) && (gKeysDown & START_BUTTON)) {
        TitleScreen_Relaunch(2U);
    }
}

void OpeningBackdrop_TaskFadeOut(void)
{
    OpeningBackdropState *strc94_A = TASK_PAYLOAD(gRunningTask);

    gWindowRegs[WINREG_WIN0V] = (I(strc94_A->qWindowTop) * WIN_RANGE(1, 1)) + I(strc94_A->qWindowHeight);

    if (strc94_A->phaseSetupDone == 0) {
        gBlendRegs.ctrlBits = 0x3FBF;
        gDisplayControl |= 0x6000;
        gWindowRegs[WINREG_WIN0H] = 0xFF;
        gWindowRegs[WINREG_WIN1H] = 0xFF;
        gWindowRegs[WINREG_WIN1V] = 0xFF;
        gWindowRegs[WINREG_WININ] = 0x24;
        gWindowRegs[WINREG_WINOUT] = 0;
        strc94_A->qFadeY = 0;
        strc94_A->phaseSetupDone = 1;
        gBlendRegs.fadeAmount = 0;
    }
    if ((u32)gBlendRegs.fadeAmount <= 0xEU) {
        strc94_A->qFadeY += 0x30;
        gBlendRegs.fadeAmount = I(strc94_A->qFadeY);
        return;
    }
    OpeningCard_Create(strc94_A->isNewGameIntro);
    Tasks_Kill(gRunningTask);
}

void OpeningCard_Create(u8 param0)
{
    OpeningFadeState *strc54;

    gDisplayControl = 0x7040;
    strc54 = TASK_PAYLOAD(Tasks_Spawn(OpeningCard_TaskInit, sizeof(OpeningFadeState), 0x100U, 0U, OpeningCard_OnDestroy));
    strc54->startMode = param0;
    strc54->qWindowTop = 0x3000;
    strc54->qWindowHeight = 0x4000;
    strc54->reserved2 = 0;
    DmaFill32(3, 0, BG_CHAR_ADDR_FROM_BGCNT(0), 0x40);
    gBgFillTiles[1] = 0;
    gBgFillRects[1][0] = 0;
    gBgFillRects[1][1] = 0;
    gBgFillRects[1][2] = 0xFF;
    gBgFillRects[1][3] = 0x40;
    gBgFillTiles[2] = 0;
    gBgFillRects[2][0] = 0;
    gBgFillRects[2][1] = 0;
    gBgFillRects[2][2] = -1;
    gBgFillRects[2][3] = 0x40;
    OpeningCard_InitBackground(strc54);
    gBgPaletteShadow[0] = PaletteFilter_MapColor(0U);
    gCoreFlags |= SYS_FLAG_BG_PAL_DIRTY;
}

void OpeningCard_InitBackground(OpeningFadeState *strc54)
{
    gDisplayControl |= 0x100;
    gBgControlRegs[0] = 0x5888;
    gBgScrollShadow[0][0] = 0;
    gBgScrollShadow[0][1] = 0;
    {
        BgLayerState *bg0 = &strc54->bg;
        bg0->tileGfx.dstAddr = BG_CHAR_ADDR(2);
        bg0->tileGfx.animId = 0;
        bg0->vramMap = BG_SCREEN_ADDR(24);
        bg0->reserved18 = 0;
        bg0->reserved1A = 0;
        bg0->mapAssetId = TILEMAP_OPENING_BG0_A;
        bg0->srcTileX = 0;
        bg0->srcTileY = 0;
        bg0->destTileX = 0;
        bg0->destTileY = 0;
        bg0->viewTilesX = 0x20;
        bg0->viewTilesY = 0x20;
        bg0->paletteOffset = 0;
        bg0->flags = 4;
        BgLayer_RenderTilemap(bg0);
    }
}

void OpeningCard_TaskInit(void)
{
    OpeningFadeState *strc54 = TASK_PAYLOAD(gRunningTask);
    gBlendRegs.ctrlBits = 0x3FBF;
    gDisplayControl |= 0x6000;
    gWindowRegs[WINREG_WIN0H] = 0xFF;
    gWindowRegs[WINREG_WIN1H] = 0xFF;
    gWindowRegs[WINREG_WIN1V] = 0xFF;
    gWindowRegs[WINREG_WININ] = 0x21;
    gWindowRegs[WINREG_WINOUT] = 0;
    gBlendRegs.fadeAmount = 0;
    strc54->qFadeY = 0;
    strc54->reserved6 = 1;
    gWindowRegs[WINREG_WIN0V] = (((s32)strc54->qWindowTop >> 8) * WIN_RANGE(1, 1)) + ((s32)strc54->qWindowHeight >> 8);
    gRunningTask->entryFn = OpeningCard_TaskFadeToRun;
}

void OpeningCard_TaskFadeToRun(void)
{
    OpeningFadeState *strc54 = TASK_PAYLOAD(gRunningTask);

    gWindowRegs[WINREG_WIN0V] = (((s32)strc54->qWindowTop >> 8) * WIN_RANGE(1, 1)) + ((s32)strc54->qWindowHeight >> 8);
    if (gBlendRegs.fadeAmount <= 0xEU) {
        strc54->qFadeY += 0x30;
        gBlendRegs.fadeAmount = I(strc54->qFadeY);
    } else {
        if (strc54->startMode != 0) {
            OpeningRun_Create(5);
        } else {
            OpeningRun_Create(3);
        }
        Tasks_Kill(gRunningTask);
        return;
    }

    if ((strc54->startMode == 0) && (gKeysDown & START_BUTTON)) {
        TitleScreen_Relaunch(2U);
    }
}

void OpeningPan_OnDestroy(TaskNode *t) { }

void OpeningEggman_OnDestroy(TaskNode *t) { }

u32 OpeningEggman_ScrollBackdrop(OpeningEggmanState *opEggman)
{
    if (opEggman->qBgScrollY < 0) {
        opEggman->qBgScrollY += (opEggman->speed << 8);
        if (opEggman->qBgScrollY >= 0) {
            opEggman->qBgScrollY = 0;
            return 1U;
        }
    }
    return 0U;
}

u32 OpeningEggman_RaiseHand(OpeningEggmanState *opEggman)
{
    if (opEggman->qHandY >= 0x7000) {
        opEggman->qHandY -= 0x80;
        opEggman->qHandY -= (opEggman->speed << 7);
        if (opEggman->qHandY <= 0x7000) {
            opEggman->qHandY = 0x7000;
            return 1U;
        }
    }
    return 0U;
}

void OpeningEggman_DisplayNameTag(OpeningEggmanState *opEggman)
{
    SpriteInstance *s = &opEggman->sprMain;
    s->x = I(opEggman->qNameTagX);
    s->y = I(opEggman->qNameTagY);
    SpriteDraw_Emit(s);
}

void OpeningEggman_DisplayHand(OpeningEggmanState *opEggman)
{
    SpriteInstance *sprite;
    u8 spriteSlot;

    spriteSlot = 0;
    do {
        sprite = &opEggman->sprPairA[spriteSlot];
        sprite->x = (s16)((s32)opEggman->qHandX >> 8);
        sprite->y = (s16)((s32)opEggman->qHandY >> 8);
        SpriteDraw_Emit(sprite);
        spriteSlot += 1;
    } while ((u32)spriteSlot <= 1U);
}

void OpeningEggman_DisplayHandPressed(OpeningEggmanState *opEggman)
{
    SpriteInstance *sprite;
    u8 spriteSlot;

    spriteSlot = 0;
    do {
        sprite = &opEggman->sprPairB[spriteSlot];
        sprite->x = (s16)((s32)opEggman->qHandX >> 8);
        sprite->y = (s16)((s32)opEggman->qHandY >> 8);
        SpriteDraw_Emit(sprite);
        spriteSlot += 1;
    } while ((u32)spriteSlot <= 1U);
}

void OpeningBackdrop_OnDestroy(TaskNode *t) { }

void OpeningCard_OnDestroy(TaskNode *t) { }

void OpeningCast_Create(void)
{
    gDisplayControl = 0x1040;
    {
        OpeningCharacterSlideState *strc94_B = TASK_PAYLOAD(Tasks_Spawn(OpeningCast_TaskOpenWindow, sizeof(OpeningCharacterSlideState), 0x100U, 0U, OpeningCast_OnDestroy));
        strc94_B->qWindowTop = 0x5000;
        strc94_B->qWindowHeight = 0;
        strc94_B->qCharacterX = -0x7800;
        strc94_B->qNameTagX = 0x12C00;
        strc94_B->qNameTagY = 0x5000;
        strc94_B->qCharacterY = 0x5000;
        strc94_B->slideSpeed = 4;
        strc94_B->slideDirection = 1;
        strc94_B->nameTagIndex = 0;
        strc94_B->characterState = 0x19;
        strc94_B->phaseSetupDone = 0;
        strc94_B->reserved6 = 0;
        strc94_B->frameCounter = 0;
        OpeningCast_InitGraphics(strc94_B);
        *gBgPaletteShadow = PaletteFilter_MapColor(0xFFFFU);
        gCoreFlags |= SYS_FLAG_BG_PAL_DIRTY;
        *gBgFillTiles = 0;
        gBgFillRects[0][0] = 0;
        gBgFillRects[0][1] = 0;
        gBgFillRects[0][2] = 0xFF;
        gBgFillRects[0][3] = 0x40;
        gWindowRegs[WINREG_WIN0V] = (((s32)strc94_B->qWindowTop >> 8) * WIN_RANGE(1, 1)) + ((s32)strc94_B->qWindowHeight >> 8);
    }
}

void OpeningCast_InitGraphics(OpeningCharacterSlideState *strc94_B)
{
    u32 tagIndex = strc94_B->nameTagIndex;
    u8 *vram = OBJ_VRAM0;
    {
        SpriteInstance *s = &strc94_B->sprNameTag;
        s->tiles = vram;
        vram += 0x680;
        strc94_B->tileVram = vram;
        s->animId = kOpeningNameTagTileLoads[tagIndex].animId;
        s->variant = kOpeningNameTagTileLoads[tagIndex].variant;
        s->lastVariantId = -1;
        s->x = I(strc94_B->qNameTagX);
        s->y = I(strc94_B->qNameTagY);
        s->oamOrderBits = 0x280;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    gDisplayControl |= 0x100;
    gBgControlRegs[0] = 0x5888;
    gBgScrollShadow[0][0] = 0;
    gBgScrollShadow[0][1] = 0x6E;

    {
        BgLayerState *bg0 = &strc94_B->bgLayer;
        bg0->tileGfx.dstAddr = BG_CHAR_ADDR(2);
        bg0->tileGfx.animId = 0;
        bg0->vramMap = BG_SCREEN_ADDR(24);
        bg0->reserved18 = 0;
        bg0->reserved1A = 0;
        bg0->mapAssetId = TILEMAP_OPENING_BG0_A;
        bg0->srcTileX = 0;
        bg0->srcTileY = 0;
        bg0->destTileX = 0;
        bg0->destTileY = 0;
        bg0->viewTilesX = 0x20;
        bg0->viewTilesY = 0x20;
        bg0->paletteOffset = 0;
        bg0->flags = BGLAYER_FLAG_AFFINE_HINT | BGLAYER_FLAGS_SLOT(0);
        BgLayer_RenderTilemap(&strc94_B->bgLayer);
    }
}

void OpeningCast_TaskOpenWindow(void)
{
    OpeningCharacterSlideState *strc94_B = TASK_PAYLOAD(gRunningTask);
    s32 unusedA;
    s32 unusedB;
    s32 unusedC;
    s32 unusedD;
    u8 doneCount;

    doneCount = 0;
    if (strc94_B->phaseSetupDone == 0) {
        gBlendRegs.ctrlBits = 0x3FFF;
        gDisplayControl |= 0x6000;
        gWindowRegs[WINREG_WIN0H] = 0xFF;
        gWindowRegs[WINREG_WIN1H] = 0xFF;
        gWindowRegs[WINREG_WIN1V] = 0xFF;
        gWindowRegs[WINREG_WININ] = 0x1011;
        gWindowRegs[WINREG_WINOUT] = 0;
        gBlendRegs.fadeAmount = 0x10;
        strc94_B->reserved6 = 0x1000;
        strc94_B->phaseSetupDone = 1;
        CharPortrait_Create(&strc94_B->nameTagIndex, &strc94_B->characterState, &strc94_B->qCharacterX, &strc94_B->qCharacterY, strc94_B->tileVram);
    }

    if (strc94_B->qWindowTop >= 0x4000) {
        strc94_B->qWindowTop -= Q(1);
        if (strc94_B->qWindowTop <= 0x4000) {
            strc94_B->qWindowTop = 0x4000;
            doneCount = 1;
        }
    }
    unusedC = strc94_B->qWindowHeight;
    if (strc94_B->qWindowHeight <= 0x2000) {
        strc94_B->qWindowHeight += 0x200;
        if (strc94_B->qWindowHeight >= 0x2000) {
            strc94_B->qWindowHeight = 0x2000;
            doneCount += 1;
        }
    }
    gWindowRegs[WINREG_WIN0V] = (I(strc94_B->qWindowTop) * WIN_RANGE(1, 1)) + I(strc94_B->qWindowHeight);
    if (doneCount == 2) {
        gBlendRegs.ctrlBits = 0x3FFF;
        gWindowRegs[WINREG_WININ] = 0x1011;
        gBlendRegs.alphaWeights = 0;
        gBlendRegs.fadeAmount = 0x10;
        strc94_B->phaseSetupDone = 0;
        gRunningTask->entryFn = OpeningCast_TaskEnter;
    }
}

void OpeningCast_TaskEnter(void)
{
    OpeningCharacterSlideState *strc94_B = TASK_PAYLOAD(gRunningTask);
    u16 unusedValue;

    OpeningCast_DisplayNameTag(strc94_B);
    gWindowRegs[WINREG_WIN0V] = (I(strc94_B->qWindowTop) * WIN_RANGE(1, 1)) + I(strc94_B->qWindowHeight);
    OpeningCast_MoveCharacterIn(strc94_B);

    if (strc94_B->frameCounter > 0x2CU) {
        strc94_B->frameCounter = 0;
        gRunningTask->entryFn = OpeningCast_TaskHold;
        return;
    }
    if (gKeysDown & START_BUTTON) {
        strc94_B->qCharacterX = 0x13600;
        strc94_B->characterState = 0x1D;
        TitleScreen_Relaunch(2U);
        return;
    }
    strc94_B->frameCounter += 1;
}

void OpeningCast_TaskHold(void)
{
    OpeningCharacterSlideState *strc94_B = TASK_PAYLOAD(gRunningTask);
    u16 frameCount;

    OpeningCast_DisplayNameTag(strc94_B);
    if (OpeningCast_MoveNameTagIn(strc94_B) == 1) {
        strc94_B->characterState = 0x1B;
    }
    OpeningCast_DriftCharacter(strc94_B);
    frameCount = strc94_B->frameCounter;
    if ((u32)frameCount > 0x77U) {
        strc94_B->frameCounter = 0;
        gRunningTask->entryFn = OpeningCast_TaskNextCharacter;
        return;
    }
    if (gKeysDown & START_BUTTON) {
        strc94_B->qCharacterX = 0x13600;
        strc94_B->characterState = 0x1D;
        TitleScreen_Relaunch(2U);
        return;
    }
    strc94_B->frameCounter = frameCount + 1;
}

// TODO: Fake-match!
void OpeningCast_TaskNextCharacter(void)
{
    OpeningCharacterSlideState *strc94_B = TASK_PAYLOAD(gRunningTask);
#ifndef NON_MATCHING
    register s32 poseValue asm("r1");
    register s32 offscreenX asm("r2") = 0x13600;
#else
    s32 poseValue;
    s32 offscreenX = 0x13600;
#endif
    s32 zero;

    strc94_B->qCharacterX = offscreenX;
    zero = 0;
    poseValue = 0x1D;
    strc94_B->characterState = poseValue;
    if (++strc94_B->nameTagIndex > 4U) {
        strc94_B->frameCounter = zero;
        gBlendRegs.ctrlBits = 0xA0;
        gWindowRegs[WINREG_WININ] = 0x3000;
        gWindowRegs[WINREG_WINOUT] = zero;
        gBlendRegs.fadeAmount = 0x10;
        gBgPaletteShadow[0] = PaletteFilter_MapColor(0U);
        gCoreFlags |= SYS_FLAG_BG_PAL_DIRTY;
        gRunningTask->entryFn = OpeningCast_TaskFinish;
    } else {
        strc94_B->characterState = 0x19;
        strc94_B->slideDirection = (strc94_B->slideDirection > 0) ? -1 : +1;
        if (strc94_B->slideDirection > 0) {
            strc94_B->qCharacterX = -0x7800;
            strc94_B->qNameTagX = 0x12C00;
        } else {
            strc94_B->qCharacterX = 0x16800;
            strc94_B->qNameTagX = -0x3C00;
        }
        {
            SpriteInstance *s = &strc94_B->sprNameTag;
            s->animId = kOpeningNameTagTileLoads[strc94_B->nameTagIndex].animId;
            s->variant = kOpeningNameTagTileLoads[strc94_B->nameTagIndex].variant;
            s->lastVariantId = -1;
            SpriteAnim_Step(s);
        }
        gRunningTask->entryFn = OpeningCast_TaskEnter;
    }
}

void OpeningCast_TaskFinish(void)
{
    OpeningCharacterSlideState *strc94_B = TASK_PAYLOAD(gRunningTask);
    ColorBits *bgPalette = BG_PLTT;

    gBlendRegs.ctrlBits = 0xA0;
    gWindowRegs[WINREG_WININ] = 0x3000;
    gWindowRegs[WINREG_WINOUT] = 0;
    gBlendRegs.fadeAmount = 0x10;
#if (COLOR_BITS_BYTES == 2)
    // Writes two colors in one go
    *(u32 *)(&bgPalette[0]) = 0;
#else
    bgPalette[0] = 0;
    bgPalette[1] = 0;
#endif

    if (strc94_B->frameCounter > 2U) {
        OpeningEggman_Create(0U);
        Tasks_Kill(gRunningTask);
        return;
    }
    strc94_B->frameCounter += 1;
}

void OpeningCast_OnDestroy(TaskNode *t) { }

bool32 OpeningCast_MoveCharacterIn(OpeningCharacterSlideState *strc94_B)
{
    if (strc94_B->frameCounter > 0xEU) {
        if (strc94_B->slideDirection > 0) {
            if (strc94_B->qCharacterX <= 0x9600) {
                strc94_B->qCharacterX += (strc94_B->slideSpeed << 9);
                if (strc94_B->qCharacterX >= 0x9600) {
                    strc94_B->qCharacterX = 0x9600;
                    return 1U;
                }
            }
        } else {
            if (strc94_B->qCharacterX >= 0x5A00) {
                strc94_B->qCharacterX -= (strc94_B->slideSpeed << 9);
                if (strc94_B->qCharacterX <= 0x5A00) {
                    strc94_B->qCharacterX = 0x5A00;
                    return 1U;
                }
            }
        }
    }

    return 0U;
}

u32 OpeningCast_DriftCharacter(OpeningCharacterSlideState *strc94_B)
{
    if (strc94_B->slideDirection > 0) {
        if (strc94_B->qCharacterX <= 0xF000) {
            strc94_B->qCharacterX += (strc94_B->slideSpeed << 5);
            if (strc94_B->qCharacterX >= 0xF000) {
                strc94_B->qCharacterX = 0xF000;
                return 1U;
            }
        }
    } else {
        if (strc94_B->qCharacterX >= 0x100) {
            strc94_B->qCharacterX -= (strc94_B->slideSpeed << 5);
            if (strc94_B->qCharacterX <= 0x100) {
                strc94_B->qCharacterX = 0x100;
                return 1U;
            }
        }
    }

    return 0U;
}

u32 OpeningCast_MoveCharacterOut(OpeningCharacterSlideState *strc94_B)
{
    if (strc94_B->slideDirection > 0) {
        if (strc94_B->qCharacterX <= 0x13600) {
            strc94_B->qCharacterX += (strc94_B->slideSpeed << 0xA);
            if (strc94_B->qCharacterX >= 0x13600) {
                strc94_B->qCharacterX = 0x13600;
                return 1U;
            }
        }
    } else {
        if (strc94_B->qCharacterX >= -0x4600) {
            strc94_B->qCharacterX -= (strc94_B->slideSpeed << 0xA);
            if (strc94_B->qCharacterX <= -0x4600) {
                strc94_B->qCharacterX = -0x4600;
                return 1U;
            }
        }
    }

    return 0U;
}

bool32 OpeningCast_MoveNameTagOut(OpeningCharacterSlideState *strc94_B)
{
    if (strc94_B->slideDirection > 0) {
        if (strc94_B->qNameTagX >= -0xC800) {
            strc94_B->qNameTagX -= (strc94_B->slideSpeed << 0xB);
            if (strc94_B->qNameTagX <= -0xC800) {
                strc94_B->qNameTagX = -0xC800;
                return 1U;
            }
        }
    } else {
        if (strc94_B->qNameTagX <= 0x1B800) {
            strc94_B->qNameTagX += (strc94_B->slideSpeed << 0xB);
            if (strc94_B->qNameTagX >= 0x1B800) {
                strc94_B->qNameTagX = 0x1B800;
                return 1U;
            }
        }
    }

    return 0U;
}

bool32 OpeningCast_MoveNameTagIn(OpeningCharacterSlideState *strc94_B)
{
    if (strc94_B->slideDirection > 0) {
        if (strc94_B->qNameTagX >= 0xA00) {
            strc94_B->qNameTagX -= (strc94_B->slideSpeed << 0xB);
            if (strc94_B->qNameTagX <= 0xA00) {
                strc94_B->qNameTagX = 0xA00;
                return 1U;
            }
        }
    } else {
        if (strc94_B->qNameTagX <= 0xE600) {
            strc94_B->qNameTagX += (strc94_B->slideSpeed << 0xB);
            if (strc94_B->qNameTagX >= 0xE600) {
                strc94_B->qNameTagX = 0xE600;
                return 1U;
            }
        }
    }

    return 0U;
}

void OpeningCast_DisplayNameTag(OpeningCharacterSlideState *strc94_B)
{
    SpriteInstance *s = &strc94_B->sprNameTag;
    s->x = I(strc94_B->qNameTagX);
    s->y = I(strc94_B->qNameTagY);
    SpriteDraw_Emit(s);
}
