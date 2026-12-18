#include <string.h>
#include "global.h"
#include "trig.h"
#include "malloc_vram.h"
#include "game/game_over.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/shared/stage/terrain_collision.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ SpriteInstance debrisSprite;
    /* 0x5C */ s16 worldX;
    /* 0x5E */ s16 worldY;
    /* 0x60 */ s32 qWorldX;
    /* 0x64 */ s32 qWorldY;
    /* 0x68 */ s32 qRollSpeed; // speed?
    /* 0x6C */ s32 qVelX;
    /* 0x70 */ s32 qVelY;
    /* 0x74 */ void *tiles;
    /* 0x78 */ s16 cyclePhase;
    /* 0x7A */ u8 state;
    /* 0x7B */ u8 surfaceAngle;
    /* 0x7C */ u8 debrisFrame;
    /* 0x7D */ s8 debrisMotion[4][4];
} BoulderEntity;

void Boulder_TaskRoll(void);
void Boulder_StepState(void);
void Boulder_ProbeTerrain(void);
void Boulder_UpdateVelocity(void);
void Boulder_InitSprite(BoulderEntity *);
void Boulder_InitDebrisSprites(BoulderEntity *);
void Boulder_DisplayOrDestroy(void);
void Boulder_OnDestroy(struct TaskNode *);

void Boulder_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(Boulder_TaskRoll, sizeof(BoulderEntity), 0x2100, 0, Boulder_OnDestroy);
    BoulderEntity *boulder = TASK_PAYLOAD(t);
    SpriteInstance *s;

    boulder->base.regionX = regionX;
    boulder->base.regionY = regionY;
    boulder->base.placement = me;
    boulder->base.savedPlacementX = me->x;
    boulder->base.id = id;

    boulder->worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    boulder->worldY = WORLD_FROM_REGION_TILE(me->y, regionY);
    boulder->qWorldX = Q(boulder->worldX);
    boulder->qWorldY = Q(boulder->worldY);
    boulder->qRollSpeed = 0;
    boulder->qVelX = 0;
    boulder->qVelY = 0;
    boulder->cyclePhase = 0;
    boulder->state = 0;
    boulder->surfaceAngle = 0;
    boulder->tiles = NULL;

    s = &boulder->s;
    s->x = boulder->worldX - gCameraState.x;
    s->y = boulder->worldY - gCameraState.y;

    MARK_PLACEMENT_SPAWNED(me);

    Boulder_InitSprite(boulder);
}

void Boulder_TaskRoll(void)
{
    BoulderEntity *boulder = TASK_PAYLOAD(gRunningTask);
    PlayerActor *p;
    SpriteInstance *s;
    s16 i;
    u32 res;

    boulder->cyclePhase = (gStageData.timer % 64u);

    // TODO: Solve this condition more sensibly!
    if (((*(u32 *)&boulder->cyclePhase) & 0x00FFFFFF) == 0) {
        boulder->qRollSpeed = 0;
        boulder->qVelX = 0;
        boulder->qVelY = 0;
        boulder->state = 1;

        s = &boulder->s;

        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            p = PLAYER_FROM_SLOT_A(i);

            res = Player_GetSpriteHitboxContact(s, I(boulder->qWorldX), I(boulder->qWorldY), 0, p, 0, 0);
            if (res) {
                if (!(p->moveState & (MOVE_FLAG_TAG_SUMMONED))) {
                    PlayerDeath_ApplyDeathState(p);
                }
            }
        }
    }

    if (boulder->state == 1 || boulder->state == 2 || boulder->state == 3) {
        s = &boulder->s;

        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            p = PLAYER_FROM_SLOT_A(i);

            if (!EntitiesManager_IsPlayerOutOfLocalPlay(p)) {
                s32 res = Player_GetSpriteHitboxContact(s, I(boulder->qWorldX), I(boulder->qWorldY), 0, p, 0, 0);

                if (res) {
                    if (res & 0x10000) {
                        p->qWorldY += Q_8_8(res);
                    } else {
                        p->qWorldX += Q_8_8((s16)res >> 8);
                    }

                    if ((p->identityBits.animState == PAS_KNUCKLES_WALL_GRAB) || (p->identityBits.animState == PAS_KNUCKLES_WALL_CLIMB) || (p->identityBits.animState == PAS_KNUCKLES_WALL_SPIN_DASH)
                        || (p->identityBits.animState == PAS_KNUCKLES_WALL_CLIMB_OVER)) {
                        Player_SetStandingHitbox(p);
                        p->identityBits.animState = PAS_FALL;

                        Player_EnterFall(p);
                    }

                    res = Terrain_ScanSurfaceDistance(I(boulder->qWorldY), I(boulder->qWorldX), 1, 8, NULL, Terrain_ProbeTileAngleAlongY);

                    if (res < 0) {
                        p->qWorldY += Q_8_8((s16)res >> 8);
                    }

                    Player_TakeDamage(p);
                }
            }
        }
    }

    Boulder_StepState();
    Boulder_DisplayOrDestroy();
}

