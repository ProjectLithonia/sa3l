#include "global.h"
#include "core.h"
#include "lib/m4a/m4a.h"
#include "game/save.h"
#include "game/sa3/stage/stage.h"
#include "game/sa3/character_select.h"
#include "stage_entry.h"
#include "constants/songs.h"
#include "constants/tilemaps.h"

typedef struct {
    u8 charIds[5][2];
    u16 bestTimes[5][5];
} ZoneRankTable;

typedef struct {
    /* 0x000 */ u8 language;
    /* 0x001 */ u8 slideState;
    /* 0x002 */ u8 extraTitleCount;
    /* 0x003 */ u8 entryMode;
    /* 0x004 */ u8 titleYOffset;
    /* 0x005 */ u8 pad05[0xA];
    /* 0x00F */ s8 rowSlideStage[5];
    /* 0x014 */ s8 zoneCount;
    /* 0x015 */ s8 actsUnlocked[7];
    /* 0x01C */ u8 reserved1C;
    /* 0x01D */ u8 reserved1D;
    /* 0x01E */ s8 selectedAct;
    /* 0x01F */ s8 selectedZone;
    /* 0x020 */ u16 slideSpeed;
    /* 0x022 */ u16 reserved22;
    /* 0x024 */ s16 isBossList;
    /* 0x026 */ u16 qFadeValue;
    /* 0x028 */ u16 fadePhase;
    /* 0x02C */ s32 qWindowHeight;
    /* 0x030 */ s32 qTitleX;
    /* 0x034 */ s32 qTitleY;
    /* 0x038 */ s32 qBossTitleX;
    /* 0x038 */ s32 qBossTitleY;
    /* 0x03C */ u8 pad40[0x8];
    /* 0x038 */ s32 qSubtitleX;
    /* 0x038 */ s32 qSubtitleY;
    /* 0x03C */ u8 pad50[0x4];
    /* 0x054 */ s32 qWindowTop;
    /* 0x058 */ s32 qBgScrollX;
    /* 0x05C */ s32 qBgScrollY;
    /* 0x060 */ s32 qIndicatorX;
    /* 0x064 */ s32 qIndicatorY;
    /* 0x068 */ s32 qArrowLeftX;
    /* 0x06C */ s32 qArrowLeftY;
    /* 0x070 */ s32 qArrowRightX;
    /* 0x074 */ s32 qArrowRightY;
    /* 0x078 */ PointS32 rowPos[5];
    /* 0x0A0 */ u8 *vramNext;
    /* 0x0A4 */ SpriteInstance titleSprites[3]; // TODO: arr count unknown!
    /* 0x11C */ SpriteInstance indicatorSprite;
    /* 0x144 */ SpriteInstance arrowSprite;
    /* 0x16C */ SpriteInstance zoneNumberSprite;
    /* 0x194 */ SpriteInstance digitSprites[11];
    /* 0x34C */ SpriteInstance characterSprites[5];
    /* 0x414 */ SpriteInstance nameSeparatorSprite;
    /* 0x43C */ SpriteInstance timeSeparatorSprites[2];
    /* 0x48C */ BgLayerState bgOverlay;
    /* 0x4CC */ BgLayerState bgPanel;
    /* 0x50C */ BgLayerState bgPattern;
    /* 0x54C */ ZoneRankTable recordTables[7][4];
} TimeRecordBoard; /* 0xBDC */

void TimeRecord_InitState(TimeRecordBoard *trs);
void TimeRecord_LoadRecords(TimeRecordBoard *trs);
void TimeRecord_Create(u8 entryMode);
void TimeRecord_TaskBoot(void);
void TimeRecord_TaskFadeInTitle(void);
void TimeRecord_TaskInitActList(void);
void TimeRecord_TaskInitBossList(void);
void TimeRecord_TaskFadeInList(void);
void TimeRecord_TaskFadeOutList(void);
void TimeRecord_TaskExit(void);
void TimeRecord_TaskSlideTitleIn(void);
void TimeRecord_TaskMoveTitle(void);
void TimeRecord_TaskBrowse(void);
void TimeRecord_TaskCollapseTitle(void);
void TimeRecord_TaskModeSelect(void);
void TimeRecord_TaskSlideInRows(void);
void TimeRecord_HandleBrowseInput(TimeRecordBoard *trs, s32 unused);
void TimeRecord_InitSprites(TimeRecordBoard *trs);
void TimeRecord_InitBackgrounds(TimeRecordBoard *trs); // InitializeBackgrounds
void TimeRecord_HandleSlideKeys(TimeRecordBoard *trs);
s32 TimeRecord_MoveTitleToList(TimeRecordBoard *trs);
s32 TimeRecord_SlideRowsIn(TimeRecordBoard *trs);
s32 TimeRecord_FadeOnZoneChange(TimeRecordBoard *trs);
void TimeRecord_RenderZoneArrows(TimeRecordBoard *trs);
bool32 TimeRecord_SlideTitleRight(TimeRecordBoard *trs);
void TimeRecord_RenderRankTimes(TimeRecordBoard *trs);
void TimeRecord_RenderRankCharacters(TimeRecordBoard *trs);
void TimeRecord_TaskRestoreTitle(void);
s32 TimeRecord_SlideTitleLeft(TimeRecordBoard *trs);
void TimeRecord_SettleTitleY(TimeRecordBoard *trs);
s32 TimeRecord_SlideTitleBack(TimeRecordBoard *trs);
void TimeRecord_ScrollBackground(TimeRecordBoard *trs);
void TimeRecord_AnimateZoneArrows(TimeRecordBoard *trs);
void TimeRecord_BobIndicator(TimeRecordBoard *trs);
s32 TimeRecord_UpdateRowScroll(TimeRecordBoard *trs);
s32 TimeRecord_SlideTitleAndLabel(TimeRecordBoard *trs);
s32 TimeRecord_ShrinkWindow(TimeRecordBoard *trs);
s32 TimeRecord_ExpandWindow(TimeRecordBoard *trs);
void TimeRecord_UpdateWindow(TimeRecordBoard *trs);
void TimeRecord_RenderTitle(TimeRecordBoard *trs);
void TimeRecord_RenderBossTitle(TimeRecordBoard *trs);
void TimeRecord_RenderSubtitle(TimeRecordBoard *trs);
void TimeRecord_RenderIndicator(TimeRecordBoard *trs);
void TimeRecord_RenderZoneNumber(TimeRecordBoard *trs);
void TimeRecord_RenderActNumber(TimeRecordBoard *trs);
void TimeRecord_OnDestroy(TaskNode *t);

extern ColorBits PaletteFilter_MapColor(ColorBits color);
extern void Game_StartOptions(u16 entryMode);

extern const u8 kTimerDigitsSeconds[][2];
extern const u8 kTimerDigitsCentiseconds[][2];
extern const TileLoadEntryAnimFirst kVsCourseSelectLabelAnims[4];
extern const TileLoadEntryAnimFirst kVsCourseSelectSeparatorAnims[2];
extern const TileLoadEntryAnimFirst kTimeRecordDigitTileLoad;
extern const TileLoadEntryAnimFirst kTimeRecordIndicatorTile;
extern const TileLoadEntryAnimFirst kVsCourseSelectArrowAnim;
extern const TileLoadEntryAnimFirst kTimeRecordDigitTile;
extern const TaskEntryFn kTimeRecordEntryTasks[5];
extern const TileLoadEntryAnimFirst kTimeRecordCharacterTiles[10];
extern const s32 kTimeRecordRowYPositions[5];
extern const s32 kTimeRecordRowSlideThresholds[10];
extern const s8 kTimeRecordRowSlideSpeeds[10];
extern const s8 kTimeRecordPlaceholderDigits[5];
extern const u8 kTimeRecordCharacterWidths[10];

void TimeRecord_TaskBoot(void)
{
    TimeRecordBoard *trs = TASK_PAYLOAD(gRunningTask);

    DmaFill32(3, 0, BG_CHAR_ADDR_FROM_BGCNT(2), 0x40);

    gBgFillTiles[0] = 0;
    gBgFillRects[0][0] = 0;
    gBgFillRects[0][1] = 0;
    gBgFillRects[0][2] = 0xFF;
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

    TimeRecord_InitBackgrounds(trs);
    TimeRecord_InitSprites(trs);

    gBgPaletteShadow[0] = PaletteFilter_MapColor(0xFFFF);
    gRunningTask->entryFn = kTimeRecordEntryTasks[trs->entryMode];
}

