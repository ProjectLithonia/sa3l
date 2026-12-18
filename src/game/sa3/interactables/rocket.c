#include "global.h"
#include "core.h"
#include "sprite.h"
#include "trig.h"
#include "malloc_vram.h"
#include "lib/m4a/m4a.h"
#include "game/game_over.h"
#include "game/shared/entities_manager.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/parameters/interactables.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"
#include "constants/zones.h"

typedef struct {
    /* 0x00 */ EntitySpawnRefRocket base;
    /* 0x0C */ u16 explosionTimer;
    /* 0x10 */ s32 qWorldX;
    /* 0x14 */ s32 qWorldY;
    /* 0x18 */ s16 worldX;
    /* 0x1A */ s16 worldY;
    /* 0x1C */ s32 qTop;
    /* 0x20 */ PointS16 qSparkVel[16];
    /* 0x60 */ PointS32 qSparkPos[16];
    /* 0xE0 */ PlayerActor *riders[SOLO_TEAM_SIZE];
    /* 0xE8 */ SpriteInstance sprites[4];
} RocketEntity; /* 0x188 */

enum {
    STAR_FIELD_OFFSET_X = 0,
    STAR_FIELD_OFFSET_Y = 1,
    STAR_FIELD_VEL_X = 2,
    STAR_FIELD_VEL_Y = 3,

    STAR_FIELD_COUNT
} EStarParticle;

typedef enum {
    STAR_TILE_COL_VARIANT = 0,
    STAR_TILE_COL_SIZE = 1,

    STAR_TILE_COLUMN_COUNT
} StarTileColumn;

void Rocket_TaskAwaitRiders(void);
void Rocket_TaskAscend(void);
void Rocket_TaskBurstStars(void);
void Rocket_OnDestroy(struct TaskNode *t);
void Rocket_UpdateStarParticles(RocketEntity *rocket);
void Rocket_DisplayRocket(RocketEntity *rocket);

void Rocket_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    // TODO(Jace): Maybe this can be matched as struct arrays, but I wasn't successful with that.
    u8 tileInfo[4][STAR_TILE_COLUMN_COUNT] = { { 0, ANIM_TILE_BUDGET_VARIANT(ANIMATION_ROCKET, 0) },
                                   { 1, ANIM_TILE_BUDGET_VARIANT(ANIMATION_ROCKET, 1) },
                                   { 2, ANIM_TILE_BUDGET_VARIANT(ANIMATION_ROCKET, 2) },
                                   { 3, ANIM_TILE_BUDGET_VARIANT(ANIMATION_ROCKET, 3) } };
    s16 qStar[16][STAR_FIELD_COUNT] = {
        // STAR_FIELD_OFFSET_X, STAR_FIELD_OFFSET_Y, STAR_FIELD_VEL_X, STAR_FIELD_VEL_Y
        { +Q(2.00), +Q(16.0), +Q(1.000), -Q(1.750) }, //
        { +Q(4.00), +Q(4.00), -Q(1.125), +Q(2.000) }, //
        { +Q(10.0), +Q(10.0), +Q(1.250), +Q(1.750) }, //
        { -Q(14.0), -Q(8.00), -Q(1.375), -Q(2.000) }, //
        { -Q(8.00), -Q(0.00), +Q(1.500), -Q(1.750) }, //
        { -Q(6.00), -Q(18.0), -Q(1.625), +Q(1.500) }, //
        { -Q(0.00), -Q(10.0), +Q(1.750), +Q(2.000) }, //
        { -Q(2.00), -Q(8.00), -Q(1.875), -Q(2.000) }, //
        { -Q(10.0), -Q(12.0), +Q(2.000), -Q(1.750) }, //
        { +Q(12.0), -Q(0.00), -Q(2.125), +Q(2.000) }, //
        { +Q(16.0), +Q(8.00), +Q(2.250), +Q(2.000) }, //
        { +Q(18.0), +Q(6.00), -Q(2.375), -Q(1.750) }, //
        { -Q(4.00), -Q(4.00), +Q(2.500), -Q(2.250) }, //
        { -Q(8.00), -Q(10.0), -Q(2.625), +Q(2.250) }, //
        { -Q(12.0), -Q(16.0), +Q(2.750), +Q(1.750) }, //
        { -Q(10.0), -Q(18.0), -Q(2.875), -Q(2.6875) }, //
    };
    struct TaskNode *t = Tasks_Spawn(Rocket_TaskAwaitRiders, sizeof(RocketEntity), 0x2100, 0, Rocket_OnDestroy);
    RocketEntity *rocket = TASK_PAYLOAD(t);
    PlayerActor *p;
    void *tiles;
    u8 i;

    rocket->base.regionX = regionX;
    rocket->base.regionY = regionY;
    rocket->base.placement = me;
    rocket->base.savedPlacementX = me->x;
    rocket->base.id = id;

    rocket->worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    rocket->worldY = WORLD_FROM_REGION_TILE(me->y, regionY);
    rocket->qWorldX = Q(rocket->worldX);
    rocket->qWorldY = Q(rocket->worldY);
    rocket->riders[PLAYER_SLOT_A] = p = PLAYER_FROM_SLOT_A(PLAYER_SLOT_A);
    rocket->riders[PLAYER_SLOT_B] = PLAYER_FROM_SLOT_A(PLAYER_SLOT_B);

    rocket->base.riderFlags = 0;
    rocket->qTop = rocket->qWorldY + Q(me->params.signedParams[1] * TILE_WIDTH);

    for (i = 0; i < ARRAY_COUNT(qStar); i++) {
        rocket->qSparkPos[i].x = qStar[i][STAR_FIELD_OFFSET_X] + rocket->qWorldX;
        rocket->qSparkPos[i].y = qStar[i][STAR_FIELD_OFFSET_Y] + rocket->qTop;
        rocket->qSparkVel[i].x = qStar[i][STAR_FIELD_VEL_X] >> 1;
        rocket->qSparkVel[i].y = qStar[i][STAR_FIELD_VEL_Y] >> 1;
    }

    MARK_PLACEMENT_SPAWNED(me);

    tiles = VramHeap_Acquire(tileInfo[0][STAR_TILE_COL_SIZE]);

    for (i = 0; i < 4; i++) {
        SpriteInstance *s = &rocket->sprites[i];

        s->tiles = tiles;
        s->animId = ANIMATION_ROCKET;
        s->variant = tileInfo[i][STAR_TILE_COL_VARIANT];

        s->oamOrderBits = (i == 0) ? (FRAME_BIT_FIELD(X_FLIP, 1) | FRAME_BIT_FIELD(MOSAIC, 1)) : FRAME_BIT_MASK_MOSAIC;
        s->scriptPos = 0;
        s->qFrameTimer = Q(0);
        s->lastVariantId = -1;
        s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
        s->paletteSlot = 0;
        s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;

        if (i == 0) {
            s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
        } else {
            s->frameFlags = 0;
        }

        if (i != 0) {
            tiles += tileInfo[i][STAR_TILE_COL_SIZE] * TILE_SIZE_4BPP;
        } else {
            SpriteAnim_Step(s);
        }
    }
}

