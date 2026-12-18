#include "global.h"
#include "core.h"
#include "color.h"
#include "flags.h"
#include "malloc_ewram.h"
#include "malloc_vram.h"
#include "stage_entry.h"
#include "mp_link_sync.h"
#include "game/notification_text.h"
#include "game/screen_fade.h"
#include "game/shared/stage/player.h"
#include "game/save.h"
#include "game/sa3/stage/stage.h"
#include "constants/animations.h"
#include "constants/move_states.h"

#define ACT_BADGE_START_X (DISPLAY_WIDTH - 40)
#define ACT_BADGE_START_Y (DISPLAY_HEIGHT - 10)

extern ColorBits kIntroTilemapPalette[]; // Pal of TilemapAsset 354

typedef struct {
    /* 0x00 */ u8 reserved00;
    /* 0x01 */ int_vcount bandTop;
    /* 0x02 */ int_vcount bandBottom;
    /* 0x03 */ u8 fadeLevel;
    /* 0x04 */ u16 holdFrames;
    /* 0x08 */ BgLayerState bg;
    /* 0x48 */ SpriteInstance s;
} StageIntroBannerCard; /* 0x70 */

typedef struct {
    /* 0x00 */ u8 reserved00;
    /* 0x01 */ int_vcount reserved01;
    /* 0x02 */ s16 qFadeLevel;
    /* 0x04 */ u16 fadeToggle;
    /* 0x06 */ s16 reserved06;
    /* 0x08 */ s16 zone;
    /* 0x0A */ s16 holdFrames;
    /* 0x0C */ s32 bandTop;
    /* 0x10 */ s32 bandBottom;
    /* 0x14 */ s32 qNameX;
    /* 0x18 */ s32 qNameY;
    /* 0x1C */ SpriteInstance s;
    /* 0x44 */ BgLayerState bg;
} StageIntroWarpCard; /* 0x84 */

typedef struct {
    /* 0x000 */ u8 nameMaxXRow;
    /* 0x001 */ u8 zone;
    /* 0x002 */ u8 actEmblemVariant;
    /* 0x003 */ AnimPatternId playerNameAnim;
    /* 0x004 */ AnimPatternId partnerNameAnim;
    /* 0x005 */ int_vcount bandCenterY;
    /* 0x006 */ u8 bandHalfHeight;
    /* 0x007 */ u8 hasMedal[3];
    /* 0x00A */ u16 phaseFrame;
    /* 0x00C */ u16 qDarkness;
    /* 0x010 */ s32 qNamesX;
    /* 0x014 */ s32 qNamesY;
    /* 0x018 */ s32 qNamesVelX;
    /* 0x01C */ s32 qNamesVelY;
    /* 0x020 */ SpriteInstance sprNames[3];
    /* 0x098 */ SpriteInstance sprAmpersand;
    /* 0x0C0 */ SpriteInstance medalSprites[3];
    /* 0x138 */ SpriteInstance actEmblemSprite;
    /* 0x160 */ SpriteAffineParams tf;
    /* 0x16C */ NotifTextState *notifText;
} StageIntroTitleCard;

void StageIntro_TaskExtraZoneNotice(void);
void StageIntroBanner_TaskNarrowWindow(void);
void StageIntroBanner_TaskCloseWindow(void);
void StageIntroBanner_TaskFadeIn(void);
void StageIntro_TaskSlideOut(void);
void StageIntroFade_TaskFromBlack(void);
void StageIntro_TaskShowActInfo(void);
void StageIntro_ApplyBandWindow(void);
void StageIntroWarp_TaskInit(void);
void StageIntroWarp_TaskFadeFromWhite(void);
void StageIntroBanner_TaskHold(void);
void StageIntro_TaskNarrowBand(void);
void StageIntroWarp_TaskNarrowWindow(void);
void StageIntroWarp_TaskWarp(void);
void StageIntroWarp_TaskHold(void);
void StageIntroFade_TaskFromWhite(void);
void StageIntro_TaskSlideInName(void);
void StageIntro_TaskHoldName(void);
void StageIntro_TaskLowerBand(void);
void StageIntroWarp_OnDestroy(struct TaskNode *t);
void StageIntro_OnDestroy(struct TaskNode *t);
void StageIntro_SetPlayerVisibility(s32, s32);
u32 PaletteFilter_MapColor(u16 color);

const s16 kStageIntroZoneNameMaxX[] = {
    180, 180, 180, 180, 180, 180, 180, 180, 180, 180, 180, 180, 180, 180, 180, 180, 180, 180,
};

// See @PATTERN_NOTE below to see why this is so weird.
// TODO: We can probably clean this up a bit...
#define EGGMAN_NAME_SLOT PLAYABLE_COUNT
const s8 kStageIntroCharNameExtents[][2] = {
    [ANIM_SINGLE_PATTERN(SA3, CHARACTER_NAMES, CHARACTER_SONIC)] = { 18, 18 },    [ANIM_SINGLE_PATTERN(SA3, CHARACTER_NAMES, CHARACTER_TAILS)] = { 18, 17 },
    [ANIM_SINGLE_PATTERN(SA3, CHARACTER_NAMES, CHARACTER_KNUCKLES)] = { 25, 25 }, [ANIM_SINGLE_PATTERN(SA3, CHARACTER_NAMES, CHARACTER_CREAM)] = { 20, 19 },
    [ANIM_SINGLE_PATTERN(SA3, CHARACTER_NAMES, CHARACTER_AMY)] = { 14, 14 },      [EGGMAN_NAME_SLOT] = { 26, 26 },
};

static const TileLoadEntryAnimFirst kZoneNameCardTiles[] = {
    { ANIMATION_ACT_NAMES_JP, 0, 18 },  { ANIMATION_ACT_NAMES_JP, 1, 26 },  { ANIMATION_ACT_NAMES_JP, 2, 28 },
    { ANIMATION_ACT_NAMES_JP, 3, 24 },  { ANIMATION_ACT_NAMES_JP, 4, 28 },  { ANIMATION_ACT_NAMES_JP, 5, 28 },
    { ANIMATION_ACT_NAMES_JP, 6, 28 },  { ANIMATION_ACT_NAMES_JP, 7, 28 },  { ANIMATION_ACT_NAMES_JP, 8, 28 }, //
    { ANIMATION_ACT_NAMES_ENG, 0, 24 }, { ANIMATION_ACT_NAMES_ENG, 1, 28 }, { ANIMATION_ACT_NAMES_ENG, 2, 28 },
    { ANIMATION_ACT_NAMES_ENG, 3, 28 }, { ANIMATION_ACT_NAMES_ENG, 4, 28 }, { ANIMATION_ACT_NAMES_ENG, 5, 28 },
    { ANIMATION_ACT_NAMES_ENG, 6, 28 }, { ANIMATION_ACT_NAMES_ENG, 7, 28 }, { ANIMATION_ACT_NAMES_ENG, 8, 28 },
};

