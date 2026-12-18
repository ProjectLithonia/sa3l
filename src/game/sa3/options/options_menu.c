#include "global.h"
#include "core.h"
#include "flags.h"
#include "lib/m4a/m4a.h"
#include "game/save.h"
#include "game/sa3/stage/stage.h"
#include "stage_entry.h" // SaveGame_WriteIfChanged
#include "palette_filter.h"
#include "constants/songs.h"
#include "constants/tilemaps.h"

typedef struct {
    /* 0x000 */ u8 langId;
    /* 0x000 */ u8 entryMode;
    /* 0x000 */ u8 titleWobblePhase;
    /* 0x003 */ u8 pendingAction;
    /* 0x004 */ u8 playerNameLength;
    /* 0x005 */ u8 eraseRequested;
    /* 0x006 */ u8 itemPanelOpen;
    /* 0x007 */ u8 pad07;
    /* 0x008 */ s16 selectedItem;
    /* 0x00A */ s16 savedValue;
    /* 0x00C */ u16 slidePhase;
    /* 0x00E */ u16 qFadeLevel;
    /* 0x010 */ u16 fadeSetupDone;
    /* 0x010 */ u16 blendRowIndex;
    /* 0x012 */ s32 itemValues[7];
    /* 0x090 */ PointS32 qPanelPos;
    /* 0x038 */ PointS32 qItemPos[8];
    /* 0x078 */ PointS32 qValuePos[3];
    /* 0x090 */ PointS32 qPlayerDataIconPos;
    /* 0x098 */ PointS32 qBgScrollPos;
    /* 0x0A0 */ PointS32 qTitlePos;
    /* 0x0A8 */ u8 *vramNext;
    /* 0x0AC */ BgLayerState bgAffine;
    /* 0x0EC */ BgLayerState bgPanel;
    /* 0x12C */ BgLayerState bgBackdrop;
    /* 0x12C */ SpriteInstance itemLabelSprites[8];
    /* 0x12C */ SpriteInstance playerDataIconSprite;
    /* 0x12C */ SpriteInstance difficultyValueSprite;
    /* 0x12C */ SpriteInstance timeLimitValueSprite;
    /* 0x12C */ SpriteInstance languageValueSprite;
    /* 0x12C */ SpriteInstance titleSprite;
    /* 0x12C */ SpriteInstance playerNameCharSprites[6];
} OptionsListScreen; /* 0x464 */

typedef bool32 (*OptionsItemHandler)(OptionsListScreen *options);

void OptionsMenu_Create(u16 entryMode);
void OptionsMenu_InitReturningState(OptionsListScreen *options);
void OptionsMenu_InitFreshState(OptionsListScreen *options);
void OptionsMenu_TaskFadeIn(void);
void OptionsMenu_TaskFadeOut(void);
void OptionsMenu_OpenSelectedItem(OptionsListScreen *options);
void OptionsMenu_InitBackgrounds(OptionsListScreen *options);
void OptionsMenu_TaskBoot(void);
void OptionsMenu_InitSprites(OptionsListScreen *options, u8 reuseVram);
void OptionsMenu_TaskInitSprites(void);
void OptionsMenu_TaskSlideInItems(void);
void OptionsMenu_TaskCloseOptions(void);
void OptionsMenu_TaskReturnToList(void);
void OptionsMenu_TaskOpenItem(void);
void OptionsMenu_TaskSelectItem(void);
void OptionsMenu_UpdateRowBlend(OptionsListScreen *options);
bool32 OptionsMenu_UpdateTitleWobble(OptionsListScreen *options);
void OptionsMenu_LaunchSubScreen(OptionsListScreen *options);
u8 OptionsMenu_SlideItemsIn(OptionsListScreen *options);
u8 OptionsMenu_CollapseItems(OptionsListScreen *options);
bool8 OptionsMenu_ReturnSelectedItem(OptionsListScreen *options);
void OptionsMenu_UpdateSelectedItemPop(OptionsListScreen *options);
s32 OptionsMenu_HandlePlayerDataItem(OptionsListScreen *options);
s32 OptionsMenu_HandleHorizontalValueItem(OptionsListScreen *options);
s32 OptionsMenu_HandleLanguageItem(OptionsListScreen *options);
s32 OptionsMenu_HandleVerticalValueItem(OptionsListScreen *options);
s32 OptionsMenu_HandleDeleteSaveItem(OptionsListScreen *options);
void OptionsMenu_TaskFadeInToList(void);
void OptionsMenu_TaskEraseSaveData(void);
void OptionsMenu_TaskRebuildAfterErase(void);
void OptionsMenu_DisplayItems(OptionsListScreen *options);
void OptionsMenu_DisplayPlayerDataIcon(OptionsListScreen *options);
void OptionsMenu_DisplayDifficultyValue(OptionsListScreen *options);
void OptionsMenu_DisplayTimeLimitValue(OptionsListScreen *options);
void OptionsMenu_DisplayLanguageValue(OptionsListScreen *options);
void OptionsMenu_TaskRunItemHandler(void);
s32 OptionsMenu_WaitForSubScreenExit(OptionsListScreen *options);
void OptionsMenu_ScrollBackground(OptionsListScreen *options);
void OptionsMenu_DisplayPlayerNameChars(OptionsListScreen *options);
void OptionsMenu_DisplayTitle(OptionsListScreen *options);
void OptionsMenu_TaskDisplayOnce(void);
void OptionsMenu_SetItemOamOrder(OptionsListScreen *options);
void OptionsMenu_OnDestroy(TaskNode *t);

extern void NameEntry_Create(u8 entryMode);
extern void TimeRecord_Create(u8 entryMode);
extern void VsRecord_Create(void);
extern void Game_StartMainMenu(s16 highlitButton, u8 entryMode);
extern void SaveGame_ResetToDefaults(u32 playerId);
extern void SaveGame_WipeFlashAndRewrite(void);

typedef void (*OptionsSubScreenOpener)(s16 timeUpValue, u8 *vramBase, void *unused, u8 *arg3);

extern const OptionsSubScreenOpener kOptionsMenuSubScreenOpeners[7];

extern const TileLoadEntryAnimFirst kOptionsMenuItemAnims[6 * 8];
extern const TileLoadEntryAnimFirst kOptionsMenuPlayerDataIconAnim;
extern const TileLoadEntryAnimFirst kDifficultySelectButtonTiles[12];
extern const TileLoadEntryAnimFirst kTimeUpSettingButtonTiles[12];
extern const TileLoadEntryAnimFirst kOptionsMenuLanguageValueAnims[6];
extern const TileLoadEntryAnimFirst kOptionsMenuTitleAnims[6];
extern const u16 kOptionsMenuItemMaxValues[10];
extern const ColorBits kOptionsMenuBackdropPalette[256];
extern const OptionsItemHandler kOptionsMenuItemHandlers[7];
extern u16 kOptionsMenuRowBlendAlpha[8][8];
// extern u16 kOptionsMenuRowBlendAlpha[8][8] = {
// BLDALPHA_BLEND(target1, target2),
//...
//}
extern s32 kNameEntryHeadlineSlideSpeeds[3];
extern const TileLoadEntryAnimFirst kNameEntryCharTile;
extern const TileLoadEntryAnimFirst kNameEntryAltCharTile;

void OptionsMenu_Create(u16 entryMode)
{
    OptionsListScreen *options;

    gDisplayControl = DISPCNT_OBJ_ON | DISPCNT_BG0_ON | DISPCNT_BG1_ON | DISPCNT_OBJ_1D_MAP | DISPCNT_MODE_1;
    options = TASK_PAYLOAD(Tasks_Spawn(OptionsMenu_TaskBoot, sizeof(OptionsListScreen), 0x100U, 0U, OptionsMenu_OnDestroy));
    options->entryMode = entryMode;

    if (entryMode == 0) {
        OptionsMenu_InitFreshState(options);
    } else {
        OptionsMenu_InitReturningState(options);
    }

    options->langId = ACTIVE_SAVE_PTR->language;
    options->eraseRequested = 0;
    options->playerNameLength = 0;
    options->fadeSetupDone = 0;
    options->itemPanelOpen = 0;
    options->pendingAction = 0;
    options->itemValues[6] = 1;
    options->itemValues[1] = ACTIVE_SAVE_PTR->difficulty;
    options->itemValues[2] = ACTIVE_SAVE_PTR->disableTimeLimit;
    options->itemValues[3] = ACTIVE_SAVE_PTR->language;
    options->vramNext = OBJ_VRAM0;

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
    OptionsMenu_InitBackgrounds(options);

    if (FLAGS_PALETTE_FILTER_OBJ & gCoreFlags) {
        PaletteFilter_UploadObjThroughMap(kOptionsMenuBackdropPalette, 0U, ARRAY_COUNT(kOptionsMenuBackdropPalette));
    } else {
        DmaCopy16(3, kOptionsMenuBackdropPalette, gObjPaletteShadow, sizeof(kOptionsMenuBackdropPalette));
        gCoreFlags |= SYS_FLAG_OBJ_PAL_DIRTY;
    }

    m4aSongNumStart(BGM_OPTIONS_COPY);
    gStageData.playerIndex = PLAYER_SLOT_A;
}

