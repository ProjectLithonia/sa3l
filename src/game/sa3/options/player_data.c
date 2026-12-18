#include "global.h"
#include "core.h"
#include "lib/m4a/m4a.h"
#include "game/save.h"
#include "constants/songs.h"

typedef struct {
    /* 0x000 */ u8 language;
    /* 0x004 */ u8 *activeFlagPtr;
    /* 0x008 */ s16 *valuePtr;
    /* 0x00C */ u8 pad0C[8];
    /* 0x014 */ PointS32 buttonPos[4];
    /* 0x034 */ s32 captionX;
    /* 0x038 */ s32 captionY;
    /* 0x03C */ s32 lastScrollX;
    /* 0x040 */ s32 reserved40;
    /* 0x044 */ u16 titleX;
    /* 0x046 */ u16 titleY;
    /* 0x048 */ u8 *vramNext;
    /* 0x04C */ SpriteInstance buttonSprites[4];
    /* 0x13C */ SpriteInstance captionSprite;
    /* 0x114 */ SpriteInstance titleSprite;
    /* 0x13C */ SpriteInstance cursorSprite;
} PlayerDataScreen; /* 0x164 */

void PlayerData_TaskMain(void);
void PlayerData_InitSprites(PlayerDataScreen *pd);
void PlayerData_TaskSlideOut(); /* static */
void PlayerData_TaskConfirmFade(); /* static */
void PlayerData_DisplayButtons(PlayerDataScreen *pd); /* static */
void PlayerData_UpdatePositions(PlayerDataScreen *pd); /* static */
void PlayerData_DisplayTitle(PlayerDataScreen *pd); /* static */
void PlayerData_DisplayCaption(PlayerDataScreen *pd); /* static */
void PlayerData_DisplayCursor(PlayerDataScreen *pd); /* static */
void PlayerData_OnDestroy(struct TaskNode *t);

extern const TileLoadEntryAnimFirst kPlayerDataButtonAnims[LANG_COUNT * 4];
extern const TileLoadEntryAnimFirst kOptionsMenuCursorAnim[1];
extern const TileLoadEntryAnimFirst kOptionsControlsHintTiles[LANG_COUNT];
extern const TileLoadEntryAnimFirst kPlayerDataTitleAnims[LANG_COUNT];

void PlayerData_Open(s16 difficultyValue, u8 *vramBase, s16 *valuePtr, u8 *activeFlagPtr)
{
    u8 i;
    PlayerDataScreen *pd
        = TASK_PAYLOAD(Tasks_Spawn(PlayerData_TaskMain, sizeof(PlayerDataScreen), 0x100, 0, PlayerData_OnDestroy));

    pd->valuePtr = valuePtr;
    pd->activeFlagPtr = activeFlagPtr;

    for (i = 0; i < 4; i++) {
        pd->buttonPos[i].x = -gBgScrollShadow[1][0];
        pd->buttonPos[i].y = -gBgScrollShadow[1][0] + 10;
    }

    pd->captionX = -gBgScrollShadow[1][0];
    pd->captionY = -gBgScrollShadow[1][1];
    pd->titleX = -gBgScrollShadow[1][0] + 100;
    pd->titleY = -gBgScrollShadow[1][1];
    pd->lastScrollX = -gBgScrollShadow[1][0];
    pd->reserved40 = -gBgScrollShadow[1][1];
    pd->vramNext = vramBase;
    pd->language = ACTIVE_SAVE_PTR->language;

    PlayerData_InitSprites(pd);
}

