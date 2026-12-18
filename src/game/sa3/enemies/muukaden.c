#include "global.h"
#include "core.h"
#include "trig.h"
#include "malloc_vram.h"
#include "game/shared/stage/camera.h"
#include "game/badnik_common.h"
#include "game/shared/stage/entity.h"
#include "game/sa3/stage/stage.h"

typedef enum MuukadenType {
    MUUKADEN_LAYOUT_FIRST,
    MUUKADEN_LAYOUT_SECOND,
} MuukadenType;

typedef struct MuukadenBadnik {
    /* 0x00 */ EntityPlacement *mapEntry;
    /* 0x04 */ u8 id;
    /* 0x05 */ u8 savedEntryX;
    /* 0x06 */ u8 pad06;
    /* 0x07 */ u8 movingParts;
    /* 0x08 */ s8 dir;
    /* 0x07 */ u16 wavePhases[5];
    /* 0x14 */ u16 region[2];
    /* 0x18 */ u16 releaseTimer;
    /* 0x1A */ u16 sidePartTimer;
    /* 0x2C */ PointS32 reserved1C;
    /* 0x24 */ s32 qLeft;
    /* 0x28 */ s32 qRight;
    /* 0x2C */ PointS32 reserved2C;
    /* 0x34 */ s32 qTop;
    /* 0x38 */ s32 qBottom;
    /* 0x3C */ PointS32 qSegmentPos[4];
    /* 0x5C */ PointS32 qBasePos;
    /* 0x64 */ PointS32 qPos;
    /* 0x6C */ SpriteAffineParams tf;
    /* 0x78 */ SpriteInstanceHb2 sprites[5];
} MuukadenBadnik; /* 0x168 */

void Muukaden_TaskReleaseSegments(void);
void Muukaden_OnDestroy(struct TaskNode *t);
void Muukaden_TaskCrawlOut(void);
void Muukaden_TaskCrawlBack(void);
void Muukaden_CycleSidePartAnims(MuukadenBadnik *enemy);
bool32 Muukaden_MoveBodyPart(MuukadenBadnik *enemy, PointS32 *qPartPos, u8 partIndex);
bool32 Muukaden_DetectPlayerAhead(MuukadenBadnik *enemy);
void Muukaden_UpdateHeadSprite(MuukadenBadnik *enemy);
bool32 Muukaden_UpdateSegmentSprites(MuukadenBadnik *enemy);
void Muukaden_SetupSpriteOrientation(SpriteInstanceHb2 *s, SpriteAffineParams *tf, u8 type, u8 affineIndexOffset);
void Muukaden_ApplyFacing(SpriteInstanceHb2 *s, SpriteAffineParams *tf, MuukadenBadnik *enemy);
bool32 Muukaden_CheckDefeatOrDespawn(MuukadenBadnik *enemy, UNUSED SpriteInstanceHb2 *s, UNUSED PointS32 *qHeadPos);
bool32 Muukaden_UpdateSidePartSprites(MuukadenBadnik *enemy);
bool32 Muukaden_CheckPartPlayerContact(MuukadenBadnik *enemy, SpriteInstanceHb2 *sprCurr, PointS32 *qPartPos, BadnikHitContext *hitCtx);

extern TileLoadEntryAnimFirst kMuukadenSprites[9];