static inline void OptionsMenu_InitReturningLayout(OptionsListScreen *options)
{
    u8 i;

    for (i = 0; i < ARRAY_COUNT(options->itemValues); i++) {
        options->itemValues[i] = 0;
    }
    options->itemValues[options->selectedItem] = (u32)options->savedValue;

    for (i = 0; i < ARRAY_COUNT(options->qItemPos); i++) {
        if (i == 0) {
            options->qItemPos[0].x = -0xB400;
        } else {
            options->qItemPos[i].x = 0x2B00;
        }
        options->qItemPos[i].y = (i << 12) + 0x1D00;
    }

    options->blendRowIndex = 0;
    for (i = 0; i < ARRAY_COUNT(options->qValuePos); i++) {
        options->qValuePos[i].x = Q(165);
        options->qValuePos[i].y = Q(29);
    }
}

void OptionsMenu_InitReturningState(OptionsListScreen *options)
{
    options->selectedItem = 0;
    options->fadeSetupDone = 0;
    options->qFadeLevel = 0;
    options->slidePhase = 2;
    options->savedValue = options->entryMode - 8;
    options->titleWobblePhase = 2;

    OptionsMenu_InitReturningLayout(options);

    options->qPlayerDataIconPos.x = options->qItemPos[0].x + 0x6B00;
    options->qPlayerDataIconPos.y = 0x1D00;
    options->qTitlePos.x = 0;
    options->qTitlePos.y = 0x1000;
    options->qPanelPos.x = 0;
    options->qPanelPos.y = 0xA00;
}

void OptionsMenu_InitFreshState(OptionsListScreen *options)
{
    u8 i;

    options->selectedItem = 0;
    options->fadeSetupDone = 0;
    options->qFadeLevel = 0;
    options->slidePhase = 0;
    options->savedValue = 0;
    options->titleWobblePhase = 0;

    for (i = 0; i < ARRAY_COUNT(options->itemValues); i++) {
        options->itemValues[i] = 0;
    }

    for (i = 0; i < ARRAY_COUNT(options->qItemPos); i++) {
        options->qItemPos[i].x = 0xAC00;
        options->qItemPos[i].y = 0x1D00;
    }

    options->blendRowIndex = 0;
    for (i = 0; i < ARRAY_COUNT(options->qValuePos); i++) {
        options->qValuePos[i].x = Q(165);
        options->qValuePos[i].y = Q(29);
    }

    options->qPlayerDataIconPos.x = 0xA500;
    options->qPlayerDataIconPos.y = 0x1D00;
    options->qTitlePos.x = -0x7800;
    options->qTitlePos.y = 0x1000;
    options->qPanelPos.x = 0xDF00;
    options->qPanelPos.y = 0xA00;
}

void OptionsMenu_TaskFadeIn(void)
{
    OptionsListScreen *options = TASK_PAYLOAD(gRunningTask);
    s32 scrollX;
    void (*unusedFn)(OptionsListScreen *);

    if (options->fadeSetupDone == 0) {
        gDisplayControl |= DISPCNT_WIN0_ON;
        gWindowRegs[WINREG_WIN0H] = WIN_RANGE(0, DISPLAY_WIDTH);
        gWindowRegs[WINREG_WIN0V] = WIN_RANGE(0, DISPLAY_HEIGHT);
        gWindowRegs[WINREG_WININ] |= 0x3F;
        gWindowRegs[WINREG_WINOUT] |= 0x1F;
        gBlendRegs.fadeAmount = 0x10;
        options->qFadeLevel = 0x1000;
        options->fadeSetupDone = 1;
    }
    gBlendRegs.ctrlBits = 0x3EFF;
    OptionsMenu_UpdateRowBlend(options);
    if (options->entryMode == 0) {
        OptionsMenu_SlideItemsIn(options);
    }

    OptionsMenu_ScrollBackground(options);
    OptionsMenu_DisplayItems(options);
    OptionsMenu_DisplayTitle(options);
    OptionsMenu_DisplayPlayerDataIcon(options);
    OptionsMenu_DisplayPlayerNameChars(options);
    OptionsMenu_DisplayDifficultyValue(options);
    OptionsMenu_DisplayTimeLimitValue(options);
    OptionsMenu_DisplayLanguageValue(options);

    scrollX = I(options->qPanelPos.x);
    if (scrollX > 0x59) {
        gBgScrollShadow[1][0] = 0 - scrollX;
    }
    if (gBlendRegs.fadeAmount != 0) {
        gBlendRegs.fadeAmount = I(options->qFadeLevel);
        options->qFadeLevel -= Q(1);
    } else {
        gBlendRegs.fadeAmount = gBlendRegs.fadeAmount;
        gBlendRegs.ctrlBits = 0x3FFF;

        if (options->entryMode == 0) {
            gRunningTask->entryFn = OptionsMenu_TaskSlideInItems;
        } else {
            gRunningTask->entryFn = OptionsMenu_TaskOpenItem;
        }
    }
}

void OptionsMenu_TaskFadeOut(void)
{
    OptionsListScreen *options = TASK_PAYLOAD(gRunningTask);
    s32 unusedValue;

    if (options->fadeSetupDone != 0) {
        gDisplayControl |= DISPCNT_WIN0_ON;
        gWindowRegs[WINREG_WIN0H] = WIN_RANGE(0, DISPLAY_WIDTH);
        gWindowRegs[WINREG_WIN0V] = WIN_RANGE(0, DISPLAY_HEIGHT);
        gWindowRegs[WINREG_WININ] |= 0x3F;
        gWindowRegs[WINREG_WINOUT] |= 0x1F;
        gBlendRegs.ctrlBits = 0x3EFF;
        options->qFadeLevel = 0;
        options->fadeSetupDone = 0;
    }
    if (options->pendingAction == 0) {
        OptionsMenu_CollapseItems(options);
    }
    OptionsMenu_ScrollBackground(options);
    OptionsMenu_DisplayItems(options);
    OptionsMenu_DisplayTitle(options);
    OptionsMenu_DisplayPlayerDataIcon(options);
    OptionsMenu_DisplayPlayerNameChars(options);
    OptionsMenu_DisplayDifficultyValue(options);
    OptionsMenu_DisplayTimeLimitValue(options);
    OptionsMenu_DisplayLanguageValue(options);
    if ((u32)gBlendRegs.fadeAmount <= 0xFU) {
        gBlendRegs.fadeAmount = (u16)((u16)options->qFadeLevel >> 8);
        options->qFadeLevel += 0x100;
        return;
    }
    gBlendRegs.fadeAmount = 0x10;
    gBlendRegs.ctrlBits = 0x3FFF;
    if (options->pendingAction != 0) {
        switch (options->itemValues[options->selectedItem]) {
            case 0:
                NameEntry_Create(1);
                Tasks_Kill(gRunningTask);
                return;
            case 1:
                TimeRecord_Create(0);
                Tasks_Kill(gRunningTask);
                return;
            case 2:
                VsRecord_Create();
                Tasks_Kill(gRunningTask);
                return;
        }
    } else {
        SaveGame_WriteIfChanged();
        TASKS_DESTROY_EVERY();
        BG_UPDATE_QUEUE_STALL();
        gBgSpriteListCount = 0;
        VRAM_COPY_QUEUE_STALL();
        Game_StartMainMenu(3, 1);
    }
}

