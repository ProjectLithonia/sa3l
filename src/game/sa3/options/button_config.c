#include "global.h"
#include "core.h"
#include "flags.h"
#include "lib/m4a/m4a.h"
#include "game/player_controls.h"
#include "game/save.h"
#include "palette_filter.h"
#include "constants/songs.h"

typedef struct {
    u8 language;
    u8 hasPendingEdit;
    u8 blinkPhase;
    u8 blinkInterval;
    u8 isCommitted;
    u8 *activeFlagPtr;
    u16 buttonActions[3][3]; // TODO: Not sure whether this is a 2D array of three [3]-arrays
    s16 highlitButton;
    s16 draftAction;
    u16 blinkTimer;
    PointS32 spritePos[2][3];
    s32 controlsPosX;
    s32 controlsPosY;
    s32 scrollTrackX;
    s32 reserved60;
    u16 headlinePosX;
    u16 headlinePosY;
    u8 *vramNext;
    SpriteInstance actionLabelSprites[3];
    SpriteInstance buttonIconSprites[3];
    SpriteInstance controlHintSprites[2];
    SpriteInstance cursorSprites[2];
    SpriteInstance highlightSprite;
    SpriteInstance headlineSprite;
} ButtonConfigScreen; /* 0x24C */

void ButtonConfig_Open(s16 highlitButton, u8 *vramBase, s16 *unusedValuePtr, u8 *activeFlag);

void ButtonConfig_InitSprites(ButtonConfigScreen *config);
void ButtonConfig_TaskMain(void);
void ButtonConfig_UpdateUiPositions(ButtonConfigScreen *config);
void ButtonConfig_RenderActionLabels(ButtonConfigScreen *config);
void ButtonConfig_RenderButtonIcons(ButtonConfigScreen *config);
void ButtonConfig_RenderControlHints(ButtonConfigScreen *config);
void ButtonConfig_RenderCursor(ButtonConfigScreen *config);
void ButtonConfig_OnDestroy(TaskNode *t);
void ButtonConfig_RenderHeadline(ButtonConfigScreen *config);
void ButtonConfig_RenderButtonHighlight(ButtonConfigScreen *config);

extern const TileLoadEntryAnimFirst kOptionsControlsHintTiles[6];
extern const TileLoadEntryAnimFirst kButtonConfigResetHintTiles[6];
extern const TileLoadEntryAnimFirst kButtonConfigActionLabelTiles[23];
extern const TileLoadEntryAnimFirst kButtonConfigButtonIconTiles[3];
extern const TileLoadEntryAnimFirst kButtonConfigHeadlineTiles[6];
extern const TileLoadEntryAnimFirst kButtonConfigCursorTiles[2];
extern const TileLoadEntryAnimFirst kButtonConfigHighlightTile;
extern ColorBits kButtonConfigPaletteNormal[16];
extern ColorBits kButtonConfigPaletteBlink[16];
extern u16 kButtonConfigButtonMasks[3];
extern const TileLoadEntryAnimFirst kNameEntryNameFrameTile;

