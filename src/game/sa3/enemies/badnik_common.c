#include "global.h"
#include "core.h"
#include "trig.h"
#include "malloc_vram.h"
#include "game/ring_burst.h" // gRingBurstTask
#include "lib/m4a/m4a.h"
#include "game/badnik_common.h"
#include "game/sa3/stage/stage.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/player.h" // PlayerStateFn
#include "game/shared/stage/player_callbacks.h"
#include "game/shared/stage/terrain_collision.h"
#include "game/interactables/bonus_game_enemies.h"
#include "constants/animations.h"
#include "constants/move_states.h" // MOVE_FLAG_TAG_SUMMONED
#include "constants/songs.h"

typedef struct BadnikRingDrop {
    /* 0x00 */ u8 reserved00;
    /* 0x02 */ u16 regionX;
    /* 0x04 */ u16 regionY;
    /* 0x08 */ s32 qWorldX;
    /* 0x0C */ s32 qWorldY;
    /* 0x10 */ PlayerActor *p;
} BadnikRingDrop;

typedef struct BadnikExplosion {
    /* 0x00 */ u8 pad00[0x4];
    /* 0x04 */ u8 noReward;
    /* 0x04 */ u8 rewardSpawned;
    /* 0x06 */ u16 regionX;
    /* 0x06 */ u16 regionY;
    /* 0x0A */ s16 reserved0A;
    /* 0x0C */ s32 qWorldX;
    /* 0x10 */ s32 qWorldY;
    /* 0x14 */ PlayerActor *p;
    /* 0x18 */ SpriteInstance s;
} BadnikExplosion;

void BadnikRingDrop_TaskSpawn(void);
void BadnikExplosion_InitSprite(BadnikExplosion *explosion);
void BadnikExplosion_TaskAnimate(void);
void BadnikRingDrop_OnDestroy(struct TaskNode *t);
bool32 Badnik_IsInActiveRange(s32 worldX, s32 worldY, s32 spriteX, s32 spriteY);
void Badnik_RepelGroundedPlayer(PlayerActor *p, SpriteInstance *s, u32 collision, s32 x, UNUSED s32 y, s8 dir);
void Badnik_RepelAirbornePlayerSideways(PlayerActor *p, SpriteInstance *s, s32 collision, s32 x, u32 y, s8 dir);
void Badnik_RepelAirbornePlayerVertically(PlayerActor *p, SpriteInstance *s, s32 collision, s32 x, u32 y, s8 dir);
AnimStepResult BadnikExplosion_UpdateSprite(BadnikExplosion *explosion);
void BadnikExplosion_OnDestroy(struct TaskNode *t);
extern void MpSync_QueueEntityClaimedEvent(EntityPlacement *me);
extern void Player_OfferEnemyTarget(s32 x, s32 y);
extern void Player_ReboundFromEnemyHit(PlayerActor *p);

static inline void BadnikRingDrop_CreateInline(s32 qWorldX, s32 qWorldY, u16 regionX, u16 regionY, PlayerActor *p)
{
    if (p != 0) {
        BadnikRingDrop *drop = TASK_PAYLOAD(Tasks_Spawn(BadnikRingDrop_TaskSpawn, sizeof(BadnikRingDrop), 0x4040U, 0U, BadnikRingDrop_OnDestroy));
        drop->reserved00 = 0;
        drop->p = p;
        drop->qWorldX = qWorldX;
        drop->qWorldY = qWorldY;
        drop->regionX = regionX;
        drop->regionY = regionY;
    }
}

static inline void BadnikExplosion_CreateInline(s32 qWorldX, s32 qWorldY, u16 regionX, u16 regionY, u8 noReward, PlayerActor *p)
{
    BadnikExplosion *explosion = TASK_PAYLOAD(Tasks_Spawn(BadnikExplosion_TaskAnimate, sizeof(BadnikExplosion), 0x4040U, 0U, BadnikExplosion_OnDestroy));
    explosion->reserved0A = 60;
    explosion->qWorldX = qWorldX;
    explosion->qWorldY = qWorldY;
    explosion->regionX = regionX;
    explosion->regionY = regionY;
    explosion->p = p;
    explosion->noReward = noReward;
    explosion->rewardSpawned = 0;
    BadnikExplosion_InitSprite(explosion);
    if (noReward == 0) {
        m4aSongNumStart(SFX_POOF);
    }
}

static inline PlayerActor *Badnik_GetPlayerInline(u8 pid)
{
    PlayerActor *p = NULL;

    if (pid == PLAYER_SLOT_A) {
        p = PLAYER_FROM_SLOT_A(pid);
    } else {
#ifdef APPLY_ORIGINAL_BUGFIXES
        // TODO: Not sure whether this is the correct assignment to fix this NULLPTR
        p = PLAYER_FROM_SLOT_A(PLAYER_SLOT_A);
#endif
        if (p->identityBits.inputSource == 1) {
            p = &gPlayers[p->identityBits.partnerIndex];
        }
    }
    return p;
}