void Muukaden_Init(MuukadenBadnik *enemy, EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    u8 i;

    enemy->mapEntry = me;
    enemy->savedEntryX = me->x;
    enemy->id = id;
    enemy->region[0] = regionX;
    enemy->region[1] = regionY;
    enemy->qPos.x = Q(me->x * TILE_WIDTH);
    enemy->qPos.y = Q(me->y * TILE_WIDTH);
    enemy->qBasePos.x = enemy->qPos.x;
    enemy->qBasePos.y = enemy->qPos.y;
    enemy->releaseTimer = 0;
    enemy->sidePartTimer = 0;
    enemy->movingParts = 0;
    enemy->tf.rotation = 0;
    enemy->qLeft = enemy->qBasePos.x + Q(me->params.signedParams[0] * TILE_WIDTH);
    enemy->qRight = enemy->qLeft + Q(me->params.rawParams[2] * TILE_WIDTH);
    enemy->qTop = enemy->qBasePos.y + Q(me->params.signedParams[1] * TILE_WIDTH);
    enemy->qBottom = enemy->qTop + Q(me->params.rawParams[3] * TILE_WIDTH);
    enemy->reserved2C.x = Q(me->params.rawParams[2] * TILE_WIDTH);
    enemy->reserved2C.y = Q(me->params.rawParams[3] * TILE_WIDTH);

    if (8 & me->params.rawParams[4]) {
        enemy->dir = -1;
    } else {
        enemy->dir = +1;
    }

    for (i = 0; i < 4; i++) {
        enemy->qSegmentPos[i].x = enemy->qBasePos.x;
        enemy->qSegmentPos[i].y = enemy->qBasePos.y;
        enemy->wavePhases[i] = 0;
    }
    enemy->wavePhases[i] = 0;

#ifndef NON_MATCHING
    // TODO: Fake-match
    asm("");
#endif
    CpuFill16(0, &enemy->sprites[0].hitboxSlots[1].bounds, sizeof(enemy->sprites[0].hitboxSlots[1].bounds));
    CpuFill16(0, &enemy->sprites[1].hitboxSlots[1].bounds, sizeof(enemy->sprites[1].hitboxSlots[1].bounds));
    CpuFill16(0, &enemy->sprites[2].hitboxSlots[1].bounds, sizeof(enemy->sprites[2].hitboxSlots[1].bounds));
    CpuFill16(0, &enemy->sprites[3].hitboxSlots[1].bounds, sizeof(enemy->sprites[3].hitboxSlots[1].bounds));
    CpuFill16(0, &enemy->sprites[4].hitboxSlots[1].bounds, sizeof(enemy->sprites[4].hitboxSlots[1].bounds));

    CpuFill16(0, &enemy->sprites[0].hitboxSlots[0].bounds, sizeof(enemy->sprites[0].hitboxSlots[0].bounds));
    CpuFill16(0, &enemy->sprites[1].hitboxSlots[0].bounds, sizeof(enemy->sprites[1].hitboxSlots[0].bounds));
    CpuFill16(0, &enemy->sprites[2].hitboxSlots[0].bounds, sizeof(enemy->sprites[2].hitboxSlots[0].bounds));
    CpuFill16(0, &enemy->sprites[3].hitboxSlots[0].bounds, sizeof(enemy->sprites[3].hitboxSlots[0].bounds));
    CpuFill16(0, &enemy->sprites[4].hitboxSlots[0].bounds, sizeof(enemy->sprites[4].hitboxSlots[0].bounds));
}

void Muukaden_InitSprites(MuukadenBadnik *enemy, u8 type)
{
    SpriteAffineParams *tf;
    SpriteInstanceHb2 *s;
    u8 *vram;
    u8 timer;

    tf = &enemy->tf;
    timer = gStageData.timer & 7;
    vram = VramHeap_Acquire(0x40U);
    s = &enemy->sprites[1];
    s->tiles = vram;
    vram += (kMuukadenSprites[1].tileCount * TILE_SIZE_4BPP);
    s->animId = kMuukadenSprites[1].animId;
    s->variant = kMuukadenSprites[1].variant;
    s->lastVariantId = 0xFF;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;
    s->oamOrderBits = 0x480;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    Muukaden_SetupSpriteOrientation(s, tf, type, timer);
    SpriteAnim_Step((SpriteInstance *)s);

    s = &enemy->sprites[0];
    enemy->sprites[0].tiles = vram;
    vram += (kMuukadenSprites->tileCount * TILE_SIZE_4BPP);
    s->animId = kMuukadenSprites->animId;
    s->variant = kMuukadenSprites->variant;
    s->lastVariantId = -1;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;
    s->oamOrderBits = 0x480;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    Muukaden_SetupSpriteOrientation(s, tf, type, timer);
    SpriteAnim_Step((SpriteInstance *)s);

    s = &enemy->sprites[2];
    s->tiles = vram;
    vram += (kMuukadenSprites[2].tileCount * TILE_SIZE_4BPP);
    s->animId = kMuukadenSprites[2].animId;
    s->variant = kMuukadenSprites[2].variant;
    s->lastVariantId = -1;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;
    s->oamOrderBits = 0x480;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    Muukaden_SetupSpriteOrientation(s, tf, type, timer);
    SpriteAnim_Step((SpriteInstance *)s);

    s = &enemy->sprites[3];
    s->tiles = vram;
    vram += 8 * TILE_SIZE_4BPP;
    if (type == 0) {
        s->animId = kMuukadenSprites[5].animId;
        s->variant = kMuukadenSprites[5].variant;
    } else {
        s->animId = kMuukadenSprites[8].animId;
        s->variant = kMuukadenSprites[8].variant;
    }
    s->lastVariantId = -1;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;
    s->oamOrderBits = 0x480;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0x1000;
    SpriteAnim_Step((SpriteInstance *)s);

    s = &enemy->sprites[4];
    s->tiles = vram;
    if (type == 0) {
        s->animId = kMuukadenSprites[5].animId;
        s->variant = kMuukadenSprites[5].variant;
    } else {
        s->animId = kMuukadenSprites[8].animId;
        s->variant = kMuukadenSprites[8].variant;
    }
    s->lastVariantId = -1;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;
    s->oamOrderBits = 0x480;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = 0x1000;
    SpriteAnim_Step((SpriteInstance *)s);
}

