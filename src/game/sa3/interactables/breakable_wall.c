#include "global.h"
#include "core.h"
#include "sprite.h"
#include "trig.h"
#include "malloc_vram.h"
#include "lib/m4a/m4a.h"
#include "game/game_over.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"
#include "constants/zones.h"

typedef struct {
    /* 0x00 */ EntitySpawnRefCounter base;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ s16 worldX;
    /* 0x36 */ s16 worldY;
    /* 0x38 */ u8 isSideWall;
    /* 0x39 */ u8 requiredPower;
    /* 0x3A */ u8 hitPoints;
} BreakableWallEntity; /* 0x3C */

typedef struct {
    /* 0x00 */ s32 qWorldX;
    /* 0x04 */ s32 qWorldY;
    /* 0x08 */ s16 qVelX;
    /* 0x0A */ s16 qVelY;
    /* 0x0C */ u16 qGravity;
    /* 0x0E */ u8 framesLeft;
    /* 0x0F */ u8 pad0F;
    /* 0x10 */ SpriteInstance s;
} BreakableWallShard; /* 0x38 */

void BreakableWall_TaskCollide(void);
s16 BreakableWall_GetAttackPower(PlayerActor *p);
void BreakableWall_ApplyHit(s16);
void BreakableWall_DisplayOrDestroy(void);
void BreakableWall_TaskBreaking(void);
void BreakableWall_InitSprite(SpriteInstance *s, u8 orientation);
void BreakableWall_SetDamageAnim(SpriteInstance *s, u8 orientation, u8 damageStage);
void BreakableWall_OnDestroy(struct TaskNode *t);
void BreakableWall_SpawnDebris(s16 worldX, s16 worldY, s16 speed, s16 rand, u8 framesLeft, u8 pieceIndex, void *tiles);
void BreakableWall_TaskDebrisFlight(void);

extern const u16 kBreakableWallSpriteInfo[6][2][3];
extern const u16 kBreakableWallDamageAnims[4][6][2];
extern const u16 kBreakableWallDebrisSprites[6][2][3];

void BreakableWall_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(BreakableWall_TaskCollide, sizeof(BreakableWallEntity), 0x2100, 0, BreakableWall_OnDestroy);
    BreakableWallEntity *wall = TASK_PAYLOAD(t);
    SpriteInstance *s;
    s16 i;

    wall->base.regionX = regionX;
    wall->base.regionY = regionY;
    wall->base.placement = me;
    wall->base.savedPlacementX = me->x;
    wall->base.id = id;
    wall->base.counter = 0;

    wall->worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    wall->worldY = WORLD_FROM_REGION_TILE(me->y, regionY);

    for (i = 0; i < 3; i++) {
        if (BIT_EXTRACT(me->params.rawParams[4], i)) {
            break;
        }
    }

    wall->requiredPower = i;
    wall->isSideWall = me->params.rawParams[4] >> 7;
    wall->hitPoints = me->params.signedParams[0];

    s = &wall->s;
    s->x = wall->worldX - gCameraState.x;
    s->y = wall->worldY - gCameraState.y;

    MARK_PLACEMENT_SPAWNED(me);

    BreakableWall_InitSprite(s, wall->isSideWall);
}