void BadnikRingDrop_TaskSpawn(void)
{
    s32 speedShift;
    s32 shiftAmount;
    s16 mask;
    PlayerActor *p;
    u8 i;
    s32 unusedValue;
    s32 qLaunchVelY = 0;
    RingBurstContext *burst = TASK_PAYLOAD(gRingBurstTask);
    RingBurstParticle *particle = &burst->particles[0];
    BadnikRingDrop *drop = TASK_PAYLOAD(gRunningTask);
    s32 angleState = 0x478;
    u8 slotIndex = 0;

    for (i = 0; i < 32; i++, particle++) {
        if (particle->framesLeft != 0) {
            if (i == 0x1F) {
                slotIndex = 0;
                break;
            }
        } else {
            slotIndex = i;
            break;
        }
    }
    burst->gravityFlipped = ((drop->p->moveState >> 16) & 0x1);
    p = drop->p;

    if (p->layer > 1U) {
        particle->layer = 1;
    } else {
        particle->layer = p->layer;
    }

    particle->framesLeft = 0xB4U;
    particle->qWorldX = Q(WORLD_FROM_REGION_PX(I(drop->qWorldX), drop->regionX));
    particle->qWorldY = Q(WORLD_FROM_REGION_PX(I(drop->qWorldY), drop->regionY));

    if (angleState >= 0) {
        speedShift = I(angleState);
        if (speedShift > 5) {
            shiftAmount = (-speedShift) + 9;
        } else {
            shiftAmount = speedShift;
        }
        qLaunchVelY = COS((0xFF & angleState) * 4) >> shiftAmount;
        qLaunchVelY = qLaunchVelY - (qLaunchVelY >> 1);
    }

    particle->qVelX = 0;
    particle->qVelY = qLaunchVelY;
    if (drop->p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
        particle->qVelY = -particle->qVelY;
    }

#ifndef NON_MATCHING
    // TODO: Fake-match
    {
        register u32 modMask asm("r0") = 3;
        register u32 val asm("r1") = slotIndex;
        register struct TaskNode **pCur asm("r2");
        val &= modMask;
        particle->phaseFlags = val;
        asm("" : "=r"(pCur) : "0"(&gRunningTask));
        Tasks_Kill(*pCur);
    }
#else
    particle->phaseFlags = slotIndex % 4u;
    Tasks_Kill(gRunningTask);
#endif
}

void BadnikExplosion_InitSprite(BadnikExplosion *explosion)
{
    u8 *tiles = ANIM_VRAM_RESERVE(ANIMATION_ITEM_BOX_CLOUD_EFFECT);
    SpriteInstance *s = &explosion->s;
    s->tiles = tiles;
    s->animId = ANIMATION_ITEM_BOX_CLOUD_EFFECT;
    s->variant = 0;
    s->lastVariantId = -1;
    s->x = I(explosion->qWorldX) - gCameraState.x;
    s->y = I(explosion->qWorldY) - gCameraState.y;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(18);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->frameFlags = 0;
    s->hitboxSlots[0].index = -1;
    SpriteAnim_Step(s);
}

void BadnikExplosion_TaskAnimate(void)
{
    BadnikExplosion *explosion = TASK_PAYLOAD(gRunningTask);
    s16 worldX = I(explosion->qWorldX);
    s16 worldY = I(explosion->qWorldY);
    s16 qWorldX = WORLD_FROM_REGION_PX(worldX, explosion->regionX);
    s16 qWorldY = WORLD_FROM_REGION_PX(worldY, explosion->regionY);

    if ((gStageData.act != 7) && (gStageData.act != 9) && (explosion->noReward == 0 && explosion->rewardSpawned == 0)) {
#ifndef NON_MATCHING
        // TODO: Fake-match
        u16 regionX;
        u16 regionY;
        asm("" : "+m"(explosion->regionX), "+m"(explosion->regionY));
        regionX = explosion->regionX;
        regionY = explosion->regionY;
#else
        u16 regionX = *((vu16 *)&explosion->regionX);
        u16 regionY = *((vu16 *)&explosion->regionY);
#endif

        if (explosion->p != NULL) {
            BadnikRingDrop_CreateInline(explosion->qWorldX, explosion->qWorldY, regionX, regionY, explosion->p);
        }

        explosion->rewardSpawned = 1;
    } else if ((gStageData.act == 9) && (explosion->noReward == 0 && explosion->rewardSpawned == 0)) {
        BonusFlower_Create(qWorldX, qWorldY, explosion->p->identityBits.character);
        explosion->rewardSpawned = 1;
    }

    if (BadnikExplosion_UpdateSprite(explosion) == ANIM_STEP_FINISHED) {
        Tasks_Kill(gRunningTask);
    }
}

