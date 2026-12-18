#include "global.h"
#include "core.h"
#include "trig.h"
#include "malloc_vram.h"
#include "game/shared/stage/camera.h"
#include "game/badnik_common.h"
#include "game/shared/stage/entity.h"
#include "game/sa3/stage/stage.h"

#define UUTSUBO_SEGMENT_COUNT 5
typedef enum UutsuboOrientation {
    UUTSUBO_FACING_LEFT,
    UUTSUBO_FACING_RIGHT,
    UUTSUBO_FACING_UP,
    UUTSUBO_FACING_DOWN,
} UutsuboOrientation;

typedef struct UutsuboBadnik {
    /* 0x00 */ EntityPlacement *mapEntry;
    /* 0x04 */ u8 id;
    /* 0x05 */ u8 savedEntryX;
    /* 0x06 */ u8 reserved06;
    /* 0x07 */ u8 pad07;
    /* 0x08 */ u16 extendProgress[UUTSUBO_SEGMENT_COUNT];
    /* 0x12 */ u16 region[2];
    /* 0x12 */ u16 swayCounters[2];
    /* 0x1A */ u16 segmentSwayPhases[UUTSUBO_SEGMENT_COUNT];
    /* 0x24 */ u16 reserved24;
    /* 0x26 */ u8 pad26[0x2];
    /* 0x60 */ PointS32 qTargetPos;
    /* 0x30 */ PointS32 qSegmentPositions[UUTSUBO_SEGMENT_COUNT];
    /* 0x58 */ PointS32 qHeadPos;
    /* 0x60 */ PointS32 qPos;
    /* 0x68 */ SpriteAffineParams tf;
    /* 0x74 */ SpriteInstanceHb2 s;
    /* 0xA4 */ SpriteInstanceHb2 sprSegment;
} UutsuboBadnik; /* 0xD4 */

void Uutsubo_CreateFacingLeft(EntityPlacement *me, u16 regionX, u16 regionY, u8 id);
void Uutsubo_CreateFacingRight(EntityPlacement *me, u16 regionX, u16 regionY, u8 id);
void Uutsubo_CreateFacingUp(EntityPlacement *me, u16 regionX, u16 regionY, u8 id);
void Uutsubo_CreateFacingDown(EntityPlacement *me, u16 regionX, u16 regionY, u8 id);
void Uutsubo_InitCommon(UutsuboBadnik *enemy, EntityPlacement *me, u16 regionX, u16 regionY, u8 id);

void Uutsubo_InitSprites(UutsuboBadnik *enemy, u8 type);
void Uutsubo_ApplyOrientation(SpriteInstanceHb2 *s, SpriteAffineParams *tf, u8 type);
void Uutsubo_TaskRetract(void);
bool32 Uutsubo_Retract(UutsuboBadnik *enemy);
void Uutsubo_SwayBody(UutsuboBadnik *enemy, PointS32 *unusedPos, u16 *pHeadPhase, s32 unusedParam);
bool32 Uutsubo_AcquireTarget(UutsuboBadnik *enemy);
bool32 Uutsubo_CheckDefeatOrDespawn(UutsuboBadnik *enemy, SpriteInstanceHb2 *s, PointS32 *unusedPos);
AnimStepResult Uutsubo_UpdateSprites(UutsuboBadnik *enemy);
void Uutsubo_TaskWaitForPlayer(void);
void Uutsubo_TaskLunge(void);
void Uutsubo_OnDestroy(struct TaskNode *t);
bool32 Uutsubo_CheckPlayerHit(UutsuboBadnik *enemy, SpriteInstanceHb2 *s, PointS32 *qPartPos, BadnikHitContext *hitInfo);

extern const TileLoadEntryAnimFirst kUutsuboSprites[2];