void BreakableWall_TaskCollide(void)
{
    BreakableWallEntity *wall = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &wall->s;
    s16 i;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = PLAYER_FROM_SLOT_A(i);
        u32 res;

        if (!EntitiesManager_IsPlayerIntangible(p) && (gStageData.stageState != STAGE_STATE_RESULTS) && (gStageData.stageState != STAGE_STATE_GAME_OVER) && (gStageData.stageState != STAGE_STATE_WARPING)
            && (res = Player_GetSpriteHitboxContact(s, wall->worldX, wall->worldY, 0, p, 1, 1))) {
            if (res & 0x10000) {
                if (wall->isSideWall == 0) {
                    p->qWorldY += Q_8_8(res);
                    p->qSpeedAirY = -Q(2);
                } else {
                    p->qWorldX -= p->qSpeedAirX;
                    p->qSpeedAirX = 0;
                }
            } else if (res & 0x20000) {
                if (wall->isSideWall == 0) {
                    p->qWorldY += Q_8_8(res);

                    if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                        p->qWorldY -= Q(1);
                    } else {
                        p->qWorldY += Q(1);
                    }

                    p->qSpeedAirY = 0;
                } else {
                    p->qWorldX -= p->qSpeedAirX;
                    p->qSpeedAirX = Q(0);
                }
            } else {
                p->qWorldX += Q((s16)res >> 8);

                if (wall->isSideWall != 0) {
                    p->qSpeedAirY = -Q(2);
                }
            }

            BreakableWall_ApplyHit(BreakableWall_GetAttackPower(p));
            PlayerGimmick_ReboundFromBreakableWall(p);
        } else if (((p->identityBits.inputSource == 1) || (p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 4)) && !EntitiesManager_IsPlayerIntangible(p)) {
            res = Player_CollideSolidSprite(s, wall->worldX, wall->worldY, p, 0);

            if (res & 0x10000) {
                p->qWorldY += Q_8_8(res);
                p->qSpeedAirY = 0;
            } else if (res & 0x20000) {
                p->qWorldY += Q_8_8(res);
                if (p->moveState & MOVE_FLAG_GRAVITY_FLIPPED) {
                    p->qWorldY -= Q(1);
                } else {
                    p->qWorldY += Q(1);
                }

                p->qSpeedAirY = 0;
            }

            if (res & 0xC0000) {
                p->qWorldX += Q((s16)res >> 8);
                p->qSpeedAirX = 0;
                p->qSpeedGround = 0;

                if ((res & 0x40000) && (p->heldKeys & DPAD_LEFT)) {
                    p->qWorldX -= Q(1);
                    p->moveState |= MOVE_FLAG_PUSHING;
                } else if ((res & 0x80000) && (p->heldKeys & DPAD_RIGHT)) {
                    p->qWorldX += Q(1);
                    p->moveState |= MOVE_FLAG_PUSHING;
                }
            }
        }
    }

    if (wall->hitPoints == 0) {
        gRunningTask->entryFn = BreakableWall_TaskBreaking;
    }

    BreakableWall_DisplayOrDestroy();
}

