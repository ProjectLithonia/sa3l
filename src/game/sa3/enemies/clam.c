#include "global.h"
#include "core.h"
#include "trig.h"
#include "malloc_vram.h"
#include "game/sa3/stage/stage.h"
#include "game/shared/stage/camera.h"
#include "game/badnik_common.h"
#include "game/shared/stage/entity.h"

typedef struct ClamBadnik {
    /* 0x00 */ EntityPlacement *mapEntry;
    /* 0x04 */ u8 onCeiling;
    /* 0x05 */ u8 id;
    /* 0x06 */ u8 savedEntryX;
    /* 0x07 */ u8 attackStep;
    /* 0x08 */ s8 surfaceDist;
    /* 0x09 */ s8 direction;
    /* 0x0A */ u16 region[2];
    /* 0x0E */ s16 attackCooldown;
    /* 0x10 */ PointS32 qSpawnPos;
    /* 0x18 */ PointS32 qPos;
    /* 0x20 */ SpriteInstanceHb2 s;
} ClamBadnik; /* 0x58 */

typedef struct ClamShot {
    /* 0x00 */ u8 onCeiling;
    /* 0x01 */ u8 facingRight;
    /* 0x02 */ u16 region[2];
    /* 0x06 */ u8 pad06[0x2];
    /* 0x08 */ s32 travelProgress;
    /* 0x0C */ PointS32 qPos;
    /* 0x14 */ s32 qOffsetX;
    /* 0x18 */ s32 qOffsetY;
    /* 0x1C */ SpriteInstanceHb2 s;
} ClamShot; /* 0x4C */

void Clam_InitSprite(ClamBadnik *enemy);
void Clam_TaskIdle(void);
AnimStepResult Clam_UpdateSprite(ClamBadnik *enemy);
bool32 Clam_CheckDefeatOrDespawn(ClamBadnik *enemy);
bool32 Clam_IsPlayerAhead(ClamBadnik *enemy);
void Clam_TaskShoot(void);
void Clam_TaskWindDown(void);
void ClamProj_TaskFly(void);
void ClamProj_OnDestroy(struct TaskNode *t);
bool32 Clam_CheckPlayerHit(ClamBadnik *enemy, BadnikHitContext *hitInfo);
void Clam_OnDestroy(struct TaskNode *t);
void ClamProj_Create(s32 x, s32 y, u16 regionX, u16 regionY, bool8 facingRight, u8 onCeiling);

extern const TileLoadEntryAnimFirst kClamSprites[6];

void ClamProj_InitSprite(ClamShot *proj);
bool32 ClamProj_Move(ClamShot *proj);

void Clam_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(Clam_TaskIdle, sizeof(ClamBadnik), 0x2100, 0, Clam_OnDestroy);

    ClamBadnik *enemy = TASK_PAYLOAD(t);
    s32 qX, qY;
    u8 val;

    enemy->id = id;
    enemy->mapEntry = me;
    enemy->savedEntryX = me->x;
    enemy->region[0] = regionX;
    enemy->region[1] = regionY;

    enemy->qPos.x = Q(me->x * TILE_WIDTH);
    enemy->qPos.y = Q(me->y * TILE_WIDTH);
    enemy->qSpawnPos.x = enemy->qPos.x;
    enemy->qSpawnPos.y = enemy->qPos.y;

    enemy->attackCooldown = 0;
    enemy->attackStep = 0;
    enemy->surfaceDist = 0;

    if (me->params.rawParams[4] & 0x8) {
        enemy->direction = -1;
    } else {
        enemy->direction = +1;
    }

    val = (me->params.rawParams[4] & 0x10) >> 4;
    if (val) {
        enemy->onCeiling = 1;
    } else {
        enemy->onCeiling = 0;
    }

    CpuFill16(0, &enemy->s.hitboxSlots[1].bounds, sizeof(enemy->s.hitboxSlots[1].bounds));

    Clam_InitSprite(enemy);

    MARK_PLACEMENT_SPAWNED(me);
}

void Clam_InitSprite(ClamBadnik *enemy)
{
    u8 *vram = VramHeap_Acquire(0x10U);
    SpriteInstanceHb2 *s;

    s = &enemy->s;
    s->tiles = vram;
    s->animId = kClamSprites[0].animId;
    s->variant = kClamSprites[0].variant;
    s->lastVariantId = -1;
    s->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(18);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0x1000;

    if (enemy->direction < 0) {
        s->frameFlags |= 0x400;
        s->frameFlags |= 0x1000;
    }

    if (enemy->onCeiling != 0) {
        s->frameFlags |= 0x800;
    }
    s->hitboxSlots[0].index = -1;
    SpriteAnim_Step((SpriteInstance *)s);
}