// (78.64%) https://decomp.me/scratch/gRwMF
bool32 Badnik_CheckDefeatOrDespawn(BadnikHitContext *ctx)
{
#ifndef NON_MATCHING
    // TODO: Fake-match
#define BADNIK_CREATE_EXPLOSION_TASK(t_out)                                                              \
    do {                                                                                   \
        register void *_r0 asm("r0") = (void *)BadnikExplosion_TaskAnimate;                            \
        register void *_r1 asm("r1") = (void *)BadnikExplosion_OnDestroy;                     \
        register u32 _r2 asm("r2");                                                        \
        asm volatile("str %1, [sp]\n\tmov %0, #64" : "=l"(_r1) : "0"(_r1) : "memory");     \
        _r2 = 0x4040U;                                                                     \
        asm volatile("mov r3, #0\n\tbl Tasks_Spawn"                                         \
                     : "=l"(t_out)                                                         \
                     : "l"(_r0), "l"(_r1), "l"(_r2)                                        \
                     : "r3", "lr", "memory");                                              \
    } while (0)

    struct {
        s32 pad00;
        s32 value;
    } spilledPosX;
    register u32 r2_spawnY asm("r2");
    s8 meX;

    asm volatile("mov r0, #0\n\t"
                 "mov r8, r0\n\t"
                 "ldr r1, [r7, #16]\n\t"
                 "str r1, %0\n\t"
                 "lsl r0, r1, #8\n\t"
                 "ldr r3, [r7, #20]\n\t"
                 "mov sl, r3\n\t"
                 "lsl r2, r3, #8\n\t"
                 "ldrh r1, [r7, #12]\n\t"
                 "lsl r1, r1, #8\n\t"
                 "asr r0, r0, #16\n\t"
                 "add r0, r0, r1\n\t"
                 "lsl r0, r0, #16\n\t"
                 "lsr r0, r0, #16\n\t"
                 "mov r9, r0\n\t"
                 "ldrh r0, [r7, #14]\n\t"
                 "lsl r0, r0, #8\n\t"
                 "asr r2, r2, #16\n\t"
                 "add r2, r2, r0\n\t"
                 "lsl r2, r2, #16\n\t"
                 "lsr r2, r2, #16\n\t"
                 "ldr r3, [r7, #28]"
                 : "=m"(spilledPosX.value), "=l"(r2_spawnY)
                 : "r"(ctx)
                 : "r0", "r1", "r3", "r8", "r9", "r10");

    {
        register const void *cam asm("r1") = &gCameraState;
        asm volatile("ldr r6, [%0, #0]\n\t"
                     "ldrh r0, [r3, #16]\n\t"
                     "add r0, r0, r6\n\t"
                     "lsl r0, r0, #16\n\t"
                     "lsr r5, r0, #16\n\t"
                     "ldr r1, [%0, #4]\n\t"
                     "ldrh r0, [r3, #18]\n\t"
                     "add r0, r0, r1\n\t"
                     "lsl r0, r0, #16\n\t"
                     "lsr r4, r0, #16"
                     : "=l"(cam)
                     : "0"(cam)
                     : "r0", "r4", "r5", "r6");
    }

    if (ctx->defeated != 0) {
        if (gStageData.act != 9) {
            struct TaskNode *t;
            BadnikExplosion *strc;
            asm volatile("lsl r5, r5, #16\n\t"
                         "asr r5, r5, #8\n\t"
                         "lsl r4, r4, #16\n\t"
                         "asr r4, r4, #8\n\t"
                         "ldr r0, [%0, #24]\n\t"
                         "mov r9, r0"
                         :: "l"(ctx)
                         : "r0", "r4", "r5", "r9");
            BADNIK_CREATE_EXPLOSION_TASK(t);
            asm volatile("ldrh r0, [%0, #6]\n\t"
                         "mov r1, #192\n\t"
                         "lsl r1, r1, #18\n\t"
                         "add r0, r0, r1\n\t"
                         "mov r2, #0\n\t"
                         "mov r1, #60\n\t"
                         "strh r1, [r0, #10]\n\t"
                         "str r5, [r0, #12]\n\t"
                         "str r4, [r0, #16]\n\t"
                         "mov r3, r8\n\t"
                         "strh r3, [r0, #6]\n\t"
                         "strh r3, [r0, #8]\n\t"
                         "mov r4, r9\n\t"
                         "str r4, [r0, #20]\n\t"
                         "strb r2, [r0, #4]\n\t"
                         "strb r2, [r0, #5]"
                         : "=l"(strc)
                         : "0"(t)
                         : "r1", "r2", "r3", "r4");
            BadnikExplosion_InitSprite(strc);
            m4aSongNumStart(SFX_POOF);
        } else {
            struct TaskNode *t;
            BadnikExplosion *strc;
            asm volatile("mov r0, #16\n\t"
                         "ldrsh r5, [r3, r0]\n\t"
                         "add r5, r5, r6\n\t"
                         "lsl r5, r5, #8\n\t"
                         "mov r0, #18\n\t"
                         "ldrsh r4, [r3, r0]\n\t"
                         "add r4, r4, r1\n\t"
                         "lsl r4, r4, #8\n\t"
                         "ldr r1, [%0, #24]\n\t"
                         "mov r9, r1"
                         :: "l"(ctx)
                         : "r0", "r1", "r4", "r5", "r9");
            BADNIK_CREATE_EXPLOSION_TASK(t);
            asm volatile("ldrh r0, [%0, #6]\n\t"
                         "mov r3, #192\n\t"
                         "lsl r3, r3, #18\n\t"
                         "add r0, r0, r3\n\t"
                         "mov r2, #0\n\t"
                         "mov r1, #60\n\t"
                         "strh r1, [r0, #10]\n\t"
                         "str r5, [r0, #12]\n\t"
                         "str r4, [r0, #16]\n\t"
                         "mov r4, r8\n\t"
                         "strh r4, [r0, #6]\n\t"
                         "strh r4, [r0, #8]\n\t"
                         "mov r5, r9\n\t"
                         "str r5, [r0, #20]\n\t"
                         "strb r2, [r0, #4]\n\t"
                         "strb r2, [r0, #5]"
                         : "=l"(strc)
                         : "0"(t)
                         : "r1", "r2", "r3", "r4", "r5");
            BadnikExplosion_InitSprite(strc);
            m4aSongNumStart(SFX_POOF);
        }
        if (PLAY_MODE_IS_LINKED(ACTIVE_PLAY_MODE)) {
            MpSync_QueueEntityClaimedEvent(ctx->mapEntity);
        }

        return 1U;
    }

#ifdef APPLY_ORIGINAL_BUGFIXES
    if (ctx->me)
#endif
    {
        meX = ctx->mapEntity->x;
        if ((PLAY_MODE_IS_LINKED(ACTIVE_PLAY_MODE)) && !(meX < -6) && !(meX > -3)) {
            if (gStageData.act != 9) {
                BadnikExplosion *strc;
                PlayerActor *linkPlayer;
                asm volatile("ldrh r4, [%0, #12]\n\t"
                             "ldrh r5, [%0, #14]\n\t"
                             "ldr r0, [%0, #24]\n\t"
                             "mov r9, r0"
                             :: "l"(ctx)
                             : "r0", "r4", "r5", "r9");
                {
                    struct TaskNode *t;
                    BADNIK_CREATE_EXPLOSION_TASK(t);
                    asm volatile("ldrh r0, [%0, #6]\n\t"
                                 "mov r1, #192\n\t"
                                 "lsl r1, r1, #18\n\t"
                                 "add r0, r0, r1\n\t"
                                 "mov r3, #0\n\t"
                                 "mov r8, r3\n\t"
                                 "mov r1, #60\n\t"
                                 "strh r1, [r0, #10]\n\t"
                                 "ldr r1, %2\n\t"
                                 "str r1, [r0, #12]\n\t"
                                 "mov r3, sl\n\t"
                                 "str r3, [r0, #16]\n\t"
                                 "strh r4, [r0, #6]\n\t"
                                 "strh r5, [r0, #8]\n\t"
                                 "mov r4, r9\n\t"
                                 "str r4, [r0, #20]\n\t"
                                 "mov r5, r8\n\t"
                                 "strb r5, [r0, #4]\n\t"
                                 "strb r5, [r0, #5]"
                                 : "=l"(strc)
                                 : "0"(t), "m"(spilledPosX.value)
                                 : "r1", "r3", "r4", "r5");
                    BadnikExplosion_InitSprite(strc);
                    m4aSongNumStart(SFX_POOF);
                }
                {
                    register s32 px asm("r5");
                    asm volatile("ldrh r0, [%1, #12]\n\t"
                                 "mov r9, r0\n\t"
                                 "ldrh r1, [%1, #14]\n\t"
                                 "mov sl, r1\n\t"
                                 "ldr %0, [%1, #16]\n\t"
                                 "ldr r7, [%1, #20]"
                                 : "=l"(px)
                                 : "l"(ctx)
                                 : "r0", "r1", "r9", "r10");
                    linkPlayer = &gPlayers[6 + meX];
                    if (linkPlayer != 0) {
                        register void *_r0 asm("r0") = (void *)BadnikRingDrop_TaskSpawn;
                        register void *_r1 asm("r1") = (void *)BadnikRingDrop_OnDestroy;
                        register u32 _r2 asm("r2");
                        struct TaskNode *t14;
                        asm volatile("str %1, [sp]\n\tmov %0, #20" : "=l"(_r1) : "0"(_r1) : "memory");
                        _r2 = 0x4040U;
                        asm volatile("mov r3, #0\n\tbl Tasks_Spawn"
                                     : "=l"(t14)
                                     : "l"(_r0), "l"(_r1), "l"(_r2)
                                     : "r3", "lr", "memory");
                        asm volatile("ldrh r0, [%0, #6]\n\t"
                                     "mov r3, #192\n\t"
                                     "lsl r3, r3, #18\n\t"
                                     "add r0, r0, r3\n\t"
                                     "mov r1, r8\n\t"
                                     "strb r1, [r0, #0]\n\t"
                                     "str %1, [r0, #16]\n\t"
                                     "str %2, [r0, #8]\n\t"
                                     "str r7, [r0, #12]\n\t"
                                     "mov r3, r9\n\t"
                                     "strh r3, [r0, #2]\n\t"
                                     "mov r4, sl\n\t"
                                     "strh r4, [r0, #4]"
                                     :: "l"(t14), "l"(linkPlayer), "l"(px)
                                     : "r1", "r3");
                    }
                }
            } else {
                struct TaskNode *t;
                BadnikExplosion *strc;
                register u16 rx asm("r4");
                register u16 ry asm("r5");
                asm volatile("ldrh %0, [%2, #12]\n\t"
                             "ldrh %1, [%2, #14]\n\t"
                             "ldr r7, [%2, #24]"
                             : "=l"(rx), "=l"(ry)
                             : "l"(ctx));
                BADNIK_CREATE_EXPLOSION_TASK(t);
                asm volatile("ldrh r0, [%0, #6]\n\t"
                             "mov r1, #192\n\t"
                             "lsl r1, r1, #18\n\t"
                             "add r0, r0, r1\n\t"
                             "mov r2, #0\n\t"
                             "mov r1, #60\n\t"
                             "strh r1, [r0, #10]\n\t"
                             "ldr r3, %2\n\t"
                             "str r3, [r0, #12]\n\t"
                             "mov r1, sl\n\t"
                             "str r1, [r0, #16]\n\t"
                             "strh %3, [r0, #6]\n\t"
                             "strh %4, [r0, #8]\n\t"
                             "str r7, [r0, #20]\n\t"
                             "strb r2, [r0, #4]\n\t"
                             "strb r2, [r0, #5]"
                             : "=l"(strc)
                             : "0"(t), "m"(spilledPosX.value), "l"(rx), "l"(ry)
                             : "r1", "r2", "r3");
                BadnikExplosion_InitSprite(strc);
                m4aSongNumStart(SFX_POOF);
            }

            return 1U;
        } else {
            register bool32 hit asm("r0");
            asm volatile("ldr r3, [%1, #28]\n\t"
                         "mov r4, r9\n\t"
                         "lsl r0, r4, #16\n\t"
                         "asr r0, r0, #16\n\t"
                         "lsl r1, r2, #16\n\t"
                         "asr r1, r1, #16\n\t"
                         "mov r5, #16\n\t"
                         "ldrsh r2, [r3, r5]\n\t"
                         "mov r4, #18\n\t"
                         "ldrsh r3, [r3, r4]\n\t"
                         "bl Badnik_IsInActiveRange"
                         : "=l"(hit)
                         : "l"(ctx), "l"(r2_spawnY)
                         : "r1", "r3", "r4", "r5", "lr", "memory");
            if (!hit) {
                EntityPlacement *me;
                asm volatile("ldr %0, [%1, #0]" : "=l"(me) : "l"(ctx));
                if (me != NULL) {
                    MARK_PLACEMENT_PENDING(me, ctx->mapEntityX);
                }

                return 1U;
            }
        }
    }

    return 0;
#undef BADNIK_CREATE_EXPLOSION_TASK
#else
    u16 zero = 0;
    s16 worldX = I(ctx->posX);
    s16 worldY = I(ctx->posY);
    u16 spawnX = WORLD_FROM_REGION_PX(worldX, ctx->regionX);
    u16 spawnY = WORLD_FROM_REGION_PX(worldY, ctx->regionY);
    SpriteInstance *s;
    u16 qWorldX, qWorldY;
    s8 meX;

    s = ctx->spr;
    qWorldX = (s->x + gCameraState.x);
    qWorldY = (s->y + gCameraState.y);
    if (ctx->defeated != 0) {
        if (gStageData.act != 9) {
            BadnikExplosion_CreateInline(Q((s16)qWorldX), Q((s16)qWorldY), zero, zero, 0, ctx->p);
        } else {
            BadnikExplosion_CreateInline(Q(s->x + gCameraState.x), Q(s->y + gCameraState.y), zero, zero, 0, ctx->p);
        }
        if (PLAY_MODE_IS_LINKED(ACTIVE_PLAY_MODE)) {
            MpSync_QueueEntityClaimedEvent(ctx->mapEntity);
        }

        return 1U;
    }

#ifdef APPLY_ORIGINAL_BUGFIXES
    if (ctx->mapEntity)
#endif
    {
        meX = ctx->mapEntity->x;
        if ((PLAY_MODE_IS_LINKED(ACTIVE_PLAY_MODE)) && !(meX < -6) && !(meX > -3)) {
            if (gStageData.act != 9) {
                u16 puffRegionX = ctx->regionX;
                u16 puffRegionY = ctx->regionY;
                PlayerActor *lastPlayer = ctx->p;
                u16 ringRegionX;
                u16 ringRegionY;
                s32 posX, posY;
                PlayerActor *linkPlayer;

                BadnikExplosion_CreateInline(ctx->posX, ctx->posY, puffRegionX, puffRegionY, 0, lastPlayer);
                ringRegionX = ctx->regionX;
                ringRegionY = ctx->regionY;
                posX = ctx->posX;
                posY = ctx->posY;
                linkPlayer = &gPlayers[6 + meX];
                BadnikRingDrop_CreateInline(posX, posY, ringRegionX, ringRegionY, linkPlayer);
            } else {
                BadnikExplosion_CreateInline(ctx->posX, ctx->posY, ctx->regionX, ctx->regionY, 0, ctx->p);
            }

            return 1U;
        } else {
            if (!Badnik_IsInActiveRange((s16)spawnX, (s16)spawnY, ctx->spr->x, ctx->spr->y)) {
                if (ctx->mapEntity != NULL) {
                    MARK_PLACEMENT_PENDING(ctx->mapEntity, ctx->mapEntityX);
                }

                return 1U;
            }
        }
    }

    return 0;
#endif
}

