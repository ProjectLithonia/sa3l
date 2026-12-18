#include "global.h"
#include "malloc_vram.h"
#include "sprite.h"
#include "task.h"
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
    /* 0x0C */ s32 qWorldX;
    /* 0x10 */ s32 qWorldY;
    /* 0x14 */ s32 qTop;
    /* 0x18 */ s32 qBottom;
    /* 0x1C */ s32 qLeft;
    /* 0x20 */ s32 qRight;
    /* 0x24 */ u8 playersInsideMask;
    /* 0x28 */ PlayerActor *trackedPlayers[SOLO_TEAM_SIZE];
    /* 0x30 */ SpriteInstance s;
} WaterfallResist; /* size: 0x58 */

void WaterfallResist_TaskHoldPlayers(void);
void WaterfallResist_OnDestroy(struct TaskNode *t);
void WaterfallResist_InitSprite(SpriteInstance *s);
void WaterfallResist_Draw(void);

void WaterfallResist_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(WaterfallResist_TaskHoldPlayers, sizeof(WaterfallResist), 0x2100, 0, WaterfallResist_OnDestroy);
    WaterfallResist *ia = TASK_PAYLOAD(t);
    SpriteInstance *s = &ia->s;
    PlayerActor *p;

    ia->base.regionX = regionX;
    ia->base.regionY = regionY;
    ia->base.placement = me;
    ia->base.meXAlt = me->x;
    ia->base.idAlt = id;

    ia->qWorldX = Q(WORLD_FROM_REGION_TILE(me->x, regionX));
    ia->qWorldY = Q(WORLD_FROM_REGION_TILE(me->y, regionY));

    ia->qLeft = ia->qWorldX + Q(me->params.signedParams[0] * TILE_WIDTH);
    ia->qRight = ia->qLeft + Q(me->params.rawParams[2] * TILE_WIDTH);
    ia->qTop = ia->qWorldY + Q(me->params.signedParams[1] * TILE_WIDTH);
    ia->qBottom = ia->qTop + Q(me->params.rawParams[3] * TILE_WIDTH);

    ia->playersInsideMask = 0;

    p = &gPlayers[gStageData.playerIndex];
    ia->trackedPlayers[0] = p;
    ia->trackedPlayers[1] = &gPlayers[p->identityBits.partnerIndex];

    MARK_PLACEMENT_SPAWNED(me);

    WaterfallResist_InitSprite(s);
}

// TODO: Remove goto
void WaterfallResist_TaskHoldPlayers(void)
{
    WaterfallResist *ia = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = ia->base.placement;
    u8 i;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = ia->trackedPlayers[i];
        if (p->identityBits.inputSource == 1 || p->identityBits.inputSource == 2 || p->identityBits.inputSource == 4) {

            if (!EntitiesManager_IsPlayerOutOfLocalPlay(p)) {
                if ((p->stateFn != PlayerMp_StateTeleportAwaitSync) && (p->stateFn != PlayerMp_StateTeleportCountdown)) {
                    if ((ia->qLeft < p->qWorldX) && (ia->qRight > p->qWorldX) && (ia->qTop < p->qWorldY) && (ia->qBottom > p->qWorldY)) {
                        p->qSpeedAirX = (p->qSpeedAirX * 15) >> 4;
                        p->qSpeedAirY = (p->qSpeedAirY * 15) >> 4;

                        if ((p->moveState & MOVE_FLAG_IN_AIR) && (p->stateFn != PlayerGimmick_StateWaterfallAirborne)) {
                            p->identityBits.animState = PAS_ROLL;
                            PlayerState_AssignHandler(p, PlayerGimmick_StateWaterfallAirborne);
                        }

                        if (p->qSpeedAirY > 0) {
                            if (p->newKeys & gStageData.padLayout.keyJump) {
                                PlayerGimmick_JumpInWaterfall(p);
                                PlayerSfx_Start(p, SFX_JUMP);
                            }
                        }
                        BIT_RAISE(ia->playersInsideMask, i);
                    } else {
                    clear_bit:
                        BIT_LOWER(ia->playersInsideMask, i);
                    }
                }
            } else {
#ifndef NON_MATCHING
                goto clear_bit;
#else
                BIT_LOWER(ia->playersInsideMask, i);
#endif
            }
        }
    }

    if (ia->playersInsideMask == 0) {
        s16 worldX, worldY;
        worldX = I(ia->qWorldX);
        worldY = I(ia->qWorldY);

        if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
            me->x = ia->base.meXAlt;
            Tasks_Kill(gRunningTask);
            return;
        }
    } else {
        WaterfallResist_Draw();
    }
}

void WaterfallResist_InitSprite(SpriteInstance *s)
{
    if (gStageData.zone == ZONE_INDEX_6) {
        s->tiles = ANIM_VRAM_RESERVE(ANIMATION_MUD_FX_CHAOS_ANGEL);
        s->animId = ANIMATION_MUD_FX_CHAOS_ANGEL;
        s->variant = 0;
    } else {
        s->tiles = ANIM_VRAM_RESERVE(ANIMATION_MUD_FX);
        s->animId = ANIMATION_MUD_FX;
        s->variant = 0;
    }

    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(12);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    SpriteAnim_Step(s);
}

void WaterfallResist_Draw(void)
{
    WaterfallResist *ia = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &ia->s;
    u8 i;

    SpriteAnim_Step(s);

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = ia->trackedPlayers[i];

        if (BIT_EXTRACT(ia->playersInsideMask, i)) {
            s->x = I(p->qWorldX) - gCameraState.x;
            s->y = I(p->qWorldY) - gCameraState.y;
            SpriteDraw_Emit(s);
        }
    }
}

void WaterfallResist_OnDestroy(struct TaskNode *t)
{
    WaterfallResist *ia = TASK_PAYLOAD(t);
    VramHeap_Release(ia->s.tiles);
}