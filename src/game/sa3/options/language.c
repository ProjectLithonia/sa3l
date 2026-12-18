#include "global.h"
#include "core.h"
#include "flags.h"
#include "lib/m4a/m4a.h"
#include "game/save.h"
#include "constants/songs.h"

typedef struct {
    u8 language;
    u8 *activeFlagPtr;
    u8 reserved8;
    u8 pad09;
    s16 highlitButton;
    s16 *valuePtr;
    u8 pad10[0x4];
    PointS32 buttonPos[LANG_COUNT];
    PointS32 captionPos;
    PointS32 scrollTrackPos;
    PointU16 labelPos;
    PointS32 bgScrollPos;
    u8 *vramNext;
    SpriteInstance buttonSprites[LANG_COUNT];
    SpriteInstance controlsHintSprite;
    SpriteInstance cursorSprite;
    SpriteInstance captionSprite;
    BgLayerState bgPanel;
    BgLayerState bgBackdrop;
} LanguageSelectScreen; /* 0x24C */

void LanguageSelect_Open(s16 highlitButton, u8 *vramBase, s16 *valuePtr, u8 *activeFlagPtr);
void LanguageSelect_TaskMain(void);
void LanguageSelect_InitSprites(LanguageSelectScreen *lang);
void LanguageSelect_InitBackgrounds(LanguageSelectScreen *lang);
void LanguageSelect_DisplayButtons(LanguageSelectScreen *lang);
void LanguageSelect_DisplayCaption(LanguageSelectScreen *lang);
void LanguageSelect_DisplayLabel(LanguageSelectScreen *lang);
void LanguageSelect_DisplayCursor(LanguageSelectScreen *lang);
void LanguageSelect_OnDestroy(struct TaskNode *t);

extern const ColorBits kOptionsMenuBackdropPalette[256];

extern const TileLoadEntryAnimFirst kOptionsMenuCursorAnim;
extern const TileLoadEntryAnimFirst kOptionsControlsHintTiles[6];
extern const TileLoadEntryAnimFirst kLanguageSelectCaptionAnims[2];
extern const TileLoadEntryAnimFirst kLanguageSelectButtonAnims[6];
extern const TileLoadEntryAnimFirst kLanguageSelectLabelAnims[7];

void LanguageSelect_DisplayButtons(LanguageSelectScreen *lang);
void LanguageSelect_DisplayLabel(LanguageSelectScreen *lang);
void LanguageSelect_DisplayCaption(LanguageSelectScreen *lang);
void LanguageSelect_DisplayCursor(LanguageSelectScreen *lang);

void LanguageSelect_Open(s16 highlitButton, u8 *vramBase, s16 *valuePtr, u8 *activeFlagPtr)
{
    u8 i;
    LanguageSelectScreen *lang;
    struct TaskNode *t = Tasks_Spawn(LanguageSelect_TaskMain, sizeof(LanguageSelectScreen), 0x100U, 0U, LanguageSelect_OnDestroy);

    if (valuePtr == NULL) {
        gBgScrollShadow[1][0] = 0;
        gBgScrollShadow[1][1] = -10;
    }

    lang = TASK_PAYLOAD(t);
    lang->activeFlagPtr = activeFlagPtr;
    lang->highlitButton = highlitButton;
    lang->valuePtr = valuePtr;
    lang->reserved8 = 0;

    for (i = 0; i < ARRAY_COUNT(lang->buttonPos); i++) {
        lang->buttonPos[i].x = 40 - gBgScrollShadow[1][0];
        lang->buttonPos[i].y = 38 - gBgScrollShadow[1][1];
    }

    lang->captionPos.x = -gBgScrollShadow[1][0];
    lang->captionPos.y = -gBgScrollShadow[1][1];
    lang->labelPos.x = -gBgScrollShadow[1][0] + 100;
    lang->labelPos.y = -gBgScrollShadow[1][1];
    lang->scrollTrackPos.x = -gBgScrollShadow[1][0];
    lang->scrollTrackPos.y = -gBgScrollShadow[1][1];
    lang->vramNext = vramBase;
    lang->language = ACTIVE_SAVE_PTR->language;
    *lang->valuePtr = ACTIVE_SAVE_PTR->language;
    lang->highlitButton = ACTIVE_SAVE_PTR->language;

    LanguageSelect_InitSprites(lang);

    if (valuePtr == NULL) {
        LanguageSelect_InitBackgrounds(lang);
        CpuFastCopy(kOptionsMenuBackdropPalette, gObjPaletteShadow, sizeof(kOptionsMenuBackdropPalette));
        gCoreFlags |= SYS_FLAG_OBJ_PAL_DIRTY;
    }
}