void ButtonConfig_Open(s16 highlitButton, u8 *vramBase, s16 *unusedValuePtr, u8 *activeFlag)
{
    u16 buttonMasks[3] = { ACTIVE_SAVE_PTR->padBindings.keyJump, ACTIVE_SAVE_PTR->padBindings.attack, ACTIVE_SAVE_PTR->padBindings.keyTrick };
    u8 actionIndices[3] = { 0, 1, 2 };
    u8 i;
    struct TaskNode *t;
    ButtonConfigScreen *config;

#ifndef NON_MATCHING
    // TODO: Fake-match: shifts agbcc GCSE hash table size to match [sp, #0x18..0x2c] spill slot order
    // (dead-code-eliminated by flow after GCSE; emits 0 instructions)
    i = 0; i = 1; i = 2; i = 3; i = 4; i = 5; i = 6; i = 7;
    i = 8; i = 9; i = 10; i = 11; i = 12; i = 13; i = 14; i = 15;
    i = 16; i = 17; i = 18; i = 19; i = 20; i = 21; i = 22; i = 23;
    i = 24; i = 25; i = 26; i = 27; i = 28; i = 29; i = 30; i = 31;
    i = 32; i = 33; i = 34; i = 35; i = 36; i = 37; i = 38; i = 39;
    i = 40;
#endif
    t = Tasks_Spawn(ButtonConfig_TaskMain, sizeof(ButtonConfigScreen), 0x100U, 0U, ButtonConfig_OnDestroy);
    config = TASK_PAYLOAD(t);

    config->highlitButton = highlitButton;
    config->activeFlagPtr = activeFlag;
    config->draftAction = 0;
    config->hasPendingEdit = 0;
    config->blinkInterval = 2;
    config->blinkPhase = 0;
    config->blinkTimer = 0;
    config->isCommitted = 1;

    for (i = 0; i < ARRAY_COUNT(buttonMasks); i++) {
        switch (buttonMasks[i]) {
            case A_BUTTON:
                config->buttonActions[2][0] = actionIndices[i];
                break;

            case B_BUTTON:
                config->buttonActions[2][1] = actionIndices[i];
                break;

            case R_BUTTON:
                config->buttonActions[2][2] = actionIndices[i];
                break;
        }
    }

    config->draftAction = config->buttonActions[2][0];

    for (i = 0; i < ARRAY_COUNT(config->spritePos[0]); i++) {
        config->spritePos[0][i].x = 0x70 - gBgScrollShadow[1][0];
        config->spritePos[0][i].y = 0x2D - gBgScrollShadow[1][1];
        config->spritePos[1][i].x = config->spritePos[0][i].x - 0x46;
        config->spritePos[1][i].y = config->spritePos[0][i].y;
        config->buttonActions[0][i] = config->buttonActions[2][i];
        config->buttonActions[1][i] = config->buttonActions[2][i];
    }

    config->controlsPosX = -gBgScrollShadow[1][0];
    config->controlsPosY = -gBgScrollShadow[1][1];
    config->headlinePosX = -gBgScrollShadow[1][0] + 100;
    config->headlinePosY = -gBgScrollShadow[1][1];
    config->scrollTrackX = -gBgScrollShadow[1][0];
    config->reserved60 = -gBgScrollShadow[1][1];
    config->vramNext = vramBase;
    config->language = ACTIVE_SAVE_PTR->language;
    ButtonConfig_InitSprites(config);
}