void Clam_TaskIdle()
{
    ClamBadnik *enemy = TASK_PAYLOAD(gRunningTask);

    if (enemy->onCeiling != 0) {
        Badnik_SnapToCeiling(&enemy->qPos, NULL, enemy->region, &enemy->surfaceDist);
    } else {
        Badnik_SnapToFloor(&enemy->qPos, NULL, enemy->region, &enemy->surfaceDist);
    }
    Clam_UpdateSprite(enemy);
    if (Clam_CheckDefeatOrDespawn(enemy) == 1) {
        Tasks_Kill(gRunningTask);
        return;
    }
    if (((u8)(gStageData.stageState - 1) > 1U) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        if ((enemy->attackCooldown == 0) && (Clam_IsPlayerAhead(enemy) == 1)) {
            SpriteInstanceHb2 *s = &enemy->s;
            s->animId = kClamSprites[1].animId;
            s->variant = kClamSprites[1].variant;
            s->lastVariantId = -1;
            gRunningTask->entryFn = Clam_TaskShoot;
            return;
        }
        if (enemy->attackCooldown > 0) {
            enemy->attackCooldown--;
        }
    }
}

void Clam_TaskShoot()
{
    ClamBadnik *enemy = TASK_PAYLOAD(gRunningTask);
    SpriteInstanceHb2 *s;
    AnimStepResult acmdRes;
    bool8 b;

    if (enemy->onCeiling != 0) {
        Badnik_SnapToCeiling(&enemy->qPos, 0, enemy->region, &enemy->surfaceDist);
    } else {
        Badnik_SnapToFloor(&enemy->qPos, NULL, enemy->region, &enemy->surfaceDist);
    }

    acmdRes = Clam_UpdateSprite(enemy);

    if (((u8)(gStageData.stageState - 1) > 1U) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        if (acmdRes == ANIM_STEP_FINISHED) {
            s = &enemy->s;
            s->animId = kClamSprites[3].animId;
            s->variant = kClamSprites[3].variant;
            s->lastVariantId = -1;
            if ((u8)enemy->attackStep == 3) {
                s->animId = kClamSprites[2].animId;
                s->variant = kClamSprites[2].variant;
                s->lastVariantId = -1;
                gRunningTask->entryFn = Clam_TaskWindDown;
                return;
            }

            b = (-(s->frameFlags & 0x400)) >> 31;
            ClamProj_Create(enemy->qPos.x, enemy->qPos.y, enemy->region[0], enemy->region[1], b, enemy->onCeiling);
            enemy->attackStep++;
        }

        if (Clam_CheckDefeatOrDespawn(enemy) == 1) {
            Tasks_Kill(gRunningTask);
        }
    }
}

void Clam_TaskWindDown(void)
{
    ClamBadnik *enemy = TASK_PAYLOAD(gRunningTask);
    SpriteInstanceHb2 *s;
    AnimStepResult acmdRes;

    if (enemy->onCeiling != 0) {
        Badnik_SnapToCeiling(&enemy->qPos, 0, enemy->region, &enemy->surfaceDist);
    } else {
        Badnik_SnapToFloor(&enemy->qPos, NULL, enemy->region, &enemy->surfaceDist);
    }
    acmdRes = Clam_UpdateSprite(enemy);
    if (((u8)(gStageData.stageState - 1) > 1U) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        if (acmdRes == ANIM_STEP_FINISHED) {
            s = &enemy->s;
            s->animId = kClamSprites[4].animId;
            s->variant = kClamSprites[4].variant;
            s->lastVariantId = -1;

            if (enemy->attackStep == 4) {
                s->animId = kClamSprites[0].animId;
                s->variant = kClamSprites[0].variant;
                s->lastVariantId = -1;
                enemy->attackCooldown = 0x78;
                enemy->attackStep = 0;
                gRunningTask->entryFn = Clam_TaskIdle;
                return;
            }
            enemy->attackStep++;
        }

        if (Clam_CheckDefeatOrDespawn(enemy) == 1) {
            Tasks_Kill(gRunningTask);
        }
    }
}

void ClamProj_InitSprite(ClamShot *proj)
{
    u8 *vram = VramHeap_Acquire(1U);
    SpriteInstanceHb2 *s;

    s = &proj->s;
    s->tiles = vram;
    s->animId = kClamSprites[5].animId;
    s->variant = kClamSprites[5].variant;
    s->lastVariantId = -1;
    s->x = WORLD_FROM_REGION_PX(I(proj->qPos.x), proj->region[0]) - gCameraState.x;
    s->y = WORLD_FROM_REGION_PX(I(proj->qPos.y), proj->region[1]) - gCameraState.y;
    s->oamOrderBits = 0x4C0;
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->playbackRate = 0x10;
    s->paletteSlot = 0;
    s->frameFlags = 0x1000;
    s->hitboxSlots[0].index = -1;
    SpriteAnim_Step((SpriteInstance *)s);
}

