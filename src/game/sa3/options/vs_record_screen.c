#include "global.h"
#include "core.h"
#include "flags.h"
#include "game/shared/stage/player.h" // PLAYER_NAME_CAPACITY
#include "game/save.h"
#include "constants/tilemaps.h"

typedef struct {
    /* 0x000 */ u8 language;
    /* 0x001 */ u8 scrollDirection;
    /* 0x002 */ u8 listOffset;
    /* 0x003 */ u8 reserved3;
    /* 0x004 */ u8 reserved4;
    /* 0x005 */ u8 headlineSlideStage;
    /* 0x006 */ u8 rowOrder[6];
    /* 0x00C */ u8 playerNameLength;
    /* 0x00D */ u8 rivalNameLengths[0xB];
    /* 0x018 */ u8 incomingRowOffset;
    /* 0x019 */ u8 preloadRow;
    /* 0x01A */ u8 reserved1A;
    /* 0x01B */ u8 rivalCount;
    /* 0x01C */ u16 reserved1C;
    /* 0x01E */ u16 qWindowExtent;
    /* 0x020 */ u8 pad20[0x4];
    /* 0x028 */ u16 qBgScrollX;
    /* 0x028 */ u16 qBgScrollY;
    /* 0x028 */ u16 qFadeValue;
    /* 0x02A */ u16 fadePhase;
    /* 0x02C */ u16 ownName[PLAYER_NAME_CAPACITY];
    /* 0x038 */ u8 ownTally[6]; // [vsRecordType * [tens/ones]]
    /* 0x03E */ u16 rivalNames[11][PLAYER_NAME_CAPACITY];
    // Used for rendering digits. [player_count][vsRecordType][tens/ones]
    /* 0x0C2 */ u8 rivalTallies[11][6];
    /* 0x104 */ u8 *vramNext;
    /* 0x108 */ u8 pad108[0x8];
    /* 0x110 */ s32 qOwnRecordX;
    /* 0x114 */ s32 qOwnRecordY;
    /* 0x118 */ s32 qRowDigitsX;
    /* 0x11C */ s32 qRowListY;
    /* 0x120 */ s32 reserved120;
    /* 0x124 */ s32 reserved124;
    /* 0x128 */ s32 reserved128;
    /* 0x12C */ s32 reserved12C;
    /* 0x130 */ s32 qWindowOffsetX;
    /* 0x134 */ s32 qWindowTop;
    /* 0x138 */ s32 qHeadlineX;
    /* 0x13C */ s32 qHeadlineY;
    /* 0x140 */ s32 qArrowDownX;
    /* 0x144 */ s32 qArrowDownY;
    /* 0x148 */ s32 qArrowUpX;
    /* 0x14C */ s32 qArrowUpY;
    /* 0x150 */ SpriteInstance headlineSprite;
    /* 0x178 */ SpriteInstance ownRecordSprites[6];
    /* 0x150 */ SpriteInstance ownNameSprites[6];
    /* 0x150 */ SpriteInstance recordDigitSprites[6][6];
    /* 0x8F8 */ SpriteInstance nameSprites[6][6];
    /* 0xE98 */ SpriteInstance arrowSprite;
    /* 0xE98 */ SpriteInstance columnHeaderSprite;
    /* 0xEE8 */ u8 padEE8[0x50];
    /* 0xF38 */ BgLayerState bgPattern;
    /* 0xF78 */ BgLayerState bgPanel;
} VsRecordBoard; /* 0xFB8 */

void VsRecord_TaskBoot(void);
void VsRecord_LoadRecords(VsRecordBoard *vsRecScreen);
void VsRecord_InitState(VsRecordBoard *vsRecScreen);
void VsRecord_InitSprites(VsRecordBoard *vsRecScreen);
void VsRecord_InitBackgrounds(VsRecordBoard *vsRecScreen);
void VsRecord_TaskLoadRecordDigits(void);
void VsRecord_TaskFadeIn(void);
void VsRecord_TaskFadeOut(void);
void VsRecord_TaskSlideIn(void);
void VsRecord_TaskSlideOut(void);
void VsRecord_TaskBrowse(void);
void VsRecord_TaskScrollList(void);
void VsRecord_LoadRowSprites(VsRecordBoard *vsRecScreen, u8 rowSlot);
void VsRecord_UpdateWindowEdges(VsRecordBoard *vsRecScreen);
bool32 VsRecord_SlideHeadline(VsRecordBoard *vsRecScreen);
bool32 VsRecord_SlidePanel(VsRecordBoard *vsRecScreen, u8 closing);
void VsRecord_RenderRows(VsRecordBoard *vsRecScreen, u8 includeExtraRow);
void VsRecord_RenderScrollArrows(VsRecordBoard *vsRecScreen);
bool32 VsRecord_StepListScroll(VsRecordBoard *vsRecScreen, u8 unused);
void VsRecord_ScrollBackground(VsRecordBoard *vsRecScreen);
void VsRecord_AnimateScrollArrows(VsRecordBoard *vsRecScreen);
void VsRecord_RenderHeadline(VsRecordBoard *vsRecScreen);
void VsRecord_OnDestroy(struct TaskNode *t);

extern void BgLayer_QueueSprite(SpriteInstance *s);
extern ColorBits PaletteFilter_MapColor(ColorBits color);
extern void Game_StartOptions(u16 entryMode);
extern const TileLoadEntryAnimFirst kVsRecordHeadlineTiles[LANG_COUNT];
extern const TileLoadEntryAnimFirst kVsRecordColumnHeaderTiles[LANG_COUNT];
extern const TileLoadEntryAnimFirst kVsRecordDigitTile;
extern const TileLoadEntryAnimFirst kVsRecordNameCharTile;
extern const TileLoadEntryAnimFirst kVsRecordAltNameCharTile;
extern const TileLoadEntryAnimFirst kVsRecordScrollArrowTile;