void ButtonConfig_InitSprites(ButtonConfigScreen *config)
{
    PointS32 *unusedPos;
    s32 *unusedValues;
    SpriteInstance *unusedSprite;
    SpriteInstance *unusedSpriteB;
    TileLoadEntryAnimFirst *unusedTile;
    TileLoadEntryAnimFirst *unusedTileB;
    s32 unusedOffset;
    u16 unusedWord;
    u8 i;
    void *unusedPtr;

    {
        SpriteInstance *s = &config->headlineSprite;
        s->tiles = config->vramNext;
        config->vramNext += kButtonConfigHeadlineTiles[config->language].tileCount * TILE_SIZE_4BPP;
        s->animId = kButtonConfigHeadlineTiles[config->language].animId;
        s->variant = kButtonConfigHeadlineTiles[config->language].variant;
        s->lastVariantId = 0xFF;
        s->x = (s16)((u16)config->headlinePosX >> 8);
        s->y = (s16)((u16)config->headlinePosY >> 8);
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        s->hitboxSlots[0].index = -1;
        SpriteAnim_Step(s);
    }

    for (i = 0; i < ARRAY_COUNT(config->actionLabelSprites); i++) {
        {
            SpriteInstance *s = &config->actionLabelSprites[i];
            s->tiles = config->vramNext;
            config->vramNext += kButtonConfigActionLabelTiles[i + (config->language * 4)].tileCount * TILE_SIZE_4BPP;
            s->animId = kButtonConfigActionLabelTiles[i + (config->language * 4)].animId;
            s->variant = kButtonConfigActionLabelTiles[i + (config->language * 4)].variant;
            s->lastVariantId = -1;
            s->x = (config->spritePos[0][i].x >> 8);
            s->y = (config->spritePos[0][i].y >> 8);
            s->oamOrderBits = 0x40;
            s->scriptPos = 0;
            s->qFrameTimer = 0;
            s->playbackRate = 0x10;
            s->paletteSlot = 0;
            s->frameFlags = 0;
            s->hitboxSlots[0].index = -1;
            SpriteAnim_Step(s);
        }

        {
            SpriteInstance *s = &config->buttonIconSprites[i];
            s->tiles = config->vramNext;
            config->vramNext += kButtonConfigButtonIconTiles[i].tileCount * TILE_SIZE_4BPP;
            s->animId = kButtonConfigButtonIconTiles[i].animId;
            s->variant = kButtonConfigButtonIconTiles[i].variant;
            s->lastVariantId = -1;
            s->x = (config->spritePos[1][i].x >> 8);
            s->y = (config->spritePos[1][i].y >> 8);
            s->oamOrderBits = 0x40;
            s->scriptPos = 0;
            s->qFrameTimer = 0;
            s->playbackRate = 0x10;
            s->paletteSlot = 0;
            s->frameFlags = 0;
            s->hitboxSlots[0].index = -1;
            SpriteAnim_Step(s);
        }
    }

    for (i = 0; i < ARRAY_COUNT(config->cursorSprites); i++) {
        SpriteInstance *s = &config->cursorSprites[i];
        s->tiles = config->vramNext;
        unusedOffset = i * 8;
        config->vramNext += kButtonConfigCursorTiles[i].tileCount * TILE_SIZE_4BPP;
        s->animId = kButtonConfigCursorTiles[i].animId;
        s->variant = kButtonConfigCursorTiles[i].variant;
        s->lastVariantId = -1;
        s->x = config->spritePos[0][config->highlitButton].x - 8;
        s->y = config->spritePos[0][config->highlitButton].y + ((u16)config->highlitButton * 0x10) - 4;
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
        SpriteInstance *s = &config->highlightSprite;
        s->tiles = config->vramNext;
        config->vramNext += kButtonConfigHighlightTile.tileCount << 5;
        s->animId = kButtonConfigHighlightTile.animId;
        s->variant = kButtonConfigHighlightTile.variant;
        s->lastVariantId |= ~0;
        s->x = config->spritePos[0][config->highlitButton].x - 8;
        s->y = config->spritePos[0][config->highlitButton].y + ((u16)config->highlitButton * 0x10) - 4;
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        s->hitboxSlots[0].index = -1;
        SpriteAnim_Step(s);
    }

    for (i = 0; i < ARRAY_COUNT(config->controlHintSprites); i++) {
        SpriteInstance *s = &config->controlHintSprites[i];
        s->tiles = config->vramNext;
        if (i == 0) {
            config->vramNext += kOptionsControlsHintTiles[config->language].tileCount * TILE_SIZE_4BPP;
            s->animId = kOptionsControlsHintTiles[config->language].animId;
            s->variant = kOptionsControlsHintTiles[config->language].variant;
        } else {
            config->vramNext += kButtonConfigResetHintTiles[config->language].tileCount * TILE_SIZE_4BPP;
            s->animId = kButtonConfigResetHintTiles[config->language].animId;
            s->variant = kButtonConfigResetHintTiles[config->language].variant;
        }
        s->lastVariantId = -1;
        s->x = I(config->controlsPosX);
        s->y = I(config->controlsPosY);
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        s->hitboxSlots[0].index = -1;
        SpriteAnim_Step(s);
    }
}