void StageIntroFade_CreateFromBlack(void)
{
    ScreenFadeState *fade = TASK_PAYLOAD(Tasks_Spawn(StageIntroFade_TaskFromBlack, sizeof(ScreenFadeState), 0x2100U, 0U, NULL));
    fade->windowId = 0;
    fade->flags = 2;
    fade->level = 0;
    fade->speed = 0x80;
    fade->blendCtrlValue = 0xFF;
    fade->blendAlphaValue = 0;
    ScreenFade_ApplyRegisters(fade);
    gStageData.stageState = STAGE_STATE_PLAYING;
}

void StageIntroBanner_Create(u8 zone)
{
    struct TaskNode *t = Tasks_Spawn(StageIntroBanner_TaskNarrowWindow, sizeof(StageIntroBannerCard), 0x2100, 0, NULL);
    StageIntroBannerCard *strc70 = TASK_PAYLOAD(t);

    strc70->reserved00 = zone;
    strc70->holdFrames = 0;
    strc70->bandTop = 0;
    strc70->bandBottom = DISPLAY_HEIGHT;
    strc70->fadeLevel = 16;

    gDisplayControl |= DISPCNT_WIN1_ON;
    gDisplayControl &= ~DISPCNT_WIN0_ON;

    gWindowRegs[WINREG_WIN1H] = WIN_RANGE(0, DISPLAY_WIDTH);
    gWindowRegs[WINREG_WIN1V] = WIN_RANGE(0, DISPLAY_HEIGHT);
    gWindowRegs[WINREG_WININ] = 0x3F00;
    gWindowRegs[WINREG_WINOUT] = 0;
    gBlendRegs.ctrlBits = 0xBF;
    gBlendRegs.alphaWeights = 0;
    gBlendRegs.fadeAmount = 0x10;
}

