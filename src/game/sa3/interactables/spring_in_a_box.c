#include "global.h"
#include "malloc_vram.h"
#include "game/game_over.h"
#include "game/shared/entities_manager.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"

typedef struct {
    /* 0x00 */ EntityPlacement *mapEntity;
    /* 0x04 */ u16 regionX;
    /* 0x06 */ u16 regionY;
    /* 0x08 */ u8 mapEntityX;
    /* 0x09 */ u8 id;
    /* 0x0A */ s16 worldX;
    /* 0x0C */ s16 worldY;
    /* 0x0E */ u8 isTriggered;
    /* 0x0F */ u8 countdown;
    /* 0x10 */ u8 launchBoost;
    /* 0x14 */ PlayerActor *touchers[SOLO_TEAM_SIZE];
    /* 0x1C */ SpriteInstance s;
} SpringInABoxEntity;

void SpringInABox_TaskIdle(void);
void SpringInABox_TaskPop(void);
void SpringInABox_OnDestroy(struct TaskNode *);
u32 SpringInABox_CollidePlayer(SpringInABoxEntity *, PlayerActor *);
void SpringInABox_Draw(SpringInABoxEntity *);

void SpringInABox_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(SpringInABox_TaskIdle, sizeof(SpringInABoxEntity), 0x2100, 0, SpringInABox_OnDestroy);
    SpringInABoxEntity *spring = TASK_PAYLOAD(t);
    SpriteInstance *s;

    spring->regionX = regionX;
    spring->regionY = regionY;
    spring->mapEntity = me;
    spring->mapEntityX = me->x;
    spring->id = id;

    spring->worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    spring->worldY = WORLD_FROM_REGION_TILE(me->y, regionY);
    spring->touchers[0] = &gPlayers[gStageData.playerIndex];
    spring->touchers[1] = &gPlayers[spring->touchers[0]->identityBits.partnerIndex];

    spring->isTriggered = 0;
    spring->countdown = 0;
    spring->launchBoost = me->params.rawParams[2];

    MARK_PLACEMENT_SPAWNED(me);

    s = &spring->s;
    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_SPRING_IN_A_BOX);
    s->animId = ANIMATION_SPRING_IN_A_BOX;
    s->variant = 0;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
    SpriteAnim_Step(s);
}

void SpringInABox_TaskIdle(void)
{
    SpringInABoxEntity *spring = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = spring->mapEntity;
    SpriteInstance *s = &spring->s;
    PlayerActor *p;
    s16 worldX, worldY;
    u8 playerCharCollides;
    u8 i;

    worldX = spring->worldX;
    worldY = spring->worldY;
    playerCharCollides = 0;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = spring->touchers[i];

        if (!EntitiesManager_IsPlayerIntangible(p)) {
            u32 res = SpringInABox_CollidePlayer(spring, p);
            if (res & 0x10000) {
                playerCharCollides = 1 << i;
            }
        }
    }

    if ((spring->isTriggered == 0) && ((gStageData.timer % 64u) == 0)) {
        if (gStageData.timer & 0x40) {
            s->variant = 2;
        } else {
            s->variant = 0;
        }
        s->lastVariantId = -1;
    }

    if (playerCharCollides != 0) {
        if (spring->isTriggered == 0) {
            spring->isTriggered = 1;
            spring->countdown = 30;
        }
    }

    if (spring->isTriggered != 0) {
        if (--spring->countdown == 0) {
            spring->countdown = 24;
            spring->isTriggered = 0;

            if (s->variant == 0) {
                s->variant = 1;
            } else {
                s->variant = 3;
            }
            s->lastVariantId = -1;

            gRunningTask->entryFn = SpringInABox_TaskPop;

            StageAudio_PlaySong(SFX_SPRING_IN_A_BOX);

            for (i = 0; i < 2; i++) {
                if (!BIT_EXTRACT(playerCharCollides, i)) {
                    p = spring->touchers[i];
                    EntitiesManager_IsPlayerOutOfLocalPlay(p);
                }
            }
        }
    }

    if (!EntitiesManager_IsWorldOrScreenPtActive(worldX, worldY, worldX - gCameraState.x, worldY - gCameraState.y)) {
        MARK_PLACEMENT_PENDING(me, spring->mapEntityX);
        Tasks_Kill(gRunningTask);
        return;
    }

    SpringInABox_Draw(spring);
}