void Rocket_TaskAwaitRiders(void)
{
    RocketEntity *rocket = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = rocket->base.placement;
    PlayerActor *p;
    SpriteInstance *s = &rocket->sprites[0];
    s32 worldPos = *(s32 *)&rocket->worldX;
    u8 i;

    rocket->base.riderFlags = 0;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = rocket->riders[i];

        if (!(p->moveState & (MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_DEAD)) && (p->stateFn != PlayerTag_StateKnucklesSpinCharge)
            && (p->moveState & MOVE_FLAG_IN_AIR)) {
            if (Player_HitboxOverlapsSprite(s, (s16)worldPos, (s16)(worldPos >> 16), 0, p, 0)) {
                PlayerTag_AbortCharge(p);
                PlayerGimmick_GrabRocketHandle(p);
                p->moveState |= MOVE_FLAG_ON_ENTITY;
                p->touchedSprite = s;
                rocket->base.riderFlags |= (1 << (i * 2));
            }
        }
    }

    if (rocket->base.riderFlags) {
        StageAudio_PlaySong(SFX_ROCKET_ACCELERATING);
        gRunningTask->entryFn = Rocket_TaskAscend;
    }

    if (!EntitiesManager_IsWorldOrScreenPtActive((s16)worldPos, (s16)(worldPos >> 16), (s16)worldPos - gCameraState.x, (s16)(worldPos >> 16) - gCameraState.y)) {
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            p = rocket->riders[i];

            if ((rocket->base.riderFlags >> (i * 2)) & 1) {
                PlayerGimmick_StartSpringRise(p);

                p->moveState &= ~MOVE_FLAG_OBJECT_CONTROLLED;
                p->qSpeedAirY = -Q(4);
                p->qSpeedAirX = Q(0);
            }
        }

        MARK_PLACEMENT_PENDING(me, rocket->base.savedPlacementX);
        StageAudio_StopSong(SFX_ROCKET_ACCELERATING);
        Tasks_Kill(gRunningTask);
    } else {
        Rocket_DisplayRocket(rocket);
    }
}

