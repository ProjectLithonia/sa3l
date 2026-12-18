#include "global.h"
#include "trig.h"
#include "malloc_vram.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/badnik_common.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"

#define GURUGURU_SPRITE_COUNT         3
#define GURUGURU_SEGMENT_COUNT 4

typedef struct {
    /* 0x00 */ EntityPlacement *mapEntry;
    /* 0x04 */ u8 id;
    /* 0x05 */ u8 savedEntryX;
    /* 0x06 */ u8 flipY;
    /* 0x07 */ s8 direction;
    /* 0x08 */ u16 pathPhase[5]; // TODO: check size, 4 or 5?
    /* 0x12 */ u16 region[2];
    /* 0x18 */ s32 qLeft;
    /* 0x1C */ s32 qRight;
    /* 0x20 */ PointS32 qSegmentPos[GURUGURU_SEGMENT_COUNT];
    /* 0x40 */ PointS32 qPathCenter;
    /* 0x48 */ PointS32 qPos;
    /* 0x50 */ SpriteInstanceHb2 s[GURUGURU_SPRITE_COUNT];
} GuruGuruBadnik; /* size: 0xE0 */

typedef struct {
    /* 0x00 */ u8 pad00;
    /* 0x01 */ s8 pad01;
    /* 0x02 */ s8 pad02;
    /* 0x04 */ u16 region[2];
    /* 0x08 */ u16 pad08;
    /* 0x0A */ u16 pad0A;
    /* 0x0C */ s16 pad0C;
    /* 0x10 */ PointS32 qPos;
    /* 0x18 */ SpriteInstance s;
    /* 0x40 */ HitboxSlot reserved;
} GuruGuruShot; /* size: 0x48 */

extern const TileLoadEntryAnimFirst kJousunSprites[4]; // Jousun

void Task_GuruGuru(void);
void Ginpe_TaskTurnAround(void);
void Ginpe_StepPatrol(GuruGuruBadnik *enemy);
AnimStepResult Ginpe_UpdateSprite(GuruGuruBadnik *enemy);
bool32 Ginpe_CheckDefeatOrOffscreen(GuruGuruBadnik *enemy);
void Ginpe_InitSprite(GuruGuruBadnik *enemy);
void GinpeProjectile_InitSprite(GuruGuruShot *proj);
void GuruGuru_UpdatePartPos(GuruGuruBadnik *enemy, PointS32 *pos, u8 part);
bool32 GuruGuru_CheckPartPlayerHit(GuruGuruBadnik *enemy, SpriteInstanceHb2 *partSprite, PointS32 *partPos, BadnikHitContext *ctx);
s32 GuruGuru_DrawParts(GuruGuruBadnik *enemy);
s32 GuruGuru_CheckPartDefeatOrOffscreen(GuruGuruBadnik *enemy, SpriteInstanceHb2 *s, PointS32 *pos);
static bool32 CheckPlayerCollision(GuruGuruBadnik *enemy);
static void UpdateProjectilePos(GuruGuruShot *proj);
static AnimStepResult DisplayProjectile(GuruGuruShot *proj);
void GinpeProjectile_TaskExplode(void);
bool32 GinpeProjectile_CheckOffscreen(GuruGuruShot *proj);
void GuruGuru_OnDestroy(struct TaskNode *t);
void CreateGuruGuruProjectile(s32 qPosX, s32 qPosY, u16 regionX, u16 regionY, u8 param4);
void Task_GuruGuruProjectileInit(void);
void TaskDestructor_GuruGuruProjectile(struct TaskNode *t);

extern const TileLoadEntryAnimFirst kGinpeSprites[4]; // GuruGuruBadnik
extern const TileLoadEntryAnimFirst kGinpeProjectileSprites[4]; // proj
extern const u8 kYadokkProjectileRiseSpeeds[12];
extern const TileLoadEntryAnimFirst kGuruGuruSprites[6];

#define IN_HALF_OPEN_RANGE(v, min, onePastMax) (((v) >= (min)) && ((v) < onePastMax))

