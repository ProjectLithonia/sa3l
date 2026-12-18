#include "sprite.h"
#include "malloc_vram.h"
#include "task.h"
#include "game/game_over.h" // StageAudio_PlaySong

#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/shared/stage/player_callbacks.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"
#include "constants/songs.h"

// There is difference between the two types.
// The type gets ignored in ToyBalloon_Spawn.
// The color (/sprite variant) gets determined by the EntityPlacement's data:
// (me->d.uData[4] >> 6)
#define TOY_BALLOON_SPAWN_ARG_A 0
#define TOY_BALLOON_SPAWN_ARG_B 1

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ s16 popCountdown;
    /* 0x36 */ u8 variant;
    /* 0x37 */ u8 launchDirection;
    /* 0x38 */ s32 worldX;
    /* 0x3C */ s32 worldY;
} ToyBalloonEntity; /* size: 0x40 */

static void ToyBalloon_TaskLaunchPlayers(void);
static void ToyBalloon_OnDestroy(struct TaskNode *);
static void ToyBalloon_DrawOrDespawn(void);
static void ToyBalloon_LoadSprite(SpriteInstance *s, u16 variant);
static void ToyBalloon_SetPoppedSprite(SpriteInstance *s, u16 variant);

static void ToyBalloon_Spawn(u32 type, EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(ToyBalloon_TaskLaunchPlayers, sizeof(ToyBalloonEntity), 0x2100, 0, ToyBalloon_OnDestroy);
    ToyBalloonEntity *balloon = TASK_PAYLOAD(t);
    SpriteInstance *s;
    s16 i;

    balloon->base.regionX = regionX;
    balloon->base.regionY = regionY;
    balloon->base.placement = me;
    balloon->base.savedPlacementX = me->x;
    balloon->base.id = id;
    balloon->popCountdown = 0;
    balloon->variant = (me->params.rawParams[4] >> 6);

    i = FIRST_SET_BIT(me->params.rawParams[4], 6);

    balloon->launchDirection = 0;

    balloon->worldX = WORLD_FROM_REGION_TILE(me->x, regionX);
    balloon->worldY = WORLD_FROM_REGION_TILE(me->y, regionY);

    MARK_PLACEMENT_SPAWNED(me);

    s = &balloon->s;
    ToyBalloon_LoadSprite(s, balloon->variant);
}

static void ToyBalloon_TaskLaunchPlayers(void)
{
    ToyBalloonEntity *balloon = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &balloon->s;
    PlayerActor *p;
    s16 i;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        p = PLAYER_FROM_SLOT_A(i);

        if (!EntitiesManager_IsPlayerIntangible(p) && (s->animId == ANIMATION_TOY_BALLOON)) {
            if (Player_HitboxOverlapsSprite(s, balloon->worldX, balloon->worldY, 0, p, 0)) {
                if (p->qSpeedAirX > Q(2.5)) {
                    PlayerState_AssignHandler(p, PlayerGimmick_SpringLaunchFast);
                } else {
                    PlayerState_AssignHandler(p, PlayerGimmick_EnterSpringLaunch);
                }

                p->gimmickArg = balloon->launchDirection & 7;
                ToyBalloon_SetPoppedSprite(s, balloon->variant);

                balloon->popCountdown = -10;
                StageAudio_PlaySong(SFX_MINECART_DESTROYED);
            }
        }
    }

    ToyBalloon_DrawOrDespawn();
}

static void ToyBalloon_DrawOrDespawn(void)
{
    ToyBalloonEntity *balloon = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &balloon->s;
    EntityPlacement *me = balloon->base.placement;
    s16 worldX, worldY;

    worldX = balloon->worldX;
    worldY = balloon->worldY;

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        me->x = balloon->base.savedPlacementX;
        Tasks_Kill(gRunningTask);
        return;
    }

    // TODO: Merge the two ifs
    if ((balloon->popCountdown < 0) && (++balloon->popCountdown == 0)) {
        me->x = balloon->base.savedPlacementX;
        Tasks_Kill(gRunningTask);
        return;
    }

    s->x = worldX - gCameraState.x;
    s->y = worldY - gCameraState.y;
    SpriteAnim_Step(s);
    SpriteDraw_Emit(s);
}

void ToyBalloon_CreateType0(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    ToyBalloon_Spawn(TOY_BALLOON_SPAWN_ARG_A, me, regionX, regionY, id);
}

void ToyBalloon_CreateType1(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    ToyBalloon_Spawn(TOY_BALLOON_SPAWN_ARG_B, me, regionX, regionY, id);
}

static void ToyBalloon_OnDestroy(struct TaskNode *t)
{
    ToyBalloonEntity *balloon = TASK_PAYLOAD(t);
    VramHeap_Release(balloon->s.tiles);
}

static void ToyBalloon_LoadSprite(SpriteInstance *s, u16 variant)
{
    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_TOY_BALLOON);
    s->animId = ANIMATION_TOY_BALLOON;
    s->variant = variant;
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

static void ToyBalloon_SetPoppedSprite(SpriteInstance *s, u16 variant)
{
    s->animId = ANIMATION_TOY_BALLOON_POPPED;
    s->variant = variant;
}
