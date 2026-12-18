#include "global.h"
#include "core.h"
#include "sprite.h"
#include "trig.h"
#include "malloc_vram.h"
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
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ u8 kind;
} SpikesEntity;

void Spikes_TaskHurtPlayers(void);
void Spikes_TaskHiding(void);
void Spikes_DisplayOrDestroy(void);
void Spikes_InitSprite(s16 kind, SpriteInstance *s);
void Spikes_InitHidingSprite(s16 kind, SpriteInstance *s);
void Spikes_UpdateHidingSprite(void);
void Spikes_OnDestroy(struct TaskNode *t);

void Spikes_CreateWithKind(u8 kind, EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t;
    SpikesEntity *spikes;
    SpriteInstance *s;

    if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
        if (kind < 4) {
            t = Tasks_Spawn(Spikes_TaskHurtPlayers, sizeof(SpikesEntity), 0x2100, 0, Spikes_OnDestroy);
        } else {
            t = Tasks_Spawn(Spikes_TaskHiding, sizeof(SpikesEntity), 0x2100, 0, Spikes_OnDestroy);
        }
    } else {
        t = Tasks_Spawn(Spikes_TaskHurtPlayers, sizeof(SpikesEntity), 0x2100, 0, Spikes_OnDestroy);
    }

    spikes = TASK_PAYLOAD(t);
    s = &spikes->s;

    spikes->base.regionX = regionX;
    spikes->base.regionY = regionY;
    spikes->base.placement = me;
    spikes->base.savedPlacementX = me->x;
    spikes->base.id = id;
    spikes->kind = kind;

    // NOTE: SpriteInstance pos set to World pos, instead of screen pos
    s->x = WORLD_FROM_REGION_TILE(me->x, regionX);
    s->y = WORLD_FROM_REGION_TILE(me->y, regionY);

    MARK_PLACEMENT_SPAWNED(me);

    if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
        if (kind < 4) {
            Spikes_InitSprite(spikes->kind, s);
        } else {
            Spikes_InitHidingSprite(spikes->kind, s);
        }
    } else {
        Spikes_InitSprite(spikes->kind, s);
    }
}

void Spikes_TaskHurtPlayers(void)
{
    SpikesEntity *spikes = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &spikes->s;
    EntityPlacement *me = spikes->base.placement;
    s16 worldX, worldY;
    u32 mask;
    s16 i;
    u8 kind = spikes->kind;

    worldX = WORLD_FROM_REGION_TILE(spikes->base.savedPlacementX, spikes->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, spikes->base.regionY);

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = PLAYER_FROM_SLOT_A(i);
        u32 res;
        s32 res2;

        if (((p->identityBits.inputSource == 1) || (p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 4)) && !EntitiesManager_IsPlayerIntangible(p)) {
            switch (kind) {
                case 0: {
                    if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                        mask = 0x20000;
                    } else {
                        mask = 0x10000;
                    }
                } break;

                case 1: {

                    if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                        mask = 0x10000;
                    } else {
                        mask = 0x20000;
                    }
                } break;

                case 2: {
                    mask = 0x80000;
                } break;

                case 3: {
                    mask = 0x40000;
                } break;

#ifdef APPLY_ORIGINAL_BUGFIXES
                default: {
                    mask = 0;
                } break;
#endif
            }

            res = Player_CollideSolidSprite(s, worldX, worldY, p, 0);

            if (res) {
                if (res & mask) {
                    if ((mask)&0x30000) {
                        s->hitboxSlots[0].bounds.xMin++;
                        s->hitboxSlots[0].bounds.xMax--;

                        res2 = Player_CollideSolidSprite(s, worldX, worldY, p, 0);

                        s->hitboxSlots[0].bounds.xMin--;
                        s->hitboxSlots[0].bounds.xMax++;

                    } else {
                        res2 = res;
                    }

                    if (res2 & mask) {
                        if ((p->hurtGraceFrames == 0) && p->starPowerFrames == 0) {
                            if (!EntitiesManager_IsPlayerOutOfLocalPlay(p)) {
                                Player_TakeDamage(p);
                                PlayerSfx_Start(p, SFX_SPIKES);
                            }
                        } else {
                            p->qWorldY += Q_8_8(res2);
                            p->qSpeedAirY = 0;
                        }
                    }
                }

                if (res & 0xC0000) {
                    p->qSpeedAirX = 0;
                    p->qSpeedGround = 0;
                    p->qWorldX += (s16)(res & 0xFF00);

                    if ((res & 0x40000) && (p->heldKeys & DPAD_LEFT)) {
                        p->qWorldX -= Q(1);
                        p->moveState |= MOVE_FLAG_PUSHING;
                    } else if ((res & 0x80000) && (p->heldKeys & DPAD_RIGHT)) {
                        p->qWorldX += Q(1);
                        p->moveState |= MOVE_FLAG_PUSHING;
                    }
                } else if (!(res & mask)) {
                    p->qWorldY += Q_8_8(res);

                    if (res & 0x20000) {
                        if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                            p->qWorldY -= Q(1);
                        } else {
                            p->qWorldY += Q(1);
                        }
                        p->qSpeedAirY = 0;
                    }
                }
            }
        }
    }

    Spikes_DisplayOrDestroy();
}

