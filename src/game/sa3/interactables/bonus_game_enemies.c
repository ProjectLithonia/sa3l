#include <string.h> // memcpy
#include "global.h"
#include "core.h"
#include "flags.h"
#include "malloc_vram.h"
#include "stage_entry.h"
#include "game/game_over.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/shared/stage/terrain_collision.h"
#include "game/sa3/stage/stage.h"
#include "game/screen_fade.h"
#include "game/interactables/bonus_game_ui.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"
#include "constants/zones.h"

#define KILL_BAR_SLOTS 8
#define KILL_BAR_FRAME_BYTES       (ANIM_TILE_BUDGET(ANIMATION_BONUS_UI_BAR) * TILE_SIZE_4BPP)
#define KILL_BAR_TOTAL_WIDTH              (KILL_BAR_SLOTS * ANIMATION_BONUS_UI_BAR_WIDTH)
// NOTE: Technically this is offset by (ANIMATION_BONUS_UI_BAR_WIDTH / 2)
#define KILL_BAR_START_X ((DISPLAY_CENTER_X - (KILL_BAR_TOTAL_WIDTH / 2)) + ANIMATION_BONUS_UI_BAR_WIDTH)

#define HUD_LIFE_ICON_P1_X      95
#define HUD_LIFE_ICON_P1_Y      78
#define HUD_LIFE_ICON_P2_X      105
#define HUD_LIFE_ICON_P2_Y      78
#define HUD_LIFE_PANEL_X     108
#define HUD_LIFE_PANEL_Y     85
#define HUD_LIFE_DIGIT_X 150
#define HUD_LIFE_DIGIT_Y 85
#define HUD_LIFE_TIMES_X      138
#define HUD_LIFE_TIMES_Y      86
#define HUD_COUNTDOWN_X   DISPLAY_CENTER_X
#define HUD_COUNTDOWN_Y   DISPLAY_CENTER_Y

typedef struct {
    /* 0x00 */ SpriteInstance s;
    /* 0x28 */ s32 qVelY;
    /* 0x2C */ s32 qPosY;
    /* 0x30 */ s16 worldX;
    /* 0x32 */ s16 worldY;
    /* 0x34 */ u8 gravityFlipped;
} BonusFlowerEntity;

typedef struct {
    /* 0x000 */ EntitySpawnRef base;
    /* 0x00C */ u8 savedInputSources[4];
    /* 0x010 */ s16 timer;
    /* 0x012 */ s16 phaseTimer;
    /* 0x014 */ u8 extraLivesLeft;
    /* 0x015 */ u8 lifeTickTimer;
    /* 0x016 */ s8 prevDefeatedCount;
    /* 0x017 */ u8 bannerTimer;
    /* 0x018 */ SpriteInstance timerSprites[21];
    /* 0x360 */ SpriteInstance countdownSprite;
    /* 0x388 */ SpriteInstance killBarSprites[KILL_BAR_SLOTS];
    /* 0x4C8 */ SpriteInstance lifeIconSpriteP1;
    /* 0x4F0 */ SpriteInstance lifeIconSpriteP2;
    /* 0x518 */ SpriteInstance lifeBackdropSprite;
    /* 0x540 */ SpriteInstance lifeTimesSprite;
    /* 0x568 */ SpriteInstance lifeDigitSprite;
    /* 0x590 */ ScreenFadeState screenFade;
} BonusGameHud;

void BonusGameHud_TaskIntro(void);
void BonusGameUI_OnDestroy(struct TaskNode *);
void BonusFlower_TaskLanded(void);
void BonusGameUI_ApplyIntroDistortion(s16);
void BonusGameUI_TaskCountdown(void);
void BonusGameUI_TaskPlaying(void);
void BonusGameUI_TaskTimeUp(void);
void BonusGameUI_TaskExitTimeUp(void);
void BonusGameUI_TaskResultsDelay(void);
void BonusGameUI_TaskExitSuccess(void);
void BonusGameUI_InitCountdownSprite(SpriteInstance *s);
void BonusGameUI_DisplayHud(void);
void BonusGameUI_DisplayLifeCounter(void);
void BonusGameUI_TaskPlayerDied(void);
void BonusGameUI_DisplayBanner(bool32 param0);

// TODO: Merge ia_bonus_capsule and bonus_game_UI?
extern void BonusCapsule_InitTimerDigitSprite(SpriteInstance *, u8 i, void *tiles);

// const TileLoadEntry kBonusBannerTiles[7] = {
//     [0] = {ANIMATION_BONUS_STATUS_TEXT, 0},
//     [1] = {ANIMATION_BONUS_STATUS_TEXT, 1},
//     [2] = {ANIMATION_BONUS_STATUS_TEXT, 2},
//     [3] = {ANIMATION_BONUS_STATUS_TEXT, 3},
//     [4] = {ANIMATION_BONUS_COUNTDOWN_DIGIT, 0},
//     [5] = {ANIMATION_BONUS_COUNTDOWN_DIGIT, 1},
//     [6] = {ANIMATION_BONUS_COUNTDOWN_DIGIT, 2},
// };
extern const TileLoadEntry kBonusBannerTiles[7];
// const u8 kBonusEnemiesLifeIconVariants[5] = {
//      [PLAYABLE_SONIC] = 0,
//      [PLAYABLE_CREAM] = 4,
//      [PLAYABLE_TAILS] = 2,
//      [PLAYABLE_KNUCKLES] = 1,
//      [PLAYABLE_AMY] = 3,
//  };
extern const u8 kBonusEnemiesLifeIconVariants[5];