void Uutsubo_InitCommon(UutsuboBadnik *enemy, EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    u8 i;

    enemy->mapEntry = me;
    enemy->savedEntryX = me->x;
    enemy->id = id;
    enemy->region[0] = regionX;
    enemy->region[1] = regionY;
    enemy->qPos.x = Q(me->x * TILE_WIDTH);
    enemy->qPos.y = Q(me->y * TILE_WIDTH);
    enemy->qHeadPos.x = enemy->qPos.x;
    enemy->qHeadPos.y = enemy->qPos.y;
    enemy->swayCounters[0] = 0;
    enemy->swayCounters[1] = 0;
    enemy->reserved24 = 0;
    enemy->tf.rotation = 0;

    for (i = 0; i < UUTSUBO_SEGMENT_COUNT; i++) {
        enemy->qSegmentPositions[i].x = enemy->qHeadPos.x;
        enemy->qSegmentPositions[i].y = enemy->qHeadPos.y;
        enemy->segmentSwayPhases[i] = 0;
        enemy->extendProgress[i] = 0;
    }

    CpuFill16(0, &enemy->s.hitboxSlots[1].bounds, sizeof(enemy->s.hitboxSlots[1].bounds));
    CpuFill16(0, &enemy->sprSegment.hitboxSlots[1].bounds, sizeof(enemy->s.hitboxSlots[1].bounds));

    CpuFill16(0, &enemy->s.hitboxSlots[0].bounds, sizeof(enemy->s.hitboxSlots[1].bounds));
    CpuFill16(0, &enemy->sprSegment.hitboxSlots[0].bounds, sizeof(enemy->s.hitboxSlots[1].bounds));
}

void Uutsubo_InitSprites(UutsuboBadnik *enemy, u8 type)
{
    SpriteAffineParams *tf;
    UutsuboBadnik *unusedEnemy;
    SpriteInstanceHb2 *s;
    u8 *vram;

    tf = &enemy->tf;
    vram = VramHeap_Acquire(0x20U);
    s = &enemy->sprSegment;
    s->tiles = vram;
    vram += (kUutsuboSprites[1].tileCount * TILE_SIZE_4BPP);
    s->animId = kUutsuboSprites[1].animId;
    s->variant = kUutsuboSprites[1].variant;
    s->lastVariantId = -1;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(18);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    Uutsubo_ApplyOrientation(s, tf, type);
    SpriteAnim_Step((SpriteInstance *)s);

    s = &enemy->s;
    enemy->s.tiles = vram;
    s->animId = kUutsuboSprites[0].animId;
    s->variant = kUutsuboSprites[0].variant;
    s->lastVariantId = -1;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(18);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    Uutsubo_ApplyOrientation(s, tf, type);
    SpriteAnim_Step((SpriteInstance *)s);
}

void Uutsubo_ApplyOrientation(SpriteInstanceHb2 *s, SpriteAffineParams *tf, u8 type)
{
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);

    switch (type) {
        case 1:
            s->frameFlags |= FRAME_BIT_FIELD(PRIORITY, 1);
            s->frameFlags |= 0x400;
            break;
        case 2:
            s->frameFlags |= (0xA | FRAME_BIT_MASK_ROT_SCALE_ENABLE | FRAME_BIT_MASK_ROT_SCALE_DOUBLE_SIZE);
            s->frameFlags |= FRAME_BIT_FIELD(PRIORITY, 1);
            tf->rotation = 0x100;
            tf->x = s->x;
            tf->y = s->y;
            tf->qScaleX = Q(1);
            tf->qScaleY = Q(1);
            SpriteXform_Apply((SpriteInstance *)s, (SpriteAffineParams *)tf);
            break;
        case 3:
            s->frameFlags |= (0xB | FRAME_BIT_MASK_ROT_SCALE_ENABLE | FRAME_BIT_MASK_ROT_SCALE_DOUBLE_SIZE);
            s->frameFlags |= FRAME_BIT_FIELD(PRIORITY, 1);
            tf->rotation = 0x300;
            tf->x = s->x;
            tf->y = s->y;
            tf->qScaleX = Q(1);
            tf->qScaleY = Q(1);
            SpriteXform_Apply((SpriteInstance *)s, (SpriteAffineParams *)tf);
            break;
    }
}

