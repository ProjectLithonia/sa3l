#include "global.h"
#include "core.h"
#include "flags.h"
#include "palette_filter.h" // PaletteFilter_UploadObjThroughMap
#include "lib/m4a/m4a.h"
#include "mp_link_sync.h" // gMpLinkSyncSession
#include "game/sa3/character_select.h"
#include "game/save.h" // ACTIVE_SAVE_PTR
#include "game/sa3/stage/stage.h"
#include "constants/songs.h"

void CharSelectMp_InitBackgrounds(CharSelectLinkMenu *cs);
static void CharSelectMp_InitSprites(CharSelectLinkMenu *cs);

void CharSelectMp_TaskInit(void);
void CharSelectMp_TaskChoosePlayer(void);
void CharSelectMp_TaskSlideInFromLeft(void);
void CharSelectMp_TaskSlideInFromRight(void);
void CharSelectMp_TaskWaitPeerChoice(void);
void CharSelectMp_TaskSlideToPartnerPick(void);
void CharSelectMp_TaskSettlePartnerPick(void);
void CharSelectMp_TaskChoosePartner(void);
void CharSelectMp_TaskSlidePartnerIn(void);
void CharSelectMp_TaskConfirmPartner(void);
void CharSelectMp_TaskSlideToTeam(void);
void CharSelectMp_TaskFadeToTeam(void);
void CharSelectMp_TaskShowTeam(void);
void CharSelectMp_ShowTeamDescription(CharSelectLinkMenu *cs);
void CharSelectMp_TaskFadeInTeam(void);
void CharSelectMp_TaskAnnounceTeam(void);
void CharSelectMp_TaskFadeOutTeam(void);
void CharSelectMp_TaskFinish(void);
void CharSelectMp_RebuildNameBackgrounds(CharSelectLinkMenu *cs);

void CharSelectMp_ShowCursorName(CharSelectLinkMenu *cs);
void CharSelectMp_DrawArrows(CharSelectLinkMenu *cs);
void CharSelectMp_DrawHeader(CharSelectLinkMenu *cs);
void CharSelectMp_DrawPlayerNameTag(CharSelectLinkMenu *cs);
void CharSelectMp_DrawPartnerNameTag(CharSelectLinkMenu *cs);
void CharSelectMp_OnDestroy(TaskNode *t);
void CharSelectMp_TaskWaitLinkDoneDestroy(void);
void CharSelectMp_TaskRestartPick(void);
s32 CharSelectMp_SlideOutRight(CharSelectLinkMenu *cs);
void CharSelectMp_TaskWaitLinkDone(void);
void CharSelectMp_TaskWaitLinkDoneDestroy(void);
void CharSelectMp_TaskRestartPick(void);
void CharSelectMp_TaskAbort(void);
s32 CharSelectMp_SlideOutLeft(CharSelectLinkMenu *cs);
s32 CharSelectMp_SlideInFromRight(CharSelectLinkMenu *cs);
s32 CharSelectMp_SlideInFromLeft(CharSelectLinkMenu *cs);
s32 CharSelectMp_SlideActiveToTeam(CharSelectLinkMenu *cs);
s32 CharSelectMp_SlideChosenToTeam(CharSelectLinkMenu *cs);
s32 CharSelectMp_SlideBothOffRight(CharSelectLinkMenu *cs);
s32 CharSelectMp_SlideBothToTeamX(CharSelectLinkMenu *cs);
s32 CharSelectMp_SlideChosenTo(CharSelectLinkMenu *cs, u8 targetX);
s32 CharSelectMp_SlideActiveToPair(CharSelectLinkMenu *cs);
s32 CharSelectMp_SlideTextBgsIn(CharSelectLinkMenu *cs);
s32 CharSelectMp_SlideNameBgToTeam(CharSelectLinkMenu *cs);
s32 CharSelectMp_RaisePartnerNameTag(CharSelectLinkMenu *cs);
s32 CharSelectMp_SlideNameBgRight(CharSelectLinkMenu *cs);
s32 CharSelectMp_SlideTextBgLeft(CharSelectLinkMenu *cs);
s32 CharSelectMp_RaisePlayerNameTag(CharSelectLinkMenu *cs);
s32 CharSelectMp_LowerPlayerNameTag(CharSelectLinkMenu *cs);
s32 CharSelectMp_StepArrowPulse(CharSelectLinkMenu *cs);
s32 CharSelectMp_LowerPartnerNameTag(CharSelectLinkMenu *cs);
s32 CharSelectMp_SwapNameTagsX(CharSelectLinkMenu *cs);
void CharSelectMp_UpdateNameAffine(CharSelectLinkMenu *cs);
void CharSelectMp_ApplyScrollTwoBgs(CharSelectLinkMenu *cs);
void CharSelectMp_DrawTakenMarker(CharSelectLinkMenu *cs);
void CharSelectMp_ApplyScrollThreeBgs(CharSelectLinkMenu *cs);
void CharSelectMp_DrawHeader(CharSelectLinkMenu *cs);
void CharSelectMp_DrawPlayerNameTag(CharSelectLinkMenu *cs);
void CharSelectMp_DrawPartnerNameTag(CharSelectLinkMenu *cs);
void CharSelectMp_DrawTeamNameTags(CharSelectLinkMenu *cs);

extern void VsMatchup_Create(u8 isPostMatch);

extern void *CharPortrait_Create(void *charListIndexPtr, void *selectStatePtr, void *qPosXPtr, void *qPosYPtr, void *vramStart);
extern void LinkError_Show(void);

extern u8 gLinkLobbyPeerCharacters[4];
extern const u8 kCharSelectPairNameXLatin[PLAYABLE_COUNT * 8][3];
extern const u8 kCharSelectPairNameXJp[PLAYABLE_COUNT * 8][3];
extern const u16 kCharSelectAnnounceFirst[PLAYABLE_COUNT];
extern const u16 kCharSelectAnnounceSecond[PLAYABLE_COUNT];
extern const u16 kCharSelectConfirmVoices[PLAYABLE_COUNT];
extern const u8 kCreditsCharacterSlotOrder[PLAYABLE_COUNT];
extern const ColorBits kCharSelectCharacterPalettes[10][16];
extern const ColorBits kCharSelectLockedPalette[16];

// TODO: Fake-match!
void CharSelectMp_Create(CharSelectLinkData *linkData)
{
    CharSelectLinkMenu *cs;
    u8 i;

    gDisplayControl = DISPCNT_BG0_ON | DISPCNT_BG2_ON | DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP | DISPCNT_MODE_1;
    cs = TASK_PAYLOAD(Tasks_Spawn(CharSelectMp_TaskInit, sizeof(CharSelectLinkMenu), 0x100U, 0U, CharSelectMp_OnDestroy));
    cs->language = ACTIVE_SAVE_PTR->language;

    for (i = 0; i < 4; i++) {
        cs->reserved1C[i] = &linkData->peerCharacters[i];
    }

    cs->linkCursorPtr = (s8 *)&linkData->displayIndex;
    cs->reserved2C = &linkData->peerStatus;
    cs->linkPhasePtr = &linkData->linkPhase;
    cs->charAnimState = linkData->linkPhase;
    cs->readyFlagPtr = &linkData->readyFlag;
    linkData->readyFlag = 1;
    cs->menuSlot[CHARSEL_SLOT_LEAD] = linkData->displayIndex;
    {
#ifndef NON_MATCHING
        register s32 initFlag asm("r0");
        asm("mov %0, #1" : "=r"(initFlag));
#else
        s32 initFlag = 1;
#endif
        cs->fadeSetupPending = initFlag;
    }
    cs->qFadeBrightness = 0;
    cs->announceTimer = 0;
    cs->nameAngle = 0;
    cs->qNameSpinScale = Q(16);
    cs->qActiveCharX = Q(DISPLAY_CENTER_X);
    cs->qActiveCharY = Q(DISPLAY_CENTER_Y);
    cs->qChosenCharX = Q(DISPLAY_CENTER_X);
    cs->qChosenCharY = Q(DISPLAY_CENTER_Y);
    cs->qDescriptionX = Q(DISPLAY_CENTER_X);
    cs->qDescriptionY = Q(17);
    cs->qHeaderX = Q(DISPLAY_CENTER_X);
    cs->qHeaderY = Q(17);
    cs->qArrowSpread = Q(0);
    cs->qArrowY = Q(0);
    cs->qBackdropScrollX = Q(0);
    cs->qBackdropScrollY = Q(0);
    cs->qNameBgX = Q(DISPLAY_CENTER_X);
    cs->qNameBgY = Q(DISPLAY_CENTER_Y + 5);
    cs->qNameTextBgX = Q(201);
    cs->qNameTextBgY = Q(22);
    cs->qTagPos[CHARSEL_SLOT_LEAD].x = Q(DISPLAY_CENTER_X);
    cs->qTagPos[CHARSEL_SLOT_LEAD].y = Q(DISPLAY_HEIGHT - 15);
    cs->qTagPos[CHARSEL_SLOT_PARTNER].x = Q(DISPLAY_WIDTH + 60);
    cs->qTagPos[CHARSEL_SLOT_PARTNER].y = Q(DISPLAY_HEIGHT - 15);
    cs->portraitTiles[CHARSEL_SLOT_ACTIVE] = OBJ_VRAM0;
    CharSelectMp_InitSprites(cs);
    CharSelectMp_InitBackgrounds(cs);
    m4aMPlayAllStop();
    m4aSongNumStart(BGM_CHARACTER_SELECT);
}

