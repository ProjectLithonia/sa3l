#include "global.h"
#include "core.h"
#include "sprite.h"
#include "malloc_ewram.h"
#include "malloc_vram.h"
#include "game/game_over.h"
#include "game/notification_text.h"
#include "game/shared/entities_manager.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/music_manager.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/save.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"
#include "constants/zones.h"

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ SpriteInstance textSprite;
    /* 0x5C */ PlayerActor *player;
    /* 0x60 */ u8 boxTimer;
    /* 0x61 */ u8 textId;
    /* 0x62 */ u8 pickerMask;
    /* 0x64 */ NotifTextState *notifText;
} OmochaoEntity; /* 0x68 */

#define OMOCHAO_BOX_LEFT      (DISPLAY_CENTER_X - 88)
#define OMOCHAO_BOX_TOP      (DISPLAY_CENTER_Y - 56)
#define OMOCHAO_BOX_W  (176)
#define OMOCHAO_BOX_H (64)
#define OMOCHAO_BOX_RIGHT  (OMOCHAO_BOX_LEFT + OMOCHAO_BOX_W)
#define OMOCHAO_BOX_BOTTOM (OMOCHAO_BOX_TOP + OMOCHAO_BOX_H)

// NOTE: It checks for the GAME_MODE twice, making the entire last condition redundant!
//       Modern compilers optimize that out.
#define OMOCHAO_CAN_SPAWN(_id)                                                                                                                  \
    ((ACTIVE_PLAY_MODE == PLAY_MODE_SOLO)                                                                                        \
     && (((_id != 44) || (ACTIVE_SAVE_PTR->zoneUnlockCount > ZONE_INDEX_FINALE))                                                                        \
         && ((me->params.rawParams[4] != 3 && me->params.rawParams[4] != 8 && me->params.rawParams[4] != 9) || (ACTIVE_PLAY_MODE == PLAY_MODE_SOLO))))

void Omochao_TaskAwaitPlayer(void);
void Omochao_TaskOpenTextBox(void);
void Omochao_TaskShowText(void);
void Omochao_TaskCloseTextBox(void);
bool32 Omochao_TryPickUp(void);
void Omochao_InitSprites(SpriteInstance *s, SpriteInstance *s2);
bool32 Omochao_UpdateDisplay(void);
void Omochao_OnDestroy(struct TaskNode *t);

// const AnimIndex kOmochaoPickupAnims[PLAYABLE_COUNT] = {ANIMATION_OMOCHAO1, ANIMATION_OMOCHAO2, ANIMATION_OMOCHAO3, ANIMATION_OMOCHAO4, ANIMATION_OMOCHAO5 };
extern const AnimIndex kOmochaoPickupAnims[PLAYABLE_COUNT];

// (100.00%) https://decomp.me/scratch/8EpcD
void Omochao_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    u8 textId = me->params.rawParams[4];