extern u16 kVsRecordWindowEdges[][2];
extern s32 kNameEntryHeadlineSlideSpeeds[3];

void VsRecord_Create(void)
{
    VsRecordBoard *vsRecScreen;

    gDisplayControl = DISPCNT_OBJ_ON | DISPCNT_BG0_ON | DISPCNT_BG1_ON | DISPCNT_OBJ_1D_MAP | DISPCNT_MODE_0;

    vsRecScreen = TASK_PAYLOAD(Tasks_Spawn(VsRecord_TaskBoot, sizeof(VsRecordBoard), 0x101, 0U, VsRecord_OnDestroy));
    VsRecord_InitState(vsRecScreen);
    VsRecord_LoadRecords(vsRecScreen);

    DmaFill32(3, 0, BG_CHAR_ADDR_FROM_BGCNT(2), 0x40);

    gBgFillTiles[0] = 0;
    gBgFillRects[0][0] = 0;
    gBgFillRects[0][1] = 0;
    gBgFillRects[0][2] = -1;
    gBgFillRects[0][3] = 0x40;
    gBgFillTiles[1] = 3;
    gBgFillRects[1][0] = 0;
    gBgFillRects[1][1] = 0;
    gBgFillRects[1][2] = -1;
    gBgFillRects[1][3] = 0x40;
    gBgFillTiles[2] = 0;
    gBgFillRects[2][0] = 0;
    gBgFillRects[2][1] = 0;
    gBgFillRects[2][2] = -1;
    gBgFillRects[2][3] = 0x40;

    VsRecord_InitBackgrounds(vsRecScreen);
    VsRecord_InitSprites(vsRecScreen);

    gBgPaletteShadow[0] = PaletteFilter_MapColor(RGB_BLACK);
}

void VsRecord_LoadRecords(VsRecordBoard *vsRecScreen)
{
    u16 nameChar;
    u8 nameCharIndex;
    u8 rivalIndex;

    for (rivalIndex = 0; rivalIndex < ARRAY_COUNT(vsRecScreen->rivalNames); rivalIndex++) {
#ifdef APPLY_ORIGINAL_BUGFIXES
        // BUG:  Missing array bounds check. It's 10 slots in ACTIVE_SAVE_PTR->vsRecords!
        // TOOD: It's a bit stupid to effectively do this check 11 times,
        //       but it's just once every time the VsOpponentRecord get opened (which most players don't constantly do, I think?).
        //       Alternatively, we could move the code into the proc's lowest else-block and check [rivalIndex-1].slotFilled
        if (rivalIndex < ARRAY_COUNT(ACTIVE_SAVE_PTR->opponentRecords))
#endif
        {
            if (ACTIVE_SAVE_PTR->opponentRecords[rivalIndex].inUse) {
                vsRecScreen->rivalCount += 1;
            }
        }

        for (nameCharIndex = 0; nameCharIndex < PLAYER_NAME_CAPACITY; nameCharIndex++) {
            if (rivalIndex == 0) {
                vsRecScreen->ownName[nameCharIndex] = ACTIVE_SAVE_PTR->profileName[nameCharIndex];
                vsRecScreen->rivalNames[0][nameCharIndex] = ACTIVE_SAVE_PTR->opponentRecords[0].opponentName[nameCharIndex];
            } else {
                vsRecScreen->rivalNames[rivalIndex][nameCharIndex] = ACTIVE_SAVE_PTR->opponentRecords[rivalIndex - 1].opponentName[nameCharIndex];

                if (vsRecScreen->rivalNames[rivalIndex][nameCharIndex] != 0xFFFF) {
                    vsRecScreen->rivalNameLengths[rivalIndex] += 1;
                }
            }
        }

        if (rivalIndex == 0) {
            vsRecScreen->rivalTallies[0][0] = ACTIVE_SAVE_PTR->opponentRecords[0].wins / 10U;
            vsRecScreen->rivalTallies[0][1] = ACTIVE_SAVE_PTR->opponentRecords[0].wins % 10U;
            vsRecScreen->rivalTallies[0][2] = ACTIVE_SAVE_PTR->opponentRecords[0].lossCount / 10U;
            vsRecScreen->rivalTallies[0][3] = ACTIVE_SAVE_PTR->opponentRecords[0].lossCount % 10U;
            vsRecScreen->rivalTallies[0][4] = ACTIVE_SAVE_PTR->opponentRecords[0].drawCount / 10U;
            vsRecScreen->rivalTallies[0][5] = ACTIVE_SAVE_PTR->opponentRecords[0].drawCount % 10U;
            vsRecScreen->ownTally[0] = ACTIVE_SAVE_PTR->vsWinTotal / 10U;
            vsRecScreen->ownTally[1] = ACTIVE_SAVE_PTR->vsWinTotal % 10U;
            vsRecScreen->ownTally[2] = ACTIVE_SAVE_PTR->vsLossTotal / 10U;
            vsRecScreen->ownTally[3] = ACTIVE_SAVE_PTR->vsLossTotal % 10U;
            vsRecScreen->ownTally[4] = ACTIVE_SAVE_PTR->vsDrawTotal / 10U;
            vsRecScreen->ownTally[5] = ACTIVE_SAVE_PTR->vsDrawTotal % 10U;
        } else {
            vsRecScreen->rivalTallies[rivalIndex][0] = ACTIVE_SAVE_PTR->opponentRecords[rivalIndex - 1].wins / 10U;
            vsRecScreen->rivalTallies[rivalIndex][1] = ACTIVE_SAVE_PTR->opponentRecords[rivalIndex - 1].wins % 10U;
            vsRecScreen->rivalTallies[rivalIndex][2] = ACTIVE_SAVE_PTR->opponentRecords[rivalIndex - 1].lossCount / 10U;
            vsRecScreen->rivalTallies[rivalIndex][3] = ACTIVE_SAVE_PTR->opponentRecords[rivalIndex - 1].lossCount % 10U;
            vsRecScreen->rivalTallies[rivalIndex][4] = ACTIVE_SAVE_PTR->opponentRecords[rivalIndex - 1].drawCount / 10U;
            vsRecScreen->rivalTallies[rivalIndex][5] = ACTIVE_SAVE_PTR->opponentRecords[rivalIndex - 1].drawCount % 10U;
        }
    }
}