void ButtonConfig_TaskMain(void)
{
    ButtonConfigScreen *config = TASK_PAYLOAD(gRunningTask);
    u8 i;

    ButtonConfig_UpdateUiPositions(config);
    ButtonConfig_RenderActionLabels(config);
    ButtonConfig_RenderHeadline(config);
    ButtonConfig_RenderControlHints(config);
    ButtonConfig_RenderButtonHighlight(config);
    ButtonConfig_RenderButtonIcons(config);
    ButtonConfig_RenderCursor(config);

    if (((s32)gBgScrollShadow[1][0] <= -200) && ((s64)(config->scrollTrackX) <= -gBgScrollShadow[1][0])) {
        config->isCommitted = 1;
        *config->activeFlagPtr = 0;
        if (0x20000 & gCoreFlags) {
            PaletteFilter_UploadObjThroughMap(kButtonConfigPaletteNormal, 0U, 0x10U);
        } else {
            DmaCopy16(3, kButtonConfigPaletteNormal, gObjPaletteShadow, 0x20);
            gCoreFlags |= SYS_FLAG_OBJ_PAL_DIRTY;
        }
        Tasks_Kill(gRunningTask);
        return;
    }

    config->scrollTrackX = -gBgScrollShadow[1][0];

    if (gBgScrollShadow[1][0] == 0) {
        if (A_BUTTON & gKeysDown) {
            u8 a = config->buttonActions[1][config->highlitButton];

            for (i = 0; i < 3; i++) {
                if (i != config->highlitButton) {
                    if (a == config->buttonActions[1][i]) {
                        config->buttonActions[1][i] = config->buttonActions[2][config->highlitButton];
                    }
                }
            }

            for (i = 0; i < 3; i++) {
                config->buttonActions[2][i] = config->buttonActions[1][i];

                switch (config->buttonActions[2][i]) {
                    case 0:
                        ACTIVE_SAVE_PTR->padBindings.keyJump = kButtonConfigButtonMasks[i];
                        break;
                    case 1:
                        ACTIVE_SAVE_PTR->padBindings.attack = kButtonConfigButtonMasks[i];
                        break;
                    case 2:
                        ACTIVE_SAVE_PTR->padBindings.keyTrick = kButtonConfigButtonMasks[i];
                        break;
                }

                config->buttonActions[0][i] = config->buttonActions[2][i];
            }

            config->draftAction = config->buttonActions[2][config->highlitButton];
            config->hasPendingEdit = 0;
            config->isCommitted = 1;
            if (gCoreFlags & 0x20000) {
                PaletteFilter_UploadObjThroughMap(kButtonConfigPaletteNormal, 0U, 0x10U);
            } else {
                DmaCopy16(3, kButtonConfigPaletteNormal, gObjPaletteShadow, 0x20);
                gCoreFlags |= SYS_FLAG_OBJ_PAL_DIRTY;
            }
        }
        if ((gBgScrollShadow[1][0] == 0) && (SELECT_BUTTON & gKeysDown)) {
            m4aSongNumStart(SFX_ABORT);

            for (i = 0; i < 3; i++) {
                config->buttonActions[2][i] = i;
                config->buttonActions[1][i] = i;

                switch (config->buttonActions[2][i]) {
                    case 0:
                        ACTIVE_SAVE_PTR->padBindings.keyJump = kButtonConfigButtonMasks[i];
                        break;
                    case 1:
                        ACTIVE_SAVE_PTR->padBindings.attack = kButtonConfigButtonMasks[i];
                        break;
                    case 2:
                        ACTIVE_SAVE_PTR->padBindings.keyTrick = kButtonConfigButtonMasks[i];
                        break;
                }
            }

            config->isCommitted = 1;
            config->draftAction = config->buttonActions[2][config->highlitButton];
            if (0x20000 & gCoreFlags) {
                PaletteFilter_UploadObjThroughMap(kButtonConfigPaletteNormal, 0U, 0x10U);
            } else {
                DmaCopy16(3, kButtonConfigPaletteNormal, gObjPaletteShadow, 0x20);
                gCoreFlags |= SYS_FLAG_OBJ_PAL_DIRTY;
            }
        }
    }
    if (2 & gKeysDown) {
        if (config->hasPendingEdit != 0) {
            for (i = 0; i < 3; i++) {
                config->buttonActions[2][i] = config->buttonActions[0][i];
                config->buttonActions[1][i] = config->buttonActions[0][i];
            }

            config->draftAction = config->buttonActions[2][config->highlitButton];
        }
        config->hasPendingEdit = 0;
        config->isCommitted = 1;

        if (gCoreFlags & 0x20000) {
            PaletteFilter_UploadObjThroughMap(kButtonConfigPaletteNormal, 0U, 0x10U);
        } else {
            DmaCopy16(3, kButtonConfigPaletteNormal, gObjPaletteShadow, 0x20);
            gCoreFlags |= SYS_FLAG_OBJ_PAL_DIRTY;
        }
    }

    if (gBgScrollShadow[1][0] == 0) {
        if (0xC0 & gKeysAutoRepeat) {
            if (0x40 & gKeysAutoRepeat) {
                if (config->highlitButton == 0) {
                    config->highlitButton = 2;
                } else {
                    config->highlitButton -= 1;
                }
            } else if (0x80 & gKeysAutoRepeat) {
                if (config->highlitButton == 2) {
                    config->highlitButton = 0;
                } else {
                    config->highlitButton += 1;
                }
            }

            for (i = 0; i < 3; i++) {
                config->buttonActions[1][i] = config->buttonActions[2][i];
            }

            config->draftAction = config->buttonActions[2][config->highlitButton];
            config->isCommitted = 1;
            if (gCoreFlags & 0x20000) {
                PaletteFilter_UploadObjThroughMap(kButtonConfigPaletteNormal, 0U, 0x10U);
            } else {
                DmaCopy16(3, kButtonConfigPaletteNormal, gObjPaletteShadow, 0x20);
                gCoreFlags |= SYS_FLAG_OBJ_PAL_DIRTY;
            }
        }
        if ((gBgScrollShadow[1][0] == 0) && (0x30 & gKeysAutoRepeat)) {
            if (0x20 & gKeysAutoRepeat) {
                if (--config->draftAction < 0) {
                    config->draftAction = 2;
                }
            } else if (0x10 & gKeysAutoRepeat) {
                if (++config->draftAction > 2) {
                    config->draftAction = 0;
                }
            }
            config->buttonActions[1][config->highlitButton] = config->draftAction;
            config->hasPendingEdit = 1;
            config->isCommitted = 0;
        }
    }
    if (config->isCommitted == 0) {
        if (config->blinkTimer >= config->blinkInterval) {
            if (config->blinkPhase == 0) {
                if (0x20000 & gCoreFlags) {
                    PaletteFilter_UploadObjThroughMap(kButtonConfigPaletteNormal, 0U, 0x10U);
                } else {
                    DmaCopy16(3, kButtonConfigPaletteNormal, gObjPaletteShadow, 0x20);
                    gCoreFlags |= SYS_FLAG_OBJ_PAL_DIRTY;
                }
                config->blinkPhase = 1;
            } else {
                if (0x20000 & gCoreFlags) {
                    PaletteFilter_UploadObjThroughMap(kButtonConfigPaletteBlink, 0U, 0x10U);
                } else {
                    DmaCopy16(3, kButtonConfigPaletteBlink, gObjPaletteShadow, 0x20);
                    gCoreFlags |= SYS_FLAG_OBJ_PAL_DIRTY;
                }
                config->blinkPhase = 0;
            }

            config->blinkTimer = 0;
        }
        config->blinkTimer += 1;
    }
}

