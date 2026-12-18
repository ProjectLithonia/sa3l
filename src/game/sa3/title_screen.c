#include "global.h"
#include "core.h"
#include "flags.h"
#include "lib/m4a/m4a.h"
#include "game/sa3/title_screen.h"
#include "game/save.h"
#include "game/sa3/stage/stage.h"
#include "palette_filter.h" // PaletteFilterChannelAdjust
#include "constants/tilemaps.h"
#include "constants/songs.h"

void TitleScreen_TaskMainWithFade(void);
void TitleScreen_InitSprites(TitleScreenScene *title);
void TitleScreen_InitBackgrounds(TitleScreenScene *title);
void TitleScreen_TaskFadeToMenu(void);
void TitleScreen_TaskHoldAfterAnnouncer(void);
void TitleScreen_TaskLogoZoom(void);
void TitleScreen_TaskLogoShake(void);
void TitleScreen_TaskFlashToWhite(void);
void TitleScreen_DisplayPressStart(TitleScreenScene *title);
void TitleScreen_TaskMainFadeless(void);
void TitleScreen_TaskAnnouncer(void);
void TitleScreen_TaskWaitForStart(void);
void TitleScreen_DisplayColorLabel(TitleScreenScene *title);
void TitleScreen_ApplyColorFilter(TitleScreenScene *title);
void TitleScreen_CreateQuickFade(void);
void TitleScreen_CreateNoFade(void);
void TitleScreen_CreateFadeIn(void);
void TitleScreen_TaskStartPressed(void);
void TitleScreen_DisplayFooter(TitleScreenScene *title);
void TitleScreen_UpdateLogoAffine(TitleScreenScene *title);
void TitleScreen_OnDestroy(TaskNode *t);
extern void Game_StartMainMenu(s16 highlitButton, u8 entryMode);
extern void Game_StartDemo(void);
void PaletteFilter_OffsetRgbMap(PaletteFilterChannelAdjust *offsets);
void PaletteFilter_ContrastRgbMap(PaletteFilterChannelAdjust *contrast);
void PaletteFilter_GammaRgbMap(PaletteFilterChannelAdjust *exponents);

extern void SceneSwitch_ResetToCallback(NoArgCallback sceneInitFn, u16 color);

extern TileLoadEntryAnimFirst kTitleScreenColorLabelTiles[2 * 4];
extern TileLoadEntryAnimFirst kConnectionStatusPressStartTileLoads[6];
extern TileLoadEntryAnimFirst kTitleScreenFooterTile;
extern u16 kTitleScreenTilemapIds[8]; // TODO: Could be a TilemapAsset-ID enum, instead of u16, with -fshort-enums compiler flag!
extern u16 kTitleScreenAlphaRamp[0x11];
extern s8 kTitleScreenShakeOffsetX[10];
extern s8 kTitleScreenShakeOffsetY[10];

extern void PaletteFilter_ResetRgbMap(void);
extern u8 kTitleScreenContrastRgb[][3];
extern u8 kTitleScreenOffsetRgb[][3];
extern u8 kTitleScreenGammaRgb[];

