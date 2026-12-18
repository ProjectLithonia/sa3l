#include <string.h>
#include "global.h"
#include "task.h"
#include "malloc_vram.h"
#include "game/game_over.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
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
    /* 0x0C */ SpriteInstance s[2];
    /* 0x5C */ SpriteInstance raySprites[2];
    /* 0xAC */ void *tiles;
    /* 0xB0 */ u8 variantBase;
    /* 0xB1 */ u8 destinationAct;
    /* 0xB2 */ u8 warpDelay;
    /* 0xB3 */ u8 rayActive;
} BonusUfoEntity; /* 0xB4 */

void BonusUfo_TaskWatchPlayers(void);
void BonusUfo_TaskPullPlayer(void);
void BonusUfo_TaskWarp(void);
void BonusUfo_DisplayRay(void);
void BonusUfo_InitSprites(BonusUfoEntity *);
bool16 BonusUfo_UpdateDisplay();
void BonusUfo_OnDestroy(struct TaskNode *);

extern const u16 kBonusUfoActSlots[3];
// const u16 kBonusUfoActSlots[3] = {ACT_SLOT_BOSS, ACT_SLOT_BONUS_CAPSULE, ACT_SLOT_BONUS_ENEMIES};

void BonusUfo_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t;
    BonusUfoEntity *ufo;
    SpriteInstance *s;
    u16 array[ARRAY_COUNT(kBonusUfoActSlots)];
    s16 i;
    s16 worldX, worldY;

    memcpy(array, kBonusUfoActSlots, sizeof(kBonusUfoActSlots));

#ifndef NON_MATCHING
    // NOTE: Result is unused, but agbcc always generates loops...
    i = FIRST_SET_BIT_WITH_ITER(me->params.rawParams[4], (s32)ARRAY_COUNT(array), i);
#endif

    t = Tasks_Spawn(BonusUfo_TaskWatchPlayers, sizeof(BonusUfoEntity), 0x2100, 0, BonusUfo_OnDestroy);
    ufo = TASK_PAYLOAD(t);

    ufo->base.regionX = regionX;
    ufo->base.regionY = regionY;
    ufo->base.placement = me;
    ufo->base.savedPlacementX = me->x;
    ufo->base.id = id;

    // NOTE: 'i' is implicitly incremented here! (does not match otherwise)
    FIRST_SET_BIT_WITH_ITER(me->params.rawParams[4], 3, i);

    ufo->destinationAct = array[i];
    ufo->warpDelay = DURATION_FRAMES(0, 1);
    ufo->rayActive = 0;

    worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, regionY);

    s = &ufo->s[0];
    s->x = worldX;
    s->y = worldY;

    s = &ufo->s[1];
    s->x = worldX;
    s->y = worldY;

    s = &ufo->raySprites[0];
    s->x = worldX;
    s->y = worldY;

    s = &ufo->raySprites[1];
    s->x = worldX;
    s->y = worldY;

    MARK_PLACEMENT_SPAWNED(me);

    BonusUfo_InitSprites(ufo);
}