void Spikes_TaskHiding(void)
{
    SpikesEntity *spikes = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &spikes->s;
    EntityPlacement *me = spikes->base.placement;
    s16 worldX, worldY;
    u8 kind = spikes->kind;
    u16 timer = gStageData.timer % 128u;
    PlayerActor *p;
    u32 mask;
    u16 phaseTime;
    s16 i;

    Spikes_UpdateHidingSprite();

    worldX = WORLD_FROM_REGION_TILE(spikes->base.savedPlacementX, spikes->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, spikes->base.regionY);

    if ((u16)(timer - 64) >= 60u) {
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            p = PLAYER_FROM_SLOT_A(i); // r6
            if ((p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s)) {
                p->moveState &= ~MOVE_FLAG_ON_ENTITY;
                p->moveState |= MOVE_FLAG_IN_AIR;
                p->touchedSprite = NULL;
            }
        }

        return;
    }

    switch (kind) {
        case 4: {
            mask = 0x10000;
        } break;

        case 5: {
            mask = 0x20000;
        } break;
    }

    for (i = 0, phaseTime = timer - 60; i < SOLO_TEAM_SIZE; i++) {
        u32 res;
        if ((ACTIVE_PLAY_MODE == PLAY_MODE_MP_ONE_CART) && (i != 0)) {
            continue;
        }

        p = PLAYER_FROM_SLOT_A(i);

        if (((p->identityBits.inputSource == 1) || (p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 4)) && !EntitiesManager_IsPlayerIntangible(p)) {
            res = Player_CollideSolidSprite(s, worldX, worldY, p, 0);

            if (res) {
                if (((res & mask)) || (phaseTime < 5)) {
                    s->hitboxSlots[0].bounds.xMin++;
                    s->hitboxSlots[0].bounds.xMax--;

                    res = Player_CollideSolidSprite(s, worldX, worldY, p, 0);

                    s->hitboxSlots[0].bounds.xMin--;
                    s->hitboxSlots[0].bounds.xMax++;

                    if ((res & mask) || (res && (phaseTime < 5))) {
                        if ((p->hurtGraceFrames == 0) && p->starPowerFrames == 0) {
                            if (!EntitiesManager_IsPlayerOutOfLocalPlay(p)) {
                                Player_TakeDamage(p);
                                PlayerSfx_Start(p, SFX_SPIKES);
                            }
                        } else {
                            p->qWorldY += Q_8_8(res);
                            p->qSpeedAirY = 0;
                        }
                    }
                }

                if (!EntitiesManager_IsPlayerIntangible(p)) {
                    if (phaseTime < 5) {
                        if ((mask != 0x20000)) {
                            if (!(p->moveState & MOVE_FLAG_ON_ENTITY)) {
                                p->moveState &= ~MOVE_FLAG_IN_AIR;
                                p->moveState |= MOVE_FLAG_ON_ENTITY;
                                p->touchedSprite = s;
                            }
                            p->qWorldY = Q(gCameraState.y + s->y + s->hitboxSlots[0].bounds.yMin - p->spriteOffsetY);
                            p->qSpeedAirY = 0;
                        } else {
                            p->qWorldY = Q(gCameraState.y + s->y + s->hitboxSlots[0].bounds.yMax + p->spriteOffsetY);
                            p->qSpeedAirY = 0;
                        }
                    } else if (res & 0xC0000) {
                        p->qSpeedAirX = 0;
                        p->qSpeedGround = 0;
                        p->qWorldX += (s16)(res & 0xFF00);

                        if ((res & 0x40000) && (p->heldKeys & DPAD_LEFT)) {
                            p->qWorldX -= Q(1);
                            p->moveState |= MOVE_FLAG_PUSHING;
                        } else if ((res & 0x80000) && (p->heldKeys & DPAD_RIGHT)) {
                            p->qWorldX += Q(1);
                            p->moveState |= MOVE_FLAG_PUSHING;
                        }
                    } else {
                        p->qWorldY += Q_8_8(res);

                        if (!(res & 0x20000) || (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED)) {
                            if (!(res & 0x10000) || !(p->moveState & MOVE_FLAG_GRAVITY_FLIPPED)) {
                                continue;
                            }
                        }

                        p->qSpeedAirY = 0;
                    }
                }
            }
        }
    }
}

