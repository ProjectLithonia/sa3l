#include "global.h"
#include "core.h"
#include "flags.h"
#include "lib/m4a/m4a.h"
#include "game/save.h"
#include "game/sa3/stage/stage.h"
#include "stage_entry.h" // SaveGame_WriteIfChanged
#include "constants/songs.h"
#include "constants/tilemaps.h"

typedef struct {
    /* 0x000 */ u8 language;
    /* 0x001 */ u8 entryMode;
    /* 0x002 */ u8 selectedChar;
    /* 0x003 */ u8 shoulderAction;
    /* 0x004 */ u8 slideStage;
    /* 0x005 */ u8 nameLength;
    /* 0x006 */ u8 nameCursor;
    /* 0x007 */ u8 onButtonRow;
    /* 0x007 */ u8 buttonRowSide;
    /* 0x007 */ u8 pad09;
    /* 0x00A */ u16 blinkTimer;
    /* 0x00C */ winreg_t windowExtent;
    /* 0x00E */ u16 selectedButton;
    /* 0x010 */ u16 gridScrollX;
    /* 0x012 */ s16 gridScrollY;
    /* 0x014 */ s16 qCursorScaleX; // TODO: unsure about signedness
    /* 0x016 */ s16 qCursorScaleY; // TODO: unsure about signedness
    /* 0x018 */ u8 pad18[0x4];
    /* 0x020 */ u16 qBgDriftX;
    /* 0x020 */ u16 qBgDriftY;
    /* 0x020 */ u16 qFadeValue;
    /* 0x022 */ u16 fadePhase;
    /* 0x024 */ u16 reserved24;
    /* 0x026 */ u16 reserved26;
    /* 0x028 */ u8 *vramNext;
    /* 0x02C */ s32 windowOffsetX;
    /* 0x030 */ s32 qWindowY;
    /* 0x034 */ s32 qSelectorX;
    /* 0x038 */ s32 qSelectorY;
    /* 0x03C */ s32 cursorX;
    /* 0x040 */ s32 cursorY;
    /* 0x044 */ s32 qNameX;
    /* 0x048 */ s32 qNameY;
    /* 0x04C */ s32 qHeadlineX;
    /* 0x050 */ s32 qHeadlineY;
    /* 0x054 */ s32 qOkButtonX;
    /* 0x058 */ s32 qOkButtonY;
    /* 0x05C */ s32 qNameFrameX;
    /* 0x060 */ s32 qNameFrameY;
    /* 0x064 */ s32 qArrowButtonsX;
    /* 0x068 */ s32 qArrowButtonsY;
    /* 0x06C */ s32 qScrollArrowX;
    /* 0x070 */ s32 qScrollArrowY;
    /* 0x074 */ SpriteInstance selectorSprite;
    /* 0x09C */ SpriteInstance cursorSprites[2];
    /* 0x0EC */ SpriteInstance nameSlotSprite;
    /* 0x114 */ SpriteInstance headlineSprite;
    /* 0x13C */ SpriteInstance okButtonSprite;
    /* 0x164 */ SpriteInstance nameFrameSprite;
    /* 0x18C */ SpriteInstance arrowButtonSprite;
    /* 0x1B4 */ SpriteInstance selectedCharSprite;
    /* 0x1DC */ SpriteInstance nameCharSprites[6];
    /* 0x2CC */ SpriteInstance scrollArrowSprite;
    /* 0x2F4 */ SpriteAffineParams cursorTransform;
    /* 0x300 */ BgLayerState bgPattern;
    /* 0x340 */ BgLayerState bgGrid;
} NameEntryUi; /* 0x380 */

void NameEntry_Create(u8 entryMode);
void NameEntry_TaskRoot(void);
void NameEntry_InitState(NameEntryUi *nes);
void NameEntry_InitSprites(NameEntryUi *nes);
void NameEntry_PulseCursor(NameEntryUi *nes);
void NameEntry_InitBackgrounds(NameEntryUi *nes);
void NameEntry_AppendChar(NameEntryUi *nes);
void NameEntry_ApplyModifierKey(NameEntryUi *nes);
void NameEntry_ApplyAltModifierKey(NameEntryUi *nes);
bool32 NameEntry_MoveGridCursor(NameEntryUi *nes);
bool32 NameEntry_JumpGridCursor(NameEntryUi *nes);
void NameEntry_RenderCursorGlow(NameEntryUi *nes);
void NameEntry_RenderScrollArrows(NameEntryUi *nes);
void NameEntry_DeleteChar(NameEntryUi *nes);
void NameEntry_UpdateWindowEdges(NameEntryUi *nes);
void NameEntry_ScrollBackgrounds(NameEntryUi *nes);
s32 NameEntry_SlideWindow(NameEntryUi *nes, u8 closing);
void NameEntry_StepGridColumn(NameEntryUi *nes, u8 direction);
void NameEntry_RenderButtonSelector(NameEntryUi *nes);
void NameEntry_RenderNameSlots(NameEntryUi *nes);
bool32 NameEntry_SlideHeadline(NameEntryUi *nes);
void NameEntry_TaskSlideOut(void);
void NameEntry_TaskSlideIn(void);
void NameEntry_TaskButtonRow(void);
void NameEntry_TaskCharGrid(void);
void NameEntry_TaskCommitName(void);

void NameEntry_MoveNameCursor(NameEntryUi *nes);
void NameEntry_RenderHeadline(NameEntryUi *nes);
void NameEntry_RenderNameFrame(NameEntryUi *nes);
void NameEntry_RenderOkButton(NameEntryUi *nes);
void NameEntry_RenderGridCursor(NameEntryUi *nes);
void NameEntry_RenderArrowButtons(NameEntryUi *nes);
void NameEntry_RenderNameChars(NameEntryUi *nes);
void NameEntry_OnDestroy(struct TaskNode *t);

extern void LinkLobby_CreateConnectionCheck(u8);
extern void Game_LaunchSinglePakTransfer(u16 ignoredArg);
extern void Game_StartOptions(u16 entryMode);
extern void Game_StartOpening(void);

extern const TileLoadEntryAnimFirst kNameEntryNameFrameTile;
extern const TileLoadEntryAnimFirst kNameEntryHeadlineTiles[12];
extern const TileLoadEntryAnimFirst kNameEntryArrowButtonTile;
extern const TileLoadEntryAnimFirst kNameEntryOkButtonTile;
extern const TileLoadEntryAnimFirst kNameEntryButtonSelectorTile;
extern const TileLoadEntryAnimFirst kNameEntryCursorTile;
extern const TileLoadEntryAnimFirst kNameEntryNameSlotTile;
extern const TileLoadEntryAnimFirst kNameEntryCharTile;
extern const TileLoadEntryAnimFirst kNameEntryAltCharTile;
extern const TileLoadEntryAnimFirst kNameEntryScrollArrowTile;
extern const u16 kNameEntryCursorBlendAlphas[8];
extern const u16 kNameEntryBlockedCells[14][2];
extern const u8 kNameEntryColumnBaseChars[22];
extern u16 kNameEntryWindowEdges[][2];
extern s32 kNameEntryHeadlineSlideSpeeds[];

void NameEntry_Create(u8 entryMode)
{
    NameEntryUi *nes;

    gDisplayControl = DISPCNT_BG0_ON | DISPCNT_BG1_ON | DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP | DISPCNT_MODE_0;

    nes = TASK_PAYLOAD(Tasks_Spawn(NameEntry_TaskRoot, sizeof(NameEntryUi), 0x101U, 0U, NameEntry_OnDestroy));
    nes->entryMode = entryMode;

    NameEntry_InitState(nes);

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

    NameEntry_InitBackgrounds(nes);
    NameEntry_InitSprites(nes);
}