void Muukaden_TaskReleaseSegments(void)
{
    PointS32 *unusedPos;
    u8 segment;
    u16 unusedHalf;
    u32 releaseDelay;
    u8 unusedByte;

    MuukadenBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    Muukaden_UpdateHeadSprite(enemy);
    Muukaden_UpdateSegmentSprites(enemy);
    Muukaden_CycleSidePartAnims(enemy);
    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        Muukaden_MoveBodyPart(enemy, &enemy->qPos, 0U);
    }
    if (Muukaden_CheckDefeatOrDespawn(enemy, enemy->sprites, &enemy->qPos) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }
    for (segment = 0; segment < enemy->movingParts - 1; segment++) {
        Muukaden_MoveBodyPart(enemy, &enemy->qSegmentPos[segment], segment + 1);
    }

    if (enemy->movingParts == 0) {
        releaseDelay = 5;
    } else {
        releaseDelay = 10;
    }

    if (++enemy->releaseTimer > releaseDelay) {
        enemy->releaseTimer = 0;
        if (enemy->movingParts == 5) {
            u8 dat3 = enemy->mapEntry->params.rawParams[4];
            if (dat3 & 8) {
                if (enemy->dir == -1) {
                    gRunningTask->entryFn = Muukaden_TaskCrawlOut;
                } else {
                    gRunningTask->entryFn = Muukaden_TaskCrawlBack;
                }
            } else {
                if (enemy->dir == 1) {
                    gRunningTask->entryFn = Muukaden_TaskCrawlOut;
                } else {
                    gRunningTask->entryFn = Muukaden_TaskCrawlBack;
                }
            }
        } else {
            enemy->movingParts++;
        }
    }
}

void Muukaden_TaskCrawlOut(void)
{
    PointS32 *unusedPos;
    u8 segment;

    MuukadenBadnik *enemy = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me;
    bool32 tailAtEnd = FALSE;

    Muukaden_UpdateHeadSprite(enemy);
    Muukaden_UpdateSegmentSprites(enemy);
    Muukaden_CycleSidePartAnims(enemy);

    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        Muukaden_MoveBodyPart(enemy, &enemy->qPos, 0U);

        for (segment = 0; segment < (enemy->movingParts - 1); segment++) {
            tailAtEnd = Muukaden_MoveBodyPart(enemy, &enemy->qSegmentPos[segment], segment + 1);
        }
    }
    if (Muukaden_CheckDefeatOrDespawn(enemy, &enemy->sprites[0], &enemy->qPos) == 1) {
        Tasks_Kill(gRunningTask);
        return;
    }

    me = enemy->mapEntry;
    MARK_PLACEMENT_SPAWNED(me);

    if (tailAtEnd == 1) {
        enemy->dir = -1;
        enemy->movingParts = 0U;
        gRunningTask->entryFn = Muukaden_TaskReleaseSegments;
    }
}

void Muukaden_TaskCrawlBack(void)
{
    PointS32 *unusedPos;
    u8 segment;

    MuukadenBadnik *enemy = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me;
    bool32 tailAtEnd = FALSE;

    Muukaden_UpdateHeadSprite(enemy);
    Muukaden_UpdateSegmentSprites(enemy);
    Muukaden_CycleSidePartAnims(enemy);

    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        Muukaden_MoveBodyPart(enemy, &enemy->qPos, 0U);

        for (segment = 0; segment < (enemy->movingParts - 1); segment++) {
            tailAtEnd = Muukaden_MoveBodyPart(enemy, &enemy->qSegmentPos[segment], segment + 1);
        }
    }
    if (Muukaden_CheckDefeatOrDespawn(enemy, &enemy->sprites[0], &enemy->qPos) == 1) {
        Tasks_Kill(gRunningTask);
        return;
    }

    if (tailAtEnd == 1) {
        enemy->dir = +1;
        enemy->movingParts = 0U;
        gRunningTask->entryFn = Muukaden_TaskReleaseSegments;
    }
}