void StageIntro_Create(void)
{
    const u8 mapPatternFromCharIndex[PLAYABLE_COUNT + 1]
        = { [CHARACTER_SONIC] = ANIM_SINGLE_PATTERN(SA3, CHARACTER_NAMES, CHARACTER_SONIC), [CHARACTER_CREAM] = ANIM_SINGLE_PATTERN(SA3, CHARACTER_NAMES, CHARACTER_CREAM),
            [CHARACTER_TAILS] = ANIM_SINGLE_PATTERN(SA3, CHARACTER_NAMES, CHARACTER_TAILS), [CHARACTER_KNUCKLES] = ANIM_SINGLE_PATTERN(SA3, CHARACTER_NAMES, CHARACTER_KNUCKLES),
            [CHARACTER_AMY] = ANIM_SINGLE_PATTERN(SA3, CHARACTER_NAMES, CHARACTER_AMY),     [EGGMAN_NAME_SLOT] = ANIM_SINGLE_PATTERN(SA3, CHARACTER_NAMES, DR_EGGMAN) };

    u8 *lastTiles;
    PlayerActor *unusedPlayer;
    SpriteInstance *s;
    StageSession *unusedStageData;
    s32 unusedIndex;
    s32 langOffset;
    StageIntroTitleCard *card;
    u8 *unusedTilesA;
    u8 *unusedTilesB;
    u8 *unusedTilesC;
    u8 *unusedTilesD;
    u8 *unusedTilesE;
    u8 *tilesCursor;
    u8 unusedByteA;
    u8 unusedByteB;
    u8 unusedByteC;
    AnimPatternId pattPlayer;
    AnimPatternId pattPartner;
    u8 unusedByteD;
    u8 unusedByteE;
    u8 act;
    u8 zone;
    SpriteAffineParams *emblemTf;
    u8 playerIndex;
    u8 medalId;

    playerIndex = gStageData.playerIndex;
    if (gStageData.zone == ZONE_INDEX_FINALE) {
        u8 gameMode = ACTIVE_PLAY_MODE;
        if (gameMode != PLAY_MODE_SOLO) {
            if (gameMode == GAME_MODE_MP_STORY_COOP) {
                pattPlayer = mapPatternFromCharIndex[gPlayers[PLAYER_SLOT_A].identityBits.character];
                pattPartner = mapPatternFromCharIndex[gPlayers[PLAYER_SLOT_B].identityBits.character];
            } else {
                pattPlayer = mapPatternFromCharIndex[gPlayers[playerIndex].identityBits.character];
                pattPartner = mapPatternFromCharIndex[gPlayers[gPlayers[playerIndex].identityBits.partnerIndex].identityBits.character];
            }
        } else {
            pattPlayer = mapPatternFromCharIndex[gPlayers[playerIndex].identityBits.character];
            pattPartner = mapPatternFromCharIndex[gPlayers[gPlayers[playerIndex].identityBits.partnerIndex].identityBits.character];
        }
        zone = ZONE_INDEX_FINALE;
        act = ACT_SLOT_BOSS; // NOTE: We're only *pretending* to be a "Boss" ACT_LOOP_VAR! Actual stage ID is not! (71)
    } else if (gStageData.zone == ZONE_INDEX_EXTRA) {
        pattPlayer = ANIM_SINGLE_PATTERN(SA3, CHARACTER_NAMES, CHARACTER_SONIC);
        pattPartner = ANIM_SINGLE_PATTERN(SA3, CHARACTER_NAMES, DR_EGGMAN);
        zone = ZONE_INDEX_EXTRA;
        act = ACT_SLOT_BOSS; // NOTE: We're only *pretending* to be a "Boss" ACT_LOOP_VAR! Actual stage ID is not! (72)

        if (gStageData.extraZoneIntroShown == 0) {
            gCameraState.targetLockFlags |= 1;
        }
    } else {
        if (gStageData.act == 0 || gStageData.act == 1 || gStageData.act == 2 || gStageData.act >= 8) {
            return;
        }
        if (ACTIVE_PLAY_MODE == PLAY_MODE_SOLO) {
            pattPlayer = mapPatternFromCharIndex[gPlayers[playerIndex].identityBits.character];
            pattPartner = mapPatternFromCharIndex[gPlayers[gPlayers[gStageData.playerIndex].identityBits.partnerIndex].identityBits.character];
        } else if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
            pattPlayer = mapPatternFromCharIndex[gPlayers[PLAYER_SLOT_A].identityBits.character];
            pattPartner = mapPatternFromCharIndex[gPlayers[PLAYER_SLOT_B].identityBits.character];
        } else if (ACTIVE_PLAY_MODE == GAME_MODE_MP_MULTI_PACK) {
            if ((playerIndex == PLAYER_SLOT_A) || (playerIndex == PLAYER_SLOT_C)) {
                pattPlayer = mapPatternFromCharIndex[gMpLinkSyncSession.slotCharacters[0]];
                pattPartner = mapPatternFromCharIndex[gMpLinkSyncSession.slotCharacters[2]];
            } else {
                pattPlayer = mapPatternFromCharIndex[gMpLinkSyncSession.slotCharacters[1]];
                pattPartner = mapPatternFromCharIndex[gMpLinkSyncSession.slotCharacters[3]];
            }
        } else {
            pattPlayer = mapPatternFromCharIndex[gPlayers[gStageData.playerIndex].identityBits.character];
            pattPartner = mapPatternFromCharIndex[gPlayers[gPlayers[gStageData.playerIndex].identityBits.partnerIndex].identityBits.character];
        }
        zone = gStageData.zone;
        act = gStageData.act;
    }

    card = TASK_PAYLOAD(Tasks_Spawn(StageIntro_TaskNarrowBand, sizeof(StageIntroTitleCard), 0x2100U, 0U, StageIntro_OnDestroy));
    card->nameMaxXRow = 0;
    card->zone = zone;
    card->actEmblemVariant = (u8)(act - 3);
    card->bandCenterY = 80;
    card->bandHalfHeight = 80;
    card->phaseFrame = 0;
    card->qDarkness = 0x100;
    card->qNamesX = Q(340);
    card->qNamesY = Q(100);
    card->qNamesVelX = -Q(3);
    card->qNamesVelY = -Q(2);
    card->playerNameAnim = pattPlayer;
    card->partnerNameAnim = pattPartner;
    card->notifText = 0;

    StageIntro_SetPlayerVisibility(1, 1);

    switch (act) {
        case ACT_SLOT_STAGE_1:
        case ACT_SLOT_STAGE_2:
        case ACT_SLOT_STAGE_3:
            act = gStageData.act - 3;
            break;
        case ACT_SLOT_BOSS:
            act = ACT_SLOT_STAGE_1;
            break;
        default:
            act = 0;
            break;
    }

    unusedStageData = &gStageData;

    {
        u8 medals = ACTIVE_SAVE_PTR->medalBits[zone][act];
        for (medalId = 0; medalId < ARRAY_COUNT(card->hasMedal); medalId++) {
            card->hasMedal[medalId] = BIT_EXTRACT(medals, 2 - medalId);
        }
    }

    if (ACTIVE_PLAY_MODE == PLAY_MODE_ATTRACT_DEMO) {
        card->hasMedal[0] = 1;
        card->hasMedal[1] = 1;
        card->hasMedal[2] = 1;
    }
    gDisplayControl |= DISPCNT_WIN0_ON | DISPCNT_WIN1_ON;
    gWindowRegs[WINREG_WIN0H] = WIN_RANGE(0, DISPLAY_WIDTH);
    gWindowRegs[WINREG_WIN0V] = WIN_RANGE(0, DISPLAY_HEIGHT);
    gWindowRegs[WINREG_WIN1H] = WIN_RANGE(0, DISPLAY_WIDTH);
    gWindowRegs[WINREG_WIN1V] = WIN_RANGE(0, DISPLAY_HEIGHT);
    gBgPaletteShadow[0] = PaletteFilter_MapColor(0x7FFF);
    gCoreFlags |= SYS_FLAG_BG_PAL_DIRTY;
    gWindowRegs[WINREG_WININ] = 0x3F10;
    gWindowRegs[WINREG_WINOUT] = 0x3F;
    gBlendRegs.ctrlBits = 0x3FEF;
    gBlendRegs.fadeAmount = 0x10;

    tilesCursor = VramHeap_Acquire(156);
    s = &card->sprNames[0];

    if (ACTIVE_SAVE_PTR->language != LANG_JA) {
        langOffset = 9;
    } else {
        langOffset = 0;
    }

    s->tiles = tilesCursor;
    s = &card->sprNames[0];
    s->oamOrderBits = 0;
    s->animId = kZoneNameCardTiles[card->zone + langOffset].animId;
    s->variant = kZoneNameCardTiles[card->zone + langOffset].variant;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->x = 0;
    s->y = 0;
    s->frameFlags = 0x3000;
    lastTiles = tilesCursor;
    SpriteAnim_Step(s);
    tilesCursor += 28 * TILE_SIZE_4BPP;

    for (medalId = 0; medalId < ARRAY_COUNT(card->medalSprites); medalId++) {
        s = &card->medalSprites[medalId];
        s->tiles = tilesCursor;
        s->oamOrderBits = 0;
        s->animId = ANIMATION_ACT_MEDALS;
        s->variant = medalId;
        s->qFrameTimer = 0;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->x = 0;
        s->y = 0;
        s->frameFlags = 0x3000;
        SpriteAnim_Step(s);
        tilesCursor += 16 * TILE_SIZE_4BPP;
    }
    tilesCursor += 16 * TILE_SIZE_4BPP;

    s = &card->sprNames[1];
    card->sprNames[1].tiles = tilesCursor;
    s->oamOrderBits = 0;
    s->animId = ANIMATION_CHARACTER_NAMES;
    s->variant = ANIM_SINGLE_PATTERN(SA3, CHARACTER_NAMES, CHARACTER_SONIC) + card->playerNameAnim;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->x = 0;
    s->y = 0;
    s->frameFlags = 0;
    lastTiles = tilesCursor;
    SpriteAnim_Step(s);
    tilesCursor += 0xE0;

    s = &card->sprNames[2];
    card->sprNames[2].tiles = tilesCursor;
    s->oamOrderBits = 0;
    s->animId = ANIMATION_CHARACTER_NAMES;
    s->variant = ANIM_SINGLE_PATTERN(SA3, CHARACTER_NAMES, CHARACTER_SONIC) + card->partnerNameAnim;
    s->qFrameTimer = 0;
    s->lastVariantId |= ~0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->x = 0;
    s->y = 0;
    s->frameFlags = 0;
    lastTiles = tilesCursor;
    SpriteAnim_Step(s);
    tilesCursor += 0xE0;

    s = &card->sprAmpersand;
    s->tiles = tilesCursor;
    s->oamOrderBits = 0;
    s->animId = ANIMATION_CHARACTER_NAMES;
    s->variant = ANIM_SINGLE_PATTERN(SA3, CHARACTER_NAMES, AND);
    s->qFrameTimer = 0;
    s->lastVariantId |= ~0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->x = 0;
    s->y = 0;
    s->frameFlags = 0;
    lastTiles = tilesCursor;
    SpriteAnim_Step(s);
    tilesCursor += 0x40;

    s = &card->actEmblemSprite;
    s->tiles = tilesCursor;
    s->oamOrderBits = 0;
    s->animId = ANIMATION_ACT_EMBLEM;
    s->variant = card->actEmblemVariant;
    s->qFrameTimer = 0;
    s->lastVariantId |= ~0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->x = ACT_BADGE_START_X;
    s->y = ACT_BADGE_START_Y;
    s->frameFlags = (gAffineSlotNext++ | 0x60);
    SpriteAnim_Step(s);

    emblemTf = &card->tf;
    emblemTf->x = s->x;
    emblemTf->y = s->y;
    emblemTf->rotation = 0;

    if (gStageData.zone == ZONE_INDEX_EXTRA) {
        // @PATTERN_NOTE:
        // Patterns are:
        // 0-4 : Character names
        //   5 : &
        //   6 : Dr. Eggman
        //
        // So in the Extra ZONE_LOOP_VAR, starting from here,
        // strc->pattPartner does not *actually* store the pattern index of Eggman's name.
        //
        // Why they chose not to put the '&' at the very end or very beginning, only Dimps knows. (probably crunch)
        card->partnerNameAnim = (AnimPatternId)EGGMAN_NAME_SLOT;
    }