void NameEntry_InitState(NameEntryUi *nes)
{
    nes->language = ACTIVE_SAVE_PTR->language;
    nes->selectedButton = 0;
    nes->blinkTimer = 0;
    nes->qFadeValue = 0;
    nes->fadePhase = 0;
    nes->selectedChar = 0;
    nes->shoulderAction = 0;
    nes->windowExtent = 0;
    nes->slideStage = 0;
    nes->nameLength = 0;
    nes->nameCursor = 0;
    nes->qCursorScaleX = 0x100;
    nes->qCursorScaleY = 0x100;
    nes->reserved24 = 0x800;
    nes->reserved26 = 0x800;
    nes->onButtonRow = 0;
    nes->qBgDriftX = 0;
    nes->qBgDriftY = 0;
    nes->gridScrollX = 0;
    nes->windowOffsetX = -0xE00;
    nes->qWindowY = 0x6000;
    nes->qNameFrameX = 0x9600;
    nes->qNameFrameY = 0x1800;
    nes->cursorX = 0x1A;
    nes->cursorY = 0x34;
    nes->gridScrollY = 0x90;
    nes->qNameX = nes->qNameFrameX + Q(10);
    nes->qNameY = nes->qNameFrameY + Q(1);
    nes->qHeadlineX = -0x8C00;
    nes->qHeadlineY = 0x1000;
    nes->qOkButtonX = 0xD900;
    nes->qOkButtonY = 0x8C00;
    nes->qSelectorX = 0xD900;
    nes->qSelectorY = 0x8C00;
    nes->qArrowButtonsX = 0xD900;
    nes->qArrowButtonsY = 0x8C00;
    nes->qScrollArrowX = 0x500;
    nes->qScrollArrowY = 0x2A00;
    nes->vramNext = (u8 *)OBJ_VRAM0;
}

