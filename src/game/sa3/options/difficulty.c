#include "global.h"
#include "core.h"
#include "game/save.h"

/* NOTE: Module basically identical to options_time_up */

typedef struct {
    /* 0x00 */ u8 language;
    /* 0x04 */ u8 *activeFlagPtr;
    /* 0x08 */ s16 chosenDifficulty;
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
} DifficultySelectScreen; /* 0x104 */

static void DifficultySelect_TaskMain(void);
static void DifficultySelect_InitSprites(DifficultySelectScreen *difficulty);
static void DifficultySelect_OnDestroy(struct TaskNode *t);

static void DifficultySelect_UpdateUiPositions(DifficultySelectScreen *difficulty);
static void DifficultySelect_RenderButtons(DifficultySelectScreen *difficulty);
static void DifficultySelect_RenderHeadline(DifficultySelectScreen *difficulty);
static void DifficultySelect_RenderControls(DifficultySelectScreen *difficulty);
static void DifficultySelect_RenderButtonsOutline(DifficultySelectScreen *difficulty);

extern const TileLoadEntryAnimFirst kDifficultySelectButtonTiles[12];
extern const TileLoadEntryAnimFirst kOptionsControlsHintTiles[6];
extern const TileLoadEntryAnimFirst kDifficultySelectHeadlineTiles[6];
extern const TileLoadEntryAnimFirst kDifficultySelectOutlineTiles[1];

void DifficultySelect_Open(s16 difficultyValue, u8 *vramBase, s32 unused, u8 *activeFlag);

void DifficultySelect_Open(s16 difficultyValue, u8 *vramBase, s32 unused, u8 *activeFlag)
{
    u8 *unusedBytePtr;
    s32 unusedValue;
    u8 i;
    TaskNode *t = Tasks_Spawn(DifficultySelect_TaskMain, sizeof(DifficultySelectScreen), 0x100U, 0U, DifficultySelect_OnDestroy);
    DifficultySelectScreen *difficulty = TASK_PAYLOAD(t);

    difficulty->chosenDifficulty = difficultyValue;
    difficulty->activeFlagPtr = activeFlag;

    for (i = 0; i < ARRAY_COUNT(difficulty->buttonPos); i++) {
        difficulty->buttonPos[i].x = 55 - gBgScrollShadow[1][0];
        difficulty->buttonPos[i].y = 70 - gBgScrollShadow[1][1];
    }

    difficulty->controlsPos.x = -gBgScrollShadow[1][0];
    difficulty->controlsPos.y = -gBgScrollShadow[1][1];
    difficulty->headlinePosX = -gBgScrollShadow[1][0] + 100;
    difficulty->headlinePosY = -gBgScrollShadow[1][1];
    difficulty->scrollTrackPos.x = -gBgScrollShadow[1][0];
    difficulty->scrollTrackPos.y = -gBgScrollShadow[1][1];
    difficulty->vramNext = vramBase;
    difficulty->language = ACTIVE_SAVE_PTR->language;

    DifficultySelect_InitSprites(difficulty);
}