void Muukaden_CycleSidePartAnims(MuukadenBadnik *enemy)
{
    s32 animating;
    SpriteInstanceHb2 *s;
    u8 i;

    s = &enemy->sprites[3];
    if (++enemy->sidePartTimer >= 60) {
        animating = Muukaden_UpdateSidePartSprites(enemy);

        if ((((s->animId == kMuukadenSprites[3].animId) && (s->variant == kMuukadenSprites[3].variant))
             || ((s->animId == kMuukadenSprites[6].animId) && (s->variant == kMuukadenSprites[6].variant)))
            && ((u32)enemy->sidePartTimer > 0xB3U)) {
            animating = 0;
        }

        for (i = 0; i < 2; i++) {
            if (animating == 0) {
                if (i != 0) {
                    s = &enemy->sprites[4];
                }
                if (((s->animId == kMuukadenSprites[4].animId) && (s->variant == kMuukadenSprites[4].variant))
                    || ((s->animId == kMuukadenSprites[7].animId) && (s->variant == kMuukadenSprites[7].variant))) {
                    if ((s->animId == kMuukadenSprites[4].animId) && (s->variant == kMuukadenSprites[4].variant)) {
                        s->animId = kMuukadenSprites[5].animId;
                        s->variant = kMuukadenSprites[5].variant;
                        s->lastVariantId = -1;
                    } else {
                        s->animId = kMuukadenSprites[8].animId;
                        s->variant = kMuukadenSprites[8].variant;
                        s->lastVariantId = -1;
                    }
                    if (i != 0) {
                        CpuFill16(0, &enemy->sprites[3].hitboxSlots[1].bounds, sizeof(enemy->sprites[3].hitboxSlots[1].bounds));
                    } else {
                        CpuFill16(0, &enemy->sprites[4].hitboxSlots[1].bounds, sizeof(enemy->sprites[4].hitboxSlots[1].bounds));
                    }
                    enemy->sidePartTimer = 0;
                } else {
                    if (((s->animId == kMuukadenSprites[5].animId) && (s->variant == kMuukadenSprites[5].variant))
                        || ((s->animId == kMuukadenSprites[8].animId) && (s->variant == kMuukadenSprites[8].variant))) {
                        if ((s->animId == kMuukadenSprites[5].animId) && (s->variant == kMuukadenSprites[5].variant)) {
                            s->animId = kMuukadenSprites[3].animId;
                            s->variant = kMuukadenSprites[3].variant;
                        } else {
                            s->animId = kMuukadenSprites[6].animId;
                            s->variant = kMuukadenSprites[6].variant;
                        }
                        s->lastVariantId = -1;
                        enemy->sidePartTimer = 60;
                    } else {
                        if (((s->animId == kMuukadenSprites[3].animId) && (s->variant == kMuukadenSprites[3].variant))
                            || ((s->animId == kMuukadenSprites[6].animId) && (s->variant == kMuukadenSprites[6].variant))) {
                            if ((s->animId == kMuukadenSprites[6].animId) && (s->variant == kMuukadenSprites[6].variant)) {
                                s->animId = kMuukadenSprites[7].animId;
                                s->variant = kMuukadenSprites[7].variant;
                            } else {
                                s->animId = kMuukadenSprites[4].animId;
                                s->variant = kMuukadenSprites[4].variant;
                            }
                            s->lastVariantId = -1;
                        }
                    }
                }
            }
        }
    }
}