void OptionsMenu_InitBackgrounds(OptionsListScreen *options)
{
    BgLayerState *bg0, *bg1;
    gBgControlRegs[0] = BGCNT_SCREENBASE(6) | BGCNT_CHARBASE(0) | BGCNT_PRIORITY(3) | BGCNT_16COLOR | BGCNT_TXT256x256;
    gBgScrollShadow[0][0] = 0;
    gBgScrollShadow[0][1] = 0;

    bg0 = &options->bgBackdrop;
    bg0->tileGfx.dstAddr = BG_CHAR_ADDR(0);
    bg0->tileGfx.animId = 0;
    bg0->vramMap = BG_SCREEN_ADDR(6);
    bg0 = &options->bgBackdrop;
    bg0->reserved18 = 0;
    bg0->reserved1A = 0;
    bg0->mapAssetId = TILEMAP_OPTIONS_BG0;
    bg0->srcTileX = 0;
    bg0->srcTileY = 0;
    bg0->destTileX = 0;
    bg0->destTileY = 0;
    bg0->viewTilesX = 256 / 8;
    bg0->viewTilesY = 256 / 8;
    bg0->paletteOffset = 0;
    bg0->flags = BGLAYER_FLAGS_SLOT(0);
    BgLayer_RenderTilemap(bg0);

    gBgControlRegs[1] = BGCNT_TXT512x256 | BGCNT_SCREENBASE(30) | BGCNT_CHARBASE(1) | BGCNT_PRIORITY(2);
    gBgScrollShadow[1][0] = -I(options->qPanelPos.x);
    gBgScrollShadow[1][1] = -I(options->qPanelPos.y);
    bg1 = &options->bgPanel;
    bg1->tileGfx.dstAddr = BG_CHAR_ADDR(1);
    bg1->tileGfx.animId = 0;
    bg1->vramMap = BG_SCREEN_ADDR(30);
    bg1->reserved18 = 0;
    bg1->reserved1A = 0;
    bg1->mapAssetId = TILEMAP_OPTIONS_BG1;
    bg1->srcTileX = 0;
    bg1->srcTileY = 0;
    bg1->destTileX = 0;
    bg1->destTileY = 0;
    bg1->viewTilesX = DISPLAY_WIDTH / 8;
    bg1->viewTilesY = DISPLAY_HEIGHT / 8;
    bg1->paletteOffset = 0;
    bg1->flags = BGLAYER_FLAGS_SLOT(1);
    BgLayer_RenderTilemap(bg1);
}

void OptionsMenu_TaskBoot(void)
{
    OptionsListScreen *options = TASK_PAYLOAD(gRunningTask);
    BgLayerState *bg2 = &options->bgAffine;
    gBgControlRegs[2] = BGCNT_SCREENBASE(28) | BGCNT_256COLOR | BGCNT_CHARBASE(3) | BGCNT_PRIORITY(1);

    bg2->tileGfx.dstAddr = BG_CHAR_ADDR(3);
    bg2->tileGfx.animId = 0;
    bg2->vramMap = BG_SCREEN_ADDR(28);
    bg2->reserved18 = 0;
    bg2->reserved1A = 0;
    bg2->mapAssetId = TILEMAP_OPTIONS_BG2;
    bg2->srcTileX = 0;
    bg2->srcTileY = 0;
    bg2->destTileX = 0;
    bg2->destTileY = 0;
    bg2->viewTilesX = 128 / TILE_WIDTH;
    bg2->viewTilesY = 128 / TILE_WIDTH;
    bg2->paletteOffset = 0;
    bg2->flags = 6;
    BgLayer_RenderTilemap(bg2);

    BgLayer_ComputeAffineReg(0U, 0x100, 0x100, 0x40, 0x40, 0x2150, -gBgScrollShadow[1][1] + 92, gBgAffineParams);
    gRunningTask->entryFn = OptionsMenu_TaskInitSprites;
}

#if 01
void OptionsMenu_InitSprites(OptionsListScreen *options, u8 reuseVram)
{
    s32 *unusedPtrA;
    s32 *unusedPtrB;
    PointS32 *unusedVecA;
    s32 *unusedPtrC;
    PointS32 *unusedVecB;
    s32 *unusedPtrD;
    u8 *vram;
    SpriteInstance *s;
    SpriteInstance *unusedSprite;
    PointS32 *unusedVecC;
    s16 unusedValue;
    s32 *unusedPtrE;
    u8 i;

    options->langId = ACTIVE_SAVE_PTR->language;
    options->itemValues[options->selectedItem] = (u32)ACTIVE_SAVE_PTR->language;
    if (reuseVram != 0) {
        vram = options->itemLabelSprites[0].tiles;
    } else {
        vram = options->vramNext;
    }

    for (i = 0; i < 8; i++) {
        SpriteInstance *s = &options->itemLabelSprites[i];
        s->tiles = vram;
        vram += kOptionsMenuItemAnims[i + options->langId * 8].tileCount * TILE_SIZE_4BPP;
        s->animId = kOptionsMenuItemAnims[i + options->langId * 8].animId;
        s->variant = kOptionsMenuItemAnims[i + options->langId * 8].variant;
        s->lastVariantId = -1;

        if (i == 0) {
            s->oamOrderBits = 0x100;
        } else {
            s->oamOrderBits = 0x180;
        }

        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0x43080;
        s->hitboxSlots[0].index = -1;
        s->x = I(options->qItemPos[i].x);
        s->y = I(options->qItemPos[i].y);
        SpriteAnim_Step(s);
    }

    if (reuseVram == 0) {
        options->vramNext += 0x3200;
    }

    s = &options->titleSprite;
    if (reuseVram == 0) {
        s->tiles = options->vramNext;
        options->vramNext += 0x380;
        s->oamOrderBits = 0x140;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0x43000;
        s->hitboxSlots[0].index = -1;
    }
    s->animId = kOptionsMenuTitleAnims[options->langId].animId;
    s->variant = kOptionsMenuTitleAnims[options->langId].variant;
    s->lastVariantId = -1;
    s->x = I(options->qTitlePos.x);
    s->y = I(options->qTitlePos.y);
    SpriteAnim_Step(s);

    {
        SpriteInstance *s = &options->playerDataIconSprite;
        if (reuseVram == 0) {
            s->tiles = options->vramNext;
            options->vramNext += kOptionsMenuPlayerDataIconAnim.tileCount * TILE_SIZE_4BPP;
            s->oamOrderBits = 0xC0;
            s->scriptPos = 0;
            s->qFrameTimer = 0;
            s->playbackRate = 0x10;
            s->paletteSlot = 0;
            s->frameFlags = 0x43080;
            s->hitboxSlots[0].index = -1;
        }
        s->animId = kOptionsMenuPlayerDataIconAnim.animId;
        s->variant = kOptionsMenuPlayerDataIconAnim.variant;
        s->lastVariantId |= ~0;
        s->x = I(options->qPlayerDataIconPos.x);
        s->y = I(options->qPlayerDataIconPos.y);
        SpriteAnim_Step(s);
    }

    {
        SpriteInstance *s = &options->difficultyValueSprite;
        if (reuseVram == 0) {
            s->tiles = options->vramNext;
            options->vramNext += 0x200;
            s->oamOrderBits = 0x140;
            s->scriptPos = 0;
            s->qFrameTimer = 0;
            s->playbackRate = 0x10;
            s->paletteSlot = 0;
            s->frameFlags = 0x43080;
            s->hitboxSlots[0].index = -1;
        }
        s->animId = kDifficultySelectButtonTiles[options->langId * 2].animId;
        s->variant = kDifficultySelectButtonTiles[options->langId * 2].variant;
        s->lastVariantId |= ~0;
        s->x = (s16)((s32)options->qValuePos[0].x >> 8);
        s->y = (s16)((s32)options->qValuePos[0].y >> 8);
        SpriteAnim_Step(s);
    }

    {
        SpriteInstance *s = &options->timeLimitValueSprite;
        if (reuseVram == 0) {
            s->tiles = options->vramNext;
            options->vramNext += 0x200;
            s->oamOrderBits = 0x140;
            s->scriptPos = 0;
            s->qFrameTimer = 0;
            s->playbackRate = 0x10;
            s->paletteSlot = 0;
            s->frameFlags = 0x43080;
            s->hitboxSlots[0].index = -1;
        }
        s->animId = kTimeUpSettingButtonTiles[options->langId * 2].animId;
        s->variant = kTimeUpSettingButtonTiles[options->langId * 2].variant;
        s->lastVariantId = -1;
        s->x = I(options->qValuePos[1].x);
        s->y = I(options->qValuePos[1].y);
        SpriteAnim_Step(s);
    }

    {
        SpriteInstance *s = &options->languageValueSprite;
        if (reuseVram == 0) {
            s->tiles = options->vramNext;
            options->vramNext += 0x200;
            s->oamOrderBits = 0x140;
            s->scriptPos = 0;
            s->qFrameTimer = 0;
            s->playbackRate = 0x10;
            s->paletteSlot = 0;
            s->frameFlags = 0x43080;
            s->hitboxSlots[0].index = -1;
        }
        s->animId = kOptionsMenuLanguageValueAnims[options->langId].animId;
        s->variant = kOptionsMenuLanguageValueAnims[options->langId].variant;
        s->lastVariantId |= ~0;
        s->x = I(options->qValuePos[2].x);
        s->y = I(options->qValuePos[2].y);
        SpriteAnim_Step(s);
    }
}

