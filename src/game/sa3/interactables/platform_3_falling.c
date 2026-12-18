#include "global.h"
#include "core.h"
#include "trig.h"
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
    /* 0x0C */ SpriteInstance sprites[4];
    /* 0xAC */ void *tiles;
    /* 0xB0 */ u8 reservedB0;
    /* 0xB1 */ u8 forwardDirection;
    /* 0xB2 */ u16 timer;
    /* 0xB4 */ s16 offsetsX[4];
    /* 0xBC */ s16 offsetsY[4];
} PlatformTreadEntity; /* 0xC4 */

void PlatformTread_TaskRun(void);
void PlatformTread_InitSprites(PlatformTreadEntity *platform);
void PlatformTread_DisplayOrDestroy(void);
void PlatformTread_OnDestroy(struct TaskNode *t);

void PlatformTread_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(PlatformTread_TaskRun, sizeof(PlatformTreadEntity), 0x2100, 0, PlatformTread_OnDestroy);
    PlatformTreadEntity *platform = TASK_PAYLOAD(t);

    platform->base.regionX = regionX;
    platform->base.regionY = regionY;
    platform->base.placement = me;
    platform->base.savedPlacementX = me->x;
    platform->base.id = id;

    platform->reservedB0 = 2;
    platform->forwardDirection = BIT_EXTRACT(me->params.rawParams[4], 7);
    platform->timer = 0;
    platform->offsetsX[0] = +40;
    platform->offsetsY[0] = +18;
    platform->offsetsX[1] = +40;
    platform->offsetsY[1] = -24;
    platform->offsetsX[2] = -40;
    platform->offsetsY[2] = +18;
    platform->offsetsX[3] = -40;
    platform->offsetsY[3] = -24;

    MARK_PLACEMENT_SPAWNED(me);

    PlatformTread_InitSprites(platform);
}

void PlatformTread_TaskRun(void)
{
    PlatformTreadEntity *platform = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = platform->base.placement;
    s16 worldX, worldY;
    s16 i, pid;

    worldX = WORLD_FROM_REGION_TILE(platform->base.savedPlacementX, platform->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, platform->base.regionY);

    platform->timer = gStageData.timer & 0x1FF;

    for (i = 0; i < 4; i++) {
        // _08042C76_loop
        SpriteInstance *s;
#ifndef NON_MATCHING
        // TODO: Fake-match (pin muls/asrs regs and keep sl/sb/r8 allocation priority)
        s32 loopPhase = (s16)(platform->timer + (i << 7)) & 0x1FF;
#else
        s32 loopPhase = (platform->timer + (i << 7)) & 0x1FF;
#endif
        s16 moveX = platform->offsetsX[i];
        s16 moveY = platform->offsetsY[i];
        u16 index;

        loopPhase &= 0x1FF;

        if (loopPhase < 0x40) {
            index = loopPhase;
            index *= 8;
#ifndef NON_MATCHING
            // TODO: Fake-match
            {
                register s32 c asm("r0") = COS(index);
                register s32 v asm("r1");
                c *= 22;
                v = c >> 14;
                platform->offsetsY[i] = -4 - v;
            }
            {
                register s32 c asm("r0") = SIN(index);
                register s32 v asm("r1");
                c *= 22;
                v = c >> 14;
                platform->offsetsX[i] = -0x60 - v;
            }
#else
            platform->offsetsY[i] = -4 - ((COS(index) * 22) >> 14);
            platform->offsetsX[i] = -0x60 - ((SIN(index) * 22) >> 14);
#endif
        } else if (loopPhase < 0x100) {
            platform->offsetsX[i] = loopPhase - 0xA0;
            platform->offsetsY[i] = 18;
        } else if (loopPhase < 0x140) {
            index = (loopPhase - 0xC0);
            index *= 8;
#ifndef NON_MATCHING
            // TODO: Fake-match
            {
                register s32 c asm("r0") = COS(index);
                register s32 v asm("r1");
                c *= 22;
                v = c >> 14;
                platform->offsetsY[i] = -4 - v;
            }
            {
                register s32 c asm("r0") = SIN(index);
                register s32 v asm("r1");
                c *= 22;
                v = c >> 14;
                platform->offsetsX[i] = 0x60 - v;
            }
#else
            platform->offsetsY[i] = -4 - ((COS(index) * 22) >> 14);
            platform->offsetsX[i] = 0x60 - ((SIN(index) * 22) >> 14);
#endif
        } else {
            // _08042D50
            platform->offsetsX[i] = 0x1A0 - loopPhase;
            platform->offsetsY[i] = -26;
        }

#ifndef NON_MATCHING
        // TODO: Fake-match
        asm("" :: "r"(platform->offsetsX));
#endif
        if (platform->forwardDirection == 0) {
            FLIP_SIGN(platform->offsetsX[i]);
        }

#ifndef NON_MATCHING
        // TODO: Fake-match
        asm("" :: "r"(moveX));
#endif
        moveX -= platform->offsetsX[i];
#ifndef NON_MATCHING
        // TODO: Fake-match
        asm("" :: "r"(moveY));
#endif
        moveY -= platform->offsetsY[i];

        s = &platform->sprites[i];
        for (pid = 0; pid < SOLO_TEAM_SIZE; pid++) {
            PlayerActor *p = PLAYER_FROM_SLOT_A(pid);

            if ((p->identityBits.inputSource == 1) || (p->identityBits.inputSource == 2) || (p->identityBits.inputSource == 4)) {
                s32 res;

                if (!EntitiesManager_IsPlayerIntangible(p)) {
                    if ((p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s)) {
                        p->qWorldX -= Q(moveX);
                        p->qWorldY += Q(4);
                        p->qWorldY -= Q(moveY);
                    }
                    // _08042E32

                    res = Player_CollideSolidSprite(s, platform->offsetsX[i] + worldX, platform->offsetsY[i] + worldY, p, 0);

                    if (res & 0x10000) {
                        p->qWorldY += Q_8_8(res);
                    }
                }
            }
        }
    }

    PlatformTread_DisplayOrDestroy();
}