static void CharSelectMp_InitSprites(CharSelectLinkMenu *cs)
{
    u8 *vram = OBJ_VRAM0;
    u16 language;
    s32 index2;

    {
        SpriteInstance *s = &cs->sprHeaderBackdrop;
        s->tiles = vram;
        vram += (45 * TILE_SIZE_4BPP);
        s->animId = kCharSelectHeaderTiles->animId;
        s->variant = kCharSelectHeaderTiles->variant;
        s->lastVariantId = 0xFF;
        s->x = I(cs->qHeaderX);
        s->y = I(cs->qHeaderY);
        s->oamOrderBits = 0x40;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }
    {
        SpriteInstance *s = &cs->sprDescription;
        s->tiles = vram;
        vram += 0x640;
        s->animId = kCharSelectBlurbTiles[cs->language * 8].animId;
        s->variant = kCharSelectBlurbTiles[cs->language * 8].variant;
        s->lastVariantId = -1;
        s->x = I(cs->qDescriptionX);
        s->y = I(cs->qDescriptionY);
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }
    {
        SpriteInstance *s = &cs->sprNameJoiner;
        s->tiles = vram;
        vram += 0x80;
        s->animId = 0x574;
        s->variant = 5;
        s->lastVariantId = -1;
        s->x = DISPLAY_CENTER_X;
        s->y = I(cs->qTagPos[CHARSEL_SLOT_LEAD].y);
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }
    {
        SpriteInstance *s = &cs->sprArrow;
        s->tiles = vram;
        vram += 0x200;
        s->animId = kCharSelectArrowTileInfo[0].animId;
        s->variant = kCharSelectArrowTileInfo[0].variant;
        s->lastVariantId = -1;
        s->x = (s16)((s32)cs->qArrowSpread >> 8);
        s->y = (s16)((s32)cs->qArrowY >> 8);
        s->oamOrderBits = -0x40;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }
    {
        SpriteInstance *s = &cs->sprPlayerName;
        language = (cs->language == 0) ? 0 : 1;
        index2 = (kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_LEAD]]);
        s->tiles = vram;
        vram += 14 * TILE_SIZE_4BPP;
        s->animId = kCharSelectNameLabelTiles[index2 += language * sizeof(TileLoadEntryAnimFirst)].animId;
        s->variant = kCharSelectNameLabelTiles[index2].variant;
        s->lastVariantId = -1;
        s->x = I(cs->qTagPos[CHARSEL_SLOT_LEAD].x);
        s->y = I(cs->qTagPos[CHARSEL_SLOT_LEAD].y);
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }
    {
        SpriteInstance *s = &cs->sprPartnerName;
        language = (cs->language == 0) ? 0 : 1;
        index2 = (kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_LEAD]]);
        s->tiles = vram;
        vram += 0x1C0;
        s->animId = kCharSelectNameLabelTiles[index2 += language * sizeof(TileLoadEntryAnimFirst)].animId;
        s->variant = kCharSelectNameLabelTiles[index2].variant;
        s->lastVariantId = -1;
        s->x = I(cs->qTagPos[CHARSEL_SLOT_PARTNER].x);
        s->y = I(cs->qTagPos[CHARSEL_SLOT_PARTNER].y);
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }
    {
        SpriteInstance *s = &cs->sprNameTagBack;
        s->tiles = vram;
        vram += 0x300;
        s->animId = kCharSelectNameTagBackdropTileInfo[0].animId;
        s->variant = kCharSelectNameTagBackdropTileInfo[0].variant;
        s->lastVariantId = -1;
        s->x = I(cs->qTagPos[CHARSEL_SLOT_LEAD].x);
        s->y = I(cs->qTagPos[CHARSEL_SLOT_LEAD].y);
        s->oamOrderBits = 0x40;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }
    {
        SpriteInstance *s = &cs->sprTakenMarker;
        s->tiles = vram;
        vram += 0x200;
        s->animId = kCharSelectCrossTileInfo[0].animId;
        s->variant = kCharSelectCrossTileInfo[0].variant;
        s->lastVariantId = -1;
        s->x = (s16)((s32)cs->qActiveCharX >> 8);
        s->y = (s16)((s32)cs->qActiveCharY >> 8);
        s->oamOrderBits = 0;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    }

    cs->portraitTiles[0] = vram;
}

void CharSelectMp_InitBackgrounds(CharSelectLinkMenu *cs)
{
    gBgControlRegs[0] = BGCNT_CHARBASE(1) | BGCNT_SCREENBASE(14) | BGCNT_TXT512x256 | BGCNT_16COLOR | BGCNT_PRIORITY(3);
    gBgScrollShadow[0][0] = 0;
    gBgScrollShadow[0][1] = 0;
    {
        BgLayerState *bg = &cs->bgBackdrop;
        bg->tileGfx.dstAddr = BG_CHAR_ADDR(1);
        bg->tileGfx.animId = 0;
        bg->vramMap = BG_SCREEN_ADDR(14);
        bg->reserved18 = 0;
        bg->reserved1A = 0;
        bg->mapAssetId = kCharSelectTilemapIds[CHARSEL_TILEMAP_BACKDROP];
        bg->srcTileX = 0;
        bg->srcTileY = 0;
        bg->destTileX = 0;
        bg->destTileY = 0;
        bg->viewTilesX = 360 / TILE_WIDTH;
        bg->viewTilesY = 160 / TILE_WIDTH;
        bg->paletteOffset = 0;
        bg->flags = BGLAYER_FLAGS_SLOT(0);
        BgLayer_RenderTilemap(bg);
    }

    gBgControlRegs[1] = BGCNT_CHARBASE(3) | BGCNT_SCREENBASE(3) | BGCNT_TXT256x256 | BGCNT_16COLOR | BGCNT_PRIORITY(2);
    gBgScrollShadow[1][0] = 0;
    gBgScrollShadow[1][1] = 0;
    {
        BgLayerState *bg = &cs->bgNameText;
        bg->tileGfx.dstAddr = BG_CHAR_ADDR(3);
        bg->tileGfx.animId = 0;
        bg->vramMap = BG_SCREEN_ADDR(3);
        bg->reserved18 = 0;
        bg->reserved1A = 0;
        bg->mapAssetId = kCharSelectTilemapIds[CHARSEL_TILEMAP_STATIC_NAMES + CHARSEL_ORDER_TAILS];
        bg->srcTileX = 0;
        bg->srcTileY = 0;
        bg->destTileX = 0;
        bg->destTileY = 0;
        bg->viewTilesX = 128 / TILE_WIDTH;
        bg->viewTilesY = 128 / TILE_WIDTH;
        bg->paletteOffset = 0;
        bg->flags = BGLAYER_FLAGS_SLOT(1);
        BgLayer_RenderTilemap(bg);
    }

    gBgControlRegs[2] = BGCNT_CHARBASE(2) | BGCNT_SCREENBASE(27) | BGCNT_AFF128x128 | BGCNT_256COLOR | BGCNT_PRIORITY(1);
    gBgScrollShadow[2][0] = 0;
    gBgScrollShadow[2][1] = 0;
    {
        BgLayerState *bg = &cs->bgNameAffine;
        bg->tileGfx.dstAddr = BG_CHAR_ADDR(2);
        bg->tileGfx.animId = 0;
        bg->vramMap = BG_SCREEN_ADDR(27);
        bg->reserved18 = 0;
        bg->reserved1A = 0;
        bg->mapAssetId = kCharSelectTilemapIds[CHARSEL_TILEMAP_SPIN_NAMES + cs->menuSlot[CHARSEL_SLOT_LEAD]];
        bg->srcTileX = 0;
        bg->srcTileY = 0;
        bg->destTileX = 0;
        bg->destTileY = 0;
        bg->viewTilesX = 128 / TILE_WIDTH;
        bg->viewTilesY = 128 / TILE_WIDTH;
        bg->paletteOffset = 0;
        bg->flags = BGLAYER_FLAG_AFFINE_HINT | BGLAYER_FLAGS_SLOT(2);
        BgLayer_RenderTilemap(bg);
    }
}

void CharSelectMp_TaskInit(void)
{
    struct TaskNode *t;
    u8 pid;
    u8 playerIndex;

    CharSelectLinkMenu *cs = TASK_PAYLOAD(gRunningTask);

    CharSelectMp_UpdateNameAffine(cs);
    CharSelectMp_DrawArrows(cs);
    CharSelectMp_DrawHeader(cs);
    CharSelectMp_DrawPlayerNameTag(cs);
    CharSelectMp_DrawPartnerNameTag(cs);

    cs->portraitTiles[CHARSEL_SLOT_PARTNER] = CharPortrait_Create(&cs->menuSlot[CHARSEL_SLOT_LEAD], &cs->charAnimState, &cs->qActiveCharX, &cs->qActiveCharY,
                                                                    cs->portraitTiles[CHARSEL_SLOT_LEAD]);

    {
        gPlayers[PLAYER_SLOT_A].identityBits.character = CHARACTER_SONIC;
        gPlayers[PLAYER_SLOT_A].identityBits.partnerIndex = PLAYER_SLOT_C;
        gPlayers[PLAYER_SLOT_B].identityBits.character = CHARACTER_SONIC;
        gPlayers[PLAYER_SLOT_B].identityBits.partnerIndex = PLAYER_SLOT_D;
        gPlayers[PLAYER_SLOT_C].identityBits.character = CHARACTER_TAILS;
        gPlayers[PLAYER_SLOT_C].identityBits.partnerIndex = PLAYER_SLOT_A;
        gPlayers[PLAYER_SLOT_D].identityBits.character = CHARACTER_TAILS;
        gPlayers[PLAYER_SLOT_D].identityBits.partnerIndex = PLAYER_SLOT_B;

        for (pid = 0; pid < MULTI_ROSTER_SIZE; pid++) {
            if (gStageData.playerIndex == pid) {
                gPlayers[pid].identityBits.inputSource = 1;
            } else {
                gPlayers[pid].identityBits.inputSource = 3;
                gPlayers[pid].identityBits.playerIndex = pid;
            }
        }
    }

    if (*cs->linkPhasePtr == 0x23) {
        *cs->linkPhasePtr = 29;
        cs->charAnimState = *cs->linkPhasePtr;
        cs->qChosenCharX = cs->qActiveCharX = Q(310);
        gRunningTask->entryFn = CharSelectMp_TaskWaitLinkDoneDestroy;
    } else if (*cs->linkPhasePtr == 0x22) {
        gRunningTask->entryFn = CharSelectMp_TaskAbort;
    } else {
        gRunningTask->entryFn = CharSelectMp_TaskChoosePlayer;
    }
}

