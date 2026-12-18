#include "global.h"
#include "core.h"
#include "malloc_vram.h"
#include "game/game_over.h"
#include "game/shared/rings_manager.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/sa3/stage/stage.h"
#include "constants/animations.h"
#include "constants/move_states.h"
#include "constants/songs.h"
#include "mp_link_sync.h"

typedef struct ItemBoxMonitor {
    /* 0x00 */ EntityPlacement *mapEntity;
    /* 0x04 */ u8 entityXKey;
    /* 0x05 */ u8 id;
    /* 0x06 */ u8 itemKind;
    /* 0x07 */ u8 stateFrames;
    /* 0x08 */ u8 breakerKind;
    /* 0x09 */ u8 rouletteSlot;
    /* 0x0A */ s16 regionX;
    /* 0x0C */ s16 regionY;
    /* 0x0E */ u8 pad0E[0x2];
    /* 0x10 */ s16 qIconOffsetY;
    /* 0x10 */ s16 pad12;
    /* 0x14 */ PointS32 worldPos;
    /* 0x1C */ SpriteInstance s;
    /* 0x44 */ SpriteInstance sprIcon;
    /* 0x6C */ PlayerActor *p;
} ItemBoxMonitor; /* 0x70 */

void Player_OfferTarget(s32, s32); /* extern */
void PlayerMp_StartTeleport(PlayerActor *); /* extern */
void PlayerFx_ShowMpItemStatusIcon(PlayerActor *); /* extern */
void PlayerFx_SpawnRingGainEffect(PlayerActor *); /* extern */
void MpSync_QueueTeleportReadyReset(); /* extern */
void MpSync_QueueEntityRemovedEvent(EntityPlacement *me); /* extern */
void MpSync_QueueRingGainEvent(u16, u16); /* extern */
void MpSync_QueueSlowItemEvent(u16, u16); /* extern */
void MpSync_QueueSpeedupItemEvent(u16, u16); /* extern */
void MpSync_QueueConfusionItemEvent(u16, u16); /* extern */
void MpSync_QueueLivesSyncEvent(); /* extern */
void BadnikExplosion_Create(s32, s32, s32, s32, s32, s32); /* extern */
void ItemBox_OnDestroy(TaskNode *); /* static */
const u16 kItemBoxBodyAnims[2][2] = { { ANIMATION_ITEM_BOX, 0 }, { ANIMATION_ITEM_BOX, 1 } };
const u16 kItemBoxIconAnims[16][3] = {
    { ANIMATION_ITEM_BOX_TYPE, 0, 4 },  { ANIMATION_ITEM_BOX_TYPE, 10, 4 }, { ANIMATION_ITEM_BOX_TYPE, 11, 4 }, { ANIMATION_ITEM_BOX_TYPE, 9, 4 },
    { ANIMATION_ITEM_BOX_TYPE, 8, 4 },  { ANIMATION_ITEM_BOX_TYPE, 7, 4 },  { ANIMATION_ITEM_BOX_TYPE, 5, 4 },  { ANIMATION_ITEM_BOX_TYPE, 6, 4 },
    { ANIMATION_ITEM_BOX_TYPE, 17, 4 }, { ANIMATION_ITEM_BOX_TYPE, 18, 4 }, { ANIMATION_ITEM_BOX_TYPE, 21, 4 }, { ANIMATION_ITEM_BOX_TYPE, 12, 4 },
    { ANIMATION_ITEM_BOX_TYPE, 19, 4 }, { ANIMATION_ITEM_BOX_TYPE, 13, 4 }, { ANIMATION_ITEM_BOX_TYPE, 20, 4 }, { ANIMATION_ITEM_BOX_TYPE, 14, 4 },
};
const u16 kItemBoxExtraLifeIcons[5][3] = {
    { ANIMATION_ITEM_BOX_TYPE, 0, 4 }, { ANIMATION_ITEM_BOX_TYPE, 1, 4 }, { ANIMATION_ITEM_BOX_TYPE, 3, 4 },
    { ANIMATION_ITEM_BOX_TYPE, 2, 4 }, { ANIMATION_ITEM_BOX_TYPE, 4, 4 },
};
const u8 kItemBoxRandomRingAmounts[16] = { 1, 5, 10, 30, 50, //
                                         1, 5, 10, 30, 50, //
                                         1, 5, 10, 30, 50, //
                                         1 };
const u16 kItemBoxRouletteItems[][2] = { 3, 9, 13, 14, 4, 10, 11, 12, 1, 8, 15, 15 };

