#include "global.h"
#include "core.h"
#include "trig.h"
#include "malloc_vram.h"
#include "lib/m4a/m4a.h"
#include "game/chao.h"
#include "game/save.h"
#include "game/shared/stage/player.h"
#include "game/sa3/stage/stage.h"
#include "constants/animations.h"
#include "constants/songs.h"

#define HUD_SPKEY_COUNT_X (36)
#define HUD_SPKEY_COUNT_Y (40)

#define HUD_RING_ICON_X (48)
#define HUD_RING_ICON_Y (18)

#define HUD_GLYPH_TILE_COUNT 12

// Timer layout  :  DURATION_FRAMES M'SS"FF
#define HUD_CLOCK_LABEL_X    (DISPLAY_CENTER_X - 32)
#define HUD_CLOCK_LABEL_Y    (7)
#define HUD_CLOCK_MIN_X      (DISPLAY_CENTER_X - 10)
#define HUD_CLOCK_MIN_Y      (18)
#define HUD_CLOCK_TICK_X    (DISPLAY_CENTER_X - 3)
#define HUD_CLOCK_TICK_Y    (17)
#define HUD_CLOCK_SEC_TENS_X (DISPLAY_CENTER_X + 2)
#define HUD_CLOCK_SEC_TENS_Y (18)
#define HUD_CLOCK_SEC_ONES_X (DISPLAY_CENTER_X + 10)
#define HUD_CLOCK_SEC_ONES_Y (18)
#define HUD_CLOCK_DQUOTE_X   (DISPLAY_CENTER_X + 17)
#define HUD_CLOCK_DQUOTE_Y   (17)
#define HUD_CLOCK_CENTI_TENS_X  (DISPLAY_CENTER_X + 24)
#define HUD_CLOCK_CENTI_TENS_Y  (18)
#define HUD_CLOCK_CENTI_ONES_X  (DISPLAY_CENTER_X + 32)
#define HUD_CLOCK_CENTI_ONES_Y  (18)

#define HUD_ZONE_LABEL_X (DISPLAY_WIDTH - 128)
#define HUD_ZONE_LABEL_Y (DISPLAY_HEIGHT - 16)

#define HUD_LEAD_PORTRAIT_X  5
#define HUD_LEAD_PORTRAIT_Y  (DISPLAY_HEIGHT - 19)
#define HUD_PARTNER_PORTRAIT_X (HUD_LEAD_PORTRAIT_X + 10)
#define HUD_PARTNER_PORTRAIT_Y (DISPLAY_HEIGHT - 19)
#define HUD_LIVES_DIGITS_X (HUD_PARTNER_PORTRAIT_X + 21)
#define HUD_LIVES_DIGITS_Y (DISPLAY_HEIGHT - 4)

TaskNode *StageUi_Create(void);
void StageUi_Draw(void);
TaskNode *StageUiMultiPak_Create();
void StageUi_OnDestroy(TaskNode *);
void StageUi_TaskSlideIn();

static const TileLoadEntry sStageUiGlyphTiles[HUD_GLYPH_TILE_COUNT] = {
    { 2, ANIMATION_ASCII, ANIMATION_ASCII_CHAR('0') }, { 2, ANIMATION_ASCII, ANIMATION_ASCII_CHAR('1') },  { 2, ANIMATION_ASCII, ANIMATION_ASCII_CHAR('2') },
    { 2, ANIMATION_ASCII, ANIMATION_ASCII_CHAR('3') }, { 2, ANIMATION_ASCII, ANIMATION_ASCII_CHAR('4') },  { 2, ANIMATION_ASCII, ANIMATION_ASCII_CHAR('5') },
    { 2, ANIMATION_ASCII, ANIMATION_ASCII_CHAR('6') }, { 2, ANIMATION_ASCII, ANIMATION_ASCII_CHAR('7') },  { 2, ANIMATION_ASCII, ANIMATION_ASCII_CHAR('8') },
    { 2, ANIMATION_ASCII, ANIMATION_ASCII_CHAR('9') }, { 1, ANIMATION_ASCII, ANIMATION_ASCII_CHAR('\'') }, { 1, ANIMATION_ASCII, ANIMATION_ASCII_CHAR('\"') },
};
static const TileLoadEntry sEmeraldOverviewZoneNums[] = {
    { 2, ANIMATION_EMERALD_OVERVIEW_NUMBERS, 0 }, { 4, ANIMATION_EMERALD_OVERVIEW_NUMBERS, 1 }, { 4, ANIMATION_EMERALD_OVERVIEW_NUMBERS, 2 }, { 4, ANIMATION_EMERALD_OVERVIEW_NUMBERS, 3 },
    { 4, ANIMATION_EMERALD_OVERVIEW_NUMBERS, 4 }, { 4, ANIMATION_EMERALD_OVERVIEW_NUMBERS, 5 }, { 4, ANIMATION_EMERALD_OVERVIEW_NUMBERS, 6 },
};
static const TileLoadEntry sEmeraldOverviewEmeraldNums[] = {
    { 2, ANIMATION_EMERALD_OVERVIEW_NUMBERS, 0x07 }, { 2, ANIMATION_EMERALD_OVERVIEW_NUMBERS, 0x08 }, { 2, ANIMATION_EMERALD_OVERVIEW_NUMBERS, 0x09 }, { 2, ANIMATION_EMERALD_OVERVIEW_NUMBERS, 0x0A },
    { 4, ANIMATION_EMERALD_OVERVIEW_NUMBERS, 0x0B }, { 2, ANIMATION_EMERALD_OVERVIEW_NUMBERS, 0x0C }, { 2, ANIMATION_EMERALD_OVERVIEW_NUMBERS, 0x0D }, { 2, ANIMATION_EMERALD_OVERVIEW_NUMBERS, 0x0E },
    { 4, ANIMATION_EMERALD_OVERVIEW_NUMBERS, 0x0F }, { 2, ANIMATION_EMERALD_OVERVIEW_NUMBERS, 0x10 }, { 8, ANIMATION_EMERALD_OVERVIEW_NUMBERS, 0x11 },
};
static const TileLoadEntry sEmeraldOverviewEmeraldGotIcons[] = {
    { 4, ANIMATION_EMERALD_OVERVIEW_EMERALD_GOT_ICONS, 0 }, { 4, ANIMATION_EMERALD_OVERVIEW_EMERALD_GOT_ICONS, 1 }, { 4, ANIMATION_EMERALD_OVERVIEW_EMERALD_GOT_ICONS, 2 }, { 4, ANIMATION_EMERALD_OVERVIEW_EMERALD_GOT_ICONS, 3 },
    { 4, ANIMATION_EMERALD_OVERVIEW_EMERALD_GOT_ICONS, 4 }, { 4, ANIMATION_EMERALD_OVERVIEW_EMERALD_GOT_ICONS, 5 }, { 4, ANIMATION_EMERALD_OVERVIEW_EMERALD_GOT_ICONS, 6 },
};