void CharSelectMp_TaskChoosePlayer(void)
{
    CharSelectLinkMenu *cs = TASK_PAYLOAD(gRunningTask);
    s32 slideDir;
    s8 unusedS8;
    u8 *phasePtr;
    u8 phase;
    u8 unusedByte;
    u8 peerIndex;
    void (*unusedCallback)(CharSelectLinkMenu *);
    void *unusedPtr;
    s16 localSlot = gStageData.playerIndex;

    slideDir = 0;
    phasePtr = cs->linkPhasePtr;
    phase = *phasePtr;
    if (phase == 0x22) {
        gRunningTask->entryFn = CharSelectMp_TaskAbort;
        return;
    }
    if (phase == 0x23) {
        *phasePtr = 0x1D;
        cs->charAnimState = *cs->linkPhasePtr;
        cs->menuSlot[CHARSEL_SLOT_PARTNER] = cs->menuSlot[CHARSEL_SLOT_LEAD];
        cs->qActiveCharX = 0x13600;
        cs->qChosenCharX = 0x13600;
        CharSelectMp_UpdateNameAffine(cs);
        CharSelectMp_DrawHeader(cs);
        CharSelectMp_DrawPlayerNameTag(cs);
        gRunningTask->entryFn = CharSelectMp_TaskWaitLinkDoneDestroy;
        return;
    }
    CharSelectMp_UpdateNameAffine(cs);
    CharSelectMp_DrawHeader(cs);
    CharSelectMp_DrawPlayerNameTag(cs);
    if ((localSlot <= 1U) && (cs->menuSlot[CHARSEL_SLOT_LEAD] == (s8)*cs->linkCursorPtr)) {
        for (peerIndex = 0; peerIndex < 4; peerIndex++) {
            u8 *ptr = gLinkLobbyPeerCharacters;
            const PlayableId *order = kCharSelectSlotCharacters;
            if (localSlot != peerIndex) {
                if (ptr[peerIndex] == order[*cs->linkCursorPtr]) {
                    CharSelectMp_DrawTakenMarker(cs);
                }
            }
        }
    }
    if ((u32)*cs->linkPhasePtr > 0xBU) {
        *cs->readyFlagPtr = 0;
        cs->charAnimState = *cs->linkPhasePtr;
        gRunningTask->entryFn = CharSelectMp_TaskWaitPeerChoice;
        return;
    }
    if (cs->menuSlot[CHARSEL_SLOT_LEAD] != (s8)*cs->linkCursorPtr) {
        *cs->readyFlagPtr = 0;
        if ((cs->menuSlot[CHARSEL_SLOT_LEAD] == 0) && ((s8)*cs->linkCursorPtr == 4)) {
            slideDir = 1;
        } else {
            if ((cs->menuSlot[CHARSEL_SLOT_LEAD] == 4) && ((s8)*cs->linkCursorPtr == 0)) {
                slideDir = 2;
            } else if (cs->menuSlot[CHARSEL_SLOT_LEAD] > *cs->linkCursorPtr) {
                slideDir = 1;
            } else if (cs->menuSlot[CHARSEL_SLOT_LEAD] < *cs->linkCursorPtr) {
                slideDir = 2;
            }
        }
    }

    if (slideDir != 0) {
        CharSelectMp_LowerPlayerNameTag(cs);
    } else {
        CharSelectMp_StepArrowPulse(cs);
        CharSelectMp_DrawArrows(cs);
    }
    switch (slideDir) { /* irregular */
        case 1:
            if (CharSelectMp_SlideOutRight(cs) == 1) {
                cs->qActiveCharX = -0x3C00;
                cs->menuSlot[CHARSEL_SLOT_LEAD] = *cs->linkCursorPtr;
                CharSelectMp_ShowCursorName(cs);
                gRunningTask->entryFn = CharSelectMp_TaskSlideInFromLeft;
                return;
            }
            break;
        case 2:
            if (CharSelectMp_SlideOutLeft(cs) == 1) {
                cs->qActiveCharX = 0x12C00;
                cs->menuSlot[CHARSEL_SLOT_LEAD] = *cs->linkCursorPtr;
                CharSelectMp_ShowCursorName(cs);
                gRunningTask->entryFn = CharSelectMp_TaskSlideInFromRight;
                return;
            }
            break;
    }
}

void CharSelectMp_TaskSlideInFromLeft(void)
{
    CharSelectLinkMenu *cs = TASK_PAYLOAD(gRunningTask);

    if (*cs->linkPhasePtr == 0x22) {
        gRunningTask->entryFn = CharSelectMp_TaskAbort;
        return;
    }

    CharSelectMp_UpdateNameAffine(cs);
    CharSelectMp_DrawHeader(cs);
    CharSelectMp_DrawPlayerNameTag(cs);

    if ((CharSelectMp_SlideInFromLeft(cs) == 1) && (CharSelectMp_RaisePlayerNameTag(cs) == 1)) {
        *cs->readyFlagPtr = 1;
        gRunningTask->entryFn = CharSelectMp_TaskChoosePlayer;
    } else {
        if (*cs->linkPhasePtr == 0x23) {
            *cs->linkPhasePtr = 0x1D;
            cs->charAnimState = *cs->linkPhasePtr;
            cs->qChosenCharX = cs->qActiveCharX = Q(0x136);
            gRunningTask->entryFn = CharSelectMp_TaskWaitLinkDoneDestroy;
        }
    }
}

void CharSelectMp_TaskSlideInFromRight(void)
{
    CharSelectLinkMenu *cs = TASK_PAYLOAD(gRunningTask);

    if (*cs->linkPhasePtr == 0x22) {
        gRunningTask->entryFn = CharSelectMp_TaskAbort;
        return;
    }

    CharSelectMp_UpdateNameAffine(cs);
    CharSelectMp_DrawHeader(cs);
    CharSelectMp_DrawPlayerNameTag(cs);

    if ((CharSelectMp_SlideInFromRight(cs) == 1) && (CharSelectMp_RaisePlayerNameTag(cs) == 1)) {
        *cs->readyFlagPtr = 1;
        gRunningTask->entryFn = CharSelectMp_TaskChoosePlayer;
    } else if (*cs->linkPhasePtr == 0x23) {
        *cs->linkPhasePtr = 0x1D;
        cs->charAnimState = *cs->linkPhasePtr;
        cs->qActiveCharX = Q(0x136);
        cs->qChosenCharX = Q(0x136);
        gRunningTask->entryFn = CharSelectMp_TaskWaitLinkDoneDestroy;
    }
}

void CharSelectMp_TaskSlideOutRestart(void)
{
    CharSelectLinkMenu *cs = TASK_PAYLOAD(gRunningTask);
    u8 doneCount = 0;

    if (*cs->linkPhasePtr == 0x22) {
        gRunningTask->entryFn = CharSelectMp_TaskAbort;
        return;
    }

    CharSelectMp_UpdateNameAffine(cs);
    CharSelectMp_ApplyScrollTwoBgs(cs);
    CharSelectMp_DrawHeader(cs);
    CharSelectMp_DrawPlayerNameTag(cs);
    CharSelectMp_DrawPartnerNameTag(cs);

    if (CharSelectMp_SlideBothOffRight(cs) == 1) {
        doneCount += 1;
    }

    if (CharSelectMp_SlideChosenTo(cs, 0x78) == 1) {
        doneCount += 1;
    }

    if (doneCount == 2) {
        cs->charAnimState = 0x1D;
        cs->qChosenCharX = Q(0x136);
        gRunningTask->entryFn = CharSelectMp_TaskRestartPick;
    }
}

void CharSelectMp_TaskWaitPeerChoice(void)
{
    CharSelectLinkMenu *cs = TASK_PAYLOAD(gRunningTask);

    if (*cs->linkPhasePtr == 34) {
        gRunningTask->entryFn = CharSelectMp_TaskAbort;
        return;
    } else if (*cs->linkPhasePtr == 13) {
        SpriteInstance *s = &cs->sprDescription;
        s->animId = kCharSelectBlurbTiles[(cs->language * 8) + 1].animId;
        s->variant = kCharSelectBlurbTiles[(cs->language * 8) + 1].variant;
        SpriteAnim_Step(s);
        cs->qNameBgX = 0x12C00;
        cs->qActiveCharX = 0x12C00;
        cs->menuSlot[1] = cs->menuSlot[0];
        cs->menuSlot[0] = (u8)*cs->linkCursorPtr;
        cs->qNameTextBgX = 0xC900;
        CharSelectMp_RebuildNameBackgrounds(cs);
        cs->qChosenCharX = 0x7800;
        cs->qChosenCharY = 0x5000;
        CharPortrait_Create(&cs->menuSlot[1], &cs->charAnimState, &cs->qChosenCharX, &cs->qChosenCharY, cs->portraitTiles[1]);
        cs->charAnimState = *cs->linkPhasePtr;
        CharSelectMp_UpdateNameAffine(cs);
        CharSelectMp_ApplyScrollTwoBgs(cs);
        CharSelectMp_DrawHeader(cs);
        gRunningTask->entryFn = CharSelectMp_TaskSlideToPartnerPick;
        return;
    } else if (*cs->linkPhasePtr == 2) {
        CharSelectMp_UpdateNameAffine(cs);
        CharSelectMp_ApplyScrollTwoBgs(cs);
        CharSelectMp_DrawHeader(cs);
        CharSelectMp_DrawPlayerNameTag(cs);
        *cs->readyFlagPtr = 1;
        *cs->linkPhasePtr = 1;
        cs->charAnimState = *cs->linkPhasePtr;
        gRunningTask->entryFn = CharSelectMp_TaskChoosePlayer;
        return;
    } else {
        CharSelectMp_UpdateNameAffine(cs);
        CharSelectMp_ApplyScrollTwoBgs(cs);
        CharSelectMp_DrawHeader(cs);
        CharSelectMp_DrawPlayerNameTag(cs);
        return;
    }
}