bool32 ClamProj_Move(ClamShot *proj)
{
    s32 shift = 6;
    s32 sp[4];
    s32 cosVal;
    s32 unusedA;
    s32 unusedB;
    s32 unusedC;
    s32 unusedD;
    s32 step;
    s32 v, w, x;
    s32 a0, a1;
    s32 vv;

    {
        s32 angle;
        if (proj->facingRight != 0) {
            if (proj->onCeiling != 0) {
                angle = 0x120;
            } else {
                angle = 0x60;
            }
        } else {
            if (proj->onCeiling != 0) {
                angle = 0xE0;
            } else {
                angle = 0xA0;
            }
        }
        sp[0] = 0;
        sp[1] = 0;
        v = (SIN((angle & 0xFF) * 4) >> 0x6);
        sp[2] = (v << 3) + (v << 2);
        cosVal = (COS((angle & 0xFF) * 4) >> 0x6);
        sp[3] = (cosVal << 3) + (cosVal << 2);
        if ((angle == 0x60) || (angle == 0x120)) {
            sp[2] += 0x200;
        }
    }

    x = sp[1];
    w = sp[0];
    v = sp[3];
    a0 = ((v - x) >> shift);
    step = proj->travelProgress >> 6;

    proj->qOffsetY = (sp[1] + (step * a0));
    w += +(+(((sp[2] - w) >> shift) * step));
    proj->qOffsetX = w;
#ifndef NON_MATCHING
    vv = 2;
    asm("" ::"r"(vv));
    vv <<= 8;
#else
    vv = 0x200;
#endif
    proj->travelProgress += vv;

    return FALSE;
}

bool32 ClamProj_IsOutOfRange(ClamShot *proj)
{
    s16 screenX, screenY;
    screenX = WORLD_FROM_REGION_PX(I(proj->qPos.x), proj->region[0]) - gCameraState.x;
    screenX += I(proj->qOffsetX);
    screenY = (WORLD_FROM_REGION_PX(I(proj->qPos.y), proj->region[1]) - gCameraState.y);
    screenY += I(proj->qOffsetY);

    if (ABS(proj->qOffsetY) >= Q(140) && ABS(proj->qOffsetX) >= Q(140)) {
        return TRUE;
    }

    if ((screenX < 0 || screenX > 240) || (screenY < 0 || screenY > 160)) {
        return TRUE;
    }

    return FALSE;
}

bool32 ClamProj_CheckPlayerContact(ClamShot *proj)
{
    SpriteInstanceHb2 *s;
    s32 worldX;
    s32 worldY;
    s32 mid;
    u32 unusedResult;
    u8 i;
    PlayerActor *p = NULL;

    s = &proj->s;

    worldX = WORLD_FROM_REGION_PX(I(proj->qPos.x), proj->region[0]);
    worldY = WORLD_FROM_REGION_PX(I(proj->qPos.y), proj->region[1]);

    worldX += I(proj->qOffsetX);

    if (proj->onCeiling != 0) {
        mid = worldY + 0x14;
        worldY = mid + I(proj->qOffsetY);
    } else {
        mid = worldY - 0x14;
        worldY = mid + I(proj->qOffsetY);
    }

    if (proj->facingRight != 0) {
        worldX = worldX + 0xA;
    } else {
        worldX = worldX - 0xA;
    }

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = PLAYER_FROM_SLOT_A(i);
        if (!EntitiesManager_IsPlayerOutOfLocalPlay(p) && Player_HitboxOverlapsSprite((SpriteInstance *)s, worldX, worldY, 1, p, 0)) {
            if (p->starPowerFrames == 0) {
                Player_HurtOnSpriteHitbox((SpriteInstance *)s, worldX, worldY, 1U, p);
                return TRUE;
            }
            return TRUE;
        }
    }

    return FALSE;
}

s32 ClamProj_UpdateSprite(ClamShot *proj)
{
    SpriteInstanceHb2 *s;
    s32 dx, dy;
    AnimStepResult acmdRes;

    s = &proj->s;
    dx = WORLD_FROM_REGION_PX(I(proj->qPos.x), proj->region[0]) - gCameraState.x;
    s->x = dx;
    dy = WORLD_FROM_REGION_PX(I(proj->qPos.y), proj->region[1]) - gCameraState.y;
    s->y = dy;
    s->x = dx + I(proj->qOffsetX);

    if (proj->onCeiling != 0) {
        dy += 20;
        dy += I(proj->qOffsetY);
        s->y = dy;
    } else {
        dy -= 20;
        dy += I(proj->qOffsetY);
        s->y = dy;
    }

    if (proj->facingRight != 0) {
        s->x += 10;
    } else {
        s->x -= 10;
    }

    acmdRes = SpriteAnim_Step((SpriteInstance *)s);
    SpriteDraw_Emit((SpriteInstance *)s);
    return acmdRes;
}