void Uutsubo_TaskSway()
{
    PointS32 *pos;
    AnimStepResult acmdRes;
    u16 unusedHalf;
    u8 i;

    UutsuboBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    acmdRes = Uutsubo_UpdateSprites(enemy);
    if (((u32)(u8)(gStageData.stageState - 1) > 1U) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        pos = &enemy->qPos;
        Uutsubo_SwayBody(enemy, pos, &enemy->swayCounters[1], 0);
        if (acmdRes == 0) {
            enemy->s.lastVariantId = -1;
            enemy->s.lastAnimId = 255;
            enemy->s.qFrameTimer = 0;
        }

        if (enemy->swayCounters[0] < 0x80) {
            enemy->swayCounters[0]++;

            if (Uutsubo_CheckDefeatOrDespawn(enemy, &enemy->s, pos) == 1) {
                Tasks_Kill(gRunningTask);
            }
        } else {
            enemy->swayCounters[0] = 0;
            enemy->swayCounters[1] = 0;

            for (i = 0; i < 5; i++) {
                enemy->segmentSwayPhases[i] = 0;
            }

            gRunningTask->entryFn = Uutsubo_TaskRetract;
        }
    }
}

void Uutsubo_TaskRetract(void)
{
    UutsuboBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        if (Uutsubo_Retract(enemy) == TRUE) {
            Uutsubo_UpdateSprites(enemy);
            enemy->reserved06 = 0;
            CpuFill16(0, enemy->extendProgress, sizeof(enemy->extendProgress));
            gRunningTask->entryFn = Uutsubo_TaskWaitForPlayer;
            return;
        }
    }

    Uutsubo_UpdateSprites(enemy);
    if (Uutsubo_CheckDefeatOrDespawn(enemy, &enemy->s, &enemy->qPos) == 1) {
        Tasks_Kill(gRunningTask);
    }
}

bool32 Uutsubo_ExtendToTarget(UutsuboBadnik *enemy)
{
    PointS32 sp[2];
    s32 followGap;
    s32 gap;
    u8 i;
    bool32 result;

    sp[1].x = enemy->qTargetPos.x - Q(WORLD_FROM_REGION_TILE(0, enemy->region[0]));
    sp[1].y = enemy->qTargetPos.y - Q(WORLD_FROM_REGION_TILE(0, enemy->region[1]));
    sp[0].x = enemy->qHeadPos.x;
    sp[0].y = enemy->qHeadPos.y;
    enemy->qPos.y = sp[0].y + (((sp[1].y - sp[0].y) >> 6) * (enemy->extendProgress[0] >> 6));
    enemy->qPos.x = sp[0].x + (((sp[1].x - sp[0].x) >> 6) * (enemy->extendProgress[0] >> 6));
    enemy->extendProgress[0] += 0x80;

    if ((enemy->extendProgress[0] >> 6) >= 0x40 || (enemy->tf.rotation == 0 && (ABS(enemy->qPos.x - enemy->qHeadPos.x) > 0x39FF))
        || (enemy->tf.rotation != 0 && (ABS(enemy->qPos.y - sp[0].y) > 0x39FF))) {
        result = 1;
    } else {
        result = 0;
    }

    enemy->qSegmentPositions[0].x = enemy->qPos.x;
    enemy->qSegmentPositions[0].y = enemy->qPos.y;

    for (i = 0; i < 4; i++) {
        if (i == 0) {
            followGap = 14;
        } else {
            followGap = 10;
        }
        if (enemy->tf.rotation == 0) {
            gap = ((enemy->qSegmentPositions[i].x - enemy->qSegmentPositions[i + 1].x) >= 0)
                ? (enemy->qSegmentPositions[i].x - enemy->qSegmentPositions[i + 1].x)
                : (enemy->qSegmentPositions[i + 1].x - enemy->qSegmentPositions[i].x);
        } else {
            gap = ((enemy->qSegmentPositions[i].y - enemy->qSegmentPositions[i + 1].y) >= 0)
                ? (enemy->qSegmentPositions[i].y - enemy->qSegmentPositions[i + 1].y)
                : (enemy->qSegmentPositions[i + 1].y - enemy->qSegmentPositions[i].y);
        }
        if (gap >= Q(followGap)) {
#ifndef NON_MATCHING
            // TODO: Fake-match
            s32 shift = 7;
            asm("" : "+r"(shift));
#endif
            sp[0].x = enemy->qHeadPos.x;
            sp[0].y = enemy->qHeadPos.y;
            enemy->qSegmentPositions[i + 1].y = sp[0].y;
            enemy->qSegmentPositions[i + 1].x = sp[0].x;
            enemy->qSegmentPositions[i + 1].y += (((sp[1].y - sp[0].y) >> 6) * (enemy->extendProgress[i + 1] >> 6));
            enemy->qSegmentPositions[i + 1].x += (((sp[1].x - sp[0].x) >> 6) * (enemy->extendProgress[i + 1] >> 6));
#ifndef NON_MATCHING
            enemy->extendProgress[i + 1] += 1 << shift;
#else
            enemy->extendProgress[i + 1] += 0x80;
#endif
        }
    }

    return result;
}

