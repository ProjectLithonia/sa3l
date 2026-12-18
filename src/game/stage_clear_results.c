#include "global.h"
#include "core.h"
#include "color.h"
#include "trig.h"
#include "flags.h"
#include "malloc_vram.h"
#include "malloc_ewram.h"
#include "lib/m4a/m4a.h"
#include "stage_entry.h"
#include "game/stage_clear_results.h"
#include "game/game.h"
#include "game/game_over.h"
#include "game/main_menu.h"
#include "game/screen_fade.h"
#include "game/shared/stage/intro.h"
#include "game/shared/stage/music_manager.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/save.h"
#include "game/sa3/stage/stage.h"
#include "constants/animations.h"
#include "constants/move_states.h"
#include "constants/songs.h"
#include "constants/tilemaps.h"
#include "game/shared/stage/player.h"

/* TODO: Cleanup declarations and *possibly* split this module.
         (but not before documenting what all this is!) */

void StageResults_OnDestroy(TaskNode *t);
void BossClear_InitFloorBackground(BossClearScene *strc220);
void BossClear_UpdateFloor(void);
void BossClear_TaskHoldIntro(void);
void BossClear_TaskFloorBounce(void);
void BossClear_TaskFloorSpinUp(void);
void BossClear_TaskHover(void);
void BossClear_TaskCreateTally(void);
void BossClear_TaskPanFloor(void);
void BossClear_DrawCharactersTransformed(void);
void StageResults_TaskWaitFade(void);
void StageResults_InitSprites(StageResults *strc);
void SpecialStageEntry_TaskEnter(void);
void BossClear_TaskLeapOut(void);
void BossClear_TaskCrouch(void);
void BossClear_TaskExitRun(void);
void BossClear_TaskAdvanceZone(void);
void BossClear_DrawCharacters(void);
void BossClearTally_Create(u8 paramA, u8 paramB);

extern s16 MpLobby_CheckLink(void);
extern void LinkError_Show(void);
extern void Game_RecordStageClear(u16 stageId);
extern ColorBits PaletteFilter_MapColor(ColorBits color);

typedef struct {
    /* 0x00 */ ScreenFadeState screenFader;
    /* 0x0C */ s16 levelId;
} RingWarpData;

typedef struct {
    /* 0x00 */ ScreenFadeState screenFader;
    /* 0x0C */ u8 pad0C[0x28];
    /* 0x34 */ u16 framesLeft;
} CharUnlockData;

typedef struct {
    /* 0x00 */ u8 pad00[0xC];
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ SpriteInstance sprMedal;
    /* 0x5C */ u16 reserved5C;
    /* 0x5E */ u8 medalIndex;
    /* 0x5F */ u8 textIndex;
    /* 0x60 */ u8 showMedal;
} VsOutcomeTextData;

// TODO: Function unused, so this is probably a different, bigger struct.
typedef struct {
    /* 0x00 */ u8 pad00[6];
    /* 0x06 */ int_vcount winMinX;
    /* 0x07 */ int_vcount winMinY;
    /* 0x08 */ int_vcount winMaxX;
    /* 0x09 */ int_vcount winMaxY;
} ActClearTallyWindow;

void StageResults_Create(s32 unused0, s32 unused1, s32 unused2, s32 unused3);
void StageResults_OnDestroy(TaskNode *t);
void BossClear_UpdateFloor(void);
void BossClear_TaskFloorSpinUp(void);
void BossClear_TaskHover(void);
void sub_8054514(void);
void BossClearTally_TaskWaitFade(void);
void BossClearTally_TaskOpenWindow(void);
void BossClearTally_TaskDropMedal(void);
void BossClearTally_TaskMoveNamesUp(void);
void BossClearTally_TaskCloseWindow(void);
void BossClearTally_InitSprites(BossClearTally *strc);
void BossClearTally_DrawNames(void);
void BossClearTally_DrawNames();
void StageResults_TaskWaitFade(void);
void StageResults_TaskOpenWindow(void);
void StageResults_TaskSlideNames(void);
void StageResults_TaskMoveNamesUp(void);
void StageResults_TaskSettleNames(void);
void StageResults_TaskSlideHeader(void);
void StageResults_TaskSlideTime(void);
void StageResults_TaskDropMedal(void);
void StageResults_TaskCloseWindow(void);
void StageResults_TaskExit(void);
void StageResults_InitSprites(StageResults *strc);
void StageResults_DrawNames(void);
void StageResults_DrawTimeDigits(void);
void SpecialStageEntry_TaskEnter(void);
void VsOutcomeText_InitSprites(VsOutcomeTextData *);
void CharUnlock_Create(void);
void VsOutcomeText_OnDestroy(TaskNode *t);
void BossClearTally_TaskSlideNames(void);
void BossClearTally_TaskSettleNames();
void BossClearTally_TaskSlideHeader(void);
void BossClearTally_TaskSlideTime(void);
void StageResults_TaskWaitFadeOut(void);
void BossClearTally_TaskHoldTime(void);
void BossClearTally_DrawHeader(void);
void BossClearTally_DrawTimeLabel(void);
void BossClearTally_DrawTimeDigits(void);
void BossClearTally_DrawMedal(void);
void StageResults_TaskHold(void);
void StageResults_DrawHeader(void);
void StageResults_DrawTimeLabel(void);
void StageResults_DrawMedal(void);
void StageResults_DrawTimeRank(void);
void VsOutcomeText_TaskDisplay(void);
void CharUnlock_PlaceZone2(void);
void CharUnlock_TaskZone2Fade(void);
void CharUnlock_TaskExitFade(void);
void CharUnlock_PlaceZone4(void);
void CharUnlock_TaskZone4(void);
void CharUnlock_TaskZone4Idle(void);
void CharUnlock_PlaceZone6(void);
void CharUnlock_TaskZone6(void);
void CharUnlock_TaskZone6Idle(void);
void RingWarp_TaskFadeOut(void);
void RingWarp_TaskFactoryFadeOut(void);
void ExtraClear_TaskStartResults(void);
void RingWarp_TaskWarp(void);
void CharUnlock_TaskZone2Wait(void);
extern void SaveGame_UnlockCharacters(u8 characterMask);
extern void NewGameOpeningArrivalC_Create(void);
extern void NewGameOpeningArrivalB_Create(void);
extern void NewGameOpeningArrivalA_Create(void);
extern void SpecialStage_Create(s16 character, s16 zone, u8 collectedEmeralds);

extern void VsMatchup_Create(s32);
extern void Game_RecordStageClear(u16 stageId);
extern void Game_RecordTimeAttackResult(u16 stageId);
extern s16 MpLobby_CheckLink(void);
extern void LinkError_Show(void);
extern void CreditsPreCutscene_Create(u8);
extern void CreditsScrollBg_Create(u8);
extern ColorBits PaletteFilter_MapColor(ColorBits color);

typedef enum {
    CHARANIM_SONIC = CHARACTER_SONIC,
    CHARANIM_CREAM = CHARACTER_CREAM,
    CHARANIM_TAILS = CHARACTER_TAILS,
    CHARANIM_KNUCKLES = CHARACTER_KNUCKLES,
    CHARANIM_AMY = CHARACTER_AMY,
    CHARANIM_CHEESE,

    CHARANIM_COUNT
} CharAnimSlot;

// NOTE: Includes CheeseFollower, that's why it is [INDEX_COUNT]
const u16 kBossClearCharacterAnims[CHARANIM_COUNT][4][2] = {
    [CHARANIM_SONIC] = {
        { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, BOSS_CLEAR), 0 },
        { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, BOSS_CLEAR), 1 },
        { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, BOSS_CLEAR), 2 },
        { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_SONIC, BOSS_CLEAR), 3 },
    },
    [CHARANIM_CREAM] = {
        { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_CREAM, BOSS_CLEAR), 0 },
        { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_CREAM, BOSS_CLEAR), 1 },
        { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_CREAM, BOSS_CLEAR), 2 },
        { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_CREAM, BOSS_CLEAR), 3 },
    },
    [CHARANIM_TAILS] = {
        { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_TAILS, BOSS_CLEAR), 0 },
        { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_TAILS, BOSS_CLEAR), 1 },
        { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_TAILS, BOSS_CLEAR), 2 },
        { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_TAILS, BOSS_CLEAR), 3 },
    },
    [CHARANIM_KNUCKLES] = {
        { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_KNUCKLES, BOSS_CLEAR), 0 },
        { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_KNUCKLES, BOSS_CLEAR), 1 },
        { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_KNUCKLES, BOSS_CLEAR), 2 },
        { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_KNUCKLES, BOSS_CLEAR), 3 },
    },
    [CHARANIM_AMY] = {
        { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_AMY, BOSS_CLEAR), 0 },
        { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_AMY, BOSS_CLEAR), 1 },
        { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_AMY, BOSS_CLEAR), 2 },
        { ANIM_SET_ID(SA3, CHARACTERS, CHARACTER_AMY, BOSS_CLEAR), 3 },
    },
    [CHARANIM_CHEESE] = {
        { ANIMATION_CHEESE_BOSS_DEFEAT, 0 },
        { ANIMATION_CHEESE_BOSS_DEFEAT, 1 },
        { ANIMATION_CHEESE_BOSS_DEFEAT, 2 },
        { ANIMATION_CHEESE_BOSS_DEFEAT, 3 },
    }
};

const u8 kStageResultsNameWidths[PLAYABLE_COUNT] = { 48, 48, 48, 56, 45 };
const u16 kStageResultsNameAnims[PLAYABLE_COUNT + 1][3] = {
    { ANIMATION_MP_TXT_CHARS_AND_ACTS, 0x00, 12 }, { ANIMATION_MP_TXT_CHARS_AND_ACTS, 0x04, 12 }, { ANIMATION_MP_TXT_CHARS_AND_ACTS, 0x01, 12 },
    { ANIMATION_MP_TXT_CHARS_AND_ACTS, 0x02, 14 }, { ANIMATION_MP_TXT_CHARS_AND_ACTS, 0x03, 12 }, { ANIMATION_MP_TXT_CHARS_AND_ACTS, 0x1A, 14 },
};
const u16 kStageResultsMedalAnims[3][3] = {
    { ANIMATION_GOAL_RING, 5, 9 },
    { ANIMATION_GOAL_RING, 6, 9 },
    { ANIMATION_GOAL_RING, 7, 9 },
};
const u16 kVsOutcomeTextAnims[LANG_COUNT][3][3] = {
    [LANG_JA] = {
        { ANIMATION_MP_RESULT_JP, 0, 0x8 },
        { ANIMATION_MP_RESULT_JP, 1, 0x8 },
        { ANIMATION_MP_RESULT_JP, 2, 0xC },
    },
    [LANG_EN] = {
        { ANIMATION_MP_RESULT_EN, 0, 0x6 },
        { ANIMATION_MP_RESULT_EN, 1, 0xA },
        { ANIMATION_MP_RESULT_EN, 2, 0xA },
    },
    [LANG_DE] = {
        { ANIMATION_MP_RESULT_DE, 0, 0x8 },
        { ANIMATION_MP_RESULT_DE, 1, 0xA },
        { ANIMATION_MP_RESULT_DE, 2, 0xC },
    },
    [LANG_FR] = {
        { ANIMATION_MP_RESULT_FR, 0, 0xC },
        { ANIMATION_MP_RESULT_FR, 1, 0xC },
        { ANIMATION_MP_RESULT_FR, 2, 0x8 },
    },
    [LANG_ES] = {
        { ANIMATION_MP_RESULT_ES, 0, 0xC },
        { ANIMATION_MP_RESULT_ES, 1, 0xC },
        { ANIMATION_MP_RESULT_ES, 2, 0xA },
    },
    [LANG_IT] = {
        { ANIMATION_MP_RESULT_IT, 0, 0xA },
        { ANIMATION_MP_RESULT_IT, 1, 0xA },
        { ANIMATION_MP_RESULT_IT, 2, 0x8 },
    } };

extern u8 kTimerDigitsSeconds[][2];
extern u8 kTimerDigitsCentiseconds[][2];

void BossClear_Create(s16 character1, s16 character2)
{
    BossClearScene *strc220;
    ScreenFadeState *fade;

    strc220 = TASK_PAYLOAD(Tasks_Spawn(BossClear_TaskZoomIn, sizeof(BossClearScene), 0x100U, 0U, NULL));

    if (character1 == CHARACTER_CREAM) {
        strc220->cheeseKind = CHEESE_FOR_LEAD;
    } else if (character2 == CHARACTER_CREAM) {
        strc220->cheeseKind = CHEESE_FOR_PARTNER;
    } else {
        strc220->cheeseKind = CHEESE_ABSENT;
    }

    BossClear_InitFloorBackground(strc220);
    BossClear_InitCharacterSprites(strc220, character1, character2);
    BossClear_InitFloorBuffers(strc220);

    strc220->floorSkewX = 0;
    strc220->horizonY = 0x8C;
    strc220->floorOffsetX = 0;
    strc220->floorOffsetY = 0;
    strc220->phaseTimer = 0;
    strc220->floorOffsetVelX = 0;
    strc220->floorOffsetVelY = 0x30;
    strc220->bgScrollVelX = 0x10;
    strc220->bgScrollVelY = 0xFFF0;
    strc220->bgScrollX = 0;
    strc220->bgScrollY = 0;
    strc220->leadCharSlot = character1;
    strc220->partnerCharSlot = character2;

    strc220->screenFader.windowId = 0;
    strc220->screenFader.flags = 2;
    strc220->screenFader.level = 0;
    strc220->screenFader.speed = Q(0.5);
    strc220->screenFader.blendCtrlValue = 0xBF;
    strc220->screenFader.blendAlphaValue = 0;
    ScreenFade_ApplyRegisters(&strc220->screenFader);

    if (gStageData.stageClock <= kGameMedalTimeThresholds[gStageData.mapId][0]) {
        m4aSongNumStart(BGM_BOSS_CLEAR_GOLD);
    } else {
        m4aSongNumStart(BGM_BOSS_CLEAR);
    }
}

