#include "global.h"
#include "core.h"
#include "game/badnik_common.h"
#include "game/parameters/enemies.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/terrain_collision.h"
#include "game/sa3/stage/stage.h"
#include "malloc_vram.h"

typedef struct YukigasenBadnik {
    /* 0x00 */ EntityPlacement *mapEntry;
    /* 0x04 */ u8 id;
    /* 0x05 */ u8 savedEntryX;
    /* 0x06 */ u8 cooldown;
    /* 0x07 */ u8 idleLoops;
    /* 0x08 */ s8 groundDist;
    /* 0x0A */ u16 region[2];
    /* 0x0E */ u8 pad0E[0x2];
    /* 0x10 */ PointS32 qSpawn;
    /* 0x18 */ PointS32 qPos;
    /* 0x20 */ SpriteInstanceHb2 s;
} YukigasenBadnik; /* 0x50 */

typedef struct YukigasenSnowShotTag {
    /* 0x00 */ s8 reserved00;
    /* 0x01 */ s8 dir;
    /* 0x02 */ s8 baseVelY;
    /* 0x03 */ s8 pad03;
    /* 0x04 */ u16 regionX;
    /* 0x06 */ u16 regionY;
    /* 0x08 */ s16 reserved08;
    /* 0x0A */ s16 qVelX;
    /* 0x0C */ s16 qVelY;
    /* 0x0E */ u8 pad0E[0x2];
    /* 0x10 */ PointS32 qPos;
    /* 0x18 */ SpriteInstanceHb2 s;
} YukigasenSnowShot; /* 0x48 */

extern const TileLoadEntryAnimFirst kYukigasenSprites[4];
extern const TileLoadEntryAnimFirst kYukigasenSnowballSprites[4];

void Yukigasen_InitSprite(YukigasenBadnik *enemy, u8 facing);
void Yukigasen_TaskThrow(void);
void Yukigasen_TaskCooldown(void);
void YukigasenSnowball_InitSprite(YukigasenSnowShot *snowball);
bool32 YukigasenSnowball_CheckPlayerHit(YukigasenSnowShot *snowball);
void YukigasenSnowball_Move(YukigasenSnowShot *snowball);
void Yukigasen_InitState(YukigasenBadnik *enemy, s8 cooldown, EntityPlacement *me, u16 regionX, s32 regionY, s32 id);
bool32 Yukigasen_CheckDefeatOrDespawn(YukigasenBadnik *enemy);
void Yukigasen_OnDestroy(struct TaskNode *t);
void YukigasenSnowball_OnDestroy(struct TaskNode *t);
void YukigasenSnowball_Create(s32 qWorldX, s32 qWorldY, u16 regionX, u16 regionY, s8 dir);
void YukigasenSnowball_TaskBurst(void);
bool32 Yukigasen_CheckPlayerCollision(YukigasenBadnik *enemy, BadnikHitContext *collisionInfo);
AnimStepResult YukigasenSnowball_UpdateSprite(YukigasenSnowShot *snowball);

AnimStepResult Yukigasen_UpdateSprite(YukigasenBadnik *enemy);

void Yukigasen_InitSprite(YukigasenBadnik *enemy, u8 facing)
{
    u8 *tiles = VramHeap_Acquire(0x10U);
    SpriteInstanceHb2 *s = &enemy->s;

    s->tiles = tiles;
    s->animId = kYukigasenSprites[0].animId;
    s->variant = kYukigasenSprites[0].variant;
    s->lastVariantId = -1;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;
    s->oamOrderBits = 0x480;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0x1000;

    if (facing == 2) {
        s->frameFlags |= 0x400;
        s->frameFlags |= 0x1000;
    }

    s->hitboxSlots[0].index = -1;
    SpriteAnim_Step((SpriteInstance *)s);
}

void Yukigasen_TaskThrow(void)
{
    AnimStepResult acmdRes;
    s8 dir;
    YukigasenBadnik *enemy;
    void *unusedPtr;
    SpriteInstanceHb2 *s;

    enemy = TASK_PAYLOAD(gRunningTask);
    s = &enemy->s;
    s->frameFlags |= 0x40000;
    Badnik_SnapToFloor(&enemy->qPos, NULL, enemy->region, &enemy->groundDist);
    if (Yukigasen_CheckDefeatOrDespawn(enemy) == 1) {
        Tasks_Kill(gRunningTask);
        return;
    }
    acmdRes = Yukigasen_UpdateSprite(enemy);
    if (((u8)(gStageData.stageState - 1) > 1U) && (gStageData.stageState != STAGE_STATE_FROZEN) && (acmdRes == ANIM_STEP_FINISHED)) {
        if (enemy->s.frameFlags & 0x400) {
            dir = +1;
        } else {
            dir = -1;
        }
        s->animId = (u16)kYukigasenSprites[1].animId;
        s->variant = (u8)kYukigasenSprites[1].variant;
        YukigasenSnowball_Create(enemy->qPos.x, enemy->qPos.y - Q(24), enemy->region[0], enemy->region[1], dir);
        gRunningTask->entryFn = Yukigasen_TaskCooldown;
    }
}