bool32 Uutsubo_Retract(UutsuboBadnik *enemy)
{
    PointS32 sp[2];
    u8 i;
    u8 numRetracted = 0;

    sp[0].x = enemy->qHeadPos.x;
    sp[0].y = enemy->qHeadPos.y;
    sp[1].x = enemy->qTargetPos.x - Q(WORLD_FROM_REGION_TILE(0, enemy->region[0]));
    sp[1].y = enemy->qTargetPos.y - Q(WORLD_FROM_REGION_TILE(0, enemy->region[1]));

    enemy->qPos.y = sp[0].y + (((sp[1].y - sp[0].y) >> 6) * (enemy->extendProgress[0] >> 6));
    enemy->qPos.x = sp[0].x + (((sp[1].x - sp[0].x) >> 6) * (enemy->extendProgress[0] >> 6));
    enemy->extendProgress[0] -= 64;
    if ((enemy->extendProgress[0] >> 6) > 0x3FU) {
        enemy->extendProgress[0] = 0;
        numRetracted = 1;
    }
    enemy->qSegmentPositions[0].x = enemy->qPos.x;

    for (i = 0; i < 4; i++) {
        sp[0].x = enemy->qHeadPos.x;
        sp[0].y = enemy->qHeadPos.y;
        sp[1].x = enemy->qTargetPos.x - Q(WORLD_FROM_REGION_TILE(0, enemy->region[0]));
        sp[1].y = enemy->qTargetPos.y - Q(WORLD_FROM_REGION_TILE(0, enemy->region[1]));
        enemy->qSegmentPositions[i + 1].y = sp[0].y;
        enemy->qSegmentPositions[i + 1].x = sp[0].x;
        enemy->qSegmentPositions[i + 1].y += (((sp[1].y - sp[0].y) >> 6) * (enemy->extendProgress[i + 1] >> 6));
        enemy->qSegmentPositions[i + 1].x += (((sp[1].x - sp[0].x) >> 6) * (enemy->extendProgress[i + 1] >> 6));
        enemy->extendProgress[i + 1] -= 64;
        if ((enemy->extendProgress[i + 1] >> 6) > 0x3FU) {
            enemy->extendProgress[i + 1] = 0;
            numRetracted += 1;
        }
    }

    if (numRetracted == 5) {
        return TRUE;
    }

    return FALSE;
}