void StageResults_Create(s32 unused0, s32 unused1, s32 unused2, s32 unused3)
{
    StageResults *strc = TASK_PAYLOAD(Tasks_Spawn(StageResults_TaskWaitFade, sizeof(StageResults), 0x100U, 0U, StageResults_OnDestroy));
    strc->waitFrames = 0;
    strc->namesX = 300;
    strc->namesY = 80;
    strc->xTitleSlide = DISPLAY_WIDTH;
    strc->screenFader.windowId = 1;
    strc->screenFader.flags = 1;
    strc->screenFader.level = 0;
    strc->screenFader.speed = Q(4);
    strc->screenFader.blendCtrlValue = 0xBF;
    strc->screenFader.blendAlphaValue = 0;
    gBgPaletteShadow[0] = PaletteFilter_MapColor(0x7FFF);
    gCoreFlags |= SYS_FLAG_BG_PAL_DIRTY;
    StageResults_InitSprites(strc);
    gStageData.hudHidden = 1;
}

void StageResults_OnDestroy(TaskNode *t)
{
    s16 i;

    StageResults *strc2A4 = TASK_PAYLOAD(t);

    for (i = 0; i < 3; i++) {
        VramHeap_Release(strc2A4->sprHeaderParts[i].tiles);
    }

    for (i = 0; i < 2; i++) {
        VramHeap_Release(strc2A4->sprNamePair[i].tiles);
    }
    VramHeap_Release(strc2A4->sprTimeCaption.tiles);

    for (i = 0; i < 7; i++) {
        VramHeap_Release(strc2A4->sprTimeDigits[i].tiles);
    }

    VramHeap_Release(strc2A4->sprMedalPrimary.tiles);
    VramHeap_Release(strc2A4->sprMedalSecondary.tiles);

    if (ACTIVE_PLAY_MODE == PLAY_MODE_TIME_TRIAL || ACTIVE_PLAY_MODE == PLAY_MODE_BOSS_TIME_TRIAL) {
        VramHeap_Release(strc2A4->sprFooter.tiles);
    }
}

void SpecialStageEntry_Create(u16 character)
{
    SpecialStageEntryData *entry = TASK_PAYLOAD(Tasks_Spawn(SpecialStageEntry_TaskEnter, sizeof(SpecialStageEntryData), 0x100U, 0U, NULL));
    entry->character = character;
    entry->fadeDone = 0;
    entry->screenFader.windowId = 0;
    entry->screenFader.flags = 1;
    entry->screenFader.level = 0;
    entry->screenFader.speed = Q(4);
    entry->screenFader.blendCtrlValue = 0xBF;
    entry->screenFader.blendAlphaValue = 0;
}

void BossClear_InitFloorBackground(BossClearScene *strc220)
{
    BgLayerState *bg = &strc220->bgFloor;

    gDisplayControl = DISPCNT_OBJ_1D_MAP | DISPCNT_MODE_2;
    gBgControlRegs[1] = BGCNT_SCREENBASE(15) | BGCNT_CHARBASE(1) | BGCNT_PRIORITY(2);
    gBgControlRegs[2] = BGCNT_SCREENBASE(3) | BGCNT_CHARBASE(0) | BGCNT_WRAP | BGCNT_AFF256x256 | BGCNT_256COLOR | BGCNT_PRIORITY(1);

    gBgScrollShadow[0][0] = 0;
    gBgScrollShadow[0][1] = 0;
    gBgScrollShadow[1][0] = 16;
    gBgScrollShadow[1][1] = 116;
    gBgScrollShadow[2][0] = 0;
    gBgScrollShadow[2][1] = 0;
    gBgScrollShadow[3][0] = 0;
    gBgScrollShadow[3][1] = 0;

    bg->tileGfx.dstAddr = BG_CHAR_ADDR(0);
    bg->tileGfx.animId = 0;
    bg->vramMap = BG_SCREEN_ADDR(3);
    bg->reserved18 = 0;
    bg->reserved1A = 0;
    bg->mapAssetId = TILEMAP_STAGE_INTRO_BG;
    bg->srcTileX = 0;
    bg->srcTileY = 0;
    bg->destTileX = 0;
    bg->destTileY = 0;
    bg->viewTilesX = 32;
    bg->viewTilesY = 32;
    bg->paletteOffset = 0;
    bg->animFrameIdx = 0;
    bg->animTicksLeft = 0;
    bg->flags = BGLAYER_FLAGS_SLOT(2) | BGLAYER_FLAG_AFFINE_HINT;
    bg->scrollX = 0;
    bg->scrollY = 0;
    BgLayer_RenderTilemap(bg);
}

void BossClear_InitCharacterSprites(BossClearScene *strc220, s16 character1, s16 character2)
{
    s16 unused1;
    s32 unused2;
    u32 unused3;
    void *unused4;
    SpriteInstance *s = &strc220->sprLead;
    SpriteAffineParams *tf = &strc220->tf[0];

    s->tiles = (u8 *)OBJ_VRAM0;
    s->frameFlags = 0x1000;
    s->frameFlags |= 0x20;
    s->animId = kBossClearCharacterAnims[character1][0][0];
    s->x = 66;
    s->y = 140;
    s->oamOrderBits = 0x400;
    s->qFrameTimer = 0;
    s->lastAnimId = -1;
    s->variant = kBossClearCharacterAnims[character1][0][1];
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
#ifndef APPLY_ORIGINAL_BUGFIXES
    // NOTE: strc220->sprite0 only has 1 hitbox...
    //       Technically this doesn't matter, since it's overwritten below,
    //       But it is important to highlight, in case code gets edited.
    s->hitboxSlots[1].index = -1;
#endif
    tf->rotation = 0;
    tf->qScaleX = -Q(0.25);
    tf->qScaleY = +Q(0.25);
    tf->x = s->x;
    tf->y = s->y;

    s = (SpriteInstance *)&strc220->sprPartner;
    tf = &strc220->tf[1];
    s->tiles = (u8 *)(OBJ_VRAM0 + 0x800);
    s->frameFlags = 0x1000;
    s->frameFlags |= 0x21;
    s->animId = kBossClearCharacterAnims[character2][0][0];
    s->x = 48;
    s->y = 140;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(17);
    s->qFrameTimer = 0;
    s->lastAnimId = -1;
    s->variant = kBossClearCharacterAnims[character2][0][1];
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 1;
    s->hitboxSlots[0].index = -1;
    s->hitboxSlots[1].index = -1;
    tf->rotation = 0;
    tf->qScaleX = -Q(0.125);
    tf->qScaleY = +Q(0.125);
    tf->x = s->x;
    tf->y = s->y;

    if (strc220->cheeseKind != CHEESE_ABSENT) {
        s = &strc220->sprCheeseCompanion;
        s->tiles = (u8 *)OBJ_VRAM1;
        s->frameFlags = 0x1000;
        s->frameFlags |= (strc220->cheeseKind - 1) | 0x20;
        s->animId = kBossClearCharacterAnims[CHARANIM_CHEESE][0][0];
        s->x = (strc220->cheeseKind != CHEESE_FOR_LEAD) ? 48 : 66;
        s->y = 140;
        s->oamOrderBits = 0x400;
        s->qFrameTimer = 0;
        s->lastAnimId = -1;
        s->variant = kBossClearCharacterAnims[CHARANIM_CHEESE][0][1];
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;
        s->hitboxSlots[1].index = -1;
    }
}

void BossClear_InitFloorBuffers(BossClearScene *strc220)
{
    s16 unused1;
    s16 line;
    u16 unused2;
    u32 unused3;
    void *unused4;
    void *dst;
    BossClearFloorAffine defaultEntry = { 0x100, 0, 0, 0x100, 0, 0, 0, 0 };
    const s32 countA = DISPLAY_HEIGHT;
    const s32 countB = 256;

    strc220->floorAffineRows = EwramHeap_Acquire(countA * sizeof(defaultEntry));

    dst = strc220->floorAffineRows;
    for (line = 0; line < countA; line++, dst += sizeof(BossClearFloorAffine)) {
        CpuCopy16(&defaultEntry, dst, sizeof(defaultEntry));
    }

    strc220->rowScaleTable = EwramHeap_Acquire(countB * sizeof(u32));
    for (line = 0; line < countB; line++) {
        strc220->rowScaleTable[line] = 0x100000 / (0x400 + (line * 0x10));
    }
}

void BossClear_InitDebugSprites(BossClearScene *strc220)
{
    SpriteInstance *sprite = &strc220->sprDebugOverlay[0];
    s16 i;
#ifdef APPLY_ORIGINAL_BUGFIXES
    const u8 offsets[] = { 0, 0, 0, 12 };
    u8 *tiles = VramHeap_Acquire(16);
#endif

    for (i = 0; i < 4; i++, sprite++) {
#ifndef APPLY_ORIGINAL_BUGFIXES
        sprite->tiles = NULL;
#else
        // NOTE(Jace): I know this is a debug graphic
        //             but not assigning it a VRAM pointer is weird...
        sprite->tiles = tiles + (offsets[i] * TILE_SIZE_4BPP);
#endif
        sprite->frameFlags |= 0x80000;
        sprite->animId = ANIMATION_DEBUG_CONV_TEXT;
        sprite->x = 0;
        sprite->y = 0;
        sprite->oamOrderBits = 0;
        sprite->qFrameTimer = 0;
        sprite->lastAnimId = -1;
        sprite->variant = i;
        sprite->lastVariantId = -1;
        sprite->playbackRate = 0x10;
        sprite->paletteSlot = 0;
        sprite->hitboxSlots[0].index = -1;
#ifndef APPLY_ORIGINAL_BUGFIXES
        // Only has 1 hitbox (not even, actually...)
        sprite->hitboxSlots[1].index = -1;
#endif
    }
}

// TODO: Fake-match
void BossClear_UpdateFloor(void)
{
#ifndef NON_MATCHING
    register BossClearFloorAffine *ioData asm("r5");
#else
    BossClearFloorAffine *ioData;
#endif
    s16 line;
    s16 diff;
    u16 bg2y;

    BossClearScene *strc = TASK_PAYLOAD(gRunningTask);

    gHBlankDmaBytes = sizeof(BossClearFloorAffine);
    gHBlankDmaDest = (void *)&REG_BG2PA;

    gHBlankScrollFront = ioData = strc->floorAffineRows;
    gCoreFlags |= SYS_FLAG_HBLANK_BUFFER_COPY;
    strc->floorOffsetX += strc->floorOffsetVelX;
    strc->floorOffsetX &= 0xFFF;
    strc->floorOffsetY += strc->floorOffsetVelY;
    strc->floorOffsetY &= 0x7FF;
    strc->bgScrollX += strc->bgScrollVelX;
    strc->bgScrollY += strc->bgScrollVelY;
    gBgScrollShadow[0][0] = (strc->bgScrollX >> 4) & 0xFF;
    gBgScrollShadow[0][1] = (strc->bgScrollY >> 4) & 0xFF;

    for (line = 0; line < 160; line++, ioData++) {
        diff = ABS(line - strc->horizonY);

        bg2y = (strc->rowScaleTable[diff] * diff * 2) + ((u16)strc->floorOffsetY * 0x10);
        if (line < strc->horizonY) {
            if ((s16)bg2y < 0) {
                bg2y -= 0x8000;
            }
        } else {
            if ((s16)bg2y >= 0) {
                bg2y += 0x8000;
            }
        }

        ioData->affineA = (s16)((u32)strc->rowScaleTable[diff] / 4);
        ioData->originXLow = ((u32)(strc->rowScaleTable[diff] * strc->floorSkewX) / 4) + (strc->floorOffsetX * 0x10);
        ioData->originYLow = (s16)bg2y;
    }
}