void BonusFlower_TaskFall(void);
void BonusFlower_OnDestroy(struct TaskNode *);

void BonusFlower_Create(s16 worldX, s16 worldY, s32 UNUSED character)
{
    struct TaskNode *t = Tasks_Spawn(BonusFlower_TaskFall, sizeof(BonusFlowerEntity), 0x2100, 0, BonusFlower_OnDestroy);
    BonusFlowerEntity *flower = TASK_PAYLOAD(t);

    PlayerActor *p = &gPlayers[gStageData.playerIndex];
    flower->worldX = worldX;
    flower->worldY = worldY;
    flower->qPosY = Q(worldY);

    if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
        flower->gravityFlipped = 1;
        flower->qVelY = +Q(3);
    } else {
        flower->gravityFlipped = 0;
        flower->qVelY = -Q(3);
    }
    StageAudio_PlaySong(SFX_POOF);

    flower->s.tiles = ANIM_VRAM_RESERVE(ANIMATION_BONUS_UI_FLOWER);
    flower->s.oamOrderBits = SPRITE_OAM_ORDER_BITS(22);
    flower->s.animId = ANIMATION_BONUS_UI_FLOWER;
    flower->s.variant = 0;
    flower->s.qFrameTimer = Q(0);
    flower->s.lastVariantId = -1;
    flower->s.playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    flower->s.paletteSlot = 0;
    flower->s.x = I(flower->worldX); // TODO: This doesn't make sense... should be qUnk28
    flower->s.y = I(flower->worldY); // TODO: This doesn't make sense... should be qUnk2C
    flower->s.frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);

    if (!(p->moveState & MOVE_FLAG_IGNORE_INPUT)) {
        gBonusGameDefeatedCount++;
    }
}

void BonusGameUI_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t;
    BonusGameHud *ui;
    ScreenFadeState *fade;
    SpriteInstance *s;
    void *tiles;
    u8 i;

    gBonusGameDefeatedCount = FALSE;
    t = Tasks_Spawn(BonusGameHud_TaskIntro, sizeof(BonusGameHud), 0x2100, 0, BonusGameUI_OnDestroy);
    ui = TASK_PAYLOAD(t);
    fade = &ui->screenFade;

    ui->base.regionX = regionX;
    ui->base.regionY = regionY;
    ui->base.placement = me;
    ui->base.savedPlacementX = me->x;
    ui->base.id = id;

    ui->prevDefeatedCount = 0;
    ui->phaseTimer = 216;
    ui->timer = DURATION_FRAMES(1, 0);
    ui->bannerTimer = 60;

    ui->lifeIconSpriteP1.tiles = NULL;
    ui->extraLivesLeft = 0;
    ui->lifeTickTimer = 0;

    for (i = 0; i < 4; i++) {
        ui->savedInputSources[i] = gPlayers[i].identityBits.inputSource;

        if (gPlayers[i].identityBits.inputSource != 3)
            gPlayers[i].identityBits.inputSource = 1;
    }

    fade->windowId = 0;
    fade->flags = FADE_OPT_BIT1;
    fade->level = Q(0);
    fade->speed = Q(0.5);
    fade->blendCtrlValue = (BLDCNT_EFFECT_DARKEN | BLDCNT_TGT1_ALL);
    fade->blendAlphaValue = 0;

    MARK_PLACEMENT_SPAWNED(me);

    ScreenFade_ApplyRegisters(&ui->screenFade);

    BonusGameUI_InitCountdownSprite(&ui->countdownSprite);

    for (i = 0; i < (s32)ARRAY_COUNT(ui->timerSprites); i++) {
        BonusCapsule_InitTimerDigitSprite(&ui->timerSprites[i], i, ui->timerSprites[0].tiles);
    }

    tiles = VramHeap_Acquire(ARRAY_COUNT(ui->killBarSprites) * ANIM_TILE_BUDGET(ANIMATION_BONUS_UI_BAR));

    for (i = 0; i < (s32)ARRAY_COUNT(ui->killBarSprites); i++) {
        SpriteInstance *s = &ui->killBarSprites[i];

        s->tiles = tiles + (i * KILL_BAR_FRAME_BYTES);
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(0);
        s->animId = ANIMATION_BONUS_UI_BAR;
        s->variant = 0;
        s->qFrameTimer = 0;
        s->lastVariantId = -1;
        s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
        s->paletteSlot = 0;
        s->x = KILL_BAR_START_X + i * ANIMATION_BONUS_UI_BAR_WIDTH;
        s->y = DISPLAY_HEIGHT - 10;
        s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 0);
        SpriteAnim_Step(s);
    }

    gStageData.stageState = STAGE_STATE_WAIT_START;
}