#undef EGGMAN_NAME_SLOT
}

void StageIntroBanner_TaskNarrowWindow(void)
{
    s32 langOffset;
    s16 zone;
    StageIntroBannerCard *banner = TASK_PAYLOAD(gRunningTask);
    BgLayerState *bg;
    SpriteInstance *s;

    banner->bandTop += 8;
    banner->bandBottom -= 8;
    if (banner->bandTop < 68) {
        gWindowRegs[WINREG_WIN1V] = WIN_RANGE(banner->bandTop, banner->bandBottom);
        return;
    }
    banner->bandTop = 68;
    banner->bandBottom = 92;
    gWindowRegs[WINREG_WIN1V] = WIN_RANGE(banner->bandTop, banner->bandBottom);
    zone = gStageData.zone;
    bg = &banner->bg;
    bg->tileGfx.dstAddr = BG_CHAR_ADDR(2);
    bg->tileGfx.animId = 0;
    bg->vramMap = BG_SCREEN_ADDR(20);
    bg->reserved18 = 0;
    bg->reserved1A = 0;
    bg->mapAssetId = 354;
    bg->srcTileX = 0;
    bg->srcTileY = 0;
    bg->destTileX = 0;
    bg->destTileY = 0;
    bg->viewTilesX = 32;
    bg->viewTilesY = 21;
    bg->paletteOffset = 0;
    bg->animFrameIdx = 0;
    bg->animTicksLeft = 0;
    bg->flags = 0x10;
    bg->scrollX = 0;
    bg->scrollY = 0;
    BgLayer_RenderTilemap(bg);

    gDisplayControl |= DISPCNT_BG0_ON;
    gBgControlRegs[0] = BGCNT_SCREENBASE(20) | BGCNT_CHARBASE(2) | BGCNT_PRIORITY(0);
    gBgScrollShadow[0][0] = 0;
    gBgScrollShadow[0][1] = (zone * 24) - 68;
    DmaCopy16(3, &kIntroTilemapPalette[7 * PAL_BANK_COLORS], &gBgPaletteShadow[7 * PAL_BANK_COLORS],
              ((9 * PAL_BANK_COLORS) * sizeof(ColorBits)));
    gCoreFlags |= SYS_FLAG_BG_PAL_DIRTY;

    langOffset = (ACTIVE_SAVE_PTR->language != LANG_JA) ? 9 : 0;

    s = &banner->s;
    s->tiles = VramHeap_Acquire(kZoneNameCardTiles[zone + langOffset].tileCount);
    s->animId = kZoneNameCardTiles[zone + langOffset].animId;
    s->variant = kZoneNameCardTiles[zone + langOffset].variant;
    s->oamOrderBits = 0x480;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0;
    s->x = 168;
    s->y = DISPLAY_CENTER_Y;
    s->hitboxSlots[0].index = -1;
    SpriteAnim_Step(s);
    banner->holdFrames = 0x3C;
    gWindowRegs[WINREG_WININ] = 0x3F00;
    gBlendRegs.ctrlBits = 0xAE;
    gBlendRegs.alphaWeights = 0;
    gBlendRegs.fadeAmount = 0x10;
    gRunningTask->entryFn = StageIntroBanner_TaskHold;
}

void StageIntroBanner_TaskCloseWindow()
{
    StageIntroBannerCard *banner = TASK_PAYLOAD(gRunningTask);

    banner->bandTop += 4;
    banner->bandBottom -= 4;
    if (banner->bandTop < banner->bandBottom) {
        SpriteDraw_Emit(&banner->s);
        gWindowRegs[WINREG_WIN1V] = WIN_RANGE(banner->bandTop, banner->bandBottom);
        return;
    }
    gDisplayControl = (0xBEFF & gDisplayControl) | 0x2000;
    gWindowRegs[WINREG_WIN0H] = WIN_RANGE(0, DISPLAY_WIDTH);
    gWindowRegs[WINREG_WIN0V] = WIN_RANGE(0, DISPLAY_HEIGHT);
    VramHeap_Release(banner->s.tiles);
    gWindowRegs[WINREG_WININ] = 0x3F;
    gWindowRegs[WINREG_WINOUT] = 0;
    gBlendRegs.ctrlBits = 0xFF;
    gBlendRegs.alphaWeights = 0;
    gBlendRegs.fadeAmount = 0x10;
    banner->fadeLevel = 0x10;
    gRunningTask->entryFn = StageIntroBanner_TaskFadeIn;
}