void VsRecord_InitState(VsRecordBoard *vsRecScreen)
{
    u8 i;

    vsRecScreen->language = ACTIVE_SAVE_PTR->language;
    vsRecScreen->reserved1C = 0;
    vsRecScreen->qFadeValue = 0;
    vsRecScreen->fadePhase = 0;
    vsRecScreen->scrollDirection = 0;
    vsRecScreen->reserved3 = 0;
    vsRecScreen->reserved4 = 0;
    vsRecScreen->qWindowExtent = 0;
    vsRecScreen->headlineSlideStage = 0;
    vsRecScreen->listOffset = 0;
    vsRecScreen->preloadRow = 0;
    vsRecScreen->reserved1A = 0;
    vsRecScreen->playerNameLength = 0;
    vsRecScreen->rivalCount = 0;

    for (i = 0; i < 6; i++) {
        vsRecScreen->rowOrder[i] = i;
    }

    for (i = 0; i < 11; i++) {
        vsRecScreen->rivalNameLengths[i] = 0;
    }

    vsRecScreen->qRowDigitsX = 0x6400;
    vsRecScreen->qRowListY = 0x4B00;
    vsRecScreen->qOwnRecordX = 0x5B00;
    vsRecScreen->qOwnRecordY = 0x4B00;
    vsRecScreen->reserved120 = 0x5E00;
    vsRecScreen->reserved124 = 0x3C00;
    vsRecScreen->reserved128 = 0x800;
    vsRecScreen->reserved12C = 0x4C00;
    vsRecScreen->qBgScrollX = 0;
    vsRecScreen->qBgScrollY = 0;
    vsRecScreen->qHeadlineX = -0x8C00;
    vsRecScreen->qHeadlineY = 0x1000;
    vsRecScreen->qWindowOffsetX = -0x1600;
    vsRecScreen->qWindowTop = 0x6400;
    vsRecScreen->qArrowDownX = 0x7800;
    vsRecScreen->qArrowDownY = 0x8E00;
    vsRecScreen->qArrowUpX = 0x7800;
    vsRecScreen->qArrowUpY = 0x2E00;
    vsRecScreen->vramNext = (void *)OBJ_VRAM0;
}

void VsRecord_InitSprites(VsRecordBoard *vsRecScreen)
{
    u8 *unusedBytePtr;
    u16 *unusedShortPtrA;
    u16 *unusedShortPtrB;
    SpriteInstance *s;
    s32 unusedA;
    s32 unusedB;
    u16 *unusedPtrC;
    u16 *unusedPtrD;
    u16 unusedShort;
    u16 unusedShortB;
    u8 unusedByte;
    u8 i;
    u8 unusedIdx;
    void *unusedVoidA;
    void *unusedVoidB;
    u8 lang = vsRecScreen->language;
    const TileLoadEntryAnimFirst *tileInfo;

    s = &vsRecScreen->headlineSprite;
    s->tiles = vsRecScreen->vramNext;
    vsRecScreen->vramNext += kVsRecordHeadlineTiles[lang].tileCount * TILE_SIZE_4BPP;
    s->animId = kVsRecordHeadlineTiles[lang].animId;
    s->variant = kVsRecordHeadlineTiles[lang].variant;
    s->lastVariantId = -1;
    s->x = I(vsRecScreen->qHeadlineX);
    s->y = I(vsRecScreen->qHeadlineY);
    s->oamOrderBits = 0xC0;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0;
    SpriteAnim_Step(s);

    s = &vsRecScreen->arrowSprite;
    s->tiles = (u8 *)vsRecScreen->vramNext;
    vsRecScreen->vramNext += kVsRecordScrollArrowTile.tileCount * TILE_SIZE_4BPP;
    s->animId = kVsRecordScrollArrowTile.animId;
    s->variant = kVsRecordScrollArrowTile.variant;
    s->lastVariantId = -1;
    s->x = (s16)((s32)vsRecScreen->qArrowDownX >> 8);
    s->y = (s16)((s32)vsRecScreen->qArrowDownY >> 8);
    s->oamOrderBits = 0;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0;
    SpriteAnim_Step(s);

    s = &vsRecScreen->columnHeaderSprite;
    s->tiles = (u8 *)(BG_VRAM + 0x4000);
    s->animId = kVsRecordColumnHeaderTiles[lang].animId;
    s->variant = kVsRecordColumnHeaderTiles[lang].variant;
    s->lastVariantId = -1;
    s->x = 0;
    s->y = 8;
    s->oamOrderBits = 0;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0x8000;
    BgAnim_StepSprite(s);

    BgLayer_QueueSprite(s);

    for (i = 0; i < 6; i++) {
        s = &vsRecScreen->ownNameSprites[i];
        s->tiles = (u8 *)vsRecScreen->vramNext;
        vsRecScreen->vramNext += kVsRecordNameCharTile.tileCount * TILE_SIZE_4BPP;
        if (vsRecScreen->ownName[i] != 0xFFFF) {
            if (vsRecScreen->ownName[i] >= 0x100) {
                s->variant = (u8)vsRecScreen->ownName[i];
                s->animId = kVsRecordAltNameCharTile.animId;
            } else {
                s->variant = (u8)vsRecScreen->ownName[i];
                s->animId = kVsRecordNameCharTile.animId;
            }

            vsRecScreen->playerNameLength += 1;
        } else {
            s->variant = 0;
            s->animId = kVsRecordNameCharTile.animId;
        }
        s->lastVariantId = -1;
        s->x = (i * 8) + 18;
        s->y = 69;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->oamOrderBits = 0;
        s->frameFlags = 0x80;
        SpriteAnim_Step(s);
    }

    for (i = 0; i < 6; i++) {
        s = &vsRecScreen->ownRecordSprites[i];
        s->tiles = (u8 *)vsRecScreen->vramNext;
        vsRecScreen->vramNext += kVsRecordDigitTile.tileCount * TILE_SIZE_4BPP;
        s->animId = kVsRecordDigitTile.animId;
        s->variant = kVsRecordDigitTile.variant + vsRecScreen->ownTally[i];
        s->lastVariantId = -1;
        s->x = ((s32)vsRecScreen->qOwnRecordX >> 8) + (i * 8);
        s->y = (s16)((s32)vsRecScreen->qOwnRecordY >> 8);
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->oamOrderBits = 0;
        s->frameFlags = 0x80;
        SpriteAnim_Step(s);
    }
}

