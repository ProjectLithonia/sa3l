#include "global.h"
#include "malloc_vram.h"
#include "task.h"
#include "trig.h"
#include "game/game_over.h" // StageAudio_PlaySong
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"
#include "constants/zones.h"

#define PENDULUM_ARM_LEFT         0
#define PENDULUM_ARM_RIGHT        1
#define PENDULUM_ARM_COUNT        2
#define PENDULUM_WEIGHTS_PER_ARM    1
#define PENDULUM_LINKS_PER_ARM 3
#define PENDULUM_REST_DISPLACEMENT     Q(24. / 256.)
#define PENDULUM_MAX_DISPLACEMENT      Q(1.0)
#define PENDULUM_DRIVE_STEP  2

typedef struct {
    s16 dx;
    s16 dy;
    SpriteInstance s;
} PendulumPart;

typedef struct {
    /* 0x000 */ EntitySpawnRef base;
    /* 0x00C */ PendulumPart weightParts[PENDULUM_WEIGHTS_PER_ARM * PENDULUM_ARM_COUNT];
    /* 0x064 */ PendulumPart chainParts[PENDULUM_LINKS_PER_ARM * PENDULUM_ARM_COUNT];
    /* 0x16C */ u16 activeArm;
    /* 0x16E */ s16 qDisplacement[PENDULUM_ARM_COUNT]; // -Q(24./256.) to -Q(1)
    /* 0x172 */ s16 swingDrive[PENDULUM_ARM_COUNT]; // grows/shrinks by 2 if the associated pend is active
    /* 0x178 */ void *tiles;
    /* 0x17C */ s32 worldX;
    /* 0x180 */ s32 worldY;
} PendulumEntity; /* size: 0x184 */

void Pendulum_TaskSwing(void);
void Pendulum_InitSprites(PendulumEntity *);
void Pendulum_OnDestroy(struct TaskNode *);
void Pendulum_DisplayOrDestroy(void);

void Pendulum_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(Pendulum_TaskSwing, sizeof(PendulumEntity), 0x2100, 0, Pendulum_OnDestroy);
    PendulumEntity *pend = TASK_PAYLOAD(t);

    pend->base.regionX = regionX;
    pend->base.regionY = regionY;
    pend->base.placement = me;
    pend->base.savedPlacementX = me->x;
    pend->base.id = id;

    pend->activeArm = PENDULUM_ARM_LEFT;
    pend->qDisplacement[PENDULUM_ARM_LEFT] = -PENDULUM_REST_DISPLACEMENT;
    pend->qDisplacement[PENDULUM_ARM_RIGHT] = +PENDULUM_REST_DISPLACEMENT;
    pend->swingDrive[PENDULUM_ARM_LEFT] = -0xC0;
    pend->swingDrive[PENDULUM_ARM_RIGHT] = 0;

    pend->worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    pend->worldY = WORLD_FROM_REGION_TILE(me->y, regionY);

    MARK_PLACEMENT_SPAWNED(me);

    Pendulum_InitSprites(pend);
}

