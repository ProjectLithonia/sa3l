#include "global.h"
#include "core.h"
#include "sprite.h"
#include "trig.h"
#include "malloc_vram.h"
#include "mp_link_sync.h"
#include "lib/m4a/m4a.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"
#include "constants/zones.h"

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance boxSprite;
    /* 0x34 */ SpriteInstance contentSprite;
    /* 0x5C */ SpriteAffineParams itemTransform;
    /* 0x68 */ PlayerActor *player;
    /* 0x6C */ s16 worldX;
    /* 0x6E */ s16 worldY;
    /* 0x70 */ s16 qItemOffsetY;
    /* 0x72 */ u8 boxGroup;
    /* 0x73 */ u8 phaseTimer;
    /* 0x74 */ u8 itemCode; // TODO: Is that a 4:4 bitfield?
} MpItemBoxEntity; /* 0x78 */

typedef struct {
    /* 0x00 */ SpriteInstance s;
    /* 0x28 */ s16 worldX;
    /* 0x2A */ s16 worldY;
} CloudEffectEntity; /* 0x2C */

void MpItemBox_TaskAwaitHit(void);
void MpItemBox_OnDestroy(struct TaskNode *t);
void MpItemBox_Open(MpItemBoxEntity *itembox);
void MpItemBox_InitSprites(MpItemBoxEntity *itembox);
void MpItemBox_Draw(u8);
void CloudEffect_Create(s16, s16);
void CloudEffect_TaskPlayOut(void);
void CloudEffect_OnDestroy(struct TaskNode *t);
void MpItemBox_TaskRiseItem(void);
void MpItemBox_TaskHold(void);
void MpItemBox_TaskAwaitRespawn(void);

void MpItemBox_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(MpItemBox_TaskAwaitHit, sizeof(MpItemBoxEntity), 0x2100, 0, MpItemBox_OnDestroy);
    MpItemBoxEntity *itembox = TASK_PAYLOAD(t);
    SpriteInstance *s;

    itembox->base.regionX = regionX;
    itembox->base.regionY = regionY;
    itembox->base.placement = me;
    itembox->base.savedPlacementX = me->x;
    itembox->base.id = id;

    itembox->worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    itembox->worldY = WORLD_FROM_REGION_TILE(me->y, regionY);
    itembox->qItemOffsetY = 0;
    itembox->boxGroup = me->params.rawParams[4];
    itembox->phaseTimer = 0;
    itembox->itemCode = 0;

    s = &itembox->boxSprite;
    s->x = itembox->worldX - gCameraState.x;
    s->y = itembox->worldY - gCameraState.y;

    s = &itembox->contentSprite;
    s->x = itembox->worldX - gCameraState.x;
    s->y = itembox->worldY - gCameraState.y;

    MARK_PLACEMENT_SPAWNED(me);

    MpItemBox_InitSprites(itembox);
}

void MpItemBox_TaskAwaitHit(void)
{
    MpItemBoxEntity *itembox = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s;
    PlayerActor *p;
    s16 worldX, worldY;

    worldX = itembox->worldX;
    worldY = itembox->worldY;

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        EntityPlacement *me = itembox->base.placement;
        MARK_PLACEMENT_PENDING(me, itembox->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    }

    if (gMpLinkSyncSession.stageChoice != itembox->boxGroup) {
        return;
    }

    if (gMpLinkSyncSession.idleTicks > 480) {
        return;
    }

    if (gStageData.itemBoxClaimed == 1) {
        itembox->player = NULL;
        MpItemBox_Open(itembox);

        // NOTE/TODO: The 416 in the condition below might be (< DISPLAY_HEIGHT + 256)
    } else if ((gMpLinkSyncSession.idleTicks > 32) && (gMpLinkSyncSession.idleTicks < 416)) {
        p = &gPlayers[gStageData.playerIndex];
        s = &itembox->boxSprite;
        if (Player_HitboxOverlapsSprite(s, worldX, worldY, 0, p, 1)) {
            itembox->player = p;
            MpItemBox_Open(itembox);
        } else {
            u32 res = Player_CollideSolidSprite(s, worldX, worldY, p, 0);

            if (res) {
                if (res & 0x10000) {
                    p->qWorldY += Q_8_8(res);
                    p->qSpeedAirY = 0;
                } else if (res & 0xC0000) {
                    p->qWorldX += Q_8_8((s16)res >> 8);
                    p->qSpeedAirX = 0;
                    p->qSpeedGround = 0;
                }
            }
        }

    } else {
        SpriteInstance *s;
        p = &gPlayers[gStageData.playerIndex];
        s = &itembox->boxSprite;
        PlayerCollision_DetachFromSprite(s, p);
    }

    MpItemBox_Draw(1);
}