void VsRecord_InitBackgrounds(VsRecordBoard *vsRecScreen)
{
    BgLayerState *bg0, *bg2;

    gBgControlRegs[0] = BGCNT_SCREENBASE(6) | BGCNT_TXT256x256 | BGCNT_16COLOR | BGCNT_CHARBASE(0) | BGCNT_PRIORITY(2);
    gBgScrollShadow[0][0] = 0;
    gBgScrollShadow[0][1] = 0;

    bg0 = &vsRecScreen->bgPattern;
    bg0->tileGfx.dstAddr = BG_CHAR_ADDR(0);
    bg0->tileGfx.animId = 0;
    bg0->vramMap = BG_SCREEN_ADDR(6);
    bg0->reserved18 = 0;
    bg0->reserved1A = 0;
    bg0->mapAssetId = TILEMAP_RECORD_SCREEN_BG0;
    bg0->srcTileX = 0;
    bg0->srcTileY = 0;
    bg0->destTileX = 0;
    bg0->destTileY = 0;
    bg0->viewTilesX = 256 / 8;
    bg0->viewTilesY = 256 / 8;
    bg0->paletteOffset = 0;
    bg0->flags = 0;
    BgLayer_RenderTilemap(bg0);

    gBgControlRegs[1] = BGCNT_SCREENBASE(16) | BGCNT_TXT256x256 | BGCNT_16COLOR | BGCNT_CHARBASE(1) | BGCNT_PRIORITY(3);
    gBgScrollShadow[1][0] = 0;
    gBgScrollShadow[1][1] = 0;

    gBgControlRegs[2] = BGCNT_SCREENBASE(30) | BGCNT_TXT256x256 | BGCNT_16COLOR | BGCNT_CHARBASE(3) | BGCNT_PRIORITY(1);
    gBgScrollShadow[2][0] = 0;
    gBgScrollShadow[2][1] = 0;

    bg2 = &vsRecScreen->bgPanel;
    bg2->tileGfx.dstAddr = BG_CHAR_ADDR(3);
    bg2->tileGfx.animId = 0;
    bg2->vramMap = BG_SCREEN_ADDR(30);
    bg2->reserved18 = 0;
    bg2->reserved1A = 0;
    bg2->mapAssetId = TILEMAP_VS_RECORD_BG2;
    bg2->srcTileX = 0;
    bg2->srcTileY = 0;
    bg2->destTileX = 0;
    bg2->destTileY = 0;
    bg2->viewTilesX = 240 / 8;
    bg2->viewTilesY = 160 / 8;
    bg2->paletteOffset = 0;
    bg2->flags = 2;
    BgLayer_RenderTilemap(bg2);

    gWindowRegs[WINREG_WIN0V] = WIN_RANGE(60, 60) + WIN_RANGE(0, I(vsRecScreen->qWindowExtent));
}

void VsRecord_TaskBoot(void)
{
    VsRecordBoard *vsRecScreen = TASK_PAYLOAD(gRunningTask);
    u16 *unusedShortPtr;
    VsRecordBoard *unusedScreenPtr;
    s32 *unusedWordPtr;
    SpriteInstance *s;
    u16 unusedShort;
    u8 unusedByte;
    u8 rowIdx;
    u8 charIdx;
    void *unusedPtr;

    for (rowIdx = vsRecScreen->preloadRow; rowIdx < (vsRecScreen->preloadRow + 3); rowIdx++) {
        {
            for (charIdx = 0; charIdx < 6; charIdx++) {
                s = &vsRecScreen->nameSprites[rowIdx][charIdx];
                s->tiles = vsRecScreen->vramNext;
                vsRecScreen->vramNext += kVsRecordNameCharTile.tileCount << 5;
                if (vsRecScreen->rivalNames[rowIdx][charIdx] != 0xFFFF) {
                    if (vsRecScreen->rivalNames[rowIdx][charIdx] > 0xFFU) {
                        s->variant = kVsRecordNameCharTile.variant + vsRecScreen->rivalNames[rowIdx][charIdx];
                        s->animId = kVsRecordAltNameCharTile.animId;
                    } else {
                        s->variant = kVsRecordNameCharTile.variant + vsRecScreen->rivalNames[rowIdx][charIdx];
                        s->animId = kVsRecordNameCharTile.animId;
                    }
                } else {
                    s->animId = kVsRecordNameCharTile.animId;
                    s->variant = 0;
                }
                s->lastVariantId = -1;
                s->x = (charIdx * 8) + 0x12;
                s->y = 0x45;
                s->scriptPos = 0;
                s->qFrameTimer = 0;
                s->playbackRate = 0x10;
                s->paletteSlot = 0;
                s->oamOrderBits = 0x40;
                s->frameFlags = 0x2080;
                SpriteAnim_Step(s);
            }
        }
    }

    vsRecScreen->preloadRow += rowIdx;
    if (vsRecScreen->preloadRow > 5U) {
        vsRecScreen->preloadRow = 0;
        gRunningTask->entryFn = VsRecord_TaskLoadRecordDigits;
    }
}

