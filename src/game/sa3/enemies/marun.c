#include "global.h"
#include "sprite.h"
#include "task.h"
#include "malloc_vram.h"
#include "constants/zones.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/terrain_collision.h"
#include "game/badnik_common.h"
#include "game/sa3/stage/stage.h"

typedef struct {
    /* 0x00 */ EntityPlacement *mapEntry;
    /* 0x04 */ u8 hitWall;
    /* 0x05 */ u8 hasRolled;
    /* 0x06 */ u8 id;
    /* 0x07 */ u8 savedEntryX;
    /* 0x08 */ bool8 isCurled;
    /* 0x09 */ u8 groundDist;
    /* 0x0A */ s8 direction;
    /* 0x0C */ u16 region[2];
    /* 0x10 */ u16 rotation;
    /* 0x12 */ s16 timer;
    /* 0x14 */ s32 speed;
    /* 0x18 */ s32 qFallSpeed;
    /* 0x1C */ PointS32 qSpawn;
    /* 0x24 */ PointS32 qPos;
    /* 0x2C */ SpriteAffineParams tfRoll;
    /* 0x38 */ SpriteInstance s;
    /* 0x60 */ HitboxSlot reserved;
} MarunBadnik; /* size: 0x68 */

extern const TileLoadEntryAnimFirst kMarunSprites[];

void Marun_InitSprite(MarunBadnik *enemy);
bool32 Marun_IsPlayerAhead(MarunBadnik *enemy);
bool32 Marun_CheckPlayerCollision(MarunBadnik *enemy, BadnikHitContext *collisionInfo);
void Marun_TaskCurlUp(void);
bool32 Marun_CheckDefeatOrDespawn(MarunBadnik *enemy);
AnimStepResult Marun_UpdateSprite(MarunBadnik *enemy);
void Marun_MoveRolling(MarunBadnik *enemy);
void Marun_TaskRoll(void);
void Marun_TaskUncurl(void);
void Marun_OnDestroy(struct TaskNode *t);
void Marun_TaskIdle(void);

void Marun_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(Marun_TaskIdle, sizeof(MarunBadnik), 0x2100, 0, Marun_OnDestroy);

    MarunBadnik *enemy = TASK_PAYLOAD(t);
    s32 qX, qY;

    enemy->hitWall = 0;
    enemy->id = id;
    enemy->mapEntry = me;
    enemy->savedEntryX = me->x;
    enemy->isCurled = FALSE;
    enemy->region[0] = regionX;
    enemy->region[1] = regionY;

    qX = Q(me->x * TILE_WIDTH);
    enemy->qPos.x = qX;
    qY = Q(me->y * TILE_WIDTH);
    enemy->qPos.y = qY;

    enemy->qSpawn.x = qX;
    enemy->qSpawn.y = qY;

    enemy->rotation = 0;
    enemy->groundDist = 0;
    enemy->speed = Q(2);
    enemy->qFallSpeed = 0;
    enemy->timer = 0;
    enemy->hasRolled = 0;

    if (me->params.rawParams[4] & 0x8) {
        enemy->direction = -1;
    } else {
        enemy->direction = +1;
    }

    CpuFill16(0, &enemy->s.hitboxSlots[1].bounds.xMin, sizeof(enemy->s.hitboxSlots[1].bounds));

    Marun_InitSprite(enemy);

    MARK_PLACEMENT_SPAWNED(me);
}

void Marun_InitSprite(MarunBadnik *enemy)
{
    void *tiles = VramHeap_Acquire(0x11);
    SpriteInstance *s = &enemy->s;
    SpriteAffineParams *transform = &enemy->tfRoll;

    s->tiles = tiles;
    s->animId = kMarunSprites[0].animId;
    s->variant = kMarunSprites[0].variant;
    s->lastVariantId = -1;

    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;

    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(18);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);

    if (enemy->direction < 0) {
        s->frameFlags |= FRAME_BIT_MASK_X_FLIP;
    }

    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;

    enemy->tfRoll.rotation = 0;
    transform->x = s->x;
    transform->y = s->y;
    transform->qScaleX = Q(1);
    transform->qScaleY = Q(1);

    SpriteXform_Apply(s, transform);
    SpriteAnim_Step(s);
}