void CharSelectMp_TaskSlideToPartnerPick(void)
{
    CharSelectLinkMenu *cs = TASK_PAYLOAD(gRunningTask);
    u8 doneCount;

    doneCount = 0;
    if (*cs->linkPhasePtr == 0x22) {
        gRunningTask->entryFn = CharSelectMp_TaskAbort;
        return;
    }
    CharSelectMp_UpdateNameAffine(cs);
    CharSelectMp_ApplyScrollTwoBgs(cs);
    CharSelectMp_DrawHeader(cs);
    CharSelectMp_DrawPlayerNameTag(cs);
    CharSelectMp_DrawPartnerNameTag(cs);
    if (CharSelectMp_SlideTextBgsIn(cs) == 1) {
        doneCount = 1;
    }
    if (CharSelectMp_SlideNameBgToTeam(cs) == 1) {
        doneCount += 1;
    }
    if (CharSelectMp_SlideChosenToTeam(cs) == 1) {
        doneCount += 1;
    }
    if (CharSelectMp_SlideActiveToTeam(cs) == 1) {
        doneCount += 1;
    }
    cs->qTagPos[0].x = cs->qChosenCharX;
    cs->qTagPos[1].x = cs->qActiveCharX;
    if ((doneCount == 4) && (CharSelectMp_RaisePartnerNameTag(cs) == 1)) {
        *cs->linkPhasePtr = 0xE;
        cs->charAnimState = *cs->linkPhasePtr;
        gRunningTask->entryFn = CharSelectMp_TaskSettlePartnerPick;
    }
}

void CharSelectMp_TaskSettlePartnerPick(void)
{
    CharSelectLinkMenu *cs = TASK_PAYLOAD(gRunningTask);
    u8 doneCount = 0;

    if (*cs->linkPhasePtr == 0x22) {
        gRunningTask->entryFn = CharSelectMp_TaskAbort;
        return;
    }

    CharSelectMp_UpdateNameAffine(cs);
    CharSelectMp_ApplyScrollTwoBgs(cs);
    CharSelectMp_DrawHeader(cs);
    CharSelectMp_DrawPlayerNameTag(cs);
    CharSelectMp_DrawPartnerNameTag(cs);

    if (cs->charAnimState == *cs->linkPhasePtr) {
        if (CharSelectMp_SlideTextBgsIn(cs) == 1) {
            doneCount += 1;
        }
        if (CharSelectMp_SlideNameBgToTeam(cs) == 1) {
            doneCount += 1;
        }
        if (CharSelectMp_SlideChosenToTeam(cs) == 1) {
            doneCount += 1;
        }
        if (CharSelectMp_SlideActiveToTeam(cs) == 1) {
            doneCount += 1;
        }
        if (CharSelectMp_RaisePartnerNameTag(cs) == 1) {
            doneCount += 1;
        }

        if (doneCount == 5) {
            cs->charAnimState = *cs->linkPhasePtr;
            *cs->readyFlagPtr = 1;
            cs->qNameTextBgX = Q(0x105);
            cs->qBackdropScrollX = Q(0x78);
            cs->qNameBgX = Q(0xB4);
            cs->qChosenCharX = Q(0x3C);
            cs->qActiveCharX = Q(0xB4);
            cs->qTagPos[1].y = Q(0x91);
            gRunningTask->entryFn = CharSelectMp_TaskSlidePartnerIn;
        }
    }
}

void CharSelectMp_TaskChoosePartner(void)
{
    CharSelectLinkMenu *cs = TASK_PAYLOAD(gRunningTask);
    u8 *phasePtr;
    u8 phase;
    u8 peerIndex;
    s16 localSlot = gStageData.playerIndex;
    u8 doneCount = 0;

    if (*cs->linkPhasePtr == 0x22) {
        gRunningTask->entryFn = CharSelectMp_TaskAbort;
        return;
    }
    CharSelectMp_UpdateNameAffine(cs);
    CharSelectMp_ApplyScrollTwoBgs(cs);
    CharSelectMp_DrawHeader(cs);
    CharSelectMp_DrawPlayerNameTag(cs);
    CharSelectMp_DrawPartnerNameTag(cs);
    if ((u32)(u16)localSlot <= 1U) {
        localSlot += 2;
    }
    if (*cs->linkPhasePtr == 0x15) {
        *cs->readyFlagPtr = 0;
        return;
    }
    for (peerIndex = 0; peerIndex < 4; peerIndex++) {
        u8 *ptr = gLinkLobbyPeerCharacters;
        const PlayableId *order = kCharSelectSlotCharacters;
        if (localSlot != peerIndex) {
            if (ptr[peerIndex] == order[*cs->linkCursorPtr]) {
                CharSelectMp_DrawTakenMarker(cs);
            }
        }
    }

    phasePtr = cs->linkPhasePtr;
    phase = *phasePtr;
    if (phase == 0x14) {
        cs->menuSlot[0] = (u8)*cs->linkCursorPtr;
        cs->charAnimState = *phasePtr;
        gRunningTask->entryFn = CharSelectMp_TaskConfirmPartner;
        return;
    }
    if (phase == 0x13) {
        *cs->readyFlagPtr = 1;
    }
    if (cs->menuSlot[0] != (s8)(u8)*cs->linkCursorPtr) {
        *cs->readyFlagPtr = 0;
        if (CharSelectMp_SlideBothOffRight(cs) == 1) {
            doneCount += 1;
        }
        if (CharSelectMp_LowerPartnerNameTag(cs) == 1) {
            doneCount += 1;
        }
        if (doneCount == 2) {
            cs->qActiveCharX = 0x12C00;
            cs->menuSlot[0] = (u8)*cs->linkCursorPtr;
            CharSelectMp_ShowCursorName(cs);
            gRunningTask->entryFn = CharSelectMp_TaskSlidePartnerIn;
        }
    } else if ((u32)*cs->linkPhasePtr <= 0x13U) {
        CharSelectMp_StepArrowPulse(cs);
        CharSelectMp_DrawArrows(cs);
    }
}

void CharSelectMp_TaskSlidePartnerIn(void)
{
    CharSelectLinkMenu *cs = TASK_PAYLOAD(gRunningTask);
    s32 curY;
    s32 newY;
    s32 reachedY;
    u8 doneCount = 0;

    if (*cs->linkPhasePtr == 0x22) {
        gRunningTask->entryFn = CharSelectMp_TaskAbort;
        return;
    }
    CharSelectMp_UpdateNameAffine(cs);
    CharSelectMp_ApplyScrollTwoBgs(cs);
    CharSelectMp_DrawHeader(cs);
    CharSelectMp_DrawPlayerNameTag(cs);
    CharSelectMp_DrawPartnerNameTag(cs);

    if (CharSelectMp_SlideBothToTeamX(cs) == 1) {
        doneCount += 1;
    }
    curY = cs->qTagPos[1].y;

    // TODO: Expand the if-cond
    if ((curY <= 0x9100) || (newY = curY - Q(6), cs->qTagPos[1].y = newY, (newY < 0x9100))) {
        cs->qTagPos[1].y = 0x9100;
        reachedY = 1;
    } else {
        reachedY = 0;
    }
    if (reachedY == 1) {
        doneCount += 1;
    }
    if (doneCount == 2) {
        *cs->readyFlagPtr = 1;
        gRunningTask->entryFn = CharSelectMp_TaskChoosePartner;
    }
}

void CharSelectMp_TaskConfirmPartner(void)
{
    CharSelectLinkMenu *cs = TASK_PAYLOAD(gRunningTask);

    if (*cs->linkPhasePtr == 0x22) {
        gRunningTask->entryFn = CharSelectMp_TaskAbort;
        return;
    } else {
        gBgFillTiles[2] = 0;
        gBgFillRects[2][0] = 0;
        gBgFillRects[2][1] = 0;
        gBgFillRects[2][2] = 0xFF;
        gBgFillRects[2][3] = 0x40;
        cs->qNameBgX = +Q(142);
        cs->qNameBgY = +Q(22);

        gBgScrollShadow[2][0] = 142;
        gBgScrollShadow[2][1] = -22;
        gDisplayControl = DISPCNT_BG0_ON | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP | DISPCNT_MODE_0;
        gBgControlRegs[2] = BGCNT_CHARBASE(2) | BGCNT_SCREENBASE(27) | BGCNT_AFF128x128 | BGCNT_16COLOR | BGCNT_PRIORITY(1);
        {
            BgLayerState *bg2 = &cs->bgNameAffine;
            u8 order = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_LEAD]];
            bg2->tileGfx.dstAddr = BG_CHAR_ADDR(2);
            bg2->tileGfx.animId = 0;
            bg2->vramMap = BG_SCREEN_ADDR(27);
            bg2->reserved18 = 0;
            bg2->reserved1A = 0;
            bg2->mapAssetId = kCharSelectTilemapIds[CHARSEL_TILEMAP_STATIC_NAMES + order];
            bg2->srcTileX = 0;
            bg2->srcTileY = 0;
            bg2->destTileX = 0;
            bg2->destTileY = 0;
            bg2->viewTilesX = 0x10;
            bg2->viewTilesY = 0x10;
            bg2->paletteOffset = 0;
            bg2->flags = BGLAYER_FLAGS_SLOT(2);
            BgLayer_RenderTilemap(bg2);
        }
        CharSelectMp_DrawHeader(cs);
        CharSelectMp_DrawPlayerNameTag(cs);
        CharSelectMp_DrawPartnerNameTag(cs);
        gRunningTask->entryFn = CharSelectMp_TaskSlideToTeam;
        return;
    }
}