void SpringInABox_TaskPop(void)
{
    SpringInABoxEntity *spring = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = spring->mapEntity;
    SpriteInstance *s = &spring->s;
    PlayerActor *p;
    s16 worldX, worldY;
    u8 i;
    s16 j;

    worldX = spring->worldX;
    worldY = spring->worldY;

    for (i = 0; i < (s32)ARRAY_COUNT(spring->touchers); i++) {
        if (!EntitiesManager_IsPlayerOutOfLocalPlay(spring->touchers[i])) {
            u32 res = SpringInABox_CollidePlayer(spring, spring->touchers[i]);
            if (res & 0x10000) {
                if (s->variant == 1) {
                    Player_InflictDamage(spring->touchers[i]);
                } else {
                    spring->touchers[i]->qSpeedAirY = -Q(6) - (spring->launchBoost * 32);
                    spring->touchers[i]->identityBits.launchedIntoAir = 1;
                    PlayerGimmick_StartSpringRise(spring->touchers[i]);
                }
            }
        }
    }

    if (--spring->countdown == 0) {
        if (gStageData.timer & 0x40) {
            s->variant = 2;
        } else {
            s->variant = 0;
        }
        s->lastVariantId = -1;

        gRunningTask->entryFn = SpringInABox_TaskIdle;
    }

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        for (j = 0; j < SOLO_TEAM_SIZE; j++) {
            p = PLAYER_FROM_SLOT_B(j);

            PlayerCollision_DetachFromSprite(s, p);
        }

        MARK_PLACEMENT_PENDING(me, spring->mapEntityX);
        Tasks_Kill(gRunningTask);
        return;
    } else {
        SpringInABox_Draw(spring);
    }
}

u32 SpringInABox_CollidePlayer(SpringInABoxEntity *spring, PlayerActor *p)
{
    SpriteInstance *s = &spring->s;
    u32 res = Player_CollideSolidSprite(s, spring->worldX, spring->worldY, p, 0);

    if (res & 0x10000) {
        p->qWorldY += Q_8_8(res + 1);
    } else if (res & 0x20000) {
        p->qWorldY += Q(1) + Q_8_8(res);
        p->qSpeedAirY = 0;
    } else if (res & 0x40000) {
        p->qWorldX += (s16)(res & 0xFF00);

        if (p->qSpeedAirX < 0) {
            p->qSpeedAirX = 0;
        }

        p->qSpeedGround = 0;

        if (p->heldKeys & DPAD_LEFT) {
            p->qWorldX -= Q(1);
            p->moveState |= MOVE_FLAG_PUSHING;
        }
    } else if (res & 0x80000) {
        p->qWorldX += (s16)(res & 0xFF00);

        if (p->qSpeedAirX > 0) {
            p->qSpeedAirX = 0;
        }
        p->qSpeedGround = 0;

        if (p->heldKeys & DPAD_RIGHT) {
            p->qWorldX += Q(1);
            p->moveState |= MOVE_FLAG_PUSHING;
        }
    }

    return res;
}

void SpringInABox_Draw(SpringInABoxEntity *spring)
{
    SpriteInstance *s = &spring->s;
    s16 x, y;
    s32 x_2, y_2;

    if (spring->isTriggered != 0) {
        u32 timer = gStageData.timer;

        x = (timer & 0x2) ? -1 : +1;
        y = (timer & 0x4) ? -1 : +1;
    } else {
        x = 0;
        y = 0;
    }

    s->x = (spring->worldX + x) - gCameraState.x;
    ;
    s->y = (spring->worldY + y) - gCameraState.y;

    if ((s->x < DISPLAY_WIDTH + 16) && (s->x > -16) && (s->y < DISPLAY_HEIGHT + 30) && (s->y > 0)) {
        SpriteAnim_Step(s);

        FRAME_BIT_RAISE(s, X_FLIP);
        SpriteDraw_Emit(s);
        FRAME_BIT_LOWER(s, X_FLIP);
        SpriteDraw_Emit(s);
    }
}

void SpringInABox_OnDestroy(struct TaskNode *t)
{
    SpringInABoxEntity *spring = TASK_PAYLOAD(t);
    VramHeap_Release(spring->s.tiles);
}