void StageIntroBanner_TaskFadeIn()
{
    StageIntroBannerCard *banner = TASK_PAYLOAD(gRunningTask);

    banner->fadeLevel -= 1;
    gBlendRegs.fadeAmount = banner->fadeLevel;
    if (banner->fadeLevel == 0) {
        if ((PLAY_MODE_IS_LINKED(ACTIVE_PLAY_MODE)) && (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART)) {
            gStageData.stageState = STAGE_STATE_WAIT_START;
        } else {
            gStageData.stageState = STAGE_STATE_PLAYING;
        }

        gDisplayControl &= 0xDFFF;
        Tasks_Kill(gRunningTask);
    }
}

void StageIntro_TaskLowerBand()
{
    SpriteInstance *s;
    s16 unusedSigned;
    u16 unusedUnsigned;
    StageIntroTitleCard *card = TASK_PAYLOAD(gRunningTask);

    s = card->sprNames;
    card->phaseFrame++;
    card->bandCenterY = ((card->phaseFrame * 7) >> 1) + 80;
    if (card->phaseFrame > 8U) {
        if (card->qDarkness != 0) {
            card->qDarkness -= 0x10;
        }

        StageIntro_SetPlayerVisibility(1, 0);
    } else {
        StageIntro_SetPlayerVisibility(1, 1);
    }
    if (card->phaseFrame == 0x10) {
        card->phaseFrame = 0;
        gRunningTask->entryFn = StageIntro_TaskShowActInfo;
    }
    StageIntro_ApplyBandWindow();
    s->y = card->bandCenterY;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void StageIntro_TaskShowActInfo()
{
    SpriteInstance *s;
    s16 slideStep;
    s16 emblemShakeX;
    s16 emblemZoomStep;
    s16 namesX;
    s16 namesY;
    u8 i;
    StageIntroTitleCard *card = TASK_PAYLOAD(gRunningTask);
    SpriteAffineParams *tf;

    if (card->qDarkness != 0) {
        card->qDarkness -= 0x10;
    }
    s = &card->sprNames[0];
    card->phaseFrame++;
    if (card->phaseFrame == 105) {
        card->phaseFrame = 0;
        gRunningTask->entryFn = StageIntro_TaskSlideOut;
        gRunningTask->entryFn();
        return;
    }
    if (card->phaseFrame != 0) {
        s->x = 120 + (card->phaseFrame * 10);
        if (s->x >= kStageIntroZoneNameMaxX[(card->nameMaxXRow * 9) + card->zone]) {
            s->x = kStageIntroZoneNameMaxX[(card->nameMaxXRow * 9) + card->zone];
        }
    }
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
    if (card->phaseFrame <= 0x10U) {
        slideStep = card->phaseFrame;
    } else {
        slideStep = 0x10;
    }

    for (i = 0; i < (s32)ARRAY_COUNT(card->hasMedal); i++) {
        if (card->hasMedal[i] != 0) {
            const s32 medalSpriteWidth = 32; // TODO: Use automated sprite info data
            s = &card->medalSprites[i];
            s->x = (slideStep * 6) - ((2 - i) * medalSpriteWidth);
            s->y = card->bandCenterY;
            SpriteAnim_Step(s);
            SpriteDraw_Emit(s);
        }
    }

    if (card->phaseFrame > 0x10U) {
        emblemZoomStep = 0;
        if (card->phaseFrame > 0x24U) {
            emblemShakeX = 0;
        } else {
            emblemShakeX = 2 & card->phaseFrame;
        }
    } else {
        emblemShakeX = 0;
        emblemZoomStep = 0x10 - card->phaseFrame;
    }

    s = &card->actEmblemSprite;
    tf = &card->tf;
    s->x = emblemShakeX + (ACT_BADGE_START_X - 1);
    s->frameFlags = (gAffineSlotNext++ | 0x60);
    tf->qScaleX = ((emblemZoomStep * 16)) + Q(1);
    tf->qScaleY = ((emblemZoomStep * 16)) + Q(1);
    tf->x = s->x;
    SpriteAnim_Step(s);
    SpriteXform_Apply(s, tf);
    SpriteDraw_Emit(s);

    card->qNamesVelY += 0x20;
    card->qNamesX += card->qNamesVelX;
    card->qNamesY += card->qNamesVelY;
    namesX = I(card->qNamesX);
    namesY = I(card->qNamesY);

    if (namesX < DISPLAY_WIDTH - 20) {
        namesX = DISPLAY_WIDTH - 20;
    }
    if (namesY > DISPLAY_HEIGHT - 40) {
        namesY = DISPLAY_HEIGHT - 40;
    }

    namesX = namesX - kStageIntroCharNameExtents[card->partnerNameAnim][1];
    s = &card->sprNames[2];
    s->x = namesX;
    s->y = namesY;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    namesX = namesX - kStageIntroCharNameExtents[card->partnerNameAnim][0];
    namesX -= 5;
    s = &card->sprAmpersand;
    s->x = namesX;
    s->y = namesY;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    namesX -= 5;
    namesX -= kStageIntroCharNameExtents[card->playerNameAnim][1];
    s = &card->sprNames[1];
    s->x = namesX;
    s->y = namesY;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    StageIntro_ApplyBandWindow();
    StageIntro_SetPlayerVisibility(1, 0);
}

void StageIntro_TaskSlideOut()
{
    SpriteInstance *s;
    s16 offsetX;
    s16 screenX;

    StageIntroTitleCard *card = TASK_PAYLOAD(gRunningTask);
    card->phaseFrame++;
    offsetX = (card->phaseFrame * 20);
    if (card->phaseFrame == 0xC) {
        if ((gStageData.zone == ZONE_INDEX_EXTRA) && (gStageData.extraZoneIntroShown == 0) && (ACTIVE_PLAY_MODE != GAME_MODE_MP_STORY_COOP)) {
            card->notifText = (NotifTextState *)EwramHeap_Acquire(sizeof(NotifTextState));
            NotificationText_Init(NULL, 0x2DU, card->notifText);
            card->notifText->ignoreInput = 1;
            gStageData.hudHidden = 1;
            gStageData.extraZoneIntroShown = 1;
            gRunningTask->entryFn = StageIntro_TaskExtraZoneNotice;
        } else {
            if (PLAY_MODE_IS_LINKED(ACTIVE_PLAY_MODE) && (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART)) {
                gStageData.stageState = STAGE_STATE_WAIT_START;
            } else {
                gStageData.stageState = STAGE_STATE_PLAYING;
            }
            Tasks_Kill(gRunningTask);
            return;
        }
    } else {
        u8 i;
        s = &card->sprNames[0];
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);

        for (i = 0; i < ARRAY_COUNT(card->hasMedal); i++) {
            if (card->hasMedal[i] != 0) {
                s = &card->medalSprites[i];
                s->y = (s16)card->bandCenterY;
                SpriteAnim_Step(s);
                SpriteDraw_Emit(s);
            }
        }

        s = &card->actEmblemSprite;
        s->x = ACT_BADGE_START_X - offsetX;
        s->y = ACT_BADGE_START_Y;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
        screenX = (DISPLAY_WIDTH - 20);
        screenX -= offsetX;
        screenX -= kStageIntroCharNameExtents[card->partnerNameAnim][1];
        s = &card->sprNames[2];
        s->x = screenX;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);

        screenX -= kStageIntroCharNameExtents[card->partnerNameAnim][0];
        screenX -= 5;
        s = &card->sprAmpersand;
        s->x = (s16)screenX;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);

        screenX -= 5;
        screenX -= kStageIntroCharNameExtents[card->playerNameAnim][1];

        s = &card->sprNames[1];
        s->x = screenX;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
        card->bandHalfHeight = 0xB - (u8)card->phaseFrame;
        StageIntro_ApplyBandWindow();
    }
}