void Uutsubo_SwayBody(UutsuboBadnik *enemy, PointS32 *unusedPos, u16 *pHeadPhase, s32 unusedParam)
{
    s32 followGap;
    s32 gap;
    u8 i;

    if (enemy->swayCounters[1] < 0x100U) {
        enemy->swayCounters[1] += 2;
    } else {
        enemy->swayCounters[1] = 0;
    }
    if (enemy->tf.rotation == 0) {
        enemy->qPos.x -= COS_AS_Q8((((*pHeadPhase * 8) & 0xFF) * 4));
        enemy->qPos.y += SIN_AS_Q8((((*pHeadPhase * 4) & 0xFF) * 4));
    } else {
        enemy->qPos.x += SIN_AS_Q8((((*pHeadPhase * 4) & 0xFF) * 4));
        enemy->qPos.y -= COS_AS_Q8((((*pHeadPhase * 8) & 0xFF) * 4));
    }

    enemy->qSegmentPositions[0].x = enemy->qPos.x;
    enemy->qSegmentPositions[0].y = enemy->qPos.y;

    for (i = 0; i < 4; i++) {
        if (i == 0) {
            followGap = 7;
        } else {
            followGap = 5;
        }

        if (enemy->tf.rotation == 0) {
            gap = ABS(enemy->qSegmentPositions[i].x - enemy->qSegmentPositions[i + 1].x);
        } else {
            gap = ABS(enemy->qSegmentPositions[i].y - enemy->qSegmentPositions[i + 1].y);
        }

        if (gap >= Q(followGap)) {
            if (enemy->segmentSwayPhases[(i + 1)] < 0x100U) {
                enemy->segmentSwayPhases[(i + 1)] += 2;
            } else {
                enemy->segmentSwayPhases[(i + 1)] = 0;
            }

            if (enemy->tf.rotation == 0) {
                enemy->qSegmentPositions[(i + 1)].x -= COS_AS_Q8((((enemy->segmentSwayPhases[(i + 1)] - ((i + 1) * 2)) * 8) & 0xFF) * 4) >> (i + 1);
                enemy->qSegmentPositions[(i + 1)].y += SIN_AS_Q8((((enemy->segmentSwayPhases[(i + 1)] - ((i + 1) * 2)) * 4) & 0xFF) * 4) >> (i + 1);
            } else {
                enemy->qSegmentPositions[(i + 1)].x += SIN_AS_Q8((((enemy->segmentSwayPhases[(i + 1)] - ((i + 1) * 2)) * 4) & 0xFF) * 4) >> (i + 1);
                enemy->qSegmentPositions[(i + 1)].y -= COS_AS_Q8((((enemy->segmentSwayPhases[(i + 1)] - ((i + 1) * 2)) * 8) & 0xFF) * 4) >> (i + 1);
            }
        }
    }
}

bool32 Uutsubo_AcquireTarget(UutsuboBadnik *enemy)
{
    PlayerActor *p;
    s32 dx, dy;
    u8 i;
    s32 max;

    for (i = 0, max = Q(5); i < 2; i++) {
        p = Badnik_GetPlayer(i);
        if (p == NULL)
            break;

        if (enemy->tf.rotation == 0) {
            dy = p->qWorldY - (enemy->region[1] << 0x10);
            if (ABS(dy - enemy->qPos.y) <= max) {
                if ((!(enemy->s.frameFlags & 0x400) && ((p->qWorldX - Q(WORLD_FROM_REGION_TILE(0, enemy->region[0]))) <= enemy->qPos.x))
                    || ((enemy->s.frameFlags & 0x400) && (p->qWorldX - Q(WORLD_FROM_REGION_TILE(0, enemy->region[0])) >= enemy->qPos.x))) {
                    enemy->qTargetPos.x = p->qWorldX;
                    enemy->qTargetPos.y = p->qWorldY;
                    return TRUE;
                }
            }
        } else {
            dx = p->qWorldX - Q(WORLD_FROM_REGION_TILE(0, enemy->region[0]));
            if (ABS(dx - enemy->qPos.x) <= max) {
                u32 rot = enemy->tf.rotation;
                if (((rot == 0x100) && ((p->qWorldY - Q(WORLD_FROM_REGION_TILE(0, enemy->region[1]))) <= enemy->qPos.y))
                    || ((rot == 0x300) && ((p->qWorldY - Q(WORLD_FROM_REGION_TILE(0, enemy->region[1]))) >= enemy->qPos.y))) {
                blk:
                    enemy->qTargetPos.x = p->qWorldX;
                    enemy->qTargetPos.y = p->qWorldY;
                    return TRUE;
                }
            }
        }
    }

    return FALSE;
}

