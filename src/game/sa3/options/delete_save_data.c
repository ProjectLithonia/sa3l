#include "global.h"
#include "core.h"
#include "lib/m4a/m4a.h"
#include "game/save.h"
#include "constants/songs.h"

typedef struct {
    /* 0x00 */ u8 language;
    /* 0x00 */ u8 confirmStage;
    /* 0x04 */ u8 *activeFlagPtr;
    /* 0x08 */ s16 highlitButton;
    /* 0x0C */ s16 *selectionPtr;
    /* 0x10 */ u8 pad10[2];
    /* 0x12 */ u16 reserved12;
    /* 0x14 */ u16 reserved14;
    /* 0x18 */ PointS32 buttonPos[2];
    /* 0x28 */ PointS32 controlsPos;
    /* 0x30 */ PointS32 scrollTrackPos;
    /* 0x38 */ PointS32 outlinePos;
    /* 0x40 */ PointU16 headlinePos;
    /* 0x44 */ PointU16 confirmHeadlinePos;
    /* 0x48 */ u8 *vramNext; // <- param1 on creation
    /* 0x4C */ SpriteInstance buttonSprites[2];
    /* 0x9C */ SpriteInstance controlsSprite;
    /* 0xC4 */ SpriteInstance outlineSprite;
    /* 0xEC */ SpriteInstance headlineSprite;
    /* 0x114 */ SpriteInstance confirmHeadlineSprite;
} DeleteSaveScreen; /* 0x13C */

static void DeleteSave_TaskMain(void);
static void DeleteSave_InitSprites(DeleteSaveScreen *ds);
static void DeleteSave_OnDestroy(struct TaskNode *t);

static void DeleteSave_UpdateUiPositions(DeleteSaveScreen *ds);
static void DeleteSave_RenderButtons(DeleteSaveScreen *ds);
static void DeleteSave_RenderHeadline(DeleteSaveScreen *ds);
static void DeleteSave_RenderControls(DeleteSaveScreen *ds);
static void DeleteSave_RenderButtonsOutline(DeleteSaveScreen *ds);
static void DeleteSave_RenderConfirmHeadline(DeleteSaveScreen *ds);

extern const TileLoadEntryAnimFirst kDeleteSaveButtonTiles[12];
extern const TileLoadEntryAnimFirst kOptionsControlsHintTiles[6];
extern const TileLoadEntryAnimFirst kDeleteSaveHeadlineTiles[6];
extern const TileLoadEntryAnimFirst kDeleteSaveConfirmHeadlineTiles[6];
extern const TileLoadEntryAnimFirst kDeleteSaveOutlineTile;
extern const TileLoadEntryAnimFirst kTimeUpSettingOutlineTiles;

void DeleteSave_Open(s16 highlitButton, u8 *vramBase, s16 *selectionPtr, u8 *activeFlag);

void DeleteSave_Open(s16 highlitButton, u8 *vramBase, s16 *selectionPtr, u8 *activeFlag)
{
    TaskNode *t = Tasks_Spawn(DeleteSave_TaskMain, sizeof(DeleteSaveScreen), 0x100U, 0U, DeleteSave_OnDestroy);
    DeleteSaveScreen *ds = TASK_PAYLOAD(t);
    u8 i;

    ds->activeFlagPtr = activeFlag;
    ds->highlitButton = highlitButton;
    ds->selectionPtr = selectionPtr;
    ds->confirmStage = 0;
    ds->reserved14 = 0;
    ds->reserved12 = 0;

    for (i = 0; i < ARRAY_COUNT(ds->buttonPos); i++) {
        ds->buttonPos[i].x = 55 - gBgScrollShadow[1][0];
        ds->buttonPos[i].y = 70 - gBgScrollShadow[1][1];
    }

    ds->controlsPos.x = -gBgScrollShadow[1][0];
    ds->controlsPos.y = -gBgScrollShadow[1][1];
    ds->headlinePos.x = -gBgScrollShadow[1][0] + 100;
    ds->headlinePos.y = -gBgScrollShadow[1][1];
    ds->confirmHeadlinePos.x = -gBgScrollShadow[1][0] + 100;
    ds->confirmHeadlinePos.y = -gBgScrollShadow[1][1];
    ds->scrollTrackPos.x = -gBgScrollShadow[1][0];
    ds->scrollTrackPos.y = -gBgScrollShadow[1][1];
    ds->vramNext = vramBase;
    ds->language = ACTIVE_SAVE_PTR->language;

    DeleteSave_InitSprites(ds);
}