void OptionsMenu_TaskInitSprites(void)
{
    OptionsListScreen *options = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s;
    u16 unusedWordA;
    u16 unusedWordB;
    u8 i;

    for (i = 0; i < 6; i++) {
#ifndef NON_MATCHING
        // NOTE: Function only matches if this is declared here, evne if it'S unused..
        u8 *vram = options->vramNext;
#endif
        const TileLoadEntryAnimFirst *tileInfo = &kNameEntryCharTile;
        s = &options->playerNameCharSprites[i];
        s->tiles = options->vramNext;
        options->vramNext += tileInfo->tileCount * TILE_SIZE_4BPP;

        if (ACTIVE_SAVE_PTR->profileName[i] != 0xFFFF) {
            if (ACTIVE_SAVE_PTR->profileName[i] > 0xFFU) {
                s->variant = ACTIVE_SAVE_PTR->profileName[i];
                s->animId = kNameEntryAltCharTile.animId;
            } else {
                s->variant = ACTIVE_SAVE_PTR->profileName[i];
                s->animId = tileInfo->animId;
            }
            options->playerNameLength += 1;
        } else {
            s->animId = tileInfo->animId;
            s->variant = 0;
        }
        s->lastVariantId = -1;
        s->x = I(options->qValuePos[2].x);
        s->y = I(options->qValuePos[2].y);
        s->oamOrderBits = 0x80;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 9;
        s->frameFlags = 0x43080;
        s->hitboxSlots[0].index = -1;
        SpriteAnim_Step(s);
    }

    OptionsMenu_InitSprites(options, 0);
    if (options->entryMode != 0) {
        OptionsMenu_LaunchSubScreen(options);
    }

    gRunningTask->entryFn = OptionsMenu_TaskFadeIn;
}

void OptionsMenu_TaskSlideInItems(void)
{
    OptionsListScreen *options = TASK_PAYLOAD(gRunningTask);
    s32 scrollX;

    OptionsMenu_UpdateRowBlend(options);
    OptionsMenu_ScrollBackground(options);
    OptionsMenu_DisplayItems(options);
    OptionsMenu_DisplayTitle(options);
    OptionsMenu_DisplayPlayerDataIcon(options);
    OptionsMenu_DisplayPlayerNameChars(options);
    OptionsMenu_DisplayDifficultyValue(options);
    OptionsMenu_DisplayTimeLimitValue(options);
    OptionsMenu_DisplayLanguageValue(options);
    if (OptionsMenu_SlideItemsIn(options) == 8) {
        options->slidePhase = 1;
        gBlendRegs.ctrlBits = 0x3F40;
        gBlendRegs.alphaWeights = 1;
        gRunningTask->entryFn = OptionsMenu_TaskSelectItem;
        return;
    }
    scrollX = I(options->qPanelPos.x);
    if (scrollX > 0x59) {
        gBgScrollShadow[1][0] = 0 - scrollX;
    }
}

void OptionsMenu_TaskCloseOptions(void)
{
    OptionsListScreen *options = TASK_PAYLOAD(gRunningTask);
    s32 scrollX;

    gBlendRegs.alphaWeights = 0xF;
    OptionsMenu_ScrollBackground(options);
    OptionsMenu_DisplayItems(options);
    OptionsMenu_DisplayTitle(options);
    OptionsMenu_DisplayPlayerDataIcon(options);
    OptionsMenu_DisplayDifficultyValue(options);
    OptionsMenu_DisplayTimeLimitValue(options);
    OptionsMenu_DisplayLanguageValue(options);
    if ((u32)OptionsMenu_CollapseItems(options) > 3U) {
        options->slidePhase = 1;
        gBlendRegs.ctrlBits = 0x3F40;
        gBlendRegs.alphaWeights = 1;
        options->pendingAction = 0;
        gRunningTask->entryFn = OptionsMenu_TaskFadeOut;
        return;
    }
    scrollX = I(options->qPanelPos.x);
    if (scrollX > 0x6E) {
        gBgScrollShadow[1][0] = 0 - scrollX;
    }
}

void OptionsMenu_TaskReturnToList(void)
{
    // TODO: This seems like a fake-match!
    TaskNode **t = &gRunningTask;
    OptionsListScreen *options = TASK_PAYLOAD(*t);

    OptionsMenu_UpdateRowBlend(options);
    OptionsMenu_ScrollBackground(options);
    OptionsMenu_DisplayItems(options);
    OptionsMenu_DisplayTitle(options);

    if (gBgScrollShadow[1][0] <= -40) {
        OptionsMenu_DisplayPlayerDataIcon(options);
        OptionsMenu_DisplayDifficultyValue(options);
        OptionsMenu_DisplayTimeLimitValue(options);
        OptionsMenu_DisplayLanguageValue(options);
    }
    if (OptionsMenu_ReturnSelectedItem(options)) {
        options->slidePhase = 0;
        if (options->selectedItem == 5) {
            BgLayerState *bg1 = &options->bgPanel;
            gDisplayControl &= ~DISPCNT_BG2_ON;
            gBgControlRegs[1] = BGCNT_SCREENBASE(30) | BGCNT_CHARBASE(1) | BGCNT_PRIORITY(2) | BGCNT_16COLOR | BGCNT_TXT512x256;
            bg1->tileGfx.dstAddr = BG_CHAR_ADDR(1);
            bg1->tileGfx.animId = 0;
            bg1->vramMap = BG_SCREEN_ADDR(30);
            bg1->reserved18 = 0;
            bg1->reserved1A = 0;
            bg1->mapAssetId = TILEMAP_OPTIONS_BG1;
            bg1->srcTileX = 0;
            bg1->srcTileY = 0;
            bg1->destTileX = 0;
            bg1->destTileY = 0;
            bg1->viewTilesX = 30;
            bg1->viewTilesY = 20;
            bg1->paletteOffset = 0;
            bg1->flags = 1;
            BgLayer_RenderTilemap(bg1);
        }

        if (options->selectedItem == 6) {
            if (options->pendingAction != 0) {
                (*t)->entryFn = OptionsMenu_TaskRebuildAfterErase;
                return;
            }
            options->pendingAction = 0;
        }

        (*t)->entryFn = OptionsMenu_TaskSelectItem;
        return;
    } else {
        gBgScrollShadow[1][0] = -I(options->qPanelPos.x);
    }
}

void OptionsMenu_TaskOpenItem(void)
{
    OptionsListScreen *options = TASK_PAYLOAD(gRunningTask);

    OptionsMenu_UpdateRowBlend(options);
    OptionsMenu_ScrollBackground(options);
    OptionsMenu_DisplayItems(options);
    OptionsMenu_DisplayTitle(options);
    OptionsMenu_DisplayPlayerDataIcon(options);
    OptionsMenu_DisplayDifficultyValue(options);
    OptionsMenu_DisplayTimeLimitValue(options);
    OptionsMenu_DisplayLanguageValue(options);
    if (OptionsMenu_UpdateTitleWobble(options) == 1) {
        options->qTitlePos.x = 0;
    }
    if ((options->itemPanelOpen == 0) && ((s32)gBgScrollShadow[1][0] <= -0xC8)) {
        options->itemValues[6] = 1;
        OptionsMenu_LaunchSubScreen(options);
        return;
    }
    if (kOptionsMenuItemHandlers[options->selectedItem](options) != 1) {
        if ((s32)options->selectedItem <= 6) {
            OptionsMenu_OpenSelectedItem(options);
        }
        gBgScrollShadow[1][0] = 0 - ((s32)options->qPanelPos.x >> 8);
    }
}