bool32 Uutsubo_CheckDefeatOrDespawn(UutsuboBadnik *enemy, SpriteInstanceHb2 *unused_s, PointS32 *unusedPos)
{
    BadnikHitContext hitInfo;
    SpriteInstanceHb2 *s;
    PointS16 spriteOffset;
    PointS32 *qPos;
    u32 res;
    SpriteAffineParams *tf = &enemy->tf;
    u8 i = 0;
    PointS16 *pSpriteOffset = &spriteOffset;

    for (i = 0; i < 4; i++) {
        if (i == 2 || i == 3) {
            qPos = &enemy->qSegmentPositions[i];
            s = &enemy->sprSegment;
            hitInfo.defeated = Uutsubo_CheckPlayerHit(enemy, s, qPos, &hitInfo);
            hitInfo.spr = (SpriteInstance *)s;
            hitInfo.posX = qPos->x;
            hitInfo.posY = qPos->y;
            hitInfo.regionX = enemy->region[0];
            hitInfo.regionY = enemy->region[1];
            hitInfo.mapEntity = enemy->mapEntry;
            hitInfo.mapEntityX = enemy->savedEntryX;
        }
    }

    qPos = &enemy->qPos;
    s = &enemy->s;
    hitInfo.defeated = Uutsubo_CheckPlayerHit(enemy, s, qPos, &hitInfo);
    hitInfo.spr = (SpriteInstance *)&enemy->s;
    hitInfo.posX = Q(s->x + gCameraState.x);
    hitInfo.posY = Q(s->y + gCameraState.y);
    hitInfo.regionX = 0U;
    hitInfo.regionY = 0U;
    hitInfo.mapEntity = enemy->mapEntry;
    hitInfo.mapEntityX = enemy->savedEntryX;

    pSpriteOffset->x = 0U;
    pSpriteOffset->y = 0U;

    if (tf->rotation == 0x100) {
        pSpriteOffset->x = 20;
        pSpriteOffset->y = 22;
    } else if (tf->rotation == 0x300) {
        pSpriteOffset->x = 10;
        pSpriteOffset->y = 50;
    }

    hitInfo.spr->x += pSpriteOffset->x;
    hitInfo.spr->y += pSpriteOffset->y;
    res = Badnik_CheckDefeatOrDespawn(&hitInfo);
    hitInfo.spr->x -= pSpriteOffset->x;
    hitInfo.spr->y -= pSpriteOffset->y;

    return res;
}

// TODO: Fake-matches
AnimStepResult Uutsubo_UpdateSprites(UutsuboBadnik *enemy)
{
    PointS16 worldPos;
    PointS16 *pWorldPos = &worldPos;
    AnimStepResult acmdRes;
    SpriteInstanceHb2 *s;
    SpriteAffineParams *tf;
    u8 i;
    s32 v;

    {
#ifndef NON_MATCHING
        s32 x = WORLD_FROM_REGION_TILE(0, enemy->region[0]) - gCameraState.x;
        asm("strh %0, [%1]" ::"r"(x), "r"(&pWorldPos->x));
#else
        pWorldPos->x = (WORLD_FROM_REGION_TILE(0, enemy->region[0]) - gCameraState.x);
#endif
        pWorldPos->y = (WORLD_FROM_REGION_TILE(0, enemy->region[1]) - gCameraState.y);
    }

    s = &enemy->s;
    s->x = I(enemy->qPos.x) + worldPos.x;

#ifndef NON_MATCHING
    asm("ldr    r1, [%0, #0x64]\n"
        "asr    r1, r1, #8\n"
        "mov r0, %1\n"
        "ldrh r0, [r0, #2]\n"
        "add r0, r1\n"
        "strh r0, [%2, #0x12]\n" ::"r"(enemy),
        "r"(&worldPos), "r"(s)
        : "r0", "r1");
#else
    s->y = I(enemy->qPos.y) + pWorldPos->y;
#endif

    if (s->frameFlags & 0x20) {
        tf = &enemy->tf;
        tf->x = s->x;
        tf->y = s->y;
        SpriteXform_Apply((SpriteInstance *)s, tf);
    }
    acmdRes = SpriteAnim_Step((SpriteInstance *)s);
    SpriteDraw_Emit((SpriteInstance *)s);

    for (i = 1; i < 5; i++) {
        s = &enemy->sprSegment;
        s->x = I(enemy->qSegmentPositions[i].x) + worldPos.x;
        s->y = I(enemy->qSegmentPositions[i].y) + worldPos.y;

        if (s->frameFlags & 0x20) {
            tf = &enemy->tf;
            tf->x = s->x;
            tf->y = s->y;
            SpriteXform_Apply((SpriteInstance *)s, tf);
        }
        SpriteDraw_Emit((SpriteInstance *)s);
    }

    s = &enemy->sprSegment;
    s->x = I(enemy->qHeadPos.x) + worldPos.x;
    s->y = I(enemy->qHeadPos.y) + worldPos.y;
    if (s->frameFlags & 0x20) {
        tf = &enemy->tf;
        tf->x = s->x;
        tf->y = s->y;
        SpriteXform_Apply((SpriteInstance *)s, tf);
    }
    SpriteDraw_Emit((SpriteInstance *)s);
    return acmdRes;
}