void BossClear_TaskZoomIn(void)
{
    s16 *unused1;
    s16 unused2;
    s16 unused3;
    s16 unused4;
    s16 unused5;
    s16 unused6;
    s32 unused7;
    s32 riseStep;
    s32 unused8;
    void *unused9;
    SpriteAffineParams *tf;

    BossClearScene *strc = TASK_PAYLOAD(gRunningTask);

    gDisplayControl = DISPCNT_OBJ_ON | DISPCNT_BG2_ON | DISPCNT_OBJ_1D_MAP | DISPCNT_MODE_1;
    if (PLAY_MODE_IS_LINKED(ACTIVE_PLAY_MODE) && (MpLobby_CheckLink() != 0)) {
        LinkError_Show();
        return;
    }
    BossClear_UpdateFloor();
    riseStep = (s32)(++strc->phaseTimer) >> 3;
    if (riseStep < 12) {
        strc->tf[0].y = strc->sprLead.y = strc->horizonY + riseStep;
        strc->tf[1].y = strc->sprPartner.y = ((strc->phaseTimer >> 3) + (u16)strc->horizonY) - (strc->phaseTimer >> 4);
    }

    strc->tf[0].x = strc->sprLead.x = ((130 - ((96 - strc->phaseTimer) >> 1)) - ((96 - strc->phaseTimer) >> 2)) + ((96 - strc->phaseTimer) >> 3);
    strc->tf[1].x = strc->sprPartner.x = 96 - ((96 - strc->phaseTimer) >> 2);
    strc->tf[0].qScaleX = -(((u16)strc->phaseTimer * 2) + Q(0.25));
    strc->tf[0].qScaleY = +(((u16)strc->phaseTimer * 2) + Q(0.25));
    strc->tf[1].qScaleX = -(((u16)strc->phaseTimer * 2) + Q(0.125));
    strc->tf[1].qScaleY = +(((u16)strc->phaseTimer * 2) + Q(0.125));
    BossClear_DrawCharactersTransformed();

    if ((ScreenFade_Advance(&strc->screenFader) != FADE_STATE_ACTIVE) && (strc->phaseTimer >= 96)) {
        strc->phaseTimer = 0;
        strc->floorOffsetVelX = 0;
        strc->floorSkewX = 0;
        strc->horizonY = 0x8C;
        strc->sprLead.animId = kBossClearCharacterAnims[strc->leadCharSlot][0][0];
        strc->sprLead.variant = kBossClearCharacterAnims[strc->leadCharSlot][0][1];
        strc->sprLead.frameFlags |= FRAME_BIT_MASK_ROT_SCALE_ENABLE | FRAME_BIT_FIELD(ROT_SCALE, 0);
        strc->tf[0].qScaleX = -Q(1);
        strc->tf[0].qScaleY = +Q(1);
        strc->tf[0].x = 130;
        strc->tf[0].y = 150;
        strc->sprPartner.animId = kBossClearCharacterAnims[strc->partnerCharSlot][0][0];
        strc->sprPartner.variant = kBossClearCharacterAnims[strc->partnerCharSlot][0][1];
        strc->sprPartner.frameFlags |= FRAME_BIT_MASK_ROT_SCALE_ENABLE | FRAME_BIT_FIELD(ROT_SCALE, 1);
        strc->tf[1].qScaleX = -Q(0.875);
        strc->tf[1].qScaleY = +Q(0.875);
        strc->tf[1].x = 96;
        strc->tf[1].y = 150;

        if (strc->cheeseKind != CHEESE_ABSENT) {
            u32 flags;
            strc->sprCheeseCompanion.animId = kBossClearCharacterAnims[CHARANIM_CHEESE][0][0];
            strc->sprCheeseCompanion.variant = kBossClearCharacterAnims[CHARANIM_CHEESE][0][1];
            flags = strc->sprCheeseCompanion.frameFlags;
            flags |= FRAME_BIT_MASK_ROT_SCALE_ENABLE;
            strc->sprCheeseCompanion.frameFlags = flags | (strc->cheeseKind - 1);
        }

        gBlendRegs.ctrlBits = 0x244;
        gBlendRegs.alphaWeights = 0x10;
        gBlendRegs.fadeAmount = 0;
        gRunningTask->entryFn = BossClear_TaskHoldIntro;
    }
}

void BossClear_TaskHoldIntro(void)
{
    BossClearScene *strc = TASK_PAYLOAD(gRunningTask);

    if ((PLAY_MODE_IS_LINKED(ACTIVE_PLAY_MODE)) && (MpLobby_CheckLink() != 0)) {
        LinkError_Show();
        return;
    }
    BossClear_UpdateFloor();

    strc->tf[0].y = strc->sprLead.y = (u16)strc->horizonY + 10;
    strc->tf[1].y = strc->sprPartner.y = (u16)strc->horizonY + 5;
    BossClear_DrawCharactersTransformed();

    if (++strc->phaseTimer >= 180) {
        strc->phaseTimer = 0;
        gRunningTask->entryFn = BossClear_TaskFloorBounce;
    }
}

void BossClear_TaskFloorBounce(void)
{
    s16 unused1;
    s16 unused2;
    s16 unused3;
    BossClearScene *strc = TASK_PAYLOAD(gRunningTask);

    if (((u32)PLAY_MODE_IS_LINKED(ACTIVE_PLAY_MODE)) && (MpLobby_CheckLink() != 0)) {
        LinkError_Show();
        return;
    }
    BossClear_UpdateFloor();
    strc->bgScrollVelX = +0x10;
    strc->bgScrollVelY = -0x10 - (strc->phaseTimer >> 1);

    if (++strc->phaseTimer <= 32) {
        strc->horizonY = (SIN(strc->phaseTimer * 8) >> 8) + 140;
    }

    strc->tf[0].y = strc->sprLead.y = (u16)strc->horizonY + 10;
    strc->tf[1].y = strc->sprPartner.y = strc->horizonY + 5;
    BossClear_DrawCharactersTransformed();

    if (strc->phaseTimer >= 64) {
        gRunningTask->entryFn = BossClear_TaskFloorSpinUp;
    }
}

void BossClear_TaskFloorSpinUp(void)
{
    BossClearScene *strc = TASK_PAYLOAD(gRunningTask);

    if (((u32)PLAY_MODE_IS_LINKED(ACTIVE_PLAY_MODE)) && (MpLobby_CheckLink() != 0)) {
        LinkError_Show();
        return;
    }
    BossClear_UpdateFloor();

    strc->bgScrollVelX = ((s32)(strc->phaseTimer - 64) >> 2) + 0x10;
    strc->bgScrollVelY = ((s32)(strc->phaseTimer - 64) >> 1) - 0x30;
    strc->phaseTimer++;
    strc->floorOffsetVelX = strc->phaseTimer - 64;
    strc->floorOffsetVelY = 48 - ((strc->phaseTimer - 64) >> 1);
    strc->tf[0].y = strc->sprLead.y = (u16)strc->horizonY + 10;
    strc->tf[1].y = strc->sprPartner.y = (u16)strc->horizonY + 5;
    BossClear_DrawCharactersTransformed();

    if (strc->phaseTimer >= 128) {
        strc->sprLead.animId = kBossClearCharacterAnims[strc->leadCharSlot][1][0];
        strc->sprLead.variant = kBossClearCharacterAnims[strc->leadCharSlot][1][1];
        strc->sprLead.frameFlags &= ~0x20;
        strc->sprLead.frameFlags |= 0x400;
        strc->sprLead.x = 130;
        strc->sprLead.y = 150;
        strc->sprPartner.animId = kBossClearCharacterAnims[strc->partnerCharSlot][1][0];
        strc->sprPartner.variant = kBossClearCharacterAnims[strc->partnerCharSlot][1][1];
        strc->sprPartner.frameFlags = (strc->sprPartner.frameFlags & ~0x21) | 0x400;
        strc->sprPartner.x = 80;
        strc->sprPartner.y = 150;

        if (strc->cheeseKind != CHEESE_ABSENT) {
            strc->sprCheeseCompanion.animId = kBossClearCharacterAnims[CHARANIM_CHEESE][1][0];
            strc->sprCheeseCompanion.variant = kBossClearCharacterAnims[CHARANIM_CHEESE][1][1];
            strc->sprCheeseCompanion.frameFlags &= ~((strc->cheeseKind - 1) | 0x20);
            strc->sprCheeseCompanion.frameFlags |= 0x400;
        }

        strc->floorOffsetVelX = 0x40;
        strc->floorOffsetVelY = 0;
        gRunningTask->entryFn = BossClear_TaskHover;
    }
}

void BossClear_TaskHover(void)
{
    BossClearScene *strc = TASK_PAYLOAD(gRunningTask);
    s16 unused1;

    if (((u32)PLAY_MODE_IS_LINKED(ACTIVE_PLAY_MODE)) && (MpLobby_CheckLink() != 0)) {
        LinkError_Show();
        return;
    }
    BossClear_UpdateFloor();
    strc->bgScrollVelX = 0x20;
    if ((s32)strc->bgScrollVelY > 0) {
        strc->bgScrollVelY = (u16)strc->bgScrollVelY - 1;
    }
    strc->phaseTimer = (u16)strc->phaseTimer + 2;
    strc->horizonY = (SIN(strc->phaseTimer * 2) >> 8) + 0x8C;
    strc->sprLead.x = 0x82;
    strc->sprLead.y = (u16)strc->horizonY + 0xA;
    strc->sprPartner.x = 0x50;
    strc->sprPartner.y = strc->horizonY + 0xA;
    BossClear_DrawCharacters();
    if ((s32)strc->phaseTimer > 0xFF) {
        strc->phaseTimer = 0;
        gRunningTask->entryFn = (void (*)())BossClear_TaskCreateTally;
    }
}

void BossClear_TaskCreateTally(void)
{
    BossClearScene *strc = TASK_PAYLOAD(gRunningTask);
    s16 unused1;
    s16 unused2;

    if (((u32)PLAY_MODE_IS_LINKED(ACTIVE_PLAY_MODE)) && (MpLobby_CheckLink() != 0)) {
        LinkError_Show();
        return;
    }
    BossClear_UpdateFloor();
    strc->bgScrollVelX = 0x20;
    strc->bgScrollVelY = 0;
    strc->sprLead.y = (u16)strc->horizonY + 10;
    strc->sprPartner.y = strc->horizonY + 10;
    BossClear_DrawCharacters();
    if (strc->phaseTimer == 0x50) {
        BossClearTally_Create(strc->leadCharSlot, strc->partnerCharSlot);
    }

    if (++strc->phaseTimer >= 120) {
        strc->sprLead.animId = kBossClearCharacterAnims[strc->leadCharSlot][2][0];
        strc->sprLead.variant = kBossClearCharacterAnims[strc->leadCharSlot][2][1];
        strc->sprPartner.animId = kBossClearCharacterAnims[strc->partnerCharSlot][2][0];
        strc->sprPartner.variant = kBossClearCharacterAnims[strc->partnerCharSlot][2][1];
        if (strc->cheeseKind != CHEESE_ABSENT) {
            strc->sprCheeseCompanion.animId = kBossClearCharacterAnims[CHARANIM_CHEESE][2][0];
            strc->sprCheeseCompanion.variant = kBossClearCharacterAnims[CHARANIM_CHEESE][2][1];
        }
        strc->phaseTimer = 0;
        gRunningTask->entryFn = BossClear_TaskPanFloor;
    }
}

void BossClear_TaskPanFloor(void)
{
    BossClearScene *strc = TASK_PAYLOAD(gRunningTask);

    if (((u32)PLAY_MODE_IS_LINKED(ACTIVE_PLAY_MODE)) && (MpLobby_CheckLink() != 0)) {
        LinkError_Show();
        return;
    }
    BossClear_UpdateFloor();
    strc->bgScrollVelX = 0x20;
    strc->bgScrollVelY = 0;
    strc->sprLead.y = strc->horizonY + 10;
    strc->sprPartner.y = strc->horizonY + 10;
    BossClear_DrawCharacters();
    if (strc->floorSkewX > -240) {
        strc->floorSkewX--;
    }

    if (++strc->phaseTimer > 0x01A3) {
        strc->phaseTimer = 0;
        strc->sprLead.animId = kBossClearCharacterAnims[strc->leadCharSlot][3][0];
        strc->sprLead.variant = kBossClearCharacterAnims[strc->leadCharSlot][3][1];
        strc->sprLead.frameFlags |= 0x20;
        strc->sprPartner.animId = kBossClearCharacterAnims[strc->partnerCharSlot][3][0];
        strc->sprPartner.variant = kBossClearCharacterAnims[strc->partnerCharSlot][3][1];
        strc->sprPartner.frameFlags |= 0x21;

        if (strc->cheeseKind != CHEESE_ABSENT) {
            strc->sprCheeseCompanion.animId = kBossClearCharacterAnims[CHARANIM_CHEESE][3][0];
            strc->sprCheeseCompanion.variant = kBossClearCharacterAnims[CHARANIM_CHEESE][3][1];
            strc->sprCheeseCompanion.frameFlags |= 0x20 | (strc->cheeseKind - 1);
        }
        gRunningTask->entryFn = (void (*)())BossClear_TaskLeapOut;
    }
}

void BossClear_TaskLeapOut(void)
{
    BossClearScene *strc = TASK_PAYLOAD(gRunningTask);
    s16 *horizonYPtr;
    s32 liftDelta;

    if (((u32)PLAY_MODE_IS_LINKED(ACTIVE_PLAY_MODE)) && (MpLobby_CheckLink() != 0)) {
        LinkError_Show();
        return;
    }
    BossClear_UpdateFloor();
    if (strc->bgScrollVelX > 0x10) {
        strc->bgScrollVelX--;
    }
    if (strc->bgScrollVelY < 16) {
        strc->bgScrollVelY++;
    }

    strc->tf[0].x = strc->sprLead.x = (strc->phaseTimer >> 2) + 0x82;
    horizonYPtr = &strc->horizonY;
    liftDelta = ((strc->phaseTimer >> 3) - 10);
    strc->sprLead.y = *horizonYPtr - liftDelta;
    strc->tf[0].y = strc->sprLead.y;
    strc->tf[1].x = strc->sprPartner.x = (strc->phaseTimer >> 1) + 0x50;
    strc->tf[1].y = strc->sprPartner.y = strc->horizonY + 10;
    strc->tf[0].qScaleX = strc->phaseTimer - Q(1);
    strc->tf[0].qScaleY = Q(1) - strc->phaseTimer;
    BossClear_DrawCharactersTransformed();
    strc->floorOffsetVelX = (0x23 - (u16)strc->phaseTimer) * 2;
    strc->floorOffsetVelY = 0 - ((u16)strc->phaseTimer * 2);

    if (++strc->phaseTimer > 0x1F) {
        strc->phaseTimer = 0;
        strc->floorOffsetVelX = 0x10;
        strc->floorOffsetVelY = -0x20;
        gRunningTask->entryFn = BossClear_TaskCrouch;
    }
}

