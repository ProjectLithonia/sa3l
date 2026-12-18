#include "global.h"
#include "malloc_vram.h"
#include "game/shared/entities_manager.h"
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

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ u8 pad34[0x8];
    /* 0x3C */ s32 qWorldX;
    /* 0x40 */ s32 qWorldY;
    /* 0x44 */ s32 qSpeedY;
    /* 0x48 */ s16 thrust;
    /* 0x4A */ s16 boostTimer;
} PlatformPropelledEntity; /* size: 0x4C */

void PlatformPropelled_TaskThrust(void);
void PlatformPropelled_OnDestroy(struct TaskNode *t);
void PlatformPropelled_UpdateHeight(void);
void PlatformPropelled_DisplayOrDestroy(void);
static void PlatformPropelled_InitSprite(SpriteInstance *);

void PlatformPropelled_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(PlatformPropelled_TaskThrust, sizeof(PlatformPropelledEntity), 0x2100, 0, PlatformPropelled_OnDestroy);
    PlatformPropelledEntity *platform = TASK_PAYLOAD(t);
    SpriteInstance *s;

    platform->base.regionX = regionX;
    platform->base.regionY = regionY;
    platform->base.placement = me;
    platform->base.savedPlacementX = me->x;
    platform->base.id = id;

    platform->qWorldX = Q(WORLD_FROM_REGION_TILE(me->x, regionX));
    platform->qWorldY = Q(WORLD_FROM_REGION_TILE(me->y, regionY));
    platform->qSpeedY = 0;
    platform->thrust = 0;
    platform->boostTimer = 0;

    s = &platform->s;
    s->x = I(platform->qWorldX);
    s->y = I(platform->qWorldY);

    MARK_PLACEMENT_SPAWNED(me);

    PlatformPropelled_InitSprite(s);
}

void PlatformPropelled_TaskThrust(void)
{
    PlatformPropelledEntity *platform = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &platform->s;
    s32 qWorldX, qWorldY;
    u32 res;
    s16 i;

    qWorldX = platform->qWorldX;
    qWorldY = platform->qWorldY;

    PlatformPropelled_UpdateHeight();

    qWorldX -= platform->qWorldX;
    qWorldY -= platform->qWorldY;

    if (platform->boostTimer != 0) {
        platform->boostTimer--;
    }

    if (platform->boostTimer > 30) {
        platform->thrust = 40;
    } else {
        if (platform->thrust != 0) {
            platform->thrust--;
        }
    }

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = PLAYER_FROM_SLOT_A(i);

        if (((p->identityBits.inputSource == 1) || (p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 4)) && !EntitiesManager_IsPlayerIntangible(p)) {
            if ((p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s)) {
                p->qWorldX -= qWorldX;
                p->qWorldY += Q(4) - qWorldY;
            }

            if (platform->boostTimer == 0) {
                if ((p->moveState & MOVE_FLAG_IN_AIR) && (p->qSpeedAirY > 0)) {
                    res = Player_GetSpriteHitboxContact(s, I(platform->qWorldX), I(platform->qWorldY), 1, p, 0, 1);

                    if (res & 0x10000) {
                        StageAudio_PlaySong(SFX_PROPELLER_BUTTON);

                        p->qWorldY += Q_8_8(res);
                        platform->boostTimer = 60;

                        p->qSpeedAirY = -Q(3.046875);
                        PlayerTag_AbortCharge(p);

                        PlayerState_AssignHandler(p, Player_EnterSpinFall);
                    }
                }

                if ((p->identityBits.animState == PAS_SONIC_HAMMER_ATTACK) || (p->identityBits.animState == PAS_CREAM_HAMMER_ATTACK) || (p->identityBits.animState == PAS_TAILS_HAMMER_ATTACK)
                    || ((p->identityBits.animState == PAS_TAILS_ATTACK_FLY) && p->identityBits.animPattern == 1) || (p->identityBits.animState == PAS_KNUCKLES_HAMMER_ATTACK)
                    || (p->identityBits.animState == PAS_AMY_HAMMER_ATTACK) || (p->identityBits.animState == PAS_AMY_BIG_HAMMER_ATTACK)) {
                    if (Player_GetSpriteHitboxContact(s, I(platform->qWorldX), I(platform->qWorldY), 1, p, 1, 1)) {
                        StageAudio_PlaySong(SFX_PROPELLER_BUTTON);
                        platform->boostTimer = 60;
                    }
                }
            }

            res = Player_CollideSolidSprite(s, I(platform->qWorldX), I(platform->qWorldY), p, 0);

            if (res & 0x10000) {
                p->qWorldY += Q_8_8(res);
            } else if (res & 0x20000) {
                p->qWorldY += Q_8_8(res) + Q(1);
                p->qSpeedAirY = 0;

                if (Player_ProbeCrushFloor(p) < 0) {
                    if (!EntitiesManager_IsPlayerOutOfLocalPlay(p)) {
                        PlayerDeath_ApplyDeathState(p);
                    }
                } else {
                    if ((p->identityBits.animState == PAS_KNUCKLES_WALL_GRAB) || (p->identityBits.animState == PAS_KNUCKLES_WALL_CLIMB) || (p->identityBits.animState == PAS_KNUCKLES_WALL_SPIN_DASH)
                        || (p->identityBits.animState == PAS_KNUCKLES_WALL_CLIMB_OVER)) {
                        Player_SetStandingHitbox(p);
                        p->identityBits.animState = PAS_FALL;
                        Player_EnterFall(p);
                    }
                }
            }

            if (res & 0xC0000) {
                p->qWorldX += Q((s16)res >> 8);
                p->qSpeedAirX = 0;
                p->qSpeedGround = 0;
            }
        }
    }

    PlatformPropelled_DisplayOrDestroy();
}

