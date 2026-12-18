/*
 * Entity-Name: WaterEffectState Cannon
 *
 * Description: PlayerActor enters from the top and gets shot upwards.
 *              The graphics for this IA later get reused in Sonic Rush,
 *              where after being launched the PlayerActor hooks onto a paraglider.
 *
 * Entity-Type: Interactable
 * Graphics:    ANIMATION_WATER_CANNON (910), ANIMATION_WATER_CANNON_SPLASH (934)
 * Locations:   Ocean Base (Overworld)  (WIP)
 */

#include "global.h"
#include "malloc_vram.h"
#include "task.h"
#include "game/game_over.h" // StageAudio_PlaySong
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/sa3/stage/stage.h"
#include "game/shared/stage/player_callbacks.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"

// TODO: Rename, this is not the "Ice Launcher" I thought it was!
typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ HitboxSlot reserved34[2];
    /* 0x44 */ SpriteInstance splashSprite;
    /* 0x6C */ void *tiles;
    /* 0x70 */ s16 worldX;
    /* 0x72 */ s16 worldY;
    /* 0x74 */ s8 splashDelay;
    /* 0x75 */ s8 queuedSplashDelay;
} WaterJet; /* size: 0x78 */

void WaterCannon_TaskPulse(void);
void WaterCannon_OnDestroy(struct TaskNode *);
void WaterCannon_InitSprites(WaterJet *);
void WaterCannon_Draw(void);

static inline void WaterCannon_InitSplashSpriteInline(WaterJet *cannon)
{
    SpriteInstance *s = &cannon->splashSprite;
    s->tiles = cannon->tiles + ANIM_TILE_BUDGET(ANIMATION_WATER_CANNON) * TILE_SIZE_4BPP;
    s->animId = ANIMATION_WATER_CANNON_SPLASH;
    s->variant = 0;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(12);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
}

void WaterCannon_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(WaterCannon_TaskPulse, sizeof(WaterJet), 0x2100, 0, WaterCannon_OnDestroy);
    WaterJet *cannon = TASK_PAYLOAD(t);
    SpriteInstance *s;

    cannon->base.regionX = regionX;
    cannon->base.regionY = regionY;
    cannon->base.placement = me;
    cannon->base.savedPlacementX = me->x;
    cannon->base.id = id;
    cannon->tiles = NULL;
    cannon->worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    cannon->worldY = WORLD_FROM_REGION_TILE(me->y, regionY);
    cannon->splashDelay = -1;
    cannon->queuedSplashDelay = -1;

    s = &cannon->s;
    s->x = cannon->worldX - gCameraState.x;
    s->y = cannon->worldY - gCameraState.y;

    s = &cannon->splashSprite;
    s->x = cannon->worldX - gCameraState.x;
    s->y = cannon->worldY - gCameraState.y;

    MARK_PLACEMENT_SPAWNED(me);

    WaterCannon_InitSprites(cannon);
}

void WaterCannon_TaskPulse(void)
{
    WaterJet *cannon = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &cannon->s;
    PlayerActor *p;
    s16 worldX, worldY;
    s16 i;

    worldX = cannon->worldX;
    worldY = cannon->worldY;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = PLAYER_FROM_SLOT_A(i);

        if (((p->stateFn != PlayerGimmick_StateWaterCannonLoad) && (p->stateFn != Player_EnterCurledBounce)) && (p->stateFn != PlayerState_CurledBounce)) {
            if (!EntitiesManager_IsPlayerOutOfLocalPlay(p) && Player_HitboxOverlapsSprite(s, worldX, worldY, 2, p, 0)) {
                p->qAnchorX = Q(worldX);
                p->qAnchorY = Q(worldY);
                PlayerState_AssignHandler(p, PlayerGimmick_EnterWaterCannon);
                PlayerTag_AbortCharge(p);

                if (cannon->splashDelay == -1) {
                    cannon->splashDelay = 62;
                } else if (cannon->queuedSplashDelay == -1) {
                    cannon->queuedSplashDelay = 62;
                }
            } else {
                if ((p->identityBits.inputSource == 1) || (p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 4)) {
                    if (!EntitiesManager_IsPlayerIntangible(p)) {
                        u32 res = Player_CollideSolidSprite(s, worldX, worldY, p, 0);
                        if (res) {
                            if (res & 0x10000) {
                                p->qWorldY += Q_8_8(res);
                            } else if (res & 0x20000) {
                                p->qWorldY += Q_8_8(res);

                                if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                                    p->qWorldY -= Q(1);
                                } else {
                                    p->qWorldY += Q(1);
                                }
                                p->qSpeedAirY = 0;
                            }

                            if (res & 0xC0000) {
                                p->qWorldX += Q((s16)res >> 8);
                                p->qSpeedAirX = Q(0);
                                p->qSpeedGround = Q(0);
                            }
                        }
                    }
                }
            }
        }
    }

    WaterCannon_Draw();
}

