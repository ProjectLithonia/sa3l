#include "global.h"
#include "malloc_vram.h"
#include "sprite.h"
#include "task.h"
#include "game/shared/stage/camera.h"
#include "game/shared/stage/entity.h"
#include "game/shared/stage/player.h"
#include "game/sa3/stage/stage.h"

#include "constants/animations.h"
#include "constants/anim_sizes.h"

typedef struct {
    /* 0x00 */ EntitySpawnRef base;
    /* 0x0C */ SpriteInstance s;
    /* 0x34 */ u8 kind;
    /* 0x35 */ u8 noPlayerContact;
} FlatSpringEntity;

void FlatSpring_TaskMain(void);
void FlatSpring_OnDestroy(struct TaskNode *);
void FlatSpring_InitSprite(u8, SpriteInstance *s);

extern const u32 kFlatSpringSpriteFlags[4];

void FlatSpring_Create(EntityPlacement *me, u16 regionX, u16 regionY, u8 id)
{
    struct TaskNode *t = Tasks_Spawn(FlatSpring_TaskMain, sizeof(FlatSpringEntity), 0x2100, 0, FlatSpring_OnDestroy);
    FlatSpringEntity *spring = TASK_PAYLOAD(t);
    SpriteInstance *s = &spring->s;

    spring->base.regionX = regionX;
    spring->base.regionY = regionY;
    spring->base.placement = me;
    spring->base.savedPlacementX = me->x;
    spring->base.id = id;
    spring->kind = me->params.rawParams[4] & 0x3;
    spring->noPlayerContact = 0;

    s->x = WORLD_FROM_REGION_TILE(me->x, regionX);
    s->y = WORLD_FROM_REGION_TILE(me->y, regionY);

    MARK_PLACEMENT_SPAWNED(me);

    FlatSpring_InitSprite(spring->kind, s);
}

void FlatSpring_LaunchPlayers(void)
{
    FlatSpringEntity *spring = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &spring->s;
    EntityPlacement *me = spring->base.placement;
    s16 worldX, worldY;
    u8 i;

    worldX = WORLD_FROM_REGION_TILE(spring->base.savedPlacementX, spring->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, spring->base.regionY);

    spring->noPlayerContact = 1;

    for (i = 0; i < SOLO_TEAM_SIZE; i++) {
        PlayerActor *p = PLAYER_FROM_SLOT_B(i);

        if (EntitiesManager_IsPlayerIntangible(p))
            continue;

        if (!Player_HitboxOverlapsSprite(s, worldX, worldY, 0, p, 0))
            continue;

        spring->noPlayerContact = 0;

        switch (spring->kind) {
            case 0: {
                if ((p->qSpeedGround <= 0) || (p->qSpeedAirX <= 0)) {
                    p->qSpeedGround = +Q(4);
                    p->qSpeedAirX = +Q(4);
                    s->variant = 3;
                } else if (I(p->qWorldX) < worldX) {
                    s->variant = 1;
                }
            } break;

            case 1: {
                if (p->qSpeedAirY >= 0) {
                    p->qSpeedAirY = -Q(4);
                    s->variant = 7;
                } else if (I(p->qWorldY) < worldY) {
                    s->variant = 5;
                }
            } break;

            case 2: {
                if ((p->qSpeedGround >= 0) || (p->qSpeedAirX >= 0)) {
                    p->qSpeedGround = -Q(4);
                    p->qSpeedAirX = -Q(4);
                    s->variant = 3;
                } else if (I(p->qWorldX) > worldX) {
                    s->variant = 1;
                }
            } break;

            case 3: {
                if (p->qSpeedAirY <= 0) {
                    p->qSpeedAirY = +Q(4);
                    s->variant = 7;
                } else if (I(p->qWorldY) > worldY) {
                    s->variant = 5;
                }
            } break;
        }
    }
}

void FlatSpring_InitSprite(u8 kind, SpriteInstance *s)
{
    s->tiles = ANIM_VRAM_RESERVE(ANIMATION_FLAT_SPRING);
    s->animId = ANIMATION_FLAT_SPRING;
    s->variant = ((kind & 0x1) == 0) ? 0 : 4;
    s->oamOrderBits = SPRITE_OAM_ORDER_BITS(24);
    s->scriptPos = 0;
    s->qFrameTimer = 0;
    s->lastVariantId = -1;
    s->playbackRate = SPRITE_PLAYBACK_RATE(1.0);
    s->paletteSlot = 0;
    s->hitboxSlots[0].index = HITBOX_SLOT_EMPTY;
    s->frameFlags = kFlatSpringSpriteFlags[kind];
    SpriteAnim_Step(s);
}

void FlatSpring_UpdateSprite(void)
{
    FlatSpringEntity *spring = TASK_PAYLOAD(gRunningTask);
    SpriteInstance *s = &spring->s;
    EntityPlacement *me = spring->base.placement;
    s16 worldX, worldY;
    u16 acmdRes;

    worldX = WORLD_FROM_REGION_TILE(spring->base.savedPlacementX, spring->base.regionX);
    worldY = WORLD_FROM_REGION_TILE(me->y, spring->base.regionY);

    if (!EntitiesManager_IsWorldPosInRange(worldX, worldY)) {
        me->x = spring->base.savedPlacementX;
        Tasks_Kill(gRunningTask);
        return;
    } else {
        s->x = worldX - gCameraState.x;
        s->y = worldY - gCameraState.y;
        acmdRes = SpriteAnim_Step(s);
        SpriteDraw_Emit(s);

        if (acmdRes == ANIM_STEP_FINISHED) {
            if (spring->noPlayerContact != 0) {
                if (s->variant == 1) {
                    s->variant = 2;
                    return;
                } else if (s->variant == 5) {
                    s->variant = 6;
                    return;
                }
            }

            if ((s->variant == 2) || (s->variant == 3)) {
                s->variant = 0;
                return;
            } else if ((s->variant == 6) || (s->variant == 7)) {
                s->variant = 4;
                return;
            }
        }
    }
}

void FlatSpring_OnDestroy(struct TaskNode *t)
{
    FlatSpringEntity *spring = TASK_PAYLOAD(t);
    VramHeap_Release(spring->s.tiles);
}

void FlatSpring_TaskMain(void)
{
    FlatSpring_LaunchPlayers();
    FlatSpring_UpdateSprite();
}