void ItemBox_RefreshItem(ItemBoxMonitor *itembox, s32 initIcon);
void ItemBox_Break(ItemBoxMonitor *itembox);
void ItemBox_TaskRaiseIcon(void);
bool32 ItemBox_HandleContacts(ItemBoxMonitor *itembox);
bool32 ItemBox_CollidePlayer(SpriteInstance *s, s32 worldX, s32 worldY, u8 hbIndexSpr, PlayerActor *p, u8 hbIndexPlayer);
bool32 ItemBox_CollideCheese(SpriteInstance *s, s32 worldX, s32 worldY, u8 hbIndex);
void ItemBox_Draw(ItemBoxMonitor *itembox, s32 iconOnly);

bool32 ItemBox_IsOutOfCamRange(s32 x, s32 y);

void ItemBox_TaskIdle(void);
void ItemBox_TaskHoldIcon(void);
void ItemBox_GrantItem(ItemBoxMonitor *itembox);
extern void StageStats_AddLives(u16 count);

void ItemBox_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    TaskNode *t;
    ItemBoxMonitor *itembox;
    SpriteInstance *s;
    u32 itemIndex;

    if (ACTIVE_PLAY_MODE == PLAY_MODE_TIME_TRIAL || ACTIVE_PLAY_MODE == PLAY_MODE_BOSS_TIME_TRIAL) {
        if (me->index == 0) {
            MARK_PLACEMENT_SPAWNED(me);
            return;
        } else if (me->index == 3) {
            me->index = 2;
        }
    } else if ((u8)ACTIVE_PLAY_MODE == GAME_MODE_MP_MULTI_PACK) {
        me->index = 17;
    }
    t = Tasks_Spawn(ItemBox_TaskIdle, sizeof(ItemBoxMonitor), 0x2000U, 0U, ItemBox_OnDestroy);
    itembox = TASK_PAYLOAD(t);
    itembox->itemKind = me->index;
    itembox->qIconOffsetY = 0;
    itembox->worldPos.x = WORLD_FROM_REGION_TILE(me->x, regionX);
    itembox->worldPos.y = WORLD_FROM_REGION_TILE(me->y, regionY);
    itembox->regionX = regionX;
    itembox->regionY = regionY;
    itembox->mapEntity = me;
    itembox->entityXKey = me->x;
    itembox->id = id;
    itembox->p = NULL;

    s = &itembox->s;
    s->tiles = VramHeap_Acquire(0x10);
    s->animId = ANIMATION_ITEM_BOX;
    s->variant = 0;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0x1000;
    SpriteAnim_Step(s);

    s = &itembox->sprIcon;
    s->tiles = VramHeap_Acquire(4);
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0x1000;
    ItemBox_RefreshItem(itembox, 1);

    MARK_PLACEMENT_SPAWNED(me);
}

void ItemBox_RefreshItem(ItemBoxMonitor *itembox, s32 initIcon)
{
    u16 rouletteTick;
    u32 isBackfire;
    u32 variantColumn;

    if (ACTIVE_PLAY_MODE != GAME_MODE_MP_MULTI_PACK) {
        if (initIcon == 0) {
            return;
        }
        if (itembox->itemKind == 0) {
            s16 character;
            itembox->sprIcon.frameFlags |= 0x40000;
            itembox->sprIcon.paletteSlot = gStageData.playerIndex;
            character = gPlayers[gStageData.playerIndex].identityBits.character;
            itembox->sprIcon.animId = kItemBoxExtraLifeIcons[character][0];
            itembox->sprIcon.variant = kItemBoxExtraLifeIcons[character][1];
        } else {
            itembox->sprIcon.animId = kItemBoxIconAnims[itembox->itemKind][0];
            itembox->sprIcon.variant = kItemBoxIconAnims[itembox->itemKind][1];
        }
        SpriteAnim_Step(&itembox->sprIcon);
        return;
    }
    rouletteTick = gStageData.timer >> 5;
    variantColumn = (u16)Div((s32)rouletteTick, 6);
    itembox->rouletteSlot = rouletteTick - (variantColumn * 6);
    switch (itembox->rouletteSlot) {
        case 0: {
            // TODO: Fake-match!
#ifndef NON_MATCHING
            register s32 slot0Backfire asm("r1");
#else
            s32 slot0Backfire;
#endif
            variantColumn = variantColumn & 0xF;
            slot0Backfire = 0;
            if ((variantColumn == 2) || (variantColumn == 7) || (variantColumn == 12)) {
                slot0Backfire = 1;
            }
            variantColumn = slot0Backfire;
            asm("");
        } break;
        case 1:
            variantColumn = variantColumn & 7;
            isBackfire = 0;
            if ((variantColumn != 1) && (variantColumn != 4)) {
                isBackfire = (variantColumn ^ 6) ? 1 : 0;
            }

            variantColumn = isBackfire;
            break;
        case 2:
            variantColumn = variantColumn & 0xF;
            isBackfire = 0;
            if (variantColumn == 4 || variantColumn == 9 || variantColumn == 14) {
                isBackfire = 1;
            }
            variantColumn = isBackfire;
            break;
        case 3:
            variantColumn = variantColumn & 7;
            isBackfire = 0;
            if ((variantColumn != 2) && (variantColumn != 4)) {
                isBackfire = (7 ^ variantColumn) ? 1 : 0;
            }
            variantColumn = isBackfire;
            break;
        case 4:
            variantColumn = variantColumn & 0xF;
            isBackfire = 0;
            if ((variantColumn == 3) || (variantColumn == 8) || (variantColumn == 0xD)) {
                isBackfire = 1;
            }
            variantColumn = isBackfire;
            break;
        case 5:
            variantColumn = 0;
            break;
        default:
            itembox->rouletteSlot = 0;
            variantColumn = 1 & rouletteTick;
            break;
    }
    itembox->itemKind = kItemBoxRouletteItems[itembox->rouletteSlot][variantColumn];
    itembox->s.animId = kItemBoxBodyAnims[variantColumn][0];
    itembox->s.variant = kItemBoxBodyAnims[variantColumn][1];
    SpriteAnim_Step(&itembox->s);
    itembox->sprIcon.animId = kItemBoxIconAnims[itembox->itemKind][0];
    itembox->sprIcon.variant = kItemBoxIconAnims[itembox->itemKind][1];
    SpriteAnim_Step(&itembox->sprIcon);
}