void WaterCannon_InitSprites(WaterJet *cannon)
{
    SpriteInstance *s;
    void *tiles;

    tiles = VramHeap_Acquire(ANIM_TILE_BUDGET(ANIMATION_WATER_CANNON) + ANIM_TILE_BUDGET(ANIMATION_WATER_CANNON_SPLASH));
    cannon->tiles = tiles;

    s = &cannon->s;
    s->tiles = tiles;
    s->animId = ANIMATION_WATER_CANNON;
    s->variant = 0;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(12);
    s->scriptPos = 0;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->hitboxSlots[1].index = HITBOX_SLOT_EMPTY;
    s->hitboxSlots[2].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
    SpriteAnim_Step(s);
}

void WaterCannon_Draw(void)
{
    WaterJet *cannon = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &cannon->s;
    SpriteInstance *sprEffect;
    EntitySpawnRef *base = &cannon->base;
    EntityPlacement *me = base->placement;
    s16 worldX, worldY;
    u8 i;

    worldX = WORLD_FROM_REGION_TILE(base->savedPlacementX, base->regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, base->regionY);

    s->x = worldX - gCameraState.x;
    s->y = worldY - gCameraState.y;

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        MARK_PLACEMENT_PENDING(me, base->savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    }

    SpriteAnim_Step(s);

#ifndef NON_MATCHING
    // NOTE: This doesn't need to be a loop, but sure...
    for (i = 0; i < 2; i++) {
        if (i != 0) {
            FRAME_BIT_RAISE(s, X_FLIP);
            SpriteDraw_Emit(s);
        } else {
            FRAME_BIT_LOWER(s, X_FLIP);
            SpriteDraw_Emit(s);
        }
    }
#else
    FRAME_BIT_LOWER(s, X_FLIP);
    SpriteDraw_Emit(s);

    FRAME_BIT_RAISE(s, X_FLIP);
    SpriteDraw_Emit(s);
#endif

    if ((cannon->splashDelay > 0) && (--cannon->splashDelay == 0)) {
        /* Setup water effect sprite and play sound */

        StageAudio_PlaySong(SFX_WATER_CANNON);

        WaterCannon_InitSplashSpriteInline(cannon);
    }

    if (cannon->queuedSplashDelay >= 0) {
        cannon->queuedSplashDelay--;
    }

    if (cannon->splashDelay == 0) {
        s = &cannon->splashSprite;

        s->x = worldX - gCameraState.x;
        s->y = worldY - gCameraState.y - ANIMATION_WATER_CANNON_HEIGHT;
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);

        if (FRAME_BIT_GET(s, ANIM_OVER)) {
            if (cannon->queuedSplashDelay > 0) {
                cannon->splashDelay = cannon->queuedSplashDelay;
                cannon->queuedSplashDelay = -1;
            } else {
                cannon->splashDelay = -1;
            }
        }
    }
}

void WaterCannon_OnDestroy(struct TaskNode *t)
{
    WaterJet *cannon = TASK_PAYLOAD(t);
    VramHeap_Release(cannon->tiles);
}

void WaterCannon_InitSplashSprite(WaterJet *cannon)
{
    SpriteInstance *s = &cannon->splashSprite;
    s->tiles = cannon->tiles + ANIM_TILE_BUDGET(ANIMATION_WATER_CANNON) * TILE_SIZE_4BPP;
    s->animId = ANIMATION_WATER_CANNON_SPLASH;
    s->variant = 0;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(12);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
}