bool32 Badnik_IsHitByCheese(SpriteInstance *s)
{
    u16 absWidth0;
    u16 absHeight0;
    u16 absWidth1;
    u16 absHeight1;
    CheeseFollower *cheese;
    bool32 result;
    SpriteInstanceHb2 *sprCheese;

    cheese = TASK_PAYLOAD(gStageData.cheeseTask);
    sprCheese = &cheese->s;
    result = 0;
    if (!(CMS_ATTACKING & cheese->moveState)) {
        return FALSE;
    }

    absWidth0 = ABS(s->hitboxSlots[0].bounds.xMin - s->hitboxSlots[0].bounds.xMax);
    absHeight0 = ABS(s->hitboxSlots[0].bounds.yMin - s->hitboxSlots[0].bounds.yMax);
    absWidth1 = ABS(sprCheese->hitboxSlots[1].bounds.xMin - sprCheese->hitboxSlots[1].bounds.xMax);
    absHeight1 = ABS(sprCheese->hitboxSlots[1].bounds.yMin - sprCheese->hitboxSlots[1].bounds.yMax);

    if ((absWidth0 != 0) || (absHeight0 != 0)) {
        if (((s->x <= sprCheese->x && (s->x + absWidth0) >= sprCheese->x)
             || (s->x >= sprCheese->x && (sprCheese->x + absWidth1) >= s->x))
            && ((s->y <= sprCheese->y && (s->y + absHeight0) >= sprCheese->y)
                || (s->y >= sprCheese->y && (sprCheese->y + absHeight1) >= s->y))) {
            result = 1;
        }
    }
    return result;
}