void CharSelectMp_TaskSlideToTeam(void)
{
    CharSelectLinkMenu *cs = TASK_PAYLOAD(gRunningTask);
    u8 doneCount = 0;

    if (*cs->linkPhasePtr == 0x22) {
        gRunningTask->entryFn = CharSelectMp_TaskAbort;
        return;
    }

    CharSelectMp_ApplyScrollThreeBgs(cs);
    CharSelectMp_DrawHeader(cs);
    CharSelectMp_DrawPlayerNameTag(cs);
    CharSelectMp_DrawPartnerNameTag(cs);

    if (CharSelectMp_SlideChosenTo(cs, 90) == 1) {
        doneCount += 1;
    }
    if (CharSelectMp_SlideActiveToPair(cs) == 1) {
        doneCount += 1;
    }
    if (CharSelectMp_SlideTextBgLeft(cs) == 1) {
        doneCount += 1;
    }
    if (CharSelectMp_SlideNameBgRight(cs) == 1) {
        doneCount += 1;
    }
    cs->qTagPos[0].x = cs->qChosenCharX;
    cs->qTagPos[1].x = cs->qActiveCharX + 5;
    if (doneCount == 4) {
        gRunningTask->entryFn = CharSelectMp_TaskFadeToTeam;
    }
}

void CharSelectMp_TaskFadeToTeam(void)
{
    CharSelectLinkMenu *cs = TASK_PAYLOAD(gRunningTask);

    if (*cs->linkPhasePtr == 0x22) {
        gRunningTask->entryFn = CharSelectMp_TaskAbort;
        return;
    }

    CharSelectMp_UpdateNameAffine(cs);
    CharSelectMp_ApplyScrollTwoBgs(cs);
    CharSelectMp_DrawHeader(cs);
    CharSelectMp_DrawPlayerNameTag(cs);
    CharSelectMp_DrawPartnerNameTag(cs);

    if (cs->fadeSetupPending != 0) {
        gDisplayControl |= DISPCNT_WIN0_ON;
        gWindowRegs[0] = WIN_RANGE(0, DISPLAY_WIDTH);
        gWindowRegs[2] = WIN_RANGE(0, DISPLAY_HEIGHT);
        gWindowRegs[4] |= 0x3F;
        gWindowRegs[5] |= 0x1F;
        gBlendRegs.ctrlBits = 0x3FBF;
        gBlendRegs.fadeAmount = 0;
        cs->fadeSetupPending = 0;
        cs->qFadeBrightness = 0;
    }

    if (gBlendRegs.fadeAmount < 0x10) {
        gBlendRegs.fadeAmount = I(cs->qFadeBrightness);
        cs->qFadeBrightness += 0x100;
    } else {
        gBlendRegs.fadeAmount = 0x10;
        *cs->linkPhasePtr = 0x16;
        cs->charAnimState = *cs->linkPhasePtr;
        cs->fadeSetupPending = 1;
        gRunningTask->entryFn = CharSelectMp_TaskShowTeam;
    }
}

void CharSelectMp_TaskShowTeam(void)
{
    CharSelectLinkMenu *cs = TASK_PAYLOAD(gRunningTask);

    if (*cs->linkPhasePtr == 0x22) {
        gRunningTask->entryFn = CharSelectMp_TaskAbort;
    } else {
        gDisplayControl = 0x1541;
        gBgControlRegs[2] = BGCNT_CHARBASE(2) | BGCNT_SCREENBASE(27) | BGCNT_AFF128x128 | BGCNT_256COLOR | BGCNT_PRIORITY(1);
        gBgScrollShadow[2][0] = 0;
        gBgScrollShadow[2][1] = 0;
        cs->qNameBgX = 0x7800;
        cs->qNameBgY = 0x5500;
        {
            BgLayerState *bg2 = &cs->bgNameAffine;
            bg2->tileGfx.dstAddr = BG_CHAR_ADDR(2);
            bg2->tileGfx.animId = 0;
            bg2->vramMap = BG_SCREEN_ADDR(27);
            bg2->reserved18 = 0;
            bg2->reserved1A = 0;
            bg2->mapAssetId = kCharSelectTilemapIds[0xF];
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

        CharSelectMp_ShowTeamDescription(cs);
        gRunningTask->entryFn = CharSelectMp_TaskFadeInTeam;
    }
}

void CharSelectMp_ShowTeamDescription(CharSelectLinkMenu *cs)
{
    SpriteInstance *s;
    SpriteInstance *descSprite;
    s32 descIndex = 0;
    u8 charPartner;
    u8 charPlayer;

    s = &cs->sprNameTagBack;
    s->animId = kCharSelectCombinedBackdropTileInfo[0].animId;
    s->variant = kCharSelectCombinedBackdropTileInfo[0].variant;
    s->lastVariantId = 0xFF;
    s->x = (s16)((s32)cs->qTagPos[0].x >> 8);
    s->y = I(cs->qTagPos[0].y);
    s->oamOrderBits = 0x40;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0;
    SpriteAnim_Step(s);

    descSprite = &cs->sprDescription;
    charPartner = kCharSelectSlotCharacters[cs->menuSlot[1]];
    charPlayer = kCharSelectSlotCharacters[cs->menuSlot[0]];
    if (((u32)charPartner > 4U) || ((u32)charPlayer > 4U)) {
        LinkError_Show();
    }
    if ((charPartner == 0) || (charPlayer == 0)) {
        if ((charPartner == 2) || (charPlayer == 2)) {
            descIndex = 4;
        } else if ((charPartner == 3) || (charPlayer == 3)) {
            descIndex = 6;
        } else if ((charPartner == 4) || (charPlayer == 4)) {
            descIndex = 3;
        } else {
            goto block_19;
        }
    } else if (((charPartner == 4) && (charPlayer == 1)) || ((charPartner == 1) && (charPlayer == 4))) {
        descIndex = 5;
    } else {
    block_19:
        descIndex = 2;
    }
    descSprite->animId = kCharSelectBlurbTiles[descIndex + (cs->language * 8)].animId;
    descSprite->variant = kCharSelectBlurbTiles[descIndex + (cs->language * 8)].variant;
    SpriteAnim_Step(descSprite);
}

void CharSelectMp_TaskFadeInTeam(void)
{
    CharSelectLinkMenu *cs = TASK_PAYLOAD(gRunningTask);
    if (*cs->linkPhasePtr == 0x22) {
        gRunningTask->entryFn = CharSelectMp_TaskAbort;
        return;
    }
    CharSelectMp_UpdateNameAffine(cs);
    CharSelectMp_DrawHeader(cs);
    CharSelectMp_DrawTeamNameTags(cs);
    if (cs->fadeSetupPending != 0) {
        gDisplayControl |= 0x2000;
        gWindowRegs[0] = WIN_RANGE(0, DISPLAY_WIDTH);
        gWindowRegs[2] = WIN_RANGE(0, DISPLAY_HEIGHT);
        gWindowRegs[4] |= 0x3F;
        gWindowRegs[5] |= 0x1F;
        gBlendRegs.ctrlBits = 0x3FBF;
        gBlendRegs.fadeAmount = 0x10;
        cs->qFadeBrightness = 0x1000;
        cs->fadeSetupPending = 0;
    }
    if (gBlendRegs.fadeAmount != 0) {
        gBlendRegs.fadeAmount = (u16)((u16)cs->qFadeBrightness >> 8);
        cs->qFadeBrightness -= Q(1);
        return;
    }
    cs->fadeSetupPending = 1;
    gBlendRegs.fadeAmount = 0;
    gRunningTask->entryFn = CharSelectMp_TaskAnnounceTeam;
}

void CharSelectMp_TaskAnnounceTeam(void)
{
    CharSelectLinkMenu *cs = TASK_PAYLOAD(gRunningTask);
    u16 unusedU16A;
    u16 unusedU16B;
    u8 charPartner = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_PARTNER]];
    u8 charPlayer = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_LEAD]];

    if (*cs->linkPhasePtr == 0x22) {
        gRunningTask->entryFn = CharSelectMp_TaskAbort;
        return;
    }
    CharSelectMp_UpdateNameAffine(cs);
    CharSelectMp_DrawHeader(cs);
    CharSelectMp_DrawTeamNameTags(cs);
    if (cs->announceTimer == 0) {
        m4aSongNumStart(kCharSelectAnnounceFirst[kCreditsCharacterSlotOrder[charPartner]]);
    } else if (cs->announceTimer == 60) {
        m4aSongNumStart(SFX_VOICE_ANNOUNCER_AND);
    } else if (cs->announceTimer == 90) {
        m4aSongNumStart(kCharSelectAnnounceSecond[kCreditsCharacterSlotOrder[charPlayer]]);
    }

    if (++cs->announceTimer >= 120) {
        gRunningTask->entryFn = CharSelectMp_TaskFadeOutTeam;
    }
}

void CharSelectMp_TaskFadeOutTeam(void)
{
    CharSelectLinkMenu *cs = TASK_PAYLOAD(gRunningTask);
    if (*cs->linkPhasePtr == 0x22) {
        gRunningTask->entryFn = CharSelectMp_TaskAbort;
        return;
    }
    CharSelectMp_UpdateNameAffine(cs);
    CharSelectMp_DrawHeader(cs);
    CharSelectMp_DrawTeamNameTags(cs);
    if (cs->fadeSetupPending != 0) {
        gDisplayControl |= 0x2000;
        gWindowRegs[0] = WIN_RANGE(0, DISPLAY_WIDTH);
        gWindowRegs[2] = WIN_RANGE(0, DISPLAY_HEIGHT);
        gWindowRegs[4] |= 0x3F;
        gWindowRegs[5] |= 0x1F;
        gBlendRegs.ctrlBits = 0x3FFF;
        cs->fadeSetupPending = 0;
        cs->qFadeBrightness = 0;
    }
    if ((u32)gBlendRegs.fadeAmount <= 0xFU) {
        gBlendRegs.fadeAmount = (u16)((u16)cs->qFadeBrightness >> 8);
        cs->qFadeBrightness += 0x100;
        return;
    }
    gBlendRegs.fadeAmount = 0x10;
    cs->qActiveCharX = 0x13600;
    cs->qChosenCharX = 0x13600;
    cs->charAnimState = 0x1D;
    *cs->linkPhasePtr = 0x1D;
    cs->announceTimer = 0;
    gRunningTask->entryFn = CharSelectMp_TaskWaitLinkDone;
}

