#include <string.h>

#include "global.h"
#include "core.h"
#include "malloc_ewram.h"
#include "malloc_vram.h"
#include "sprite.h"
#include "task.h"
#include "stage_entry.h"
#include "game/shared/stage/music_manager.h"
#include "game/notification_text.h"
#include "game/game_over.h"
#include "game/shared/stage/camera.h"
#include "game/chao.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/screen_fade.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/move_states.h"
#include "constants/songs.h"

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance s;
    /* 0x0C */ SpriteInstance messageSprite;
    /* 0x5C */ ScreenFadeState flashFade;
    /* 0x68 */ void *vram;
    /* 0x6C */ s16 worldX;
    /* 0x6E */ s16 worldY;
    /* 0x70 */ u8 poseKind;
    /* 0x71 */ u8 chaoSlot;
    /* 0x72 */ u8 blend;
    /* 0x73 */ s8 phaseCounter;
    /* 0x74 */ NotifTextState *notifText;
} ChaoEntity; /* size: 0x78 */

typedef struct {
    /* 0x04 */ AnimIndex animId;
    /* 0x06 */ u16 variant;
} ChaoSpriteRef;

void Chao_TaskAwaitTouch(void);
void Chao_TaskCollectFlash(void);
void Chao_TaskOpenMessageBox(void);
void Chao_TaskShowMessage(void);
void Chao_TaskCloseMessageBox(void);
void Chao_InitSprites(ChaoEntity *);
void Chao_UpdateDisplay(void);
void Chao_TaskAwaitFlashEnd(void);
void Chao_OnDestroy(struct TaskNode *);

const u16 kChaoPoseAnims[6][2] = {
    { ANIMATION_CHAO_NEUTRAL, 0 }, { ANIMATION_CHAO_UNSURE, 0 },   { ANIMATION_CHAO_LOOK_OUT, 0 },
    { ANIMATION_CHAO_SITTING, 0 }, { ANIMATION_CHAO_STANDING, 0 }, { ANIMATION_CHAO_WALKING, 0 },
};
const u8 kChaoPlaygroundPlacement[COURSE_ZONE_COUNT][ZONE_CHAO_SLOTS][2] = {
    [ZONE_INDEX_0] = {
        { 3, 0 },
        { 4, 0 },
        { 5, 0 },
        { 0, 16 },
        { 1, 24 },
        { 2, 16 },
        { 0, 28 },
        { 4, 0 },
        { 3, 0 },
        { 5, 0 },
    },
    [ZONE_INDEX_1] = {
        { 3, 0 },
        { 4, 0 },
        { 0, 16 },
        { 1, 24 },
        { 5, 0 },
        { 3, 0 },
        { 4, 0 },
        { 2, 24 },
        { 3, 0 },
        { 1, 16 },
    },
    [ZONE_INDEX_2] = {
        { 0, 16 },
        { 0, 24 },
        { 1, 20 },
        { 4, 0 },
        { 3, 0 },
        { 1, 16 },
        { 2, 24 },
        { 4, 0 },
        { 1, 20 },
        { 5, 0 },
    },
    [ZONE_INDEX_3] = {
		{ 3, 0 },
		{ 4, 0 },
		{ 2, 16 },
		{ 0, 24 },
		{ 5, 0 },
		{ 1, 16 },
		{ 4, 0 },
		{ 2, 16 },
		{ 0, 24 },
		{ 3, 0 },
	},
    [ZONE_INDEX_4] = {
        { 3, 0 },
        { 4, 0 },
        { 0, 16 },
        { 1, 24 },
        { 2, 28 },
        { 5, 0 },
        { 2, 24 },
        { 1, 16 },
        { 5, 0 },
        { 4, 0 },
    },
    [ZONE_INDEX_5] = {
        { 1, 16 },
        { 3, 0 },
        { 4, 0 },
        { 0, 16 },
        { 2, 24 },
        { 4, 0 },
        { 0, 16 },
        { 5, 0 },
        { 3, 0 },
        { 5, 0 },
    },
	[ZONE_INDEX_6] = {
		{ 0, 16 },
		{ 3, 0 },
		{ 4, 0 },
		{ 3, 0 },
		{ 2, 16 },
		{ 1, 24 },
		{ 5, 0 },
		{ 3, 0 },
		{ 4, 0 },
		{ 4, 0 },
	}
};

#define CHAO_SLOT_PLAYGROUND 0xFF