void BossClear_TaskCrouch(void)
{
    BossClearScene *strc = TASK_PAYLOAD(gRunningTask);
    s16 unused1;
    s16 unused2;
    s16 unused3;

    if (((u32)PLAY_MODE_IS_LINKED(ACTIVE_PLAY_MODE)) && (MpLobby_CheckLink() != 0)) {
        LinkError_Show();
        return;
    }
    BossClear_UpdateFloor();
    strc->bgScrollVelX = 0x10;
    strc->bgScrollVelY = 0x10;
    strc->tf[0].y = strc->sprLead.y = strc->horizonY + 7;
    strc->tf[1].y = strc->sprPartner.y = strc->horizonY + 0xB;
    BossClear_DrawCharactersTransformed();

    if (++strc->phaseTimer > 0x1D) {
        strc->phaseTimer = 0;
        gRunningTask->entryFn = (void (*)())BossClear_TaskExitRun;
    }
}

void BossClear_TaskExitRun(void)
{
    BossClearScene *strc = TASK_PAYLOAD(gRunningTask);
    s16 unused1;
    s16 unused2;
    s16 unused3;
    s16 unused4;
    s16 unused5;
    s16 unused6;
    s16 unused7;
    s16 unused8;
    s32 liftStep;
    s32 unused9;
    s16 *horizonYPtr;

    if (((u32)PLAY_MODE_IS_LINKED(ACTIVE_PLAY_MODE)) && (MpLobby_CheckLink() != 0)) {
        LinkError_Show();
        return;
    }
    BossClear_UpdateFloor();
    strc->bgScrollVelX = 0x10;
    strc->bgScrollVelY = 0x10;
    liftStep = (s32)((strc->phaseTimer + 0x20) >> 3);
    if (liftStep < 10) {
        s32 liftDelta;
        horizonYPtr = &strc->horizonY;
        liftDelta = (liftStep - 10);
        strc->tf[0].y = strc->sprLead.y = *horizonYPtr - liftDelta;
    }
    liftStep = strc->phaseTimer >> 3;
    if (liftStep < 10) {
        s32 liftDelta;
        horizonYPtr = &strc->horizonY;
        liftDelta = (liftStep - 10);
        strc->tf[1].y = strc->sprPartner.y = (u16)*horizonYPtr - liftDelta;
    }

    if (strc->phaseTimer < 0xC0) {
        strc->tf[0].x = strc->sprLead.x = ((s32)(strc->phaseTimer + 0x40) >> 3) + 0x82;
        strc->tf[0].qScaleX = (u16)strc->phaseTimer - 0xE0;
        strc->tf[0].qScaleY = 0xE0 - (u16)strc->phaseTimer;
    }

    strc->tf[1].x = strc->sprPartner.x = (strc->phaseTimer >> 2) + 0x60;
    strc->tf[1].qScaleX = (u16)strc->phaseTimer - 0xE0;
    strc->tf[1].qScaleY = 0xE0 - (u16)strc->phaseTimer;
    BossClear_DrawCharactersTransformed();
    if (++strc->phaseTimer == 0x9F) {
        strc->screenFader.windowId = 0;
        strc->screenFader.flags = 1;
        strc->screenFader.level = 0;
        strc->screenFader.speed = 0x80;
        strc->screenFader.blendCtrlValue = 0xBF;
        strc->screenFader.blendAlphaValue = 0;
    } else if (strc->phaseTimer > 0x9F) {
        ScreenFade_Advance(&strc->screenFader);
    }
    if (strc->phaseTimer > 0xDF) {
        m4aMPlayFadeOut(&gMPlayInfo_BGM, 1U);
        gRunningTask->entryFn = BossClear_TaskAdvanceZone;
    }
}

void BossClear_TaskAdvanceZone(void)
{
    BossClearScene *strc = TASK_PAYLOAD(gRunningTask);
    s16 unused1;

    if (PLAY_MODE_IS_LINKED(ACTIVE_PLAY_MODE) && MpLobby_CheckLink()) {
        LinkError_Show();
        return;
    }
    BossClear_UpdateFloor();
    strc->bgScrollVelX = 0x10;
    strc->bgScrollVelY = 0x10;

    if (++strc->phaseTimer >= 60) {
        Game_RecordStageClear(gStageData.mapId);
        if (gStageData.zone != 6) {
            StageIntro_PresentZoneBanner(gStageData.zone + 1, 0U, 0U);
            Tasks_Kill(gRunningTask);
            return;
        }
        StageEntry_WarpToLevel(0x47, 0);
    }
}

void BossClear_DrawCharacters(void)
{
    BossClearScene *strc = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s;
    u16 unused1;

    SpriteAnim_Step(&strc->sprLead);
    SpriteDraw_Emit(&strc->sprLead);
    s = (SpriteInstance *)&strc->sprPartner;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    if (strc->cheeseKind != CHEESE_ABSENT) {
        SpriteAnim_Step(&strc->sprCheeseCompanion);
        if (strc->cheeseKind == CHEESE_FOR_LEAD) {
            strc->sprCheeseCompanion.x = (s16)(u16)strc->sprLead.x;
            strc->sprCheeseCompanion.y = (u16)strc->sprLead.y;
        } else {
            strc->sprCheeseCompanion.x = (s16)(u16)strc->sprPartner.x;
            strc->sprCheeseCompanion.y = (u16)strc->sprPartner.y;
        }
        SpriteDraw_Emit(&strc->sprCheeseCompanion);
    }
}

void BossClear_DrawCharactersTransformed(void)
{
    BossClearScene *strc = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s;
    SpriteInstance *s2;

    SpriteAnim_Step(&strc->sprLead);
    SpriteXform_Apply(&strc->sprLead, &strc->tf[0]);
    SpriteDraw_Emit(&strc->sprLead);

    s2 = (SpriteInstance *)&strc->sprPartner;
    SpriteAnim_Step(s2);
    SpriteXform_Apply(s2, &strc->tf[1]);
    SpriteDraw_Emit(s2);

    if (strc->cheeseKind != CHEESE_ABSENT) {
        s = &strc->sprCheeseCompanion;
        SpriteAnim_Step(s);
        if (strc->cheeseKind == CHEESE_FOR_LEAD) {
            strc->sprCheeseCompanion.x = (s16)(u16)strc->sprLead.x;
            strc->sprCheeseCompanion.y = (s16)(u16)strc->sprLead.y;
            SpriteXform_Apply(s, &strc->tf[0]);
        } else {
            strc->sprCheeseCompanion.x = (s16)(u16)strc->sprPartner.x;
            strc->sprCheeseCompanion.y = (s16)(u16)strc->sprPartner.y;
            SpriteXform_Apply(s, &strc->tf[1]);
        }
        SpriteDraw_Emit(&strc->sprCheeseCompanion);
    }
}

static inline void BossClearTally_SetWindowRange()
{
    BossClearTally *strc = TASK_PAYLOAD(gRunningTask);
    gWindowRegs[WINREG_WIN0H] = WIN_RANGE(strc->winMinX, strc->winMaxX);
    gWindowRegs[WINREG_WIN0V] = WIN_RANGE(strc->winMinY, strc->winMaxY);
}

void BossClearTally_Create(u8 paramA, u8 paramB)
{
    BossClearScene *callingStrc = TASK_PAYLOAD(gRunningTask);
    BossClearTally *strc = TASK_PAYLOAD(Tasks_Spawn(BossClearTally_TaskWaitFade, sizeof(BossClearTally), 0x101U, 0U, NULL));

    strc->waitFrames = 0;
    strc->screenFader = &callingStrc->screenFader;
    strc->screenFader->windowId = 0;
    strc->screenFader->flags = 1;
    strc->screenFader->level = 0;
    strc->screenFader->speed = 0x400;
    strc->screenFader->blendCtrlValue = 0xBF;
    strc->screenFader->blendAlphaValue = 0;
    strc->xValueSlide = 0x12C;
    strc->xLabelSlide = 80;
    strc->xTitleSlide = DISPLAY_WIDTH;
    strc->firstNameIndex = paramA;
    strc->secondNameIndex = paramB;
    BossClearTally_InitSprites(strc);
}

void BossClearTally_TaskWaitFade()
{
    BossClearTally *strc = TASK_PAYLOAD(gRunningTask);

    if ((ScreenFade_Advance(strc->screenFader) << 0x18) != 0) {
        gDisplayControl |= DISPCNT_WIN0_ON;
        gDisplayControl &= ~DISPCNT_WIN1_ON;
        gWindowRegs[4] = 0x20;
        gWindowRegs[5] = 0x1F;
        strc->winMinX = 0;
        strc->winMinY = 0;
        strc->winMaxX = DISPLAY_WIDTH;
        strc->winMaxY = DISPLAY_HEIGHT;

        BossClearTally_SetWindowRange();

        gRunningTask->entryFn = BossClearTally_TaskOpenWindow;
    }
}

void BossClearTally_TaskOpenWindow()
{
    BossClearTally *strc = TASK_PAYLOAD(gRunningTask);

    strc->winMinY += 4;
    strc->winMaxY -= 4;

    BossClearTally_SetWindowRange();

    if (strc->winMinY >= 68) {
        gWindowRegs[4] = 0x10;
        gWindowRegs[5] = 0x1F;
        gBlendRegs.ctrlBits = 0;
        gBlendRegs.alphaWeights = 0;
        gBlendRegs.fadeAmount = 0;
        gRunningTask->entryFn = BossClearTally_TaskSlideNames;
    }
}

void BossClearTally_TaskMoveNamesUp(void)
{
    BossClearTally *strc = TASK_PAYLOAD(gRunningTask);

    strc->winMinY -= 2;
    strc->winMaxY -= 2;
    strc->xLabelSlide -= 2;

    BossClearTally_DrawNames();

    BossClearTally_SetWindowRange();

    if (strc->winMinY <= 0x18U) {
        strc->xValueSlide += strc->slideStep;
        strc->xRightSlide -= strc->slideStep;
        strc->xLeftSlide -= strc->slideStep;
        strc->slideStep = 0;
        gRunningTask->entryFn = BossClearTally_TaskSettleNames;
    }
}

void BossClearTally_TaskDropMedal(void)
{
    BossClearTally *strc = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &strc->sprBonusBadge;

    if (s->y < DISPLAY_CENTER_Y) {
        s->y += 2;
        s = &strc->sprBonusValue;
        s->y += 2;
    } else {
        if (s->playbackRate > SPRITE_PLAYBACK_RATE(1.0)) {
            s->y = DISPLAY_CENTER_Y;
            s->playbackRate -= 2;
            s = &strc->sprBonusValue;
            s->y = DISPLAY_CENTER_Y;
        } else {
            if (strc->waitFrames++ > 120) {
                s->y = DISPLAY_CENTER_Y;
                s->playbackRate = 0x10;
                s = &strc->sprBonusValue;
                s->y = DISPLAY_CENTER_Y;
                strc->waitFrames = 0;
                gRunningTask->entryFn = BossClearTally_TaskCloseWindow;
            }
        }
    }

    BossClearTally_DrawNames();
    BossClearTally_DrawHeader();
    BossClearTally_DrawTimeDigits();
    BossClearTally_DrawTimeLabel();
    BossClearTally_DrawMedal();
}

void BossClearTally_TaskCloseWindow(void)
{
    BossClearTally *strc = TASK_PAYLOAD(gRunningTask);

    strc->winMinY += 2;
    strc->winMaxY -= 2;

    BossClearTally_SetWindowRange();

    if (strc->winMinY >= strc->winMaxY) {
        gDisplayControl &= ~DISPCNT_WIN0_ON;
        Tasks_Kill(gRunningTask);
    }
}

