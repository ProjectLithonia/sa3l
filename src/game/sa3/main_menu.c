#include "global.h"
#include "core.h"
#include "trig.h"
#include "flags.h"
#include "lib/m4a/m4a.h"
#include "palette_filter.h" // PaletteFilter_UploadObjThroughMap
#include "game/sa3/character_select.h"
#include "game/sa3/title_screen.h"
#include "game/save.h"
#include "game/special_stage.h"
#include "game/sa3/stage/stage.h"
#include "stage_entry.h" // StageEntry_WarpToLevel
#include "constants/songs.h"
#include "constants/tilemaps.h"

typedef struct {
    /* 0x00 */ u8 language;
    /* 0x04 */ u8 *modeFlagPtr;
    /* 0x08 */ u8 messageKind;
    /* 0x0C */ s32 qBubbleX;
    /* 0x10 */ s32 qBubbleY;
    /* 0x14 */ s32 qIconX;
    /* 0x18 */ s32 qIconY;
    /* 0x1C */ SpriteInstance sprBubble;
    /* 0x44 */ SpriteInstance sprCaption;
    /* 0x6C */ SpriteInstance sprMessageExtra;
} MainMenuChaoBubble; /* 0x94 */

typedef struct {
    /* 0x000 */ u8 language;
    /* 0x001 */ u8 entryMode;
    /* 0x002 */ u8 buttonsSettled;
    /* 0x003 */ u8 bgSpinSlow;
    /* 0x004 */ u8 pulsePhase;
    /* 0x005 */ u8 chaoBobPhase;
    /* 0x006 */ u8 chaoState;
    /* 0x007 */ u8 slideSpeeds[4];
    /* 0x00B */ u8 chaoPose;
    /* 0x00C */ u8 subSelection;
    /* 0x00D */ u8 messageState;
    /* 0x00E */ u8 reservedE;
    /* 0x00F */ u8 reservedF;
    /* 0x010 */ s16 highlitButton;
    /* 0x012 */ s16 scanlineOffset;
    /* 0x014 */ s16 secretCodeProgress;
    /* 0x038 */ PointS32 qButtonPos[4];
    /* 0x038 */ PointS32 qSubButtonPos[2];
    /* 0x048 */ s32 qSpecialButtonX;
    /* 0x04C */ s32 qSpecialButtonY;
    /* 0x050 */ s32 qBgScrollX;
    /* 0x054 */ s32 qBgScrollY;
    /* 0x058 */ s32 qChaoX;
    /* 0x05C */ s32 qChaoY;
    /* 0x060 */ s32 qChaoAccessoryX;
    /* 0x064 */ s32 qChaoAccessoryY;
    /* 0x068 */ s16 qPulseScaleX;
    /* 0x06A */ s16 qPulseScaleY;
    /* 0x06C */ u16 reserved6C;
    /* 0x06E */ u16 fadeSetupPending;
    /* 0x070 */ u16 qFadeLevel;
    /* 0x072 */ u16 bgRotation;
    /* 0x074 */ u16 bgScale;
    /* 0x074 */ u8 *vramCursor;
    /* 0x07C */ SpriteInstance sprStoryButtons[2];
    /* 0x0CC */ SpriteInstance sprMultiplayerButtons[2];
    /* 0x11C */ SpriteInstance sprTimeAttackButtons[2];
    /* 0x16C */ SpriteInstance sprOptionsButtons[2];
    /* 0x1BC */ SpriteInstance sprMpFirstOptions[2];
    /* 0x20C */ SpriteInstance sprMpSecondOptions[2];
    /* 0x25C */ SpriteInstance sprSpecialButtons[2];
    /* 0x2AC */ SpriteInstance sprChaoPose;
    /* 0x2D4 */ SpriteInstance sprChaoBody;
    /* 0x2FC */ SpriteInstance sprChaoAccessory;
    /* 0x324 */ SpriteAffineParams tfPulse;
    /* 0x330 */ BgLayerState bgPanel;
    /* 0x370 */ BgLayerState bgBackdrop;
    /* 0x3A0 */ BgLayerState bgOverlay;
} MainMenuScreen; /* 0x3F0 */

void MainMenu_InitState(MainMenuScreen *menu);
void MainMenu_InitChaoSprites(MainMenuScreen *menu);
void MainMenu_InitButtonSprites(MainMenuScreen *menu);
void MainMenu_InitResultsButtonSprites(MainMenuScreen *menu);
void MainMenu_InitBackgrounds(MainMenuScreen *menu);
void MainMenu_UpdateBgSpin(MainMenuScreen *menu);
u8 MainMenu_UpdateScanlineWipe(MainMenuScreen *menu);
void MainMenu_UpdateButtonPulse(MainMenuScreen *menu);
void MainMenu_UpdateChaoPosition(MainMenuScreen *menu);
void MainMenu_UpdateChaoAccessory(MainMenuScreen *menu);
bool32 MainMenu_UpdateSecretCode(MainMenuScreen *menu);
u8 MainMenu_SlideSubButtonsIn(MainMenuScreen *menu);
u8 MainMenu_SlideButtonsIn(MainMenuScreen *menu);
u8 MainMenu_SlideSubButtonsOut(MainMenuScreen *menu);
void MainMenu_DisplayStoryButton(MainMenuScreen *menu);
void MainMenu_DisplayMultiplayerButton(MainMenuScreen *menu);
void MainMenu_DisplayTimeAttackButton(MainMenuScreen *menu);
void MainMenu_DisplayOptionsButton(MainMenuScreen *menu);
void MainMenu_DisplaySubButtonFirst(MainMenuScreen *menu);
void MainMenu_DisplaySubButtonSecond(MainMenuScreen *menu);
void MainMenu_DisplaySpecialStageButton(MainMenuScreen *menu);
void MainMenu_DisplayChao(MainMenuScreen *menu);
void MainMenuChaoMessage_InitSprites(MainMenuChaoBubble *msg, u8 *vram);
void MainMenuChaoMessage_Display(MainMenuChaoBubble *msg);
u8 MainMenu_SlideButtonsOut(MainMenuScreen *menu);
void MainMenu_ScrollBackground(MainMenuScreen *menu);
void MainMenu_UpdateBgAffine(MainMenuScreen *menu);
void MainMenu_ApplyBgScroll(MainMenuScreen *menu);
void MainMenu_TaskFadeIn(void);
void MainMenu_TaskFadeOutToMode(void);
void MainMenu_TaskLaunchSelection(void);
void MainMenu_TaskFadeOutResultsMenu(void);
void MainMenu_TaskSlideOutButtons(void);
void MainMenu_TaskMainSelect(void);
void MainMenu_TaskEntryMultiplayerSubmenu(void);
void MainMenu_TaskEntryTimeAttackSubmenu(void);
void MainMenu_TaskEntryStorySubmenu(void);
void MainMenu_TaskSubmenuFadeIn(void);
void MainMenu_TaskSubmenuSelect(void);
void MainMenu_TaskSubmenuSlideOut(void);
void MainMenu_TaskRestoreMainButtons(void);
void MainMenu_TaskBuildStorySubmenu(void);
void MainMenu_TaskBuildMultiplayerSubmenu(void);
void MainMenu_TaskBuildTimeAttackSubmenu(void);
void MainMenu_TaskInit(void);
void MainMenu_TaskSlideInButtons(void);
void MainMenu_TaskSlideInButtonsReturn(void);
void MainMenu_TaskSlideInSubmenuButtons(void);
void MainMenu_TaskSlideOutSubmenuButtons(void);
void MainMenuChaoMessage_TaskUpdate(void);
void MainMenu_OnDestroy(TaskNode *t);

void MainMenu_CreateChaoMessage(u8 messageKind, void *stateFlag, u8 *vram, s16 posX, s16 posY);

extern void NameEntry_Create(u8);
extern void ConnectionStatus_Create(u8 param0);
extern void LinkLobby_CreateConnectionCheck(u8 param0);
extern void Game_LaunchSinglePakTransfer(u16 ignoredArg);
extern void Game_StartOptions(u16 entryMode);
extern void TimeRecord_Create(u8 param0);
extern TileLoadEntryAnimFirst kMainMenuTimeAttackFirstOptionAnims[4];
extern TileLoadEntryAnimFirst kMainMenuTimeAttackSecondOptionAnims[4];

extern const TileLoadEntryAnimFirst kMainMenuMultiplayerFirstOptionAnims[12];
extern const TileLoadEntryAnimFirst kMainMenuMultiplayerSecondOptionAnims[12];
extern const ColorBits kMainMenuObjPalette[0x40];
extern const TileLoadEntryAnimFirst kMainMenuChaoTileLoads[2];
extern const TileLoadEntryAnimFirst kMainMenuChaoPoseAnims[4];
extern const TileLoadEntryAnimFirst kMainMenuStoryButtonAnims[LANG_COUNT * 2];
extern const TileLoadEntryAnimFirst kMainMenuMultiplayerButtonAnims[LANG_COUNT * 2];
extern const TileLoadEntryAnimFirst kMainMenuTimeAttackButtonAnims[LANG_COUNT * 2];
extern const TileLoadEntryAnimFirst kMainMenuOptionsButtonAnims[LANG_COUNT * 2];
extern const TileLoadEntryAnimFirst kMainMenuStoryFirstOptionAnims[LANG_COUNT * 6];
extern const TileLoadEntryAnimFirst kMainMenuStorySecondOptionAnims[LANG_COUNT * 6];
extern const TileLoadEntryAnimFirst kMainMenuSpecialButtonAnims[LANG_COUNT * 2];
extern const TileLoadEntryAnimFirst kMainMenuResultsButton0Anims[LANG_COUNT * 2];
extern const TileLoadEntryAnimFirst kMainMenuResultsButton1Anims[LANG_COUNT * 2];
extern const TileLoadEntryAnimFirst kMainMenuResultsTimeAttackButton2Anims[LANG_COUNT * 2];
extern const TileLoadEntryAnimFirst kMainMenuResultsBossButton2Anims[LANG_COUNT * 2];
extern const TileLoadEntryAnimFirst kMainMenuResultsButton3Anims[LANG_COUNT * 2];
extern const u16 kMainMenuButtonBgTilemaps[4];
extern const s16 kMainMenuChaoAccessoryOffsets[4][2];
extern const u16 kMainMenuSecretCodeKeys[6];
extern const TaskEntryFn kMainMenuEntryTasks[6];
extern const TileLoadEntryAnimFirst kMainMenuChaoMessageSprites[3];
extern const TileLoadEntryAnimFirst kMainMenuTimeAttackMessageAnims[LANG_COUNT];
extern const TileLoadEntryAnimFirst kMainMenuTimeAttackMessageAltAnims[];
extern const TileLoadEntryAnimFirst kMainMenuMultiplayerMessageAnims[LANG_COUNT];
extern const TileLoadEntryAnimFirst kMainMenuMultiplayerMessageAltAnims[];

void MainMenu_Create(s16 highlitButton, u8 entryMode)
{
    MainMenuScreen *menu;

    gDisplayControl = DISPCNT_MODE_1 | DISPCNT_BG0_ON | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP;
    menu = TASK_PAYLOAD(Tasks_Spawn(MainMenu_TaskInit, sizeof(MainMenuScreen), 0x100U, 0U, MainMenu_OnDestroy));
    gRngState = gFrameCounter;
    menu->highlitButton = highlitButton;
    menu->entryMode = entryMode;
    MainMenu_InitState(menu);

    DmaFill32(3, 0, BG_CHAR_ADDR_FROM_BGCNT(2), 0x40);

    gBgFillTiles[2] = 0;
    gBgFillRects[2][0] = 0;
    gBgFillRects[2][1] = 0;
    gBgFillRects[2][2] = -1;
    gBgFillRects[2][3] = 0x40;
    gBgFillTiles[1] = 0;
    gBgFillRects[1][0] = 0;
    gBgFillRects[1][1] = 0;
    gBgFillRects[1][2] = -1;
    gBgFillRects[1][3] = 0x40;
    gBgFillTiles[0] = 0;
    gBgFillRects[0][0] = 0;
    gBgFillRects[0][1] = 0;
    gBgFillRects[0][2] = -1;
    gBgFillRects[0][3] = 0x40;

    gDisplayControl |= DISPCNT_WIN0_ON;
    gWindowRegs[0] = WIN_RANGE(0, DISPLAY_WIDTH);
    gWindowRegs[2] = WIN_RANGE(0, DISPLAY_HEIGHT);
    gBlendRegs.ctrlBits = 0x3FFF;
    gBlendRegs.fadeAmount = 0x10;

    if (FLAGS_PALETTE_FILTER_OBJ & gCoreFlags) {
        PaletteFilter_UploadObjThroughMap(kMainMenuObjPalette, 0U, ARRAY_COUNT(kMainMenuObjPalette));
    } else {
        DmaCopy16(3, kMainMenuObjPalette, gObjPaletteShadow, sizeof(kMainMenuObjPalette));
        gCoreFlags |= SYS_FLAG_OBJ_PAL_DIRTY;
    }
}