void BonusFlower_TaskFall(void)
{
    s32 groundDist = 0;
    BonusFlowerEntity *flower = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &flower->s;
    s32 checkY;

    if (flower->gravityFlipped == 0) {
        flower->qVelY += Q(0.1875);
        flower->qPosY += flower->qVelY;
        FRAME_BIT_LOWER(s, Y_FLIP);

        checkY = Q(flower->worldY + 16);
        if (flower->qPosY >= checkY) {
            groundDist = Terrain_MeasureTileDistance(I(flower->qPosY), flower->worldX, 1, +8, Terrain_ProbeTileAlongY);
        }
    } else {
        flower->qVelY -= Q(0.1875);
        flower->qPosY += flower->qVelY;
        FRAME_BIT_RAISE(s, Y_FLIP);

        checkY = Q(flower->worldY - 16);
        if (flower->qPosY <= checkY) {
            groundDist = Terrain_MeasureTileDistance(I(flower->qPosY), flower->worldX, 1, -8, Terrain_ProbeTileAlongY);
        }
    }

    if (groundDist < 0) {
        flower->qPosY += Q(groundDist + 2);
        flower->qVelY = 0;
        s->variant = 1;
        s->lastVariantId = -1;
        StageAudio_PlaySong(SFX_BONUS_DEFEATED_ENEMY);
        gRunningTask->entryFn = BonusFlower_TaskLanded;
    }

    s->x = flower->worldX - gCameraState.x;
    s->y = I(flower->qPosY) - gCameraState.y;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void BonusFlower_TaskLanded(void)
{
    s32 res = 0;
    BonusFlowerEntity *flower = TASK_PAYLOAD(gRunningTask);
    s8 yAdjust;
    SpriteInstance *s = &flower->s;
    s32 checkY;

    if (flower->gravityFlipped == 0) {
        FRAME_BIT_LOWER(s, Y_FLIP);

        res = +Terrain_MeasureTileDistance(I(flower->qPosY), flower->worldX, 1, +8, Terrain_ProbeTileAlongY);
    } else {
        FRAME_BIT_RAISE(s, Y_FLIP);

        res = -Terrain_MeasureTileDistance(I(flower->qPosY), flower->worldX, 1, -8, Terrain_ProbeTileAlongY);
    }

    if (ABS(res) > 1) {
        flower->qPosY += Q(res);
        yAdjust = 0;
    } else {
        yAdjust = res;
    }

    s->x = flower->worldX - gCameraState.x;
    s->y = (I(flower->qPosY) - gCameraState.y) + yAdjust;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void BonusGameUI_TaskFadeIn(void)
{
    BonusGameHud *ui = TASK_PAYLOAD(gRunningTask);
    u8 i;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = PLAYER_FROM_SLOT_B(i);

        p->moveState |= MOVE_FLAG_IGNORE_INPUT;
    }

    if (ui->phaseTimer != 0) {
        ui->phaseTimer--;

        ScreenFade_ApplyRegisters(&ui->screenFade);
    } else if (ScreenFade_Advance(&ui->screenFade) == FADE_STATE_DONE) {
        ui->phaseTimer = 216;
        gRunningTask->entryFn = BonusGameHud_TaskIntro;
    }

    BonusGameUI_DisplayHud();
}

void BonusGameHud_TaskIntro(void)
{
    BonusGameHud *ui = TASK_PAYLOAD(gRunningTask);
    u8 i;

    gDisplayControl |= DISPCNT_BG0_ON;
    gStageData.stageState = STAGE_STATE_INTRO;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = PLAYER_FROM_SLOT_B(i);
        p->moveState |= MOVE_FLAG_IGNORE_INPUT;
        p->identityBits.animPattern = 0;
        p->qSpeedAirX = 0;
        p->qSpeedAirY = 0;
        p->qSpeedGround = 0;
        p->heldKeys = 0;
    }

    if (--ui->phaseTimer == 0) {
        gDisplayControl &= ~DISPCNT_BG0_ON;
        gCoreFlags &= ~SYS_FLAG_HBLANK_BUFFER_COPY;

        ui->phaseTimer = 180;
        gRunningTask->entryFn = BonusGameUI_TaskCountdown;
    } else {
        u16 value;

        if (216 - ui->phaseTimer <= 48) {
            value = (216 - ui->phaseTimer);
        } else if (ui->phaseTimer <= 48) {
            value = (ui->phaseTimer);
        } else {
            value = 48;
        }
        BonusGameUI_ApplyIntroDistortion(value);
    }

    BonusGameUI_DisplayHud();
}

