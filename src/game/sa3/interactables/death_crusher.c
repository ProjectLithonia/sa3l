#include <string.h>
#include "global.h"
#include "malloc_vram.h"
#include "sprite.h"
#include "game/game_over.h"
#include "game/shared/entities_manager.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"

#define DEATH_CRUSHER_PLAIN   0
#define DEATH_CRUSHER_SPIKED 1

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ HitboxSlot reserved;
    /* 0x3C */ s32 qWorldX;
    /* 0x40 */ s32 qWorldY;
    /* 0x44 */ u16 reserved44;
    /* 0x46 */ u16 reserved46;
    /* 0x48 */ u16 cycleOffset;
    /* 0x4A */ u16 ticksElapsed;
    /* 0x4C */ u8 isSpikedVariant;
} DeathCrusherEntity;

// const u16 kDeathCrusherSpeedups[6] = {32, 64, 96, 0, 0, 0};
extern const u16 kDeathCrusherSpeedups[6];

void DeathCrusher_TaskSlam(void);
static void DeathCrusher_InitSprite(SpriteInstance *s, u8 kind);
static void DeathCrusher_UpdateAnimations(void);
void DeathCrusher_OnDestroy(struct TaskNode *);

void DeathCrusher_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    u16 arr[ARRAY_COUNT(kDeathCrusherSpeedups)];
    struct TaskNode *t;
    DeathCrusherEntity *crusher;
    SpriteInstance *s;
    s16 i;
    s32 speedup;

    memcpy(arr, kDeathCrusherSpeedups, sizeof(arr));

    t = Tasks_Spawn(DeathCrusher_TaskSlam, sizeof(DeathCrusherEntity), 0x2100, 0, DeathCrusher_OnDestroy);
    crusher = TASK_PAYLOAD(t);

    crusher->base.regionX = regionX;
    crusher->base.regionY = regionY;
    crusher->base.placement = me;
    crusher->base.savedPlacementX = me->x;
    crusher->base.id = id;

    crusher->qWorldX = Q(WORLD_FROM_REGION_TILE(me->x, regionX));
    crusher->qWorldY = Q(WORLD_FROM_REGION_TILE(me->y, regionY));

    crusher->reserved46 = 0;
    crusher->ticksElapsed = 0;
    crusher->reserved44 = 0;

    crusher->isSpikedVariant = (me->params.rawParams[4] & 0x1);

    for (i = 2; i <= (s32)ARRAY_COUNT(kDeathCrusherSpeedups); i++) {
        if (BIT_EXTRACT(me->params.rawParams[4], i))
            break;
    }

    if ((me->params.rawParams[4] & 0xFC) != 0) {
        speedup = arr[i - 2];
    } else {
        speedup = 0;
    }

    crusher->cycleOffset = speedup;

    s = &crusher->s;
    s->x = I(crusher->qWorldX);
    s->y = I(crusher->qWorldY);

    MARK_PLACEMENT_SPAWNED(me);

    DeathCrusher_InitSprite(s, crusher->isSpikedVariant);
}