void PlayerData_InitSprites(PlayerDataScreen *pd)
{
    u8 i;

    {
        SpriteInstance *s = &pd->titleSprite;
        s->tiles = pd->vramNext;
        pd->vramNext += kPlayerDataTitleAnims[pd->language].tileCount * TILE_SIZE_4BPP;
        s->animId = kPlayerDataTitleAnims[pd->language].animId;
        s->variant = kPlayerDataTitleAnims[pd->language].variant;
        s->lastVariantId = -1;
        s->x = I(pd->titleX);
        s->y = I(pd->titleY);
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        s->hitboxSlots[0].index = -1;
        SpriteAnim_Step(s);
    }

    for (i = 0; i < ARRAY_COUNT(pd->buttonSprites); i++) {
        SpriteInstance *s = &pd->buttonSprites[i];
        s->tiles = pd->vramNext;
        pd->vramNext += kPlayerDataButtonAnims[i + pd->language * 4].tileCount * TILE_SIZE_4BPP;
        s->animId = kPlayerDataButtonAnims[i + pd->language * 4].animId;
        s->variant = kPlayerDataButtonAnims[i + pd->language * 4].variant;
        s->lastVariantId = -1;
        s->x = I(pd->buttonPos[i].x);
        s->y = I(pd->buttonPos[i].y);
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
        SpriteInstance *s = &pd->captionSprite;
        s->tiles = pd->vramNext;
        pd->vramNext += kOptionsControlsHintTiles[pd->language].tileCount * TILE_SIZE_4BPP;
        s->animId = kOptionsControlsHintTiles[pd->language].animId;
        s->variant = kOptionsControlsHintTiles[pd->language].variant;
        s->lastVariantId = -1;
        s->x = I(pd->captionX);
        s->y = I(pd->captionY);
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
        SpriteInstance *s = &pd->cursorSprite;
        s->tiles = pd->vramNext;
        pd->vramNext += kOptionsMenuCursorAnim[0].tileCount * TILE_SIZE_4BPP;
        s->animId = kOptionsMenuCursorAnim[0].animId;
        s->variant = kOptionsMenuCursorAnim[0].variant;
        s->lastVariantId |= ~0;
        s->x = pd->buttonPos[*pd->valuePtr].x - 1;
        s->y = pd->buttonPos[*pd->valuePtr].y + (u16)*pd->valuePtr * 16 + 1;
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

void PlayerData_TaskMain(void)
{
    s16 *selectionPtr;
    s16 *unusedPtr;
    s16 unusedValue;
    u16 unusedWord;
    u8 unusedByte;
    PlayerDataScreen *pd = TASK_PAYLOAD(gRunningTask);

    PlayerData_UpdatePositions(pd);
    if ((gBgScrollShadow[1][0] <= -200) && (pd->lastScrollX <= -gBgScrollShadow[1][0])) {
        *pd->activeFlagPtr = 0;
        Tasks_Kill(gRunningTask);
        return;
    }
    pd->lastScrollX = -gBgScrollShadow[1][0];
    if (gBgScrollShadow[1][0] >= -100) {
        PlayerData_DisplayButtons(pd);
        PlayerData_DisplayCaption(pd);
        PlayerData_DisplayCursor(pd);
        PlayerData_DisplayTitle(pd);
    }
    if ((gBlendRegs.fadeAmount == 0) && (gBgScrollShadow[1][0] == 0)) {
        if (!(1 & gKeysDown)) {
            if (2 & gKeysDown) {
                m4aSongNumStart(SFX_ABORT);
                *pd->activeFlagPtr = 0;
                gRunningTask->entryFn = PlayerData_TaskSlideOut;
                return;
            }
        } else if (*pd->valuePtr <= 2) {
            gRunningTask->entryFn = PlayerData_TaskConfirmFade;
            return;
        }

        if ((gBgScrollShadow[1][0] == 0) && (0xC0 & gKeysAutoRepeat)) {
            m4aSongNumStart(SFX_DPAD_SELECT);
            unusedWord = 0x40 & gKeysAutoRepeat;
            if (0x40 & gKeysAutoRepeat) {
                selectionPtr = pd->valuePtr;
                if (*selectionPtr == 0) {
                    *pd->valuePtr = 3;
                } else {
                    *pd->valuePtr = (u16)*selectionPtr - 1;
                }
            } else if (0x80 & gKeysAutoRepeat) {
                unusedPtr = pd->valuePtr;
                if (*pd->valuePtr == 3) {
                    *pd->valuePtr = 0;
                    return;
                }
                *pd->valuePtr += 1;
            }
        }
    }
}

void PlayerData_DisplayButtons(PlayerDataScreen *pd)
{
    u8 i;

    for (i = 0; i < ARRAY_COUNT(pd->buttonSprites); i++) {
        SpriteInstance *s = &pd->buttonSprites[i];
        s->animId = kPlayerDataButtonAnims[i + (pd->language * 4)].animId;
        s->variant = kPlayerDataButtonAnims[i + (pd->language * 4)].variant;
        s->x = pd->buttonPos[i].x;
        s->y = pd->buttonPos[i].y + i * 16;

        if (i != *pd->valuePtr) {
            s->paletteSlot = 1;
        } else {
            s->paletteSlot = 0;
        }

        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void PlayerData_TaskSlideOut(void)
{
    PlayerDataScreen *pd = TASK_PAYLOAD(gRunningTask);

    PlayerData_UpdatePositions(pd);

    if ((gBgScrollShadow[1][0] <= -200) && (pd->lastScrollX <= -gBgScrollShadow[1][0])) {
        *pd->activeFlagPtr = 0;
        Tasks_Kill(gRunningTask);
        return;
    }

    pd->lastScrollX = -gBgScrollShadow[1][0];

    if (gBgScrollShadow[1][0] >= -100) {
        PlayerData_DisplayButtons(pd);
        PlayerData_DisplayCaption(pd);
        PlayerData_DisplayCursor(pd);
        PlayerData_DisplayTitle(pd);
    }
}

void PlayerData_UpdatePositions(PlayerDataScreen *pd)
{
    s32 unusedValue;
    u8 i;

    for (i = 0; i < 4; i++) {
        unusedValue = i * 8;
        pd->buttonPos[i].x = 40 - gBgScrollShadow[1][0];
        pd->buttonPos[i].y = 50 - gBgScrollShadow[1][1];
    }

    pd->captionX = 120 - gBgScrollShadow[1][0];
    pd->captionY = 135 - gBgScrollShadow[1][1];
    pd->titleX = 120 - (u16)gBgScrollShadow[1][0];
    pd->titleY = 30 - (u16)gBgScrollShadow[1][1];
}

void PlayerData_DisplayTitle(PlayerDataScreen *pd)
{
    SpriteInstance *s = &pd->titleSprite;
    s->animId = kPlayerDataTitleAnims[pd->language].animId;
    s->variant = kPlayerDataTitleAnims[pd->language].variant;
    s->x = pd->titleX;
    s->y = pd->titleY;
    SpriteDraw_Emit(s);
}

void PlayerData_DisplayCaption(PlayerDataScreen *pd)
{
    SpriteInstance *s = &pd->captionSprite;
    s->animId = kOptionsControlsHintTiles[pd->language].animId;
    s->variant = kOptionsControlsHintTiles[pd->language].variant;
    s->x = (s16)pd->captionX;
    s->y = (s16)pd->captionY;
    SpriteDraw_Emit(s);
}

void PlayerData_DisplayCursor(PlayerDataScreen *pd)
{
    SpriteInstance *s = &pd->cursorSprite;
    s->x = pd->buttonPos[*pd->valuePtr].x - 1;
    s->y = pd->buttonPos[*pd->valuePtr].y + (u16)*pd->valuePtr * 16 + 1;
    SpriteDraw_Emit(s);
}

void PlayerData_OnDestroy(TaskNode *t) { }

void PlayerData_TaskConfirmFade(void)
{
    PlayerDataScreen *pd = TASK_PAYLOAD(gRunningTask);

    PlayerData_UpdatePositions(pd);
    PlayerData_DisplayButtons(pd);
    PlayerData_DisplayTitle(pd);
    PlayerData_DisplayCaption(pd);
    PlayerData_DisplayCursor(pd);

    if ((gBgScrollShadow[1][0] <= -200) && (pd->lastScrollX <= -gBgScrollShadow[1][0])) {
        *pd->activeFlagPtr = 0;
        Tasks_Kill(gRunningTask);
        return;
    }
    pd->lastScrollX = -gBgScrollShadow[1][0];
    if (gBlendRegs.fadeAmount > 14) {
        Tasks_Kill(gRunningTask);
    }
}