static void DeleteSave_InitSprites(DeleteSaveScreen *ds)
{
    u8 i;

    {
        SpriteInstance *s = &ds->headlineSprite;
        s->tiles = ds->vramNext;
        ds->vramNext += kDeleteSaveHeadlineTiles[ds->language].tileCount * TILE_SIZE_4BPP;
        s->animId = kDeleteSaveHeadlineTiles[ds->language].animId;
        s->variant = kDeleteSaveHeadlineTiles[ds->language].variant;
        s->lastVariantId = -1;
        s->x = I(ds->headlinePos.x);
        s->y = I(ds->headlinePos.y);
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(0);
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        s->hitboxSlots[0].index = -1;
        SpriteAnim_Step(s);
    }

    {
        SpriteInstance *s = &ds->confirmHeadlineSprite;
        s->tiles = ds->vramNext;
        ds->vramNext += kDeleteSaveConfirmHeadlineTiles[ds->language].tileCount * TILE_SIZE_4BPP;
        s->animId = kDeleteSaveConfirmHeadlineTiles[ds->language].animId;
        s->variant = kDeleteSaveConfirmHeadlineTiles[ds->language].variant;
        s->lastVariantId = -1;
        s->x = I(ds->confirmHeadlinePos.x);
        s->y = I(ds->confirmHeadlinePos.y);
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(0);
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        s->hitboxSlots[0].index = -1;
        SpriteAnim_Step(s);
    }
    for (i = 0; i < ARRAY_COUNT(ds->buttonSprites); i++) {
        SpriteInstance *s = &ds->buttonSprites[i];
        s->tiles = ds->vramNext;
        ds->vramNext += kDeleteSaveButtonTiles[i + ds->language * 2].tileCount * TILE_SIZE_4BPP;
        s->animId = kDeleteSaveButtonTiles[i + ds->language * 2].animId;
        s->variant = kDeleteSaveButtonTiles[i + ds->language * 2].variant;
        s->lastVariantId = 0xFF;
        s->x = I(ds->buttonPos[i].x);
        s->y = I(ds->buttonPos[i].y);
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
        SpriteInstance *s = &ds->controlsSprite;
        s->tiles = ds->vramNext;
        ds->vramNext += kOptionsControlsHintTiles[ds->language].tileCount * TILE_SIZE_4BPP;
        s->animId = kOptionsControlsHintTiles[ds->language].animId;
        s->variant = kOptionsControlsHintTiles[ds->language].variant;
        s->lastVariantId = -1;
        s->x = I(ds->controlsPos.x);
        s->y = I(ds->controlsPos.y);
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(0);
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        s->hitboxSlots[0].index = -1;
        SpriteAnim_Step(s);
    }

    {
        SpriteInstance *s = &ds->outlineSprite;
        s->tiles = ds->vramNext;
        ds->vramNext += kDeleteSaveOutlineTile.tileCount * TILE_SIZE_4BPP;
        s->animId = kDeleteSaveOutlineTile.animId;
        s->variant = kDeleteSaveOutlineTile.variant;
        s->lastVariantId = -1;
        s->x = I(ds->outlinePos.x);
        s->y = I(ds->outlinePos.y);
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(0);
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        s->hitboxSlots[0].index = -1;
        SpriteAnim_Step(s);
    }
}

void DeleteSave_TaskMain()
{
    DeleteSaveScreen *ds = TASK_PAYLOAD(gRunningTask);

    DeleteSave_UpdateUiPositions(ds);
    DeleteSave_RenderButtons(ds);
    DeleteSave_RenderControls(ds);
    DeleteSave_RenderButtonsOutline(ds);

    if ((ds->confirmStage != 0) || (DeleteSave_RenderHeadline(ds), (ds->confirmStage != 0))) {
        DeleteSave_RenderConfirmHeadline(ds);
    }

    if ((gBgScrollShadow[1][0] <= -200) && (ds->scrollTrackPos.x <= -gBgScrollShadow[1][0])) {
        *ds->activeFlagPtr = 0;
        Tasks_Kill(gRunningTask);
        return;
    }
    ds->scrollTrackPos.x = 0 - gBgScrollShadow[1][0];
    if (gBlendRegs.fadeAmount == 16) {
        if (ds->confirmStage == 2) {
            ds->confirmStage = 0;
            return;
        }
    } else if (gBlendRegs.fadeAmount == 0) {
        if (gBgScrollShadow[1][0] == 0) {
            if (A_BUTTON & gKeysDown) {
                m4aSongNumStart(SFX_SELECT);

                if (ds->confirmStage == 0) {
                    switch (*ds->selectionPtr) {
                        case 0:
                            ds->confirmStage = 1;
                            break;
                        case 1:
                            ds->confirmStage = 0;
                            break;
                    }
                    *ds->selectionPtr = 1;
                } else if (ds->confirmStage == 1) {
                    switch (*ds->selectionPtr) {
                        case 0:
                            ds->confirmStage = 2;
                            break;
                        case 1:
                            ds->confirmStage = 0;
                            break;
                    }
                }
            }
            if ((gBgScrollShadow[1][0] == 0) && (DPAD_SIDEWAYS & gKeysAutoRepeat)) {
                m4aSongNumStart(SFX_DPAD_SELECT);

                if (DPAD_RIGHT & gKeysAutoRepeat) {
                    if (*ds->selectionPtr == 0) {
                        *ds->selectionPtr = 1;
                    } else {
                        *ds->selectionPtr -= 1;
                    }
                } else if (DPAD_LEFT & gKeysAutoRepeat) {
                    if (*ds->selectionPtr == 1) {
                        *ds->selectionPtr = 0;
                        return;
                    }

                    *ds->selectionPtr += 1;
                }
            }
        }
    }
}