void Uutsubo_CreateFacingRight(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    UutsuboBadnik *enemy;

    enemy = TASK_PAYLOAD(Tasks_Spawn(Uutsubo_TaskWaitForPlayer, sizeof(UutsuboBadnik), 0x2100U, 0U, Uutsubo_OnDestroy));
    Uutsubo_InitCommon(enemy, me, regionX, regionY, id);
    Uutsubo_InitSprites(enemy, UUTSUBO_FACING_RIGHT);
    MARK_PLACEMENT_SPAWNED(me);
}

void Uutsubo_CreateFacingLeft(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    UutsuboBadnik *enemy;

    enemy = TASK_PAYLOAD(Tasks_Spawn(Uutsubo_TaskWaitForPlayer, sizeof(UutsuboBadnik), 0x2100U, 0U, Uutsubo_OnDestroy));
    Uutsubo_InitCommon(enemy, me, regionX, regionY, id);
    Uutsubo_InitSprites(enemy, UUTSUBO_FACING_LEFT);
    MARK_PLACEMENT_SPAWNED(me);
}

void Uutsubo_CreateFacingUp(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    UutsuboBadnik *enemy;

    enemy = TASK_PAYLOAD(Tasks_Spawn(Uutsubo_TaskWaitForPlayer, sizeof(UutsuboBadnik), 0x2100U, 0U, Uutsubo_OnDestroy));
    Uutsubo_InitCommon(enemy, me, regionX, regionY, id);
    Uutsubo_InitSprites(enemy, UUTSUBO_FACING_UP);
    MARK_PLACEMENT_SPAWNED(me);
}

void Uutsubo_CreateFacingDown(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    UutsuboBadnik *enemy;

    enemy = TASK_PAYLOAD(Tasks_Spawn(Uutsubo_TaskWaitForPlayer, sizeof(UutsuboBadnik), 0x2100U, 0U, Uutsubo_OnDestroy));
    Uutsubo_InitCommon(enemy, me, regionX, regionY, id);
    Uutsubo_InitSprites(enemy, UUTSUBO_FACING_DOWN);
    MARK_PLACEMENT_SPAWNED(me);
}

void Uutsubo_TaskWaitForPlayer(void)
{
    UutsuboBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    Uutsubo_UpdateSprites(enemy);
    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        if (Uutsubo_AcquireTarget(enemy) == 1) {
            gRunningTask->entryFn = Uutsubo_TaskLunge;
            return;
        }
    }

    if (Uutsubo_CheckDefeatOrDespawn(enemy, &enemy->s, &enemy->qPos) == TRUE) {
        Tasks_Kill(gRunningTask);
    }
}

void Uutsubo_TaskLunge(void)
{
    UutsuboBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    Uutsubo_UpdateSprites(enemy);
    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        if (Uutsubo_ExtendToTarget(enemy) == 1) {
            gRunningTask->entryFn = Uutsubo_TaskSway;
            return;
        }
    }

    if (Uutsubo_CheckDefeatOrDespawn(enemy, &enemy->s, &enemy->qPos) == TRUE) {
        Tasks_Kill(gRunningTask);
    }
}

u32 Uutsubo_CheckPlayerHit(UutsuboBadnik *enemy, SpriteInstanceHb2 *s, PointS32 *qPartPos, BadnikHitContext *hitInfo)
{
    hitInfo->mapEntity = NULL;
    hitInfo->mapEntityX = 0;
    hitInfo->defeated = 0;
    hitInfo->spr = (SpriteInstance *)s;
    hitInfo->posX = qPartPos->x;
    hitInfo->posY = qPartPos->y;
    hitInfo->regionX = enemy->region[0];
    hitInfo->regionY = enemy->region[1];
    return Badnik_HandlePlayerContact(hitInfo);
}

void Uutsubo_OnDestroy(struct TaskNode *t)
{
    UutsuboBadnik *enemy = TASK_PAYLOAD(t);
    VramHeap_Release(enemy->sprSegment.tiles);
}