void MpItemBox_Open(MpItemBoxEntity *itembox)
{
    PlayerActor *itemboxPlayer = itembox->player, *p;
    SpriteInstance *s;

    if ((itemboxPlayer != NULL) && (itemboxPlayer->moveState & MOVE_FLAG_IN_AIR)) {
        itemboxPlayer->qSpeedAirY = -Q(3);

        // TODO: This might be a macro?
        // Because "p->moveState |= MOVE_FLAG_IN_AIR;" is already set.
        itemboxPlayer->identityBits.animState = PAS_JUMP;
        itemboxPlayer->identityBits.prevAnimState = PAS_RESET;
        itemboxPlayer->moveState |= MOVE_FLAG_IN_AIR;
        PlayerState_AssignHandler(itemboxPlayer, Player_EnterFall);
    }

    s = &itembox->boxSprite;
    p = &gPlayers[gStageData.playerIndex];
    PlayerCollision_DetachFromSprite(s, p);

    itembox->phaseTimer = 0;
    itembox->itemCode = (gMpLinkSyncSession.itemSetBit + 1) << 4;

    m4aSongNumStart(SFX_ITEMBOX);

    CloudEffect_Create(itembox->worldX, itembox->worldY);

    if (itemboxPlayer != NULL) {
        switch (itembox->itemCode & 0xF0) {
            case 0x10: {
                MpSync_QueueItemBoxEvent(0x10, gStageData.playerIndex);

                gPlayers[gStageData.playerIndex].timerInvisibility = 900;
                gPlayers[gStageData.playerIndex].reserved69 = 0x10;
            } break;

            case 0x20: {
                if (gStageData.vsRivalIndex == gStageData.playerIndex) {
                    itembox->itemCode |= (0xF & ~(1 << gStageData.playerIndex));
                } else {
                    itembox->itemCode |= (0xF & (1 << gStageData.vsRivalIndex));
                }

                MpSync_QueueItemBoxEvent(itembox->itemCode, gStageData.playerIndex);
                VsMosaic_Start(itembox->itemCode);
            } break;
        }
    }

    gRunningTask->entryFn = MpItemBox_TaskRiseItem;
}

void MpItemBox_InitSprites(MpItemBoxEntity *itembox)
{
    SpriteInstance *s = &itembox->boxSprite;

    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_ITEM_BOX);
    s->animId = ANIMATION_ITEM_BOX;
    s->variant = 0;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = Q(0);
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1) | FRAME_BIT_FIELD(MOSAIC, 1);
    SpriteAnim_Step(s);

    s = &itembox->contentSprite;
    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_ITEM_BOX_TYPE);
    s->animId = ANIMATION_ITEM_BOX_TYPE;
    s->variant = 15 + (gMpLinkSyncSession.itemSetBit & 0x1);
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = Q(0);
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1) | FRAME_BIT_FIELD(MOSAIC, 1);
    SpriteAnim_Step(s);

    itembox->itemTransform.rotation = 0;
    itembox->itemTransform.qScaleX = Q(1);
    itembox->itemTransform.qScaleY = Q(1);
    itembox->itemTransform.x = 0;
    itembox->itemTransform.y = 0;
}