void ItemBox_TaskIdle()
{
    PlayerActor *p;
    s16 i;

    ItemBoxMonitor *itembox = TASK_PAYLOAD(gRunningTask);

    if (!PLAY_MODE_IS_SOLO(ACTIVE_PLAY_MODE) && ((s8)itembox->mapEntity->x == -3)) {
        itembox->p = NULL;
        ItemBox_Break(itembox);
        return;
    }
    if (ItemBox_HandleContacts(itembox) != 0) {
        ItemBox_Break(itembox);
    } else {
        ItemBox_RefreshItem(itembox, 0);
    }

    if (ItemBox_IsOutOfCamRange(itembox->worldPos.x, itembox->worldPos.y) != 0) {
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            p = PLAYER_FROM_SLOT_B(i);
            PlayerCollision_DetachFromSprite(&itembox->s, p);
        }
        MARK_PLACEMENT_PENDING(itembox->mapEntity, itembox->entityXKey);
        Tasks_Kill(gRunningTask);
        return;
    } else {
        Player_OfferTarget(Q(itembox->worldPos.x), Q(itembox->worldPos.y));
        ItemBox_Draw(itembox, 0);
    }
}

void ItemBox_Break(ItemBoxMonitor *itembox)
{
    PlayerActor *p;
    PlayerActor *boxPlayer;
    s16 i;

    BadnikExplosion_Create(Q(itembox->worldPos.x), Q(itembox->worldPos.y), 0, 0, 1, 0);
    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = PLAYER_FROM_SLOT_A(i);
        CpuFill16(0, &itembox->s.hitboxSlots[0].bounds, sizeof(itembox->s.hitboxSlots[0].bounds));
        Player_CollideSolidSprite(&itembox->s, itembox->worldPos.x, itembox->worldPos.y, p, 0);
    }

    boxPlayer = itembox->p;
    if (boxPlayer != NULL) {
        if ((itembox->breakerKind != 1) || (boxPlayer->moveState & MOVE_FLAG_IN_AIR)) {
            PlayerDrawBlock *spi = boxPlayer->bodyDraw;
            if (((spi->s.animId != 570 || spi->s.variant != 1) && (spi->s.animId != 363 || spi->s.variant != 0)
                 && (spi->s.animId != 38 || spi->s.variant != 0) && (spi->s.animId != 37 || spi->s.variant != 0) && (itembox->breakerKind != 2)
                 && (spi->s.animId != 42 || spi->s.variant != 0) && (spi->s.animId != 531 || spi->s.variant != 0)
                 && (spi->s.animId != 689 || spi->s.variant != 0) && (boxPlayer->identityBits.animState != PAS_AMY_SLIDE_ATTACK)
                 && (boxPlayer->identityBits.animState != PAS_KNUCKLES_UPPERCUT) && (boxPlayer->identityBits.animState != PAS_TAILS_ATTACK_FLY))) {
                boxPlayer->qSpeedAirY = -Q(3);
                boxPlayer->identityBits.prevAnimState = PAS_RESET;
            }
        } else {
            PlayerBoost_Cancel(boxPlayer);
        }
    }
    PlayerSfx_Start(boxPlayer, SFX_ITEMBOX);
    itembox->stateFrames = 0;
    if ((PLAY_MODE_IS_LINKED(ACTIVE_PLAY_MODE)) && (boxPlayer != NULL)
        && (((boxPlayer->identityBits.inputSource == 1)) || (boxPlayer->identityBits.inputSource == 2))) {
        MpSync_QueueEntityRemovedEvent(itembox->mapEntity);
    }
    gRunningTask->entryFn = ItemBox_TaskRaiseIcon;
}