void Spikes_InitSprite(s16 kind, SpriteInstance *s)
{
    u32 mask = 0;
    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_SPIKES);
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = Q(0);
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;

    if (ACTIVE_PLAY_MODE != PLAY_MODE_MP_ONE_CART) {
        if (kind < 2) {
            s->animId = (gStageData.zone == ZONE_INDEX_3) ? ANIMATION_SPIKES_4 : ANIMATION_SPIKES;
            s->variant = 0;
        } else {
            s->animId = (gStageData.zone == ZONE_INDEX_3) ? ANIMATION_SPIKES_4 : ANIMATION_SPIKES;
            s->variant = 3;
        }
    } else {
        s->animId = ANIMATION_SPIKES;
        s->variant = 0;
        mask = FRAME_BIT_FIELD(MOSAIC, 1);
    }

    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1) | mask;

    if ((kind & 0x3) == 1) {
        FRAME_BIT_RAISE(s, Y_FLIP);
    }

    if (kind == 2) {
        FRAME_BIT_RAISE(s, X_FLIP);
    }

    SpriteAnim_Step(s);
}

void Spikes_DisplayOrDestroy(void)
{
    SpikesEntity *spikes = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &spikes->s;
    EntityPlacement *me = spikes->base.placement;
    s16 worldX, worldY;
    s16 i;

    worldX = WORLD_FROM_REGION_TILE(spikes->base.savedPlacementX, spikes->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, spikes->base.regionY);

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            PlayerActor *p = PLAYER_FROM_SLOT_B(i);
            PlayerCollision_DetachFromSprite(s, p);
        }

        MARK_PLACEMENT_PENDING(me, spikes->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    } else {
        s->x = worldX - gCameraState.x;
        s->y = worldY - gCameraState.y;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void Spikes_InitHidingSprite(s16 kind, SpriteInstance *s)
{
    u32 timer = gStageData.timer % 128u;
    u32 mask;

    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_SPIKES);
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = Q(0);
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;

    s->animId = (gStageData.zone == ZONE_INDEX_3) ? ANIMATION_SPIKES_4 : ANIMATION_SPIKES;

    if (timer < 62) {
        s->variant = 1;
    } else if (timer < 64) {
        s->variant = 2;
    } else if (timer < 124) {
        s->variant = 0;
    } else if (timer < 126) {
        s->variant = 2;
    } else if (timer < 128) {
        s->variant = 1;
    }

    mask = FRAME_BIT_FIELD(PRIORITY, 1);
    s->frameFlags = mask;

    if ((kind & 0x1) == 1) {
        s->frameFlags = FRAME_BIT_FIELD(Y_FLIP, 1) | mask;
    }

    SpriteAnim_Step(s);
}

void Spikes_UpdateHidingSprite(void)
{
    SpikesEntity *spikes = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &spikes->s;
    EntityPlacement *me = spikes->base.placement;
    s16 worldX, worldY;
    s16 i;

    worldX = WORLD_FROM_REGION_TILE(spikes->base.savedPlacementX, spikes->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, spikes->base.regionY);

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {

        MARK_PLACEMENT_PENDING(me, spikes->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    }
    s->x = worldX - gCameraState.x;
    s->y = worldY - gCameraState.y;

    if (spikes->kind >= 4) {
        u32 timer = gStageData.timer % 128u;
        if (timer < 60) {
            s->variant = 1;
            s->hitboxSlots[0].index = -1;
            SpriteAnim_Step(s);
            return;
        } else if ((timer == 60) || (timer == 126)) {
            s->variant = 1;
            s->hitboxSlots[0].index = -1;
        } else if ((timer == 62) || (timer == 124)) {
            s->variant = 2;
            s->hitboxSlots[0].index = -1;
        } else if ((timer == 64)) {
            s->variant = 0;
            s->hitboxSlots[0].index = -1;
        }
    }

    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void Spikes_CreateUp(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { Spikes_CreateWithKind(0, me, regionX, regionY, id); }

void Spikes_CreateDown(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { Spikes_CreateWithKind(1, me, regionX, regionY, id); }

void Spikes_CreateLeft(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { Spikes_CreateWithKind(2, me, regionX, regionY, id); }

void Spikes_CreateRight(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { Spikes_CreateWithKind(3, me, regionX, regionY, id); }

void Spikes_CreateHidingUp(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { Spikes_CreateWithKind(4, me, regionX, regionY, id); }

void Spikes_CreateHidingDown(EntityPlacement *me, u16 regionX, u16 regionY, u8 id) { Spikes_CreateWithKind(5, me, regionX, regionY, id); }

void Spikes_OnDestroy(struct TaskNode *t)
{
    SpikesEntity *spikes = TASK_PAYLOAD(t);
    VramHeap_Release(spikes->s.tiles);
}