void OptionsMenu_TaskSelectItem(void)
{
    OptionsListScreen *options = TASK_PAYLOAD(gRunningTask);
    s16 unusedValueA;
    s16 unusedValueB;
    s16 unusedValueC;
    u16 unusedWordA;
    u16 unusedWordB;

    OptionsMenu_UpdateRowBlend(options);
    OptionsMenu_UpdateSelectedItemPop(options);
    OptionsMenu_ScrollBackground(options);
    OptionsMenu_DisplayItems(options);
    OptionsMenu_DisplayTitle(options);
    OptionsMenu_DisplayPlayerDataIcon(options);
    OptionsMenu_DisplayPlayerNameChars(options);
    OptionsMenu_DisplayDifficultyValue(options);
    OptionsMenu_DisplayTimeLimitValue(options);
    OptionsMenu_DisplayLanguageValue(options);
    if (OptionsMenu_UpdateTitleWobble(options) == 1) {
        options->qTitlePos.x = 0;
    }
    if (1 & gKeysDown) {
        m4aSongNumStart(SFX_SELECT);
        options->slidePhase = 0;
        if (options->selectedItem != 7) {
            gRunningTask->entryFn = OptionsMenu_TaskOpenItem;
            return;
        }

        OptionsMenu_SetItemOamOrder(options);
        gRunningTask->entryFn = OptionsMenu_TaskCloseOptions;
        return;
    } else if (2 & gKeysDown) {
        m4aSongNumStart(SFX_ABORT);
    block_7:
        OptionsMenu_SetItemOamOrder(options);
        gRunningTask->entryFn = OptionsMenu_TaskCloseOptions;
        return;
    }
    if (0xC0 & gKeysAutoRepeat) {
        m4aSongNumStart(SFX_DPAD_SELECT);

        if (0x40 & gKeysAutoRepeat) {
            if (options->selectedItem == 0) {
                options->selectedItem = 7;
            } else {
                options->selectedItem -= 1;

                if ((options->selectedItem == 5) && !(1 & ACTIVE_SAVE_PTR->featureUnlockBits)) {
                    options->selectedItem -= 1;
                }
            }
        } else if (0x80 & gKeysAutoRepeat) {
            if (options->selectedItem == 7) {
                options->selectedItem = 0;
            } else {
                options->selectedItem += 1;
                if ((options->selectedItem == 5) && !(1 & ACTIVE_SAVE_PTR->featureUnlockBits)) {
                    options->selectedItem += 1;
                }
            }
        }
        options->slidePhase = 0;
    }
    gBgScrollShadow[1][0] = 0 - ((s32)options->qPanelPos.x >> 8);
}

void OptionsMenu_UpdateRowBlend(OptionsListScreen *options)
{
    s32 rowTop;
    u16 *offsets;
    u8 rowIndex = 0;
    u8 currentItem = options->selectedItem;
    u8 scanline;
    u8 lineInBand;

    gCoreFlags |= SYS_FLAG_HBLANK_BUFFER_COPY;
    gHBlankDmaDest = (void *)&REG_BLDALPHA;
    gHBlankDmaBytes = sizeof(REG_BLDALPHA);
    offsets = gHBlankScrollFront;
    options->blendRowIndex = 0;
    for (scanline = 0; scanline < DISPLAY_HEIGHT; scanline++) {
        rowTop = I(options->qItemPos[rowIndex].y);
        if ((scanline >= rowTop) && (scanline < (s32)(rowTop + 0x10))) {
            for (lineInBand = 0; lineInBand < 16; lineInBand++, scanline++) {
                *offsets = kOptionsMenuRowBlendAlpha[currentItem][options->blendRowIndex];
                offsets += 1;
            }
            options->blendRowIndex += 1;
            rowIndex += 1;
        } else {
#ifdef APPLY_ORIGINAL_BUGFIXES
            *offsets = kOptionsMenuRowBlendAlpha[0][0];
#else
            // BUG: Pointer gets downcast to s16!
            *offsets = (s16)&kOptionsMenuRowBlendAlpha;
#endif
            offsets += 1;
        }
    }
}

u32 OptionsMenu_UpdateTitleWobble(OptionsListScreen *options)
{
    u8 phase = options->titleWobblePhase;
    options->qTitlePos.x += kNameEntryHeadlineSlideSpeeds[phase];

    if ((phase == 0) && options->qTitlePos.x >= +Q(10)) {
        options->titleWobblePhase += 1;
    } else if ((phase == 1) && ((s32)options->qTitlePos.x <= -Q(10))) {
        options->titleWobblePhase += 1;
    } else if ((phase == 2) && ((s32)options->qTitlePos.x > 0)) {
        options->qTitlePos.x = 0;
        return 1U;
    }

    return 0U;
}

u8 OptionsMenu_SlideItemsIn(OptionsListScreen *options)
{
    u8 settledCount = 0;
    u8 i;

    for (i = 0; i < 8; i++) {
        s32 targetX;

        if (i == options->selectedItem) {
            targetX = 0x21;
        } else {
            targetX = 0x2B;
        }

        if ((u32)options->qItemPos[i].x > Q(targetX)) {
            options->qItemPos[i].x -= Q(8);
        } else {
            options->qItemPos[i].x = Q(targetX);
            if (options->qItemPos[i].y < (i << 12) + 0x1D00) {
                options->qItemPos[i].y += Q(8);
            } else {
                options->qItemPos[i].y = (i << 12) + 0x1D00;
                settledCount += 1;
            }
        }
    }

    options->qPanelPos.x = options->qItemPos[options->selectedItem].x + 0xB400;

    return settledCount;
}

u8 OptionsMenu_CollapseItems(OptionsListScreen *options)
{
    s32 newY;
    s32 unusedValue;
    s32 newY2;
    u8 i;
    u8 targetItem;
    u8 settledCount = 0;

    if (((s32)options->selectedItem > 5) && !BIT_EXTRACT(ACTIVE_SAVE_PTR->featureUnlockBits, 0)) {
        targetItem = (u16)options->selectedItem - 1;
    } else {
        targetItem = (u8)options->selectedItem;
    }

    for (i = 0; i < 8; i++) {
        if (options->qItemPos[i].y <= options->qItemPos[targetItem].y) {
            if ((options->qItemPos[i].y == options->qItemPos[targetItem].y)
                || (newY = options->qItemPos[i].y + Q((targetItem - i) << 1), options->qItemPos[i].y = newY,
                    (newY >= options->qItemPos[targetItem].y))) {
                options->qItemPos[i].y = options->qItemPos[targetItem].y;
                settledCount += 1;
                if (options->qItemPos[i].y >= options->qItemPos[targetItem].y) {
                    if (options->qItemPos[i].y != options->qItemPos[targetItem].y) {
                        goto block_10;
                    } else {
                        goto block_11;
                    }
                }
            }
        } else {
        block_10:
            newY2 = options->qItemPos[i].y - ((i - targetItem) << 9);
            options->qItemPos[i].y = newY2;
            if (newY2 <= options->qItemPos[targetItem].y) {
            block_11:
                options->qItemPos[i].y = options->qItemPos[targetItem].y;
                settledCount += 1;
            }
        }
    }

    if (settledCount == 0x10) {
        if (options->qItemPos[targetItem].x < Q(180)) {
            options->qItemPos[targetItem].x += Q(16);
            settledCount = 0xF;
        }

        for (i = 0; i < 8; i++) {
            options->qItemPos[i].x = options->qItemPos[targetItem].x;
        }
    }
    if (options->qPanelPos.x < 0xDF00) {
        options->qPanelPos.x = options->qItemPos[targetItem].x + Q(180);
    }
    gBgScrollShadow[1][0] = 0 - ((s32)options->qPanelPos.x >> 8);
    return (u8)(settledCount >> 1);
}