// TODO: Fake-match
void BossClearTally_InitSprites(BossClearTally *strc)
{
    u8 timeDigits[7];
    u32 charPlayer, charPartner;
#ifndef NON_MATCHING
    register u32 charDup asm("r1");
#else
    u32 charDup;
#endif
    s32 levelTimer;
    PlayerActor *p;
    SpriteInstance *s;
    u16 seconds;
    u8 act;
    u8 minutes;
    u16 namesWidth;
    u8 centiseconds;
    s32 widthSum;
    //       The 'matchingZero' var is only here because it doesn't match otherwise.
    //       But it's just basically impossible it was originally that way.
    //       It *almost* matches without... but not quite. :(
    s32 matchingZero;

    p = &gPlayers[gStageData.playerIndex];
    charPlayer = p->identityBits.character;
    charPartner = gPlayers[p->identityBits.partnerIndex].identityBits.character;
    widthSum = kStageResultsNameWidths[charPlayer];
    widthSum += kStageResultsNameWidths[charPartner];
    namesWidth = widthSum + 0x10;
    levelTimer = (s32)gStageData.stageClock;
    if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
        charPlayer = gPlayers[PLAYER_SLOT_A].identityBits.character;
        charPartner = gPlayers[PLAYER_SLOT_B].identityBits.character;
    }
    matchingZero = 0;
    strc->reserved16 = namesWidth;
    charDup = charPlayer;
    strc->slideStep = -kStageResultsNameWidths[charDup] - 8;
    strc->xLeftSlide = -8;
    strc->xRightSlide = 8;
    strc->timeDigitsX = 0xE6;

    s = &strc->sprFirstName;
    s->tiles = VramHeap_Acquire(kStageResultsNameAnims[charDup][2]);
    s->animId = kStageResultsNameAnims[strc->firstNameIndex][0];
    s->variant = kStageResultsNameAnims[strc->firstNameIndex][1];
    s->oamOrderBits = 0x80;
    s->frameFlags = matchingZero;
    s->scriptPos = matchingZero;
    s->x = strc->xValueSlide + strc->slideStep;
    s->y = strc->xLabelSlide - 8;
    s->qFrameTimer = matchingZero;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = matchingZero;
    s->hitboxSlots[0].index = -1;

    s = &strc->sprFirstLabel;
    s->tiles = VramHeap_Acquire(4U);
    s->animId = ANIMATION_MP_TXT_CHARS_AND_ACTS;
    s->variant = 5;
    s->oamOrderBits = 0x80;
    s->frameFlags = matchingZero;
    s->scriptPos = matchingZero;
    s->x = strc->xValueSlide + strc->xLeftSlide;
    s->y = strc->xLabelSlide - 8;
    s->qFrameTimer = matchingZero;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = matchingZero;
    s->hitboxSlots[0].index = -1;

    s = &strc->sprSecondName;
    s->tiles = VramHeap_Acquire(kStageResultsNameAnims[charPartner][2]);
    s->animId = kStageResultsNameAnims[strc->secondNameIndex][0];
    s->variant = kStageResultsNameAnims[strc->secondNameIndex][1];
    s->oamOrderBits = 0x80;
    s->frameFlags = matchingZero;
    s->scriptPos = matchingZero;
    s->x = strc->xValueSlide + strc->xRightSlide;
    s->y = strc->xLabelSlide - 8;
    s->qFrameTimer = matchingZero;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = matchingZero;
    s->hitboxSlots[0].index = -1;

    s = &strc->sprSecondLabel;
    s->tiles = VramHeap_Acquire(14);
    s->animId = ANIMATION_MP_TXT_CHARS_AND_ACTS;
    s->variant = 0xA;
    strc->labelOffsetX = 0x3A;
    s->oamOrderBits = 0x80;
    s->frameFlags = matchingZero;
    s->scriptPos = matchingZero;
    s->x = strc->xTitleSlide;
    s->y = 28;
    s->qFrameTimer = matchingZero;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = matchingZero;
    s->hitboxSlots[0].index = -1;

    s = &strc->sprTimeCaption;
    s->tiles = VramHeap_Acquire(12);
    s->animId = ANIMATION_MP_TXT_CHARS_AND_ACTS;
    s->variant = 0x17;
    s->oamOrderBits = 0x80;
    s->frameFlags = matchingZero;
    s->scriptPos = matchingZero;
    s->x = strc->xTitleSlide + strc->labelOffsetX;
    s->y = 0x1C;
    s->qFrameTimer = matchingZero;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = matchingZero;
    s->hitboxSlots[0].index = -1;

    s = &strc->sprTimeColon;
    s->tiles = VramHeap_Acquire(16);
    s->animId = ANIMATION_MP_TXT_CHARS_AND_ACTS;
    s->variant = 11;
    s->oamOrderBits = 0x80;
    s->frameFlags = matchingZero;
    s->scriptPos = matchingZero;
    s->x = 0x34;
    s->y = 0x34;
    s->qFrameTimer = matchingZero;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = matchingZero;
    s->hitboxSlots[0].index = -1;

    centiseconds = (u8)Mod(levelTimer, 60);
    seconds = (u16)Div(levelTimer, 60);
    minutes = (u8)Div((s32)seconds, 60);
    seconds = (seconds - (minutes * 60));
    timeDigits[0] = kTimerDigitsCentiseconds[centiseconds][1];
    timeDigits[1] = kTimerDigitsCentiseconds[centiseconds][0];
    timeDigits[2] = kTimerDigitsSeconds[seconds][1];
    timeDigits[3] = kTimerDigitsSeconds[seconds][0];
    timeDigits[4] = minutes;

    s = &strc->sprTimeDigits[0];
    s->tiles = VramHeap_Acquire(4U);
    s->animId = ANIMATION_MP_TXT_CHARS_AND_ACTS;
    s->variant = timeDigits[0] + 0xD;
    s->oamOrderBits = 0x80;
    s->frameFlags = matchingZero;
    s->scriptPos = matchingZero;
    s->x = strc->timeDigitsX + 0x54;
    s->y = 0x34;
    s->qFrameTimer = matchingZero;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = matchingZero;
    s->hitboxSlots[0].index = -1;

    s = &strc->sprTimeDigits[1];
    s->tiles = VramHeap_Acquire(4U);
    s->animId = ANIMATION_MP_TXT_CHARS_AND_ACTS;
    s->variant = timeDigits[1] + 0xD;
    s->oamOrderBits = 0x80;
    s->frameFlags = matchingZero;
    s->scriptPos = matchingZero;
    s->x = strc->timeDigitsX + 0x44;
    s->y = 0x34;
    s->qFrameTimer = matchingZero;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = matchingZero;
    s->hitboxSlots[0].index = -1;

    s = &strc->sprTimeDigits[2];
    s->tiles = VramHeap_Acquire(2U);
    s->animId = ANIMATION_MP_TXT_CHARS_AND_ACTS;
    s->variant = 0xC;
    s->oamOrderBits = 0x80;
    s->frameFlags = matchingZero;
    s->scriptPos = matchingZero;
    s->x = strc->timeDigitsX + 0x3A;
    s->y = 0x34;
    s->qFrameTimer = matchingZero;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = matchingZero;
    s->hitboxSlots[0].index = -1;

    s = &strc->sprTimeDigits[3];
    s->tiles = VramHeap_Acquire(4U);
    s->animId = ANIMATION_MP_TXT_CHARS_AND_ACTS;
    s->variant = timeDigits[2] + 0xD;
    s->oamOrderBits = 0x80;
    s->frameFlags = matchingZero;
    s->scriptPos = matchingZero;
    s->x = strc->timeDigitsX + 0x2A;
    s->y = 0x34;
    s->qFrameTimer = matchingZero;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = matchingZero;
    s->hitboxSlots[0].index = -1;

    s = &strc->sprTimeDigits[4];
    s->tiles = VramHeap_Acquire(4U);
    s->animId = ANIMATION_MP_TXT_CHARS_AND_ACTS;
    s->variant = timeDigits[3] + 0xD;
    s->oamOrderBits = 0x80;
    s->frameFlags = matchingZero;
    s->scriptPos = matchingZero;
    s->x = strc->timeDigitsX + 0x1A;
    s->y = 0x34;
    s->qFrameTimer = matchingZero;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = matchingZero;
    s->hitboxSlots[0].index = -1;

    s = &strc->sprTimeDigits[5];
    s->tiles = VramHeap_Acquire(2U);
    s->animId = ANIMATION_MP_TXT_CHARS_AND_ACTS;
    s->variant = 12;
    s->oamOrderBits = 0x80;
    s->frameFlags = matchingZero;
    s->scriptPos = matchingZero;
    s->x = strc->timeDigitsX + 0x10;
    s->y = 0x34;
    s->qFrameTimer = matchingZero;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = matchingZero;
    s->hitboxSlots[0].index = -1;

    s = &strc->sprTimeDigits[6];
    s->tiles = VramHeap_Acquire(4U);
    s->animId = ANIMATION_MP_TXT_CHARS_AND_ACTS;
    s->variant = timeDigits[4] + 0xD;
    s->oamOrderBits = 0x80;
    s->frameFlags = matchingZero;
    s->scriptPos = matchingZero;
    s->x = strc->timeDigitsX;
    s->y = 52;
    s->qFrameTimer = matchingZero;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = matchingZero;
    s->hitboxSlots[0].index = -1;

    {
#ifndef APPLY_ORIGINAL_BUGFIXES
        u8 level = ACTIVE_LEVEL_ID;
#else
        // While we don't have > 255 levels,
        // currentIndex is u16 in gStageData, so we should account for that.
        // TODO: Declare a type for map IDs?
        u16 level = ACTIVE_LEVEL_ID;
#endif
        if ((u32)levelTimer <= kGameMedalTimeThresholds[level][0]) {
            act = matchingZero;
        } else if ((u32)levelTimer <= kGameMedalTimeThresholds[level][1]) {
            act = 1;
        } else {
            act = 2;
        }
    }

    s = &strc->sprBonusBadge;
    s->tiles = VramHeap_Acquire(kStageResultsMedalAnims[act][2]);
    s->animId = kStageResultsMedalAnims[act][0];
    s->variant = kStageResultsMedalAnims[act][1];
    s->oamOrderBits = 0x80;
    s->frameFlags = 0;
    s->scriptPos = 0;
    s->x = DISPLAY_CENTER_X;
    s->y = -0x10;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x40;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;

    s = &strc->sprBonusValue;
    s->tiles = VramHeap_Acquire(6U);
    s->animId = 948;
    s->variant = 8;
    s->oamOrderBits = 0x80;
    s->frameFlags = 0x40000;
    s->scriptPos = 0;
    s->x = DISPLAY_CENTER_X;
    s->y = -16;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
}

