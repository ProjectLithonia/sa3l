#include "global.h"
#include "malloc_vram.h"
#include "game/game_over.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance sprStream;
    /* 0x34 */ SpriteInstance bodySprite;
    /* 0x5C */ HitboxSlot reserved;
    /* 0x64 */ s16 worldX;
    /* 0x66 */ s16 worldY;
    /* 0x68 */ u8 direction;
    /* 0x69 */ bool8 isOutlet;
    /* 0x69 */ u16 reserved6A;
} SuctionEntity; /* 0x6C */

void Suction_TaskCapturePlayers(void);
void Suction_OnDestroy(struct TaskNode *);
void Suction_InitSprites(SuctionEntity *);
void Suction_UpdateDisplay(void);
void Suction_StartDash(PlayerActor *p, u8 direction, s16 worldX, s16 worldY);
void Suction_StartShot(PlayerActor *p, u8 direction, s16 worldX, s16 worldY);

void Suction_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(Suction_TaskCapturePlayers, sizeof(SuctionEntity), 0x2100, 0, Suction_OnDestroy);
    SuctionEntity *suction = TASK_PAYLOAD(t);
    SpriteInstance *s;
    s16 i;

    suction->base.regionX = regionX;
    suction->base.regionY = regionY;
    suction->base.placement = me;
    suction->base.savedPlacementX = me->x;
    suction->base.id = id;

    suction->isOutlet = (me->params.rawParams[4] & 0xF0) ? 1 : 0;

    for (i = 0; i < 8; i++) {
        if (BIT_EXTRACT(me->params.rawParams[4], i)) {
            suction->direction = i;
            break;
        }
    }

    if (suction->direction >= 4) {
        suction->direction -= 4;
    }

    suction->reserved6A = 0;

    suction->worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    suction->worldY = WORLD_FROM_REGION_TILE(me->y, regionY);

    s = &suction->bodySprite;
    s->x = suction->worldX - gCameraState.x;
    s->y = suction->worldY - gCameraState.y;

    suction->sprStream.tiles = NULL;

    MARK_PLACEMENT_SPAWNED(me);

    Suction_InitSprites(suction);
}

void Suction_TaskCapturePlayers(void)
{
    SuctionEntity *suction = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &suction->bodySprite;
    s16 worldX, worldY;
    u32 res;
    s16 i;

    worldX = suction->worldX;
    worldY = suction->worldY;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = PLAYER_FROM_SLOT_A(i);

        if (!EntitiesManager_IsPlayerOutOfLocalPlay(p)) {
            if (!suction->isOutlet) {
                if ((p->stateFn == PlayerGimmick_StateSuctionDashAlign) || (p->stateFn == PlayerGimmick_StateSuctionTravel)) {
                    continue;
                }

                res = Player_HitboxOverlapsSprite(s, worldX, worldY, 1, p, 0);
                if (res) {
                    suction->reserved6A = 60;
                    Suction_StartDash(p, suction->direction, worldX, worldY);

                    StageAudio_PlaySong(SFX_SUCTION);

                    PlayerTag_AbortCharge(p);
                    continue;
                }
            } else {
                if ((p->stateFn == PlayerGimmick_StateSuctionExitApproach) || (p->stateFn == PlayerGimmick_StateSuctionShotFly)) {
                    continue;
                }

                res = Player_HitboxOverlapsSprite(s, worldX, worldY, 1, p, 0);
                if (res) {
                    Suction_StartShot(p, suction->direction, worldX, worldY);
                    continue;
                }
            }
        }

        if ((p->identityBits.inputSource == 1) || (p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 4)) {
            if (!EntitiesManager_IsPlayerIntangible(p)) {
                if ((p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s)) {
                    p->qWorldY += Q(1);
                }

                res = Player_CollideSolidSprite(s, worldX, worldY, p, 0);
                if (res & 0x30000) {
                    p->qWorldY += Q_8_8(res);

                    if (res & 0x20000) {
                        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                            p->qWorldY -= Q(1);
                        } else {
                            p->qWorldY += Q(1);
                        }

                        p->qSpeedAirY = 0;
                        p->qSpeedGround = 0;
                    }
                }

                if (res & 0xC0000) {
                    p->qWorldX += Q((s16)res >> 8);

                    p->qSpeedAirX = 0;
                    p->qSpeedGround = 0;
                }
            }
        }
    }

    Suction_UpdateDisplay();
}