extern const u8 kBonusTimerSecondDigits[61][2];
extern const s16 kBonusGameFrameTotalsByCount[61];
extern const u16 kBonusTimerMinuteFrames[61];
extern const u8 kBonusTimerFrameDigits[60][2];
extern const PointU16 *kStageRespawnPointsByLevel[LEVEL_ID_COUNT];

typedef struct {
    u16 goalX;
    u16 goalY;
    u8 progressAlongY;
} StageUiCourseGoal;

extern const StageUiCourseGoal *kStageUiCourseGoalByLevel[LEVEL_ID_COUNT];

typedef enum {
    STAGE_UI_EXT_NONE = 0,
    STAGE_UI_EXT_CHAO_PLAYGROUND = 1,
    STAGE_UI_EXT_MULTI_PAK = 2,
} StageUiExtType;

typedef struct {
    /* 0x000 */ u8 slideOffset;
    /* 0x001 */ StageUiExtType extraPanelMode;
    /* 0x004 */ SpriteInstance sprDigits[HUD_GLYPH_TILE_COUNT];
    /* 0x1E4 */ SpriteInstance sprIcons[4];
    /* 0x284 */ SpriteInstance sprLabelOrArrow[2];
} StageUiBase; /* 0x2D4 */

typedef struct {
    /* 0x000 */ StageUiBase base;
    /* 0x2D4 */ SpriteInstance sprZoneNumber;
    /* 0x2FC */ SpriteInstance sprChaoCount;
    /* 0x324 */ SpriteInstance sprEmeraldIcon;
} StageUiHud; /* 0x34C */

typedef struct {
    /* 0x000 */ StageUiBase base;
    /* 0x2D4 */ SpriteAffineParams tf;
    /* 0x2E0 */ SpriteInstance sprCharType;
    /* 0x308 */ SpriteInstance sprStartIcon;
    /* 0x330 */ SpriteInstance sprGoalFlag;
} StageUiMultiPak; /* 0x358 */

void StageUi_ForceSpriteReload();
void StageUiMultiPak_Draw(void);
void StageUi_TaskShow();
void StageUi_TaskSlideOut();
void StageUiMultiPak_TaskSlideIn();
void StageUiMultiPak_TaskShow();
void StageUiMultiPak_TaskSlideOut();
void StageUiMultiPak_PlaceArrow(s16 pid, SpriteInstance *s);
u8 StageUiMultiPak_IsPlayerOnScreen(s16 pid);