void BossClearTally_DrawNames()
{
    BossClearTally *strc = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s;

    s = &strc->sprFirstName;
    s->x = strc->xValueSlide + strc->slideStep;
    s->y = strc->xLabelSlide - 8;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    s = &strc->sprFirstLabel;
    s->x = strc->xValueSlide + strc->xLeftSlide;
    s->y = strc->xLabelSlide - 8;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    s = &strc->sprSecondName;
    s->x = strc->xValueSlide + strc->xRightSlide;
    s->y = strc->xLabelSlide - 8;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void StageResults_TaskWaitFade(void)
{
    StageResults *strc = TASK_PAYLOAD(gRunningTask);

    if (ScreenFade_Advance(&strc->screenFader) != FADE_STATE_ACTIVE) {
        strc->winMinX = 0;
        strc->winMinY = 0;
        strc->winMaxX = DISPLAY_WIDTH;
        strc->winMaxY = DISPLAY_HEIGHT;
        gDisplayControl |= DISPCNT_WIN1_ON;
        gDisplayControl &= ~DISPCNT_WIN0_ON;
        gWindowRegs[4] = 0;
        gWindowRegs[5] = 0x1F;
        gWindowRegs[1] = WIN_RANGE(strc->winMinX, strc->winMaxX);
        gWindowRegs[3] = WIN_RANGE(strc->winMinY, strc->winMaxY);
        gRunningTask->entryFn = StageResults_TaskOpenWindow;
    }
}

void StageResults_TaskOpenWindow(void)
{
    StageResults *strc = TASK_PAYLOAD(gRunningTask);

    strc->winMinY += 4;
    strc->winMaxY -= 4;
    gWindowRegs[1] = WIN_RANGE(strc->winMinX, strc->winMaxX);
    gWindowRegs[3] = WIN_RANGE(strc->winMinY, strc->winMaxY);

    if (strc->winMinY >= 68) {
        gWindowRegs[4] = 0x3000;
        gWindowRegs[5] = 0x1F;
        gBlendRegs.ctrlBits = 0;
        gBlendRegs.alphaWeights = 0;
        gBlendRegs.fadeAmount = 0;
        strc->waitFrames = 0;
        gRunningTask->entryFn = StageResults_TaskSlideNames;
    }
}

void StageResults_TaskSlideNames(void)
{
    StageResults *strc = TASK_PAYLOAD(gRunningTask);

    if (strc->namesX > 120) {
        strc->namesX -= 12;
    } else {
        strc->namesX = 120;
    }

    StageResults_DrawNames();

    if (++strc->waitFrames >= 60) {
        strc->waitFrames = 0;
        gRunningTask->entryFn = StageResults_TaskMoveNamesUp;
    }
}

void StageResults_TaskMoveNamesUp(void)
{
    StageResults *strc = TASK_PAYLOAD(gRunningTask);

    strc->winMinY -= 2;
    strc->winMaxY -= 2;
    strc->namesY -= 2;

    gWindowRegs[1] = WIN_RANGE(strc->winMinX, strc->winMaxX);
    gWindowRegs[3] = WIN_RANGE(strc->winMinY, strc->winMaxY);

    StageResults_DrawNames();

    if (strc->winMinY < 25) {
        strc->namesX += strc->slideStep;
        strc->xRightSlide -= strc->slideStep;
        strc->xLeftSlide -= strc->slideStep;
        strc->slideStep = 0;
        gRunningTask->entryFn = StageResults_TaskSettleNames;
    }
}

void StageResults_TaskSettleNames(void)
{
    StageResults *strc = TASK_PAYLOAD(gRunningTask);

    if (strc->namesX > 8) {
        strc->namesX -= 8;
    } else {
        strc->namesX = 8;
    }

    StageResults_DrawNames();

    if (++strc->waitFrames >= 30) {
        strc->waitFrames = 0;
        gRunningTask->entryFn = StageResults_TaskSlideHeader;
    }
}

void StageResults_TaskSlideHeader(void)
{
    StageResults *strc = TASK_PAYLOAD(gRunningTask);

    if (strc->xTitleSlide > 130) {
        strc->xTitleSlide -= 12;
    } else {
        strc->xTitleSlide = 130;
    }

    StageResults_DrawNames();
    StageResults_DrawHeader();

    if (++strc->waitFrames >= 30) {
        strc->waitFrames = 0;
        gRunningTask->entryFn = StageResults_TaskSlideTime;
    }
}

void StageResults_TaskSlideTime(void)
{
    StageResults *strc = TASK_PAYLOAD(gRunningTask);

    if (strc->timeDigitsX > 132) {
        strc->timeDigitsX -= 8;
    } else {
        strc->timeDigitsX = 132;
        StageResults_DrawTimeLabel();
    }

    StageResults_DrawNames();
    StageResults_DrawHeader();
    StageResults_DrawTimeDigits();

    if (++strc->waitFrames >= 30) {
        strc->waitFrames = 0;
        m4aSongNumStart(SFX_GOAL_RING_RESULT);
        gRunningTask->entryFn = StageResults_TaskDropMedal;
    }
}

void StageResults_TaskDropMedal(void)
{
    StageResults *strc = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &strc->sprMedalPrimary;

    if (s->y < 80) {
        s->y += 2;

        s = &strc->sprMedalSecondary;
        s->y += 2;
    } else {
        if (s->playbackRate > 0x10U) {
            s->y = 80;
            s->playbackRate -= 2;

            s = &strc->sprMedalSecondary;
            s->y = 80;
        } else {
            s->y = 80;
            s->playbackRate = 0x10;

            s = &strc->sprMedalSecondary;
            s->y = 80;

            gRunningTask->entryFn = StageResults_TaskHold;
        }
    }
    StageResults_DrawNames();
    StageResults_DrawHeader();
    StageResults_DrawTimeDigits();
    StageResults_DrawTimeLabel();
    StageResults_DrawMedal();
    StageResults_DrawTimeRank();
}

void StageResults_TaskCloseWindow(void)
{
    StageResults *strc = TASK_PAYLOAD(gRunningTask);

    strc->winMinY += 4;
    strc->winMaxY -= 4;
    gWindowRegs[1] = WIN_RANGE(strc->winMinX, strc->winMaxX);
    gWindowRegs[3] = WIN_RANGE(strc->winMinY, strc->winMaxY);

    if ((u32)strc->winMinY >= (u32)strc->winMaxY) {
        gWindowRegs[4] = 0x10;
        gWindowRegs[5] = 0x1F;
        gBlendRegs.ctrlBits = 0;
        gBlendRegs.alphaWeights = 0;
        gBlendRegs.fadeAmount = 0;
        strc->waitFrames = 0;
        strc->screenFader.windowId = 0;
        strc->screenFader.flags = 1;
        strc->screenFader.level = 0;
        strc->screenFader.speed = 0x200;
        strc->screenFader.blendCtrlValue = 0xBF;
        strc->screenFader.blendAlphaValue = 0;
        gRunningTask->entryFn = StageResults_TaskWaitFadeOut;
    }
}

// TODO: Fake-match!
void StageResults_TaskExit(void)
{
    u32 extraBossUnlocked;

    gRunningTask->entryFn = StageResults_TaskWaitFadeOut;
    if (ACTIVE_PLAY_MODE == GAME_MODE_MP_MULTI_PACK) {
        VsMatchup_Create(1);
    } else if (ACTIVE_PLAY_MODE == PLAY_MODE_TIME_TRIAL) {
        Game_RecordTimeAttackResult(gStageData.mapId);
        StageController_DestroyPlayersAndCamera();

        TASKS_DESTROY_EVERY();
        BG_UPDATE_QUEUE_STALL();
        gBgSpriteListCount = 0;
        VRAM_COPY_QUEUE_STALL();

        MainMenu_Create(0, 2U);
    } else if (ACTIVE_PLAY_MODE == PLAY_MODE_BOSS_TIME_TRIAL) {
        Game_RecordTimeAttackResult(gStageData.mapId);
        StageController_DestroyPlayersAndCamera();

        TASKS_DESTROY_EVERY();
        BG_UPDATE_QUEUE_STALL();
        gBgSpriteListCount = 0;
        VRAM_COPY_QUEUE_STALL();

        MainMenu_Create(0, 3U);
    } else {
        Game_RecordStageClear(gStageData.mapId);

        if (gStageData.mapId == 72) {
            TASKS_DESTROY_EVERY();
            BG_UPDATE_QUEUE_STALL();
            gBgSpriteListCount = 0;
            VRAM_COPY_QUEUE_STALL();

            CreditsScrollBg_Create(0);
        } else if (gStageData.mapId == 71) {
#ifndef NON_MATCHING
            // NOTE: This has to be declared here to match,
            //       because var_r4 gets set afterwards...
            //       But you cannot use the variable directly to match as it is.
            u8 isSonic = gPlayers[PLAYER_SLOT_A].identityBits.character == CHARACTER_SONIC;
#endif
            extraBossUnlocked = 0;
            if ((gPlayers[PLAYER_SLOT_A].identityBits.character == CHARACTER_SONIC) && (ACTIVE_SAVE_PTR->emeraldMask == EMERALD_FOUND_MASK_FULL)
                && (ACTIVE_SAVE_PTR->characterUnlockMask == PLAYABLE_SET_FULL)) {
                if (!(ACTIVE_SAVE_PTR->progressFlags & 0x10)) {
                    extraBossUnlocked = 0;
                } else {
                    extraBossUnlocked = 1;
                }
            }
            if (extraBossUnlocked != 0) {
                StageController_DestroyPlayersAndCamera();

                TASKS_DESTROY_EVERY();
                BG_UPDATE_QUEUE_STALL();
                gBgSpriteListCount = 0;
                VRAM_COPY_QUEUE_STALL();

                gStageData.extraZoneIntroShown = 0;
                StageEntry_WarpToLevel(LEVEL_ID_EXTRA_STAGE, 0);
            } else {
                StageController_DestroyPlayersAndCamera();

                TASKS_DESTROY_EVERY();
                BG_UPDATE_QUEUE_STALL();
                gBgSpriteListCount = 0;
                VRAM_COPY_QUEUE_STALL();

                CreditsPreCutscene_Create(0);
            }
        } else if ((gPlayers[PLAYER_SLOT_A].identityBits.character == CHARACTER_SONIC)
                   && (((gStageData.mapId == LEVEL_ID_OF(ZONE_INDEX_1, ACT_SLOT_STAGE_3))
                        && !(ACTIVE_SAVE_PTR->characterUnlockMask & PLAYABLE_BIT(CHARACTER_KNUCKLES)))
                       || ((gStageData.mapId == LEVEL_ID_OF(ZONE_INDEX_3, ACT_SLOT_STAGE_3))
                           && !(ACTIVE_SAVE_PTR->characterUnlockMask & PLAYABLE_BIT(CHARACTER_AMY)))
                       || ((gStageData.mapId == LEVEL_ID_OF(ZONE_INDEX_5, ACT_SLOT_STAGE_3))
                           && !(ACTIVE_SAVE_PTR->characterUnlockMask & PLAYABLE_BIT(CHARACTER_CREAM))))) {
            CharUnlock_Create();
            Tasks_Kill(gRunningTask);
        } else {
            StageController_DestroyPlayersAndCamera();

            TASKS_DESTROY_EVERY();
            BG_UPDATE_QUEUE_STALL();
            gBgSpriteListCount = 0;
            VRAM_COPY_QUEUE_STALL();

            StageEntry_WarpToLevel(LEVEL_ID_OF(gStageData.zone, ACT_SLOT_HUB_AREA), gStageData.act - 2);
        }
    }
}

void StageResults_InitSprites(StageResults *strc)
{
    u8 timeDigits[5];
    u32 charPlayer, charPartner;
    u32 levelTimer;
    PlayerActor *p;
    SpriteInstance *s;
    u16 seconds;
    u8 act;
    u8 minutes;
    u16 namesWidth;
    u8 centiseconds;
    u8 rank;
    s32 widthSum;

    p = &gPlayers[gStageData.playerIndex];
    charPlayer = p->identityBits.character;
    charPartner = gPlayers[p->identityBits.partnerIndex].identityBits.character;
    widthSum = kStageResultsNameWidths[charPlayer];
    widthSum += kStageResultsNameWidths[charPartner];
    namesWidth = widthSum + 0x10;
    levelTimer = gStageData.stageClock;

    if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
        charPlayer = gPlayers[PLAYER_SLOT_A].identityBits.character;
        charPartner = gPlayers[PLAYER_SLOT_B].identityBits.character;
    }
    strc->reserved29E = namesWidth;
    strc->slideStep = -kStageResultsNameWidths[charPlayer] - 8;
    strc->xLeftSlide = -8;
    strc->xRightSlide = 8;
    strc->timeDigitsX = 0xE6;

    s = &strc->sprHeaderParts[0];
    s->tiles = VramHeap_Acquire(kStageResultsNameAnims[charPlayer][2]);
    s->animId = kStageResultsNameAnims[charPlayer][0];
    s->variant = kStageResultsNameAnims[charPlayer][1];
    s->oamOrderBits = 0x80;
    s->frameFlags = 0;
    s->scriptPos = 0;
    s->x = strc->namesX + strc->slideStep;
    s->y = strc->namesY - 8;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;

    s = &strc->sprHeaderParts[1];
    s->tiles = VramHeap_Acquire(4U);
    s->animId = ANIMATION_MP_TXT_CHARS_AND_ACTS;
    s->variant = 5;
    s->oamOrderBits = 0x80;
    s->frameFlags = 0;
    s->scriptPos = 0;
    s->x = strc->namesX + strc->xLeftSlide;
    s->y = strc->namesY - 8;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    if (gStageData.zone == 8) {
        charPartner = 5;
    }
    s = &strc->sprHeaderParts[2];
    s->tiles = VramHeap_Acquire(kStageResultsNameAnims[charPartner][2]);
    s->animId = kStageResultsNameAnims[charPartner][0];
    s->variant = kStageResultsNameAnims[charPartner][1];
    s->oamOrderBits = 0x80;
    s->frameFlags = 0;
    s->scriptPos = 0;
    s->x = strc->namesX + strc->xRightSlide;
    s->y = strc->namesY - 8;
    s->qFrameTimer = 0;
    s->lastVariantId |= ~0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;

    s = &strc->sprNamePair[0];
    s->tiles = VramHeap_Acquire(0xEU);
    s->animId = ANIMATION_MP_TXT_CHARS_AND_ACTS;
    if (gStageData.zone == 7) {
        s->variant = 9;
        strc->labelOffsetX = 0x3A;
    } else if (gStageData.zone == 8) {
        s->variant = 0x19;
        strc->labelOffsetX = 0x39;
    } else if (gStageData.act == 3 || gStageData.act == 4 || gStageData.act == 5 || gStageData.act == 6) {
        s->variant = gStageData.act + 3;
        strc->labelOffsetX = 0x32;
    } else {
        s->variant = 10;
        strc->labelOffsetX = 0x3A;
    }
    s->oamOrderBits = 0x80;
    s->frameFlags = 0;
    s->scriptPos = 0;
    s->x = (s16)strc->xTitleSlide;
    s->y = 28;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s = &strc->sprNamePair[1];
    s->tiles = VramHeap_Acquire(0xCU);
    s->animId = ANIMATION_MP_TXT_CHARS_AND_ACTS;
    s->variant = 0x17;
    s->oamOrderBits = 0x80;
    s->frameFlags = 0;
    s->scriptPos = 0;
    s->x = strc->xTitleSlide + strc->labelOffsetX;
    s->y = 0x1C;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;

    s = &strc->sprTimeCaption;
    s->tiles = VramHeap_Acquire(0x10U);
    s->animId = ANIMATION_MP_TXT_CHARS_AND_ACTS;
    s->variant = 0xB;
    s->oamOrderBits = 0x80;
    s->frameFlags = 0;
    s->scriptPos = 0;
    s->x = 0x34;
    s->y = 0x34;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;

    centiseconds = (u8)Mod(levelTimer, 60);
    seconds = (u16)Div(levelTimer, 60);
    minutes = (u8)Div((s32)seconds, 60);
    seconds = (seconds - (minutes * 60));
    timeDigits[0] = kTimerDigitsCentiseconds[centiseconds][1];
    timeDigits[1] = kTimerDigitsCentiseconds[centiseconds][0];
    timeDigits[2] = kTimerDigitsSeconds[seconds][1];
    timeDigits[3] = kTimerDigitsSeconds[seconds][0];
    timeDigits[4] = minutes;

    s = &strc->sprTimeDigits[0];
    s->tiles = VramHeap_Acquire(4U);
    s->animId = ANIMATION_MP_TXT_CHARS_AND_ACTS;
    s->variant = timeDigits[0] + 0xD;
    s->oamOrderBits = 0x80;
    s->frameFlags = 0;
    s->scriptPos = 0;
    s->x = strc->timeDigitsX + 0x54;
    s->y = 0x34;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;

    s = &strc->sprTimeDigits[1];
    s->tiles = VramHeap_Acquire(4U);
    s->animId = ANIMATION_MP_TXT_CHARS_AND_ACTS;
    s->variant = timeDigits[1] + 0xD;
    s->oamOrderBits = 0x80;
    s->frameFlags = 0;
    s->scriptPos = 0;
    s->x = strc->timeDigitsX + 0x44;
    s->y = 0x34;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;

    s = &strc->sprTimeDigits[2];
    s->tiles = VramHeap_Acquire(2U);
    s->animId = ANIMATION_MP_TXT_CHARS_AND_ACTS;
    s->variant = 0xC;
    s->oamOrderBits = 0x80;
    s->frameFlags = 0;
    s->scriptPos = 0;
    s->x = strc->timeDigitsX + 0x3A;
    s->y = 0x34;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;

    s = &strc->sprTimeDigits[3];
    s->tiles = VramHeap_Acquire(4U);
    s->animId = ANIMATION_MP_TXT_CHARS_AND_ACTS;
    s->variant = timeDigits[2] + 0xD;
    s->oamOrderBits = 0x80;
    s->frameFlags = 0;
    s->scriptPos = 0;
    s->x = strc->timeDigitsX + 0x2A;
    s->y = 0x34;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;

    s = &strc->sprTimeDigits[4];
    s->tiles = VramHeap_Acquire(4U);
    s->animId = ANIMATION_MP_TXT_CHARS_AND_ACTS;
    s->variant = timeDigits[3] + 0xD;
    s->oamOrderBits = 0x80;
    s->frameFlags = 0;
    s->scriptPos = 0;
    s->x = strc->timeDigitsX + 0x1A;
    s->y = 0x34;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;

    s = &strc->sprTimeDigits[5];
    s->tiles = VramHeap_Acquire(2U);
    s->animId = ANIMATION_MP_TXT_CHARS_AND_ACTS;
    s->variant = 0xC;
    s->oamOrderBits = 0x80;
    s->frameFlags = 0;
    s->scriptPos = 0;
    s->x = strc->timeDigitsX + 0x10;
    s->y = 0x34;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;

    s = &strc->sprTimeDigits[6];
    s->tiles = VramHeap_Acquire(4U);
    s->animId = ANIMATION_MP_TXT_CHARS_AND_ACTS;
    s->variant = timeDigits[4] + 0xD;
    s->oamOrderBits = 0x80;
    s->frameFlags = 0;
    s->scriptPos = 0;
    s->x = (s16)strc->timeDigitsX;
    s->y = 0x34;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;

    {
#ifndef APPLY_ORIGINAL_BUGFIXES
        u8 level = ACTIVE_LEVEL_ID;
#else
        // While we don't have > 255 levels,
        // currentIndex is u16 in gStageData, so we should account for that.
        // TODO: Declare a type for map IDs?
        u16 level = ACTIVE_LEVEL_ID;
#endif
        if ((u32)levelTimer <= kGameMedalTimeThresholds[level][0]) {
            act = 0;
        } else if ((u32)levelTimer <= kGameMedalTimeThresholds[level][1]) {
            act = 1;
        } else {
            act = 2;
        }
        if (gStageData.hadTimeOver != 0) {
            act = 2;
        }
    }

    s = &strc->sprMedalPrimary;
    s->tiles = VramHeap_Acquire(kStageResultsMedalAnims[act][2]);
    s->animId = kStageResultsMedalAnims[act][0];
    s->variant = kStageResultsMedalAnims[act][1];
    s->oamOrderBits = 0x80;
    s->frameFlags = 0;
    s->scriptPos = 0;
    s->x = DISPLAY_CENTER_X;
    s->y = -16;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x40;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;

    s = &strc->sprMedalSecondary;
    s->tiles = VramHeap_Acquire(6U);
    s->animId = 0x3B4;
    s->variant = 8;
    s->oamOrderBits = 0x80;
    s->frameFlags = 0x40000;
    s->scriptPos = 0;
    s->x = DISPLAY_CENTER_X;
    s->y = -16;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;

    if (ACTIVE_PLAY_MODE == PLAY_MODE_TIME_TRIAL || ACTIVE_PLAY_MODE == PLAY_MODE_BOSS_TIME_TRIAL) {
        u8 zone = gStageData.zone;
        u8 act = gStageData.act;
        if (act == 7) {
            act = 3;
        } else {
            act = (u8)(act - 3);
        }

        for (rank = 0; rank < 5; rank++) {
            if (ACTIVE_SAVE_PTR->bestTimes.entries[zone][act][rank].time > levelTimer) {
                break;
            }
        }
        s = &strc->sprFooter;
        s->tiles = VramHeap_Acquire(8U);
        s->animId = ANIMATION_TIME_RECORD_RANKS;
        s->variant = rank;
        s->oamOrderBits = 0x40;
        s->frameFlags = 0;
        s->scriptPos = 0;
        s->x = 0x68;
        s->y = 0x5A;
        s->qFrameTimer = 0;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;
    }
}