void GuruGuru_Init(GuruGuruBadnik *enemy, EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    s32 qX, qY;
    u16 value;
    u8 i;

    enemy->mapEntry = me;
    enemy->savedEntryX = me->x;
    enemy->id = id;
    enemy->region[0] = regionX;
    enemy->region[1] = regionY;
    qX = Q(me->x * TILE_WIDTH);
    enemy->qPos.x = qX;
    qY = Q(me->y * TILE_WIDTH);
    enemy->qPos.y = qY;

    enemy->qPathCenter.x = qX;
    enemy->qPathCenter.y = qY;

    enemy->qLeft = qX + Q(me->params.signedParams[0] * TILE_WIDTH);
    enemy->qRight = enemy->qLeft + Q(me->params.rawParams[2] * TILE_WIDTH);

    if (me->params.rawParams[4] & 0x8) {
        enemy->direction = -1;
    } else {
        enemy->direction = +1;
    }

    if ((me->params.rawParams[4] & 0x10) >> 4) {
        enemy->flipY = 1;
    } else {
        enemy->flipY = 0;
    }

    for (i = 0; i < (s32)ARRAY_COUNT(enemy->qSegmentPos); i++) {
        enemy->qSegmentPos[i].x = enemy->qPathCenter.x;
        enemy->qSegmentPos[i].y = enemy->qPathCenter.y;
        enemy->pathPhase[i] = 0;
    }

    CpuFill16(0, &enemy->s[0].hitboxSlots[1].bounds, sizeof(enemy->s[0].hitboxSlots[1].bounds));
    CpuFill16(0, &enemy->s[1].hitboxSlots[1].bounds, sizeof(enemy->s[1].hitboxSlots[1].bounds));
    CpuFill16(0, &enemy->s[2].hitboxSlots[1].bounds, sizeof(enemy->s[2].hitboxSlots[1].bounds));
    CpuFill16(0, &enemy->s[0].hitboxSlots[0].bounds, sizeof(enemy->s[0].hitboxSlots[0].bounds));
    CpuFill16(0, &enemy->s[1].hitboxSlots[0].bounds, sizeof(enemy->s[1].hitboxSlots[0].bounds));
    CpuFill16(0, &enemy->s[2].hitboxSlots[0].bounds, sizeof(enemy->s[2].hitboxSlots[0].bounds));
}

void GuruGuru_InitSprites(GuruGuruBadnik *enemy)
{
    SpriteInstanceHb2 *s;
    u8 *vram;

    vram = VramHeap_Acquire(0x16U);
    s = &enemy->s[GURUGURU_SPRITE_COUNT - 1];
    s->tiles = vram;
    vram += (kGuruGuruSprites[GURUGURU_SPRITE_COUNT - 1].tileCount << 5);
    s->animId = kGuruGuruSprites[GURUGURU_SPRITE_COUNT - 1].animId;
    s->variant = kGuruGuruSprites[GURUGURU_SPRITE_COUNT - 1].variant;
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
    if (enemy->flipY != 0) {
        s->frameFlags |= FRAME_BIT_MASK_Y_FLIP;
        s->frameFlags |= 0x1000;
    }
    SpriteAnim_Step((SpriteInstance *)s);

    s = &enemy->s[0];
    s->tiles = vram;
    vram += (kGuruGuruSprites[0].tileCount << 5);
    s->animId = kGuruGuruSprites[0].animId;
    s->variant = kGuruGuruSprites[0].variant;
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
    if (enemy->flipY != 0) {
        s->frameFlags |= FRAME_BIT_MASK_Y_FLIP;
        s->frameFlags |= 0x1000;
    }
    SpriteAnim_Step((SpriteInstance *)s);

    s = &enemy->s[1];
    s->tiles = vram;
    s->animId = kGuruGuruSprites[1].animId;
    s->variant = kGuruGuruSprites[1].variant;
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
    if (enemy->flipY != 0) {
        s->frameFlags |= FRAME_BIT_MASK_Y_FLIP;
        s->frameFlags |= 0x1000;
    }
    SpriteAnim_Step((SpriteInstance *)s);
}