#ifndef NON_MATCHING
    // TODO: Fake-match
    if ((ACTIVE_PLAY_MODE == PLAY_MODE_SOLO)
        && ((({
                 register u32 r0_id asm("r0");
                 asm("mov %0, %1" : "=r"(r0_id) : "r"(textId));
                 r0_id;
             }) != 44)
            || (ACTIVE_SAVE_PTR->zoneUnlockCount > ZONE_INDEX_FINALE))
        && ((me->params.rawParams[4] != 3 && me->params.rawParams[4] != 8 && me->params.rawParams[4] != 9) || (ACTIVE_PLAY_MODE == PLAY_MODE_SOLO))) {
        struct TaskNode *t = Tasks_Spawn(Omochao_TaskAwaitPlayer, sizeof(OmochaoEntity), 0x2100, 0, Omochao_OnDestroy);
        OmochaoEntity *omochao = TASK_PAYLOAD(t);
        SpriteInstance *s;
        SpriteInstance *s2;
        {
            register u32 r2_off asm("r2") = IWRAM_START + offsetof(OmochaoEntity, s);
            asm("" : "+r"(r2_off));
            s = (SpriteInstance *)(t->data + r2_off);
        }
        {
            register u32 r0_off asm("r0") = IWRAM_START + offsetof(OmochaoEntity, textSprite);
            asm("" : "+r"(r0_off));
            s2 = (SpriteInstance *)(t->data + r0_off);
        }
#else
    if (OMOCHAO_CAN_SPAWN(textId)) {
        struct TaskNode *t = Tasks_Spawn(Omochao_TaskAwaitPlayer, sizeof(OmochaoEntity), 0x2100, 0, Omochao_OnDestroy);
        OmochaoEntity *omochao = TASK_PAYLOAD(t);
        SpriteInstance *s = &omochao->s;
        SpriteInstance *s2 = &omochao->textSprite;
#endif

        omochao->notifText = EwramHeap_Acquire(0xCAC);

        omochao->base.regionX = regionX;
        omochao->base.regionY = regionY;
        omochao->base.placement = me;
        omochao->base.savedPlacementX = me->x;
        omochao->base.id = id;
        omochao->textId = textId;
        omochao->boxTimer = 0x10;
        omochao->pickerMask = 0;
        omochao->player = NULL;

        // NOTE: This should be screen pos, not world pos
        s->x = WORLD_FROM_REGION_TILE(me->x, regionX);
        s->y = WORLD_FROM_REGION_TILE(me->y, regionY);

        Omochao_InitSprites(s, s2);
    }

    MARK_PLACEMENT_SPAWNED(me);
}

void Omochao_TaskAwaitPlayer(void)
{
    OmochaoEntity *omochao = TASK_PAYLOAD(gRunningTask);

    if (Omochao_TryPickUp()) {
        gRunningTask->entryFn = Omochao_TaskOpenTextBox;

        omochao->boxTimer = 0x10;
        gStageData.stageState = STAGE_STATE_FROZEN;
        BIT_ASSIGN_ONLY(gStageData.pauseOwnerMask, gStageData.playerIndex);
        gStageData.hudHidden = 1;

        StageAudio_PlaySong(SFX_PICKUP_OMOCHAO_1);

        if (omochao->player->airLeft < 6) {
            MusManager_StopAndSuspend();
        }
    }

    Omochao_UpdateDisplay();
}

void Omochao_TaskOpenTextBox(void)
{
    OmochaoEntity *omochao;
    PlayerActor *p;

    gStageData.stageState = STAGE_STATE_FROZEN;
    BIT_ASSIGN_ONLY(gStageData.pauseOwnerMask, gStageData.playerIndex);
    gStageData.hudHidden = 1;

    omochao = TASK_PAYLOAD(gRunningTask);
    p = &gPlayers[gStageData.playerIndex];
    p->qLookShiftY -= Q(0.25);

    if (--omochao->boxTimer == 0) {
        gRunningTask->entryFn = Omochao_TaskShowText;
    }

    gDisplayControl |= DISPCNT_WIN1_ON;
    gDisplayControl &= ~DISPCNT_WIN0_ON;

    gWindowRegs[WINREG_WIN1H] = WIN_RANGE(OMOCHAO_BOX_LEFT, OMOCHAO_BOX_RIGHT);
    gWindowRegs[WINREG_WIN1V] = WIN_RANGE((omochao->boxTimer * 2 + 24), (88 - omochao->boxTimer * 2));

    gWindowRegs[WINREG_WININ] = (WININ_WIN1_ALL | (WININ_WIN0_ALL & ~WININ_WIN0_CLR));
    gWindowRegs[WINREG_WINOUT] = (WINOUT_WIN01_ALL & ~WINOUT_WIN01_CLR);

    gBlendRegs.ctrlBits = 0x3FAF;
    gBlendRegs.fadeAmount = 8 - (omochao->boxTimer / 2);

    Omochao_UpdateDisplay();
}