void TitleScreen_Create(u8 fadeMode)
{
    TaskNode *t;
    TitleScreenScene *title;

    gDisplayControl = DISPCNT_MODE_1 | DISPCNT_OBJ_1D_MAP | DISPCNT_OBJ_ON;

    if (fadeMode == 2) {
        t = Tasks_Spawn(TitleScreen_TaskMainWithFade, sizeof(TitleScreenScene), 0x100U, 0U, TitleScreen_OnDestroy);
    } else {
        t = Tasks_Spawn(TitleScreen_TaskMainFadeless, sizeof(TitleScreenScene), 0x100U, 0U, TitleScreen_OnDestroy);
    }

    title = TASK_PAYLOAD(t);
    title->reserved160 = 0;
    title->blinkTimer = 0x1E;
    title->colorLabelTimer = 0xB4;
    title->idleTimer = 0;
    title->fadeKind = fadeMode;
    title->language = ACTIVE_SAVE_PTR->language;
    title->holdTimer = 0;
    title->qFadeY = 0;
    title->reserved2 = 0;
    title->qPressStartX = 0x7800;
    title->qPressStartY = 0x6400;
    title->qColorLabelX = 0xF000;
    title->qColorLabelY = 0x700;
    title->qFooterX = 0;
    title->qFooterY = 0x8200;

    if (fadeMode == TITLE_FADE_SLOW_IN) {
        title->qFadeSpeed = 0x40;
    } else {
        title->qFadeSpeed = 0x100;
    }

    if (title->fadeKind == TFM_FAST_FADE || title->fadeKind == TITLE_FADE_SLOW_IN) {
        gBlendRegs.ctrlBits = 0x3FBF;
    } else if (title->fadeKind == 1) {
        gBlendRegs.ctrlBits = 0x3FFF;
    }
    gBlendRegs.fadeAmount = 0xF;
    title->spriteTileBase = OBJ_VRAM0;
    title->qLogoScale = 0;

    DmaFill32(3, 0, BG_CHAR_ADDR_FROM_BGCNT(2), 0x40);

    gBgFillTiles[2] = 0;
    gBgFillRects[2][0] = 0;
    gBgFillRects[2][1] = 0;
    gBgFillRects[2][2] = -1;
    gBgFillRects[2][3] = 0x20;
    gBgFillTiles[1] = 0;
    gBgFillRects[1][0] = 0;
    gBgFillRects[1][1] = 0;
    gBgFillRects[1][2] = -1;
    gBgFillRects[1][3] = 0x20;
    gBgFillTiles[0] = 0;
    gBgFillRects[0][0] = 0;
    gBgFillRects[0][1] = 0;
    gBgFillRects[0][2] = -1;
    gBgFillRects[0][3] = 0x20;

    TitleScreen_InitBackgrounds(title);
    TitleScreen_InitSprites(title);

    m4aSongNumStart(BGM_TITLE_SCREEN);
}

void TitleScreen_InitSprites(TitleScreenScene *title)
{
    {
        SpriteInstance *s = &title->sprLogo;
        s->tiles = title->spriteTileBase;
        title->spriteTileBase += kConnectionStatusPressStartTileLoads[title->language].tileCount * TILE_SIZE_4BPP;
        s->animId = kConnectionStatusPressStartTileLoads[title->language].animId;
        s->variant = kConnectionStatusPressStartTileLoads[title->language].variant;
        s->lastVariantId = -1;
        s->x = I(title->qPressStartX);
        s->y = I(title->qPressStartY);
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0x1000;
        s->hitboxSlots[0].index = -1;
        SpriteAnim_Step(s);
    }

    {
        SpriteInstance *s = &title->sprFooter;
        s->tiles = title->spriteTileBase;
        title->spriteTileBase += kTitleScreenFooterTile.tileCount * TILE_SIZE_4BPP;
        s->animId = kTitleScreenFooterTile.animId;
        s->variant = kTitleScreenFooterTile.variant;
        s->lastVariantId = -1;
        s->x = I(title->qFooterX);
        s->y = I(title->qFooterY);
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0x1000;
        s->hitboxSlots[0].index = -1;
        SpriteAnim_Step(s);
    }

    {
        SpriteInstance *s = &title->sprPrompt;
        u32 index = (title->language == LANG_JA) ? 0 : 1;
        s->tiles = title->spriteTileBase;
        title->spriteTileBase += 14 * TILE_SIZE_4BPP;
        s->animId = kTitleScreenColorLabelTiles[index * 4].animId;
        s->variant = kTitleScreenColorLabelTiles[index * 4].variant;
        s->lastVariantId = -1;
        s->x = I(title->qColorLabelX);
        s->y = I(title->qColorLabelY);
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0x1000;
        s->hitboxSlots[0].index = -1;
        SpriteAnim_Step(s);
    }
}