void BonusUfo_TaskWatchPlayers(void)
{
    u8 zone = gStageData.zone;
    BonusUfoEntity *ufo = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = ufo->base.placement;
    s32 qWorldX, qWorldY;
    s32 qLeft, qRight;
    s32 qTop, qBottom;
    PlayerActor *p;

    qWorldX = Q(WORLD_FROM_REGION_TILE(ufo->base.savedPlacementX, ufo->base.regionX));
    qWorldY = Q(WORLD_FROM_REGION_TILE(me->y, ufo->base.regionY));
    qTop = qWorldY + Q(me->params.signedParams[1] * TILE_WIDTH);
    qBottom = qTop + Q(me->params.rawParams[3] * TILE_WIDTH);
    qLeft = qWorldX + Q(me->params.signedParams[0] * TILE_WIDTH);
    qRight = qLeft + Q(me->params.rawParams[2] * TILE_WIDTH);

    p = &gPlayers[gStageData.playerIndex];

    if (zone > ZONE_INDEX_6) {
        zone = 0;
    }

    if (((ufo->destinationAct == 7) && ((ACTIVE_SAVE_PTR->stageClearBits[zone] & 0x7) == 7)) || ((ufo->destinationAct == 8) && !(gStageData.bonusGamesPlayed[zone] & BONUS_PLAYED_CAPSULE))
        || ((ufo->destinationAct == 9) && !(gStageData.bonusGamesPlayed[zone] & BONUS_PLAYED_ENEMIES))) {
        if (!(p->moveState & (MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_EXITING_ACT | MOVE_FLAG_DEAD | MOVE_FLAG_IN_AIR))) {
            s16 anim0 = p->identityBits.animState;
            if ((p->identityBits.animState != PAS_KNUCKLES_WALL_GRAB) // NOTE: Direct var load for matching
                && (anim0 != PAS_KNUCKLES_WALL_CLIMB) //
                && (anim0 != PAS_KNUCKLES_WALL_SPIN_DASH) //
                && (anim0 != PAS_KNUCKLES_WALL_CLIMB_OVER) //
                && (gStageData.playerIndex == 0) //
                && (ABS(p->qSpeedGround) < Q(0.5)) //
                && (p->qWorldX > qLeft) //
                && (p->qWorldX < qRight) //
                && (p->qWorldY > qTop) //
                && (p->qWorldY < qBottom)) { //
                gStageData.stageState = STAGE_STATE_WARPING;

                PlayerTag_AbortCharge(p);
                StageAudio_PlaySong(SFX_BONUS_UFO);

                p->identityBits.animState = PAS_LOOK_UP;
                PlayerState_AssignHandler(p, PlayerState_AwaitStageExit);

                ufo->rayActive = 1;

                if (ufo->destinationAct == ACT_SLOT_BOSS) {
                    if (BIT_TEST_MASK(ACTIVE_SAVE_PTR->stageClearBits[zone], ACT_SLOT_STAGE_1)) {
                        ufo->variantBase = 8;
                    } else if ((ACTIVE_SAVE_PTR->stageClearBits[zone] & ACT_UNLOCK_MASK_INITIAL) == ACT_UNLOCK_MASK_INITIAL) {
                        ufo->variantBase = 4;
                    }
                } else {
                    ufo->variantBase = 0;
                }

                ufo->s[0].variant = ufo->variantBase + 1;
                ufo->s[1].variant = ufo->variantBase + 1;
                gRunningTask->entryFn = BonusUfo_TaskPullPlayer;
            }
        }
    }

    BonusUfo_UpdateDisplay();
}

void BonusUfo_TaskPullPlayer(void)
{
    BonusUfoEntity *ufo = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = ufo->base.placement;
    PlayerActor *p;
    s32 qWorldX, qWorldY;

    if (ufo->warpDelay == 0) {
        qWorldX = Q(WORLD_FROM_REGION_TILE(ufo->base.savedPlacementX, ufo->base.regionX));
        qWorldY = Q(WORLD_FROM_REGION_TILE(me->y, ufo->base.regionY));

        p = &gPlayers[gStageData.playerIndex];

        if (p->qWorldX < qWorldX) {
            p->qWorldX += Q(1);
        } else if (p->qWorldX > qWorldX) {
            p->qWorldX -= Q(1);
        }

        if (p->qWorldY > qWorldY) {
            p->qWorldY -= Q(1);
        }

        if (p->qWorldY <= qWorldY) {
            ufo->raySprites[0].variant++;
            ufo->raySprites[1].variant++;
            gRunningTask->entryFn = BonusUfo_TaskWarp;
        }
    } else {
        ufo->warpDelay--;
    }

    if (BonusUfo_UpdateDisplay()) {
        BonusUfo_DisplayRay();
    }
}

void BonusUfo_TaskWarp(void)
{
    BonusUfoEntity *ufo = TASK_PAYLOAD(gRunningTask);
    PlayerActor *p;

    if ((ufo->raySprites[0].frameFlags & FRAME_BIT_MASK_ANIM_OVER) && (ufo->rayActive != 0)) {
        ufo->rayActive = 0;

        ufo->s[0].variant = ufo->variantBase + 2;
        ufo->s[1].variant = ufo->variantBase + 2;

        StageAudio_StopSong(SFX_BONUS_UFO);
    } else if ((ufo->s[0].frameFlags & FRAME_BIT_MASK_ANIM_OVER) && (ufo->s[0].variant != ufo->variantBase + 3)) {
        ufo->s[0].variant = ufo->variantBase + 3;
        ufo->s[1].variant = ufo->variantBase + 3;

        p = &gPlayers[gStageData.playerIndex];
        p->gimmickArg = ufo->destinationAct;
        p->gimmickArg += gStageData.zone * 10;

        PlayerState_AssignHandler(p, PlayerGimmick_EnterBonusUfoWarp);
    }

    if (BonusUfo_UpdateDisplay()) {
        if (ufo->rayActive != 0) {
            BonusUfo_DisplayRay();
        }
    }
}