void Suction_InitSprites(SuctionEntity *suction)
{
    SpriteInstance *s;

    s = &suction->bodySprite;
    s->frameFlags = 0;
    if (suction->isOutlet) {
        if (suction->direction & 0x2) {
            s->tiles = ANIM_VRAM_RESERVE(ANIMATION_SUCTION_VERTICAL);
            s->animId = ANIMATION_SUCTION_VERTICAL;
            s->variant = 0;

            if (suction->direction & 0x1) {
                s->frameFlags = FRAME_BIT_FIELD(Y_FLIP, 1);
            }
        } else {
            s->tiles = ANIM_VRAM_RESERVE(ANIMATION_SUCTION_HORIZONTAL);
            s->animId = ANIMATION_SUCTION_HORIZONTAL;
            s->variant = 0;

            if (suction->direction & 0x1) {
                s->frameFlags = FRAME_BIT_FIELD(X_FLIP, 1);
            }
        }
    } else {
        if (suction->direction & 0x2) {
            s->tiles = ANIM_VRAM_RESERVE(ANIMATION_SUCTION_3_VERTICAL);
            s->animId = ANIMATION_SUCTION_3_VERTICAL;
            s->variant = 0;

            if (suction->direction & 0x1) {
                s->frameFlags = FRAME_BIT_FIELD(Y_FLIP, 1);
            }
        } else {
            s->tiles = ANIM_VRAM_RESERVE(ANIMATION_SUCTION_3_HORIZONTAL);
            s->animId = ANIMATION_SUCTION_3_HORIZONTAL;
            s->variant = 0;

            if (suction->direction & 0x1) {
                s->frameFlags = FRAME_BIT_FIELD(X_FLIP, 1);
            }
        }
    }

    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(9);
    s->scriptPos = 0;
    s->qFrameTimer = Q(0);
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->hitboxSlots[1].index = HITBOX_SLOT_EMPTY;
    SpriteAnim_Step(s);

    s = &suction->sprStream;
    s->frameFlags = 0;
    if (suction->direction & 0x2) {
        s->tiles = ANIM_VRAM_RESERVE(ANIMATION_SUCTION_STREAM_VERTICAL);
        s->animId = ANIMATION_SUCTION_STREAM_VERTICAL;
        s->variant = 0;

        if (suction->direction & 0x1) {
            s->frameFlags = FRAME_BIT_FIELD(Y_FLIP, 1);
        }
    } else {
        s->tiles = ANIM_VRAM_RESERVE(ANIMATION_SUCTION_STREAM_HORIZONTAL);
        s->animId = ANIMATION_SUCTION_STREAM_HORIZONTAL;
        s->variant = 0;

        if (suction->direction & 0x1) {
            s->frameFlags = FRAME_BIT_FIELD(X_FLIP, 1);
        }
    }

    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(9);
    s->scriptPos = 0;
    s->qFrameTimer = Q(0);
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    SpriteAnim_Step(s);
}

void Suction_UpdateDisplay(void)
{
    SuctionEntity *suction = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &suction->bodySprite;
    EntityPlacement *me = suction->base.placement;
    s16 worldX, worldY;
    s16 i;
    u8 j;

    worldX = suction->worldX;
    worldY = suction->worldY;

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            PlayerActor *p = PLAYER_FROM_SLOT_B(i);
            PlayerCollision_DetachFromSprite(s, p);
        }

        MARK_PLACEMENT_PENDING(me, suction->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    } else {
        if (suction->direction & 0x2) {
            worldX += 4;
        } else {
            worldY += 4;
        }

        s->x = worldX - gCameraState.x;
        s->y = worldY - gCameraState.y;
        SpriteAnim_Step(s);

        if (suction->direction & 0x2) {
            for (j = 0; j < 2; j++) {
                if (j != 0) {
                    FRAME_BIT_RAISE(s, X_FLIP);
                } else {
                    FRAME_BIT_LOWER(s, X_FLIP);
                }
                SpriteDraw_Emit(s);
            }
        } else {
            for (j = 0; j < 2; j++) {
                if (j != 0) {
                    FRAME_BIT_RAISE(s, Y_FLIP);
                } else {
                    FRAME_BIT_LOWER(s, Y_FLIP);
                }

                SpriteDraw_Emit(s);
            }
        }

        if (!suction->isOutlet) {
            s = &suction->sprStream;
            s->x = worldX - gCameraState.x;
            s->y = worldY - gCameraState.y;
            SpriteAnim_Step(s);
            SpriteDraw_Emit(s);
        }
    }
}

void Suction_OnDestroy(struct TaskNode *t)
{
    SuctionEntity *suction = TASK_PAYLOAD(t);
    VramHeap_Release(suction->bodySprite.tiles);

    if (suction->sprStream.tiles) {
        VramHeap_Release(suction->sprStream.tiles);
    }
}

void Suction_StartDash(PlayerActor *p, u8 direction, s16 worldX, s16 worldY)
{
    p->qAnchorX = Q(worldX);
    p->qAnchorY = Q(worldY);

    switch (direction) {
        case 0: {
            p->qAnchorX += Q(20);
            p->qAnchorY += Q(5);
            PlayerState_AssignHandler(p, PlayerGimmick_EnterSuctionDashRight);
        } break;

        case 1: {
            p->qAnchorX -= Q(20);
            p->qAnchorY += Q(5);
            PlayerState_AssignHandler(p, PlayerGimmick_EnterSuctionDashLeft);
        } break;

        case 2: {
            p->qAnchorY -= Q(20);
            PlayerState_AssignHandler(p, PlayerGimmick_EnterSuctionDashUp);
        } break;

        case 3: {
            p->qAnchorY += Q(20);
            PlayerState_AssignHandler(p, PlayerGimmick_EnterSuctionDashDown);
        } break;
    }
}

void Suction_StartShot(PlayerActor *p, u8 direction, s16 worldX, s16 worldY)
{
    p->qAnchorX = Q(worldX);
    p->qAnchorY = Q(worldY);

    switch (direction) {
        case 0: {
            p->qAnchorX -= Q(16. / 256.);
            PlayerState_AssignHandler(p, PlayerGimmick_EnterSuctionShotLeft);
        } break;

        case 1: {
            p->qAnchorX += Q(16. / 256.);
            PlayerState_AssignHandler(p, PlayerGimmick_EnterSuctionShotRight);
        } break;

        case 2: {
            p->qAnchorX += Q(4. / 256.);
            p->qAnchorY += Q(16. / 256.);
            PlayerState_AssignHandler(p, PlayerGimmick_EnterSuctionShotDown);
        } break;

        case 3: {
            p->qAnchorX += Q(4. / 256.);
            p->qAnchorY -= Q(16. / 256.);
            PlayerState_AssignHandler(p, PlayerGimmick_EnterSuctionShotUp);
        } break;
    }
}