AnimStepResult Clam_UpdateSprite(ClamBadnik *enemy)
{
    SpriteInstanceHb2 *sprite;
    s32 acmdRes;

    sprite = &enemy->s;
    sprite->x = WORLD_FROM_REGION_PX(I(enemy->qPos.x), enemy->region[0]) - gCameraState.x;
    sprite->y = WORLD_FROM_REGION_PX(I(enemy->qPos.y), enemy->region[1]) - gCameraState.y;
    acmdRes = SpriteAnim_Step((SpriteInstance *)sprite);
    SpriteDraw_Emit((SpriteInstance *)sprite);
    return acmdRes;
}

bool32 Clam_CheckDefeatOrDespawn(ClamBadnik *enemy)
{
    BadnikHitContext hitInfo;

    hitInfo.defeated = Clam_CheckPlayerHit(enemy, &hitInfo);
    hitInfo.spr = (SpriteInstance *)&enemy->s;
    hitInfo.posX = enemy->qSpawnPos.x;
    hitInfo.posY = enemy->qSpawnPos.y;
    hitInfo.regionX = enemy->region[0];
    hitInfo.regionY = enemy->region[1];
    hitInfo.mapEntity = enemy->mapEntry;
    hitInfo.mapEntityX = enemy->savedEntryX;

    return Badnik_CheckDefeatOrDespawn(&hitInfo);
}

bool32 Clam_CheckPlayerHit(ClamBadnik *enemy, BadnikHitContext *hitInfo)
{
    hitInfo->mapEntity = NULL;
    hitInfo->mapEntityX = 0;
    hitInfo->defeated = 0;
    hitInfo->spr = (SpriteInstance *)&enemy->s;
    hitInfo->posX = enemy->qPos.x;
    hitInfo->posY = enemy->qPos.y;
    hitInfo->regionX = enemy->region[0];
    hitInfo->regionY = enemy->region[1];
    return Badnik_HandlePlayerContact(hitInfo);
}

bool32 Clam_IsPlayerAhead(ClamBadnik *enemy)
{
    SpriteInstanceHb2 *s = &enemy->s;
    PlayerActor *p;
    s32 worldX;
    s32 dx;
    u8 i;

    worldX = I(enemy->qPos.x);
    worldX = WORLD_FROM_REGION_PX(worldX, enemy->region[0]);

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = Badnik_GetPlayer(i);
        if (p == NULL) {
            break;
        }

        if (s->frameFlags & 0x400) {
            dx = I(p->qWorldX) - worldX;
        } else {
            dx = worldX - I(p->qWorldX);
        }
        if ((dx > 0) && (dx < DISPLAY_CENTER_X)) {
            return TRUE;
        }
    }

    return FALSE;
}

void Clam_OnDestroy(TaskNode *t)
{
    ClamBadnik *enemy = TASK_PAYLOAD(t);
    VramHeap_Release(enemy->s.tiles);
}

void ClamProj_Create(s32 x, s32 y, u16 regionX, u16 regionY, u8 facingRight, u8 onCeiling)
{
    s16 unusedHalf;
    s32 qSpawnY;
    s32 unusedWord;
    s16 *unusedHalfPtr;
    ClamShot *proj;

    qSpawnY = y;
    proj = TASK_PAYLOAD(Tasks_Spawn(ClamProj_TaskFly, sizeof(ClamShot), 0x4040U, 0U, ClamProj_OnDestroy));
    proj->onCeiling = onCeiling;
    proj->qOffsetX = 0;
    proj->qOffsetY = 0;
    proj->travelProgress = 0;
    proj->qPos.x = x;
    proj->qPos.y = qSpawnY;
    proj->region[0] = regionX;
    proj->region[1] = regionY;
    proj->facingRight = facingRight;

    CpuFill16(0, &proj->s.hitboxSlots[1].bounds, sizeof(proj->s.hitboxSlots[1].bounds));
    CpuFill16(0, &proj->s.hitboxSlots[0].bounds, sizeof(proj->s.hitboxSlots[0].bounds));
    ClamProj_InitSprite((ClamShot *)proj);
}

void ClamProj_TaskFly(void)
{
    ClamShot *proj = TASK_PAYLOAD(gRunningTask);

    if (((u8)(gStageData.stageState - 1) > 1U) && (gStageData.stageState != STAGE_STATE_FROZEN)) {
        ClamProj_Move(proj);
    }
    ClamProj_UpdateSprite(proj);
    ClamProj_CheckPlayerContact(proj);
    if (ClamProj_IsOutOfRange(proj) == 1) {
        Tasks_Kill(gRunningTask);
    }
}

void ClamProj_OnDestroy(TaskNode *t)
{
    ClamShot *proj = TASK_PAYLOAD(t);
    VramHeap_Release(proj->s.tiles);
}