u32 Muukaden_MoveBodyPart(MuukadenBadnik *enemy, PointS32 *qPartPos, u8 partIndex)
{
#ifndef NON_MATCHING
    s32 forMatching = enemy->tf.rotation;
#endif
    s32 atRangeEnd = 0;

    if (enemy->tf.rotation != 0) {
        qPartPos->y -= Q(enemy->dir);
        if (enemy->qTop > qPartPos->y) {
            qPartPos->y = enemy->qTop;
            atRangeEnd = 1;
        } else if (enemy->qBottom < qPartPos->y) {
            qPartPos->y = enemy->qBottom;
            atRangeEnd = 1;
        } else {
            qPartPos->x = enemy->qBasePos.x + SIN_AS_Q8(I(enemy->wavePhases[partIndex]) * 4) * 2;
            enemy->wavePhases[partIndex] += 0x400;
        }
    } else {
        qPartPos->x -= Q(enemy->dir);
        if (enemy->qLeft > qPartPos->x) {
            qPartPos->x = enemy->qLeft;
            atRangeEnd = 1;
        } else if (enemy->qRight < qPartPos->x) {
            qPartPos->x = enemy->qRight;
            atRangeEnd = 1;
        } else {
            qPartPos->y = enemy->qBasePos.y + SIN_AS_Q8(I(enemy->wavePhases[partIndex]) * 4) * 2;
            enemy->wavePhases[partIndex] += 0x400;
        }
    }
    if ((atRangeEnd == 1) && (partIndex == 4)) {
        return TRUE;
    }
    return FALSE;
}

bool32 Muukaden_DetectPlayerAhead(MuukadenBadnik *enemy)
{
    PlayerActor *p;
    s32 qDx, qDy;
    u8 i;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = Badnik_GetPlayer(i);
        if (p == NULL) {
            break;
        }

        if (enemy->tf.rotation == 0) {
            qDy = p->qWorldY - Q(WORLD_FROM_REGION_PX(0, enemy->region[1]));

            if (ABS(qDy - enemy->qPos.y) <= 0x500) {
                if ((!(enemy->sprites[0].frameFlags & 0x400) && ((p->qWorldX - Q(WORLD_FROM_REGION_PX(0, enemy->region[0]))) <= enemy->qPos.x))
                    || ((enemy->sprites[0].frameFlags & 0x400)
                        && ((p->qWorldX - Q(WORLD_FROM_REGION_PX(0, enemy->region[0]))) >= enemy->qPos.x))) {
                    enemy->reserved1C.x = p->qWorldX;
                    enemy->reserved1C.y = p->qWorldY;
                    return TRUE;
                }
            }
        } else {
            qDx = p->qWorldX - Q(WORLD_FROM_REGION_PX(0, enemy->region[0]));

            if (ABS(qDx - enemy->qPos.x) <= 0x500) {
                if (((enemy->tf.rotation != 0) && ((p->qWorldY - Q(WORLD_FROM_REGION_PX(0, enemy->region[1]))) <= enemy->qPos.y))
                    || ((enemy->tf.rotation == 0x300) && ((p->qWorldY - Q(WORLD_FROM_REGION_PX(0, enemy->region[1]))) >= enemy->qPos.y))) {
                    enemy->reserved1C.x = p->qWorldX;
                    enemy->reserved1C.y = p->qWorldY;
                    return TRUE;
                }
            }
        }
    }

    return FALSE;
}

bool32 Muukaden_CheckDefeatOrDespawn(MuukadenBadnik *enemy, SpriteInstanceHb2 *s, PointS32 *qHeadPos)
{
    BadnikHitContext hitCtx;
    SpriteInstanceHb2 *sprCurr;
    PointS32 *qPos;
    s32 unusedCounter;
    u8 i;

    for (i = 0; i < (enemy->movingParts - 1); i++) {
        if ((i == 0) || (i == 3)) {
            qPos = &enemy->qSegmentPos[i];

            sprCurr = &enemy->sprites[3];
            hitCtx.defeated = Muukaden_CheckPartPlayerContact(enemy, sprCurr, qPos, &hitCtx);
            hitCtx.spr = (SpriteInstance *)sprCurr;
            hitCtx.posX = qPos->x;
            hitCtx.posY = qPos->y;
            hitCtx.regionX = enemy->region[0];
            hitCtx.regionY = enemy->region[1];
            hitCtx.mapEntity = enemy->mapEntry;
            hitCtx.mapEntityX = enemy->savedEntryX;

            sprCurr = &enemy->sprites[4];
            hitCtx.defeated = Muukaden_CheckPartPlayerContact(enemy, sprCurr, qPos, &hitCtx);
            hitCtx.spr = (SpriteInstance *)sprCurr;
            hitCtx.posX = qPos->x;
            hitCtx.posY = qPos->y;
            hitCtx.regionX = enemy->region[0];
            hitCtx.regionY = enemy->region[1];
            hitCtx.mapEntity = enemy->mapEntry;
            hitCtx.mapEntityX = enemy->savedEntryX;
        }

        qPos = &enemy->qSegmentPos[i];
        sprCurr = &enemy->sprites[1];
        hitCtx.defeated = Muukaden_CheckPartPlayerContact(enemy, sprCurr, &enemy->qSegmentPos[i], &hitCtx);
        hitCtx.spr = (SpriteInstance *)sprCurr;
        hitCtx.posX = qPos->x;
        hitCtx.posY = qPos->y;
        hitCtx.regionX = enemy->region[0];
        hitCtx.regionY = enemy->region[1];
        hitCtx.mapEntity = enemy->mapEntry;
        hitCtx.mapEntityX = enemy->savedEntryX;
    }

    qPos = &enemy->qPos;
    sprCurr = &enemy->sprites[0];
    hitCtx.defeated = Muukaden_CheckPartPlayerContact(enemy, sprCurr, &enemy->qPos, &hitCtx);
    hitCtx.spr = (SpriteInstance *)sprCurr;
    hitCtx.posX = Q(sprCurr->x + gCameraState.x);
    hitCtx.posY = Q(sprCurr->y + gCameraState.y);

    if (hitCtx.spr->frameFlags & 0x20) {
        hitCtx.spr->x += 10;
        hitCtx.spr->y += 30;
    }

    hitCtx.regionX = 0U;
    hitCtx.regionY = 0U;
    hitCtx.mapEntity = enemy->mapEntry;
    hitCtx.mapEntityX = enemy->savedEntryX;
    return Badnik_CheckDefeatOrDespawn((BadnikHitContext *)&hitCtx);
}