// (97.62%) https://decomp.me/scratch/xn8lP
u32 Badnik_HandlePlayerContact(BadnikHitContext *ctx)
{
    SpriteInstance *s;
    s32 worldY;
    s32 worldX;
    s32 qWorldY;
    s32 qWorldX;
    u8 i;
    PlayerActor *p = NULL;
    u32 defeated = 0;

    worldX = I(ctx->posX);
    worldY = I(ctx->posY);
    worldX = WORLD_FROM_REGION_PX(worldX, ctx->regionX);
    worldY = WORLD_FROM_REGION_PX(worldY, ctx->regionY);
    s = ctx->spr;
    qWorldX = Q(worldX);
    qWorldY = Q(worldY);
#ifndef NON_MATCHING
    // TODO: Fake-match
    {
        u32 anim1201;
        asm("" :: "r"(s), "r"(s), "r"(worldX), "r"(worldY));
        if (s->animId == (anim1201 = 1201)) {
            qWorldY -= Q(16);
            qWorldX -= Q(16);
        }
        Player_OfferEnemyTarget(qWorldX, qWorldY);
        asm("mov r1, %1\n\tldrh r0, [r1, #12]\n\tmovs r3, #0\n\tmov %0, r3"
            : "=r"(i)
            : "r"(s), "r"(anim1201)
            : "r0", "r1", "r3");
    }
#else
    if (s->animId == 1201) {
        qWorldY -= Q(16);
        qWorldX -= Q(16);
    }
    Player_OfferEnemyTarget(qWorldX, qWorldY);

    i = 0;
#endif
    do {
        p = PLAYER_FROM_SLOT_A(i);

        if (EntitiesManager_IsPlayerOutOfLocalPlay(p) == 0) {
            if (gStageData.cheeseTask != NULL) {
                CheeseFollower *cheese = TASK_PAYLOAD(gStageData.cheeseTask);
                if ((cheese->player == p) && (Badnik_IsHitByCheese(s) == 1)) {
                    defeated = 1;
                }
            }
            if (Player_HitboxOverlapsSprite(s, worldX, worldY, 1, p, 0)) {
                if (p->starPowerFrames) {
                    if (Player_HitboxOverlapsSprite(s, worldX, worldY, 0, p, 0)) {
                        if (i == 0) {
                            ctx->playerIndex = gStageData.playerIndex;
                        } else {
                            ctx->playerIndex = p->identityBits.partnerIndex;
                        }
                        defeated = 1;
                    }
                } else {
                    goto hurt_player;
                }
            } else {
                if (Player_HitboxOverlapsSprite(s, worldX, worldY, 0, p, 1)) {
                    if (I(p->qWorldX) < worldX) {
                        ctx->dirX = +1;
                    } else {
                        ctx->dirX = -1;
                    }
                    if (I(p->qWorldY) < worldY) {
                        ctx->dirY = +1;
                    } else {
                        ctx->dirY = -1;
                    }

                    Player_ReboundFromEnemyHit(p);
                    if (i == 0) {
                        ctx->playerIndex = gStageData.playerIndex;
                    } else {
                        ctx->playerIndex = p->identityBits.partnerIndex;
                    }

                    defeated = 1;
                } else if (Player_HitboxOverlapsSprite(s, worldX, worldY, 0, p, 0)) {
                    if (p->starPowerFrames == 0) {
                    hurt_player:
                        Player_HurtOnSpriteHitbox(s, worldX, worldY, 0, p);
                        Player_HurtOnSpriteHitbox(s, worldX, worldY, 1, p);
                    } else {
                        if (I(p->qWorldX) < worldX) {
                            ctx->dirX = +1;
                        } else {
                            ctx->dirX = -1;
                        }

                        if (I(p->qWorldY) < worldY) {
                            ctx->dirY = +1;
                        } else {
                            ctx->dirY = -1;
                        }
                        Player_ReboundFromEnemyHit(p);
                        if (i == 0) {
                            ctx->playerIndex = gStageData.playerIndex;
                        } else {
                            ctx->playerIndex = p->identityBits.partnerIndex;
                        }
                        defeated = 1;
                    }
                } else if ((Player_HitboxOverlapsSprite(s, worldX, worldY, 1, p, 1)) && (p->starPowerFrames == 0)) {
                    Player_HurtOnSpriteHitbox(s, worldX, worldY, 0, p);
                    Player_HurtOnSpriteHitbox(s, worldX, worldY, 1, p);
                }
            }
        }
    } while (++i < SOLO_TEAM_SIZE);
    ctx->p = p;

    return defeated;
}

