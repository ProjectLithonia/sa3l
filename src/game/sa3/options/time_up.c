#include "global.h"
#include "core.h"
#include "game/save.h"

/* NOTE: Module basically identical to options_difficulty */

typedef struct {
    /* 0x00 */ u8 language;
    /* 0x04 */ u8 *activeFlagPtr;
    /* 0x08 */ s16 chosenTimeLimit;
    /* 0x0C */ PointS32 buttonPos[2];
    /* 0x1C */ PointS32 controlsPos;
    /* 0x24 */ PointS32 scrollTrackPos;
    /* 0x2C */ PointS32 outlinePos;
    /* 0x38 */ u16 headlinePosX;
    /* 0x38 */ u16 headlinePosY;
    /* 0x38 */ u8 *vramNext; // <- param1 on creation
    /* 0x3C */ SpriteInstance buttonSprites[2];
    /* 0x8C */ SpriteInstance controlsSprite;
    /* 0xB4 */ SpriteInstance outlineSprite;
    /* 0xDC */ SpriteInstance headlineSprite;
} TimeUpSettingScreen; /* 0x104 */

static void TimeUpSetting_TaskMain(void);
static void TimeUpSetting_InitSprites(TimeUpSettingScreen *timeUp);
static void TimeUpSetting_OnDestroy(struct TaskNode *t);

static void TimeUpSetting_UpdateUiPositions(TimeUpSettingScreen *timeUp);
static void TimeUpSetting_RenderButtons(TimeUpSettingScreen *timeUp);
static void TimeUpSetting_RenderHeadline(TimeUpSettingScreen *timeUp);
static void TimeUpSetting_RenderControls(TimeUpSettingScreen *timeUp);
static void TimeUpSetting_RenderButtonsOutline(TimeUpSettingScreen *timeUp);

extern const TileLoadEntryAnimFirst kTimeUpSettingButtonTiles[12];
extern const TileLoadEntryAnimFirst kOptionsControlsHintTiles[6];
extern const TileLoadEntryAnimFirst kTimeUpSettingHeadlineTiles[6];
extern const TileLoadEntryAnimFirst kTimeUpSettingOutlineTiles[1];

void TimeUpSetting_Open(s16 timeUpValue, u8 *vramBase, s32 unused, u8 *activeFlag);

void TimeUpSetting_Open(s16 timeUpValue, u8 *vramBase, s32 unused, u8 *activeFlag)
{
    u8 *unusedBytePtr;
    s32 unusedValue;
    u8 i;
    TaskNode *t = Tasks_Spawn(TimeUpSetting_TaskMain, sizeof(TimeUpSettingScreen), 0x100U, 0U, TimeUpSetting_OnDestroy);
    TimeUpSettingScreen *timeUp = TASK_PAYLOAD(t);

    timeUp->chosenTimeLimit = timeUpValue;
    timeUp->activeFlagPtr = activeFlag;

    for (i = 0; i < ARRAY_COUNT(timeUp->buttonPos); i++) {
        timeUp->buttonPos[i].x = 55 - gBgScrollShadow[1][0];
        timeUp->buttonPos[i].y = 70 - gBgScrollShadow[1][1];
    }

    timeUp->controlsPos.x = -gBgScrollShadow[1][0];
    timeUp->controlsPos.y = -gBgScrollShadow[1][1];
    timeUp->headlinePosX = -gBgScrollShadow[1][0] + 100;
    timeUp->headlinePosY = -gBgScrollShadow[1][1];
    timeUp->scrollTrackPos.x = -gBgScrollShadow[1][0];
    timeUp->scrollTrackPos.y = -gBgScrollShadow[1][1];
    timeUp->vramNext = vramBase;
    timeUp->language = ACTIVE_SAVE_PTR->language;

    TimeUpSetting_InitSprites(timeUp);
}