static void DeleteSave_UpdateUiPositions(DeleteSaveScreen *ds)
{
    u8 i;

    for (i = 0; i < ARRAY_COUNT(ds->buttonPos); i++) {
        ds->buttonPos[i].x = 55 - gBgScrollShadow[1][0];
        ds->buttonPos[i].y = 70 - gBgScrollShadow[1][1];
    }

    ds->controlsPos.x = 120 - gBgScrollShadow[1][0];
    ds->controlsPos.y = 135 - gBgScrollShadow[1][1];
    ds->headlinePos.x = 120 - gBgScrollShadow[1][0];
    ds->headlinePos.y = 30 - gBgScrollShadow[1][1];
    ds->confirmHeadlinePos.x = 120 - gBgScrollShadow[1][0];
    ds->confirmHeadlinePos.y = 50 - gBgScrollShadow[1][1];
}

static void DeleteSave_RenderButtons(DeleteSaveScreen *ds)
{
    SpriteInstance *s;
    u8 i;

    for (i = 0; i < ARRAY_COUNT(ds->buttonSprites); i++) {
        s = &ds->buttonSprites[i];
        s->animId = kDeleteSaveButtonTiles[i + (ds->language * 2)].animId;
        s->variant = kDeleteSaveButtonTiles[i + (ds->language * 2)].variant;
        s->x = ds->buttonPos[i].x + (i * 64);
        s->y = ds->buttonPos[i].y;

        if (i != *ds->selectionPtr) {
            s->paletteSlot = 1;
        } else {
            s->paletteSlot = 0;
        }

        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

static void DeleteSave_RenderHeadline(DeleteSaveScreen *ds)
{
    SpriteInstance *s = &ds->headlineSprite;
    s->animId = kDeleteSaveHeadlineTiles[ds->language].animId;
    s->variant = kDeleteSaveHeadlineTiles[ds->language].variant;
    s->x = ds->headlinePos.x;
    s->y = ds->headlinePos.y;
    SpriteDraw_Emit(s);
}

static void DeleteSave_RenderControls(DeleteSaveScreen *ds)
{
    SpriteInstance *s = &ds->controlsSprite;
    s->animId = kOptionsControlsHintTiles[ds->language].animId;
    s->variant = kOptionsControlsHintTiles[ds->language].variant;
    s->x = ds->controlsPos.x;
    s->y = ds->controlsPos.y;
    SpriteDraw_Emit(s);
}

static void DeleteSave_RenderButtonsOutline(DeleteSaveScreen *ds)
{
    SpriteInstance *s = &ds->outlineSprite;
    s->x = ds->buttonPos[*ds->selectionPtr].x + (*ds->selectionPtr << 6) - 3;
    s->y = ds->buttonPos[*ds->selectionPtr].y;
    SpriteDraw_Emit(s);
}

extern const TileLoadEntryAnimFirst kDeleteSaveConfirmHeadlineTiles[6];

static void DeleteSave_RenderConfirmHeadline(DeleteSaveScreen *ds)
{
    SpriteInstance *s = &ds->confirmHeadlineSprite;
    s->animId = kDeleteSaveConfirmHeadlineTiles[ds->language].animId;
    s->variant = kDeleteSaveConfirmHeadlineTiles[ds->language].variant;
    s->x = ds->headlinePos.x;
    s->y = ds->headlinePos.y;
    SpriteDraw_Emit(s);
}

static void DeleteSave_OnDestroy(TaskNode *t) { }