void CharSelectMp_TaskFinish(void)
{
    CharSelectLinkMenu *cs = TASK_PAYLOAD(gRunningTask);
    u8 i;

    if (*cs->linkPhasePtr == 0x22) {
        gRunningTask->entryFn = CharSelectMp_TaskAbort;
        return;
    }

    for (i = 0; i < MULTI_ROSTER_SIZE; i++) {
        // NOTE(Jace): This is so stupid, but I cannot match it otherwise...
        PlayerActor *p = gPlayers;
        p += i;
        p->identityBits.character = gLinkLobbyPeerCharacters[i];
    }

    TASKS_DESTROY_EVERY();
    BG_UPDATE_QUEUE_STALL();
    gBgSpriteListCount = 0;
    VRAM_COPY_QUEUE_STALL();
    VsMatchup_Create(0);
}

void CharSelectMp_ShowCursorName(CharSelectLinkMenu *cs)
{
    BgLayerState *bg2 = &cs->bgNameAffine;
    u8 character = kCharSelectSlotCharacters[cs->menuSlot[0]];
    s32 paletteSlot = 0;

    bg2->tileGfx.dstAddr = BG_CHAR_ADDR(2);
    bg2->tileGfx.animId = 0;
    bg2->vramMap = BG_SCREEN_ADDR(27);
    bg2->reserved18 = 0;
    bg2->reserved1A = 0;
    bg2->mapAssetId = kCharSelectTilemapIds[character + 5];
    bg2->srcTileX = 0;
    bg2->srcTileY = 0;
    bg2->destTileX = 0;
    bg2->destTileY = 0;
    bg2->viewTilesX = 0x10;
    bg2->viewTilesY = 0x10;
    bg2->paletteOffset = 0;
    bg2->flags = 6;
    BgLayer_RenderTilemap(bg2);
    cs->qActiveCharY = 0x5000;
    if ((u32)*cs->linkPhasePtr <= 0xBU) {
        paletteSlot = 6;
    } else {
        paletteSlot = 7;
    }
    if (gCoreFlags & FLAGS_PALETTE_FILTER_OBJ) {
        PaletteFilter_UploadObjThroughMap(kCharSelectCharacterPalettes[character], paletteSlot * PAL_BANK_COLORS, PAL_BANK_COLORS);
    } else {
        DmaCopy16(3, &kCharSelectCharacterPalettes[character], &gObjPaletteShadow[paletteSlot * PAL_BANK_COLORS], PAL_BANK_COLORS * sizeof(ColorBits));
        gCoreFlags |= SYS_FLAG_OBJ_PAL_DIRTY;
    }
    gCoreFlags |= SYS_FLAG_OBJ_PAL_DIRTY;
}

void CharSelectMp_RebuildNameBackgrounds(CharSelectLinkMenu *cs)
{
    u8 character;

    character = kCharSelectSlotCharacters[cs->menuSlot[0]];
    if (0x20000 & gCoreFlags) {
        PaletteFilter_UploadObjThroughMap(kCharSelectCharacterPalettes[character], 0x70U, 16);
    } else {
        DmaCopy16(3, kCharSelectCharacterPalettes[character], &gObjPaletteShadow[0x70], 16 * sizeof(ColorBits));
        gCoreFlags |= SYS_FLAG_OBJ_PAL_DIRTY;
    }
    gCoreFlags |= SYS_FLAG_OBJ_PAL_DIRTY;
    gDisplayControl = DISPCNT_BG0_ON | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP | DISPCNT_MODE_1;
    gBgFillTiles[1] = 0;
    gBgFillRects[1][0] = 0;
    gBgFillRects[1][1] = 0;
    gBgFillRects[1][2] = 0xFF;
    gBgFillRects[1][3] = 0x40;
    gBgControlRegs[1] = BGCNT_SCREENBASE(3) | BGCNT_CHARBASE(3) | BGCNT_16COLOR | BGCNT_TXT256x256 | BGCNT_PRIORITY(2);
    gBgScrollShadow[1][0] = 0;
    gBgScrollShadow[1][1] = 0;

    {
        BgLayerState *bg1 = &cs->bgNameText;
        u8 index = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_PARTNER]];
        bg1->tileGfx.dstAddr = BG_CHAR_ADDR(3);
        bg1->tileGfx.animId = 0;
        bg1->vramMap = BG_SCREEN_ADDR(3);
        bg1->reserved18 = 0;
        bg1->reserved1A = 0;
        bg1->mapAssetId = kCharSelectTilemapIds[CHARSEL_TILEMAP_STATIC_NAMES + index];
        bg1->srcTileX = 0;
        bg1->srcTileY = 0;
        bg1->destTileX = 0;
        bg1->destTileY = 0;
        bg1->viewTilesX = 0x10;
        bg1->viewTilesY = 0x10;
        bg1->paletteOffset = 0;
        bg1->flags = 1;
        BgLayer_RenderTilemap(bg1);
    }
    gBgControlRegs[2] = 0x1B89;
    gBgScrollShadow[2][0] = 0;
    gBgScrollShadow[2][1] = 0;
    {
        BgLayerState *bg2 = &cs->bgNameAffine;
        u8 index = kCharSelectSlotCharacters[cs->menuSlot[CHARSEL_SLOT_LEAD]];
        bg2->tileGfx.dstAddr = BG_CHAR_ADDR(2);
        bg2->tileGfx.animId = 0;
        bg2->vramMap = BG_SCREEN_ADDR(27);
        bg2->reserved18 = 0;
        bg2->reserved1A = 0;
        bg2->mapAssetId = kCharSelectTilemapIds[5 + index];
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
}

void CharSelectMp_DrawArrows(CharSelectLinkMenu *cs)
{
    s16 unusedS16;
    u32 unusedU32;
    u8 arrowIndex;
    SpriteInstance *s = &cs->sprArrow;
    u32 max = 2;
    s32 centerX = (*cs->linkPhasePtr > 0xDU) ? 0xB4 : 0x78;
    s32 xRight, xLeft;

    for (arrowIndex = 0, xLeft = -40 + centerX, xRight = +40 + centerX; arrowIndex < max; arrowIndex++) {
        if (arrowIndex != 0) {
            s->x = xLeft - I(cs->qArrowSpread);
            s->y = I(cs->qArrowY);
        } else {
            s->x = xRight + I(cs->qArrowSpread);
            s->y = I(cs->qArrowY);
        }
        if (arrowIndex != 0) {
            s->frameFlags |= 0x400;
        } else {
            s->frameFlags &= ~0x400;
        }
        SpriteDraw_Emit(s);
    }
}

void CharSelectMp_DrawHeader(CharSelectLinkMenu *cs)
{
    u32 unusedU32;
    u8 flipIndex;
    SpriteInstance *s;

    for (flipIndex = 0; flipIndex < 2; flipIndex++) {
        s = &cs->sprHeaderBackdrop;
        s->x = (s16)((s32)cs->qHeaderX >> 8);
        s->y = (s16)((s32)cs->qHeaderY >> 8);
        if (flipIndex != 0) {
            s->frameFlags &= ~0x400;
        } else {
            s->frameFlags |= 0x400;
        }
        SpriteDraw_Emit(s);
    }

    {
        s = &cs->sprDescription;
        s->x = (s16)((s32)cs->qDescriptionX >> 8);
        s->y = (s16)((s32)cs->qDescriptionY >> 8);
        SpriteDraw_Emit(s);
    }
}

void CharSelectMp_DrawPlayerNameTag(CharSelectLinkMenu *cs)
{
    SpriteInstance *nameSprite;
    const TileLoadEntryAnimFirst *unusedTileInfo;
    u32 unusedU32;
    u8 language;
    u8 character;
    u8 flipIndex;

    for (flipIndex = 0; flipIndex < 2; flipIndex++) {
        SpriteInstance *s = &cs->sprNameTagBack;
        s->x = (s16)((s32)cs->qTagPos[0].x >> 8);
        s->y = I(cs->qTagPos[0].y);
        s->paletteSlot = 0;
        if (flipIndex != 0) {
            s->frameFlags |= 0x400;
        } else {
            s->frameFlags &= ~0x400;
        }
        SpriteDraw_Emit(s);
    }

    language = (cs->language == 0) ? 0 : 1;
    if ((u32)*cs->linkPhasePtr > 0xCU) {
        character = kCharSelectSlotCharacters[cs->menuSlot[1]];
    } else {
        character = kCharSelectSlotCharacters[cs->menuSlot[0]];
    }
    nameSprite = &cs->sprPlayerName;
    nameSprite->animId = kCharSelectNameLabelTiles[character + (language * 8)].animId;
    nameSprite->variant = kCharSelectNameLabelTiles[character + (language * 8)].variant;
    nameSprite->x = (s16)((s32)cs->qTagPos[0].x >> 8);
    nameSprite->y = I(cs->qTagPos[0].y);
    SpriteAnim_Step(nameSprite);
    SpriteDraw_Emit(nameSprite);
}