static void TimeUpSetting_InitSprites(TimeUpSettingScreen *timeUp)
{
    u8 i;
    SpriteInstance *s = &timeUp->headlineSprite;

    s->tiles = timeUp->vramNext;
    timeUp->vramNext += kTimeUpSettingHeadlineTiles[timeUp->language].tileCount * TILE_SIZE_4BPP;
    s->animId = kTimeUpSettingHeadlineTiles[timeUp->language].animId;
    s->variant = kTimeUpSettingHeadlineTiles[timeUp->language].variant;
    s->lastVariantId = -1;
    s->x = I(timeUp->headlinePosX);
    s->y = I(timeUp->headlinePosY);
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(0);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0;
    s->hitboxSlots[0].index = -1;
    SpriteAnim_Step(s);

    for (i = 0; i < ARRAY_COUNT(timeUp->buttonSprites); i++) {
        SpriteInstance *s = &timeUp->buttonSprites[i];
        s->tiles = timeUp->vramNext;
        timeUp->vramNext += kTimeUpSettingButtonTiles[i + timeUp->language * 2].tileCount * TILE_SIZE_4BPP;
        s->animId = kTimeUpSettingButtonTiles[i + timeUp->language * 2].animId;
        s->variant = kTimeUpSettingButtonTiles[i + timeUp->language * 2].variant;
        s->lastVariantId = 0xFF;
        s->x = I(timeUp->buttonPos[i].x);
        s->y = I(timeUp->buttonPos[i].y);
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
        SpriteInstance *s = &timeUp->controlsSprite;
        s->tiles = timeUp->vramNext;
        timeUp->vramNext += kOptionsControlsHintTiles[timeUp->language].tileCount * TILE_SIZE_4BPP;
        s->animId = kOptionsControlsHintTiles[timeUp->language].animId;
        s->variant = kOptionsControlsHintTiles[timeUp->language].variant;
        s->lastVariantId = -1;
        s->x = I(timeUp->controlsPos.x);
        s->y = I(timeUp->controlsPos.y);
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
        SpriteInstance *s = &timeUp->outlineSprite;
        s->tiles = timeUp->vramNext;
        timeUp->vramNext += kTimeUpSettingOutlineTiles[0].tileCount * TILE_SIZE_4BPP;
        s->animId = kTimeUpSettingOutlineTiles[0].animId;
        s->variant = kTimeUpSettingOutlineTiles[0].variant;
        s->lastVariantId = -1;
        s->x = I(timeUp->outlinePos.x);
        s->y = I(timeUp->outlinePos.y);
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

static void TimeUpSetting_TaskMain(void)
{
    TimeUpSettingScreen *timeUp = TASK_PAYLOAD(gRunningTask);

    TimeUpSetting_UpdateUiPositions(timeUp);
    TimeUpSetting_RenderButtons(timeUp);
    TimeUpSetting_RenderHeadline(timeUp);
    TimeUpSetting_RenderControls(timeUp);
    TimeUpSetting_RenderButtonsOutline(timeUp);

    if ((gBgScrollShadow[1][0] == 0) && (A_BUTTON & gKeysDown)) {
        switch (timeUp->chosenTimeLimit) {
            case 0:
                ACTIVE_SAVE_PTR->disableTimeLimit = 0;
                break;

            case 1:
                ACTIVE_SAVE_PTR->disableTimeLimit = 1;
                break;
        }
    } else {
        if ((gBgScrollShadow[1][0] <= -200) && (timeUp->scrollTrackPos.x <= -gBgScrollShadow[1][0])) {
            *timeUp->activeFlagPtr = 0;
            Tasks_Kill(gRunningTask);
            return;
        }

        timeUp->scrollTrackPos.x = -gBgScrollShadow[1][0];

        if ((gBgScrollShadow[1][0] == 0) && (DPAD_SIDEWAYS & gKeysAutoRepeat)) {
            if (DPAD_RIGHT & gKeysAutoRepeat) {
                if (timeUp->chosenTimeLimit == 0) {
                    timeUp->chosenTimeLimit = 1;
                } else {
                    timeUp->chosenTimeLimit--;
                }
            } else if (DPAD_LEFT & gKeysAutoRepeat) {
                if (timeUp->chosenTimeLimit == 1) {
                    timeUp->chosenTimeLimit = 0;
                } else {
                    timeUp->chosenTimeLimit++;
                }
            }
        }
    }
}

static void TimeUpSetting_RenderButtons(TimeUpSettingScreen *timeUp)
{
    SpriteInstance *s;
    u8 i;

    for (i = 0; i < ARRAY_COUNT(timeUp->buttonSprites); i++) {
        s = &timeUp->buttonSprites[i];
        s->animId = kTimeUpSettingButtonTiles[i + (timeUp->language * 2)].animId;
        s->variant = kTimeUpSettingButtonTiles[i + (timeUp->language * 2)].variant;
        s->x = timeUp->buttonPos[i].x + (i * 64);
        s->y = timeUp->buttonPos[i].y;

        if (i != timeUp->chosenTimeLimit) {
            s->paletteSlot = 1;
        } else {
            s->paletteSlot = 0;
        }

        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

static void TimeUpSetting_UpdateUiPositions(TimeUpSettingScreen *timeUp)
{
    u8 i;

    for (i = 0; i < ARRAY_COUNT(timeUp->buttonPos); i++) {
        timeUp->buttonPos[i].x = 55 - gBgScrollShadow[1][0];
        timeUp->buttonPos[i].y = 70 - gBgScrollShadow[1][1];
    }

    timeUp->controlsPos.x = 120 - gBgScrollShadow[1][0];
    timeUp->controlsPos.y = 135 - gBgScrollShadow[1][1];
    timeUp->headlinePosX = 120 - gBgScrollShadow[1][0];
    timeUp->headlinePosY = 30 - gBgScrollShadow[1][1];
}

static void TimeUpSetting_RenderHeadline(TimeUpSettingScreen *timeUp)
{
    SpriteInstance *s = &timeUp->headlineSprite;
    s->animId = kTimeUpSettingHeadlineTiles[timeUp->language].animId;
    s->variant = kTimeUpSettingHeadlineTiles[timeUp->language].variant;
    s->x = timeUp->headlinePosX;
    s->y = timeUp->headlinePosY;
    SpriteDraw_Emit(s);
}

static void TimeUpSetting_RenderControls(TimeUpSettingScreen *timeUp)
{
    SpriteInstance *s = &timeUp->controlsSprite;
    s->animId = kOptionsControlsHintTiles[timeUp->language].animId;
    s->variant = kOptionsControlsHintTiles[timeUp->language].variant;
    s->x = timeUp->controlsPos.x;
    s->y = timeUp->controlsPos.y;
    SpriteDraw_Emit(s);
}

static void TimeUpSetting_RenderButtonsOutline(TimeUpSettingScreen *timeUp)
{
    SpriteInstance *s = &timeUp->outlineSprite;
    s->x = timeUp->buttonPos[timeUp->chosenTimeLimit].x + (timeUp->chosenTimeLimit << 6) - 3;
    s->y = timeUp->buttonPos[timeUp->chosenTimeLimit].y;
    SpriteDraw_Emit(s);
}

static void TimeUpSetting_OnDestroy(TaskNode *t) { }
