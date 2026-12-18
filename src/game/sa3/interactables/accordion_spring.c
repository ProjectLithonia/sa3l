#include "global.h"
#include "core.h"
#include "sprite.h"
#include "malloc_vram.h"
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
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ PlayerActor *playerRefs[SOLO_TEAM_SIZE];
    /* 0x14 */ SpriteInstance s;
    /* 0x3C */ u8 phaseTimer;
    /* 0x3D */ u8 ridingPlayersMask;
    /* 0x3E */ s16 worldX;
    /* 0x40 */ s16 worldY;
} AccordionSpringState; /* 0x44 */

void AccordionSpring_TaskIdle(void);
void AccordionSpring_TaskCompress(void);
void AccordionSpring_TaskRelease(void);
bool32 AccordionSpring_CollidePlayer(PlayerActor *);
void AccordionSpring_InitSprite(SpriteInstance *);
bool32 AccordionSpring_UpdateSprite(void);
void AccordionSpring_OnDestroy(struct TaskNode *);

void AccordionSpring_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(AccordionSpring_TaskIdle, sizeof(AccordionSpringState), 0x2100, 0, AccordionSpring_OnDestroy);
    AccordionSpringState *spring = TASK_PAYLOAD(t);
    SpriteInstance *s = &spring->s;
    s16 i;

    spring->base.regionX = regionX;
    spring->base.regionY = regionY;
    spring->base.placement = me;
    spring->base.savedPlacementX = me->x;
    spring->base.id = id;
    spring->phaseTimer = 0;
    spring->ridingPlayersMask = 0;

    spring->playerRefs[0] = &gPlayers[gStageData.playerIndex];
    spring->playerRefs[1] = &gPlayers[spring->playerRefs[0]->identityBits.partnerIndex];

    spring->worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    spring->worldY = WORLD_FROM_REGION_TILE(me->y, regionY);

    s->x = spring->worldX;
    s->y = spring->worldY;

    MARK_PLACEMENT_SPAWNED(me);

    AccordionSpring_InitSprite(s);
}

void AccordionSpring_TaskIdle(void)
{
    AccordionSpringState *spring = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &spring->s;
    PlayerActor *p;
    u8 i;
    u8 landedPlayersMask = 0;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = spring->playerRefs[i];

        if (EntitiesManager_IsPlayerIntangible(p)) {
            BIT_LOWER(landedPlayersMask, i);
        } else if (AccordionSpring_CollidePlayer(p)) {
            BIT_RAISE(landedPlayersMask, i);
        }
    }

    if (landedPlayersMask) {
        spring->phaseTimer = 0;
        spring->ridingPlayersMask = landedPlayersMask;
#ifndef NON_MATCHING
        spring->phaseTimer = 0;
#endif
        s->variant = 1;
        s->lastVariantId = -1;

        gRunningTask->entryFn = AccordionSpring_TaskCompress;
    }

    AccordionSpring_UpdateSprite();
}

void AccordionSpring_TaskCompress(void)
{
    AccordionSpringState *spring = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &spring->s;
    PlayerActor *p;
    u8 i;
    u8 jumpPressedMask = 0;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = spring->playerRefs[i];

        if (EntitiesManager_IsPlayerIntangible(p)) {
            BIT_LOWER(spring->ridingPlayersMask, i);
        } else if (BIT_EXTRACT(spring->ridingPlayersMask, i)) {
            if (p->newKeys & gStageData.padLayout.keyJump) {
                BIT_RAISE(jumpPressedMask, i);
            } else {
                p->qWorldY += Q(8);

                if (!AccordionSpring_CollidePlayer(p)) {
                    p->qWorldY -= Q(8);
                    PlayerCollision_DetachFromSprite(s, p);
                }
            }
        } else if (AccordionSpring_CollidePlayer(p)) {
            BIT_RAISE(spring->ridingPlayersMask, i);
        }
    }

    if ((++spring->phaseTimer == 24) || jumpPressedMask) {
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            p = spring->playerRefs[i];

            if ((p->identityBits.inputSource == 1) || (p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 4)) {
                if (!EntitiesManager_IsPlayerIntangible(p)) {
                    if (AccordionSpring_CollidePlayer(p)) {
                        if (BIT_EXTRACT(spring->ridingPlayersMask, i)) {
                            if (jumpPressedMask) {
                                p->qSpeedAirY = -Q(4) - spring->phaseTimer * 112;
                                PlayerGimmick_StartSpringRise(p);
                            } else {
                                p->qSpeedAirY = -Q(4);
                                PlayerGimmick_StartSpringRise(p);
                            }
                        } else {
                            p->qSpeedAirY = 0;
                        }
                    } else {
                        if (i != 0) {
                            spring->ridingPlayersMask &= 0x2;
                        } else {
                            spring->ridingPlayersMask &= 0x1;
                        }
                    }

                    PlayerSfx_Start(p, SFX_ACCORDION_SPRING);
                }
            }
        }

        spring->phaseTimer = 0;
        s->variant = 2;
        s->lastVariantId = -1;
        gRunningTask->entryFn = AccordionSpring_TaskRelease;
    }

    AccordionSpring_UpdateSprite();
}