void Chao_CreateInStage(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t;
    ChaoEntity *chao;
    SpriteInstance *s;
    u32 chaoKind;
    s32 worldX, worldY;
    u16 chaoFlag;

    if (ACTIVE_PLAY_MODE != PLAY_MODE_SOLO) {
        MARK_PLACEMENT_SPAWNED(me);
        return;
    }

    chaoKind = me->params.rawParams[4] & 0xF;
    chaoFlag = SaveGame_IsChaoCollected(gStageData.zone, chaoKind);
    if (chaoFlag) {
        MARK_PLACEMENT_SPAWNED(me);
        return;
    }

    t = Tasks_Spawn(Chao_TaskAwaitTouch, sizeof(ChaoEntity), 0x2100, 0, Chao_OnDestroy);
    chao = TASK_PAYLOAD(t);

    chao->base.regionX = regionX;
    chao->base.regionY = regionY;
    chao->base.placement = me;
    chao->base.savedPlacementX = me->x;
    chao->base.id = id;

    worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    chao->worldX = worldX;
    worldY = WORLD_FROM_REGION_TILE(me->y, regionY);
    chao->worldY = worldY;

    chao->poseKind = (me->params.rawParams[4] >> 4);
    chao->chaoSlot = chaoKind;
    chao->notifText = NULL;

    s = &chao->s;
    s->x = chao->worldX - gCameraState.x;
    s->y = chao->worldY - gCameraState.y;

    MARK_PLACEMENT_SPAWNED(me);
    Chao_InitSprites(chao);
}

void Chao_CreateInPlayground(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t;
    ChaoEntity *chao;
    SpriteInstance *s;
    u32 chaoKind;
    s32 worldX, worldY;

    if ((ACTIVE_PLAY_MODE != PLAY_MODE_SOLO) && (ACTIVE_PLAY_MODE != GAME_MODE_MP_STORY_COOP)) {
        MARK_PLACEMENT_SPAWNED(me);
        return;
    }

    chaoKind = me->params.rawParams[4] & 0xF;
    if (!SaveGame_IsChaoCollected(gStageData.zone, chaoKind)) {
        MARK_PLACEMENT_SPAWNED(me);
        return;
    }

    t = Tasks_Spawn(Chao_TaskAwaitTouch, sizeof(ChaoEntity), 0x2100, 0, Chao_OnDestroy);
    chao = TASK_PAYLOAD(t);

    chao->base.regionX = regionX;
    chao->base.regionY = regionY;
    chao->base.placement = me;
    chao->base.savedPlacementX = me->x;
    chao->base.id = id;

    worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    chao->worldX = worldX;
    worldY = WORLD_FROM_REGION_TILE(me->y, regionY);
    chao->worldY = worldY - kChaoPlaygroundPlacement[gStageData.zone][chaoKind][1];

    chao->poseKind = kChaoPlaygroundPlacement[gStageData.zone][chaoKind][0];

    chao->chaoSlot = 0xFF;
    chao->notifText = 0;

    s = &chao->s;
    s->x = chao->worldX - gCameraState.x;
    s->y = chao->worldY - gCameraState.y;

    MARK_PLACEMENT_SPAWNED(me);
    Chao_InitSprites(chao);
}

void Chao_TaskAwaitTouch(void)
{
    ChaoEntity *chao = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s;
    s16 worldX, worldY;
    PlayerActor *p, *partner;
    bool32 unusedTouched;
    ScreenFadeState *fade;

    if (chao->chaoSlot != CHAO_SLOT_PLAYGROUND) {
        worldX = chao->worldX;
        worldY = chao->worldY;

        p = &gPlayers[gStageData.playerIndex];
        if (!EntitiesManager_IsPlayerOutOfLocalPlay(p)) {
            s = &chao->s;
            if (Player_HitboxOverlapsSprite(s, worldX, worldY, 0, p, 0)) {
                SaveGame_MarkChaoCollected(chao->chaoSlot);

                p->qLookShiftY = 0;
                fade = &chao->flashFade;
                chao->phaseCounter = 2;

                fade->windowId = 0;
                fade->flags = FADE_OPT_LIGHTEN;
                fade->level = Q(0.0);
                fade->speed = Q(2.0);
                fade->blendCtrlValue = (BLDCNT_EFFECT_LIGHTEN | BLDCNT_TGT1_ALL);
                fade->blendAlphaValue = 0;
                ScreenFade_ApplyRegisters(fade);

                gStageData.stageState = STAGE_STATE_FROZEN;
                gStageData.pauseOwnerMask = (1 << gStageData.playerIndex);
                gStageData.hudHidden = 1;

                chao->blend = 0x10;

                p->moveState |= MOVE_FLAG_OBJECT_CONTROLLED;

                partner = &gPlayers[p->identityBits.partnerIndex];

                if ((partner->identityBits.inputSource) == 0x2) {
                    partner->moveState |= MOVE_FLAG_OBJECT_CONTROLLED;
                }

                gRunningTask->entryFn = Chao_TaskCollectFlash;
                return;
            }
        }
    }

    Chao_UpdateDisplay();
}