bool8 OptionsMenu_ReturnSelectedItem(OptionsListScreen *options)
{
    s32 done = 0;

    if ((options->slidePhase == 0) && (options->qItemPos[options->selectedItem].x < 0x2600)) {
        options->qItemPos[options->selectedItem].x += Q(20);
    } else if ((options->slidePhase == 0) && (options->qItemPos[options->selectedItem].x < 0x2F00)) {
        options->qItemPos[options->selectedItem].x += Q(8);
    } else if (options->qItemPos[options->selectedItem].x > 0x2B00) {
        options->slidePhase = 1;
        options->qItemPos[options->selectedItem].x -= Q(8);
    } else {
        done = 1;
        options->qItemPos[options->selectedItem].x = 0x2B00;
    }

    options->qPanelPos.x = options->qItemPos[options->selectedItem].x + 0xB400;
    return done;
}

// TODO: Fake-match
void OptionsMenu_OpenSelectedItem(OptionsListScreen *options)
{
#ifndef NON_MATCHING
    register OptionsListScreen *options_r1 asm("r1");
#else
    OptionsListScreen *options_r1;
#endif
    if ((options->slidePhase == 0) && (options->qItemPos[options->selectedItem].x > -0xBA00)) {
        options->qItemPos[options->selectedItem].x -= Q(20);
    } else {
        if (options->qItemPos[options->selectedItem].x <= -0xB100) {
            if (options->qItemPos[options->selectedItem].x < -0xB400) {
                options->slidePhase = 1;
                options->qItemPos[options->selectedItem].x += 0x600;
            } else {
                options->qItemPos[options->selectedItem].x = -0xB400;
            }
        } else {
            options->qItemPos[options->selectedItem].x -= Q(1);
        }
    }

#ifndef NON_MATCHING
    asm("mov %0, %1" : "=r"(options_r1) : "r"(options));
#else
    options_r1 = options;
#endif

    options->qPanelPos.x = options->qItemPos[options_r1->selectedItem].x + 0xB400;
}

void OptionsMenu_UpdateSelectedItemPop(OptionsListScreen *options)
{
    PointS32 *unusedVecA;
    PointS32 *unusedVecB;
    PointS32 *unusedVecC;
    PointS32 *unusedVecD;
    s32 unusedValueA;
    s32 unusedValueB;
    s32 unusedValueC;
    s32 unusedValueD;
    u8 i;

    if ((options->slidePhase == 0) && (options->qItemPos[options->selectedItem].x > 0x1C00)) {
        options->qItemPos[options->selectedItem].x -= Q(3);
    } else {
        if (options->qItemPos[options->selectedItem].x <= 0x20FF) {
            options->slidePhase = 1;
            options->qItemPos[options->selectedItem].x += 0x400;
        } else {
            options->qItemPos[options->selectedItem].x = 0x2100;
        }
    }

    for (i = 0; i < 8; i++) {
        if (i != options->selectedItem) {
            if (options->qItemPos[i].x < 0x2B00) {
                options->qItemPos[i].x += 0x200;
            }
        }
    }

    options->qPanelPos.x = options->qItemPos[options->selectedItem].x + 0xB400;
}

s32 OptionsMenu_HandlePlayerDataItem(OptionsListScreen *options)
{
    if (options->itemPanelOpen == 0) {
        options->selectedItem = 0;
        options->slidePhase = 0;
        gRunningTask->entryFn = OptionsMenu_TaskReturnToList;
        return 1;
    } else if ((gBgScrollShadow[1][0] == 0) && (1 & gKeysDown)) {
        m4aSongNumStart(SFX_SELECT);
        if ((s32)options->itemValues[options->selectedItem] <= 2) {
            options->pendingAction = 1;
            gBlendRegs.ctrlBits = 0x3F40;
            gBlendRegs.alphaWeights = 1;
            gRunningTask->entryFn = OptionsMenu_TaskFadeOut;
        } else {
            options->selectedItem = 0;
            options->slidePhase = 0;
            gRunningTask->entryFn = OptionsMenu_TaskReturnToList;
        }

        return 1;
    }

    gBgScrollShadow[1][0] = -I(options->qPanelPos.x);
    return 0;
}

s32 OptionsMenu_HandleHorizontalValueItem(OptionsListScreen *options)
{
    if (B_BUTTON & gKeysDown) {
        m4aSongNumStart(SFX_ABORT);
        options->itemValues[options->selectedItem] = (u32)options->savedValue;
        options->slidePhase = 0;
        gRunningTask->entryFn = OptionsMenu_TaskReturnToList;
        return 1;
    }

    if (gBgScrollShadow[1][0] == 0) {
        if (1 & gKeysDown) {
            m4aSongNumStart(SFX_SELECT);
            options->slidePhase = 0;
            gRunningTask->entryFn = OptionsMenu_TaskReturnToList;
            return 1;
        }
        if (0x30 & gKeysAutoRepeat) {
            m4aSongNumStart(SFX_DPAD_SELECT);

            if (0x10 & gKeysAutoRepeat) {
                if (options->itemValues[options->selectedItem] == 0) {
                    options->itemValues[options->selectedItem] = kOptionsMenuItemMaxValues[options->selectedItem];
                } else {
                    options->itemValues[options->selectedItem] -= 1;
                }
            } else if (0x20 & gKeysAutoRepeat) {
                if (options->itemValues[options->selectedItem] == kOptionsMenuItemMaxValues[options->selectedItem]) {
                    options->itemValues[options->selectedItem] = 0;
                } else {
                    options->itemValues[options->selectedItem] += 1;
                }
            }
        }
        goto block_16;
    }
block_16:
    gBgScrollShadow[1][0] = 0 - ((s32)options->qPanelPos.x >> 8);
    return 0;
}

s32 OptionsMenu_HandleLanguageItem(OptionsListScreen *options)
{
    if ((gBgScrollShadow[1][0] == 0) && (options->itemPanelOpen != 0) && (A_BUTTON & gKeysDown)) {
        m4aSongNumStart(SFX_SELECT);
        options->slidePhase = 0;

        if (ACTIVE_SAVE_PTR->language != options->itemValues[options->selectedItem]) {
            ACTIVE_SAVE_PTR->language = options->itemValues[options->selectedItem];
            options->savedValue = options->itemValues[options->selectedItem];
            options->langId = ACTIVE_SAVE_PTR->language;
            OptionsMenu_InitSprites(options, 1);
        }
        options->itemPanelOpen = 0;
    } else {
        if (!(2 & gKeysDown)) {
            gBgScrollShadow[1][0] = 0 - ((s32)options->qPanelPos.x >> 8);
            return 0;
        }
        m4aSongNumStart(SFX_ABORT);
        options->itemValues[options->selectedItem] = (u32)options->savedValue;
        options->slidePhase = 0;
    }

    gRunningTask->entryFn = OptionsMenu_TaskReturnToList;
    return 1;
}

s32 OptionsMenu_HandleVerticalValueItem(OptionsListScreen *options)
{
    s16 itemIndex;
    s16 unusedValue;
    u16 unusedWordA;
    u16 unusedWordB;
    u32 *unusedPtr;
    u32 unusedWordC;
    u32 unusedWordD;
    u8 unusedByte;

    if (2 & gKeysDown) {
        m4aSongNumStart(SFX_ABORT);

        if (options->pendingAction == 0) {
            options->itemValues[options->selectedItem] = (u32)options->savedValue;
            options->slidePhase = 0;
            gRunningTask->entryFn = OptionsMenu_TaskReturnToList;
            return 1;
        }
        options->pendingAction = 0;
    }

    if (gBgScrollShadow[1][0] == 0) {
        if (A_BUTTON & gKeysDown) {
            m4aSongNumStart(SFX_SELECT);
            options->pendingAction = 0;
        }
        if (gBgScrollShadow[1][0] == 0) {
            if (0xC0 & gKeysAutoRepeat) {
                m4aSongNumStart(SFX_DPAD_SELECT);

                if (0x40 & gKeysAutoRepeat) {
                    if (options->itemValues[options->selectedItem] == 0) {
                        options->itemValues[options->selectedItem] = kOptionsMenuItemMaxValues[options->selectedItem];
                    } else {
                        options->itemValues[options->selectedItem] -= 1;
                    }
                } else if (0x80 & gKeysAutoRepeat) {
                    itemIndex = options->selectedItem;
                    if (options->itemValues[itemIndex] == kOptionsMenuItemMaxValues[itemIndex]) {
                        options->itemValues[itemIndex] = 0;
                    } else {
                        options->itemValues[itemIndex] += 1;
                    }
                }
            }
            if ((gBgScrollShadow[1][0] == 0) && (0x30 & gKeysAutoRepeat)) {
                m4aSongNumStart(SFX_DPAD_SELECT);
                options->pendingAction = 1;
            }
        }
    }
    gBgScrollShadow[1][0] = 0 - ((s32)options->qPanelPos.x >> 8);
    return 0;
}