bool32 Badnik_HandleShieldedPlayerContact(BadnikHitContext *ctx, s8 facingDir)
{
    bool32 result;
    u8 i;
    SpriteInstance *s;
    u32 shieldHit;
    u32 contactFlags;
    s32 worldX, worldY;

    PlayerActor *p = NULL;
    result = FALSE;
    worldX = I(ctx->posX);
    worldY = I(ctx->posY);
    worldX = WORLD_FROM_REGION_PX(worldX, ctx->regionX);
    worldY = WORLD_FROM_REGION_PX(worldY, ctx->regionY);
    s = ctx->spr;
    Player_OfferEnemyTarget(Q(worldX), Q(worldY));
    i = 0;
    do {
        p = PLAYER_FROM_SLOT_A(i);
        if (gStageData.cheeseTask != NULL) {
            CheeseFollower *cheese = TASK_PAYLOAD(gStageData.cheeseTask);
            if ((cheese->player == p) && (Badnik_IsHitByCheese(s) == 1)) {
                result = TRUE;
            }
        }
        if (!(p->moveState & MOVE_FLAG_DEAD)) {
            if (p->identityBits.inputSource == 1 || p->identityBits.inputSource == 2 || p->identityBits.inputSource == 4) {
                shieldHit = Player_HitboxOverlapsSprite(s, worldX, worldY, 1, p, 1);
                if (shieldHit != 0) {
                    if (!(MOVE_FLAG_TAG_SUMMONED & p->moveState)) {
                        if (((p->moveState & MOVE_FLAG_SPINNING) && (p->starPowerFrames == 0) && (p->hurtGraceFrames == 0))) {
                            contactFlags = Player_GetSpriteHitboxContact(s, worldX, worldY, 1, p, 1, 0);
                            if (p->moveState & MOVE_FLAG_IN_AIR) {
                                Badnik_RepelAirbornePlayerVertically(p, s, contactFlags, worldX, worldY, facingDir);
                                Badnik_RepelAirbornePlayerSideways(p, s, contactFlags, worldX, worldY, facingDir);
                                p->identityBits.animPattern = 0;
                                PlayerState_AssignHandler(p, Player_EnterSpinFall);
                            } else {
                                Badnik_RepelGroundedPlayer(p, s, contactFlags, worldX, worldY, facingDir);
                                Player_EnterRoll(p);
                            }

                            if (p->moveState & MOVE_FLAG_FACING_LEFT) {
                                p->moveState &= ~MOVE_FLAG_FACING_LEFT;
                            } else {
                                p->moveState |= MOVE_FLAG_FACING_LEFT;
                            }
                        } else {
                            if (p->bodyDraw->s.hitboxSlots[1].index != -1) {
                                goto lbl0;
                            } else {
                                continue;
                            }
                        lbl0:
                            goto lbl;
                        }
                    }
                } else if (Player_HitboxOverlapsSprite(s, worldX, worldY, 1, p, 0) != 0) {
                    if (!(p->moveState & MOVE_FLAG_TAG_SUMMONED) && (p->hurtGraceFrames == 0)) {
                        if (p->starPowerFrames == 0) {
                            PlayerActor *players;
                            PlayerActor *innerPartner;
                            u32 *moveState;
                            Player_HurtOnSpriteHitbox(s, worldX, worldY, 0, p);
                            Player_HurtOnSpriteHitbox(s, worldX, worldY, 1, p);
#ifndef NON_MATCHING
                            players = &gPlayers[PLAYER_SLOT_A];
                            {
                                u32 offset = p->identityBits.partnerIndex * sizeof(PlayerActor);
                                moveState = &players->moveState;
                                asm("" ::"r"(moveState));
                                offset += (u32)moveState;
                                if (*(u32 *)offset & MOVE_FLAG_TAG_SUMMONED) {
                                    innerPartner = PLAYER_FROM_SLOT_B(PLAYER_SLOT_B);
                                    Player_HurtOnSpriteHitbox(s, worldX, worldY, 0, innerPartner);
                                    innerPartner = PLAYER_FROM_SLOT_B(PLAYER_SLOT_B);
                                    Player_HurtOnSpriteHitbox(s, worldX, worldY, 1, innerPartner);
                                }
                            }
#else
                            if (gPlayers[p->identityBits.partnerIndex].moveState & MOVE_FLAG_TAG_SUMMONED) {
                                innerPartner = PLAYER_FROM_SLOT_B(PLAYER_SLOT_B);
                                Player_HurtOnSpriteHitbox(s, worldX, worldY, 0, innerPartner);
                                innerPartner = PLAYER_FROM_SLOT_B(PLAYER_SLOT_B);
                                Player_HurtOnSpriteHitbox(s, worldX, worldY, 1, innerPartner);
                            }
#endif
                        } else {
                        lbl:
                            Player_ReboundFromEnemyHit(p);
                            result = TRUE;
                        }
                    }
                } else if (Player_HitboxOverlapsSprite(s, worldX, worldY, 0, p, 1) != 0) {
                    if (!(p->moveState & MOVE_FLAG_TAG_SUMMONED)) {
                        if (p->moveState & MOVE_FLAG_TAG_ACTION_CHARGED) {
                            PlayerTag_AbortCharge(p);
                        }
                        Player_ReboundFromEnemyHit(p);
                        result = TRUE;
                    }
                }
            }
        }
    } while (++i < SOLO_TEAM_SIZE);

    ctx->p = p;

    return result;
}