void Chao_TaskCollectFlash(void)
{
    ChaoEntity *chao = TASK_PAYLOAD(gRunningTask);

    ScreenFadeState *fade = &chao->flashFade;

    if (ScreenFade_Advance(fade) != FADE_STATE_ACTIVE) {
        if (--chao->phaseCounter == 0) {
            SaveGame_WriteIfChanged();

            gRunningTask->entryFn = Chao_TaskAwaitFlashEnd;

            fade->windowId = 0;
            fade->flags = FADE_OPT_BIT1;
            fade->level = Q(0.0);
            fade->speed = Q(2.0);
            fade->blendCtrlValue = (BLDCNT_EFFECT_LIGHTEN | BLDCNT_TGT1_ALL);
            fade->blendAlphaValue = 0;
            ScreenFade_ApplyRegisters(fade);
        }
    }
}

void Chao_StartCollectedMessage(void)
{
    PlayerActor *p;
    u8 array[ZONE_CHAO_SLOTS] = { 52, 53, 54, 55, 56, 57, 58, 59, 60, 51 };
    ChaoEntity *chao = TASK_PAYLOAD(gRunningTask);
    u8 lastChaoId = SaveGame_CountZoneChao(gStageData.zone) - 1;

    // TODO: Could this be the scruct (size) for a message box prompt?
    chao->notifText = EwramHeap_Acquire(sizeof(NotifTextState));

    NotificationText_Init(&chao->messageSprite, array[lastChaoId], chao->notifText);

    chao->blend = 0x10;

    p = &gPlayers[gStageData.playerIndex];

    if (p->airLeft < 6) {
        MusManager_StopAndSuspend();
    }

    PlayerSfx_Start(p, SFX_PICKUP_OMOCHAO_2);

    if (lastChaoId == (ZONE_CHAO_SLOTS - 1)) {
        PlayerSfx_Start(p, SFX_CHAO_ALL_COLLECTED);
    } else {
        PlayerSfx_Start(p, SFX_VOICE_CHAO_COLLECTED);
    }

    gRunningTask->entryFn = Chao_TaskOpenMessageBox;
}

void Chao_TaskOpenMessageBox(void)
{
    ChaoEntity *chao = TASK_PAYLOAD(gRunningTask);
    PlayerActor *p = &gPlayers[gStageData.playerIndex];

    chao->blend--;
    chao->phaseCounter = 16 - chao->blend;

    gDisplayControl |= DISPCNT_WIN1_ON;
    gDisplayControl &= ~DISPCNT_WIN0_ON;

    gWindowRegs[WINREG_WIN1H] = WIN_RANGE(32, DISPLAY_WIDTH - 32);
    gWindowRegs[WINREG_WIN1V] = WIN_RANGE((chao->blend * 2) + 24, 88 - (chao->blend * 2));
    gWindowRegs[WINREG_WININ] = (WININ_WIN1_ALL | (WININ_WIN0_BG_ALL | WININ_WIN0_OBJ));
    gWindowRegs[WINREG_WINOUT] = (WINOUT_WIN01_BG_ALL | WINOUT_WIN01_OBJ);

    gBlendRegs.ctrlBits = BLDCNT_EFFECT_LIGHTEN | (BLDCNT_TGT1_ALL & ~BLDCNT_TGT1_OBJ) | BLDCNT_TGT2_ALL;
    gBlendRegs.fadeAmount = 8 - (chao->blend / 2u);

    p->qLookShiftY -= Q(0.25);

    if (chao->blend == 0) {
        gRunningTask->entryFn = Chao_TaskShowMessage;
    }
}