void DeathCrusher_TaskSlam(void)
{
    DeathCrusherEntity *crusher = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &crusher->s;
    EntityPlacement *me = crusher->base.placement;
    s16 i;
    s32 qWorldX, qWorldY, qPathTop;
#ifndef NON_MATCHING
    // TODO: Fake-match (pin qPathHeight/qBottom to match agbcc reload register choices)
    register s32 qPathHeight asm("r6");
    register s32 qBottom asm("r0");
#else
    s32 qPathHeight;
    s32 qBottom;
#endif
    s32 cycleTime;
    s32 timer;
    s32 qCrusherX, qCrusherY;
    u32 modVal;

    qWorldY = Q(WORLD_FROM_REGION_TILE(me->y, crusher->base.regionY));
    timer = gStageData.timer;
    cycleTime = timer + crusher->cycleOffset;

    modVal = 127;
    qPathTop = qWorldY + Q(me->params.signedParams[1] * (TILE_SIZE_4BPP / 4));
#ifndef NON_MATCHING
    {
        register u32 h asm("r0") = me->params.rawParams[3];
        asm("" : "+r"(h));
        qPathHeight = Q(h * (TILE_SIZE_4BPP / 4));
    }
#else
    qPathHeight = Q(me->params.rawParams[3] * (TILE_SIZE_4BPP / 4));
#endif

    qCrusherX = crusher->qWorldX;
    qCrusherY = crusher->qWorldY;

    cycleTime &= modVal;

    if (cycleTime < 64) {
#ifndef NON_MATCHING
        s32 bottom = (qPathTop + qPathHeight);
        register s32 h asm("r0") = qPathHeight;
        asm("" : "+r"(h));

        crusher->qWorldY = bottom - ((h * cycleTime) >> 6);
#else
        qBottom = (qPathTop + qPathHeight);

        crusher->qWorldY = qBottom - ((qPathHeight * cycleTime) >> 6);
#endif
    } else if (cycleTime < 80) {
        // _08041C1C+0x4
        crusher->qWorldY = qPathTop;
        crusher->reserved44 = 0;
    } else if (cycleTime < 96) {
        // _08041C34+0x4
#ifndef NON_MATCHING
        asm("" : "+r"(qPathTop));
#endif
        qBottom = qPathTop + ((s16)(cycleTime & 0x4) << 6);
        crusher->qWorldY = qBottom;
    } else if (cycleTime < 104) {
        // _08041C46+0x4
        qBottom = qPathTop + (((cycleTime - 96) * qPathHeight) >> 3);
        crusher->qWorldY = qBottom;
    } else if (cycleTime < 120) {
        // _08041C56+0x4
        if (cycleTime == 104) {
            StageAudio_PlaySong(SFX_DEATH_CRUSHER);
        }

        qBottom = qPathTop + qPathHeight;
#ifndef NON_MATCHING
        asm("" : "+r"(qBottom));
        {
            register s32 mask asm("r1") = 3;
            cycleTime &= mask;
            asm("" : "+r"(cycleTime));
            qBottom += FIXED_SHL_SHORT(cycleTime);
        }
#else
        qBottom += FIXED_SHL_SHORT(cycleTime & 3);
#endif

        crusher->qWorldY = qBottom;
    } else {
        qBottom = qPathTop + qPathHeight;

        crusher->qWorldY = qBottom;
    }
    // _08041C7C

    qCrusherX -= crusher->qWorldX;
    qCrusherY -= crusher->qWorldY;

    // _08041C90_loop
    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = PLAYER_FROM_SLOT_A(i);

        if (!EntitiesManager_IsPlayerOutOfLocalPlay(p) && (crusher->isSpikedVariant != 0) && (p->hurtGraceFrames == 0) && (p->starPowerFrames == 0)
            && (cycleTime = Player_HurtOnSpriteHitbox(s, I(crusher->qWorldX), I(crusher->qWorldY), 1, p))) {
            PlayerSfx_Start(p, SFX_SPIKES);
        } else if (!EntitiesManager_IsPlayerIntangible(p)) {
            if ((p->moveState & MOVE_FLAG_ON_ENTITY) && p->touchedSprite == s) {
                // _08041D1C+0x12
                p->qWorldX -= qCrusherX;
                p->qWorldY += (Q(4) - qCrusherY);

                if ((crusher->isSpikedVariant != 0) && (crusher->ticksElapsed == 0)) {
                    crusher->ticksElapsed++;
                }
            }
            // _08041D5A

            if ((p->identityBits.inputSource == 1) || (p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 4)) {
                // _08041D70

                u32 res = Player_CollideSolidSprite(s, I(crusher->qWorldX), I(crusher->qWorldY), p, 0);

                if (res & 0x10000) {
                    p->qWorldY += Q_8_8(res);
                    p->qSpeedAirY = 0;

                    if (Player_ProbeCrushCeiling(p) < 0) {
                        if (!EntitiesManager_IsPlayerOutOfLocalPlay(p)) {
                            PlayerDeath_ApplyDeathState(p);
                        }
                    }
                } else if (res & 0x20000) {
                    // _08041DBA+0xA
                    p->qWorldY += Q_8_8(res) + Q(1);
                    p->qSpeedAirY = 0;

                    if (Player_ProbeCrushFloor(p) < 0) {
                        if (!EntitiesManager_IsPlayerOutOfLocalPlay(p)) {
                            PlayerDeath_ApplyDeathState(p);
                        }
                    }
                }

                // _08041DF0
                if (res & 0xC0000) {
                    // _08041DF0+0xA
                    p->qWorldX += Q((s16)res >> 8);

                    if ((res & 0x40000) && (p->heldKeys & DPAD_LEFT)) {
                        p->qWorldX -= Q(1);
                        p->moveState |= MOVE_FLAG_PUSHING;
                    } else if ((res & 0x80000) && (p->heldKeys & DPAD_RIGHT)) {
                        p->qWorldX += Q(1);
                        p->moveState |= MOVE_FLAG_PUSHING;
                    }

                    p->qSpeedAirX = 0;
                    p->qSpeedGround = 0;
                }
            }
        }
    }

    DeathCrusher_UpdateAnimations();
}