// (100.00%)
void BonusGameUI_ApplyIntroDistortion(s16 param0)
{
    s16 rowsWritten = 0;
    s16 halfBand;
    s16 lowerBand;
    s32 stage;
    s16 i;
    s16 *ptr;
    s16 c72;

    if (param0 < 16) {
        stage = 0;

        if (param0 < 2) {
            param0 = 2;
        }

        halfBand = (param0 * 3) / 2u;
    } else {
        if (param0 > 24) {
            param0 = 24;
        }

        stage = 1;

        halfBand = 24;

        lowerBand = (param0 * 4) - 64;
    }

    gCoreFlags |= SYS_FLAG_HBLANK_BUFFER_COPY;

    gHBlankDmaDest = (void *)&REG_BG0VOFS;
    gHBlankDmaBytes = 2;

    ptr = (s16 *)gHBlankScrollFront;
#ifdef APPLY_ORIGINAL_BUGFIXES
    if (ptr)
#endif
    {
        for (i = 0; i < DISPLAY_HEIGHT; i += 2) {
            *ptr++ = -i;
        }
    }

    c72 = 72;
    ptr = (s16 *)gHBlankScrollFront;
    ptr = (s16 *)((void *)ptr + (c72 - halfBand) * 2);
    for (i = 0; i < 6; i++, rowsWritten++) {
        *ptr++ = halfBand - 64;
    }

    for (i = c72 - halfBand; i < c72 + halfBand; i++, rowsWritten++) {
        *ptr++ = (i % 4u) - (i - 32);
    }

    ptr = (s16 *)gHBlankScrollFront;
    ptr = (s16 *)((void *)ptr + (c72 + halfBand) * 2);
    for (i = 0; i < 6; i++, rowsWritten++) {
        *ptr++ = -24 - halfBand;
    }

    if (stage == 0) {
        for (; rowsWritten < DISPLAY_HEIGHT; rowsWritten++) {
            *ptr++ = 0;
        }
    } else {
#ifndef NON_MATCHING
        // TODO: Fake-match (2-reg swap r2/r3 in else loop)
        asm volatile(
            "mov r1, %1\n\t"
            "ldr %0, [r1]\n\t"
            "mov r3, %2\n\t"
            "lsl r2, r3, #16\n\t"
            "asr r1, r2, #16\n\t"
            "mov r0, #94\n\t"
            "sub r0, r0, r1\n\t"
            "lsl r0, r0, #1\n\t"
            "add %0, %0, r0\n\t"
            "mov r3, #0\n\t"
            "cmp r3, r1\n\t"
            "bge 2f\n"
            "1:\n\t"
            "asr r1, r2, #16\n\t"
            "add r0, r1, #0\n\t"
            "sub r0, #80\n\t"
            "strh r0, [%0]\n\t"
            "add %0, #2\n\t"
            "lsl r0, r3, #16\n\t"
            "mov r3, #128\n\t"
            "lsl r3, r3, #9\n\t"
            "add r0, r0, r3\n\t"
            "lsr r3, r0, #16\n\t"
            "asr r0, r0, #16\n\t"
            "cmp r0, r1\n\t"
            "blt 1b\n"
            "2:"
            : "=&l"(ptr)
            : "r"(&gHBlankScrollFront), "r"(lowerBand)
            : "r0", "r1", "r2", "r3"
        );
#else
        ptr = (s16 *)gHBlankScrollFront;
        ptr = (s16 *)((void *)ptr + (94 - lowerBand) * 2);
        for (i = 0; i < lowerBand; i++) {
            *ptr++ = lowerBand - 80;
        }
#endif
    }
}

void BonusGameUI_TaskCountdown(void)
{
    BonusGameHud *ui = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &ui->countdownSprite;
    PlayerActor *p;
    u8 i;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = PLAYER_FROM_SLOT_B(i);

        p->moveState |= MOVE_FLAG_IGNORE_INPUT;
        p->identityBits.animPattern = 0;
        p->qSpeedAirX = 0;
        p->qSpeedAirY = 0;
        p->qSpeedGround = 0;
        p->heldKeys = 0;
    }

    if (--ui->phaseTimer == 0) {
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            p = PLAYER_FROM_SLOT_B(i);

            p->moveState &= ~MOVE_FLAG_IGNORE_INPUT;
        }

        // "START!"
        s->animId = kBonusBannerTiles[0].animId;
        s->variant = kBonusBannerTiles[0].variant;
        s->lastVariantId = -1;

        ui->bannerTimer = 128;

        for (i = 0; i < (s32)ARRAY_COUNT(ui->savedInputSources); i++) {
            gPlayers[i].identityBits.inputSource = ui->savedInputSources[i];
            gPlayers[i].idleLookTimer = DURATION_FRAMES(0, 6);
        }

        gRunningTask->entryFn = BonusGameUI_TaskPlaying;
        gRunningTask->entryFn();

        gStageData.stageState = STAGE_STATE_PLAYING;
        gStageData.hudHidden = 1;
        return;
    } else if (ui->phaseTimer == 120) {
        ui->bannerTimer = 60;

        // "2"
        s->animId = kBonusBannerTiles[5].animId;
        s->variant = kBonusBannerTiles[5].variant;
        s->lastVariantId = -1;
    } else if (ui->phaseTimer == 60) {
        ui->bannerTimer = 60;

        // "1"
        s->animId = kBonusBannerTiles[4].animId;
        s->variant = kBonusBannerTiles[4].variant;
        s->lastVariantId = -1;
    }

    BonusGameUI_DisplayBanner(TRUE);
    BonusGameUI_DisplayHud();
}