void GuruGuru_TaskTrackPath()
{
    PointS32 *segmentPos;
    u32 unusedCounter;
    u8 segment;

    GuruGuruBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    GuruGuru_DrawParts(enemy);
    if (((u32)(u8)(gStageData.stageState - 1) > 1U) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        GuruGuru_UpdatePartPos(enemy, &enemy->qPos, 0U);
    }

    for (segment = 0; segment < 4; segment++) {
        segmentPos = &enemy->qSegmentPos[segment];
        GuruGuru_UpdatePartPos(enemy, segmentPos, segment + 1);
    }

    if (GuruGuru_CheckPartDefeatOrOffscreen(enemy, enemy->s, &enemy->qPathCenter) == 1) {
        Tasks_Kill(gRunningTask);
        return;
    }

    for (segment = 0; segment < 4; segment++) {
        s8 *meX;
        if (segment != 0) {
            if (segment < 2) {
                GuruGuru_CheckPartDefeatOrOffscreen(enemy, &enemy->s[2], &enemy->qSegmentPos[segment]);
            } else {
                GuruGuru_CheckPartDefeatOrOffscreen(enemy, &enemy->s[1], &enemy->qSegmentPos[segment]);
            }
        }

        // TODO: Macro?
        meX = (s8 *)&enemy->mapEntry->x;
        *meX = PLACEMENT_MARK_SPAWNED;
    }
}

void GuruGuru_UpdatePartPos(GuruGuruBadnik *enemy, PointS32 *pos, u8 part)
{
    s16 phaseStep;

    if (enemy->direction < 0) {
        phaseStep = 3;
    } else {
        phaseStep = -3;
    }

    if (part == 0) {
        enemy->pathPhase[0] = enemy->pathPhase[0] + (phaseStep * 64);
    } else if (part == 1) {
        enemy->pathPhase[1] = enemy->pathPhase[0] - (phaseStep * 512);
    } else if (part > 2) {
        if (part == 3) {
            s32 shift6 = (phaseStep << 6);
            s32 shift9 = (phaseStep << 9);
            enemy->pathPhase[3] = (enemy->pathPhase[2] - shift9 - shift6);
        } else {
            enemy->pathPhase[part] = enemy->pathPhase[part - 1] - ((phaseStep << 0x10) >> 7);
        }
    } else {
        enemy->pathPhase[part] = enemy->pathPhase[part - 1] - ((phaseStep << 0x10) >> 7);
    }
    if (enemy->direction < 0) {
        if (enemy->pathPhase[part] > 0xFF00U) {
            enemy->pathPhase[part] = 0;
        }
    } else {
        if (enemy->pathPhase[part] > 0xFF00U) {
            enemy->pathPhase[part] = 0xFF00;
        }
    }
    pos->x = enemy->qPathCenter.x + ((SIN(((enemy->pathPhase[part] >> 0x8) % 256u) * 4) >> 0x6) << 5);
    pos->y = enemy->qPathCenter.y + ((SIN(((enemy->pathPhase[part] >> 0x7) % 256u) * 4) >> 0x6) * 0x10);
}

bool32 GuruGuru_CheckPartPlayerHit(GuruGuruBadnik *enemy, SpriteInstanceHb2 *partSprite, PointS32 *partPos, BadnikHitContext *ctx)
{
    ctx->mapEntity = NULL;
    ctx->mapEntityX = 0;
    ctx->defeated = 0;
    ctx->spr = (SpriteInstance *)partSprite;

    if (partSprite == &enemy->s[0]) {
        ctx->posX = Q(enemy->s[0].x + gCameraState.x);
        ctx->posY = Q(enemy->s[0].y + gCameraState.y);
        ctx->regionX = 0;
        ctx->regionY = 0;
    } else {
        ctx->spr->hitboxSlots[1].bounds.xMin = -6;
        ctx->spr->hitboxSlots[1].bounds.yMin = -6;
        ctx->spr->hitboxSlots[1].bounds.xMax = +6;
        ctx->spr->hitboxSlots[1].bounds.yMax = +6;
        ctx->posX = partPos->x;
        ctx->posY = partPos->y;
        ctx->regionX = enemy->region[0];
        ctx->regionY = enemy->region[1];
    }

    return Badnik_HandlePlayerContact(ctx);
}