TaskNode *StageUi_Create(void)
{
    u8 patternsLifeIcon[PLAYABLE_COUNT] = { 0, 4, 2, 1, 3 };
    u8 patternsCharType[PLAYABLE_COUNT][PLAYABLE_COUNT] = {
        [CHARACTER_SONIC]    = {
            [CHARACTER_SONIC]    = (u8)-1, //
            [CHARACTER_CREAM]    = 0,      //
            [CHARACTER_TAILS]    = 0,      //
            [CHARACTER_KNUCKLES] = 0,      //
            [CHARACTER_AMY]      = 0       //
        },
        [CHARACTER_CREAM]    = {
            [CHARACTER_SONIC]    = 00, //
            [CHARACTER_CREAM]    = (u8)-1, //
            [CHARACTER_TAILS]    = 02, //
            [CHARACTER_KNUCKLES] = 01, //
            [CHARACTER_AMY]      = 02 //
        },
        [CHARACTER_TAILS]    = {
            [CHARACTER_SONIC]    = 00, //
            [CHARACTER_CREAM]    = 02, //
            [CHARACTER_TAILS]    = (u8)-1, //
            [CHARACTER_KNUCKLES] = 01, //
            [CHARACTER_AMY]      = 02 //
        },
        [CHARACTER_KNUCKLES] = {
            [CHARACTER_SONIC]    = 00, //
            [CHARACTER_CREAM]    = 01, //
            [CHARACTER_TAILS]    = 01, //
            [CHARACTER_KNUCKLES] = (u8)-1, //
            [CHARACTER_AMY]      = 01 //
        },
        [CHARACTER_AMY]      = {
            [CHARACTER_SONIC]    = 00, //
            [CHARACTER_CREAM]    = 02, //
            [CHARACTER_TAILS]    = 02, //
            [CHARACTER_KNUCKLES] = 01, //
            [CHARACTER_AMY]      = (u8)-1 //
        }
    };
    TaskNode *resultTask;
    PlayerActor *p;
    PlayerActor *partner;
    SpriteInstance *s;
    u8 i;
    StageUiHud *hud;
    void *tiles;

    if (gStageData.act == ACT_SLOT_BONUS_CAPSULE || gStageData.act == ACT_SLOT_BONUS_ENEMIES) {
        return NULL;
    }
    if (ACTIVE_PLAY_MODE == GAME_MODE_MP_MULTI_PACK) {
        return StageUiMultiPak_Create();
    }
    if (gStageData.mapId == 11) {
        resultTask = Tasks_Spawn(StageUi_TaskSlideIn, sizeof(StageUiHud), 0x2100U, 0U, StageUi_OnDestroy);
        hud = TASK_PAYLOAD(resultTask);
        hud->base.extraPanelMode = STAGE_UI_EXT_CHAO_PLAYGROUND;
    } else {
        resultTask = Tasks_Spawn(StageUi_TaskSlideIn, sizeof(StageUiBase), 0x2100U, 0U, StageUi_OnDestroy);
        hud = TASK_PAYLOAD(resultTask);
        hud->base.extraPanelMode = STAGE_UI_EXT_NONE;
    }
    hud->base.slideOffset = 0x10;
    tiles = (OBJ_VRAM0 + 0x3800);
    for (i = 0; i < (s32)ARRAY_COUNT(sStageUiGlyphTiles); i++) {
        s = &hud->base.sprDigits[i];
        s->tiles = tiles + ((i * 2) * TILE_SIZE_4BPP);
        s->animId = sStageUiGlyphTiles[i].animId;
        s->variant = sStageUiGlyphTiles[i].variant;
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(6);
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;
        s->frameFlags = 0;
    }
    tiles += (24 * TILE_SIZE_4BPP);

    p = PLAYER_FROM_SLOT_A(PLAYER_SLOT_A);
    partner = PLAYER_FROM_SLOT_A(PLAYER_SLOT_B);
    s = &hud->base.sprIcons[0];
    s->tiles = tiles;
    s->animId = ANIMATION_LIFE_ICONS;
    s->variant = patternsLifeIcon[p->identityBits.character];
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(5);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0;

    if (gStageData.zone == ZONE_INDEX_EXTRA) {
        s->variant = 5;
    }
    SpriteAnim_Step(s);
    tiles += 6 * TILE_SIZE_4BPP;

    s = &hud->base.sprIcons[1];
    s->tiles = tiles;
    s->animId = ANIMATION_LIFE_ICONS;
    s->variant = patternsLifeIcon[partner->identityBits.character];
    s->oamOrderBits = 0x180;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0;

    if (gStageData.zone == ZONE_INDEX_EXTRA) {
        s->variant = 6;
    }
    SpriteAnim_Step(s);

    tiles += 6 * TILE_SIZE_4BPP;
    if (ACTIVE_PLAY_MODE != GAME_MODE_MP_STORY_COOP) {
        s = &hud->base.sprIcons[2];
        s->tiles = tiles;
        s->animId = ANIMATION_UI_SPECIAL_KEY;
        s->variant = 0;
        s->oamOrderBits = 0x180;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->lastVariantId |= -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
        tiles += 4 * TILE_SIZE_4BPP;
    }

    s = &hud->base.sprIcons[3];
    s->tiles = tiles;
    s->animId = ANIMATION_UI_CHARACTER_TYPE;
    s->variant = patternsCharType[p->identityBits.character][partner->identityBits.character];
    s->oamOrderBits = 0x180;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId |= -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0;
    SpriteAnim_Step(s);

    tiles += 9 * TILE_SIZE_4BPP;

    s = &hud->base.sprLabelOrArrow[0];
    s->tiles = tiles;
    s->animId = 0x58D;
    s->variant = 0;
    s->oamOrderBits = 0x180;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId |= -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0;
    SpriteAnim_Step(s);

    s = &hud->base.sprLabelOrArrow[1];
    if ((gStageData.act < 3) && (gStageData.zone < 7)) {
        s->tiles = ANIM_VRAM_RESERVE(ANIMATION_ZONEX_NAME);
        s->animId = ANIMATION_ZONEX_NAME;
        s->variant = gStageData.zone;
        s->oamOrderBits = 0x180;
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->lastVariantId |= -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;
        s->frameFlags = 0;
        SpriteAnim_Step(s);
    } else {
        s->tiles = NULL;
    }

    if (hud->base.extraPanelMode == STAGE_UI_EXT_CHAO_PLAYGROUND) {
        s16 zone = gStageData.zone;
        s16 chaoCount = SaveGame_CountZoneChao(zone);
        s = &hud->sprZoneNumber;
        s->tiles = VramHeap_Acquire(sEmeraldOverviewZoneNums[zone].tileCount);
        s->animId = sEmeraldOverviewZoneNums[zone].animId;
        s->variant = sEmeraldOverviewZoneNums[zone].variant;
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(3);
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;
        s->frameFlags = 0;
        s->x = 160;
        s->y = 40;
        SpriteAnim_Step(s);

        s = &hud->sprChaoCount;
        s->tiles = VramHeap_Acquire(sEmeraldOverviewEmeraldNums[chaoCount].tileCount);
        s->animId = sEmeraldOverviewEmeraldNums[chaoCount].animId;
        s->variant = sEmeraldOverviewEmeraldNums[chaoCount].variant;
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(3);
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;
        s->frameFlags = 0;
        s->x = 180;
        s->y = 58;
        SpriteAnim_Step(s);

        s = &hud->sprEmeraldIcon;
        s->tiles = VramHeap_Acquire(sEmeraldOverviewEmeraldGotIcons[zone].tileCount);
        s->animId = sEmeraldOverviewEmeraldGotIcons[zone].animId;
        s->variant = sEmeraldOverviewEmeraldGotIcons[zone].variant;
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(3);
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;
        s->frameFlags = 0;
        s->x = 208;
        s->y = 58;
        SpriteAnim_Step(s);
    }
    return resultTask;
}