void BonusGameUI_TaskPlaying(void)
{
    s8 deadCount = 0;
    BonusGameHud *ui = TASK_PAYLOAD(gRunningTask);
    ScreenFadeState *fade = &ui->screenFade;
    u8 arr[ARRAY_COUNT(kBonusEnemiesLifeIconVariants)];
    PlayerActor *p;
    SpriteInstance *s;
    s8 i;

    for (i = ui->prevDefeatedCount; i < gBonusGameDefeatedCount; i++) {
        s = &ui->killBarSprites[i];
        s->variant = 1;
        s->lastVariantId = -1;
    }

    s = &ui->countdownSprite;

    if (!(gBonusGameDefeatedCount < 8) || (--ui->timer == 0)) {

        ui->bannerTimer = 128;

        fade->flags = FADE_OPT_LIGHTEN;
        fade->level = Q(0);
        fade->blendCtrlValue = (BLDCNT_EFFECT_LIGHTEN | BLDCNT_TGT1_ALL);

        if (ui->timer == 0) {
            for (i = 0; i < SOLO_TEAM_SIZE; i++) {
                p = PLAYER_FROM_SLOT_B(i);

                p->moveState |= MOVE_FLAG_IGNORE_INPUT;
            }

            if (gStageData.playerIndex != 0) {
                s->animId = kBonusBannerTiles[2].animId;
                s->variant = kBonusBannerTiles[2].variant;
                s->lastVariantId = -1;
            }

            ui->phaseTimer = 30;
            BonusGameUI_DisplayHud();

            gRunningTask->entryFn = BonusGameUI_TaskTimeUp;
        } else {
            for (i = 0; i < SOLO_TEAM_SIZE; i++) {
                p = PLAYER_FROM_SLOT_B(i);

                p->moveState |= MOVE_FLAG_IGNORE_INPUT;
            }

            s->animId = kBonusBannerTiles[1].animId;
            s->variant = kBonusBannerTiles[1].variant;
            s->lastVariantId = -1;

            s->y = 60;
            BonusGameUI_DisplayHud();

            ui->phaseTimer = 100;
            memcpy(arr, kBonusEnemiesLifeIconVariants, sizeof(arr));
            {
                void *tiles = (OBJ_VRAM0 + 0x2800);
                PlayerActor *p1 = &gPlayers[gStageData.playerIndex];
                PlayerActor *p2 = &gPlayers[p1->identityBits.partnerIndex];
                s32 extraLives;

                s = &ui->lifeIconSpriteP1;
                s->tiles = tiles;
                tiles += ANIM_TILE_BUDGET(ANIMATION_LIFE_ICONS) * TILE_SIZE_4BPP;
                s->animId = ANIMATION_LIFE_ICONS;
                s->variant = arr[p1->identityBits.character];
                s->oamOrderBits = SPRITE_OAM_ORDER_BITS(0);
                s->scriptPos = 0;
                s->qFrameTimer = Q(0);
                s->lastVariantId = -1;
                s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
                s->paletteSlot = 0;
                s->hitboxSlots[0].index = -1;
                s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 0);
                s->x = HUD_LIFE_ICON_P1_X;
                s->y = HUD_LIFE_ICON_P1_Y;
                SpriteAnim_Step(s);

                s = &ui->lifeIconSpriteP2;
                s->tiles = tiles;
                tiles += ANIM_TILE_BUDGET(ANIMATION_LIFE_ICONS) * TILE_SIZE_4BPP;
                s->animId = ANIMATION_LIFE_ICONS;
                s->variant = arr[p2->identityBits.character];
                s->oamOrderBits = SPRITE_OAM_ORDER_BITS(1);
                s->scriptPos = 0;
                s->qFrameTimer = Q(0);
                s->lastVariantId = -1;
                s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
                s->paletteSlot = 0;
                s->hitboxSlots[0].index = -1;
                s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 0);
                s->x = HUD_LIFE_ICON_P2_X;
                s->y = HUD_LIFE_ICON_P2_Y;
                SpriteAnim_Step(s);

                s = &ui->lifeBackdropSprite;
                s->tiles = tiles;
                tiles += ANIM_TILE_BUDGET_VARIANT(ANIMATION_BONUS_UI_X, 1) * TILE_SIZE_4BPP;
                s->animId = ANIMATION_BONUS_UI_X;
                s->variant = 1;
                s->oamOrderBits = SPRITE_OAM_ORDER_BITS(2);
                s->scriptPos = 0;
                s->qFrameTimer = Q(0);
                s->lastVariantId = -1;
                s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
                s->paletteSlot = 0;
                s->hitboxSlots[0].index = -1;
                s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 0);
                s->x = HUD_LIFE_PANEL_X;
                s->y = HUD_LIFE_PANEL_Y;
                SpriteAnim_Step(s);

                s = &ui->lifeTimesSprite;
                s->tiles = tiles;
                tiles += ANIM_TILE_BUDGET_VARIANT(ANIMATION_BONUS_UI_X, 0) * TILE_SIZE_4BPP;
                s->animId = ANIMATION_BONUS_UI_X;
                s->variant = 0;
                s->oamOrderBits = SPRITE_OAM_ORDER_BITS(1);
                s->scriptPos = 0;
                s->qFrameTimer = Q(0);
                s->lastVariantId = -1;
                s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
                s->paletteSlot = 0;
                s->hitboxSlots[0].index = -1;
                s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 0);
                s->x = HUD_LIFE_TIMES_X;
                s->y = HUD_LIFE_TIMES_Y;
                SpriteAnim_Step(s);

                if (ui->timer >= 1500) {
                    extraLives = 5;
                } else if (ui->timer >= 600) {
                    extraLives = 2;
                } else {
                    extraLives = 1;
                }

                // Lives counter?
                s = &ui->lifeDigitSprite;
                s->tiles = tiles;
                s->animId = ANIMATION_BONUS_UI_TIMER_DIGITS;
                s->variant = 0;
                s->oamOrderBits = SPRITE_OAM_ORDER_BITS(1);
                s->scriptPos = 0;
                s->qFrameTimer = Q(0);
                s->lastVariantId = -1;
                s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
                s->paletteSlot = 0;
                s->hitboxSlots[0].index = -1;
                s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 0);
                s->x = HUD_LIFE_DIGIT_X;
                s->y = HUD_LIFE_DIGIT_Y;
                SpriteAnim_Step(s);

                StageStats_AddLivesSilently(extraLives);
                ui->extraLivesLeft = extraLives;
            }

            gRunningTask->entryFn = BonusGameUI_TaskResultsDelay;
        }

        gStageData.stageState = STAGE_STATE_RESULTS;
        return;
    } else if (ACTIVE_PLAY_MODE != GAME_MODE_MP_STORY_COOP) {
        p = &gPlayers[gStageData.playerIndex];

        if (p->moveState & MOVE_FLAG_DEAD) {
            deadCount++;
        }
    } else {
        for (i = 0, deadCount = 0; i < SOLO_TEAM_SIZE; i++) {
            p = PLAYER_FROM_SLOT_B(i);

            if (p->moveState & MOVE_FLAG_DEAD) {
                deadCount++;
            }
        }
    }

    if (deadCount != 0) {
        ui->bannerTimer = 128;

        fade->flags = FADE_OPT_LIGHTEN;
        fade->level = Q(0);
        fade->blendCtrlValue = (BLDCNT_EFFECT_LIGHTEN | BLDCNT_TGT1_ALL);

        ui->phaseTimer = 60;

        gRunningTask->entryFn = BonusGameUI_TaskPlayerDied;

        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            p = PLAYER_FROM_SLOT_B(i);

            p->moveState |= MOVE_FLAG_IGNORE_INPUT;
        }

        s->animId = kBonusBannerTiles[3].animId;
        s->variant = kBonusBannerTiles[3].variant;
        s->lastVariantId = -1;

        gStageData.stageState = STAGE_STATE_RESULTS;
    } else {
        u8 prevUnk17 = ui->bannerTimer;

        BonusGameUI_DisplayBanner(FALSE);

        if ((prevUnk17 != 0) && (ui->bannerTimer == 0)) {
            gStageData.hudHidden = 0;
        }
    }

    BonusGameUI_DisplayHud();

    ui->prevDefeatedCount = gBonusGameDefeatedCount;
}