void PlatformTread_InitSprites(PlatformTreadEntity *platform)
{
    s16 i;
    platform->tiles = ANIM_VRAM_RESERVE(ANIMATION_PLATFORM_3_0);

    for (i = 0; i < (s32)ARRAY_COUNT(platform->sprites); i++) {
        SpriteInstance *s = &platform->sprites[i];
        s->tiles = platform->tiles;
        s->animId = ANIMATION_PLATFORM_3_0;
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
}

void PlatformTread_DisplayOrDestroy(void)
{
    bool32 allInactive = TRUE;
    PlatformTreadEntity *platform = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = platform->base.placement;
    s16 worldX, worldY;
    s16 screenX, screenY;
    s16 i, j, k;

    worldX = WORLD_FROM_REGION_TILE(platform->base.savedPlacementX, platform->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, platform->base.regionY);

    allInactive = (EntitiesManager_IsWorldPosInRange(worldX, worldY) == allInactive) ? FALSE : TRUE;

    screenX = worldX - gCameraState.x;
    screenY = worldY - gCameraState.y;

    for (i = 0; i < (s32)ARRAY_COUNT(platform->sprites); i++) {
        SpriteInstance *s = &platform->sprites[i];
        s->x = platform->offsetsX[i] + screenX;
        s->y = platform->offsetsY[i] + screenY;

        if (EntitiesManager_IsScreenPosInWideMargin(s->x, s->y) == TRUE) {
            SpriteAnim_Step(s);

            for (k = 0; k < SOLO_TEAM_SIZE; k++) {
                if (k != 0) {
                    FRAME_BIT_RAISE(s, X_FLIP);
                } else {
                    FRAME_BIT_LOWER(s, X_FLIP);
                }

                SpriteDraw_Emit(s);
            }

            allInactive = FALSE;
        }
    }

    if (allInactive) {
        for (j = 0; j < SOLO_TEAM_SIZE; j++) {
            PlayerActor *p = PLAYER_FROM_SLOT_B(j);
            s16 i;

            for (i = 0; i < (s32)ARRAY_COUNT(platform->sprites); i++) {
                SpriteInstance *s = &platform->sprites[i];

                PlayerCollision_DetachFromSprite(s, p);
            }
        }

        MARK_PLACEMENT_PENDING(me, platform->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    }
}

void PlatformTread_OnDestroy(struct TaskNode *t)
{
    PlatformTreadEntity *platform = TASK_PAYLOAD(t);
    VramHeap_Release(platform->tiles);
}