void StageIntro_TaskExtraZoneNotice()
{
    NotifTextState *textData;
    StageIntroTitleCard *card = TASK_PAYLOAD(gRunningTask);

    textData = card->notifText;
    if (NotificationText_Update(textData) != 0) {
        gCameraState.targetLockFlags &= ~1;
        gStageData.hudHidden = 0;

        if (PLAY_MODE_IS_LINKED(ACTIVE_PLAY_MODE) && (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART)) {
            gStageData.stageState = STAGE_STATE_WAIT_START;
        } else {
            gStageData.stageState = STAGE_STATE_PLAYING;
        }

        Tasks_Kill(gRunningTask);
        return;
    }

    NotificationText_Draw(textData);
}

// TODO: Match is weird...
void StageIntro_ApplyBandWindow(void)
{
    s32 xForMatching;
    s16 x;
    s16 y;
    StageIntroTitleCard *card = TASK_PAYLOAD(gRunningTask);

    gDisplayControl |= 0x6000;
    xForMatching = (card->bandCenterY - card->bandHalfHeight) << 16;
    y = card->bandCenterY + card->bandHalfHeight;
    x = xForMatching >> 16;
    if (xForMatching < 0) {
        x = 0;
    }
    if (y > DISPLAY_HEIGHT) {
        y = DISPLAY_HEIGHT;
    }
    gWindowRegs[WINREG_WIN0H] = WIN_RANGE(0, DISPLAY_WIDTH);
    gWindowRegs[WINREG_WIN0V] = WIN_RANGE(x, y);
    gWindowRegs[WINREG_WIN1H] = WIN_RANGE(0, DISPLAY_WIDTH);
    gWindowRegs[WINREG_WIN1V] = WIN_RANGE(0, DISPLAY_HEIGHT);
    gWindowRegs[WINREG_WININ] = 0x3F10;
    gWindowRegs[WINREG_WINOUT] = 0x3F;
    gBgPaletteShadow[0] = PaletteFilter_MapColor(0x7FFF);
    gCoreFlags |= SYS_FLAG_BG_PAL_DIRTY;
    gBlendRegs.ctrlBits = 0x3FEF;
    gBlendRegs.fadeAmount = (card->qDarkness >> 4);
    gBlendRegs.alphaWeights = 0x10 - (card->qDarkness >> 4);
}

void StageIntro_SetPlayerVisibility(s32 translucent, s32 hidden)
{
    PlayerActor *p;
    PlayerDrawBlock *psi;
    u8 i;
    CheeseFollower *cheese;

    gStageData.introObjFlags = 0;
    if (translucent != 0) {
        for (i = 0; i < (s32)ARRAY_COUNT(gPlayers); i++) {
            p = &gPlayers[i];
            if (p->identityBits.inputSource != 0) {
                psi = p->bodyDraw;
                psi->s.frameFlags |= 0x80;
                psi = p->limbsDraw;
                if (psi != NULL) {
                    psi->s.frameFlags |= 0x80;
                }
            }
        }

        if (gStageData.cheeseTask != NULL) {
            CheeseFollower *cheese = TASK_PAYLOAD(gStageData.cheeseTask);
            cheese->s.frameFlags |= 0x80;
        }
        gStageData.introObjFlags |= INTRO_OBJ_TRANSLUCENT;
    } else {
        for (i = 0; i < (s32)ARRAY_COUNT(gPlayers); i++) {
            p = &gPlayers[i];
            if (p->identityBits.inputSource != 0) {
                psi = p->bodyDraw;
                psi->s.frameFlags &= ~0x80;
                psi = p->limbsDraw;
                if (psi != NULL) {
                    psi->s.frameFlags &= ~0x80;
                }
            }
        }

        if (gStageData.cheeseTask != NULL) {
            CheeseFollower *cheese = TASK_PAYLOAD(gStageData.cheeseTask);
            cheese->s.frameFlags &= ~0x80;
        }
    }
    if (hidden != 0) {
        for (i = 0; i < (s32)ARRAY_COUNT(gPlayers); i++) {
            p = &gPlayers[i];
            if (p->identityBits.inputSource != 0) {
                p->moveState |= MOVE_FLAG_INVISIBLE;
            }
        }

        if (gStageData.cheeseTask != NULL) {
            CheeseFollower *cheese = TASK_PAYLOAD(gStageData.cheeseTask);
            cheese->moveState |= CHEESE_MOVE_HIDDEN;
        }
        gStageData.introObjFlags |= INTRO_OBJ_HIDDEN;
    } else {
        for (i = 0; i < (s32)ARRAY_COUNT(gPlayers); i++) {
            p = &gPlayers[i];
            if (p->identityBits.inputSource != 0) {
                p->moveState &= ~MOVE_FLAG_INVISIBLE;
            }
        }

        if (gStageData.cheeseTask != NULL) {
            CheeseFollower *cheese = TASK_PAYLOAD(gStageData.cheeseTask);
            cheese->moveState &= ~CHEESE_MOVE_HIDDEN;
        }
    }
}