void Boulder_StepState(void)
{
    BoulderEntity *boulder = TASK_PAYLOAD(gRunningTask);

    switch (boulder->state) {
        case 0: {
            StageAudio_StopSong(SFX_BOULDER);
            Boulder_InitSprite(boulder);
        } break;

        case 1:
        case 2:
        case 3: {
            Boulder_ProbeTerrain();
            Boulder_UpdateVelocity();
        } break;

        case 4: {
            boulder->qRollSpeed = 0;
            boulder->qVelX = 0;
            boulder->qVelY = 0;
            boulder->surfaceAngle = 0;

            if (boulder->debrisFrame & 0x20) {
                boulder->state = 5;
            }
        } break;

        case 5: {
            boulder->qWorldX = Q(boulder->worldX);
            boulder->qWorldY = Q(boulder->worldY);
            boulder->qRollSpeed = 0;
            boulder->qVelX = 0;
            boulder->qVelY = 0;
            boulder->state = 0;
            boulder->surfaceAngle = 0;
        } break;
    }

    boulder->qWorldX += boulder->qVelX;
    boulder->qWorldY += boulder->qVelY;
}

// TODO: Fix register fakematch
void Boulder_ProbeTerrain(void)
{
    BoulderEntity *boulder = TASK_PAYLOAD(gRunningTask);
    u8 savedAngle = boulder->surfaceAngle;
#ifndef NON_MATCHING
    register u32 rotatedAngle asm("r1");
#else
    u32 rotatedAngle;
#endif
    u8 probeAngle[4];
    s32 snapLimit;
    u32 theta;
    s32 sinVal, cosVal;
    s32 res;

    probeAngle[0] = savedAngle;

    theta = (savedAngle * 4);
    sinVal = (SIN(theta) * 5) >> 4;
    cosVal = (COS(theta) * 5) >> 4;

    rotatedAngle = (u8)(savedAngle + 0x20);
    probeAngle[0] = rotatedAngle;

    // TODO/BUG: Is it a bug that this value is only used by case 0's comparison?
    snapLimit = 8;

    if (boulder->state == 1) {
        snapLimit = 4;
    }

    switch (probeAngle[0] >> 6) {
        case 0: {
            res = Terrain_ScanSurfaceDistance(I(boulder->qWorldY + cosVal), I(boulder->qWorldX), 1, +8, probeAngle, Terrain_ProbeTileAngleAlongY);
            if (res < snapLimit) {
                boulder->qWorldY += Q(res);

                if (!BIT_EXTRACT(probeAngle[0], 0)) {
                    boulder->surfaceAngle = probeAngle[0];
                }
            }
        } break;

        case 1: {
            res = Terrain_ScanSurfaceDistance(I(boulder->qWorldX + sinVal), I(boulder->qWorldY + cosVal), 1, -8, probeAngle, Terrain_ProbeTileAngleAlongX);
            if (res < 4) {
                boulder->qWorldX -= Q(res);

                if (!BIT_EXTRACT(probeAngle[0], 0)) {
                    boulder->surfaceAngle = probeAngle[0];
                }
            }

        } break;

        case 2: {
            res = Terrain_ScanSurfaceDistance(I(boulder->qWorldY + cosVal), I(boulder->qWorldX + sinVal), 1, -8, probeAngle, Terrain_ProbeTileAngleAlongY);
            if (res < 4) {
                boulder->qWorldY -= Q(res);

                if (!BIT_EXTRACT(probeAngle[0], 0)) {
                    boulder->surfaceAngle = probeAngle[0];
                }
            }
        } break;

        case 3: {
            res = Terrain_ScanSurfaceDistance(I(boulder->qWorldX + sinVal), I(boulder->qWorldY + cosVal), 1, +8, probeAngle, Terrain_ProbeTileAngleAlongX);
            if (res < 4) {
                boulder->qWorldX += Q(res);

                if (!BIT_EXTRACT(probeAngle[0], 0)) {
                    boulder->surfaceAngle = probeAngle[0];
                }
            }
        } break;
    }

    if (boulder->state == 2) {

        s32 resN = Terrain_ScanSurfaceDistance(I(boulder->qWorldX - cosVal), I(boulder->qWorldY), 1, -8, probeAngle, Terrain_ProbeTileAngleAlongX);
        s32 resP = Terrain_ScanSurfaceDistance(I(boulder->qWorldX + cosVal), I(boulder->qWorldY), 1, +8, probeAngle, Terrain_ProbeTileAngleAlongX);

        if (resN < 0 || resP < 0) {
            boulder->state = 4;
            boulder->qRollSpeed = 0;
            boulder->qVelX = 0;
            boulder->qVelY = 0;

            Boulder_InitDebrisSprites(boulder);
            StageAudio_PlaySong(SFX_BOULDER);
        }

        if (res > 16) {
            boulder->state = 3;
        }
    } else if (boulder->state == 3 || boulder->state == 1) {
        if (res <= 0) {
            if (boulder->state == 1) {
                boulder->state = 2;
                boulder->qRollSpeed = 0;
                boulder->qVelX = 0;
                boulder->qVelY = 0;
            } else {
                boulder->state = 4;
                boulder->qRollSpeed = 0;
                boulder->qVelX = 0;
                boulder->qVelY = 0;

                Boulder_InitDebrisSprites(boulder);
                StageAudio_PlaySong(SFX_BOULDER);
            }
        }
    }

    if (!EntitiesManager_IsWorldPosInRange(I(boulder->qWorldX), I(boulder->qWorldY))) {
        boulder->state = 5;
        StageAudio_StopSong(SFX_BOULDER);
    }
}