void Muukaden_UpdateHeadSprite(MuukadenBadnik *enemy)
{
    SpriteInstanceHb2 *s;
    SpriteAffineParams *tf;

    tf = &enemy->tf;
    s = enemy->sprites;

    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;

    Muukaden_ApplyFacing(s, tf, enemy);

    if (FRAME_BIT_GET(s, ROT_SCALE_ENABLE)) {
        tf->x = s->x;
        tf->y = s->y;
        SpriteXform_Apply((SpriteInstance *)s, tf);
    }
    SpriteAnim_Step((SpriteInstance *)s);
    SpriteDraw_Emit((SpriteInstance *)s);
}

bool32 Muukaden_UpdateSegmentSprites(MuukadenBadnik *enemy)
{
    SpriteInstanceHb2 *s;
    u8 segment;
    u8 sidePartSegment;
    SpriteAffineParams *tf = &enemy->tf;

    sidePartSegment = 0;
    for (segment = 0; segment < 4; segment++) {
        if (segment == sidePartSegment) {
            sidePartSegment += 3;
            s = &enemy->sprites[2];
        } else {
            s = &enemy->sprites[1];
        }

        s->x = WORLD_FROM_REGION_PX(I(enemy->qSegmentPos[segment].x), enemy->region[0]) - gCameraState.x;
        s->y = WORLD_FROM_REGION_PX(I(enemy->qSegmentPos[segment].y), enemy->region[1]) - gCameraState.y;
        Muukaden_ApplyFacing(s, tf, enemy);

        if (FRAME_BIT_GET(s, ROT_SCALE_ENABLE)) {
            tf->x = s->x;
            tf->y = s->y;
            SpriteXform_Apply((SpriteInstance *)s, tf);
        }
        SpriteDraw_Emit((SpriteInstance *)s);
    }

    s = &enemy->sprites[2];
    SpriteAnim_Step((SpriteInstance *)s);
    s = &enemy->sprites[1];
    SpriteAnim_Step((SpriteInstance *)s);

    return TRUE;
}