void Marun_TaskIdle(void)
{
    MarunBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    Badnik_SnapToFloor(&enemy->qPos, &enemy->qSpawn, enemy->region, (s8 *)&enemy->groundDist);

    if ((gStageData.stageState != STAGE_STATE_INTRO) && (gStageData.stageState != STAGE_STATE_WAIT_START) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        bool32 result = Marun_IsPlayerAhead(enemy);

        if ((result == TRUE) && ((enemy->hitWall == 0) && (enemy->hasRolled == 0))) {
            SpriteInstance *sprite = &enemy->s;

            sprite->animId = kMarunSprites[1].animId;
            sprite->variant = kMarunSprites[1].variant;
            sprite->lastVariantId = 0xFF;

            CpuFill16(0, &enemy->s.hitboxSlots[1].bounds, sizeof(HitRect8));
            CpuFill16(0, &enemy->s.hitboxSlots[0].bounds, sizeof(HitRect8));

            SpriteAnim_Step(sprite);

            enemy->isCurled = result;
            gRunningTask->entryFn = Marun_TaskCurlUp;
            return;
        }
    }

    if (Marun_CheckDefeatOrDespawn(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
        return;
    }

    Marun_UpdateSprite(enemy);
}

void Marun_TaskCurlUp(void)
{
    MarunBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    Badnik_SnapToFloor(&enemy->qPos, &enemy->qSpawn, enemy->region, (s8 *)&enemy->groundDist);

    if (gStageData.stageState != STAGE_STATE_INTRO && gStageData.stageState != STAGE_STATE_WAIT_START && gStageData.stageState != STAGE_STATE_FROZEN && Marun_UpdateSprite(enemy) == 0) {
        SpriteInstance *sprite = &enemy->s;
        sprite->animId = kMarunSprites[2].animId;
        sprite->variant = kMarunSprites[2].variant;
        sprite->lastVariantId = 0xFF;
        sprite->frameFlags |= FRAME_BIT_FIELD(ROT_SCALE_ENABLE, 1) | FRAME_BIT_FIELD(ROT_SCALE_DOUBLE_SIZE, 1) | FRAME_BIT_FIELD(ROT_SCALE, 10);

        enemy->qPos.x -= Q(16);

        CpuFill16(0, &enemy->s.hitboxSlots[1].bounds, sizeof(HitRect8));
        CpuFill16(0, &enemy->s.hitboxSlots[0].bounds, sizeof(HitRect8));

        SpriteAnim_Step(sprite);

        gRunningTask->entryFn = Marun_TaskRoll;
    } else if (Marun_CheckDefeatOrDespawn(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
    }
}

void Marun_TaskRoll(void)
{
    MarunBadnik *enemy = TASK_PAYLOAD(gRunningTask);
    s8 res = 0;
    s32 x, y;
    s32 unusedSlot1;
    s32 unusedSlot0;

    Marun_MoveRolling(enemy);

    x = I(enemy->qPos.x);
    y = I(enemy->qPos.y);

    x = WORLD_FROM_REGION_PX(x, enemy->region[0]);
    y = WORLD_FROM_REGION_PX(y, enemy->region[1]);

    if (enemy->direction > 0) {
        res = Terrain_MeasureTileDistanceAngle(x, y - 8, 1, -8, 0, Terrain_ProbeTileAngleAlongX);

        if (res < 0) {
            enemy->qPos.x -= Q(res);
            enemy->qPos.x += Q(8);

            enemy->hitWall = 1;
            enemy->speed = 0;
        }
    } else {
        res = Terrain_MeasureTileDistanceAngle(x + 8, y - 8, 1, 8, 0, Terrain_ProbeTileAngleAlongX);

        if (res < 0) {
            enemy->qPos.x += Q(res);
            enemy->qPos.x -= Q(8);

            enemy->hitWall = 1;
            enemy->speed = 0;
        }
    }

    if ((gStageData.stageState != STAGE_STATE_INTRO && gStageData.stageState != STAGE_STATE_WAIT_START && gStageData.stageState != STAGE_STATE_FROZEN)) {
        if (++enemy->timer > DURATION_FRAMES(0, 6) || res < 0) {
            SpriteInstance *s = &enemy->s;

            s->animId = kMarunSprites[3].animId;
            s->variant = kMarunSprites[3].variant;
            s->lastVariantId = 0xFF;

            CpuFill16(0, &enemy->s.hitboxSlots[1].bounds, sizeof(HitRect8));
            CpuFill16(0, &enemy->s.hitboxSlots[0].bounds, sizeof(HitRect8));

            s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);

            if (enemy->direction < 0) {
                FRAME_BIT_RAISE(s, X_FLIP);
            }

            if (enemy->direction > 0) {
                enemy->qPos.x += Q(19);
            } else {
                enemy->qPos.x += Q(13);
            }

            SpriteAnim_Step(s);

            enemy->rotation = 0;
            enemy->timer = 0;
            enemy->speed = Q(2);
            enemy->qFallSpeed = 0;
            enemy->isCurled = FALSE;
            enemy->hasRolled = 1;

            gRunningTask->entryFn = Marun_TaskUncurl;
            return;
        }
    }

    if (Marun_CheckDefeatOrDespawn(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
    } else {
        Marun_UpdateSprite(enemy);
    }
}

void Marun_TaskUncurl(void)
{
    MarunBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    if (enemy->hitWall == 0) {
        Badnik_SnapToFloor(&enemy->qPos, &enemy->qSpawn, enemy->region, (s8 *)&enemy->groundDist);
    }

    if (Marun_UpdateSprite(enemy) == 0) {
        SpriteInstance *s = &enemy->s;

        s->animId = kMarunSprites[0].animId;
        s->variant = kMarunSprites[0].variant;
        s->lastVariantId = 0xFF;

        CpuFill16(0, &enemy->s.hitboxSlots[1].bounds, sizeof(HitRect8));
        CpuFill16(0, &enemy->s.hitboxSlots[0].bounds, sizeof(HitRect8));

        SpriteAnim_Step(s);

        enemy->rotation = 0;
        enemy->timer = 0;
        enemy->speed = Q(2);
        enemy->qFallSpeed = 0;

        gRunningTask->entryFn = Marun_TaskIdle;
    } else if (Marun_CheckDefeatOrDespawn(enemy) == TRUE) {
        Tasks_Kill(gRunningTask);
    }
}

void Marun_MoveRolling(MarunBadnik *enemy)
{
    s32 screenX;
    s32 screenY;
    s8 res;

    if (enemy->direction < 0) {
        enemy->qPos.x += 0x100 + enemy->speed;
        enemy->rotation += Q(16. / 256.);
    } else {
        enemy->qPos.x -= 0x100 + enemy->speed;
        enemy->rotation -= Q(16. / 256.);
    }

    screenX = I(enemy->qPos.x);
    screenY = I(enemy->qPos.y);

    screenX = WORLD_FROM_REGION_PX(screenX, enemy->region[0]);
    screenY = WORLD_FROM_REGION_PX(screenY, enemy->region[1]);

    if ((res = Terrain_MeasureTileDistanceAngle(screenY, screenX, 1, 8, NULL, Terrain_ProbeTileAngleAlongY) <= 0 ? 0 : 1)) {
        enemy->qPos.y += Q(res);

        screenX = I(enemy->qPos.x);
        screenY = I(enemy->qPos.y);

        screenX = WORLD_FROM_REGION_PX(screenX, enemy->region[0]);
        screenY = WORLD_FROM_REGION_PX(screenY, enemy->region[1]);

        if (Terrain_MeasureTileDistanceAngle(screenY, screenX, 1, 8, NULL, Terrain_ProbeTileAngleAlongY) > 0) {
            enemy->qPos.y += enemy->qFallSpeed;
            enemy->qFallSpeed += 0x20;
        }
    } else {
        enemy->qFallSpeed = 0;
        Badnik_SnapToFloor(&enemy->qPos, &enemy->qSpawn, enemy->region, (s8 *)&enemy->groundDist);
    }

    if (enemy->speed > 0) {
        enemy->speed -= 4;
    } else {
        enemy->speed = 0;
    }
}

bool32 Marun_IsPlayerAhead(MarunBadnik *enemy)
{
    SpriteInstance *s = &enemy->s;
    s32 worldX;
    s32 worldY;
    u8 i;

    worldX = I(enemy->qPos.x);
    worldY = I(enemy->qPos.y);
    worldX = (WORLD_FROM_REGION_PX(worldX, enemy->region[0]));
    worldY = (WORLD_FROM_REGION_PX(worldY, enemy->region[1]));

    for (i = 0; i < 2; i++) {
        PlayerActor *p = Badnik_GetPlayer(i);
        if (!p) {
            break;
        }

        if (s->frameFlags & FRAME_BIT_MASK_X_FLIP) {
            if (I(p->qWorldX) - worldX > 0 && (I(p->qWorldX) - worldX) < DISPLAY_CENTER_Y
                && (I(p->qWorldY) < worldY + DISPLAY_CENTER_Y && I(p->qWorldY) > worldY - 0x10)) {
                return TRUE;
            }

            if (s->frameFlags & FRAME_BIT_MASK_X_FLIP) {
                continue;
            }
        }

        if (worldX - I(p->qWorldX) > 0 && worldX - I(p->qWorldX) < DISPLAY_CENTER_Y
            && (I(p->qWorldY) < worldY + DISPLAY_CENTER_Y && I(p->qWorldY) > worldY - 0x10)) {
            return TRUE;
        }
    }

    return FALSE;
}

bool32 Marun_CheckDefeatOrDespawn(MarunBadnik *enemy)
{
    BadnikHitContext collisionInfo;
    bool32 result;

    if (enemy->isCurled != TRUE) {
        enemy->s.hitboxSlots[0].bounds.xMin -= 16;
        enemy->s.hitboxSlots[0].bounds.yMin -= 16;
        enemy->s.hitboxSlots[0].bounds.xMax -= 16;
        enemy->s.hitboxSlots[0].bounds.yMax -= 16;

        enemy->s.hitboxSlots[1].bounds.xMin -= 16;
        enemy->s.hitboxSlots[1].bounds.yMin -= 16;
        enemy->s.hitboxSlots[1].bounds.xMax -= 16;
        enemy->s.hitboxSlots[1].bounds.yMax -= 16;
    }

    if (enemy->isCurled == TRUE) {
        enemy->s.hitboxSlots[0].bounds.xMin = -4;
        enemy->s.hitboxSlots[0].bounds.yMin = -4;
        enemy->s.hitboxSlots[0].bounds.xMax = +4;
        enemy->s.hitboxSlots[0].bounds.yMax = +4;
    }

    collisionInfo.defeated = Marun_CheckPlayerCollision(enemy, &collisionInfo);
    collisionInfo.spr = &enemy->s;
    collisionInfo.posX = enemy->qSpawn.x;
    collisionInfo.posY = enemy->qSpawn.y;
    collisionInfo.regionX = enemy->region[0];
    collisionInfo.regionY = enemy->region[1];
    collisionInfo.mapEntity = enemy->mapEntry;
    *(u8 *)((char *)&collisionInfo + 8) = enemy->savedEntryX;

    result = Badnik_CheckDefeatOrDespawn(&collisionInfo);

    if (enemy->isCurled != TRUE) {
        enemy->s.hitboxSlots[0].bounds.xMin += 16;
        enemy->s.hitboxSlots[0].bounds.yMin += 16;
        enemy->s.hitboxSlots[0].bounds.xMax += 16;
        enemy->s.hitboxSlots[0].bounds.yMax += 16;

        enemy->s.hitboxSlots[1].bounds.xMin += 16;
        enemy->s.hitboxSlots[1].bounds.yMin += 16;
        enemy->s.hitboxSlots[1].bounds.xMax += 16;
        enemy->s.hitboxSlots[1].bounds.yMax += 16;
    }

    if (enemy->isCurled == TRUE) {
        enemy->s.hitboxSlots[0].bounds.xMin = 0;
        enemy->s.hitboxSlots[0].bounds.yMin = 0;
        enemy->s.hitboxSlots[0].bounds.xMax = 0;
        enemy->s.hitboxSlots[0].bounds.yMax = 0;
    }

    return result;
}

AnimStepResult Marun_UpdateSprite(MarunBadnik *enemy)
{
    AnimStepResult result;
    SpriteInstance *s = &enemy->s;
    SpriteAffineParams *transform = &enemy->tfRoll;
    s32 screenX, screenY;

    screenX = I(enemy->qPos.x) + (enemy->region[0] * STAGE_REGION_PX);
    s->x = screenX - gCameraState.x;

    screenY = I(enemy->qPos.y) + (enemy->region[1] * STAGE_REGION_PX);
    s->y = screenY - gCameraState.y;

    if (s->animId == kMarunSprites[2].animId && s->variant == kMarunSprites[2].variant) {
        s->y -= 0xB;
    } else {
        s->y += 6;
    }

    transform->rotation = enemy->rotation;
    transform->x = s->x;
    transform->y = s->y;

    SpriteXform_Apply(s, transform);
    result = SpriteAnim_Step(s);
    SpriteDraw_Emit(s);

    return result;
}

bool32 Marun_CheckPlayerCollision(MarunBadnik *enemy, BadnikHitContext *collisionInfo)
{
    SpriteInstance *s;

    collisionInfo->mapEntity = NULL;
    collisionInfo->mapEntityX = 0;
    collisionInfo->defeated = 0;

    s = &enemy->s;
    collisionInfo->spr = s;
    collisionInfo->posX = enemy->qPos.x;
    collisionInfo->posY = enemy->qPos.y;
    collisionInfo->regionX = enemy->region[0];
    collisionInfo->regionY = enemy->region[1];

    return Badnik_HandlePlayerContact(collisionInfo);
}

void Marun_OnDestroy(struct TaskNode *t)
{
    MarunBadnik *enemy = TASK_PAYLOAD(t);
    VramHeap_Release(enemy->s.tiles);
}