void TitleScreen_InitBackgrounds(TitleScreenScene *title)
{
    BgLayerState *bg0;
    BgLayerState *bg1;
    BgLayerState *bg2;
    u32 index = (title->language == LANG_JA) ? 0 : 1;
    u32 index2;

    gDisplayControl |= DISPCNT_BG0_ON;
    gBgControlRegs[0] = BGCNT_SCREENBASE(23) | BGCNT_CHARBASE(0) | BGCNT_256COLOR | BGCNT_PRIORITY(3);
    gBgScrollShadow[0][0] = 0;
    gBgScrollShadow[0][1] = 0;
    bg0 = &title->bgBackdrop;
    bg0->tileGfx.dstAddr = BG_CHAR_ADDR(0);
    bg0->tileGfx.animId = 0;
    bg0->vramMap = BG_SCREEN_ADDR(23);
    bg0->reserved18 = 0;
    bg0->reserved1A = 0;
    bg0->mapAssetId = TILEMAP_TITLE_SCREEN_BG0;
    bg0->srcTileX = 0;
    bg0->srcTileY = 0;
    bg0->destTileX = 0;
    bg0->destTileY = 0;
    bg0->viewTilesX = 240 / TILE_WIDTH;
    bg0->viewTilesY = 160 / TILE_WIDTH;
    bg0->paletteOffset = 0;
    bg0->flags = BGLAYER_FLAG_AFFINE_HINT | BGLAYER_FLAGS_SLOT(0);
    BgLayer_RenderTilemap(bg0);

    gDisplayControl |= DISPCNT_BG1_ON;
    gBgControlRegs[1] = BGCNT_SCREENBASE(31) | BGCNT_CHARBASE(2) | BGCNT_256COLOR | BGCNT_PRIORITY(2);
    gBgScrollShadow[1][0] = -20;
    gBgScrollShadow[1][1] = -8;
    bg1 = &title->bgLogoLayer;
    bg1->tileGfx.dstAddr = BG_CHAR_ADDR(2);
    bg1->tileGfx.animId = 0;
    bg1->vramMap = BG_SCREEN_ADDR(31);
    bg1->reserved18 = 0;
    bg1->reserved1A = 0;
    bg1->mapAssetId = kTitleScreenTilemapIds[(index2 = index * 4) + 0]; // TODO: This has got to be fake-matched!
    bg1->srcTileX = 0;
    bg1->srcTileY = 0;
    bg1->destTileX = 0;
    bg1->destTileY = 0;
    bg1->viewTilesX = 200 / TILE_WIDTH;
    bg1->viewTilesY = 80 / TILE_WIDTH;
    bg1->paletteOffset = 0;
    bg1->flags = BGLAYER_FLAG_AFFINE_HINT | BGLAYER_FLAGS_SLOT(1);
    BgLayer_RenderTilemap(bg1);

    // In DISPCNT_MODE_1 -> BG2 is affine background
    gDisplayControl |= DISPCNT_BG2_ON;
    gBgControlRegs[2] = BGCNT_SCREENBASE(29) | BGCNT_CHARBASE(3) | BGCNT_AFF256x256 | BGCNT_256COLOR | 0xD | BGCNT_PRIORITY(1);
    gBgScrollShadow[2][0] = 0;
    gBgScrollShadow[2][1] = 0;
    bg2 = &title->bgFrontLayer;
    bg2->tileGfx.dstAddr = BG_CHAR_ADDR(3);
    bg2->tileGfx.animId = 0;
    bg2->vramMap = BG_SCREEN_ADDR(29);
    bg2->reserved18 = 0;
    bg2->reserved1A = 0;
    bg2->mapAssetId = kTitleScreenTilemapIds[index * 4 + 1];
    bg2->srcTileX = 0;
    bg2->srcTileY = 0;
    bg2->destTileX = 0;
    bg2->destTileY = 0;
    bg2->viewTilesX = 64 / TILE_WIDTH;
    bg2->viewTilesY = 80 / TILE_WIDTH;
    bg2->paletteOffset = 0;
    bg2->flags = BGLAYER_FLAG_AFFINE_HINT | BGLAYER_FLAGS_SLOT(2);
    BgLayer_RenderTilemap(bg2);
}