void ItemBox_GrantItem(ItemBoxMonitor *itembox)
{
    PlayerActor *player;
    PlayerActor *partner;
    s16 memberSlot;
    u8 pid;
    s16 playerSlot;
    s16 rings;

    if ((itembox->p != NULL) && !(itembox->p->moveState & MOVE_FLAG_DEAD)) {
        switch (itembox->itemKind) {
            case 0:
                StageStats_AddLives(1);
                if (ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
                    MpSync_QueueLivesSyncEvent();
                }
                break;
            case 6:
                itembox->p->shieldFlags &= ~0x20;
                itembox->p->shieldFlags |= 0x10;
                break;
            case 7:
                itembox->p->shieldFlags &= ~0x10;
                itembox->p->shieldFlags |= 0x20;
                break;
            case 5:
                itembox->p->starPowerFrames = 0x4B0;
                itembox->p->shieldFlags |= 0x40;
                break;
            case 4:
                itembox->p->speedShoesFrames = 0x4B0;
                itembox->p->slowItemFrames = 0;
                itembox->p->timerConfusion = 0;
                if (ACTIVE_PLAY_MODE == GAME_MODE_MP_MULTI_PACK) {
                    for (playerSlot = 0; playerSlot < MULTI_ROSTER_SIZE; playerSlot++) {
                        if (&gPlayers[playerSlot] == itembox->p) {
                            break;
                        }
                    }
                    MpSync_QueueSpeedupItemEvent(playerSlot, 0);
                }
                break;
            case 2:
                StageStats_AddRings(10);
                StageAudio_PlaySong(SFX_RING_OLD_2);
                break;
            case 15: {
                gMpLinkSyncSession.teleportSeenMask = 0;
                gMpLinkSyncSession.teleportFlagBits = 0;
                MpSync_QueueTeleportReadyReset();
                for (pid = 0; pid < 4; pid++) {
#ifdef APPLY_ORIGINAL_BUGFIXES
                    // TODO: Is this correct or should this be gPlayers[PLAYER_SLOT_A] and only set just before it's (supposed to be) used below?
                    player = &gPlayers[pid];
#endif
                    if (&gPlayers[pid] == itembox->p) {
                        break;
                    }
                }
                if (BIT_EXTRACT(gMpLinkSyncSession.teleportFlagBits, (pid + 4))) {
                    if (!(player->moveState & MOVE_FLAG_TAG_SUMMONED)) { // TODO/BUG: 'player' not set here?
                        PlayerMp_StartTeleport(itembox->p);
                    }
                }
            } break;
            case 11:
                for (playerSlot = 0; playerSlot < 4; playerSlot++) {
                    if ((&gPlayers[playerSlot] != itembox->p) && (playerSlot != itembox->p->identityBits.partnerIndex)) {
                        player = &gPlayers[playerSlot];
                        player->timerConfusion = 600;
                        player->slowItemFrames = 0;
                        player->speedShoesFrames = 0;
                        PlayerFx_ShowMpItemStatusIcon(player);
                    }
                }
                for (playerSlot = 0; playerSlot < 4; playerSlot++) {
                    if (&gPlayers[playerSlot] == itembox->p) {
                        break;
                    }
                }
                MpSync_QueueConfusionItemEvent(playerSlot, 0);
                break;
            case 12:
                itembox->p->timerConfusion = 600;
                itembox->p->slowItemFrames = 0;
                itembox->p->speedShoesFrames = 0;
                PlayerFx_ShowMpItemStatusIcon(itembox->p);
                {
                    partner = &gPlayers[itembox->p->identityBits.partnerIndex];
                    partner->timerConfusion = 600;
                    partner->slowItemFrames = 0;
                    partner->speedShoesFrames = 0;
                    PlayerFx_ShowMpItemStatusIcon(partner);
                }
                for (playerSlot = 0; playerSlot < 4; playerSlot++) {
                    if (&gPlayers[playerSlot] == itembox->p) {
                        break;
                    }
                }
                MpSync_QueueConfusionItemEvent(playerSlot, 1);
                break;
            case 13:
                for (playerSlot = 0; playerSlot < 4; playerSlot++) {
                    if ((&gPlayers[playerSlot] != itembox->p) && (playerSlot != itembox->p->identityBits.partnerIndex)) {
                        player = &gPlayers[playerSlot];
                        player->slowItemFrames = 600;
                        player->timerConfusion = 0;
                        player->speedShoesFrames = 0;
                        PlayerFx_ShowMpItemStatusIcon(player);
                    }
                }
                for (playerSlot = 0; playerSlot < 4; playerSlot++) {
                    if (&gPlayers[playerSlot] == itembox->p) {
                        break;
                    }
                }
                MpSync_QueueSlowItemEvent(playerSlot, 0);
                break;
            case 14:
                itembox->p->slowItemFrames = 600;
                itembox->p->timerConfusion = 0;
                itembox->p->speedShoesFrames = 0;
                PlayerFx_ShowMpItemStatusIcon(itembox->p);
                {
                    partner = &gPlayers[itembox->p->identityBits.partnerIndex];
                    partner->slowItemFrames = 600;
                    partner->timerConfusion = 0;
                    partner->speedShoesFrames = 0;
                    PlayerFx_ShowMpItemStatusIcon(partner);
                }
                for (playerSlot = 0; playerSlot < 4; playerSlot++) {
                    if (&gPlayers[playerSlot] == itembox->p) {
                        break;
                    }
                }
                MpSync_QueueSlowItemEvent(playerSlot, 1);
                break;
            case 10:
                for (playerSlot = 0; playerSlot < 4; playerSlot++) {
                    if (&gPlayers[playerSlot] == itembox->p) {
                        break;
                    }
                }
                MpSync_QueueSpeedupItemEvent(playerSlot, 1);
                break;
            case 1: {
                if (ACTIVE_PLAY_MODE == GAME_MODE_MP_MULTI_PACK) {
                    for (playerSlot = 0; playerSlot < 4; playerSlot++) {
                        PlayerActor *player = &gPlayers[playerSlot];
                        if (player == itembox->p) {
                            PlayerFx_SpawnRingGainEffect(player);
                            break;
                        }
                    }
                    MpSync_QueueRingGainEvent(1 & playerSlot, 5);
                    for (memberSlot = 0; memberSlot < 4; memberSlot++) {
                        if ((memberSlot & 1) == (1 & playerSlot)) {
                            PlayerFx_SpawnRingGainEffect(&gPlayers[memberSlot]);
                        }
                    }
                }
                StageStats_AddRings(5);
                StageAudio_PlaySong(SFX_RING_OLD_2);
            } break;
            case 8:
                for (playerSlot = 0; playerSlot < 4; playerSlot++) {
                    if (&gPlayers[playerSlot] == itembox->p) {
                        break;
                    }
                }
                MpSync_QueueRingGainEvent(~playerSlot & 1, 5);
                for (memberSlot = 0; memberSlot < 4; memberSlot++) {
                    if ((memberSlot & 1) != (playerSlot & 1)) {
                        PlayerFx_SpawnRingGainEffect(&gPlayers[memberSlot]);
                    }
                }
                break;
            case 3:
                if (ACTIVE_PLAY_MODE == PLAY_MODE_TIME_TRIAL) {
                    rings = 10;
                } else {
                    rings = kItemBoxRandomRingAmounts[LCG_NEXT_U32() % ARRAY_COUNT(kItemBoxRandomRingAmounts)];
                }
                if (ACTIVE_PLAY_MODE == GAME_MODE_MP_MULTI_PACK) {
                    for (playerSlot = 0; playerSlot < 4; playerSlot++) {
                        if (&gPlayers[playerSlot] == itembox->p) {
                            break;
                        }
                    }
                    MpSync_QueueRingGainEvent(playerSlot & 1, (u16)rings);
                    for (memberSlot = 0; memberSlot < 4; memberSlot++) {
                        if ((memberSlot & 1) == (playerSlot & 1)) {
                            PlayerFx_SpawnRingGainEffect(&gPlayers[memberSlot]);
                        }
                    }
                }
                StageStats_AddRings(rings);
                StageAudio_PlaySong(SFX_RING_OLD_2);
                break;
            case 9:
                rings = kItemBoxRandomRingAmounts[LCG_NEXT_U32() % ARRAY_COUNT(kItemBoxRandomRingAmounts)];
                for (playerSlot = 0; playerSlot < 4; playerSlot++) {
                    if (&gPlayers[playerSlot] == itembox->p) {
                        break;
                    }
                }
                MpSync_QueueRingGainEvent(~playerSlot & 1, rings);
                for (memberSlot = 0; memberSlot < 4; memberSlot++) {
                    if ((memberSlot & 1) != (playerSlot & 1)) {
                        PlayerFx_SpawnRingGainEffect(&gPlayers[memberSlot]);
                    }
                }
                StageAudio_PlaySong(SFX_RING_OLD_2);
                break;
            default:
                return;
        }
    }

    itembox->stateFrames = 0;
    gRunningTask->entryFn = ItemBox_TaskHoldIcon;
}