bool32 Muukaden_UpdateSidePartSprites(MuukadenBadnik *enemy)
{
    SpriteAffineParams *tf;
    SpriteInstanceHb2 *s;
    PointS32 *unusedPos;
    s32 unusedX;
    s32 unusedY;
    s32 *unusedPtr;
    u8 unusedByte;
    u8 segment;
    u8 endedCount;

    tf = &enemy->tf;
    segment = 0;
    endedCount = 0;
    if (SpriteAnim_Step((SpriteInstance *)&enemy->sprites[3]) == ANIM_STEP_FINISHED) {
        endedCount = 1;
    }
    if (SpriteAnim_Step((SpriteInstance *)&enemy->sprites[4]) == ANIM_STEP_FINISHED) {
        endedCount += 1;
    }

    for (segment = 0; segment < 4; segment += 3) {
        s = &enemy->sprites[3];
        s->x = WORLD_FROM_REGION_PX(I(enemy->qSegmentPos[segment].x), enemy->region[0]) - gCameraState.x;
        s->y = WORLD_FROM_REGION_PX(I(enemy->qSegmentPos[segment].y), enemy->region[1]) - gCameraState.y;
        SpriteDraw_Emit((SpriteInstance *)s);
        s = &enemy->sprites[4];
        s->x = WORLD_FROM_REGION_PX(I(enemy->qSegmentPos[segment].x), enemy->region[0]) - gCameraState.x;
        s->y = WORLD_FROM_REGION_PX(I(enemy->qSegmentPos[segment].y), enemy->region[1]) - gCameraState.y;
        if (tf->rotation != 0) {
            s->frameFlags |= 0x400;
            s->x++;
        } else {
            s->frameFlags |= 0x800;
            s->y++;
        }
        SpriteDraw_Emit((SpriteInstance *)s);
    }
    if (endedCount == 2) {
        return FALSE;
    }

    return TRUE;
}

void Muukaden_CreateHorizontal(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    MuukadenBadnik *enemy;

    enemy = TASK_PAYLOAD(Tasks_Spawn(Muukaden_TaskReleaseSegments, sizeof(MuukadenBadnik), 0x2100U, 0U, Muukaden_OnDestroy));
    Muukaden_Init(enemy, me, regionX, regionY, id);
    Muukaden_InitSprites(enemy, MUUKADEN_LAYOUT_FIRST);
    MARK_PLACEMENT_SPAWNED(me);
}

void Muukaden_CreateVertical(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    MuukadenBadnik *enemy;

    enemy = TASK_PAYLOAD(Tasks_Spawn(Muukaden_TaskReleaseSegments, sizeof(MuukadenBadnik), 0x2100U, 0U, Muukaden_OnDestroy));
    Muukaden_Init(enemy, me, regionX, regionY, id);
    Muukaden_InitSprites(enemy, MUUKADEN_LAYOUT_SECOND);
    MARK_PLACEMENT_SPAWNED(me);
}

void Muukaden_SetupSpriteOrientation(SpriteInstanceHb2 *s, SpriteAffineParams *tf, u8 type, u8 affineIndexOffset)
{
    u32 unusedFlags;
    u8 unusedByte;

    s->frameFlags = 0x1000;
    switch (type) {
        case 0:
            s->frameFlags |= 0x1000;
            s->frameFlags |= 0x400;
            tf->rotation = type;
            return;
        case 1:
            if (affineIndexOffset != 0) {
                s->frameFlags |= 0x60;
                s->frameFlags |= (affineIndexOffset + 10);
            } else {
                s->frameFlags |= 0x6A;
            }
            tf->rotation = 0x100;
            tf->x = s->x;
            tf->y = s->y;
            tf->qScaleX = Q(1);
            tf->qScaleY = Q(1);
            SpriteXform_Apply((SpriteInstance *)s, tf);
            return;
    }
}

bool32 Muukaden_CheckPartPlayerContact(MuukadenBadnik *enemy, SpriteInstanceHb2 *sprCurr, PointS32 *qPartPos, BadnikHitContext *hitCtx)
{
    hitCtx->mapEntity = NULL;
    hitCtx->mapEntityX = 0;
    hitCtx->defeated = 0;
    hitCtx->spr = (SpriteInstance *)sprCurr;
    hitCtx->posX = qPartPos->x;
    hitCtx->posY = qPartPos->y;
    hitCtx->regionX = enemy->region[0];
    hitCtx->regionY = enemy->region[1];
    return Badnik_HandlePlayerContact(hitCtx);
}

void Muukaden_ApplyFacing(SpriteInstanceHb2 *s, SpriteAffineParams *tf, MuukadenBadnik *enemy)
{
    if (tf->rotation != 0) {
        if (enemy->dir < 0) {
            tf->rotation = 0x300;
        } else {
            tf->rotation = 0x100;
        }
    } else {
        if (enemy->dir < 0) {
            s->frameFlags |= 0x400;
        } else {
            s->frameFlags &= ~0x400;
        }
    }
}

void Muukaden_OnDestroy(TaskNode *t)
{
    MuukadenBadnik *enemy = TASK_PAYLOAD(t);
    VramHeap_Release(enemy->sprites[1].tiles);
}