void TitleScreen_TaskMainWithFade(void)
{
    TitleScreenScene *title = TASK_PAYLOAD(gRunningTask);

    gDisplayControl |= DISPCNT_WIN0_ON;
    gWindowRegs[0] = WIN_RANGE(0, DISPLAY_WIDTH);
    gWindowRegs[2] = WIN_RANGE(0, DISPLAY_HEIGHT);
    gWindowRegs[4] = 0x22;
    gWindowRegs[5] = 0;
    if (title->fadeKind == TFM_FAST_FADE || title->fadeKind == TITLE_FADE_SLOW_IN) {
        gBlendRegs.ctrlBits = 0x3FBF;
        gBlendRegs.fadeAmount = 0x10;
        title->fadeKind = 3;
        title->qFadeY = 0x1000;
        title->qLogoScale = 0x40000;
    } else if (title->fadeKind == TITLE_FADE_NONE) {
        gBlendRegs.ctrlBits = 0x3FFF;
        gBlendRegs.fadeAmount = 0x10;
        title->fadeKind = 3;
        title->qFadeY = 0x1000;
        title->qLogoScale = 0x40000;
    }
    TitleScreen_UpdateLogoAffine(title);

    if (gBlendRegs.fadeAmount) {
        gBlendRegs.fadeAmount = I(title->qFadeY);
        title->qFadeY -= title->qFadeSpeed;

        if (START_BUTTON & gKeysDown) {
            gBlendRegs.fadeAmount = 0;
            title->qFadeSpeed = 0x100;
            gRunningTask->entryFn = TitleScreen_TaskMainFadeless;
        }
    } else {
        gBlendRegs.fadeAmount = 0;
        if ((u32)title->qFadeSpeed > 0xFFU) {
            gRunningTask->entryFn = TitleScreen_TaskWaitForStart;
        } else {
            gWindowRegs[4] = 0x26;
            gBlendRegs.ctrlBits = 0x2244;
            title->qAlphaIndex = 0;
            gBlendRegs.alphaWeights = kTitleScreenAlphaRamp[0];
            gRunningTask->entryFn = TitleScreen_TaskLogoZoom;
        }
    }
}

void TitleScreen_TaskFadeToMenu(void)
{
    TitleScreenScene *title = TASK_PAYLOAD(gRunningTask);
    gBlendRegs.ctrlBits = 0x3FFF;
    if (title->fadeKind == 0) {
        gBlendRegs.fadeAmount = 0;
        title->fadeKind = 2;
        title->qFadeY = 0;
    }
    if ((s32)(s16)title->blinkTimer > 7) {
        title->blinkTimer = 0;
    }
    if ((s32)(s16)title->blinkTimer > 1) {
        TitleScreen_DisplayPressStart(title);
    }
    TitleScreen_DisplayFooter(title);
    title->holdTimer -= 1;
    title->blinkTimer += 1;
    if (gBlendRegs.fadeAmount < 0xF) {
        gBlendRegs.fadeAmount = (u16)((u16)title->qFadeY >> 8);
        title->qFadeY += 0x100;
    } else {
        Game_StartMainMenu(0, 1);
        Tasks_Kill(gRunningTask);
    }
}

void TitleScreen_TaskHoldAfterAnnouncer(void)
{
    TitleScreenScene *title = TASK_PAYLOAD(gRunningTask);
    u16 holdRemaining;

    TitleScreen_DisplayFooter(title);
    if ((title->fadeKind == 0) && (gBlendRegs.fadeAmount != 0)) {
        gBlendRegs.fadeAmount = (u16)((u16)title->qFadeY >> 8);
        title->qFadeY -= Q(1);
    }
    holdRemaining = title->holdTimer;
    if (holdRemaining != 0) {
        title->holdTimer = holdRemaining - 1;
        return;
    }
    gRunningTask->entryFn = TitleScreen_TaskWaitForStart;
}

void TitleScreen_TaskLogoZoom(void)
{
    TitleScreenScene *title = TASK_PAYLOAD(gRunningTask);
    s32 qScaleNext;
    u16 unusedA;
    u16 unusedB;
    u8 doneCount;

    doneCount = 0;
    qScaleNext = title->qLogoScale - Q(32);
    title->qLogoScale = qScaleNext;
    if (qScaleNext < 0x10000) {
        title->qLogoScale = 0x10000;
        doneCount = 1;
    }
    if (((u32)(title->qAlphaIndex >> 8) > 0xFU)) {
        title->qAlphaIndex = 0x1000;
        doneCount += 1;
    } else {
        title->qAlphaIndex += 0x100;
        if (I(title->qAlphaIndex) > 0x10U) {
            title->qAlphaIndex = 0x1000;
            doneCount += 1;
        }
    }
    gBlendRegs.alphaWeights = kTitleScreenAlphaRamp[I(title->qAlphaIndex)];
    TitleScreen_UpdateLogoAffine(title);
    if ((u32)doneCount > 1) {
        title->shakeIndex = 0;
        gRunningTask->entryFn = TitleScreen_TaskLogoShake;
    }
}