static void DeathCrusher_InitSprite(SpriteInstance *s, u8 hasLED)
{
    if (!hasLED) {
        s->tiles = ANIM_VRAM_RESERVE(ANIMATION_DEATH_CRUSHER_NO_LED);
        s->animId = ANIMATION_DEATH_CRUSHER_NO_LED;
        s->variant = 0;
    } else {
        s->tiles = ANIM_VRAM_RESERVE(ANIMATION_DEATH_CRUSHER_SPIKED);
        s->animId = ANIMATION_DEATH_CRUSHER;
        s->variant = 0;
    }

    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = Q(0);
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->hitboxSlots[1].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);

    SpriteAnim_Step(s);
}

static void DeathCrusher_UpdateAnimations(void)
{
    DeathCrusherEntity *crusher = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &crusher->s;
    EntityPlacement *me = crusher->base.placement;
    s16 worldX, worldY;
    s16 i;
    u8 j;

    worldX = WORLD_FROM_REGION_TILE(crusher->base.savedPlacementX, crusher->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, crusher->base.regionY);

    s->x = I(crusher->qWorldX) - gCameraState.x;
    s->y = I(crusher->qWorldY) - gCameraState.y;

    if (!EntitiesManager_IsWorldOrScreenPtActive(worldX, worldY, s->x, s->y)) {
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            PlayerActor *p = PLAYER_FROM_SLOT_B(i);

            PlayerCollision_DetachFromSprite(s, p);
        }

        MARK_PLACEMENT_PENDING(me, crusher->base.savedPlacementX);

        Tasks_Kill(gRunningTask);
        return;
    } else if (crusher->isSpikedVariant != 0) {
        u16 timeAlive;

        if (crusher->ticksElapsed != 0) {
            if (++crusher->ticksElapsed >= 320) {
                crusher->ticksElapsed = 0;
            }
        }

        timeAlive = crusher->ticksElapsed;
        if (timeAlive == 0) {
            // With LED, off
            s->animId = ANIMATION_DEATH_CRUSHER;
            s->variant = 0;
        } else if (timeAlive < 174) {
            // With LED, on
            s->animId = ANIMATION_DEATH_CRUSHER;
            s->variant = 1;
            s->playbackRate = timeAlive / 8u;
        } else if (timeAlive < 180) {
            s->animId = ANIMATION_DEATH_CRUSHER_SPIKED;
            s->variant = 0;
            s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
        } else if (timeAlive < 182) {
            s->animId = ANIMATION_DEATH_CRUSHER_SPIKED;
            s->variant = 1;
        } else if (timeAlive < 184) {
            s->animId = ANIMATION_DEATH_CRUSHER_SPIKED;
            s->variant = 2;
        } else if (timeAlive < 304) {
            s->animId = ANIMATION_DEATH_CRUSHER_SPIKED;
            s->variant = 3;
        } else if (timeAlive < 306) {
            s->animId = ANIMATION_DEATH_CRUSHER_SPIKED;
            s->variant = 2;
        } else if (timeAlive < 308) {
            s->animId = ANIMATION_DEATH_CRUSHER_SPIKED;
            s->variant = 1;
        } else if (timeAlive < 320) {
            // Remove (bounds of) 2nd hitbox
            CPU_FILL(0, &s->hitboxSlots[1].bounds, sizeof(s->hitboxSlots[0].bounds), 16);
            s->animId = ANIMATION_DEATH_CRUSHER;
            s->variant = 0;
        }
    }

    SpriteAnim_Step(s);

#ifndef NON_MATCHING
    // The loop must be from a macro...
    for (j = 0; j < 2; j++) {
        if (j != 0) {
            FRAME_BIT_RAISE(s, X_FLIP);
            SpriteDraw_Emit(s);
        } else {
            FRAME_BIT_LOWER(s, X_FLIP);
            SpriteDraw_Emit(s);
        }
    }
#else
    FRAME_BIT_RAISE(s, X_FLIP);
    SpriteDraw_Emit(s);

    FRAME_BIT_LOWER(s, X_FLIP);
    SpriteDraw_Emit(s);
#endif
}

void DeathCrusher_OnDestroy(struct TaskNode *t)
{
    DeathCrusherEntity *crusher = TASK_PAYLOAD(t);
    VramHeap_Release(crusher->s.tiles);
}