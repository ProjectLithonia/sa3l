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

#define CORD_JOINT_COUNT 8

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ PointS16 positions[CORD_JOINT_COUNT - 1]; // -1 because no need to store PlayerActor pos
    /* 0x50 */ PlayerActor *grabbedPlayers[SOLO_TEAM_SIZE];
} BungeeCordEntity; /* size: 0x58 */

void BungeeCord_TaskTether(void);
void BungeeCord_UpdateCord(void);
void BungeeCord_OnDestroy(struct TaskNode *t);
static void BungeeCord_InitSprite(SpriteInstance *s, PointS16 *inPositions);
s16 BungeeCord_BuildSegmentPositions(PointS16 *inPositions);

void BungeeCord_TaskTether(void)
{
    BungeeCordEntity *cord = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &cord->s;
    EntityPlacement *me = cord->base.placement;
    s16 worldX, worldY;
    s32 qWorldX, qWorldY;
    s32 qLeft, qRight;
    s32 qTop, qBottom;
    s16 i;

    worldX = WORLD_FROM_REGION_TILE(cord->base.savedPlacementX, cord->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, cord->base.regionY);

    qWorldY = Q(worldY);
    qTop = qWorldY + Q(me->params.signedParams[1] * TILE_WIDTH);
    qBottom = qTop + Q(me->params.rawParams[3] * TILE_WIDTH);

    qWorldX = Q(worldX);
    qLeft = qWorldX + Q(me->params.signedParams[0] * TILE_WIDTH);
    qRight = qLeft + Q(me->params.rawParams[2] * TILE_WIDTH);

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = PLAYER_FROM_SLOT_A(i);

        if (((p->identityBits.inputSource == 1) || (p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 4))) {
            if (!EntitiesManager_IsPlayerOutOfLocalPlay(p) && !(p->moveState & MOVE_FLAG_IN_AIR) && (p->qWorldX > qLeft) && (p->qWorldX < qRight)
                && (p->qWorldY > qTop) && (p->qWorldY < qBottom)) {
                PlayerTag_AbortCharge(p);
                PlayerState_AssignHandler(p, PlayerGimmick_GrabBungeeCord);
                p->moveState |= (MOVE_FLAG_ON_ENTITY | MOVE_FLAG_IN_AIR);
                p->touchedSprite = s;
                cord->grabbedPlayers[i] = p;
            }
        }
    }

    BungeeCord_UpdateCord();
}

static void BungeeCord_InitSprite(SpriteInstance *s, PointS16 *inPositions)
{
    s16 i;

    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_BUNGEE_CORD);
    s->animId = ANIMATION_BUNGEE_CORD;
    s->variant = 0;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(12);
    s->x = 0;
    s->y = 0;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;

    for (i = 0; i < CORD_JOINT_COUNT - 1; i++) {
        inPositions->x = 0;
        inPositions->y = 0;
#ifdef APPLY_ORIGINAL_BUGFIXES
        // BUG: Without this, it just sets the same target 7 times
        inPositions++;
#endif
    }
}

void BungeeCord_UpdateCord(void)
{
    BungeeCordEntity *cord = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &cord->s;
    PointS16 *cordPos = &cord->positions[0];
    PointS16 positions[CORD_JOINT_COUNT];
    PointS16 *currPos = &positions[0];
    EntityPlacement *me = cord->base.placement;
    s16 i;

    u16 numTetheredPlayers = BungeeCord_BuildSegmentPositions(positions);

    for (i = 0; i < (s32)ARRAY_COUNT(cord->positions); i++, currPos++, cordPos++) {
        cordPos->x = currPos->x - gCameraState.x;
        cordPos->y = currPos->y - gCameraState.y;
    }

    s->x = currPos->x - gCameraState.x;
    s->y = currPos->y - gCameraState.y;

    if (OFFSCREEN_BEYOND_REGION(s->x, s->y) && (numTetheredPlayers == 0)) {
        MARK_PLACEMENT_PENDING(me, cord->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    } else {
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);

        SpriteDraw_EmitAtOffsets(s, &cord->positions[0], ARRAY_COUNT(cord->positions));
    }
}

s16 BungeeCord_BuildSegmentPositions(PointS16 *inPositions)
{
    BungeeCordEntity *cord = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &cord->s;
    PointS16 *positions = inPositions;
    EntityPlacement *me = cord->base.placement;
    s16 i, j;
    s8 result = 0;
    s16 worldX, worldY;

    for (i = 0; i < (s32)ARRAY_COUNT(cord->grabbedPlayers); i++) {
        PlayerActor *p = cord->grabbedPlayers[i];

        if (p != NULL) {
            if ((p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s)) {
                result++;
            } else {
                cord->grabbedPlayers[i] = NULL;
            }

            if ((gStageData.stageState == STAGE_STATE_FINISHED || gStageData.stageState == STAGE_STATE_RESULTS) && ACTIVE_PLAY_MODE == GAME_MODE_MP_STORY_COOP) {
                cord->grabbedPlayers[i] = NULL;
            }
        }
    }

    worldX = WORLD_FROM_REGION_TILE(cord->base.savedPlacementX, cord->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, cord->base.regionY);

    if (result == 0) {
        for (i = 0; i < CORD_JOINT_COUNT; i++, positions++) {
            positions->x = worldX;
            positions->y = worldY;
        }

        return 0;
    } else {
        s8 segmentShift = (4 - result);

        for (i = 0; i < (s32)ARRAY_COUNT(cord->grabbedPlayers); i++) {
            PlayerActor *p = cord->grabbedPlayers[i];
            s32 stepX, stepY;

            if (p != NULL) {
                positions->x = I(p->qWorldX);
                positions->y = I(p->qWorldY);

                stepX = (((u16)positions->x - worldX) * 16) >> segmentShift;
                stepY = (((u16)positions->y - worldY) * 16) >> segmentShift;

                for (j = 0; j < (1 << segmentShift); j++, positions++) {
                    positions->x = worldX + ((stepX * j) >> 4);
                    positions->y = worldY + ((stepY * j) >> 4);
                }
            }
        }
    }

    return result;
}

void BungeeCord_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(BungeeCord_TaskTether, sizeof(BungeeCordEntity), 0x2100, 0, BungeeCord_OnDestroy);
    BungeeCordEntity *cord = TASK_PAYLOAD(t);
    SpriteInstance *s;
    s16 i;

    cord->base.regionX = regionX;
    cord->base.regionY = regionY;
    cord->base.placement = me;
    cord->base.savedPlacementX = me->x;
    cord->base.id = id;
    MARK_PLACEMENT_SPAWNED(me);

    for (i = 0; i < (s32)ARRAY_COUNT(cord->grabbedPlayers); i++) {
        cord->grabbedPlayers[i] = NULL;
    }

    s = &cord->s;
    BungeeCord_InitSprite(s, &cord->positions[0]);
}

void BungeeCord_OnDestroy(struct TaskNode *t)
{
    BungeeCordEntity *cord = TASK_PAYLOAD(t);
    VramHeap_Release(cord->s.tiles);
}