void Yukigasen_TaskCooldown(void)
{
    AnimStepResult acmdRes;
    s8 dir;
    YukigasenBadnik *enemy;
    void *unusedPtr;
    SpriteInstanceHb2 *s;

    enemy = TASK_PAYLOAD(gRunningTask);
    s = &enemy->s;
    Badnik_SnapToFloor(&enemy->qPos, NULL, enemy->region, &enemy->groundDist);

    if (Yukigasen_CheckDefeatOrDespawn(enemy) == 1) {
        Tasks_Kill(gRunningTask);
        return;
    }

    acmdRes = Yukigasen_UpdateSprite(enemy);
    if (((u8)(gStageData.stageState - 1) > 1U) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        if (acmdRes == ANIM_STEP_FINISHED) {
            enemy->idleLoops++;
        }

        if (enemy->idleLoops >= enemy->cooldown) {
            SpriteInstanceHb2 *s = &enemy->s;
            if (enemy->s.frameFlags & 0x400) {
                dir = +1;
            } else {
                dir = -1;
            }
            s->animId = (u16)kYukigasenSprites[0].animId;
            s->variant = (u8)kYukigasenSprites[0].variant;
            enemy->idleLoops = 0;
            gRunningTask->entryFn = Yukigasen_TaskThrow;
        }
    }
}

void YukigasenSnowball_InitSprite(YukigasenSnowShot *snowball)
{
    u8 *tiles = VramHeap_Acquire(0x10U);
    SpriteInstanceHb2 *s;

    s = &snowball->s;
    s->tiles = tiles;
    s->animId = kYukigasenSnowballSprites[0].animId;
    s->variant = kYukigasenSnowballSprites[0].variant;
    s->lastVariantId = 0xFF;
    s->x = I(snowball->qPos.x) - gCameraState.x;
    s->y = I(snowball->qPos.y) - gCameraState.y;
    s->oamOrderBits = 0x4C0;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0x1000;
    s->hitboxSlots[0].index = -1;
    SpriteAnim_Step((SpriteInstance *)s);
}

void YukigasenSnowball_TaskFly()
{
    SpriteInstanceHb2 *s;
    s32 shouldBurst;

    YukigasenSnowShot *snowball = TASK_PAYLOAD(gRunningTask);

    shouldBurst = 0;
    YukigasenSnowball_UpdateSprite(snowball);
    if (((u32)(u8)(gStageData.stageState - 1) > 1U) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        s32 worldX, worldY;

        YukigasenSnowball_Move(snowball);
        if (YukigasenSnowball_CheckPlayerHit(snowball) == 1) {
            shouldBurst = 1;
        }

        worldX = I(snowball->qPos.x);
        worldY = I(snowball->qPos.y);
        worldX += (snowball->regionX << 8);
        worldY += (snowball->regionY << 8);
        if (Terrain_MeasureTileDistanceAngle(worldY, worldX, 1, 8, NULL, Terrain_ProbeTileAngleAlongY) < 0) {
            shouldBurst = 1;
        }
        if (shouldBurst == 1) {
            s = &snowball->s;
            s->animId = kYukigasenSnowballSprites[1].animId;
            s->variant = kYukigasenSnowballSprites[1].variant;
            s->frameFlags = 0;
            gRunningTask->entryFn = YukigasenSnowball_TaskBurst;
        }
    }
}