void VsRecord_TaskLoadRecordDigits(void)
{
    VsRecordBoard *vsRecScreen = TASK_PAYLOAD(gRunningTask);
    u8 *unusedBytePtr;
    s32 unusedValue;
    s32 *unusedWordPtr;
    SpriteInstance *digitSprite;
    s32 unusedWord;
    u8 unusedByte;
    u8 rowIdx;
    u8 digitIdx;

    for (rowIdx = vsRecScreen->preloadRow; rowIdx < vsRecScreen->preloadRow + 3; rowIdx++) {
        for (digitIdx = 0; digitIdx < 6; digitIdx++) {
            digitSprite = &vsRecScreen->recordDigitSprites[rowIdx][digitIdx];
            digitSprite->tiles = vsRecScreen->vramNext;
            vsRecScreen->vramNext += kVsRecordDigitTile.tileCount << 5;
            digitSprite->animId = kVsRecordDigitTile.animId;
            digitSprite->variant = kVsRecordDigitTile.variant + vsRecScreen->rivalTallies[rowIdx][digitIdx];
            digitSprite->lastVariantId = -1;
            digitSprite->x = ((s32)vsRecScreen->qOwnRecordX >> 8) + (digitIdx * 8);
            digitSprite->y = ((s32)vsRecScreen->qOwnRecordY >> 8) + (rowIdx * 0x10);
            digitSprite->scriptPos = 0;
            digitSprite->qFrameTimer = 0;
            digitSprite->playbackRate = 0x10;
            digitSprite->paletteSlot = 0;
            digitSprite->oamOrderBits = 0x40;
            digitSprite->frameFlags = 0x2080;
            SpriteAnim_Step(digitSprite);
        }
    }

    vsRecScreen->preloadRow += rowIdx;
    if (vsRecScreen->preloadRow > 5U) {
        gRunningTask->entryFn = VsRecord_TaskFadeIn;
    }
}

void VsRecord_TaskFadeIn(void)
{
    VsRecordBoard *vsRecScreen = TASK_PAYLOAD(gRunningTask);
    u16 phase;

    phase = vsRecScreen->fadePhase;
    if (phase == 0) {
        gBlendRegs.ctrlBits = 0x3FFF;
        gDisplayControl |= DISPCNT_WIN0_ON | DISPCNT_WIN1_ON;
        gWindowRegs[WINREG_WIN1H] = WIN_RANGE(0, (int_vcount)-1); // TODO: Do the range set properly!
        gWindowRegs[WINREG_WIN1V] = WIN_RANGE(0, (int_vcount)-1); // TODO: Do the range set properly!
        gWindowRegs[WINREG_WININ] = 0x3336;
        gWindowRegs[WINREG_WINOUT] = 0;
        gBlendRegs.fadeAmount = 0x10;
        vsRecScreen->qFadeValue = 0x1000;
        vsRecScreen->fadePhase = 1;
    }
    VsRecord_UpdateWindowEdges(vsRecScreen);
    VsRecord_ScrollBackground(vsRecScreen);
    VsRecord_AnimateScrollArrows(vsRecScreen);
    VsRecord_RenderHeadline(vsRecScreen);
    gWindowRegs[WINREG_WIN0V] = WIN_RANGE(60, 60) + WIN_RANGE(0, vsRecScreen->qWindowExtent);

    if (gBlendRegs.fadeAmount != 0) {
        gBlendRegs.fadeAmount = I(vsRecScreen->qFadeValue);
        vsRecScreen->qFadeValue -= Q(1);
        gBgScrollShadow[1][0] = -100;
        gBgScrollShadow[1][1] = -46;
    } else {
        gBlendRegs.fadeAmount = gBlendRegs.fadeAmount;
        gWindowRegs[WINREG_WININ] = 0x3316;
        gBlendRegs.alphaWeights = 0x1F00;
        gBlendRegs.ctrlBits = 0x140;
        gDisplayControl |= 0x400;
        gRunningTask->entryFn = VsRecord_TaskSlideIn;
    }
}

void VsRecord_TaskFadeOut(void)
{
    VsRecordBoard *vsRecScreen = TASK_PAYLOAD(gRunningTask);
    if (vsRecScreen->fadePhase != 0) {
        gBlendRegs.ctrlBits = 0x3FFF;
        gDisplayControl |= 0x6000;
        gWindowRegs[WINREG_WIN1H] = 0xFF;
        gWindowRegs[WINREG_WIN1V] = 0xFF;
        gWindowRegs[WINREG_WININ] = 0x3332;
        gWindowRegs[WINREG_WINOUT] = 0;
        vsRecScreen->qFadeValue = 0;
        vsRecScreen->fadePhase = 0;
    }
    VsRecord_UpdateWindowEdges(vsRecScreen);
    VsRecord_ScrollBackground(vsRecScreen);
    VsRecord_AnimateScrollArrows(vsRecScreen);
    VsRecord_RenderHeadline(vsRecScreen);
    if ((u32)gBlendRegs.fadeAmount <= 0xFU) {
        gBlendRegs.fadeAmount = (u16)((u16)vsRecScreen->qFadeValue >> 8);
        vsRecScreen->qFadeValue += 0x100;
        return;
    }
    gBlendRegs.fadeAmount = 0x10;
    Game_StartOptions(10);
    Tasks_Kill(gRunningTask);
}