void TitleScreen_TaskLogoShake(void)
{
    TitleScreenScene *title = TASK_PAYLOAD(gRunningTask);
    s32 shakeScale;
    u8 unusedByte;

    gBgScrollShadow[1][0] = -20 - kTitleScreenShakeOffsetX[title->shakeIndex];
    gBgScrollShadow[1][1] = -8 - kTitleScreenShakeOffsetY[title->shakeIndex];
    shakeScale = (s32)(title->qLogoScale << 8) >> 0x10;
    BgLayer_ComputeAffineReg(0U, (s16)shakeScale, (s16)shakeScale, 0x20, 0x28, (s16)(kTitleScreenShakeOffsetX[title->shakeIndex] + 0xB4),
                     (s16)(kTitleScreenShakeOffsetY[title->shakeIndex] + 0x30), gBgAffineParams);

    if (++title->shakeIndex > 9U) {
        gDisplayControl |= DISPCNT_WIN0_ON;
        gWindowRegs[0] = WIN_RANGE(0, DISPLAY_WIDTH);
        gWindowRegs[2] = WIN_RANGE(0, DISPLAY_HEIGHT);
        gWindowRegs[4] |= 0x26;
        gBlendRegs.ctrlBits = 0x3FBF;
        gBlendRegs.fadeAmount = 0;
        title->fadeKind = 3;
        title->qFadeY = 0;
        title->qFadeSpeed = 0x200;
        gRunningTask->entryFn = TitleScreen_TaskFlashToWhite;
    }
}

void TitleScreen_TaskFlashToWhite(void)
{
    TitleScreenScene *title = TASK_PAYLOAD(gRunningTask);
    TitleScreen_UpdateLogoAffine(title);
    if ((u32)gBlendRegs.fadeAmount <= 0xEU) {
        gBlendRegs.fadeAmount = (u16)((u16)title->qFadeY >> 8);
        title->qFadeY += title->qFadeSpeed;
        return;
    }
    gBlendRegs.fadeAmount = 0xF;
    title->qFadeY = 0xF00;
    gWindowRegs[4] |= 0x33;
    gRunningTask->entryFn = TitleScreen_TaskMainFadeless;
}

void TitleScreen_TaskMainFadeless(void)
{
    TitleScreenScene *title = TASK_PAYLOAD(gRunningTask);
    u8 lang = title->language;
    u32 index = (lang == LANG_JA) ? 0 : 1;
    BgLayerState *bg1;
    gDisplayControl &= ~DISPCNT_BG2_ON;
    gDisplayControl |= DISPCNT_BG1_ON;
    gBgControlRegs[1] = BGCNT_SCREENBASE(31) | BGCNT_256COLOR | BGCNT_CHARBASE(2) | BGCNT_PRIORITY(2);
    gBgScrollShadow[1][0] = -0x14;
    gBgScrollShadow[1][1] = -8;

    bg1 = &title->bgLogoLayer;
    bg1->tileGfx.dstAddr = BG_CHAR_ADDR(2);
    bg1->tileGfx.animId = 0;
    bg1->vramMap = BG_SCREEN_ADDR(31);
    bg1->reserved18 = 0;
    bg1->reserved1A = 0;
    bg1->mapAssetId = kTitleScreenTilemapIds[index * 4 + 2];
    bg1->srcTileX = 0;
    bg1->srcTileY = 0;
    bg1->destTileX = 0;
    bg1->destTileY = 0;
    bg1->viewTilesX = 200 / TILE_WIDTH;
    bg1->viewTilesY = 80 / TILE_WIDTH;
    bg1->paletteOffset = 0;
    bg1->flags = 5;
    BgLayer_RenderTilemap(bg1);

    gDisplayControl |= DISPCNT_WIN0_ON;
    gWindowRegs[0] = WIN_RANGE(0, DISPLAY_WIDTH);
    gWindowRegs[2] = WIN_RANGE(0, DISPLAY_HEIGHT);
    gWindowRegs[4] |= 0x26;
    gBlendRegs.ctrlBits = 0x3FBF;
    gBlendRegs.fadeAmount = 0xF;
    title->qFadeY = 0xF00;
    gWindowRegs[4] |= 0x33;
    gRunningTask->entryFn = TitleScreen_TaskAnnouncer;
}