bool32 ItemBox_HandleContacts(ItemBoxMonitor *itembox)
{
    PlayerActor *playerCheese;
    PlayerActor *p;
    SpriteInstance *sprItembox;
    bool32 colliding;
    s16 i;
    u32 coll;

    colliding = 0;
    sprItembox = &itembox->s;
    for (i = 0; i < 2; i++) {
        p = PLAYER_FROM_SLOT_A(i);
        if (EntitiesManager_IsPlayerOutOfLocalPlay(p) != 0) {
            continue;
        }
        if (!((p->identityBits.inputSource != 1) && (p->identityBits.character != CHARACTER_KNUCKLES))) {
            if (((p->identityBits.inputSource == 2) && p->identityBits.character == CHARACTER_KNUCKLES)
                && (p->identityBits.animState == PAS_KNUCKLES_GLIDE || p->identityBits.animState == PAS_KNUCKLES_GLIDE_TURN || p->identityBits.animState == PAS_KNUCKLES_GLIDE_DROP)
                && ((gPlayers[p->identityBits.partnerIndex].identityBits.animState == PAS_SONIC_RIDE_PARTNER)
                    || (gPlayers[p->identityBits.partnerIndex].identityBits.animState == PAS_SONIC_RIDE_PARTNER_TURN)
                    || (gPlayers[p->identityBits.partnerIndex].identityBits.animState == PAS_TAILS_RIDE_PARTNER)
                    || (gPlayers[p->identityBits.partnerIndex].identityBits.animState == PAS_TAILS_RIDE_PARTNER_TURN)
                    || (gPlayers[p->identityBits.partnerIndex].identityBits.animState == PAS_CREAM_RIDE_PARTNER)
                    || (gPlayers[p->identityBits.partnerIndex].identityBits.animState == PAS_CREAM_RIDE_PARTNER_TURN)
                    || (gPlayers[p->identityBits.partnerIndex].identityBits.animState == PAS_AMY_RIDE_PARTNER)
                    || (gPlayers[p->identityBits.partnerIndex].identityBits.animState == PAS_AMY_RIDE_PARTNER_TURN))) {
                if (ItemBox_CollidePlayer(&itembox->s, itembox->worldPos.x, itembox->worldPos.y, 0, p, 1) != 0) {
                    itembox->p = &gPlayers[p->identityBits.partnerIndex];
                    itembox->breakerKind = 1;
                    return 1;
                }
            } else if (p->identityBits.character == CHARACTER_KNUCKLES) {
                if (p->identityBits.inputSource != 1) {
                    if ((gPlayers[p->identityBits.partnerIndex].identityBits.animIndex != 0x60)
                        && (gPlayers[p->identityBits.partnerIndex].identityBits.animIndex != 0x1A6)
                        && (gPlayers[p->identityBits.partnerIndex].identityBits.animIndex != 0x103)
                        && (gPlayers[p->identityBits.partnerIndex].identityBits.animIndex != 0x2EC)) {
                        continue;
                    }
                }
            }

            if (ItemBox_CollidePlayer(&itembox->s, itembox->worldPos.x, itembox->worldPos.y, 0, p, 1) != 0) {
                coll = Player_CollideSolidSprite(sprItembox, itembox->worldPos.x, itembox->worldPos.y, p, 0);
                if ((0x10000 & coll)
                    && (p->identityBits.animState == PAS_KNUCKLES_PUNCH || p->identityBits.animState == PAS_KNUCKLES_UPPERCUT || p->identityBits.animState == PAS_AMY_SPIN_DASH || p->identityBits.animState == PAS_SPIN_DASH
                        || p->identityBits.animState == PAS_ROLL)) {
                    continue;
                } else {
                    if ((p->moveState & MOVE_FLAGS_JUMPING) != MOVE_FLAGS_JUMPING) {
                        itembox->breakerKind = 1;
                        ;
                        p->moveState |= MOVE_FLAG_ATTACK_REBOUND;
                        colliding = 1;
                        if ((p->identityBits.animState == PAS_SONIC_TRICK_DOWN) || (p->identityBits.animState == PAS_CREAM_TRICK_DOWN) || (p->identityBits.animState == PAS_AMY_TRICK_DOWN)) {
                            p->moveState |= MOVE_FLAG_IN_AIR;
                            PlayerState_AssignHandler(p, Player_EnterItemBoxRebound);
                        }
                        if (p->identityBits.character == 3) {
                            if ((gPlayers[p->identityBits.partnerIndex].identityBits.animIndex == 0x60)
                                || (gPlayers[p->identityBits.partnerIndex].identityBits.animIndex == 0x1A6)
                                || (gPlayers[p->identityBits.partnerIndex].identityBits.animIndex == 0x103)
                                || (gPlayers[p->identityBits.partnerIndex].identityBits.animIndex == 0x2EC)) {
                                itembox->p = &gPlayers[p->identityBits.partnerIndex];
                            } else {
                                itembox->p = p;
                            }
                        } else {
                            itembox->p = p;
                        }
                        return colliding;
                    } else if (EntitiesManager_IsPlayerIntangible(p) == 0) {
                        coll = Player_CollideSolidSprite(sprItembox, itembox->worldPos.x, itembox->worldPos.y, p, 0);
                        if (0x30000 & coll) {
                            itembox->breakerKind = 1;
                            p->moveState |= MOVE_FLAG_ATTACK_REBOUND;
                            colliding = 1;
                            p->moveState |= MOVE_FLAG_IN_AIR;
                            PlayerState_AssignHandler(p, Player_EnterItemBoxRebound);
                            if ((p->identityBits.character == CHARACTER_KNUCKLES) && (gPlayers[p->identityBits.partnerIndex].identityBits.animIndex == 0x60)) {
                                itembox->p = &gPlayers[p->identityBits.partnerIndex];
                            } else {
                                itembox->p = p;
                            }
                            return colliding;
                        } else {
                            if (p->identityBits.animIndex == 0x208) {
                                if (p->identityBits.inputSource == 1) {
                                    itembox->breakerKind = 1;
                                    p->moveState |= MOVE_FLAG_ATTACK_REBOUND;
                                    p->moveState |= MOVE_FLAG_IN_AIR;
                                    PlayerState_AssignHandler(p, Player_EnterItemBoxRebound);
                                    itembox->p = p;
                                    return 1;
                                }
                            }
                            itembox->breakerKind = 1;
                            itembox->p = p;
                            return 1;
                        }
                    }
                }
            }
        }
        if (EntitiesManager_IsPlayerIntangible(p) == 0) {
            coll = Player_CollideSolidSprite(sprItembox, itembox->worldPos.x, itembox->worldPos.y, p, 0);
            if (coll & 0x10000) {
                if (!(p->moveState & MOVE_FLAG_GRAVITY_FLIPPED)) {
                    p->qWorldY += Q_8_8(coll);
                } else {
                    p->qWorldY -= Q_8_8(coll);
                }
                p->qSpeedAirY = 0;
            } else if (0x20000 & coll) {
                if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                    p->qWorldY += Q_8_8(coll);
                } else {
                    p->qWorldY -= Q_8_8(coll);
                }
                p->qSpeedAirY = 0;
            }
            if (0xC0000 & coll) {
                {
                    s32 ms = p->moveState;
                    if (p->moveState & MOVE_FLAG_SPINNING) {
                        // Dead store: maybe ms was previously used in the code below?
                        ms |= MOVE_FLAG_AIR_TURN_LOCKED
                            | MOVE_FLAG_ATTACK_REBOUND; // Dummy flags: code matches when assigning any other value than p->moveState.
                    }
                }
                p->qWorldX += Q((s16)coll >> 8);
                p->qSpeedAirX = 0;
                p->qSpeedGround = 0;
                if ((0x40000 & coll) && (0x20 & p->heldKeys)) {
                    p->qWorldX -= Q(1);
                    p->moveState |= MOVE_FLAG_PUSHING;
                } else if ((0x80000 & coll) && (0x10 & p->heldKeys)) {
                    p->qWorldX += Q(1);
                    p->moveState |= MOVE_FLAG_PUSHING;
                }
            }
        }
    }