s32 OptionsMenu_HandleDeleteSaveItem(OptionsListScreen *options)
{
    s16 unusedValue;
    u32 *unusedPtr;
    u8 unusedByte;
    void (*unusedFn)(OptionsListScreen *);

    if (gKeysDown & B_BUTTON) {
        m4aSongNumStart(SFX_ABORT);
        options->pendingAction = 0;
        options->itemValues[options->selectedItem] = (u32)options->savedValue;
        options->slidePhase = 0;
        gRunningTask->entryFn = OptionsMenu_TaskReturnToList;
        return 1;
    }

    if ((gBgScrollShadow[1][0] == 0) && (gKeysDown & A_BUTTON)) {
        m4aSongNumStart(SFX_SELECT);
        if (options->itemValues[options->selectedItem] != 0) {
            options->pendingAction = 0;
            options->itemValues[options->selectedItem] = (u32)options->savedValue;
            options->slidePhase = 0;
            gRunningTask->entryFn = OptionsMenu_TaskReturnToList;
            return 1;
        }

        if (++options->pendingAction == 2) {
            options->eraseRequested = 1;
        }
    }

    if (options->eraseRequested != 0) {
        gRunningTask->entryFn = OptionsMenu_TaskEraseSaveData;
        return 1;
    } else {
        gBgScrollShadow[1][0] = 0 - ((s32)options->qPanelPos.x >> 8);
        return 0;
    }
}

void OptionsMenu_LaunchSubScreen(OptionsListScreen *options)
{
    SpriteInstance *s;
    s16 unusedValue;
    s16 itemIndex;
    s16 item;
    u8 i;

    if (options->itemPanelOpen == 0) {
        item = options->selectedItem;
        if (item < 7) {
            options->pendingAction = 0;
            options->savedValue = options->itemValues[options->selectedItem];
            if (item == 5) {
                BgLayerState *bg1 = &options->bgPanel;
                gDisplayControl |= DISPCNT_BG2_ON;
                gBgControlRegs[1] = BGCNT_SCREENBASE(30) | BGCNT_CHARBASE(1) | BGCNT_PRIORITY(2) | BGCNT_256COLOR | BGCNT_TXT512x256;
                bg1->tileGfx.dstAddr = BG_CHAR_ADDR(1);
                bg1->tileGfx.animId = 0;
                bg1->vramMap = BG_SCREEN_ADDR(30);
                bg1->reserved18 = 0;
                bg1->reserved1A = 0;
                bg1->mapAssetId = TILEMAP_OPTIONS_BG1_ALT;
                bg1->srcTileX = 0;
                bg1->srcTileY = 0;
                bg1->destTileX = 0;
                bg1->destTileY = 0;
                bg1->viewTilesX = 30;
                bg1->viewTilesY = 20;
                bg1->paletteOffset = 0;
                bg1->flags = BGLAYER_FLAG_AFFINE_HINT | BGLAYER_FLAGS_SLOT(1);
                BgLayer_RenderTilemap(bg1);
            }

            if (options->selectedItem == 0) {
                options->itemValues[options->selectedItem] = 0;
            }
            itemIndex = options->selectedItem;
            kOptionsMenuSubScreenOpeners[itemIndex](options->itemValues[itemIndex], options->vramNext, &options->itemValues[itemIndex], &options->itemPanelOpen);
            options->itemPanelOpen = 1;
            return;
        }

        for (i = 0; i < 8; i++) {
            s = &options->itemLabelSprites[i];
            if (i == options->selectedItem) {
                s->oamOrderBits = SPRITE_OAM_ORDER_BITS(0);
            } else {
                s->oamOrderBits = SPRITE_OAM_ORDER_BITS(4);
            }
            SpriteAnim_Step(s);
        }
    }
}

void OptionsMenu_TaskFadeInToList(void)
{
    OptionsListScreen *options = TASK_PAYLOAD(gRunningTask);

    if (options->fadeSetupDone == 0) {
        gDisplayControl |= DISPCNT_WIN0_ON;
        gWindowRegs[WINREG_WIN0H] = WIN_RANGE(0, DISPLAY_WIDTH);
        gWindowRegs[WINREG_WIN0V] = WIN_RANGE(0, DISPLAY_HEIGHT);
        gWindowRegs[WINREG_WININ] |= 0x3F;
        gWindowRegs[WINREG_WINOUT] |= 0x1F;
        gBlendRegs.fadeAmount = 0x10;
        options->qFadeLevel = 0x1000;
        options->fadeSetupDone = 1;
    }
    gBlendRegs.ctrlBits = 0x3EFF;

    OptionsMenu_UpdateRowBlend(options);
    OptionsMenu_ScrollBackground(options);
    OptionsMenu_DisplayItems(options);
    OptionsMenu_DisplayTitle(options);
    OptionsMenu_DisplayPlayerDataIcon(options);
    OptionsMenu_DisplayPlayerNameChars(options);
    OptionsMenu_DisplayDifficultyValue(options);
    OptionsMenu_DisplayTimeLimitValue(options);
    OptionsMenu_DisplayLanguageValue(options);

    if (gBlendRegs.fadeAmount != 0) {
        gBlendRegs.fadeAmount = I(options->qFadeLevel);
        options->qFadeLevel -= Q(1);
        return;
    }
    gBlendRegs.fadeAmount = gBlendRegs.fadeAmount;
    gBlendRegs.ctrlBits = 0x3FFF;
    gRunningTask->entryFn = OptionsMenu_TaskSelectItem;
}

void OptionsMenu_TaskEraseSaveData(void)
{
    OptionsListScreen *options = TASK_PAYLOAD(gRunningTask);
    if (options->fadeSetupDone != 0) {
        gDisplayControl |= 0x2000;
        gWindowRegs[0] = 0xF0;
        gWindowRegs[2] = 0xA0;
        gWindowRegs[4] |= 0x3F;
        gWindowRegs[5] |= 0x1F;
        gBlendRegs.ctrlBits = 0x3EFF;
        options->qFadeLevel = 0;
        options->fadeSetupDone = 0;
    }
    OptionsMenu_ScrollBackground(options);
    OptionsMenu_DisplayItems(options);
    OptionsMenu_DisplayTitle(options);
    OptionsMenu_DisplayPlayerDataIcon(options);
    OptionsMenu_DisplayPlayerNameChars(options);
    OptionsMenu_DisplayDifficultyValue(options);
    OptionsMenu_DisplayTimeLimitValue(options);
    OptionsMenu_DisplayLanguageValue(options);
    if ((u32)gBlendRegs.fadeAmount <= 0xFU) {
        gBlendRegs.fadeAmount = (u16)((u16)options->qFadeLevel >> 8);
        options->qFadeLevel += 0x100;
        return;
    }
    gBlendRegs.fadeAmount = 0x10;
    options->playerNameLength = 0;
    SaveGame_ResetToDefaults(ACTIVE_SAVE_PTR->playerId);
    SaveGame_WipeFlashAndRewrite();
    options->itemValues[options->selectedItem] = (u32)options->savedValue;
    options->slidePhase = 0;
    gRunningTask->entryFn = OptionsMenu_TaskReturnToList;
}

void OptionsMenu_TaskRebuildAfterErase(void)
{
    OptionsListScreen *options = TASK_PAYLOAD(gRunningTask);
    u8 i;

    for (i = 0; i < 6; i++) {
        SpriteInstance *s = &options->playerNameCharSprites[i];
        if (ACTIVE_SAVE_PTR->profileName[i] != 0xFFFF) {
            if (ACTIVE_SAVE_PTR->profileName[i] > 0xFFU) {
                s->variant = ACTIVE_SAVE_PTR->profileName[i] + 1;
                s->animId = kNameEntryAltCharTile.animId;
            } else {
                s->variant = ACTIVE_SAVE_PTR->profileName[i];
                s->animId = kNameEntryCharTile.animId;
            }
            options->playerNameLength += 1;
        } else {
            s->animId = kNameEntryCharTile.animId;
            s->variant = 0;
        }
        SpriteAnim_Step(s);
    }

    options->eraseRequested = 0;
    options->pendingAction = 0;
    options->itemValues[6] = 1;
    options->itemValues[1] = ACTIVE_SAVE_PTR->difficulty;
    options->itemValues[2] = ACTIVE_SAVE_PTR->disableTimeLimit;
    options->itemValues[3] = ACTIVE_SAVE_PTR->language;
    options->savedValue = 1;
    SaveGame_WriteIfChanged();
    OptionsMenu_Create(0);
    gWindowRegs[WINREG_WININ] = 0;
    Tasks_Kill(gRunningTask);
}