void BonusGameUI_TaskExitAfterDeath(void)
{
    BonusGameHud *ui = TASK_PAYLOAD(gRunningTask);

    if (ui->bannerTimer == 1) {
        ui->bannerTimer = 2;

        if (ui->phaseTimer == 0) {
            if (ScreenFade_Advance(&ui->screenFade) != FADE_STATE_ACTIVE) {
                TASKS_DESTROY_EVERY();

                BG_UPDATE_QUEUE_STALL();
                gBgSpriteListCount = 0;
                VRAM_COPY_QUEUE_STALL();

                StageEntry_WarpToLevel(LEVEL_ID_OF(gStageData.zone, 2), 7);
                return;
            }
        } else {
            ui->phaseTimer--;
        }
    }

    BonusGameUI_DisplayBanner(TRUE);
    BonusGameUI_DisplayHud();
}

void BonusGameUI_TaskTimeUp(void)
{
    s8 deadCount = 0;
    BonusGameHud *ui = TASK_PAYLOAD(gRunningTask);
    u8 arr[ARRAY_COUNT(kBonusEnemiesLifeIconVariants)];
    PlayerActor *p;
    SpriteInstance *s;
    u8 i;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = PLAYER_FROM_SLOT_B(i);

        p->moveState |= MOVE_FLAG_IGNORE_INPUT;
    }

    if ((gStageData.playerIndex == 0) && (ui->bannerTimer >= 96)) {
        s = &ui->countdownSprite;

        if (!(gBonusGameDefeatedCount < 8)) {
            s->animId = kBonusBannerTiles[1].animId;
            s->variant = kBonusBannerTiles[1].variant;
            s->lastVariantId = -1;

            s->y = 60;
            BonusGameUI_DisplayHud();

            ui->phaseTimer = 100;
            memcpy(arr, kBonusEnemiesLifeIconVariants, sizeof(arr));
            {
                void *tiles = (OBJ_VRAM0 + 0x2800);
                PlayerActor *p1 = &gPlayers[gStageData.playerIndex];
                PlayerActor *p2 = &gPlayers[p1->identityBits.partnerIndex];
                s32 extraLives;

                s = &ui->lifeIconSpriteP1;
                s->tiles = tiles;
                tiles += ANIM_TILE_BUDGET(ANIMATION_LIFE_ICONS) * TILE_SIZE_4BPP;
                s->animId = ANIMATION_LIFE_ICONS;
                s->variant = arr[p1->identityBits.character];
                s->oamOrderBits = SPRITE_OAM_ORDER_BITS(0);
                s->scriptPos = 0;
                s->qFrameTimer = Q(0);
                s->lastVariantId = -1;
                s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
                s->paletteSlot = 0;
                s->hitboxSlots[0].index = -1;
                s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 0);
                s->x = HUD_LIFE_ICON_P1_X;
                s->y = HUD_LIFE_ICON_P1_Y;
                SpriteAnim_Step(s);

                s = &ui->lifeIconSpriteP2;
                s->tiles = tiles;
                tiles += ANIM_TILE_BUDGET(ANIMATION_LIFE_ICONS) * TILE_SIZE_4BPP;
                s->animId = ANIMATION_LIFE_ICONS;
                s->variant = arr[p2->identityBits.character];
                s->oamOrderBits = SPRITE_OAM_ORDER_BITS(1);
                s->scriptPos = 0;
                s->qFrameTimer = Q(0);
                s->lastVariantId = -1;
                s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
                s->paletteSlot = 0;
                s->hitboxSlots[0].index = -1;
                s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 0);
                s->x = HUD_LIFE_ICON_P2_X;
                s->y = HUD_LIFE_ICON_P2_Y;
                SpriteAnim_Step(s);

                s = &ui->lifeBackdropSprite;
                s->tiles = tiles;
                tiles += ANIM_TILE_BUDGET_VARIANT(ANIMATION_BONUS_UI_X, 1) * TILE_SIZE_4BPP;
                s->animId = ANIMATION_BONUS_UI_X;
                s->variant = 1;
                s->oamOrderBits = SPRITE_OAM_ORDER_BITS(2);
                s->scriptPos = 0;
                s->qFrameTimer = Q(0);
                s->lastVariantId = -1;
                s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
                s->paletteSlot = 0;
                s->hitboxSlots[0].index = -1;
                s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 0);
                s->x = HUD_LIFE_PANEL_X;
                s->y = HUD_LIFE_PANEL_Y;
                SpriteAnim_Step(s);

                s = &ui->lifeTimesSprite;
                s->tiles = tiles;
                tiles += ANIM_TILE_BUDGET_VARIANT(ANIMATION_BONUS_UI_X, 0) * TILE_SIZE_4BPP;
                s->animId = ANIMATION_BONUS_UI_X;
                s->variant = 0;
                s->oamOrderBits = SPRITE_OAM_ORDER_BITS(1);
                s->scriptPos = 0;
                s->qFrameTimer = Q(0);
                s->lastVariantId = -1;
                s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
                s->paletteSlot = 0;
                s->hitboxSlots[0].index = -1;
                s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 0);
                s->x = HUD_LIFE_TIMES_X;
                s->y = HUD_LIFE_TIMES_Y;
                SpriteAnim_Step(s);

                if (ui->timer >= 1500) {
                    extraLives = 5;
                } else if (ui->timer >= 600) {
                    extraLives = 2;
                } else {
                    extraLives = 1;
                }

                // Lives counter?
                s = &ui->lifeDigitSprite;
                s->tiles = tiles;
                s->animId = ANIMATION_BONUS_UI_TIMER_DIGITS;
                s->variant = 0;
                s->oamOrderBits = SPRITE_OAM_ORDER_BITS(1);
                s->scriptPos = 0;
                s->qFrameTimer = Q(0);
                s->lastVariantId = -1;
                s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
                s->paletteSlot = 0;
                s->hitboxSlots[0].index = -1;
                s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 0);
                s->x = HUD_LIFE_DIGIT_X;
                s->y = HUD_LIFE_DIGIT_Y;
                SpriteAnim_Step(s);

                StageStats_AddLivesSilently(extraLives);
                ui->extraLivesLeft = extraLives;
            }

            gRunningTask->entryFn = BonusGameUI_TaskResultsDelay;
            gStageData.stageState = STAGE_STATE_RESULTS;
            return;
        } else {
            s->animId = kBonusBannerTiles[2].animId;
            s->variant = kBonusBannerTiles[2].variant;
            s->lastVariantId = -1;
        }
    }

    if (--ui->bannerTimer == 0) {
        ui->bannerTimer = 128;

        gRunningTask->entryFn = BonusGameUI_TaskExitTimeUp;
    }

    BonusGameUI_DisplayHud();
}