void Badnik_RepelGroundedPlayer(PlayerActor *p, SpriteInstance *s, u32 collision, s32 x, UNUSED s32 y, s8 dir)
{
    if (0x30000 & collision) {
        p->qWorldY += Q_8_8(collision);
    } else if (0xC0000 & collision) {
        if (dir < 0) {
            if (p->qWorldX < Q(DBOX_EDGE_MIN_X(x, s->hitboxSlots[1].bounds))) {
                p->qWorldX = Q(x - 16);
            } else if (p->qWorldX > Q(x + s->hitboxSlots[1].bounds.xMax)) {
                p->qWorldX = Q(x + 16);
            }
        } else if (p->qWorldX < Q(DBOX_EDGE_MIN_X(x, s->hitboxSlots[1].bounds))) {
            p->qWorldX = Q(x - 16);
        } else if (p->qWorldX > Q(x + s->hitboxSlots[1].bounds.xMax)) {
            p->qWorldX = Q(x + 16);
        }
    }

    if (dir < 0) {
        if (ABS(p->qSpeedAirX) < Q(2)) {
            if (p->qSpeedAirX > 0) {
                p->qSpeedAirX += Q(2);
            } else {
                p->qSpeedAirX -= Q(2);
            }
        }
    } else {
        if (ABS(p->qSpeedAirX) < Q(2)) {
            if (p->qSpeedAirX >= 0) {
                p->qSpeedAirX += Q(2);
            } else {
                p->qSpeedAirX -= Q(2);
            }
        }
    }

    p->qSpeedGround = p->qSpeedAirX;
    p->qSpeedGround *= -1;
}

void Badnik_RepelAirbornePlayerSideways(PlayerActor *p, SpriteInstance *s, s32 collision, s32 x, u32 y, s8 dir)
{
    if (((0x80000 & collision) && (p->qSpeedAirX < 0)) || ((0x40000 & collision) && (p->qSpeedAirY > 0))) {
        p->qWorldY = Q(y - 48);
        p->qSpeedAirY = -Q(3);
        if (dir < 0) {
            if (p->qWorldX < Q(x + s->hitboxSlots[1].bounds.xMin)) {
                p->qWorldX = Q(x - 16);
            } else if (p->qWorldX > Q(x + s->hitboxSlots[1].bounds.xMax)) {
                p->qWorldX = Q(x + 16);
            }
        } else if (p->qWorldX < Q(x + s->hitboxSlots[1].bounds.xMin)) {
            p->qWorldX = Q(x - 16);
        } else if (p->qWorldX > Q(x + s->hitboxSlots[1].bounds.xMax)) {
            p->qWorldX = Q(x + 16);
        }

        if (((dir < 0) && (p->qSpeedAirX < 0)) || ((dir > 0) && (p->qSpeedAirX > 0))) {
            if (dir < 0) {
                p->qSpeedAirX = +Q(3);
            } else {
                p->qSpeedAirX = -Q(3);
            }
        }
    }
}

PlayerActor *Badnik_GetPlayer(u8 pid)
{
    PlayerActor *p = NULL;

    if (pid == PLAYER_SLOT_A) {
        p = PLAYER_FROM_SLOT_A(pid);
    } else {
#ifdef APPLY_ORIGINAL_BUGFIXES
        // TODO: Not sure whether this is the correct assignment to fix this NULLPTR
        p = PLAYER_FROM_SLOT_A(PLAYER_SLOT_A);
#endif
        if (p->identityBits.inputSource == 1) {
            p = &gPlayers[p->identityBits.partnerIndex];
        }
    }
    return p;
}