void TimeRecord_InitState(TimeRecordBoard *trs)
{
    u8 i;

    trs->language = ACTIVE_SAVE_PTR->language;
    trs->slideState = 1;
    trs->extraTitleCount = 1;
    trs->reserved22 = 0;
    trs->reserved1C = 0;
    trs->reserved1D = 0;
    trs->qFadeValue = 0;
    trs->fadePhase = 0;
    trs->slideSpeed = 0xA;
    trs->isBossList = 0;
    trs->selectedAct = 0;
    trs->selectedZone = 0;
    trs->titleYOffset = 0;

    for (i = 0; i < ARRAY_COUNT(trs->rowPos); i++) {
        trs->rowPos[i].x = Q(i * 64 + 240);
        trs->rowPos[i].y = Q(i * 16 + 16);
        trs->rowSlideStage[i] = 0;
    }

    if (trs->entryMode == 0) {
        trs->zoneCount = 7;
    } else if (ACTIVE_SAVE_PTR->zoneUnlockCount > 7U) {
        trs->zoneCount = 7;
    } else {
        trs->zoneCount = ACTIVE_SAVE_PTR->zoneUnlockCount;
    }

    for (i = 0; i < ARRAY_COUNT(trs->actsUnlocked); i++) {
        if (trs->entryMode == 0) {
            trs->actsUnlocked[i] = 3;
        } else {
            if (ACTIVE_SAVE_PTR->stageClearBits[i]) {
                trs->actsUnlocked[i] = (ACTIVE_SAVE_PTR->stageClearBits[i] >> 1) + 1;
                if (trs->actsUnlocked[i] > 3) {
                    trs->actsUnlocked[i] = 3;
                }
            } else {
                trs->actsUnlocked[i] = 0;
            }
        }
    }

    trs->qTitleX = -0x3200;
    trs->qTitleY = 0x5000;
    trs->qArrowLeftX = 0x8400;
    trs->qArrowLeftY = 0x5000;
    trs->qArrowRightX = 0x7C00;
    trs->qArrowRightY = 0x5000;
    trs->qBgScrollX = 0;
    trs->qBgScrollY = 0;
    trs->qWindowTop = 0;
    trs->qWindowHeight = 0xA000;
    trs->qIndicatorX = 0x7800;
    trs->qIndicatorY = 0x2000;

    trs->vramNext = OBJ_VRAM0;
}

void TimeRecord_LoadRecords(TimeRecordBoard *trs)
{
    u8 zone;
    u16 allFrames;
    u8 digitFrames;
    u16 secs;
    u8 mins;
    u16 digitSecs;
    u8 rank;
#ifndef NON_MATCHING
    // TODO: Fake-match
    // These unused locals only bump the pseudo-register number of 'act', which
    // changes the order in which loop.c creates the hoisted (act << 2) / (act + 1)
    // invariants and therefore which stack slots they get spilled to.
    u8 unused0, unused1, unused2;
#endif
    u8 act;

    for (zone = 0; zone < ARRAY_COUNT(ACTIVE_SAVE_PTR->bestTimes.entries); zone++) {
        for (act = 0; act < ARRAY_COUNT(ACTIVE_SAVE_PTR->bestTimes.entries[0]); act++) {
            for (rank = 0; rank < ARRAY_COUNT(ACTIVE_SAVE_PTR->bestTimes.entries[0][0]); rank++) {
                trs->recordTables[zone][act].charIds[rank][0] = ACTIVE_SAVE_PTR->bestTimes.entries[zone][act][rank].mainCharacter;
                trs->recordTables[zone][act].charIds[rank][1] = ACTIVE_SAVE_PTR->bestTimes.entries[zone][act][rank].partnerCharacter;
                allFrames = ACTIVE_SAVE_PTR->bestTimes.entries[zone][act][rank].time;
                digitFrames = Mod(allFrames, 60);
                secs = Div(allFrames, 60);
                mins = Div(secs, 60);
                digitSecs = (secs - (mins * 60));

                trs->recordTables[zone][act].bestTimes[rank][4] = kTimerDigitsCentiseconds[digitFrames][1];
                trs->recordTables[zone][act].bestTimes[rank][3] = kTimerDigitsCentiseconds[digitFrames][0];
                trs->recordTables[zone][act].bestTimes[rank][2] = kTimerDigitsSeconds[digitSecs][1];
                trs->recordTables[zone][act].bestTimes[rank][1] = kTimerDigitsSeconds[digitSecs][0];
                trs->recordTables[zone][act].bestTimes[rank][0] = mins;
            }
        }
    }
}