void BonusGameUI_TaskExitTimeUp(void)
{
    BonusGameHud *ui = TASK_PAYLOAD(gRunningTask);
    u8 i;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = PLAYER_FROM_SLOT_B(i);

        p->moveState |= MOVE_FLAG_IGNORE_INPUT;
    }

    if (ui->bannerTimer == 1) {
        ui->bannerTimer = 2;

        if (ui->phaseTimer == 0) {
            if (ScreenFade_Advance(&ui->screenFade) != FADE_STATE_ACTIVE) {
                TASKS_DESTROY_EVERY();

                BG_UPDATE_QUEUE_STALL();
                gBgSpriteListCount = 0;
                VRAM_COPY_QUEUE_STALL();

                StageEntry_WarpToLevel((gStageData.zone * 10) + 2, 7);
                return;
            }
        } else {
            ui->phaseTimer--;
        }
    }

    BonusGameUI_DisplayBanner(TRUE);
    BonusGameUI_DisplayHud();
}

void BonusGameUI_TaskResultsDelay(void)
{
    BonusGameHud *ui = TASK_PAYLOAD(gRunningTask);
    u8 i;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = PLAYER_FROM_SLOT_B(i);

        p->moveState |= MOVE_FLAG_IGNORE_INPUT;
    }

    if (--ui->bannerTimer == 0) {
        ui->bannerTimer = 128;

        gRunningTask->entryFn = BonusGameUI_TaskExitSuccess;
    }

    BonusGameUI_DisplayHud();
}