void BonusUfo_InitSprites(BonusUfoEntity *ufo)
{
    void *tilesUfo;
    void *tilesRay;
    u8 zone;
    s16 i;

    ufo->tiles = VramHeap_Acquire(ANIM_TILE_BUDGET(ANIMATION_BONUS_UFO) + ANIM_TILE_BUDGET(ANIMATION_BONUS_UFO_RAY));
    tilesUfo = ufo->tiles;
    tilesRay = ufo->tiles + ANIM_TILE_BUDGET(ANIMATION_BONUS_UFO) * TILE_SIZE_4BPP;
    zone = gStageData.zone;
    gStageData.bonusGamesPlayed[zone];

    for (i = 0; i < 2; i++) {
        SpriteInstance *s = &ufo->s[i];
        SpriteInstance *s3 = &ufo->raySprites[i];

        s->tiles = tilesUfo;

        if (ufo->destinationAct == ACT_SLOT_BOSS) {
            if (ZONE_ACT_CLEARED(zone, BOSS)) {
                s->animId = ANIMATION_BONUS_UFO;
                ufo->variantBase = 8; // "closed"
            } else {
                if (ZONE_ALL_ACTS_CLEARED(zone)) {
                    s->animId = ANIMATION_BONUS_UFO;
                    ufo->variantBase = 4; // "active"
                } else {
                    s->animId = ANIMATION_BONUS_UFO;
                    ufo->variantBase = 7;
                }
            }
        } else if (((ufo->destinationAct == ACT_SLOT_BONUS_CAPSULE) && !(gStageData.bonusGamesPlayed[zone] & BONUS_PLAYED_CAPSULE))
                   || ((ufo->destinationAct == ACT_SLOT_BONUS_ENEMIES) && !(gStageData.bonusGamesPlayed[zone] & BONUS_PLAYED_ENEMIES))) {
            s->animId = ANIMATION_BONUS_UFO;
            ufo->variantBase = 0;
        } else {
            s->animId = ANIMATION_BONUS_UFO;
            ufo->variantBase = 3;
        }
        // _080418D6

        s->variant = ufo->variantBase;
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(11);
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->lastVariantId = -1;
        s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
        s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);

        if (i != 0) {
            FRAME_BIT_RAISE(s, X_FLIP);
        }

        SpriteAnim_Step(s);

        s3->tiles = tilesRay;
        s3->animId = ANIMATION_BONUS_UFO_RAY;
        s3->variant = 0;
        s3->oamOrderBits = SPRITE_OAM_ORDER_BITS(12);
        s3->scriptPos = 0;
        s3->qFrameTimer = 0;
        s3->lastVariantId = -1;
        s3->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
        s3->paletteSlot = 0;
        s3->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
        s3->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);

        if (i != 0) {
            FRAME_BIT_RAISE(s3, X_FLIP);
        }

        SpriteAnim_Step(s3);
    }
}

bool16 BonusUfo_UpdateDisplay(void)
{
    BonusUfoEntity *ufo = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &ufo->s[0];
    SpriteInstance *s2 = &ufo->s[1];
    EntityPlacement *me = ufo->base.placement;
    s16 worldX, worldY;

    worldX = WORLD_FROM_REGION_TILE(ufo->base.savedPlacementX, ufo->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, ufo->base.regionY);

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        MARK_PLACEMENT_PENDING(me, ufo->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return FALSE;
    } else {
        s32 screenX, screenY;

        screenX = worldX - gCameraState.x;
        s->x = screenX;
        s2->x = screenX;
        screenY = worldY - gCameraState.y;
        s->y = screenY;
        s2->y = screenY;
        SpriteAnim_Step(s);
        SpriteAnim_Step(s2);
        SpriteDraw_Emit(s);
        SpriteDraw_Emit(s2);
    }

    return TRUE;
}

void BonusUfo_OnDestroy(struct TaskNode *t)
{
    BonusUfoEntity *ufo = TASK_PAYLOAD(t);
    VramHeap_Release(ufo->tiles);
}

void BonusUfo_DisplayRay(void)
{
    BonusUfoEntity *ufo = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &ufo->s[0];
    SpriteInstance *s3 = &ufo->raySprites[0];
    SpriteInstance *s4 = s3 + 1;

    s3->x = s->x;
    s4->x = s->x;
    s3->y = s->y;
    s4->y = s->y;
    SpriteAnim_Step(s3);
    SpriteAnim_Step(s4);
    SpriteDraw_Emit(s3);
    SpriteDraw_Emit(s4);
}