void TimeRecord_InitSprites(TimeRecordBoard *trs)
{
    u32 langOffset = (trs->language) ? 1 : 0;
    SpriteInstance *s;
    u8 i;

    for (i = 0; i <= trs->extraTitleCount; i++) {
        s = &trs->titleSprites[1];

        if (i == 0) {
            s = &trs->titleSprites[0];
        }

        s->tiles = trs->vramNext;
        trs->vramNext += kVsCourseSelectLabelAnims[i + (langOffset * 2)].tileCount * TILE_SIZE_4BPP;
        s->animId = kVsCourseSelectLabelAnims[i + (langOffset * 2)].animId;
        s->variant = kVsCourseSelectLabelAnims[i + (langOffset * 2)].variant;
        s->lastVariantId = -1;
        s->x = I(trs->qTitleX);
        s->y = I(trs->qTitleY);
        s->oamOrderBits = 0xC0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    s = &trs->indicatorSprite;
    s->tiles = trs->vramNext;
    trs->vramNext += kTimeRecordIndicatorTile.tileCount << 5;
    s->animId = kTimeRecordIndicatorTile.animId;
    s->variant = kTimeRecordIndicatorTile.variant;
    s->lastVariantId = -1;
    s->x = (s16)((s32)trs->qIndicatorX >> 8);
    s->y = (s16)((s32)trs->qIndicatorY >> 8);
    s->oamOrderBits = 0x80;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0x80;
    SpriteAnim_Step(s);

    s = &trs->arrowSprite;
    s->tiles = trs->vramNext;
    trs->vramNext += kVsCourseSelectArrowAnim.tileCount << 5;
    s->animId = kVsCourseSelectArrowAnim.animId;
    s->variant = kVsCourseSelectArrowAnim.variant;
    s->lastVariantId = -1;
    s->x = (s16)((s32)trs->qArrowLeftX >> 8);
    s->y = (s16)((s32)trs->qArrowLeftY >> 8);
    s->oamOrderBits = 0xC0;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0;
    SpriteAnim_Step(s);

    s = &trs->zoneNumberSprite;
    s->tiles = trs->vramNext;
    trs->vramNext += kTimeRecordDigitTileLoad.tileCount * TILE_SIZE_4BPP;
    s->animId = kTimeRecordDigitTileLoad.animId;
    s->variant = kTimeRecordDigitTileLoad.variant;
    s->lastVariantId = -1;
    s->x = I(trs->qTitleX);
    s->y = I(trs->qTitleY);
    s->oamOrderBits = 0xC0;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0;
    SpriteAnim_Step(s);

    s = &trs->digitSprites[0];
    s->tiles = trs->vramNext;
    trs->vramNext += 0x80;
    s->animId = kTimeRecordDigitTileLoad.animId;
    s->variant = kTimeRecordDigitTileLoad.variant;
    s->lastVariantId = -1;
    s->x = I(trs->qTitleX);
    s->y = I(trs->qTitleY);
    s->oamOrderBits = 0xC0;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0;
    SpriteAnim_Step(s);

    if (trs->language == 0) {
        langOffset = 0;
    } else {
        langOffset = 5;
    }

    for (i = 0; i < ARRAY_COUNT(trs->characterSprites); i++) {
        s = &trs->characterSprites[i];
        s->tiles = trs->vramNext;
        trs->vramNext += kTimeRecordCharacterTiles[i + langOffset].tileCount << 5;
        s->animId = kTimeRecordCharacterTiles[i + langOffset].animId;
        s->variant = kTimeRecordCharacterTiles[i + langOffset].variant;
        s->lastVariantId = -1;
        s->x = I(trs->rowPos[i].x);
        s->y = I(trs->rowPos[i].y);
        s->oamOrderBits = 0xC0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

#ifndef NON_MATCHING
    // NOTE(Jace): No idea why it is needed here to match... but it is needed (for now?).
    s = &trs->titleSprites[2];
#endif

    for (i = 1; i < ARRAY_COUNT(trs->digitSprites); i++) {
        s = &trs->digitSprites[i];
        s->tiles = trs->vramNext;
        trs->vramNext += kTimeRecordDigitTile.tileCount * TILE_SIZE_4BPP;
        s->animId = kTimeRecordDigitTile.animId;
        s->variant = i + kTimeRecordDigitTile.variant;
        s->lastVariantId = -1;
        s->x = I(trs->rowPos[0].x);
        s->y = I(trs->rowPos[0].y);
        s->oamOrderBits = 0xC0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    s = &trs->nameSeparatorSprite;
    s->tiles = trs->vramNext;
    trs->vramNext += kTimeRecordDigitTile.tileCount * TILE_SIZE_4BPP;
    s->animId = kTimeRecordDigitTile.animId;
    s->variant = kTimeRecordDigitTile.variant;
    s->lastVariantId = -1;
    s->x = I(trs->rowPos[0].x);
    s->y = I(trs->rowPos[0].y);
    s->oamOrderBits = 0xC0;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0;
    SpriteAnim_Step(s);

    for (i = 0; i < ARRAY_COUNT(trs->timeSeparatorSprites); i++) {
        s = &trs->timeSeparatorSprites[i];
        s->tiles = trs->vramNext;
        trs->vramNext += kTimeRecordDigitTile.tileCount * TILE_SIZE_4BPP;
        s->animId = kTimeRecordDigitTile.animId;
        s->variant = 11 + kTimeRecordDigitTile.variant + i;
        s->lastVariantId = -1;
        s->x = I(trs->rowPos[0].x);
        s->y = I(trs->rowPos[0].y);
        s->oamOrderBits = 0xC0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    langOffset = (trs->language) ? 1 : 0;
    s = &trs->titleSprites[2];
    s->tiles = trs->vramNext;
    trs->vramNext += kVsCourseSelectSeparatorAnims[langOffset].tileCount << 5;
    s->animId = kVsCourseSelectSeparatorAnims[langOffset].animId;
    s->variant = kVsCourseSelectSeparatorAnims[langOffset].variant;
    s->lastVariantId = -1;
    s->x = I(trs->qSubtitleX);
    s->y = I(trs->qSubtitleY);
    s->oamOrderBits = 0xC0;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0;
    SpriteAnim_Step(s);

    s = &trs->zoneNumberSprite;
    s->tiles = trs->vramNext;
    trs->vramNext += 0x80;
    s->animId = kTimeRecordDigitTileLoad.animId;
    s->variant = kTimeRecordDigitTileLoad.variant;
    s->lastVariantId |= ~0;
    s->x = ((s32)trs->qTitleX >> 8) + 0x2000;
    s->y = I(trs->qTitleY);
    s->oamOrderBits = 0xC0;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0;
    SpriteAnim_Step(s);
}

void TimeRecord_InitBackgrounds(TimeRecordBoard *trs)
{
    BgLayerState *bg0, *bg1, *bg2;
    gDisplayControl |= DISPCNT_BG0_ON;

    gBgControlRegs[0] = BGCNT_SCREENBASE(6) | BGCNT_CHARBASE(0) | BGCNT_PRIORITY(3) | BGCNT_16COLOR | BGCNT_TXT256x256;
    gBgScrollShadow[0][0] = 0;
    gBgScrollShadow[0][1] = 0;

    bg0 = &trs->bgPattern;
    bg0->tileGfx.dstAddr = BG_CHAR_ADDR(0);
    bg0->tileGfx.animId = 0;
    bg0->vramMap = BG_SCREEN_ADDR(6);
    bg0->reserved18 = 0;
    bg0->reserved1A = 0;
    bg0->mapAssetId = TILEMAP_TIME_RECORD_BG0;
    bg0->srcTileX = 0;
    bg0->srcTileY = 0;
    bg0->destTileX = 0;
    bg0->destTileY = 0;
    bg0->viewTilesX = 32;
    bg0->viewTilesY = 32;
    bg0->paletteOffset = 0;
    bg0->flags = BGLAYER_FLAGS_SLOT(2);
    BgLayer_RenderTilemap(bg0);

    gBgControlRegs[1] = BGCNT_SCREENBASE(14) | BGCNT_CHARBASE(1) | BGCNT_PRIORITY(2) | BGCNT_16COLOR | BGCNT_TXT512x256;
    // gDisplayControl |= DISPCNT_BG1_ON; // NOTE: BG1 is NOT enabled here!!!
    gBgScrollShadow[1][0] = 0;
    gBgScrollShadow[1][1] = 128;

    bg1 = &trs->bgPanel;
    bg1->tileGfx.dstAddr = BG_CHAR_ADDR(1);
    bg1->tileGfx.animId = 0;
    bg1->vramMap = BG_SCREEN_ADDR(14);
    bg1->reserved18 = 0;
    bg1->reserved1A = 0;
    bg1->mapAssetId = TILEMAP_TIME_RECORD_BG1;
    bg1->srcTileX = 0;
    bg1->srcTileY = 0;
    bg1->destTileX = 0;
    bg1->destTileY = 0;
    bg1->viewTilesX = 32;
    bg1->viewTilesY = 32;
    bg1->paletteOffset = 0;
    bg1->flags = BGLAYER_FLAGS_SLOT(1);
    BgLayer_RenderTilemap(bg1);

    gBgControlRegs[2] = BGCNT_SCREENBASE(22) | BGCNT_CHARBASE(2) | BGCNT_PRIORITY(1) | BGCNT_16COLOR | BGCNT_TXT512x256;
    gDisplayControl |= DISPCNT_BG2_ON;
    gBgScrollShadow[2][0] = -250;
    gBgScrollShadow[2][1] = 0;

    bg2 = &trs->bgOverlay;
    bg2->tileGfx.dstAddr = BG_CHAR_ADDR(2);
    bg2->tileGfx.animId = 0;
    bg2->vramMap = BG_SCREEN_ADDR(22);
    bg2->reserved18 = 0;
    bg2->reserved1A = 0;
    bg2->mapAssetId = TILEMAP_TIME_RECORD_BG2;
    bg2->srcTileX = 0;
    bg2->srcTileY = 0;
    bg2->destTileX = 0;
    bg2->destTileY = 0;
    bg2->viewTilesX = 32;
    bg2->viewTilesY = 32;
    bg2->paletteOffset = 0;
    bg2->flags = BGLAYER_FLAGS_SLOT(0);
    BgLayer_RenderTilemap(bg2);
}

void TimeRecord_TaskFadeInTitle(void)
{
    TimeRecordBoard *trs = TASK_PAYLOAD(gRunningTask);
    u16 unusedValue;

    if (trs->fadePhase == 0) {
        gBlendRegs.ctrlBits = BLDCNT_EFFECT_DARKEN | BLDCNT_TGT1_ALL | BLDCNT_TGT2_ALL;
        gDisplayControl |= DISPCNT_WIN0_ON | DISPCNT_WIN1_ON;
        gWindowRegs[WINREG_WIN0H] = WIN_RANGE(0, WIN_GET_HIGHER(-1));
        gWindowRegs[WINREG_WIN1H] = WIN_RANGE(0, WIN_GET_HIGHER(-1));
        gWindowRegs[WINREG_WIN1V] = WIN_RANGE(0, WIN_GET_HIGHER(-1));
        gWindowRegs[WINREG_WININ] = 0x3130;
        gWindowRegs[WINREG_WINOUT] = 0;
        gBlendRegs.fadeAmount = 0x10;
        trs->qFadeValue = 0x1000;
        trs->fadePhase = 1;
    }

    gWindowRegs[2] = (((s32)trs->qWindowTop >> 8) * WIN_RANGE(1, 1)) + ((s32)trs->qWindowHeight >> 8);

    if (gBlendRegs.fadeAmount != 0) {
        gBlendRegs.fadeAmount = (u16)((u16)trs->qFadeValue >> 8);
        trs->qFadeValue -= Q(2);
        if (trs->qFadeValue > 0x0FFF) {
            trs->qFadeValue = 0;
        }
    } else {
        trs->fadePhase = gBlendRegs.fadeAmount;
        gWindowRegs[4] = 0x3110;
        gBlendRegs.alphaWeights = 0x1F;
        gBlendRegs.fadeAmount = 0x10;
        gRunningTask->entryFn = TimeRecord_TaskSlideTitleIn;
    }
}

void TimeRecord_TaskInitActList(void)
{
    TimeRecordBoard *trs = TASK_PAYLOAD(gRunningTask);
    s32 rowTop;
    u8 prevUnk4 = trs->titleYOffset;
    trs->titleYOffset = 0;
    trs->isBossList = 0;
    trs->qFadeValue = 0;
    trs->fadePhase = 0;
    trs->slideState = 4;
    trs->qTitleX = Q(280);
    trs->qTitleY = Q(140 - prevUnk4);
    trs->qWindowHeight = Q(24);
    rowTop = trs->qTitleY + Q(prevUnk4) - Q(12);
    trs->qWindowTop = rowTop;
    gWindowRegs[2] = (rowTop >> 8) + rowTop + 24;
    gRunningTask->entryFn = TimeRecord_TaskFadeInList;
}

void TimeRecord_TaskInitBossList(void)
{
    TimeRecordBoard *trs = TASK_PAYLOAD(gRunningTask);
#ifndef NON_MATCHING
    register u32 rowTop asm("r1");
#else
    u32 rowTop;
#endif

    trs->titleYOffset = 0x20;
    trs->isBossList = 1;
    trs->qFadeValue = 0;
    trs->fadePhase = 0;
    trs->slideState = 4;
    trs->qTitleX = Q(280);
    trs->qTitleY = Q(0x6C);
    trs->qBossTitleX = trs->qTitleX;
    rowTop = Q(0x6C);
    trs->qBossTitleY = rowTop;
    trs->qWindowHeight = 0x1800;
    rowTop += Q(20);
    trs->qWindowTop = rowTop;
    trs->selectedAct = 3;
    gWindowRegs[2] = (rowTop | (rowTop >> 8)) + WIN_RANGE(0, 24);
    gRunningTask->entryFn = TimeRecord_TaskFadeInList;
}

void TimeRecord_TaskFadeInList(void)
{
    TimeRecordBoard *trs = TASK_PAYLOAD(gRunningTask);
    u16 unusedWord;
    u16 unusedValue;

    if (trs->fadePhase == 0) {
        gBlendRegs.ctrlBits = 0x3FFF;
        gDisplayControl |= 0x6000;
        gWindowRegs[0] = 0xFF;
        gWindowRegs[1] = 0xFF;
        gWindowRegs[3] = 0xFF;
        if ((u32)(u8)(trs->entryMode - 1) < 2) {
            gWindowRegs[WINREG_WININ] = 0x3530;
        } else {
            gWindowRegs[WINREG_WININ] = 0x3510;
        }
        gWindowRegs[WINREG_WINOUT] = 0;
        gBlendRegs.fadeAmount = 0x10;
        trs->qFadeValue = 0x1000;
        trs->fadePhase = 1;
    }
    gWindowRegs[2] = (((s32)trs->qWindowTop >> 8) * WIN_RANGE(1, 1)) + ((s32)trs->qWindowHeight >> 8);
    TimeRecord_ScrollBackground(trs);
    TimeRecord_UpdateRowScroll(trs);
    TimeRecord_SlideRowsIn(trs);
    TimeRecord_SlideTitleAndLabel(trs);
    TimeRecord_RenderRankCharacters(trs);
    TimeRecord_RenderRankTimes(trs);
    if ((s16)trs->isBossList == 0) {
        TimeRecord_RenderTitle(trs);
    } else {
        TimeRecord_RenderBossTitle(trs);
    }

    if (gBlendRegs.fadeAmount != 0) {
        gBlendRegs.fadeAmount = (u16)((u16)trs->qFadeValue >> 8);
        trs->qFadeValue -= Q(1);
        return;
    }
    trs->qFadeValue = gBlendRegs.fadeAmount << 8;
    trs->qTitleX = -0x3200;
    gDisplayControl |= DISPCNT_BG1_ON;
    if ((s16)trs->isBossList != 0) {
        trs->qTitleY += 0x2000;
    }
    trs->qSubtitleX = trs->qTitleX + 0x2A00;
    trs->qSubtitleY = trs->qTitleY;
    gBlendRegs.ctrlBits = 0x82;
    gWindowRegs[4] = 0x3532;
    gBlendRegs.fadeAmount = 0x10;
    trs->fadePhase = 0;
    trs->qFadeValue = gBlendRegs.fadeAmount << 8;
    gRunningTask->entryFn = TimeRecord_TaskSlideInRows;
}

static inline void TimeRecord_BeginTitleRestore(TimeRecordBoard *trs)
{
    u8 i = 0;
    struct TaskNode *t = gRunningTask;

    for (; i < ARRAY_COUNT(trs->rowPos); i++) {
        const int x = 0xF000;
        const int y = 0x1000;
        trs->rowPos[i].x = (i << 14) + x;
        trs->rowPos[i].y = (i << 12) + y;
        trs->rowSlideStage[i] = 0;
    }

    trs->selectedAct = trs->selectedZone = 0;
    gBgScrollShadow[1][1] = 128;
    gRunningTask->entryFn = TimeRecord_TaskRestoreTitle;
}

void TimeRecord_TaskFadeOutList(void)
{
    TimeRecordBoard *trs = TASK_PAYLOAD(gRunningTask);
    PointS32 *unusedPos;

    if (trs->fadePhase != 0) {
        gBlendRegs.ctrlBits = 0x3FFF;
        gDisplayControl |= 0x6000;
        gWindowRegs[4] = 0x3510;
        gWindowRegs[5] = 0;
        trs->qFadeValue = 0;
        trs->fadePhase = 0;
    }
    if ((s16)trs->isBossList == 0) {
        TimeRecord_RenderTitle(trs);
    } else {
        TimeRecord_RenderBossTitle(trs);
    }
    TimeRecord_ScrollBackground(trs);
    TimeRecord_SlideTitleBack(trs);
    TimeRecord_UpdateWindow(trs);

    gWindowRegs[WINREG_WIN0V] = (I(trs->qWindowTop) * WIN_RANGE(1, 1)) + WIN_RANGE(0, I(trs->qWindowHeight));
    if (gBlendRegs.fadeAmount < 0x10) {
        gBlendRegs.fadeAmount = (u16)((u16)trs->qFadeValue >> 8);
        trs->qFadeValue += 0x100;
        return;
    }

    trs->qFadeValue = gBlendRegs.fadeAmount << 8;

    TimeRecord_BeginTitleRestore(trs);
}

void TimeRecord_TaskExit(void)
{
    TimeRecordBoard *trs = TASK_PAYLOAD(gRunningTask);

    if (trs->fadePhase != 0) {
        gBlendRegs.ctrlBits = 0x3FFF;
        gDisplayControl |= 0x6000;
        if (trs->entryMode == 0) {
            gWindowRegs[WINREG_WIN0H] = WIN_RANGE(0, WIN_GET_HIGHER(-1));
            gWindowRegs[WINREG_WIN0V] = WIN_RANGE(0, WIN_GET_HIGHER(-1));
            gWindowRegs[WINREG_WIN1H] = WIN_RANGE(0, WIN_GET_HIGHER(-1));
            gWindowRegs[WINREG_WIN1V] = WIN_RANGE(0, WIN_GET_HIGHER(-1));
            gWindowRegs[WINREG_WININ] = 0x3130;
            gWindowRegs[WINREG_WINOUT] = 0;
        } else {
            gWindowRegs[WINREG_WININ] = 0x3532;
            gWindowRegs[WINREG_WINOUT] = 0;
        }
        trs->qFadeValue = 0;
        trs->fadePhase = 0;
        gBlendRegs.fadeAmount = 0;
    }

    if (trs->entryMode == 1 || trs->entryMode == 5 || trs->entryMode == 7 || trs->entryMode == 3) {
        TimeRecord_RenderTitle(trs);
        TimeRecord_RenderActNumber(trs);
        TimeRecord_RenderSubtitle(trs);
        TimeRecord_RenderTitle(trs);
        TimeRecord_RenderZoneArrows(trs);
        TimeRecord_RenderRankCharacters(trs);
        TimeRecord_RenderZoneNumber(trs);
        TimeRecord_RenderRankTimes(trs);
    } else if (trs->entryMode == 2 || trs->entryMode == 6 || trs->entryMode == 8 || trs->entryMode == 4) {
        TimeRecord_RenderBossTitle(trs);
        TimeRecord_RenderTitle(trs);
        TimeRecord_RenderZoneArrows(trs);
        TimeRecord_RenderRankCharacters(trs);
        TimeRecord_RenderZoneNumber(trs);
        TimeRecord_RenderRankTimes(trs);
    } else {
        if (trs->isBossList == 0) {
            TimeRecord_RenderTitle(trs);
        } else {
            TimeRecord_RenderBossTitle(trs);
        }
    }
    if (gBlendRegs.fadeAmount < 0x10) {
        gBlendRegs.fadeAmount = I(trs->qFadeValue);
        trs->qFadeValue += 0x100;
        return;
    }

    {
        u32 mode = trs->entryMode;
        if (mode == 1 || mode == 3) {
            ACTIVE_PLAY_MODE = PLAY_MODE_TIME_TRIAL;
            StageEntry_WarpToLevel(LEVEL_ID_OF(trs->selectedZone, trs->selectedAct) + 3, 0);
            gStageData.difficulty = 0;
            return;
        } else if (mode == 2 || mode == 4) {
            ACTIVE_PLAY_MODE = PLAY_MODE_BOSS_TIME_TRIAL;
            StageEntry_WarpToLevel(LEVEL_ID_OF(trs->selectedZone, 7), 0);
            gStageData.difficulty = 0;
            return;
        } else if (mode == 5) {
            ACTIVE_PLAY_MODE = PLAY_MODE_TIME_TRIAL;
            gStageData.playerIndex = PLAYER_SLOT_A;
            CharSelect_Create(CHARSEL_ENTRY_STORY_SOLO);
        } else if (mode == 6) {
            ACTIVE_PLAY_MODE = PLAY_MODE_BOSS_TIME_TRIAL;
            gStageData.playerIndex = PLAYER_SLOT_A;
            CharSelect_Create(CHARSEL_ENTRY_STORY_SOLO);
        } else if (mode == 7) {
            gStageData.playerIndex = PLAYER_SLOT_A;
            CharSelect_Create(CHARSEL_ENTRY_TA_RESULTS);
        } else if (mode == 8) {
            gStageData.playerIndex = PLAYER_SLOT_A;
            CharSelect_Create(CHARSEL_ENTRY_TA_RESULTS);
        } else {
            Game_StartOptions(9);
        }
    }

    Tasks_Kill(gRunningTask);
    return;
}

void TimeRecord_TaskSlideTitleIn(void)
{
    TimeRecordBoard *trs = TASK_PAYLOAD(gRunningTask);
    u8 doneCount;
    u8 unusedValue;

    doneCount = 0;
    if ((s16)trs->isBossList == 0) {
        TimeRecord_RenderTitle(trs);
    } else {
        TimeRecord_RenderBossTitle(trs);
    }

    if (TimeRecord_SlideTitleRight(trs) == 1) {
        doneCount += 1;
        trs->slideState = 1;
    }
    if (TimeRecord_ShrinkWindow(trs) == 1) {
        doneCount = (u32)(u8)(doneCount + 1);
        trs->slideState = 2;
    }
    if (doneCount == 2) {
        trs->slideState = 3;
        gRunningTask->entryFn = TimeRecord_TaskModeSelect;
    }
}

void TimeRecord_TaskCollapseTitle(void)
{
    TimeRecordBoard *trs = TASK_PAYLOAD(gRunningTask);
    u8 doneCount = 0;

    if (trs->isBossList == 0) {
        TimeRecord_RenderTitle(trs);
    } else {
        TimeRecord_RenderBossTitle(trs);
    }
    if (TimeRecord_SlideTitleLeft(trs) == 1) {
        doneCount += 0x01;
    }
    if (TimeRecord_ExpandWindow(trs) == 1) {
        doneCount += 1;
    }
    gWindowRegs[WINREG_WIN0V] = (I(trs->qWindowTop) * WIN_RANGE(1, 1)) + WIN_RANGE(0, I(trs->qWindowHeight));

    if (doneCount == 2) {
        trs->slideState = 3;
        gRunningTask->entryFn = TimeRecord_TaskExit;
    }
}

void TimeRecord_TaskModeSelect(void)
{
    TimeRecordBoard *trs = TASK_PAYLOAD(gRunningTask);
    u8 confirmPressed;

    TimeRecord_RenderTitle(trs);
    TimeRecord_RenderBossTitle(trs);
    TimeRecord_RenderIndicator(trs);
    TimeRecord_SettleTitleY(trs);
    TimeRecord_BobIndicator(trs);
    if (2 & gKeysDown) {
        m4aSongNumStart(SFX_ABORT);
        trs->slideState = 1;
        trs->fadePhase = 1;
        gRunningTask->entryFn = TimeRecord_TaskCollapseTitle;
        return;
    }
    confirmPressed = 1 & gKeysDown;
    if (confirmPressed != 0) {
        m4aSongNumStart(SFX_SELECT);
        trs->slideState = 4;
        gRunningTask->entryFn = TimeRecord_TaskMoveTitle;
        return;
    }
    if (0xC0 & gKeysDown) {
        if ((0x40 & gKeysDown) && ((s16)trs->isBossList != 0)) {
            trs->titleYOffset = confirmPressed;
            trs->isBossList = (u16)confirmPressed;
            trs->qIndicatorY = 0x2000;
            m4aSongNumStart(SFX_DPAD_SELECT);
        }
        if ((0x80 & gKeysDown) && ((s16)trs->isBossList == 0)) {
            trs->titleYOffset = 0x20;
            trs->isBossList = 1;
            trs->qIndicatorY = -0x800;
            m4aSongNumStart(SFX_DPAD_SELECT);
        }
        trs->qIndicatorX = 0x7800;
    }
}

void TimeRecord_TaskSlideInRows(void)
{
    TimeRecordBoard *trs = TASK_PAYLOAD(gRunningTask);
    s32 unusedA;
    u16 unusedB;
    u8 doneFlags;

    doneFlags = 0;
    TimeRecord_RenderRankCharacters(trs);
    TimeRecord_ScrollBackground(trs);
    if (TimeRecord_SlideRowsIn(trs) == 1) {
        doneFlags = 2;
    }
    if (TimeRecord_UpdateRowScroll(trs) == 1) {
        doneFlags |= 1;
    }
    if (TimeRecord_SlideTitleAndLabel(trs) == 1) {
        doneFlags |= 4;
    }
    TimeRecord_RenderZoneNumber(trs);
    if ((s16)trs->isBossList == 0) {
        TimeRecord_RenderTitle(trs);
        TimeRecord_RenderSubtitle(trs);
        TimeRecord_RenderActNumber(trs);
    } else {
        TimeRecord_RenderTitle(trs);
        TimeRecord_RenderBossTitle(trs);
    }
    TimeRecord_RenderRankTimes(trs);
    if ((gBlendRegs.ctrlBits == 0x82) && (trs->fadePhase != 0)) {
        TimeRecord_FadeOnZoneChange(trs);
    } else if (2 & doneFlags) {
        u16 blendY;
        if (gBlendRegs.fadeAmount != 0) {
            trs->qFadeValue -= Q(1);
            gBlendRegs.fadeAmount = I(trs->qFadeValue);
        }
        blendY = gBlendRegs.fadeAmount - 1;
        if (blendY > 0xEU) {
            gBlendRegs.fadeAmount = 0;
            trs->qFadeValue = 0;
            doneFlags = 0xF;
        }
    }

    if (doneFlags == 0xF) {
        gDisplayControl |= DISPCNT_BG1_ON;
        gDisplayControl |= DISPCNT_BG2_ON;
        gBlendRegs.ctrlBits = 0x82;
        gWindowRegs[4] = 0x3532;
        gBgScrollShadow[2][0] = I(trs->rowPos[0].x) + 0xF;
        trs->qArrowLeftX = 0x8400;
        trs->qArrowLeftY = trs->qTitleY;
        trs->qArrowRightX = 0x7C00;
        trs->qArrowRightY = trs->qArrowLeftY;
        gRunningTask->entryFn = TimeRecord_TaskBrowse;
    }
}

static inline void TimeRecord_RestartRowSlide(TimeRecordBoard *trs)
{
    u8 i;

    for (i = 0; i < ARRAY_COUNT(trs->rowPos); i++) {
        const int x = 0xF000;
        const int y = 0x1000;
        trs->rowPos[i].x = (i << 14) + x;
        trs->rowPos[i].y = (i << 12) + y;
        trs->rowSlideStage[i] = 0;
    }

    gRunningTask->entryFn = TimeRecord_TaskSlideInRows;
}

void TimeRecord_HandleBrowseInput(TimeRecordBoard *trs, s32 unused)
{
    s16 unusedShort;
    s32 changed;
    u8 unusedA;
    u8 unusedB;
    u8 unusedC;
    u8 unusedD;
    u8 unusedE;
    u8 unusedF;
    u8 unusedG;
    s8 prevZone;
    u8 prevAct;
    u8 unusedH;
    u8 unusedI;
    u8 unusedJ;

    changed = 0;
    prevAct = trs->selectedAct;
    prevZone = trs->selectedZone;
    if (2 & gKeysDown) {
        m4aSongNumStart(SFX_ABORT);
        trs->fadePhase = 1;
        if (trs->entryMode == 1) {
            trs->entryMode = 5;
            gRunningTask->entryFn = TimeRecord_TaskExit;
            return;
        } else if (trs->entryMode == 2) {
            trs->entryMode = 6;
            gRunningTask->entryFn = TimeRecord_TaskExit;
            return;
        } else if (trs->entryMode == 3) {
            trs->entryMode = 7;
            gRunningTask->entryFn = TimeRecord_TaskExit;
            return;
        } else if (trs->entryMode == 4) {
            trs->entryMode = 8;
            gRunningTask->entryFn = TimeRecord_TaskExit;
            return;
        } else {
            if ((s16)trs->isBossList != 0) {
                trs->qTitleX = trs->qBossTitleX;
                trs->qTitleY = trs->qBossTitleY + 0xFFFFE000;
            }
            trs->slideState = 3;
            gRunningTask->entryFn = TimeRecord_TaskFadeOutList;
            return;
        }
    } else {
        if ((trs->entryMode != 0) && (1 & gKeysDown)) {
            m4aSongNumStart(SFX_SELECT);
            trs->fadePhase = 1;
            gRunningTask->entryFn = TimeRecord_TaskExit;
            return;
        }
        if (0xC0 & gKeysAutoRepeat) {
            if (0x40 & gKeysAutoRepeat) {
                if (++trs->selectedZone >= (s32)trs->zoneCount) {
                    trs->selectedZone = 0;
                }
            }
            if (0x80 & gKeysAutoRepeat) {
                if (--trs->selectedZone < 0) {
                    trs->selectedZone = trs->zoneCount - 1;
                }
            }
            if (trs->selectedZone != prevZone) {
                changed = 1;
            }
            if (changed != 0) {
                m4aSongNumStart(SFX_DPAD_SELECT);
                trs->fadePhase = 2;

                TimeRecord_RestartRowSlide(trs);

                return;
            }
        }

        if (!(DPAD_SIDEWAYS & gKeysAutoRepeat)) {
            return;
        }
        m4aSongNumStart(SFX_DPAD_SELECT);
        if (0x10 & gKeysAutoRepeat) {
            if (trs->isBossList == 0) {
                if (++trs->selectedAct > 2) {
                    trs->selectedAct = 0;

                    if (++trs->selectedZone >= (s32)trs->zoneCount) {
                        trs->selectedZone = 0;
                    }
                }
            } else {
                trs->selectedAct = 3;
                trs->selectedZone += 1;
                if ((s32)trs->selectedZone > (s32)(trs->zoneCount - 1)) {
                    trs->selectedZone = 0;
                }
            }
        }
        if (0x20 & gKeysAutoRepeat) {
            if ((s16)trs->isBossList == 0) {
                if (--trs->selectedAct < 0) {
                    trs->selectedAct = 2;
                    if (--trs->selectedZone < 0) {
                        trs->selectedZone = trs->zoneCount - 1;
                    }
                }
            } else {
                trs->selectedAct = 3;
                if (--trs->selectedZone < 0) {
                    trs->selectedZone = trs->zoneCount - 1;
                }
            }
        }
        if ((trs->selectedZone != (s8)prevZone) || (trs->selectedAct != (s8)prevAct)) {
            changed = 1;
        }
        if (changed != 0) {
            if (trs->selectedZone != prevZone) {
                trs->fadePhase = 2;
            }

            TimeRecord_RestartRowSlide(trs);
        }
    }
}

void TimeRecord_HandleSlideKeys(TimeRecordBoard *trs)
{
    u8 i;

    if (SELECT_BUTTON & gKeysDown) {
        trs->slideState = 1;
        trs->isBossList = 0;
        trs->selectedAct = 0;
        trs->reserved22 = 0;
        trs->titleYOffset = 0;

        i = 0;
        if (i <= trs->extraTitleCount) {
            while (i <= trs->extraTitleCount) {
                i++;
            }

            trs->qTitleY = +Q(80);
            trs->qTitleX = -Q(50);
        }

        trs->qWindowTop = 0;
        trs->qWindowHeight = 0xA000;
        gWindowRegs[WINREG_WIN0H] = WIN_RANGE(0, WIN_GET_HIGHER(-1));
        gWindowRegs[WINREG_WIN0V] = WIN_RANGE(0, DISPLAY_HEIGHT);
        gRunningTask->entryFn = TimeRecord_TaskSlideTitleIn;
        return;
    }
    if (L_BUTTON & gKeysDown) {
        trs->slideSpeed += 1;
    }
    if (R_BUTTON & gKeysDown) {
        trs->slideSpeed -= 1;
        if (trs->slideSpeed == 1) {
            trs->slideSpeed = 2;
        }
    }
}

s32 TimeRecord_MoveTitleToList(TimeRecordBoard *trs)
{
    s32 unusedValue;
    s32 newY;
    s32 newX;
    s32 targetY;
    s32 arrived;
    u8 yOffset = trs->titleYOffset;

    arrived = 0;
    targetY = Q(0x8C - yOffset);
    if (trs->qTitleY < targetY) {
        newY = trs->qTitleY + ((trs->slideSpeed - 1) << 8);
        trs->qTitleY = newY;
        trs->qTitleX = 0x7800;
        if (((s16)trs->isBossList != 0) && (newY >= targetY)) {
            trs->qTitleY = targetY;
        }
    } else {
        newX = trs->qTitleX + ((trs->slideSpeed + 2) << 8);
        trs->qTitleX = newX;
        trs->qTitleY = targetY;
        if (newX > 0x117FF) {
            trs->qTitleX = 0x11800;
            arrived = 1;
        }
    }
    trs->qBossTitleX = trs->qTitleX;
    trs->qBossTitleY = trs->qTitleY + 0x2000;

    if (arrived != 0) {
        return 1;
    }
    return 0;
}

s32 TimeRecord_SlideRowsIn(TimeRecordBoard *trs)
{
    u8 stage;
    u8 row;
    u8 someCount;

    someCount = 0;
    {
        for (row = 0; row < 5; row++) {
            stage = (u8)trs->rowSlideStage[row];
            trs->rowPos[row].y = kTimeRecordRowYPositions[row] << 8;
            if (stage == 6) {
                if (trs->rowPos[row].x >= 0) {
                    trs->rowPos[row].x = 0;
                    someCount += 1;
                } else {
                    trs->rowPos[row].x = 0;
                }
            } else {
                if (stage < 6) {
                    if (I(trs->rowPos[row].x) <= kTimeRecordRowSlideThresholds[stage]) {
                        stage += 1;
                    }
                } else {
                    if (I(trs->rowPos[row].x) >= kTimeRecordRowSlideThresholds[stage]) {
                        stage += 1;
                    }
                }
                trs->rowPos[row].x -= kTimeRecordRowSlideSpeeds[stage] << 8;
            }
            trs->rowSlideStage[row] = (s8)stage;
        }
    }

    if (someCount >= 5) {
        return 1;
    } else {
        return 0;
    }
}

s32 TimeRecord_FadeOnZoneChange(TimeRecordBoard *trs)
{
    u16 unusedA;
    u16 unusedB;
    u8 unk1F = trs->selectedZone;

    gBgScrollShadow[1][0] = 0;
    if (trs->fadePhase == 2) {
        u16 blendY;
        if (gBlendRegs.fadeAmount < 0x10) {
            trs->qFadeValue += 0x100;
            gBlendRegs.fadeAmount = I(trs->qFadeValue);
        }
        blendY = gBlendRegs.fadeAmount - 1;
        if (blendY > 0xEU) {
            gBlendRegs.fadeAmount = 0x10;
            trs->fadePhase = 1;
            trs->qFadeValue = Q(gBlendRegs.fadeAmount);
            gBgScrollShadow[1][1] = 0x80 + (unk1F * 0x10) + ((unk1F * 8));
        }
    }
    if (trs->fadePhase == 1) {
        if (gBlendRegs.fadeAmount != 0) {
            trs->qFadeValue -= Q(1);
            gBlendRegs.fadeAmount = (trs->qFadeValue >> 8);
        }
        if ((u32)(u16)(gBlendRegs.fadeAmount - 1) > 0xFU) {
            gBlendRegs.fadeAmount = 0;
            trs->fadePhase = 0;
        }
    }
    return 0;
}

void TimeRecord_RenderZoneArrows(TimeRecordBoard *trs)
{
    SpriteInstance *s = &trs->arrowSprite;

    s->x = I(trs->qArrowLeftX) - 0x20;
    s->y = I(trs->qArrowLeftY);
    s->frameFlags &= ~0x400;

    if (trs->selectedAct == 3 && trs->selectedZone == 6) {
        SpriteAnim_Step(s);
    }

    SpriteDraw_Emit(s);
    s->x = I(trs->qArrowRightX) + 0x69;
    s->y = I(trs->qArrowRightY);
    s->frameFlags |= 0x400;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void TimeRecord_RenderRankTimes(TimeRecordBoard *trs)
{
    u8 digitOrder[5];
    u8 digits[5];
    SpriteInstance *s;
    u8 unk1E, unk1F;
    u8 digitIdx;
    u8 gapCount;
    s32 showPlaceholder = 0;
    u8 rank;
    memcpy(digitOrder, &kTimeRecordPlaceholderDigits, sizeof(digitOrder));
    unk1E = trs->selectedAct;
    unk1F = trs->selectedZone;

    for (rank = 0; rank < 5; rank++) {
        gapCount = 0;
        if (((u32)trs->recordTables[unk1F][unk1E].charIds[rank][0] > 4U) || (showPlaceholder != 0)) {
            showPlaceholder = 1;
            for (digitIdx = 0; digitIdx < 5; digitIdx++) {
                if ((digitIdx == 1) || (digitIdx == 3)) {
                    gapCount += 1;
                }
                s = &trs->digitSprites[1 + digitOrder[digitIdx]];
                s->x = ((s32)trs->rowPos[rank].x >> 8) + 0xAA + (digitIdx * 8) + digitIdx + (gapCount * 8);
                s->y = (s16)(trs->rowPos[rank].y >> 8);
                SpriteDraw_Emit(s);
            }
        } else {
            for (digitIdx = 0; digitIdx < 5; digitIdx++) {
                digits[digitIdx] = trs->recordTables[unk1F][unk1E].bestTimes[rank][digitIdx];
                s = &trs->digitSprites[1 + digits[digitIdx]];
                if ((digitIdx == 1) || (digitIdx == 3)) {
                    gapCount += 1;
                }
                s->x = I(trs->rowPos[rank].x) + 170 + (digitIdx * 8) + digitIdx + (gapCount * 8);
                s->y = I(trs->rowPos[rank].y);
                SpriteDraw_Emit(s);
            }
        }

        s = &trs->timeSeparatorSprites[0];
        s->x = I(trs->rowPos[rank].x) + 0xB3;
        s->y = I(trs->rowPos[rank].y);
        SpriteDraw_Emit(s);
        s = &trs->timeSeparatorSprites[1];
        s->x = I(trs->rowPos[rank].x) + 0xCE;
        s->y = I(trs->rowPos[rank].y);
        SpriteDraw_Emit(s);
    }
}

void TimeRecord_RenderRankCharacters(TimeRecordBoard *trs)
{
    u8 unk1E;
    u8 unk1F;
    u8 i;
    u32 langOffset;

    langOffset = (trs->language == 0) ? 0 : 1;
    unk1E = (u8)trs->selectedAct;
    unk1F = (u8)trs->selectedZone;

    for (i = 0; i < 5; i++) {
        if (trs->recordTables[unk1F][unk1E].charIds[i][0] < PLAYABLE_COUNT) {
            SpriteInstance *s = &trs->characterSprites[trs->recordTables[unk1F][unk1E].charIds[i][0]];
            u16 x = I(trs->rowPos[i].x) + 0x20;
            s->x = x;
            s->y = I(trs->rowPos[i].y);
            s->frameFlags &= ~0x80;
            SpriteDraw_Emit(s);

            s = &trs->nameSeparatorSprite;
            s->animId = kTimeRecordDigitTile.animId;
            s->variant = kTimeRecordDigitTile.variant;
            x += kTimeRecordCharacterWidths[(langOffset * 5) + trs->recordTables[unk1F][unk1E].charIds[i][0]];
            s->x = x;
            s->y = I(trs->rowPos[i].y);
            s->frameFlags &= ~0x80;
            SpriteDraw_Emit(s);

            s = &trs->characterSprites[trs->recordTables[unk1F][unk1E].charIds[i][1]];
            s->x = x + 0x10;
            s->y = I(trs->rowPos[i].y);
            s->frameFlags &= ~0x80;
            SpriteDraw_Emit(s);
        } else {
            break;
        }
    }
}

void TimeRecord_Create(u8 entryMode)
{
    TimeRecordBoard *trs;

    gDisplayControl = DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP;

    trs = TASK_PAYLOAD(Tasks_Spawn(TimeRecord_TaskBoot, sizeof(TimeRecordBoard), 0x101, 0U, TimeRecord_OnDestroy));
    trs->entryMode = entryMode;

    TimeRecord_InitState(trs);
    TimeRecord_LoadRecords(trs);

    if (trs->entryMode != 0) {
        m4aMPlayAllStop();
        m4aSongNumStart(71);
    }
}

void TimeRecord_TaskMoveTitle(void)
{
    TimeRecordBoard *trs = TASK_PAYLOAD(gRunningTask);

    if ((s16)trs->isBossList == 0) {
        TimeRecord_RenderTitle(trs);
    } else {
        TimeRecord_RenderBossTitle(trs);
    }
    TimeRecord_UpdateWindow(trs);
    if (TimeRecord_MoveTitleToList(trs) == 1) {
        trs->fadePhase = 0;
        TimeRecord_UpdateWindow(trs);
        if ((s16)trs->isBossList != 0) {
            trs->selectedAct = 3;
        }
        gRunningTask->entryFn = TimeRecord_TaskFadeInList;
    }
}

void TimeRecord_TaskRestoreTitle(void)
{
    TimeRecordBoard *trs = TASK_PAYLOAD(gRunningTask);

    if ((s16)trs->isBossList == 0) {
        TimeRecord_RenderTitle(trs);
    } else {
        TimeRecord_RenderBossTitle(trs);
    }
    TimeRecord_UpdateWindow(trs);
    if (TimeRecord_SlideTitleBack(trs) == 1) {
        TimeRecord_UpdateWindow(trs);
        gRunningTask->entryFn = TimeRecord_TaskModeSelect;
    }
}

void TimeRecord_TaskBrowse(void)
{
#ifndef APPLY_ORIGINAL_BUGFIXES
    s32 undeclared;
#else
    s32 undeclared = 0;
#endif
    TimeRecordBoard *trs = TASK_PAYLOAD(gRunningTask);

    if (((s32)trs->qTitleX > 0x7BFF) && (trs->fadePhase != 0)) {
        TimeRecord_FadeOnZoneChange(trs);
    }
    if ((s16)trs->isBossList == 0) {
        TimeRecord_RenderTitle(trs);
        TimeRecord_RenderActNumber(trs);
        TimeRecord_RenderSubtitle(trs);
    } else {
        TimeRecord_RenderBossTitle(trs);
    }
    TimeRecord_RenderTitle(trs);
    TimeRecord_RenderZoneArrows(trs);
    TimeRecord_AnimateZoneArrows(trs);
    TimeRecord_AnimateZoneArrows(trs);
    TimeRecord_ScrollBackground(trs);
    TimeRecord_RenderRankCharacters(trs);
    TimeRecord_RenderZoneNumber(trs);
    TimeRecord_RenderRankTimes(trs);
    TimeRecord_HandleBrowseInput(trs, undeclared);
}

bool32 TimeRecord_SlideTitleRight(TimeRecordBoard *trs)
{
    s32 newX;
    s32 curX;

    if (trs->slideState != 0) {
        curX = trs->qTitleX;
        if (curX <= 0x77FF) {
            newX = curX + ((trs->slideSpeed + 1) << 8);
            trs->qTitleX = newX;
            trs->qTitleY = 0x5000;
            if (newX > 0x77FF) {
                trs->qTitleX = 0x7800;
            }
        }
    } else {
        return 0;
    }

    if (trs->qTitleX == Q(120)) {
        return 1;
    } else {
        return 0;
    }
}

s32 TimeRecord_SlideTitleLeft(TimeRecordBoard *trs)
{
    s32 unusedA;
    s32 unusedB;
    u8 yOffset = trs->titleYOffset;

    if (trs->slideState != 0) {
        if (trs->qTitleX >= -Q(50)) {
            trs->qTitleX -= ((trs->slideSpeed + 1) << 8);
            trs->qTitleY = (80 - yOffset) << 8;
            if (trs->qTitleX <= -Q(50)) {
                trs->qTitleX = -Q(50);
            }
        }

        trs->qBossTitleX = trs->qTitleX;
    } else {
        return 0;
    }

    if (trs->qBossTitleX == -Q(50)) {
        return 1;
    } else {
        return 0;
    }
}

void TimeRecord_SettleTitleY(TimeRecordBoard *trs)
{
    s32 steppedY;
    s32 steppedYAct;
    s32 targetY;
    s32 currentYAct;
    s32 currentY;
    u8 yOffset = trs->titleYOffset;

    if (trs->qTitleX == 0x7800) {
        if ((s16)trs->isBossList != 0) {
            targetY = (0x50 - yOffset) << 8;
            currentY = trs->qTitleY;
            if (currentY > targetY) {
                steppedY = currentY - ((trs->slideSpeed - 1) << 8);
                trs->qTitleY = steppedY;
                if (steppedY <= targetY) {
                    trs->qTitleY = targetY;
                }
            }
        } else {
            currentYAct = trs->qTitleY;
            if (currentYAct <= 0x5000) {
                steppedYAct = currentYAct + ((trs->slideSpeed - 1) << 8);
                trs->qTitleY = steppedYAct;
                if (steppedYAct > 0x4FFF) {
                    trs->qTitleY = 0x5000;
                }
            }
        }
    }
    trs->qBossTitleX = trs->qTitleX;
    trs->qBossTitleY = trs->qTitleY + 0x2000;
}

s32 TimeRecord_SlideTitleBack(TimeRecordBoard *trs)
{
    s32 curX;
    s32 targetY;
    s32 steppedX;
    s32 steppedY;
    s32 arrived;
    u8 yOffset;

    yOffset = trs->titleYOffset;
    arrived = 0;
    curX = trs->qTitleX;
    if (curX > 0x7800) {
        steppedX = curX - ((trs->slideSpeed + 7) << 8);
        trs->qTitleX = steppedX;
        trs->qTitleY = (0x8C - yOffset) << 8;
        if (steppedX <= 0x7800) {
            trs->qTitleX = 0x7800;
        }
    } else {
        steppedY = trs->qTitleY - ((trs->slideSpeed - 1) << 8);
        trs->qTitleY = steppedY;
        trs->qTitleX = 0x7800;
        targetY = (0x50 - yOffset) << 8;
        if (steppedY <= targetY) {
            trs->qTitleY = targetY;
            arrived = 1;
        }
    }
    trs->qBossTitleX = trs->qTitleX;
    trs->qBossTitleY = trs->qTitleY + 0x2000;
    if (arrived != 0) {
        return 1;
    }
    return 0;
}

void TimeRecord_ScrollBackground(TimeRecordBoard *trs)
{
    s32 scrollY;
    s32 scrollX;

    scrollX = trs->qBgScrollX + 0x180;
    trs->qBgScrollX = scrollX;
    scrollY = trs->qBgScrollY + 0xFFFFFE80;
    trs->qBgScrollY = scrollY;
    gBgScrollShadow[0][0] = (s16)(scrollX >> 8);
    gBgScrollShadow[0][1] = (s16)(scrollY >> 8);
}

void TimeRecord_AnimateZoneArrows(TimeRecordBoard *trs)
{
    s32 newLeftX;
    s32 newRightX;

    newLeftX = trs->qArrowLeftX - 0x20;
    trs->qArrowLeftX = newLeftX;
    if (newLeftX <= 0x7FFF) {
        trs->qArrowLeftX = 0x8400;
    }
    newRightX = trs->qArrowRightX + 0x20;
    trs->qArrowRightX = newRightX;
    if (newRightX > 0x8000) {
        trs->qArrowRightX = 0x7C00;
    }
}

void TimeRecord_BobIndicator(TimeRecordBoard *trs)
{
    if (trs->isBossList == 0) {
        trs->qIndicatorY += 0x80;
        if (trs->qIndicatorY > 0x2500) {
            trs->qIndicatorY = 0x2000;
        }
    } else {
        trs->qIndicatorY -= 0x80;
        ;
        if (trs->qIndicatorY < -0xD00) {
            trs->qIndicatorY = -0x800;
        }
    }
}

s32 TimeRecord_UpdateRowScroll(TimeRecordBoard *trs)
{
    s32 lineScroll;
    u16 lineInRow;
    u16 rankIndex;
    u16 line;
    winreg_t *scrollPtr;

    line = 0;
    lineInRow = 0;
    rankIndex = 0;
    gCoreFlags |= 4;
    gHBlankDmaDest = (void *)&REG_BG2HOFS;
    gHBlankDmaBytes = 2;
    scrollPtr = gHBlankScrollFront;
    do {
        lineScroll = I(trs->rowPos[rankIndex].x) - 15;
        if (lineScroll > 0xF0) {
            lineScroll = 0xF0; // Probably DISPLAY_WIDTH!
        }
        *scrollPtr = -lineScroll;
        scrollPtr += 1;
        if (line > 3U) {
            lineInRow += 1;
            if (lineInRow == 0x18) {
                rankIndex += 1;
                lineInRow = 0;
            }
        }
        line += 1;
    } while (line < DISPLAY_HEIGHT);
    return 0;
}

s32 TimeRecord_SlideTitleAndLabel(TimeRecordBoard *trs)
{
    s32 curX;
    s32 titleX;
    s32 newX;
    s32 targetX;
    s32 targetPixels;
    s32 arrived;

    arrived = 0;
    if (trs->isBossList == 0) {
        targetPixels = 0x7C;
    } else {
        targetPixels = 0x8C;
    }

    targetX = Q(targetPixels);
    curX = trs->qTitleX;
    if (curX <= targetX) {
        newX = curX + ((trs->slideSpeed + 8) << 8);
        trs->qTitleX = newX;
        trs->qSubtitleX += (trs->slideSpeed + 8) << 8;
        if (newX > targetX) {
            trs->qTitleX = targetX;
            trs->qSubtitleX = targetX + 0x2A00;
            arrived = 1;
        }
    }
    titleX = trs->qTitleX;
    trs->qBossTitleX = titleX + 0x3C00;
    if (trs->language != 0) {
        trs->qBossTitleX = titleX + 0x4200;
    }
    trs->qBossTitleY = trs->qTitleY;
    if (arrived != 0) {
        return 1;
    }
    return 0;
}

s32 TimeRecord_ShrinkWindow(TimeRecordBoard *trs)
{
    u8 yOffset = trs->titleYOffset;
    s32 unusedA;
    s32 unusedB;

    if (trs->qWindowHeight > 0x1800) {
        trs->qWindowHeight = trs->qWindowHeight - (trs->slideSpeed << 8);
        if (trs->qWindowHeight <= 0x1800) {
            trs->qWindowHeight = 0x1800;
        }

        trs->qWindowTop = (trs->qTitleY + Q(yOffset)) - (trs->qWindowHeight >> 1);
        gWindowRegs[2] = ((trs->qWindowTop >> 8) * WIN_RANGE(1, 1)) + (trs->qWindowHeight >> 8);
        return 0;
    }
    return 1;
}

s32 TimeRecord_ExpandWindow(TimeRecordBoard *trs)
{
    s32 unusedA;
    s32 unusedB;
    u8 yOffset = trs->titleYOffset;

    if (trs->qWindowHeight < 0xA000) {
        trs->qWindowHeight += Q(trs->slideSpeed);
        if (trs->qWindowHeight >= 0xA000) {
            trs->qWindowHeight = 0xA000;
        }

        trs->qWindowTop = (trs->qTitleY + (yOffset << 8)) - (trs->qWindowHeight >> 1);
        gWindowRegs[2] = ((trs->qWindowTop >> 8) * WIN_RANGE(1, 1)) + (trs->qWindowHeight >> 8);
        return 0;
    }
    return 1;
}

void TimeRecord_UpdateWindow(TimeRecordBoard *trs)
{
    trs->qWindowTop = trs->qTitleY + (trs->titleYOffset << 8) + 0xFFFFF400;
    gWindowRegs[2] = ((trs->qWindowTop >> 8) * WIN_RANGE(1, 1)) + ((s32)trs->qWindowHeight >> 8);
}

void TimeRecord_RenderTitle(TimeRecordBoard *trs)
{
    SpriteInstance *s = &trs->titleSprites[0];
    s->x = I(trs->qTitleX);
    s->y = I(trs->qTitleY);
    SpriteDraw_Emit(s);
}

void TimeRecord_RenderBossTitle(TimeRecordBoard *trs)
{
    SpriteInstance *s = &trs->titleSprites[1];
    s->x = I(trs->qBossTitleX);
    s->y = I(trs->qBossTitleY);
    SpriteDraw_Emit(&trs->titleSprites[1]);
}

void TimeRecord_RenderSubtitle(TimeRecordBoard *trs)
{
    SpriteInstance *s = &trs->titleSprites[2];
    s->x = I(trs->qSubtitleX);
    s->y = I(trs->qSubtitleY);
    SpriteDraw_Emit(&trs->titleSprites[2]);
}

void TimeRecord_RenderIndicator(TimeRecordBoard *trs)
{
    SpriteInstance *s = &trs->indicatorSprite;
    s->x = (s16)((s32)trs->qIndicatorX >> 8);
    s->y = I(trs->qIndicatorY);
    s->y += I(trs->qWindowTop);

    if (trs->isBossList == 0) {
        s->frameFlags |= 0x800;
    } else {
        s->frameFlags &= ~0x800;
    }

    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void TimeRecord_RenderZoneNumber(TimeRecordBoard *trs)
{
    SpriteInstance *s = &trs->zoneNumberSprite;
    s->x = I(trs->qTitleX) + 25;
    s->y = I(trs->qTitleY);
    s->variant = kTimeRecordDigitTileLoad.variant + trs->selectedZone;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void TimeRecord_RenderActNumber(TimeRecordBoard *trs)
{
    u8 unk1E = trs->selectedAct;
    SpriteInstance *s = trs->digitSprites;
    s->x = I(trs->qSubtitleX) + 0x2D;
    s->y = I(trs->qSubtitleY);
    s->variant = kTimeRecordDigitTileLoad.variant + unk1E;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void TimeRecord_OnDestroy(TaskNode *t) { }