void Pendulum_TaskSwing(void)
{
    PendulumEntity *pend = TASK_PAYLOAD(gRunningTask);
    PendulumPart *ps;
    s16 ballMoveX[PENDULUM_ARM_COUNT];
    s16 ballMoveY[PENDULUM_ARM_COUNT];
    s16 worldX, worldY;
    s16 i, j;

    if (pend->activeArm == PENDULUM_ARM_LEFT) {
        if (pend->qDisplacement[PENDULUM_ARM_LEFT] <= -PENDULUM_REST_DISPLACEMENT) {
            pend->swingDrive[PENDULUM_ARM_LEFT] += PENDULUM_DRIVE_STEP;
            pend->qDisplacement[PENDULUM_ARM_LEFT] += 1 + (pend->swingDrive[PENDULUM_ARM_LEFT] >> 5);

            if (pend->qDisplacement[PENDULUM_ARM_LEFT] < -Q(1.0)) {
                pend->qDisplacement[PENDULUM_ARM_LEFT] = -Q(1.0);
            }
        } else {
            pend->activeArm = PENDULUM_ARM_RIGHT;
            pend->swingDrive[PENDULUM_ARM_LEFT] = 0;
            pend->swingDrive[PENDULUM_ARM_RIGHT] = 0xC0;
            pend->qDisplacement[PENDULUM_ARM_LEFT] = -PENDULUM_REST_DISPLACEMENT;
            StageAudio_PlaySong(SFX_PENDULUM_HIT);
        }
    } else {
        if (pend->qDisplacement[PENDULUM_ARM_RIGHT] >= +PENDULUM_REST_DISPLACEMENT) {
            pend->swingDrive[PENDULUM_ARM_RIGHT] -= PENDULUM_DRIVE_STEP;
            pend->qDisplacement[PENDULUM_ARM_RIGHT] += (pend->swingDrive[PENDULUM_ARM_RIGHT] >> 5);

            if (pend->qDisplacement[PENDULUM_ARM_RIGHT] > +Q(1.0)) {
                pend->qDisplacement[PENDULUM_ARM_RIGHT] = +Q(1.0);
            }
        } else {
            pend->activeArm = PENDULUM_ARM_LEFT;
            pend->swingDrive[PENDULUM_ARM_LEFT] = -0xC0;
            pend->swingDrive[PENDULUM_ARM_RIGHT] = 0;
            pend->qDisplacement[PENDULUM_ARM_RIGHT] = +PENDULUM_REST_DISPLACEMENT;
            StageAudio_PlaySong(SFX_PENDULUM_HIT);
        }
    }

    for (i = 0; i < PENDULUM_ARM_COUNT; i++) {
        s32 swingPos;
        ps = &pend->weightParts[i];

        ballMoveX[i] = ps->dx;
        ballMoveY[i] = ps->dy;

        ps->dx = (SIN(pend->qDisplacement[i] & TRIG_INDEX_MASK) >> 7);
        ps->dy = (COS(pend->qDisplacement[i] & TRIG_INDEX_MASK) >> 7);

        ballMoveX[i] -= ps->dx;
        ballMoveY[i] -= ps->dy;

        for (j = 0; j < PENDULUM_LINKS_PER_ARM; j++) {
            ps = &pend->chainParts[i * PENDULUM_LINKS_PER_ARM + j];

            ps->dx = ((SIN(pend->qDisplacement[i] & TRIG_INDEX_MASK) >> 9) * (j + 1));
            ps->dy = ((COS(pend->qDisplacement[i] & TRIG_INDEX_MASK) >> 9) * (j + 1));
        }
    }

    worldX = pend->worldX;
    worldY = pend->worldY;

    for (j = 0; j < SOLO_TEAM_SIZE; j++) {
        PlayerActor *p;

        if (j == 0) {
            p = &gPlayers[gStageData.playerIndex];
        } else {
            p = &gPlayers[p->identityBits.partnerIndex];
        }

        if (((p->identityBits.inputSource == 1) || (p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 4)) && !EntitiesManager_IsPlayerIntangible(p)) {
            for (i = 0; i < PENDULUM_ARM_COUNT; i++) {
                u32 mask;
                SpriteInstance *s;
                ps = &pend->weightParts[i];
                s = &ps->s;

                if ((p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s)) {
                    s32 val;
                    p->qWorldX -= Q(ballMoveX[i]);
                    val = p->qWorldY + Q(4);
                    p->qWorldY = val - Q(ballMoveY[i]);
                }

                mask = Player_CollideSolidSprite(s, ps->dx + worldX, ps->dy + worldY, p, 0);
                if (mask & 0x10000) {
                    s16 qDY = Q(mask & 0x00FF);
                    p->qWorldY += qDY;
                }
            }
        }
    }

    Pendulum_DisplayOrDestroy();
}