void OptionsMenu_DisplayItems(OptionsListScreen *options)
{
    SpriteInstance *s;
    u8 i;
    u8 posIndex;

    for (i = 0; i < 8; i++) {
        if ((i != 5) || (1 & ACTIVE_SAVE_PTR->featureUnlockBits)) {
            s = &options->itemLabelSprites[i];
            s->animId = kOptionsMenuItemAnims[i + options->langId * 8].animId;
            s->variant = kOptionsMenuItemAnims[i + options->langId * 8].variant;
            s->x = I(options->qItemPos[i].x);
            if ((i > 5U) && !(1 & ACTIVE_SAVE_PTR->featureUnlockBits)) {
                posIndex = i - 1;
            } else {
                posIndex = (u8)i;
            }
            s->y = I(options->qItemPos[posIndex].y);
            if (i != options->selectedItem) {
                s->paletteSlot = 1;
                s->frameFlags = s->frameFlags | 0x80;
            } else {
                s->paletteSlot = 0;
                s->frameFlags = s->frameFlags & ~0x80;
            }
            SpriteAnim_Step(s);
            SpriteDraw_Emit(s);
        }
    }
}

void OptionsMenu_DisplayPlayerDataIcon(OptionsListScreen *options)
{
    u32 unusedWord;
    SpriteInstance *s = &options->playerDataIconSprite;

    s->animId = kOptionsMenuPlayerDataIconAnim.animId;
    s->variant = kOptionsMenuPlayerDataIconAnim.variant;
    s->x = (s16)((s32)(options->qItemPos[0].x + 0x6B00) >> 8);
    s->y = (s16)((s32)options->qItemPos[0].y >> 8);
    if (options->selectedItem == 0) {
        s->paletteSlot = 0;
        s->frameFlags &= ~0x80;
    } else {
        s->paletteSlot = 4;
        s->frameFlags |= 0x80;
    }
    SpriteDraw_Emit(s);
}

void OptionsMenu_DisplayDifficultyValue(OptionsListScreen *options)
{
    u8 difficulty = options->itemValues[1];
    SpriteInstance *s = &options->difficultyValueSprite;

    s->animId = kDifficultySelectButtonTiles[difficulty + (options->langId * 2)].animId;
    s->variant = kDifficultySelectButtonTiles[difficulty + (options->langId * 2)].variant;
    s->x = I(options->qItemPos[1].x + Q(115));
    s->y = I(options->qItemPos[1].y);

    if (options->selectedItem == 1) {
        s->paletteSlot = 0;
        s->frameFlags &= ~0x80;
    } else {
        s->paletteSlot = 4;
        s->frameFlags |= 0x80;
    }
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void OptionsMenu_DisplayTimeLimitValue(OptionsListScreen *options)
{
    u8 timeLimitValue = options->itemValues[2];
    SpriteInstance *s = &options->timeLimitValueSprite;

    s->animId = kTimeUpSettingButtonTiles[timeLimitValue + (options->langId * 2)].animId;
    s->variant = kTimeUpSettingButtonTiles[timeLimitValue + (options->langId * 2)].variant;
    s->x = I(options->qItemPos[2].x + Q(115));
    s->y = I(options->qItemPos[2].y);
    if (options->selectedItem == 2) {
        s->paletteSlot = 0;
        s->frameFlags &= ~0x80;
    } else {
        s->paletteSlot = 4;
        s->frameFlags |= 0x80;
    }
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void OptionsMenu_DisplayLanguageValue(OptionsListScreen *options)
{
    SpriteInstance *s = &options->languageValueSprite;

    s->animId = kOptionsMenuLanguageValueAnims[options->langId].animId;
    s->variant = kOptionsMenuLanguageValueAnims[options->langId].variant;
    s->x = I(options->qItemPos[3].x + Q(115));
    s->y = I(options->qItemPos[3].y);

    if (options->selectedItem == 3) {
        s->paletteSlot = 0;
        s->frameFlags &= ~0x80;
    } else {
        s->paletteSlot = 4;
        s->frameFlags |= 0x80;
    }

    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void OptionsMenu_CreateFresh() { OptionsMenu_Create(0); }

void OptionsMenu_TaskRunItemHandler(void)
{
    OptionsListScreen *options = TASK_PAYLOAD(gRunningTask);

    OptionsMenu_UpdateRowBlend(options);
    OptionsMenu_OpenSelectedItem(options);
    OptionsMenu_ScrollBackground(options);
    OptionsMenu_DisplayItems(options);
    OptionsMenu_DisplayTitle(options);
    OptionsMenu_DisplayPlayerDataIcon(options);
    OptionsMenu_DisplayDifficultyValue(options);
    OptionsMenu_DisplayTimeLimitValue(options);
    OptionsMenu_DisplayLanguageValue(options);

    if (OptionsMenu_UpdateTitleWobble(options) == 1) {
        options->qTitlePos.x = 0;
    }

    kOptionsMenuItemHandlers[options->selectedItem](options);
    gBgScrollShadow[1][0] = -I(options->qPanelPos.x);
}

s32 OptionsMenu_WaitForSubScreenExit(OptionsListScreen *options)
{
    if (options->itemValues[options->selectedItem] == 123) {
        options->itemValues[options->selectedItem] = options->savedValue;
        options->slidePhase = 0;
        gRunningTask->entryFn = OptionsMenu_TaskReturnToList;
        return 1;
    } else {
        gBgScrollShadow[1][0] = -I(options->qPanelPos.x);
        return 0;
    }
}

void OptionsMenu_ScrollBackground(OptionsListScreen *options)
{
    options->qBgScrollPos.x += 0x180;
    options->qBgScrollPos.y -= Q(1.5);
    gBgScrollShadow[0][0] = I(options->qBgScrollPos.x);
    gBgScrollShadow[0][1] = I(options->qBgScrollPos.y);
}

void OptionsMenu_DisplayPlayerNameChars(OptionsListScreen *options)
{
    SpriteInstance *s;
    u8 i;

    for (i = 0; i < options->playerNameLength; i++) {
        if (i < (u32)options->playerNameLength) {
            s = &options->playerNameCharSprites[i];
            s->x = I(options->qItemPos[0].x + Q(107)) + (i * 8) + (i * 2) + 10;
            s->y = I(options->qItemPos[0].y) + 8;
            SpriteDraw_Emit(s);
        }
    }
}

void OptionsMenu_DisplayTitle(OptionsListScreen *options)
{
    SpriteInstance *s = &options->titleSprite;
    s->x = I(options->qTitlePos.x);
    s->y = I(options->qTitlePos.y);
    SpriteDraw_Emit(s);
}

void OptionsMenu_TaskDisplayOnce(void)
{
    OptionsListScreen *options = TASK_PAYLOAD(gRunningTask);

    OptionsMenu_ScrollBackground(options);
    OptionsMenu_DisplayItems(options);
    OptionsMenu_DisplayTitle(options);
    OptionsMenu_DisplayPlayerDataIcon(options);
    OptionsMenu_DisplayPlayerNameChars(options);
    OptionsMenu_DisplayDifficultyValue(options);
    OptionsMenu_DisplayTimeLimitValue(options);
    OptionsMenu_DisplayLanguageValue(options);

    Tasks_Kill(gRunningTask);
}

void OptionsMenu_SetItemOamOrder(OptionsListScreen *options)
{
    SpriteInstance *s;
    u8 i;

    for (i = 0; i < 8; i++) {
        s = &options->itemLabelSprites[i];
        if (i == options->selectedItem) {
            s->oamOrderBits = 0;
        } else {
            s->oamOrderBits = 0x100;
        }
        SpriteAnim_Step(s);
    }
}

void OptionsMenu_OnDestroy(TaskNode *t) { gWindowRegs[WINREG_WININ] = 0; }

#endif