void Chao_TaskShowMessage(void)
{
    PlayerActor *p = &gPlayers[gStageData.playerIndex];
    ChaoEntity *chao = TASK_PAYLOAD(gRunningTask);
    void *unkData;

    gWindowRegs[WINREG_WIN1H] = WIN_RANGE(32, DISPLAY_WIDTH - 32);
    gWindowRegs[WINREG_WIN1V] = WIN_RANGE(24, 88);

    gBlendRegs.fadeAmount = 8;

    p->qLookShiftY = -Q(4.0);
    unkData = chao->notifText;
    if (NotificationText_Update(unkData)) {
        chao->blend = 0x10;
        gRunningTask->entryFn = Chao_TaskCloseMessageBox;
    }

    NotificationText_Draw(unkData);
}

void Chao_TaskCloseMessageBox(void)
{
    PlayerActor *p = &gPlayers[gStageData.playerIndex];
    PlayerActor *partner;
    ChaoEntity *chao = TASK_PAYLOAD(gRunningTask);
    s32 bld;

    chao->blend--;
    chao->phaseCounter = chao->blend;

    p->qLookShiftY += Q(0.25);

    if (chao->blend != 0) {

        gWindowRegs[WINREG_WIN1H] = WIN_RANGE(32, DISPLAY_WIDTH - 32);
        bld = (16 - chao->blend) * 2;
        gWindowRegs[WINREG_WIN1V] = WIN_RANGE(bld + 24, 88 - bld);

        gBlendRegs.fadeAmount = chao->blend / 2u;
    } else {
        gDisplayControl &= ~0x4000;
        gBlendRegs.ctrlBits = 0;
        gBlendRegs.fadeAmount = 0;

        p->moveState &= ~MOVE_FLAG_OBJECT_CONTROLLED;

        partner = &gPlayers[p->identityBits.partnerIndex];

        if ((partner->identityBits.inputSource) == 0x2) {
            partner->moveState &= ~MOVE_FLAG_OBJECT_CONTROLLED;
        }

        gStageData.stageState = STAGE_STATE_PLAYING;
        gStageData.pauseOwnerMask = 0;
        gStageData.hudHidden = 0;

        Tasks_Kill(gRunningTask);

        if (p->airLeft < 6) {
            MusManager_ResumeWithSong(BGM_DROWNING);
        }
    }
}

void Chao_InitSprites(ChaoEntity *chao)
{
    SpriteInstance *s, *s2;
    u8 poseKind = chao->poseKind;
    void *ptr = VramHeap_Acquire(20);

    // TODO: Use ANIM_VRAM_RESERVE() here with the proper anim!
    chao->vram = ptr;

    s = &chao->s;
    s->tiles = ptr;

    s->animId = kChaoPoseAnims[poseKind][0];
    s->variant = kChaoPoseAnims[poseKind][1];
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = 0x1000;
    SpriteAnim_Step(s);

    s2 = &chao->messageSprite;
    s2->tiles = chao->vram + (16 * TILE_SIZE_4BPP);
    s2->animId = ANIMATION_UI_PROMPT_BUTTON;
    s2->variant = 0;
    s2->oamOrderBits = SPRITE_OAM_ORDER_BITS(0);
    s2->scriptPos = 0;
    s2->qFrameTimer = 0;
    s2->lastVariantId = -1;
    s2->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s2->paletteSlot = 15;
    s2->hitboxSlots[0].index = -1;
    s2->frameFlags = 0;
    SpriteAnim_Step(s2);
}

void Chao_UpdateDisplay(void)
{
    ChaoEntity *chao = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &chao->s;
    EntityPlacement *me = chao->base.placement;

    s16 worldX, worldY;

    worldX = chao->worldX;
    worldY = chao->worldY;

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        me->x = chao->base.savedPlacementX;
        Tasks_Kill(gRunningTask);
        return;
    }

    s->x = worldX - gCameraState.x;
    s->y = worldY - gCameraState.y;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

#if 01
#endif

void Chao_OnDestroy(struct TaskNode *t)
{
    ChaoEntity *chao = TASK_PAYLOAD(t);

    VramHeap_Release(chao->vram);

    if (chao->notifText) {
        EwramHeap_Release(chao->notifText);
    }
}

void Chao_TaskAwaitFlashEnd(void)
{
    ChaoEntity *chao = TASK_PAYLOAD(gRunningTask);

    if (ScreenFade_Advance(&chao->flashFade) != FADE_STATE_ACTIVE) {
        Chao_StartCollectedMessage();
        StageAudio_PlaySong(SFX_VOICE_CHAO_COLLECTED);
    }
}