void Pendulum_InitSprites(PendulumEntity *pend)
{
#ifndef NON_MATCHING
    // TODO: Fake-match (pin anim/sprite constants to match agbcc reload register choices)
    SpriteInstance *s;
    u8 zone = gStageData.zone;
    register u32 anim asm("r9");
    AnimIndex segAnim;
    s16 i;

    if (zone == ZONE_INDEX_5) {
        anim = ANIMATION_PENDULUM_CYBER;
        segAnim = anim;
    } else {
        anim = ANIMATION_PENDULUM;
        segAnim = anim;
    }

    pend->tiles = VramHeap_Acquire(ANIM_TILE_BUDGET_VARIANT(ANIMATION_PENDULUM, 0) + ANIM_TILE_BUDGET_VARIANT(ANIMATION_PENDULUM, 1));

    {
        register u32 zero asm("r4");
        register u32 speed asm("r8");
        register s32 hb asm("r6");
        register u32 flags asm("r5");

        s = &pend->weightParts[PENDULUM_ARM_LEFT].s;
        s->tiles = pend->tiles;
        zero = 0;
        {
            register u32 a0 asm("r3") = anim;
            asm("" : "+r"(a0));
            s->animId = a0;
        }
        {
            register u32 v0 asm("r0") = 0;
            s->variant = v0;
        }
        {
            register u32 o0 asm("r1") = SPRITE_OAM_ORDER_BITS(24);
            s->oamOrderBits = o0;
        }
        s->scriptPos = zero;
        s->qFrameTimer = zero;
        s->lastVariantId = -1;
        {
            register u32 speedConst asm("r3") = SPRITE_PLAYBACK_RATE(1.0);
            asm("" : "+r"(speedConst));
            speed = speedConst;
        }
        {
            register u32 animSpeedReg asm("r0") = speed;
            asm("" : "+r"(animSpeedReg));
            s->playbackRate = animSpeedReg;
        }
        {
            register u32 z1 asm("r1") = 0;
            s->paletteSlot = z1;
        }
        hb = HITBOX_SLOT_EMPTY;
        s->hitboxSlots[0].index = hb;
        flags = FRAME_BIT_FIELD(PRIORITY, 1);
        s->frameFlags = flags;
        SpriteAnim_Step(s);

        asm("");

        s = &pend->weightParts[PENDULUM_ARM_RIGHT].s;
        s->tiles = pend->tiles;
        {
            register u32 a1 asm("r0") = anim;
            asm("" : "+r"(a1));
            s->animId = a1;
        }
        {
            register u32 z2 asm("r1") = 0;
            s->variant = z2;
            {
                register u32 o1 asm("r3") = SPRITE_OAM_ORDER_BITS(24);
                s->oamOrderBits = o1;
            }
            s->scriptPos = zero;
            s->qFrameTimer = zero;
            s->lastVariantId = -1;
            {
                register u32 animSpeedRegB asm("r0") = speed;
                asm("" : "+r"(animSpeedRegB));
                s->playbackRate = animSpeedRegB;
            }
            s->paletteSlot = z2;
        }
        s->hitboxSlots[0].index = hb;
        s->frameFlags = flags;
        SpriteAnim_Step(s);
    }

    i = 0;
    {
        register u32 n asm("r1") = ANIM_TILE_BUDGET_VARIANT(ANIMATION_PENDULUM, 0);
        register u32 offset asm("r6");
        register u32 pal asm("r8");
        s16 zero;
        asm("" : "+r"(n));
        offset = n << 5;
        {
            register u32 pz asm("r3") = 0;
            asm("" : "+r"(pz));
            pal = pz;
        }
        zero = 0;
        do {
            s = &pend->chainParts[i].s;
            s->tiles = pend->tiles + offset;
            s->animId = segAnim;
            {
                register u32 v1 asm("r1") = 1;
                s->variant = v1;
            }
            s->oamOrderBits = SPRITE_OAM_ORDER_BITS(25);
            s->scriptPos = zero;
            s->qFrameTimer = zero;
            s->lastVariantId = -1;
            s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
            {
                register u32 p3 asm("r3") = pal;
                asm("" : "+r"(p3));
                s->paletteSlot = p3;
            }
            s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
            s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
            SpriteAnim_Step(s);
        } while (++i <= (s16)ARRAY_COUNT(pend->chainParts) - 1);
    }
#else
    SpriteInstance *s;
    u8 zone = gStageData.zone;
    AnimIndex anim;
    s16 i;
    u32 offset;

    if (zone == ZONE_INDEX_5) {
        anim = ANIMATION_PENDULUM_CYBER;
    } else {
        anim = ANIMATION_PENDULUM;
    }

    /* ANIMATION_PENDULUM and ANIMATION_PENDULUM_CYBER share the same 25+1 tile allocation */
    pend->tiles = VramHeap_Acquire(ANIM_TILE_BUDGET_VARIANT(ANIMATION_PENDULUM, 0) + ANIM_TILE_BUDGET_VARIANT(ANIMATION_PENDULUM, 1));

    s = &pend->weightParts[PENDULUM_ARM_LEFT].s;
    s->tiles = pend->tiles;
    s->animId = anim;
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

    s = &pend->weightParts[PENDULUM_ARM_RIGHT].s;
    s->tiles = pend->tiles;
    s->animId = anim;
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

    i = 0;
    offset = ANIM_TILE_BUDGET_VARIANT(ANIMATION_PENDULUM, 0) << 5;
    for (; i < (s16)ARRAY_COUNT(pend->chainParts); i++) {
        s = &pend->chainParts[i].s;
        s->tiles = pend->tiles + offset;
        s->animId = anim;
        s->variant = 1;
        s->oamOrderBits = SPRITE_OAM_ORDER_BITS(25);
        s->scriptPos = 0;
        s->qFrameTimer = 0;
        s->lastVariantId = -1;
        s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
        s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
        SpriteAnim_Step(s);
    }
#endif
}