#ifdef APPLY_ORIGINAL_BUGFIXES
    if (gStageData.cheeseTask)
#endif
    {
        CheeseFollower *cheese = TASK_PAYLOAD(gStageData.cheeseTask);
        playerCheese = cheese->player;
        if (((playerCheese->identityBits.inputSource == 1) || (playerCheese->identityBits.inputSource == 4))
            && (ItemBox_CollideCheese(&itembox->s, itembox->worldPos.x, itembox->worldPos.y, 0) != 0)) {
            itembox->breakerKind = 2;
            itembox->p = playerCheese;
            colliding = 1;
        }
    }

    return colliding;
}

bool32 ItemBox_CollidePlayer(SpriteInstance *s, s32 worldX, s32 worldY, u8 hbIndexSpr, PlayerActor *p, u8 hbIndexPlayer)
{
    PlayerDrawBlock *psiBody = p->bodyDraw;
    SpriteInstanceHb2 *sprBody = &psiBody->s;
    HitboxSlot hbPlayer;

    if (p->moveState & MOVE_FLAG_DEAD) {
        return FALSE;
    }
    if (!HITBOX_SLOT_IN_USE(s->hitboxSlots[hbIndexSpr]) || !HITBOX_SLOT_IN_USE(psiBody->s.hitboxSlots[hbIndexPlayer])) {
        return FALSE;
    }
    hbPlayer.bounds.xMin = sprBody->hitboxSlots[hbIndexPlayer].bounds.xMin;
    hbPlayer.bounds.yMin = sprBody->hitboxSlots[hbIndexPlayer].bounds.yMin - 4;
    hbPlayer.bounds.xMax = sprBody->hitboxSlots[hbIndexPlayer].bounds.xMax;
    hbPlayer.bounds.yMax = sprBody->hitboxSlots[hbIndexPlayer].bounds.yMax + 4;

    if (DBOX_OVERLAP(worldX, worldY, s->hitboxSlots[hbIndexSpr].bounds, I(p->qWorldX), I(p->qWorldY), hbPlayer.bounds)) {
        return TRUE;
    }

    return FALSE;
}