void StageIntro_PresentZoneBanner(u16 zoneId, u16 unusedWord, u8 unusedByte)
{
    s32 unusedStack;
    StageIntroWarpCard *card;

    gDisplayControl = 0x1040;
    card = TASK_PAYLOAD(Tasks_Spawn(StageIntroWarp_TaskInit, sizeof(StageIntroWarpCard), 0x2100U, 0U, StageIntroWarp_OnDestroy));
    card->reserved00 = unusedByte;
    card->reserved01 = 0;
    card->qFadeLevel = 0;
    card->fadeToggle = 0;
    card->reserved06 = unusedWord;
    card->zone = zoneId;
    card->holdFrames = 0;
    card->bandTop = 0;
    card->bandBottom = 0xA0;
    card->qNameX = Q(168);
    card->qNameY = Q(80);

    DmaFill32(3, 0, BG_CHAR_ADDR_FROM_BGCNT(2), 0x40);

    gBgFillTiles[0] = 0;
    gBgFillRects[0][0] = 0;
    gBgFillRects[0][1] = 0;
    gBgFillRects[0][2] = -1;
    gBgFillRects[0][3] = 0x40;
    gBgFillTiles[1] = 0;
    gBgFillRects[1][0] = 0;
    gBgFillRects[1][1] = 0;
    gBgFillRects[1][2] = -1;
    gBgFillRects[1][3] = 0x40;
    gBgFillTiles[2] = 0;
    gBgFillRects[2][0] = 0;
    gBgFillRects[2][1] = 0;
    gBgFillRects[2][2] = -1;
    gBgFillRects[2][3] = 0x40;
}

void StageIntroWarp_TaskInit()
{
    s16 zoneId;
    s32 unusedValue;
    s32 langOffset;
    StageIntroWarpCard *card = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s;
    BgLayerState *bg;
    void *tiles;

    if (ACTIVE_SAVE_PTR->language != 0) {
        langOffset = 9;
    } else {
        langOffset = 0;
    }

    zoneId = card->zone;
    tiles = VramHeap_Acquire(kZoneNameCardTiles[zoneId + langOffset].tileCount);
    s = &card->s;
    s->tiles = tiles;
    s->animId = kZoneNameCardTiles[zoneId + langOffset].animId;
    s->variant = kZoneNameCardTiles[zoneId + langOffset].variant;
    s->lastVariantId = -1;
    s->x = I(card->qNameX);
    s->y = I(card->qNameY);
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(3);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0;
    SpriteAnim_Step(s);

    gBgControlRegs[0] = 0x140B;
    gBgScrollShadow[0][0] = 0;
    gBgScrollShadow[0][1] = (zoneId * 24) - 68;
    bg = &card->bg;
    bg->tileGfx.dstAddr = BG_CHAR_ADDR(2);
    bg->tileGfx.animId = 0;
    bg->vramMap = BG_SCREEN_ADDR(20);
    bg->reserved18 = 0;
    bg->reserved1A = 0;
    bg->mapAssetId = 354;
    bg->srcTileX = 0;
    bg->srcTileY = 0;
    bg->destTileX = 0;
    bg->destTileY = 0;
    bg->viewTilesX = 256 / TILE_WIDTH;
    bg->viewTilesY = 168 / TILE_WIDTH;
    bg->paletteOffset = 0;
    bg->flags = 0x10;
    BgLayer_RenderTilemap(bg);
    gRunningTask->entryFn = StageIntroWarp_TaskFadeFromWhite;
}

void StageIntroWarp_TaskFadeFromWhite()
{
    s16 colorW = 0xFFFF;
    StageIntroWarpCard *card = TASK_PAYLOAD(gRunningTask);

    if ((u16)card->fadeToggle == 0) {
        gDisplayControl |= 0x2000;
        gWindowRegs[0] = WIN_RANGE(0, DISPLAY_WIDTH);
        gWindowRegs[2] = WIN_RANGE(0, DISPLAY_HEIGHT);
        gWindowRegs[4] |= 0x3F;
        gWindowRegs[5] |= 0x1F;
        gBlendRegs.ctrlBits = 0x3FBF;
        gBlendRegs.fadeAmount = 0x10;
        card->qFadeLevel = 0x1000;
        card->fadeToggle = 1;

        DmaCopy16(3, &colorW, &gBgPaletteShadow[0], 2);
        gCoreFlags |= SYS_FLAG_BG_PAL_DIRTY;
    }
    if (gBlendRegs.fadeAmount != 0) {
        gBlendRegs.fadeAmount = (u16)((u16)card->qFadeLevel >> 8);
        card->qFadeLevel -= Q(1);
        return;
    }
    gWindowRegs[4] = 0x1F;
    gWindowRegs[5] = 0x3F;
    gBlendRegs.ctrlBits = 0xFF;
    gBlendRegs.alphaWeights = gBlendRegs.fadeAmount;
    gBlendRegs.fadeAmount = 0x10;
    gRunningTask->entryFn = StageIntroWarp_TaskNarrowWindow;
}

void StageIntroWarp_TaskFadeToWhite()
{
    StageIntroWarpCard *card = TASK_PAYLOAD(gRunningTask);
    if (card->fadeToggle != 0) {
        gDisplayControl |= DISPCNT_WIN0_ON;
        gWindowRegs[0] = WIN_RANGE(0, DISPLAY_WIDTH);
        gWindowRegs[2] = WIN_RANGE(0, DISPLAY_HEIGHT);
        gWindowRegs[4] |= 0x3F;
        gWindowRegs[5] |= 0x1F;
        gBlendRegs.ctrlBits = 0x3FBF;
        card->qFadeLevel = 0;
        card->fadeToggle = 0;
    }
    if (gBlendRegs.fadeAmount < 16) {
        u8 blend = (card->qFadeLevel >> 8);
        ;
        gBlendRegs.fadeAmount = blend;
        card->qFadeLevel += Q(1);
        return;
    }
    gRunningTask->entryFn = StageIntroWarp_TaskWarp;
}