void Boulder_UpdateVelocity(void)
{
    BoulderEntity *boulder = TASK_PAYLOAD(gRunningTask);
    s32 rollSpeedInt;

    if (boulder->state == 2) {
        s16 angle = boulder->surfaceAngle;

        if (angle != 0 && (angle <= +64)) {
            boulder->qRollSpeed += Q(4. / 256.);
        } else if (angle >= (u8)-64) {
            boulder->qRollSpeed -= Q(4. / 256.);
        }

        if (ABS(boulder->qRollSpeed) > Q(8)) {
            if (boulder->qRollSpeed < 0) {
                boulder->qRollSpeed = -Q(8);
            } else {
                boulder->qRollSpeed = +Q(8);
            }
        }

        rollSpeedInt = (s16)boulder->qRollSpeed;

        boulder->qVelX = FIXED_MUL_8(COS_AS_Q8(angle * 4), rollSpeedInt);
        boulder->qVelY = FIXED_MUL_8(SIN_AS_Q8(angle * 4), rollSpeedInt);
    } else if (boulder->state == 1 || boulder->state == 3) {
        boulder->qVelY += Q(16. / 256.);
    }

    if (boulder->qRollSpeed < 0) {
        FRAME_BIT_RAISE(&boulder->s, X_FLIP);
    } else if (boulder->qRollSpeed > 0) {
        FRAME_BIT_LOWER(&boulder->s, X_FLIP);
    }
}

void Boulder_InitSprite(BoulderEntity *boulder)
{
    SpriteInstance *s = &boulder->s;

    if (!boulder->tiles) {
        boulder->tiles = ANIM_VRAM_RESERVE(ANIMATION_BOULDER);
    }

    s->tiles = boulder->tiles;
    s->animId = ANIMATION_BOULDER;
    s->variant = 0;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
    SpriteAnim_Step(s);
}