void MpItemBox_Draw(u8 param0)
{
    u16 cycleTimer = gMpLinkSyncSession.idleTicks;
    MpItemBoxEntity *itembox = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s;
    u16 screenX, screenY;
    u16 scaleY;

    screenX = itembox->worldX - gCameraState.x;
    screenY = itembox->worldY - gCameraState.y + I(itembox->qItemOffsetY);

    if (param0 == 0) {
        scaleY = 0x100;
    } else {
        if (cycleTimer < 32) {
            scaleY = cycleTimer * 8;

            // NOTE/TODO: The 416 in the condition below might be (< DISPLAY_HEIGHT + 256)
        } else if (cycleTimer < 416) {
            scaleY = 0x100;
        } else {
            scaleY = (480 - cycleTimer) << 2;
        }
    }

    if (scaleY != 0) {
        if ((scaleY & 0xFE00) == 0) {
            itembox->itemTransform.qScaleY = scaleY;
            itembox->itemTransform.x = screenX;
            itembox->itemTransform.y = screenY;

            s = &itembox->contentSprite;

            s->frameFlags = gAffineSlotNext | FRAME_BIT_FIELD(PRIORITY, 1) | FRAME_BIT_FIELD(ROT_SCALE_ENABLE, 1);
            SpriteXform_Apply(s, &itembox->itemTransform);
            s->variant = 15 + gMpLinkSyncSession.itemSetBit;
            SpriteAnim_Step(s);
            SpriteDraw_Emit(s);
            gAffineSlotNext++;

            if (param0 != 0) {
                s = &itembox->boxSprite;

                s->frameFlags = gAffineSlotNext | FRAME_BIT_FIELD(PRIORITY, 1) | FRAME_BIT_FIELD(ROT_SCALE_ENABLE, 1);
                SpriteXform_Apply(s, &itembox->itemTransform);
                SpriteAnim_Step(s);
                SpriteDraw_Emit(s);
                gAffineSlotNext++;
            }
        }
    }
}

void CloudEffect_Create(s16 worldX, s16 worldY)
{
    struct TaskNode *t = Tasks_Spawn(CloudEffect_TaskPlayOut, sizeof(CloudEffectEntity), 0x4040, 0, CloudEffect_OnDestroy);
    CloudEffectEntity *cloud = TASK_PAYLOAD(t);
    SpriteInstance *s = &cloud->s;

    cloud->worldX = worldX;
    cloud->worldY = worldY;

    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_ITEM_BOX_CLOUD_EFFECT);
    s->animId = ANIMATION_ITEM_BOX_CLOUD_EFFECT;
    s->variant = 0;
    s->lastVariantId = -1;
    s->x = worldX - gCameraState.x;
    s->y = worldY - gCameraState.y;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(12);
    s->scriptPos = 0;
    s->qFrameTimer = Q(0);
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
}

void MpItemBox_OnDestroy(struct TaskNode *t)
{
    MpItemBoxEntity *itembox = TASK_PAYLOAD(t);
    VramHeap_Release(itembox->boxSprite.tiles);
    VramHeap_Release(itembox->contentSprite.tiles);
}

void CloudEffect_OnDestroy(struct TaskNode *t)
{
    CloudEffectEntity *itembox = TASK_PAYLOAD(t);
    VramHeap_Release(itembox->s.tiles);
}

void MpItemBox_TaskRiseItem(void)
{
    MpItemBoxEntity *itembox = TASK_PAYLOAD(gRunningTask);

    if (itembox->phaseTimer++ >= 60) {
        itembox->phaseTimer = 0;
        gRunningTask->entryFn = MpItemBox_TaskHold;
    } else {
        itembox->qItemOffsetY -= Q(1);
    }

    MpItemBox_Draw(0);
}

void MpItemBox_TaskHold(void)
{
    MpItemBoxEntity *itembox = TASK_PAYLOAD(gRunningTask);

    if (itembox->phaseTimer++ >= 30) {
        gRunningTask->entryFn = MpItemBox_TaskAwaitRespawn;
    } else {
        MpItemBox_Draw(0);
    }
}

void MpItemBox_TaskAwaitRespawn(void)
{
    MpItemBoxEntity *itembox = TASK_PAYLOAD(gRunningTask);

    if (gMpLinkSyncSession.idleTicks >= 480) {
        itembox->qItemOffsetY = 0;
        itembox->phaseTimer = 0;
        itembox->itemCode = 0;
        gRunningTask->entryFn = MpItemBox_TaskAwaitHit;
    }
}

void CloudEffect_TaskPlayOut(void)
{
    CloudEffectEntity *cloud = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &cloud->s;

    s->x = cloud->worldX - gCameraState.x;
    s->y = cloud->worldY - gCameraState.y;

    if (SpriteAnim_Step(s) != ANIM_STEP_FINISHED) {
        SpriteDraw_Emit(s);
    } else {
        Tasks_Kill(gRunningTask);
    }
}