void StageIntroWarp_TaskNarrowWindow()
{
    u16 colorW = 0xFFFF;
    StageIntroWarpCard *card = TASK_PAYLOAD(gRunningTask);

    card->bandTop += 8;
    card->bandBottom -= 8;
    if (card->bandTop < 68) {
        gWindowRegs[2] = WIN_RANGE(card->bandTop, card->bandBottom);
        return;
    }
    card->bandTop = 68;
    card->bandBottom = 92;
    gWindowRegs[2] = WIN_RANGE(card->bandTop, card->bandBottom);

    // TODO: These are probably macros, because of gCoreFlags getting set
    //       to the same value twice.
    DmaCopy16(3, &kIntroTilemapPalette[7 * PAL_BANK_COLORS], &gBgPaletteShadow[7 * PAL_BANK_COLORS],
              ((9 * PAL_BANK_COLORS) * sizeof(ColorBits)));
    gCoreFlags |= SYS_FLAG_BG_PAL_DIRTY;

    DmaCopy16(3, &colorW, &gBgPaletteShadow[0], 2);
    gCoreFlags |= SYS_FLAG_BG_PAL_DIRTY;

    gDisplayControl |= 0x100;
    gWindowRegs[4] = 0x1F;
    gWindowRegs[5] = 0x3F;
    gBlendRegs.ctrlBits = 0xFF;
    gBlendRegs.alphaWeights = 0;
    gBlendRegs.fadeAmount = 0x10;
    gRunningTask->entryFn = StageIntroWarp_TaskHold;
}

void StageIntroFade_CreateFromWhite(void)
{
    ScreenFadeState *fade = TASK_PAYLOAD(Tasks_Spawn(StageIntroFade_TaskFromWhite, sizeof(ScreenFadeState), 0x2100U, 0U, NULL));
    fade->windowId = 0;
    fade->flags = 2;
    fade->level = 0;
    fade->speed = 0x100;
    fade->blendCtrlValue = 0xBF;
    fade->blendAlphaValue = 0;
    ScreenFade_ApplyRegisters(fade);
}

void StageIntroFade_TaskFromWhite(void)
{
    ScreenFadeState *fade = TASK_PAYLOAD(gRunningTask);

    if ((ScreenFade_Advance(fade) << 0x18) != 0) {
        if ((PLAY_MODE_IS_LINKED(ACTIVE_PLAY_MODE)) && (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART)) {
            gStageData.stageState = STAGE_STATE_WAIT_START;
        } else {
            gStageData.stageState = STAGE_STATE_PLAYING;
        }

        Tasks_Kill(gRunningTask);
    }
}

void StageIntroFade_TaskFromBlack(void)
{
    ScreenFadeState *fade = TASK_PAYLOAD(gRunningTask);
    if (ScreenFade_Advance(fade)) {
        Tasks_Kill(gRunningTask);
    }
}

void StageIntroBanner_TaskHold(void)
{
    StageIntroBannerCard *banner;
    SpriteInstance *s;
    u16 unusedValueA;
    u16 unusedValueB;

    banner = TASK_PAYLOAD(gRunningTask);
    s = &banner->s;
    SpriteDraw_Emit(s);
    banner->holdFrames--;
    if (banner->holdFrames == 0) {
        banner->holdFrames = 0; // just in case it wasn't 0 enough, lol
        gRunningTask->entryFn = StageIntroBanner_TaskCloseWindow;
    }
}

void StageIntro_OnDestroy(TaskNode *t)
{
    StageIntroTitleCard *card = TASK_PAYLOAD(t);
    VramHeap_Release(card->sprNames[0].tiles);

    if (card->notifText != NULL) {
        EwramHeap_Release(card->notifText);
    }

    StageIntro_SetPlayerVisibility(0, 0);
}

void StageIntro_TaskNarrowBand()
{
    StageIntroTitleCard *card = TASK_PAYLOAD(gRunningTask);
    u16 unusedValue;

    card->phaseFrame++;
    card->bandHalfHeight = 80 - (card->phaseFrame * 9);

    if (card->phaseFrame == 8) {
        card->bandHalfHeight = 0xC;
        card->phaseFrame = 0x10;
        gRunningTask->entryFn = StageIntro_TaskSlideInName;
    }

    StageIntro_ApplyBandWindow();
    StageIntro_SetPlayerVisibility(1, 1);
}

void StageIntro_TaskSlideInName()
{
    StageIntroTitleCard *card = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &card->sprNames[0];

    if (--card->phaseFrame == 0) {
        gRunningTask->entryFn = StageIntro_TaskHoldName;
    }

    StageIntro_ApplyBandWindow();
    StageIntro_SetPlayerVisibility(1, 1);
    s->x = 120 - (card->phaseFrame * 10);
    s->y = (s16)card->bandCenterY;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void StageIntro_TaskHoldName()
{
    StageIntroTitleCard *card = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s;

    s = &card->sprNames[0];
    if (++card->phaseFrame == 64) {
        card->phaseFrame = 0;
        gRunningTask->entryFn = StageIntro_TaskLowerBand;
    }
    StageIntro_ApplyBandWindow();
    StageIntro_SetPlayerVisibility(1, 1);
    s->x = 120;
    s->y = (s16)card->bandCenterY;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void StageIntroWarp_OnDestroy(TaskNode *t) { }

void StageIntroWarp_TaskHold()
{
    StageIntroWarpCard *card = TASK_PAYLOAD(gRunningTask);

    SpriteDraw_Emit(&card->s);

    if (++card->holdFrames > 60) {
        gRunningTask->entryFn = (void (*)())StageIntroWarp_TaskFadeToWhite;
    }
}

void StageIntroWarp_TaskCloseWindow()
{
    StageIntroWarpCard *card = TASK_PAYLOAD(gRunningTask);

    SpriteDraw_Emit(&card->s);
    card->bandTop += 8;
    card->bandBottom -= 8;
    if (card->bandTop < 80) {
        gWindowRegs[3] = WIN_RANGE(card->bandTop, card->bandBottom);
        return;
    }
    card->bandTop = 80;
    card->bandBottom = 80;
    gWindowRegs[3] = WIN_RANGE(card->bandTop, card->bandBottom);
    gRunningTask->entryFn = (void (*)())StageIntroWarp_TaskFadeToWhite;
}

void StageIntroWarp_TaskWarp()
{
    StageIntroWarpCard *card = TASK_PAYLOAD(gRunningTask);
    s16 zone;
    s16 levelId;

    zone = card->zone;
    if (zone != 7) {
        levelId = (u32)LEVEL_ID_OF(zone, ACT_SLOT_HUB_AREA);
    } else {
        levelId = (u32)LEVEL_ID_OF(ZONE_INDEX_FINALE, ACT_SLOT_ALTAR);
    }

    StageEntry_WarpToLevel(levelId, 0);
}