void VsRecord_TaskSlideIn(void)
{
    u8 doneCount = 0;
    VsRecordBoard *vsRecScreen = TASK_PAYLOAD(gRunningTask);
    s32 unusedValue;

    VsRecord_UpdateWindowEdges(vsRecScreen);
    VsRecord_ScrollBackground(vsRecScreen);
    if (VsRecord_SlideHeadline(vsRecScreen) == 1) {
        doneCount = 1;
    }
    if (VsRecord_SlidePanel(vsRecScreen, 0) == 1) {
        doneCount += 1;
    }
    VsRecord_RenderHeadline(vsRecScreen);
    VsRecord_RenderRows(vsRecScreen, 0);

    gWindowRegs[WINREG_WIN0V] = vsRecScreen->qWindowTop + WIN_RANGE(0, (vsRecScreen->qWindowTop >> 8)) + WIN_RANGE(0, (vsRecScreen->qWindowExtent >> 8));
    if (doneCount == 2) {
        gRunningTask->entryFn = VsRecord_TaskBrowse;
    }
}

void VsRecord_TaskSlideOut(void)
{
    s32 done = 0;
    VsRecordBoard *vsRecScreen = TASK_PAYLOAD(gRunningTask);
    s32 unusedValue;

    VsRecord_UpdateWindowEdges(vsRecScreen);
    VsRecord_ScrollBackground(vsRecScreen);

    if (VsRecord_SlidePanel(vsRecScreen, 1) == 1) {
        done = 1;
    }
    VsRecord_RenderHeadline(vsRecScreen);
    gWindowRegs[WINREG_WIN0V] = vsRecScreen->qWindowTop + (vsRecScreen->qWindowTop >> 8) + ((u16)vsRecScreen->qWindowExtent >> 8);
    if (done != 0) {
        gWindowRegs[WINREG_WININ] = 0x3332;
        gRunningTask->entryFn = VsRecord_TaskFadeOut;
    }
}

void VsRecord_TaskBrowse(void)
{
    VsRecordBoard *vsRecScreen = TASK_PAYLOAD(gRunningTask);
    u16 unusedShort;
    u8 unusedByte;
    void (*unusedFunc)(VsRecordBoard *);

    VsRecord_UpdateWindowEdges(vsRecScreen);
    VsRecord_AnimateScrollArrows(vsRecScreen);
    VsRecord_ScrollBackground(vsRecScreen);
    VsRecord_RenderHeadline(vsRecScreen);
    VsRecord_RenderRows(vsRecScreen, 0);
    VsRecord_RenderScrollArrows(vsRecScreen);

    if (B_BUTTON & gKeysDown) {
        gRunningTask->entryFn = VsRecord_TaskSlideOut;
    } else if (0xC0 & gKeysAutoRepeat) {
        if ((0x40 & gKeysAutoRepeat) && (vsRecScreen->listOffset != 0)) {
            vsRecScreen->scrollDirection = 2;
            vsRecScreen->preloadRow = 0;
            vsRecScreen->reserved1A = 0;
            gRunningTask->entryFn = VsRecord_TaskScrollList;
        } else if (0x80 & gKeysAutoRepeat) {
            if (((vsRecScreen->rivalCount - vsRecScreen->listOffset) > 5) && (vsRecScreen->listOffset < 6)) {
                vsRecScreen->scrollDirection = 1;
                vsRecScreen->preloadRow = 0;
                vsRecScreen->reserved1A = 0;
                gRunningTask->entryFn = VsRecord_TaskScrollList;
            }
        }
    }
}

void VsRecord_TaskScrollList(void)
{
    VsRecordBoard *vsRecScreen = TASK_PAYLOAD(gRunningTask);
    u8 *unusedPtrA;
    u8 *unusedPtrB;
    u8 direction;
    u8 unusedA;
    u8 unusedB;
    u8 unusedC;
    u8 unusedD;
    u8 i;
    u8 unusedE;
    u8 wrappedRow;

    VsRecord_UpdateWindowEdges(vsRecScreen);
    VsRecord_ScrollBackground(vsRecScreen);
    VsRecord_AnimateScrollArrows(vsRecScreen);
    VsRecord_RenderScrollArrows(vsRecScreen);
    VsRecord_RenderHeadline(vsRecScreen);
    VsRecord_RenderRows(vsRecScreen, 1);

    if (VsRecord_StepListScroll(vsRecScreen, vsRecScreen->scrollDirection) == 1) {
        direction = vsRecScreen->scrollDirection;
        if (direction == 1) {
            vsRecScreen->listOffset += 1;
            if (vsRecScreen->listOffset > 6U) {
                vsRecScreen->listOffset = 6;
            }

            wrappedRow = vsRecScreen->rowOrder[0];
            for (i = 0; i < 5; i++) {
                vsRecScreen->rowOrder[i + 0] = vsRecScreen->rowOrder[i + 1];
            }
            vsRecScreen->rowOrder[5] = wrappedRow;

            vsRecScreen->incomingRowOffset = 6;
        } else if (direction == 2) {
            vsRecScreen->listOffset -= 1;
            if (vsRecScreen->listOffset > 6U) {
                vsRecScreen->listOffset = 0;
            }
            wrappedRow = vsRecScreen->rowOrder[5];
            for (i = 6 - 1; i > 0; i--) {
                vsRecScreen->rowOrder[i] = vsRecScreen->rowOrder[i - 1];
            }
            vsRecScreen->rowOrder[0] = wrappedRow;
            vsRecScreen->incomingRowOffset = 1;
        }
        VsRecord_LoadRowSprites(vsRecScreen, wrappedRow);
        gRunningTask->entryFn = VsRecord_TaskBrowse;
    }
}