void Omochao_TaskShowText(void)
{
    OmochaoEntity *omochao;
    PlayerActor *p;
    NotifTextState *notifText;

    gStageData.stageState = STAGE_STATE_FROZEN;
    BIT_ASSIGN_ONLY(gStageData.pauseOwnerMask, gStageData.playerIndex);
    gStageData.hudHidden = 1;

    omochao = TASK_PAYLOAD(gRunningTask);
    notifText = omochao->notifText;

    p = &gPlayers[gStageData.playerIndex];

    gWindowRegs[WINREG_WIN1H] = WIN_RANGE(OMOCHAO_BOX_LEFT, OMOCHAO_BOX_RIGHT);
    gWindowRegs[WINREG_WIN1V] = WIN_RANGE(OMOCHAO_BOX_TOP, OMOCHAO_BOX_BOTTOM);

    gBlendRegs.fadeAmount = 8;

    p->qLookShiftY = -Q(4);

    if (Omochao_UpdateDisplay()) {
        if (NotificationText_Update(notifText)) {
            omochao->boxTimer = 0x10;
            gRunningTask->entryFn = Omochao_TaskCloseTextBox;
        }

        NotificationText_Draw(notifText);
    }
}

void Omochao_TaskCloseTextBox(void)
{
    OmochaoEntity *omochao;
    PlayerActor *p;
    NotifTextState *notifText;
    u8 i;

    gStageData.stageState = STAGE_STATE_FROZEN;
    BIT_ASSIGN_ONLY(gStageData.pauseOwnerMask, gStageData.playerIndex);
    gStageData.hudHidden = 1;

    omochao = TASK_PAYLOAD(gRunningTask);
    p = &gPlayers[gStageData.playerIndex];
    p->qLookShiftY += Q(0.25);

    if (omochao->boxTimer == 0x10) {
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            p = PLAYER_FROM_SLOT_B(i);

            if (BIT_EXTRACT(omochao->pickerMask, i)) {
                PlayerGimmick_EnterOmochaoSitDown(p);
            }
        }
    }

    if (--omochao->boxTimer == 0) {
        gDisplayControl &= ~DISPCNT_WIN1_ON;
        gBlendRegs.ctrlBits = 0;
        gBlendRegs.fadeAmount = 0;

        gCameraState.shakeOffsetY = 0;
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            p = PLAYER_FROM_SLOT_B(i);

            p->moveState &= ~MOVE_FLAG_OBJECT_CONTROLLED;

            if (BIT_EXTRACT(omochao->pickerMask, i)) {
                PlayerState_AssignHandler(p, Player_EnterIdle);
            }
        }

        if (omochao->player->airLeft < 6) {
            MusManager_ResumeWithSong(BGM_DROWNING);
        }

        gRunningTask->entryFn = Omochao_TaskAwaitPlayer;
        omochao->player = NULL;

        omochao->s.animId = ANIMATION_OMOCHAO0;
        omochao->s.variant = 1;
        omochao->s.frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
        omochao->s.oamOrderBits = SPRITE_OAM_ORDER_BITS(24);

        gStageData.stageState = STAGE_STATE_PLAYING;
        gStageData.pauseOwnerMask = 0;
        gStageData.hudHidden = 0;
    } else {
        gWindowRegs[WINREG_WIN1H] = WIN_RANGE(OMOCHAO_BOX_LEFT, OMOCHAO_BOX_RIGHT);
        gWindowRegs[WINREG_WIN1V] = WIN_RANGE((24 + (16 - omochao->boxTimer) * 2), (88 - (16 - omochao->boxTimer) * 2));

        gBlendRegs.fadeAmount = omochao->boxTimer / 2;
    }

    Omochao_UpdateDisplay();
}