s32 GuruGuru_DrawParts(GuruGuruBadnik *enemy)
{
    SpriteInstanceHb2 *spr;
    u32 unusedScratch;
    u32 unusedScratch2;
    u8 segment;
    u16 v;

    spr = enemy->s;
    spr->x = ((enemy->qPos.x >> 8) + (enemy->region[0] << 8)) - gCameraState.x;
    spr->y = ((enemy->qPos.y >> 8) + (enemy->region[1] << 8)) - gCameraState.y;
    if ((u16)(enemy->pathPhase[0] - Q(64)) > Q(132)) {
        if (enemy->direction >= 0) {
            spr->frameFlags &= ~FRAME_BIT_MASK_X_FLIP;
        } else {
            spr->frameFlags |= FRAME_BIT_MASK_X_FLIP;
        }
    } else if (enemy->direction < 0) {
        spr->frameFlags &= ~FRAME_BIT_MASK_X_FLIP;
    } else {
        spr->frameFlags |= FRAME_BIT_MASK_X_FLIP;
    }

    if (enemy->flipY != 0) {
        spr->frameFlags |= FRAME_BIT_MASK_Y_FLIP;
    }
    SpriteDraw_Emit((SpriteInstance *)spr);

    for (segment = 0; segment < 4; segment++) {
        spr = &enemy->s[1];
        if (segment < 2) {
            spr = &enemy->s[2];
        }
        spr->x = WORLD_FROM_REGION_PX(I(enemy->qSegmentPos[segment].x), enemy->region[0]) - gCameraState.x;
        spr->y = WORLD_FROM_REGION_PX(I(enemy->qSegmentPos[segment].y), enemy->region[1]) - gCameraState.y;

        if ((u16)(enemy->pathPhase[segment] - Q(64)) > Q(132)) {
            if (enemy->direction >= 0) {
                spr->frameFlags &= ~FRAME_BIT_MASK_X_FLIP;
            } else {
                spr->frameFlags |= FRAME_BIT_MASK_X_FLIP;
            }
        } else if (enemy->direction < 0) {
            spr->frameFlags &= ~FRAME_BIT_MASK_X_FLIP;
        } else {
            spr->frameFlags |= FRAME_BIT_MASK_X_FLIP;
        }

        if (enemy->flipY != 0) {
            spr->frameFlags |= FRAME_BIT_MASK_Y_FLIP;
        }
        SpriteDraw_Emit((SpriteInstance *)spr);
    }

    return 1;
}

void GuruGuru_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    GuruGuruBadnik *enemy;

    enemy = TASK_PAYLOAD(Tasks_Spawn(GuruGuru_TaskTrackPath, sizeof(GuruGuruBadnik), 0x2100U, 0U, GuruGuru_OnDestroy));
    GuruGuru_Init(enemy, me, regionX, regionY, id);
    GuruGuru_InitSprites(enemy);

    MARK_PLACEMENT_SPAWNED(me);
}

s32 GuruGuru_CheckPartDefeatOrOffscreen(GuruGuruBadnik *enemy, SpriteInstanceHb2 *s, PointS32 *pos)
{
    BadnikHitContext ctx;
    ctx.defeated = GuruGuru_CheckPartPlayerHit(enemy, s, pos, &ctx);
    ctx.spr = (SpriteInstance *)s;
    ctx.posX = pos->x;
    ctx.posY = pos->y;
    ctx.regionX = enemy->region[0];
    ctx.regionY = enemy->region[1];
    ctx.mapEntity = enemy->mapEntry;
    ctx.mapEntityX = enemy->savedEntryX;
    return Badnik_CheckDefeatOrDespawn(&ctx);
}

void GuruGuru_OnDestroy(TaskNode *t)
{
    GuruGuruBadnik *enemy = TASK_PAYLOAD(t);
    VramHeap_Release(enemy->s[GURUGURU_SPRITE_COUNT - 1].tiles);
}