void VsRecord_LoadRowSprites(VsRecordBoard *vsRecScreen, u8 rowSlot)
{
    SpriteInstance *s = NULL;
    u8 unusedByte;
    u8 i;
    u8 rivalIndex;
    u8 rowOffset = vsRecScreen->incomingRowOffset;
    if ((u32)(vsRecScreen->listOffset + vsRecScreen->incomingRowOffset) < 12) {
        rivalIndex = vsRecScreen->listOffset - 1 + vsRecScreen->incomingRowOffset;
    } else {
#ifdef APPLY_ORIGINAL_BUGFIXES
        rivalIndex = 0;
#endif
    }
    vsRecScreen->rivalNameLengths[rivalIndex] = 0;

    for (i = 0; i < PLAYER_NAME_CAPACITY; i++) {
        if ((u32)(vsRecScreen->listOffset + rowOffset) < 12) {
            rivalIndex = vsRecScreen->listOffset - 1 + rowOffset;
            s = &vsRecScreen->nameSprites[rowSlot][i];
            if (vsRecScreen->rivalNames[rivalIndex][i] != 0xFFFF) {
                if (vsRecScreen->rivalNames[rivalIndex][i] > 0xFFU) {
                    s->animId = kVsRecordAltNameCharTile.animId;
                    s->variant = vsRecScreen->rivalNames[rivalIndex][i];
                } else {
                    s->animId = kVsRecordNameCharTile.animId;
                    s->variant = vsRecScreen->rivalNames[rivalIndex][i];
                }
                vsRecScreen->rivalNameLengths[rivalIndex] += 1;
                SpriteAnim_Step(s);
            }
            s = &vsRecScreen->recordDigitSprites[rowSlot][i];
            s->variant = kVsRecordDigitTile.variant + vsRecScreen->rivalTallies[rivalIndex][i];
            SpriteAnim_Step(s);
        }
    }
}

// TODO(Jace): These need more macros than WIN_RANGE()!
void VsRecord_UpdateWindowEdges(VsRecordBoard *vsRecScreen)
{
    u8 windowBottomLine;
    u16 min;
    u16 max;
    u8 rowBottom;
    u8 panelHeight;
    int_vcount line;
    int_vcount rowTop;
    winreg_t winReg;
    winreg_t *edgePtr;
    u32 tmp0;
    u32 tmp1;

    tmp0 = 0;
    tmp1 = 1;
    panelHeight = vsRecScreen->qWindowExtent >> 8;
    gCoreFlags |= SYS_FLAG_HBLANK_BUFFER_COPY;

    rowTop = vsRecScreen->qWindowTop >> 8;
    rowBottom = rowTop + panelHeight;
    windowBottomLine = rowBottom + 0xE8;
    winReg = WIN_RANGE(0, (vsRecScreen->qWindowOffsetX >> 8));
    gHBlankDmaDest = (void *)&REG_WIN0H;
    gHBlankDmaBytes = 2;
    edgePtr = gHBlankScrollFront;
    for (line = 0; line < DISPLAY_HEIGHT; line++) {
        if (line >= 30 && line < 34) {
            min = 120;
            max = 121;
        } else if ((line >= rowTop) && (line < (rowTop + 12))) {
            min = winReg + kVsRecordWindowEdges[line - rowTop][tmp0];
            max = winReg + kVsRecordWindowEdges[line - rowTop][tmp1] + 0x2B;
        } else if ((line >= (rowBottom - 12)) && (line < rowBottom)) {
            min = winReg + kVsRecordWindowEdges[line - windowBottomLine][tmp0];
            max = winReg + kVsRecordWindowEdges[line - windowBottomLine][tmp1] + 0x2B;
        } else {
            min = winReg + 30;
            max = winReg + (u8)-2;
        }
        *edgePtr = (min << 8) + max;
        edgePtr++;
    }
}

bool32 VsRecord_SlideHeadline(VsRecordBoard *vsRecScreen)
{
    u32 stage = vsRecScreen->headlineSlideStage;
    vsRecScreen->qHeadlineX += kNameEntryHeadlineSlideSpeeds[stage];

    if ((stage == 0) && (vsRecScreen->qHeadlineX >= Q(10))) {
        vsRecScreen->headlineSlideStage += 1;
    } else if ((stage == 1) && (vsRecScreen->qHeadlineX <= -Q(10))) {
        vsRecScreen->headlineSlideStage += 1;
    } else if ((stage == 2) && (vsRecScreen->qHeadlineX > 0)) {
        vsRecScreen->qHeadlineX = 0;
        return 1;
    }
    return 0;
}

u32 VsRecord_SlidePanel(VsRecordBoard *vsRecScreen, u8 closing)
{
    u8 doneCount = 0;
    s32 shift = 11;

    if (closing == 0) {
        if (vsRecScreen->qWindowExtent < 0x5000) {
            vsRecScreen->qWindowExtent += 0x1000;
            if (vsRecScreen->qWindowExtent >= 0x5000) {
                vsRecScreen->qWindowExtent = 0x5000;
            }
        } else {
            doneCount = 1;
        }
        if (vsRecScreen->qWindowTop > 0x3C00) {
            vsRecScreen->qWindowTop -= (1 << shift);
            if (vsRecScreen->qWindowTop < 0x3C00) {
                vsRecScreen->qWindowTop = 0x3C00;
            }
        } else {
            doneCount += 1;
        }
    } else {
        if (vsRecScreen->qWindowExtent != 0) {
            vsRecScreen->qWindowExtent -= Q(16);
            if (vsRecScreen->qWindowExtent >= 0x5000) {
                vsRecScreen->qWindowExtent = 0;
            }
        } else {
            doneCount = 1;
        }

        if (vsRecScreen->qWindowTop < 0x6400) {
            vsRecScreen->qWindowTop += (1 << shift);
            if (vsRecScreen->qWindowTop > 0x6400) {
                vsRecScreen->qWindowTop = 0x6400;
            }
        } else {
            doneCount += 1;
        }
    }

    if (doneCount != 2) {
        return 0U;
    }

    return 1U;
}