// (100.00%) https://decomp.me/scratch/qgAUG
// Result
// - TRUE: Picked up
bool32 Omochao_TryPickUp(void)
{
    PlayerActor *p = NULL;
    u8 claimMask = 0;
#ifndef NON_MATCHING
    // TODO: Fake-match
    OmochaoEntity *omochao;
    SpriteInstance *s;
    EntityPlacement *me;
    s16 worldX, worldY;
    u8 i;
    {
        u16 data = gRunningTask->data;
        register u32 r0_iwram asm("r0") = IWRAM_START;
        omochao = (OmochaoEntity *)(data + r0_iwram);
        asm("add %0, #12" : "+r"(r0_iwram));
        s = (SpriteInstance *)(r0_iwram + data);
    }
    me = omochao->base.placement;
#else
    OmochaoEntity *omochao = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &omochao->s;
    EntityPlacement *me = omochao->base.placement;
    s16 worldX, worldY;
    u8 i;
#endif

    worldX = WORLD_FROM_REGION_TILE(omochao->base.savedPlacementX, omochao->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, omochao->base.regionY);

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = PLAYER_FROM_SLOT_B(i);

        if ((p->identityBits.inputSource != 2) && (p->identityBits.inputSource != 5) && !(p->moveState & MOVE_FLAG_IN_AIR)
            && (p->identityBits.animState == PAS_IDLE) && !(p->moveState & MOVE_FLAG_ON_ENTITY) && !EntitiesManager_IsPlayerOutOfLocalPlay(p)
            && Player_HitboxOverlapsSprite(s, worldX, worldY, 0, p, 0) && (p->newKeys & DPAD_UP)) {
            BIT_ASSIGN_ONLY(claimMask, i);
        }
    }

    if (claimMask != 0) {
        omochao->pickerMask = claimMask;
        NotificationText_Init(&omochao->textSprite, omochao->textId, omochao->notifText);

        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            // _08038404
            p = PLAYER_FROM_SLOT_B(i);

            if (BIT_EXTRACT(claimMask, i)) {
                PlayerTag_AbortCharge(p);
                PlayerGimmick_EnterOmochaoPickUp(p);

                omochao->player = p;

                omochao->s.animId = kOmochaoPickupAnims[p->identityBits.character];
                omochao->s.variant = 0;

                omochao->s.oamOrderBits = p->bodyDraw->s.oamOrderBits + SPRITE_OAM_ORDER_BITS(1);
                omochao->s.frameFlags = p->bodyDraw->s.frameFlags & FRAME_BIT_MASK_PRIORITY;

                if (!(p->moveState & MOVE_FLAG_FACING_LEFT)) {
                    FRAME_BIT_RAISE(&omochao->s, X_FLIP);
                } else {
                    FRAME_BIT_LOWER(&omochao->s, X_FLIP);
                }

                PlayerSfx_Start(p, SFX_PICKUP_OMOCHAO_2);
            } else {
                p->moveState |= MOVE_FLAG_OBJECT_CONTROLLED;
            }
        }

        return TRUE;
    }

    return FALSE;
}

void Omochao_InitSprites(SpriteInstance *s, SpriteInstance *s2)
{
    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_OMOCHAO0);
    s->animId = ANIMATION_OMOCHAO0;
    s->variant = 1;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
    SpriteAnim_Step(s);

    s2->tiles = ANIM_VRAM_RESERVE(ANIMATION_UI_PROMPT_BUTTON);
    s2->animId = ANIMATION_UI_PROMPT_BUTTON;
    s2->variant = 0;
    s2->oamOrderBits = SPRITE_OAM_ORDER_BITS(0);
    s2->scriptPos = 0;
    s2->qFrameTimer = 0;
    s2->lastVariantId = -1;
    s2->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s2->paletteSlot = 15;
    s2->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s2->frameFlags = FRAME_BIT_FIELD(PRIORITY, 0);
    SpriteAnim_Step(s2);
}

bool32 Omochao_UpdateDisplay(void)
{
    OmochaoEntity *omochao = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &omochao->s;
    EntityPlacement *me = omochao->base.placement;
    s16 worldX, worldY;

    worldX = WORLD_FROM_REGION_TILE(omochao->base.savedPlacementX, omochao->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, omochao->base.regionY);

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        MARK_PLACEMENT_PENDING(me, omochao->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return FALSE;
    }

    if (omochao->player) {
        s->x = I(omochao->player->qWorldX) - gCameraState.x;
        s->y = I(omochao->player->qWorldY) - gCameraState.y;
    } else {
        s->x = worldX - gCameraState.x;
        s->y = worldY - gCameraState.y;
    }

    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    return TRUE;
}

void Omochao_OnDestroy(struct TaskNode *t)
{
    OmochaoEntity *omochao = TASK_PAYLOAD(t);
    VramHeap_Release(omochao->s.tiles);
    VramHeap_Release(omochao->textSprite.tiles);
    EwramHeap_Release(omochao->notifText);
}