u32 YukigasenSnowball_CheckPlayerHit(YukigasenSnowShot *snowball)
{
    SpriteInstanceHb2 *s;
    u32 res;
    u8 i;
    s32 worldX, worldY;
    PlayerActor *p = NULL;

    worldX = I(snowball->qPos.x);
    worldY = I(snowball->qPos.y);
    worldX = WORLD_FROM_REGION_PX(worldX, snowball->regionX);
    worldY = WORLD_FROM_REGION_PX(worldY, snowball->regionY);
    s = &snowball->s;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = PLAYER_FROM_SLOT_A(i);

        res = EntitiesManager_IsPlayerOutOfLocalPlay(p);
        if ((res == 0) && (Player_HitboxOverlapsSprite((SpriteInstance *)s, worldX, worldY, 1, p, (s16)res) != 0)) {
            if (p->starPowerFrames == 0) {
                Player_HurtOnSpriteHitbox((SpriteInstance *)s, worldX, worldY, 1U, p);
            }
            return TRUE;
        }
    }

    return FALSE;
}

void YukigasenSnowball_Move(YukigasenSnowShot *snowball)
{
    s16 qBaseVelX;
    s16 dx, dy;

    dy = (snowball->baseVelY << 9);

    if (snowball->dir > 0) {
        qBaseVelX = (snowball->dir + 4) << 7;
    } else {
        qBaseVelX = (snowball->dir - 4) << 7;
    }

    snowball->qVelY += 16;
    dy += snowball->qVelY;
    if ((snowball->dir > 0)) {
        dx = snowball->qVelX;
        if (dx > 0) {
            snowball->qVelX += snowball->dir;
        } else if (dx < 0) {
            snowball->qVelX += snowball->dir;
        }
    }
    dx = qBaseVelX + snowball->qVelX;

    snowball->qPos.y += dy;
    snowball->qPos.x += dx >> 1;
}

void Yukigasen_CreateRight(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    YukigasenBadnik *enemy = TASK_PAYLOAD(Tasks_Spawn(Yukigasen_TaskThrow, sizeof(YukigasenBadnik), 0x2100U, 0U, Yukigasen_OnDestroy));
    Yukigasen_InitState(enemy, YUKIGASEN_INITIAL_DELAY_SHORT, me, regionX, regionY, id);
    CpuFill16(0, &enemy->s.hitboxSlots[1].bounds, sizeof(enemy->s.hitboxSlots[1].bounds));
    Yukigasen_InitSprite(enemy, 2);
    MARK_PLACEMENT_SPAWNED(me);
}

void Yukigasen_CreateLeft(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    YukigasenBadnik *enemy = TASK_PAYLOAD(Tasks_Spawn(Yukigasen_TaskThrow, sizeof(YukigasenBadnik), 0x2100U, 0U, Yukigasen_OnDestroy));
    Yukigasen_InitState(enemy, YUKIGASEN_INITIAL_DELAY_SHORT, me, regionX, regionY, id);
    CpuFill16(0, &enemy->s.hitboxSlots[1].bounds, sizeof(enemy->s.hitboxSlots[1].bounds));
    Yukigasen_InitSprite(enemy, 3);
    MARK_PLACEMENT_SPAWNED(me);
}

void Yukigasen_CreateRightHighCooldown(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    YukigasenBadnik *enemy = TASK_PAYLOAD(Tasks_Spawn(Yukigasen_TaskThrow, sizeof(YukigasenBadnik), 0x2100U, 0U, Yukigasen_OnDestroy));
    Yukigasen_InitState(enemy, YUKIGASEN_INITIAL_DELAY_LONG, me, regionX, regionY, id);
    CpuFill16(0, &enemy->s.hitboxSlots[1].bounds, sizeof(enemy->s.hitboxSlots[1].bounds));
    Yukigasen_InitSprite(enemy, 2);
    MARK_PLACEMENT_SPAWNED(me);
}

void Yukigasen_CreateLeftHighCooldown(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    YukigasenBadnik *enemy = TASK_PAYLOAD(Tasks_Spawn(Yukigasen_TaskThrow, sizeof(YukigasenBadnik), 0x2100U, 0U, Yukigasen_OnDestroy));
    Yukigasen_InitState(enemy, YUKIGASEN_INITIAL_DELAY_LONG, me, regionX, regionY, id);
    CpuFill16(0, &enemy->s.hitboxSlots[1].bounds, sizeof(enemy->s.hitboxSlots[1].bounds));
    Yukigasen_InitSprite(enemy, 3);
    MARK_PLACEMENT_SPAWNED(me);
}

void Yukigasen_InitState(YukigasenBadnik *enemy, s8 cooldown, EntityPlacement *me, u16 regionX, s32 regionY, s32 id)
{
    enemy->id = id;
    enemy->mapEntry = me;
    enemy->savedEntryX = me->x;
    enemy->region[0] = regionX;
    enemy->region[1] = regionY;
    enemy->qPos.x = Q(me->x * TILE_WIDTH);
    enemy->qPos.y = Q(me->y * TILE_WIDTH);
    enemy->qSpawn.x = enemy->qPos.x;
    enemy->qSpawn.y = enemy->qPos.y;
    enemy->groundDist = 0;
    enemy->cooldown = cooldown;
    enemy->idleLoops = 0;
}