void TitleScreen_TaskAnnouncer(void)
{
    TitleScreenScene *title = TASK_PAYLOAD(gRunningTask);
    u16 unusedValue;
    u16 bldYValue;

    if ((u32)title->qFadeSpeed > 0xFFU) {
        TitleScreen_DisplayFooter(title);
    }
    bldYValue = gBlendRegs.fadeAmount;
    if (bldYValue == 0) {
        gBlendRegs.fadeAmount = bldYValue;
        title->holdTimer = 0x3C;
        title->fadeKind = bldYValue;
        gRunningTask->entryFn = TitleScreen_TaskHoldAfterAnnouncer;
        m4aSongNumStart(SFX_VOICE_ANNOUNCER_SONIC_ADVANCE_3);
        return;
    }
    gBlendRegs.fadeAmount = (u16)((u16)title->qFadeY >> 8);
    title->qFadeY -= title->qFadeSpeed;
    if (title->qFadeY > Q(15)) {
        title->qFadeY = 0;
    }
    if (START_BUTTON & gKeysDown) {
        title->holdTimer = 0x3C;
        title->fadeKind = 0;
        gRunningTask->entryFn = TitleScreen_TaskHoldAfterAnnouncer;
    }
}

void TitleScreen_TaskWaitForStart(void)
{
    TitleScreenScene *title = TASK_PAYLOAD(gRunningTask);
    u16 unusedA;
    u16 unusedB;
    u8 unusedC;

    TitleScreen_DisplayFooter(title);
    if ((s32)(s16)title->blinkTimer > 0x5A) {
        title->blinkTimer = 0;
    }
    if ((s32)(s16)title->blinkTimer > 0x1D) {
        TitleScreen_DisplayPressStart(title);
    }
    TitleScreen_DisplayFooter(title);

    if (START_BUTTON & gKeysDown) {
        m4aSongNumStart(SFX_SELECT);
        title->idleTimer = 25;
        title->blinkTimer = 2;
        gRunningTask->entryFn = TitleScreen_TaskStartPressed;
        return;
    }

    if (title->idleTimer >= DURATION_FRAMES(0, 10)) {
        Game_StartDemo();
        return;
    }

    if ((title->idleTimer > DURATION_FRAMES(0, 1)) && (R_BUTTON & gKeysDown)) {
        if ((u32)title->colorLabelTimer <= 0xB3U) {
            if (++gStageData.paletteMode > COLOR_MODE_GB_PLAYER) {
                gStageData.paletteMode = COLOR_MODE_GBA;
            }
        }
        title->colorLabelTimer = 0;
        title->idleTimer = 0;
        TitleScreen_ApplyColorFilter(title);
        MPlayStop(gMPlayTable->info);
        m4aSongNumStop(SFX_VOICE_ANNOUNCER_SONIC_ADVANCE_3);
        m4aSongNumStart(SFX_SELECT);
    }

    if ((u32)title->colorLabelTimer <= 0xB3U) {
        TitleScreen_DisplayColorLabel(title);
        title->colorLabelTimer += 1;
    }
    title->idleTimer += 1;
    title->blinkTimer += 1;
}

