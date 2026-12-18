#include "global.h"
#include "malloc_vram.h"
#include "task.h"
#include "game/game_over.h"
#include "game/shared/entities_manager.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/move_states.h"
#include "constants/songs.h"

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ s16 qStepX;
    /* 0x36 */ s16 qStepY;
    /* 0x38 */ s16 worldX;
    /* 0x3A */ s16 worldY;
    /* 0x3C */ s32 qWorldX;
    /* 0x40 */ s32 qWorldY;
    /* 0x44 */ s16 endWorldX;
    /* 0x46 */ s16 reserved46;
    /* 0x48 */ u8 reserved48;
    /* 0x49 */ u8 phase;
    /* 0x4A */ u8 movesLeft;
} GondolaEntity; /* size: 0x4C */

void Gondola_InitSprite(SpriteInstance *s);
void Gondola_TaskCarry(void);
void Gondola_UpdateMotion(void);
void Gondola_UpdateDisplay(void);
void Gondola_OnDestroy(struct TaskNode *t);

void Gondola_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(Gondola_TaskCarry, sizeof(GondolaEntity), 0x2100, 0, Gondola_OnDestroy);
    GondolaEntity *gond = TASK_PAYLOAD(t);
    SpriteInstance *s;

    gond->base.regionX = regionX;
    gond->base.regionY = regionY;
    gond->base.placement = me;
    gond->base.savedPlacementX = me->x;
    gond->base.id = id;

    gond->qStepX = Q(2);
    gond->qStepY = Q(0.5);

    gond->worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    gond->worldY = WORLD_FROM_REGION_TILE(me->y, regionY);

    gond->qWorldX = Q(gond->worldX);
    gond->qWorldY = Q(gond->worldY);

    gond->endWorldX = gond->worldX;
    gond->reserved46 = gond->worldY + Q(0.75);
    gond->reserved48 = 0;
    gond->movesLeft = BIT_EXTRACT(me->params.rawParams[4], 0);
    gond->phase = 0;

    if (gond->movesLeft) {
        gond->qStepX *= -1;
        gond->endWorldX -= Q(3);
    } else {
        gond->endWorldX += Q(3);
    }

    s = &gond->s;
    s->x = gond->worldX - gCameraState.x;
    s->y = gond->worldY - gCameraState.y;

    MARK_PLACEMENT_SPAWNED(me);

    Gondola_InitSprite(s);
}

void Gondola_TaskCarry(void)
{
    GondolaEntity *gond = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &gond->s;
    PlayerActor *p;
    s16 i;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = PLAYER_FROM_SLOT_A(i);

        // If player is standing on the platform, move player
        if ((p->moveState & MOVE_FLAG_ON_ENTITY) && (p->touchedSprite == s)) {
            p->qWorldX += gond->qStepX;

            // NOTE/BUG(?): Shouldn't this be +gond->qTrajectoryY instead of X?
            // It seems like the Q(4) acts sort of like a brake?
            p->qWorldY += Q(4) + gond->qStepX;
        }

        if (!EntitiesManager_IsPlayerIntangible(p)) {
            u32 mask = Player_CollideSolidSprite(s, I(gond->qWorldX), I(gond->qWorldY), p, 0);
            if (mask & 0x10000) {
                s16 qDY = Q(mask & 0x00FF);
                p->qWorldY += qDY;
                p->qSpeedAirY = 0;

                if (gond->phase == 0) {
                    gond->phase = 1;
                }
            }
        }
    }

    Gondola_UpdateMotion();
    Gondola_UpdateDisplay();
}

void Gondola_UpdateMotion(void)
{
    GondolaEntity *gond = TASK_PAYLOAD(gRunningTask);

    switch (gond->phase) {
        case 0: {
            ;
        } break;

        case 1: {
            gond->qWorldX += gond->qStepX;
            gond->qWorldY += gond->qStepY;

            StageAudio_PlaySongOrContinue(SFX_GONDOLA);

            if (((gond->movesLeft == 0) && (I(gond->qWorldX) >= gond->endWorldX)) || ((gond->movesLeft == 1) && (I(gond->qWorldX) <= gond->endWorldX))) {
                gond->reserved48 = 120; // TODO: Is it (DISPLAY_WIDTH/2)?
                gond->phase = 2;

                gond->qStepY = 0;
                gond->qStepX = 0;

                StageAudio_StopSong(SFX_GONDOLA);
            }
        } break;

        case 2: {
            ;
        } break;

        case 3: {
            gond->qStepY += Q(4. / 256.);
            gond->qWorldY += gond->qStepY;
        } break;

        default: {
            ;
        } break;
    }
}

void Gondola_UpdateDisplay(void)
{
    GondolaEntity *gond = TASK_PAYLOAD(gRunningTask);
    EntityPlacement *me = gond->base.placement;
    SpriteInstance *s = &gond->s;
    PlayerActor *p;
    s16 worldX, worldY;
    s16 i;

    worldX = I(gond->qWorldX);
    worldY = I(gond->qWorldY);

    s->x = worldX - gCameraState.x;
    s->y = worldY - gCameraState.y;

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        StageAudio_StopSong(SFX_GONDOLA);

        for (i = 0; i < SOLO_TEAM_SIZE; i++) {
            p = PLAYER_FROM_SLOT_B(i);

            PlayerCollision_DetachFromSprite(s, p);
        }

        MARK_PLACEMENT_PENDING(me, gond->base.savedPlacementX);
        Tasks_Kill(gRunningTask);
        return;
    } else {
        u8 variant = 0;

        if (gond->phase == 1) {
            variant = 1;
        }
        s->variant = variant;

        SpriteAnim_Step(s);

        if (EntitiesManager_IsScreenPosInNarrowMargin(s->x, s->y) == 1) {
            SpriteDraw_Emit(s);
        }
    }
}

void Gondola_OnDestroy(struct TaskNode *t)
{
    GondolaEntity *gond = TASK_PAYLOAD(t);
    VramHeap_Release(gond->s.tiles);
}

void Gondola_InitSprite(SpriteInstance *s)
{
    // TODO/NOTE:
    // Usually we want to use ANIM_VRAM_RESERVE() instead,
    // but for this IA, tiles are stored in a "pseudo-compressed" way,
    // so we have to come up with a different macro.
    s->tiles = VramHeap_Acquire(26);
    s->animId = ANIMATION_GONDOLA;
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