void BonusGameUI_TaskExitSuccess(void)
{
    BonusGameHud *ui = TASK_PAYLOAD(gRunningTask);
    u8 i;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = PLAYER_FROM_SLOT_B(i);

        p->moveState |= MOVE_FLAG_IGNORE_INPUT;
    }

    if (ui->bannerTimer == 1) {
        ui->bannerTimer = 2;

        if (ui->phaseTimer == 0) {
            if (ScreenFade_Advance(&ui->screenFade) != FADE_STATE_ACTIVE) {
                TASKS_DESTROY_EVERY();

                BG_UPDATE_QUEUE_STALL();
                gBgSpriteListCount = 0;
                VRAM_COPY_QUEUE_STALL();

                StageEntry_WarpToLevel((gStageData.zone * 10) + 2, 7);
                return;
            }
        } else {
            ui->phaseTimer--;
        }
    }

    BonusGameUI_DisplayLifeCounter();
    BonusGameUI_DisplayBanner(TRUE);
    BonusGameUI_DisplayHud();
}

void BonusGameUI_InitCountdownSprite(SpriteInstance *s)
{
    s->tiles = VramHeap_Acquire(kBonusBannerTiles[0].tileCount);
    s->animId = kBonusBannerTiles[6].animId;
    s->variant = kBonusBannerTiles[6].variant;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(0);
    s->scriptPos = 0;
    s->qFrameTimer = Q(0);
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->x = HUD_COUNTDOWN_X;
    s->y = HUD_COUNTDOWN_Y;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 0);
    SpriteAnim_Step(s);
}

extern const u8 kBonusTimerFrameDigits[60][2];
extern const s16 kBonusGameFrameTotalsByCount[61];
extern const u8 kBonusTimerSecondDigits[61][2];

void BonusGameUI_DisplayHud(void)
{
    BonusGameHud *ui = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s;
    s32 frameInSecond;
    s32 seconds;
    u8 i;

    frameInSecond = ui->timer;
    seconds = Div(frameInSecond, 60);
    frameInSecond -= kBonusGameFrameTotalsByCount[seconds];

    s = &ui->timerSprites[ARRAY_COUNT(ui->timerSprites) - 1];
    s->x = 128;
    s->y = 22;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    s = &ui->timerSprites[kBonusTimerFrameDigits[frameInSecond][0]];
    s->x = 134;
    s->y = 18;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    s = &ui->timerSprites[kBonusTimerFrameDigits[frameInSecond][1]];
    s->x = 140;
    s->y = 18;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    if (kBonusTimerSecondDigits[seconds][0]) {
        s = &ui->timerSprites[kBonusTimerSecondDigits[seconds][0]];
        s->x = 112;
        s->y = 14;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }

    s = &ui->timerSprites[kBonusTimerSecondDigits[seconds][1]];
    s->x = 120;
    s->y = 14;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    for (i = 0; i < (s32)ARRAY_COUNT(ui->killBarSprites); i++) {
        s = &ui->killBarSprites[i];

        if (SpriteAnim_Step(s) == ANIM_STEP_FINISHED) {
            SpriteDraw_Emit(s);

            if (s->variant == 1) {
                s->variant = 2;
                s->lastVariantId = -1;
            }
        } else {
            SpriteDraw_Emit(s);
        }
    }
}

void BonusGameUI_DisplayLifeCounter(void)
{
    BonusGameHud *ui = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s;

    s = &ui->lifeIconSpriteP1;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    s = &ui->lifeIconSpriteP2;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    s = &ui->lifeBackdropSprite;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    s = &ui->lifeTimesSprite;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    s = &ui->lifeDigitSprite;

    // TODO: Maybe a bug? (ui->unk15-- == 0)
    if ((ui->extraLivesLeft != 0) && (ui->lifeTickTimer-- == 0)) {
        ui->lifeTickTimer = 20;

        StageAudio_PlaySong(SFX_BONUS_1UP_COUNTER);
        ui->extraLivesLeft--;
        s->variant++;
    }

    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void BonusFlower_OnDestroy(struct TaskNode *t)
{
    BonusFlowerEntity *flower = TASK_PAYLOAD(t);
    VramHeap_Release(flower->s.tiles);
}

void BonusGameUI_OnDestroy(struct TaskNode *t)
{
    BonusGameHud *ui = TASK_PAYLOAD(t);
    VramHeap_Release(ui->timerSprites[0].tiles);
    VramHeap_Release(ui->killBarSprites[0].tiles);
    VramHeap_Release(ui->countdownSprite.tiles);

    if (ui->lifeIconSpriteP1.tiles != NULL) {
        VramHeap_Release(ui->lifeIconSpriteP1.tiles);
        VramHeap_Release(ui->lifeIconSpriteP2.tiles);
        VramHeap_Release(ui->lifeBackdropSprite.tiles);
        VramHeap_Release(ui->lifeTimesSprite.tiles);
        VramHeap_Release(ui->lifeDigitSprite.tiles);
    }
}

void BonusGameUI_TaskPlayerDied(void)
{
    BonusGameHud *ui = TASK_PAYLOAD(gRunningTask);

    if (--ui->bannerTimer == 0) {
        ui->bannerTimer = 128;

        gRunningTask->entryFn = BonusGameUI_TaskExitAfterDeath;
    }

    BonusGameUI_DisplayHud();
}

void BonusGameUI_DisplayBanner(bool32 param0)
{
    BonusGameHud *ui = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s;

    if (ui->bannerTimer != 0) {
        --ui->bannerTimer;

        if (!param0 && ui->bannerTimer <= 30) {
            if (!(ui->bannerTimer & 2)) {
                return;
            }
        }

        s = &ui->countdownSprite;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}