void AccordionSpring_TaskRelease(void)
{
    AccordionSpringState *spring = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &spring->s;
    PlayerActor *p;
    u8 i;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = spring->playerRefs[i];

        if ((p->identityBits.inputSource == 1) || (p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 4)) {
            if (!EntitiesManager_IsPlayerIntangible(p) && AccordionSpring_CollidePlayer(p)) {
                p->qSpeedAirY = -Q(4);
                PlayerGimmick_StartSpringRise(p);
            }
        }
    }

    if (++spring->phaseTimer == 20) {
        s->variant = 0;
        s->lastVariantId = -1;
        gRunningTask->entryFn = AccordionSpring_TaskIdle;
    }

    AccordionSpring_UpdateSprite();
}

bool32 AccordionSpring_CollidePlayer(PlayerActor *p)
{
    AccordionSpringState *spring = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &spring->s;
    s16 worldX, worldY;
    u32 res;

    worldY = spring->worldY;
    worldX = spring->worldX;

    res = Player_CollideSolidSprite(s, worldX, worldY, p, 0);

    if (res & 0x10000) {
        p->qWorldY += Q_8_8(res);
        p->qSpeedAirY = Q(0);

        return TRUE;
    } else if (res & 0xC0000) {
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

    return FALSE;
}

void AccordionSpring_InitSprite(SpriteInstance *s)
{
    if ((gStageData.zone == ZONE_INDEX_5) && (gStageData.act != ACT_SLOT_BONUS_ENEMIES)) {
        // s->tiles = ANIM_VRAM_RESERVE(ANIMATION_ACCORDION_SPRING_6);
        s->tiles = VramHeap_Acquire(0x16);
        s->animId = ANIMATION_ACCORDION_SPRING_6;
        s->variant = 0;
    } else {
        // s->tiles = ANIM_VRAM_RESERVE(ANIMATION_ACCORDION_SPRING_2);
        s->tiles = VramHeap_Acquire(0x2A);
        s->animId = ANIMATION_ACCORDION_SPRING_2;
        s->variant = 0;
    }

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

bool32 AccordionSpring_UpdateSprite(void)
{
    AccordionSpringState *spring = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = spring->base.placement;
    SpriteInstance *s = &spring->s;
    s16 worldX, worldY;

    worldX = spring->worldX;
    worldY = spring->worldY;

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        MARK_PLACEMENT_PENDING(me, spring->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return FALSE;
    } else {
        s->x = worldX - gCameraState.x;
        s->y = worldY - gCameraState.y;
        SpriteAnim_Step(s);

        if ((s->x >= -16) && (s->x < DISPLAY_WIDTH + 16) && (s->y >= 0) && (s->y < DISPLAY_HEIGHT + 20)) {
            SpriteDraw_Emit(s);
        }

        return TRUE;
    }
}

void AccordionSpring_OnDestroy(struct TaskNode *t)
{
    AccordionSpringState *spring = TASK_PAYLOAD(t);
    VramHeap_Release(spring->s.tiles);
}
