#include "global.h"
#include "malloc_vram.h"
#include "sprite.h"
#include "task.h"
#include "game/game_over.h"
#include "game/shared/entities_manager.h"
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

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance springSprite;
    /* 0x34 */ SpriteInstance crownSprite;
    /* 0x5C */ u8 pad5C[0x50];
    /* 0xAC */ s16 worldX;
    /* 0xAE */ s16 worldY;
    /* 0xB0 */ bool8 alreadyCleared;
} SpecialSpringEntity; /* size: 0xB4 */

void SpecialSpring_TaskMain(void);
void SpecialSpring_OnDestroy(struct TaskNode *);
static void SpecialSpring_InitSprites(SpecialSpringEntity *);
void SpecialSpring_UpdateSprites(void);

void SpecialSpring_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(SpecialSpring_TaskMain, sizeof(SpecialSpringEntity), 0x2100, 0, SpecialSpring_OnDestroy);
    SpecialSpringEntity *spring = TASK_PAYLOAD(t);
    SpriteInstance *s;
    s16 worldX, worldY;

    spring->base.regionX = regionX;
    spring->base.regionY = regionY;
    spring->base.placement = me;
    spring->base.savedPlacementX = me->x;
    spring->base.id = id;

    spring->worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    spring->worldY = WORLD_FROM_REGION_TILE(me->y, regionY);
    spring->alreadyCleared = 0;

    s = &spring->springSprite;
    s->x = spring->worldX - gCameraState.x;
    s->y = spring->worldY - gCameraState.y;

    MARK_PLACEMENT_SPAWNED(me);

    SpecialSpring_InitSprites(spring);
}

void SpecialSpring_TaskMain(void)
{
    SpecialSpringEntity *spring = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &spring->springSprite;
    EntityPlacement *me = spring->base.placement;
    PlayerActor *p;
    PlayerActor *partner;
    s16 worldX, worldY;

    worldX = WORLD_FROM_REGION_TILE(spring->base.savedPlacementX, spring->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, spring->base.regionY);

    p = &gPlayers[gStageData.playerIndex];

    if (!EntitiesManager_IsPlayerOutOfLocalPlay(p)) {

        u32 mask = Player_CollideSolidSprite(s, worldX, worldY, p, 0);

        if (mask) {
            if (mask & 0x10000) {
                u8 spKeys = ACTIVE_SAVE_PTR->keyCounts[gStageData.zone];
                if ((spKeys > 0) && (ACTIVE_PLAY_MODE == PLAY_MODE_SOLO)) {
                    ACTIVE_SAVE_PTR->keyCounts[gStageData.zone] = spKeys - 1;
                    PlayerState_AssignHandler(p, PlayerGimmick_EnterSpecialSpringLaunch);

                    partner = &gPlayers[p->identityBits.partnerIndex];

                    if (partner->identityBits.inputSource == 2) {
                        PlayerState_AssignHandler(partner, PlayerGimmick_EnterWarpRing);
                    }

                    s->variant = 2;
                    StageAudio_PlaySong(SFX_SPECIAL_SPRING);
                    gStageData.stageState = STAGE_STATE_FROZEN;
                } else {
                    s16 qDY = Q(mask & 0x00FF);
                    p->qWorldY += qDY;
                }
            } else if (mask & 0xC0000) {
                s16 qDX;

                p->qSpeedAirX = 0;
                p->qSpeedGround = 0;

                qDX = mask & 0xFF00;
                p->qWorldX += qDX;

                // TODO: Maybe a macro?
                //       Used in platform_raising_wheel as well.
                if ((mask & 0x40000) && (p->heldKeys & DPAD_LEFT)) {
                    p->qWorldX -= Q(1.0);
                    p->moveState |= MOVE_FLAG_PUSHING;
                } else if ((mask & 0x80000) && (p->heldKeys & DPAD_RIGHT)) {
                    p->qWorldX += Q(1.0);
                    p->moveState |= MOVE_FLAG_PUSHING;
                }
            } else {
                s16 qDY = Q(mask & 0x00FF);
                p->qWorldY += qDY;
            }
        }
    }

    SpecialSpring_UpdateSprites();
}

static void SpecialSpring_InitSprites(SpecialSpringEntity *spring)
{
    SpriteInstance *s = &spring->springSprite;
    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_SPECIAL_SPRING);
    s->animId = ANIMATION_SPECIAL_SPRING;
    s->variant = 0;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
    SpriteAnim_Step(s);

    if ((ACTIVE_SAVE_PTR->emeraldMask >> gStageData.zone) & 0x1) {
        s = &spring->crownSprite;
        s->tiles = ANIM_VRAM_RESERVE_VARIANT(ANIMATION_ACT_RING, 3);
        s->animId = ANIMATION_ACT_RING;
        s->variant = 3;
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->lastVariantId = -1;
        s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
        s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
        SpriteAnim_Step(s);

        spring->alreadyCleared = 1;
    } else {
        spring->alreadyCleared = 0;
    }
}

void SpecialSpring_UpdateSprites(void)
{
    SpecialSpringEntity *spring = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &spring->springSprite;
    EntityPlacement *me = spring->base.placement;
    s16 worldX, worldY;

    worldX = spring->worldX;
    worldY = spring->worldY;

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        MARK_PLACEMENT_PENDING(me, spring->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    } else {
        s->x = worldX - gCameraState.x;
        s->y = worldY - gCameraState.y;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);

        if (spring->alreadyCleared) {
            s = &spring->crownSprite;
            s->x = worldX - gCameraState.x;
            s->y = worldY - gCameraState.y - 24;
            SpriteAnim_Step(s);
            SpriteDraw_Emit(s);
        }
    }
}

void SpecialSpring_OnDestroy(struct TaskNode *t)
{
    SpecialSpringEntity *spring = TASK_PAYLOAD(t);
    VramHeap_Release(spring->springSprite.tiles);

    if (spring->alreadyCleared) {
        VramHeap_Release(spring->crownSprite.tiles);
    }
}