extern u8 kVsRecordDigitOffsetsX[6];

void VsRecord_RenderRows(VsRecordBoard *vsRecScreen, u8 includeExtraRow)
{
    u32 rowCount;
    SpriteInstance *s;
    u32 isFilled;
    u8 digitIdx;
    u8 rowIdx;
    u8 fillFlag;

    rowCount = 5;
    if (includeExtraRow != 0) {
        rowCount = 6;
    }
    for (rowIdx = 0; rowIdx < rowCount; rowIdx++) {
        if (rowIdx != 0) {
            fillFlag = ACTIVE_SAVE_PTR->opponentRecords[rowIdx - 1].inUse;
            isFilled = (u32)((0 - fillFlag) | fillFlag) >> 0x1F;
        } else {
            isFilled = 1;
        }
        if (isFilled != 0) {
            for (digitIdx = 0; digitIdx < 6; digitIdx++) {
                if (rowIdx == 0) {
                    s = &vsRecScreen->ownRecordSprites[digitIdx];
                    s->y = 0x4B;
                    s->x = I(vsRecScreen->qRowDigitsX) + kVsRecordDigitOffsetsX[digitIdx];
                    SpriteAnim_Step(s);
                    SpriteDraw_Emit(s);

                    if (digitIdx < vsRecScreen->playerNameLength) {
                        s = &vsRecScreen->ownNameSprites[digitIdx];
                        s->x = 0x12 + (digitIdx * 8) + (digitIdx * 2);
                        s->y = 0x45;
                        SpriteDraw_Emit(s);
                    }
                }
                s = &vsRecScreen->recordDigitSprites[vsRecScreen->rowOrder[rowIdx]][digitIdx];
                s->x = I(vsRecScreen->qRowDigitsX) + kVsRecordDigitOffsetsX[digitIdx];
                s->y = I(vsRecScreen->qRowListY) + (rowIdx * 0x10);
                SpriteDraw_Emit(s);
                if (digitIdx < vsRecScreen->rivalNameLengths[vsRecScreen->listOffset + rowIdx]) {
                    s = &vsRecScreen->nameSprites[vsRecScreen->rowOrder[rowIdx]][digitIdx];
                    s->x = 0x12 + (digitIdx * 8) + (digitIdx * 2);
                    s->y = (I(vsRecScreen->qRowListY) + (rowIdx * 0x10)) - 6;
                    SpriteDraw_Emit(s);
                }
            }
        }
    }
}

void VsRecord_RenderScrollArrows(VsRecordBoard *vsRecScreen)
{
    s32 drewDown = 0;
    SpriteInstance *s = &vsRecScreen->arrowSprite;

    if (((s32)(vsRecScreen->rivalCount - vsRecScreen->listOffset) > 5) && (vsRecScreen->listOffset < 6)) {
        s->x = I(vsRecScreen->qArrowDownX);
        s->y = I(vsRecScreen->qArrowDownY);
        s->frameFlags |= 0x800;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
        drewDown = 1;
    }

    if (vsRecScreen->listOffset != 0) {
        s->x = I(vsRecScreen->qArrowUpX);
        s->y = I(vsRecScreen->qArrowUpY);
        s->frameFlags &= ~0x800;

        if (drewDown == 0) {
            SpriteAnim_Step(s);
        }
        SpriteDraw_Emit(s);
    }
}

u32 VsRecord_StepListScroll(VsRecordBoard *vsRecScreen, u8 unused)
{
    s32 direction = vsRecScreen->scrollDirection;
    if (direction == 1) {
        if (vsRecScreen->listOffset <= 6U) {
            vsRecScreen->qRowListY -= Q(2);

            if (vsRecScreen->qRowListY < 0x3B00) {
                vsRecScreen->qRowListY = 0x4B00;
            } else {
                return 0U;
            }
        }
    } else if (direction == 2) {
        if (vsRecScreen->listOffset <= 6U) {
            vsRecScreen->qRowListY += Q(direction);
            if (vsRecScreen->qRowListY <= 0x5B00) {
                return 0U;
            }
            vsRecScreen->qRowListY = 0x4B00;
        }
    }

    return 1U;
}

void VsRecord_ScrollBackground(VsRecordBoard *vsRecScreen)
{
    vsRecScreen->qBgScrollX -= Q(1);
    vsRecScreen->qBgScrollY += Q(1);

    gBgScrollShadow[0][0] = -I(vsRecScreen->qBgScrollX);
    gBgScrollShadow[0][1] = -I(vsRecScreen->qBgScrollY);
}

void VsRecord_AnimateScrollArrows(VsRecordBoard *vsRecScreen)
{
    vsRecScreen->qArrowDownY += Q(0.25);
    if (vsRecScreen->qArrowDownY > Q(147)) {
        vsRecScreen->qArrowDownY = Q(142);
    }

    vsRecScreen->qArrowUpY -= Q(0.25);
    if (vsRecScreen->qArrowUpY < Q(41)) {
        vsRecScreen->qArrowUpY = Q(46);
    }
}

void VsRecord_RenderHeadline(VsRecordBoard *vsRecScreen)
{
    SpriteInstance *s = &vsRecScreen->headlineSprite;
    s->x = I(vsRecScreen->qHeadlineX);
    s->y = I(vsRecScreen->qHeadlineY);
    SpriteDraw_Emit(s);
}

void VsRecord_OnDestroy(TaskNode *t) { }