AnimStepResult Yukigasen_UpdateSprite(YukigasenBadnik *enemy)
{
    SpriteInstanceHb2 *s;
    AnimStepResult acmdRes;

    s = &enemy->s;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;
    acmdRes = SpriteAnim_Step((SpriteInstance *)s);
    SpriteDraw_Emit((SpriteInstance *)s);
    return acmdRes;
}

bool32 Yukigasen_CheckDefeatOrDespawn(YukigasenBadnik *enemy)
{
    BadnikHitContext collisionInfo;
    collisionInfo.defeated = Yukigasen_CheckPlayerCollision(enemy, &collisionInfo);
    collisionInfo.spr = (SpriteInstance *)&enemy->s;
    collisionInfo.posX = enemy->qSpawn.x;
    collisionInfo.posY = enemy->qSpawn.y;
    collisionInfo.regionX = enemy->region[0];
    collisionInfo.regionY = enemy->region[1];
    collisionInfo.mapEntity = enemy->mapEntry;
    collisionInfo.mapEntityX = enemy->savedEntryX;
    return Badnik_CheckDefeatOrDespawn(&collisionInfo);
}

bool32 Yukigasen_CheckPlayerCollision(YukigasenBadnik *enemy, BadnikHitContext *collisionInfo)
{
    collisionInfo->mapEntity = NULL;
    collisionInfo->mapEntityX = 0;
    collisionInfo->defeated = 0;
    collisionInfo->spr = (SpriteInstance *)&enemy->s;
    collisionInfo->posX = enemy->qPos.x;
    collisionInfo->posY = enemy->qPos.y;
    collisionInfo->regionX = enemy->region[0];
    collisionInfo->regionY = enemy->region[1];
    return Badnik_HandlePlayerContact(collisionInfo);
}

void Yukigasen_OnDestroy(TaskNode *t)
{
    YukigasenBadnik *enemy = TASK_PAYLOAD(t);
    VramHeap_Release(enemy->s.tiles);
}

void YukigasenSnowball_Create(s32 qWorldX, s32 qWorldY, u16 regionX, u16 regionY, s8 dir)
{
    YukigasenSnowShot *snowball;

    snowball = TASK_PAYLOAD(Tasks_Spawn(YukigasenSnowball_TaskFly, sizeof(YukigasenSnowShot), 0x4040U, 0U, YukigasenSnowball_OnDestroy));
    snowball->qPos.x = qWorldX;
    snowball->qPos.y = qWorldY;
    snowball->regionX = regionX;
    snowball->regionY = regionY;
    snowball->reserved00 = 0;
    snowball->dir = dir;
    snowball->baseVelY = 0;
    snowball->qVelX = dir * Q(5);
    snowball->qVelY = 0;
    snowball->reserved08 = 0;
    CpuFill16(0, &snowball->s.hitboxSlots[1].bounds, sizeof(snowball->s.hitboxSlots[1].bounds));
    YukigasenSnowball_InitSprite(snowball);
}

void YukigasenSnowball_TaskBurst(void)
{
    YukigasenSnowShot *snowball = TASK_PAYLOAD(gRunningTask);
    AnimStepResult acmdRes = YukigasenSnowball_UpdateSprite(snowball);

    YukigasenSnowball_CheckPlayerHit(snowball);

    if (acmdRes == ANIM_STEP_FINISHED) {
        Tasks_Kill(gRunningTask);
        return;
    }
}

AnimStepResult YukigasenSnowball_UpdateSprite(YukigasenSnowShot *snowball)
{
    SpriteInstanceHb2 *s;
    s32 acmdRes;

    s = &snowball->s;
    s->x = WORLD_FROM_REGION_PX(I(snowball->qPos.x), snowball->regionX) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(snowball->qPos.y), snowball->regionY) - gCameraState.y;
    acmdRes = SpriteAnim_Step((SpriteInstance *)s);
    SpriteDraw_Emit((SpriteInstance *)s);
    return acmdRes;
}

void YukigasenSnowball_OnDestroy(TaskNode *t)
{
    YukigasenSnowShot *snowball = TASK_PAYLOAD(t);
    VramHeap_Release(snowball->s.tiles);
}