void StageUi_ForceSpriteReload(void)
{
    StageUiHud *hud = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s;

    u8 glyph;

    for (glyph = 0; glyph < (s32)ARRAY_COUNT(hud->base.sprDigits); glyph++) {
        s = &hud->base.sprDigits[glyph];
        s->lastVariantId = -1;
    }

    s = &hud->base.sprIcons[0];
    s->lastVariantId = -1;
    s = &hud->base.sprIcons[1];
    s->lastVariantId = -1;
    s = &hud->base.sprIcons[2];
    s->lastVariantId = -1;
    s = &hud->base.sprIcons[3];
    s->lastVariantId = -1;
    s = &hud->base.sprLabelOrArrow[0];
    s->lastVariantId = -1;
    s = &hud->base.sprLabelOrArrow[1];
    s->lastVariantId = -1;
}

// (99.5% reg-swap) https://decomp.me/scratch/kY8aP
void StageUi_Draw(void)
{
    StageSession *sd = &gStageData;
    s32 minutesDigit;
    s32 showSpecialKey = (s32)sd->actSpKeyTaken;
    s32 palId = 0;
    SpriteInstance *zoneNumSpr;
    SpriteInstance *chaoCountSpr;
    SpriteInstance *emeraldIconSpr;
    SpriteInstance *s;
    s16 ringCount;
    s32 ringsMod100;
    u8 ringsOnes;
    s32 timerSecs;
    s32 timerMins;
    s32 subSecondFrames;
    u16 timerFrames;
    u32 ringsPalId;
    u8 ringsHundreds;
    u8 ringsTens;
    s16 baseY;
    u8 lives;

    StageUiHud *hud = TASK_PAYLOAD(gRunningTask);
    baseY = hud->base.slideOffset;
    if (((gStageData.act > 2U) && ((u32)gStageData.zone <= 6U)) || (gStageData.zone == 7) || (gStageData.zone == 8)) {
        StageSession *sd = &gStageData;
        timerFrames = gStageData.stageClock;
        timerSecs = Div(timerFrames, 60);
        timerMins = Div(timerSecs, 60);
        minutesDigit = timerMins;
        timerSecs = timerSecs - kBonusGameFrameTotalsByCount[timerMins];
        subSecondFrames = (timerFrames - kBonusGameFrameTotalsByCount[timerSecs]) - kBonusTimerMinuteFrames[timerMins];
        if (sd->disableTimeLimit == 0) {
            if (sd->stageClock >= DURATION_FRAMES(9, 0)) {
                if (sd->timer & 0x10) {
                    palId = 1;
                }
            }

            if ((gStageData.stageClock > DURATION_FRAMES(9.666666, 0)) && (subSecondFrames == 0)) {
                m4aSongNumStart(SFX_STAGE_TIMER_WARNING);
            }
        }

        { /* Timer layout  :  DURATION_FRAMES M'SS"FF */
            // FF
            s = &hud->base.sprDigits[kBonusTimerFrameDigits[subSecondFrames][0] - 10];
            s->x = HUD_CLOCK_CENTI_TENS_X;
            s->y = HUD_CLOCK_CENTI_TENS_Y - baseY;
            SpriteAnim_Step(s);
            s->paletteSlot = palId;
            SpriteDraw_Emit(s);
            s->paletteSlot = 0;
            s = &hud->base.sprDigits[kBonusTimerFrameDigits[subSecondFrames][1] - 10];
            s->x = HUD_CLOCK_CENTI_ONES_X;
            s->y = HUD_CLOCK_CENTI_ONES_Y - baseY;
            SpriteAnim_Step(s);
            s->paletteSlot = palId;
            SpriteDraw_Emit(s);

            // "
            s->paletteSlot = 0;
            s = &hud->base.sprDigits[11];
            s->x = HUD_CLOCK_DQUOTE_X;
            s->y = HUD_CLOCK_DQUOTE_Y - baseY;
            SpriteAnim_Step(s);
            SpriteDraw_Emit(s);

            // MM
            s = &hud->base.sprDigits[kBonusTimerSecondDigits[timerSecs][0]];
            s->x = HUD_CLOCK_SEC_TENS_X;
            s->y = HUD_CLOCK_SEC_TENS_Y - baseY;
            SpriteAnim_Step(s);
            s->paletteSlot = palId;
            SpriteDraw_Emit(s);
            s->paletteSlot = 0;
            s = &hud->base.sprDigits[kBonusTimerSecondDigits[timerSecs][1]];
            s->x = HUD_CLOCK_SEC_ONES_X;
            s->y = HUD_CLOCK_SEC_ONES_Y - baseY;
            SpriteAnim_Step(s);
            s->paletteSlot = palId;
            SpriteDraw_Emit(s);

            // M'
            s->paletteSlot = 0;
            s = &hud->base.sprDigits[10];
            s->x = HUD_CLOCK_TICK_X;
            s->y = HUD_CLOCK_TICK_Y - baseY;
            SpriteAnim_Step(s);
            SpriteDraw_Emit(s);
            s = &hud->base.sprDigits[minutesDigit];
            s->x = HUD_CLOCK_MIN_X;
            s->y = HUD_CLOCK_MIN_Y - baseY;
            SpriteAnim_Step(s);
            s->paletteSlot = palId;
            SpriteDraw_Emit(s);

            // "DURATION_FRAMES"
            s->paletteSlot = 0;
            s = &hud->base.sprLabelOrArrow[0];
            s->x = HUD_CLOCK_LABEL_X;
            s->y = HUD_CLOCK_LABEL_Y - baseY;
            SpriteAnim_Step(s);
            SpriteDraw_Emit(s);
        }

        ringCount = gStageData.ringCount;
        ringsHundreds = (u8)Div(ringCount, 100);
        ringsMod100 = (s16)(ringCount - (ringsHundreds * 100));
        ringsTens = (u8)Div(ringsMod100, 10);
        ringsOnes = (u8)(ringsMod100 - (ringsTens * 10));

        {
            /* Ring Counter */
            s32 rings = gStageData.ringCount;
            ringsPalId = 0;
            if (rings == 0) {
                ringsPalId = (u32)(0 - (gStageData.timer & 0x10)) >> 0x1F;
            }
#ifndef NON_MATCHING // TODO: Fake-match
            asm("");
            asm("");
            asm("");
            asm("");
#endif
            s = &hud->base.sprDigits[ringsHundreds];
            s->x = HUD_RING_ICON_X - 8;
            s->y = 18 - baseY;
            SpriteAnim_Step(s);
            s->paletteSlot = (u8)ringsPalId;
            SpriteDraw_Emit(s);
            s->paletteSlot = 0;

            s = &hud->base.sprDigits[ringsTens];
            s->x = HUD_RING_ICON_X + 0;
            s->y = 18 - baseY;
            SpriteAnim_Step(s);

            s->paletteSlot = (u8)ringsPalId;
            SpriteDraw_Emit(s);
            s->paletteSlot = 0;
            s = &hud->base.sprDigits[ringsOnes];
            s->x = HUD_RING_ICON_X + 8;
            s->y = 18 - baseY;
            SpriteAnim_Step(s);
            s->paletteSlot = (u8)ringsPalId;
            SpriteDraw_Emit(s);
            s->paletteSlot = 0;
        }
    } else {
        if (ACTIVE_PLAY_MODE != GAME_MODE_MP_STORY_COOP) {
            s8 keyCount;
            showSpecialKey = 1;
            keyCount = ACTIVE_SAVE_PTR->keyCounts[gStageData.zone];
            s = &hud->base.sprDigits[keyCount];
            s->x = HUD_SPKEY_COUNT_X - baseY * 2;
            s->y = HUD_SPKEY_COUNT_Y;
            SpriteAnim_Step(s);
            SpriteDraw_Emit(s);
        } else {
            showSpecialKey = 0;
        }

        s = &hud->base.sprLabelOrArrow[1];
        if (s->tiles != NULL) {
            s->x = HUD_ZONE_LABEL_X;
            s->y = baseY + HUD_ZONE_LABEL_Y;
            SpriteAnim_Step(s);
            SpriteDraw_Emit(s);
        }

        if (hud->base.extraPanelMode == STAGE_UI_EXT_CHAO_PLAYGROUND) {
            zoneNumSpr = &hud->sprZoneNumber;
            SpriteAnim_Step(zoneNumSpr);
            SpriteDraw_Emit(zoneNumSpr);
            chaoCountSpr = &hud->sprChaoCount;
            SpriteAnim_Step(chaoCountSpr);
            SpriteDraw_Emit(chaoCountSpr);

            if (BIT_EXTRACT(ACTIVE_SAVE_PTR->emeraldMask, gStageData.zone)) {
                emeraldIconSpr = &hud->sprEmeraldIcon;
                SpriteAnim_Step(emeraldIconSpr);
                SpriteDraw_Emit(emeraldIconSpr);
            }
        }
    }
    if ((u32)(u8)(ACTIVE_PLAY_MODE - 3) > 1U) {
        lives = gStageData.lives;
        if (lives > 9) {
            lives = 9;
        }

        s = &hud->base.sprDigits[lives];
        s->x = HUD_LIVES_DIGITS_X;
        s->y = baseY + HUD_LIVES_DIGITS_Y;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }

    s = &hud->base.sprIcons[0];
    s->x = HUD_LEAD_PORTRAIT_X;
    s->y = baseY + HUD_LEAD_PORTRAIT_Y;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    s = &hud->base.sprIcons[1];
    s->x = HUD_PARTNER_PORTRAIT_X;
    s->y = baseY + HUD_PARTNER_PORTRAIT_Y;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    s = &hud->base.sprIcons[3];
    s->x = 8 - baseY * 2;
    s->y = 0;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    if (showSpecialKey != 0) {
        s = &hud->base.sprIcons[2];
        s->x = 11 - baseY * 2;
        s->y = 24;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

TaskNode *StageUiMultiPak_Create(void)
{
    u8 patternsLifeIcon[PLAYABLE_COUNT] = { 0, 4, 2, 1, 3 };
    u8 patternsCharType[PLAYABLE_COUNT][PLAYABLE_COUNT] = {
        [CHARACTER_SONIC]    = {
            [CHARACTER_SONIC]    = (u8)-1, //
            [CHARACTER_CREAM]    = 0,      //
            [CHARACTER_TAILS]    = 0,      //
            [CHARACTER_KNUCKLES] = 0,      //
            [CHARACTER_AMY]      = 0       //
        },
        [CHARACTER_CREAM]    = {
            [CHARACTER_SONIC]    = 00, //
            [CHARACTER_CREAM]    = (u8)-1, //
            [CHARACTER_TAILS]    = 02, //
            [CHARACTER_KNUCKLES] = 01, //
            [CHARACTER_AMY]      = 02 //
        },
        [CHARACTER_TAILS]    = {
            [CHARACTER_SONIC]    = 00, //
            [CHARACTER_CREAM]    = 02, //
            [CHARACTER_TAILS]    = (u8)-1, //
            [CHARACTER_KNUCKLES] = 01, //
            [CHARACTER_AMY]      = 02 //
        },
        [CHARACTER_KNUCKLES] = {
            [CHARACTER_SONIC]    = 00, //
            [CHARACTER_CREAM]    = 01, //
            [CHARACTER_TAILS]    = 01, //
            [CHARACTER_KNUCKLES] = (u8)-1, //
            [CHARACTER_AMY]      = 01 //
        },
        [CHARACTER_AMY]      = {
            [CHARACTER_SONIC]    = 00, //
            [CHARACTER_CREAM]    = 02, //
            [CHARACTER_TAILS]    = 02, //
            [CHARACTER_KNUCKLES] = 01, //
            [CHARACTER_AMY]      = (u8)-1 //
        }
    };
    TaskNode *resultTask;
    PlayerActor *p;
    PlayerActor *partner;
    SpriteInstance *s;
    u8 i, j;
    StageUiMultiPak *hud;
    void *tiles;

    resultTask = Tasks_Spawn(StageUiMultiPak_TaskSlideIn, sizeof(StageUiMultiPak), 0x2100U, 0U, NULL);
#if !defined(APPLY_ORIGINAL_BUGFIXES)
    // BUG: Assignment to uninitialized pointer
    hud->base.slideOffset = 0x10;
    hud = TASK_PAYLOAD(resultTask);
#else
    hud = TASK_PAYLOAD(resultTask);
    hud->base.slideOffset = 0x10;
#endif
    hud->base.extraPanelMode = STAGE_UI_EXT_MULTI_PAK;

    tiles = (OBJ_VRAM0 + 0x3800);
    for (i = 0; i < (s32)ARRAY_COUNT(hud->base.sprDigits); i++) {
        s = &hud->base.sprDigits[i];
        s->tiles = tiles + ((i * 2) * TILE_SIZE_4BPP);
        s->animId = sStageUiGlyphTiles[i].animId;
        s->variant = sStageUiGlyphTiles[i].variant;
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(6);
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;
        s->frameFlags = 0;
    }
    tiles += (24 * TILE_SIZE_4BPP);

    for (i = 0; i < (s32)ARRAY_COUNT(hud->base.sprIcons); i++) {
        p = &gPlayers[i];
        s = &hud->base.sprIcons[i];
        s->tiles = tiles;
        s->animId = ANIMATION_LIFE_ICONS;
        s->variant = patternsLifeIcon[p->identityBits.character];
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(5);
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->lastVariantId = -1;
        s->playbackRate = 0x10;
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = -1;
        s->frameFlags = 0;

        SpriteAnim_Step(s);
        tiles += 4 * TILE_SIZE_4BPP;
    }

    s = &hud->base.sprLabelOrArrow[0];
    s->tiles = tiles;
    s->animId = ANIMATION_INDICATOR_SONIC;
    s->variant = 0;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(5);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0x40000;

    SpriteAnim_Step(s);

    tiles += 4 * TILE_SIZE_4BPP;

    s = &hud->base.sprLabelOrArrow[1];
    s->tiles = tiles;
    s->animId = ANIMATION_INDICATOR_SONIC;
    s->variant = 1;
    s->oamOrderBits = 0x180;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId |= -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0x40000;
    SpriteAnim_Step(s);
    tiles += 4 * TILE_SIZE_4BPP;

    p = PLAYER_FROM_SLOT_A(PLAYER_SLOT_A);
    partner = PLAYER_FROM_SLOT_A(PLAYER_SLOT_B);
    s = &hud->sprCharType;
    s->tiles = tiles;
    s->animId = 0x58C;
    s->variant = patternsCharType[p->identityBits.character][partner->identityBits.character];
    s->oamOrderBits = 0x180;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0;
    SpriteAnim_Step(s);

    tiles += 9 * TILE_SIZE_4BPP;

    s = &hud->sprStartIcon;
    s->tiles = tiles;
    s->animId = 1515;
    s->variant = 0;
    s->oamOrderBits = 0x180;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId |= -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0;
    SpriteAnim_Step(s);

    tiles += 4 * TILE_SIZE_4BPP;

    s = &hud->sprGoalFlag;
    s->tiles = tiles;
    s->animId = 1514;
    s->variant = 0;
    s->oamOrderBits = 0x180;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId |= -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0;
    SpriteAnim_Step(s);

    return resultTask;
}

void StageUiMultiPak_ForceSpriteReload(void)
{
    SpriteInstance *s;
    u8 glyph;
    u8 i;

    StageUiMultiPak *hud = TASK_PAYLOAD(gRunningTask);

    for (glyph = 0; glyph < (s32)ARRAY_COUNT(hud->base.sprDigits); glyph++) {
        s = &hud->base.sprDigits[glyph];
        s->lastVariantId = -1;
    }

    for (i = 0; i < (s32)ARRAY_COUNT(hud->base.sprIcons); i++) {
        s = &hud->base.sprIcons[i];
        s->lastVariantId = -1;
    }

    for (i = 0; i < (s32)ARRAY_COUNT(hud->base.sprLabelOrArrow); i++) {
        s = &hud->base.sprLabelOrArrow[i];
        s->lastVariantId = -1;
    }

    s = &hud->sprCharType;
    s->lastVariantId = -1;
    s = &hud->sprStartIcon;
    s->lastVariantId = -1;
    s = &hud->sprGoalFlag;
    s->lastVariantId = -1;
}

void StageUiMultiPak_Draw(void)
{
    s32 minutes;
    s32 seconds;
    s8 ringsOnes;
    u32 timerPalId;
    s32 startX;
    s32 startY;
    s16 baseY;
    PlayerActor *player;
    SpriteInstance *s;
    s16 ringCount;
    s32 ringsMod100;
    s16 pid;
    s32 subSecondFrames;
    s32 progressX;
    s32 distFromStart;
    s32 courseLength;
    s8 ringsTens;
    s8 ringsHundreds;
    s32 timer;
    u32 palId;
    s32 rowYThenAxis;
    u32 max;
    u32 levelTimer;
    const PointU16 *startPos;
    const StageUiCourseGoal *goal;
    StageUiMultiPak *hud = TASK_PAYLOAD(gRunningTask);

    baseY = hud->base.slideOffset;
    timer = gStageData.stageClock;
    seconds = Div(timer, 60);
    minutes = Div(seconds, 60);
    seconds -= kBonusGameFrameTotalsByCount[minutes];
    timer -= kBonusGameFrameTotalsByCount[seconds];
    subSecondFrames = timer - kBonusTimerMinuteFrames[minutes];
    levelTimer = gStageData.stageClock;
    max = DURATION_FRAMES(9, 0);
    timerPalId = 0;
    if (levelTimer > max) {
        timerPalId = (u32)(0 - (gStageData.timer & 0x10)) >> 0x1F;
    }
    if (((u32)gStageData.stageClock > 0x87EFU) && (subSecondFrames == 0)) {
        m4aSongNumStart(SFX_STAGE_TIMER_WARNING);
    }
    s = &hud->base.sprDigits[kBonusTimerFrameDigits[subSecondFrames][0] - 10];
    s->x = 0x90;
    {
        s32 y = 18;
        rowYThenAxis = y - baseY;
    }
    s->y = rowYThenAxis;
    SpriteAnim_Step(s);
    s->paletteSlot = timerPalId;
    SpriteDraw_Emit(s);
    s->paletteSlot = 0;
    s = &hud->base.sprDigits[kBonusTimerFrameDigits[subSecondFrames][1] - 10];
    s->x = 0x98;
    s->y = rowYThenAxis;
    SpriteAnim_Step(s);
    s->paletteSlot = timerPalId;
    SpriteDraw_Emit(s);
    s->paletteSlot = 0;
    s = &hud->base.sprDigits[11];
    s->x = 0x89;
    s->y = 17 - baseY;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
    s = &hud->base.sprDigits[kBonusTimerSecondDigits[seconds][0]];
    s->x = 0x7A;
    s->y = rowYThenAxis;
    SpriteAnim_Step(s);
    s->paletteSlot = timerPalId;
    SpriteDraw_Emit(s);
    s->paletteSlot = 0;
    s = &hud->base.sprDigits[kBonusTimerSecondDigits[seconds][1]];
    s->x = 0x82;
    s->y = rowYThenAxis;
    SpriteAnim_Step(s);
    s->paletteSlot = timerPalId;
    SpriteDraw_Emit(s);
    s->paletteSlot = 0;
    s = &hud->base.sprDigits[10];
    s->x = 0x75;
    s->y = 17 - baseY;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
    s = &hud->base.sprDigits[minutes];
    s->x = 0x6E;
    s->y = rowYThenAxis;
    SpriteAnim_Step(s);
    s->paletteSlot = timerPalId;
    SpriteDraw_Emit(s);
    s->paletteSlot = 0;
    ringCount = gStageData.ringCount;
    ringsHundreds = (s8)Div(ringCount, 100);
    ringsMod100 = (s16)(ringCount - (ringsHundreds * 100));
    ringsTens = (s8)Div(ringsMod100, 10);
    ringsOnes = (ringsMod100 - (ringsTens * 10));
    {
        s32 rings = gStageData.ringCount;
        palId = 0;
        if (rings == 0) {
            palId = (u32)(0 - (gStageData.timer & 0x10)) >> 0x1F;
        }
    }
    s = &hud->base.sprDigits[ringsHundreds];
    s->x = 40;
    s->y = rowYThenAxis;
    SpriteAnim_Step(s);
    s->paletteSlot = (u8)palId;
    SpriteDraw_Emit(s);
    s->paletteSlot = 0;
    s = &hud->base.sprDigits[ringsTens];
    s->x = 0x30;
    s->y = rowYThenAxis;
    SpriteAnim_Step(s);
    s->paletteSlot = (u8)palId;
    SpriteDraw_Emit(s);
    s->paletteSlot = 0;
    s = &hud->base.sprDigits[ringsOnes];
    s->x = 0x38;
    s->y = rowYThenAxis;
    SpriteAnim_Step(s);
    s->paletteSlot = (u8)palId;
    SpriteDraw_Emit(s);
    s->paletteSlot = 0;
    startPos = kStageRespawnPointsByLevel[gStageData.mapId];
    startX = startPos->x;
    startY = startPos->y;

    {
        s32 goalX;
        s32 goalY;
        goal = kStageUiCourseGoalByLevel[gStageData.mapId];
        goalX = goal->goalX;
        goalY = goal->goalY;
        rowYThenAxis = goal->progressAlongY;
        if (goal->progressAlongY == 0) {
            courseLength = goalX - startPos->x;
        } else {
            courseLength = goalY - startY;
        }
    }

    for (pid = 0; pid < MULTI_SIO_PLAYERS_MAX; pid++) {
        s = &hud->base.sprIcons[pid];
        player = &gPlayers[pid];

        if ((player->identityBits.inputSource > 0) && (player->identityBits.inputSource < 4)) {
            if (rowYThenAxis == 0) {
                distFromStart = (player->qWorldX >> 8) - startX;
            } else {
                distFromStart = (player->qWorldY >> 8) - startY;
            }
            progressX = Div(distFromStart * 224, courseLength);

            if (progressX >= 0) {
                if (progressX > 224) {
                    progressX = 224;
                }
            } else {
                progressX = 0;
            }
            s->x = progressX + 8;
            s->y = baseY + 0x8D;
            s->paletteSlot = 0;
            SpriteAnim_Step(s);
            SpriteDraw_Emit(s);
        }

        if ((gStageData.playerIndex != pid) && (player->identityBits.inputSource == 3) && ((StageUiMultiPak_IsPlayerOnScreen(pid) << 0x18) == 0)) {
            if (gStageData.playerIndex == player->identityBits.partnerIndex) {
                s = &hud->base.sprLabelOrArrow[0];
            } else {
                s = &hud->base.sprLabelOrArrow[1];
            }
            StageUiMultiPak_PlaceArrow(pid, s);
            SpriteAnim_Step(s);
            SpriteDraw_Emit(s);
        }
    }

    s = &hud->sprCharType;
    s->x = 8 - (u16)baseY * 2;
    s->y = 0;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    s = &hud->sprStartIcon;
    s->x = 8 - (u16)baseY * 2;
    s->y = 154;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    s = &hud->sprGoalFlag;
    s->x = (u16)baseY * 2 + 232;
    s->y = 150;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void StageUiMultiPak_PlaceArrow(s16 pid, SpriteInstance *s)
{
    StageUiMultiPak *unusedHud;
    PlayerActor *target;
    PlayerActor *localPlayer;
    s16 dx;
    s16 dy;

    StageUiMultiPak *hud = TASK_PAYLOAD(gRunningTask);

    localPlayer = &gPlayers[gStageData.playerIndex];
    target = &gPlayers[pid];
    dx = I(localPlayer->qWorldX - target->qWorldX);
    dy = I(localPlayer->qWorldY - target->qWorldY);
    s->paletteSlot = (u8)(u16)pid;
    s->frameFlags = gAffineSlotNext | 0x40020;
    gAffineSlotNext += 1;
    hud->tf.rotation = (Sprite_CalcVectorAngle(dy >> 2, dx >> 2) - Q(1)) & TRIG_INDEX_MASK;
    dx = -dx;
    dx = dx + (I(localPlayer->qWorldX) - gCameraState.x);
    dy = -dy;
    dy = dy + (I(localPlayer->qWorldY) - gCameraState.y);

    if (dx < 16) {
        dx = 0x10;
    } else if ((s32)dx > 0xE0) {
        dx = 0xE0;
    }

    if ((s32)dy <= 0x17) {
        dy = 0x18;
    } else if ((s32)dy > 0x80) {
        dy = 0x80;
    }
    hud->tf.x = dx;
    hud->tf.y = dy;
    hud->tf.qScaleX = Q(1);
    hud->tf.qScaleY = Q(1);
    SpriteXform_Apply(s, &hud->tf);
}

void StageUi_OnDestroy(TaskNode *t)
{
    StageUiHud *hud = TASK_PAYLOAD(t);

    if (hud->base.sprLabelOrArrow[1].tiles != NULL) {
        VramHeap_Release(hud->base.sprLabelOrArrow[1].tiles);
    }
    if (hud->base.extraPanelMode == STAGE_UI_EXT_CHAO_PLAYGROUND) {
        VramHeap_Release(hud->sprZoneNumber.tiles);
        VramHeap_Release(hud->sprChaoCount.tiles);
        VramHeap_Release(hud->sprEmeraldIcon.tiles);
    }
}

void StageUi_TaskShow(void)
{
    struct TaskNode *t = gRunningTask;
    StageUi_Draw();
    if (gStageData.hudHidden != 0) {
        gRunningTask->entryFn = StageUi_TaskSlideOut;
    }
}

void StageUi_TaskSlideOut(void)
{
    StageUiMultiPak *hud = TASK_PAYLOAD(gRunningTask);

    if (hud->base.slideOffset < 16) {
        hud->base.slideOffset++;
        StageUi_Draw();
    }
    if (gStageData.hudHidden == 0) {
        StageUi_ForceSpriteReload();
        gRunningTask->entryFn = StageUi_TaskSlideIn;
    }
}

void StageUi_TaskSlideIn(void)
{
    StageUiMultiPak *hud = TASK_PAYLOAD(gRunningTask);

    if (--hud->base.slideOffset == 0) {
        gRunningTask->entryFn = StageUi_TaskShow;
    }
    StageUi_Draw();
}

void StageUiMultiPak_TaskSlideIn(void)
{
    StageUiMultiPak *hud = TASK_PAYLOAD(gRunningTask);

    if (--hud->base.slideOffset == 0) {
        gRunningTask->entryFn = StageUiMultiPak_TaskShow;
    }
    StageUiMultiPak_Draw();
}

void StageUiMultiPak_TaskShow(void)
{
    StageUiMultiPak_Draw();

    if (gStageData.hudHidden != 0) {
        gRunningTask->entryFn = StageUiMultiPak_TaskSlideOut;
    }
}

void StageUiMultiPak_TaskSlideOut(void)
{
    StageUiMultiPak *hud;
    u8 unusedByte;

    hud = TASK_PAYLOAD(gRunningTask);
    if (hud->base.slideOffset < 16) {
        hud->base.slideOffset++;
        StageUiMultiPak_Draw();
    }
    if (gStageData.hudHidden == 0) {
        StageUiMultiPak_ForceSpriteReload();
        gRunningTask->entryFn = StageUiMultiPak_TaskSlideIn;
    }
}

u8 StageUiMultiPak_IsPlayerOnScreen(s16 pid)
{
    PlayerActor *p;
    SpriteInstanceHb2 *s;

    p = &gPlayers[pid];
    s = &p->bodyDraw->s;

    if ((u32)(u16)(s->x - 1) <= 0xEEU) {
        s16 y = s->y;
        if ((y > 0) && (s->y < DISPLAY_HEIGHT)) {
            return 1;
        }
    }
    return 0;
}