void StageResults_DrawNames(void)
{
    StageResults *strc = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &strc->sprHeaderParts[0];

    s->x = strc->namesX + strc->slideStep;
    s->y = strc->namesY - 8;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    s = &strc->sprHeaderParts[1];
    s->x = strc->namesX + strc->xLeftSlide;
    s->y = strc->namesY - 8;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    s = &strc->sprHeaderParts[2];
    s->x = strc->namesX + strc->xRightSlide;
    s->y = strc->namesY - 8;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void StageResults_DrawTimeDigits(void)
{
    StageResults *strc = TASK_PAYLOAD(gRunningTask);
    u8 digitOffsets[7] = { 84, 68, 58, 42, 26, 16, 0 };
    s16 i;

    for (i = 0; i < 7; i++) {
        SpriteInstance *s = &strc->sprTimeDigits[i];
        s->x = strc->timeDigitsX + digitOffsets[i];
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void SpecialStageEntry_TaskEnter(void)
{
    SpecialStageEntryData *strc = TASK_PAYLOAD(gRunningTask);
    ScreenFadeState *fade = &strc->screenFader;

    if (strc->fadeDone == 0) {
        if (ScreenFade_Advance(fade) != FADE_STATE_ACTIVE) {
            strc->fadeDone = 1;
        }
    } else {
        SaveGame_WriteIfChanged();
        StageController_DestroyPlayersAndCamera();

        TASKS_DESTROY_EVERY();
        BG_UPDATE_QUEUE_STALL();
        gBgSpriteListCount = 0;
        VRAM_COPY_QUEUE_STALL();

        gStageData.specialStageFromMenu = 0;
        {
            PlayerActor *players = gPlayers;
            PlayerActor *p = &players[gStageData.playerIndex];
            SpecialStage_Create(p->identityBits.character, gStageData.zone, ACTIVE_SAVE_PTR->emeraldMask);
        }
    }
}

void VsOutcomeText_InitSprites(VsOutcomeTextData *strc)
{
    s32 textIndex;
    s32 unused1;
    s32 medalIndex;
    SpriteInstance *s;
    u8 language = gStageData.language;

    medalIndex = strc->medalIndex;
    textIndex = strc->textIndex;

    s = &strc->s;
    s->tiles = VramHeap_Acquire(TILELOAD2_RAW_COUNT(kVsOutcomeTextAnims[language][textIndex]));
    s->animId = TILELOAD2_RAW_ANIM(kVsOutcomeTextAnims[language][textIndex]);
    s->variant = TILELOAD2_RAW_VARIANT(kVsOutcomeTextAnims[language][textIndex]);
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(2);
    s->frameFlags = 0;
    s->scriptPos = 0;
    s->x = DISPLAY_CENTER_X;
    s->y = DISPLAY_CENTER_Y;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;

    s = &strc->sprMedal;
    s->tiles = VramHeap_Acquire(TILELOAD2_RAW_COUNT(kStageResultsMedalAnims[medalIndex]));
    s->animId = TILELOAD2_RAW_ANIM(kStageResultsMedalAnims[medalIndex]);
    s->variant = TILELOAD2_RAW_VARIANT(kStageResultsMedalAnims[medalIndex]);
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(2);
    s->frameFlags = 0;
    s->scriptPos = 0;
    s->x = DISPLAY_CENTER_X;
    s->y = DISPLAY_CENTER_Y - 40;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
}

void CharUnlock_Create(void)
{
    struct TaskNode *t;
    CharUnlockData *strc;
    PlayerActor *p;

    if (gStageData.zone == ZONE_INDEX_1) {
        t = Tasks_Spawn(CharUnlock_TaskZone2Fade, sizeof(CharUnlockData), 0x100, 0, NULL);
        CharUnlock_PlaceZone2();
        SaveGame_UnlockCharacters(8);
    } else if (gStageData.zone == ZONE_INDEX_3) {
        t = Tasks_Spawn(CharUnlock_TaskZone4, sizeof(CharUnlockData), 0x100, 0, NULL);
        CharUnlock_PlaceZone4();
        SaveGame_UnlockCharacters(16);
    } else if (gStageData.zone == ZONE_INDEX_5) {
        t = Tasks_Spawn(CharUnlock_TaskZone6, sizeof(CharUnlockData), 0x100, 0, NULL);
        CharUnlock_PlaceZone6();
        SaveGame_UnlockCharacters(2);
    } else {
        return;
    }

    strc = TASK_PAYLOAD(t);
    strc->framesLeft = 0x78;
    strc->screenFader.windowId = 1;
    strc->screenFader.flags = 2;
    strc->screenFader.level = 0;
    strc->screenFader.speed = Q(4);
    strc->screenFader.blendCtrlValue = 0xBF;
    strc->screenFader.blendAlphaValue = 0;

    if (gStageData.taskStageUi != NULL) {
        Tasks_Kill(gStageData.taskStageUi);
        gStageData.taskStageUi = NULL;
    }

    gStageData.stageState = STAGE_STATE_CUTSCENE;

    p = &gPlayers[PLAYER_SLOT_A];
    if (p->identityBits.character == CHARACTER_CREAM) {
        Cheese_RequestAction(0, p);
    }

    p = &gPlayers[PLAYER_SLOT_B];
    if (p->identityBits.character == CHARACTER_CREAM) {
        Cheese_RequestAction(0, p);
    }
}

void ExtraClear_Create(void)
{
    StageController_DestroyPlayersAndCamera();

    TASKS_DESTROY_EVERY();
    BG_UPDATE_QUEUE_STALL();
    gBgSpriteListCount = 0;
    VRAM_COPY_QUEUE_STALL();

    Tasks_Spawn(ExtraClear_TaskStartResults, 0U, 0x100U, 0U, NULL);
    gStageData.stageState = STAGE_STATE_RESULTS;
}

void VsOutcomeText_Create(u16 medalIndex, u16 textIndex, u16 showMedal)
{
    VsOutcomeTextData *strc;

    strc = TASK_PAYLOAD(Tasks_Spawn(VsOutcomeText_TaskDisplay, sizeof(VsOutcomeTextData), 0x100U, 0U, VsOutcomeText_OnDestroy));
    strc->reserved5C = 0;
    strc->medalIndex = (s8)medalIndex;
    strc->textIndex = (s8)textIndex;
    strc->showMedal = (s8)showMedal;
    VsOutcomeText_InitSprites(strc);
    MusManager_StopAndSuspend();
    m4aSongNumStart(BGM_VS_BGM_4);
}

void VsOutcomeText_OnDestroy(TaskNode *t)
{
    VsOutcomeTextData *banner;

    banner = TASK_PAYLOAD(t);
    VramHeap_Release(banner->s.tiles);
    VramHeap_Release(banner->sprMedal.tiles);
}

void RingWarp_Create(u16 levelId)
{
    RingWarpData *strc;

    strc = TASK_PAYLOAD(Tasks_Spawn(RingWarp_TaskFadeOut, sizeof(RingWarpData), 0x100U, 0U, NULL));
    strc->levelId = levelId;
    strc->screenFader.windowId = 0;
    strc->screenFader.flags = 1;
    strc->screenFader.level = 0;
    strc->screenFader.speed = Q(4);
    strc->screenFader.blendCtrlValue = 0xBF;
    strc->screenFader.blendAlphaValue = 0;
}

void RingWarp_CreateFactory(void)
{
    ScreenFadeState *fade;

    fade = TASK_PAYLOAD(Tasks_Spawn(RingWarp_TaskFactoryFadeOut, sizeof(ScreenFadeState), 0x100U, 0U, NULL));
    fade->windowId = 0;
    fade->flags = 1;
    fade->level = 0;
    fade->speed = Q(4);
    fade->blendCtrlValue = 0xBF;
    fade->blendAlphaValue = 0;
}

bool32 ExtraBoss_MeetsEnableConditions(void)
{
    if ((gPlayers->identityBits.character == CHARACTER_SONIC) && (ACTIVE_SAVE_PTR->emeraldMask == EMERALD_FOUND_MASK_FULL)
        && (ACTIVE_SAVE_PTR->characterUnlockMask == PLAYABLE_SET_FULL) && (ACTIVE_SAVE_PTR->progressFlags & 0x10)) {
        return TRUE;
    }

    return FALSE;
}

void ActClearTally_ApplyWindowRange(void)
{
    ActClearTallyWindow *strc = TASK_PAYLOAD(gRunningTask);
    gWindowRegs[WINREG_WIN0H] = WIN_RANGE(strc->winMinX, strc->winMaxX);
    gWindowRegs[WINREG_WIN0V] = WIN_RANGE(strc->winMinY, strc->winMaxY);
}

void BossClearTally_TaskSlideNames(void)
{
    BossClearTally *strc = TASK_PAYLOAD(gRunningTask);

    if (strc->xValueSlide > 120) {
        strc->xValueSlide -= 12;
    } else {
        strc->xValueSlide = 120;
    }

    BossClearTally_DrawNames();

    if ((u16)++strc->waitFrames >= 60) {
        strc->waitFrames = 0;
        gRunningTask->entryFn = BossClearTally_TaskMoveNamesUp;
    }
}

void BossClearTally_TaskSettleNames(void)
{
    BossClearTally *strc = TASK_PAYLOAD(gRunningTask);

    if (strc->xValueSlide > 8) {
        strc->xValueSlide -= 8;
    } else {
        strc->xValueSlide = 8;
    }

    BossClearTally_DrawNames();

    if ((u16)++strc->waitFrames >= 30) {
        strc->waitFrames = 0;
        gRunningTask->entryFn = BossClearTally_TaskSlideHeader;
    }
}

void BossClearTally_TaskSlideHeader(void)
{
    BossClearTally *strc = TASK_PAYLOAD(gRunningTask);

    if (strc->xTitleSlide > 130) {
        strc->xTitleSlide -= 12;
    } else {
        strc->xTitleSlide = 130;
    }

    BossClearTally_DrawNames();
    BossClearTally_DrawHeader();

    if ((u16)++strc->waitFrames >= 30) {
        strc->waitFrames = 0;
        gRunningTask->entryFn = BossClearTally_TaskSlideTime;
    }
}

void BossClearTally_TaskSlideTime(void)
{
    BossClearTally *strc = TASK_PAYLOAD(gRunningTask);

    if (strc->timeDigitsX > 132) {
        strc->timeDigitsX -= 8;
    } else {
        strc->timeDigitsX = 0x84;
        BossClearTally_DrawTimeLabel();
    }

    BossClearTally_DrawNames();
    BossClearTally_DrawHeader();
    BossClearTally_DrawTimeDigits();

    if ((u16)++strc->waitFrames >= 30) {
        strc->waitFrames = 0;
        gRunningTask->entryFn = BossClearTally_TaskHoldTime;
    }
}

void BossClearTally_TaskHoldTime(void)
{
    BossClearTally *strc = TASK_PAYLOAD(gRunningTask);
    BossClearTally_DrawNames();
    BossClearTally_DrawHeader();
    BossClearTally_DrawTimeDigits();
    BossClearTally_DrawTimeLabel();

    // TODO: This probably isn't a fade/brightness value...
    if ((u16)++strc->waitFrames >= 60) {
        strc->waitFrames = 0;
        m4aSongNumStart(SFX_GOAL_RING_RESULT);
        gRunningTask->entryFn = BossClearTally_TaskDropMedal;
    }
}

void BossClearTally_DrawHeader(void)
{
    BossClearTally *strc = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &strc->sprSecondLabel;

    s->x = strc->xTitleSlide;

    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    s = &strc->sprTimeCaption;
    s->x = strc->xTitleSlide + strc->labelOffsetX;

    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void BossClearTally_DrawTimeLabel(void)
{
    BossClearTally *strc = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &strc->sprTimeColon;

    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void BossClearTally_DrawTimeDigits(void)
{
    BossClearTally *strc = TASK_PAYLOAD(gRunningTask);
    u8 digitOffsets[7] = { 84, 68, 58, 42, 26, 16, 0 };
    s16 i;

    for (i = 0; i < (s32)ARRAY_COUNT(digitOffsets); i++) {
        SpriteInstance *s = &strc->sprTimeDigits[i];
        s->x = strc->timeDigitsX + digitOffsets[i];
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void BossClearTally_DrawMedal(void)
{
    BossClearTally *strc = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &strc->sprBonusBadge;

    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    s = &strc->sprBonusValue;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void StageResults_TaskHold(void)
{
    StageResults *strc = TASK_PAYLOAD(gRunningTask);

    StageResults_DrawNames();
    StageResults_DrawHeader();
    StageResults_DrawTimeDigits();
    StageResults_DrawTimeLabel();
    StageResults_DrawMedal();
    StageResults_DrawTimeRank();

    strc->waitFrames++;

    if (((gStageData.mapId != 72) && (strc->waitFrames < 120)) //
        || ((gStageData.mapId == 72) && (strc->waitFrames < 180))) {
        return;
    } else {
        gRunningTask->entryFn = StageResults_TaskCloseWindow;
    }
}

void StageResults_TaskWaitFadeOut(void)
{
    StageResults *strc = TASK_PAYLOAD(gRunningTask);
    ScreenFadeState *fade = &strc->screenFader;

    if (ScreenFade_Advance(fade) != FADE_STATE_ACTIVE) {
        gRunningTask->entryFn = StageResults_TaskExit;
    }
}

void StageResults_DrawHeader(void)
{
    StageResults *strc = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &strc->sprNamePair[0];

    s->x = strc->xTitleSlide;

    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    s = &strc->sprNamePair[1];
    s->x = strc->xTitleSlide + strc->labelOffsetX;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void StageResults_DrawTimeLabel(void)
{
    StageResults *strc = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &strc->sprTimeCaption;

    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void StageResults_DrawMedal(void)
{
    StageResults *strc = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &strc->sprMedalPrimary;

    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    s = &strc->sprMedalSecondary;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void StageResults_DrawTimeRank(void)
{
    StageResults *strc = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &strc->sprFooter;

    if (ACTIVE_PLAY_MODE == PLAY_MODE_TIME_TRIAL || ACTIVE_PLAY_MODE == PLAY_MODE_BOSS_TIME_TRIAL) {
        if (s->variant < 5) {
            SpriteAnim_Step(s);
            SpriteDraw_Emit(s);
        }
    }
}

void VsOutcomeText_TaskDisplay(void)
{
    VsOutcomeTextData *strc = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &strc->s;

    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    if (strc->showMedal) {
        s = &strc->sprMedal;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void CharUnlock_PlaceZone2(void)
{
    PlayerActor *p = &gPlayers[PLAYER_SLOT_A];
    PlayerActor *partner = PLAYER_FROM_SLOT_B(PLAYER_SLOT_B);

    p->identityBits.animState = PAS_IDLE;
    p->qWorldX = Q(7296);
    p->qWorldY = Q(1714);
    p->moveState &= ~(MOVE_FLAG_OBJECT_CONTROLLED | MOVE_FLAG_GRAVITY_FLIPPED | MOVE_FLAG_FACING_LEFT);

    partner->identityBits.animState = PAS_IDLE;
    partner->qWorldX = Q(7296) - Q(32);
    partner->qWorldY = Q(1714);
    partner->moveState &= ~(MOVE_FLAG_OBJECT_CONTROLLED | MOVE_FLAG_GRAVITY_FLIPPED | MOVE_FLAG_FACING_LEFT);

    gCameraState.targetX = gCameraState.x = 7216;
    gCameraState.targetY = gCameraState.y = 1604;
}

void CharUnlock_TaskZone2Fade(void)
{
    CharUnlockData *strc = TASK_PAYLOAD(gRunningTask);
    ScreenFadeState *fade = &strc->screenFader;

    if (ScreenFade_Advance(fade) != FADE_STATE_ACTIVE) {
        if (--strc->framesLeft == 0) {
            strc->framesLeft = 600;
            NewGameOpeningArrivalA_Create();
            gRunningTask->entryFn = CharUnlock_TaskZone2Wait;
        }
    }
}

void CharUnlock_TaskZone2Wait(void)
{
    CharUnlockData *strc = TASK_PAYLOAD(gRunningTask);
    strc->framesLeft--;
}

// TODO: Unused?
void CharUnlock_BeginExitFade(void)
{
    ScreenFadeState *fade = TASK_PAYLOAD(gRunningTask);
    fade->windowId = 1;
    fade->flags = 1;
    fade->level = 0;
    fade->speed = Q(4);
    fade->blendCtrlValue = 0xBF;
    fade->blendAlphaValue = 0;
    gRunningTask->entryFn = CharUnlock_TaskExitFade;
}

void CharUnlock_TaskExitFade(void)
{
    ScreenFadeState *fade = TASK_PAYLOAD(gRunningTask);
    if (ScreenFade_Advance(fade) != FADE_STATE_ACTIVE) {
        StageController_DestroyPlayersAndCamera();

        TASKS_DESTROY_EVERY();
        BG_UPDATE_QUEUE_STALL();
        gBgSpriteListCount = 0;
        VRAM_COPY_QUEUE_STALL();

        StageEntry_WarpToLevel(LEVEL_ID_OF(gStageData.zone, ACT_SLOT_HUB_AREA), gStageData.act - 2);
    }
}

void CharUnlock_PlaceZone4(void)
{
    PlayerActor *p = &gPlayers[PLAYER_SLOT_A];
    PlayerActor *partner = PLAYER_FROM_SLOT_B(PLAYER_SLOT_B);

    p->identityBits.animState = PAS_IDLE;
    p->qWorldX = Q(7968);
    p->qWorldY = Q(754);
    p->moveState &= ~(MOVE_FLAG_OBJECT_CONTROLLED | MOVE_FLAG_GRAVITY_FLIPPED | MOVE_FLAG_FACING_LEFT);

    partner->identityBits.animState = PAS_IDLE;
    partner->qWorldX = Q(7968) - Q(32);
    partner->qWorldY = Q(754);
    partner->moveState &= ~(MOVE_FLAG_OBJECT_CONTROLLED | MOVE_FLAG_GRAVITY_FLIPPED | MOVE_FLAG_FACING_LEFT);

    gCameraState.targetX = gCameraState.x = 7888;
    gCameraState.targetY = gCameraState.y = 644;
}

void CharUnlock_TaskZone4(void)
{
    CharUnlockData *strc = TASK_PAYLOAD(gRunningTask);
    ScreenFadeState *fade = &strc->screenFader;

    if (ScreenFade_Advance(fade) != FADE_STATE_ACTIVE) {
        if (strc->framesLeft == 60) {
            NewGameOpeningArrivalC_Create();
        }

        if (--strc->framesLeft == 0) {
            gRunningTask->entryFn = CharUnlock_TaskZone4Idle;
        }
    }
}

void CharUnlock_TaskZone4Idle(void) { }

void CharUnlock_PlaceZone6(void)
{
    PlayerActor *p = &gPlayers[PLAYER_SLOT_A];
    PlayerActor *partner = PLAYER_FROM_SLOT_B(PLAYER_SLOT_B);

    p->identityBits.animState = PAS_IDLE;
    p->qWorldX = Q(12768);
    p->qWorldY = Q(274);
    p->moveState &= ~(MOVE_FLAG_OBJECT_CONTROLLED | MOVE_FLAG_GRAVITY_FLIPPED | MOVE_FLAG_FACING_LEFT);

    partner->identityBits.animState = PAS_IDLE;
    partner->qWorldX = Q(12768) - Q(32);
    partner->qWorldY = Q(274);
    partner->moveState &= ~(MOVE_FLAG_OBJECT_CONTROLLED | MOVE_FLAG_GRAVITY_FLIPPED | MOVE_FLAG_FACING_LEFT);

    gCameraState.x = 12688;
    gCameraState.targetX = 12688;
    gCameraState.y = 164;
    gCameraState.targetY = 164;
}

void CharUnlock_TaskZone6(void)
{
    CharUnlockData *strc = TASK_PAYLOAD(gRunningTask);
    ScreenFadeState *fade = &strc->screenFader;

    if (strc->framesLeft == 120) {
        NewGameOpeningArrivalB_Create();
        strc->framesLeft--;
    }

    if ((ScreenFade_Advance(fade) != FADE_STATE_ACTIVE) && (--strc->framesLeft == 0)) {
        gRunningTask->entryFn = CharUnlock_TaskZone6Idle;
    }
}

void CharUnlock_TaskZone6Idle(void) { }

void RingWarp_TaskFadeOut(void)
{
    RingWarpData *strc10 = TASK_PAYLOAD(gRunningTask);
    if (ScreenFade_Advance(&strc10->screenFader) != FADE_STATE_ACTIVE) {
        StageController_DestroyPlayersAndCamera();
        gRunningTask->entryFn = RingWarp_TaskWarp;
    }
}

void RingWarp_TaskFactoryFadeOut(void)
{
    ScreenFadeState *fade = TASK_PAYLOAD(gRunningTask);
    if (ScreenFade_Advance(fade) != FADE_STATE_ACTIVE) {
        StageController_DestroyPlayersAndCamera();

        TASKS_DESTROY_EVERY();
        BG_UPDATE_QUEUE_STALL();
        gBgSpriteListCount = 0;
        VRAM_COPY_QUEUE_STALL();

        gStageData.warpId = 1;
        StageController_WarpToZoneAct1(gStageData.zone);
    }
}

void ExtraClear_TaskStartResults(void)
{
    StageResults_Create(0, 0, 0, 0);
    gDisplayControl &= ~DISPCNT_BG_ALL_ON;
    m4aSongNumStart(BGM_EXTRA_CLEAR);
    Tasks_Kill(gRunningTask);
}

void RingWarp_TaskWarp(void)
{
    RingWarpData *strc10 = TASK_PAYLOAD(gRunningTask);
#ifdef APPLY_ORIGINAL_BUGFIXES
    // BUG: Use-after-free.
    //      Retrieve the value before destroying the task.
    s16 levelId = strc10->levelId;
#endif

    TASKS_DESTROY_EVERY();
    BG_UPDATE_QUEUE_STALL();
    gBgSpriteListCount = 0;
    VRAM_COPY_QUEUE_STALL();

#ifndef APPLY_ORIGINAL_BUGFIXES
    StageEntry_WarpToLevel(strc10->levelId, 0);
#else
    StageEntry_WarpToLevel(levelId, 0);
#endif
}