// (98.09%) https://decomp.me/scratch/V4Nme
void MainMenu_InitState(MainMenuScreen *menu)
{
    u32 lang;
    u8 i;

    for (i = 0; i < ARRAY_COUNT(menu->slideSpeeds); i++) {
        menu->slideSpeeds[i] = 0xC;
    }

    if ((menu->entryMode == 0) || (menu->entryMode == 4) || (menu->entryMode == 5)) {
        menu->fadeSetupPending = 0;
    } else {
        menu->fadeSetupPending = 1;
    }

    menu->qFadeLevel = 0;
    menu->subSelection = 0;
    menu->messageState = 0;
    menu->scanlineOffset = -240;
    menu->chaoPose = 2;
    menu->reserved6C = 0;
    menu->pulsePhase = 0;
    menu->buttonsSettled = 0;
    menu->chaoBobPhase = 0;
    menu->reservedE = 1;
    menu->bgRotation = 0;
    menu->bgScale = 0x400;
    menu->reservedF = 1;
    menu->qButtonPos[0].x = 0x12C00;
    menu->qButtonPos[0].y = 0x2000;
    menu->qButtonPos[1].x = 0x15C00;
    menu->qButtonPos[1].y = menu->qButtonPos[0].y + menu->qButtonPos[0].y;
    menu->qButtonPos[2].x = 0x18C00;
    menu->qButtonPos[2].y = menu->qButtonPos[1].y + menu->qButtonPos[0].y;
    menu->qButtonPos[3].x = 0x1BC00;
    menu->qButtonPos[3].y = menu->qButtonPos[2].y + menu->qButtonPos[0].y;
    menu->qChaoX = -Q(40);
    menu->qChaoY = 0x5600;
    menu->qChaoAccessoryX = -Q(40);
    menu->qChaoAccessoryY = 0x5600;
    menu->qSubButtonPos[0].x = 0x18C00;
    menu->qSubButtonPos[0].y = 0x1A00 + menu->qButtonPos[0].y;
    menu->qSubButtonPos[1].x = 0x18C00;
#ifndef NON_MATCHING
    // TODO: Fake-match
    {
        register s32 c4600 asm("r1") = 0x4600;
        register s32 y0 asm("r2") = menu->qButtonPos[0].y;
        register s32 res asm("r0");
        asm("" : "+r"(c4600));
        res = y0 + c4600;
        menu->qSubButtonPos[1].y = res;
    }
#else
    menu->qSubButtonPos[1].y = 0x4600 + menu->qButtonPos[0].y;
#endif
    menu->qSpecialButtonX = 0x3C00;
    menu->qSpecialButtonY = menu->qButtonPos[0].y;
    menu->chaoState = 0;
    menu->qBgScrollX = 0;
    menu->qBgScrollY = 0;
    menu->qPulseScaleX = 0x100;
    menu->qPulseScaleY = 0x100;
#ifndef NON_MATCHING
    // TODO: Fake-match
    {
        register s32 off asm("r7") = offsetof(SaveProfile, language);
        register s32 langVal = *((u8 *)ACTIVE_SAVE_PTR + off);
        register MainMenuScreen *m asm("r1") = menu;
        m->language = langVal;
        m->secretCodeProgress = -1;
        m->vramCursor = OBJ_VRAM0;
    }
#else
    lang = ACTIVE_SAVE_PTR->language;
    menu->language = lang;
    menu->secretCodeProgress = -1;
    menu->vramCursor = OBJ_VRAM0;
#endif
}