void ButtonConfig_UpdateUiPositions(ButtonConfigScreen *config)
{
    u8 i;

    for (i = 0; i < 3; i++) {
        s32 unusedValue;
        config->spritePos[0][i].x = 112 - gBgScrollShadow[1][0];
        config->spritePos[0][i].y = 45 - gBgScrollShadow[1][1] + (i * 0x10) + i * 8;
        config->spritePos[1][i].x = config->spritePos[0][i].x - 70;
        config->spritePos[1][i].y = config->spritePos[0][i].y;
    }

    config->controlsPosX = 120 - gBgScrollShadow[1][0];
    config->controlsPosY = 123 - gBgScrollShadow[1][1];
    config->headlinePosX = 120 - gBgScrollShadow[1][0];
    config->headlinePosY = 30 - gBgScrollShadow[1][1];
}

void ButtonConfig_RenderActionLabels(ButtonConfigScreen *config)
{
    u8 actionIndex;
    u8 i;

    for (i = 0; i < 3; i++) {
        SpriteInstance *s;
        s = &config->actionLabelSprites[i];
        actionIndex = config->buttonActions[1][i];
        s->animId = kButtonConfigActionLabelTiles[actionIndex + (config->language * 4)].animId;
        s->variant = kButtonConfigActionLabelTiles[actionIndex + (config->language * 4)].variant;
        s->x = config->spritePos[0][i].x;
        s->y = config->spritePos[0][i].y;

        if (i == config->highlitButton) {
            s->paletteSlot = 0;
        } else {
            s->paletteSlot = 1;
        }
        s->frameFlags |= 0x40000;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void ButtonConfig_RenderButtonIcons(ButtonConfigScreen *config)
{
    u8 i;

    for (i = 0; i < 3; i++) {
        SpriteInstance *s = &config->buttonIconSprites[i];
        s->animId = kButtonConfigButtonIconTiles[i].animId;
        s->variant = kButtonConfigButtonIconTiles[i].variant;
        s->x = config->spritePos[1][i].x;
        s->y = config->spritePos[1][i].y;
        SpriteDraw_Emit(s);
    }
}

void ButtonConfig_RenderControlHints(ButtonConfigScreen *config)
{
    TileLoadEntryAnimFirst *unusedTileInfo;
    u8 i;

    for (i = 0; i < 2; i++) {
        SpriteInstance *s = &config->controlHintSprites[i];
        if (i == 0) {
            s->animId = kOptionsControlsHintTiles[config->language].animId;
            s->variant = kOptionsControlsHintTiles[config->language].variant;
        } else {
            s->animId = kButtonConfigResetHintTiles[config->language].animId;
            s->variant = kButtonConfigResetHintTiles[config->language].variant;
        }
        s->x = config->controlsPosX + (i * 2);
        s->y = config->controlsPosY + (i * 8) + (i * 4);
        SpriteDraw_Emit(s);
    }
}

void ButtonConfig_RenderCursor(ButtonConfigScreen *config)
{
    u8 i;

    for (i = 0; i < ARRAY_COUNT(config->cursorSprites); i++) {
        SpriteInstance *s = &config->cursorSprites[i];
        s->x = config->spritePos[0][config->highlitButton].x - 0x12 + (i * 64) + (i * 0x10) + (i * 8) + (i * 4);
        s->y = config->spritePos[0][config->highlitButton].y + 4;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void ButtonConfig_OnDestroy(TaskNode *t) { }

void ButtonConfig_RenderHeadline(ButtonConfigScreen *config)
{
    SpriteInstance *s = &config->headlineSprite;
    s->animId = kButtonConfigHeadlineTiles[config->language].animId;
    s->variant = kButtonConfigHeadlineTiles[config->language].variant;
    s->x = (s16)config->headlinePosX;
    s->y = (s16)config->headlinePosY;
    SpriteDraw_Emit(s);
}

void ButtonConfig_RenderButtonHighlight(ButtonConfigScreen *config)
{
    SpriteInstance *s = &config->highlightSprite;
    s->x = config->spritePos[1][config->highlitButton].x - 8;
    s->y = config->spritePos[1][config->highlitButton].y - 4;
    SpriteDraw_Emit(s);
}