void LanguageSelect_InitBackgrounds(LanguageSelectScreen *lang)
{
    gDisplayControl = DISPCNT_OBJ_ON | DISPCNT_BG0_ON | DISPCNT_BG1_ON | DISPCNT_OBJ_1D_MAP | DISPCNT_MODE_1;

    gBgControlRegs[0] = BGCNT_SCREENBASE(6) | BGCNT_CHARBASE(0) | BGCNT_PRIORITY(3) | BGCNT_16COLOR | BGCNT_TXT256x256;
    gBgScrollShadow[0][0] = 0;
    gBgScrollShadow[0][1] = 0;

    {
        BgLayerState *bg = &lang->bgBackdrop;
        bg->tileGfx.dstAddr = (void *)BG_VRAM;
        bg->tileGfx.animId = 0;
        bg->vramMap = BG_SCREEN_ADDR(6);
        bg->reserved18 = 0;
        bg->reserved1A = 0;
        bg->mapAssetId = 349;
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

    gBgControlRegs[1] = BGCNT_SCREENBASE(30) | BGCNT_CHARBASE(1) | BGCNT_PRIORITY(2) | BGCNT_16COLOR | BGCNT_TXT256x256 | BGCNT_TXT512x256;
    gBgScrollShadow[1][0] = 0;
    gBgScrollShadow[1][1] = -10;

    {
        BgLayerState *bg;
        bg = &lang->bgPanel;
        bg->tileGfx.dstAddr = BG_CHAR_ADDR(1);
        bg->tileGfx.animId = 0;
        bg->vramMap = BG_SCREEN_ADDR(30);
        bg->reserved18 = 0;
        bg->reserved1A = 0;
        bg->mapAssetId = 350;
        bg->srcTileX = 0;
        bg->srcTileY = 0;
        bg->destTileX = 0;
        bg->destTileY = 0;
        bg->viewTilesX = DISPLAY_WIDTH / TILE_WIDTH;
        bg->viewTilesY = DISPLAY_HEIGHT / TILE_WIDTH;
        bg->paletteOffset = 0;
        bg->flags = 1;
        BgLayer_RenderTilemap(bg);
    }
}

void LanguageSelect_InitSprites(LanguageSelectScreen *lang)
{
    u8 i;
    SpriteInstance *s = &lang->captionSprite;
    s->tiles = lang->vramNext;
    lang->vramNext += 0x640;
    s->animId = kLanguageSelectLabelAnims[lang->language].animId;
    s->variant = kLanguageSelectLabelAnims[lang->language].variant;
    s->lastVariantId = -1;
    s->x = I(lang->labelPos.x);
    s->y = I(lang->labelPos.y);
    s->oamOrderBits = 0;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0;
    s->hitboxSlots[0].index = -1;
    SpriteAnim_Step(s);

    for (i = 0; i < 6; i++) {
        SpriteInstance *s = &lang->buttonSprites[i];
        s->tiles = lang->vramNext;
        lang->vramNext += kLanguageSelectButtonAnims[i].tileCount * TILE_SIZE_4BPP;
        s->animId = kLanguageSelectButtonAnims[i].animId;
        s->variant = kLanguageSelectButtonAnims[i].variant;
        s->lastVariantId = -1;
        s->x = I(lang->buttonPos[i].x);
        s->y = I(lang->buttonPos[i].y);
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(1);
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        s->hitboxSlots[0].index = -1;
        SpriteAnim_Step(s);
    }

    {
        SpriteInstance *s = &lang->controlsHintSprite;
        u16 index = (lang->language) ? 1 : 0;
        s->tiles = lang->vramNext;
        if (lang->valuePtr == NULL) {
            lang->vramNext += 42 * TILE_SIZE_4BPP;
            s->animId = kLanguageSelectCaptionAnims[index].animId;
            s->variant = kLanguageSelectCaptionAnims[index].variant;
        } else {
            lang->vramNext += 45 * TILE_SIZE_4BPP;
            s->animId = kOptionsControlsHintTiles[lang->language].animId;
            s->variant = kOptionsControlsHintTiles[lang->language].variant;
        }
        s->lastVariantId = -1;
        s->x = I(lang->captionPos.x);
        s->y = I(lang->captionPos.y);
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        s->hitboxSlots[0].index = -1;
        SpriteAnim_Step(s);
    }

    {
        SpriteInstance *s = &lang->cursorSprite;
        s->tiles = lang->vramNext;
        lang->vramNext += kOptionsMenuCursorAnim.tileCount * TILE_SIZE_4BPP;
        s->animId = kOptionsMenuCursorAnim.animId;
        s->variant = kOptionsMenuCursorAnim.variant;
        s->lastVariantId = -1;
        s->x = lang->buttonPos[lang->highlitButton].x - 1;
        s->y = lang->buttonPos[lang->highlitButton].y + ((u16)lang->highlitButton * 0x10) + 1;
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        s->hitboxSlots[0].index = -1;
        SpriteAnim_Step(s);
    }

    gDisplayControl |= DISPCNT_WIN0_ON;

    gWindowRegs[0] = WIN_RANGE(0, DISPLAY_WIDTH);
    gWindowRegs[2] = WIN_RANGE(0, DISPLAY_HEIGHT);
    gWindowRegs[4] |= 0x3F;
    gWindowRegs[5] |= 0x1F;
    gBlendRegs.ctrlBits = 0x3FFF;
    gBlendRegs.fadeAmount = 0;
}

void LanguageSelect_UpdatePositions(LanguageSelectScreen *lang);
extern void NameEntry_Create(u8);

void LanguageSelect_TaskMain(void)
{
    LanguageSelectScreen *lang = TASK_PAYLOAD(gRunningTask);
    s16 *unusedPtrA;
    s16 *unusedPtrB;
    s16 unusedValue;
    s32 unusedValue2;
    u16 unusedWord;

    LanguageSelect_UpdatePositions(lang);

    if ((gBgScrollShadow[1][0] == 0) && (9 & gKeysDown)) {
        m4aSongNumStart(SFX_SELECT);

        if (lang->valuePtr == NULL) {
            ACTIVE_SAVE_PTR->language = (u8)(u16)lang->highlitButton;
            NameEntry_Create(0);
            Tasks_Kill(gRunningTask);
            lang->reserved8 = 1;
            *lang->activeFlagPtr = 0;
            return;
        }
    }

    if ((gBgScrollShadow[1][0] <= -200) && (lang->scrollTrackPos.x <= -gBgScrollShadow[1][0])) {
        *lang->activeFlagPtr = 0;
        Tasks_Kill(gRunningTask);
        return;
    }

    lang->scrollTrackPos.x = 0 - gBgScrollShadow[1][0];
    if ((gBgScrollShadow[1][0] == 0) && (*lang->activeFlagPtr != 0) && (0xC0 & gKeysAutoRepeat)) {
        m4aSongNumStart(SFX_DPAD_SELECT);
        if (0x40 & gKeysAutoRepeat) {
            if (lang->highlitButton == 0) {
                lang->highlitButton = 5;
            } else {
                lang->highlitButton -= 1;
            }
        } else if (0x80 & gKeysAutoRepeat) {
            if (lang->highlitButton == 5) {
                lang->highlitButton = 0;
            } else {
                lang->highlitButton += 1;
            }
        }
        if (lang->valuePtr != NULL) {
            *lang->valuePtr = (s16)(u16)lang->highlitButton;
        }
    }

    if (lang->valuePtr == NULL) {
        lang->bgScrollPos.x += 0x180;
        lang->bgScrollPos.y -= 0x180;
        gBgScrollShadow[0][0] = I(lang->bgScrollPos.x);
        gBgScrollShadow[0][1] = I(lang->bgScrollPos.y);
    }
    LanguageSelect_DisplayButtons(lang);
    LanguageSelect_DisplayLabel(lang);
    LanguageSelect_DisplayCaption(lang);
    LanguageSelect_DisplayCursor(lang);
}

void LanguageSelect_DisplayButtons(LanguageSelectScreen *lang)
{
    SpriteInstance *s;
    s32 unusedValue;
    u8 unusedByte;
    u8 i;
    u8 selected;
    void *unusedPtr;

    if (lang->valuePtr == NULL) {
        selected = lang->highlitButton;
    } else {
        selected = *lang->valuePtr;
    }

    for (i = 0; i < 6; i++) {
        s = &lang->buttonSprites[i];
        s->animId = kLanguageSelectButtonAnims[i].animId;
        s->variant = kLanguageSelectButtonAnims[i].variant;
        s->x = lang->buttonPos[i].x;
        s->y = lang->buttonPos[i].y + i * 0x10;
        if (i != selected) {
            s->paletteSlot = 1;
        } else {
            s->paletteSlot = 0;
        }
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void LanguageSelect_DisplayCaption(LanguageSelectScreen *lang)
{
    SpriteInstance *s;
    u16 *unusedPtr;
    u8 selected;
    u8 index;

    if (lang->valuePtr == NULL) {
        selected = lang->highlitButton;
    } else {
        selected = *lang->valuePtr;
    }
    index = selected ? 1 : 0;
    s = &lang->controlsHintSprite;
    if (lang->valuePtr == NULL) {
        s->animId = kLanguageSelectCaptionAnims[index].animId;
        s->variant = kLanguageSelectCaptionAnims[index].variant;
    } else {
        s->animId = kOptionsControlsHintTiles[*lang->valuePtr].animId;
        s->variant = kOptionsControlsHintTiles[*lang->valuePtr].variant;
    }
    s->x = lang->captionPos.x;
    s->y = lang->captionPos.y;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void LanguageSelect_DisplayLabel(LanguageSelectScreen *lang)
{
    SpriteInstance *s;
    u8 selected;
    s16 *valuePtr = lang->valuePtr;

    if (valuePtr == NULL) {
        selected = lang->highlitButton;
    } else {
        selected = *valuePtr;
    }

    s = &lang->captionSprite;
    s->animId = kLanguageSelectLabelAnims[selected].animId;
    s->variant = kLanguageSelectLabelAnims[selected].variant;
    s->x = (s16)lang->labelPos.x;
    s->y = (s16)lang->labelPos.y;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void LanguageSelect_DisplayCursor(LanguageSelectScreen *lang)
{
    SpriteInstance *s;
    if (lang->valuePtr != NULL) {
        s = &lang->cursorSprite;
        s->x = lang->buttonPos[*lang->valuePtr].x - 1;
        s->y = lang->buttonPos[*lang->valuePtr].y + ((u16)*lang->valuePtr * 0x10) + 1;
        SpriteDraw_Emit(&lang->cursorSprite);
        return;
    } else {
        s = &lang->cursorSprite;
        s->x = lang->buttonPos[lang->highlitButton].x - 1;
        s->y = lang->buttonPos[lang->highlitButton].y + ((u16)lang->highlitButton * 0x10) + 1;
        SpriteDraw_Emit(s);
    }
}

void LanguageSelect_OnDestroy(TaskNode *t) { }

void LanguageSelect_UpdatePositions(LanguageSelectScreen *lang)
{
    s32 unusedValue;
    u8 i;

    for (i = 0; i < 6; i++) {
        lang->buttonPos[i].x = 0x28 - gBgScrollShadow[1][0];
        lang->buttonPos[i].y = 0x26 - gBgScrollShadow[1][1];
    }

    lang->captionPos.x = 120 - gBgScrollShadow[1][0];
    lang->captionPos.y = 140 - gBgScrollShadow[1][1];
    lang->labelPos.x = 120 - gBgScrollShadow[1][0];
    lang->labelPos.y = 26 - gBgScrollShadow[1][1];
}