void Rocket_TaskAscend(void)
{
    RocketEntity *rocket = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = rocket->base.placement;
    SpriteInstance *s = &rocket->sprites[0];
    s32 qWorldX = rocket->qWorldX;
    s32 qWorldY = rocket->qWorldY;
    s32 worldPos = *(s32 *)&rocket->worldX;
    u8 i;
    PlayerActor *p;

    qWorldY -= Q(6);
    rocket->qWorldX = qWorldX;
    rocket->qWorldY = qWorldY;

#ifndef NON_MATCHING // TODO: Fake-match
    {
        register u32 keep_r4 asm("r4");
        asm("" : "=r"(keep_r4));
        i = 0;
        asm("" :: "r"(keep_r4));
    }
    for (; i < SOLO_TEAM_SIZE; i++) {
#else
    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
#endif
        s32 mask;
        p = rocket->riders[i];

        if (p->moveState & (MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_DEAD)) {
            rocket->base.riderFlags = (rocket->base.riderFlags & ~(1 << (i * 2))) | (2 << (i * 2));
        }

        mask = rocket->base.riderFlags & (3 << (i * 2));
        if (mask == 0) {
            u32 moveState = p->moveState;
            if (moveState & (MOVE_FLAG_TAG_SUMMONED | MOVE_FLAG_DEAD)) {
                continue;
            }
            if (!(moveState & MOVE_FLAG_IN_AIR)) {
                continue;
            }
            if (p->qSpeedAirY <= 0) {
                continue;
            }
            if (Player_HitboxOverlapsSprite(s, I(qWorldX), I(qWorldY), 0, p, mask)) {
                PlayerTag_AbortCharge(p);
                PlayerGimmick_GrabRocketHandle(p);
                p->moveState |= MOVE_FLAG_ON_ENTITY;
                p->touchedSprite = s;
                rocket->base.riderFlags |= (1 << (i * 2));
            }
        } else {
            s32 bit = (1 << (i * 2));
            if (mask == (rocket->base.riderFlags & bit)) {
                p->qWorldY -= Q(6);
                if (!(p->moveState & MOVE_FLAG_ON_ENTITY) || (p->touchedSprite != s)) {
                    rocket->base.riderFlags = (rocket->base.riderFlags & ~bit) | (2 << (i * 2));
                }

                if ((p->stateFn == PlayerState_GoalVictoryPose) || (p->stateFn != PlayerState_HeldByObject)) {
                    p->moveState &= ~(MOVE_FLAG_OBJECT_CONTROLLED | MOVE_FLAG_ON_ENTITY);
                    p->touchedSprite = NULL;
                    rocket->base.riderFlags = (rocket->base.riderFlags & ~(1 << (i * 2))) | (2 << (i * 2));
                } else if (p->newKeys & gStageData.padLayout.keyJump) {
                    rocket->base.riderFlags = (rocket->base.riderFlags & ~(1 << (i * 2))) | (2 << (i * 2));
                    p->moveState &= ~(MOVE_FLAG_OBJECT_CONTROLLED | MOVE_FLAG_ON_ENTITY | MOVE_FLAG_NO_AIR_CONTROL);
                    p->touchedSprite = NULL;
                    p->qSpeedAirY = 0;
#ifndef NON_MATCHING // TODO: Fake-match
                    asm("" ::: "r0");
#endif
                    p->qSpeedAirX = 0;

                    if (p->teamAbilities & 0x40) {
                        PlayerState_AssignHandler(p, Player_EnterSpinJump);
                    } else {
                        PlayerState_AssignHandler(p, Player_EnterUncurledJump);
                    }
                } else {
                    p->qWorldY = rocket->qWorldY + Q(39);
                    if (!(p->moveState & MOVE_FLAG_FACING_LEFT)) {
                        p->qWorldX = rocket->qWorldX - Q(4);
                    } else {
                        p->qWorldX = rocket->qWorldX + Q(4);
                    }
                }
            }
        }

#ifndef NON_MATCHING // TODO: Fake-match
        asm("" :: "r"(qWorldX), "r"(qWorldY));
        asm("" :: "r"(qWorldX), "r"(qWorldY));
        asm("" :: "r"(qWorldX), "r"(qWorldY));
        asm("" :: "r"(qWorldX), "r"(qWorldY));
        asm("" :: "r"(qWorldX), "r"(qWorldY));
        asm("" :: "r"(qWorldX), "r"(qWorldY));
        asm("" :: "r"(qWorldX), "r"(qWorldY));
        asm("" :: "r"(qWorldX), "r"(qWorldY));
        asm("" :: "r"(qWorldX));
        asm("" :: "r"(qWorldX));
#endif
    }

    {
        s32 qTop = rocket->qTop;
        s32 worldX = worldPos << 16;
        s32 worldY = worldPos >> 16;

        if (qWorldY < qTop) {
            for (i = 0; i < SOLO_TEAM_SIZE; i++) {
                p = rocket->riders[i];
                if ((rocket->base.riderFlags >> (i * 2)) & 1) {
                    PlayerGimmick_StartSpringRise(p);
                    p->moveState &= ~MOVE_FLAG_OBJECT_CONTROLLED;
                    p->moveState &= ~MOVE_FLAG_ON_ENTITY;
                    p->touchedSprite = NULL;
                    p->qSpeedAirY = -Q(4);
                    p->qSpeedAirX = 0;
                }
            }

            rocket->explosionTimer = DURATION_FRAMES(0, 1.5);
            gRunningTask->entryFn = Rocket_TaskBurstStars;
            StageAudio_StopSong(SFX_ROCKET_ACCELERATING);
            StageAudio_PlaySong(SFX_ROCKET_EXPLODING);
        }

        if (!EntitiesManager_IsWorldOrScreenPtActive(worldX >> 16, (s16)worldY, I(qWorldX) - gCameraState.x, I(qWorldY) - gCameraState.y)) {
            for (i = 0; i < SOLO_TEAM_SIZE; i++) {
                p = rocket->riders[i];
                if ((rocket->base.riderFlags >> (i * 2)) & 1) {
                    PlayerGimmick_StartSpringRise(p);
                    p->moveState &= ~MOVE_FLAG_OBJECT_CONTROLLED;
                    p->moveState &= ~MOVE_FLAG_ON_ENTITY;
                    p->touchedSprite = NULL;
                    p->qSpeedAirY = -Q(4);
                    p->qSpeedAirX = 0;
                }
            }

            MARK_PLACEMENT_PENDING(me, rocket->base.savedPlacementX);
            Tasks_Kill(gRunningTask);
            StageAudio_StopSong(SFX_ROCKET_ACCELERATING);
        } else {
            Rocket_DisplayRocket(rocket);
        }
    }
}