static void DifficultySelect_InitSprites(DifficultySelectScreen *difficulty)
{
    u8 i;
    SpriteInstance *s = &difficulty->headlineSprite;

    s->tiles = difficulty->vramNext;
    difficulty->vramNext += kDifficultySelectHeadlineTiles[difficulty->language].tileCount * TILE_SIZE_4BPP;
    s->animId = kDifficultySelectHeadlineTiles[difficulty->language].animId;
    s->variant = kDifficultySelectHeadlineTiles[difficulty->language].variant;
    s->lastVariantId = -1;
    s->x = I(difficulty->headlinePosX);
    s->y = I(difficulty->headlinePosY);
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(0);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0;
    s->hitboxSlots[0].index = -1;
    SpriteAnim_Step(s);

    for (i = 0; i < ARRAY_COUNT(difficulty->buttonSprites); i++) {
        SpriteInstance *s = &difficulty->buttonSprites[i];
        s->tiles = difficulty->vramNext;
        difficulty->vramNext += kDifficultySelectButtonTiles[i + difficulty->language * 2].tileCount * TILE_SIZE_4BPP;
        s->animId = kDifficultySelectButtonTiles[i + difficulty->language * 2].animId;
        s->variant = kDifficultySelectButtonTiles[i + difficulty->language * 2].variant;
        s->lastVariantId = 0xFF;
        s->x = I(difficulty->buttonPos[i].x);
        s->y = I(difficulty->buttonPos[i].y);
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
        SpriteInstance *s = &difficulty->controlsSprite;
        s->tiles = difficulty->vramNext;
        difficulty->vramNext += kOptionsControlsHintTiles[difficulty->language].tileCount * TILE_SIZE_4BPP;
        s->animId = kOptionsControlsHintTiles[difficulty->language].animId;
        s->variant = kOptionsControlsHintTiles[difficulty->language].variant;
        s->lastVariantId = -1;
        s->x = I(difficulty->controlsPos.x);
        s->y = I(difficulty->controlsPos.y);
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
        SpriteInstance *s = &difficulty->outlineSprite;
        s->tiles = difficulty->vramNext;
        difficulty->vramNext += kDifficultySelectOutlineTiles[0].tileCount * TILE_SIZE_4BPP;
        s->animId = kDifficultySelectOutlineTiles[0].animId;
        s->variant = kDifficultySelectOutlineTiles[0].variant;
        s->lastVariantId = -1;
        s->x = I(difficulty->outlinePos.x);
        s->y = I(difficulty->outlinePos.y);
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

static void DifficultySelect_TaskMain(void)
{
    DifficultySelectScreen *difficulty = TASK_PAYLOAD(gRunningTask);

    DifficultySelect_UpdateUiPositions(difficulty);
    DifficultySelect_RenderButtons(difficulty);
    DifficultySelect_RenderHeadline(difficulty);
    DifficultySelect_RenderControls(difficulty);
    DifficultySelect_RenderButtonsOutline(difficulty);

    if ((gBgScrollShadow[1][0] == 0) && (A_BUTTON & gKeysDown)) {
        switch (difficulty->chosenDifficulty) {
            case DIFFICULTY_LEVEL_STANDARD:
                ACTIVE_SAVE_PTR->difficulty = DIFFICULTY_LEVEL_STANDARD;
                break;

            case DIFFICULTY_LEVEL_RELAXED:
                ACTIVE_SAVE_PTR->difficulty = DIFFICULTY_LEVEL_RELAXED;
                break;
        }
    } else {
        if ((gBgScrollShadow[1][0] <= -200) && (difficulty->scrollTrackPos.x <= -gBgScrollShadow[1][0])) {
            *difficulty->activeFlagPtr = 0;
            Tasks_Kill(gRunningTask);
            return;
        }

        difficulty->scrollTrackPos.x = -gBgScrollShadow[1][0];

        if ((gBgScrollShadow[1][0] == 0) && (DPAD_SIDEWAYS & gKeysAutoRepeat)) {
            if (DPAD_RIGHT & gKeysAutoRepeat) {
                if (difficulty->chosenDifficulty == 0) {
                    difficulty->chosenDifficulty = 1;
                } else {
                    difficulty->chosenDifficulty--;
                }
            } else if (DPAD_LEFT & gKeysAutoRepeat) {
                if (difficulty->chosenDifficulty == 1) {
                    difficulty->chosenDifficulty = 0;
                } else {
                    difficulty->chosenDifficulty++;
                }
            }
        }
    }
}

static void DifficultySelect_RenderButtons(DifficultySelectScreen *difficulty)
{
    SpriteInstance *s;
    u8 i;

    for (i = 0; i < ARRAY_COUNT(difficulty->buttonSprites); i++) {
        s = &difficulty->buttonSprites[i];
        s->animId = kDifficultySelectButtonTiles[i + (difficulty->language * 2)].animId;
        s->variant = kDifficultySelectButtonTiles[i + (difficulty->language * 2)].variant;
        s->x = difficulty->buttonPos[i].x + (i * 64);
        s->y = difficulty->buttonPos[i].y;

        if (i != difficulty->chosenDifficulty) {
            s->paletteSlot = 1;
        } else {
            s->paletteSlot = 0;
        }

        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

static void DifficultySelect_UpdateUiPositions(DifficultySelectScreen *difficulty)
{
    u8 i;

    for (i = 0; i < ARRAY_COUNT(difficulty->buttonPos); i++) {
        difficulty->buttonPos[i].x = 55 - gBgScrollShadow[1][0];
        difficulty->buttonPos[i].y = 70 - gBgScrollShadow[1][1];
    }

    difficulty->controlsPos.x = 120 - gBgScrollShadow[1][0];
    difficulty->controlsPos.y = 135 - gBgScrollShadow[1][1];
    difficulty->headlinePosX = 120 - gBgScrollShadow[1][0];
    difficulty->headlinePosY = 30 - gBgScrollShadow[1][1];
}

static void DifficultySelect_RenderHeadline(DifficultySelectScreen *difficulty)
{
    SpriteInstance *s = &difficulty->headlineSprite;
    s->animId = kDifficultySelectHeadlineTiles[difficulty->language].animId;
    s->variant = kDifficultySelectHeadlineTiles[difficulty->language].variant;
    s->x = difficulty->headlinePosX;
    s->y = difficulty->headlinePosY;
    SpriteDraw_Emit(s);
}

static void DifficultySelect_RenderControls(DifficultySelectScreen *difficulty)
{
    SpriteInstance *s = &difficulty->controlsSprite;
    s->animId = kOptionsControlsHintTiles[difficulty->language].animId;
    s->variant = kOptionsControlsHintTiles[difficulty->language].variant;
    s->x = difficulty->controlsPos.x;
    s->y = difficulty->controlsPos.y;
    SpriteDraw_Emit(s);
}

static void DifficultySelect_RenderButtonsOutline(DifficultySelectScreen *difficulty)
{
    SpriteInstance *s = &difficulty->outlineSprite;
    s->x = difficulty->buttonPos[difficulty->chosenDifficulty].x + (difficulty->chosenDifficulty << 6) - 3;
    s->y = difficulty->buttonPos[difficulty->chosenDifficulty].y;
    SpriteDraw_Emit(s);
}

static void DifficultySelect_OnDestroy(TaskNode *t) { }