void Badnik_SnapToFloor(PointS32 *qPos, PointS32 *qLinkedPos, u16 region[2], s8 *lastFloorDist)
{
    s8 floorDist = 0;

    s32 worldX = I(qPos->x);
    s32 worldY = I(qPos->y);

    if (region != NULL) {
        worldX += WORLD_FROM_REGION_PX(0, region[0]);
        worldY += WORLD_FROM_REGION_PX(0, region[1]);
    }

    floorDist = Terrain_MeasureTileDistanceAngle(worldY, worldX, 1, 8, NULL, Terrain_ProbeTileAngleAlongY);
    if ((*lastFloorDist != 1) || (floorDist != -1) || ((s8)Terrain_MeasureTileDistanceAngle(worldY - 1, worldX, 1, 8, NULL, Terrain_ProbeTileAngleAlongY) != 1)) {
        *lastFloorDist = floorDist;
        qPos->y += Q(floorDist);

        if (qLinkedPos != NULL) {
            qLinkedPos->y += Q(floorDist);
        }
    }
}

void Badnik_SnapToCeiling(PointS32 *qPos, PointS32 *qLinkedPos, u16 region[2], s8 *lastCeilDist)
{
    s8 ceilDist = 0;

    s32 worldX = I(qPos->x);
    s32 worldY = I(qPos->y);

    if (region != NULL) {
        worldX += WORLD_FROM_REGION_PX(0, region[0]);
        worldY += WORLD_FROM_REGION_PX(0, region[1]);
    }

    ceilDist = Terrain_MeasureTileDistanceAngle(worldY, worldX, 1, -8, NULL, Terrain_ProbeTileAngleAlongY);
    if ((*lastCeilDist != 1) || (ceilDist != -1) || ((s8)Terrain_MeasureTileDistanceAngle(worldY + 1, worldX, 1, -8, NULL, Terrain_ProbeTileAngleAlongY) != 1)) {
        *lastCeilDist = ceilDist;
        qPos->y -= Q(ceilDist);

        if (qLinkedPos != NULL) {
            qLinkedPos->y -= Q(ceilDist);
        }
    }
}

void BadnikExplosion_Create(s32 qWorldX, s32 qWorldY, u16 regionX, u16 regionY, u8 noReward, PlayerActor *p)
{
    BadnikExplosion *explosion = TASK_PAYLOAD(Tasks_Spawn(BadnikExplosion_TaskAnimate, sizeof(BadnikExplosion), 0x4040U, 0U, BadnikExplosion_OnDestroy));
    explosion->reserved0A = 60;
    explosion->qWorldX = qWorldX;
    explosion->qWorldY = qWorldY;
    explosion->regionX = regionX;
    explosion->regionY = regionY;
    explosion->p = p;
    explosion->noReward = noReward;
    explosion->rewardSpawned = 0;
    BadnikExplosion_InitSprite(explosion);
    if (noReward == 0) {
        m4aSongNumStart(SFX_POOF);
    }
}

void BadnikRingDrop_Create(s32 qWorldX, s32 qWorldY, u16 regionX, u16 regionY, PlayerActor *p)
{
    if (p != 0) {
        BadnikRingDrop *drop = TASK_PAYLOAD(Tasks_Spawn(BadnikRingDrop_TaskSpawn, sizeof(BadnikRingDrop), 0x4040U, 0U, BadnikRingDrop_OnDestroy));
        drop->reserved00 = 0;
        drop->p = p;
        drop->qWorldX = qWorldX;
        drop->qWorldY = qWorldY;
        drop->regionX = regionX;
        drop->regionY = regionY;
    }
}

void BadnikRingDrop_OnDestroy(TaskNode *t) { }

bool32 Badnik_IsInActiveRange(s32 worldX, s32 worldY, s32 spriteX, s32 spriteY)
{
    worldX -= gCameraState.x;
    worldY -= gCameraState.y;

    // TODO: Cam-range macro
    if ((((u32)(worldX + (STAGE_REGION_PX / 2)) > (DISPLAY_WIDTH + 256)) || ((s32)(worldY + (STAGE_REGION_PX / 2)) < 0)
         || (worldY > (DISPLAY_HEIGHT + 128)))
        && (((u32)(spriteX + (STAGE_REGION_PX / 2)) > (DISPLAY_WIDTH + 256)) || ((s32)(spriteY + (STAGE_REGION_PX / 2)) < 0)
            || ((s32)spriteY > (DISPLAY_HEIGHT + 128)))) {
        return FALSE;
    }
    return TRUE;
}

void Badnik_RepelAirbornePlayerVertically(PlayerActor *p, SpriteInstance *s, s32 collision, s32 x, u32 y, s8 dir)
{
    if (((0x10000 & collision) && (p->qSpeedAirY < 0)) || ((0x20000 & collision) && (p->qSpeedAirY > 0))) {
        p->qWorldY = Q(y - 48);
        p->qSpeedAirY = -Q(3);

        if (((dir < 0) && (p->qSpeedAirX < 0)) || ((dir > 0) && (p->qSpeedAirX > 0))) {
            if (dir < 0) {
                p->qSpeedAirX = -Q(3);
            } else {
                p->qSpeedAirX = +Q(3);
            }
        }
    }
}

AnimStepResult BadnikExplosion_UpdateSprite(BadnikExplosion *explosion)
{
    SpriteInstance *s;
    s32 acmdRes;

    s = &explosion->s;
    s->x = WORLD_FROM_REGION_PX(I(explosion->qWorldX), explosion->regionX) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(explosion->qWorldY), explosion->regionY) - gCameraState.y;
    acmdRes = SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
    return acmdRes;
}

void BadnikExplosion_OnDestroy(TaskNode *t)
{
    BadnikExplosion *explosion = TASK_PAYLOAD(t);
    VramHeap_Release(explosion->s.tiles);
}