void CharSelectMp_DrawPartnerNameTag(CharSelectLinkMenu *cs)
{
    TileLoadEntryAnimFirst *unusedTileInfo;
    u32 unusedU32;
    u8 unusedByte;
    u8 flipIndex;
    u8 language;

    u8 character;

    for (flipIndex = 0; flipIndex < 2; flipIndex++) {
        SpriteInstance *s = &cs->sprNameTagBack;
        s->x = (s16)((s32)cs->qTagPos[1].x >> 8);
        s->y = I(cs->qTagPos[1].y);
        s->paletteSlot = 1;
        if (flipIndex != 0) {
            s->frameFlags |= 0x400;
        } else {
            s->frameFlags &= ~0x400;
        }
        SpriteDraw_Emit(s);
    }

    language = (cs->language == 0) ? 0 : 1;
    character = kCharSelectSlotCharacters[cs->menuSlot[0]];
    unusedByte = cs->language;

    {
        SpriteInstance *s = &cs->sprPartnerName;
        s->animId = kCharSelectNameLabelTiles[character + (language * 8)].animId;
        s->variant = kCharSelectNameLabelTiles[character + (language * 8)].variant;
        s->x = (s16)((s32)cs->qTagPos[1].x >> 8);
        s->y = I(cs->qTagPos[1].y);
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void CharSelectMp_DrawTeamNameTags(CharSelectLinkMenu *cs)
{
    SpriteInstance *backSprite;
    u8 flipIndex;
    const u8 *layoutRow;
    u8 listIndexPlayer = cs->menuSlot[CHARSEL_SLOT_LEAD];
    u8 listIndexPartner = cs->menuSlot[CHARSEL_SLOT_PARTNER];

    if ((listIndexPartner > 4U) || (listIndexPlayer > 4U)) {
        if (gStageData.playerIndex > 1U) {
            cs->menuSlot[1] = gMpLinkSyncSession.slotCharacters[(gStageData.playerIndex & 1) + 0];
            cs->menuSlot[0] = gMpLinkSyncSession.slotCharacters[gStageData.playerIndex];
        } else {
            cs->menuSlot[1] = gMpLinkSyncSession.slotCharacters[gStageData.playerIndex];
            cs->menuSlot[0] = gMpLinkSyncSession.slotCharacters[(gStageData.playerIndex & 1) + 2];
        }
    }
    if (cs->language != 0) {
        layoutRow = kCharSelectPairNameXLatin[(cs->menuSlot[1] * 8) + cs->menuSlot[0]];
    } else {
        layoutRow = kCharSelectPairNameXJp[(cs->menuSlot[1] * 8) + cs->menuSlot[0]];
    }
    if ((layoutRow[0] == 0) || (layoutRow[1] == 0) || (layoutRow[2] == 0)) {
        LinkError_Show();
    }
    for (flipIndex = 0; flipIndex < 2; flipIndex++) {
        backSprite = &cs->sprNameTagBack;
        backSprite->x = 0x78;
        backSprite->y = I(cs->qTagPos[0].y);
        if (flipIndex != 0) {
            backSprite->frameFlags |= 0x400;
        } else {
            backSprite->frameFlags &= ~0x400;
        }
        SpriteDraw_Emit(backSprite);
    }

    {
        SpriteInstance *s = &cs->sprPlayerName;
        s->x = (s16)layoutRow[0];
        s->y = I(cs->qTagPos[0].y);
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
    {
        SpriteInstance *s = &cs->sprNameJoiner;
        s->x = (s16)layoutRow[1];
        s->y = I(cs->qTagPos[0].y);
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
    {
        SpriteInstance *s = &cs->sprPartnerName;
        s->x = (s16)layoutRow[2];
        s->y = I(cs->qTagPos[1].y);
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void CharSelectMp_ApplyScrollThreeBgs(CharSelectLinkMenu *cs)
{
    gBgScrollShadow[1][0] = +I(cs->qNameTextBgX);
    gBgScrollShadow[1][1] = -I(cs->qNameTextBgY);
    gBgScrollShadow[0][0] = +I(cs->qBackdropScrollX);
    gBgScrollShadow[0][1] = +I(cs->qBackdropScrollY);
    gBgScrollShadow[2][0] = +I(cs->qNameBgX);
    gBgScrollShadow[2][1] = -I(cs->qNameBgY);
}

void CharSelectMp_OnDestroy(TaskNode *t) { }

void CharSelectMp_TaskWaitLinkDone(void)
{
    CharSelectLinkMenu *cs = TASK_PAYLOAD(gRunningTask);

    if (*cs->linkPhasePtr == 0x22) {
        gRunningTask->entryFn = CharSelectMp_TaskAbort;
    } else if (cs->charAnimState == 0x25) {
        *cs->linkPhasePtr = 0x26;
        gRunningTask->entryFn = CharSelectMp_TaskFinish;
    }
}

void CharSelectMp_TaskWaitLinkDoneDestroy(void)
{
    CharSelectLinkMenu *cs = TASK_PAYLOAD(gRunningTask);

    if (*cs->linkPhasePtr == 0x22) {
        gRunningTask->entryFn = CharSelectMp_TaskAbort;
    } else if (cs->charAnimState == 0x25) {
        *cs->linkPhasePtr = 0x26;
        Tasks_Kill(gRunningTask);
    }
}

void CharSelectMp_TaskRestartPick(void)
{
    CharSelectLinkMenu *cs = TASK_PAYLOAD(gRunningTask);
    if (*cs->linkPhasePtr == 0x22) {
        gRunningTask->entryFn = CharSelectMp_TaskAbort;
        return;
    }
    CharSelectMp_UpdateNameAffine(cs);
    CharSelectMp_ApplyScrollTwoBgs(cs);
    CharSelectMp_DrawHeader(cs);
    CharSelectMp_DrawPlayerNameTag(cs);
    CharSelectMp_DrawPartnerNameTag(cs);
    cs->qActiveCharX = 0x7800;
    *cs->readyFlagPtr = 1;
    *cs->linkPhasePtr = 1;
    cs->charAnimState = *cs->linkPhasePtr;
    gRunningTask->entryFn = CharSelectMp_TaskChoosePlayer;
}

void CharSelectMp_TaskDestroySelf(void) { Tasks_Kill(gRunningTask); }

void CharSelectMp_TaskAbort(void)
{
    CharSelectLinkMenu *cs = TASK_PAYLOAD(gRunningTask);
    cs->qActiveCharX = Q(0x136);
    cs->qChosenCharX = Q(0x136);
    cs->charAnimState = 0x1D;
    *cs->linkPhasePtr = 0x1D;
    cs->announceTimer = 0;
    gRunningTask->entryFn = CharSelectMp_TaskDestroySelf;
}

s32 CharSelectMp_SlideOutRight(CharSelectLinkMenu *cs)
{
    s32 unusedValueA;
    s32 unusedValueB;
    u8 doneCount;

    doneCount = 0;
    if (cs->qActiveCharX >= Q(300)) {
        cs->qActiveCharX = Q(300);
        doneCount += 1;
    } else {
        cs->qActiveCharX += Q(14);
        if (cs->qActiveCharX >= Q(300)) {
            cs->qActiveCharX = Q(300);
            doneCount += 1;
        }
    }

    if (cs->qNameBgX < Q(330)) {
        cs->qNameBgX += Q(14);
    }

    if (cs->qNameBgX >= Q(330)) {
        cs->qNameBgX = -Q(60);
        doneCount += 1;
    }

    if (doneCount == 2) {
        return 1;
    } else {
        return 0;
    }
}

s32 CharSelectMp_SlideOutLeft(CharSelectLinkMenu *cs)
{
    s32 unusedValueA;
    s32 newActiveX;
    s32 curBgX;
    s32 newBgX;
    u8 doneCount;

    doneCount = 0;
    if ((cs->qActiveCharX <= -Q(60)) || (newActiveX = cs->qActiveCharX + -Q(14), cs->qActiveCharX = newActiveX, (newActiveX <= -Q(60)))) {
        cs->qActiveCharX = -0x3C00;
        doneCount += 1;
    }
    curBgX = cs->qNameBgX;
    if ((curBgX <= -Q(90)) || (newBgX = curBgX + -Q(14), cs->qNameBgX = newBgX, (newBgX <= -Q(90)))) {
        cs->qNameBgX = Q(300);
        doneCount += 1;
    }
    if (doneCount == 2) {
        return 1;
    }
    return 0;
}

// TODO: Fake-match!
s32 CharSelectMp_SlideInFromRight(CharSelectLinkMenu *cs)
{
    u8 doneCount = 0;
    s32 max;

    if (cs->qActiveCharX <= 0x7800) {
        cs->qActiveCharX = 0x7800;
        doneCount += 1;
    } else {
        cs->qActiveCharX -= Q(14);
        if (cs->qActiveCharX <= 0x7800) {
            cs->qActiveCharX = 0x7800;
            doneCount += 1;
        }
    }
    {
#ifndef NON_MATCHING
        register s32 scratch asm("r0");
        asm("mov %0, #120" : "=r"(scratch));
#else
        s32 scratch = 120;
#endif
        max = Q(scratch);
        scratch = cs->qNameBgX;
        if (scratch > max) {
            cs->qNameBgX -= Q(14);
            if (cs->qNameBgX <= max) {
                cs->qNameBgX = max;
                doneCount += 1;
            }
        } else {
            cs->qNameBgX = max;
            doneCount += 1;
        }
        if (doneCount == 2) {
            return 1;
        } else {
            return 0;
        }
    }
}

// TODO: Fake-match!
s32 CharSelectMp_SlideInFromLeft(CharSelectLinkMenu *cs)
{
    u8 doneCount = 0;

    if (cs->qActiveCharX >= 0x7800) {
        cs->qActiveCharX = 0x7800;
        doneCount += 1;
    } else {
        cs->qActiveCharX += 0xE00;
        if (cs->qActiveCharX >= 0x7800) {
            cs->qActiveCharX = 0x7800;
            doneCount += 1;
        }
    }

    {
#ifndef NON_MATCHING
        s32 scratch;
        s32 max;
        asm("mov %0, #120" : "=r"(scratch));
#else
        s32 scratch = 120;
        s32 max;
#endif
        max = Q(scratch);
        if (cs->qNameBgX < max) {
            cs->qNameBgX += 0xE00;
            if (cs->qNameBgX >= max) {
                cs->qNameBgX = max;
                doneCount += 1;
            }
        } else {
            cs->qNameBgX = max;
            doneCount += 1;
        }
    }
    if (doneCount == 2) {
        return 1;
    }
    return 0;
}

s32 CharSelectMp_SlideActiveToTeam(CharSelectLinkMenu *cs)
{
    s32 curX;
    s32 newX;

    curX = cs->qActiveCharX;
    if ((curX <= 0xB400) || (newX = curX + 0xFFFFF740, cs->qActiveCharX = newX, (newX <= 0xB3))) {
        cs->qActiveCharX = 0xB400;
        return 1;
    }
    return 0;
}

s32 CharSelectMp_SlideChosenToTeam(CharSelectLinkMenu *cs)
{
    s32 curX;
    s32 newX;

    curX = cs->qChosenCharX;
    if ((curX <= 0x3C00) || (newX = curX + 0xFFFFF740, cs->qChosenCharX = newX, (newX <= 0x3B))) {
        cs->qChosenCharX = 0x3C00;
        return 1;
    }
    return 0;
}

s32 CharSelectMp_SlideBothOffRight(CharSelectLinkMenu *cs)
{
    s32 unusedValueA;
    s32 unusedValueB;
    s32 unusedValueC;
    s32 newBgX;
    u8 doneCount = 0;

    if (cs->qActiveCharX >= Q(300)) {
        cs->qActiveCharX = Q(300);
        doneCount += 1;
    } else {
        cs->qActiveCharX += 0x8C0;
        if (cs->qActiveCharX >= Q(300)) {
            cs->qActiveCharX = Q(300);
            doneCount += 1;
        }
    }
    if ((cs->qNameBgX >= Q(300)) || (newBgX = cs->qNameBgX + 0x840, cs->qNameBgX = newBgX, (newBgX >= Q(300)))) {
        cs->qNameBgX = Q(300);
        doneCount += 1;
    }
    if (doneCount == 2) {
        return 1;
    }
    return 0;
}

s32 CharSelectMp_SlideBothToTeamX(CharSelectLinkMenu *cs)
{
    s32 curActiveX;
    s32 newActiveX;
    s32 curBgX;
    s32 newBgX;
    u8 doneCount;

    doneCount = 0;
    curActiveX = cs->qActiveCharX;
    if ((curActiveX <= 0xB400) || (newActiveX = curActiveX + 0xFFFFF740, cs->qActiveCharX = newActiveX, (newActiveX <= 0xB400))) {
        cs->qActiveCharX = 0xB400;
        doneCount = 1;
    }
    curBgX = cs->qNameBgX;
    if ((curBgX <= 0xB400) || (newBgX = curBgX + 0xFFFFF7C0, cs->qNameBgX = newBgX, (newBgX <= 0xB400))) {
        cs->qNameBgX = 0xB400;
        doneCount += 1;
    }
    if (doneCount == 2) {
        return 1;
    }
    return 0;
}

s32 CharSelectMp_SlideChosenTo(CharSelectLinkMenu *cs, u8 targetX)
{
    s32 newX;

    if ((cs->qChosenCharX >= Q(targetX)) || (newX = cs->qChosenCharX + 0x300, cs->qChosenCharX = newX, (newX > Q(targetX)))) {
        cs->qChosenCharX = Q(targetX);
        return 1;
    }
    return 0;
}

s32 CharSelectMp_SlideActiveToPair(CharSelectLinkMenu *cs)
{
    s32 curX;
    s32 newX;

    curX = cs->qActiveCharX;
    if ((curX <= 0x9600) || (newX = curX + 0xFFFFFD00, cs->qActiveCharX = newX, (newX <= 0x95FF))) {
        cs->qActiveCharX = 0x9600;
        return 1;
    }
    return 0;
}

s32 CharSelectMp_SlideTextBgsIn(CharSelectLinkMenu *cs)
{
    s32 curTextX;
    s32 newTextX;
    s32 newBackdropX;
    s32 curBackdropX;
    u8 doneCount;

    doneCount = 0;
    curTextX = cs->qNameTextBgX;
    if ((curTextX >= 0x10500) || (newTextX = curTextX + 0x600, cs->qNameTextBgX = newTextX, (newTextX >= 0x10500))) {
        cs->qNameTextBgX = 0x10500;
        doneCount = 1;
    }
    curBackdropX = cs->qBackdropScrollX;
    if (curBackdropX <= 0x77FF) {
        newBackdropX = curBackdropX + 0x7E0;
        cs->qBackdropScrollX = newBackdropX;
        if (newBackdropX > 0x7800) {
            cs->qBackdropScrollX = 0x7800;
            doneCount += 1;
        }
    } else {
        cs->qBackdropScrollX = 0x7800;
        doneCount += 1;
    }
    if (doneCount == 2) {
        return 1;
    } else {
        return 0;
    }
}

s32 CharSelectMp_SlideNameBgToTeam(CharSelectLinkMenu *cs)
{
    s32 curX;
    s32 newX;

    curX = cs->qNameBgX;
    if ((curX <= 0xB400) || (newX = curX + 0xFFFFF7C0, cs->qNameBgX = newX, (newX <= 0xB3FF))) {
        cs->qNameBgX = 0xB400;
        return 1;
    }
    return 0;
}

// TODO: Fake-match!
s32 CharSelectMp_SlideNameBgRight(CharSelectLinkMenu *cs)
{
    if (cs->qNameBgX >= Q(201)) {
        cs->qNameBgX = Q(201);
        return 1;
    } else {
        s32 three = 3;
#ifndef NON_MATCHING
        asm("" ::"r"(three));
#endif
        cs->qNameBgX += Q(three);
        if (cs->qNameBgX < Q(201)) {
            return 0;
        } else {
            cs->qNameBgX = Q(201);
            return 1;
        }
    }
}

s32 CharSelectMp_SlideTextBgLeft(CharSelectLinkMenu *cs)
{
    s32 curX;
    s32 newX;

    curX = cs->qNameTextBgX;
    if ((curX <= Q(201)) || (newX = curX - Q(3), cs->qNameTextBgX = newX, (newX <= Q(201)))) {
        cs->qNameTextBgX = Q(201);
        return 1;
    }
    return 0;
}

s32 CharSelectMp_RaisePlayerNameTag(CharSelectLinkMenu *cs)
{
    if (cs->qTagPos[0].y <= Q(145)) {
        cs->qTagPos[0].y = Q(145);
        return 1;
    } else {
        cs->qTagPos[0].y -= Q(6);
        if (cs->qTagPos[0].y < Q(145)) {
            cs->qTagPos[0].y = Q(145);
        }
    }
    return 0;
}

s32 CharSelectMp_LowerPlayerNameTag(CharSelectLinkMenu *cs)
{
    if (cs->qTagPos[0].y < Q(180)) {
        cs->qTagPos[0].y += Q(6);
        return 0;
    } else {
        cs->qTagPos[0].y = Q(180);
        return 1;
    }
}

s32 CharSelectMp_StepArrowPulse(CharSelectLinkMenu *cs)
{
    if (cs->qArrowSpread < Q(5)) {
        cs->qArrowSpread += Q(0.25);
    } else {
        cs->qArrowSpread = Q(0);
    }
    cs->qArrowY = Q(90);

    return 1;
}

s32 CharSelectMp_RaisePartnerNameTag(CharSelectLinkMenu *cs)
{
    s32 curY;
    s32 newY;

    curY = cs->qTagPos[1].y;
    if ((curY <= Q(145)) || (newY = curY - Q(6), cs->qTagPos[1].y = newY, (newY < Q(145)))) {
        cs->qTagPos[1].y = Q(145);
        return 1;
    }
    return 0;
}

s32 CharSelectMp_LowerPartnerNameTag(CharSelectLinkMenu *cs)
{
    s32 newY;

    if ((cs->qTagPos[1].y > 0xB3FF)
        || (newY = cs->qTagPos[1].y + 0x600, cs->qTagPos[1].y = newY, (newY > 0xB3FF))) {
        cs->qTagPos[1].y = 0xB400;
        return 1;
    }
    return 0;
}

s32 CharSelectMp_SwapNameTagsX(CharSelectLinkMenu *cs)
{
    s32 newPlayerX;
    s32 newPartnerX;
    u8 doneCount = 0;

    if ((cs->qTagPos[0].x >= 0x7800)
        || (newPlayerX = cs->qTagPos[0].x + 0x300, cs->qTagPos[0].x = newPlayerX, (newPlayerX >= 0x7800))) {
        cs->qTagPos[0].x = 0x7800;
        doneCount += 1;
    }
    if ((cs->qTagPos[1].x <= 0x7800)
        || (newPartnerX = cs->qTagPos[1].x + 0xFFFFFD00, cs->qTagPos[1].x = newPartnerX, (newPartnerX <= 0x7800))) {
        cs->qTagPos[1].x = 0x7800;
        doneCount += 1;
    }
    if (doneCount == 2) {
        return 1;
    } else {
        return 0;
    }
}

void CharSelectMp_UpdateNameAffine(CharSelectLinkMenu *cs)
{
    cs->nameAngle += 0xC0;
    BgLayer_ComputeAffineReg(cs->nameAngle >> 6, cs->qNameSpinScale >> 4, 0x100, 0x40, 0x40, I(cs->qNameBgX), I(cs->qNameBgY), gBgAffineParams);
}

void CharSelectMp_ApplyScrollTwoBgs(CharSelectLinkMenu *cs)
{
    gBgScrollShadow[1][0] = +I(cs->qNameTextBgX);
    gBgScrollShadow[1][1] = -I(cs->qNameTextBgY);
    gBgScrollShadow[0][0] = +I(cs->qBackdropScrollX);
    gBgScrollShadow[0][1] = +I(cs->qBackdropScrollY);
}

void CharSelectMp_DrawTakenMarker(CharSelectLinkMenu *cs)
{
    SpriteInstance *s = &cs->sprTakenMarker;
#ifndef NON_MATCHING
    register s32 screenX asm("r0") = *(volatile u8 *)cs->linkPhasePtr;
    screenX = I(cs->qActiveCharX);
#else
    s32 screenX = I(cs->qActiveCharX);
#endif
    s->x = screenX;
    s->y = I(cs->qActiveCharY);
    SpriteDraw_Emit(s);
}