void Pendulum_DisplayOrDestroy(void)
{
    s16 visibilityMask = 0;
    s16 i, j;

    PendulumEntity *pend = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = pend->base.placement;
    PendulumPart *ps;
    SpriteInstance *s, *s2;
    s16 worldX, worldY;

    worldX = pend->worldX;
    worldY = pend->worldY;

    ps = &pend->weightParts[PENDULUM_ARM_LEFT];
    s = &ps->s;
    s->x = (ps->dx + worldX) - gCameraState.x;
    s->y = (ps->dy + worldY) - gCameraState.y;

    ps = &pend->weightParts[PENDULUM_ARM_RIGHT];
    s2 = &ps->s;
    s2->x = (ps->dx + worldX) - gCameraState.x;
    s2->y = (ps->dy + worldY) - gCameraState.y;

    if (EntitiesManager_IsWorldPosInRange(worldX, worldY) == TRUE) {
        visibilityMask = 1;
    }

    if (EntitiesManager_IsScreenPosInWideMargin(s->x, s->y) == TRUE) {
        visibilityMask |= 2;
    }

    if (EntitiesManager_IsScreenPosInWideMargin(s2->x, s2->y) == TRUE) {
        visibilityMask |= 4;
    }

    if (visibilityMask == 0) {
        for (i = 0; i < PENDULUM_ARM_COUNT; i++) {
            PlayerActor *p;
            ps = &pend->weightParts[i];

            for (j = 0; j < SOLO_TEAM_SIZE; j++) {
                if (j != 0) {
                    p = &gPlayers[p->identityBits.partnerIndex];
                } else {
                    p = &gPlayers[gStageData.playerIndex];
                }

                // TODO/HACK: What is this cast!?
                PlayerCollision_DetachFromSprite((SpriteInstance *)ps, p);
            }
        }

        MARK_PLACEMENT_PENDING(me, pend->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    }

    if (visibilityMask & 2) {
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }

    if (visibilityMask & 4) {
        SpriteAnim_Step(s2);
        SpriteDraw_Emit(s2);
    }

    for (j = 0; j < (PENDULUM_LINKS_PER_ARM * PENDULUM_ARM_COUNT); j++) {
        ps = &pend->chainParts[j];
        s2 = &ps->s;
        s2->x = (worldX + ps->dx) - gCameraState.x;
        s2->y = (worldY + ps->dy) - gCameraState.y;

        if (EntitiesManager_IsScreenPosInWideMargin(s2->x, s2->y) == TRUE) {
            SpriteAnim_Step(s2);
            SpriteDraw_Emit(s2);
        }
    }
}

void Pendulum_OnDestroy(struct TaskNode *t)
{
    PendulumEntity *pend = TASK_PAYLOAD(t);
    VramHeap_Release(pend->tiles);
}