bool32 ItemBox_CollideCheese(SpriteInstance *s, s32 worldX, s32 worldY, u8 hbIndex)
{
    CheeseFollower *cheese = TASK_PAYLOAD(gStageData.cheeseTask);
    HitboxSlot hbCheese;

    if (HITBOX_SLOT_IN_USE(s->hitboxSlots[hbIndex]) && HITBOX_SLOT_IN_USE(cheese->s.hitboxSlots[1])) {
        if (CMS_ATTACKING & cheese->moveState) {
            hbCheese.bounds.xMin = cheese->s.hitboxSlots[1].bounds.xMin;
            hbCheese.bounds.yMin = cheese->s.hitboxSlots[1].bounds.yMin - 4;
            hbCheese.bounds.xMax = cheese->s.hitboxSlots[1].bounds.xMax;
            hbCheese.bounds.yMax = cheese->s.hitboxSlots[1].bounds.yMax + 4;

            if (DBOX_OVERLAP(worldX, worldY, s->hitboxSlots[hbIndex].bounds, I(cheese->qWorldX), I(cheese->qWorldY), hbCheese.bounds)) {
                return TRUE;
            }
        }
    }

    return FALSE;
}

void ItemBox_OnDestroy(TaskNode *t)
{
    ItemBoxMonitor *itembox = TASK_PAYLOAD(t);
    VramHeap_Release(itembox->s.tiles);
    VramHeap_Release(itembox->sprIcon.tiles);
}