void Rocket_TaskBurstStars(void)
{
    RocketEntity *rocket = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = rocket->base.placement;
    u8 arr[0x10] = { 1, 2, 3, 1, 2, 3, 1, 2, 3, 1, 2, 3, 1, 2, 3, 1 };
    u8 i;
    PointS32 *qPoint;

    if (--rocket->explosionTimer == 0) {
        MARK_PLACEMENT_PENDING(me, rocket->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    } else {
        Rocket_UpdateStarParticles(rocket);

        if ((rocket->explosionTimer < DURATION_FRAMES(0, 0.5)) && (rocket->explosionTimer & 0x2)) {
            return;
        }

        SpriteAnim_Step(&rocket->sprites[1]);
        SpriteAnim_Step(&rocket->sprites[2]);
        SpriteAnim_Step(&rocket->sprites[3]);

        for (i = 0, qPoint = &rocket->qSparkPos[0]; i < (s32)ARRAY_COUNT(arr); i++) {
            SpriteInstance *s = &rocket->sprites[arr[i]];
            s->x = I(qPoint->x) - gCameraState.x;
            s->y = I(qPoint->y) - gCameraState.y;
            qPoint++;
            SpriteDraw_Emit(s);
        }
    }
}

void Rocket_UpdateStarParticles(RocketEntity *rocket)
{
    PointS32 *qStarPoint = &rocket->qSparkPos[0];
    PointS16 *qStarSpeeds = &rocket->qSparkVel[0];
    u8 i;

    if (rocket->explosionTimer >= 26) {
        s16 theta = rocket->explosionTimer - 26;

        s16 v = Q(0.25) - (COS_AS_Q8(theta * 4) >> 2);
        v = Q(0.25) - (COS_AS_Q8(v * 4) >> 2);
        v = Q(0.25) - (COS_AS_Q8(v * 4) >> 2);
        v = Q(0.375) - (((COS(v * 4)) * 3) >> 9);

        if (v < 10) {
            v = 10;
        }

        for (i = 0; i < 16; i++) {
            qStarSpeeds->y += Q(16. / 256.);
            qStarPoint->x += (qStarSpeeds->x * v) >> 5;
            qStarPoint->y += (qStarSpeeds->y * v) >> 5;
            qStarPoint++;
            qStarSpeeds++;
        }
    } else {
        for (i = 0; i < 16; i++) {
            qStarSpeeds->y += Q(32. / 256.);
            qStarPoint->x += qStarSpeeds->x;
            qStarPoint->y += qStarSpeeds->y;
            qStarPoint++;
            qStarSpeeds++;
        }
    }
}

void Rocket_DisplayRocket(RocketEntity *rocket)
{
    SpriteInstance *s = &rocket->sprites[0];
    s->x = I(rocket->qWorldX) - gCameraState.x;
    s->y = I(rocket->qWorldY) - gCameraState.y;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void Rocket_OnDestroy(struct TaskNode *t)
{
    RocketEntity *rocket = TASK_PAYLOAD(t);
    VramHeap_Release(rocket->sprites[0].tiles);
}