s16 BreakableWall_GetAttackPower(PlayerActor *p)
{
    if (p->identityBits.inputSource != 3) {
#ifndef NON_MATCHING
        switch (p->identityBits.animState) {
#else
        switch ((u32)p->identityBits.animState) {
#endif
            case PAS_SONIC_SOMERSAULT_FAST:
            case PAS_SONIC_HAMMER_ATTACK:
            case PAS_CREAM_HAMMER_ATTACK:
            case PAS_TAILS_HAMMER_ATTACK:
            case PAS_KNUCKLES_HAMMER_ATTACK:
            case PAS_AMY_HAMMER_ATTACK:
            case PAS_AMY_AIR_HAMMER_SWING: {
                return 2;
            } break;

            case PAS_KNUCKLES_PUNCH:
            case PAS_KNUCKLES_UPPERCUT:
            case PAS_KNUCKLES_DRILL_CLAW:
            case PAS_AMY_BIG_HAMMER_ATTACK: {
                return 3;
            } break;
        }
    } else {
#ifndef NON_MATCHING
        switch (p->identityBits.animIndex) {
#else
        switch ((u32)p->identityBits.animIndex) {
#endif
            case 526:
            case 527:
            case 570:
            case 690: {
                return 3;
            } break;

            case 42:
            case 205:
            case 368:
            case 531:
            case 689:
            case 695: {
                goto ret2;
            } break;

            case 38: {
                if (p->identityBits.animPattern != 2) {
                    goto ret2;
                }
            } break;
        }
    }

    if ((p->identityBits.animState == PAS_TAILS_ATTACK_FLY) && (p->identityBits.animPattern == 1)) {
    ret2:
        return 2;
    }

    if ((p->stateFn == PlayerTag_StateKnucklesSpinCharge) || (p->stateFn == PlayerTag_StateKnucklesLaunched)) {
        return 3;
    }

    return 1;
}

void BreakableWall_ApplyHit(s16 attackPower)
{
    BreakableWallEntity *wall = TASK_PAYLOAD(gRunningTask);
    s16 damage;

    if (wall->requiredPower >= attackPower) {
        StageAudio_PlaySong(SFX_PENDULUM_HIT);
        return;
    }

    damage = (attackPower - wall->requiredPower);

    if (wall->hitPoints <= damage) {
        SpriteInstance *s;
        wall->hitPoints = 0;

        StageAudio_PlaySong(SFX_ICE_SPIKE);

        s = &wall->s;
        BreakableWall_SetDamageAnim(s, wall->isSideWall, 1);
    } else {
        SpriteInstance *s;
        wall->hitPoints = wall->hitPoints - damage;

        StageAudio_PlaySong(SFX_BREAKABLE_WALL_HIT);
        s = &wall->s;
        BreakableWall_SetDamageAnim(s, wall->isSideWall, wall->base.counter);

        if (wall->base.counter == 0) {
            wall->base.counter++;
        }
    }
}

void BreakableWall_AllocSprite(SpriteInstance *s, u8 orientation)
{
    u16 arr[6][2][3];
    s32 zone;

    memcpy(arr, kBreakableWallSpriteInfo, sizeof(arr));

    if (gStageData.act == ACT_SLOT_BONUS_ENEMIES) {
        zone = ZONE_INDEX_0;
    } else {
        zone = (gStageData.zone != ZONE_INDEX_6) ? gStageData.zone : ZONE_INDEX_0;
    }

    s->tiles = VramHeap_Acquire(arr[zone][orientation][2]);
    s->animId = arr[zone][orientation][0];
    s->variant = arr[zone][orientation][1];
}

void BreakableWall_DisplayOrDestroy(void)
{
    BreakableWallEntity *wall = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &wall->s;
    EntityPlacement *me = wall->base.placement;
    s16 worldX, worldY;
    s16 i;

    worldX = WORLD_FROM_REGION_TILE(wall->base.savedPlacementX, wall->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, wall->base.regionY);

    s->x = worldX - gCameraState.x;
    s->y = worldY - gCameraState.y;

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            PlayerActor *p = PLAYER_FROM_SLOT_B(i);
            PlayerCollision_DetachFromSprite(s, p);
        }

        MARK_PLACEMENT_PENDING(me, wall->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    } else {
        SpriteAnim_Step(s);
        SpriteDraw_Emit(s);
    }
}

void BreakableWall_TaskBreaking(void)
{
    BreakableWallEntity *wall = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = wall->base.placement;
    SpriteInstance *s = &wall->s;

    switch (wall->hitPoints) {
        case 0: {
            s16 worldX, worldY;
            u8 i;

            for (i = 0; i < 4; i++) {
                PlayerActor *p = &gPlayers[i];

                if (p->touchedSprite == s) {
                    p->touchedSprite = NULL;
                    p->moveState &= ~MOVE_FLAG_ON_ENTITY;
                }
            }

            worldX = WORLD_FROM_REGION_TILE(wall->base.savedPlacementX, wall->base.regionX);
            worldX += wall->s.hitboxSlots[0].bounds.xMax / 2;

            worldY = WORLD_FROM_REGION_TILE(me->y, wall->base.regionY);
            worldY += wall->s.hitboxSlots[0].bounds.yMax / 2;

            for (i = 0; i < 6; i++) {
                s32 rand = LCG_NEXT_U32() & 0x1FF;

                BreakableWall_SpawnDebris(worldX, worldY, 0x200, rand, 30, i, wall->s.tiles);
            }
        } break;

        case 40: {
            MARK_PLACEMENT_PENDING(me, wall->base.savedPlacementX);
            Tasks_Kill(gRunningTask);
            return;
        } break;
    }

    wall->hitPoints++;
}

void BreakableWall_SpawnDebris(s16 worldX, s16 worldY, s16 speed, s16 rand, u8 framesLeft, u8 pieceIndex, void *tiles)
{
    BreakableWallShard *debris;
    struct TaskNode *t;
    SpriteInstance *sprNew;
    u16 arr[6][2][3]; // sp04
    s32 randClamped;
    s16 zone;
    s32 spriteSet;

    memcpy(arr, kBreakableWallDebrisSprites, sizeof(arr));

    t = Tasks_Spawn(BreakableWall_TaskDebrisFlight, sizeof(BreakableWallShard), 0x2100, 0, NULL);
    debris = TASK_PAYLOAD(t);
    sprNew = &debris->s;

    debris->framesLeft = framesLeft;
    debris->qGravity = 32;

    debris->qVelX = (COS((randClamped = (rand & TRIG_INDEX_MASK)) & TRIG_INDEX_MASK) * speed) >> 14;
    debris->qVelY = (SIN(randClamped & TRIG_INDEX_MASK) * speed) >> 14;

    if (gStageData.act == ACT_SLOT_BONUS_ENEMIES) {
        zone = ZONE_INDEX_0;
    } else {
        zone = (gStageData.zone != ZONE_INDEX_6) ? gStageData.zone : ZONE_INDEX_0;
    }

    spriteSet = (pieceIndex & 0x1);
    if (!spriteSet) {
        sprNew->tiles = tiles;
    } else {
        sprNew->tiles = tiles + arr[zone][0][2] * TILE_SIZE_4BPP;
    }

    sprNew->animId = arr[zone][spriteSet][0];
    sprNew->variant = arr[zone][spriteSet][1];
    sprNew->oamOrderBits = SPRITE_OAM_ORDER_BITS(8);
    sprNew->scriptPos = 0;
    sprNew->qFrameTimer = Q(0);
    sprNew->lastVariantId = -1;
    sprNew->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    sprNew->paletteSlot = 0;
    sprNew->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    sprNew->frameFlags = FRAME_BIT_FIELD(PRIORITY, 0);

    if (pieceIndex > 1) {
        sprNew->frameFlags = FRAME_BIT_MASK_SKIP_TILE_LOAD;
    }

    debris->qWorldX = Q(worldX);
    debris->qWorldY = Q(worldY);
    SpriteAnim_Step(sprNew);
}

void BreakableWall_TaskDebrisFlight(void)
{
    BreakableWallShard *debris = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &debris->s;

    if (--debris->framesLeft == 0) {
        Tasks_Kill(gRunningTask);
        return;
    }

    debris->qWorldX += debris->qVelX;
    debris->qVelY += debris->qGravity;
    debris->qWorldY += debris->qVelY;

    s->x = I(debris->qWorldX) - gCameraState.x;
    s->y = I(debris->qWorldY) - gCameraState.y;
    SpriteDraw_Emit(s);
}

void BreakableWall_OnDestroy(struct TaskNode *t)
{
    BreakableWallEntity *wall = TASK_PAYLOAD(t);
    VramHeap_Release(wall->s.tiles);
}

void BreakableWall_InitSprite(SpriteInstance *s, u8 orientation)
{
    BreakableWall_AllocSprite(s, orientation);

    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = Q(0);
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
    SpriteAnim_Step(s);
}

void BreakableWall_SetDamageAnim(SpriteInstance *s, u8 orientation, u8 damageStage)
{
    u16 arr[6][4][2];
    u32 zone;
    memcpy(arr, kBreakableWallDamageAnims, sizeof(arr));

    if (gStageData.act == ACT_SLOT_BONUS_ENEMIES) {
        zone = ZONE_INDEX_0;
    } else {
        zone = (gStageData.zone != ZONE_INDEX_6) ? gStageData.zone : ZONE_INDEX_0;
    }

    s->animId = arr[zone][orientation * 2 + damageStage][0];
    s->variant = arr[zone][orientation * 2 + damageStage][1];
}