void ItemBox_TaskRaiseIcon()
{
    ItemBoxMonitor *itembox = TASK_PAYLOAD(gRunningTask);

    if (itembox->stateFrames++ >= 60) {
        ItemBox_GrantItem(itembox);
    } else {
        itembox->qIconOffsetY -= Q(1);
    }
    ItemBox_Draw(itembox, 1);
}

void ItemBox_TaskHoldIcon(void)
{
    ItemBoxMonitor *itembox = TASK_PAYLOAD(gRunningTask);

    if (itembox->stateFrames++ >= 30) {
        Tasks_Kill(gRunningTask);
        return;
    }

    ItemBox_Draw(itembox, 1);
}

bool32 ItemBox_IsOutOfCamRange(s32 x, s32 y)
{
    x -= gCameraState.x;
    y -= gCameraState.y;

    if (OFFSCREEN_BEYOND_REGION_CAST(u32, x, y)) {
        return TRUE;
    }
    return FALSE;
}

void ItemBox_Draw(ItemBoxMonitor *itembox, s32 iconOnly)
{
    itembox->s.x = itembox->worldPos.x - gCameraState.x;
    itembox->s.y = itembox->worldPos.y - gCameraState.y;
    itembox->sprIcon.x = itembox->worldPos.x - gCameraState.x;
    itembox->sprIcon.y = I(itembox->qIconOffsetY) + itembox->s.y;
    if (iconOnly == 0) {
        SpriteDraw_Emit(&itembox->s);
    }
    SpriteDraw_Emit(&itembox->sprIcon);
}