void PlatformPropelled_UpdateHeight(void)
{
    PlatformPropelledEntity *platform = TASK_PAYLOAD(gRunningTask);
    s32 qOriginY, qHighestY;

    qOriginY = FIXED_SHL_SHORT(WORLD_FROM_REGION_TILE(platform->base.placement->y, platform->base.regionY));
    qHighestY = qOriginY - Q(192);

    platform->qSpeedY -= platform->thrust;

    if (platform->qSpeedY < -Q(1)) {
        platform->qSpeedY = -Q(1);
    }

    if (platform->qSpeedY < Q(8)) {
        platform->qSpeedY += Q(16. / 256.);
    }

    platform->qWorldY += platform->qSpeedY;

    if (platform->qWorldY < qHighestY) {
        platform->qWorldY = qHighestY;
    }

    if (platform->qWorldY > qOriginY) {
        platform->qWorldY = qOriginY;
        platform->qSpeedY = 0;
    }

    if ((platform->qSpeedY < 0) || (platform->thrust != 0)) {
        platform->s.variant = 1;
    } else {
        platform->s.variant = 0;
    }
}

void PlatformPropelled_DisplayOrDestroy(void)
{
    PlatformPropelledEntity *platform = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &platform->s;
    EntityPlacement *me = platform->base.placement;
    s16 worldX, worldY;
    s32 screenX, screenY;
    s16 i;

    worldX = WORLD_FROM_REGION_TILE(platform->base.savedPlacementX, platform->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, platform->base.regionY);
    screenX = I(platform->qWorldX) - gCameraState.x;
    s->x = screenX;
    screenY = I(platform->qWorldY) - gCameraState.y;
    s->y = screenY;

    if (!EntitiesManager_IsWorldOrScreenPtActive(worldX, worldY, s->x, s->y)) {
        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            PlayerActor *p = PLAYER_FROM_SLOT_B(i);

            PlayerCollision_DetachFromSprite(s, p);
        }

        MARK_PLACEMENT_PENDING(me, platform->base.savedPlacementX);

        Tasks_Kill(gRunningTask);
        return;
    } else if (EntitiesManager_IsScreenPosInNarrowMargin(s->x, s->y) == TRUE) {
        SpriteAnim_Step(s);

        FRAME_BIT_RAISE(s, X_FLIP);
        SpriteDraw_Emit(s);

        FRAME_BIT_LOWER(s, X_FLIP);
        SpriteDraw_Emit(s);
    }
}

void PlatformPropelled_OnDestroy(struct TaskNode *t)
{
    PlatformPropelledEntity *platform = TASK_PAYLOAD(t);
    VramHeap_Release(platform->s.tiles);
}

static void PlatformPropelled_InitSprite(SpriteInstance *s)
{
    PlatformPropelledEntity *platform = TASK_PAYLOAD(gRunningTask);

    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_PROPELLER_BUTTON_PLATFORM);
    s->animId = ANIMATION_PROPELLER_BUTTON_PLATFORM;
    s->variant = 0;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(6.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = -1;
    s->frameFlags = FRAME_BIT_FIELD(PRIORITY, 1);
    SpriteAnim_Step(s);
}