void NameEntry_InitSprites(NameEntryUi *nes)
{
    s32 modeOffset = 0;
    u8 lang = nes->language;
    SpriteInstance *s;
    SpriteAffineParams *tf;
    u8 i;

    if (nes->entryMode == 1) {
        modeOffset = 1;
    }

    {
        s = &nes->headlineSprite;
        s->tiles = nes->vramNext;
        nes->vramNext += kNameEntryHeadlineTiles[modeOffset + (lang * 2)].tileCount * TILE_SIZE_4BPP;
        s->animId = kNameEntryHeadlineTiles[modeOffset + (lang * 2)].animId;
        s->variant = kNameEntryHeadlineTiles[modeOffset + (lang * 2)].variant;
        s->lastVariantId = -1;
        s->x = I(nes->qHeadlineX);
        s->y = I(nes->qHeadlineY);
        s->oamOrderBits = 0xC0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    {
        s = &nes->arrowButtonSprite;
        s->tiles = nes->vramNext;
        nes->vramNext += kNameEntryArrowButtonTile.tileCount * TILE_SIZE_4BPP;
        s->animId = kNameEntryArrowButtonTile.animId;
        s->variant = kNameEntryArrowButtonTile.variant;
        s->lastVariantId = -1;
        s->x = I(nes->qArrowButtonsX);
        s->y = I(nes->qArrowButtonsY);
        s->oamOrderBits = 0xC0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    {
        s = &nes->okButtonSprite;
        s->tiles = nes->vramNext;
        nes->vramNext += kNameEntryOkButtonTile.tileCount * TILE_SIZE_4BPP;
        s->animId = kNameEntryOkButtonTile.animId;
        s->variant = kNameEntryOkButtonTile.variant;
        s->lastVariantId = -1;
        s->x = (s16)((s32)nes->qOkButtonX >> 8);
        s->y = (s16)((s32)nes->qOkButtonY >> 8);
        s->oamOrderBits = 0xC0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    {
        s = &nes->selectorSprite;
        s->tiles = nes->vramNext;
        nes->vramNext += (kNameEntryButtonSelectorTile.tileCount * TILE_SIZE_4BPP);
        s->animId = kNameEntryButtonSelectorTile.animId;
        s->variant = kNameEntryButtonSelectorTile.variant;
        s->lastVariantId = -1;
        s->x = (s16)((s32)nes->qSelectorX >> 8);
        s->y = (s16)((s32)nes->qSelectorY >> 8);
        s->oamOrderBits = 0x80;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    {
        s = &nes->nameFrameSprite;
        s->tiles = nes->vramNext;
        nes->vramNext += kNameEntryNameFrameTile.tileCount * TILE_SIZE_4BPP;
        s->animId = kNameEntryNameFrameTile.animId;
        s->variant = kNameEntryNameFrameTile.variant;
        s->lastVariantId = -1;
        s->x = I(nes->qNameFrameX);
        s->y = I(nes->qNameFrameY);
        s->oamOrderBits = 0xC0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    tf = &nes->cursorTransform;
    for (i = 0; i < 2; i++) {
        s = &nes->cursorSprites[i];
        s->tiles = nes->vramNext;
        nes->vramNext += kNameEntryCursorTile.tileCount * TILE_SIZE_4BPP;
        s->animId = kNameEntryCursorTile.animId;
        s->variant = kNameEntryCursorTile.variant;
        s->lastVariantId = -1;
        s->x = I(nes->cursorX);
        s->y = I(nes->cursorY);
        s->oamOrderBits = 0x80;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;

        if (i != 0) {
            s->frameFlags = 0xE1;
            tf->rotation = 0;
            tf->qScaleX = nes->qCursorScaleX;
            tf->qScaleY = nes->qCursorScaleY;
            tf->x = s->x;
            tf->y = s->y;
            SpriteXform_Apply(s, tf);
        } else {
            s->frameFlags = 0;
        }
        SpriteAnim_Step(s);
    }

    {
        s = &nes->nameSlotSprite;
        s->tiles = nes->vramNext;
        nes->vramNext += kNameEntryNameSlotTile.tileCount * TILE_SIZE_4BPP;
        s->animId = kNameEntryNameSlotTile.animId;
        s->variant = kNameEntryNameSlotTile.variant;
        s->lastVariantId = -1;
        s->x = (s16)((s32)nes->qNameX >> 8);
        s->y = (s16)((s32)nes->qNameY >> 8);
        s->oamOrderBits = 0x80;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    {
        s = &nes->selectedCharSprite;
        s->tiles = nes->vramNext;
        nes->vramNext += kNameEntryCharTile.tileCount * TILE_SIZE_4BPP;
        s->animId = kNameEntryCharTile.animId;
        s->variant = kNameEntryCharTile.variant + nes->selectedChar;
        s->lastVariantId = -1;
        s->x = (s16)((s32)nes->cursorX >> 8);
        s->y = (s16)((s32)nes->cursorY >> 8);
        s->oamOrderBits = 0x40;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    for (i = 0; i < 6; i++) {
#ifndef NON_MATCHING
        // TODO: Fake-match
        register u16 c asm("r2");
#endif
        s = &nes->nameCharSprites[i];
        s->tiles = nes->vramNext;
        nes->vramNext += kNameEntryCharTile.tileCount * TILE_SIZE_4BPP;

#ifndef NON_MATCHING
        c = ACTIVE_SAVE_PTR->profileName[i];
        if (c != 0xFFFF) {
            s->variant = c;
#else
        if (ACTIVE_SAVE_PTR->profileName[i] != 0xFFFF) {
            s->variant = ACTIVE_SAVE_PTR->profileName[i];
#endif
            if (ACTIVE_SAVE_PTR->profileName[i] > 0xFFU) {
                s->animId = kNameEntryAltCharTile.animId;
            } else {
                s->animId = kNameEntryCharTile.animId;
            }
            nes->nameLength += 1;
        } else {
            s->animId = kNameEntryCharTile.animId;
            s->variant = 0;
        }
        s->lastVariantId = -1;
        s->x = I(nes->qNameX);
        s->y = I(nes->qNameY);
        s->oamOrderBits = 0x40;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    nes->nameCursor = nes->nameLength;

    {
        s = &nes->scrollArrowSprite;
        s->tiles = nes->vramNext;
        nes->vramNext += kNameEntryScrollArrowTile.tileCount * TILE_SIZE_4BPP;
        s->animId = kNameEntryScrollArrowTile.animId;
        s->variant = kNameEntryScrollArrowTile.variant;
        s->lastVariantId = -1;
        s->x = I(nes->qScrollArrowX);
        s->y = I(nes->qScrollArrowY);
        s->oamOrderBits = 0x40;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }
}

// TODO: Very fake-matchy
void NameEntry_PulseCursor(NameEntryUi *nes)
{
    u16 unusedA;
    u16 unusedB;
    u16 unusedC;
    u16 unusedD;
    u8 wrapCount;
    u16 scale;

    wrapCount = 0;
    scale = nes->qCursorScaleX;
    if ((u16)(scale - 1) < 0x0190) {
        nes->qCursorScaleX = scale + 8;
    } else if ((s16)scale > 0x0190) {
        nes->qCursorScaleX = scale + 0x10;
    }
    if ((s16)nes->qCursorScaleX >= 0x200) {
        nes->qCursorScaleX = 0x100;
        wrapCount += 0x01;
    }

    scale = nes->qCursorScaleY;
    if ((u16)(scale - 1) << 16 <= (0x018FU << 16)) {
        nes->qCursorScaleY = scale + 8;
    } else if (nes->qCursorScaleY > 0x0190) {
        nes->qCursorScaleY = scale + 0x10;
    }

    if (nes->qCursorScaleY >= 0x200) {
        nes->qCursorScaleY = 0x100;
        wrapCount += 1;
    }
    if (wrapCount == 0) {
        gBlendRegs.alphaWeights = kNameEntryCursorBlendAlphas[(nes->qCursorScaleY >> 5) - 8];
    }
}

void NameEntry_InitBackgrounds(NameEntryUi *nes)
{
    BgLayerState *bg0, *bg1;
    gBgControlRegs[0] = BGCNT_SCREENBASE(6) | BGCNT_TXT256x256 | BGCNT_16COLOR | BGCNT_CHARBASE(0) | BGCNT_PRIORITY(2);

    gBgScrollShadow[0][0] = 0;
    gBgScrollShadow[0][1] = 0;

    bg0 = &nes->bgPattern;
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

    gBgControlRegs[1] = BGCNT_SCREENBASE(16) | BGCNT_TXT256x512 | BGCNT_16COLOR | BGCNT_CHARBASE(1) | BGCNT_PRIORITY(3);

    gBgScrollShadow[1][0] = 22;
    gBgScrollShadow[1][1] = 36;

    bg1 = &nes->bgGrid;
    bg1->tileGfx.dstAddr = BG_CHAR_ADDR(1);
    bg1->tileGfx.animId = 0;
    bg1->vramMap = BG_SCREEN_ADDR(16);
    bg1->reserved18 = 0;
    bg1->reserved1A = 0;
    bg1->mapAssetId = TILEMAP_NAME_ENTRY_BG1;
    bg1->srcTileX = 0;
    bg1->srcTileY = 0;
    bg1->destTileX = 0;
    bg1->destTileY = 0;
    bg1->viewTilesX = 256 / 8;
    bg1->viewTilesY = 512 / 8;
    bg1->paletteOffset = 0;
    bg1->flags = 1;
    BgLayer_RenderTilemap(bg1);

    gWindowRegs[WINREG_WIN0V] = WIN_RANGE(42, 42) + WIN_RANGE(0, (nes->windowExtent >> 8));
}

void NameEntry_TaskRoot(void)
{
    NameEntryUi *nes = TASK_PAYLOAD(gRunningTask);

    if (nes->fadePhase == 0) {
        gBlendRegs.ctrlBits = 0x3FFF;
        gDisplayControl |= DISPCNT_WIN0_ON | DISPCNT_WIN1_ON;
        gWindowRegs[WINREG_WIN1H] = WIN_RANGE(0, WIN_GET_HIGHER(-1)); // TODO: Do this more elegantly...
        gWindowRegs[WINREG_WIN1V] = WIN_RANGE(0, WIN_GET_HIGHER(-1)); // TODO: Do this more elegantly...
        gWindowRegs[WINREG_WININ] = (WININ_WIN1_ALL & ~WININ_WIN1_BG1) | WININ_WIN0_CLR | WININ_WIN0_OBJ | WININ_WIN0_BG1;
        gWindowRegs[WINREG_WINOUT] = 0;
        gBlendRegs.fadeAmount = 0x10;
        nes->qFadeValue = 0x1000;
        nes->fadePhase = 1;
    }

    NameEntry_UpdateWindowEdges(nes);
    NameEntry_ScrollBackgrounds(nes);
    NameEntry_RenderHeadline(nes);
    NameEntry_RenderNameFrame(nes);
    NameEntry_RenderOkButton(nes);
    NameEntry_RenderNameSlots(nes);
    NameEntry_RenderArrowButtons(nes);
    NameEntry_RenderNameChars(nes);

    gWindowRegs[WINREG_WIN0V] = WIN_RANGE(42, 42) + nes->windowExtent;
    if (gBlendRegs.fadeAmount != 0) {
        gBlendRegs.fadeAmount = (u16)((u16)nes->qFadeValue >> 8);
        nes->qFadeValue -= Q(1);
        return;
    }
    gBlendRegs.fadeAmount = gBlendRegs.fadeAmount;
    gRunningTask->entryFn = NameEntry_TaskSlideIn;
}

void NameEntry_TaskExit(void)
{
    NameEntryUi *nes = TASK_PAYLOAD(gRunningTask);
    s32 newPlayerId;

    if (nes->fadePhase != 0) {
        gBlendRegs.ctrlBits = 0x3FFF;
        gDisplayControl |= DISPCNT_WIN0_ON | DISPCNT_WIN1_ON;
        gWindowRegs[WINREG_WIN1H] = WIN_RANGE(0, WIN_GET_HIGHER(-1)); // TODO: Do this more elegantly...
        gWindowRegs[WINREG_WIN1V] = WIN_RANGE(0, WIN_GET_HIGHER(-1)); // TODO: Do this more elegantly...
        gWindowRegs[WINREG_WININ] = (WININ_WIN1_ALL & ~WININ_WIN1_BG1) | WININ_WIN0_CLR | WININ_WIN0_OBJ | WININ_WIN0_BG1;
        gWindowRegs[5] = 0;
        nes->qFadeValue = 0;
        nes->fadePhase = 0;
    }
    NameEntry_ScrollBackgrounds(nes);
    NameEntry_RenderHeadline(nes);
    NameEntry_RenderNameFrame(nes);
    NameEntry_RenderOkButton(nes);
    NameEntry_RenderArrowButtons(nes);
    NameEntry_RenderNameChars(nes);
    if ((u32)gBlendRegs.fadeAmount < 0x10) {
        NameEntry_UpdateWindowEdges(nes);
        gBlendRegs.fadeAmount = (u16)((u16)nes->qFadeValue >> 8);
        nes->qFadeValue += 0x100;
        return;
    }
    gBlendRegs.fadeAmount = 0x10;
    if (ACTIVE_SAVE_PTR->playerId == 0) {
        newPlayerId = (gRngState * 0x196225) + 0x3C6EF35F;
        gRngState = newPlayerId;
        ACTIVE_SAVE_PTR->playerId = (u32)newPlayerId;
    }
    SaveGame_WriteIfChanged();

    if (nes->entryMode == 2) {
        ACTIVE_PLAY_MODE = GAME_MODE_MP_MULTI_PACK;
        Game_ResetDisplayState();
        LinkLobby_CreateConnectionCheck(0);
    } else if (nes->entryMode == 3) {
        ACTIVE_PLAY_MODE = PLAY_MODE_MP_ONE_CART;
        Game_ResetDisplayState();
        Game_LaunchSinglePakTransfer(0);
    } else if (nes->entryMode == 1) {
        Game_StartOptions(8);
    } else {
        Game_StartOpening();
    }
    Tasks_Kill(gRunningTask);
}

void NameEntry_TaskSlideIn(void)
{
    u8 doneCount = 0;
    NameEntryUi *nes = TASK_PAYLOAD(gRunningTask);

    NameEntry_UpdateWindowEdges(nes);
    NameEntry_ScrollBackgrounds(nes);

    if (NameEntry_SlideHeadline(nes) == 1) {
        doneCount += 1;
    }
    if (NameEntry_SlideWindow(nes, 0) == 1) {
        doneCount += 1;
    }
    NameEntry_RenderHeadline(nes);
    NameEntry_RenderNameFrame(nes);
    NameEntry_RenderOkButton(nes);
    NameEntry_RenderNameSlots(nes);
    NameEntry_RenderArrowButtons(nes);
    NameEntry_RenderNameChars(nes);

    gWindowRegs[2] = nes->qWindowY + (nes->qWindowY >> 8) + ((u16)nes->windowExtent >> 8);
    if (doneCount == 2) {
        gRunningTask->entryFn = NameEntry_TaskCharGrid;
    }
}

void NameEntry_TaskButtonRow(void)
{
    NameEntryUi *nes = TASK_PAYLOAD(gRunningTask);
    volatile s32 randomSeed;
    s16 spinCount;
    s32 cellFound;
    u8 count;
    u8 i;
    u8 j;
    u8 col, row;

    randomSeed = LCG_NEXT_U32();
    for (spinCount = (randomSeed & 0xF); spinCount != 0; spinCount--) {
        randomSeed = LCG_NEXT_U32();
    }
    gRngState = randomSeed;

    NameEntry_UpdateWindowEdges(nes);
    NameEntry_ScrollBackgrounds(nes);

    if (2 & gKeysDown) {
        m4aSongNumStart(SFX_ABORT);
        NameEntry_DeleteChar(nes);
    }
    if (0x200 & gKeysDown) {
        nes->shoulderAction = 1;
        nes->selectedButton = 1;
        NameEntry_MoveNameCursor(nes);
    }
    if (0x100 & gKeysDown) {
        nes->shoulderAction = 2;
        nes->selectedButton = 2;
        NameEntry_MoveNameCursor(nes);
    }

    NameEntry_RenderButtonSelector(nes);
    NameEntry_RenderHeadline(nes);
    NameEntry_RenderNameFrame(nes);
    NameEntry_RenderOkButton(nes);
    NameEntry_RenderNameSlots(nes);
    NameEntry_RenderArrowButtons(nes);
    NameEntry_RenderNameChars(nes);

    if (1 & gKeysDown) {
        s16 unkE;
        m4aSongNumStart(SFX_SELECT);
        unkE = (s16)nes->selectedButton;
        switch (unkE) {
            case 0:
                count = 0;
                for (j = 0; j < nes->nameLength; j++) {
                    SpriteInstance *s = &nes->nameCharSprites[j];
                    if ((s->variant == 0x4D) && (s->animId == 0x404)) {
                        count++;
                    }
                }
                if ((nes->nameLength != 0) && (count < nes->nameLength)) {
                    gRunningTask->entryFn = NameEntry_TaskCommitName;
                    return;
                }
                break;
            case 1:
                if (nes->nameCursor != 0) {
                    nes->nameCursor--;
                } else {
                    nes->nameCursor = 0;
                }
                break;
            case 2:
                if (nes->nameCursor == nes->nameLength) {
                    nes->nameCursor = nes->nameLength;
                } else {
                    nes->nameCursor++;
                }
                break;
        }
    }

    if (0xF0 & gKeysAutoRepeat) {
        m4aSongNumStart(SFX_DPAD_SELECT);
        if (0x40 & gKeysAutoRepeat) {
            if ((s16)nes->selectedButton == 2) {
                nes->selectedButton = 0;
            } else {
                nes->selectedButton++;
            }
        }
        if (0x80 & gKeysAutoRepeat) {
            if ((s16)nes->selectedButton == 0) {
                nes->selectedButton = 2;
            } else {
                nes->selectedButton--;
            }
        }
        if (0x20 & gKeysAutoRepeat) {
            cellFound = 0;
            nes->cursorX = 0xBA;
            if (nes->buttonRowSide == 0) {
                if (nes->cursorY == 0x34) {
                    if ((s16)nes->gridScrollY == 0) {
                        nes->cursorY = 0x84;
                        nes->gridScrollY = 0x100;
                    } else {
                        nes->gridScrollY -= 0x10;
                    }
                } else {
                    nes->cursorY -= 0x10;
                }
            }
            while (cellFound == 0) {
                col = ((s32)(nes->cursorY - 0x34) >> 4) + (nes->gridScrollY >> 4);
                row = (u8)((s32)(nes->cursorX - 0x1A) >> 4);
                for (i = 0; i < 14; i++) {
                    if ((kNameEntryBlockedCells[i][0] == row) && (kNameEntryBlockedCells[i][1] == col)) {
                        break;
                    }
                }
                if (i == 0xE) {
                    cellFound = 1;
                } else {
                    cellFound = 0;
                    nes->cursorX -= 0x10;
                }
            }
            nes->onButtonRow = 0;
            gRunningTask->entryFn = NameEntry_TaskCharGrid;
            return;
        }
        if (0x10 & gKeysAutoRepeat) {
            cellFound = 0;
            nes->cursorX = 0x1A;
            if (nes->buttonRowSide == 1) {
                if (nes->cursorY == 0x84) {
                    if ((s16)nes->gridScrollY == 0x100) {
                        nes->cursorY = 0x34;
                        nes->gridScrollY = 0;
                    } else {
                        nes->gridScrollY += 0x10;
                    }
                } else {
                    nes->cursorY += 0x10;
                }
            }
            while (cellFound == 0) {
                col = ((s32)(nes->cursorY - 0x34) >> 4) + (nes->gridScrollY >> 4);
                row = (u8)((s32)(nes->cursorX - 0x1A) >> 4);
                for (i = 0; i < 14; i++) {
                    if ((kNameEntryBlockedCells[i][0] == row) && (kNameEntryBlockedCells[i][1] == col)) {
                        break;
                    }
                }
                if (i == 0xE) {
                    cellFound = 1;
                } else {
                    cellFound = 0;
                    nes->cursorX += 0x10;
                }
            }
            nes->onButtonRow = 0;
            gRunningTask->entryFn = NameEntry_TaskCharGrid;
            return;
        }
        nes->shoulderAction = (u8)nes->selectedButton;
    }
}

void NameEntry_TaskCommitName(void)
{
    NameEntryUi *nes = TASK_PAYLOAD(gRunningTask);
    u8 i;

    NameEntry_UpdateWindowEdges(nes);
    NameEntry_ScrollBackgrounds(nes);
    NameEntry_RenderHeadline(nes);
    NameEntry_RenderNameFrame(nes);
    NameEntry_RenderOkButton(nes);
    NameEntry_RenderArrowButtons(nes);
    NameEntry_RenderNameChars(nes);

    for (i = 0; i < nes->nameLength; i++) {
        SpriteInstance *s = &nes->nameCharSprites[i];
        ACTIVE_SAVE_PTR->profileName[i] = s->variant;
        if (s->animId != kNameEntryCharTile.animId) {
            ACTIVE_SAVE_PTR->profileName[i] += 0x100;
        }
    }
    for (i = nes->nameLength; i < 6; i++) {
        ACTIVE_SAVE_PTR->profileName[i] |= 0xFFFF;
    }
    gRunningTask->entryFn = NameEntry_TaskSlideOut;
}

// (95%+) https://decomp.me/scratch/bOETy
void NameEntry_TaskCharGrid(void)
{
    NameEntryUi *nes = TASK_PAYLOAD(gRunningTask);
    volatile s32 randomSeed;
    s32 shoulderBits;
    s32 moveResult;
    s16 spinCount;
    s32 bothShouldersHeld;
    u8 cellValue;

    randomSeed = LCG_NEXT_U32();
    for (spinCount = (randomSeed & 0xF); spinCount != 0; spinCount--) {
        randomSeed = LCG_NEXT_U32();
    }
    gRngState = randomSeed;
    if (2 & gKeysDown) {
        m4aSongNumStart(SFX_ABORT);
        NameEntry_DeleteChar(nes);
    }
    NameEntry_UpdateWindowEdges(nes);
    NameEntry_ScrollBackgrounds(nes);
    NameEntry_RenderHeadline(nes);
    NameEntry_RenderNameFrame(nes);
    NameEntry_RenderOkButton(nes);
    NameEntry_RenderNameSlots(nes);
    NameEntry_RenderArrowButtons(nes);
    NameEntry_RenderNameChars(nes);
    NameEntry_RenderScrollArrows(nes);

    bothShouldersHeld = 0;
    if ((0x300 & gHeldKeys) == 0x300) {
        bothShouldersHeld = 1;
    }
    if (0xF0 & gKeysAutoRepeat) {
        if (bothShouldersHeld != 0) {
            moveResult = NameEntry_JumpGridCursor(nes);
        } else {
            m4aSongNumStart(SFX_DPAD_SELECT);
            moveResult = NameEntry_MoveGridCursor(nes);
        }
        if (moveResult == 1) {
            return;
        }
    }

    {
        u8 idx = (((s32)(nes->cursorY - 0x34) >> 4) + (nes->gridScrollY >> 4));
        nes->selectedChar = kNameEntryColumnBaseChars[idx] + ((s32)(nes->cursorX - 0x1A) >> 4);
    }
    if (0x200 & gKeysDown) {
        nes->shoulderAction = 1;
        NameEntry_MoveNameCursor(nes);
    }
    if (0x100 & gKeysDown) {
        nes->shoulderAction = 2;
        NameEntry_MoveNameCursor(nes);
    }
    NameEntry_RenderGridCursor(nes);
    NameEntry_RenderCursorGlow(nes);
    NameEntry_PulseCursor(nes);

    if ((1 & gKeysDown) && ((u32)nes->nameCursor <= 6U)) {
        m4aSongNumStart(SFX_SELECT);
        cellValue = nes->selectedChar;
        if (cellValue == 0xA) {
            NameEntry_ApplyModifierKey(nes);
        } else if (cellValue == 0x15) {
            NameEntry_ApplyAltModifierKey(nes);
        } else if ((u32)nes->nameCursor <= 5U) {
            NameEntry_AppendChar(nes);
        }
    }
    shoulderBits = 0x300 & gHeldKeys;
    if ((shoulderBits != 0x300) && (shoulderBits != 0)) {
        NameEntry_RenderButtonSelector(nes);
    }
    if (8 & gKeysDown) {
        m4aSongNumStart(SFX_SELECT);
        nes->shoulderAction = 0;
        nes->selectedButton = 0;
        gRunningTask->entryFn = NameEntry_TaskButtonRow;
    }
}

void NameEntry_AppendChar(NameEntryUi *nes)
{
    u8 unusedChar;
    u8 unusedCursor;
    SpriteInstance *s;

    s = &nes->nameCharSprites[nes->nameCursor];
    nes->nameCursor += 1;
    if (nes->nameCursor > 6U) {
        nes->nameCursor = 6;
    }

    if ((u32)nes->nameCursor > (u32)nes->nameLength) {
        nes->nameLength += 1;
        if (nes->nameLength > 6U) {
            nes->nameLength = 6;
        }
    }
    s->animId = kNameEntryCharTile.animId;
    s->variant = kNameEntryCharTile.variant + nes->selectedChar;
}

void NameEntry_DeleteChar(NameEntryUi *nes)
{
    SpriteInstance *s;
    u8 i;
    SpriteInstance *s2;

    nes->blinkTimer = 0;

    if (nes->nameCursor != nes->nameLength) {
        for (i = nes->nameCursor; i < nes->nameLength; i++) {
            s = &nes->nameCharSprites[i];
            s2 = &nes->nameCharSprites[i + 1];
            s->animId = s2->animId;
            s->variant = s2->variant;
            SpriteAnim_Step(s);
        }
    }

    if (nes->nameCursor == nes->nameLength) {
        if (--nes->nameCursor > 6U) {
            nes->nameCursor = 0;
        }
    }

    if (--nes->nameLength > 6U) {
        nes->nameLength = 0;
    }
}

void NameEntry_ApplyModifierKey(NameEntryUi *nes)
{
    s32 modifierKind = 0;
    u16 charIndex = nes->nameCharSprites[nes->nameCursor - 1].variant - kNameEntryCharTile.variant;

    if (nes->nameCursor != 0) {
        if (((u32)(u16)(charIndex - 0xA) <= 5U) && (nes->nameCharSprites[nes->nameCursor - 1].animId == kNameEntryCharTile.animId)) {
            nes->selectedChar = charIndex - 0x19;
            modifierKind = 1;
        } else if ((u32)(u16)(charIndex - 0x16) <= 4U) {
            nes->selectedChar = charIndex - 0x1F;
            modifierKind = 1;
        } else if ((u32)(u16)(charIndex - 0x21) <= 3U) {
            nes->selectedChar = charIndex - 0x25;
            modifierKind = 1;
        } else {
            if (charIndex == 0x25) {
                nes->selectedChar = 0;
                modifierKind = 2;
            } else if ((u32)(u16)(charIndex - 0x37) <= 4U) {
                nes->selectedChar = charIndex - 0x36;
                modifierKind = 2;
            } else if (((u32)(u16)(charIndex - 6) <= 4U) && (nes->nameCharSprites[nes->nameCursor - 1].animId == kNameEntryAltCharTile.animId)) {
                nes->selectedChar = charIndex - 5;
                modifierKind = 2;
            } else if (charIndex == 2) {
                nes->selectedChar = 0xB;
                modifierKind = 2;
            }
        }
        if (modifierKind == 1) {
            nes->nameCharSprites[nes->nameCursor - 1].variant = nes->selectedChar;
        } else if (modifierKind == 2) {
            nes->nameCharSprites[nes->nameCursor - 1].animId = kNameEntryAltCharTile.animId;
            nes->nameCharSprites[nes->nameCursor - 1].variant = kNameEntryAltCharTile.variant + nes->selectedChar;
        }
    }
}

// TODO: Fake-match
void NameEntry_ApplyAltModifierKey(NameEntryUi *nes)
{
    s8 modifierApplied = 0;
    u16 delta = nes->nameCharSprites[nes->nameCursor - 1].variant - kNameEntryCharTile.variant;

    if (nes->nameCursor != 0) {
        if ((u32)(u16)(delta - 0x37) <= 4U) {
            nes->selectedChar = delta - 0x31;
            goto lbl; // Remove goto!
        } else if (((u32)(u16)(delta - 1) <= 4U) && (nes->nameCharSprites[nes->nameCursor - 1].animId == kNameEntryAltCharTile.animId)) {
            nes->selectedChar = delta + 5;
            modifierApplied = 1;
        }
        if (modifierApplied) {
        lbl:
            nes->nameCharSprites[nes->nameCursor - 1].animId = kNameEntryAltCharTile.animId;
            nes->nameCharSprites[nes->nameCursor - 1].variant = kNameEntryAltCharTile.variant + nes->selectedChar;
        }
    }
}

u32 NameEntry_MoveGridCursor(NameEntryUi *nes)
{
    s32 cursorXValue;
    s32 cellsExhausted;
    u8 rowFlag;
    u8 gridRow;
    u8 gridCol;
    u8 cellIndex;

    if (0x40 & gKeysAutoRepeat) {
        NameEntry_StepGridColumn(nes, 0);
        goto block_32;
    }
    if (0x80 & gKeysAutoRepeat) {
        NameEntry_StepGridColumn(nes, 1);
        goto block_32;
    }
    if (0x20 & gKeysAutoRepeat) {
    loop_5:
        cursorXValue = nes->cursorX;
        if (cursorXValue == 0x1A) {
            rowFlag = nes->onButtonRow;
            if (rowFlag == 0) {
                nes->onButtonRow = 1;
                nes->buttonRowSide = rowFlag;
                goto block_22;
            }
            goto block_9;
        }
        nes->onButtonRow = 0;
        nes->cursorX = cursorXValue - 0x10;
    block_9:
        gridCol = ((s32)(nes->cursorY - 0x34) >> 4) + (nes->gridScrollY >> 4);
        gridRow = (u8)((s32)(nes->cursorX - 0x1A) >> 4);
        cellIndex = 0;
        if ((kNameEntryBlockedCells[0][0] != gridRow) || (kNameEntryBlockedCells[0][1] != gridCol)) {
        loop_11:
            cellIndex += 1;
            if ((u32)cellIndex <= 0xDU) {
                if ((kNameEntryBlockedCells[cellIndex][0] != gridRow) || (kNameEntryBlockedCells[cellIndex][1] != gridCol)) {
                    goto loop_11;
                }
            }
        }
        cellsExhausted = 0;
        if (cellIndex == 0xE) {
            cellsExhausted = 1;
        }
        if (cellsExhausted == 0) {
            goto loop_5;
        }
        goto block_32;
    }
    if (0x10 & gKeysAutoRepeat) {
    loop_19:
        cursorXValue = nes->cursorX;
        if (cursorXValue == 0xBA) {
            if (nes->onButtonRow == 0) {
                nes->onButtonRow = 1;
                nes->buttonRowSide = 1;
            block_22:
                gRunningTask->entryFn = NameEntry_TaskButtonRow;
                return 1U;
            }
            goto block_24;
        }
        nes->onButtonRow = 0;
        nes->cursorX = cursorXValue + 0x10;
    block_24:
        gridCol = ((s32)(nes->cursorY - 0x34) >> 4) + (nes->gridScrollY >> 4);
        gridRow = (u8)((s32)(nes->cursorX - 0x1A) >> 4);
        cellIndex = 0;
        if ((kNameEntryBlockedCells[0][0] != gridRow) || (kNameEntryBlockedCells[0][1] != gridCol)) {
        loop_26:
            cellIndex += 1;
            if ((u32)cellIndex <= 0xDU) {
                if ((kNameEntryBlockedCells[cellIndex][0] != gridRow) || (kNameEntryBlockedCells[cellIndex][1] != gridCol)) {
                    goto loop_26;
                }
            }
        }
        cellsExhausted = 0;
        if (cellIndex == 0xE) {
            cellsExhausted = 1;
        }
        if (cellsExhausted != 0) {
            goto block_32;
        }
        goto loop_19;
    }
block_32:
    return 0U;
}

u32 NameEntry_JumpGridCursor(NameEntryUi *nes)
{
    s32 cursorXValue;
    s32 settled;
    u8 gridCol;
    u8 gridRow;
    u8 cellIndex;

    settled = 0;
    if (0x40 & gKeysAutoRepeat) {
        nes->gridScrollY -= 0x60;
        if (nes->gridScrollY <= 0) {
            nes->cursorY = 0x34;
            nes->gridScrollY = 0;
        }
        gridCol = ((s32)(nes->cursorY - 0x34) >> 4) + (nes->gridScrollY >> 4);
        gridRow = (u8)((s32)(nes->cursorX - 0x1A) >> 4);
        for (cellIndex = 0; cellIndex < 14; cellIndex++) {
            if ((kNameEntryBlockedCells[cellIndex][0] == gridRow) && (kNameEntryBlockedCells[cellIndex][1] == gridCol)) {
                break;
            }
        }
        if (cellIndex != 0xE) {
            NameEntry_StepGridColumn(nes, 1);
        }
    } else if (0x80 & gKeysAutoRepeat) {
        nes->gridScrollY += 0x60;
        {
            s32 scrollY = nes->gridScrollY;
            s32 max = 0x100;
            if (scrollY >= max) {
                nes->cursorY = 0x84;
                nes->gridScrollY = max;
            }
        }
        gridCol = ((s32)(nes->cursorY - 0x34) >> 4) + (nes->gridScrollY >> 4);
        gridRow = (u8)((s32)(nes->cursorX - 0x1A) >> 4);
        for (cellIndex = 0; cellIndex < 14; cellIndex++) {
            if ((kNameEntryBlockedCells[cellIndex][0] == gridRow) && (kNameEntryBlockedCells[cellIndex][1] == gridCol)) {
                break;
            }
        }
        if (cellIndex != 0xE) {
            NameEntry_StepGridColumn(nes, 0);
        }
    } else if (0x20 & gKeysAutoRepeat) {
        nes->cursorX = 0x1A;
        do {
            gridCol = ((s32)(nes->cursorY - 0x34) >> 4) + (nes->gridScrollY >> 4);
            cursorXValue = nes->cursorX;
            gridRow = (u8)((s32)(cursorXValue - 0x1A) >> 4);
            for (cellIndex = 0; cellIndex < 14; cellIndex++) {
                if ((kNameEntryBlockedCells[cellIndex][0] == gridRow) && (kNameEntryBlockedCells[cellIndex][1] == gridCol)) {
                    break;
                }
            }
            if (cellIndex != 0xE) {
                nes->cursorX = cursorXValue + 0x10;
            } else {
                settled = 1;
            }
        } while (settled == 0);
    } else if (0x10 & gKeysAutoRepeat) {
        nes->cursorX = 0xBA;
        do {
            gridCol = ((s32)(nes->cursorY - 0x34) >> 4) + (nes->gridScrollY >> 4);
            cursorXValue = nes->cursorX;
            gridRow = (u8)((s32)(cursorXValue - 0x1A) >> 4);
            for (cellIndex = 0; cellIndex < 14; cellIndex++) {
                if ((kNameEntryBlockedCells[cellIndex][0] == gridRow) && (kNameEntryBlockedCells[cellIndex][1] == gridCol)) {
                    break;
                }
            }
            if (cellIndex != 0xE) {
                nes->cursorX = cursorXValue - 0x10;
            } else {
                settled = 1;
            }
        } while (settled == 0);
    }
    return 0U;
}

void NameEntry_StepGridColumn(NameEntryUi *nes, u8 direction)
{
    s32 landed = 0;
    u8 gridRow;
    u8 gridCol;
    u8 cellIndex;
#ifndef NON_MATCHING
    // TODO: Fake-match
    register const u16 (*tbl1)[2] asm("r6") = kNameEntryBlockedCells;
    register s32 c1 asm("ip") = 0x100;
    const u16 (*tbl2)[2] = tbl1;
    register s32 c2 asm("r9") = c1;

    while (landed == 0) {
        if (direction == 0) {
            if (nes->cursorY == 0x34) {
                if (nes->gridScrollY == 0) {
                    nes->cursorY = 0x84;
                    nes->gridScrollY = c1;
                } else {
                    nes->gridScrollY -= 0x10;
                }
            } else {
                nes->cursorY -= 0x10;
            }
        } else {
            if (nes->cursorY == 0x84) {
                s32 scrollY = nes->gridScrollY;
                if (scrollY == c2) {
                    nes->cursorY = 0x34;
                    nes->gridScrollY = 0;
                } else {
                    nes->gridScrollY += 0x10;
                }
            } else {
                nes->cursorY += 0x10;
            }
        }
        gridCol = ((s32)(nes->cursorY - 0x34) >> 4) + (nes->gridScrollY >> 4);
        gridRow = (u8)((s32)(nes->cursorX - 0x1A) >> 4);
        cellIndex = 0;
        if ((tbl2[0][0] != gridRow) || (tbl1[0][1] != gridCol)) {
        loop_15:
            cellIndex += 1;
            if ((u32)cellIndex <= 0xDU) {
                if (*tbl2[cellIndex] != gridRow) {
                    goto loop_15;
                } else {
                    register u32 p asm("r0") = (u32)tbl1 + 2;
                    if (*(const u16 *)((cellIndex << 2) + p) != gridCol) {
                        goto loop_15;
                    }
                }
            }
        }
        landed = 0;
        if (cellIndex == 0xE) {
            landed = 1;
        }
    }
#else
    while (landed == 0) {
        if (direction == 0) {
            if (nes->cursorY == 0x34) {
                if (nes->gridScrollY == 0) {
                    nes->cursorY = 0x84;
                    nes->gridScrollY = 0x100;
                } else {
                    nes->gridScrollY -= 0x10;
                }
            } else {
                nes->cursorY -= 0x10;
            }
        } else {
            if (nes->cursorY == 0x84) {
                s32 scrollY = nes->gridScrollY;
                if (scrollY == 0x100) {
                    nes->cursorY = 0x34;
                    nes->gridScrollY = 0;
                } else {
                    nes->gridScrollY += 0x10;
                }
            } else {
                nes->cursorY += 0x10;
            }
        }
        gridCol = ((s32)(nes->cursorY - 0x34) >> 4) + (nes->gridScrollY >> 4);
        gridRow = (u8)((s32)(nes->cursorX - 0x1A) >> 4);
        cellIndex = 0;
        if ((kNameEntryBlockedCells[0][0] != gridRow) || (kNameEntryBlockedCells[0][1] != gridCol)) {
        loop_15:
            cellIndex += 1;
            if ((u32)cellIndex <= 0xDU) {
                if ((*kNameEntryBlockedCells[cellIndex] != gridRow) || (kNameEntryBlockedCells[cellIndex][1] != gridCol)) {
                    goto loop_15;
                }
            }
        }
        landed = 0;
        if (cellIndex == 0xE) {
            landed = 1;
        }
    }
#endif
}

void NameEntry_UpdateWindowEdges(NameEntryUi *nes)
{
    u8 bottomLineBase;
    u32 shapeOffset;
    u8 topLine;
    u8 bottomLine;
    u8 i;
    u16 edgeLeft;
    u16 edgeRight;
    winreg_t *ptr;
    u32 tbl;
    u32 zero;
    u32 two;
    u32 unkC = (u16)nes->windowExtent >> 8;

    gCoreFlags |= SYS_FLAG_HBLANK_BUFFER_COPY;

    topLine = (u8)((s32)nes->qWindowY >> 8);
    bottomLine = topLine + unkC;
    bottomLineBase = (u8)(bottomLine + 0xE8);
    shapeOffset = (u32)(nes->windowOffsetX << 8) >> 0x10;
    gHBlankDmaDest = (void *)&REG_WIN0H;
    gHBlankDmaBytes = sizeof(winreg_t);
    ptr = gHBlankScrollFront;
    i = 0;
#ifndef NON_MATCHING
    tbl = (u32)kNameEntryWindowEdges;
    zero = i;
    two = 2;
    for (; i < DISPLAY_HEIGHT; i++) {
        if ((i >= topLine) && ((s32)i < (s32)(topLine + 0xC))) {
            u32 off = (i - topLine) * 4;
            u32 a = *(u16 *)(zero + off + tbl);
            u32 b;
            edgeLeft = shapeOffset + a;
            b = *(u16 *)(off + two + tbl);
            edgeRight = shapeOffset + b;
        } else if (((s32)i >= (s32)(bottomLine - 12)) && (i < bottomLine)) {
            u32 off = (i - bottomLineBase) * 4;
            u32 a = *(u16 *)(zero + off + tbl);
            u32 b;
            edgeLeft = shapeOffset + a;
            b = *(u16 *)(off + two + tbl);
            edgeRight = shapeOffset + b;
        } else {
            edgeLeft = (shapeOffset + 30);
            edgeRight = (shapeOffset + 0xD3);
        }
        *ptr = (s16)(edgeRight + (edgeLeft << 8));
        ptr += 1;
    }
#else
    (void)tbl;
    (void)zero;
    (void)two;
    for (; i < DISPLAY_HEIGHT; i++) {
        if ((i >= topLine) && ((s32)i < (s32)(topLine + 0xC))) {
            u32 idx = i - topLine;
            edgeLeft = shapeOffset + kNameEntryWindowEdges[idx][0];
            edgeRight = shapeOffset + kNameEntryWindowEdges[idx][1];
        } else if (((s32)i >= (s32)(bottomLine - 12)) && (i < bottomLine)) {
            u32 idx = i - bottomLineBase;
            edgeLeft = shapeOffset + kNameEntryWindowEdges[idx][0];
            edgeRight = shapeOffset + kNameEntryWindowEdges[idx][1];
        } else {
            edgeLeft = (shapeOffset + 30);
            edgeRight = (shapeOffset + 0xD3);
        }
        *ptr = (s16)(edgeRight + (edgeLeft << 8));
        ptr += 1;
    }
#endif
}

void NameEntry_ScrollBackgrounds(NameEntryUi *nes)
{
    nes->qBgDriftX -= Q(1);
    nes->qBgDriftY += Q(1);
    gBgScrollShadow[0][0] = -I(nes->qBgDriftX);
    gBgScrollShadow[0][1] = -I(nes->qBgDriftY);
    gBgScrollShadow[1][0] = nes->gridScrollX + 0x16;
    gBgScrollShadow[1][1] = nes->gridScrollY + 0x24;
}

s32 NameEntry_SlideWindow(NameEntryUi *nes, u8 closing)
{
    u8 doneCount = 0;
    s32 shift = 11;

    if (closing == 0) {
        if (nes->windowExtent < 0x6C00) {
            nes->windowExtent += Q(16);
            if (nes->windowExtent >= 0x6C00) {
                nes->windowExtent = 0x6C00;
            }
        } else {
            doneCount = 1;
        }

        if (nes->qWindowY > 0x2A00) {
            nes->qWindowY -= (1 << shift);
            if (nes->qWindowY < 0x2A00) {
                nes->qWindowY = 0x2A00;
            }
        } else {
            doneCount += 1;
        }
    } else {
        if (nes->windowExtent != 0) {
            nes->windowExtent -= Q(16);
            if (nes->windowExtent >= 0x6C00) {
                nes->windowExtent = 0;
            }
        } else {
            doneCount = 1;
        }

        if (nes->qWindowY < 0x6000) {
            nes->qWindowY += (1 << shift);
            if (nes->qWindowY > 0x6000) {
                nes->qWindowY = 0x6000;
            }
        } else {
            doneCount += 1;
        }
    }
    if (doneCount != 2) {
        return 0;
    }
    return 1;
}

void NameEntry_RenderCursorGlow(NameEntryUi *nes)
{
    SpriteAffineParams *tf = &nes->cursorTransform;
    SpriteInstance *s = &nes->cursorSprites[1];

    s->x = (s16)nes->cursorX;
    s->y = (s16)nes->cursorY;
    s->frameFlags = 0xE1;
    tf->rotation = 0;
    tf->qScaleX = nes->qCursorScaleX;
    tf->qScaleY = nes->qCursorScaleY;
    tf->x = s->x;
    tf->y = s->y;
    SpriteXform_Apply(s, tf);
    SpriteDraw_Emit(s);
}

void NameEntry_RenderButtonSelector(NameEntryUi *nes)
{
    u8 unusedOffsets[2];
    SpriteInstance *s = NULL;
    s32 selectorY;
    u8 buttonIndex = nes->shoulderAction;

    unusedOffsets[0] = 0;
    unusedOffsets[1] = (u8)(unusedOffsets[1] + 0xF);

    s = &nes->selectorSprite;
    s->x = I(nes->qSelectorX) - 1;
    switch (buttonIndex) { /* irregular */
        case 0:
            selectorY = (s32)nes->qSelectorY >> 8;
            s->y = (s16)selectorY;
            break;
        case 1:
            selectorY = ((s32)nes->qSelectorY >> 8) - 0xF;
            s->y = (s16)selectorY;
            break;
        case 2:
            selectorY = ((s32)nes->qSelectorY >> 8) - 0x1E;
            s->y = (s16)selectorY;
            break;
    }
    SpriteDraw_Emit(s);
}

void NameEntry_RenderNameSlots(NameEntryUi *nes)
{
    SpriteInstance *s;
    u16 unusedValue;
    u8 i;

    for (i = 0; i < 6; i++) {
        s = &nes->nameSlotSprite;
        s->x = I(nes->qNameX) + (i * 8) + (i * 4);
        s->y = I(nes->qNameY);

        if (i == nes->nameCursor) {
            if ((u32)nes->blinkTimer < 40) {
                SpriteDraw_Emit(s);
            }
        } else if (i > (u32)nes->nameCursor) {
            SpriteDraw_Emit(s);
        }
    }

    if (++nes->blinkTimer >= 60) {
        nes->blinkTimer = 0;
    }
}

void NameEntry_RenderScrollArrows(NameEntryUi *nes)
{
    SpriteInstance *s;
    s32 drewDown;

    drewDown = 0;
    s = &nes->scrollArrowSprite;
    if ((s32)(s16)nes->gridScrollY <= 0xF0) {
        s->x = (s16)((s32)nes->qScrollArrowX >> 8);
        s->y = ((s32)nes->qScrollArrowY >> 8) + 0x6C;
        s->frameFlags |= 0x800;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
        drewDown = 1;
    }
    if ((s32)(s16)nes->gridScrollY > 0) {
        s->x = (s16)((s32)nes->qScrollArrowX >> 8);
        s->y = (s16)((s32)nes->qScrollArrowY >> 8);
        s->frameFlags &= 0xFFFFF7FF;
        if (drewDown == 0) {
            SpriteAnim_Step(s);
        }
        SpriteDraw_Emit(s);
    }
}

void NameEntry_TaskSlideOut(void)
{
    u8 slideDone = 0;
    NameEntryUi *nes = TASK_PAYLOAD(gRunningTask);
    NameEntry_UpdateWindowEdges(nes);
    NameEntry_ScrollBackgrounds(nes);

    if (NameEntry_SlideWindow(nes, 1) == 1) {
        slideDone = 1;
    }

    NameEntry_RenderHeadline(nes);
    NameEntry_RenderNameFrame(nes);
    NameEntry_RenderOkButton(nes);
    NameEntry_RenderArrowButtons(nes);
    NameEntry_RenderNameChars(nes);

    gWindowRegs[2] = nes->qWindowY + (nes->qWindowY >> 8) + ((u16)nes->windowExtent >> 8);

    if (slideDone != 0) {
        gRunningTask->entryFn = NameEntry_TaskExit;
    }
}

u32 NameEntry_SlideHeadline(NameEntryUi *nes)
{
    s32 stage = nes->slideStage;

    nes->qHeadlineX += kNameEntryHeadlineSlideSpeeds[nes->slideStage];

    if ((stage == 0) && (nes->qHeadlineX >= Q(10))) {
        nes->slideStage += 1;
    } else if ((stage == 1) && ((s32)nes->qHeadlineX <= -Q(10))) {
        nes->slideStage += 1;
    } else if ((stage == 2) && ((s32)nes->qHeadlineX > 0)) {
        nes->qHeadlineX = 0;
        return 1U;
    }
    return 0U;
}

void NameEntry_MoveNameCursor(NameEntryUi *nes)
{
    if (nes->shoulderAction == 1) {
        if (nes->nameCursor == 0) {
            nes->nameCursor = 0;
        } else {
            nes->nameCursor -= 1;
        }
    } else if (nes->shoulderAction == 2) {
        if (nes->nameCursor == nes->nameLength) {
            nes->nameCursor = nes->nameLength;
        } else {
            nes->nameCursor += 1;
        }
    }
}

void NameEntry_RenderHeadline(NameEntryUi *nes)
{
    SpriteInstance *s = &nes->headlineSprite;
    s->x = (s16)((s32)nes->qHeadlineX >> 8);
    s->y = (s16)((s32)nes->qHeadlineY >> 8);
    SpriteDraw_Emit(s);
}

void NameEntry_RenderNameFrame(NameEntryUi *nes)
{
    SpriteInstance *s = &nes->nameFrameSprite;
    s->x = (s16)((s32)nes->qNameFrameX >> 8);
    s->y = (s16)((s32)nes->qNameFrameY >> 8);
    SpriteDraw_Emit(s);
}

void NameEntry_RenderOkButton(NameEntryUi *nes)
{
    SpriteInstance *s = &nes->okButtonSprite;
    s->x = (s16)((s32)nes->qOkButtonX >> 8);
    s->y = (s16)((s32)nes->qOkButtonY >> 8);
    SpriteDraw_Emit(s);
}

void NameEntry_RenderGridCursor(NameEntryUi *nes)
{
    SpriteInstance *s;

    s = &nes->cursorSprites[0];
    s->x = nes->cursorX;
    s->y = nes->cursorY;
    SpriteDraw_Emit(s);
    s = &nes->selectedCharSprite;
    s->x = nes->cursorX;
    s->y = nes->cursorY;
    s->variant = kNameEntryCharTile.variant + nes->selectedChar;
    s->lastVariantId = -1;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void NameEntry_RenderArrowButtons(NameEntryUi *nes)
{
    SpriteInstance *s = &nes->arrowButtonSprite;
    s->x = I(nes->qArrowButtonsX);
    s->y = I(nes->qArrowButtonsY) - 15;
    s->frameFlags |= 0x400;
    SpriteDraw_Emit(s);
    s->x = I(nes->qArrowButtonsX);
    s->y = I(nes->qArrowButtonsY) - 30;
    s->frameFlags &= ~0x400;
    SpriteDraw_Emit(s);
}

void NameEntry_RenderNameChars(NameEntryUi *nes)
{
    SpriteInstance *s;
    u8 i;

    for (i = 0; i < nes->nameLength; i++) {
        s = &nes->nameCharSprites[i];
        s->x = I(nes->qNameX) + (i * 8) + (i * 4);
        s->y = I(nes->qNameY) - 1;
        s->lastVariantId = -1;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void NameEntry_OnDestroy(TaskNode *t) { }