void MainMenu_InitChaoSprites(MainMenuScreen *menu)
{
    {
        SpriteInstance *s = &menu->sprChaoBody;
        s->tiles = menu->vramCursor;
        menu->vramCursor += kMainMenuChaoTileLoads[0].tileCount * TILE_SIZE_4BPP;
        s->animId = kMainMenuChaoTileLoads[0].animId;
        s->variant = kMainMenuChaoTileLoads[0].variant;
        s->lastVariantId = -1;
        s->x = (s16)((s32)menu->qChaoX >> 8);
        s->y = (s16)((s32)menu->qChaoY >> 8);
        s->oamOrderBits = 0x140;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    {
        SpriteInstance *s = &menu->sprChaoAccessory;
        s->tiles = menu->vramCursor;
        menu->vramCursor += kMainMenuChaoTileLoads[1].tileCount * TILE_SIZE_4BPP;
        s->animId = kMainMenuChaoTileLoads[1].animId;
        s->variant = kMainMenuChaoTileLoads[1].variant;
        s->lastVariantId = -1;
        s->x = I(menu->qChaoAccessoryX);
        s->y = I(menu->qChaoAccessoryY);
        s->oamOrderBits = 0x140;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    {
        SpriteInstance *s = &menu->sprChaoPose;
        s->tiles = menu->vramCursor;
        menu->vramCursor += kMainMenuChaoPoseAnims[0].tileCount * TILE_SIZE_4BPP;
        s->animId = kMainMenuChaoPoseAnims[0].animId;
        s->variant = kMainMenuChaoPoseAnims[0].variant;
        s->lastVariantId = -1;
        s->x = (s16)((s32)menu->qChaoX >> 8);
        s->y = (s16)((s32)menu->qChaoY >> 8);
        s->oamOrderBits = 0x100;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }
}

void MainMenu_InitButtonSprites(MainMenuScreen *menu)
{
    SpriteInstance *s;
    u8 i;

    for (i = 0; i < ARRAY_COUNT(menu->sprStoryButtons); i++) {
        s = &menu->sprStoryButtons[i];
        s->tiles = menu->vramCursor;
        menu->vramCursor = (u8 *)(menu->vramCursor + 0x800);
        s->animId = kMainMenuStoryButtonAnims[i + menu->language * 2].animId;
        s->variant = kMainMenuStoryButtonAnims[i + menu->language * 2].variant;
        s->lastVariantId = -1;
        s->x = I(menu->qButtonPos[0].x);
        s->y = I(menu->qButtonPos[0].y);
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0x20;
        SpriteAnim_Step(s);
    }

    for (i = 0; i < ARRAY_COUNT(menu->sprMultiplayerButtons); i++) {
        s = &menu->sprMultiplayerButtons[i];
        s->tiles = menu->vramCursor;
        menu->vramCursor += 0x800;
        s->animId = kMainMenuMultiplayerButtonAnims[i + menu->language * 2].animId;
        s->variant = kMainMenuMultiplayerButtonAnims[i + menu->language * 2].variant;
        s->lastVariantId = -1;
        s->x = I(menu->qButtonPos[1].x);
        s->y = I(menu->qButtonPos[1].y);
        s->oamOrderBits = 0x40;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    for (i = 0; i < ARRAY_COUNT(menu->sprTimeAttackButtons); i++) {
        s = &menu->sprTimeAttackButtons[i];
        s->tiles = menu->vramCursor;
        menu->vramCursor += 0x800;
        s->animId = kMainMenuTimeAttackButtonAnims[i + menu->language * 2].animId;
        s->variant = kMainMenuTimeAttackButtonAnims[i + menu->language * 2].variant;
        s->lastVariantId = -1;
        s->x = I(menu->qButtonPos[2].x);
        s->y = I(menu->qButtonPos[2].y);
        s->oamOrderBits = 0x80;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    for (i = 0; i < ARRAY_COUNT(menu->sprOptionsButtons); i++) {
        s = &menu->sprOptionsButtons[i];
        s->tiles = menu->vramCursor;
        menu->vramCursor = (u8 *)(menu->vramCursor + 0x800);
        s->animId = kMainMenuOptionsButtonAnims[i + menu->language * 2].animId;
        s->variant = kMainMenuOptionsButtonAnims[i + menu->language * 2].variant;
        s->lastVariantId = -1;
        s->x = I(menu->qButtonPos[3].x);
        s->y = I(menu->qButtonPos[3].y);
        s->oamOrderBits = 0xC0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    for (i = 0; i < ARRAY_COUNT(menu->sprSpecialButtons); i++) {
        s = &menu->sprSpecialButtons[i];
        s->tiles = menu->vramCursor;
        menu->vramCursor = (u8 *)(menu->vramCursor + 0x800);
        s->animId = kMainMenuSpecialButtonAnims[i + menu->language * 2].animId;
        s->variant = kMainMenuSpecialButtonAnims[i + menu->language * 2].variant;
        s->lastVariantId = -1;
        s->x = I(menu->qSpecialButtonX);
        s->y = I(menu->qSpecialButtonY);
        s->oamOrderBits = 0xC0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }
}

void MainMenu_InitResultsButtonSprites(MainMenuScreen *menu)
{
    SpriteInstance *s;
    u8 i;

    for (i = 0; i < ARRAY_COUNT(menu->sprStoryButtons); i++) {
        s = &menu->sprStoryButtons[i];
        s->tiles = menu->vramCursor;

        if (i == 0) {
            menu->vramCursor += 0x800;
        } else {
            menu->vramCursor += 0x800;
        }

        s->animId = kMainMenuResultsButton0Anims[i + menu->language * 2].animId;
        s->variant = kMainMenuResultsButton0Anims[i + menu->language * 2].variant;
        s->lastVariantId = -1;
        s->x = I(menu->qButtonPos[0].x);
        s->y = I(menu->qButtonPos[0].y);
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0x20;
        SpriteAnim_Step(s);
    }

    for (i = 0; i < 2; i++) {
        s = &menu->sprMultiplayerButtons[i];
        s->tiles = menu->vramCursor;
        if (i == 0) {
            menu->vramCursor = menu->vramCursor + 0x800;
        } else {
            menu->vramCursor = menu->vramCursor + 0x800;
        }
        s->animId = kMainMenuResultsButton1Anims[i + menu->language * 2].animId;
        s->variant = kMainMenuResultsButton1Anims[i + menu->language * 2].variant;
        s->lastVariantId = -1;
        s->x = I(menu->qButtonPos[1].x);
        s->y = I(menu->qButtonPos[1].y);
        s->oamOrderBits = 0x40;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    for (i = 0; i < 2; i++) {
        s = &menu->sprTimeAttackButtons[i];
        s->tiles = menu->vramCursor;
        if (menu->entryMode == 2) {
            menu->vramCursor += 0x800;
            s->animId = kMainMenuResultsTimeAttackButton2Anims[i + menu->language * 2].animId;
            s->variant = kMainMenuResultsTimeAttackButton2Anims[i + menu->language * 2].variant;
        } else if (menu->entryMode == 3) {
            menu->vramCursor += 0x800;
            s->animId = kMainMenuResultsBossButton2Anims[i + menu->language * 2].animId;
            s->variant = kMainMenuResultsBossButton2Anims[i + menu->language * 2].variant;
        }
        s->lastVariantId = -1;
        s->x = I(menu->qButtonPos[2].x);
        s->y = I(menu->qButtonPos[2].y);
        s->oamOrderBits = 0x80;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    for (i = 0; i < 2; i++) {
        s = &menu->sprOptionsButtons[i];
        s->tiles = menu->vramCursor;
        if (i == 0) {
            menu->vramCursor += 0x800;
        } else {
            menu->vramCursor += 0x800;
        }
        s->animId = kMainMenuResultsButton3Anims[i + menu->language * 2].animId;
        s->variant = kMainMenuResultsButton3Anims[i + menu->language * 2].variant;
        s->lastVariantId = -1;
        s->x = (s16)((s32)menu->qButtonPos[3].x >> 8);
        s->y = (s16)((s32)menu->qButtonPos[3].y >> 8);
        s->oamOrderBits = 0xC0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }
}

void MainMenu_InitBackgrounds(MainMenuScreen *menu)
{
    BgLayerState *bg0, *bg1, *bg2;

    gBgControlRegs[0] = BGCNT_SCREENBASE(14) | BGCNT_CHARBASE(1) | BGCNT_PRIORITY(3) | BGCNT_16COLOR | BGCNT_TXT512x256;
    gBgScrollShadow[0][0] = 0;
    gBgScrollShadow[0][1] = 0;
    bg0 = &menu->bgPanel;
    bg0->tileGfx.dstAddr = BG_CHAR_ADDR(1);
    bg0->tileGfx.animId = 0;
    bg0->vramMap = BG_SCREEN_ADDR(14);
    bg0->reserved18 = 0;
    bg0->reserved1A = 0;
    bg0->mapAssetId = TILEMAP_MAIN_MENU_BG0;
    bg0->srcTileX = 0;
    bg0->srcTileY = 0;
    bg0->destTileX = 0;
    bg0->destTileY = 0;
    bg0->viewTilesX = 0x40;
    bg0->viewTilesY = 0x14;
    bg0->paletteOffset = 0;
    bg0->flags = 0;
    BgLayer_RenderTilemap(bg0);

    gBgControlRegs[1] = BGCNT_SCREENBASE(6) | BGCNT_CHARBASE(0) | BGCNT_PRIORITY(1) | BGCNT_16COLOR | BGCNT_TXT256x256;
    gBgScrollShadow[1][0] = 0;
    gBgScrollShadow[1][1] = 0;
    bg1 = &menu->bgOverlay;
    bg1->tileGfx.dstAddr = BG_CHAR_ADDR(0);
    bg1->tileGfx.animId = 0;
    bg1->vramMap = BG_SCREEN_ADDR(6);
    bg1->reserved18 = 0;
    bg1->reserved1A = 0;
    bg1->mapAssetId = TILEMAP_MAIN_MENU_BG1;
    bg1->srcTileX = 0;
    bg1->srcTileY = 0;
    bg1->destTileX = 0;
    bg1->destTileY = 0;
    bg1->viewTilesX = 0x20;
    bg1->viewTilesY = 0x20;
    bg1->paletteOffset = 0;
    bg1->flags = 1;
    BgLayer_RenderTilemap(bg1);

    gBgControlRegs[2] = BGCNT_SCREENBASE(24) | BGCNT_CHARBASE(2) | BGCNT_PRIORITY(2) | BGCNT_256COLOR | BGCNT_AFF128x128;
    gBgScrollShadow[2][0] = 0;
    gBgScrollShadow[2][1] = 0;
    bg2 = &menu->bgBackdrop;
    bg2->tileGfx.dstAddr = BG_CHAR_ADDR(2);
    bg2->tileGfx.animId = 0;
    bg2->vramMap = BG_SCREEN_ADDR(24);
    bg2->reserved18 = 0;
    bg2->reserved1A = 0;
    if (menu->entryMode == 2 || menu->entryMode == 3) {
        bg2->mapAssetId = kMainMenuButtonBgTilemaps[2];
    } else {
        bg2->mapAssetId = kMainMenuButtonBgTilemaps[menu->highlitButton];
    }
    bg2->srcTileX = 0;
    bg2->srcTileY = 0;
    bg2->destTileX = 0;
    bg2->destTileY = 0;
    bg2->viewTilesX = 0x10;
    bg2->viewTilesY = 0x10;
    bg2->paletteOffset = 0;
    bg2->flags = 6;
    BgLayer_RenderTilemap(bg2);
}

#if 01
void MainMenu_TaskFadeIn(void)
{
    MainMenuScreen *menu = TASK_PAYLOAD(gRunningTask);
    if (menu->fadeSetupPending != 0) {
        gDisplayControl |= DISPCNT_WIN0_ON;
        gWindowRegs[0] = WIN_RANGE(0, DISPLAY_WIDTH);
        gWindowRegs[2] = WIN_RANGE(0, DISPLAY_HEIGHT);
        gWindowRegs[4] |= 0x3F;
        gWindowRegs[5] |= 0x1F;
        gBlendRegs.ctrlBits = 0x3FFF;
        gBlendRegs.fadeAmount = 0x10;
        menu->qFadeLevel = 0x1000;
        menu->fadeSetupPending = 0;
    }
    MainMenu_UpdateScanlineWipe(menu);
    MainMenu_UpdateChaoPosition(menu);
    MainMenu_UpdateChaoAccessory(menu);
    MainMenu_UpdateBgSpin(menu);
    MainMenu_ScrollBackground(menu);
    MainMenu_DisplayMultiplayerButton(menu);
    MainMenu_DisplayOptionsButton(menu);
    MainMenu_DisplayStoryButton(menu);
    MainMenu_DisplayTimeAttackButton(menu);
    MainMenu_UpdateBgAffine(menu);
    MainMenu_ApplyBgScroll(menu);
    MainMenu_DisplayChao(menu);
    MainMenu_UpdateSecretCode(menu);
    if (gBlendRegs.fadeAmount != 0) {
        gBlendRegs.fadeAmount = (u16)((u16)menu->qFadeLevel >> 8);
        menu->qFadeLevel -= Q(1);
    } else {
        gBlendRegs.fadeAmount = gBlendRegs.fadeAmount;
        gRunningTask->entryFn = MainMenu_TaskSlideInButtons;
    }
}

void MainMenu_TaskFadeOutToMode(void)
{
    MainMenuScreen *menu = TASK_PAYLOAD(gRunningTask);
    if (menu->fadeSetupPending != 0) {
        gDisplayControl |= DISPCNT_WIN0_ON;
        gWindowRegs[0] = WIN_RANGE(0, DISPLAY_WIDTH);
        gWindowRegs[2] = WIN_RANGE(0, DISPLAY_HEIGHT);
        gWindowRegs[4] |= 0x3F;
        gWindowRegs[5] |= 0x1F;
        gBlendRegs.ctrlBits = 0x3FFF;
        menu->qFadeLevel = 0;
        menu->fadeSetupPending = 0;
    }
    if (menu->highlitButton == 4) {
        MainMenu_UpdateScanlineWipe(menu);
    }
    MainMenu_UpdateButtonPulse(menu);
    MainMenu_UpdateChaoPosition(menu);
    MainMenu_UpdateChaoAccessory(menu);
    MainMenu_UpdateBgSpin(menu);
    MainMenu_ScrollBackground(menu);
    MainMenu_UpdateBgAffine(menu);
    MainMenu_ApplyBgScroll(menu);
    MainMenu_DisplayChao(menu);
    if ((u32)gBlendRegs.fadeAmount <= 0xFU) {
        gBlendRegs.fadeAmount = (u16)((u16)menu->qFadeLevel >> 8);
        menu->qFadeLevel += 0x100;
        return;
    }
    gBlendRegs.fadeAmount = 0x10;
    menu->messageState = 0xB;
    gRunningTask->entryFn = MainMenu_TaskLaunchSelection;
}

void MainMenu_TaskLaunchSelection(void)
{
    MainMenuScreen *menu = TASK_PAYLOAD(gRunningTask);

    switch (menu->highlitButton) {
        case 0:
            if (menu->subSelection == 0) {
                ACTIVE_PLAY_MODE = PLAY_MODE_SOLO;
                gStageData.playerIndex = PLAYER_SLOT_A;
                CharSelect_Create(CHARSEL_ENTRY_STORY_SOLO);
            } else {
                ACTIVE_PLAY_MODE = GAME_MODE_MP_STORY_COOP;
                ConnectionStatus_Create(0);
            }
            break;
        case 1:
            if (menu->subSelection == 0) {
                if (ACTIVE_SAVE_PTR->profileName[0] == 0xFFFF) {
                    NameEntry_Create(2);
                } else {
                    ACTIVE_PLAY_MODE = GAME_MODE_MP_MULTI_PACK;
                    LinkLobby_CreateConnectionCheck(0);
                }
            } else {
                ACTIVE_PLAY_MODE = PLAY_MODE_MP_ONE_CART;
                Game_ResetDisplayState();
                Game_LaunchSinglePakTransfer(0);
            }
            break;
        case 2: {
            StageSession *stgData; // for matching
            if (menu->subSelection == 0) {
                stgData = &gStageData;
                stgData->playMode = PLAY_MODE_TIME_TRIAL;
                stgData->playerIndex = PLAYER_SLOT_A;
            } else {
                stgData = &gStageData;
                stgData->playMode = PLAY_MODE_BOSS_TIME_TRIAL;
                stgData->playerIndex = PLAYER_SLOT_A;
            }
            gStageData.padLayout.keyJump = ACTIVE_SAVE_PTR->padBindings.keyJump;
            gStageData.padLayout.attack = ACTIVE_SAVE_PTR->padBindings.attack;
            gStageData.padLayout.keyTrick = ACTIVE_SAVE_PTR->padBindings.keyTrick;
            CharSelect_Create(CHARSEL_ENTRY_STORY_SOLO);
        } break;
        case 3:
            Game_StartOptions(0);
            break;
        case 4:
            TitleScreen_Create(1);
            break;
        case 10:
            TASKS_DESTROY_EVERY();
            BG_UPDATE_QUEUE_STALL();
            gBgSpriteListCount = 0;
            VRAM_COPY_QUEUE_STALL();
            gStageData.padLayout.keyJump = ACTIVE_SAVE_PTR->padBindings.keyJump;
            gStageData.padLayout.attack = ACTIVE_SAVE_PTR->padBindings.attack;
            gStageData.padLayout.keyTrick = ACTIVE_SAVE_PTR->padBindings.keyTrick;
            ACTIVE_PLAY_MODE = PLAY_MODE_SOLO;
            gStageData.specialStageFromMenu = 1;
            SpecialStage_Create(0, 0, 0);
            break;
        case 11:
            CreditsEndBg_Create(3);
            break;
    }
    if (menu->highlitButton != 0xA) {
        Tasks_Kill(gRunningTask);
    }
}

void MainMenu_TaskFadeOutResultsMenu(void)
{
    MainMenuScreen *menu = TASK_PAYLOAD(gRunningTask);
    s16 selectedButton;

    if (menu->fadeSetupPending != 0) {
        gDisplayControl |= DISPCNT_WIN0_ON;
        gWindowRegs[0] = WIN_RANGE(0, DISPLAY_WIDTH);
        gWindowRegs[2] = WIN_RANGE(0, DISPLAY_HEIGHT);
        gWindowRegs[4] |= 0x3F;
        gWindowRegs[5] |= 0x1F;
        gBlendRegs.ctrlBits = 0x3FFF;
        menu->qFadeLevel = 0;
        menu->fadeSetupPending = 0;
    }
    MainMenu_UpdateScanlineWipe(menu);
    MainMenu_UpdateButtonPulse(menu);
    MainMenu_UpdateChaoPosition(menu);
    MainMenu_UpdateChaoAccessory(menu);
    MainMenu_UpdateBgSpin(menu);
    MainMenu_ScrollBackground(menu);
    MainMenu_UpdateBgAffine(menu);
    MainMenu_ApplyBgScroll(menu);
    MainMenu_DisplayChao(menu);
    if ((u32)gBlendRegs.fadeAmount <= 0xFU) {
        gBlendRegs.fadeAmount = (u16)((u16)menu->qFadeLevel >> 8);
        menu->qFadeLevel += 0x100;
        return;
    }
    gBlendRegs.fadeAmount = 0x10;
    selectedButton = menu->highlitButton;
    switch (selectedButton) {
        case 0:
            Game_ResetDisplayState();
            StageEntry_WarpToLevel((gStageData.zone * 0xA) + gStageData.act, 0);
            gStageData.difficulty = 0;
            return;
        case 1:
            gStageData.playerIndex = 0;
            CharSelect_Create(CHARSEL_ENTRY_TA_RESULTS);
            break;
        case 2:
            if (ACTIVE_PLAY_MODE == PLAY_MODE_TIME_TRIAL) {
                Game_ResetDisplayState();
                TimeRecord_Create(3);
            } else if (ACTIVE_PLAY_MODE == PLAY_MODE_BOSS_TIME_TRIAL) {
                Game_ResetDisplayState();
                TimeRecord_Create(4);
            } else {
                TitleScreen_Create(1);
            }
            break;
        case 3:
            TitleScreen_Create(1);
            break;
        case 4:
            TitleScreen_Create(1);
            break;
    }
    Tasks_Kill(gRunningTask);
    return;
}

void MainMenu_TaskSlideOutButtons(void)
{
    MainMenuScreen *menu = TASK_PAYLOAD(gRunningTask);
    s16 unusedValue;

    MainMenu_UpdateScanlineWipe(menu);
    MainMenu_UpdateButtonPulse(menu);
    MainMenu_UpdateBgSpin(menu);
    MainMenu_ScrollBackground(menu);
    MainMenu_UpdateChaoPosition(menu);
    MainMenu_UpdateChaoAccessory(menu);
    MainMenu_DisplayMultiplayerButton(menu);
    MainMenu_DisplayOptionsButton(menu);
    MainMenu_DisplayStoryButton(menu);
    MainMenu_DisplayTimeAttackButton(menu);
    MainMenu_ApplyBgScroll(menu);
    MainMenu_UpdateBgAffine(menu);
    MainMenu_DisplayChao(menu);

    if (MainMenu_SlideButtonsOut(menu) == 4) {
        if (menu->entryMode == 2 || menu->entryMode == 3) {
            gRunningTask->entryFn = MainMenu_TaskFadeOutResultsMenu;
        } else {
            if (menu->highlitButton == 0) {
                menu->pulsePhase = 0;
                menu->qPulseScaleX = 0x100;
                menu->qPulseScaleY = 0x100;
                gRunningTask->entryFn = MainMenu_TaskBuildStorySubmenu;
            } else if (menu->highlitButton == 1) {
                menu->pulsePhase = 0;
                menu->qPulseScaleX = 0x100;
                menu->qPulseScaleY = 0x100;
                gRunningTask->entryFn = MainMenu_TaskBuildMultiplayerSubmenu;
            } else if (menu->highlitButton == 2) {
                menu->pulsePhase = 0;
                menu->qPulseScaleX = 0x100;
                menu->qPulseScaleY = 0x100;
                gRunningTask->entryFn = MainMenu_TaskBuildTimeAttackSubmenu;
            } else {
                gRunningTask->entryFn = MainMenu_TaskFadeOutToMode;
            }
        }
    }
}

void MainMenu_TaskMainSelect(void)
{
    MainMenuScreen *menu = TASK_PAYLOAD(gRunningTask);
    s16 unusedValue;
    s16 unusedValue2;
    s16 unusedValue3;
    u16 upHeld;
    void *unusedPtr;

    MainMenu_UpdateBgSpin(menu);
    MainMenu_ScrollBackground(menu);
    MainMenu_UpdateChaoPosition(menu);
    MainMenu_UpdateChaoAccessory(menu);
    MainMenu_DisplayMultiplayerButton(menu);
    MainMenu_DisplayOptionsButton(menu);
    MainMenu_DisplayStoryButton(menu);
    MainMenu_DisplayTimeAttackButton(menu);
    MainMenu_ApplyBgScroll(menu);
    MainMenu_UpdateBgAffine(menu);
    MainMenu_DisplayChao(menu);
    if ((menu->secretCodeProgress != 4) && (0x20 & gKeysDown) && (4 & ACTIVE_SAVE_PTR->featureUnlockBits) && (menu->highlitButton == 3)) {
        if ((menu->sprOptionsButtons[0].animId == kMainMenuOptionsButtonAnims[menu->language * 2].animId)
            && (menu->sprOptionsButtons[0].variant == kMainMenuOptionsButtonAnims[menu->language * 2].variant)) {
            m4aSongNumStart(SFX_DPAD_SELECT);
            menu->highlitButton = 0xB;
            menu->fadeSetupPending = 1;
            gRunningTask->entryFn = MainMenu_TaskFadeOutToMode;
            return;
        }
    }
    if (menu->entryMode != 2 && menu->entryMode != 3) {
        if (MainMenu_UpdateSecretCode(menu) == 1) {
            MainMenu_DisplaySpecialStageButton(menu);
            if (menu->secretCodeProgress == 10) {
                menu->pulsePhase = 0;
                menu->qPulseScaleX = 1;
                menu->highlitButton = 10;
                menu->secretCodeProgress = (s16)((u16)menu->secretCodeProgress + 1);
            } else {
                if ((0x20 & gKeysDown) && (menu->highlitButton == 0)) {
                    m4aSongNumStart(SFX_DPAD_SELECT);
                    menu->highlitButton = 0xA;
                    menu->pulsePhase = 0;
                    menu->qPulseScaleX = 0x100;
                    menu->qPulseScaleY = 0x100;
                }
                if ((0x10 & gKeysDown) && (menu->highlitButton == 0xA)) {
                    m4aSongNumStart(SFX_DPAD_SELECT);
                    menu->highlitButton = 0;
                    menu->pulsePhase = 0;
                    menu->qPulseScaleX = 0x100;
                    menu->qPulseScaleY = 0x100;
                }
            }
        }
        if (((u32)(u8)(menu->entryMode - 2) > 1U) && (2 & gKeysDown)) {
            m4aSongNumStart(SFX_ABORT);
            menu->scanlineOffset = 0;
            menu->fadeSetupPending = 1;
            menu->highlitButton = 4;
            menu->chaoState = 3;
            menu->chaoPose = 2;
            goto block_22;
        }
        goto block_20;
    }
block_20:
    if (1 & gKeysDown) {
        m4aSongNumStart(SFX_SELECT);
        menu->fadeSetupPending = 1;
    block_22:
        gRunningTask->entryFn = MainMenu_TaskSlideOutButtons;
        return;
    }
    if (((s32)menu->highlitButton <= 9) && (0xC0 & gKeysAutoRepeat)) {
        m4aSongNumStart(SFX_DPAD_SELECT);
        upHeld = 0x40 & gKeysAutoRepeat;
        if (upHeld != 0) {
            if ((s32)menu->highlitButton <= 0) {
                menu->highlitButton = 3;
            } else {
                menu->highlitButton = (u16)menu->highlitButton - 1;
            }
        } else if (0x80 & gKeysAutoRepeat) {
            if ((s32)menu->highlitButton > 2) {
                menu->highlitButton = (s16)upHeld;
            } else {
                menu->highlitButton = (u16)menu->highlitButton + 1;
            }
        }
        menu->qPulseScaleX = 0x100;
        menu->qPulseScaleY = 0x100;
        menu->tfPulse.qScaleX = 0x100;
        menu->tfPulse.qScaleY = 0x100;
        menu->buttonsSettled = 0;
        menu->pulsePhase = 0x40;
        if ((u32)(u8)(menu->entryMode - 2) > 1U) {
            BgLayerState *bg = &menu->bgBackdrop;
            bg->mapAssetId = kMainMenuButtonBgTilemaps[menu->highlitButton];
            bg->flags = 6;
            BgLayer_RenderTilemap(bg);
        }
    }
    MainMenu_UpdateButtonPulse(menu);
    if ((s32)menu->highlitButton <= 9) {
        menu->chaoPose = (u8)(u16)menu->highlitButton;
        return;
    }
    menu->chaoPose = 0;
}

void MainMenu_TaskEntryMultiplayerSubmenu(void)
{
    MainMenuScreen *menu = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s;
    u16 prevButton;
    u8 *vram;
    u8 i;
    u8 unusedIndex;

    i = 0;
    vram = menu->sprStoryButtons[0].tiles;
    menu->qSubButtonPos[0].x = 0xAA00;
    menu->qSubButtonPos[1].x = 0xAA00;
    menu->qChaoX = 0x5000;
    menu->chaoState = 1;
    menu->bgScale = 0x180;
    menu->bgSpinSlow = 1;
    prevButton = menu->highlitButton;
    menu->subSelection = (u8)prevButton;
    menu->highlitButton = 1U;
    menu->messageState = (u8)prevButton;
    menu->qSubButtonPos[0].y = 0x6400;
    menu->qSubButtonPos[1].y = 0x8200;

    for (i = 0; i < 2; i++) {
        s = &menu->sprMpFirstOptions[i];
        s->tiles = vram;
        vram += 0x800;
        s->animId = kMainMenuMultiplayerFirstOptionAnims[i + (menu->language * 2)].animId;
        s->variant = kMainMenuMultiplayerFirstOptionAnims[i + (menu->language * 2)].variant;
        s->lastVariantId = -1;
        s->x = I(menu->qSubButtonPos[0].x);
        s->y = I(menu->qSubButtonPos[0].y);
        s->oamOrderBits = 0xC0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    for (i = 0; i < 2; i++) {
        s = &menu->sprMpSecondOptions[i];
        s->tiles = vram;
        vram += 0x800;
        s->animId = kMainMenuMultiplayerSecondOptionAnims[i + (menu->language * 2)].animId;
        s->variant = kMainMenuMultiplayerSecondOptionAnims[i + (menu->language * 2)].variant;
        s->lastVariantId = -1;
        s->x = (s16)((s32)menu->qSubButtonPos[1].x >> 8);
        s->y = (s16)((s32)menu->qSubButtonPos[1].y >> 8);
        s->oamOrderBits = 0xC0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    MainMenu_CreateChaoMessage(0U, &menu->messageState, vram, 0x64U, 0x26);
    menu->chaoPose = 2;
    {
        BgLayerState *bg = &menu->bgBackdrop;
        bg->mapAssetId = kMainMenuButtonBgTilemaps[1];
        bg->flags = 6;
        BgLayer_RenderTilemap(bg);
    }
    gRunningTask->entryFn = MainMenu_TaskSubmenuFadeIn;
}

void MainMenu_TaskEntryTimeAttackSubmenu(void)
{
    MainMenuScreen *menu = TASK_PAYLOAD(gRunningTask);
    s32 unusedValue;
    SpriteInstance *s;
    SpriteInstance *unusedSprite;
    u32 langClass;
    u8 *vram;
    u8 lang;
    u8 i;
    u8 unusedIndex;
    void *unusedPtrA;
    void *unusedPtrB;

    i = 0;
    lang = menu->language;
    langClass = (u32)((0 - lang) | lang) >> 0x1F;
    vram = menu->sprStoryButtons[0].tiles;
    menu->qSubButtonPos[0].x = 0xAA00;
    menu->qSubButtonPos[1].x = 0xAA00;
    menu->qChaoX = 0x5000;
    menu->chaoState = 1;
    menu->bgScale = 0x180;
    menu->bgSpinSlow = 1;
    menu->subSelection = (u8)menu->highlitButton;
    menu->highlitButton = 2U;
    menu->qSubButtonPos[0].y = 0x6400;
    menu->qSubButtonPos[1].y = 0x8200;

    for (i = 0; i < 2; i++) {
        s = &menu->sprMpFirstOptions[i];
        s->tiles = vram;
        if (i == 0) {
            vram += 0x800;
        } else {
            vram += 0x800;
        }
        s->animId = kMainMenuTimeAttackFirstOptionAnims[i + (langClass * 2)].animId;
        s->variant = kMainMenuTimeAttackFirstOptionAnims[i + (langClass * 2)].variant;
        s->lastVariantId = -1;
        s->x = (s16)((s32)menu->qSubButtonPos[0].x >> 8);
        s->y = (s16)((s32)menu->qSubButtonPos[0].y >> 8);
        s->oamOrderBits = 0xC0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    for (i = 0; i < 2; i++) {
        s = &menu->sprMpSecondOptions[i];
        s->tiles = vram;
        if (i == 0) {
            vram += 0x800;
        } else {
            vram += 0x800;
        }
        s->animId = kMainMenuTimeAttackSecondOptionAnims[i + (langClass * 2)].animId;
        s->variant = kMainMenuTimeAttackSecondOptionAnims[i + (langClass * 2)].variant;
        s->lastVariantId = -1;
        s->x = (s16)((s32)menu->qSubButtonPos[1].x >> 8);
        s->y = (s16)((s32)menu->qSubButtonPos[1].y >> 8);
        s->oamOrderBits = 0xC0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    menu->messageState = 0;
    MainMenu_CreateChaoMessage(1U, &menu->messageState, vram, 0x58U, 0x22);
    menu->chaoPose = 2;

    {
        BgLayerState *bg = &menu->bgBackdrop;
        bg->mapAssetId = kMainMenuButtonBgTilemaps[2];
        bg->flags = 6;
        BgLayer_RenderTilemap(bg);
    }
    gRunningTask->entryFn = MainMenu_TaskSubmenuFadeIn;
}

void MainMenu_TaskEntryStorySubmenu(void)
{
    MainMenuScreen *menu = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s;
    u16 prevButton;
    u8 *vram;
    u8 i;

    i = 0;
    vram = menu->sprStoryButtons[0].tiles;
    menu->qSubButtonPos[0].x = 0xAA00;
    menu->qSubButtonPos[1].x = 0xAA00;
    menu->qChaoX = 0x5000;
    menu->chaoState = 1;
    menu->bgScale = 0x180;
    menu->bgSpinSlow = 1;
    prevButton = menu->highlitButton;
    menu->subSelection = (u8)prevButton;
    menu->chaoPose = prevButton + 1;
    menu->highlitButton = 0U;
    menu->qSubButtonPos[0].y = (s32)(menu->qButtonPos[0].y + 0x1A00);
    menu->qSubButtonPos[1].y = (s32)(menu->qButtonPos[2].y + 0x600);

    for (i = 0; i < 2; i++) {
        s = &menu->sprMpFirstOptions[i];
        s->tiles = vram;
        vram += 0x800;
        s->animId = kMainMenuStoryFirstOptionAnims[i + (menu->language * 2)].animId;
        s->variant = kMainMenuStoryFirstOptionAnims[i + (menu->language * 2)].variant;
        s->lastVariantId = -1;
        s->x = (s16)((s32)menu->qSubButtonPos[0].x >> 8);
        s->y = (s16)((s32)menu->qSubButtonPos[0].y >> 8);
        s->oamOrderBits = 0xC0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    for (i = 0; i < 2; i++) {
        s = &menu->sprMpSecondOptions[i];
        s->tiles = vram;
        vram += 0x800;
        s->animId = kMainMenuStorySecondOptionAnims[i + (menu->language * 2)].animId;
        s->variant = kMainMenuStorySecondOptionAnims[i + (menu->language * 2)].variant;
        s->lastVariantId = -1;
        s->x = (s16)((s32)menu->qSubButtonPos[1].x >> 8);
        s->y = (s16)((s32)menu->qSubButtonPos[1].y >> 8);
        s->oamOrderBits = 0xC0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    {
        BgLayerState *bg = &menu->bgBackdrop;
        bg->mapAssetId = kMainMenuButtonBgTilemaps[0];
        bg->flags = 6;
        BgLayer_RenderTilemap(bg);
    }
    gRunningTask->entryFn = MainMenu_TaskSubmenuFadeIn;
}

void MainMenu_TaskSubmenuFadeIn(void)
{
    MainMenuScreen *menu = TASK_PAYLOAD(gRunningTask);
    if (menu->fadeSetupPending != 0) {
        gDisplayControl |= 0x2000;
        gWindowRegs[0] = 0xF0;
        gWindowRegs[2] = 0xA0;
        gWindowRegs[4] |= 0x3F;
        gWindowRegs[5] |= 0x1F;
        gBlendRegs.ctrlBits = 0x3FFF;
        gBlendRegs.fadeAmount = 0x10;
        menu->qFadeLevel = 0x1000;
        menu->fadeSetupPending = 0;
    }
    MainMenu_UpdateChaoPosition(menu);
    MainMenu_UpdateChaoAccessory(menu);
    MainMenu_UpdateButtonPulse(menu);
    MainMenu_UpdateBgSpin(menu);
    MainMenu_ScrollBackground(menu);
    MainMenu_DisplaySubButtonSecond(menu);
    MainMenu_DisplaySubButtonFirst(menu);
    MainMenu_UpdateBgAffine(menu);
    MainMenu_ApplyBgScroll(menu);
    MainMenu_DisplayChao(menu);
    if (gBlendRegs.fadeAmount != 0) {
        gBlendRegs.fadeAmount = (u16)((u16)menu->qFadeLevel >> 8);
        menu->qFadeLevel -= Q(1);
        return;
    }
    gBlendRegs.fadeAmount = gBlendRegs.fadeAmount;
    gRunningTask->entryFn = MainMenu_TaskSubmenuSelect;
}

void MainMenu_TaskSubmenuSelect(void)
{
    MainMenuScreen *menu = TASK_PAYLOAD(gRunningTask);
    s16 unusedValue;
    s16 unusedValue2;
    u16 unusedWord;
    u8 unusedByte;
    u8 unusedByte2;
    void (*unusedFn)(MainMenuScreen *);

    MainMenu_UpdateBgSpin(menu);
    MainMenu_ScrollBackground(menu);
    MainMenu_UpdateChaoPosition(menu);
    MainMenu_UpdateChaoAccessory(menu);
    MainMenu_DisplaySubButtonSecond(menu);
    MainMenu_DisplaySubButtonFirst(menu);
    MainMenu_ApplyBgScroll(menu);
    MainMenu_UpdateBgAffine(menu);
    MainMenu_DisplayChao(menu);

    if (2 & gKeysDown) {
        m4aSongNumStart(SFX_ABORT);
        menu->scanlineOffset = 0;
        menu->fadeSetupPending = 1;
        menu->chaoState = 2;
        menu->subSelection = 0;
        menu->messageState = 0xB;
        gRunningTask->entryFn = MainMenu_TaskSubmenuSlideOut;
    } else {
        if (0xC0 & gKeysAutoRepeat) {
            m4aSongNumStart(SFX_DPAD_SELECT);
            if (menu->subSelection == 1) {
                menu->subSelection = 0;
            } else {
                menu->subSelection = 1;
            }

            if (menu->highlitButton == 0) {
                menu->chaoPose = menu->subSelection + 1;
            } else if (menu->highlitButton == 1) {
                menu->chaoPose = menu->subSelection + 2;
                menu->messageState = menu->subSelection;
            } else if (menu->highlitButton == 2) {
                menu->chaoPose = menu->subSelection + 2;
                if (!(2 & ACTIVE_SAVE_PTR->featureUnlockBits)) {
                    menu->messageState = menu->subSelection;
                }
            }
            menu->qPulseScaleX = 0x100;
            menu->qPulseScaleY = 0x100;
            menu->tfPulse.qScaleX = 0x100;
            menu->tfPulse.qScaleY = 0x100;
            menu->buttonsSettled = 0;
            menu->pulsePhase = 0x40;
        }

        MainMenu_UpdateButtonPulse(menu);
        if (1 & gKeysDown) {
            if (menu->highlitButton == 2) {
                if (!(2 & ACTIVE_SAVE_PTR->featureUnlockBits) && (menu->subSelection == 1)) {
                    m4aSongNumStart(SFX_MAIN_MENU_LOCKED_BUTTON);
                    return;
                }
                m4aSongNumStart(SFX_SELECT);
                menu->fadeSetupPending = 1;
            } else {
                m4aSongNumStart(SFX_SELECT);
                menu->fadeSetupPending = 1;
            }
            gRunningTask->entryFn = MainMenu_TaskSlideOutSubmenuButtons;
        }
    }
}

void MainMenu_TaskSubmenuSlideOut(void)
{
    MainMenuScreen *menu = TASK_PAYLOAD(gRunningTask);
    MainMenu_UpdateButtonPulse(menu);
    MainMenu_UpdateBgSpin(menu);
    MainMenu_ScrollBackground(menu);
    MainMenu_UpdateChaoPosition(menu);
    MainMenu_UpdateChaoAccessory(menu);
    MainMenu_DisplaySubButtonSecond(menu);
    MainMenu_DisplaySubButtonFirst(menu);
    MainMenu_ApplyBgScroll(menu);
    MainMenu_UpdateBgAffine(menu);
    MainMenu_DisplayChao(menu);
    if (MainMenu_SlideSubButtonsOut(menu) == 2) {
        menu->pulsePhase = 0;
        menu->qPulseScaleX = 0x100;
        menu->qPulseScaleY = 0x100;
        gRunningTask->entryFn = MainMenu_TaskRestoreMainButtons;
    }
}

void MainMenu_TaskRestoreMainButtons(void)
{
    MainMenuScreen *menu = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s;
    u8 *vram;
    u8 i = 0;

    MainMenu_UpdateBgSpin(menu);
    MainMenu_ScrollBackground(menu);
    MainMenu_UpdateChaoPosition(menu);
    MainMenu_UpdateChaoAccessory(menu);
    MainMenu_ApplyBgScroll(menu);
    MainMenu_UpdateBgAffine(menu);
    MainMenu_DisplayChao(menu);

    vram = menu->sprStoryButtons[0].tiles;

    for (i = 0; i < 2; i++) {
        s = &menu->sprStoryButtons[i];
        s->tiles = vram;
        vram += 0x800;
        s->animId = kMainMenuStoryButtonAnims[i + (menu->language * 2)].animId;
        s->variant = kMainMenuStoryButtonAnims[i + (menu->language * 2)].variant;
        s->lastVariantId = -1;
        s->x = (s16)((s32)menu->qButtonPos[0].x >> 8);
        s->y = (s16)((s32)menu->qButtonPos[0].y >> 8);
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0x20;
        SpriteAnim_Step(s);
    }

    for (i = 0; i < 2; i++) {
        s = &menu->sprMultiplayerButtons[i];
        s->tiles = vram;
        vram += 0x800;
        s->animId = kMainMenuMultiplayerButtonAnims[i + (menu->language * 2)].animId;
        s->variant = kMainMenuMultiplayerButtonAnims[i + (menu->language * 2)].variant;
        s->lastVariantId = -1;
        s->x = (s16)((s32)menu->qButtonPos[1].x >> 8);
        s->y = (s16)((s32)menu->qButtonPos[1].y >> 8);
        s->oamOrderBits = 0x40;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    for (i = 0; i < 2; i++) {
        s = &menu->sprTimeAttackButtons[i];
        s->tiles = vram;
        vram += 0x800;
        s->animId = kMainMenuTimeAttackButtonAnims[i + (menu->language * 2)].animId;
        s->variant = kMainMenuTimeAttackButtonAnims[i + (menu->language * 2)].variant;
        s->lastVariantId = -1;
        s->x = (s16)((s32)menu->qButtonPos[2].x >> 8);
        s->y = (s16)((s32)menu->qButtonPos[2].y >> 8);
        s->oamOrderBits = 0x80;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    for (i = 0; i < 2; i++) {
        s = &menu->sprOptionsButtons[i];
        s->tiles = vram;
        vram += 0x800;
        s->animId = kMainMenuOptionsButtonAnims[i + (menu->language * 2)].animId;
        s->variant = kMainMenuOptionsButtonAnims[i + (menu->language * 2)].variant;
        s->lastVariantId = -1;
        s->x = (s16)((s32)menu->qButtonPos[3].x >> 8);
        s->y = (s16)((s32)menu->qButtonPos[3].y >> 8);
        s->oamOrderBits = 0xC0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    for (i = 0; i < 2; i++) {
        s = &menu->sprSpecialButtons[i];
        s->tiles = vram;
        vram += 0x800;
        s->animId = kMainMenuSpecialButtonAnims[i + (menu->language * 2)].animId;
        s->variant = kMainMenuSpecialButtonAnims[i + (menu->language * 2)].variant;
        s->lastVariantId = -1;
        s->x = (s16)((s32)menu->qSpecialButtonX >> 8);
        s->y = (s16)((s32)menu->qSpecialButtonY >> 8);
        s->oamOrderBits = 0xC0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    gRunningTask->entryFn = MainMenu_TaskSlideInButtonsReturn;
}

void MainMenu_TaskBuildStorySubmenu(void)
{
    MainMenuScreen *menu = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s;
#ifndef NON_MATCHING
    register u8 *vram asm("r5");
#else
    u8 *vram;
#endif
    u8 i;

    i = 0;
    menu->qSubButtonPos[0].y = (s32)(menu->qButtonPos[0].y + 0x1A00);
    menu->qSubButtonPos[1].y = (s32)(menu->qButtonPos[2].y + 0x600);
    MainMenu_UpdateBgSpin(menu);
    MainMenu_ScrollBackground(menu);
    MainMenu_UpdateChaoPosition(menu);
    MainMenu_UpdateChaoAccessory(menu);
    MainMenu_ApplyBgScroll(menu);
    MainMenu_UpdateBgAffine(menu);
    MainMenu_DisplayChao(menu);
    vram = menu->sprStoryButtons[0].tiles;

    for (i = 0; i < 2; i++) {
        s = &menu->sprMpFirstOptions[i];
        s->tiles = vram;
        vram += 0x800;
        s->animId = kMainMenuStoryFirstOptionAnims[i + (menu->language * 2)].animId;
        s->variant = kMainMenuStoryFirstOptionAnims[i + (menu->language * 2)].variant;
        s->lastVariantId = -1;
        s->x = (s16)((s32)menu->qSubButtonPos[0].x >> 8);
        s->y = (s16)((s32)menu->qSubButtonPos[0].y >> 8);
        s->oamOrderBits = 0xC0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    for (i = 0; i < 2; i++) {
        s = &menu->sprMpSecondOptions[i];
        s->tiles = vram;
        vram += 0x800;
        s->animId = kMainMenuStorySecondOptionAnims[i + (menu->language * 2)].animId;
        s->variant = kMainMenuStorySecondOptionAnims[i + (menu->language * 2)].variant;
        s->lastVariantId = -1;
        s->x = (s16)((s32)menu->qSubButtonPos[1].x >> 8);
        s->y = (s16)((s32)menu->qSubButtonPos[1].y >> 8);
        s->oamOrderBits = 0xC0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }
    menu->chaoPose = 1;
    gRunningTask->entryFn = MainMenu_TaskSlideInSubmenuButtons;
}

void MainMenu_UpdateBgSpin(MainMenuScreen *menu)
{
    s32 unusedValue;
    u16 *unusedPtr;
    u16 unusedWord;
    u16 unusedWord2;

    if (menu->bgSpinSlow == 0) {
        menu->bgRotation -= Q(4);
    } else {
        menu->bgRotation -= Q(1);
    }

    if ((u32)menu->bgScale > 0x180U) {
        menu->bgScale -= 0x20;
        if (menu->bgScale <= 0x180U) {
            menu->bgSpinSlow = 1;
        }
    } else {
        menu->bgScale = 0x180;
    }
}

u8 MainMenu_UpdateScanlineWipe(MainMenuScreen *menu)
{
    u16 wipeOffset;
    u16 unusedWord;
    u16 scanline;
    u16 bandIndex;
    u16 *hblankOffsets;
    s32 offset = 10;

    scanline = 0;
    bandIndex = 0;
    gCoreFlags |= 4;
    gHBlankDmaDest = (void *)&REG_BG0HOFS;
    gHBlankDmaBytes = 2;
    hblankOffsets = gHBlankScrollFront;
    wipeOffset = menu->scanlineOffset;
    if ((u32)menu->chaoState <= 2U) {
        do {
            if (bandIndex & 1) {
                *hblankOffsets = (u16)(0 - wipeOffset);
            } else {
                *hblankOffsets = wipeOffset;
            }
            hblankOffsets += 1;
            if ((7 & scanline) == 7) {
                bandIndex += 1;
            }
            scanline += 1;
        } while ((u32)scanline < DISPLAY_HEIGHT);
        if ((s32)(s16)menu->scanlineOffset < 0) {
            menu->scanlineOffset += offset;
            return 0;
        } else {
            // TODO: Remove goto!
            goto block_18;
        }
    }
    do {
        if (bandIndex & 1) {
            *hblankOffsets = (u16)(0 - wipeOffset);
        } else {
            *hblankOffsets = wipeOffset;
        }
        hblankOffsets += 1;
        if ((7 & scanline) == 7) {
            bandIndex += 1;
        }
        scanline += 1;
    } while ((u32)scanline < 160);
    if ((s32)(s16)menu->scanlineOffset <= -260) {
    block_18:
        return 1;
    }
    menu->scanlineOffset -= offset;
    return 0;
}

void MainMenu_UpdateButtonPulse(MainMenuScreen *menu)
{
    s32 unusedValue;

    menu->pulsePhase += 2;
    menu->qPulseScaleX = SIN_AS_Q8(menu->pulsePhase * 4) + (SIN_AS_Q8(menu->pulsePhase * 4) >> 1);
    if ((menu->qPulseScaleX == 0) || (menu->qPulseScaleX == 0xFF)) {
        menu->qPulseScaleX = SIN_AS_Q8(((menu->pulsePhase + 3) & 0xFF) * 4) + (SIN_AS_Q8(((menu->pulsePhase + 3) & 0xFF) * 4) >> 1);
    }
    menu->qPulseScaleY = 0x180;
}

void MainMenu_UpdateChaoPosition(MainMenuScreen *menu)
{
    s32 retreatX;
    s32 currentX;
    s32 steppedX;
    s32 unusedValue;
    u8 unusedByte;

    menu->chaoBobPhase += 3;
    currentX = menu->qChaoX;
    if ((currentX <= 0x5000) && (menu->chaoState == 0)) {
        steppedX = currentX + 0x400;
        menu->qChaoX = steppedX;
        if (steppedX > 0x4FFF) {
            menu->chaoState = 2;
        }
    } else {
        if ((menu->qChaoX > 0x4FFF) && (menu->chaoState == 1)) {
            retreatX = menu->qChaoX - Q(3);
            menu->qChaoX = retreatX;
            if (retreatX <= 0x5000) {
                menu->qChaoX = 0x5000;
                menu->chaoState = 2;
            }
        } else if (menu->chaoState == 3) {
            menu->qChaoX = (s32)(menu->qChaoX - Q(4));
        }
    }
    menu->qChaoY = ((COS_AS_Q8(menu->chaoBobPhase * 4) * 4) + Q(86));
}

void MainMenu_UpdateChaoAccessory(MainMenuScreen *menu)
{
    s32 unusedValueA;
    s32 unusedValueB;

    menu->chaoBobPhase += 3;
    if (menu->chaoState == 0) {
        menu->qChaoAccessoryX = (s32)(menu->qChaoX - Q(3));
        menu->qChaoAccessoryY = menu->qChaoY - Q(54);
    } else if (menu->chaoState == 1) {
        menu->qChaoAccessoryX = menu->qChaoX + Q(3);
        menu->qChaoAccessoryY = menu->qChaoY - Q(54);
    } else if (menu->chaoState == 2) {
        menu->qChaoAccessoryX = menu->qChaoX - Q(kMainMenuChaoAccessoryOffsets[menu->chaoPose][0]);
        menu->qChaoAccessoryY = menu->qChaoY + Q(kMainMenuChaoAccessoryOffsets[menu->chaoPose][1]);
    } else if (menu->chaoState == 3) {
        menu->qChaoAccessoryX = menu->qChaoX + Q(3);
        menu->qChaoAccessoryY = menu->qChaoY - Q(54);
    }
    menu->qChaoAccessoryY += SIN_AS_Q8(menu->chaoBobPhase * 4) * 2;
}

bool32 MainMenu_UpdateSecretCode(MainMenuScreen *menu)
{
    s16 unusedValue;
    u16 unusedWordA;
    u16 unusedWordB;
    u16 unusedWordC;

    if ((0x7F & ACTIVE_SAVE_PTR->emeraldMask) == 0x7F) {
        if (menu->secretCodeProgress <= 9) {
            if (gKeysDown & kMainMenuSecretCodeKeys[menu->secretCodeProgress + 1]) {
                if (++menu->secretCodeProgress == 5) {
                    m4aSongNumStart(SFX_DPAD_SELECT);
                    menu->secretCodeProgress = 0xAU;
                    return 1;
                }
            } else if (gKeysDown & kMainMenuSecretCodeKeys[0]) {
                menu->secretCodeProgress = 0;
            } else {
                if (gKeysDown) {
                    menu->secretCodeProgress = -1;
                }
                if (gKeysDown & kMainMenuSecretCodeKeys[0]) {
                    menu->secretCodeProgress = +1;
                }
            }
        } else {
            return 1;
        }
    }
    return 0;
}

void MainMenu_DisplayStoryButton(MainMenuScreen *menu)
{
    SpriteInstance *s;
    SpriteAffineParams *tf = &menu->tfPulse;
    u8 unusedByte;
    u8 i;

    for (i = 0; i < 2; i++) {
        s = &menu->sprStoryButtons[i];
        if (menu->highlitButton == 0) {
            if ((s32)menu->qPulseScaleX <= 0) {
                s->paletteSlot = 3;
            } else {
                s->paletteSlot = 1;
            }
        } else {
            s->paletteSlot = 0;
        }
        s->x = (s16)((s32)menu->qButtonPos[0].x >> 8);
        s->y = (s16)((s32)menu->qButtonPos[0].y >> 8);
        if (menu->highlitButton == 0) {
            s->frameFlags |= 0x61;
            tf->rotation = 0;
            tf->qScaleX = menu->qPulseScaleX;
            tf->qScaleY = menu->qPulseScaleY;
            tf->x = s->x;
            tf->y = s->y;
            SpriteXform_Apply(s, tf);
        } else {
            s->frameFlags = 0;
        }
        SpriteDraw_Emit(s);
    }
}

void MainMenu_DisplayMultiplayerButton(MainMenuScreen *menu)
{
    SpriteAffineParams *tf = &menu->tfPulse;
    SpriteInstance *s;
    s16 unusedValue;
    u8 unusedByte;
    u8 i;

    i = 0;
    do {
        s = &menu->sprMultiplayerButtons[i];
        if (menu->highlitButton == 1) {
            if ((s32)menu->qPulseScaleX <= 0) {
                s->paletteSlot = 3;
            } else {
                s->paletteSlot = 1;
            }
        } else {
            s->paletteSlot = 0;
        }
        s->x = (s16)((s32)menu->qButtonPos[1].x >> 8);
        s->y = (s16)((s32)menu->qButtonPos[1].y >> 8);
        if (menu->highlitButton == 1) {
            s->frameFlags |= 0x61;
            tf->rotation = 0;
            tf->qScaleX = menu->qPulseScaleX;
            tf->qScaleY = menu->qPulseScaleY;
            tf->x = s->x;
            tf->y = s->y;
            SpriteXform_Apply(s, tf);
        } else {
            s->frameFlags = 0;
        }
        SpriteDraw_Emit(s);
        i += 1;
    } while ((u32)i <= 1U);
}

void MainMenu_DisplayTimeAttackButton(MainMenuScreen *menu)
{
    SpriteAffineParams *tf = &menu->tfPulse;
    SpriteInstance *s;
    u8 unusedByte;
    u8 i;

    for (i = 0; i < 2; i++) {
        s = &menu->sprTimeAttackButtons[i];
        if (menu->highlitButton == 2) {
            if ((s32)menu->qPulseScaleX <= 0) {
                s->paletteSlot = 3;
            } else {
                s->paletteSlot = 1;
            }
        } else {
            s->paletteSlot = 0;
        }
        s->x = (s16)((s32)menu->qButtonPos[2].x >> 8);
        s->y = (s16)((s32)menu->qButtonPos[2].y >> 8);
        if (menu->highlitButton == 2) {
            s->frameFlags |= 0x61;
            tf->rotation = 0;
            tf->qScaleX = menu->qPulseScaleX;
            tf->qScaleY = menu->qPulseScaleY;
            tf->x = s->x;
            tf->y = s->y;
            SpriteXform_Apply(s, tf);
        } else {
            s->frameFlags = 0;
        }
        SpriteDraw_Emit(s);
    }
}

void MainMenu_DisplayOptionsButton(MainMenuScreen *menu)
{
    SpriteAffineParams *tf = &menu->tfPulse;
    SpriteInstance *s;
    s16 highlit;
    u8 unusedByte;
    u8 i;

    i = 0;
    do {
        s = &menu->sprOptionsButtons[i];
        highlit = menu->highlitButton;
        if (highlit == 3) {
            if ((s32)menu->qPulseScaleX <= 0) {
                s->paletteSlot = 3;
            } else {
                s->paletteSlot = 1;
            }
        } else {
            s->paletteSlot = 0;
        }
        s->x = (s16)((s32)menu->qButtonPos[3].x >> 8);
        s->y = (s16)((s32)menu->qButtonPos[3].y >> 8);
        if (menu->highlitButton == 3) {
            s->frameFlags |= 0x61;
            tf->rotation = 0;
            tf->qScaleX = menu->qPulseScaleX;
            tf->qScaleY = menu->qPulseScaleY;
            tf->x = s->x;
            tf->y = s->y;
            SpriteXform_Apply(s, tf);
        } else {
            s->frameFlags = 0;
        }
        SpriteDraw_Emit(s);
        i += 1;
    } while ((u32)i <= 1U);
}

void MainMenu_DisplaySubButtonFirst(MainMenuScreen *menu)
{
    SpriteAffineParams *tf = &menu->tfPulse;
    SpriteInstance *s;
    u8 unusedByte;
    u8 i;

    for (i = 0; i < 2; i++) {
        s = &menu->sprMpFirstOptions[i];
        if (menu->subSelection == 0) {
            if ((s32)menu->qPulseScaleX <= 0) {
                s->paletteSlot = 3;
            } else {
                s->paletteSlot = 1;
            }
        } else {
            s->paletteSlot = 0;
        }
        s->x = (s16)((s32)menu->qSubButtonPos[0].x >> 8);
        s->y = (s16)((s32)menu->qSubButtonPos[0].y >> 8);
        if (menu->subSelection == 0) {
            s->frameFlags |= 0x61;
            tf->rotation = 0;
            tf->qScaleX = menu->qPulseScaleX;
            tf->qScaleY = menu->qPulseScaleY;
            tf->x = s->x;
            tf->y = s->y;
            SpriteXform_Apply(s, tf);
        } else {
            s->frameFlags = 0;
        }
        SpriteDraw_Emit(s);
    }
}

void MainMenu_DisplaySubButtonSecond(MainMenuScreen *menu)
{
    SpriteAffineParams *tf = &menu->tfPulse;
    SpriteInstance *s;
    u8 selection;
    u8 unusedByte;
    u8 i;

    i = 0;
    do {
        s = &menu->sprMpSecondOptions[i];
        selection = menu->subSelection;
        if (selection == 1) {
            if ((s32)menu->qPulseScaleX <= 0) {
                s->paletteSlot = 3;
            } else {
                s->paletteSlot = 1;
            }
        } else {
            s->paletteSlot = 0;
        }
        s->x = (s16)((s32)menu->qSubButtonPos[1].x >> 8);
        s->y = (s16)((s32)menu->qSubButtonPos[1].y >> 8);
        if (menu->subSelection == 1) {
            s->frameFlags |= 0x61;
            tf->rotation = 0;
            tf->qScaleX = menu->qPulseScaleX;
            tf->qScaleY = menu->qPulseScaleY;
            tf->x = s->x;
            tf->y = s->y;
            SpriteXform_Apply(s, tf);
        } else {
            s->frameFlags = 0;
        }
        SpriteDraw_Emit(s);
        i += 1;
    } while ((u32)i <= 1U);
}

void MainMenu_DisplaySpecialStageButton(MainMenuScreen *menu)
{
    SpriteAffineParams *tf = &menu->tfPulse;
    SpriteInstance *s;
    u8 unusedByte;
    u8 i;

    i = 0;
    do {
        s = &menu->sprSpecialButtons[i];
        if ((s32)menu->highlitButton > 9) {
            if ((s32)menu->qPulseScaleX <= 0) {
                s->paletteSlot = 3;
            } else {
                s->paletteSlot = 1;
            }
        } else {
            s->paletteSlot = 0;
        }
        s->x = (s16)((s32)menu->qSpecialButtonX >> 8);
        s->y = (s16)((s32)menu->qSpecialButtonY >> 8);
        if ((s32)menu->highlitButton > 9) {
            s->frameFlags |= 0x61;
            tf->rotation = 0;
            tf->qScaleX = menu->qPulseScaleX;
            tf->qScaleY = menu->qPulseScaleY;
            tf->x = s->x;
            tf->y = s->y;
            SpriteXform_Apply(s, tf);
        } else {
            s->frameFlags = 0;
        }
        SpriteDraw_Emit(s);
        i += 1;
    } while ((u32)i <= 1U);
}

void MainMenu_DisplayChao(MainMenuScreen *menu)
{
    SpriteInstance *s = &menu->sprChaoBody;
    u32 unusedWordA;
    u32 unusedWordB;
    u8 chaoMode;
    u8 accessoryChaoMode;

    s->x = (s16)((s32)menu->qChaoX >> 8);
    s->y = (s16)((s32)menu->qChaoY >> 8);
    chaoMode = menu->chaoState;
    if ((chaoMode == 1) || (chaoMode == 3)) {
        s->frameFlags = s->frameFlags | 0x400;
    } else {
        s->frameFlags = s->frameFlags & 0xFFFFFBFF;
    }
    SpriteDraw_Emit(s);
    s = &menu->sprChaoAccessory;
    s->x = (s16)((s32)menu->qChaoAccessoryX >> 8);
    s->y = (s16)((s32)menu->qChaoAccessoryY >> 8);
    SpriteDraw_Emit(s);
    s = &menu->sprChaoPose;
    s->animId = kMainMenuChaoPoseAnims[menu->chaoPose].animId;
    s->variant = kMainMenuChaoPoseAnims[menu->chaoPose].variant;
    s->lastVariantId = -1;
    s->x = (s16)((s32)menu->qChaoX >> 8);
    s->y = (s16)((s32)menu->qChaoY >> 8);
    accessoryChaoMode = menu->chaoState;
    if ((accessoryChaoMode == 1) || (accessoryChaoMode == 3)) {
        s->frameFlags = s->frameFlags | 0x400;
    } else {
        s->frameFlags = s->frameFlags & 0xFFFFFBFF;
    }
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void MainMenu_TaskBuildMultiplayerSubmenu(void)
{
    MainMenuScreen *menu = TASK_PAYLOAD(gRunningTask);
    TileLoadEntryAnimFirst *unusedInfo;
    SpriteInstance *s;
    TileLoadEntryAnimFirst *unusedInfo2;
    TileLoadEntryAnimFirst *unusedInfo3;
    s16 unusedValue;
    u8 i = 0;
    u8 *vram = NULL;
    u8 unusedIndex;

    menu->qSubButtonPos[0].y = 0x6400;
    menu->qSubButtonPos[1].y = 0x8200;
    menu->messageState = 0;
    MainMenu_UpdateBgSpin(menu);
    menu->qBgScrollX = 0;
    menu->qBgScrollY += 0x100;
    MainMenu_UpdateChaoPosition(menu);
    MainMenu_UpdateChaoAccessory(menu);
    gBgScrollShadow[1][0] = (s16)((s32)menu->qBgScrollX >> 8);
    gBgScrollShadow[1][1] = (s16)((s32)menu->qBgScrollY >> 8);
    BgLayer_ComputeAffineReg((u16)((u16)menu->bgRotation >> 6), menu->bgScale, menu->bgScale, 0x40, 0x40, 0x48, 0x50, gBgAffineParams);
    MainMenu_DisplayChao(menu);

    vram = menu->sprStoryButtons[0].tiles;
    for (i = 0; i < 2; i++) {
        s = &menu->sprMpFirstOptions[i];
        s->tiles = vram;
        vram += 0x800;
        s->animId = kMainMenuMultiplayerFirstOptionAnims[i + (menu->language * 2)].animId;
        s->variant = kMainMenuMultiplayerFirstOptionAnims[i + (menu->language * 2)].variant;
        s->lastVariantId = -1;
        s->x = (s16)((s32)menu->qSubButtonPos[0].x >> 8);
        s->y = (s16)((s32)menu->qSubButtonPos[0].y >> 8);
        s->oamOrderBits = 0xC0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    for (i = 0; i < 2; i++) {
        s = &menu->sprMpSecondOptions[i];
        s->tiles = vram;
        vram += 0x800;
        s->animId = kMainMenuMultiplayerSecondOptionAnims[i + (menu->language * 2)].animId;
        s->variant = kMainMenuMultiplayerSecondOptionAnims[i + (menu->language * 2)].variant;
        s->lastVariantId = -1;
        s->x = (s16)((s32)menu->qSubButtonPos[1].x >> 8);
        s->y = (s16)((s32)menu->qSubButtonPos[1].y >> 8);
        s->oamOrderBits = 0xC0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    MainMenu_CreateChaoMessage(0U, &menu->messageState, vram, 0x64, 0x26);
    menu->chaoPose = 2;
    gRunningTask->entryFn = MainMenu_TaskSlideInSubmenuButtons;
}

void MainMenu_TaskBuildTimeAttackSubmenu(void)
{
    MainMenuScreen *menu = TASK_PAYLOAD(gRunningTask);
    s32 unusedValueA;
    s32 unusedValueB;
    SpriteInstance *s;
    SpriteInstance *unusedSprite;
    s16 unusedValue;
    u16 unusedWord;
    u32 langClass;
    u8 i = 0;
    u8 *vram = 0;
    u8 unusedByte;
    u8 unusedIndex;
    void *unusedPtrA;
    void *unusedPtrB;

    menu->qSubButtonPos[0].y = 0x6400;
    menu->qSubButtonPos[1].y = 0x8200;
    menu->messageState = 0;
    MainMenu_UpdateBgSpin(menu);
    menu->qBgScrollX = 0;
    menu->qBgScrollY = (s32)(menu->qBgScrollY + 0x100);
    MainMenu_UpdateChaoPosition(menu);
    MainMenu_UpdateChaoAccessory(menu);
    gBgScrollShadow[1][0] = (s16)((s32)menu->qBgScrollX >> 8);
    gBgScrollShadow[1][1] = (s16)((s32)menu->qBgScrollY >> 8);
    BgLayer_ComputeAffineReg((u16)((u16)menu->bgRotation >> 6), menu->bgScale, menu->bgScale, 0x40, 0x40, 0x48, 0x50, gBgAffineParams);
    MainMenu_DisplayChao(menu);
    vram = menu->sprStoryButtons[0].tiles;
    langClass = (menu->language == LANG_JA) ? 0 : 1;
    for (i = 0; i < 2; i++) {
        s = &menu->sprMpFirstOptions[i];
        s->tiles = vram;
        if (i == 0) {
            vram += 0x200;
        } else {
            vram += 0x200;
        }
        s->animId = kMainMenuTimeAttackFirstOptionAnims[i + (langClass * 2)].animId;
        s->variant = kMainMenuTimeAttackFirstOptionAnims[i + (langClass * 2)].variant;
        s->lastVariantId = -1;
        s->x = (s16)((s32)menu->qSubButtonPos[0].x >> 8);
        s->y = (s16)((s32)menu->qSubButtonPos[0].y >> 8);
        s->oamOrderBits = 0xC0;
        s->scriptPos = 0;
        s->qFrameTimer = (s16)0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = (u32)0;
        SpriteAnim_Step(s);
    }

    for (i = 0; i < 2; i++) {
        s = &menu->sprMpSecondOptions[i];
        s->tiles = vram;
        if (i == 0) {
            vram += 0x200;
        } else {
            vram += 0x200;
        }
        s->animId = kMainMenuTimeAttackSecondOptionAnims[i + (langClass * 2)].animId;
        s->variant = kMainMenuTimeAttackSecondOptionAnims[i + (langClass * 2)].variant;
        s->lastVariantId = -1;
        s->x = (s16)((s32)menu->qSubButtonPos[1].x >> 8);
        s->y = (s16)((s32)menu->qSubButtonPos[1].y >> 8);
        s->oamOrderBits = 0xC0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    MainMenu_CreateChaoMessage(1U, &menu->messageState, vram, 0x58U, 0x22);
    menu->chaoPose = 2;
    gRunningTask->entryFn = MainMenu_TaskSlideInSubmenuButtons;
}

void MainMenuChaoMessage_InitSprites(MainMenuChaoBubble *msg, u8 *vram)
{
    u8 messageKind;
    u8 unusedByte;
    s32 textIndex = 0;
    SpriteInstance *s = &msg->sprBubble;
    SpriteInstance *spr6C;
    s->tiles = vram;
    messageKind = msg->messageKind;
    if (msg->messageKind != 0) {
        if (messageKind == 1) {
            textIndex = 1;
        }
    }
    vram += kMainMenuChaoMessageSprites[textIndex].tileCount * TILE_SIZE_4BPP;
    s->animId = kMainMenuChaoMessageSprites[textIndex].animId;
    s->variant = kMainMenuChaoMessageSprites[textIndex].variant;
    s->lastVariantId = -1;
    s->x = (s16)((s32)msg->qBubbleX >> 8);
    s->y = (s16)((s32)msg->qBubbleY >> 8);
    s->oamOrderBits = 0x40;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0;
    SpriteAnim_Step(s);

    spr6C = &msg->sprMessageExtra;
    spr6C->tiles = vram;
    vram += (kMainMenuChaoMessageSprites[2].tileCount * TILE_SIZE_4BPP);
    spr6C->animId = kMainMenuChaoMessageSprites[2].animId;
    spr6C->variant = kMainMenuChaoMessageSprites[2].variant;
    spr6C->lastVariantId = -1;
    spr6C->x = (s16)((s32)msg->qIconX >> 8);
    spr6C->y = (s16)((s32)msg->qIconY >> 8);
    spr6C->oamOrderBits = 0;
    spr6C->scriptPos = 0;
    spr6C->qFrameTimer = 0;
    spr6C->playbackRate = 0x10;
    spr6C->paletteSlot = 0;
    spr6C->frameFlags = 0;
    SpriteAnim_Step(spr6C);

    {
        SpriteInstance *s = &msg->sprCaption;
        s->tiles = vram;
        if (msg->messageKind == 0) {
            s->animId = kMainMenuMultiplayerMessageAnims[msg->language].animId;
            s->variant = kMainMenuMultiplayerMessageAnims[msg->language].variant;
        } else if (msg->messageKind == 1) {
            s->animId = kMainMenuTimeAttackMessageAnims[msg->language].animId;
            s->variant = kMainMenuTimeAttackMessageAnims[msg->language].variant;
        }
        s->lastVariantId = -1;
        s->x = (s16)((s32)msg->qBubbleX >> 8);
        s->y = (s16)((s32)msg->qBubbleY >> 8);
        s->oamOrderBits = 0x40;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }
}

void MainMenuChaoMessage_Display(MainMenuChaoBubble *msg)
{
    SpriteInstance *s;
    s16 iconY;
    s32 unusedValue;
    s32 textIndex;
    u32 unusedWord;
    u8 messageKind;
    u8 iconMessageKind;
    u8 unusedByte;
    u8 corner;

    corner = 0;
    textIndex = 0;
    s = &msg->sprBubble;
    for (corner = 0; corner < 4; corner++) {
        messageKind = msg->messageKind;
        if (messageKind == 0) {
            textIndex = 0;
        } else if (messageKind == 1) {
            textIndex = 1;
        }
        s->animId = kMainMenuChaoMessageSprites[textIndex].animId;
        s->variant = kMainMenuChaoMessageSprites[textIndex].variant;
        s->lastVariantId = -1;
        s->x = (s16)((s32)msg->qBubbleX >> 8);
        s->y = (s16)((s32)msg->qBubbleY >> 8);
        if (corner == 0) {
            s->frameFlags &= 0xFFFFFBFF;
            s->frameFlags &= 0xFFFFF7FF;
        } else if (corner == 1) {
            s->frameFlags |= 0x400;
            s->frameFlags &= 0xFFFFF7FF;
        } else if (corner == 2) {
            s->frameFlags &= 0xFFFFFBFF;
            s->frameFlags |= 0x800;
        } else if (corner == 3) {
            s->frameFlags |= 0x400;
            s->frameFlags |= 0x800;
        }
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }

    s = &msg->sprMessageExtra;
    iconMessageKind = msg->messageKind;
    if (iconMessageKind == 0) {
        s->x = ((s32)msg->qBubbleX >> 8) - 0x41;
        iconY = ((s32)msg->qBubbleY >> 8) + 0xC;
        s->y = iconY;
    } else if (iconMessageKind == 1) {
        s->x = ((s32)msg->qBubbleX >> 8) - 0x2D;
        iconY = ((s32)msg->qBubbleY >> 8) + 8;
        s->y = iconY;
    }
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
    s = &msg->sprCaption;
    if (msg->messageKind == 0) {
        if (*msg->modeFlagPtr == 0) {
            s->animId = kMainMenuMultiplayerMessageAnims[msg->language].animId;
            s->variant = kMainMenuMultiplayerMessageAnims[msg->language].variant;
        } else {
            s->animId = kMainMenuMultiplayerMessageAltAnims[msg->language].animId;
            s->variant = kMainMenuMultiplayerMessageAltAnims[msg->language].variant;
        }
    } else if (msg->messageKind == 1) {
        if (*msg->modeFlagPtr == 0) {
            s->animId = kMainMenuTimeAttackMessageAnims[msg->language].animId;
            s->variant = kMainMenuTimeAttackMessageAnims[msg->language].variant;
        } else {
            s->animId = kMainMenuTimeAttackMessageAltAnims[msg->language].animId;
            s->variant = kMainMenuTimeAttackMessageAltAnims[msg->language].variant;
        }
    }
    s->lastVariantId = -1;
    s->x = (s16)((s32)msg->qBubbleX >> 8);
    s->y = (s16)((s32)msg->qBubbleY >> 8);
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

u8 MainMenu_SlideButtonsIn(MainMenuScreen *menu)
{
    s32 *posPtrs[4];
    u8 i;
    u8 result;

    result = 0;
    posPtrs[0] = &menu->qButtonPos[0].x;
    posPtrs[1] = &menu->qButtonPos[1].x;
    posPtrs[2] = &menu->qButtonPos[2].x;
    posPtrs[3] = &menu->qButtonPos[3].x;
    for (i = 0; i < 4; i++) {
        if (*posPtrs[i] <= 0xAA00) {
            *posPtrs[i] = 0xAA00;
            result += 1;
        } else {
            *posPtrs[i] -= (menu->slideSpeeds[i] << 8);
        }
    }

    return result;
}

u8 MainMenu_SlideButtonsOut(MainMenuScreen *menu)
{
    s32 *posPtrs[4];
    u8 i;
    u8 result;

    result = 0;
    posPtrs[0] = &menu->qButtonPos[0].x;
    posPtrs[1] = &menu->qButtonPos[1].x;
    posPtrs[2] = &menu->qButtonPos[2].x;
    posPtrs[3] = &menu->qButtonPos[3].x;
    for (i = 0; i < 4; i++) {
        if (*posPtrs[i] >= 0x12C00) {
            *posPtrs[i] = 0x12C00;
            result += 1;
        } else {
            *posPtrs[i] += (menu->slideSpeeds[i] << 9);
        }
    }

    return result;
}

u8 MainMenu_SlideSubButtonsIn(MainMenuScreen *menu)
{
    s32 *posPtrs[2];
    u8 i;
    u8 result;

    result = 0;
    posPtrs[0] = &menu->qSubButtonPos[0].x;
    posPtrs[1] = &menu->qSubButtonPos[1].x;
    for (i = 0; i < 2; i++) {
        if (*posPtrs[i] <= 0xAA00) {
            *posPtrs[i] = 0xAA00;
            result += 1;
        } else {
            *posPtrs[i] -= (menu->slideSpeeds[i] << 8);
        }
    }

    return result;
}

u8 MainMenu_SlideSubButtonsOut(MainMenuScreen *menu)
{
    s32 *posPtrs[2];
    u8 i;
    u8 result;

    result = 0;
    posPtrs[0] = &menu->qSubButtonPos[0].x;
    posPtrs[1] = &menu->qSubButtonPos[1].x;
    for (i = 0; i < 2; i++) {
        if (*posPtrs[i] >= 0x12C00) {
            *posPtrs[i] = 0x12C00;
            result += 1;
        } else {
            *posPtrs[i] += (menu->slideSpeeds[i] << 9);
        }
    }

    return result;
}

void MainMenu_ScrollBackground(MainMenuScreen *menu)
{
    menu->qBgScrollX = 0;
    menu->qBgScrollY = (s32)(menu->qBgScrollY + 0x100);
}

void MainMenu_UpdateBgAffine(MainMenuScreen *menu)
{
    BgLayer_ComputeAffineReg((u16)((u16)menu->bgRotation >> 6), menu->bgScale, menu->bgScale, 0x40, 0x40, 0x48, 0x50, gBgAffineParams);
}

void MainMenu_ApplyBgScroll(MainMenuScreen *menu)
{
    gBgScrollShadow[1][0] = (s16)((s32)menu->qBgScrollX >> 8);
    gBgScrollShadow[1][1] = (s16)((s32)menu->qBgScrollY >> 8);
}

void MainMenu_TaskInit(void)
{
    MainMenuScreen *menu = TASK_PAYLOAD(gRunningTask);
    MainMenu_InitBackgrounds(menu);
    if ((u32)(u8)(menu->entryMode - 2) <= 1U) {
        MainMenu_InitResultsButtonSprites(menu);
    } else {
        MainMenu_InitButtonSprites(menu);
    }
    MainMenu_InitChaoSprites(menu);
    if ((u32)(u8)(menu->entryMode - 2) <= 1U) {
        m4aMPlayAllStop();
        m4aSongNumStart(BGM_TIME_ATTACK_2);
    } else {
        m4aMPlayAllStop();
        m4aSongNumStart(BGM_MAIN_MENU);
    }
    gRunningTask->entryFn = kMainMenuEntryTasks[menu->entryMode];
}

void MainMenu_TaskSlideInButtons(void)
{
    MainMenuScreen *menu = TASK_PAYLOAD(gRunningTask);
    MainMenu_UpdateScanlineWipe(menu);
    MainMenu_UpdateButtonPulse(menu);
    MainMenu_UpdateBgSpin(menu);
    MainMenu_ScrollBackground(menu);
    MainMenu_UpdateChaoPosition(menu);
    MainMenu_UpdateChaoAccessory(menu);
    MainMenu_DisplayMultiplayerButton(menu);
    MainMenu_DisplayOptionsButton(menu);
    MainMenu_DisplayStoryButton(menu);
    MainMenu_DisplayTimeAttackButton(menu);
    MainMenu_ApplyBgScroll(menu);
    MainMenu_UpdateBgAffine(menu);
    MainMenu_DisplayChao(menu);
    MainMenu_UpdateSecretCode(menu);
    if ((MainMenu_SlideButtonsIn(menu) == 4) && (MainMenu_UpdateScanlineWipe(menu) != 0)) {
        menu->buttonsSettled = 1;
        gRunningTask->entryFn = MainMenu_TaskMainSelect;
    }
}

void MainMenu_TaskSlideInButtonsReturn(void)
{
    MainMenuScreen *menu = TASK_PAYLOAD(gRunningTask);
    MainMenu_UpdateButtonPulse(menu);
    MainMenu_UpdateBgSpin(menu);
    MainMenu_ScrollBackground(menu);
    MainMenu_DisplayMultiplayerButton(menu);
    MainMenu_DisplayOptionsButton(menu);
    MainMenu_DisplayStoryButton(menu);
    MainMenu_DisplayTimeAttackButton(menu);
    MainMenu_ApplyBgScroll(menu);
    MainMenu_UpdateBgAffine(menu);
    MainMenu_DisplayChao(menu);
    MainMenu_UpdateSecretCode(menu);
    if (MainMenu_SlideButtonsIn(menu) == 4) {
        menu->buttonsSettled = 1;
        gRunningTask->entryFn = MainMenu_TaskMainSelect;
    }
}

void MainMenu_TaskSlideInSubmenuButtons(void)
{
    MainMenuScreen *menu = TASK_PAYLOAD(gRunningTask);
    MainMenu_UpdateButtonPulse(menu);
    MainMenu_UpdateBgSpin(menu);
    MainMenu_ScrollBackground(menu);
    MainMenu_UpdateChaoPosition(menu);
    MainMenu_UpdateChaoAccessory(menu);
    MainMenu_DisplaySubButtonSecond(menu);
    MainMenu_DisplaySubButtonFirst(menu);
    MainMenu_ApplyBgScroll(menu);
    MainMenu_UpdateBgAffine(menu);
    MainMenu_DisplayChao(menu);

    if (MainMenu_SlideSubButtonsIn(menu) == 2) {
        gRunningTask->entryFn = MainMenu_TaskSubmenuSelect;
    }
}

void MainMenu_TaskSlideOutSubmenuButtons(void)
{
    MainMenuScreen *menu = TASK_PAYLOAD(gRunningTask);
    MainMenu_UpdateBgSpin(menu);
    MainMenu_ScrollBackground(menu);
    MainMenu_UpdateChaoPosition(menu);
    MainMenu_UpdateChaoAccessory(menu);
    MainMenu_DisplaySubButtonSecond(menu);
    MainMenu_DisplaySubButtonFirst(menu);
    MainMenu_ApplyBgScroll(menu);
    MainMenu_UpdateBgAffine(menu);
    MainMenu_DisplayChao(menu);

    if (MainMenu_SlideSubButtonsOut(menu) == 2) {
        gRunningTask->entryFn = MainMenu_TaskFadeOutToMode;
    }
}

void MainMenu_OnDestroy(TaskNode *task) { }

void MainMenu_CreateChaoMessage(u8 messageKind, void *stateFlag, u8 *vram, s16 posX, s16 posY)
{
    MainMenuChaoBubble *msg = TASK_PAYLOAD(Tasks_Spawn(MainMenuChaoMessage_TaskUpdate, sizeof(MainMenuChaoBubble), 0x100U, 0U, MainMenu_OnDestroy));
    msg->language = ACTIVE_SAVE_PTR->language;
    msg->modeFlagPtr = stateFlag;
    msg->messageKind = messageKind;
    msg->qBubbleX = Q(posX & 0xFFFF);
    msg->qBubbleY = Q(posY & 0xFFFF);
    msg->qIconX = 0;
    msg->qIconY = 0;
    MainMenuChaoMessage_InitSprites(msg, vram);
}

void MainMenuChaoMessage_TaskUpdate(void)
{
    MainMenuChaoBubble *msg = TASK_PAYLOAD(gRunningTask);
    MainMenuChaoMessage_Display(msg);
    if (*msg->modeFlagPtr == 0xB) {
        Tasks_Kill(gRunningTask);
    }
}

void MainMenu_DoNothing(void) { }
#endif