void TitleScreen_DisplayColorLabel(TitleScreenScene *title)
{
    u32 index = (title->language == LANG_JA) ? 0 : 1;
    SpriteInstance *s = &title->sprPrompt;

    s->animId = kTitleScreenColorLabelTiles[gStageData.paletteMode + index * 0x4].animId;
    s->variant = kTitleScreenColorLabelTiles[gStageData.paletteMode + index * 0x4].variant;
    s->x = I(title->qColorLabelX);
    s->y = I(title->qColorLabelY);

    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

// TODO: Cleanup!
void TitleScreen_ApplyColorFilter(TitleScreenScene *title)
{
    PaletteFilterChannelAdjust rgbVals[5];
    PaletteFilterChannelAdjust *rgb = &rgbVals[0];
    PaletteFilterChannelAdjust *rgbB;
    PaletteFilterChannelAdjust *pRgb1;
    PaletteFilterChannelAdjust *pRgb2;
    u8 *src;
    s32 unusedSlot;
    BgLayerState *bg;
    rgb->redAdjust = kTitleScreenContrastRgb[gStageData.paletteMode][0];
    rgb->greenAdjust = kTitleScreenContrastRgb[gStageData.paletteMode][1];
    rgb->blueAdjust = kTitleScreenContrastRgb[gStageData.paletteMode][2];
    pRgb1 = &rgbVals[1];
    pRgb1->redAdjust = kTitleScreenOffsetRgb[gStageData.paletteMode][0];
    pRgb1->greenAdjust = kTitleScreenOffsetRgb[gStageData.paletteMode][1];
    pRgb1->blueAdjust = kTitleScreenOffsetRgb[gStageData.paletteMode][2];
    pRgb2 = &rgbVals[2];
    src = kTitleScreenGammaRgb;
    pRgb2[0] = *(PaletteFilterChannelAdjust *)&src[gStageData.paletteMode * 12 + 0];
    pRgb2[1] = *(PaletteFilterChannelAdjust *)&kTitleScreenGammaRgb[gStageData.paletteMode * 12 + 4];
    pRgb2[2] = *(PaletteFilterChannelAdjust *)&kTitleScreenGammaRgb[gStageData.paletteMode * 12 + 8];
    PaletteFilter_ResetRgbMap();
    PaletteFilter_ContrastRgbMap(&rgbVals[0]);
    PaletteFilter_OffsetRgbMap(pRgb1);
    PaletteFilter_GammaRgbMap(pRgb2);
    bg = &title->bgBackdrop;
    bg->flags = 0xC;
    BgLayer_RenderTilemap(bg);
    gCoreFlags |= 0x30000;
}

void TitleScreen_Relaunch(u8 param0)
{
    if (param0 == 0) {
        SceneSwitch_ResetToCallback(TitleScreen_CreateQuickFade, 0);
        return;
    } else if (param0 == 2) {
        SceneSwitch_ResetToCallback(TitleScreen_CreateFadeIn, 0);
        return;
    } else {
        SceneSwitch_ResetToCallback(TitleScreen_CreateNoFade, 0);
    }
}

void TitleScreen_CreateQuickFade(void) { TitleScreen_Create(TFM_FAST_FADE); }

void TitleScreen_CreateNoFade(void) { TitleScreen_Create(TITLE_FADE_NONE); }

void TitleScreen_CreateFadeIn(void) { TitleScreen_Create(TITLE_FADE_SLOW_IN); }

void TitleScreen_TaskStartPressed(void)
{
    TitleScreenScene *title = TASK_PAYLOAD(gRunningTask);
    u16 unusedA;
    u16 unusedB;

    TitleScreen_DisplayFooter(title);
    if ((s32)(s16)title->blinkTimer > 7) {
        title->blinkTimer = 0;
    }
    if ((s32)(s16)title->blinkTimer > 1) {
        TitleScreen_DisplayPressStart(title);
    }

    title->idleTimer--;
    title->blinkTimer++;

    if (title->idleTimer == 0) {
        title->fadeKind = 0;
        gRunningTask->entryFn = TitleScreen_TaskFadeToMenu;
    }
}

void TitleScreen_DisplayPressStart(TitleScreenScene *title)
{
    SpriteInstance *s = &title->sprLogo;
    s->x = I(title->qPressStartX);
    s->y = I(title->qPressStartY);
    SpriteDraw_Emit(s);
}

void TitleScreen_DisplayFooter(TitleScreenScene *title)
{
    SpriteInstance *s = &title->sprFooter;
    s->x = I(title->qFooterX);
    s->y = I(title->qFooterY);
    SpriteDraw_Emit(s);
}

void TitleScreen_UpdateLogoAffine(TitleScreenScene *title)
{
    s32 scale = I(title->qLogoScale);
    BgLayer_ComputeAffineReg(0U, scale, scale, 0x20, 0x28, 0xB4, 0x30, gBgAffineParams);
}

void TitleScreen_OnDestroy(TaskNode *t)
{
    if (gStageData.paletteMode != COLOR_MODE_GBA) {
        gCoreFlags |= (FLAGS_PALETTE_FILTER_BG | FLAGS_PALETTE_FILTER_OBJ);
    } else {
        gCoreFlags &= ~(FLAGS_PALETTE_FILTER_BG | FLAGS_PALETTE_FILTER_OBJ);
    }
}