extern s8 gUnknown_080D03C8[0x10];

void Boulder_InitDebrisSprites(BoulderEntity *boulder)
{
    SpriteInstance *s;
    s16 i, j;

    const s8 arr[4][4] = { { -10, -8, -6, -6 }, { 10, -2, 6, -4 }, { -10, 0, 3, -8 }, { -2, 0, -2, -3 } };

    s = &boulder->s;
    s->tiles = boulder->tiles;
    s->animId = ANIMATION_BOULDER;
    s->variant = 1;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(8);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 0);
    SpriteAnim_Step(s);

    s = &boulder->debrisSprite;
    s->tiles = boulder->tiles + ANIM_TILE_BUDGET_VARIANT(ANIMATION_BOULDER, 1) * TILE_SIZE_4BPP;
    s->animId = ANIMATION_BOULDER;
    s->variant = 2;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(8);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 0);
    SpriteAnim_Step(s);

    boulder->debrisFrame = 0;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            boulder->debrisMotion[i][j] = arr[i][j];
        }
    }
}

void Boulder_DisplayOrDestroy(void)
{
    bool32 isOnScreen = FALSE;
    BoulderEntity *boulder = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &boulder->s;
    SpriteInstance *s2;
    EntityPlacement *me = boulder->base.placement;
#ifndef NON_MATCHING
    // TODO: Fake-match (shift GCSE hash bucket for stack slot order)
    s32 _d0, _d1, _d2, _d3, _d4, _d5, _d6, _d7, _d8, _d9, _d10, _d11, _d12;
    s32 _d13, _d14, _d15, _d16, _d17, _d18, _d19, _d20, _d21, _d22, _d23, _d24;
#endif
    s16 worldX, worldY;
    u32 debrisFrameSel;
    s16 i;

    if (EntitiesManager_IsWorldPosInRange(boulder->worldX, boulder->worldY) == TRUE) {
        isOnScreen = TRUE;
    }
    // _0804A220

    worldX = I(boulder->qWorldX);
    worldY = I(boulder->qWorldY);

    if (EntitiesManager_IsWorldPosInRange(worldX, worldY) == TRUE) {
        isOnScreen = TRUE;
    }
    // _0804A248

    if (!isOnScreen) {
        MARK_PLACEMENT_PENDING(me, boulder->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    }
    // _0804A270

    if (boulder->state == 4) {

        boulder->debrisFrame += 1;

        debrisFrameSel = ((boulder->debrisFrame & 0x2) >> 1);

        for (i = 0; i < 2; i++) {
            u8 index = debrisFrameSel + (i << 1);
            boulder->debrisMotion[index][0] += boulder->debrisMotion[index][2];
            boulder->debrisMotion[index][1] += boulder->debrisMotion[index][3];
            boulder->debrisMotion[index][3] += 1;
        }

        s->x = (worldX - gCameraState.x) + (boulder->debrisMotion[debrisFrameSel][0] >> 1);
        s->y = (worldY - gCameraState.y) + (boulder->debrisMotion[debrisFrameSel][1] >> 1);
        s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);

        s2 = &boulder->debrisSprite;
        s2->x = (worldX - gCameraState.x) + (boulder->debrisMotion[debrisFrameSel + 2][0] >> 1);
        s2->y = (worldY - gCameraState.y) + (boulder->debrisMotion[debrisFrameSel + 2][1] >> 1);

        s2->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
        SpriteAnim_Step(s2);
        SpriteDraw_Emit(s2);
    } else if (boulder->state != 5) {
        // _0804A38C
        u8 qAnimSpeed;

        s->x = worldX - gCameraState.x;
        s->y = worldY - gCameraState.y;

        qAnimSpeed = ABS(boulder->qRollSpeed >> 4);
        s->playbackRate = MIN(qAnimSpeed, SPRITE_PLAYBACK_RATE(4.0));

        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void Boulder_OnDestroy(struct TaskNode *t)
{
    BoulderEntity *boulder = TASK_PAYLOAD(t);
    StageAudio_StopSong(SFX_BOULDER);
    VramHeap_Release(boulder->tiles);
}